#include <stddef.h>
#include "fases.h"

// Inicializa o progresso das fases
void fases_inicializar(Fases *fases) {
    if (fases == NULL)
        return;

    fases->fase_atual = FASE_1;
    fases->fases_concluidas = 0;
    fases->finalizada = 0;
}

// Registra uma vitoria e avanca para a proxima fase
int fases_avancar(Fases *fases) {
    if (fases == NULL || fases->finalizada)
        return 0;

    // Registra a conclusao da fase atual
    fases->fases_concluidas++;

    // Se o Boss foi derrotado, encerra a campanha
    if (fases->fase_atual == FASE_BOSS) {
        fases->finalizada = 1;
        return 1;
    }

    // Avanca para a proxima fase
    fases->fase_atual++;

    return 1;
}

// Retorna o numero da fase atual
int fases_atual(const Fases *fases) {
    if (fases == NULL)
        return 0;

    return fases->fase_atual;
}

// Verifica se a fase atual e a batalha contra o Boss
int fases_eh_boss(const Fases *fases) {
    if (fases == NULL)
        return 0;

    return fases->fase_atual == FASE_BOSS
           && !fases->finalizada;
}

// Verifica se todas as fases foram concluidas
int fases_finalizadas(const Fases *fases) {
    if (fases == NULL)
        return 0;

    return fases->finalizada;
}

// Reinicia todo o progresso das fases
void fases_reiniciar(Fases *fases) {
    fases_inicializar(fases);
}

// Retorna a quantidade de inimigos comuns da fase
int fases_quantidade_inimigos(const Fases *fases) {
    if (fases == NULL || fases->finalizada)
        return 0;

    switch (fases->fase_atual) {
        case FASE_1:
            return INIMIGOS_FASE_1;

        case FASE_2:
            return INIMIGOS_FASE_2;

        case FASE_3:
            return INIMIGOS_FASE_3;

        case FASE_BOSS:
            return INIMIGOS_FASE_BOSS;

        default:
            return 0;
    }
}

// Retorna a quantidade de chefes da fase
int fases_quantidade_boss(const Fases *fases) {
    if (fases_eh_boss(fases))
        return 1;

    return 0;
}

// Retorna a quantidade total de adversarios
int fases_total_adversarios(const Fases *fases) {
    return fases_quantidade_inimigos(fases) +
           fases_quantidade_boss(fases);
}
