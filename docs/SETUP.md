# Ambiente local · Windows e MU 0.99B

Comandos PowerShell na raiz do repositório. Diferencie a instalação local de um clone do Git. Consulte [guia original](GETTING_STARTED.md) e [compilação](BUILDING.md) para detalhes.

## Clone limpo

Roteiro do repositório revisado contra scripts e SQL. Não foi repetido do zero nesta etapa. O fluxo padrão usa a porta 5432. Instâncias locais personalizadas podem usar outra porta. Não execute o deploy sobre uma configuração existente sem preservar seus INIs.

1. Instalar .NET 10 SDK, Python ≥3.10 e PostgreSQL 16. Confirmar que python abre um interpretador. Se necessário ajustar o PATH da sessão. O servidor C# não requer compilador C++.
2. Disponibilizar arquivos autorizados na raiz, incluindo MuServer99B/Data, MuServer99B/GameServer/DATA, MuClient/Data, main.exe, Main.dll e ServerInfo.sse. Enc1.dat e Dec2.dat são usados pelo simulador. Ver [origem dos arquivos](../NOTICE.md). Não executar servidores binários do pacote.
3. Somente em instalação de desenvolvimento isolada e vazia, usar os padrões locais do deploy. Conferir destino e parar em caso de erro. Se usuário ou base já existir, revisar primeiro. Estas credenciais são públicas e inadequadas para rede compartilhada.

```powershell
dotnet --list-sdks
python --version
$env:Path = "C:\Program Files\PostgreSQL\16\bin;$env:Path"
$env:PGHOST = '127.0.0.1'
$env:PGPORT = '5432'
pg_isready
psql -X -U postgres -d postgres -c "CREATE USER muserver WITH PASSWORD 'muserver';"
if ($LASTEXITCODE) { throw 'Verifique o usuario' }
createdb -U postgres -O muserver muonline
if ($LASTEXITCODE) { throw 'Verifique a base' }
foreach ($f in '001_accounts','002_characters','003_default_class_seed','004_friends') {
  psql -X -v ON_ERROR_STOP=1 -U muserver -d muonline -f "SharpSSeMU/db/postgres/$f.sql"
  if ($LASTEXITCODE) { throw $f }
}
```

4. Compilar, implantar, ajustar o cliente e iniciar. Executar uma linha de cada vez, verificando o resultado. O configurador preserva o primeiro ServerInfo.sse.bak. O cliente clássico rejeita 127.0.0.1 como endereço do jogo segundo o configurador. Manter 127.0.0.2 também no ServerList.dat.

```powershell
dotnet build SharpSSeMU/SharpSSeMU.sln
python SharpSSeMU/deploy_configs.py
python SharpSSeMU/tools/client/configure_client.py set MuClient --ip 127.0.0.2 --port 44405 --from-server SharpSSeMU/src/MuServer.GameServer/bin/Debug/net10.0/GameServer.ini
$env:MU_LOCAL_ONLY = '1'
.\SharpSSeMU\start_servers.bat
```

O .bat padrão abre quatro consoles e pressupõe PostgreSQL ativo. Com MU_LOCAL_ONLY=1, ConnectServer TCP e GameServer escutam em 127.0.0.2. JoinServer, DataServer e o heartbeat UDP escutam em 127.0.0.1. Sem essa variável os cinco sockets usam IPAddress.Any. A variável não configura o PostgreSQL nem o painel. Use máquina ou rede isolada e bloqueie acesso externo. Em outro terminal, iniciar o painel com `dotnet run --project SharpSSeMU/src/MuServer.AdminPanel` e conferir URL e senha no console. Para encerrar os quatro consoles interativos use exit e para o painel Ctrl+C.

## Verificação manual

Confira a porta TCP 44405 e a porta 55900 em 127.0.0.2, as portas 55970 e 55960 em 127.0.0.1 e o heartbeat UDP 55557. Com o cliente clássico de origem confiável, abra MuClient/main.exe, escolha GameServer_0 e use a conta de desenvolvimento test com senha test. Confira seleção de personagem, entrada no mundo, loja e persistência após sair e voltar. Não use as contas de demonstração em rede pública.

Para o fork C++, veja o [resultado da compilação e bloqueio de dados](CLIENT_PHASE_0.md). Ele não é necessário para testar o servidor com o cliente clássico.

## Testes e diagnóstico

```powershell
dotnet test SharpSSeMU/tests/MuServer.GameServer.Tests
```

- [TestClient](../SharpSSeMU/src/TestClient/Program.cs) trata testcs. Com os argumentos de autenticação de [full_chain_e2e_test.py](../SharpSSeMU/tests/full_chain_e2e_test.py) pode imprimir Done e sair com zero sem logar. Não aceitar exit code como prova. Usar [FakeMuClient](../SharpSSeMU/src/WorldTestClient/FakeMuClient.cs) ou cliente real e verificar eventos no JoinServer. Testar scripts Python em portas e banco descartáveis.
- Lista vazia exige conferir heartbeat UDP 55557, nome anunciado e GameServer TCP 55900. Falha de login exige conferir versão e serial, JoinServer 55970 e PostgreSQL correto. Personagens ausentes exigem conferir DataServer 55960, banco e seeds.
- O fork MuMain é opcional. O [guia C++](BUILDING.md) descreve Windows x86, Visual Studio 2022 com C++, CMake ≥3.25, Ninja, dependências e Data externos. Não foi testado aqui.
