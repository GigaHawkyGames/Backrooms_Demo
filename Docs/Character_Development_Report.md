# V3: seis cabeças refeitas e três com cabelo novo

29 de dezembro de 2026 · nível `/Game/Backrooms/Maps/Characters/L_Character_Test_V3` · **aprovada a 29 de dezembro de 2026** · elenco integrado no jogo a 29 de dezembro de 2026.

As versões anteriores continuam todas lá. A V3 está ao lado delas, cada personagem uma vez por versão, sem animações.

![As três versões lado a lado](Images/Character_V3/02_Side_by_Side.jpg)

![De perto: frente, três quartos e costas](Images/Character_V3/01_Closeups.jpg)

## O que mudou

| Personagem | O que fiz |
|---|---|
| Protagonista | Nada. É a V4.2 aprovada. |
| Homem idoso | Nada. Estão lá a anterior e a V4.2. |
| Rapaz de 12 anos, homem jovem, homem de meia-idade | Cabeça e cara da versão anterior (a da esquerda), com cabelo novo. No rapaz tirei também restos de franja pintados na testa. |
| Melhor amigo, criança de 6 anos, menina de 9, mulher jovem, mulher de meia-idade, senhora idosa | Pele, olhos e cabelo refeitos a partir das tuas folhas. |

O cabelo segue a tua dica: uma forma única com a textura da folha por cima, alguns relevos e a borda assente na pele.

## Elenco escolhido

Nível `/Game/Backrooms/Maps/Characters/L_Character_Cast`. A menina de 9 anos não entra no jogo; os ficheiros ficam guardados.

| Personagem | Versão |
|---|---|
| Protagonista | V4.2 |
| Melhor amigo | V3, provisório |
| Criança de 6 anos, homem jovem, mulher jovem, homem e mulher de meia-idade, senhora idosa | V3 |
| Rapaz A, casaco azul e verde | V3 |
| Rapaz B, casaco vermelho e creme | V4.2, corpo `SK_NPC_09_Child12_B` |
| Homem idoso | Anterior |

![Os dois rapazes](Images/Character_V3/03_Two_Boys.jpg)

### No jogo

![Elenco no nível de teste](Images/Character_V3/04_In_Game.jpg)

- Trocadas as cabeças em `BP_Companion_Friend`, `BP_TestPlayer` e `L_Gameplay_Test`. Corpos, animações e código não mudaram.
- Testes no jogo: cabeças, escadas, conversa com o amigo, telemóvel e despertar. 53 verificações, nenhuma falha.
- O Rapaz B ocupa o lugar da menina na zona 12. O objeto continua a chamar-se `Show_NPC_08_Child09`, porque os testes do gameplay o procuram por esse nome.
- Cópias dos ficheiros de antes: `D:/_Blender&Assets/Blender/Characters/Faces/V3/Backup_Before_Integration_2026-12-29`.
- Se o nível voltar a ser gerado com `ue_assets.py` ou `ue_nivel.py`, as cabeças antigas regressam. Para repor as novas, correr `Faces/V3/Scripts/f8/ue_integra.py`.

## Por fazer no final do jogo

- [ ] **Trocar o modelo do melhor amigo.** A V3 fica em uso só por enquanto.

## Dados

| | Seis refeitas | Três com cabelo novo |
|---|---|---|
| Vértices no jogo (LOD0) | 7 600 a 8 000 | cerca de 13 200 |
| Níveis de detalhe | 4 | 4 |
| Expressões | 52 | 52 |

## Limitações

- As três cabeças antigas continuam mais pesadas do que as outras, porque mantive a geometria de que gostaste.
- O rabo de cavalo e o carrapito são rígidos.
- De muito perto, as pálpebras fechadas da menina e da mulher jovem ficam um pouco irregulares.
- Em corrida, numa das fases, o rapaz mostra um pequeno quadrado escuro no pescoço, junto à gola. Não é do cabelo; parece vir da junção do pescoço com o corpo, que é igual à da cabeça anterior.
- No homem de meia-idade há uma pequena folga escura numa têmpora e uns pontos claros atrás, no cimo da cabeça.
- O piscar foi visto no Blender, só nas seis refeitas. A troca entre níveis de detalhe não foi avaliada a olho.

## Onde está

- Unreal: `Content/Backrooms/Characters/Faces/V3`
- Blender, texturas e scripts: `D:/_Blender&Assets/Blender/Characters/Faces/V3`

# As outras dez personagens no estilo V4.2

29 de dezembro de 2026 · nível `/Game/Backrooms/Maps/Characters/L_Character_Test_V4_2_All` · **aguarda a tua aprovação** · melhor amigo e nove NPC.

Só mudam a cara, a cabeça e o cabelo. Corpos, roupa e esqueletos são os aprovados. Nada foi integrado no jogo.

## Como avaliar

Abre `Content/Backrooms/Maps/Characters/L_Character_Test_V4_2_All` e carrega em Play. Voas com `W A S D`, `E` e `Q`. Na sala "antes/depois", "antes" é o rosto anterior e "depois" é o novo. As salas seguintes têm luz quente, expressões a tocar e o exterior nublado, com alguns a andar e a correr.

As tuas folhas ao lado do jogo:

![Folhas e jogo](Images/Character_V4_2_All/01_Reference_vs_Game.jpg)

Rosto anterior em cima, novo em baixo:

![Antes e depois](Images/Character_V4_2_All/02_Before_After.jpg)

Três quartos, perfil, costas, nublado e noite:

![Ângulos e luzes](Images/Character_V4_2_All/03_Angles_Lighting.jpg)

Olhos fechados, boca aberta, sorriso leve, preocupação e surpresa:

![Expressões](Images/Character_V4_2_All/04_Expressions.jpg)

Corpo inteiro, antes e depois:

![Corpos](Images/Character_V4_2_All/05_Bodies.jpg)

## Triângulos

Cabeça, com olhos, boca e pestanas: cerca de 8.4k / 3.8k / 1.5k / 0.7k do LOD0 ao LOD3. Cabelo:

| Personagem | LOD0 | LOD1 | LOD2 | LOD3 |
|---|---|---|---|---|
| Melhor amigo | 5831 | 3835 | 1626 | 607 |
| Criança (6 anos) | 5020 | 3524 | 1237 | 663 |
| Menina (9 anos) | 4295 | 2420 | 1218 | 700 |
| Rapaz (12 anos) | 4879 | 3487 | 1222 | 656 |
| Homem jovem | 4864 | 3488 | 1222 | 654 |
| Mulher jovem | 5112 | 2849 | 1641 | 794 |
| Homem de meia-idade | 3816 | 3200 | 1126 | 608 |
| Mulher de meia-idade | 3500 | 2220 | 989 | 488 |
| Senhora idosa | 3462 | 2114 | 1088 | 570 |
| Homem idoso | 3814 | 2464 | 839 | 437 |

Cada uma tem três texturas de pele a 2K, uma de cabelo a 1K e 52 expressões (22 no LOD2, nenhuma no LOD3).

## Testes em jogo

| Teste | Resultado |
|---|---|
| Importação das dez, 4 LOD cada | Sem falhas nem materiais em falta |
| De perto: frente, três quartos, perfil e costas | Vistas as dez |
| Luz neutra, noite e nublado | Vistas as dez |
| Cinco expressões | Vistas em seis no jogo; as dez foram vistas no Blender com quatro expressões |
| Cabeça a seguir o corpo, com expressão por `SetMorphTarget` | Funciona nas dez |
| A correr, pescoço dos dois lados, duas fases da passada | Sem falhas nas dez |
| Fluidez a 1920×1080, onze cabeças visíveis | Sem cabeças 7,9 ms; anteriores 8,3 ms; V4.2 8,2 ms |

A fluidez, os LOD e a cabeça seguidora foram vistos antes do último ajuste, que só deu mais folga ao pescoço. Os LOD2 e LOD3 dos quatro cabelos compridos foram refeitos depois do teste em jogo e revistos no Blender.

## Limitações

- O cabelo passa os 4k triângulos indicados em seis das dez, e as cabeças passam ligeiramente os 8k.
- Na senhora idosa, de muito perto, as madeixas ainda parecem riscadas. É o cabelo mais fraco do conjunto.
- O cabelo não tem movimento próprio.
- A suavização do projeto continua desligada (`r.AntiAliasingMethod=0`), por isso as pontas do cabelo mostram serrilhado.
- O risco na base do pescoço da senhora idosa já se via com o rosto anterior.

## Onde está

`Content/Backrooms/Characters/Faces/V4_2/` e `D:\_Blender&Assets\Blender\Characters\Faces\V4_2\` (`Game`, `Textures`, scripts em `WIP_OtherTen`). Nada foi enviado para o Git.

---

# V4.2 do protagonista: cara da V4, cabelo e sobrancelhas novos

28 de dezembro de 2026 · nível `/Game/Backrooms/Maps/Characters/L_Character_Test_V4_2` · **aprovada a 28 de dezembro de 2026** · só o protagonista.

A V4.1 foi recusada porque mudava demasiado a cara: clareava as sombras à volta dos olhos e do nariz e trocava as pestanas. A V4.2 parte dos ficheiros originais da V4.

## Como avaliar

Abre `Content/Backrooms/Maps/Characters/L_Character_Test_V4_2` e carrega em Play. Voas com `W A S D`, `E` e `Q`. Na sala inicial estão a V4 e a V4.2 lado a lado. É uma cópia do nível de teste, porque o original estava aberto no editor; o original ainda mostra a V4.1.

Em cima a V4, em baixo a V4.2:

![V4 e V4.2](Images/Character_V4_2/01_V4_vs_V4_2.jpg)

De perto:

![De perto](Images/Character_V4_2/02_Close_Up.jpg)

Interior, noite e nublado:

![Luzes](Images/Character_V4_2/03_Lighting.jpg)

Olhos fechados, boca aberta, sorriso leve, preocupação e surpresa:

![Expressões](Images/Character_V4_2/04_Expressions.jpg)

## O que é da V4 e o que é novo

| Parte | Estado |
|---|---|
| Forma do rosto, pele, sombras, boca, dentes, pestanas | Da V4. Só 0,9% da textura da pele mudou, na zona das sobrancelhas |
| Cabelo | Novo: falhas preenchidas nas têmporas, patilhas, orelhas e nuca, com pontas em fios |
| Sobrancelhas | Novas, pintadas pelo a pelo; não esticam ao fechar os olhos |
| Pálpebras | Ajuste pequeno, para a íris não passar por cima da pele e não se ver o vazio de lado |

## Triângulos e desempenho

| | LOD0 | LOD1 | LOD2 | LOD3 |
|---|---|---|---|---|
| Cabeça, olhos, boca e pestanas | 8.3k | 3.8k | 1.5k | 0.7k |
| Cabelo | 4.8k | 3.4k | 1.2k | 0.6k |
| Expressões | 52 | 52 | 22 | 0 |

Medido em jogo a 1920×1080, com quatro cabeças visíveis e tudo o resto escondido (mediana de três medições): sem cabeças 6,9 ms, V4 7,7 ms, V4.2 8,0 ms. As medições variam cerca de 1 ms entre si, com outro editor aberto.

## Testes feitos

Importação, 4 LOD e 52 expressões sem falhas. Vistos em jogo: frente, 45°, perfis, nuca e olhos de perto; interior, noite e nublado; cinco expressões; a andar; LOD0 a LOD3 forçados.

## Limitações

- O cabelo (4.8k) passa os 4k triângulos indicados e a cabeça passa ligeiramente os 8k.
- A suavização do projeto está desligada (`r.AntiAliasingMethod=0`): as pestanas e as pontas do cabelo mostram serrilhado de perto. É uma definição partilhada e não lhe toquei.
- Com a boca aberta veem-se sobretudo os dentes de baixo. O cabelo não tem movimento próprio.

## Onde está

`Content/Backrooms/Characters/Faces/V4_2/` e `D:\_Blender&Assets\Blender\Characters\Faces\V4_2\`. Nada foi integrado no jogo nem enviado para o Git.

---

# V4 do protagonista: estilo alternativo da cabeça

28 de dezembro de 2026 · nível `/Game/Backrooms/Maps/Characters/L_Character_Test` · **aguarda a tua aprovação** · só o protagonista foi alterado; o melhor amigo e os NPCs estão como estavam.

> A V4.2 (acima) mantém esta cara. As imagens abaixo são da primeira entrega.

## Comparação

Em cima a versão anterior, em baixo a V4 (frente, 45°, perfil):

![Versão anterior e V4](Images/Character_V4/01_Before_After.jpg)

Costas, corpo inteiro e a andar:

![Costas, corpo e a andar](Images/Character_V4/02_Back_Body_Walk.jpg)

Interior, noite e exterior nublado:

![Luzes](Images/Character_V4/03_Lighting.jpg)

Olhos fechados, boca aberta, sorriso leve, preocupação e surpresa:

![Expressões](Images/Character_V4/04_Expressions.jpg)

## O que mudou

- **Maxilar:** a causa do queixo projetado era a passagem entre a cabeça nova e o corpo, que arrastava também o queixo e o maxilar para a forma antiga. Agora essa passagem só afeta o pescoço, e o rosto segue a tua referência de frente e de perfil.
- **Olhos:** globos separados, íris castanha proporcional e pálpebras ajustadas ao globo. Corrigi também um defeito em que o olho furava a pálpebra a meio do pestanejar.
- **Pele:** textura 2K feita a partir das tuas duas referências, com olheiras leves, sardas discretas e tom irregular.
- **Cabelo:** malha opaca com fios pintados, sem tiras transparentes. Franja irregular, risca e nuca como na referência.
- **Boca:** dentes de cima e de baixo e língua simples; os dentes têm textura própria, mais clara.
- **Mantido:** corpo, roupa, esqueleto, animações e as 52 expressões.

## Triângulos e desempenho

| | LOD0 | LOD1 | LOD2 | LOD3 |
|---|---|---|---|---|
| Versão anterior, cabeça e cabelo | 84.1k | 27.1k | 6.1k | 2.0k |
| V4, cabeça | 8.2k | 3.7k | 1.4k | 0.7k |
| V4, cabelo | 3.3k | 1.9k | 0.6k | 0.4k |
| V4, expressões | 52 | 52 | 22 | 0 |

Medido em jogo a 1920×1080, com quatro cabeças iguais visíveis e tudo o resto escondido (três medições de cada):

| | Tempo por imagem |
|---|---|
| Sem cabeças | 7,0 ms |
| Quatro da versão anterior | 8,0 ms |
| Quatro da V4 | 7,6 ms |

A V4 custa cerca de 0,15 ms por cabeça; a anterior, cerca de 0,26 ms. Pele e cabelo da V4 ocupam 9,3 MB de memória de texturas de perto e menos à distância. A pasta tem 12 MB em disco.

## Testes feitos

| Teste | Resultado |
|---|---|
| Importação, 4 LOD, 52 expressões | Sem falhas nem materiais em falta |
| Frente, 45°, perfil e costas; interior, noite e nublado | Vistos no jogo |
| Pestanejar, boca aberta, sorriso leve, preocupação, surpresa | Vistos no jogo |
| Andar e correr | Cabeça e corpo juntos, pescoço sem falhas |
| Cabeça presa ao corpo, com expressão por `SetMorphTarget` | Funciona |
| LOD0 a LOD3 forçados | Sem buracos nem manchas |

## Limitações

- O LOD0 da cabeça fica 156 triângulos acima do teto indicado de 8k, por causa dos olhos e dos dentes.
- O projeto tem a suavização desligada (`r.AntiAliasingMethod=0`), por isso as pestanas e as pontas do cabelo mostram serrilhado de perto. É uma definição partilhada e não lhe toquei.
- O cabelo não tem movimento próprio: acompanha a cabeça.
- O LOD3 deforma um pouco os olhos se for visto de perto. Só entra quando a personagem está muito longe.
- De lado, por entre algumas pontas do cabelo, ainda passam pequenos pontos do fundo.
- Na boca aberta veem-se sobretudo os dentes de baixo.

## Onde está

| O quê | Onde |
|---|---|
| Malha, materiais e texturas | `Content/Backrooms/Characters/Faces/V4/` |
| Nível | `Content/Backrooms/Maps/Characters/L_Character_Test` |
| Blender, FBX, texturas, scripts, referências | `D:\_Blender&Assets\Blender\Characters\Faces\V4\` |

Nada foi integrado no jogo nem enviado para o Git.

---

# Relatório das personagens: rostos, cabelos e expressões

27 de dezembro de 2026 · Unreal Engine 5.8 · nível `/Game/Backrooms/Maps/Characters/L_Character_Test` · aguarda a tua aprovação · nada foi integrado no jogo nem enviado para o Git.

## 1. Resumo

As 11 personagens que já existiam têm agora rosto, olhos, dentes, cabelo e 52 expressões. Os corpos, as roupas, o esqueleto e as animações são os que já tinhas aprovado: só a cabeça é nova, numa peça separada.

Sem fotografias, a teu pedido: o antes/depois vê-se na primeira sala do nível.

## 2. Como avaliar

1. Abre `Content/Backrooms/Maps/Characters/L_Character_Test` e carrega em Play.
2. Voa com `W A S D` e o rato. `E` sobe, `Q` desce. Podes encostar a câmara a cada rosto.
3. Percorre as cinco zonas:

| Zona | O que ver |
|---|---|
| 1. Antes / depois | As 11, com a cabeça lisa antiga ao lado da nova, luz neutra |
| 2. Noite quente | Pele e olhos com luz de candeeiro |
| 3. Expressões em sequência | As 11 passam por 18 expressões, 3 s cada |
| 4. Expressões paradas | Protagonista, melhor amigo e senhora idosa, 9 expressões cada |
| 5. Exterior nublado | As 11 de pé, à volta das quais podes andar, e 6 a caminhar ou a correr |

Diz-me o número da personagem e o que mudarias.

## 3. Personagens e triângulos

Rosto e cabelo juntos, por nível de detalhe (LOD). O corpo não está incluído.

| N.º | Personagem | Malha nova | LOD0 | LOD1 | LOD2 | LOD3 |
|---|---|---|---|---|---|---|
| 01 | Protagonista, 16–17 | `SK_Face_MainCharacter` | 84.1k | 27.1k | 6.1k | 2.0k |
| 02 | Melhor amigo | `SK_Face_BestFriend` | 90.2k | 28.0k | 6.1k | 2.0k |
| 03 | Criança, 6–8 | `SK_Face_NPC_07_Child06` | 43.8k | 20.3k | 3.9k | 1.3k |
| 04 | Menina, 8–10 | `SK_Face_NPC_08_Child09` | 51.2k | 23.8k | 4.8k | 1.7k |
| 05 | Rapaz, 11–13 | `SK_Face_NPC_09_Child12` | 45.7k | 21.0k | 3.5k | 1.2k |
| 06 | Homem jovem, 25–30 | `SK_Face_NPC_06_YoungMan` | 44.9k | 20.7k | 4.0k | 1.3k |
| 07 | Mulher jovem, 25–35 | `SK_Face_NPC_03_YoungWoman` | 50.8k | 23.6k | 4.5k | 1.7k |
| 08 | Homem, 40–50 | `SK_Face_NPC_02_MiddleAgedMan` | 44.9k | 20.7k | 4.0k | 1.3k |
| 09 | Mulher, 45–55 | `SK_Face_NPC_05_MiddleAgedWoman` | 48.0k | 21.7k | 3.9k | 1.3k |
| 10 | Senhora idosa, 65–75 | `SK_Face_NPC_01_Shopkeeper` | 97.3k | 29.4k | 6.3k | 2.1k |
| 11 | Homem idoso, 65–80 | `SK_Face_NPC_04_ElderlyMan` | 38.7k | 18.8k | 3.2k | 1.1k |

O protagonista, o melhor amigo e a senhora idosa têm mais detalhe do que os restantes.

## 4. O que foi feito

- **Rostos:** 11 anatomias diferentes, com assimetria, idade, poros, rugas e sobrancelhas próprias.
- **Olhos:** globos separados com íris, pálpebras e pestanas. **Boca:** dentes, gengivas e língua.
- **Cabelo:** tiras com transparência que nascem no couro cabeludo. A pele por baixo está pintada na cor do cabelo, para não haver falhas claras.
- **Expressões:** as 52 da norma ARKit. A demonstração mostra neutra, sorriso subtil, sorriso aberto, tristeza, preocupação, confusão, surpresa, medo, piscar, sobrancelhas, boca, olhar e cinco posições de fala. Não há animação de diálogo.

## 5. Onde está

| O quê | Onde |
|---|---|
| Malhas, materiais, texturas, animações | `Content/Backrooms/Characters/Faces/` |
| Materiais e câmara do nível de teste | `Content/Backrooms/Dev/Tests/CharacterFaces/` |
| Nível | `Content/Backrooms/Maps/Characters/L_Character_Test` |
| Blender, FBX, texturas, scripts | `D:\_Blender&Assets\Blender\Characters\Faces\` |

## 6. Dados técnicos

- **Materiais:** 5 por cabeça (pele, cabelo, olho, pestanas, dentes). Pestanas e dentes são partilhados.
- **Texturas:** pele a 2048, três por personagem. A pasta ocupa 287 MB em disco.
- **Expressões por LOD:** 52 no LOD0; no LOD1, 52 nas três principais e 25 nas outras; 22 no LOD2; nenhuma no LOD3.
- **Esqueleto:** as cabeças usam `SKEL_Character_Face`, uma cópia compatível do teu esqueleto com 53 ossos. O original não foi alterado e as animações do corpo funcionam sem conversão.
- **Cabelo:** usa `M_Face_Hair`, uma cópia do teu `M_Character_Hair`, porque o original não aceita expressões.

## 7. Testes

Feitos no jogo a correr, em `L_Character_Test`:

| Teste | Resultado |
|---|---|
| Importação das 11 cabeças, 4 LOD cada | Sem falhas nem materiais em falta |
| Expressões a tocar no protagonista, melhor amigo e senhora idosa | Funcionam e leem-se bem |
| Cabeça presa ao corpo, com expressão por `SetMorphTarget` | Funciona (testado na senhora idosa) |
| Animação de respirar, 11 personagens | Pescoço sem falhas de frente, de perfil e de costas |
| Andar e correr (protagonista, melhor amigo, senhora idosa, rapaz) | Cabeça e corpo juntos |
| Luz neutra, quente e nublada | Vistas as 11 de perto |
| Câmara: `W`, `S`, `D` e passagem livre na primeira porta | Funciona |
| Fluidez a 1920×1080 | 39 a 52 imagens por segundo, conforme a sala |

A sala mais pesada tem 27 personagens. Os valores foram medidos com o PC também ocupado pelo outro agente.

## 8. Limitações

- **Suavização desligada:** o projeto tem `r.AntiAliasingMethod=0`, por isso as pontas do cabelo e as pestanas mostram serrilhado. Ligar o TSR melhorava bastante, mas é uma definição partilhada com o outro agente e não lhe toquei.
- O cabelo é feito de tiras, não de fios. De muito perto, sobretudo na senhora idosa, ainda se notam madeixas.
- Não medi a memória da placa gráfica nem a passagem entre níveis de detalhe em movimento.
- Uma pequena mancha rosa na camisa da senhora idosa já vinha da textura aprovada e ficou como estava.

## 9. Depois da aprovação

A integração consiste em trocar a cabeça lisa pela nova em cada personagem, mantendo o corpo. O teste do ponto 7 confirma que uma cabeça presa ao corpo mexe a cara com `SetMorphTarget`. Essa troca mexe em ficheiros que o agente de gameplay usa, por isso só a faço com o teu sim.
