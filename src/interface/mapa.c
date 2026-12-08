#include "mapa.h"

#include <math.h>
#include <string.h>

static unsigned int sorteio;

static int sortear(int n)
{
    sorteio = sorteio * 1103515245U + 12345U;
    return (int)((sorteio >> 16) % (unsigned int)n);
}

static int quadro_livre(const Mapa *m, int x, int y)
{
    return x >= 0 && y >= 0 && x < MAPA_LARGURA && y < MAPA_ALTURA &&
           m->quadros[y][x] != '#' && m->quadros[y][x] != '~';
}

/* Espalha a partir da entrada (busca em largura) e confere se chega ao bando. */
static int tem_caminho(const Mapa *m, int ox, int oy, int dx, int dy)
{
    int fila[MAPA_LARGURA * MAPA_ALTURA];
    char visto[MAPA_ALTURA][MAPA_LARGURA] = {{0}};
    int inicio = 0, fim = 0;
    fila[fim++] = oy * MAPA_LARGURA + ox;
    visto[oy][ox] = 1;
    while (inicio < fim)
    {
        int x = fila[inicio] % MAPA_LARGURA, y = fila[inicio] / MAPA_LARGURA;
        ++inicio;
        if (x == dx && y == dy)
            return 1;
        static const int lado[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int k = 0; k < 4; ++k)
        {
            int nx = x + lado[k][0], ny = y + lado[k][1];
            if (quadro_livre(m, nx, ny) && !visto[ny][nx])
            {
                visto[ny][nx] = 1;
                fila[fim++] = ny * MAPA_LARGURA + nx;
            }
        }
    }
    return 0;
}

static void abrir(Mapa *m, int cx, int cy, int raio)
{
    for (int y = cy - raio; y <= cy + raio; ++y)
        for (int x = cx - raio; x <= cx + raio; ++x)
            if (x > 0 && y > 0 && x < MAPA_LARGURA - 1 && y < MAPA_ALTURA - 1)
                m->quadros[y][x] = '.';
}

static void montar(Mapa *m)
{
    for (int y = 0; y < MAPA_ALTURA; ++y)
    {
        for (int x = 0; x < MAPA_LARGURA; ++x)
        {
            int borda = x == 0 || y == 0 || x == MAPA_LARGURA - 1 || y == MAPA_ALTURA - 1;
            m->quadros[y][x] = borda ? '#' : (sortear(14) == 0 ? ',' : '.');
        }
        m->quadros[y][MAPA_LARGURA] = '\0';
    }
    for (int k = 0; k < 13; ++k)   /* moitas e muros */
    {
        int x = 4 + sortear(MAPA_LARGURA - 8), y = 1 + sortear(MAPA_ALTURA - 2);
        int n = 2 + sortear(3), deitado = sortear(2);
        for (int i = 0; i < n; ++i)
        {
            int px = x + (deitado ? i : 0), py = y + (deitado ? 0 : i);
            if (px < MAPA_LARGURA - 1 && py < MAPA_ALTURA - 1)
                m->quadros[py][px] = '#';
        }
    }
    int rio = 11 + sortear(4), ponte = 2 + sortear(MAPA_ALTURA - 5);
    for (int y = 1; y < MAPA_ALTURA - 1; ++y)
    {
        m->quadros[y][rio] = y == ponte || y == ponte + 1 ? '.' : '~';
        if (y > ponte + 2)
            m->quadros[y][rio + 1] = '~';
    }
}

void mapa_gerar(Mapa *m, int fase, unsigned int semente)
{
    memset(m, 0, sizeof(*m));
    sorteio = semente * 31U + (unsigned int)fase * 977U + 7U;
    int meio = MAPA_ALTURA / 2, fim = MAPA_LARGURA - 4;
    do
    {
        montar(m);
        abrir(m, 3, meio, 2);
        abrir(m, fim, meio, 2);
    } while (!tem_caminho(m, 4, meio, fim, meio));

    m->x = 4;
    m->y = (float)meio;
    m->base_x = m->inimigo_x = (float)fim;
    m->base_y = m->inimigo_y = (float)meio;
    for (int i = 0; i < MAPA_RASTRO; ++i)
    {
        m->rastro_x[i] = m->x - 0.055f * (float)i;
        m->rastro_y[i] = m->y;
    }
    m->pronto = 1;
}

int mapa_livre(const Mapa *m, float x, float y)
{
    const float folga = 0.28f;
    for (int k = 0; k < 4; ++k)
        if (!quadro_livre(m, (int)floorf(x + 0.5f + (k & 1 ? folga : -folga)),
                          (int)floorf(y + 0.5f + (k & 2 ? folga : -folga))))
            return 0;
    return 1;
}

static void mover(const Mapa *m, float *x, float *y, float dx, float dy)
{
    if (mapa_livre(m, *x + dx, *y))
        *x += dx;
    if (mapa_livre(m, *x, *y + dy))
        *y += dy;
}

int mapa_atualizar(Mapa *m, float dx, float dy, float dt)
{
    if (dt > 0.05f)
        dt = 0.05f;   /* quadro lento não atravessa parede */
    m->tempo += dt;
    float n = sqrtf(dx * dx + dy * dy);
    m->andando = 0;
    if (n > 0.01f)
    {
        float ax = m->x, ay = m->y, v = 4.3f * dt / (n > 1 ? n : 1);
        mover(m, &m->x, &m->y, dx * v, dy * v);
        if (dx != 0)
            m->esquerda = dx < 0;
        float andou = sqrtf((m->x - ax) * (m->x - ax) + (m->y - ay) * (m->y - ay));
        m->andando = andou > 0.001f;
        m->passo += andou;
        if (andou > 0.001f)
        {
            memmove(m->rastro_x + 1, m->rastro_x, sizeof(m->rastro_x) - sizeof(float));
            memmove(m->rastro_y + 1, m->rastro_y, sizeof(m->rastro_y) - sizeof(float));
            m->rastro_x[0] = m->x;
            m->rastro_y[0] = m->y;
        }
    }

    float ex = m->x - m->inimigo_x, ey = m->y - m->inimigo_y;
    float perto = sqrtf(ex * ex + ey * ey);
    if (perto < MAPA_ENCONTRO)
        return 1;
    m->perseguindo = perto < 5.5f;
    float alvo_x = m->perseguindo ? m->x : m->base_x;
    float alvo_y = m->perseguindo ? m->y : m->base_y + sinf(m->tempo * 0.8f) * 1.6f;
    ex = alvo_x - m->inimigo_x;
    ey = alvo_y - m->inimigo_y;
    float d = sqrtf(ex * ex + ey * ey);
    if (d > 0.05f)
    {
        float v = (m->perseguindo ? 2.1f : 1.2f) * dt;
        if (v > d)
            v = d;
        mover(m, &m->inimigo_x, &m->inimigo_y, ex / d * v, ey / d * v);
    }
    return 0;
}
