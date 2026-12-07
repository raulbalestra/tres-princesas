/* Level: tile collision + rendering for the current stage (data from generated headers). */
#pragma once
#include "core.h"
#include "level_types.h"

#define TILE 32

typedef struct {
    int w, h;                       /* in tiles */
    const unsigned char *col;       /* w*h collision types */
    const unsigned char *vis;       /* w*h visual tile ids (255 = none) */
    const LevelEnt *ents; int ent_count;
    const LevelDeco *deco; int deco_count;
    float secret_alpha;             /* fades secret walls when a player is inside */
    bool secret_found;
    int water_row;                  /* first row with deep (swim) water, -1 if the stage has none */
} Level;

extern Level lvl;

int level_count(void);
const LevelDef *level_def(int idx);
void level_load(int idx);
extern int lvl_index;
int tile_at(int tx, int ty);                     /* collision type; out of bounds: solid sides, empty top, empty bottom (pit) */
static inline int tile_at_px(float x, float y) { return tile_at((int)floorf(x / TILE), (int)floorf(y / TILE)); }
bool tile_solid(int t);
float level_width_px(void);
float level_height_px(void);
void level_update(Rect *players, int n);
void level_draw_tiles(void);
void level_draw_water_front(void);   /* translucent water over the princesses (swim stages) */
bool level_in_swim(float x, float y);
void level_draw_decor(void);
/* returns y of first solid/one-way surface at or below y (for shadows), or -1 */
float level_ground_below(float x, float y, float max_dist);
