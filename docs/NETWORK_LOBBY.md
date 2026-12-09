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
