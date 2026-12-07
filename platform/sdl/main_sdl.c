/* As Três Princesas - SDL port entry point (Mac/PC for testing, Android APK).
 * Same game code as the Wii build; the loop runs the simulation at a fixed 60 Hz and draws every display frame. */
#include <SDL.h>
#include <stdlib.h>
#include <stdio.h>
#include "core.h"
#include "assets.h"
#include "audio.h"
#include "debug.h"
#include "input.h"
#include "input_sdl.h"
#include "render.h"
#include "scene.h"
#include "game.h"
#include <asndlib.h>

extern SDL_Renderer *g_sdl_renderer;

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }
#ifdef __ANDROID__
    Uint32 wflags = SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI;
    int ww = 0, wh = 0;
#else
    Uint32 wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    int ww = 1280, wh = 720;
#endif
    SDL_Window *win = SDL_CreateWindow("As Três Princesas", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww, wh, wflags);
    if (!win) { SDL_Log("window: %s", SDL_GetError()); return 1; }
    g_sdl_renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_sdl_renderer) { SDL_Log("renderer: %s", SDL_GetError()); return 1; }
    int ow, oh;
    SDL_GetRendererOutputSize(g_sdl_renderer, &ow, &oh);
    SCREEN_W = ((float)ow / oh >= 1.5f) ? 854 : 640;      /* same two layouts as the Wii (4:3 / 16:9) */
    SDL_RenderSetLogicalSize(g_sdl_renderer, SCREEN_W, SCREEN_H);

    r_init();
    debug_init();
    netlog("boot: As Tres Princesas (SDL) screen %dx480, output %dx%d", SCREEN_W, ow, oh);
    input_init();
    audio_init();

    r_begin_frame();
    r_rect(0, 0, SCREEN_W, SCREEN_H, RGBA(20, 10, 35, 255));
    text_draw_center(FONT_UI, "Carregando o Reino...", SCREEN_W / 2.0f, SCREEN_H / 2.0f - 10, 1.0f, RGBA(255, 230, 170, 255));
    r_end_frame();

    assets_load();
    if (getenv("TP_HIDE_CHARS"))   /* test hook: screenshots without the princesses' art (personal images) */
        for (int i = 0; i < CHAR_COUNT; i++) tex_char[i].img->format = tex_front[i].img->format = tex_portrait[i].img->format = -1;
    save_init();
    if (getenv("TP_LANG")) g_lang = atoi(getenv("TP_LANG")) ? 1 : 0;   /* test hook: 0 = pt, 1 = en (not saved) */
    rng_seed((u32)SDL_GetTicks64() | 1);
    scene_init();
    /* test hooks (no effect unless set):
     *   TP_LEVEL=<idx>[,<princess>]   start straight in a stage
     *   TP_SHOTS=<frame>,<frame>...   save build/shot_<frame>.bmp at those frames, quit after the last
     *   TP_HOLD=<buttons mask>        hold these abstract buttons (e.g. 2 = right)
     *   TP_LANG=0|1                   force Português / English for this run */
    const char *lv = getenv("TP_LEVEL"), *shots = getenv("TP_SHOTS"), *hold = getenv("TP_HOLD");
    if (lv) { int l = 0, c = 0; sscanf(lv, "%d,%d", &l, &c); world_start(c, false, l); scene_force_game(); }
    int last_shot = 0;
    if (shots) for (const char *p = shots; *p;) { int f = atoi(p); if (f > last_shot) last_shot = f; while (*p && *p != ',') p++; if (*p) p++; }

    const double step = 1.0 / 60.0;
    double acc = 0;
    Uint64 last = SDL_GetPerformanceCounter();
    bool running = true, paused_bg = false;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_APP_WILLENTERBACKGROUND) { paused_bg = true; ASND_Pause(1); }
            else if (e.type == SDL_APP_DIDENTERFOREGROUND) { paused_bg = false; ASND_Pause(0); last = SDL_GetPerformanceCounter(); }
            input_sdl_event(&e);
        }
        if (paused_bg) { SDL_Delay(50); continue; }
        Uint64 now = SDL_GetPerformanceCounter();
        acc += (double)(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (acc > step * 4) acc = step * 4;          /* after a hitch, don't fast-forward */
        bool updated = false;
        debug_frame_begin();
        while (acc >= step) {
            input_update();
            if (hold) { u32 h = (u32)atoi(hold); pads[0].pressed = h & ~pads[0].held; pads[0].held |= h; pads[0].axis_x = (h & BTN_RIGHT) ? 1.f : pads[0].axis_x; }
            if (input_any_pressed() & BTN_DEBUG) g_debug = !g_debug;
            scene_update();
            g_frame++;
            acc -= step;
            updated = true;
        }
        if (!updated) { SDL_Delay(1); continue; }
        r_begin_frame();
        scene_draw();
        input_draw_touch();
        debug_overlay_draw(scene_entities());
        debug_frame_cpu_end();
        if (shots) {
            char key[16];
            snprintf(key, sizeof key, "%u", (unsigned)g_frame);
            bool want = false;
            for (const char *p = shots; *p;) { if (atoi(p) > 0 && (u32)atoi(p) <= g_frame && (u32)atoi(p) > g_frame - 4) want = true; while (*p && *p != ',') p++; if (*p) p++; }
            static u32 shot_done = 0;
            if (want && g_frame - shot_done > 4) {
                r_flush();
                int w, h;
                SDL_GetRendererOutputSize(g_sdl_renderer, &w, &h);
                SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
                SDL_RenderSetLogicalSize(g_sdl_renderer, 0, 0);
                SDL_RenderReadPixels(g_sdl_renderer, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch);
                SDL_RenderSetLogicalSize(g_sdl_renderer, SCREEN_W, SCREEN_H);
                char path[64];
                snprintf(path, sizeof path, "build/shot_%s.bmp", key);
                SDL_SaveBMP(sf, path);
                SDL_FreeSurface(sf);
                shot_done = g_frame;
            }
            if (g_frame > (u32)last_shot) running = false;
        }
        r_end_frame();
    }
    music_stop();
    SDL_Quit();
    return 0;
}
