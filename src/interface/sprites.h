#ifndef SPRITES_H
#define SPRITES_H

#include <stdbool.h>
#include "raylib.h"
#include "../personagens/personagens.h"

typedef int Classe;          /* ClassePersonagem dos herois jogaveis */
#define CLASSE_TOTAL 6
/* mesma ordem de TipoInimigo (inimigos/inimigo.h) */
enum { MON_GOBLIN, MON_ORC, MON_ESQUELETO, MON_MAGO_SOMBRIO, MON_LOBISOMEM, MON_CHEFE, MON_TOTAL };

/* Bonecos chibi em pixel art, desenhados por codigo (arte original).
 * (x, y) e o ponto embaixo, no meio dos pes. t = tempo, para animar. */

// Desenha um heroi da classe. olhando_esq espelha o desenho.
void sprite_heroi(Classe c, float x, float y, float escala, float t, bool olhando_esq);
// Desenha um monstro do tipo (TipoMonstro)
void sprite_monstro(int tipo, float x, float y, float escala, float t);
// Altura aproximada do sprite em pixels (para posicionar barras e textos)
float sprite_altura_heroi(float escala);
float sprite_altura_monstro(int tipo, float escala);
/* Icones 16 x 16 dos itens (pocoes, ervas...) e das armas de cada classe.
 * (x, y) = centro do icone. A raridade colore a joia/detalhe da arma. */
void sprite_item(const char *nome, float x, float y, float escala, float t);
void sprite_arma(int classe, int raridade, float x, float y, float escala);

/* ---- Versao 3D: cada boneco vira um "cartaz" (billboard) virado para a camera ---- */

// Cria as texturas (chamar depois de InitWindow) e libera no fim
void sprites_iniciar(void);
void sprites_finalizar(void);
// Redesenha todos os bonecos nas texturas (chamar uma vez por quadro, antes de BeginDrawing)
void sprites_preparar(float t);
// Desenha no mundo 3D com os pes em pes e a altura dada (dentro de BeginMode3D)
/* poses animadas; t = tempo (parado/andando) ou progresso de 0 a 1 (atacar/dano) */
typedef enum { POSE_PARADO, POSE_ANDAR, POSE_ATACAR, POSE_DANO } Pose;
void sprite3d_heroi(Camera3D cam, Classe c, Vector3 pes, float altura, bool espelho, Pose pose, float t);
void sprite3d_monstro(Camera3D cam, int tipo, Vector3 pes, float altura, Pose pose, float t);
/* cor da luz do ambiente aplicada aos bonecos 3D */
void sprite3d_tom(Color c);
/* transparencia dos proximos bonecos 3D (255 = opaco) */
void sprite3d_alfa(unsigned char a);
/* true: o contorno dos bonecos 3D e feito no shader (visual.c) */
void sprites_contorno_no_shader(bool sim);
/* sombra projetada no chao: dir = para onde ela cai, lado = direita da camera */
void sprite3d_sombra(bool heroi, int tipo, Vector3 pes, float altura, bool espelho, Vector3 dir, Vector3 lado, Pose pose, float t);
// largura / altura do cartaz
float sprite3d_proporcao_heroi(void);
float sprite3d_proporcao_monstro(int tipo);

#endif
