# Arquitetura observada · 0.99B

Inspeção do commit `7e3b61b` com alterações locais preexistentes no Windows. Caminhos de código abaixo relativos a [SharpSSeMU/src](../SharpSSeMU/src/). GS significa [MuServer.GameServer](../SharpSSeMU/src/MuServer.GameServer/). As referências por método são mais estáveis que números de linha. Ver também [arquitetura original](ARCHITECTURE.md) e [estado declarado](STATUS.md). Existência de um handler comprova código, não paridade em jogo.

## Processos e limites observados

```mermaid
flowchart LR
    C[Cliente] -->|TCP 44405 lista| CS[ConnectServer]
    C -->|TCP 55900 jogo| GS[GameServer]
    GS -->|UDP 55557 presença| CS
    GS -->|TCP 55970 conta| JS[JoinServer]
    GS -->|TCP 55960 personagem| DS[DataServer]
    JS --> PG[(PostgreSQL)]
    DS --> PG
    A[AdminPanel local 5281] --> PG
    A --> D[Data implantado]
    D --> GS
```

- C# e .NET 10. Cada servidor tem seu Program.cs e configuração local. MuServer.Shared fornece leitura de scripts, INI, pacotes e registro de logs. JoinServer e DataServer usam Npgsql 8.0.3. O painel ASP.NET Core/Blazor usa MudBlazor 9.9.0. Seu Program.cs resolve caminhos do GameServer e conexão do DataServer. É uma ferramenta administrativa com acesso direto ao banco. Alterações concorrentes com um personagem online precisam de teste.
- [Solução](../SharpSSeMU/SharpSSeMU.sln), [deploy](../SharpSSeMU/deploy_configs.py) e [SQL](../SharpSSeMU/db/postgres/) são etapas distintas. O deploy copia dados externos para bin/Debug/net10.0. Editar somente a cópia implantada perde trabalho em uma nova implantação. Os cinco binds condicionais MU_LOCAL_ONLY foram adicionados após a revisão analisada. Use o [guia de ambiente](SETUP.md) para ativá-los.
- A base C# segue o protocolo SSeMU 2.1.7 para MU 0.99B. O rótulo de conexão local 1.02.00 é enviado como 10200 pelo simulador. O cliente consulta F4:02 e F4:03, abre outra conexão com o GS, recebe F1:00, autentica com F1:01 e solicita personagens com F3:00. O ConnectServer não encaminha a partida.
- Cabeçalhos C1/C2 e C3/C4 com comprimentos diferentes e tratamento de transporte em MuServer.Shared/Protocol e MuServer.GameServer/Net e nos clientes. Preservar tamanhos, sentido, codificação e versões dos pacotes. O teste local anterior confirmou lista, endereço, login e lista de personagens. Isso não comprova a interface de quests.

## Caminho de uma ação

[Program.cs](../SharpSSeMU/src/MuServer.GameServer/Program.cs) compõe tabelas, registros, serviços e managers. [ClientProtocolHandler](../SharpSSeMU/src/MuServer.GameServer/Protocol/ClientProtocolHandler.cs) e seus arquivos parciais ligam sessões às regras. World contém tanto cálculos como estado mutável. Não há uma fronteira única que separe toda a lógica do transporte.

1. **Entrada e mundo.** A sessão recebe dados do DataServer, preenche PlayerObject e registra o personagem. World/ViewportTicker.cs define intervalo de 200 ms. Atualiza visibilidade, itens, regeneração, respawn, grupos, salvamento e IA em cadências próprias. O intervalo não garante tempo real sob carga. STATUS registra varredura quadrática entre jogadores.
2. **Combate.** Ver World/PlayerAttackMath.cs, ItemCombatMath.cs, PlayerObject, parciais Skills, Pvp, Debuffs e Knockback. Há caminhos diferentes para ataques, habilidades e auxiliares. Reaproveitar recálculo de atributos, efeitos e mensagens. Uma regra de fase aplicada só ao ataque básico deixaria outros danos de fora.
3. **IA.** TickMonsterAIAsync procura o jogador elegível mais próximo entre observadores ao adquirir alvo, considera mapa e zona segura, movimenta sem alvo dentro de limites e usa distância, alcance e intervalo para atacar. GetMonsterAttackSkill escolhe apresentação de ataque. Verificar trajetórias com obstáculos no mapa real. Não foi identificado editor de fases por encontro.
4. **Morte.** OnMonsterDeathAsync notifica observadores e managers de Kalima, Blood Castle, Chaos Castle e Devil Square. A distribuição de experiência considera dano e party. TryDropLootAsync seleciona TopDamager, que pode diferir do golpe final. Certas classes como guardas 249 não soltam itens. Uma bag de classe encontrada por DropByMonsterClass encerra o fluxo antes do drop de quest. Seguem tentativa de item de quest e LootRoller. Ver World/ItemBags.cs, LootTables.cs e GroundItem.cs. No sorteio genérico, nível do monstro ≥25 habilita a tentativa Excellent por milhão por mapa, com nível de seleção reduzido em 25. Essa regra não define a chance de uma bag específica.
5. **Eventos.** Os managers têm estado e chamadas explícitas. Program.cs separa spawns tipo 4 para eventos. World/DropEventManager.cs e ChaosMixLogic.cs oferecem precedentes de eventos e fabricação. Adicionar uma chamada bem delimitada é uma opção antes de criar um barramento global. Suporte a scripts narrativos arbitrários não foi demonstrado.

## NPCs e quests clássicas

MonsterInfoTable e MonsterSpawnTable.LoadAll alimentam MonsterRegistry.SpawnAll. ShopManagerTable alimenta SpawnNpc. SpawnOne, Remove e Respawn são pontos a estudar para encontros temporários. Verificar ocupação, visibilidade e limpeza. No pacote local, Data/Monster/Spawn/000 - Lorencia.txt contém guardas 249 e Data/ShopManager.txt contém os comerciantes da [aventura](VERTICAL_SLICE.md). O índice alocado em execução não é uma identidade persistente.

- Opcode 0x30 chama OnNpcTalkAsync. Ele procura o índice, verifica mapa e consulta QuestTable.NpcTalk por classe de NPC **antes** de serviços especiais e loja. Usar só a classe pode afetar várias cópias. Para novas ações, validar também proximidade, contexto e etapa no servidor.
- Config/QuestTable.cs, QuestObjectiveTable.cs e QuestRewardTable.cs carregam Quest.txt, QuestObjective.txt e QuestReward.txt. Há filtros de classe, evolução, nível e estado. A0 pede informação, A1 comunica estado e A2 chega a OnQuestStateAsync. O servidor verifica requisito, remove objetivos, aplica recompensa, grava estado e chama SaveCharacterAsync. Objetivos concretos incluem Item e Money. Ramos de recompensa incluem Point, Change1, Hero e Combo. O envio do pacote Combo sozinho não comprova todo o desbloqueio.
- Quest usa 50 bytes e dois bits por índice. Os estados são normal, aceita, concluída e cancelada. Há normalização para 0xFF em certas entradas de personagem sem evolução. A capacidade binária não garante textos ou índices livres no cliente. Não reutilizar o campo como diário geral.
- [NpgsqlCharacterDataRepository](../SharpSSeMU/src/MuServer.DataServer/Db/NpgsqlCharacterDataRepository.cs) cria a partir dos padrões de classe e lê/grava a linha character, chave name. Inventário, habilidades, quest e efeitos são campos binários. A gravação de personagem passa pelo pacote interno C2:30. Há salvamento periódico e na saída. SaveCharacterAsync envia CharacterInfoSaveSend e chama SavePetInfoAsync. O método não aguarda confirmação explícita do commit de ambos. Auditar exclusão e recriação do mesmo nome.
- Há fluxos de troca, party, PK e duelo. OnGuildCreateAsync altera GuildName e GuildStatus e responde ao cliente. Persistência completa de guildas, recuperação de trocas interrompidas e PvP estritamente voluntário não foram validados.

## Dois clientes distintos

O cliente usado aqui é MuClient/main.exe com Main.dll, ServerInfo.sse e Data externos. O [configurador](../SharpSSeMU/tools/client/configure_client.py) altera conexão, versão e serial. Nenhuma dessas opções cria uma tela. ChatPacketBuilder.NoticeSend e OnChatAsync existem. Legibilidade, acentos, foco da loja e comandos que chegam ao servidor exigem teste visual.

[MuMain-099B](../MuMain-099B/) é outro executável, C++ com CMake, SDL3/SDL_mixer, biblioteca de protocolo gerada e testes próprios. Inspecionar src/source/Network/Server/WSclient.cpp, GameLogic/Quests/CSQuest.cpp e UI/NewUI/Quests/NewUINPCQuest.cpp. O fork tem código de UI editável e aparência de temporada posterior segundo o README. Alterações nele não afetam main.exe. Não foi compilado nesta análise. A contagem de opcodes do STATUS não mede compatibilidade visual ou de gameplay.
