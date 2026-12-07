#include "assets.h"
#include "debug.h"

#include "sprites_png.h"
#include "boss_png.h"
#include "tiles_png.h"
#include "logo_png.h"
#include "logo_en_png.h"
#include "bg_sky_png.h"
#include "bg_glow_png.h"
#include "bg_far_png.h"
#include "bg_mid_png.h"
#include "bg_near_png.h"
#include "bg_fog_png.h"
#include "bg_rays_png.h"
#include "bg_fg_png.h"
#include "char_lara_png.h"
#include "char_estela_png.h"
#include "char_flora_png.h"
#include "front_lara_png.h"
#include "front_estela_png.h"
#include "front_flora_png.h"
#include "portrait_lara_png.h"
#include "portrait_estela_png.h"
#include "portrait_flora_png.h"

Texture tex_sprites, tex_boss, tex_tiles, tex_logo, tex_logo_en;
Texture tex_bg[BG_COUNT];
Texture tex_char[CHAR_COUNT], tex_front[CHAR_COUNT], tex_portrait[CHAR_COUNT];

static SrcRect spr_rects[SPRITES_COUNT], boss_rects[BOSS_COUNT];
static SrcRect char_rects[CHAR_COUNT][POSE_COUNT];

static void load(Texture *t, const u8 *png, const char *name) {
    if (!r_load_png(t, png)) netlog("ERROR: failed to decode %s", name);
}

void assets_load(void) {
    u64 t0 = time_ms();
    load(&tex_sprites, sprites_png, "sprites");
    load(&tex_boss, boss_png, "boss");
    load(&tex_tiles, tiles_png, "tiles");
    load(&tex_logo, logo_png, "logo");
    load(&tex_logo_en, logo_en_png, "logo_en");
    const u8 *bgs[BG_COUNT] = {bg_sky_png, bg_glow_png, bg_far_png, bg_mid_png, bg_near_png, bg_fog_png, bg_rays_png, bg_fg_png};
    for (int i = 0; i < BG_COUNT; i++) load(&tex_bg[i], bgs[i], "bg");
    const u8 *ch[] = {char_lara_png, char_estela_png, char_flora_png};
    const u8 *fr[] = {front_lara_png, front_estela_png, front_flora_png};
    const u8 *po[] = {portrait_lara_png, portrait_estela_png, portrait_flora_png};
    for (int i = 0; i < CHAR_COUNT; i++) {
        load(&tex_char[i], ch[i], "char");
        load(&tex_front[i], fr[i], "front");
        load(&tex_portrait[i], po[i], "portrait");
        for (int p = 0; p < POSE_COUNT; p++) {
            const CharFrame *f = &CHAR_FRAMES[i][p];
            char_rects[i][p] = (SrcRect){f->x, f->y, f->w, f->h};
        }
    }
    for (int i = 0; i < SPRITES_COUNT; i++)
        spr_rects[i] = (SrcRect){SPRITES_RECTS[i].x, SPRITES_RECTS[i].y, SPRITES_RECTS[i].w, SPRITES_RECTS[i].h};
    for (int i = 0; i < BOSS_COUNT; i++)
        boss_rects[i] = (SrcRect){BOSS_RECTS[i].x, BOSS_RECTS[i].y, BOSS_RECTS[i].w, BOSS_RECTS[i].h};
    netlog("assets decoded in %u ms", (unsigned)(time_ms() - t0));
}

const SrcRect *sprite_rect(int id) { return &spr_rects[id]; }
const SrcRect *boss_rect(int id) { return &boss_rects[id]; }

const SrcRect *char_rect(int c, int pose, short *px, short *py) {
    const CharFrame *f = &CHAR_FRAMES[c][pose];
    if (px) *px = f->px;
    if (py) *py = f->py;
    return &char_rects[c][pose];
}
