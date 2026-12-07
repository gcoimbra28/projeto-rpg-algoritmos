#include "batalha.h"
#include "elementos.h"
#include "../historico/desfazer.h"

#include <stdio.h>
#include <stdlib.h>

static void anotar(Batalha *b, int tipo, const Combatente *ator, const Combatente *alvo,
                   const char *texto, int valor, int referencia)
{
    if (!log_registrar(&b->historico, b->turno_atual, tipo,
                       ator != NULL ? ator->nome : NULL, alvo != NULL ? alvo->nome : NULL,
                       texto, valor, referencia))
        return;
    b->historico.fim->ator_id = ator != NULL ? ator->id : 0;
    b->historico.fim->alvo_id = alvo != NULL ? alvo->id : 0;
}

static int participa(const Batalha *b, const Combatente *c)
{
    if (b == NULL || c == NULL || b->aliados == NULL)
        return 0;
    for (int i = 0; i < b->aliados->quantidade; ++i)
        if (c == &b->aliados->membros[i])
            return 1;
    for (int i = 0; i < b->qtd_inimigos; ++i)
        if (c == &b->inimigos[i])
            return 1;
    return 0;
}

static int testar_critico(const Combatente *c)
{
    int chance = 5 + combatente_sorte(c) / 2;
    return rand() % 100 < (chance > 50 ? 50 : chance);
}

static int aplicar_dano(Batalha *b, Combatente *alvo, int dano)
{
    if (alvo->esquivando)
    {
        alvo->esquivando = 0;
        if (rand() % 100 < 50)
        {
            anotar(b, LOG_ESQUIVA, alvo, NULL, "Evitou o golpe", 0, 0);
            return 0;
        }
    }
    return -combatente_alterar_hp(alvo, -dano);
}

/* Ajusta o dano pela fraqueza ou resistência do alvo. */
static int dano_elemental(const Combatente *alvo, int dano, int elemento)
{
    if (elemento_fraco(alvo, elemento))
        return dano * 3 / 2;
    if (elemento_resiste(alvo, elemento))
        return dano > 1 ? dano / 2 : 1;
    return dano;
}

static void anotar_elemento(Batalha *b, const Combatente *alvo, int elemento, int dano)
{
    if (dano > 0 && elemento_fraco(alvo, elemento))
        anotar(b, LOG_OUTRO, NULL, alvo, "Golpe na fraqueza", 0, 0);
    else if (dano > 0 && elemento_resiste(alvo, elemento))
        anotar(b, LOG_OUTRO, NULL, alvo, "Resistiu ao golpe", 0, 0);
}

static void registrar_derrota(Batalha *b, Combatente *c, int referencia)
{
    fila_remover(&b->ordem_turnos, c);
    anotar(b, LOG_DERROTA, NULL, c, "Combatente derrotado", 0, referencia);
}

static void registrar_acao(Batalha *b, RegistroAcaoDesfazer *registro)
{
    if (registro->autor->time == TIME_ALIADO)
    {
        registro->log_fim = b->historico.proxima_sequencia - 1;
        desfazer_acoes_registrar(b->acoes_desfazer, registro);
    }
}

int batalha_iniciar(Batalha *b, Equipe *aliados, const Combatente *inimigos,
                    int qtd_inimigos, ListaInventario *inventario)
{
    if (b == NULL || aliados == NULL || inimigos == NULL ||
        aliados->quantidade <= 0 || aliados->quantidade > MAX_EQUIPE ||
        qtd_inimigos <= 0 || qtd_inimigos > MAX_INIMIGOS)
        return 0;

    *b = (Batalha){.aliados = aliados, .inventario = inventario, .turno_atual = 1};
    log_inicializar(&b->historico);
    b->acoes_desfazer = malloc(sizeof(*b->acoes_desfazer));
    if (b->acoes_desfazer == NULL)
        return 0;
    desfazer_acoes_inicializar(b->acoes_desfazer);

    for (int i = 0; i < aliados->quantidade; ++i)
    {
        Combatente *c = &aliados->membros[i];
        if (combatente_esta_vivo(c) &&
            !fila_inserir_automatico(&b->ordem_turnos, c, combatente_velocidade(c)))
            goto falha;
    }

    for (int i = 0; i < qtd_inimigos; ++i)
    {
        Combatente *c = &b->inimigos[i];
        if (!combatente_clonar(&inimigos[i], c))
            goto falha;
        ++b->qtd_inimigos;
        c->id = MAX_EQUIPE + i + 1;
        if (combatente_esta_vivo(c) &&
            !fila_inserir_automatico(&b->ordem_turnos, c, combatente_velocidade(c)))
            goto falha;
    }

    anotar(b, LOG_INICIO_BATALHA, NULL, NULL, "Batalha iniciada", 0, 0);
    batalha_verificar_estado(b);
    return 1;

falha:
    batalha_encerrar(b);
    return 0;
}

void batalha_encerrar(Batalha *b)
{
    if (b == NULL)
        return;
    fila_liberar(&b->ordem_turnos);
    free(b->no_atual);
    for (int i = 0; i < b->qtd_inimigos; ++i)
        combatente_liberar(&b->inimigos[i]);
    log_liberar(&b->historico);
    free(b->acoes_desfazer);
    *b = (Batalha){0};
}

SituacaoBatalha batalha_verificar_estado(Batalha *b)
{
    if (b == NULL)
        return BATALHA_DERROTA;
    if (equipe_todos_derrotados(b->aliados))
        return b->estado = BATALHA_DERROTA;
    for (int i = 0; i < b->qtd_inimigos; ++i)
        if (combatente_esta_vivo(&b->inimigos[i]))
            return b->estado = BATALHA_EM_ANDAMENTO;
    return b->estado = BATALHA_VITORIA;
}

Combatente *batalha_proximo_turno(Batalha *b)
{
    if (b == NULL || b->estado != BATALHA_EM_ANDAMENTO)
        return NULL;
    if (b->no_atual != NULL)
        return b->no_atual->participante;
    while ((b->no_atual = fila_retirar_no(&b->ordem_turnos)) != NULL)
    {
        Combatente *c = b->no_atual->participante;
        if (combatente_esta_vivo(c))
        {
            c->defendendo = 0;
            c->esquivando = 0;
            c->turno_postura = 0;
            return c;
        }
        free(b->no_atual);
    }
    return NULL;
}

void batalha_finalizar_turno(Batalha *b, Combatente *atual)
{
    if (b == NULL || b->no_atual == NULL || b->no_atual->participante != atual)
        return;

    if (combatente_esta_vivo(atual))
        fila_anexar_no(&b->ordem_turnos, b->no_atual);
    else
        free(b->no_atual);
    b->no_atual = NULL;
    ++b->turno_atual;
    batalha_verificar_estado(b);
}

static int modificador(Combatente *c)
{
    Efeito *buff = pilha_efeito_mais_forte(&c->efeitos, FORTALECIMENTO);
    Efeito *debuff = pilha_efeito_mais_forte(&c->efeitos, ENFRAQUECIMENTO);
    return (buff != NULL ? buff->valor : 0) - (debuff != NULL ? debuff->valor : 0);
}

int batalha_ataque_efetivo(Combatente *c)
{
    if (c == NULL)
        return 0;
    int valor = combatente_ataque(c) + modificador(c);
    return valor > 1 ? valor : 1;
}

int batalha_defesa_efetiva(Combatente *c)
{
    if (c == NULL)
        return 0;
    int valor = combatente_defesa(c) + modificador(c);
    if (c->defendendo)
        valor = valor * 3 / 2;
    return valor > 0 ? valor : 0;
}

int batalha_esta_atordoado(Combatente *c)
{
    return c != NULL && pilha_efeito_mais_forte(&c->efeitos, ATORDOAMENTO) != NULL;
}

static int pulso(Batalha *b, Combatente *c, int tipo)
{
    if (!combatente_esta_vivo(c))
        return 0;
    Efeito *efeito = pilha_efeito_mais_forte(&c->efeitos, tipo);
    if (efeito == NULL)
        return 0;

    int cura = tipo == REGENERACAO;
    int delta = combatente_alterar_hp(c, cura ? efeito->valor : -efeito->valor);
    if (b != NULL && delta != 0)
    {
        int morto = !combatente_esta_vivo(c);
        int origem = desfazer_registrar_pulso(b->acoes_desfazer, c, efeito->id, delta, morto);
        anotar(b, cura ? LOG_CURA : LOG_DANO, NULL, c, efeito->nome, cura ? delta : -delta, origem);
        if (morto)
            registrar_derrota(b, c, origem);
    }
    return cura ? delta : -delta;
}

static void processar_efeitos(Batalha *b, Combatente *c, int *veneno, int *queimadura, int *cura)
{
    int dano_veneno = pulso(b, c, VENENO);
    int dano_queimadura = pulso(b, c, QUEIMADURA);
    int recuperado = pulso(b, c, REGENERACAO);
    if (combatente_esta_vivo(c))
    {
        if (b != NULL)
            for (const Efeito *e = c->efeitos.topo; e != NULL; e = e->prox)
                if (e->duracao == 1)
                    anotar(b, LOG_EFEITO_REMOVIDO, NULL, c, e->nome, 0, 0);
        pilha_atualizar(&c->efeitos);
    }

    if (veneno != NULL)
        *veneno = dano_veneno;
    if (queimadura != NULL)
        *queimadura = dano_queimadura;
    if (cura != NULL)
        *cura = recuperado;
}

void batalha_processar_efeitos(Combatente *c, int *veneno, int *queimadura, int *cura)
{
    processar_efeitos(NULL, c, veneno, queimadura, cura);
}

int batalha_preparar_turno(Batalha *b, Combatente *c)
{
    if (!participa(b, c) || !combatente_esta_vivo(c))
        return 0;
    int atordoado = batalha_esta_atordoado(c);
    processar_efeitos(b, c, NULL, NULL, NULL);
    if (atordoado && combatente_esta_vivo(c))
        anotar(b, LOG_PASSAGEM_RODADA, c, NULL, "Perdeu o turno por atordoamento", 0, 0);
    return !atordoado && combatente_esta_vivo(c) &&
           batalha_verificar_estado(b) == BATALHA_EM_ANDAMENTO;
}

int batalha_atacar(Batalha *b, Combatente *atacante, Combatente *alvo, int *critico)
{
    if (!participa(b, atacante) || !participa(b, alvo) ||
        !combatente_esta_vivo(atacante) || !combatente_esta_vivo(alvo) || atacante->time == alvo->time)
        return 0;

    RegistroAcaoDesfazer registro = {.autor = atacante, .log_inicio = b->historico.proxima_sequencia};
    AlteracaoAlvoDesfazer *delta = desfazer_alvo(&registro, alvo);
    int dano = batalha_ataque_efetivo(atacante) - batalha_defesa_efetiva(alvo) / 2;
    int acerto_critico = testar_critico(atacante);
    if (dano < 1)
        dano = 1;
    if (acerto_critico)
        dano = dano * 3 / 2;
    if (critico != NULL)
        *critico = acerto_critico;

    dano = aplicar_dano(b, alvo, dano_elemental(alvo, dano, elemento_ataque(atacante)));
    delta->variacao_hp = -dano;
    delta->morte = !combatente_esta_vivo(alvo);
    anotar(b, LOG_ATAQUE, atacante, alvo, acerto_critico ? "Ataque crítico" : "Ataque", dano, 0);
    anotar_elemento(b, alvo, elemento_ataque(atacante), dano);
    if (delta->morte)
        registrar_derrota(b, alvo, 0);
    registrar_acao(b, &registro);
    return dano;
}

void batalha_defender(Combatente *c)
{
    if (combatente_esta_vivo(c))
        c->defendendo = 1;
}

int batalha_adotar_postura(Batalha *b, Combatente *c, Postura postura)
{
    if (!participa(b, c) || !combatente_esta_vivo(c) ||
        (postura != POSTURA_DEFESA && postura != POSTURA_ESQUIVA))
        return 0;
    RegistroAcaoDesfazer registro = {.autor = c, .log_inicio = b->historico.proxima_sequencia,
                                   .turno_postura = b->turno_atual};
    desfazer_alvo(&registro, c);
    c->turno_postura = b->turno_atual;
    c->defendendo = postura == POSTURA_DEFESA;
    c->esquivando = postura == POSTURA_ESQUIVA;
    anotar(b, postura == POSTURA_DEFESA ? LOG_DEFESA : LOG_ESQUIVA, c, NULL,
           c->defendendo ? "Assumiu posição defensiva" : "Preparou esquiva", 0, 0);
    registrar_acao(b, &registro);
    return 1;
}

static TimeCombatente time_da_habilidade(const Combatente *c, const Habilidade *h)
{
    return h->tipo == HAB_CURA || h->tipo == HAB_BUFF
               ? c->time : (c->time == TIME_ALIADO ? TIME_INIMIGO : TIME_ALIADO);
}

static int alvo_valido(const Combatente *c, const Habilidade *h, const Combatente *alvo)
{
    return combatente_esta_vivo(alvo) && alvo->time == time_da_habilidade(c, h) &&
           (alvo != c || h->pode_autousar);
}

int batalha_pode_usar_habilidade(const Batalha *b, const Combatente *c,
                                int indice, const Combatente *alvo)
{
    if (!participa(b, c) || !combatente_esta_vivo(c) ||
        indice < 0 || indice >= c->qtd_habilidades)
        return 0;
    const Habilidade *h = &c->habilidades[indice];
    if (!h->desbloqueada || c->atributos.mp < h->custo_mp ||
        h->tipo < HAB_DANO_FISICO || h->tipo > HAB_DEBUFF)
        return 0;
    if (!h->alvo_em_area)
        return participa(b, alvo) && alvo_valido(c, h, alvo);

    for (int i = 0; i < b->aliados->quantidade; ++i)
        if (alvo_valido(c, h, &b->aliados->membros[i]))
            return 1;
    for (int i = 0; i < b->qtd_inimigos; ++i)
        if (alvo_valido(c, h, &b->inimigos[i]))
            return 1;
    return 0;
}

static int executar_habilidade(Batalha *b, Combatente *c, Combatente *alvo,
                               const Habilidade *h, RegistroAcaoDesfazer *registro,
                               int *critico)
{
    AlteracaoAlvoDesfazer *delta = desfazer_alvo(registro, alvo);
    int tipo = LOG_OUTRO;
    int resultado = 0;
    int hp_antes = alvo->atributos.hp;

    if (h->tipo == HAB_DANO_FISICO || h->tipo == HAB_DANO_MAGICO)
    {
        int base = h->tipo == HAB_DANO_FISICO ? batalha_ataque_efetivo(c) : combatente_inteligencia(c);
        int dano = base + h->poder - batalha_defesa_efetiva(alvo) / 2;
        if (dano < 1)
            dano = 1;
        if (testar_critico(c))
        {
            dano = dano * 3 / 2;
            if (critico != NULL)
                *critico = 1;
        }
        resultado = aplicar_dano(b, alvo, dano_elemental(alvo, dano, h->elemento));
        tipo = LOG_ATAQUE;
    }
    else if (h->tipo == HAB_CURA)
    {
        resultado = combatente_alterar_hp(alvo, h->poder + combatente_inteligencia(c) / 2);
        tipo = LOG_CURA;
    }

    delta->variacao_hp += alvo->atributos.hp - hp_antes;
    delta->morte = !combatente_esta_vivo(alvo);
    anotar(b, tipo, c, alvo, h->nome, resultado, 0);
    if (tipo == LOG_ATAQUE)
        anotar_elemento(b, alvo, h->elemento, resultado);
    if (delta->morte)
        registrar_derrota(b, alvo, 0);
    else if (h->tipo_efeito != 0 && (tipo != LOG_ATAQUE || resultado > 0))
    {
        Efeito efeito = {.duracao = h->duracao_efeito, .tipo = h->tipo_efeito, .valor = h->valor_efeito};
        snprintf(efeito.nome, sizeof(efeito.nome), "%s", h->nome);
        if (pilha_push(&alvo->efeitos, &efeito))
        {
            delta->efeito_id = alvo->efeitos.topo->id;
            anotar(b, LOG_EFEITO_APLICADO, c, alvo, h->nome, efeito.duracao, 0);
        }
    }
    return resultado;
}

int batalha_usar_habilidade(Batalha *b, Combatente *c, int indice,
                            Combatente *alvo, int *critico)
{
    if (!batalha_pode_usar_habilidade(b, c, indice, alvo))
        return -1;

    RegistroAcaoDesfazer registro = {.autor = c, .log_inicio = b->historico.proxima_sequencia};
    const Habilidade *h = &c->habilidades[indice];
    desfazer_alvo(&registro, c)->variacao_mp = combatente_alterar_mp(c, -h->custo_mp);
    if (critico != NULL)
        *critico = 0;

    int total = 0;
    if (!h->alvo_em_area)
        total = executar_habilidade(b, c, alvo, h, &registro, critico);
    else
    {
        int aliados = time_da_habilidade(c, h) == TIME_ALIADO;
        Combatente *grupo = aliados ? b->aliados->membros : b->inimigos;
        int quantidade = aliados ? b->aliados->quantidade : b->qtd_inimigos;
        for (int i = 0; i < quantidade; ++i)
            if (alvo_valido(c, h, &grupo[i]))
                total += executar_habilidade(b, c, &grupo[i], h, &registro, critico);
    }

    registrar_acao(b, &registro);
    return total;
}

int batalha_usar_item(Batalha *b, Combatente *c, const char *nome_item)
{
    if (!participa(b, c) || !combatente_esta_vivo(c) || c->time != TIME_ALIADO)
        return 0;
    Item *item = lista_buscar(b->inventario, nome_item);
    if (item == NULL || item->tipo != POCAO || item->quantidade <= 0 ||
        ((item->recupera_hp <= 0 || c->atributos.hp >= combatente_hp_max(c)) &&
         (item->recupera_mana <= 0 || c->atributos.mp >= combatente_mp_max(c))))
        return 0;

    RegistroAcaoDesfazer registro = {.autor = c, .item = *item, .log_inicio = b->historico.proxima_sequencia};
    registro.item.quantidade = 1;
    if (!lista_consumir(b->inventario, registro.item.nome))
        return 0;

    AlteracaoAlvoDesfazer *delta = desfazer_alvo(&registro, c);
    if (registro.item.recupera_hp > 0)
        delta->variacao_hp = combatente_alterar_hp(c, registro.item.recupera_hp);
    if (registro.item.recupera_mana > 0)
        delta->variacao_mp = combatente_alterar_mp(c, registro.item.recupera_mana);
    anotar(b, LOG_USO_ITEM, c, c, registro.item.nome, delta->variacao_hp, 0);
    if (delta->variacao_mp != 0)
        anotar(b, LOG_OUTRO, c, c, "Mana recuperada", delta->variacao_mp, 0);
    registrar_acao(b, &registro);
    return 1;
}

void batalha_acao_inimiga(Batalha *b, Combatente *c)
{
    if (!participa(b, c) || c->time != TIME_INIMIGO || !combatente_esta_vivo(c))
        return;

    Combatente *vivos[MAX_EQUIPE];
    int quantidade = 0;
    for (int i = 0; i < b->aliados->quantidade; ++i)
        if (combatente_esta_vivo(&b->aliados->membros[i]))
            vivos[quantidade++] = &b->aliados->membros[i];
    if (quantidade == 0)
        return;

    if (rand() % 100 < 20)
    {
        batalha_adotar_postura(b, c, POSTURA_DEFESA);
        return;
    }

    Combatente *alvo = vivos[rand() % quantidade];
    if (c->classe == CLASSE_BOSS && rand() % 100 < 35)
    {
        int indice = rand() % c->qtd_habilidades;
        if (batalha_usar_habilidade(b, c, indice, alvo, NULL) >= 0)
            return;
    }
    batalha_atacar(b, c, alvo, NULL);
}
