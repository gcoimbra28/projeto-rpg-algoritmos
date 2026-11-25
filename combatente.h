#ifndef COMBATENTE_H
#define COMBATENTE_H

#include <stdbool.h>

/*
 * combatente.h
 * Estrutura comum a personagens e inimigos durante a batalha.
 * A fila de iniciativa (fila.h) usa apenas ponteiro para Combatente
 * (typedef struct Combatente Combatente;), por isso a definicao completa
 * fica neste modulo, de responsabilidade do sistema de combate.
 *
 * NAO altera fila.h / lista.h / pilha.h / desfazer.h.
 */

#define COMBATENTE_NOME_MAX 50

typedef enum {
    COMB_PERSONAGEM = 0,
    COMB_INIMIGO
} TipoCombatente;

/*
 * Campos de batalha compartilhados.
 * - efeitos: ponteiro opaco para a pilha de efeitos do participante
 *   (implementacao real fica em pilha.c do colega; aqui so guardamos o handle).
 * - origem: ponteiro para Personagem ou Inimigo (modulos de outros).
 */
typedef struct Combatente {
    TipoCombatente tipo;
    char nome[COMBATENTE_NOME_MAX];

    int hp_atual;
    int hp_max;
    int mana_atual;   /* ou energia, conforme a classe/tipo */
    int mana_max;

    int velocidade;
    int inteligencia;
    int sorte;
    int ataque_base;
    int defesa_base;

    bool vivo;
    bool defendendo;  /* se escolheu defender neste turno */
    bool atordoado;   /* perde a vez enquanto durar o efeito */

    int iniciativa;   /* valor calculado no inicio da batalha */

    void *efeitos;    /* PilhaEfeitos* (definida em pilha.h do colega) */
    void *origem;     /* Personagem* ou Inimigo* */
} Combatente;

/* Inicializa campos basicos de um combatente (sem alocar efeitos). */
void combatente_inicializar(Combatente *c,
                            TipoCombatente tipo,
                            const char *nome,
                            int hp_max,
                            int mana_max,
                            int velocidade,
                            int inteligencia,
                            int sorte,
                            int ataque_base,
                            int defesa_base);

/* Consultas / atualizacoes simples */
bool combatente_esta_vivo(const Combatente *c);
void combatente_receber_dano(Combatente *c, int dano);
void combatente_curar(Combatente *c, int quantidade);
void combatente_gastar_mana(Combatente *c, int quantidade);
bool combatente_tem_mana(const Combatente *c, int quantidade);

/* Flags de estado de turno */
void combatente_set_defendendo(Combatente *c, bool valor);
void combatente_set_atordoado(Combatente *c, bool valor);
void combatente_limpar_flags_turno(Combatente *c);

/* Calcula iniciativa = velocidade + valor_aleatorio (1..20). */
int combatente_calcular_iniciativa(Combatente *c, int valor_aleatorio);

#endif /* COMBATENTE_H */
