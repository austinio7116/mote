/*
 * Caldera — a pinball climb. The sea's pearl has rolled down to the roots of a waking volcano; flip it back up through five
 * realms with the lava rising behind. Every room is a trial (tables.h), a pair of doors says what the next one is and what it
 * pays (words.h), and a guardian waits at the top of each realm (guard.inc). play.inc: the pearl. draw.inc: the pictures.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
#include <stdio.h>
#endif
#include "tables.h"
#include "words.h"
#define NOINL __attribute__((noinline))
#ifdef MOTE_MODULE_BUILD
#define HOT_(n) __attribute__((noinline, section(".ramtext." #n)))      /* runs from memory, not flash: the parts that touch every pixel */
#else
#define HOT_(n) __attribute__((noinline))
#endif
#define RGB MOTE_RGB565
#define CH 144
#define STEPS 5                      /* rooms in a realm: four trials and the guardian */
#define TOP 4
#define HH (CH * STEPS)
#define SLOT 14                      /* things in a room, at most */
#define BR 3.5f                      /* the pearl */
#define FLX 38.0f                    /* flipper hinge */
#define FLY 125.0f
#define GRAV 215.0f
#define VMAX 330.0f
#define DEEP 137.0f                  /* lava past this line of a room: its flippers are gone */
enum { ST_TITLE, ST_PEARL, ST_STORY, ST_HOW, ST_REALM, ST_PLAY, ST_PICK, ST_DOORS, ST_MARKET, ST_MEET, ST_PAUSE, ST_OVER, ST_WON };
typedef struct { float x, y, vx, vy, tx[8], ty[8], stuck, held, rt, rx, ry, lpt, aim, ang, life, ride; uint8_t on, small, frost, rise, kick, fresh, wet, lp; int8_t rc; } Ball;
typedef struct { float x, y, bx, by, t, lit, v; int8_t a, b; uint8_t kind, done, hits, up; } Obj;
typedef struct { uint8_t room, have, open, curse, gift, miss, done, prog, need, next, awake, star; float t, timer, sx, sy; } Step;
typedef struct { float x, y, vx, vy; uint8_t on, kind; } Fire;
typedef struct { float a, w, burn; uint8_t up; } Flip;                     /* a: 0 at rest .. 1 raised */
typedef struct { float x, y, vx, vy, t, max; uint16_t c; } Bit;
typedef struct { float x, y, t; int v; const char *s; } Pop;
#define NB 5
static Ball s_b[NB]; static Obj s_o[STEPS * SLOT]; static uint8_t s_no[STEPS]; static Step s_s[STEPS]; static Fire s_f[8]; static Flip s_fl[2]; static Bit s_bit[190]; static int s_nbit; static Pop s_pop[8]; static int s_npop;
static int s_st, s_realm, s_ch, s_hp, s_hpmax, s_sel, s_page, s_ret, s_offer[5], s_noffer, s_after, s_msel, s_heat, s_chain, s_bumps, s_shellused, s_netused, s_bubused, s_newbest, s_pearl, s_shards, s_clean, s_hunt, s_phoenix, s_cursed, s_next, s_burnt, s_lastchain;
static uint64_t s_charms; static uint32_t s_rng = 9781, s_score; static uint16_t s_seen[STEPS];
static float s_t, s_time, s_cam, s_lava, s_shake, s_chaint, s_nudge, s_msgt, s_wind, s_burnflash, s_warn, s_realmt, s_grace, s_tide, s_surge, s_push, s_wave, s_hold, s_cradle, s_banner, s_freeze, s_dark, s_flash, s_rain, s_ringt, s_ringx, s_ringy; static const char *s_msg;
static struct { uint8_t room[2], gift[2], curse[2]; } s_door;
static struct { int what[4], price[4], sold[4]; } s_shop; static int s_meet, s_said; static char s_note[40];
static struct { float x, y, t, hurt, dead, st_t, cd, hx, hy, aim, sweep; int hp, max, st, atk, hits, again, real, lastatk; float sat[6], satt[6], mx[3]; uint8_t gone[3]; } s_g;       /* the guardian. st: 0 idle, 1 about to, 2 doing it, 3 tired after it, 4 pulling back */
static struct { uint32_t magic, best, score, rng; uint64_t charms; uint8_t on, realm, step, hp, hpmax, heat, maxheat, told, far, pearl, clean, hunt, phoenix, shell; uint16_t shards; uint8_t room[STEPS], curse, gift; uint8_t tide; uint16_t seen[STEPS]; } s_sv;
#define MAGIC1 0x43414C31u
#define MAGIC 0x43414C33u
#define HAS(m) ((s_charms >> (m)) & 1u)
static int s_auto, s_stop = -1, s_look, s_falls, s_lost;
static uint32_t rnd(void) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return s_rng; }
static float rf(void) { return (rnd() & 0xFFFF) / 65536.0f; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
#include "sounds.inc"
#define EACH(o, c) for (Obj *o = s_o + (c) * SLOT, *o##_e = o + s_no[c]; o < o##_e; o++)
static inline const ChamberDef *room(int c) { return &k_ch[s_realm][s_s[c].room]; }
static inline int trial(int c) { return room(c)->trial; }
static float topof(int c) { return (float)((TOP - c) * CH); }
static int chat(float y) { int c = TOP - (int)floorf(y / CH); return c < 0 ? 0 : c > TOP ? TOP : c; }
static int curse(int c) { return s_s[c].curse; }
static void go(int st) { s_st = st; s_t = 0; }
/* ------------------------------------------------------------ sparks, words, points */
static void bit(float x, float y, float vx, float vy, float t, uint16_t c) { s_bit[s_nbit] = (Bit){ x, y, vx, vy, t, t, c }; s_nbit = (s_nbit + 1) % 190; }
static void spray(float x, float y, int n, float v, uint16_t c) { for (int i = 0; i < n; i++) { float a = rf() * 6.283f, q = v * (.3f + rf()); bit(x, y, cosf(a) * q, sinf(a) * q - v * .3f, .35f + rf() * .5f, c); } }
static void say(const char *m) { s_msg = m; s_msgt = 1.7f; }
static void pop(float x, float y, const char *s, int v) { s_pop[s_npop] = (Pop){ x, y, s ? 1.1f : .8f, v, s }; s_npop = (s_npop + 1) % 8; }
static void ring(float x, float y) { s_ringx = x; s_ringy = y; s_ringt = .5f; }
static int hearts_won(uint32_t v) { int n = 0; for (uint32_t at = 100000; v >= at && n < 20; at *= 2) n++; return n; }      /* a heart at 100, 200, 400 thousand.. */
static int mult(void) { int m = 1 + s_chain / 4; return m > 9 ? 9 : m; }
static void advance(int c, int n);
static void shards(int n) { s_shards += HAS(M_GREED) ? n * 2 : n; if (s_shards > 999) s_shards = 999; }
static void points(float x, float y, int v) {
    int was = mult(); s_chain++; s_chaint = HAS(M_CHAIN) ? 5 : 2.6f; v *= mult(); if (HAS(M_GOLDEN) && s_s[s_ch].t < 20) v *= 2; uint32_t w = (uint32_t)hearts_won(s_score); s_score += (uint32_t)v;
    if ((uint32_t)hearts_won(s_score) > w && s_hp < s_hpmax) { s_hp++; say("A HEART RETURNS"); } pop(x, y, 0, v); if (mult() > was && s_chain % 4 == 0) { sfx(S_CUP, .3f); if (s_chain % 12 == 0) shards(1); }
    if (HAS(M_STORM) && s_chain % 12 == 0 && s_chain != s_lastchain) { s_lastchain = s_chain; s_flash = .16f; sfx(S_SMASH, .5f); advance(s_ch, 1); }
}
#define BLUE RGB(110, 200, 255)
#define HOT RGB(255, 150, 50)
static void tide(float v) { if (s_surge > 0 || s_tide >= 100) return; v *= HAS(M_STILL) ? 1.5f : 1; v *= s_pearl == P_IRON ? .65f : s_pearl == P_MOON ? 1.4f : 1; s_tide += v * (1 - s_realm * .09f); if (s_tide >= 100) { s_tide = 100; sfx(S_BLESS, .5f); say("TIDE FULL! PRESS DOWN"); } }
/* a hit straight off a flipper, touching nothing on the way */
static void direct(Ball *b, float x, float y) { if (!b->fresh || b->small) return; b->fresh = 0; tide(7); s_score += 100; pop(x, y - 12, "DIRECT", 0); s_freeze = .035f; if (HAS(M_AIM)) s_hold = fmaxf(s_hold, 1); }
/* ------------------------------------------------------------ what a room asks for */
static inline int is_goal(int g, int k) { switch (g) { case G_COOL: return k == T_RUNE || k == T_FOE || k == T_BELL || k == T_BLOCK || k == T_LAMP || k == T_CUP; case G_SPRING: return k == T_FIRE; case G_LANES: return k == T_LANE; case G_BANK: return k == T_TILE; case G_WEIGHT: return k == T_WEIGHT; } return 0; }
static inline int burns(int c, const Obj *o) { if (o->done) return 0; switch (o->kind) { case T_RUNE: case T_FOE: case T_BELL: case T_BLOCK: case T_LAMP: case T_CUP: case T_FIRE: case T_LANE: case T_TILE: case T_WEIGHT: case T_IMP: return 1; case T_SPARK: return o - (s_o + c * SLOT) == s_s[c].next; case T_SEAL: return s_s[c].awake; } return 0; }
static int left_in(int c) { int g = trial(c), n = 0; if (g == G_BOSS) return s_g.hp > 0; if (g == G_COOL || g == G_SPRING || g == G_BANK || g == G_WEIGHT) { EACH(o, c) n += !o->done && is_goal(g, o->kind); return n; } return s_s[c].need - s_s[c].prog; }
static int total_in(int c) { int g = trial(c), n = 0; if (g == G_COOL || g == G_SPRING || g == G_BANK || g == G_WEIGHT) { EACH(o, c) n += is_goal(g, o->kind); return n; } return s_s[c].need; }
static void open_check(int c) {
    if (s_s[c].open || c == TOP || left_in(c) > 0) return; s_s[c].open = 1; say("THE WAY UP IS OPEN"); sfx(S_OPEN, .9f); const ChamberDef *d = room(c); float x = d->vx, y = topof(c) + d->vy; spray(x, y, 34, 90, BLUE); ring(x, y); s_shake = .3f; s_flash = .12f; s_freeze = .08f; tide(15);
    for (int i = 1; i < NB; i++) if (s_b[i].on && s_b[i].life > 0) s_b[i].life = 2;
}
static void cooled(int c, Obj *o) { o->done = 1; o->lit = .4f; spray(o->x, o->y, 16, 65, BLUE); if (HAS(M_TIDE)) s_push += 7; tide(3); if (rf() < .5f) shards(1); (void)c; }
static void progress(int c, float x, float y, int v) { Step *s = &s_s[c]; if (s->open) return; s->prog++; points(x, y, v); tide(6); ring(x, y); shards(1); sfx(S_COOL, .7f); open_check(c); }
static void next_spark(int c) { int n = 0, k[SLOT]; EACH(o, c) if (o->kind == T_SPARK && o - (s_o + c * SLOT) != s_s[c].next) k[n++] = (int)(o - (s_o + c * SLOT)); if (n) s_s[c].next = (uint8_t)k[rnd() % (uint32_t)n]; }
static void imp_leap(int c, Obj *o) { Obj *best = 0; int n = 0; EACH(p, c) if (p->kind == T_PERCH && fabsf(p->x - o->bx) + fabsf(p->y - o->by) > 6 && rnd() % (uint32_t)++n == 0) best = p; if (best) { o->bx = best->x; o->by = best->y; o->t = 0; } }
static void cool(int c, Obj *o, int n) {
    if (o->done) return; Step *s = &s_s[c]; if (HAS(M_HEAVY) || s_pearl == P_IRON) if (o->kind == T_BELL || o->kind == T_SEAL) n++;
    switch (o->kind) {
    case T_BELL: o->hits = (uint8_t)(o->hits + n); o->lit = .35f; sfx(S_BELL, .7f); points(o->x, o->y - 8, 150); if (o->hits < 3) { spray(o->x, o->y, 8, 50, HOT); tide(2); return; } break;
    case T_SPARK: if (o - (s_o + c * SLOT) != s->next) return; o->lit = .4f; spray(o->x, o->y, 18, 70, BLUE); progress(c, o->x, o->y - 8, 200 + 50 * s->prog); next_spark(c); return;
    case T_IMP: o->lit = .4f; spray(o->x, o->y, 14, 80, RGB(255, 210, 90)); shards(2); sfx(S_CRACK, .6f); progress(c, o->x, o->y - 10, 300); if (s->open) { o->done = 1; spray(o->x, o->y, 30, 110, RGB(255, 210, 90)); shards(8); } else imp_leap(c, o); return;
    case T_SEAL: if (!s->awake) return; o->lit = .3f; o->hits = (uint8_t)(o->hits + n); sfx(S_BELL, .6f); spray(o->x, o->y, 14, 80, HOT); while (n--) { progress(c, o->x, o->y - 12, 250); if (s->open) { o->done = 1; s->awake = 0; sfx(S_SMASH, .8f); break; } } return;
    case T_TILE: o->lit = .3f; sfx(S_BONK, .7f); points(o->x, o->y - 8, 150); { int any = 0; EACH(q, c) if (q->kind == T_TILE && q->a == o->a && q->done) any = 1; if (!any) s->timer = s_realm > 2 ? 9 : 12; } break;
    case T_LANE: o->lit = .4f; sfx(S_CUP, .5f); points(o->x, o->y + 8, 100); o->done = 1; tide(2); { int all = 1; EACH(q, c) if (q->kind == T_LANE && !q->done) all = 0; if (all) { EACH(q, c) if (q->kind == T_LANE) { q->done = 0; q->lit = .6f; spray(q->x, q->y, 8, 60, BLUE); } progress(c, 64, o->y + 12, 500); if (s->open) EACH(q, c) if (q->kind == T_LANE) q->done = 1; } } return;
    default: sfx(o->kind == T_BLOCK ? S_SMASH : S_COOL, .7f); points(o->x, o->y - 6, o->kind == T_FOE ? 300 : 200); }
    cooled(c, o); if (HAS(M_SPARK) && rf() < .25f) { s_flash = .08f; advance(c, 1); } open_check(c);
}
/* help from a blessing: n steps towards what the room asks for */
static void guard_hit(int n);
static void advance(int c, int n) {
    static int deep; if (deep) return; deep = 1; int g = trial(c); if (c == TOP) guard_hit(n); else for (; n > 0 && !s_s[c].open; n--) { Obj *t = 0; int k = 0; EACH(o, c) if (burns(c, o) && (is_goal(g, o->kind) || (o->kind == T_SPARK && g == G_ORDER) || (o->kind == T_IMP && g == G_CHASE) || (o->kind == T_SEAL && g == G_LOCK)) && rnd() % (uint32_t)++k == 0) t = o;
        if (g == G_LOOPS) progress(c, 64, topof(c) + 40, 200); else if (t) { const Ball *b = &s_b[0]; for (int i = 0; i < 14; i++) bit(b->x + (t->x - b->x) * i / 14, b->y + (t->y - b->y) * i / 14, rf() * 24 - 12, rf() * 24 - 12, .45f, RGB(255, 240, 150)); if (t->kind == T_WEIGHT) t->v = 60; else cool(c, t, 1); } } deep = 0;
}
static void mend(int n); static void save(int on); static void offer(int after, int rare);
#include "guard.inc"
static void bumped(int c, Obj *o) { o->lit = .24f; sfx(S_BUMP, .6f); points(o->x, o->y - 10, 50); spray(o->x, o->y, 7, 75, RGB(255, 240, 190)); if (++s_bumps % 6 == 0 && HAS(M_ECHO)) advance(c, 1); }
/* ------------------------------------------------------------ the climb */
static void trail0(Ball *b) { for (int i = 0; i < 8; i++) { b->tx[i] = b->x; b->ty[i] = b->y; } }
static void launch(Ball *b, int c, float vx, float vy) { b->on = 1; b->rise = 0; b->x = 64; b->y = topof(c) + 114; b->vx = vx; b->vy = vy; b->stuck = b->held = b->aim = b->ride = 0; b->fresh = 1; b->wet = 0; trail0(b); }
static void ready(Ball *b, int c) { launch(b, c, 0, 0); b->aim = 5; b->ang = 0; }                 /* it waits on the spot, the arrow swinging, until you let it go */
static void send_up(Ball *b, int c, float t) { b->rise = 1; b->rt = t; b->rx = b->x; b->ry = b->y; b->rc = (int8_t)c; b->aim = 0; sfx(S_RISE, .7f); }
static void extra(int c, float life, float vx, float vy) { for (int i = 1; i < NB; i++) if (!s_b[i].on) { memset(&s_b[i], 0, sizeof s_b[i]); s_b[i].small = 1; launch(&s_b[i], c, vx, vy); s_b[i].life = life; return; } }
static const uint16_t SHIELD[5] = { 900, 25, 14, 6, 3 };      /* every new room comes with one save, the ring round the pearl: for as long as it takes in the first realm, for so many seconds after that */
static int s_saves;
static int clear_at(const ChamberDef *d, float x, float y) { for (int i = 0; i < d->nseg; i++) { float x1 = d->seg[i][0] * .125f, y1 = d->seg[i][1] * .125f, dx = d->seg[i][2] * .125f - x1, dy = d->seg[i][3] * .125f - y1, l = dx * dx + dy * dy, t = l > 0 ? clampf(((x - x1) * dx + (y - y1) * dy) / l, 0, 1) : 0, ex = x - x1 - dx * t, ey = y - y1 - dy * t; if (ex * ex + ey * ey < 80) return 0; } for (int i = 0; i < d->no; i++) { float ex = d->o[i].x - x, ey = d->o[i].y - y; if (ex * ex + ey * ey < 230) return 0; } return 1; }
static void room_load(int c, int r, int cu, int gift) {
    Step *s = &s_s[c]; memset(s, 0, sizeof *s); s->room = (uint8_t)r; s->have = 1; s->curse = (uint8_t)cu; s->gift = (uint8_t)gift; const ChamberDef *d = room(c); s_no[c] = d->no; s->next = 0xFF;
    for (int i = 0; i < d->no; i++) { const ThingDef *q = &d->o[i]; Obj *o = &s_o[c * SLOT + i]; memset(o, 0, sizeof *o); o->kind = q->t; o->x = o->bx = q->x; o->y = o->by = topof(c) + q->y; o->a = q->a; o->b = q->b; o->t = rf() * 6; }
    static const uint8_t NEED[5][10] = { { 0, 3, 5, 2, 4, 0, 4, 0, 0, 0 }, { 0, 4, 6, 2, 6, 0, 5, 0, 0, 0 }, { 0, 5, 8, 2, 8, 0, 7, 0, 0, 0 }, { 0, 6, 9, 3, 10, 0, 8, 0, 0, 0 }, { 0, 6, 11, 3, 13, 0, 9, 0, 0, 0 } }; s->need = NEED[s_realm][d->trial]; if (d->trial == G_ORDER) next_spark(c);
    for (int k = 0; k < 40 && c < TOP; k++) { float x = 26 + rf() * 76, y = 22 + rf() * 40; if (clear_at(d, x, y)) { s->sx = x; s->sy = topof(c) + y; s->star = 1; break; } } s_seen[s_realm] |= (uint16_t)(1u << r);
}
static int pick_room(int not1, int not2, int nottrial) {      /* one not seen this climb if there is one, and of another kind than the last */
    int best = 0, bv = -1; for (int i = 0; i < 8; i++) { if (i == not1 || i == not2 || (s_realm == 0 && not1 < 0 && nottrial < 0 && (i == 5 || i == 7))) continue;      /* never start on the two hard ones */ int v = (int)(rnd() % 8) + (s_seen[s_realm] >> i & 1 ? 0 : 20) + (k_ch[s_realm][i].trial != nottrial ? 14 : 0) + (k_ch[s_realm][i].trial != G_COOL ? 4 : 0); if (v > bv) { bv = v; best = i; } } return best;
}
static int pick_gift(void) { static const uint8_t W[NGIFT] = { 27, 3, 12, 20, 16, 22 }; int v = (int)(rnd() % 100); for (int i = 0; i < NGIFT; i++) if ((v -= W[i]) < 0) return i == GF_HEART && s_hp >= s_hpmax ? GF_BLESS : i; return 0; }
static void save(int on) {
    s_sv.magic = MAGIC; s_sv.on = (uint8_t)on; s_sv.score = s_score; s_sv.charms = s_charms; s_sv.rng = s_rng; s_sv.realm = (uint8_t)s_realm; s_sv.step = (uint8_t)s_ch; s_sv.hp = (uint8_t)s_hp; s_sv.hpmax = (uint8_t)s_hpmax; s_sv.heat = (uint8_t)s_heat; s_sv.pearl = (uint8_t)s_pearl; s_sv.clean = (uint8_t)s_clean; s_sv.hunt = (uint8_t)s_hunt; s_sv.phoenix = (uint8_t)s_phoenix; s_sv.shell = (uint8_t)s_shellused; s_sv.shards = (uint16_t)s_shards; s_sv.tide = (uint8_t)s_tide; memcpy(s_sv.seen, s_seen, sizeof s_seen);
    for (int i = 0; i < STEPS; i++) s_sv.room[i] = s_s[i].room; s_sv.curse = s_s[s_ch].curse; s_sv.gift = s_s[s_ch].gift; if (s_realm + 1 > s_sv.far) s_sv.far = (uint8_t)(s_realm + 1); if (mote->save) mote->save(0, &s_sv, sizeof s_sv);
}
static void realm_load(int r, int step) {
    s_realm = r; memset(s_b, 0, sizeof s_b); memset(s_f, 0, sizeof s_f); memset(s_bit, 0, sizeof s_bit); memset(s_pop, 0, sizeof s_pop); memset(s_fl, 0, sizeof s_fl); guard_load();
    for (int c = 0; c < STEPS; c++) { int q = c == TOP ? 8 : step ? s_sv.room[c] : pick_room(-1, -1, c ? k_ch[r][s_s[c - 1].room].trial : -1); uint16_t was = s_seen[r]; room_load(c, q, 0, GF_BLESS); if (c > step) s_s[c].have = 0, s_no[c] = 0, s_seen[r] = was; if (c < step) { s_s[c].open = s_s[c].done = 1; s_no[c] = 0; } }
    if (step) { s_s[step].curse = s_sv.curse; s_s[step].gift = s_sv.gift; if (step == TOP) room_load(TOP, 8, 0, 0); } else if (s_cursed) { s_s[0].curse = (uint8_t)(1 + rnd() % (NCURSE - 1)); s_cursed = 0; }
    s_grace = 0; s_saves = 1; s_lava = step ? topof(step) + CH + DEEP + 48 : HH + 60.0f; s_ch = step; s_netused = s_bubused = 0; if (!step) s_shellused = 0; s_chain = 0; s_msgt = 0; s_warn = 0; s_realmt = 0; s_cam = 0; s_surge = s_push = s_hold = s_dark = s_rain = 0; if (!step && s_pearl == P_SEA && s_tide < 50) s_tide = 50; save(1); go(ST_REALM);
}
static void run_begin(void) { s_score = 0; s_charms = 0; s_hpmax = s_hp = s_pearl == P_MOON ? 3 : s_pearl == P_CORAL ? 6 : 4; s_shards = 0; s_tide = 0; s_clean = s_hunt = s_phoenix = s_cursed = 0; if (!s_auto) s_rng ^= (uint32_t)mote->micros() * 2654435761u; if (!s_rng) s_rng = 1; for (int i = 0; i < STEPS; i++) s_seen[i] = (uint16_t)(s_seen[i] & rnd()); }      /* mostly the rooms the last climb did not have */
static int free_charm(int rare) { for (int k = 0; k < 400; k++) { int m = (int)(rnd() % NCHARM); if (HAS(m) || (rare >= 0 && CHARM[m].rare != rare)) continue; return m; } for (int m = 0; m < NCHARM; m++) if (!HAS(m)) return m; return M_HEART; }
static void offer(int after, int rare) {
    s_after = after; s_noffer = HAS(M_LUCKY) ? 5 : 3; for (int i = 0; i < s_noffer; i++) { int tries = 0; again: s_offer[i] = free_charm(rare ? 1 : rf() < .2f); if (++tries < 60) for (int j = 0; j < i; j++) if (s_offer[j] == s_offer[i]) goto again; } s_sel = s_noffer / 2; go(ST_PICK);
}
static void take(int m) { s_charms |= 1ull << m; if (m == M_HEART) { s_hpmax++; s_hp = s_hpmax; s_charms &= ~(1ull << M_HEART); } }
static void mend(int n) { s_hp = s_hp + n > s_hpmax ? s_hpmax : s_hp + n; }
static void enter(int c) { s_ch = c; if (c == TOP) room_load(TOP, 8, 0, 0); s_netused = s_bubused = s_burnt = 0; s_cradle = 5; send_up(&s_b[0], c, .9f); save(1); go(ST_PLAY); }
static void doors(void) {                                                  /* two ways up: what waits, and what it pays */
    s_next = s_ch + 1; if (s_next >= TOP) { enter(TOP); return; } int last = trial(s_ch); int a = pick_room(s_s[s_ch].room, -1, last), b = pick_room(s_s[s_ch].room, a, k_ch[s_realm][a].trial); s_door.room[0] = (uint8_t)a; s_door.room[1] = (uint8_t)b; s_door.gift[0] = (uint8_t)pick_gift(); do s_door.gift[1] = (uint8_t)pick_gift(); while (s_door.gift[1] == s_door.gift[0]); s_door.curse[0] = s_door.curse[1] = 0;
    if (rf() < .55f || s_cursed) { int k = (int)(rnd() & 1); s_door.curse[k] = (uint8_t)(1 + rnd() % (NCURSE - 1)); static const uint8_t UP[NGIFT] = { GF_RARE, GF_RARE, GF_HEART, GF_SHARD, GF_RARE, GF_RARE }; s_door.gift[k] = UP[s_door.gift[k]]; if (s_cursed) { s_door.curse[!k] = (uint8_t)(1 + rnd() % (NCURSE - 1)); s_cursed = 0; } } s_sel = 0; go(ST_DOORS);
}
static void market(void) { for (int i = 0; i < 3; i++) { int tries = 0; again: s_shop.what[i] = free_charm(i == 2); if (++tries < 60) for (int j = 0; j < i; j++) if (s_shop.what[j] == s_shop.what[i]) goto again; s_shop.price[i] = CHARM[s_shop.what[i]].rare ? 80 : 44 + (int)(rnd() % 9); } s_shop.what[3] = -1; s_shop.price[3] = 30; for (int i = 0; i < 4; i++) { s_shop.sold[i] = 0; if (HAS(M_HAGGLE)) s_shop.price[i] /= 2; } s_sel = 0; go(ST_MARKET); }
static void finish(int c) {                                                /* the first time through a way up: what the room paid */
    Step *s = &s_s[c]; s->done = 1; int clean = !s->miss; float x = s_b[0].x, y = s_b[0].y; points(x, y - 8, 1000); shards(5); if (HAS(M_DIVER)) shards(10); if (s->curse && HAS(M_HUNTER)) s_hunt += 3;
    if (clean) { shards(8); s_score += 1000; tide(10); if (HAS(M_CORAL) && ++s_clean % 2 == 0) mend(1); } memset(s_f, 0, sizeof s_f); for (int i = 1; i < NB; i++) s_b[i].on = 0;
    switch (s->gift) { case GF_HEART: mend(1); s_after = 0; doors(); break; case GF_SHARD: shards(30); doors(); break; case GF_MARKET: market(); break; case GF_EVENT: s_meet = (int)(rnd() % NMEET); s_said = 0; s_sel = 0; go(ST_MEET); break; default: offer(0, s->gift == GF_RARE); }
    strcpy(s_note, clean ? "A CLEAN ROOM: +8 SHARDS" : "");
}
static void arrive(int c) { s_ch = c; ready(&s_b[0], c); s_banner = 3.4f; s_s[c].t = 0; s_grace = SHIELD[s_realm] - s_heat * 4; s_saves = 1; { float lo = c ? topof(c) + CH + DEEP + 34 - s_realm * 9 : HH + 40.0f; if (s_lava < lo) s_push += lo - s_lava; }      /* a new room: the lava has to find its way up again */
    if (HAS(M_PEARLS)) for (int i = 0; i < 2; i++) extra(c, 0, i ? 60 : -60, -190); if (c == TOP) { say(GUARD[s_realm]); sfx(S_SALAM + s_realm, 1); s_shake = .5f; s_g.cd = 3.5f; if (s_hunt) { s_g.hp -= s_hunt; if (s_g.hp < 4) s_g.hp = 4; s_hunt = 0; } } }
static int dry(void) { for (int c = 0; c < STEPS; c++) if (s_lava > topof(c) + DEEP + 2) return c; return TOP; }
static void burnt(Ball *b) {
#ifdef MOTE_HOST
    if (getenv("CALDERA_LOG") && !b->small) fprintf(stderr, "DRAIN t %.1f ch %d y %.0f lava %.0f x %.0f from x %.0f grace %.1f t in room %.1f\n", (double)s_time, s_ch, (double)(b->y - topof(s_ch)), (double)(s_lava - topof(s_ch)), (double)b->x, (double)b->tx[7], (double)s_grace, (double)s_s[s_ch].t);
#endif
    spray(b->x, s_lava, 30, 110, HOT); ring(b->x, s_lava); if (b->small) { b->on = 0; sfx(S_SMASH, .4f); return; } sfx(S_BURN, .9f); s_shake = .35f; int c = dry(), top_ = 0; for (int i = 0; i < STEPS; i++) if (s_s[i].have) top_ = i; if (c > top_) c = top_;
    if (s_grace > 0 || (HAS(M_ICE) && s_surge > 0) || (s_pearl == P_EMBER && !s_burnt)) { if (s_grace <= 0 && s_surge <= 0) s_burnt = 1, say("THE EMBER HOLDS"); else if (s_grace > 2.5f) { say("THE SEA SAVED YOU"); if (--s_saves < 1) s_grace = 2.5f; } s_s[s_ch].miss = 1; if (b->y > s_lava) b->y = s_lava; send_up(b, c, .9f); return; }
    s_burnflash = .5f; s_chain = 0; s_grace = 2.5f; s_s[s_ch].miss = 1; if (HAS(M_SHELL) && !s_shellused) { s_shellused = 1; say("THE SHELL HELD"); } else { s_hp--; s_lost++; say(s_hp == 1 ? "LAST HEART" : "A HEART IS LOST"); }
    if (s_hp <= 0 && HAS(M_PHOENIX) && !s_phoenix) { s_phoenix = 1; s_hp = 2; say("THE PHOENIX RISES"); s_flash = .4f; sfx(S_WIN, .7f); } if (s_hp <= 0) { s_hp = 0; if (s_score > s_sv.best) { s_sv.best = s_score; s_newbest = 1; } save(0); go(ST_OVER); return; }
    s_push += 26; if (b->y > s_lava) b->y = s_lava; send_up(b, c, 1.1f);
}
#include "play.inc"
#include "draw.inc"
#include "screens.inc"
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Caldera", "austinio7116");
MOTE_GAME_VERSION("0.3.5");
