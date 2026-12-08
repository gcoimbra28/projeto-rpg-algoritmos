#ifndef DESFAZER_H
#define DESFAZER_H

#include "../batalha/batalha.h"

#define MAX_DESFAZER 3

/* O que muda em um combatente durante a luta. */
typedef struct {
    int hp;
    int mp;
    int defendendo;
    int esquivando;
    int turno_postura;
    PilhaEfeitos efeitos;   /* copia propria */
} EstadoCombatente;

/* Fotografia da batalha no instante em que um aliado ia agir. */
typedef struct {
    Combatente *autor;      /* de quem era a vez */
    Combatente *fila[MAX_EQUIPE + MAX_INIMIGOS];
    int tamanho_fila;
    EstadoCombatente aliados[MAX_EQUIPE];
    EstadoCombatente inimigos[MAX_INIMIGOS];
    Item item;              /* item gasto na acao; quantidade 0 = nenhum */
    int turno;
    int log_inicio;         /* primeiro acontecimento depois da fotografia */
} EstadoBatalha;

/* Pilha de estados: o ultimo guardado e o primeiro a voltar (LIFO). */
typedef struct PilhaAcoesDesfazer {
    EstadoBatalha registros[MAX_DESFAZER];
    int quantidade;
    int usos;
} PilhaAcoesDesfazer;

void desfazer_acoes_inicializar(PilhaAcoesDesfazer *pilha);
void desfazer_acoes_liberar(PilhaAcoesDesfazer *pilha);

/* Fotografa a batalha. Retorna 0 se faltar memoria (nada fica alocado). */
int desfazer_capturar(EstadoBatalha *estado, const Batalha *b, Combatente *autor);
void desfazer_descartar(EstadoBatalha *estado);

/* A pilha passa a ser dona do estado. Cheia, descarta o mais antigo. */
void desfazer_empilhar(PilhaAcoesDesfazer *pilha, EstadoBatalha *estado);

int desfazer_acoes_pode_usar(const PilhaAcoesDesfazer *pilha);
/* Volta a batalha inteira ao estado do topo: a vez retorna a quem tinha agido. */
int desfazer_acoes_aplicar(PilhaAcoesDesfazer *pilha, Batalha *batalha);

#endif
