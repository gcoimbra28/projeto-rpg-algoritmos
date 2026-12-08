#include "jogo.h"
#include "../historico/desfazer.h"
#include "../inimigos/inimigo.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

/* Nao usa rand(): criar uma campanha nao pode mudar os sorteios do jogo. */
static int novo_id(void)
{
    static uint32_t criadas;
    uint32_t id = (uint32_t)time(NULL) * UINT32_C(2654435761) ^ (uint32_t)clock() * UINT32_C(40503);
    id = (id + ++criadas) & INT_MAX;
    return id == 0 ? 1 : (int)id;
}

void jogo_inicializar(Jogo *jogo)
{
    *jogo = (Jogo){0};
    jogo->id_campanha = novo_id();
    jogo->dificuldade = DIF_PADRAO;
    campanha_inicializar(&jogo->campanha);
    equipe_inicializar(&jogo->equipe);
    lista_inicializar(&jogo->inventario);
    log_inicializar(&jogo->historico);
}

void jogo_liberar(Jogo *jogo)
{
    if (jogo->em_batalha)
        batalha_encerrar(&jogo->batalha);
    equipe_liberar(&jogo->equipe);
    lista_liberar(&jogo->inventario);
    log_liberar(&jogo->historico);
    jogo_inicializar(jogo);
}

static void guardar(Jogo *jogo, const char *nome, int quantidade)
{
    Item item;
    if (quantidade <= 0 || !recompensas_item_por_nome(nome, &item))
        return;
    item.quantidade = quantidade;
    lista_inserir(&jogo->inventario, &item);
}

static void provisoes(Jogo *jogo)
{
    guardar(jogo, "Pocao de Cura", dificuldade(jogo->dificuldade)->pocoes);
}

void jogo_nova_aventura(Jogo *jogo)
{
    jogo_liberar(jogo);
    provisoes(jogo);
}

int jogo_definir_dificuldade(Jogo *jogo, int nivel)
{
    if (jogo->em_batalha || jogo->campanha.vitorias || jogo->campanha.derrotas ||
        nivel < 0 || nivel >= DIF_TOTAL)
        return 0;
    jogo->dificuldade = nivel;
    lista_liberar(&jogo->inventario);
    provisoes(jogo);
    return 1;
}

static void reforcar(const Jogo *jogo, Combatente *c)
{
    TipoFase fase = jogo->campanha.fases.fase_atual;
    c->atributos.hp_max = c->atributos.hp_max * dificuldade_vida(jogo->dificuldade, fase) / 100;
    c->atributos.hp = c->atributos.hp_max;
    c->atributos.ataque = c->atributos.ataque * dificuldade_ataque(jogo->dificuldade, fase) / 100;
}

int jogo_escolher_classe(Jogo *jogo, ClassePersonagem classe)
{
    if (jogo->em_batalha || jogo->campanha.vitorias)
        return 0;
    for (int i = 0; i < jogo->equipe.quantidade; ++i)
        if (jogo->equipe.membros[i].classe == classe)
            return 0;
    return equipe_adicionar(&jogo->equipe, personagem_nome_classe(classe), classe);
}

int jogo_retirar_classe(Jogo *jogo, ClassePersonagem classe)
{
    if (jogo->em_batalha || jogo->campanha.vitorias)
        return 0;
    Equipe *equipe = &jogo->equipe;
    for (int i = 0; i < equipe->quantidade; ++i)
    {
        if (equipe->membros[i].classe != classe)
            continue;
        combatente_liberar(&equipe->membros[i]);
        for (int j = i; j + 1 < equipe->quantidade; ++j)
        {
            equipe->membros[j] = equipe->membros[j + 1];
            equipe->membros[j].id = j + 1;
        }
        equipe->membros[--equipe->quantidade] = (Combatente){0};
        return 1;
    }
    return 0;
}

int jogo_iniciar_batalha(Jogo *jogo)
{
    if (jogo->em_batalha || jogo->equipe.quantidade != MAX_EQUIPE ||
        campanha_concluida(&jogo->campanha))
        return 0;

    Inimigo inimigos[MAX_INIMIGOS];
    Combatente combatentes[MAX_INIMIGOS];
    int quantidade = inimigos_gerar_fase(jogo->campanha.fases.fase_atual, inimigos);
    for (int i = 0; i < quantidade; ++i)
    {
        inimigo_para_combatente(&inimigos[i], &combatentes[i]);
        reforcar(jogo, &combatentes[i]);
    }

    int iniciou = batalha_iniciar(&jogo->batalha, &jogo->equipe, combatentes,
                                 quantidade, &jogo->inventario);
    for (int i = 0; i < quantidade; ++i)
        combatente_liberar(&combatentes[i]);
    if (!iniciou)
        return 0;

    for (int i = 0; i < jogo->equipe.quantidade; ++i)
        jogo->antes_da_batalha[i] = jogo->equipe.membros[i].atributos;
    jogo->batalha.acoes_desfazer->usos = jogo->desfazer_usados;
    jogo->tem_recompensa = 0;
    jogo->em_batalha = 1;
    jogo->atual = NULL;
    jogo->turno_aliado = 0;
    return 1;
}

static void encerrar_turno(Jogo *jogo)
{
    batalha_finalizar_turno(&jogo->batalha, jogo->atual);
    jogo->atual = NULL;
    jogo->turno_aliado = 0;
}

void jogo_avancar_turno(Jogo *jogo)
{
    if (!jogo->em_batalha || jogo->turno_aliado ||
        batalha_verificar_estado(&jogo->batalha) != BATALHA_EM_ANDAMENTO)
        return;

    Batalha *b = &jogo->batalha;
    jogo->atual = batalha_proximo_turno(b);
    if (jogo->atual == NULL)
        return;
    if (batalha_preparar_turno(b, jogo->atual))
    {
        if (jogo->atual->time == TIME_ALIADO)
        {
            jogo->turno_aliado = 1;
            return;
        }
        batalha_acao_inimiga(b, jogo->atual);
    }
    encerrar_turno(jogo);
}

/* Executa a acao do aliado atual. Retorna 0 se ela nao for permitida. */
static int executar_acao(Jogo *jogo, AcaoJogo acao, Combatente *alvo, int habilidade, const char *item)
{
    Combatente *atual = jogo->atual;
    Batalha *b = &jogo->batalha;
    switch (acao)
    {
    case JOGO_ATACAR:
        for (int i = 0; i < b->qtd_inimigos; ++i)
            if (alvo == &b->inimigos[i] && combatente_esta_vivo(alvo))
            {
                batalha_atacar(b, atual, alvo, NULL);
                return 1;
            }
        return 0;
    case JOGO_DEFENDER: return batalha_adotar_postura(b, atual, POSTURA_DEFESA);
    case JOGO_ESQUIVAR: return batalha_adotar_postura(b, atual, POSTURA_ESQUIVA);
    case JOGO_HABILIDADE: return batalha_usar_habilidade(b, atual, habilidade, alvo, NULL) >= 0;
    case JOGO_USAR_ITEM: return batalha_usar_item(b, atual, item);
    default: return 0;
    }
}

/* Fotografa a batalha, age e so guarda a fotografia se a acao valeu. */
int jogo_agir(Jogo *jogo, AcaoJogo acao, Combatente *alvo, int habilidade, const char *item)
{
    if (!jogo->em_batalha || !jogo->turno_aliado || jogo->atual == NULL ||
        batalha_verificar_estado(&jogo->batalha) != BATALHA_EM_ANDAMENTO)
        return 0;

    EstadoBatalha antes;
    if (!desfazer_capturar(&antes, &jogo->batalha, jogo->atual))
        return 0;
    const Item *gasto = acao == JOGO_USAR_ITEM ? lista_buscar(&jogo->inventario, item) : NULL;
    if (gasto != NULL)
    {
        antes.item = *gasto;
        antes.item.quantidade = 1;
    }
    if (!executar_acao(jogo, acao, alvo, habilidade, item))
    {
        desfazer_descartar(&antes);
        return 0;
    }
    desfazer_empilhar(jogo->batalha.acoes_desfazer, &antes);
    encerrar_turno(jogo);
    return 1;
}

/* Volta no tempo: a batalha inteira retorna ao momento em que o ultimo aliado ia agir. */
int jogo_desfazer(Jogo *jogo)
{
    if (!jogo->em_batalha ||
        !desfazer_acoes_aplicar(jogo->batalha.acoes_desfazer, &jogo->batalha))
        return 0;
    jogo->desfazer_usados = jogo->batalha.acoes_desfazer->usos;
    jogo->atual = jogo->batalha.no_atual->participante;
    jogo->turno_aliado = 1;
    return 1;
}

/* Depois do chefe final não há itens: a aventura acabou. */
static void premiar_itens(Jogo *jogo, int sorte, unsigned int classes)
{
    Recompensa r = recompensas_sortear(jogo->campanha.fases.fase_atual, sorte);
    Item item;
    if (recompensas_sortear_item(r.tipo, classes, &item) && lista_inserir(&jogo->inventario, &item))
    {
        jogo->recompensa = item;
        jogo->tem_recompensa = 1;
        log_registrar(&jogo->batalha.historico, jogo->batalha.turno_atual,
                      LOG_RECOMPENSA, NULL, NULL, item.nome, item.quantidade, 0);
    }
    /* A vida e a mana não voltam sozinhas, então toda vitória rende suprimentos. */
    int pocoes = dificuldade(jogo->dificuldade)->pocoes;
    guardar(jogo, "Pocao de Cura", pocoes);
    guardar(jogo, "Poção de Mana", pocoes);
    guardar(jogo, "Pena de Fênix", 1);
}

static void premiar(Jogo *jogo)
{
    int sorte = 0;
    unsigned int classes = 0;
    for (int i = 0; i < jogo->equipe.quantidade; ++i)
    {
        Combatente *c = &jogo->equipe.membros[i];
        sorte += combatente_sorte(c);
        classes |= 1U << c->classe;
        ++c->nivel;
        for (int h = 0; h < c->qtd_habilidades; ++h)
            if (!c->habilidades[h].desbloqueada && c->nivel >= c->habilidades[h].nivel_minimo)
                log_registrar(&jogo->batalha.historico, jogo->batalha.turno_atual, LOG_RECOMPENSA,
                              c->nome, NULL, c->habilidades[h].nome, c->nivel, 0);
        combatente_atualizar_habilidades(c);
    }
    jogo->equipe.pontos_atributo += 2;

    if (jogo->campanha.fases.fase_atual != FASE_BOSS)
        premiar_itens(jogo, sorte / jogo->equipe.quantidade, classes);
    log_registrar(&jogo->batalha.historico, jogo->batalha.turno_atual,
                  LOG_RECOMPENSA, NULL, NULL, "Pontos de atributo recebidos", 2, 0);
    equipe_limpar_combate(&jogo->equipe);
}

static void restaurar_derrota(Jogo *jogo)
{
    equipe_restaurar(&jogo->equipe);
    for (int i = 0; i < jogo->equipe.quantidade; ++i)
    {
        Combatente *c = &jogo->equipe.membros[i];
        c->atributos = jogo->antes_da_batalha[i];
        c->vivo = c->atributos.hp > 0;
    }
}

static void reiniciar_equipe(Jogo *jogo)
{
    for (int i = 0; i < jogo->equipe.quantidade; ++i)
    {
        Combatente *c = &jogo->equipe.membros[i];
        ClassePersonagem classe = c->classe;
        combatente_liberar(c);
        combatente_inicializar(c, i + 1, personagem_nome_classe(classe), classe, TIME_ALIADO);
    }
    jogo->equipe.pontos_atributo = 0;
    jogo->desfazer_usados = 0;
    jogo->id_campanha = novo_id();
    lista_liberar(&jogo->inventario);
    provisoes(jogo);
}

int jogo_concluir_batalha(Jogo *jogo)
{
    if (!jogo->em_batalha)
        return 0;
    Batalha *b = &jogo->batalha;
    SituacaoBatalha estado = batalha_verificar_estado(b);
    if (estado == BATALHA_EM_ANDAMENTO)
        return 0;

    if (estado == BATALHA_VITORIA)
    {
        premiar(jogo);
        jogo->resultado = campanha_registrar_vitoria(&jogo->campanha);
    }
    else
    {
        restaurar_derrota(jogo);
        jogo->resultado = campanha_registrar_derrota(&jogo->campanha);
        if (jogo->resultado == CAMPANHA_REINICIADA)
            reiniciar_equipe(jogo);
    }

    log_registrar(&b->historico, b->turno_atual, LOG_FIM_BATALHA, NULL, NULL,
                  estado == BATALHA_VITORIA ? "Vitória da equipe" : "Derrota da equipe", 0, 0);
    log_anexar(&jogo->historico, &b->historico);
    batalha_encerrar(b);
    jogo->em_batalha = 0;
    jogo->turno_aliado = 0;
    jogo->atual = NULL;
    return 1;
}

static Combatente *membro_disponivel(Jogo *jogo, int membro)
{
    if (jogo->em_batalha || membro < 0 || membro >= jogo->equipe.quantidade)
        return NULL;
    return &jogo->equipe.membros[membro];
}

int jogo_equipar(Jogo *jogo, int membro, const char *nome)
{
    Combatente *c = membro_disponivel(jogo, membro);
    Item *encontrado = lista_buscar(&jogo->inventario, nome);
    if (c == NULL || encontrado == NULL || encontrado->tipo < ARMA || encontrado->tipo > EQUIPAMENTO ||
        !recompensas_classe_pode_usar(encontrado->nome, c->classe))
        return 0;

    Item novo = *encontrado;
    const Item *antigo = NULL;
    if (novo.tipo == ARMA && c->tem_arma)
        antigo = &c->arma;
    if (novo.tipo == ARMADURA && c->tem_armadura)
        antigo = &c->armadura;
    if (novo.tipo == EQUIPAMENTO && c->tem_acessorio)
        antigo = &c->acessorio;

    if (antigo != NULL && !lista_inserir(&jogo->inventario, antigo))
        return 0;
    if (!lista_consumir(&jogo->inventario, novo.nome))
        return 0;

    return combatente_equipar(c, &novo, NULL, NULL);
}

int jogo_usar_item(Jogo *jogo, int membro, const char *nome)
{
    Combatente *c = membro_disponivel(jogo, membro);
    Item *item = lista_buscar(&jogo->inventario, nome);
    if (c == NULL || item == NULL)
        return 0;
    if (item->tipo == REVIVER)
        return !combatente_esta_vivo(c) && lista_consumir(&jogo->inventario, nome) &&
               combatente_alterar_hp(c, combatente_hp_max(c) / 2);
    if (item->tipo != POCAO || !combatente_esta_vivo(c))
        return 0;
    Item uso = *item;
    if ((uso.recupera_hp <= 0 || c->atributos.hp >= combatente_hp_max(c)) &&
        (uso.recupera_mana <= 0 || c->atributos.mp >= combatente_mp_max(c)))
        return 0;
    if (!lista_consumir(&jogo->inventario, uso.nome))
        return 0;
    combatente_alterar_hp(c, uso.recupera_hp);
    combatente_alterar_mp(c, uso.recupera_mana);
    return 1;
}

int jogo_distribuir_ponto(Jogo *jogo, int membro, TipoAtributo atributo)
{
    Combatente *c = membro_disponivel(jogo, membro);
    if (jogo->equipe.pontos_atributo <= 0 || !combatente_distribuir_atributo(c, atributo, 1))
        return 0;
    --jogo->equipe.pontos_atributo;
    return 1;
}

int jogo_desbloquear(Jogo *jogo, int membro, int habilidade)
{
    Combatente *c = membro_disponivel(jogo, membro);
    return c != NULL && habilidade >= 0 && habilidade < c->qtd_habilidades &&
           c->nivel >= c->habilidades[habilidade].nivel_minimo &&
           combatente_desbloquear_habilidade(c, habilidade);
}

const char *jogo_nome_fase(TipoFase fase)
{
    switch (fase)
    {
    case FASE_1: return "Bosque dos Goblins";
    case FASE_2: return "Ruínas do Vale";
    case FASE_3: return "Floresta Sombria";
    case FASE_BOSS: return "Fortaleza do Chefe";
    default: return "Fase desconhecida";
    }
}
