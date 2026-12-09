# Cavaleiro das Cinzas — gerador de arte v0.3.7

Primeiro protótipo de arte esquelética original. scripts/generate_knight.py usa Blender 4.2 LTS em processo separado e gera geometria low-poly de armadura, capacete, visor, placas, tabardo, manoplas, botas e cinco materiais básicos (aço, ferro escuro, latão, tecido e couro). Esqueleto de 18 ossos, grupos de vértices rígidos por placa. Espada e escudo separados, com pivô para encaixe nas mãos. Não usa arquivos ou código do BDO. Materiais são cores e parâmetros metálico/roughness, não texturas PBR pintadas. Os clipes são animações originais com poses-chave; ainda não são captura de movimento, retarget, skinning suave ou arte realista profissional.

## Gerar no PC
Instalar Blender 4.2 LTS se necessário (https://www.blender.org/download/lts/4-2/). Na raiz do projeto, ajustar o caminho conforme a instalação:
```powershell
cd D:\Jogos\ShadowReborn
git pull --ff-only origin main
$Blender = "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe"
& $Blender --background --python-exit-code 1 --python .\scripts\generate_knight.py
python scripts/content_pipeline.py ContentInbox/knight_original_v1/manifest.json
python -m unittest discover -s scripts -p "test_content_pipeline.py" -v
```
O script recusa rodar em interface aberta ou sobrescrever a pasta de saída. Se uma execução falhar, mover a pasta parcial para outro nome antes de tentar novamente. Não apaga arquivos existentes. Não executar com o projeto de trabalho aberto no Blender.

## Saída esperada
ContentInbox/knight_original_v1/ (ignorado pelo Git): knight.fbx, knight_sword.fbx, knight_shield.fbx, 13 FBX de animação (idle, walk, run, guard, basic_1, basic_2, basic_3, q, e, f, r, dodge, death), knight_source.blend editável, manifest.json. O manifesto informa proveniência original e mapeia mesh, clipes e acessórios. São 16 FBX no total. Não são assets já gerados nesta sessão: o ambiente atual não possui Blender nem Unreal para executar e verificar os arquivos.

## Importação e teste no Editor
1. Executar Validate-Windows.ps1 com o Editor fechado. O build e os dez testes de C++ continuam obrigatórios. O script Python agora inclui seis testes de manifesto.
2. Importar o manifesto via [CONTENT_PIPELINE.md](CONTENT_PIPELINE.md). Mesh esquelético antes das animações. Nas importações de clipes FBX escolher o Skeleton criado pelo knight.fbx, não gerar um esqueleto diferente. Conferir escala aproximada de 1,86 m, orientação, origem dos pés, normais, materiais e grupos de vértices. A conversão FBX/UE pode exigir ajuste.
3. Criar o Data Asset conforme [HERO_VISUALS.md](HERO_VISUALS.md), mapear todos os 13 clipes. ImpactPhase .5 para ataques (pose de contato no ponto médio da animação). Verificar importação de cada clipe in-place, sem root motion. Para mão direita, escolher hand_r; esquerda, hand_l. A espada e escudo têm pivôs no ponto de encaixe, mas a rotação/offset devem ser ajustados na pose real do Editor.
4. Ajustar Location, Rotation e Scale do perfil; habilitar VisualCatalog somente após revisão. Primeiro usar Single Node, depois AnimBP opcional.
5. Testar prévia, corrida, guarda, todos os ataques, rolamento, morte, câmera e fallback das quatro classes restantes. Medir FPS. Salvar recursos revisados e versionar apenas após conferência; o .blend e FBX de staging ficam locais.
6. Registrar resultado, imagens, problemas de peso, orientação e clips no STATUS e BUGS. Não avançar para outros personagens até validar este.

## Referência de API
Blender FBX export operator: https://docs.blender.org/api/current/bpy.ops.export_scene.html . O script foi escrito para Blender 4.2 LTS; sua execução e importação ainda não foram verificadas.
