/* World: stage scene - camera, parallax, ambient life, HUD, banners, pause, co-op, death/checkpoints. */
#include <stdio.h>
#include "game.h"
#include "assets.h"
#include "audio.h"
#include "debug.h"
#include "particles.h"

World W;
#ifdef PLATFORM_SDL
#define PLAYER2_HINT TR("J2: aperte A para entrar", "P2: press A to join")
#else
#define PLAYER2_HINT TR("J2: aperte 2 para entrar", "P2: press 2 to join")
#endif

static int boss_dead_t = 0;
static int dying_t = 0;
/* parallax framing: layers are authored for an 18-tile-tall stage, anchored to the level bottom */
static float par_base = 0;
static int par_theme = THEME_DAY;

void world_parallax_menu(void) { par_base = 0; par_theme = THEME_DAY; }

static int level_music(void) { return level_def(lvl_index)->music; }

static const char *SIGN_TEXT_WIIMOTE[2][2] = {
    {"Direcional: andar   •   2: pular (segure para pular mais alto)", NULL /* per princess, see power_hint() */},
    {"D-Pad: move   •   2: jump (hold to jump higher)", NULL},
};

#ifdef PLATFORM_SDL
bool input_touch_mode(void);
static const char *sdl_hint(int idx, int ch) {
    static const char *touch[2][4] = {{
        "Setas: andar   •   Pular (segure para pular mais alto)",
        "Atacar: golpe elétrico   •   Poder: arrancada relâmpago (também no ar!)",
        "Atacar: estrela mágica   •   Pular no ar: salto duplo   •   segure Poder no ar: levitar",
        "Atacar: bomba de flores   •   segure Poder: bolha protetora",
    }, {
        "Arrows: move   •   Jump (hold to jump higher)",
        "Attack: electric strike   •   Power: lightning dash (in the air too!)",
        "Attack: magic star   •   Jump in the air: double jump   •   hold Power in the air: levitate",
        "Attack: flower bomb   •   hold Power: protective bubble",
    }};
    static const char *keys[2][4] = {{
        "Setas: andar   •   Espaço: pular (segure para pular mais alto)",
        "X: golpe elétrico   •   C: arrancada relâmpago (também no ar!)",
        "X: estrela mágica   •   Espaço no ar: salto duplo   •   segure C no ar: levitar",
        "X: bomba de flores   •   segure C: bolha protetora",
    }, {
        "Arrows: move   •   Space: jump (hold to jump higher)",
        "X: electric strike   •   C: lightning dash (in the air too!)",
        "X: magic star   •   Space in the air: double jump   •   hold C in the air: levitate",
        "X: flower bomb   •   hold C: protective bubble",
    }};
    const char **t = input_touch_mode() ? touch[g_lang] : keys[g_lang];
    return idx == 0 ? t[0] : t[1 + ch];
}
#endif

static const char *power_hint(int ch, bool nunchuk) {
    if (nunchuk) {
        static const char *n[2][3] = {{
            "B: golpe elétrico   •   Z: arrancada relâmpago (também no ar!)",
            "B: estrela mágica   •   A no ar: salto duplo   •   segure Z no ar: levitar",
            "B: bomba de flores   •   segure Z: bolha protetora",
        }, {
            "B: electric strike   •   Z: lightning dash (in the air too!)",
            "B: magic star   •   A in the air: double jump   •   hold Z in the air: levitate",
            "B: flower bomb   •   hold Z: protective bubble",
        }};
        return n[g_lang][ch];
    }
    static const char *w[2][3] = {{
        "1: golpe elétrico   •   B: arrancada relâmpago (também no ar!)",
        "1: estrela mágica   •   2 no ar: salto duplo   •   segure B no ar: levitar",
        "1: bomba de flores   •   segure B: bolha protetora",
    }, {
        "1: electric strike   •   B: lightning dash (in the air too!)",
        "1: magic star   •   2 in the air: double jump   •   hold B in the air: levitate",
        "1: flower bomb   •   hold B: protective bubble",
    }};
    return w[g_lang][ch];
}

void world_shake(float amount) { W.trauma = fminf(1.0f, W.trauma + amount); }
void world_hitstop(int frames) { if (frames > W.hitstop) W.hitstop = frames; }

void world_banner(const char *title, const char *sub, int frames) {
    snprintf(W.banner, sizeof W.banner, "%s", title ? title : "");
    snprintf(W.banner_sub, sizeof W.banner_sub, "%s", sub ? sub : "");
    W.banner_t = frames;
}

Player *nearest_player(float x, float y, float *dist) {
    Player *best = NULL;
    float bd = 1e9f;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &W.pl[i];
        if (!p->active || p->state == PS_DEAD || p->state == PS_WAITING) continue;
        float dx = p->x + p->w / 2 - x, dy = p->y + p->h / 2 - y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < bd) { bd = d; best = p; }
    }
    if (dist) *dist = bd;
    return best;
}

void world_start(int main_char, bool assist, int level_idx) {
    memset(&W, 0, sizeof W);
    level_load(level_idx);
    const LevelDef *def = level_def(level_idx);
    par_base = level_height_px() - 18 * TILE;
    par_theme = def->theme;
    W.boss_idx = -1;
    W.assist = assist;
    W.main_char = main_char;
    ents_load_from_level();
    float sx = 64, sy = 13 * TILE;
    for (int i = 0; i < lvl.ent_count; i++)
        if (lvl.ents[i].type == ENT_PLAYER) { sx = lvl.ents[i].tx * TILE + 16; sy = (lvl.ents[i].ty + 1) * TILE; }
    W.check_x = sx;
    W.check_y = sy;
    player_init(&W.pl[0], 0, main_char, sx, sy, assist);
    W.pl[1].active = false;
    W.sign_idx = -1;
    W.sign_show = -1;
    particles_clear();
    cam_x = clampf(sx - SCREEN_W * 0.35f, 0, level_width_px() - SCREEN_W);
    cam_y = clampf(sy - SCREEN_H * 0.62f, 0, level_height_px() - SCREEN_H);
    W.cam_tx = cam_x;
    W.cam_ty = cam_y;
    W.fade = 1.0f;
    boss_dead_t = 0;
    music_fade_to(level_music(), 30);
    char sub[96];
    snprintf(sub, sizeof sub, TR("Fase %d-%d — %s", "Stage %d-%d — %s"), def->world, def->stage, LV_TITLE(def));
    world_banner(LV_WORLD(def), sub, 200);
    netlog("world start: char %d assist %d, %d ents, %d shards", main_char, assist, W.ent_count, W.shards_total);
}

bool world_finished(void) { return W.state == WS_COMPLETE && W.state_t > 170 && W.fade >= 0.99f; }

/* ---------------------------------------------------------------- update */
static void respawn_all(void) {
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (W.pl[i].active) player_respawn(&W.pl[i], W.check_x + i * 30, W.check_y);
    cam_x = clampf(W.check_x - SCREEN_W * 0.4f, 0, level_width_px() - SCREEN_W);
    if (W.boss_started && !W.boss_dead) {
        /* retry the boss from the arena entrance with a fresh guardian */
        Ent *b = &W.ents[W.boss_idx];
        boss_init(b);
        b->x = b->hx;
        b->y = b->hy;
        W.boss_started = false;
        W.gates_closed = false;
        music_fade_to(level_music(), 20);
        for (int i = 0; i < W.ent_count; i++) {
            Ent *o = &W.ents[i];
            if (o->active && (o->type == ENT_ACORN || o->type == ENT_SHOCKWAVE || o->type == ENT_ROOT)) o->active = false;
        }
    }
}

static void update_camera(void) {
    float tx = 0, ty = 0, n = 0, look = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &W.pl[i];
        if (!p->active || p->state == PS_WAITING || p->state == PS_DEAD) continue;
        tx += p->x + p->w / 2;
        ty += p->y + p->h;
        look += p->facing * 60 + p->vx * 8;
        n++;
    }
    if (n == 0) return;
    tx /= n; ty /= n; look /= n;
    W.look = smoothf(W.look, clampf(look, -110, 110), 0.04f);
    float want_x = tx - SCREEN_W * 0.5f + W.look;
    float want_y = ty - SCREEN_H * 0.64f;
    if (W.gates_closed) {
        float mid = (W.arena_l + W.arena_r) / 2;
        want_x = clampf(want_x, W.arena_l - 40, W.arena_r + 40 - SCREEN_W);
        if (W.arena_r - W.arena_l + 80 < SCREEN_W) want_x = mid - SCREEN_W / 2;
    }
    want_x = clampf(want_x, 0, level_width_px() - SCREEN_W);
    want_y = clampf(want_y, 0, level_height_px() - SCREEN_H);
    W.cam_tx = smoothf(W.cam_tx, want_x, 0.14f);
    W.cam_ty = smoothf(W.cam_ty, want_y, 0.08f);
    /* shake: squared trauma, smooth noise */
    W.trauma = fmaxf(0, W.trauma - 0.025f * g_dt);
    float s = W.trauma * W.trauma;
    shake_x = s * 14 * sinf(g_frame * 1.7f + 0.3f) * cosf(g_frame * 0.77f);
    shake_y = s * 10 * sinf(g_frame * 2.3f + 1.1f);
    cam_x = W.cam_tx + shake_x;
    cam_y = W.cam_ty + shake_y;
}

static void ambient_life(void) {
    /* fireflies and drifting pollen around the camera */
    if (g_frame % (par_theme == THEME_NIGHT ? 4 : 9) == 0) {
        Particle *p = particle_spawn(SPRITES_P_GLOW, cam_x + rng_range(0, SCREEN_W), cam_y + rng_range(80, SCREEN_H - 40),
                                     rng_range(-0.3f, 0.3f), rng_range(-0.4f, 0.1f), rng_range(90, 160), rng_range(10, 18),
                                     RGBA(220, 255, 140, 255), PF_ADD | PF_FLUTTER);
        p->drag = 0.995f;
    }
    /* lake stages: tiny bubbles rising from the lake floor */
    if (lvl.water_row >= 0 && g_frame % 6 == 0) {
        float x = cam_x + rng_range(0, SCREEN_W), y = cam_y + rng_range(SCREEN_H * 0.4f, SCREEN_H);
        if (level_in_swim(x, y))
            particle_spawn(SPRITES_P_AIR, x, y, rng_range(-0.2f, 0.2f), rng_range(-1.4f, -0.6f), rng_range(80, 150), rng_range(4, 9),
                           RGBA(220, 250, 255, 170), PF_RISE);
    }
    if (g_frame % 50 == 0)
        particle_spawn(SPRITES_P_LEAF, cam_x + rng_range(0, SCREEN_W), cam_y - 10, rng_range(-0.5f, 0.8f), 0.6f, 260, 12,
                       0xFFFFFFFF, PF_FLUTTER | PF_SPIN | PF_FRONT);
}

static void update_pause(void) {
    u32 pr = input_any_pressed();
    if (pr & BTN_UP) { W.pause_sel = (W.pause_sel + 2) % 3; sfx_play(SFX_MENU_MOVE, 0.6f, 0); }
    if (pr & BTN_DOWN) { W.pause_sel = (W.pause_sel + 1) % 3; sfx_play(SFX_MENU_MOVE, 0.6f, 0); }
    if (pr & BTN_PAUSE) { W.state = WS_PLAYING; music_volume(0.85f); return; }
    if (pr & BTN_OK) {
        sfx_play(SFX_MENU_OK, 0.8f, 0);
        music_volume(0.85f);
        if (W.pause_sel == 0) W.state = WS_PLAYING;
        else if (W.pause_sel == 1) { W.state = WS_DYING; dying_t = 0; }
        else { W.state = WS_COMPLETE; W.state_t = 1000; W.shards = -1; }   /* exit to the map (results skipped) */
    }
}

void world_update(void) {
    W.state_t++;
    if (W.banner_t > 0) W.banner_t--;
    audio_update();

    if (W.state == WS_PAUSED) { update_pause(); return; }
    if (W.state == WS_PLAYING && (input_any_pressed() & BTN_PAUSE)) {
        W.state = WS_PAUSED;
        W.pause_sel = 0;
        music_volume(0.35f);
        sfx_play(SFX_MENU_OK, 0.6f, 0);
        return;
    }

    if (W.hitstop > 0) { W.hitstop--; update_camera(); return; }

    /* player 2 drop-in co-op */
    if (!W.pl[1].active && (pads[1].pressed & (BTN_JUMP | BTN_PAUSE)) && W.state == WS_PLAYING) {
        Player *p1 = &W.pl[0];
        int ch = (W.main_char + 1) % 3;
        player_init(&W.pl[1], 1, ch, p1->x + p1->w / 2 - p1->facing * 30, p1->y + p1->h - 40, W.assist);
        fx_burst(p1->x, p1->y, 16, CHAR_DEFS[ch].color, 4);
        sfx_play(SFX_MENU_OK, 0.9f, 0);
        world_banner(TR("Jogadora 2 chegou!", "Player 2 joined!"), CHAR_DEFS[ch].name, 100);
    }

    W.sign_idx = -1;          /* re-detected by ents_update */
    ents_update();
    Rect pr[MAX_PLAYERS];
    int np = 0;
    int alive = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &W.pl[i];
        if (!p->active) continue;
        if (W.state == WS_PLAYING || p->state == PS_VICTORY) player_update(p, &pads[i]);
        p->x = clampf(p->x, 0, level_width_px() - p->w);
        if (W.gates_closed) p->x = clampf(p->x, W.arena_l, W.arena_r - p->w);
        if (p->state != PS_DEAD) { alive++; pr[np++] = player_rect(p); }
    }
    /* co-op: a fallen partner returns next to the other princess; a lost one is pulled back on screen */
    if (W.pl[1].active) {
        for (int i = 0; i < 2; i++) {
            Player *p = &W.pl[i], *o = &W.pl[1 - i];
            if (o->state == PS_DEAD || o->state == PS_WAITING) continue;
            if (p->state == PS_DEAD && p->state_t > 90 && alive > 0) player_respawn(p, o->x + o->w / 2, o->y + o->h);
            if (p->state != PS_DEAD && (fabsf(p->x - o->x) > SCREEN_W * 0.9f || p->y > o->y + SCREEN_H) && i == 1) {
                player_respawn(p, o->x + o->w / 2, o->y + o->h - 30);
                p->hp = p->hp_max;
            }
        }
    }
    if (alive == 0 && W.state == WS_PLAYING) { W.state = WS_DYING; dying_t = 0; }
    level_update(pr, np);

    /* boss arena trigger */
    if (!W.boss_started && W.boss_idx >= 0 && !W.boss_dead) {
        for (int i = 0; i < np; i++)
            if (pr[i].x > W.arena_l + 90 && pr[i].x < W.arena_r) {
                W.boss_started = true;
                W.gates_closed = true;
                music_fade_to(MUS_BOSS, 20);
                world_banner(TR("Tronco Sombrio", "Shadow Stump"), TR("Guardião Corrompido da Floresta", "Corrupted Guardian of the Forest"), 170);
                world_shake(0.5f);
                break;
            }
    }
    if (W.boss_dead) {
        boss_dead_t++;
        if (boss_dead_t == 30) music_play(MUS_VICTORY, false);
        if (boss_dead_t == 420) music_fade_to(level_music(), 30);
    }

    /* signs */
    if (W.sign_idx >= 0) W.sign_show = W.sign_idx;
    W.sign_alpha = smoothf(W.sign_alpha, W.sign_idx >= 0 ? 1 : 0, 0.15f);

    particles_update();
    ambient_life();
    update_camera();

    if (W.state == WS_PLAYING) W.timer_frames++;
    W.fade = smoothf(W.fade, 0, 0.08f);

    if (W.state == WS_DYING) {
        dying_t++;
        W.fade = clampf(dying_t / 35.0f, 0, 1);
        if (dying_t == 40) { respawn_all(); }
        if (dying_t > 40) { W.state = WS_PLAYING; W.fade = 1; }
    }
    if (W.state == WS_COMPLETE) {
        if (W.state_t == 1) {
            music_play(MUS_VICTORY, false);
            world_banner(TR("Fase concluída!", "Stage clear!"), TR("O primeiro fragmento do Reino brilha outra vez", "The first shard of the Kingdom shines again"), 300);
            for (int i = 0; i < MAX_PLAYERS; i++)
                if (W.pl[i].active) { W.pl[i].state = PS_VICTORY; W.pl[i].state_t = 0; }
        }
        if (W.state_t % 12 == 0 && W.state_t < 150) {
            Player *p = &W.pl[0];
            fx_burst(p->x + rng_range(-80, 80), p->y + rng_range(-80, 0), 8, RGBA(255, 220, 150, 255), 3);
        }
        if (W.state_t > 150) W.fade = clampf((W.state_t - 150) / 20.0f, 0, 1);
    }
}

/* ---------------------------------------------------------------- drawing */
static u32 layer_tint = 0xFFFFFFFF;
static void draw_layer_tiled(const Texture *t, float factor, float y, float alpha, float sy) {
    int w = t->img->w;
    float off = fmodf(cam_x * factor, (float)w);
    if (off < 0) off += w;
    for (float x = -off; x < SCREEN_W; x += w) r_image(t, NULL, floorf(x), floorf(y), w, t->img->h * sy, col_alpha(layer_tint, alpha));
}

void world_draw_parallax(void) {
    bool night = par_theme == THEME_NIGHT;
    float vy = cam_y - par_base;
    /* night: every layer is multiplied by a moonlit blue */
    u32 tint = night ? RGBA(120, 135, 200, 255) : 0xFFFFFFFF;
    r_image(&tex_bg[BG_SKY], NULL, 0, 0, SCREEN_W, SCREEN_H, night ? RGBA(60, 70, 140, 255) : 0xFFFFFFFF);
    r_blend(BLEND_ADD);
    r_image(&tex_bg[BG_GLOW], NULL, SCREEN_W * 0.62f - cam_x * 0.02f, -170 - vy * 0.05f, 560, 560,
            night ? RGBA(150, 170, 255, 150) : RGBA(255, 255, 255, 230));
    r_blend(BLEND_ALPHA);
    layer_tint = tint;
    draw_layer_tiled(&tex_bg[BG_FAR], 0.12f, 150 - vy * 0.1f, 1, 1);
    /* god rays */
    r_blend(BLEND_ADD);
    const Texture *ray = &tex_bg[BG_RAYS];
    SrcRect rs = {0, 0, ray->img->w, ray->img->h};
    for (int i = 0; i < 5; i++) {
        float base = i * 420.0f + 120;
        float x = fmodf(base - cam_x * 0.2f, 2100.0f);
        if (x < -200) x += 2100;
        float a = (0.35f + 0.25f * sinf(g_frame * 0.01f + i * 1.7f)) * (night ? 0.25f : 1.0f);
        r_sprite(ray, &rs, x, -40 - vy * 0.15f, rs.w / 2.0f, 0, 2.2f, 2.3f, -22, 0, col_alpha(0xFFFFFFFF, a));
    }
    r_blend(BLEND_ALPHA);
    draw_layer_tiled(&tex_bg[BG_MID], 0.3f, 168 - vy * 0.25f, 1, 1);
    /* drifting fog between layers */
    {
        const Texture *f = &tex_bg[BG_FOG];
        float off = fmodf(cam_x * 0.42f + g_frame * 0.15f, 256.0f);
        for (float x = -off; x < SCREEN_W; x += 512) r_image(f, NULL, x, 300 - vy * 0.4f, 512, 120, col_alpha(tint, 0.67f));
    }
    draw_layer_tiled(&tex_bg[BG_NEAR], 0.55f, -30 - vy * 0.5f, 1, 1);
    {
        const Texture *f = &tex_bg[BG_FOG];
        float off = fmodf(cam_x * 0.7f - g_frame * 0.1f, 256.0f);
        for (float x = -off; x < SCREEN_W; x += 512) r_image(f, NULL, x, 360 - vy * 0.65f, 512, 100, col_alpha(tint, 0.43f));
    }
}

static void draw_hud_player(Player *p, float x, bool right) {
    if (!p->active) return;
    int hearts = (p->hp_max + 1) / 2;
    float hx = right ? x - hearts * 26 : x;
    for (int i = 0; i < hearts; i++) {
        int v = p->hp - i * 2;
        int id = v >= 2 ? SPRITES_HEART_FULL : (v == 1 ? SPRITES_HEART_HALF : SPRITES_HEART_EMPTY);
        float pulse = (p->hp <= 2 && v > 0) ? 1 + sinf(g_frame * 0.25f) * 0.1f : 1;
        const SrcRect *s = sprite_rect(id);
        r_sprite(&tex_sprites, s, hx + i * 26 + 12, 30, s->w / 2.0f, s->h / 2.0f, pulse, pulse, 0, 0, 0xFFFFFFFF);
    }
    text_draw(FONT_UI, CHAR_DEFS[p->ch].name, right ? x - text_width(FONT_UI, CHAR_DEFS[p->ch].name, 0.7f) : x, 44, 0.7f, CHAR_DEFS[p->ch].color);
    /* power meter for Flora's bubble / Estela's levitation */
    float frac = -1;
    if (p->ch == 2) frac = p->shield_energy / 200.0f;
    if (p->ch == 1 && p->levitate < 95) frac = p->levitate / 95.0f;
    if (p->ch == 0) frac = 1 - clampf(p->power_cd / 34.0f, 0, 1);
    if (frac >= 0) {
        float bx = right ? x - 80 : x + text_width(FONT_UI, CHAR_DEFS[p->ch].name, 0.7f) + 8;
        r_rect(bx, 50, 70, 7, RGBA(20, 10, 30, 180));
        r_rect(bx + 1, 51, 68 * frac, 5, CHAR_DEFS[p->ch].color);
    }
}

static void draw_hud(void) {
    draw_hud_player(&W.pl[0], 18, false);
    if (W.pl[1].active) draw_hud_player(&W.pl[1], SCREEN_W - 18, true);
    else if (pads[1].connected && (g_frame / 40) % 2) text_draw(FONT_UI, PLAYER2_HINT, SCREEN_W - 210, 18, 0.65f, RGBA(255, 255, 255, 200));
    /* shards & seals */
    float cx = SCREEN_W / 2.0f;
    const SrcRect *sh = sprite_rect(SPRITES_SHARD);
    float pop = 1 + W.pl[0].shards_flash * 0.3f;
    W.pl[0].shards_flash = fmaxf(0, W.pl[0].shards_flash - 0.08f);
    r_sprite(&tex_sprites, sh, cx - 70, 30, sh->w / 2.0f, sh->h / 2.0f, pop, pop, 0, 0, 0xFFFFFFFF);
    text_printf(FONT_UI, cx - 56, 18, 0.9f, 0xFFFFFFFF, "%d", W.shards);
    for (int i = 0; i < 3; i++) {
        const SrcRect *s = sprite_rect((W.seal_mask >> i) & 1 ? SPRITES_SEAL : SPRITES_SEAL_EMPTY);
        r_sprite(&tex_sprites, s, cx + 20 + i * 30, 30, s->w / 2.0f, s->h / 2.0f, 0.8f, 0.8f, 0, 0, 0xFFFFFFFF);
    }
    if (W.boss_idx >= 0) boss_hud(&W.ents[W.boss_idx]);
    if (W.assist) text_draw(FONT_UI, TR("Modo Assistido", "Assist Mode"), 18, SCREEN_H - 30, 0.6f, RGBA(255, 210, 230, 200));
}

static void draw_banner(void) {
    if (W.banner_t <= 0) return;
    float a = fminf(1, W.banner_t / 20.0f);
    float in = W.state_t < 30 ? 1 : 1;
    (void)in;
    float y = 120 + (1 - a) * -20;
    float w = fmaxf(text_width(FONT_TITLE, W.banner, 0.9f), text_width(FONT_UI, W.banner_sub, 0.85f)) + 70;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, SCREEN_W / 2.0f - w / 2, y - 14, w, W.banner_sub[0] ? 86 : 60, col_alpha(0xFFFFFFFF, a * 0.95f));
    text_draw_center(FONT_TITLE, W.banner, SCREEN_W / 2.0f, y, 0.9f, col_alpha(RGBA(255, 236, 170, 255), a));
    if (W.banner_sub[0]) text_draw_center(FONT_UI, W.banner_sub, SCREEN_W / 2.0f, y + 40, 0.85f, col_alpha(0xFFFFFFFF, a));
}

static void draw_sign(void) {
    if (W.sign_alpha < 0.02f || W.sign_show < 0) return;
    const char *txt = W.sign_show == 0 ? SIGN_TEXT_WIIMOTE[g_lang][0] : power_hint(W.pl[0].ch, pads[0].nunchuk);
    if (W.sign_show == 0 && pads[0].nunchuk) txt = TR("Analógico: andar   •   A: pular (segure para pular mais alto)", "Stick: move   •   A: jump (hold to jump higher)");
#ifdef PLATFORM_SDL
    txt = sdl_hint(W.sign_show == 0 ? 0 : 1, W.pl[0].ch);
#endif
    const LevelDef *def = level_def(lvl_index);
    if (W.sign_show < 4 && def->signs[W.sign_show]) txt = LV_SIGN(def, W.sign_show);
    float w = fminf(SCREEN_W - 60, text_width(FONT_UI, txt, 0.8f) + 50);
    float y = SCREEN_H - 96 + (1 - W.sign_alpha) * 30;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, SCREEN_W / 2.0f - w / 2, y, w, 52, col_alpha(0xFFFFFFFF, W.sign_alpha));
    text_draw_wrapped(FONT_UI, txt, SCREEN_W / 2.0f - w / 2 + 22, y + 14, w - 44, 0.8f, col_alpha(0xFFFFFFFF, W.sign_alpha), true);
}

static void draw_pause(void) {
    r_rect(0, 0, SCREEN_W, SCREEN_H, RGBA(20, 10, 35, 150));
    float w = 340, h = 230, x = SCREEN_W / 2.0f - w / 2, y = 120;
    r_panel(&tex_sprites, sprite_rect(SPRITES_PANEL), 16, x, y, w, h, 0xFFFFFFFF);
    text_draw_center(FONT_TITLE, TR("Pausa", "Paused"), SCREEN_W / 2.0f, y + 18, 1.0f, RGBA(255, 236, 170, 255));
    static const char *opts_l[2][3] = {{"Continuar", "Voltar ao ponto de controle", "Sair para o mapa"},
                                       {"Continue", "Back to checkpoint", "Quit to map"}};
    const char *const *opts = opts_l[g_lang];
    for (int i = 0; i < 3; i++) {
        bool sel = W.pause_sel == i;
        float oy = y + 84 + i * 42;
        if (sel) {
            const SrcRect *ar = sprite_rect(SPRITES_ARROW);
            r_sprite(&tex_sprites, ar, x + 26 + sinf(g_frame * 0.2f) * 3, oy + 12, ar->w / 2.0f, ar->h / 2.0f, 0.8f, 0.8f, 0, 0, 0xFFFFFFFF);
        }
        text_draw(FONT_UI, opts[i], x + 48, oy, sel ? 1.0f : 0.9f, sel ? RGBA(255, 230, 150, 255) : RGBA(220, 210, 235, 255));
    }
}

void world_draw(void) {
    world_draw_parallax();
    /* gameplay layers use integer camera to keep tiles crisp */
    level_draw_tiles();
    level_draw_decor();
    ents_draw(0);
    particles_draw(false);
    ents_draw(1);
    for (int i = MAX_PLAYERS - 1; i >= 0; i--) player_draw(&W.pl[i]);
    level_draw_water_front();
    if (par_theme == THEME_NIGHT) {
        /* moonlight wash, then warm light pools around lanterns, checkpoints and the princesses */
        r_rect(0, 0, SCREEN_W, SCREEN_H, RGBA(12, 18, 60, 95));
        r_blend(BLEND_ADD);
        const SrcRect *g = sprite_rect(SPRITES_P_GLOW);
        int cx = (int)floorf(cam_x), cy = (int)floorf(cam_y);
        for (int i = 0; i < W.ent_count; i++) {
            Ent *e = &W.ents[i];
            if (!e->active || (e->type != ENT_LANTERN && e->type != ENT_CHECKPOINT && e->type != ENT_PORTAL)) continue;
            float x = e->x + e->w / 2 - cx, y = e->y + 8 - cy;
            if (x < -120 || x > SCREEN_W + 120) continue;
            float fl = 1 + sinf(g_frame * 0.09f + i) * 0.05f;
            r_sprite(&tex_sprites, g, x, y, g->w / 2.0f, g->h / 2.0f, 5.5f * fl, 5.5f * fl, 0, 0, RGBA(255, 200, 120, 110));
        }
        for (int i = 0; i < MAX_PLAYERS; i++) {
            Player *p = &W.pl[i];
            if (!p->active || p->state == PS_WAITING) continue;
            r_sprite(&tex_sprites, g, p->x + p->w / 2 - cx, p->y + p->h / 2 - cy, g->w / 2.0f, g->h / 2.0f, 4.5f, 4.5f, 0, 0,
                     col_alpha(CHAR_DEFS[p->ch].color, 0.28f));
        }
        r_blend(BLEND_ALPHA);
    }
    particles_draw(true);
    /* foreground silhouettes */
    {
        const Texture *fg = &tex_bg[BG_FG];
        float y = level_height_px() - cam_y - 74;
        float off = fmodf(cam_x * 1.3f, (float)fg->img->w);
        for (float x = -off; x < SCREEN_W; x += fg->img->w) r_image(fg, NULL, floorf(x), floorf(y), fg->img->w, fg->img->h, RGBA(255, 255, 255, 235));
    }
    /* soft vignette */
    r_rect_grad(0, 0, SCREEN_W, 60, RGBA(10, 20, 30, 90), RGBA(10, 20, 30, 0));
    r_rect_grad(0, SCREEN_H - 50, SCREEN_W, 50, RGBA(10, 20, 30, 0), RGBA(10, 20, 30, 110));

    draw_hud();
    draw_sign();
    draw_banner();
    if (W.state == WS_PAUSED) draw_pause();
    r_fade_draw(W.fade, RGBA(0, 0, 0, 255));
}
