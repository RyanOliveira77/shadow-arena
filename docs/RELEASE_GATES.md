# Plano de entrega sequencial — Shadow Reborn
Critério: código publicado não equivale a funcionalidade validada. Continuar sem aprovação a cada microetapa quando não houver bloqueio; checkpoints obrigatórios.

| Gate | Entrega | Condição de aprovação | Estado |
|---|---|---|---|
| 1 | Build e testes de regras/Python | Win64 UE 5.8, quatorze testes UE, cinco backend, onze conteúdo | Python aprovado na v0.3.12; UE pendente |
| 2 | Regressão offline | Cinco classes, inventário, esquiva sem vigor, zona e vitória | Pendente |
| 3 | Arte | Cavaleiro original/licenciado, mesh+rig+13 clips, materiais e sockets | Bloqueado por assets/Editor |
| 4 | Conteúdo/UI | Demais classes, itens/monstros, VFX, áudio, menu clicável | Pendente |
| 5 | Multiplayer | LAN 2–8 humanos, bots, reconexão, três partidas, dedicado | Pendente |
| 6 | Segurança online | Identidade/tickets e resultados verificados, HTTPS, revisão e testes adversariais | Pendente |
| 7 | Otimização | Perfil CPU/GPU, memória/VRAM, carga 10/20/40 competidores; comparar no PC de referência | Pendente |
| 8 | Distribuição | Cook/Package Windows, instalação limpa, testes de regressão e documentação final | Pendente |

## Execução local integrada
Fechar UE, preservar alterações locais, git pull --ff-only origin main. Executar:
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Validate-Windows.ps1 -IncludePython
```
Não usar -SkipTests para aprovar gate. Preservar logs Saved/Validation. Python deve estar no PATH. O CI externo, quando habilitado, cobre somente código Python e verificações estáticas, não Unreal.

## Critérios de desempenho
Capturar stat unit, stat gpu, stat fps, memória e Unreal Insights em cenário idêntico, 1080p e preset baixo, offline e LAN, 10/20/40 competidores. Comparar a mediana e os piores frames antes/depois. Meta preliminar 60 FPS quando viável; não afirmar FPS sem medição. Manter mapa, colisão, dano e recargas; reduzir cosméticos primeiro. Checar gargalos de AI, sombras, instâncias, relevância de rede e HUD.

## Bloqueios
Sem acesso ao Windows/Unreal em execução e sem os FBX esqueléticos autorizados. PNG é referência, não malha. Gerador Blender já existe, mas ainda não foi executado. Não ampliar escopo indefinidamente com código não compilado. Corrigir erros reais e avançar gates na ordem, sem desativar testes ou alterar regras de gameplay para mascarar falhas.

## CI disponível
[GitHub Actions](https://github.com/RyanOliveira77/shadow-arena/actions): Python quality checks. Workflow definido em .github/workflows/python-quality.yml. Executa syntax compileall, unittest backend e pipeline, manifesto de exemplo. Não houve execução confirmada nesta sessão. A aprovação ainda exige logs reais de Python e UE.

CI confirmado em 09/12/2026: [run 48431568180](https://github.com/RyanOliveira77/shadow-arena/actions/runs/48431568180), 16 testes Python aprovados na v0.3.9. Novo teste Unreal InventoryIdentity da v0.3.10 pendente.

CI v0.3.10: [run 48432628970](https://github.com/RyanOliveira77/shadow-arena/actions/runs/48432628970), todos os passos aprovados. DodgeDirection da v0.3.11 aumenta para 12 testes UE previstos.

CI v0.3.11: [run 48435704609](https://github.com/RyanOliveira77/shadow-arena/actions/runs/48435704609), todos os passos aprovados. v0.3.12 acrescenta BotSteering (13 UE previstos).

CI v0.3.12: [run 48437376660](https://github.com/RyanOliveira77/shadow-arena/actions/runs/48437376660) aprovado. MenuPresentation acrescentado; teste manual obrigatório de layout, câmera e revanche.

Para a v0.3.16, o script Windows exige também MatchConfirmation. O playtest LAN e dedicado precisa cobrir aceite unânime, recusa, timeout, saída durante o aviso e nova confirmação na revanche.
