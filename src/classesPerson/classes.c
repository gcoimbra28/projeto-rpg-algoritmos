#include "classes.h"
#include "../estruturas/pilha.h"
#include <stdio.h>
#include <string.h>

static void add_hab(Habilidade *lista, int *qtd, int max,
                    const char *nome, int custo_mp, int poder,
                    TipoHabilidade tipo, int area, int desbloqueada,
                    int tipo_efeito, int valor_efeito, int duracao_efeito,
                    int pode_autousar)
{
    if (lista == NULL || qtd == NULL || *qtd >= max)
        return;

    Habilidade *h = &lista[(*qtd)++];
    memset(h, 0, sizeof(Habilidade));

    snprintf(h->nome, sizeof(h->nome), "%s", nome);
    h->custo_mp = custo_mp;
    h->poder = poder;
    h->tipo = tipo;
    h->alvo_em_area = area;
    h->pode_autousar = pode_autousar;
    h->desbloqueada = desbloqueada;
    /* Iniciais no nível 1; golpe especial no 2; especial em área, mais forte, no 3. */
    h->nivel_minimo = desbloqueada ? 1 : (area ? 3 : 2);
    h->tipo_efeito = tipo_efeito;
    h->valor_efeito = valor_efeito;
    h->duracao_efeito = duracao_efeito;
}

Atributos classe_atributos_base(ClassePersonagem classe)
{
    switch (classe)
    {
    case CLASSE_TANK:
        return (Atributos){160, 160, 40, 40, 14, 22, 8, 8, 10};
    case CLASSE_CAVALEIRO:
        return (Atributos){130, 130, 50, 50, 20, 16, 12, 10, 12};
    case CLASSE_HEALER:
        return (Atributos){95, 95, 110, 110, 8, 10, 12, 22, 14};
    case CLASSE_ARQUEIRO:
        return (Atributos){100, 100, 60, 60, 22, 10, 20, 10, 20};
    case CLASSE_MAGO:
        return (Atributos){85, 85, 130, 130, 8, 8, 13, 25, 12};
    case CLASSE_ASSASSINO:
        return (Atributos){95, 95, 65, 65, 25, 9, 24, 10, 22};
    case CLASSE_BOSS:
        return (Atributos){350, 350, 120, 120, 28, 18, 15, 20, 15};
    case CLASSE_MONSTRO:
    default:
        return (Atributos){80, 80, 30, 30, 14, 10, 11, 8, 8};
    }
}

int classe_habilidades_iniciais(ClassePersonagem classe,
                                Habilidade *destino,
                                int max_habilidades)
{
    int qtd = 0;
    if (destino == NULL || max_habilidades <= 0)
        return 0;

    switch (classe)
    {
    case CLASSE_TANK:
        add_hab(destino, &qtd, max_habilidades, "Golpe de Escudo", 10, 18, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0);
        add_hab(destino, &qtd, max_habilidades, "Muralha de Ferro", 15, 0, HAB_BUFF, 0, 1, FORTALECIMENTO, 8, 3, 1);
        add_hab(destino, &qtd, max_habilidades, "Impacto Atordoante", 20, 22, HAB_DANO_FISICO, 0, 0, ATORDOAMENTO, 1, 1, 0);
        break;

    case CLASSE_CAVALEIRO:
        add_hab(destino, &qtd, max_habilidades, "Corte Cruzado", 12, 26, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0);
        add_hab(destino, &qtd, max_habilidades, "Postura Heroica", 15, 0, HAB_BUFF, 0, 1, FORTALECIMENTO, 6, 3, 1);
        add_hab(destino, &qtd, max_habilidades, "Lanca Real", 25, 38, HAB_DANO_FISICO, 0, 0, 0, 0, 0, 0);
        break;

    case CLASSE_HEALER:
        add_hab(destino, &qtd, max_habilidades, "Cura Leve", 15, 35, HAB_CURA, 0, 1, 0, 0, 0, 1);
        add_hab(destino, &qtd, max_habilidades, "Bencao Vital", 20, 15, HAB_CURA, 0, 1, REGENERACAO, 12, 3, 1);
        add_hab(destino, &qtd, max_habilidades, "Luz Divina", 35, 30, HAB_CURA, 1, 0, 0, 0, 0, 1);
        break;

    case CLASSE_ARQUEIRO:
        add_hab(destino, &qtd, max_habilidades, "Flecha Precisa", 12, 28, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0);
        add_hab(destino, &qtd, max_habilidades, "Flecha Toxica", 16, 18, HAB_DANO_FISICO, 0, 1, VENENO, 8, 3, 0);
        add_hab(destino, &qtd, max_habilidades, "Chuva de Flechas", 28, 22, HAB_DANO_FISICO, 1, 0, 0, 0, 0, 0);
        break;

    case CLASSE_MAGO:
        add_hab(destino, &qtd, max_habilidades, "Bola de Fogo", 18, 30, HAB_DANO_MAGICO, 0, 1, QUEIMADURA, 10, 2, 0);
        add_hab(destino, &qtd, max_habilidades, "Raio Arcano", 22, 38, HAB_DANO_MAGICO, 0, 1, 0, 0, 0, 0);
        add_hab(destino, &qtd, max_habilidades, "Tempestade Ignea", 40, 32, HAB_DANO_MAGICO, 1, 0, QUEIMADURA, 8, 2, 0);
        add_hab(destino, &qtd, max_habilidades, "Maldição", 20, 0, HAB_DEBUFF, 0, 1, ENFRAQUECIMENTO, 6, 3, 0);
        break;

    case CLASSE_ASSASSINO:
        add_hab(destino, &qtd, max_habilidades, "Ataque Furtivo", 14, 34, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0);
        add_hab(destino, &qtd, max_habilidades, "Lamina Venenosa", 16, 20, HAB_DANO_FISICO, 0, 1, VENENO, 10, 3, 0);
        add_hab(destino, &qtd, max_habilidades, "Golpe Sombrio", 26, 36, HAB_DANO_FISICO, 0, 0, ATORDOAMENTO, 1, 1, 0);
        break;

    case CLASSE_BOSS:
        add_hab(destino, &qtd, max_habilidades, "Esmagar", 15, 36, HAB_DANO_FISICO, 0, 1, ATORDOAMENTO, 1, 1, 0);
        add_hab(destino, &qtd, max_habilidades, "Chama Sombria", 25, 28, HAB_DANO_MAGICO, 1, 1, QUEIMADURA, 10, 2, 0);
        break;

    case CLASSE_MONSTRO:
    default:
        add_hab(destino, &qtd, max_habilidades, "Investida", 10, 18, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0);
        break;
    }

    return qtd;
}

int classe_eh_jogavel(ClassePersonagem classe)
{
    return (classe >= CLASSE_TANK && classe <= CLASSE_ASSASSINO);
}

const char *classe_nome(ClassePersonagem classe)
{
    switch (classe)
    {
    case CLASSE_TANK:
        return "Tank";
    case CLASSE_CAVALEIRO:
        return "Cavaleiro";
    case CLASSE_HEALER:
        return "Healer";
    case CLASSE_ARQUEIRO:
        return "Arqueiro";
    case CLASSE_MAGO:
        return "Mago";
    case CLASSE_ASSASSINO:
        return "Assassino";
    case CLASSE_MONSTRO:
        return "Monstro";
    case CLASSE_BOSS:
        return "Boss";
    default:
        return "Desconhecida";
    }
}