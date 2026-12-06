# Progresso da finalização

Base `5c9e1dbbacf59bb6d70b8291713eb40974aba819` da `main`. Desenvolvimento em `codex/finalizacao-rpg` no fork de Henry. A implementação foi integrada à branch `henry` do repositório original pelo [PR #8](https://github.com/gcoimbra28/projeto-rpg-algoritmos/pull/8), no commit de merge `9df9a56`. A `main` não foi alterada. As próximas alterações devem ter como destino `henry`, nunca `main` sem autorização da equipe.

- [x] Inspecionar a árvore da base e comparar as branches.
- [x] Reproduzir a compilação limpa de referência e executar o menu.
- [x] Registrar achados e decisões em `docs/AUDITORIA.md`.
- [x] Unificar a definição de combatente e separar as operações da formação da equipe.
- [x] Preservar IDs em clones da pilha e corrigir o nome da poção no log após consumir a última unidade.
- [x] Ignorar e retirar da árvore remota objetos e executáveis de compilação.
- [x] Centralizar campanha, geração de inimigos, rotação de turno e progressão na sessão de jogo.
- [x] Testar estruturas, classes, equipamento, combate e as quatro transições de fase.
- [x] Desfazer ações aliadas por alterações e marcar os registros correspondentes.
- [x] Navegar pelo histórico e replay na interface.
- [x] Persistir equipe, inventário, recompensas, campanha e histórico em save v2.
- [x] Implementar avanço, retrocesso, pausa e reinício do motor de replay.
- [x] Construir e executar a interface Raylib.
- [x] Jogar as quatro fases com atributos normais pelo fluxo da interface e verificar o caminho de derrota.
- [x] Atualizar README, arquitetura, testes e instruções de entrega.
- [x] Incluir sete capturas reais do jogo.
- [x] Preparar a árvore limpa para compactação.
- [x] Publicar os seis commits de implementação no fork.
- [x] Abrir o PR #8, alterar o destino para `henry` e integrar a implementação.
- [x] Preservar a `main` do grupo durante a integração.
- [ ] Validar de ponta a ponta os eventos físicos de mouse e teclado.
- [ ] Revisar os requisitos originais e corrigir eventuais falhas identificadas.
- [ ] Revisar a implementação com os integrantes do grupo.
- [ ] Validar compilação e execução em Linux, caso necessário (instruções disponíveis).
- [ ] Confirmar o nome oficial do grupo e preparar o ZIP definitivo.

A compilação forçada dos 16 módulos passou com as flags rigorosas. O menu responde ao fim de arquivo. Esta etapa altera `combatente`, `personagens`, `batalha`, `lista`, `pilha`, `main.c` e o Makefile.

O teste do motor executou 15 casos e todos passaram. Os casos de desfazer incluem ação inimiga posterior, mana, poção, posturas, ressurreição, área e dano de um efeito expirado. A integração de quatro fases usou dano elevado para testar as transições de forma previsível. A campanha com atributos normais foi posteriormente validada pelo roteiro gráfico.

A sessão está em `src/campanha/jogo.*`. O motor ganhou esquiva, progressão de nível, dois pontos por vitória, provisões iniciais e descanso após vitória. Isso mantém as quatro composições originais e dá recursos para jogar a campanha inteira.

O save v2 grava com checksum e troca atômica de arquivo. O carregamento só aplica os dados depois da leitura e validação completas. O formato antigo continua disponível pela API original, mas sua falta de equipe impede continuar uma sessão pelo novo menu. O replay usa a lista de eventos em ambas as direções e não altera o estado ativo.

18 testes aprovados, incluindo replay, round trip de save, substituição e arquivos ausentes, legados, truncados ou corrompidos. Essa etapa alterou `savegame/sessao.*`, `historico/replay.*`, testes e Makefile.

`src/interface/` executa a janela Raylib e chama a sessão de campanha. O teste gráfico abre a janela, aciona seus comandos, conclui as quatro fases com atributos normais e percorre uma derrota. O AddressSanitizer de MSVC executou os 18 testes do motor sem diagnósticos.

As capturas estão em `screenshots/`. Consulte `docs/TESTES.md` para reproduzir a validação e `docs/ENTREGA.md` para montar o pacote a partir da [branch henry](https://github.com/gcoimbra28/projeto-rpg-algoritmos/tree/henry).

## Estado da integração — 06/12/2026

O PR #8 foi aberto manualmente após a recusa HTTP 403 do conector, redirecionado para `henry` e mesclado com sucesso. Os seis commits da implementação foram incorporados, com 59 arquivos alterados. O PR #7 permanece aberto; seu commit de auditoria já faz parte da implementação integrada à `henry`.

A validação registrada foi realizada em Windows x64 com GCC/MSYS2 UCRT64 e Raylib 5.5; foram 18 testes automatizados do motor aprovados, nenhum reprovado, e um roteiro gráfico de vitória e derrota. O AddressSanitizer de MSVC não apresentou diagnósticos nesses testes do motor. O roteiro utilizou comandos internos da interface, não eventos físicos de mouse e teclado. Linux possui instruções documentadas, mas não foi validado diretamente. Esta atualização documental não executou novos testes.
