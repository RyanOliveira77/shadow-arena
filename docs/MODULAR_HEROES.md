# Cinco heróis modulares — preparação de arte (experimental)
Pacote externo ShadowReborn_Herois_Modulares.zip, criado proceduralmente sem serviços de geração. Contém GLBs base, equipados e módulos, com arte original. Não versionar o ZIP ou os GLBs de staging. Modelos estáticos, sem rig ou clipes prontos; quatro novos conjuntos reabertos como malhas, sem teste visual ou Unreal. Cavaleiro: um corpo, guardião espada/escudo e duelista duas espadas. Lutador: manoplas; assassino: adagas; mago: cajado; arqueiro: arco e aljava. As escolhas visuais são protótipos, não mudanças de gameplay. Aproximadamente 7–8 mil triângulos por novo conjunto equipado.

## Preparação local
1. Revisar e incorporar esta branch; extrair o ZIP fora da pasta Content do Unreal.
2. Fechar Blender e Unreal. Na raiz do repositório, executar no PowerShell (ajustar caminhos):
```powershell
$Blender = "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe"
& $Blender --background --python-exit-code 1 --python .\scripts\stage_modular_heroes.py -- "C:\Arte\ShadowReborn_Heroes"
python scripts/content_pipeline.py ContentInbox/modular_heroes_v1/manifest.json
```
3. O script cria FBX e .blend locais com rig de 18 ossos adaptado à pose A e pesos preliminares, armas com pivô aproximado, manifesto e espada esquerda alternativa. Não altera conteúdo existente. Se falhar, conservar a pasta parcial e mover antes de repetir. Não foi executado: Blender indisponível nesta sessão.
4. Conferir no Blender escala, simetria, normais, materiais/UVs e pesos, sobretudo joelhos, mãos e capa. Ajustar pivôs e materiais; o FBX pode não transportar texturas GLB. Criar e validar 13 clipes específicos por classe, conforme HERO_VISUALS.md. O manifesto intencionalmente não declara clipes inexistentes.
5. Importar FBX pelo pipeline existente e configurar perfis no catálogo, somente após os testes. A espada alternativa e aljava são assets separados, não estão ligadas a uma troca runtime. O catálogo admite um perfil por classe; implementar troca de loadout em etapa posterior, sem criar uma sexta classe. Manter fallback procedural e combate existente até validação.
6. Executar gates de validação, testar lobby, combate, LAN, câmera, FPS RX 550; documentar evidências.

## Estado desta branch
- GLBs disponíveis no pacote externo, não enviados ao repositório.
- Script de staging adicionado; execução Blender, importação, compilação, animações e catálogo runtime pendentes.
- Não ativar catálogo nem substituir o visual existente automaticamente.
