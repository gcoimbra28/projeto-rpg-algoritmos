#ifndef ELEMENTOS_H
#define ELEMENTOS_H

#include "../combatente/combatente.h"

/* Fraqueza: dano x1,5. Resistência: dano pela metade. */
int elemento_fraco(const Combatente *c, int elemento);
int elemento_resiste(const Combatente *c, int elemento);
/* Elemento do ataque básico e nome para mostrar na tela. */
int elemento_ataque(const Combatente *c);
const char *elemento_nome(int elemento);

#endif
