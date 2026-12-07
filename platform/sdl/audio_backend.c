/* SDL port: software mixer behind the ASND + oggplayer API that audio.c uses on the Wii.
 * 16 voices of 16-bit big-endian mono PCM (the same .pcm files as the Wii) + one streamed Ogg music voice
 * decoded with stb_vorbis, mixed to 44.1 kHz stereo in the SDL audio callback. */
#include <SDL.h>
#include "asndlib.h"
#include "oggplayer.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#define OUT_RATE 44100
#define VOICES 16

typedef struct {
    const u8 *data;          /* big-endian int16 */
    int frames;
    double pos, step;
    float vl, vr;
    bool on;
} Voice;

static SDL_AudioDeviceID dev = 0;
static Voice voices[VOICES];

/* music */
static stb_vorbis *mus = NULL;
static int mus_ch = 2, mus_rate = 32000;
static bool mus_loop = true;
static float mus_vol = 1.0f;
static short mus_buf[4096 * 2];
static int mus_buf_frames = 0;
static double mus_pos = 0;             /* fractional read position in mus_buf (source frames) */

static inline float pcm_be(const u8 *d, int i) { return (s16)((d[i * 2] << 8) | d[i * 2 + 1]) * (1.0f / 32768.0f); }

static bool mus_refill(void) {
    if (!mus) return false;
    int n = stb_vorbis_get_samples_short_interleaved(mus, 2, mus_buf, 4096 * 2);
    if (n == 0 && mus_loop) {
        stb_vorbis_seek_start(mus);
        n = stb_vorbis_get_samples_short_interleaved(mus, 2, mus_buf, 4096 * 2);
    }
    mus_buf_frames = n;
    return n > 0;
}

static void callback(void *ud, Uint8 *stream, int len) {
    (void)ud;
    float *out = (float *)stream;
    int frames = len / (int)(sizeof(float) * 2);
    memset(out, 0, len);
    /* music, resampled from the Ogg rate */
    if (mus) {
        double step = (double)mus_rate / OUT_RATE;
        for (int i = 0; i < frames; i++) {
            while ((int)mus_pos >= mus_buf_frames) {
                mus_pos -= mus_buf_frames;
                if (!mus_refill()) { stb_vorbis_close(mus); mus = NULL; break; }
            }
            if (!mus) break;
            int k = (int)mus_pos;
            out[i * 2] += mus_buf[k * 2] * (1.0f / 32768.0f) * mus_vol;
            out[i * 2 + 1] += mus_buf[k * 2 + 1] * (1.0f / 32768.0f) * mus_vol;
            mus_pos += step;
        }
    }
    for (int v = 0; v < VOICES; v++) {
        Voice *vc = &voices[v];
        if (!vc->on) continue;
        for (int i = 0; i < frames; i++) {
            int k = (int)vc->pos;
            if (k >= vc->frames) { vc->on = false; break; }
            float s = pcm_be(vc->data, k);
            out[i * 2] += s * vc->vl;
            out[i * 2 + 1] += s * vc->vr;
            vc->pos += vc->step;
        }
    }
    for (int i = 0; i < frames * 2; i++) {      /* soft clip */
        float x = out[i];
        out[i] = x > 1 ? 1 : (x < -1 ? -1 : x);
    }
}

void ASND_Init(void) {
    if (dev) return;
    SDL_AudioSpec want = {0}, have;
    want.freq = OUT_RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = callback;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!dev) SDL_Log("audio: cannot open device: %s", SDL_GetError());
}

void ASND_Pause(s32 paused) { if (dev) SDL_PauseAudioDevice(dev, paused); }

s32 ASND_GetFirstUnusedVoice(void) {
    for (int v = 1; v < VOICES; v++) if (!voices[v].on) return v;
    return -1;
}

s32 ASND_StopVoice(s32 voice) {
    if (voice < 0 || voice >= VOICES) return -1;
    SDL_LockAudioDevice(dev);
    voices[voice].on = false;
    SDL_UnlockAudioDevice(dev);
    return SND_OK;
}

s32 ASND_SetVoice(s32 voice, s32 format, s32 pitch, s32 delay, void *snd, s32 size_snd, s32 volume_l, s32 volume_r,
                  ASNDVoiceCallback cb) {
    (void)format; (void)delay; (void)cb;
    if (voice < 0 || voice >= VOICES) return -1;
    SDL_LockAudioDevice(dev);
    voices[voice] = (Voice){(const u8 *)snd, size_snd / 2, 0, (double)pitch / OUT_RATE, volume_l / 255.0f, volume_r / 255.0f, true};
    SDL_UnlockAudioDevice(dev);
    return SND_OK;
}

int PlayOgg(const void *buffer, s32 len, int time_pos, int mode) {
    (void)time_pos;
    SDL_LockAudioDevice(dev);
    if (mus) stb_vorbis_close(mus);
    int err = 0;
    mus = stb_vorbis_open_memory((const unsigned char *)buffer, len, &err, NULL);
    if (mus) {
        stb_vorbis_info info = stb_vorbis_get_info(mus);
        mus_ch = info.channels;
        mus_rate = (int)info.sample_rate;
        mus_loop = mode == OGG_INFINITE_TIME;
        mus_buf_frames = 0;
        mus_pos = 0;
    }
    SDL_UnlockAudioDevice(dev);
    return mus ? 0 : -1;
}

void StopOgg(void) {
    SDL_LockAudioDevice(dev);
    if (mus) stb_vorbis_close(mus);
    mus = NULL;
    SDL_UnlockAudioDevice(dev);
}

void SetVolumeOgg(int volume) { mus_vol = volume / 255.0f; }

int StatusOgg(void) { return mus ? OGG_STATUS_RUNNING : OGG_STATUS_EOF; }
