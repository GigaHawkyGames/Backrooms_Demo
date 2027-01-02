# Chapter 1 — Otimização de desempenho e carregamento por zonas

31/12/2026 | Mapa: `Maps/Chapter1/L_Home_Integration` | Estado: instalado e testado, à espera da avaliação do criador

## Resumo

- Todos os 24 locais medidos no jogo empacotado ficam acima de 60 fps a 1080p. Antes, a sala e a janela da sala ficavam entre 51 e 56 fps.
- O mapa principal continua a ser o mesmo. Está agora dividido em zonas que carregam e descarregam sozinhas.
- O aspeto não mudou: 24 vistas comparadas antes e depois, e outras 24 com todas as portas abertas, de manhã e à noite.
- Os saltos ao carregar zonas ficaram mais pequenos, mas não desapareceram. Os maiores que restam são perto dos escritórios e já existiam.
- O espelho do armário da entrada está corrigido.
- O jogo desenha a imagem a cerca de 73% da resolução e estica-a até 1080p. Já era assim antes. Ver "Decisão pendente".

## Como foi medido

Ryzen 7 5700X, RTX 4060 (8 GB), 32 GB de RAM. Jogo empacotado (Development), 1920×1080, sem limite de imagens, sem VSync, uma medição de cada vez. As duas versões foram medidas no mesmo dia, com o mesmo programa de medição, nos mesmos pontos e com as mesmas opções. Em cada ponto espera-se 4 segundos e mede-se durante 3.

Os valores "antes" são melhores do que os do relatório da Fase 1 (sala a 47 fps). O computador estava mais livre desta vez, por isso só se comparam valores do mesmo dia.

A versão Shipping não foi medida. Costuma ser igual ou mais rápida.

## Diagnóstico

O limite é sempre a placa gráfica. O processador demora 2,5 a 5 ms por imagem e passa o resto do tempo à espera.

| Causa | Custo | O que se fez |
|---|---|---|
| Cada divisão calculava as sombras das lâmpadas das outras divisões, através das paredes (13 lâmpadas na sala) | 5 a 7 ms de sombras | Só contam as lâmpadas cuja luz chega ao que se vê |
| Luz indireta (Lumen) | 2 a 3,5 ms | Mantida. Baixar a qualidade quase não dava ganho |
| Reflexos de alta qualidade junto aos espelhos | cerca de 3 ms | Mantidos. O primeiro uso, que parava o jogo 115 a 136 ms, é feito agora no início |
| Escadas dos andares de baixo, árvores e detalhes escondidos, sempre carregados | chamadas de desenho e memória | Carregamento por zonas |
| Onze personagens de avaliação, escondidas mas presentes no jogo | memória e animação | Passaram para um nível que só existe no editor |

Verificado e sem necessidade de mudança:

- **Texturas:** 505 MB em uso na sala, 867 MB na rua, para um limite de 1000 MB. A maior ocupa 10 MB. O carregamento progressivo funciona.
- **Geometria:** quase tudo já usa Nanite. As árvores têm versões simplificadas para longe.
- **Imagens secundárias:** nenhuma permanente. A câmara de filmar, o telemóvel e as gravações só desenham quando estão em uso. O óculo usa a câmara do jogo e não uma imagem extra.
- **Portas, gavetas e interruptores:** já só trabalham enquanto se mexem.

## Carregamento por zonas

Foram usados níveis secundários clássicos do Unreal, comandados por um objeto no mapa, o `ZoneDirector`. O World Partition foi posto de parte: obrigava a converter o mapa e a rever todas as ligações entre objetos, para um bairro pequeno.

**Regra principal:** só o cenário parado é que sai da memória. Portas, gavetas, interruptores, objetos, personagens, eventos, história e todas as luzes ficam sempre no mapa principal. Por isso o estado não se perde quando uma zona descarrega.

| Zona (`Maps/Chapter1/Zones/`) | Objetos | Quando está carregada |
|---|---|---|
| Mapa principal | 1084 | Sempre: apartamento visível, patamar, prédios e tudo o que se vê das janelas |
| `L_Home_ApartmentDetail` | 484 | Em casa e até 52 m. Sai aos 64 m |
| `L_Home_Stairs` | 519 | No hall, no prédio e até 95 m. Sai aos 108 m |
| `L_Home_NeighborhoodDetail` | 609 | Do 4.º andar para baixo e na rua |
| `L_Home_GroceryExterior` | 165 | Dos andares do meio para baixo e na rua |
| `L_Home_OfficeExterior` | 255 | Dos primeiros andares para baixo e na rua |
| `L_Home_EvaluationCast` | 11 | Só no editor |
| Interiores da mercearia, escritórios e sala amarela | — | Como antes: entram aos 80 m, saem aos 95 m |

- As zonas da rua carregam uma a uma durante a descida. No jogo empacotado ficam prontas em 0,1 a 0,7 segundos.
- Cada zona sai mais longe do que entra e só depois de 12 a 20 segundos, para não andar a carregar e descarregar.
- Se o jogador chegar a um sítio cujo chão ainda não carregou, o jogo espera por ele. Assim não se cai pelo chão.
- O que sai do mapa foi escolhido com um teste de visibilidade a partir das janelas e da varanda. Nada do que se vê de casa foi retirado.
- O patamar e o que se vê pelo óculo estão sempre no mapa principal.

**Luzes:** em cada divisão contam as suas próprias lâmpadas e as que lá chegam pelas portas. Uma porta fechada corta as da divisão ao lado; abrir a porta volta a ligá-las logo. As janelas, os interruptores e os períodos do dia continuam a mandar como antes.

## Resultados no jogo empacotado (antes → depois)

| Local | ms | fps | p99 (ms) | Chamadas de desenho | RAM (MB) | VRAM (MB) |
|---|---|---|---|---|---|---|
| Quarto | 14,3 → 12,2 | 70 → 82 | 15,8 → 14,0 | 3573 → 1912 | 2766 → 2680 | 4161 → 4070 |
| Janela do quarto | 14,0 → 12,2 | 71 → 82 | 15,8 → 13,5 | 3181 → 1714 | 2736 → 2650 | 4161 → 4070 |
| Sala | 18,1 → 15,2 | 55 → 66 | 20,0 → 17,6 | 4162 → 2570 | 2751 → 2680 | 4227 → 4171 |
| Janela da sala | 19,5 → 16,4 | 51 → 61 | 21,0 → 18,1 | 3811 → 2398 | 2745 → 2650 | 4227 → 4136 |
| Varanda | 11,5 → 11,1 | 87 → 90 | 13,3 → 12,4 | 3397 → 2588 | 2746 → 2659 | 4227 → 4136 |
| Varanda, lado esquerdo | 11,3 → 10,7 | 88 → 94 | 13,0 → 12,2 | 3755 → 2400 | 2748 → 2652 | 4274 → 4136 |
| Cozinha | 15,5 → 12,6 | 64 → 79 | 17,2 → 14,1 | 4377 → 1969 | 2739 → 2668 | 4291 → 4201 |
| Janela da cozinha | 14,3 → 12,5 | 70 → 80 | 15,6 → 14,2 | 3267 → 1566 | 2738 → 2668 | 4244 → 4201 |
| Quarto dos pais | 15,3 → 14,5 | 65 → 69 | 16,9 → 16,0 | 3248 → 2403 | 2801 → 2655 | 4367 → 4302 |
| Janela dos pais | 15,1 → 14,6 | 66 → 68 | 16,6 → 16,0 | 2287 → 1996 | 2795 → 2650 | 4332 → 4266 |
| Hall, frente ao espelho | 15,2 → 12,8 | 66 → 78 | 16,9 → 14,5 | 3422 → 1994 | 2800 → 2660 | 4367 → 4235 |
| Patamar | 12,2 → 10,6 | 82 → 95 | 13,5 → 12,5 | 2634 → 1297 | 2789 → 2676 | 4414 → 4235 |
| Escadas | 14,5 → 13,6 | 69 → 74 | 15,9 → 15,2 | 2493 → 1288 | 2822 → 2647 | 4432 → 4401 |
| Porta do prédio | 9,5 → 9,5 | 105 → 105 | 11,0 → 10,9 | 1135 → 1137 | 2822 → 2627 | 4589 → 4590 |
| Caminho do bairro | 10,4 → 10,3 | 96 → 97 | 12,2 → 11,9 | 1213 → 1146 | 2792 → 2568 | 4654 → 4653 |
| Parque | 9,7 → 9,6 | 104 → 104 | 11,0 → 11,2 | 1003 → 956 | 2804 → 2584 | 4606 → 4653 |
| Mercearia, fora | 10,0 → 9,9 | 100 → 101 | 11,5 → 11,4 | 968 → 969 | 2806 → 2587 | 4606 → 4653 |
| Mercearia, dentro | 11,6 → 11,7 | 86 → 86 | 13,4 → 13,4 | 1128 → 1131 | 2837 → 2589 | 4670 → 4589 |
| Escritórios, fora | 9,1 → 8,6 | 110 → 116 | 10,9 → 10,3 | 1481 → 1479 | 2897 → 2698 | 4865 → 4834 |
| Escritórios, dentro | 9,2 → 8,7 | 109 → 115 | 10,4 → 14,0 | 1119 → 1080 | 2914 → 2562 | 4929 → 4842 |
| Sala amarela | 9,1 → 8,6 | 110 → 117 | 10,7 → 10,6 | 1095 → 1077 | 2915 → 2563 | 4865 → 4842 |
| Sala à noite | 18,0 → 15,1 | 56 → 66 | 19,6 → 17,0 | 4904 → 3368 | 2816 → 2611 | 4739 → 4670 |
| Janela do quarto à noite | 14,2 → 12,6 | 71 → 79 | 16,0 → 28,6 | 3989 → 2625 | 2815 → 2616 | 4675 → 4507 |
| Bairro à noite | 11,0 → 11,1 | 91 → 90 | 12,8 → 13,0 | 1778 → 1731 | 2805 → 2634 | 4704 → 4571 |

Dentro de casa há em média 37% menos chamadas de desenho. A RAM desce cerca de 165 MB e a VRAM cerca de 70 MB. A mercearia, os escritórios e a rua ficam na mesma: já estavam acima de 85 fps. O p99 da janela do quarto à noite sobe porque a medição salta da sala amarela para casa e apanha as zonas da rua a descarregar nesse momento.

### Transições

| Percurso | Mediana (ms) | p99 (ms) | Pior frame (ms) | Frames acima de 25 ms |
|---|---|---|---|---|
| Quarto → hall → escadas → rua | 11,3 → 10,7 | 18,1 → 17,6 | 135 → 40 | 3 → 2 |
| Rua → mercearia → rua | 10,4 → 10,2 | 14,3 → 12,4 | 19 → 15 | 0 → 0 |
| Mercearia → escritórios → rua | 10,2 → 10,0 | 14,9 → 14,1 | 41 → 36 | 7 → 4 |
| Escritórios → rua → prédio | 10,8 → 10,5 | 17,9 → 16,9 | 69 → 35 | 4 → 4 |

Os frames lentos que restam são a entrada e a saída dos interiores dos escritórios, entre 25 e 40 ms cada, e uma ou duas zonas durante a descida. Foram medidos a voar pelo percurso a 4,5 e 6 m/s.

## Aspeto

As imagens foram comparadas ponto a ponto. Durante o trabalho esta comparação apanhou dois erros meus, já corrigidos: a lâmpada principal da sala apagava-se e, da varanda, a janela da cozinha perdia a luz.

![Antes à esquerda, depois à direita](Images/Chapter1_Optimization/Antes_Depois.jpg)

## Espelho da entrada

A Fase 2 tinha deslocado o vidro do armário 2,75 cm para dentro da porta de madeira. Ao aproximar, a madeira tapava partes do espelho e apareciam manchas pretas. O vidro voltou ao sítio. Visto a 130, 90, 65, 45 e 32 cm e de lado, sem manchas. O espelho da consola e as portas com vidro também foram vistos.

![O armário a 130, 90, 65, 45 e 32 cm e de lado](Images/Chapter1_Optimization/Espelho_Entrada.jpg)

## Testes

Testes automáticos dentro do jogo, com teclas verdadeiras, no mapa dividido:

| Teste | Resultado |
|---|---|
| Manhã completa com tudo, uma ou nenhuma tarefa, chegada do amigo a meio, dia inteiro | 6 grupos, 184 verificações, 0 falhas |
| Descer com o amigo e sem ele à espera, até à rua | 56 verificações, 0 falhas |
| Zonas: carregar no hall, preparar a rua na descida, sair e voltar de repente, não cair | 17 verificações, 0 falhas |
| Estado depois de descarregar e voltar: portas, gavetas, interruptores, objetos e história | Igual |
| Descer e subir as escadas a pé | Sem cair, 0 pontos falhados |
| Óculo antes de sair e depois de voltar da rua; durante a chegada do amigo | Patamar pronto, sem imagens secundárias |
| Câmara levantada com visão noturna, à noite, no hall, escadas e rua | 11 verificações, 0 falhas |
| Quatro períodos do dia com as luzes da casa | 0 falhas |
| Todas as portas, gavetas e objetos ao alcance; espelhos; ambiente | 0 falhas no jogo |
| 3127 objetos do mapa comparados com o original, com posição e mais de 30 propriedades cada | Todos iguais |

Limites destes testes: foram feitos sem monitor, por programa. Ninguém jogou o capítulo do princípio ao fim à mão com o mapa dividido. No jogo empacotado correram as medições e os percursos, não os testes de história.

Encontrado e não alterado: na entrada, o interruptor da cozinha está colocado por cima do calendário de parede. Funciona, mas vê-se mal. Já era assim.

## Correção de 01/01/2027: a casa vazia no Play do editor

Na primeira entrega, as zonas só carregavam no jogo lançado à parte e no jogo empacotado. Com o Play do editor, o Unreal acrescenta `UEDPIE_0_` aos nomes dos níveis. O controlador tirava esse prefixo só de um dos lados da comparação, por isso não encontrava nenhuma zona e a casa aparecia sem móveis e sem escadas. Nada tinha sido apagado dos ficheiros.

Corrigido em `BRZones.cpp` e testado no projeto com o Play do editor, duas vezes seguidas: as 5 zonas carregam no quarto, sala, entrada, escadas, rua, mercearia e escritórios. Este teste (`correr/pie.sh`) não tinha sido feito antes.

No mesmo dia: a tecla Espaço salta a animação de acordar (`BRWakeUp`), com o aviso `[Space] Skip` no canto.

## Ferramentas

No jogo de desenvolvimento, na consola:

| Comando | Efeito |
|---|---|
| `BR.Zones 1` | Mostra as zonas no ecrã: carregada, visível ou descarregada, e quantas luzes contam |
| `BR.Zones.All 1` | Carrega tudo, para comparar |
| `BR.Zones.Lamps 0` | Liga o cálculo de todas as luzes, para comparar |
| `BR.Doors 1` / `0` | Abre ou fecha todas as portas |

As zonas aparecem também no painel de testes que já existia. No editor, todas as zonas abrem com o mapa e podem ser editadas como sempre. Para saber a que nível pertence um objeto, usar a janela Levels.

## Ficheiros

- Novos: `Source/Backrooms/Gameplay/BRZones.h` e `.cpp`; seis níveis em `Maps/Chapter1/Zones/`; `Maps/Archive/L_Home_Integration_Backup_v3`.
- Alterados: `L_Home_Integration`; `BRCompanion` (o amigo descansa enquanto está escondido e é animado menos vezes ao longe); `BRDebugPanel` e `BRDevTour` (ferramentas); `Config/DefaultEngine.ini` (secção `StreamingSettings`, limites de trabalho por imagem).
- Scripts em `D:\_Blender&Assets\Blender\Gameplay\Scripts`: `ue_o1_espelho.py`, `o_luz.py`, `o_pvs.py`, `ue_o2_zonas.py`, `teste_otim.py`.

Nenhum modelo, textura, material, luz ou preset aprovado foi alterado.

## Voltar atrás

`Maps/Archive/L_Home_Integration_Backup_v3` é o mapa inteiro, já com o espelho corrigido, imediatamente antes da divisão. Basta duplicá-lo para `Maps/Chapter1/L_Home_Integration`. O código novo não faz nada num mapa sem `ZoneDirector`. Para anular só os limites de carregamento, apagar a secção `StreamingSettings` do `DefaultEngine.ini`.

## Limites conhecidos

- A janela da sala é o ponto mais pesado. A 100% de resolução a casa volta a ficar abaixo de 60 fps.
- Quando se muda a posição de uma lâmpada ou de uma parede da casa, é preciso refazer as listas de luzes com `o_luz.py` e `ue_o2_zonas.py`. Senão uma luz pode faltar numa divisão.
- O computador do criador é o único em que foi medido.
- Não há gravação de progresso. O estado mantém-se durante a sessão, como pedido.

## Decisão pendente

O projeto usa a opção do Unreal que reduz a resolução interna conforme o ecrã: a 1080p desenha 1400×788, cerca de 73%. A imagem a 100% seria mais nítida, mas a sala, medida antes desta otimização, passava para 28 ms (cerca de 36 fps). Nada foi mudado. A decisão liga-se à da suavização da imagem (TAA ou outra), que continua por tomar.

## Próximos passos recomendados

1. Decidir a resolução interna juntamente com a suavização.
2. Aliviar a entrada nos interiores dos escritórios, quando a Fase 5 lá chegar.
3. Repetir estas medições no fim de cada fase, com o mesmo programa.
