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
