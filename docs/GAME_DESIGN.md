# Design de aventura e progressão

Direção proposta para testar em [Lorencia](VERTICAL_SLICE.md). Valores são hipóteses de balanceamento. O comportamento atual está na [arquitetura](CURRENT_ARCHITECTURE.md).

## Uma região jogável

O jogador deve conseguir identificar um problema na cidade, seguir uma pista visível na paisagem, descobrir uma explicação e mudar sua maneira de enfrentar uma ameaça. Cada conversa dá uma ação verificável e um motivo para executá-la. A primeira pista pode ser repetida. Ninguém perde uma etapa por ter fechado uma janela.

A cidade oferece notícias e comércio. A estrada permite investigar em qualquer ordem. O local de confronto exige uma decisão de combate. Voltar à cidade encerra a história e sugere outro destino. O jogador pode interromper a qualquer momento. Guardar a última descoberta útil, não uma fila de instruções temporizadas.

## Poder e economia

| Origem | Papel proposto | Proteção contra dependência de sorte |
|---|---|---|
| Monstros comuns | Zen, poções e peças básicas | A rota não exige farm extra |
| História | XP, reposição de custos e peça usável | Conclusão individual garantida |
| Desvio opcional | Informação tática, consumível | Mesma luta vencível sem o desvio |
| Boss | Bag própria com chance Excellent | A vitória vale mesmo sem drop |
| Eventos e Chaos Machine | Joias, melhoria e fabricação posteriores | Não exigir aprimoramento aleatório para passar |

Manter itens clássicos negociáveis no teste. Comprar uma arma ajuda na luta. O registro de descoberta e vitória pertence ao personagem. Se o comércio eliminar o desafio, comparar limitar apenas a premiação repetida, vincular um troféu ou exigir uma conquista para equipar. Vinculação afeta troca, chão, armazém e interface. Adiar até observar um problema.

Calcular custo de poções, tempo até a primeira compra e saldo final por classe. Medir poder com e sem item recebido. Se uma classe não consegue equipá-lo com uma distribuição plausível, trocar a peça ou oferecer escolha. Evitar multiplicador global de XP, que também altera todos os mapas.

## Cooperação e disputa

Proposta inicial de crédito para participantes elegíveis presentes na área e ativos na luta. Contar dano ou ajuda efetiva a um participante, registrar o vínculo com o encontro e confirmar etapa individual. Não exigir golpe final ou maior dano. Se suporte efetivo não puder ser medido, testar presença ativa de membro da party e documentar a possibilidade de carona. Acompanhar mortes no fim do combate e desconexões. Garantir nova tentativa sem repetir a investigação.

Para o primeiro teste, mundo compartilhado com uma luta por local e espera curta. Nenhum item de solo disputado bloqueia a história. Validar que ataques de jogadores não impedem a aventura, com duelo voluntário fora da área. Rever política de PK antes de abrir o teste público.

## Depois da prova

Avaliar Noria como investigação ambiental e Devias como estudo de fases. Dungeon e Lost Tower podem ligar testemunhos a ruínas. Atlans, Tarkan e Icarus ficam como possibilidades. Kundun, evolução de classe e asas só entram se derem sentido às decisões do jogador. Antes de construir resgate, sobrevivência ou invasão, comparar BloodCastleManager, DevilSquareManager e spawns de eventos com as regras desejadas. Não presumir suporte a escolta ou invasões específicas.
