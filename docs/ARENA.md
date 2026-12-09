# Vale das Cinzas — primeira arena

Mapa de combate offline gerado em C++ com instancias de formas da engine. Dimensoes: 96 x 96 m. Norte corresponde a +X, leste a +Y.

| Distrito | Posicao | Funcao |
|---|---|---|
| Patio das Cinzas | Centro | Inicio do jogador e primeiro combate |
| Fortaleza em Ruinas | Norte | Portao, torres e entulho |
| Bosque Sombrio | Leste | Arvores, cobertura e corredores |
| Vila Abandonada | Oeste | Seis casas e ruas |
| Campos do Exilio | Sul | Area aberta com pedras |

Cinco pontos de inimigos, um por distrito. O minimapa indica jogador (ciano) e inimigos vivos (vermelho). Muralhas delimitam a arena. Estradas em cruz ajudam a orientar o jogador.

## Implementacao
- AShadowArena: geometria instanciada, seed fixa 4217, distritos, spawn e iluminacao.
- AShadowGameMode: gera a arena separada do nivel de teste, posiciona o jogador e cria os inimigos.
- AShadowHUD: minimapa e nome do distrito.
- Luz direcional, skylight e nevoa sao criados se ausentes no nivel; luzes locais nos quatro braseiros.
- Colisao nas estruturas e troncos; folhas e caminhos decorativos sem colisao.

## Limites
Terreno plano, blocos e primitivas, sem arte realista, NavMesh ou mapa .umap. Nenhuma compilacao ou execucao foi feita. A IA usa perseguicao direta e pode ficar bloqueada por obstaculos. O tamanho e a densidade foram escolhidos para um prototipo leve, nao para 40 jogadores. As cores dependem do parametro do material basico. O minimapa de treino mostra todos os inimigos vivos; futura partida competitiva devera limitar informacao por visibilidade.

## Proxima iteracao
Loot, raridades, consumiveis, equipamentos e monstros variados; depois expansao do mapa, bots competidores e vitoria do ultimo sobrevivente.

## Zona segura v0.0.5
- Centro fixo no centro da arena nesta primeira iteracao.
- Raio inicial de 68 m (cobre o mapa quadrado de 96 m); raio final de 5 m.
- Fecha continuamente durante 600 s, permanecendo no raio final.
- Multiplicador fora da zona: max(0.2, 1 - 0.8 * clamp(tempo_da_partida/600,0,1)).
- Dentro da zona sem debuff: multiplicador 1. Ao retornar da nevoa, mantem a reducao vigente no instante de saida por 15 segundos (duracao inicial configuravel em FogDebuffDuration).
- Avaliado na posicao do atacante no momento do impacto; ataques basicos e habilidades passam pela mesma funcao.
- A zona nao retira vida. Monstros de treino nao sao competidores e mantem dano normal. Bots competidores futuros devem usar a mesma regra dos jogadores.
- Limite visual com segmentos instanciados sem colisao e circulo no minimapa. Nao ha ainda efeito de nevoa exclusivo para quem esta fora.
- Raio, centro e curva sao escolhas iniciais de balanceamento, ainda sem playtest.

## Debuff persistente v0.0.5.1
- O estado e individual por jogador. Fora da zona, a penalidade acompanha o relogio geral da partida, com piso de 20% do dano normal.
- Ao entrar na zona segura, a intensidade fica congelada por 15 s; ao expirar, o dano retorna a 100% de uma vez.
- Voltar para a nevoa antes do fim cancela a contagem de recuperacao e aplica a intensidade atual da partida. A contagem inteira recomeca na proxima saida; nao acumula multiplicadores.
- Exemplo: aos 600 s, sair com multiplicador 0.2 conserva 0.2 por 15 s. Nenhum dano de vida e aplicado pela nevoa.
- Ataques basicos e habilidades usam o estado do atacante no impacto. HUD mostra percentual efetivo e tempo restante dentro da zona.
- Estado calculado pela autoridade; replicacao multiplayer ainda nao implementada. A duracao inicial de 15 s e uma escolha provisoria de balanceamento, nao testada na engine.
