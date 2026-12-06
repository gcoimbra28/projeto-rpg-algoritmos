# Entrega acadêmica

O pacote contém os fontes em C, o Makefile, os testes, a documentação e sete capturas reais. Objetos, executáveis antigos, saves de teste, caches e dependências compiladas foram excluídos. Instale a Raylib e compile conforme o [README](../README.md).

O pacote usa `EntregaFinal_NomeDoGrupo_Henry.zip`. Substitua o marcador `NomeDoGrupo` pelo nome oficial antes da entrega.

| Área | Resultado |
|---|---|
| Estado inicial | A base compilava no terminal. A interface estava vazia, havia tipos duplicados de combatente e o desfazer não era aplicável. |
| Arquivos criados | `PROGRESSO.md`, `.gitignore`, `src/campanha/jogo.*`, `src/savegame/sessao.*`, `tests/testes.c`, `tests/teste_interface.c`, documentação e imagens. |
| Arquivos alterados | `Makefile`, `README.md`, `src/main.c` e módulos de batalha, combatentes, estruturas, histórico, inimigos, personagens e interface. |
| Mecânicas preservadas | Cinco membros entre seis classes, quatro fases e seus grupos, iniciativa, habilidades, poções e três tentativas. |
| Decisões | Save entre batalhas, desfazer por alterações, descanso após vitória, progressão de nível, dois pontos por vitória e habilidades do chefe. |
| Validação | Build rigoroso, 18 testes aprovados, AddressSanitizer sem diagnóstico no motor e dois percursos pela janela (vitória completa e derrota). A instalação Linux foi documentada para reprodução. |

## Revisão no GitHub

- Base `5c9e1dbbacf59bb6d70b8291713eb40974aba819`.
- [Branch de desenvolvimento no fork](https://github.com/Wphenry82/projeto-rpg-algoritmos/tree/codex/finalizacao-rpg).
- [PR #7 da auditoria](https://github.com/gcoimbra28/projeto-rpg-algoritmos/pull/7).
- [Comparação da implementação com a main do grupo](https://github.com/gcoimbra28/projeto-rpg-algoritmos/compare/main...Wphenry82:projeto-rpg-algoritmos:codex/finalizacao-rpg?expand=1).
- A revisão e o merge permanecem com a equipe.
