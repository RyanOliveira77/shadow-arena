# Menu e lobby — v0.1.1

Fluxo offline: Menu principal -> Lobby -> Confirmar classe e bots -> Partida -> Resultado -> Lobby. O estado atual reside no GameMode; o HUD Canvas exibe telas nativas de texto, sem assets externos. Entrada por teclado.

- Enter: abrir lobby ou confirmar partida.
- O: tela online informativa (indisponivel).
- H: controles.
- F1-F5: selecionar classe no lobby; a escolha nao dispara partida.
- Setas esquerda/direita: 0, 9, 19, 29 ou 39 bots. 0 representa treino solo na arena; demais representam ate 10, 20, 30 ou 40 competidores contando o jogador.
- Esc: voltar ao menu, ou pausar e pedir confirmacao de abandono na partida.
- Enter no abandono: retornar ao lobby; Esc cancela a pausa.
- Enter/T/Esc no resultado: retornar ao lobby com preferencias da ultima partida.

A recarga do nivel por OpenLevel preserva a classe e bots como opcoes de URL internas, validadas e limitadas. XP, loot, monstros, bau e zona recomecam ao iniciar a nova partida. A quantidade real de bots depende dos locais de spawn livres. Nenhum recurso de rede, matchmaking ou login foi implementado.

## Preparacao para rede (planejada, nao implementada)
Separar estado replicado da partida em GameState, selecao e progresso em PlayerState, comandos e validacao no servidor; GameMode permanece autoridade. Implementar sessoes LAN/privadas, fluxo de ready, admissao antes do inicio e sincronizacao da zona. Testar duas instancias antes de aumentar capacidade. A implementacao atual usa GetAuthGameMode no HUD e nos comandos locais e nao funciona como cliente remoto sem essa migracao.

Limites: interface de teclado, sem botoes clicaveis, arte final, opcoes graficas, audio, rede ou teste UE. Escape pode ser interceptado no PIE; usar Standalone Game para testar o menu de pausa.
