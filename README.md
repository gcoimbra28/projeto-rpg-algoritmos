# RPG de Batalha por Turnos

RPG medieval em C11, feito pelo Grupo 3 da disciplina de Projeto de Algoritmos (UniSantos). Você monta uma equipe de cinco heróis e atravessa quatro fases até a Fortaleza do Chefe. As estruturas de dados (**Fila**, **Lista** e **Pilha**) foram implementadas à mão.

- **Jogar no navegador:** https://rpg-batalha-por-turnos.vercel.app
- **Repositório:** https://github.com/gcoimbra28/projeto-rpg-algoritmos

![Menu principal](screenshots/menu.png)

**Sumário:** [Biblioteca gráfica](#1-biblioteca-gráfica) · [Instalar e executar](#2-instalar-compilar-e-executar) · [Visual Studio Code](#visual-studio-code-passo-a-passo) · [Estruturas e Big-O](#3-estruturas-de-dados-e-complexidade-big-o) · [Exemplos de uso](#4-exemplos-de-uso) · [Capturas](#5-capturas-de-tela) · [Integrantes](#6-contribuição-dos-integrantes) · [Mais informações](#mais-informações)

## 1. Biblioteca gráfica

**[Raylib](https://www.raylib.com)** 5.5 ou mais nova, para janela, desenho 2D e 3D, som, mouse e teclado. Só `src/interface/` usa a Raylib; as regras do jogo não dependem dela.

## 2. Instalar, compilar e executar

O projeto compila em qualquer computador que atenda aos requisitos abaixo. Nenhum caminho do código ou do Makefile depende de uma máquina específica.

| Requisito | Detalhe |
|---|---|
| Sistema | Windows 10 ou 11 de 64 bits, ou Linux |
| Compilador | GCC com suporte a C11, e GNU Make |
| Biblioteca | Raylib 5.5 ou mais nova, com pkg-config |
| Vídeo | Placa ou driver com OpenGL 3.3 |

Há dois caminhos no Windows: [só com o terminal](#windows-só-com-o-terminal), sem precisar de Visual Studio nem de editor, ou pelo [Visual Studio Code](#visual-studio-code-passo-a-passo).

### Windows, só com o terminal

**1. Instale o MSYS2**, que traz o compilador GCC. Baixe em https://www.msys2.org ou rode no PowerShell:

```powershell
winget install MSYS2.MSYS2
```

**2. Abra o terminal "MSYS2 UCRT64"** pelo menu Iniciar. Os próximos comandos são todos nele.

**3. Instale as ferramentas** (Git, Make, GCC e Raylib):

```sh
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-raylib
```

**4. Baixe o projeto** e entre na pasta:

```sh
git clone https://github.com/gcoimbra28/projeto-rpg-algoritmos.git
cd projeto-rpg-algoritmos
```

Se recebeu o projeto em ZIP, extraia e entre na pasta. O disco `C:` aparece como `/c`. Exemplo: `cd /c/Users/SeuNome/Downloads/projeto-rpg-algoritmos`.

**5. Compile e jogue:**

```sh
make
./rpg.exe
```

| Problema | Solução |
|---|---|
| `make: command not found` | O terminal aberto não é o **UCRT64**, ou faltou o passo 3. |
| `raylib.h: No such file` | Repita o passo 3 no terminal UCRT64. |
| Falta uma DLL ao clicar no `rpg.exe` | Abra o jogo pelo terminal UCRT64, com `./rpg.exe`. |

### Visual Studio Code, passo a passo

**1. Instale o VS Code e o MSYS2.** Baixe em https://code.visualstudio.com e https://www.msys2.org, ou rode no PowerShell, um comando por vez:

```powershell
winget install Microsoft.VisualStudioCode
```

```powershell
winget install MSYS2.MSYS2
```

Mantenha a pasta padrão do MSYS2, `C:/msys64`. Se mudar, ajuste o caminho nos passos 4 e 7.

**2. Instale o compilador e a Raylib.** Abra **MSYS2 UCRT64** pelo menu Iniciar e rode o comando abaixo. O pacote já deixa a Raylib configurada: o Makefile a encontra pelo `pkgconf`.

```sh
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-raylib
```

**3. Baixe e abra o projeto.** Baixe pelo botão **Code → Download ZIP** do GitHub e extraia, ou use `git clone`. No VS Code, vá em **Arquivo → Abrir Pasta** e escolha a pasta que contém o arquivo `Makefile`. Se aparecer a pergunta, marque que confia nos autores. No painel **Extensões** (`Ctrl+Shift+X`), instale **C/C++**, da Microsoft.

**4. Configure o terminal de compilação.** Tecle `Ctrl+Shift+P`, escolha **Preferences: Open User Settings (JSON)** e inclua o trecho abaixo dentro das chaves `{ }` do arquivo. Se já houver outras opções, separe com vírgula. Salve.

```json
"terminal.integrated.profiles.windows": {
    "MSYS2 UCRT64": {
        "path": "C:/msys64/usr/bin/bash.exe",
        "args": ["--login", "-i"],
        "env": { "MSYSTEM": "UCRT64", "CHERE_INVOKING": "1" }
    }
}
```

**5. Abra o terminal.** Em **Terminal → Novo Terminal**, clique na seta ao lado do `+` e escolha **MSYS2 UCRT64**. Confira as ferramentas:

```sh
gcc --version && make --version && pkgconf --modversion raylib
```

Devem aparecer três versões. Se alguma faltar, repita o passo 2.

**6. Compile e jogue:**

```sh
make
```

```sh
./rpg.exe
```

Depois de mudar o código, rode `make` de novo. Para recompilar do zero, `make clean` e `make`.

**7. Opcional: tirar os sublinhados vermelhos do editor.** Tecle `Ctrl+Shift+P`, abra **C/C++: Edit Configurations (UI)**, coloque `C:/msys64/ucrt64/bin/gcc.exe` em **Compiler path** e acrescente `${workspaceFolder}/src` em **Include path**. Isso não muda a compilação.

### Linux

Instale GCC, Make, pkg-config e a [Raylib](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux). Depois, na pasta do projeto, rode `make` e `./rpg`. O grupo testou apenas no Windows.

### Comandos do Makefile

| Comando | O que faz |
|---|---|
| `make` | Compila com `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror`: qualquer aviso interrompe a compilação. |
| `make clean` | Apaga o executável e a pasta `build/`. |
| `make debug` | Compila com símbolos de depuração. |

## 3. Estruturas de dados e complexidade (Big-O)

| Estrutura | Onde é usada | Código |
|---|---|---|
| **Fila** encadeada (FIFO) | Ordem dos turnos: montada pela iniciativa; depois, quem age sai da frente e volta para o fim. | `src/estruturas/fila.c` |
| **Lista** encadeada ordenada | Inventário, em ordem alfabética. | `src/estruturas/lista.c` |
| **Pilha** encadeada | Efeitos de cada combatente (veneno, queimadura, regeneração...): entram pelo topo e a pilha é percorrida para aplicá-los e reduzir a duração. | `src/estruturas/pilha.c` |
| **Pilha** de estados (LIFO) | Desfazer: guarda os 3 últimos estados da batalha; o último guardado é o primeiro restaurado. | `src/historico/desfazer.c` |

Sendo `n` o número de elementos, no pior caso:

| Estrutura | Operação | Função | Tempo |
|---|---|---|---|
| Fila | Retirar da frente quem vai agir | `fila_retirar_no` | O(1) |
| Fila | Devolver ao fim quem agiu | `fila_anexar_no` | O(1) |
| Fila | Remontar a fila ao desfazer ou carregar | `fila_enfileirar` (uma por combatente) | O(n) |
| Fila | Inserir pela iniciativa | `fila_inserir_iniciativa` | O(n) |
| Fila | Remover um combatente derrotado | `fila_remover` | O(n) |
| Lista | Inserir em ordem | `lista_inserir` | O(n) |
| Lista | Buscar pelo nome | `lista_buscar` | O(n) |
| Lista | Remover ou consumir | `lista_remover`, `lista_consumir` | O(n) |
| Pilha | Empilhar | `pilha_push` | O(1) |
| Pilha | Achar o efeito mais forte ou reduzir durações | `pilha_efeito_mais_forte`, `pilha_atualizar` | O(n) |
| Desfazer | Guardar um estado | `desfazer_capturar` | O(c + e) |
| Desfazer | Restaurar um estado | `desfazer_acoes_aplicar` | O(c + e + h + n) |

No desfazer, `c` é o número de combatentes, `e` o de efeitos ativos e `h` o de acontecimentos marcados como desfeitos; `n` é o tamanho do inventário, usado quando um item é devolvido. Cada estrutura ocupa O(n) de memória.

## 4. Exemplos de uso

### Uma partida

1. **Nova aventura** → clique em cinco heróis, escolha a dificuldade e **Confirmar equipe**.
2. No acampamento, **Partir para a fase**. No mapa, ande com **WASD** até encostar nos inimigos.
3. Na sua vez, escolha **Atacar**, **Habilidades**, **Itens**, **Defender** ou **Esquivar** e clique no alvo. A tela mostra as fraquezas dos inimigos.
4. Venceu? Use poções no **Inventário** e distribua pontos em **Evolução**: vida e mana não voltam sozinhas.

### As estruturas em ação

| Situação no jogo | O que acontece por dentro |
|---|---|
| A fila no topo da tela é `Morgana, Goblin, Gael`. Morgana ataca. | **Fila:** Morgana sai da frente e entra no fim: `Goblin, Gael, Morgana`. |
| A equipe ganha uma `Espada de Ferro` e já tem `Pocao de Cura`. | **Lista:** a espada entra antes da poção, na ordem alfabética. |
| Um goblin envenenado recebe Queimadura. | **Pilha:** a Queimadura vai para o topo, acima do Veneno. |
| Gael ataca, o goblin revida e o jogador clica em **Desfazer**. | **Pilha de estados:** a batalha volta ao momento anterior ao ataque. Vida, mana, efeitos, itens e fila voltam, e é de novo a vez de Gael. |

### Entradas inválidas

O jogo avisa e continua funcionando:

| Entrada | Resposta |
|---|---|
| Equipe com menos de cinco heróis | **Confirmar equipe** fica desativado. |
| Habilidade sem mana ou alvo inválido | O botão fica desativado, ou aparece "Ação indisponível para esse alvo ou recurso." |
| Arma de outra classe | O botão mostra quais classes podem usar. |
| Save ausente, cortado ou corrompido | Mensagem de erro; a partida aberta não é perdida. |

## 5. Capturas de tela

| Formação da equipe | Mapa |
|---|---|
| ![Formação da equipe](screenshots/selecao_personagens.png) | ![Mapa](screenshots/mapa.png) |
| **Batalha, com as fraquezas** | **Acampamento** |
| ![Batalha](screenshots/batalha.png) | ![Acampamento](screenshots/acampamento.png) |
| **Inventário** | **Evolução da equipe** |
| ![Inventário](screenshots/inventario.png) | ![Evolução](screenshots/evolucao.png) |
| **Recompensas** | **Histórico** |
| ![Recompensas](screenshots/recompensas.png) | ![Histórico](screenshots/historico.png) |

## 6. Contribuição dos integrantes

Conforme o [histórico de commits](https://github.com/gcoimbra28/projeto-rpg-algoritmos/commits):

| Integrante | O que fez |
|---|---|
| **Gabriel Coimbra** (`gcoimbra28`) | Criou o repositório, a estrutura inicial e a modularização; personagens e separação do módulo de classes. |
| **Kauã Silva** (`kauaasher`) | Pilha de efeitos, Lista do inventário, primeiras versões do desfazer, integração do combate, histórico (log), main e Makefile. |
| **Henry** (`Wphenry82`) | Fila de iniciativa, fases, campanha, recompensas e save; primeira interface em Raylib, replay e testes. |
| **Kauan Barros** (`KauanBarros-hub`) | Módulos de inimigos e de combatentes. |
| **Gustavo Recouso** (`GustavoRecouso`) | Visual 3D, mapa, música e versão web; dificuldades, balanceamento, fraquezas e itens por classe; save durante a batalha e desfazer que volta no tempo. |

---

# Mais informações

## Controles

| Entrada | Ação |
|---|---|
| Mouse | Botões, personagens e alvos. |
| WASD ou setas (no mapa) | Anda com a equipe. |
| Tab, Shift+Tab ou setas | Muda o botão em foco. |
| Enter | Aciona o botão em foco. |
| Esc | Volta ou cancela a escolha do alvo. |
| Espaço (no replay) | Pausa ou continua. |
| F11 | Tela cheia ou janela. |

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

## Desfazer, histórico e save

- **Desfazer** volta no tempo até a última ação de um aliado, inclusive o que os inimigos fizeram depois. São **3 usos na campanha inteira**, somando as quatro fases. Os usos ficam no save e não voltam ao avançar de fase, perder uma tentativa, carregar ou ir ao menu. Só uma campanha nova, começada do zero, devolve os três: em **Nova aventura** ou quando três derrotas reiniciam tudo.
- **Histórico** lista os acontecimentos, marca os desfeitos e permite assistir ao replay. No menu, mostra a partida salva.
- **Save** (`savegame.dat`, na pasta do jogo) funciona no acampamento e no meio da batalha. Guarda a equipe, o inventário, a fila, os efeitos, o histórico e a pilha do desfazer (os usos do desfazer ficam também em `savegame.dat.usos`, para carregar não os devolver), com verificação contra arquivo corrompido.

## Organização do código

| Caminho | Conteúdo |
|---|---|
| `src/estruturas/` | Fila, Lista e Pilha. |
| `src/batalha/`, `src/inimigos/` | Turnos, habilidades, efeitos, fraquezas e inimigos. |
| `src/combatente/`, `src/personagens/`, `src/classesPerson/` | Combatentes, equipe e classes. |
| `src/campanha/` | Fases, tentativas, dificuldade, evolução e recompensas. |
| `src/historico/`, `src/savegame/` | Histórico, desfazer, replay e save. |
| `src/interface/`, `src/main.c` | Telas, controles, som e início do programa. |

[Arquitetura](docs/ARQUITETURA.md) · [Equilíbrio](docs/EQUILIBRIO.md) · [Créditos e licenças](CREDITOS.md)
