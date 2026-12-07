#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include "lista.h"

/*
    Para Implementar o inventário, incluindo inserção ordenada, busca, remoção e consumo de itens.
*/

// Compara dois nomes sem diferenciar letras maiusculas e minusculas
static int comparar_nomes(const char *nome1, const char *nome2)
{
    while (*nome1 && *nome2)
    {
        int letra1 = tolower((unsigned char)*nome1);
        int letra2 = tolower((unsigned char)*nome2);

        if (letra1 != letra2)
        {
            return letra1 - letra2;
        }

        nome1++;
        nome2++;
    }

    return tolower((unsigned char)*nome1) -
           tolower((unsigned char)*nome2);
}

// Verifica se dois itens possuem as mesmas características
static int itens_iguais(const Item *item1, const Item *item2)
{
    return item1->id == item2->id &&
           comparar_nomes(item1->nome, item2->nome) == 0 &&
           item1->tipo == item2->tipo &&
           item1->recupera_hp == item2->recupera_hp &&
           item1->recupera_mana == item2->recupera_mana &&
           item1->bonus_vida == item2->bonus_vida &&
           item1->bonus_mana == item2->bonus_mana &&
           item1->bonus_ataque == item2->bonus_ataque &&
           item1->bonus_defesa == item2->bonus_defesa &&
           item1->bonus_velocidade == item2->bonus_velocidade &&
           item1->bonus_inteligencia == item2->bonus_inteligencia &&
           item1->bonus_sorte == item2->bonus_sorte;
}

// Inicializa o inventario
void lista_inicializar(ListaInventario *lista)
{
    if (lista == NULL)
    {
        return;
    }

    lista->inicio = NULL;
    lista->tamanho = 0;
}

// Insere um item em ordem alfabetica
int lista_inserir(ListaInventario *lista, const Item *item)
{
    if (lista == NULL || item == NULL ||
        item->nome[0] == '\0' ||
        memchr(item->nome, '\0', sizeof(item->nome)) == NULL ||
        item->quantidade <= 0)
    {
        return 0;
    }

    // Verifica se o item ja existe no inventario
    Item *item_existente = lista_buscar(lista, item->nome);

    if (item_existente != NULL)
    {

        // Rejeita se as caracteristicas forem diferentes
        if (!itens_iguais(item_existente, item))
        {
            return 0;
        }

        // Evita ultrapassar o limite de um inteiro
        if (item_existente->quantidade > INT_MAX - item->quantidade)
        {
            return 0;
        }

        // Soma a quantidade do item existente
        item_existente->quantidade += item->quantidade;

        return 1;
    }

    // Cria um novo no
    NoItem *novo = malloc(sizeof(NoItem));

    if (novo == NULL)
    {
        return 0;
    }

    novo->item = *item;
    novo->prox = NULL;

    // Insere no inicio, se for o primeiro ou vier antes
    if (lista->inicio == NULL ||
        comparar_nomes(item->nome, lista->inicio->item.nome) < 0)
    {

        novo->prox = lista->inicio;
        lista->inicio = novo;
    }
    else
    {
        // Procura a posicao correta
        NoItem *atual = lista->inicio;

        while (atual->prox != NULL &&
               comparar_nomes(atual->prox->item.nome, item->nome) < 0)
        {
            atual = atual->prox;
        }

        novo->prox = atual->prox;
        atual->prox = novo;
    }

    lista->tamanho++;

    return 1;
}

// Busca um item pelo nome
Item *lista_buscar(ListaInventario *lista, const char *nome)
{
    if (lista == NULL || nome == NULL)
    {
        return NULL;
    }

    NoItem *atual = lista->inicio;

    while (atual != NULL)
    {
        if (comparar_nomes(atual->item.nome, nome) == 0)
        {
            return &atual->item;
        }

        atual = atual->prox;
    }

    return NULL;
}

// Remove um item pelo nome
int lista_remover(ListaInventario *lista, const char *nome)
{
    if (lista == NULL || nome == NULL)
    {
        return 0;
    }

    NoItem *atual = lista->inicio;
    NoItem *anterior = NULL;

    while (atual != NULL)
    {
        if (comparar_nomes(atual->item.nome, nome) == 0)
        {

            // Se for o primeiro no
            if (anterior == NULL)
            {
                lista->inicio = atual->prox;
            }
            else
            {
                anterior->prox = atual->prox;
            }

            free(atual);
            lista->tamanho--;

            return 1;
        }

        anterior = atual;
        atual = atual->prox;
    }

    return 0;
}

// Atualiza a quantidade de um item
int lista_atualizar_quantidade(ListaInventario *lista, const char *nome, int quantidade)
{

    if (lista == NULL || nome == NULL || quantidade < 0)
    {
        return 0;
    }

    Item *item = lista_buscar(lista, nome);

    if (item == NULL)
    {
        return 0;
    }

    // Quantidade zero significa remover o item do inventario
    if (quantidade == 0)
    {
        return lista_remover(lista, nome);
    }

    item->quantidade = quantidade;

    return 1;
}

// Consome uma unidade de um item
int lista_consumir(ListaInventario *lista, const char *nome)
{
    if (lista == NULL || nome == NULL)
    {
        return 0;
    }

    // Busca o item no inventario
    Item *item = lista_buscar(lista, nome);

    if (item == NULL || item->quantidade <= 0)
    {
        return 0;
    }

    // Diminui a quantidade em uma unidade
    item->quantidade--;

    // Remove o item quando a quantidade chega a zero
    if (item->quantidade == 0)
    {
        return lista_remover(lista, nome);
    }

    return 1;
}

// Exibe os itens do inventario
void lista_exibir(ListaInventario *lista)
{
    if (lista == NULL)
    {
        return;
    }

    NoItem *atual = lista->inicio;

    printf("\n===== INVENTARIO =====\n");

    if (atual == NULL)
    {
        printf("O inventario esta vazio.\n");
        return;
    }

    while (atual != NULL)
    {
        printf("ID: %d | Nome: %s | Quantidade: %d | Tipo: %d\n",
               atual->item.id,
               atual->item.nome,
               atual->item.quantidade,
               atual->item.tipo);

        atual = atual->prox;
    }

    printf("Total de itens diferentes: %d\n", lista->tamanho);
}

// Libera toda a memoria do inventario
void lista_liberar(ListaInventario *lista)
{
    if (lista == NULL)
    {
        return;
    }

    NoItem *atual = lista->inicio;

    while (atual != NULL)
    {
        NoItem *proximo = atual->prox;

        free(atual);

        atual = proximo;
    }

    lista->inicio = NULL;
    lista->tamanho = 0;
}
