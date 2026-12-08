# Créditos e licenças de terceiros

Toda a arte (personagens, monstros, itens, cenário), as músicas e os efeitos sonoros do jogo são **originais**, gerados pelo próprio código. O projeto não usa imagens nem arquivos de áudio de outros jogos.

Algumas técnicas e trechos de código vieram de projetos abertos. Eles estão listados abaixo, com a licença de cada um.

## Eruption Engine (Apache License 2.0)

- **Projeto:** https://github.com/eruptionlabs/eruption-engine (Copyright 2026 Gdg Soluções Digitais LTDA).
- **Licença:** Apache License 2.0. O texto completo está em [`licencas/Apache-2.0-Eruption-Engine.txt`](licencas/Apache-2.0-Eruption-Engine.txt) e o aviso original (NOTICE) em [`licencas/NOTICE-Eruption-Engine.txt`](licencas/NOTICE-Eruption-Engine.txt).

O Eruption Engine é feito em C++ com Vulkan e não foi copiado como projeto. Algumas ideias e trechos de shader foram **adaptados** para GLSL 330 / GLSL ES 100 (Raylib e WebGL):

| O que foi adaptado | Arquivo original no Eruption | Onde está aqui |
|---|---|---|
| Leitura "bilinear nítida" dos sprites (pixel art nítido com borda suave) | `shaders/common/sprite_sample.glsl` | `src/interface/visual.c` (`FS_BONECO`) |
| Luz hemisférica céu/chão + sol + luz mínima nos sprites | `shaders/lighting/forward_sprite.frag` | `src/interface/visual.c` (`FS_BONECO`) |
| FBM de ondas da água e células (Voronoi) da crosta da lava | `shaders/water/liquid.frag` | `src/interface/cenario.c` (`FS_AGUA`) |

Mudanças feitas na adaptação:
- tradução para GLSL 100/330;
- remoção dos recursos de Vulkan (texturas bindless, UBOs, paletas);
- valores ajustados para a cena do jogo.

## Simplex noise 2D (domínio público)

A função `snoise` em `src/interface/cenario.c` é o simplex noise 2D de **Stefan Gustavson e Ian McEwan** (Ashima Arts), publicado em domínio público. A mesma função aparece no Eruption Engine.

## Fonte DejaVu Sans

A fonte em `assets/fonte.ttf` é a **DejaVu Sans**, de licença livre. O texto da licença está em [`assets/LICENCA_FONTE_DejaVu.txt`](assets/LICENCA_FONTE_DejaVu.txt).

## Raylib (zlib/libpng)

A biblioteca gráfica é a **Raylib** (https://www.raylib.com), de Ramon Santamaria e colaboradores, sob a licença zlib/libpng. Ela não vai dentro do repositório e é baixada à parte (ver o README).

## Referência de estilo

O visual (bonecos chibi de anime em cenário 2,5D, monstros fofos) segue o **gênero** dos RPGs online dos anos 2000. Nenhum personagem, monstro, nome ou arte desses jogos foi copiado.
