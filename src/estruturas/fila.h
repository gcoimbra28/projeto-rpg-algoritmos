#ifndef FILA_H
#define FILA_H

// Limites do valor aleatorio da iniciativa
#define INICIATIVA_DADO_MIN 1
#define INICIATIVA_DADO_MAX 20

// Estrutura definida no módulo de combatentes
typedef struct Combatente Combatente;

// No da fila simplesmente encadeada
typedef struct NoFila {
    Combatente *participante;
    int iniciativa;
    int valor_dado;
    struct NoFila *prox;
} NoFila;

// Estrutura de controle da fila
typedef struct {
    NoFila *inicio;
    NoFila *fim;
    int tamanho;
} Fila;

// Inicializa uma fila vazia
void fila_inicializar(Fila *fila);

// Calcula a iniciativa com um valor de dado informado
int fila_calcular_iniciativa(int velocidade,
                            int valor_dado);

// Gera uma iniciativa com valor aleatorio
int fila_sortear_iniciativa(int velocidade);

// Calcula a iniciativa e insere o participante
int fila_inserir_automatico(Fila *fila,
                           Combatente *participante,
                           int velocidade);

// Insere um participante em ordem de iniciativa
int fila_inserir_iniciativa(Fila *fila,
                           Combatente *participante,
                           int valor_iniciativa);

// Insere um participante no final da fila
int fila_enfileirar(Fila *fila,
                   Combatente *participante);

// Remove e retorna o primeiro participante
Combatente *fila_desenfileirar(Fila *fila);
/* Transfere a propriedade do nó para o chamador. */
NoFila *fila_retirar_no(Fila *fila);
/* Recebe um nó destacado, sem alocar memória. */
void fila_anexar_no(Fila *fila, NoFila *no);

// Consulta o primeiro participante sem remove-lo
Combatente *fila_frente(Fila *fila);

// Remove um participante especifico
int fila_remover(Fila *fila,
                 Combatente *participante);

// Verifica se a fila esta vazia
int fila_vazia(Fila *fila);

// Libera todos os nos da fila
void fila_liberar(Fila *fila);

#endif
