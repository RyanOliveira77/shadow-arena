# Shadow Reborn — bugs, dificuldades e soluções

Status: confirmado resolvido = evidência de teste; mitigado/pendente = alteração de código sem confirmação; aberto = sem solução validada.

| ID | Problema | Estado |
|---|---|---|
| SR-001 | Compilação UE 5.8 e assinaturas antigas | Resolvido no build v0.2.4 |
| SR-002 | Rules.Zone falhava | Resolvido no build v0.2.4 |
| SR-003 | Tela verde no arqueiro, visual estranho no lutador | Mitigado; pendente |
| SR-004 | Zona aparentemente invertida e perda de HP relatada | Regra corrigida; pendente |
| SR-005 | Vigor e limitação da esquiva | Removidos no código; pendente |
| SR-006 | Esquiva deslizando, investida instantânea | Mitigado; pendente |
| SR-007 | Habilidades de área com filtro frontal | Corrigido no código v0.3.4; pendente |
| SR-008 | SDKs não-Windows inválidos e aviso de includes | Não bloquearam build Win64 confirmado |
| SR-009 | MCP sem conexão verificada | Aberto |
| SR-010 | Build/gameplay v0.3.x não confirmados | Aberto — prioridade |
| SR-011 | Ferramentas externas sem assets autorizados incluídos | Aberto |
| SR-012 | Catálogo esquelético depende de recursos e teste Editor | Aberto |
| SR-013 | Encaixes e blend dependem de configuração de assets/AnimBP | Aberto |
| SR-014 | Geração Blender e importação FBX do primeiro herói não executadas | Aberto |
| SR-015 | Busca de heróis por monstro a cada frame | Mitigado; benchmark pendente |
| SR-016 | Entradas inválidas no manifesto e CSV | Testes Python aprovados; Editor pendente |
| SR-017 | CI sem execução confirmada | Resolvido para v0.3.9 |
| SR-018 | RPC de inventário com índice desatualizado | Mitigado no código; LAN pendente |
| SR-019 | Direção de esquiva LAN baseada no input do servidor | Mitigado no código; LAN pendente |
| SR-020 | Bot repete consultas de chão/obstáculo por frame | Mitigado no código; benchmark pendente |
| SR-021 | Recuo à distância perde prioridade para ataque/aproximação | Mitigado no código; gameplay pendente |

| SR-022 | Limpeza por posição e loot de desconexão | Ordem de destruição corrigida no código; LAN pendente |
| SR-023 | Menu principal sem apresentação 3D e idle procedural | Mitigado; visual pendente |
| SR-024 | Saída de convidado não pronto não libera o início no listen server | Corrigido no código; LAN pendente |

## Registro inicial — 09/12/2026
### SR-001 — UE 5.8
InputKey atualizado para FInputKeyEventArgs, correção de const no GameMode e setters de replicação em atores. Proprietário confirmou compilação Win64 v0.2.4. Não extrapolar para versões posteriores.

### SR-002 — teste de zona
Falha inicial sem comparação exata registrada. Valores exatos nos extremos, tolerâncias de float e mensagens detalhadas (62e0677d2432703f4afae6825f6a5fe7453be749, 270f0af17c74b72f50256a5a4a0332db83904785). Log posterior confirmou quatro testes aprovados. Zona mudou para etapas posteriormente; retestar.

### SR-003/004 — visibilidade e zona
Relato: tela verde e HUD fora da zona, inimigo próximo; arqueiro afetado, lutador visual estranho, mago normal e cavaleiro aparentemente normal. Causa visual e da perda de vida não confirmadas. Fog desligada, limite baixo, HUD discreto, distância horizontal, borda segura, restauração imediata de ataque ao retornar (c222cb6625f38c44a4e8fd60fc47d42097be6a1b). v0.3.1 (2a40f0f902e3fde30a748eeabb3b65997fd4294a): proteção de câmera, validação de spawn e 256 blocos de piso. Testar todas as classes; se persistir, registrar imagem, classe, modo, posição, tempo/raio, HUD e Saved/Logs. Testar sem inimigos para distinguir dano ambiental e de combate.

### SR-005/006 — vigor e esquiva
v0.3.1 substituiu impulso por deslocamento gradual com colisão; v0.3.2 (a64d6c58519c8bc2a8c3b66f11c89f7a1afb5444) remove custos legados, barra e intervalo adicional de 2s. Testar repetição sem energia, esquivas consecutivas, ataques, guarda, corrida, obstáculos e LAN.

### SR-007 — áreas
v0.3.4 (d73080a14027662d748f338390263825432b8001): acertos radiais de Baluarte, Chute Giratório e Terremoto; filtro vertical, linha de visão, candidatos únicos; fórmulas de dano/crítico/defesa e combo interrompido por atordoamento. Testar inimigos à frente/atrás, fora de alcance, atrás de parede e múltiplos alvos. HitResolution ainda não executado.

### SR-008 — SDK
Win64 VALID, build anterior Succeeded. SDKs Mac/iOS/Android/Linux etc. não necessários ao alvo Windows. Aviso de ordem de includes UE5.6 não bloqueou o build. Não modificar toolchain só para suprimir aviso.

### SR-009 — MCP
Configuração opcional editor-only e guia em 1db8503f639175395b64e3f20782cb0d36b09034. Confirmar plugins, endereço loopback e handshake, não apenas porta. Ver UNREAL_MCP_SETUP.md.

### SR-010 — validação
Último build explicitamente confirmado: v0.2.4 com quatro testes. v0.3.4 exige oito testes; arte, combate, inventário, rede e mapa ampliado não validados. Executar script e registrar versão, commit, resultado e log.

## Modelo de novo registro
ID, data/versão, sintomas, reprodução, causa confirmada ou hipótese, correção/commit, evidência de teste, estado, próxima ação. Mover casos longos para docs/bugs/ e referenciar. Não incluir segredos ou dados pessoais.

### SR-011 — Conteúdo externo e licenças
ZIPs não contêm modelos/animações do jogo. Licença não comercial do extractor, MIT limitada ao fork do unpacker, sem licença de assets BDO. Solução: pipeline independente e staging local, apenas recursos autorizados; validação Editor pendente. HEAD verificado ainda v0.3.4; expansão v0.3.5 não publicada.

### SR-012 — Visual esquelético
A v0.3.5 possui caminho opcional de mesh e clipes; conteúdo real ausente. Não há evidência de regressão resolvida de câmera nem de melhora gráfica em runtime. Testar fallback e perfil completo, escala, skeleton incompatível, colisão, impactos e esquiva direcional consecutiva. Nove testes de regras previstos, não executados.

### SR-013 — sockets, materiais e blend
v0.3.6 adiciona campos e lógica cosmética, sem conteúdo real. Socket/offset inválido oculta acessório; slot inexistente gera aviso; instância incompatível usa Single Node. Um grafo AnimBP mal configurado pode produzir pose inválida e transições interrompidas podem apresentar salto. Desativar BlendAnimClass para diagnóstico. Nenhum novo bug reproduzido nem resolvido em execução; testar no Editor e LAN. Dez testes previstos.

### SR-014 — gerador do cavaleiro
Blender indisponível nesta sessão. Código do gerador v0.3.7 em d7916053e3e1678524796605f80172fb88f50894; não existem FBX gerados verificáveis. Riscos: orientação/escala FBX, pesos rígidos, penetração de placas, encaixe de armas, importação de clips e materiais. Testar no Blender 4.2 LTS e Unreal; se falhar, preservar a pasta parcial e registrar o traceback. Sem novos resultados confirmados; consultar KNIGHT_GENERATOR.md.

### SR-015 — custo da percepção PvE
Inspeção de código confirmou busca global de heróis em cada frame, inclusive mortos comuns. v0.3.8 limita busca ativa a aproximadamente 4/s, elimina buscas de mortos até respawn e preserva testes de visão no ataque. Servidor dedicado pula decoração sem colisão e debug de ataque. Resultado esperado, não medido; validar IA, respawn bloqueado, LAN e perfil CPU.

### SR-016 — manifesto e validação
Inspeção encontrou referência não hashable capaz de lançar TypeError, schema booleano aceito, nome CSV com espaços antes de fórmula e clipes opcionais não aceitos. v0.3.9 valida tipos/IDs, nomes, schema e clipes, adiciona cinco testes Python. Backend trata desconexão durante escrita e testa Host errado/registro de campos extras. Testes pendentes. Não é auditoria de segurança de produção.

### SR-017 — CI
Workflow Python publicado em 219859c7f303b06acb86250bd70e5fc52561aadc. Consulta de runs retornou zero; consulta da coleção de workflows não autorizada pela integração. Não inferir aprovação. Executar manualmente no GitHub se necessário. Nenhum build Unreal confirmado.

### SR-017 — confirmação posterior
Run 48431568180, job 148759262015, commit 0e1d5369b573c365b7176fe066174c4fa252a91d: 5 backend + 11 pipeline OK, sintaxe e manifesto aprovados em GitHub Actions. Não inclui testes Unreal.

### SR-018 — seleção de inventário em rede
Inspeção: RPC envia apenas índice; após descarte a lista desloca, podendo equipar/soltar outra peça com comando atrasado. v0.3.10 adiciona token por aquisição, verificado no servidor com índice e equipamento válido. Recoleta mantém atributos mas renova token. Teste InventoryIdentity prevê índice inválido, token incorreto, descarte e recoleta. Ainda não reproduzido nem testado em UE/LAN; não declarar regressão resolvida até validar.

### SR-019 — esquiva em rede
Inspeção: servidor lia GetLastMovementInputVector ao receber ação 10, potencialmente diferente do input local. v0.3.11 transmite direção normalizada, rejeita vetores inválidos e mantém cálculos de distância/tempo no servidor. Bloqueio conserva direção visual até fim; stun/morte zeram janela. Teste DodgeDirection escrito, não executado. Verificar com clientes LAN e obstáculos; não há reprodução comprovada nem teste runtime.

### SR-020/021 — movimento de bots
Inspeção confirmou até seis pares de consultas de chão/obstáculo por frame por bot em deslocamento; v0.3.12 conserva direção por 0,10–0,15s, reavalia ao decidir/destino mudar e mantém colisão da cápsula por frame. Pode haver reação mais lenta a obstáculos móveis; conferir em jogo e perfil CPU. Recuo de arqueiro/mago durante windup de herói próximo, preservando a zona, priorizado antes de atacar; não altera atributos/duração/recargas. Teste BotSteering cobre janela, destino, chegada e condição de recuo, não a navegação real. Sem benchmark ou UE executados. CI Python anterior v0.3.11: run 48435704609/job 148773811947, todos os passos aprovados.

### SR-022 — limpeza e desconexão
Limpeza antiga por coordenadas podia ignorar recursos deslocados ou apagar loot de outra origem dentro da arena. v0.3.13 rastreia atores de rodada e elimina por referência fraca; logout ativo solta itens, não concede kill; StopForMatchEnd zera esquiva. Verificar loot/monstros de três rodadas, desconexão do último humano e recursos manuais. Não confirmado em runtime.

### SR-023 — menu 3D
Menu principal ocultava a cena; preview lobby não atualizava rig procedural. v0.3.13 mostra cenário, pose idle e câmera animada; limpar palco e restaurar câmera ao sair. Verificar cobertura do HUD, composição 720p/1080p, transições, conta e classes. Risco de obstrução de câmera por cenário do mapa local; assets finais ausentes. Teste MenuPresentation só cobre parâmetros, não renderização. CI v0.3.12 aprovado (48437376660).

### SR-022 — ordem de destruição do peão
A revisão da v0.3.13 encontrou o drop em `Logout`, quando o controller pode já ter destruído o peão. A v0.3.14 chama a eliminação no servidor antes de `Super::PawnLeavingGame()` e mantém o fallback em `Logout`. A primeira eliminação zera a vida, impedindo um segundo drop. Validação no Unreal pendente. Reproduzir com um cliente LAN vivo carregando itens e verificar drop único, ausência de crédito de kill e limpeza na revanche.

### SR-024 — lobby após saída de convidado
No listen server, a checagem de início dependia de um comando de prontidão. Se o único convidado não pronto saísse, os jogadores restantes podiam ficar todos prontos sem iniciar a rodada. A v0.3.15 agenda `TryStartNetworkMatch` no tick seguinte ao logout para que o controller removido não entre na checagem. As regras existentes de mínimo de jogadores, prontidão, peões válidos e bloqueio de partida ativa continuam sendo aplicadas. Confirmar com três instâncias conforme PLAYTEST.md.


### v0.3.16 — respostas da confirmação
Cada tentativa usa um identificador próprio. O servidor verifica tentativa, prazo, presença e duplicidade antes de contar o aceite. O roster é verificado novamente antes do spawn. Regras cobertas pelo teste MatchConfirmation escrito nesta versão. Fluxo de rede e interface pendentes no Unreal.


### v0.3.17 — foco e alvos do menu
O HUD e o controller usam os mesmos retângulos para os cliques de início e seleção de classe. O controller controla o cursor em um único lugar para menu offline, confirmação LAN e inventário. Validação de DPI, foco e transição no Unreal pendente.

### Heróis modulares — geometria e pivôs
Validados em Blender 4.3.2 a reimportação dos 15 FBX, a presença de 18 ossos e os pesos normalizados em cada corpo. Os pivôs dos acessórios permanecem aproximados. As cenas editáveis restauram a posição original dos acessórios após exportar. Testar deformação em movimento e importação no Unreal antes de ativar o catálogo.

### Heróis modulares — locomoção
O GLB fonte não traz animações. Staging v2 reutiliza os ciclos procedurais de locomoção para os cinco esqueletos. Reimportação confirmou hierarquia, duração, movimento, fechamento de ciclo e ausência de translação da raiz. A deformação durante movimento e a aparência no Unreal permanecem pendentes.

### Heróis modulares — referência FBX
A reimportação de um clipe com a primeira pose animada ativa modificava os transforms de referência. O staging v3 usa um frame neutro anterior à faixa exportada. Verificados os 65 clipes contra a hierarquia e os transforms do corpo em Blender 4.3.2. Teste Unreal pendente.


### HUD — buscas de atores e círculo do minimapa
O HUD varria a lista de monstros duas vezes por frame durante o combate e recalculava seno e cosseno em cada segmento do minimapa. A v0.3.18 faz as buscas de baús e monstros em intervalos de 250 ms e reutiliza os pontos unitários do círculo. A HUD consulta vida, posição e abertura em tempo real; novos atores podem levar até 250 ms para aparecer no HUD. Os comandos de coleta, combate e os dados de zona continuam usando suas verificações de antes. Revisão estática concluída, medição de frame time pendente.


### Menu v0.3.19 — vitrine do Guardião
O modelo provisório pode ser substituído por um mesh separado e sem colisão apenas na tela inicial. O catálogo esquelético das classes continua sendo usado na seleção e em partida. Conferir fallback sem FBX, foco, atalhos, iluminação, orientação e limpeza do modelo ao avançar. Build e execução no Unreal pendentes.

### Heróis modulares — vínculo entre clipes e corpos
O importador de playtest verifica o conjunto de clipes antes de importar e associa cada sequência ao Skeleton do corpo correspondente. Gera perfis separados para Guardião e Duelista, com offsets iniciais pelos ossos das mãos. O plano validou os 80 assets do pacote. Importação, encaixes, materiais e funcionamento no runtime ainda exigem Unreal.


### Seleção de classe v0.3.20
A faixa horizontal usa os mesmos retângulos no HUD e no handler de clique. O teste OfflineMenuLayout confere separação do último cartão e do botão Iniciar. Revisão de foco, escala de texto e enquadramento no Unreal está pendente.


### Menu v0.3.21
A arte de menu e carregamento usa referências independentes. O menu usa a imagem exterior como fallback e o palco 3D quando nenhuma textura foi importada. A legibilidade do painel de habilidades e a troca de mapa precisam ser conferidas no Unreal.


### Guardião — interrupção e reinício
A recarga do Q acompanha o estado do combo. A Investida resolve colisão no servidor e limpa seu escudo ao parar. Carga, escudos, lentidão e provocação pertencem à rodada. Build e playtest ainda pendentes. Conferir colisão contra monstros de treino, interrupção e alvo atrás de parede.

### Build Win64 5.8 — playtest 53dfd47
O MSVC rejeitou dois ternários que misturavam TObjectPtr com ponteiro bruto e quatro declarações que ocultavam variáveis ou membros. A correção explicita .Get() nos dois ternários e renomeia as variáveis locais. A mensagem de ordem de includes é um aviso. Compilação da correção ainda pendente no PC.
