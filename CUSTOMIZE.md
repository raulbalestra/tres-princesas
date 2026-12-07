# Customizing the game

**English** · [Português](CUSTOMIZAR.md)

This project is meant to be adapted by each family. The easiest way:

1. Install [Claude Code](https://claude.com/claude-code) and open this folder in a terminal: `claude`.
2. Claude reads [CLAUDE.md](CLAUDE.md) and already knows how the project works.
3. Copy one of the prompts below, replace what is between `<>` and send it.

You can also do everything by hand: each section says which files to change.

## Ready-made prompts

### Put my kids in the game
> I want to replace the three princesses with my kids. Their sheets are in `assets/characters/private/`:
> `<ana.png>`, `<peter.png>`, `<julia.png>` (drawings/photos with side, running, jumping, attacking and front
> poses). Their names are `<Ana>`, `<Peter>` and `<Julia>`. Fix `poses.json`, run the character pipeline,
> change the names and titles in the game (both languages) and build for the Mac so I can test.
> The images are personal: process everything locally and do not put these photos in the repository.

Tip: the ideal sheet is one image per kid with 5 to 7 full-body poses, all facing **right** (except the front
one), separated from each other, on a plain background. It can be a hand drawing, art you made in another app,
or a cut-out photo. See the example in `assets/characters/lara.png`.

### Just change names and colors
> Rename the princesses to `<names>` and make the second one's dress `<green>`. Update the game texts,
> `poses.json` and the docs.

### More (or fewer) characters
> I want `<2 / 4>` playable characters instead of 3. The fourth is `<name>`, with the power to `<description>`.

### A new stage
> Create a new stage `<1-5>` with a `<snow / castle / desert>` theme, in the style of the existing stages,
> `<easy for a 5-year-old>`. Run the reachability check and the simulation.

### Difficulty
> The game is too hard for `<my 4-year-old>`. Make it easier: `<fewer enemies, more health, higher jumps>`.

### Music
> Make a new song for `<the lake stage>`, more `<cheerful and fast>`, using the synthesizer in
> `tools/build_audio.py`.

### Another language
> Add `<Spanish>` as a third language, selectable on the title screen.

### Build for another platform
> Build the Android APK / the Mac app so I can send it to `<the grandparents>`.

## Where things live (for doing it by hand)

| What | Where |
|---|---|
| Character sheets | `assets/characters/<name>.png` + pose boxes in `assets/characters/poses.json` |
| Character order and internal names | `CHAR_ORDER` in `tools/build_characters.py`, `CHAR_*` in `game/source/core/assets.h` |
| Name, title, speed, jump and health | table at the top of `game/source/game/player.c` |
| Attacks and powers | `player.c` (attack and power functions, one `case` per character) |
| Stages | `assets/levels/*.txt` (legend at the top of each file; `title_en`, `signN_en` for English) |
| World art, enemies and items | `tools/build_art.py` (everything drawn in code) |
| Music and sound effects | `tools/build_audio.py` |
| Menu and HUD texts | `game/source/scenes/menus.c`, `game/source/game/world.c` (`TR("português", "English")`) |
| Default princesses (the example) | `tools/make_placeholder_sheets.py` |

After changing art/music/characters: `scripts/assets.sh` (needs `scripts/setup.sh` once).
After changing stages: any build converts them automatically.

## Your kids' photos stay private
- Keep personal sheets and photos in `assets/characters/private/`: that folder is in `.gitignore`.
- The images generated from them (`game/data/char_*.png`, `front_*.png`, `portrait_*.png`) **show your kids**.
  If your repository is public, don't commit them: use a private repository or a local branch.
- The APK and the Mac app also contain the images. Share them only with people you choose.
- Background removal (rembg) runs on your computer; nothing is uploaded.
