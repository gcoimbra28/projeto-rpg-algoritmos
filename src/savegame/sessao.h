#ifndef SAVE_SESSAO_H
#define SAVE_SESSAO_H

#include "save.h"
#include "../campanha/jogo.h"

#define SAVE_SESSAO_VERSAO 4

/* Grava também a batalha em andamento (turnos, efeitos e pilha de desfazer).
   O destino de carregar deve estar inicializado. Arquivos v2 e v3 continuam válidos. */
ResultadoSave save_sessao_gravar(const Jogo *jogo, const char *caminho);
ResultadoSave save_sessao_carregar(Jogo *jogo, const char *caminho);

#endif
