# Playtest — 0.1.3

## Requisitos
- Unreal Engine 5.8 (versao instalada pelo desenvolvedor).
- Visual Studio com workload Desenvolvimento de jogos com C++, ferramentas MSVC x64/x86 e Windows SDK compativeis com a engine.
- Git e Git LFS. O erro "No available Windows SDKs found" exige instalar o SDK antes de compilar.

## Windows
1. Se ainda nao clonou: git lfs install; git clone https://github.com/RyanOliveira77/shadow-arena.git
2. Se ja clonou, dentro da pasta do repo execute git status e git pull --ff-only. Se houver alteracoes locais conflitantes, preserve-as e resolva antes de atualizar.
3. Abra ShadowReborn.uproject e aceite compilar os modulos. Se falhar, consulte a mensagem e o log do UnrealBuildTool. Se necessario, gere arquivos de projeto e compile ShadowRebornEditor em Development Editor / Win64.
4. No Editor, File > New Level > Basic. Salve em Content/Maps/PrototypeArena. Selecione esse mapa em Project Settings > Maps & Modes como Editor Startup Map e Game Default Map.
5. Confirme Player Start acima do piso e GameMode Override como None ou ShadowGameMode. Pressione Play e escolha a classe com F1-F5. Por padrao, ShadowGameMode gera a arena procedural e desloca o heroi para ela. 25 pontos candidatos de inimigos sao processados ao iniciar. Para testar apenas o cenario simples, desative bGenerateMedievalArena em uma subclasse do GameMode; nesse caso, volta o alvo de treino original.
6. Clique dentro da janela do jogo.

## Controles e valores iniciais

| Entrada | Acao | Custo de vigor | Dano | Recarga |
|---|---|---:|---:|---:|
| WASD | Movimento | 0 | - | - |
| Mouse | Camera | 0 | - | - |
| Espaco | Salto | 0 | - | - |
| Shift esquerdo | Corrida | 10/s | - | - |
| Mouse esquerdo | Combo de 3 golpes | 8 por golpe | 24/30/42 | - |
| Mouse direito | Guarda frontal | 5/s + metade do dano bruto bloqueado | - | - |
| Alt esquerdo | Esquiva direcional | 24 | - | - |
| Q | Corte amplo | 16 | 44 | 4s |
| E | Estocada | 20 | 55 | 6s |
| F | Golpe de escudo | 14 | 36 | 5s |
| R | Ruptura | 30 | 80 | 12s |
| T | Reiniciar vida apos derrota | - | - | - |

Valores originais abaixo descrevem a versao anterior de combate; a partir de v0.0.9 os atributos e habilidades dependem da classe (docs/CLASSES.md e ShadowClassData.cpp). Vigor maximo: 100. Vigor regenera 20/s apos 0,65s sem gasto. Guarda frontal reduz dano em 80% quando ha vigor suficiente. Esquiva tem janela inicial de 0,28s sem dano. Clique novamente na segunda metade de cada um dos dois primeiros golpes para enfileirar o proximo. Valores provisórios.

## Criterios de aceite
- [ ] Compilacao limpa com UE 5.8.
- [ ] Personagem, camera, movimento, salto e corrida.
- [ ] HUD de vida/vigor e quatro recargas visiveis.
- [ ] Alvo aparece e recebe dano dentro do alcance; paredes bloqueiam ataque.
- [ ] Combo segue 24/30/42 quando encadeado.
- [ ] Cada habilidade aplica dano e respeita custo/recarga.
- [ ] Inimigo persegue a 240 cm/s em terreno aberto, anuncia ataque por 0,65s e causa 16 de dano se o jogador permanecer ao alcance; guarda frontal reduz e esquiva evita dano.
- [ ] Inimigo ressurge na origem apos 3s se houver espaco; jogador pode reiniciar com T apos derrota.
- [ ] Vigor nao fica negativo e recupera quando sem gastos.
- [ ] Registrar FPS, bugs e sensacao de combate.

Formas geometricas articuladas, poses procedurais e HUD simples. IA de perseguicao direta com teste de piso e colisao, sem NavMesh; nao contorna obstaculos complexos. Golpes de 36 ou mais de dano interrompem a preparacao inimiga. Ainda sem modelos finais, captura de movimento, multiplayer ou mapa binario. A arena e gerada em runtime. Nenhuma compilacao ou execucao foi realizada neste ambiente.

## Novos testes v0.0.3
- [ ] Verificar poses de corrida, salto, guarda, esquiva, quatro habilidades, combo, impacto e derrota.
- [ ] Verificar que o inimigo se aproxima, para antes do golpe, mostra aviso no HUD e nao gira para acompanhar o jogador durante a preparacao.
- [ ] Sair do alcance durante o aviso e confirmar que o ataque erra.
- [ ] Interromper a preparacao com Q, E, F, R ou terceiro golpe do combo.
- [ ] Confirmar que paredes e bordas bloqueiam perseguicao e que o inimigo retorna a origem.

## Novos testes v0.0.4
- [ ] Confirmar que o heroi inicia no Patio das Cinzas, em cima do piso.
- [ ] Visitar os cinco distritos e conferir nome e orientacao no minimapa.
- [ ] Confirmar colisao de muralhas, troncos e casas; caminhos sem degraus nos acessos.
- [ ] Confirmar os 25 pontos candidatos de spawn e retorno dos inimigos.
- [ ] Medir FPS e verificar iluminacao e nevoa em DX11.
- [ ] Validar que materiais recebem cores; caso o material basico nao exponha Color, criar materiais licenciados proprios.

## Testes da zona v0.0.5
- [ ] Confirmar que o circulo inicial cobre a arena e termina com raio de 5 m aos 600 s.
- [ ] Confirmar dano de 100% dentro da zona quando nao houver debuff ativo.
- [ ] Fora da zona, conferir multiplicador de 0.84 aos 120 s, 0.60 aos 300 s, 0.20 aos 600 s e apos esse tempo.
- [ ] Nenhuma perda de vida apenas por estar fora da zona.
- [ ] Cruzar a borda e confirmar que o dano reduzido permanece por 15 s antes de voltar a 100%.
- [ ] Ataque de 80 de dano bruto, fora aos 600 s, deve aplicar 16 antes de defesa.
- [ ] Conferir minimapa, contador e aviso; a borda nao bloqueia movimento.
- [ ] Confirmar que monstros de treino continuam causando dano normal.
- [ ] Confirmar que a zona usa tempo da partida, nao tempo individual fora.

## Testes do debuff persistente
- [ ] Aos 600 s, sair da nevoa com 20%: apos 10 s ainda causar 20%; apos 15 s causar 100%.
- [ ] Aos 300 s, sair com 60%: manter o valor da saida por 15 s mesmo com o relogio da partida avancando.
- [ ] Reentrar durante o debuff: atualizar intensidade pelo tempo geral e cancelar a contagem; sair novamente e iniciar novos 15 s sem empilhar penalidades.
- [ ] Conferir contador e dano efetivo no HUD; o valor de um ataque de 80 aos 600 s deve ser 16 durante o debuff e 80 apos expirar, antes da defesa.
- [ ] Nao perder vida por causa da nevoa nem do debuff residual.
- [ ] Verificar que alterar FogDebuffDuration para zero recupera imediatamente o dano normal ao retornar.

## Testes de loot v0.0.6
- [ ] Derrotar um monstro e confirmar um item no local da morte, com validade de 90 s.
- [ ] Aproximar-se a menos de 250 cm e pressionar G. Equipamentos superiores substituem os anteriores; inferiores ficam no chao. Sem coleta atraves de parede.
- [ ] Espada lendaria: golpe de 80 vira 140; fora da zona aos 10 min ou sob debuff equivalente, vira 28 antes da defesa.
- [ ] Armadura lendaria: golpe recebido de 16 vira 11,2; guarda frontal reduz adicionalmente, quando aplicavel.
- [ ] Coletar ate tres pocoes. Tecla 1 cura 35 HP, limitada a 100, com recarga de 8 s; nao consumir em vida cheia, morto ou em acao bloqueada.
- [ ] Confirmar HUD, cor de raridade, recarga e aviso de coleta.
- [ ] Reinicio de treino por T remove equipamentos e pocoes; nova partida comeca sem bonus.

## Testes do bau lendario
- [ ] Em partida nova, confirmar um bau em um ponto livre e sem marcador de localizacao.
- [ ] Abrir com G a ate 2,5 m; conferir um unico item de tier 5, espada ou armadura, nunca pocao.
- [ ] Repetir G e confirmar que nao gera outra recompensa; coletar o item pelo sistema normal.
- [ ] Tentar abrir de longe, atraves de parede, morto ou durante ataque; nao deve abrir.
- [ ] Conferir tampa aberta, luz apagada e HUD; reiniciar personagem com T nao recria o bau.
- [ ] Iniciar nova partida e confirmar novo sorteio, podendo repetir o local anterior por acaso.

## Testes do mapa expandido
- [ ] Conferir 480 x 480 m de piso, muralhas sem lacunas e separacao do nivel inicial.
- [ ] Percorrer cinco distritos e oito postos; verificar acesso, colisao e FPS.
- [ ] Conferir distribuicao dos 25 pontos candidatos de monstros e descarte de pontos obstruidos.
- [ ] Conferir sorteio do unico bau entre os 16 candidatos, sem alterar regra de abertura unica.
- [ ] Minimap alinhado a posicao real e circulo: 340 m inicial, 5 m aos 600 s. Dano fora continua em 20% ao fim, sem perda de HP, com debuff de 15 s ao retornar.

## Testes PvE v0.0.8
- [ ] Conferir candidatos: 17 comuns, 6 elites, 2 chefes; pontos obstruidos podem ser descartados.
- [ ] Conferir vida maxima 180/360/900 e dano base 16/24/32.
- [ ] A cada terceiro ataque, elite e chefe anunciam ataque em area, com alcance 1,55x e dano 1,6x; comum nao tem esse ataque.
- [ ] Conferir que ataques pesados de chefe nao sao interrompidos; dano e alcance testados antes da defesa.
- [ ] Confirmar que comuns da arena ressurgem apos 60 s se espaco livre; elites e chefes nao ressurgem. Treino simples continua com 3 s.
- [ ] Conferir loot de elite >= raro e dois itens de chefe >= epico, e HUD de nome, HP e marcador.
- [ ] Verificar que bau unico, debuff de 15 s e reducao de dano da nevoa continuam funcionando.

## Testes de classes v0.0.9
- [ ] Confirmar tela de escolha e F1-F5; mapa, monstros, bau e relogio iniciam apos escolha. Segunda escolha nao altera classe.
- [ ] Validar HP, velocidade, guarda, esquiva, regeneracao e quatro habilidades por classe conforme ShadowClassData.cpp.
- [ ] Testar passivas: cavaleiro reduz 15% do dano, lutador regenera 28 vigor/s, assassino +30% pelas costas, mago +15% habilidades, arqueiro +20% a partir de 8 m.
- [ ] Confirmar mira em longo alcance, paredes bloqueando traces e habilidades de alvo unico versus sweep largo.
- [ ] Testar stun, slow, resistencia de elite e imunidade de chefe. Repetir stun antes da janela de imunidade acabar.
- [ ] Conferir poções limitadas ao HP maximo de cada classe e debuff de nevoa combinado com passiva e equipamento.
- [ ] Conferir que T reinicia treino sem trocar classe. Nenhum teste realizado na engine ainda.

## Testes de progressao v0.0.10
- [ ] Comecar nivel 1, Q/E/F rank 1, R bloqueado e zero XP/pontos.
- [ ] Matar um comum: 60 XP, nivel 2, um ponto. Elite: 180 XP; chefe: 400 XP; apenas golpe fatal concede XP, sem duplicacao por morte.
- [ ] Verificar sobra de XP e varios niveis em uma recompensa; teto de nivel 10, 1620 XP acumulados.
- [ ] Teclas 2/3/4/5 melhoram Q/E/F/R. Rank maximo 3; Q/E/F rank 2 no nivel 2, rank 3 no nivel 5; R ranks 1/2/3 nos niveis 4/7/10.
- [ ] Validar que R bloqueado nao gasta vigor nem inicia cooldown, e que melhoria custa um ponto sem reiniciar recarga atual.
- [ ] Conferir HP +5% base por nivel, ataque basico +3% base por nivel; habilidade +10% dano e -5% recarga por rank adicional. Controle e custos inalterados.
- [ ] Confirmar multiplicador da nevoa aplicado depois de rank/arma/passiva e debuff residual de 15 s.
- [ ] T apos derrota no treino reinicia progressao sem trocar classe ou ressurgir bau/chefes. Nova partida reinicia tudo.

## Testes Battle Royale offline v0.1.0
- [ ] Escolher classe: ate 19 bots com classes sorteadas, nascem em pontos livres; HUD conta total real.
- [ ] Conferir bots andando, atacando, evoluindo, coletando loot, usando pocoes e disputando bau; todos sujeitos a nevoa e debuff.
- [ ] Confirmar PvE mirando competidores proximos e ataque pesado multi-alvo.
- [ ] Confirmar eliminacao definitiva, 200 XP ao autor de eliminacao PvP, loot dos itens carregados, sem duplicacao e T desabilitado durante partida ativa.
- [ ] Jogador eliminado entra em espectador automatico, muda de alvo quando necessario; ultimo vivo encerra partida; dano e acoes param.
- [ ] T no resultado abre nova partida com selecao e reinicio da zona, loot, bau e progressao.
- [ ] Observar bots presos em geometria e comportamento no circulo final; ajustar NavMesh e taticas conforme testes. Medir FPS e duracao em partidas completas.

## Testes do menu e lobby v0.1.1
- [ ] Ao abrir o nivel, menu principal; Enter abre lobby, O mostra estado online indisponivel, H mostra controles, Esc volta.
- [ ] No lobby, F1-F5 muda somente a classe pre-selecionada; conferir passiva e habilidades. Setas percorrem 0/9/19/29/39 bots.
- [ ] A partida comeca somente com Enter. Confirmar relogio da zona, classe fixa e quantidade real de competidores; zero bots permite treino.
- [ ] Esc durante partida abre confirmacao e pausa; Esc novamente retoma; Enter abandona e recarrega lobby.
- [ ] Apos resultado, Enter, T ou Esc retorna ao lobby, preservando classe e quantidade de bots selecionadas; iniciar novamente reinicia XP, loot, bau e zona.
- [ ] Confirmar que controles de menu nao alteram classe nem quantidade de bots durante combate. Online nao tenta conectar.
- [ ] Conferir texto, input e pausa em build Windows e no editor (Escape pode ser interceptado pelo PIE; testar em Standalone Game).

## Testes v0.1.3
- [ ] Compilar UE 5.8 com V7; conferir correcao PartMesh.
- [ ] Iniciar treino solo na arena. Conferir contagem real de baus fechados (meta 24 comuns, 8 raros, 1 lendario; pontos bloqueados sao descartados). Conferir comuns nas proximidades do patio.
- [ ] Aproximar dos baus; confirmar marcadores no minimapa em ate 35 m, prompt G em ate 2,5 m, uma recompensa por bau e nenhuma reabertura. G novamente coleta equipamento/pocao se util.
- [ ] Conferir raridade: comum pocao 25%, senao equipamento comum 70%/incomum 30%; raro equipamento raro 80%/epico 20%; lendario equipamento lendario 100%. Nenhum outro bau lendario gerado.
- [ ] Confirmar bots disputando os tres tipos de bau e contagem diminuindo ao abrir.
- [ ] Inspecionar ShadowGameState no World Outliner durante a partida; Snapshot deve refletir zona, fase, contagens e vencedor. Confirmar congelamento do resultado.
- [ ] Ainda nao testar conexao remota: nao existe fluxo LAN/online funcional nem replicacao de combate.

## v0.2.0 — Validacao Windows
Fechar UnrealEditor; na raiz do repositorio executar `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Validate-Windows.ps1`. O script compila o editor Win64, executa o grupo ShadowReborn.Rules em modo sem renderizacao e exige relatorio com pelo menos quatro testes bem-sucedidos. Logs em Saved/Validation/<data-hora>/. Para compilar sem rodar testes usar -SkipTests. Para engine em outro diretorio usar -EngineRoot. Nenhum teste foi executado no ambiente de desenvolvimento remoto.
Depois do sucesso, abrir o projeto, testar offline com 9 bots, checar os tres tipos de bau e o circulo. Testar duas instancias Standalone com mesmo mapa, meta 10, sala aberta e protegida, combate, disputa de loot, vencedor, revanche e desconexao. Repetir tres partidas e aumentar carga gradualmente. Se houver erro de build ou teste, enviar o primeiro erro do log completo. Sem aprovacao integrada, nao considerar o jogo estavel nem pronto para internet.

## v0.2.4 — Ajuste visual experimental
- Compilacao Win64 e quatro testes de regras aprovados no PC do jogador antes deste ajuste.
- Terreno em tons terrosos, detalhes decorativos sem colisao, variacao de folhagem, nevoa atmosferica reduzida, luz mais neutra e camera elevada. Mantidos DX11, Nanite/Lumen desativados; TAA e motion blur desativado.
- O relato de tela verde ainda nao tem captura ou diagnostico conclusivo. Testar novamente no Standalone com viewport Lit; se persistir, identificar se o verde aparece no menu, no mundo 3D ou tambem no editor, e capturar a tela. Nao alterar a mecanica da zona Battle Royale. Compilar e repetir os testes apos este ajuste.

## v0.3.1 — Visibilidade e animacao procedural
- Relato: arqueiro com tela verde, lutador com mapa estranho, mago normal, cavaleiro aparentemente normal. Causa ainda nao reproduzida. Camera reseta ao entrar na arena; capsulas de competidores/monstros ignoram somente ECC_Camera; protecao OwnerNoSee para modelo local quando camera retrai. Colisao de combate preservada. Spawn offline valida piso e capsula e registra classe/posicao/raio no log. Piso grande dividido em 16x16 blocos. Fog continua desligada.
- Esquiva usa deslocamento suave com sweep e verificacao do piso, sem LaunchCharacter; distancia e pose por classe, mesmo cooldown de 2s. Investida E de cavaleiro/assassino e pequenos passos de combo avancam durante a preparacao, bloqueados por obstaculo. Ataques com preparacao, impacto e recuperacao por classe. Braseiros pulsantes e vegetacao mais detalhada. Sem animacoes esqueleto ou texturas externas.
- Validar Win64, todas as 5 classes em Standalone, camera em parede/arvore, esquema de spawn, ataque basico Q/E/F/R, esquiva direcional, colisao, vida/ataque da zona e LAN. Se persistir tela verde, capturar imagem e log da classe e informar se HUD aparece. Nao compilado nem executado nesta atualizacao.

## Regressão LAN — loot ao desconectar

1. Em uma partida LAN ativa, colete itens no cliente que entrou na sala. Registre o inventário e a posição dele no servidor.
2. Desconecte esse cliente enquanto estiver vivo. No host, recolha os itens e compare quantidade e atributos. Confira que caiu uma única cópia de cada item e que o host não ganhou uma eliminação.
3. Repita com dois competidores vivos para verificar a vitória do jogador que ficou. Teste também a saída antes da partida e depois de morrer. Nesses casos, a saída não deve criar loot adicional.
4. Deixe itens da desconexão no mapa e volte ao lobby após a vitória. Inicie a revanche e confirme que os itens antigos sumiram. Repita em três rodadas.

## Regressão LAN — saída no lobby

1. Abra uma sala LAN com três instâncias Standalone. Marque o host e o primeiro convidado como prontos. Mantenha o segundo convidado sem marcar pronto.
2. Saia com o segundo convidado. A confirmação deve abrir para os dois restantes sem novo comando de prontidão. A partida começa após os dois aceitarem. Repita no lobby aberto após a revanche.
3. Em outra sala, deixe um dos dois jogadores restantes sem marcar pronto e repita a saída do terceiro. A partida deve continuar no lobby até todos os restantes estarem prontos.
4. Com duas instâncias, deixe o host pronto e desconecte o convidado. O host sozinho deve permanecer no lobby.


## Confirmação de partida em LAN e dedicado

1. Coloque três jogadores no lobby. Marque todos como prontos. A janela deve aparecer nas três telas, com 15 segundos e contador 0/3. Aceite com o mouse em uma instância e Enter em outra. A arena só deve abrir quando o terceiro aceitar.
2. Monte outra rodada. Após um aceite, recuse em outro cliente com Esc. Confira retorno ao lobby, aviso de recusa, todos desmarcados e classes preservadas. Repita deixando o tempo expirar e depois desconectando um convidado.
3. Durante a janela, tente trocar classe, mexer na quantidade de bots e entrar de uma quarta instância. Confira que a composição não muda. Em um teste com latência, envie uma resposta no fim do prazo e abra outra confirmação. A resposta anterior não deve contar para a nova.
4. Repita no dedicado e após uma revanche. Confira cliques, teclado, contagem sincronizada, restauração do cursor e controle da câmera. Abra uma partida offline e verifique o fluxo anterior.


## Mouse no menu offline

Em 720p e 1080p, passe o mouse nas quatro opções iniciais, clique em Jogar offline e selecione cada classe. Confira seleção, prévia, botões Iniciar e Voltar e resposta aos atalhos. Abra Conta, Controles e Multiplayer LAN, volte com Esc e confira o retorno do cursor. Inicie a arena, mova a câmera, abra e feche o inventário e repita no lobby. Confira que a janela de aceite LAN ainda aceita cliques e restaura a câmera.


## HUD e minimapa v0.3.18

Quando houver uma sessão de testes no PC, conferir em offline e LAN o anel da zona, o inimigo próximo, baús fechados e posições dos monstros. Conferir spawn, morte, destruição e revanche. A descoberta de novos atores pode atrasar até um intervalo de 250 ms; as posições e o estado dos atores conhecidos devem acompanhar o jogo. Medir frame time do HUD e FPS na mesma cena e resolução antes e depois.


## Menu inicial v0.3.19

Conferir em 720p e 1080p ações principais, botões secundários, atalhos e retorno dos submenus. Abrir com e sem o mesh de vitrine. Confirmar que ele aparece apenas no menu inicial e que não fica sobreposto à seleção de classe ou na partida.


## Seleção horizontal v0.3.20

Em 720p e 1080p, selecionar os cinco cartões com o mouse e via F1–F5. Conferir texto da faixa e habilidades, modelo central, Iniciar e Voltar. Verificar contraste em hover e cursor/câmera depois de entrar na arena.

Importar T_SR_Observatorio e abrir Standalone. Confirmar arte no menu, fallback sem textura, carregamento visível em troca de mapa demorada e fechamento ao completar.
