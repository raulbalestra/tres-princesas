/* Audio: ASND mixer. Voice 0 = streamed Ogg music (oggplayer, Tremor); voices 1..15 = SFX. */
#pragma once
#include "core.h"
#include "sfx_list.h"

typedef enum { MUS_NONE = -1, MUS_TITLE, MUS_FOREST, MUS_BOSS, MUS_VICTORY, MUS_LAKE, MUS_COUNT } MusicId;

void audio_init(void);
void audio_update(void);                         /* handles music fades */
void sfx_play(int id, float vol, float pan);     /* pan -1..1 */
void sfx_play_at(int id, float vol, float world_x); /* pans/attenuates by distance to camera centre */
void music_play(MusicId m, bool loop);
void music_fade_to(MusicId m, int frames);       /* fade out current, start next */
void music_stop(void);
void music_volume(float v);                      /* master music volume 0..1 */
