#ifndef CLASSES_H
#define CLASSES_H

#define MAX_HABILIDADES 5   /* 2 iniciais e uma por nível: 2, 3 e 4 */

typedef enum {
    CLASSE_TANK = 0,
    CLASSE_CAVALEIRO,
    CLASSE_HEALER,
    CLASSE_ARQUEIRO,
    CLASSE_MAGO,
    CLASSE_ASSASSINO,
    CLASSE_MONSTRO,
    CLASSE_BOSS
} ClassePersonagem;

typedef enum {
    HAB_DANO_FISICO = 0,
    HAB_DANO_MAGICO,
    HAB_CURA,
    HAB_BUFF,
    HAB_DEBUFF
} TipoHabilidade;

typedef enum {
    ELEM_FISICO,
    ELEM_FOGO,
    ELEM_GELO,
    ELEM_SAGRADO,
    ELEM_SOMBRA,
    ELEM_VENENO,
    ELEM_TOTAL
} Elemento;

typedef struct {
    int hp;
    int hp_max;
    int mp;
    int mp_max;
    int ataque;
    int defesa;
    int velocidade;
    int inteligencia;
    int sorte;
} Atributos;

typedef struct {
    char nome[50];
    int custo_mp;
    int poder;
    TipoHabilidade tipo;
    int alvo_em_area;
    int pode_autousar;
    int desbloqueada;
    int nivel_minimo;   /* nível em que a habilidade é liberada sozinha */
    int tipo_efeito;    /* 0 = nenhum; macros de pilha.h */
    int valor_efeito;
    int duracao_efeito;
    int elemento;
} Habilidade;

Atributos classe_atributos_base(ClassePersonagem classe);
int classe_habilidades_iniciais(ClassePersonagem classe, Habilidade *destino, int max_habilidades);
int classe_eh_jogavel(ClassePersonagem classe);
const char *classe_nome(ClassePersonagem classe);

#endif