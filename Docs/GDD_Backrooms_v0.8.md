# BACKROOMS  /  Game Design Document
**Versão 0.8 · 30 de dezembro de 2026 · Unreal Engine 5 · Título provisório**

Documento de trabalho do criador e dos colaboradores. Contém revelações da demo e informação reservada ao autor. Substitui a v0.7. As versões anteriores são preservadas como histórico. A planta A3 e o Caderno Narrativo v0.3 servem de histórico onde divergirem deste texto.

**Estado da narrativa.** Home decorre no domingo, 7 de outubro de 2012, véspera da mudança (segunda-feira, 8 de outubro). O guião está desenvolvido até ao encontro à porta e descida das escadas; a sequência de abertura e os sistemas básicos são o primeiro marco de implementação. A cápsula e o restante capítulo têm estrutura anterior aprovada, mas o guião detalhado ainda está em aberto. Chapter 2 decorre exclusivamente no Level 0 amarelo: mapa semiaberto, estimativa de 35–50 minutos, corredor inicial, galeria, slide no escuro e zona inferior em conceção. O final continua no falso regresso e revelação pelo óculo da porta.

**Estado da construção (30/12/2026).** O bairro, o prédio, o apartamento, a mercearia e o edifício dos escritórios estão construídos e os percursos foram aprovados pelo criador, tal como o ambiente e as personagens. Os sistemas de jogo (interação, inspeção, telemóvel, objetivos, diálogos, câmara, cápsula, amigo) funcionam no nível de testes. A história jogável ainda não existe: começa na fase 2 do roadmap, com a manhã em casa. O estado de cada área está na secção 7.3. Em paralelo, há um protótipo de Chapter 2 por avaliar.

**O que mudou da v0.7 para a v0.8**

| Assunto | v0.7 | v0.8, decisão do criador |
|---|---|---|
| Rostos | Cabeças lisas, sem feições | As personagens têm rosto; serão melhorados mais tarde |
| Despertador | Analógico | Digital |
| Tarefas opcionais | Loiça, sala e plantas | Sala e plantas. Lavar a loiça foi retirada |
| Pequeno-almoço | Por definir | Pão e chá, opcional |
| Roupeiro | Não definido | No quarto do protagonista, ao lado da cómoda |
| Espelhos | Não definido | O protagonista vê-se nos espelhos da casa, com o seu rosto |
| Câmara | Reprodução de gravações em aberto | Feita e aprovada, com momentos principais e menu de gravações |
| Guardar o jogo | Previsto | Adiado para a fase 6; desligado por agora |
| Altura do protagonista | 1,75 m como referência | 163,6 cm com cabelo |

**Idioma.** Documentação, planeamento e comunicação em português de Portugal. Todo o texto apresentado no jogo, incluindo diálogos, monólogos, mensagens, objetivos, menus, legendas e datas, será em inglês. Texturas diegéticas podem ter cirílico para caracterizar o local, com tradução inglesa acessível quando necessário. As falas deste documento são redações de trabalho quando não confirmadas palavra por palavra.

| Termo | Significado |
|---|---|
| Aprovado | Decisão criativa do autor. Pode ainda faltar implementação. |
| Construído | Reportado pelo criador ou visível em captura. Não garante testes funcionais. |
| Proposta | Hipótese de trabalho, incluindo medidas e falas de ensaio. |
| Em aberto | Decisão a tomar com o criador. |

## 01   Experiência e âmbito

Dois amigos de infância passam o último dia juntos antes de um deles mudar de cidade na manhã seguinte. Gravam uma mensagem para daqui a dez anos e, à noite, tentam completar uma exploração que ficou por fazer. Um deles atravessa uma porta e desaparece. Quem joga fica com o rapaz que atravessou. A demo é apresentada como uma reconstrução das recordações do protagonista, cujo significado será descoberto no jogo completo.

**Promessa da demo.** O jogador aprende a reconhecer o amigo por três pancadas numa porta. No fim, ouve exatamente o sinal em que aprendeu a confiar e tem razões para hesitar. Pelo caminho, deve ser capaz de explicar como descobriu uma passagem e continuar sem saber quem lhe respondeu.

- **Formato.** Terror psicológico e investigação ambiental em primeira pessoa. Demo single-player em Unreal Engine. Desenvolvimento individual com assistência de IA. Cooperativo apenas em estudo para depois da demo.
- **Mundo.** Cidade russa fictícia, bairro habitado e familiar. A primeira área contém vários blocos residenciais de arquitetura soviética, uma mercearia e um edifício de escritórios abandonado. A história começa em casa e a transição ocorre através de uma porta.
- **Identidade.** O espaço aprende com as ações do jogador e reproduz elementos pessoais. Existem regras espaciais que se podem descobrir e utilizar. Mudanças fora do campo de visão são um recurso possível.
- **Medo.** A sensação de ser observado e o receio de que algo consiga imitar uma pessoa conhecida predominam. A dúvida sobre a realidade cresce gradualmente.
- **Limite da demo.** Apenas manifestações psicológicas e ambientais ligadas ao espaço. Sem monstro físico, ataque ou perseguição. Uma entidade que aprende a imitar pessoas fica como possibilidade para o final do jogo completo. Na demo, uma repetição pode ser memória do lugar, eco ou comunicação. Evitar confirmar a origem.
- **Persistência.** O jogo completo terá checkpoints. Consequências de falhar continuam em aberto entre alteração do ambiente e combinação com perigo físico. A segunda opção fica fora da demo.
- **Final.** A demo termina com uma revelação e uma pergunta. O protagonista espreita pelo óculo da porta do apartamento e percebe que continua nos Backrooms. A sequência pretendida está na secção 05.

| Capítulo | Limites da experiência |
|---|---|
| Chapter 1 — Home | Despertar, último dia no bairro, regresso para jogar, saída noturna, escritórios e flashback. Termina quando o jogador se vira e encontra o corredor amarelo no lugar da parede e da porta. |
| Chapter 2 — Backrooms | Começa com a primeira reação do protagonista e termina no falso regresso ao apartamento. Planta e progressão ainda em conceção. |

**Produção individual.** Desenvolver guião e implementação em paralelo por incrementos: fechar cena, identificar assets/sistemas, implementar versão base, testar, depois polir. Começar pelo despertar até à saída do prédio. Interações simples funcionais primeiro; animações personalizadas quando viáveis. Não adiar toda a história por assets incompletos. Chapter 2: estimativa média 35–50 minutos, 5–6 zonas, apenas como referência de planeamento, a validar por playtest. Duração de Home ainda por medir; não fixar duração total.

## 02   Personagens e regras da história

- **Protagonista.** Adolescente do secundário, reservado, atento e analítico. Muda de cidade com os pais na manhã seguinte. Por vezes sente que não pertence àquele mundo. Desde criança recorda acontecimentos que não consegue explicar. A hipótese de ele próprio ser uma anomalia continua em aberto. O jogador faz as deduções.
- **Melhor amigo.** Extrovertido, impulsivo, divertido e atento. Preparou um dia de despedida, recuperou uma fotografia antiga e encontrou uma entrada para os escritórios. Demonstra afeto por ações práticas e provocações. A amizade é fraternal e estritamente platónica. Cresceram juntos e exploram o bairro desde pequenos.
- **Pais.** Vivem com o protagonista. São sinceros quando dizem que nunca existiu a porta da infância. Saíram cedo, antes de ele acordar, para irem ver a casa nova; não aparecem fisicamente na manhã de Home. Deixaram pequeno-almoço e tarefas no frigorífico. Durante a saída do rapaz regressam e preparam caixas. À noite estão em casa a dormir quando o protagonista sai silenciosamente. Vozes no flashback mantêm-se; encenação física noutras memórias continua em aberto.
- **Comerciante.** Senhora idosa que conhece ambos desde crianças. A relação com a família dá contexto à mudança. Oferecer dois rebuçados é uma proposta.
- **Em aberto.** Nomes, cidade fictícia, idade exata (17 anos propostos, não confirmados), idade no flashback e motivo concreto da mudança. A data de Home está fixada: Sunday, October 7, 2012. A mudança é no dia seguinte.

### Direção artística e memória · aprovado

**Rostos (decisão de 30/12/2026, substitui a direção anterior).** Personagens semirrealistas com proporções naturais, corpos e roupa realistas e rostos com olhos, nariz e boca. As versões atuais estão aprovadas para continuar o trabalho e serão melhoradas mais tarde. O modelo do melhor amigo é provisório e deve ser substituído antes do final da produção. O protagonista tem rosto e vê-se nos espelhos de casa. A interpretação vocal, a postura, os gestos e o movimento corporal continuam a ser a base da emoção; expressões faciais e sincronização labial ficam para a fase 6, com âmbito por definir.

**Memória.** Toda a demo representa uma reconstrução das recordações do protagonista. Ele ainda recorda os locais, roupas, vozes, acontecimentos e hábitos. A identidade de quem ouve o relato, a causa da perda de memória, a duração do isolamento e o estatuto das fotografias e gravações autênticas continuam em aberto. Não introduzir sustos sobrenaturais explícitos antes dos escritórios apenas porque a memória é incompleta.

**Em aberto por causa desta mudança.** Na v0.7, a ausência de feições mostrava que o protagonista já não se lembrava das caras, com explicação guardada para o jogo completo (perceber que esqueceu o rosto do amigo). Com rostos, essa ideia deixa de ser visível na demo. O criador tem de decidir se a retira, se a adapta ou se a mostra de outra forma. Até lá, não a usar no guião.

### O sinal

Os amigos inventaram três pancadas para se reconhecerem através das portas. Os apartamentos não são contíguos. Eliminar o sinal entre quartos e qualquer requisito de parede partilhada. Associar o sinal à chegada do amigo durante a manhã: o jogador observa-o pelo óculo e pode responder com as três pancadas; a origem do código poderá surgir na cápsula. Qualquer repetição durante o mesmo dia deve preservar a lógica das portas. No falso regresso, o mesmo som passa a ser duvidoso.

Ensaio sonoro de duas pancadas próximas e uma terceira mais forte aos 0,00 / 0,25 / 1,05 s. Responder com uma interação simples, sem exigir destreza rítmica. Legendas direcionais mostram a cadência sem identificar o emissor. Distinguir as pancadas desesperadas do loop do código de amizade é a solução recomendada.

## 03   Chapter 1 — Home  /  Uma despedida entre amigos

A ordem abaixo consolida as escolhas da conversa. Falas, horários e detalhes de encenação continuam ajustáveis. Preservar uma rotina familiar sem sustos explícitos. A versão de dois dias fica substituída.

| Cena | Ação e informação | Condição ou consequência |
|---|---|---|
| 01 · Despertar | Ecrã preto, frase em inglês, data e título. Despertador digital toca; animação de mãos/pés, sentar, bocejar, levantar. Depois de receber controlo, o jogador desliga o despertador. | Não há monólogo a perguntar as horas. Versão simples funcional caso a animação não seja viável. |
| 02 · Mensagens e família | O telemóvel vibra algumas vezes; o jogador aproxima-se e lê mensagens do amigo e da mãe. Pais já saíram para ver a casa nova. | Recado no frigorífico e pequeno-almoço preparado; exploração sem pais presentes. |
| 03 · Rotina livre | Fotografias, computador, objetos de infância, trocar de roupa no roupeiro do quarto, comer, arrumar sala e regar plantas. | Atividades opcionais e independentes, sem punição ou temporizador de tarefas. |
| 04 · Contactar amigo | Quando estiver pronto, jogador envia mensagem pelo telemóvel. Lembra-se de recolher a câmara. | Só esta mensagem inicia chegada. Após cerca de 60 s de jogo ativo, 3 pancadas; adiar durante animação/inspeção. Câmara obrigatória antes de sair. |
| 05 · Visita | Espreitar pelo óculo, reconhecer o amigo, responder opcionalmente ao sinal de três pancadas e abrir a porta. | Ensina interações reutilizadas no cliffhanger. Não explicar origem logo nesta cena. |
| 06 · Escadas | O amigo enumera verbalmente planos durante a descida: cápsula, passeio, snacks, jogos. | Escritórios não são mencionados ainda; serão propostos à noite. |
| 07 · Parque | Localizar e desenterrar a cápsula. Inspecionar objetos antigos, incluindo o mapa de infância. | O desenho infantil da família mostra uma porta adicional na posição do flashback. Nenhum comentário sobre a porta. Modo de procura ainda por escolher. |
| 08 · Gravação | O amigo pega na câmara e pergunta onde estarão daqui a dez anos. Riem-se da ideia de ainda fazerem disparates juntos. | Escolher levar a cápsula, voltar a enterrá-la ou entregá-la ao amigo. Guardar o mapa original e gravá-lo, independentemente do destino da cápsula. |
| 08b · Passeio opcional | Revisitar locais do mapa de infância, incluindo futebol e banco escondido. | Cada local pode desbloquear conversa e pequena gravação; visitar todos desbloqueia diálogo especial. |
| 09 · Mercearia | Monólogo indica batatas fritas, chocolate e cola. O amigo pede gomas. Procurar os produtos e pagar ao balcão. | Compra predefinida; garantir possibilidade de pagamento. Se não comeu, monólogo alternativo. |
| 10 · Corrida | Conversa leve sobre jogos. Na reta final, o amigo desafia o jogador e arranca primeiro. | Ensinar sprint. Vitória ou derrota permitem continuar. Prémio por definir. |
| 11 · Regresso | Sobem juntos, despedem-se no patamar e cada um entra em sua casa. A casa já tem caixas e objetos arrumados pelos pais. | O protagonista arruma parte dos seus pertences. Mensagens/estado de objetos variam consoante as ações da manhã. |
| 12 · Ligação | Troca de mensagens e chamada de voz. | Sem pancadas na parede e sem segunda cadeira no quarto. |
| 13 · Tanques | Jogam online na ficção. O adversário pode ser local. Permitir pausas entre partidas para comer e beber. | A meio da sessão, o amigo propõe explorar os escritórios nessa noite. |
| 14 · Saída noturna | Recolhe câmara, telemóvel e casaco. Sai silenciosamente enquanto os pais dormem e fecha a porta com cuidado. Encontra o amigo (local a confirmar). | Sem novo despertar. |
| 15 · Escritórios | Caminham pela cidade à noite e completam a última aventura. | Ver secção 04. |

### Guião de trabalho · marco de implementação 01 (cenas 01–06)

**Abertura aprovada:** ecrã preto, “I still remember that day.”; fade; “October 7, 2012” / “Sunday”; “CHAPTER I” / “HOME”. A ordem é esta; duração, fonte e timing dos fades em ensaio. A frase só ganha significado pleno no jogo completo.

**Despertar:** câmara em primeira pessoa na cama. Mover mãos/pés, afastar cobertor se viável, sentar, bocejar, levantar. Despertador digital toca. Só depois de se levantar o jogador recebe controlo, desloca-se ao relógio e desliga-o. Objetivo: “Turn off the alarm.” Não começar com o relógio já desligado nem perguntar as horas. Depois vibra o telemóvel algumas vezes, num local acessível do quarto (secretária ou mesa a confirmar). O jogador aproxima-se e consulta as mensagens. Hora indicativa 09:14, não fixa.

**Mensagens de abertura — redação inglesa de trabalho:**
- Mom: “Morning, sweetheart. Dad and I had to leave a little early to go and see the new house. We didn't want to wake you. Breakfast is ready. Don't forget the chores I left on the fridge. See you later. Love you!”
- Best Friend: “Wake up, sleepyhead.” / “Last day before you leave. I've got plans for us.” / “I'll come over in a bit. And you're buying the snacks this time.”
- Best Friend: “Text me when you're ready. I'll come over.”
- Protagonist, ao fechar o telemóvel: “I should check what Mom left me to do. I'll text him when I'm ready.”

**Recado no frigorífico (texto de trabalho):** “Before you go out…” seguido de “Tidy up the living room.” / “Water the plants.” / “We'll finish packing when we get back. Love, Mom.” Pequeno-almoço opcional (pão e chá), as duas tarefas opcionais; explorar livremente o apartamento. Não criar fome, karma, punição nem bloqueio por tarefas. Arrumar objetos; regador e duas ou três plantas como referência (quantidade e posições a testar). Comer: animação se viável; fallback de interação simples.

**Objetivos em inglês:** “Text your friend when you're ready.” Objetivos opcionais: “Have breakfast”, “Tidy up the living room”, “Water the plants”. Consulta quando necessário, sem checklist persistente obrigatória no HUD.

**Chegada:** opção no telemóvel “I'm ready. Come over!”; resposta “On my way!”; uma única contagem de aproximadamente 60 segundos (ajustável após teste), iniciada só pelo envio manual. Não há chegada automática quando acaba tarefas, tenta sair ou passam 5–6 minutos; essa proposta foi substituída. Pode explorar enquanto espera; não perder o evento durante pausa/animação/inspeção. Logo após enviar, monólogo “I should grab my camera. Might as well record our last day together.” Objetivo “Take your camcorder”. Se ainda não a recolheu quando o amigo bate, lembrar de novo antes de sair, sem duplicar o objeto. Após chegada, “Answer the door.” O sinal é um único evento de três pancadas (cadência a fechar). Preparar óculo, vista do amigo e resposta opcional pelo mesmo sinal. Monólogo “There he is.” Não impor resposta ao sinal como puzzle. Permitir concluir tarefas antes de partir.

**Conversa à porta — redação de trabalho:**
> Best Friend: Finally! I was starting to think you'd moved out without telling me.  
> Protagonist: You've been waiting for about ten seconds.  
> Best Friend: Longest ten seconds of my life.  
> Best Friend: You brought that old thing?  
> Protagonist: Figured we should have something to remember today.  
> Best Friend: Good. You'll want proof of what an amazing friend I am.

**Descida — apresentação verbal dos planos (aprovada), diálogo de trabalho:**
> Best Friend: Alright, so… I've got the whole day planned.  
> Protagonist: Should I be worried?  
> Best Friend: Probably.  
> Protagonist: Great.  
> Best Friend: First, we're digging up the time capsule. Then we'll walk around, get some snacks and play a few games later.  
> Protagonist: Sounds like a normal Sunday.  
> Best Friend: Exactly. One last normal Sunday.

Não antecipar os escritórios na lista verbal. Exemplo condicional se não comeu: “We should definitely get those snacks. I haven't eaten yet.” / “You haven't eaten? What were you doing all morning?” Evitar repetir o mesmo comentário de fome na mercearia; escolher o melhor local ou marcar que já foi dito.

**Ponto de pausa do guião:** chegada à saída do prédio, antes da procura da cápsula. Propostas ainda não aprovadas: os dois procuram juntos com pista numa árvore/pedra (B+C), lata de bolachas enferrujada, 1–2 minutos de procura com ajuda progressiva. Não bloquear a implementação inicial com estas propostas.

**Objetos em ensaio.** Carrinho sem rodas, três moedas, brinquedo, pulseiras, fotografia e desenho da família. A piada nas escadas pode antecipar o carrinho. Se a cápsula ficar no parque ou com o amigo, não a colocar no quarto no regresso. O escritório é a última aventura, proposta apenas durante os jogos online; evitar uma terceira lista redundante dentro da cápsula.

### As duas listas · aprovado

- **Lista do amigo (história principal):** desenterrar a cápsula, gravar mensagem para o futuro, comprar snacks, jogar no computador e completar a exploração dos escritórios. A última atividade é proposta durante o jogo online e acontece nessa noite.
- **Mapa da cápsula (exploração opcional):** estilo C — desenho pessoal de infância, com planta aproximada, lápis, dobras, manchas, símbolos, alcunhas e piadas (nomes de locais em inglês a fechar). Jogador guarda o papel e grava-o com a câmara (A+B), seja qual for o destino da cápsula. Explora naturalmente, pode pedir indicações verbais ao amigo e assinala os locais visitados (A+B+C). Sem GPS nem marcadores permanentes. Cada local desbloqueia conversa de infância e pequena gravação (A+C); visitar todos desbloqueia diálogo especial. Sem recompensa monetária/XP. Desenho final adiado até o bairro ficar estável. As gravações podem ser revistas no menu da câmara, já implementado.
- **Campo de futebol:** bola física pousada no chão, empurrável ao caminhar até à baliza. Sem necessidade de sistema de futebol, adversário, pontuação ou competição complexa. Uma reação verbal do amigo ao golo é proposta.
- **Banco escondido:** banco antigo junto a uma árvore e arbustos, num local tranquilo atrás de um prédio. O protagonista refugiava-se ali quando precisava de pensar; o amigo sabia onde o encontrar. Diálogo em ensaio: “Do you still come here sometimes?” / “Every now and then.” / “I remember when you'd disappear for hours. I always knew where to find you.” / “I was never very good at hiding.” A hipótese de o banco reaparecer no Chapter 2 fica por aprovar.
- **Parque infantil:** já integra o percurso principal pela cápsula. Pode também aparecer no desenho como marco. Evitar obrigar a repetir a visita.

**Cronologia do domingo, 7 de outubro de 2012 (sem duração real de 24 horas).** Manhã em casa e visita do amigo, tarde no bairro e mercearia, fim de tarde regresso e caixas, noite de jogos e saída para os escritórios. A mudança acontece na manhã seguinte. As horas concretas são provisórias. A fotografia antiga diante dos escritórios pode permanecer no computador ou em conversa anterior, mas a mensagem de boa noite deixou de ser uma cena aprovada.

## 04   Chapter 1 — Home  /  A última exploração noturna

1. **Aprovado em alto nível.** A meio do jogo de tanques, o amigo lembra que os escritórios continuam por explorar. A mudança é amanhã de manhã. O protagonista aceita ir imediatamente, apesar de já ser noite.
2. **Saída.** Os pais dormem. O protagonista prepara-se e sai silenciosamente, levando a câmara e o telemóvel. Encontra o amigo e descem juntos. Sem encontro de manhã seguinte. A fala “I'm just going out for a bit. They'll never notice I left.” é um ensaio. Se necessário, adaptar a encenação ao local onde o amigo aguarda.
3. **Caminhada.** Falam da mudança nas escadas. No bairro, o protagonista admite o sentimento de não pertença. O amigo brinca, mas leva-o a sério. Perto do recinto recordam a tentativa de infância e a fuga ao segurança. A conversa pessoal tem lugar nesta caminhada noturna.
4. **Entrada nos escritórios.** Antigos serviços administrativos municipais, transferidos devido à degradação estrutural e aos custos de manutenção. O edifício ficou abandonado e foi destinado à demolição mais tarde. O amigo descobriu uma falha na vedação e uma porta traseira aberta. Entram para documentar a exploração com a câmara e encontrar o acesso ao telhado, de onde querem filmar o bairro.
5. **Exploração acompanhada e memória.** Percorrem a receção, salas de trabalho e arquivo conforme o interior final. Podem descobrir um memorando sobre objetos desaparecidos e encontrar uma porta trancada que mais tarde estará aberta. Uma porta semelhante à da infância desencadeia o flashback jogável antes do desaparecimento. Propostas opcionais: fotografia histórica do bairro, mapas e outros documentos municipais. Ver o flashback na secção 05. Não explicar a ligação temporal nesta altura.
6. **Separação nas escadas.** Os amigos chegam ao acesso ao telhado. O protagonista ouve uma cadeira a ser arrastada e o clique de uma fechadura, seguidos pelo ranger da porta anteriormente trancada. Decide investigar. O amigo sobe sozinho, prometendo esperar lá em cima. O protagonista diz que já vai ter com ele. O jogador permanece na perspetiva do protagonista, sem cena jogável no telhado. O amigo chega ao telhado e ainda não sabe que o protagonista desapareceu.
7. **Telefone e mudança de espaço.** O protagonista regressa ao corredor e encontra a porta entreaberta. Entra numa divisão com todas as janelas tapadas, papel de parede amarelo, alcatifa e iluminação fluorescente. O telefone antigo toca. Atende, não ouve ninguém e repara que o cabo está desligado da parede. A parede e a porta de entrada desaparecem atrás dele durante a interação. Ao virar-se vê um enorme corredor amarelo. A transição sucede em primeira pessoa, sem corte de imagem, susto súbito ou perda forçada de controlo. Esta é a entrada definitiva nos Backrooms.
**Fim do Chapter 1.** A revelação do corredor amarelo fecha Home. A primeira reação já aprovada pertence ao início do Chapter 2.

### História do edifício e pista do inventário

**Aprovado.** Antes do encerramento começaram a desaparecer objetos dos escritórios municipais. Primeiro pequenos materiais de trabalho, depois telefones, candeeiros, cadeiras e, progressivamente, secretárias e arquivos metálicos. Os trabalhadores desconheciam o destino dos objetos. O motivo oficial do encerramento continua a ser a degradação do edifício e a transferência dos serviços. Não foi aprovado o desaparecimento de pessoas ou divisões inteiras no passado dos escritórios.

**Proposta para o memorando opcional.** Um comunicado de inventário informa que faltam equipamentos de um departamento e pede a devolução de bens transferidos sem autorização. Uma nota manuscrita pode acrescentar que o armazém já foi verificado. Exemplo de lista: quatro cadeiras, dois candeeiros, um telefone e um arquivo metálico. Fixar quantidades, texto e datas apenas no guião final. Utilizar russo diegético e texto traduzível ao inspecionar. Etiquetas de inventário nos móveis são propostas para ligar a pista a possíveis descobertas posteriores, sem confirmar ainda o que aconteceu.

### Encenação das últimas cenas do mundo real

| Momento | Objetivo do jogador | Elemento a preparar |
|---|---|---|
| Chegada | Acompanhar o amigo e entrar | Vedação danificada, porta traseira |
| Exploração | Documentar o edifício e procurar o telhado | Receção, salas acessíveis, arquivo, câmara, memorando opcional |
| Memória | Reconhecer uma porta semelhante à da infância | Porta de referência, sequência infantil no apartamento |
| Primeiro contacto com a porta final | Tentar abrir ou perceber que está fechada | Maçaneta e estado da fechadura |
| Separação | Investigar o som e deixar o amigo continuar | Escadas, porta metálica do telhado, animação ou percurso do amigo |
| Entrada | Investigar a divisão conservada | Porta agora aberta, janelas tapadas, secretária e telefone antigo |
| Revelação | Atender o telefone e perceber que a saída sumiu | Cabo desligado visível, som de toque, parede e porta substituíveis, corredor amarelo |

**Continuidade.** A porta do flashback e a porta da transição têm funções diferentes. A relação visual ou física exata entre as duas ainda precisa de ser confirmada. A entrada traseira do edifício é uma terceira passagem com função própria. O jogador que não leu o memorando deve continuar a compreender a sequência. A cadeira que produz o som não precisa de ser vista a mover-se.

**Falas e monólogos em ensaio.** O conteúdo abaixo ilustra o ritmo pretendido. A aprovação dos acontecimentos não fixa ainda todas as palavras.

> **Best Friend** — I'll wait for you upstairs.  
> **Protagonist** — I'll be right there.

Na divisão, quando toca o telefone, o protagonista pode reagir com “How is this thing still working?”. A chamada permanece silenciosa. Só depois de perceber que o cabo está desligado e de olhar para trás descobre a mudança. Chama pelo amigo e tenta ligar-lhe. Ao descobrir que perdeu a sua referência, pode dizer “No… It was here. I'm sure of it.”

**Teste da passagem.** Como requisito de implementação proposto, trocar a parede e a porta enquanto estão fora do campo de visão, estando o jogador no lado seguro da sala. Se olhar para trás durante a chamada, adiar a troca até uma oportunidade natural. Garantir que o cabo pode ser observado sem obrigar a um movimento preciso da câmara. Definir o comportamento quando o jogador ignora o telefone, regressa à soleira ou se recusa a atender antes de fechar a cena. O toque pode repetir-se sem bloquear a exploração. Não confirmar esta solução técnica antes do protótipo.

### Diálogo de referência aprovado para o passeio (adaptação inglesa, texto de trabalho)

> Protagonist: Have you ever felt like you're in the wrong place?  
> Best Friend: We're heading to an abandoned office building. So, yeah.  
> Protagonist: I'm being serious, idiot.  
> Best Friend: What do you mean?  
> Protagonist: I don't know… Sometimes it feels like everyone understands how this works except me.  
> Best Friend: How what works?  
> Protagonist: Everything. Life, people… Sometimes I feel like I'm not even supposed to be here.  
> Best Friend: Here you go with that shit again.  
> *Pausa.*  
> Best Friend: I've known you since you were eating glue in elementary school. You've always been weird.  
> Protagonist: Thanks. That really helps.  
> Best Friend: But I get you, man.

O conteúdo emocional anterior é aprovado; a tradução inglesa precisa de revisão de voz e interpretação.

## 05   Chapter 2 — Backrooms  /  Exploração, loop e fim da demo

**Desenvolvimento em paralelo:** decisões recuperadas da conversa Backrooms StoryLine C-2. Level 0 amarelo exclusivamente; labirinto tradicional, setores interligados e alterações espaciais (A+B+C) num mapa semiaberto (B), exploração opcional e progressão controlada. Escala média B: 35–50 min / cerca de 5–6 zonas como objetivo não testado. Arquitetura e luz variam dentro do mesmo nível; não reproduzir mapas de outros jogos. Planta ainda provisória, sobretudo ligações entre galerias inferiores e labirinto.

### Abertura aprovada

1. Após ver o corredor amarelo, o protagonista chama pelo amigo. Não recebe resposta.
2. Tenta ligar-lhe pelo telemóvel e descobre que não tem rede.
3. Explora os arredores, utilizando a secretária e o telefone como ponto de referência.
4. Quando tenta regressar, descobre que ambos desapareceram. Segue a progressão inicial aprovada abaixo.

**Em aberto:** marcas de outros exploradores, funcionamento posterior do telemóvel e mensagens impossíveis, posicionamento do loop, gravações e falso regresso. Preservar ausência de monstro físico, ataque ou perseguição. Sem puzzles nas zonas iniciais.

### Estrutura atual de Level 0 · decisões C-2

| Área | Estado | Progressão / exigência |
|---|---|---|
| Entrada e corredor inicial | Aprovado | Após a reação e perda de referências, corredor gigante amarelo escurece progressivamente. |
| Galeria superior | Conceito aprovado | Grande sala/galeria, corrimões laterais, pilares/estruturas estranhas, uma placa de conteúdo por definir e cadeiras/outros objetos que desapareceram nos escritórios. O jogador não consegue avançar para além da galeria pelo acesso inicial; único caminho conduz ao slide. |
| Slide | Aprovado, B | Escorregar no escuro; mudança de altura e perda de orientação. Sem puzzle. Não fixar ainda medidas, geometria ou animação. |
| Zona 2 / labirinto | A+B+C+D provisoriamente aceites | Divisões parecidas e repetidas, corredores paralelos, arquitetura irregular e reconhecimento/possível regresso visual ou físico à galeria a partir de baixo. Ramificações e circuitos; sem puzzles nesta fase. |
| Galerias inferiores | Esboço provisório, ligação em aberto | Atrás/abaixo da saída do slide em relação à galeria, não deslocadas arbitrariamente para a frente. O criador perguntou se as duas zonas estavam ligadas para as poder explorar. Confirmar posição, conectividade física, circulação e possibilidade de retorno antes de construir. |
| Restante Level 0 | Por decidir | Zonas posteriores, objetos, pistas, porta da infância, gravações e falso regresso. |

**Leitura espacial conceptual (não planta):** entrada → corredor progressivamente escuro → galeria superior (limite inicial, corrimões) → slide escuro → ramificações da zona inferior/labirinto; galerias inferiores atrás/abaixo com ligação física por clarificar. Evitar confundir galeria superior anterior à descida com a galeria revisitada/observada a partir de baixo. Não fixar retorno antes de validar a lógica espacial.

**Dimensões de ensaio somente:** corredor 90–120 m por 2,8–3,5 m, pé-direito ~2,8 m; galeria ~40 × 28 m, várias alturas; slide com desnível ~5 m. Eram propostas de conversa, não medidas aprovadas. Testar ritmo e escala em blockout. Placa, mensagens, mobiliário, luzes e circulação final por definir. Não criar outros níveis, entidades físicas ou puzzles no percurso inicial.

**Direção Level Art:** amarelo envelhecido, alcatifa desgastada, fluorescentes, corredores estreitos alternados com espaços de maior escala e pilares. Repetição com variação e zonas escuras legíveis. Fragmentos de memória, salas técnicas e objetos de Home são propostas de diversidade a validar por zona, não requisitos invariáveis. Não abusar de VHS. Planta definitiva surgirá na conversa C-2; biblioteca modular e blockout antes de detalhes finais.

### A mesma porta, dois momentos

| Ordem do som | Na infância, recordada no escritório | Na exploração dos Backrooms |
|---|---|---|
| 1 | Os pais conversam ao fundo do apartamento. | Do outro lado da porta, o adolescente reconhece as vozes. |
| 2 | A criança vê a maçaneta mexer-se. A porta não abre. | O jogador tenta abri-la. A maçaneta roda, mas a folha permanece presa. |
| 3 | Ouve uma voz abafada a pedir ajuda. | O protagonista chama “Mom? Dad? I'm here! Please, open the door!” |
| 4 | A mãe chama a criança. Esta conta-lhe que alguém tenta sair. | O adolescente ouve a mãe chamar e reconhece a sua própria voz em criança. |
| 5 | Os pais desconhecem a porta. Ao regressar, a criança encontra a parede. | Dar tempo para o jogador deduzir quem estava do outro lado. |

Apenas as duas versões do protagonista têm acesso à ligação. Os pais ouvem o filho criança no apartamento e ignoram os gritos do adolescente. Evitar uma reação da mãe ao pedido de socorro. A conversa banal sobre a farmácia é um ensaio. Reutilizar as mesmas falas e o mesmo som de maçaneta, com perspetivas acústicas distintas. Sincronizar a sequência com a interação do jogador, mesmo que demore a tentar abrir.

**Pormenor ainda por encaixar.** A versão inicial previa que a criança respondesse às pancadas. O momento e a forma dessa resposta ficaram por definir quando surgiu o loop. Se for audível, reproduzi-la também do lado adolescente. A porta e o som não confirmam uma regra universal de viagem no tempo.

### Gravações e falso regresso

Direção escolhida para trabalhar o final, ainda sem guião fechado. O jogador encontra gravações, atravessa uma porta e julga ter regressado a casa. Reconhece acontecimentos do início, ouve as três pancadas à entrada e espreita pelo óculo. Vê os corredores amarelos. Um sussurro antecede o corte final (sentido em inglês “Don't trust anyone”, formulação exata por fechar).

- Proposta de repetir o despertar do único dia de Home, com o mesmo telemóvel, mensagens da mãe e despertador digital. Eliminar chamada matinal presencial ou vocal, que deixou de fazer parte de Home. Escolher que elementos repetir sem obrigar a refazer as tarefas.
- Em aberto a origem das gravações, a descoberta concreta que permitem, a presença da porta extra, a localização e as palavras do sussurro. Evitar revelar a falsidade da casa demasiado cedo.
- Preparar o óculo na porta inicial. Testar como o jogador descobre essa interação antes de poder abrir a porta no final. Nenhuma entidade física, perseguição ou ataque na demo.

## 06   Mecânicas e continuidade

**Câmara doméstica (implementada e aprovada a 30/12/2026).** Câmara de cassetes compacta, usada só com a mão direita. Acompanha os amigos durante o último dia e o protagonista à noite. O jogador levanta-a para o visor, aproxima, liga a visão noturna e grava. As gravações ficam em dois grupos: momentos principais, marcados pela história, e gravações livres. A tecla R abre o menu e revê os vídeos com a qualidade com que foram gravados, até o jogo ser fechado. Por fechar: que cenas são momentos principais, reduzir o espaço ocupado pelas gravações (200 a 450 MB por minuto) e os sons finais. Consumo de bateria, puzzles e discrepâncias entre vídeo e realidade continuam em aberto e não estão implementados.

**Interações.** Andar, correr, observar, inspecionar, usar portas e interruptores, responder ao sinal, conversar, manipular objetos contextuais. Interação direta para portas, despertador, interruptores e tarefas; inspeção 3D separada para objetos interessantes (fotografia, câmara, telemóvel, mapa, cápsula, cartas). Objeto no centro, ambiente desfocado, rotação e zoom, ações contextuais (abrir, virar, ler, pressionar botão); saída devolve objeto à posição ou recolhe conforme interação. Interface original própria. Não forçar inspeção em todas as tarefas. Animações: versão base funcional, final personalizada se viável. PC fictício, jogo de tanques local na implementação embora online na ficção. Evitar inventário complexo.

**Sistema de escolhas (aprovado):** consequências imediatas, posteriores e psicológicas; sem karma, pontos, fome ou finais alternativos aprovados. Guardar BreakfastEaten, LivingRoomTidied, PlantsWatered, PhoneRead, FriendMessageSent, FriendArrivalTriggered, CamcorderCollected, PeepholeUsed, KnockResponded, CapsuleDestination, MapCollected, locais opcionais visitados, compras, corrida, arrumações e progressão. Identificadores técnicos sugeridos. Se não comeu, monólogo condicional nos snacks e comida guardada ao regressar. Tarefas: mensagem materna variável quando regressa, sem culpa ou punição. Com duas tarefas, três variantes (0, 1, 2); redação a validar.
- 2: “Thanks for helping out. It really made things easier today. Enjoy your evening with your friend!”
- 1: “Thanks for helping. Don't worry about the rest, we've nearly finished packing.”
- 0: “I guess you were in a hurry today. We've taken care of everything. Don't forget to pack your own things.”

**Consequência psicológica aprovada em princípio, aplicação concreta pendente em C-2:** falso regresso pode reproduzir escolhas domésticas (sala, plantas e objetos no estado correspondente, mensagem reconhecível). Não afirmar que o jogador fez uma escolha que não fez. Posição e repetição concretas a definir com guião do final; considerar coerência com o estado inicial em vez do posterior e não revelar falsidade cedo. Não confirma origem dos Backrooms.

**Sistemas do marco 01:** controlo em primeira pessoa, eventos/gestor narrativo, interação universal, abertura de portas, inspeção 3D, telefone/mensagens, objetivos, estado persistente, diálogo/legenda, chegada e seguimento do amigo. Base simples antes de criar ramificações gerais. Os estados ficam em memória enquanto o jogo está aberto. Guardar e carregar em disco está desligado por decisão do criador e volta na fase 6, sem duplicar mensagens, objetos, pancadas ou eventos.

**Ciclo central.** Explorar, reconhecer uma incoerência, formular uma hipótese, agir, observar a consequência e repetir a descoberta. Testar a passagem de costas, a correr e com inversão imediata. Evitar depender de uma direção exata do olhar.

### Experiência A · A porta com dois destinos

Proposta antiga de protótipo para uma regra espacial, não aprovada. Não implementar na abertura/zona 2 de C-2, onde foi decidido não haver puzzles. Poderá ser reconsiderada mais tarde.

1. Um bebedouro e uma faixa de rodapé identificam sempre a sala central. Uma porta corta-fogo fechada dá para o arquivo enquanto a luz do corredor está ligada.
2. Após a visita ao arquivo e o regresso à sala, a mola fecha a porta quando a passagem está livre. O circuito desliga-se. Pela janela da porta distinguem-se agora tubos de manutenção. Uma luz de emergência mantém o interruptor legível.
3. O jogador pode alternar o circuito e verificar os dois destinos. Com a porta aberta, a passagem ocupada ou o jogador no interior, adiar a troca e indicar o estado pelo som do relé. Garantir sempre o regresso.
4. Num segundo acesso, o jogador escolhe a configuração certa para alcançar a sala isolada. O princípio é o mesmo. Se o jogador acertar por acaso, verificar na segunda aplicação se compreendeu porquê.

### Experiência B · O lugar lembra-se

Registar se o jogador fechou a porta do quarto e se respondeu ao sinal. Reproduzir um desses estados junto de um objeto reconhecível. Se não interagiu, mostrar o estado inicial sem sugerir uma ação inexistente. Mudar um pormenor de cada vez. Um eco do jogador não confirma uma criatura.

**Recuperação proposta.** Ao falhar, um percurso curto regressa ao marco estável com uma pista adicional. Não repetir a introdução. Para testar checkpoints, persistir zona segura, estado de portas e circuito, ações domésticas e acontecimentos já vistos. Restaurar numa posição livre, nunca a meio de uma troca de sala.

## 07   Cenários e produção

**Referência visual.** [Post-Soviet World 2.0, GeorgeShachnev, Fab](https://www.fab.com/listings/bf4cb3bb-21e3-497a-84f1-1197ff046833). Procurar a cadência das fachadas, as diferenças entre varandas, as árvores maduras e a intimidade da montra iluminada. Adaptar a um dia nublado de outono, com pouco sol direto, cores ligeiramente dessaturadas e nevoeiro atmosférico associado à memória incompleta. Criar uma composição original.

### 7.0   Evolução atmosférica de Home

**Direção aprovada:** nostalgia, familiaridade e melancolia; arquitetura pós-soviética realista em 2012, início do outono, céu nublado, pouca luz direta, cores moderadamente dessaturadas, nevoeiro suave mais forte em profundidade e à noite. Bairro habitado e envelhecido, nunca desabitado ou pós-apocalíptico. Paleta: cinza frio do céu/betão, verde e ocre natural na vegetação, madeira escura e âmbar. Referências conceptuais geradas: apartamentos, hall, escadas, elevador, parque, ruas, estendais, campo/banco, garagens e recinto dos escritórios em quatro perspetivas; usar materiais e composição, não substituir plantas existentes sem aprovação.

| Preset | Visual | Som (direção narrativa, não implementação atual) |
|---|---|---|
| 1 — Morning | Luz fria difusa, neblina suave distante, interior quente. Candeeiros de rua desligados. | Despertador, pássaros, relógio, frigorífico, vizinhos, trânsito distante. Pais ausentes; não usar chamada da mãe. |
| 2 — Afternoon | Mais legibilidade, céu cinzento, vegetação natural, fog discreto; iluminação pública desligada. | Vento, crianças ao longe, equipamento do parque, passos, conversas e mercearia. |
| 3 — Dusk | Céu azul-acinzentado, primeiras luzes quentes e caixas de mudança. | Casa e PC, caixas, jogo de tanques e voz do amigo. |
| 4 — Night | Exterior frio azul/cinza, candeeiros laranja-âmbar localizados (referência 2000–2400 K), janelas quentes pontuais (2700–3000 K), fog mais presente sem perder navegação. | Menos atividade, vento, folhas, cães distantes, passos e sons isolados dos escritórios. |

**Banda sonora aprovada B:** música original nostálgica apenas em momentos emocionais específicos (cápsula/banco candidatos), silêncio e som ambiental predominantes. Tema da amizade distorcido em C-2 é apenas proposta. Não gerar nem implementar sons nesta fase do trabalho ambiental.

**Estado (30/12/2026): aprovado.** Os quatro períodos existem no bairro e a noite com nevoeiro no limite do mapa foi aprovada. O tratamento de imagem muda sozinho por local e hora: interiores com nostalgia cinematográfica, rua de manhã com memória nostálgica, rua à tarde, ao anoitecer e à noite com realismo cinematográfico. Neste momento está no mapa de integração `L_Home_Integration`; passar para o mapa principal exige autorização própria. Teclas de teste não farão parte da versão pública. Sem ciclo contínuo de 24 horas. Evitar sobreposição de luzes locais, excesso de bloom ou filtro laranja global.

### 7.1   Apartamento da família · decidido

O protagonista vive com o pai e a mãe no último andar. A referência atual é a segunda vista superior corrigida. A antiga planta Apartamento.png está ultrapassada. Na orientação da vista superior, o percurso organiza-se assim.

| Local | Distribuição |
|---|---|
| Faixa superior, da esquerda para a direita | Quarto do protagonista, sala e cozinha |
| Centro | Corredor longitudinal com entrada pela parede curta da extrema direita |
| Faixa inferior, da esquerda para a direita | Quarto dos pais, casa de banho ao centro e hall aberto com cabides e sapateira à direita |
| Fachada | Uma única varanda, acessível pela sala. A cozinha tem janela |
| Acessos | Todas as divisões abrem para o corredor. Manter livres as portas do quarto dos pais e da casa de banho |

**Direção visual.** Móveis de madeira escura, radiadores, cortinas, tapetes antigos e sinais de vida familiar. No quarto, combinar uma cama individual, papel de parede com bétulas, fotografia dos amigos, computador, cómoda e roupeiro. O roupeiro do quarto serve para trocar de roupa; o móvel do hall fica como mobiliário. Cozinha verde-água com azulejos estampados e fogão a gás. Sala com vitrina e varanda envidraçada. Estes objetos são referências visuais e não implicam interações obrigatórias.

**A validar.** Os 60–65 m² interiores e 2,6 m de pé-direito eram referências iniciais. Usar as dimensões construídas. Os dois amigos vivem em apartamentos separados, sem quartos contíguos. Manter o desenho e a porta de infância na mesma posição relativa do corredor.

### 7.2   Zonas comuns · decidido

- Prédio em L com R/C e seis andares. O protagonista vive no 6.º andar. Na sinalética russa proposta, o R/C corresponde ao piso 1 e o último ao 7.
- Da rua, subir poucos degraus interiores até ao R/C. À esquerda abre-se um corredor retangular comprido de 2 m de largura livre. O acesso às escadas fica junto ao início do corredor.
- Em cada piso, olhando no sentido do comprimento, a parede longa esquerda tem uma porta de apartamento e um elevador sempre fechado. A direita tem duas ou três portas de apartamentos. Cada uma das paredes curtas tem uma porta de apartamento. São cinco ou seis apartamentos por piso, sem contar o elevador. Preservar os dois extremos livres para as portas.
- Seis ligações em U, com dois lances por ligação, rotação de 180 graus e uma janela em cada patamar intermédio. Ajustar o encaixe às janelas do modelo exterior. Sem cabine jogável nem escadas adicionais acima do sexto andar.
- Ambiente antigo e habitado. Portas castanho-escuras em couro sintético acolchoado, pintura em dois tons, betão gasto, pequenos grafitis e sinais de reparação. Caixas de correio no R/C, corrimões, avisos em cirílico e números de piso ajudam a orientar.
- O comprimento de 14–16 m, o total de portas e a causa de o elevador estar fechado continuam por validar. Não fixar números de apartamentos no guião até fechar a planta.

### 7.3   Estado a 30 de dezembro de 2026

| Zona | Estado | Trabalho seguinte |
|---|---|---|
| Residencial | Prédio em L e interior comum construídos; percurso da rua ao sexto andar aprovado. | Manter a geometria. |
| Apartamento | Construído e aprovado. Roupeiro no quarto. Espelhos com o rosto do protagonista. | Variantes por cena: infância, manhã, regresso com caixas, noite e falso regresso. Porta de entrada com óculo a abrir. |
| Bairro | Dentro de `L_Home_Integration`, o mapa principal, com quatro períodos do dia aprovados. | NPCs no lugar final e circulação de poucos carros. |
| Parque | Construído. | Escolher a árvore da cápsula, terreno escavável e espaço para filmar. |
| Campo e banco escondido | Por confirmar no nível. | Bola física, baliza, banco junto a árvore e desvios opcionais. |
| Personagens | Onze escolhidas, com rosto, corpo e animação de repouso, no mapa de integração. Protagonista com 163,6 cm, melhor amigo com 171,7 cm. | Colocar cada uma na sua cena. Melhorar rostos e substituir o modelo do melhor amigo. |
| Mercearia | Interior acessível, percurso aprovado. | Prateleiras com produtos da lista, balcão, pagamento e comerciante. |
| Garagens | No mapa. | Confirmar enquadramentos. |
| Escritórios | Edifício e interior acessíveis, percurso aprovado. Sala amarela em nível separado. | Sequência da noite: portas, arquivo, memória, telhado e passagem final. |
| Sistemas de jogo | Feitos e testados em `L_Gameplay_Test`. Cápsula e inspeção finais por avaliar pelo criador. | Ligar à história na fase 2. |
| Backrooms | Protótipo do Level 0 em `L_Backrooms_Prototype`, por avaliar. | Fechar planta e ligações inferiores antes dos assets finais. |

### 7.4   Bairro e revisão do recinto

A versão atual do nível prevalece sobre os planos A, A2 e A3. Nas capturas anotadas pelo criador, vermelho identifica o prédio do jogador, azul a mercearia e roxo os escritórios. As cores são marcas de orientação. A revisão pediu destinos em lados opostos. A planta A3 previa 28 blocos e um trajeto de 167 m que passava pela loja. Esses números e esse percurso não são medições atuais. O percurso diurno de Home conduz à cápsula, passa por desvios opcionais e termina na loja e na corrida de regresso. O percurso noturno do mesmo dia conduz aos escritórios e precisa de tempo para a conversa pessoal.

**Direção visual.** Pátio da quarta referência, compacto, habitado e envelhecido. Caminhos de terra batida, relva ainda verde com zonas secas, areia sob equipamentos metálicos, árvores adultas, bancos, estendais, tubagens, postes de madeira com cabos ligados, carros, vedações e jardins. Variar profundidade e leitura entre o solo, a varanda e o topo das escadas. Preservar a vida do bairro até à aproximação ao recinto.

**Controlo de qualidade.** Rever a antiga falha azul no terreno, lancis, escala de vedações e estendais, ligações dos cabos e densidade dos fundos. São pontos de revisão anteriores à aprovação geral. O protagonista mede 163,6 cm com cabelo e a cápsula de colisão tem 82 cm de meia-altura; a escala do nível foi validada com esses valores.

**Recinto pedido.** Edifício municipal maior, vedações narrativas, construções laterais e equipamento de demolição, incluindo grua e escavadora. O prompt de construção sugeriu três pisos, base de 34–38 × 16–20 m, altura de 10–12 m e vedação de 2–2,2 m. Camião, contentores, cabinas e anexo parcialmente demolido são propostas. Manter o bairro envolvente. Preparar entradas e janelas compatíveis com o futuro interior. Proposta mínima de vestíbulo, corredores, arquivo, acesso ao telhado e as portas necessárias à memória e à transição. O interior real deve manter coerência com a fachada.

**Coerência a resolver.** A visita passa a decorrer de noite, com as obras paradas e as máquinas estacionadas. Confirmar como é plausível a ausência de vigilância e a entrada descoberta pelo amigo. Verificar no nível se a entrada traseira descoberta pelo amigo é acessível a partir da rua. Não confundir o acesso ao recinto com a porta de transição.

### 7.5   Organização e desempenho

- Unreal em /Game/Backrooms/ com Maps, Gameplay, Materials, Props e Environment/RealWorld. Famílias Residential, Stairwells, Apartments, GroceryStore, AbandonedOffice, Streets, Vegetation e Vehicles. Confirmar a estrutura existente antes de mover conteúdos.
- Blender separado do Unreal. Fontes exteriores em Blender/outside, organizadas por família. Conservar fontes editáveis e exportações distintas. Reutilizar a biblioteca residencial. Evitar alterações simultâneas ao mesmo ficheiro.
- Materiais de terreno propostos do Poly Haven em 2K, park_dirt, withered_grass, brown_mud_leaves_01, playground_sand e uma base de relva verde por escolher. Confirmar importações e licenças. Variar escala, transições e vegetação tridimensional.
- Instanciar repetições, simplificar fundos, colisões e sombras distantes. Preservar vistas exteriores. Separar ocultação visual de descarregamento de memória. Medir no editor e em versão de teste.
- **Desempenho medido a 30/12/2026** (1080p, RTX 4060, jogo empacotado): sala 47 fps, cozinha 55, quarto 61, hall e quarto dos pais com espelho 57–58, caminho do parque 80 de dia e 76 à noite. A sala é o ponto mais pesado e o único claramente abaixo de 50. O objetivo de 60 fps em toda a casa continua por atingir; o próximo ganho deve vir das luzes e sombras interiores.

## 08   Registo de trabalho e validação

**Prioridade imediata:** fase 2 do roadmap, da abertura até à descida das escadas (cenas 01–06). Testar com o criador e só depois retomar o guião da cápsula. Chapter 2 continua em conversa dedicada; não tratar a planta provisória como aprovada. Nesta lista, [x] significa feito e aprovado. Os itens com “sistema pronto” já funcionam no nível de testes e falta ligá-los à história.

### Marco 01 — Home: implementação imediata

- [x] Auditar mapa/Blueprints atuais, reutilizar sistemas existentes; preparar cópia de teste e ponto de início (`L_Home_Integration`).
- [ ] Integrar personagens essenciais e NPCs nas cenas. Modelos, escala, animação e rostos: aprovados para continuar. Confirmar circulação de poucos carros sem afetar trajetos.
- [x] Iluminação Morning/Afternoon/Dusk/Night e tratamento de imagem por local (mapa de integração).
- [ ] Implementar ecrã preto, frase, data Sunday, October 7, 2012, CHAPTER I / HOME, transições.
- [ ] Levantar da cama (mãos/pés, sentar, bocejar, levantar); controlo do jogador após levantar. Sistema pronto.
- [ ] Despertador digital e interação direta de desligar; objetivo em inglês. Sistema pronto.
- [ ] Telefone com vibração, mensagens em inglês da mãe e do amigo, resposta manual “I'm ready. Come over!”. Sistema pronto.
- [ ] Interação universal e inspeção 3D com desfoque, rotação, zoom e ações contextuais. Sistema pronto; versão final por avaliar pelo criador.
- [ ] Pequeno-almoço opcional (pão e chá); duas tarefas opcionais (sala e plantas), regador, recado no frigorífico. Sistema pronto.
- [ ] Troca de roupa no roupeiro do quarto. Sistema pronto e colocado no quarto.
- [ ] Registo de ações, objetivos opcionais e principais (sem HUD permanente obrigatório), mensagens/monólogos condicionais. Sistema pronto, em memória. Não implementar karma/fome.
- [ ] Evento manual de amizade: temporizador ~60 s após envio, sem temporizador de tarefas, sem duplicação se repetir botão; aguardar fim de animações.
- [ ] Câmara obrigatória antes de sair, com lembrete se faltar. Câmara e recolha prontas e aprovadas; falta a condição da história.
- [ ] Três pancadas, óculo, resposta opcional e porta; apresentação do amigo e diálogo em inglês.
- [ ] Descida das escadas com o amigo a apresentar planos verbalmente; seguir/aguardar jogador, sem antecipar escritórios.
- [ ] Validar progressão com qualquer subconjunto das três atividades opcionais (pequeno-almoço, sala, plantas); entrar/sair de inspeção, enviar resposta várias vezes, esperar, tentar sair sem câmara, ouvir sinal, abrir porta e descer sem bloqueios.
- [ ] Depois de funcional, polir animações, vozes, efeitos sonoros, legendas e mistura. Música original nostálgica apenas nos momentos emocionais selecionados.

### Chapter 1 — trabalho de design ainda por fechar

- [ ] Decidir o que acontece à ideia de o protagonista não se lembrar das caras, agora que as personagens têm rosto (secção 02).
- [ ] Escolher que cenas ficam nos momentos principais da câmara.
- [ ] Nomes dos protagonistas e NPCs, cidade fictícia, idades finais (17 é proposta), motivo e destino da mudança.
- [ ] Confirmar texto final, interpretação e horários das cenas 01–06; cadência de pancadas, posições de telemóvel/câmara, acessibilidade e controlos.
- [ ] Decidir a procura da cápsula (B+C, marca e lata de bolachas são propostas), conteúdo final e diálogo de gravação/3 destinos.
- [ ] Desenhar mapa da cápsula quando alteração do bairro terminar; nomes dos locais, posições, UI/mapa na mão, marcações, pistas verbais e recompensas por gravação/conversa.
- [ ] Guião detalhado do passeio, futebol simples, banco, compras, pagamento, corrida e recompensas.
- [ ] Guião do regresso, mensagens condicionais, caixas e arrumação, jogo de tanques e snacks, conversa que antecede saída silenciosa à noite.
- [ ] Guião detalhado dos escritórios, sequência e layout interior, nota dos objetos, flashback, porta, telhado, separação, telefone e passagem.
- [ ] Definir texto de documentos em inglês, vozes e efeitos finais, música emocional original, implementação e playtests; não assumir estados técnicos finalizados.

### Chapter 2 — design e implementação

- [x] Level 0 exclusivamente, A+B+C, mapa semiaberto B, dimensão média B (objetivo 35–50 min).
- [x] Transição sem corte/jumpscare, reação, chamada sem rede e desaparecimento dos pontos de referência.
- [x] Corredor que escurece, galeria com objetos desaparecidos e slide no escuro; sem puzzles nas zonas iniciais.
- [x] Quatro ideias para zona 2 provisoriamente combinadas.
- [ ] Clarificar esboço (galerias inferiores atrás/abaixo do slide; ligação física explorável com labirinto), aprovar planta, escala, alturas, corredores e acessos.
- [ ] Preparar briefing e blockout modular em UE5, testar progressão, visibilidade e circulação antes dos assets definitivos.
- [ ] Definir restante percurso, zonas, regras espaciais e eventos; não introduzir puzzles nas zonas iniciais.
- [ ] Detalhar placa, mobiliário, objetos e pistas; decidir se é possível reconhecer a origem sem exigir leitura.
- [ ] Posicionar porta da infância e loop, gravações e falso regresso; sincronizar duas épocas e rever texto inglês.
- [ ] Definir aplicação exata das memórias das ações de Home, estados e possíveis consequências no final sem alterar cliffhanger.
- [ ] Fechar ambiente, som, guião, interação, checkpoints/estado, desempenho e testar com jogadores novos.

**Validação geral.** Separar acontecimentos obrigatórios, interações opcionais e objetos examinados. Registar o que o jogador realmente fez. Preservar coerência das portas, telefone, câmara, mapa e cápsula. Não bloquear a história por conteúdo opcional. Só o criador confirma que uma tarefa está aprovada.

### Reservado ao autor · Jogo completo

O amigo cresce e torna-se cientista para reencontrar o protagonista. Após o desaparecimento noturno, os pais poderão descobrir que o filho está desaparecido na manhã da mudança; é uma hipótese de encenação para o jogo completo. A explicação da reconstrução das memórias também fica reservada ao jogo completo. Guardar esta evolução para o jogo completo. Não produzir agora laboratório, versão adulta ou sistema de viagens temporais. Continuam em aberto a duração relativa do tempo, a investigação, uma eventual entidade imitadora, o reencontro, o cooperativo e o desfecho. A ação do jogador deve ser indispensável.

### Fontes e limites

GDD v0.7 integral, decisões do criador de 29 e 30 de dezembro de 2026 e relatórios da fase 1, com inspeção direta do projeto Unreal. A v0.7 baseou-se no GDD v0.6 integral, em decisões posteriores da conversa Home e em decisões recuperadas da conversa Backrooms StoryLine C-2 (corredor, galeria, slide, zona 2 e esboço provisório). A conversa C-2 foi consultada por recuperação contextual dos trechos relevantes, não por inspeção direta e integral da conversa nem das suas plantas. Traduções inglesas, horários específicos, parâmetros e nomes técnicos são redações de trabalho quando não confirmados. Os trabalhos sem prova de implementação ficam pendentes de validação.
