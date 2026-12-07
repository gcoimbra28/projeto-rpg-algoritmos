#include "batalha/elementos.h"
#include "campanha/jogo.h"
#include "historico/desfazer.h"
#include "historico/replay.h"
#include "inimigos/inimigo.h"
#include "savegame/save.h"
#include "savegame/sessao.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CONFERE(x) do { if (!(x)) { printf("    linha %d: %s\n", __LINE__, #x); return 0; } } while (0)

static int fila_vazia_e_fifo(void)
{
    Fila fila = {0};
    Combatente a = {0}, b = {0};
    CONFERE(fila_vazia(&fila) && fila_desenfileirar(&fila) == NULL);
    CONFERE(!fila_enfileirar(&fila, NULL));
    CONFERE(fila_enfileirar(&fila, &a) && fila_enfileirar(&fila, &b));
    CONFERE(fila_frente(&fila) == &a && fila_desenfileirar(&fila) == &a);
    CONFERE(fila_desenfileirar(&fila) == &b && fila.fim == NULL && fila.tamanho == 0);
    fila_liberar(&fila);
    return 1;
}

static int fila_ordem_e_rotacao(void)
{
    Fila fila = {0};
    Combatente a = {0}, b = {0}, c = {0};
    CONFERE(fila_calcular_iniciativa(INT_MAX, 20) == -1);
    CONFERE(fila_calcular_iniciativa(1, 0) == -1);
    CONFERE(fila_inserir_iniciativa(&fila, &a, 10));
    CONFERE(fila_inserir_iniciativa(&fila, &b, 20));
    CONFERE(fila_inserir_iniciativa(&fila, &c, 10));
    NoFila *no = fila_retirar_no(&fila);
    CONFERE(no->participante == &b && no->prox == NULL);
    fila_anexar_no(&fila, no);
    CONFERE(fila_frente(&fila) == &a && fila.fim == no);
    CONFERE(fila_remover(&fila, &c) && fila.tamanho == 2);
    fila_liberar(&fila);
    return 1;
}

static int lista_inventario(void)
{
    ListaInventario lista = {0};
    Item arma = {.id = 1, .nome = "Espada", .quantidade = 1, .tipo = ARMA};
    Item pocao = {.id = 2, .nome = "Antidoto", .quantidade = 1, .tipo = POCAO};
    CONFERE(!lista_consumir(&lista, "Ausente") && !lista_remover(&lista, "Ausente"));
    CONFERE(lista_inserir(&lista, &arma) && lista_inserir(&lista, &pocao));
    CONFERE(lista_inserir(&lista, &pocao) && lista.inicio->item.id == 2);
    CONFERE(lista_buscar(&lista, "antidoto")->quantidade == 2);
    CONFERE(lista_atualizar_quantidade(&lista, arma.nome, 3));
    CONFERE(lista_consumir(&lista, pocao.nome) && lista_consumir(&lista, pocao.nome));
    CONFERE(lista.inicio->item.id == 1 && lista.tamanho == 1);
    memset(arma.nome, 'x', sizeof(arma.nome));
    CONFERE(!lista_inserir(&lista, &arma));
    lista_liberar(&lista);
    CONFERE(lista.inicio == NULL && lista.tamanho == 0);
    return 1;
}

static int pilha_efeitos(void)
{
    PilhaEfeitos pilha = {0}, clone = {0};
    Efeito a = {.nome = "Veneno", .duracao = 1, .tipo = VENENO, .valor = 2};
    Efeito b = {.nome = "Cura", .duracao = 2, .tipo = REGENERACAO, .valor = 5};
    CONFERE(pilha_vazia(&pilha) && !pilha_pop(&pilha, NULL));
    CONFERE(pilha_push(&pilha, &a) && pilha_push(&pilha, &b));
    unsigned long id = pilha_topo(&pilha)->id;
    CONFERE(pilha_clonar(&pilha, &clone) && clone.topo->id == id && clone.topo != pilha.topo);
    CONFERE(pilha_remover_id(&clone, id) && clone.topo->tipo == VENENO);
    pilha_atualizar(&pilha);
    CONFERE(pilha_topo(&pilha)->duracao == 1 && !pilha_remover_tipo(&pilha, VENENO));
    CONFERE(pilha_pop(&pilha, &a) && a.id == id && pilha_vazia(&pilha));
    pilha_liberar(&clone);
    return 1;
}

static int classes_personagens(void)
{
    Equipe e = {0};
    for (int i = CLASSE_TANK; i <= CLASSE_ASSASSINO; ++i)
    {
        Habilidade habilidades[MAX_HABILIDADES];
        Atributos a = classe_atributos_base((ClassePersonagem)i);
        CONFERE(classe_eh_jogavel((ClassePersonagem)i) && a.hp == a.hp_max && a.mp_max > 0);
        CONFERE(classe_habilidades_iniciais((ClassePersonagem)i, habilidades, MAX_HABILIDADES) == 5);
        for (int h = 0; h < 5; ++h)
            CONFERE(habilidades[h].nivel_minimo == (h < 2 ? 1 : h) && habilidades[h].desbloqueada == (h < 2));
    }
    CONFERE(!equipe_adicionar(&e, "Chefe", CLASSE_BOSS));
    CONFERE(equipe_adicionar(&e, "Gael", CLASSE_ARQUEIRO));
    Combatente *c = &e.membros[0];
    CONFERE(!combatente_desbloquear_habilidade(c, -1));
    CONFERE(combatente_desbloquear_habilidade(c, 2) && !combatente_desbloquear_habilidade(c, 2));
    CONFERE(combatente_alterar_hp(c, INT_MIN) < 0 && equipe_todos_derrotados(&e));
    equipe_restaurar(&e);
    CONFERE(combatente_esta_vivo(c));
    equipe_liberar(&e);
    return 1;
}

static int equipar_e_distribuir(void)
{
    Jogo j;
    jogo_inicializar(&j);
    CONFERE(jogo_escolher_classe(&j, CLASSE_TANK));
    Item arma = {.id = 2, .nome = "Espada", .tipo = ARMA, .quantidade = 1, .bonus_ataque = 5};
    Item outra = {.id = 3, .nome = "Adaga", .tipo = ARMA, .quantidade = 1, .bonus_ataque = 8};
    Combatente *c = &j.equipe.membros[0];
    int ataque = combatente_ataque(c);
    CONFERE(lista_inserir(&j.inventario, &arma) && lista_inserir(&j.inventario, &outra));
    CONFERE(!jogo_equipar(&j, -1, arma.nome) && jogo_equipar(&j, 0, arma.nome));
    CONFERE(combatente_ataque(c) == ataque + 5 && !lista_buscar(&j.inventario, arma.nome));
    CONFERE(jogo_equipar(&j, 0, outra.nome) && lista_buscar(&j.inventario, arma.nome));
    CONFERE(combatente_ataque(c) == ataque + 8);
    CONFERE(!jogo_distribuir_ponto(&j, 0, ATRIB_HP));
    j.equipe.pontos_atributo = 1;
    CONFERE(!jogo_distribuir_ponto(&j, 0, (TipoAtributo)99));
    CONFERE(jogo_distribuir_ponto(&j, 0, ATRIB_ATAQUE) && combatente_ataque(c) == ataque + 10);
    CONFERE(!jogo_desbloquear(&j, 0, 2));
    c->nivel = 2;
    CONFERE(jogo_desbloquear(&j, 0, 2));
    jogo_liberar(&j);
    return 1;
}

static int fases_e_inimigos(void)
{
    Inimigo grupo[MAX_INIMIGOS];
    int totais[] = {5, 6, 7, 4};
    for (int i = FASE_1; i <= FASE_BOSS; ++i)
        CONFERE(inimigos_gerar_fase((TipoFase)i, grupo) == totais[i - 1]);
    CONFERE(grupo[3].tipo == INIM_BOSS && grupo[3].nivel == 4);
    CONFERE(inimigos_gerar_fase((TipoFase)0, grupo) == 0);
    return 1;
}

static int campanha_e_recompensas(void)
{
    Campanha c;
    campanha_inicializar(&c);
    CONFERE(campanha_registrar_derrota(&c) == CAMPANHA_TENTAR_NOVAMENTE);
    CONFERE(campanha_registrar_derrota(&c) == CAMPANHA_TENTAR_NOVAMENTE);
    CONFERE(campanha_registrar_derrota(&c) == CAMPANHA_REINICIADA);
    CONFERE(campanha_tentativas(&c) == MAX_TENTATIVAS && campanha_fase_atual(&c) == FASE_1);
    for (int i = 0; i < 3; ++i)
        CONFERE(campanha_registrar_vitoria(&c) == CAMPANHA_AVANCOU);
    CONFERE(campanha_registrar_vitoria(&c) == CAMPANHA_CONCLUIDA);
    CONFERE(campanha_registrar_vitoria(&c) == CAMPANHA_ERRO && save_validar(&c));
    ProbabilidadesRecompensa p = recompensas_probabilidades(55);
    CONFERE(p.pocao + p.equipamento + p.arma + p.lendaria == 100);
    Item item;
    CONFERE(recompensas_criar_item(RECOMPENSA_LENDARIA, &item) && item.bonus_ataque > 0);
    return 1;
}

static int formar(Jogo *j)
{
    jogo_inicializar(j);
    jogo_nova_aventura(j);
    for (int i = 0; i < MAX_EQUIPE; ++i)
        if (!jogo_escolher_classe(j, (ClassePersonagem)i))
            return 0;
    return 1;
}

static int batalha_alvos_e_mana(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Batalha *b = &j.batalha;
    Combatente *mago = &j.equipe.membros[4];
    Combatente *alvo = &b->inimigos[0];
    CONFERE(alvo->id != b->inimigos[1].id);
    CONFERE(batalha_atacar(b, mago, mago, NULL) == 0);
    CONFERE(batalha_usar_habilidade(b, mago, -1, alvo, NULL) == -1);
    CONFERE(batalha_usar_habilidade(b, mago, 0, mago, NULL) == -1);
    mago->atributos.mp = 0;
    CONFERE(batalha_usar_habilidade(b, mago, 0, alvo, NULL) == -1 && alvo->atributos.hp == alvo->atributos.hp_max);
    CONFERE(!batalha_usar_item(b, mago, "Inexistente"));
    jogo_liberar(&j);
    return 1;
}

static int desfazer_acao_inimiga_preservada(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Batalha *b = &j.batalha;
    Combatente *atacante = &j.equipe.membros[3];
    Combatente *alvo = &b->inimigos[0];
    Combatente *aliado = &j.equipe.membros[1];
    int hp = alvo->atributos.hp;
    CONFERE(batalha_atacar(b, atacante, alvo, NULL) > 0);
    int ataque = b->historico.fim->sequencia;
    CONFERE(batalha_atacar(b, &b->inimigos[1], aliado, NULL) > 0);
    int hp_aliado = aliado->atributos.hp;
    int inimigo = b->historico.fim->sequencia;
    CONFERE(jogo_desfazer(&j));
    CONFERE(alvo->atributos.hp == hp && aliado->atributos.hp == hp_aliado);
    CONFERE(log_buscar(&b->historico, ataque)->desfeito);
    CONFERE(!log_buscar(&b->historico, inimigo)->desfeito);
    jogo_liberar(&j);
    return 1;
}

static int desfazer_area_e_ressurreicao(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Batalha *b = &j.batalha;
    Combatente *mago = &j.equipe.membros[4];
    int mp = mago->atributos.mp;
    CONFERE(combatente_desbloquear_habilidade(mago, 3));
    b->inimigos[0].atributos.hp = 1;
    CONFERE(batalha_usar_habilidade(b, mago, 3, NULL, NULL) > 0);
    CONFERE(!combatente_esta_vivo(&b->inimigos[0]) && b->ordem_turnos.tamanho < 10);
    CONFERE(jogo_desfazer(&j));
    CONFERE(mago->atributos.mp == mp && b->inimigos[0].atributos.hp == 1);
    CONFERE(b->ordem_turnos.tamanho == 10 && batalha_verificar_estado(b) == BATALHA_EM_ANDAMENTO);
    jogo_liberar(&j);
    return 1;
}

static int desfazer_efeito_expirado(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Batalha *b = &j.batalha;
    Combatente *mago = &j.equipe.membros[4];
    Combatente *inimigo = &b->inimigos[0];
    inimigo->atributos.hp = inimigo->atributos.hp_max = 200;
    CONFERE(batalha_usar_habilidade(b, mago, 0, inimigo, NULL) > 0);
    CONFERE(batalha_preparar_turno(b, inimigo));
    CONFERE(batalha_preparar_turno(b, inimigo) && pilha_vazia(&inimigo->efeitos));
    CONFERE(jogo_desfazer(&j) && inimigo->atributos.hp == 200);
    jogo_liberar(&j);
    return 1;
}

static int desfazer_item_e_limite(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Batalha *b = &j.batalha;
    Combatente *c = &j.equipe.membros[1];
    CONFERE(batalha_adotar_postura(b, c, POSTURA_DEFESA));
    CONFERE(batalha_adotar_postura(b, &j.equipe.membros[2], POSTURA_ESQUIVA));
    int hp = c->atributos.hp - 30;
    c->atributos.hp = hp;
    c->atributos.mp = 0;
    int quantidade = j.inventario.inicio->item.quantidade;
    CONFERE(batalha_usar_item(b, c, j.inventario.inicio->item.nome));
    CONFERE(c->atributos.hp > hp && j.inventario.inicio->item.quantidade == quantidade - 1);
    CONFERE(jogo_desfazer(&j) && c->atributos.hp == hp && c->atributos.mp == 0);
    CONFERE(j.inventario.inicio->item.quantidade == quantidade);
    CONFERE(jogo_desfazer(&j) && !j.equipe.membros[2].esquivando);
    CONFERE(jogo_desfazer(&j) && !c->defendendo && !jogo_desfazer(&j));
    CONFERE(b->acoes_desfazer->usos == 3);
    jogo_liberar(&j);
    return 1;
}

static int atordoamento_um_turno(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Combatente *c = &j.equipe.membros[0];
    Efeito e = {.nome = "Atordoamento", .duracao = 1, .tipo = ATORDOAMENTO};
    CONFERE(pilha_push(&c->efeitos, &e));
    CONFERE(!batalha_preparar_turno(&j.batalha, c));
    CONFERE(pilha_vazia(&c->efeitos) && batalha_preparar_turno(&j.batalha, c));
    jogo_liberar(&j);
    return 1;
}

static int campanha_integrada(void)
{
    Jogo j;
    CONFERE(formar(&j));
    CONFERE(!jogo_escolher_classe(&j, CLASSE_ASSASSINO));
    for (int fase = FASE_1; fase <= FASE_BOSS; ++fase)
    {
        CONFERE(jogo_iniciar_batalha(&j));
        int passos = 0;
        while (batalha_verificar_estado(&j.batalha) == BATALHA_EM_ANDAMENTO && passos++ < 150)
        {
            jogo_avancar_turno(&j);
            if (!j.turno_aliado)
                continue;
            j.atual->atributos.ataque = 500;
            j.atual->atributos.hp = combatente_hp_max(j.atual);
            for (int i = 0; i < j.batalha.qtd_inimigos; ++i)
                if (combatente_esta_vivo(&j.batalha.inimigos[i]))
                {
                    CONFERE(jogo_agir(&j, JOGO_ATACAR, &j.batalha.inimigos[i], 0, NULL));
                    break;
                }
        }
        CONFERE(j.batalha.estado == BATALHA_VITORIA);
        /* vida e mana ficam como terminaram; o chefe final não dá itens */
        j.equipe.membros[0].atributos.hp = 37;
        j.equipe.membros[0].vivo = 1;
        j.equipe.membros[0].atributos.mp = 5;
        int itens = 0, depois = 0;
        for (const NoItem *n = j.inventario.inicio; n != NULL; n = n->prox)
            itens += n->item.quantidade;
        CONFERE(jogo_concluir_batalha(&j));
        for (const NoItem *n = j.inventario.inicio; n != NULL; n = n->prox)
            depois += n->item.quantidade;
        CONFERE(j.equipe.membros[0].atributos.hp == 37 && j.equipe.membros[0].atributos.mp == 5);
        CONFERE(fase == FASE_BOSS ? depois == itens && !j.tem_recompensa : depois > itens);
        for (int i = 0; i < MAX_EQUIPE; ++i)
            for (int h = 0; h < j.equipe.membros[i].qtd_habilidades; ++h)
                CONFERE(j.equipe.membros[i].habilidades[h].desbloqueada ==
                        (j.equipe.membros[i].nivel >= j.equipe.membros[i].habilidades[h].nivel_minimo));
        CONFERE(j.campanha.vitorias == fase && j.equipe.membros[0].nivel == fase + 1);
    }
    for (int i = 0; i < MAX_EQUIPE; ++i)
        for (int h = 0; h < j.equipe.membros[i].qtd_habilidades; ++h)
            CONFERE(j.equipe.membros[i].habilidades[h].desbloqueada);
    CONFERE(campanha_concluida(&j.campanha) && !jogo_iniciar_batalha(&j));
    CONFERE(j.historico.quantidade > 20 && j.historico.fim->tipo == LOG_FIM_BATALHA);
    jogo_liberar(&j);
    return 1;
}

static int replay_navegacao(void)
{
    LogBatalha log, segundo;
    log_inicializar(&log);
    log_inicializar(&segundo);
    CONFERE(log_registrar(&log, 1, LOG_ATAQUE, "Gael", "Goblin", "Flecha", 12, 0));
    CONFERE(log_registrar(&segundo, 2, LOG_ATAQUE, "Chefe", "Gael", "Ataque", 5, 0));
    CONFERE(log_registrar_desfazer(&segundo, 3, "Gael", 1));
    log_anexar(&log, &segundo);
    CONFERE(log.quantidade == 3 && log.fim->referencia == 2 && segundo.inicio == NULL);
    Replay replay;
    CONFERE(!replay_iniciar(&replay, &segundo));
    CONFERE(replay_iniciar(&replay, &log));
    CONFERE(replay_proximo(&replay) == log.inicio && replay.reproduzindo);
    replay_alternar_pausa(&replay);
    CONFERE(!replay.reproduzindo && replay_proximo(&replay) == log.inicio->prox);
    CONFERE(replay_proximo(&replay) == log.fim && replay_finalizado(&replay));
    CONFERE(replay_anterior(&replay) == log.fim->anterior && !replay_finalizado(&replay));
    replay_reiniciar(&replay);
    CONFERE(replay_atual(&replay) == NULL && replay_proximo(&replay) == log.inicio);
    CONFERE(log.quantidade == 3 && log.fim->referencia == 2);
    replay_finalizar(&replay);
    log_liberar(&log);
    return 1;
}

static int salvar_recuperar_sessao(void)
{
    const char *caminho = "build/teste-sessao.dat";
    Jogo j, lido;
    CONFERE(formar(&j));
    jogo_inicializar(&lido);
    CONFERE(campanha_registrar_derrota(&j.campanha) == CAMPANHA_TENTAR_NOVAMENTE);
    CONFERE(campanha_registrar_vitoria(&j.campanha) == CAMPANHA_AVANCOU);
    for (int i = 0; i < j.equipe.quantidade; ++i)
        j.equipe.membros[i].nivel = 2;
    j.equipe.pontos_atributo = 2;
    Combatente *c = &j.equipe.membros[0];
    c->atributos.hp -= 16;
    c->atributos.mp -= 10;
    CONFERE(jogo_desbloquear(&j, 0, 2));
    CONFERE(jogo_distribuir_ponto(&j, 0, ATRIB_ATAQUE));
    Item i;
    CONFERE(recompensas_criar_item(RECOMPENSA_LENDARIA, &i));
    CONFERE(lista_inserir(&j.inventario, &i) && jogo_equipar(&j, 0, i.nome));
    CONFERE(log_registrar(&j.historico, 1, LOG_RECOMPENSA, NULL, NULL, i.nome, 1, 0));
    j.tem_recompensa = 1;
    j.recompensa = i;
    j.resultado = CAMPANHA_AVANCOU;
    CONFERE(save_sessao_gravar(&j, caminho) == SAVE_SUCESSO);
    c->atributos.hp--;
    CONFERE(save_sessao_gravar(&j, caminho) == SAVE_SUCESSO);
    CONFERE(save_sessao_carregar(&lido, caminho) == SAVE_SUCESSO);
    Combatente *d = &lido.equipe.membros[0];
    CONFERE(lido.campanha.vitorias == 1 && lido.campanha.derrotas == 1);
    CONFERE(lido.campanha.fases.fase_atual == FASE_2 && lido.campanha.tentativas_restantes == 2);
    CONFERE(d->nivel == 2 && d->atributos.hp == c->atributos.hp && d->atributos.mp == c->atributos.mp);
    CONFERE(d->tem_arma && d->habilidades[2].desbloqueada && combatente_ataque(d) == combatente_ataque(c));
    CONFERE(lido.inventario.inicio->item.quantidade == 3 && lido.equipe.pontos_atributo == 1);
    CONFERE(lido.historico.quantidade == 1 && lido.tem_recompensa && strcmp(lido.recompensa.nome, i.nome) == 0);
    jogo_liberar(&j);
    jogo_liberar(&lido);
    remove(caminho);
    return 1;
}

/* Desfazer no meio da luta, salvar, carregar: a batalha continua igual. */
static int salvar_batalha_com_desfazer(void)
{
    const char *caminho = "build/teste-batalha.dat";
    Jogo j, lido;
    CONFERE(formar(&j));
    jogo_inicializar(&lido);
    CONFERE(jogo_iniciar_batalha(&j));
    int acoes = 0;
    while (acoes < 4)
    {
        jogo_avancar_turno(&j);
        if (!j.turno_aliado)
            continue;
        Combatente *alvo = NULL;
        for (int i = 0; i < j.batalha.qtd_inimigos; ++i)
            if (combatente_esta_vivo(&j.batalha.inimigos[i]))
                alvo = &j.batalha.inimigos[i];
        int habilidade = j.atual->classe == CLASSE_MAGO ? 0 : 1;
        if (!jogo_agir(&j, JOGO_HABILIDADE, alvo, habilidade, NULL))
            CONFERE(jogo_agir(&j, JOGO_ATACAR, alvo, 0, NULL));
        ++acoes;
    }
    CONFERE(jogo_desfazer(&j));
    while (!j.turno_aliado)
        jogo_avancar_turno(&j);

    CONFERE(save_sessao_gravar(&j, caminho) == SAVE_SUCESSO);
    CONFERE(save_sessao_carregar(&lido, caminho) == SAVE_SUCESSO);
    CONFERE(lido.em_batalha && lido.turno_aliado && lido.atual == &lido.equipe.membros[j.atual->id - 1]);
    CONFERE(lido.batalha.turno_atual == j.batalha.turno_atual);
    CONFERE(lido.batalha.acoes_desfazer->usos == 1);
    CONFERE(lido.batalha.acoes_desfazer->quantidade == j.batalha.acoes_desfazer->quantidade);
    CONFERE(lido.batalha.historico.quantidade == j.batalha.historico.quantidade);
    const NoFila *a = j.batalha.ordem_turnos.inicio, *b = lido.batalha.ordem_turnos.inicio;
    for (; a != NULL; a = a->prox, b = b->prox)
        CONFERE(b != NULL && a->participante->id == b->participante->id);
    CONFERE(b == NULL);

    /* O segundo desfazer dá o mesmo resultado na partida original e na carregada. */
    CONFERE(jogo_desfazer(&j) && jogo_desfazer(&lido));
    for (int i = 0; i < j.batalha.qtd_inimigos; ++i)
        CONFERE(j.batalha.inimigos[i].atributos.hp == lido.batalha.inimigos[i].atributos.hp &&
                (j.batalha.inimigos[i].efeitos.topo == NULL) == (lido.batalha.inimigos[i].efeitos.topo == NULL));
    for (int i = 0; i < MAX_EQUIPE; ++i)
        CONFERE(j.equipe.membros[i].atributos.hp == lido.equipe.membros[i].atributos.hp &&
                j.equipe.membros[i].atributos.mp == lido.equipe.membros[i].atributos.mp);

    /* Carregar por cima de uma batalha em andamento também funciona. */
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_SUCESSO && j.em_batalha);
    for (int i = 0; i < 500 && batalha_verificar_estado(&j.batalha) == BATALHA_EM_ANDAMENTO; ++i)
    {
        jogo_avancar_turno(&j);
        for (int k = 0; j.turno_aliado && k < j.batalha.qtd_inimigos; ++k)
            jogo_agir(&j, JOGO_ATACAR, &j.batalha.inimigos[k], 0, NULL);
    }
    CONFERE(jogo_concluir_batalha(&j));
    jogo_liberar(&j);
    jogo_liberar(&lido);
    remove(caminho);
    return 1;
}

/* Os usos do desfazer valem para a fase: save e nova tentativa não devolvem. */
static int desfazer_usos_mantidos(void)
{
    const char *caminho = "build/teste-usos.dat";
    Jogo j, lido;
    CONFERE(formar(&j));
    jogo_inicializar(&lido);
    CONFERE(jogo_iniciar_batalha(&j));
    for (int i = 0; i < 3; ++i)
    {
        CONFERE(batalha_adotar_postura(&j.batalha, &j.equipe.membros[i], POSTURA_DEFESA));
        CONFERE(jogo_desfazer(&j));
    }
    CONFERE(save_sessao_gravar(&j, caminho) == SAVE_SUCESSO);
    CONFERE(save_sessao_carregar(&lido, caminho) == SAVE_SUCESSO);
    CONFERE(lido.batalha.acoes_desfazer->usos == 3 && !jogo_desfazer(&lido));
    CONFERE(batalha_adotar_postura(&lido.batalha, &lido.equipe.membros[0], POSTURA_DEFESA) && !jogo_desfazer(&lido));

    for (int i = 0; i < MAX_EQUIPE; ++i)
        combatente_alterar_hp(&lido.equipe.membros[i], -1000);
    CONFERE(jogo_concluir_batalha(&lido) && lido.campanha.derrotas == 1);
    CONFERE(save_sessao_gravar(&lido, caminho) == SAVE_SUCESSO);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_SUCESSO && !j.em_batalha);
    CONFERE(jogo_iniciar_batalha(&j) && j.batalha.acoes_desfazer->usos == 3);

    for (int i = 0; i < j.batalha.qtd_inimigos; ++i)
        combatente_alterar_hp(&j.batalha.inimigos[i], -5000);
    CONFERE(jogo_concluir_batalha(&j) && j.campanha.vitorias == 1);
    CONFERE(jogo_iniciar_batalha(&j) && j.batalha.acoes_desfazer->usos == 0);
    jogo_liberar(&j);
    jogo_liberar(&lido);
    remove(caminho);
    return 1;
}

static int fraquezas_dos_inimigos(void)
{
    Jogo j;
    CONFERE(formar(&j) && jogo_iniciar_batalha(&j));
    Combatente *goblin = &j.batalha.inimigos[0], *mago = &j.equipe.membros[4];
    CONFERE(elemento_fraco(goblin, ELEM_FOGO) && !elemento_fraco(goblin, ELEM_FISICO));
    CONFERE(!elemento_fraco(mago, ELEM_FOGO) && !elemento_resiste(mago, ELEM_FOGO));
    goblin->atributos.hp = goblin->atributos.hp_max = 500;
    mago->atributos.sorte = -10;   /* sem crítico */
    const Habilidade *h = &mago->habilidades[0];
    int base = combatente_inteligencia(mago) + h->poder - batalha_defesa_efetiva(goblin) / 2;
    int obtido = 0;
    for (int i = 0; i < 5 && obtido != base * 3 / 2; ++i)
        obtido = batalha_usar_habilidade(&j.batalha, mago, 0, goblin, NULL);
    CONFERE(obtido == base * 3 / 2);
    jogo_liberar(&j);
    return 1;
}

static int itens_por_classe(void)
{
    Jogo j;
    Item i;
    CONFERE(formar(&j));
    CONFERE(recompensas_item_por_nome("Arco do Caçador", &i) && lista_inserir(&j.inventario, &i));
    CONFERE(!jogo_equipar(&j, CLASSE_MAGO, i.nome) && jogo_equipar(&j, CLASSE_ARQUEIRO, i.nome));
    CONFERE(recompensas_item_por_nome("Pena de Fênix", &i) && lista_inserir(&j.inventario, &i));
    Combatente *c = &j.equipe.membros[0];
    CONFERE(!jogo_usar_item(&j, 0, i.nome) && !jogo_usar_item(&j, 0, "Pocao de Cura"));
    combatente_alterar_hp(c, -1000);
    CONFERE(!jogo_usar_item(&j, 0, "Pocao de Cura") && jogo_usar_item(&j, 0, i.nome) && combatente_esta_vivo(c));
    int hp = c->atributos.hp;
    CONFERE(jogo_usar_item(&j, 0, "Pocao de Cura") && c->atributos.hp > hp);
    for (int n = 0; n < 200; ++n)
        CONFERE(recompensas_sortear_item(RECOMPENSA_ARMA, 1U << CLASSE_HEALER, &i) &&
                recompensas_classe_pode_usar(i.nome, CLASSE_HEALER));
    jogo_liberar(&j);
    return 1;
}

static int niveis_de_dificuldade(void)
{
    int vida = 0;
    for (int nivel = 0; nivel < DIF_TOTAL; ++nivel)
    {
        Jogo j, lido;
        CONFERE(formar(&j));
        jogo_inicializar(&lido);
        CONFERE(!jogo_definir_dificuldade(&j, -1) && !jogo_definir_dificuldade(&j, DIF_TOTAL));
        CONFERE(jogo_definir_dificuldade(&j, nivel));
        CONFERE(j.inventario.inicio->item.quantidade == dificuldade(nivel)->pocoes);
        CONFERE(jogo_iniciar_batalha(&j) && !jogo_definir_dificuldade(&j, 0));
        CONFERE(j.batalha.inimigos[0].atributos.hp > vida);
        vida = j.batalha.inimigos[0].atributos.hp;
        CONFERE(save_sessao_gravar(&j, "build/teste-dif.dat") == SAVE_SUCESSO);
        CONFERE(save_sessao_carregar(&lido, "build/teste-dif.dat") == SAVE_SUCESSO && lido.dificuldade == nivel);
        jogo_liberar(&j);
        jogo_liberar(&lido);
    }
    remove("build/teste-dif.dat");
    return 1;
}

static int salvar_arquivos_invalidos(void)
{
    const char *caminho = "build/teste-invalido.dat";
    Jogo j;
    CONFERE(formar(&j));
    remove(caminho);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_ERRO_ABERTURA);
    CONFERE(save_salvar(&j.campanha, caminho) == SAVE_SUCESSO);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_ERRO_VERSAO);
    FILE *f = fopen(caminho, "wb");
    CONFERE(f != NULL && fputs("RPGS", f) >= 0 && fclose(f) == 0);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_ERRO_LEITURA);
    f = fopen(caminho, "wb");
    CONFERE(f != NULL && fputs("XXXX", f) >= 0 && fclose(f) == 0);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_ERRO_FORMATO);
    CONFERE(save_sessao_gravar(&j, caminho) == SAVE_SUCESSO);
    f = fopen(caminho, "r+b");
    CONFERE(f != NULL && fseek(f, -1, SEEK_END) == 0);
    int byte = fgetc(f);
    CONFERE(byte != EOF && fseek(f, -1, SEEK_END) == 0 && fputc(byte ^ 1, f) != EOF && fclose(f) == 0);
    CONFERE(save_sessao_carregar(&j, caminho) == SAVE_ERRO_FORMATO);
    CONFERE(j.equipe.quantidade == 5 && j.inventario.inicio->item.quantidade == 3);
    CONFERE(j.campanha.vitorias == 0 && j.campanha.tentativas_restantes == 3);
    jogo_liberar(&j);
    remove(caminho);
    return 1;
}

int main(void)
{
    const struct { const char *nome; int (*rodar)(void); } casos[] = {
        {"Fila vazia e FIFO", fila_vazia_e_fifo},
        {"Iniciativa e rotação da fila", fila_ordem_e_rotacao},
        {"Lista de inventário", lista_inventario},
        {"Pilha e clonagem de efeitos", pilha_efeitos},
        {"Classes, personagens e habilidades", classes_personagens},
        {"Equipamento e atributos", equipar_e_distribuir},
        {"Fases e inimigos", fases_e_inimigos},
        {"Campanha e recompensas", campanha_e_recompensas},
        {"Alvos, habilidades e mana", batalha_alvos_e_mana},
        {"Desfazer preserva a ação inimiga", desfazer_acao_inimiga_preservada},
        {"Desfazer área e morte", desfazer_area_e_ressurreicao},
        {"Desfazer efeito expirado", desfazer_efeito_expirado},
        {"Desfazer itens, posturas e limite", desfazer_item_e_limite},
        {"Atordoamento de um turno", atordoamento_um_turno},
        {"Quatro fases pela sessão de jogo", campanha_integrada},
        {"Histórico e navegação do replay", replay_navegacao},
        {"Save e load da sessão e substituição", salvar_recuperar_sessao},
        {"Save no meio da batalha depois de desfazer", salvar_batalha_com_desfazer},
        {"Usos do desfazer mantidos no save e na nova tentativa", desfazer_usos_mantidos},
        {"Fraquezas e resistências", fraquezas_dos_inimigos},
        {"Armas por classe, poções e Pena de Fênix", itens_por_classe},
        {"Níveis de dificuldade", niveis_de_dificuldade},
        {"Save ausente, legado, truncado e corrompido", salvar_arquivos_invalidos}
    };
    int passou = 0;
    int total = (int)(sizeof(casos) / sizeof(casos[0]));
    srand(42);
    for (int i = 0; i < total; ++i)
    {
        int resultado = casos[i].rodar();
        passou += resultado;
        printf("[%s] %s\n", resultado ? "OK" : "ERRO", casos[i].nome);
    }
    printf("%d aprovados, %d reprovados\n", passou, total - passou);
    return passou == total ? EXIT_SUCCESS : EXIT_FAILURE;
}
