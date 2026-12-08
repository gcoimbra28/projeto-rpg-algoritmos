/* Efeitos visuais da cena 3D (inspirados em motores de "diorama"):
 *  - miniatura (tilt-shift): desfoca o alto e o baixo da tela;
 *  - brilho (bloom), cores de cinema e cantos escurecidos;
 *  - luz nos bonecos: relevo calculado a partir do proprio desenho;
 *  - sombras dos bonecos projetadas no chao pela luz do sol.
 * Os shaders ficam como texto aqui dentro e funcionam no PC e no navegador. */
#ifndef VISUAL_H
#define VISUAL_H

#include <stdbool.h>
#include "raylib.h"

void visual_iniciar(int largura, int altura);
void visual_finalizar(void);

/* liga/desliga tudo (opcao do jogador) */
void visual_ativar(bool ligado);
bool visual_ativo(void);

/* A cena 3D e desenhada numa textura propria e depois passa pelos efeitos.
 * 'tela' e a textura onde o resto (textos, paineis) continua sendo desenhado.
 * foco: altura (0 = topo, 1 = base) da faixa nitida; forca: 0..1 do desfoque. */
void visual_cena_comecar(Color fundo);
void visual_cena_terminar(RenderTexture2D tela, float foco, float forca);

/* luz nos bonecos (usar em volta do desenho dos cartazes) */
void visual_luz_comecar(void);
void visual_luz_terminar(void);

/* direcao (no chao) para onde as sombras caem */
Vector3 visual_direcao_sombra(void);

#endif
