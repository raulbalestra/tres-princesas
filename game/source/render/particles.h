/* Particles: fixed pool (no allocation at runtime), drawn from the sprites atlas. */
#pragma once
#include "core.h"

#define MAX_PARTICLES 600

typedef enum {
    PF_ADD = 1 << 0,        /* additive blend */
    PF_GRAVITY = 1 << 1,
    PF_SPIN = 1 << 2,
    PF_FLUTTER = 1 << 3,    /* leaves/petals: sine sway */
    PF_SCREEN = 1 << 4,     /* screen-space (not affected by camera) */
    PF_GROW = 1 << 5,       /* size grows instead of shrinking (rings) */
    PF_FRONT = 1 << 6,      /* drawn in the front pass */
    PF_RISE = 1 << 7,       /* air bubbles: float up with a wobble, pop at the water surface */
} ParticleFlags;

typedef struct {
    float x, y, vx, vy, life, max_life, size, rot, vrot, drag;
    u32 color;
    short sprite;
    u16 flags;
} Particle;

void particles_clear(void);
Particle *particle_spawn(int sprite, float x, float y, float vx, float vy, float life, float size, u32 color, u16 flags);
void particles_update(void);
void particles_draw(bool front);
int particles_active(void);

/* presets */
void fx_burst(float x, float y, int n, u32 color, float speed);           /* sparkly radial burst */
void fx_sparks(float x, float y, int n, u32 color, float dir);            /* impact sparks */
void fx_dust(float x, float y, int n);                                    /* landing / run dust */
void fx_leaves(float x, float y, int n);
void fx_petals(float x, float y, int n);
void fx_ring(float x, float y, u32 color, float size);
void fx_text_pop(float x, float y, u32 color);                            /* + sparkle on collect */
