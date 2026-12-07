#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "recompensas.h"
#include "../classesPerson/classes.h"

// Mantem o atributo Sorte dentro dos limites
static int limitar_sorte(int sorte) {
    if (sorte < SORTE_MINIMA)
        return SORTE_MINIMA;

    if (sorte > SORTE_MAXIMA)
        return SORTE_MAXIMA;

    return sorte;
}

// Calcula as probabilidades das recompensas
ProbabilidadesRecompensa recompensas_probabilidades(
    int sorte
) {
    ProbabilidadesRecompensa probabilidades;

    sorte = limitar_sorte(sorte);

    probabilidades.lendaria = 5 + sorte / 5;
    probabilidades.arma = 20 + sorte / 10;
    probabilidades.equipamento = 30;

    probabilidades.pocao =
        100 - probabilidades.lendaria
            - probabilidades.arma
            - probabilidades.equipamento;

    return probabilidades;
}

// Determina a recompensa usando um valor de 1 a 100
Recompensa recompensas_determinar(
    TipoFase fase,
    int sorte,
    int valor_sorteio
) {
    Recompensa recompensa;
    ProbabilidadesRecompensa probabilidades;

    recompensa.tipo = RECOMPENSA_NENHUMA;
    recompensa.quantidade = 0;

    // Valida a fase
    if (fase < FASE_1 || fase > FASE_BOSS)
        return recompensa;

    // Valida o valor do sorteio
    if (valor_sorteio < 1 || valor_sorteio > 100)
        return recompensa;

    probabilidades = recompensas_probabilidades(sorte);

    // Determina o tipo de recompensa
    if (valor_sorteio <= probabilidades.lendaria) {
        recompensa.tipo = RECOMPENSA_LENDARIA;

    } else if (valor_sorteio <=
               probabilidades.lendaria +
               probabilidades.arma) {
        recompensa.tipo = RECOMPENSA_ARMA;

    } else if (valor_sorteio <=
               probabilidades.lendaria +
               probabilidades.arma +
               probabilidades.equipamento) {
        recompensa.tipo = RECOMPENSA_EQUIPAMENTO;

    } else {
        recompensa.tipo = RECOMPENSA_POCAO;
    }

    recompensa.quantidade = 1;

    return recompensa;
}

// Realiza um sorteio aleatorio
Recompensa recompensas_sortear(
    TipoFase fase,
    int sorte
) {
    int valor_sorteio;
    int limite;

    // Evita o vies causado pelo operador modulo
    limite = RAND_MAX - (RAND_MAX % 100);

    do {
        valor_sorteio = rand();
    } while (valor_sorteio >= limite);

    valor_sorteio = (valor_sorteio % 100) + 1;

    return recompensas_determinar(
        fase,
        sorte,
        valor_sorteio
    );
}

// Retorna o nome da recompensa
const char *recompensas_nome(TipoRecompensa tipo) {
    switch (tipo) {
        case RECOMPENSA_NENHUMA:
            return "Nenhuma recompensa";

        case RECOMPENSA_POCAO:
            return "Pocao";

        case RECOMPENSA_EQUIPAMENTO:
            return "Equipamento";

        case RECOMPENSA_ARMA:
            return "Arma comum";

        case RECOMPENSA_LENDARIA:
            return "Arma lendaria";

        default:
            return "Recompensa desconhecida";
    }
}

#define DE(classe) (1U << CLASSE_##classe)
#define TODAS 0x3FU

/* Catalogo: item, tipo de recompensa e classes que podem usar. */
static const struct {
    TipoRecompensa raridade;
    unsigned int classes;
    Item item;
} catalogo[] = {
    {RECOMPENSA_POCAO, TODAS, {.nome = "Pocao de Cura", .tipo = POCAO, .recupera_hp = 50, .recupera_mana = 20}},
    {RECOMPENSA_POCAO, TODAS, {.nome = "Poção de Mana", .tipo = POCAO, .recupera_mana = 50}},
    {RECOMPENSA_POCAO, TODAS, {.nome = "Elixir", .tipo = POCAO, .recupera_hp = 100, .recupera_mana = 50}},
    {RECOMPENSA_POCAO, TODAS, {.nome = "Pena de Fênix", .tipo = REVIVER}},

    {RECOMPENSA_EQUIPAMENTO, TODAS, {.nome = "Amuleto do Viajante", .tipo = EQUIPAMENTO, .bonus_vida = 20, .bonus_mana = 10, .bonus_velocidade = 2, .bonus_sorte = 5}},
    {RECOMPENSA_EQUIPAMENTO, TODAS, {.nome = "Anel da Sorte", .tipo = EQUIPAMENTO, .bonus_sorte = 16, .bonus_velocidade = 2}},
    {RECOMPENSA_EQUIPAMENTO, DE(TANK) | DE(CAVALEIRO), {.nome = "Armadura de Placas", .tipo = ARMADURA, .bonus_vida = 25, .bonus_defesa = 8}},
    {RECOMPENSA_EQUIPAMENTO, DE(ARQUEIRO) | DE(ASSASSINO), {.nome = "Couro Reforçado", .tipo = ARMADURA, .bonus_vida = 15, .bonus_defesa = 6, .bonus_velocidade = 2}},
    {RECOMPENSA_EQUIPAMENTO, DE(MAGO) | DE(HEALER), {.nome = "Manto Arcano", .tipo = ARMADURA, .bonus_mana = 25, .bonus_defesa = 5, .bonus_inteligencia = 2}},

    {RECOMPENSA_ARMA, DE(TANK) | DE(CAVALEIRO), {.nome = "Espada de Ferro", .tipo = ARMA, .bonus_ataque = 8}},
    {RECOMPENSA_ARMA, DE(TANK), {.nome = "Escudo do Guardião", .tipo = ARMA, .bonus_ataque = 4, .bonus_defesa = 8}},
    {RECOMPENSA_ARMA, DE(HEALER), {.nome = "Cajado do Peregrino", .tipo = ARMA, .bonus_mana = 15, .bonus_inteligencia = 8}},
    {RECOMPENSA_ARMA, DE(ARQUEIRO), {.nome = "Arco do Caçador", .tipo = ARMA, .bonus_ataque = 8}},
    {RECOMPENSA_ARMA, DE(MAGO), {.nome = "Cetro do Aprendiz", .tipo = ARMA, .bonus_mana = 10, .bonus_inteligencia = 8}},
    {RECOMPENSA_ARMA, DE(ASSASSINO), {.nome = "Adaga Silenciosa", .tipo = ARMA, .bonus_ataque = 7, .bonus_sorte = 6}},

    {RECOMPENSA_LENDARIA, DE(TANK) | DE(CAVALEIRO), {.nome = "Espada Lendaria", .tipo = ARMA, .bonus_ataque = 18, .bonus_defesa = 5, .bonus_sorte = 5}},
    {RECOMPENSA_LENDARIA, DE(TANK), {.nome = "Escudo Lendário", .tipo = ARMA, .bonus_ataque = 10, .bonus_defesa = 14, .bonus_vida = 20}},
    {RECOMPENSA_LENDARIA, DE(HEALER), {.nome = "Cajado Lendário", .tipo = ARMA, .bonus_mana = 35, .bonus_inteligencia = 16}},
    {RECOMPENSA_LENDARIA, DE(ARQUEIRO), {.nome = "Arco Lendário", .tipo = ARMA, .bonus_ataque = 18, .bonus_velocidade = 3, .bonus_sorte = 5}},
    {RECOMPENSA_LENDARIA, DE(MAGO), {.nome = "Cetro Lendário", .tipo = ARMA, .bonus_mana = 25, .bonus_inteligencia = 18}},
    {RECOMPENSA_LENDARIA, DE(ASSASSINO), {.nome = "Adaga Lendária", .tipo = ARMA, .bonus_ataque = 17, .bonus_sorte = 12}}
};

#define TOTAL_CATALOGO ((int)(sizeof(catalogo) / sizeof(catalogo[0])))

static int copiar(int indice, Item *item)
{
    *item = catalogo[indice].item;
    item->id = indice + 1;
    item->quantidade = 1;
    return 1;
}

// Cria o primeiro item do catalogo com esse tipo de recompensa
int recompensas_criar_item(TipoRecompensa tipo, Item *item)
{
    for (int i = 0; item != NULL && i < TOTAL_CATALOGO; ++i)
        if (catalogo[i].raridade == tipo)
            return copiar(i, item);
    return 0;
}

int recompensas_item_por_nome(const char *nome, Item *item)
{
    for (int i = 0; nome != NULL && item != NULL && i < TOTAL_CATALOGO; ++i)
        if (strcmp(catalogo[i].item.nome, nome) == 0)
            return copiar(i, item);
    return 0;
}

int recompensas_sortear_item(TipoRecompensa tipo, unsigned int classes, Item *item)
{
    int validos[TOTAL_CATALOGO];
    int total = 0;
    for (int i = 0; i < TOTAL_CATALOGO; ++i)
        if (catalogo[i].raridade == tipo && (catalogo[i].classes & classes))
            validos[total++] = i;
    return item != NULL && total > 0 && copiar(validos[rand() % total], item);
}

int recompensas_classe_pode_usar(const char *nome, int classe)
{
    for (int i = 0; i < TOTAL_CATALOGO; ++i)
        if (strcmp(catalogo[i].item.nome, nome) == 0)
            return (catalogo[i].classes >> classe) & 1U;
    return 1;
}
