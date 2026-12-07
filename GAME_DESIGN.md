# Game design

## Premissa
O Reino foi corrompido e partido em cinco mundos. Lara, Estela e Flora recuperam os **Fragmentos da
Coroa** e os **Selos Reais**, purificando criaturas e guardiões pelo caminho.

## Controles
| | Wii Remote de lado | Wii Remote + Nunchuk | GameCube |
|---|---|---|---|
| Andar | direcional | analógico / direcional | analógico / direcional |
| Pular (segure = mais alto) | 2 | A | A |
| Atacar | 1 | B | B |
| Poder | B (ou A) | Z (ou C) | X / Y / R |
| Pausa | + | + | Start |
| Abaixar (anda devagar, hitbox 60%) | baixo | baixo | baixo |
| Descer de plataforma | baixo + pular | | |
| Debug | − | − | Z |

## Princesas
| | Lara | Estela | Flora |
|---|---|---|---|
| Velocidade máx. | 4,6 px/q | 4,0 | 3,7 |
| Pulo | −11,6 | −11,4 + **salto duplo** | −11,4 |
| Ataque | golpe elétrico em sequência (2 de dano, corpo a corpo) | estrela mágica (2, projétil, máx. 3) | bomba de flores (3 em área, arco, máx. 2) |
| Poder | **arrancada relâmpago**: 14 q a 11,5 px/q, invulnerável, 3 de dano; 1× no ar | **levitar** segurando no ar (95 q); no chão: chuva de 3 estrelas | **bolha protetora** segurando: invulnerável, reflete projéteis, empurra inimigos; energia 200 |
| Vida | 8 (4 corações) | 8 | 8 — **12 no modo assistido** |

**Dificuldade infantil** (após o 1º teste no console, "muito difícil"): todo golpe tira só ½ coração,
invulnerabilidade longa após dano, coyote 10 q, buffer 10 q, plataformas móveis 124 px mais lentas e sincronizadas
(lago com 3), morcegos/plantas/besouros mais lentos, chefe com 26 de vida (18 assistido).

**Modo assistido** (padrão ligado na Flora, opcional para todas no menu): 12 de vida, coyote time maior, buracos/água não ferem (uma bolha leva de volta ao último ponto seguro),
inimigos e chefe mais lentos, menos vida do chefe.

## Sistemas
Aceleração/desaceleração, coyote time, jump buffer, altura variável, suspensão no ápice, correção de quina,
plataformas móveis (horizontal/vertical), plataformas de mão única, ponte, espinhos, água, buracos,
**hit stop**, **camera shake** controlado, rumble, checkpoints (flor que floresce e cura), coletáveis com
ímã, 3 Selos Reais por fase (escondidos), passagens secretas (parede falsa que fica translúcida), corações,
**cooperativo local** (J2 entra a qualquer momento), resultado com estrelas e save no SD.

## Inimigos (Floresta)
- **Besouro-Espinho**: patrulha, vira em paredes e beiradas; pisão ou ataque.
- **Morcego-Esporo**: flutua em oito; mergulha quando a princesa passa por baixo; volta ao ninho.
- **Planta-Espinho**: parada; abre a boca e cospe sementes em arco (telegrafado); a bolha reflete.

## Minichefe — Tronco Sombrio (guardião corrompido)
Arena fechada por vinhas. Barra de vida em 3 terços.
1. Caminha e dá **pisões** (salta, aterrissa) → ondas de choque pelo chão nos dois sentidos: pule.
2. + **chuva de bolotas** em arco; invoca besouros.
3. + **investida** pela arena (aviso: treme e pisca vermelho) → bate nas vinhas e fica **atordoado**
   (dano dobrado); **raízes** brotam sob as princesas após um brilho no chão.
Pisar na coroa de cristais causa dano (exceto durante a investida). Derrota → purificação em flores e luz,
fragmentos e coração, portões abrem, portal ativa.

## Fase 1-1 — "O Bosque dos Vagalumes" (vertical slice)
`prados` (tutorial: placas, primeiro lago pequeno, fragmentos em arco) → `besouros` (primeiros inimigos,
plataformas de madeira, espinhos, planta) → `lago` (plataformas móveis sobre água, morcego) → `ruinas`
(**checkpoint**, torre de pedra, **passagem secreta com Selo**, morcego e planta no alto) → `espinhos`
(campo de espinhos com plataformas móveis H/V; **Selo** no topo da plataforma vertical) → `ponte`
(**checkpoint**, ponte de corda; **Selo** escondido embaixo: baixo+pulo) → `arena` (**Tronco Sombrio**)
→ `final` (portal). ~10.000 px, 40 fragmentos + 8 do chefe.

## Fase 1-2 — "O Lago das Bolhas" (fase aquática)
Primeira fase de **nado**. `margem` (placas de tutorial, primeiro mergulho) → `recife` (peixes, ouriços no
fundo, ilhota para saltar da água) → `bolhas` (correntes de bolhas que empurram para cima; **Selo** no bloco
flutuante, alcançado pelo cogumelo saltitante) → `ruinas` (**checkpoint** na ilha, águas-vivas, salão afundado
com **parede falsa e Selo**) → `gruta` (teto de pedra: mergulhe para passar; **Selo** num canto guardado por
peixes) → `saida` (**checkpoint**, sair da água até o portal). 244 tiles, 46 fragmentos, sem chefe.

**Nado** (água funda `:`; a água rasa `~` das outras fases continua sendo perigo): pulo = braçada (sobe),
afunda devagar sozinha, baixo = mergulha mais rápido, velocidade 60% da terra. Na superfície ela boia com a
cabeça para fora; pulo ali = salto completo para fora da água (mesmo com um toque rápido). Não existe falta de
ar (fase para crianças). Poderes: arrancada da Lara funciona debaixo d'água; levitar da Estela só fora da água;
bolha da Flora normal.

**Inimigos do lago:** **Peixe-Espinho** (patrulha de um lado para o outro com ondulação, vira em paredes; 1 de
vida, pisão ou ataque) e **Água-Viva Cinzenta** (sobe num impulso rápido e afunda devagar; 2 de vida).
**Corrente de bolhas** (`c`): coluna que leva a princesa até a superfície.

## Mundos planejados
1. **Floresta Encantada** — plataformas móveis, água, vegetação; Tronco Sombrio. *(em produção)*
2. **Cavernas de Cristal** — cristais que refletem a estrela da Estela, escuridão iluminada por vagalumes,
   trilhos de vagonete (corrida especial); chefe: Golem de Ametista.
3. **Ilhas Celestiais** — vento que empurra, nuvens que somem, correntes de ar para a levitação;
   perseguição de dragãozinho; chefe: Serpente de Nuvem.
4. **Fortaleza de Fogo** — lava que sobe (perseguição vertical), plataformas que caem, chamas
   temporizadas; corrida em carruagem mágica; chefe: Cavaleiro de Brasa.
5. **O Reino Perdido** — remix das mecânicas, cooperação obrigatória (botões duplos), chefe final em
   múltiplas etapas.

Corridas especiais em veículos mágicos: modo "auto-runner" 2.5D com faixas (um por mundo a partir do 2).
