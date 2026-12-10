# Shadow Reborn — guia geral

## Comece aqui em toda sessão
1. [Guia geral](PROJECT_GUIDE.md): decisões permanentes e referências.
2. [Estado atual](PROJECT_STATUS.md): versão, validação, ponto de retomada e próxima ação.
3. [Bugs e soluções](BUGS_AND_SOLUTIONS.md): dificuldades, diagnósticos, correções e evidências.

## Regras permanentes
- Battle Royale medieval PvPvE original, exclusivo Windows PC, UE 5.8 C++, teclado e mouse. DX11 leve; priorizar o PC de referência RX 550 4 GB.
- Sem vigor, stamina ou energia como custo de ataques, corrida, guarda ou esquiva. Sem recarga extra de esquiva; repetir ao terminar o movimento. Q/E/F/R têm recargas.
- Cinco classes atuais, esquivas próprias, nível máximo 20 por partida, vida e dano crescentes.
- Inventário com escolha de equipamentos por ataque, crítico, dano crítico, armadura, redução de dano e HP.
- Mapa de aproximadamente 8 km²; zona fecha em etapas de cinco minutos. Dentro e na borda: ataque normal; fora: somente redução de dano causado, jamais perda de HP pela zona. Não cobrir visão com névoa verde.
- Servidor autoritativo; API e MCP locais de desenvolvimento. MCP somente no Editor. Sem exposição pública até segurança e validação. Recursos originais/licenciados.

## Documentos específicos
- [Design e arquitetura](PROJECT_BIBLE.md), [classes](CLASSES.md), [progressão](PROGRESSION.md), [combate e inventário](COMBAT_INVENTORY.md), [loot](LOOT.md).
- [Arena e zona](ARENA.md), [PvE](MONSTERS.md), [Battle Royale](BATTLE_ROYALE.md).
- [Apresentação 3D do menu](MENU_PRESENTATION.md), [Lobby](LOBBY.md), [rede LAN](NETWORK_LOBBY.md), [servidor dedicado](DEDICATED_SERVER.md).
- [Perfis](PLAYER_PROFILES.md), [autenticação](AUTHENTICATION.md).
- [Playtest](PLAYTEST.md), [roteiro do Guardião](GUARDIAO_PLAYTEST.md), [setup MCP](UNREAL_MCP_SETUP.md), [guia MCP original](UE5_MCP_GUIDE.md).
- [Pipeline de conteúdo e licenças](CONTENT_PIPELINE.md), [catálogo visual de heróis](HERO_VISUALS.md), [gerador do cavaleiro](KNIGHT_GENERATOR.md), [integração dos heróis modulares](MODULAR_HEROES.md).
- [Gates de entrega e validação](RELEASE_GATES.md).
- [Roadmap](ROADMAP.md), [histórico de versões](CHANGELOG.md), [registros de sessões](sessions/).

Documentos históricos podem conter regras substituídas. Conferir código e decisões vigentes antes de alterar.

## Encerramento obrigatório
Antes de concluir cada sessão de desenvolvimento, registrar alterações, arquivos, commits, decisões, testes realmente executados e próxima ação. Atualizar PROJECT_STATUS e BUGS_AND_SOLUTIONS (ou indicar revisão sem novos problemas). Criar registro em sessions/AAAA-MM-DD-NN.md para detalhes. Não colar logs extensos neste guia; referenciar arquivos específicos. Atualizar este índice apenas quando houver regra duradoura ou nova referência. Fazer checkpoints ao concluir etapas, pois uma sessão interrompida pode não permitir uma última gravação. Nunca declarar teste aprovado sem evidência.
