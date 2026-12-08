#ifndef JOGO_H
#define JOGO_H

#include "campanha.h"
#include "dificuldade.h"
#include "recompensas.h"
#include "../batalha/batalha.h"

typedef enum {
    JOGO_ATACAR,
    JOGO_DEFENDER,
    JOGO_ESQUIVAR,
    JOGO_HABILIDADE,
    JOGO_USAR_ITEM
} AcaoJogo;

typedef struct {
    Campanha campanha;
    Equipe equipe;
    ListaInventario inventario;
    Batalha batalha;
    LogBatalha historico;
    Atributos antes_da_batalha[MAX_EQUIPE];
    Combatente *atual;
    int turno_aliado;
    int em_batalha;
    int tem_recompensa;
    Item recompensa;
    ResultadoCampanha resultado;
    int dificuldade;
    int id_campanha;       /* identifica a campanha no registro de usos do desfazer */
    int desfazer_usados;   /* na campanha inteira: so uma campanha nova devolve os tres */
} Jogo;

void jogo_inicializar(Jogo *jogo);
void jogo_liberar(Jogo *jogo);
void jogo_nova_aventura(Jogo *jogo);
/* Só antes da primeira batalha: ajusta também as poções iniciais. */
int jogo_definir_dificuldade(Jogo *jogo, int nivel);
int jogo_escolher_classe(Jogo *jogo, ClassePersonagem classe);
int jogo_retirar_classe(Jogo *jogo, ClassePersonagem classe);
int jogo_iniciar_batalha(Jogo *jogo);
void jogo_avancar_turno(Jogo *jogo);
int jogo_agir(Jogo *jogo, AcaoJogo acao, Combatente *alvo, int habilidade, const char *item);
int jogo_desfazer(Jogo *jogo);
int jogo_concluir_batalha(Jogo *jogo);
int jogo_equipar(Jogo *jogo, int membro, const char *item);
/* Usa uma poção ou Pena de Fênix em um membro, no acampamento. */
int jogo_usar_item(Jogo *jogo, int membro, const char *item);
int jogo_distribuir_ponto(Jogo *jogo, int membro, TipoAtributo atributo);
int jogo_desbloquear(Jogo *jogo, int membro, int habilidade);
const char *jogo_nome_fase(TipoFase fase);

#endif
