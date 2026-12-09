# Loot e equipamentos — v0.0.6

Cada monstro comum derrotado gera um item, com chance de 40% espada, 35% armadura e 25% pocao. O item dura 90 s no chao. A raridade de armas e armaduras segue a tabela abaixo; pocoes sao sempre comuns.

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

Valores, chances e duracoes foram escolhidos como prototipo, sujeitos a balanceamento. Ainda sem loot de jogadores, baus comuns, inventario visual completo, arte final, replicacao de rede ou partida competitiva completa. O respawn de 3 s continua apenas no treino simples; comuns da arena aguardam 60 s e elites e chefes nao ressurgem desde v0.0.8. Codigo ainda nao compilado/testado na UE.

## Bau lendario unico — v0.0.6.1
- Um bau especial gerado no inicio da partida, em um dos 16 pontos candidatos sorteados e validados para piso livre. Sem marcador de localizacao no minimapa.
- G abre a ate 2,5 m com linha de visao, enquanto o jogador puder agir. G novamente coleta a recompensa pelo sistema normal de loot.
- Exatamente um item lendario garantido: 50% espada ou 50% armadura. Nunca pocao ou raridade inferior. Item fica disponivel por 90 s, como loot normal.
- Abertura unica controlada pela autoridade e pelo estado do bau registrado no GameMode. A tampa fica aberta e a luz se apaga; o bau nao reaparece nem ao reiniciar o personagem no treino. Uma nova partida (novo GameMode) gera outro.
- O HUD indica disponibilidade e abertura, sem revelar o local. Se nenhum ponto for valido, registra aviso e nao gera bau sobre obstaculo.
- Lendarios continuam possiveis no loot comum com as chances anteriores; a exclusividade e do bau, nao da raridade. Valores, localizacao, modelo provisorio e momento inicial sao decisoes de balanceamento. Replicacao multiplayer e testes na Unreal pendentes.

## Recompensas PvE v0.0.8
- Comum: um item, tabela original.
- Elite: um equipamento, 75% raro, 22% epico, 3% lendario.
- Chefe: dois equipamentos, cada um com 90% epico e 10% lendario, sorteios independentes (19% de chance de pelo menos um lendario).
- Elites e chefes escolhem espada ou armadura com chances iguais; sem pocoes nesses drops. O bau permanece a fonte de item lendario garantido. Valores provisorios.
