/* Sprites chibi originais desenhados com retangulos (pixel art). */
#include <math.h>
#include <string.h>
#include "raylib.h"
#include "sprites.h"
#include "rlgl.h"

/* ---------- Pincel de pixels ---------- */

#define RT_TAM 192        /* textura onde cada boneco e desenhado para o 3D */

static float OX, OY, S;   /* canto superior esquerdo e tamanho do pixel */
static int LARG;          /* largura do sprite em pixels, para espelhar */
static bool ESPELHO;
static bool PARA_TEXTURA;
static bool CONTORNANDO_PX;
/* pose do quadro sendo desenhado: inclinacao (cis), cor de dano, passo e subida */
static float CIS;
static Color FLASH;
static int PASSO, DESLOC_Y;
static int ALVO_ALTURA = RT_TAM;   /* altura da textura onde se desenha (para inverter) */
static int ALT_ATUAL;              /* altura da grade do desenho atual */  /* desenhando o contorno escuro dos herois */ /* desenhando numa textura (de cabeca para baixo, sem sombra) */

static void comecar(float x, float y, float escala, int largura, int altura, bool espelho){
    S = escala;
    LARG = largura;
    ESPELHO = espelho;
    ALT_ATUAL = altura;
    OX = x - largura * escala / 2;
    OY = y - altura * escala;
}

static void px(int x, int y, int w, int h, Color c){
    y += DESLOC_Y;
    float rx = ESPELHO ? OX + (LARG - x - w) * S : OX + x * S;
    float incl = CIS * (ALT_ATUAL - (y + h * 0.5f)) * S;   /* inclina o topo (ataque/dano) */
    rx += ESPELHO ? -incl : incl;
    float ry = floorf(OY + y * S);
    float alt = ceilf(h * S);
    /* a textura de renderizacao fica invertida; desenhando invertido ela sai certa */
    if(PARA_TEXTURA) ry = ALVO_ALTURA - ry - alt;
    if(CONTORNANDO_PX){ if(c.a < 120) return; c = (Color){52, 32, 30, 255}; }
    else if(FLASH.a){   /* tom de dano por cima */
        float f = FLASH.a / 255.0f;
        c = (Color){(unsigned char)(c.r + (FLASH.r - c.r) * f), (unsigned char)(c.g + (FLASH.g - c.g) * f), (unsigned char)(c.b + (FLASH.b - c.b) * f), c.a};
    }
    DrawRectangle((int)floorf(rx), (int)ry, (int)ceilf(w * S), (int)alt, c);
}

static Color rgb(int r, int g, int b){ return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255}; }
static Color rgba(int r, int g, int b, int a){ return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a}; }

static void sombra(float x, float y, float largura){
    if(PARA_TEXTURA) return;   /* no 3D a sombra e desenhada no chao */
    DrawEllipse((int)x, (int)y, largura, largura * 0.28f, rgba(0, 0, 0, 90));
}

/* ---------- Herois (estilo anime pintado, grade 32 x 48) ----------
 * Desenho chibi com cabeca grande, olhos grandes de anime e pintura em
 * "cel shading": cada cor tem luz, tom base e sombra. A grade tem o dobro
 * de pontos do desenho antigo, entao cada ponto vale meia "escala". */

static const Color PELE = {255, 222, 196, 255};
static const Color PELE_SOMBRA = {238, 178, 150, 255};
static const Color OLHO = {44, 28, 34, 255};
static const Color BRILHO = {255, 255, 255, 255};
static const Color BOCA = {200, 96, 96, 255};

static Color tom(Color c, float f){   /* f < 1 escurece, f > 1 clareia */
    float r = c.r * f, g = c.g * f, b = c.b * f;
    return rgba(r > 255 ? 255 : (int)r, g > 255 ? 255 : (int)g, b > 255 ? 255 : (int)b, c.a);
}

/* retangulo em cel shading: um terco da direita na sombra, borda de cima clara */
static void cel(int x, int y, int w, int h, Color c){
    px(x, y, w, h, c);
    int s = w / 3; if(s < 1) s = 1;
    px(x + w - s, y, s, h, tom(c, 0.76f));
    if(w > 1) px(x, y, w - s, 1, tom(c, 1.16f));
}

/* elipse pintada em 4 faixas (sombra, meia-luz, base, brilho).
 * Cada linha vira poucos retangulos (um por faixa), o que deixa barato. */
static void elipse(float cx, float cy, float rx, float ry, Color c, float ymin, float ymax){
    const float lx = -0.55f, ly = -0.62f, lz = 0.56f;   /* luz de cima e da esquerda */
    static const float f[4] = {0.70f, 0.88f, 1.0f, 1.22f};
    int y0 = (int)floorf(cy - ry), y1 = (int)ceilf(cy + ry);
    for(int y = y0; y <= y1; y++){
        if(y < ymin || y > ymax) continue;
        float dy = (y + 0.5f - cy) / ry;
        if(dy * dy >= 1) continue;
        float meia = rx * sqrtf(1 - dy * dy);
        int xa = (int)floorf(cx - meia + 0.5f), xb = (int)ceilf(cx + meia - 0.5f);
        int inicio = xa, faixa_ant = -1;
        for(int x = xa; x <= xb + 1; x++){
            int faixa = -1;
            if(x <= xb){
                float dx = (x + 0.5f - cx) / rx;
                float d2 = dx * dx + dy * dy;
                float nz = d2 < 1 ? sqrtf(1 - d2) : 0;
                float l = dx * lx + dy * ly + nz * lz;
                faixa = l > 0.80f ? 3 : l > 0.42f ? 2 : l > 0.05f ? 1 : 0;
            }
            if(faixa != faixa_ant){
                if(faixa_ant >= 0) px(inicio, y, x - inicio, 1, tom(c, f[faixa_ant]));
                inicio = x; faixa_ant = faixa;
            }
        }
    }
}
#define TUDO -100, 100

static float PISCA;   /* 1 = olhos fechados neste quadro */

/* rosto de anime: olhos grandes com iris em degrade e dois brilhos */
static void rosto_anime(Color iris){
    elipse(16, 15.5f, 8.2f, 8.6f, PELE, TUDO);
    px(12, 23, 9, 1, PELE); px(14, 24, 5, 1, PELE_SOMBRA);
    for(int lado = 0; lado < 2; lado++){
        int x = lado ? 19 : 10;
        if(PISCA > 0.5f){ px(x, 17, 4, 1, OLHO); continue; }
        px(x, 14, 4, 1, OLHO);                          /* cilios */
        px(lado ? x + 4 : x - 1, 14, 1, 1, OLHO);
        px(x, 15, 4, 4, iris);
        px(x, 15, 4, 1, tom(iris, 0.5f));
        px(x + 1, 16, 2, 2, tom(iris, 0.38f));          /* pupila */
        px(x + 1, 18, 2, 1, tom(iris, 1.45f));          /* luz de baixo */
        px(x, 15, 1, 2, BRILHO);
        px(x + 3, 18, 1, 1, BRILHO);
        px(x, 19, 4, 1, PELE_SOMBRA);
    }
    px(16, 20, 1, 1, PELE_SOMBRA);
    px(15, 22, 3, 1, BOCA);
    px(8, 20, 2, 1, rgba(255, 140, 150, 170)); px(23, 20, 2, 1, rgba(255, 140, 150, 170));
}

/* cabelo: 0 curto repicado, 1 comprido, 2 espetado. O comprido tem a parte
 * de tras desenhada antes do corpo (cabelo_tras). */
static void cabelo_tras(Color c){ elipse(16, 22, 10.5f, 14, tom(c, 0.82f), TUDO); }

static void cabelo_frente(Color c, int estilo){
    elipse(16, 12, 9.6f, 8.2f, c, -100, 11);            /* topo da cabeca */
    static const int franja[9] = {4, 6, 3, 5, 6, 4, 5, 3, 4};
    for(int i = 0; i < 9; i++){
        Color k = (i % 3 == 1) ? tom(c, 0.85f) : c;
        px(8 + i * 2, 10, 2, franja[i], k);
        px(8 + i * 2 + 1, 10 + franja[i], 1, 1, k);
    }
    px(6, 9, 3, 13, c); px(6, 22, 2, 2, c);              /* mechas do lado */
    px(24, 9, 3, 13, tom(c, 0.78f)); px(25, 22, 2, 2, tom(c, 0.78f));
    px(6, 12, 1, 10, tom(c, 0.7f));
    px(10, 6, 4, 1, tom(c, 1.4f)); px(15, 5, 4, 1, tom(c, 1.4f)); px(20, 6, 2, 1, tom(c, 1.3f));   /* anel de brilho */
    if(estilo == 2){
        px(9, 2, 3, 4, c); px(14, 0, 3, 5, c); px(19, 1, 3, 4, tom(c, 0.9f)); px(23, 4, 3, 3, tom(c, 0.8f));
        px(14, 0, 1, 2, tom(c, 1.3f));
    }
    if(estilo == 1){ px(5, 14, 2, 14, c); px(25, 14, 2, 14, tom(c, 0.78f)); }
}

static void pernas(Color calca, Color bota){
    int l = PASSO > 0 ? 2 : 0, r = PASSO < 0 ? 2 : 0;   /* perna que sobe no passo */
    cel(12, 37 - l, 4, 6, calca); cel(17, 37 - r, 4, 6, calca);
    cel(11, 42 - l, 5, 5, bota); cel(17, 42 - r, 5, 5, bota);
    px(11, 46 - l, 5, 1, tom(bota, 0.6f)); px(17, 46 - r, 5, 1, tom(bota, 0.6f));
}

static void bracos(Color manga){
    cel(7, 27, 3, 9, manga); cel(23, 27, 3, 9, tom(manga, 0.9f));
    elipse(8.5f, 37, 1.9f, 1.7f, PELE, TUDO); elipse(24.5f, 37, 1.9f, 1.7f, PELE, TUDO);
}

static void pescoco(void){ px(14, 23, 5, 4, PELE_SOMBRA); }

/* Tank: cruzado de armadura prateada com tabardo azul e escudo de torre */
static void heroi_tank(void){
    Color aco = rgb(196, 204, 220), azul = rgb(62, 96, 186), ouro = rgb(240, 196, 84), cabelo = rgb(126, 82, 52);
    cel(9, 25, 15, 18, rgb(150, 40, 48));               /* capa vermelha */
    pernas(rgb(90, 96, 116), rgb(118, 124, 140));
    cel(10, 26, 13, 12, aco);
    cel(12, 28, 9, 12, azul);                           /* tabardo */
    px(12, 28, 9, 1, ouro); px(12, 39, 9, 1, ouro);
    px(15, 30, 3, 7, ouro); px(13, 32, 7, 2, ouro);     /* cruz */
    elipse(8, 27, 4, 3, aco, TUDO); elipse(25, 27, 4, 3, aco, TUDO);   /* ombreiras */
    px(5, 26, 6, 1, ouro); px(22, 26, 6, 1, ouro);
    bracos(aco);
    pescoco();
    rosto_anime(rgb(70, 130, 220));
    cabelo_frente(cabelo, 0);
    px(7, 9, 19, 2, ouro);                              /* tiara de metal */
    px(15, 8, 3, 3, rgb(90, 170, 255));
    cel(0, 25, 9, 20, rgb(150, 156, 176));              /* escudo de torre */
    px(1, 26, 7, 18, rgb(240, 238, 230));
    px(3, 28, 3, 14, azul); px(1, 32, 7, 3, azul);
    px(1, 26, 7, 1, ouro); px(1, 43, 7, 1, ouro);
    elipse(4.5f, 33.5f, 1.6f, 1.6f, ouro, TUDO);
}

/* Cavaleiro: ruivo de armadura leve, capa azul e espada longa erguida */
static void heroi_cavaleiro(void){
    Color aco = rgb(214, 220, 234), vermelho = rgb(196, 52, 56), azul = rgb(48, 82, 176), ouro = rgb(240, 200, 80);
    cel(8, 25, 17, 20, tom(azul, 0.8f));                /* capa */
    pernas(rgb(92, 64, 52), rgb(122, 84, 58));
    cel(10, 26, 13, 12, vermelho);                      /* tunica */
    cel(11, 26, 11, 7, aco);                            /* peitoral */
    px(15, 27, 3, 3, ouro);
    px(10, 36, 13, 2, rgb(90, 60, 40)); px(15, 36, 3, 2, ouro);   /* cinto */
    elipse(8, 27, 3.4f, 2.6f, aco, TUDO); elipse(25, 27, 3.4f, 2.6f, aco, TUDO);
    bracos(vermelho);
    pescoco();
    rosto_anime(rgb(60, 170, 120));
    cabelo_frente(rgb(214, 74, 52), 2);
    px(27, 6, 2, 28, rgb(236, 240, 250)); px(29, 7, 1, 26, rgb(168, 176, 196));   /* espada */
    px(27, 5, 1, 1, BRILHO);
    px(24, 33, 8, 2, ouro); px(27, 35, 2, 5, rgb(110, 70, 40)); elipse(28, 41, 1.5f, 1.3f, ouro, TUDO);
}

/* Healer: sacerdotisa loira de cabelo comprido, veste branca e rosa, cajado com anel */
static void heroi_healer(void){
    Color branco = rgb(250, 248, 252), rosa = rgb(236, 140, 170), ouro = rgb(244, 206, 96), cabelo = rgb(250, 222, 140);
    cabelo_tras(cabelo);
    pernas(rgb(238, 234, 244), rgb(200, 160, 130));
    cel(9, 26, 15, 16, branco);                         /* veste longa */
    px(10, 40, 13, 2, rosa);
    cel(13, 26, 7, 14, rosa);                           /* estola */
    px(13, 26, 7, 1, ouro);
    px(15, 30, 3, 6, ouro); px(14, 32, 5, 2, ouro);     /* cruz */
    px(11, 25, 11, 2, ouro);                            /* gola */
    bracos(branco);
    pescoco();
    rosto_anime(rgb(80, 150, 230));
    cabelo_frente(cabelo, 1);
    px(8, 6, 17, 2, rosa); elipse(16, 6, 2.2f, 2, ouro, TUDO);   /* fita */
    px(27, 12, 2, 34, rgb(214, 186, 140)); px(28, 13, 1, 32, rgb(170, 140, 100));   /* cajado */
    elipse(28, 8, 4.5f, 4.5f, ouro, TUDO);
    elipse(28, 8, 2.4f, 2.4f, rgb(255, 246, 200), TUDO);
}

/* Arqueiro: cacador ruivo com capuz verde abaixado, colete de couro, aljava e arco */
static void heroi_arqueiro(void){
    Color verde = rgb(78, 150, 80), couro = rgb(160, 108, 64), creme = rgb(236, 222, 186), cabelo = rgb(222, 128, 60);
    cel(22, 20, 5, 18, tom(couro, 0.75f));              /* aljava nas costas */
    px(23, 16, 1, 5, rgb(240, 240, 240)); px(25, 15, 1, 6, rgb(240, 240, 240));
    px(23, 15, 1, 1, rgb(230, 60, 60)); px(25, 14, 1, 1, rgb(230, 60, 60));
    pernas(rgb(110, 84, 56), rgb(120, 78, 46));
    cel(10, 26, 13, 12, creme);
    cel(11, 27, 11, 10, couro);                         /* colete */
    px(16, 27, 1, 10, tom(couro, 0.6f));
    px(10, 36, 13, 2, rgb(70, 46, 30)); px(15, 36, 2, 2, rgb(220, 196, 120));
    elipse(16, 26, 9, 3, verde, TUDO);                  /* capuz abaixado */
    bracos(verde);
    pescoco();
    rosto_anime(rgb(110, 170, 70));
    cabelo_frente(cabelo, 0);
    px(22, 7, 4, 2, rgb(250, 250, 236)); px(24, 5, 2, 2, rgb(250, 250, 236));   /* pena */
    px(1, 14, 2, 2, couro); px(2, 16, 2, 4, couro); px(3, 20, 2, 16, couro); px(2, 36, 2, 4, couro); px(1, 40, 2, 2, couro);   /* arco */
    px(4, 26, 1, 4, rgb(220, 190, 110));
    px(1, 15, 1, 27, rgba(244, 244, 244, 210));
}

/* Mago: cabelo lilas comprido, chapeu de bruxo, manto roxo e orbe */
static void heroi_mago(void){
    Color roxo = rgb(118, 64, 182), roxo_esc = rgb(70, 36, 120), ouro = rgb(244, 206, 90), cabelo = rgb(196, 184, 236);
    cabelo_tras(cabelo);
    cel(7, 26, 19, 20, roxo_esc);                       /* manto aberto */
    pernas(rgb(60, 40, 80), rgb(80, 52, 96));
    cel(10, 26, 13, 15, roxo);
    px(15, 26, 3, 15, ouro);
    px(12, 30, 9, 2, rgb(210, 70, 96));                 /* faixa */
    bracos(roxo);
    pescoco();
    rosto_anime(rgb(190, 110, 240));
    cabelo_frente(cabelo, 1);
    elipse(16, 9, 14, 3, roxo_esc, TUDO);               /* aba do chapeu */
    cel(10, 1, 12, 8, roxo);
    px(12, -2, 8, 3, roxo); px(15, -4, 6, 2, roxo); px(19, -5, 5, 1, tom(roxo, 0.8f)); px(23, -4, 2, 2, tom(roxo, 0.7f));
    px(10, 6, 12, 2, ouro);
    elipse(16, 7, 1.6f, 1.4f, rgb(110, 220, 255), TUDO);
    elipse(26, 31, 3.6f, 3.6f, rgb(110, 200, 255), TUDO);   /* orbe */
    px(25, 29, 1, 1, BRILHO);
}

/* Assassino: cabelo prateado espetado, roupa escura justa, cachecol vermelho e laminas duplas */
static void heroi_assassino(void){
    Color escuro = rgb(58, 50, 76), roxo = rgb(150, 60, 150), vermelho = rgb(210, 46, 66), prata = rgb(230, 234, 244);
    px(22, 24, 9, 4, vermelho); px(26, 27, 5, 5, tom(vermelho, 0.8f)); px(28, 31, 3, 4, tom(vermelho, 0.65f));   /* ponta do cachecol */
    pernas(escuro, rgb(40, 34, 52));
    cel(10, 26, 13, 12, escuro);
    px(11, 30, 11, 2, roxo); px(11, 34, 11, 1, roxo);
    bracos(escuro);
    pescoco();
    rosto_anime(rgb(240, 80, 120));
    cabelo_frente(rgb(236, 236, 246), 2);
    elipse(16, 25, 8, 3, vermelho, TUDO);               /* cachecol */
    px(3, 33, 5, 2, prata); px(1, 35, 4, 2, prata); px(0, 37, 3, 1, prata); px(5, 33, 2, 4, rgb(90, 70, 110));   /* laminas */
    px(25, 33, 5, 2, prata); px(28, 35, 4, 2, prata); px(30, 37, 2, 1, prata); px(25, 33, 2, 4, rgb(90, 70, 110));
}

static void desenhar_heroi(Classe c){
    switch(c){
        case CLASSE_TANK:      heroi_tank(); break;
        case CLASSE_CAVALEIRO: heroi_cavaleiro(); break;
        case CLASSE_HEALER:    heroi_healer(); break;
        case CLASSE_ARQUEIRO:  heroi_arqueiro(); break;
        case CLASSE_MAGO:      heroi_mago(); break;
        default:               heroi_assassino(); break;
    }
}

/* nas texturas 3D o contorno e feito pelo shader dos bonecos (mais barato) */
static bool CONTORNO_NO_SHADER;
void sprites_contorno_no_shader(bool sim){ CONTORNO_NO_SHADER = sim; }

static void heroi_interno(Classe c, float x, float base_y, float escala, bool olhando_esq){
    float e = escala * 0.5f;   /* cada ponto da grade 32x48 vale meia escala */
    if(!(PARA_TEXTURA && CONTORNO_NO_SHADER)){
        float d = e < 1 ? 1 : e;
        float off[4][2] = {{-d, 0}, {d, 0}, {0, -d}, {0, d}};
        CONTORNANDO_PX = true;
        for(int i = 0; i < 4; i++){
            comecar(x + off[i][0], base_y + off[i][1], e, 32, 48, olhando_esq);
            desenhar_heroi(c);
        }
        CONTORNANDO_PX = false;
    }
    comecar(x, base_y, e, 32, 48, olhando_esq);
    desenhar_heroi(c);
}

void sprite_heroi(Classe c, float x, float y, float escala, float t, bool olhando_esq){
    float pulo = sinf(t * 4.0f) * escala * 0.4f;
    sombra(x, y, 7 * escala);
    PISCA = fmodf(t + c * 1.3f, 3.7f) < 0.14f ? 1 : 0;
    heroi_interno(c, x, y - fabsf(pulo), escala, olhando_esq);
}

/* um quadro do atlas: usa a pose e o PISCA ja definidos */
static void sprite_heroi_quadro(Classe c, float x, float y, float escala){ heroi_interno(c, x, y, escala, false); }

float sprite_altura_heroi(float escala){ return 24 * escala; }

/* ---------- Icones de itens e armas (16 x 16) ---------- */

static const Color VIDRO = {214, 232, 246, 255};
static const Color ROLHA = {150, 104, 64, 255};


/* frasco redondo com liquido: base das pocoes */
static void frasco_redondo(Color liquido){
    px(7, 1, 2, 2, ROLHA);
    px(7, 1, 2, 1, tom(ROLHA, 1.25f));
    px(6, 3, 4, 2, VIDRO);
    px(6, 3, 4, 1, BRILHO);
    px(4, 5, 8, 1, VIDRO);
    px(3, 6, 10, 1, VIDRO);
    px(2, 7, 12, 5, VIDRO);
    px(3, 12, 10, 1, VIDRO);
    px(4, 13, 8, 1, VIDRO);
    px(3, 8, 10, 1, tom(liquido, 1.35f));     /* superficie */
    px(2, 9, 12, 3, liquido);
    px(3, 12, 10, 1, tom(liquido, 0.75f));
    px(4, 13, 8, 1, tom(liquido, 0.6f));
    px(11, 9, 2, 3, tom(liquido, 0.8f));      /* sombra do lado */
    px(4, 7, 1, 3, rgba(255, 255, 255, 230)); /* brilho do vidro */
    px(5, 6, 1, 1, rgba(255, 255, 255, 200));
    px(5, 10, 1, 1, rgba(255, 255, 255, 120));
}

static void item_mana(void){ frasco_redondo(rgb(50, 110, 230)); px(9, 10, 1, 1, rgb(160, 200, 255)); }
static void item_elixir(void){ frasco_redondo(rgb(170, 70, 220)); px(9, 10, 1, 1, rgb(255, 220, 110)); }

static void item_pena(void){
    Color fogo = rgb(255, 120, 40), ouro = rgb(255, 210, 90);
    for(int i = 0; i < 12; i++){
        int larg = i < 2 ? 1 : i < 9 ? 4 : 2;
        px(2 + i, 13 - i - larg / 2, 1, larg + 1, i % 3 ? fogo : tom(fogo, 0.8f));
        px(2 + i, 13 - i, 1, 1, ouro);
    }
    px(1, 14, 1, 1, ouro); px(0, 15, 1, 1, ouro);
}

static Color TECIDO;
static void item_armadura(void){
    px(3, 2, 3, 4, TECIDO); px(10, 2, 3, 4, TECIDO);
    px(1, 3, 3, 4, tom(TECIDO, 0.8f)); px(12, 3, 3, 4, tom(TECIDO, 0.8f));
    px(4, 4, 8, 10, TECIDO);
    px(6, 2, 4, 2, rgb(30, 26, 40));
    px(10, 5, 2, 9, tom(TECIDO, 0.75f));
    px(4, 11, 8, 1, rgb(230, 190, 80)); px(5, 5, 1, 5, tom(TECIDO, 1.3f));
}

static void item_vida(void){ frasco_redondo(rgb(214, 38, 62)); px(9, 10, 1, 1, rgb(255, 150, 160)); }





static void item_bolsa(void){
    Color couro = rgb(160, 108, 64);
    px(5, 3, 6, 2, tom(couro, 0.8f));
    px(4, 5, 8, 1, rgb(220, 190, 90));
    px(3, 6, 10, 7, couro);
    px(4, 13, 8, 1, tom(couro, 0.7f));
    px(11, 6, 2, 7, tom(couro, 0.75f));
    px(4, 7, 2, 3, tom(couro, 1.2f));
}

/* armas: a cor da raridade vai na joia */
static Color JOIA;

static void arma_escudo(void){
    Color aco = rgb(176, 184, 202), madeira = rgb(150, 96, 52);
    px(3, 1, 10, 2, aco);
    px(2, 2, 12, 7, aco);
    px(3, 9, 10, 2, aco); px(4, 11, 8, 2, aco); px(5, 13, 6, 1, aco); px(6, 14, 4, 1, aco); px(7, 15, 2, 1, aco);
    px(4, 3, 8, 6, madeira); px(5, 9, 6, 2, madeira); px(6, 11, 4, 2, madeira); px(7, 13, 2, 1, madeira);
    px(7, 3, 2, 10, tom(aco, 0.85f));
    px(4, 6, 8, 2, tom(aco, 0.85f));
    px(6, 5, 4, 4, JOIA); px(6, 5, 2, 2, tom(JOIA, 1.4f));
    px(13, 2, 1, 7, tom(aco, 0.65f));
}

static void arma_espada(void){
    Color lamina = rgb(222, 228, 240), ouro = rgb(232, 190, 70), cabo = rgb(110, 70, 40);
    for(int i = 0; i < 9; i++){
        px(5 + i, 9 - i, 2, 1, lamina);
        px(6 + i, 10 - i, 1, 1, tom(lamina, 0.7f));
    }
    px(14, 0, 1, 1, BRILHO);
    px(2, 9, 1, 1, ouro); px(3, 10, 1, 1, ouro); px(4, 11, 1, 1, ouro); px(5, 12, 1, 1, ouro); px(6, 13, 1, 1, ouro);
    px(3, 12, 1, 1, cabo); px(2, 13, 1, 1, cabo); px(1, 14, 1, 1, cabo);
    px(0, 15, 1, 1, JOIA); px(4, 11, 1, 1, JOIA);
}

static void arma_cajado(void){
    Color madeira = rgb(186, 150, 104), ouro = rgb(240, 200, 80);
    for(int i = 0; i < 11; i++) px(2 + i, 15 - i, 1, 1, i % 4 == 0 ? tom(madeira, 0.75f) : madeira);
    px(10, 1, 5, 5, ouro);
    px(11, 0, 3, 7, ouro); px(9, 2, 7, 3, ouro);
    px(11, 2, 3, 3, JOIA); px(11, 2, 1, 1, BRILHO);
}

static void arma_arco(void){
    Color madeira = rgb(160, 106, 58);
    px(3, 1, 2, 1, madeira); px(5, 2, 2, 1, madeira); px(7, 3, 1, 2, madeira);
    px(8, 5, 1, 6, madeira);
    px(7, 11, 1, 2, madeira); px(5, 13, 2, 1, madeira); px(3, 14, 2, 1, madeira);
    px(8, 7, 1, 2, JOIA);
    px(3, 2, 1, 12, rgba(240, 240, 240, 220));   /* corda */
    for(int i = 0; i < 10; i++) px(3 + i, 8, 1, 1, rgb(200, 170, 120));   /* flecha */
    px(13, 7, 2, 3, rgb(220, 224, 232));
    px(2, 7, 1, 1, rgb(230, 60, 60)); px(2, 9, 1, 1, rgb(230, 60, 60));
}

static void arma_cetro(void){
    Color cabo = rgb(120, 78, 48), ouro = rgb(244, 204, 82);
    for(int i = 0; i < 10; i++) px(3 + i, 15 - i, 1, 1, cabo);
    px(10, 5, 3, 1, ouro);
    px(11, 1, 4, 4, JOIA);
    px(12, 0, 2, 6, JOIA);
    px(10, 2, 6, 2, JOIA);
    px(12, 1, 1, 2, BRILHO);
    px(9, 6, 2, 1, ouro);
}

static void arma_katar(void){
    Color lamina = rgb(226, 230, 240), cabo = rgb(70, 60, 86);
    px(4, 10, 6, 4, cabo);
    px(4, 10, 1, 4, tom(cabo, 1.3f)); px(9, 10, 1, 4, tom(cabo, 1.3f));
    px(5, 11, 4, 1, JOIA);
    px(5, 5, 4, 5, lamina); px(6, 2, 2, 3, lamina); px(6, 1, 1, 1, lamina);
    px(8, 5, 1, 5, tom(lamina, 0.7f));
    px(5, 5, 1, 3, BRILHO);
}

/* desenha o icone com o mesmo contorno escuro dos bonecos */
static void item_amuleto(void){
    Color ouro = rgb(240, 194, 84);
    for(int k = 0; k < 5; k++){ px(3 + k, 2 + k, 1, 1, ouro); px(12 - k, 2 + k, 1, 1, ouro); }
    elipse(8, 10, 4.4f, 4.4f, ouro, TUDO);
    elipse(8, 10, 2.6f, 2.6f, rgb(60, 200, 170), TUDO);
    px(7, 8, 1, 1, BRILHO);
}

static void desenhar_icone(void (*f)(void), float x, float y, float escala){
    float d = escala * 0.5f;
    if(d < 1) d = 1;
    float off[4][2] = {{-d, 0}, {d, 0}, {0, -d}, {0, d}};
    CONTORNANDO_PX = true;
    for(int i = 0; i < 4; i++){
        comecar(x + off[i][0], y + 8 * escala + off[i][1], escala, 16, 16, false);
        f();
    }
    CONTORNANDO_PX = false;
    comecar(x, y + 8 * escala, escala, 16, 16, false);
    f();
}

void sprite_item(const char *nome, float x, float y, float escala, float t){
    void (*f)(void) = item_bolsa;
    JOIA = strstr(nome, "Lend") ? rgb(255, 190, 60) : rgb(120, 200, 230);
    TECIDO = rgb(170, 178, 196);
    if(strcmp(nome, "Poção de Mana") == 0) f = item_mana;
    else if(strncmp(nome, "Pocao", 5) == 0) f = item_vida;
    else if(strcmp(nome, "Elixir") == 0) f = item_elixir;
    else if(strncmp(nome, "Pena", 4) == 0) f = item_pena;
    else if(strncmp(nome, "Armadura", 8) == 0) f = item_armadura;
    else if(strncmp(nome, "Couro", 5) == 0){ TECIDO = rgb(150, 100, 60); f = item_armadura; }
    else if(strncmp(nome, "Manto", 5) == 0){ TECIDO = rgb(110, 80, 190); f = item_armadura; }
    else if(strncmp(nome, "Escudo", 6) == 0) f = arma_escudo;
    else if(strncmp(nome, "Cajado", 6) == 0) f = arma_cajado;
    else if(strncmp(nome, "Arco", 4) == 0) f = arma_arco;
    else if(strncmp(nome, "Cetro", 5) == 0) f = arma_cetro;
    else if(strncmp(nome, "Adaga", 5) == 0) f = arma_katar;
    else if(strncmp(nome, "Amuleto", 7) == 0 || strncmp(nome, "Anel", 4) == 0) f = item_amuleto;
    else if(strncmp(nome, "Espada", 6) == 0){
        JOIA = strstr(nome, "Lendaria") ? rgb(255, 190, 60) : rgb(200, 200, 210);
        f = arma_espada;
    }
    float flut = sinf(t * 2.2f) * escala * 0.35f;   /* flutua de leve */
    desenhar_icone(f, x, y + flut, escala);
}

void sprite_arma(int classe, int raridade, float x, float y, float escala){
    static const Color joias[5] = {{200, 200, 210, 255}, {90, 220, 120, 255}, {80, 160, 255, 255}, {200, 90, 255, 255}, {255, 190, 60, 255}};
    JOIA = joias[raridade < 0 ? 0 : raridade > 4 ? 4 : raridade];
    void (*f)(void) = arma_espada;
    switch(classe){
        case CLASSE_TANK:      f = arma_escudo; break;
        case CLASSE_HEALER:    f = arma_cajado; break;
        case CLASSE_ARQUEIRO:  f = arma_arco; break;
        case CLASSE_MAGO:      f = arma_cetro; break;
        case CLASSE_ASSASSINO: f = arma_katar; break;
        default: break;
    }
    desenhar_icone(f, x, y, escala);
}

/* ---------- Monstros ---------- */


static const Color ESCURO = {44, 28, 34, 255};

/* olho grande de anime: escuro com dois brilhos (e iris colorida opcional) */
static void olho_anime(float cx, float cy, float rx, float ry, Color iris){
    elipse(cx, cy, rx, ry, ESCURO, TUDO);
    if(iris.a) elipse(cx, cy + ry * 0.3f, rx * 0.7f, ry * 0.55f, iris, TUDO);
    px((int)(cx - rx * 0.5f), (int)(cy - ry * 0.6f), 1, 2, BRILHO);
    px((int)(cx + rx * 0.3f), (int)(cy + ry * 0.4f), 1, 1, BRILHO);
}

/* Gota-de-orvalho: gelatina verde-agua em forma de gota, com broto e orvalho */

/* Dama-cogumelo: chapeu largo com pintas, rostinho, saia de lamelas e pezinhos */

/* Lobo-lunar: pelo azul acinzentado, peito branco fofo e olhos dourados */

/* Bola-de-pelo voadora: morcego redondo de orelhas enormes */

/* Goblin: capuz rasgado, orelhas pontudas, olhos amarelos e adaga */
static void goblin(void){        /* 32 x 44 */
    Color pele = rgb(126, 190, 96), capuz = rgb(140, 92, 60);
    pernas(rgb(110, 74, 48), rgb(90, 60, 40));
    px(13, 22, 7, 4, tom(pele, 0.7f));
    cel(10, 24, 13, 14, capuz);
    px(10, 36, 13, 2, rgb(70, 46, 30)); px(15, 36, 2, 2, rgb(230, 196, 90));
    bracos(capuz);
    px(25, 30, 2, 9, rgb(206, 210, 222)); px(25, 38, 2, 1, rgb(120, 80, 50));   /* adaga */
    elipse(16, 15, 9, 8.5f, pele, TUDO);                 /* cabeca */
    px(1, 12, 6, 3, pele); px(0, 11, 2, 2, pele); px(26, 12, 6, 3, tom(pele, 0.8f)); px(30, 11, 2, 2, tom(pele, 0.8f));   /* orelhas */
    px(2, 13, 4, 1, rgb(230, 140, 140)); px(26, 13, 4, 1, rgb(230, 140, 140));
    elipse(16, 9, 11, 7, capuz, -100, 10);               /* capuz */
    px(6, 10, 2, 3, capuz); px(24, 10, 2, 3, tom(capuz, 0.8f));
    px(10, 12, 4, 1, tom(pele, 0.55f)); px(18, 12, 4, 1, tom(pele, 0.55f));   /* sobrancelhas bravas */
    olho_anime(12, 15, 1.9f, 2.2f, rgb(255, 214, 60));
    olho_anime(20, 15, 1.9f, 2.2f, rgb(255, 214, 60));
    px(11, 20, 10, 1, ESCURO);
    px(12, 20, 1, 1, BRILHO); px(15, 20, 1, 1, BRILHO); px(18, 20, 1, 1, BRILHO);
    px(15, 18, 2, 1, tom(pele, 0.7f));
}

/* Aranha gorducha: abdomen listrado, olhos grandes e pernas com juntas */

/* Cavaleiro-esqueleto: elmo quebrado, olhos azuis, costelas, espada e escudo */
static void esqueleto(void){     /* 32 x 44 */
    Color osso = rgb(242, 236, 220), metal = rgb(150, 156, 172);
    pernas(osso, rgb(110, 90, 70));
    px(11, 26, 11, 12, rgb(84, 78, 104));                /* trapos */
    px(15, 21, 3, 17, tom(osso, 0.75f));                 /* coluna */
    for(int k = 0; k < 3; k++) px(11, 28 + k * 3, 11, 1, osso);   /* costelas */
    bracos(osso);
    elipse(16, 13, 8, 7.5f, osso, TUDO);                 /* cranio */
    elipse(16, 19.5f, 5, 2.6f, osso, TUDO);              /* mandibula */
    for(int k = 0; k < 4; k++) px(13 + k * 2, 19, 1, 2, ESCURO);
    elipse(12.5f, 13.5f, 2.2f, 2.4f, ESCURO, TUDO); elipse(19.5f, 13.5f, 2.2f, 2.4f, ESCURO, TUDO);
    elipse(12.5f, 13.5f, 1, 1, rgb(110, 220, 255), TUDO); elipse(19.5f, 13.5f, 1, 1, rgb(110, 220, 255), TUDO);
    px(15, 16, 2, 2, ESCURO);
    elipse(16, 8, 9, 5, metal, -100, 8);                 /* elmo */
    px(21, 4, 2, 4, rgb(80, 70, 70));                    /* amassado */
    px(26, 10, 2, 26, rgb(196, 190, 180)); px(24, 34, 6, 2, rgb(120, 90, 60));   /* espada */
    elipse(4, 31, 4, 6, rgb(130, 96, 64), TUDO);         /* escudo */
    elipse(4, 31, 1.4f, 1.6f, metal, TUDO);
}

/* Fantasminha da lanterna: lencol com cauda ondulando e lanterna acesa */

/* Orc guerreiro: coque, presas, ombreiras e machado grande */
static void orc(void){           /* 32 x 44 */
    Color pele = rgb(112, 150, 98), metal = rgb(164, 166, 180);
    pernas(rgb(88, 64, 46), rgb(64, 46, 36));
    cel(8, 22, 17, 16, pele);
    px(10, 27, 2, 2, rgb(90, 60, 40)); px(12, 29, 2, 2, rgb(90, 60, 40)); px(14, 31, 2, 2, rgb(90, 60, 40)); px(16, 33, 2, 2, rgb(90, 60, 40));
    px(8, 36, 17, 2, rgb(96, 64, 42)); px(15, 36, 3, 2, rgb(214, 180, 86));
    elipse(7, 26, 5, 3.6f, metal, TUDO); elipse(25, 26, 5, 3.6f, metal, TUDO);
    px(4, 22, 2, 3, rgb(230, 230, 238)); px(26, 22, 2, 3, rgb(230, 230, 238));
    bracos(pele);
    elipse(16, 14, 9.5f, 9, pele, TUDO);
    px(11, 0, 10, 4, rgb(54, 40, 32)); px(14, 4, 4, 2, rgb(184, 62, 52));   /* coque */
    px(9, 11, 6, 1, tom(pele, 0.55f)); px(18, 11, 6, 1, tom(pele, 0.55f));
    olho_anime(12, 14, 1.7f, 1.8f, rgb(255, 70, 50));
    olho_anime(20, 14, 1.7f, 1.8f, rgb(255, 70, 50));
    elipse(16, 17.5f, 2.2f, 1.4f, tom(pele, 0.78f), TUDO);
    px(10, 21, 12, 1, ESCURO);
    px(10, 18, 2, 4, rgb(246, 238, 210)); px(20, 18, 2, 4, rgb(246, 238, 210));   /* presas */
    px(22, 8, 1, 5, rgb(176, 98, 88));                   /* cicatriz */
    px(28, 6, 2, 38, rgb(124, 84, 48));                  /* machado */
    elipse(27, 9, 4, 6, rgb(206, 210, 222), TUDO);
}


/* Dragao Ancestral: asas com ossos, escamas, placas na barriga, chifres e olhos de fogo */


/* coroa dourada dos mini-chefes */
static void coroa(int x, int y, int larg){
    Color ouro = rgb(250, 206, 70);
    px(x, y + 3, larg, 3, ouro);
    for(int k = 0; k < 3; k++) px(x + k * (larg - 2) / 2, y, 2, 3, ouro);
    px(x, y + 5, larg, 1, tom(ouro, 0.7f));
    px(x + larg / 2 - 1, y + 3, 2, 2, rgb(230, 60, 90));
}

/* Rainha-Abelha: corpo listrado, asas transparentes batendo, ferrao e coroa */

/* Golem de Cristal: rochas empilhadas com cristais azuis e olhos brilhantes */

/* Mumia Ancestral: ataduras, um olho vermelho brilhando e toucado dourado */

/* Salamandra: lagarto de lava com manchas brilhando e chama na cauda */

/* Lobisomem: ombros largos, focinho, garras e calca rasgada */
static void lobisomem(void){     /* 36 x 48 */
    Color pelo = rgb(104, 92, 112), esc = rgb(70, 60, 80), claro = rgb(196, 182, 188), garra = rgb(244, 240, 226);
    elipse(31, 34, 4, 7, esc, TUDO); elipse(33, 28, 2.6f, 3, claro, TUDO);      /* cauda */
    cel(11, 36, 6, 10, esc); cel(20, 36, 6, 10, esc);                             /* pernas */
    cel(10, 33, 17, 6, rgb(92, 66, 50)); px(11, 39, 2, 2, rgb(92, 66, 50)); px(15, 39, 2, 1, rgb(92, 66, 50)); px(22, 39, 2, 2, rgb(92, 66, 50));
    px(9, 46, 8, 2, pelo); px(20, 46, 8, 2, pelo);
    for(int k = 0; k < 3; k++){ px(9 + k * 3, 47, 1, 1, garra); px(21 + k * 3, 47, 1, 1, garra); }
    elipse(18, 27, 10.5f, 8, pelo, TUDO);                                        /* tronco */
    elipse(18, 28, 5.5f, 6, claro, TUDO);
    elipse(7, 24, 5, 4.6f, pelo, TUDO); elipse(29, 24, 5, 4.6f, pelo, TUDO);     /* ombros */
    cel(3, 26, 5, 9, pelo); cel(28, 26, 5, 9, pelo);
    elipse(5, 36, 3.6f, 3, esc, TUDO); elipse(31, 36, 3.6f, 3, esc, TUDO);
    for(int k = 0; k < 3; k++){ px(2 + k * 2, 38, 1, 3, garra); px(29 + k * 2, 38, 1, 3, garra); }
    px(8, 0, 4, 8, pelo); px(7, 3, 2, 5, pelo); px(24, 0, 4, 8, pelo); px(27, 3, 2, 5, pelo);   /* orelhas */
    px(9, 3, 2, 4, rgb(214, 140, 150)); px(25, 3, 2, 4, rgb(214, 140, 150));
    elipse(18, 13, 10, 8.6f, pelo, TUDO);                                        /* cabeca */
    px(16, 4, 4, 2, esc); px(17, 3, 2, 2, esc);
    elipse(10, 17, 3, 4, claro, TUDO); elipse(26, 17, 3, 4, claro, TUDO);
    px(10, 9, 5, 1, ESCURO); px(21, 9, 5, 1, ESCURO);
    olho_anime(13, 12, 2, 2, rgb(255, 206, 50)); olho_anime(23, 12, 2, 2, rgb(255, 206, 50));
    elipse(18, 18, 5.4f, 4, claro, TUDO);                                        /* focinho */
    px(16, 15, 4, 2, ESCURO); px(14, 20, 8, 1, ESCURO);
    px(15, 21, 1, 2, BRILHO); px(20, 21, 1, 2, BRILHO);
}

/* Mago Sombrio: capuz fundo, olhos acesos, manto rasgado e cajado de cristal */
static void mago_sombrio(void){  /* 36 x 48 */
    Color manto = rgb(64, 48, 96), esc = rgb(40, 28, 62), luz = rgb(206, 90, 255), ouro = rgb(204, 160, 84);
    px(30, 12, 2, 35, rgb(86, 62, 54));                                           /* cajado */
    elipse(31, 8, 3.4f, 4.6f, luz, TUDO); px(30, 5, 1, 3, BRILHO);
    px(27, 10, 2, 4, ouro); px(34, 10, 2, 4, ouro); px(28, 13, 7, 2, ouro);
    cel(7, 26, 21, 19, esc);
    for(int k = 0; k < 5; k++) px(7 + k * 5, 45, 3, 2, esc);                      /* barra rasgada */
    cel(10, 25, 15, 20, manto);
    px(17, 27, 1, 18, ouro); px(10, 32, 15, 2, rgb(128, 44, 76)); px(16, 31, 3, 4, ouro);
    elipse(6, 30, 4, 6, manto, TUDO); elipse(27, 29, 4.4f, 5, manto, TUDO);      /* mangas */
    elipse(5, 36, 2.2f, 2, rgb(150, 160, 150), TUDO); elipse(30, 30, 2.2f, 2, rgb(150, 160, 150), TUDO);
    elipse(17.5f, 15, 12, 12, manto, TUDO);                                      /* capuz */
    px(16, 0, 4, 4, manto); px(19, -1, 4, 2, esc);
    elipse(17.5f, 17, 8, 8, rgb(18, 10, 28), TUDO);
    px(8, 25, 19, 2, ouro);
    px(11, 15, 5, 3, luz); px(20, 15, 5, 3, luz); px(12, 16, 2, 1, BRILHO); px(21, 16, 2, 1, BRILHO);
    px(10, 14, 2, 1, luz); px(24, 14, 2, 1, luz);
}

/* Chefe: senhor da fortaleza, armadura negra, elmo de chifres, capa e martelo em chamas */
static void chefe(void){         /* 56 x 68 */
    Color aco = rgb(70, 72, 90), esc = rgb(42, 42, 56), ouro = rgb(232, 182, 76), capa = rgb(150, 28, 44), fogo = rgb(255, 120, 40);
    elipse(28, 46, 22, 21, tom(capa, 0.7f), TUDO);                               /* capa */
    for(int k = 0; k < 6; k++) px(8 + k * 7, 62, 4, 5, tom(capa, 0.7f));
    cel(17, 50, 9, 16, esc); cel(31, 50, 9, 16, esc);                             /* pernas */
    px(17, 56, 9, 2, ouro); px(31, 56, 9, 2, ouro);
    cel(15, 63, 12, 5, aco); cel(30, 63, 12, 5, aco);
    elipse(28, 40, 15, 14, aco, TUDO);                                           /* peitoral */
    px(27, 28, 2, 22, ouro); px(18, 34, 20, 1, esc); px(19, 40, 18, 1, esc);
    elipse(28, 37, 3.6f, 3.6f, fogo, TUDO); px(27, 35, 1, 1, BRILHO);
    cel(15, 49, 26, 4, rgb(86, 54, 40)); px(25, 48, 6, 6, ouro);
    elipse(10, 31, 9, 7, aco, TUDO); elipse(46, 31, 9, 7, aco, TUDO);            /* ombreiras */
    px(5, 20, 3, 8, ouro); px(10, 18, 3, 8, ouro); px(43, 18, 3, 8, ouro); px(48, 20, 3, 8, ouro);
    cel(5, 36, 8, 12, esc); cel(43, 36, 8, 12, esc);
    elipse(9, 50, 5, 4.4f, aco, TUDO); elipse(47, 50, 5, 4.4f, aco, TUDO);
    px(46, 18, 3, 48, rgb(92, 60, 42));                                          /* martelo */
    cel(39, 8, 17, 13, esc); px(39, 10, 17, 2, ouro); px(39, 17, 17, 2, ouro);
    px(44, 13, 7, 3, fogo); px(46, 13, 3, 1, rgb(255, 230, 140));
    elipse(27, 18, 12, 12, aco, TUDO);                                           /* elmo */
    px(12, 4, 4, 11, rgb(236, 222, 196)); px(9, 0, 4, 8, rgb(236, 222, 196)); px(38, 4, 3, 11, rgb(236, 222, 196)); px(40, 0, 4, 8, rgb(236, 222, 196));
    px(17, 15, 21, 9, rgb(16, 10, 14)); px(26, 15, 3, 14, aco);
    px(19, 17, 6, 3, fogo); px(30, 17, 6, 3, fogo); px(21, 17, 2, 2, rgb(255, 240, 160)); px(32, 17, 2, 2, rgb(255, 240, 160));
    for(int k = 0; k < 4; k++) px(19 + k * 5, 25, 1, 4, esc);
    coroa(18, 3, 19);
}

typedef struct { int largura, altura; } Tamanho;
static const Tamanho tamanhos[MON_TOTAL] = {
    {16, 22}, {16, 22}, {16, 22}, {18, 24}, {18, 24}, {28, 34}
};

void sprite_monstro(int tipo, float x, float y, float escala, float t){
    if(tipo < 0 || tipo >= MON_TOTAL) tipo = MON_GOBLIN;
    Tamanho tm = tamanhos[tipo];
    float voo = (tipo == MON_MAGO_SOMBRIO) ? 2 * escala + sinf(t * 3) * escala : 0;
    float pulo = sinf(t * 3) * escala * 0.3f;
    sombra(x, y, tm.largura * escala * 0.42f);
    /* mesmo contorno escuro dos herois (4 copias deslocadas, depois o boneco) */
    float d = escala * 0.5f;
    if(d < 1) d = 1;
    float off[5][2] = {{-d, 0}, {d, 0}, {0, -d}, {0, d}, {0, 0}};
    for(int i = 0; i < 5; i++){
        if(i < 4 && PARA_TEXTURA && CONTORNO_NO_SHADER) continue;   /* contorno vem do shader */
        CONTORNANDO_PX = i < 4;
        float ox = off[i][0], oy = off[i][1];
        comecar(x + ox, y - voo - pulo + oy, escala * 0.5f, tm.largura * 2, tm.altura * 2, false);   /* grade com o dobro de pontos */
        switch(tipo){
            case MON_GOBLIN:       goblin(); break;
            case MON_ORC:          comecar(x + ox, y - pulo + oy, escala * 0.6f, 32, 44, false); orc(); break;
            case MON_ESQUELETO:    esqueleto(); break;
            case MON_MAGO_SOMBRIO: mago_sombrio(); break;
            case MON_LOBISOMEM:    lobisomem(); break;
            case MON_CHEFE:        chefe(); break;
        }
    }
    CONTORNANDO_PX = false;
}

float sprite_altura_monstro(int tipo, float escala){
    if(tipo < 0 || tipo >= MON_TOTAL) return 16 * escala;
    float voo = (tipo == MON_MAGO_SOMBRIO) ? 4 * escala : 0;
    float mult = tipo == MON_ORC ? 1.2f : 1.0f;
    return tamanhos[tipo].altura * escala * mult + voo;
}

/* ---------- Bonecos no mundo 3D (billboards) ----------
 * Cada boneco e desenhado numa textura a cada quadro (para manter a animacao)
 * e mostrado no 3D como um "cartaz" virado para a camera. */

/* ---------- Folhas de sprites (atlas) com os quadros de animacao ----------
 * Cada boneco e desenhado uma vez so, na inicializacao, em todas as poses:
 * herois: 4 parado + 4 andando + 4 atacando + 2 levando dano (14 quadros);
 * monstros: 4 parado + 3 atacando + 2 levando dano (9 quadros).
 * Cada quadro ocupa uma celula de 192 x 192 numa textura de 2048 x 2048. */

#define ATLAS 2048
#define CEL_POR_LINHA (ATLAS / RT_TAM)
#define QUADROS_HEROI 14
#define QUADROS_MONSTRO 9
#define ATLAS_M_ALT (((MON_TOTAL * QUADROS_MONSTRO + CEL_POR_LINHA - 1) / CEL_POR_LINHA) * RT_TAM)

static RenderTexture2D atlas_herois, atlas_monstros;
static bool texturas_prontas;

/* parametros de pose usados enquanto o desenho e feito (ver px) */
static void pose_zerar(void){ CIS = 0; FLASH = (Color){0, 0, 0, 0}; PASSO = 0; DESLOC_Y = 0; }

/* rastro do golpe na frente do boneco (quadro de impacto do ataque) */
static void rastro_golpe(int largura, int altura){
    for(int k = 0; k < 12; k++){
        int x = largura - 7 + (int)(4 * sinf(k * 0.26f));
        px(x, altura / 6 + k * (altura / 16), 3, 2, rgba(255, 255, 255, 220 - k * 14));
    }
}

static void aplicar_pose_heroi(int q){
    pose_zerar();
    if(q < 4){                       /* parado: respira e pisca no ultimo quadro */
        DESLOC_Y = q >= 2 ? 1 : 0;
        PISCA = q == 3 ? 1 : 0;
    } else if(q < 8){                /* andando */
        static const int passo[4] = {1, 0, -1, 0}, sobe[4] = {0, -1, 0, -1};
        PASSO = passo[q - 4]; DESLOC_Y = sobe[q - 4]; PISCA = 0;
    } else if(q < 12){               /* atacando: prepara, avanca, golpe, volta */
        static const float cis[4] = {-0.12f, 0.05f, 0.32f, 0.16f};
        CIS = cis[q - 8]; PISCA = 0;
    } else {                         /* levando dano: pisca vermelho e recua */
        FLASH = (Color){255, 70, 70, (unsigned char)(q == 12 ? 150 : 70)};
        CIS = q == 12 ? -0.22f : -0.1f; PISCA = 1;
    }
}

static void aplicar_pose_monstro(int q){
    pose_zerar();
    if(q >= 4 && q < 7){
        static const float cis[3] = {-0.15f, 0.34f, 0.14f};
        CIS = cis[q - 4];
    } else if(q >= 7){
        FLASH = (Color){255, 70, 70, (unsigned char)(q == 7 ? 150 : 70)};
        CIS = q == 7 ? -0.2f : -0.08f;
    }
}

static Rectangle celula(int indice){
    return (Rectangle){(float)(indice % CEL_POR_LINHA) * RT_TAM, (float)(indice / CEL_POR_LINHA) * RT_TAM, RT_TAM, RT_TAM};
}

static void desenhar_atlas(void){
    PARA_TEXTURA = true;
    bool contorno_antes = CONTORNO_NO_SHADER;
    CONTORNO_NO_SHADER = true;          /* o contorno vem do shader dos bonecos */
    ALVO_ALTURA = ATLAS;
    BeginTextureMode(atlas_herois);
    ClearBackground(BLANK);
    for(int c = 0; c < CLASSE_TOTAL; c++)
        for(int q = 0; q < QUADROS_HEROI; q++){
            Rectangle r = celula(c * QUADROS_HEROI + q);
            aplicar_pose_heroi(q);
            sprite_heroi_quadro((Classe)c, r.x + RT_TAM / 2.0f, r.y + RT_TAM - 6.0f, 4);
            if(q == 10){ comecar(r.x + RT_TAM / 2.0f, r.y + RT_TAM - 6.0f, 2, 32, 48, false); rastro_golpe(32, 48); }
        }
    EndTextureMode();
    ALVO_ALTURA = ATLAS_M_ALT;
    BeginTextureMode(atlas_monstros);
    ClearBackground(BLANK);
    for(int m = 0; m < MON_TOTAL; m++)
        for(int q = 0; q < QUADROS_MONSTRO; q++){
            Rectangle r = celula(m * QUADROS_MONSTRO + q);
            aplicar_pose_monstro(q);
            float t = q < 4 ? q * 0.13f + m * 0.5f : 0.3f;
            sprite_monstro(m, r.x + RT_TAM / 2.0f, r.y + RT_TAM - 6.0f, 4, t);
        }
    EndTextureMode();
    pose_zerar();
    PISCA = 0;
    ALVO_ALTURA = RT_TAM;
    CONTORNO_NO_SHADER = contorno_antes;
    PARA_TEXTURA = false;
}

void sprites_iniciar(void){
    atlas_herois = LoadRenderTexture(ATLAS, ATLAS);
    atlas_monstros = LoadRenderTexture(ATLAS, ATLAS_M_ALT);
    SetTextureFilter(atlas_herois.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(atlas_monstros.texture, TEXTURE_FILTER_POINT);
    desenhar_atlas();
    texturas_prontas = true;
}

void sprites_finalizar(void){
    if(!texturas_prontas) return;
    UnloadRenderTexture(atlas_herois);
    UnloadRenderTexture(atlas_monstros);
    texturas_prontas = false;
}

/* as folhas ja ficam prontas na inicializacao: nada a fazer por quadro */
void sprites_preparar(float t){ (void)t; }

/* qual quadro mostrar para a pose e o tempo dados */
static int quadro_heroi(Pose p, float t, float semente){
    switch(p){
        case POSE_ANDAR:   return 4 + (int)(t * 10) % 4;
        case POSE_ATACAR:  return 8 + (t >= 1 ? 3 : (int)(t * 4));
        case POSE_DANO:    return 12 + (t >= 0.5f ? 1 : 0);
        default: {
            int k = (int)(t * 3 + semente);
            return k % 9 == 8 ? 3 : (k % 4 < 2 ? 0 : 2);
        }
    }
}

static int quadro_monstro(Pose p, float t, float semente){
    switch(p){
        case POSE_ATACAR: return 4 + (t >= 1 ? 2 : (int)(t * 3));
        case POSE_DANO:   return 7 + (t >= 0.5f ? 1 : 0);
        default:          return (int)(t * 8 + semente) % 4;
    }
}

/* recorte (dentro da celula) que contem o boneco, pes na parte de baixo */
static Rectangle recorte_heroi(void){
    float w = 16 * 4 + 28, h = 24 * 4 + 22;
    return (Rectangle){RT_TAM / 2.0f - w / 2, RT_TAM - 4 - h, w, h};
}

static Rectangle recorte_monstro(int tipo){
    float mult = tipo == MON_ORC ? 1.2f : 1.0f;
    float w = tamanhos[tipo].largura * 4 * mult + 16;
    float h = sprite_altura_monstro(tipo, 4) + 14;
    if(w > RT_TAM) w = RT_TAM;
    if(h > RT_TAM - 4) h = RT_TAM - 4;
    return (Rectangle){RT_TAM / 2.0f - w / 2, RT_TAM - 4 - h, w, h};
}

/* recorte no atlas: o desenho ja foi gravado invertido, entao basta somar a posicao da celula */
static Rectangle no_atlas(Rectangle dentro, int indice){
    Rectangle c = celula(indice);
    return (Rectangle){c.x + dentro.x, c.y + dentro.y, dentro.width, dentro.height};
}

static Color TOM_3D = {255, 255, 255, 255};   /* luz do ambiente nos bonecos */
void sprite3d_tom(Color c){ TOM_3D = c; }
static unsigned char ALFA_3D = 255;
void sprite3d_alfa(unsigned char a){ ALFA_3D = a; }

/* cartaz virado para a camera (eixo vertical fixo), desenhado a mao para poder
 * espelhar trocando as coordenadas da textura */
static void cartaz(Camera3D cam, Texture2D tex, Rectangle rec, Vector3 pes, float altura, bool espelho){
    float largura = altura * rec.width / rec.height;
    Matrix v = GetCameraMatrix(cam);
    Vector3 dir = {v.m0, v.m4, v.m8};      /* direita da camera */
    float hl = largura / 2;
    float u0 = rec.x / tex.width, u1 = (rec.x + rec.width) / tex.width;
    float v0 = rec.y / tex.height, v1 = (rec.y + rec.height) / tex.height;
    if(espelho){ float t = u0; u0 = u1; u1 = t; }
    Vector3 a = {pes.x - dir.x * hl, pes.y - dir.y * hl, pes.z - dir.z * hl};
    Vector3 b = {pes.x + dir.x * hl, pes.y + dir.y * hl, pes.z + dir.z * hl};
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(TOM_3D.r, TOM_3D.g, TOM_3D.b, (unsigned char)(TOM_3D.a * ALFA_3D / 255));
    rlTexCoord2f(u0, v1); rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(u1, v1); rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(u1, v0); rlVertex3f(b.x, b.y + altura, b.z);
    rlTexCoord2f(u0, v0); rlVertex3f(a.x, a.y + altura, a.z);
    rlEnd();
    rlSetTexture(0);
}

static float semente_de(Vector3 p){ return fabsf(p.x * 1.7f + p.z * 2.3f); }

void sprite3d_heroi(Camera3D cam, Classe c, Vector3 pes, float altura, bool espelho, Pose pose, float t){
    if(!texturas_prontas) return;
    if((int)c < 0 || c >= CLASSE_TOTAL) c = CLASSE_CAVALEIRO;
    int q = quadro_heroi(pose, t, semente_de(pes));
    cartaz(cam, atlas_herois.texture, no_atlas(recorte_heroi(), c * QUADROS_HEROI + q), pes, altura, espelho);
}

void sprite3d_monstro(Camera3D cam, int tipo, Vector3 pes, float altura, Pose pose, float t){
    if(!texturas_prontas) return;
    if(tipo < 0 || tipo >= MON_TOTAL) tipo = MON_GOBLIN;
    int q = quadro_monstro(pose, t, semente_de(pes));
    cartaz(cam, atlas_monstros.texture, no_atlas(recorte_monstro(tipo), tipo * QUADROS_MONSTRO + q), pes, altura, false);
}

/* sombra do boneco deitada no chao, esticada na direcao 'dir' (luz do sol) */
static void sombra_plana(Texture2D tex, Rectangle rec, Vector3 pes, float altura, bool espelho, Vector3 dir, Vector3 lado){
    float largura = altura * rec.width / rec.height;
    float u0 = rec.x / tex.width, u1 = (rec.x + rec.width) / tex.width;
    float v0 = rec.y / tex.height, v1 = (rec.y + rec.height) / tex.height;
    if(espelho){ float t = u0; u0 = u1; u1 = t; }
    float y = 0.025f, hl = largura / 2, comp = altura * 0.75f;
    Vector3 a = {pes.x - lado.x * hl, y, pes.z - lado.z * hl};   /* base (pes) */
    Vector3 b = {pes.x + lado.x * hl, y, pes.z + lado.z * hl};
    Vector3 c = {b.x + dir.x * comp, y, b.z + dir.z * comp};     /* ponta (cabeca) */
    Vector3 d = {a.x + dir.x * comp, y, a.z + dir.z * comp};
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(10, 8, 20, 95);   /* preto: so a forma do desenho aparece */
    rlTexCoord2f(u0, v1); rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(u1, v1); rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(u1, v0); rlVertex3f(c.x, c.y, c.z);
    rlTexCoord2f(u0, v0); rlVertex3f(d.x, d.y, d.z);
    rlEnd();
    rlSetTexture(0);
}

void sprite3d_sombra(bool heroi, int tipo, Vector3 pes, float altura, bool espelho, Vector3 dir, Vector3 lado, Pose pose, float t){
    if(!texturas_prontas) return;
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    if(heroi){
        if(tipo < 0 || tipo >= CLASSE_TOTAL) tipo = CLASSE_CAVALEIRO;
        int q = quadro_heroi(pose, t, semente_de(pes));
        sombra_plana(atlas_herois.texture, no_atlas(recorte_heroi(), tipo * QUADROS_HEROI + q), pes, altura, espelho, dir, lado);
    } else {
        if(tipo < 0 || tipo >= MON_TOTAL) tipo = MON_GOBLIN;
        int q = quadro_monstro(pose, t, semente_de(pes));
        sombra_plana(atlas_monstros.texture, no_atlas(recorte_monstro(tipo), tipo * QUADROS_MONSTRO + q), pes, altura, false, dir, lado);
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

float sprite3d_proporcao_heroi(void){
    Rectangle r = recorte_heroi();
    return r.width / r.height;
}

float sprite3d_proporcao_monstro(int tipo){
    if(tipo < 0 || tipo >= MON_TOTAL) tipo = MON_GOBLIN;
    Rectangle r = recorte_monstro(tipo);
    return r.width / r.height;
}
