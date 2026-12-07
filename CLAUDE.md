# Três Princesas — instruções para o Claude

Jogo de plataforma 2.5D original em C. Um só código roda no Wii (libogc + GRRLIB) e, por um porte SDL2,
no Mac, Android e Linux. Quem abre este repositório geralmente quer **personalizar o jogo para a própria
família** (ver `CUSTOMIZAR.md`). Responda no idioma de quem pede.

## Regras
- **Fotos e desenhos de crianças são pessoais.** Processe tudo localmente (o rembg roda offline). Nunca
  envie essas imagens a serviços externos. Guarde as fichas pessoais em `assets/characters/private/`
  (ignorada pelo git). Antes de fazer commit ou push de `game/data/char_*`, `front_*`, `portrait_*` ou de
  fichas, confirme se o repositório é privado e avise que essas imagens mostram as crianças.
- Sem assets proprietários (personagens, músicas ou arte de jogos comerciais). Toda arte, música e efeito
  vem dos scripts em `tools/`.
- Mantenha o projeto compilável a cada passo e rode `tests/run_sim.sh` depois de mexer na lógica ou nas fases.
- Ao mexer em fases, rode também `tools/level_reach.py` (todo item precisa ser alcançável).
- Wii: deploy só pelo Homebrew Channel (`scripts/deploy.sh`). Não mexer em NAND/cIOS. Nunca afirme que algo
  foi validado no console sem a confirmação de quem testou.

## Comandos
```
scripts/build-mac.sh        # Mac: compila e abre (brew install sdl2 cmake)
scripts/package-mac.sh      # Mac: app universal em dist/mac/Tres-Princesas-Mac.zip para compartilhar
scripts/build-android.sh    # Android: APK; instala e abre se houver emulador/celular conectado
scripts/setup.sh            # uma vez: imagem Docker do Wii (devkitPPC + GRRLIB) e venv Python (tools/.venv)
scripts/assets.sh           # regenera personagens, arte, áudio e fases
scripts/build.sh            # Wii: game/tres-princesas.dol (Docker). Se o gcc der ICE, use JOBS=2
scripts/deploy.sh           # Wii: envia pelo Wiiload (WII_IP no .env)
scripts/package.sh          # Wii: pacote para o SD (apps/tres-princesas)
tests/run_sim.sh            # simulação headless (ASan/UBSan) com um robô jogando cada fase
tools/make_placeholder_sheets.py  # redesenha as princesas de exemplo (Lara, Estela, Flora)
```
Linux: `cmake -S platform/sdl -B build/sdl && cmake --build build/sdl` (precisa de SDL2 dev).

## Personalizar personagens (o pedido mais comum)
1. Fichas em `assets/characters/private/<nome>.png` (ou na raiz de `assets/characters/` se forem
   desenhos sem problema de privacidade). Ajuste o campo `sheet` no `poses.json` para o caminho
   relativo a `assets/characters/`.
2. `poses.json`: para cada personagem, caixas `[x0,y0,x1,y1]` em pixels da ficha para `side`, `run`, `jump`,
   `attack`, `power` (opcional), `front` e `portrait`. As poses de jogo olham para a **direita**. Use `scale`
   para igualar o tamanho da cabeça entre poses, `height` para a altura em jogo (px), `alias` para reaproveitar
   uma pose e `crouch` para a pose de agachar. Para achar as caixas, abra a ficha e meça (Pillow ajuda).
3. Nomes: `CHAR_ORDER` em `tools/build_characters.py` (nomes de arquivo, minúsculos e sem acento),
   `CHAR_*` em `game/source/core/assets.h`, includes e arrays em `game/source/core/assets.c`, a tabela no
   topo de `game/source/game/player.c` (nome exibido, título, cor), os nomes em `tests/sim.c` e em
   `tools/make_icon.py`.
4. Rode `tools/.venv/bin/python tools/build_characters.py` (fundo liso → rembg recorta; ficha com
   fundo transparente → usa direto). O cache dos recortes fica em `build/assets/` (apague para refazer).
5. Compile (`scripts/build-mac.sh`) e peça para a pessoa conferir. Não abra nem descreva as fotos além do
   necessário para o recorte.

## Layout
- `game/source/{core,render,audio,game,scenes}`: engine e jogo (ver `ARCHITECTURE.md`).
- `game/source/gen/`: headers **gerados** (atlas, fontes, fases, personagens). Não editar à mão.
- `game/data/`: assets **gerados**, embutidos no executável (png/ogg/pcm).
- `assets/`: fontes de verdade (fichas, `poses.json`, fases `.txt`, fontes OFL).
- `tools/`: pipeline Python (personagens, arte, áudio, fases, ícones, wiiload, netlog).
- `platform/sdl/`: porte SDL2. `compat/` imita os headers do libogc/GRRLIB; mixer de áudio próprio;
  controles de toque. Diferenças no código do jogo só sob `#ifdef PLATFORM_SDL`.
- `platform/android/`: projeto Gradle (base no android-project do SDL; pacote `br.tresprincesas.jogo`).
- `vendor/`: GRRLIB 4.6.1, SDL 2.32.10, stb_image/stb_vorbis.

## Convenções
- C (gnu11), simulação fixa a 60 Hz, unidades em pixels por quadro.
- Cores 0xRRGGBBAA (`RGBA()`), tela lógica 640×480 (854×480 em 16:9).
- Todo desenho passa por `render.c` (batch por textura).
- Texturas com dimensões múltiplas de 4, RGBA, ≤1024 (o pipeline garante).
- Fases: editar `assets/levels/*.txt`; os builds reconvertem sozinhos.
