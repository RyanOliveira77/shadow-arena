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
Loot, raridades, consumiveis, equipamentos e monstros variados; depois expansao do mapa e zona de nevoa.
