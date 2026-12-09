/*
 * Grand Thumb Auto VI — the play state the game loop (game.c), the couple
 * (couple.c) and the phone (phone.c) share.
 */
#ifndef PLAY_H
#define PLAY_H
#include "gt6.h"

/* you: driving g_car[g_pc], or on foot at (g_fx, g_fz) */
extern int   g_pc, g_onfoot;
extern float g_fx, g_fz, g_fyaw, g_fanim, g_fspeed;
extern int   g_cash, g_wanted;
extern float g_time, g_tod;
extern Vec3  g_cam;
extern const MoteFont *g_fmed, *g_fbig;
void say(const char *m, float t, uint16_t col);       /* big centre-screen message */
void crime(int stars);
void play_sfx(const MoteSfx *s, float gain);
int  find_road(int tx, int tz, float *x, float *z);
int  project(Vec3 p, int *sx, int *sy);      /* world -> screen, this frame's camera */

/* ---- guns (weapons.c) ---- */
extern int g_weapon; extern uint8_t g_wown; extern uint16_t g_ammo[4];
void weapons_update(const MoteInput *in, float dt, int on_foot_controls);
void weapons_next(void);
void weapons_blow_up(int car);     /* a car going up: fire, smoke, the blast */
void weapons_partner_shot(float x, float z, float tx, float tz);
/* you: health and armour (armour takes hits first); hurt, and at 0 you're wasted */
extern float g_hp, g_armour;
void player_hurt(float dmg);
/* the story (missions.c) */
void missions_on_fail(const char *why);
int  missions_update(const MoteInput *in, float dt);   /* 1 while a scene or front page holds the world */
void missions_draw(Vec3 cam);
void missions_overlay(uint16_t *fb);
int  missions_scene_cam(Vec3 *cam, Vec3 *tgt);
int  missions_markers(float *x, float *z, uint16_t *col, int max);
int  missions_active(void);
int  missions_paused(void);        /* a scene or a front page is up */
void missions_on_post(int hype);
int  missions_story(void);
void missions_set_story(int n);
void couple_beacon(float x, float z, int cell, Vec3 cam);
int  weapons_pose(void);           /* holding a gun out */
void weapons_draw(Vec3 cam);
void weapons_hud(uint16_t *fb);

/* ---- the couple: Dex and Roxy (couple.c) ---- */
extern int   g_me;                 /* who you are playing: 0 Dex, 1 Roxy */
extern float g_vibe;               /* how the two of you are getting on, 0..100 */
extern int   g_loot;               /* heist money you're carrying, not yet banked */
void couple_init(void);
void couple_update(float dt);      /* the partner, the Vibe, dates, jobs */
void couple_swap(void);            /* B: play as the other one */
void couple_draw(Vec3 cam, Vec3 fwd);
void couple_overlay(uint16_t *fb);
void couple_event(int ev);         /* something happened that the partner has a view on */
enum { EV_CRASH, EV_HIT_PED, EV_BUSTED, EV_SINK, EV_CASH, EV_CARJACK, EV_WANTED };
const char *couple_caption(int *hype);   /* what a ThumbTok clip of this moment says, and how good it is */
int   couple_markers(float *x, float *z, uint16_t *col, int max);   /* for the phone map */
const char *couple_name(int who);
int   couple_look(void);           /* the sprite row for whoever you're playing */
int   couple_together(void);
int   couple_talking(void);        /* a subtitle is on screen */
void  couple_place_partner(float x, float z, float yaw);   /* the opening: side by side */
void  couple_request_meet(void);   /* phone: come to me */
void  couple_split(void);          /* phone: see you later */
int   couple_partner_mode(void);   /* 1 = with you */
int   couple_switching(void);      /* the switch fly-over is under way (the world waits) */
void  couple_switch_cam(float dt, Vec3 *cam, Vec3 *tgt);

/* ---- the phone (phone.c) ---- */
int   phone_update(const MoteInput *in, float dt);   /* 1 while open (the game pauses) */
void  phone_open(void);
void  phone_overlay(uint16_t *fb);
void  phone_text(const char *from, const char *text);  /* a new text message (with a ping) */
void  phone_tick(float dt);
int   phone_followers(void);
void  phone_set_followers(int n);
void  save_game(void);
/* Putt Putt Paradise (minigolf.c): a full-screen mini-game the world waits for */
void  minigolf_start(void);
int   minigolf_update(const MoteInput *in, float dt);
int   minigolf_active(void);
void  minigolf_overlay(uint16_t *fb);             /* write the save now (game.c) */        /* likes trickle in on your clips while you play */
#endif
