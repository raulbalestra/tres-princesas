#include "input.h"
#include <wiiuse/wpad.h>

PadState pads[MAX_PLAYERS];
static int rumble_left[MAX_PLAYERS];

void input_init(void) {
    WPAD_Init();
    PAD_Init();
    WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC);
    memset(pads, 0, sizeof pads);
}

static u32 map_wiimote(int chan, float *ax, bool *nun, bool *conn) {
    u32 type;
    *conn = WPAD_Probe(chan, &type) == WPAD_ERR_NONE;
    if (!*conn) return 0;
    u32 h = WPAD_ButtonsHeld(chan);
    WPADData *d = WPAD_Data(chan);
    u32 b = 0;
    *nun = d && d->exp.type == WPAD_EXP_NUNCHUK;
    if (*nun) {
        if (h & WPAD_BUTTON_LEFT) b |= BTN_LEFT;
        if (h & WPAD_BUTTON_RIGHT) b |= BTN_RIGHT;
        if (h & WPAD_BUTTON_UP) b |= BTN_UP;
        if (h & WPAD_BUTTON_DOWN) b |= BTN_DOWN;
        if (h & WPAD_BUTTON_A) b |= BTN_JUMP;
        if (h & WPAD_BUTTON_B) b |= BTN_ATTACK;
        if (h & (WPAD_NUNCHUK_BUTTON_Z | WPAD_NUNCHUK_BUTTON_C)) b |= BTN_POWER;
        if (h & WPAD_BUTTON_2) b |= BTN_JUMP;
        if (h & WPAD_BUTTON_1) b |= BTN_ATTACK;
        float mag = d->exp.nunchuk.js.mag, ang = d->exp.nunchuk.js.ang;
        if (mag > 0.2f) {
            float x = sinf(DEG2RAD(ang)) * mag, y = cosf(DEG2RAD(ang)) * mag;
            *ax = clampf(x, -1, 1);
            if (x < -0.35f) b |= BTN_LEFT;
            if (x > 0.35f) b |= BTN_RIGHT;
            if (y > 0.5f) b |= BTN_UP;
            if (y < -0.5f) b |= BTN_DOWN;
        }
    } else {
        /* sideways: physical UP points left */
        if (h & WPAD_BUTTON_UP) b |= BTN_LEFT;
        if (h & WPAD_BUTTON_DOWN) b |= BTN_RIGHT;
        if (h & WPAD_BUTTON_RIGHT) b |= BTN_UP;
        if (h & WPAD_BUTTON_LEFT) b |= BTN_DOWN;
        if (h & WPAD_BUTTON_2) b |= BTN_JUMP;
        if (h & WPAD_BUTTON_1) b |= BTN_ATTACK;
        if (h & (WPAD_BUTTON_B | WPAD_BUTTON_A)) b |= BTN_POWER;
    }
    if (h & WPAD_BUTTON_PLUS) b |= BTN_PAUSE;
    if (h & WPAD_BUTTON_MINUS) b |= BTN_DEBUG;
    if (h & WPAD_BUTTON_HOME) b |= BTN_HOME;
    return b;
}

static u32 map_gc(int chan, float *ax, bool *conn) {
    u16 h = PAD_ButtonsHeld(chan);
    s8 sx = PAD_StickX(chan), sy = PAD_StickY(chan);
    *conn = (h != 0) || sx || sy;
    u32 b = 0;
    if (h & PAD_BUTTON_LEFT) b |= BTN_LEFT;
    if (h & PAD_BUTTON_RIGHT) b |= BTN_RIGHT;
    if (h & PAD_BUTTON_UP) b |= BTN_UP;
    if (h & PAD_BUTTON_DOWN) b |= BTN_DOWN;
    if (h & PAD_BUTTON_A) b |= BTN_JUMP;
    if (h & PAD_BUTTON_B) b |= BTN_ATTACK;
    if (h & (PAD_BUTTON_X | PAD_BUTTON_Y | PAD_TRIGGER_R)) b |= BTN_POWER;
    if (h & PAD_BUTTON_START) b |= BTN_PAUSE;
    if (h & PAD_TRIGGER_Z) b |= BTN_DEBUG;
    if (sx < -40) b |= BTN_LEFT;
    if (sx > 40) b |= BTN_RIGHT;
    if (sy > 50) b |= BTN_UP;
    if (sy < -50) b |= BTN_DOWN;
    if (sx < -20 || sx > 20) *ax = clampf(sx / 80.0f, -1, 1);
    return b;
}

void input_update(void) {
    WPAD_ScanPads();
    PAD_ScanPads();
    for (int p = 0; p < MAX_PLAYERS; p++) {
        PadState *s = &pads[p];
        float ax = 0, gax = 0;
        bool nun = false, wconn = false, gconn = false;
        u32 b = map_wiimote(p, &ax, &nun, &wconn) | map_gc(p, &gax, &gconn);
        if (ax == 0) ax = gax;
        if (ax == 0) ax = (b & BTN_RIGHT ? 1.0f : 0) - (b & BTN_LEFT ? 1.0f : 0);
        s->pressed = b & ~s->held;
        s->released = s->held & ~b;
        s->held = b;
        s->axis_x = ax;
        s->nunchuk = nun;
        s->connected = wconn || gconn || p == 0;
        if (rumble_left[p] > 0 && --rumble_left[p] == 0) WPAD_Rumble(p, 0);
    }
}

u32 input_any_pressed(void) {
    u32 r = 0;
    for (int p = 0; p < MAX_PLAYERS; p++) r |= pads[p].pressed;
    return r;
}

void input_rumble(int player, int frames) {
    if (player < 0 || player >= MAX_PLAYERS) return;
    WPAD_Rumble(player, 1);
    rumble_left[player] = frames;
}
