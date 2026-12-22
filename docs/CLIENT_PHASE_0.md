# Fase 0 · Remasterização técnica do cliente

**Estado em 22/12/2026 — investigação estática concluída, prova em jogo pendente.** Prioridade anterior a Lorencia. Congelar gameplay, protocolo e arte. A primeira inspeção foi estática. A execução posterior do fork está registrada ao final. Não há medição de FPS ou validação visual nova. Evidências abaixo vinculadas à revisão 7e3b61b e ao pacote local.

## A primeira decisão

Manter o cliente clássico como referência de comportamento e direção artística. Começar pela comparação de 4:3 e 16:9 nele. O pacote contém o código C++ de uma extensão que chama funções de um executável externo. Não foi localizada a implementação integral do loop original. O outro cliente possui um loop editável, mas o [diagnóstico de UI do próprio fork](../MuMain-099B/docs/ui-099b.md) relata uma tentativa revertida e interface de Season 6. Trocar arquivos de textura não resolve as diferenças de composição.

| Caminho | Vantagem | Custo ou condição para escolher |
|---|---|---|
| Clássico com opções existentes | Melhor referência de aparência e baixo risco para 1080p | Sem evidência de controle completo sobre apresentação, tempos, câmera e entrada |
| Fonte completa autorizada do cliente clássico | Permite alterar projeção e tempo sem trocar a identidade | Não identificada no pacote analisado. Confirmar procedência, build reproduzível e paridade antes de modificar |
| Fork MuMain | SDL, renderizador, tempo e UI acessíveis | Exige conjunto de dados compatível, comparação artística e revisão da licença. Só adotar se demonstrar fidelidade com escopo aceitável |

Não decidir migração pelo número de opções do menu. Caso o caminho clássico não exponha o controle necessário, decidir com o responsável pelo projeto entre obter a fonte adequada e financiar a adaptação visual do fork. Sem reescrita preventiva.

## Evidência do cliente clássico

Inspeção de MuClient/Config.ini, Registro e fontes lidas no RAR em `Source/Source/Emulator 0.99 (2.1.7)/Main`. A correspondência exata entre o código e a DLL instalada não foi comprovada por compilação. Identificadores SHA-256 para repetir o teste local, sem implicar verificação de procedência.

| Arquivo | Identificador |
|---|---|
| main.exe | 72D6C9F5C9175C613747211A870AFBD5026D3E6C97E61E5BF2B13EDFD74B846A |
| Main.dll | 375C28E63CC8B7439E912493097C7FA3CEAD4172070A0000415C4FDF8329B6E8 |

- Main.cpp inicializa Common, Font e Resolution. Resolution.cpp contém seletores de resolução, fonte e lista de movimentos. Índice 2 seleciona 1024×768, 6 seleciona 1600×900 e 8 seleciona 1920×1080. A tabela observada termina em 8. Não inventar índices 9 e 10. Registro HKCU\Software\Webzen\Mu\Config observado com Resolution=8 e WindowMode=1. Isso comprova a preferência gravada. Verificar dimensões do framebuffer e da área útil, especialmente com bordas.
- A extensão usa OpenGL para neblina. Há código de câmera em Camera.cpp que acompanha deslocamento do cursor e código de hit test em HealthBar.cpp. O pipeline completo, cálculo de FOV, projeção do terreno, conversão global dos cliques e escala de interface do executável não estão demonstrados pelos trechos disponíveis. Nada aqui garante 16:9 proporcional.
- Common.cpp contém CalcFPS, delega ao executável e também processa estado de personagem, janela e entrada. Não é evidência de simulação independente. O limite real, cadência de animação e vínculo com combate do binário precisam de medição. Não transferir o valor de 25 do fork para este cliente.
- Font.cpp lê FontInfo e usa CreateFont com NONANTIALIASED_QUALITY na opção personalizada. Config.ini local tem ChangeFontSwitch=0, Tahoma, tamanho 13 e charset 1. Esses parâmetros não provam a fonte ativa com a opção desligada. Testar legibilidade e métricas antes de mudar a rasterização. Janela sem borda selecionável, escala independente da UI e modos acima de 1080p permanecem sem confirmação.

## Evidência do fork editável

Caminhos relativos a [MuMain-099B/src/source](../MuMain-099B/src/source/). Não confundir o config.ini do fork com o da extensão.

```mermaid
flowchart TD
    A[Eventos SDL e timers] --> B{CheckRenderNextFrame}
    B -->|aguardar| A
    B -->|sim e ativo| C[CalcFPS e UpdateSceneState]
    C --> D[Atualização da cena e entrada]
    D --> E[RHI BeginFrame e cena]
    E --> F[Mundo, efeitos e UI]
    F --> G[EndFrame e apresentação SDL]
    G --> A
```

| Área | Implementado no código | Limite da evidência |
|---|---|---|
| API e desenho | Render/RHI/RHI_GL.cpp, Scenes/MainScene.cpp e App/Platform/Windows/Winmain.cpp. Backend OpenGL, passes de terreno, objetos, efeitos e interface, apresentação SDL_GL_SwapWindow | Não medir desempenho apenas pela existência de shaders ou do contador |
| Espera e sincronização | Scenes/SceneCore.cpp usa g_frameTiming. Winmain.cpp executa FrameTimerScheduler antes da decisão de render, tenta VSync e usa GetFPSLimit com frequência do monitor e fallback 60. Há tratamento de foco | Em monitor de 144 Hz o limite não é necessariamente 60. Medir frequência de apresentação e dos updates separadamente |
| Lógica e animação | Scenes/SceneManager.cpp chama CalcFPS e UpdateSceneState dentro de RenderScene. MoveMainScene integra o fluxo. Engine/AI/ZzzAI.h define referência 25 e ZzzAI.cpp limita 25/FPS ao intervalo 0–1. Engine/Object/ZzzCharacter.cpp usa o fator em corrida e velocidade. Física também usa o fator | A 60 FPS o fator nominal é 0,417. Abaixo de 25 satura em 1. Há compensação parcial, sem prova de equivalência em quedas. Não multiplicar de novo grandezas já corrigidas |
| Resolução e modos | UI/NewUI/Options/NewUIOptionWindow.cpp lista 1080p e 1440p. MuApplyWindowResolution usa SDL para janela e fullscreen, com fallback para desktop sem bordas. Data/GameConfig/GameConfig.cpp lê e grava largura, altura e modo em config.ini | 3840×2160 ausente da lista. Fallback não equivale a opção explícita. Verificar dimensão aplicada e restauração ao iniciar |
| Câmera | UpdateResolutionDependentSystems chama CameraProjection::SetupPerspective com FOV e largura/altura e atualiza câmeras de itens. Render/Textures/ZzzOpenglUtil.cpp calcula centro e fatores usados pelo raio | Testar também culling, alcance visual, seleção no chão e restauração após prévia de item |
| UI e mouse | App/stdafx.h define 640×480. HandleWindowResize calcula duas escalas. HandleMouseMotion divide por eixo, trunca e limita. ZzzOpenglUtil.cpp também converte coordenadas por eixo | Em 1080p os fatores são 3 e 2,25. Um quadrado que use ambos vira retângulo 4:3. É um risco matemático por caminho, não diagnóstico visual de todos os widgets |
| Letras | Winmain.cpp registra fontes empacotadas e cria fontes GDI com altura dependente da janela | Não confirma escala configurável. Testar diacríticos, quebra, alinhamento, tooltip, preços e clipping |

No ambiente observado, MuMain-099B/src/bin contém fonts e falta Data. CMake e Ninja não foram encontrados no PATH da sessão. Isso não exclui ferramentas internas do Visual Studio. O [build do fork](BUILDING.md) foi executado posteriormente, conforme registro abaixo. Não preencher essa pasta às cegas com os recursos do outro cliente.

## Experimentos sequenciais

**Regra de passagem** — uma alteração por vez, captura anterior e posterior no mesmo ponto, sessão no jogo e decisão registrada. Se falhar, reverter a alteração isolada ou corrigi-la antes de prosseguir. Testes unitários de geometria e tempo complementam a verificação visual. Nenhum passo libera a etapa seguinte sozinho por ter compilado.

1. **Referência sem patch.** Comparar 1024×768 com 1600×900 em janela e depois 1920×1080 em área que comporte o quadro inteiro. Mesmo personagem, zoom, direção, posição, loja e equipamento. Cronometrar percurso, série de ataques e animação com câmera fixa. Medir resolução real, não tamanho externo da janela. Escolher caminho técnico após observar os resultados.
2. **Projeção.** Se houver distorção, preservar enquadramento vertical e perspectiva clássica, ampliar horizontalmente sem alterar distância de interação. Em câmera perspectiva confirmar relação entre FOV vertical e horizontal com o aspecto. Verificar orbes, silhuetas, limites de mapa, aparecimento de objetos e clique no terreno. Não compensar esticamento trocando zoom.
3. **Layout e entrada.** Se necessário usar uma transformação coerente para UI e seu inverso no mouse. Exemplo para núcleo 640×480 centralizado, escala uniforme s=min(W/640,H/480), deslocamento horizontal (W−640s)/2 e vertical (H−480s)/2. A 1080p o núcleo ocupa 1440×1080 com 240 px de cada lado. Ancorar bordas individualmente onde o desenho pedir. O mundo continua 16:9. Distinguir coordenadas SDL, pixels físicos e área lógica. Rejeitar cliques nas margens, sem limitá-los artificialmente a um botão.
4. **Modos.** Reutilizar alternância já existente. Adicionar seleção explícita sem borda apenas se ausente. Verificar Alt+Tab, foco, cursor, área cliente, DPI e retorno após minimizar. Salvar modo efetivo e última janela válida. Restaurar opção segura se trocar de monitor.
5. **Resoluções.** Validar 1080p, depois 1440p, depois 3840×2160, um modo por rodada. Adicionar somente lacunas. Confirmar tamanho do alvo de render e apresentação sem ampliação de imagem menor. Em cada modo repetir cenário e reiniciar duas vezes.
6. **Escala e texto.** Testar uma opção de escala por vez, mantendo arte e tipografia. Medir as letras com o mesmo tamanho usado no desenho. Conferir chat, acentos em português, números, inventário, loja, tooltip e nomes. Verificar persistência de escala e legibilidade após reinício.
7. **Tempo.** Medir antes de mudar. Se o ritmo for correto, aproveitar limitador existente. Se houver dependência, separar apenas o subsistema identificado. Avaliar passo fixo na cadência de referência medida, acumulador limitado e interpolação visual. Entrada, pacotes, eventos de som e dano não podem duplicar por quadro. Não alterar ticks do servidor para atingir FPS.
8. **Regressão.** Repetir no login, seleção, cidade, campo e combate em grupo. Comparar animações, áudio e enquadramento. Somente após aprovação explícita dos resultados liberar a primeira mudança de gameplay.

## Critérios de aceitação propostos

- Windows reportou uma tela 2560×1080. Para referência 16:9 sem esticar em desktop ultralargo, centralizar 1920×1080 com 320 px de cada lado. Não confundir essas margens com a geometria de UI. A saída física nativa 1440p e 4K exige uma tela adequada. Render fora da tela pode testar geometria e custo, não certifica legibilidade física.
- Tolerância inicial de 1% na razão largura/altura de elementos sabidamente circulares ou quadrados comparados ao controle. Conferir centro, bordas, cantos, 20 cliques em alvos pequenos, arrastar item e selecionar o mesmo tile. Zero ativação indevida. Repetir em 100% e 150% de DPI quando disponíveis.
- Para cada resolução, registrar GPU, driver, frequência, modo e VSync. Após 30 s de aquecimento, medir três sessões de 120 s por cenário. Meta provisória de 59–61 FPS em monitor de 60 Hz ou limitador a 60, mediana perto de 16,67 ms, p95 ≤18 ms e p99 ≤25 ms. Separar carregamentos e contar pausas acima de 33,3 ms. Não prometer desempenho sem especificar hardware.
- Repetir rota e sequência de 30 ataques com atributos constantes em cada cadência, incluindo queda de FPS e retorno de foco. Comparar tempos, distância, golpes aceitos pelo servidor, ciclos de animação, som e uso de itens contra a variação do controle. Nenhuma ação extra ou perda reproduzível. Investigar desvio temporal sistemático acima de 2% antes de aprovar.

| Registro | Resultado | Próxima evidência |
|---|---|---|
| F0.0 · inventário | Código e preferências inspecionados. Sem processo main ou MuMain ativo na consulta | Sessão de referência com binário de procedência confirmada |
| F0.1 · comparação | Pendente | Anotar build, resolução real, DPI, posição, duração, capturas, medições e decisão |
| F0.2 em diante | Aguardando teste anterior | Uma linha por mudança com falha, correção, repetição e aprovação |

## F0.1 · Primeira execução do fork em 22/12/2026

Resultado observado no Windows. Build x86 Debug concluído e 152/152 testes CTest aprovados. A inicialização com dados clássicos parou antes do login. Não há validação de FPS, câmera, layout ou conexão do fork.

- Instalado Visual Studio 2022 Build Tools com C++ e SDK. Usados CMake 3.31.6, Ninja 1.12.1 e .NET 10. Executado scripts/setup-thirdparty.ps1. O ambiente vcvars32 selecionou x86 também para o gerador ResxGen. Definir Platform=AnyCPU na sessão de build permitiu usar o runtime instalado para o gerador, preservando o destino nativo x86.
- O clone omite arquivos necessários. A regra LOG/ ignora src/source/Core/Utilities/Log. Seis arquivos locais vieram da revisão 0702144c8446cef41e4b28b95576376aae93f2e4 de sven-n/MuMain, cujo App/stdafx.h coincide com o hash do fork. Isso não prova equivalência do conjunto inteiro. Não incluir esses arquivos no Git.
- Em MuMain-099B/src/bin foram preparados glew32.dll Win32 da distribuição GLEW 2.2.0, ogg.dll e vorbisfile.dll do cliente local e config.ini.template com janela 1024×768 e 127.0.0.2 porta 44405. O Data clássico foi copiado apenas para o diretório de execução Debug, sem modificar o original. Um clone limpo não contém essas dependências.
- Para repetir com os pré-requisitos locais, abrir o prompt de ferramentas x86 do VS 2022 na pasta MuMain-099B e executar os comandos a seguir. O último reproduz a falha enquanto os dados estiverem incompletos.

```bat
set Platform=AnyCPU
cmake --preset windows-x86 -DBUILD_TESTING=ON
cmake --build --preset windows-x86-debug --parallel 8
cd out\build\windows-x86
ctest -C Debug --output-on-failure
cd src\Debug
Main.exe connect /u127.0.0.2 /p44405
```

MuError.log registrou `Data\Local\Mix.bmd - File not exist.` O construtor CMixRecipeMgr em [MixMgr.h](../MuMain-099B/src/source/GameLogic/Items/MixMgr.h#L266) abre a tabela, contrariando a observação histórica em [protocol-099b.md](../MuMain-099B/docs/protocol-099b.md#L389).

Comparação de caminhos, ignorando caixa, com src/bin/Data da revisão de referência encontrou 9.724 de 13.160 caminhos ausentes no Data clássico. Não significa que todos sejam obrigatórios. Há diferenças em interface, itens, monstros e tabelas. Próxima prova com conjunto Data compatível e autorizado em diretório de teste separado. Não simular tabelas vazias nem ignorar erros de carga.

## F0.1 · Seleção de servidor validada com o pacote data-1dca1ec64c46e125

O pacote teve o SHA-256 conferido com a publicação do MuMain. A cópia de teste fica em `MuMain-099B/out/test-1dca1ec64c46e125/`. Para repetir, use um diretório separado com Data e fonts desse pacote, Main.exe recompilado, DLLs e config.ini apontando para 127.0.0.2 porta 44405 no modo local. Inicie dentro desse diretório. Não misture as tabelas com o Data clássico. Depois de recompilar, atualize também o executável da cópia de teste.

O pacote inclui ServerList.json e não traz ServerList.bmd. Sem grupos clássicos carregados, o seletor agora exibe grupos numerados segundo os canais que o ConnectServer anuncia. Clique no grupo e escolha o canal. A apresentação personalizada do JSON, incluindo rótulos VIP e PvP, não é interpretada. Com grupos BMD disponíveis, o layout clássico continua sendo usado.

Validação em x86 Debug com 152 testes CTest aprovados. O jogador confirmou seleção e entrada no jogo. A sessão registrou arquivos ausentes de itens, nomes de NPCs, habilidades de monstros, sons e texturas. Verificar inventário, lojas, nomes e combate antes de considerar o pacote plenamente compatível. Não houve validação de desempenho ou widescreen nesta rodada.

## Instalador dos recursos 099B

O instalador ativa a HUD com dragões, o login com navios e a seleção na floresta em uma única execução. Ele exige uma instalação 0.99B autorizada como origem e o cliente recompilado com o pacote Data compatível como destino. O script não baixa arquivos, não compila o cliente e não instala o pacote Data base. Copiar o Data inteiro do 0.99B sobre o do fork pode impedir a inicialização.

Feche o jogo e abra o PowerShell na raiz do projeto. Ajuste os caminhos abaixo. Se você roda o jogo a partir de uma cópia de teste, indique essa pasta como destino. Os dois parâmetros também aceitam a própria pasta Data.

```powershell
$origem = '.\MuClient'
$destino = '.\MuMain-099B\out\build\windows-x86\src\Debug'
.\scripts\install-classic-assets.ps1 -Source $origem -Target $destino -WhatIf
.\scripts\install-classic-assets.ps1 -Source $origem -Target $destino
```

A primeira chamada simula a instalação. A segunda confere os hashes SHA-256 de [43 arquivos](../scripts/classic-assets.csv), copia apenas os ausentes e verifica as cópias. Arquivos de outras distribuições podem ter os mesmos nomes e conteúdo diferente. Se faltar um recurso, a versão divergir ou houver conflito no destino, o script lista os problemas antes de copiar. Confira a origem e guarde os arquivos conflitantes em outra pasta antes de repetir. Se uma cópia for interrompida, execute novamente para completar os arquivos ausentes.

Abra o executável do destino. Confira os três navios e a fada no login, os cavaleiros na seleção e as cabeças de dragão na barra após entrar no jogo. As seções abaixo descrevem a alternativa manual e como desativar cada restauração.

## F0.1 · Barra inferior clássica opcional

Com o jogo fechado, crie `Data/Interface/Classic099/` ao lado das demais pastas da interface do cliente compilado. Copie os oito arquivos abaixo de uma instalação 0.99B autorizada. Mantenha os nomes e não substitua as texturas modernas. O script install_bar.py usa outro método e não é necessário.

- Fundo — menu01_new.OZJ, Menu02.OZJ e Menu03_new.OZJ.
- Vida, veneno, mana e AG — Menu_Red.OZJ, Menu_Green.OZJ, Menu_Blue.OZJ e Menu03_new_AG.OZJ.
- Cabeças de dragão — Menu04.OZT, espelhada à direita.

Inicie o executável recompilado. Na cópia de teste local ele se chama Main-Classic.exe. Se faltar algum dos oito arquivos, o cliente usa o layout anterior. Para desativar a barra, renomeie a pasta para Classic099.off e reinicie o jogo.

A barra mostra Q/W/E e a habilidade selecionada. R e os atalhos numéricos continuam no teclado, sem ícones na barra. O ícone de grupo abre a party. A barra de experiência representa o nível inteiro. O botão da loja de cash e o indicador de escudo ficam ocultos.

O jogador confirmou a barra e as cabeças de dragão em jogo. Ainda é preciso conferir o alinhamento em widescreen, as áreas de clique, a troca de habilidade, as poções e os indicadores durante o combate. Os testes automatizados não cobrem a aparência da HUD.

## Login com navios em teste

A cópia local Main-Frota9.exe aceita os mesmos argumentos de conexão do cliente. Para ativar a cena em uma compilação nova, crie Data/ClassicHarbor ao lado do executável e copie os arquivos locais da versão clássica para essa pasta, sem subpastas.

- De Data/Object6, use Object31.bmd, TileGround03.OZJ, ship01.OZJ, ship03.OZJ a ship07.OZJ e ship05.OZT a ship07.OZT.
- De Data/Logo, use sky5.ozj, sky0.OZJ, sky3.OZJ, wave.OZJ, logo.ozj e logo2.ozj.

Para voltar ao cenário anterior, renomeie ClassicHarbor e reinicie. Os recursos ficam fora do Git.

A câmera, a formação dos navios, os rastros, o brilho do logo e as lanternas são aproximações baseadas nos prints da versão 99B. Object31 usa TileGround03 no casco e no mastro. A tripulação usa os modelos de classe do cliente. O painel de diagnóstico detalhado fica oculto no login e o seletor centraliza um grupo único, inclusive sem ClassicHarbor.

Validado em janela de 1024 × 768 até o formulário de autenticação. Ainda falta conferir a transição para personagens, o retorno ao login, vários grupos e 16:9. A fada usa o modelo Helper01.bmd do cliente, com luz e partículas sobre a elfa. O jogador aprovou a cena em jogo. A moldura original do seletor ainda não foi reproduzida.

Para testar a cópia local, execute na raiz do projeto em PowerShell

```powershell
Set-Location MuMain-099B\out\test-1dca1ec64c46e125
.\Main-Frota9.exe connect /u127.0.0.2 /p44405
```

## Seleção de personagens na floresta

Com o instalador atualizado, os 18 recursos de seleção de Data/Logo ficam em Data/ClassicSelection. O cliente recompilado usa essa pasta automaticamente. Renomeie a pasta com o jogo fechado para voltar à cena anterior. A cópia de teste local Main-Selecao.exe inclui também as restaurações anteriores.

A floresta, a lua, a grama e as molduras usam as texturas clássicas. A composição é aproximada. Os personagens continuam em 3D e a grama é desenhada em camadas. O botão New Character aparece quando há vaga. Selecione um personagem para exibir OK e Delete. Esc abre o menu. O diálogo de criação e as regras de confirmação de exclusão continuam os do fork.

Para conferir os cliques, selecione um personagem uma vez e use OK. Verifique também Enter, duplo clique, retorno à seleção e alinhamento após trocar a resolução. Para testar criação, abra a janela e cancele sem confirmar mudanças.

## Janela, cursor e menu de ESC

No login e na seleção, o cliente desenha o cursor sobre as opções e os diálogos. Ao sair da tela cheia, recupera o último tamanho de janela da sessão. Se a janela não couber na área útil ao iniciar ou retornar, tenta um tamanho menor. A configuração local foi conferida em 1600 × 900 com Windowed=1.

No mapa, use ESC para trocar de personagem ou sair. O cliente envia F1/02 pela conexão da partida e processa a confirmação mesmo quando o servidor fecha a conexão logo após responder. O teste de protocolo cobre os três destinos. Em jogo, o jogador confirmou a volta à seleção, a reentrada no mapa e a saída. A troca de servidor ainda precisa de teste manual.
