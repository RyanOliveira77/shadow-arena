# Battle Royale offline — v0.1.0

Desde v0.1.1, Enter no menu abre o lobby, F1-F5 pre-seleciona uma classe e Enter confirma a partida. O GameMode tenta gerar 19 bots por padrao (configuravel 0-39), entre pontos candidatos livres. Total real aparece no HUD; se nenhum bot nascer, permanece modo treino. O jogador e os bots compartilham AShadowHero, atributos, habilidades, XP, equipamentos, pocoes, debuff e colisao.

Bots decidem em intervalos de 0,20-0,38 s: fugir da zona, buscar alvos visiveis, atacar competidores ou monstros, coletar melhorias, abrir bau quando percebido perto, usar pocoes abaixo de 60% HP, melhorar habilidades e patrulhar. Usam movimento direto e desvio angular por testes de colisao/piso, sem NavMesh. Podem ficar presos ou tomar decisoes ruins; nao ha garantia de conclusao em dez minutos, pois a nevoa nao mata. A IA tem acesso apenas a alvos/loot proximos e visiveis para combate/coleta, salvo conhecimento da zona. Monstros atacam competidores vivos proximos e golpes pesados atingem todos em alcance e linha de visao.

Eliminacao de competidor concede 200 XP ao heroi autor do golpe fatal e conta uma eliminacao. Equipamento e pocoes carregados caem no chao. Sem ressurgimento de competidores; T fica bloqueado ate resultado. O jogador eliminado assiste um bot vivo. Com um sobrevivente, o GameMode registra vencedor e congela combate. Enter/T/Esc no resultado recarrega o nivel e volta ao lobby, mantendo a selecao e a quantidade de bots. O modo treino simples conserva seu reinicio anterior.

Regras anteriores preservadas: mapa de 480 x 480 m, um bau lendario, zona fecha em 600 s, dano causado fora cai a 20%, debuff residual 15 s, zero dano de vida pela nevoa. Nenhum novo limite de tempo ou morte automatica foi adicionado.

Limites: offline, sem replicacao, matchmaking, NavMesh, animacoes finais ou teste de compilacao/execucao UE. Valores e quantidade de bots provisorios. Proxima etapa: validacao e refinamento de IA, lobby e arquitetura multiplayer.

O lobby permite 0, 9, 19, 29 ou 39 bots. Zero bots inicia treino na arena; a quantidade efetiva depende dos pontos livres. Esc durante combate abre confirmacao de abandono, com pausa local; Enter confirma, Esc continua. O menu online e informativo, sem sessoes de rede.
