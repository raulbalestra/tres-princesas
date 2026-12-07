/* SDL port: the subset of libogc's ASND mixer API used by game/source/audio/audio.c (see audio_backend.c). */
#pragma once
#include "gccore.h"
#define VOICE_MONO_16BIT 1
#define SND_OK 0
typedef void (*ASNDVoiceCallback)(s32 voice);
void ASND_Init(void);
void ASND_Pause(s32 paused);
s32 ASND_GetFirstUnusedVoice(void);
s32 ASND_StopVoice(s32 voice);
s32 ASND_SetVoice(s32 voice, s32 format, s32 pitch, s32 delay, void *snd, s32 size_snd, s32 volume_l, s32 volume_r,
                  ASNDVoiceCallback callback);
