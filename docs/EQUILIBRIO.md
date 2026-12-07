# Equilíbrio do jogo

Antes, um jogador que agia quase ao acaso terminava a campanha em 100% de 400 simulações. Os inimigos agora são reforçados por fase e por dificuldade (`src/campanha/dificuldade.c`). Os atributos base de heróis e inimigos não mudaram. As habilidades, os custos de mana e os itens foram refeitos, e vida e mana não voltam entre as fases.

Campanhas concluídas, em 400 simulações por linha (até 3 derrotas):

| Dificuldade | Joga ao acaso | Joga bem |
|---|---|---|
| Estagiário | 98% | 100% |
| Programador Júnior | 90% | 100% |
| Programador Pleno (padrão) | 33% | 100% |
| Programador Sênior | 0% | 99% |
| Deploy na Sexta-feira | 0% | 20% |

"Joga bem" usa cura, poções, habilidades em área e fraquezas, e cuida da equipe no acampamento. São jogadores automáticos: pessoas podem ter resultados diferentes.
