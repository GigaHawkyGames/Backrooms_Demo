# Relatório de desenvolvimento: correções de gameplay (V5)

28 de dezembro de 2026 · Unreal Engine 5.8 · nível `/Game/Backrooms/Maps/Test/L_Gameplay_Test` · nada foi integrado no mapa principal, nada foi enviado para o Git.

Outros documentos: [guia dos sistemas](Gameplay_Systems.md) · [créditos de áudio](Audio_Credits.md) · [como trocar as imagens pretas](Photo_Replacement_Guide.md).

## 1. Resumo

Os problemas que apontaste depois de testares a V3 estão corrigidos no nível de testes, à espera da tua avaliação. O pão com e sem manteiga ficou de fora, como pediste.

**Os sons continuam a precisar de ti.** Escolhi as gravações pela descrição, pela forma da onda e por medições. Não as consigo ouvir.

### O que mudou na V5

| Pedido | Causa | Correção |
|---|---|---|
| Os pés tentavam subir a cama e outros móveis | A procura do chão começava 48 cm acima dos pés, e as caixas invisíveis das interações também contavam como chão | Só contam coisas até 24 cm, com espaço para o corpo. A cápsula sobe até 28 cm (eram 45) |
| As portas do armário da cozinha atravessavam-se | As duas tinham a dobradiça no mesmo ponto | Dobradiças nos lados de fora. Nenhuma porta ou gaveta atravessa outra: para antes. A cadeira ao lado recuou 17 cm |
| Gotas da rega fora do vaso quando o jogo engasga | A água avançava tudo num só passo, e as gotas saltavam por cima do vaso | O movimento é dividido em passos curtos. A 10, 20 e 47 imagens por segundo, nenhuma gota fora (antes, a 10, eram 751) |
| Agachar | Não existia | Ctrl (manter). Agacha, anda em todas as direções a 90 cm/s e sobe escadas. Passos mais baixos. Larga a tecla e levanta-se, se houver espaço |

![Agachar](Images/v5_agachar.jpg)

**Resultados:** 34 aproximações a móveis sem pés em cima, todas as portas e gavetas a abrir por completo sem se cruzarem, 15 verificações de agachar. O pé assente desliza cerca de 3 cm/s agachado e 10 cm/s de pé.

**Testes antigos:** passam todos, menos um caso, que acontece também com a animação da V4:

- **W/S e A/D trocados muito depressa:** em cerca de uma em cada cinco vezes, o mesmo pé soa duas vezes seguidas.

## 2. O que mudou na V4

| Problema | Causa | Correção |
|---|---|---|
| Passos com som de tique e fora de tempo | O som disparava no ponto mais baixo do pé, cerca de 0,14 s antes de ele assentar, e algumas gravações estavam cortadas a meio do impacto | O som sai no momento em que o pé para. Gravações novas, com o impacto completo |
| Passos a mais | Havia uma segunda contagem, por distância, que somava passos; e os passos do amigo soavam tão alto como os teus | Um só mecanismo: um som por contacto, pés alternados. Amigo a cerca de metade do volume |
| Som de rastejar | O roçar da roupa tocava ao acaso em 22 a 60 % dos passos | Desligado |
| Passos muito altos | — | Volume geral mais baixo, com o carpete a descer mais |
| Andar em círculos | A velocidade atrasa-se em relação ao olhar, e as pernas seguiam esse atraso aos saltos | Direção filtrada e corrigida pelas teclas |
| Trocas rápidas de WASD | Entre andar de lado e andar para trás na diagonal, a bacia vira 93° e fazia-o de repente | A troca de anca demora mais e só começa se a nova direção se mantiver |
| Mãos | Os dedos fechavam por seis valores aproximados | Cada pega foi calculada sobre a forma do objeto, com 15 articulações |
| Regar | A água era uma malha fixa | Gotas que saem dos furos, seguem a inclinação, caem com gravidade e salpicam a terra |
| `Dress` difícil de apanhar | As portas do roupeiro, que são objetos à parte, tapavam a mira | Toda a frente responde, até cerca de 2,3 m |
| Som de vestir parecido com água | A redução de ruído tinha estragado a gravação | Sequência nova: tecido, calças, cinto, t-shirt |
| Óculo | Alvo com 7 cm de raio | Alvo com 17 cm, até 2 m. Um pouco abaixo, a porta continua a abrir e a bater |
| Câmara de filmar | Desaparecia quando não estava em uso | Fica na mão, em baixo. V e botão direito fazem o mesmo. Sai da frente quando precisas das duas mãos e volta sozinha |
| Despertar | Respirações e esforços repetidos | Um bocejo e um espreguiçar. O resto é manta e cama. Animação e duração iguais |
| Portas de dermatina | — | Gravações novas: puxador, fechadura, porta pesada, fecho abafado. Animações iguais |
| Copo de chá | — | Caneca branca de cerâmica, com asa e duas linhas azuis |

![Mãos](Images/v4_maos.jpg)

![Regar](Images/v4_regar.jpg)

![Câmara de filmar](Images/v4_camara.jpg)

## 3. Como testar

As zonas têm letreiros. As 1 a 14 já existiam; as novas são estas:

| Zona | O que fazer |
|---|---|
| 6 | Pequeno-almoço, loiça e plantas. Experimenta parar a loiça a meio com Q e voltar |
| 7 | Câmara de filmar: apanhar, andar com ela na mão, V ou botão direito, botão esquerdo, roda, N |
| 9 | Falar com o amigo e afastar-te a meio da frase |
| 10 | Caixa vermelha: despertar. Depois o despertador e o roupeiro |
| 13 | Cápsula do tempo |
| 15 | Portas reais. F para bater. Na 59, o óculo |
| 16 | Gavetas de madeira e metal, armários |
| 17 | Pisos. Repete de pijama, descalço |
| 18 | Sala escura: V, depois N |
| 19 | Parede de sons: cada caixa toca um conjunto; carrega várias vezes para ouvir as variações |

## 4. Resultados dos testes

Testes automáticos no jogo a correr fora do editor. **Passar num teste não aprova uma animação:** vi as imagens das mãos em primeira e terceira pessoa, mas o movimento só tu podes avaliar a jogar.

| Área | Verificações que passam |
|---|---|
| Passos: ritmo e contacto em 17 situações (andar, correr, lados, trás, diagonais, trocas rápidas, escadas, descalço, parado) | 17 |
| Passos nos dez pisos, do jogador e do amigo | 14 |
| Pernas: círculos e trocas de direção, v003 contra v004 | 6 |
| Pequeno-almoço, loiça, plantas | 27 |
| Câmara de filmar e visão noturna | 23 |
| Roupeiro (21 pontos de mira) e óculo (30 pontos) | 7 |
| Roupa e conversas à distância | 16 |
| Despertar, despertador, abertura do capítulo | 24 |
| Portas, gavetas, óculo | 49 |
| Cápsula do tempo | 31 |
| Telemóvel e ecrãs | 20 |
| Guardar, fechar o jogo e reabrir | 8 |
| Inspeção, atividades, compatibilidade, eventos, amigo, painel, luzes, bola, desempenho | 112 |
| **Total** | **354, sem falhas** |

Quatro testes antigos deram falso alarme e foram corrigidos: contavam imagens em vez de tempo, ou não esperavam pelo novo tempo de vestir.

**Passos, medidos nos ossos:** em marcha normal, nenhum contacto ficou sem som e nenhum som tocou sem contacto. O desvio mediano é de 0 ms. Nas trocas muito rápidas de tecla, os pés arrastam-se e o jogo ignora esses toques de propósito.

**Pernas, comparadas com a versão anterior:**

| Situação | Mudança de direção das pernas | Rotação da bacia (picos) |
|---|---|---|
| Círculo a andar em frente | 145 → 13 °/s | 148 → 110 °/s |
| Círculo na diagonal | 164 → 12 °/s | 126 → 114 °/s |
| Lado e trás alternados | 94 → 70 °/s | 537 → 361 °/s |
| W, A, S, D seguidos | 318 → 292 °/s | 836 → 524 °/s |
| W e S alternados | 360 → 311 °/s | 738 → 754 °/s (sem melhoria) |

**Desempenho** a 1600×900, na tua placa de 8 GB: cerca de 8 ms por imagem a andar, 8,5 com a câmara na mão, 8,2 no visor e na visão noturna. O custo dos sistemas ficou abaixo do limite de 0,5 ms.

A versão empacotada não foi refeita na V4. A que existe em `Backrooms/Saved/Teste_Empacotado` ainda é a V3.

## 5. Limitações

**À espera da tua autorização**

- O material base `M_Apartment_Opaque`, do apartamento aprovado, não tem a opção "Used with Nanite". Fora do editor, sete materiais (`MI_Apt_Velvet`, `Terracotta`, `Plastic`, `Paint`, `Metal`, `Linen`, `Ceramic`) aparecem cinzentos. É ligar uma opção, mas o ficheiro não é desta fase.

**À espera de ficheiros teus**

| O quê | Estado agora |
|---|---|
| Sons `Breath In`, `Breath Out`, `Cam Away`, `Cam REC`, `Cam LCD`, `Cam Button`, `Cam Take`, `Dig` | Desligados. Os ficheiros e os eventos continuam no sítio |
| Modelo do pão com manteiga e sem manteiga | Continuam os provisórios. A pega da mão terá de ser refeita para os novos |
| Vozes definitivas | Continuam as provisórias |

Formato ideal para os sons: WAV mono, 16 bits, 44,1 ou 48 kHz, com 3 a 5 variações nos que se repetem.

**Animação**

- Regar usa só a mão direita. Experimentei apoiar com a esquerda, mas o braço cruzava o corpo de forma pouco natural.
- Ao pegar no primeiro prato e ao chegar à torneira, o ombro estica um pouco. Nota-se só em terceira pessoa.
- Entre andar de lado e andar para trás na diagonal, a anca continua a virar. É assim que as animações aprovadas foram feitas; agora só vira mais devagar.
- W e S alternados muito depressa ainda têm uma mudança brusca.
- Encostado a uma parede, a câmara de filmar encolhe-se até sair da vista.
- As personagens não têm animação de falar.

**Técnica**

- A locomoção corrigida é uma cópia (`ABP_Locomotion_8Dir_v005`), ligada só neste nível. A original e o `L_MovementPlayground` não mudaram.
- Não há menu nem pontos de gravação no jogo. Guardar e carregar funciona, mas só é chamado pelos testes ou por Blueprint.
- As gravações antigas ficaram no projeto, sem uso. Não as apaguei.
- Nada foi testado no mapa principal.

## 6. O que falta para o resto do Chapter 1

Só análise. Nenhum diálogo, acontecimento ou consequência foi inventado.

| Sistema | O que já serve | O que falta construir | O que tens de decidir |
|---|---|---|---|
| Compras e pagamento | Apanhar e inspecionar objetos, objetivos, conversa com escolhas | Cesto ou saco com lista, balcão, entrega do dinheiro com as mãos | Lista de compras, preços, o que acontece se faltar algo |
| Melhor amigo | Seguir, guiar, esperar, abrir portas, conversas à distância | Animações de falar e gesticular, percurso no bairro | Diálogos definitivos |
| Corrida até casa | Correr sem limite, amigo com navegação, áreas de evento | Amigo a correr ao teu ritmo, partida, meta, resultado | Percurso, e se ganhar ou perder muda alguma coisa |
| Arrumar e mover caixas | Tarefas com mãos, arrumar | Pegar com duas mãos, andar com a caixa, pousar no sítio | Quantas caixas, onde, e o que têm dentro |
| Computador | Inspeção com fundo desfocado, ecrã do telemóvel como base | Sentar e levantar, ecrã com cursor, ambiente de trabalho de 2012 | Que programas existem |
| Jogo de tanques | Nada | Jogo próprio dentro do ecrã, com arte e sons originais | Regras, número de níveis, se é obrigatório |
| Saída silenciosa | Passos por piso, descalço ou calçado, portas com som | Medidor de ruído, quem ouve e como reage, agachar | O que acontece se fores ouvido |
| Escritório abandonado | Portas reais, visão noturna, inspeção, eventos | Colocar no mapa e iluminar | Ordem dos acontecimentos |
| Telefone antigo | Inspeção, sons, conversa sem pessoa presente | Modelo com auscultador e disco, animação de atender | Quem fala e o que diz |
| Flashbacks | Ecrãs pretos, títulos, sequências, guardar e repor o estado | Mudar de sala e de roupa sem se ver, tratamento de imagem | Conteúdo de cada um |
| Transições | Ecrã preto, títulos, troca de roupa | Mudar de mapa mantendo a história | Onde o jogo grava |

Ordem sugerida, por reaproveitar mais: compras, caixas, corrida, escritório, telefone, flashbacks, saída silenciosa, computador e tanques.

## 7. Ficheiros

| O quê | Onde |
|---|---|
| Código | `Backrooms/Source/Backrooms/Gameplay/` (novos na V4: `BRWater`, `BRLocomotion`) |
| Animações das mãos | `Content/Backrooms/Characters/Animations/Hands/` |
| Despertar | `Content/Backrooms/Characters/Animations/WakeUp/…_02` |
| Sons | `Content/Backrooms/Audio/Waves`, `Cues`, `Settings` |
| Modelos | `Content/Backrooms/Environment/Props/Interactive/` |
| Fontes e scripts | `D:\_Blender&Assets\Blender\Gameplay\` (`Modelos_v4`, `Audio_v4`, `Scripts/maos_v4`, `Scripts/ue_v4.py`) |
| Cópias de segurança | `D:\_Blender&Assets\Blender\Gameplay\Backup\` |

## 8. Fases anteriores

Histórico. Onde diferir das secções 2 a 5, valem a V4 e a V5.

### V3 (27 de dezembro): o que tinha mudado

| Pedido | O que está feito |
|---|---|
| Despertar | 22,5 s em vez de 10. Pálpebras, bocejo, espreguiçar, manta, pausa sentado. O som de tontura saiu. Despertador digital, que continuas a desligar à mão |
| Portas | 10 portas reais do apartamento, do prédio e do escritório, com sons próprios de interior, dermatina, aço e madeira. `Can Knock` por porta. O ritmo do amigo mantém-se. Óculo na porta 59 |
| Gavetas e armários | Mesmas animações. Sons separados para puxar, deslizar, fim de curso e fechar |
| Som | 318 ficheiros a partir de 123 gravações reais. 10 pisos calçado e 5 descalço, com 6 a 10 variações cada |
| Câmara de filmar | Modelo novo, mão na correia, ecrã ao vivo, zoom, gravação, bateria, visão noturna |
| Tarefas | Pão, maçã, chá, três pratos e três plantas, com as mãos |
| Roupa | Roupeiro com ecrã preto. Muda o corpo, as mangas, os pés e os passos, e fica guardado |
| Telemóvel | Mais à direita, com bateria |
| Conversas | Voz e legenda desaparecem com a distância e voltam quando te aproximas |
| Cápsula | Só se abre e se escolhe dentro da inspeção. A lata desliza para o lado e o objeto aparece do outro |

Em cima à esquerda, a câmara antiga; as outras cinco são da nova. Em baixo, a mesma sala às escuras sem e com visão noturna.

![Câmara](Images/v3_camara.jpg)

A primeira imagem é o despertador antigo.

![Despertar](Images/v3_despertar.jpg)

![Tarefas](Images/v3_tarefas.jpg)

![Cápsula](Images/v3_capsula.jpg)

![Zonas novas](Images/v3_zonas.jpg)

Telemóvel nas três resoluções:

![Telemóvel](Images/v3_telemovel.jpg)

### Personagens e cabelos

![Personagens](Images/personagens.jpg)

- **Cabeças:** anatomia natural (crânio, maxilar, orelhas, pescoço), rosto liso, sem olhos, boca, sobrancelhas ou narinas.
- **Cabelos:** tiras com transparência, com um penteado diferente por personagem e 4 níveis de detalhe.
- **Preservado:** esqueletos, roupas e animações. As cabeças são peças separadas, presas ao corpo. Os ficheiros aprovados não foram alterados.
- **Na primeira pessoa** a tua cabeça fica escondida, mas aparece na sombra e nas câmaras exteriores (tecla C).

Frente, perfil e costas das 11: [cabecas.jpg](Images/cabecas.jpg). Amigo à porta, antes e depois: [amigo_antes_depois.jpg](Images/amigo_antes_depois.jpg).

**Andar para os lados:** a bacia, o tronco, os ombros e os braços passaram a acompanhar o passo, nas 12 animações laterais e diagonais. Os originais estão em `Animations/Backup_Lateral_v001`.

### Objetos

![Antes e depois](Images/objetos_antes_depois.jpg)

Esquerda: antes. Direita: agora.

| Refeitos | Reutilizados |
|---|---|
| Telemóvel, despertador, câmara de filmar, regador, 2 chaves, lata de chá, pequeno-almoço (pão, prato, chá), bola de futebol | Portas, mesas, cadeiras, cama, cómoda, sofá, plantas, lava-loiça, rádio, baliza, fotografia e carta |

Todos têm texturas PBR com desgaste e 3 níveis de detalhe. As versões antigas continuam no projeto.

### Fotografias e cartazes

![Fotografias](Images/fotografias_antes_depois.jpg)

29 imagens, em 9 materiais, usadas no apartamento, no prédio, na mercearia, na rua e no nível de testes. Só mudou a área da imagem. Molduras, papel, vidro, texto, desgaste, geometria e UVs ficaram iguais.

Não mexi em paisagens, carros, matrioscas, gato de porcelana, mapas, documentos e sinalização.

Lista completa e instruções: [Photo_Replacement_Guide.md](Photo_Replacement_Guide.md). Os originais estão em `Environment/RealWorld/Backup_Photos_v001`.

### Despertar

![Despertar](Images/despertar_antes_depois.jpg)

- **Pijama:** t-shirt cinzenta, calças axadrezadas e pés descalços, no mesmo esqueleto.
- A barra de energia já não aparece.
- **Corrigido:** pele a atravessar a roupa durante o movimento e manta sem padrão fora do editor.
- A passagem para o controlo do jogador continua sem saltos.
- **Abertura completa** (caixa azul da zona 10): ecrã preto, "I still remember that day.", "Sunday, October 7, 2012", "CHAPTER I — HOME" e despertar.

**Limitações nessa fase:** o corpo ainda entra até cerca de 5 cm no colchão ao sentar, fora do campo de visão. A manta pode tocar na ponta do pé por instantes.

### Cápsula do tempo

![Cápsula](Images/capsula.jpg)

**Substituído na V3**: a lata abre-se e o destino escolhe-se dentro da inspeção.

O destino só pode ser escolhido uma vez e fica guardado. O conteúdo é provisório: carrinho sem rodas, três moedas, pião, pulseiras, fotografia preta e mapa de criança. O mapa pode ser levado e consultado com **M**.

Os textos e as opções são provisórios. Não há localização definitiva nem descoberta narrativa.

### Outros pontos ainda válidos

- **O GDD v0.7 não foi encontrado.** Foi usada a v0.6, da pasta Downloads. Se a v0.7 mudar cenas, a secção 6 precisa de ser revista.
- Os interruptores já não disputam as luzes com `BP_EnvironmentLight`. Não foi testado no mapa principal.

## 9. Integração (só depois de aprovares)

1. Corrigir o material base indicado na secção 5.
2. Apartamento: portas, interruptores, gavetas, tarefas e roupeiro, numa cópia do mapa.
3. Despertar e abertura, na cama do protagonista.
4. Telemóvel, espera, porta da frente e amigo.
5. Zonas de som em cada divisão, nas escadas e na rua.
6. Navegação nas escadas do prédio e percurso até à rua.
7. Textos definitivos e pontos de gravação.
8. Versão empacotada e medição no mapa principal.
