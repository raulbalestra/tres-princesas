/* SDL port of core/debug.c: log to the console (logcat on Android) and a small FPS overlay. */
#include <SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include "debug.h"
#include "particles.h"
#include "render.h"

static u64 frame_t0, fps_t0;
static float cpu_ms = 0, fps = 60;
static u32 fps_frames = 0;

void debug_init(void) { fps_t0 = SDL_GetTicks64(); }

void netlog(const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    SDL_Log("[%6u] %s", (unsigned)g_frame, buf);
}

void debug_frame_begin(void) { frame_t0 = SDL_GetPerformanceCounter(); }

void debug_frame_cpu_end(void) {
    cpu_ms = (float)((SDL_GetPerformanceCounter() - frame_t0) * 1000.0 / SDL_GetPerformanceFrequency());
    fps_frames++;
    u64 now = SDL_GetTicks64();
    if (now - fps_t0 >= 1000) { fps = fps_frames * 1000.0f / (now - fps_t0); fps_frames = 0; fps_t0 = now; }
}

void debug_overlay_draw(int entities) {
    if (!g_debug) return;
    r_rect(8, 8, 300, 68, RGBA(0, 0, 0, 160));
    text_printf(FONT_UI, 16, 12, 0.7f, RGBA(140, 255, 140, 255), "FPS %.1f  CPU %.2f ms", fps, cpu_ms);
    text_printf(FONT_UI, 16, 30, 0.7f, 0xFFFFFFFF, "draws %d quads %d", r_stat_draws, r_stat_quads);
    text_printf(FONT_UI, 16, 48, 0.7f, 0xFFFFFFFF, "ents %d  parts %d  %dx480  SDL", entities, particles_active(), SCREEN_W);
}
