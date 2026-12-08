#ifndef DIFICULDADE_H
#define DIFICULDADE_H

#include "fases.h"

typedef enum {
    DIF_ESTAGIARIO,
    DIF_JUNIOR,
    DIF_PLENO,
    DIF_SENIOR,
    DIF_SEXTA,
    DIF_TOTAL
} NivelDificuldade;

#define DIF_PADRAO DIF_PLENO

/* Números que mudam com a dificuldade, reunidos para facilitar o equilíbrio. */
typedef struct {
    const char *nome;
    const char *descricao;
    int vida;       /* % da vida dos inimigos */
    int ataque;     /* % do ataque dos inimigos */
    int pocoes;     /* poções no início da aventura */
} Dificuldade;

const Dificuldade *dificuldade(int nivel);
/* Porcentagens já combinadas com a curva de cada fase. */
int dificuldade_vida(int nivel, TipoFase fase);
int dificuldade_ataque(int nivel, TipoFase fase);

#endif
