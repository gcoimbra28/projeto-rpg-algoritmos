# Auditoria técnica

A base da auditoria é o commit `5c9e1dbbacf59bb6d70b8291713eb40974aba819` da `main`. Ele corresponde ao merge do PR #6. O commit `e772cf4` retirou os testes da árvore. A `main` do fork e a do grupo tinham o mesmo commit no início do trabalho.

## Compilação de referência

No Windows, `mingw32-make SHELL=cmd.exe` compilou e vinculou os 15 módulos do Makefile, a partir dos fontes, com GCC 16.2.0 e `-std=c11 -Wall -Wextra -Wpedantic -Werror`. O executável abriu o menu no terminal. Uma entrada inválida seguida de fim de arquivo fez o menu se repetir indefinidamente. A compilação de referência não vinculava Raylib. A árvore contém 15 objetos e um executável versionados.

## Achados na base

| Arquivos | Achado e consequência |
|---|---|
| `src/main.c` | Seleção, grupos de inimigos, itens, IA, turnos e campanha compartilham o ponto de entrada e dependem do terminal. |
| `src/combatente/`, `src/personagens/` | Duas definições incompatíveis de `Combatente` e de `combatente_inicializar` e `combatente_esta_vivo`. Integrar o módulo excluído do build diretamente gera conflito. |
| `src/interface/` | Os dois arquivos estão vazios e não participam da compilação. |
| `src/estruturas/fila.c` | Rotação remove e recria nós. Falhas de alocação podem excluir um combatente de seus turnos, pois o chamador ignora o retorno. |
| `src/estruturas/lista.c` | A inserção não verifica se o nome do item termina dentro do campo. Um nome inválido pode causar leitura além do campo. |
| `src/estruturas/pilha.c` | A pilha gera IDs de efeitos. A clonagem recursiva em personagens chama `pilha_push` e troca esses IDs, além de usar espaço de pilha proporcional aos efeitos. |
| `src/batalha/batalha.c` | Retornos de alocação da fila e clonagem são ignorados. `batalha_finalizar_turno` desreferencia um combatente nulo. |
| `src/batalha/batalha.c` | O log de poção recebe o nome após o consumo. Se o nome veio do último nó do próprio inventário, o ponteiro aponta para memória liberada. |
| `src/batalha/batalha.c`, `src/main.c` | A duração do atordoamento é reduzida antes de verificar a perda do turno. O efeito de duração 1 pode não impedir nenhuma ação. |
| `src/classesPerson/`, `src/personagens/` | Distribuição de atributos e desbloqueio existem no código, sem opções acessíveis no menu. |
| `src/campanha/`, `src/inimigos/` | A geração de inimigos fica no ponto de entrada. Inimigos do mesmo tipo recebem o mesmo identificador. |
| `src/historico/desfazer.*` | `desfazer_acoes_aplicar` não tem definição. O fluxo registra ataque e habilidade individual. A pilha antiga de estados completos não é usada pelo jogo. |
| `src/historico/log.*`, `src/historico/replay.*` | O histórico é liberado ao fechar a batalha. O replay percorre os eventos em um sentido. |
| `src/savegame/` | O formato v1 valida os contadores, mas não guarda a equipe nem o inventário. A interface não chama a API de save. |
| `Makefile`, `README.md` | Não há alvo de teste. O README anuncia Raylib, seis integrantes e sete classes, incluindo Suporte. |

As consultas `fila_frente`, `lista_atualizar_quantidade`, `pilha_remover_id`, `classe_nome` e `fases_total_adversarios`, entre outras, não são chamadas no fluxo original. A fila usa declaração antecipada para guardar ponteiros emprestados de combatentes. O cabeçalho da batalha usa declaração antecipada da pilha de desfazer. A revisão não encontrou uma falha reproduzida de vazamento na base, pois nenhuma ferramenta de instrumentação foi executada nessa etapa.

## Decisões de compatibilidade

- A seleção existente e `MAX_EQUIPE` especificam cinco personagens entre seis classes. A classe Suporte aparece apenas no README. A formação original será preservada.
- As fases comuns têm 5, 6 e 7 inimigos. A quarta tem 3 inimigos comuns e 1 chefe. O módulo de fases e o gerador original concordam sobre essas quantidades.
- O desfazer deve corrigir as alterações da ação aliada e preservar os turnos posteriores. O save entre batalhas deve validar o arquivo inteiro antes de substituir a sessão em memória.
