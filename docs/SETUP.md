# Setup completo local · Windows · MU Online 0.99B

Este guia parte de um clone limpo e termina com o PostgreSQL, os quatro servidores, o cliente C++ compilado e os recursos clássicos de interface instalados. Os comandos são para PowerShell aberto na raiz do repositório. O servidor e os clientes usam loopback; não exponha esta configuração à internet.

> O GitHub contém o código e os manifestos, mas não os pacotes originais do MU. Cada pessoa precisa obter legalmente os arquivos indicados abaixo. Não copie uma pasta `Data` inteira por cima de outra: os formatos e tabelas do cliente 0.99B não são intercambiáveis com o pacote do fork.

## O que será instalado

| Componente | Arquivos necessários | Origem e destino |
|---|---|---|
| Servidor C# | Dados do servidor SSeMU 0.99B/2.1.7 | `MuServer99B/Data/` e `MuServer99B/GameServer/DATA/`, na raiz do clone |
| Cliente clássico opcional | Cliente 0.99B autorizado, incluindo `main.exe`, `Main.dll`, `ServerInfo.sse` e `Data/` | `MuClient/`, na raiz; usado para jogar ou como fonte de recursos 0.99B |
| Cliente C++ experimental | Pacote de dados compatível com este fork | `MuMain-099B/src/bin/`; baixar o pacote indicado abaixo |
| Recursos clássicos restaurados | 43 recursos visuais, sons e tabelas selecionados | Copiados pelo instalador para a pasta de execução do cliente C++ |
| Banco | PostgreSQL 16 | Banco local `muonline` |

Layout esperado antes de compilar:

```text
SharpSSeMU-99B/
├── MuClient/                         # você fornece; pode não estar disponível
│   ├── main.exe
│   ├── Main.dll
│   └── Data/
├── MuMain-099B/
│   └── src/bin/
│       ├── Data/                     # pacote compatível extraído
│       ├── fonts/                    # vem no mesmo pacote
│       ├── config.ini.template
│       ├── glew32.dll                # instalar manualmente
│       ├── ogg.dll                   # vem de MuClient, se disponível
│       └── vorbisfile.dll            # vem de MuClient, se disponível
├── MuServer99B/                      # você fornece
│   ├── Data/
│   └── GameServer/DATA/
└── SharpSSeMU-99B/                   # este repositório
```

As pastas `MuClient/`, `MuServer99B/` e `Source/` são ignoradas pelo Git. `Source/` é opcional e só é necessário para regenerar/verificar definições de protocolo a partir do código original do emulador.

## 1. Instalar ferramentas

Instale:

- Git para Windows.
- Visual Studio 2022 ou Build Tools 2022 com **Desktop development with C++**, MSVC x86 e Windows SDK.
- .NET SDK 10.
- PostgreSQL 16 para Windows, incluindo as ferramentas de linha de comando (`psql`, `createdb`, `pg_isready`).
- Python 3.10 ou superior com o launcher `py` no `PATH`.
- Pillow para gerar as prévias e converter as texturas clássicas.

O CMake e o Ninja devem vir com o Visual Studio 2022. O script do projeto baixa SDL 3 e SDL_mixer 3 nas versões compatíveis. O build x86 também precisa de `glew32.dll` 32-bit da distribuição oficial GLEW 2.2.0; os dois DLLs de Vorbis podem ser copiados de `MuClient` quando presentes. Os três DLLs devem ficar em `MuMain-099B/src/bin/`, de onde o CMake os copia ao executável.

Confirme as ferramentas antes de continuar:

```powershell
git --version
dotnet --list-sdks
py -3 --version
cmake --version
psql --version
pg_isready
```

Se `pg_isready` não for encontrado, adicione a pasta `bin` do PostgreSQL 16 ao `PATH` desta sessão, por exemplo:

```powershell
$env:Path = 'C:\Program Files\PostgreSQL\16\bin;' + $env:Path
pg_isready -h 127.0.0.1 -p 5432
```

## 2. Clonar o projeto e adicionar os dados

```powershell
git clone https://github.com/felipe-costa-ft/mu-classic-reimagined.git
Set-Location mu-classic-reimagined
```

Obtenha o pacote original de dados do servidor e coloque as duas pastas no layout acima. Use os arquivos de uma instalação autorizada do SSeMU 0.99B/2.1.7. O repositório não inclui o pacote nem fornece instaladores binários dele. Para usar o cliente clássico, coloque também sua instalação autorizada em `MuClient/`.

### Dados do cliente C++ usados no estado validado

Baixe `MuMain-data-1dca1ec64c46e125.tar.gz` e o arquivo `.sha256` na [publicação do pacote de dados compatível](https://github.com/Mutizens/MuMain/releases/tag/data-1dca1ec64c46e125). É o pacote de dados do fork MuMain; **não é** o `Data` clássico do 0.99B.

O hash validado para este pacote é `57DD4270E9FDD131993FF3BCCB054BDC7D608B5452E5BFF8D396A94AE3CF9887`. Compare-o ao arquivo `.sha256` da publicação e confirme também localmente:

```powershell
Get-FileHash .\MuMain-data-1dca1ec64c46e125.tar.gz -Algorithm SHA256
Get-Content .\MuMain-data-1dca1ec64c46e125.tar.gz.sha256
tar -tzf .\MuMain-data-1dca1ec64c46e125.tar.gz | Select-Object -First 10
```

Se o nome do arquivo de checksum baixado for diferente, ajuste o segundo caminho. Só extraia depois de confirmar que os hashes coincidem. Extraia o arquivo na pasta `MuMain-099B/src/bin/`, preservando as pastas `Data/` e `fonts/` do arquivo. O executável precisa encontrar `Data/` e `fonts/` ao lado dele na pasta `src/Debug` de build.

Obtenha `glew32.dll` da distribuição oficial GLEW 2.2.0 para Windows **Win32**, e coloque-o em `MuMain-099B/src/bin/glew32.dll`. Se `MuClient/` contiver `ogg.dll` e `vorbisfile.dll`, copie-os para a mesma pasta. Não use os DLLs do cliente x64 num build x86.

## 3. Preparar e compilar o servidor

Inicie o serviço PostgreSQL. Em uma instalação local nova, crie a role, a base e as tabelas de desenvolvimento. Os valores abaixo correspondem aos INIs gerados pelo projeto:

```powershell
psql -X -U postgres -d postgres -c "CREATE USER muserver WITH PASSWORD 'muserver';"
if ($LASTEXITCODE -ne 0) { throw 'A role pode já existir; confira antes de continuar.' }
createdb -U postgres -O muserver muonline
if ($LASTEXITCODE -ne 0) { throw 'A base pode já existir; confira antes de continuar.' }
foreach ($f in '001_accounts','002_characters','003_default_class_seed','004_friends') {
    psql -X -v ON_ERROR_STOP=1 -U muserver -d muonline -f "SharpSSeMU/db/postgres/$f.sql"
    if ($LASTEXITCODE -ne 0) { throw "Falha ao aplicar $f.sql" }
}
```

Compile e copie os INIs e dados necessários às pastas de execução:

```powershell
dotnet build SharpSSeMU/SharpSSeMU.sln
if ($LASTEXITCODE -ne 0) { throw 'Build do servidor falhou.' }
py -3 SharpSSeMU/deploy_configs.py
if ($LASTEXITCODE -ne 0) { throw 'Deploy local de configuração/dados falhou.' }
```

`deploy_configs.py` lê `MuServer99B/Data/` e grava as configurações e os dados do GameServer sob `SharpSSeMU/src/`. Rode-o em um clone de desenvolvimento local. Ele gera INIs para a senha local `muserver`; não o execute sobre uma configuração que você queira preservar sem guardar os arquivos existentes.

## 4. Preparar e compilar o cliente C++

Abra o **Developer PowerShell for VS 2022** ou **x86 Native Tools Command Prompt for VS 2022**. No PowerShell, rode:

```powershell
$repo = 'C:\caminho\para\mu-classic-reimagined' # ajuste para a pasta em que você clonou
Set-Location $repo
$env:Platform = 'AnyCPU'
.\scripts\setup-thirdparty.ps1
Set-Location MuMain-099B
py -3 -m pip install --user Pillow
New-Item -ItemType Directory -Force out | Out-Null
py -3 tools/ui099b/convert_slots.py --previsualizar out/classic-slots.png
py -3 tools/ui099b/convert_buttons.py --previsualizar out/classic-buttons.png
# Abra e confira as duas prévias antes de instalar.
py -3 tools/ui099b/convert_slots.py --instalar
py -3 tools/ui099b/convert_buttons.py --instalar
cmake --preset windows-x86 -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw 'Configuração CMake falhou.' }
cmake --build --preset windows-x86-debug --parallel 8
if ($LASTEXITCODE -ne 0) { throw 'Build do cliente falhou.' }
```

`Platform=AnyCPU` permite ao gerador C# usado durante o build rodar com o SDK instalado, sem mudar o alvo nativo x86. O build validado foi Windows x86 Debug. Para compilar Release, use `windows-x86-release`.

O executável fica em `MuMain-099B/out/build/windows-x86/src/Debug/Main.exe`. O CMake copia para essa pasta `Data/`, `fonts/`, DLLs, `config.ini` inicial e bibliotecas de runtime. O `config.ini` inicial usa janela 1024×768 e loopback. Para conectar ao ConnectServer local, o destino é `127.0.0.2:44405`.

## 5. Instalar as restaurações clássicas

Com o jogo fechado, execute o instalador na raiz do repositório. Faça primeiro a simulação:

```powershell
$origem = '.\MuClient'
$destino = '.\MuMain-099B\out\build\windows-x86\src\Debug'
.\scripts\install-classic-assets.ps1 -Source $origem -Target $destino -IncludeRuntime -WhatIf
```

Confira a origem e o destino mostrados. Em seguida copie e valide os SHA-256:

```powershell
.\scripts\install-classic-assets.ps1 -Source $origem -Target $destino -IncludeRuntime
```

O modo `-IncludeRuntime` inclui o manifesto visual (43 arquivos) e o manifesto runtime (139 entradas, com sons clássicos disponíveis, nomes/tabela de itens). O script só copia arquivos ausentes; valida a origem, detecta conflitos e verifica cada cópia. Ele não baixa recursos nem substitui o pacote `Data` compatível do fork. Se seu cliente clássico estiver em outro local, ajuste `$origem`. Se o jogo for executado de uma cópia de teste, ajuste `$destino` para essa pasta.

## 6. Iniciar e entrar no jogo

Em uma sessão PowerShell, habilite bind local e inicie os quatro servidores:

```powershell
$env:MU_LOCAL_ONLY = '1'
$repo = 'C:\caminho\para\mu-classic-reimagined' # ajuste para a pasta em que você clonou
Set-Location $repo
.\SharpSSeMU\start_servers.bat
```

O `.bat` abre ConnectServer, JoinServer, DataServer e GameServer em janelas separadas. Aguarde o GameServer informar que está pronto na porta 55900. As conexões locais são ConnectServer TCP 44405/UDP 55557, GameServer 55900, JoinServer 55970 e DataServer 55960. Pare cada servidor fechando sua janela ou encerrando o processo; mantenha o PostgreSQL ativo enquanto jogar.

### Cliente C++ restaurado

```powershell
Set-Location MuMain-099B\out\build\windows-x86\src\Debug
.\Main.exe connect /u127.0.0.2 /p44405
```

Use a conta de desenvolvimento criada pelo SQL: `test` / `test`. O primeiro quadro mostra o login restaurado; depois, entre na seleção e no mapa. As restaurações de navios, floresta, HUD e menus pertencem a este cliente.

### Cliente original 0.99B (opcional)

Configure o cliente autorizado para a instância local; o comando guarda uma cópia inicial de `ServerInfo.sse`:

```powershell
py -3 SharpSSeMU/tools/client/configure_client.py show MuClient
py -3 SharpSSeMU/tools/client/configure_client.py set MuClient --ip 127.0.0.2 --port 44405 --from-server SharpSSeMU/src/MuServer.GameServer/bin/Debug/net10.0/GameServer.ini
```

Abra `MuClient/main.exe`, escolha `GameServer_0` e use `test` / `test`. O cliente original é uma instalação separada; as restaurações visuais implementadas no fork C++ não são aplicadas nele.

## 7. Conferir o resultado

- GameServer inicia sem erro de configuração e anuncia a porta 55900.
- ConnectServer lista `GameServer_0`.
- Login `test` / `test` abre a seleção de personagens.
- É possível entrar no mapa, mover, atacar e voltar usando o menu de ESC.
- No cliente C++, login mostra os navios, a seleção mostra a floresta e a HUD tem o fundo e as cabeças de dragão.
- `MuError.log` pode continuar listando arquivos de expansão que o fork referencia e que não fazem parte do 0.99B. Não conclua que todo aviso é fatal: confirme se a tela ou ação correspondente falha. O diagnóstico registrado está em [Fase 0 do cliente](CLIENT_PHASE_0.md).

Para os testes automatizados, consulte [BUILDING.md](BUILDING.md). Para arquitetura, estado e limitações conhecidas, veja [CURRENT_ARCHITECTURE.md](CURRENT_ARCHITECTURE.md), [STATUS.md](STATUS.md) e [NOTICE.md](../NOTICE.md).

## Problemas comuns

| Sintoma | Conferir |
|---|---|
| `cmake` não encontra Ninja ou `cl` | O PowerShell foi aberto pelo Visual Studio 2022 e o componente MSVC x86 está instalado? |
| CMake falha ao procurar `glew32.dll`, `ogg.dll` ou `vorbisfile.dll` | Os DLLs x86 estão em `MuMain-099B/src/bin/`? |
| Cliente fecha dizendo que falta tabela ou arquivo no início | O pacote `data-1dca1ec64c46e125` foi extraído sob `src/bin`? Veja `MuError.log` ao lado do executável. |
| O cliente abre, mas não conecta | Confirme `MU_LOCAL_ONLY=1`, os quatro servidores, as portas e `ServerIP=127.0.0.2`; a conta SQL precisa existir. |
| Tela clássica não aparece | O instalador foi executado com o `MuClient` como origem e a pasta `src/Debug` do build como destino? Confira se o jogo estava fechado durante a cópia. |
| O SQL diz que role ou banco já existem | Não repita comandos de criação às cegas; confira a instância PostgreSQL, a senha e as tabelas existentes. |
