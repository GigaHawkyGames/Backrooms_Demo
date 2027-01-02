# Capítulo 1 — Fase 2: Manhã

Data: 30 de dezembro de 2026 · Mapa: `Maps/Chapter1/L_Home_Integration` · Estado: **implementada e testada, à espera da tua avaliação**. A Fase 3 não foi começada.

## 1. Como experimentar

1. Abre o projeto. O mapa principal abre sozinho; carrega em **Play**. A sequência começa no despertar, sem mais nada.
2. **Despertador:** levanta-te, vai à cómoda e carrega em **E**.
3. **Telemóvel:** toca passados 3 segundos, em cima da cómoda. **E** pega e abre, a **roda** escolhe a conversa, **E** entra, **Q** volta. Depois de o apanhares, abre-se com **P**.
4. **Livre:** pequeno-almoço na mesa da cozinha, duas plantas na janela da cozinha, três coisas no chão da sala, recado no frigorífico (**E** e depois **F** para ler), roupeiro no quarto, câmara em cima da secretária.
5. **Chamar o amigo:** no telemóvel, conversa *Best Friend*, **E** para responder e **E** para enviar.
6. Um minuto depois ouves três pancadas. Na porta: óculo com **E** na lente, **F** responde ao sinal, **E** na porta abre.
7. Fala com ele, sai para o patamar e desce. Acaba quando os dois estão na rua, com um título provisório.

Para testar mais depressa: consola (`), `slomo 5`; volta com `slomo 1`.

## 2. O que passou para o mapa principal

| Elemento | Quantidade | Notas |
|---|---|---|
| Portas | 9 | Porta 59 (óculo e pancadas), entrada do prédio, quarto, sala (2 folhas), cozinha, quarto dos pais, casa de banho, varanda. As de dentro começam abertas, como estavam |
| Gavetas | 20 | Cómoda, secretária, mesas de cabeceira, cozinha, consola, toucador, móvel da sala |
| Portas de armário | 26 | Entrada, cozinha, móvel da sala, pais, casa de banho |
| Interruptores | 6 | Um por divisão. O do quarto dos pais é novo: não havia nenhum |
| Tarefas com animação | 4 | Pão, chá e duas plantas |
| Objetos para inspecionar | 12 | Recado, 6 fotografias emolduradas, carrinho, troféu, cubo, máquina digital, câmara de filmar |
| Som | 3 zonas | Apartamento, casa de banho e escadas, com os ambientes e a acústica aprovados |
| Jogador | — | Despertar, telemóvel com o ecrã aprovado, câmara nova, agachar, passos |

Já lá estavam e ficaram iguais: imagem por ambiente (interiores Cinematic + Nostalgia, manhã na rua Nostalgia), Nanite, espelhos e vidros corrigidos, roupeiro.

**Mudei de sítio, para a cena caber:** o urso saiu de cima da cama para cima do roupeiro; a bola foi para debaixo da secretária; os chinelos, a máquina digital e uma cadeira da cozinha andaram uns centímetros; o recado desceu no frigorífico, porque as folhas da planta o tapavam. O ponto de partida do jogador passou da rua para a cama.

O recado antigo estava em russo. Fiz um novo com o texto do GDD, no mesmo papel; o antigo continua no projeto.

## 3. O que ficou de fora

- As 11 personagens de avaliação continuam no mapa para as veres no editor, mas **não aparecem no jogo**.
- Placas, caixas de teste e painel de testes: não passaram.
- Cápsula do tempo e TAA: não passaram. **A inspeção de objetos passou**, porque a cena 3 pede para ver fotografias, objetos e notas; a tua avaliação dela continua em aberto.
- O melhor amigo (V3 provisório) existe no mapa, mas escondido até bater à porta. É a única personagem, porque as cenas 6 e 7 precisam dele.
- Continuam decorativos: fogão, máquina de lavar, portas do frigorífico (batem na parede) e a porta fechada do corredor, que não tem nada por trás.

## 4. Como recuperar a versão anterior

- **Só o mapa:** abre `Maps/Archive/L_Home_Integration_Backup_v2`. É o mapa tal como o gravaste às 21:48, já com os reflexos corrigidos. Para voltar a usá-lo, duplica-o para `Maps/Chapter1`.
- **Tudo:** o commit no GitHub. O trabalho de 29 e 30/12 só fica lá depois de fazeres commit e push.
- Nenhum asset aprovado foi alterado. Os novos têm `C1` ou `Chapter1` no nome; o recado chama-se `Note_Fridge`.

## 5. Cenas

| Cena | Implementada | Testada | Aprovada por ti |
|---|---|---|---|
| 1. Abertura, despertar, despertador | Sim | Sim | Por avaliar |
| 2. Telemóvel, mensagens da mãe e do amigo | Sim | Sim | Por avaliar |
| 3. Exploração livre | Sim | Sim | Por avaliar |
| 4. Pequeno-almoço, sala, plantas | Sim | Sim | Por avaliar |
| 5. Roupa e câmara | Sim | Sim | Por avaliar |
| 6. Espera de 60 s, pancadas, óculo, conversa | Sim | Sim | Por avaliar |
| 7. Descida e conversa até à rua | Sim | Sim | Por avaliar |

O estado das tarefas fica guardado durante o jogo para as fases seguintes: o que foi feito, se o amigo soube que não comeste, se usaste o óculo e se respondeste ao sinal.

## 6. Resultados dos testes

![Manhã: acordar, telemóvel, óculo, conversa e escadas](Images/Chapter1_Phase02/Manha.jpg)

Testes automáticos dentro do jogo, no projeto verdadeiro, com teclas verdadeiras. Entre sítios o jogador é colocado no lugar; as escadas são descidas a pé.

| O que pediste para validar | Resultado |
|---|---|
| Todas as tarefas: pequeno-almoço, sala e plantas | 37 de 37 |
| Só uma tarefa (plantas), e os seis interruptores | 34 de 34 |
| Nenhuma tarefa; mensagem com tudo pendente; sem câmara e em pijama | 32 de 32 |
| Amigo chega enquanto lês o recado: espera, e bate quando fechas | 29 de 29 |
| Chamada e porta repetidas: uma só chegada, uma só conversa | Incluído no anterior e no seguinte |
| Óculo, resposta ao sinal, conversa, reabrir a porta | 29 de 29 |
| Descida até à rua, com pequeno-almoço | 28 de 28 |
| Descida até à rua, sem pequeno-almoço (fala da fome) | 27 de 27 |
| Abertura: três textos por ordem | 2 de 2 |
| 54 portas, gavetas e armários abrem e fecham (a porta 59 é testada à parte) | 54 de 54 |
| 82 coisas ao alcance da mira | 81; o interruptor da cozinha falhou neste, mas funciona no teste dos interruptores |
| Ambiente da manhã, looks, espelhos, personagens escondidas | 9 de 9 |
| Nível de testes aprovado, com o código novo (portas, gavetas, telemóvel, amigo, óculo) | 51 de 51, na cópia de trabalho |

O número "59" da porta foi corrigido no fim. Depois disso repeti a conversa à porta e a descida com pequeno-almoço; os outros testes são de antes dessa correção.

Num ensaio sem mais nada aberto, a 1280×720: quarto 76 fps, sala 66, cozinha 73, patamar 74. Não é comparável com os valores a 1080p da Fase 1.

**Não foi testado:** uma pessoa a jogar do início ao fim, o som ao ouvido (os testes correm sem som), o jogo empacotado com esta fase, e o desempenho no teu ecrã a 1080p.

## 7. Problemas encontrados

Corrigidos:

- As portas de armário raspavam nas vizinhas e não abriam. Passaram a rodar pela aresta da frente.
- Algumas não voltavam a fechar, porque batiam no próprio móvel.
- As plantas da sala estão atrás da cortina de renda e a rega atravessava o tecido. As plantas da tarefa são agora as duas da cozinha.
- O número "59" ficava a flutuar no ar quando a porta de casa abria. Agora anda com a porta.
- O amigo media a distância sem contar com os andares e podia deixar-te para trás nas escadas. Agora espera.

Por resolver:

- A fatia de pão continua a ser o modelo provisório.
- Nas escadas, se ficares muito para trás, o amigo para e espera em silêncio. Não há frase no GDD para isso.
- As fotografias mostram as imagens que já existiam na casa.

## 8. Textos provisórios

Marcados com "(placeholder)" no jogo, porque não existem no GDD:

- Porta antes de tempo: "I'm not ready to go out yet."
- Porta em pijama: "I can't go out in my pyjamas."
- Amigo no patamar, se falares com ele antes de descer: "Take your time. I'll wait here."
- Título final: "End of Phase 2"

Sem marca, mas também meus: os objetivos "Check your phone", "Get dressed" e "Go downstairs with your friend"; os nomes dos objetos ("Framed photograph", "Toy car"…); a legenda "[Three knocks at the front door]"; e "I should grab my camera." na porta, que é a primeira frase do monólogo do GDD.

## 9. Decisões que precisam da tua aprovação

1. **Vestir-se é obrigatório para sair?** Pus que sim, tal como a câmara. O GDD só obriga a câmara.
2. **Descida:** ele começa a descer quando sais para o patamar. Podes voltar a casa e acabar tarefas antes disso.
3. **O óculo e a resposta ao sinal** são opcionais e só ficam registados. Não mudam a conversa.
4. **Descrições dos objetos:** só têm nome. Queres pensamentos do protagonista? Preciso dos textos.
5. **Momentos principais da câmara** na manhã: não escolhi nenhum.

## 10. Funcionalidades pendentes

- Avaliação da cápsula e da inspeção; decisão sobre TAA.
- Vozes, música, modelo final do pão, rostos finais e novo melhor amigo.
- Guardar e carregar (Fase 6).

## 11. Ficheiros para repetir

Em `D:\_Blender&Assets\Blender\Gameplay\Scripts\`: `nota_frigorifico.py` (textura do recado), `ue_f2_dados.py` (textos, objetivos, telemóvel, objetos), `ue_f2_casa.py` (montagem no mapa, corre uma vez sobre o Backup_v2) e `teste_fase2.py` (testes).
