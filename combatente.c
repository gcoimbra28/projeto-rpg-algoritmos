#include "combatente.h"
#include <stdio.h>
#include <string.h>

void combatente_inicializar(Combatente *c,
                            TipoCombatente tipo,
                            const char *nome,
                            int hp_max,
                            int mana_max,
                            int velocidade,
                            int inteligencia,
                            int sorte,
                            int ataque_base,
                            int defesa_base)
{
    if (c == NULL) return;

    memset(c, 0, sizeof(*c));
    c->tipo = tipo;

    if (nome != NULL) {
        strncpy(c->nome, nome, COMBATENTE_NOME_MAX - 1);
        c->nome[COMBATENTE_NOME_MAX - 1] = '\0';
    } else {
        c->nome[0] = '\0';
    }

    c->hp_max = hp_max > 0 ? hp_max : 1;
    c->hp_atual = c->hp_max;
    c->mana_max = mana_max >= 0 ? mana_max : 0;
    c->mana_atual = c->mana_max;

    c->velocidade = velocidade;
    c->inteligencia = inteligencia;
    c->sorte = sorte;
    c->ataque_base = ataque_base;
    c->defesa_base = defesa_base;

    c->vivo = true;
    c->defendendo = false;
    c->atordoado = false;
    c->iniciativa = 0;
    c->efeitos = NULL;
    c->origem = NULL;
}

bool combatente_esta_vivo(const Combatente *c)
{
    return c != NULL && c->vivo && c->hp_atual > 0;
}

void combatente_receber_dano(Combatente *c, int dano)
{
    if (c == NULL || !c->vivo) return;
    if (dano < 0) dano = 0;

    c->hp_atual -= dano;
    if (c->hp_atual <= 0) {
        c->hp_atual = 0;
        c->vivo = false;
        c->defendendo = false;
        c->atordoado = false;
    }
}

void combatente_curar(Combatente *c, int quantidade)
{
    if (c == NULL || !c->vivo) return;
    if (quantidade < 0) quantidade = 0;

    c->hp_atual += quantidade;
    if (c->hp_atual > c->hp_max)
        c->hp_atual = c->hp_max;
}

void combatente_gastar_mana(Combatente *c, int quantidade)
{
    if (c == NULL) return;
    if (quantidade < 0) quantidade = 0;

    c->mana_atual -= quantidade;
    if (c->mana_atual < 0)
        c->mana_atual = 0;
}

bool combatente_tem_mana(const Combatente *c, int quantidade)
{
    if (c == NULL) return false;
    return c->mana_atual >= quantidade;
}

void combatente_set_defendendo(Combatente *c, bool valor)
{
    if (c != NULL) c->defendendo = valor;
}

void combatente_set_atordoado(Combatente *c, bool valor)
{
    if (c != NULL) c->atordoado = valor;
}

void combatente_limpar_flags_turno(Combatente *c)
{
    if (c == NULL) return;
    c->defendendo = false;
    /* atordoado e controlado pelos efeitos / pilha, nao limpamos aqui */
}

int combatente_calcular_iniciativa(Combatente *c, int valor_aleatorio)
{
    if (c == NULL) return 0;
    /* valor_aleatorio tipicamente 1..20, como um d20 */
    if (valor_aleatorio < 1) valor_aleatorio = 1;
    c->iniciativa = c->velocidade + valor_aleatorio;
    return c->iniciativa;
}
