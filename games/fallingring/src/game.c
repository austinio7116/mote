/* The Falling Ring: a war station round a burning planet, going down section by section.
 *   map.inc     cells of any shape at any height, painted one over the other; light; moving about
 *   levels.inc  the first place      rooms.inc  the others, put together anew in every run      draw.inc  the picture
 *   parts.inc   what guns are built from      play.inc  what happens      crystal.inc, screens.inc  choosing and building */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#define NOINL __attribute__((noinline))
#ifdef MOTE_HOST
#define HOT __attribute__((noinline, optimize("O3")))
#define INRAM const
#else
#define HOT __attribute__((noinline, optimize("O3"), section(".ramtext.draw")))      /* runs from memory: read from flash, a crowd of creatures halves the speed */
#define INRAM __attribute__((section(".data.tab")))
#endif
/* what the drawing asks for many thousand times a picture is built in where it is used: as calls to flash these cost more than the drawing itself */
#define BUILTIN static inline __attribute__((always_inline))
BUILTIN float floor_(float v) { const int i = (int)v; const float f = (float)i; return f > v ? f - 1 : f; }
BUILTIN float more_(float a, float b) { return a > b ? a : b; }
BUILTIN float less_(float a, float b) { return a < b ? a : b; }
#ifdef MOTE_HOST
BUILTIN float root_(float v) { return sqrtf(v); }
#else
BUILTIN float root_(float v) { float r; __asm__("vsqrt.f32 %0, %1" : "=t"(r) : "t"(v)); return r; }
#endif
#define floorf floor_
#define fmaxf more_
#define fminf less_
#define sqrtf root_
#ifdef MOTE_HOST
#include <stdlib.h>
#ifdef MOTE_HOST
#include <unistd.h>
#endif
#endif
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "pics.h"
#include "traptex.h"
#include "rack.h"
static uint32_t s_seed = 1; static unsigned rnd(void) { s_seed ^= s_seed << 13; s_seed ^= s_seed >> 17; s_seed ^= s_seed << 5; return s_seed; } static float rndf(void) { return (rnd() >> 8) / 16777216.f; }
static float s_time, s_t; static int s_lightat;
#include "map.inc"
#include "levels.inc"
#include "parts.inc"
#include "unpack.inc"
#include "places.inc"
#include "traprooms.inc"
#include "rooms.inc"
static inline float clampf_(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
#include "crew.h"
#include "draw.inc"
#include "sound.inc"
#include "play.inc"
#include "shotfx.inc"
#include "traps.inc"
#include "crystal.inc"
#include "screens.inc"
#include "chart.inc"
#include "fall.inc"
#ifdef MOTE_HOST
#include "../design/bot.inc"
#define BODY .34f
#include "../design/flood.inc"
#include "../design/slots.inc"
#include "../design/gemtest.inc"
static int botmode(void) { return s_mode == M_PLAY ? 1 : s_mode == M_MAKE ? 2 : 0; }
/* looks at each crystal, takes the middle one; puts a new part where there is room; goes on */
static void stones_bot(uint8_t *h) { static float t; static int did; t += .033f; const int k = (int)(t / .55f); if (k == did) return; did = k; if (s_mode == M_TITLE) { h[MOTE_BTN_B] = k & 1; h[MOTE_BTN_A] = !(k & 1); } else if (s_mode == M_CHOOSE) { static int n; n++; const int m = n % 5; h[m == 1 ? MOTE_BTN_LEFT : m == 2 || m == 3 ? MOTE_BTN_RIGHT : m == 0 ? MOTE_BTN_A : 8] = 1; h[8] = 0; } else if (s_mode == M_BENCH) { static int n; if (s_open < .6f) n = 0; n++; if (n > s_nbag + 1) h[MOTE_BTN_MENU] = 1; else { const int p = s_bag[s_sel], kd = kind_(p); int in = 0; for (int i = 0; i < 2; i++) for (int j = 1; j < 4; j++) in |= run.gun[i][j] == p; if (!in && kd == K_MOD) { for (int i = 0; i < 2; i++) if (run.gun[i][0] >= 0 && socket(i)) { h[i ? MOTE_BTN_B : MOTE_BTN_A] = 1; return; } } h[MOTE_BTN_RIGHT] = 1; } } else h[MOTE_BTN_A] = 1; }
#endif
/* ---------------- a section is made ---------------- a little in every picture, so that the sound goes on */
static int s_mk, s_k, s_tries, s_back_; static uint8_t s_had;      /* the kinds of hidden place this run has had: the others first */
static int s_badway; static void kinds_(void) { for (int i = 0; i < s_nsec; i++) { int k = 0; for (int t = 0; t < 60; t++) { k = (int)(rnd() & 3); if (k == S_VAULT && run.level < 3) continue; if (i && k == s_secret[0].type) continue; if (t < 20 && s_had >> k & 1) continue; break; } if (i && k == s_secret[0].type) k = (k + 1) % 3; s_secret[i].type = (uint8_t)k; }
#ifdef MOTE_HOST
    if (getenv("FR_SECRET")) for (int i = 0; i < s_nsec; i++) s_secret[i].type = (uint8_t)((atoi(getenv("FR_SECRET")) + i) & 3);
#endif
}
static void chart_new(void); static void boss_people(void); static void make(int next) {
#ifdef MOTE_HOST
    s_was = getenv("GAP") && !atoi(getenv("GAP")); if (getenv("FR_HP")) me.hp = run.hp = (float)atof(getenv("FR_HP"));
#endif
    s_mode = M_MAKE; chart_new(); s_keep = 0; s_next = next; s_mk = s_k = s_tries = 0; s_shape = 1 + (s_shape + (int)(rnd() & 1)) % 3; s_nm = s_nsec = s_test = s_wantsec = 0; if (next == M_PLAY && run.level > 1) { s_test = run.level > 2 && rnd() % 100 < 40; s_wantsec = rnd() % 100 < 40 && !s_test ? 2 : 1; } s_nfoe = s_nitem = 0; section_(next == M_TITLE ? (int)(rnd() % 3) : (run.level - 1) / 4 % 3);
#ifdef MOTE_HOST
    if (getenv("FR_SEC")) section_(atoi(getenv("FR_SEC")));
#endif
    if (next == M_PLAY && run.boss && run.level >= LAST) memcpy(s_texram + T_ALT * sizeof TEXR, TEXR, sizeof TEXR);      /* the last fight: the walls are the shelves of the dead */
    s_sx = cosf(.13f); s_sy = sinf(.13f); s_sz = s_sec == 1 ? .30f : .46f; s_humstep = (const float[]){ 1, 1.19f, .84f }[s_sec]; }
static void roll_(void);
static void ready(void) { memset(s_shot, 0, sizeof s_shot); memset(s_spark, 0, sizeof s_spark); memset(s_beam, 0, sizeof s_beam); const float hp = run.hp; memset(&me, 0, sizeof me); tv = gv = sv = 0; me.x = s_sx0; me.y = s_sy0; me.a = s_sa0; me.hp = hp; me.gun = run.at; me.cell = where(me.x, me.y, -1); me.z = s_cell[me.cell].f * .0625f; s_exit.open = 0; s_t = 0; s_sayt = 0; }
static void make_step(void) {
    if (s_mk == 0) { if (s_next == M_PLAY && run.boss) { memset(s_room, 0, sizeof s_room[0]); s_room[0].ex = s_room[0].ey = 12; s_nr = 1; s_outr = s_inr = 0; arena(); s_mk = 2; s_k = 0; } else if (s_next == M_TITLE) { dock(); s_mk = 2; s_k = 0; s_sx0 = 9.75f; s_sy0 = -3.5f; s_sa0 = 1.5707963f; s_exit.x = 13.2f; s_exit.y = 32.6f; ring_(NEW, L_HAZ, s_exit.x, s_exit.y, 1.15f, 8, .5f, .1f, 7); } else {
#ifdef MOTE_HOST
        if (getenv("FR_SHAPE")) s_shape = atoi(getenv("FR_SHAPE"));
#endif
        
#ifdef MOTE_HOST
        if (getenv("FR_ONE")) solo(atoi(getenv("FR_ONE"))); else
#endif
        { s_moving = s_next != M_PLAY ? 0 : run.level < 2 ? 0 : run.level < 7 ? 1 : 2; static int tries; tries++; if (!plan(run.level < 4 ? 4 : run.level < 7 ? 5 : 6 - s_test, run.level)) return;
#ifdef MOTE_HOST
        if (getenv("FR_COUNT")) { fprintf(stderr, "PLANS %d why", tries); for (int i = 0; i < 10; i++) fprintf(stderr, " %d", s_why[i]), s_why[i] = 0; fprintf(stderr, "\n"); }
#endif
        tries = 0; kinds_(); } s_mk = 1; s_k = 0; } return; }
    if (s_mk == 1) { if (paint_step(s_k++)) s_mk = 2, s_k = 0; return; }
    if (s_mk == 2) { s_bb = (float (*)[4])s_lm; const int done = join(s_k, 40); s_k += 40; if (!done) return; find_movers(); if (bends()) s_over |= 128; memset(s_lm, 0, LMW * LMW); s_k = 0; s_mk = 3;
        s_exit.cell = where(s_exit.x, s_exit.y, -1); const int c = where(s_sx0, s_sy0, -1); float ok = 0, all = 0; if (c >= 0 && s_exit.cell >= 0) { s_exit.z = s_cell[s_exit.cell].f * .0625f; flow_(&s_flow, s_exit.cell); int bad = s_flow.far[c] == 65535 ? 1 : trap(&s_flow, c) ? 2 : 0; s_badway = bad ? bad * 1000 + s_trapped : 0; flow_(&s_flow, c); bad |= s_flow.far[s_exit.cell] == 65535; if (run.level > 1 && s_next == M_PLAY) for (int i = 0; i < 400; i++) { const Room *o = &s_room[i % s_nr]; const int w = where(o->x + (rndf() * 2 - 1) * o->ex, o->y + (rndf() * 2 - 1) * o->ey, -1); if (w >= 0 && !(lk(w)->flag & F_VOID)) { all++; ok += s_flow.far[w] != 65535; } } if (!bad && ok >= all * .7f && !s_over) { s_mk = 4; if (s_next == M_PLAY && !run.boss) { uint64_t u = 0; for (int i = 0; i < s_nr; i++) u |= 1ull << s_room[i].kind; const uint64_t still = (1ull << NSTILL) - 1; uint64_t a = s_done & still, b = s_done & ~still; a = __builtin_popcountll(a) > 18 ? u & still : a | (u & still); b = __builtin_popcountll(b) > 9 ? u & ~still : b | (u & ~still); s_done = a | b; for (int i = 0; i < s_nsec; i++) s_had |= (uint8_t)(1 << s_secret[i].type); if (s_had == 15) s_had = 0; } } }
#ifdef MOTE_HOST
        if (getenv("FR_PLAN") && s_mk == 4 && s_next == M_PLAY) { FILE *F = fopen(getenv("FR_PLAN"), "w"); fprintf(F, "S %f %f %f %f\n", s_sx0, s_sy0, s_exit.x, s_exit.y); for (int i = 0; i < s_nr; i++) fprintf(F, "R %d %f %f %f\n", s_room[i].kind, s_room[i].x, s_room[i].y, s_room[i].h); for (int i = 0; i < s_nc; i++) { const Cell *q = &s_cell[i]; fprintf(F, "C %d %f %f %d", q->look, q->f * .0625f, q->c * .0625f, s_flow.far[i] != 65535); for (int j = 0; j < q->n; j++) fprintf(F, " %f %f", s_edge[q->e + j].x, s_edge[q->e + j].y); fprintf(F, "\n"); } fclose(F); }
        if (s_badway > 1999) { const Cell *q = &s_cell[s_trapped]; float X = 0, Y = 0; for (int i = 0; i < q->n; i++) X += s_edge[q->e + i].x / q->n, Y += s_edge[q->e + i].y / q->n; int b = 0; for (int r = 0; r < s_nr; r++) if (fabsf(X - s_room[r].x) < s_room[r].ex && fabsf(Y - s_room[r].y) < s_room[r].ey) b = r; fprintf(stderr, "TRAPPED kind %d turn %d mirror %d at %.1f %.1f floor %.2f ceiling %.2f look %d secret %d\n", s_room[b].kind, s_room[b].rot, s_room[b].flip, X - s_room[b].x, Y - s_room[b].y, q->f * .0625 - s_room[b].h, q->c * .0625 - s_room[b].h, q->look, secret_at(X, Y)); }
        fprintf(stderr, "section %d cells %d edges %d lamps %d over %d reach %.2f way %d bad %d%s\n", run.level, s_nc, s_ne, s_nlamp, s_over, all ? ok / all : 1, s_exit.cell >= 0 ? s_flow.far[s_exit.cell] : -1, s_badway, s_mk == 4 ? "" : " AGAIN");
#endif
        
#ifdef MOTE_HOST
        if (getenv("FR_ONE")) s_mk = 4; if (s_mk == 4 && getenv("FR_COUNT")) { fprintf(stderr, "ROOMS section %d:", run.level); for (int i = 0; i < s_nr; i++) fprintf(stderr, " %d", s_room[i].kind); fprintf(stderr, " secrets"); for (int i = 0; i < s_nsec; i++) fprintf(stderr, " %c", "ABCD"[s_secret[i].type]); fprintf(stderr, "%s movers %d cells %d corners %d tries %d\n", s_test ? " E" : "", s_nm, s_nmo, s_nml, s_tries); } 
#endif
        if (s_mk == 4) slides_flat(); if (s_mk != 4) { s_tries++; s_mk = 0; } return; }
    if (s_mk == 4) { if (!s_k) memset(s_lit, 0, LMW * LMW / 8); const uint32_t t0 = (uint32_t)mote->micros(); do { if (s_k < s_nc) light_cell(s_k); else light_seams(); s_k++; } while (s_k <= s_nc && (uint32_t)mote->micros() - t0 < 40000); if (s_k <= s_nc) return; }
    if (s_next == M_TITLE) { run.hp = 100; run.at = 0; ready(); me.x = 14.5f; me.y = 27.5f; me.cell = where(me.x, me.y, -1); me.z = 0; s_mode = M_TITLE; s_exit.open = 1; return; }
    if (run.boss) { boss_people(); } else people(); ready(); worn_new(); { int c = 0; for (int i = 0; i < s_nfoe; i++) c += s_foe[i].part >= 0; if (!c) s_exit.open = 1; }
#ifdef MOTE_HOST
    if (getenv("FR_COUNT")) { fprintf(stderr, "COUNT section %d look %d rooms %d foes %d kinds", run.level, s_sec, s_nr, s_nfoe); int k[NWHO] = { 0 }; for (int i = 0; i < s_nfoe; i++) k[s_foe[i].who]++; for (int i = 0; i < NWHO; i++) if (k[i]) fprintf(stderr, " %s%d", KIND[i].name, k[i]); fprintf(stderr, " bad %d things", s_bad); for (int i = 0; i < s_nitem; i++) if (s_item[i].kind >= I_STONE) fprintf(stderr, " [%s]", PART[s_item[i].part].name); int q[3]; offer(q); fprintf(stderr, " offer [%s][%s][%s]\n", PART[q[0]].name, PART[q[1]].name, PART[q[2]].name); }
#endif

#ifdef MOTE_HOST
    if (getenv("FR_FLOOD")) flood();
    if (getenv("FR_SLOT")) slots(); if (getenv("FR_HPS")) { float h = 0; int n = 0; for (int i = 0; i < s_nfoe; i++) h += s_foe[i].hp, n++; fprintf(stderr, "HPS %d %d %.0f\n", run.level, n, h); }
#endif
    mote->save(0, &run, sizeof run); roll_(); char b[26], r[26]; snprintf(b, sizeof b, "SECTION %d OF %d", run.level, LAST); snprintf(r, sizeof r, "Replacement no. %d", s_roll.no); s_mode = M_PLAY; if (run.boss) { s_sayt = 0; if (run.boss == 2) say("IT IS OVER", "Get to the ship"); } else say(b, run.level == 1 ? r : ""); }
static int saved(void) { Run r; return mote->load(0, &r, sizeof r) == (int)sizeof r && r.magic == MAGIC && r.level >= 1 && r.level <= LAST; }
static int s_saved; static void title(void) { s_saved = saved(); make(M_TITLE); }
static void first(void) { memset(&run, 0, sizeof run); run.magic = MAGIC; run.hp = 100; run.en = ENERGY; run.level = 1; memset(run.gun, -1, sizeof run.gun); s_roll.fresh |= 2; build(); make(M_PLAY); }
static void roll_(void) { const int next = s_roll.fresh & 2; if (s_roll.magic != 0x4C4C4F52u && !(mote->load(1, &s_roll, sizeof s_roll) == (int)sizeof s_roll && s_roll.magic == 0x4C4C4F52u)) { memset(&s_roll, 0, sizeof s_roll); s_roll.magic = 0x4C4C4F52u; } if (next) { if (s_roll.no < 9999) s_roll.no++; } else if (!s_roll.fresh) return; s_roll.fresh = 0; mote->save(1, &s_roll, sizeof s_roll); }
static void forget(void) { roll_(); Run r; memset(&r, 0, sizeof r); mote->save(0, &r, sizeof r); }
static void onwards(void) { run.hp = me.hp; if (!run.boss && (run.level == 4 || run.level == 8 || run.level == LAST)) run.boss = 1; else if (run.boss == 1 && run.level == LAST) run.boss = 2; else { run.boss = 0; run.level++; } make(M_PLAY); }
#ifdef MOTE_HOST
/* a walk with the real buttons. FR_ACT="x,y,a;seconds,ahead,aside,turn;..." */
static void act(MoteInput *in, float dt) { static int on; static float t; uint8_t h[9] = { 0 }; if (s_mode == M_PLAY) { const char *p = getenv("FR_ACT"); float x, y, a, d, g, s, r; sscanf(p + (*p == 'S'), "%f,%f,%f", &x, &y, &a); if (!on) { if (*p == 'S') { const float u = x, v = y; by(&s_secret[0], u, v, &x, &y); a += atan2f(DY[s_secret[0].s], DX[s_secret[0].s]); } on = 1; me.x = x; me.y = y; me.a = a; me.cell = where(x, y, -1); me.z = s_cell[me.cell].f * .0625f; s_sayt = 0; if (*p != 'S') s_nitem = 0; for (const char *q = getenv("FR_LAY"); q && *q; ) { int k, r; float X, Y; if (sscanf(q, "%d,%d,%f,%f", &k, &r, &X, &Y) == 4) lay(k, r, X, Y, where(X, Y, -1)); while (*q && *q != ';') q++; if (*q) q++; } if (!getenv("FR_KEEPFOES")) s_nfoe = 0; } t += dt; float u = t; while ((p = strchr(p, ';'))) { p++; if (sscanf(p, "%f,%f,%f,%f", &d, &g, &s, &r) != 4) break; if (u < d) { h[MOTE_BTN_UP] = g > 0; h[MOTE_BTN_DOWN] = g < 0; h[MOTE_BTN_RB] = s > 0; h[MOTE_BTN_LB] = s < 0; h[MOTE_BTN_A] = r > 5; if (r > 5) r = 0; h[MOTE_BTN_RIGHT] = r > 0; h[MOTE_BTN_LEFT] = r < 0; break; } u -= d; } } for (int i = 0; i < 9; i++) { in->just_pressed[i] = h[i] && !in->held[i]; in->held[i] = h[i]; } }
#endif
static void g_init(void) { s_lit_ = mote->alloc(MAXQ * sizeof *s_lit_); s_h1 = mote->alloc((H1 + H2 + H3) * 2); memset(s_h1, 0, (H1 + H2 + H3) * 2); s_h2 = s_h1 + H1; s_h3 = s_h2 + H2; s_cell = mote->alloc(MAXC * sizeof *s_cell); s_edge = mote->alloc(MAXE * sizeof *s_edge); s_lit = mote->alloc(LMW * LMW / 8); s_poly = mote->alloc(MAXC * sizeof *s_poly); s_flow.far = mote->alloc(MAXC * 2); s_flow.side = mote->alloc(MAXC); s_q = mote->alloc(MAXC * 2); s_texram = mote->alloc(sizeof TEX_0 + sizeof TEXX_0); s_gunpx = mote->alloc(GUNPX); s_seed = (uint32_t)mote->micros() * 2654435761u + 77; memset(run.gun, -1, sizeof run.gun); run.level = 1; build();
#ifdef MOTE_HOST
    if (getenv("FR_SEED")) s_seed = (unsigned)atoi(getenv("FR_SEED")) * 7919u + 3; for (int i = 0; i < 9; i++) rnd();
    if (getenv("FR_LEVEL")) { first(); run.level = (uint8_t)atoi(getenv("FR_LEVEL")); arm(getenv("FR_GUN") ? atoi(getenv("FR_GUN")) : 0, 0); if (getenv("FR_GUN2")) arm(atoi(getenv("FR_GUN2")), 0); if (getenv("FR_EN")) run.en = (float)atof(getenv("FR_EN")); const char *p = getenv("FR_PARTS"); while (p && *p) { take(atoi(p)); while (*p && *p != ',') p++; if (*p) p++; } run.hp = maxhp(); run.boss = getenv("FR_BOSS") ? (uint8_t)atoi(getenv("FR_BOSS")) : 0; make(M_PLAY); } else if (getenv("FR_STONES")) { first(); arm(P_PISTOL, 0); arm(P_ARC, 0); const char *p = getenv("FR_STONES"); for (int i = 0; i < 3 && *p; i++) { s_off[i] = atoi(p); take(s_off[i]); while (*p && *p != ',') p++; if (*p) p++; } for (int i = 0; i < 3 && !getenv("FR_BENCH"); i++) run.lvl[s_off[i]] = 0; open_(getenv("FR_BENCH") ? M_BENCH : M_CHOOSE); } else
#endif
    title(); mote->audio_set_stream(snd_fill); }
static void g_update(float dt) { if (dt > .05f) dt = .05f; const MoteInput *in = mote->input(); s_time += dt;
#ifdef MOTE_HOST
    static MoteInput fake; if (getenv("FR_BOT")) { bot(&fake, dt); in = &fake; } else if (getenv("FR_ACT")) { act(&fake, dt); in = &fake; } else if (getenv("FR_GEMW")) gemworn(); else if (getenv("FR_GEMT")) { gemtest(&fake, dt); in = &fake; }
#endif
    switch (s_mode) {
    case M_MAKE: make_step(); if (s_mode == M_MAKE) return; break;
    case M_TITLE: me.a = .35f + .55f * sinf(s_time * .12f); if (mote_just_pressed(in, MOTE_BTN_A) && s_saved) { mote->load(0, &run, sizeof run); build(); make(M_PLAY); return; } if (mote_just_pressed(in, s_saved ? MOTE_BTN_B : MOTE_BTN_A)) { first(); return; } break;
    case M_CHOOSE: if (stones_keys(in)) { const int p = s_off[s_sel], grew = take(p); if (p == P_TANK) charge(50); if (p == P_HEART) me.hp += grew ? 25 : 30; if (kind_(p) == K_WORN || grew) { onwards(); return; } s_back_ = s_page = 0; open_(M_BENCH); for (int i = 0; i < s_nbag; i++) if (s_bag[i] == p) s_sel = i, s_pos = (float)i; } stones(dt); return;
    case M_BENCH: if (s_back_) { const int k = chart_keys(in, dt); if (k == 2) { s_mode = M_PLAY; break; } if (k) { if (!s_page) stones(dt); return; } } if (stones_keys(in)) { if (!s_back_) { onwards(); return; } s_mode = M_PLAY; break; } stones(dt); return;
    case M_PLAY: s_t += dt; chart_look();
#ifdef MOTE_HOST
        { static int on; if (getenv("FR_LAY") && ++on == 8) { s_nitem = 0; for (int i = 0; i < 3; i++) { const float u = 3.2f, v = (i - 1) * 1.6f - 1.0f, x = me.x + cosf(me.a) * u - sinf(me.a) * v, y = me.y + sinf(me.a) * u + cosf(me.a) * v; lay(I_GUN, atoi(getenv("FR_LAY")) + i, x, y, where(x, y, -1)); } } }      /* three guns at your feet, to look at */
        { static int n; const char *p = getenv("FR_CHART"); int g, k, w; if (p && sscanf(p, "%d,%d,%d", &g, &k, &w) == 3 && ++n == w) { s_back_ = 1; s_px = me.x; s_py = me.y; open_(M_BENCH); s_page = g; s_close = k; if (getenv("FR_KNOWN")) chart_all(); return; } }
#endif
        if (me.hp > 0 && mote_just_pressed(in, MOTE_BTN_MENU)) { s_back_ = 1; s_px = me.x; s_py = me.y; open_(M_BENCH); stones(0); return; } if (play(in, dt)) { TAKE(c_lift, N_LIFT, 1, .8f, 1); if (run.level >= LAST && run.boss) { if (run.boss == 1) { onwards(); return; } s_mode = M_WON; s_done_t = 0; forget(); fall_open(); return; } run.hp = me.hp; offer(s_off); open_(M_CHOOSE); stones(0); return; } if (me.hp <= 0) { if (s_done_t <= 0) forget(); s_done_t += dt; if (s_done_t > 1 && mote_just_pressed(in, MOTE_BTN_A)) { s_done_t = 0; title(); return; } } else s_done_t = 0; break;
    default: s_done_t += dt; fall_run(); if (mote_just_pressed(in, MOTE_BTN_MENU) && s_done_t < FALLT) { s_done_t = FALLT; return; } if (s_done_t > FALLT + 1 && mote_just_pressed(in, MOTE_BTN_A)) { s_done_t = 0; title(); return; } }
#ifdef MOTE_HOST
    if (getenv("FR_END")) { static int n; static float dry; static int ln; static float lhp; if (s_mode == M_PLAY && run.en < 7) dry += dt; if (s_mode == M_PLAY && ln != run.level * 4 + run.boss) { fprintf(stderr, "GO %d%s hp %d en %d dry %d t %d\n", run.level, run.boss ? "B" : "", (int)me.hp, (int)run.en, (int)dry, (int)run.time); fprintf(stderr, "KIT %d%s g%d %d %d ", run.level, run.boss ? "B" : "", run.gun[0][0], run.gun[1][0], (int)me.hp); int cm = 0; for (int q = P_EMBER; q < NPART; q++) for (int z = 0; z < run.lvl[q]; z++) fprintf(stderr, "%s%d", cm++ ? "," : "", q); fprintf(stderr, " frames %d/%d\n", run.gun[0][0] >= 0 ? run.lvl[run.gun[0][0]] : 0, run.gun[1][0] >= 0 ? run.lvl[run.gun[1][0]] : 0); ln = run.level * 4 + run.boss; dry = 0; } (void)lhp; if ((s_mode == M_PLAY && me.hp <= 0) || s_mode == M_WON) { if (++n == 3) { fprintf(stderr, "END %s %d%s boss %d dry %d t %d\n", s_mode == M_WON ? "WON" : "DIED", run.level, run.boss ? "B" : "", run.boss ? (int)s_foe[0].hp : 0, (int)dry, (int)run.time); fflush(stderr); _exit(0); } } }
    if (getenv("FR_TALK")) { static int lv = -1, dead; static float low, got, was; if (s_mode == M_PLAY) { if (me.hp < low) low = me.hp; if (me.hp < was) got += was - me.hp; was = me.hp; } if (lv != run.level * 8 + s_mode) { lv = run.level * 8 + s_mode; if (s_mode != M_BENCH && s_mode != M_MAKE) { fprintf(stderr, "BOT section %d mode %d hp %d kills %d time %d, before: lowest %d, harm taken %d\n", run.level, s_mode, (int)me.hp, run.kills, (int)run.time, (int)low, (int)got); low = 999; got = 0; was = me.hp; } dead = 0; } if (me.hp <= 0 && !dead) { dead = 1; fprintf(stderr, "BOT died in section %d, kills %d, time %d\n", run.level, run.kills, (int)run.time); } }
#endif
    if (s_mode == M_WON) return;
    lights(s_time); show();
#ifdef MOTE_HOST
    { static int most; if (getenv("FR_COUNT") && s_nq > most) { most = s_nq; fprintf(stderr, "SHAPES %d\n", s_nq); } }
#endif
    if (s_mode == M_TITLE) V_.gun = -1; if (!s_keep) keep_(s_poly); pictures();
#ifdef MOTE_HOST
    { static int f; s_check = getenv("FR_CHECK") != 0; if (s_check && ++f % 300 == 0) fprintf(stderr, "CHECK creature pixels %ld, behind something solid %ld\n", s_seen, s_through); }
    { const char *p = getenv("FR_DUEL"); static int f; if (p && s_mode == M_PLAY) { static float X, Y; static int up; if (!f++) { s_nfoe = s_nitem = 0; int b = 0; float w = 0; for (int i = 0; i < s_nr; i++) { const float q = fminf(s_room[i].ex, s_room[i].ey) + .1f * fmaxf(s_room[i].ex, s_room[i].ey); int c; if (q > w && spot(s_room[i].x, s_room[i].y, .5f, &c)) w = q, b = i; } const Room *o = &s_room[b]; float best = 0; for (int i = 0; i < 64; i++) { const float a = i * .0981748f; int c = where(o->x, o->y, -1), e; const float t = reach_(c, o->x, o->y, s_cell[c].f * .0625f + 1, cosf(a), sinf(a), 0, &e); if (t > best && t < 30) best = t, me.a = a; } best = fminf(best * .8f, 9); me.x = X = o->x; me.y = Y = o->y; me.cell = where(X, Y, -1); me.z = s_cell[me.cell].f * .0625f; int n = 0; while (*p) { const int k = atoi(p); Foe *q = put(k, X + cosf(me.a + (n & 1 ? .13f : n ? -.13f : 0)) * (best - n * 1.5f), Y + sinf(me.a + (n & 1 ? .13f : n ? -.13f : 0)) * (best - n * 1.5f), me.a + 3.14f); if (q && q->cell < 0) s_nfoe--; else if (q) q->st = COMING; n++; while (*p && *p != ',') p++; if (*p) p++; } up = s_nfoe; }
        me.hp = 100; if (f < 260) { me.x = X; me.y = Y; } if (s_nfoe) { const Foe *q = &s_foe[0]; for (int i = s_nfoe - 1; i >= 0; i--) if (s_foe[i].st < DYING || s_foe[i].st == RISE) q = &s_foe[i]; me.a += clampf_(off_(atan2f(q->y - me.y, q->x - me.x) - me.a), -.12f, .12f); } (void)up; } }
    { static int f, lv; if (getenv("FR_STAT") && (++f % atoi(getenv("FR_STAT")) == 0 || (lv && lv != run.level))) { int up = 0; for (int i = 0; i < s_nfoe; i++) up += s_foe[i].st < DYING; fprintf(stderr, "ENERGY section %d left %.0f dry %d free %.0f paid %.0f\n", run.level, run.en, s_dry, s_by[0], s_by[1]); if (run.boss) fprintf(stderr, "BOSS %.0f of %.0f, attacks %d\n", s_foe[0].hp, KIND[s_foe[0].who].hp * harder(.16f), s_foe[0].down); fprintf(stderr, "USE gun %d shots %d firing %.0f damage %.0f kills %d section %d\n", run.gun[me.gun][0], s_shotn, s_firet, s_eff, run.kills, run.level); fprintf(stderr, "STAT frame %d section %d kills %d harm %.0f blows %d left %d of %d mode %d hp %.0f at %.1f %.1f %.2f\n", f, run.level, run.kills, s_harm, s_blows, up, s_nfoe, s_mode, run.hp, me.x, me.y, me.z); } lv = run.level; }
    { static int once; const char *p = getenv("FR_FOES"); if (p && !once++) { s_nfoe = 0; while (*p) { int w; float x, y, a; if (sscanf(p, "%d,%f,%f,%f", &w, &x, &y, &a) == 4) { put(w, x, y, a); s_foe[s_nfoe - 1].st = COMING; if (getenv("FR_CARRY")) { s_foe[0].part = (int8_t)atoi(getenv("FR_CARRY")); s_nitem = 0; lay(I_STONE, 7, 10.2f, 5, where(10.2f, 5, -1)); lay(I_SMALL, 0, 11.3f, 4.6f, where(11.3f, 4.6f, -1)); lay(I_LARGE, 0, 9.3f, 5.2f, where(9.3f, 5.2f, -1)); } } while (*p && *p != ';') p++; if (*p) p++; } } if (p) for (int i = 0; i < s_nfoe; i++) s_foe[i].st = COMING, s_foe[i].step = i + .2f; }
    if (getenv("FR_NOBODY")) s_nfoe = 0;
    if (getenv("FR_CAM")) { float x, y, h, a; if (sscanf(getenv("FR_CAM"), "%f,%f,%f,%f", &x, &y, &h, &a) == 4) { me.x = x; me.y = y; me.a = a; me.cell = where(x, y, -1); me.z = s_cell[me.cell].f * .0625f + h; me.hp = 100; show(); pictures(); } }
#endif
}
static void picture(uint16_t *fb, int y0, int y1) {
#ifdef MOTE_HOST
    { static int fast = -1; if (fast < 0) fast = getenv("FR_FAST") != 0; if (fast) return; }
#endif
    if (s_mode == M_BENCH && s_page) return; if (s_mode == M_WON) { fall_band(fb, y0, y1); return; } if (s_mode == M_CHOOSE || s_mode == M_BENCH) cr_band(fb, y0, y1); else if (s_mode != M_MAKE) g_band(fb, y0, y1); }
/* where to go: a mark along the upper edge, red for the one with the crystal, green for the lift */
static void mark(uint16_t *fb) { float x = s_exit.x, y = s_exit.y, b = 1e9f; int red = 0; for (int i = 0; i < s_nfoe; i++) if (s_foe[i].part >= 0 && s_foe[i].st < DYING) { const float dx = s_foe[i].x - me.x, dy = s_foe[i].y - me.y, d = dx * dx + dy * dy; if (d < b) { b = d; x = s_foe[i].x; y = s_foe[i].y; red = 1; } } float a = atan2f(y - me.y, x - me.x) - me.a; a -= 6.2831853f * floorf(a * .15915494f + .5f); const int X = 64 + (int)(clampf_(a / 1.6f, -1, 1) * 40); const uint16_t c = red ? MOTE_RGB565(255, 90, 50) : MOTE_RGB565(90, 255, 180); mote->draw_rect(fb, 23, 4, 83, 1, MOTE_RGB565(70, 66, 64), 1, 0, 128); for (int j = -3; j < 4; j++) for (int i = -3; i < 4; i++) { const int d = (i < 0 ? -i : i) + (j < 0 ? -j : j); if (d < 4) fb[(4 + j) * 128 + X + i] = d == 3 ? 0 : c; }
    /* the visor: everyone who is near, a stroke each, longer the nearer */
    if (run.lvl[P_VISOR]) for (int i = 0; i < s_nfoe; i++) { const Foe *f = &s_foe[i]; const float dx = f->x - me.x, dy = f->y - me.y, d = dx * dx + dy * dy, R = 9 + 5 * run.lvl[P_VISOR]; if (f->st >= DYING || d > R * R) continue; float q = atan2f(dy, dx) - me.a; q -= 6.2831853f * floorf(q * .15915494f + .5f); const int x_ = 64 + (int)(clampf_(q / 1.6f, -1, 1) * 40), h = d < R * R * .12f ? 4 : d < R * R * .45f ? 3 : 2; for (int y_ = 0; y_ <= h; y_++) fb[(5 + y_) * 128 + x_] = fb[(5 + y_) * 128 + x_ + 1] = y_ == h ? 0 : MOTE_RGB565(255, 170, 70); } }
/* your health: a red crystal that empties from the top */
static void life(uint16_t *fb) { const int full = 14 - (int)ceilf(14 * clampf_(me.hp / maxhp(), 0, 1)); for (int y = 0; y < 14; y++) { const int e = y < 7 ? y : 13 - y, w = e > 3 ? 4 : e + 1; for (int x = -w; x <= w; x++) { const int on = y >= full, edge = x == -w || x == w, lit = x < 0; uint16_t c = on ? lit ? MOTE_RGB565(255, 72, 58) : x == 0 ? MOTE_RGB565(222, 46, 44) : MOTE_RGB565(168, 34, 40) : lit ? MOTE_RGB565(58, 38, 44) : MOTE_RGB565(36, 24, 30); if (edge) c = on ? lit ? MOTE_RGB565(206, 44, 44) : MOTE_RGB565(112, 20, 30) : MOTE_RGB565(22, 16, 20); fb[(112 + y) * 128 + 7 + x] = c; } } fb[115 * 128 + 5] = fb[116 * 128 + 5] = MOTE_RGB565(255, 222, 210);
    if (run.lvl[P_SHIELD] && s_ward <= 0) for (int y = 0; y < 16; y++) { const int e = y < 8 ? y : 15 - y, w = e > 4 ? 5 : e; fb[(111 + y) * 128 + 7 - w] = fb[(111 + y) * 128 + 7 + w] = MOTE_RGB565(90, 190, 255); } }
/* the energy: ten small bars over the health */
static NOINL void bars(uint16_t *fb) { const int n = (int)ceilf(run.en * 10 / emax() - .01f); for (int i = 0; i < 10; i++) for (int y = 0; y < 5; y++) for (int x = 0; x < 3; x++) fb[(105 + y) * 128 + 4 + i * 4 + x - (y > 2)] = i < n ? y < 2 ? MOTE_RGB565(110, 216, 255) : MOTE_RGB565(40, 140, 220) : MOTE_RGB565(30, 36, 48); }
/* the title screen: the name in worn steel, small, so that the scene stays open; the prompt with a dark edge */
#include "title.h"
static NOINL void edged(uint16_t *fb, const char *s, int y) { const int w = words(fb, MOTE_FONT_MED, s, -1, y, 0); for (int k = 0; k < 9; k++) words(fb, MOTE_FONT_MED, s, 64 - w / 2 + k % 3 - 1, y + k / 3 - 1, 0x0841); for (int k = 0; k < 3; k++) mote->text_font(fb, mote->ui_font(MOTE_FONT_MED), s, 64 - w / 2, y, MOTE_RGB565(250, 242, 230)); }
static NOINL void title_(uint16_t *fb) { for (int i = 0; i < TTW * TTH; i++) { const int c = TTL[i >> 1] >> (i & 1) * 4 & 15; uint16_t *o = fb + (TTY + i / TTW) * 128 + TTX + i % TTW; if (c > 2) *o = TTP[c - 3]; else if (c) *o = (uint16_t)(*o - (c == 1 ? *o >> 3 & 0x18E3 : *o >> 2 & 0x39E7)); } edged(fb, s_saved ? "A  continue" : "A  start", s_saved ? 98 : 110); if (s_saved) edged(fb, "B  new run", 112); }
static void g_overlay(uint16_t *fb) { char b[28];
    if (s_mode == M_MAKE) { memset(fb, 0, 128 * 128 * 2); const float q = s_mk < 2 ? .1f : s_mk == 2 ? .1f + .3f * s_k / (s_np + 1) : .4f + .6f * s_k / (s_nc + 1); mote->draw_rect(fb, 24, 62, 80, 3, MOTE_RGB565(40, 34, 32), 1, 0, 128); mote->draw_rect(fb, 24, 62, (int)(80 * clampf_(q, 0, 1)), 3, MOTE_RGB565(220, 120, 40), 1, 0, 128); return; }
    if (s_mode == M_BENCH && s_page) { chart(fb); return; } if (s_mode == M_CHOOSE || s_mode == M_BENCH) { stones_text(fb); if (s_mode == M_BENCH && s_back_) chart_dots(fb); return; }
    if (s_mode == M_TITLE) { title_(fb); return; }
    if (s_mode == M_WON && s_done_t < FALLT) return; if (s_mode == M_WON) { words(fb, MOTE_FONT_LARGE, "YOU ESCAPED", -1, 12, MOTE_RGB565(120, 255, 190)); snprintf(b, sizeof b, "%d killed", run.kills); words(fb, MOTE_FONT_MED, b, -1, 96, INK); snprintf(b, sizeof b, "%d min %d s", (int)run.time / 60, (int)run.time % 60); words(fb, MOTE_FONT_MED, b, -1, 109, INK); return; }
    if (me.hp > 0) { fb[62 * 128 + 64] = 0xFFFF; fb[62 * 128 + 61] = fb[62 * 128 + 67] = fb[59 * 128 + 64] = fb[65 * 128 + 64] = 0xC618; mark(fb); boss_bar(fb); } snprintf(b, sizeof b, "%d", (int)(me.hp + .99f)); words(fb, MOTE_FONT_MED, b, 15, 114, me.hp > 30 ? INK : MOTE_RGB565(255, 70, 40)); life(fb); bars(fb);
    if (s_sayt > 0 && me.hp > 0) { const int y_ = run.boss && s_nfoe && s_foe[0].st < DYING && s_foe[0].st != ASLEEP ? 84 : 14; words(fb, MOTE_FONT_MED, s_say[0], -1, y_, INK); words(fb, MOTE_FONT_MED, s_say[1], -1, y_ + 12, MOTE_RGB565(214, 196, 168)); }
    if (s_block > 0 && me.hp > 0) { const int k = (int)(s_block * 16); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { const int e = x < 127 - x ? x : 127 - x, f = y < 127 - y ? y : 127 - y, d = k - (e < f ? e : f); if (d > 0) { const uint16_t c = fb[y * 128 + x]; int b = (c & 31) + d * 3, g = (c >> 5 & 63) + d * 3; fb[y * 128 + x] = (uint16_t)((c >> 11) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)); } } }
    if (me.hurt > 0) { const int k = (int)(me.hurt * 20); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { const int e = x < 127 - x ? x : 127 - x, f = y < 127 - y ? y : 127 - y, d = k - (e < f ? e : f); if (d > 0) { const uint16_t c = fb[y * 128 + x]; int r = (c >> 11) + d * 3; if (r > 31) r = 31; fb[y * 128 + x] = (uint16_t)(r << 11 | ((c >> 1) & 0x3EF)); } } }
    if (me.hp <= 0) { words(fb, MOTE_FONT_LARGE, "YOU DIED", -1, 44, MOTE_RGB565(255, 80, 40)); snprintf(b, sizeof b, "Section %d, %d killed", run.level, run.kills); words(fb, MOTE_FONT_MED, b, -1, 64, INK); snprintf(b, sizeof b, "Replacement %d sent", s_roll.no + 1); words(fb, MOTE_FONT_MED, b, -1, 80, MOTE_RGB565(214, 196, 168)); } }
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = picture, .overlay = g_overlay };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("The Falling Ring", "austinio7116");
MOTE_GAME_VERSION("0.16.1");
