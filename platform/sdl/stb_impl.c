/* SDL port: single-file libraries (public domain, vendor/stb). */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#undef L
#undef C
#undef R
#include "stb_vorbis.c"
