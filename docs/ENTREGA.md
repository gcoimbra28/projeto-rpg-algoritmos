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
| Validação | Build rigoroso, 18 testes aprovados, AddressSanitizer sem diagnóstico no motor e dois percursos pela janela (vitória completa e derrota). A compilação e os testes foram realizados em Windows x64; a instalação Linux está documentada, mas não foi validada diretamente. |

## Integração no GitHub

- Base original: `5c9e1dbbacf59bb6d70b8291713eb40974aba819`.
- [Branch de desenvolvimento no fork](https://github.com/Wphenry82/projeto-rpg-algoritmos/tree/codex/finalizacao-rpg).
- [PR #7 da auditoria](https://github.com/gcoimbra28/projeto-rpg-algoritmos/pull/7).
- [PR #8 da implementação](https://github.com/gcoimbra28/projeto-rpg-algoritmos/pull/8): mesclado em 06/12/2026 na branch `henry`, commit de merge `9df9a56afdf7a5aa83ae630f301e032e39fdac7d`.
- [Branch henry no repositório original](https://github.com/gcoimbra28/projeto-rpg-algoritmos/tree/henry): destino das próximas contribuições.
- A branch `main` foi preservada. Não realizar merge nela sem autorização da equipe.

Os seis commits da implementação são `d95922b`, `4fb9ba5`, `d924ff7`, `05347b2`, `d8ad88f` e `12a2491`. O PR #8 integrou 59 arquivos alterados. O PR #7 permanece aberto; seu commit de auditoria já faz parte da implementação integrada à `henry`.

## Validação e pendências finais

- [x] Compilação limpa com GCC e flags rigorosas no Windows.
- [x] 18 testes automatizados do motor aprovados, 0 reprovados.
- [x] AddressSanitizer de MSVC sem diagnósticos nos 18 testes do motor.
- [x] Campanha completa e derrota verificadas pelo roteiro gráfico; sete capturas reais.
- [x] Publicação da implementação e integração à branch `henry`.
- [ ] Validação física de mouse e teclado de ponta a ponta.
- [ ] Revisão final dos requisitos e correção de eventuais falhas.
- [ ] Revisão pelos integrantes do grupo.
- [ ] Confirmação do nome oficial do grupo e geração do ZIP definitivo com a versão atualizada.

O roteiro gráfico executa os comandos internos da interface, não substituindo o teste manual dos dispositivos de entrada. A análise de memória cobre o motor, não toda a interface; LeakSanitizer, UndefinedBehaviorSanitizer e Valgrind não foram executados. Consulte [TESTES.md](TESTES.md) para os comandos e o ambiente. Não foram executados novos testes nesta atualização documental.

Para preparar a entrega, obtenha a versão atualizada de `henry`, compile seguindo o [README](../README.md), confirme os requisitos pendentes e compacte os arquivos necessários sem artefatos temporários. Consulte também [PROGRESSO.md](../PROGRESSO.md).
