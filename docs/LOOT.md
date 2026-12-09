# Loot e equipamentos — v0.0.6

Cada monstro de treino derrotado gera um item, com chance de 40% espada, 35% armadura e 25% pocao. O item dura 90 s no chao. A raridade de armas e armaduras segue a tabela abaixo; pocoes sao sempre comuns.

| Raridade | Chance condicional | Bonus de dano da espada | Reducao de dano da armadura |
|---|---:|---:|---:|
| Comum | 45% | 10% | 5% |
| Incomum | 30% | 20% | 10% |
| Raro | 15% | 35% | 15% |
| Epico | 8% | 50% | 20% |
| Lendario | 2% | 75% | 30% |

O jogador inicia sem bonus, com espada e armadura de tier 0. G coleta o item util mais proximo em ate 2,5 m, com linha de visao e enquanto puder agir. Equipamentos superiores substituem automaticamente o anterior; equipamentos inferiores nao sao coletados. Sem mochila geral ou troca manual nesta fase.

Tecla 1 usa uma pocao de cura instantanea de 35 HP, limite de tres unidades e recarga de 8 s. Nao usa em vida cheia nem durante acoes bloqueadas.

Dano antes da defesa = dano base x (1 + bonus da espada) x multiplicador individual da nevoa. O debuff residual de 15 s continua valendo. Armadura multiplica o dano recebido apos a guarda quando houver. Exemplo: 80 x 1,75 x 0,20 = 28.

Valores, chances e duracoes foram escolhidos como prototipo, sujeitos a balanceamento. Ainda sem loot de jogadores, baus, inventario visual completo, arte final, replicacao de rede ou partida competitiva completa. O respawn rapido de monstros e exclusivo do treino e deve ser revisto para evitar farming excessivo na partida competitiva. Codigo ainda nao compilado/testado na UE.
