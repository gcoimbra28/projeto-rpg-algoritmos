# Testes executados

## Versão 3D (branch Gustavo_Recouso)

Windows x64, GCC 16 e Raylib 6.2, com as mesmas flags rigorosas e sem avisos. `make test`: **23 aprovados, 0 reprovados**. `make test-interface`: tela cheia e volta à janela, campanha completa (entrada pelo mapa, desfazer, salvar e carregar no meio da batalha, evolução, replay) e o caminho da derrota. As seções abaixo descrevem a validação anterior.

Windows x64, GCC 16.2.0 do MSYS2 UCRT64 e Raylib 5.5 compilada separadamente com o backend RGFW. O RPG foi compilado com `-std=c11 -Wall -Wextra -Wpedantic -Werror`.

## Motor

`make test` executou **18 casos aprovados e 0 reprovados**.

| Área | Casos executados |
|---|---|
| Estruturas | Fila vazia e FIFO, iniciativa, rotação e remoção, inventário ordenado, consumo e nome inválido, ordem, clonagem e expiração na pilha. |
| Personagens | Classes, atributos, equipamento, habilidade desbloqueada e limites de HP. |
| Combate | Índices e alvos inválidos, mana e itens indisponíveis, atordoamento de duração 1. |
| Desfazer | Ação inimiga posterior, três usos, ressurreição, área, efeito expirado, defesa, esquiva, item e mana. |
| Campanha | Tentativas, reinício, recompensas, quatro fases, adversários e chefe. |
| Save e replay | Gravação e substituição, recuperação, arquivo ausente, legado, truncado e checksum corrompido, histórico e replay. |

O teste de transições do motor acelera o dano para isolar as mudanças de fase. O teste gráfico executa a campanha com atributos normais.

## Janela Raylib

`make test-interface` abriu uma janela real e usou os comandos internos disparados pelos botões. Uma aventura com atributos normais e semente 42 no runtime Windows venceu as quatro fases. O segundo cenário confirmou derrota e desconto de tentativa. O roteiro percorreu formação, turnos, alvos, ataques, habilidades, poção, desfazer, evolução, recompensas, save, load, histórico e replay. As sete capturas vieram da própria textura de renderização Raylib em 1280 × 800.

O roteiro verifica o fluxo da interface e o resultado das ações. Os eventos físicos de mouse e teclado não foram verificados de ponta a ponta. A aplicação normal abriu a janela. A campanha completa foi percorrida pelo roteiro gráfico.

## Memória

Os 18 testes do motor também passaram quando compilados com `cl /std:c11 /Zi /fsanitize=address` do Visual Studio Build Tools e executados com `ASAN_OPTIONS=halt_on_error=1`. A execução concluiu com código 0 e sem diagnósticos do AddressSanitizer. O build instrumentado cobre o motor e os testes. LeakSanitizer, UndefinedBehaviorSanitizer e Valgrind não foram executados nesse ambiente.

## Comando de compilação usado no Windows

```powershell
mingw32-make SHELL=cmd.exe RAYLIB_CFLAGS=-I../raylib/src 'RAYLIB_LIBS=../raylib/src/libraylib.a -lopengl32 -lgdi32 -lwinmm -lshell32 -lole32 -luuid' all test test-interface
```
