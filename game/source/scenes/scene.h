/* Scene management: title -> select -> game -> results, with fades between them. */
#pragma once
#include "core.h"

typedef enum { SC_TITLE, SC_SELECT, SC_MAP, SC_GAME, SC_RESULTS, SC_COUNT } SceneId;

void scene_init(void);
void scene_force_game(void);
void scene_goto(SceneId id);          /* fades out, then switches */
void scene_update(void);
void scene_draw(void);
int scene_entities(void);             /* for the debug overlay */

/* individual scenes */
void title_enter(void);   void title_update(void);   void title_draw(void);
void select_enter(void);  void select_update(void);  void select_draw(void);
void results_enter(void); void results_update(void); void results_draw(void);
void map_enter(void);     void map_update(void);     void map_draw(void);

/* shared selection, set by the select screen */
extern int g_selected_char;
extern bool g_selected_assist;
extern int g_selected_level;

/* save.c */
#define SAVE_MAX_LEVELS 32
typedef struct {
    u8 cleared;                /* bitmask of princesses that finished this stage (0 = never) */
    u8 seal_mask;              /* royal seals ever collected (bits 0..2) */
    u16 best_shards;
    u32 best_time_frames;
} SaveLevel;
typedef struct {
    u32 magic;
    u16 version;               /* 3 (v2 had no lake stage at index 1) */
    u16 reserved;              /* language: 0 = not chosen, 1 = Português, 2 = English */
    SaveLevel lv[SAVE_MAX_LEVELS];
} SaveData;
extern SaveData g_save;
extern bool g_save_ok;
void save_init(void);
bool save_write(void);
void save_set_lang(int lang);
bool save_level_unlocked(int idx);
