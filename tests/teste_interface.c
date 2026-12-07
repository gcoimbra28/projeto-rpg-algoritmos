/* Usa as mesmas telas e o mesmo despacho de botões, sem simular eventos do SO. */
#include "../src/interface/interface.c"

#define EXIGE(x) do { if (!(x)) { fprintf(stderr, "Falha na linha %d: %s\n", __LINE__, #x); return 0; } } while (0)

static RenderTexture2D superficie;

static void quadro_real(Interface *ui)
{
    ui->transicao = 0;
    renderizar(ui, superficie, area_tela());
}

static int capturar(Interface *ui, const char *nome)
{
    char caminho[140];
    snprintf(caminho, sizeof(caminho), "capturas/%s.png", nome);
    quadro_real(ui);
    Image imagem = LoadImageFromTexture(superficie.texture);
    if (!IsImageValid(imagem))
        return 0;
    ImageFlipVertical(&imagem);
    int ok = ExportImage(imagem, caminho);
    UnloadImage(imagem);
    return ok;
}

static void formar_por_controles(Interface *ui)
{
    executar(ui, NOVA);
    if (ui->tela == CONFIRMAR_NOVA)
        executar(ui, CONFIRMA_NOVA);
    for (int i = 0; i < MAX_EQUIPE; ++i)
    {
        executar(ui, CLASSE_0 + i);
        executar(ui, TROCAR_CLASSE);
    }
}

static Combatente *inimigo_prioritario(Jogo *j)
{
    Combatente *alvo = NULL;
    for (int i = 0; i < j->batalha.qtd_inimigos; ++i)
    {
        Combatente *c = &j->batalha.inimigos[i];
        if (combatente_esta_vivo(c) && (alvo == NULL || c->atributos.hp < alvo->atributos.hp))
            alvo = c;
    }
    return alvo;
}

static int usar_habilidade(Interface *ui, int indice, Combatente *alvo)
{
    Jogo *j = &ui->jogo;
    if (!batalha_pode_usar_habilidade(&j->batalha, j->atual, indice, alvo))
        return 0;
    executar(ui, ABRIR_HABILIDADES);
    capturar(ui, "habilidades");
    executar(ui, HABILIDADE_0 + indice);
    if (ui->selecao == HABILIDADE && j->campanha.vitorias == 2)
        capturar(ui, "alvo");
    if (ui->selecao == HABILIDADE && alvo != NULL)
        executar(ui, ALVO_0 + alvo->id);
    return !j->turno_aliado;
}

static int acao_aliada(Interface *ui, int *pocao)
{
    Jogo *j = &ui->jogo;
    Combatente *atual = j->atual;
    Combatente *alvo = inimigo_prioritario(j);
    EXIGE(alvo != NULL && atual != NULL);
    if (atual->classe == CLASSE_HEALER)
    {
        Combatente *ferido = NULL;
        int maior_ferimento = 24;
        int ferimentos = 0;
        for (int i = 0; i < j->equipe.quantidade; ++i)
        {
            Combatente *c = &j->equipe.membros[i];
            if (!combatente_esta_vivo(c))
                continue;
            int deficit = combatente_hp_max(c) - c->atributos.hp;
            ferimentos += deficit;
            if (deficit > maior_ferimento)
            {
                ferido = c;
                maior_ferimento = deficit;
            }
        }
        if (ferimentos >= 100 && usar_habilidade(ui, 3, NULL))
            return 1;
        if (ferido != NULL && usar_habilidade(ui, 0, ferido))
            return 1;
    }

    if ((!*pocao && atual->atributos.mp + 15 < combatente_mp_max(atual)) ||
        atual->atributos.hp * 3 < combatente_hp_max(atual) ||
        (atual->classe == CLASSE_MAGO && atual->atributos.mp < 16))
    {
        int posicao = 0;
        for (NoItem *n = j->inventario.inicio; n != NULL; n = n->prox, ++posicao)
            if (pode_pocao(j, &n->item))
            {
                executar(ui, ABRIR_INVENTARIO);
                ui->pagina = posicao / ITENS_POR_PAGINA;
                executar(ui, ITEM_0 + posicao % ITENS_POR_PAGINA);
                if (!j->turno_aliado)
                {
                    *pocao = 1;
                    return 1;
                }
                executar(ui, VOLTAR);
                break;
            }
    }

    int vivos = 0;
    for (int i = 0; i < j->batalha.qtd_inimigos; ++i)
        vivos += combatente_esta_vivo(&j->batalha.inimigos[i]);
    if (atual->classe == CLASSE_MAGO || atual->classe == CLASSE_ARQUEIRO)
        if (vivos >= 3 && usar_habilidade(ui, 3, NULL))
            return 1;

    if (atual->classe != CLASSE_HEALER && alvo->atributos.hp > batalha_ataque_efetivo(atual))
    {
        int melhor = atual->classe == CLASSE_CAVALEIRO ? 2 : (atual->classe == CLASSE_MAGO ? 1 : 0);
        if (usar_habilidade(ui, melhor, alvo) || (melhor != 0 && usar_habilidade(ui, 0, alvo)))
            return 1;
    }

    executar(ui, PREPARAR_ATAQUE);
    executar(ui, ALVO_0 + alvo->id);
    return !j->turno_aliado;
}

static void evoluir(Interface *ui)
{
    executar(ui, ABRIR_EVOLUCAO);
    for (int i = 0; i < ui->jogo.equipe.quantidade; ++i)
    {
        executar(ui, MEMBRO_0 + i);
        executar(ui, DESBLOQUEIO_0 + 2);
    }
    capturar(ui, "evolucao");
    executar(ui, MEMBRO_0 + 4);
    executar(ui, ATRIBUTO_0 + ATRIB_INTELIGENCIA);
    executar(ui, MEMBRO_0 + 3);
    executar(ui, ATRIBUTO_0 + ATRIB_ATAQUE);
    executar(ui, VOLTAR);

    executar(ui, ABRIR_INVENTARIO);
    int posicao = 0;
    for (NoItem *n = ui->jogo.inventario.inicio; n != NULL; n = n->prox, ++posicao)
        if (n->item.tipo != POCAO)
        {
            capturar(ui, "equipar");
            executar(ui, MEMBRO_0 + (n->item.tipo == ARMA ? 3 : 0));
            ui->pagina = posicao / ITENS_POR_PAGINA;
            executar(ui, ITEM_0 + posicao % ITENS_POR_PAGINA);
            break;
        }
    executar(ui, VOLTAR);
}

static int aventura(Interface *ui)
{
    EXIGE(capturar(ui, "menu"));
    formar_por_controles(ui);
    EXIGE(ui->tela == SELECAO && ui->jogo.equipe.quantidade == MAX_EQUIPE);
    EXIGE(capturar(ui, "selecao_personagens"));
    executar(ui, FORMAR);
    int pocao = 0;
    int desfez = 0;

    for (int fase = FASE_1; fase <= FASE_BOSS; ++fase)
    {
        EXIGE(capturar(ui, TextFormat("acampamento_%d", fase)));
        executar(ui, ABRIR_MAPA);
        EXIGE(ui->tela == MAPA && ui->mapa.pronto);
        EXIGE(capturar(ui, TextFormat("mapa_%d", fase)));
        /* leva a equipe até o bando: encostar começa a batalha */
        ui->mapa.x = ui->mapa.inimigo_x - 1;
        ui->mapa.y = ui->mapa.inimigo_y;
        atualizar(ui, 0.02f);
        EXIGE(capturar(ui, TextFormat("batalha_%d", fase)));
        EXIGE(ui->tela == BATALHA && ui->jogo.em_batalha);
        int rodada = 0;
        while (ui->jogo.batalha.estado == BATALHA_EM_ANDAMENTO && rodada++ < 700)
        {
            atualizar(ui, 1.0f);
            if (!ui->jogo.turno_aliado)
                continue;
            if (!desfez)
            {
                EXIGE(capturar(ui, "batalha"));
                executar(ui, ABRIR_INVENTARIO);
                EXIGE(capturar(ui, "inventario"));
                executar(ui, VOLTAR);
                Combatente *alvo = inimigo_prioritario(&ui->jogo);
                int hp = alvo->atributos.hp;
                executar(ui, PREPARAR_ATAQUE);
                executar(ui, ALVO_0 + alvo->id);
                EXIGE(alvo->atributos.hp < hp);
                atualizar(ui, 1.0f);
                executar(ui, DESFAZER);
                EXIGE(alvo->atributos.hp == hp && ui->jogo.batalha.acoes_desfazer->usos == 1);
                desfez = 1;
                /* salva e carrega no meio da batalha, sem perder o desfazer usado */
                executar(ui, ABRIR_SALVAR);
                executar(ui, SALVAR);
                EXIGE(strcmp(ui->mensagem, "Campanha salva.") == 0);
                executar(ui, ABRIR_CARREGAR);
                executar(ui, CARREGAR);
                EXIGE(ui->tela == BATALHA && ui->jogo.em_batalha);
                EXIGE(ui->jogo.batalha.acoes_desfazer->usos == 1);
            }
            if (ui->jogo.turno_aliado)
                EXIGE(acao_aliada(ui, &pocao));
        }
        printf("Fase %d: estado %d em %d turnos.\n", fase, ui->jogo.batalha.estado, rodada);
        EXIGE(ui->jogo.batalha.estado == BATALHA_VITORIA);
        executar(ui, ENCERRAR_FASE);
        EXIGE(ui->tela == RESULTADO && ui->jogo.campanha.vitorias == fase);
        if (fase == FASE_1)
        {
            EXIGE(capturar(ui, "recompensas"));
            executar(ui, ABRIR_HISTORICO);
            EXIGE(capturar(ui, "historico"));
            executar(ui, REPRODUZIR);
            EXIGE(ui->tela == REPLAY && ui->replay.posicao == 1);
            executar(ui, PAUSA);
            EXIGE(!ui->replay.reproduzindo);
            executar(ui, PROXIMO);
            executar(ui, ANTERIOR);
            executar(ui, REINICIAR_REPLAY);
            EXIGE(ui->replay.posicao == 1 && !ui->replay.reproduzindo);
            for (int i = 0; i < 6; ++i)
                executar(ui, PROXIMO);
            EXIGE(capturar(ui, "replay"));
            executar(ui, VOLTAR);
            executar(ui, VOLTAR);
            executar(ui, ABRIR_SALVAR);
            executar(ui, SALVAR);
            EXIGE(strcmp(ui->mensagem, "Campanha salva.") == 0);
            executar(ui, VOLTAR);
            executar(ui, ABRIR_CARREGAR);
            executar(ui, CARREGAR);
            EXIGE(ui->tela == ACAMPAMENTO && ui->jogo.campanha.vitorias == 1);
        }
        else
            executar(ui, PROSSEGUIR);
        if (fase != FASE_BOSS)
            evoluir(ui);
    }

    EXIGE(capturar(ui, "fim"));
    executar(ui, ABRIR_CONFIG);
    EXIGE(capturar(ui, "configuracoes"));
    executar(ui, VOLTAR);
    EXIGE(desfez && pocao && campanha_concluida(&ui->jogo.campanha));
    printf("Campanha normal com vitória, desfazer, poção, evolução, save e replay.\n");
    return 1;
}

/* Entrar e sair da tela cheia devolve o tamanho e a borda da janela. */
static int testar_tela_cheia(void)
{
    for (int i = 0; i < 2; ++i)
    {
        int largura = GetScreenWidth(), altura = GetScreenHeight();
        alternar_tela_cheia();
        for (int q = 0; q < 10; ++q) { BeginDrawing(); EndDrawing(); }
        EXIGE(em_tela_cheia() && GetScreenWidth() >= GetMonitorWidth(GetCurrentMonitor()) - 2);
        alternar_tela_cheia();
        for (int q = 0; q < 10; ++q) { BeginDrawing(); EndDrawing(); }
        EXIGE(!em_tela_cheia() && GetScreenWidth() == largura && GetScreenHeight() == altura);
        EXIGE(!IsWindowState(FLAG_WINDOW_UNDECORATED));
    }
    puts("Tela cheia e volta ao modo janela.");
    return 1;
}

static int testar_derrota(Interface *ui)
{
    executar(ui, VOLTAR);
    formar_por_controles(ui);
    executar(ui, FORMAR);
    executar(ui, INICIAR_FASE);
    for (int i = 0; i < 1600 && ui->jogo.batalha.estado == BATALHA_EM_ANDAMENTO; ++i)
    {
        atualizar(ui, 1.0f);
        if (ui->jogo.turno_aliado)
            executar(ui, DEFENDER);
    }
    EXIGE(ui->jogo.batalha.estado == BATALHA_DERROTA);
    executar(ui, ENCERRAR_FASE);
    quadro_real(ui);
    EXIGE(ui->tela == RESULTADO && ui->jogo.campanha.tentativas_restantes == 2);
    printf("Derrota registrada pela interface e tentativa descontada.\n");
    return 1;
}

int main(void)
{
    srand(42);
    Interface ui = {.rapido = 1, .visual = 1};
    jogo_inicializar(&ui.jogo);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(LARGURA, ALTURA, "Validação do RPG");
    if (!IsWindowReady())
        return EXIT_FAILURE;
    SetExitKey(KEY_NULL);
    graficos_iniciar();   /* antes de trocar de pasta, para achar assets/ */
    if ((!DirectoryExists("build/validacao") && MakeDirectory("build/validacao") != 0) ||
        (ChangeDirectory("build/validacao"), !DirectoryExists("../validacao")))
        return EXIT_FAILURE;
    if (!DirectoryExists("capturas") && MakeDirectory("capturas") != 0)
        return EXIT_FAILURE;

    superficie = LoadRenderTexture(LARGURA, ALTURA);
    if (!IsRenderTextureValid(superficie))
    {
        CloseWindow();
        return EXIT_FAILURE;
    }
    int ok = testar_tela_cheia() && aventura(&ui) && testar_derrota(&ui);
    jogo_liberar(&ui.jogo);
    graficos_finalizar();
    UnloadRenderTexture(superficie);
    CloseWindow();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
