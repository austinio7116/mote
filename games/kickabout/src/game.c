/* Football (working title). play.inc: ball, men, rules; brain.inc: how the players think; tick.inc: a step of the match and a person's buttons; view.inc: the picture; hud.inc: what is written over it. */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
static int env(const char *k, int d) { const char *e = getenv(k); return e ? atoi(e) : d; }
#endif
#include "play.inc"
#include "brain.inc"
#include "tick.inc"
#include "view.inc"
#include "teams.h"
#include "hud.inc"
#ifdef MOTE_HOST
#include "bot.inc"
static float s_bot = -1;
#endif
#include "sounds.inc"
#ifdef MOTE_HOST
static MoteInput s_fake; static int s_robot; static void plan_search(void); static const MoteInput *IN_(void) { return s_robot ? &s_fake : mote->input(); }      /* a robot may press the buttons on the pages */
#else
#define IN_() mote->input()
#endif
#include "run.h"
#include "front.inc"
#include "lucky.h"
#include "run.inc"
#include "drill.inc"
#include "rundraw.inc"
#include "replay.inc"
#ifdef MOTE_HOST
static void g_update(float dt);
#include "robot.inc"
#endif
static void pads(void) { const MoteInput *in = IN_(); Pad *p = &s_pad[0]; p->x = (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT)); p->y = (float)(mote_pressed(in, MOTE_BTN_DOWN) - mote_pressed(in, MOTE_BTN_UP)); const uint8_t a = p->a, b = p->b; p->a = mote_pressed(in, MOTE_BTN_A); p->b = mote_pressed(in, MOTE_BTN_B); p->l = mote_pressed(in, MOTE_BTN_LB); p->r = mote_pressed(in, MOTE_BTN_RB); p->pa = mote_just_pressed(in, MOTE_BTN_A); p->pb = mote_just_pressed(in, MOTE_BTN_B); p->pr = mote_just_pressed(in, MOTE_BTN_RB); p->ra = a && !p->a; p->rb = b && !p->b; }
static int s_quick;      /* tests: no replays by themselves */
static void g_init(void) {
    mote->set_fps_limit(60); s_rng = (uint32_t)mote->micros() | 1; view_init(); recall(); run_recall(); demo(); s_seen = 1; mote->audio_set_stream(fill);
#ifdef MOTE_HOST
    bot_way = bot_drill; if (getenv("FB_SEED")) s_rng = env("FB_SEED", 1) * 7919; if (getenv("FB_BOT")) s_bot = atof(getenv("FB_BOT")); if (getenv("FB_PAGE")) { s_page = env("FB_PAGE", 0); s_help = env("FB_HELP", 0); s_sqt = env("FB_TEAM", 0); s_sqk = env("FB_MAN", 10); s_forcup = env("FB_CUP", 0); if (s_page == PG_CUP) { cup_new(s_pick[0]); C.won = env("FB_WON", 0); } }
    s_quick = getenv("UD_ROBOT") || getenv("UD_PLAN") || getenv("FB_NOREP"); if (getenv("UD_PLAN")) plan_search(); if (getenv("UD_ROBOT")) robot_runs(); run_env();
    if (!getenv("UD") && (getenv("FB_HOME") || getenv("FB_CPU") || getenv("FB_BOT"))) { s_level = env("FB_LEVEL", 3); s_grass = env("FB_PITCH", 0); s_mins = env("FB_MINS", 4); s_forcup = env("FB_CUP", 0); if (s_forcup) cup_new(env("FB_HOME", 0)); play(env("FB_HOME", 0), env("FB_AWAY", 1)); if (env("FB_CPU", 0)) { D_[0].cpu = 1; G.ctl[0] = -1; } if (getenv("FB_DRAW")) G.decide = env("FB_DRAW", 0); if (env("FB_PENS", 0)) { G.decide = 1; G.score[0] = G.score[1] = 1; shootout(); } if (getenv("FB_THROW")) restart(K_THROW, 0, HX, (float)env("FB_THROW", 0)); if (getenv("FB_CHIP")) { const int o = env("FB_CHIP", 25); for (int i = 1; i < 22; i++) if (i != 11) { P[i].x = i & 1 ? 70 : -70; P[i].y = -FWD(0) * 20; } G.state = ST_PLAY; G.kind = 0; P[10].x = 12; P[10].y = FWD(0) * (HY - 62); P[10].fx = 0; P[10].fy = FWD(0); P[11].x = 4; P[11].y = FWD(0) * (HY - o); G.owner = 10; G.ctl[0] = 10; B.x = 12; B.y = P[10].y + FWD(0) * 5; } if (getenv("FB_SKILL")) { const float f = FWD(0); for (int i = 0; i < 22; i++) { P[i].x = i & 1 ? 92 : -92; P[i].y = -f * (60 + i * 3); } P[8].x = -30; P[8].y = 0; P[8].fx = 1; P[8].fy = 0; P[8].vx = env("FB_SKILL", 40); P[8].skill = 1; P[15].x = -4; P[15].y = 1; P[15].fx = -1; P[15].fy = 0; G.state = ST_PLAY; G.kind = 0; G.owner = 8; G.ctl[0] = 8; B.x = -25; B.y = 0; } if (getenv("FB_SPOT")) { float x = 1, y = 1; sscanf(getenv("FB_SPOT"), "%f %f", &x, &y); for (int i = 0; i < 22; i++) P[i].y = -y * (i + 1) * 4; P[8].x = x * (HX - 22); P[8].y = y * (HY - 18); G.state = ST_PLAY; G.kind = 0; G.owner = 8; G.ctl[0] = 8; B.x = P[8].x; B.y = P[8].y; s_cx = B.x; s_cy = B.y; } if (getenv("FB_SAVE")) { const float f = FWD(0); for (int i = 0; i < 22; i++) if (!KEEPER(i)) { P[i].x = i & 1 ? 100 : -100; P[i].y = 60 * f; } Man *m = &P[9]; m->x = env("FB_X", 0); m->y = f * (HY - 62); m->fx = 0; m->fy = f; P[11].x = m->x * .3f; P[11].y = f * (HY - 6); G.state = ST_PLAY; G.kind = 0; owner_set(9); G.ctl[0] = 9; B.x = m->x; B.y = m->y + f * 2; s_cx = 0; s_cy = m->y; shot_(9, env("FB_SIDE", 0) * .01f, .35f, env("FB_Z", 0) * .01f); } if (getenv("FB_AIR")) { const float f = FWD(0); for (int i = 0; i < 22; i++) if (KEEPER(i) == 0) { P[i].x = i & 1 ? 100 : -100; P[i].y = -f * i * 5; } Man *m = &P[9]; P[14].x = 40; P[14].y = f * (HY - 75); P[7].x = 84; P[7].y = f * (HY - 40); m->x = -4; m->y = f * (HY - env("FB_AIR", 40)); m->fy = f; m->vy = f * env("FB_V", 0); m->skill = m->shoot = 1; G.state = ST_PLAY; G.kind = 0; G.owner = -1; G.ctl[0] = 9; G.recv = 9; G.passer = 7; G.last = G.lastkick = 7; B.x = 78; B.y = m->y + f * env("FB_AHEAD", 0); B.z = 0; const float T = 1.15f, z = env("FB_Z", 8); B.vx = (m->x - 78) / T * 1.15f; B.vz = (z + GRAVITY * T * T * .5f) / T; s_cx = B.x; s_cy = B.y; } if (getenv("FB_CLOCK")) { G.clock = env("FB_CLOCK", 0); G.half = G.clock > 45; } }
#endif
}
static void g_update(float dt) {
    if (dt > .05f) dt = .05f;
    if (s_page != PG_MATCH) { front_tick(dt); memset(s_pad, 0, sizeof s_pad); if (s_run && s_page > PG_SQUAD) { s_time += dt; return; } if (s_page != PG_MATCH && s_page != PG_RESULT) { if (G.state == ST_END && G.t > 2) demo(); match_tick(dt); } camera(dt); return; }
    if (s_rpon) { rp_tick(dt); return; } if (s_rpopen > 0) s_rpopen -= dt; match_page(dt); if (s_rpon || s_pause) return; if (s_page != PG_MATCH) return;
#ifdef MOTE_HOST
    if (s_bot >= 0) bot(0, s_bot, dt); else
#endif
    pads();
    match_tick(dt * .5f); s_pad[0].pa = s_pad[0].pb = s_pad[0].pr = s_pad[0].ra = s_pad[0].rb = 0; match_tick(dt * .5f); if (s_run) { run_tick(dt); drill_tick(dt); if (s_page != PG_MATCH) return; } camera(dt); if (s_skt > 0) s_skt -= dt; if (s_airt > 0) s_airt -= dt;
    rp_record(dt); if (G.state != ST_GOAL) s_rpdone = 0; else if (G.t > 1.75f && !s_rpdone && !G.shootout && !s_drill && !s_quick) { s_rpdone = 1; rp_goal(); }
#ifdef MOTE_HOST
    if (getenv("FB_LOG")) { static int lp = -1, lo = -1; if (G.passer >= 0 && G.recv >= 0 && lp != G.passer) { const int sx = (int)(P[G.recv].x * ZOOM) + s_ox, sy = (int)(P[G.recv].y * ZOOM) + s_oy; printf("PASS team %d to %d %d %s\n", TEAM(G.passer), sx, sy, sx > 1 && sx < 126 && sy > 12 && sy < 132 ? "seen" : "UNSEEN"); } lp = G.passer; if (G.owner >= 0 && lo >= 0 && TEAM(lo) != TEAM(G.owner)) printf("TURN team %d\n", TEAM(G.owner)); if (G.owner >= 0) lo = G.owner; const int bx = (int)(B.x * ZOOM) + s_ox, by = (int)(B.y * ZOOM) + s_oy; if (G.state == ST_PLAY && (bx < 2 || bx > 125 || by < 12 || by > 127)) printf("BALLOUT %d %d\n", bx, by); { static int st = -1, fn, sv, bt; fn++; if (G.state != st && G.state == ST_GOAL) printf("GOAL at %d team %d how %d from %d own %d pass %d score %d-%d\n", fn, 1 - G.team, s_shotair, (int)s_shotd, G.own, G.crossed, G.score[0], G.score[1]); if (ST[1].saves + ST[0].saves != sv) { sv = ST[1].saves + ST[0].saves; printf("SAVE at %d from %d\n", fn, (int)s_shotd); } if (s_skt > 1.05f && s_skbeat > 0 && bt != s_sk) { printf("SKILL at %d %s\n", fn, SK[s_sk].name); } bt = s_skt > 1.05f ? s_sk : 0; fflush(stdout); if (G.state != st) printf("STATE %d kind %d t %.2f\n", G.state, G.kind, s_time); st = G.state; } static int np, ns, fr; fr++; if (getenv("FB_SKILL") || getenv("FB_AIR") || getenv("FB_SAVE")) { const int w = getenv("FB_SAVE") ? 11 : getenv("FB_AIR") ? 9 : 8; if (w == 11) printf("AT %d %d %d - beat %d\n", (int)(P[11].x * ZOOM) + s_ox, (int)(P[11].y * ZOOM) + s_oy, P[11].st, (int)B.z); else if (w == 9) printf("AT %d %d %d - beat %d\n", (int)(P[9].x * ZOOM) + s_ox, (int)(P[9].y * ZOOM) + s_oy, P[9].st, (int)B.z); else printf("AT %d %d %d %s beat %d\n", (int)(P[8].x * ZOOM) + s_ox, (int)(P[8].y * ZOOM) + s_oy, P[8].trick, s_sk ? SK[s_sk].name : "-", s_skbeat); } if (n_poke != np || n_slide != ns) printf("TACKLE %s at picture %d\n", n_slide != ns ? "slide" : "standing", fr); np = n_poke; ns = n_slide; for (int i = 0; i < NP; i++) if (P[i].guard > 1.0f && P[i].guard < 1.02f) printf("GUARD man %d picture %d at %d %d\n", i, fr, (int)(P[i].x * ZOOM) + s_ox, (int)(P[i].y * ZOOM) + s_oy); }
    if (getenv("FB_CAM")) { static float ox, oy; const int o = G.owner, c = G.ctl[0]; int seen = 0, ahead = 0, back = 0, thr = 0; const int bx = (int)(B.x * ZOOM) + s_ox, by = (int)(B.y * ZOOM) + s_oy; for (int i = 1; i < 22; i++) { if (i == 11 || i == o || P[i].st == OFF) continue; const int x = (int)(P[i].x * ZOOM) + s_ox, y = (int)(P[i].y * ZOOM) + s_oy, on = x > 2 && x < 126 && y > 18 && y < 126; if (i < 11) seen += on; else if ((P[i].y - B.y) * FWD(0) < 0) { thr++; back += on; } } if (o >= 0) { const float fx = P[o].fx, fy = P[o].fy; float t = 999; if (fx > .1f) t = fminf(t, (127 - bx) / fx); if (fx < -.1f) t = fminf(t, -bx / fx); if (fy > .1f) t = fminf(t, (127 - by) / fy); if (fy < -.1f) t = fminf(t, (13 - by) / fy); ahead = (int)t; } const int q = s_aim[0]; int aim = -1; if (q >= 0) { const int x = (int)(P[q].x * ZOOM) + s_ox, y = (int)(P[q].y * ZOOM) + s_oy; aim = x > 2 && x < 126 && y > 18 && y < 126; } const int cx = c >= 0 ? (int)(P[c].x * ZOOM) + s_ox : 64, cy = c >= 0 ? (int)(P[c].y * ZOOM) + s_oy : 64; printf("CAM %d %d %d %d %d %d %d %d %d %d %.2f %.2f %.2f\n", G.state, o < 0 ? -1 : TEAM(o), bx, by, seen, ahead, aim, back, thr, cx > 2 && cx < 126 && cy > 18 && cy < 126, len2(s_cx - ox, s_cy - oy), s_cx, s_cy); ox = s_cx; oy = s_cy; }      /* what the camera shows: design/camera.sh */
#endif
     }
static void g_overlay(uint16_t *fb) { if (s_page == PG_MATCH) { if (s_rpon) { rp_draw(fb); return; } hud(fb); if (s_pause) draw_pause(fb); if (s_rpopen > 0) rp_wipe(fb, 1 - s_rpopen / WIPE, 0); } else draw_front(fb); }
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = band_, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Kickabout", "austinio7116");
MOTE_GAME_VERSION("0.11.0");
