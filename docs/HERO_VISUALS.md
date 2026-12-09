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


## v0.3.6 — encaixes, materiais e transições
Cada perfil aceita RightHand e LeftHand: Mesh estático, nome Socket (socket ou osso existente) e Offset relativo (translação, rotação e escala). No editor, criar os sockets no Skeleton e testar o encaixe com a pose/arma correspondente. Cavaleiro pode usar espada e escudo, assassino duas adagas, mago cajado, arqueiro arco, lutador sem arma ou manoplas; estes são exemplos de configuração, não assets adicionados. Não usar colisão nos acessórios; posição e tamanho da arma não determinam alcance nem dano. Socket ausente ou offset inválido oculta somente o acessório e registra aviso; não causa fallback do personagem. O rig procedural continua quando o perfil esquelético não existe ou está incompleto.

MaterialOverrides permite substituir materiais por nome do slot do mesh. Usar Material Instances com texturas PBR autorizadas, revisar cada slot e manter materiais simples para DX11/RX 550. Slots inválidos geram aviso. Ao mudar perfil, overrides anteriores são limpos. Não foram criados materiais/texturas PBR novos.

### Animation Blueprint opcional
- Criar Animation Blueprint para o mesmo Skeleton, com parent class ShadowVisualAnimInstance. No AnimGraph, dois Sequence Evaluators com Sequence e Explicit Time expostos como pins: PreviousSequence/PreviousTime e CurrentSequence/CurrentTime. Habilitar Teleport to Explicit Time e evitar notifies/root motion. Conectar as duas poses a um Blend (A anterior, B atual) e CurrentWeight como Alpha; conectar ao Output Pose. Compilar e salvar. A compatibilidade do grafo e seus pins precisa ser conferida no Editor.
- Atribuir a classe gerada em BlendAnimClass do perfil e configurar BlendSeconds (0–0,25s; padrão 0,12s). O C++ entrega pose anterior, tempo anterior, pose atual, tempo atual e peso suave. A transição de ataque termina antes do impacto; esquiva limitada a 0,05s; morte imediata. A fase walk/run conserva a progressão do ciclo ao trocar velocidade. O método congela a pose de origem e pode apresentar salto em transições interrompidas; ainda não é um state machine completo, nem possui IK/montages/retarget.
- Sem BlendAnimClass ou instância compatível, usa Single Node e troca direta de clipe. Um AnimBP configurado incorretamente pode exibir pose incorreta; remover BlendAnimClass e testar novamente. Nenhum AnimBP .uasset foi criado nesta etapa.
- Testar armas em movimento, troca de classe sem acessórios residuais, câmera próxima, slots inválidos, perfil vazio, transição básica/Q/E/F/R, morte, LAN e FPS. Compilar e executar VisualTransitions junto aos outros nove testes. Sem build ou teste visual confirmado.

## v0.3.7 — primeiro conjunto de arte original
[Gerador do Cavaleiro das Cinzas](KNIGHT_GENERATOR.md): script Blender produz mesh, esqueleto, armas, clipes e manifesto. Não foi executado nesta sessão. Importar e configurar o perfil antes de considerar o visual implementado em runtime. As outras classes usam fallback.
