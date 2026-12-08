#include "desfazer.h"

#include <stdlib.h>
#include <string.h>

void desfazer_acoes_inicializar(PilhaAcoesDesfazer *pilha)
{
    if (pilha != NULL)
        *pilha = (PilhaAcoesDesfazer){0};
}

void desfazer_descartar(EstadoBatalha *estado)
{
    for (int i = 0; i < MAX_EQUIPE; ++i)
        pilha_liberar(&estado->aliados[i].efeitos);
    for (int i = 0; i < MAX_INIMIGOS; ++i)
        pilha_liberar(&estado->inimigos[i].efeitos);
    *estado = (EstadoBatalha){0};
}

void desfazer_acoes_liberar(PilhaAcoesDesfazer *pilha)
{
    if (pilha == NULL)
        return;
    for (int i = 0; i < pilha->quantidade; ++i)
        desfazer_descartar(&pilha->registros[i]);
    pilha->quantidade = 0;
}

static int copiar(EstadoCombatente *e, const Combatente *c)
{
    e->hp = c->atributos.hp;
    e->mp = c->atributos.mp;
    e->defendendo = c->defendendo;
    e->esquivando = c->esquivando;
    e->turno_postura = c->turno_postura;
    return pilha_clonar(&c->efeitos, &e->efeitos);
}

/* Os efeitos copiados mudam de dono, entao restaurar nao precisa alocar nada. */
static void restaurar(Combatente *c, EstadoCombatente *e)
{
    c->atributos.hp = e->hp;
    c->atributos.mp = e->mp;
    c->vivo = e->hp > 0;
    c->defendendo = e->defendendo;
    c->esquivando = e->esquivando;
    c->turno_postura = e->turno_postura;
    pilha_liberar(&c->efeitos);
    c->efeitos = e->efeitos;
    e->efeitos.topo = NULL;
}

int desfazer_capturar(EstadoBatalha *estado, const Batalha *b, Combatente *autor)
{
    *estado = (EstadoBatalha){
        .autor = autor,
        .turno = b->turno_atual,
        .log_inicio = b->historico.proxima_sequencia
    };
    /* Quem esta agindo ja saiu da fila, por isso ele fica em "autor". */
    for (const NoFila *no = b->ordem_turnos.inicio; no != NULL; no = no->prox)
        estado->fila[estado->tamanho_fila++] = no->participante;

    int ok = 1;
    for (int i = 0; i < b->aliados->quantidade; ++i)
        ok = copiar(&estado->aliados[i], &b->aliados->membros[i]) && ok;
    for (int i = 0; i < b->qtd_inimigos; ++i)
        ok = copiar(&estado->inimigos[i], &b->inimigos[i]) && ok;
    if (!ok)
        desfazer_descartar(estado);
    return ok;
}

void desfazer_empilhar(PilhaAcoesDesfazer *pilha, EstadoBatalha *estado)
{
    /* Sem usos restantes, guardar estados seria desperdicio. */
    if (pilha->usos >= MAX_DESFAZER)
    {
        desfazer_descartar(estado);
        return;
    }
    if (pilha->quantidade == MAX_DESFAZER)
    {
        desfazer_descartar(&pilha->registros[0]);
        memmove(pilha->registros, pilha->registros + 1,
                sizeof(pilha->registros[0]) * (MAX_DESFAZER - 1));
        --pilha->quantidade;
    }
    pilha->registros[pilha->quantidade++] = *estado;
}

int desfazer_acoes_pode_usar(const PilhaAcoesDesfazer *pilha)
{
    return pilha != NULL && pilha->quantidade > 0 && pilha->usos < MAX_DESFAZER;
}

/* Remonta a fila de turnos fotografada e o no de quem estava agindo. */
static int remontar_turnos(const EstadoBatalha *estado, Fila *fila, NoFila **atual)
{
    fila_inicializar(fila);
    *atual = calloc(1, sizeof(**atual));
    int ok = *atual != NULL;
    for (int i = 0; ok && i < estado->tamanho_fila; ++i)
        ok = fila_enfileirar(fila, estado->fila[i]);
    if (!ok)
    {
        fila_liberar(fila);
        free(*atual);
        return 0;
    }
    (*atual)->participante = estado->autor;
    return 1;
}

int desfazer_acoes_aplicar(PilhaAcoesDesfazer *pilha, Batalha *b)
{
    if (b == NULL || !desfazer_acoes_pode_usar(pilha) || pilha != b->acoes_desfazer)
        return 0;

    /* Tudo que pode falhar vem primeiro; depois daqui so ha copias. */
    EstadoBatalha *estado = &pilha->registros[pilha->quantidade - 1];
    Fila fila;
    NoFila *atual;
    if (!remontar_turnos(estado, &fila, &atual))
        return 0;
    if (estado->item.quantidade != 0 && !lista_inserir(b->inventario, &estado->item))
    {
        fila_liberar(&fila);
        free(atual);
        return 0;
    }

    fila_liberar(&b->ordem_turnos);
    free(b->no_atual);
    b->ordem_turnos = fila;
    b->no_atual = atual;
    b->turno_atual = estado->turno;
    for (int i = 0; i < b->aliados->quantidade; ++i)
        restaurar(&b->aliados->membros[i], &estado->aliados[i]);
    for (int i = 0; i < b->qtd_inimigos; ++i)
        restaurar(&b->inimigos[i], &estado->inimigos[i]);

    /* O historico nao e apagado: o que voltou no tempo aparece como desfeito. */
    log_marcar_desfeito(&b->historico, estado->log_inicio, b->historico.proxima_sequencia - 1);
    log_registrar_desfazer(&b->historico, b->turno_atual, estado->autor->nome, estado->log_inicio);

    desfazer_descartar(estado);
    --pilha->quantidade;
    ++pilha->usos;
    batalha_verificar_estado(b);
    return 1;
}
