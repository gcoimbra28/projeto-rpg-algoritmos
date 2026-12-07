# Equilíbrio do jogo

Antes, um jogador que agia quase ao acaso terminava a campanha em 100% de 400 simulações. Os inimigos agora são reforçados por fase e por dificuldade (`src/campanha/dificuldade.c`). Os atributos originais de heróis e inimigos não mudaram.

Campanhas concluídas, em 400 simulações por linha (até 3 derrotas):

| Dificuldade | Joga ao acaso | Joga bem |
|---|---|---|
| Estagiário | 99% | 100% |
| Programador Júnior | 96% | 100% |
| Programador Pleno (padrão) | 62% | 100% |
| Programador Sênior | 2% | 100% |
| Deploy na Sexta-feira | 0% | 76% |

"Joga bem" usa cura, poções, habilidades em área e foca o inimigo mais fraco. São jogadores automáticos: pessoas podem ter resultados diferentes.
