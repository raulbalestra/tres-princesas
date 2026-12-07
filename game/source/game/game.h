/* Gameplay: players (princesses), entities, boss and the world state for a stage. */
#pragma once
#include "core.h"
#include "input.h"
#include "level.h"

#define MAX_ENTS 256

/* ------------------------------------------------------------------ player */
typedef enum {
    PS_NORMAL, PS_ATTACK, PS_DASH, PS_HURT, PS_DEAD, PS_RESCUE, PS_VICTORY, PS_WAITING
} PlayerState;

typedef struct {
    /* tuning per princess (see GAME_DESIGN.md) */
    float max_speed, accel, decel, air_accel;
    float jump_vel, gravity, max_fall;
    int hp_max;
    float hit_w, hit_h;
    const char *name, *title;
    u32 color;                  /* signature colour (particles, UI) */
    const char *title_en;
} CharDef;
#define CHAR_TITLE(i) TR(CHAR_DEFS[i].title, CHAR_DEFS[i].title_en)
extern const CharDef CHAR_DEFS[3];

typedef struct {
    bool active;
    int id, ch;
    PlayerState state;
    int state_t;
    float x, y, vx, vy, w, h;       /* hitbox top-left */
    int facing;                     /* 1 right, -1 left */
    bool grounded, was_grounded;
    int coyote, jump_buf, air_jumps;
    bool jumping;                   /* rising from a jump (variable height) */
    int hp, hp_max, invuln;
    int attack_t, attack_cd, combo;
    int power_cd;
    float levitate;                 /* Estela: remaining float time */
    bool shield;                    /* Flora: bubble active */
    bool crouch;                    /* holding down on the ground: smaller hitbox, slow */
    bool swim;                      /* body in deep water: swimming physics */
    bool swim_surface;              /* swimming with the head out of the water (can leap out) */
    int stroke_t;                   /* frames since the last swim stroke (animation) */
    float shield_energy;
    bool dash_air_used;
    int platform;                   /* entity index of the platform under the feet, -1 none */
    float safe_x, safe_y;           /* last safe standing spot (pit/water recovery) */
    float anim_t, stride, squash, tilt;
    float trail_x[6], trail_y[6];
    int trail_n;
    bool assist;
    float shards_flash;
} Player;

/* ------------------------------------------------------------------ entities */
typedef struct {
    u8 type;
    bool active;
    float x, y, w, h, vx, vy;
    float hx, hy;                   /* home / origin */
    int hp, state, dir, flash, owner;
    float t, arg;
    bool on_screen;
} Ent;

/* ------------------------------------------------------------------ world */
typedef enum { WS_PLAYING, WS_PAUSED, WS_DYING, WS_COMPLETE } WorldState;

typedef struct {
    WorldState state;
    int state_t;
    Player pl[MAX_PLAYERS];
    Ent ents[MAX_ENTS];
    int ent_count;
    int hitstop;
    float trauma;
    float cam_tx, cam_ty, look;
    int shards, shards_total, seals, seal_mask;
    float check_x, check_y;
    int timer_frames;
    int pause_sel;
    /* banner (title cards, "Checkpoint!") */
    char banner[64], banner_sub[96];
    int banner_t;
    int sign_idx;                   /* sign in range this frame (-1 none) */
    int sign_show;                  /* sign text being shown (fades out) */
    float sign_alpha;
    /* boss arena */
    bool boss_started, boss_dead, gates_closed;
    float arena_l, arena_r;
    int boss_idx;
    float fade;
    bool assist;
    int main_char;
} World;

extern World W;

/* world.c */
void world_start(int main_char, bool assist, int level_idx);
void world_parallax_menu(void);   /* reset parallax framing/theme for menu backdrops */
void world_update(void);
void world_draw(void);
void world_draw_parallax(void);       /* reused by menus */
void world_shake(float amount);
void world_hitstop(int frames);
void world_banner(const char *title, const char *sub, int frames);
int ent_spawn(int type, float x, float y);
Player *nearest_player(float x, float y, float *dist);
bool world_finished(void);

/* player.c */
void player_init(Player *p, int id, int ch, float x, float y, bool assist);
void player_update(Player *p, PadState *pad);
void player_draw(Player *p);
void player_hurt(Player *p, int dmg, float from_x);
void player_bounce(Player *p, float vy);
bool player_vulnerable(Player *p);
Rect player_rect(Player *p);
Rect player_attack_rect(Player *p, int *damage);
void player_respawn(Player *p, float x, float y);

/* entities.c */
void ents_load_from_level(void);
void ents_update(void);
void ents_draw(int layer);          /* 0 = behind players, 1 = front */
void ent_damage(Ent *e, int dmg, float from_x);
bool ent_is_enemy(const Ent *e);
Rect ent_rect(const Ent *e);
bool ent_platform_collide(Player *p, float old_bottom);   /* moving platforms */

/* boss.c */
void boss_init(Ent *e);
void boss_update(Ent *e);
void boss_draw(Ent *e);
void boss_damage(Ent *e, int dmg, float from_x);
void boss_hud(Ent *e);
