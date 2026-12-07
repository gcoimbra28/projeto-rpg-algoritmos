#ifndef BATALHA_H
#define BATALHA_H

#include "../constantes.h"
#include "../estruturas/fila.h"
#include "../personagens/personagens.h"
#include "../historico/log.h"

typedef enum {
    BATALHA_EM_ANDAMENTO = 0,
    BATALHA_VITORIA,
    BATALHA_DERROTA
} SituacaoBatalha;

typedef enum {
    POSTURA_DEFESA,
    POSTURA_ESQUIVA
} Postura;

struct PilhaAcoesDesfazer;

typedef struct {
    Equipe *aliados;
    Combatente inimigos[MAX_INIMIGOS];
    int qtd_inimigos;
    ListaInventario *inventario;
    Fila ordem_turnos;
    NoFila *no_atual;
    int turno_atual;
    SituacaoBatalha estado;
    LogBatalha historico;
    struct PilhaAcoesDesfazer *acoes_desfazer;
} Batalha;

int batalha_iniciar(Batalha *b, Equipe *aliados, const Combatente *inimigos,
                    int qtd_inimigos, ListaInventario *inventario);
void batalha_encerrar(Batalha *b);
SituacaoBatalha batalha_verificar_estado(Batalha *b);
Combatente *batalha_proximo_turno(Batalha *b);
void batalha_finalizar_turno(Batalha *b, Combatente *atual);
int batalha_preparar_turno(Batalha *b, Combatente *c);

int batalha_ataque_efetivo(Combatente *c);
int batalha_defesa_efetiva(Combatente *c);
int batalha_esta_atordoado(Combatente *c);
void batalha_processar_efeitos(Combatente *c, int *veneno, int *queimadura, int *cura);

int batalha_atacar(Batalha *b, Combatente *atacante, Combatente *alvo, int *critico);
void batalha_defender(Combatente *c);
int batalha_adotar_postura(Batalha *b, Combatente *c, Postura postura);
int batalha_pode_usar_habilidade(const Batalha *b, const Combatente *usuario,
                                int idx_hab, const Combatente *alvo);
int batalha_usar_habilidade(Batalha *b, Combatente *usuario, int idx_hab,
                            Combatente *alvo, int *critico);
int batalha_usar_item(Batalha *b, Combatente *usuario, const char *nome_item);
void batalha_acao_inimiga(Batalha *b, Combatente *inimigo);

#endif
