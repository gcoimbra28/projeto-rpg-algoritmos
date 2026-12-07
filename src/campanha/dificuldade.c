#include "dificuldade.h"

/* Calibrado com simulações de campanhas inteiras (ver docs/EQUILIBRIO.md). */
static const Dificuldade tabela[DIF_TOTAL] = {
    {"Estagiário", "Para aprender. Inimigos fracos e mais poções.", 65, 65, 5},
    {"Programador Júnior", "Um pouco de desafio. Erros são perdoados.", 85, 85, 4},
    {"Programador Pleno", "O jogo como foi pensado.", 100, 100, 3},
    {"Programador Sênior", "Use bem cada turno ou a equipe cai.", 125, 125, 3},
    {"Deploy na Sexta-feira", "Quase impossível. Boa sorte.", 150, 150, 2},
};

/* Reforço dos inimigos por fase, para a campanha apertar aos poucos. */
static const int curva_vida[] = {150, 150, 190, 240};
static const int curva_ataque[] = {200, 130, 110, 115};

const Dificuldade *dificuldade(int nivel)
{
    return &tabela[nivel >= 0 && nivel < DIF_TOTAL ? nivel : DIF_PADRAO];
}

static int indice(TipoFase fase)
{
    return fase < FASE_1 ? 0 : (fase > FASE_BOSS ? FASE_BOSS : fase) - FASE_1;
}

int dificuldade_vida(int nivel, TipoFase fase)
{
    return dificuldade(nivel)->vida * curva_vida[indice(fase)] / 100;
}

int dificuldade_ataque(int nivel, TipoFase fase)
{
    return dificuldade(nivel)->ataque * curva_ataque[indice(fase)] / 100;
}
