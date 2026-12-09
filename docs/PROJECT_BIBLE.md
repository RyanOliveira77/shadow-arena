# Shadow Reborn — documento mestre de design e arquitetura
Referência: v0.3.2, código b72490c72f75dafdbf584787e6d83b77bd745964 (09/12/2026). Consolida regras vigentes. Documentos antigos são históricos. Estado de testes em PROJECT_STATUS.md.

## Identidade e decisões permanentes
Jogo independente de ação medieval em terceira pessoa, Battle Royale PvPvE, inspirado na experiência de Shadow Arena, sem afiliação com Pearl Abyss. Recursos originais ou licenciados. Exclusivo PC Windows 64 bits, teclado/mouse. UE 5.8 C++, input clássico, DX11, sem Lumen/Nanite/virtual shadows/motion blur/fog; TAA. PC de referência Ryzen 5 4500, RX 550 4 GB, RAM 16 GB. Priorizar jogabilidade/visibilidade e desempenho. Sem vigor, stamina ou energia para ataque, defesa, corrida e esquiva. Sem cooldown extra de esquiva; espera apenas o movimento terminar, sujeito a estado de combate/chão. Habilidades têm recargas. Nunca retirar HP pela zona; não usar sobreposição verde que impeça ver. Nível 20 por partida, inventário com atributos variáveis, mapa ~8 km², fechamento por etapas de 5 min. Não mudar essas regras sem autorização.

## Loop e modos
Menu -> lobby -> classe/bots -> explorar, PvE, loot, evolução, PvP -> último sobrevivente -> resultado/retorno. Offline 0/9/19/29/39 bots (19 padrão; 0 treino), até 40 competidores conforme spawn livre. LAN 2–8 humanos prontos, metas 0 (só humanos)/10/20/30/40 (10 padrão). Revanche pelo anfitrião, dedicado retorna automaticamente. Eliminação definitiva e espectador. Sem multiplayer público validado.

## Classes e combate
Combo de 3 básicos, guarda frontal, salto, corrida, esquivas por classe. Ataques por traces/sweeps, alcance e linha de visão; projéteis visuais completos pendentes. Preparação/impacto/recuperação procedurais. Investida E cavaleiro/assassino e passo de básicos usam movimento gradual com colisão. Esquivas verificam piso e obstáculo; invulnerabilidade apenas 20–75% da animação, decisão inicial de balanceamento para evitar imunidade contínua.
| Classe | HP inicial | Básicos | Passiva | Esquiva |
|---|---:|---|---|---|
| Cavaleiro | 150 | 20/25/32 | 15% redução de dano | rolamento 0,48s, 2,60m |
| Lutador | 120 | 25/30/38 | +10% básico | rolamento 0,38s, 2,85m |
| Assassino | 85 | 29/34/44 | +30% costas | avanço 0,30s, 3,40m |
| Mago | 80 | 19/21/26 | +15% habilidade | recuo/lateral 0,30s, 2,40m |
| Arqueiro | 90 | 23/25/32 | +20% a partir de 8m | recuo/lateral 0,30s, 2,40m |

| Classe | Q (dano/recarga s) | E | F | R |
|---|---|---|---|---|
| Cavaleiro | Corte guardião 38/5 | Investida 42/7 | Escudo atordoante 28/7 | Baluarte 65/15 |
| Lutador | Punho ascendente 40/5 | Chute giratório 48/7 | Impacto 32/8 | Terremoto 78/16 |
| Assassino | Corte rápido 50/4 | Perfuração 65/7 | Tendão cortado 38/8 | Execução 115/18 |
| Mago | Rajada arcana 52/5 | Gelo 42/8 | Prisão arcana 30/10 | Tempestade 95/19 |
| Arqueiro | Flecha perfurante 57/5 | Tiro de dispersão 43/7 | Flecha de lentidão 34/8 | Salva de flechas 85/17 |
Valores iniciais, não balanceamento final; tabela ShadowClassData é fonte de detalhes de alcance, tempos e controle.

## Progressão
Níveis 1–20: XP próximo = 60+12*(nível−1); total 3.192 XP. Comum/elite/chefe 60/180/400 XP, eliminação de competidor 200 XP. Vida base +5% por nível e dano básico/habilidade +3% por nível, linear: nível 20 +95% HP e +57% dano. HP máximo inclui equipamentos; nível aumenta vida atual pela diferença, troca de item não cura. Um ponto por nível. Q/E/F rank 1 inicial e desbloqueios 2/5/10/15; R ranks nos níveis 4/7/10/15/20; máximo rank 5. +10% dano e −5% recarga base por rank adicional. Reinicia a cada rodada; conta não concede poder.

## Equipamentos e PvE
Cinco tiers comum/incomum/raro/épico/lendário. Mochila 8 itens, uma arma e uma armadura equipadas; primeiro do tipo equipa automaticamente, demais selecionáveis. Poções separadas, máximo 3, cura 35, recarga 8s. Atributos aleatórios: ataque percentual, chance e bônus de dano crítico, armadura numérica, redução e HP adicional; armas tendem a ataque/crítico, armaduras a resistência/HP, secundário variável. Crítico base 5%, multiplicador 1,5+bônus, chance máximo 60%. Proteção = 1−(100/(100+armadura))*(1−redução), limitada 65% antes de guarda/passiva. Itens descartados/morte preservam atributos; bots escolhem por pontuação. Autoridade sorteia/valida, inventário replica ao dono. Mouse e teclado; não pausa, arrastar ainda pendente.
Metas de baús 80 comuns/24 raros/1 lendário; número real depende de colisão. Comum 25% poção, senão 70% comum/30% incomum; raro 80% raro/20% épico; lendário equipamento lendário. Uma abertura. PvE comum/elite/chefe, avisos de ataque e respawn limitado de comuns. IA direta sem NavMesh.

## Arena e zona
Vale das Cinzas: quadrado 2.828 × 2.828 m = 7,997584 km², centro fixo, 256 blocos de piso, muralhas, pátio/fortaleza/vila/bosque/campos e 24 núcleos adicionais, estradas, cobertura, 25+72 candidatos de PvE. Minimap e HUD. Raio e penalidade permanecem fixos entre etapas:
| Minuto | Raio m | Ataque fora |
|---:|---:|---:|
| 0 | 2000 | 100% |
| 5 | 1300 | 84% |
| 10 | 750 | 68% |
| 15 | 300 | 52% |
| 20 | 80 | 36% |
| 25+ | 5 | 20% |
Distância horizontal do centro; borda segura, atacante dentro 100%, retorno restaura imediatamente. Sem HP pela zona. Inimigos ainda causam dano de combate. Limite dourado baixo, aviso HUD, fog desativada. Densidade/desempenho não validados.

## Visual
Modelos 3D primitivos articulados, materiais coloridos, capuz/capa, armas distintas e prévia offline de classe. Não são modelos esqueléticos, texturas PBR nem animações profissionais. Poses procedurais, braseiros pulsantes, vegetação e tons terrosos. Câmera protege contra aproximação do modelo, reset no spawn, validação piso/cápsula. Tela verde ainda não reproduzida nem confirmada resolvida. Não há FPS medido da versão atual.

## Controles
WASD movimento, mouse câmera, Espaço salto, Shift esquerdo corrida, LMB básico, RMB guarda, Alt esquerdo esquiva, Q/E/F/R habilidades, 2/3/4/5 evoluir, G coletar/abrir, 1 poção, I inventário (clique esquerdo seleciona/direito equipa, setas/Enter/X/Esc e botões), F1–F5 classe, Enter confirma, T treino/retorno após resultado, Esc volta/saída, O multiplayer, H controles, F8 conta. LAN H/P/R criar/criar código/buscar, setas/Enter entrar. F8 F1 login, F2 cadastro, Tab campo, F3 atualizar, F4 logout.

## Arquitetura
| Arquivos | Responsabilidade |
|---|---|
| ShadowHero.* | combate, movimento, câmera, progressão, inventário, modelos |
| ShadowClassData.* / ShadowProgression.h | balanceamento e regras |
| ShadowBot.cpp / ShadowTrainingTarget.* | bots e monstros |
| ShadowArena.* | geração, zona, luz, spawns |
| ShadowGameMode.* / ShadowGameState.* | autoridade, ciclo, snapshot replicado |
| ShadowPlayerController.* / ShadowPlayerState.* | entrada, LAN, lobby, inventário |
| ShadowHUD.* / ShadowInventoryLayout.h | interface Canvas |
| ShadowLoot.* / ShadowLegendaryChest.* | equipamentos, atributos, baús |
| ShadowGameInstance.* / ShadowLocalProfile.* | sessão HTTP e perfil local |
| Tests/ShadowRulesTests.cpp | testes |
| backend/ | Python stdlib/SQLite, migrações e autenticação |
| Config/ / scripts/Validate-Windows.ps1 | configuração e validação |

## Rede, conta e segurança
LAN IP porta padrão 7777, descoberta UDP 7778 listen server, código de sala opcional (não segurança real). Servidor dedicado experimental: mínimo 2–8 humanos, meta até 40, retorno 15s padrão (5–60); exige engine compatível Server e mapa cozinhado. Não expor internet. Perfil SaveGame offline registra partidas/vitórias/eliminações/melhor colocação, separado de conta. API loopback 127.0.0.1:8765, GET /health, POST /v1/register e /v1/login, GET /v1/me, POST /v1/logout. Scrypt, tokens armazenados por hash, 12h, limite global tentativas. F8 cliente HTTP local, token em memória. SQLite contas/partidas/resultados; jogo ainda não envia resultados nem autentica entrada. Sem TLS/matchmaking/ranking real. Usar credenciais descartáveis; nunca publicar porta ou dados pessoais.

## Próximos passos
v0.3.3 feedback de impactos, dano e crítico; depois balanceamento/habilidades, arte e áudio, IA/navegação, UI PC completa e desempenho, teste LAN/dedicado, autenticação de entrada e resultados autoritativos, matchmaking/ranking e pacote Windows. Ver PROJECT_STATUS.md. Planos não significam implementação.

## Atualização v0.3.3 — feedback visual
Números flutuantes de dano efetivamente aplicado após mitigação, branco para ataque, dourado CRIT para crítico e vermelho para dano recebido; faíscas de impacto e traços de ataque à distância em cores por classe, desenhados no Canvas. Feedback cosmético do servidor ao cliente dono via RPC não confiável (perda não altera dano). Até 32 eventos, 0,9 s por número, efeito 0,18 s; não cobre a tela nem usa Niagara. Sem alterar dano, custos, zona, níveis ou recargas. Não são projéteis físicos, partículas 3D ou arte final, não há efeitos para espectadores/bots sem controlador local. Validação pendente. Sete testes obrigatórios.

## v0.3.4 — resolução de acertos
Baluarte, Chute Giratório e Terremoto passam a acertar em círculo ao redor do atacante (alcance existente e tolerância vertical de 150 cm), inclusive atrás, com verificação de linha de visão. Outros ataques mantêm direção. Alvos únicos ordenados por distância real; bots respeitam alcance radial. Fórmulas de dano/crítico/defesa centralizadas, valores existentes preservados. Combo cancelado ao atordoar. Oito testes obrigatórios. Build e gameplay pendentes.
