# Catálogo de modelos esqueléticos — v0.3.5

## O que está implementado
UShadowHeroVisualCatalog (Data Asset) contém perfis das cinco classes existentes. Cada perfil define mesh esquelético, posição/rotação/escala e clipes de animação. O C++ seleciona o clipe a partir do estado replicado: idle, caminhada, corrida, guarda, três básicos, Q/E/F/R, esquiva e morte. Jump, Hurt, Stun e esquivas direcionais são opcionais. Sem perfil completo, esqueleto compatível ou asset, mantém o rig procedural da classe. O catálogo fica desativado por padrão. Não carrega nem anima o mesh visual no servidor dedicado; cápsula e lógica de combate permanecem independentes.

A animação de ataque é posicionada por fases: início, HitAt e AttackEnds, usando ImpactPhase editável (0,05–0,95) como instante de contato no clipe. Esquiva usa DodgeEnds e DodgeDuration; arqueiro/mago podem usar DodgeBack, DodgeLeft e DodgeRight, com fallback para Dodge. A pose não dispara notifies de dano. Não alterar tempos de gameplay para se adequar a clipes. Aceitar apenas clipes in-place, sem root motion habilitado e com o mesmo Skeleton do mesh. A colisão do mesh é desativada. Ocultação quando câmera fica próxima aplica-se também ao novo mesh.

## Configurar o primeiro personagem
1. Obter recursos originais ou licenciados; preparar/importar com [CONTENT_PIPELINE.md](CONTENT_PIPELINE.md), conferir escala, materiais, esqueleto, LOD e clipes no Editor.
2. Content Browser: criar Data Asset da classe ShadowHeroVisualCatalog. Salvar em /Game/ShadowReborn/Characters/DA_HeroVisuals. Adicionar um perfil para a classe escolhida, atribuir Mesh, Location, Rotation, Scale.
3. Preencher os 13 clipes obrigatórios: Idle, Walk, Run, Guard, Basic1, Basic2, Basic3, SkillQ, SkillE, SkillF, SkillR, Dodge, Death. Cada entrada tem Sequence e ImpactPhase (padrão 0,5; ajustar ataque após conferir contato real). Não duplicar classe.
4. Adicionar clipes opcionais Jump/Hurt/Stun e DodgeLeft/DodgeRight/DodgeBack quando disponíveis. Para arqueiro/mago, Dodge deve ser um recuo básico.
5. Salvar assets e descomentar a referência VisualCatalog em Config/DefaultGame.ini, seção [/Script/ShadowReborn.ShadowHero]. Reiniciar PIE/Standalone. Para pacote Windows, adicionar a pasta Characters às pastas de cook do projeto e confirmar que o catálogo e dependências são incluídos; não existe pacote validado.
6. Testar lobby e combate, troca de classe, visão próxima à parede, morte, esquivas seguidas, clientes LAN, e desativação do catálogo. Comparar FPS com rig procedural. Se qualquer perfil falhar, o jogo usa fallback; revisar as entradas.
7. Não publicar recursos sem verificar direitos e tamanho no Git/LFS.

## Limitações
Implementação inicial por Single Node Animation, sem AnimBlueprint, BlendSpace, montages, IK, retarget automático, transições com blend ou anexos de armas por socket. Os clipes não estão incluídos: a ausência deles não impede testar o protótipo. A configuração de escala/rotação deve ser ajustada por asset. Importação e build Unreal não executados neste checkpoint. O teste VisualTiming cobre somente regras matemáticas e perfil vazio, não renderização. Próxima etapa: importar e testar um conjunto autorizado completo e evoluir para transições de animação e sockets. A referência de API de pose e offset é a documentação Epic UE 5.8 (USkeletalMeshComponent::SetPosition e ACharacter::CacheInitialMeshOffset).
