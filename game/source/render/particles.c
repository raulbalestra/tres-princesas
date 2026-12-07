#include "particles.h"
#include "level.h"
#include "assets.h"
#include "render.h"

static Particle pool[MAX_PARTICLES];
static int active = 0;
static int cursor = 0;

void particles_clear(void) { memset(pool, 0, sizeof pool); active = 0; }
int particles_active(void) { return active; }

Particle *particle_spawn(int sprite, float x, float y, float vx, float vy, float life, float size, u32 color, u16 flags) {
    /* ring-buffer search for a dead slot; when the pool is full, recycle the slot at the cursor */
    int slot = cursor;
    for (int n = 0; n < MAX_PARTICLES; n++) {
        int i = (cursor + n) % MAX_PARTICLES;
        if (pool[i].life <= 0) { slot = i; break; }
    }
    cursor = (slot + 1) % MAX_PARTICLES;
    Particle *p = &pool[slot];
    *p = (Particle){x, y, vx, vy, life, life, size, rng_range(0, 360), 0, 0.98f, color, (short)sprite, flags};
    if (flags & PF_SPIN) p->vrot = rng_range(-8, 8);
    return p;
}

void particles_update(void) {
    active = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &pool[i];
        if (p->life <= 0) continue;
        active++;
        p->life -= g_dt;
        if (p->flags & PF_GRAVITY) p->vy += 0.22f * g_dt;
        if (p->flags & PF_FLUTTER) {
            p->vy = fminf(p->vy + 0.03f * g_dt, 0.9f);
            p->vx += sinf((g_frame + i * 13) * 0.08f) * 0.06f;
        }
        if (p->flags & PF_RISE) {
            p->vy = fmaxf(p->vy - 0.02f * g_dt, -1.8f);
            p->vx = sinf((g_frame + i * 17) * 0.1f) * 0.35f;
            if (lvl.water_row >= 0 && !level_in_swim(p->x, p->y - 4) && p->life > 8) p->life = 8;   /* pop at the surface */
        }
        float d = powf(p->drag, g_dt);
        p->vx *= d;
        p->vy *= d;
        p->x += p->vx * g_dt;
        p->y += p->vy * g_dt;
        p->rot += p->vrot * g_dt;
    }
}

void particles_draw(bool front) {
    for (int pass = 0; pass < 2; pass++) {
        r_blend(pass ? BLEND_ADD : BLEND_ALPHA);
        for (int i = 0; i < MAX_PARTICLES; i++) {
            Particle *p = &pool[i];
            if (p->life <= 0) continue;
            if (((p->flags & PF_ADD) != 0) != pass) continue;
            if (((p->flags & PF_FRONT) != 0) != front) continue;
            float t = p->life / p->max_life;            /* 1 -> 0 */
            const SrcRect *s = sprite_rect(p->sprite);
            float sz = (p->flags & PF_GROW) ? p->size * (1.2f - t) : p->size * (0.35f + 0.65f * t);
            float sc = sz / (float)(s->w > s->h ? s->w : s->h);
            float a = t < 0.3f ? t / 0.3f : 1.0f;
            float x = p->x, y = p->y;
            if (!(p->flags & PF_SCREEN)) { x -= cam_x; y -= cam_y; }
            if (x < -64 || x > SCREEN_W + 64 || y < -64 || y > SCREEN_H + 64) continue;
            r_sprite(&tex_sprites, s, x, y, s->w * 0.5f, s->h * 0.5f, sc, sc,
                     (p->flags & (PF_SPIN | PF_FLUTTER)) ? p->rot : 0, 0, col_alpha(p->color, a));
        }
    }
    r_blend(BLEND_ALPHA);
}

void fx_burst(float x, float y, int n, u32 color, float speed) {
    for (int i = 0; i < n; i++) {
        float a = rng_range(0, 2 * PI_F), s = rng_range(0.3f, 1.0f) * speed;
        particle_spawn(SPRITES_P_SPARK, x, y, cosf(a) * s, sinf(a) * s, rng_range(18, 36), rng_range(8, 16), color, PF_ADD | PF_SPIN);
        if (i % 2 == 0)
            particle_spawn(SPRITES_P_GLOW, x, y, cosf(a) * s * 0.5f, sinf(a) * s * 0.5f, rng_range(14, 26), rng_range(14, 26), color, PF_ADD);
    }
}

void fx_sparks(float x, float y, int n, u32 color, float dir) {
    for (int i = 0; i < n; i++) {
        float a = rng_range(-0.9f, 0.9f) + (dir < 0 ? PI_F : 0);
        float s = rng_range(2, 6);
        Particle *p = particle_spawn(SPRITES_P_SPARK, x, y, cosf(a) * s, sinf(a) * s - 1, rng_range(10, 20), rng_range(6, 12), color, PF_ADD | PF_GRAVITY);
        p->drag = 0.92f;
    }
    particle_spawn(SPRITES_P_GLOW, x, y, 0, 0, 10, 48, color, PF_ADD);
}

void fx_dust(float x, float y, int n) {
    for (int i = 0; i < n; i++) {
        Particle *p = particle_spawn(SPRITES_P_SOFT, x + rng_range(-8, 8), y - 2, rng_range(-1.4f, 1.4f), rng_range(-1.2f, -0.2f),
                                     rng_range(16, 28), rng_range(10, 18), RGBA(240, 230, 200, 150), 0);
        p->drag = 0.9f;
    }
}

void fx_leaves(float x, float y, int n) {
    for (int i = 0; i < n; i++)
        particle_spawn(SPRITES_P_LEAF, x + rng_range(-12, 12), y + rng_range(-12, 12), rng_range(-2, 2), rng_range(-3, -0.5f),
                       rng_range(40, 70), 12, 0xFFFFFFFF, PF_FLUTTER | PF_SPIN);
}

void fx_petals(float x, float y, int n) {
    for (int i = 0; i < n; i++)
        particle_spawn(SPRITES_P_PETAL, x + rng_range(-10, 10), y + rng_range(-10, 10), rng_range(-2.5f, 2.5f), rng_range(-3.5f, -0.5f),
                       rng_range(40, 80), 10, 0xFFFFFFFF, PF_FLUTTER | PF_SPIN);
}

void fx_ring(float x, float y, u32 color, float size) {
    particle_spawn(SPRITES_P_RING, x, y, 0, 0, 18, size, color, PF_ADD | PF_GROW);
}

void fx_text_pop(float x, float y, u32 color) {
    for (int i = 0; i < 5; i++)
        particle_spawn(SPRITES_P_SPARK, x + rng_range(-6, 6), y + rng_range(-6, 6), rng_range(-1, 1), rng_range(-2.5f, -1),
                       rng_range(14, 24), rng_range(8, 12), color, PF_ADD | PF_SPIN);
}
