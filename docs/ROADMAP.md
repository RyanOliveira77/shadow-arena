# Roteiro de desenvolvimento

## v0.1 — Protótipo de combate offline
- [x] Definir Unreal Engine 5, C++ e Blueprints.
- [x] Criar repositório e documentação inicial.
- [x] Adicionar estrutura inicial do projeto C++ e código de personagem em terceira pessoa.
- [ ] Compilar o projeto localmente e salvar mapa básico de teste.
- [ ] Validar câmera, movimento, salto e desempenho.
- [x] Implementar código inicial de corrida, esquiva, bloqueio e stamina (teste pendente).
- [x] Criar guerreiro provisório articulado de espada e escudo com poses procedurais (teste pendente).
- [ ] Substituir geometria provisória por modelo esquelético realista, texturas e animações licenciadas.
- [x] Implementar código inicial de ataques básicos, combos, quatro habilidades, recarga e dano (teste pendente).
- [x] Adicionar HUD de vida/vigor/recargas e inimigo com perseguição direta, aviso de golpe e reação a impacto (teste pendente).
- [ ] Validar equilíbrio e janelas de golpe, esquiva e guarda no editor.
- [ ] Validar perseguição, interrupção, respawn e colisões na arena.
- [x] Adicionar código de arena procedural, cinco distritos, iluminação, minimapa e pontos de inimigos (teste pendente).
- [ ] Validar geração, colisões, iluminação e desempenho da arena.
- [ ] Adicionar navegação por NavMesh, áudio e VFX finais.
- [ ] Gerar build Windows jogável e testar.

## v0.2 — Arena PvE
- [x] Base geométrica da arena medieval (teste pendente).
- [x] Implementar loot de monstros, cinco raridades, equipamento de melhorias, pocoes e HUD (teste pendente).
- [ ] Validar loot, combate com equipamento e debuff, economia da partida.
- [x] Bau lendario unico e mapa expandido para 480 x 480 m (teste pendente).
- [x] Implementar tres ranks PvE, ataques em area de elites e chefes, loot por dificuldade e respawn limitado (teste pendente).
- [ ] Validar combate e recompensas dos monstros, spawn, desempenho e balanceamento.
- [ ] Loot espalhado pelo mapa e interface de inventario completa.
- [ ] Substituir blocos por terreno, arquitetura e vegetação com arte realista licenciada.
- [x] Cinco classes com selecao inicial, atributos, passivas e habilidades distintas (teste pendente).
- [ ] Validar mira, controle, dano, escolha de classe, arte e balanceamento.
- [ ] Adicionar projeteis visiveis, animacoes e efeitos especificos de classe.
- [x] Implementar progressao de nivel 1-10, XP de monstros, pontos e ranks por habilidade (teste pendente).
- [ ] Validar ritmo de evolucao em partidas de 10 minutos e validar XP de eliminacoes PvP implementado junto aos bots.
- [x] Implementar código da zona segura progressiva de 10 minutos e penalidade de dano fora da zona (teste pendente).
- [x] Bots competidores, eliminação definitiva e vitória do último sobrevivente em código offline (teste pendente).
- [ ] Validar partidas completas, navegação dos bots, espectador e desempenho.
- [ ] Evoluir IA com NavMesh e decisões táticas; preparar infraestrutura de rede.
- [ ] Replicar relógio, raio e estado da zona para multiplayer.

## v0.3 — Multiplayer
- [ ] Replicação e validação de combate no servidor.
- [ ] Salas privadas, testes de latência e partidas pequenas.
- [ ] Escalar gradualmente rumo a partidas de 40 jogadores.

## Futuro
- [ ] Matchmaking, ranking, otimização, arte licenciada e avaliação de publicação na Steam.

Cada etapa exige teste local antes de ser considerada concluída. Priorizar sensação de combate e estabilidade, depois gráficos.

## Menu e lobby v0.1.1
- [x] Menu principal, lobby offline com selecao de classe e quantidade de bots, controles e retorno apos resultado (teste pendente).
- [ ] Validar fluxo do menu, pausa, recarga de mapa e preservacao de preferencias.
- [ ] Interface clicavel UMG e infraestrutura real de sessoes online, replicacao e matchmaking.

## v0.1.3
- [x] Baus comuns e raros; aprimorar spawn, HUD e disputa de baus.
- [x] Primeiro GameState replicavel, com dados publicos da partida.
- [ ] Testar compilacao e gameplay da versao 0.1.3 na UE 5.8.
- [ ] PlayerState e PlayerController para selecao/ready e comandos validados; sessoes privadas LAN; replicar atores, combate e zona; testar dois jogadores.

## v0.1.4
- [x] PlayerState e RPCs de selecao de classe e pronto no servidor.
- [x] Hospedagem listen server, conexao direta via IP e HUD de roster.
- [x] Sandbox de movimentacao replicada, separado de combate offline.
- [ ] Compilar e validar com duas instancias UE 5.8, entrada e saida, classes e movimento.
- [ ] Inicio de partida autoritativo para todos os jogadores prontos, spawn na arena e replicacao dos atores e combate.

## v0.1.5
- [x] Inicio PvP LAN com 2-8 humanos prontos, reserva de spawn e arena procedural.
- [x] RPCs de combate, estado de heroi replicado, HUD e ultimo sobrevivente em rede (codigo, teste pendente).
- [ ] Compilar e validar duas instancias, latencia, colisao, mira e desconexao.
- [ ] Replicar monstros, baus, loot e bots; sincronizar abertura e coleta sem duplicacao.
- [ ] Melhorar seguranca, interface, partida de retorno e matchmaking.

## v0.1.6
- [x] Spawn compartilhado PvE e baus no servidor LAN.
- [x] Replicacao de estado dos monstros, baus e loot, HUD e minimapa LAN (codigo).
- [ ] Compilacao e teste de disputa de loot, IA, morte/respawn e modo offline.
- [ ] Bots autoritativos em partidas LAN e ajuste do total de competidores.
- [ ] Fluxo de retorno ao lobby, senha e matchmaking.

## v0.1.7
- [x] Bots autoritativos LAN, metas de preenchimento, prioridade humana, vitoria e espectador incluindo IA.
- [ ] Compilar e testar v0.1.7 com 2 clientes e meta 10; aumentar carga gradualmente.
- [ ] Retorno coletivo ao lobby e revanche; senha para sala e tratamento de falhas de conexao.
- [ ] Matchmaking e ranking somente apos validacao da rede e do fluxo completo.

## v0.1.8
- [x] Codigo de acesso LAN opcional e validacao PreLogin; sem criptografia.
- [x] Retorno coletivo com novos pawns, limpeza de rodada e preservacao de sala.
- [ ] Compilar e testar duas instancias, tres rodadas e rejeicao de codigo errado.
- [ ] Interface de sala mais completa, descoberta LAN e tratamento de erros de conexao.
- [ ] Matchmaking e ranking apos infraestrutura de autenticacao e servidores.

## v0.1.9
- [x] Navegador LAN experimental, descoberta UDP IPv4, criacao e entrada com codigo pelo HUD.
- [ ] Compilar e testar fluxo completo de duas instancias, descoberta, senha, combate, bots e revanche.
- [ ] Corrigir falhas de compilacao/execucao antes de matchmaking; adicionar tratamento persistente de erros e, depois, infraestrutura de contas/servidor.

## v0.2.0 — Candidata de estabilizacao
- [x] GameInstance com avisos de falha de rede/viagem e exibicao no menu.
- [x] Correcao de limpeza de competidores na revanche e bind explicito de busca LAN.
- [x] Quatro testes automatizados de regras e script Windows de validacao.
- [ ] Executar compilacao e testes na UE 5.8 instalada no Windows; corrigir erros reais.
- [ ] Testar offline e duas instancias LAN, incluindo descoberta, acesso e tres rodadas.
- [ ] Avancar para infraestrutura online somente apos validacao integrada.

## v0.2.1
- [x] Target Server e ciclo de partidas sem anfitriao humano (codigo).
- [x] Configuracao de minimo de humanos, bots e tempo de retorno.
- [ ] Compilar v0.2.1, validar PIE dedicado e regressao offline/LAN.
- [ ] Build com engine adequada, cook de mapa e teste do executavel dedicado.
- [ ] Contas, autenticacao e matchmaking apos validacao; nao expor servidor publicamente.

## v0.2.2
- [x] Perfil local e estatisticas offline persistentes (codigo).
- [x] Esquema SQLite de desenvolvimento e inicializador.
- [ ] Compilar e testar perfil; executar inicializador e testar constraints.
- [ ] Autenticacao real e API autorizada de resultados; matchmaking apenas apos validacao.

## v0.2.3
- [x] Migracao SQLite v2 e API de autenticacao loopback (codigo).
- [x] Testes automatizados do backend (nao executados).
- [ ] Executar testes Python, compilacao UE e regressao multiplayer.
- [ ] Integrar cliente HTTP, interface de cadastro/login e perfil autenticado na Unreal.
- [ ] Autorizacao do servidor, identidade de producao e HTTPS antes de matchmaking publico.

## v0.2.4
- [x] Cliente HTTP/JSON e menu de cadastro/login/perfil por teclado (codigo).
- [x] Sessao em memoria, logout e mensagens de erro.
- [ ] Compilar e testar integracao Unreal/API, regressao offline/LAN.
- [ ] Autorizacao de entrada e resultados de partidas pelo servidor, com identidades verificadas.
- [ ] HTTPS e infraestrutura de producao antes de matchmaking publico.

## v0.3.2
- [x] Remover custos legados e recarga extra de esquiva.
- [x] Inventario com mouse e teclado.
- [ ] Validar seis testes e gameplay Windows.
- [ ] Proxima etapa: feedback de dano, critico e habilidades, depois balanceamento.

## v0.3.3
- [x] Feedback cosmético de dano efetivo, crítico, dano recebido e impacto.
- [x] Sete testes de regras exigidos pelo script Win64.
- [ ] Compilar, testar visual e LAN; estabilizar antes de balancear habilidades.

## v0.3.4
- [x] Acertos circulares e fórmulas centralizadas de dano.
- [x] Teste HitResolution obrigatório.
- [ ] Build e playtest Win64/LAN; balanceamento baseado em resultados.

## v0.3.5 — visual
- [x] Catálogo esquelético opcional, sincronização de clipes e fallback.
- [ ] Build/nove testes e importação de um conjunto de arte autorizado.
- [ ] AnimBlueprint, transições, sockets, retarget e materiais após teste.

## v0.3.6
- [x] Campos de acessórios e materiais, contrato AnimBP e matemática de transições.
- [ ] Validar build e dez testes; obter/importar conjunto autorizado completo, configurar sockets/materiais/AnimBP, testar visual e FPS.
- [ ] Após validação: retarget/IK e melhorias de conteúdo conforme playtest.

## v0.3.7
- [x] Gerador original de arte esquelética, equipamentos e 13 clipes.
- [ ] Executar Blender, validar manifesto e importação, configurar catálogo e testar Unreal/Win64.
- [ ] Expandir arte para as outras classes após validação do cavaleiro.

## v0.3.8–0.3.9 — estabilização
- [x] Percepção PvE escalonada e redução de decoração dedicada.
- [x] Robustez de manifestos, testes Python adicionais e validação integrada.
- [ ] Executar gates de [RELEASE_GATES.md](RELEASE_GATES.md); não considerar o jogo pronto antes dos resultados.

- [x] Workflow CI Python versionado.
- [ ] Confirmar execução CI, validar UE local e seguir gates restantes.

## v0.3.10
- [x] Confirmar CI v0.3.9 (16 testes Python).
- [x] Implementar identidade de seleção e teste InventoryIdentity.
- [ ] Build/11 testes UE e regressão LAN com atraso/soltar/recoletar.

## v0.3.11
- [x] Conferir CI da v0.3.10.
- [x] Validar intenção de esquiva e preservar direção de animação.
- [ ] Build/12 testes UE e regressão LAN.

## v0.3.12
- [x] Confirmar CI da v0.3.11.
- [x] Reduzir consultas de direção dos bots e priorizar recuo sob ameaça.
- [ ] Build/13 testes UE, medir CPU e confirmar navegação/comportamento em jogo.

## v0.3.13
- [x] Revisar limpeza de rodada e desconexão.
- [x] Implementar apresentação 3D inicial e lobby, mantendo teclado.
- [ ] Validar 14 testes UE, 3 rodadas LAN e visual de menu; depois interação mouse, áudio e arte final.
