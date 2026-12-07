
#ifndef RECOMPENSAS_H
#define RECOMPENSAS_H

#include "fases.h"
#include "../estruturas/lista.h"

// Limites provisorios do atributo Sorte
#define SORTE_MINIMA 0
#define SORTE_MAXIMA 100

// Tipos de recompensas disponiveis
typedef enum {
    RECOMPENSA_NENHUMA = 0,
    RECOMPENSA_POCAO,
    RECOMPENSA_EQUIPAMENTO,
    RECOMPENSA_ARMA,
    RECOMPENSA_LENDARIA
} TipoRecompensa;

// Estrutura de uma recompensa
typedef struct {
    TipoRecompensa tipo;
    int quantidade;
} Recompensa;

// Probabilidades de cada tipo de recompensa
typedef struct {
    int pocao;
    int equipamento;
    int arma;
    int lendaria;
} ProbabilidadesRecompensa;

// Calcula as probabilidades com base na Sorte
ProbabilidadesRecompensa recompensas_probabilidades(
    int sorte
);

// Sorteia uma recompensa considerando a fase e a Sorte
Recompensa recompensas_sortear(
    TipoFase fase,
    int sorte
);

// Determina a recompensa a partir de um valor de sorteio
Recompensa recompensas_determinar(
    TipoFase fase,
    int sorte,
    int valor_sorteio
);

// Retorna o nome do tipo de recompensa
const char *recompensas_nome(TipoRecompensa tipo);

// Cria um item concreto a partir do tipo de recompensa
int recompensas_criar_item(TipoRecompensa tipo, Item *item);

// Cria um item do catalogo pelo nome
int recompensas_item_por_nome(const char *nome, Item *item);

// Sorteia um item do tipo que alguma das classes (bits) possa usar
int recompensas_sortear_item(TipoRecompensa tipo, unsigned int classes, Item *item);

// Diz se a classe pode equipar o item (armas e armaduras tem restricao)
int recompensas_classe_pode_usar(const char *nome, int classe);

#endif
