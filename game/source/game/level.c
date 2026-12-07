#include "level.h"
#include "assets.h"
#include "audio.h"
#include "particles.h"
#include "levels.h"

Level lvl;
int lvl_index = 0;

int level_count(void) { return LEVEL_COUNT; }
const LevelDef *level_def(int idx) { return &LEVEL_DEFS[idx < 0 ? 0 : (idx >= LEVEL_COUNT ? LEVEL_COUNT - 1 : idx)]; }

void level_load(int idx) {
    const LevelDef *d = level_def(idx);
    lvl_index = (int)(d - LEVEL_DEFS);
    lvl.w = d->w;
    lvl.h = d->h;
    lvl.col = d->col;
    lvl.vis = d->vis;
    lvl.ents = d->ents;
    lvl.ent_count = d->ent_count;
    lvl.deco = d->deco;
    lvl.deco_count = d->deco_count;
    lvl.secret_alpha = 1.0f;
    lvl.secret_found = false;
    lvl.water_row = -1;
    for (int i = 0; i < lvl.w * lvl.h && lvl.water_row < 0; i++)
        if (lvl.col[i] == T_SWIM) lvl.water_row = i / lvl.w;
}

/* deep water cell: swim tiles, plus secret walls and urchin (thorn) tiles below the water line */
static inline bool water_cell(int tx, int ty) {
    int t = tile_at(tx, ty);
    return t == T_SWIM || ((t == T_SECRET || t == T_THORNS) && lvl.water_row >= 0 && ty > lvl.water_row);
}

bool level_in_swim(float x, float y) { return water_cell((int)floorf(x / TILE), (int)floorf(y / TILE)); }

int tile_at(int tx, int ty) {
    if (tx < 0 || tx >= lvl.w) return T_STONE;     /* level sides are walls */
    if (ty < 0 || ty >= lvl.h) return T_EMPTY;     /* open sky / bottomless pit */
    return lvl.col[ty * lvl.w + tx];
}

bool tile_solid(int t) { return t == T_GROUND || t == T_STONE; }
float level_width_px(void) { return lvl.w * TILE; }
float level_height_px(void) { return lvl.h * TILE; }

void level_update(Rect *players, int n) {
    bool inside = false;
    for (int i = 0; i < n; i++) {
        float cx = players[i].x + players[i].w / 2, cy = players[i].y + players[i].h / 2;
        if (tile_at_px(cx, cy) == T_SECRET || tile_at_px(cx, players[i].y + 4) == T_SECRET) inside = true;
    }
    if (inside && !lvl.secret_found) {
        lvl.secret_found = true;
        sfx_play(SFX_PORTAL, 0.8f, 0);
    }
    lvl.secret_alpha = smoothf(lvl.secret_alpha, inside ? 0.2f : 1.0f, 0.15f);
}

float level_ground_below(float x, float y, float max_dist) {
    int tx = (int)floorf(x / TILE);
    for (int ty = (int)floorf(y / TILE); ty < lvl.h && ty * TILE < y + max_dist; ty++) {
        int t = tile_at(tx, ty);
        if (tile_solid(t) || t == T_ONEWAY || t == T_BRIDGE) {
            float top = ty * TILE + ((t == T_ONEWAY || t == T_BRIDGE) ? 3 : 0);
            if (top >= y - 2) return top;
        }
    }
    return -1;
}

/* ---------------------------------------------------------------- deep water
 * Swim water is drawn as horizontal runs of vertical gradients (one quad per run): light teal at the
 * surface, deep blue further down. The back pass sits behind the princesses and enemies; the front pass
 * adds a light translucent veil and the wavy surface line over them, so they read as submerged. */
static u32 water_col(int ty, bool front) {
    float k = clampf((ty - lvl.water_row) / 12.0f, 0, 1);
    if (front) return col_lerp(RGBA(120, 220, 240, 60), RGBA(40, 90, 190, 70), k);
    return col_lerp(RGBA(70, 190, 210, 215), RGBA(18, 50, 120, 240), k);
}

static void draw_swim(bool front) {
    if (lvl.water_row < 0) return;
    int cx = (int)floorf(cam_x), cy = (int)floorf(cam_y);
    int tx0 = clampi(cx / TILE - 1, 0, lvl.w - 1), tx1 = clampi((cx + SCREEN_W) / TILE + 1, 0, lvl.w - 1);
    int ty0 = clampi(cy / TILE - 1, 0, lvl.h - 1), ty1 = clampi((cy + SCREEN_H) / TILE + 1, 0, lvl.h - 1);
    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1;) {
            if (!water_cell(tx, ty)) { tx++; continue; }
            bool surf = ty == 0 || !water_cell(tx, ty - 1);
            int run = tx;
            while (run <= tx1 && water_cell(run, ty) && (ty == 0 || !water_cell(run, ty - 1)) == surf) run++;
            float x = tx * TILE - cx, y = ty * TILE - cy, w = (run - tx) * TILE;
            float top = surf ? 7 : 0;
            r_rect_grad(x, y + top, w, TILE - top, water_col(ty, front), water_col(ty + 1, front));
            if (surf) {
                /* wavy surface strip: the water_s tile, bobbing per column */
                for (int k = tx; k < run; k++) {
                    SrcRect s = {(34 % 8) * TILE, (34 / 8) * TILE, TILE, 12};
                    float bob = sinf((g_frame + k * 9) * 0.06f) * 1.5f, xx = k * TILE - cx;
                    float xy[8] = {xx, y + bob, xx + TILE, y + bob, xx + TILE, y + 12, xx, y + 12};
                    r_quad(&tex_tiles, &s, xy, front ? 0xFFFFFFC0 : 0xFFFFFFFF);
                }
            }
            tx = run;
        }
    }
    if (!front) {
        /* sunbeams fanning down from the surface */
        float wy = lvl.water_row * TILE - cy;
        if (wy < SCREEN_H) {
            r_blend(BLEND_ADD);
            for (int i = 0; i < 4; i++) {
                float base = i * 330.0f + 90;
                float x = fmodf(base - cam_x * 0.6f, 1320.0f);
                if (x < -160) x += 1320;
                float a = 0.10f + 0.06f * sinf(g_frame * 0.013f + i * 2.1f);
                float xy[8] = {x, wy, x + 70, wy, x + 190, (float)SCREEN_H, x + 40, (float)SCREEN_H};
                SrcRect s = {(35 % 8) * TILE + 8, (35 / 8) * TILE + 8, 16, 16};
                r_quad(&tex_tiles, &s, xy, col_alpha(RGBA(200, 250, 255, 255), a));
            }
            r_blend(BLEND_ALPHA);
        }
    }
}

void level_draw_water_front(void) { draw_swim(true); }

void level_draw_tiles(void) {
    draw_swim(false);
    int cx = (int)floorf(cam_x), cy = (int)floorf(cam_y);
    int tx0 = cx / TILE - 1, tx1 = (cx + SCREEN_W) / TILE + 1;
    int ty0 = cy / TILE - 1, ty1 = (cy + SCREEN_H) / TILE + 1;
    tx0 = clampi(tx0, 0, lvl.w - 1); tx1 = clampi(tx1, 0, lvl.w - 1);
    ty0 = clampi(ty0, 0, lvl.h - 1); ty1 = clampi(ty1, 0, lvl.h - 1);
    float wave = g_frame * 0.5f;
    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            int v = lvl.vis[ty * lvl.w + tx];
            if (v == 255) continue;
            int t = lvl.col[ty * lvl.w + tx];
            if (t == T_SWIM) continue;
            SrcRect s = {(v % 8) * TILE, (v / 8) * TILE, TILE, TILE};
            float x = tx * TILE - cx, y = ty * TILE - cy;
            u32 c = 0xFFFFFFFF;
            if (t == T_SECRET) c = col_alpha(c, lvl.secret_alpha);
            if (t == T_WATER) {
                /* animated water: scroll texture horizontally via sub-rect offset, bob surface */
                int off = ((int)wave + tx * 7) % 16;
                s.x += off / 2;
                s.w -= 8;
                float bob = (v == 34) ? sinf((g_frame + tx * 9) * 0.06f) * 1.5f : 0;
                float xy[8] = {x, y + bob, x + TILE, y + bob, x + TILE, y + TILE, x, y + TILE};
                r_quad(&tex_tiles, &s, xy, 0xFFFFFFE8);
                continue;
            }
            float xy[8] = {x, y, x + TILE, y, x + TILE, y + TILE, x, y + TILE};
            r_quad(&tex_tiles, &s, xy, c);
        }
    }
}

void level_draw_decor(void) {
    int cx = (int)floorf(cam_x), cy = (int)floorf(cam_y);
    for (int i = 0; i < lvl.deco_count; i++) {
        const LevelDeco *d = &lvl.deco[i];
        if (d->x < cx - 80 || d->x > cx + SCREEN_W + 80) continue;
        const SrcRect *s = sprite_rect(d->sprite);
        /* vegetation sway: skew the top edge, phase by position */
        float sway = sinf(g_frame * 0.035f + d->x * 0.05f) * (s->h * 0.12f);
        r_sprite(&tex_sprites, s, d->x - cx, d->y - cy + 2, s->w * 0.5f, s->h, 1, 1, 0, sway, 0xFFFFFFFF);
    }
}
