/* SDL port of core/input.c: keyboard, game controllers and on-screen touch buttons -> the same abstract
 * buttons the Wii build produces (input.h). Player 1 = keyboard + touch + first controller,
 * player 2 = second controller (drops in like a second Wii Remote).
 *
 * Keyboard: arrows/WASD move, Space/Z/K jump, X/J attack, C/L/Shift power, Enter/Esc/P pause, Tab/F1 debug.
 * Controller: stick/D-pad move, A jump, B/X attack, Y/RB/RT power, Start pause, Back debug.
 * Touch (phones): D-pad bottom-left, Jump/Attack/Power bottom-right, pause top-right. */
#include <SDL.h>
#include <stdlib.h>
#include "input.h"
#include "render.h"
#include "assets.h"
#include "input_sdl.h"

PadState pads[MAX_PLAYERS];
static SDL_GameController *ctl[MAX_PLAYERS];
static int rumble_left[MAX_PLAYERS];

/* touch */
#define MAX_FINGERS 10
typedef struct { SDL_FingerID id; float x, y; bool on; } Finger;
static Finger fingers[MAX_FINGERS];
static bool touch_mode = false;
static bool touch_debug_tap = false;

typedef struct { float x, y, r; u32 btn; const char *label; } TouchButton;
static TouchButton tb[4];
static float dpad_x, dpad_y, dpad_r;

static void layout(void) {
    dpad_x = 105; dpad_y = SCREEN_H - 105; dpad_r = 80;
    tb[0] = (TouchButton){SCREEN_W - 92, SCREEN_H - 92, 54, BTN_JUMP, "Pular"};
    tb[1] = (TouchButton){SCREEN_W - 210, SCREEN_H - 70, 42, BTN_ATTACK, "Atacar"};
    tb[2] = (TouchButton){SCREEN_W - 160, SCREEN_H - 190, 40, BTN_POWER, "Poder"};
    tb[3] = (TouchButton){SCREEN_W - 40, 40, 28, BTN_PAUSE, "II"};
}

void input_init(void) {
    memset(pads, 0, sizeof pads);
#ifdef __ANDROID__
    touch_mode = true;
#endif
    if (getenv("TP_TOUCH")) touch_mode = true;   /* test hook: show the phone buttons on the computer */
    layout();
}

static void open_controllers(void) {
    for (int p = 0; p < MAX_PLAYERS; p++)
        if (ctl[p] && !SDL_GameControllerGetAttached(ctl[p])) { SDL_GameControllerClose(ctl[p]); ctl[p] = NULL; }
    int slot = 0;
    for (int i = 0; i < SDL_NumJoysticks() && slot < MAX_PLAYERS; i++) {
        if (!SDL_IsGameController(i)) continue;
        SDL_JoystickID jid = SDL_JoystickGetDeviceInstanceID(i);
        bool used = false;
        for (int p = 0; p < MAX_PLAYERS; p++)
            if (ctl[p] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ctl[p])) == jid) used = true;
        while (slot < MAX_PLAYERS && ctl[slot]) slot++;
        if (!used && slot < MAX_PLAYERS) ctl[slot] = SDL_GameControllerOpen(i);
    }
}

/* window (normalised 0..1) -> logical coordinates, accounting for the letterbox of SDL_RenderSetLogicalSize */
static void to_logical(float nx, float ny, float *lx, float *ly) {
    extern SDL_Renderer *g_sdl_renderer;
    int ow = 1, oh = 1;
    SDL_GetRendererOutputSize(g_sdl_renderer, &ow, &oh);
    float sc = fminf((float)ow / SCREEN_W, (float)oh / SCREEN_H);
    float offx = (ow - SCREEN_W * sc) / 2, offy = (oh - SCREEN_H * sc) / 2;
    *lx = (nx * ow - offx) / sc;
    *ly = (ny * oh - offy) / sc;
}

void input_sdl_event(const SDL_Event *e) {
    switch (e->type) {
    case SDL_CONTROLLERDEVICEADDED:
    case SDL_CONTROLLERDEVICEREMOVED:
        open_controllers();
        break;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP: {
        if (SDL_GetTouchDeviceType(e->tfinger.touchId) != SDL_TOUCH_DEVICE_DIRECT) break;   /* ignore laptop trackpads */
        touch_mode = true;
        float lx, ly;
        to_logical(e->tfinger.x, e->tfinger.y, &lx, &ly);
        int slot = -1, free_slot = -1;
        for (int i = 0; i < MAX_FINGERS; i++) {
            if (fingers[i].on && fingers[i].id == e->tfinger.fingerId) slot = i;
            if (!fingers[i].on && free_slot < 0) free_slot = i;
        }
        if (e->type == SDL_FINGERUP) { if (slot >= 0) fingers[slot].on = false; break; }
        if (slot < 0) slot = free_slot;
        if (slot < 0) break;
        if (e->type == SDL_FINGERDOWN && lx < 60 && ly < 60) touch_debug_tap = true;   /* top-left corner: debug overlay */
        fingers[slot] = (Finger){e->tfinger.fingerId, lx, ly, true};
        break;
    }
    default: break;
    }
}

static u32 touch_buttons(float *ax) {
    u32 b = 0;
    layout();
    for (int i = 0; i < MAX_FINGERS; i++) {
        Finger *f = &fingers[i];
        if (!f->on) continue;
        float dx = f->x - dpad_x, dy = f->y - dpad_y;
        if (dx * dx + dy * dy < (dpad_r * 1.7f) * (dpad_r * 1.7f) && f->x < SCREEN_W * 0.45f) {
            if (dx < -18) b |= BTN_LEFT;
            if (dx > 18) b |= BTN_RIGHT;
            if (dy < -34) b |= BTN_UP;
            if (dy > 34) b |= BTN_DOWN;
            if (fabsf(dx) > 18) *ax = clampf(dx / 50.0f, -1, 1);
            continue;
        }
        for (int k = 0; k < 4; k++) {
            float ex = f->x - tb[k].x, ey = f->y - tb[k].y, r = tb[k].r * 1.35f;
            if (ex * ex + ey * ey < r * r) b |= tb[k].btn;
        }
    }
    return b;
}

static u32 keyboard(void) {
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    u32 b = 0;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) b |= BTN_LEFT;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) b |= BTN_RIGHT;
    if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) b |= BTN_UP;
    if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) b |= BTN_DOWN;
    if (k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_K]) b |= BTN_JUMP;
    if (k[SDL_SCANCODE_X] || k[SDL_SCANCODE_J]) b |= BTN_ATTACK;
    if (k[SDL_SCANCODE_C] || k[SDL_SCANCODE_L] || k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]) b |= BTN_POWER;
    if (k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_P] || k[SDL_SCANCODE_AC_BACK]) b |= BTN_PAUSE;
    if (k[SDL_SCANCODE_TAB] || k[SDL_SCANCODE_F1]) b |= BTN_DEBUG;
    return b;
}

static u32 controller(SDL_GameController *c, float *ax) {
    if (!c) return 0;
    u32 b = 0;
#define B(x) SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_##x)
    if (B(DPAD_LEFT)) b |= BTN_LEFT;
    if (B(DPAD_RIGHT)) b |= BTN_RIGHT;
    if (B(DPAD_UP)) b |= BTN_UP;
    if (B(DPAD_DOWN)) b |= BTN_DOWN;
    if (B(A)) b |= BTN_JUMP;
    if (B(B) || B(X)) b |= BTN_ATTACK;
    if (B(Y) || B(RIGHTSHOULDER)) b |= BTN_POWER;
    if (B(START)) b |= BTN_PAUSE;
    if (B(BACK)) b |= BTN_DEBUG;
#undef B
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000) b |= BTN_POWER;
    float sx = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
    float sy = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
    if (sx < -0.4f) b |= BTN_LEFT;
    if (sx > 0.4f) b |= BTN_RIGHT;
    if (sy < -0.55f) b |= BTN_UP;
    if (sy > 0.55f) b |= BTN_DOWN;
    if (fabsf(sx) > 0.22f) *ax = clampf(sx, -1, 1);
    return b;
}

void input_update(void) {
    for (int p = 0; p < MAX_PLAYERS; p++) {
        PadState *s = &pads[p];
        float ax = 0, tax = 0;
        u32 b = controller(ctl[p], &ax);
        if (p == 0) {
            b |= keyboard() | touch_buttons(&tax);
            if (ax == 0) ax = tax;
            if (touch_debug_tap) { b |= BTN_DEBUG; touch_debug_tap = false; }
        }
        if (ax == 0) ax = (b & BTN_RIGHT ? 1.0f : 0) - (b & BTN_LEFT ? 1.0f : 0);
        s->pressed = b & ~s->held;
        s->released = s->held & ~b;
        s->held = b;
        s->axis_x = ax;
        s->nunchuk = false;
        s->connected = p == 0 || ctl[p] != NULL;
        if (rumble_left[p] > 0) rumble_left[p]--;
    }
}

u32 input_any_pressed(void) {
    u32 r = 0;
    for (int p = 0; p < MAX_PLAYERS; p++) r |= pads[p].pressed;
    return r;
}

void input_rumble(int player, int frames) {
    if (player < 0 || player >= MAX_PLAYERS) return;
    if (ctl[player]) SDL_GameControllerRumble(ctl[player], 0x6000, 0x9000, (Uint32)(frames * 16));
    rumble_left[player] = frames;
}

bool input_touch_mode(void) { return touch_mode; }

void input_draw_touch(void) {
    if (!touch_mode) return;
    layout();
    const SrcRect *glow = sprite_rect(SPRITES_P_GLOW), *ring = sprite_rect(SPRITES_P_RING), *arrow = sprite_rect(SPRITES_ARROW);
    u32 held = pads[0].held;
    /* d-pad */
    r_sprite(&tex_sprites, glow, dpad_x, dpad_y, glow->w / 2.0f, glow->h / 2.0f, dpad_r * 2.4f / glow->w, dpad_r * 2.4f / glow->h, 0, 0,
             RGBA(20, 10, 40, 110));
    r_sprite(&tex_sprites, ring, dpad_x, dpad_y, ring->w / 2.0f, ring->h / 2.0f, dpad_r * 2 / ring->w, dpad_r * 2 / ring->h, 0, 0,
             RGBA(255, 255, 255, 120));
    static const struct { float dx, dy, rot; u32 btn; } dirs[4] = {
        {1, 0, 0, BTN_RIGHT}, {-1, 0, 180, BTN_LEFT}, {0, -1, -90, BTN_UP}, {0, 1, 90, BTN_DOWN}};
    for (int i = 0; i < 4; i++) {
        bool on = held & dirs[i].btn;
        r_sprite(&tex_sprites, arrow, dpad_x + dirs[i].dx * dpad_r * 0.62f, dpad_y + dirs[i].dy * dpad_r * 0.62f, arrow->w / 2.0f,
                 arrow->h / 2.0f, on ? 1.5f : 1.2f, on ? 1.5f : 1.2f, dirs[i].rot, 0, on ? 0xFFFFFFFF : RGBA(255, 255, 255, 170));
    }
    /* action buttons */
    static const u32 cols[4] = {RGBA(120, 220, 140, 255), RGBA(255, 150, 120, 255), RGBA(190, 150, 255, 255), RGBA(255, 255, 255, 255)};
    for (int k = 0; k < 4; k++) {
        bool on = held & tb[k].btn;
        float sc = tb[k].r * 2.2f / glow->w * (on ? 0.92f : 1.0f);
        r_sprite(&tex_sprites, glow, tb[k].x, tb[k].y, glow->w / 2.0f, glow->h / 2.0f, sc, sc, 0, 0, col_alpha(cols[k], on ? 0.75f : 0.35f));
        r_sprite(&tex_sprites, ring, tb[k].x, tb[k].y, ring->w / 2.0f, ring->h / 2.0f, tb[k].r * 2 / ring->w, tb[k].r * 2 / ring->h, 0, 0,
                 col_alpha(cols[k], on ? 1.0f : 0.7f));
        float ts = k == 3 ? 0.8f : 0.72f;
        text_draw_center(FONT_UI, tb[k].label, tb[k].x, tb[k].y - text_line_h(FONT_UI) * ts / 2, ts, RGBA(255, 255, 255, on ? 255 : 210));
    }
}
