# Plano incremental

**Prioridade atual** — concluir a [Fase 0 do cliente](CLIENT_PHASE_0.md) com validação em jogo antes de iniciar o plano de gameplay abaixo. A numeração da tabela é interna ao protótipo de Lorencia.

Cada etapa deve demonstrar uma melhoria perceptível em [Lorencia](VERTICAL_SLICE.md). Interromper e rever a hipótese se a prova falhar. O [diagnóstico](TECHNICAL_GAP_ANALYSIS.md) descreve os riscos. Nenhuma etapa de implementação foi iniciada nesta análise.

| Etapa | Entrega pequena | Critério para avançar |
|---|---|---|
| 0. Referência | [Ambiente](SETUP.md), personagem novo, rota a pé, compra e combate comum | Registrar tempos, XP, saldo, mapa de nascimento e pontos caminháveis. Confirmar relog com inventário |
| 1. Uma pista | Lumen, um aviso repetível e um local reconhecido pelo GS. Sem prêmio | Outra pessoa acha o lugar, retoma instrução e usa a loja sem ajuda. Se falhar, comparar texto e UI antes de expandir |
| 2. Uma conquista | Definição autoral mínima, duas pistas em qualquer ordem e confirmação no DataServer | Desconectar após cada pista e reiniciar. Sem crédito remoto, repetido ou para outro personagem. Quests de classe intactas |
| 3. Uma luta | Imitador com uma onda, aceleração e limpeza. Sem loot raro | Solo e dupla terminam. Abandono libera área. Spawn ordinário da mesma classe continua igual |
| 4. Uma recompensa | Direito durável, prêmio fixo e sorteio de encontro com pesos controlados | Mochila cheia, concorrência e reconexão preservam valor. Forçar extremos do RNG em testes. Reequipar e relogar preserva opções |
| 5. Aventura inteira | Encadear cinco etapas, desvio de Amy e retorno. Ajustar por classe | Comparação com farm, testes de compreensão e de cooperação descritos na aventura. Decidir revisar, repetir ou expandir |

## Estratégia de teste

- NUnit para transições puras, pré-requisitos, validação de referências, fronteiras de HP e pesos de loot. Fixar relógio e sorteio nos testes quando necessário.
- Integração em PostgreSQL descartável com criação, exclusão, nome reutilizado, duas sessões, save atrasado e falha entre gravação e confirmação. Validar banco e estado reaberto.
- Simulador WorldTestClient para pacotes existentes. Conferir resposta e consequência no servidor. Guardar regressão de loja, quest clássica, XP em grupo, morte por pet e drop comum.
- Cliente clássico para leitura, resolução, clique, chat, animação e navegação. Registrar o que foi observado e qual cliente foi usado. Teste de rede não substitui essa sessão.

Manter a aventura desativável por configuração e preservar progresso ao desativar. Não condicionar o login ao conteúdo experimental. Adiar editor, escolta genérica, instâncias privadas, vínculo de itens e novas regiões até justificar cada custo com o teste.
