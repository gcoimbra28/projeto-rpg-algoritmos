# Módulos de combate e inimigos (Kauan Barros Batista)

Parte do Grupo 3 – RPG de batalha por turnos.

## Responsabilidade

Conforme a divisão da RevBib3:

- `combatente.h` / `combatente.c` — estrutura comum a personagens e inimigos na batalha
- `inimigo.h` / `inimigo.c` — tipos, stats e criação de inimigos
- `combate.h` / `combate.c` — regras de ataque, defesa, esquiva e cálculo de dano

## O que **não** foi alterado

Os `.h` dos outros integrantes permanecem intactos:

- `fila.h` / `fila.c` (Gabriel)
- `lista.h` / `lista.c` (Henry)
- `pilha.h` / `pilha.c` (Henry)
- `desfazer.h` / `desfazer.c` (Henry)
- `personagem.h` / `personagem.c` (Gustavo)
- `interface.h` / `interface.c` / `main.c` (Kauã)

A `fila.h` da RevBib só declara `typedef struct Combatente Combatente;`.  
A definição completa de `struct Combatente` está em **`combatente.h`**, como combinado.

## Integração futura

- Cada `Combatente` tem `void *efeitos` para receber a `PilhaEfeitos*` do módulo de pilha.
- `combate_aplicar_efeito_simples` e `combate_fim_turno` têm comentários indicando onde chamar `pilha_push` / `pilha_atualizar`.
- Personagens (Gustavo) podem preencher um `Combatente` de forma análoga a `inimigo_para_combatente`.

## Como compilar a demo isolada

```bash
make
make run
```

A demo não precisa de Raylib nem dos outros módulos. Serve para validar dano, defesa, esquiva, críticos e derrota de inimigos.

## Arquivos

| Arquivo        | Função                                      |
|----------------|---------------------------------------------|
| combatente.h/c | Tipo compartilhado + HP/mana/flags de turno |
| inimigo.h/c    | Goblin, Orc, Esqueleto, Boss, etc.          |
| combate.h/c    | Atacar, defender, esquivar, calcular dano   |
| main_demo.c    | Menu simples para testar o combate          |
| Makefile       | Build da demo                               |
