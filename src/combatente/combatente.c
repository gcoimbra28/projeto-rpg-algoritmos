#include "combatente.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

void combatente_inicializar(Combatente *c, int id, const char *nome,
                            ClassePersonagem classe, TimeCombatente time)
{
    if (c == NULL)
        return;

    memset(c, 0, sizeof(Combatente));
    c->id = id;
    snprintf(c->nome, sizeof(c->nome), "%s", nome != NULL ? nome : "Sem Nome");
    c->classe = classe;
    c->time = time;
    c->vivo = 1;
    c->nivel = 1;
    c->atributos = classe_atributos_base(classe);
    c->qtd_habilidades = classe_habilidades_iniciais(classe, c->habilidades, MAX_HABILIDADES);
    pilha_inicializar(&c->efeitos);
}

void combatente_criar_inimigo(Combatente *c, int id, const char *nome,
                              int eh_boss, int fase)
{
    if (c == NULL)
        return;

    int escala = (fase > 1) ? (fase - 1) : 0;
    combatente_inicializar(c, id, nome, eh_boss ? CLASSE_BOSS : CLASSE_MONSTRO, TIME_INIMIGO);

    if (!eh_boss && escala > 0)
    {
        c->atributos.hp_max += escala * 35;
        c->atributos.hp = c->atributos.hp_max;
        c->atributos.ataque += escala * 5;
        c->atributos.defesa += escala * 3;
        c->atributos.velocidade += escala * 2;
    }
}

int combatente_clonar(const Combatente *origem, Combatente *destino)
{
    if (origem == NULL || destino == NULL || origem == destino)
    {
        return 0;
    }

    *destino = *origem;
    pilha_inicializar(&destino->efeitos);

    if (!pilha_clonar(&origem->efeitos, &destino->efeitos))
    {
        pilha_liberar(&destino->efeitos);
        return 0;
    }
    return 1;
}

void combatente_liberar(Combatente *c)
{
    if (c == NULL)
        return;
    pilha_liberar(&c->efeitos);
}

static int soma_bonus_equip(const Combatente *c, int campo)
{
    int total = 0;
    const Item *slots[3] = {
        c->tem_arma ? &c->arma : NULL,
        c->tem_armadura ? &c->armadura : NULL,
        c->tem_acessorio ? &c->acessorio : NULL};

    for (int i = 0; i < 3; i++)
    {
        if (slots[i] == NULL)
            continue;
        switch (campo)
        {
        case 0:
            total += slots[i]->bonus_vida;
            break;
        case 1:
            total += slots[i]->bonus_mana;
            break;
        case 2:
            total += slots[i]->bonus_velocidade;
            break;
        case 3:
            total += slots[i]->bonus_inteligencia;
            break;
        case 4:
            total += slots[i]->bonus_sorte;
            break;
        case 5:
            total += slots[i]->bonus_ataque;
            break;
        case 6:
            total += slots[i]->bonus_defesa;
            break;
        default:
            break;
        }
    }
    return total;
}

int combatente_esta_vivo(const Combatente *c)
{
    return (c != NULL && c->vivo && c->atributos.hp > 0);
}

int combatente_hp_max(const Combatente *c)
{
    if (c == NULL)
        return 0;
    return c->atributos.hp_max + soma_bonus_equip(c, 0);
}

int combatente_mp_max(const Combatente *c)
{
    if (c == NULL)
        return 0;
    return c->atributos.mp_max + soma_bonus_equip(c, 1);
}

int combatente_velocidade(const Combatente *c)
{
    if (c == NULL)
        return 0;
    int v = c->atributos.velocidade + soma_bonus_equip(c, 2);
    return (v > 1) ? v : 1;
}

int combatente_inteligencia(const Combatente *c)
{
    if (c == NULL)
        return 0;
    int v = c->atributos.inteligencia + soma_bonus_equip(c, 3);
    return (v > 1) ? v : 1;
}

int combatente_sorte(const Combatente *c)
{
    if (c == NULL)
        return 0;
    int v = c->atributos.sorte + soma_bonus_equip(c, 4);
    return (v > 0) ? v : 0;
}

int combatente_ataque(const Combatente *c)
{
    if (c == NULL)
        return 0;

    return c->atributos.ataque + soma_bonus_equip(c, 5);
}

int combatente_defesa(const Combatente *c)
{
    if (c == NULL)
        return 0;

    return c->atributos.defesa + soma_bonus_equip(c, 6);
}

int combatente_alterar_hp(Combatente *c, int delta)
{
    if (c == NULL || delta == 0 || (!c->vivo && delta < 0))
        return 0;

    int antes = c->atributos.hp;
    int max_hp = combatente_hp_max(c);
    int64_t novo = (int64_t)antes + delta;

    if (novo <= 0)
    {
        c->atributos.hp = 0;
        c->vivo = 0;
    }
    else if (novo > max_hp)
    {
        c->atributos.hp = max_hp;
        c->vivo = 1;
    }
    else
    {
        c->atributos.hp = novo;
        c->vivo = 1;
    }

    return c->atributos.hp - antes;
}

int combatente_alterar_mp(Combatente *c, int delta)
{
    if (c == NULL || delta == 0)
        return 0;

    int antes = c->atributos.mp;
    int max_mp = combatente_mp_max(c);
    int64_t novo = (int64_t)antes + delta;

    if (novo < 0)
        novo = 0;
    if (novo > max_mp)
        novo = max_mp;

    c->atributos.mp = novo;
    return c->atributos.mp - antes;
}

int combatente_equipar(Combatente *c, const Item *item,
                       Item *anterior, int *tinha_anterior)
{
    if (c == NULL || item == NULL)
        return 0;

    Item *slot = NULL;
    int *flag = NULL;

    switch (item->tipo)
    {
    case ARMA:
        slot = &c->arma;
        flag = &c->tem_arma;
        break;
    case ARMADURA:
        slot = &c->armadura;
        flag = &c->tem_armadura;
        break;
    case EQUIPAMENTO:
        slot = &c->acessorio;
        flag = &c->tem_acessorio;
        break;
    default:
        return 0;
    }

    if (tinha_anterior != NULL)
        *tinha_anterior = *flag;
    if (*flag && anterior != NULL)
        *anterior = *slot;

    *slot = *item;
    slot->quantidade = 1;
    *flag = 1;

    int max_hp = combatente_hp_max(c);
    int max_mp = combatente_mp_max(c);
    if (c->atributos.hp > max_hp)
        c->atributos.hp = max_hp;
    if (c->atributos.mp > max_mp)
        c->atributos.mp = max_mp;

    return 1;
}

int combatente_distribuir_atributo(Combatente *c, TipoAtributo atributo, int pontos)
{
    if (!combatente_esta_vivo(c) || pontos <= 0 || pontos > 100)
        return 0;

    switch (atributo)
    {
    case ATRIB_HP:
        c->atributos.hp_max += pontos * 10;
        c->atributos.hp += pontos * 10;
        break;
    case ATRIB_MP:
        c->atributos.mp_max += pontos * 5;
        c->atributos.mp += pontos * 5;
        break;
    case ATRIB_ATAQUE:
        c->atributos.ataque += pontos * 2;
        break;
    case ATRIB_DEFESA:
        c->atributos.defesa += pontos * 2;
        break;
    case ATRIB_VELOCIDADE:
        c->atributos.velocidade += pontos * 2;
        break;
    case ATRIB_INTELIGENCIA:
        c->atributos.inteligencia += pontos * 2;
        break;
    case ATRIB_SORTE:
        c->atributos.sorte += pontos * 2;
        break;
    default:
        return 0;
    }
    return 1;
}

int combatente_atualizar_habilidades(Combatente *c)
{
    int novas = 0;
    for (int i = 0; c != NULL && i < c->qtd_habilidades; ++i)
        if (c->nivel >= c->habilidades[i].nivel_minimo)
            novas += combatente_desbloquear_habilidade(c, i);
    return novas;
}

int combatente_desbloquear_habilidade(Combatente *c, int indice)
{
    if (c == NULL || indice < 0 || indice >= c->qtd_habilidades)
        return 0;
    if (c->habilidades[indice].desbloqueada)
        return 0;

    c->habilidades[indice].desbloqueada = 1;
    return 1;
}
