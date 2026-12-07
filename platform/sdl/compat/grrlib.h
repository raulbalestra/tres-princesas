/* SDL port: stands in for GRRLIB. A texture is an SDL_Texture plus its size (same field names). */
#pragma once
#include "gccore.h"
typedef struct { u32 w, h; int format; void *data; /* SDL_Texture* */ } GRRLIB_texImg;
