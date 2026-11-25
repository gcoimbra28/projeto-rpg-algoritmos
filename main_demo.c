/*
 * main_demo.c
 * Demonstracao isolada do sistema de combate / inimigos (parte do Kauan).
 * Nao depende de fila.h, lista.h, pilha.h nem da interface Raylib.
 * Serve para testar e entregar a logica de combate enquanto a integracao
 * com os outros modulos nao esta pronta.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "combatente.h"
#include "inimigo.h"
#include "combate.h"

static void pausar(void)
{
    printf("\nPressione Enter...");
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

static void mostrar_status(const Combatente *c)
{
    if (c == NULL) return;
    printf("  %-20s HP %3d/%3d  ATK %2d  DEF %2d  VEL %2d  %s%s\n",
           c->nome,
           c->hp_atual, c->hp_max,
           c->ataque_base, c->defesa_base, c->velocidade,
           c->defendendo ? "[DEF] " : "",
           c->vivo ? "" : "(DERROTADO)");
}

int main(void)
{
    srand((unsigned)time(NULL));

    /* Heroi (simulado — no projeto final viria de personagem.c) */
    Combatente heroi;
    combatente_inicializar(&heroi, COMB_PERSONAGEM, "Cavaleiro",
                           100, 30, 11, 8, 7, 15, 8);

    /* Grupo de inimigos da fase */
    Inimigo inimigos_dados[3];
    inimigo_criar_grupo(inimigos_dados, 2, INIM_GOBLIN, 1);
    inimigo_criar(&inimigos_dados[2], INIM_ORC, 1);

    Combatente inimigos[3];
    for (int i = 0; i < 3; i++)
        inimigo_para_combatente(&inimigos_dados[i], &inimigos[i]);

    Combatente *lado_inimigo[3] = { &inimigos[0], &inimigos[1], &inimigos[2] };

    printf("=== Demo: Sistema de Combate (Kauan) ===\n");
    printf("Voce controla o %s. Escolha alvos e acoes.\n", heroi.nome);

    int turno = 1;
    while (combatente_esta_vivo(&heroi) && combate_ha_vivos(lado_inimigo, 3)) {
        printf("\n---------- Turno %d ----------\n", turno);
        printf("Seu personagem:\n");
        mostrar_status(&heroi);
        printf("Inimigos:\n");
        for (int i = 0; i < 3; i++)
            printf("  [%d]", i + 1), mostrar_status(&inimigos[i]);

        printf("\nAcoes: 1-Atacar  2-Defender  3-Preparar esquiva  0-Sair\n");
        printf("Escolha: ");
        int op = -1;
        if (scanf("%d", &op) != 1) {
            while (getchar() != '\n') { }
            continue;
        }
        while (getchar() != '\n') { }

        ResultadoAcao res;
        if (op == 0) {
            printf("Saindo da demo.\n");
            break;
        } else if (op == 2) {
            combate_defender(&heroi, &res);
            printf("%s\n", res.mensagem);
        } else if (op == 3) {
            combate_preparar_esquiva(&heroi, &res);
            printf("%s\n", res.mensagem);
        } else if (op == 1) {
            printf("Qual inimigo atacar? (1-3): ");
            int alvo_idx = 0;
            if (scanf("%d", &alvo_idx) != 1) {
                while (getchar() != '\n') { }
                continue;
            }
            while (getchar() != '\n') { }
            if (alvo_idx < 1 || alvo_idx > 3) {
                printf("Alvo invalido.\n");
                continue;
            }
            Combatente *alvo = &inimigos[alvo_idx - 1];
            combate_atacar(&heroi, alvo, &res);
            printf("%s\n", res.mensagem);
        } else {
            printf("Opcao invalida.\n");
            continue;
        }

        /* Inimigos vivos reagem (IA simples: atacam o heroi) */
        for (int i = 0; i < 3; i++) {
            if (!combatente_esta_vivo(&inimigos[i])) continue;
            combate_fim_turno(&inimigos[i]); /* limpa defesa anterior do inimigo */
            combate_atacar(&inimigos[i], &heroi, &res);
            printf("%s\n", res.mensagem);
            if (!combatente_esta_vivo(&heroi)) break;
        }

        combate_fim_turno(&heroi);
        turno++;
        pausar();
    }

    printf("\n===== Fim da batalha =====\n");
    if (!combatente_esta_vivo(&heroi))
        printf("Voce foi derrotado.\n");
    else if (!combate_ha_vivos(lado_inimigo, 3))
        printf("Vitoria! Todos os inimigos foram derrotados.\n");
    else
        printf("Batalha interrompida.\n");

    return 0;
}
