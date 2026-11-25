#include "combate.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* Gera numero em [min, max]. Usa rand(); o main deve chamar srand uma vez. */
static int aleatorio(int min, int max)
{
    if (max < min) {
        int t = min; min = max; max = t;
    }
    return min + (rand() % (max - min + 1));
}

int combate_calcular_dano(const Combatente *ator,
                          const Combatente *alvo,
                          int poder_extra)
{
    if (ator == NULL || alvo == NULL || !combatente_esta_vivo(alvo))
        return 0;

    int ataque = ator->ataque_base + poder_extra;
    int defesa = alvo->defesa_base;

    if (alvo->defendendo)
        defesa += defesa / 2 + 2; /* defesa reforçada */

    int bruto = ataque - defesa / 2;
    if (bruto < 1) bruto = 1;

    /* Variacao pequena (+/- 15%) */
    int variacao = bruto / 7;
    if (variacao < 1) variacao = 1;
    bruto += aleatorio(-variacao, variacao);
    if (bruto < 1) bruto = 1;

    return bruto;
}

bool combate_tentar_esquiva(const Combatente *alvo)
{
    if (alvo == NULL || !combatente_esta_vivo(alvo))
        return false;

    /* Chance base ~10% + bonus de velocidade e sorte (cap ~45%). */
    int chance = 10 + (alvo->velocidade / 3) + (alvo->sorte / 4);
    if (chance > 45) chance = 45;
    return aleatorio(1, 100) <= chance;
}

void combate_atacar(Combatente *ator, Combatente *alvo, ResultadoAcao *res)
{
    if (res == NULL) return;
    memset(res, 0, sizeof(*res));

    if (ator == NULL || alvo == NULL) {
        snprintf(res->mensagem, sizeof res->mensagem, "Alvo ou atacante invalido.");
        return;
    }
    if (!combatente_esta_vivo(ator)) {
        snprintf(res->mensagem, sizeof res->mensagem, "%s nao pode atacar (derrotado).", ator->nome);
        return;
    }
    if (ator->atordoado) {
        snprintf(res->mensagem, sizeof res->mensagem, "%s esta atordoado e perde o turno.", ator->nome);
        return;
    }
    if (!combatente_esta_vivo(alvo)) {
        snprintf(res->mensagem, sizeof res->mensagem, "%s ja esta derrotado.", alvo->nome);
        return;
    }

    /* Esquiva */
    if (combate_tentar_esquiva(alvo)) {
        res->sucesso = true;
        res->esquivou = true;
        res->dano_causado = 0;
        snprintf(res->mensagem, sizeof res->mensagem,
                 "%s atacou %s, mas o alvo esquivou!", ator->nome, alvo->nome);
        return;
    }

    int dano = combate_calcular_dano(ator, alvo, 0);

    /* Critico: chance ligada a sorte do atacante */
    int chance_crit = 5 + ator->sorte / 2;
    if (chance_crit > 25) chance_crit = 25;
    if (aleatorio(1, 100) <= chance_crit) {
        dano = dano + dano / 2;
        res->critico = true;
    }

    combatente_receber_dano(alvo, dano);
    res->sucesso = true;
    res->dano_causado = dano;

    if (res->critico) {
        snprintf(res->mensagem, sizeof res->mensagem,
                 "%s acertou CRITICO em %s causando %d de dano! (HP restante: %d)",
                 ator->nome, alvo->nome, dano, alvo->hp_atual);
    } else {
        snprintf(res->mensagem, sizeof res->mensagem,
                 "%s atacou %s causando %d de dano. (HP restante: %d)",
                 ator->nome, alvo->nome, dano, alvo->hp_atual);
    }

    if (!combatente_esta_vivo(alvo)) {
        size_t len = strlen(res->mensagem);
        snprintf(res->mensagem + len, sizeof res->mensagem - len,
                 " %s foi derrotado!", alvo->nome);
    }
}

void combate_defender(Combatente *quem_defende, ResultadoAcao *res)
{
    if (res == NULL) return;
    memset(res, 0, sizeof(*res));

    if (quem_defende == NULL || !combatente_esta_vivo(quem_defende)) {
        snprintf(res->mensagem, sizeof res->mensagem, "Nao e possivel defender.");
        return;
    }
    if (quem_defende->atordoado) {
        snprintf(res->mensagem, sizeof res->mensagem,
                 "%s esta atordoado e nao consegue defender.", quem_defende->nome);
        return;
    }

    combatente_set_defendendo(quem_defende, true);
    res->sucesso = true;
    snprintf(res->mensagem, sizeof res->mensagem,
             "%s assume postura defensiva ate o proximo turno.", quem_defende->nome);
}

void combate_preparar_esquiva(Combatente *quem, ResultadoAcao *res)
{
    if (res == NULL) return;
    memset(res, 0, sizeof(*res));

    if (quem == NULL || !combatente_esta_vivo(quem)) {
        snprintf(res->mensagem, sizeof res->mensagem, "Nao e possivel preparar esquiva.");
        return;
    }

    /* Nesta versao a esquiva e resolvida no momento do ataque (combate_atacar).
       A acao "esquivar" no menu pode apenas informar o jogador. */
    res->sucesso = true;
    snprintf(res->mensagem, sizeof res->mensagem,
             "%s fica atento para tentar esquivar do proximo ataque.", quem->nome);
}

void combate_aplicar_efeito_simples(Combatente *alvo,
                                    int tipo_efeito,
                                    int duracao,
                                    int valor,
                                    ResultadoAcao *res)
{
    if (res == NULL) return;
    memset(res, 0, sizeof(*res));

    if (alvo == NULL || !combatente_esta_vivo(alvo)) {
        snprintf(res->mensagem, sizeof res->mensagem, "Alvo invalido para efeito.");
        return;
    }

    /*
     * Ponto de integracao com pilha.h do colega:
     *   Efeito e;
     *   strncpy(e.nome, "...", 49);
     *   e.tipo = tipo_efeito; e.duracao = duracao; e.valor = valor; e.prox = NULL;
     *   pilha_push((PilhaEfeitos*)alvo->efeitos, &e);
     *
     * Enquanto a pilha nao estiver ligada, apenas registramos a intencao.
     */
    (void)tipo_efeito;
    (void)duracao;
    (void)valor;

    res->sucesso = true;
    snprintf(res->mensagem, sizeof res->mensagem,
             "Efeito preparado sobre %s (integrar com pilha_push quando disponivel).",
             alvo->nome);
}

void combate_fim_turno(Combatente *c)
{
    if (c == NULL) return;
    combatente_limpar_flags_turno(c);
    /*
     * Futuro: chamar pilha_atualizar((PilhaEfeitos*)c->efeitos);
     * e aplicar veneno/regeneracao etc. com base nos efeitos ativos.
     */
}

bool combate_ha_vivos(Combatente *const *lista, int n)
{
    return combate_contar_vivos(lista, n) > 0;
}

int combate_contar_vivos(Combatente *const *lista, int n)
{
    if (lista == NULL || n <= 0) return 0;
    int vivos = 0;
    for (int i = 0; i < n; i++) {
        if (combatente_esta_vivo(lista[i]))
            vivos++;
    }
    return vivos;
}
