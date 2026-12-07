/* Mapa por onde a equipe anda até encontrar os inimigos da fase (sem Raylib). */
#ifndef MAPA_H
#define MAPA_H

#define MAPA_LARGURA 26
#define MAPA_ALTURA 13
#define MAPA_RASTRO 64
#define MAPA_ENCONTRO 1.25f

/* '#' parede ou árvore   '~' água ou lava   ',' pedras   '.' chão */
typedef struct {
    char quadros[MAPA_ALTURA][MAPA_LARGURA + 1];
    float x, y;                 /* líder da equipe, em quadros */
    float inimigo_x, inimigo_y; /* centro do bando */
    float base_x, base_y;
    float rastro_x[MAPA_RASTRO], rastro_y[MAPA_RASTRO];   /* caminho que os outros seguem */
    float passo, tempo;
    int andando, esquerda, perseguindo, pronto;
} Mapa;

void mapa_gerar(Mapa *m, int fase, unsigned int semente);
int mapa_livre(const Mapa *m, float x, float y);
/* Anda na direção dada (-1 a 1). Devolve 1 quando a equipe encontra o bando. */
int mapa_atualizar(Mapa *m, float dx, float dy, float dt);

#endif
