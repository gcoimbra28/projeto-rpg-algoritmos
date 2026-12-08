#ifndef SAVE_SESSAO_H
#define SAVE_SESSAO_H

#include "save.h"
#include "../campanha/jogo.h"

#define SAVE_SESSAO_VERSAO 6

/* Grava também a batalha em andamento (turnos, efeitos e pilha de desfazer).
   O destino de carregar deve estar inicializado. Arquivos v2 a v5 continuam válidos. */
/* Anota os usos do desfazer em "<caminho>.usos", sem mexer no progresso salvo.
   Carregar fica com o maior valor entre o save e essa anotação. */
void save_sessao_registrar_desfazer(const Jogo *jogo, const char *caminho);
ResultadoSave save_sessao_gravar(const Jogo *jogo, const char *caminho);
ResultadoSave save_sessao_carregar(Jogo *jogo, const char *caminho);

#endif
