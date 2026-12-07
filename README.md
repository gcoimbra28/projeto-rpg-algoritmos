# Compila Só no Meu PC

RPG de batalha por turnos. RPG medieval em C11 para a disciplina de Algoritmos. Forme uma equipe de cinco personagens, administre recursos e chegue à Fortaleza do Chefe. A interface Raylib tem mapa e batalhas em 3D, música, efeitos sonoros e cinco níveis de dificuldade, e funciona por mouse e teclado. O motor usa Fila, Lista encadeada ordenada e Pilha implementadas manualmente.

![Menu principal do RPG](screenshots/menu.png)

## Instalação e execução

### Windows com MSYS2 UCRT64

Abra o terminal **MSYS2 UCRT64**. Instale GCC, GNU Make, pkgconf e Raylib pelo [repositório oficial do MSYS2](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-raylib). Entre na pasta que contém o Makefile.

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-raylib
make
make test
./rpg.exe
```

Com GCC e Make nativos do UCRT64 no PATH, `mingw32-make SHELL=cmd.exe` é uma alternativa. Se instalou a Raylib fora do caminho padrão, informe `RAYLIB_CFLAGS` e `RAYLIB_LIBS` ao Makefile. O jogo salva no diretório de trabalho.

### Linux

Instale GCC, GNU Make, pkg-config e Raylib 5.5 ou posterior com os cabeçalhos de desenvolvimento. Use o pacote da distribuição quando disponível ou siga a [instalação oficial da Raylib para GNU/Linux](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux). Na pasta do projeto:

```sh
make
make test
./rpg
```

O jogo e `make test-interface` precisam de uma sessão gráfica compatível com OpenGL. Os testes do motor independem da Raylib. A validação desta entrega foi executada no Windows.

| Comando | Finalidade |
|---|---|
| `make` | Compila e vincula o RPG. |
| `make test` | Executa os testes do motor. |
| `make test-interface` | Abre a janela de teste, percorre a campanha e gera capturas em `build/validacao/capturas/`. |
| `make debug` | Gera um executável com símbolos em `build/debug/`. |
| `make memcheck` | Executa os testes sob ASan e UBSan quando o GCC instalado fornece as bibliotecas necessárias. |
| `make web` | Gera a versão para navegador em `web/` (precisa do Emscripten e da Raylib para web). |
| `make clean` | Remove o executável e a pasta de compilação. |

## Controles

| Entrada | Ação |
|---|---|
| Mouse | Seleciona botões, personagens e alvos. |
| WASD ou setas no mapa | Anda com a equipe. Encostar no bando inimigo começa a batalha. |
| Tab, Shift+Tab ou setas | Move o foco entre controles disponíveis. |
| Enter | Aciona o controle em foco. |
| Esc | Volta à tela anterior ou cancela a seleção do alvo. |
| Espaço no replay | Pausa ou retoma a reprodução. |

## Personagens e classes

| Personagem | Classe | Especialidade |
|---|---|---|
| Augusto | Tank | Sustenta golpes, fortalece aliados e pode atordoar. |
| Valentim | Cavaleiro | Combina ataque físico e postura defensiva. |
| Isadora | Healer | Cura, regeneração e cura em área. |
| Gael | Arqueiro | Dano à distância, veneno e ataque em área. |
| Morgana | Mago | Dano mágico, queimadura e enfraquecimento. |
| Dante | Assassino | Dano físico rápido, veneno e atordoamento. |

A formação de cinco entre seis preserva a seleção da versão inicial. Monstro e Chefe são classes internas.

## Batalha e campanha

A iniciativa soma velocidade a um dado de 1 a 20. Os combatentes vivos voltam ao fim da Fila depois de agir. Ataques consideram ataque, defesa e chance de crítico. Defesa aumenta a defesa efetiva. Esquiva tem 50% de chance de evitar o primeiro golpe recebido antes do próximo turno. Habilidades gastam mana e podem atingir um aliado, um inimigo ou uma equipe. Atordoamento impede a ação pela duração restante. A Pilha controla veneno, queimadura, regeneração e bônus temporários.

| Fase | Adversários |
|---|---|
| Bosque dos Goblins | 5 goblins |
| Ruínas do Vale | 3 orcs e 3 esqueletos |
| Floresta Sombria | 4 lobisomens e 3 magos sombrios |
| Fortaleza do Chefe | 1 orc, 1 esqueleto, 1 lobisomem e 1 chefe |

O jogador começa com três tentativas e três poções. Uma derrota desconta uma tentativa e permite disputar a mesma fase. Esgotar as tentativas reinicia a progressão com a mesma formação. Na vitória, a equipe sobe de nível, ganha dois pontos para distribuir, poções, uma Pena de Fênix e um item sorteado. O chefe final não dá itens. **Vida e mana não voltam sozinhas entre as fases**: o jogador usa poções e Penas no Inventário do acampamento. Cada classe começa com duas habilidades e libera uma nova nos níveis 2, 3 e 4. Armas e armaduras só servem para as classes indicadas. Cada inimigo tem fraquezas (dano x1,5) e resistências (x0,5), mostradas ao escolher o alvo e ao passar o mouse.

A dificuldade é escolhida na formação da equipe, de Estagiário a Deploy na Sexta-feira. Os números estão em [docs/EQUILIBRIO.md](docs/EQUILIBRIO.md). O chefe usa habilidades próprias enquanto tiver mana.

O inventário é compartilhado. Poções recuperam HP e MP durante o turno. Armas, armaduras e acessórios são equipados no acampamento. Ao trocar um equipamento, a peça anterior retorna ao inventário.

Cada fase oferece três operações de **Desfazer**. Os usos ficam no save e não voltam ao tentar a fase de novo. A ação aliada mais recente é revertida pelos deltas de HP e MP, posturas, IDs de efeitos e unidade consumida. Dano ou cura já causado pelo efeito dessa ação também pode ser compensado. Ações inimigas e sua ordem permanecem registradas. Um combatente restaurado volta no final da fila. O histórico identifica os registros desfeitos e o replay permite avançar, retroceder, pausar e reiniciar.

Dá para salvar no acampamento e durante a batalha. O arquivo `savegame.dat` v4 (v2 e v3 ainda carregam) preserva a batalha em andamento, com a fila e o desfazer, fase, tentativas, vitórias, derrotas, equipe, níveis, atributos, HP/MP, habilidades, equipamentos, inventário, recompensas e histórico. A gravação usa um temporário e checksum. Uma falha de carregamento conserva o estado em memória.

## Complexidade das estruturas

Considerando `n` nós e nomes com tamanho fixo no programa:

| Estrutura | Operação | Tempo no pior caso |
|---|---|---|
| Fila | Enfileirar no fim, retirar do início, consultar frente ou anexar um nó | O(1) |
| Fila | Inserir por iniciativa, localizar o nó para anotar o dado, remover participante específico ou liberar | O(n) |
| Lista | Buscar, inserir em ordem, remover, atualizar quantidade, consumir ou liberar | O(n) |
| Pilha | Empilhar, desempilhar, consultar topo | O(1) |
| Pilha | Buscar efeito mais forte, remover por tipo ou ID, atualizar duração, clonar ou liberar | O(n) |

A rotação da Fila em um turno reaproveita o nó e custa O(1). Cada TAD usa O(n) de memória. Clonar a Pilha usa O(n) de memória adicional.

## Diretórios e verificação

| Caminho | Conteúdo |
|---|---|
| `src/interface/`, `src/main.c` | Telas, entrada e ponto de entrada. |
| `src/campanha/` | Sessão, fases, tentativas, evolução e recompensas. |
| `src/batalha/`, `src/inimigos/` | Turnos, habilidades, efeitos, IA e grupos adversários. |
| `src/combatente/`, `src/personagens/`, `src/classesPerson/` | Combatentes, equipe e classes. |
| `src/estruturas/` | Fila, Lista e Pilha. |
| `src/historico/`, `src/savegame/` | Eventos, desfazer, replay e persistência. |
| `tests/`, `docs/`, `screenshots/` | Testes, documentação e capturas do jogo. |

[Auditoria](docs/AUDITORIA.md) · [Arquitetura](docs/ARQUITETURA.md) · [Testes executados](docs/TESTES.md) · [Entrega](docs/ENTREGA.md) · [Progresso](PROGRESSO.md) · [Créditos e licenças](CREDITOS.md)

## Capturas do jogo

| Tela | Captura |
|---|---|
| Menu | [menu.png](screenshots/menu.png) |
| Seleção | [selecao_personagens.png](screenshots/selecao_personagens.png) |
| Acampamento | [acampamento.png](screenshots/acampamento.png) |
| Mapa | [mapa.png](screenshots/mapa.png) |
| Batalha | [batalha.png](screenshots/batalha.png) |
| Inventário | [inventario.png](screenshots/inventario.png) |
| Recompensas | [recompensas.png](screenshots/recompensas.png) |
| Histórico | [historico.png](screenshots/historico.png) |
| Replay | [replay.png](screenshots/replay.png) |

## Contribuições verificadas

| Conta | Contribuições com registro no Git |
|---|---|
| `gcoimbra28` | Estrutura inicial e separação de classes e personagens. [Commit](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/977de472f09a406408a0d8e95ab1c2115fc4d3fb) |
| `KauanBarros-hub` | Módulos de inimigos e combatentes. [Commit](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/af7dfe407e4fae340db658631968e51b5d301a90) |
| `kauaasher` | Integração do combate, log e preparação do desfazer. [Combate](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/9aaef6404688c3e02e7f231e3ed2cfbf00aa41e3) · [Log](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/49085264599be75da58ae33d62273faa7c000e8d) |
| `Wphenry82` | Fila de iniciativa, fases, campanha, recompensas e save inicial. [Fila](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/4bacd5c290fa478eca56cf1d6198a6bbd0aa8850) · [Campanha](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/773a58ae69159908491af16715d83d0cb65ab29a) · [Save inicial](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commit/6f52b2a4540d16b7cf12d291452e1ca25fac05b1) |
