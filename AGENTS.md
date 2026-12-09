# Shadow Reborn — continuidade
Antes de alterar o jogo, leia os três documentos principais: docs/PROJECT_GUIDE.md, docs/PROJECT_STATUS.md e docs/BUGS_AND_SOLUTIONS.md. Consulte o PROJECT_BIBLE e CHANGELOG quando necessário. Confira HEAD e código real. Documentos anteriores são históricos; não reintroduza decisões substituídas.
- PC Windows 64 bits, teclado e mouse, UE 5.8 C++, DX11 leve. Sem mobile/consoles.
- Battle Royale medieval PvPvE original, inspirado em Shadow Arena, sem copiar recursos proprietários.
- SEM vigor/stamina/mana como custo de ataque, guarda, corrida ou esquiva. Sem cooldown extra de esquiva: repetir após terminar o movimento. Q/E/F/R mantêm recargas.
- Nível 20 por partida, vida/dano crescentes, inventário com escolha por atributos (crítico, armadura, redução, HP, ataque).
- Mapa de aproximadamente 8 km² de área, zona fecha em etapas de 5 minutos. Dentro/borda: ataque normal; fora: somente redução do dano causado, nunca HP. Não cobrir visão com efeito verde.
- Esquivas diferentes por classe; animação e visual originais/licenciados, priorizar desempenho RX 550 4 GB.
- Preservar autoridade do servidor; nunca expor backend local, senhas/tokens ou SQLite; ranking depende de identidade e resultado verificados.
A cada mudança: verificar código e dependências, preservar alterações locais, atualizar documentação vigente e testes, criar commits claros sem force push. Distinguir implementado, compilado, testado. Não marcar como validado sem evidência. Priorizar regressões antes das etapas futuras. Não versionar Saved/Binaries/Intermediate, banco ou segredos. Esta referência versionada não garante que um agente futuro a leia automaticamente.

## Unreal MCP (somente Editor)
Antes de usar MCP, ler docs/UNREAL_MCP_SETUP.md e docs/UE5_MCP_GUIDE.md. Guia genérico não sobrepõe design; exemplos de outro projeto são referência. Confirmar schemas reais, validar no editor, evitar operações destrutivas sem autorização. MCP local, fora do runtime.

## Checkpoint obrigatório de cada sessão
Antes de concluir a entrega, atualizar os três documentos conforme necessário: GUIDE só para regras duradouras/referências; STATUS com versão, commit, ponto de retomada, testes e próxima ação; BUGS com sintomas, causa/hipótese, solução, evidência e estado. Registrar detalhes em docs/sessions/AAAA-MM-DD-NN.md e casos longos em docs/bugs/. Referenciar no guia sem inflá-lo. Fazer checkpoint a cada etapa concluída, não depender de detectar fechamento do chat. Não afirmar validação sem evidência. Em nova conversa, ler primeiro os três arquivos e o último checkpoint indicado no STATUS, conferir HEAD, depois continuar.

## Execução em sequência
O proprietário solicitou avançar etapas dependentes em sequência sem pedir aprovação a cada entrega. Fazer checkpoints frequentes; priorizar validação e correções antes de adicionar novas mecânicas. Não declarar completo, publicar assets sem direitos ou expor rede pública. Bloqueios reais (build, recursos, Editor, testes) devem ser registrados e tratados antes de marcar a etapa como concluída. Ao finalizar um ciclo, revisar desempenho, regressões, segurança e documentação.
