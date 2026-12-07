# Arquitetura

`main.c` inicia a janela. A interface mantém o estado de navegação e usa `Jogo` como sessão. As regras de ação, progressão, consumo de itens e alvos podem ser executadas sem Raylib.

| Módulo | Responsabilidade e propriedade |
|---|---|
| Interface | Desenha telas, traduz entradas em comandos e chama a sessão. Cria e libera a textura de renderização. |
| `cena`, `cenario`, `visual` | Cena 3D: bonecos, arenas, chão e água, luz e foco. As animações da batalha vêm dos eventos novos do histórico; as regras não dependem delas. |
| `sprites`, `som` | Personagens, itens, músicas e efeitos, todos gerados por código. |
| `mapa` | Mapa da fase e encontro com os inimigos (sem Raylib). |
| Jogo | Possui equipe, inventário e histórico acumulado. Gerencia batalhas, níveis, pontos, equipamentos e tentativas. |
| Batalha | Empresta equipe e inventário, clona os inimigos e possui a fila, o nó do turno ativo e o histórico temporário. |
| Combatente | Define aliados e inimigos e possui a Pilha de efeitos. Personagens gerencia a composição da equipe. |
| Fila | Possui os nós. Cada nó referencia um combatente sob responsabilidade da sessão ou da batalha. |
| Lista e Pilha | Possuem os nós e guardam os dados por valor. A clonagem da Pilha mantém ordem e IDs. |
| Histórico e replay | Cada batalha grava seu log. A sessão recebe os nós ao concluir. O replay usa um cursor de leitura. |
| Save | Monta uma sessão temporária e transfere a propriedade somente após validar os dados e o checksum. |

## Fluxo de combate

Ao começar a fase, o motor sorteia e ordena a iniciativa. Retira um nó do início e o mantém como nó do turno ativo. O devolve ao fim se o combatente continuar vivo. A rotação evita alocação por turno. A derrota remove o combatente da fila. O motor processa efeitos periódicos antes da ação e verifica o atordoamento antes de decrementar sua duração.

A interface permite consultar os eventos e desfazer antes de confirmar o resultado. Confirmar avança na vitória ou desconta uma tentativa na derrota. A IA usa o mesmo sistema de ataques, posturas e habilidades usado pelos aliados.

## Desfazer

A pilha de ações retém até três registros. Cada registro guarda deltas por alvo, unidade consumida, postura anterior e os IDs dos efeitos criados. As variações são compensadas sobre os valores atuais, limitadas ao HP e à mana máximos. Os pulsos de dano ou cura são somados ao registro da ação que originou o efeito. Ao desfazer, o motor remove somente o ID correspondente. Efeitos de derrotados aguardam na pilha enquanto o combatente estiver fora da fila.

A morte causada por uma ação posterior independente é preservada. Quando a ação desfeita causou a morte do alvo, o motor reintroduz o combatente no fim da fila. Eventos executados, inclusive danos que dependeram de uma defesa, esquiva ou bônus anterior, mantêm os resultados registrados. O histórico marca a ação aliada e seus pulsos vinculados.

## Persistência

O formato (v4) começa com `RPGS` e uma versão inteira little-endian. Seguem campos por valor, textos com comprimento e CRC32. O leitor verifica contagens, valores, classes únicas, tipo do equipamento, limites de HP/MP e referências do histórico. A gravação usa temporário na mesma pasta e substituição atômica. A API original do formato v1 continua disponível para os contadores da campanha. O menu usa a versão 4 para restaurar a equipe inteira.

O formato também grava (desde a v3) a batalha em andamento: inimigos, fila, turno, efeitos e a pilha do desfazer. Assim, desfazer, salvar e carregar mantém tudo. A v4 acrescenta os usos do desfazer na fase. Arquivos v2 e v3 continuam sendo lidos.
