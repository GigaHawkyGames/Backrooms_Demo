# Backrooms — Roadmap Chapter 1: Home

Atualizado: 01/01/2027 | Estado: Fase 1 fechada para avançar; Fase 2 implementada e otimização de desempenho instalada em L_Home_Integration, ambas à espera da avaliação do criador (ver Chapter1_Phase2_Report.md e Chapter1_Optimization_Report.md). Usar com o GDD v0.8.

Este documento acompanha a integração da demo. [x] = aprovado, integrado e validado; [ ] = pendente de validação ou execução. Os sistemas de jogo estão feitos e testados num nível próprio; a implementação narrativa decorre diretamente em L_Home_Integration, agora o mapa principal.
Alterações criativas só com aprovação. Todos os textos do jogo em inglês. Não avançar para a fase seguinte antes de avaliação do criador. Não enviar para Git remoto.

## Estrutura atual dos mapas (31/12/2026)

Mapa principal: Content/Backrooms/Maps/Chapter1/L_Home_Integration (mapa predefinido do editor e início do jogo). Inclui a casa, o prédio, o bairro, a mercearia e os escritórios.

| Pasta (Content/Backrooms/Maps/) | Conteúdo |
|---|---|
| `Chapter1/` | L_Home_Integration (principal), L_Gameplay_Test (testes de gameplay) |
| `Chapter1/Zones/` | Partes do cenário do mapa principal que carregam sozinhas; abrem com ele no editor, não usar em separado |
| `Chapter2/` | L_Backrooms_Prototype |
| `Characters/` | Cinco níveis de personagens |
| `Interiors/` | Mercearia, escritórios e sala amarela (dois estados) |
| `Archive/` | L_Home_Integration_Backup_v1 e Backup_v2 (antes da Fase 2) e Backup_v3 (antes da divisão em zonas), L_Neighborhood (antigo principal) e testes antigos |

As pastas Maps/Demo e Maps/Test foram eliminadas; os interiores passaram para Maps/Interiors. Cerca de 140 pastas vazias em Content/Backrooms foram removidas. Não é necessário copiar a casa nem a história para outro mapa. Usar L_Gameplay_Test para protótipos isolados e preservar os mapas arquivados.

## 1 — Preparação e aprovação (fechada para avançar)

- [x] Cópia de segurança do mapa principal criada em Maps/Archive/L_Home_Integration_Backup_v1, segundo o criador. O GitHub continua a ser a cópia de segurança do projeto; não enviar para o remoto sem autorização. Um backup do mapa não inclui necessariamente versões antigas dos assets partilhados.
- [x] GDD entregue ao Claude e atualizado para a v0.8 com as decisões de 30/12.
- [x] Gameplay V4/V5 aprovado. Câmara nova, momentos principais e menu de gravações aprovados. Loiça e maçã retiradas; guardar/carregar adiado para a fase 6.
- [ ] Cápsula e inspeção: feitas e testadas; falta a avaliação do criador.
- [x] Percursos do apartamento, prédio, mercearia e escritório aprovados. Ambiente e noite V10 aprovados.
- [x] Rostos e personagens aprovados para continuar; melhorar mais tarde. Melhor amigo V3 provisório.
- [x] Onze personagens integradas em L_Home_Integration, sem alterar os originais.
- [x] Tratamento de imagem por ambiente aplicado, testado e aprovado em L_Home_Integration: interiores Cinematic + Nostalgia; exterior de manhã com ou sem nevoeiro Nostalgia; tarde, semi-noite e noite Cinematic.
- [x] Material do apartamento e do espelho corrigido para Nanite, sem diferença visível em seis vistas da casa. Confirmado também no jogo empacotado.
- [x] Protagonista fixo em 163,6 cm; melhor amigo em 171,7 cm; homem jovem em 176,9 cm. Repetição do mesmo pé corrigida.
- [x] Roupeiro no quarto do protagonista, a funcionar para trocar de roupa. Rosto do protagonista nos espelhos da casa.
- [x] Desempenho medido e regressões repetidas. Jogo empacotado a 1080p: sala 47 fps, cozinha 55, quarto 61, hall 57, rua 76 a 80. A sala fica abaixo de 60 fps; melhorar luzes e sombras antes da versão final.

**Critério de saída:** base aprovada, mapa principal definido e cópia de segurança do nível criada. Fase 2 autorizada; não é necessária qualquer transferência entre mapas.

## 2 — Manhã: interior da casa (à espera de avaliação)

"Testado" quer dizer testes automáticos dentro do jogo, com teclas verdadeiras. "Aprovado" só o criador marca.

| Ponto | Implementado | Testado | Aprovado |
|---|---|---|---|
| Sistemas aprovados no mapa principal (portas, gavetas, interruptores, sons por divisão) | [x] | [x] | [ ] |
| Abertura (frase, data, título) e despertar digital | [x] | [x] | [ ] |
| Mensagens do amigo e da mãe; lista no frigorífico (sala e plantas) | [x] | [x] | [ ] |
| Pequeno-almoço (pão e chá) e duas tarefas opcionais (sala e plantas) | [x] | [x] | [ ] |
| Consequências: o estado fica guardado; só o amigo comenta se não comeste | [x] | [x] | [ ] |
| Troca de roupa no roupeiro, inspeção dos objetos e fotografias | [x] | [x] | [ ] |
| Envio manual de mensagem; espera de 60 s; três pancadas; óculo | [x] | [x] | [ ] |
| Recolher câmara antes de sair; conversa à porta e descida das escadas | [x] | [x] | [ ] |
| Caminhos com todas, uma ou nenhuma das tarefas; chegada única; percurso do amigo até à rua | [x] | [x] | [ ] |
| Escolher que cenas da manhã são momentos principais da câmara (decisão pendente; não inventar) | [ ] | [ ] | [ ] |
| Jogo empacotado com a Fase 2 e desempenho a 1080p (todos os pontos medidos acima de 60 fps) | — | [x] | [ ] |
| Carregamento do mapa por zonas, sem perder o estado | [x] | [x] | [ ] |
| Espelho do armário da entrada corrigido | [x] | [x] | [ ] |

- [x] Relatório entregue: `Docs/Chapter1_Phase2_Report.md`.
- [ ] Avaliação do criador.

**Critério:** sequência jogável do início até à saída do prédio, diretamente em Maps/Chapter1/L_Home_Integration, o mapa principal. Não avançar para a Fase 3 antes de validação.

## 3 — Tarde: bairro

- [ ] Diálogos e percursos do amigo.
- [ ] Localização, descoberta e conteúdo da cápsula (guião a fechar).
- [ ] Mapa de infância, locais opcionais, recompensas e futebol simples.
- [ ] NPCs e circulação de carros simples.
- [ ] Compras na mercearia, pagamento, diálogo e corrida até casa.

**Critério:** passeio completo até ao regresso, sem bloqueios se ignorar opcionais.

## 4 — Anoitecer: regresso a casa

- [ ] Separação dos amigos nas escadas.
- [ ] Caixas de mudança e arrumação.
- [ ] Computador de 2012 e minijogo original de tanques simples.
- [ ] Snacks, conversa online e proposta da última aventura.

**Critério:** sequência jogável até à decisão de sair.

## 5 — Noite: última aventura

- [ ] Saída silenciosa sem sistema stealth complexo.
- [ ] Percurso até aos escritórios e conversa sobre não pertencer ao mundo.
- [ ] Entrada, exploração, documentos, objetos desaparecidos e flashback.
- [ ] Separação dos amigos.
- [ ] Sala amarela, telefone antigo desligado, desaparecimento da parede/porta.
- [ ] Transição para Chapter 2 — Backrooms.

**Critério:** Chapter 1 jogável de ponta a ponta.

## 6 — Polimento e finalização

- [ ] Vozes, efeitos sonoros, ambientes, música original nos momentos aprovados.
- [ ] Modelos de pão e fotos a substituir; efeitos da câmara/escavar pendentes.
- [ ] Animações corporais/faciais, interfaces e legendas.
- [ ] Melhorar os rostos e substituir o modelo do melhor amigo (V3 provisório).
- [ ] Reduzir o espaço das gravações da câmara (hoje 200 a 450 MB por minuto).
- [ ] Decidir a suavização da imagem (TAA), que afeta também o Chapter 2, e a resolução interna (hoje cerca de 73% a 1080p).
- [ ] Ligar guardar/carregar. Checkpoints, menu principal, pausa e opções.
- [ ] Testar escolhas, consequências, carregamento e desempenho.
- [ ] Versão empacotada e playtests completos.

**Critério:** capítulo validado e pronto para ligação ao Chapter 2.

## 7 — Decisões pendentes (não bloqueiam a Fase 2)

- Fase 2: vestir-se ser obrigatório para sair; pensamentos do protagonista ao ver objetos; textos marcados "(placeholder)".
- Rostos e direção artística definitiva das personagens.
- Substituição do modelo provisório do melhor amigo (V3).
- Justificação narrativa das memórias e do eventual esquecimento dos rostos (GDD v0.8, secção 02).
- Aprovação final da cápsula do tempo e da inspeção de objetos.
- Suavização da imagem (TAA ou alternativa) e resolução interna.
- Momentos principais associados às gravações da câmara.
- Utilização narrativa do microfone direcional e da visão noturna; validar separadamente as alterações técnicas pedidas para Camcorder V2.
- Sistema de checkpoints e gravação do progresso (Fase 6).
- Validação narrativa final do mapa principal e ligação ao Chapter 2 (sem transferência para outro mapa).

## Registo de progresso

- 29/12/2026: cenário V9 e quatro períodos do dia aprovados; V10, apartamento, gameplay V4/V5 e dez rostos aguardavam aprovação. Protagonista V4.2 aprovado mas não integrado. História jogável ainda inexistente. Post-processing A+B aprovado como direção.
- 30/12/2026: gameplay, câmara com menu de gravações, percursos, ambiente, personagens e alturas aprovados. Corrigidos o material Nanite e os passos. Roupeiro no quarto e rosto nos espelhos. Decisões: despertador digital, duas tarefas opcionais, personagens com rosto provisório. Cápsula e inspeção ainda aguardam avaliação.
- 30/12/2026 — criador define Maps/Chapter1/L_Home_Integration como mapa principal e cria Maps/Archive/L_Home_Integration_Backup_v1. Antigo L_Neighborhood arquivado; estrutura das pastas reorganizada. A transferência entre mapas foi cancelada. Fase 2 segue diretamente no mapa principal. Decisões criativas em aberto não devem ser tomadas pelo implementador.
- 30/12/2026 — Fase 2 implementada em L_Home_Integration e testada, da abertura até à rua. Ponto de recuperação: Maps/Archive/L_Home_Integration_Backup_v2. As personagens de avaliação deixam de aparecer no jogo, mas continuam no editor. Nada enviado para o Git.
- 31/12/2026 — otimização: mapa principal dividido em zonas, luzes da casa calculadas por divisão, espelho da entrada corrigido. Ponto de recuperação: Maps/Archive/L_Home_Integration_Backup_v3. Medições em `Docs/Chapter1_Optimization_Report.md`. Nada enviado para o Git.
- 01/01/2027 — corrigido o carregamento das zonas no Play do editor (a casa aparecia sem móveis); Espaço salta a animação de acordar.
- Próxima atualização: depois da avaliação da Fase 2 e da otimização.
