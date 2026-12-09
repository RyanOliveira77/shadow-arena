# Shadow Reborn

Projeto independente de jogo de ação medieval em terceira pessoa, inspirado na experiência de Shadow Arena. Não afiliado à Pearl Abyss.

## Objetivo

Construir um protótipo em Unreal Engine 5 com combate em tempo real, combos, habilidades, esquiva, defesa, PvE e, posteriormente, partidas multiplayer e battle royale.

## Tecnologias

- Unreal Engine 5.8 (versão instalada pelo desenvolvedor, compilação pendente)
- C++ e Blueprints
- Input nativo clássico (Enhanced Input planejado)
- Gameplay Ability System e Niagara (etapas futuras)
- Git e Git LFS

## Estado atual

v0.1.8: revanche LAN acionada pelo anfitriao, retorno coletivo sem desconectar, preservacao de classes e meta, codigo de acesso opcional via console (sem criptografia ou autenticacao forte). Compilacao/testes pendentes. Sistema anterior: preenchimento de salas LAN com bots autoritativos, presets somente humanos/10/20/30/40 competidores, padrao 10, prioridade a 2-8 humanos, contagem e vitoria incluindo bots. Compilacao e teste de carga pendentes. Sistema anterior: PvPvE LAN, monstros, baus e loot replicados, coleta e abertura autoritativas, HUD de equipamentos e minimapa. Compilacao/testes em rede pendentes; bots LAN ainda ausentes. Sistema anterior: PvP LAN experimental, 2-8 humanos, inicio com todos prontos, spawn na arena, estado de combate e resultado replicados; comandos de ataque/habilidades validados no servidor. Sem PvE, bots ou baus em rede; modo offline preservado. Compilacao e teste de duas instancias pendentes. Sistema anterior: sala LAN experimental via IP, PlayerState de classe/pronto replicados, roster e movimento nativo de personagem em sandbox de rede (ate 8 jogadores; compilacao e teste pendentes). Combate online desativado; sem senha ou matchmaking. Sistema anterior: baus comuns e raros distribuidos pela arena (metas 24 e 8), um lendario, contagem de baus fechados e marcadores proximos no minimapa. GameState publica estado replicavel de partida, zona, sobreviventes e resultado; online ainda indisponivel. Correcao C4458 de Mesh incluida. Sistema anterior: menu principal, lobby offline, escolha previa de classe, presets de 0/9/19/29/39 bots, tela de controles, confirmacao de saida e retorno ao lobby apos resultado. Online exibido apenas como indisponivel. Sistema anterior: prototipo Battle Royale offline com ate 19 bots por padrao, classes e combate compartilhados, disputa de PvE e loot, XP de eliminacoes, eliminacao definitiva, espectador automatico e resultado do ultimo sobrevivente. IA local sem NavMesh, quantidade real depende de spawn livre. Sistema anterior: progressao individual durante a partida, XP de monstros, niveis 1-10, aumento de HP e ataque basico, pontos de habilidade e ultimate desbloqueavel. Teclas 2-5 melhoram Q/E/F/R. Sistema anterior: cinco classes selecionaveis antes da partida (cavaleiro, lutador, assassino, mago e arqueiro), quatro habilidades por classe, passivas, vida e mobilidade distintas, controle e ataques de longo alcance por traces. HUD de selecao F1-F5, escolha fixa. Sistema anterior: tres categorias PvE com atributos distintos, elites e chefes com ataques em area, recompensas por dificuldade, marcadores e vida no HUD. 17 pontos comuns, seis elites e dois chefes candidatos; elites e chefes nao ressurgem. Comuns da arena ressurgem apos 60 s se houver espaco. Sistema anterior: mapa de 480 x 480 metros (25 vezes a area anterior), cinco distritos, oito postos, seis blocos de bosque, estradas secundarias e 25 pontos candidatos de monstros. Circulo fecha em 10 minutos de raio 340 m para 5 m. Bau lendario unico sorteado entre 16 locais candidatos. Sistema anterior: bau lendario unico por partida em local sorteado, uma recompensa garantida de tier 5 (espada ou armadura) e abertura unica. Sistema anterior: loot de monstros com cinco raridades, espada e armadura equipadas por melhoria, ate tres pocoes de cura e HUD de equipamentos. Dano da arma e multiplicador da nevoa sao aplicados juntos. Sistema de zona anterior: zona battle royale com raio decrescente durante 600 segundos e redução linear no dano causado por jogadores fora da zona, até 20% do dano normal; ao retornar, a redução permanece por 15 segundos (configurável) antes de desaparecer. Sem perda de vida pela zona. HUD e minimapa exibem o estado da zona. Arena anterior: arena medieval procedural de 480 x 480 metros, cinco distritos, fortaleza, vila, bosque, campos e pátio, iluminação básica, minimapa e 25 pontos candidatos de inimigos. Preserva o guerreiro articulado, combos, habilidades, guarda, esquiva, vida e vigor. A arena é gerada em tempo de execução; não é um mapa binário nem possui arte realista final. Código ainda não compilado/testado. Regra de último sobrevivente implementada em código; execução completa e multiplayer ainda pendentes. Consulte [o roteiro](docs/ROADMAP.md) e [o design da arena](docs/ARENA.md).

## Primeiro teste local

Clone este repositório, abra ShadowReborn.uproject e siga o [guia de playtest](docs/PLAYTEST.md). Não é necessário criar outro projeto. Configuração inicial em DirectX 11, sem Lumen e Nanite.

## Direitos

Usar código e recursos originais ou devidamente licenciados. Não redistribuir arquivos proprietários do jogo original. A fidelidade desejada é de jogabilidade e atmosfera, não uma cópia de seus recursos.
