# Pipeline de assets

Tudo roda localmente (`tools/.venv`, Python 3.13). `scripts/assets.sh` regenera tudo; cada etapa também roda sozinha.
Saídas vão para `game/data/` (embutido no DOL) e `game/source/gen/` (headers C). Ambos são gerados.

## 1. Personagens — `tools/build_characters.py`
Fonte: fichas `assets/characters/{lara,estela,flora}.png` (1536×1024) + `assets/characters/poses.json`.

1. Recorta cada pose (caixas em pixels da ficha original).
2. Remove o fundo com **rembg** (modelo `isnet-general-use`, offline; cache do modelo em `~/.u2net`).
3. Mantém só a figura principal (maior componente conectado após dilatação — descarta poses vizinhas e brilhos).
4. Normaliza a escala entre poses (`scale` em `poses.json`: as poses de ação são desenhadas menores nas fichas).
5. Faz "color bleed" nas bordas transparentes (evita halo escuro com filtro bilinear).
6. Empacota um atlas por personagem (largura 512, dimensões múltiplas de 4) + `gen/char_frames.h`
   com retângulo e pivô (pés) de cada pose: `side, run, jump, attack, power`.
7. Gera `front_<nome>.png` (pose frontal grande para menus/vitória) e `portrait_<nome>.png` (cartão do menu).

`alias` em `poses.json` mapeia uma pose para outro recorte (ex.: o poder da Flora usa a pose frontal e a
bolha é desenhada pelo engine). Recortes ficam em cache em `build/assets/cutout_*.png` — apague para refazer.
Ficha com fundo transparente pula o rembg. `crouch` (opcional) escolhe a pose de agachar (padrão: `side` achatada).
`tools/make_placeholder_sheets.py` desenha as princesas genéricas da versão pública (Lara, Estela, Flora).

**Por que não 3D?** As fichas são concept art, não modelos. Um modelo 3D fiel aos rostos exigiria
modelagem manual; um genérico perderia a identidade. O rig 2D usa os renders reais e anima por
transformações (ver `ART_DIRECTION.md`). Evolução prevista no `ROADMAP.md`.

## 2. Arte do mundo — `tools/build_art.py` (+ `tools/artlib.py`)
Pintura procedural com supersampling 4× e ruído fBm *tileável*:
- Parallax: `bg_sky, bg_glow, bg_far, bg_mid, bg_near, bg_fog, bg_rays, bg_fg` (horizontalmente contínuos).
- `tiles.png`: 16 variantes de autotile (máscara de 4 vizinhos) para terra/grama e 16 para pedra/musgo,
  + plataforma de madeira, espinhos, água (superfície/corpo), ponte.
- `sprites.png` + `gen/atlas_sprites.h`: inimigos, coletáveis, checkpoint, portal, plataforma, partículas,
  decoração, UI (corações, painel 9-slice, botões).
- `boss.png` + `gen/atlas_boss.h`: Tronco Sombrio (3 quadros), olhos, bolota, raiz, portão de vinhas.
- `logo.png`, fontes bitmap `font_ui`/`font_title` (+ headers com métricas), a partir de TTF OFL.

## 3. Áudio — `tools/build_audio.py`
Sintetizador próprio (numpy/scipy): harpa Karplus-Strong, pad, cordas, flauta, sinos, metais, baixo,
bateria, reverb por convolução. Composições originais (notas no código):
- `mus_title` (76 bpm), `mus_forest` (128 bpm, 16 compassos), `mus_boss` (150 bpm), `mus_victory` (jingle).
  Loops sem emenda: renderiza 2 passadas e usa a segunda (cauda do reverb dobra no início).
  Codificação: ffmpeg → Ogg Vorbis estéreo 32 kHz ~112 kbps.
- 23 SFX em PCM 16-bit **big-endian** mono 22050 Hz, tamanho múltiplo de 32 bytes (exigência do ASND).

## 4. Fases — `tools/build_levels.py`
Formato texto em `assets/levels/<fase>.txt`: seções de 18 linhas concatenadas da esquerda para a direita
(legenda no topo do arquivo). O conversor valida (larguras, 1 início, 1 portal, 3 selos, portões da arena),
calcula autotile, espalha decoração determinística sobre a grama e gera `gen/level_<fase>.h`.
`--preview` grava `build/assets/preview_<fase>.png` para revisar o layout.

Tiled: o formato ASCII foi escolhido para iterar rápido sem ferramentas; um importador `.tmj` (Tiled JSON)
que gere o mesmo header está no ROADMAP para quando houver edição visual por terceiros.

## Verificações automáticas
- Texturas: múltiplos de 4, RGBA, ≤1024 (checado nesta sessão; incorporar ao build é item do ROADMAP).
- `tests/run_sim.sh`: simulação headless da lógica com ASan/UBSan.

## Fases: água funda
`:` = água funda para nadar (fase do lago). Marcadores (`o`, `p`, `S`...) dentro da água viram água também. `p` peixe-espinho, `j` água-viva, `c` corrente de bolhas (sobe até a superfície). Tema `% theme = lake`, música `% music = lake`.
