#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pilha.h"

/*
    Para Implementar o efeitos temporários dos personagens e inimigos.
*/

static unsigned long proximo_id_efeito = 1;

int pilha_clonar(const PilhaEfeitos *origem, PilhaEfeitos *destino)
{
    if (origem == NULL || destino == NULL || destino == origem || destino->topo != NULL)
        return 0;

    Efeito **fim = &destino->topo;
    for (const Efeito *atual = origem->topo; atual != NULL; atual = atual->prox)
    {
        Efeito *novo = malloc(sizeof(*novo));
        if (novo == NULL)
        {
            pilha_liberar(destino);
            return 0;
        }
        *novo = *atual;
        novo->prox = NULL;
        *fim = novo;
        fim = &novo->prox;
    }
    return 1;
}

// Inicializa a pilha
void pilha_inicializar(PilhaEfeitos *pilha)
{
    if (pilha == NULL)
        return;

    pilha->topo = NULL;
}

// Insere um novo efeito no topo da pilha
int pilha_push(PilhaEfeitos *pilha, const Efeito *efeito)
{
    if (pilha == NULL || efeito == NULL)
    {
        return 0;
    }

    // Verifica se o nome esta preenchido e termina corretamente
    if (efeito->nome[0] == '\0' ||
        memchr(efeito->nome, '\0', sizeof(efeito->nome)) == NULL)
    {
        return 0;
    }

    // Verifica se a duracao e o tipo sao validos
    if (efeito->duracao <= 0 ||
        efeito->tipo < VENENO ||
        efeito->tipo > ATORDOAMENTO)
    {
        return 0;
    }

    // Aloca memoria para o novo efeito
    Efeito *novo = malloc(sizeof(Efeito));

    if (novo == NULL)
    {
        return 0;
    }

    // Copia os dados do efeito recebido
    *novo = *efeito;

    /* Gera um identificador unico para o novo efeito */
    novo->id = proximo_id_efeito++;

    if (proximo_id_efeito == 0)
        proximo_id_efeito = 1;

    // Insere o novo efeito no topo da pilha
    novo->prox = pilha->topo;
    pilha->topo = novo;

    return 1;
}

// Insere no fundo da pilha um efeito vindo do save, sem trocar o identificador
int pilha_restaurar(PilhaEfeitos *pilha, const Efeito *efeito)
{
    if (pilha == NULL || efeito == NULL || efeito->id == 0)
        return 0;

    Efeito *novo = malloc(sizeof(Efeito));
    if (novo == NULL)
        return 0;
    *novo = *efeito;
    novo->prox = NULL;

    Efeito **fim = &pilha->topo;
    while (*fim != NULL)
        fim = &(*fim)->prox;
    *fim = novo;

    if (proximo_id_efeito <= novo->id)
        proximo_id_efeito = novo->id + 1;
    return 1;
}

// Remove o efeito que esta no topo
int pilha_pop(PilhaEfeitos *pilha, Efeito *efeito)
{
    if (pilha == NULL || pilha->topo == NULL)
        return 0;

    Efeito *removido = pilha->topo;

    if (efeito != NULL)
    {
        *efeito = *removido;
        efeito->prox = NULL;
    }

    pilha->topo = removido->prox;

    free(removido);

    return 1;
}

// Retorna o efeito que esta no topo
Efeito *pilha_topo(PilhaEfeitos *pilha)
{
    if (pilha == NULL)
        return NULL;

    return pilha->topo;
}

// Retorna o efeito de maior valor de determinado tipo
Efeito *pilha_efeito_mais_forte(PilhaEfeitos *pilha, int tipo)
{
    if (pilha == NULL ||
        tipo < VENENO ||
        tipo > ATORDOAMENTO)
    {
        return NULL;
    }

    Efeito *atual = pilha->topo;
    Efeito *mais_forte = NULL;

    while (atual != NULL)
    {
        if (atual->tipo == tipo)
        {
            if (mais_forte == NULL ||
                atual->valor > mais_forte->valor)
            {
                mais_forte = atual;
            }
        }

        atual = atual->prox;
    }

    return mais_forte;
}

// Diminui a duracao de todos os efeitos em uma rodada
void pilha_atualizar(PilhaEfeitos *pilha)
{
    if (pilha == NULL)
    {
        return;
    }

    Efeito *atual = pilha->topo;
    Efeito *anterior = NULL;

    while (atual != NULL)
    {
        atual->duracao--;

        // Remove efeitos cuja duracao terminou
        if (atual->duracao <= 0)
        {
            Efeito *removido = atual;

            // Atualiza o ponteiro do elemento anterior
            if (anterior == NULL)
            {
                pilha->topo = atual->prox;
            }
            else
            {
                anterior->prox = atual->prox;
            }

            atual = atual->prox;
            free(removido);
        }
        else
        {
            anterior = atual;
            atual = atual->prox;
        }
    }
}

// Remove TODOS os efeitos de determinado tipo
int pilha_remover_tipo(PilhaEfeitos *pilha, int tipo)
{
    if (pilha == NULL || tipo < VENENO || tipo > ATORDOAMENTO)
    {
        return 0;
    }

    Efeito *atual = pilha->topo;
    Efeito *anterior = NULL;
    int removidos = 0;

    while (atual != NULL)
    {
        if (atual->tipo == tipo)
        {
            Efeito *removido = atual;

            if (anterior == NULL)
                pilha->topo = atual->prox;
            else
                anterior->prox = atual->prox;

            atual = atual->prox;

            free(removido);
            removidos++;
        }
        else
        {
            anterior = atual;
            atual = atual->prox;
        }
    }

    return removidos;
}

// Reduz a duracao de todos os efeitos de determinado tipo
int pilha_reduzir_duracao(PilhaEfeitos *pilha, int tipo, int quantidade)
{
    if (pilha == NULL ||
        tipo < VENENO ||
        tipo > ATORDOAMENTO ||
        quantidade <= 0)
    {
        return 0;
    }

    Efeito *atual = pilha->topo;
    Efeito *anterior = NULL;
    int alterados = 0;

    while (atual != NULL)
    {
        if (atual->tipo == tipo)
        {
            atual->duracao -= quantidade;
            alterados++;

            if (atual->duracao <= 0)
            {
                Efeito *removido = atual;

                if (anterior == NULL)
                    pilha->topo = atual->prox;
                else
                    anterior->prox = atual->prox;

                atual = atual->prox;

                free(removido);
            }
            else
            {
                anterior = atual;
                atual = atual->prox;
            }
        }
        else
        {
            anterior = atual;
            atual = atual->prox;
        }
    }

    return alterados;
}

// Verifica se a pilha esta vazia
int pilha_vazia(PilhaEfeitos *pilha)
{
    if (pilha == NULL || pilha->topo == NULL)
        return 1;

    return 0;
}

// Libera toda a memoria utilizada pela pilha
void pilha_liberar(PilhaEfeitos *pilha)
{
    if (pilha == NULL)
        return;

    Efeito *atual = pilha->topo;

    while (atual != NULL)
    {
        Efeito *proximo = atual->prox;

        free(atual);

        atual = proximo;
    }

    pilha->topo = NULL;
}

/* Remove somente o efeito com o identificador informado */
int pilha_remover_id(PilhaEfeitos *pilha, unsigned long id)
{
    if (pilha == NULL || id == 0)
        return 0;

    Efeito *atual = pilha->topo;
    Efeito *anterior = NULL;

    while (atual != NULL)
    {
        if (atual->id == id)
        {
            if (anterior == NULL)
                pilha->topo = atual->prox;
            else
                anterior->prox = atual->prox;

            free(atual);
            return 1;
        }

        anterior = atual;
        atual = atual->prox;
    }

    return 0;
}
