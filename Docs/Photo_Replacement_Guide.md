# Como trocar as imagens pretas

Cada fotografia tem um lugar próprio no material. Troca-se a imagem sem tocar no modelo, na moldura ou nas UVs.

![Antes e depois](Images/fotografias_antes_depois.jpg)

## Passos

1. Prepara a imagem com a proporção indicada na lista. Outra proporção funciona, mas fica esticada. Usa no máximo 2048 px.
2. Arrasta-a para `Content/Backrooms/Textures/Photos/`. Abre a textura e confirma: **sRGB** ligado, **Virtual Texture Streaming** desligado.
3. Abre o material da lista (Ctrl+P e o nome).
4. No grupo **Photos**, põe a tua textura em `Image NN` e grava.

A imagem muda em todos os sítios que usam esse material. Para voltar ao preto, põe `T_Photo_Black`.

Não mexas em `Area NN` nem em `Angle NN`: dizem onde fica a fotografia.

**Cápsula do tempo:** material `MI_Capsule_Photo_Image`, parâmetro `Image`, proporção 9 × 13 cm ao baixo.

**Repor tudo como estava:** os materiais originais estão em `Content/Backrooms/Environment/RealWorld/Backup_Photos_v001/`. O script `ue_fotos.py`, com `FOTOS=desfaz`, repõe os nove de uma vez.

## Lista


### MI_Home_Photos

Apartamento 59: paredes e molduras de mesa · `Content/Backrooms/Environment/RealWorld/Apartments/Shared/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Casal em estúdio | 480 × 650 |
| Image 02 | Família de três junto ao lago | 480 × 650 |
| Image 03 | Homem e criança na neve | 480 × 650 |
| Image 04 | Homem idoso, retrato | 480 × 650 |
| Image 05 | Família grande | 480 × 650 |
| Image 06 | Rapaz com bola | 480 × 650 |
| Image 07 | Casal na floresta | 480 × 650 |
| Image 08 | Homem na floresta | 480 × 650 |
| Image 09 | Mulher, retrato | 480 × 650 |
| Image 10 | Família no parque | 480 × 650 |
| Image 11 | Turma da escola | 480 × 650 |
| Image 12 | Homem junto ao rio | 480 × 650 |

### MI_Home_Posters

Apartamento 59: quartos · `Content/Backrooms/Environment/RealWorld/Apartments/Shared/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Cartaz de futebol, só a imagem | 640 × 678 |
| Image 02 | Família de quatro, quarto dos pais | 668 × 468 |

### MI_Home_Living_Print

Apartamento 59: molduras da sala · `Content/Backrooms/Environment/RealWorld/Apartments/Shared/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Família no parque, grande | 562 × 400 |
| Image 02 | Casamento | 344 × 440 |
| Image 03 | Jovem no outono | 322 × 420 |
| Image 04 | Família junto ao lago | 464 × 340 |
| Image 05 | Casal mais velho | 300 × 400 |

### MI_Apt_PhotoFriends

Apartamento 59: quarto do protagonista · `Content/Backrooms/Environment/RealWorld/Apartments/Shared/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Os dois amigos | 960 × 934 |

### MI_HB_Print

Entrada do prédio · `Content/Backrooms/Environment/RealWorld/Apartments/Shared/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Aviso de gato perdido | 440 × 300 |

### MI_Apt_Print

Apartamento antigo: molduras · `Content/Backrooms/Environment/RealWorld/Apartments/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Pais com bebé | 340 × 470 |
| Image 02 | Criança pequena | 340 × 470 |
| Image 03 | Mulher, desfocada | 349 × 478 |
| Image 04 | Os dois amigos | 642 × 452 |

### MI_Decal_Torn_Posters

Paredes da rua (decalque) · `Content/Backrooms/Environment/RealWorld/Streets/Decals`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Aviso de gato perdido, rasgado | 227 × 169 |

### MI_Grocery_Papers_01

Mercearia: quadro de anúncios · `Content/Backrooms/Environment/RealWorld/GroceryStore/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Aviso de gato perdido | 212 × 146 |
| Image 02 | Aviso de cão encontrado | 212 × 146 |

### MI_Photo

Nível de testes · `Content/Backrooms/Environment/Props/Interactive/Materials`

| Lugar | O que lá estava | Tamanho original (px) |
|---|---|---|
| Image 01 | Fotografia antiga, frente | 952 × 650 |
