#include "elementos.h"
#include "../inimigos/inimigo.h"

#include <string.h>

#define BIT(e) (1U << (e))

static const struct { unsigned int fraco, resiste; } tabela[] = {
    [INIM_GOBLIN]       = {BIT(ELEM_FOGO) | BIT(ELEM_VENENO), 0},
    [INIM_ORC]          = {BIT(ELEM_GELO) | BIT(ELEM_FOGO), BIT(ELEM_VENENO)},
    [INIM_ESQUELETO]    = {BIT(ELEM_SAGRADO) | BIT(ELEM_FOGO), BIT(ELEM_VENENO) | BIT(ELEM_SOMBRA)},
    [INIM_MAGO_SOMBRIO] = {BIT(ELEM_SAGRADO) | BIT(ELEM_FISICO), BIT(ELEM_SOMBRA)},
    [INIM_LOBISOMEM]    = {BIT(ELEM_FOGO) | BIT(ELEM_VENENO), BIT(ELEM_GELO)},
    [INIM_BOSS]         = {BIT(ELEM_SAGRADO) | BIT(ELEM_GELO), BIT(ELEM_FOGO) | BIT(ELEM_SOMBRA)}
};

/* O tipo vem do começo do nome ("Orc Nv.2 #1"), que também fica no save. */
static int tipo(const Combatente *c)
{
    if (c == NULL || c->time != TIME_INIMIGO)
        return 0;
    for (int t = INIM_GOBLIN; t <= INIM_BOSS; ++t)
    {
        const char *nome = inimigo_nome_tipo((TipoInimigo)t);
        if (strncmp(c->nome, nome, strlen(nome)) == 0)
            return t;
    }
    return 0;
}

int elemento_fraco(const Combatente *c, int elemento)
{
    return (tabela[tipo(c)].fraco & BIT(elemento)) != 0;
}

int elemento_resiste(const Combatente *c, int elemento)
{
    return (tabela[tipo(c)].resiste & BIT(elemento)) != 0;
}

int elemento_ataque(const Combatente *c)
{
    if (c->classe == CLASSE_HEALER)
        return ELEM_SAGRADO;
    if (c->classe == CLASSE_MAGO)
        return ELEM_GELO;
    return tipo(c) == INIM_MAGO_SOMBRIO ? ELEM_SOMBRA : ELEM_FISICO;
}

const char *elemento_nome(int elemento)
{
    static const char *nomes[] = {"Físico", "Fogo", "Gelo", "Sagrado", "Sombra", "Veneno"};
    return elemento >= 0 && elemento < ELEM_TOTAL ? nomes[elemento] : "?";
}
