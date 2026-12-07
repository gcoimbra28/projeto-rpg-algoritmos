#include "classes.h"
#include "../estruturas/pilha.h"
#include <stdio.h>
#include <string.h>

static void add_hab(Habilidade *lista, int *qtd, int max,
                    const char *nome, int custo_mp, int poder,
                    TipoHabilidade tipo, int area, int nivel,
                    int tipo_efeito, int valor_efeito, int duracao_efeito,
                    int pode_autousar, int elemento)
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
    h->desbloqueada = nivel <= 1;
    h->nivel_minimo = nivel;
    h->elemento = elemento;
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

    /* Duas habilidades iniciais (nível 1) e uma nova nos níveis 2, 3 e 4.
       Ordem: nome, MP, poder, tipo, área, nível, efeito, valor, duração, em si mesmo, elemento. */
    switch (classe)
    {
    case CLASSE_TANK:
        add_hab(destino, &qtd, max_habilidades, "Golpe de Escudo", 8, 20, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Muralha de Ferro", 10, 0, HAB_BUFF, 0, 1, FORTALECIMENTO, 8, 3, 1, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Impacto Atordoante", 12, 24, HAB_DANO_FISICO, 0, 2, ATORDOAMENTO, 1, 1, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Grito de Guerra", 14, 0, HAB_BUFF, 1, 3, FORTALECIMENTO, 6, 3, 1, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Terremoto", 18, 14, HAB_DANO_FISICO, 1, 4, 0, 0, 0, 0, ELEM_FISICO);
        break;

    case CLASSE_CAVALEIRO:
        add_hab(destino, &qtd, max_habilidades, "Corte Cruzado", 8, 24, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Postura Heroica", 10, 0, HAB_BUFF, 0, 1, FORTALECIMENTO, 7, 3, 1, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Lanca Real", 14, 34, HAB_DANO_FISICO, 0, 2, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Lâmina Flamejante", 16, 32, HAB_DANO_FISICO, 0, 3, QUEIMADURA, 10, 2, 0, ELEM_FOGO);
        add_hab(destino, &qtd, max_habilidades, "Golpe Espiral", 20, 16, HAB_DANO_FISICO, 1, 4, 0, 0, 0, 0, ELEM_FISICO);
        break;

    case CLASSE_HEALER:
        add_hab(destino, &qtd, max_habilidades, "Cura Leve", 10, 35, HAB_CURA, 0, 1, 0, 0, 0, 1, ELEM_SAGRADO);
        add_hab(destino, &qtd, max_habilidades, "Bencao Vital", 12, 15, HAB_CURA, 0, 1, REGENERACAO, 12, 3, 1, ELEM_SAGRADO);
        add_hab(destino, &qtd, max_habilidades, "Luz Sagrada", 14, 32, HAB_DANO_MAGICO, 0, 2, 0, 0, 0, 0, ELEM_SAGRADO);
        add_hab(destino, &qtd, max_habilidades, "Luz Divina", 26, 30, HAB_CURA, 1, 3, 0, 0, 0, 1, ELEM_SAGRADO);
        add_hab(destino, &qtd, max_habilidades, "Julgamento", 30, 16, HAB_DANO_MAGICO, 1, 4, 0, 0, 0, 0, ELEM_SAGRADO);
        break;

    case CLASSE_ARQUEIRO:
        add_hab(destino, &qtd, max_habilidades, "Flecha Precisa", 9, 24, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Flecha Toxica", 11, 16, HAB_DANO_FISICO, 0, 1, VENENO, 8, 3, 0, ELEM_VENENO);
        add_hab(destino, &qtd, max_habilidades, "Flecha de Gelo", 14, 22, HAB_DANO_FISICO, 0, 2, ATORDOAMENTO, 1, 1, 0, ELEM_GELO);
        add_hab(destino, &qtd, max_habilidades, "Chuva de Flechas", 22, 12, HAB_DANO_FISICO, 1, 3, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Flecha Explosiva", 20, 38, HAB_DANO_FISICO, 0, 4, QUEIMADURA, 10, 2, 0, ELEM_FOGO);
        break;

    case CLASSE_MAGO:
        add_hab(destino, &qtd, max_habilidades, "Bola de Fogo", 14, 26, HAB_DANO_MAGICO, 0, 1, QUEIMADURA, 8, 2, 0, ELEM_FOGO);
        add_hab(destino, &qtd, max_habilidades, "Raio Arcano", 16, 34, HAB_DANO_MAGICO, 0, 1, 0, 0, 0, 0, ELEM_SOMBRA);
        add_hab(destino, &qtd, max_habilidades, "Maldição", 14, 0, HAB_DEBUFF, 0, 2, ENFRAQUECIMENTO, 8, 3, 0, ELEM_SOMBRA);
        add_hab(destino, &qtd, max_habilidades, "Tempestade Ignea", 34, 14, HAB_DANO_MAGICO, 1, 3, QUEIMADURA, 8, 2, 0, ELEM_FOGO);
        add_hab(destino, &qtd, max_habilidades, "Nevasca", 40, 22, HAB_DANO_MAGICO, 1, 4, 0, 0, 0, 0, ELEM_GELO);
        break;

    case CLASSE_ASSASSINO:
        add_hab(destino, &qtd, max_habilidades, "Ataque Furtivo", 10, 28, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Lamina Venenosa", 12, 18, HAB_DANO_FISICO, 0, 1, VENENO, 10, 3, 0, ELEM_VENENO);
        add_hab(destino, &qtd, max_habilidades, "Golpe Sombrio", 15, 30, HAB_DANO_FISICO, 0, 2, ATORDOAMENTO, 1, 1, 0, ELEM_SOMBRA);
        add_hab(destino, &qtd, max_habilidades, "Nuvem Tóxica", 22, 10, HAB_DANO_FISICO, 1, 3, VENENO, 8, 3, 0, ELEM_VENENO);
        add_hab(destino, &qtd, max_habilidades, "Execução", 24, 50, HAB_DANO_FISICO, 0, 4, 0, 0, 0, 0, ELEM_FISICO);
        break;

    case CLASSE_BOSS:
        add_hab(destino, &qtd, max_habilidades, "Esmagar", 15, 36, HAB_DANO_FISICO, 0, 1, ATORDOAMENTO, 1, 1, 0, ELEM_FISICO);
        add_hab(destino, &qtd, max_habilidades, "Chama Sombria", 25, 28, HAB_DANO_MAGICO, 1, 1, QUEIMADURA, 10, 2, 0, ELEM_FOGO);
        break;

    case CLASSE_MONSTRO:
    default:
        add_hab(destino, &qtd, max_habilidades, "Investida", 10, 18, HAB_DANO_FISICO, 0, 1, 0, 0, 0, 0, ELEM_FISICO);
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