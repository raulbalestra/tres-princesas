/* Asset management: every texture is embedded in the DOL (bin2o) and decoded once at boot.
 * Decoded RGBA8 footprint is ~8 MB, well inside MEM1+MEM2; nothing is read from SD. */
#pragma once
#include "render.h"
#include "atlas_sprites.h"
#include "atlas_boss.h"
#include "char_frames.h"

enum { BG_SKY, BG_GLOW, BG_FAR, BG_MID, BG_NEAR, BG_FOG, BG_RAYS, BG_FG, BG_COUNT };
enum { CHAR_LARA, CHAR_ESTELA, CHAR_FLORA, CHAR_COUNT };

extern Texture tex_sprites, tex_boss, tex_tiles, tex_logo, tex_logo_en;
extern Texture tex_bg[BG_COUNT];
extern Texture tex_char[CHAR_COUNT], tex_front[CHAR_COUNT], tex_portrait[CHAR_COUNT];

void assets_load(void);
const SrcRect *sprite_rect(int id);
const SrcRect *boss_rect(int id);
const SrcRect *char_rect(int ch, int pose, short *px, short *py);
