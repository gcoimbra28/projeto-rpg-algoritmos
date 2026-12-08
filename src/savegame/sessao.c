#include "sessao.h"
#include "../historico/desfazer.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

enum { SAVE_SEM_BATALHA = 2, SAVE_SEM_USOS = 3, SAVE_DESFAZER_ANTIGO = 4, SAVE_SEM_ID = 5, LIMITE_ATRIBUTO = 100000, LIMITE_INVENTARIO = 256, LIMITE_HISTORICO = 100000 };

typedef struct {
    FILE *arquivo;
    int leitura;
    ResultadoSave erro;
    uint32_t crc;
    uint32_t versao;
} Fluxo;

static void dados(Fluxo *f, void *memoria, size_t tamanho, int contabilizar)
{
    if (f->erro != SAVE_SUCESSO)
        return;

    if (f->leitura)
    {
        if (fread(memoria, 1, tamanho, f->arquivo) != tamanho)
            f->erro = SAVE_ERRO_LEITURA;
    }
    else if (fwrite(memoria, 1, tamanho, f->arquivo) != tamanho)
        f->erro = SAVE_ERRO_ESCRITA;

    if (f->erro != SAVE_SUCESSO || !contabilizar)
        return;

    const unsigned char *bytes = memoria;
    for (size_t i = 0; i < tamanho; ++i)
    {
        f->crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit)
            f->crc = (f->crc >> 1) ^ ((f->crc & 1U) ? UINT32_C(0xEDB88320) : 0);
    }
}

static uint32_t u32(Fluxo *f, uint32_t valor, int contabilizar)
{
    unsigned char bytes[4] = {
        (unsigned char)valor, (unsigned char)(valor >> 8),
        (unsigned char)(valor >> 16), (unsigned char)(valor >> 24)
    };
    dados(f, bytes, sizeof(bytes), contabilizar);
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static void inteiro(Fluxo *f, int *valor, int min, int max)
{
    if (f->erro != SAVE_SUCESSO)
        return;
    uint32_t lido = u32(f, f->leitura ? 0 : (uint32_t)*valor, 1);
    if (f->erro != SAVE_SUCESSO)
        return;
    if (lido < (uint32_t)min || lido > (uint32_t)max)
        f->erro = SAVE_ERRO_DADOS;
    else if (f->leitura)
        *valor = (int)lido;
}

static void texto(Fluxo *f, char *valor, size_t capacidade, int minimo)
{
    if (f->erro != SAVE_SUCESSO)
        return;
    int tamanho = 0;
    if (!f->leitura)
    {
        const char *fim = memchr(valor, '\0', capacidade);
        if (fim == NULL)
        {
            f->erro = SAVE_ERRO_DADOS;
            return;
        }
        tamanho = (int)(fim - valor);
    }
    inteiro(f, &tamanho, minimo, (int)capacidade - 1);
    if (f->erro != SAVE_SUCESSO)
        return;
    dados(f, valor, (size_t)tamanho, 1);
    if (f->leitura && f->erro == SAVE_SUCESSO)
    {
        if (memchr(valor, '\0', (size_t)tamanho) != NULL)
            f->erro = SAVE_ERRO_DADOS;
        else
            valor[tamanho] = '\0';
    }
}

static void atributos(Fluxo *f, Atributos *a)
{
    inteiro(f, &a->hp_max, 1, LIMITE_ATRIBUTO);
    inteiro(f, &a->mp_max, 0, LIMITE_ATRIBUTO);
    int *campos[] = {&a->hp, &a->mp, &a->ataque, &a->defesa,
                     &a->velocidade, &a->inteligencia, &a->sorte};
    for (size_t i = 0; i < sizeof(campos) / sizeof(campos[0]); ++i)
        inteiro(f, campos[i], 0, LIMITE_ATRIBUTO * 4);
}

static void item(Fluxo *f, Item *i)
{
    inteiro(f, &i->id, 1, INT_MAX);
    texto(f, i->nome, sizeof(i->nome), 1);
    inteiro(f, &i->quantidade, 1, INT_MAX);
    inteiro(f, &i->tipo, POCAO, REVIVER);
    int *campos[] = {
        &i->recupera_hp, &i->recupera_mana, &i->bonus_vida, &i->bonus_mana,
        &i->bonus_ataque, &i->bonus_defesa, &i->bonus_velocidade, &i->bonus_inteligencia, &i->bonus_sorte
    };
    for (size_t k = 0; k < sizeof(campos) / sizeof(campos[0]); ++k)
        inteiro(f, campos[k], 0, LIMITE_ATRIBUTO);
}

static void equipamento(Fluxo *f, int *tem, Item *i, int tipo)
{
    inteiro(f, tem, 0, 1);
    if (f->erro != SAVE_SUCESSO || !*tem)
        return;
    item(f, i);
    if (f->erro == SAVE_SUCESSO && (i->quantidade != 1 || i->tipo != tipo))
        f->erro = SAVE_ERRO_DADOS;
}

static void membro(Fluxo *f, Combatente *c, int id, int nivel)
{
    int classe = f->leitura ? CLASSE_TANK : (int)c->classe;
    inteiro(f, &classe, CLASSE_TANK, CLASSE_ASSASSINO);
    if (f->erro != SAVE_SUCESSO)
        return;

    if (f->leitura)
        combatente_inicializar(c, id, NULL, (ClassePersonagem)classe, TIME_ALIADO);
    texto(f, c->nome, sizeof(c->nome), 1);
    inteiro(f, &c->nivel, nivel, nivel);
    atributos(f, &c->atributos);

    unsigned int habilidades = 0;
    if (!f->leitura)
    {
        if (c->qtd_habilidades < 0 || c->qtd_habilidades > MAX_HABILIDADES)
        {
            f->erro = SAVE_ERRO_DADOS;
            return;
        }
        for (int i = 0; i < c->qtd_habilidades; ++i)
            habilidades |= (unsigned int)(c->habilidades[i].desbloqueada != 0) << i;
    }

    int bits = (int)habilidades;
    inteiro(f, &bits, 0, (1 << c->qtd_habilidades) - 1);
    if (f->leitura)
        /* o nível decide o que está liberado */
        combatente_atualizar_habilidades(c);

    equipamento(f, &c->tem_arma, &c->arma, ARMA);
    equipamento(f, &c->tem_armadura, &c->armadura, ARMADURA);
    equipamento(f, &c->tem_acessorio, &c->acessorio, EQUIPAMENTO);

    if (f->erro == SAVE_SUCESSO &&
        (c->atributos.hp > combatente_hp_max(c) || c->atributos.mp > combatente_mp_max(c)))
        f->erro = SAVE_ERRO_DADOS;

    if (f->leitura)
        c->vivo = c->atributos.hp > 0;
}

static void inventario(Fluxo *f, ListaInventario *lista)
{
    int tamanho = f->leitura ? 0 : lista->tamanho;
    inteiro(f, &tamanho, 0, LIMITE_INVENTARIO);

    if (f->leitura)
    {
        for (int i = 0; i < tamanho && f->erro == SAVE_SUCESSO; ++i)
        {
            Item novo = {0};
            item(f, &novo);
            if (f->erro == SAVE_SUCESSO &&
                (lista_buscar(lista, novo.nome) != NULL || !lista_inserir(lista, &novo)))
                f->erro = SAVE_ERRO_DADOS;
        }
    }
    else
    {
        int total = 0;
        for (const NoItem *n = lista->inicio; n != NULL && f->erro == SAVE_SUCESSO; n = n->prox)
        {
            if (++total > tamanho)
                break;
            Item atual = n->item;
            item(f, &atual);
        }
        if (f->erro == SAVE_SUCESSO && tamanho != total)
            f->erro = SAVE_ERRO_DADOS;
    }
}

static void evento(Fluxo *f, NoLog *n, int anteriores)
{
    inteiro(f, &n->rodada, 0, INT_MAX);
    inteiro(f, &n->tipo, LOG_INICIO_BATALHA, LOG_RECOMPENSA);
    texto(f, n->ator, sizeof(n->ator), 0);
    texto(f, n->alvo, sizeof(n->alvo), 0);
    texto(f, n->descricao, sizeof(n->descricao), 1);
    inteiro(f, &n->valor, 0, INT_MAX);
    inteiro(f, &n->referencia, 0, anteriores);
    inteiro(f, &n->ator_id, 0, MAX_EQUIPE + MAX_INIMIGOS);
    inteiro(f, &n->alvo_id, 0, MAX_EQUIPE + MAX_INIMIGOS);
    inteiro(f, &n->desfeito, 0, 1);
}

static void historico(Fluxo *f, LogBatalha *log)
{
    int tamanho = f->leitura ? 0 : log->quantidade;
    inteiro(f, &tamanho, 0, LIMITE_HISTORICO);

    if (f->leitura)
    {
        for (int i = 0; i < tamanho && f->erro == SAVE_SUCESSO; ++i)
        {
            NoLog n = {0};
            evento(f, &n, i);
            if (f->erro != SAVE_SUCESSO)
                break;
            if (!log_registrar(log, n.rodada, n.tipo, n.ator, n.alvo, n.descricao, n.valor, n.referencia))
            {
                f->erro = SAVE_ERRO_LEITURA;
                break;
            }
            log->fim->ator_id = n.ator_id;
            log->fim->alvo_id = n.alvo_id;
            log->fim->desfeito = n.desfeito;
        }
    }
    else
    {
        const NoLog *no = log->inicio;
        for (int i = 0; i < tamanho && f->erro == SAVE_SUCESSO; ++i)
        {
            if (no == NULL || no->sequencia != i + 1)
            {
                f->erro = SAVE_ERRO_DADOS;
                break;
            }
            NoLog copia = *no;
            evento(f, &copia, i);
            no = no->prox;
        }
        if (f->erro == SAVE_SUCESSO && no != NULL)
            f->erro = SAVE_ERRO_DADOS;
    }
}

static void identificador(Fluxo *f, unsigned long *id)
{
    int valor = (int)*id;
    inteiro(f, &valor, 0, INT_MAX - 1);
    *id = (unsigned long)valor;
}

static Combatente *combatente_por_id(Jogo *j, int id)
{
    if (id >= 1 && id <= j->equipe.quantidade)
        return &j->equipe.membros[id - 1];
    int i = id - MAX_EQUIPE - 1;
    return i >= 0 && i < j->batalha.qtd_inimigos ? &j->batalha.inimigos[i] : NULL;
}

/* Ponteiros para combatentes viram o id de cada um (0 = nenhum). */
static void referencia(Fluxo *f, Jogo *j, Combatente **c, int obrigatoria)
{
    int id = !f->leitura && *c != NULL ? (*c)->id : 0;
    inteiro(f, &id, obrigatoria, MAX_EQUIPE + MAX_INIMIGOS);
    if (!f->leitura || f->erro != SAVE_SUCESSO)
        return;
    *c = combatente_por_id(j, id);
    if (*c == NULL && id != 0)
        f->erro = SAVE_ERRO_DADOS;
}

static void situacao(Fluxo *f, Combatente *c)
{
    inteiro(f, &c->defendendo, 0, 1);
    inteiro(f, &c->esquivando, 0, 1);
    inteiro(f, &c->turno_postura, 0, INT_MAX);

    int total = 0;
    if (!f->leitura)
        for (const Efeito *e = c->efeitos.topo; e != NULL; e = e->prox)
            ++total;
    inteiro(f, &total, 0, LIMITE_HISTORICO);
    const Efeito *no = f->leitura ? NULL : c->efeitos.topo;
    for (int i = 0; i < total && f->erro == SAVE_SUCESSO; ++i)
    {
        Efeito e = {0};
        if (no != NULL)
            e = *no;
        texto(f, e.nome, sizeof(e.nome), 1);
        inteiro(f, &e.duracao, 1, INT_MAX);
        inteiro(f, &e.tipo, VENENO, ATORDOAMENTO);
        inteiro(f, &e.valor, 0, LIMITE_ATRIBUTO);
        identificador(f, &e.id);
        if (f->leitura && f->erro == SAVE_SUCESSO && !pilha_restaurar(&c->efeitos, &e))
            f->erro = SAVE_ERRO_DADOS;
        if (no != NULL)
            no = no->prox;
    }
}

static void inimigo(Fluxo *f, Combatente *c, int id)
{
    int classe = f->leitura ? CLASSE_MONSTRO : (int)c->classe;
    inteiro(f, &classe, CLASSE_MONSTRO, CLASSE_BOSS);
    if (f->erro != SAVE_SUCESSO)
        return;
    if (f->leitura)
        combatente_inicializar(c, id, NULL, (ClassePersonagem)classe, TIME_INIMIGO);
    texto(f, c->nome, sizeof(c->nome), 1);
    inteiro(f, &c->nivel, 1, 100);
    atributos(f, &c->atributos);
    if (f->leitura)
        c->vivo = c->atributos.hp > 0;
    situacao(f, c);
}

static void fila(Fluxo *f, Jogo *j)
{
    Fila *ordem = &j->batalha.ordem_turnos;
    int total = f->leitura ? 0 : ordem->tamanho;
    inteiro(f, &total, 0, MAX_EQUIPE + MAX_INIMIGOS);
    const NoFila *no = f->leitura ? NULL : ordem->inicio;
    unsigned int presentes = 0;
    for (int i = 0; i < total && f->erro == SAVE_SUCESSO; ++i)
    {
        Combatente *c = no != NULL ? no->participante : NULL;
        referencia(f, j, &c, 1);
        if (no != NULL)
            no = no->prox;
        if (!f->leitura || f->erro != SAVE_SUCESSO)
            continue;
        if ((presentes & (1U << c->id)) || !combatente_esta_vivo(c) || !fila_enfileirar(ordem, c))
            f->erro = SAVE_ERRO_DADOS;
        presentes |= 1U << c->id;
    }
}

/* Ate a v4 o desfazer guardava so as diferencas, sem o turno: le e descarta. */
static void desfazer_antigo(Fluxo *f, Jogo *j, int quantidade)
{
    int ignorado = 0;
    unsigned long id = 0;
    Combatente *c = NULL;
    for (int i = 0; i < quantidade && f->erro == SAVE_SUCESSO; ++i)
    {
        Item gasto = {0};
        int tem_item = 0, alvos = 0;
        referencia(f, j, &c, 1);
        inteiro(f, &ignorado, 0, LIMITE_HISTORICO);
        inteiro(f, &ignorado, 0, LIMITE_HISTORICO);
        inteiro(f, &ignorado, 0, INT_MAX);
        inteiro(f, &tem_item, 0, 1);
        if (tem_item)
            item(f, &gasto);
        inteiro(f, &alvos, 0, MAX_EQUIPE + MAX_INIMIGOS);
        for (int k = 0; k < alvos && f->erro == SAVE_SUCESSO; ++k)
        {
            referencia(f, j, &c, 1);
            for (int n = 0; n < 6; ++n)
                inteiro(f, &ignorado, 0, INT_MAX);
            identificador(f, &id);
        }
    }
}

static void estado_combatente(Fluxo *f, EstadoCombatente *e, const Combatente *c)
{
    /* situacao() trabalha com um Combatente: usa um provisorio para os campos em comum. */
    Combatente t = {.defendendo = e->defendendo, .esquivando = e->esquivando,
                    .turno_postura = e->turno_postura, .efeitos = e->efeitos};
    inteiro(f, &e->hp, 0, combatente_hp_max(c));
    inteiro(f, &e->mp, 0, combatente_mp_max(c));
    situacao(f, &t);
    e->defendendo = t.defendendo;
    e->esquivando = t.esquivando;
    e->turno_postura = t.turno_postura;
    e->efeitos = t.efeitos;
}

static int vida_no_estado(const EstadoBatalha *e, const Combatente *c)
{
    return c->id <= MAX_EQUIPE ? e->aliados[c->id - 1].hp : e->inimigos[c->id - MAX_EQUIPE - 1].hp;
}

static void estado_batalha(Fluxo *f, Jogo *j, EstadoBatalha *e)
{
    referencia(f, j, &e->autor, 1);
    inteiro(f, &e->turno, 1, INT_MAX);
    inteiro(f, &e->log_inicio, 1, LIMITE_HISTORICO);
    int tem_item = !f->leitura && e->item.quantidade != 0;
    inteiro(f, &tem_item, 0, 1);
    if (tem_item)
        item(f, &e->item);
    for (int i = 0; i < MAX_EQUIPE && f->erro == SAVE_SUCESSO; ++i)
        estado_combatente(f, &e->aliados[i], &j->equipe.membros[i]);
    for (int i = 0; i < j->batalha.qtd_inimigos && f->erro == SAVE_SUCESSO; ++i)
        estado_combatente(f, &e->inimigos[i], &j->batalha.inimigos[i]);

    inteiro(f, &e->tamanho_fila, 0, MAX_EQUIPE + MAX_INIMIGOS);
    for (int i = 0; i < e->tamanho_fila && f->erro == SAVE_SUCESSO; ++i)
        referencia(f, j, &e->fila[i], 1);
    if (!f->leitura || f->erro != SAVE_SUCESSO)
        return;

    /* Confere: autor aliado, todos vivos naquele momento e ninguem repetido. */
    unsigned int presentes = 1U << e->autor->id;
    int valido = e->autor->time == TIME_ALIADO && vida_no_estado(e, e->autor) > 0;
    for (int i = 0; i < e->tamanho_fila; ++i)
    {
        unsigned int bit = 1U << e->fila[i]->id;
        valido = valido && !(presentes & bit) && vida_no_estado(e, e->fila[i]) > 0;
        presentes |= bit;
    }
    if (!valido)
        f->erro = SAVE_ERRO_DADOS;
}

static void desfazer(Fluxo *f, Jogo *j)
{
    PilhaAcoesDesfazer *pilha = j->batalha.acoes_desfazer;
    int quantidade = f->leitura ? 0 : pilha->quantidade;
    inteiro(f, &pilha->usos, 0, MAX_DESFAZER);
    inteiro(f, &quantidade, 0, MAX_DESFAZER);
    if (f->erro != SAVE_SUCESSO)
        return;
    if (f->versao <= SAVE_DESFAZER_ANTIGO)
    {
        desfazer_antigo(f, j, quantidade);
        return;
    }
    pilha->quantidade = quantidade;
    for (int i = 0; i < quantidade && f->erro == SAVE_SUCESSO; ++i)
        estado_batalha(f, j, &pilha->registros[i]);
}

static void batalha(Fluxo *f, Jogo *j)
{
    inteiro(f, &j->dificuldade, 0, DIF_TOTAL - 1);
    if (f->versao > SAVE_SEM_USOS)
        inteiro(f, &j->desfazer_usados, 0, MAX_DESFAZER);
    if (f->versao > SAVE_SEM_ID)
        inteiro(f, &j->id_campanha, 1, INT_MAX);
    int ativa = f->leitura ? 0 : j->em_batalha;
    inteiro(f, &ativa, 0, 1);
    if (f->erro != SAVE_SUCESSO || !ativa)
        return;

    Batalha *b = &j->batalha;
    if (f->leitura)
    {
        *b = (Batalha){.aliados = &j->equipe, .inventario = &j->inventario};
        log_inicializar(&b->historico);
        j->em_batalha = 1;
        b->acoes_desfazer = malloc(sizeof(*b->acoes_desfazer));
        if (b->acoes_desfazer == NULL)
        {
            f->erro = SAVE_ERRO_LEITURA;
            return;
        }
        desfazer_acoes_inicializar(b->acoes_desfazer);
    }

    inteiro(f, &b->turno_atual, 1, INT_MAX);
    inteiro(f, &b->qtd_inimigos, 1, MAX_INIMIGOS);
    for (int i = 0; i < b->qtd_inimigos && f->erro == SAVE_SUCESSO; ++i)
        inimigo(f, &b->inimigos[i], MAX_EQUIPE + 1 + i);
    for (int i = 0; i < MAX_EQUIPE && f->erro == SAVE_SUCESSO; ++i)
    {
        situacao(f, &j->equipe.membros[i]);
        atributos(f, &j->antes_da_batalha[i]);
    }

    fila(f, j);
    inteiro(f, &j->turno_aliado, 0, 1);
    if (j->turno_aliado)
    {
        referencia(f, j, &j->atual, 1);
        if (f->leitura && f->erro == SAVE_SUCESSO)
        {
            if (j->atual->time != TIME_ALIADO || !combatente_esta_vivo(j->atual) ||
                (b->no_atual = calloc(1, sizeof(*b->no_atual))) == NULL)
                f->erro = SAVE_ERRO_DADOS;
            else
                b->no_atual->participante = j->atual;
        }
    }
    desfazer(f, j);
    j->desfazer_usados = b->acoes_desfazer->usos;
    historico(f, &b->historico);
    if (f->leitura && f->erro == SAVE_SUCESSO &&
        batalha_verificar_estado(b) != BATALHA_EM_ANDAMENTO)
        f->erro = SAVE_ERRO_DADOS;
}

/* O jogo lido é montado numa cópia: ajusta os ponteiros para o endereço final. */
static Combatente *realocar(Jogo *destino, const Combatente *c)
{
    return c != NULL ? combatente_por_id(destino, c->id) : NULL;
}

static void transferir(Jogo *destino, const Jogo *origem)
{
    *destino = *origem;
    if (!destino->em_batalha)
        return;
    Batalha *b = &destino->batalha;
    b->aliados = &destino->equipe;
    b->inventario = &destino->inventario;
    destino->atual = realocar(destino, destino->atual);
    if (b->no_atual != NULL)
        b->no_atual->participante = destino->atual;
    for (NoFila *no = b->ordem_turnos.inicio; no != NULL; no = no->prox)
        no->participante = realocar(destino, no->participante);
    for (int i = 0; i < b->acoes_desfazer->quantidade; ++i)
    {
        EstadoBatalha *e = &b->acoes_desfazer->registros[i];
        e->autor = realocar(destino, e->autor);
        for (int k = 0; k < e->tamanho_fila; ++k)
            e->fila[k] = realocar(destino, e->fila[k]);
    }
}

static void sessao(Fluxo *f, Jogo *j)
{
    Campanha *c = &j->campanha;
    int fase = (int)c->fases.fase_atual;
    inteiro(f, &fase, FASE_1, FASE_BOSS);
    c->fases.fase_atual = (TipoFase)fase;
    inteiro(f, &c->fases.fases_concluidas, 0, TOTAL_FASES);
    inteiro(f, &c->fases.finalizada, 0, 1);
    inteiro(f, &c->tentativas_restantes, 1, MAX_TENTATIVAS);
    inteiro(f, &c->vitorias, 0, TOTAL_FASES);
    inteiro(f, &c->derrotas, 0, MAX_TENTATIVAS - 1);
    if (f->erro == SAVE_SUCESSO && !save_validar(c))
        f->erro = SAVE_ERRO_DADOS;
    inteiro(f, &j->equipe.quantidade, MAX_EQUIPE, MAX_EQUIPE);
    inteiro(f, &j->equipe.pontos_atributo, 0, c->vitorias * 2);
    inteiro(f, &j->tem_recompensa, 0, 1);
    if (j->tem_recompensa)
        item(f, &j->recompensa);
    int resultado = (int)j->resultado;
    inteiro(f, &resultado, CAMPANHA_ERRO, CAMPANHA_CONCLUIDA);
    j->resultado = (ResultadoCampanha)resultado;

    unsigned int classes = 0;
    for (int i = 0; i < MAX_EQUIPE && f->erro == SAVE_SUCESSO; ++i)
    {
        Combatente *personagem = &j->equipe.membros[i];
        membro(f, personagem, i + 1, c->vitorias + 1);
        if (f->erro != SAVE_SUCESSO)
            break;
        unsigned int classe = 1U << personagem->classe;
        if (classes & classe)
            f->erro = SAVE_ERRO_DADOS;
        classes |= classe;
    }
    if (f->erro == SAVE_SUCESSO && equipe_todos_derrotados(&j->equipe))
        f->erro = SAVE_ERRO_DADOS;

    inventario(f, &j->inventario);
    historico(f, &j->historico);
    if (f->versao > SAVE_SEM_BATALHA)
        batalha(f, j);
}

static ResultadoSave processar(Fluxo *f, Jogo *j)
{
    char magic[] = "RPGS";
    dados(f, magic, 4, 1);
    if (f->erro != SAVE_SUCESSO)
        return f->erro;
    if (memcmp(magic, "RPGS", 4) != 0)
        return SAVE_ERRO_FORMATO;

    uint32_t versao = u32(f, SAVE_SESSAO_VERSAO, 1);
    f->versao = versao;
    if (f->erro != SAVE_SUCESSO)
        return f->erro;
    if (versao != SAVE_SESSAO_VERSAO && versao != SAVE_SEM_BATALHA && versao != SAVE_SEM_USOS &&
        versao != SAVE_DESFAZER_ANTIGO && versao != SAVE_SEM_ID)
        return SAVE_ERRO_VERSAO;

    sessao(f, j);
    if (f->erro != SAVE_SUCESSO)
        return f->erro;

    uint32_t obtido = ~f->crc;
    uint32_t declarado = u32(f, obtido, 0);
    if (f->erro != SAVE_SUCESSO)
        return f->erro;
    if (f->leitura)
    {
        if (declarado != obtido || fgetc(f->arquivo) != EOF)
            return SAVE_ERRO_FORMATO;
        if (ferror(f->arquivo))
            return SAVE_ERRO_LEITURA;
    }
    return SAVE_SUCESSO;
}

static int publicar_arquivo(const char *temporario, const char *destino)
{
#ifdef _WIN32
    /* OneDrive e antivirus podem segurar o arquivo por um instante: tenta de novo. */
    for (int tentativa = 0; tentativa < 20; ++tentativa)
    {
        if (MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return 1;
        DWORD erro = GetLastError();
        if (erro != ERROR_ACCESS_DENIED && erro != ERROR_SHARING_VIOLATION)
            return 0;
        Sleep(25);
    }
    return 0;
#else
    return rename(temporario, destino) == 0;
#endif
}

static FILE *abrir_usos(const char *caminho, const char *modo)
{
    char usos[1024];
    int tamanho = snprintf(usos, sizeof(usos), "%s.usos", caminho);
    return tamanho > 0 && (size_t)tamanho < sizeof(usos) ? fopen(usos, modo) : NULL;
}

/* Uma linha por uso: as outras campanhas continuam registradas. */
void save_sessao_registrar_desfazer(const Jogo *jogo, const char *caminho)
{
    if (jogo == NULL || caminho == NULL)
        return;
    FILE *arquivo = abrir_usos(caminho, "a");
    if (arquivo == NULL)
        return;
    fprintf(arquivo, "%d %d\n", jogo->id_campanha, jogo->desfazer_usados);
    fclose(arquivo);
}

static void aplicar_usos(Jogo *jogo, int minimo, const char *caminho)
{
    int usos = minimo > jogo->desfazer_usados ? minimo : jogo->desfazer_usados;
    FILE *arquivo = abrir_usos(caminho, "r");
    char linha[64];
    while (arquivo != NULL && fgets(linha, sizeof(linha), arquivo) != NULL)
    {
        int id, lido;
        if (sscanf(linha, "%d %d", &id, &lido) == 2 && id == jogo->id_campanha &&
            lido > usos && lido <= MAX_DESFAZER)
            usos = lido;
    }
    if (arquivo != NULL)
        fclose(arquivo);
    jogo->desfazer_usados = usos;
    if (jogo->em_batalha)
        jogo->batalha.acoes_desfazer->usos = usos;
}

ResultadoSave save_sessao_gravar(const Jogo *jogo, const char *caminho)
{
    if (jogo != NULL && jogo->em_batalha && jogo->batalha.estado != BATALHA_EM_ANDAMENTO)
        return SAVE_ERRO_PARAMETRO;
    if (jogo == NULL || caminho == NULL || caminho[0] == '\0')
        return SAVE_ERRO_PARAMETRO;

    char temporario[1024];
    FILE *arquivo = NULL;
    unsigned long instante = (unsigned long)time(NULL);
    for (unsigned int i = 0; i < 64; ++i)
    {
        int tamanho = snprintf(temporario, sizeof(temporario), "%s.%lu.%u.tmp", caminho, instante, i);
        if (tamanho < 0 || (size_t)tamanho >= sizeof(temporario))
            return SAVE_ERRO_PARAMETRO;
        arquivo = fopen(temporario, "wbx");
        if (arquivo != NULL || errno != EEXIST)
            break;
    }
    if (arquivo == NULL)
        return SAVE_ERRO_ABERTURA;

    Fluxo fluxo = {.arquivo = arquivo, .crc = UINT32_MAX};
    Jogo leitura = *jogo;
    ResultadoSave resultado = processar(&fluxo, &leitura);
    if (fclose(arquivo) != 0 && resultado == SAVE_SUCESSO)
        resultado = SAVE_ERRO_ESCRITA;
    if (resultado == SAVE_SUCESSO && !publicar_arquivo(temporario, caminho))
        resultado = SAVE_ERRO_ESCRITA;
    if (resultado != SAVE_SUCESSO)
        remove(temporario);
    return resultado;
}

ResultadoSave save_sessao_carregar(Jogo *jogo, const char *caminho)
{
    if (jogo == NULL || caminho == NULL || caminho[0] == '\0')
        return SAVE_ERRO_PARAMETRO;
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL)
        return SAVE_ERRO_ABERTURA;

    Jogo copia;
    jogo_inicializar(&copia);
    Fluxo fluxo = {.arquivo = arquivo, .leitura = 1, .crc = UINT32_MAX};
    ResultadoSave resultado = processar(&fluxo, &copia);
    if (fclose(arquivo) != 0 && resultado == SAVE_SUCESSO)
        resultado = SAVE_ERRO_LEITURA;
    if (resultado == SAVE_SUCESSO)
    {
        /* Saves antigos nao tem id: o conteudo do arquivo serve de identificacao. */
        if (fluxo.versao <= SAVE_SEM_ID)
            copia.id_campanha = (int)(fluxo.crc & INT_MAX) | 1;
        int usados = jogo->id_campanha == copia.id_campanha ? jogo->desfazer_usados : 0;
        jogo_liberar(jogo);
        transferir(jogo, &copia);
        aplicar_usos(jogo, usados, caminho);
    }
    else
        jogo_liberar(&copia);
    return resultado;
}
