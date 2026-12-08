#ifndef FASES_H
#define FASES_H

#include "../constantes.h"

// Quantidade de fases da campanha
#define TOTAL_FASES 4

// Quantidade de inimigos comuns por fase
#define INIMIGOS_FASE_1 5
#define INIMIGOS_FASE_2 6
#define INIMIGOS_FASE_3 7
#define INIMIGOS_FASE_BOSS 3


// Identificacao das fases
typedef enum {
    FASE_1 = 1,
    FASE_2,
    FASE_3,
    FASE_BOSS
} TipoFase;

// Estrutura de controle das fases
typedef struct {
    TipoFase fase_atual;
    int fases_concluidas;
    int finalizada;
} Fases;

// Inicializa o sistema de fases
void fases_inicializar(Fases *fases);

// Avanca para a proxima fase apos uma vitoria
int fases_avancar(Fases *fases);

// Retorna a fase atual
int fases_atual(const Fases *fases);

// Verifica se a fase atual possui o Boss
int fases_eh_boss(const Fases *fases);

// Verifica se todas as fases foram concluidas
int fases_finalizadas(const Fases *fases);

// Reinicia o progresso das fases
void fases_reiniciar(Fases *fases);

// Retorna a quantidade de inimigos comuns
int fases_quantidade_inimigos(const Fases *fases);

// Retorna a quantidade de chefes
int fases_quantidade_boss(const Fases *fases);

// Retorna o total de adversarios da fase
int fases_total_adversarios(const Fases *fases);

#endif
