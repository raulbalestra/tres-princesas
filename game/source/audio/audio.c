#include "audio.h"
#include <asndlib.h>
#include "oggplayer.h"
#include "render.h"

#include "mus_title_ogg.h"
#include "mus_forest_ogg.h"
#include "mus_boss_ogg.h"
#include "mus_victory_ogg.h"
#include "mus_lake_ogg.h"

/* SFX table generated from tools/build_audio.py: one embedded .pcm per entry */
#define X(name) extern const u8 sfx_##name##_pcm[]; extern const u8 sfx_##name##_pcm_end[];
SFX_TABLE(X)
#undef X

typedef struct { const u8 *data; u32 size; } Sample;
static Sample samples[SFX_COUNT];

static const struct { const u8 *data; const size_t *size; } music[MUS_COUNT] = {
    {mus_title_ogg, &mus_title_ogg_size},
    {mus_forest_ogg, &mus_forest_ogg_size},
    {mus_boss_ogg, &mus_boss_ogg_size},
    {mus_victory_ogg, &mus_victory_ogg_size},
    {mus_lake_ogg, &mus_lake_ogg_size},
};

static MusicId cur_music = MUS_NONE, next_music = MUS_NONE;
static bool next_loop = true;
static float fade = 1.0f, fade_step = 0, master = 0.85f;
static int last_voice = 1;

void audio_init(void) {
    ASND_Init();
    ASND_Pause(0);
    int i = 0;
#define X(name) samples[i++] = (Sample){sfx_##name##_pcm, (u32)(sfx_##name##_pcm_end - sfx_##name##_pcm)};
    SFX_TABLE(X)
#undef X
}

static void apply_music_volume(void) { SetVolumeOgg((int)(255 * master * fade)); }

void sfx_play(int id, float vol, float pan) {
    if (id < 0 || id >= SFX_COUNT) return;
    int v = ASND_GetFirstUnusedVoice();
    if (v < 1) {               /* all busy (or only voice 0 free): steal round-robin among SFX voices */
        last_voice = last_voice % 15 + 1;
        v = last_voice;
        ASND_StopVoice(v);
    }
    vol = clampf(vol, 0, 1);
    pan = clampf(pan, -1, 1);
    int l = (int)(255 * vol * (pan > 0 ? 1 - pan * 0.7f : 1));
    int r = (int)(255 * vol * (pan < 0 ? 1 + pan * 0.7f : 1));
    ASND_SetVoice(v, VOICE_MONO_16BIT, SFX_RATE, 0, (void *)samples[id].data, samples[id].size, l, r, NULL);
}

void sfx_play_at(int id, float vol, float wx) {
    float cx = cam_x + SCREEN_W * 0.5f;
    float d = (wx - cx) / (SCREEN_W * 0.5f);
    float att = clampf(1.4f - fabsf(d) * 0.5f, 0, 1);
    if (att <= 0.02f) return;
    sfx_play(id, vol * att, d * 0.8f);
}

void music_play(MusicId m, bool loop) {
    StopOgg();
    cur_music = m;
    fade = 1.0f;
    fade_step = 0;
    next_music = MUS_NONE;
    if (m == MUS_NONE) return;
    PlayOgg(music[m].data, *music[m].size, 0, loop ? OGG_INFINITE_TIME : OGG_ONE_TIME);
    apply_music_volume();
}

void music_fade_to(MusicId m, int frames) {
    if (m == cur_music && fade_step >= 0) return;
    next_music = m;
    next_loop = (m != MUS_VICTORY);
    fade_step = -1.0f / (frames > 0 ? frames : 1);
    if (cur_music == MUS_NONE) { fade = 0; }
}

void music_stop(void) { StopOgg(); cur_music = MUS_NONE; }

void music_volume(float v) { master = clampf(v, 0, 1); apply_music_volume(); }

void audio_update(void) {
    if (fade_step < 0) {
        fade += fade_step * g_dt;
        if (fade <= 0) {
            fade = 1.0f;
            fade_step = 0;
            music_play(next_music, next_loop);
            return;
        }
        apply_music_volume();
    }
}
