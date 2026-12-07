/* As Três Princesas - O Reino Perdido
 * Entry point: subsystem init and the fixed 60 Hz main loop (vsync-locked). */
#include <stdlib.h>
#include "core.h"
#include "assets.h"
#include "audio.h"
#include "debug.h"
#include "input.h"
#include "render.h"
#include "scene.h"

static volatile bool reset_pressed = false, power_pressed = false;
static void on_reset(u32 irq, void *ctx) { (void)irq; (void)ctx; reset_pressed = true; }
static void on_power(void) { power_pressed = true; }

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    r_init();
    debug_init();
    netlog("boot: As Tres Princesas rev %s, screen %dx480, dt %.2f", GAME_REV, SCREEN_W, g_dt);
    input_init();
    audio_init();
    SYS_SetResetCallback(on_reset);
    SYS_SetPowerCallback(on_power);

    /* quick loading frame so the TV is never blank for long */
    r_begin_frame();
    r_rect(0, 0, SCREEN_W, SCREEN_H, RGBA(20, 10, 35, 255));
    text_draw_center(FONT_UI, "Carregando o Reino...", SCREEN_W / 2.0f, SCREEN_H / 2.0f - 10, 1.0f, RGBA(255, 230, 170, 255));
    r_end_frame();

    assets_load();
    save_init();
    rng_seed((u32)time_ms());
    scene_init();

    while (1) {
        debug_frame_begin();
        input_update();
        if (input_any_pressed() & BTN_HOME || reset_pressed) break;
        if (power_pressed) { SYS_ResetSystem(SYS_POWEROFF, 0, 0); }
        if (input_any_pressed() & BTN_DEBUG) g_debug = !g_debug;

        scene_update();

        r_begin_frame();
        scene_draw();
        debug_overlay_draw(scene_entities());
        debug_frame_cpu_end();
        r_end_frame();
        g_frame++;
    }

    music_stop();
    GRRLIB_Exit();
    exit(0);   /* returns to the Homebrew Channel */
    return 0;
}
