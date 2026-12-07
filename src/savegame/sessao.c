#include "sessao.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

enum { LIMITE_ATRIBUTO = 100000, LIMITE_INVENTARIO = 256, LIMITE_HISTORICO = 100000 };

typedef struct {
    FILE *arquivo;
    int leitura;
    ResultadoSave erro;
    uint32_t crc;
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
    inteiro(f, &i->tipo, POCAO, EQUIPAMENTO);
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
        for (int i = 0; i < c->qtd_habilidades; ++i)
            c->habilidades[i].desbloqueada = (bits >> i) & 1;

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
    if (f->erro != SAVE_SUCESSO)
        return f->erro;
    if (versao != SAVE_SESSAO_VERSAO)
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
    return MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporario, destino) == 0;
#endif
}

ResultadoSave save_sessao_gravar(const Jogo *jogo, const char *caminho)
{
    if (jogo == NULL || jogo->em_batalha || caminho == NULL || caminho[0] == '\0')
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
    if (jogo == NULL || jogo->em_batalha || caminho == NULL || caminho[0] == '\0')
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
        jogo_liberar(jogo);
        *jogo = copia;
    }
    else
        jogo_liberar(&copia);
    return resultado;
}
