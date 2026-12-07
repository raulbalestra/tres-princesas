# The Three Princesses — guide for Claude

An original 2.5D platformer in C. One codebase runs on the Wii (libogc + GRRLIB) and, through an SDL2 port,
on macOS, Android and Linux. People who open this repository usually want to **customize the game for their
own family** (see `CUSTOMIZE.md`). Reply in the language the person writes in.

## Rules
- **Photos and drawings of children are personal.** Process everything locally (rembg runs offline). Never
  send these images to external services. Keep personal sheets in `assets/characters/private/` (ignored by
  git). Before committing or pushing `game/data/char_*`, `front_*`, `portrait_*` or sheets, check whether the
  repository is private and warn that these images show the kids.
- No proprietary assets (characters, music or art from commercial games). All art, music and sound effects come
  from the scripts in `tools/`.
- Keep the project building at every step and run `tests/run_sim.sh` after changing gameplay logic or stages.
- When changing stages, also run `tools/level_reach.py` (every item must be reachable).
- Wii: deploy only through the Homebrew Channel (`scripts/deploy.sh`). Don't touch NAND/cIOS. Never claim
  something was validated on the console without confirmation from whoever tested it.
- **Two languages.** Every player-facing string exists in Portuguese and English: `TR("português", "English")`
  (macro in `core/core.h`, `g_lang` 0 = pt, 1 = en) or a `[2][...]` table indexed by `g_lang`. Stages use
  `% title_en`, `% world_name_en`, `% signN_en` next to the Portuguese keys. When adding or changing text,
  update both. The title logo has two images (`logo.png`, `logo_en.png`, made in `tools/build_art.py`).
  The bitmap fonts only contain the characters in `CHARSET` (`tools/build_art.py`): add new accented letters
  there before using them.

## Commands
```
scripts/build-mac.sh        # Mac: build and run (brew install sdl2 cmake)
scripts/package-mac.sh      # Mac: universal app in dist/mac/Tres-Princesas-Mac.zip to share
scripts/build-android.sh    # Android: APK; installs and opens it if an emulator/phone is connected
scripts/setup.sh            # once: Wii Docker image (devkitPPC + GRRLIB) and Python venv (tools/.venv)
scripts/assets.sh           # regenerate characters, art, audio and stages
scripts/build.sh            # Wii: game/tres-princesas.dol (Docker). If gcc hits an ICE, use JOBS=2
scripts/deploy.sh           # Wii: send over Wiiload (WII_IP in .env)
scripts/package.sh          # Wii: SD card package (apps/tres-princesas)
tests/run_sim.sh            # headless simulation (ASan/UBSan) with a bot playing every stage
tools/make_placeholder_sheets.py  # redraws the example princesses (Lara, Estela, Flora)
```
Linux: `cmake -S platform/sdl -B build/sdl && cmake --build build/sdl` (needs SDL2 dev packages).
Test hooks for the SDL build (env vars): `TP_LEVEL=stage,char`, `TP_SHOTS=frames` (screenshots in `build/`),
`TP_LANG=0|1`, `TP_TOUCH=1`, `TP_HIDE_CHARS=1` (hide the characters, for screenshots without the kids' images).

## Customizing characters (the most common request)
1. Sheets go in `assets/characters/private/<name>.png` (or directly in `assets/characters/` if they are
   drawings with no privacy concern). Set the `sheet` field in `poses.json` to the path relative to
   `assets/characters/`.
2. `poses.json`: for each character, `[x0,y0,x1,y1]` boxes in sheet pixels for `side`, `run`, `jump`, `attack`,
   `power` (optional), `front` and `portrait`. Gameplay poses face **right**. Use `scale` to match head size
   across poses, `height` for the in-game height (px), `alias` to reuse a pose and `crouch` for the crouching
   pose. To find the boxes, open the sheet and measure (Pillow helps).
3. Names: `CHAR_ORDER` in `tools/build_characters.py` (file names: lowercase, no accents), `CHAR_*` in
   `game/source/core/assets.h`, includes and arrays in `game/source/core/assets.c`, the table at the top of
   `game/source/game/player.c` (display name, title in both languages, colour), the names in `tests/sim.c` and in
   `tools/make_icon.py`. Descriptions on the select screen: `ABILITY_L` in `game/source/scenes/menus.c`.
4. Run `tools/.venv/bin/python tools/build_characters.py` (plain background → rembg cuts it out; transparent
   background → used as is). Cut-outs are cached in `build/assets/` (delete to redo).
5. Build (`scripts/build-mac.sh`) and ask the person to check. Don't open or describe the photos beyond what the
   cut-out needs.

## Layout
- `game/source/{core,render,audio,game,scenes}`: engine and game (see `ARCHITECTURE.md`, in Portuguese).
- `game/source/gen/`: **generated** headers (atlases, fonts, stages, characters). Don't edit by hand.
- `game/data/`: **generated** assets embedded in the executable (png/ogg/pcm).
- `assets/`: sources of truth (sheets, `poses.json`, stage `.txt` files, OFL fonts).
- `tools/`: Python pipeline (characters, art, audio, stages, icons, wiiload, netlog).
- `platform/sdl/`: SDL2 port. `compat/` mimics the libogc/GRRLIB headers; own audio mixer; touch controls.
  Game code differences only under `#ifdef PLATFORM_SDL`.
- `platform/android/`: Gradle project (based on SDL's android-project; package `br.tresprincesas.jogo`).
- `vendor/`: GRRLIB 4.6.1, SDL 2.32.10, stb_image/stb_vorbis.
- The other docs (`GAME_DESIGN.md`, `ROTEIRO.md`, `ARCHITECTURE.md`, `ASSET_PIPELINE.md`, `TESTING.md`) are in
  Portuguese.

## Conventions
- C (gnu11), fixed 60 Hz simulation, units in pixels per frame.
- Colours 0xRRGGBBAA (`RGBA()`), logical screen 640×480 (854×480 on 16:9).
- All drawing goes through `render.c` (batched per texture).
- Textures: dimensions multiple of 4, RGBA, ≤1024 (the pipeline ensures it).
- Stages: edit `assets/levels/*.txt`; builds convert them automatically.
