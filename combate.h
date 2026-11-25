#ifndef COMBATE_H
#define COMBATE_H

#include <stdbool.h>
#include "combatente.h"

/*
 * combate.h
 * Regras de batalha: ataque, defesa, esquiva, calculo de dano e habilidades.
 * Trabalha apenas com Combatente* (personagens e inimigos unificados).
 *
 * Nao depende de alterar fila.h / lista.h / pilha.h.
 * Aplicacao de efeitos temporarios deve chamar as funcoes de pilha do colega
 * quando a integracao estiver pronta (aqui ha hooks preparados).
 */

typedef enum {
    ACAO_ATACAR = 1,
    ACAO_DEFENDER,
    ACAO_ESQUIVAR,
    ACAO_HABILIDADE,
    ACAO_USAR_ITEM,
    ACAO_PASSAR
} TipoAcao;

typedef struct ResultadoAcao {
    bool sucesso;
    int dano_causado;
    int cura_aplicada;
    bool critico;
    bool esquivou;
    bool errou;
    char mensagem[192];
} ResultadoAcao;

/* ---- Calculo de dano ---- */

/* Dano base considerando ataque do ator, defesa do alvo e se o alvo esta defendendo.
 * Critico e influencia de sorte/inteligencia sao aplicados internamente. */
int combate_calcular_dano(const Combatente *ator,
                          const Combatente *alvo,
                          int poder_extra);

/* Teste de esquiva: chance baseada em velocidade e sorte do alvo. */
bool combate_tentar_esquiva(const Combatente *alvo);

/* ---- Acoes de turno ---- */

/* Ataca um alvo escolhido. Preenche ResultadoAcao. */
void combate_atacar(Combatente *ator, Combatente *alvo, ResultadoAcao *res);

/* Marca o combatente (ou um aliado) como defendendo ate o proximo turno dele. */
void combate_defender(Combatente *quem_defende, ResultadoAcao *res);

/* Tenta esquivar do proximo ataque recebido (flag interna / chance no momento do hit).
 * Nesta versao a esquiva e resolvida na hora do ataque (combate_atacar). */
void combate_preparar_esquiva(Combatente *quem, ResultadoAcao *res);

/* Aplica um efeito generico (veneno, regeneracao, etc.).
 * Quando pilha.h estiver integrado, esta funcao deve chamar pilha_push.
 * Por enquanto apenas registra a intencao no ResultadoAcao. */
void combate_aplicar_efeito_simples(Combatente *alvo,
                                    int tipo_efeito,
                                    int duracao,
                                    int valor,
                                    ResultadoAcao *res);

/* Processa fim de turno de um combatente: limpa defesa e (futuro) atualiza efeitos. */
void combate_fim_turno(Combatente *c);

/* ---- Utilitarios ---- */

/* Retorna true se ainda ha pelo menos um vivo no vetor. */
bool combate_ha_vivos(Combatente *const *lista, int n);

/* Conta quantos estao vivos. */
int combate_contar_vivos(Combatente *const *lista, int n);

#endif /* COMBATE_H */
