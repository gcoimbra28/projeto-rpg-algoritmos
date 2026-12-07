/* Sintese de audio: cada som e cada musica sao calculados amostra por amostra
 * na inicializacao (ondas seno/quadrada/triangulo/serra, ruido filtrado,
 * distorcao e envelopes) e viram Sounds da Raylib. Tudo original.
 * - efeitos gerais (clique, cura, bau...)
 * - um som de golpe por arma (espada, adaga, arco...) e por monstro
 * - um som de lancar e um de acertar por elemento (fogo, gelo, sombra...)
 * - musicas: um gerador simples para menu e fases e um especial para batalha */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "som.h"

#define TAXA 22050
#define PI_F 3.14159265f
#define ELEMENTOS 6

static Sound efeitos[SOM_TOTAL];
static Sound armas[ARMA_TOTAL];
static Sound lancar[ELEMENTOS], acertar[ELEMENTOS];
static Sound musicas[MUS_TOTAL];
static bool pronto;
static float vol_musica = 0.5f, vol_efeitos = 0.8f;
static Musica atual = MUS_NENHUMA, anterior = MUS_NENHUMA;
static float fade_atual, fade_anterior;
static unsigned int semente_ruido = 12345;

/* ------------------------------------------------------------------ */
/* Pecas basicas                                                       */
/* ------------------------------------------------------------------ */

static float ruido(void){
    semente_ruido = semente_ruido * 1664525u + 1013904223u;
    return ((semente_ruido >> 8) & 0xFFFF) / 32767.5f - 1.0f;
}
static float aleatorio01(void){ return (ruido() + 1) * 0.5f; }

/* timbres: 0 seno, 1 quadrada suave, 2 triangulo, 3 dedilhado, 4 serra, 5 serra distorcida (guitarra) */
static float onda(int timbre, float fase){
    float s = sinf(fase);
    switch(timbre){
        case 1: return s * 0.7f + sinf(fase * 3) * 0.22f + sinf(fase * 5) * 0.12f;
        case 2: return asinf(s) * (2 / PI_F);
        case 3: return s * 0.8f + sinf(fase * 2) * 0.3f;
        case 4: case 5: {
            float v = 0;
            for(int k = 1; k <= 7; k++) v += sinf(fase * k) / k;
            v *= 0.6f;
            return timbre == 5 ? tanhf(v * 3.0f) * 0.8f : v;
        }
        default: return s;
    }
}

static float freq_midi(float m){ return 440.0f * powf(2.0f, (m - 69) / 12.0f); }

/* nota com ataque curto e queda exponencial */
static void nota(float *b, int n, float t0, float dur, float f, float vol, int timbre, float queda){
    int i0 = (int)(t0 * TAXA), i1 = (int)((t0 + dur) * TAXA);
    if(i0 < 0) i0 = 0;
    if(i1 > n) i1 = n;
    for(int i = i0; i < i1; i++){
        float t = (i - i0) / (float)TAXA;
        float env = fminf(1, t / 0.006f) * expf(-t * queda);
        float fim = fminf(1, (i1 - i) / (TAXA * 0.01f));
        b[i] += onda(timbre, 2 * PI_F * f * t) * vol * env * fim;
    }
}

/* tom que desliza de f0 para f1 */
static void varrer(float *b, int n, float t0, float dur, float f0, float f1, float vol, int timbre, float queda){
    int i0 = (int)(t0 * TAXA), i1 = (int)((t0 + dur) * TAXA);
    if(i1 > n) i1 = n;
    float fase = 0;
    for(int i = i0; i < i1; i++){
        float t = (i - i0) / (float)TAXA, k = t / dur;
        fase += 2 * PI_F * (f0 + (f1 - f0) * k) / TAXA;
        float env = fminf(1, t / 0.006f) * expf(-t * queda) * fminf(1, (i1 - i) / (TAXA * 0.01f));
        b[i] += onda(timbre, fase) * vol * env;
    }
}

/* ruido passando num filtro que abre/fecha (corte0 -> corte1, de 0 a 1):
 * vira zunido de espada, chama, vento ou sopro dependendo da curva */
static void sopro(float *b, int n, float t0, float dur, float vol, float corte0, float corte1, float subida){
    int i0 = (int)(t0 * TAXA), i1 = (int)((t0 + dur) * TAXA);
    if(i1 > n) i1 = n;
    float lp = 0, lp2 = 0;
    for(int i = i0; i < i1; i++){
        float k = (i - i0) / (float)(i1 - i0);
        float a = corte0 + (corte1 - corte0) * k;
        lp += (ruido() - lp) * a;
        lp2 += (lp - lp2) * a;
        float env = powf(sinf(PI_F * powf(k, subida)), 1.5f);   /* sobe e desce */
        b[i] += lp2 * vol * env * 2.5f;
    }
}

static void bumbo(float *b, int n, float t0, float vol){
    int i0 = (int)(t0 * TAXA), i1 = i0 + (int)(0.2f * TAXA);
    float fase = 0;
    for(int i = i0; i < i1 && i < n; i++){
        float t = (i - i0) / (float)TAXA;
        fase += 2 * PI_F * (48 + 130 * expf(-t * 32)) / TAXA;
        b[i] += tanhf(sinf(fase) * 1.6f) * vol * expf(-t * 13);
    }
}

static void caixa(float *b, int n, float t0, float vol){
    int i0 = (int)(t0 * TAXA), i1 = i0 + (int)(0.18f * TAXA);
    float lp = 0;
    for(int i = i0; i < i1 && i < n; i++){
        float t = (i - i0) / (float)TAXA;
        float r = ruido();
        lp += (r - lp) * 0.55f;
        b[i] += (lp * 0.8f + sinf(2 * PI_F * 190 * t) * 0.5f * expf(-t * 40)) * vol * expf(-t * 18);
    }
}

static void chimbal(float *b, int n, float t0, float dur, float vol, float queda){
    int i0 = (int)(t0 * TAXA), i1 = i0 + (int)(dur * TAXA);
    float ant = 0;
    for(int i = i0; i < i1 && i < n; i++){
        float t = (i - i0) / (float)TAXA;
        float r = ruido();
        b[i] += (r - ant) * 0.5f * vol * expf(-t * queda);
        ant = r;
    }
}

static void baque(float *b, int n, float t0, float dur, float vol, float queda){
    int i0 = (int)(t0 * TAXA), i1 = i0 + (int)(dur * TAXA);
    float lp = 0;
    for(int i = i0; i < i1 && i < n; i++){
        float t = (i - i0) / (float)TAXA;
        lp += (ruido() - lp) * 0.25f;
        b[i] += lp * vol * expf(-t * queda);
    }
}

/* metal batendo: parciais que nao sao harmonicas (soa como sino/lamina) */
static void metal(float *b, int n, float t0, float f, float vol, float queda){
    static const float parc[5] = {1.0f, 1.37f, 1.62f, 2.31f, 2.76f};
    for(int k = 0; k < 5; k++) nota(b, n, t0, 0.8f, f * parc[k], vol / (k + 1.2f), 0, queda * (1 + k * 0.4f));
}

static Sound para_som(float *b, int n, float alvo){
    float pico = 0.0001f;
    for(int i = 0; i < n; i++) if(fabsf(b[i]) > pico) pico = fabsf(b[i]);
    short *d = (short *)MemAlloc(n * sizeof(short));
    for(int i = 0; i < n; i++) d[i] = (short)(b[i] / pico * alvo * 32767);
    Wave w = {(unsigned int)n, TAXA, 16, 1, d};
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

/* ------------------------------------------------------------------ */
/* Efeitos gerais                                                      */
/* ------------------------------------------------------------------ */

static Sound gerar_efeito(Som qual){
    int n = (int)(1.0f * TAXA);
    float *b = (float *)MemAlloc(n * sizeof(float));
    switch(qual){
    case SOM_CLIQUE:
        nota(b, n, 0, 0.06f, 1180, 0.6f, 0, 50); nota(b, n, 0.02f, 0.05f, 1760, 0.3f, 0, 60);
        n = (int)(0.08f * TAXA); break;
    case SOM_GOLPE:
        baque(b, n, 0, 0.14f, 1.0f, 28); bumbo(b, n, 0, 0.8f);
        n = (int)(0.2f * TAXA); break;
    case SOM_CRITICO:   /* camada extra: estalo forte e brilho agudo */
        bumbo(b, n, 0, 1.0f); baque(b, n, 0, 0.2f, 0.9f, 16);
        metal(b, n, 0.01f, 1480, 0.5f, 7);
        varrer(b, n, 0, 0.35f, 2400, 900, 0.25f, 0, 6);
        n = (int)(0.6f * TAXA); break;
    case SOM_MAGIA:
        varrer(b, n, 0, 0.4f, 380, 1200, 0.5f, 0, 2);
        for(int k = 0; k < 6; k++) nota(b, n, 0.05f + k * 0.05f, 0.15f, 1800 + k * 220, 0.18f, 0, 25);
        n = (int)(0.5f * TAXA); break;
    case SOM_CURA: {
        float notas[5] = {72, 76, 79, 84, 88};
        for(int k = 0; k < 5; k++) nota(b, n, k * 0.07f, 0.6f, freq_midi(notas[k]), 0.4f, 0, 5);
        for(int k = 0; k < 8; k++) nota(b, n, 0.2f + k * 0.05f, 0.2f, 2600 + aleatorio01() * 1400, 0.08f, 0, 20);
        n = (int)(0.9f * TAXA); break;
    }
    case SOM_ESQUIVA:
        sopro(b, n, 0, 0.22f, 1.0f, 0.04f, 0.5f, 0.6f);
        n = (int)(0.24f * TAXA); break;
    case SOM_BAU: {
        baque(b, n, 0, 0.08f, 0.6f, 40);
        float notas[4] = {84, 88, 91, 96};
        for(int k = 0; k < 4; k++) nota(b, n, 0.08f + k * 0.07f, 0.5f, freq_midi(notas[k]), 0.4f, 3, 6);
        break;
    }
    case SOM_PASSO:
        baque(b, n, 0, 0.06f, 0.6f, 60);
        n = (int)(0.07f * TAXA); break;
    case SOM_VITORIA: {
        float notas[5] = {60, 64, 67, 72, 72};
        float tempos[5] = {0, 0.12f, 0.24f, 0.36f, 0.5f};
        for(int k = 0; k < 5; k++) nota(b, n, tempos[k], k == 4 ? 0.45f : 0.14f, freq_midi(notas[k]), 0.5f, 1, k == 4 ? 4 : 10);
        nota(b, n, 0.5f, 0.45f, freq_midi(48), 0.4f, 2, 4);
        break;
    }
    case SOM_NIVEL: {   /* subir de nivel: arpejo subindo e brilho */
        float notas[6] = {60, 64, 67, 72, 76, 79};
        for(int k = 0; k < 6; k++) nota(b, n, k * 0.06f, 0.5f, freq_midi(notas[k]), 0.35f, 1, 5);
        nota(b, n, 0.36f, 0.6f, freq_midi(84), 0.4f, 0, 3);
        for(int k = 0; k < 10; k++) nota(b, n, 0.3f + k * 0.04f, 0.2f, 2400 + aleatorio01() * 2400, 0.1f, 0, 18);
        break;
    }
    default: {
        float notas[3] = {67, 63, 60};
        for(int k = 0; k < 3; k++) nota(b, n, k * 0.22f, 0.35f, freq_midi(notas[k]), 0.5f, 2, 4);
        break;
    }
    }
    Sound s = para_som(b, n, 0.9f);
    MemFree(b);
    return s;
}

/* ------------------------------------------------------------------ */
/* Golpes de cada arma                                                 */
/* ------------------------------------------------------------------ */

static Sound gerar_arma(TipoArma a){
    int n = (int)(0.9f * TAXA);
    float *b = (float *)MemAlloc(n * sizeof(float));
    switch(a){
    case ARMA_ESPADA:     /* zunido da lamina + tinido de metal no impacto */
        sopro(b, n, 0, 0.16f, 0.9f, 0.08f, 0.6f, 0.7f);
        metal(b, n, 0.13f, 2100, 0.55f, 10);
        bumbo(b, n, 0.13f, 0.45f);
        n = (int)(0.55f * TAXA); break;
    case ARMA_ESCUDO:     /* pancada pesada com escudo/maca */
        sopro(b, n, 0, 0.12f, 0.5f, 0.03f, 0.25f, 0.8f);
        bumbo(b, n, 0.1f, 1.0f);
        baque(b, n, 0.1f, 0.25f, 0.9f, 14);
        metal(b, n, 0.1f, 640, 0.35f, 9);
        n = (int)(0.5f * TAXA); break;
    case ARMA_ADAGA:      /* dois cortes rapidos e agudos */
        sopro(b, n, 0, 0.07f, 0.9f, 0.3f, 0.9f, 0.5f);
        sopro(b, n, 0.08f, 0.07f, 0.9f, 0.35f, 0.95f, 0.5f);
        nota(b, n, 0.06f, 0.15f, 3300, 0.15f, 0, 30);
        nota(b, n, 0.14f, 0.2f, 3900, 0.18f, 0, 25);
        n = (int)(0.3f * TAXA); break;
    case ARMA_ARCO:       /* estalo da corda e flecha cortando o ar */
        varrer(b, n, 0, 0.18f, 260, 190, 0.7f, 3, 14);
        nota(b, n, 0, 0.05f, 1200, 0.3f, 0, 60);
        sopro(b, n, 0.05f, 0.3f, 0.5f, 0.15f, 0.5f, 0.4f);
        n = (int)(0.4f * TAXA); break;
    case ARMA_CAJADO:     /* batida de madeira */
        nota(b, n, 0, 0.12f, 320, 0.7f, 0, 35);
        nota(b, n, 0, 0.08f, 780, 0.4f, 0, 45);
        baque(b, n, 0, 0.05f, 0.5f, 60);
        n = (int)(0.2f * TAXA); break;
    case ARMA_CETRO:      /* batida com brilho de cristal */
        nota(b, n, 0, 0.1f, 400, 0.6f, 0, 35);
        metal(b, n, 0.01f, 2600, 0.3f, 12);
        n = (int)(0.35f * TAXA); break;
    case ARMA_GARRA: {    /* rosnado curto + arranhao */
        int i1 = (int)(0.22f * TAXA);
        for(int i = 0; i < i1; i++){
            float t = i / (float)TAXA;
            float rosna = onda(5, 2 * PI_F * (95 + 20 * sinf(t * 60)) * t) * (0.6f + 0.4f * sinf(t * 90));
            b[i] += rosna * 0.5f * sinf(PI_F * t / 0.22f);
        }
        sopro(b, n, 0.12f, 0.12f, 0.8f, 0.4f, 0.8f, 0.4f);
        sopro(b, n, 0.16f, 0.1f, 0.6f, 0.4f, 0.8f, 0.4f);
        n = (int)(0.32f * TAXA); break;
    }
    case ARMA_MORDIDA:    /* mordida: estalo seco */
        baque(b, n, 0, 0.05f, 1.0f, 50);
        nota(b, n, 0, 0.06f, 900, 0.4f, 0, 60);
        sopro(b, n, 0.03f, 0.1f, 0.5f, 0.2f, 0.5f, 0.5f);
        n = (int)(0.18f * TAXA); break;
    default: {            /* rugido do dragao: serra grave distorcida com vibrato */
        int i1 = (int)(0.85f * TAXA);
        float fase = 0;
        for(int i = 0; i < i1; i++){
            float t = i / (float)TAXA;
            fase += 2 * PI_F * (85 - 35 * t + 8 * sinf(t * 25)) / TAXA;
            float env = fminf(1, t / 0.12f) * fminf(1, (0.85f - t) / 0.3f);
            b[i] += onda(5, fase) * 0.8f * env;
        }
        sopro(b, n, 0, 0.85f, 0.6f, 0.05f, 0.15f, 1.0f);
        n = (int)(0.9f * TAXA); break;
    }
    }
    Sound s = para_som(b, n, 0.9f);
    MemFree(b);
    return s;
}

/* ------------------------------------------------------------------ */
/* Magias por elemento                                                 */
/* ------------------------------------------------------------------ */

static Sound gerar_lancar(int e){
    int n = (int)(0.6f * TAXA);
    float *b = (float *)MemAlloc(n * sizeof(float));
    switch(e){
    case 1: sopro(b, n, 0, 0.4f, 1.0f, 0.04f, 0.35f, 0.4f); varrer(b, n, 0, 0.35f, 140, 260, 0.3f, 4, 3); break;   /* fogo: chama acendendo */
    case 2: for(int k = 0; k < 10; k++) nota(b, n, k * 0.03f, 0.25f, 2200 + aleatorio01() * 2200, 0.18f, 0, 14);
            varrer(b, n, 0, 0.35f, 600, 1400, 0.2f, 0, 4); break;                                                  /* gelo: brilho de cristais */
    case 3: { float notas[3] = {79, 83, 86}; for(int k = 0; k < 3; k++) nota(b, n, k * 0.05f, 0.5f, freq_midi(notas[k]), 0.3f, 0, 4); break; }   /* sagrado */
    case 4: varrer(b, n, 0, 0.45f, 300, 110, 0.5f, 4, 2); sopro(b, n, 0, 0.45f, 0.6f, 0.02f, 0.12f, 2.0f); break;   /* sombra: puxando pra dentro */
    case 5: for(int k = 0; k < 6; k++) varrer(b, n, k * 0.05f, 0.08f, 300 + k * 40, 700 + k * 60, 0.3f, 0, 10); break;   /* veneno: borbulha */
    default: sopro(b, n, 0, 0.25f, 0.8f, 0.1f, 0.5f, 0.6f); break;
    }
    Sound s = para_som(b, n, 0.8f);
    MemFree(b);
    return s;
}

static Sound gerar_acertar(int e){
    int n = (int)(1.0f * TAXA);
    float *b = (float *)MemAlloc(n * sizeof(float));
    switch(e){
    case 1: {   /* fogo: explosao abafada + estalos de brasa */
        bumbo(b, n, 0, 0.8f);
        sopro(b, n, 0, 0.6f, 1.0f, 0.03f, 0.2f, 0.3f);
        for(int k = 0; k < 14; k++) baque(b, n, 0.05f + aleatorio01() * 0.5f, 0.015f, 0.6f, 200);
        n = (int)(0.75f * TAXA); break;
    }
    case 2:     /* gelo: estalo agudo de cristal quebrando + tilintar */
        chimbal(b, n, 0, 0.08f, 1.0f, 30);
        metal(b, n, 0, 3100, 0.5f, 8);
        for(int k = 0; k < 8; k++) nota(b, n, 0.05f + k * 0.04f, 0.2f, 3000 + aleatorio01() * 2500, 0.15f, 0, 18);
        n = (int)(0.7f * TAXA); break;
    case 3: {   /* sagrado: sino com acorde que brilha */
        metal(b, n, 0, 880, 0.6f, 3);
        float notas[3] = {72, 76, 79};
        for(int k = 0; k < 3; k++) nota(b, n, 0, 0.9f, freq_midi(notas[k]), 0.2f, 0, 3);
        n = (int)(1.0f * TAXA); break;
    }
    case 4:     /* sombra: pancada grave e um sussurro que some */
        bumbo(b, n, 0, 0.9f);
        varrer(b, n, 0, 0.5f, 180, 50, 0.6f, 5, 5);
        sopro(b, n, 0.05f, 0.5f, 0.5f, 0.15f, 0.05f, 0.5f);
        n = (int)(0.6f * TAXA); break;
    case 5:     /* veneno: splash e bolhas estourando */
        sopro(b, n, 0, 0.15f, 0.7f, 0.2f, 0.4f, 0.5f);
        for(int k = 0; k < 9; k++) varrer(b, n, 0.05f + k * 0.045f, 0.06f, 250 + aleatorio01() * 200, 700 + aleatorio01() * 400, 0.35f, 0, 20);
        n = (int)(0.6f * TAXA); break;
    default:    /* fisico a distancia (flecha acertando) */
        baque(b, n, 0, 0.08f, 1.0f, 40); nota(b, n, 0, 0.05f, 500, 0.5f, 0, 50);
        n = (int)(0.15f * TAXA); break;
    }
    Sound s = para_som(b, n, 0.85f);
    MemFree(b);
    return s;
}

/* ------------------------------------------------------------------ */
/* Musicas de menu e fases                                             */
/* ------------------------------------------------------------------ */

typedef struct {
    float bpm;
    int tom;
    int escala[7];
    int graus[8];
    bool bateria;
    int timbre_melodia;
    unsigned int semente;
} Estilo;

static const Estilo estilos[MUS_TOTAL] = {
    {92, 60, {0, 2, 4, 5, 7, 9, 11}, {0, 5, 3, 4, 0, 5, 3, 4}, false, 3, 7},     /* menu */
    {108, 62, {0, 2, 4, 5, 7, 9, 11}, {0, 3, 4, 0, 5, 3, 4, 4}, false, 1, 11},   /* floresta */
    {84, 57, {0, 2, 3, 5, 7, 8, 10}, {0, 5, 3, 4, 0, 5, 6, 4}, false, 3, 23},    /* caverna */
    {72, 50, {0, 2, 3, 5, 7, 8, 11}, {0, 3, 4, 0, 5, 3, 4, 4}, false, 0, 31},    /* cripta */
    {120, 52, {0, 1, 3, 5, 7, 8, 10}, {0, 1, 0, 6, 0, 1, 5, 6}, true, 1, 41},    /* covil */
    {150, 57, {0, 2, 3, 5, 7, 8, 10}, {0, 5, 2, 6, 0, 5, 2, 6}, true, 1, 53},    /* batalha (gerador proprio) */
};

static int nota_escala(const Estilo *e, int grau){
    int oit = grau >= 0 ? grau / 7 : -((-grau + 6) / 7);
    int g = grau - oit * 7;
    return e->tom + e->escala[g] + 12 * oit;
}

static Sound gerar_musica(Musica m){
    const Estilo *e = &estilos[m];
    float batida = 60.0f / e->bpm;
    int compassos = 8;
    int n = (int)(compassos * 4 * batida * TAXA);
    float *b = (float *)MemAlloc(n * sizeof(float));
    unsigned int r = e->semente;
    int grau_mel = 7;
    for(int c = 0; c < compassos; c++){
        float t0 = c * 4 * batida;
        int raiz = e->graus[c];
        for(int k = 0; k < 3; k++) nota(b, n, t0, 4 * batida, freq_midi(nota_escala(e, raiz + k * 2)), 0.06f, 0, 0.4f);
        for(int bt = 0; bt < 4; bt++){
            int g = raiz + (bt == 2 ? 4 : 0);
            nota(b, n, t0 + bt * batida, batida * 0.9f, freq_midi(nota_escala(e, g) - 24), 0.22f, 2, 3);
        }
        for(int s = 0; s < 8; s++){
            r = r * 1103515245u + 12345u;
            int sorte = (r >> 16) % 100;
            if(sorte < 25 && s % 2) continue;
            if(s % 4 == 0) grau_mel = raiz + 7 + ((r >> 20) % 3) * 2;
            else grau_mel += (int)((r >> 18) % 5) - 2;
            if(grau_mel < 5) grau_mel = 5;
            if(grau_mel > 14) grau_mel = 14;
            float dur = (sorte > 80 ? 2 : 1) * batida * 0.5f;
            nota(b, n, t0 + s * batida * 0.5f, dur, freq_midi(nota_escala(e, grau_mel)), 0.16f, e->timbre_melodia, 3.5f);
        }
        if(e->bateria)
            for(int bt = 0; bt < 4; bt++){
                if(bt % 2 == 0) bumbo(b, n, t0 + bt * batida, 0.5f);
                else caixa(b, n, t0 + bt * batida, 0.35f);
                chimbal(b, n, t0 + bt * batida, 0.04f, 0.18f, 80);
                chimbal(b, n, t0 + (bt + 0.5f) * batida, 0.04f, 0.12f, 80);
            }
    }
    Sound s = para_som(b, n, 0.9f);
    MemFree(b);
    return s;
}

/* ------------------------------------------------------------------ */
/* Musica de batalha: rapida, em la menor, com guitarra distorcida,     */
/* baixo pulsando, melodia heroica e bateria completa. Duas partes:     */
/* A (Am F C G) e B mais intensa (Dm Em F E), 16 compassos no total.    */
/* ------------------------------------------------------------------ */

static Sound gerar_musica_batalha(void){
    const float bpm = 150, batida = 60.0f / bpm, colcheia = batida / 2;
    const int compassos = 16;
    int n = (int)(compassos * 4 * batida * TAXA) + TAXA / 4;
    float *b = (float *)MemAlloc(n * sizeof(float));
    /* acordes: nota MIDI da raiz e se e maior (terca maior) */
    static const int raiz[16] = {45, 41, 48, 43, 45, 41, 48, 43, 50, 52, 53, 52, 50, 52, 53, 52};
    static const int maior[16] = {0, 1, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1};
    /* melodia (graus em semitons a partir da raiz) por compasso: 8 colcheias, -1 = pausa, 99 = segura */
    static const int frase_a[4][8] = {
        {12, 99, 15, 17, 19, 99, 17, 15},
        {12, 99, 99, 16, 19, 99, 24, 99},
        {12, 14, 16, 99, 19, 99, 16, 14},
        {14, 99, 11, 99,  7, 99, -1, 7},
    };
    static const int frase_b[4][8] = {
        {15, 17, 19, 99, 22, 99, 19, 17},
        {15, 99, 19, 99, 22, 24, 22, 19},
        {16, 19, 24, 99, 19, 99, 16, 99},
        {16, 99, 20, 99, 23, 99, 28, 99},
    };
    for(int c = 0; c < compassos; c++){
        float t0 = c * 4 * batida;
        int r0 = raiz[c], terca = maior[c] ? 4 : 3;
        bool parte_b = c >= 8;
        /* colchao de cordas (serra suave, longo) */
        for(int k = 0; k < 3; k++){
            int iv = k == 0 ? 0 : k == 1 ? terca : 7;
            nota(b, n, t0, 4 * batida, freq_midi(r0 + 12 + iv), parte_b ? 0.07f : 0.05f, 4, 0.3f);
        }
        /* baixo em colcheias (raiz, oitava no contratempo do 4) */
        for(int s = 0; s < 8; s++){
            int m = r0 - 12 + (s == 7 ? 12 : 0);
            nota(b, n, t0 + s * colcheia, colcheia * 0.85f, freq_midi(m), 0.26f, 4, 6);
        }
        /* guitarra: acordes de potencia (raiz + quinta + oitava) no tempo 1, no "e" do 2 e no 4 */
        float golpes[3] = {0, 1.5f, 3};
        for(int g = 0; g < 3; g++){
            float tg = t0 + golpes[g] * batida;
            float dur = g == 0 ? batida * 1.4f : batida * 0.9f;
            nota(b, n, tg, dur, freq_midi(r0), 0.16f, 5, 2.5f);
            nota(b, n, tg, dur, freq_midi(r0 + 7), 0.13f, 5, 2.5f);
            nota(b, n, tg, dur, freq_midi(r0 + 12), 0.1f, 5, 2.5f);
        }
        /* melodia heroica */
        const int *fr = parte_b ? frase_b[c % 4] : frase_a[c % 4];
        for(int s = 0; s < 8; s++){
            if(fr[s] < 0 || fr[s] == 99) continue;
            int dur = 1;
            while(s + dur < 8 && fr[s + dur] == 99) dur++;
            float vol = parte_b ? 0.2f : 0.17f;
            nota(b, n, t0 + s * colcheia, dur * colcheia * 0.95f, freq_midi(r0 + 12 + fr[s]), vol, 1, 1.8f);
            nota(b, n, t0 + s * colcheia, dur * colcheia * 0.95f, freq_midi(r0 + 24 + fr[s]) * 1.003f, vol * 0.35f, 1, 1.8f);   /* dobra uma oitava acima */
        }
        /* bateria: bumbo em todo tempo (+ antecipacao), caixa no 2 e 4, chimbal em semicolcheias */
        for(int bt = 0; bt < 4; bt++){
            bumbo(b, n, t0 + bt * batida, 0.55f);
            if(bt % 2 == 1) caixa(b, n, t0 + bt * batida, 0.5f);
            for(int s = 0; s < 4; s++) chimbal(b, n, t0 + (bt + s * 0.25f) * batida, 0.03f, s % 2 ? 0.1f : 0.16f, 90);
        }
        bumbo(b, n, t0 + 3.5f * batida, 0.4f);
        if(c % 8 == 0) chimbal(b, n, t0, 1.2f, 0.35f, 3);   /* prato no comeco de cada parte */
        if(c % 4 == 3){   /* virada da caixa no fim de cada frase */
            for(int s = 0; s < 4; s++) caixa(b, n, t0 + (3 + s * 0.25f) * batida, 0.25f + s * 0.06f);
        }
    }
    Sound s = para_som(b, n, 0.9f);
    MemFree(b);
    return s;
}

/* ------------------------------------------------------------------ */
/* Controle                                                            */
/* ------------------------------------------------------------------ */

void som_iniciar(void){
    InitAudioDevice();
    if(!IsAudioDeviceReady()) return;   /* sem placa de som: o jogo segue mudo */
    for(int i = 0; i < SOM_TOTAL; i++) efeitos[i] = gerar_efeito((Som)i);
    for(int i = 0; i < ARMA_TOTAL; i++) armas[i] = gerar_arma((TipoArma)i);
    for(int i = 0; i < ELEMENTOS; i++){ lancar[i] = gerar_lancar(i); acertar[i] = gerar_acertar(i); }
    for(int i = 0; i < MUS_TOTAL; i++) musicas[i] = i == MUS_BATALHA ? gerar_musica_batalha() : gerar_musica((Musica)i);
    pronto = true;
}

void som_finalizar(void){
    if(!pronto) return;
    for(int i = 0; i < SOM_TOTAL; i++) UnloadSound(efeitos[i]);
    for(int i = 0; i < ARMA_TOTAL; i++) UnloadSound(armas[i]);
    for(int i = 0; i < ELEMENTOS; i++){ UnloadSound(lancar[i]); UnloadSound(acertar[i]); }
    for(int i = 0; i < MUS_TOTAL; i++) UnloadSound(musicas[i]);
    CloseAudioDevice();
    pronto = false;
}

static void tocar(Sound s){
    if(!pronto || vol_efeitos <= 0) return;
    SetSoundVolume(s, vol_efeitos);
    PlaySound(s);
}

void som_tocar(Som s){ if(s >= 0 && s < SOM_TOTAL) tocar(efeitos[s]); }
void som_arma(TipoArma a){ if(a >= 0 && a < ARMA_TOTAL) tocar(armas[a]); }
void som_lancar(int e){ if(e >= 0 && e < ELEMENTOS) tocar(lancar[e]); }
void som_acertar(int e){ if(e >= 0 && e < ELEMENTOS) tocar(acertar[e]); }

void som_musica(Musica m){
    if(!pronto || m == atual) return;
    if(anterior != MUS_NENHUMA) StopSound(musicas[anterior]);
    anterior = atual;
    fade_anterior = 1;
    atual = m;
    fade_atual = 0;
    if(atual != MUS_NENHUMA){
        SetSoundVolume(musicas[atual], 0);
        PlaySound(musicas[atual]);
    }
}

void som_atualizar(float dt){
    if(!pronto) return;
    if(atual != MUS_NENHUMA){
        fade_atual = fminf(1, fade_atual + dt);
        if(!IsSoundPlaying(musicas[atual])) PlaySound(musicas[atual]);   /* laco */
        SetSoundVolume(musicas[atual], vol_musica * fade_atual);
    }
    if(anterior != MUS_NENHUMA){
        fade_anterior -= dt;
        if(fade_anterior <= 0){ StopSound(musicas[anterior]); anterior = MUS_NENHUMA; }
        else SetSoundVolume(musicas[anterior], vol_musica * fade_anterior);
    }
}

void som_volumes(int musica, int efeitos_vol){
    vol_musica = musica / 100.0f;
    vol_efeitos = efeitos_vol / 100.0f;
}
