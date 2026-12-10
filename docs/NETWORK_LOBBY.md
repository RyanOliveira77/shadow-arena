# Sala LAN experimental — v0.1.4

Esta versao separa o modo offline do sandbox de rede. Em uma sala listen server, ate 8 jogadores podem conectar via IP, escolher classes, alternar pronto e andar pelo nivel inicial salvo no Editor. O servidor valida os RPCs de lobby e replica classe e pronto via PlayerState; o CharacterMovement nativo sincroniza os avatares. Trocar de classe cancela pronto. O GameState replica o roster via PlayerArray. Nao ha partida online, combate, monstros, baus de rede, inicio quando todos prontos, senha, NAT traversal, autenticacao ou matchmaking.

## Teste no editor
1. Compilar ShadowRebornEditor (Development Editor/Win64). Abrir o mapa Basic salvo como PrototypeArena, com piso e PlayerStart. Confirmar GameMode ShadowGameMode. Para conexao real, salvar o mesmo mapa nos dois PCs e configurar Game Default Map.
2. No menu Play, Advanced Settings, selecionar 2 jogadores e Play As Listen Server; usar New Editor Window ou Standalone conforme suporte do editor. Esta configuracao entra diretamente no sandbox de rede. O modo offline deve usar 1 jogador, Play Standalone.
3. Confirmar duas entradas no HUD. Escolher classes diferentes com F1-F5. Enter alterna pronto. Mudar classe cancela pronto. Conferir ambos os lados. Andar com WASD e observar outro avatar.
4. Verificar saida e desconexao. Testar Esc em Standalone, pois PIE pode interceptar Esc.
5. Para testar via IP em duas instancias Standalone (ou builds equivalentes), abrir o mesmo mapa, pressionar O e Enter no host, ou usar console ShadowHost. No cliente, console ShadowJoin 192.168.x.x:7777 (substituir pelo IPv4 LAN real do host). Para teste local, 127.0.0.1:7777. Nao expor a porta publicamente. Firewall do Windows: permitir UnrealEditor somente em rede privada se necessario. A sala nao e protegida por senha.
6. Verificar que nenhuma classe inicia combate online, inclusive quando todos prontos. Confirmar que menu offline ainda inicia arena com bots e baus.

## Limites
A versao ainda nao foi compilada nem executada na UE neste ambiente. O limite de 8 e provisoria regra de admissao (PreLogin), nao teste de carga. A interface usa Canvas e teclado. O mapa inicial e local ao projeto do usuario; nao ha mapa binario versionado. Conexao direta depende do firewall, porta e mapa existente em ambos os lados. A proxima etapa deve migrar inicio de partida, spawn e arena para o servidor, replicacao de atores e comandos de combate com validacao autoritativa.


## Atualizacao v0.1.5 — PvP experimental
A partir desta versao, a descricao anterior de sandbox sem combate vale apenas para v0.1.4. Na sala LAN, com 2 a 8 jogadores humanos e todos prontos, o servidor reserva pontos livres no mapa procedural, trava a selecao, inicializa as classes e inicia a partida. Entrada tardia e rejeitada pelo PreLogin. A geometria deterministica da arena e reconstruida nos clientes, com relogio e raio publicados pelo GameState. Nao ha bots, monstros ou baus gerados na partida LAN nesta etapa; o modo offline conserva esses sistemas.

O servidor calcula alcance, dano, stamina, guarda, esquiva, habilidades, cooldowns, XP de eliminacao, penalidade da nevoa e sobreviventes. O cliente envia apenas tipo de comando e rotacao de mira, sem informar dano, alvo ou posicao de impacto. Atributos e estados visuais sao replicados; o cliente nao executa ResolveHit. A movimentacao usa CharacterMovement nativo e ainda precisa de testes de latencia, predicao e seguranca. A mira de ataques a distancia usa direcao de controle no momento do ataque em rede, diferente da mira por camera offline. Nao e um sistema anti-cheat completo.

Eliminados nao ressurgem. O servidor tenta mudar a camera para um sobrevivente; desconexao retira o jogador da contagem. A partida termina com um sobrevivente ou nenhum; o HUD mostra resultado replicado. Esc sai da sala; uma nova partida requer hospedar/conectar novamente. Sem senha, matchmaking, Internet relay ou servidor dedicado distribuido.

### Teste de aceite v0.1.5 (nao executado)
- Compilar ShadowRebornEditor na UE 5.8, usar mesmo mapa Basic salvo em ambas as instancias.
- Em Play Settings, 2 jogadores / Listen Server. Confirmar entrada, classes e pronto. Um jogador pronto sozinho nao inicia. Ambos prontos iniciam.
- Confirmar mapa e colisao nos dois lados, spawn em locais separados, movimento e relogio/raio iguais; sem bots/monstros/baus na arena LAN.
- Encontrar o adversario: testar ataque, guarda, esquiva, Q/E/F, stamina, recarga e XP. R exige desbloqueio por progressao (sem PvE nesta versao, progressao limitada em salas pequenas).
- Confirmar dano e controles calculados pelo host, colisao/obstaculos, debuff de nevoa e zero perda de vida apenas pela nevoa.
- Confirmar morte sem respawn, vencedor em ambas as telas, saida durante partida e bloqueio de nova entrada.
- Testar offline separadamente com 1 jogador, Standalone, 9 bots e baus comuns/raros/lendario.
- Sem testes de compilacao, execucao ou carga neste ambiente; relatar log e divergencias para correcao.


## v0.1.6 — PvPvE e loot replicado
Substitui a limitacao de PvE ausente da v0.1.5. O servidor usa a mesma rotina de spawn de monstros do modo offline (25 pontos candidatos, dois bosses e seis elites). Pontos ocupados sao descartados. Baus: metas de 24 comuns, 8 raros e 1 lendario, sujeitos a validacao do piso e colisao. IA, dano, morte, respawn dos comuns, abertura dos baus e criacao/coleta/expiracao de loot sao autoritativos. O estado de abertura e tier do bau, rank, HP e preparacao de ataque de monstros, e tipo/tier do loot sao replicados. O cliente atualiza os visuais por RepNotify e usa o relogio do servidor. HUD mostra contagens, equipamento, pocao, inimigo proximo e minimapa. G abre ou coleta; 1 usa pocao. Abertura reserva o bau antes de gerar o item, e coleta usa a verificacao de proximidade e destruicao no servidor.

### Teste de aceite (pendente)
- Compilar v0.1.6 na UE 5.8. Iniciar 2 jogadores LAN e conferir mapa, colisao, HUD e contagem real de baus.
- Jogadores encontram o mesmo bau. Apertar G simultaneamente: apenas uma recompensa. Ambos veem tampa aberta. Repetir G para coletar: somente um recebe o mesmo item; o outro ve o desaparecimento.
- Confirmar tiers de baus e loot, limite de 3 pocoes, melhoria somente de equipamento superior e reducao de HP/ataque conforme equipamentos.
- Atacar o mesmo monstro de ambos os lados: HP consistente, ataque anunciado, XP ao autor do golpe final e drop unico (boss gera dois itens). Comum reaparece apos 60s se ponto livre; elite e boss nao reaparecem.
- Confirmar expiração do loot apos 90s no servidor, sem item fantasma no cliente; derrotado PvP solta equipamento e pocoes, sem respawn.
- Confirmar modo offline com bots continua funcionando. Testar desconexao e vitoria no PvPvE.
- Ainda sem bots LAN, senha ou matchmaking. Replicacao e desempenho precisam de validacao em execucao; nenhum build/teste UE foi executado neste ambiente.


## v0.1.7 — Bots LAN
Substitui a limitacao de ausencia de bots da v0.1.6. Antes de todos ficarem prontos, o anfitriao listen server usa setas esquerda/direita para selecionar meta de competidores: somente humanos, 10, 20, 30 ou 40. Padrao 10. Sala continua limitada a 2-8 humanos; bots ocupam somente as vagas restantes. Exemplo: 2 humanos + meta 10 = ate 8 bots; 8 humanos + meta 40 = ate 32 bots. A meta e replicada; clientes nao podem altera-la. Nao e matchmaking nem suporte a 40 conexoes humanas.

O servidor reserva spawns de humanos primeiro, gera PvE e baus e preenche as vagas em locais validados por piso, colisao e espacamento. Candidatos extras de spawn foram adicionados; se nao houver locais livres suficientes, a partida inicia com o total efetivamente criado, sem sobrepor atores. O log mostra humanos/bots/total/meta. Bots nao precisam de PlayerState nem de Controller, contam como competidores validos, podem vencer e ser observados. IA usa o mesmo sistema offline (navegacao direta com desvios, sem NavMesh), classes, habilidades, equipamentos, XP, pocoes e penalidade de nevoa. Mira a distancia do bot usa sua orientacao, nao mira de cliente. Frequencia de atualizacao de bots configurada para 20 Hz (minima 5), relevancia por distancia de 150 m; a efetividade dessas configuracoes precisa ser medida. O HUD mostra humanos e bots vivos separadamente. O modo offline continua disponivel.

### Testes de aceite — pendentes
- Compilar v0.1.7 na UE 5.8. Testar offline e LAN com 2 instancias.
- Selecionar somente humanos; conferir ausencia de bots. Recriar sala e testar meta 10, com 2 humanos e ate 8 bots. Cliente nao altera a meta. Todos prontos iniciam.
- Confirmar que os bots sao vistos nos dois clientes, que andam, atacam, coletam e disputam baus, sobem de nivel e convergem para a zona. Confirmar contagem real e IDs distintos.
- Testar eliminacao de humano e bot, espectador de bot, vitoria de bot e desconexao. Conferir que bots nao ocupam PlayerArray nem vagas humanas.
- Testar metas 20, 30 e 40 somente depois da estabilidade com 10; medir FPS, tempo de frame, banda e CPU no host. Nao existe garantia de 40 competidores simultaneos em hardware atual.
- Sem compilacao UE, teste em rede ou benchmark neste ambiente.


## v0.1.8 — Retorno coletivo e codigo de acesso LAN
Apos o resultado, somente o anfitriao do listen server pode pressionar Enter para retornar todos ao lobby. O servidor prepara novos pawns antes de substituir os antigos, preserva PlayerStates, conexoes, classes, meta de competidores e codigo de sala. Pronto retorna a falso. Remove bots, baus, monstros gerados e loot da rodada na arena; reutiliza geometria e reinicia o relogio no proximo inicio. Vida, vigor, XP, equipamentos, eliminacoes e cooldowns voltam ao estado inicial por criacao de novo pawn. Nao ha nova conexao nem ServerTravel nesse retorno. Se a criacao dos novos pawns falhar, permanece no resultado e pode tentar novamente.

### Codigo de acesso
- Sala aberta: O e Enter, ou console ShadowHost.
- Sala com codigo: no console do modo standalone, ShadowHostProtected Arena482 (exemplo).
- Entrar: ShadowJoinProtected 192.168.1.10:7777 Arena482 (substitua IP e codigo).
- Formato: 6 a 32 caracteres ASCII, letras, numeros, hifen e sublinhado, diferencia maiusculas/minusculas. PreLogin rejeita codigo incorreto, sala cheia, partida iniciada e reset em andamento.
- O GameState publica apenas se a sala exige codigo; nao replica o valor. IMPORTANTE: codigo trafega como opcao de URL da Unreal e pode aparecer em logs/historico; nao ha criptografia de transporte ou autenticacao forte nesta etapa. Use codigo descartavel, nunca senha de conta, e limite a rede LAN confiavel. Nao publique a porta na internet.
- Esc desconecta apenas o cliente que sai; se o host sair, a sala encerra. Nao ha migracao de host, reconexao automatica ou interface mascarada de senha.

### Testes pendentes
1. Compilar e testar duas instancias em standalone com mesmo mapa. Testar tambem PIE Listen Server para fluxo de revanche.
2. Hospedar com codigo descartavel. Rejeitar entrada sem codigo, codigo errado e diferenca de maiusculas. Aceitar codigo correto. Confirmar que HUD nao exibe o valor.
3. Selecionar meta 10 e classes diferentes. Jogar ate o resultado, verificar que cliente nao consegue resetar e host consegue.
4. Confirmar retorno dos dois jogadores sem desconectar, classes e meta preservadas, pronto falso, vida/equipamento/XP reiniciados. Comecar segunda e terceira partida; conferir contagens de baus/bots/monstros e ausencia de atores antigos.
5. Testar desconexao antes do reset, entrada apos retorno e saida do host. Conferir modo offline.
6. Nenhuma compilacao, teste de rede ou seguranca foi executado neste ambiente.


## v0.1.9 — Navegador LAN experimental
No menu principal, O abre o navegador e inicia uma busca de 2,5 segundos. R atualiza. Setas cima/baixo selecionam; Enter conecta a sala escolhida, solicitando codigo se protegido. H cria sala aberta; P cria sala com codigo. Codigo de 6 a 32 caracteres, letras ASCII, numeros e hifen/sublinhado; Shift para maiusculas, Backspace apaga, Enter confirma e Esc cancela. O HUD mascara os caracteres. Esc sem dialogo retorna ao menu. Comandos diretos ShadowHost, ShadowHostProtected, ShadowJoin e ShadowJoinProtected permanecem como alternativa.

Descoberta usa broadcast UDP IPv4 e loopback na porta 7778. Resposta ecoa nonce de busca e inclui porta do servidor, quantidade de humanos, meta de competidores e indicador de protecao (nunca o codigo). Apenas listen servers locais respondem quando aguardam jogadores e ainda tem vagas. Lista de ate 32 respostas deduplicadas por endereco, seis linhas visiveis por vez. Busca e resposta tem buffers e processamento limitados, sem thread extra. A lista e um snapshot: R para atualizar; servidor confirma admissibilidade no PreLogin. Nao ha descoberta pela internet, autenticacao forte, nome personalizado de sala nem reconexao automatica; falhas de viagem ainda dependem do tratamento padrao da Unreal. Codigo de acesso continua em URL sem criptografia. Nao exponha portas publicamente.

### Testes pendentes
- Compilar UE 5.8 e abrir duas instancias Standalone no mesmo mapa salvo. O anfitriao cria sala via H; no outro abrir O/R, selecionar e Enter. Testar dois PCs na mesma rede. Se necessario, permitir somente em rede privada UDP 7778 e porta de jogo (normalmente UDP 7777); roteadores com isolamento de clientes podem impedir descoberta.
- Criar sala via P; confirmar mascara e validacao do codigo, entrada correta e rejeicao do incorreto; confirmar que busca nao exibe o codigo.
- Conferir ocupacao e meta, ausencia de duplicatas na lista, R apos encerrar sala, ausencia de salas cheias/em partida, reaparecimento apos revanche. Testar fallback por IP.
- Usar Standalone para teste de descoberta; PIE pode alterar portas, rotas e captura do teclado. Uma sala anunciada por maquina/porta de descoberta. Nenhuma compilacao ou teste de rede foi executado neste ambiente.


## v0.3.16 — confirmação de partida

Todos prontos abrem uma janela de 15 segundos. Cada pessoa aceita por clique ou Enter, ou recusa por clique ou Esc. O servidor exige unanimidade entre os humanos presentes na abertura. A recusa, o prazo esgotado e a mudança de jogadores cancelam a tentativa e desmarcam todos. Repita o processo na revanche. Veja o roteiro em [PLAYTEST.md](PLAYTEST.md).
