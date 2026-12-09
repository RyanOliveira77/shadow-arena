# Vale das Cinzas — primeira arena

Mapa de combate offline gerado em C++ com instancias de formas da engine. Dimensoes: 480 x 480 m (desde v0.0.7). Norte corresponde a +X, leste a +Y.

| Distrito | Posicao | Funcao |
|---|---|---|
| Patio das Cinzas | Centro | Inicio do jogador e primeiro combate |
| Fortaleza em Ruinas | Norte | Portao, torres e entulho |
| Bosque Sombrio | Leste | Arvores, cobertura e corredores |
| Vila Abandonada | Oeste | Seis casas e ruas |
| Campos do Exilio | Sul | Area aberta com pedras |

25 pontos candidatos de inimigos distribuidos pelas estradas e postos, validados por piso e colisao. O minimapa indica jogador (ciano) e inimigos vivos (vermelho). Muralhas delimitam a arena. Estradas em cruz ajudam a orientar o jogador.

## Implementacao
- AShadowArena: geometria instanciada, seed fixa 4217, distritos, spawn e iluminacao.
- AShadowGameMode: gera a arena separada do nivel de teste, posiciona o jogador e cria os inimigos.
- AShadowHUD: minimapa e nome do distrito.
- Luz direcional e skylight sao criados se ausentes no nivel; luzes locais nos quatro braseiros. Nevoa atmosferica desativada temporariamente para investigar a tela verde.
- Colisao nas estruturas e troncos; folhas e caminhos decorativos sem colisao.

## Limites
Terreno plano, blocos e primitivas, sem arte realista, NavMesh ou mapa .umap. Nenhuma compilacao ou execucao foi feita. A IA usa perseguicao direta e pode ficar bloqueada por obstaculos. O tamanho e a densidade foram escolhidos para um prototipo leve, nao para 40 jogadores. As cores dependem do parametro do material basico. O minimapa de treino mostra todos os inimigos vivos; futura partida competitiva devera limitar informacao por visibilidade.

## Proxima iteracao
Loot, raridades, consumiveis, equipamentos e monstros variados; depois bots competidores e vitoria do ultimo sobrevivente.

## Zona segura v0.0.5
- Centro fixo no centro da arena nesta primeira iteracao.
- Raio inicial de 340 m (cobre o mapa quadrado de 480 m); raio final de 5 m.
- Fecha continuamente durante 600 s, permanecendo no raio final.
- Multiplicador fora da zona: max(0.2, 1 - 0.8 * clamp(tempo_da_partida/600,0,1)).
- Dentro da zona e na borda: multiplicador 1, restaurado imediatamente ao voltar. Fora: somente dano causado reduzido.
- Avaliado na posicao do atacante no momento do impacto; ataques basicos e habilidades passam pela mesma funcao.
- A zona nao retira vida. Monstros de treino nao sao competidores e mantem dano normal. Bots competidores futuros devem usar a mesma regra dos jogadores.
- Limite visual com segmentos baixos sem colisao e circulo no minimapa. Aviso discreto no HUD, sem sobreposicao de nevoa na tela.
- Raio, centro e curva sao escolhas iniciais de balanceamento, ainda sem playtest.

## Correcao de visibilidade e zona
- Penalidade individual calculada pela autoridade e replicada. Fora, acompanha o relogio geral da partida, com piso de 20% do dano normal.
- Ao entrar na zona segura, o dano causado volta imediatamente a 100%. A zona nao altera vida nem vigor.
- Ataques basicos e habilidades usam a posicao do atacante no impacto. HUD indica dentro/fora e percentual de dano causado. Sem nevoa atmosferica enquanto a tela verde for investigada.
- Compilacao e verificacao visual local ainda necessarias.

## Expansao v0.0.7
- 480 x 480 m = 230.400 m2, 25 vezes a area de 96 x 96 m.
- Fortaleza e vila deslocadas para os setores externos sem aumentar a escala das estruturas. Seis blocos de bosque, pedras dispersas, oito postos em ruinas e estradas secundarias.
- Muralhas continuas de 48 segmentos por lado. Minimap usa a constante MapSize. Raio inicial 340 m e final 5 m; tempo e curva de dano inalterados.
- 25 pontos candidatos de monstros e 16 pontos candidatos para o unico bau lendario; locais obstruidos sao ignorados. Sem arte final, sem bots competidores e sem partida multiplayer completa. Desempenho, colisao, distribuicao e escala ainda precisam de playtest.

## v0.3.0 — Arena ampliada
Area quadrada de 2.828 km por lado (7.997584 km2), terreno plano procedural. 24 novos nucleos de distritos com vegetacao, ruinas, vilas e cobertura; 72 pontos adicionais de monstros. Metas de 80 baus comuns e 24 raros, um lendario; quantidade real depende de validacao de colisao. Mantem ate 40 competidores e a mesma escala humana. A zona fica parada por 300 s e fecha em etapas aos 5, 10, 15, 20 e 25 minutos (raios 2000, 1300, 750, 300, 80, 5 m). Fora, ataque 100/84/68/52/36/20% conforme etapa, dentro sempre 100%; sem perda de HP. Sem nevoa que cubra a tela. As partes anteriores deste documento descrevem versoes historicas. Densidade, desempenho, navegacao e duracao de partida ainda precisam de testes.
