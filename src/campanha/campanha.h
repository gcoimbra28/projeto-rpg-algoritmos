#ifndef CAMPANHA_H
#define CAMPANHA_H

#include "fases.h"

// Quantidade maxima de tentativas por campanha
#define MAX_TENTATIVAS 3

// Possiveis resultados de uma batalha
typedef enum {
    CAMPANHA_ERRO = 0,
    CAMPANHA_AVANCOU,
    CAMPANHA_TENTAR_NOVAMENTE,
    CAMPANHA_REINICIADA,
    CAMPANHA_CONCLUIDA
} ResultadoCampanha;

// Estrutura de gerenciamento da campanha
typedef struct {
    Fases fases;
    int tentativas_restantes;
    int vitorias;
    int derrotas;
} Campanha;

// Inicializa uma nova campanha
void campanha_inicializar(Campanha *campanha);

// Registra uma vitoria e avanca a campanha
ResultadoCampanha campanha_registrar_vitoria(
    Campanha *campanha
);

// Registra uma derrota e desconta uma tentativa
ResultadoCampanha campanha_registrar_derrota(
    Campanha *campanha
);

// Retorna a quantidade de tentativas restantes
int campanha_tentativas(const Campanha *campanha);

// Retorna a fase atual da campanha
int campanha_fase_atual(const Campanha *campanha);

// Verifica se a campanha foi concluida
int campanha_concluida(const Campanha *campanha);

// Reinicia todo o progresso da campanha
void campanha_reiniciar(Campanha *campanha);

#endif
