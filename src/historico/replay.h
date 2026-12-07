#ifndef REPLAY_H
#define REPLAY_H

#include "log.h"

typedef struct {
    const LogBatalha *historico;
    const NoLog *atual;
    int posicao;
    int reproduzindo;
} Replay;

void replay_inicializar(Replay *replay);
int replay_iniciar(Replay *replay, const LogBatalha *historico);
void replay_reiniciar(Replay *replay);
const NoLog *replay_proximo(Replay *replay);
const NoLog *replay_anterior(Replay *replay);
const NoLog *replay_atual(const Replay *replay);
void replay_alternar_pausa(Replay *replay);
void replay_exibir_proximo(Replay *replay);
int replay_finalizado(const Replay *replay);
int replay_vazio(const Replay *replay);
void replay_finalizar(Replay *replay);

#endif
