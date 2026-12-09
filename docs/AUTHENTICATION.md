# v0.2.3 — Autenticacao local de desenvolvimento

A API Python/SQLite funciona separadamente da Unreal, somente em 127.0.0.1. Python 3.10+ com sqlite3 e OpenSSL/scrypt. Nao requer dependencias externas. A migracao v1->v2 preserva as contas e resultados existentes; faca backup do banco antes de migrar e pare outras instancias durante a migracao.

Na raiz do repositorio:
```powershell
python -m unittest discover -s backend -p "test_*.py" -v
python backend/server.py
```
A API usa http://127.0.0.1:8765. Em outro terminal, Invoke-RestMethod http://127.0.0.1:8765/health. Ctrl+C encerra. Use apenas credenciais de teste descartaveis.

| Metodo | Caminho | Dados |
|---|---|---|
| GET | /health | Status |
| POST | /v1/register | JSON username, password, display_name |
| POST | /v1/login | JSON username, password; retorna token Bearer e expiracao Unix |
| GET | /v1/me | Authorization: Bearer TOKEN |
| POST | /v1/logout | Authorization: Bearer TOKEN; revoga a sessao |

Usuario/apelido: 3-20 letras ASCII, numeros, hifen/sublinhado. Usuario sem diferenca de maiusculas. Senha de 12 a 128 caracteres, maximo de 512 bytes UTF-8. Hash scrypt N=131072,r=8,p=1, salt aleatorio individual; tokens aleatorios de 32 bytes, apenas SHA-256 do token no banco. Sessao dura 12 horas, ate cinco por conta. A API limita cadastro/login a 12 tentativas por minuto no processo, aceita apenas Host loopback e rejeita Origin de navegador. O limite e global e temporario, nao substitui protecao de producao. Sem logs de acesso, sem resultados enviados por clientes, sem endpoint administrativo.

## Limites
Nao ha TLS, verificacao de email, recuperacao de senha, MFA, protecao distribuida contra abuso, integracao Unreal, login Steam/Epic ou autorizacao de servidores de jogo. O HTTPServer da biblioteca padrao nao e adequado para producao. Nao mude o bind para 0.0.0.0, nao exponha a porta nem use senha pessoal. O perfil local offline continua separado e nao vale para ranking. Login retorna somente perfil/estatisticas do banco; nenhuma rota permite alterar vitorias. O banco de desenvolvimento fica em backend/data/shadow_dev.sqlite3.

## Validacao
Os testes cobrem migracao, cadastro, usuario duplicado, senha incorreta, login, hash, revogacao, expiracao, formato invalido, HTTP e ausencia de rota de envio de resultados. Ainda nao foram executados remotamente. A compilacao UE e os testes multiplayer das versoes anteriores continuam pendentes.

Proxima etapa: cliente HTTP na Unreal, interface de cadastro/login sem imprimir senha/token, sessao em memoria e consulta de perfil. Antes de disponibilizar online, substituir ou reforcar esta autenticacao com provedor de identidade e HTTPS, validacao do token pelo servidor dedicado, revisao de seguranca e testes. Matchmaking e ranking exigem identidade e resultado de partida validados pelo servidor.


## v0.2.4 — Cliente Unreal e tela de conta
1. Atualizar o repositorio. Em um terminal, executar python backend/server.py (porta padrao 8765, bind 127.0.0.1).
2. Compilar com scripts/Validate-Windows.ps1 e abrir o jogo Standalone, no menu principal.
3. F8 abre a tela de conta. F2 cadastro; F1 login. Tab alterna usuario, senha e, no cadastro, apelido. Enter envia; Backspace apaga. Esc volta ao menu.
4. Usar apenas credenciais descartaveis. A entrada por teclado deste prototipo aceita letras ASCII, numeros, hifen e sublinhado, com Shift para maiusculas/sublinhado. Senha 12-128 caracteres. HUD mascara a senha; nao digitar senha no console.
5. Apos cadastrar, F1 e preencher novamente a senha para entrar. Login consulta /v1/me automaticamente. F3 atualiza o perfil, F4 revoga a sessao e limpa a conta local. F8/Esc volta sem sair da conta.

O cliente HTTP usa endpoint fixo http://127.0.0.1:8765 e timeout de 12s. Uma solicitacao por vez; o token fica apenas em memoria no GameInstance, com expiracao. Fechar o jogo limpa a sessao local (nao revoga automaticamente o token no servidor). Logout sem resposta limpa a sessao local, mas informa que a revogacao nao foi confirmada. Senha nao vai para SaveGame, comando de console ou logs escritos por este codigo; nao e garantida a limpeza fisica de todos os buffers de memoria nem ausencia de logs HTTP de diagnostico da engine. Nao usar senhas reais. A API nao tem TLS; esta etapa e estritamente local. A conta nao autentica o jogador em salas LAN/dedicadas e nao envia resultados de partidas. Perfil offline permanece separado.

### Testes pendentes
- Rodar testes Python e compilar Unreal 5.8.
- API desligada: erro visivel e menu continua responsivo.
- API ligada: cadastro, duplicata, senha incorreta, login correto, consulta, logout, token expirado, reinicio do jogo.
- Conferir que senha aparece mascarada, campos nao acionam controles do jogo e nenhum segredo e persistido no SaveGame.
- Testar offline e LAN sem conta; nenhuma regressao.
- Nenhum build, teste Python ou teste de UI foi executado nesta etapa.
