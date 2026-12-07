#include <stdlib.h>
/* Princess controller: movement feel, powers, damage and the procedural cut-out animation rig. */
#include "game.h"
#include "assets.h"
#include "audio.h"
#include "particles.h"

/* max_speed accel decel air_accel jump_vel gravity max_fall hp hit_w hit_h name title color */
const CharDef CHAR_DEFS[3] = {
    {4.6f, 0.42f, 0.55f, 0.34f, -11.6f, 0.56f, 9.5f, 8, 22, 58, "Lara", "Princesa da Velocidade", RGBA(110, 190, 255, 255), "Princess of Speed"},
    {4.0f, 0.38f, 0.50f, 0.33f, -11.4f, 0.52f, 8.5f, 8, 22, 56, "Estela", "Princesa das Estrelas", RGBA(200, 150, 255, 255), "Princess of Stars"},
    {3.7f, 0.36f, 0.50f, 0.33f, -11.4f, 0.54f, 8.5f, 8, 22, 46, "Flora", "Princesa da Natureza", RGBA(255, 150, 200, 255), "Princess of Nature"},
};

#define COYOTE_FRAMES 10
#define JUMP_BUFFER 10
#define DASH_FRAMES 14
#define LEVITATE_MAX 95.0f
#define SHIELD_MAX 200.0f
/* swimming (deep water, T_SWIM) */
#define SWIM_STROKE -4.3f       /* each jump press while submerged */
#define SWIM_SINK 0.10f         /* gentle gravity under water */
#define SWIM_MAX_SINK 1.7f
#define SWIM_DIVE_SINK 3.4f     /* holding down */
#define SWIM_MAX_RISE -6.0f

static int drop_t[MAX_PLAYERS];

void player_init(Player *p, int id, int ch, float x, float y, bool assist) {
    const CharDef *d = &CHAR_DEFS[ch];
    memset(p, 0, sizeof *p);
    p->active = true;
    p->id = id;
    p->ch = ch;
    p->w = d->hit_w;
    p->h = d->hit_h;
    p->x = x - p->w / 2;
    p->y = y - p->h;
    p->facing = 1;
    p->assist = assist;
    p->hp_max = assist ? 12 : d->hp_max;
    p->hp = p->hp_max;
    p->platform = -1;
    p->safe_x = p->x;
    p->safe_y = p->y;
    p->levitate = LEVITATE_MAX;
    p->shield_energy = SHIELD_MAX;
}

Rect player_rect(Player *p) { return (Rect){p->x, p->y, p->w, p->h}; }

bool player_vulnerable(Player *p) {
    return p->active && p->invuln <= 0 && !p->shield && p->state != PS_DASH && p->state != PS_DEAD &&
           p->state != PS_RESCUE && p->state != PS_VICTORY && p->state != PS_WAITING;
}

void player_respawn(Player *p, float x, float y) {
    p->x = x - p->w / 2;
    p->y = y - p->h;
    p->vx = p->vy = 0;
    p->state = PS_NORMAL;
    p->crouch = false;
    p->h = CHAR_DEFS[p->ch].hit_h;
    p->y = y - p->h;
    p->hp = p->hp_max;
    p->invuln = 120;
    p->platform = -1;
    p->safe_x = p->x;
    p->safe_y = p->y;
    fx_burst(x, y - p->h / 2, 16, CHAR_DEFS[p->ch].color, 4);
}

void player_bounce(Player *p, float vy) {
    p->vy = vy;
    p->jumping = true;
    p->grounded = false;
    p->dash_air_used = false;
    p->air_jumps = (p->ch == 1) ? 1 : 0;
    p->squash = -0.2f;
}

void player_hurt(Player *p, int dmg, float from_x) {
    if (!player_vulnerable(p)) return;
    /* family difficulty: every hit costs half a heart (1), with a long grace period */
    dmg = 1;
    p->hp -= dmg;
    p->invuln = 130;
    float dir = (p->x + p->w / 2 < from_x) ? -1.0f : 1.0f;
    p->vx = dir * 3.8f;
    p->vy = -5.5f;
    p->grounded = false;
    p->state = PS_HURT;
    p->state_t = 0;
    p->attack_t = 0;
    sfx_play_at(SFX_HURT, 0.9f, p->x);
    input_rumble(p->id, 12);
    world_hitstop(6);
    world_shake(0.35f);
    fx_sparks(p->x + p->w / 2, p->y + p->h * 0.4f, 8, RGBA(255, 120, 150, 255), dir);
    if (p->hp <= 0) {
        p->hp = 0;
        p->state = PS_DEAD;
        p->state_t = 0;
        p->vy = -8;
    }
}

/* ---------------------------------------------------------------- collision */
static bool box_hits_solid(float x, float y, float w, float h) {
    int tx0 = (int)floorf(x / TILE), tx1 = (int)floorf((x + w - 0.01f) / TILE);
    int ty0 = (int)floorf(y / TILE), ty1 = (int)floorf((y + h - 0.01f) / TILE);
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++)
            if (tile_solid(tile_at(tx, ty))) return true;
    return false;
}

static void move_x(Player *p, float dx) {
    p->x += dx;
    if (!box_hits_solid(p->x, p->y, p->w, p->h)) return;
    if (dx > 0) p->x = floorf((p->x + p->w) / TILE) * TILE - p->w - 0.01f;
    else if (dx < 0) p->x = floorf(p->x / TILE + 1) * TILE + 0.01f;
    /* resolve a still-overlapping box (e.g. platform carried us into a wall) */
    if (box_hits_solid(p->x, p->y, p->w, p->h)) p->x -= dx;
    if (p->state == PS_DASH) p->state_t = DASH_FRAMES;   /* end dash on wall */
    p->vx = 0;
}

static void move_y(Player *p, float dy) {
    float old_bottom = p->y + p->h;
    p->y += dy;
    p->grounded = false;
    if (dy < 0) {
        if (box_hits_solid(p->x, p->y, p->w, p->h)) {
            /* corner correction: slide around ledge corners when barely clipping them */
            for (int n = 1; n <= 7; n++) {
                if (!box_hits_solid(p->x + n, p->y, p->w, p->h)) { p->x += n; return; }
                if (!box_hits_solid(p->x - n, p->y, p->w, p->h)) { p->x -= n; return; }
            }
            p->y = floorf(p->y / TILE + 1) * TILE + 0.01f;
            p->vy = 0;
            p->jumping = false;
        }
        return;
    }
    /* falling / standing */
    int ty = (int)floorf((p->y + p->h) / TILE);
    int tx0 = (int)floorf(p->x / TILE), tx1 = (int)floorf((p->x + p->w - 0.01f) / TILE);
    for (int tx = tx0; tx <= tx1; tx++) {
        int t = tile_at(tx, ty);
        float top = ty * TILE;
        bool land = false;
        if (tile_solid(t)) land = true;
        else if ((t == T_ONEWAY || t == T_BRIDGE) && drop_t[p->id] <= 0 && old_bottom <= top + 3 + 0.5f) {
            top += 3;
            land = p->y + p->h >= top;
        }
        if (land) {
            p->y = top - p->h;
            p->vy = 0;
            p->grounded = true;
            p->jumping = false;
            break;
        }
    }
    if (!p->grounded) p->grounded = ent_platform_collide(p, old_bottom);
}

/* ---------------------------------------------------------------- crouch */
static float walk_step_px(const Player *p);

static void set_crouch(Player *p, bool on) {
    float full = CHAR_DEFS[p->ch].hit_h, low = roundf(full * 0.6f);
    if (on == p->crouch) return;
    if (on) {
        p->y += p->h - low;
        p->h = low;
        p->crouch = true;
        p->squash = 0.12f;
    } else {
        float ny = p->y - (full - p->h);
        if (box_hits_solid(p->x, ny, p->w, full)) return;   /* no headroom: stay down */
        p->y = ny;
        p->h = full;
        p->crouch = false;
    }
}

/* ---------------------------------------------------------------- hazards */
static void hazard_recover(Player *p) {
    if (p->assist) {
        p->state = PS_RESCUE;      /* bubble carries her back, no damage */
        p->state_t = 0;
        sfx_play_at(SFX_SHIELD, 0.8f, p->x);
        return;
    }
    p->invuln = 0;
    player_hurt(p, 2, p->x);
    if (p->state != PS_DEAD) {
        p->x = p->safe_x;
        p->y = p->safe_y;
        p->vx = p->vy = 0;
        p->state = PS_NORMAL;
        p->invuln = 100;
        fx_burst(p->x + p->w / 2, p->y + p->h / 2, 12, CHAR_DEFS[p->ch].color, 3);
    }
}

static void check_hazards(Player *p) {
    if (p->y > level_height_px() + 40) { hazard_recover(p); return; }
    float cx = p->x + p->w / 2;
    int water = tile_at_px(cx, p->y + p->h * 0.6f);
    if (water == T_WATER) {
        for (int i = 0; i < 6; i++)
            particle_spawn(SPRITES_P_SOFT, cx + rng_range(-10, 10), p->y + p->h * 0.6f, rng_range(-2, 2), rng_range(-4, -1),
                           30, 12, RGBA(200, 240, 255, 220), PF_GRAVITY);
        sfx_play_at(SFX_POP, 0.7f, p->x);
        hazard_recover(p);
        return;
    }
    /* thorns: test the lower part of the body against thorn tiles (spikes fill the lower 2/3) */
    float fy = p->y + p->h - 2;
    for (float sx = p->x + 3; sx <= p->x + p->w - 3; sx += (p->w - 6) / 2) {
        int t = tile_at_px(sx, fy);
        if (t == T_THORNS && fmodf(fy, TILE) > 10) {
            player_hurt(p, 2, sx + (p->vx > 0 ? 20 : -20));
            p->vy = -9;
            return;
        }
    }
}

/* ---------------------------------------------------------------- powers */
static void do_attack(Player *p) {
    p->attack_cd = (p->ch == 0) ? 12 : (p->ch == 1 ? 16 : 26);
    float hx = p->x + p->w / 2 + p->facing * 14, hy = p->y + p->h * 0.38f;
    switch (p->ch) {
    case 0: /* Lara: electric strike combo */
        p->attack_t = 14;
        p->combo = (p->combo + 1) % 3;
        sfx_play_at(SFX_SWISH, 0.8f, p->x);
        sfx_play_at(SFX_ZAP, 0.35f, p->x);
        for (int i = 0; i < 4; i++)
            particle_spawn(SPRITES_P_BOLT, hx + p->facing * (16 + i * 6), hy + rng_range(-8, 8), p->facing * 2, 0,
                           8, 30, RGBA(160, 220, 255, 255), PF_ADD | PF_FRONT);
        break;
    case 1: { /* Estela: magic star */
        int n = 0;
        for (int i = 0; i < W.ent_count; i++)
            if (W.ents[i].active && W.ents[i].type == ENT_STAR && W.ents[i].owner == p->id) n++;
        if (n >= 3) return;
        p->attack_t = 12;
        int e = ent_spawn(ENT_STAR, hx, hy);
        if (e >= 0) { W.ents[e].vx = p->facing * 8.5f; W.ents[e].owner = p->id; W.ents[e].dir = p->facing; }
        sfx_play_at(SFX_STAR, 0.8f, p->x);
        break;
    }
    case 2: { /* Flora: flower bomb */
        int n = 0;
        for (int i = 0; i < W.ent_count; i++)
            if (W.ents[i].active && W.ents[i].type == ENT_FLOWERBOMB && W.ents[i].owner == p->id) n++;
        if (n >= 2) return;
        p->attack_t = 16;
        int e = ent_spawn(ENT_FLOWERBOMB, hx, hy - 6);
        if (e >= 0) {
            W.ents[e].vx = p->facing * 4.6f + p->vx * 0.4f;
            W.ents[e].vy = -5.5f;
            W.ents[e].owner = p->id;
        }
        sfx_play_at(SFX_THROW, 0.8f, p->x);
        break;
    }
    }
}

static void update_powers(Player *p, PadState *pad) {
    bool held = pad->held & BTN_POWER, pressed = pad->pressed & BTN_POWER;
    switch (p->ch) {
    case 0: /* Lara: electric dash (ground or once in the air) */
        if (pressed && p->power_cd <= 0 && (p->grounded || !p->dash_air_used) && p->state == PS_NORMAL) {
            p->state = PS_DASH;
            p->state_t = 0;
            p->vy = 0;
            p->power_cd = 34;
            if (!p->grounded) p->dash_air_used = true;
            sfx_play_at(SFX_DASH, 0.9f, p->x);
            world_shake(0.12f);
            fx_ring(p->x + p->w / 2, p->y + p->h / 2, RGBA(140, 210, 255, 255), 80);
        }
        break;
    case 1: /* Estela: hold to levitate in the air; on ground, star shower */
        if (held && !p->grounded && !p->swim && p->levitate > 0 && p->vy > -1.5f) {
            p->vy = approachf(p->vy, -0.35f, 0.7f * g_dt);
            p->levitate -= g_dt;
            if (g_frame % 3 == 0)
                particle_spawn(SPRITES_P_SPARK, p->x + p->w / 2 + rng_range(-14, 14), p->y + p->h, rng_range(-0.5f, 0.5f), rng_range(0.5f, 1.5f),
                               24, rng_range(6, 11), RGBA(255, 220, 140, 255), PF_ADD | PF_SPIN);
            if (g_frame % 12 == 0) fx_ring(p->x + p->w / 2, p->y + p->h + 2, RGBA(220, 170, 255, 200), 50);
        } else if (pressed && p->grounded && p->power_cd <= 0) {
            p->power_cd = 50;
            p->attack_t = 18;
            for (int k = -1; k <= 1; k++) {
                int e = ent_spawn(ENT_STAR, p->x + p->w / 2, p->y + p->h * 0.3f);
                if (e >= 0) {
                    W.ents[e].vx = p->facing * (6.5f - abs(k) * 0.8f);
                    W.ents[e].vy = -2.5f + k * 2.0f;
                    W.ents[e].owner = p->id;
                    W.ents[e].dir = p->facing;
                }
            }
            sfx_play_at(SFX_STAR, 1.0f, p->x);
            fx_burst(p->x + p->w / 2, p->y + p->h * 0.3f, 10, RGBA(255, 220, 140, 255), 3);
        }
        if (p->grounded) p->levitate = LEVITATE_MAX;
        break;
    case 2: /* Flora: protective bubble */
        if (held && p->shield_energy > 0 && p->power_cd <= 0) {
            if (!p->shield) { sfx_play_at(SFX_SHIELD, 0.8f, p->x); fx_petals(p->x + p->w / 2, p->y + p->h / 2, 8); }
            p->shield = true;
            p->shield_energy -= g_dt * (p->assist ? 0.6f : 1.0f);
            if (p->shield_energy <= 0) { p->shield = false; p->power_cd = 70; sfx_play_at(SFX_POP, 0.8f, p->x); fx_petals(p->x + p->w / 2, p->y + p->h / 2, 12); }
        } else {
            if (p->shield) fx_petals(p->x + p->w / 2, p->y + p->h / 2, 6);
            p->shield = false;
            p->shield_energy = fminf(SHIELD_MAX, p->shield_energy + 0.7f * g_dt);
        }
        break;
    }
}

/* ---------------------------------------------------------------- swimming */
static void splash(Player *p, float y, int n) {
    float cx = p->x + p->w / 2;
    for (int i = 0; i < n; i++)
        particle_spawn(SPRITES_P_SOFT, cx + rng_range(-14, 14), y, rng_range(-1.6f, 1.6f), rng_range(-4.5f, -1.5f),
                       32, rng_range(8, 13), RGBA(215, 245, 255, 230), PF_GRAVITY);
    fx_ring(cx, y, RGBA(220, 250, 255, 200), 50);
    sfx_play_at(SFX_POP, 0.45f, cx);
}

/* returns true when the swim physics handled this frame's vertical motion and jump input */
static bool update_swim(Player *p, PadState *pad, float dir) {
    const CharDef *d = &CHAR_DEFS[p->ch];
    float cx = p->x + p->w / 2;
    bool was = p->swim;
    p->swim = level_in_swim(cx, p->y + p->h * 0.55f);
    p->swim_surface = p->swim && !level_in_swim(cx, p->y + p->h * 0.22f);
    if (p->swim && !was && p->vy > 2.5f) {
        /* dive in: splash on the surface of this column */
        int tx = (int)floorf(cx / TILE), ty = (int)floorf((p->y + p->h * 0.55f) / TILE);
        while (ty > 0 && tile_at(tx, ty - 1) == T_SWIM) ty--;
        splash(p, ty * TILE + 6, 8);
    }
    if (!p->swim || p->state == PS_DASH) return false;

    /* the water is a safe place: refill powers that only make sense on land */
    p->coyote = 0;
    p->air_jumps = (p->ch == 1) ? 1 : 0;
    p->dash_air_used = false;
    p->levitate = LEVITATE_MAX;
    p->jumping = false;
    p->stroke_t++;

    /* horizontal: slower, floaty glide */
    if (p->state != PS_HURT) {
        float maxs = d->max_speed * 0.6f * (fabsf(dir) > 0 ? fmaxf(0.55f, fabsf(dir)) : 1);
        p->vx = approachf(p->vx, dir * maxs, (dir == 0 ? 0.05f : 0.16f) * g_dt);
    } else {
        p->vx *= powf(0.94f, g_dt);
    }

    if (pad->pressed & BTN_JUMP && p->state != PS_HURT) {
        if (p->swim_surface || p->grounded) {
            /* leap out of the water (or kick off the lake floor) */
            p->vy = p->swim_surface ? d->jump_vel * 0.95f : SWIM_STROKE * 1.2f;
            /* full-height leap even on a quick tap (no variable-height cut): kids tap to swim */
            if (p->swim_surface) { splash(p, p->y + p->h * 0.5f, 6); sfx_play_at(SFX_JUMP, 0.6f, p->x); }
        } else {
            p->vy = fminf(p->vy, 0) + SWIM_STROKE;
            sfx_play_at(SFX_SWISH, 0.35f, p->x);
        }
        p->vy = fmaxf(p->vy, p->swim_surface ? d->jump_vel : SWIM_MAX_RISE);
        p->stroke_t = 0;
        p->squash = -0.18f;
        p->grounded = false;
        for (int i = 0; i < 3; i++)
            particle_spawn(SPRITES_P_AIR, cx + rng_range(-10, 10), p->y + p->h * 0.7f, rng_range(-0.4f, 0.4f), rng_range(-1.6f, -0.8f),
                           rng_range(40, 70), rng_range(6, 11), RGBA(220, 250, 255, 220), PF_RISE);
    } else if (p->swim_surface && !(pad->held & BTN_DOWN) && p->vy > -1.0f) {
        /* bob at the surface with the head out */
        p->vy = approachf(p->vy, sinf(p->anim_t * 0.08f) * 0.3f, 0.35f * g_dt);
    } else {
        float sink = (pad->held & BTN_DOWN) ? SWIM_DIVE_SINK : SWIM_MAX_SINK;
        p->vy = fminf(p->vy + SWIM_SINK * g_dt, sink);
        if (p->vy < -2.0f) p->vy *= powf(0.95f, g_dt);       /* water drag on the way up */
    }
    if (p->swim && g_frame % 47 == (u32)p->id * 13)
        particle_spawn(SPRITES_P_AIR, cx + p->facing * 8, p->y + 10, 0, -0.9f, 80, 7, RGBA(220, 250, 255, 200), PF_RISE);
    return true;
}

/* ---------------------------------------------------------------- update */
void player_update(Player *p, PadState *pad) {
    if (!p->active) return;
    const CharDef *d = &CHAR_DEFS[p->ch];
    p->state_t++;
    if (p->invuln > 0) p->invuln--;
    if (p->attack_cd > 0) p->attack_cd--;
    if (p->power_cd > 0) p->power_cd--;
    if (p->attack_t > 0) p->attack_t--;
    if (drop_t[p->id] > 0) drop_t[p->id]--;
    p->was_grounded = p->grounded;

    if (p->state == PS_WAITING) return;
    if (p->state == PS_DEAD) {
        p->vy += 0.4f * g_dt;
        p->y += p->vy * g_dt;
        p->tilt += 6 * g_dt;
        return;
    }
    if (p->state == PS_VICTORY) {
        p->vx = 0;
        p->vy += d->gravity * g_dt;
        move_y(p, p->vy * g_dt);
        if (p->grounded && p->state_t % 50 == 0) { p->vy = -6; fx_burst(p->x + p->w / 2, p->y, 6, d->color, 2); }
        return;
    }
    if (p->state == PS_RESCUE) {
        /* assist mode: bubble floats back to the last safe spot */
        float t = clampf(p->state_t / 70.0f, 0, 1);
        p->x = lerpf(p->x, p->safe_x, 0.08f * g_dt);
        p->y = lerpf(p->y, p->safe_y - 20, 0.08f * g_dt);
        if (t >= 1) { p->x = p->safe_x; p->y = p->safe_y; p->vx = p->vy = 0; p->state = PS_NORMAL; p->invuln = 60; }
        return;
    }

    float dir = pad->axis_x;
    if (fabsf(dir) < 0.25f) dir = 0;
    if (p->state == PS_HURT) {
        dir = 0;
        if (p->state_t > 18) p->state = PS_NORMAL;
    }

    /* facing */
    if (dir != 0 && p->state != PS_DASH) p->facing = dir > 0 ? 1 : -1;

    /* swimming replaces running/jumping/gravity while the body is in deep water */
    bool swimming = update_swim(p, pad, dir);

    /* crouch: hold down on the ground (not on drop-through surfaces when jumping) */
    {
        bool want = !swimming && p->grounded && (pad->held & BTN_DOWN) && p->state == PS_NORMAL && !p->shield;
        set_crouch(p, want);
        if (!p->grounded && p->crouch) set_crouch(p, false);
    }

    /* horizontal */
    if (p->state == PS_DASH) {
        p->vx = p->facing * 11.5f;
        p->vy = 0;
        if (p->state_t >= DASH_FRAMES) {
            p->state = PS_NORMAL;
            p->vx = p->facing * d->max_speed * 1.15f;
        }
        if (g_frame % 2 == 0) {
            particle_spawn(SPRITES_P_BOLT, p->x + p->w / 2 - p->facing * 20, p->y + rng_range(8, p->h - 8), -p->facing * 1.5f, 0, 10, 34,
                           RGBA(150, 215, 255, 255), PF_ADD);
        }
    } else if (!swimming) {
        float maxs = d->max_speed * (p->shield ? 0.5f : 1.0f) * (p->crouch ? 0.35f : 1.0f) * (fabsf(dir) > 0 ? fmaxf(0.55f, fabsf(dir)) : 1);
        float target = dir * maxs;
        if (p->grounded) {
            bool turning = dir != 0 && p->vx != 0 && signf(dir) != signf(p->vx);
            float a = dir == 0 ? d->decel : (turning ? d->decel * 1.6f : d->accel);
            p->vx = approachf(p->vx, target, a * g_dt);
            if (turning && fabsf(p->vx) > 2.5f && g_frame % 3 == 0) fx_dust(p->x + p->w / 2, p->y + p->h, 1);
        } else {
            float a = dir == 0 ? d->air_accel * 0.35f : d->air_accel;
            p->vx = approachf(p->vx, target, a * g_dt);
        }
    }

    /* jump: buffer + coyote time + variable height */
    if ((pad->pressed & BTN_JUMP) && !swimming) p->jump_buf = JUMP_BUFFER;
    if (swimming) p->jump_buf = 0;
    if (p->grounded) { p->coyote = COYOTE_FRAMES + (p->assist ? 4 : 0); p->dash_air_used = false; p->air_jumps = (p->ch == 1) ? 1 : 0; }
    else if (p->coyote > 0) p->coyote--;

    bool on_drop_surface = false;
    if (p->grounded && (pad->held & BTN_DOWN)) {
        int t = tile_at_px(p->x + p->w / 2, p->y + p->h + 2);
        on_drop_surface = (t == T_ONEWAY || t == T_BRIDGE);
    }
    if (p->jump_buf > 0 && p->state != PS_HURT) {
        if (on_drop_surface) {
            drop_t[p->id] = 10;
            p->y += 4;
            p->grounded = false;
            p->jump_buf = 0;
        } else if (p->coyote > 0 && p->state != PS_DASH && (set_crouch(p, false), !p->crouch)) {
            p->vy = d->jump_vel;
            p->jumping = true;
            p->coyote = 0;
            p->jump_buf = 0;
            p->grounded = false;
            p->squash = -0.22f;
            sfx_play_at(SFX_JUMP, 0.7f, p->x);
            fx_dust(p->x + p->w / 2, p->y + p->h, 4);
        } else if (p->air_jumps > 0 && p->state != PS_DASH) {
            p->air_jumps--;
            p->vy = d->jump_vel * 0.92f;
            p->jumping = true;
            p->jump_buf = 0;
            p->squash = -0.25f;
            sfx_play_at(SFX_DJUMP, 0.8f, p->x);
            fx_burst(p->x + p->w / 2, p->y + p->h, 8, RGBA(255, 220, 140, 255), 2.5f);
            fx_ring(p->x + p->w / 2, p->y + p->h, RGBA(220, 170, 255, 255), 60);
        }
    }
    if (p->jump_buf > 0) p->jump_buf--;
    if (p->jumping && !(pad->held & BTN_JUMP) && p->vy < -2.0f) {
        p->vy *= 0.5f;
        p->jumping = false;
    }

    /* attacks & powers */
    if ((pad->pressed & BTN_ATTACK) && p->attack_cd <= 0 && p->state == PS_NORMAL && !p->shield) do_attack(p);
    update_powers(p, pad);

    /* gravity with apex hang and snappier falls */
    if (p->state != PS_DASH && !swimming) {
        float g = d->gravity;
        if ((pad->held & BTN_JUMP) && fabsf(p->vy) < 1.8f) g *= 0.55f;
        else if (p->vy > 0) g *= 1.12f;
        p->vy = fminf(p->vy + g * g_dt, p->shield ? d->max_fall * 0.6f : d->max_fall);
    }

    /* carried by moving platform */
    if (p->platform >= 0 && p->grounded) {
        Ent *pl = &W.ents[p->platform];
        if (pl->active) {
            move_x(p, pl->vx * g_dt);
            if (pl->vy > 0) p->y += pl->vy * g_dt;   /* follow platforms moving down */
        }
    }
    p->platform = -1;

    float pre_vy = p->vy;
    move_x(p, p->vx * g_dt);
    move_y(p, p->vy * g_dt);

    if (p->grounded && !p->was_grounded) {
        float impact = clampf(pre_vy * 0.028f, 0.06f, 0.3f);
        p->squash = impact;
        sfx_play_at(SFX_LAND, 0.5f, p->x);
        fx_dust(p->x + p->w / 2, p->y + p->h, 5);
    }
    /* remember a safe spot: fully supported by solid ground */
    if (p->grounded && p->platform < 0 &&
        tile_solid(tile_at_px(p->x + 1, p->y + p->h + 2)) && tile_solid(tile_at_px(p->x + p->w - 1, p->y + p->h + 2)) &&
        tile_at_px(p->x + p->w / 2, p->y + p->h - 4) != T_THORNS) {
        p->safe_x = p->x;
        p->safe_y = p->y;
    }

    check_hazards(p);

    /* animation clocks */
    p->anim_t += g_dt;
    p->stride += fabsf(p->vx) * g_dt / walk_step_px(p);
    p->squash = smoothf(p->squash, 0, 0.18f);
    float target_tilt = 0;
    if (!p->grounded) target_tilt = clampf(p->vy * 1.0f, -6, 10) * p->facing;
    else if (fabsf(p->vx) > 0.5f) target_tilt = clampf(p->vx * 1.2f, -6, 6);
    p->tilt = smoothf(p->tilt, target_tilt, 0.2f);

    /* dash trail */
    if (p->state == PS_DASH || (p->ch == 0 && fabsf(p->vx) > 4.2f)) {
        for (int i = 5; i > 0; i--) { p->trail_x[i] = p->trail_x[i - 1]; p->trail_y[i] = p->trail_y[i - 1]; }
        p->trail_x[0] = p->x;
        p->trail_y[0] = p->y;
        if (p->trail_n < 6) p->trail_n++;
        if (p->ch == 0 && p->grounded && g_frame % 4 == 0)
            particle_spawn(SPRITES_P_SPARK, p->x + p->w / 2 - p->facing * 8, p->y + p->h - 4, -p->facing * 1.5f, -1, 12, 8,
                           RGBA(160, 220, 255, 255), PF_ADD);
    } else if (p->trail_n > 0 && g_frame % 2 == 0) {
        p->trail_n--;
    }
}

Rect player_attack_rect(Player *p, int *damage) {
    Rect none = {0, 0, 0, 0};
    if (p->state == PS_DASH) {
        *damage = 3;
        return (Rect){p->x - 6, p->y, p->w + 12, p->h};
    }
    if (p->ch == 0 && p->attack_t > 3 && p->attack_t <= 11) {
        *damage = 2;
        float w = 46;
        return (Rect){p->facing > 0 ? p->x + p->w - 4 : p->x - w + 4, p->y + p->h * 0.15f, w, p->h * 0.6f};
    }
    *damage = 0;
    return none;
}

/* ---------------------------------------------------------------- drawing */

/* ---- walk rig ------------------------------------------------------------------------------
 * The sheets have no walk cycle, so the side pose is split at the dress hem (CHAR_LEGS, found by
 * the asset pipeline) and the legs swing as two pendulums under the body. The stride advances by
 * the real step length so the planted foot does not slide, and the body drops as the legs spread. */
static float leg_len(int ch) {
    return (CHAR_FRAMES[ch][POSE_SIDE].h - CHAR_LEGS[ch].hip_y) / CHAR_STORE_SCALE;
}
static float walk_angle(const Player *p) {
    float k = clampf(fabsf(p->vx) / CHAR_DEFS[p->ch].max_speed, 0, 1);
    return 12.0f + 16.0f * k; /* degrees at full spread */
}
static float walk_step_px(const Player *p) {
    return fmaxf(6.0f, 2.0f * leg_len(p->ch) * sinf(DEG2RAD(walk_angle(p))));
}

static void draw_walk(const Player *p, float feet_x, float feet_y, u32 tint) {
    int ch = p->ch;
    short px, py;
    const SrcRect *fr = char_rect(ch, POSE_SIDE, &px, &py);
    int hip = CHAR_LEGS[ch].hip_y, lcx = CHAR_LEGS[ch].leg_cx;
    const int overlap = 4; /* leg strip starts under the hem so the joint never shows */
    SrcRect upper = {fr->x, fr->y, fr->w, hip + 2};
    SrcRect leg = {fr->x, fr->y + hip - overlap, fr->w, fr->h - (hip - overlap)};
    float base = 1.0f / CHAR_STORE_SCALE;
    float fsx = base * p->facing, fsy = base;

    float a = walk_angle(p);
    float ph = p->stride * PI_F;
    float swing = sinf(ph) * a;                         /* front leg angle, back leg = -swing */
    float L = leg_len(ch);
    float drop = L * (1.0f - cosf(DEG2RAD(swing)));     /* body sinks while legs are spread */
    float push = fabsf(cosf(ph));                       /* 1 at passing pose */
    float body_y = feet_y + 2 + drop - push * 0.8f;
    float lean = 3.0f * clampf(fabsf(p->vx) / CHAR_DEFS[ch].max_speed, 0, 1) * p->facing;

    float hx = feet_x + (lcx - px) * fsx, hy = body_y + (hip - py) * fsy;
    u32 back = RGBA(170, 160, 190, 255);
    if (tint != 0xFFFFFFFF) back = tint;
    /* back leg (darker), then front leg, then the body over the hips */
    r_sprite(&tex_char[ch], &leg, hx, hy, lcx, overlap, fsx, fsy, -swing * p->facing, 0, back);
    r_sprite(&tex_char[ch], &leg, hx, hy, lcx, overlap, fsx, fsy, swing * p->facing, 0, tint);
    float bsx = 1 + push * 0.012f, bsy = 1 - push * 0.008f;
    r_sprite(&tex_char[ch], &upper, feet_x, body_y, px, py, fsx * bsx, fsy * bsy, lean, 0, tint);
}

void player_draw(Player *p) {
    if (!p->active || p->state == PS_WAITING) return;
    const CharDef *d = &CHAR_DEFS[p->ch];
    int cx = (int)floorf(cam_x), cy = (int)floorf(cam_y);
    float feet_x = p->x + p->w / 2 - cx, feet_y = p->y + p->h - cy;

    /* shadow */
    float gy = level_ground_below(p->x + p->w / 2, p->y + p->h - 2, 220);
    if (gy >= 0 && p->state != PS_DEAD) {
        float dist = gy - (p->y + p->h);
        float s = clampf(1.0f - dist / 220.0f, 0.25f, 1.0f);
        const SrcRect *sh = sprite_rect(SPRITES_P_SHADOW);
        r_sprite(&tex_sprites, sh, feet_x, gy - cy, sh->w / 2.0f, sh->h / 2.0f, s * 0.9f, s, 0, 0, col_alpha(0xFFFFFFFF, s));
    }

    int pose = POSE_SIDE;
    bool walking = false;
    float sx = 1, sy = 1, rot = 0, offy = 0;
    bool centre_pivot = false;
    if (p->state == PS_DEAD) { pose = POSE_JUMP; rot = p->tilt * 10; centre_pivot = true; }
    else if (p->state == PS_HURT) { pose = POSE_JUMP; rot = -14 * p->facing; }
    else if (p->state == PS_RESCUE) { pose = POSE_POWER; offy = sinf(p->anim_t * 0.15f) * 3; }
    else if (p->state == PS_VICTORY) { pose = p->grounded ? POSE_POWER : POSE_JUMP; }
    else if (p->state == PS_DASH) { pose = POSE_RUN; sx = 1.18f; sy = 0.9f; rot = 6 * p->facing; }
    else if (p->attack_t > 0) { pose = POSE_ATTACK; if (p->ch == 0) offy = 0; }
    else if (p->shield || (p->ch == 1 && !p->grounded && (pads[p->id].held & BTN_POWER) && p->levitate > 0)) {
        pose = POSE_POWER;
        offy = sinf(p->anim_t * 0.12f) * 2;
    } else if (p->crouch) {
        /* the sheets have no crouch pose: poses.json can pick one (e.g. a kneeling pose), else squash the side pose */
        if (CHAR_CROUCH_POSE[p->ch] != POSE_SIDE) { pose = CHAR_CROUCH_POSE[p->ch]; }
        else { pose = POSE_SIDE; sy = 0.66f; sx = 1.08f; rot = 5 * p->facing; }
        if (fabsf(p->vx) > 0.3f) offy = -fabsf(sinf(p->stride * PI_F)) * 1.5f;
    } else if (p->swim && !p->grounded) {
        /* swimming: lean into the stroke direction, a quick squeeze on every stroke, gentle bob */
        pose = POSE_JUMP;
        float k = clampf(1 - p->stroke_t / 18.0f, 0, 1);
        rot = clampf(p->vx / (d->max_speed * 0.6f), -1, 1) * 24 + clampf(p->vy, -4, 4) * 2.5f * p->facing;
        sx = 1 + k * 0.08f;
        sy = 1 - k * 0.08f;
        offy = sinf(p->anim_t * 0.09f) * 2;
    } else if (!p->grounded) {
        pose = POSE_JUMP;
        rot = p->tilt;
        if (p->vy < 0) { sy = 1 + clampf(-p->vy * 0.012f, 0, 0.08f); sx = 2 - sy; }
    } else if (fabsf(p->vx) > 0.35f) {
        walking = true;
        pose = POSE_RUN;
        float speedk = clampf(fabsf(p->vx) / d->max_speed, 0, 1);
        offy = -fabsf(sinf(p->stride * PI_F)) * 3.5f * speedk;
        rot = p->tilt;
        /* stride squash on footfalls */
        float foot = fabsf(cosf(p->stride * PI_F));
        sy = 1 - foot * 0.04f * speedk;
        sx = 1 + foot * 0.03f * speedk;
    } else {
        float br = sinf(p->anim_t * 0.075f);
        sy = 1 + br * 0.014f;
        sx = 1 - br * 0.006f;
        rot = sinf(p->anim_t * 0.03f) * 0.8f;
    }
    sy *= 1 - p->squash;
    sx *= 1 + p->squash * 0.6f;

    short px, py;
    const SrcRect *fr = char_rect(p->ch, pose, &px, &py);
    float base = 1.0f / CHAR_STORE_SCALE;
    float fsx = base * sx * p->facing, fsy = base * sy;
    float draw_py = py, draw_y = feet_y + offy + 2;
    if (centre_pivot) { draw_py = py * 0.5f; draw_y -= fr->h * base * 0.5f; }

    /* afterimages (dash / Lara running) */
    if (p->trail_n > 1) {
        r_blend(BLEND_ADD);
        const SrcRect *rr = char_rect(p->ch, walking ? POSE_SIDE : POSE_RUN, &px, &py);
        for (int i = p->trail_n - 1; i >= 1; i--) {
            float a = 0.45f * (1 - i / 6.0f);
            r_sprite(&tex_char[p->ch], rr, p->trail_x[i] + p->w / 2 - cx, p->trail_y[i] + p->h - cy + 2, px, py, fsx, fsy, rot, 0,
                     col_alpha(RGBA(110, 190, 255, 255), a));
        }
        r_blend(BLEND_ALPHA);
    }

    /* Estela levitation glow */
    if (pose == POSE_POWER && p->ch == 1) {
        r_blend(BLEND_ADD);
        const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
        r_sprite(&tex_sprites, g, feet_x, feet_y, g->w / 2.0f, g->h / 2.0f, 2.2f, 0.7f, 0, 0, RGBA(230, 180, 255, 200));
        r_blend(BLEND_ALPHA);
    }

    bool blink = p->invuln > 0 && p->state != PS_DASH && p->state != PS_RESCUE && (p->invuln / 4) % 2 == 0;
    u32 tint = 0xFFFFFFFF;
    if (p->state == PS_HURT) tint = RGBA(255, 150, 160, 255);
    if (!blink) {
        if (walking) draw_walk(p, feet_x, feet_y, tint);
        else r_sprite(&tex_char[p->ch], fr, feet_x, draw_y, px, draw_py, fsx, fsy, rot, 0, tint);
    }

    /* Lara: crackle on attack */
    if (p->ch == 0 && p->attack_t > 0) {
        r_blend(BLEND_ADD);
        const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
        r_sprite(&tex_sprites, g, feet_x + p->facing * 34, feet_y - p->h * 0.55f, g->w / 2.0f, g->h / 2.0f, 1.6f, 1.6f, 0, 0,
                 RGBA(140, 210, 255, (u8)(p->attack_t * 14)));
        r_blend(BLEND_ALPHA);
    }

    /* Flora bubble (also used for the assist rescue) */
    if (p->shield || p->state == PS_RESCUE) {
        const SrcRect *b = sprite_rect(SPRITES_P_BUBBLE);
        float pulse = 1 + sinf(p->anim_t * 0.15f) * 0.04f;
        float sc = (p->h + 34) / (float)b->h * pulse;
        float energy = p->state == PS_RESCUE ? 1 : p->shield_energy / SHIELD_MAX;
        u32 c = p->ch == 2 ? RGBA(255, 190, 225, 255) : RGBA(190, 230, 255, 255);
        if (energy < 0.25f && (g_frame / 4) % 2) c = col_alpha(c, 0.4f);
        r_blend(BLEND_ADD);
        r_sprite(&tex_sprites, b, feet_x, feet_y - p->h / 2 + offy, b->w / 2.0f, b->h / 2.0f, sc, sc, 0, 0, c);
        r_blend(BLEND_ALPHA);
    }
}
