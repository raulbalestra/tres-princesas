#include "render.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "font_ui.h"
#include "font_title.h"
#include "font_ui_png.h"
#include "font_title_png.h"

#ifdef PLATFORM_SDL
#include <SDL.h>
#include "stb_image.h"
SDL_Renderer *g_sdl_renderer = NULL;    /* created by platform/sdl/main_sdl.c */
#else
extern GXRModeObj *rmode;
#endif

#define MAX_VERTS 4096

typedef struct { float x, y; u32 c; float u, v; } Vert;
static Vert verts[MAX_VERTS];
static int nverts = 0;
static const Texture *cur_tex = NULL;
static BlendMode cur_blend = BLEND_ALPHA;
static bool batch_textured = true;

float cam_x = 0, cam_y = 0, shake_x = 0, shake_y = 0;
int r_stat_draws = 0, r_stat_quads = 0;

static Texture font_tex[2];

#ifdef PLATFORM_SDL
void r_init(void) {
    /* SCREEN_W (640 or 854) is chosen by main_sdl.c from the window shape */
    r_load_png(&font_tex[0], font_ui_png);
    r_load_png(&font_tex[1], font_title_png);
}

/* the embedded PNGs carry no length: walk the chunks up to IEND */
static size_t png_length(const u8 *p) {
    size_t off = 8;
    for (int guard = 0; guard < 100000; guard++) {
        u32 len = ((u32)p[off] << 24) | ((u32)p[off + 1] << 16) | ((u32)p[off + 2] << 8) | p[off + 3];
        bool iend = memcmp(p + off + 4, "IEND", 4) == 0;
        off += 12 + len;
        if (iend) return off;
    }
    return off;
}

bool r_load_png(Texture *t, const u8 *png) {
    int w, h, n;
    unsigned char *px = stbi_load_from_memory(png, (int)png_length(png), &w, &h, &n, 4);
    if (!px) return false;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Texture *tex = SDL_CreateTexture(g_sdl_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!tex) { stbi_image_free(px); return false; }
    SDL_UpdateTexture(tex, NULL, px, w * 4);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    stbi_image_free(px);
    t->img = calloc(1, sizeof *t->img);
    t->img->w = w;
    t->img->h = h;
    t->img->data = tex;
    t->iw = 1.0f / w;
    t->ih = 1.0f / h;
    return true;
}

void r_free(Texture *t) {
    if (t->img) { SDL_DestroyTexture((SDL_Texture *)t->img->data); free(t->img); }
    t->img = NULL;
}

static SDL_BlendMode sdl_blend(BlendMode m) { return m == BLEND_ADD ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND; }
static void apply_blend(BlendMode m) { SDL_SetRenderDrawBlendMode(g_sdl_renderer, sdl_blend(m)); }

void r_begin_frame(void) {
    SDL_SetRenderDrawColor(g_sdl_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_sdl_renderer);
    cur_tex = NULL;
    cur_blend = BLEND_ALPHA;
    apply_blend(cur_blend);
    nverts = 0;
    r_stat_draws = r_stat_quads = 0;
}

void r_flush(void) {
    if (nverts == 0) return;
    static SDL_Vertex sv[MAX_VERTS];
    static int idx[MAX_VERTS / 4 * 6];
    static bool idx_ready = false;
    if (!idx_ready) {
        for (int q = 0; q < MAX_VERTS / 4; q++) {
            int *i = &idx[q * 6];
            i[0] = q * 4; i[1] = q * 4 + 1; i[2] = q * 4 + 2; i[3] = q * 4; i[4] = q * 4 + 2; i[5] = q * 4 + 3;
        }
        idx_ready = true;
    }
    for (int i = 0; i < nverts; i++) {
        u32 c = verts[i].c;
        sv[i].position = (SDL_FPoint){verts[i].x, verts[i].y};
        sv[i].color = (SDL_Color){(Uint8)(c >> 24), (Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c};
        sv[i].tex_coord = (SDL_FPoint){verts[i].u, verts[i].v};
    }
    SDL_Texture *tex = NULL;
    if (batch_textured && cur_tex && cur_tex->img) {
        tex = (SDL_Texture *)cur_tex->img->data;
        SDL_SetTextureBlendMode(tex, sdl_blend(cur_blend));
    }
    SDL_RenderGeometry(g_sdl_renderer, tex, sv, nverts, idx, nverts / 4 * 6);
    r_stat_draws++;
    nverts = 0;
}

void r_end_frame(void) {
    r_flush();
    apply_blend(BLEND_ALPHA);
    SDL_RenderPresent(g_sdl_renderer);
}

#else
void r_init(void) {
    GRRLIB_Init();
    GRRLIB_SetAntiAliasing(true);
    /* 16:9 consoles: draw an 854-wide logical screen into the 640 framebuffer; the TV
       stretches it back, so art keeps its proportions and the player sees more level. */
    if (CONF_GetAspectRatio() == CONF_ASPECT_16_9) SCREEN_W = 854;
    if (rmode->viTVMode >> 2 == VI_PAL && rmode->xfbHeight > 480) g_dt = 1.2f;   /* 50 Hz */
    r_load_png(&font_tex[0], font_ui_png);
    r_load_png(&font_tex[1], font_title_png);
}

bool r_load_png(Texture *t, const u8 *png) {
    t->img = GRRLIB_LoadTexturePNG(png);
    if (!t->img) return false;
    t->iw = 1.0f / t->img->w;
    t->ih = 1.0f / t->img->h;
    return true;
}

void r_free(Texture *t) {
    if (t->img) GRRLIB_FreeTexture(t->img);
    t->img = NULL;
}

static void apply_blend(BlendMode m) {
    if (m == BLEND_ADD) GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    else GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void r_begin_frame(void) {
    Mtx44 proj;
    Mtx view;
    guOrtho(proj, 0, SCREEN_H, 0, SCREEN_W, 0, 1000.0f);
    GX_LoadProjectionMtx(proj, GX_ORTHOGRAPHIC);
    guMtxIdentity(view);
    guMtxTransApply(view, view, 0, 0, -100.0f);
    GX_LoadPosMtxImm(view, GX_PNMTX0);
    GX_SetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GX_SetCullMode(GX_CULL_NONE);
    cur_tex = NULL;
    cur_blend = BLEND_ALPHA;
    apply_blend(cur_blend);
    nverts = 0;
    r_stat_draws = r_stat_quads = 0;
}

void r_flush(void) {
    if (nverts == 0) return;
    if (batch_textured && cur_tex && cur_tex->img) {
        GXTexObj obj;
        GX_InitTexObj(&obj, cur_tex->img->data, cur_tex->img->w, cur_tex->img->h,
                      cur_tex->img->format, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GX_InitTexObjLOD(&obj, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GX_LoadTexObj(&obj, GX_TEXMAP0);
        GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    } else {
        GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GX_SetVtxDesc(GX_VA_TEX0, GX_NONE);
    }
    GX_Begin(GX_QUADS, GX_VTXFMT0, nverts);
    if (batch_textured) {
        for (int i = 0; i < nverts; i++) {
            GX_Position3f32(verts[i].x, verts[i].y, 0);
            GX_Color1u32(verts[i].c);
            GX_TexCoord2f32(verts[i].u, verts[i].v);
        }
    } else {
        for (int i = 0; i < nverts; i++) {
            GX_Position3f32(verts[i].x, verts[i].y, 0);
            GX_Color1u32(verts[i].c);
        }
    }
    GX_End();
    r_stat_draws++;
    nverts = 0;
}

void r_end_frame(void) {
    r_flush();
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GX_SetVtxDesc(GX_VA_TEX0, GX_NONE);
    apply_blend(BLEND_ALPHA);
    GRRLIB_Render();
}

#endif

void r_blend(BlendMode m) {
    if (m == cur_blend) return;
    r_flush();
    cur_blend = m;
    apply_blend(m);
}

static inline void need(const Texture *t, bool textured) {
    if (cur_tex != t || batch_textured != textured || nverts + 4 > MAX_VERTS) {
        r_flush();
        cur_tex = t;
        batch_textured = textured;
    }
}

void r_quad(const Texture *t, const SrcRect *s, const float xy[8], u32 color) {
    if (!t || !t->img) return;
#ifdef PLATFORM_SDL
    if (t->img->format == -1) return;   /* hidden by the TP_HIDE_CHARS test hook */
#endif
    need(t, true);
    /* half-texel inset avoids sampling neighbouring atlas cells with bilinear filtering */
    float u0 = (s->x + 0.5f) * t->iw, v0 = (s->y + 0.5f) * t->ih;
    float u1 = (s->x + s->w - 0.5f) * t->iw, v1 = (s->y + s->h - 0.5f) * t->ih;
    Vert *v = &verts[nverts];
    v[0] = (Vert){xy[0], xy[1], color, u0, v0};
    v[1] = (Vert){xy[2], xy[3], color, u1, v0};
    v[2] = (Vert){xy[4], xy[5], color, u1, v1};
    v[3] = (Vert){xy[6], xy[7], color, u0, v1};
    nverts += 4;
    r_stat_quads++;
}

void r_sprite(const Texture *t, const SrcRect *s, float x, float y, float px, float py,
              float sx, float sy, float rot, float skew, u32 color) {
    float x0 = -px * sx, x1 = (s->w - px) * sx;
    float y0 = -py * sy, y1 = (s->h - py) * sy;
    float lx[4] = {x0 + skew, x1 + skew, x1, x0};
    float ly[4] = {y0, y0, y1, y1};
    float xy[8];
    if (sx < 0) { /* keep clockwise winding irrelevant (cull none), but swap so UVs mirror correctly */ }
    if (rot != 0.0f) {
        float c = cosf(DEG2RAD(rot)), sn = sinf(DEG2RAD(rot));
        for (int i = 0; i < 4; i++) {
            xy[i * 2] = x + lx[i] * c - ly[i] * sn;
            xy[i * 2 + 1] = y + lx[i] * sn + ly[i] * c;
        }
    } else {
        for (int i = 0; i < 4; i++) { xy[i * 2] = x + lx[i]; xy[i * 2 + 1] = y + ly[i]; }
    }
    r_quad(t, s, xy, color);
}

void r_image(const Texture *t, const SrcRect *s, float x, float y, float w, float h, u32 color) {
    if (!t || !t->img) return;
    SrcRect full;
    if (!s) { full = (SrcRect){0, 0, t->img->w, t->img->h}; s = &full; }
    if (w <= 0) w = s->w;
    if (h <= 0) h = s->h;
    float xy[8] = {x, y, x + w, y, x + w, y + h, x, y + h};
    r_quad(t, s, xy, color);
}

void r_rect_grad(float x, float y, float w, float h, u32 top, u32 bottom) {
    need(NULL, false);
    Vert *v = &verts[nverts];
    v[0] = (Vert){x, y, top, 0, 0};
    v[1] = (Vert){x + w, y, top, 0, 0};
    v[2] = (Vert){x + w, y + h, bottom, 0, 0};
    v[3] = (Vert){x, y + h, bottom, 0, 0};
    nverts += 4;
    r_stat_quads++;
}

void r_rect(float x, float y, float w, float h, u32 color) { r_rect_grad(x, y, w, h, color, color); }

void r_panel(const Texture *t, const SrcRect *s, int c, float x, float y, float w, float h, u32 color) {
    float xs[4] = {x, x + c, x + w - c, x + w};
    float ys[4] = {y, y + c, y + h - c, y + h};
    short sxs[4] = {s->x, s->x + c, s->x + s->w - c, s->x + s->w};
    short sys[4] = {s->y, s->y + c, s->y + s->h - c, s->y + s->h};
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++) {
            SrcRect r = {sxs[i], sys[j], sxs[i + 1] - sxs[i], sys[j + 1] - sys[j]};
            float xy[8] = {xs[i], ys[j], xs[i + 1], ys[j], xs[i + 1], ys[j + 1], xs[i], ys[j + 1]};
            r_quad(t, &r, xy, color);
        }
}

void r_fade_draw(float amount, u32 color) {
    if (amount <= 0.001f) return;
    r_blend(BLEND_ALPHA);
    r_rect(-8, -8, SCREEN_W + 16, SCREEN_H + 16, col_alpha(color | 0xFF, clampf(amount, 0, 1)));
}

/* ---------------------------------------------------------------- text */
typedef struct {
    const FontGlyph *g;
    int count, line_h, outline;
    short lut[256];
} FontInfo;
static FontInfo fonts[2];

static void font_prepare(void) {
    static bool done = false;
    if (done) return;
    done = true;
    fonts[0] = (FontInfo){FONT_UI_GLYPHS, FONT_UI_COUNT, FONT_UI_LINE_H, FONT_UI_OUTLINE, {0}};
    fonts[1] = (FontInfo){FONT_TITLE_GLYPHS, FONT_TITLE_COUNT, FONT_TITLE_LINE_H, FONT_TITLE_OUTLINE, {0}};
    for (int f = 0; f < 2; f++) {
        for (int i = 0; i < 256; i++) fonts[f].lut[i] = -1;
        for (int i = 0; i < fonts[f].count; i++)
            if (fonts[f].g[i].code < 256) fonts[f].lut[fonts[f].g[i].code] = i;
    }
}

static int utf8_next(const char **p) {
    const unsigned char *s = (const unsigned char *)*p;
    int c = *s;
    if (c < 0x80) { *p += 1; return c; }
    if ((c & 0xE0) == 0xC0) { *p += 2; return ((c & 0x1F) << 6) | (s[1] & 0x3F); }
    if ((c & 0xF0) == 0xE0) { *p += 3; return ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F); }
    *p += 1;
    return '?';
}

static const FontGlyph *glyph(FontInfo *fi, int code) {
    if (code < 256) {
        int i = fi->lut[code];
        return i >= 0 ? &fi->g[i] : &fi->g[fi->lut['?']];
    }
    for (int i = 0; i < fi->count; i++)
        if (fi->g[i].code == code) return &fi->g[i];
    return &fi->g[fi->lut['?']];
}

int text_line_h(FontId f) { font_prepare(); return fonts[f].line_h - fonts[f].outline * 2; }

float text_width(FontId f, const char *s, float scale) {
    font_prepare();
    float w = 0;
    while (*s) {
        int c = utf8_next(&s);
        if (c == '\n') break;
        w += glyph(&fonts[f], c)->adv * scale;
    }
    return w;
}

void text_draw(FontId f, const char *s, float x, float y, float scale, u32 color) {
    font_prepare();
    FontInfo *fi = &fonts[f];
    float cx = x;
    int ol = fi->outline + 1;
    while (*s) {
        int c = utf8_next(&s);
        if (c == '\n') { cx = x; y += text_line_h(f) * scale; continue; }
        const FontGlyph *g = glyph(fi, c);
        if (c != ' ') {
            SrcRect r = {g->x, g->y, g->w, fi->line_h};
            r_image(&font_tex[f], &r, cx - ol * scale, y - ol * scale, g->w * scale, fi->line_h * scale, color);
        }
        cx += g->adv * scale;
    }
}

void text_draw_center(FontId f, const char *s, float cx, float y, float scale, u32 color) {
    text_draw(f, s, cx - text_width(f, s, scale) * 0.5f, y, scale, color);
}

void text_printf(FontId f, float x, float y, float scale, u32 color, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    text_draw(f, buf, x, y, scale, color);
}

float text_draw_wrapped(FontId f, const char *s, float x, float y, float max_w, float scale, u32 color, bool center) {
    char line[256];
    float y0 = y;
    while (*s) {
        /* take words until the line is full */
        int len = 0, last_space = -1;
        const char *p = s;
        while (*p && *p != '\n' && len < 250) {
            if (*p == ' ') last_space = len;
            line[len++] = *p++;
            line[len] = 0;
            if (text_width(f, line, scale) > max_w && last_space > 0) {
                len = last_space;
                p = s + last_space + 1;
                break;
            }
        }
        line[len] = 0;
        if (center) text_draw_center(f, line, x + max_w / 2, y, scale, color);
        else text_draw(f, line, x, y, scale, color);
        y += text_line_h(f) * scale + 2;
        if (*p == '\n') p++;
        s = p;
    }
    return y - y0;
}
