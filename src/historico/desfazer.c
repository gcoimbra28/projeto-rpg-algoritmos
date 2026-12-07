#include "desfazer.h"

#include <stddef.h>
#include <string.h>

void desfazer_acoes_inicializar(PilhaAcoesDesfazer *pilha)
{
    if (pilha != NULL)
        *pilha = (PilhaAcoesDesfazer){0};
}

AlteracaoAlvoDesfazer *desfazer_alvo(RegistroAcaoDesfazer *registro, Combatente *c)
{
    for (int i = 0; i < registro->quantidade; ++i)
        if (registro->alvos[i].alvo == c)
            return &registro->alvos[i];

    if (registro->quantidade >= MAX_EQUIPE + MAX_INIMIGOS)
        return NULL;

    AlteracaoAlvoDesfazer *delta = &registro->alvos[registro->quantidade++];
    *delta = (AlteracaoAlvoDesfazer){
        .alvo = c,
        .defesa_anterior = c->defendendo,
        .esquiva_anterior = c->esquivando,
        .postura_anterior = c->turno_postura
    };
    return delta;
}

void desfazer_acoes_registrar(PilhaAcoesDesfazer *pilha, const RegistroAcaoDesfazer *registro)
{
    if (pilha == NULL || registro == NULL || registro->autor == NULL || pilha->usos >= MAX_DESFAZER)
        return;

    if (pilha->quantidade == MAX_DESFAZER)
    {
        memmove(pilha->registros, pilha->registros + 1,
                sizeof(pilha->registros[0]) * (MAX_DESFAZER - 1));
        --pilha->quantidade;
    }
    pilha->registros[pilha->quantidade++] = *registro;
}

int desfazer_registrar_pulso(PilhaAcoesDesfazer *pilha, Combatente *alvo, unsigned long id,
                            int variacao, int morreu)
{
    if (pilha == NULL || id == 0 || variacao == 0)
        return 0;

    for (int i = pilha->quantidade - 1; i >= 0; --i)
    {
        RegistroAcaoDesfazer *registro = &pilha->registros[i];
        for (int j = 0; j < registro->quantidade; ++j)
        {
            AlteracaoAlvoDesfazer *delta = &registro->alvos[j];
            if (delta->alvo == alvo && delta->efeito_id == id)
            {
                delta->variacao_hp += variacao;
                delta->morte |= morreu;
                return registro->log_inicio;
            }
        }
    }
    return 0;
}

int desfazer_acoes_pode_usar(const PilhaAcoesDesfazer *pilha)
{
    return pilha != NULL && pilha->quantidade > 0 && pilha->usos < MAX_DESFAZER;
}

static int revive(const AlteracaoAlvoDesfazer *delta)
{
    return !combatente_esta_vivo(delta->alvo) && delta->morte && delta->variacao_hp < 0;
}

int desfazer_acoes_aplicar(PilhaAcoesDesfazer *pilha, Batalha *batalha)
{
    if (batalha == NULL || !desfazer_acoes_pode_usar(pilha) || pilha != batalha->acoes_desfazer)
        return 0;

    RegistroAcaoDesfazer *registro = &pilha->registros[pilha->quantidade - 1];

    /* Reserva as reinserções antes de alterar vida, mana ou inventário. */
    Fila retornos = {0};
    for (int i = 0; i < registro->quantidade; ++i)
    {
        AlteracaoAlvoDesfazer *delta = &registro->alvos[i];
        if (revive(delta) && !fila_enfileirar(&retornos, delta->alvo))
        {
            fila_liberar(&retornos);
            return 0;
        }
    }
    if (registro->item.quantidade != 0 &&
        !lista_inserir(batalha->inventario, &registro->item))
    {
        fila_liberar(&retornos);
        return 0;
    }

    for (int i = 0; i < registro->quantidade; ++i)
    {
        AlteracaoAlvoDesfazer *delta = &registro->alvos[i];
        Combatente *c = delta->alvo;
        int restaurar_morte = revive(delta);

        pilha_remover_id(&c->efeitos, delta->efeito_id);
        if (combatente_esta_vivo(c) || restaurar_morte)
            combatente_alterar_hp(c, -delta->variacao_hp);
        combatente_alterar_mp(c, -delta->variacao_mp);

        if (!combatente_esta_vivo(c))
            fila_remover(&batalha->ordem_turnos, c);
        else if (registro->turno_postura != 0 && registro->turno_postura == c->turno_postura)
        {
            c->defendendo = delta->defesa_anterior;
            c->esquivando = delta->esquiva_anterior;
            c->turno_postura = delta->postura_anterior;
        }
    }

    if (retornos.inicio != NULL)
    {
        Fila *fila = &batalha->ordem_turnos;
        if (fila->fim == NULL)
            fila->inicio = retornos.inicio;
        else
            fila->fim->prox = retornos.inicio;
        fila->fim = retornos.fim;
        fila->tamanho += retornos.tamanho;
    }

    log_marcar_desfeito(&batalha->historico, registro->log_inicio, registro->log_fim);
    log_registrar_desfazer(&batalha->historico, batalha->turno_atual,
                          registro->autor->nome, registro->log_inicio);
    --pilha->quantidade;
    ++pilha->usos;
    batalha_verificar_estado(batalha);
    return 1;
}
