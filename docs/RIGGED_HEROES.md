# Heróis rigged — preparação para Unreal (experimental)
Pacote externo: ShadowReborn_Herois_Rigged.zip (aproximadamente 15 MB). Extrair a pasta ShadowReborn_Rigged. Contém 11 GLBs, 18 ossos e 13 clipes por arquivo. A validação numérica local confirmou pesos normalizados, índices de ossos, matrizes inversas de bind, quaternions e tempos dos clipes. Não confirma aparência, deformações, importação ou execução Unreal. Código Python de geração e relatório JSON incluídos no ZIP. Arte original, sem serviço externo.

## Preparar FBX
Na raiz da branch art/modular-heroes, com Editor fechado:
```powershell
$Blender = "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe"
& $Blender --background --python-exit-code 1 --python .\scripts\stage_rigged_heroes.py -- "C:\Arte\ShadowReborn_Rigged"
python scripts/content_pipeline.py ContentInbox/rigged_heroes_v1/manifest.json
```
Script de conversão experimental, não executado nesta sessão (Blender ausente). Gera 70 FBXs (5 meshes equipados e 65 clipes), 5 fontes .blend e manifesto; recusa pasta de saída existente. Se falhar, preservar pasta parcial e registrar traceback. Os GLBs têm módulos separados e materiais; FBX pode exigir correção de texturas. Pesos rígidos na armadura e blend preliminar nos joelhos/pescoço. Capa sem física, arco sem animação de corda, clipes procedurais. Não há root motion horizontal. Verificar escala, pivôs, orientação e qualidade das poses.

## Unreal
1. Executar os gates atuais. Usar import_in_editor de scripts/content_pipeline.py com o manifesto gerado (ver CONTENT_PIPELINE.md), importando mesh esquelético antes dos clipes e escolhendo o mesmo Skeleton para todos os 13 clipes por classe. Armas já fazem parte dos meshes equipados; não anexar cópias estáticas.
2. Após revisão, no console Python do Editor (ajustar caminho):
```python
import runpy
runpy.run_path(r"D:\Jogos\ShadowReborn\scripts\create_rigged_visual_catalog.py")["create_review_catalog"]()
```
O helper tenta criar DA_HeroVisuals_RiggedReview em pasta isolada, sem sobrescrever, salvar ou ativar. Verifica existência e skeleton dos clipes e root motion; nomes refletidos e APIs Python precisam ser conferidos no Editor 5.8. Se falhar, configurar manualmente conforme HERO_VISUALS.md.
3. Conferir perfil, escala, materiais, todos os clipes, prévia, câmera, colisões, LAN e FPS. Salvar catálogo revisado, configurar VisualCatalog em DefaultGame.ini somente após validação e incluir pasta de personagens no cook. Não ativar agora. Preservar fallback.
4. O duelista é a segunda montagem do mesmo cavaleiro; GLB rigged disponível, mas o catálogo tem um perfil por classe. Seleção de loadout em runtime não implementada. A montagem padrão é guardião. Não modificar classes nem habilidades.

Branch experimental, main intacta. Nenhum .uasset foi criado. Unreal e Blender não disponíveis neste ambiente; testes locais pendentes.


## Importação automatizada experimental
Com a branch atualizada, UE 5.8 compilado e fechado, Blender 4.2 instalado e ZIP local:
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Install-RiggedHeroes.ps1 -Package "$env:USERPROFILE\Downloads\ShadowReborn_Herois_Rigged.zip" -Knight Guardiao
```
Usar -Knight Duelista para equipar a variante alternativa na instalação (não é troca durante a partida). Se necessário indicar -Blender e -UnrealEditor com caminhos completos. O instalador executa staging e commandlet Python do Unreal com FBX legado; importa cinco meshes e 65 clipes, usando o Skeleton da classe e verificando ausência de root motion. Salva catálogo de revisão, registra comprovante em Saved/ContentPipeline/rigged_import_result.json e log RiggedImport.log. Não sobrescreve assets e não ativa catálogo automaticamente. Falha parcial exige revisão dos diretórios antes de tentar novamente; não apaga conteúdo. Não executado no Windows/Blender/UE neste ambiente. O PythonScriptPlugin é recurso do Editor, não serviço externo pago. Depois do teste visual, salvar/revisar o catálogo e configurar VisualCatalog em DefaultGame.ini para /Game/ShadowReborn/Characters/DA_HeroVisuals_RiggedReview.DA_HeroVisuals_RiggedReview, conforme HERO_VISUALS.md.
