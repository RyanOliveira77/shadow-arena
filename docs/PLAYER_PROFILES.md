# v0.2.2 — Perfis e banco de dados de desenvolvimento

## Perfil local
Abra em Standalone (fora do PIE integrado). No menu principal, abra o console e use:
```
ShadowProfileName Ryan
```
Apelidos: 3–20 caracteres ASCII, letras, numeros, hifen ou sublinhado. O perfil convidado armazena identificador local, apelido, partidas offline Battle Royale, vitorias, eliminacoes e melhor colocacao em Saved/SaveGames/ShadowGuest_v1.sav. Uma derrota conta ao morrer; uma vitoria conta ao vencer. Treino solo, abandono antes da derrota e LAN nao contam. Apenas um resultado por rodada. Dados invalidos/versao desconhecida nao sao sobrescritos automaticamente. A gravacao fica desabilitada no PIE e em multiplayer para evitar disputas entre instancias. Testar em Standalone real e evitar gravacao simultanea em varias instancias. O identificador local nao autentica o jogador. Estatisticas locais nao valem para ranking.

## Banco de desenvolvimento
Requer Python 3 com sqlite3 da biblioteca padrao:
```
python backend/init_db.py
```
Cria backend/data/shadow_dev.sqlite3 (ignorado no Git), com tabelas accounts, matches e match_results; view de estatisticas casuais; restricao de identidade unica, resultado unico por jogador/partida e no maximo um vencedor humano. Uma partida vencida por bot pode nao ter vencedor humano. Nenhum cadastro real, senha, token ou servico HTTP foi criado. O jogo nao grava neste banco. O inicializador recusa sobrescrever um banco nao vazio sem versao conhecida.

## Proxima etapa
Integrar provedor de identidade e verificacao de credenciais/tokens no backend; servidor de jogo autenticado deve enviar resultado final em transacao idempotente. Validar colocacoes e eliminacoes contra a partida, e separar partidas abortadas, casuais e ranqueadas. Nunca aceitar resultados ou identidade local como prova. Para producao, adotar HTTPS, gestao de segredos, controle de acesso, backups, migracoes e banco adequado ao volume. Nao publicar endpoints/portas antes de implementar e testar esses controles.

## Validacao pendente
Executar scripts/Validate-Windows.ps1; conferir compilacao e regressao. Fora do PIE, mudar apelido, perder/vencer rodada offline, reiniciar e conferir estatisticas. Testar abandono e evitar contagem duplicada; validar arquivo invalido sem sobrescrita. Inicializar banco local duas vezes e conferir esquema/constraints. Nenhuma compilacao Unreal ou inicializacao do banco foi executada nesta etapa.
