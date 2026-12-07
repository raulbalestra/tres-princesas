/* Mini-boss "Tronco Sombrio" - a corrupted guardian stump. Three phases:
 *   1 (100-66%): walks, STOMP -> ground shockwaves (jump over them)
 *   2 (66-33%):  + ACORN volleys, summons beetles
 *   3 (<33%):    + CHARGE across the arena (stunned when it hits the vines: double damage)
 *                + ROOTS erupting under the players (telegraphed glow)
 * Every attack is telegraphed (eyes flare, anticipation squash) so children can read it. */
#include "game.h"
#include "assets.h"
#include "audio.h"
#include "particles.h"

enum { B_DORMANT, B_ROAR, B_WALK, B_STOMP_WIND, B_STOMP_AIR, B_THROW, B_CHARGE_WIND, B_CHARGE, B_STUN, B_ROOTS, B_PHASE, B_DEAD };

static struct {
    int max_hp, phase, cycle, hurt_t;
    float ground, eyes, squash, walk_t;
} B;

void boss_init(Ent *e) {
    memset(&B, 0, sizeof B);
    B.max_hp = W.assist ? 18 : 26;
    e->hp = B.max_hp;
    e->state = B_DORMANT;
    e->dir = -1;
    B.phase = 1;
    B.ground = e->y + e->h;
}

static void set_state(Ent *e, int s) { e->state = s; e->t = 0; }

static Player *target(Ent *e) {
    float d;
    return nearest_player(e->x + e->w / 2, e->y + e->h / 2, &d);
}

static void choose_attack(Ent *e) {
    B.cycle++;
    if (B.phase == 1) { set_state(e, B_STOMP_WIND); return; }
    if (B.phase == 2) {
        if (B.cycle % 3 == 0) {
            int n = 0;
            for (int i = 0; i < W.ent_count; i++) if (W.ents[i].active && W.ents[i].type == ENT_BEETLE) n++;
            if (n < 2) {
                int b = ent_spawn(ENT_BEETLE, W.arena_l + 40 + rng_f() * (W.arena_r - W.arena_l - 80), B.ground - 200);
                if (b >= 0) { fx_leaves(W.ents[b].x, W.ents[b].y, 6); }
            }
        }
        set_state(e, (B.cycle % 2) ? B_THROW : B_STOMP_WIND);
        return;
    }
    int k = B.cycle % 3;
    set_state(e, k == 0 ? B_CHARGE_WIND : (k == 1 ? B_ROOTS : B_STOMP_WIND));
}

static void shockwaves(Ent *e) {
    float cx = e->x + e->w / 2;
    for (int d = -1; d <= 1; d += 2) {
        int s = ent_spawn(ENT_SHOCKWAVE, cx + d * 50, B.ground);
        if (s >= 0) W.ents[s].vx = d * (W.assist ? 3.6f : 4.6f);
    }
    world_shake(0.55f);
    sfx_play(SFX_BOOM, 1.0f, 0);
    fx_dust(cx - 40, B.ground, 8);
    fx_dust(cx + 40, B.ground, 8);
    for (int k = 0; k < MAX_PLAYERS; k++) input_rumble(k, 10);
}

static void contact(Ent *e) {
    Rect body = {e->x + 10, e->y + 24, e->w - 20, e->h - 24};
    for (int k = 0; k < MAX_PLAYERS; k++) {
        Player *p = &W.pl[k];
        if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING) continue;
        Rect pr = player_rect(p);
        if (!rect_overlap(pr, (Rect){e->x, e->y, e->w, e->h})) continue;
        /* stomp on the crystal crown (not while charging) */
        if (p->vy > 0.5f && p->y + p->h - p->vy * g_dt <= e->y + 30 && e->state != B_CHARGE) {
            boss_damage(e, 3, p->x + p->w / 2);
            player_bounce(p, -11.5f);
            sfx_play(SFX_STOMP, 1.0f, 0);
            continue;
        }
        if (rect_overlap(pr, body)) {
            if (p->shield) { p->vx = (p->x < e->x + e->w / 2 ? -6 : 6); continue; }
            player_hurt(p, 2, e->x + e->w / 2);
        }
    }
}

void boss_update(Ent *e) {
    if (B.hurt_t > 0) B.hurt_t--;
    B.squash = smoothf(B.squash, 0, 0.15f);
    float cx = e->x + e->w / 2;
    Player *p = target(e);
    switch (e->state) {
    case B_DORMANT:
        B.eyes = 0;
        if (W.boss_started) { set_state(e, B_ROAR); sfx_play(SFX_ROAR, 1.0f, 0); }
        return;
    case B_ROAR:
    case B_PHASE:
        B.eyes = 1;
        if ((int)e->t % 6 == 0) world_shake(0.25f);
        if ((int)e->t % 10 == 0) fx_ring(cx, e->y + 40, RGBA(190, 120, 255, 255), 160);
        if (e->state == B_PHASE) {   /* hop back towards the arena centre */
            float mid = (W.arena_l + W.arena_r) / 2;
            e->x = lerpf(e->x, mid - e->w / 2, 0.05f * g_dt);
        }
        if (e->t > 75) set_state(e, B_WALK);
        break;
    case B_WALK: {
        B.eyes = 0.6f;
        float speed = B.phase == 1 ? 0.8f : (B.phase == 2 ? 1.05f : 1.35f);
        if (W.assist) speed *= 0.8f;
        if (p) e->dir = (p->x + p->w / 2 > cx) ? 1 : -1;
        e->x += e->dir * speed * g_dt;
        B.walk_t += g_dt;
        if ((int)B.walk_t % 26 == 0) { sfx_play_at(SFX_LAND, 0.6f, cx); fx_dust(cx + e->dir * 30, B.ground, 2); }
        float wait = (W.assist ? 150 : 110) - B.phase * 15;
        if (e->t > wait) choose_attack(e);
        break;
    }
    case B_STOMP_WIND:
        B.eyes = 1;
        B.squash = 0.12f * fminf(1, e->t / 25);
        if (e->t > 34) { set_state(e, B_STOMP_AIR); e->vy = -9.5f; sfx_play(SFX_JUMP, 0.9f, 0); }
        break;
    case B_STOMP_AIR:
        e->vy += 0.6f * g_dt;
        e->y += e->vy * g_dt;
        if (p && e->vy < 0) e->x += clampf((p->x - e->x - e->w / 2 + p->w / 2) * 0.02f, -2.5f, 2.5f) * g_dt;
        if (e->y + e->h >= B.ground) {
            e->y = B.ground - e->h;
            e->vy = 0;
            B.squash = 0.25f;
            shockwaves(e);
            set_state(e, B_WALK);
        }
        break;
    case B_THROW:
        B.eyes = 1;
        if ((int)e->t == 12 || (int)e->t == 26 || (int)e->t == 40) {
            int a = ent_spawn(ENT_ACORN, cx, e->y + 10);
            if (a >= 0 && p) {
                float dx = (p->x + p->w / 2 + rng_range(-50, 50)) - cx;
                W.ents[a].vx = clampf(dx / 50.0f, -7, 7);
                W.ents[a].vy = -8.5f;
            }
            sfx_play(SFX_THROW, 0.9f, 0);
            B.squash = -0.08f;
        }
        if (e->t > 60) set_state(e, B_WALK);
        break;
    case B_CHARGE_WIND:
        B.eyes = 1;
        if (p) e->dir = (p->x + p->w / 2 > cx) ? 1 : -1;
        if ((int)e->t % 4 == 0) fx_dust(cx - e->dir * 40, B.ground, 1);
        if (e->t > (W.assist ? 60 : 45)) { set_state(e, B_CHARGE); sfx_play(SFX_ROAR, 0.7f, 0); }
        break;
    case B_CHARGE:
        e->x += e->dir * (W.assist ? 6.0f : 7.5f) * g_dt;
        if ((int)e->t % 3 == 0) fx_dust(cx - e->dir * 40, B.ground, 2);
        if (e->x < W.arena_l + 4 || e->x + e->w > W.arena_r - 4) {
            e->x = clampf(e->x, W.arena_l + 4, W.arena_r - 4 - e->w);
            set_state(e, B_STUN);
            world_shake(0.7f);
            sfx_play(SFX_BOOM, 1.0f, 0);
            fx_leaves(cx, e->y, 14);
            for (int k = 0; k < MAX_PLAYERS; k++) input_rumble(k, 14);
        }
        break;
    case B_STUN:
        B.eyes = 0.15f;
        if ((int)e->t % 8 == 0) {
            float a = e->t * 0.2f;
            particle_spawn(SPRITES_P_SPARK, cx + cosf(a) * 40, e->y + 10 + sinf(a) * 8, 0, -0.2f, 20, 12, RGBA(255, 240, 150, 255), PF_ADD | PF_SPIN);
        }
        if (e->t > (W.assist ? 150 : 110)) set_state(e, B_WALK);
        break;
    case B_ROOTS:
        B.eyes = 1;
        if ((int)e->t % 26 == 0 && e->t < 80) {
            for (int k = 0; k < MAX_PLAYERS; k++) {
                Player *pp = &W.pl[k];
                if (pp->active && pp->state != PS_DEAD) ent_spawn(ENT_ROOT, pp->x + pp->w / 2 + pp->vx * 12, B.ground);
            }
            sfx_play(SFX_SHIELD, 0.5f, 0);
        }
        if (e->t > 110) set_state(e, B_WALK);
        break;
    case B_DEAD:
        B.eyes = (int)e->t % 8 < 4 ? 1 : 0;
        if ((int)e->t % 7 == 0) {
            fx_burst(e->x + rng_f() * e->w, e->y + rng_f() * e->h, 6, RGBA(200, 140, 255, 255), 4);
            sfx_play(SFX_HIT, 0.6f, 0);
            world_shake(0.2f);
        }
        if (e->t > 110) {
            /* purification: the corruption bursts into flowers and light */
            fx_burst(cx, e->y + e->h / 2, 40, RGBA(255, 230, 160, 255), 7);
            fx_petals(cx, e->y + e->h / 2, 40);
            fx_leaves(cx, e->y + e->h / 2, 20);
            for (int k = 0; k < 3; k++) fx_ring(cx, e->y + e->h / 2, RGBA(255, 240, 210, 255), 120 + k * 60);
            sfx_play(SFX_BOOM, 1.0f, 0);
            sfx_play(SFX_SEAL, 1.0f, 0);
            world_shake(0.9f);
            world_hitstop(10);
            for (int k = 0; k < 8; k++) ent_spawn(ENT_SHARD, cx - 120 + k * 34, B.ground - 40 - (k % 2) * 30);
            ent_spawn(ENT_HEART, cx, B.ground - 20);
            W.shards_total += 8;
            e->active = false;
            W.boss_dead = true;
            W.gates_closed = false;
            world_banner(TR("Tronco Sombrio purificado!", "Shadow Stump purified!"), TR("O caminho para o portal está aberto", "The way to the portal is open"), 200);
            return;
        }
        return;
    }
    e->x = clampf(e->x, W.arena_l + 2, W.arena_r - 2 - e->w);
    if (e->state != B_DEAD && e->state != B_DORMANT) contact(e);
}

void boss_damage(Ent *e, int dmg, float from_x) {
    if (B.hurt_t > 0 || e->state == B_DORMANT || e->state == B_ROAR || e->state == B_PHASE || e->state == B_DEAD) return;
    if (e->state == B_STUN) dmg *= 2;
    e->hp -= dmg;
    e->flash = 10;
    B.hurt_t = 16;
    B.squash = 0.1f;
    float cx = e->x + e->w / 2;
    fx_sparks(cx + (from_x < cx ? -30 : 30), e->y + 60, 10, RGBA(255, 220, 160, 255), from_x < cx ? -1 : 1);
    sfx_play(SFX_HIT, 1.0f, 0);
    world_hitstop(7);
    world_shake(0.25f);
    if (e->hp <= 0) {
        e->hp = 0;
        set_state(e, B_DEAD);
        sfx_play(SFX_ROAR, 1.0f, 0);
        music_stop();
        world_hitstop(20);
        /* clear hostile projectiles */
        for (int i = 0; i < W.ent_count; i++) {
            Ent *o = &W.ents[i];
            if (o->active && (o->type == ENT_ACORN || o->type == ENT_SHOCKWAVE || o->type == ENT_ROOT || o->type == ENT_BEETLE)) {
                fx_burst(o->x + o->w / 2, o->y + o->h / 2, 4, RGBA(220, 180, 255, 255), 2);
                o->active = false;
            }
        }
        return;
    }
    int new_phase = e->hp > B.max_hp * 2 / 3 ? 1 : (e->hp > B.max_hp / 3 ? 2 : 3);
    if (new_phase != B.phase) {
        B.phase = new_phase;
        B.cycle = 0;
        set_state(e, B_PHASE);
        sfx_play(SFX_ROAR, 1.0f, 0);
        world_banner(new_phase == 2 ? TR("O Tronco se enfurece!", "The Stump is enraged!") : TR("Fúria final!", "Final fury!"), NULL, 90);
    }
}

void boss_draw(Ent *e) {
    float cx = e->x + e->w / 2 - floorf(cam_x);
    float bottom = e->y + e->h - floorf(cam_y);
    int frame = BOSS_TRONCO_IDLE;
    float sx = (e->dir > 0 ? -1 : 1), sy = 1, rot = 0, skew = 0;
    switch (e->state) {
    case B_STOMP_WIND: frame = BOSS_TRONCO_STOMP; break;
    case B_STOMP_AIR: frame = e->vy < 0 ? BOSS_TRONCO_IDLE : BOSS_TRONCO_STOMP; sy = 1.06f; break;
    case B_CHARGE_WIND: frame = BOSS_TRONCO_CHARGE; skew = sinf(e->t * 0.8f) * 3; break;
    case B_CHARGE: frame = BOSS_TRONCO_CHARGE; rot = e->dir * 6; break;
    case B_STUN: frame = BOSS_TRONCO_STOMP; rot = sinf(e->t * 0.15f) * 4; break;
    case B_WALK: skew = sinf(B.walk_t * 0.12f) * 4; sy = 1 + fabsf(sinf(B.walk_t * 0.12f)) * 0.03f; break;
    case B_DEAD: skew = sinf(e->t * 0.9f) * 5; break;
    default: skew = sinf(e->t * 0.05f) * 2; break;
    }
    sy *= 1 - B.squash;
    float sxm = sx * (1 + B.squash * 0.5f);
    const SrcRect *s = boss_rect(frame);
    float sc = 0.82f;
    /* corruption aura */
    if (e->state != B_DORMANT) {
        r_blend(BLEND_ADD);
        const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
        float pulse = 1 + sinf(e->t * 0.06f) * 0.1f;
        r_sprite(&tex_sprites, g, cx, bottom - 70, g->w / 2.0f, g->h / 2.0f, 6 * pulse, 5 * pulse, 0, 0, RGBA(140, 70, 200, 90));
        r_blend(BLEND_ALPHA);
    }
    const SrcRect *sh = sprite_rect(SPRITES_P_SHADOW);
    r_sprite(&tex_sprites, sh, cx, B.ground - floorf(cam_y), sh->w / 2.0f, sh->h / 2.0f, 3.0f, 1.6f, 0, 0, 0xFFFFFFFF);
    u32 tint = e->state == B_DORMANT ? RGBA(150, 140, 160, 255) : 0xFFFFFFFF;
    if (e->state == B_CHARGE_WIND && ((int)e->t / 4) % 2) tint = RGBA(255, 170, 170, 255);
    r_sprite(&tex_boss, s, cx, bottom + 6, s->w / 2.0f, s->h, sxm * sc, sy * sc, rot, skew, tint);
    if (e->flash > 0) {
        r_blend(BLEND_ADD);
        r_sprite(&tex_boss, s, cx, bottom + 6, s->w / 2.0f, s->h, sxm * sc, sy * sc, rot, skew, RGBA(255, 255, 255, (u8)(e->flash * 20)));
        r_blend(BLEND_ALPHA);
    }
    if (B.eyes > 0.01f) {
        const SrcRect *ey = boss_rect(BOSS_EYES);
        float eyy = bottom + 6 - (s->h - 26 - 72 - (frame == BOSS_TRONCO_STOMP ? 14 : 0)) * sy * sc;
        r_blend(BLEND_ADD);
        r_sprite(&tex_boss, ey, cx + (frame == BOSS_TRONCO_CHARGE ? 10 * -sx : 0) * sc, eyy, ey->w / 2.0f, ey->h / 2.0f, 0.8f, 0.8f, rot, 0,
                 col_alpha(RGBA(255, 230, 120, 255), B.eyes));
        r_blend(BLEND_ALPHA);
    }
}

void boss_hud(Ent *e) {
    if (!W.boss_started || W.boss_dead) return;
    float w = 360, x = SCREEN_W / 2.0f - w / 2, y = SCREEN_H - 50;
    text_draw_center(FONT_TITLE, TR("Tronco Sombrio", "Shadow Stump"), SCREEN_W / 2.0f, y - 30, 0.6f, RGBA(255, 230, 180, 255));
    r_rect(x - 3, y - 3, w + 6, 18, RGBA(30, 15, 40, 220));
    float frac = e->active ? clampf(e->hp / (float)B.max_hp, 0, 1) : 0;
    r_rect_grad(x, y, w * frac, 12, RGBA(200, 120, 255, 255), RGBA(110, 40, 170, 255));
    for (int k = 1; k < 3; k++) r_rect(x + w * k / 3.0f - 1, y, 2, 12, RGBA(255, 230, 180, 180));
}
