/* Input: maps Wii Remote (sideways), Wii Remote + Nunchuk and GameCube pads to abstract buttons.
 *
 * Sideways Wii Remote (D-pad on the left):  D-pad = move, 2 = jump, 1 = attack, B/A = power, + = pause
 * Wii Remote + Nunchuk:                     stick/D-pad = move, A = jump, B = attack, Z/C = power
 * GameCube pad:                             stick/D-pad = move, A = jump, B = attack, X/Y/R = power
 * '-' toggles the debug overlay (HOME returns to the Homebrew Channel).
 */
#pragma once
#include "core.h"

enum {
    BTN_LEFT = 1 << 0, BTN_RIGHT = 1 << 1, BTN_UP = 1 << 2, BTN_DOWN = 1 << 3,
    BTN_JUMP = 1 << 4, BTN_ATTACK = 1 << 5, BTN_POWER = 1 << 6, BTN_PAUSE = 1 << 7,
    BTN_DEBUG = 1 << 8, BTN_HOME = 1 << 9,
    BTN_OK = BTN_JUMP, BTN_BACK = BTN_ATTACK,
};

#define MAX_PLAYERS 2

typedef struct {
    u32 held, pressed, released;
    float axis_x;                 /* -1..1, analog when available */
    bool connected, nunchuk;
} PadState;

extern PadState pads[MAX_PLAYERS];

void input_init(void);
void input_update(void);
/* any player pressed (menus) */
u32 input_any_pressed(void);
void input_rumble(int player, int frames);
