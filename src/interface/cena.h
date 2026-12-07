/* Cena 3D: bonecos, arena, projeteis e particulas das batalhas e do mapa. */
#ifndef CENA_H
#define CENA_H

#include <stdbool.h>
#include "raylib.h"
#include "sprites.h"

enum { ELEM_FISICO, ELEM_FOGO, ELEM_GELO, ELEM_SAGRADO, ELEM_SOMBRA, ELEM_VENENO, ELEM_TOTAL };
enum { FORMA_ORBE, FORMA_FLECHA, FORMA_ADAGA, FORMA_BOLA_FOGO, FORMA_ESTILHACO, FORMA_LUZ, FORMA_SOPRO, FORMA_GOLPE };

Color cena_cor(int elemento);

/* junta os bonecos do quadro e depois desenha todos, do mais longe ao mais perto */
void cena_sombra(Vector3 pes, float raio);
void cena_boneco(Camera3D cam, Vector3 pes, float altura, bool heroi, int tipo, bool espelho, Pose pose, float t, unsigned char alfa);
void cena_bonecos_desenhar(Camera3D cam);
float cena_altura_monstro(int tipo);
void cena_arena(int fase, float tempo);
void cena_fogueira(Vector3 p, float tempo);

void cena_efeitos_limpar(void);
void cena_efeitos_atualizar(float dt);
void cena_efeitos_desenhar(float tempo);
int cena_projeteis(void);
float cena_tremor(void);
/* devolve quanto tempo leva ate o golpe chegar no alvo */
float cena_ataque(Vector3 de, Vector3 meio, int forma, int elemento, bool critico);
void cena_brilho(Vector3 pes, Color cor);
void cena_explosao(Vector3 p, int elemento);

#endif
