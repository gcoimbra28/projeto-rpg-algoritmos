#include "cena.h"
#include "cenario.h"
#include "som.h"
#include "visual.h"

#include <math.h>
#include <stdlib.h>

#define CARTAZES_MAX 64
#define PROJETEIS_MAX 24
#define PARTICULAS_MAX 400

typedef struct {
    Vector3 de, para;
    float t, dur;
    Color cor;
    bool grande;
    int elemento;
    int forma;            /* FORMA_*: flecha, adaga, bola de fogo, estilhaco, orbe, luz, sopro */
    bool som_ao_chegar;   /* toca o som do elemento quando acerta */
} Projetil;


/* tipos de particula: 0 lasca, 1 brilho (soma luz), 2 floco, 3 fumaca, 4 bolha */
typedef struct {
    Vector3 pos, vel;
    float t, vida, tam, grav;
    Color cor;
    int tipo;
} Particula;

/* onda de choque no chao quando um golpe acerta */
typedef struct { Vector3 pos; float t; Color cor; bool grande; int tipo; } Onda;   /* tipo 0 anel no chao, 1 corte no ar */

typedef struct {
    Vector3 pes;
    float altura, distancia;
    bool heroi;
    int tipo;
    bool espelho;
    Pose pose;
    float tempo_pose;   /* relogio (parado/andar) ou progresso 0..1 (atacar/dano) */
    unsigned char alfa; /* 255 opaco; menos quando esta morrendo */
} Cartaz;

static Projetil proj[PROJETEIS_MAX];
static Particula part[PARTICULAS_MAX];
static Onda onda[16];
static int n_proj, n_part, n_onda;
static float tremor;

Color cena_cor(int e){
    static const Color c[ELEM_TOTAL] = {
        {240, 240, 240, 255}, {255, 130, 40, 255}, {120, 220, 255, 255},
        {255, 235, 130, 255}, {170, 90, 230, 255}, {130, 220, 80, 255}
    };
    return (e >= 0 && e < ELEM_TOTAL) ? c[e] : WHITE;
}

/* ---------- Bonecos ---------- */

static Cartaz cartazes[CARTAZES_MAX];
static int n_cartazes;

void cena_boneco(Camera3D cam, Vector3 pes, float altura, bool heroi, int tipo, bool espelho, Pose pose, float t, unsigned char alfa){
    if(n_cartazes == CARTAZES_MAX) return;
    Cartaz *c = &cartazes[n_cartazes++];
    c->pes = pes; c->altura = altura; c->heroi = heroi; c->tipo = tipo; c->espelho = espelho;
    c->pose = pose; c->tempo_pose = t; c->alfa = alfa;
    float dx = cam.position.x - pes.x, dy = cam.position.y - pes.y, dz = cam.position.z - pes.z;
    c->distancia = dx * dx + dy * dy + dz * dz;
}

void cena_sombra(Vector3 pes, float raio){
    DrawCylinder((Vector3){pes.x, 0.02f, pes.z}, raio, raio, 0.01f, 14, (Color){0, 0, 0, 90});
}

/* desenha do mais distante para o mais proximo (transparencia correta) */
void cena_bonecos_desenhar(Camera3D cam){
    for(int a = 1; a < n_cartazes; a++)
        for(int k = a; k > 0 && cartazes[k].distancia > cartazes[k - 1].distancia; k--){
            Cartaz t = cartazes[k]; cartazes[k] = cartazes[k - 1]; cartazes[k - 1] = t;
        }
    if(visual_ativo()){   /* sombras do sol primeiro, por baixo de todos */
        Vector3 f = {cam.target.x - cam.position.x, 0, cam.target.z - cam.position.z};
        float n = sqrtf(f.x * f.x + f.z * f.z);
        Vector3 lado = n > 0 ? (Vector3){-f.z / n, 0, f.x / n} : (Vector3){1, 0, 0};
        for(int i = 0; i < n_cartazes; i++)
            sprite3d_sombra(cartazes[i].heroi, cartazes[i].tipo, cartazes[i].pes, cartazes[i].altura,
                            cartazes[i].espelho, visual_direcao_sombra(), lado, cartazes[i].pose, cartazes[i].tempo_pose);
    }
    visual_luz_comecar();
    for(int i = 0; i < n_cartazes; i++){
        Cartaz *c = &cartazes[i];
        sprite3d_alfa(c->alfa);
        if(c->heroi) sprite3d_heroi(cam, (Classe)c->tipo, c->pes, c->altura, c->espelho, c->pose, c->tempo_pose);
        else sprite3d_monstro(cam, c->tipo, c->pes, c->altura, c->pose, c->tempo_pose);
    }
    sprite3d_alfa(255);
    visual_luz_terminar();
    n_cartazes = 0;
}

/* ---------- Efeitos ---------- */

static float sorte01(void){ return (float)(rand() % 1000) / 1000.0f; }

static void emitir(Vector3 p, Vector3 v, float vida, Color cor, int tipo, float tam, float grav){
    if(n_part >= PARTICULAS_MAX) return;
    Particula *q = &part[n_part++];
    q->pos = p; q->vel = v; q->t = q->vida = vida; q->cor = cor; q->tipo = tipo; q->tam = tam; q->grav = grav;
}


/* explosao com a cara do elemento (fogo sobe, gelo cai em flocos, sombra vira fumaca...) */
static void explosao_elemento(Vector3 p, int elemento, int n, float forca){
    for(int i = 0; i < n; i++){
        float a = sorte01() * 6.28f, b = sorte01();
        Vector3 v = {cosf(a) * forca * (0.3f + b), 0.6f + b * 2.0f * forca, sinf(a) * forca * (0.3f + b)};
        switch(elemento){
        case ELEM_FOGO:
            emitir(p, v, 0.45f + b * 0.4f, b > 0.5f ? (Color){255, 200, 70, 255} : (Color){255, 100, 30, 255}, 1, 0.16f + b * 0.12f, 2.0f);
            break;
        case ELEM_GELO:
            emitir(p, (Vector3){v.x, v.y * 0.6f, v.z}, 0.7f + b * 0.5f, b > 0.5f ? WHITE : (Color){140, 220, 255, 255}, 2, 0.09f, -1.5f);
            break;
        case ELEM_SAGRADO:
            emitir(p, (Vector3){v.x * 1.3f, v.y * 0.5f, v.z * 1.3f}, 0.5f + b * 0.3f, (Color){255, 226, 120, 255}, 1, 0.12f + b * 0.1f, 0.5f);
            break;
        case ELEM_SOMBRA:
            emitir(p, (Vector3){v.x * 0.5f, 0.4f + b, v.z * 0.5f}, 0.8f + b * 0.4f, (Color){90, 40, 130, 180}, 3, 0.25f, 0.6f);
            break;
        case ELEM_VENENO:
            emitir(p, (Vector3){v.x * 0.5f, 0.5f + b * 1.2f, v.z * 0.5f}, 0.7f + b * 0.4f, (Color){120, 220, 80, 220}, 4, 0.08f + b * 0.08f, 0.8f);
            break;
        default:
            emitir(p, v, 0.4f + b * 0.3f, (Color){235, 235, 240, 255}, 0, 0.09f, -5.0f);
            if(i % 3 == 0) emitir(p, (Vector3){v.x * 1.5f, v.y, v.z * 1.5f}, 0.25f, (Color){255, 230, 150, 255}, 1, 0.08f, -2.0f);
        }
    }
}

static void onda_choque(Vector3 p, Color cor, bool grande){
    if(n_onda >= 16) return;
    onda[n_onda++] = (Onda){{p.x, 0.06f, p.z}, 0, cor, grande, 0};
}

/* rastro de corte em arco na frente do alvo (espada, adaga, garra...) */
static void corte(Vector3 meio, Color cor, bool grande){
    if(n_onda >= 16) return;
    onda[n_onda++] = (Onda){{meio.x, meio.y, meio.z + 0.35f}, 0, cor, grande, 1};
}

void cena_efeitos_atualizar(float dt){
    for(int i = 0; i < n_proj; i++){
        Projetil *p = &proj[i];
        p->t += dt;
        float k = fminf(1, p->t / p->dur);
        Vector3 pos = {p->de.x + (p->para.x - p->de.x) * k, p->de.y + (p->para.y - p->de.y) * k + sinf(k * PI) * 0.8f,
                       p->de.z + (p->para.z - p->de.z) * k};
        if(p->forma == FORMA_BOLA_FOGO || p->forma == FORMA_SOPRO)
            explosao_elemento(pos, ELEM_FOGO, p->forma == FORMA_SOPRO ? 6 : 4, 0.35f);   /* chamas atras */
        else if(p->forma == FORMA_FLECHA && p->elemento == ELEM_VENENO)
            emitir(pos, (Vector3){0, -0.6f, 0}, 0.5f, (Color){120, 230, 80, 230}, 4, 0.05f, -3.0f);   /* pinga veneno */
        else if(p->elemento != ELEM_FISICO) explosao_elemento(pos, p->elemento, 2, 0.25f);   /* trilha */
        if(p->t >= p->dur){
            if(p->som_ao_chegar) som_acertar(p->elemento);
            explosao_elemento(p->para, p->elemento, p->grande ? 34 : 18, p->grande ? 2.0f : 1.3f);
            onda_choque(p->para, p->cor, p->grande);
            proj[i--] = proj[--n_proj];
        }
    }
    for(int i = 0; i < n_part; i++){
        Particula *q = &part[i];
        q->t -= dt;
        q->vel.y += q->grav * dt;
        if(q->tipo == 3) q->tam += dt * 0.5f;   /* fumaca espalha */
        q->pos.x += q->vel.x * dt; q->pos.y += q->vel.y * dt; q->pos.z += q->vel.z * dt;
        if(q->t <= 0) part[i--] = part[--n_part];
    }
    for(int i = 0; i < n_onda; i++){
        onda[i].t += dt;
        if(onda[i].t > 0.45f) onda[i--] = onda[--n_onda];
    }
    if(tremor > 0) tremor -= dt;
}

/* posicao do projetil no tempo k (0..1): flechas e adagas vao quase retas, magias fazem arco */
static Vector3 ponto_projetil(const Projetil *p, float k){
    float arco = (p->forma == FORMA_FLECHA || p->forma == FORMA_ADAGA || p->forma == FORMA_LUZ) ? 0.25f :
                 p->forma == FORMA_SOPRO ? 0.0f : 0.8f;
    return (Vector3){p->de.x + (p->para.x - p->de.x) * k, p->de.y + (p->para.y - p->de.y) * k + sinf(k * PI) * arco,
                     p->de.z + (p->para.z - p->de.z) * k};
}

static Vector3 sub3(Vector3 a, Vector3 b){ return (Vector3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vector3 soma3(Vector3 a, Vector3 b, float k){ return (Vector3){a.x + b.x * k, a.y + b.y * k, a.z + b.z * k}; }
static Vector3 unit3(Vector3 v){ float n = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); if(n < 1e-4f) n = 1; return (Vector3){v.x / n, v.y / n, v.z / n}; }

static void halo(Vector3 p, float r, Color c, unsigned char a){
    BeginBlendMode(BLEND_ADDITIVE);
    c.a = a;
    DrawSphereEx(p, r, 8, 8, c);
    EndBlendMode();
}

static void desenhar_projetil(const Projetil *p, Vector3 pos, float tempo){
    float k = fminf(1, p->t / p->dur);
    Vector3 dir = unit3(sub3(ponto_projetil(p, fminf(1, k + 0.03f)), ponto_projetil(p, fmaxf(0, k - 0.03f))));
    Color cor = p->elemento == ELEM_FISICO ? (Color){235, 238, 245, 255} : p->cor;
    switch(p->forma){
    case FORMA_FLECHA: {   /* haste de madeira, ponta e penas na cor do elemento */
        Vector3 tras = soma3(pos, dir, -1.0f), ponta = soma3(pos, dir, 0.28f);
        DrawCylinderEx(tras, pos, 0.04f, 0.04f, 6, (Color){150, 108, 66, 255});
        DrawCylinderEx(pos, ponta, 0.11f, 0.0f, 6, cor);
        Vector3 pena = soma3(tras, dir, 0.2f);
        DrawCylinderEx(tras, pena, 0.0f, 0.14f, 3, p->elemento == ELEM_FISICO ? (Color){220, 70, 60, 255} : cor);
        if(p->elemento != ELEM_FISICO) halo(pos, 0.22f, cor, 90);
        if(p->elemento == ELEM_FOGO) halo(soma3(pos, dir, -0.2f), 0.18f, (Color){255, 200, 80, 255}, 120);
        break;
    }
    case FORMA_ADAGA: {    /* adaga girando no ar */
        float a = tempo * 30;
        Vector3 lado = {cosf(a) * 0.32f, sinf(a) * 0.32f, 0};
        DrawCylinderEx(soma3(pos, lado, -1), soma3(pos, lado, 1), 0.06f, 0.0f, 4, (Color){230, 234, 244, 255});
        DrawSphereEx(soma3(pos, lado, -1), 0.05f, 5, 5, (Color){90, 70, 110, 255});
        if(p->elemento != ELEM_FISICO) halo(pos, 0.25f, cor, 80);
        break;
    }
    case FORMA_BOLA_FOGO:  /* bola de fogo pulsando com nucleo branco */
        halo(pos, (p->grande ? 0.6f : 0.42f) * (1 + 0.1f * sinf(tempo * 30)), (Color){255, 110, 30, 255}, 110);
        halo(pos, p->grande ? 0.4f : 0.28f, (Color){255, 200, 80, 255}, 160);
        DrawSphereEx(pos, p->grande ? 0.2f : 0.13f, 8, 8, (Color){255, 248, 220, 255});
        break;
    case FORMA_ESTILHACO: {   /* estilhaco de gelo pontudo */
        Vector3 tras = soma3(pos, dir, -0.75f), ponta = soma3(pos, dir, 0.45f);
        DrawCylinderEx(tras, pos, 0.03f, 0.19f, 4, (Color){170, 230, 255, 230});
        DrawCylinderEx(pos, ponta, 0.19f, 0.0f, 4, (Color){220, 248, 255, 240});
        halo(pos, 0.3f, (Color){140, 220, 255, 255}, 70);
        break;
    }
    case FORMA_LUZ: {      /* raio de luz que sai da mao e chega no alvo */
        Vector3 ini = p->de;
        DrawCylinderEx(ini, pos, 0.05f, 0.09f, 8, (Color){255, 250, 210, 230});
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCylinderEx(ini, pos, 0.16f, 0.24f, 8, (Color){255, 220, 120, 90});
        EndBlendMode();
        halo(pos, 0.4f, (Color){255, 230, 140, 255}, 140);
        break;
    }
    case FORMA_SOPRO:      /* o sopro do dragao e feito so das chamas (particulas) */
        halo(pos, 0.7f, (Color){255, 120, 30, 255}, 90);
        break;
    default: {             /* orbe girando (sombra, veneno, monstros) */
        halo(pos, p->grande ? 0.55f : 0.36f, cor, 90);
        DrawSphereEx(pos, p->grande ? 0.22f : 0.13f, 8, 8, cor);
        for(int s = 0; s < 3; s++){
            float a = tempo * 9 + s * 2.09f;
            DrawSphereEx((Vector3){pos.x + cosf(a) * 0.3f, pos.y + sinf(a) * 0.3f, pos.z + sinf(a * 0.5f) * 0.15f}, 0.05f, 5, 5, cor);
        }
    }
    }
}

void cena_efeitos_desenhar(float tempo){
    for(int i = 0; i < n_proj; i++){
        Projetil *p = &proj[i];
        Vector3 pos = ponto_projetil(p, fminf(1, p->t / p->dur));
        desenhar_projetil(p, pos, tempo);
    }
    /* ondas de choque no chao */
    for(int i = 0; i < n_onda; i++){
        Onda *o = &onda[i];
        float k = o->t / 0.45f;
        if(o->tipo == 1){   /* corte: arco que varre de cima para baixo e some */
            float r = o->grande ? 1.2f : 0.9f;
            float fim = fminf(1, k * 3);
            Vector3 ant = {0};
            for(int s = 0; s <= 12; s++){
                float f = s / 12.0f;
                if(f > fim) break;
                float a = (130 - 180 * f) * DEG2RAD;
                Vector3 q = {o->pos.x + cosf(a) * r, o->pos.y + sinf(a) * r * 0.8f, o->pos.z};
                if(s > 0){
                    Color c = o->cor;
                    c.a = (unsigned char)(230 * (1 - k) * (0.4f + 0.6f * f));
                    BeginBlendMode(BLEND_ADDITIVE);
                    DrawCylinderEx(ant, q, 0.03f + 0.07f * f, 0.03f + 0.07f * f, 5, c);
                    EndBlendMode();
                }
                ant = q;
            }
            continue;
        }
        Color c = o->cor; c.a = (unsigned char)(220 * (1 - k));
        float r = (o->grande ? 2.2f : 1.4f) * (0.2f + k);
        DrawCircle3D(o->pos, r, (Vector3){1, 0, 0}, 90, c);
        DrawCircle3D(o->pos, r * 0.92f, (Vector3){1, 0, 0}, 90, c);
    }
    /* particulas: as de brilho somam luz (ficam mais vivas) */
    for(int passo = 0; passo < 2; passo++){
        if(passo == 1) BeginBlendMode(BLEND_ADDITIVE);
        for(int i = 0; i < n_part; i++){
            Particula *q = &part[i];
            if((q->tipo == 1) != (passo == 1)) continue;
            float vida = q->vida > 0 ? q->t / q->vida : 0;
            Color c = q->cor;
            c.a = (unsigned char)(c.a * fminf(1, vida * 2));
            switch(q->tipo){
                case 1: DrawSphereEx(q->pos, q->tam * (0.5f + vida * 0.5f), 5, 5, c); break;
                case 2: DrawCube(q->pos, q->tam, q->tam, q->tam, c); break;
                case 3: DrawSphereEx(q->pos, q->tam, 6, 6, c); break;
                case 4: DrawSphereEx(q->pos, q->tam, 6, 6, c);
                        DrawSphereEx((Vector3){q->pos.x - q->tam * 0.3f, q->pos.y + q->tam * 0.3f, q->pos.z}, q->tam * 0.3f, 4, 4, (Color){255, 255, 255, c.a});
                        break;
                default: DrawCube(q->pos, q->tam, q->tam, q->tam, c);
            }
        }
        if(passo == 1) EndBlendMode();
    }
}


void cena_efeitos_limpar(void){ n_proj = n_part = n_onda = 0; tremor = 0; }
int cena_projeteis(void){ return n_proj; }
float cena_tremor(void){ return tremor; }

float cena_ataque(Vector3 de, Vector3 meio, int forma, int elemento, bool critico){
    if(critico) tremor = 0.3f;
    if(forma != FORMA_GOLPE && n_proj < PROJETEIS_MAX){
        float dur = forma == FORMA_FLECHA || forma == FORMA_ADAGA ? 0.26f :
                    forma == FORMA_LUZ ? 0.22f : forma == FORMA_SOPRO ? 0.5f : 0.38f;
        proj[n_proj++] = (Projetil){de, meio, 0, dur, cena_cor(elemento), critico, elemento, forma, true};
        return dur;
    }
    explosao_elemento(meio, elemento, critico ? 30 : 16, critico ? 2.0f : 1.2f);
    corte(meio, elemento == ELEM_FISICO ? WHITE : cena_cor(elemento), critico);
    onda_choque(meio, cena_cor(elemento), critico);
    return 0;
}

void cena_brilho(Vector3 p, Color cor){
    for(int i = 0; i < 18; i++)
        emitir((Vector3){p.x + sorte01() * 1.4f - 0.7f, p.y + sorte01() * 1.6f, p.z + sorte01() * 1.4f - 0.7f},
               (Vector3){0, 1.4f + sorte01() * 1.2f, 0}, 0.8f, cor, 1, 0.09f, 0);
}

void cena_explosao(Vector3 p, int elemento){ explosao_elemento(p, elemento, 14, 0.9f); }

/* ---------- Cenarios ---------- */

float cena_altura_monstro(int tipo){ return sprite_altura_monstro(tipo, 1) * 0.1f * (tipo == MON_CHEFE ? 1.1f : 1); }

void cena_arena(int fase, float tempo){
    cenario_fundo((Vector3){0, 0, 0}, 70, 50);
    cenario_chao((Vector3){0, 0, 0}, 26, 18);
    for(int i = -7; i <= 7; i++){
        Vector3 p = {i * 2.0f, 0, -9.5f};
        if(fase == 0 || fase == 2){ cenario_chao((Vector3){p.x, 0, -11}, 2, 6); cenario_arvore(p, tempo); }
        else cenario_parede(p, 2, 2.5f + (i * 37 % 5 + 5) % 5 * 0.4f);
    }
    for(int k = 0; k < 6; k++) cenario_pedras((Vector3){-11.0f + k * 4.4f, 0, 6.5f + (k % 2)}, k * 13 + fase);
    for(int k = 0; k < 9; k++) cenario_enfeite((Vector3){-12.0f + k * 3.0f, 0, -7.0f + (k % 3) * 0.6f}, k * 37 + fase * 5, tempo);
    for(int k = 0; k < 4; k++){
        cenario_enfeite((Vector3){-11.5f, 0, -3.0f + k * 2.5f}, k * 41 + 3, tempo);
        cenario_enfeite((Vector3){11.5f, 0, -3.0f + k * 2.5f}, k * 43 + 7, tempo);
    }
    cenario_ambiente((Vector3){0, 0, 0}, 11, tempo);
    if(fase == 3) cenario_agua((Vector3){0, 0, -7.2f}, 30, 2.6f, true);
}

void cena_fogueira(Vector3 p, float tempo){
    for(int k = 0; k < 6; k++){
        float a = k * PI / 3;
        DrawCylinderEx((Vector3){p.x + cosf(a) * 0.75f, 0.06f, p.z + sinf(a) * 0.75f}, (Vector3){p.x, 0.5f, p.z}, 0.1f, 0.07f, 6, (Color){96, 62, 38, 255});
        DrawSphereEx((Vector3){p.x + cosf(a + 0.5f), 0.1f, p.z + sinf(a + 0.5f)}, 0.2f, 5, 6, (Color){104, 104, 114, 255});
    }
    for(int k = 0; k < 5; k++){   /* linguas de fogo */
        float h = 0.9f + 0.35f * sinf(tempo * 9 + k * 2.1f), a = k * 1.256f;
        DrawCylinderEx((Vector3){p.x + cosf(a) * 0.22f, 0.25f, p.z + sinf(a) * 0.22f},
                       (Vector3){p.x + sinf(tempo * 5 + k) * 0.12f, 0.25f + h, p.z}, 0.2f, 0, 5,
                       k % 2 ? (Color){255, 190, 60, 255} : (Color){255, 120, 36, 255});
    }
}
