#include "interface.h"
#include "cena.h"
#include "cenario.h"
#include "mapa.h"
#include "som.h"
#include "sprites.h"
#include "visual.h"
#include "../campanha/jogo.h"
#include "../historico/desfazer.h"
#include "../historico/replay.h"
#include "../inimigos/inimigo.h"
#include "../savegame/sessao.h"

#include <math.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#include <unistd.h>
#endif

enum {
    LARGURA = 1280, ALTURA = 800, ITENS_POR_PAGINA = 6, EVENTOS_POR_PAGINA = 9,
    MAX_COMBATENTES = MAX_EQUIPE + MAX_INIMIGOS + 1, MAX_FLUTUANTES = 32
};
#define NOME_JOGO "RPG de Batalha por Turnos"
#define OPCOES_ARQUIVO "opcoes.cfg"
#define TRAVA 0.5f              /* segundos, o tempo de um duplo clique */
#define QUADRO 2.0f            /* tamanho de um quadro do mapa no mundo 3D */
#define ALTURA_HEROI 2.4f

typedef enum {
    MENU, CONFIRMAR_NOVA, SELECAO, ACAMPAMENTO, MAPA, BATALHA, HABILIDADES, INVENTARIO,
    EVOLUCAO, RESULTADO, SALVAMENTO, CARREGAMENTO, HISTORICO, REPLAY, CONFIGURACOES,
    CONFIRMAR_CARREGAR, CONFIRMAR_SAIR
} Tela;

typedef enum { LIVRE, ATAQUE, HABILIDADE } SelecaoAlvo;

typedef enum {
    NADA, VOLTAR, NOVA, CONFIRMA_NOVA, CONTINUAR, ABRIR_CARREGAR, ABRIR_SALVAR,
    CARREGAR, SALVAR, ABRIR_HISTORICO, ABRIR_CONFIG, SAIR, TROCAR_CLASSE, FORMAR,
    INICIAR_FASE, ABRIR_INVENTARIO, ABRIR_EVOLUCAO, PREPARAR_ATAQUE, DEFENDER,
    ESQUIVAR, ABRIR_HABILIDADES, DESFAZER, ENCERRAR_FASE, PROSSEGUIR, REPRODUZIR,
    PAUSA, ANTERIOR, PROXIMO, REINICIAR_REPLAY, PAGINA_ANTERIOR, PAGINA_PROXIMA,
    TELA_CHEIA, TROCAR_VELOCIDADE, ABRIR_MAPA, VOLUME_MUSICA, VOLUME_EFEITOS, TROCAR_VISUAL,
    CONFIRMA_CARREGAR, CONFIRMA_SAIR,
    CLASSE_0 = 100, MEMBRO_0 = 110, ALVO_0 = 120, HABILIDADE_0 = 140, ITEM_0 = 150,
    ATRIBUTO_0 = 170, DESBLOQUEIO_0 = 180, DIFICULDADE_0 = 190
} Comando;

/* Número ou aviso que sobe da cabeça de um combatente. */
typedef struct {
    Vector3 pos;
    float vida;
    float espera;
    char texto[32];
    Color cor;
} Flutuante;

/* Animação de cada combatente, pelo id (1 a 5 aliados, 6 a 12 inimigos). */
typedef struct {
    float atacando;
    float ferido;
    float caindo;
    float vida_suave;
} Animacao;

typedef struct {
    Jogo jogo;
    Replay replay;
    Tela tela;
    Tela origem;
    Tela origem_historico;
    Tela origem_sair;
    int pendente;              /* há progresso que ainda não foi salvo */
    int classe;
    int membro;
    int pagina;
    int foco;
    int foco_visivel;
    int botoes;
    unsigned long long botoes_ativos;   /* um bit por botão: o foco pula os inativos */
    int comando;
    int tecla_ativar;
    int clique;
    int encerrou;
    int rapido;
    int habilidade;
    int inspecionado;
    SelecaoAlvo selecao;
    Vector2 mouse;
    float relogio;
    float tempo;
    float transicao;
    float trava;               /* depois de trocar de tela ou painel, contém o duplo clique */
    Vector2 ultimo_clique;
    char mensagem[160];

    RenderTexture2D alvo;      /* textura onde a tela é desenhada */
    Camera3D camera;
    Mapa mapa;
    int dpad;
    int log_visto;             /* último acontecimento já animado */
    Animacao anim[MAX_COMBATENTES];
    Flutuante flutuantes[MAX_FLUTUANTES];
    int total_flutuantes;
    int volume_musica;
    int volume_efeitos;
    int visual;
} Interface;

static const Color fundo = {11, 13, 24, 255};
static const Color painel = {20, 24, 42, 232};
static const Color painel_claro = {38, 47, 80, 245};
static const Color contorno = {80, 92, 140, 255};
static const Color dourado = {255, 196, 92, 255};
static const Color claro = {236, 238, 248, 255};
static const Color suave = {152, 158, 182, 255};
static const Color verde = {96, 214, 150, 255};
static const Color vermelho = {244, 96, 104, 255};
static const Color azul = {92, 150, 255, 255};
static const Color ciano = {70, 214, 226, 255};

static Font fonte;
static int fonte_propria;

static const char *atributos_nomes[] = {
    "Vida", "Mana", "Ataque", "Defesa", "Velocidade", "Inteligência", "Sorte"
};

/* ---------- Componentes ---------- */

static Rectangle caixa(int x, int y, int largura, int altura)
{
    return (Rectangle){(float)x, (float)y, (float)largura, (float)altura};
}

static void carregar_fonte(void)
{
    int codigos[200];
    int n = 0;
    for (int c = 32; c < 127; ++c)
        codigos[n++] = c;
    for (int c = 160; c < 256; ++c)
        codigos[n++] = c;
    const char *locais[] = {"assets/fonte.ttf", "/assets/fonte.ttf", ""};
    char ao_lado[1024];
    snprintf(ao_lado, sizeof(ao_lado), "%sassets/fonte.ttf", GetApplicationDirectory());
    locais[2] = ao_lado;
    for (int i = 0; i < 3 && !fonte_propria; ++i)
    {
        if (!FileExists(locais[i]))
            continue;
        fonte = LoadFontEx(locais[i], 44, codigos, n);
        fonte_propria = fonte.texture.id != 0;
        if (fonte_propria)
            SetTextureFilter(fonte.texture, TEXTURE_FILTER_BILINEAR);
    }
    if (!fonte_propria)
        fonte = GetFontDefault();
}

static int medir(const char *texto, int tamanho)
{
    return (int)MeasureTextEx(fonte, texto, (float)tamanho, 0.0f).x;
}

static void txt(const char *texto, int x, int y, int tamanho, Color cor)
{
    DrawTextEx(fonte, texto, (Vector2){(float)x, (float)y}, (float)tamanho, 0.0f, cor);
}

static void txt_limite(const char *texto, int x, int y, int tamanho, int largura, Color cor)
{
    if (medir(texto, tamanho) <= largura)
    {
        txt(texto, x, y, tamanho, cor);
        return;
    }
    char curto[240];
    snprintf(curto, sizeof(curto), "%s", texto);
    size_t n = strlen(curto);
    while (n > 0 && medir(curto, tamanho) + medir("...", tamanho) > largura)
    {
        --n;
        while (n > 0 && ((unsigned char)curto[n] & 0xC0) == 0x80)
            --n;
        curto[n] = '\0';
    }
    txt(TextFormat("%s...", curto), x, y, tamanho, cor);
}

static void txt_centro(const char *texto, Rectangle r, int tamanho, Color cor)
{
    txt(texto, (int)(r.x + (r.width - (float)medir(texto, tamanho)) / 2),
        (int)(r.y + (r.height - (float)tamanho) / 2), tamanho, cor);
}

/* Centrado em x e com contorno, para ler por cima do cenário 3D. */
static void txt_cena(const char *texto, int cx, int y, int tamanho, Color cor)
{
    int x = cx - medir(texto, tamanho) / 2;
    Color sombra = {0, 0, 0, cor.a};
    txt(texto, x + 1, y + 1, tamanho, sombra);
    txt(texto, x - 1, y + 1, tamanho, sombra);
    txt(texto, x, y - 1, tamanho, sombra);
    txt(texto, x, y, tamanho, cor);
}

/* Cantos com o mesmo raio em caixas de qualquer tamanho. */
static float canto(Rectangle r, float raio)
{
    return 2 * raio / (r.width < r.height ? r.width : r.height);
}

static void quadro(Rectangle r, Color cor)
{
    DrawRectangleRounded((Rectangle){r.x + 2, r.y + 5, r.width, r.height}, canto(r, 10), 8, (Color){0, 0, 0, 60});
    DrawRectangleRounded(r, canto(r, 10), 8, cor);
    DrawRectangleRoundedLinesEx(r, canto(r, 10), 8, 1.2f, (Color){255, 255, 255, 34});
}

static void borda(Rectangle r, float espessura, Color cor)
{
    DrawRectangleRoundedLinesEx(r, canto(r, 10), 8, espessura, cor);
}

static void titulo(const char *titulo_tela, const char *subtitulo)
{
    txt(titulo_tela, 40, 26, 38, claro);
    DrawRectangleRounded(caixa(42, 72, 74, 4), 1, 6, ciano);
    DrawRectangleRounded(caixa(122, 72, 22, 4), 1, 6, dourado);
    if (subtitulo != NULL)
        txt(subtitulo, 42, 86, 18, suave);
}

static void rodape(const Interface *ui)
{
    if (ui->mensagem[0] == '\0')
        return;
    int w = medir(ui->mensagem, 18) + 44;
    Rectangle r = caixa((LARGURA - w) / 2, ui->tela == BATALHA || ui->tela == MAPA ? 100 : 748, w, 38);
    quadro(r, painel_claro);
    txt_centro(ui->mensagem, r, 18, dourado);
}

static int interacao(Interface *ui, Rectangle r, int ativo, int comando, int *focado)
{
    int mouse = CheckCollisionPointRec(ui->mouse, r);
    /* inativos também contam: o foco não muda de botão quando outro se desativa */
    int indice = ui->botoes++;
    int foco = ui->foco == indice;
    *focado = foco && ui->foco_visivel;
    if (!ativo)
        return mouse;

    if (indice < 64)
        ui->botoes_ativos |= 1ULL << indice;
    if ((mouse && ui->clique) || (foco && ui->tecla_ativar))
        ui->comando = comando;
    return mouse;
}

static void botao(Interface *ui, Rectangle r, const char *texto, int ativo, int principal, int comando)
{
    int foco;
    int sobre = interacao(ui, r, ativo, comando, &foco) && ativo;
    if (sobre)
        r.y -= 2;
    DrawRectangleRounded((Rectangle){r.x, r.y + 4, r.width, r.height}, canto(r, 10), 8, (Color){0, 0, 0, 80});
    Color base = !ativo ? (Color){24, 27, 42, 220} : (principal ? dourado : (sobre ? (Color){54, 70, 122, 250} : (Color){34, 42, 72, 245}));
    if (principal && ativo && sobre)
        base = (Color){255, 216, 132, 255};
    DrawRectangleRounded(r, canto(r, 10), 8, base);
    DrawRectangleRounded((Rectangle){r.x + 3, r.y + 3, r.width - 6, r.height * 0.42f}, 0.5f, 8, (Color){255, 255, 255, (unsigned char)(ativo ? 22 : 6)});
    borda(r, foco ? 2.5f : 1.4f, foco || sobre ? ciano : (ativo ? contorno : (Color){48, 52, 70, 255}));
    int tamanho = r.height < 40 ? 16 : 18;
    while (tamanho > 13 && medir(texto, tamanho) > (int)r.width - 14)
        --tamanho;
    txt_centro(texto, r, tamanho, !ativo ? (Color){108, 112, 134, 255} : (principal ? fundo : claro));
}

static void barra_alta(float x, float y, float largura, float altura, float valor, int max, Color cor)
{
    Rectangle r = {x, y, largura, altura};
    float k = max > 0 ? valor / (float)max : 0.0f;
    k = k < 0 ? 0 : (k > 1 ? 1 : k);
    DrawRectangleRounded(r, 1, 6, (Color){8, 9, 18, 235});
    if (k * largura >= altura)
    {
        DrawRectangleRounded((Rectangle){x, y, k * largura, altura}, 1, 6, cor);
        DrawRectangleRounded((Rectangle){x + 2, y + 1, k * largura - 4, altura * 0.35f}, 1, 6, (Color){255, 255, 255, 60});
    }
    else if (k > 0)
        DrawCircle((int)(x + altura / 2), (int)(y + altura / 2), altura / 2, cor);
}

static void barra(int x, int y, int largura, int valor, int max, Color cor)
{
    barra_alta((float)x, (float)y, (float)largura, 8, (float)valor, max, cor);
}

static Color cor_vida(int valor, int max)
{
    return valor * 10 < max * 3 ? vermelho : (valor * 10 < max * 6 ? dourado : verde);
}

/* O motor guarda alguns nomes sem acento; aqui eles aparecem corretos. */
static const char *acentuar(const char *nome)
{
    static const char *pares[][2] = {
        {"Pocao de Cura", "Poção de Cura"}, {"Espada Lendaria", "Espada Lendária"},
        {"Lanca Real", "Lança Real"}, {"Bencao Vital", "Bênção Vital"},
        {"Flecha Toxica", "Flecha Tóxica"}, {"Lamina Venenosa", "Lâmina Venenosa"},
        {"Tempestade Ignea", "Tempestade Ígnea"}
    };
    for (size_t i = 0; i < sizeof(pares) / sizeof(pares[0]); ++i)
        if (strcmp(nome, pares[i][0]) == 0)
            return pares[i][1];
    return nome;
}

static int tipo_monstro(const char *nome)
{
    for (int t = INIM_GOBLIN; t <= INIM_BOSS; ++t)
    {
        const char *base = inimigo_nome_tipo((TipoInimigo)t);
        if (strncmp(nome, base, strlen(base)) == 0)
            return t - INIM_GOBLIN;
    }
    return MON_GOBLIN;
}

static float altura_de(const Combatente *c)
{
    return c->time == TIME_ALIADO ? ALTURA_HEROI : cena_altura_monstro(tipo_monstro(c->nome));
}

static void retrato(const Combatente *c, int x, int y, int lado, int destaque)
{
    Rectangle r = caixa(x, y, lado, lado);
    DrawRectangleRounded(r, 0.25f, 8, destaque ? (Color){70, 58, 30, 245} : (Color){24, 28, 48, 240});
    float escala = (float)lado / 30.0f;
    if (c->time == TIME_ALIADO)
        sprite_heroi((Classe)c->classe, r.x + r.width / 2, r.y + r.height - 3, escala, 0, false);
    else
    {
        int tipo = tipo_monstro(c->nome);
        sprite_monstro(tipo, r.x + r.width / 2, r.y + r.height - 3, escala * (tipo == MON_CHEFE ? 0.76f : 0.95f), 0);
    }
    borda(r, destaque ? 2.5f : 1.5f, destaque ? dourado : (c->time == TIME_ALIADO ? ciano : vermelho));
}

static void fundo_animado(const Interface *ui)
{
    DrawRectangleGradientV(0, 0, LARGURA, ALTURA, (Color){26, 30, 58, 255}, fundo);
    for (int i = 0; i < 46; ++i)
    {
        float x = fmodf((float)i * 137.0f + sinf(ui->tempo * 0.4f + (float)i) * 30 + 40, LARGURA);
        float y = ALTURA - fmodf(ui->tempo * (float)(12 + i % 7 * 5) + (float)i * 53, ALTURA + 40);
        Color cor = i % 2 ? ciano : dourado;
        cor.a = 70;
        DrawCircleV((Vector2){x, y}, 1.2f + (float)(i % 3), cor);
    }
}

static int fase_visual(const Jogo *j)
{
    int f = (int)j->campanha.fases.fase_atual - FASE_1;
    return f < 0 ? 0 : (f > 3 ? 3 : f);
}

static Vector2 na_tela(const Interface *ui, Vector3 p)
{
    return GetWorldToScreenEx(p, ui->camera, LARGURA, ALTURA);
}

static void cena_abrir(Interface *ui, int fase, Vector3 luz)
{
    static const Color ceu[] = {{120, 170, 200, 255}, {30, 27, 38, 255}, {22, 19, 38, 255}, {40, 14, 10, 255}};
    visual_ativar(ui->visual);
    sprites_contorno_no_shader(visual_ativo());
    visual_cena_comecar(ceu[fase]);
    cenario_quadro(ui->camera, ui->tempo, fase, luz);
    sprite3d_tom(cenario_tom_bonecos(fase));
    BeginMode3D(ui->camera);
}

static void cena_fechar(Interface *ui, float foco, float forca)
{
    EndMode3D();
    visual_cena_terminar(ui->alvo, foco, forca);
}

/* ---------- Menu ---------- */

static void menu(Interface *ui)
{
    float a = ui->tempo * 0.12f;
    int fase = (int)(ui->tempo / 9) % 4;
    ui->camera = (Camera3D){{cosf(a) * 13, 6.5f, sinf(a) * 13}, {0, 1.4f, 0}, {0, 1, 0}, 45, CAMERA_PERSPECTIVE};
    cena_abrir(ui, fase, (Vector3){0, 5, 3});
    cena_arena(fase, ui->tempo);
    cena_sombra((Vector3){0, 0, 0}, 1.4f);
    cena_boneco(ui->camera, (Vector3){0, 0, 0}, 4.4f, false, MON_CHEFE, false, POSE_PARADO, ui->tempo, 255);
    for (int i = 0; i < CLASSE_TOTAL; ++i)
    {
        float ang = (float)i * (2 * PI / CLASSE_TOTAL) + ui->tempo * 0.2f;
        Vector3 p = {cosf(ang) * 4.8f, 0, sinf(ang) * 4.8f};
        cena_sombra(p, 0.45f);
        cena_boneco(ui->camera, p, ALTURA_HEROI, true, i, false, POSE_PARADO, ui->tempo, 255);
    }
    cena_bonecos_desenhar(ui->camera);
    cena_fechar(ui, 0.55f, 0.85f);

    DrawRectangleGradientH(0, 0, 860, ALTURA, (Color){11, 13, 24, 245}, (Color){11, 13, 24, 0});
    DrawRectangleGradientV(0, ALTURA - 180, LARGURA, 180, (Color){11, 13, 24, 0}, (Color){11, 13, 24, 230});
    txt("RPG DE BATALHA", 70, 84, 58, claro);
    txt("POR TURNOS", 70, 148, 58, dourado);
    float w = 130 + sinf(ui->tempo * 2) * 30;
    DrawRectangleRounded((Rectangle){74, 226, w, 5}, 1, 6, ciano);
    DrawRectangleRounded((Rectangle){74 + w + 8, 226, 44, 5}, 1, 6, dourado);
    txt("Grupo 3 · Algoritmos · UniSantos", 74, 244, 20, suave);

    const char *nomes[] = {
        "Nova aventura", "Continuar", "Carregar jogo", "Histórico", "Configurações", "Sair"
    };
    const int acoes[] = {
        NOVA, CONTINUAR, ABRIR_CARREGAR, ABRIR_HISTORICO, ABRIR_CONFIG, SAIR
    };
#ifdef PLATFORM_WEB
    const int total = 5;
#else
    const int total = 6;
#endif
    for (int i = 0; i < total; ++i)
        botao(ui, caixa(72, 300 + i * 66, 340, 52), nomes[i],
              i != 1 || ui->jogo.equipe.quantidade > 0 || save_existe(SAVE_ARQUIVO),
              i == 0, acoes[i]);
    txt("Mouse, ou Tab / setas + Enter", 74, 752, 16, suave);
}

static int escolhido(const Equipe *equipe, ClassePersonagem classe)
{
    for (int i = 0; i < equipe->quantidade; ++i)
        if (equipe->membros[i].classe == classe)
            return 1;
    return 0;
}

static const char *efeito_nome(int tipo)
{
    switch (tipo)
    {
    case VENENO: return "Veneno";
    case QUEIMADURA: return "Queimadura";
    case REGENERACAO: return "Regeneração";
    case FORTALECIMENTO: return "Fortalecimento";
    case ENFRAQUECIMENTO: return "Enfraquecimento";
    case ATORDOAMENTO: return "Atordoamento";
    default: return "Sem efeito";
    }
}

static const char *habilidade_tipo(TipoHabilidade tipo)
{
    switch (tipo)
    {
    case HAB_DANO_FISICO: return "Dano físico";
    case HAB_DANO_MAGICO: return "Dano mágico";
    case HAB_CURA: return "Cura";
    case HAB_BUFF: return "Apoio";
    case HAB_DEBUFF: return "Enfraquecimento";
    default: return "Habilidade";
    }
}

static void resumo_habilidade(const Habilidade *h, int x, int y, int largura)
{
    char linha[200];
    snprintf(linha, sizeof(linha), "%s · %d MP · %s", habilidade_tipo(h->tipo), h->custo_mp,
             h->alvo_em_area ? "área" : "alvo único");
    size_t n = strlen(linha);
    if (h->poder > 0)
        n += (size_t)snprintf(linha + n, sizeof(linha) - n, " · poder %d", h->poder);
    if (h->poder > 0 && h->tipo != HAB_CURA)
        n += (size_t)snprintf(linha + n, sizeof(linha) - n, " · %s", elemento_nome(h->elemento));
    if (h->tipo_efeito != 0)
        snprintf(linha + n, sizeof(linha) - n, " · %s (%d t)", efeito_nome(h->tipo_efeito), h->duracao_efeito);
    txt_limite(linha, x, y, 15, largura, suave);
}

static void medidor(const char *nome, int valor, int max, int x, int y, Color cor)
{
    txt(nome, x, y, 16, suave);
    barra(x + 108, y + 5, 150, valor, max, cor);
    txt(TextFormat("%d", valor), x + 268, y, 16, claro);
}

static void selecao(Interface *ui)
{
    Equipe *equipe = &ui->jogo.equipe;
    fundo_animado(ui);
    titulo("Formação da equipe", "Escolha cinco personagens e a dificuldade.");
    for (int i = CLASSE_TANK; i <= CLASSE_ASSASSINO; ++i)
    {
        ClassePersonagem classe = (ClassePersonagem)i;
        Rectangle r = caixa(40 + (i % 3) * 212, 130 + (i / 3) * 226, 200, 214);
        int foco;
        int mouse = interacao(ui, r, 1, CLASSE_0 + i, &foco);
        int presente = escolhido(equipe, classe);
        quadro(r, presente ? (Color){28, 52, 70, 240} : (mouse ? painel_claro : painel));
        if (foco || ui->classe == i)
            borda(r, 2.5f, dourado);
        else if (presente)
            borda(r, 2, ciano);
        sprite_heroi((Classe)i, r.x + r.width / 2, r.y + 146, 5, ui->tempo, false);
        txt_centro(personagem_nome_classe(classe), (Rectangle){r.x, r.y + 156, r.width, 24}, 22, claro);
        txt_centro(classe_nome(classe), (Rectangle){r.x, r.y + 183, r.width, 18}, 15, suave);
        if (presente)
        {
            DrawCircleV((Vector2){r.x + r.width - 20, r.y + 20}, 13, ciano);
            DrawLineEx((Vector2){r.x + r.width - 26, r.y + 20}, (Vector2){r.x + r.width - 21, r.y + 25}, 3, fundo);
            DrawLineEx((Vector2){r.x + r.width - 21, r.y + 25}, (Vector2){r.x + r.width - 13, r.y + 15}, 3, fundo);
        }
    }

    ClassePersonagem classe = (ClassePersonagem)ui->classe;
    Atributos a = classe_atributos_base(classe);
    quadro(caixa(690, 130, 550, 440), painel);
    sprite_heroi((Classe)classe, 1130, 312, 6.5f, ui->tempo, true);
    txt(personagem_nome_classe(classe), 714, 146, 30, claro);
    txt(classe_nome(classe), 714, 182, 18, dourado);
    const int valores[] = {a.hp_max, a.mp_max, a.ataque, a.defesa, a.velocidade, a.inteligencia};
    const int maximos[] = {160, 130, 25, 25, 25, 25};
    const Color cores[] = {verde, azul, vermelho, dourado, ciano, {190, 130, 255, 255}};
    for (int i = 0; i < 6; ++i)
        medidor(atributos_nomes[i], valores[i], maximos[i], 714, 214 + i * 23, cores[i]);

    Habilidade habilidades[MAX_HABILIDADES];
    int total = classe_habilidades_iniciais(classe, habilidades, MAX_HABILIDADES);
    for (int i = 0; i < total; ++i)
    {
        const Habilidade *h = &habilidades[i];
        int y = 360 + 42 * i;
        txt(acentuar(h->nome), 714, y, 18, claro);
        if (h->nivel_minimo > 1)
            txt(TextFormat("libera no nível %d", h->nivel_minimo), 724 + medir(acentuar(h->nome), 18), y + 2, 15, dourado);
        resumo_habilidade(h, 714, y + 20, 510);
    }

    txt("Dificuldade", 40, 590, 18, suave);
    const char *curtos[] = {"Estagiário", "Júnior", "Pleno", "Sênior", "Sexta-feira"};
    for (int i = 0; i < DIF_TOTAL; ++i)
        botao(ui, caixa(40 + i * 128, 616, 120, 38), curtos[i], 1, ui->jogo.dificuldade == i, DIFICULDADE_0 + i);
    txt(dificuldade(ui->jogo.dificuldade)->descricao, 42, 664, 16, suave);

    int presente = escolhido(equipe, classe);
    botao(ui, caixa(690, 584, 550, 46), presente ? "Retirar da equipe" : "Adicionar à equipe",
          presente || equipe->quantidade < MAX_EQUIPE, 0, TROCAR_CLASSE);
    botao(ui, caixa(40, 710, 170, 50), "Voltar", 1, 0, VOLTAR);
    txt(TextFormat("Equipe %d/%d", equipe->quantidade, MAX_EQUIPE), 702, 660, 24,
        equipe->quantidade == MAX_EQUIPE ? verde : suave);
    botao(ui, caixa(840, 704, 400, 58), "Confirmar equipe", equipe->quantidade == MAX_EQUIPE, 1, FORMAR);
}

/* ---------- Acampamento ---------- */

static void lapide(Vector3 p)
{
    DrawCube((Vector3){p.x, 0.45f, p.z}, 0.6f, 0.9f, 0.2f, (Color){120, 120, 130, 255});
    DrawCube((Vector3){p.x, 0.62f, p.z + 0.11f}, 0.4f, 0.08f, 0.02f, (Color){60, 60, 70, 255});
}

static void acampamento(Interface *ui)
{
    const Campanha *c = &ui->jogo.campanha;
    int final = campanha_concluida(c);
    ui->camera = (Camera3D){{sinf(ui->tempo * 0.15f) * 1.2f, 5.0f, 11.5f}, {0, 0.6f, 0}, {0, 1, 0}, 45, CAMERA_PERSPECTIVE};
    cena_abrir(ui, 2, (Vector3){0, 1.6f, 0.4f});
    cena_arena(2, ui->tempo);
    cena_fogueira((Vector3){0, 0, 0.2f}, ui->tempo);
    static const Vector3 lugar[MAX_EQUIPE] = {{-4.6f, 0, 0.6f}, {-2.5f, 0, -1.2f}, {0, 0, -2.2f}, {2.5f, 0, -1.2f}, {4.6f, 0, 0.6f}};
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
    {
        if (!combatente_esta_vivo(&ui->jogo.equipe.membros[i]))
        {
            lapide(lugar[i]);
            continue;
        }
        cena_sombra(lugar[i], 0.45f);
        cena_boneco(ui->camera, lugar[i], ALTURA_HEROI, true, ui->jogo.equipe.membros[i].classe, i > 2, POSE_PARADO, ui->tempo + (float)i, 255);
    }
    cena_bonecos_desenhar(ui->camera);
    cena_fechar(ui, 0.5f, 0.6f);
    DrawRectangleGradientV(0, 0, LARGURA, 240, (Color){8, 10, 20, 240}, (Color){8, 10, 20, 0});
    DrawRectangleGradientV(0, 480, LARGURA, 320, (Color){8, 10, 20, 0}, (Color){8, 10, 20, 245});

    titulo("Acampamento", final ? "O Chefe foi derrotado. Campanha concluída!" : "Vida e mana não voltam sozinhas: use poções no Inventário antes de partir.");
    txt(TextFormat("Dificuldade: %s", dificuldade(ui->jogo.dificuldade)->nome), 900, 36, 18, suave);
    txt("Tentativas", 900, 66, 18, suave);
    for (int i = 0; i < MAX_TENTATIVAS; ++i)
        DrawCircle(1010 + i * 24, 76, 8, i < c->tentativas_restantes ? vermelho : (Color){60, 46, 54, 255});

    for (int i = FASE_1; i <= FASE_BOSS; ++i)
    {
        Rectangle r = caixa(40 + (i - FASE_1) * 304, 122, 288, 62);
        int vencida = i <= c->fases.fases_concluidas;
        int atual = !final && i == (int)c->fases.fase_atual;
        quadro(r, atual ? painel_claro : painel);
        if (atual)
            borda(r, 2, dourado);
        txt(TextFormat("%d. %s", i, jogo_nome_fase((TipoFase)i)), (int)r.x + 14, (int)r.y + 9, 19, vencida || atual ? claro : suave);
        txt(vencida ? "Concluída" : (atual ? "Próxima fase" : "Bloqueada"), (int)r.x + 14, (int)r.y + 35, 15,
            vencida ? verde : (atual ? dourado : suave));
    }

    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
    {
        const Combatente *m = &ui->jogo.equipe.membros[i];
        Rectangle r = caixa(40 + i * 242, 562, 232, 102);
        quadro(r, painel);
        retrato(m, (int)r.x + 10, (int)r.y + 14, 74, 0);
        txt(m->nome, (int)r.x + 96, (int)r.y + 10, 20, claro);
        txt(combatente_esta_vivo(m) ? TextFormat("%s · Nv. %d", classe_nome(m->classe), m->nivel) : "Caído", (int)r.x + 96, (int)r.y + 35, 15,
            combatente_esta_vivo(m) ? dourado : vermelho);
        barra((int)r.x + 96, (int)r.y + 62, 122, m->atributos.hp, combatente_hp_max(m), cor_vida(m->atributos.hp, combatente_hp_max(m)));
        barra((int)r.x + 96, (int)r.y + 78, 122, m->atributos.mp, combatente_mp_max(m), azul);
    }
    int pontos = ui->jogo.equipe.pontos_atributo;
    botao(ui, caixa(40, 698, 120, 56), "Menu", 1, 0, VOLTAR);
    botao(ui, caixa(170, 698, 170, 56), "Inventário", 1, 0, ABRIR_INVENTARIO);
    botao(ui, caixa(350, 698, 210, 56), pontos > 0 ? TextFormat("Evolução (+%d)", pontos) : "Evolução", 1, 0, ABRIR_EVOLUCAO);
    botao(ui, caixa(570, 698, 150, 56), "Histórico", 1, 0, ABRIR_HISTORICO);
    botao(ui, caixa(730, 698, 130, 56), "Salvar", 1, 0, ABRIR_SALVAR);
    botao(ui, caixa(884, 692, 356, 66), final ? "Campanha concluída" : "Partir para a fase", !final, 1, ABRIR_MAPA);
}

/* ---------- Mapa ---------- */

static Rectangle dpad_botao(int d)   /* cima, baixo, esquerda, direita */
{
    static const int dx[] = {0, 0, -1, 1}, dy[] = {-1, 1, 0, 0};
    return caixa(130 + dx[d] * 66 - 31, ALTURA - 130 + dy[d] * 66 - 31, 62, 62);
}

static void direcao_mapa(Interface *ui, float *dx, float *dy)
{
    *dx = (float)(IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (float)(IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A));
    *dy = (float)(IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) - (float)(IsKeyDown(KEY_UP) || IsKeyDown(KEY_W));
#ifdef PLATFORM_WEB
    ui->dpad = 1;
#endif
    if (GetTouchPointCount() > 0)
        ui->dpad = 1;
    if (!ui->dpad || !IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        return;
    for (int d = 0; d < 4; ++d)
        if (CheckCollisionPointRec(ui->mouse, dpad_botao(d)))
        {
            *dx += (float)(d == 3) - (float)(d == 2);
            *dy += (float)(d == 1) - (float)(d == 0);
        }
}

static void quadro_3d(const Interface *ui, int x, int y, int fase)
{
    char t = ui->mapa.quadros[y][x];
    Vector3 p = {(float)x * QUADRO, 0, (float)y * QUADRO};
    if (t == '~')
    {
        cenario_agua(p, QUADRO, QUADRO, fase == 3);
        return;
    }
    if (t == '#' && fase != 0 && fase != 2)
    {
        cenario_parede(p, QUADRO, fase == 3 ? 1.3f : 1.6f);
        return;
    }
    cenario_chao(p, QUADRO, QUADRO);
    if (t == '#')
        cenario_arvore(p, ui->tempo);
    else if (t == ',')
        cenario_pedras(p, x * 31 + y * 17);
    else if ((x * 7 + y * 13) % 6 == 0)
        cenario_enfeite((Vector3){p.x + 0.55f, 0, p.z - 0.5f}, x * 53 + y * 29, ui->tempo);
}

static void mapa(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Mapa *m = &ui->mapa;
    int fase = fase_visual(j);
    Vector3 lider = {m->x * QUADRO, 0, m->y * QUADRO};
    float olhar = fminf(fmaxf(lider.x, 9.5f), MAPA_LARGURA * QUADRO - 11.5f);
    ui->camera = (Camera3D){{olhar, 12.5f, lider.z + 9.5f}, {olhar, 0.8f, lider.z}, {0, 1, 0}, 45, CAMERA_PERSPECTIVE};
    cena_abrir(ui, fase, (Vector3){lider.x, 2.6f, lider.z + 0.8f});
    cenario_fundo((Vector3){MAPA_LARGURA * QUADRO / 2, 0, MAPA_ALTURA * QUADRO / 2}, MAPA_LARGURA * QUADRO + 60, MAPA_ALTURA * QUADRO + 60);
    for (int y = 0; y < MAPA_ALTURA; ++y)
        for (int x = 0; x < MAPA_LARGURA; ++x)
            quadro_3d(ui, x, y, fase);

    Inimigo bando[MAX_INIMIGOS];
    int total = inimigos_gerar_fase(j->campanha.fases.fase_atual, bando);
    for (int i = 0; i < total; ++i)
    {
        int tipo = tipo_monstro(inimigo_nome_tipo(bando[i].tipo));
        float ang = (float)i * 2 * PI / (float)total, raio = tipo == MON_CHEFE ? 0 : 1.5f;
        Vector3 p = {m->inimigo_x * QUADRO + cosf(ang) * raio, 0, m->inimigo_y * QUADRO + sinf(ang) * raio * 0.8f};
        cena_sombra(p, tipo == MON_CHEFE ? 0.9f : 0.5f);
        cena_boneco(ui->camera, p, cena_altura_monstro(tipo) * 0.9f, false, tipo, false, POSE_PARADO, ui->tempo + (float)i * 0.3f, 255);
    }
    int vivos = 0;
    for (int n = 0; n < j->equipe.quantidade; ++n)
    {
        if (!combatente_esta_vivo(&j->equipe.membros[n]))
            continue;
        int i = vivos++, k = i * 13;
        Vector3 p = {m->rastro_x[k] * QUADRO, 0, m->rastro_y[k] * QUADRO};
        if (i == 0)
            p = lider;
        cena_sombra(p, 0.42f);
        cena_boneco(ui->camera, p, ALTURA_HEROI * 0.9f, true, j->equipe.membros[n].classe, m->esquerda,
                    m->andando ? POSE_ANDAR : POSE_PARADO, ui->tempo + (float)i * 0.2f, 255);
    }
    cenario_ambiente(lider, 9, ui->tempo);
    cena_bonecos_desenhar(ui->camera);
    cena_fechar(ui, 0.52f, 0.7f);

    Vector2 s = na_tela(ui, (Vector3){m->inimigo_x * QUADRO, 3.6f, m->inimigo_y * QUADRO});
    txt_cena(m->perseguindo ? "!" : TextFormat("x%d", total), (int)s.x, (int)s.y, m->perseguindo ? 44 : 22,
             m->perseguindo ? vermelho : claro);

    DrawRectangleGradientV(0, 0, LARGURA, 120, (Color){8, 10, 20, 230}, (Color){8, 10, 20, 0});
    titulo(jogo_nome_fase(j->campanha.fases.fase_atual), "WASD ou setas para andar. Encoste no bando inimigo para lutar.");
    botao(ui, caixa(1080, 28, 160, 46), "Acampamento", 1, 0, VOLTAR);

    const int q = 8, mx = LARGURA - MAPA_LARGURA * q - 40, my = ALTURA - MAPA_ALTURA * q - 36;
    quadro(caixa(mx - 8, my - 8, MAPA_LARGURA * q + 16, MAPA_ALTURA * q + 16), painel);
    for (int y = 0; y < MAPA_ALTURA; ++y)
        for (int x = 0; x < MAPA_LARGURA; ++x)
        {
            char t = m->quadros[y][x];
            DrawRectangle(mx + x * q, my + y * q, q - 1, q - 1, t == '#' ? (Color){52, 60, 88, 255} :
                          (t == '~' ? (fase == 3 ? (Color){220, 96, 40, 255} : (Color){50, 100, 190, 255}) : (Color){92, 102, 128, 255}));
        }
    DrawCircle(mx + (int)((m->inimigo_x + 0.5f) * q), my + (int)((m->inimigo_y + 0.5f) * q), 6, vermelho);
    DrawCircle(mx + (int)((m->x + 0.5f) * q), my + (int)((m->y + 0.5f) * q), 5, dourado);

    for (int d = 0; ui->dpad && d < 4; ++d)
    {
        static const float gira[] = {270, 90, 180, 0};
        Rectangle r = dpad_botao(d);
        int apertado = IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(ui->mouse, r);
        quadro(r, apertado ? painel_claro : painel);
        DrawPoly((Vector2){r.x + r.width / 2, r.y + r.height / 2}, 3, 15, gira[d], apertado ? dourado : claro);
    }
}

/* ---------- Batalha ---------- */

static Combatente *buscar_alvo(Jogo *j, int id)
{
    if (id > 0 && id <= j->equipe.quantidade)
        return &j->equipe.membros[id - 1];
    int i = id - MAX_EQUIPE - 1;
    if (i >= 0 && i < j->batalha.qtd_inimigos)
        return &j->batalha.inimigos[i];
    return NULL;
}

static int pode_escolher_habilidade(Interface *ui, int indice)
{
    Jogo *j = &ui->jogo;
    Combatente *c = j->atual;
    if (c == NULL || indice < 0 || indice >= c->qtd_habilidades)
        return 0;
    if (c->habilidades[indice].alvo_em_area)
        return batalha_pode_usar_habilidade(&j->batalha, c, indice, NULL);
    for (int i = 0; i < j->equipe.quantidade; ++i)
        if (batalha_pode_usar_habilidade(&j->batalha, c, indice, &j->equipe.membros[i]))
            return 1;
    for (int i = 0; i < j->batalha.qtd_inimigos; ++i)
        if (batalha_pode_usar_habilidade(&j->batalha, c, indice, &j->batalha.inimigos[i]))
            return 1;
    return 0;
}

static Vector3 lugar_batalha(const Interface *ui, const Combatente *c)
{
    const Jogo *j = &ui->jogo;
    Vector3 p;
    if (c->time == TIME_ALIADO)
    {
        int i = c->id - 1;
        p = (Vector3){(i % 2 ? 5.9f : 3.1f) + (float)i * 0.2f, 0, -3.4f + (float)i * 1.6f};
    }
    else
    {
        int i = c->id - MAX_EQUIPE - 1, n = j->batalha.qtd_inimigos;
        float passo = n > 1 ? 6.6f / (float)(n - 1) : 0;
        p = (Vector3){-(i % 2 ? 6.9f : 2.9f) - (float)i * 0.12f, 0, -3.5f + (float)i * passo};
        if (c->classe == CLASSE_BOSS)
            p = (Vector3){-5.8f, 0, -1.4f};
        else if (j->batalha.inimigos[n - 1].classe == CLASSE_BOSS)
            p = (Vector3){-2.6f - (float)(i == 2) * 1.2f, 0, -3.6f + (float)i * 2.7f};
    }
    float k = ui->anim[c->id].atacando;
    if (k > 0)
        p.x += sinf(k * PI) * (c->time == TIME_ALIADO ? -1.2f : 1.2f);
    return p;
}

static void flutuar(Interface *ui, const Combatente *c, const char *texto, Color cor, float espera)
{
    if (ui->total_flutuantes >= MAX_FLUTUANTES)
        return;
    Vector3 p = lugar_batalha(ui, c);
    int repetidos = 0;
    for (int i = 0; i < ui->total_flutuantes; ++i)
        if (fabsf(ui->flutuantes[i].pos.x - p.x) < 0.8f && fabsf(ui->flutuantes[i].pos.z - p.z) < 0.1f)
            ++repetidos;
    p.y = altura_de(c) + 0.2f + (float)repetidos * 0.45f;
    Flutuante *f = &ui->flutuantes[ui->total_flutuantes++];
    *f = (Flutuante){.pos = p, .vida = 1.2f, .espera = espera, .cor = cor};
    snprintf(f->texto, sizeof(f->texto), "%s", texto);
}

static int elemento_de(const NoLog *n, const Combatente *ator)
{
    if (ator == NULL)
        return ELEM_FISICO;
    for (int i = 0; i < ator->qtd_habilidades; ++i)
        if (strcmp(ator->habilidades[i].nome, n->descricao) == 0)
            return ator->habilidades[i].elemento;
    return elemento_ataque(ator);
}

static int forma_de(const Combatente *ator, int elemento)
{
    if (ator->time == TIME_INIMIGO)
    {
        if (elemento == ELEM_FOGO)
            return FORMA_BOLA_FOGO;
        return tipo_monstro(ator->nome) == MON_MAGO_SOMBRIO ? FORMA_ORBE : FORMA_GOLPE;
    }
    switch (ator->classe)
    {
    case CLASSE_ARQUEIRO: return FORMA_FLECHA;
    case CLASSE_HEALER: return FORMA_LUZ;
    case CLASSE_MAGO: return elemento == ELEM_FOGO ? FORMA_BOLA_FOGO : (elemento == ELEM_GELO ? FORMA_ESTILHACO : FORMA_ORBE);
    default: return FORMA_GOLPE;
    }
}

static TipoArma som_de(const Combatente *ator)
{
    if (ator->time == TIME_ALIADO)
        switch (ator->classe)
        {
        case CLASSE_TANK: return ARMA_ESCUDO;
        case CLASSE_HEALER: return ARMA_CAJADO;
        case CLASSE_ARQUEIRO: return ARMA_ARCO;
        case CLASSE_MAGO: return ARMA_CETRO;
        case CLASSE_ASSASSINO: return ARMA_ADAGA;
        default: return ARMA_ESPADA;
        }
    switch (tipo_monstro(ator->nome))
    {
    case MON_GOBLIN: return ARMA_ADAGA;
    case MON_ORC: return ARMA_ESCUDO;
    case MON_LOBISOMEM: return ARMA_GARRA;
    case MON_MAGO_SOMBRIO: return ARMA_CAJADO;
    case MON_CHEFE: return ARMA_RUGIDO;
    default: return ARMA_ESPADA;
    }
}

/* Transforma um acontecimento do histórico da batalha em animação, número e som. */
static void animar_evento(Interface *ui, const NoLog *n)
{
    Combatente *ator = buscar_alvo(&ui->jogo, n->ator_id);
    Combatente *alvo = buscar_alvo(&ui->jogo, n->alvo_id);
    int elemento = elemento_de(n, ator);
    Vector3 meio = {0, 0, 0};
    if (alvo != NULL)
    {
        meio = lugar_batalha(ui, alvo);
        meio.y = altura_de(alvo) * 0.55f;
    }
    if (ator != NULL && n->tipo != LOG_EFEITO_APLICADO && n->descricao[0] != '\0' &&
        (n->tipo == LOG_ATAQUE || n->tipo == LOG_CURA || n->tipo == LOG_OUTRO))
        ui->anim[ator->id].atacando = 1;

    switch (n->tipo)
    {
    case LOG_ATAQUE:
    {
        if (ator == NULL || alvo == NULL)
            break;
        int critico = strstr(n->descricao, "crítico") != NULL;
        int forma = forma_de(ator, elemento);
        Vector3 de = lugar_batalha(ui, ator);
        de.y = altura_de(ator) * 0.6f;
        float espera = cena_ataque(de, meio, forma, elemento, critico);
        som_arma(som_de(ator));
        if (elemento != ELEM_FISICO)
            som_lancar(elemento);
        if (critico)
            som_tocar(SOM_CRITICO);
        if (n->valor > 0)
        {
            ui->anim[alvo->id].ferido = 1;
            flutuar(ui, alvo, TextFormat(critico ? "-%d CRÍTICO!" : "-%d", n->valor), critico ? dourado : vermelho, espera);
        }
        break;
    }
    case LOG_DANO:
        if (alvo != NULL)
        {
            int veneno = strstr(n->descricao, "Venen") || strstr(n->descricao, "Toxic") || strstr(n->descricao, "Tóxic");
            cena_explosao(meio, veneno ? ELEM_VENENO : ELEM_FOGO);
            som_acertar(veneno ? ELEM_VENENO : ELEM_FOGO);
            ui->anim[alvo->id].ferido = 1;
            flutuar(ui, alvo, TextFormat("-%d", n->valor), veneno ? (Color){140, 224, 90, 255} : (Color){255, 150, 60, 255}, 0);
        }
        break;
    case LOG_CURA:
    case LOG_USO_ITEM:
        if (alvo != NULL)
        {
            cena_brilho(lugar_batalha(ui, alvo), verde);
            som_tocar(SOM_CURA);
            if (n->valor > 0)
                flutuar(ui, alvo, TextFormat("+%d", n->valor), verde, 0);
        }
        break;
    case LOG_ESQUIVA:
        if (ator != NULL)
        {
            som_tocar(SOM_ESQUIVA);
            flutuar(ui, ator, strcmp(n->descricao, "Evitou o golpe") == 0 ? "Esquivou!" : "Vai esquivar", claro, 0);
        }
        break;
    case LOG_DEFESA:
        if (ator != NULL)
            flutuar(ui, ator, "Defendendo", azul, 0);
        break;
    case LOG_EFEITO_APLICADO:
        if (alvo != NULL && alvo->efeitos.topo != NULL)
        {
            som_tocar(SOM_MAGIA);
            flutuar(ui, alvo, efeito_nome(alvo->efeitos.topo->tipo), (Color){204, 164, 255, 255}, 0.4f);
        }
        break;
    case LOG_PASSAGEM_RODADA:
        if (ator != NULL)
            flutuar(ui, ator, "Atordoado", dourado, 0);
        break;
    case LOG_OUTRO:
        if (alvo != NULL && strcmp(n->descricao, "Golpe na fraqueza") == 0)
            flutuar(ui, alvo, "FRAQUEZA!", ciano, 0.3f);
        else if (alvo != NULL && strcmp(n->descricao, "Resistiu ao golpe") == 0)
            flutuar(ui, alvo, "Resistiu", suave, 0.3f);
        break;
    case LOG_DERROTA:
        if (alvo != NULL)
            ui->anim[alvo->id].caindo = 1;
        break;
    default:
        break;
    }
}

static void preparar_animacoes(Interface *ui)
{
    memset(ui->anim, 0, sizeof(ui->anim));
    ui->total_flutuantes = 0;
    cena_efeitos_limpar();
    ui->log_visto = ui->jogo.batalha.historico.quantidade;
    for (int id = 1; id < MAX_COMBATENTES; ++id)
    {
        const Combatente *c = buscar_alvo(&ui->jogo, id);
        ui->anim[id].vida_suave = c != NULL ? (float)c->atributos.hp : 0;
    }
}

static void baixar(float *valor, float quanto)
{
    *valor = *valor > quanto ? *valor - quanto : 0;
}

static void atualizar_animacoes(Interface *ui, float dt)
{
    for (const NoLog *n = ui->jogo.batalha.historico.inicio; n != NULL; n = n->prox)
        if (n->sequencia > ui->log_visto)
        {
            ui->log_visto = n->sequencia;
            animar_evento(ui, n);
        }
    for (int id = 1; id < MAX_COMBATENTES; ++id)
    {
        Animacao *a = &ui->anim[id];
        const Combatente *c = buscar_alvo(&ui->jogo, id);
        baixar(&a->atacando, dt / 0.4f);
        baixar(&a->ferido, dt / 0.35f);
        baixar(&a->caindo, dt / 0.8f);
        if (c != NULL)
        {
            float k = dt * 5;
            a->vida_suave += ((float)c->atributos.hp - a->vida_suave) * (k > 1 ? 1 : k);
        }
    }
    cena_efeitos_atualizar(dt);
    for (int i = 0; i < ui->total_flutuantes; ++i)
    {
        Flutuante *f = &ui->flutuantes[i];
        if (f->espera > 0)
        {
            f->espera -= dt;
            continue;
        }
        f->vida -= dt;
        f->pos.y += dt * 0.8f;
        if (f->vida <= 0)
            ui->flutuantes[i--] = ui->flutuantes[--ui->total_flutuantes];
    }
}

static int alvo_permitido(Interface *ui, const Combatente *c)
{
    Jogo *j = &ui->jogo;
    if (!j->turno_aliado || !combatente_esta_vivo(c))
        return 0;
    if (ui->selecao == ATAQUE)
        return c->time == TIME_INIMIGO;
    return ui->selecao == HABILIDADE && batalha_pode_usar_habilidade(&j->batalha, j->atual, ui->habilidade, c);
}

static Rectangle area_combatente(const Interface *ui, const Combatente *c)
{
    Vector3 p = lugar_batalha(ui, c);
    Vector2 pe = na_tela(ui, p);
    Vector2 topo = na_tela(ui, (Vector3){p.x, altura_de(c), p.z});
    float h = pe.y - topo.y;
    float w = h * (c->classe == CLASSE_BOSS ? 0.8f : 0.66f);
    return (Rectangle){pe.x - w / 2, topo.y, w, h};
}

static void combatente_3d(Interface *ui, Combatente *c)
{
    Vector3 p = lugar_batalha(ui, c);
    const Animacao *a = &ui->anim[c->id];
    int aliado = c->time == TIME_ALIADO;
    int tipo = aliado ? (int)c->classe : tipo_monstro(c->nome);
    if (!combatente_esta_vivo(c))
    {
        if (a->caindo > 0)
            cena_boneco(ui->camera, (Vector3){p.x, (a->caindo - 1) * 0.4f, p.z}, altura_de(c), aliado, tipo, aliado,
                        POSE_DANO, 0.2f, (unsigned char)(255 * a->caindo));
        else if (aliado)
            lapide(p);
        return;
    }
    float raio = c->classe == CLASSE_BOSS ? 1.2f : 0.55f;
    cena_sombra(p, raio);
    if (c == ui->jogo.atual)
        for (int k = 0; k < 3; ++k)
            DrawCircle3D((Vector3){p.x, 0.06f, p.z}, raio + 0.22f + sinf(ui->tempo * 6) * 0.06f + (float)k * 0.03f,
                         (Vector3){1, 0, 0}, 90, dourado);
    if (alvo_permitido(ui, c))
        for (int k = 0; k < 2; ++k)
            DrawCircle3D((Vector3){p.x, 0.05f, p.z}, raio + 0.08f + (float)k * 0.03f, (Vector3){1, 0, 0}, 90, aliado ? verde : vermelho);
    Pose pose = POSE_PARADO;
    float t = ui->tempo + (float)c->id * 0.37f;
    if (a->atacando > 0)
    {
        pose = POSE_ATACAR;
        t = 1 - a->atacando;
    }
    if (a->ferido > 0)
    {
        pose = POSE_DANO;
        t = 1 - a->ferido;
    }
    cena_boneco(ui->camera, p, altura_de(c), aliado, tipo, aliado, pose, t, 255);
}

static Color efeito_cor(int tipo)
{
    switch (tipo)
    {
    case VENENO: return (Color){120, 210, 80, 255};
    case QUEIMADURA: return (Color){255, 140, 50, 255};
    case REGENERACAO: return verde;
    case FORTALECIMENTO: return azul;
    case ENFRAQUECIMENTO: return (Color){180, 110, 230, 255};
    default: return dourado;
    }
}

/* "Fogo, Veneno": elementos que o teste aceita para o inimigo. */
static const char *elementos_de(const Combatente *c, int (*teste)(const Combatente *, int), char *lista, size_t tamanho)
{
    lista[0] = '\0';
    for (int e = 0; e < ELEM_TOTAL; ++e)
        if (teste(c, e))
            snprintf(lista + strlen(lista), tamanho - strlen(lista), "%s%s", lista[0] ? ", " : "", elemento_nome(e));
    return lista;
}

/* Elemento do golpe que o jogador está mirando, ou -1. */
static int elemento_mirado(const Interface *ui)
{
    const Combatente *a = ui->jogo.atual;
    if (!ui->jogo.turno_aliado || a == NULL || ui->selecao == LIVRE)
        return -1;
    if (ui->selecao == ATAQUE)
        return elemento_ataque(a);
    const Habilidade *h = &a->habilidades[ui->habilidade];
    return h->tipo == HAB_DANO_FISICO || h->tipo == HAB_DANO_MAGICO ? h->elemento : -1;
}

static void rotulo(Interface *ui, Combatente *c)
{
    if (!combatente_esta_vivo(c))
        return;
    Rectangle r = area_combatente(ui, c);
    int cx = (int)(r.x + r.width / 2), y = (int)r.y - 12;
    char nome[MAX_NOME_PERSONAGEM];
    snprintf(nome, sizeof(nome), "%s", c->nome);
    char *nivel = strstr(nome, " Nv.");
    if (nivel != NULL)
    {
        char *numero = strchr(nivel, '#');
        if (numero != NULL)
            memmove(nivel + 1, numero + 1, strlen(numero));
        else
            *nivel = '\0';
    }
    int mirado = elemento_mirado(ui);
    if (mirado >= 0 && elemento_fraco(c, mirado))
        txt_cena("FRACO x1,5", cx, y - 40, 17, ciano);
    else if (mirado >= 0 && elemento_resiste(c, mirado))
        txt_cena("RESISTE x0,5", cx, y - 40, 15, suave);
    txt_cena(nome, cx, y - 20, 16, c->time == TIME_ALIADO ? claro : (Color){255, 186, 186, 255});
    float w = c->classe == CLASSE_BOSS ? 150 : 78;
    barra_alta((float)cx - w / 2, (float)y, w, 9, ui->anim[c->id].vida_suave, combatente_hp_max(c),
               c->time == TIME_ALIADO ? cor_vida(c->atributos.hp, combatente_hp_max(c)) : vermelho);
    int k = 0;
    for (const Efeito *e = c->efeitos.topo; e != NULL && k < 4; e = e->prox, ++k)
    {
        DrawCircle(cx - 30 + k * 20, y + 20, 8, (Color){10, 10, 18, 230});
        DrawCircle(cx - 30 + k * 20, y + 20, 6, efeito_cor(e->tipo));
    }
}

static void ficha(Interface *ui, Combatente *c)
{
    int linhas = 0;
    for (const Efeito *e = c->efeitos.topo; e != NULL && linhas < 5; e = e->prox)
        ++linhas;
    int postura = c->defendendo || c->esquivando;
    char fraco[80], resiste[80];
    elementos_de(c, elemento_fraco, fraco, sizeof(fraco));
    elementos_de(c, elemento_resiste, resiste, sizeof(resiste));
    int extras = (fraco[0] != '\0') + (resiste[0] != '\0');
    int x = (int)ui->mouse.x + 18, y = (int)ui->mouse.y - 20, h = 92 + (linhas + postura + extras) * 20;
    if (x + 290 > LARGURA)
        x = (int)ui->mouse.x - 306;
    if (y + h > 560)
        y = 560 - h;
    quadro(caixa(x, y, 288, h), (Color){12, 14, 26, 245});
    txt(c->nome, x + 14, y + 10, 18, dourado);
    txt(TextFormat("HP %d/%d     MP %d/%d", c->atributos.hp, combatente_hp_max(c), c->atributos.mp, combatente_mp_max(c)), x + 14, y + 36, 16, claro);
    txt(TextFormat("Ataque %d     Defesa %d", batalha_ataque_efetivo(c), batalha_defesa_efetiva(c)), x + 14, y + 60, 16, suave);
    y += 84;
    if (fraco[0] != '\0')
    {
        txt(TextFormat("Fraco contra: %s", fraco), x + 14, y, 15, ciano);
        y += 20;
    }
    if (resiste[0] != '\0')
    {
        txt(TextFormat("Resiste a: %s", resiste), x + 14, y, 15, vermelho);
        y += 20;
    }
    if (postura)
    {
        txt(c->defendendo ? "Postura defensiva" : "Esquiva preparada", x + 14, y, 15, azul);
        y += 20;
    }
    for (const Efeito *e = c->efeitos.topo; e != NULL && linhas-- > 0; e = e->prox, y += 20)
        txt(TextFormat("%s: %d turno(s)", efeito_nome(e->tipo), e->duracao), x + 14, y, 15, efeito_cor(e->tipo));
}

static void fila_turnos(Interface *ui)
{
    const Batalha *b = &ui->jogo.batalha;
    DrawRectangleGradientV(0, 0, LARGURA, 104, (Color){8, 10, 20, 235}, (Color){8, 10, 20, 0});
    int x = 24;
    if (ui->jogo.atual != NULL)
    {
        retrato(ui->jogo.atual, x, 12, 66, 1);
        x += 84;
    }
    for (const NoFila *no = b->ordem_turnos.inicio; no != NULL && x < 900; no = no->prox, x += 60)
        retrato(no->participante, x, 22, 50, 0);
}

static void painel_equipe(Interface *ui)
{
    quadro(caixa(16, 586, 372, 202), painel);
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
    {
        Combatente *c = &ui->jogo.equipe.membros[i];
        Rectangle r = caixa(22, 591 + i * 38, 360, 36);
        int permitido = alvo_permitido(ui, c), foco = 0;
        int mouse = permitido && interacao(ui, r, 1, ALVO_0 + c->id, &foco);
        if (permitido || c == ui->jogo.atual)
            DrawRectangleRounded(r, 0.3f, 6, mouse || foco ? (Color){60, 120, 84, 255} : (permitido ? (Color){38, 76, 56, 255} : (Color){255, 196, 92, 36}));
        int vivo = combatente_esta_vivo(c), y = (int)r.y;
        txt(c->nome, 34, y + 9, 18, !vivo ? suave : (c == ui->jogo.atual ? dourado : claro));
        if (!vivo)
        {
            txt("Derrotado", 130, y + 10, 16, vermelho);
            continue;
        }
        barra_alta(130, (float)y + 7, 120, 10, ui->anim[c->id].vida_suave, combatente_hp_max(c), cor_vida(c->atributos.hp, combatente_hp_max(c)));
        barra_alta(130, (float)y + 22, 120, 7, (float)c->atributos.mp, combatente_mp_max(c), azul);
        txt(TextFormat("%d/%d", c->atributos.hp, combatente_hp_max(c)), 260, y + 3, 15, claro);
        txt(TextFormat("%d MP", c->atributos.mp), 260, y + 19, 13, azul);
    }
}

static void painel_registro(const Interface *ui)
{
    quadro(caixa(892, 586, 372, 202), painel);
    const NoLog *n = ui->jogo.batalha.historico.fim;
    for (int i = 0; n != NULL && i < 8; ++i, n = n->anterior)
    {
        const char *ator = n->ator[0] ? n->ator : n->alvo;
        Color cor = n->desfeito ? (Color){92, 96, 116, 255} : (i == 0 ? claro : suave);
        txt_limite(n->valor > 0 ? TextFormat("%s: %s (%d)", ator, acentuar(n->descricao), n->valor)
                                : TextFormat("%s%s%s", ator, ator[0] ? ": " : "", acentuar(n->descricao)),
                   908, 598 + i * 23, 15, 342, cor);
    }
}

static void painel_acoes(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Batalha *b = &j->batalha;
    quadro(caixa(398, 586, 484, 202), painel);
    if (b->estado != BATALHA_EM_ANDAMENTO)
    {
        txt_centro(b->estado == BATALHA_VITORIA ? "Vitória!" : "Derrota...", caixa(398, 606, 484, 50), 40,
                   b->estado == BATALHA_VITORIA ? dourado : vermelho);
        botao(ui, caixa(430, 690, 420, 60), "Continuar", 1, 1, ENCERRAR_FASE);
        return;
    }
    int restantes = b->acoes_desfazer != NULL ? MAX_DESFAZER - b->acoes_desfazer->usos : 0;
    int ativo = j->turno_aliado;
    Combatente *c = j->atual;

    if (ativo && ui->tela == HABILIDADES)
    {
        for (int i = 0; i < c->qtd_habilidades; ++i)
        {
            const Habilidade *h = &c->habilidades[i];
            int pode = pode_escolher_habilidade(ui, i);
            char nome[90];
            if (!h->desbloqueada)
                snprintf(nome, sizeof(nome), "%s (nível %d)", acentuar(h->nome), h->nivel_minimo);
            else
                snprintf(nome, sizeof(nome), "%s · %d MP", acentuar(h->nome), h->custo_mp);
            Rectangle r = caixa(408 + (i % 2) * 234, 594 + (i / 2) * 50, 228, 44);
            botao(ui, r, nome, pode, 0, HABILIDADE_0 + i);
            if (CheckCollisionPointRec(ui->mouse, r))
                resumo_habilidade(h, 412, 754, 456);
        }
        botao(ui, caixa(642, 694, 228, 44), "Voltar", 1, 0, VOLTAR);
        return;
    }
    if (ui->selecao != LIVRE)
    {
        txt_centro("Escolha o alvo", caixa(398, 590, 484, 32), 24, dourado);
        txt_centro(ui->selecao == ATAQUE ? "Ataque básico" : acentuar(c != NULL ? c->habilidades[ui->habilidade].nome : ""),
                   caixa(398, 622, 484, 22), 17, suave);
        /* fraquezas de cada tipo de inimigo vivo */
        int vistos = 0, linha = 0;
        for (int i = 0; elemento_mirado(ui) >= 0 && i < j->batalha.qtd_inimigos; ++i)
        {
            const Combatente *e = &j->batalha.inimigos[i];
            int tipo = tipo_monstro(e->nome);
            if (!combatente_esta_vivo(e) || (vistos >> tipo) & 1)
                continue;
            vistos |= 1 << tipo;
            char fraco[80];
            txt_centro(TextFormat("%s: fraco contra %s", inimigo_nome_tipo((TipoInimigo)(INIM_GOBLIN + tipo)),
                                  elementos_de(e, elemento_fraco, fraco, sizeof(fraco))),
                       caixa(398, 648 + 19 * linha++, 484, 18), 16, ciano);
        }
        botao(ui, caixa(498, 734, 284, 44), "Cancelar", 1, 0, VOLTAR);
        return;
    }
    txt_centro(c == NULL ? "..." : (ativo ? TextFormat("Vez de %s", c->nome) : c->nome), caixa(398, 590, 484, 30), 20,
               ativo ? dourado : suave);
    botao(ui, caixa(408, 624, 150, 48), "Atacar", ativo, 1, PREPARAR_ATAQUE);
    botao(ui, caixa(565, 624, 150, 48), "Habilidades", ativo, 0, ABRIR_HABILIDADES);
    botao(ui, caixa(722, 624, 150, 48), "Itens", ativo, 0, ABRIR_INVENTARIO);
    botao(ui, caixa(408, 679, 228, 46), "Defender", ativo, 0, DEFENDER);
    botao(ui, caixa(644, 679, 228, 46), "Esquivar", ativo, 0, ESQUIVAR);
    botao(ui, caixa(408, 732, 464, 46), TextFormat("Desfazer última ação (%d na campanha)", restantes),
          desfazer_acoes_pode_usar(b->acoes_desfazer), 0, DESFAZER);
}

static void batalha(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Batalha *b = &j->batalha;
    int fase = fase_visual(j);
    static float foco;
    float alvo_foco = j->atual != NULL ? lugar_batalha(ui, j->atual).x * 0.14f : 0;
    foco += (alvo_foco - foco) * 0.05f;
    ui->camera = (Camera3D){{foco * 0.6f, 7.4f, 14.2f}, {foco, 0.1f, 0.6f}, {0, 1, 0}, 45, CAMERA_PERSPECTIVE};
    if (cena_tremor() > 0)
    {
        ui->camera.position.x += sinf(ui->tempo * 90) * 0.1f;
        ui->camera.position.y += cosf(ui->tempo * 77) * 0.08f;
    }
    cena_abrir(ui, fase, (Vector3){0, 5, 4});
    cena_arena(fase, ui->tempo);
    for (int id = 1; id < MAX_COMBATENTES; ++id)
    {
        Combatente *c = buscar_alvo(j, id);
        if (c != NULL)
            combatente_3d(ui, c);
    }
    cena_bonecos_desenhar(ui->camera);
    cena_efeitos_desenhar(ui->tempo);
    cena_fechar(ui, 0.48f, 0.5f);

    fila_turnos(ui);
    DrawRectangleGradientV(0, 540, LARGURA, 260, (Color){8, 10, 20, 0}, (Color){8, 10, 20, 235});

    /* Do fundo para a frente: o clique fica com quem está mais perto da câmera. */
    Combatente *apontado = NULL;
    for (int id = 1; id < MAX_COMBATENTES; ++id)
    {
        Combatente *c = buscar_alvo(j, id);
        if (c == NULL || !combatente_esta_vivo(c))
            continue;
        Rectangle r = area_combatente(ui, c);
        int foco_teclado = 0;
        if (alvo_permitido(ui, c))
            interacao(ui, r, 1, ALVO_0 + c->id, &foco_teclado);
        if (foco_teclado)
            borda(r, 2.5f, dourado);
        if (CheckCollisionPointRec(ui->mouse, r) && ui->mouse.y < 586)
            apontado = c;
    }
    if (apontado != NULL && alvo_permitido(ui, apontado))
    {
        borda(area_combatente(ui, apontado), 2, dourado);
        if (ui->clique)
            ui->comando = ALVO_0 + apontado->id;
    }
    for (int id = 1; id < MAX_COMBATENTES; ++id)
    {
        Combatente *c = buscar_alvo(j, id);
        if (c != NULL)
            rotulo(ui, c);
    }
    for (int i = 0; i < ui->total_flutuantes; ++i)
    {
        const Flutuante *f = &ui->flutuantes[i];
        if (f->espera > 0)
            continue;
        Vector2 s = na_tela(ui, f->pos);
        Color cor = f->cor;
        cor.a = (unsigned char)(f->vida < 0.5f ? f->vida * 510 : 255);
        txt_cena(f->texto, (int)s.x, (int)s.y - 30, f->vida > 1 ? 34 : 28, cor);
    }
    painel_equipe(ui);
    painel_acoes(ui);
    painel_registro(ui);
    txt_centro(TextFormat("Turno %d", b->turno_atual), caixa(930, 16, 100, 40), 16, suave);
    botao(ui, caixa(1040, 16, 106, 40), "Histórico", 1, 0, ABRIR_HISTORICO);
    botao(ui, caixa(1156, 16, 104, 40), "Salvar", b->estado == BATALHA_EM_ANDAMENTO, 0, ABRIR_SALVAR);
    if (apontado != NULL)
        ficha(ui, apontado);
}

static const char *nome_item_tipo(const Item *item)
{
    switch (item->tipo)
    {
    case POCAO: return "Poção";
    case REVIVER: return "Reviver";
    case ARMA: return "Arma";
    case ARMADURA: return "Armadura";
    default: return "Acessório";
    }
}

static const NoItem *item_indice(const ListaInventario *lista, int indice)
{
    const NoItem *no = lista->inicio;
    while (no != NULL && indice-- > 0)
        no = no->prox;
    return no;
}

static int pode_pocao(const Jogo *j, const Item *i)
{
    return j->turno_aliado && j->atual != NULL && j->batalha.estado == BATALHA_EM_ANDAMENTO &&
           i->tipo == POCAO &&
           ((i->recupera_hp > 0 && j->atual->atributos.hp < combatente_hp_max(j->atual)) ||
            (i->recupera_mana > 0 && j->atual->atributos.mp < combatente_mp_max(j->atual)));
}

static void descricao_item(const Item *i, int x, int y)
{
    if (i->tipo == REVIVER)
    {
        txt("Levanta um aliado caído com metade da vida (no acampamento)", x, y, 16, suave);
        return;
    }
    if (i->tipo == POCAO)
    {
        txt(i->recupera_hp == 0 ? TextFormat("Recupera %d MP", i->recupera_mana)
                                : TextFormat("Recupera %d HP e %d MP", i->recupera_hp, i->recupera_mana), x, y, 16, suave);
        return;
    }
    const char *nomes[] = {"Ataque", "Defesa", "Vida", "Mana", "Velocidade", "Inteligência", "Sorte"};
    const int valores[] = {i->bonus_ataque, i->bonus_defesa, i->bonus_vida, i->bonus_mana,
                           i->bonus_velocidade, i->bonus_inteligencia, i->bonus_sorte};
    for (int k = 0; k < 7; ++k)
        if (valores[k] != 0)
        {
            const char *t = TextFormat("%s %+d", nomes[k], valores[k]);
            txt(t, x, y, 16, verde);
            x += medir(t, 16) + 18;
        }
}

/* O que o botão do inventário faz com o item no acampamento (NULL = nada). */
static const char *acao_acampamento(const Combatente *c, const Item *i)
{
    if (i->tipo == REVIVER)
        return combatente_esta_vivo(c) ? NULL : "Levantar";
    if (i->tipo == POCAO)
        return combatente_esta_vivo(c) &&
               ((i->recupera_hp > 0 && c->atributos.hp < combatente_hp_max(c)) ||
                (i->recupera_mana > 0 && c->atributos.mp < combatente_mp_max(c))) ? "Usar" : NULL;
    return recompensas_classe_pode_usar(i->nome, c->classe) ? "Equipar" : NULL;
}

/* "Tank e Cavaleiro": as classes que podem usar o item. */
static const char *classes_do_item(const Item *i)
{
    static char lista[80];
    lista[0] = '\0';
    for (int c = CLASSE_TANK; c <= CLASSE_ASSASSINO; ++c)
        if (recompensas_classe_pode_usar(i->nome, c))
            snprintf(lista + strlen(lista), sizeof(lista) - strlen(lista), "%s%s", lista[0] ? ", " : "Só ",
                     classe_nome((ClassePersonagem)c));
    return lista;
}

static void escolher_membro(Interface *ui)
{
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
    {
        Rectangle r = caixa(40 + i * 242, 118, 232, 72);
        int foco;
        int mouse = interacao(ui, r, 1, MEMBRO_0 + i, &foco);
        const Combatente *c = &ui->jogo.equipe.membros[i];
        quadro(r, ui->membro == i || mouse ? painel_claro : painel);
        if (ui->membro == i || foco)
            borda(r, 2.5f, ui->membro == i ? dourado : ciano);
        retrato(c, (int)r.x + 8, (int)r.y + 8, 56, 0);
        txt(c->nome, (int)r.x + 76, (int)r.y + 8, 19, claro);
        txt(combatente_esta_vivo(c) ? TextFormat("%s · Nv. %d", classe_nome(c->classe), c->nivel) : "Caído",
            (int)r.x + 76, (int)r.y + 30, 14, combatente_esta_vivo(c) ? dourado : vermelho);
        barra((int)r.x + 76, (int)r.y + 49, 144, c->atributos.hp, combatente_hp_max(c), cor_vida(c->atributos.hp, combatente_hp_max(c)));
        barra((int)r.x + 76, (int)r.y + 59, 144, c->atributos.mp, combatente_mp_max(c), azul);
    }
}

static void inventario(Interface *ui)
{
    Jogo *j = &ui->jogo;
    const ListaInventario *lista = &j->inventario;
    int batalha_ativa = ui->origem == BATALHA;
    fundo_animado(ui);
    titulo("Inventário", batalha_ativa
           ? (j->atual != NULL ? TextFormat("Poções para %s", j->atual->nome) : "Poções disponíveis para a equipe")
           : "Escolha o personagem e use poções ou equipe itens.");
    if (!batalha_ativa)
        escolher_membro(ui);

    int topo = batalha_ativa ? 136 : 208;
    int inicio = ui->pagina * ITENS_POR_PAGINA;
    const NoItem *no = item_indice(lista, inicio);
    if (no == NULL)
        txt("Inventário vazio", 42, topo + 20, 22, suave);

    for (int i = 0; i < ITENS_POR_PAGINA && no != NULL; ++i, no = no->prox)
    {
        int y = topo + i * 78;
        const Item *item = &no->item;
        quadro(caixa(40, y, 1200, 70), painel);
        sprite_item(item->nome, 82, (float)y + 35, 3, ui->tempo + (float)i);
        txt(TextFormat("%s  x%d", acentuar(item->nome), item->quantidade), 130, y + 11, 21,
            strstr(item->nome, "Lendaria") ? dourado : claro);
        descricao_item(item, 130, y + 40);
        txt(nome_item_tipo(item), 780, y + 25, 18, suave);
        const Combatente *dono = &j->equipe.membros[ui->membro];
        const char *no_acampamento = acao_acampamento(dono, item);
        int ativo = batalha_ativa ? pode_pocao(j, item) : no_acampamento != NULL;
        const char *acao = batalha_ativa ? (item->tipo == POCAO ? "Usar poção" : "Só no acampamento")
            : (ativo ? no_acampamento : (item->tipo == POCAO ? "Já está cheio" :
               (item->tipo == REVIVER ? "Ninguém caído aqui" : classes_do_item(item))));
        if (!batalha_ativa && item->tipo == POCAO && !combatente_esta_vivo(dono))
            acao = "Personagem caído";
        botao(ui, caixa(966, y + 11, 258, 48), acao, ativo, ativo, ITEM_0 + i);
    }
    botao(ui, caixa(40, 694, 180, 50), "Voltar", 1, 0, VOLTAR);
    if (lista->tamanho > ITENS_POR_PAGINA)
    {
        botao(ui, caixa(822, 694, 200, 50), "Anterior", inicio > 0, 0, PAGINA_ANTERIOR);
        botao(ui, caixa(1040, 694, 200, 50), "Próxima", inicio + ITENS_POR_PAGINA < lista->tamanho, 0, PAGINA_PROXIMA);
    }
}

static void evolucao(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Combatente *c = &j->equipe.membros[ui->membro];
    int pontos = j->equipe.pontos_atributo;
    fundo_animado(ui);
    titulo("Evolução da equipe", TextFormat("%d ponto(s) para distribuir.", pontos));
    escolher_membro(ui);

    quadro(caixa(40, 206, 420, 470), painel);
    txt("Atributos", 60, 220, 22, dourado);
    const int a[] = {combatente_hp_max(c), combatente_mp_max(c), combatente_ataque(c),
        combatente_defesa(c), combatente_velocidade(c), combatente_inteligencia(c), combatente_sorte(c)};
    const int ganho[] = {10, 5, 2, 2, 2, 2, 2};
    for (int i = 0; i < 7; ++i)
    {
        int y = 258 + i * 58;
        txt(atributos_nomes[i], 60, y + 12, 19, claro);
        txt(TextFormat("%d", a[i]), 230, y + 10, 22, dourado);
        botao(ui, caixa(330, y, 114, 46), TextFormat("+%d", ganho[i]), pontos > 0, 0, ATRIBUTO_0 + i);
    }

    quadro(caixa(476, 206, 764, 300), painel);
    txt("Habilidades", 496, 220, 22, dourado);
    for (int i = 0; i < c->qtd_habilidades; ++i)
    {
        const Habilidade *h = &c->habilidades[i];
        int y = 254 + 50 * i;
        txt(acentuar(h->nome), 496, y, 20, h->desbloqueada ? claro : suave);
        resumo_habilidade(h, 496, y + 24, 590);
        const char *estado = h->desbloqueada ? "Disponível" : TextFormat("Nível %d", h->nivel_minimo);
        Rectangle r = caixa(1100, y + 6, 122, 32);
        DrawRectangleRounded(r, 1, 8, h->desbloqueada ? (Color){30, 74, 60, 255} : (Color){44, 46, 64, 255});
        txt_centro(estado, r, 15, h->desbloqueada ? verde : suave);
    }

    quadro(caixa(476, 520, 764, 156), painel);
    txt("Equipamentos", 496, 532, 22, dourado);
    const char *vagas[] = {"Arma", "Armadura", "Acessório"};
    const Item *itens[] = {c->tem_arma ? &c->arma : NULL, c->tem_armadura ? &c->armadura : NULL, c->tem_acessorio ? &c->acessorio : NULL};
    for (int i = 0; i < 3; ++i)
    {
        Rectangle r = caixa(496 + i * 246, 570, 232, 90);
        quadro(r, (Color){28, 33, 56, 255});
        txt(vagas[i], (int)r.x + 80, (int)r.y + 18, 15, suave);
        if (itens[i] != NULL)
            sprite_item(itens[i]->nome, r.x + 40, r.y + 45, 3, ui->tempo);
        txt_limite(itens[i] != NULL ? acentuar(itens[i]->nome) : "vazio", (int)r.x + 80, (int)r.y + 44, 16, 146, itens[i] != NULL ? claro : suave);
    }
    botao(ui, caixa(40, 694, 180, 50), "Voltar", 1, 0, VOLTAR);
}

static void resultado(Interface *ui)
{
    const Jogo *j = &ui->jogo;
    int ganhou = j->resultado == CAMPANHA_AVANCOU || j->resultado == CAMPANHA_CONCLUIDA;
    int final = j->resultado == CAMPANHA_CONCLUIDA;
    fundo_animado(ui);
    if (!ganhou)
        DrawRectangleGradientV(0, 0, LARGURA, ALTURA, (Color){70, 10, 20, 170}, (Color){10, 6, 12, 200});
    for (int i = 0; ganhou && i < 90; ++i)   /* confete */
    {
        const Color cores[] = {dourado, ciano, verde, vermelho, azul};
        float x = fmodf((float)i * 97 + sinf(ui->tempo + (float)i) * 30 + 30, LARGURA);
        float y = fmodf(ui->tempo * (float)(90 + i % 5 * 30) + (float)i * 61, ALTURA + 40) - 20;
        DrawRectanglePro((Rectangle){x, y, 9, 5}, (Vector2){4, 2}, ui->tempo * 200 + (float)i * 40, cores[i % 5]);
    }
    txt_centro(ganhou ? (final ? "CAMPANHA CONCLUÍDA!" : "VITÓRIA!") : "A EQUIPE CAIU", caixa(0, 60, LARGURA, 80), 68, ganhou ? dourado : vermelho);
    txt_centro(ganhou ? (final ? "A fortaleza caiu e o Chefe foi derrotado." : "Vida e mana não voltam sozinhas. Cuide da equipe antes da próxima fase.")
                      : (j->resultado == CAMPANHA_REINICIADA ? "Tentativas esgotadas. A campanha voltou à primeira fase."
                                                             : "Respire fundo: a fase pode ser tentada de novo."),
               caixa(0, 144, LARGURA, 30), 22, claro);
    for (int i = 0; i < j->equipe.quantidade; ++i)
    {
        float pulo = ganhou ? fabsf(sinf(ui->tempo * 4 + (float)i * 0.6f)) * 18 : 0;
        sprite_heroi((Classe)j->equipe.membros[i].classe, 360.0f + (float)i * 140, 372 - pulo, 6, ui->tempo, false);
    }
    quadro(caixa(290, 400, 700, 230), painel);
    txt(ganhou ? "Recompensas" : "De volta ao acampamento", 320, 418, 26, dourado);
    txt(TextFormat("%d vitória(s) · %d tentativa(s) restantes", j->campanha.vitorias, j->campanha.tentativas_restantes), 320, 456, 18, suave);
    if (ganhou)
    {
        txt("+1 nível para cada personagem", 320, 492, 21, verde);
        txt("+2 pontos de atributo para a equipe", 320, 522, 21, verde);
        if (!final)
            txt(TextFormat("+%d Poções de Cura, +%d de Mana e 1 Pena de Fênix", dificuldade(j->dificuldade)->pocoes, dificuldade(j->dificuldade)->pocoes), 320, 552, 21, verde);
        int nivel = j->campanha.vitorias + 1, novas = 0;
        for (int i = 0; i < j->equipe.quantidade; ++i)
            for (int h = 0; h < j->equipe.membros[i].qtd_habilidades; ++h)
                novas += nivel > 1 && j->equipe.membros[i].habilidades[h].nivel_minimo == nivel;
        if (novas > 0)
            txt(TextFormat("%d habilidade(s) nova(s) liberada(s)!", novas), 320, 582, 21, ciano);
        if (j->tem_recompensa)
        {
            sprite_item(j->recompensa.nome, 870, 470, 5, ui->tempo);
            txt_centro(acentuar(j->recompensa.nome), caixa(770, 514, 200, 30), 18, claro);
        }
    }
    else
        txt(jogo_nome_fase(j->campanha.fases.fase_atual), 320, 496, 22, claro);

    botao(ui, caixa(40, 690, 200, 54), "Histórico", 1, 0, ABRIR_HISTORICO);
    botao(ui, caixa(254, 690, 200, 54), "Salvar jogo", 1, 0, ABRIR_SALVAR);
    botao(ui, caixa(884, 684, 356, 64), "Ir para o acampamento", 1, 1, PROSSEGUIR);
}

static const LogBatalha *livro(const Interface *ui)
{
    return ui->jogo.em_batalha ? &ui->jogo.batalha.historico : &ui->jogo.historico;
}

static const char *evento_nome(int tipo)
{
    switch (tipo)
    {
    case LOG_INICIO_BATALHA: return "Início";
    case LOG_FIM_BATALHA: return "Resultado";
    case LOG_ATAQUE: return "Ataque";
    case LOG_DANO: return "Dano";
    case LOG_CURA: return "Cura";
    case LOG_DEFESA: return "Defesa";
    case LOG_ESQUIVA: return "Esquiva";
    case LOG_USO_ITEM: return "Item";
    case LOG_EFEITO_APLICADO: return "Efeito";
    case LOG_EFEITO_REMOVIDO: return "Expiração";
    case LOG_PASSAGEM_RODADA: return "Turno";
    case LOG_DERROTA: return "Derrota";
    case LOG_RECOMPENSA: return "Recompensa";
    case LOG_DESFAZER: return "Desfazer";
    default: return "Evento";
    }
}

static void linha_evento(const NoLog *n, int y)
{
    quadro(caixa(40, y, 1200, 50), painel);
    txt(TextFormat("#%d · %s", n->sequencia, evento_nome(n->tipo)), 56, y + 15, 17, dourado);
    txt_limite(n->ator, 240, y + 15, 17, 173, claro);
    txt_limite(n->alvo, 424, y + 15, 17, 175, claro);
    txt_limite(acentuar(n->descricao), 610, y + 15, 17, 410, n->desfeito ? suave : claro);
    if (n->valor > 0)
        txt(TextFormat("%d", n->valor), 1036, y + 15, 17, verde);
    if (n->desfeito)
        txt("DESFEITO", 1126, y + 15, 17, vermelho);
}

static void historico(Interface *ui)
{
    const LogBatalha *log = livro(ui);
    fundo_animado(ui);
    titulo("Histórico", TextFormat("%d acontecimento(s) %s.", log->quantidade,
                                 ui->jogo.em_batalha ? "nesta batalha" : "na campanha"));
    if (log->inicio == NULL)
        txt("Nenhuma batalha registrada.", 43, 140, 21, suave);

    int inicio = ui->pagina * EVENTOS_POR_PAGINA;
    const NoLog *n = log->inicio;
    while (n != NULL && n->sequencia <= inicio)
        n = n->prox;
    for (int i = 0; i < EVENTOS_POR_PAGINA && n != NULL; ++i, n = n->prox)
        linha_evento(n, 122 + i * 59);
    if (log->quantidade > 0)
        txt(TextFormat("Página %d de %d", ui->pagina + 1,
                       (log->quantidade + EVENTOS_POR_PAGINA - 1) / EVENTOS_POR_PAGINA),
            42, 660, 17, suave);
    botao(ui, caixa(40, 694, 160, 50), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(214, 694, 190, 50), "Anterior", inicio > 0, 0, PAGINA_ANTERIOR);
    botao(ui, caixa(418, 694, 190, 50), "Próxima", inicio + EVENTOS_POR_PAGINA < log->quantidade, 0, PAGINA_PROXIMA);
    botao(ui, caixa(1000, 694, 240, 50), "Ver replay", log->quantidade > 0, 1, REPRODUZIR);
}

/* Boneco de um participante do replay: herói pelo nome, senão inimigo. */
static void boneco_replay(const char *nome, float x, float y, float escala, float t, int esquerda)
{
    for (int i = CLASSE_TANK; i <= CLASSE_ASSASSINO; ++i)
        if (strcmp(nome, personagem_nome_classe((ClassePersonagem)i)) == 0)
        {
            sprite_heroi(i, x, y, escala, t, esquerda);
            return;
        }
    int tipo = tipo_monstro(nome);
    sprite_monstro(tipo, x, y, escala * (tipo == MON_CHEFE ? 0.8f : 1), t);
}

static void tela_replay(Interface *ui)
{
    Replay *r = &ui->replay;
    const NoLog *n = replay_atual(r);
    int total = r->historico != NULL ? r->historico->quantidade : 0;
    fundo_animado(ui);
    titulo("Replay da batalha", TextFormat("Evento %d de %d · %s", r->posicao, total,
                                          r->reproduzindo ? "Reproduzindo" : "Pausado"));
    quadro(caixa(40, 126, 1200, 470), painel);
    if (n == NULL)
        txt_centro("Início da reprodução", caixa(40, 126, 1200, 470), 34, claro);
    else
    {
        txt_centro(TextFormat("%s · turno %d", evento_nome(n->tipo), n->rodada), caixa(40, 142, 1200, 30), 22, dourado);
        txt_centro(acentuar(n->descricao), caixa(40, 180, 1200, 44), 36, n->desfeito ? suave : claro);
        int par = n->ator[0] && n->alvo[0] && strcmp(n->ator, n->alvo) != 0;
        if (n->ator[0])
        {
            float avanco = par ? sinf(fminf(ui->relogio * 2.4f, 1) * PI) * 60 : 0;
            boneco_replay(n->ator, (par ? 420.0f : 640.0f) + avanco, 500, 9, ui->tempo, 0);
            txt_centro(n->ator, caixa(par ? 320 : 540, 512, 200, 28), 20, claro);
        }
        if (n->alvo[0] && (par || !n->ator[0]))
        {
            boneco_replay(n->alvo, par ? 860.0f : 640.0f, 500, 9, ui->tempo, 1);
            txt_centro(n->alvo, caixa(par ? 760 : 540, 512, 200, 28), 20, claro);
        }
        if (n->valor > 0)
            txt_centro(TextFormat(n->tipo == LOG_ATAQUE || n->tipo == LOG_DANO ? "-%d" : "%d", n->valor), caixa(540, 250, 200, 50), 46,
                       n->tipo == LOG_ATAQUE || n->tipo == LOG_DANO ? vermelho : verde);
        if (n->desfeito)
            txt_centro("AÇÃO DESFEITA", caixa(40, 548, 1200, 30), 24, vermelho);
        else if (n->referencia > 0)
            txt_centro(TextFormat("Evento relacionado: #%d", n->referencia), caixa(40, 550, 1200, 26), 17, suave);
    }
    barra_alta(40, 620, 1200, 12, (float)r->posicao, total, dourado);
    botao(ui, caixa(40, 694, 156, 50), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(520, 694, 166, 50), "Reiniciar", total > 0, 0, REINICIAR_REPLAY);
    botao(ui, caixa(700, 694, 160, 50), "Anterior", r->posicao > 1, 0, ANTERIOR);
    botao(ui, caixa(874, 694, 186, 50), r->reproduzindo ? "Pausar" : "Reproduzir",
          !replay_finalizado(r), 1, PAUSA);
    botao(ui, caixa(1074, 694, 166, 50), "Próximo", !replay_finalizado(r), 0, PROXIMO);
}

static void tela_arquivo(Interface *ui, int salvar)
{
    fundo_animado(ui);
    titulo(salvar ? "Salvar jogo" : "Carregar jogo",
           salvar ? "Dá para salvar no acampamento e também no meio da batalha." : "Retome a campanha a partir do último salvamento.");
    quadro(caixa(240, 180, 800, 330), painel);
    txt_centro(save_existe(SAVE_ARQUIVO) ? "Salvamento encontrado" : "Nenhum salvamento ainda", caixa(240, 210, 800, 50), 34, claro);
    if (salvar)
        txt_centro("Guarda equipe, atributos, itens, histórico e a batalha em andamento.", caixa(240, 280, 800, 30), 20, suave);
    if (salvar && save_existe(SAVE_ARQUIVO))
        txt_centro("O salvamento anterior será substituído.", caixa(240, 320, 800, 30), 20, dourado);
    botao(ui, caixa(440, 400, 400, 64), salvar ? "Salvar agora" : "Carregar agora",
          salvar || save_existe(SAVE_ARQUIVO), 1, salvar ? SALVAR : CARREGAR);
    botao(ui, caixa(40, 694, 180, 50), "Voltar", 1, 0, VOLTAR);
}

/* Janela sem borda do tamanho do monitor: volta ao modo janela sem trocar a resolução. */
#ifndef PLATFORM_WEB
static int tela_cheia;
#endif

static int em_tela_cheia(void)
{
#ifdef PLATFORM_WEB
    return IsWindowFullscreen();
#else
    return tela_cheia;
#endif
}

static void alternar_tela_cheia(void)
{
#ifdef PLATFORM_WEB
    ToggleFullscreen();
#else
    static Rectangle janela;
    if (!tela_cheia)
    {
        if (IsWindowMaximized())
            RestoreWindow();
        Vector2 p = GetWindowPosition();
        janela = (Rectangle){p.x, p.y, (float)GetScreenWidth(), (float)GetScreenHeight()};
        int m = GetCurrentMonitor();
        Vector2 canto_monitor = GetMonitorPosition(m);
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(GetMonitorWidth(m), GetMonitorHeight(m));
        SetWindowPosition((int)canto_monitor.x, (int)canto_monitor.y);
    }
    else
    {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize((int)janela.width, (int)janela.height);
        SetWindowPosition((int)janela.x, (int)janela.y);
    }
    tela_cheia = !tela_cheia;
#endif
}

static void configuracoes(Interface *ui)
{
    fundo_animado(ui);
    titulo("Configurações", NULL);
    const char *nomes[] = {"Modo de exibição (F11)", "Velocidade dos turnos e do replay", "Volume da música", "Volume dos efeitos", "Efeitos visuais (luz e foco)"};
    const int acoes[] = {TELA_CHEIA, TROCAR_VELOCIDADE, VOLUME_MUSICA, VOLUME_EFEITOS, TROCAR_VISUAL};
    for (int i = 0; i < 5; ++i)
    {
        int y = 130 + i * 92;
        const char *valor = em_tela_cheia() ? "Tela cheia" : "Janela";
        if (i == 1)
            valor = ui->rapido ? "Rápida" : "Normal";
        if (i == 2)
            valor = TextFormat("%d%%", ui->volume_musica);
        if (i == 3)
            valor = TextFormat("%d%%", ui->volume_efeitos);
        if (i == 4)
            valor = ui->visual ? "Ligados" : "Desligados";
        quadro(caixa(200, y, 880, 78), painel);
        txt(nomes[i], 228, y + 27, 22, claro);
        botao(ui, caixa(826, y + 13, 230, 52), valor, 1, 0, acoes[i]);
    }
    botao(ui, caixa(40, 694, 180, 50), "Voltar", 1, 0, VOLTAR);
}

static void confirmacao(Interface *ui, const char *pergunta, const char *aviso, const char *aceitar, int comando)
{
    fundo_animado(ui);
    quadro(caixa(290, 250, 700, 260), painel);
    txt_centro(pergunta, caixa(290, 280, 700, 40), 34, claro);
    txt_centro(aviso, caixa(290, 336, 700, 30), 20, suave);
    botao(ui, caixa(330, 416, 290, 58), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(660, 416, 290, 58), aceitar, 1, 1, comando);
}

static void desenhar(Interface *ui)
{
    ClearBackground(fundo);
    ui->botoes = 0;
    ui->botoes_ativos = 0;
    switch (ui->tela)
    {
    case MENU: menu(ui); break;
    case SELECAO: selecao(ui); break;
    case ACAMPAMENTO: acampamento(ui); break;
    case MAPA: mapa(ui); break;
    case BATALHA:
    case HABILIDADES: batalha(ui); break;
    case INVENTARIO: inventario(ui); break;
    case EVOLUCAO: evolucao(ui); break;
    case RESULTADO: resultado(ui); break;
    case SALVAMENTO: tela_arquivo(ui, 1); break;
    case CARREGAMENTO: tela_arquivo(ui, 0); break;
    case HISTORICO: historico(ui); break;
    case REPLAY: tela_replay(ui); break;
    case CONFIGURACOES: configuracoes(ui); break;
    case CONFIRMAR_NOVA:
        confirmacao(ui, "Começar outra aventura?", "A aventura em andamento será encerrada.",
                    "Criar nova equipe", CONFIRMA_NOVA);
        break;
    case CONFIRMAR_CARREGAR:
        confirmacao(ui, "Carregar o jogo salvo?", "O que não foi salvo será perdido.",
                    "Carregar mesmo assim", CONFIRMA_CARREGAR);
        break;
    case CONFIRMAR_SAIR:
        confirmacao(ui, "Sair sem salvar?", "O que não foi salvo será perdido.",
                    "Sair mesmo assim", CONFIRMA_SAIR);
        break;
    }
    rodape(ui);
    if (ui->transicao > 0)
        DrawRectangle(0, 0, LARGURA, ALTURA, (Color){11, 13, 24, (unsigned char)(255 * ui->transicao)});
}


static void mensagem(Interface *ui, const char *texto)
{
    snprintf(ui->mensagem, sizeof(ui->mensagem), "%s", texto);
}

static void abrir(Interface *ui, Tela tela)
{
    if (ui->tela != tela && !(ui->tela + tela == BATALHA + HABILIDADES))
        ui->transicao = 1.0f;
    ui->tela = tela;
    ui->foco = 0;
    ui->botoes = 0;
    ui->relogio = 0.0f;
    mensagem(ui, "");
}

static void voltar(Interface *ui)
{
    switch (ui->tela)
    {
    case MENU: break;
    case INVENTARIO:
    case EVOLUCAO:
    case SALVAMENTO: abrir(ui, ui->origem); break;
    case HISTORICO: abrir(ui, ui->origem_historico); break;
    case REPLAY: replay_finalizar(&ui->replay); abrir(ui, HISTORICO); break;
    case HABILIDADES: abrir(ui, BATALHA); break;
    case MAPA: abrir(ui, ACAMPAMENTO); break;
    case BATALHA:
        if (ui->selecao != LIVRE)
            ui->selecao = LIVRE;
        else
            abrir(ui, MENU);
        break;
    case RESULTADO: abrir(ui, ACAMPAMENTO); break;
    case CONFIRMAR_CARREGAR: abrir(ui, CARREGAMENTO); break;
    case CONFIRMAR_SAIR: abrir(ui, ui->origem_sair); break;
    default: abrir(ui, MENU); break;
    }
}

static int resolver_acao(Interface *ui, AcaoJogo acao, Combatente *alvo, const char *item)
{
    if (!jogo_agir(&ui->jogo, acao, alvo, ui->habilidade, item))
    {
        mensagem(ui, "Ação indisponível para esse alvo ou recurso.");
        return 0;
    }
    ui->pendente = 1;
    ui->selecao = LIVRE;
    ui->inspecionado = alvo != NULL ? alvo->id : 0;
    ui->relogio = 0.0f;
    mensagem(ui, "");
    return 1;
}

static void executar(Interface *ui, int comando);

static void comandos_de_lista(Interface *ui, int comando)
{
    Jogo *j = &ui->jogo;
    if (comando >= DIFICULDADE_0 && comando < DIFICULDADE_0 + DIF_TOTAL)
        ui->pendente |= jogo_definir_dificuldade(j, comando - DIFICULDADE_0);
    else if (comando >= CLASSE_0 && comando <= CLASSE_0 + CLASSE_ASSASSINO)
    {
        /* um clique mostra o personagem e já coloca ou tira da equipe */
        ui->classe = comando - CLASSE_0;
        if (ui->clique)
            executar(ui, TROCAR_CLASSE);
    }
    else if (comando >= MEMBRO_0 && comando < MEMBRO_0 + j->equipe.quantidade)
        ui->membro = comando - MEMBRO_0;
    else if (comando > ALVO_0 && comando <= ALVO_0 + MAX_EQUIPE + MAX_INIMIGOS)
    {
        Combatente *c = buscar_alvo(j, comando - ALVO_0);
        if (c == NULL)
            return;
        if (ui->selecao == ATAQUE || ui->selecao == HABILIDADE)
            resolver_acao(ui, ui->selecao == ATAQUE ? JOGO_ATACAR : JOGO_HABILIDADE, c, NULL);
        else
            ui->inspecionado = c->id;
    }
    else if (comando >= HABILIDADE_0 && comando < HABILIDADE_0 + MAX_HABILIDADES)
    {
        int indice = comando - HABILIDADE_0;
        if (!pode_escolher_habilidade(ui, indice))
            return;
        ui->habilidade = indice;
        if (j->atual->habilidades[indice].alvo_em_area)
        {
            if (resolver_acao(ui, JOGO_HABILIDADE, NULL, NULL))
                abrir(ui, BATALHA);
        }
        else
        {
            ui->selecao = HABILIDADE;
            abrir(ui, BATALHA);
        }
    }
    else if (comando >= ITEM_0 && comando < ITEM_0 + ITENS_POR_PAGINA)
    {
        const NoItem *no = item_indice(&j->inventario, ui->pagina * ITENS_POR_PAGINA + comando - ITEM_0);
        if (no == NULL)
            return;
        if (ui->origem == BATALHA)
        {
            if (resolver_acao(ui, JOGO_USAR_ITEM, NULL, no->item.nome))
                abrir(ui, BATALHA);
        }
        else
        {
            Item item = no->item;
            ui->pendente = 1;
            if (jogo_usar_item(j, ui->membro, item.nome))
                mensagem(ui, TextFormat("%s usou %s.", j->equipe.membros[ui->membro].nome, acentuar(item.nome)));
            else if (jogo_equipar(j, ui->membro, item.nome))
                mensagem(ui, TextFormat("%s equipou %s.", j->equipe.membros[ui->membro].nome, acentuar(item.nome)));
            else
                mensagem(ui, "Este personagem não pode usar esse item.");
            if (ui->pagina > 0 && ui->pagina * ITENS_POR_PAGINA >= j->inventario.tamanho)
                --ui->pagina;
        }
    }
    else if (comando >= ATRIBUTO_0 && comando <= ATRIBUTO_0 + ATRIB_SORTE)
    {
        if (jogo_distribuir_ponto(j, ui->membro, (TipoAtributo)(comando - ATRIBUTO_0)))
        {
            ui->pendente = 1;
            mensagem(ui, "Ponto de atributo distribuído.");
        }
    }
    else if (comando >= DESBLOQUEIO_0 && comando < DESBLOQUEIO_0 + MAX_HABILIDADES)
    {
        if (jogo_desbloquear(j, ui->membro, comando - DESBLOQUEIO_0))
        {
            ui->pendente = 1;
            mensagem(ui, "Habilidade desbloqueada.");
        }
    }
}

/* Carregar ou sair agora perderia alguma coisa? */
static int progresso_em_risco(const Interface *ui)
{
    return ui->pendente && ui->jogo.equipe.quantidade > 0;
}

static void executar(Interface *ui, int comando)
{
    Jogo *j = &ui->jogo;
    switch (comando)
    {
    case NADA: break;
    case VOLTAR: voltar(ui); break;
    case NOVA:
        if (j->equipe.quantidade > 0)
        {
            abrir(ui, CONFIRMAR_NOVA);
            break;
        }
        jogo_nova_aventura(j);
        abrir(ui, SELECAO);
        break;
    case CONFIRMA_NOVA:
        jogo_nova_aventura(j);
        abrir(ui, SELECAO);
        break;
    case CONTINUAR:
        if (j->em_batalha)
            abrir(ui, BATALHA);
        else if (j->equipe.quantidade == 0)
            executar(ui, CARREGAR);
        else
            abrir(ui, j->equipe.quantidade == MAX_EQUIPE ? ACAMPAMENTO : SELECAO);
        break;
    case ABRIR_CARREGAR: abrir(ui, CARREGAMENTO); break;
    case ABRIR_SALVAR:
        ui->origem = ui->tela;
        abrir(ui, SALVAMENTO);
        break;
    case CARREGAR:
    case CONFIRMA_CARREGAR:
    {
        if (comando == CARREGAR && progresso_em_risco(ui))
        {
            abrir(ui, CONFIRMAR_CARREGAR);
            break;
        }
        ResultadoSave res = save_sessao_carregar(j, SAVE_ARQUIVO);
        if (res == SAVE_SUCESSO)
        {
            ui->pendente = 0;
            ui->selecao = LIVRE;
            preparar_animacoes(ui);
            abrir(ui, j->em_batalha ? BATALHA : ACAMPAMENTO);
        }
        else if (comando == CONFIRMA_CARREGAR)
            abrir(ui, CARREGAMENTO);
        mensagem(ui, res == SAVE_SUCESSO ? "Campanha carregada." : save_mensagem(res));
        break;
    }
    case SALVAR:
    {
        ResultadoSave res = save_sessao_gravar(j, SAVE_ARQUIVO);
        if (res == SAVE_SUCESSO)
            ui->pendente = 0;
        mensagem(ui, res == SAVE_SUCESSO ? "Campanha salva." : save_mensagem(res));
        break;
    }
    case ABRIR_CONFIG: abrir(ui, CONFIGURACOES); break;
    case ABRIR_HISTORICO:
        /* Jogo recém-aberto: mostra o histórico da partida salva, sem precisar carregá-la antes. */
        if (j->equipe.quantidade == 0 && save_existe(SAVE_ARQUIVO))
        {
            ResultadoSave res = save_sessao_carregar(j, SAVE_ARQUIVO);
            if (res == SAVE_SUCESSO)
            {
                ui->pendente = 0;
                preparar_animacoes(ui);
            }
            else
                mensagem(ui, save_mensagem(res));
        }
        ui->origem_historico = ui->tela;
        ui->pagina = 0;
        abrir(ui, HISTORICO);
        break;
    case REPRODUZIR:
        if (replay_iniciar(&ui->replay, livro(ui)))
        {
            replay_proximo(&ui->replay);
            abrir(ui, REPLAY);
        }
        break;
    case PAUSA: replay_alternar_pausa(&ui->replay); break;
    case PROXIMO:
        ui->replay.reproduzindo = 0;
        replay_proximo(&ui->replay);
        break;
    case ANTERIOR: replay_anterior(&ui->replay); break;
    case REINICIAR_REPLAY:
        replay_reiniciar(&ui->replay);
        replay_proximo(&ui->replay);
        break;
    case PAGINA_ANTERIOR: if (ui->pagina > 0) --ui->pagina; break;
    case PAGINA_PROXIMA: ++ui->pagina; break;
    case SAIR:
        if (!progresso_em_risco(ui))
            ui->encerrou = 1;
        else if (ui->tela != CONFIRMAR_SAIR)
        {
            ui->origem_sair = ui->tela;
            abrir(ui, CONFIRMAR_SAIR);
        }
        break;
    case CONFIRMA_SAIR: ui->encerrou = 1; break;
    case TROCAR_CLASSE:
    {
        ClassePersonagem classe = (ClassePersonagem)ui->classe;
        ui->pendente = 1;
        if (escolhido(&j->equipe, classe))
            jogo_retirar_classe(j, classe);
        else
            jogo_escolher_classe(j, classe);
        break;
    }
    case FORMAR:
        if (j->equipe.quantidade == MAX_EQUIPE)
            abrir(ui, ACAMPAMENTO);
        break;
    case INICIAR_FASE:
        if (jogo_iniciar_batalha(j))
        {
            ui->pendente = 1;
            ui->selecao = LIVRE;
            ui->inspecionado = 0;
            preparar_animacoes(ui);
            abrir(ui, BATALHA);
        }
        else
            mensagem(ui, "Não foi possível iniciar a batalha.");
        break;
    case ABRIR_MAPA:
        if (j->equipe.quantidade == MAX_EQUIPE && !j->em_batalha && !campanha_concluida(&j->campanha))
        {
            mapa_gerar(&ui->mapa, j->campanha.fases.fase_atual, (unsigned int)rand());
            abrir(ui, MAPA);
        }
        break;
    case VOLUME_MUSICA: ui->volume_musica = (ui->volume_musica / 25 * 25 + 25) % 125; break;
    case VOLUME_EFEITOS: ui->volume_efeitos = ui->volume_efeitos >= 100 ? 0 : ui->volume_efeitos + 20; break;
    case TROCAR_VISUAL: ui->visual = !ui->visual; break;
    case ABRIR_INVENTARIO:
    case ABRIR_EVOLUCAO:
        ui->membro = 0;
        ui->pagina = 0;
        ui->origem = ui->tela;
        abrir(ui, comando == ABRIR_INVENTARIO ? INVENTARIO : EVOLUCAO);
        break;
    case PREPARAR_ATAQUE: ui->selecao = ATAQUE; break;
    case DEFENDER: resolver_acao(ui, JOGO_DEFENDER, NULL, NULL); break;
    case ESQUIVAR: resolver_acao(ui, JOGO_ESQUIVAR, NULL, NULL); break;
    case ABRIR_HABILIDADES: abrir(ui, HABILIDADES); break;
    case DESFAZER:
        if (jogo_desfazer(j))
        {
            ui->pendente = 1;
            save_sessao_registrar_desfazer(j, SAVE_ARQUIVO);
#ifdef PLATFORM_WEB
            EM_ASM( FS.syncfs(false, function(e){}); );
#endif
            ui->selecao = LIVRE;
            ui->relogio = 0.0f;
            preparar_animacoes(ui);
            mensagem(ui, TextFormat("O tempo voltou: é a vez de %s.", j->atual->nome));
        }
        else
            mensagem(ui, "Não foi possível desfazer.");
        break;
    case ENCERRAR_FASE:
        if (jogo_concluir_batalha(j))
        {
            ui->pendente = 1;
            int venceu = j->resultado == CAMPANHA_AVANCOU || j->resultado == CAMPANHA_CONCLUIDA;
            som_musica(MUS_NENHUMA);
            som_tocar(venceu ? SOM_VITORIA : SOM_DERROTA);
            abrir(ui, RESULTADO);
        }
        break;
    case PROSSEGUIR: abrir(ui, ACAMPAMENTO); break;
    case TELA_CHEIA: alternar_tela_cheia(); break;
    case TROCAR_VELOCIDADE: ui->rapido = !ui->rapido; break;
    default: comandos_de_lista(ui, comando); break;
    }
}

static void atalhos(Interface *ui)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        executar(ui, VOLTAR);
        return;
    }
    if (IsKeyPressed(KEY_F11))
        alternar_tela_cheia();
    if (ui->clique)
        ui->foco_visivel = 0;
    if (ui->botoes > 0 && ui->tela != MAPA)
    {
        int antes = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_LEFT) ||
                    (IsKeyPressed(KEY_TAB) && (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)));
        int depois = !antes && (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_RIGHT));
        if ((antes || depois) && !ui->foco_visivel)
            ui->foco_visivel = 1;
        else if (antes || depois)
        {
            int passo = antes ? ui->botoes - 1 : 1;
            int novo = ui->foco;
            do
                novo = (novo + passo) % ui->botoes;
            while (novo != ui->foco && novo < 64 && !(ui->botoes_ativos >> novo & 1) && ui->foco < ui->botoes);
            ui->foco = novo;
        }
        if (ui->foco >= ui->botoes)
            ui->foco = 0;
    }
    if (ui->tela == MAPA || !ui->foco_visivel)
        ui->tecla_ativar = 0;
    if (ui->tela == REPLAY && IsKeyPressed(KEY_SPACE))
        executar(ui, PAUSA);
}

static void atualizar_musica(const Interface *ui)
{
    som_volumes(ui->volume_musica, ui->volume_efeitos);
    switch (ui->tela)
    {
    case BATALHA:
    case HABILIDADES: som_musica(MUS_BATALHA); break;
    case MAPA: som_musica((Musica)(MUS_FLORESTA + fase_visual(&ui->jogo))); break;
    case MENU:
    case SELECAO:
    case ACAMPAMENTO: som_musica(MUS_MENU); break;
    default: break;
    }
}

static void atualizar(Interface *ui, float dt)
{
    ui->relogio += dt;
    ui->tempo += dt;
    baixar(&ui->transicao, dt * 3.5f);
    if (ui->jogo.em_batalha && (ui->tela == BATALHA || ui->tela == HABILIDADES))
        atualizar_animacoes(ui, ui->rapido ? dt * 2 : dt);
    if (ui->tela == BATALHA && cena_projeteis() == 0 && ui->relogio >= (ui->rapido ? 0.3f : 0.85f))
    {
        ui->pendente |= ui->jogo.em_batalha && !ui->jogo.turno_aliado;
        jogo_avancar_turno(&ui->jogo);
        ui->relogio = 0.0f;
    }
    if (ui->tela == MAPA && !campanha_concluida(&ui->jogo.campanha))
    {
        float dx, dy, passo = ui->mapa.passo;
        direcao_mapa(ui, &dx, &dy);
        int encontrou = mapa_atualizar(&ui->mapa, dx, dy, dt);
        if ((int)(passo / 0.9f) != (int)(ui->mapa.passo / 0.9f))
            som_tocar(SOM_PASSO);
        if (encontrou)
            executar(ui, INICIAR_FASE);
    }
    if (ui->tela == REPLAY && ui->replay.reproduzindo &&
        ui->relogio >= (ui->rapido ? 0.45f : 1.15f))
    {
        replay_proximo(&ui->replay);
        ui->relogio = 0.0f;
    }
}

static Rectangle area_tela(void)
{
    float largura = (float)GetScreenWidth();
    float altura = (float)GetScreenHeight();
    float escala_x = largura / LARGURA;
    float escala_y = altura / ALTURA;
    float escala = escala_x < escala_y ? escala_x : escala_y;
    return (Rectangle){(largura - LARGURA * escala) / 2.0f, (altura - ALTURA * escala) / 2.0f,
                       LARGURA * escala, ALTURA * escala};
}

static void renderizar(Interface *ui, RenderTexture2D tela, Rectangle destino)
{
    ui->alvo = tela;
    BeginTextureMode(tela);
    desenhar(ui);
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(tela.texture, (Rectangle){0, 0, LARGURA, -ALTURA}, destino,
                   (Vector2){0, 0}, 0.0f, WHITE);
    EndDrawing();
}

static void opcoes_ler(Interface *ui)
{
    ui->volume_musica = 50;
    ui->volume_efeitos = 80;
    ui->visual = 1;
    FILE *f = fopen(OPCOES_ARQUIVO, "r");
    int m, e, v, r;
    if (f == NULL)
        return;
    if (fscanf(f, "%d %d %d %d", &m, &e, &v, &r) == 4 && m >= 0 && m <= 100 && e >= 0 && e <= 100)
    {
        ui->volume_musica = m;
        ui->volume_efeitos = e;
        ui->visual = v != 0;
        ui->rapido = r != 0;
    }
    fclose(f);
}

#ifndef PLATFORM_WEB   /* no navegador a página nunca encerra o jogo */
static void opcoes_gravar(const Interface *ui)
{
    FILE *f = fopen(OPCOES_ARQUIVO, "w");
    if (f == NULL)
        return;
    fprintf(f, "%d %d %d %d\n", ui->volume_musica, ui->volume_efeitos, ui->visual, ui->rapido);
    fclose(f);
}

#endif

static void graficos_iniciar(void)
{
    carregar_fonte();
    sprites_iniciar();
    visual_iniciar(LARGURA, ALTURA);
    cenario_iniciar();
}

#ifndef PLATFORM_WEB
static void graficos_finalizar(void)
{
    visual_finalizar();
    cenario_finalizar();
    sprites_finalizar();
    if (fonte_propria)
        UnloadFont(fonte);
}
#endif

static Interface principal;
static RenderTexture2D tela_principal;

/* Depois de trocar de tela ou painel, o segundo clique no mesmo lugar (ou Enter) não vale. */
static void conter_duplo_clique(Interface *ui, float dt)
{
    ui->trava -= dt < 0.1f ? dt : 0.1f;   /* um quadro lento não solta a trava */
    if (ui->trava > TRAVA / 2)
        ui->tecla_ativar = 0;
    if (!ui->clique)
        return;
    float dx = ui->mouse.x - ui->ultimo_clique.x, dy = ui->mouse.y - ui->ultimo_clique.y;
    if (ui->trava > 0 && dx * dx + dy * dy < 24 * 24)
    {
        ui->clique = 0;
        ui->trava = TRAVA;
    }
    else
        ui->ultimo_clique = ui->mouse;
}

/* Um quadro com a entrada já lida em mouse, clique e tecla_ativar. */
static void processar_quadro(Interface *ui, RenderTexture2D tela, Rectangle destino, float dt)
{
    Tela tela_antes = ui->tela;
    SelecaoAlvo selecao_antes = ui->selecao;
    conter_duplo_clique(ui, dt);
    ui->comando = NADA;
    atalhos(ui);
    atualizar(ui, dt);
    renderizar(ui, tela, destino);
    if (ui->comando != NADA)
        som_tocar(SOM_CLIQUE);
    executar(ui, ui->comando);
    if (ui->selecao != selecao_antes)
        ui->foco = 0;
    if (ui->selecao != selecao_antes || ui->tela != tela_antes)
        ui->trava = TRAVA;
}

static void quadro_do_jogo(void)
{
    Interface *ui = &principal;
    Rectangle destino = area_tela();
    float escala = destino.width / LARGURA;
    if (escala <= 0.0f)
        escala = 1.0f;
    Vector2 mouse = GetMousePosition();
    ui->clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
#ifdef PLATFORM_WEB
    /* a página pode mostrar o canvas maior ou menor; cliques rápidos ficam guardados nela */
    double css_l = EM_ASM_DOUBLE({ return Module.canvas.getBoundingClientRect().width; });
    double css_a = EM_ASM_DOUBLE({ return Module.canvas.getBoundingClientRect().height; });
    if (css_l > 0 && css_a > 0)
    {
        mouse.x *= (float)(GetScreenWidth() / css_l);
        mouse.y *= (float)(GetScreenHeight() / css_a);
    }
    ui->clique |= EM_ASM_INT({ var c = window._clique | 0; window._clique = 0; return c; });
    static float gravar;
    gravar += GetFrameTime();
    if (gravar > 3)
    {
        gravar = 0;
        EM_ASM( FS.syncfs(false, function(e){}); );
    }
#endif
    ui->mouse = (Vector2){(mouse.x - destino.x) / escala, (mouse.y - destino.y) / escala};
    ui->tecla_ativar = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    processar_quadro(ui, tela_principal, destino, GetFrameTime());
    atualizar_musica(ui);
    som_atualizar(GetFrameTime());
}

int interface_executar(void)
{
    Interface *ui = &principal;
#ifdef PLATFORM_WEB
    EM_ASM(
        FS.mkdir('/dados');
        FS.mount(IDBFS, {}, '/dados');
        FS.syncfs(true, function(e){});
    );
    chdir("/dados");
#endif
    jogo_inicializar(&ui->jogo);
    opcoes_ler(ui);
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(LARGURA, ALTURA, NOME_JOGO " - Grupo 3");
    if (!IsWindowReady())
    {
        jogo_liberar(&ui->jogo);
        return EXIT_FAILURE;
    }
    SetWindowMinSize(850, 540);
    SetExitKey(KEY_NULL);
    tela_principal = LoadRenderTexture(LARGURA, ALTURA);
    if (!IsRenderTextureValid(tela_principal))
    {
        jogo_liberar(&ui->jogo);
        CloseWindow();
        return EXIT_FAILURE;
    }
    SetTextureFilter(tela_principal.texture, TEXTURE_FILTER_BILINEAR);
    graficos_iniciar();
    som_iniciar();
#ifdef PLATFORM_WEB
    emscripten_set_main_loop(quadro_do_jogo, 0, 1);
#else
    SetTargetFPS(60);
    while (!ui->encerrou)
    {
        if (WindowShouldClose())   /* o X da janela: pergunta antes, como o botão Sair */
            executar(ui, SAIR);
        if (!ui->encerrou)
            quadro_do_jogo();
    }

    opcoes_gravar(ui);
    som_finalizar();
    graficos_finalizar();
    UnloadRenderTexture(tela_principal);
    jogo_liberar(&ui->jogo);
    CloseWindow();
#endif
    return EXIT_SUCCESS;
}
