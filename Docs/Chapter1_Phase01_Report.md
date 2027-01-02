# Capítulo 1 — Fase 1: Preparação e validação

Data: 29 e 30 de dezembro de 2026 · Unreal Engine 5.8 · PC de teste: RTX 4060 (8 GB), 32 GB de RAM

## 0. Finalização da Fase 1 (30 de dezembro de 2026)

Aprovado por ti a 30 de dezembro: gameplay V4/V5 e os percursos dos cenários. Esta secção tem o estado final; as seguintes são o registo de 29 de dezembro e, onde houver diferença, vale esta.

### 0.1 O que mudou

| Pedido | Estado | Notas |
|---|---|---|
| Tarefas | Feito e testado | Lavar a loiça e comer a maçã desligadas. O pequeno-almoço pede só pão e chá. Carta da mãe, objetivos e diálogos atualizados |
| Câmara nova | Feito e testado | `SM_Camcorder_Body_05` e `Screen_05`; mão, dedos e correia ajustados. A anterior (`Body_04`, `Screen_03`) continua no projeto |
| Escolha da cápsula | Feito e testado | Dentro da própria vista, com três opções, confirmação e cancelar |
| Foto da cápsula | Feito e testado | Foto a 74 %, pousada dentro da lata. Mapa e pulseiras a 88 %. Nenhum objeto cruza outro ou as paredes |
| Inspeção | Feito e testado | O corpo deixa de se ver enquanto inspecionas, e o tamanho adapta-se ao objeto |
| Guardar e carregar | Desligado | Código intacto. Para ligar: `Backrooms.SaveGames 1` na consola |
| Direção visual | Feito e testado | Automática, por local e hora do dia (0.3) |
| Personagens | 11 no mapa | Pasta `Characters/Evaluation`, à vista do ponto de partida |
| Navegação | Feito e testado | O amigo andou sozinho da rua até ao quarto, pelas escadas |

**Controlos da cápsula:** roda, W/S ou setas escolhem; **E** ou botão esquerdo confirma; **Q** ou botão direito volta atrás. **F**, com a lata aberta, abre a escolha.

### 0.2 Funcionalidades desativadas (nada foi apagado)

- `Chore_Apple`, `Chore_Dishes`, `Box_Save` e `Box_Load` em `L_Gameplay_Test`: opção *In Game* desligada em cada um. Voltar a ligar repõe o objeto. No caso das tarefas é também preciso repor o objetivo, o número de passos do pequeno-almoço (3) e a carta anterior (`T_Letter_Mother_01_BC`).
- Gravação em disco: nenhum ficheiro é escrito. As decisões ficam em memória enquanto o jogo está aberto.

### 0.3 Visual por ambiente

| Onde e quando | Preset |
|---|---|
| Interiores (casa, escadas, mercearia, escritório) | 3 — Cinematic Nostalgia |
| Rua, manhã (com e sem nevoeiro) | 2 — Nostalgic Memory |
| Rua, tarde, anoitecer e noite | 1 — Cinematic Realism |

A passagem demora 1,6 s. O projeto só tem um preset de manhã, por isso os dois casos da manhã usam o mesmo. **F7** percorre os presets à mão e volta ao automático. Os períodos do dia e a noite laranja não foram alterados.

### 0.4 TAA

| Critério | Resultado |
|---|---|
| Nitidez | Ligeiramente mais suave; contornos limpos |
| Cabelo | Sem serrilhado |
| Vegetação | Estável, mas os ramos muito finos ao longe perdem algum detalhe |
| Rasto | Não vi nas imagens tiradas com a câmara a rodar |
| Custo | Até 0,9 ms |

Recomendo ligar. **Não liguei**, porque muda o projeto todo, incluindo o Capítulo 2.

### 0.5 Desempenho com o PC livre

Mediana a 1920 × 1080, motor em modo jogo, sem limite de imagens. Entre parêntesis, 29 de dezembro com outros programas abertos.

| Local | Manhã | Noite |
|---|---|---|
| Sala | 19,5 ms, 51 fps (22,2) | 18,6 ms, 54 fps (27,9) |
| Quarto | 15,5 ms, 65 fps (18,2) | 15,0 ms, 67 fps (22,8) |
| Cozinha | 16,8 ms, 60 fps | 17,6 ms, 57 fps |
| Caminho do parque | 11,3 ms, 89 fps (11,9) | 11,7 ms, 85 fps (13,8) |

A sala continua a ser o ponto mais pesado. A correção Nanite (secção 9) está pronta, **não foi aplicada** e deve recuperar 1,5 a 2,5 ms. Não voltei a medir o jogo empacotado.

### 0.6 Testes

| Grupo | Certos | Falhas |
|---|---|---|
| Cápsula: vista, seis objetos, escolha, cancelar, três destinos | 57 | 0 |
| Inspeção: dez objetos, do maior ao mais pequeno | 42 | 0 |
| Tarefas | 19 | 0 |
| Visual por ambiente, sistemas do jogador e amigo a andar | 45 | 0 |
| Regressão geral: portas, luzes, telemóvel, roupa, câmara, amigo, corrida, passos, agachar, móveis e outros | cerca de 300 | 4, explicadas abaixo |

Os quatro casos: duas falhas são a maçã, que está desligada de propósito; uma é a passagem do despertar para o jogador, que passou quando repetida com imagem; a última é o contacto sem som no arranque da diagonal para trás, já registado na secção 5.

A gravação foi testada ligada (o código funciona) e desligada (nenhum ficheiro é escrito). Desta vez não repeti o teste de fechar e reabrir o jogo.

Imagens em `Images/Chapter1_Phase01/`: `07_Camcorder`, `08_Capsule`, `09_Inspection`, `10_Heights_Proposal`, `11_Characters`, `12_TAA`.

### 0.7 Alturas: proposta para aprovares

Nada foi alterado. Imagem: `Images/Chapter1_Phase01/10_Heights_Proposal.jpg`.

| Personagem | Hoje | Proposta | Porquê |
|---|---|---|---|
| Melhor amigo | 177,0 cm | 171,7 cm (97 %) | Passa de 13 para 8 cm acima do protagonista |
| Homem jovem | 182,4 cm | 176,9 cm (97 %) | É o mais alto de todos; fica abaixo do homem de meia-idade |
| Protagonista, crianças e restantes | — | Sem mudança | Proporções coerentes |

### 0.8 Limitações

- O som não foi ouvido por mim.
- `PlayerSystems` está em `L_Home_Integration` sem objetivos nem telemóvel: entram com a história, na Fase 2.
- A marca da câmara foi apagada das texturas. O autor do modelo tem de constar nos créditos (`Model_Credits.md`).
- Na aproximação máxima, objetos compridos como a chave podem sair um pouco do ecrã.
- A porta de entrada do 59 ainda é o modelo fixo.

### 0.9 Por aprovar

1. Câmara nova, na mão e no visor.
2. As 11 personagens no mapa e a proposta de alturas.
3. TAA.
4. Correção Nanite.
5. Marca na câmara: manter ou apagar.
6. Roupeiro (corredor ou quarto) e despertador (digital ou analógico).

### 0.10 Fecho da fase 1 (30 de dezembro, noite)

Aprovado por ti: personagens (rostos a melhorar mais tarde), ambiente, altura do protagonista (163,6 cm), alturas do amigo e do homem jovem, material Nanite. Esta secção vale mais do que as anteriores.

| Pedido | O que foi feito |
|---|---|
| Material Nanite | "Used with Nanite" ligado em `M_Apartment_Opaque` e `M_Home_Mirror`. Seis vistas da casa, antes e depois: sem diferença visível (`13_Nanite_Final.jpg`) |
| Alturas | Melhor amigo 171,7 cm e homem jovem 176,9 cm, em `BP_Companion_Friend`, `L_Home_Integration` e `L_Gameplay_Test` |
| Passos | O mesmo pé já não soa duas vezes seguidas. Em 15 percursos de trocas rápidas: 1 repetição em 72 passos antes, 0 em 73 depois. Em trocas muito rápidas pode continuar a haver cerca de 1 s sem som |
| Roupeiro | No quarto, ao lado da cómoda, que andou 58 cm para o lado da porta com o que tem em cima. Troca de roupa a funcionar. Não foi preciso aumentar a casa. Um poster e os postais passaram para a parede da cómoda |
| Espelhos | O protagonista vê-se com o seu rosto nos espelhos do hall, da casa de banho e do quarto dos pais. Só os olhos do jogador deixam de ver a cabeça |
| Pontos da história | `NAR_02`, `NAR_03` e `NAR_09` mudaram com os móveis; `NAR_05_Chore_Dishes` foi retirado. Navegação refeita |

**Como funcionam os espelhos.** `UBRHeadComponent` esconde a cabeça apenas ao dono da vista e usa, só no reflexo, `M_Face_Skin_Mirror` (cópia da pele sem luz a atravessar, que saía vermelha). Três volumes `PP_Mirrors_*` ligam o reflexo com luz completa só nessas divisões. As outras personagens usam a pele normal e podem mostrar manchas vermelhas no reflexo.

**Scripts:** `ue_v11.py` (materiais, jogador, amigo), `ue_v11_casa.py` (mapas), testes `teste_v11*.py`.

### 0.11 Desempenho e testes finais

**Efeito do material Nanite.** Mesmas condições, versões alternadas, 1080p, motor em modo jogo, manhã. Média de várias passagens.

| Local | Antes | Depois | Ganho |
|---|---|---|---|
| Sala | 23,0 ms | 21,6 ms | 1,4 ms |
| Quarto | 19,9 ms | 16,9 ms | 3,0 ms |
| Cozinha | 22,3 ms | 18,7 ms | 3,6 ms |
| Caminho do parque (não usa o material) | 13,6 ms | 13,6 ms | — |

**Jogo empacotado** (`Saved/Teste_Fase1`, refeito a 30/12):

| Local | Mediana | fps |
|---|---|---|
| Sala, manhã / noite | 21,3 / 21,0 ms | 47 / 48 |
| Cozinha | 18,0 ms | 55 |
| Quarto | 16,5 ms | 61 |
| Quarto, virado para o roupeiro | 14,9 ms | 67 |
| Hall, ao espelho | 17,4 ms | 57 |
| Quarto dos pais, ao espelho | 17,3 ms | 58 |
| Caminho do parque, manhã / noite | 12,6 / 13,2 ms | 80 / 76 |

- Estes valores não se comparam com os de 0.5: o PC estava mais lento agora (a rua, que não mudou, passou de 11,3 para cerca de 13,5 ms).
- O reflexo com luz completa custa 3 a 6 ms, só nas três divisões com espelho.
- A sala continua abaixo de 60 fps. O próximo passo são as luzes e sombras interiores.

**Testes.** Mais de 300 verificações, sem falhas por resolver: portas, luzes, gavetas, telemóvel, despertar, câmara e gravações, cápsula, inspeção, tarefas, carta, amigo, escadas, passos, agachar, móveis, roupeiro e amigo a andar da rua ao quarto. No projeto real repeti roupeiro, espelhos, móveis, câmara, amigo e sistemas em casa; o resto correu na cópia com o mesmo conteúdo. O teste das gravações livres até ao limite não chegou ao fim. O som não foi ouvido por mim.

Imagens: `13_Nanite_Final`, `14_Mirrors`, `15_Packaged_Final`, `16_Wardrobe`.

**Limitações:** pequeno grão no reflexo da cortina de renda, no espelho do móvel do hall. Um aviso de material por resolver no tijolo das garagens (`MI_GS_Brick_Silicate_01`), sem efeito visível conhecido. Entre a cama e o roupeiro há 78 cm livres.

**Por decidir:** avaliação da cápsula e da inspeção; TAA.

**Mudança de 30/12/2026, depois deste relatório:** O mapa principal passou a ser `L_Home_Integration` (30/12/2026); `L_Neighborhood` ficou em `Maps/Archive`. Onde o texto abaixo diz "mapa principal", refere-se ao antigo `L_Neighborhood`; o que era preciso integrar lá já existe na casa. Cópia de segurança: `Maps/Archive/L_Home_Integration_Backup_v1`.

**Correção de reflexos (30/12/2026):** as bolas de luz nas janelas à noite e os retângulos nos espelhos eram o brilho direto das lâmpadas no vidro. Corrigido em 17 vidros e espelhos da casa e da escada, só com canais de luz. A cópia de segurança é anterior a esta correção.

## 1. Resumo

- O gameplay V4/V5 passou nos testes automáticos e não tem problemas que bloqueiem. A duplicação de passos foi corrigida.
- Os quatro cenários são acessíveis e o apartamento, o prédio, a mercearia e o escritório estão prontos para avaliares.
- Há quatro presets visuais para comparar. Recomendo o 3 (A+B).
- O jogo empacotado abre e corre nos dois mapas de teste.
- O ponto fraco é o desempenho dentro de casa: 33 a 55 fps a 1080p, contra 68 a 87 fps na rua.
- A correção do material do apartamento **não é urgente pelo aspeto**, ao contrário do que estava registado; é útil pelo desempenho (secção 9).

**Mapa principal (`L_Neighborhood`): não foi alterado nesta fase.** Tudo o que é novo está em mapas e ficheiros de teste.

## 2. Legenda dos estados

| Sigla | Significado |
|---|---|
| **I** | Implementado |
| **TA** | Testado automaticamente (o jogo corre sozinho, carrega nas teclas e lê o resultado) |
| **V** | Verificado visualmente por mim em imagens fixas. **Nada foi verificado de ouvido** |
| **A** | Aprovado pelo criador |
| **MP** | Integrado no mapa principal |
| **P** | Pendente |

## 3. Estado de cada parte

| Parte | I | TA | V | A | MP | Observação |
|---|---|---|---|---|---|---|
| Protagonista V4.2 | ✔ | ✔ | ✔ | ✔ | — | Só no nível de testes |
| Melhor amigo V3 | ✔ | ✔ | ✔ | Provisório | — | Substituir perto do fim do jogo |
| Restantes nove personagens usadas | ✔ | — | ✔ | ✔ (29 dez) | — | O roteiro ainda as dá como não avaliadas |
| Locomoção e animações | ✔ | ✔ | Não nesta fase | P | — | V5 por aprovar |
| Passos sem duplicação | ✔ | ✔ | n/a | P | — | Corrigido nesta fase; falta ouvir |
| Portas, óculo, tarefas, regar, pratos | ✔ | ✔ | Não nesta fase | P | — | V4/V5 por aprovar |
| Câmara de filmar, telemóvel, diálogo | ✔ | ✔ | Não nesta fase | P | — | V4/V5 por aprovar |
| Guardar, fechar e reabrir | ✔ | ✔ | n/a | P | — | Testado em dois arranques separados |
| Apartamento 59 | ✔ | ✔ percurso | ✔ | P | ✔ | |
| Interior do prédio | ✔ | ✔ percurso | ✔ | P | ✔ | |
| Mercearia | ✔ | ✔ percurso | ✔ | P | ✔ | |
| Escritório abandonado | ✔ | ✔ percurso | ✔ | P | ✔ | |
| Quatro períodos do dia (V8) | ✔ | ✔ | ✔ | ✔ | ✔ | |
| Noite e nevoeiro V10 | ✔ | — | ✔ parcial | P | ✔ | Vista em três localizações |
| Presets visuais (tecla F7) | ✔ | ✔ | ✔ | P | — | Só no mapa de integração |
| Mapa de integração narrativa | ✔ | ✔ | ✔ | P | — | `L_Home_Integration` |

## 4. Trabalho feito

- **Passos.** O mesmo pé deixou de soar duas vezes seguidas quando se muda de direção de repente (`BRChapter.cpp/.h`).
- **Presets visuais.** Quatro presets e um ator que os aplica (`BP_LookDirector`, `BRLook.cpp/.h`).
- **Cópia segura do mapa.** `Maps/Chapter1/L_Home_Integration`, com 12 pontos marcados para a narrativa.
- **Prova da correção Nanite.** Cópias de teste em `Dev/Tests/NaniteFix`. O material base não foi tocado.
- **Medição em versão empacotada.** `BRDevTour.cpp` percorre pontos, mede e fotografa. Não existe na versão final do jogo.

Não foi feita cópia de segurança local, a teu pedido. Confirmei que o commit `713ae96` está no GitHub. **O trabalho de 29 de dezembro ainda não tem commit.**

## 5. Gameplay

### Passos: antes e depois, no mesmo percurso de trocas rápidas

| | Código antigo | Código novo |
|---|---|---|
| Passos ouvidos | 123 | 122 |
| Mesmo pé repetido | 2 (0,37 s e 0,40 s) | 1 (0,48 s) |
| Teste de ritmo | 15 certos, 3 falhas | 17 certos, 1 falha (3 vezes seguidas) |

A falha que resta é um contacto sem som no arranque da diagonal para trás. Em trocas muito rápidas pode haver cerca de 1 s sem passos; isso já acontecia com o código antigo.

### Regressão em `L_Gameplay_Test`

| Grupos | Resultado |
|---|---|
| Roupa, conversa, portas, luzes, gavetas, móveis, degraus | 76 certos, 0 falhas |
| Inspeção, telemóvel, atividades, eventos, amigo, despertar, agachar | 141 certos, 2 falhas; repetidos com imagem: 24 certos, 0 falhas |
| Cabeças, cápsula do tempo, bola, passos, escadas, câmara de filmar | 104 certos, 1 falha; passou quando repetido |
| Correr, comer, pratos, regar | 34 certos, 0 falhas |
| Agachar, deslizar, escadas e passos com o código final | 37 certos, 0 falhas |
| Painel, andar de lado, ecrãs, escuro, pernas | 17 certos, 0 falhas |
| Guardar, fechar e reabrir o jogo | 10 certos, 0 falhas |

As três falhas que passaram na repetição surgiram com vários testes ao mesmo tempo: esses testes contam imagens, não segundos. Não foi encontrado nenhum problema que bloqueie.

## 6. Personagens

Alturas medidas no topo do cabelo (imagem `Images/Chapter1_Phase01/02_Heights.jpg`):

| Personagem | cm | Personagem | cm |
|---|---|---|---|
| **Protagonista (no jogo)** | **163,6** | Homem de meia-idade | 179,2 |
| Melhor amigo | 177,0 | Mulher de meia-idade | 164,6 |
| Criança de 6 anos | 118,4 | Senhora da mercearia | 159,0 |
| Rapaz A, 12 anos | 152,9 | Homem idoso | 169,6 |
| Rapaz B, 12 anos | 153,5 | Mulher jovem | 168,4 |
| Homem jovem | 182,4 | | |

- **Altura do protagonista.** O modelo tem 172,2 cm e o jogo usa-o a 95 %. Fica 13 cm abaixo do melhor amigo e só 10 cm acima dos rapazes de 12 anos, o que é pouco para 16 ou 17 anos. Sugiro 97,5 % (cerca de 168 cm). Isso obriga a rever a câmara, a cápsula e as mãos, por isso convém decidir antes da Fase 2.
- **LODs.** Todas as cabeças e corpos têm quatro níveis.
- **Suavização de imagem** (`03_AntiAliasing.jpg`). O projeto está sem suavização, e isso nota-se no cabelo e no grão das sombras.

| Método | Aspeto | Custo a 1080p |
|---|---|---|
| Nenhum (atual) | Cabelo serrilhado, grão nas sombras | — |
| FXAA | Pouca melhoria; o grão fica | Não medido |
| TAA | Cabelo limpo, sem grão | 0 a 0,4 ms |
| TSR | O mais nítido | 1,2 a 3,6 ms |

Recomendo TAA por agora: quase não custa. Não alterei a configuração. Não vi rasto nas imagens tiradas logo após rodar a câmara, mas isso tem de ser visto em movimento por ti.

## 7. Cenários

Percurso testado com a cápsula do jogador (25 × 82 cm, degrau de 28 cm):

| Local | Resultado |
|---|---|
| Apartamento 59 | 34,4 m² livres; todas as divisões e a varanda acessíveis. O ponto livre mais próximo do frigorífico fica a 86 cm e o das plantas da janela a 70 cm |
| Prédio | Da rua ao 7.º andar e à porta do 59 sem bloqueios |
| Mercearia | Balcão, zona fria e caixa acessíveis; sem buracos |
| Escritório | Rés do chão, 1.º, 2.º andar e telhado acessíveis. O limite do telhado está protegido; a única queda alta é o vão das escadas interiores, visto do telhado |

- **Interruptores e luz do dia:** sem conflito. As luzes de casa obedecem ao interruptor nos quatro períodos.
- **Porta de entrada:** no mapa principal ainda é um modelo fixo. Tem de ser trocada pela porta interativa.
- **Navegação:** o mapa principal não tem NavMesh. Sem isso o melhor amigo não anda.

## 8. Direção visual

Mapa `L_Home_Integration`, tecla **F7** para mudar (`01_Looks.jpg`: colunas sem preset, 1, 2, 3 e 4; linhas manhã, um período mais tarde e noite, no exterior, e manhã e noite no quarto).

| Preset | Leitura |
|---|---|
| 1. A — Cinematic Realism | Mais contraste; escurece demasiado as sombras à noite |
| 2. B — Nostalgic Memory | Mais suave e lavado; levanta os pretos à noite |
| **3. A+B — Cinematic Nostalgia** | **Recomendado**: mantém a noite quente e o detalhe |
| 4. A+B — Soft | O mesmo, mais discreto |

A tecla avança um preset por pressão, confirmado por teste automático; esta proteção contra saltos foi compilada depois do pacote da secção 10. Todos são subtis e nenhum muda os quatro períodos do dia. O custo medido fica dentro da variação normal (até 0,6 ms). Nenhum foi aplicado ao mapa principal.

## 9. Material do apartamento (à espera de autorização)

**O que se passa.** 13 materiais do apartamento (mais de 1000 peças) e o espelho são usados em modelos Nanite sem terem essa opção ligada no material base. O motor avisa que usará o material cinzento por defeito.

**O que verifiquei.** No jogo empacotado esse cinzento **não aparece**: sala, cozinha, quarto, entrada, casacos, sofá e espelho têm o aspeto certo (`06_Packaged.jpg`). O aviso anterior, de que estas peças ficavam cinzentas fora do editor, não se confirmou nesta versão.

**O que se ganha.** Alternei as duas versões na mesma sessão, a 1080p, duas vezes por divisão:

| Divisão | Sem correção | Com correção | Ganho |
|---|---|---|---|
| Sala | 25,0 e 26,1 ms | 24,4 e 23,6 ms | cerca de 1,5 ms |
| Cozinha | 23,4 e 23,9 ms | 21,1 e 21,1 ms | cerca de 2,5 ms |
| Quarto | 20,6 e 21,0 ms | 19,2 e 18,6 ms | cerca de 1,9 ms |

Continuo a recomendar a correção, mas como melhoria de desempenho e não como defeito que bloqueia a Fase 2.

**Correção proposta:** ligar "Used with Nanite" em `M_Apartment_Opaque` e `M_Home_Mirror`, e "Used with Instanced Static Meshes" em `MI_Env_LampGlow_Entrance`, `MI_GS_Brick_Silicate_01` e `MI_Ground_Sand_01` (ou nos respetivos materiais base). Não muda texturas nem cores: comparei sala, cozinha e quarto com as cópias corrigidas e não vi diferença (`05_Nanite.jpg`).

## 10. Desempenho

1920 × 1080, sem limite de imagens. Valores: mediana em ms e fps.

| Local | Manhã, motor em modo jogo | Noite, motor em modo jogo | Manhã, empacotado | Noite, empacotado |
|---|---|---|---|---|
| Entrada do prédio | 11,6 (86) | 13,8 (72) | — | — |
| Caminho do parque | 11,9 (84) | 13,8 (72) | 13,6 (73) | 14,8 (68) |
| Rua | 11,5 (87) | 14,1 (71) | — | — |
| Garagens | — | — | — | 14,4 (69) |
| Mercearia | 13,7 (73) | 14,8 (68) | 14,0 (71) | — |
| Escritório | — | 14,8 (68) | — | — |
| Patamar | — | 18,6 (54) | 20,8 (48) | — |
| Quarto | 18,2 (55) | 22,8 (44) | 22,7 (44) | — |
| Cozinha | — | — | 26,6 (38) | — |
| Sala | 22,2 (45) | 27,9 (36) | 27,8 (36) | 30,2 (33) |

**Limite destas medições:** o PC tinha outros programas abertos, com cerca de 3,7 GB de memória gráfica ocupada. Durante a medição do jogo empacotado estava também um jogo a correr, por isso esses valores são pessimistas e não servem para comparar com os outros. Convém repetir com o PC livre.

**Versão empacotada:** `Saved/Teste_Fase1` (2,5 GB, Development), com `L_Home_Integration` e `L_Gameplay_Test`. Abriu e fechou sem erros fatais nos dois mapas. Percorri pontos de câmara; não repeti nela os testes de gameplay. A primeira visita a cada zona pode ter soluços, porque os shaders ainda não são preparados com antecedência.

## 11. Pontos para a narrativa em `L_Home_Integration`

Alvos com a etiqueta `NarrativeSpot`, pasta `Narrative/Chapter1_Morning`. Não têm lógica nenhuma.

| Ponto | Local | Atenção |
|---|---|---|
| WakeUp | Cama do protagonista | |
| AlarmClock | Cómoda do quarto | **Não há despertador no quarto.** O GDD diz analógico, o roteiro e o modelo feito são digitais |
| Phone | Cómoda do quarto | |
| Breakfast, Dishes, LivingRoom, Plants | Cozinha e sala | |
| FridgeNote | Frigorífico | |
| Wardrobe | Roupeiro do corredor | **O quarto não tem roupeiro.** A decidir |
| Camcorder | Secretária | Está lá uma máquina digital pequena, não a câmara de filmar |
| FrontDoor | Porta do 59 | Substituir a porta fixa |
| FriendArrival | Patamar | Precisa de NavMesh |

As caixas da mudança existem no mapa, escondidas (`State_MovingBoxes`).

## 12. Problemas em aberto

1. Desempenho dentro de casa abaixo de 60 fps. A correção Nanite recupera uma parte; o resto deve vir das luzes e sombras interiores, ainda por analisar.
2. O interior da sala é a zona mais pesada (secção 10).
3. O mapa principal não tem NavMesh nem os sistemas do jogador.
4. O GDD v0.7 diz que as personagens não têm rosto; as aprovadas têm. O GDD deve ser atualizado.
5. O roteiro ainda dá os rostos como por escolher; foram escolhidos a 29 de dezembro.
6. `ue_assets.py` e `ue_nivel.py` ainda usam as cabeças antigas. Depois de regenerar o nível de testes é preciso correr `ue_integra.py`.
7. Alguns vidros e filmes do apartamento usam material translúcido em malhas Nanite, o que gera avisos.

**Não verificado:** som (nenhum foi ouvido), jogo com comando, outras placas gráficas, sessões longas, e a noite V10 em todas as ruas.

## 13. O que precisa da tua decisão

1. Autorizar a correção do material (secção 9).
2. Escolher o preset visual (sugiro o 3).
3. Altura do protagonista: 163,6 cm ou cerca de 168 cm.
4. Suavização: TAA, TSR ou nenhuma.
5. Aprovar gameplay V4/V5.
6. Aprovar apartamento 59, prédio, mercearia, escritório e noite V10.
7. Roupeiro: usar o do corredor ou acrescentar um no quarto.
8. Despertador: digital (já feito) ou analógico (GDD).

## 14. O que falta entregares

- Sons finais dos oito que estão em silêncio: Breath In, Breath Out, Cam Away, Cam REC, Cam LCD, Cam Button, Cam Take, Dig.
- Modelos do pão, com e sem manteiga.
- Vozes finais.
- Fotografias para as molduras (`Photo_Replacement_Guide.md`).

Nada disto bloqueia a Fase 2.

## 15. Preparação para a Fase 2

**Pronto para começar a Fase 2 no mapa `L_Home_Integration`**, quando autorizares. Antes de integrar no mapa principal falta:

- as decisões 7 e 8, que mexem diretamente na sequência da manhã;
- trocar a porta fixa do 59 pela interativa.

As decisões 1, 2 e 4 podem ser tomadas durante a Fase 2 sem refazer trabalho.
