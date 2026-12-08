#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "save.h"

// Identificador do formato de salvamento
#define SAVE_MAGIC "RPGS"

// Abre arquivos de forma compativel com MSVC e GCC
static FILE *abrir_arquivo(
    const char *caminho,
    const char *modo
) {
#ifdef _MSC_VER
    FILE *arquivo = NULL;

    if (fopen_s(&arquivo, caminho, modo) != 0)
        return NULL;

    return arquivo;
#else
    return fopen(caminho, modo);
#endif
}

// Valida a consistencia dos dados da campanha
int save_validar(const Campanha *campanha) {
    int fase;
    int concluidas;
    int finalizada;

    if (campanha == NULL)
        return 0;

    fase = campanha->fases.fase_atual;
    concluidas = campanha->fases.fases_concluidas;
    finalizada = campanha->fases.finalizada;

    if (fase < FASE_1 || fase > FASE_BOSS)
        return 0;

    if (concluidas < 0 || concluidas > TOTAL_FASES)
        return 0;

    if (finalizada != 0 && finalizada != 1)
        return 0;

    if (campanha->tentativas_restantes < 1 ||
        campanha->tentativas_restantes > MAX_TENTATIVAS)
        return 0;

    if (campanha->vitorias != concluidas)
        return 0;

    if (campanha->derrotas !=
        MAX_TENTATIVAS - campanha->tentativas_restantes)
        return 0;

    // Campanha concluida deve ter todas as fases vencidas
    if (finalizada) {
        if (fase != FASE_BOSS ||
            concluidas != TOTAL_FASES)
            return 0;
    } else {
        if (concluidas != fase - 1)
            return 0;
    }

    return 1;
}

// Salva os dados da campanha
ResultadoSave save_salvar(
    const Campanha *campanha,
    const char *caminho
) {
    FILE *arquivo;
    int32_t dados[7];
    int sucesso;

    if (campanha == NULL ||
        caminho == NULL ||
        caminho[0] == '\0')
        return SAVE_ERRO_PARAMETRO;

    if (!save_validar(campanha))
        return SAVE_ERRO_DADOS;

    arquivo = abrir_arquivo(caminho, "wb");

    if (arquivo == NULL)
        return SAVE_ERRO_ABERTURA;

    // Organiza os dados sem armazenar ponteiros
    dados[0] = SAVE_VERSAO;
    dados[1] = campanha->fases.fase_atual;
    dados[2] = campanha->fases.fases_concluidas;
    dados[3] = campanha->fases.finalizada;
    dados[4] = campanha->tentativas_restantes;
    dados[5] = campanha->vitorias;
    dados[6] = campanha->derrotas;

    // Grava o identificador e os dados
    sucesso =
        fwrite(SAVE_MAGIC, 1, 4, arquivo) == 4 &&
        fwrite(dados, sizeof(int32_t), 7, arquivo) == 7;

    if (fclose(arquivo) != 0)
        sucesso = 0;

    if (!sucesso)
        return SAVE_ERRO_ESCRITA;

    return SAVE_SUCESSO;
}

// Carrega os dados de uma campanha
ResultadoSave save_carregar(
    Campanha *campanha,
    const char *caminho
) {
    FILE *arquivo;
    char magic[4];
    int32_t dados[7];
    Campanha temporaria;
    int extra;

    if (campanha == NULL ||
        caminho == NULL ||
        caminho[0] == '\0')
        return SAVE_ERRO_PARAMETRO;

    arquivo = abrir_arquivo(caminho, "rb");

    if (arquivo == NULL)
        return SAVE_ERRO_ABERTURA;

    // Le o identificador do arquivo
    if (fread(magic, 1, 4, arquivo) != 4) {
        fclose(arquivo);
        return SAVE_ERRO_LEITURA;
    }

    // Verifica se o arquivo pertence ao RPG
    if (memcmp(magic, SAVE_MAGIC, 4) != 0) {
        fclose(arquivo);
        return SAVE_ERRO_FORMATO;
    }

    // Le a versao do salvamento
    if (fread(&dados[0], sizeof(int32_t), 1, arquivo) != 1) {
        fclose(arquivo);
        return SAVE_ERRO_LEITURA;
    }

    if (dados[0] != SAVE_VERSAO) {
        fclose(arquivo);
        return SAVE_ERRO_VERSAO;
    }

    // Le os demais dados
    if (fread(&dados[1], sizeof(int32_t), 6, arquivo) != 6) {
        fclose(arquivo);
        return SAVE_ERRO_LEITURA;
    }

    // Verifica se existem dados inesperados
    extra = fgetc(arquivo);

    if (ferror(arquivo)) {
        fclose(arquivo);
        return SAVE_ERRO_LEITURA;
    }

    fclose(arquivo);

    if (extra != EOF)
        return SAVE_ERRO_FORMATO;

    // Valida a fase antes da conversao para enum
    if (dados[1] < FASE_1 || dados[1] > FASE_BOSS)
        return SAVE_ERRO_DADOS;

    // Recupera os dados em uma estrutura temporaria
    campanha_inicializar(&temporaria);

    temporaria.fases.fase_atual = (TipoFase)dados[1];
    temporaria.fases.fases_concluidas = dados[2];
    temporaria.fases.finalizada = dados[3];
    temporaria.tentativas_restantes = dados[4];
    temporaria.vitorias = dados[5];
    temporaria.derrotas = dados[6];

    // Nao modifica a campanha se os dados forem invalidos
    if (!save_validar(&temporaria))
        return SAVE_ERRO_DADOS;

    // Atualiza a campanha somente apos todas as verificacoes
    *campanha = temporaria;

    return SAVE_SUCESSO;
}

// Verifica se o arquivo pode ser aberto
int save_existe(const char *caminho) {
    FILE *arquivo;

    if (caminho == NULL || caminho[0] == '\0')
        return 0;

    arquivo = abrir_arquivo(caminho, "rb");

    if (arquivo == NULL)
        return 0;

    fclose(arquivo);

    return 1;
}

// Exclui um arquivo de salvamento
ResultadoSave save_excluir(const char *caminho) {
    if (caminho == NULL || caminho[0] == '\0')
        return SAVE_ERRO_PARAMETRO;

    if (remove(caminho) != 0)
        return SAVE_ERRO_REMOCAO;

    return SAVE_SUCESSO;
}

// Retorna uma mensagem para cada resultado
const char *save_mensagem(ResultadoSave resultado) {
    switch (resultado) {
        case SAVE_SUCESSO:
            return "Operacao realizada com sucesso.";

        case SAVE_ERRO_PARAMETRO:
            return "Parametro invalido.";

        case SAVE_ERRO_ABERTURA:
            return "Nao foi possivel abrir o arquivo.";

        case SAVE_ERRO_ESCRITA:
            return "Erro ao gravar o arquivo.";

        case SAVE_ERRO_LEITURA:
            return "Erro ao ler o arquivo.";

        case SAVE_ERRO_FORMATO:
            return "Formato de arquivo invalido.";

        case SAVE_ERRO_VERSAO:
            return "Versao de salvamento incompativel.";

        case SAVE_ERRO_DADOS:
            return "Dados da campanha invalidos.";

        case SAVE_ERRO_REMOCAO:
            return "Nao foi possivel excluir o arquivo.";

        default:
            return "Erro desconhecido.";
    }
}
