# Direção de arte

**Pilar:** fantasia cinematográfica colorida, legível para crianças, com profundidade (2.5D) e luz quente.
As personagens vêm de renders semirealistas; o mundo é pintado com formas simples e luz suave para que
elas se destaquem sem conflito de estilo.

## Personagens (fichas obrigatórias)
| | Paleta | Silhueta / traços preservados | Efeitos |
|---|---|---|---|
| Lara | azul-marinho, turquesa, dourado | cabelo longo ondulado castanho com tranças, tiara com gema azul, capa com raio | faíscas e rastro azul elétrico |
| Estela | lavanda, violeta noturno, dourado | cabelo escuro cacheado volumoso, tiara de estrela, capa de constelações | estrelas douradas, anel de levitação lilás |
| Flora | verde floresta, verde folha, rosa floral, dourado | cachos com coques, tiara floral, capa curta bordada | pétalas, bolha rosada, flores |

Animação (rig procedural sobre poses reais): respiração no idle, passada com balanço e squash nos passos,
inclinação na direção do movimento, esticar no pulo/achatar na aterrissagem, rotação na queda, recuo no dano,
pose de poder, pulos de vitória. Espelhamento horizontal para a esquerda. Sombra projetada no chão.

## Mundo 1 — Floresta Encantada
- **Paleta**: céu turquesa→creme dourado; camadas de árvores em verdes azulados (perspectiva atmosférica:
  quanto mais longe, mais claro e frio); terra quente (marrom avermelhado), grama lima com brilho;
  acentos rosa (flores), dourado (coletáveis/UI) e roxo (corrupção/inimigos).
- **Camadas**: céu + brilho do sol (aditivo) · montanhas e copas distantes (0,12) · raios de luz (aditivos,
  pulsando) · árvores médias (0,3) · névoa (0,42, à deriva) · troncos e copas próximos com cipós (0,55) ·
  névoa clara · **fase** · silhuetas escuras de primeiro plano (1,3) · vinheta.
- **Vida**: vegetação balançando (skew por posição), vagalumes, folhas caindo, água animada, flores do checkpoint.
- **Leitura de gameplay**: tudo que machuca é roxo/escuro com espinhos; tudo que ajuda é dourado/rosa/claro.
  Inimigos são "corrompidos" e se purificam em pétalas e luz ao serem derrotados (sem violência gráfica).

## Interface
Painéis roxo-escuros translúcidos com moldura dourada (9-slice), títulos em Cinzel Decorative dourado,
textos em Fredoka branco com contorno. Ícones de botão do Wii Remote nas instruções.

## Regras
- Não misturar estilos: novos assets precisam usar a paleta do mundo e o mesmo tratamento (formas
  arredondadas, luz de cima-esquerda, contorno escuro fino em sprites de gameplay).
- Brilho/efeitos sempre aditivos e moderados; nunca esconder a personagem ou perigos.
- Assets de terceiros (ex.: Kenney CC0) só depois de recoloridos para a paleta.
