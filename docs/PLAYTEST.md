# Primeiro playtest — 0.0.1

## Requisitos
- Unreal Engine 5.6 como referencia inicial (se outra versao estiver instalada, informar antes de converter).
- Visual Studio 2022 com Game development with C++, MSVC v143 e Windows SDK compativeis com a UE 5.6.
- Git e Git LFS.

## Windows
1. No Git Bash, execute git lfs install e git clone https://github.com/RyanOliveira77/shadow-arena.git.
2. Abra ShadowReborn.uproject e aceite compilar os modulos se solicitado. Se falhar, feche o editor, gere os arquivos de projeto (menu do botao direito no uproject) e compile ShadowRebornEditor em Development Editor / Win64.
3. No Editor, File > New Level > Basic. Salve o mapa em Content/Maps/PrototypeArena.
4. Confirme em World Settings que GameMode Override esta como None ou ShadowGameMode. Confirme a existencia de Player Start acima do piso; adicione um se necessario.
5. Em Project Settings > Maps & Modes, selecione PrototypeArena como Editor Startup Map e Game Default Map. Salve.
6. Pressione Play e clique dentro da janela.

## Controles
- WASD: movimento relativo a camera.
- Mouse: rotacao da camera.
- Espaco: salto.
- Shift esquerdo: corrida enquanto pressionado.
- Esc: sair do Play no editor.

## Criterios de aceite
- [ ] Compilacao sem erro.
- [ ] Personagem provisório visivel, aparece acima do piso.
- [ ] Movimento nas quatro direcoes e camera funcional.
- [ ] Salto retorna ao piso.
- [ ] Corrida aumenta velocidade e soltar Shift restaura velocidade.
- [ ] Camera nao atravessa obstaculos com colisao.
- [ ] Registrar FPS e erros observados.

O prototipo utiliza formas simples, sem animacoes, combate, mapa salvo ou multiplayer. Mapeamento de entrada classico e nativo para nao depender de assets binarios nesta fase; Enhanced Input podera substituir essa configuracao depois. Nenhum teste de compilacao foi executado neste ambiente.
