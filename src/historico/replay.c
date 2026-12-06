#include "replay.h"

#include <stdio.h>

void replay_inicializar(Replay *r)
{
    if (r != NULL)
        *r = (Replay){0};
}

int replay_iniciar(Replay *r, const LogBatalha *historico)
{
    if (r == NULL)
        return 0;
    replay_inicializar(r);
    if (historico == NULL || historico->inicio == NULL)
        return 0;
    r->historico = historico;
    r->reproduzindo = 1;
    return 1;
}

void replay_reiniciar(Replay *r)
{
    if (r == NULL || r->historico == NULL)
        return;
    r->atual = NULL;
    r->posicao = 0;
    r->reproduzindo = 0;
}

const NoLog *replay_proximo(Replay *r)
{
    if (r == NULL || r->historico == NULL || replay_finalizado(r))
        return NULL;

    r->atual = r->atual == NULL ? r->historico->inicio : r->atual->prox;
    ++r->posicao;
    if (replay_finalizado(r))
        r->reproduzindo = 0;
    return r->atual;
}

const NoLog *replay_anterior(Replay *r)
{
    if (r == NULL || r->atual == NULL)
        return NULL;
    r->reproduzindo = 0;
    if (r->atual->anterior != NULL)
    {
        r->atual = r->atual->anterior;
        --r->posicao;
    }
    return r->atual;
}

const NoLog *replay_atual(const Replay *r)
{
    return r != NULL ? r->atual : NULL;
}

void replay_alternar_pausa(Replay *r)
{
    if (!replay_finalizado(r))
        r->reproduzindo = !r->reproduzindo;
}

void replay_exibir_proximo(Replay *r)
{
    const NoLog *n = replay_proximo(r);
    if (n != NULL)
        printf("#%d | Turno %d | %s | %s | %s | %d%s\n",
               n->sequencia, n->rodada, n->ator, n->alvo, n->descricao, n->valor,
               n->desfeito ? " [DESFEITO]" : "");
}

int replay_finalizado(const Replay *r)
{
    return replay_vazio(r) || (r->atual != NULL && r->atual->prox == NULL);
}

int replay_vazio(const Replay *r)
{
    return r == NULL || r->historico == NULL || r->historico->inicio == NULL;
}

void replay_finalizar(Replay *r)
{
    replay_inicializar(r);
}
