# Lorencia · O sino que não tocou

**Proposta de teste, sem implementação.** Uma carroça de remédios chegou sem condutor. Ninguém ouviu o sino da guarda. Lumen acredita em deserção. Hanzo reconhece no eixo marcas de uma ferramenta de resgate. A patrulha desmontou o sino para improvisar uma maca. Seu toque, imitado por uma criatura, continua atraindo viajantes para fora da estrada.

## Local e elenco

Mapa 0. Referências de lojas conferidas em ShopManager.txt local. Lumen (255, 123/135) conhece quem voltou à taverna. Hanzo (251, 116/141) sabe ler o metal. Amy (253, 127/86) reconhece as bandagens da patrulha. Guardas 249 aparecem na tabela de Lorencia. Conferir posições efetivas e serviços no cliente. O sino é um elemento narrado. Nenhum novo objeto gráfico é necessário.

Falas de teste propostas

- Lumen — “A carroça voltou sozinha. Se a guarda fugiu, quem amarrou as feridas do cavalo?”
- Hanzo — “Olhe a dobra. Cortaram o bronze por dentro. É assim que se abre uma tala.”
- Amy — “Ouvi o mesmo toque duas vezes. Na segunda, o sino já estava aqui.”

## Cinco missões

```mermaid
flowchart LR
    A[1 Carroça] --> B1[2 Marca na estrada]
    A --> B2[2 Posto vazio]
    B1 --> C[3 Bronze dobrado]
    B2 --> C
    C --> D[4 Eco da patrulha]
    C -.-> O[Opcional com Amy]
    O -.-> D
    D --> E[5 Último toque]
```

| Etapa e ID proposto | Ação e evidência do servidor | Retorno |
|---|---|---|
| 1. A carroça · lor.carroca | Ouvir Lumen e aceitar perto dela. A loja deve continuar funcionando | Duas pistas e indicação de como revê-las |
| 2. Dois rastros · lor.rastros | Entrar em duas zonas distintas em qualquer ordem. Uma junto à saída da guarda, outra numa curva da estrada. Persistir cada descoberta | Uma marca de ferramenta e um pano ensanguentado. Dica muda conforme a pista faltante |
| 3. Bronze dobrado · lor.bronze | Voltar a Hanzo com ambas as pistas. Ele identifica uma tala e sugere seguir o som | Abre a luta e a investigação opcional |
| 4. O eco · lor.eco | Aproximar-se da clareira, confirmar o desafio e participar da vitória | Vitória persistida e tentativa de loot independente |
| 5. O último toque · lor.volta | Relatar a Lumen que a patrulha resgatou os feridos. Se ouviu Amy, explicar a imitação | XP e peça básica de classe uma vez. Permite repetir a luta por diversão |

**Desvio lor.atadura.** Entre 3 e 4, mostrar o pano a Amy. Ela ensina a reconhecer o chamado dos ajudantes e oferece reposição de uma poção. Sem vantagem permanente. A luta também comunica a mecânica sem essa conversa.

**Reconhecimento obrigatório antes de fixar coordenadas.** Percorrer Lorencia a pé, escolher landmarks visíveis em resolução clássica, testar áreas caminháveis, passagem de monstros, safe zone, saídas e retorno ao morrer. Marcar regiões por mapa e raio. O servidor confirma posição aceita. Não usar coordenadas recebidas como prova isolada. Sem setas ou modelos novos no primeiro teste.

## O Imitador

Usar um modelo hostil comum já visível em Lorencia, escolhido depois da inspeção visual. Associar um identificador de encontro à instância criada. Não mudar globalmente a classe do monstro.

1. Começa com ataque e perseguição normais. Aviso curto ao entrar.
2. Ao cruzar 60% de vida pela primeira vez, o Imitador “toca o sino” e chama dois auxiliares. Priorizar os auxiliares reduz a pressão. Testar se a decisão é perceptível antes de adicionar resistência ou invulnerabilidade.
3. Abaixo de 25%, reduzir o intervalo de ataque em 20% respeitando a animação. Sinalizar antes da aceleração. Um golpe que cruza ambos os limites não duplica a onda. Morte precede novas ações.

Sem participantes por 30 s, encerrar a tentativa e limpar auxiliares. Vitória, reinício ou abandono não devem deixar spawns, alvos ou timers órfãos. Morte dos ajudantes não dispara vitória nem loot especial. Se duas parties chegarem juntas, manter uma instância e avaliar cada participante. Começar com uma rolagem física por vitória. Medir concentração no maior causador de dano.

## Orçamento inicial para simulação

- Testar personagem novo em Lorencia, sem estoque compartilhado. Providenciar entrada de teste para quem nasce em outro mapa. Confirmar rota real por classe antes de prometer acesso universal.
- Meta de 20–30 minutos, luta solo de 60–90 s e nenhuma parada para subir nível. Definir B como XP entre nível inicial e nível-alvo escolhido após medir defesa, dano e consumo com equipamento básico. Medir XP mediana M do percurso obrigatório. Distribuir max(0, B − M) em 10%, 25%, 15%, 30%, 20% pelas cinco etapas, com arredondamento no final. Não retirar XP por matar extras. Recalibrar se alguém depender de sorte.
- Uma rolagem exclusiva experimental por encontro elegível. 70% consumíveis, 25% peça comum com adicional, 5% peça Excellent com uma opção válida. Pesos mutuamente exclusivos, sem sobrepor drop genérico do boss. Validar IDs, requisitos, durabilidade e serial antes de escolher itens. O prêmio fixo final independe do chão. Se a mochila lotar, manter direito de resgate sem duplicação.
- Primeiro teste com história única e só uma rolagem remunerada por encontro inicial. Repetições livres sem nova bag durante a avaliação econômica. Definir elegibilidade em grupos mistos antes de remunerar repetições.

## Como decidir se vale continuar

Comparar sessões de duração igual com personagens equivalentes em farm livre e aventura. Alternar ordem entre jogadores. Registrar tempo perdido, mortes, compras, necessidade de guia, XP, saldo, troca de alvo e reconexões. Pedir que contem o que aconteceu e por que atacaram ou ignoraram os auxiliares.

Meta exploratória com cinco pessoas, ao menos quatro completam sem instrução externa e três explicam a descoberta e uma decisão de combate. Uma conclusão solo por classe inicial testada, uma dupla, uma desconexão entre as pistas e uma mochila cheia. Qualquer duplicação, perda permanente, bloqueio por PvP ou quebra da loja impede expandir. Amostra pequena serve para revisão qualitativa.
