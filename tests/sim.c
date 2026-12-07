/* Headless gameplay simulation (host build with ASan/UBSan).
 * A simple bot plays the stage with every princess so crashes, invalid memory access, NaNs and
 * soft-locks show up before a build goes to the console. It is NOT a substitute for playtesting.
 *
 *   tests/run_sim.sh            build + run all combinations
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "assets.h"
#include "sfx_list.h"

extern int sfx_counts[SFX_COUNT];

static bool ground_at(float x, float y) {
    int t = tile_at_px(x, y);
    return tile_solid(t) || t == T_ONEWAY || t == T_BRIDGE;
}

static u32 bot(Player *p, int frame) {
    u32 b = BTN_RIGHT;
    if (p->swim) {
        /* swimming: stroke regularly to keep mid-water, faster in front of walls; leap out near land */
        float front = p->x + p->w + 8;
        bool wall = tile_solid(tile_at_px(front + 8, p->y + p->h - 6)) || tile_solid(tile_at_px(front + 8, p->y + 6));
        bool land_ahead = !level_in_swim(front + 30, p->y + p->h) && !tile_solid(tile_at_px(front + 30, p->y - 20));
        /* is the way on below (an opening under the wall ahead) or above it? */
        bool dive = false;
        if (wall) {
            float fx = front + 8;
            int open_below = -1, open_above = -1;
            for (float y = p->y + p->h; y < level_height_px(); y += 16)
                if (!tile_solid(tile_at_px(fx, y)) && !tile_solid(tile_at_px(fx, y - p->h + 4))) { open_below = (int)y; break; }
            for (float y = p->y; y > 0; y -= 16)
                if (!tile_solid(tile_at_px(fx, y)) && !tile_solid(tile_at_px(fx, y + p->h - 4))) { open_above = (int)y; break; }
            dive = open_below >= 0 && (open_above < 0 || (open_below - (p->y + p->h)) < (p->y - open_above));
        }
        if (dive) {
            b |= BTN_DOWN;
            if (!tile_solid(tile_at_px(front + 8, p->y + p->h + 20))) b &= ~BTN_RIGHT;   /* sink first, then go */
            return b;
        }
        int period = wall ? 9 : 20;
        if (p->swim_surface && (wall || land_ahead)) period = 6;
        if (frame % period == 0) b |= BTN_JUMP;
        if (frame % 15 == 0) b |= BTN_ATTACK;
        return b;
    }
    float front = p->x + p->w + 6, feet = p->y + p->h;
    bool wall = tile_solid(tile_at_px(front + 10, feet - 8)) || tile_solid(tile_at_px(front + 10, feet - 40));
    bool gap = !ground_at(front + 18, feet + 8) || !ground_at(front + 40, feet + 8);
    int hazard = tile_at_px(front + 24, feet + 8);
    if (hazard == T_THORNS || hazard == T_WATER) gap = true;
    bool enemy = false;
    for (int i = 0; i < W.ent_count; i++) {
        Ent *e = &W.ents[i];
        if (!e->active || !ent_is_enemy(e)) continue;
        float dx = e->x - (p->x + p->w), dy = (e->y + e->h) - feet;
        if (dx > -20 && dx < 110 && fabsf(dy) < 90) enemy = true;
    }
    /* moving platforms: wait at the edge until one is in reach, ride it, hop off near the far side */
    Ent *plat = NULL;
    for (int i = 0; i < W.ent_count; i++) {
        Ent *e = &W.ents[i];
        if (!e->active || (e->type != ENT_PLATFORM_H && e->type != ENT_PLATFORM_V)) continue;
        float dx = e->x - p->x;
        if (dx > -40 && dx < 300) { plat = e; break; }
    }
    bool on_plat = p->grounded && p->platform >= 0;
    if (plat && gap && p->grounded && !on_plat) {
        float near_l = plat->x - front, top_dy = plat->y - feet;
        bool reach = near_l > -plat->w + 10 && near_l < 70 && top_dy > -90 && top_dy < 60;
        if (!reach) b &= ~BTN_RIGHT;          /* wait */
        else gap = true;
    }
    if (on_plat) {
        Ent *e = &W.ents[p->platform];
        b &= ~BTN_RIGHT;
        if (p->x + p->w < e->x + e->w - 12) b |= BTN_RIGHT;    /* walk to its front edge */
        bool land_ahead = false;
        for (int k = 1; k <= 6; k++) if (ground_at(e->x + e->w + k * 24, feet + 8) && !tile_solid(tile_at_px(e->x + e->w + k * 24, feet - 8))) land_ahead = true;
        Ent *next = NULL;
        for (int i = 0; i < W.ent_count; i++) {
            Ent *o = &W.ents[i];
            if (o != e && o->active && (o->type == ENT_PLATFORM_H || o->type == ENT_PLATFORM_V) && o->x > e->x + 40 && o->x - (e->x + e->w) < 140) next = o;
        }
        bool ready = (e->type == ENT_PLATFORM_H) ? (e->vx < 0.15f && e->x > e->hx + 80) : (e->vy < 0.1f && e->y < e->hy + 8);
        gap = false; wall = false;
        if ((land_ahead || next) && ready && p->x + p->w >= e->x + e->w - 16) { gap = true; b |= BTN_RIGHT; }
    }
    static int hold_jump = 0;
    if (p->grounded && (wall || gap || (enemy && frame % 40 < 2))) hold_jump = 22;
    if (hold_jump > 0) { b |= BTN_JUMP; hold_jump--; }
    if (!p->grounded && !p->swim) b |= BTN_JUMP;   /* keep holding while airborne (mushrooms launch higher) */
    if (enemy && frame % 12 == 0) b |= BTN_ATTACK;
    bool void_below = !p->grounded && p->vy > 1.5f && level_ground_below(p->x + p->w / 2, feet, 260) < 0;
    if (void_below) {
        if (p->ch == 1) b |= BTN_POWER | (frame % 10 < 5 ? BTN_JUMP : 0);
        if (p->ch == 0 && frame % 20 == 0) b |= BTN_POWER;
    }
    if (W.boss_started && !W.boss_dead) {
        Ent *bo = &W.ents[W.boss_idx];
        b &= ~BTN_RIGHT;
        b |= (bo->x > p->x) ? BTN_RIGHT : BTN_LEFT;
        if (frame % 9 == 0) b |= BTN_ATTACK;
        if (frame % 50 < 20) b |= BTN_JUMP;
    }
    return b;
}

static int run(int level, int ch, bool assist, bool god, int max_frames, bool at_boss) {
    world_start(ch, assist, level);
    if (at_boss) {   /* start at the arena entrance to exercise the boss fight, purification, portal, results */
        float x = W.arena_l + 40, y = 14 * TILE;
        W.check_x = x; W.check_y = y;
        player_respawn(&W.pl[0], x, y);
    }
    u32 prev = 0;
    int deaths = 0, last_state = W.state, nan = 0;
    float max_x = 0, min_y = 1e9f;
    int frame;
    for (frame = 0; frame < max_frames; frame++) {
        Player *p = &W.pl[0];
        u32 b = bot(p, frame);
        if (W.state == WS_COMPLETE) b = 0;
        pads[0].held = b;
        pads[0].pressed = b & ~prev;
        pads[0].released = prev & ~b;
        pads[0].axis_x = (b & BTN_RIGHT ? 1.f : 0) - (b & BTN_LEFT ? 1.f : 0);
        prev = b;
        if (god && p->hp < p->hp_max) p->hp = p->hp_max;
        world_update();
        world_draw();
        g_frame++;
        if (W.state == WS_DYING && last_state != WS_DYING) deaths++;
        last_state = W.state;
        if (isnan(p->x) || isnan(p->y) || isnan(cam_x)) { nan++; break; }
        if (p->x > max_x) max_x = p->x;
        if (p->y < min_y) min_y = p->y;
        if (world_finished()) break;
    }
    const char *names[3] = {"lara", "estela", "flora"};
    bool tall = level_height_px() > level_width_px();
    int pct = tall ? (int)(100 * (1 - min_y / level_height_px())) : (int)(100 * max_x / level_width_px());
    printf("%d-%d %s%-8s assist=%d god=%d  frames=%6d  progress=%3d%%  deaths=%2d  shards=%2d/%2d seals=%d boss=%s complete=%s%s\n",
           level_def(level)->world, level_def(level)->stage, at_boss ? "[boss] " : "", names[ch], assist, god, frame, pct, deaths, W.shards, W.shards_total, W.seals,
           W.boss_dead ? "DEFEATED" : (W.boss_started ? "fighting" : "-"),
           world_finished() ? "YES" : "no", nan ? "  NaN!" : "");
    return nan ? 1 : 0;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    assets_load();
    int fails = 0;
    if (getenv("PROBE_LILY")) {   /* stand still on the first lily of the swamp stage and trace it */
        int swamp = 0;
        for (int l = 0; l < level_count(); l++) if (!strcmp(level_def(l)->id, "forest3")) swamp = l;
        world_start(2, false, swamp);
        Ent *lily = NULL;
        for (int i = 0; i < W.ent_count; i++) if (W.ents[i].type == ENT_LILY) { lily = &W.ents[i]; break; }
        player_respawn(&W.pl[0], lily->x + lily->w / 2, lily->y - 40);
        for (int f = 0; f < 200; f++) {
            pads[0].held = pads[0].pressed = pads[0].released = 0; pads[0].axis_x = 0;
            world_update(); g_frame++;
            if (f % 10 == 0)
                printf("f=%3d lily y=%.1f (home %.1f) state=%d  player y+h=%.1f grounded=%d hp=%d pstate=%d\n", f, lily->y, lily->hy,
                       lily->state, W.pl[0].y + W.pl[0].h, W.pl[0].grounded, W.pl[0].hp, W.pl[0].state);
        }
        return 0;
    }
    int boss_level = -1;
    for (int l = 0; l < level_count(); l++) {
        const LevelDef *d = level_def(l);
        for (int i = 0; i < d->ent_count; i++) if (d->ents[i].type == ENT_BOSS) boss_level = l;
    }
    for (int l = 0; l < level_count(); l++)
        for (int god = 0; god <= 1; god++)
            for (int ch = 0; ch < 3; ch++)
                for (int a = 0; a <= 1; a++) {
                    rng_seed(1234 + ch * 7 + a + l * 31);
                    fails += run(l, ch, a, god, 60 * 60 * 4, false);
                }
    if (boss_level >= 0) {
        for (int ch = 0; ch < 3; ch++)
            for (int a = 0; a <= 1; a++) { rng_seed(99 + ch); fails += run(boss_level, ch, a, true, 60 * 60 * 4, true); }
        for (int ch = 0; ch < 3; ch++) { rng_seed(7 + ch); fails += run(boss_level, ch, false, false, 60 * 60 * 4, true); }
    }
    int silent = 0;
    for (int i = 0; i < SFX_COUNT; i++) if (!sfx_counts[i]) silent++;
    printf("sfx never triggered by the bot: %d of %d\n", silent, SFX_COUNT);
    printf(fails ? "SIM: FAIL\n" : "SIM: OK (no crashes/NaN)\n");
    return fails ? 1 : 0;
}
