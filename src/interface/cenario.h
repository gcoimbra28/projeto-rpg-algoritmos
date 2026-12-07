/* Cenario 3D com texturas geradas por codigo, luz (sol + ceu + tocha),
 * nevoa, agua e lava animadas por shader. Os algoritmos de ruido da agua e
 * das celulas de lava foram adaptados do Eruption Engine (Apache-2.0) e do
 * simplex noise de Stefan Gustavson / Ian McEwan (dominio publico). */
#ifndef CENARIO_H
#define CENARIO_H

#include <stdbool.h>
#include "raylib.h"

void cenario_iniciar(void);
void cenario_finalizar(void);
bool cenario_pronto(void);

/* chamar antes de BeginMode3D: camera, tempo, fase (0..3) e onde fica a tocha */
void cenario_quadro(Camera3D cam, float tempo, int fase, Vector3 tocha);

void cenario_chao(Vector3 centro, float largura, float profundidade);  /* topo em y = 0 */
void cenario_fundo(Vector3 centro, float largura, float profundidade); /* chao escuro bem abaixo */
void cenario_parede(Vector3 centro, float lado, float altura);
void cenario_pedras(Vector3 p, int semente);
void cenario_arvore(Vector3 p, float tempo);
void cenario_agua(Vector3 centro, float largura, float profundidade, bool lava);
void cenario_bau(Vector3 p, bool aberto, float tempo);
void cenario_portao(Vector3 p, bool aberto, float tempo);
/* enfeite da fase (arbustos, flores, cristais, lapides, velas, ossos...) */
void cenario_enfeite(Vector3 p, int semente, float tempo);
/* particulas do ambiente em volta de 'centro' (folhas, poeira, nevoa, brasas) */
void cenario_ambiente(Vector3 centro, float raio, float tempo);

/* tom que os bonecos recebem da luz da fase */
Color cenario_tom_bonecos(int fase);

#endif
