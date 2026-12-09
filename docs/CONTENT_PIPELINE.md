# Pipeline de conteúdo — Shadow Reborn (desenvolvimento)

## Referências fornecidas
Os ZIPs bdo-data-extractor-main(1).zip (237 arquivos) e PAZ-Unpacker-main(1).zip (49 arquivos) foram inspecionados sem executar seu código. O primeiro lê dados de uma instalação BDO e exporta JSON, ícones e mapas; o segundo lê PAZ e oferece exportação de modelos/rigs/animações. Não há modelos de jogo nesses ZIPs (o segundo inclui apenas imagem da interface).
- bdo-data-extractor: LICENSE.md permite uso/estudo/modificação não comerciais; não concede direitos sobre dados/assets da Pearl Abyss.
- PAZ-Unpacker: MIT nas modificações do fork; o README informa que o código original não foi publicado com licença. Não concede direitos sobre assets do jogo.
- Compatibilidade Shadow Arena não demonstrada. Não incorporamos código dos extratores, arquivos de jogo, dados extraídos ou executáveis; não executamos as ferramentas. Podemos usá-las externamente para fins permitidos, com autorização do conteúdo.
- Referências técnicas: https://github.com/idevelopthings/bdo-data-extractor e https://github.com/sibercat/PAZ-Unpacker. O fluxo próprio adota dados estruturados e a separação mesh/esqueleto/clipes/texturas.

## Ferramenta própria
scripts/content_pipeline.py valida manifesto JSON (schema 1), proveniência declarada e aprovação explícita, caminhos confinados a ContentInbox, formatos, limites de tamanho, referências de clipes e faixas de atributos. Não verifica juridicamente a licença, não analisa a estrutura binária e não transforma dados de BDO diretamente. Gera Saved/ContentPipeline/import_plan.json e item_catalog.csv. Os exemplos são originais, não mudam os atributos C++ em partida.

No PowerShell, na raiz do projeto:
```powershell
python -m unittest discover -s scripts -p "test_content_pipeline.py" -v
python scripts/content_pipeline.py tools/content_pipeline/example.json
```
Para novos recursos, colocar arquivos autorizados em ContentInbox (ignorado pelo Git), copiar example.json para ContentInbox/manifest.json e acrescentar entradas. Exemplo de asset de mesh: id "knight_mesh", kind "skeletal_mesh", file "knight.fbx", creator, license, source e approved_for_project:true somente quando houver direito de uso. Texturas .png/.tga; mesh estático .fbx/.obj; mesh esquelético e animações .fbx. Cada personagem referencia um mesh pelo ID e um mapa animations com IDs de idle/walk/run/basic_1/basic_2/basic_3/q/e/f/r/dodge/death. Assets e IDs precisam existir; nenhuma exigência de que todos os clipes estejam presentes nesta fase.
```powershell
python scripts/content_pipeline.py ContentInbox/manifest.json
```

## Importação no Editor
Habilitar Python Editor Script Plugin na Unreal, se disponível; reiniciar. Abrir projeto correto, fora de PIE, salvar trabalho. No console Python:
```python
import runpy
pipeline = runpy.run_path(r"D:\Jogos\ShadowReborn\scripts\content_pipeline.py")
pipeline["import_in_editor"](r"D:\Jogos\ShadowReborn\ContentInbox\manifest.json")
```
A importação é interativa, em pastas novas /Game/ShadowReborn/Imported/<id>, sem substituir recursos existentes nem salvar automaticamente. Selecionar o tipo de importação e o esqueleto correto nas opções FBX; revisar mesh, escala, normal maps, materiais, LOD e animações antes de salvar. Se cancelar ou falhar, pode haver importações parciais ainda não salvas; não apagar assets automaticamente. O AssetImportTask/AssetTools é a API documentada da Unreal; funcionamento na instalação 5.8 ainda precisa ser testado.
Próxima etapa: ligar SkeletalMesh, AnimBlueprint e montages aos heróis, com retarget e materiais PBR, depois DataTables aprovadas para gameplay. O catálogo CSV é intermediário, não uma DataTable runtime pronta. Sem mudança nas regras de vigor, níveis, mapa ou rede.

## Integração com o personagem
Depois de importar e revisar os arquivos, configurar o [catálogo visual de heróis](HERO_VISUALS.md) da v0.3.5. O manifesto de ingestão não gera o Data Asset automaticamente.

## v0.3.7
Manifesto aceita guard, right_hand e left_hand (IDs de static_mesh). [Gerador original do cavaleiro](KNIGHT_GENERATOR.md) usa esse formato; a importação permanece interativa e exige Skeleton comum. Novo teste cobre essas referências, ainda não executado nesta sessão.
