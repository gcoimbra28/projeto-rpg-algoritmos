#include "inimigo.h"
#include <stdio.h>
#include <string.h>

const char *inimigo_nome_tipo(TipoInimigo tipo)
{
    switch (tipo) {
        case INIM_GOBLIN:       return "Goblin";
        case INIM_ORC:          return "Orc";
        case INIM_ESQUELETO:    return "Esqueleto";
        case INIM_MAGO_SOMBRIO: return "Mago Sombrio";
        case INIM_LOBISOMEM:    return "Lobisomem";
        case INIM_BOSS:         return "Chefe";
        default:                return "Inimigo";
    }
}

void inimigo_criar(Inimigo *out, TipoInimigo tipo, int nivel)
{
    if (out == NULL) return;
    if (nivel < 1) nivel = 1;

    memset(out, 0, sizeof(*out));
    out->tipo = tipo;
    out->nivel = nivel;

    /* Stats base por tipo (depois escalados pelo nivel). */
    switch (tipo) {
        case INIM_GOBLIN:
            out->hp_max = 40;
            out->mana_max = 0;
            out->velocidade = 12;
            out->inteligencia = 4;
            out->sorte = 6;
            out->ataque_base = 8;
            out->defesa_base = 3;
            out->recompensa_xp = 15;
            break;
        case INIM_ORC:
            out->hp_max = 70;
            out->mana_max = 0;
            out->velocidade = 8;
            out->inteligencia = 5;
            out->sorte = 4;
            out->ataque_base = 14;
            out->defesa_base = 6;
            out->recompensa_xp = 25;
            break;
        case INIM_ESQUELETO:
            out->hp_max = 50;
            out->mana_max = 10;
            out->velocidade = 10;
            out->inteligencia = 6;
            out->sorte = 5;
            out->ataque_base = 10;
            out->defesa_base = 4;
            out->recompensa_xp = 20;
            break;
        case INIM_MAGO_SOMBRIO:
            out->hp_max = 45;
            out->mana_max = 40;
            out->velocidade = 9;
            out->inteligencia = 14;
            out->sorte = 7;
            out->ataque_base = 7;
            out->defesa_base = 3;
            out->recompensa_xp = 30;
            break;
        case INIM_LOBISOMEM:
            out->hp_max = 80;
            out->mana_max = 0;
            out->velocidade = 14;
            out->inteligencia = 6;
            out->sorte = 8;
            out->ataque_base = 16;
            out->defesa_base = 5;
            out->recompensa_xp = 35;
            break;
        case INIM_BOSS:
        default:
            out->hp_max = 200;
            out->mana_max = 50;
            out->velocidade = 11;
            out->inteligencia = 12;
            out->sorte = 10;
            out->ataque_base = 22;
            out->defesa_base = 10;
            out->recompensa_xp = 100;
            out->tipo = INIM_BOSS;
            break;
    }

    /* Escala linear simples por nivel. */
    int fator = nivel;
    out->hp_max      += 10 * (fator - 1);
    out->ataque_base += 2  * (fator - 1);
    out->defesa_base += 1  * (fator - 1);
    out->velocidade  += (fator - 1) / 2;
    out->recompensa_xp += 5 * (fator - 1);

    snprintf(out->nome, INIMIGO_NOME_MAX, "%s Nv.%d",
             inimigo_nome_tipo(out->tipo), out->nivel);
}

void inimigo_criar_grupo(Inimigo *vetor, int quantidade, TipoInimigo tipo, int nivel_base)
{
    if (vetor == NULL || quantidade <= 0) return;

    for (int i = 0; i < quantidade; i++) {
        /* Variacao leve de nivel no grupo. */
        int nivel = nivel_base + (i % 2);
        inimigo_criar(&vetor[i], tipo, nivel);
        /* Diferencia o nome quando ha varios do mesmo tipo. */
        if (quantidade > 1) {
            snprintf(vetor[i].nome, INIMIGO_NOME_MAX, "%s Nv.%d #%d",
                     inimigo_nome_tipo(tipo), vetor[i].nivel, i + 1);
        }
    }
}

void inimigo_para_combatente(const Inimigo *inimigo, Combatente *out)
{
    if (inimigo == NULL || out == NULL) {
        return;
    }

    ClassePersonagem classe =
        (inimigo->tipo == INIM_BOSS) ? CLASSE_BOSS : CLASSE_MONSTRO;

    combatente_inicializar(out, (int)inimigo->tipo, inimigo->nome,
                           classe, TIME_INIMIGO);

    out->atributos.hp_max = inimigo->hp_max;
    out->atributos.hp = inimigo->hp_max;
    out->atributos.mp_max = inimigo->mana_max;
    out->atributos.mp = inimigo->mana_max;
    out->atributos.velocidade = inimigo->velocidade;
    out->atributos.inteligencia = inimigo->inteligencia;
    out->atributos.sorte = inimigo->sorte;
    out->atributos.ataque = inimigo->ataque_base;
    out->atributos.defesa = inimigo->defesa_base;
    out->nivel = inimigo->nivel;
}

static void grupo_fase(Inimigo *inimigos, int quantidade, TipoInimigo tipo, int nivel)
{
    for (int i = 0; i < quantidade; ++i)
    {
        inimigo_criar(&inimigos[i], tipo, nivel);
        if (quantidade > 1)
            snprintf(inimigos[i].nome, sizeof(inimigos[i].nome), "%s Nv.%d #%d",
                     inimigo_nome_tipo(tipo), nivel, i + 1);
    }
}

int inimigos_gerar_fase(TipoFase fase, Inimigo inimigos[MAX_INIMIGOS])
{
    if (inimigos == NULL)
        return 0;
    Fases progresso = {.fase_atual = fase};
    int comuns = fases_quantidade_inimigos(&progresso);
    switch (fase)
    {
    case FASE_1:
        grupo_fase(inimigos, comuns, INIM_GOBLIN, fase);
        break;
    case FASE_2:
        grupo_fase(inimigos, 3, INIM_ORC, fase);
        grupo_fase(inimigos + 3, comuns - 3, INIM_ESQUELETO, fase);
        break;
    case FASE_3:
        grupo_fase(inimigos, 4, INIM_LOBISOMEM, fase);
        grupo_fase(inimigos + 4, comuns - 4, INIM_MAGO_SOMBRIO, fase);
        break;
    case FASE_BOSS:
        inimigo_criar(&inimigos[0], INIM_ORC, fase);
        inimigo_criar(&inimigos[1], INIM_ESQUELETO, fase);
        inimigo_criar(&inimigos[2], INIM_LOBISOMEM, fase);
        inimigo_criar(&inimigos[3], INIM_BOSS, fase);
        break;
    default:
        return 0;
    }
    return fases_total_adversarios(&progresso);
}
