#include <stdlib.h>
#include <limits.h>
#include "fila.h"

// Inicializa os ponteiros e o tamanho da fila
void fila_inicializar(Fila *fila)
{
    if (fila == NULL)
        return;

    fila->inicio = NULL;
    fila->fim = NULL;
    fila->tamanho = 0;
}

// Insere um combatente em ordem decrescente de iniciativa, antes do inicio da batalha
int fila_inserir_iniciativa(Fila *fila,
                            Combatente *participante,
                            int valor_iniciativa)
{

    if (fila == NULL || participante == NULL)
        return 0;

    NoFila *novo = malloc(sizeof(NoFila));

    if (novo == NULL)
        return 0;

    novo->participante = participante;
    novo->iniciativa = valor_iniciativa;
    novo->valor_dado = 0;
    novo->prox = NULL;

    // Caso a fila esteja vazia
    if (fila->inicio == NULL)
    {
        fila->inicio = novo;
        fila->fim = novo;
    }

    // Caso o novo participante tenha maior iniciativa
    else if (valor_iniciativa >
             fila->inicio->iniciativa)
    {

        novo->prox = fila->inicio;
        fila->inicio = novo;
    }

    // Procura a posicao correta para inserir
    else
    {
        NoFila *atual = fila->inicio;

        while (atual->prox != NULL &&
               atual->prox->iniciativa >= valor_iniciativa)
        {

            atual = atual->prox;
        }

        novo->prox = atual->prox;
        atual->prox = novo;

        // Atualiza o fim, se necessario
        if (novo->prox == NULL)
            fila->fim = novo;
    }

    fila->tamanho++;

    return 1;
}

// Insere um participante no final da fila
// Utilizada durante a rotacao dos turnos
int fila_enfileirar(Fila *fila,
                    Combatente *participante)
{

    if (fila == NULL || participante == NULL)
        return 0;

    NoFila *novo = malloc(sizeof(NoFila));

    if (novo == NULL)
        return 0;

    novo->participante = participante;
    novo->iniciativa = 0;
    novo->valor_dado = 0;
    fila_anexar_no(fila, novo);
    return 1;
}

void fila_anexar_no(Fila *fila, NoFila *no)
{
    no->prox = NULL;

    if (fila->inicio == NULL)
    {
        fila->inicio = no;
    }
    else
    {
        fila->fim->prox = no;
    }

    fila->fim = no;
    fila->tamanho++;
}

// Remove o primeiro participante da fila
Combatente *fila_desenfileirar(Fila *fila)
{
    NoFila *removido = fila_retirar_no(fila);
    if (removido == NULL)
        return NULL;

    Combatente *participante = removido->participante;
    free(removido);
    return participante;
}

NoFila *fila_retirar_no(Fila *fila)
{
    if (fila_vazia(fila))
        return NULL;

    NoFila *removido = fila->inicio;
    fila->inicio = removido->prox;

    // Se o ultimo no foi removido
    if (fila->inicio == NULL)
        fila->fim = NULL;

    removido->prox = NULL;
    fila->tamanho--;
    return removido;
}

// Consulta o primeiro participante
Combatente *fila_frente(Fila *fila)
{

    if (fila_vazia(fila))
        return NULL;

    return fila->inicio->participante;
}

// Remove um participante especifico da fila
int fila_remover(Fila *fila,
                 Combatente *participante)
{

    if (fila_vazia(fila) || participante == NULL)
        return 0;

    NoFila *atual = fila->inicio;
    NoFila *anterior = NULL;

    // Procura o participante
    while (atual != NULL &&
           atual->participante != participante)
    {

        anterior = atual;
        atual = atual->prox;
    }

    // Participante nao encontrado
    if (atual == NULL)
        return 0;

    // Remocao do primeiro no
    if (anterior == NULL)
        fila->inicio = atual->prox;
    else
        anterior->prox = atual->prox;

    // Remocao do ultimo no
    if (atual == fila->fim)
        fila->fim = anterior;

    free(atual);

    fila->tamanho--;

    return 1;
}

// Verifica se a fila esta vazia
int fila_vazia(Fila *fila)
{
    return fila == NULL || fila->inicio == NULL;
}

// Libera toda a memoria dos nos da fila
void fila_liberar(Fila *fila)
{

    if (fila == NULL)
        return;

    while (!fila_vazia(fila))
        fila_desenfileirar(fila);
}

// Calcula a iniciativa utilizando velocidade e dado
int fila_calcular_iniciativa(int velocidade,
                             int valor_dado)
{

    // Valida a velocidade
    if (velocidade < 0)
        return -1;

    // Valida o valor do dado
    if (valor_dado < INICIATIVA_DADO_MIN ||
        valor_dado > INICIATIVA_DADO_MAX)
        return -1;

    // Evita estouro de inteiro
    if (velocidade > INT_MAX - valor_dado)
        return -1;

    return velocidade + valor_dado;
}

// Sorteia um valor aleatorio para a iniciativa
int fila_sortear_iniciativa(int velocidade)
{
    int valor_dado;
    int intervalo;
    int limite;

    // Valida a velocidade antes do sorteio
    if (velocidade < 0 ||
        velocidade > INT_MAX - INICIATIVA_DADO_MAX)
        return -1;

    intervalo = INICIATIVA_DADO_MAX -
                INICIATIVA_DADO_MIN + 1;

    // Evita o vies causado pelo operador modulo
    limite = RAND_MAX - (RAND_MAX % intervalo);

    do
    {
        valor_dado = rand();
    } while (valor_dado >= limite);

    valor_dado = (valor_dado % intervalo) +
                 INICIATIVA_DADO_MIN;

    return fila_calcular_iniciativa(
        velocidade,
        valor_dado);
}

// Calcula a iniciativa e insere o combatente
int fila_inserir_automatico(Fila *fila,
                           Combatente *participante,
                           int velocidade) {

    int valor_dado;
    int iniciativa;
    int intervalo;
    int limite;

    if (fila == NULL || participante == NULL)
        return 0;

    if (velocidade < 0 ||
        velocidade > INT_MAX - INICIATIVA_DADO_MAX)
        return 0;

    intervalo = INICIATIVA_DADO_MAX -
                INICIATIVA_DADO_MIN + 1;

    limite = RAND_MAX - (RAND_MAX % intervalo);

    do {
        valor_dado = rand();
    } while (valor_dado >= limite);

    valor_dado = (valor_dado % intervalo) +
                 INICIATIVA_DADO_MIN;

    iniciativa = fila_calcular_iniciativa(
        velocidade,
        valor_dado
    );

    if (iniciativa < 0)
        return 0;

    if (!fila_inserir_iniciativa(
            fila, participante, iniciativa))
        return 0;

    NoFila *atual = fila->inicio;

    while (atual != NULL) {
        if (atual->participante == participante) {
            atual->valor_dado = valor_dado;
            break;
        }

        atual = atual->prox;
    }

    return 1;
}
