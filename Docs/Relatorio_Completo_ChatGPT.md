# BACKROOMS: relatório completo do projeto

29 de dezembro de 2026. Escrito pelo Claude, que constrói o jogo no Unreal, para outro assistente que ajuda no design e na narrativa.

## 0. Como usar este relatório

- Descreve **o que existe no projeto**. A história e as decisões criativas estão no GDD; o último que o Claude encontrou é a **v0.6**. Se existir uma versão mais recente, é essa que manda na narrativa.
- "Aprovado" quer dizer que o criador disse que sim. "À espera" quer dizer que está feito e a funcionar em testes, mas ainda não foi aprovado.
- O criador trabalha sozinho, com ajuda de IA. Fala português de Portugal. **Os textos do jogo são em inglês.**

## 1. O jogo em poucas linhas

Terror psicológico em primeira pessoa, single-player, em Unreal Engine 5.8 (C++ e Blueprints). Passa-se num bairro soviético fictício, a 7 de outubro de 2012. Dois amigos de infância passam o último dia juntos antes de um deles mudar de cidade.

- **Chapter 1, Home:** a manhã em casa, o bairro, a mercearia, o regresso e a exploração noturna de um escritório abandonado. Acaba quando a parede atrás do protagonista dá lugar a um corredor amarelo.
- **Chapter 2, Backrooms:** exploração, falso regresso a casa e revelação pelo óculo da porta.
- Na demo não há monstros, ataques nem perseguições.

## 2. Estado geral

| Área | Estado |
|---|---|
| Bairro exterior (remodelação v9) | **Aprovado**, no mapa principal |
| Ambientes de manhã, dia, fim de tarde e noite | **Aprovados**, no mapa principal |
| Noite mais escura e nevoeiro nos limites do bairro (v10) | No mapa principal, à espera de aprovação |
| Apartamento 59 e zonas comuns do prédio | Remodelados no projeto, à espera de aprovação |
| Escritório abandonado, sala amarela e mercearia (interiores) | Construídos, carregam sozinhos quando o jogador se aproxima |
| Corpos, roupa e animação de andar das personagens | **Aprovados** |
| Rosto e cabelo do protagonista (V4.2) | **Aprovado**, ainda não está no jogo |
| Rosto e cabelo do amigo e dos nove NPC (V4.2) | Feitos, à espera de aprovação, ainda não estão no jogo |
| Sistemas de gameplay (V4 e V5) | Só no nível de testes, à espera de aprovação |
| Backrooms, Level 0 (Chapter 2) | Protótipo visual, à espera de aprovação |
| História jogável do princípio ao fim | **Não existe ainda** |

**O mais importante:** o cenário e os sistemas existem, mas estão separados. O bairro não tem gameplay, e o gameplay vive num nível de testes. Juntar os dois é o próximo grande passo e precisa de autorização do criador.

## 3. Cenário

### Bairro (`L_Neighborhood`)

- Blocos residenciais soviéticos, pátios, parque infantil, garagens, mercearia, escritório abandonado, estradas e vegetação.
- Quatro estados de ambiente: manhã, dia, fim de tarde e noite. Trocam luz, céu, nevoeiro e janelas acesas.
- Os limites do mapa são barreiras invisíveis, disfarçadas com nevoeiro.

### Interiores

- **Apartamento 59**, do protagonista, refeito a partir de 12 fotografias de referência do criador, e as zonas comuns do prédio.
- **Mercearia.**
- **Escritório abandonado**, com vários pisos, escada para o telhado, objetos narrativos e a sala amarela no fim do corredor do segundo andar. A sala tem dois estados (A e B) preparados para a transição; falta o sistema que faz a troca. Por decisão do criador, não tem luzes ligadas por agora.
- As fotografias e os cartazes com pessoas estão a **preto de propósito**. O criador vai trocá-los.

### Backrooms, Level 0 (`L_Backrooms_Prototype`)

- Seis zonas ligadas, em três alturas: uma travessia, um grande salão de pilares, escadas, uma galeria e pisos inferiores.
- Só arquitetura e luz. Não tem história, puzzles, sons, luzes a falhar nem portas interativas.
- O escorrega é uma rampa que também se sobe. Um escorrega só de descida exige uma decisão do criador.

## 4. Personagens

- **Protagonista:** adolescente, cerca de 1,62 m (altura por confirmar). **Melhor amigo:** 16 a 17 anos, 1,76 m de origem.
- **Nove NPC:** lojista, homem e mulher de meia-idade, homem e mulher jovens, homem idoso e três crianças (6, 9 e 12 anos).
- Rostos novos no estilo V4.2: poucos polígonos, realismo dado pelas texturas, cabelo em malha. Cada um tem 52 expressões faciais.
- Andam e correm em oito direções e sobem escadas. **Não têm animação de falar nem de gesticular.**

No nível de testes, o protagonista e o amigo ainda usam as cabeças lisas anteriores.

**Contradição a resolver no GDD:** a v0.6 diz que as personagens têm rostos lisos de propósito, porque o protagonista já não se lembra das caras. Entretanto o criador pediu rostos reais e aprovou o do protagonista. A ideia da memória sem rostos tem de ser revista ou adaptada.

## 5. O que já se pode jogar (nível de testes)

Tudo isto funciona em `L_Gameplay_Test`, dividido por zonas com letreiros.

### Movimento

- Andar, correr sem limite de stamina, saltar, e **agachar com Ctrl** (novo).
- Os passos soam quando o pé toca no chão. Mudam com o piso, com a corrida e se está calçado ou descalço. Agachado, soam mais baixo.
- Os pés só sobem degraus baixos e passeios. Já não tentam subir camas ou sofás (corrigido agora).

### Objetos e casa

- Portas com puxador, dobradiça e som próprios. Umas trancadas, outras com chave. Dá para bater à porta e espreitar pelo **óculo**.
- Gavetas e armários. Nenhuma porta ou gaveta atravessa outra (corrigido agora).
- Interruptores e luzes. Inspeção de objetos em 3D: rodar, aproximar, abrir, virar, guardar.
- Tarefas da manhã com as mãos animadas: pão, maçã e chá, lavar três pratos, arrumar, regar três plantas com água simulada. São opcionais e podem ser interrompidas.
- Roupeiro: troca o pijama pela roupa de dia.

### Câmara de filmar e telemóvel

- **Câmara:** depois de apanhada, fica sempre na mão. Tem visor, zoom, indicação de gravação e **visão noturna** por infravermelhos. Não grava vídeo que se possa rever.
- **Telemóvel de 2012:** mensagens e respostas. Exemplo a funcionar: convidar o amigo e, 60 segundos depois, ouvir as três pancadas na porta.

### História e personagens

- **Abertura completa:** ecrã preto, "I still remember that day.", "Sunday, October 7, 2012", "CHAPTER I — HOME" e o despertar animado na cama (cerca de 22 segundos).
- **Diálogos** com escolhas e legendas, que enfraquecem com a distância. Pensamentos do protagonista.
- **Amigo:** segue, guia, espera se o jogador ficar para trás, abre portas e sobe escadas.
- **Cápsula do tempo:** desenterrar, abrir, ver os objetos um a um e escolher o destino (guardar, oferecer ou enterrar). A escolha fica gravada.
- **Eventos:** monólogos ao entrar numa área, luzes a falhar, um objeto que só se mexe quando o jogador não está a olhar.
- Bola de futebol com física. Lista de objetivos. Mapa de infância.
- **Guardar e carregar** funciona mesmo fechando o jogo, mas não há menu nem pontos de gravação.

Os diálogos, as vozes e os textos são **provisórios**. O Claude não inventa guião.

### Controlos

| Tecla | Ação |
|---|---|
| WASD, rato, Shift, Espaço | Andar, olhar, correr, saltar |
| Ctrl (manter) | Agachar |
| E / F / Q | Usar / segunda ação / voltar |
| P | Telemóvel |
| V ou botão direito | Levantar ou baixar a câmara de filmar |
| Botão esquerdo, roda, N | Com a câmara nos olhos: gravar, zoom, visão noturna |
| J / M | Objetivos / mapa |
| C | Mudar de câmara (primeira ou terceira pessoa, para testes) |

## 6. Como está feito, para quem escreve a história

- A história é guardada em **estados com nome**. Exemplo: `Obj.FindKey` vale 0 (por ativar), 1 (ativo) ou 2 (feito).
- Cada objeto lança **acontecimentos com nome**. Exemplo: `Door.Front.Opened`.
- Uma **sequência** espera por um acontecimento ou uma condição e executa ações por ordem: diálogo, som, luz, ecrã preto, mudar um objetivo.
- Diálogos, objetos, objetivos e mensagens são ficheiros de dados. Mudam-se sem programar.

**Formato útil para o Claude implementar uma cena:** o que a inicia, o que tem de ter acontecido antes, as falas por ordem (em inglês, com quem fala), o que o jogador pode fazer, o que fica guardado e o que acontece se a ignorar.

## 7. Testes

- Os sistemas têm testes automáticos dentro do jogo. A V4 fechou com 354 verificações sem falhas; a V5 acrescentou as do agachar, dos móveis, das portas, das escadas e da rega.
- Desempenho no nível de testes, numa placa de 8 GB a 1600×900: cerca de 8 a 9 ms por imagem. **Não foi medido com os sistemas no mapa principal.**
- Passar num teste não aprova uma animação nem um som. O Claude **não consegue ouvir** os sons: escolheu-os por descrição e por medições.

**Problema conhecido:** ao trocar W/S ou A/D muito depressa, em cerca de uma em cada cinco vezes o mesmo pé soa duas vezes seguidas.

## 8. O que falta para o Chapter 1

| Cena ou sistema | Já serve | Falta construir | O criador tem de decidir |
|---|---|---|---|
| Compras e pagamento | Apanhar objetos, objetivos, escolhas | Lista ou cesto, balcão, entrega do dinheiro | Lista, preços, o que acontece se faltar algo |
| Passeio com o amigo | Seguir, guiar, conversar | Percurso no bairro, gestos e fala | Diálogos definitivos |
| Corrida até casa | Correr, amigo com navegação | Amigo a correr, partida, meta | Percurso, e se ganhar muda alguma coisa |
| Arrumar caixas | Tarefas com as mãos | Pegar e andar com caixas | Quantas, onde e o que têm |
| Computador | Ecrã do telemóvel como base | Sentar, ambiente de trabalho de 2012 | Que programas existem |
| Jogo de tanques | Nada | Tudo | Regras, níveis, se é obrigatório |
| Saída silenciosa | Passos por piso, descalço, **agachar** | Medidor de ruído, quem ouve e como reage | O que acontece se for ouvido |
| Exploração do escritório | Cenário, portas, visão noturna, eventos | Colocar os sistemas e iluminar | Ordem dos acontecimentos |
| Telefone antigo | Inspeção, sons, conversa sem pessoa | Modelo e animação de atender | O que se ouve |
| Flashback da infância | Ecrãs pretos, títulos, sequências | Trocar de sala e de corpo sem se ver | Conteúdo |
| Passagem para o corredor amarelo | Os dois estados da sala | O sistema que os troca sem corte | Momento exato |

**Ordem sugerida**, por reaproveitar mais: compras, caixas, corrida, escritório, telefone, flashback, saída silenciosa, computador e tanques.

Para o Chapter 2 falta tudo o que não é cenário: progressão, sons, regras do espaço e acontecimentos.

## 9. À espera do criador

**Aprovações:** sistemas de gameplay V4 e V5, apartamento e prédio, noite e nevoeiro (v10), dez rostos, protótipo do Level 0.

**Ficheiros:**

- Sons definitivos: inspirar, expirar, cinco sons da câmara (guardar, gravar, visor, botão, pegar) e escavar. Estão desligados até lá.
- Modelos do pão com e sem manteiga.
- Vozes definitivas e fotografias para as molduras.

**Decisões técnicas:**

- Autorizar uma opção ("Used with Nanite") no material base do apartamento. Sem ela, alguns materiais aparecem cinzentos fora do editor.
- Confirmar a altura do protagonista.
- Ligar ou não a suavização de imagem. Está desligada, e as pontas do cabelo mostram serrilhado.

## 10. Regras de trabalho

- Nada entra no mapa principal sem aprovação explícita.
- O Claude não envia nada para o Git. O último envio é de **25 de dezembro**; todo o trabalho desde então está só no computador do criador.
- Não se inventam acontecimentos, diálogos ou consequências.
- Não se alteram personagens nem cenários aprovados: fazem-se cópias.
- Sem plugins pagos. Sons e materiais de outros jogos não são usados.

## 11. Em que podes ajudar agora

1. Resolver a contradição dos rostos no GDD (secção 4).
2. Fechar as decisões da secção 8, a começar pelas compras: lista, preços e falas.
3. Escrever as cenas do Chapter 1 no formato da secção 6.
4. Definir a progressão do Chapter 2 sobre as seis zonas que já existem.
