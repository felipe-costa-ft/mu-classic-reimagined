# Lacunas técnicas e decisões abertas

**Parecer.** A base é adequada para testar uma aventura local com a identidade clássica. O maior reaproveitamento está no mundo, combate, inventário, conexão e persistência básica. A parte decisiva da experiência, dar pistas compreensíveis e reconhecer conquistas de forma durável, requer trabalho novo. Não há evidência suficiente para estimar porcentagem de reaproveitamento ou prontidão para operação pública.

A coluna de evidência resume o [levantamento por método](CURRENT_ARCHITECTURE.md). As demais são propostas.

| Capacidade | Evidência no código | Trabalho mínimo | Cliente clássico |
|---|---|---|---|
| Mundo, equipamentos, skills e efeitos | GameMap, PlayerObject, PlayerAttackMath e parciais do handler | Reaproveitar, medir dano e custo por classe | Nenhuma mudança prevista com IDs existentes |
| NPCs e conversa | SpawnNpc, 0x30, lojas, NoticeSend | Adaptar interação sem tomar o lugar da loja | Testar foco, texto, acentos, limites e comandos |
| História e investigação | QuestTable e objetivos Item/Money | Criar etapas, pistas paralelas, retomada e condições | Avisos podem bastar. Diário visual novo exige trabalho no cliente |
| Progressão | Quest binária e save do personagem | Criar estado independente, recibos e recuperação | Servidor se o resumo couber nos canais atuais |
| Encontro | TickMonsterAIAsync, SpawnOne e callbacks de morte | Adicionar estado por tentativa, limiares, limpeza e participação | Reusar ataques e efeitos. Nova barra de fase ou marcação no terreno exigiria suporte visual |
| Drop | Bags por classe, opções Excellent, posse por dano | Resolver bag por encontro e separar crédito da posse | Servidor para itens representáveis. Testar tooltip e persistência |
| Social | Party, troca, duelo, PK e criação de guilda | Verificar suporte, crédito, exclusão de PvP não consentido e guilda após relog | Servidor para regras. Novos seletores de consentimento podem exigir UI |
| Ferramentas | AdminPanel, tabelas externas e configuração INI | Validação offline e arquivos autorais separados | Nenhuma UI administrativa nova no protótipo |

## Três decisões que afetam o custo

1. **Apresentação.** Começar com uma mensagem curta e ação explícita próxima de um NPC. É barato e reversível, mas pode ser intrusivo ou ilegível. Um comando de resumo é opção se chegar ao servidor. Alternativa intermediária é testar se os recursos locais de quests aceitam textos adicionais, com risco de colisão de índice e distribuição de arquivos. Nova UI no fork C++ oferece liberdade e custa fidelidade visual, manutenção e revisão de licenças. Não assumir que A1 transmite prosa. Não iniciar port do cliente antes de testar o texto real.
2. **Estado.** O blob clássico é compacto e já viaja entre processos, porém cada índice oferece quatro estados, há normalização de entrada e dependências do cliente. Preferir tabela separada via DataServer para um fluxo que sobrevive a reconexão. Custo de SQL, mensagens internas e migração. Arquivo local serve para autoria, não para progresso compartilhado. Evitar segundo escritor direto no banco a partir do GS.
3. **Encontro.** Uma classe dedicada aproveita o lookup das bags se for reconhecida pelo cliente. Trocar a bag de uma classe existente pode contaminar spawns comuns. Preferir associar o identificador da tentativa ao objeto do servidor, reaproveitando modelo já conhecido. Instância privada reduz disputa e exige isolamento de mapa, visibilidade e grupos. Adiar.

## Desenho mínimo proposto

- Uma definição autoral JSON por aventura com versão, ID estável, etapas, falas, pré-requisitos, alvos, condição todas ou qualquer e referência de recompensa. Usar System.Text.Json inicialmente. Comparar com o leitor de tabelas atual caso a estrutura permaneça plana. Não construir linguagem de scripts. Somente interação, entrada em região e vitória no primeiro ciclo.
- Na carga, rejeitar IDs repetidos, pré-requisito ausente, ciclo sem saída, objetivo inalcançável, mapa ou item inválido, peso negativo, soma diferente do total e opção Excellent incompatível. Mensagem de erro deve apontar arquivo e etapa. Manter versão de conteúdo no progresso. Não zerar estados desconhecidos silenciosamente.
- O GS identifica a ação legítima e calcula transição com estado e evidência do mundo. O DataServer verifica a revisão esperada e confirma a mudança. Evitar uma escrita por tick. Registrar só mudança de etapa ou pista. Manter as regras fora de ClientProtocolHandler.
- Para prêmios, chave única por identidade durável do personagem, aventura, etapa e execução. O nome pode ser reutilizado. Decidir entre identidade imutável ou remoção transacional da progressão no ciclo de exclusão. Não contar nova versão de texto como nova execução.
- Persistir conclusão e direito a prêmio juntos. Para resgatar, serializar a operação por personagem, confirmar revisão e persistir a mutação de inventário/XP e consumo do direito atomicamente. Repetição após timeout consulta o resultado anterior. Um snapshot antigo do autosave não pode desfazer o prêmio. Se isso ainda não for garantido, limitar a prova à descoberta sem valor econômico. Recibo isolado não resolve concorrência.

## Riscos prioritários e evidência pendente

| Prioridade | Incerteza | Prova necessária |
|---|---|---|
| P0 | Conversa interfere na loja ou passa despercebida | Jogador sem instrução consegue ouvir e retomar a pista e ainda comprar |
| P0 | Queda entre crédito e save, inventário cheio, dois pedidos simultâneos | Interromper antes e depois do commit e verificar exatamente um resultado após relog |
| P0 | Mistura de dados e distribuição de terceiros | Inventariar origem e autorização antes de disponibilizar build |
| P1 | Pet, DoT, grupo e dano simultâneo contornam regra | Matriz de mortes e duas parties. Uma vitória por tentativa, sem alterar monstro comum |
| P1 | Escala e latência | Medir tempo de tick e SQL com carga representativa antes de aumentar mundo |
| P1 | Exposição pública | Rever credenciais de teste, senhas, binds, painel, logs e recuperação. Ambiente atual é local |

## Código e recursos

Conforme [LICENSE](../LICENSE) e [NOTICE](../NOTICE.md), contribuições originais do projeto, documentação e servidor C# são MIT. O aviso distingue as adições 099B do código herdado de MuMain, cujo upstream é descrito como sem licença publicada. A situação atual do upstream não foi revalidada externamente. O aviso lista SDL3/SDL_mixer sob zlib, ImGui e MudBlazor sob MIT e Npgsql sob PostgreSQL License.

Cliente, marca, recursos audiovisuais e dados do jogo são de terceiros. SSeMU e suas tabelas são descritos como proprietários. A posse local do RAR não prova autorização para redistribuir. Manter conteúdo autoral separado, revisar origem dos recursos e termos aplicáveis antes de publicação. Este inventário documental não determina direitos de uso.
