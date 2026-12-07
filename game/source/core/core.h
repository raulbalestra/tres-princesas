/* Core: shared types, math helpers, frame timing, RNG. */
#pragma once
#include <gccore.h>
#include <grrlib.h>   /* included first so our RGBA macro wins */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SCREEN_H 480
extern int SCREEN_W;            /* 640 (4:3) or 854 (16:9 logical, squeezed into the 640 framebuffer) */
extern float g_dt;              /* frame scale: 1.0 at 60 Hz, 1.2 at 50 Hz */
extern u32 g_frame;             /* global frame counter */
extern int g_lang;              /* 0 = Português, 1 = English (saved; see save.c) */
#define TR(pt, en) (g_lang ? (en) : (pt))
extern bool g_debug;            /* debug overlay visible */

#define PI_F 3.14159265f
#define DEG2RAD(d) ((d) * (PI_F / 180.0f))
#define ARRAY_LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float signf(float v) { return v < 0 ? -1.0f : (v > 0 ? 1.0f : 0.0f); }
static inline float approachf(float v, float target, float step) {
    if (v < target) return (v + step > target) ? target : v + step;
    return (v - step < target) ? target : v - step;
}
/* frame-rate independent exponential smoothing: k = fraction per 60Hz frame */
static inline float smoothf(float v, float target, float k) { return v + (target - v) * (1.0f - powf(1.0f - k, g_dt)); }
static inline float easeOutBack(float t) { float c1 = 1.70158f, c3 = c1 + 1; float u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }
static inline float easeOutCubic(float t) { float u = 1 - t; return 1 - u * u * u; }

/* colours are 0xRRGGBBAA as GRRLIB/GX expect */
#undef RGBA
#define RGBA(r, g, b, a) ((u32)(((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a)))
static inline u32 col_alpha(u32 c, float a) { return (c & 0xFFFFFF00u) | (u32)clampf(a * (c & 0xFF), 0, 255); }
static inline u32 col_lerp(u32 a, u32 b, float t) {
    u32 r = 0;
    for (int s = 0; s < 32; s += 8) {
        float ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
        r |= ((u32)clampf(ca + (cb - ca) * t, 0, 255)) << s;
    }
    return r;
}

typedef struct { float x, y, w, h; } Rect;
static inline bool rect_overlap(Rect a, Rect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

/* xorshift RNG (deterministic, cheap) */
u32 rng_u32(void);
float rng_f(void);                      /* [0,1) */
float rng_range(float lo, float hi);
void rng_seed(u32 s);

u64 time_ms(void);
