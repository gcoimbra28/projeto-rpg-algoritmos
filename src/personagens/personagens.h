#ifndef PERSONAGENS_H
#define PERSONAGENS_H

#include "../combatente/combatente.h"

#define MAX_EQUIPE 5

typedef struct {
    Combatente membros[MAX_EQUIPE];
    int quantidade;
    int pontos_atributo;
} Equipe;

/* Equipe */
void equipe_inicializar(Equipe *equipe);
int equipe_adicionar(Equipe *equipe, const char *nome, ClassePersonagem classe);
int equipe_todos_derrotados(const Equipe *equipe);
void equipe_restaurar(Equipe *equipe);
/* Encerra posturas e efeitos sem mexer em vida e mana. */
void equipe_limpar_combate(Equipe *equipe);
void equipe_liberar(Equipe *equipe);

const char *personagem_nome_classe(ClassePersonagem classe);

#endif