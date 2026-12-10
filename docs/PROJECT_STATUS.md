# Estado atual e retomada
09/12/2026 — v0.3.22. Kit Guardião para playtest sobre 48686f2.
| Área | Evidência |
|---|---|
| Win64 UE 5.8 e quatro testes v0.2.4 | aprovados no PC do proprietário antes das alterações v0.3.x |
| API local | mensagem de inicialização 127.0.0.1:8765 confirmada; 16 testes Python aprovados no CI v0.3.12; cliente UE pendente |
| v0.3.0–0.3.22 | compilação Win64 e gameplay pendentes |
| Tela verde | arqueiro relatado, lutador cenário estranho, mago normal, cavaleiro aparentemente normal; mitigação v0.3.1 sem confirmação |
| Vigor | v0.3.2 remove custos legados e espera de 2s; confirmação local pendente |
| Inventário mouse | código implementado; foco, cursor, cliques e resolução pendentes |
| LAN/dedicado/contas | experimental, não produção |

## Retomar no Windows
Fechar Unreal. Pasta local D:\Jogos\ShadowReborn; engine padrão C:\Users\raito\Epic Games\UE_5.8.
```powershell
cd D:\Jogos\ShadowReborn
git status
git pull --ff-only origin main
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Validate-Windows.ps1
```
Se configurações locais impedirem pull, preserve com git stash push -m "Backup configuracoes locais" antes de atualizar; revise diff antes de reaplicar (não git reset --hard, não stash pop às cegas). Conferir git stash list. Script exige Zone, Progression, Loot, RoomCode, CombatFreedom, InventoryLayout, Feedback, HitResolution, VisualTiming, VisualTransitions, InventoryIdentity, DodgeDirection, BotSteering, MenuPresentation, MatchConfirmation, OfflineMenuLayout, KnightKit; logs Saved/Validation/<data>/. SDK Win64 válido é relevante; SDKs de outras plataformas não são necessários. Enviar primeiro erro e log. Aviso include order UE5.6 não bloqueou compilação anterior.
Abrir Invoke-Item .\ShadowReborn.uproject, salvar/configurar mapa Basic local com piso/PlayerStart e ShadowGameMode (mapa .umap não está no Git); jogar Standalone. Backend em terminal separado: python backend/server.py; teste: python -m unittest discover -s backend -p "test_*.py" -v. Health Invoke-RestMethod http://127.0.0.1:8765/health. Não usar senhas reais.

## Validação prioritária
- [ ] Build atual e todos os testes nomeados.
- [ ] Todas as cinco classes, spawn, câmera perto de paredes/árvores, tela verde; screenshot e Saved/Logs se persistir.
- [ ] Corrida, guarda e ataques repetidos sem energia; esquiva consecutiva sem espera extra; Q/E/F/R com recargas; colisão e vulnerabilidade.
- [ ] Zona em etapas, sem HP perdido pela zona; dentro/borda 100%, fora redução. Mapa, desempenho FPS e bots.
- [ ] Nível 20, atributos, troca sem cura, crítico, soltar/recoletar sem reroll, mochila cheia, inventário mouse/teclado.
- [ ] Treino, partida completa, morte/espectador, vitória, revanche e perfil offline.
- [ ] Python, F8 cadastro/login/perfil/logout, servidor desligado, token expirado.
- [ ] LAN 2 instâncias, código/descoberta, loot, combate, desconexão, 3 rodadas; depois dedicado PIE e build Server.
- [ ] Verificar pacote Windows (ainda não produzido).

## Próxima etapa — ponto de retomada
v0.3.22: build Win64 do commit de playtest 53dfd47 falhou com C2445, C4456 e C4458. Correções aplicadas no código; recompilação Win64 e playtest pendentes. Ver [sessão 2026-12-10-01](sessions/2026-12-10-01.md) e [roteiro do Guardião](GUARDIAO_PLAYTEST.md).

## Integração Unreal MCP
Guia original e setup local adicionados. ModelContextProtocol e AllToolsets opcionais, somente Editor. Conexão, disponibilidade dos plugins e testes visuais MCP pendentes no PC; nenhuma alteração de gameplay. Ver [setup](UNREAL_MCP_SETUP.md).

## v0.3.4
Resolução radial para três habilidades, filtro de alvos, centralização de dano/crítico/defesa, cancelamento de combo e proteção contra dano inválido. Sem alteração de valores de balanceamento ou vigor. Testar combate em torno do personagem, paredes, distância, múltiplos alvos e LAN. Nenhuma execução Unreal nesta etapa; próxima prioridade é validar build e gameplay antes de novos ajustes numéricos.

## Pipeline de conteúdo
ZIPs analisados; ferramenta própria de preparação de catálogo e importação interativa criada. Sem recursos finais ou código dos extratores incorporados. Testes Python e Editor pendentes. HEAD antes desta etapa era 8dc85f58833e2080af521373000adbe896e21b54 (v0.3.4); a expansão de classes/itens v0.3.5 anunciada anteriormente não estava publicada. Retomar após validação do build, testar pipeline com assets autorizados e integrar modelos/animações em C++/Blueprints.

## v0.3.5 — visual
Catálogo opcional por classe, sincronização dos clipes com estado e tempos existentes, fallback procedural e proteção de câmera. Sem assets 3D novos, AnimBlueprint ou montages; build/testes pendentes. Versão 0.3.5 corresponde à integração visual, não à tentativa anterior de expansão de conteúdo.

## v0.3.6 — aparência
Dois acessórios opcionais presos aos ossos/sockets das mãos, material override por slot, interface AnimInstance para dois Sequence Evaluators e blend com tempos de combate existentes, fase de locomoção acumulada. Sem ABP/mesh/arma/material real incluído. Fallback procedural e Single Node preservados. Testes novos escritos, ainda não executados; configuração e renderização dependem do Editor.

## v0.3.7 — arte original
Gerador Blender do Cavaleiro das Cinzas, esqueleto de 18 ossos, placas com pesos rígidos, espada/escudo, 13 clipes, cinco materiais paramétricos, exportação FBX e .blend editável. Pipeline aceita guard e acessórios; teste de manifesto acrescentado. Blender indisponível no ambiente de desenvolvimento desta sessão, execução/arte/importação/compilação não verificadas. Não há mudança de gameplay.

## v0.3.8 — auditoria e desempenho
Busca de alvos PvE com intervalo aleatório 0,20–0,30s, referência fraca, checagem de altura e linha de visão no início/impacto do ataque. Mortos não buscam alvos até respawn; nova tentativa limitada a 2Hz. Servidor dedicado omite decoração sem colisão, materiais dinâmicos e anel visual. Compilação e benchmark pendentes. Próximo checkpoint revisará pipeline e validação automática.

## v0.3.9
Validação de manifestos mais robusta, campos opcionais de animação, proteção de CSV, testes de entradas inválidas e HTTP Host, tratamento de desconexão durante escrita HTTP. Script Windows pode executar Python antes do build. Nenhum teste local executado nesta sessão.

## CI Python
Workflow .github/workflows/python-quality.yml publicado: sintaxe, backend, conteúdo e manifesto de exemplo. Consulta de runs retornou zero; nenhuma execução aprovada até este checkpoint. Se não iniciar automaticamente, abrir Actions > Python quality checks > Run workflow no GitHub. Não cobre UE, Blender ou FPS.

## v0.3.10
Cada aquisição recebe FGuid gerado no servidor, replicado dentro do item no inventário. RPC exige índice e token atual; drop/recoleta gera novo token, sem reroll de atributos. Validação de tipo, raridade e atributos finitos/não negativos; drop inválido é rejeitado e ator incompleto destruído. Teste InventoryIdentity adicionado; não executado. CI Python da v0.3.9 comprovado, nova versão C++ não compilada.

## v0.3.11
RPC de combate recebe intenção de esquiva unitária horizontal ou zero. Servidor verifica validade, classe, estado e chão; mantém distância/duração/colisão anteriores. Bloqueio de deslocamento não apaga direção visual antes do fim; atordoamento/morte cancelam esquiva. Novo teste DodgeDirection. CI anterior aprovado; novo C++ não compilado.

## v0.3.12
Cache de direção de movimento dos bots por janela curta; reavaliação imediata em decisão ou destino alterado, limpeza quando não podem mover ou chegam ao objetivo. Testes de chão/obstáculo preservados na reavaliação; cápsula mantém colisão durante todo movimento. Recuo de classes à distância priorizado em ameaça próxima. Teste BotSteering acrescentado. UE e benchmark pendentes.

## v0.3.13
Registro fraco de loot criado em partida e monstros gerados pelo modo; limpeza de revanche sem depender de coordenadas. Desconexão durante partida elimina sem atribuir kill e solta itens; fim da partida zera esquiva. Apresentação 3D no menu inicial offline/lobby, palco local de seis peças primitivas e câmera oscilante, animação idle procedural ou catálogo esquelético. HUD lateral; comandos ainda teclado. Novo teste MenuPresentation. UE pendente.
