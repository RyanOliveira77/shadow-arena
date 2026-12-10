# Cinco heróis modulares — preparação de arte (experimental)
Pacote externo ShadowReborn_Herois_Modulares.zip, criado proceduralmente sem serviços de geração. Contém GLBs base, equipados e módulos, com arte original. Não versionar o ZIP ou os GLBs de staging. Modelos estáticos, sem rig ou clipes prontos; quatro novos conjuntos reabertos como malhas, sem teste visual ou Unreal. Cavaleiro: um corpo, guardião espada/escudo e duelista duas espadas. Lutador: manoplas; assassino: adagas; mago: cajado; arqueiro: arco e aljava. As escolhas visuais são protótipos, não mudanças de gameplay. Aproximadamente 7–8 mil triângulos por novo conjunto equipado.

## Preparação local
1. Extrair o ZIP-fonte fora da pasta Content do Unreal. Para usar os FBX já exportados, copie ContentInbox/modular_heroes_v3 do pacote de integração para a raiz do projeto e pule a conversão no Blender.
2. Fechar Blender e Unreal. Na raiz do repositório, executar no PowerShell (ajustar caminhos):
```powershell
$Blender = "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe"
& $Blender --background --python-exit-code 1 --python .\scripts\stage_modular_heroes.py -- "C:\Arte\ShadowReborn_Heroes"
python scripts/content_pipeline.py ContentInbox/modular_heroes_v3/manifest.json
```
3. O script cria FBX e .blend locais com rig de 18 ossos adaptado à pose A e pesos preliminares, armas com pivô aproximado, manifesto, espada esquerda alternativa e 13 clipes por classe. Não altera conteúdo existente. Se falhar, conservar a pasta parcial e mover antes de repetir. Executado com Blender 4.3.2. Cada .blend inclui as imagens empacotadas e os acessórios posicionados para inspeção. No cavaleiro, o escudo está visível por padrão. Para visualizar o duelista, oculte SM_SR_knight_left_hand e mostre SM_SR_knight_alternate_left.
4. Conferir no Blender escala, simetria, normais, materiais/UVs e pesos, sobretudo joelhos, mãos e capa. Ajustar pivôs e materiais; o FBX pode não transportar texturas GLB. O manifesto mapeia os 13 clipes exigidos por perfil. Use o Skeleton do corpo correspondente ao importar cada FBX de animação. Para começar no catálogo, use ImpactPhase 0,5 nos ataques e revise o contato de cada clipe, conforme [HERO_VISUALS.md](HERO_VISUALS.md).
5. Importar FBX pelo pipeline existente e configurar perfis no catálogo, somente após os testes. A espada alternativa e aljava são assets separados, não estão ligadas a uma troca runtime. O catálogo admite um perfil por classe; implementar troca de loadout em etapa posterior, sem criar uma sexta classe. Manter fallback procedural e combate existente até validação.
6. Executar gates de validação, testar lobby, combate, LAN, câmera, FPS RX 550; documentar evidências.

## Resultado da preparação

- 5 corpos esqueléticos, 10 acessórios FBX, 65 clipes e 5 cenas Blender editáveis.
- Os 15 FBX de corpo e acessórios foram reimportados no Blender. Os cinco corpos têm 18 ossos, pesos normalizados e altura de aproximadamente 1,82 m. A reimportação verificou geometria e slots de material. Deformação em movimento, acabamento de materiais e encaixes continuam pendentes.
- Os 65 clipes foram reimportados no Blender e conferidos contra o rig do corpo correspondente. A locomoção inicial é compartilhada pelas classes. Os ciclos têm 60, 32 e 20 intervalos de frame a 30 fps, pontos inicial e final equivalentes e nenhum deslocamento da raiz.
- O manifesto passou no pipeline do projeto. Nenhum .uasset foi criado. A importação no Unreal 5.8, a inspeção de deformação e a ativação do catálogo seguem pendentes.

As poses de guarda e impacto seguem a arma e estilo de cada classe. Locomoção e morte têm base compartilhada. Mago e Arqueiro usam recuo na esquiva. A espada esquerda alternativa do Cavaleiro usa o mesmo conjunto de clipes e ainda requer revisão de encaixes e configuração da variante no Unreal.

## Pacote de playtest dos cinco personagens

O menu v0.3.19 mantém a mesma vitrine. Use o Guardião como referência de escala, tom dos metais, separação entre metal e tecido e encaixe dos equipamentos. Cada classe conserva sua silhueta, paleta e arma. Os materiais FBX precisam de revisão no Editor, especialmente texturas incorporadas ao GLB que não reaparecerem na importação.

| Classe | Equipamento para conferir |
|---|---|
| Cavaleiro Guardião | Espada direita e escudo esquerdo |
| Cavaleiro Duelista | Espadas nas duas mãos, mesmo rig e clipes do Guardião |
| Lutador | Duas manoplas |
| Assassino | Duas adagas |
| Mago | Cajado na mão direita |
| Arqueiro | Arco na mão esquerda, aljava disponível como acessório separado |

### Importação dos perfis de teste

Com o projeto C++ compilado e aberto fora de PIE, habilite o Python Editor Script Plugin. Copie `ContentInbox/modular_heroes_v3` para a raiz do projeto. No console Python do Editor, com o patch aplicado:

```python
import sys
sys.path.insert(0, r"D:\Jogos\ShadowReborn\scripts")
import prepare_hero_playtest
prepare_hero_playtest.import_playtest()
```

O script usa as opções FBX do Editor e importa o corpo antes de associar os clipes ao esqueleto correspondente. Cria os catálogos **DA_HeroVisuals_Guardiao** e **DA_HeroVisuals_Duelista** em **/Game/ShadowReborn/Characters/Playtest**. Os dois catálogos referenciam os mesmos recursos dos cinco corpos e 65 clipes. A diferença é o acessório esquerdo do Cavaleiro. O script não substitui assets e para se a pasta já existir. Uma falha pode deixar assets parciais abertos. Revise ou mova a pasta para recomeçar.

Revise escala, direção do personagem, materiais e acessórios nas mãos. Os encaixes usam os ossos `hand_r` e `hand_l` com offsets iniciais. A aljava está no pacote para ajuste manual. Salve os assets e escolha um catálogo por vez em `Config/DefaultGame.ini`, na seção `[/Script/ShadowReborn.ShadowHero]`:

```ini
VisualCatalog=/Game/ShadowReborn/Characters/Playtest/DA_HeroVisuals_Guardiao.DA_HeroVisuals_Guardiao
```

Para conferir a segunda variante, troque as duas ocorrências de `DA_HeroVisuals_Guardiao` por `DA_HeroVisuals_Duelista` e reinicie o Editor. Essa troca é de configuração do perfil de teste. Ainda não existe seletor de Guardião/Duelista durante a partida.

Teste na seleção e em partida offline para cada classe. Confira locomoção, guarda, três básicos, Q/E/F/R, esquiva e morte. Compare os pontos de contato e os acessórios com a pose de referência e ajuste os offsets antes de promover os catálogos. A automação foi validada até o plano de importação fora do Unreal. A execução no Editor segue pendente.
