# Histórico consolidado
Versões descrevem entregas de código; testes só quando explicitamente confirmados. Histórico original preservado em commits e docs anteriores.
- v0.0.x: UE5 C++, personagem articulado, câmera, ataque/combos/guarda/esquiva, alvo de treino, arena procedural, zona, loot e baú lendário, mapa 480×480m, PvE comum/elite/chefe, cinco classes.
- v0.1.x inicial: progressão 1–10 (histórica), bots BR, último sobrevivente, menu/lobby, baús comuns/raros e GameState.
- v0.1.4–0.1.9: LAN IP, classe/pronto, combate replicado, PvPvE, bots, revanche, código de sala, descoberta UDP.
- v0.2.0: validação Windows, testes de regras, falhas de rede.
- v0.2.1: target dedicado e ciclo automático.
- v0.2.2: perfil offline e esquema SQLite.
- v0.2.3: API local Python, autenticação, sessões e migrações.
- v0.2.4: tela F8/HTTP; correções UE5.8 InputKey e GetNumPlayers; compilação e 4 testes aprovados pelo proprietário após corrigir arredondamento da zona. Backend iniciou localmente.
- Ajustes visuais: terreno terroso, luz neutra, câmera, TAA, fog desativada; zona só reduz dano causado fora, sem penalidade residual.
- v0.3.0: nível 20, atributos aleatórios, mochila, remoção inicial de vigor, esquivas por classe, modelos 3D/preview, arena ~8 km², etapas 5 min (ce2f8e872c2d97c84e94cf0dc8996a23bde673ae).
- v0.3.1: mitigação de câmera/spawn/tela verde, 256 pisos, movimento de esquiva/investida com sweep, poses por classe, braseiros (2a40f0f902e3fde30a748eeabb3b65997fd4294a).
- v0.3.2: eliminação de custos legados e cooldown extra de esquiva, janelas de proteção, inventário mouse (a64d6c58519c8bc2a8c3b66f11c89f7a1afb5444); seis testes obrigatórios (b72490c72f75dafdbf584787e6d83b77bd745964). Build/playtest atual pendente.
- Documentação consolidada: AGENTS.md, PROJECT_BIBLE, PROJECT_STATUS e este histórico; documentos antigos mantidos como referência histórica.

- v0.3.3: dano real flutuante, crítico destacado, dano recebido, faíscas e traços de ataque à distância; feedback cosmético local via RPC do servidor; sete testes obrigatórios. Código sem validação local ainda. Sem mudança de regras de combate.

- Infraestrutura: guia genérico UE 5.8 + MCP integral, setup Shadow Reborn e plugins opcionais exclusivos do Editor. Handshake/PIE pendentes; sem mudança de versão de gameplay (v0.3.3).

- v0.3.4: resolução de acertos radiais para Baluarte, Chute Giratório e Terremoto, seleção de alvos por distância, fórmulas testáveis de dano/crítico/defesa e combo interrompido por atordoamento. Oito testes obrigatórios; compilação e playtest pendentes.

- Checkpoint de documentação: três arquivos principais (guia curto, estado atual, bugs/soluções), histórico de sessões e regra de encerramento em AGENTS.md. Sem mudança de gameplay (v0.3.4).

- Infraestrutura de conteúdo: análise dos dois ZIPs e criação do pipeline independente para catálogos e importação interativa de recursos autorizados; sem mudança de gameplay. Testes pendentes.

- v0.3.5 (visual): catálogo de mesh esquelético e sequências por classe, sincronização visual de ataque/esquiva, fallback procedural, proteção de câmera, novo teste VisualTiming; nove testes exigidos. Sem assets novos ou gameplay alterado. Build/Editor pendentes.

- v0.3.6: acessórios visuais por socket/offset, materiais por slot, contrato para Animation Blueprint com duas poses e blend de tempo limitado, fase walk/run acumulada; teste VisualTransitions obrigatório (dez). Sem assets 3D novos, sem alteração de gameplay; build/editor pendentes.

- v0.3.7: gerador Blender original do Cavaleiro das Cinzas com rig, espada/escudo, 13 clipes, materiais básicos, FBX e manifesto; pipeline aceita guard/acessórios. Geração, importação, testes e build pendentes; sem gameplay alterado.

- v0.3.8: percepção de monstros escalonada, respawn com busca apenas quando devido, redução de elementos cosméticos no dedicado. Build e benchmark pendentes.

- v0.3.9: robustez de manifestos, tratamento de desconexão HTTP, testes adicionais e opção -IncludePython na validação Windows. Sem mudança de balanceamento. Testes ainda não executados.

- CI: workflow Python quality checks adicionado; nenhuma execução confirmada. Checkpoint final da auditoria parcial.

- v0.3.10: token de aquisição de inventário validado pelo servidor, proteção contra seleção atrasada, validação de equipamento/drop, novo teste InventoryIdentity. CI Python anterior confirmado (16 testes). Build UE e LAN pendentes.

- v0.3.11: intenção de esquiva em rede validada, direção visual preservada em bloqueio, cancelamento ao atordoar/morrer e teste DodgeDirection. CI Python da v0.3.10 confirmado; UE pendente.

- v0.3.12: cache de direção dos bots, recuo de classes à distância diante de ameaça próxima, teste BotSteering. CI Python da v0.3.11 aprovado; UE/benchmark pendentes.

- v0.3.13: limpeza de rodada por identidade, descarte ao desconectar, apresentação 3D de menu/lobby, câmera animada, palco local, HUD lateral e teste MenuPresentation. CI anterior aprovado; build e visual pendentes.

- v0.3.14: processa o drop do inventário LAN antes da destruição do peão, preservando o fallback de logout. 16 testes Python passaram. Build Win64 e playtest LAN pendentes.

- v0.3.15: reavalia se a rodada pode começar quando um convidado sai do lobby no listen server. Validação LAN pendente.


- v0.3.16: confirmação de partida com 15 segundos, aceite unânime, mouse e teclado para salas LAN e servidor dedicado. Recusa, timeout e saída devolvem o grupo ao lobby.


- v0.3.17: menu inicial e seleção de classe offline clicáveis. Cursor compartilhado entre menu offline, confirmação LAN e inventário.


- v0.3.18: cache de referências fracas para baús e monstros no HUD, com atualização a cada 250 ms em partida. Pontos do anel de zona reutilizados. Benchmark pendente.


- v0.3.19: ações de jogo com destaque, perfil mais compacto e vitrine opcional do Guardião no menu inicial.


- v0.3.20: seleção de classe horizontal com personagem no centro, atributos e habilidades à direita, paleta de cobre e pátina e atualização do palco.


- v0.3.21: arte de menu separada do carregamento, título em marfim e cobre e painel de classe com vida, alcance e recargas.


- v0.3.22: kit do Cavaleiro Guardião com Marcha de Ferro, Ruptura Crescente, Investida de Ferro, Grito do Bastião e Aço Represado. HUD, roteiro e teste de regras KnightKit incluídos.
