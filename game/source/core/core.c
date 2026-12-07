#include "core.h"
#ifdef PLATFORM_SDL
#include <SDL.h>
#else
#include <ogc/lwp_watchdog.h>
#endif

int SCREEN_W = 640;
float g_dt = 1.0f;
u32 g_frame = 0;
bool g_debug = GAME_DEBUG;
int g_lang = 0;

static u32 rng_state = 0x9E3779B9u;

void rng_seed(u32 s) { rng_state = s ? s : 0x9E3779B9u; }

u32 rng_u32(void) {
    u32 x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng_state = x;
}

float rng_f(void) { return (rng_u32() >> 8) * (1.0f / 16777216.0f); }
float rng_range(float lo, float hi) { return lo + (hi - lo) * rng_f(); }

#ifdef PLATFORM_SDL
u64 time_ms(void) { return SDL_GetTicks64(); }
#else
u64 time_ms(void) { return ticks_to_millisecs(gettime()); }
#endif
