#ifndef SAVE_H
#define SAVE_H

#include "../campanha/campanha.h"

// Versao atual do formato de salvamento
#define SAVE_VERSAO 1

// Nome padrao do arquivo de salvamento
#define SAVE_ARQUIVO "savegame.dat"

// Possiveis resultados das operacoes
typedef enum {
    SAVE_SUCESSO = 0,
    SAVE_ERRO_PARAMETRO,
    SAVE_ERRO_ABERTURA,
    SAVE_ERRO_ESCRITA,
    SAVE_ERRO_LEITURA,
    SAVE_ERRO_FORMATO,
    SAVE_ERRO_VERSAO,
    SAVE_ERRO_DADOS,
    SAVE_ERRO_REMOCAO
} ResultadoSave;

// Salva o progresso da campanha em um arquivo
ResultadoSave save_salvar(
    const Campanha *campanha,
    const char *caminho
);

// Carrega o progresso de uma campanha
ResultadoSave save_carregar(
    Campanha *campanha,
    const char *caminho
);

// Verifica se um arquivo pode ser aberto para leitura
int save_existe(const char *caminho);

// Remove um arquivo de salvamento
ResultadoSave save_excluir(const char *caminho);

// Valida os dados da campanha
int save_validar(const Campanha *campanha);

// Retorna uma mensagem referente ao resultado
const char *save_mensagem(ResultadoSave resultado);

#endif
