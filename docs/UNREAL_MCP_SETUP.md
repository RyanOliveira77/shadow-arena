# MCP no Shadow Reborn — integração de desenvolvimento
O [guia original fornecido pelo proprietário](UE5_MCP_GUIDE.md) é uma referência genérica com exemplos de outro projeto. Não reproduzir seus nomes de assets, scripts ou regras de gameplay. As observações e limitações do guia ainda não foram reproduzidas neste projeto.

## Configuração
- ShadowReborn.uproject declara ModelContextProtocol e AllToolsets habilitados, opcionais e restritos ao target Editor. Se não estiverem instalados, a integração não funcionará. Não adicionar dependências ao módulo Runtime.
- Usar UE 5.8 com ambos disponíveis, abrir o projeto no Editor, verificar Edit > Plugins e configurações MCP; reiniciar se necessário.
- Endpoint esperado conforme o guia: http://127.0.0.1:8000/mcp. Manter somente no loopback; não expor via firewall, roteador, proxy, túnel ou Internet. Verificar endereço real de escuta antes de conectar. Nunca versionar IDs de sessão.
- A API Python do jogo em 127.0.0.1:8765 é independente.
- Claude Code: `claude mcp add --transport http unreal http://127.0.0.1:8000/mcp -s local`. Outros clientes: configurar servidor MCP HTTP conforme a versão instalada. O cliente precisa ter acesso ao loopback do PC; agente remoto não acessa automaticamente.
- Descobrir tools/list e list_toolsets, consultar describe_toolset e schemas reais antes de usar SceneTools, ActorTools, BlueprintTools, MaterialTools, Niagara, UMG, EditorAppToolset etc.
- PowerShell: `Test-NetConnection 127.0.0.1 -Port 8000`. TCP aberto não comprova handshake; validar pelo cliente com inicialização, listagem de toolsets e leitura não destrutiva no projeto correto.
- Para fallback JSON-RPC/HTTP/SSE, consultar seção 1 do guia (ordem de chaves, sessão). Não salvar segredos/IDs no Git.

## Workflow seguro
1. Ler AGENTS.md e PROJECT_BIBLE.md. Revisar git status e salvar/backupar assets antes de editar.
2. Ler propriedades, grafos e toolsets antes de escrever. Verificar captura e PIE.
3. Alterar cirurgicamente; evitar reescrita de grafos/arrays com cache derivado. Não executar comandos destrutivos do guia sem verificar alvo e autorização.
4. Conferir nós, pinos, propriedades e conexões reais; compilar, salvar fora de PIE, reler e testar visualmente. Sucesso da chamada não prova resultado.
5. Validar C++ com scripts/Validate-Windows.ps1 (Editor fechado) e atualizar status/changelog. Preservar regras de combate, mapa e desempenho.
6. Empacotar apenas Win64; verificar que MCP não inicia nem é distribuído no jogo/servidor. Se plugins ausentes/incompatíveis, desabilitar temporariamente no .uproject, registrar e continuar C++.

## Estado
Configuração e referência versionadas. Disponibilidade dos plugins, endereço de escuta, handshake, toolsets e PIE ainda não confirmados no PC. Nenhum asset foi editado via MCP. MCP não substitui testes de gameplay.
