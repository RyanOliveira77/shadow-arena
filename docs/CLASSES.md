# Classes iniciais — v0.0.9

No lobby (v0.1.1), F1 Cavaleiro, F2 Lutador, F3 Assassino, F4 Mago, F5 Arqueiro. Enter confirma a selecao e inicia a partida. Escolha fixa durante a partida; o relogio de 600 s da zona comeca apos a confirmacao.

| Classe | HP | Movimento cm/s | Corrida cm/s | Passiva |
|---|---:|---:|---:|---|
| Cavaleiro | 150 | 420 | 620 | 15% reducao de dano recebido |
| Lutador | 120 | 490 | 735 | 28 de vigor por segundo de regeneracao |
| Assassino | 85 | 560 | 840 | 30% dano adicional pelas costas |
| Mago | 80 | 445 | 670 | 15% dano adicional em habilidades |
| Arqueiro | 90 | 510 | 765 | 20% dano adicional a partir de 8 m |

| Classe | Q | E | F | R |
|---|---|---|---|---|
| Cavaleiro | Corte guardiao | Investida | Escudo atordoante | Baluarte |
| Lutador | Punho ascendente | Chute giratorio | Impacto | Terremoto |
| Assassino | Corte rapido | Perfuracao | Tendao cortado | Execucao |
| Mago | Rajada arcana | Gelo | Prisao arcana | Tempestade |
| Arqueiro | Flecha perfurante | Tiro de dispersao | Flecha de lentidao | Salva de flechas |

Os valores completos de dano, alcance, custo, recarga e efeitos estao em ShadowClassData.cpp. Ataques de mago e arqueiro usam traces instantaneos na direcao da mira; nao sao projeteis fisicos. Area neste prototipo significa sweep mais largo, nao efeitos persistentes. Controle aplica atordoamento ou lentidao de 35%; elites recebem duracao de 60%, chefes sao imunes ao controle explicito. Dano e multiplicador da nevoa continuam combinados com arma e passiva; armadura e passiva defensiva se multiplicam. Pocoes continuam curando 35 HP limitados ao maximo da classe.

Guardas frontais reduzem 80/55/35/35/40% antes da armadura e passiva, respectivamente. Todos ainda usam vigor, nao mana separada. Equipamentos atuais funcionam como melhoria generica de arma e armadura (nomes ainda dizem espada). Visuais geometricos e poses compartilhadas. Sem replicacao, escolha multiplayer ou testes na engine. Valores iniciais escolhidos para balanceamento.
