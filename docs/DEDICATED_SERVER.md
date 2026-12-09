# v0.2.1 — Base de servidor dedicado

Servidor independente do jogador anfitriao, ainda experimental. Uma instancia atende uma sala de 2 a 8 humanos, com bots ate a meta de 40 competidores. Opcoes de mapa na URL: MinHumans (2 a 8, padrao 2), Fill (0 apenas humanos, 10, 20, 30 ou 40; padrao 10), RematchDelay (5 a 60 segundos; padrao 15). Todos prontos iniciam. Ao terminar, o servidor retorna os participantes ao lobby automaticamente. Sem humanos, a rodada e limpa. Classes, meta e conexoes existentes sao preservadas no retorno. O HUD mostra o tipo de servidor e o tempo de retorno.

## Primeiro teste: Unreal Editor existente
1. Feche o editor e execute scripts/Validate-Windows.ps1. Nao avance se a compilacao falhar.
2. Abra o mapa Basic salvo no projeto (por exemplo /Game/Maps/PrototypeArena), com piso, PlayerStart e ShadowGameMode. Configure o Game Default Map e Server Default Map no editor.
3. Em Play Settings, selecione 2 jogadores, Play As Client (servidor dedicado PIE). Teste classes, pronto, inicio, combate, loot, bots, fim e retorno automatico. Nao confunda esse teste com um executavel de servidor distribuivel.
4. Teste a saida de todos durante uma rodada e a entrada de novos jogadores depois da limpeza. Repita tres rodadas. Teste offline e listen server separadamente.

## Executavel dedicado
A documentacao oficial da Epic exige um build da engine a partir do codigo-fonte para o fluxo de servidor dedicado (ou um installed build personalizado com suporte a Server). A instalacao comum do Launcher pode nao suportar TargetType.Server. Nao substitua a engine atual antes de validar o projeto. O target ShadowRebornServer.Target.cs foi adicionado, mas nao foi compilado.

Com uma UE 5.8 adequada e o projeto associado a ela, compile Development Server, Win64, e cozinhe o mesmo mapa e os assets do servidor e do cliente. Exemplo de comando de build com a engine adequada:
```powershell
& "$EngineRoot\Engine\Build\BatchFiles\Build.bat" ShadowRebornServer Win64 Development "-Project=D:\Jogos\ShadowReborn\ShadowReborn.uproject" -WaitMutex
```
Depois do build e cook bem-sucedidos, exemplo de inicializacao (ajuste o mapa e caminho do binario para a saida real):
```
ShadowRebornServer.exe /Game/Maps/PrototypeArena?MinHumans=2?Fill=10?RematchDelay=15 -port=7777 -log
```
Clientes de mesma versao: console ShadowJoin 127.0.0.1:7777 para teste no mesmo PC. O navegador LAN existente anuncia apenas listen servers. Nao exponha o servidor na internet: ainda nao ha autenticacao, criptografia, matchmaking, protecao anti-cheat completa, monitoramento ou servico de hospedagem.

Referencia: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine

Nenhum build ou teste PIE/dedicado foi executado remotamente. A v0.2.0 tambem continua aguardando validacao.
