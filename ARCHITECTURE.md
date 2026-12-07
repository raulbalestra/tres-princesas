# Arquitetura

```
main.c ── loop 60 Hz (vsync) ── input → scene_update → r_begin_frame → scene_draw → debug overlay → r_end_frame
│
├── core/      core.h (tipos, matemática, RNG, tempo) · input (Wiimote/Nunchuk/GC → botões abstratos)
│              assets (texturas embutidas, recortes de atlas) · debug (overlay + log UDP)
├── render/    render (batch GX, câmera, blend, 9-slice, texto bitmap UTF-8) · particles (pool fixo)
├── audio/     audio (ASND: voz 0 música, 1–15 SFX; fades) · oggplayer (Tremor, exemplo oficial BSD-3)
├── game/      level (colisão por tile, desenho com culling, segredos) · player (controle/poderes/rig)
│              entities (inimigos, coletáveis, plataformas, projéteis) · boss (Tronco Sombrio)
│              world (cena da fase: câmera, parallax, HUD, banners, pausa, coop, morte/checkpoint)
├── scenes/    scene (máquina de cenas + fades) · menus (título, seleção, resultados) · save (SD)
└── gen/       headers gerados pelos tools (atlas, fontes, fases, lista de sfx)
```

## Módulos (mapeamento para o pedido)
| Pedido | Onde |
|---|---|
| Core | `core/core.*` |
| Renderer | `render/render.*` |
| Gameplay | `game/player.c`, `game/entities.c`, `game/boss.c`, `game/world.c` |
| Physics | colisão AABB×tiles e plataformas em `player.c` (`move_x/move_y`), `entities.c` |
| Input | `core/input.*` |
| Audio | `audio/audio.*`, `audio/oggplayer.*` |
| Animation | rig procedural em `player_draw()`; animação de inimigos/chefe por quadros + transformações |
| UI | HUD/banners/placas/pausa em `world.c`; menus em `scenes/menus.c`; texto em `render.c` |
| Scene management | `scenes/scene.*` |
| Asset management | `core/assets.*` + pipeline `tools/` |
| Particles | `render/particles.*` |
| Save system | `scenes/save.c` |
| Debugging | `core/debug.*`, `tools/netlog.py`, `tests/` |
| Ferramentas de conversão | `tools/*.py` (ver `ASSET_PIPELINE.md`) |

## Renderer
- Projeção ortográfica lógica 640×480; em consoles 16:9, **854×480** desenhado no framebuffer de 640
  (a TV estica de volta: proporções corretas e mais campo de visão).
- **Batch**: até 4096 vértices; flush só na troca de textura, blend (alfa/aditivo) ou batch cheio.
  Contadores `r_stat_draws/quads` no overlay.
- UVs com inset de meio texel → sem sangramento entre células de atlas com filtro bilinear.
- Câmera arredondada para pixel inteiro nos tiles (nitidez), shake por "trauma²".

## Jogo
- **World** (`W`) guarda tudo da fase: jogadoras, pool de 256 entidades, câmera, hitstop, trauma, contadores.
- **Atualização seletiva**: inimigos a mais de ~1,6 tela da câmera dormem; projéteis fora de área somem.
- **Culling**: tiles só no retângulo visível; entidades/decoração fora da tela não desenham.
- **Hitstop** congela a simulação (não a câmera) por N quadros em impactos.
- **Coop local**: J2 entra apertando 2/A no segundo controle; câmera usa a média; quem cai volta perto da outra.

## Física de plataforma (por princesa, `CHAR_DEFS`)
Aceleração/desaceleração separadas (giro mais forte), controle aéreo, gravidade com **suspensão no ápice**
(segurando pulo) e queda mais rápida, **coyote time** (7 q, +4 assistido), **jump buffer** (8 q),
**altura variável** (soltar corta a subida), **correção de quina** (até 7 px), drop por plataformas
(baixo+pulo), carregamento por plataformas móveis, ponto seguro para recuperação de buracos/água.

## Memória e desempenho (estimativas — confirmar no console com o overlay)
- DOL 4,6 MB (assets ~2,7 MB comprimidos). Texturas decodificadas ~8 MB (RGBA8).
- Draw calls esperadas por quadro de jogo: ~25–40 (parallax ~10, tiles 1–2, sprites/partículas em lotes).
- Meta: 60 FPS. O overlay mostra FPS, tempo de CPU por quadro, heap, MEM1/MEM2 livres, draws, quads,
  entidades e partículas. Botão `−` (Wiimote) / `Z` (GC) liga/desliga.
