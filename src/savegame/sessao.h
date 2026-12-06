#ifndef SAVE_SESSAO_H
#define SAVE_SESSAO_H

#include "save.h"
#include "../campanha/jogo.h"

#define SAVE_SESSAO_VERSAO 2

/* Operações entre batalhas. O destino de carregar deve estar inicializado. */
ResultadoSave save_sessao_gravar(const Jogo *jogo, const char *caminho);
ResultadoSave save_sessao_carregar(Jogo *jogo, const char *caminho);

#endif
