/* Audio do jogo: musicas e efeitos sonoros gerados por codigo (sintese),
 * sem nenhum arquivo de audio. Tudo original. */
#ifndef SOM_H
#define SOM_H

typedef enum {
    SOM_CLIQUE, SOM_GOLPE, SOM_CRITICO, SOM_MAGIA, SOM_CURA, SOM_ESQUIVA,
    SOM_BAU, SOM_PASSO, SOM_VITORIA, SOM_DERROTA, SOM_NIVEL, SOM_TOTAL
} Som;

typedef enum {
    MUS_NENHUMA = -1, MUS_MENU, MUS_FLORESTA, MUS_CAVERNA, MUS_CRIPTA, MUS_COVIL, MUS_BATALHA, MUS_TOTAL
} Musica;

void som_iniciar(void);
void som_finalizar(void);
void som_tocar(Som s);
void som_musica(Musica m);        /* troca a musica com fade (nada se ja for a mesma) */
void som_atualizar(float dt);     /* chamar uma vez por quadro (laco e fade) */
void som_volumes(int musica, int efeitos);   /* 0 a 100 */

/* som do golpe de cada arma (ataque basico de herois e monstros) */
typedef enum {
    ARMA_ESPADA, ARMA_ESCUDO, ARMA_ADAGA, ARMA_ARCO, ARMA_CAJADO, ARMA_CETRO,
    ARMA_GARRA, ARMA_MORDIDA, ARMA_RUGIDO, ARMA_TOTAL
} TipoArma;
void som_arma(TipoArma a);
/* som de magia: 'lancar' quando sai da mao, 'acertar' quando chega no alvo.
 * elemento: 0 fisico, 1 fogo, 2 gelo, 3 sagrado, 4 sombra, 5 veneno */
void som_lancar(int elemento);
void som_acertar(int elemento);

#endif
