#include "interface.h"
#include "../campanha/jogo.h"
#include "../historico/desfazer.h"
#include "../historico/replay.h"
#include "../savegame/sessao.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LARGURA = 1280, ALTURA = 800, ITENS_POR_PAGINA = 7, EVENTOS_POR_PAGINA = 9 };

typedef enum {
    MENU, CONFIRMAR_NOVA, SELECAO, ACAMPAMENTO, BATALHA, HABILIDADES, INVENTARIO,
    EVOLUCAO, RESULTADO, SALVAMENTO, CARREGAMENTO, HISTORICO, REPLAY, CONFIGURACOES
} Tela;

typedef enum { LIVRE, ATAQUE, HABILIDADE } SelecaoAlvo;

typedef enum {
    NADA, VOLTAR, NOVA, CONFIRMA_NOVA, CONTINUAR, ABRIR_CARREGAR, ABRIR_SALVAR,
    CARREGAR, SALVAR, ABRIR_HISTORICO, ABRIR_CONFIG, SAIR, TROCAR_CLASSE, FORMAR,
    INICIAR_FASE, ABRIR_INVENTARIO, ABRIR_EVOLUCAO, PREPARAR_ATAQUE, DEFENDER,
    ESQUIVAR, ABRIR_HABILIDADES, DESFAZER, ENCERRAR_FASE, PROSSEGUIR, REPRODUZIR,
    PAUSA, ANTERIOR, PROXIMO, REINICIAR_REPLAY, PAGINA_ANTERIOR, PAGINA_PROXIMA,
    TELA_CHEIA, TROCAR_VELOCIDADE,
    CLASSE_0 = 100, MEMBRO_0 = 110, ALVO_0 = 120, HABILIDADE_0 = 140, ITEM_0 = 150,
    ATRIBUTO_0 = 170, DESBLOQUEIO_0 = 180
} Comando;

typedef struct {
    Jogo jogo;
    Replay replay;
    Tela tela;
    Tela origem;
    Tela origem_historico;
    int classe;
    int membro;
    int pagina;
    int foco;
    int botoes;
    int comando;
    int tecla_ativar;
    int encerrou;
    int rapido;
    int habilidade;
    int inspecionado;
    SelecaoAlvo selecao;
    Vector2 mouse;
    float relogio;
    char mensagem[160];
} Interface;

static const Color fundo = {17, 23, 29, 255};
static const Color painel = {29, 39, 46, 255};
static const Color painel_claro = {39, 52, 60, 255};
static const Color contorno = {78, 94, 98, 255};
static const Color dourado = {237, 188, 112, 255};
static const Color claro = {242, 234, 216, 255};
static const Color suave = {172, 188, 189, 255};
static const Color verde = {101, 209, 174, 255};
static const Color vermelho = {231, 125, 113, 255};
static const Color azul = {105, 168, 223, 255};

static const char *atributos_nomes[] = {
    "Vida", "Mana", "Ataque", "Defesa", "Velocidade", "Inteligência", "Sorte"
};

static Rectangle caixa(int x, int y, int largura, int altura)
{
    return (Rectangle){(float)x, (float)y, (float)largura, (float)altura};
}

static void quadro(Rectangle r, Color cor)
{
    DrawRectangleRec(r, cor);
    DrawRectangleLinesEx(r, 1, contorno);
}

static void txt(const char *texto, int x, int y, int tamanho, Color cor)
{
    DrawText(texto, x, y, tamanho, cor);
}

static void txt_limite(const char *texto, int x, int y, int tamanho, int largura, Color cor)
{
    if (MeasureText(texto, tamanho) <= largura)
    {
        txt(texto, x, y, tamanho, cor);
        return;
    }
    char curto[240];
    snprintf(curto, sizeof(curto), "%s", texto);
    size_t n = strlen(curto);
    while (n > 0 && MeasureText(curto, tamanho) + MeasureText("...", tamanho) > largura)
    {
        --n;
        while (n > 0 && ((unsigned char)curto[n] & 0xC0) == 0x80)
            --n;
        curto[n] = '\0';
    }
    txt(TextFormat("%s...", curto), x, y, tamanho, cor);
}

static void titulo(const char *titulo_tela, const char *subtitulo)
{
    txt(titulo_tela, 40, 37, 36, claro);
    if (subtitulo != NULL)
        txt(subtitulo, 42, 86, 17, suave);
    DrawLine(40, 117, 1240, 117, contorno);
}

static void rodape(const Interface *ui)
{
    DrawLine(40, 740, 1240, 740, contorno);
    txt_limite(ui->mensagem, 42, 755, 18, 780, dourado);
    txt("Tab / setas · foco    Enter · selecionar    Esc · voltar", 820, 758, 15, suave);
}

static int interacao(Interface *ui, Rectangle r, int ativo, int comando, int *focado)
{
    int mouse = CheckCollisionPointRec(ui->mouse, r);
    *focado = 0;
    if (!ativo)
        return mouse;

    *focado = ui->foco == ui->botoes++;
    if ((mouse && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || (*focado && ui->tecla_ativar))
        ui->comando = comando;
    return mouse;
}

static void botao(Interface *ui, Rectangle r, const char *texto, int ativo, int principal, int comando)
{
    int foco;
    int mouse = interacao(ui, r, ativo, comando, &foco);
    Color base = !ativo ? painel : (principal ? dourado : (mouse ? painel_claro : painel));
    Color letra = !ativo ? suave : (principal ? fundo : claro);
    DrawRectangleRec(r, base);
    DrawRectangleLinesEx(r, foco ? 2 : 1, foco || (mouse && ativo) ? verde : contorno);
    const int tamanho = 18;
    txt_limite(texto, (int)r.x + 13, (int)(r.y + (r.height - tamanho) / 2), tamanho,
               (int)r.width - 24, letra);
}

static void barra(int x, int y, int largura, int valor, int max, Color cor)
{
    float proporcao = max > 0 ? (float)valor / (float)max : 0.0f;
    if (proporcao < 0.0f)
        proporcao = 0.0f;
    if (proporcao > 1.0f)
        proporcao = 1.0f;
    DrawRectangle(x, y, largura, 7, fundo);
    DrawRectangle(x, y, (int)((float)largura * proporcao), 7, cor);
}

static void couro(int x, int y, int w, int h, Color cor)
{
    DrawRectangle(x, y + 13, w, h - 13, cor);
    for (int i = 0; i < w; i += 28)
        DrawRectangle(x + i, y, w - i < 15 ? w - i : 15, 18, cor);
}

static void brasao(int cx, int cy)
{
    DrawCircleLines(cx, cy, 73.0f, dourado);
    DrawCircleLines(cx, cy, 66.0f, contorno);
    DrawTriangle((Vector2){cx - 27, cy + 6}, (Vector2){cx, cy + 48},
                 (Vector2){cx + 27, cy + 6}, dourado);
    DrawRectangle(cx - 27, cy - 30, 54, 38, dourado);
    DrawRectangle(cx - 4, cy - 23, 8, 52, painel);
    DrawRectangle(cx - 16, cy - 7, 32, 6, painel);
}

static void menu(Interface *ui)
{
    DrawRectangleGradientH(0, 0, LARGURA, ALTURA, fundo, (Color){36, 48, 51, 255});
    DrawCircleGradient((Vector2){980, 289}, 230.0f, (Color){83, 88, 62, 255}, (Color){33, 44, 49, 255});
    DrawCircle(1010, 255, 75.0f, (Color){180, 157, 107, 255});
    DrawTriangle((Vector2){547, 663}, (Vector2){772, 384}, (Vector2){1048, 663}, painel_claro);
    DrawTriangle((Vector2){785, 684}, (Vector2){1138, 365}, (Vector2){1280, 648}, painel_claro);
    couro(743, 548, 485, 170, fundo);
    couro(795, 464, 82, 249, fundo);
    couro(1085, 435, 91, 278, fundo);
    couro(936, 388, 101, 325, fundo);
    DrawRectangle(977, 340, 4, 53, dourado);
    DrawTriangle((Vector2){981, 345}, (Vector2){981, 384}, (Vector2){1052, 358}, vermelho);
    DrawRectangle(963, 609, 48, 108, painel);
    DrawCircle(987, 609, 24.0f, painel);
    brasao(668, 239);

    txt("AVENTURA MEDIEVAL", 56, 100, 20, dourado);
    txt("RPG de Batalha", 53, 141, 65, claro);
    txt("por Turnos", 56, 214, 52, claro);
    txt("Forme sua equipe e atravesse quatro fases.", 57, 291, 20, suave);

    const char *nomes[] = {
        "Nova aventura", "Continuar", "Carregar jogo", "Histórico", "Configurações", "Sair"
    };
    const int acoes[] = {
        NOVA, CONTINUAR, ABRIR_CARREGAR, ABRIR_HISTORICO, ABRIR_CONFIG, SAIR
    };
    for (int i = 0; i < 6; ++i)
        botao(ui, caixa(57, 342 + i * 59, 347, 46), nomes[i],
              i != 1 || ui->jogo.equipe.quantidade > 0 || save_existe(SAVE_ARQUIVO),
              i == 0, acoes[i]);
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
    txt_limite(TextFormat("%s · %d MP · %s%s", habilidade_tipo(h->tipo), h->custo_mp,
                          h->alvo_em_area ? "área" : "alvo único",
                          h->poder > 0 ? TextFormat(" · poder %d", h->poder) : ""),
               x, y, 15, largura, suave);
    if (h->tipo_efeito != 0)
        txt_limite(TextFormat("%s · %d turno(s)", efeito_nome(h->tipo_efeito), h->duracao_efeito),
                    x, y + 19, 14, largura, verde);
}

static void selecao(Interface *ui)
{
    Equipe *equipe = &ui->jogo.equipe;
    titulo("Formação da equipe", "Escolha cinco personagens. Cada personagem tem uma classe própria.");
    for (int i = CLASSE_TANK; i <= CLASSE_ASSASSINO; ++i)
    {
        ClassePersonagem classe = (ClassePersonagem)i;
        int x = 40 + (i % 2) * 318;
        int y = 145 + (i / 2) * 97;
        Rectangle r = caixa(x, y, 304, 83);
        int foco;
        int mouse = interacao(ui, r, 1, CLASSE_0 + i, &foco);
        quadro(r, ui->classe == i || mouse ? painel_claro : painel);
        if (foco || ui->classe == i)
            DrawRectangleLinesEx(r, 2, dourado);
        txt(personagem_nome_classe(classe), x + 15, y + 12, 23, claro);
        txt(classe_nome(classe), x + 15, y + 45, 17, suave);
        if (escolhido(equipe, classe))
            txt("Na equipe", x + 207, y + 44, 15, verde);
    }

    quadro(caixa(40, 451, 622, 175), painel);
    txt(TextFormat("Equipe · %d/%d", equipe->quantidade, MAX_EQUIPE), 57, 466, 24, dourado);
    for (int i = 0; i < equipe->quantidade; ++i)
        txt(equipe->membros[i].nome, 57 + (i % 3) * 198, 515 + (i / 3) * 40, 19, claro);

    ClassePersonagem classe = (ClassePersonagem)ui->classe;
    Atributos a = classe_atributos_base(classe);
    quadro(caixa(682, 145, 558, 481), painel);
    txt(TextFormat("%s · %s", personagem_nome_classe(classe), classe_nome(classe)), 705, 163, 26, claro);
    txt(TextFormat("HP %d   MP %d   Ataque %d   Defesa %d", a.hp_max, a.mp_max, a.ataque, a.defesa),
        706, 203, 17, verde);
    txt(TextFormat("Velocidade %d   Inteligência %d   Sorte %d", a.velocidade, a.inteligencia, a.sorte),
        706, 231, 17, suave);

    Habilidade habilidades[MAX_HABILIDADES];
    int total = classe_habilidades_iniciais(classe, habilidades, MAX_HABILIDADES);
    for (int i = 0; i < total; ++i)
    {
        const Habilidade *h = &habilidades[i];
        int y = 281 + 73 * i;
        txt(TextFormat("%s%s", h->nome, h->desbloqueada ? "" : " · nível 2"), 706, y, 20, claro);
        resumo_habilidade(h, 707, y + 25, 490);
    }
    int presente = escolhido(equipe, classe);
    botao(ui, caixa(40, 664, 175, 47), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(682, 664, 270, 47), presente ? "Retirar da equipe" : "Adicionar à equipe",
          presente || equipe->quantidade < MAX_EQUIPE, 0, TROCAR_CLASSE);
    botao(ui, caixa(963, 664, 277, 47), "Confirmar formação", equipe->quantidade == MAX_EQUIPE, 1, FORMAR);
}

static void cartao_campanha(const Combatente *c, int i)
{
    int x = 40 + i * 242;
    quadro(caixa(x, 302, 232, 183), painel);
    txt(c->nome, x + 13, 316, 23, claro);
    txt(TextFormat("%s · Nv. %d", classe_nome(c->classe), c->nivel), x + 13, 351, 16, dourado);
    txt(TextFormat("HP %d/%d", c->atributos.hp, combatente_hp_max(c)), x + 13, 386, 15, suave);
    barra(x + 13, 410, 205, c->atributos.hp, combatente_hp_max(c), verde);
    txt(TextFormat("MP %d/%d", c->atributos.mp, combatente_mp_max(c)), x + 13, 438, 15, suave);
    barra(x + 13, 462, 205, c->atributos.mp, combatente_mp_max(c), azul);
}

static void acampamento(Interface *ui)
{
    const Campanha *c = &ui->jogo.campanha;
    int final = campanha_concluida(c);
    titulo("Acampamento", final ? "O chefe foi derrotado." : "Prepare a equipe para o próximo confronto.");
    for (int i = FASE_1; i <= FASE_BOSS; ++i)
    {
        int x = 40 + (i - FASE_1) * 302;
        int vencida = i <= c->fases.fases_concluidas;
        int atual = !final && i == (int)c->fases.fase_atual;
        quadro(caixa(x, 144, 294, 102), vencida || atual ? painel_claro : painel);
        txt(jogo_nome_fase((TipoFase)i), x + 15, 162, 20, claro);
        txt(vencida ? "Concluída" : (atual ? "Próxima batalha" : "Adiante"),
            x + 15, 205, 16, vencida ? verde : (atual ? dourado : suave));
    }
    txt(TextFormat("Equipe · %d pontos de atributo · %d tentativas", ui->jogo.equipe.pontos_atributo,
                   c->tentativas_restantes), 40, 265, 21, suave);
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
        cartao_campanha(&ui->jogo.equipe.membros[i], i);

    botao(ui, caixa(40, 521, 278, 47), "Inventário e equipamentos", 1, 0, ABRIR_INVENTARIO);
    botao(ui, caixa(332, 521, 248, 47), "Evolução e atributos", 1, 0, ABRIR_EVOLUCAO);
    botao(ui, caixa(594, 521, 197, 47), "Histórico", 1, 0, ABRIR_HISTORICO);
    botao(ui, caixa(807, 521, 185, 47), "Salvar jogo", 1, 0, ABRIR_SALVAR);
    botao(ui, caixa(40, 659, 183, 47), "Menu principal", 1, 0, VOLTAR);
    botao(ui, caixa(924, 659, 316, 47), "Iniciar batalha", !final, 1, INICIAR_FASE);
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

static void alvo_cartao(Interface *ui, Combatente *c, int x, int y, int w)
{
    int vivo = combatente_esta_vivo(c);
    int atual = c == ui->jogo.atual;
    int jogador = ui->jogo.turno_aliado;
    int selecionavel = vivo || ui->selecao == LIVRE;
    if (ui->selecao == ATAQUE)
        selecionavel = vivo && jogador && c->time == TIME_INIMIGO;
    if (ui->selecao == HABILIDADE)
        selecionavel = jogador && batalha_pode_usar_habilidade(&ui->jogo.batalha,
                                                               ui->jogo.atual, ui->habilidade, c);
    Rectangle r = caixa(x, y, w, 73);
    int foco;
    int mouse = interacao(ui, r, selecionavel, ALVO_0 + c->id, &foco);
    quadro(r, atual || (mouse && selecionavel) ? painel_claro : painel);
    if (foco || atual || c->id == ui->inspecionado || (ui->selecao != LIVRE && selecionavel))
        DrawRectangleLinesEx(r, 2, atual ? dourado : verde);
    DrawRectangle(x, y, 4, 73, vivo ? (c->time == TIME_ALIADO ? verde : vermelho) : contorno);
    txt_limite(c->nome, x + 12, y + 8, 17, w - 96, vivo ? claro : suave);
    if (!vivo)
        txt("Derrotado", x + w - 84, y + 9, 13, vermelho);
    else if (atual)
        txt("Em turno", x + w - 77, y + 9, 13, dourado);

    txt(TextFormat("HP %d/%d", c->atributos.hp, combatente_hp_max(c)), x + 12, y + 32, 13, suave);
    txt(TextFormat("MP %d/%d", c->atributos.mp, combatente_mp_max(c)), x + w / 2 + 6, y + 32, 13, suave);
    barra(x + 12, y + 53, w / 2 - 20, c->atributos.hp, combatente_hp_max(c), c->time == TIME_ALIADO ? verde : vermelho);
    barra(x + w / 2 + 6, y + 53, w / 2 - 18, c->atributos.mp, combatente_mp_max(c), azul);
}

static Combatente *buscar_alvo(Jogo *j, int id)
{
    if (id > 0 && id <= j->equipe.quantidade)
        return &j->equipe.membros[id - 1];
    int i = id - MAX_EQUIPE - 1;
    if (i >= 0 && i < j->batalha.qtd_inimigos)
        return &j->batalha.inimigos[i];
    return NULL;
}

static void detalhes_batalha(Interface *ui)
{
    Batalha *b = &ui->jogo.batalha;
    quadro(caixa(893, 145, 347, 500), painel);
    txt("Fila de iniciativa", 909, 159, 22, dourado);
    const NoFila *no = b->ordem_turnos.inicio;
    for (int i = 0; no != NULL && i < MAX_EQUIPE + MAX_INIMIGOS; ++i, no = no->prox)
        txt_limite(TextFormat("%d. %s", i + 1, no->participante->nome),
                   909, 195 + i * 18, 15, 311, no->participante->time == TIME_ALIADO ? verde : suave);

    DrawLine(909, 425, 1224, 425, contorno);
    Combatente *c = buscar_alvo(&ui->jogo, ui->inspecionado);
    if (c == NULL)
        c = ui->jogo.atual;
    txt("Efeitos ativos", 909, 438, 21, dourado);
    if (c == NULL)
    {
        txt("Selecione um combatente", 910, 471, 16, suave);
        return;
    }

    txt_limite(c->nome, 909, 472, 19, 320, claro);
    int y = 505;
    if (c->defendendo || c->esquivando)
    {
        txt(c->defendendo ? "Postura defensiva" : "Esquiva preparada", 909, y, 15, verde);
        y += 22;
    }
    const Efeito *e = combatente_esta_vivo(c) ? c->efeitos.topo : NULL;
    if (e == NULL && !c->defendendo && !c->esquivando)
        txt("Sem efeitos ativos", 909, y, 15, suave);
    for (; e != NULL && y < 614; e = e->prox, y += 23)
        txt_limite(TextFormat("%s · %d turno(s)", efeito_nome(e->tipo), e->duracao), 909, y, 15, 315, suave);
}

static void batalha(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Batalha *b = &j->batalha;
    const char *sub = j->atual != NULL ? TextFormat("Turno %d · %s", b->turno_atual, j->atual->nome)
                                      : TextFormat("Turno %d", b->turno_atual);
    if (b->estado == BATALHA_VITORIA)
        sub = "Vitória · confirme para receber as recompensas";
    if (b->estado == BATALHA_DERROTA)
        sub = "Derrota · confirme para registrar o resultado";
    if (ui->selecao == ATAQUE)
        sub = "Selecione um inimigo vivo para atacar.";
    if (ui->selecao == HABILIDADE && j->atual != NULL)
        sub = TextFormat("%s · selecione um alvo válido", j->atual->habilidades[ui->habilidade].nome);
    titulo(jogo_nome_fase(j->campanha.fases.fase_atual), sub);
    txt("Aliados", 40, 143, 21, verde);
    txt("Adversários", 362, 143, 21, vermelho);

    for (int i = 0; i < j->equipe.quantidade; ++i)
        alvo_cartao(ui, &j->equipe.membros[i], 40, 180 + i * 83, 302);

    for (int i = 0; i < b->qtd_inimigos; ++i)
        alvo_cartao(ui, &b->inimigos[i], 362 + (i % 2) * 260, 180 + (i / 2) * 83, 251);
    detalhes_batalha(ui);

    quadro(caixa(362, 518, 511, 127), painel);
    txt("Últimos acontecimentos", 374, 528, 18, dourado);
    const NoLog *n = b->historico.fim;
    for (int i = 0; n != NULL && i < 4; ++i, n = n->anterior)
        txt_limite(TextFormat("%s%s%s · %s", n->ator, n->ator[0] ? " " : "",
                             n->valor > 0 ? TextFormat("(%d)", n->valor) : "", n->descricao),
                   374, 554 + 19 * i, 14, 485, n->desfeito ? suave : claro);

    int ativo = j->turno_aliado && b->estado == BATALHA_EM_ANDAMENTO;
    botao(ui, caixa(40, 665, 129, 42), "Atacar", ativo, 1, PREPARAR_ATAQUE);
    botao(ui, caixa(178, 665, 129, 42), "Defender", ativo, 0, DEFENDER);
    botao(ui, caixa(316, 665, 126, 42), "Esquivar", ativo, 0, ESQUIVAR);
    botao(ui, caixa(451, 665, 141, 42), "Habilidades", ativo, 0, ABRIR_HABILIDADES);
    botao(ui, caixa(601, 665, 135, 42), "Inventário", 1, 0, ABRIR_INVENTARIO);
    int restantes = b->acoes_desfazer != NULL ? MAX_DESFAZER - b->acoes_desfazer->usos : 0;
    botao(ui, caixa(745, 665, 172, 42), TextFormat("Desfazer · %d", restantes),
          desfazer_acoes_pode_usar(b->acoes_desfazer), 0, DESFAZER);
    if (b->estado != BATALHA_EM_ANDAMENTO)
        botao(ui, caixa(927, 665, 313, 42), "Confirmar resultado", 1, 1, ENCERRAR_FASE);
    else
        botao(ui, caixa(927, 665, 313, 42), "Histórico", 1, 0, ABRIR_HISTORICO);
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

static void habilidades(Interface *ui)
{
    Combatente *c = ui->jogo.atual;
    titulo("Habilidades", c != NULL ? TextFormat("%s · %d MP disponíveis", c->nome, c->atributos.mp) : "Turno indisponível");
    for (int i = 0; c != NULL && i < c->qtd_habilidades; ++i)
    {
        const Habilidade *h = &c->habilidades[i];
        int y = 147 + 125 * i;
        int pode = pode_escolher_habilidade(ui, i);
        quadro(caixa(40, y, 1200, 108), painel);
        txt_limite(h->nome, 62, y + 13, 23, 750, claro);
        resumo_habilidade(h, 63, y + 46, 750);
        const char *acao = h->alvo_em_area ? "Usar em área" : "Escolher alvo";
        if (!h->desbloqueada)
            acao = "Bloqueada até nível 2";
        else if (c->atributos.mp < h->custo_mp)
            acao = "Mana insuficiente";
        else if (!pode)
            acao = "Sem alvo válido";
        botao(ui, caixa(909, y + 31, 305, 46), acao, pode, pode, HABILIDADE_0 + i);
    }
    botao(ui, caixa(40, 666, 205, 45), "Voltar à batalha", 1, 0, VOLTAR);
}

static const char *nome_item_tipo(const Item *item)
{
    switch (item->tipo)
    {
    case POCAO: return "Poção";
    case ARMA: return "Arma";
    case ARMADURA: return "Armadura";
    default: return "Acessório";
    }
}

static void descricao_item(const Item *i, int x, int y)
{
    if (i->tipo == POCAO)
        txt(TextFormat("Recupera %d HP e %d MP", i->recupera_hp, i->recupera_mana), x, y, 16, suave);
    else
    {
        const char *descricao = TextFormat("ATQ %+d   DEF %+d   HP %+d   MP %+d   VEL %+d   INT %+d   SOR %+d",
                                           i->bonus_ataque, i->bonus_defesa, i->bonus_vida, i->bonus_mana,
                                           i->bonus_velocidade, i->bonus_inteligencia, i->bonus_sorte);
        txt(descricao, x, y, 15, suave);
    }
}

static const NoItem *item_indice(const ListaInventario *lista, int indice)
{
    const NoItem *no = lista->inicio;
    while (no != NULL && indice-- > 0)
        no = no->prox;
    return no;
}

static void escolher_membro(Interface *ui)
{
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
        botao(ui, caixa(40 + i * 242, 145, 230, 41), ui->jogo.equipe.membros[i].nome, 1,
              ui->membro == i, MEMBRO_0 + i);
}

static int pode_pocao(const Jogo *j, const Item *i)
{
    return j->turno_aliado && j->atual != NULL && j->batalha.estado == BATALHA_EM_ANDAMENTO &&
           i->tipo == POCAO &&
           ((i->recupera_hp > 0 && j->atual->atributos.hp < combatente_hp_max(j->atual)) ||
            (i->recupera_mana > 0 && j->atual->atributos.mp < combatente_mp_max(j->atual)));
}

static void inventario(Interface *ui)
{
    Jogo *j = &ui->jogo;
    const ListaInventario *lista = &j->inventario;
    int batalha_ativa = ui->origem == BATALHA;
    titulo("Inventário", batalha_ativa
           ? (j->atual != NULL ? TextFormat("Poções para %s", j->atual->nome) : "Poções disponíveis para a equipe")
           : "Selecione quem vai receber um equipamento.");
    if (!batalha_ativa)
        escolher_membro(ui);

    int inicio = ui->pagina * ITENS_POR_PAGINA;
    const NoItem *no = item_indice(lista, inicio);
    if (no == NULL)
        txt("Inventário vazio", 42, 230, 22, suave);

    for (int i = 0; i < ITENS_POR_PAGINA && no != NULL; ++i, no = no->prox)
    {
        int y = 204 + i * 61;
        const Item *item = &no->item;
        quadro(caixa(40, y, 1200, 55), painel);
        txt_limite(TextFormat("%s · %s ×%d", item->nome, nome_item_tipo(item), item->quantidade),
                   55, y + 6, 19, 780, claro);
        descricao_item(item, 56, y + 31);
        int ativo = batalha_ativa ? pode_pocao(j, item) : item->tipo != POCAO;
        const char *acao = batalha_ativa ? (item->tipo == POCAO ? "Usar poção" : "Equipar no acampamento")
                                        : (item->tipo == POCAO ? "Uso em batalha" : "Equipar");
        botao(ui, caixa(936, y + 7, 289, 41), acao, ativo, ativo, ITEM_0 + i);
    }
    botao(ui, caixa(40, 665, 180, 45), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(822, 665, 197, 45), "Página anterior", inicio > 0, 0, PAGINA_ANTERIOR);
    botao(ui, caixa(1029, 665, 211, 45), "Próxima página", inicio + ITENS_POR_PAGINA < lista->tamanho,
          0, PAGINA_PROXIMA);
}

static void evolucao(Interface *ui)
{
    Jogo *j = &ui->jogo;
    Combatente *c = &j->equipe.membros[ui->membro];
    int pontos = j->equipe.pontos_atributo;
    titulo("Evolução da equipe", TextFormat("%d ponto(s) disponíveis · %s no nível %d", pontos, c->nome, c->nivel));
    escolher_membro(ui);

    quadro(caixa(40, 204, 354, 431), painel);
    txt("Atributos", 55, 220, 22, dourado);
    const int a[] = {combatente_hp_max(c), combatente_mp_max(c), combatente_ataque(c),
        combatente_defesa(c), combatente_velocidade(c), combatente_inteligencia(c), combatente_sorte(c)};
    for (int i = 0; i < 7; ++i)
    {
        int y = 259 + i * 51;
        txt(TextFormat("%s · %d", atributos_nomes[i], a[i]), 55, y + 10, 18, claro);
        botao(ui, caixa(235, y, 145, 38), "+ 1 ponto", pontos > 0, 0, ATRIBUTO_0 + i);
    }

    quadro(caixa(410, 204, 830, 298), painel);
    txt("Habilidades", 425, 220, 22, dourado);
    for (int i = 0; i < c->qtd_habilidades; ++i)
    {
        const Habilidade *h = &c->habilidades[i];
        int y = 257 + 59 * i;
        txt_limite(h->nome, 425, y, 18, 450, claro);
        resumo_habilidade(h, 425, y + 21, 480);
        botao(ui, caixa(1000, y, 224, 38),
              h->desbloqueada ? "Disponível" : (c->nivel >= 2 ? "Desbloquear" : "Exige nível 2"),
              !h->desbloqueada && c->nivel >= 2, 0, DESBLOQUEIO_0 + i);
    }

    quadro(caixa(410, 516, 830, 119), painel);
    txt("Equipamentos", 425, 529, 21, dourado);
    txt_limite(TextFormat("Arma · %s     Armadura · %s     Acessório · %s",
                          c->tem_arma ? c->arma.nome : "vazio",
                          c->tem_armadura ? c->armadura.nome : "vazio",
                          c->tem_acessorio ? c->acessorio.nome : "vazio"),
               425, 566, 17, 789, claro);
    botao(ui, caixa(40, 663, 180, 45), "Voltar", 1, 0, VOLTAR);
}

static void resultado(Interface *ui)
{
    const Jogo *j = &ui->jogo;
    int ganhou = j->resultado == CAMPANHA_AVANCOU || j->resultado == CAMPANHA_CONCLUIDA;
    int final = j->resultado == CAMPANHA_CONCLUIDA;
    titulo(ganhou ? (final ? "Campanha concluída" : "Vitória") : "Derrota",
           ganhou ? (final ? "A fortaleza caiu e o chefe foi derrotado." : "A equipe descansou para a próxima fase.")
                  : (j->resultado == CAMPANHA_REINICIADA ? "Tentativas esgotadas. A campanha voltou à primeira fase."
                                                         : "A fase pode ser tentada novamente."));
    quadro(caixa(40, 153, 1200, 396), painel);
    brasao(215, 343);
    txt(ganhou ? "Recompensas" : "Retorno ao acampamento", 345, 214, 32, dourado);
    txt(TextFormat("%d vitória(s) · %d tentativa(s) restantes", j->campanha.vitorias,
                   j->campanha.tentativas_restantes), 347, 272, 21, claro);
    if (ganhou)
    {
        txt("+1 nível para cada personagem", 347, 336, 23, verde);
        txt("+2 pontos de atributo para a equipe", 347, 379, 23, verde);
        if (j->tem_recompensa)
            txt(TextFormat("%s ×%d", j->recompensa.nome, j->recompensa.quantidade), 347, 428, 25, claro);
    }
    else
        txt(jogo_nome_fase(j->campanha.fases.fase_atual), 347, 336, 23, claro);

    botao(ui, caixa(40, 659, 220, 47), "Histórico", 1, 0, ABRIR_HISTORICO);
    botao(ui, caixa(274, 659, 228, 47), "Salvar jogo", 1, 0, ABRIR_SALVAR);
    botao(ui, caixa(894, 659, 346, 47), "Ir para o acampamento", 1, 1, PROSSEGUIR);
}

static const LogBatalha *livro(const Interface *ui)
{
    return ui->jogo.em_batalha ? &ui->jogo.batalha.historico : &ui->jogo.historico;
}

static void linha_evento(const NoLog *n, int y)
{
    quadro(caixa(40, y, 1200, 45), painel);
    txt(TextFormat("#%d · %s", n->sequencia, evento_nome(n->tipo)), 52, y + 13, 16, dourado);
    txt_limite(n->ator, 235, y + 13, 16, 173, claro);
    txt_limite(n->alvo, 419, y + 13, 16, 175, claro);
    txt_limite(n->descricao, 600, y + 13, 16, 420, n->desfeito ? suave : claro);
    if (n->valor > 0)
        txt(TextFormat("%d", n->valor), 1023, y + 13, 16, verde);
    if (n->desfeito)
        txt("DESFEITO", 1111, y + 13, 16, vermelho);
}

static void historico(Interface *ui)
{
    const LogBatalha *log = livro(ui);
    titulo("Histórico", TextFormat("%d acontecimento(s) %s.", log->quantidade,
                                 ui->jogo.em_batalha ? "nesta batalha" : "na campanha"));
    if (log->inicio == NULL)
        txt("Nenhuma batalha registrada.", 43, 174, 21, suave);

    int inicio = ui->pagina * EVENTOS_POR_PAGINA;
    const NoLog *n = log->inicio;
    while (n != NULL && n->sequencia <= inicio)
        n = n->prox;
    for (int i = 0; i < EVENTOS_POR_PAGINA && n != NULL; ++i, n = n->prox)
        linha_evento(n, 146 + i * 53);
    if (log->quantidade > 0)
        txt(TextFormat("Página %d de %d", ui->pagina + 1,
                       (log->quantidade + EVENTOS_POR_PAGINA - 1) / EVENTOS_POR_PAGINA),
            41, 631, 17, suave);
    botao(ui, caixa(40, 662, 163, 44), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(215, 662, 206, 44), "Página anterior", inicio > 0, 0, PAGINA_ANTERIOR);
    botao(ui, caixa(432, 662, 207, 44), "Próxima página", inicio + EVENTOS_POR_PAGINA < log->quantidade,
          0, PAGINA_PROXIMA);
    botao(ui, caixa(1006, 662, 234, 44), "Ver replay", log->quantidade > 0, 1, REPRODUZIR);
}

static void tela_replay(Interface *ui)
{
    Replay *r = &ui->replay;
    const NoLog *n = replay_atual(r);
    int total = r->historico != NULL ? r->historico->quantidade : 0;
    titulo("Replay da batalha", TextFormat("Evento %d de %d · %s", r->posicao, total,
                                          r->reproduzindo ? "Reproduzindo" : "Pausado"));
    quadro(caixa(40, 150, 1200, 410), painel);
    brasao(219, 337);
    if (n == NULL)
        txt("Início da reprodução", 351, 309, 32, claro);
    else
    {
        txt(TextFormat("%s · turno %d", evento_nome(n->tipo), n->rodada), 350, 208, 25, dourado);
        txt_limite(n->descricao, 350, 266, 38, 834, claro);
        if (n->ator[0] || n->alvo[0])
            txt_limite(TextFormat("%s%s%s", n->ator, n->ator[0] && n->alvo[0] ? " para " : "", n->alvo),
                       352, 330, 22, 812, suave);
        if (n->valor > 0)
            txt(TextFormat("Valor · %d", n->valor), 352, 385, 22, verde);
        if (n->referencia > 0)
            txt(TextFormat("Evento relacionado · #%d", n->referencia), 352, 427, 17, suave);
        if (n->desfeito)
            txt("AÇÃO DESFEITA", 352, 477, 21, vermelho);
    }
    barra(40, 579, 1200, r->posicao, total, dourado);
    botao(ui, caixa(40, 659, 156, 46), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(529, 659, 161, 46), "Reiniciar", total > 0, 0, REINICIAR_REPLAY);
    botao(ui, caixa(702, 659, 158, 46), "Anterior", r->posicao > 1, 0, ANTERIOR);
    botao(ui, caixa(872, 659, 185, 46), r->reproduzindo ? "Pausar" : "Reproduzir",
          !replay_finalizado(r), 1, PAUSA);
    botao(ui, caixa(1069, 659, 171, 46), "Próximo", !replay_finalizado(r), 0, PROXIMO);
}

static void tela_arquivo(Interface *ui, int salvar)
{
    titulo(salvar ? "Salvar jogo" : "Carregar jogo",
           salvar ? "O progresso é salvo entre batalhas." : "Retome a campanha a partir do último salvamento.");
    quadro(caixa(40, 148, 1200, 338), painel);
    txt(SAVE_ARQUIVO, 62, 178, 32, claro);
    txt(save_existe(SAVE_ARQUIVO) ? "Salvamento encontrado." : "Nenhum salvamento encontrado.",
        63, 239, 21, suave);
    if (salvar)
        txt("Inclui equipe, atributos, equipamentos, itens e todo o histórico.", 63, 295, 21, suave);
    if (salvar && save_existe(SAVE_ARQUIVO))
        txt("Salvar substituirá o arquivo atual.", 63, 336, 20, dourado);
    botao(ui, caixa(40, 662, 185, 45), "Voltar", 1, 0, VOLTAR);
    botao(ui, caixa(997, 662, 243, 45), salvar ? "Salvar agora" : "Carregar agora",
          !ui->jogo.em_batalha && (salvar || save_existe(SAVE_ARQUIVO)), 1, salvar ? SALVAR : CARREGAR);
}

static void configuracoes(Interface *ui)
{
    titulo("Configurações", "Ajuste a janela e o ritmo dos turnos.");
    quadro(caixa(40, 145, 1200, 210), painel);
    txt("Modo de exibição", 60, 180, 23, claro);
    txt("Velocidade dos turnos e do replay", 60, 275, 23, claro);
    botao(ui, caixa(922, 165, 294, 50), IsWindowFullscreen() ? "Tela cheia" : "Janela",
          1, 0, TELA_CHEIA);
    botao(ui, caixa(922, 260, 294, 50), ui->rapido ? "Rápida" : "Normal",
          1, 0, TROCAR_VELOCIDADE);
    botao(ui, caixa(40, 658, 185, 45), "Voltar", 1, 0, VOLTAR);
}

static void desenhar(Interface *ui)
{
    ClearBackground(fundo);
    ui->botoes = 0;
    switch (ui->tela)
    {
    case MENU: menu(ui); break;
    case SELECAO: selecao(ui); break;
    case ACAMPAMENTO: acampamento(ui); break;
    case BATALHA: batalha(ui); break;
    case HABILIDADES: habilidades(ui); break;
    case INVENTARIO: inventario(ui); break;
    case EVOLUCAO: evolucao(ui); break;
    case RESULTADO: resultado(ui); break;
    case SALVAMENTO: tela_arquivo(ui, 1); break;
    case CARREGAMENTO: tela_arquivo(ui, 0); break;
    case HISTORICO: historico(ui); break;
    case REPLAY: tela_replay(ui); break;
    case CONFIGURACOES: configuracoes(ui); break;
    case CONFIRMAR_NOVA:
        titulo("Nova aventura", "Iniciar outra aventura encerrará a sessão em andamento.");
        botao(ui, caixa(40, 165, 179, 46), "Voltar", 1, 0, VOLTAR);
        botao(ui, caixa(233, 165, 268, 46), "Criar nova equipe", 1, 1, CONFIRMA_NOVA);
        break;
    }
    rodape(ui);
}

static void mensagem(Interface *ui, const char *texto)
{
    snprintf(ui->mensagem, sizeof(ui->mensagem), "%s", texto);
}

static void abrir(Interface *ui, Tela tela)
{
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
    case BATALHA:
        if (ui->selecao != LIVRE)
            ui->selecao = LIVRE;
        else
            abrir(ui, MENU);
        break;
    case RESULTADO: abrir(ui, ACAMPAMENTO); break;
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
    ui->selecao = LIVRE;
    ui->inspecionado = alvo != NULL ? alvo->id : 0;
    ui->relogio = 0.0f;
    mensagem(ui, "");
    return 1;
}

static void comandos_de_lista(Interface *ui, int comando)
{
    Jogo *j = &ui->jogo;
    if (comando >= CLASSE_0 && comando <= CLASSE_0 + CLASSE_ASSASSINO)
        ui->classe = comando - CLASSE_0;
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
            if (jogo_equipar(j, ui->membro, item.nome))
                mensagem(ui, TextFormat("%s equipou %s.", j->equipe.membros[ui->membro].nome, item.nome));
            else
                mensagem(ui, "Equipamento indisponível.");
            if (ui->pagina > 0 && ui->pagina * ITENS_POR_PAGINA >= j->inventario.tamanho)
                --ui->pagina;
        }
    }
    else if (comando >= ATRIBUTO_0 && comando <= ATRIBUTO_0 + ATRIB_SORTE)
    {
        if (jogo_distribuir_ponto(j, ui->membro, (TipoAtributo)(comando - ATRIBUTO_0)))
            mensagem(ui, "Ponto de atributo distribuído.");
    }
    else if (comando >= DESBLOQUEIO_0 && comando < DESBLOQUEIO_0 + MAX_HABILIDADES)
    {
        if (jogo_desbloquear(j, ui->membro, comando - DESBLOQUEIO_0))
            mensagem(ui, "Habilidade desbloqueada.");
    }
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
            abrir(ui, CARREGAMENTO);
        else
            abrir(ui, j->equipe.quantidade == MAX_EQUIPE ? ACAMPAMENTO : SELECAO);
        break;
    case ABRIR_CARREGAR: abrir(ui, CARREGAMENTO); break;
    case ABRIR_SALVAR:
        ui->origem = ui->tela;
        abrir(ui, SALVAMENTO);
        break;
    case CARREGAR:
    {
        ResultadoSave res = save_sessao_carregar(j, SAVE_ARQUIVO);
        if (res == SAVE_SUCESSO)
            abrir(ui, ACAMPAMENTO);
        mensagem(ui, res == SAVE_SUCESSO ? "Campanha carregada." : save_mensagem(res));
        break;
    }
    case SALVAR:
    {
        ResultadoSave res = save_sessao_gravar(j, SAVE_ARQUIVO);
        mensagem(ui, res == SAVE_SUCESSO ? "Campanha salva." : save_mensagem(res));
        break;
    }
    case ABRIR_CONFIG: abrir(ui, CONFIGURACOES); break;
    case ABRIR_HISTORICO:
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
    case SAIR: ui->encerrou = 1; break;
    case TROCAR_CLASSE:
    {
        ClassePersonagem classe = (ClassePersonagem)ui->classe;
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
            ui->selecao = LIVRE;
            ui->inspecionado = 0;
            abrir(ui, BATALHA);
        }
        else
            mensagem(ui, "Não foi possível iniciar a batalha.");
        break;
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
            ui->selecao = LIVRE;
            mensagem(ui, "A última ação aliada foi desfeita.");
        }
        else
            mensagem(ui, "Não foi possível desfazer.");
        break;
    case ENCERRAR_FASE:
        if (jogo_concluir_batalha(j))
            abrir(ui, RESULTADO);
        break;
    case PROSSEGUIR: abrir(ui, ACAMPAMENTO); break;
    case TELA_CHEIA: ToggleFullscreen(); break;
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
    if (ui->botoes > 0)
    {
        int voltar_foco = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_LEFT) ||
                          (IsKeyPressed(KEY_TAB) && (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)));
        if (voltar_foco)
            ui->foco = (ui->foco + ui->botoes - 1) % ui->botoes;
        else if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_RIGHT))
            ui->foco = (ui->foco + 1) % ui->botoes;
        if (ui->foco >= ui->botoes)
            ui->foco = 0;
    }
    if (ui->tela == REPLAY && IsKeyPressed(KEY_SPACE))
        executar(ui, PAUSA);
}

static void atualizar(Interface *ui, float dt)
{
    ui->relogio += dt;
    if (ui->tela == BATALHA && ui->relogio >= (ui->rapido ? 0.12f : 0.43f))
    {
        jogo_avancar_turno(&ui->jogo);
        ui->relogio = 0.0f;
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
    BeginTextureMode(tela);
    desenhar(ui);
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(tela.texture, (Rectangle){0, 0, LARGURA, -ALTURA}, destino,
                   (Vector2){0, 0}, 0.0f, WHITE);
    EndDrawing();
}

int interface_executar(void)
{
    Interface ui = {0};
    jogo_inicializar(&ui.jogo);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(LARGURA, ALTURA, "RPG de Batalha por Turnos");
    if (!IsWindowReady())
    {
        jogo_liberar(&ui.jogo);
        return EXIT_FAILURE;
    }
    SetWindowMinSize(850, 540);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    RenderTexture2D tela = LoadRenderTexture(LARGURA, ALTURA);
    if (!IsRenderTextureValid(tela))
    {
        jogo_liberar(&ui.jogo);
        CloseWindow();
        return EXIT_FAILURE;
    }
    SetTextureFilter(tela.texture, TEXTURE_FILTER_BILINEAR);

    while (!ui.encerrou && !WindowShouldClose())
    {
        Rectangle destino = area_tela();
        float escala = destino.width / LARGURA;
        if (escala <= 0.0f)
            escala = 1.0f;
        Vector2 mouse = GetMousePosition();
        ui.mouse = (Vector2){(mouse.x - destino.x) / escala, (mouse.y - destino.y) / escala};
        ui.tecla_ativar = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
        ui.comando = NADA;
        atalhos(&ui);
        atualizar(&ui, GetFrameTime());

        renderizar(&ui, tela, destino);
        executar(&ui, ui.comando);
    }

    UnloadRenderTexture(tela);
    jogo_liberar(&ui.jogo);
    CloseWindow();
    return EXIT_SUCCESS;
}
