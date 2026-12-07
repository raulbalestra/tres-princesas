/* No-op renderer/audio/input/assets for running gameplay headless on the host. */
#include <stdio.h>
#include <stdarg.h>
#include <sys/time.h>
#include "core.h"
#include "render.h"
#include "audio.h"
#include "input.h"
#include "assets.h"
#include "debug.h"

int SCREEN_W = 640; float g_dt = 1.0f; int g_lang = 0;
u32 g_frame = 0; bool g_debug = false;
static u32 rs = 0x12345678u;
void rng_seed(u32 s) { rs = s ? s : 1; }
u32 rng_u32(void) { u32 x = rs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return rs = x; }
float rng_f(void) { return (rng_u32() >> 8) * (1.0f / 16777216.0f); }
float rng_range(float lo, float hi) { return lo + (hi - lo) * rng_f(); }
u64 time_ms(void) { struct timeval tv; gettimeofday(&tv, 0); return tv.tv_sec * 1000ull + tv.tv_usec / 1000; }

float cam_x, cam_y, shake_x, shake_y; int r_stat_draws, r_stat_quads;
static GRRLIB_texImg dummy_img = {512, 512, 0, 0};
Texture tex_sprites = {&dummy_img, 1, 1}, tex_boss = {&dummy_img, 1, 1}, tex_tiles = {&dummy_img, 1, 1}, tex_logo = {&dummy_img, 1, 1}, tex_logo_en = {&dummy_img, 1, 1};
Texture tex_bg[BG_COUNT], tex_char[CHAR_COUNT], tex_front[CHAR_COUNT], tex_portrait[CHAR_COUNT];
static SrcRect dummy = {0, 0, 16, 16};
void assets_load(void) {
    for (int i = 0; i < BG_COUNT; i++) tex_bg[i] = tex_sprites;
    for (int i = 0; i < CHAR_COUNT; i++) tex_char[i] = tex_front[i] = tex_portrait[i] = tex_sprites;
}
const SrcRect *sprite_rect(int id) { (void)id; return &dummy; }
const SrcRect *boss_rect(int id) { (void)id; return &dummy; }
const SrcRect *char_rect(int c, int p, short *px, short *py) { (void)c; (void)p; if (px) *px = 8; if (py) *py = 16; return &dummy; }

void r_blend(BlendMode m) { (void)m; } void r_flush(void) {}
void r_quad(const Texture *t, const SrcRect *s, const float xy[8], u32 c) { (void)t; (void)s; (void)xy; (void)c; r_stat_quads++; }
void r_sprite(const Texture *t, const SrcRect *s, float x, float y, float px, float py, float sx, float sy, float rot, float skew, u32 c) {
    (void)t; (void)s; (void)x; (void)y; (void)px; (void)py; (void)sx; (void)sy; (void)rot; (void)skew; (void)c; r_stat_quads++; }
void r_image(const Texture *t, const SrcRect *s, float x, float y, float w, float h, u32 c) { (void)t; (void)s; (void)x; (void)y; (void)w; (void)h; (void)c; }
void r_rect(float x, float y, float w, float h, u32 c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void r_rect_grad(float x, float y, float w, float h, u32 a, u32 b) { (void)x; (void)y; (void)w; (void)h; (void)a; (void)b; }
void r_panel(const Texture *t, const SrcRect *s, int c, float x, float y, float w, float h, u32 col) { (void)t; (void)s; (void)c; (void)x; (void)y; (void)w; (void)h; (void)col; }
void r_fade_draw(float a, u32 c) { (void)a; (void)c; }
void text_draw(FontId f, const char *s, float x, float y, float sc, u32 c) { (void)f; (void)s; (void)x; (void)y; (void)sc; (void)c; }
float text_width(FontId f, const char *s, float sc) { (void)f; return strlen(s) * 10 * sc; }
void text_draw_center(FontId f, const char *s, float cx, float y, float sc, u32 c) { (void)f; (void)s; (void)cx; (void)y; (void)sc; (void)c; }
void text_printf(FontId f, float x, float y, float sc, u32 c, const char *fmt, ...) { (void)f; (void)x; (void)y; (void)sc; (void)c; (void)fmt; }
int text_line_h(FontId f) { (void)f; return 20; }
float text_draw_wrapped(FontId f, const char *s, float x, float y, float w, float sc, u32 c, bool ce) { (void)f; (void)s; (void)x; (void)y; (void)w; (void)sc; (void)c; (void)ce; return 20; }

int sfx_counts[SFX_COUNT];
void audio_init(void) {} void audio_update(void) {}
void sfx_play(int id, float v, float p) { (void)v; (void)p; if (id >= 0 && id < SFX_COUNT) sfx_counts[id]++; }
void sfx_play_at(int id, float v, float x) { (void)x; sfx_play(id, v, 0); }
void music_play(MusicId m, bool l) { (void)m; (void)l; } void music_fade_to(MusicId m, int f) { (void)m; (void)f; }
void music_stop(void) {} void music_volume(float v) { (void)v; }

PadState pads[MAX_PLAYERS];
void input_rumble(int p, int f) { (void)p; (void)f; }
u32 input_any_pressed(void) { return pads[0].pressed | pads[1].pressed; }
void netlog(const char *fmt, ...) { (void)fmt; }
