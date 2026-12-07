#include "personagens.h"
#include <string.h>

void equipe_inicializar(Equipe *equipe)
{
    if (equipe == NULL)
        return;
    memset(equipe, 0, sizeof(Equipe));
}

int equipe_adicionar(Equipe *equipe, const char *nome, ClassePersonagem classe)
{
    if (equipe == NULL || equipe->quantidade >= MAX_EQUIPE)
        return 0;
    if (!classe_eh_jogavel(classe))
        return 0;

    int idx = equipe->quantidade;
    combatente_inicializar(&equipe->membros[idx], idx + 1, nome, classe, TIME_ALIADO);
    equipe->quantidade++;
    return 1;
}

int equipe_todos_derrotados(const Equipe *equipe)
{
    if (equipe == NULL || equipe->quantidade == 0)
        return 1;
    for (int i = 0; i < equipe->quantidade; i++)
    {
        if (combatente_esta_vivo(&equipe->membros[i]))
            return 0;
    }
    return 1;
}

void equipe_restaurar(Equipe *equipe)
{
    if (equipe == NULL)
        return;

    for (int i = 0; i < equipe->quantidade; i++)
    {
        Combatente *c = &equipe->membros[i];
        c->vivo = 1;
        c->atributos.hp = combatente_hp_max(c);
        c->atributos.mp = combatente_mp_max(c);
    }
    equipe_limpar_combate(equipe);
}

void equipe_limpar_combate(Equipe *equipe)
{
    if (equipe == NULL)
        return;

    for (int i = 0; i < equipe->quantidade; i++)
    {
        Combatente *c = &equipe->membros[i];
        c->defendendo = 0;
        c->esquivando = 0;
        c->turno_postura = 0;
        pilha_liberar(&c->efeitos);
        pilha_inicializar(&c->efeitos);
    }
}

void equipe_liberar(Equipe *equipe)
{
    if (equipe == NULL)
        return;

    for (int i = 0; i < equipe->quantidade; i++)
    {
        combatente_liberar(&equipe->membros[i]);
    }
    equipe->quantidade = 0;
}

const char *personagem_nome_classe(ClassePersonagem classe)
{
    switch (classe)
    {
    case CLASSE_TANK:
        return "Augusto";
    case CLASSE_CAVALEIRO:
        return "Valentim";
    case CLASSE_HEALER:
        return "Isadora";
    case CLASSE_ARQUEIRO:
        return "Gael";
    case CLASSE_MAGO:
        return "Morgana";
    case CLASSE_ASSASSINO:
        return "Dante";
    default:
        return "Desconhecido";
    }
}
