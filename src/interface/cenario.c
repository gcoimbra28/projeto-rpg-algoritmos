/* Cenario 3D: texturas procedurais, luz, nevoa, agua e lava. Ver cenario.h.
 *
 * As texturas sao criadas aqui mesmo, pixel a pixel, com ruido (nao ha
 * imagens no projeto). Os shaders (GLSL) ficam em strings e funcionam no PC
 * (GLSL 330) e no navegador (WebGL / GLSL 100). */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "raylib.h"
#include "rlgl.h"
#include "cenario.h"

/* ------------------------------------------------------------------ */
/* Ruido no processador (para gerar as texturas)                       */
/* ------------------------------------------------------------------ */

static float hash2(int x, int y, int s){
    unsigned int n = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u + (unsigned int)s * 2246822519u;
    n = (n ^ (n >> 13)) * 1274126177u;
    n ^= n >> 16;
    return (n & 0xFFFFFF) / 16777215.0f;
}

static int modp(int a, int p){ int r = a % p; return r < 0 ? r + p : r; }

/* ruido de valor que se repete a cada 'per' unidades (textura sem emenda) */
static float vruido(float x, float y, int per, int s){
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = hash2(modp(xi, per), modp(yi, per), s), b = hash2(modp(xi + 1, per), modp(yi, per), s);
    float c = hash2(modp(xi, per), modp(yi + 1, per), s), d = hash2(modp(xi + 1, per), modp(yi + 1, per), s);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}

static float fbm(float x, float y, int per, int s, int oitavas){
    float v = 0, amp = 0.5f, tot = 0;
    for(int o = 0; o < oitavas; o++){
        v += vruido(x, y, per, s + o * 31) * amp;
        tot += amp;
        x *= 2; y *= 2; per *= 2; amp *= 0.5f;
    }
    return v / tot;
}

/* Voronoi periodico: distancia ao ponto mais perto (f1), ao segundo (f2) e id da celula */
static void voronoi(float x, float y, int celulas, int s, float *f1, float *f2, int *id){
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float m1 = 9, m2 = 9; int mid = 0;
    for(int dy = -1; dy <= 1; dy++)
        for(int dx = -1; dx <= 1; dx++){
            int cx = xi + dx, cy = yi + dy;
            int wx = modp(cx, celulas), wy = modp(cy, celulas);
            float px = cx + 0.15f + 0.7f * hash2(wx, wy, s), py = cy + 0.15f + 0.7f * hash2(wx, wy, s + 7);
            float d = sqrtf((px - x) * (px - x) + (py - y) * (py - y));
            if(d < m1){ m2 = m1; m1 = d; mid = wy * celulas + wx; }
            else if(d < m2) m2 = d;
        }
    *f1 = m1; *f2 = m2; *id = mid;
}

static unsigned char cl(float v){ return (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }
static Color mult(Color c, float f){ return (Color){cl(c.r * f), cl(c.g * f), cl(c.b * f), 255}; }
static Color mistura(Color a, Color b, float t){
    return (Color){cl(a.r + (b.r - a.r) * t), cl(a.g + (b.g - a.g) * t), cl(a.b + (b.b - a.b) * t), 255};
}

/* ------------------------------------------------------------------ */
/* Texturas                                                            */
/* ------------------------------------------------------------------ */

#define TT 128   /* tamanho das texturas (potencia de 2: mipmaps no WebGL) */

typedef enum {
    TX_GRAMA, TX_LAJES, TX_PISO, TX_BASALTO, TX_TIJOLO, TX_ROCHA,
    TX_MADEIRA, TX_CASCA, TX_FOLHAS, TX_METAL, TX_TERRA, TX_TOTAL
} TipoTextura;

static Color pixel_textura(TipoTextura tipo, Color base, int u, int v, int s){
    float x = (float)u, y = (float)v;
    switch(tipo){
    case TX_GRAMA: {   /* grama pintada a mao: verde quente com manchas amareladas e de terra */
        float n = fbm(x / 40, y / 40, 3, s, 4);
        float folha = fbm(x / 2.5f, y / 5, 51, s + 5, 2);
        float mancha = fbm(x / 28, y / 28, 4, s + 9, 3);
        Color c = mistura(mult(base, 0.85f + 0.3f * n), (Color){150, 170, 70, 255}, mancha > 0.58f ? (mancha - 0.58f) * 2.2f : 0);
        if(folha > 0.64f) c = mult(c, 1.12f + (folha - 0.64f));
        else if(folha < 0.34f) c = mult(c, 0.86f);
        float terra = fbm(x / 22, y / 22, 5, s + 17, 3);
        if(terra > 0.7f) c = mistura(c, (Color){168, 140, 90, 255}, (terra - 0.7f) * 3);
        if(hash2(u, v, s + 3) > 0.997f) c = (Color){250, 236, 150, 255};   /* florzinhas */
        return c;
    }
    case TX_LAJES: case TX_BASALTO: {
        float f1, f2; int id;
        voronoi(x / 32, y / 32, 4, s, &f1, &f2, &id);
        float borda = f2 - f1;
        float tom = 0.80f + 0.32f * hash2(id, 3, s);
        float grao = fbm(x / 6, y / 6, 22, s + 2, 3);
        Color c = mult(base, tom * (0.82f + 0.32f * grao));
        if(borda < 0.06f) c = mult(base, 0.30f + borda * 4);                 /* rejunte */
        else if(borda < 0.13f) c = mult(c, 0.80f + (borda - 0.06f) * 2.8f);  /* quina gasta */
        if(tipo == TX_BASALTO && borda < 0.05f) c = mistura(c, (Color){255, 110, 30, 255}, (0.05f - borda) * 14);
        float risco = fbm(x / 10, y / 10, 13, s + 11, 2);
        if(fabsf(risco - 0.5f) < 0.012f) c = mult(c, 0.6f);                   /* rachaduras */
        return c;
    }
    case TX_PISO: {   /* ladrilhos quadrados de cripta */
        int lado = 32, gx = u / lado, gy = v / lado, lx = u % lado, ly = v % lado;
        float tom = 0.82f + 0.3f * hash2(gx, gy, s);
        float grao = fbm(x / 5, y / 5, 26, s + 4, 3);
        Color c = mult(base, tom * (0.8f + 0.35f * grao));
        int borda = lx < ly ? lx : ly;
        int borda2 = (lado - 1 - lx) < (lado - 1 - ly) ? lado - 1 - lx : lado - 1 - ly;
        if(borda < 2 || borda2 < 1) c = mult(base, 0.32f);
        else if(borda < 4) c = mult(c, 1.12f);
        else if(borda2 < 3) c = mult(c, 0.82f);
        float risco = fbm(x / 12, y / 12, 11, s + 8, 2);
        if(fabsf(risco - 0.5f) < 0.01f) c = mult(c, 0.55f);
        float musgo = fbm(x / 14, y / 14, 9, s + 13, 3);
        if(musgo > 0.66f) c = mistura(c, (Color){70, 96, 70, 255}, (musgo - 0.66f) * 2);
        return c;
    }
    case TX_TIJOLO: {
        int alt = 16, larg = 32;
        int fila = v / alt;
        int desl = (fila % 2) * larg / 2;
        int col = (u + desl) / larg;
        int lx = (u + desl) % larg, ly = v % alt;
        float tom = 0.78f + 0.34f * hash2(col % 4, fila, s);
        float grao = fbm(x / 4, y / 4, 32, s + 6, 3);
        Color c = mult(base, tom * (0.78f + 0.4f * grao));
        if(ly < 2 || lx < 2) c = mult(base, 0.35f);
        else if(ly < 4) c = mult(c, 1.1f);
        else if(ly > alt - 3) c = mult(c, 0.8f);
        if(hash2(u / 3, v / 3, s + 2) > 0.985f) c = mult(c, 0.6f);          /* lascas */
        return c;
    }
    case TX_ROCHA: {
        float n = fbm(x / 24, y / 24, 5, s, 5);
        float crista = 1 - fabsf(fbm(x / 16, y / 16, 8, s + 3, 3) * 2 - 1);  /* ridged */
        Color c = mult(base, 0.62f + 0.62f * n);
        if(crista > 0.93f) c = mult(c, 0.55f);
        if(hash2(u, v, s + 1) > 0.992f) c = mult(c, 1.35f);                  /* brilho mineral */
        return c;
    }
    case TX_MADEIRA: {
        int tabua = u / 32;
        float veio = sinf((y / 6.0f) + fbm(x / 8, y / 40, 16, s + tabua, 3) * 9) * 0.5f + 0.5f;
        Color c = mult(base, 0.75f + 0.3f * veio + 0.12f * hash2(tabua, 1, s));
        if(u % 32 < 2) c = mult(base, 0.35f);
        if(hash2(tabua, v / 40, s + 4) > 0.8f && (v % 40) < 3) c = mult(c, 0.7f);
        float no = hypotf((float)(u % 32) - 16, (float)(v % 64) - 30);
        if(hash2(tabua, 9, s) > 0.6f && no < 4) c = mult(c, 0.55f + no * 0.08f);  /* nos da madeira */
        return c;
    }
    case TX_CASCA: {
        float n = fbm(x / 6, y / 40, 21, s, 4);
        float sulco = fbm(x / 3, y / 30, 43, s + 2, 2);
        Color c = mult(base, 0.62f + 0.6f * n);
        if(sulco < 0.35f) c = mult(c, 0.6f);
        return c;
    }
    case TX_FOLHAS: {
        float n = fbm(x / 10, y / 10, 13, s, 4);
        float f1, f2; int id;
        voronoi(x / 8, y / 8, 16, s + 5, &f1, &f2, &id);
        Color c = mult(base, 0.62f + 0.55f * n + 0.18f * hash2(id, 1, s));
        if(f2 - f1 < 0.08f) c = mult(c, 0.7f);
        if(f1 < 0.18f) c = mult(c, 1.18f);
        return c;
    }
    case TX_METAL: {
        float riscos = fbm(x / 64, y / 2, 2, s, 3);
        Color c = mult(base, 0.8f + 0.35f * riscos);
        int rx = u % 32, ry = v % 32;
        float r = hypotf((float)rx - 16, (float)ry - 16);
        if(r < 4) c = mult(base, 1.25f - r * 0.12f);                         /* rebite */
        return c;
    }
    default: {   /* terra */
        float n = fbm(x / 16, y / 16, 8, s, 5);
        Color c = mult(base, 0.65f + 0.6f * n);
        if(hash2(u, v, s) > 0.985f) c = mult(c, 0.6f);
        return c;
    }
    }
}

static Texture2D gerar_textura(TipoTextura tipo, Color base, int s){
    Color *px = (Color *)MemAlloc(TT * TT * sizeof(Color));
    for(int v = 0; v < TT; v++)
        for(int u = 0; u < TT; u++)
            px[v * TT + u] = pixel_textura(tipo, base, u, v, s);
    Image im = {px, TT, TT, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}

/* ------------------------------------------------------------------ */
/* Shaders                                                             */
/* ------------------------------------------------------------------ */

#ifdef PLATFORM_WEB
#define CAB_VS "#version 100\n#define ATR attribute\n#define VAR varying\n"
#define CAB_FS "#version 100\nprecision highp float;\n#define SAIDA gl_FragColor\n"
#else
#define CAB_VS "#version 330\n#define ATR in\n#define VAR out\n"
#define CAB_FS "#version 330\n#define varying in\n#define texture2D texture\nout vec4 finalColor;\n#define SAIDA finalColor\n"
#endif

static const char *VS_MUNDO = CAB_VS
"ATR vec3 vertexPosition;\n"
"ATR vec2 vertexTexCoord;\n"
"ATR vec3 vertexNormal;\n"
"ATR vec4 vertexColor;\n"
"uniform mat4 mvp;\n"
"uniform mat4 matModel;\n"
"VAR vec3 fragPos;\n"
"VAR vec3 fragNormal;\n"
"VAR vec2 fragTexCoord;\n"
"VAR vec4 fragColor;\n"
"void main(){\n"
"    fragPos = (matModel * vec4(vertexPosition, 1.0)).xyz;\n"
"    fragNormal = normalize((matModel * vec4(vertexNormal, 0.0)).xyz);\n"
"    fragTexCoord = vertexTexCoord;\n"
"    fragColor = vertexColor;\n"
"    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
"}\n";

/* luz comum: ceu/chao (hemisferica, como no Eruption), sol, tocha e nevoa */
#define LUZ_COMUM \
"uniform vec3 camPos;\n" \
"uniform vec3 solDir;\n" \
"uniform vec3 solCor;\n" \
"uniform vec3 ceuCor;\n" \
"uniform vec3 chaoCor;\n" \
"uniform vec3 nevoaCor;\n" \
"uniform float nevoaDens;\n" \
"uniform vec3 tochaPos;\n" \
"uniform vec3 tochaCor;\n" \
"uniform float tochaRaio;\n" \
"vec3 iluminar(vec3 alb, vec3 N, vec3 P){\n" \
"    vec3 amb = mix(chaoCor, ceuCor, 0.5 + 0.5 * N.y);\n" \
"    float dif = max(dot(N, solDir), 0.0);\n" \
"    vec3 L = tochaPos - P;\n" \
"    float dl = length(L);\n" \
"    float at = clamp(1.0 - dl / tochaRaio, 0.0, 1.0);\n" \
"    at = at * at;\n" \
"    float dt = max(dot(N, L / max(dl, 0.001)), 0.0) * at;\n" \
"    return alb * (amb + solCor * dif + tochaCor * dt);\n" \
"}\n" \
"vec3 nevoa(vec3 cor, vec3 P){\n" \
"    float d = length(P - camPos) * nevoaDens;\n" \
"    return mix(cor, nevoaCor, clamp(1.0 - exp(-d * d), 0.0, 1.0));\n" \
"}\n"

static const char *FS_MUNDO = CAB_FS
"varying vec3 fragPos;\n"
"varying vec3 fragNormal;\n"
"varying vec2 fragTexCoord;\n"
"varying vec4 fragColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"uniform float escalaUV;\n"
LUZ_COMUM
"void main(){\n"
"    vec3 N = normalize(fragNormal);\n"
     /* projecao triplanar: a textura segue o mundo e nao tem emenda entre blocos */
"    vec3 w = abs(N); w = w * w; w = w * w; w /= (w.x + w.y + w.z);\n"
"    vec3 p = fragPos * escalaUV;\n"
"    vec4 t = texture2D(texture0, p.zy) * w.x + texture2D(texture0, p.xz) * w.y + texture2D(texture0, p.xy) * w.z;\n"
"    vec3 alb = t.rgb * colDiffuse.rgb * fragColor.rgb;\n"
"    float v = fract(sin(dot(floor(fragPos.xz * 0.5), vec2(12.9898, 78.233))) * 43758.5453);\n"
"    alb *= 0.94 + 0.12 * v;\n"
"    SAIDA = vec4(nevoa(iluminar(alb, N, fragPos), fragPos), colDiffuse.a);\n"
"}\n";

/* Agua e lava. Simplex 2D: Stefan Gustavson / Ian McEwan (dominio publico).
 * FBM e celulas da crosta de lava: adaptados de shaders/water/liquid.frag do
 * Eruption Engine (Apache-2.0). */
static const char *FS_AGUA = CAB_FS
"varying vec3 fragPos;\n"
"varying vec3 fragNormal;\n"
"varying vec2 fragTexCoord;\n"
"varying vec4 fragColor;\n"
"uniform float tempo;\n"
"uniform float lava;\n"
"uniform vec3 corFunda;\n"
"uniform vec3 corRasa;\n"
LUZ_COMUM
"vec3 mod289(vec3 x){ return x - floor(x * (1.0 / 289.0)) * 289.0; }\n"
"vec2 mod289(vec2 x){ return x - floor(x * (1.0 / 289.0)) * 289.0; }\n"
"vec3 permute(vec3 x){ return mod289(((x * 34.0) + 1.0) * x); }\n"
"float snoise(vec2 v){\n"
"    const vec4 C = vec4(0.211324865405187, 0.366025403784439, -0.577350269189626, 0.024390243902439);\n"
"    vec2 i = floor(v + dot(v, C.yy));\n"
"    vec2 x0 = v - i + dot(i, C.xx);\n"
"    vec2 i1 = (x0.x > x0.y) ? vec2(1.0, 0.0) : vec2(0.0, 1.0);\n"
"    vec4 x12 = x0.xyxy + C.xxzz;\n"
"    x12.xy -= i1;\n"
"    i = mod289(i);\n"
"    vec3 p = permute(permute(i.y + vec3(0.0, i1.y, 1.0)) + i.x + vec3(0.0, i1.x, 1.0));\n"
"    vec3 m = max(0.5 - vec3(dot(x0, x0), dot(x12.xy, x12.xy), dot(x12.zw, x12.zw)), 0.0);\n"
"    m = m * m; m = m * m;\n"
"    vec3 x = 2.0 * fract(p * C.www) - 1.0;\n"
"    vec3 h = abs(x) - 0.5;\n"
"    vec3 ox = floor(x + 0.5);\n"
"    vec3 a0 = x - ox;\n"
"    m *= 1.79284291400159 - 0.85373472095314 * (a0 * a0 + h * h);\n"
"    vec3 g;\n"
"    g.x = a0.x * x0.x + h.x * x0.y;\n"
"    g.yz = a0.yz * x12.xz + h.yz * x12.yw;\n"
"    return 130.0 * dot(m, g);\n"
"}\n"
"float ondas(vec2 p, float t){\n"
"    float v = 0.0, a = 0.5;\n"
"    mat2 rot = mat2(cos(0.5), sin(0.5), -sin(0.5), cos(0.5));\n"
"    for(int i = 0; i < 3; i++){\n"
"        v += a * snoise(p + t * vec2(0.35, 0.22) * (1.0 + float(i)));\n"
"        p = rot * p * 2.0 + vec2(100.0);\n"
"        a *= 0.5;\n"
"    }\n"
"    return v;\n"
"}\n"
"vec2 hash22(vec2 p){\n"
"    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));\n"
"    p3 += dot(p3, p3.yzx + 33.33);\n"
"    return fract((p3.xx + p3.yz) * p3.zy);\n"
"}\n"
"vec2 celulas(vec2 p){\n"
"    vec2 ip = floor(p), fp = fract(p);\n"
"    float f1 = 8.0, f2 = 8.0;\n"
"    for(int y = -1; y <= 1; y++)\n"
"        for(int x = -1; x <= 1; x++){\n"
"            vec2 g = vec2(float(x), float(y));\n"
"            vec2 r = g + 0.12 + 0.76 * hash22(ip + g) - fp;\n"
"            float d = dot(r, r);\n"
"            if(d < f1){ f2 = f1; f1 = d; } else if(d < f2){ f2 = d; }\n"
"        }\n"
"    return sqrt(vec2(f1, f2));\n"
"}\n"
"void main(){\n"
"    vec2 q = fragPos.xz * 0.55;\n"
"    vec3 V = normalize(camPos - fragPos);\n"
"    vec3 cor;\n"
"    if(lava > 0.5){\n"
"        vec2 fluxo = vec2(tempo * 0.05, tempo * 0.03) + vec2(ondas(q * 0.4, tempo * 0.3)) * 0.35;\n"
"        vec2 c = celulas(q * 1.3 + fluxo);\n"
"        float racha = smoothstep(0.02, 0.16, c.y - c.x);\n"
"        float pulso = 0.85 + 0.15 * sin(tempo * 2.0 + q.x * 1.7);\n"
"        vec3 brasa = mix(vec3(1.0, 0.85, 0.35), vec3(1.0, 0.38, 0.06), smoothstep(0.0, 0.08, c.y - c.x)) * 1.6 * pulso;\n"
"        vec3 crosta = mix(vec3(0.16, 0.06, 0.04), vec3(0.32, 0.12, 0.06), c.x);\n"
"        cor = mix(brasa, crosta, racha);\n"
"    } else {\n"
"        float e = 0.08;\n"
"        float h = ondas(q, tempo);\n"
"        float hx = ondas(q + vec2(e, 0.0), tempo);\n"
"        float hz = ondas(q + vec2(0.0, e), tempo);\n"
"        vec3 N = normalize(vec3(-(hx - h) / e * 0.22, 1.0, -(hz - h) / e * 0.22));\n"
"        float fres = pow(1.0 - max(dot(N, V), 0.0), 3.0);\n"
"        vec3 base = mix(corFunda, corRasa, 0.45 + 0.4 * h);\n"
"        vec3 reflexo = mix(ceuCor * 1.6 + vec3(0.12), vec3(0.85, 0.92, 1.0), 0.25);\n"
"        cor = mix(base, reflexo, clamp(0.12 + 0.75 * fres, 0.0, 1.0));\n"
"        vec3 R = reflect(-solDir, N);\n"
"        cor += solCor * pow(max(dot(R, V), 0.0), 90.0) * 1.6;\n"
"        vec3 Lt = normalize(tochaPos - fragPos);\n"
"        float at = clamp(1.0 - length(tochaPos - fragPos) / tochaRaio, 0.0, 1.0);\n"
"        cor += tochaCor * pow(max(dot(reflect(-Lt, N), V), 0.0), 60.0) * at * 1.4;\n"
"        cor += vec3(0.55) * smoothstep(0.72, 0.9, snoise(q * 5.0 + tempo * 0.8)) * 0.25;\n"
"        cor = iluminar(vec3(1.0), vec3(0.0, 1.0, 0.0), fragPos) * 0.35 * base + cor * 0.85;\n"
"    }\n"
"    SAIDA = vec4(nevoa(cor, fragPos), 1.0);\n"
"}\n";

/* ------------------------------------------------------------------ */
/* Estado                                                              */
/* ------------------------------------------------------------------ */

static bool pronto;
static Shader sh_mundo, sh_agua;
static Model m_cubo, m_esfera, m_cilindro, m_plano, m_cone;
static Texture2D tx_chao[4], tx_parede[4], tx_madeira, tx_casca, tx_folhas, tx_metal, tx_ouro, tx_rocha[4], tx_fundo[4];
static int u_escala, u_tempo, u_lava, u_funda, u_rasa;
static int fase_atual;

/* posicoes das uniformes de luz nos dois shaders */
typedef struct { int cam, sol_dir, sol_cor, ceu, chao, nev_cor, nev_dens, tocha_pos, tocha_cor, tocha_raio; } LocLuz;
static LocLuz luz_mundo, luz_agua;

static LocLuz pegar_locs(Shader s){
    LocLuz l = {
        GetShaderLocation(s, "camPos"), GetShaderLocation(s, "solDir"), GetShaderLocation(s, "solCor"),
        GetShaderLocation(s, "ceuCor"), GetShaderLocation(s, "chaoCor"), GetShaderLocation(s, "nevoaCor"),
        GetShaderLocation(s, "nevoaDens"), GetShaderLocation(s, "tochaPos"), GetShaderLocation(s, "tochaCor"),
        GetShaderLocation(s, "tochaRaio")
    };
    return l;
}

/* luz de cada fase: floresta de dia, caverna, cripta e covil de lava */
typedef struct { Vector3 sol_dir, sol_cor, ceu, chao, nevoa; float dens; Vector3 tocha; float raio; } LuzFase;
static const LuzFase luzes[4] = {
    {{-0.45f, 0.80f, 0.40f}, {0.70f, 0.64f, 0.50f}, {0.46f, 0.50f, 0.54f}, {0.30f, 0.27f, 0.18f}, {0.47f, 0.67f, 0.78f}, 0.010f, {0.20f, 0.16f, 0.10f}, 10},
    {{-0.30f, 0.85f, 0.45f}, {0.30f, 0.30f, 0.36f}, {0.22f, 0.22f, 0.28f}, {0.12f, 0.10f, 0.09f}, {0.09f, 0.08f, 0.11f}, 0.028f, {1.35f, 0.92f, 0.55f}, 15},
    {{-0.30f, 0.85f, 0.45f}, {0.26f, 0.24f, 0.36f}, {0.20f, 0.19f, 0.30f}, {0.10f, 0.09f, 0.12f}, {0.06f, 0.05f, 0.10f}, 0.030f, {0.80f, 0.90f, 1.25f}, 14},
    {{-0.40f, 0.80f, 0.40f}, {0.62f, 0.34f, 0.20f}, {0.30f, 0.16f, 0.12f}, {0.30f, 0.12f, 0.05f}, {0.16f, 0.05f, 0.04f}, 0.024f, {1.40f, 0.70f, 0.35f}, 16},
};

bool cenario_pronto(void){ return pronto; }

static Model modelo(Mesh m, Shader s){
    Model md = LoadModelFromMesh(m);
    md.materials[0].shader = s;
    return md;
}

void cenario_iniciar(void){
    sh_mundo = LoadShaderFromMemory(VS_MUNDO, FS_MUNDO);
    sh_agua = LoadShaderFromMemory(VS_MUNDO, FS_AGUA);
    if(!IsShaderValid(sh_mundo) || !IsShaderValid(sh_agua)) return;   /* sem shaders: volta ao desenho simples */
    u_escala = GetShaderLocation(sh_mundo, "escalaUV");
    u_tempo = GetShaderLocation(sh_agua, "tempo");
    u_lava = GetShaderLocation(sh_agua, "lava");
    u_funda = GetShaderLocation(sh_agua, "corFunda");
    u_rasa = GetShaderLocation(sh_agua, "corRasa");
    luz_mundo = pegar_locs(sh_mundo);
    luz_agua = pegar_locs(sh_agua);

    m_cubo = modelo(GenMeshCube(1, 1, 1), sh_mundo);
    m_esfera = modelo(GenMeshSphere(0.5f, 10, 14), sh_mundo);
    m_cilindro = modelo(GenMeshCylinder(0.5f, 1, 12), sh_mundo);
    m_cone = modelo(GenMeshCone(0.5f, 1, 10), sh_mundo);
    m_plano = modelo(GenMeshPlane(1, 1, 1, 1), sh_agua);

    tx_chao[0] = gerar_textura(TX_GRAMA, (Color){88, 140, 58, 255}, 1);
    tx_chao[1] = gerar_textura(TX_LAJES, (Color){150, 134, 116, 255}, 2);
    tx_chao[2] = gerar_textura(TX_PISO, (Color){120, 122, 140, 255}, 3);
    tx_chao[3] = gerar_textura(TX_BASALTO, (Color){92, 64, 56, 255}, 4);
    tx_parede[0] = gerar_textura(TX_ROCHA, (Color){110, 110, 104, 255}, 5);
    tx_parede[1] = gerar_textura(TX_ROCHA, (Color){118, 104, 96, 255}, 6);
    tx_parede[2] = gerar_textura(TX_TIJOLO, (Color){104, 102, 124, 255}, 7);
    tx_parede[3] = gerar_textura(TX_ROCHA, (Color){84, 52, 46, 255}, 8);
    for(int f = 0; f < 4; f++) tx_rocha[f] = tx_parede[f == 2 ? 1 : f];
    tx_fundo[0] = gerar_textura(TX_TERRA, (Color){60, 82, 46, 255}, 9);
    tx_fundo[1] = gerar_textura(TX_TERRA, (Color){50, 44, 40, 255}, 10);
    tx_fundo[2] = gerar_textura(TX_TERRA, (Color){40, 38, 52, 255}, 11);
    tx_fundo[3] = gerar_textura(TX_TERRA, (Color){50, 26, 22, 255}, 12);
    tx_madeira = gerar_textura(TX_MADEIRA, (Color){150, 96, 52, 255}, 13);
    tx_casca = gerar_textura(TX_CASCA, (Color){102, 70, 44, 255}, 14);
    tx_folhas = gerar_textura(TX_FOLHAS, (Color){62, 128, 58, 255}, 15);
    tx_metal = gerar_textura(TX_METAL, (Color){96, 98, 108, 255}, 16);
    tx_ouro = gerar_textura(TX_METAL, (Color){226, 180, 72, 255}, 17);
    pronto = true;
}

void cenario_finalizar(void){
    if(!pronto) return;
    for(int f = 0; f < 4; f++){ UnloadTexture(tx_chao[f]); UnloadTexture(tx_parede[f]); UnloadTexture(tx_fundo[f]); }
    UnloadTexture(tx_madeira); UnloadTexture(tx_casca); UnloadTexture(tx_folhas);
    UnloadTexture(tx_metal); UnloadTexture(tx_ouro);
    /* os modelos compartilham os shaders: soltar os shaders uma vez so */
    m_cubo.materials[0].shader = m_esfera.materials[0].shader = m_cilindro.materials[0].shader = m_plano.materials[0].shader = (Shader){0};
    m_cone.materials[0].shader = (Shader){0};
    UnloadModel(m_cone);
    UnloadModel(m_cubo); UnloadModel(m_esfera); UnloadModel(m_cilindro); UnloadModel(m_plano);
    UnloadShader(sh_mundo); UnloadShader(sh_agua);
    pronto = false;
}

static void mandar_luz(Shader s, LocLuz l, Camera3D cam, const LuzFase *z, Vector3 tocha){
    Vector3 sd = z->sol_dir;
    float n = sqrtf(sd.x * sd.x + sd.y * sd.y + sd.z * sd.z);
    sd.x /= n; sd.y /= n; sd.z /= n;
    SetShaderValue(s, l.cam, &cam.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.sol_dir, &sd, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.sol_cor, &z->sol_cor, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.ceu, &z->ceu, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.chao, &z->chao, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.nev_cor, &z->nevoa, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.nev_dens, &z->dens, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s, l.tocha_pos, &tocha, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.tocha_cor, &z->tocha, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l.tocha_raio, &z->raio, SHADER_UNIFORM_FLOAT);
}

void cenario_quadro(Camera3D cam, float tempo, int fase, Vector3 tocha){
    if(!pronto) return;
    fase_atual = fase < 0 ? 0 : fase > 3 ? 3 : fase;

    LuzFase z = luzes[fase_atual];
    float trem = 0.9f + 0.07f * sinf(tempo * 11) + 0.04f * sinf(tempo * 23 + 1.3f);   /* chama da tocha tremendo */
    z.tocha.x *= trem; z.tocha.y *= trem; z.tocha.z *= trem;
    mandar_luz(sh_mundo, luz_mundo, cam, &z, tocha);
    mandar_luz(sh_agua, luz_agua, cam, &z, tocha);
    SetShaderValue(sh_agua, u_tempo, &tempo, SHADER_UNIFORM_FLOAT);
}

Color cenario_tom_bonecos(int fase){
    static const Color t[4] = {{255, 255, 255, 255}, {226, 212, 196, 255}, {204, 208, 232, 255}, {246, 206, 186, 255}};
    return t[fase < 0 ? 0 : fase > 3 ? 3 : fase];
}

/* ------------------------------------------------------------------ */
/* Pecas                                                               */
/* ------------------------------------------------------------------ */

static void peca(Model *m, Texture2D tx, float escala_uv, Vector3 pos, Vector3 tam, Vector3 eixo, float angulo, Color tom){
    m->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = tx;
    SetShaderValue(sh_mundo, u_escala, &escala_uv, SHADER_UNIFORM_FLOAT);
    DrawModelEx(*m, pos, eixo, angulo, tam, tom);
}

static const Vector3 Y = {0, 1, 0};
static void brilho(Vector3 p, float r, Color c);

void cenario_chao(Vector3 c, float larg, float prof){
    if(!pronto){ DrawCube((Vector3){c.x, -0.1f, c.z}, larg, 0.2f, prof, (Color){90, 90, 90, 255}); return; }
    peca(&m_cubo, tx_chao[fase_atual], 0.33f, (Vector3){c.x, -0.1f, c.z}, (Vector3){larg, 0.2f, prof}, Y, 0, WHITE);
}

void cenario_fundo(Vector3 c, float larg, float prof){
    if(!pronto){ DrawPlane((Vector3){c.x, -0.6f, c.z}, (Vector2){larg, prof}, (Color){30, 30, 30, 255}); return; }
    peca(&m_cubo, tx_fundo[fase_atual], 0.2f, (Vector3){c.x, -0.7f, c.z}, (Vector3){larg, 0.2f, prof}, Y, 0, (Color){150, 150, 150, 255});
}

void cenario_parede(Vector3 c, float lado, float altura){
    if(!pronto){ DrawCube((Vector3){c.x, altura / 2, c.z}, lado, altura, lado, GRAY); return; }
    peca(&m_cubo, tx_parede[fase_atual], fase_atual == 2 ? 0.5f : 0.3f, (Vector3){c.x, altura / 2, c.z},
         (Vector3){lado, altura, lado}, Y, 0, WHITE);
    /* topo escuro e irregular: de cima a parede nao se confunde com o chao */
    peca(&m_cubo, tx_rocha[fase_atual], 0.45f, (Vector3){c.x, altura + 0.04f, c.z}, (Vector3){lado * 1.01f, 0.1f, lado * 1.01f}, Y, 0,
         (Color){92, 86, 84, 255});
    peca(&m_esfera, tx_rocha[fase_atual], 0.5f, (Vector3){c.x + (hash2((int)c.x, (int)c.z, 3) - 0.5f) * lado * 0.5f, altura + 0.08f, c.z},
         (Vector3){lado * 0.7f, 0.35f, lado * 0.6f}, Y, c.x * 40, (Color){110, 104, 100, 255});
    /* tocha presa na parede (so nas dungeons, em algumas paredes) */
    if(fase_atual > 0 && hash2((int)(c.x * 5), (int)(c.z * 5), 17) > 0.82f){
        Vector3 f = {c.x, altura * 0.62f, c.z + lado * 0.5f + 0.08f};
        DrawCube((Vector3){f.x, f.y - 0.08f, f.z - 0.05f}, 0.12f, 0.3f, 0.06f, (Color){70, 60, 60, 255});   /* suporte */
        DrawCylinderEx((Vector3){f.x, f.y - 0.2f, f.z}, (Vector3){f.x, f.y + 0.05f, f.z + 0.05f}, 0.04f, 0.05f, 6, (Color){110, 72, 40, 255});
        brilho((Vector3){f.x, f.y + 0.14f, f.z + 0.05f}, 0.07f, (Color){255, 190, 80, 255});
        brilho((Vector3){f.x, f.y + 0.2f, f.z + 0.05f}, 0.04f, (Color){255, 245, 200, 255});
    }
    /* blocos soltos no pe da parede deixam a base menos reta */
    float r = hash2((int)(c.x * 3), (int)(c.z * 3), 4);
    if(r > 0.45f)
        peca(&m_esfera, tx_rocha[fase_atual], 0.6f, (Vector3){c.x + (r - 0.7f) * lado, 0.05f, c.z + lado * 0.52f},
             (Vector3){0.7f, 0.45f, 0.5f}, Y, r * 300, (Color){210, 210, 210, 255});
}

void cenario_pedras(Vector3 p, int s){
    if(!pronto){ DrawCube((Vector3){p.x + 0.3f, 0.05f, p.z - 0.2f}, 0.25f, 0.1f, 0.25f, GRAY); return; }
    int n = 2 + (int)(hash2(s, 1, 3) * 2);
    for(int i = 0; i < n; i++){
        float a = hash2(s, i, 5) * 6.28f, d = 0.15f + 0.45f * hash2(s, i, 6);
        float t = 0.22f + 0.35f * hash2(s, i, 7);
        Vector3 q = {p.x + cosf(a) * d, t * 0.25f, p.z + sinf(a) * d};
        peca(&m_esfera, tx_rocha[fase_atual], 0.9f, q, (Vector3){t * 1.4f, t, t * 1.1f}, Y, a * 57, (Color){235, 235, 235, 255});
    }
    /* tufos de grama na floresta */
    if(fase_atual == 0)
        for(int i = 0; i < 3; i++){
            float a = hash2(s, i, 9) * 6.28f;
            peca(&m_esfera, tx_folhas, 1.2f, (Vector3){p.x + cosf(a) * 0.6f, 0.04f, p.z + sinf(a) * 0.6f},
                 (Vector3){0.35f, 0.22f, 0.35f}, Y, 0, (Color){200, 230, 170, 255});
        }
}

void cenario_arvore(Vector3 p, float t){
    if(!pronto) return;
    float r = hash2((int)(p.x * 7), (int)(p.z * 7), 2);
    float alt = 1.3f + r * 0.5f;
    peca(&m_cilindro, tx_casca, 0.9f, (Vector3){p.x, 0, p.z}, (Vector3){0.42f, alt, 0.42f}, Y, 0, WHITE);
    /* raizes */
    for(int i = 0; i < 3; i++){
        float a = (i * 2.1f + r * 3);
        peca(&m_esfera, tx_casca, 0.9f, (Vector3){p.x + cosf(a) * 0.22f, 0.03f, p.z + sinf(a) * 0.22f},
             (Vector3){0.32f, 0.18f, 0.32f}, Y, 0, WHITE);
    }
    /* copa em varios tufos, cada um com um tom de verde */
    float bal = sinf(t * 1.3f + p.x * 0.7f + p.z) * 0.06f;
    float cx[5] = {0, -0.45f, 0.42f, 0.05f, -0.1f}, cy[5] = {0.4f, 0.1f, 0.15f, 0.85f, 0.2f}, cz[5] = {0, 0.2f, -0.15f, 0.05f, -0.42f};
    float ct[5] = {1.6f, 1.1f, 1.15f, 1.05f, 1.0f};
    for(int i = 0; i < 5; i++){
        float k = 0.85f + 0.3f * hash2((int)(p.x * 5) + i, (int)(p.z * 5), 8);
        Color tom = {(unsigned char)(200 * k), (unsigned char)(235 * k > 255 ? 255 : 235 * k), (unsigned char)(190 * k), 255};
        peca(&m_esfera, tx_folhas, 0.8f,
             (Vector3){p.x + cx[i] + bal * (1 + cy[i]), alt + 0.3f + cy[i], p.z + cz[i]},
             (Vector3){ct[i] * (1 + r * 0.2f), ct[i] * 0.88f, ct[i] * (1 + r * 0.2f)}, Y, r * 90, tom);
    }
}

void cenario_agua(Vector3 c, float larg, float prof, bool lava){
    if(!pronto){ DrawCube((Vector3){c.x, -0.3f, c.z}, larg, 0.1f, prof, lava ? ORANGE : BLUE); return; }
    float l = lava ? 1.0f : 0.0f;
    Vector3 funda = {0.04f, 0.16f, 0.26f}, rasa = {0.10f, 0.40f, 0.52f};
    if(fase_atual >= 1){ funda = (Vector3){0.02f, 0.06f, 0.12f}; rasa = (Vector3){0.05f, 0.20f, 0.30f}; }
    SetShaderValue(sh_agua, u_lava, &l, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh_agua, u_funda, &funda, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_agua, u_rasa, &rasa, SHADER_UNIFORM_VEC3);
    DrawModelEx(m_plano, (Vector3){c.x, -0.14f, c.z}, Y, 0, (Vector3){larg, 1, prof}, WHITE);
    /* margem: fundo escuro embaixo da agua */
    peca(&m_cubo, tx_fundo[fase_atual], 0.3f, (Vector3){c.x, -0.5f, c.z}, (Vector3){larg, 0.2f, prof}, Y, 0, (Color){90, 90, 90, 255});
}

/* Bau de madeira com cintas de ferro, fechadura de ouro e tampa arqueada.
 * Aberto: a tampa gira na dobradica de tras e aparece o fundo com moedas. */
void cenario_bau(Vector3 p, bool aberto, float t){
    if(!pronto){
        DrawCube((Vector3){p.x, 0.35f, p.z}, 1.0f, 0.7f, 0.7f, (Color){140, 85, 40, 255});
        return;
    }
    Color ferro = {150, 150, 160, 255}, ouro = WHITE;
    float L = 1.10f, A = 0.58f, P = 0.74f;   /* largura, altura e profundidade da caixa */
    /* caixa: paredes (sem tampa) para o interior aparecer quando aberto */
    float e = 0.07f;
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x, 0.04f, p.z}, (Vector3){L, 0.08f, P}, Y, 0, WHITE);                   /* fundo */
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x, A / 2, p.z + P / 2 - e / 2}, (Vector3){L, A, e}, Y, 0, WHITE);    /* frente */
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x, A / 2, p.z - P / 2 + e / 2}, (Vector3){L, A, e}, Y, 0, WHITE);    /* tras */
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x - L / 2 + e / 2, A / 2, p.z}, (Vector3){e, A, P}, Y, 0, WHITE);    /* lados */
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x + L / 2 - e / 2, A / 2, p.z}, (Vector3){e, A, P}, Y, 0, WHITE);
    /* interior escuro e algumas moedas (so aparece aberto) */
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){p.x, 0.12f, p.z}, (Vector3){L - 2 * e, 0.02f, P - 2 * e}, Y, 0, (Color){70, 50, 40, 255});
    if(aberto){   /* monte de ouro e brilho saindo do bau */
        peca(&m_esfera, tx_ouro, 2.5f, (Vector3){p.x, 0.16f, p.z}, (Vector3){L - 0.25f, 0.28f, P - 0.25f}, Y, 0, WHITE);
        float b = (sinf(t * 2.5f) + 1) * 0.5f;
        DrawSphere((Vector3){p.x + 0.2f * sinf(t), 0.32f, p.z}, 0.025f + b * 0.02f, (Color){255, 250, 210, 220});
    }
    if(aberto)
        for(int i = 0; i < 6; i++){
            float a = i * 1.7f;
            peca(&m_cilindro, tx_ouro, 2.0f, (Vector3){p.x + cosf(a) * 0.3f, 0.13f + i * 0.012f, p.z + sinf(a) * 0.16f},
                 (Vector3){0.13f, 0.02f, 0.13f}, Y, 0, ouro);
        }
    /* cintas de ferro, base e borda */
    for(int s = -1; s <= 1; s += 2)
        peca(&m_cubo, tx_metal, 1.5f, (Vector3){p.x + s * 0.33f, A / 2, p.z}, (Vector3){0.08f, A + 0.02f, P + 0.03f}, Y, 0, ferro);
    peca(&m_cubo, tx_metal, 1.5f, (Vector3){p.x, 0.03f, p.z}, (Vector3){L + 0.04f, 0.06f, P + 0.04f}, Y, 0, ferro);
    peca(&m_cubo, tx_metal, 1.5f, (Vector3){p.x, A - 0.02f, p.z}, (Vector3){L + 0.03f, 0.05f, P + 0.03f}, Y, 0, ferro);
    /* pes */
    for(int sx = -1; sx <= 1; sx += 2)
        for(int sz = -1; sz <= 1; sz += 2)
            peca(&m_cubo, tx_metal, 1.5f, (Vector3){p.x + sx * (L / 2 - 0.04f), 0.03f, p.z + sz * (P / 2 - 0.04f)},
                 (Vector3){0.12f, 0.08f, 0.12f}, Y, 0, (Color){80, 80, 90, 255});

    /* tampa arqueada: gira em volta da dobradica de tras */
    float ang = aberto ? -112.0f : 0.0f;
    rlPushMatrix();
    rlTranslatef(p.x, A, p.z - P / 2);
    rlRotatef(ang, 1, 0, 0);
    Vector3 Zr = {0, 0, 1};
    peca(&m_cubo, tx_madeira, 1.4f, (Vector3){0, 0.05f, P / 2}, (Vector3){L, 0.10f, P}, Y, 0, WHITE);
    /* arco: cilindro deitado no eixo X, achatado */
    peca(&m_cilindro, tx_madeira, 1.4f, (Vector3){-L / 2, 0.08f, P / 2}, (Vector3){0.36f, L, P * 0.98f}, Zr, -90, WHITE);
    for(int s = -1; s <= 1; s += 2)
        peca(&m_cilindro, tx_metal, 1.5f, (Vector3){s * 0.33f - 0.045f, 0.08f, P / 2}, (Vector3){0.39f, 0.09f, P + 0.03f}, Zr, -90, ferro);
    /* fechadura na frente da tampa */
    peca(&m_cubo, tx_ouro, 2.0f, (Vector3){0, -0.02f, P + 0.02f}, (Vector3){0.18f, 0.2f, 0.05f}, Y, 0, ouro);
    rlPopMatrix();
    if(!aberto){   /* brilho da fechadura chamando o jogador */
        float b = (sinf(t * 3) + 1) * 0.5f;
        DrawSphere((Vector3){p.x, A - 0.03f, p.z + P / 2 + 0.06f}, 0.03f + b * 0.02f, (Color){255, 240, 160, (unsigned char)(120 + b * 120)});
    }
}

/* Portao de saida: arco de pedra; fechado tem grades, aberto tem um portal brilhante */
void cenario_portao(Vector3 p, bool aberto, float t){
    if(!pronto) return;
    Texture2D pedra = tx_parede[fase_atual == 0 ? 0 : fase_atual];
    peca(&m_cubo, pedra, 0.6f, (Vector3){p.x - 0.75f, 0.9f, p.z}, (Vector3){0.35f, 1.8f, 0.45f}, Y, 0, WHITE);
    peca(&m_cubo, pedra, 0.6f, (Vector3){p.x + 0.75f, 0.9f, p.z}, (Vector3){0.35f, 1.8f, 0.45f}, Y, 0, WHITE);
    peca(&m_cubo, pedra, 0.6f, (Vector3){p.x, 1.9f, p.z}, (Vector3){1.95f, 0.35f, 0.5f}, Y, 0, WHITE);
    if(aberto){
        float pulso = (sinf(t * 4) + 1) * 0.5f;
        DrawCube((Vector3){p.x, 0.88f, p.z}, 1.15f, 1.7f, 0.05f, (Color){255, 214, 110, (unsigned char)(110 + pulso * 70)});
        DrawCube((Vector3){p.x, 0.88f, p.z}, 0.8f, 1.4f, 0.07f, (Color){255, 245, 200, (unsigned char)(90 + pulso * 60)});
    } else {
        for(int i = -2; i <= 2; i++)
            peca(&m_cilindro, tx_metal, 1.5f, (Vector3){p.x + i * 0.24f, 0, p.z}, (Vector3){0.07f, 1.72f, 0.07f}, Y, 0,
                 (Color){120, 120, 130, 255});
        peca(&m_cubo, tx_metal, 1.5f, (Vector3){p.x, 0.9f, p.z}, (Vector3){1.2f, 0.08f, 0.08f}, Y, 0, (Color){110, 110, 120, 255});
    }
}

/* ------------------------------------------------------------------ */
/* Enfeites de cada fase                                               */
/* ------------------------------------------------------------------ */

/* brilho que nao depende da luz (cogumelo luminoso, chama de vela, brasa) */
static void brilho(Vector3 p, float r, Color c){
    BeginBlendMode(BLEND_ADDITIVE);
    Color h = c; h.a = 55;
    DrawSphereEx(p, r * 1.6f, 8, 8, h);
    EndBlendMode();
    DrawSphereEx(p, r, 8, 8, c);
}

static void arbusto(Vector3 p, float r){
    for(int i = 0; i < 3; i++){
        float a = i * 2.1f + r * 5;
        peca(&m_esfera, tx_folhas, 1.0f, (Vector3){p.x + cosf(a) * 0.25f, 0.28f, p.z + sinf(a) * 0.2f},
             (Vector3){0.75f, 0.6f, 0.7f}, Y, a * 40, (Color){200, 240, 180, 255});
    }
}

static void flores(Vector3 p, float r, float t){
    static const Color cores[4] = {{255, 120, 160, 255}, {255, 230, 90, 255}, {170, 140, 255, 255}, {255, 255, 255, 255}};
    for(int i = 0; i < 5; i++){
        float a = i * 1.3f + r * 7, d = 0.2f + 0.3f * hash2(i, (int)(r * 100), 3);
        float bal = sinf(t * 2 + i) * 0.03f;
        Vector3 q = {p.x + cosf(a) * d, 0, p.z + sinf(a) * d};
        DrawCylinderEx(q, (Vector3){q.x + bal, 0.3f, q.z}, 0.015f, 0.015f, 4, (Color){70, 130, 60, 255});
        DrawSphereEx((Vector3){q.x + bal, 0.32f, q.z}, 0.07f, 6, 6, cores[(i + (int)(r * 10)) % 4]);
        DrawSphereEx((Vector3){q.x + bal, 0.33f, q.z}, 0.03f, 4, 4, (Color){255, 220, 80, 255});
    }
}

static Color mult_cor(Color c, float f){
    float r = c.r * f, g = c.g * f, b = c.b * f;
    return (Color){(unsigned char)(r > 255 ? 255 : r), (unsigned char)(g > 255 ? 255 : g), (unsigned char)(b > 255 ? 255 : b), c.a};
}

/* Cogumelo de verdade: caule grosso e claro que afina em cima, com anel;
 * chapeu em cupula achatada (aneis empilhados, mais claro no topo),
 * aba que passa um pouco do caule, lamelas escuras embaixo e pintas brancas.
 * luz = cogumelo da caverna: o chapeu e as pintas brilham sozinhos. */
static void cogumelinho(Vector3 p, float esc, Color chapeu, bool luz){
    esc *= 1.35f;   /* um pouco maiores para ler bem de longe */
    float R = 0.19f * esc, H = 0.14f * esc, alt = 0.2f * esc;
    Color caule = luz ? (Color){210, 230, 240, 255} : (Color){244, 232, 208, 255};
    /* caule: base mais gorda, afina no topo, com um anel */
    DrawSphereEx((Vector3){p.x, 0.03f * esc, p.z}, 0.075f * esc, 8, 8, mult_cor(caule, 0.85f));
    DrawCylinderEx((Vector3){p.x, 0, p.z}, (Vector3){p.x, alt, p.z}, 0.072f * esc, 0.05f * esc, 10, caule);
    DrawCylinderEx((Vector3){p.x, alt * 0.72f, p.z}, (Vector3){p.x, alt * 0.8f, p.z}, 0.085f * esc, 0.07f * esc, 10, mult_cor(caule, 0.9f));
    Vector3 c = {p.x, p.y + alt, p.z};
    /* lamelas: disco escuro embaixo da aba */
    Color lamela = luz ? mult_cor(chapeu, 0.75f) : (Color){196, 160, 130, 255};
    DrawCylinderEx((Vector3){c.x, c.y - 0.015f * esc, c.z}, (Vector3){c.x, c.y, c.z}, R * 0.96f, R * 0.96f, 16, lamela);
    /* chapeu: cupula feita de aneis, do mais largo (aba) ao topo, clareando para cima */
    const int aneis = 6;
    for(int i = 0; i < aneis; i++){
        float a0 = (float)i / aneis * 1.5708f, a1 = (float)(i + 1) / aneis * 1.5708f;
        float y0 = sinf(a0) * H, y1 = sinf(a1) * H;
        float r0 = cosf(a0) * R, r1 = cosf(a1) * R;
        if(i == 0){ y0 -= 0.02f * esc; r0 *= 1.04f; }   /* aba virada um pouco para baixo */
        float k = 0.72f + 0.45f * ((float)i / aneis);
        DrawCylinderEx((Vector3){c.x, c.y + y0, c.z}, (Vector3){c.x, c.y + y1, c.z}, r0, r1, 18, mult_cor(chapeu, k));
    }
    /* pintas brancas no chapeu */
    Color pinta = luz ? (Color){255, 255, 255, 255} : (Color){255, 250, 238, 255};
    for(int s = 0; s < 5; s++){
        float ang = s * 1.256f + esc * 2, d = s == 0 ? 0 : 0.58f;
        float yy = s == 0 ? H * 1.0f : H * 0.78f;
        DrawSphereEx((Vector3){c.x + cosf(ang) * R * d, c.y + yy, c.z + sinf(ang) * R * d}, (s == 0 ? 0.035f : 0.027f) * esc, 6, 6, pinta);
    }
    if(luz){   /* brilho: luz suave saindo de baixo do chapeu e no chao */
        BeginBlendMode(BLEND_ADDITIVE);
        Color h = chapeu;
        h.a = 18;
        DrawCylinder((Vector3){c.x, 0.012f, c.z}, R * 1.3f, R * 1.3f, 0.005f, 18, h);
        EndBlendMode();
    }
}

/* aglomerado de cristais: prismas de 6 lados com ponta, inclinados para fora,
 * claros na ponta e escuros na base (sem bola de brilho em volta) */
static void cristal(Vector3 p, float r){
    Color base = r > 0.5f ? (Color){120, 80, 220, 255} : (Color){60, 170, 230, 255};
    Color ponta = r > 0.5f ? (Color){220, 190, 255, 255} : (Color){200, 245, 255, 255};
    int n = 5;
    for(int i = 0; i < n; i++){
        float a = i * (6.283f / n) + r * 3, inc = i == 0 ? 0 : 0.35f;
        float alt = i == 0 ? 0.95f : 0.45f + 0.3f * ((i * 37 % 10) / 10.0f);
        float raio = i == 0 ? 0.13f : 0.08f;
        Vector3 b = {p.x + cosf(a) * (i == 0 ? 0 : 0.16f), 0, p.z + sinf(a) * (i == 0 ? 0 : 0.13f)};
        Vector3 d = {cosf(a) * inc, 1, sinf(a) * inc};
        float nd = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        d.x /= nd; d.y /= nd; d.z /= nd;
        Vector3 meio = {b.x + d.x * alt * 0.75f, b.y + d.y * alt * 0.75f, b.z + d.z * alt * 0.75f};
        Vector3 topo = {b.x + d.x * alt, b.y + d.y * alt, b.z + d.z * alt};
        DrawCylinderEx(b, meio, raio, raio, 6, base);              /* corpo do prisma */
        DrawCylinderEx(meio, topo, raio, 0.0f, 6, ponta);          /* ponta facetada */
        DrawCylinderWiresEx(b, meio, raio, raio, 6, (Color){255, 255, 255, 60});   /* arestas claras */
    }
    peca(&m_esfera, tx_rocha[fase_atual], 0.9f, (Vector3){p.x, 0.02f, p.z}, (Vector3){0.6f, 0.15f, 0.5f}, Y, r * 90, (Color){150, 140, 150, 255});   /* pedra da base */
}

static void estalagmite(Vector3 p, float r){
    peca(&m_cone, tx_rocha[fase_atual], 0.8f, p, (Vector3){0.5f + r * 0.3f, 0.9f + r * 0.8f, 0.5f + r * 0.3f}, Y, 0, (Color){200, 190, 180, 255});
    peca(&m_cone, tx_rocha[fase_atual], 0.8f, (Vector3){p.x + 0.35f, 0, p.z + 0.1f}, (Vector3){0.3f, 0.5f, 0.3f}, Y, 0, (Color){190, 180, 170, 255});
}

static void lapide(Vector3 p, float r){
    float inc = (r - 0.5f) * 14;
    Vector3 eixo = {0, 0, 1};
    peca(&m_cubo, tx_parede[2], 1.2f, (Vector3){p.x, 0.32f, p.z}, (Vector3){0.42f, 0.64f, 0.12f}, eixo, inc, (Color){190, 190, 205, 255});
    peca(&m_cilindro, tx_parede[2], 1.2f, (Vector3){p.x, 0.62f, p.z - 0.06f}, (Vector3){0.42f, 0.12f, 0.42f}, (Vector3){1, 0, 0}, 90, (Color){190, 190, 205, 255});
    DrawCube((Vector3){p.x, 0.42f, p.z + 0.065f}, 0.05f, 0.22f, 0.01f, (Color){70, 70, 90, 255});   /* cruz gravada */
    DrawCube((Vector3){p.x, 0.47f, p.z + 0.065f}, 0.16f, 0.05f, 0.01f, (Color){70, 70, 90, 255});
    peca(&m_esfera, tx_folhas, 1, (Vector3){p.x, 0.02f, p.z + 0.15f}, (Vector3){0.5f, 0.1f, 0.25f}, Y, 0, (Color){120, 140, 110, 255});
}

static void vela(Vector3 p, float t, float r){
    float h = 0.18f + r * 0.16f;
    peca(&m_cilindro, tx_madeira, 1, p, (Vector3){0.07f, h, 0.07f}, Y, 0, (Color){250, 240, 220, 255});
    float f = 1 + 0.25f * sinf(t * 13 + r * 20);
    brilho((Vector3){p.x, h + 0.04f, p.z}, 0.03f * f, (Color){255, 200, 90, 255});
}

static void ossos(Vector3 p, float r){
    Color osso = {236, 230, 214, 255};
    DrawCylinderEx((Vector3){p.x - 0.25f, 0.03f, p.z}, (Vector3){p.x + 0.25f, 0.03f, p.z + 0.1f}, 0.03f, 0.03f, 5, osso);
    DrawSphereEx((Vector3){p.x - 0.27f, 0.04f, p.z}, 0.05f, 5, 5, osso);
    DrawSphereEx((Vector3){p.x + 0.27f, 0.04f, p.z + 0.1f}, 0.05f, 5, 5, osso);
    if(r > 0.5f){   /* cranio */
        Vector3 c = {p.x + 0.1f, 0.12f, p.z - 0.2f};
        DrawSphereEx(c, 0.13f, 8, 8, osso);
        DrawSphereEx((Vector3){c.x - 0.05f, c.y + 0.01f, c.z + 0.11f}, 0.03f, 4, 4, (Color){40, 30, 30, 255});
        DrawSphereEx((Vector3){c.x + 0.05f, c.y + 0.01f, c.z + 0.11f}, 0.03f, 4, 4, (Color){40, 30, 30, 255});
    }
}

static void rocha_brasa(Vector3 p, float r, float t){
    peca(&m_esfera, tx_rocha[3], 0.9f, (Vector3){p.x, 0.12f, p.z}, (Vector3){0.6f, 0.35f, 0.5f}, Y, r * 300, (Color){150, 110, 100, 255});
    float f = 0.7f + 0.3f * sinf(t * 3 + r * 10);
    brilho((Vector3){p.x + 0.1f, 0.25f, p.z + 0.12f}, 0.05f * f, (Color){255, 120, 40, 255});
}

void cenario_enfeite(Vector3 p, int semente, float t){
    if(!pronto) return;
    float r = hash2(semente, 7, 11);
    int qual = (int)(hash2(semente, 3, 13) * 4);
    switch(fase_atual){
    case 0:
        if(qual == 0) arbusto(p, r);
        else if(qual == 1) flores(p, r, t);
        else if(qual == 2) cogumelinho(p, 1.2f, (Color){226, 80, 70, 255}, false);
        else { flores(p, r, t); cogumelinho((Vector3){p.x + 0.4f, 0, p.z - 0.3f}, 0.8f, (Color){240, 200, 120, 255}, false); }
        break;
    case 1:
        if(qual == 0) cristal(p, r);
        else if(qual == 1) estalagmite(p, r);
        else {
            cogumelinho(p, 1.4f, (Color){120, 230, 255, 255}, true);
            cogumelinho((Vector3){p.x + 0.3f, 0, p.z + 0.2f}, 1.0f, (Color){120, 255, 200, 255}, true);
        }
        break;
    case 2:
        if(qual == 0) lapide(p, r);
        else if(qual == 1){ vela(p, t, r); vela((Vector3){p.x + 0.2f, 0, p.z + 0.12f}, t, r * 0.5f); vela((Vector3){p.x - 0.15f, 0, p.z + 0.2f}, t, r * 0.8f); }
        else ossos(p, r);
        break;
    default:
        if(qual <= 1) rocha_brasa(p, r, t);
        else ossos(p, r);
    }
}

/* particulas do ambiente sem estado: folhas caindo, poeira, nevoa ou brasas subindo */
void cenario_ambiente(Vector3 centro, float raio, float t){
    if(!pronto) return;
    int n = 40;
    if(fase_atual == 3) BeginBlendMode(BLEND_ADDITIVE);
    for(int i = 0; i < n; i++){
        float hx = hash2(i, 1, 21), hz = hash2(i, 2, 21), hv = hash2(i, 3, 21);
        float vida = fmodf(t * (0.08f + hv * 0.08f) + hv, 1.0f);
        float x = centro.x + (hx - 0.5f) * raio * 2, z = centro.z + (hz - 0.5f) * raio * 2;
        switch(fase_atual){
        case 0: {   /* folhas caindo em zigue-zague */
            float y = 5.5f * (1 - vida);
            x += sinf(t * 2 + i) * 0.4f;
            DrawCube((Vector3){x, y, z}, 0.12f, 0.03f, 0.08f, (Color){(unsigned char)(110 + hv * 80), 160, 60, 220});
            break;
        }
        case 1:     /* poeira brilhando na luz da tocha */
            DrawSphereEx((Vector3){x + sinf(t + i) * 0.3f, 0.5f + vida * 2.5f, z}, 0.025f, 4, 4, (Color){230, 220, 190, (unsigned char)(150 * sinf(vida * PI))});
            break;
        case 2:     /* fiapos de nevoa arrastando no chao */
            DrawSphereEx((Vector3){x + vida * 1.5f, 0.15f, z}, 0.5f + hv * 0.4f, 6, 6, (Color){170, 170, 210, (unsigned char)(26 * sinf(vida * PI))});
            break;
        default:    /* brasas subindo */
            DrawSphereEx((Vector3){x + sinf(t * 3 + i) * 0.2f, vida * 4.5f, z}, 0.035f, 4, 4, (Color){255, 140, 40, (unsigned char)(255 * sinf(vida * PI))});
        }
    }
    if(fase_atual == 3) EndBlendMode();
}
