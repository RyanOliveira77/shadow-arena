# Monstros — v0.0.8

| Rank | Nome | Vida | Dano base | Velocidade cm/s | Alcance cm | Preparacao s |
|---|---|---:|---:|---:|---:|---:|
| Comum | Saqueador Sombrio | 180 | 16 | 240 | 175 | 0.65 |
| Elite | Sentinela Corrompida | 360 | 24 | 300 | 205 | 0.8 |
| Chefe | Guardiao das Cinzas | 900 | 32 | 215 | 270 | 1.0 |

Elites e chefes executam um golpe em area a cada terceiro ataque iniciado: alcance x1.55, dano x1.6 e preparacao adicional de 0.45 s. Chefes nao podem ter esse golpe pesado cancelado por dano. Ataques convencionais exigem alvo a frente e linha de visao. O golpe em area verifica alcance e linha de visao, sem restricao frontal; nesta versao a IA ainda ataca apenas o jogador local.

17 candidatos comuns, seis elites e dois chefes nos campos e fortaleza. Spawn depende de piso livre. Comuns da arena ressurgem apos 60 s se houver espaco. Elites e chefes nao ressurgem. Ver docs/LOOT.md para recompensas.

Modelos geometricos provisórios, IA direta sem NavMesh. Ainda sem multiplayer, alvo multiplo para ataques de area, animacoes finais ou testes na engine. Numeros sujeitos a balanceamento.
