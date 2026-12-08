#include <stddef.h>
#include "campanha.h"

// Inicializa uma nova campanha
void campanha_inicializar(Campanha *campanha) {
    if (campanha == NULL)
        return;

    fases_inicializar(&campanha->fases);

    campanha->tentativas_restantes = MAX_TENTATIVAS;
    campanha->vitorias = 0;
    campanha->derrotas = 0;
}

// Registra uma vitoria na batalha
ResultadoCampanha campanha_registrar_vitoria(
    Campanha *campanha
) {
    if (campanha == NULL)
        return CAMPANHA_ERRO;

    // Impede alteracoes em campanhas concluidas
    if (campanha_concluida(campanha))
        return CAMPANHA_ERRO;

    // Avanca para a proxima fase
    if (!fases_avancar(&campanha->fases))
        return CAMPANHA_ERRO;

    campanha->vitorias++;

    // Verifica se o Boss foi derrotado
    if (fases_finalizadas(&campanha->fases))
        return CAMPANHA_CONCLUIDA;

    return CAMPANHA_AVANCOU;
}

// Registra uma derrota na batalha
ResultadoCampanha campanha_registrar_derrota(
    Campanha *campanha
) {
    if (campanha == NULL)
        return CAMPANHA_ERRO;

    // Impede derrotas apos concluir a campanha
    if (campanha_concluida(campanha))
        return CAMPANHA_ERRO;

    // Desconta uma tentativa
    campanha->derrotas++;
    campanha->tentativas_restantes--;

    // Reinicia a aventura se acabarem as tentativas
    if (campanha->tentativas_restantes <= 0) {
        campanha_reiniciar(campanha);
        return CAMPANHA_REINICIADA;
    }

    // Permanece na mesma fase
    return CAMPANHA_TENTAR_NOVAMENTE;
}

// Retorna a quantidade de tentativas restantes
int campanha_tentativas(const Campanha *campanha) {
    if (campanha == NULL)
        return 0;

    return campanha->tentativas_restantes;
}

// Retorna a fase atual
int campanha_fase_atual(const Campanha *campanha) {
    if (campanha == NULL)
        return 0;

    return fases_atual(&campanha->fases);
}

// Verifica se a campanha foi concluida
int campanha_concluida(const Campanha *campanha) {
    if (campanha == NULL)
        return 0;

    return fases_finalizadas(&campanha->fases);
}

// Reinicia o progresso da campanha
void campanha_reiniciar(Campanha *campanha) {
    campanha_inicializar(campanha);
}
