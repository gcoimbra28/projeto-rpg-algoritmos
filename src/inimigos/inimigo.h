#ifndef INIMIGO_H
#define INIMIGO_H
#include "../campanha/fases.h"

#include "../personagens/personagens.h"

/*
 * inimigo.h
 * Tipos, atributos e criacao de inimigos do RPG.
 * Cada inimigo pode ser "promovido" a Combatente para entrar na fila.
 */

#define INIMIGO_NOME_MAX 50

typedef enum {
    INIM_GOBLIN = 1,
    INIM_ORC,
    INIM_ESQUELETO,
    INIM_MAGO_SOMBRIO,
    INIM_LOBISOMEM,
    INIM_BOSS
} TipoInimigo;

typedef struct Inimigo {
    TipoInimigo tipo;
    char nome[INIMIGO_NOME_MAX];

    int hp_max;
    int mana_max;
    int velocidade;
    int inteligencia;
    int sorte;
    int ataque_base;
    int defesa_base;

    int nivel;          /* escala de dificuldade */
    int recompensa_xp;  /* xp concedido ao derrotar */
} Inimigo;

/* Preenche um Inimigo com stats padrao do tipo (e opcionalmente escala por nivel). */
void inimigo_criar(Inimigo *out, TipoInimigo tipo, int nivel);

/* Cria varios inimigos de um tipo (ex.: fase com N goblins). */
void inimigo_criar_grupo(Inimigo *vetor, int quantidade, TipoInimigo tipo, int nivel_base);

/* Converte Inimigo -> Combatente (para entrar na fila de iniciativa). */
void inimigo_para_combatente(const Inimigo *inimigo, Combatente *out);

/* Nome legivel do tipo (para log / interface). */
const char *inimigo_nome_tipo(TipoInimigo tipo);
int inimigos_gerar_fase(TipoFase fase, Inimigo inimigos[MAX_INIMIGOS]);

#endif /* INIMIGO_H */
