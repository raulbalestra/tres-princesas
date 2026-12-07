/* SDL port: extra input hooks used by main_sdl.c */
#pragma once
#include <SDL.h>
#include "core.h"
void input_sdl_event(const SDL_Event *e);
void input_draw_touch(void);      /* on-screen buttons (phones), drawn over everything */
bool input_touch_mode(void);
