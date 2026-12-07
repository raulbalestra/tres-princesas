/* Save system: best results on the SD card (sd:/apps/tres-princesas/save.dat).
 * Missing SD is not an error: the game simply runs without saving. */
#include <stdio.h>
#include <sys/stat.h>
#include "scene.h"
#include "debug.h"
#include "level.h"

#ifdef PLATFORM_SDL
/* SDL/Android: the app's private storage (SDL_GetPrefPath) */
#include <SDL.h>
static char save_path[512];
#define SAVE_PATH save_path
static bool fatInitDefault(void) {
    char *dir = SDL_GetPrefPath("TresPrincesas", "TresPrincesas");
    if (!dir) return false;
    snprintf(save_path, sizeof save_path, "%ssave.dat", dir);
    SDL_free(dir);
    return true;
}
#define mkdir(p, m) ((void)0)
#define SAVE_DIR ""
#else
#include <fat.h>
#define SAVE_DIR "sd:/apps/tres-princesas"
#define SAVE_PATH SAVE_DIR "/save.dat"
#endif
#define SAVE_MAGIC 0x54505231u   /* "TPR1" */

SaveData g_save;
bool g_save_ok = false;

/* version 1 (single-stage demo) layout, migrated on load */
typedef struct {
    u32 magic;
    u16 version;
    u16 best_shards;
    u8 best_seals;
    u8 completed_with;
    u16 reserved;
    u32 best_time_frames;
} SaveDataV1;

bool save_level_unlocked(int idx) {
    if (idx <= 0) return true;
    if (idx >= SAVE_MAX_LEVELS) return false;
    return g_save.lv[idx - 1].cleared != 0;
}

/* default language before any choice is saved: the device language on Mac/Android/Linux; the Wii has no
 * Portuguese system setting, so it starts in Portuguese (change it on the title screen) */
static int lang_default(void) {
#ifdef PLATFORM_SDL
    int en = 1;
    SDL_Locale *loc = SDL_GetPreferredLocales();
    if (loc) {
        if (loc[0].language && loc[0].language[0] == 'p' && loc[0].language[1] == 't') en = 0;
        SDL_free(loc);
    }
    return en;
#else
    return 0;
#endif
}

void save_set_lang(int lang) {
    g_lang = lang ? 1 : 0;
    g_save.reserved = (u16)(g_lang + 1);
    save_write();
}

void save_init(void) {
    g_lang = lang_default();
    memset(&g_save, 0, sizeof g_save);
    g_save.magic = SAVE_MAGIC;
    g_save.version = 3;
    if (!fatInitDefault()) { netlog("save: no SD/FAT, saving disabled"); return; }
    g_save_ok = true;
    FILE *f = fopen(SAVE_PATH, "rb");
    if (!f) { netlog("save: no save file yet"); return; }
    static SaveData tmp;
    memset(&tmp, 0, sizeof tmp);
    size_t n = fread(&tmp, 1, sizeof tmp, f);
    fclose(f);
    if (n >= 8 && tmp.magic == SAVE_MAGIC && tmp.version == 3 && n == sizeof tmp) {
        g_save = tmp;
    } else if (n >= 8 && tmp.magic == SAVE_MAGIC && tmp.version == 2 && n == sizeof tmp) {
        /* v2 -> v3: the lake (1-2) was inserted after 1-1, later stages move one slot up */
        g_save = tmp;
        memmove(&g_save.lv[2], &tmp.lv[1], sizeof(SaveLevel) * (SAVE_MAX_LEVELS - 2));
        memset(&g_save.lv[1], 0, sizeof(SaveLevel));
        g_save.version = 3;
        netlog("save: migrated v2 -> v3 (lake stage inserted)");
    } else if (n >= sizeof(SaveDataV1) && tmp.magic == SAVE_MAGIC && tmp.version == 1) {
        SaveDataV1 old;
        memcpy(&old, &tmp, sizeof old);
        g_save.lv[0].cleared = old.completed_with;
        g_save.lv[0].seal_mask = (u8)((1u << (old.best_seals > 3 ? 3 : old.best_seals)) - 1);
        g_save.lv[0].best_shards = old.best_shards;
        g_save.lv[0].best_time_frames = old.best_time_frames;
        netlog("save: migrated v1 -> v2");
    }
    if (g_save.reserved == 1 || g_save.reserved == 2) g_lang = g_save.reserved - 1;
    int cleared = 0;
    for (int i = 0; i < SAVE_MAX_LEVELS; i++) cleared += g_save.lv[i].cleared != 0;
    netlog("save: loaded (%d stages cleared)", cleared);
}

bool save_write(void) {
    if (!g_save_ok) return false;
    mkdir("sd:/apps", 0777);
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_PATH, "wb");
    if (!f) { netlog("save: cannot open for writing"); return false; }
    bool ok = fwrite(&g_save, sizeof g_save, 1, f) == 1;
    fclose(f);
    netlog("save: write %s", ok ? "ok" : "FAILED");
    return ok;
}
