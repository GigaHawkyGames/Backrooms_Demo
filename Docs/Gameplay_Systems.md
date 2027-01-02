# Sistemas de gameplay: guia curto

> **30 de dezembro de 2026 (V6).** Loiça, maçã e gravação em disco desligadas; câmara de filmar nova; escolha da cápsula dentro da própria vista; corpo escondido durante a inspeção; visual automático por local e hora. Estado e controlos na secção 0 de `Chapter1_Phase01_Report.md`. Onde este guia disser outra coisa, vale o relatório.

Nível de testes: `/Game/Backrooms/Maps/Chapter1/L_Gameplay_Test`. Estado, testes e limitações: [Gameplay_Development_Report.md](Gameplay_Development_Report.md).

## Controlos

| Tecla | Ação |
|---|---|
| WASD, rato, Shift, Espaço, C | Como já estavam (andar, olhar, correr, saltar, mudar de câmara) |
| Ctrl (manter) | Agachar e andar agachado |
| E | Usar, escolher, confirmar |
| F | Segunda ação (bater à porta, abrir ou virar o objeto) |
| Q | Voltar, sair, parar uma tarefa a meio |
| P | Telemóvel |
| Botão direito | Câmara de filmar: levantar até aos olhos, ou baixar |
| R | Gravações da câmara: abrir ou fechar o menu |
| Botão esquerdo / roda | Com ela nos olhos: gravar / zoom |
| F / V | Com ela nos olhos: visão noturna / microfone direcional |
| Q / E (manter) | Com ela nos olhos: inclinar para a esquerda / direita |
| J | Objetivos |
| M | Mapa, depois de o apanhares na cápsula |
| F6 | Painel de depuração (só com `Debug Panel` ligado) |

## Como funciona

- **Estado da história:** `UBRNarrativeSubsystem` guarda números com nome (*flags*) e lança eventos com nome. Exemplos: `Item.StorageKey`, `Obj.FindKey` (0 por ativar, 1 ativo, 2 feito), `Door.Front.Opened`.
- **Objetos** lançam eventos; as **sequências** (`BP_EventSequence`) escutam-nos e executam ações por ordem.
- **Conteúdo** (diálogos, itens, objetivos, mensagens) está em Data Assets, em `Content/Backrooms/Data/DataAssets/`. Muda-se sem tocar em código.

## Onde está cada coisa

| Pasta | Conteúdo |
|---|---|
| `Source/Backrooms/Gameplay/` | Código C++ (ficheiros `BR*`) |
| `Content/Backrooms/Core/Components/BP_PlayerSystems` | Sistemas do jogador e interface |
| `Content/Backrooms/Blueprints/Interaction/` | Portas, gaveta, armário, interruptor, objeto inspecionável, tarefa, despertador |
| `Content/Backrooms/Blueprints/Events/` | `BP_EventSequence`, `BP_WakeUp` |
| `Content/Backrooms/Blueprints/Interaction/BP_TimeCapsule`, `BP_Football`, `BP_CharacterDisplay` | Cápsula, bola, personagem de exposição |
| `Content/Backrooms/Characters/NPCs/BP_Companion_Friend` | Amigo |
| `Content/Backrooms/Environment/Props/Interactive/` | Modelos dos objetos |
| `Content/Backrooms/Audio/Waves`, `Cues`, `Settings` | Gravações, variações aleatórias e regras de distância e eco. Origem em [Audio_Credits.md](Audio_Credits.md) |
| `Content/Backrooms/Characters/Animations/Hands/` | Animações das mãos (`DA_Hand_…`): são dados, não ficheiros de animação |
| `Content/Backrooms/Blueprints/Interaction/BP_Chore`, `BP_Wardrobe`, `BP_SoundZone` | Tarefas com mãos, roupeiro, zona de som |
| `Content/Backrooms/Characters/Animations/WakeUp/` | Animação de despertar e manta |

## Usar noutro mapa (só depois de aprovado)

1. Colocar **um** `BP_PlayerSystems`. Atribuir `Objectives` e `Phone Data`. Deixar `Debug Panel` desligado.
2. Arrastar os Blueprints de interação. A malha da porta ou gaveta troca-se no componente `Leaf`. Depois ver `Locked`, `Key Item` e `Opened Event`.
3. Interruptor: escolher as luzes em `Lights`. Já não disputa a luz com `BP_EnvironmentLight`.
4. Acontecimento: colocar `BP_EventSequence`, escolher o que o inicia (`On Event`, área, início do nível ou condições) e juntar ações.
5. Amigo: precisa de um `NavMeshBoundsVolume`. Construir a navegação com o nível já aberto e gravar. Para portas de 80 a 90 cm, usar no `RecastNavMesh`: raio 26, `Cell Size` 8, `Runtime Generation` em `Dynamic`. Com `Opens Doors` ligado, abre as portas sozinho.
6. Despertar: `BP_WakeUp` marca o sítio onde a personagem **acaba de pé**; a seta é a direção para onde olha. A cama (`SM_Home_Player_Bed_01`) fica com o centro 72,55 cm atrás da seta e a cabeceira à esquerda. Com a seta para +X, a rotação da cama é 0 e a almofada fica a (-72,55; -69; 49,7). A parede deve encostar à cama do lado oposto. Atribuir o despertador em `Alarm`.

7. Cabeça: componente `BRHead` preso à malha do corpo, com a malha `SK_Head_…` da personagem.
8. Passos: componente `BRFootstep`. O piso é reconhecido pelo nome do material, em `Surfaces`.
9. Cápsula: colocar `BP_TimeCapsule` ao nível do chão e juntar os objetos em `Contents`. O destino fica em `Capsule.Destination` (1 guardada, 2 oferecida, 3 enterrada).

## Peças novas da V3

- **Portas:** usar o Blueprint que tem o som certo: `BP_Door` (interior), `BP_Door_Front` (dermatina), `BP_Door_Steel` ou `BP_Door_Oak`. `Can Knock` decide se se pode bater. `Knock Pattern` é o ritmo: o valor de origem é o sinal do amigo; vazio dá pancadas normais. `Peephole` liga o óculo.
- **Tarefas (`BP_Chore`):** a personagem vai até ao sítio, as mãos seguem a animação indicada e o estado só muda depois do momento marcado em `Done At`. Se parares a meio, o que já estava feito fica guardado. As mãos agarram por cálculo (IK), por isso servem para qualquer personagem com o mesmo esqueleto.
- **Roupeiro (`BP_Wardrobe`):** troca pijama e roupa normal, muda os passos de descalço para calçado e grava a escolha em `Player.Clothes` (1 pijama, 2 roupa normal).
- **Zona de som (`BP_SoundZone`):** caixa que define o piso por omissão, o ambiente e o eco. Fora dela, os sons ficam abafados.
- **Conversas:** cada pessoa tem uma distância a partir da qual a voz desce e a legenda desaparece. Volta a aparecer um pouco mais perto do que desapareceu, para não piscar. Os pensamentos do protagonista não dependem da distância.
- **Cápsula:** a tampa e os objetos só se tocam dentro da inspeção.

## Alterado na V4

- **Câmara de filmar:** depois de apanhada, fica sempre na mão, em baixo. O telemóvel, a inspeção, o óculo e as tarefas com as duas mãos escondem-na enquanto duram; volta sozinha. Perto de uma parede encolhe-se. Posições em `Low`, `Held` e `At Eye`, no componente `Camcorder` do `BP_PlayerSystems`.
- **Passos:** um único mecanismo (`UBRFootstepComponent`). O som sai quando o pé para no chão, uma vez por contacto e com os pés alternados. Volume geral em `Volume`, equilíbrio por piso em `Surface Volume`, descalço em `Barefoot Volume`. O roçar da roupa está desligado (`Cloth Volume` 0).
- **Pernas:** `ABP_Locomotion_8Dir_v005` (em `Characters/Animations/Locomotion`) descende da v003: filtra a direção (V4), só sobe degraus baixos e agacha (V5). O `BP_PlayerSystems` troca-a só no mapa onde está, em `Locomotion Class`. Esvaziar esse campo volta à v003.
- **Mãos:** cada pega tem 15 articulações medidas sobre o objeto (`Joints`, dentro de `Fingers`). As pegas, a pré-visualização e as animações estão em `Scripts/maos_v4`.
- **Água da rega:** `Water`, dentro da animação das mãos (`DA_Hand_Water_Plant_…`). As gotas saem dos furos só quando a regadora inclina o suficiente e caem com gravidade.
- **Roupeiro:** a caixa `Aim` cobre toda a frente. Distância em `Max Distance`, no componente `Interactable`.
- **Óculo:** aceita a mira até cerca de 17 cm em volta e até 2,3 m, só do lado de dentro.
- **Sons desligados:** o `Volume Multiplier` do `SC_…` está a 0. Pôr a 1 volta a ligá-lo. Lista em [Audio_Credits.md](Audio_Credits.md).

## Alterado na V5

- **Pés em cima dos móveis:** `CR_FootGround_v004` só pousa o pé em coisas até 24 cm de altura, com espaço livre por cima e à frente para o corpo. A cápsula sobe degraus até 28 cm (`Step Height`, no `BP_PlayerSystems`).
- **Agachar:** `Crouch Speed` (90 cm/s), `Crouch Height` (116 cm) e `Crouch Toggle` (carregar uma vez em vez de manter), no `BP_PlayerSystems`. A pose é calculada por cima da animação de andar; os valores estão em `Crouch`, no `ABP_Locomotion_8Dir_v005`. As tarefas e o óculo põem-no de pé.
- **Portas e gavetas:** cada uma (`BP_CabinetDoor`, `BP_Drawer`, `BP_Door…`) para antes de atravessar outra. Duas portas de armário lado a lado precisam das dobradiças nos lados de fora.

## Câmara de filmar V2

- **Teclas:** `IMC_Camcorder` só está ativo com a câmara levantada e passa à frente do `IMC_Gameplay`. Em baixo, Q, E e F fazem o de sempre.
- **Onde se ajusta:** componente `Camcorder` do `BP_PlayerSystems` (subida, inclinação, movimento, imagem) e `Microphone` (alcance, volumes, compressor).
- **Código:** `BRCamcorder` (estado, ecrã, inclinação), `BRCameraFeel` (movimento da vista), `BRMicrophone` (som), `BRHands` (mão e corpo).
- **Luz:** sai da frente da câmara (`Light Lumens`, `Light Reach`). A lanterna da cabeça da personagem fica desligada (`No Head Lamp`).
- **Texturas sem marcas:** `Modelos_v5/Scripts/sem_marca.py`, depois `ue_v8.py`.
- **Pistas futuras:** `UBRMicrophoneComponent` tem `GetAim(local)`: 1 quando o microfone aponta para esse sítio, 0 se não.
- **Zona de testes:** 20. CAMCORDER. Detalhes e medições na secção 0 do [relatório](Gameplay_Development_Report.md).

## Momentos relevantes e menu de gravações

- **O que acontece:** com a câmara levantada, um `BRFilmPoint` à vista põe a câmara a gravar sozinha e o círculo vermelho enche no sentido dos ponteiros do relógio. Fora da imagem o círculo para. Ao fim de 2,5 s fora (0,6 s com a câmara em baixo) perde-se e recomeça do zero.
- **Pôr um momento novo:** 1) no `DA_Film_Test` (ou numa lista nova, tipo `BRFilmList`), acrescenta `Id`, `Title` e `Seconds`; 2) arrasta um `BRFilmPoint` para cima do objeto e dá-lhe o mesmo `Id`, o `Radius` e a `Max Distance`; 3) no `PlayerSystems` do mapa, `Film List` aponta para a lista.
- **Ligar à história:** o ponto aceita `Conditions`, `Set Flags` e `Raise Event`. Há sempre os eventos `Film.<Id>.Start` e `Film.<Id>.Done`, e a flag `Film.<Id>` fica a 1.
- **Menu:** R (`IA_Footage`, no `IMC_Gameplay`). Momentos por gravar aparecem com «?». Logo a seguir a gravar um momento, o R abre esse vídeo.
- **Qualidade:** as imagens têm o tamanho que o jogo desenha no visor, até 1920 × 1080, a 30 por segundo, sem som. Com a câmara em baixo grava-se o que o ecrã pequeno mostra (800 × 450). No menu, `M_Camcorder_Playback` e o `BRCameraFeel` desligam o segundo tratamento de cor.
- **Onde ficam:** em `Saved/CamcorderTemp`, só enquanto o jogo está aberto (200 a 450 MB por minuto). Apagam-se ao fechar, ou ao abrir se o jogo tiver ido abaixo. Gravações próprias: 2 min cada, 24 no total, 6 GB; a mais antiga sai. Com menos de 4 GB livres no disco, não guarda imagens.
- **Onde se ajusta a animação:** componente `Camcorder` do `BP_PlayerSystems`: `Review`, `Review Rise`, `Review Stay`, `Review Close`, `Review Fill`, `Review Nod`.
- **Código:** `BRFootage` (pontos, vídeo, listas) e `BRFootageMenu` (desenho do menu).

## Gravação

`SaveState` e `LoadState`, no `UBRNarrativeSubsystem`, guardam a história, os objetos, as posições e o tempo que falta nas esperas. `HasSave` diz se existe gravação. Ainda não há menu.

## Reconstruir

Scripts em `D:\_Blender&Assets\Blender\Gameplay\Scripts\`:

- `ue_assets.py` (base) e depois `ue_v3.py` (tudo o que é desta fase) criam ou atualizam os assets. `v3_maos.py` tem as animações das mãos e `nivel_v3.py` as zonas novas. `ue_nivel.py` e depois `ue_nav.py` refazem o nível de testes. **Tudo o que for alterado à mão no `L_Gameplay_Test` perde-se.**
- `ue_v4.py` corre depois do `ue_v3.py` e aplica a V4 (sons, caneca, mãos, pernas, despertar). Correr outra vez o `ue_v3.py` sozinho desfaz parte da V4.
- Depois do `ue_v4.py`, a V5: `agachar/ue_cr4.py`, `agachar/ue_abp5.py` e `ue_v5.py`, por esta ordem. O `ue_abp5.py` corre sempre que o `CR_FootGround_v004` for refeito.
- Câmara V2: `ue_v7.py` (assets), depois `ue_zona7.py` (zona 20), depois do nível refeito. Testes em `teste_v7.py`.
- Gravações da câmara: `ue_v9.py` (tecla R e lista), depois `ue_zona9.py` (cinco momentos na zona 20). Depois `ue_v10.py` (material da reprodução). Testes em `teste_v9.py`; qualidade em `teste_v9_qual.py`.
- `ue_teste.py` corre os testes em jogo (com `teste_v3.py`, `teste_v4.py` e `teste_v5.py`). Com `BR_LADO=1` também fotografa a personagem de fora. `correr/jg.sh` fá-lo no jogo a sério, fora do editor, na resolução que se quiser.
- `correr/fila.sh` corre vários grupos, um jogo de cada vez. `correr/tudo.sh` importa e refaz o nível. `correr/pack.sh` faz a versão empacotada só do nível de testes.
- `ue_fotos.py` trata das fotografias; `ue_usos.py` das permissões dos materiais. Os sons são tratados em `../Audio_v3/trabalho/` (`sons_v3.py`, depois `polir.py`, depois `creditos.py`).
- `../Modelos_v2/Scripts/` e `../Modelos_v3/Scripts/` fazem os objetos. Depois do telemóvel, correr `ecra_telemovel.py`.
- `despertar_v3/` (22,5 s, a atual) e `despertar/` (a anterior): `poses.py` (movimento), `manta.py` (tecido), `exporta.py` (exportação).
