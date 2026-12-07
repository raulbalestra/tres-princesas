/* Title, princess select and stage results screens. */
#include <stdio.h>
#include "scene.h"
#include "assets.h"
#include "audio.h"
#include "game.h"
#include "particles.h"

static float t_scene = 0;

/* ---------------------------------------------------------------- shared backdrop */
static void backdrop(float scroll, float dim) {
    world_parallax_menu();
    cam_x = scroll;
    cam_y = 96;
    world_draw_parallax();
    /* a strip of grass ground at the bottom */
    for (float x = -fmodf(scroll, 32.0f); x < SCREEN_W; x += 32) {
        SrcRect top = {(1 | 2 | 4 | 8) % 8 * 32, 0, 32, 32};
        top = (SrcRect){(2 | 4 | 8) % 8 * 32, (2 | 4 | 8) / 8 * 32, 32, 32};
        SrcRect fill = {(1 | 2 | 4 | 8) % 8 * 32, (1 | 2 | 4 | 8) / 8 * 32, 32, 32};
        r_image(&tex_tiles, &top, x, SCREEN_H - 64, 32, 32, 0xFFFFFFFF);
        r_image(&tex_tiles, &fill, x, SCREEN_H - 32, 32, 32, 0xFFFFFFFF);
    }
    if (dim > 0) r_rect(0, 0, SCREEN_W, SCREEN_H, RGBA(20, 10, 40, (u8)(dim * 255)));
}

static void ambient_screen(void) {
    if (g_frame % 6 == 0) {
        Particle *p = particle_spawn(SPRITES_P_GLOW, rng_range(0, SCREEN_W), rng_range(100, SCREEN_H - 60), rng_range(-0.3f, 0.3f), rng_range(-0.5f, 0),
                                     rng_range(90, 150), rng_range(10, 18), RGBA(230, 255, 160, 255), PF_ADD | PF_FLUTTER | PF_SCREEN);
        p->drag = 0.995f;
    }
    if (g_frame % 20 == 0)
        particle_spawn(SPRITES_P_PETAL, rng_range(0, SCREEN_W), -10, rng_range(-0.5f, 0.5f), 0.8f, 400, 10, 0xFFFFFFFF, PF_FLUTTER | PF_SPIN | PF_SCREEN);
}

static void draw_front(int ch, float cx, float bottom, float scale, float bounce, u32 color) {
    const Texture *t = &tex_front[ch];
    SrcRect s = {0, 0, t->img->w, t->img->h};
    float br = sinf((g_frame + ch * 40) * 0.05f);
    r_sprite(t, &s, cx, bottom - bounce, s.w / 2.0f, s.h, scale * (1 - br * 0.006f), scale * (1 + br * 0.012f), 0, 0, color);
}

#ifdef PLATFORM_SDL
bool input_touch_mode(void);
#endif
static void prompt(const char *txt, float y) {
    float a = 0.55f + 0.45f * sinf(g_frame * 0.08f);
#ifdef PLATFORM_SDL
    /* phone / computer: no Wii button icons */
    char buf[128];
    snprintf(buf, sizeof buf, "%s: %s", input_touch_mode() ? TR("Toque em Pular", "Tap Jump") : TR("Espaço ou Enter", "Space or Enter"), txt);
    text_draw_center(FONT_UI, buf, SCREEN_W / 2.0f, y, 1.0f, col_alpha(0xFFFFFFFF, a));
    return;
#endif
    const SrcRect *b2 = sprite_rect(SPRITES_BTN_2), *ba = sprite_rect(SPRITES_BTN_A);
    float w = text_width(FONT_UI, txt, 1.0f) + 70;
    float x = SCREEN_W / 2.0f - w / 2;
    r_image(&tex_sprites, b2, x, y + 2, 0, 0, col_alpha(0xFFFFFFFF, a));
    r_image(&tex_sprites, ba, x + 28, y + 2, 0, 0, col_alpha(0xFFFFFFFF, a));
    text_draw(FONT_UI, txt, x + 64, y, 1.0f, col_alpha(0xFFFFFFFF, a));
}

/* ---------------------------------------------------------------- title */
void title_enter(void) {
    t_scene = 0;
    particles_clear();
    music_fade_to(MUS_TITLE, 20);
}

void title_update(void) {
    t_scene += g_dt;
    audio_update();
    ambient_screen();
    particles_update();
    if (t_scene > 30 && (input_any_pressed() & (BTN_LEFT | BTN_RIGHT))) {   /* language */
        save_set_lang(!g_lang);
        sfx_play(SFX_MENU_MOVE, 1.0f, 0);
    }
    if (t_scene > 30 && (input_any_pressed() & (BTN_OK | BTN_PAUSE | BTN_POWER))) {
        sfx_play(SFX_MENU_OK, 1.0f, 0);
        fx_burst(SCREEN_W / 2.0f, 200, 1, 0, 0);
        scene_goto(SC_SELECT);
    }
}

void title_draw(void) {
    backdrop(t_scene * 0.6f, 0.0f);
    particles_draw(false);
    /* princesses on the meadow */
    float base = SCREEN_H - 58;
    float sp = SCREEN_W * 0.2f;
    r_blend(BLEND_ADD);
    const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
    for (int i = 0; i < 3; i++)
        r_sprite(&tex_sprites, g, SCREEN_W / 2.0f + (i - 1) * sp, base - 90, g->w / 2.0f, g->h / 2.0f, 6, 7, 0, 0, col_alpha(CHAR_DEFS[i].color, 0.35f));
    r_blend(BLEND_ALPHA);
    const SrcRect *sh = sprite_rect(SPRITES_P_SHADOW);
    int order[3] = {0, 1, 2};
    for (int k = 0; k < 3; k++) {
        int i = order[k];
        float x = SCREEN_W / 2.0f + (i - 1) * sp;
        r_sprite(&tex_sprites, sh, x, base, sh->w / 2.0f, sh->h / 2.0f, 2.2f, 1.5f, 0, 0, 0xFFFFFFFF);
        float intro = clampf((t_scene - 20 - i * 12) / 25.0f, 0, 1);
        draw_front(i, x, base + 4 + (1 - easeOutBack(intro)) * 40, 0.92f, 0, col_alpha(0xFFFFFFFF, intro));
    }
    /* logo */
    float li = clampf(t_scene / 40.0f, 0, 1);
    const Texture *lg = g_lang ? &tex_logo_en : &tex_logo;
    SrcRect ls = {0, 0, lg->img->w, lg->img->h};
    float bob = sinf(g_frame * 0.03f) * 4;
    float ls_scale = 0.8f + 0.2f * easeOutBack(li);
    r_sprite(lg, &ls, SCREEN_W / 2.0f, 112 + bob, ls.w / 2.0f, ls.h / 2.0f, ls_scale, ls_scale, 0, 0, col_alpha(0xFFFFFFFF, li));
    if (g_frame % 14 == 0)
        particle_spawn(SPRITES_P_SPARK, SCREEN_W / 2.0f + rng_range(-220, 220), 112 + rng_range(-70, 70), 0, -0.2f, 30, rng_range(10, 18),
                       RGBA(255, 240, 200, 255), PF_ADD | PF_SPIN | PF_SCREEN | PF_FRONT);
    particles_draw(true);
    if (t_scene > 60) prompt(TR("Pressione para começar", "Press to start"), 222);
    if (t_scene > 60) text_draw(FONT_UI, g_lang ? "<  English  >" : "<  Português  >", 18, 12, 0.7f, RGBA(255, 236, 170, 230));
    text_draw_center(FONT_UI, TR("Mundo 1 — Floresta Encantada   •   v0.2", "World 1 — Enchanted Forest   •   v0.2"), SCREEN_W / 2.0f, SCREEN_H - 26, 0.6f, RGBA(255, 255, 255, 170));
}

/* ---------------------------------------------------------------- select */
static int sel = 0;
static bool assist[3] = {false, false, true};
static float card_anim[3];
static int confirm_t = -1;

static const char *ABILITY_L[2][3][3] = {{
    {"Corrida mais rápida do reino", "Golpe elétrico em sequência", "Arrancada relâmpago, até no ar"},
    {"Salto duplo estrelado", "Estrelas mágicas à distância", "Levitação: segure o poder no ar"},
    {"Bombas de flores que purificam", "Bolha protetora contra tudo", "Ideal para pequenas aventureiras"},
}, {
    {"Fastest runner in the kingdom", "Electric strike combo", "Lightning dash, even in the air"},
    {"Starry double jump", "Magic stars from afar", "Levitate: hold power in the air"},
    {"Purifying flower bombs", "Protective bubble against everything", "Perfect for little adventurers"},
}};
#define ABILITY ABILITY_L[g_lang]
static const int STATS[3][3] = {{5, 3, 2}, {3, 5, 3}, {2, 3, 5}};
static const char *STAT_NAMES_L[2][3] = {{"Velocidade", "Salto", "Defesa"}, {"Speed", "Jump", "Defense"}};
#define STAT_NAMES STAT_NAMES_L[g_lang]

void select_enter(void) {
    t_scene = 0;
    confirm_t = -1;
    for (int i = 0; i < 3; i++) card_anim[i] = 0;
    particles_clear();
}

void select_update(void) {
    t_scene += g_dt;
    audio_update();
    ambient_screen();
    particles_update();
    for (int i = 0; i < 3; i++) card_anim[i] = smoothf(card_anim[i], i == sel ? 1 : 0, 0.2f);
    if (confirm_t >= 0) {
        confirm_t++;
        if (confirm_t == 50) {
            g_selected_char = sel;
            g_selected_assist = assist[sel];
            scene_goto(SC_MAP);
        }
        return;
    }
    u32 pr = input_any_pressed();
    if (pr & BTN_LEFT) { sel = (sel + 2) % 3; sfx_play(SFX_MENU_MOVE, 0.7f, -0.3f); }
    if (pr & BTN_RIGHT) { sel = (sel + 1) % 3; sfx_play(SFX_MENU_MOVE, 0.7f, 0.3f); }
    if (pr & (BTN_UP | BTN_DOWN)) { assist[sel] = !assist[sel]; sfx_play(SFX_MENU_MOVE, 0.7f, 0); }
    if (pr & BTN_BACK) { sfx_play(SFX_MENU_MOVE, 0.7f, 0); scene_goto(SC_TITLE); }
    if (pr & (BTN_OK | BTN_PAUSE)) {
        confirm_t = 0;
        sfx_play(SFX_MENU_OK, 1.0f, 0);
        sfx_play(sel == 0 ? SFX_ZAP : (sel == 1 ? SFX_STAR : SFX_BLOOM), 0.8f, 0);
    }
}

void select_draw(void) {
    backdrop(400 + t_scene * 0.3f, 0.35f);
    particles_draw(false);
    text_draw_center(FONT_TITLE, TR("Escolha sua princesa", "Choose your princess"), SCREEN_W / 2.0f, 26, 1.0f, RGBA(255, 236, 170, 255));
    float sp = fminf(240, SCREEN_W * 0.28f);
    for (int i = 0; i < 3; i++) {
        float a = card_anim[i];
        float cx = SCREEN_W / 2.0f + (i - 1) * sp;
        float cy = 190 - a * 8 + (i == sel ? sinf(g_frame * 0.05f) * 3 : 0);
        float sc = 0.78f + a * 0.14f;
        const Texture *pt = &tex_portrait[i];
        SrcRect s = {0, 0, pt->img->w, pt->img->h};
        if (i == sel) {
            r_blend(BLEND_ADD);
            const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
            r_sprite(&tex_sprites, g, cx, cy, g->w / 2.0f, g->h / 2.0f, 8, 9.5f, 0, 0, col_alpha(CHAR_DEFS[i].color, 0.55f));
            r_blend(BLEND_ALPHA);
            r_rect(cx - s.w * sc / 2 - 4, cy - s.h * sc / 2 - 4, s.w * sc + 8, s.h * sc + 8, RGBA(242, 193, 78, 255));
        }
        u32 c = i == sel ? 0xFFFFFFFF : RGBA(150, 140, 170, 255);
        r_sprite(pt, &s, cx, cy, s.w / 2.0f, s.h / 2.0f, sc, sc, 0, 0, c);
        float jump = (confirm_t >= 0 && i == sel) ? fabsf(sinf(confirm_t * 0.12f)) * 30 : 0;
        if (i == sel) draw_front(i, cx + s.w * sc / 2 - 10, cy + s.h * sc / 2 + 18, 0.55f, jump, 0xFFFFFFFF);
        text_draw_center(FONT_TITLE, CHAR_DEFS[i].name, cx, cy + s.h * sc / 2 + 12, i == sel ? 0.9f : 0.7f,
                         i == sel ? RGBA(255, 236, 170, 255) : RGBA(200, 190, 210, 255));
    }
    /* details panel */
    float pw = fminf(SCREEN_W - 40, 600), px = SCREEN_W / 2.0f - pw / 2, py = 330;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, px, py, pw, 128, 0xFFFFFFFF);
    text_draw(FONT_UI, CHAR_TITLE(sel), px + 22, py + 12, 0.95f, CHAR_DEFS[sel].color);
    for (int k = 0; k < 3; k++) text_printf(FONT_UI, px + 22, py + 42 + k * 24, 0.78f, 0xFFFFFFFF, "★ %s", ABILITY[sel][k]);
    for (int k = 0; k < 3; k++) {
        float sx = px + pw - 210, sy = py + 16 + k * 24;
        text_draw(FONT_UI, STAT_NAMES[k], sx, sy, 0.7f, RGBA(220, 210, 235, 255));
        for (int d = 0; d < 5; d++)
            r_rect(sx + 92 + d * 20, sy + 6, 16, 9, d < STATS[sel][k] ? CHAR_DEFS[sel].color : RGBA(60, 40, 80, 200));
    }
    float ay = py + 92;
    text_printf(FONT_UI, px + pw - 210, ay, 0.72f, assist[sel] ? RGBA(255, 210, 230, 255) : RGBA(190, 180, 200, 255),
                TR("Modo Assistido: %s", "Assist Mode: %s"), assist[sel] ? TR("Ligado", "On") : TR("Desligado", "Off"));
    text_draw(FONT_UI, TR("(cima/baixo)", "(up/down)"), px + pw - 210, ay + 16, 0.55f, RGBA(190, 180, 200, 200));
    particles_draw(true);
    if (confirm_t < 0) prompt(TR("Confirmar", "Confirm"), SCREEN_H - 30);
}

/* ---------------------------------------------------------------- results */
static float shown_shards = 0;
static bool new_record = false;
static bool first_clear = false;

void results_enter(void) {
    t_scene = 0;
    shown_shards = 0;
    particles_clear();
    music_play(MUS_TITLE, true);
    new_record = false;
    SaveLevel *sl = &g_save.lv[lvl_index];
    first_clear = sl->cleared == 0;
    if (W.shards > sl->best_shards) { sl->best_shards = W.shards; new_record = true; }
    if ((W.seal_mask & ~sl->seal_mask) & 7) { sl->seal_mask |= W.seal_mask & 7; new_record = true; }
    if (!sl->best_time_frames || (u32)W.timer_frames < sl->best_time_frames) { sl->best_time_frames = W.timer_frames; new_record = true; }
    sl->cleared |= 1 << W.main_char;
    /* the map opens on the next stage after a first clear */
    if (first_clear && lvl_index + 1 < level_count()) g_selected_level = lvl_index + 1;
    if (g_save_ok) save_write();
}

void results_update(void) {
    t_scene += g_dt;
    audio_update();
    ambient_screen();
    particles_update();
    if (t_scene > 40 && shown_shards < W.shards) {
        shown_shards = fminf(W.shards, shown_shards + 0.5f * g_dt);
        if ((int)shown_shards % 2 == 0) sfx_play(SFX_SHARD, 0.25f, 0);
    }
    if (g_frame % 30 == 0)
        fx_burst(rng_range(80, SCREEN_W - 80), rng_range(60, 200), 6, CHAR_DEFS[W.main_char].color, 3);
    if (t_scene > 90 && (input_any_pressed() & (BTN_OK | BTN_PAUSE))) {
        sfx_play(SFX_MENU_OK, 1.0f, 0);
        scene_goto(SC_MAP);
    }
}

void results_draw(void) {
    backdrop(1200 + t_scene * 0.4f, 0.4f);
    particles_draw(false);
    float bounce = fabsf(sinf(t_scene * 0.07f)) * 18;
    draw_front(W.main_char, SCREEN_W * 0.24f, SCREEN_H - 50, 1.0f, bounce, 0xFFFFFFFF);
    float pw = fminf(420, SCREEN_W * 0.55f), px = SCREEN_W * 0.62f - pw / 2, py = 70;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, px, py, pw, 330, 0xFFFFFFFF);
    text_draw_center(FONT_TITLE, TR("Fase Concluída!", "Stage Clear!"), px + pw / 2, py + 16, 1.0f, RGBA(255, 236, 170, 255));
    {
        const LevelDef *d = level_def(lvl_index);
        char line[128];
        snprintf(line, sizeof line, "%s — %d-%d %s", LV_WORLD(d), d->world, d->stage, LV_TITLE(d));
        text_draw_center(FONT_UI, line, px + pw / 2, py + 58, 0.7f, RGBA(220, 210, 235, 255));
    }
    float ly = py + 100;
    const SrcRect *sh = sprite_rect(SPRITES_SHARD);
    r_sprite(&tex_sprites, sh, px + 40, ly + 12, sh->w / 2.0f, sh->h / 2.0f, 1.2f, 1.2f, 0, 0, 0xFFFFFFFF);
    text_printf(FONT_UI, px + 64, ly, 1.0f, 0xFFFFFFFF, TR("Fragmentos: %d / %d", "Shards: %d / %d"), (int)shown_shards, W.shards_total);
    ly += 46;
    text_draw(FONT_UI, TR("Selos Reais:", "Royal Seals:"), px + 30, ly, 1.0f, 0xFFFFFFFF);
    for (int i = 0; i < 3; i++) {
        float pop = clampf((t_scene - 70 - i * 15) / 12.0f, 0, 1);
        bool got = (W.seal_mask >> i) & 1;
        const SrcRect *s = sprite_rect(got ? SPRITES_SEAL : SPRITES_SEAL_EMPTY);
        float sc = got ? easeOutBack(pop) : 0.9f;
        r_sprite(&tex_sprites, s, px + 190 + i * 40, ly + 12, s->w / 2.0f, s->h / 2.0f, sc, sc, 0, 0, 0xFFFFFFFF);
    }
    ly += 46;
    int secs = W.timer_frames / 60;
    text_printf(FONT_UI, px + 30, ly, 1.0f, 0xFFFFFFFF, TR("Tempo: %d:%02d", "Time: %d:%02d"), secs / 60, secs % 60);
    ly += 46;
    float pct = W.shards_total ? (float)W.shards / W.shards_total : 0;
    int stars = 1 + (pct >= 0.7f) + (W.seals >= 3 && pct >= 0.9f);
    for (int i = 0; i < 3; i++) {
        const SrcRect *st = sprite_rect(SPRITES_STAR);
        float pop = clampf((t_scene - 120 - i * 14) / 12.0f, 0, 1);
        float sc = 1.4f * easeOutBack(pop);
        r_sprite(&tex_sprites, st, px + pw / 2 - 50 + i * 50, ly + 14, st->w / 2.0f, st->h / 2.0f, sc, sc, 0, 0,
                 i < stars ? 0xFFFFFFFF : RGBA(80, 60, 100, 255));
    }
    if (new_record && g_save_ok) text_draw_center(FONT_UI,
#ifdef PLATFORM_SDL
        TR("Novo recorde salvo!", "New record saved!"),
#else
        TR("Novo recorde salvo no cartão SD!", "New record saved to the SD card!"),
#endif
        px + pw / 2, py + 296, 0.7f, RGBA(255, 220, 150, 255));
    particles_draw(true);
    if (first_clear && lvl_index + 1 < level_count() && level_def(lvl_index + 1)->world == level_def(lvl_index)->world)
        text_draw_center(FONT_UI, TR("Nova fase liberada no mapa!", "New stage unlocked on the map!"), SCREEN_W / 2.0f, 22, 0.85f, RGBA(255, 236, 170, 255));
    else if (first_clear)
        text_draw_center(FONT_UI, TR("Um pedaço da Coroa da Aurora voltou a brilhar!", "A piece of the Crown of Dawn shines again!"), SCREEN_W / 2.0f, 22, 0.85f, RGBA(255, 236, 170, 255));
    if (t_scene > 90) prompt(TR("Continuar", "Continue"), SCREEN_H - 32);
}

/* ---------------------------------------------------------------- map */
typedef struct { int shards; bool boss; } StageInfo;
static StageInfo stage_info(int idx) {
    const LevelDef *d = level_def(idx);
    StageInfo si = {0, false};
    for (int i = 0; i < d->ent_count; i++) {
        if (d->ents[i].type == ENT_SHARD) si.shards++;
        if (d->ents[i].type == ENT_BOSS) si.boss = true;
    }
    return si;
}

static float map_cursor = 0;     /* animated position along the path (stage index) */
static int map_hop_t = 0;

static void map_node_pos(int k, int n, float *x, float *y) {
    float margin = 90, span = SCREEN_W - margin * 2;
    *x = margin + (n > 1 ? span * k / (n - 1) : span / 2);
    *y = 250 + sinf(k * 2.1f + 0.6f) * 46;
}

/* stages of the selected stage's world: [first, first + n) */
static void map_world_range(int *first, int *n) {
    int w = level_def(g_selected_level)->world;
    *first = -1; *n = 0;
    for (int i = 0; i < level_count(); i++)
        if (level_def(i)->world == w) { if (*first < 0) *first = i; (*n)++; }
}

void map_enter(void) {
    t_scene = 0;
    particles_clear();
    music_fade_to(MUS_TITLE, 20);
    if (g_selected_level >= level_count()) g_selected_level = level_count() - 1;
    while (g_selected_level > 0 && !save_level_unlocked(g_selected_level)) g_selected_level--;
    int first, n;
    map_world_range(&first, &n);
    map_cursor = g_selected_level - first;
    map_hop_t = 0;
}

void map_update(void) {
    t_scene += g_dt;
    audio_update();
    ambient_screen();
    particles_update();
    int first, n;
    map_world_range(&first, &n);
    map_cursor = smoothf(map_cursor, (float)(g_selected_level - first), 0.12f);
    if (map_hop_t > 0) map_hop_t--;
    u32 pr = input_any_pressed();
    int want = g_selected_level;
    if (pr & BTN_LEFT) want--;
    if (pr & BTN_RIGHT) want++;
    if (want != g_selected_level) {
        if (want >= 0 && want < level_count() && save_level_unlocked(want)) {
            g_selected_level = want;
            map_hop_t = 24;
            sfx_play(SFX_JUMP, 0.6f, 0);
        } else {
            sfx_play(SFX_MENU_MOVE, 0.4f, -0.6f);
        }
    }
    if (pr & BTN_BACK) { sfx_play(SFX_MENU_MOVE, 0.7f, 0); scene_goto(SC_SELECT); }
    if (t_scene > 20 && (pr & (BTN_OK | BTN_PAUSE))) {
        sfx_play(SFX_MENU_OK, 1.0f, 0);
        fx_burst(SCREEN_W / 2.0f, 250, 10, CHAR_DEFS[g_selected_char].color, 4);
        scene_goto(SC_GAME);
    }
}

void map_draw(void) {
    backdrop(200 + t_scene * 0.25f, 0.30f);
    particles_draw(false);
    int first, n;
    map_world_range(&first, &n);
    const LevelDef *cur = level_def(g_selected_level);
    char buf[128];
    snprintf(buf, sizeof buf, TR("Mundo %d — %s", "World %d — %s"), cur->world, LV_WORLD(cur));
    text_draw_center(FONT_TITLE, buf, SCREEN_W / 2.0f, 26, 1.0f, RGBA(255, 236, 170, 255));

    /* dotted path */
    for (int k = 0; k + 1 < n; k++) {
        float x0, y0, x1, y1;
        map_node_pos(k, n, &x0, &y0);
        map_node_pos(k + 1, n, &x1, &y1);
        bool open = save_level_unlocked(first + k + 1);
        for (int d = 1; d < 10; d++) {
            float t = d / 10.0f;
            float x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t - sinf(t * PI_F) * 26;
            r_rect(x - 3, y - 3, 6, 6, open ? RGBA(255, 236, 170, 230) : RGBA(90, 80, 110, 200));
        }
    }
    /* stage nodes */
    const SrcRect *glow = sprite_rect(SPRITES_P_GLOW);
    for (int k = 0; k < n; k++) {
        int idx = first + k;
        float x, y;
        map_node_pos(k, n, &x, &y);
        bool open = save_level_unlocked(idx), done = g_save.lv[idx].cleared != 0, sel = idx == g_selected_level;
        if (sel) {
            r_blend(BLEND_ADD);
            float pulse = 1 + sinf(g_frame * 0.08f) * 0.08f;
            r_sprite(&tex_sprites, glow, x, y, glow->w / 2.0f, glow->h / 2.0f, 4.5f * pulse, 4.5f * pulse, 0, 0, col_alpha(CHAR_DEFS[g_selected_char].color, 0.7f));
            r_blend(BLEND_ALPHA);
        }
        const SrcRect *ic = sprite_rect(done ? SPRITES_SEAL : SPRITES_SEAL_EMPTY);
        float sc = sel ? 1.6f : 1.3f;
        r_sprite(&tex_sprites, ic, x, y, ic->w / 2.0f, ic->h / 2.0f, sc, sc, 0, 0, open ? 0xFFFFFFFF : RGBA(90, 90, 110, 255));
        snprintf(buf, sizeof buf, "%d-%d", level_def(idx)->world, level_def(idx)->stage);
        text_draw_center(FONT_UI, buf, x, y + 26, 0.8f, open ? 0xFFFFFFFF : RGBA(150, 140, 160, 255));
        if (stage_info(idx).boss) text_draw_center(FONT_UI, TR("Chefe!", "Boss!"), x, y - 50, 0.65f, open ? RGBA(255, 150, 150, 255) : RGBA(140, 110, 120, 255));
    }
    /* the princess hops along the path */
    {
        int k0 = (int)floorf(map_cursor);
        float f = map_cursor - k0, x0, y0, x1, y1;
        map_node_pos(k0, n, &x0, &y0);
        map_node_pos(k0 + 1 < n ? k0 + 1 : k0, n, &x1, &y1);
        float x = x0 + (x1 - x0) * f, y = y0 + (y1 - y0) * f;
        float hop = map_hop_t > 0 ? sinf((24 - map_hop_t) / 24.0f * PI_F) * 26 : 0;
        draw_front(g_selected_char, x, y - 14, 0.36f, hop, 0xFFFFFFFF);
    }
    /* next world teaser */
    if (first + n >= level_count()) {
        static const char *NEXT_L[2][5] = {{"Cavernas de Cristal", "Ilhas Celestiais", "Fortaleza de Fogo", "O Reino Perdido", ""},
                                            {"Crystal Caverns", "Sky Islands", "Fire Fortress", "The Lost Kingdom", ""}};
        const char *const *NEXT = NEXT_L[g_lang];
        int w = cur->world;
        if (w >= 1 && w <= 4) {
            snprintf(buf, sizeof buf, TR("Próximo: Mundo %d — %s (em breve)", "Next: World %d — %s (coming soon)"), w + 1, NEXT[w - 1]);
            text_draw_center(FONT_UI, buf, SCREEN_W / 2.0f, 70, 0.7f, RGBA(210, 200, 230, 210));
        }
    }
    /* stage card */
    float pw = fminf(SCREEN_W - 40, 520), px = SCREEN_W / 2.0f - pw / 2, py = 334;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, px, py, pw, 104, 0xFFFFFFFF);
    snprintf(buf, sizeof buf, TR("Fase %d-%d — %s", "Stage %d-%d — %s"), cur->world, cur->stage, LV_TITLE(cur));
    text_draw(FONT_UI, buf, px + 22, py + 12, 0.95f, RGBA(255, 236, 170, 255));
    SaveLevel *sl = &g_save.lv[g_selected_level];
    StageInfo si = stage_info(g_selected_level);
    text_printf(FONT_UI, px + 22, py + 46, 0.8f, 0xFFFFFFFF, TR("Fragmentos: %d / %d", "Shards: %d / %d"), sl->best_shards, si.shards);
    text_draw(FONT_UI, TR("Selos:", "Seals:"), px + 22, py + 72, 0.8f, 0xFFFFFFFF);
    for (int i = 0; i < 3; i++) {
        const SrcRect *s2 = sprite_rect((sl->seal_mask >> i) & 1 ? SPRITES_SEAL : SPRITES_SEAL_EMPTY);
        r_sprite(&tex_sprites, s2, px + 100 + i * 30, py + 82, s2->w / 2.0f, s2->h / 2.0f, 0.8f, 0.8f, 0, 0, 0xFFFFFFFF);
    }
    if (sl->best_time_frames) {
        int secs = sl->best_time_frames / 60;
        text_printf(FONT_UI, px + pw - 170, py + 46, 0.8f, 0xFFFFFFFF, TR("Recorde: %d:%02d", "Best: %d:%02d"), secs / 60, secs % 60);
    }
    if (sl->cleared) text_draw(FONT_UI, TR("Concluída!", "Cleared!"), px + pw - 170, py + 72, 0.8f, RGBA(170, 255, 170, 255));
    particles_draw(true);
    if (t_scene > 20) prompt(TR("Jogar", "Play"), SCREEN_H - 30);
}
