/* Entities: enemies, pickups, props, platforms and projectiles. One flat pool, typed by `type`. */
#include "game.h"
#include "assets.h"
#include "audio.h"
#include "particles.h"

static const struct { float w, h; } SIZES[ENT_TYPE_COUNT] = {
    [ENT_CHECKPOINT] = {30, 64}, [ENT_PORTAL] = {90, 150}, [ENT_SHARD] = {18, 18}, [ENT_SEAL] = {28, 28},
    [ENT_HEART] = {22, 20}, [ENT_BEETLE] = {36, 26}, [ENT_BAT] = {34, 24}, [ENT_PLANT] = {28, 46},
    [ENT_PLATFORM_H] = {124, 14}, [ENT_PLATFORM_V] = {124, 14}, [ENT_BOSS] = {112, 132},
    [ENT_GATE_L] = {28, 160}, [ENT_GATE_R] = {28, 160}, [ENT_SIGN] = {64, 64}, [ENT_LANTERN] = {20, 40},
    [ENT_SPRING] = {44, 22}, [ENT_LILY] = {70, 10},
    [ENT_FISH] = {36, 24}, [ENT_JELLY] = {30, 32}, [ENT_CURRENT] = {56, 32},
    [ENT_SEED] = {12, 12}, [ENT_STAR] = {20, 20}, [ENT_FLOWERBOMB] = {16, 16}, [ENT_ACORN] = {18, 20},
    [ENT_ROOT] = {26, 72}, [ENT_SHOCKWAVE] = {26, 30},
};

bool ent_is_enemy(const Ent *e) {
    return e->type == ENT_BEETLE || e->type == ENT_BAT || e->type == ENT_PLANT || e->type == ENT_BOSS ||
           e->type == ENT_FISH || e->type == ENT_JELLY;
}

Rect ent_rect(const Ent *e) { return (Rect){e->x, e->y, e->w, e->h}; }

/* spawn with (cx, bottom) anchor */
int ent_spawn(int type, float cx, float bottom) {
    int slot = -1;
    for (int i = 0; i < MAX_ENTS; i++)
        if (!W.ents[i].active) { slot = i; break; }
    if (slot < 0) return -1;
    if (slot >= W.ent_count) W.ent_count = slot + 1;
    Ent *e = &W.ents[slot];
    memset(e, 0, sizeof *e);
    e->type = type;
    e->active = true;
    e->w = SIZES[type].w;
    e->h = SIZES[type].h;
    e->x = cx - e->w / 2;
    e->y = bottom - e->h;
    e->hx = e->x;
    e->hy = e->y;
    e->dir = -1;
    e->owner = -1;
    switch (type) {
    case ENT_BEETLE: e->hp = 2; break;
    case ENT_BAT: e->hp = 1; e->t = rng_range(0, 300); break;
    case ENT_PLANT: e->hp = 2; e->t = rng_range(0, 60); break;
    case ENT_FISH: e->hp = 1; e->t = rng_range(0, 200); break;
    case ENT_JELLY: e->hp = 2; e->t = rng_range(0, 250); break;
    case ENT_BOSS: boss_init(e); break;
    case ENT_STAR: e->arg = 55; break;
    case ENT_FLOWERBOMB: e->arg = 80; break;
    case ENT_SHARD: e->t = rng_range(0, 100); break;
    default: break;
    }
    return slot;
}

void ents_load_from_level(void) {
    memset(W.ents, 0, sizeof W.ents);
    W.ent_count = 0;
    W.shards_total = 0;
    int seal_order = 0;
    for (int i = 0; i < lvl.ent_count; i++) {
        const LevelEnt *le = &lvl.ents[i];
        float cx = le->tx * TILE + TILE / 2, bottom = (le->ty + 1) * TILE;
        int t = le->type;
        if (t == ENT_PLAYER || t == ENT_FLOWERS) continue;
        if ((t == ENT_GATE_L || t == ENT_GATE_R)) {
            /* one gate per column: use the lowest marker */
            if (le->ty + 1 < lvl.h && tile_at(le->tx, le->ty + 1) == T_EMPTY) continue;
        }
        if (t == ENT_SHARD || t == ENT_SEAL || t == ENT_HEART) bottom -= 7;
        if (t == ENT_PLATFORM_H || t == ENT_PLATFORM_V) bottom = le->ty * TILE + 4 + SIZES[t].h;
        if (t == ENT_LILY) bottom = (le->ty + 1) * TILE + 2;   /* floats on the water surface of the row below */
        if (t == ENT_SIGN) bottom += 0;
        int e = ent_spawn(t, cx, bottom);
        if (e < 0) continue;
        if (t == ENT_CURRENT) {
            /* the bubble column rises from its marker up to the water surface */
            int ty = le->ty;
            while (ty > 0 && tile_at(le->tx, ty - 1) == T_SWIM) ty--;
            Ent *c = &W.ents[e];
            c->y = ty * TILE;
            c->h = bottom - c->y;
            c->hy = c->y;
        }
        W.ents[e].arg = le->arg;
        if (t == ENT_SHARD) W.shards_total++;
        if (t == ENT_SEAL) W.ents[e].arg = seal_order++;
        if (t == ENT_BOSS) W.boss_idx = e;
        if (t == ENT_GATE_L) W.arena_l = W.ents[e].x + W.ents[e].w;
        if (t == ENT_GATE_R) W.arena_r = W.ents[e].x;
    }
}

/* ---------------------------------------------------------------- helpers */
static bool solid_at(float x, float y) { return tile_solid(tile_at_px(x, y)); }

static bool ground_at(float x, float y) {
    int t = tile_at_px(x, y);
    return tile_solid(t) || t == T_ONEWAY || t == T_BRIDGE;
}

static void enemy_die(Ent *e) {
    float cx = e->x + e->w / 2, cy = e->y + e->h / 2;
    /* corrupted creatures are purified: dark burst turns into petals and light */
    fx_burst(cx, cy, 10, RGBA(200, 140, 255, 255), 4);
    fx_petals(cx, cy, 8);
    fx_ring(cx, cy, RGBA(255, 240, 200, 255), 70);
    sfx_play_at(SFX_POP, 0.9f, cx);
    e->active = false;
}

void ent_damage(Ent *e, int dmg, float from_x) {
    if (!e->active || e->flash > 0) return;
    if (e->type == ENT_BOSS) { boss_damage(e, dmg, from_x); return; }
    e->hp -= dmg;
    e->flash = 10;
    float cx = e->x + e->w / 2;
    fx_sparks(cx, e->y + e->h / 2, 6, RGBA(255, 240, 180, 255), cx > from_x ? 1 : -1);
    sfx_play_at(SFX_HIT, 0.8f, cx);
    world_hitstop(4);
    world_shake(0.12f);
    if (e->type == ENT_BEETLE || e->type == ENT_FISH) e->vx = (cx > from_x ? 1 : -1) * 3;
    if (e->hp <= 0) enemy_die(e);
}

bool ent_platform_collide(Player *p, float old_bottom) {
    for (int i = 0; i < W.ent_count; i++) {
        Ent *e = &W.ents[i];
        if (!e->active) continue;
        bool lily = e->type == ENT_LILY && e->state == 0;
        if (e->type != ENT_PLATFORM_H && e->type != ENT_PLATFORM_V && !lily) continue;
        if (p->x + p->w <= e->x + 2 || p->x >= e->x + e->w - 2) continue;
        float top = e->y;
        if (p->vy >= 0 && old_bottom <= top + 4 + fabsf(e->vy) * 2 && p->y + p->h >= top) {
            p->y = top - p->h;
            p->vy = 0;
            p->platform = i;
            p->jumping = false;
            return true;
        }
    }
    return false;
}

static void explode_flowerbomb(Ent *e) {
    float cx = e->x + e->w / 2, cy = e->y + e->h / 2;
    fx_petals(cx, cy, 14);
    fx_burst(cx, cy, 8, RGBA(255, 170, 210, 255), 3);
    fx_ring(cx, cy, RGBA(255, 200, 230, 255), 120);
    sfx_play_at(SFX_BLOOM, 0.9f, cx);
    Rect aoe = {cx - 58, cy - 58, 116, 116};
    for (int j = 0; j < W.ent_count; j++) {
        Ent *o = &W.ents[j];
        if (o->active && ent_is_enemy(o) && rect_overlap(aoe, ent_rect(o))) ent_damage(o, 3, cx);
    }
    e->active = false;
}

/* ---------------------------------------------------------------- per-type update */
static void update_enemy_contact(Ent *e, int i) {
    for (int k = 0; k < MAX_PLAYERS; k++) {
        Player *p = &W.pl[k];
        if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING || p->state == PS_RESCUE) continue;
        Rect pr = player_rect(p), er = ent_rect(e);
        int dmg;
        Rect ar = player_attack_rect(p, &dmg);
        if (dmg > 0 && rect_overlap(ar, er)) { ent_damage(e, dmg, p->x + p->w / 2); if (!e->active) return; continue; }
        if (!rect_overlap(pr, er)) continue;
        if (e->type == ENT_BOSS) continue;   /* boss handles its own contact */
        /* stomp: falling onto the top part of the enemy */
        if (p->vy > 0.5f && p->y + p->h - p->vy * g_dt <= e->y + 10) {
            ent_damage(e, 3, p->x + p->w / 2);
            player_bounce(p, (pads[k].held & BTN_JUMP) ? -11.0f : -8.0f);
            sfx_play_at(SFX_STOMP, 0.9f, e->x);
            fx_ring(p->x + p->w / 2, p->y + p->h, 0xFFFFFFFF, 60);
            continue;
        }
        if (p->shield) {   /* bubble pushes enemies away */
            e->vx = (e->x > p->x ? 1 : -1) * 3;
            if (e->type == ENT_BEETLE) e->dir = e->x > p->x ? 1 : -1;
            continue;
        }
        player_hurt(p, 2, e->x + e->w / 2);
    }
    (void)i;
}

static void update_beetle(Ent *e) {
    float speed = W.assist ? 0.55f : 0.75f;
    if (fabsf(e->vx) > speed + 0.1f) e->vx = approachf(e->vx, e->dir * speed, 0.2f * g_dt);
    else e->vx = e->dir * speed;
    e->vy = fminf(e->vy + 0.5f * g_dt, 8);
    float nx = e->x + e->vx * g_dt;
    float front = e->dir > 0 ? nx + e->w : nx;
    bool wall = solid_at(front, e->y + 4) || solid_at(front, e->y + e->h - 4);
    bool edge = !ground_at(front + e->dir * 2, e->y + e->h + 4);
    if ((wall || edge) && fabsf(e->vx) <= speed + 0.1f) e->dir = -e->dir;
    else e->x = nx;
    e->y += e->vy * g_dt;
    if (ground_at(e->x + e->w / 2, e->y + e->h)) {
        e->y = floorf((e->y + e->h) / TILE) * TILE - e->h;
        int t = tile_at_px(e->x + e->w / 2, e->y + e->h + 1);
        if (t == T_ONEWAY || t == T_BRIDGE) e->y += 3;
        e->vy = 0;
    }
    if (e->y > level_height_px() + 50) e->active = false;
}

static void update_bat(Ent *e) {
    float d;
    Player *p = nearest_player(e->x + e->w / 2, e->y + e->h / 2, &d);
    switch (e->state) {
    case 0: /* hover */
        e->x = e->hx + sinf(e->t * 0.025f) * 46;
        e->y = e->hy + sinf(e->t * 0.07f) * 10;
        if (p && d < 190 && p->y > e->y && e->t > 60) {
            e->state = 1;
            e->arg = 0;
            float dx = (p->x + p->w / 2) - (e->x + e->w / 2), dy = (p->y + p->h * 0.4f) - (e->y + e->h / 2);
            float len = sqrtf(dx * dx + dy * dy) + 0.01f;
            float sp = W.assist ? 2.0f : 2.6f;
            e->vx = dx / len * sp;
            e->vy = dy / len * sp;
        }
        break;
    case 1: /* swoop */
        e->x += e->vx * g_dt;
        e->y += e->vy * g_dt;
        e->arg += g_dt;
        if (e->arg > 55 || solid_at(e->x + e->w / 2, e->y + e->h)) { e->state = 2; }
        break;
    case 2: { /* return home */
        float dx = e->hx - e->x, dy = e->hy - e->y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 3) { e->state = 0; e->t = 0; break; }
        e->x += dx / len * 1.8f * g_dt;
        e->y += dy / len * 1.8f * g_dt;
        break;
    }
    }
    e->dir = (p && p->x > e->x) ? 1 : -1;
}

static void update_plant(Ent *e) {
    float d;
    Player *p = nearest_player(e->x + e->w / 2, e->y, &d);
    if (p) e->dir = (p->x + p->w / 2 > e->x + e->w / 2) ? 1 : -1;
    int cooldown = W.assist ? 220 : 180;
    if (e->state == 0 && p && d < 320 && e->t > cooldown) { e->state = 1; e->t = 0; }
    if (e->state == 1) {
        if ((int)e->t == 12) {
            int s = ent_spawn(ENT_SEED, e->x + e->w / 2 + e->dir * 12, e->y + 22);
            if (s >= 0) {
                float dx = p ? fabsf((p->x + p->w / 2) - (e->x + e->w / 2)) : 120;
                W.ents[s].vx = e->dir * clampf(dx / 48.0f, 1.8f, 3.4f);
                W.ents[s].vy = -3.2f;
            }
            sfx_play_at(SFX_THROW, 0.6f, e->x);
        }
        if (e->t > 28) { e->state = 0; e->t = 0; }
    }
}

static void hurt_players_in(Rect r, int dmg, float from_x, Ent *proj) {
    for (int k = 0; k < MAX_PLAYERS; k++) {
        Player *p = &W.pl[k];
        if (!p->active || !rect_overlap(r, player_rect(p))) continue;
        if (p->shield && proj && (proj->type == ENT_SEED || proj->type == ENT_ACORN)) {
            /* the bubble reflects projectiles back */
            proj->vx = -proj->vx * 1.3f;
            proj->vy = -fabsf(proj->vy) - 2;
            proj->owner = k;
            sfx_play_at(SFX_SHIELD, 0.5f, proj->x);
            continue;
        }
        if (player_vulnerable(p)) {
            player_hurt(p, dmg, from_x);
            if (proj && proj->type != ENT_ROOT && proj->type != ENT_SHOCKWAVE) proj->active = false;
        }
    }
}

static void update_projectile(Ent *e) {
    e->t += g_dt;
    float cx = e->x + e->w / 2, cy = e->y + e->h / 2;
    switch (e->type) {
    case ENT_SEED:
    case ENT_ACORN:
        e->vy += (e->type == ENT_ACORN ? 0.22f : 0.13f) * g_dt;
        e->x += e->vx * g_dt;
        e->y += e->vy * g_dt;
        if (e->owner >= 0) {   /* reflected: now hurts enemies */
            for (int j = 0; j < W.ent_count; j++) {
                Ent *o = &W.ents[j];
                if (o->active && ent_is_enemy(o) && rect_overlap(ent_rect(e), ent_rect(o))) { ent_damage(o, 2, cx); e->active = false; return; }
            }
        } else {
            hurt_players_in(ent_rect(e), 2, cx, e);
        }
        if (solid_at(cx, cy) || e->y > level_height_px()) {
            fx_sparks(cx, cy, 5, e->type == ENT_ACORN ? RGBA(230, 180, 120, 255) : RGBA(210, 150, 255, 255), -signf(e->vx));
            if (e->type == ENT_ACORN) sfx_play_at(SFX_HIT, 0.5f, cx);
            e->active = false;
        }
        break;
    case ENT_STAR:
        e->x += e->vx * g_dt;
        e->y += e->vy * g_dt;
        e->vy *= powf(0.96f, g_dt);
        if (g_frame % 2 == 0)
            particle_spawn(SPRITES_P_SPARK, cx, cy, -e->vx * 0.1f, rng_range(-0.3f, 0.3f), 16, rng_range(6, 10), RGBA(255, 225, 150, 255), PF_ADD);
        for (int j = 0; j < W.ent_count; j++) {
            Ent *o = &W.ents[j];
            if (o->active && ent_is_enemy(o) && rect_overlap(ent_rect(e), ent_rect(o))) {
                ent_damage(o, 2, cx - e->vx);
                fx_burst(cx, cy, 6, RGBA(255, 225, 150, 255), 3);
                e->active = false;
                return;
            }
        }
        if (solid_at(cx, cy) || e->t > e->arg) { fx_burst(cx, cy, 4, RGBA(255, 225, 150, 255), 2); e->active = false; }
        break;
    case ENT_FLOWERBOMB:
        e->vy = fminf(e->vy + 0.3f * g_dt, 8);
        e->x += e->vx * g_dt;
        if (solid_at(e->x + (e->vx > 0 ? e->w : 0), cy)) { e->vx = -e->vx * 0.5f; }
        e->y += e->vy * g_dt;
        for (int j = 0; j < W.ent_count; j++) {
            Ent *o = &W.ents[j];
            if (o->active && ent_is_enemy(o) && rect_overlap(ent_rect(e), ent_rect(o))) { explode_flowerbomb(e); return; }
        }
        if (ground_at(cx, e->y + e->h) || e->t > e->arg || e->y > level_height_px()) explode_flowerbomb(e);
        break;
    case ENT_SHOCKWAVE:
        e->x += e->vx * g_dt;
        if (g_frame % 2 == 0) fx_dust(cx, e->y + e->h, 1);
        if (g_frame % 3 == 0)
            particle_spawn(SPRITES_P_GLOW, cx, e->y + e->h - 6, 0, -0.5f, 14, 34, RGBA(190, 120, 255, 200), PF_ADD);
        hurt_players_in((Rect){e->x, e->y + 6, e->w, e->h - 6}, 2, cx - e->vx * 10, e);
        if (e->t > 110 || solid_at(cx + signf(e->vx) * 14, e->y + e->h / 2) ||
            (W.gates_closed && (e->x < W.arena_l || e->x + e->w > W.arena_r)))
            e->active = false;
        break;
    case ENT_ROOT:
        /* t<50 telegraph (glow), 50..80 spike up and hurting, then retract */
        if (e->t >= 50 && e->t < 52) { sfx_play_at(SFX_STOMP, 0.7f, cx); world_shake(0.15f); fx_dust(cx, e->y + e->h, 6); }
        if (e->t >= 52 && e->t < 82) hurt_players_in((Rect){e->x + 3, e->y + 10, e->w - 6, e->h - 10}, 2, cx, e);
        if (e->t > 95) e->active = false;
        break;
    }
}

/* ---------------------------------------------------------------- lake creatures */
/* Peixe-espinho: patrols left/right around its home with a lazy wave, turns at walls and at the patrol edge */
static void update_fish(Ent *e) {
    float speed = W.assist ? 0.8f : 1.1f;
    if (fabsf(e->vx) > speed + 0.1f) e->vx = approachf(e->vx, e->dir * speed, 0.15f * g_dt);
    else e->vx = e->dir * speed;
    float nx = e->x + e->vx * g_dt;
    float front = e->dir > 0 ? nx + e->w + 2 : nx - 2;
    bool wall = solid_at(front, e->y + 4) || solid_at(front, e->y + e->h - 4) || tile_at_px(front, e->y + e->h / 2) != T_SWIM;
    bool far = fabsf(nx - e->hx) > 120;
    if ((wall || (far && signf(nx - e->hx) == e->dir)) && fabsf(e->vx) <= speed + 0.1f) e->dir = -e->dir;
    else e->x = nx;
    e->y = e->hy + sinf(e->t * 0.045f) * 7;
}

/* Água-viva: slow pulse up and down (quick rise, slow sink) */
static void update_jelly(Ent *e) {
    float ph = fmodf(e->t, 200.0f) / 200.0f;
    float rise = ph < 0.3f ? easeOutCubic(ph / 0.3f) : 1 - (ph - 0.3f) / 0.7f;
    float ny = e->hy - rise * 70;
    if (solid_at(e->x + e->w / 2, ny)) ny = e->y;     /* never pulse into the ceiling */
    e->vy = ny - e->y;
    e->y = ny;
    e->x = e->hx + sinf(e->t * 0.02f) * 6;
}

/* bubble column: pushes swimming princesses up to the surface */
static void update_current(Ent *e) {
    Rect r = ent_rect(e);
    for (int k = 0; k < MAX_PLAYERS; k++) {
        Player *p = &W.pl[k];
        if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING || !p->swim) continue;
        if (!rect_overlap(r, player_rect(p))) continue;
        p->vy = approachf(p->vy, -3.6f, 0.4f * g_dt);
        p->grounded = false;
    }
    if (e->on_screen && g_frame % 5 == 0)
        particle_spawn(SPRITES_P_AIR, e->x + rng_range(6, e->w - 6), e->y + e->h - 4, rng_range(-0.3f, 0.3f), rng_range(-2.6f, -1.6f),
                       e->h / 2.2f, rng_range(6, 14), RGBA(220, 250, 255, 210), PF_RISE);
}

/* ---------------------------------------------------------------- springs and lilies */
static bool player_on_top(const Player *p, const Ent *e, float tol) {
    if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING) return false;
    if (p->x + p->w <= e->x + 2 || p->x >= e->x + e->w - 2) return false;
    float feet = p->y + p->h;
    return feet >= e->y - tol && feet <= e->y + tol;
}

/* bouncy mushroom: landing on the cap launches the princess (higher when jump is held) */
static void update_spring(Ent *e) {
    for (int k = 0; k < MAX_PLAYERS; k++) {
        Player *p = &W.pl[k];
        if (p->vy < 0 || !p->active || p->state == PS_DEAD) continue;
        if (p->x + p->w <= e->x + 4 || p->x >= e->x + e->w - 4) continue;
        float feet = p->y + p->h;
        if (feet < e->y - 2 || feet > e->y + 14) continue;
        p->y = e->y - p->h;
        player_bounce(p, (pads[p->id].held & BTN_JUMP) ? -16.5f : -14.0f);
        e->flash = 14;
        fx_dust(e->x + e->w / 2, e->y, 6);
        fx_burst(e->x + e->w / 2, e->y, 6, RGBA(255, 170, 210, 255), 3);
        sfx_play_at(SFX_DJUMP, 0.9f, e->x + e->w / 2);
    }
}

/* water lily: sinks slowly while someone stands on it, floats back up when left alone */
static void update_lily(Ent *e) {
    bool occupied = false;
    for (int k = 0; k < MAX_PLAYERS; k++)
        if (W.pl[k].grounded && player_on_top(&W.pl[k], e, 3)) occupied = true;
    float sink_max = 26, old = e->y;
    if (occupied) e->y = fminf(e->y + (W.assist ? 0.16f : 0.24f) * g_dt, e->hy + sink_max);
    else e->y = fmaxf(e->y - 0.7f * g_dt, e->hy);
    e->vy = (e->y - old) / (g_dt > 0 ? g_dt : 1);
    if (e->state == 0 && e->y >= e->hy + sink_max - 0.5f) {
        e->state = 1;                     /* submerged: no longer solid */
        fx_burst(e->x + e->w / 2, e->y, 8, RGBA(180, 240, 255, 255), 3);
        sfx_play_at(SFX_POP, 0.5f, e->x + e->w / 2);
    } else if (e->state == 1 && e->y <= e->hy + 4) {
        e->state = 0;
    }
    if (occupied && g_frame % 14 == 0) fx_burst(e->x + rng_range(4, e->w - 4), e->y + 6, 1, RGBA(200, 245, 255, 255), 1);
}

void ents_update(void) {
    float view_l = cam_x - SCREEN_W * 0.6f, view_r = cam_x + SCREEN_W * 1.6f;
    for (int i = 0; i < W.ent_count; i++) {
        Ent *e = &W.ents[i];
        if (!e->active) continue;
        if (e->flash > 0) e->flash--;
        float cx = e->x + e->w / 2, cyv = e->y + e->h / 2;
        e->on_screen = cx > cam_x - 120 && cx < cam_x + SCREEN_W + 120 && cyv > cam_y - 200 && cyv < cam_y + SCREEN_H + 200;
        /* selective update: enemies far from the camera sleep (platforms always run to stay in phase) */
        bool far = cx < view_l || cx > view_r || cyv < cam_y - SCREEN_H * 1.3f || cyv > cam_y + SCREEN_H * 2.3f;
        if (far && e->type != ENT_PLATFORM_H && e->type != ENT_PLATFORM_V && e->type != ENT_BOSS) {
            if (e->type >= ENT_SEED) e->active = false;
            continue;
        }
        e->t += g_dt;
        switch (e->type) {
        case ENT_BEETLE: update_beetle(e); update_enemy_contact(e, i); break;
        case ENT_BAT: update_bat(e); update_enemy_contact(e, i); break;
        case ENT_PLANT: update_plant(e); update_enemy_contact(e, i); break;
        case ENT_BOSS: boss_update(e); if (e->active) update_enemy_contact(e, i); break;
        case ENT_SPRING: update_spring(e); break;
        case ENT_LILY: update_lily(e); break;
        case ENT_FISH: update_fish(e); update_enemy_contact(e, i); break;
        case ENT_JELLY: update_jelly(e); update_enemy_contact(e, i); break;
        case ENT_CURRENT: update_current(e); break;
        case ENT_PLATFORM_H: {
            /* shared clock: every horizontal platform moves in sync, so the gaps between them stay constant */
            float nx = e->hx + sinf((float)g_frame * g_dt * 0.012f) * 104;
            e->vx = (nx - e->x) / (g_dt > 0 ? g_dt : 1);
            e->x = nx;
            break;
        }
        case ENT_PLATFORM_V: {
            float ny = e->hy + (1 - cosf(e->t * 0.013f)) * 64;
            e->vy = (ny - e->y) / (g_dt > 0 ? g_dt : 1);
            e->y = ny;
            break;
        }
        case ENT_SHARD:
        case ENT_SEAL:
        case ENT_HEART:
            for (int k = 0; k < MAX_PLAYERS; k++) {
                Player *p = &W.pl[k];
                if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING) continue;
                float px = p->x + p->w / 2, py = p->y + p->h / 2;
                float dx = px - cx, dy = py - (e->y + e->h / 2);
                float dist = sqrtf(dx * dx + dy * dy);
                if (e->type == ENT_SHARD && dist < 70) {   /* gentle magnet */
                    e->x += dx / (dist + 1) * 3.5f * g_dt;
                    e->y += dy / (dist + 1) * 3.5f * g_dt;
                }
                if (rect_overlap(player_rect(p), ent_rect(e))) {
                    if (e->type == ENT_SHARD) {
                        W.shards++;
                        sfx_play_at(SFX_SHARD, 0.7f, cx);
                        fx_text_pop(cx, e->y + e->h / 2, RGBA(255, 220, 120, 255));
                        p->shards_flash = 1;
                    } else if (e->type == ENT_SEAL) {
                        W.seals++;
                        W.seal_mask |= 1 << (int)e->arg;
                        sfx_play(SFX_SEAL, 1.0f, 0);
                        fx_burst(cx, e->y + e->h / 2, 24, RGBA(255, 220, 120, 255), 5);
                        fx_ring(cx, e->y + e->h / 2, RGBA(200, 150, 255, 255), 140);
                        world_banner(TR("Selo Real encontrado!", "Royal Seal found!"), W.seals >= 3 ? TR("Todos os selos desta fase!", "All seals in this stage!") : TR("Um segredo do Reino Perdido", "A secret of the Lost Kingdom"), 150);
                    } else {
                        p->hp = p->hp + 2 > p->hp_max ? p->hp_max : p->hp + 2;
                        sfx_play_at(SFX_HEART, 0.9f, cx);
                        fx_burst(cx, e->y + e->h / 2, 10, RGBA(255, 120, 160, 255), 3);
                    }
                    e->active = false;
                    break;
                }
            }
            break;
        case ENT_CHECKPOINT:
            if (e->state == 0) {
                for (int k = 0; k < MAX_PLAYERS; k++) {
                    Player *p = &W.pl[k];
                    if (p->active && p->state != PS_DEAD && rect_overlap(player_rect(p), ent_rect(e))) {
                        e->state = 1;
                        e->t = 0;
                        W.check_x = cx;
                        W.check_y = e->y + e->h;
                        for (int j = 0; j < MAX_PLAYERS; j++)
                            if (W.pl[j].active) W.pl[j].hp = W.pl[j].hp_max;
                        sfx_play(SFX_CHECKPOINT, 0.9f, 0);
                        fx_petals(cx, e->y + 20, 18);
                        fx_burst(cx, e->y + 20, 14, RGBA(255, 190, 220, 255), 4);
                        world_banner(TR("Ponto de controle", "Checkpoint"), TR("A flor guardiã floresceu", "The guardian flower bloomed"), 110);
                        break;
                    }
                }
            } else if (g_frame % 10 == 0) {
                particle_spawn(SPRITES_P_SPARK, cx + rng_range(-10, 10), e->y + 22, rng_range(-0.3f, 0.3f), -0.6f, 40, 8,
                               RGBA(255, 220, 150, 255), PF_ADD);
            }
            break;
        case ENT_PORTAL:
            if (W.boss_dead || W.boss_idx < 0) {
                if (g_frame % 3 == 0) {
                    float a = rng_range(0, 2 * PI_F);
                    particle_spawn(SPRITES_P_SPARK, cx + cosf(a) * 44, e->y + 62 + sinf(a) * 44, -cosf(a) * 0.8f, -sinf(a) * 0.8f,
                                   40, 9, RGBA(220, 180, 255, 255), PF_ADD | PF_SPIN);
                }
                for (int k = 0; k < MAX_PLAYERS; k++) {
                    Player *p = &W.pl[k];
                    Rect inner = {e->x + 25, e->y + 30, e->w - 50, e->h - 30};
                    if (p->active && p->state == PS_NORMAL && rect_overlap(player_rect(p), inner) && W.state == WS_PLAYING) {
                        W.state = WS_COMPLETE;
                        W.state_t = 0;
                        sfx_play(SFX_PORTAL, 1.0f, 0);
                    }
                }
            }
            break;
        case ENT_SIGN:
            for (int k = 0; k < MAX_PLAYERS; k++) {
                Player *p = &W.pl[k];
                if (p->active && rect_overlap(player_rect(p), (Rect){e->x - 30, e->y - 40, e->w + 60, e->h + 40})) W.sign_idx = (int)e->arg;
            }
            break;
        case ENT_GATE_L:
        case ENT_GATE_R:
            e->state = W.gates_closed;
            break;
        default:
            if (e->type >= ENT_SEED) update_projectile(e);
            break;
        }
    }
    while (W.ent_count > 0 && !W.ents[W.ent_count - 1].active) W.ent_count--;
}

/* ---------------------------------------------------------------- drawing */
static void draw_spr(int id, float x, float y, float sx, float sy, float rot, u32 c) {
    const SrcRect *s = sprite_rect(id);
    r_sprite(&tex_sprites, s, x - floorf(cam_x), y - floorf(cam_y), s->w / 2.0f, s->h / 2.0f, sx, sy, rot, 0, c);
}

static void draw_spr_feet(int id, float cx, float bottom, float sx, float sy, float skew, u32 c) {
    const SrcRect *s = sprite_rect(id);
    r_sprite(&tex_sprites, s, cx - floorf(cam_x), bottom - floorf(cam_y), s->w / 2.0f, s->h, sx, sy, 0, skew, c);
}

static void draw_flash(int id, float x, float y, float sx, float sy, int flash) {
    if (flash <= 0) return;
    r_blend(BLEND_ADD);
    draw_spr(id, x, y, sx, sy, 0, RGBA(255, 255, 255, (u8)(flash * 22)));
    r_blend(BLEND_ALPHA);
}

void ents_draw(int layer) {
    for (int i = 0; i < W.ent_count; i++) {
        Ent *e = &W.ents[i];
        if (!e->active || !e->on_screen) continue;
        float cx = e->x + e->w / 2, cy = e->y + e->h / 2, bottom = e->y + e->h;
        if (layer == 0) {
            switch (e->type) {
            case ENT_SPRING: {
                float k = e->flash / 14.0f;
                float sq = sinf(k * PI_F * 2.0f) * 0.25f * k;
                draw_spr_feet(SPRITES_BOUNCER, cx, bottom + 4, 1 + sq, 1 - sq, 0, 0xFFFFFFFF);
                break;
            }
            case ENT_LILY: {
                float sub = clampf((e->y - e->hy) / 26.0f, 0, 1);
                float bob = e->state == 0 && sub < 0.02f ? sinf(g_frame * 0.05f + e->hx) * 1.2f : 0;
                draw_spr(SPRITES_LILY, cx, e->y + 6 + bob, 1, 1, 0, col_alpha(RGBA(255, (u8)(255 - sub * 60), 255, 255), 1 - sub * 0.55f));
                break;
            }
            case ENT_PLATFORM_H:
            case ENT_PLATFORM_V:
                draw_spr(SPRITES_PLATFORM, cx, e->y + 9, e->w / 96.0f, 1, 0, 0xFFFFFFFF);
                break;
            case ENT_CHECKPOINT: {
                float sway = sinf(e->t * 0.04f) * 3;
                if (e->state) {
                    r_blend(BLEND_ADD);
                    draw_spr(SPRITES_P_GLOW, cx, e->y + 22, 2.2f, 2.2f, 0, RGBA(255, 200, 220, 120 + (int)(sinf(e->t * 0.08f) * 40)));
                    r_blend(BLEND_ALPHA);
                }
                float pop = e->state ? fminf(1, e->t / 12.0f) : 1;
                draw_spr_feet(e->state ? SPRITES_CHECK_OPEN : SPRITES_CHECK_CLOSED, cx, bottom + 2, easeOutBack(pop), 1, sway, 0xFFFFFFFF);
                break;
            }
            case ENT_PORTAL: {
                bool on = W.boss_dead || W.boss_idx < 0;
                if (on) {
                    r_blend(BLEND_ADD);
                    for (int k = 0; k < 3; k++)
                        draw_spr(SPRITES_P_RING, cx, e->y + 62, 1.5f + k * 0.12f + sinf(e->t * 0.05f + k) * 0.08f, 1.5f + k * 0.12f, e->t * (2 + k), RGBA(200, 150, 255, 160));
                    draw_spr(SPRITES_P_GLOW, cx, e->y + 66, 3.2f, 3.6f, 0, RGBA(230, 190, 255, 200));
                    r_blend(BLEND_ALPHA);
                }
                draw_spr_feet(SPRITES_PORTAL, cx, bottom + 4, 1, 1, 0, on ? 0xFFFFFFFF : RGBA(170, 170, 190, 255));
                break;
            }
            case ENT_SIGN:
                draw_spr_feet(SPRITES_SIGN, cx, bottom + 2, 1, 1, 0, 0xFFFFFFFF);
                if (W.sign_idx != (int)e->arg) {
                    float bob = sinf(g_frame * 0.1f) * 3;
                    r_blend(BLEND_ADD);
                    draw_spr(SPRITES_P_SPARK, cx + 10, e->y + 14 + bob, 0.7f, 0.7f, g_frame * 3, RGBA(255, 230, 150, 255));
                    r_blend(BLEND_ALPHA);
                }
                break;
            case ENT_LANTERN:
                draw_spr_feet(SPRITES_LANTERN, cx, bottom + 2, 1, 1, 0, 0xFFFFFFFF);
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_GLOW, cx, e->y + 8, 2.4f + sinf(e->t * 0.1f) * 0.15f, 2.4f, 0, RGBA(255, 230, 150, 150));
                r_blend(BLEND_ALPHA);
                break;
            case ENT_GATE_L:
            case ENT_GATE_R:
                if (e->state) {
                    const SrcRect *s = boss_rect(BOSS_VINEGATE);
                    for (int k = 0; k < 2; k++)
                        r_sprite(&tex_boss, s, cx - floorf(cam_x), bottom - k * 80 - floorf(cam_y), s->w / 2.0f, s->h, 1, 0.86f, 0,
                                 sinf(e->t * 0.05f + k) * 3, 0xFFFFFFFF);
                }
                break;
            default: break;
            }
        } else {
            switch (e->type) {
            case ENT_SHARD: {
                float bob = sinf(e->t * 0.08f) * 3;
                float spin = cosf(e->t * 0.07f);
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_GLOW, cx, cy + bob, 0.9f, 0.9f, 0, RGBA(255, 210, 120, 110));
                r_blend(BLEND_ALPHA);
                draw_spr(SPRITES_SHARD, cx, cy + bob, fabsf(spin) * 0.8f + 0.2f, 1, 0, 0xFFFFFFFF);
                break;
            }
            case ENT_SEAL: {
                float bob = sinf(e->t * 0.06f) * 4;
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_GLOW, cx, cy + bob, 2.0f, 2.0f, 0, RGBA(200, 150, 255, 150));
                draw_spr(SPRITES_P_RING, cx, cy + bob, 0.7f, 0.7f, e->t * 2, RGBA(255, 220, 150, 120));
                r_blend(BLEND_ALPHA);
                draw_spr(SPRITES_SEAL, cx, cy + bob, cosf(e->t * 0.04f), 1, 0, 0xFFFFFFFF);
                break;
            }
            case ENT_HEART:
                draw_spr(SPRITES_HEART_PICKUP, cx, cy + sinf(e->t * 0.1f) * 2, 1 + sinf(e->t * 0.2f) * 0.08f, 1 + sinf(e->t * 0.2f) * 0.08f, 0, 0xFFFFFFFF);
                break;
            case ENT_BEETLE: {
                int f = ((int)(e->t / 7)) % 2;
                float sx = e->dir > 0 ? 1 : -1;
                draw_spr(f ? SPRITES_BEETLE1 : SPRITES_BEETLE0, cx, cy - 2, sx, 1, 0, 0xFFFFFFFF);
                draw_flash(f ? SPRITES_BEETLE1 : SPRITES_BEETLE0, cx, cy - 2, sx, 1, e->flash);
                break;
            }
            case ENT_BAT: {
                static const int frames[4] = {SPRITES_BAT0, SPRITES_BAT1, SPRITES_BAT2, SPRITES_BAT1};
                int f = frames[((int)(e->t / (e->state == 1 ? 3 : 5))) % 4];
                float sx = e->dir > 0 ? -1 : 1;
                draw_spr(f, cx, cy, sx, 1, e->state == 1 ? e->vx * 4 : 0, 0xFFFFFFFF);
                draw_flash(f, cx, cy, sx, 1, e->flash);
                break;
            }
            case ENT_PLANT: {
                int f = e->state == 1 && e->t > 6 && e->t < 22 ? SPRITES_PLANT1 : SPRITES_PLANT0;
                float sx = e->dir > 0 ? 1 : -1;
                float sq = e->state == 1 ? 1 + sinf(e->t * 0.4f) * 0.06f : 1 + sinf(e->t * 0.05f) * 0.02f;
                draw_spr_feet(f, cx, bottom + 4, sx, sq, sinf(e->t * 0.04f) * 2, 0xFFFFFFFF);
                if (e->flash > 0) {
                    r_blend(BLEND_ADD);
                    draw_spr_feet(f, cx, bottom + 4, sx, sq, 0, RGBA(255, 255, 255, (u8)(e->flash * 22)));
                    r_blend(BLEND_ALPHA);
                }
                break;
            }
            case ENT_FISH: {
                int f = ((int)(e->t / 9)) % 2 ? SPRITES_FISH1 : SPRITES_FISH0;
                float sx = e->dir > 0 ? 1 : -1;
                draw_spr(f, cx, cy, sx, 1, sinf(e->t * 0.09f) * 5, 0xFFFFFFFF);
                draw_flash(f, cx, cy, sx, 1, e->flash);
                break;
            }
            case ENT_JELLY: {
                bool pulse = e->vy < -0.4f;
                int f = pulse ? SPRITES_JELLY1 : SPRITES_JELLY0;
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_GLOW, cx, cy - 4, 1.6f, 1.6f, 0, RGBA(200, 150, 255, 70));
                r_blend(BLEND_ALPHA);
                draw_spr(f, cx, cy, 1 + (pulse ? -0.06f : sinf(e->t * 0.06f) * 0.03f), 1, 0, RGBA(255, 255, 255, 235));
                draw_flash(f, cx, cy, 1, 1, e->flash);
                break;
            }
            case ENT_BOSS: boss_draw(e); break;
            case ENT_SEED: draw_spr(SPRITES_SEED, cx, cy, 1, 1, e->t * 10, 0xFFFFFFFF); break;
            case ENT_ACORN: {
                const SrcRect *s = boss_rect(BOSS_ACORN);
                r_sprite(&tex_boss, s, cx - floorf(cam_x), cy - floorf(cam_y), s->w / 2.0f, s->h / 2.0f, 1, 1, e->t * 8, 0, 0xFFFFFFFF);
                break;
            }
            case ENT_STAR:
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_GLOW, cx, cy, 1.2f, 1.2f, 0, RGBA(255, 220, 140, 180));
                r_blend(BLEND_ALPHA);
                draw_spr(SPRITES_STAR, cx, cy, 1, 1, e->t * 12 * e->dir, 0xFFFFFFFF);
                break;
            case ENT_FLOWERBOMB: draw_spr(SPRITES_FLOWER_BOMB, cx, cy, 1.1f, 1.1f, e->t * 9, 0xFFFFFFFF); break;
            case ENT_SHOCKWAVE:
                r_blend(BLEND_ADD);
                draw_spr(SPRITES_P_RING, cx, bottom - 8, 0.8f, 0.45f, 0, RGBA(200, 140, 255, 220));
                r_blend(BLEND_ALPHA);
                break;
            case ENT_ROOT:
                if (e->t < 52) {   /* telegraph: pulsing glow on the ground */
                    r_blend(BLEND_ADD);
                    float a = 0.4f + 0.6f * fabsf(sinf(e->t * 0.25f));
                    draw_spr(SPRITES_P_GLOW, cx, bottom - 4, 1.8f, 0.5f, 0, col_alpha(RGBA(255, 120, 200, 255), a));
                    r_blend(BLEND_ALPHA);
                } else {
                    float up = e->t < 60 ? (e->t - 52) / 8.0f : (e->t > 82 ? fmaxf(0, 1 - (e->t - 82) / 13.0f) : 1);
                    const SrcRect *s = boss_rect(BOSS_ROOT);
                    r_sprite(&tex_boss, s, cx - floorf(cam_x), bottom - floorf(cam_y) + (1 - up) * s->h, s->w / 2.0f, s->h, 1, 1, 0, 0, 0xFFFFFFFF);
                }
                break;
            default: break;
            }
        }
    }
}
