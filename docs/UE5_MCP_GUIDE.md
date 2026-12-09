# UE 5.8 + MCP — Guia Genérico

> Este arquivo **não é específico do COWNAPPED** — é pra funcionar em qualquer projeto Unreal Engine 5.8 usando o plugin `ModelContextProtocol` (nativo do 5.8) via Claude Code/MCP. Copie pra qualquer projeto novo. Se o projeto tiver seu próprio arquivo de decisões/histórico (tipo `COWNAPPED_STATUS.md`), este guia é o complemento técnico — aqui só entra o que vale pra qualquer jogo.

---

## 1. Setup / configuração necessária

- **Engine:** UE 5.8 — o MCP nativo (`ModelContextProtocol`) só existe a partir dessa versão.
- **Plugin necessário no `.uproject`:** `ModelContextProtocol` **+ `AllToolsets`**. `AllToolsets` é o agregador que libera `SceneTools`, `ActorTools`, `BlueprintTools`, `UMGToolSet`, `NiagaraToolsets`, `EditorAppToolset`, `MaterialTools`, `TextureTools` etc. **Sem `AllToolsets` no `.uproject`, só aparece um toolset vazio de `AgentSkill`** — se os tools parecerem "sumidos" ou muito limitados, checar isso primeiro.
- **Endpoint:** `http://127.0.0.1:8000/mcp` (streamable HTTP com SSE na resposta). **A Unreal precisa estar aberta com o projeto carregado** antes de tentar conectar — o servidor MCP roda dentro do processo do Editor.
- **Registro no Claude Code** (se os tools nativos `mcp__unreal__*` não aparecerem numa sessão): `claude mcp add --transport http unreal http://127.0.0.1:8000/mcp -s local`.
- **Se mesmo registrado os tools não aparecerem na lista da sessão:** falar HTTP/JSON-RPC direto funciona 100% como fallback:
  1. `POST /mcp` com `{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2024-11-05","capabilities":{},"clientInfo":{...}}}` → capturar o header **`Mcp-Session-Id`** da resposta.
  2. Mandar `notifications/initialized` com esse header.
  3. Todas as chamadas seguintes levam o header `Mcp-Session-Id`. Respostas vêm como SSE (`event: message\ndata: {...}`) — parsear a linha `data:`.
  4. A sessão MCP sobrevive por dias — vale salvar o id num arquivo de scratch entre sessões.
- **API de 3 tools no nível MCP** (o servidor não expõe mais nada direto): `list_toolsets` (lista todos os toolsets disponíveis), `describe_toolset {toolset_name}` (schema completo de todos os tools daquele toolset — **pode ser um payload gigante**, ver seção 7), `call_tool {toolset_name, tool_name, arguments}` (executa).

- ⚠️ **O parser do servidor é SENSÍVEL À ORDEM DAS CHAVES do JSON.** Em `tools/call`, `"name"` precisa vir **antes** de `"arguments"` — se vier depois, o servidor responde **`"Missing parameters."`** (não um erro de schema, o que despista completamente). Sintoma típico: chamadas sem argumento (`list_toolsets`, `tools/list`) funcionam e qualquer chamada COM argumento falha. Em PowerShell, `@{}` **não** preserva ordem — usar `[ordered]@{}` em todos os níveis do payload. Em Python, `dict` normal já preserva ordem de inserção (3.7+).

### Toolsets mais úteis (nome completo, pra usar em `toolset_name`)

| Toolset | Serve pra |
|---|---|
| `editor_toolset.toolsets.blueprint.BlueprintTools` | Ler/escrever grafos (`read/write_graph_dsl`), `compile_blueprint`, `add_variable`/`add_function_graph`/`add_function_param`, `set_pin_value`, `connect_pins`/`break_pins`, `create_node`, `find_nodes`/`find_node_types`, `get_node_infos`, `get_connected_subgraph` |
| `editor_toolset.toolsets.object.ObjectTools` | `get/set/list_properties` em **qualquer** UObject — CDO (`Default__X_C`), instância no nível, componente, widget |
| `editor_toolset.toolsets.asset.AssetTools` | `find_assets`, `save_assets` |
| `EditorToolset.EditorAppToolset` | `StartPIE`/`StopPIE`/`IsPIERunning`, `CaptureViewport`/`CaptureEditorImage`/`CaptureAssetImage`, `ScreenCoordsToWorld`, cvars, seleção no editor |
| `editor_toolset.toolsets.scene.SceneTools` | `find_actors`, `add_to_scene_from_asset`, `add_to_scene_from_class`, **`remove_from_scene`** (apaga ator), `save_actor`, `get_actors_in_folder`, `trace_world` |
| `editor_toolset.toolsets.actor.ActorTools` | `get/set_actor_transform`, `set_parent_component`, `add/remove_component`, `get_components`, **`get/set_label`** (rotulo do Outliner), `get/add/remove_tag`, `get_actor_bounds`, `look_at` |
| `UMGToolSet.UMGToolSet` | `CreateWidgetBlueprint`, `AddWidget`, `MoveWidget`, `GetWidgets`, `ToggleWidgetAsVariable` |
| `ConfigSettingsToolset.ConfigSettingsToolset` | 🆕 **as telas de Settings (Editor/Projeto) AO VIVO**: `ListContainers` · `ListCategories` · `ListSections` · `GetSectionSchema` · `GetSectionPropertyValues` · **`SetSectionProperties` (seta E grava)**. 🔑 **É o único jeito de mexer em setting do editor com o editor ABERTO** — editar o `.ini` de `Saved/Config` é trabalho perdido: o editor reescreve o arquivo inteiro ao fechar, da cópia em memória dele |
| `editor_toolset.toolsets.texture.TextureTools` | `get_size` |
| `MaterialTools`/`MaterialInstanceTools` | Criar Material/MIC via `create_material`/`add_expression`/`connect_expressions`/`connect_to_output`, `create`+`set_vector_parameter` |

⚠️ **Duas armadilhas de chamada, pagas em 31/08:**
1. O servidor expõe **só 3 tools** (`list_toolsets`, `describe_toolset`, `call_tool`). Chamar `tools/call` com o nome de um tool de toolset dá **`Unknown tool`** — tem que ser `call_tool {toolset_name, tool_name, arguments}`.
2. O `tool_name` vai **CURTO** (`ListContainers`), e não como o `describe_toolset` imprime (`ConfigSettingsToolset.ConfigSettingsToolset.ListContainers`) — o nome qualificado também dá `Unknown tool`.

📌 **Receita completa que resolveu um caso real** (trocar os parâmetros de launch do *Play in Standalone*, com o editor aberto):

```
call_tool ConfigSettingsToolset.ConfigSettingsToolset / GetSectionPropertyValues
  { "containerName":"Editor", "categoryName":"LevelEditor", "sectionName":"PlayIn",
    "propertyNames":["AdditionalLaunchParameters"] }

call_tool ConfigSettingsToolset.ConfigSettingsToolset / SetSectionProperties
  { "containerName":"Editor", "categoryName":"LevelEditor", "sectionName":"PlayIn",
    "propertiesJson":"{\"AdditionalLaunchParameters\":\"-ResX=1920 -ResY=1080 -fullscreen\"}" }
```

✅ **Conferir SEMPRE nos dois lados:** ler de volta pelo MCP **e** `grep` no `.ini` — o `SetSectionProperties` grava no objeto vivo *e* no disco, e é a segunda metade que faz o valor sobreviver ao fechamento do editor.

---

## 2. Regras de ouro de verificação — nunca confiar cegamente

### 2.1 `read_graph_dsl` é uma view achatada, não a verdade

Depois de **qualquer** `write_graph_dsl` ou sequência de `create_node`/`connect_pins`, confirmar com `get_node_infos` nos nós que importam — pino por pino, não só olhar se o retorno foi "sucesso". Casos onde o read engana:

- **Omite argumentos que batem com o default do pino** (ex.: um booleano `false` que é o default some do read, mesmo tendo sido setado explicitamente — só dá pra confirmar olhando `get_node_infos`).
- **Achata estrutura de `if` aninhado de um jeito que não bate com o grafo real** (ver seção 3.3).
- **Mostra nomes de nó que `write_graph_dsl` rejeita** (assimetria read→write, ver seção 3.5).
- Um `write_graph_dsl` que falha **antes** de limpar o grafo deixa o original intacto — conferir com `read_graph_dsl` antes de assumir que perdeu trabalho.

### 2.2 `get_connected_subgraph` não separa "vivo" de "órfão" com confiança

Ele segue **qualquer** conexão, inclusive pinos de dados compartilhados — não só o caminho de execução. Se uma função tem várias "gerações" de nós de edições passadas que ainda leem o mesmo parâmetro/variável do `FunctionEntry`, todas aparecem juntas na resposta, vivas ou não, porque tecnicamente estão "conectadas" via dado.

**Técnica confiável pra achar a cadeia viva de verdade:** `get_node_infos` no `FunctionEntry` (ou no `Event` de entrada), olhar **só** o pino **exec** `then` (não os pinos de dados) pra achar o primeiro nó realmente executado, e andar manualmente nó a nó via `get_node_infos` seguindo só exec. Comparar essa lista contra o `find_nodes` completo da função — o que sobra fora da caminhada é órfão.

### 2.3 Regra prática geral

Sempre `read_graph_dsl` (ou `get_node_infos`) logo depois de todo `write_graph_dsl`/sequência de edição em função com mais de ~4 linhas, e comparar visualmente com o que era esperado, antes de seguir pra próxima coisa. O compilador aceita e poda/corrompe código silenciosamente em vários casos catalogados abaixo — não confiar só no retorno `null`/sucesso.

---

## 3. Sintaxe da DSL (`write_graph_dsl`) — armadilhas confirmadas

O `write_graph_dsl` usa uma linguagem tipo S-expression própria (chamar `get_graph_dsl_docs` pra referência completa antes do primeiro uso). Armadilhas descobertas na prática, além do que a doc oficial já cobre:

### 3.1 Argumento posicional cai no pino `self`

Acontece em duas situações:
- Qualquer função **própria do Blueprint** com 1+ parâmetro (`CallFunction|MinhaFuncao arg`), mesmo estando em contexto "self" implícito (dentro do próprio Blueprint dono da função). O primeiro argumento posicional é mapeado pro pino `self` em vez do parâmetro real — sem erro nenhum às vezes, o valor simplesmente vai pro lugar errado.
- Algumas funções do **engine** que têm pino `self` explícito — confirmado em `SetActorLocation`, `SetActorRotation`, `AddMovementInput`.

**Fix:** argumento **nomeado** sempre que tiver dúvida — `:NomeDoParametro valor`. Funções com alvo **externo** de verdade continuam funcionando bem com posicional (`GetActorLocation Disc`, `AddImpulse mesh ...`, `GetDistanceTo Disc`) — a regra prática: se o pino que receberia o valor posicional é conceitualmente "eu mesmo/o ator dono do grafo", desconfiar e nomear; se é um alvo genuinamente externo, posicional costuma estar OK.

### 3.2 `(and a b)` / `(or a b)` só aceitam exatamente 2 argumentos

Erro explícito ("requires exactly 2 arguments, got N"), mas custa uma chamada se não souber de antemão. Pra 3+: aninhar — `(and a (and b c))`.

### 3.3 CRÍTICO — `if` sem `else`, seguido de outra instrução, aninhado dentro do `else` de um `if` externo, compila errado sem erro nenhum

```
; ERRADO — nunca escrever isso dentro de um (else ...):
(else
  (if cond
    (stmtA))
  (stmtB))
```

A condição do `if` interno "vaza" e vira um `elif` do `if` **EXTERNO**; a instrução que devia rodar sempre (`stmtB`, que vinha depois do `if` interno no mesmo bloco) fica presa dentro desse `elif` errado, e o caminho "falso" original do `if` externo vira um branch vazio (`_`).

**Sintoma em jogo:** comportamento que funciona certo **uma vez** e depois trava/para silenciosamente (ex.: um estado que deveria se repetir a cada tick só dispara na primeira transição e nunca mais).

**O mesmo padrão no NÍVEL RAIZ de uma função (se-sem-else seguido de outra instrução, mas SEM estar dentro do `else` de outro if) compila certo.** Regra prática: nunca aninhar um `if`-sem-`else`-seguido-de-instrução dentro do `else` de outro `if` — isolar essa lógica numa função própria pequena, ou reescrever como múltiplos `if` independentes no nível raiz da função.

**Sempre `read_graph_dsl` logo depois de escrever qualquer condicional aninhado** e comparar literalmente com o que foi escrito — desconfiar de uma condição aparecendo como `elif` quando foi escrita como `if` interno, e de branches finais `_` vazios.

### 3.4 Aritmética (`+ - * /`) não é criável via `create_node` isolado

`Math|Float|float-float`, `Math|Vector|vector+vector` etc. só existem como resultado de `write_graph_dsl` processando os operadores simbólicos — **não dá pra `create_node` isso diretamente** ("does not exist"), mesmo aparecendo em `find_node_types`/`get_node_infos` de nós já existentes.

Se precisar inserir uma conta dessas cirurgicamente numa função que já tem conteúdo (arriscado reescrever inteira com `write_graph_dsl` — ver 3.6): **isolar a conta numa função nova e pequena** (sai sempre limpa na primeira escrita, ver 3.6) e só chamar essa função via `create_node` no ponto sensível da função original.

### 3.5 Assimetria de nomes read → write

O nome de nó que aparece no `read_graph_dsl` nem sempre é aceito pelo `write_graph_dsl`/`create_node`. Padrões já vistos:
- Capitalização diferente (ex.: uma letra maiúscula no read, minúscula no que `find_node_types` retorna como aceito pra escrita — normalmente as duas variantes funcionam se testadas via `get_node_type_pins`, mas só uma aparece na busca).
- Categoria vazia antes do `|` (`(|NomeQualquer ...)`) — geralmente significa que aquele nó **não é reescrevível via DSL** (widget-binds implícitos, chamada de função própria em certos contextos, nó que na verdade é um `K2Node_VariableSet`/Get "disfarçado"). Tratar como só-leitura: editar só o pino específico via `get_node_infos`+`set_pin_value`, não tentar recriar via `write_graph_dsl`. Exemplos confirmados de setter de property disfarçado de `K2Node_VariableSet`: `Class|ProjectileMovementComponent|SetMaxSpeed`, `Progress|SetPercent` (UMG ProgressBar) — os dois funcionam se JÁ existirem no grafo (compilados antes), mas falham com "Could not connect pin X to self" se tentados via `create_node`/`write_graph_dsl` do zero.
- **`(bind _nome 1.0)` — bind de um literal puro, sem chamada de nó — não é aceito pelo `write_graph_dsl`**, mesmo aparecendo assim no `read_graph_dsl` de uma função já compilada (erro: "expression produced no output pin. Use a node call expression, not a literal"). Mais um motivo pra preferir cirurgia pontual (seção 3.6) em vez de reescrever a função inteira: um rewrite completo pode falhar por causa de UM node no meio que nem era o que você queria mudar.
- Nome "bonito" (com espaço, camelCase de exibição) no read vs. nome técnico exato exigido no write.

**Regra:** se um `write_graph_dsl`/`create_node` falhar com "does not exist", rodar `find_node_types` com um filtro (substring) na mesma `graph` e usar o nome EXATO retornado, nunca assumir a partir do que o read mostrou.

### 3.6 `write_graph_dsl` numa função com conteúdo prévio pode ACUMULAR nós órfãos em vez de substituir

**Funções novas/vazias:** sempre saem limpas, mesmo com retry depois de erro de sintaxe.

**Funções que já tinham conteúdo**, principalmente depois de 2+ tentativas de escrita (incluindo as que falharam): já foi observado um caso indo de 17 pra 65 nós — cada tentativa parece deixar sua própria geração de nós pra trás, todos nominalmente "conectados" porque compartilham os pinos de dados do `FunctionEntry` (por isso a seção 2.2 também falha aqui pra separar vivo de órfão).

**Mitigação:** pra função que já existe e já tem lógica real, preferir cirurgia pontual (`create_node` + `connect_pins`/`break_pins`) em vez de reescrita completa via `write_graph_dsl` — principalmente se a função é grande/antiga/já suspeita de ter órfãos de edições passadas.

**Se acontecer:** técnica de recuperação da seção 2.2 (andar a cadeia viva a partir do `FunctionEntry` via pino exec, comparar com `find_nodes`, `delete_node` no resto).

### 3.7 Outras armadilhas confirmadas

- 🆕 **"O MCP nao alcanca isso" so vale depois de `list_toolsets` — nao depois de UM toolset falhar.** Em 26/08 concluimos que **Physics Asset nao da por MCP** porque `ObjectTools.get_properties(PA, ['SkeletalBodySetups'])` respondia *"could not be read"* e `list_properties` nao mostrava os corpos. A medicao estava certa e a **conclusao errada**: existe um `PhysicsToolsets.PhysicsAssetToolset` dedicado, com `GetBodyNames` · `GetBodyShapes` · `SetSphere` · `SetCapsule` · `SetBox` · `RemoveShape` · `RemoveBody` · `AddBody` · `CreateFromMesh` · constraints. Custou um script Python escrito a toa. 🔑 **A regra:** o `ObjectTools` e o toolset GENERICO e a reflexao dele nao desce em subobjeto `instanced`; quando um dominio tem editor proprio na engine (Physics Asset, Niagara, Dataflow), **procure o toolset do dominio** antes de declarar impossivel — `list_toolsets` custa uma chamada.
- **`get_node_type_pins` e às vezes `find_node_types` criam nós de sondagem (probe) no grafo de verdade** — não são só uma consulta somente-leitura. Se acumular muitos, `delete_node` neles (ou deixar, se for reescrever a função inteira depois de qualquer forma). **⚠️ CRÍTICO: nunca reaproveitar o nó retornado por `get_node_type_pins` numa fiação de produção real** (ex.: conectá-lo numa cadeia de exec de um `EventTick`) — confirmado causando `compile_blueprint` falhar com uma cascata de erros ICE (`"SetVariableOnPersistentFrame - No property found"`, citando variáveis de OUTROS eventos do mesmo Ubergraph, tipo `Delta Seconds`/`Action Value`) e o próprio nó virando inválido depois (`"is not valid EdGraphNode"`). Esse ICE não é alarme falso — é sintoma real de grafo corrompido. Sempre `create_node` de verdade pra fiação que vai ficar; usar o probe só pra ler o schema de pinos e descartar.
- **`connect_pins` num pino de exec de ENTRADA já conectado NÃO substitui a conexão antiga — adiciona uma segunda**, deixando o pino com 2 links simultâneos (estado inválido, mesma família de erro ICE do item acima). Diferente do editor visual (onde arrastar um novo fio troca automaticamente), a API só adiciona. Ao inserir um nó no meio de uma cadeia de exec já existente: sempre `break_pins` explícito na conexão antiga **antes** de `connect_pins` a nova, e depois `get_node_infos` nos dois lados pra confirmar só 1 link em cada pino.
- **Default de variável nova no CDO só pode ser setado DEPOIS de um `compile_blueprint` bem-sucedido** — antes disso `set_properties` falha com "property could not be set".
- **Getters/setters de variável seguem a CATEGORIA definida na variável** (`Variables|NomeDaCategoria|GetX`), não `Default` — se a variável foi posta numa categoria custom via `set_variable_category`, o nome do nó muda. Conferir via `find_node_types` se der erro de "does not exist". Variável bool `bAlgumaCoisa` normalmente vira getter/setter **sem** o prefixo `b` (`GetAlgumaCoisa`), mas o write geralmente aceita as duas formas.
- **Função criada via `add_function_graph` às vezes ganha sufixo `_0`** no nome real usado pra chamar (`CallFunction|Nome_0`), às vezes não, e nome com underscore vira CamelCase sem underscore na chamada (`Load_UFO2_Hard` → `CallFunction|LoadUFO2Hard`). Isso vale até SEM underscore: uma palavra de conexão no meio do nome (tipo "By"/"Or") pode perder a maiúscula mesmo sem separador nenhum (`KillByCollision` → `Class|NomeDaClasse|KillbyCollision`, `GetChosenChallengeOrPick` → `...orPick`). **Sempre confirmar com `find_node_types` antes de referenciar uma função recém-criada de outro lugar — mas atenção: `find_node_types` às vezes não lista uma função recém-criada mesmo depois de `compile_blueprint`+`save_assets` (índice do action database parece cachear separado). Se isso acontecer, tentar `create_node` direto com a variante "minúscula no meio" antes de desistir.**
- **Comparação de `Name` (`Utilities|Name|Equal(Name)`/`NotEqual(Name)`) não existe como `type_id` pra `create_node`/`write_graph_dsl`**, mesmo sendo o nome que `read_graph_dsl` mostra em funções já compiladas que usam essa comparação. Fix: usar o operador simbólico `==`/`!=` da própria DSL em vez do nome do node — ele resolve pro node certo por trás dos panos.
- **`switch name`/`SwitchOnName` da DSL não aceita rótulos de caso arbitrários** — só cria pinos genéricos `Case_0..Case_N`+`Default`. Pra comparar contra valores string/name específicos, usar `if`/`elif` encadeado com o operador `==` embutido da DSL em vez de switch.
- **Não existe operador de módulo (`%`) genérico pra alguns tipos** — pra índice circular, usar `(select (>= _next _len) 0 _next)` em vez de módulo.
- `add_variable`: tipos válidos são `bool, int, float, byte, name, string, text, Vector, Rotator, Transform, Vector2D, LinearColor` — "Integer" capitalizado NÃO funciona (mas "Float"/"Name" capitalizados passam).
- **Chamadas repetidas da MESMA função própria com literais inteiros posicionais diferentes podem colapsar TODAS pro primeiro valor** (`Func 0`, `Func 1`, `Func 2`... todas viram `Index=0` de verdade no grafo, `read_graph_dsl` mente mostrando os índices certos — só `get_node_infos` pino a pino revela). Acontece mesmo quando o mesmo padrão positional funciona em outra função (inconsistente, não uma regra fixa). Fix: argumento **nomeado** (`:Param N`) sempre que chamar a mesma função própria 2+ vezes em sequência com literais diferentes.
- **`connect_pins` num pino de EXEC de SAÍDA já conectado SUBSTITUI a conexão antiga em vez de adicionar** — oposto do comportamento em pinos de ENTRADA (que adicionam um segundo link inválido). Tentar "fan-out" um exec-output pra 2 destinos via 2 `connect_pins` sequenciais rouba a conexão do primeiro destino. Fix: encadear o nó novo NO MEIO da cadeia (A→novo→B) em vez de A→novo e A→B em paralelo; sempre `get_node_infos` na origem depois pra confirmar que o destino antigo sobreviveu.
- **Widget criado via `UMGToolSet.AddWidget` só é referenciável em grafo depois de `UMGToolSet.ToggleWidgetAsVariable(widget, bIsVariable=true)`** — nasce com a flag desligada, diferente de widgets que já existiam antes de compilar.
- **Setter de Brush de widget (`Class|Image|SetBrush`) é property-setter disfarçado com ordem de pinos `[Brush, self]`** (não `[self, Brush]`) — nomear os dois (`:self`/`:Brush`). Pra converter um `Texture2D` puro num Brush, usar `Widget|Brush|MakeBrushFromTexture` (pure).

---

## 4. Armadilhas gerais de Blueprint/UE (não exclusivas do MCP, mas relevantes editando via MCP)

1. **`DefaultKeyMappings`, nunca a property `Mappings`** num `InputMappingContext` (Enhanced Input) — `Mappings` foi depreciada desde a 5.7 e o runtime a ignora silenciosamente (serializa mas não funciona em jogo). Sintoma: input morto sem erro nenhum.
1b. **CRÍTICO: `ObjectTools.set_properties` num CDO de Blueprint NÃO propaga para os atores spawnados até rodar `compile_blueprint`.** Confirmado num caso real: os valores foram escritos, `get_properties` no CDO **devolvia os valores novos**, `save_assets` retornou `true` — e mesmo assim o pawn spawnado em PIE nascia com os **defaults do C++**, não com os do CDO. Sintoma que despista: **algumas** properties propagam e outras não (as setadas antes de uma recompilação de C++ propagaram; as setadas depois, não) — dá a impressão de bug aleatório ou de "instância placed no nível", e leva a diagnosticar a coisa errada.
   **Receita correta:** `set_properties` no CDO → **`compile_blueprint`** → `save_assets`. E **verificar em PIE**, não no CDO: `StartPIE` (com `warmupSeconds` ~2) → `SceneTools.find_actors` → `get_properties` no ator vivo → `StopPIE`. Ler o CDO de volta **não prova nada** — ele mente nesse cenário.
   ⚠️ `compile_blueprint` exige o **object path completo** (`/Game/BP/X.X`), não o package path (`/Game/BP/X`) — este último dá "is not a valid object path".
2. **Variável nova (ou default alterado) num Blueprint → instâncias que já existiam (children de outro Blueprint, OU atores já colocados num nível) não herdam retroativamente.** Ficam com 0/vazio/o valor antigo. Sempre checar as instâncias diretamente (`get_properties` no ator/objeto real, não só no CDO `Default__X_C`) depois de qualquer mudança de default — não esperar bug reportado.
3. **Nunca escalar um Character inteiro em runtime via `SetActorScale3D`** — mexe na cápsula de colisão no momento do spawn e quebra detecção de chão/colisão. Escalar só o mesh (`SetRelativeScale3D` no componente skeletal mesh).
4. **Física ragdoll parcial (`SetAllBodiesSimulatePhysics` + blend weight) quebra o seguimento cinemático do mesh à cápsula/ator** — depois disso, mover o ator via código não move mais o mesh visualmente (ele fica pra trás, caindo por gravidade). Pra ragdoll de verdade que depois volta ao normal, usar a receita da seção 5.1 (collision profile "Ragdoll" + `SetSimulatePhysics` no componente inteiro, não a versão "AllBodies" parcial).
5. **Mira/câmera por mouse:** nunca usar deprojeção de câmera (`ConvertMouseLocationToWorldSpace`/`GetHitResultUnderCursor`) no `Tick` de um pawn cuja câmera o segue — usa a câmera do **frame anterior**, causa jitter perceptível perto do pawn. Preferir matemática pura de espaço de tela (`atan2` do vetor cursor→centro da tela) quando o efeito desejado for "olhar pro cursor".
6. **CRÍTICO: `IsValid` usado como condição simples dentro de um `if` normal sempre compila pro nó especial de branching** (com saídas "Is Valid"/"Is Not Valid"), mesmo sem pedir isso — e qualquer código escrito depois dele no mesmo bloco é **descartado silenciosamente do grafo real**, sem erro nenhum, mesmo o `write_graph_dsl` retornando sucesso. Regra: só usar `IsValid` na forma completa (branches `:"Is Valid"`/`:"Is Not Valid"` na DSL), e essa forma **sempre** deve ser a última instrução do bloco — se precisar de mais lógica depois, aninhar dentro dos dois ramos (duplicando se necessário) ou reordenar. `(return)` como early-exit tem o mesmo risco.
7. **Nó puro (getter de variável, operador matemático) re-avalia toda vez que é consumido por um nó impuro** — não tem cache/snapshot. Se uma expressão pura tipo "GetX + 1" alimenta tanto um `SetX` quanto outro nó que executa DEPOIS na mesma cadeia, esse segundo nó vê `novoX + 1` (efeito de incremento duplo), não o valor "capturado" no momento do bind. **Fix:** ligar os consumidores pós-`Set` no pino `Output_Get` do próprio nó `Set` (valor já gravado, estável), não na expressão pura original.
8. **Componente de mesh com `RelativeRotation` não-identidade (comum em skeleton importado) muda completamente o que "Pitch/Yaw/Roll" significam num `Transform(Modify)Bone` em Component Space** — um offset de yaw de -90° entre o mesh e o ator, por exemplo, faz o que seria "Pitch" (inclinar pra frente/trás) na verdade girar de lado, e o que seria "Roll" vira o pitch de verdade. Se um ajuste de rotação aditiva num bone não fizer o esperado, checar `RelativeRotation` do componente de mesh antes de desconfiar do sinal.
9. **`AddComponent|Common|Add<X>Component`** (o nó "template" que aparece quando você arrasta um componente pro Actor no editor) **não funciona via `create_node`** — erro "Invalid class 'X' used as template by 'Add Component'", porque precisa de um template SCS pré-construído que só a UI do editor monta. Usar o nó genérico de runtime `Game|AddComponentbyClass` (`:self self :Class "/Script/Modulo.Classe"`) + cast pro tipo concreto.
10. **`save_assets` falha durante PIE com o erro enganoso "Asset does not exist"** (o asset existe de verdade — `find_assets` acha). Checar `EditorAppToolset.IsPIERunning` antes de qualquer `save_assets`; se `true`, não salvar — avisar o usuário ou esperar ele parar o Play.
11. **Chamadas MCP rodam na game thread do Editor — uma sessão de Play ativa pode deixar as chamadas lentas** (não travadas, ~15-30s por chamada às vezes). Se o MCP parecer "travado" durante um teste do usuário, não assumir que o servidor caiu — é fila, não crash.
12. **"Play Standalone" (a partir do Editor) sobe o executável do Editor inteiro** (`UnrealEditor.exe -game`), não um build Game enxuto — boot frio pode legitimamente levar 1-7+ minutos num projeto com muitos plugins (visto: 105s numa tentativa, 420s na seguinte, sem nenhuma mudança de código no meio), **antes mesmo do primeiro nível terminar de carregar de verdade**. Se o usuário reportar algo "travado no carregamento" que nunca chega a rodar gameplay nenhum, checar o log (`Saved/Logs/*.log`, procurar `LogLoad: LoadMap`/`BeginTearingDown`) **antes** de assumir bug de Blueprint/config — pode ser só o boot do processo. Recomendar testar via **PIE normal** (Play de dentro do Editor, reaproveita processo já quente) pra iteração rápida; guardar Standalone/build empacotado só pra validação final.
13. **CRÍTICO: `SetInputMode_GameOnly` num jogo de CURSOR VISÍVEL come cliques do mouse de forma intermitente.** `FInputModeGameOnly` nasce com `bConsumeCaptureMouseDown=true` (não exposto no nó BP) → capture mode do viewport vira `CapturePermanently` (sobrescreve o `DefaultInput.ini` em runtime — conferir o INI não adianta). Com esse modo, o clique que **adquire** a captura é consumido sem virar `IE_Pressed` (`SceneViewport.cpp`, `bProcessInputPrimary`); e com cursor visível a captura é **solta a cada mouse-up** ("Releasing Mouse Capture; Cursor is visible") → todo clique novo é comido. Assinatura do sintoma: teclado 100% OK; 1º clique da sessão funciona (`bCaptureMouseOnLaunch`); cliques únicos/lentos quase nunca funcionam; rajadas funcionam ~50% (o 2º clique rápido vira `WM_LBUTTONDBLCLK`, que o viewport encaminha incondicionalmente e o `UPlayerInput` converte em `IE_Pressed`); segurar depois de um press que "pegou" funciona. **Fix:** pra jogo com mira de mouse, usar `SetInputModeGameAndUI` (capture mode `CaptureDuringMouseDown`, sempre encaminha o press) com `bHideCursorDuringCapture=false` (o default `true` esconde o cursor enquanto o botão está apertado). Se também precisar de reset de foco pro viewport (ex.: pós-`OpenLevel` vindo de menu), chamar `SetInputMode_GameOnly` imediatamente ANTES do `GameAndUI` — só o `GameOnly` faz `SetUserFocus(viewport)` incondicional; `GameAndUI` com `InWidgetToFocus=None` não seta foco nenhum. **Armadilha de MCP associada:** o `create_node` aceita `Input|SetInputMode_GameOnly` (COM underscore) mas `Input|SetInputModeGameAndUI` (SEM underscore, e já é a variante Ex) — não há regra estável, sempre confirmar com `get_node_type_pins`.
14. **`MaterialExpressionSceneColor` não funciona em Material de domínio Post Process** ("SceneColor lookups are only available when MaterialDomain = Surface") — usar `MaterialExpressionSceneTexture` com `SceneTextureId=PPI_PostProcessInput0` em vez disso. A saída `Color` desse node é `float4` (RGBA) — misturar com um `Constant3Vector`/outro `float3` exige `ComponentMask` (RGB) antes, senão "Arithmetic between types float4 and float3 are undefined".
15. **`MaterialExpressionCollectionParameter.ParameterId` (GUID interno que liga o node ao parâmetro certo da MPC) não é legível via `get_properties`, mas se resolve sozinho** quando `Collection` + `ParameterName` são setados via `set_properties` — o `PostEditChangeProperty` nativo do node (`Collection->GetParameterId(ParameterName)`) roda por trás. Não precisa (e não dá) pra setar esse GUID manualmente. Como o campo não é legível, a única forma confiável de confirmar que a ligação pegou é teste visual em PIE (forçar o valor da MPC e ver o efeito), não `get_properties`.
16. **`PostProcessComponent` adicionado via `ActorTools.add_component` já nasce com `bUnbound=true`/`BlendWeight=1`** (defaults da classe C++) — só falta popular `Settings.weightedBlendables.array` (`[{"object": "/Game/Caminho/Material.Material", "weight": 1.0}]`) via `set_properties` pra anexar um material Post Process a ele, sem precisar de Post Process Volume nenhum no mapa.
17. **`EditorAppToolset.CaptureViewport` durante uma sessão de PIE-in-viewport captura o viewport do EDITOR** (com gizmo de transform, frustum de câmera, seleção de ator) **— não a visão de jogo renderizada**, mesmo com `IsPIERunning=true`. Pra ver o resultado visual real do jogo rodando (incluindo Post Process/efeitos de tela), usar **`CaptureEditorImage`** (screenshot da janela inteira do editor, que inclui o painel de PIE embutido) em vez de `CaptureViewport`.
18b. **O `ProgrammaticToolset` NÃO é Python de verdade — não salva o item 18.** O sandbox só permite `frozenset({'copy','datetime','json','re','math','time'})` e a função `execute_tool()`. **Não existe `import unreal`** — logo, nada de `unreal.AnimationLibrary.add_animation_notify_event`. Ele serve só pra encadear chamadas de tools já registradas numa ida só (economiza round-trip e contexto), nunca pra alcançar API da engine que nenhum toolset expõe. Confirmar com `get_execution_environment` antes de planejar qualquer coisa em cima dele.
18c. **`OpenEditorForAsset` + `CaptureEditorImage` = guiar o usuário pela UI.** Quando o usuário não acha algo no editor, dá pra **abrir o asset pra ele** (`EditorAppToolset.OpenEditorForAsset`, param **`assetPath`** — string simples tipo `/Game/Pasta/Asset`, **não** um objeto `{refPath}`) e **tirar print da janela inteira** (`CaptureEditorImage`) pra ver exatamente o que ele está vendo antes de responder. Muito melhor que descrever UI de memória — a UI muda entre versões. Pra decodificar o PNG: o JSON vem **escapado dentro do campo `text`**, então o regex tem que casar `\\"data\\":\\"([A-Za-z0-9+/=]+)` (com as barras), não `"data":"..."`.
18d. **`UCLASS(meta=(DisplayName="..."))` muda o nome na UI do editor** — procurar pelo nome da classe C++ não acha. Confirmado com `UAnimNotify_MeleeHit`, que aparece na lista **Add Notify** como **"Melee Hit Detection"**. Ao instruir o usuário a achar algo numa lista do editor, **ler o `meta=(DisplayName=...)` no header primeiro** e citar o nome de exibição, não o da classe.
18f. **`set_properties` num TArray não aceita MUDAR o tamanho e os VALORES na mesma chamada** — erro `"ArrayAdd: elements changed alongside the size change; insertion points are ambiguous."`. Fazer em **dois passos**: (1) enviar o array com os elementos existentes **idênticos** + os novos no fim (só o tamanho muda); (2) segunda chamada alterando os valores (só valores mudam). Ou, quando der, escolher os valores novos de forma que o passo 2 seja desnecessário.
    🔴 **ADENDO 26/08 — E O PASSO 1 SO FUNCIONA COM O ELEMENTO INTEIRO.** Montando o `Custom` node dos materiais do diario, os dois passos **falhavam igual**: mandar `inputs: [{inputName:"UV"}, ...]` da o MESMO `insertion points are ambiguous`, porque o struct em memoria e `{inputName, input:{...}}` e o setter le o elemento **parcial** como *"o valor mudou"*. ✅ **Com o struct completo** (`{inputName, input:{expression:"None",outputIndex:0,inputName:"None",mask:0,maskR:0,maskG:0,maskB:0,maskA:0}}`) os dois passos passam. ⚠️ **E continuam sendo DOIS**: crescer com os nomes finais numa chamada so ainda e recusado — cresce com o valor ATUAL repetido, depois renomeia.
    📐 **A regra que generaliza:** pra escrever `TArray` de struct por MCP, **leia um elemento primeiro** (`get_properties`) e mande de volta a forma inteira. Struct parcial funciona pra `set_properties` de objeto (que faz merge, armadilha 35) e **nao** funciona dentro de array.
18e. **Notify JÁ COLOCADO numa animação DÁ pra configurar via MCP** — só não dá pra criar (ver item 19). O array `Notifies` não é legível, **mas o objeto do notify em si é endereçável como subobjeto da AnimSequence**: `/Game/Pasta/Anim.Anim:AnimNotifyState_MinhaClasse_0` (sufixo `_0`, `_1`… na ordem de criação; sondar incrementando até dar "is not valid Object"). `ObjectTools.get/set_properties` funcionam normalmente nesse path. **Divisão de trabalho ideal:** o usuário arrasta o notify na timeline (10s), o agente configura todos os valores numéricos via MCP — muito melhor que ditar dezenas de campos pro usuário digitar à mão. Salvar com `save_assets` no path da animação depois.
19d. 👁️ **DÁ PRA VER O QUE SE FAZ — `EditorToolset.EditorAppToolset.CaptureAssetImage`.** Recebe `assetPath` e devolve o **PNG do preview do asset**, e a imagem é legível pelo agente. **Testado em 26/08** capturando `/Game/HUD/M_HUD_Flipbook`: veio o retrato da Vick na moldura redonda. 🔑 **Isso fecha o buraco de "eu escrevo e ele confere"** em trabalho VISUAL: material novo → criar instâncias com o parâmetro em 0/25/50/75% → capturar as quatro → **olhar** → ajustar; o Henrique só entra no fim. Mesma doutrina do `/__olho` do Site. ⚠️ **Limites medidos:** o preview é um quadrado ~256×256 com o material aplicado — mostra a FORMA do efeito, não o layout real; e **`CaptureEditorImage`** (a janela inteira do editor) respondeu *"Failed to capture any editor windows"* com a janela minimizada — **re-testar com o editor aberto na frente** antes de dizer que não serve. Há ainda `CaptureViewport` (`captureTransform`, `annotations`, `bShowUI`) pro viewport do nível. 📌 O toolset **não aparece** no filtro `*.toolsets.*` do `list_toolsets` — o nome dele é `EditorToolset.EditorAppToolset`, sem o `toolsets` no meio; procurar por padrão de nome faz ele sumir.

19c. **`USkeleton::boneTree` LÊ mas NÃO ESCREVE.** `get_properties` devolve os 135 `{translationRetargetingMode}` (útil: dá pra AUDITAR o retarget osso a osso sem abrir o editor), mas `set_properties` responde **`"the following properties could not be set: boneTree"`** — é `UPROPERTY()` sem flag de edição. **Trocar o modo de retarget é passo MANUAL** no Skeleton Tree (`Recursively Set Translation Retargeting`). Mesma família dos `Notifies` da AnimSequence: reflexão expõe pra leitura e recusa a escrita. 📌 Vale a pena escrever o script mesmo assim — como **auditor**, ele diz se o passo manual foi feito e se ficou certo (`Scripts/setup_retarget_bones.js`). ⚠️ E a chamada de `set_properties` é **`values` (string JSON)**, não `properties` (objeto) — errar isso devolve o schema inteiro no erro, o que despista.

19. **AnimNotify NÃO dá pra adicionar via MCP.** O array `Notifies` do `UAnimSequence`/`UAnimSequenceBase` **não é exposto pelo `ObjectTools`** — `get_properties` responde *"the following properties could not be read: Notifies"* e `list_properties` não lista nada de notify. Não existe toolset de animação que cubra isso (o `animation_toolset` é só ControlRig + Sequencer). **Colocar notify (`MeleeHit`, `ComboCheckpoint`, `SpawnFX`…) é sempre passo manual no editor de animação** — planejar isso como divisão de trabalho, igual à criação de AnimBlueprint (seção 5.3). Não é perda grande: o frame de impacto é julgamento artístico de qualquer jeito.
19. **`DataAssetTools.create` cria qualquer `UDataAsset`, inclusive `InputAction`** (toolset **`editor_toolset.toolsets.data_asset.DataAssetTools`**, args `folder_path` + `asset_name` + `asset_type.refPath = "/Script/EnhancedInput.InputAction"`) — é a saída pra "criar asset" quando não existe tool específica. ✅ **Receita inteira EXECUTADA em 13/08** (`Scripts/setup_input.js`: criou o `IA_Dodge`, mapeou teclado **e o controle inteiro** — 37 mapeamentos — e apontou as actions na CDO, **sem recompilar**). Duas coisas que este item dizia errado e foram corrigidas lendo o asset:

    🔴 **`DefaultKeyMappings` NÃO é um array.** É um struct `InputMappingContextMappingData` com o array **dentro**: escrever é `{"DefaultKeyMappings":{"mappings":[…]}}`. Mandar um array cru ali não dá erro — só não faz nada. (A property `Mappings`, solta na raiz, é a **depreciada** da armadilha 1: o `list_properties` mostra as duas lado a lado, então a lista não serve de guia.)

    ⚠️ **A `key` volta do `get_properties` como STRING** (`"key":"W"`) mas o `list_properties` a declara como objeto `{"keyName":"W"}`. O round-trip com string funcionou (13/08); um script robusto tenta string e cai pro `{keyName}` se o servidor recusar.

    Formato real de uma entrada, lido do `IMC_Default`:
    ```json
    {"triggers":[],"modifiers":[],"action":{"refPath":"/Game/INPUT/IA_Dodge.IA_Dodge"},
     "key":"C","settingBehavior":"InheritSettingsFromAction","playerMappableKeySettings":"None"}
    ```
    📌 Em **Node** o `JSON.parse`/`stringify` é fiel e o round-trip do array inteiro funcionou direto (nem precisou dos dois passos da armadilha 18f). O aviso de injeção de string vale só pro **PowerShell 5.1**, onde `ConvertFrom-Json`+`ConvertTo-Json` mexe em ordem/tipos. **Escrever esses scripts em Node.**
    🔑 **Antes de escrever num asset que nunca foi tocado por MCP, copiar o `.uasset`** pro scratchpad. Custa 1 s e é a única forma de voltar atrás.
20. **Antes de editar "a AnimBlueprint do personagem", confirmar qual é** lendo `AnimClass` no componente de mesh (`...:CharacterMesh0`) — não confiar em nome de asset nem no que a doc do projeto diz. Confirmado num caso real: existiam duas ABPs plausíveis e a que o nome sugeria (`ABP_KarmaBase`) estava **órfã** (AnimGraph só com `Slot → Root`, Source vazio), enquanto a de verdade era outra, em pasta completamente diferente. Editar a errada é trabalho perdido que só aparece em PIE.
22. 🔴 **CRÍTICO — `set_properties` em asset com CACHE DERIVADO não reconstrói o cache. Crash em runtime, não erro na chamada.** Confirmado da pior forma possível em 06/08/2026 com `UBlendSpace`.
    **O caso:** reescrevi `sampleData` de um BlendSpace de 39 pra 27 amostras via `ObjectTools.set_properties`. As 3 chamadas voltaram `{"returnValue":true}`, o `get_properties` confirmou as 27 amostras novas, o `save_assets` deu certo. **Tudo parecia perfeito.** Em PIE o editor morreu na hora:
    ```
    Assertion failed: (Index >= 0) & (Index < ArrayNum) [Array.h:1339]
    Array index out of bounds: 31 into an array of size 27
    UBlendSpace::GetSamplesFromBlendInput() → UpdateBlendSamples_Internal() → TickAssetPlayer()
    ```
    **Causa:** o `UBlendSpace` guarda uma **grid/triangulação pré-calculada cujos elementos são ÍNDICES para `SampleData`**. Na UI do editor, mexer em amostra dispara `PostEditChangeProperty` → `ValidateSampleData()`/`ResampleData()` e o cache é reconstruído. `set_properties` **grava o array direto e o cache velho sobrevive** — apontando pro layout de 39. Índice 31 era válido antes, virou out-of-bounds depois.
    **A regra:** antes de escrever um TArray via MCP, perguntar **"existe estrutura derivada indexando este array?"**. Se existir, **não escrever via `set_properties`** — é trabalho de UI do editor. Suspeitos conhecidos: `UBlendSpace.sampleData` **e `blendParameters`** (a grid é baked por faixa de eixo), triangulações/grids em geral, LODs, e qualquer coisa com botão "Rebuild"/"Analyse" no editor.
    **O que É seguro no mesmo asset:** propriedades de runtime puro, que não indexam nada — no BlendSpace, `interpolationParam`, `axisToScaleAnimation`, `targetWeightInterpolationSpeedPerSec`, `notifyTriggerMode`. Essas foram escritas no mesmo dia, no mesmo asset, e **não quebraram nada**.
    **Sintoma-assinatura:** "índice N num array de tamanho M" onde **M é exatamente o tamanho que você escreveu** e **N era válido no tamanho antigo**. Se vir isso, é cache derivado, não bug da engine.
    **Se acontecer:** o asset está podre e é uma mina (thumbnail/preview também tica). Repontar quem usa pro asset antigo e **deletar o corrompido** — não tentar consertar por MCP.
21. **Plugins no `.uproject` sem `"TargetAllowList": ["Editor"]` carregam também em builds `-game`/Standalone/empacotados** — incluindo infraestrutura só-de-desenvolvimento tipo plugins de MCP (`ModelContextProtocol`, `AllToolsets`, toolsets customizados). Se o projeto usa MCP pra desenvolvimento, checar se esses plugins têm o `TargetAllowList` restrito a `Editor` (como já é o padrão pra plugins tipo `ModelingToolsEditorMode`) antes de empacotar de verdade — senão o jogo final carrega esse overhead à toa (e no pior caso, tenta subir servidor HTTP/rede sem necessidade nenhuma).

23. 🔴 **`MaterialTools.connect_expressions` ACEITA nome de pino que não existe e volta sem erro** — a ligação simplesmente não acontece. Confirmado em 07/08/2026 montando `M_HUD_RadialFill`.
    **O caso que morde de verdade:** os pinos do node `If` são `"A"`, `"B"`, `"A > B"`, `"A == B"`, `"A < B"`. Qualquer normalização que jogue fora a pontuação (`replace(/[^a-z0-9]/g,'')`, comum pra tolerar espaço duplo e maiúscula) transforma os **três últimos no mesmo `"ab"`** — o script liga os três no primeiro e acha que deu certo. Só aparece no `recompile`: *"(Node If) Missing If ALessThanB input"*. Se o pino faltante fosse opcional, passaria em silêncio.
    **Receita:** normalizar preservando os operadores (`>`→`~gt~`, `<`→`~lt~`, `=`→`~eq~`) e, depois de cada `connect_expressions`, conferir com `get_expression_inputs` que **o índice certo ficou com a fonte certa** (comparar `refPath`) — não basta ver "algo conectado". Mesma regra pra `connect_to_output` → `get_property_input`.
    **Outras 3 coisas confirmadas no mesmo trabalho:**
    - `MaterialExpressionMaterialFunctionCall` nasce **sem pino nenhum**. Os pinos só existem depois de `set_properties` com `materialFunction` = path da função. Ler `get_expression_input_names` logo depois serve de teste de que a função carregou. E os nomes vêm exatamente como estão na função — o FlipBook da engine tem **dois espaços** em `"Animation  Phase (0-1)"`.
    - Nomes de propriedade de expressão são **camelCase-first**: `materialDomain`, `blendMode`, `parameterName`, `defaultValue`, `texture`, `coordinateIndex`, `equalsThreshold`, `r`/`g` (Constant/ComponentMask). Descobrir com `ObjectTools.list_properties`, não chutar do C++.
    - **`CaptureAssetImage` num material de domínio UI devolve thumbnail VAZIO** (xadrez de alpha). Isso **não** quer dizer material quebrado: o `M_HUDImage`, que renderiza o HUD do jogo desde março, devolve exatamente o mesmo xadrez. Antes de concluir qualquer coisa de um thumbnail, capturar um asset **sabidamente bom do mesmo tipo** como controle.
    - 🔄 **CORRIGIDO EM 26/08 — a regra nao e o DOMINIO, e a OPACIDADE.** Montando os materiais do diario eu capturei `M_Diario_Folha` e `M_Diario_Tinta` (os dois `MD_UI`) e **os thumbnails vieram uteis**: dava pra ver a folha virando e a mancha de tinta crescendo, quadro a quadro. O xadrez do `M_HUDImage` **nao era "material UI nao renderiza"** — era o material estando **transparente naquele estado**. 📐 **A leitura certa:** thumbnail de material UI mostra o que o material desenha; se a `Opacity` daquele estado e 0, o resultado *e* xadrez, e esta certo. **Antes de concluir "nao da pra ver", capturar um estado em que o material tem alpha.**
    - ✅ **E com isso o ciclo do item 19d VOLTA A VALER pra material de UI:** criar MICs de sondagem com o parametro em 0/20/40/60/80/100%, capturar as seis, **compor numa tira e olhar**, e apagar as MICs no fim. Script pronto e comentado: `scratchpad/olhar_materiais.js`. ⚠️ **Compor o alpha sobre um xadrez proprio na hora de montar a tira** — sem isso, regiao transparente vira preto e "sem folha" fica igual a "folha preta".

25. 🔴 **A função `FlipBook` da engine EXIGE a textura em `TA_Wrap`. `Clamp` num sprite sheet quebra 56 dos 64 frames — e o sintoma parece bug de ANIMAÇÃO, não de textura.** Confirmado em 07/08/2026.
    **Por quê:** o deslocamento de coluna dela é `floor(NumFrames × fase) / Colunas`, que num atlas 8×8 vai de **0 até 7,875**. Ele conta com o wrap da amostragem pra virar coluna 0..7 de novo. Com `Clamp`, os 8 primeiros frames aparecem (U < 1) e os outros 56 travam na última coluna de texels. **Sintoma: o elemento aparece 0,67s e some 4,67s**, em loop — some muito mais do que aparece, então lê como "sumindo", não como "piscando".
    **A armadilha de raciocínio:** `Clamp` num atlas *soa* certo ("evita vazar a borda pro outro lado"). Só que o vazamento que importa é entre **frames vizinhos**, que é INTERNO ao atlas e acontece igual nos dois modos — quem protege disso é `MipGenSettings = NoMipmaps`. `Clamp` não compra nada e quebra o wrap. **`Wrap` também é o default de import**, ou seja: pôr `Clamp` é sempre uma ação ativa de quebrar.
    **Regra geral que vale além do FlipBook:** antes de "endurecer" um setting de asset por precaução, conferir se alguma coisa **depende do comportamento que você está tirando**. Setting defensivo que ninguém pediu é código novo, e código novo quebra.
    **Método que achou (depois de 2 hipóteses erradas):** ① eliminar a hipótese barata primeiro por MEDIÇÃO, não por leitura de doc — auditar o próprio arquivo (PIL: contar alpha das 64 células de cada sheet) em vez de confiar no "todas conformes" registrado; ② quando isso não achar, **ler a função da engine por dentro** (`get_expressions` + `get_expression_inputs` num loop) em vez de continuar chutando pelo sintoma. A leitura do grafo também matou de graça uma terceira hipótese (que a saída `Alpha` fosse fator de interpolação entre frames — não é, é a alpha da textura).
    **📌 E o meta-aprendizado:** o `--status` do script de setup **não imprimia o address mode**, e foi exatamente por isso que passou batido. **O relatório de um script de config tem que mostrar TUDO que o script escreve** — o campo que você não imprime é o campo onde o bug vai morar.

26. 🔴 **`MaterialTools.delete_expression` num material que está ABERTO numa aba do editor DERRUBA a Unreal.** Confirmado em 07/08/2026: um loop de `delete_expression` (limpeza antes de remontar o grafo) matou o processo no meio; as chamadas seguintes voltaram `ECONNREFUSED`. A aba do material editor continua segurando ponteiro pro node que sumiu.
    **O que salvou:** o crash veio **antes** do `save_assets`, então o `.uasset` em disco ficou intacto — dava pra confirmar comparando o timestamp do arquivo com o horário do crash, e depois relendo o grafo (`get_expressions`) no editor novo. **Não conte com isso.** Antes de qualquer operação destrutiva em asset, ter o `--status` capaz de provar o estado depois.
    **A causa de verdade não foi técnica:** eu rodei um script que **apaga 48 nós e remonta** para mudar **dois números**. A regra da seção 8.4 (*"preferir cirurgia pontual a reescrita completa"*) já estava escrita neste arquivo e eu não a apliquei. **Reconstruir grafo é para criar do zero ou consertar grafo quebrado — nunca para ajustar parâmetro ou religar um pino.** Cirurgia (`set_properties` no nó + `add_expression` + `connect_expressions`) é mais barata, não derruba nada, e ainda deixa o resto do grafo como testemunha de que nada mais mudou.
    **Se o script destrutivo for mesmo necessário:** avisar no cabeçalho pra **fechar a aba do asset** antes de rodar, e localizar os nós por **identidade** (`parameterName`, topologia dos pinos) em vez de por posição no array — assim o script cirúrgico funciona em qualquer versão do grafo.

24. ⚠️ **Git Bash converte argumento que começa com `/` em caminho Windows.** `node script.js /Game/HUD/M_X` chega no script como `C:/Program Files/Git/Game/HUD/M_X` e o MCP responde "Asset not found" — parece bug do servidor, é o shell. Rodar por **PowerShell** (ou `MSYS_NO_PATHCONV=1`) qualquer comando que passe path de Content Browser na linha de comando.

27. 🔴 **PARTICLE SYSTEM do CASCADE (`UParticleSystem`) é CEGO pro MCP — não há como editar emitter/módulo/material dele.** Confirmado em 07/08/2026 tentando deixar `/Game/FX/Fire_Blade` azul. Fatos apurados:
    - **Não existe toolset de Cascade/ParticleSystem** na lista de `list_toolsets` (só `NiagaraToolsets.*`). O Cascade é legado e o MCP nativo não cobre.
    - **O array `Emitters` do sistema não é legível** (`get_properties` → *"the following properties could not be read: Emitters"*; `list_properties` nem mostra). Diferente dos `Notifies` da AnimSequence (item 18e), aqui a reflexão **não expõe** o array, então o resolver **não valida nenhum subobjeto**: emitter, LODLevel, módulo (`ParticleModuleColorOverLife`, `ParticleModuleRequired`, `ParticleModuleParameterDynamic`…) — **todo** refPath `:...` responde **`"is not valid Object for property 'instance'"`**, com ou sem sufixo `_0`, com ou sem outer chain. Testada a matriz inteira (módulo direto sob o asset, sob o emitter, sob emitter.LOD) — zero resolve. **Não é problema de nome; é falta de exposição.** O `ProgrammaticToolset.execute_tool_script` **não ajuda** (sandbox Python sem `unreal`, só `execute_tool` sobre os mesmos toolsets; imports limitados a `datetime, re, time, copy, math, json`).
    - **Onde a cor mora no `Fire_Blade` (mapeado pelo `.uasset` + `MaterialTools`):** o material é `/Engine/Tutorial/SubEditors/TutorialAssets/M_smoke_subUV_blackbody` (**cópia da Engine**, read-only — há uma cópia local editável em `/Game/FX/M_smoke_subUV_blackbody`, mas o sistema **não aponta pra ela**). A cor sai de um nó **`BlackBody`** cujo input `Temp` vem do **`DynamicParameter`** (`get_expression_inputs` confirmou: `temperature ← MaterialExpressionDynamicParameter_0.Temp`) + `ParticleColor` + SubUV. Ou seja **fogo físico por temperatura**: vermelho = temperatura BAIXA empurrada pelo módulo **Dynamic Parameter do Cascade** — que é justamente o subobjeto inalcançável. (BlackBody sozinho satura em branco-azulado no topo, **nunca em azul puro** — azul saturado pede tint no material.) **Confirmado tracejando o grafo:** o emissive é `BlackBody × (SubUV textura)` — **`ParticleColor`/`Color Over Life` NÃO entra no hue da chama** (só opacidade/fade). Mexer em Color Over Life pra azul **não funciona**. O param que alimenta isso é o **`temperature`** do módulo **Dynamic** (feed direto no `BlackBody.Temp`, em Kelvin). **MAS na prática mexer na temperatura é BECO SEM SAÍDA pro azul** (confirmado pelo Henrique 07/08): o `BlackBody` amarra **cor + luminância** — ~2500 = laranja num brilho aceitável, ~15000 = **estoura pra branco**, nunca azul limpo. Emissive do material = `BlackBody × (T_soft_smoke + T_SmokeSubUV_8X8)`, **ambas texturas BRANCO/CINZA** → então **o laranja É o BlackBody**, não há tinta escondida no sistema; `Color Over Life`/`ParticleColor` também não entram no emissive. ⚠️ O material *parece branco na preview* porque o BlackBody só colore em **runtime** (com a temperatura viva da partícula). **Fix real = no MATERIAL, 1 ligação:** o Emissive é um `Multiply`; **desconectar a entrada do `BlackBody` e pôr a cor azul direto** (Constant3Vector/param). Multiplicar azul POR CIMA sem tirar o BlackBody dá `azul × laranja = lama` — tem que **substituir**. Aí o sistema Cascade nem precisa mudar.
    - **`Fire_Blade` tem ZERO referenciadores** (`get_referencers` vazio) — asset solto, ninguém usa ainda, mexer é baixo risco.
---

    - **Rotas pra recolorir (nenhuma é MCP-puro no Cascade):** **(A) manual no Cascade** (o usuário está com ele aberto) — mudar o Dynamic Parameter/Color Over Life ou repontar o material; **(B) converter pra Niagara** (botão direito → *Convert To Niagara System*) → aí vira `NiagaraSystem` e **passa a ser 100% editável por MCP** (`NiagaraToolsets.*` + `MaterialTools`), no espírito "eu configuro"; **(C) usar o BlueFire que já existe** (`/Game/FX/BlueFire/*`, Niagara azul pronto). **Regra geral: FX legado (Cascade) tem que virar Niagara antes do MCP conseguir tocar.**


28. ✅ **NIAGARA É 100% EDITÁVEL POR MCP — e a duração de um FX mora no SISTEMA, não nos emissores.** Confirmado em 09/08/2026 pondo 4s no `P_Energizing_Vick_transformation` (que loopava pra sempre). **Contraponto direto ao item 27:** o que é cego é o **Cascade**; o Niagara tem `NiagaraToolsets.*` completo (`GetSystemSummary`, `GetEmitterTopology`, `GetStackInputData`, `SetStackInputData`, `GetSystemCompileState`, …).
    - 🔑 **A armadilha:** os 3 emissores mostravam `Loop Behavior` (dois em **Infinite**), mas **todos com `Life Cycle Mode = System`** — o que **desliga** o Loop Behavior deles por **static-switch**. Os valores estavam lá e **inertes**. Quem decide é `SystemUpdateScript / SystemState / Loop Behavior + Loop Duration`, com **`emitterName` VAZIO** na referência.
    - ⭐ **O MCP BARROU a tentativa errada, com mensagem útil:** *"Refusing to set input 'Loop Behavior': input is hidden by static-switch / conditional logic and is not currently part of the executing graph. Adjust the parent switch first."* — **confiar nessa recusa**, é sinal de que o input está fora do grafo executando, não de bug.
    - **Forma da referência** (`NiagaraExt_StackItemReference`): `{system:{refPath}, emitterName, scriptName, moduleName, rendererIndex:-1, inputNameStack:[...]}`. Script names válidos: **`SystemSpawnScript`, `SystemUpdateScript`, `EmitterSpawnScript`, `EmitterUpdateScript`, `ParticleSpawnScript`, `ParticleUpdateScript`** (⚠️ **não** é "EmitterUpdate" — o sufixo `Script` é obrigatório, e a mensagem de erro que lista os válidos vem **truncada**).
    - **Shape do valor** — ler primeiro e devolver a mesma forma. Enum: `{struct:{refPath:".../NiagaraExt_StackInputData_Enum"}, value:{enum:{refPath}, enumName:"ENiagara_EmitterStateOptions::NewEnumerator1", displayName:"Once"}}` (**`NewEnumerator0`=Infinite, `1`=Once**). Float: `{struct:{refPath:"/Script/Niagara.NiagaraFloat"}, value:{value:4}}`.
    - ✅ **NÃO cai na armadilha do item 22** (cache derivado): a API do Niagara recompila sozinha. **Verificar com `GetSystemCompileState`** — deu `aggregateStatus: UpToDate`, `bIsStale: false`, `bHasErrors: false`. **Usar `SetStackInputData`, nunca `set_properties` cru num Niagara.**
    - 🔴 **MAS nem todo input é alcançável: CURVA (`ScaleColor` → "Linear Color Curve") e `DynamicMaterialParameters` (Index N Linear Color) voltam `NiagaraExt_StackInputData_Unsupported` com `value: {}`** — o Get devolve vazio e o Set não escreve. Wrappers das tools de leitura: `emitterRef` / `scriptRef` / `rendererRef` / `moduleRef` (não os args crus). `GetEmitterInputValues` devolve `[{moduleName, inputs:[{name, value:{struct,value}}]}]`; scripts: `EmitterSpawnScript`/`EmitterUpdateScript`/`ParticleSpawnScript`/`ParticleUpdateScript` (nem todo emissor tem todos — `Decal_Light_Flash` não tem `EmitterSpawnScript`).
    - 🎆 **CASO REAL RESOLVIDO (11/08): o `/Game/Character/Vick/FX/NS_Explosion` (exemplo da Epic, 8 emissores) FICOU AZUL — via MATERIAL, não via cor de partícula.** As cores de partícula linkam pra `User.Smoke/Dirt Color` (CINZA — smoke/debris já neutros); o laranja é o EMISSIVO dos materiais, que é **BlackBody por temperatura** (`M_SmokeAndFire_Sprites`, temp 1200–7000) — **não vira azul por parâmetro nem por curva** (curva `ScaleColor` volta `Unsupported`; parede do `Fire_Blade`, item 27). ✅ **A SAÍDA: duplicar o material e inverter R↔B no EMISSIVO** (`ComponentMask` isolando B, G, R + dois `AppendVector` → `(B,G,R)`). Laranja (R alto)→azul (B alto), e o núcleo branco-quente (R=G=B) **fica branco** = fogo azul realista, sem chapar. Automatizado em **`Scripts/setup_explosion_azul.js`**. Shapes MCP que destravaram (guardar):
      - `AST.duplicate {path, new_path}` clona master/MI pra pasta da Vick — **originais compartilhados ficam intactos** (outro Niagara que usa os mesmos materiais segue laranja; texturas nunca tocadas).
      - MI reparent: `ObjectTools.set_properties {instance:{refPath}, values: JSON.stringify({parent:{refPath: masterNovo}})}`.
      - `M_SmokeAndFire_Sprites` usa **Material Attributes** (`bUseMaterialAttributes=true`) → o emissivo NÃO está em `MP_EmissiveColor`; achar o nó **`BlackBody`** por `get_expressions`, varrer consumidores com `get_expression_inputs` e **reconectar o consumidor pro swap**. `M_Sparks` tem emissivo limpo em `MP_EmissiveColor` → `connect_to_output` direto. `M_SimpleDebris` não tem emissivo (detrito neutro, pulado).
      - 🔴 **Repontar material do renderer: `NiagaraToolset_System.SetRendererData {renderer:{system,emitterName,rendererIndex}, rendererData:{propertyValues: JSON.stringify(pv)}}`** — `rendererData` é `{propertyValues:<STRING>}` (não o objeto cru → dava "could not convert to UStruct"), e tem que mandar o `propertyValues` **INTEIRO** (lido do `GetRendererData`) com só o `Material.refPath` trocado. Mandar parcial `{Material}` **não aplica e NÃO erra** (silencioso). Wrappers de leitura: `GetEmitterInputValues/GetRendererData` usam `emitterRef`/`rendererRef`.
      - 🔴 **Trocar o material do renderer NO ASSET não atualiza o ator VIVO do nível** (confirmado 11/08 — ficou laranja no viewport com os dados já certos: asset certo, renderers azuis, swap ligado, `GetSystemCompileState` = `UpToDate`). Um `UNiagaraComponent` já rodando resolveu os materiais no spawn e **não re-resolve** só porque o asset mudou. Fix: **Reset** (Niagara Utilities), reabrir o nível, ou **Play** (instância nova nasce certa; o jogo empacotado sempre nasce do asset, então lá é azul). ⚠️ Diagnostico: se os DADOS batem e o visual não, é **instância viva stale**, não bug de material.
      - 🎨 **Default de User Parameter (cor): `AddUserVariables` faz UPSERT** (mesmo nome = atualiza o default, não duplica — conferir que a contagem de user vars NÃO cresce). `variablesToAdd:[{name:'User.Dirt Color', type:{classStructOrEnum:{refPath:'/Script/CoreUObject.LinearColor'}}, defaultValue:{struct:{refPath:'/Script/CoreUObject.LinearColor'}, value:{r,g,b,a}}}]`. ⚠️ **Os R/G/B do color picker da Unreal são LINEAR** (o campo "Hex sRGB" é o gamma-encoded) — gravar os números lineares direto no `LinearColor`.
      - 📌 Existe uma azul pronta mas é **1 sprite só** (`/Game/FX/BlueFire_Explosion/NS_BlueFire_Burst_Explosion`), sem o porte da NS_Explosion.

29. 🔴 **`save_assets` pode voltar SEM ERRO e o asset seguir DIRTY — e o teste em STANDALONE lê do DISCO, não da memória do editor.** Confirmado em 09/08/2026: escrevi `SwingFXRotation` num notify, `save_assets` não reclamou, e o Henrique testou e disse "não mudou nada". `is_dirty` depois: **`true`**. Ele testa em **Standalone** (título da janela: `[NetMode: Standalone 0]`), que é **processo separado** e carrega o `.uasset` do disco — então asset sujo = ele testa a **versão antiga**, sem nenhum sinal de erro.
    - 🔑 **O sintoma engana:** parece que a mudança "não funcionou" (e o instinto é mexer no valor de novo, ou achar que falta recompilar). **Não é o valor, é o save.**
    - ⚠️ **`IsPIERunning` NÃO detecta Standalone** — é outro processo. O guard de "pare o Play" dos scripts passa direto enquanto ele está jogando.
    - **Suspeito nº1:** a **aba do asset aberta** no editor segurando o objeto (mesma família do item 26). Fechar a aba e rodar de novo resolve.
    - ✅ **Receita:** depois de todo `save_assets`, **verificar `is_dirty` e re-salvar**; se continuar sujo, **falhar alto** mandando fechar a aba. Implementado em `Scripts/setup_foice_notify.js`. **Vale pra qualquer script que escreve asset** — em PIE-in-editor o dirty não incomoda (usa a memória), em Standalone quebra silenciosamente.
    - 📌 Script pronto e comentado: **`Scripts/setup_niagara_transform_loop.js`**.
    - 🔴 **ADENDO 22/08 — `is_dirty` sozinho NÃO decide, e por duas razões:** ① com a **aba do asset aberta em modo de edição** (Cloth Paint, por exemplo) ele continua **`true` mesmo depois de um save que gravou de verdade**; ② o segundo `save_assets` volta `true` **sem reescrever o arquivo**. Medido criando o socket `Scythe_R` no `Vick_Medium_Foice`: `is_dirty` = `true` nas duas rodadas, e o `.uasset` tinha mtime novo.
    - ✅ **A prova que NÃO mente é o DISCO, não a flag.** Duas checagens, ambas de 1 s e ambas fora do editor:
      ```bash
      ls -la --time-style=full-iso Content/<caminho>.uasset   # o mtime avançou?
      grep -qa "NomeDoQueFoiEscrito" Content/<caminho>.uasset  # o valor está no binário?
      ```
      O `grep -a` no `.uasset` acha nome de socket, de property e de asset referenciado — é o mesmo truque do item 34. **Falhar alto por `is_dirty` sozinho gera alarme falso**; o script deve avisar e mandar conferir o mtime.
    - ⚠️ **Schema: `save_assets` e `is_dirty` recebem STRING PURA** (`asset_paths: ["/Game/..."]` e `asset_path: "/Game/..."`), **não `{refPath}`** como o `ObjectTools`. Mandar `{refPath}` volta o schema esperado no lugar do valor — e como o retorno vira texto, um `if (resultado)` lê a **mensagem de erro como `true`**.

30. 🔴 **`ObjectTools.get_properties` FALHA A CHAMADA INTEIRA se UM campo da lista não puder ser lido — então um lote MISTO reporta tudo como ausente.** Confirmado em 11/08/2026: pedi 8 properties de uma CDO num só `get_properties`; as 4 novas (C++ ainda não compilado) derrubaram a chamada, e o script imprimiu **"o C++ NÃO FOI COMPILADO"** pras outras 4 — que estavam **compiladas e no ar**. Eu ia mandar o usuário fazer um build que ele **já tinha feito**.
    - 🔑 **O sintoma engana na direção mais cara:** "ausente" fica indistinguível de "existe mas não é legível" e de "o vizinho da lista falhou". A mensagem de erro até lista os campos, mas quem lê o resumo do script não vê isso.
    - ✅ **Receita: UM `get_properties` POR CAMPO quando o lote pode ser misto** — checagem de estado, relatório de `--status`, qualquer coisa que roda antes E depois de um build. Custa alguns ms e não mente. Lote grande só quando **todos** os campos com certeza existem.
    - 📌 Outras causas de "could not be read" no mesmo formato: property que **perdeu os flags de edição** (`bFireOnBeginPlay`, virou legado — esperado, não é erro) e tipos que o toolset não serializa.
    - 🧰 Implementado em **`Scripts/setup_menu.js`** (seção 3), com o rótulo `(nao existe -> falta compilar)` por campo.
    - 🔎 **Como decidir a dúvida em 10s:** ler o timestamp da **DLL do módulo** (`Binaries/Win64/UnrealEditor-<Modulo>.dll`) contra o do fonte, e sondar **uma** property por chamada. Foi isso que provou o build.
    - 🔴 **PAGA DE NOVO EM 13/08, no `setup_dash.js` recém-escrito.** Pedi `AnimData` + 3 tempos + 4 properties novas do duplo-toque num lote só; as 4 novas (C++ não compilado ainda) derrubaram a chamada e **o `--status` morreu inteiro** — justo no estado em que ele é mais útil, que é *antes* de compilar, pra saber o que falta. Eu tinha até escrito no comentário do script que "property que não existe volta `undefined`". **Volta erro.**
      🔑 **Por que reincidiu:** o item estava escrito num arquivo que **só abre sob demanda**, e eu não abri antes de escrever um script novo. A regra virou linha na tabela de **armadilhas ativas do `CLAUDE.md`** (nº 20) — que é o único arquivo auto-carregado. Documentar onde ninguém lê é o mesmo que não documentar.
      ✅ **Padrão que ficou:** dois lotes explícitos, `BASE` (o que sempre existe) e `NOVO` (o que depende do último build), o segundo em `try/catch` — o script funciona dos dois lados do compile e ainda **diz** de que lado está.

31. ✅ **DÁ pra CRIAR subobjeto `Instanced` por MCP — mandando o refPath da CLASSE.** Descoberto em 13/08/2026 pondo um `UInputModifierDeadZone` no `IMC_Default` (não existe tool de "criar objeto"; `ObjectTools` só tem get/set/list/reset/get_class/search_subclasses). Numa property marcada `Instanced` — `modifiers`, `triggers`, qualquer `TArray<TObjectPtr<UFoo>>` instanciado — escrever `{"refPath": "/Script/Modulo.MinhaClasse"}` faz o servidor **instanciar o subobjeto sozinho**, com o outer certo, e devolver `/Game/Pasta/Asset.Asset:MinhaClasse_0` na releitura. Depois é `set_properties` normal nesse path pra configurar os campos.
    - 🔴 **Mandar a CDO NÃO funciona** (`.../Default__MinhaClasse`): *"is not a subobject of the property owner for instanced property 'Modifiers'"* — a mensagem é boa e diz exatamente o que ele quer.
    - ⚠️ **Cada escrita da classe cria um subobjeto NOVO** (`_0`, `_1`, `_2`…). Script idempotente tem que **reusar** o que já existe (achar o refPath com `.includes('MinhaClasse')` no array antes de escrever) — senão o asset vira depósito de órfãos, um por rodada.
    - 📌 **Conferir os VALORES fora do `if` que escreve o array.** O array pode estar idêntico e o campo do subobjeto ter sido mexido na mão no editor; quem é dono da property confere toda rodada.
    - 🔎 Vale como resposta ao item 19 ("criar asset quando não há tool"): pra **asset** é `DataAssetTools.create`; pra **subobjeto dentro de um asset**, é isto.

32. ⚠️ **Campo de STRUCT: escreve em PascalCase, LÊ em camelCase.** Confirmado em 14/08/2026 escrevendo `Cards` (array de `FTutorialCard`) num ator do nível: mandei `{"Imagem":{"refPath":"..."}}`, o `set_properties` **aceitou e gravou certo**, e o `get_properties` devolveu `{"imagem":{...}}`. Meu relatório lia `c.Imagem` e imprimiu **"(vazio)" nos 6 cards** — passei perto de "consertar" um write que estava correto.
    - 🔑 **A regra que fecha os dois casos:** property de **topo** é PascalCase (`Cards`, `CardImage`, `DefaultKeyMappings`); campo **dentro de struct** volta camelCase (`imagem`, `mappings`, `lowerThreshold`). O `list_properties` mostra o schema em camelCase — é ele que diz a verdade sobre a **leitura**.
    - ✅ **Receita:** helper que tenta as duas grafias (`c[Nome] ?? c[nome]`) em todo relatório de `--status`. Custa uma linha e mata a classe inteira de susto.
    - 📌 Vale a pena reparar em qual foi o erro real: **o dado estava certo no asset e a MINHA leitura estava errada.** Antes de reescrever, dumpar o valor **bruto** — foi o que separou "não gravou" de "não sei ler".


33. ✅ **RECOLORIR NIAGARA DE PACK: antes de duplicar material, CONFERIR SE O MATERIAL É NEUTRO.** Confirmado em 19/08/2026 pondo o `NS_Spark_02_HIT` (TwinBladesBundle) vermelho. O reflexo depois do item 28 (`NS_Explosion`) é "cor de FX mora no material" — **e nem sempre mora**. Os 4 materiais do TwinBlades (`M_FX_DefaultSparks/Glow/Modulate`, `MI_FX_RefSprite`) puxam **`ParticleColor`** e não têm nenhuma constante de cor no grafo, então **a cor inteira é `InitializeParticle → Color` dentro do sistema** — recolorir = 4 `SetStackInputData`, **zero material duplicado, zero risco pros outros ~24 Niagaras do pack**.
    - 🔎 **O teste que decide em 1 chamada:** `MaterialTools.get_expressions` no material do renderer. Se aparece `MaterialExpressionParticleColor` e **não** aparece `Constant3Vector`/`VectorParameter`/`BlackBody`, o material é neutro → a cor é da partícula. Se aparece `BlackBody` (temperatura) ou constante de cor, aí sim é o caso do item 28 (duplicar + inverter no emissivo).
    - 🎨 **Cor de partícula de pack costuma ser HDR** (ex.: `0, 125, 500`): o canal dominante estoura o bloom e vira núcleo branco. Pra trocar o hue **preservando o efeito**, mover o valor dominante de canal e deixar os outros no piso — `0,125,500` (azul) → `500,0,0` (vermelho carmim) mantém luminância, saturação e o mesmo núcleo branco-quente.
    - 🔴 **Cuidado com `NiagaraParameterCollection` compartilhada:** nesse pack todo emissor tem `Color → HueShiftLinearColor → Hue` **linkado** em `NPC.NewNiagaraParameterCollection.GlobalHue` (o `NPC_GlobalColor`, referenciado por **~25 sistemas** + um `WBP_ColorControl`). Mexer no NPC repinta o pack inteiro. Pra isolar **um** sistema, escrever um literal por cima do link: `SetStackInputData` com `{struct:{refPath:'/Script/Niagara.NiagaraFloat'}, value:{value:0}}` no `inputNameStack:['Color','Hue']` **substitui o link** (a releitura volta sem `linkedVariable` — confirmar por aí).
    - 📌 `GetDynamicInputChain` é a tool que abre o que `GetEmitterInputValues` mostra como `DynamicInput` opaco: é ela que revela que o `Color` do `NE_Sparks` é um `MakeCustomLinearColorFromBool` com **`True Color`/`False Color`** dentro (stack de 2 níveis: `['Color','True Color']`).
    - 📌 `GetScriptStackTopology` antes de escrever: `GetEmitterInputValues` devolve **o mesmo conteúdo pra qualquer `scriptName`**, então ele não serve pra saber onde o módulo mora de verdade.
    - 🔴 **NÃO DÁ PRA CONFERIR O RENDER DE UM NIAGARA POR MCP.** `CaptureAssetImage` recusa `NiagaraSystem` (*"Asset type does not support image capture"*), `OpenEditorForAsset` + `CaptureEditorImage` mostra o editor mas o preview de um **burst** já terminou, e **não existe tool de restart/loop do preview** (reescrever o mesmo valor não re-dispara). Conferência de FX é **dele**, no editor — reportar o que foi verificado (valor lido de volta, `GetSystemCompileState`, `is_dirty`) e dizer com todas as letras que o visual não foi visto.

34. 🔴 **APAGAR OU RENOMEAR UMA `UPROPERTY` APAGA O VALOR DELA EM TODOS OS ASSETS — calado, no primeiro load depois do build.** Pago em 20/08/2026 trocando o `ImpactFX` (único) do `AnimNotify_MeleeHit` por duas `TArray`. Eu tinha **levantado quem usava** antes de escrever o C++ — mas a varredura foi `get_referencers` em **3** sistemas de partícula da pasta do personagem, e eu tratei isso como "varredura do projeto". Ficaram de fora **9 anims** cujo `ImpactFX` apontava pra FX de **outras pastas** (o pack, os inimigos): 4 chutes do combo pesado + 5 anims de inimigo, incluindo uma faísca que o usuário tinha acabado de configurar. Todas perderam o valor no recompile.
    - 🔑 **O sintoma é NADA.** Não há erro, warning, nem asset sujo: a property simplesmente não existe mais no `UClass`, o valor serializado é ignorado no load e o painel abre vazio. Quem não estava procurando não vê.
    - ✅ **A varredura certa é pelo ASSET APONTADO, não pela pasta:** `find_assets {folder_path:'/Game', name:''}` → filtrar os candidatos (`NS_*`, `P_*`, `SoundWave`, o que for o tipo da property) → `get_referencers` em **cada um** → filtrar quem é do tipo dono da property. Foram ~200 chamadas e 40 s; teria evitado tudo.
    - ✅ **DÁ PRA RECUPERAR DEPOIS DO ESTRAGO, e a janela é "enquanto o asset não for re-salvo":** o `.uasset` em disco ainda tem a name table com o **nome da property antiga** e os **imports** dos assets que ela referenciava. `grep -a "ImpactFX" arquivo.uasset` + `grep -ao "NS_[A-Za-z0-9_]*"` no mesmo arquivo reconstrói o par *"tinha a property"* + *"apontava pra este FX"* sem parser nenhum. Foi assim que os 9 voltaram.
      - ⚠️ **Limite:** a name table guarda cada nome **uma vez**, então ela prova que *algum* objeto do arquivo tinha a property — **não em qual** deles. Numa anim com 2 notifies do mesmo tipo, o binário não desempata; assumir e **avisar** (ou perguntar) é mais honesto que fingir precisão.
      - ⚠️ **A janela fecha sozinha:** qualquer `save_assets` (inclusive o do próprio script de migração) reescreve o arquivo **sem** a property antiga. Levantar a evidência **antes** de escrever.
    - 📌 **Alternativa que evita o problema todo:** manter a property velha no header (sem `EditAnywhere`, só serializável) até a migração ter rodado, e só então apagá-la. Custa um build a mais e não depende de varredura perfeita — vale quando a property já está espalhada em asset que não se sabe mapear.
    - 🧰 Caso concreto e tabela final: `Scripts/setup_impact_fx_duplo.js` + [SISTEMA_COMBATE.md](SISTEMA_COMBATE.md) → *"FX de impacto do `MeleeHit`"*.
    - ✅ **O CONTRARIO E SEGURO, e vale saber pra nao reconfigurar a toa: ACRESCENTAR uma `UPROPERTY` num `USTRUCT` NAO apaga nada.** Medido em 21/08: o `FDicaEstiloV02` foi configurado em 3 instancias do nivel, **depois** ganhou 5 campos novos (e perdeu 2), e no primeiro load pos-build **todo valor escrito antes sobreviveu** — os campos novos vieram com o default do construtor do struct, os removidos sumiram sem levar nada junto. A serializacao e por delta contra o default, entao campo que nao existia simplesmente nao estava no arquivo.
      - 📌 **Consequencia pratica:** depois de um build que so ACRESCENTA campo, **nao ha o que rodar de novo** — basta conferir por `get_properties` que os novos vieram com o default esperado. Re-rodar o script "por garantia" so gasta tempo e reabre a janela de erro.
      - ⚠️ Isto **nao** vale pra renomear: renomear e apagar + criar, e cai no caso de cima.

35. 🔴 **`set_properties` num STRUCT faz MERGE — campo que você não manda SOBREVIVE com o valor antigo.** Escrever um `TArray` de struct **não** substitui cada elemento por um objeto novo: os campos ausentes no JSON ficam como estavam. Parece óbvio escrito assim, e não é na hora — a leitura mental de `set_properties({Cards: [...]})` é "esta é a lista agora".
    - 🔬 **Caso medido (21/08/2026, dicas v02):** o `TutorialCardTrigger_0` tinha 2 cards v01 com `ImagemPad` preenchida (`Andar_PAD`, `Soco_e_chute_PAD`). O script reescreveu a lista com os cards v02 (`walk`, `Run`), que **não têm** arte de controle e por isso não mandavam o campo. Resultado: **`walk` herdou `Andar_PAD` e `Run` herdou `Soco_e_chute_PAD`** — a dica de *correr* ficou mostrando um *soco* no controle.
    - 🔴 **Por que passaria batido:** o `ArteDoCard()` só olha a `ImagemPad` **quando o jogador está no controle**. No teclado a tela sai perfeita. Só apareceria num teste de pad, depois de o assunto já estar fechado.
    - ✅ **A regra:** **todo campo opcional vai EXPLÍCITO — com valor ou com `'None'`, nunca omitido.** Omitir significa *"mantenha o que estava"*, que quase nunca é a intenção quando se está reescrevendo uma lista inteira.
    - 🔎 **Como pegar:** o `--status`/releitura tem que **imprimir os campos opcionais**, inclusive os vazios. Foi o `· PAD: Andar_PAD` no relatório do `setup_tutorial_cards.js` que entregou isto antes de virar bug em jogo — relatório que só mostra o que foi escrito não prova nada sobre o que sobrou.
    - 🧰 Caso concreto: `Scripts/setup_tutorial_cards.js` + [SISTEMA_DICAS.md](SISTEMA_DICAS.md).

36. ⚠️ **`refPath` de ASSET precisa do sufixo do OBJETO (`Pacote.Objeto`) — so o caminho do pacote e recusado.** Pago em 23/08/2026 apontando a malha do `AObjetoDestrutivel`: mandei `/Game/.../Caixa_Energia_quebravel` e voltou *"is not a valid object path for property 'StaticMesh'"*. O certo e `/Game/.../Caixa_Energia_quebravel.Caixa_Energia_quebravel`.
    - 🔎 **Por que despista:** o `save_assets` e o `find_assets` querem o caminho do **pacote** (sem sufixo), e a mensagem de erro nao diz que o que falta e o sufixo — ela diz que o objeto nao existe, que e exatamente o que se ve quando o path esta *errado*. Da pra perder tempo conferindo se o asset existe.
    - ✅ **A regra:** `find_assets`/`save_assets` = **pacote**. `refPath` dentro de `set_properties` = **`Pacote.Objeto`**. Classe C++ ja segue isso (`/Script/Modulo.Classe`) — e o mesmo formato.

37. 🔴 **Property de objeto VAZIA volta como a STRING `"None"` — que e TRUTHY em JS, e mata todo `|| '(VAZIO)'` do relatorio.** Pago em 23/08/2026 no `setup_destrutiveis.js`: a auditoria imprimiu um educado `NiagaraQuebra : None` no lugar do alerta vermelho de campo nao preenchido.
    - 🔑 **Fica na funcao que encurta o path, nao em cada `console.log`:** `const n = ...; return n === 'None' ? '' : n;`. Espalhar `!== 'None'` por 6 linhas de relatorio e onde uma delas sempre fica pra tras.
    - 📌 Irmao do item 32 (camelCase): as duas fazem o **relatorio mentir dizendo que esta tudo certo/vazio**, que e pior que erro — erro para o script, relatorio errado orienta a proxima decisao.

38. ⚠️ **`SetRendererData` recebe `renderer`, mas `GetRendererData` recebe `rendererRef` — os dois nomes NAO batem.** Pago em 23/08/2026 montando o `NS_Palete_Quebra`: o getter aceitou `rendererRef`, o setter recusou com *"input param 'renderer' is required"*. 🔑 **Como descobrir schema sem adivinhar: chamar a tool com `{}`.** O servidor devolve o **JSON Schema inteiro** no erro (nomes, tipos e `required`). E sonda de um tiro, nao tentativa cega — e distingue *"Unknown tool X"* (nao existe) de *"input param Y is required"* (existe).

39. 🔴 **NAO EXISTE tool pra ligar/desligar EMISSOR de Niagara.** `SetEmitterEnabled`, `SetEmitterEnabledState`, `EnableEmitter`, `SetEmitterState` — todas voltam *"Unknown tool"* (sondadas em 23/08/2026).

    - ✅ **O contorno certo e `Spawn Count = 0`** no `SpawnBurst_Instantaneous` do emissor: valor autorado legitimo, emissor nao nasce particula nenhuma, custo ~zero. Nao e gambiarra — e o que um artista faria na UI.
    - ⚠️ **So funciona em emissor que TEM modulo de spawn.** O `GetEmitterTopology` mostra `emitterUpdateScript.modules` vazio em alguns (`Decal_Light_Flash` do pack de explosao) — nesses nao ha por onde zerar por MCP.
    - 📌 **`Spawn Count` costuma ser DYNAMIC INPUT**, nao literal: no `NE_Debris` e um `RandomRangeInt`, entao o `inputNameStack` vira `['Spawn Count','Minimum']` / `['Spawn Count','Maximum']`. Ler antes com `GetStackInputData` e o que revela isso — escrever direto em `['Spawn Count']` trocaria o dynamic input por um literal e mataria a variacao.
    - 🧰 `stackInputRef` exige **todos** os campos (`system`, `emitterName`, `scriptName`, `moduleName`, `rendererIndex`, `inputNameStack`); pra input de modulo, `rendererIndex: -1`.

40. ⚠️ **`ExtendedBounds`/`Bounds` de uma `UStaticMesh` NAO sao legiveis por `get_properties`** — as duas sao recusadas (*"GetObjectProperties on '…' (StaticMesh…"*). `list_properties` so mostra `positiveBoundsExtension`/`negativeBoundsExtension`, que sao **extensoes** e vem zeradas: elas nao dizem nada sobre o tamanho nem sobre onde esta o pivo. Pago em 24/08/2026 tentando calcular o `FXOffset` do `AItemDeVida` a partir do centro da malha. 🔑 **Consequencia pratica:** posicionar FX em relacao a uma malha **nao da pra derivar por MCP** — ou se mede no editor a mao, ou se semeia um numero e se marca como chute. Nao inventar precisao que nao existe.

41. 🔴 **`AssetTools.duplicate` recebe `path`/`new_path` como STRING — e devolve `false` EM SILENCIO quando recebe `{refPath}`.** Nao lanca, nao avisa: `returnValue: false` e pronto. Pago em 26/08/2026 duplicando o `NS_Smoke_Plume` — o script imprimia *"duplicado"* duas rodadas seguidas e **nao havia asset nenhum** no Content. 🔑 **Toda tool que devolve `bool` tem que ter o retorno CHECADO** — a ausencia de excecao nao e sucesso. ⚠️ O `setup_explosion_azul.js` passa `{refPath}` aqui e **so nao quebra porque os masters dele ja existem** (ele testa `exists` antes e pula): se alguem apagar os masters, aquele script falha calado.

42. ⚠️ **Toolsets do Niagara (`NiagaraToolsets.*`) — o mapa, levantado em 26/08/2026.** `NiagaraToolset_System`: `GetSystemSummary` (nome + **userVariables com os defaults** + emissores, o melhor ponto de partida) · `GetEmitterTopology` (`emitterRef:{system, emitterName}`) · `Get/SetStackInputData` · **`AddUserVariables`** (o param e **`variablesToAdd`**, nao `userVariables`; e ele **faz upsert**, entao serve pra EDITAR o default de um user param que ja existe) · `GetModuleInputValues` · `AddModule`/`RemoveModule`/`SetModuleEnabled` · `AddRenderer`/`SetRendererData`. `NiagaraToolset_Component`: `GetUserVariables` (le os OVERRIDES de uma instancia no nivel) · `SetVariable`. 🔑 **`GetUserVariables` no COMPONENTE e a forma de ler uma referencia visual que o Henrique montou no mapa** — foi assim que a cor da fumaca da Vick saiu do ator dele em vez de ser chutada de um print.

43. 🔴 **Passo de script escrito como operacao RELATIVA nao e idempotente — e neste projeto isso quebra a regra do "topo do arquivo e a fonte da verdade".** Pago em 26/08/2026: *"metade do tempo de vida"* virou `valor * 0.5` no script, e a 2a rodada cortou pela metade **de novo** (3-12 → 1,5-6 → 0,75-3). 🔑 **Fonte da verdade e um valor que, reaplicado, da nele mesmo.** O certo e gravar o ALVO absoluto (`1.5`/`6`) e deixar o original so no comentario, pra "metade" continuar verificavel.

44. 🔴 **No AnimGraph, o type_id PRE-LIGADO `Animation|Sequences|Play'<Anim>'` so existe se o ACTION DATABASE daquele grafo ja indexou a anim — e numa AnimBlueprint recem-criada ele pode nao ter indexado.** Pago em 26/08/2026: a ABP nova da Bailarina ofereceu **uma** anim (de outra pasta, com `Skeleton=None`) e recusou **todas** as dela com *"does not exist"* — mesmo com as anims no skeleton certo, confirmado pela tag `Skeleton` de cada uma. Nao e problema de asset nem de skeleton: e cache de indice, o mesmo fenomeno do item sobre funcao recem-criada. ✅ **Receita que nao depende de indice:** criar o no **generico** `Animation|Sequences|SequencePlayer` e apontar a anim na property — `set_properties` com `{node:{sequence:{refPath:'/Game/.../Anim.Anim'}}}`. ⚠️ **Mandar so `sequence`** (o merge de struct do item 35 preserva o resto do `node`); mandar o objeto inteiro com um campo de nome errado faz a chamada falhar **depois** de ja ter aplicado os campos validos — o no fica meio escrito e o erro nao diz isso.

45. ⚠️ **`create_node` que falha no meio deixa NO ORFAO no grafo, e o seu teste de "ja montado" provavelmente nao ve isso.** Se a checagem de idempotencia olha a LIGACAO final (ex: "o Root tem entrada?"), um no criado antes da falha nao conta como montado — e a rodada seguinte cria **duplicata**. Pago em 26/08/2026: o `Slot` da Bailarina nasceu, o `Play` falhou, e a 2a rodada ia criar um segundo `Slot`. 🔑 Antes de criar, `find_nodes` e **reaproveitar por tipo** o que ja estiver la.

46. 🗑️ **DA PRA APAGAR ATOR DO NIVEL — `SceneTools.remove_from_scene({actor:{refPath}})`** (devolve `bool`; item 41 vale: **checar o retorno**). E 🆕 **`ActorTools.get_label({actor})` le o ROTULO do Outliner direto do ator** — o item 35 dizia que `ActorLabel` nao sai por `get_properties` (verdade, e editor-only) e concluia que `find_actors({name:<rotulo>})` era *"o unico caminho"*; **nao e**. Levantado e usado em 29/08/2026, retirando o trigger `Tuts_Esquiva` do `L_Armazem`. 🔴 **A pegadinha:** `get_label` num ator que **ja saiu do nivel** devolve **string VAZIA, nao erro** — quem testa existencia so pelo `catch` reporta *"ainda no nivel, rotulo ''"* sobre um ator apagado (mesma familia do item 37). **Vazio = nao existe.** 🔑 **Doutrina pra apagar ator por script:** nome de ator da UE e **RECICLAVEL** (um bloco duplicado amanha pode nascer com o nome do que voce retirou), entao conferir a identidade em **dois** campos — nome **e** rotulo — e deixar o apagar atras de uma flag explicita. Exemplo montado: o bloco `RETIRADOS` do `Scripts/setup_tutorial_cards.js` (`--apagar-retirados`).

---

## 5. Receitas / técnicas confirmadas

### 5.1 Ragdoll temporário num Character (voa, cai, depois levanta e volta ao normal)

1. `CharacterMovementComponent`: `DisableMovement`.
2. Cápsula: `SetCollisionEnabled(NoCollision)`.
3. Mesh: `SetCollisionProfileName("Ragdoll")` + `SetSimulatePhysics(true)` (no componente inteiro — não confundir com a versão parcial "AllBodies" da armadilha 4.4).
4. `AddImpulse` no **mesh** (não na cápsula), `bVelChange=true`.
5. **Ao recuperar:** a cápsula (raiz do ator) não se move durante o ragdoll — só o mesh (componente filho) voa fisicamente de verdade. Antes de desligar a física, `SetActorLocation` pra onde o mesh realmente está (+ meia-altura da cápsula, via `GetScaledCapsuleHalfHeight`) — senão o ator "teleporta" de volta pro ponto de origem assim que a física desliga.
6. Desligar física do mesh, cápsula de volta pra `QueryAndPhysics`, mesh de volta pra `NoCollision` (ou o profile original dele), `SetMovementMode("MOVE_Walking")`.

Ragdoll **permanente** (personagem morre e fica no chão pra sempre) é a mesma receita sem os passos 5-6 de recuperação.

### 5.2 Tocar uma animação em reverso (efeito "levantar" a partir de uma anim de queda/morte)

`Animation|Montage|PlaySlotAnimationAsDynamicMontage` com `InPlayRate=-1.0` **e** `InTimeToStartMontageAt=GetPlayLength(anim)`. Sem o segundo parâmetro, a montagem começa do frame 0 e "termina" instantaneamente ao tentar tocar pra trás a partir do zero — o pulo do gato é começar já no final.

### 5.3 AnimGraph via MCP — o que dá e o que não dá

**Funciona:** `create_node` dentro do AnimGraph de um AnimBlueprint **já existente** cria nós de anim de verdade (`Slot`, `LookAt`, `Transform(Modify)Bone`, `TwoBoneIK`, `BoneDrivenController` etc. — `find_node_types` no AnimGraph lista o que dá pra criar). Pinos de pose são tipados "Pose Link Structure" (espaço local) ou "Component Space Pose Link Structure" (controles esqueléticos tipo LookAt) — precisa de um nó de conversão Local↔Component entre um Slot e um controle esquelético, e **`connect_pins` não insere essa conversão sozinho**, tem que criar na mão (`Animation|ConvertSpaces|LocalToComponent`/`ComponentToLocal`). O `EventGraph` do AnimBP é um grafo K2 normal — `read/write_graph_dsl` funcionam nele igual em qualquer Blueprint.

**Não funciona:** criar o **asset** AnimBlueprint do zero (`BlueprintTools.create` com `asset_type=/Script/Engine.AnimBlueprint` falha — não tem parâmetro de skeleton-alvo, e AnimBP exige um). Duplicar+retargetar também não rola (`get/set_properties` num path de AnimBP resolve pro CDO, que não tem `TargetSkeleton`). `read_graph_dsl` no AnimGraph **volta vazio** (nós de anim não são K2) — usar `find_nodes`/`get_node_infos`/`create_node` em vez disso.

**Divisão de trabalho:** o usuário cria o AnimBlueprint vazio (botão direito no Skeleton → Anim Blueprint, ~10s, isso já define o skeleton certo) — depois disso o MCP constrói o AnimGraph inteiro + EventGraph + atribui no mesh (`set_properties` `AnimClass` no `SkeletalMeshComponent`).

### 5.3b `AsyncLoadingScreen` (plugin Marketplace) — deixar o timer ser puramente config, sem Blueprint

Pra segurar uma tela de loading por um tempo mínimo (dar folga pro streaming de textura), a tentação é usar `bWaitForManualStop=True` + chamar `StopLoadingScreen` de algum `EventBeginPlay`. **Isso é desnecessariamente frágil** — depende de uma cadeia de nós sobreviver a qualquer edição futura do grafo (já quebrou silenciosamente numa sessão real, sem erro nenhum, só voltando o sintoma de "loading infinito").

**Alternativa correta, 100% config, zero Blueprint:** `bWaitForManualStop=False` + `MinimumLoadingScreenDisplayTime` **positivo** (não `-1`). Lendo o loop de espera em `DefaultGameMoviePlayer.cpp::WaitForMovieToFinish`, com `bEnforceMinimumTime=true` (= Minimum≥0) e `bWaitForManualStop=false`, o terceiro termo da condição do `while` sozinho já governa tudo: o loop roda exatamente `MinimumLoadingScreenDisplayTime` segundos e fecha sozinho, **independente** de `bAutoCompleteWhenLoadingCompletes`. O comentário do próprio header do plugin (`bWaitForManualStop`) confirma: só é preciso chamar `StopLoadingScreen` manualmente se `bWaitForManualStop=true` — com `false`, um `MinimumLoadingScreenDisplayTime` positivo já é o mecanismo de segurar a tela. Manter `bAllowEngineTick=True` (senão o streaming não avança durante a espera).

### 5.4 Vídeo em UMG via Media Framework, sem nenhum asset pré-criado

O MCP não tem como criar assets `MediaPlayer`/`FileMediaSource`/`MediaTexture` no Content Browser (sem tool genérica de "criar asset de classe arbitrária"). Alternativa que funciona — montar tudo em runtime dentro de um `EventBeginPlay`, usando `UMediaComponent` (que cria sozinho seu próprio par MediaPlayer+MediaTexture, sem precisar de asset):

1. `Game|AddComponentbyClass` (`:Class "/Script/MediaAssets.MediaComponent"`) → cast com `Utilities|Casting|CastToMediaComponent`.
2. `Game|ConstructObjectfromClass` (`:Class "/Script/MediaAssets.FileMediaSource"`) — cria a media source sem asset pré-existente.
3. `Media|FileMediaSource|SetFilePath` (**não** `Class|FileMediaSource|SetFilePath`, que crasha o compilador) com **path absoluto**. Path relativo só resolve certo pra um FileMediaSource que é um asset salvo de verdade — um construído em runtime (sem "arquivo dono") resolve relativo contra o diretório do **executável do Editor**, não o `Content/` do projeto.
4. `MediaComponent.GetMediaPlayer()` → `SetLooping(true)` → `OpenSource(fileSrc)`. `PlayOnOpen=true` é o default do `MediaPlayer` — **não** chamar `Play()` manualmente logo depois de `OpenSource` no mesmo frame (dá erro "rate not supported", abrir é assíncrono).
5. **Mostrar a MediaTexture num `Image` do UMG é a parte chata:** `SetBrushFromTexture` é hard-typed pra `UTexture2D`, e `UMediaTexture` não herda dele — não aceita. **Fix (padrão oficial da Epic):** criar um Material simples (domínio UI, `TextureSampleParameter2D` → Emissive), instanciar dinamicamente em runtime (`CreateDynamicMaterialInstance`), jogar a MediaTexture nele via `SetTextureParameterValue` (aceita `UTexture` genérico), aplicar no Image via `SetBrushFromMaterial` (aceita qualquer `MaterialInterface`).
6. **`PlayOnOpen` não confiável pra disparar o play sozinho:** mesmo com vídeo abrindo certo (log WMF chega em "Topology Ready"), o "Session Started" pode nunca disparar. Fix que funciona: chamar `Play()` **todo Tick** (guardado por `IsValid` no componente, sem nada depois do IsValid no mesmo bloco) em vez de uma vez só — `Play()` é idempotente quando já tocando, e leva ~2 tentativas pra sessão aceitar.

### 5.5 Medir posição/tamanho real de uma textura de UI pra calibrar layout

`EditorAppToolset.CaptureAssetImage` renderiza qualquer asset como PNG base64. Pra achar a bounding box real de uma cor/elemento dentro da textura (útil pra calibrar clip masks, barras de progresso etc.): decodificar o PNG (inflate + unfilter manual, sem lib) e procurar pixels da cor dominante esperada (ex.: canal vermelho bem mais alto que verde/azul pra achar uma barra vermelha) em vez de depender de alpha (thumbnails geralmente vêm com fundo opaco).

### 5.6 👁️ VER a tela do editor — o agente não precisa pedir print (27/08)

🔑 **Descoberta que muda o método:** além do `CaptureAssetImage`, o `EditorAppToolset` tem
**`CaptureEditorImage`** (a janela inteira do editor, como o usuário vê) e **`CaptureViewport`**
(só o viewport do nível, sem gizmo/outline). Os dois devolvem `{mimeType, data}` com PNG base64.
**Durante o PIE, `CaptureEditorImage` pega o jogo rodando.** Ou seja: em qualquer frente visual dá
pra *olhar* em vez de descrever número e esperar o usuário conferir.

📌 Empacotado em **`Scripts/olhar.js`** (`editor` · `viewport` · `asset` · `abrir`), que salva em
`Saved/Olho/`. Pra ampliar um pedaço do print e ler detalhe, `System.Drawing` via PowerShell
(crop + upscale bicúbico) resolve sem instalar nada.

🔴 **`abrir` (= `OpenEditorForAsset`) deixa a ABA aberta e não existe tool de fechar.** Aba aberta em
modo de edição desfaz escrita por baixo ao salvar — fechar antes de rodar `setup_*` naquele asset.

### 5.7 Limites medidos nessa mesma frente (não retestar)

| tentativa | resultado |
|---|---|
| `EditorAppToolset.SearchCVars` | **só LÊ** (nome, help, valor). Não existe tool de *escrever* cvar. 🆕 **Mas dá pra rodar comando assim mesmo — ver 5.8**: digitar no console é ação de UI |
| `ConfigSettingsToolset` | só seções de **Project/Editor Settings** (`ListContainers` → Editor · InputBinding · Project). Console variable não está lá |
| `ProgrammaticToolset.execute_tool_script` | Python **sandboxado**: só `execute_tool()` + `{json, math, datetime, copy, re, time}`. **Não importa `unreal`** — serve pra batelar chamadas, não pra alcançar reflexão |
| `CaptureAssetImage` num **PhysicsAsset** | *"Asset type does not support image capture"* — pra ver corpo de colisão é `OpenEditorForAsset` + `CaptureEditorImage` |
| `ObjectTools.get_properties` em `lodData` de um `ClothingAssetCommon` | **falha**. É `UPROPERTY()` sem flag de edição, e o `list_properties` só devolve `physicsAsset` e `clothConfigs`. Dado **por vértice** (MaxDistance/Backstop) é inalcançável por MCP — é Cloth Paint, manual |
| Blend mode de material | não há tool. Vem no **asset registry**: `AssetTools.get_asset_tags` (param `asset_path`) devolve `BlendMode`. Em Material **Instance** a tag não vem — tem que ler o `Parent` da tag e consultar o pai |

### 5.8 🎮 RODAR COMANDO DE CONSOLE — o `SlateInspectorToolset` dirige a UI do editor (27/08)

🔑 **A conclusão "não dá pra setar cvar por MCP" estava errada, e o erro foi de categoria:** não
existe tool de *console*, mas existe tool de **UI**. O `SlateInspectorToolset` tem `Observe`,
`Snapshot`, `Click`, `Type` (com `submit`), `PressKey`, `FillForm`, `SelectOption`, `Drag`,
`Screenshot`, `Windows`. Ou seja: **qualquer coisa que se faça clicando no editor, o MCP faz** —
inclusive digitar na caixa **Cmd** da barra de status.

```
Observe {ref:""}  →  Snapshot {ref:""}          // acha o `menu` da barra de status (y > 800)
Observe {ref:"w1", maxDepth:60}                 // cobertura profunda daquela janela
Snapshot {ref:"m1"}  →  textbox [ref=tb3]       // a caixa Cmd
Type {ref:"tb3", text:"p.Chaos.DebugDraw.Enabled 1", submit:true}
```

🔴 **DUAS ARMADILHAS, as duas medidas:**
① **A primeira linha digitada é engolida.** O autocomplete do console abre junto com o foco e come
o Enter. A mesma string voltou `false` na 1ª tentativa e `true` na 2ª. **Mandar duas vezes.**
② **Os `ref` não são estáveis entre sessões** — `tb3` foi o desta; noutra é outro. Sempre
redescobrir pelo `Snapshot`, nunca fixar no código.
🔑 **E depois RELER com `SearchCVars`.** `Type` devolve sucesso mesmo quando o Enter morreu no
autocomplete — sem a releitura a escrita mente calada. Empacotado em `Scripts/olhar.js --ligar N`.

🔴 **③ A caixa da barra de status tem MODO — `Cmd` ou `Python`** (o combobox à esquerda dela, `co10`
na sessão de 27/08). Se estiver em **Python**, tudo que for digitado ali é executado como Python:
uma cvar vira `SyntaxError` no log e **nada acontece no editor**. Aconteceu de verdade em 27/08 (com
um `node …` que o Henrique colou ali). ✅ A releitura por `SearchCVars` pega isso — é mais uma razão
pra ela não ser opcional. 📌 Se as cvars não pegarem, conferir o modo antes de suspeitar de outra
coisa.

⚖️ **E a lição de fluxo:** ele trabalha **dentro do editor**, não num terminal. Comando que eu
consigo rodar por MCP, eu rodo — dar um bloco `bash` pra ele é empurrar um passo manual pra alguém
que está com o console da Unreal aberto na frente.

📌 **Consequência maior que a cvar:** isso vale pra tudo que só existe na UI — botão de janela de
asset, menu de contexto, campo de painel que não tem property exposta. Antes de concluir *"o MCP não
alcança X"*, checar se X é alcançável **clicando**.

---

## 6. Nomes de parâmetro que não são óbvios de primeira

A mensagem de erro sempre diz o nome certo (o schema completo vem no corpo do erro) — mas economiza uma chamada saber de antemão:

| Tool | Parâmetro certo | Não é |
|---|---|---|
| **`BlueprintTools.create`** | **`folder_path` + `asset_name` + `asset_type`** — e o **`asset_type` é a CLASSE PAI**, como objeto `{refPath: "/Script/Modulo.Classe"}`. Ex.: criar a `WBP_Loading` = `{folder_path:"/Game/HUD", asset_name:"WBP_Loading", asset_type:{refPath:"/Script/UE_KARMA_SA_IIII.LoadingScreenWidget"}}` | `asset_path` + `parent_class` (o nome "asset_type" engana: **não** é o tipo do asset, é o pai) |
| `BlueprintTools.add_function_graph` | `graph_name` | `name` |
| `BlueprintTools.add_function_param` | `param_type` | `type_name` (esse é só do `add_variable`) |
| `BlueprintTools.create_node` | `pos` (IntPoint `{x,y}`, obrigatório) | `position` |
| `BlueprintTools.connect_pins` | `output_pin` + `input_pin` (PinID completo: `direction`+`index_id`+`node`, igual ao que `get_node_infos` retorna) | `pin_a`/`pin_b` |
| `BlueprintTools.find_nodes` | `title` obrigatório (`""` lista todos; o match parece ser de título exato, não substring) | omitir |
| `BlueprintTools.read_graph_dsl`/`find_nodes` etc. | `graph` = object path completo (`/Game/Pasta/BP.BP:EventGraph`) | `asset_path` separado do nome do graph |
| `ObjectTools.get/set/list_properties` | `instance` | `object` |
| `ObjectTools.set_properties` | `values` = **string JSON** (`"{\"Prop\": {...}}"`) — aceita structs aninhados parciais | objeto JSON direto |
| `AssetTools.save_assets` | `asset_paths` | `assets` |
| `AssetTools.find_assets` | `folder_path` + `name` obrigatórios (`name` é substring). 🔴 **devolve array de STRING** (caminho de pacote, sem `.Objeto`) — ver §6.1a | `query` · array de objeto com `refPath` |
| `ActorTools.set_actor_transform` | `xform` | `transform` |
| `SceneTools.find_actors` | precisa `name`, `tag`, `collision_channels` preenchidos (podem ser `""`/`[]`) mesmo filtrando só por `actor_type` | — |
| `EditorAppToolset.CaptureViewport` | `captureTransform` precisa ser passado (`{}` serve pra usar a câmera atual) | omitir o parâmetro |

🔴 **`AssetTools.exists` deu FALSO NEGATIVO (12/08) — não confiar nele pra decidir "criar ou não".**
Ele devolveu "não existe" para uma BP que **existia**, e o `create` seguinte abortou com
*"already exists"*. Testado com o caminho do **pacote** (`/Game/BP/BP_VickFala`) **e** com a
referência do objeto (`...BP_VickFala.BP_VickFala`) — os dois falharam. Não investiguei o formato
certo do retorno; **`find_assets` já estava provado e resolve**:
```js
const r = await call(AST, 'find_assets', { folder_path: '/Game/BP', name: 'BP_VickFala' });
const existe = (r.returnValue || []).length > 0;
```
⚠️ **Por que isso é pior do que parece:** falso negativo faz o script tentar recriar e **abortar toda
vez que rodar** — ou seja, um script idempotente deixa de ser idempotente, que é justamente a
propriedade que todos os scripts daqui dependem.

Nota: quando um parâmetro obrigatório falta, a mensagem de erro devolve o **schema JSON completo** do tool — mais barato errar uma vez e ler o schema do que chamar `describe_toolset` (payload gigante).

### 6.1 🧩 Componentes numa BP por MCP — as 4 armadilhas pagas em 31/08

Criar uma Blueprint com componentes **funciona por MCP e não precisa de compile do usuário**
(`BlueprintTools.create` + `ActorTools.add_component`, cujo `owner` aceita **a Blueprint**, não só um
ator do nível). Mas quatro coisas mordem, e **três delas são silenciosas**:

| # | Armadilha | O que acontece |
|---|---|---|
| **a** | 🔴 **`find_assets` devolve array de STRING**, não de objeto | O retorno é `["/Game/Pasta/Asset"]` — **caminho de PACOTE, sem o `.Objeto`**. Ler `.refPath` de uma string dá `undefined`, o script conclui *"não existe"* e o `create` seguinte estoura com **`already exists`**. Irmão exato do falso negativo do `exists` (§6): mata a idempotência |
| **b** | 🔴 **`add_component` com nome já usado NÃO reclama** | Ele cria o componente com o **nome default da classe** (`Box`, `Arrow`) em vez do nome pedido. Duas rodadas do mesmo script deixaram **4 componentes onde deviam existir 2**, sem uma linha de erro. ⇒ ler `get_components` antes, e **apagar o que sobrar** |
| **c** | 🔴 **COR vai em 0–1, nunca em 0–255** | Mandar `{r:40,g:200,b:90,a:255}` num `FColor` (`ShapeColor`, `ArrowColor`) grava **`{1,1,1,1}` — branco** — e `set_properties` devolve **`true`**. Dois portais que deviam ser verde e laranja saíram idênticos, e só a releitura pegou |
| **d** | ⚠️ **CDO e componente têm caminhos DIFERENTES** | Adivinhar custou 3 rodadas. Ver a tabela abaixo |

📐 **Os dois caminhos, e nenhum é o `bpPath` cru:**

| Quem | Caminho | Quem aceita |
|---|---|---|
| a **Blueprint** | `/Game/Pasta/BP_X.BP_X` | `create`, `compile_blueprint`, `add_component{owner}` |
| a **CDO** | `/Game/Pasta/BP_X.Default__BP_X_C` | **`ActorTools.get_components`** |
| o **componente** | `/Game/Pasta/BP_X.BP_X_C:Comp_GEN_VARIABLE` | **`ObjectTools.get/set_properties`** |

✅ **E o que NÃO é armadilha, testado explicitamente:** escrever no componente **sobrevive ao
`compile_blueprint`** — set → read (10/250/150) → compile → read (10/250/150). A armadilha 2
(*"não propaga sem compilar"*) vale pra CDO da BP, **não** pro template do componente.

🚫 **`CaptureAssetImage` não fotografa Blueprint** (*"Asset type does not support image capture"*),
igual Physics Asset. Pra conferir componente de forma, resta **ler os números de volta** — e ler
**todos**, não um: foi só relendo `ShapeColor` que a armadilha **(c)** apareceu.

📌 **Receita que ficou (`Scripts/setup_portais.js` é o exemplo vivo):**
```js
const pkg   = bpPath.split('.')[0];
const cdo   = `${pkg}.Default__${nome}_C`;                       // get_components
const refDe = n => ({ refPath: `${pkg}.${nome}_C:${n}_GEN_VARIABLE` });  // set_properties
```

---

## 7. Lidando com respostas grandes

`describe_toolset` inteiro, `get_connected_subgraph` de função grande, ou uma captura de imagem podem estourar o limite de tokens de uma resposta — nesses casos o resultado vem salvo num arquivo `.txt` (path informado no erro) em vez de retornar direto. Pra extrair informação específica sem estourar o contexto:

- **Achar um nome/valor específico:** `Grep` no arquivo com `-o` (só a parte que casa) em vez de ler o arquivo inteiro.
- **Achar um `type_id` específico e sua contagem de ocorrências:** grep com padrão amplo tipo `.{200}TermoBuscado.{100}` e `-o` pra pegar contexto ao redor sem precisar de `-C` (que não funciona bem em texto de uma linha só).
- **Decodificar uma imagem base64 grande:** extrair só o valor do campo `"data":"..."` via string slicing (não parsear o JSON inteiro com libs pesadas) e decodificar localmente.
- Regra geral: **nunca tentar ler esses arquivos gigantes inteiros de uma vez** — sempre por partes ou via busca direcionada.

---

## 8. Workflow recomendado

1. **Pedido tipo "não sei por que X não funciona":** ler as funções/grafos envolvidos primeiro (`read_graph_dsl`/`get_node_infos`), formar hipótese concreta, **só então** propor o fix — não editar às cegas. Se o usuário pedir explicitamente pra avaliar antes de alterar, parar mesmo depois de achar a causa e esperar confirmação dele. **Se o sistema depende de nós construídos numa sessão anterior, re-ler o grafo antes de debugar config/engine** — uma edição posterior pode ter substituído a cadeia silenciosamente, e o sintoma imita perfeitamente um bug de configuração.
2. **Trabalho de 3+ passos:** usar task tracking (`TaskCreate`/`TaskUpdate`) — ajuda a não perder o fio em sessões longas com muitas chamadas MCP.
3. **Depois de qualquer write/create/connect:** `compile_blueprint` → verificar (`get_node_infos` nos nós centrais, `find_nodes` conferindo contagem esperada de nós) → `IsPIERunning` (se `true`, **não salvar**, avisar o usuário) → `save_assets`.
4. **Preferir cirurgia pontual a reescrita completa** em qualquer função que já tem lógica de verdade (ver seção 3.6) — o risco de acumular órfãos ou perder algo silenciosamente é maior que o custo de alguns `create_node`/`connect_pins` a mais.
5. **Documentar o que foi descoberto** — se o projeto tem um arquivo de histórico (tipo `COWNAPPED_STATUS.md`), registrar causa raiz + fix + pendências de calibração lá. Se a descoberta for uma técnica/armadilha **genérica de MCP/UE** (não específica da feature), ela pertence a este arquivo, não ao histórico do projeto.
