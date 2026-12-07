#include "scene.h"
#include "game.h"
#include "render.h"

int g_selected_char = 0;
bool g_selected_assist = false;
int g_selected_level = 0;

static SceneId cur = SC_TITLE, next = SC_TITLE;
static float fade = 1.0f;
static bool switching = false;

static void enter(SceneId id) {
    cur = id;
    switch (id) {
    case SC_TITLE: title_enter(); break;
    case SC_SELECT: select_enter(); break;
    case SC_MAP: map_enter(); break;
    case SC_GAME: world_start(g_selected_char, g_selected_assist, g_selected_level); break;
    case SC_RESULTS: results_enter(); break;
    default: break;
    }
}

void scene_init(void) { enter(SC_TITLE); fade = 1.0f; }
void scene_force_game(void) { cur = SC_GAME; switching = false; }   /* test hook: world_start() already ran */

void scene_goto(SceneId id) {
    if (switching) return;
    next = id;
    switching = true;
}

void scene_update(void) {
    if (switching) {
        fade += 0.07f * g_dt;
        if (fade >= 1.0f) { fade = 1.0f; switching = false; enter(next); }
        return;
    }
    fade = fmaxf(0, fade - 0.06f * g_dt);
    switch (cur) {
    case SC_TITLE: title_update(); break;
    case SC_SELECT: select_update(); break;
    case SC_GAME:
        world_update();
        if (world_finished()) scene_goto(W.shards < 0 ? SC_MAP : SC_RESULTS);
        break;
    case SC_RESULTS: results_update(); break;
    case SC_MAP: map_update(); break;
    default: break;
    }
}

void scene_draw(void) {
    switch (cur) {
    case SC_TITLE: title_draw(); break;
    case SC_SELECT: select_draw(); break;
    case SC_GAME: world_draw(); break;
    case SC_RESULTS: results_draw(); break;
    case SC_MAP: map_draw(); break;
    default: break;
    }
    r_fade_draw(fade, RGBA(0, 0, 0, 255));
}

int scene_entities(void) { return cur == SC_GAME ? W.ent_count : 0; }
