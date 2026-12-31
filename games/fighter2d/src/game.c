/* Silkfist: a 2D fighting game made with Hitframe, the fighting kit in src/kit. */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
#ifdef MOTE_HOST
#include <stdlib.h>
#include <stdio.h>
static int s_frame;
#endif
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "kit/fk.h"
#include "kit/fk_rules.inc"
#include "kit/fk_mind.inc"
#define FK_KEEP 1      /* no fighter here is made of PNG drawings: one place for unpacked ones is enough */
#include "kit/fk_art.inc"
#include "kit/fk_live.inc"
#include "kit/fk_show.inc"
#include "gen/names.h"
#include "hooks.inc"
#include "gen/all.h"
#include "sound.inc"
#include "stage_town.h"
#include "big_art.h"
#include "heads.h"
#define HEADS (int)(sizeof HEAD / sizeof HEAD[0])
#include "view.inc"
enum { PG_TITLE, PG_PICK, PG_FIGHT, PG_PAUSE, PG_STEP, PG_MOVES, PG_HELP, PG_RESULT, PG_GONE };
static FkFight s_g; static FkMind s_ai[2]; static FkGauge s_gauge;
static uint8_t s_page, s_row, s_me, s_foe = 1, s_level = 0, s_train, s_dummy, s_boxes, s_picking, s_top, s_auto, s_tape; static uint8_t s_back; static float s_acc; static uint8_t s_was; static uint16_t s_tapeat, s_tapen; static uint8_t s_rec[300]; static uint32_t s_seed = 1;
static void one_step(uint8_t mine);
static uint8_t s_linked; static char s_gone[56]; static void lk_open(void); static void lk_draw(uint16_t *fb); static int lk_side(void);
#include "pages.inc"
#include "link.inc"
static uint8_t pad(void) {      /* one direction at a time: the newest one counts */
    const MoteInput *in = mote->input(); static const uint8_t ID[4] = { MOTE_BTN_LEFT, MOTE_BTN_RIGHT, MOTE_BTN_UP, MOTE_BTN_DOWN }; int d = -1; uint32_t t = 0xFFFFFFFF;
    for (int i = 0; i < 4; i++) if (mote_pressed(in, ID[i]) && in->hold_ms[ID[i]] < t) { t = in->hold_ms[ID[i]]; d = i; }
    return (uint8_t)((d >= 0 ? 1 << d : 0) | (mote_pressed(in, MOTE_BTN_A) ? FK_A : 0) | (mote_pressed(in, MOTE_BTN_B) ? FK_B : 0) | (mote_pressed(in, MOTE_BTN_LB) ? FK_LB : 0) | (mote_pressed(in, MOTE_BTN_RB) ? FK_RB : 0));
}
static uint8_t dummy(void) {      /* what the other one does in practice */
    const FkFighter *f = &s_g.f[1]; const int away = f->x > s_g.f[0].x ? FK_RIGHT : FK_LEFT;
    switch (s_dummy) { case D_CROUCH: return FK_DOWN; case D_JUMP: return s_g.t % 70 < 6 ? FK_UP : 0; case D_FIGHT: return fk_mind(&s_ai[1], &s_g, 1); case D_TAPE: return s_tapen ? s_rec[s_tapeat++ % s_tapen] : 0;
    case D_GUARD: { const FkMove *m = fk_move(&s_g.f[0]); return m && m->nhit && !(m->hit[0].guard & FK_G_STAND) ? FK_DOWN : (uint8_t)(m || f->state == FK_GUARD ? away : 0); } default: return 0; }
}
static void one_step(uint8_t mine) {
    uint8_t other = 0; if (s_auto) mine = fk_mind(&s_ai[0], &s_g, 0);
    if (s_tape == 1) { if (s_tapen < sizeof s_rec) s_rec[s_tapen++] = mine; else { s_tape = 0; s_dummy = D_TAPE; s_tapeat = 0; } other = mine; mine = 0; } else other = s_train ? dummy() : fk_mind(&s_ai[1], &s_g, 1);
    fk_step(&s_g, mine, other);
#ifdef MOTE_HOST
    if (getenv("FK_LOG")) for (int i = 0; i < s_g.nev; i++) { const FkEvent *e = &s_g.ev[i]; const FkMove *m = fk_move(&s_g.f[e->who & 1]); if (e->what == FK_EV_HIT || e->what == FK_EV_WALL || e->what == FK_EV_FREEZE || e->what == FK_EV_KO) fprintf(stderr, "LOG %d %s %d %s %d\n", s_frame, e->what == FK_EV_HIT ? "hit" : e->what == FK_EV_WALL ? "wall" : e->what == FK_EV_KO ? "ko" : "super", e->who, m ? m->name : "-", s_g.f[!(e->who & 1)].combo); }
#endif
    fk_gauge(&s_gauge, &s_g); view_step(&s_g); snd_step();
}
static void g_init(void) {
    fk_art_start(mote->alloc); for (int w = 0; w < 2; w++) { s_live[w] = mote->alloc(sizeof(FkLive)); memset(s_live[w], 0, sizeof(FkLive)); }
    stage_start(); big_start(); mote_seen(); snd_start();
#ifdef MOTE_HOST
    if (getenv("FK_SEED")) s_seed = (uint32_t)atoi(getenv("FK_SEED")); if (getenv("FK_AUTO")) s_auto = 1; if (getenv("FK_LEVEL")) s_level = (uint8_t)atoi(getenv("FK_LEVEL"));
#endif
    begin(2);
#ifdef MOTE_HOST
    { const char *q = getenv("FK_SHOW"); if (q && q[0] && q[1]) { s_show[0] = (uint8_t)(q[0] - '0'); s_show[1] = (uint8_t)(q[1] - '0'); if (q[2]) { s_me = s_show[0]; s_foe = s_show[1]; begin(0); s_g.winner = 0; s_page = PG_RESULT; } } }      /* "23": these two on the title; "23r": the result page of the first */
#endif
}
static void g_update(float dt) {
    static uint8_t first = 1; if (first) { first = 0; mote->set_fps_limit(60); }      /* the engine forgets a limit that is set in init */
    static uint8_t mute, page; const MoteInput *in = mote->input(); uint8_t b = pad(); mute &= b; b &= (uint8_t)~mute; if (dt > .1f) dt = .1f;
#ifdef MOTE_HOST
    s_frame++;
#endif
    if (s_bye && !--s_bye) mote->link_stop();
    const bool link = s_linked; if (link) lk_update(in, dt, b); else { s_seed = s_seed * 1664525u + (uint32_t)b + 1; page_keys(in); } if (page != s_page) { page = s_page; mute |= b & FK_BUTTONS; b &= 15; }      /* the button that closed a page is not a blow */
    big_page(s_page == PG_TITLE ? BIG_TITLE : s_page == PG_RESULT && s_g.winner < 2 ? BIG_RESULT : BIG_NONE, s_page == PG_TITLE ? s_show[0] : s_g.f[s_g.winner & 1].who, s_page == PG_TITLE ? s_show[1] : s_g.f[s_g.winner & 1].who);
    if (link || s_linked) { s_picks = s_linked && s_page == PG_PICK ? (uint8_t)(s_me + 1 + s_foe * 16) : 0; }
    else { s_picks = s_page == PG_PICK ? (uint8_t)(s_me + 1 + s_foe * 16) : 0;
    if (s_page == PG_FIGHT || s_page == PG_TITLE || s_page == PG_PICK || s_page == PG_GONE || (s_page == PG_HELP && s_back == PG_TITLE)) {
        s_acc += dt * 60; int n = (int)(s_acc + .02f); s_acc -= n; if (s_acc < 0) s_acc = 0; if (n > 4) n = 4;
        while (n-- > 0 && s_page != PG_RESULT) { one_step(s_page == PG_FIGHT ? b : 0); if (s_g.phase == FK_OVER) { if (s_page == PG_FIGHT) { s_page = PG_RESULT; s_row = 0; sfx(SX_WIN, .9f); } else { const uint8_t p = s_page; begin(2); s_page = p; } } }
    } else snd_step(); }
    s_behind = s_page == PG_FIGHT || s_page == PG_PAUSE || s_page == PG_STEP || s_page == PG_MOVES || (s_page == PG_RESULT && s_g.winner == 2);
    big_step(&s_g, dt * 60); if (s_big.kind == BIG_SUPER && s_big.stage > 1) s_behind = 0;
    s_was = b; __atomic_store_n(&s_job, 0, __ATOMIC_SEQ_CST);
}
static void g_band(uint16_t *fb, int y0, int y1) {      /* called on both cores: each takes a figure and draws it, the first to finish paints the backdrop; everything else is quick and follows in g_overlay */
    (void)y0; (void)y1; int j; while ((j = __atomic_fetch_add(&s_job, 1, __ATOMIC_SEQ_CST)) < 3) { if (j < 2) fk_live_draw(s_live[j]); else if (s_behind == 1) backdrop(fb, &s_g); }
}
static void g_overlay(uint16_t *fb) { page_draw(fb); }
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = g_band, .overlay = g_overlay, .config = { .max_shadows = 1 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Silkfist", "austinio7116");
MOTE_GAME_VERSION("0.11.3");
