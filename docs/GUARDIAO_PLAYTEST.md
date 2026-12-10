# Cavaleiro Guardião — roteiro de playtest

## Preparação no Windows

Na pasta do projeto, confira `git status` e use a branch de playtest. Compile no Unreal 5.8 com `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Validate-Windows.ps1`. Abra o mapa Basic local em Standalone, entre em **Jogar offline**, escolha **Cavaleiro** e diminua a quantidade de bots para **0**. Nesse modo o R do Guardião está liberado desde o nível 1. Nas partidas normais ele segue a progressão atual.

Confira que o HUD mostra **R**, **Escudo**, **Marcha pronta** quando armada e o estágio de **Ruptura**. Os modelos importados são opcionais para testar as regras com o protótipo.

| Skill | Como testar |
|---|---|
| **Passiva — Marcha de Ferro** | Compare um golpe recebido andando em direção ao inimigo com o mesmo golpe parado ou atacado pelo flanco. Ao avançar de frente, a redução é 15% e o próximo básico tem um passo de até 1,5 m. Use em até 3 s e repita após a recarga de 8 s. Abaixo do alcance normal, o básico continua curto. Teste com parede à frente. |
| **Q — Ruptura Crescente** | Aperte Q cedo demais, depois na janela correta. Cada corte libera após 1 s e fica disponível por mais 1 s. Danos-base de 25, 32,5 e 40 antes de nível, crítico, zona e defesa. Cada acerto aplica 20% de lentidão por 0,6 s, sem acumular. A recarga de 12 s começa no fim do terceiro ataque ou na expiração da janela. |
| **E — Investida de Ferro** | Encoste pela frente e compare com uma entrada em que os 30 pontos do escudo já foram quebrados. O primeiro alvo só sofre 0,65 s de stun se restar escudo no contato. Distância máxima 2,8 m, até 0,45 s de avanço. Parede bloqueia, e alvo atrás dela não sofre o impacto. Recarga 15 s. |
| **F — Grito do Bastião** | Com monstros por perto, espere o anel do grito expandir. Ganha 30 pontos de escudo e inimigos atingidos causam 15% menos dano por 2 s. Bots/monstros priorizam o Cavaleiro por 1,5 s. Em LAN, jogadores marcados podem se mover e escolher alvos. O grito não causa dano. Recarga 19 s. |
| **R — Aço Represado** | Receba dano de monstros e depois teste com outro jogador. Dano efetivo à vida carrega 65% do valor; absorção por escudos carrega 50%, sem contar o mesmo dano duas vezes. Use com carga parcial e total e confira o aviso frontal de 0,65 s. Gasta a carga toda, inclusive se errar, com recarga de 40 s. Dano-base 25 a 60, sem crítico. Após 6 s fora de combate, a barra começa a cair e vai de cheia a vazia em 12 s. |

Teste adicional em LAN: sair no meio do E e do Q, morrer com escudo ativo e iniciar outra rodada. Confira que cargas e escudos não passam para a rodada seguinte. Elites e chefes conservam as regras de resistência que já existiam.
