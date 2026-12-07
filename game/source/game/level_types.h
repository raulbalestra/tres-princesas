/* Types shared by generated level headers (tools/build_levels.py) and the game. */
#pragma once
#include <stddef.h>

/* T_WATER = shallow hazard water (drowns, bubble back); T_SWIM = deep water the princesses swim in */
enum { T_EMPTY, T_GROUND, T_STONE, T_ONEWAY, T_BRIDGE, T_THORNS, T_WATER, T_SECRET, T_SWIM };

enum {
    ENT_NONE, ENT_PLAYER, ENT_CHECKPOINT, ENT_PORTAL, ENT_SHARD, ENT_SEAL, ENT_HEART,
    ENT_BEETLE, ENT_BAT, ENT_PLANT, ENT_PLATFORM_H, ENT_PLATFORM_V, ENT_BOSS,
    ENT_GATE_L, ENT_GATE_R, ENT_SIGN, ENT_LANTERN, ENT_FLOWERS, ENT_SPRING, ENT_LILY,
    ENT_FISH, ENT_JELLY, ENT_CURRENT,
    /* runtime-only */
    ENT_SEED, ENT_STAR, ENT_FLOWERBOMB, ENT_ACORN, ENT_ROOT, ENT_SHOCKWAVE,
    ENT_TYPE_COUNT
};

typedef struct { unsigned char type; short tx, ty, arg; } LevelEnt;
typedef struct { short sprite, x, y; } LevelDeco;

enum { THEME_DAY, THEME_NIGHT, THEME_LAKE };

/* one stage, as listed in gen/levels.h (generated) */
typedef struct {
    const char *id;
    int world, stage;
    const char *world_name, *title;
    int theme, music;
    int w, h;
    const unsigned char *col, *vis;
    const LevelEnt *ents; int ent_count;
    const LevelDeco *deco; int deco_count;
    const char *signs[4];   /* per-stage sign texts (NULL = built-in controls / power hints) */
    const char *world_name_en, *title_en, *signs_en[4];   /* English (NULL = use the Portuguese text) */
} LevelDef;
/* localized level texts (g_lang from core.h) */
#define LV_WORLD(d) ((g_lang && (d)->world_name_en) ? (d)->world_name_en : (d)->world_name)
#define LV_TITLE(d) ((g_lang && (d)->title_en) ? (d)->title_en : (d)->title)
#define LV_SIGN(d, i) ((g_lang && (d)->signs_en[i]) ? (d)->signs_en[i] : (d)->signs[i])
