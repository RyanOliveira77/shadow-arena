# Apresentação inicial 3D — v0.3.13
Menu principal offline: personagem do catálogo ou fallback procedural, painel lateral escuro com dourado e cena à direita. Lobby: preview centrado, seleção F1–F5. Câmera com oscilação limitada de yaw/pitch, distância e FOV interpolados. Seis componentes estáticos decorativos locais (base, colunas, travessa e banners), criados apenas em preview standalone, sem colisão; destruídos ao restaurar câmera de gameplay. Sem novos assets, partículas, música, cenário realista ou mouse no menu. Conta, navegador LAN e controles mantêm fundo opaco. Teste de matemática MenuPresentation, não executado. Validar em 1280x720/1920x1080, inspeção da cena, todas classes, ida/volta menu/lobby/conta/partida, câmera e FPS. Próxima etapa de UI: layout compartilhado com hit tests e foco/cursor, mantendo atalhos. Não atribuir realismo ou ganho de FPS sem verificação.


## Menu inicial v0.3.19

Jogar offline e Multiplayer LAN ocupam as duas ações principais. Controles e Conta ficam lado a lado no grupo secundário, com perfil resumido abaixo. Teclado e clique acionam os mesmos comandos de antes. As imagens conceituais foram reconstruídas fora do Unreal e o carregamento ainda não tem tela própria.

Para a vitrine, importe o FBX fornecido como **Static Mesh** na pasta **/Game/ShadowReborn/Menu** com o nome **SM_SR_MenuKnight**. Revise escala, orientação e materiais do Guardião. A referência em DefaultGame.ini aponta para esse caminho. Se o mesh estiver ausente, aparece o cavaleiro procedural. Na seleção de classe e em partida vale o fluxo normal de aparência. Confirme o cook dessa pasta para a build Windows.


## Direção visual v0.3.20

A vitrine evoca um observatório-forja em ruínas. Basalto escuro, cobre envelhecido e pátina verde organizam o palco e a interface, com marfim para o texto. No lobby, as cinco classes ficam numa faixa horizontal, liberando o centro para o personagem 3D. O painel lateral traz passiva e Q/E/F/R sem sobrepor o personagem. A tela inicial mantém as duas ações de jogo. Use o mesmo vocabulário de materiais para a futura tela de carregamento.

Importe **T_SR_Observatorio.png** como Texture2D em **/Game/ShadowReborn/Menu** com o nome **T_SR_Observatorio**. A referência em DefaultGame.ini habilita a imagem no menu e na tela de troca de mapa. O menu ancora o recorte no lado do Guardião. O carregamento preserva a proporção da arte e exibe “Carregando mapa” enquanto o MoviePlayer estiver ativo. Em ausência da textura, o menu usa o palco 3D e o carregamento usa fundo escuro e texto.

A janela só cobre operações de troca/carregamento de mapa. Uma rodada que começa no mapa já aberto segue seu fluxo normal. Não há atraso artificial, porcentagem simulada ou tela forçada no PIE. Antes de empacotar para Windows, confirme legibilidade em 720p, tamanho das áreas clicáveis e enquadramento. No Standalone, confirme que o carregamento fecha ao chegar no mapa.


## Menu e carregamento v0.3.21

O menu usa um retrato do Guardião dentro do observatório, em destaque à direita. Importe **T_SR_GuardiaoForja.png** como Texture2D em **/Game/ShadowReborn/Menu/T_SR_GuardiaoForja**. O carregamento continua mostrando a vista exterior **T_SR_Observatorio**, com o Guardião chegando à forja. Se o retrato estiver ausente, o menu usa a vista exterior. Se as duas imagens estiverem ausentes, a vitrine 3D permanece no menu.

A seleção mostra vida base, tipo de alcance e recarga das habilidades, usando os valores existentes da classe. Conferir alinhamento das linhas mais longas, especialmente no Arqueiro em 720p.
