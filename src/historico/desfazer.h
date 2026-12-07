#ifndef DESFAZER_H
#define DESFAZER_H

#include "../batalha/batalha.h"

#define MAX_DESFAZER 3

typedef struct {
    Combatente *alvo;
    int variacao_hp;
    int variacao_mp;
    int morte;
    int defesa_anterior;
    int esquiva_anterior;
    int postura_anterior;
    unsigned long efeito_id;
} AlteracaoAlvoDesfazer;

typedef struct {
    Combatente *autor;
    AlteracaoAlvoDesfazer alvos[MAX_EQUIPE + MAX_INIMIGOS];
    int quantidade;
    int log_inicio;
    int log_fim;
    int turno_postura;
    Item item;
} RegistroAcaoDesfazer;

typedef struct PilhaAcoesDesfazer {
    RegistroAcaoDesfazer registros[MAX_DESFAZER];
    int quantidade;
    int usos;
} PilhaAcoesDesfazer;

void desfazer_acoes_inicializar(PilhaAcoesDesfazer *pilha);
AlteracaoAlvoDesfazer *desfazer_alvo(RegistroAcaoDesfazer *registro, Combatente *c);
void desfazer_acoes_registrar(PilhaAcoesDesfazer *pilha, const RegistroAcaoDesfazer *registro);
int desfazer_registrar_pulso(PilhaAcoesDesfazer *pilha, Combatente *alvo, unsigned long id,
                            int variacao, int morreu);
int desfazer_acoes_pode_usar(const PilhaAcoesDesfazer *pilha);
int desfazer_acoes_aplicar(PilhaAcoesDesfazer *pilha, Batalha *batalha);

#endif
