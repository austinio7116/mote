/*
 * Fairway (working title): golf seen from above, on ground that rises and falls.
 *   rules.inc  the golf: ground, height, clubs, flight, roll (no drawing)      course.h  the holes, baked from course/ by design/bake_course.py
 *   draw.inc   the pictures       sounds.inc  the sounds       sim.inc, checks.inc  golfers that play alone and measurements (desk only)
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
#define NOINL __attribute__((noinline))
#define SMALL __attribute__((noinline, optimize("Os", "fast-math")))      /* built to be small, not quick: only where there is time */
#ifdef MOTE_HOST
#include <stdio.h>
#define HOT(n) __attribute__((noinline))
#else
#define HOT(n) __attribute__((noinline, section(".ramtext." #n)))      /* runs from memory, not flash */
#endif
#include "tilepics.h"
#include "course.h"
#include "rules.inc"
#ifdef MOTE_HOST
#include <time.h>
static double desk_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e6 + t.tv_nsec * 1e-3; }
#endif
#include "draw.inc"
#include "sounds.inc"
enum { ST_TITLE, ST_HELP, ST_INTRO, ST_AIM, ST_SWING, ST_FLY, ST_AFTER, ST_HOLED, ST_CARD, ST_PAUSE, ST_LOAD, ST_INFO, ST_CINFO, ST_COURSE, ST_MAKE, ST_HOLES, ST_BEST, ST_WHO, ST_AWARDS, ST_STATS, ST_GAME, ST_SETUP, ST_CAREER, ST_BOARD, ST_CUP, ST_PLAYOFF, ST_PRIZE, ST_TMAP, ST_TVS, ST_TGAME, ST_TPICK, ST_TLEVEL, ST_TSHOP, ST_TEVENT, ST_TBAG, ST_TOVER, ST_TPLACE, ST_THOLE, ST_TRIVAL, ST_TCALL };      /* from ST_TMAP on: the roguelike (tour.inc); the last four lie over the course */
#define PAGE(s) ((s) == ST_TITLE || ((s) >= ST_COURSE && (s) < ST_TPLACE))
#define NCOURSE 10
static struct { uint32_t magic; int16_t best, bestat[9]; uint32_t seed; uint8_t on, hole, st, tee; int8_t card[9]; uint8_t look; float x, y; int16_t best2[9]; uint8_t shots, course, fwd; int8_t card18[18]; int16_t best18[18], bestall18; uint8_t light, golfer, pick; int16_t more[NGOLFER - 1][38]; uint16_t made, topof[24]; int16_t top[24]; uint8_t toplast; int16_t hole2[2][NGOLFER][18], round2[2][NGOLFER], hole3[1][NGOLFER][18], round3[1][NGOLFER]; uint8_t knob[NKNOB], ask[NKNOB]; int16_t hole4[5][NGOLFER][18], round4[5][NGOLFER]; uint32_t bag; } s_sv;      /* knob: what was asked for of the made-up course being played; ask: how the course maker was left */      /* st: strokes taken on this hole; course: which one the round is on; fwd: the forward tees; light: 0 the course's usual one, else the player's choice + 1; golfer: who plays the round that is on; pick: who is chosen for the next; more: the best scores of the others: 9 + 3 + 18 holes, then the nine, spare, Cormorant Cove; hole2, round2: the same for Azalea and Lagoon; hole3, round3: Merlin Heath; hole4, round4: Old Skerry Links, Driftwood Point, Greysand Bay and two more after it (anything new goes at the end, or old saves are misread) */
#define MAGIC 0x46575933u
/* the courses. The first and the sixth are empty: their holes are gone, but saved games know the others by their numbers */
static const struct { const char *name, *brief; uint8_t first, n, par; } COURSE[] = { { "", "", 0, 0, 0 }, { "CORMORANT COVE", "CORMORANT", 12, 18, 72 }, { GC.name, GC.name, NHOLE, 18, 72 }, { "AZALEA HOLLOW", "AZALEA", 30, 18, 72 }, { "LAGOON STADIUM", "LAGOON", 48, 18, 72 }, { "", "", 66, 0, 0 }, { "OLD SKERRY LINKS", "SKERRY", 84, 18, 72 }, { "DRIFTWOOD POINT", "DRIFTWOOD", 102, 18, 72 }, { "GREYSAND BAY", "GREYSAND", 120, 18, 72 }, { "PELICAN DUNES", "PELICAN", 138, 18, 72 } };      /* number 2 is whatever course has been made up: s_sv.made says which */
#define NFIXED (NCOURSE - 3)      /* the real ones */
#define FRONTHOLE 17      /* lies behind the front page */
static int course_of(int hole) { return hole >= NHOLE ? 2 : hole < 12 ? 0 : hole < 30 ? 1 : 3 + (hole - 30) / 18; }
static int course_at(int turn) { static const uint8_t C[NFIXED] = { 1, 3, 4, 6, 7, 8, 9 }; return C[turn]; }
static int turn_of(int c) { for (int i = 0; i < NFIXED; i++) if (course_at(i) == c) return i; return 0; }
#define CRS (&COURSE[s_sv.course])
static int16_t *best_at(int h) { static int16_t none; if (h >= NHOLE) { none = 0; return &none; } if (h >= 84) return &s_sv.hole4[(h - 84) / 18][s_golfer][(h - 84) % 18]; if (h >= 66) return &s_sv.hole3[(h - 66) / 18][s_golfer][(h - 66) % 18]; if (h >= 30) return &s_sv.hole2[(h - 30) / 18][s_golfer][(h - 30) % 18]; if (s_golfer) return &s_sv.more[s_golfer - 1][h]; return h < 9 ? &s_sv.bestat[h] : h < 12 ? &s_sv.best2[h - 9] : &s_sv.best18[h - 12]; }
static int8_t *card_at(int h) { return h < 9 ? &s_sv.card[h] : &s_sv.card18[(h - 12) % 18]; }
static uint16_t made_id(void) { uint32_t k = 0; for (int i = 0; i < NKNOB; i++) k = k * 13 + GC.knob[i]; return (uint16_t)((GC.seed * 4 + s_golfer) ^ (k ? (k * 2654435761u >> 16 & 0xFFFC) : 0)); }
static int16_t *best_round(int c) { if (c == 2) { static int16_t none; const uint16_t id = made_id(); for (int i = 0; i < 24; i++) if (s_sv.topof[i] == id) return &s_sv.top[i]; none = 0; return &none; }      /* the best rounds of the last 24 made-up courses */
    if (c > 5) return &s_sv.round4[c - 6][s_golfer]; if (c > 4) return &s_sv.round3[c - 5][s_golfer]; if (c > 2) return &s_sv.round2[c - 3][s_golfer]; if (s_golfer) return &s_sv.more[s_golfer - 1][30 + c]; return c ? &s_sv.bestall18 : &s_sv.best; }
static char s_hn[12]; static int hole_no(int h) { return h >= NHOLE ? h - NHOLE + 1 : h < 9 ? h + 1 : h < 12 ? h - 8 : (h - 12) % 18 + 1; }
static int s_state = ST_TITLE, s_back, s_sel, s_page, s_prac, s_prhole = 12, s_newbest;
static float s_t, s_time, s_x, s_y, s_vx, s_vy;      /* the ball at rest; where the view wants to be */
static int s_frontp;      /* the front page's hole is painted only from afar: its pictures lie where the near one would be */
static int s_lie, s_tee, s_pin, s_look_on, s_mapped, s_cardlast; static Wind s_wind; static Shot s_s; static Ball s_b;
static float s_fwd, s_side, s_need, s_pdist, s_pdh, s_turn, s_acc, s_golf = -1, s_flyt; static int s_out_of_reach, s_wasnear;
static float s_bar, s_power, s_e; static int s_phase;      /* the marker on the bar; 0 going up, 1 coming back unset, 2 coming back to the mark */
#define NLINE 90
static struct { int16_t x, y; uint8_t see; } s_line[NLINE]; static int s_nline, s_nsolid; static float s_lnear; static float s_lx, s_ly, s_ldist; static int s_lhit;      /* trees in the way: 0 none, 1 branches overhead or a few leaves, 2 a trunk or the thick of a crown */
static struct { float x, y, z, vx, vy, vz, t; uint16_t c; } s_bits[64]; static int s_nbits;
static struct { float x, y, z; } s_trail[14]; static int s_ntrail; static float s_trt;
static char s_say[28]; static float s_sayt; static uint16_t s_sayc;
static uint32_t s_rnd = 77; static float rf(void) { s_rnd = s_rnd * 1664525u + 1013904223u; return (s_rnd >> 8) / 16777216.0f; }
/* buttons, or on the desk the robot's fingers */
static uint16_t s_now, s_was; static float s_rep[4];
static int held(int b) { return s_now >> b & 1; }
static int hit(int b) { return (s_now & ~s_was) >> b & 1; }
static int again(int b) { return hit(b) || (b < 4 && s_rep[b] > .32f && fmodf(s_rep[b], .09f) < .034f && held(b)); }
static void say(const char *t, uint16_t c, float s) { char *p = s_say; while (*t && p < s_say + 27) *p++ = *t++; *p = 0; s_sayc = c; s_sayt = s; }
static void aw(int i), aw_fire(void), aw_events(int e), aw_ball(void), aw_done(int st), aw_load(void); static int aw_waits(void); static int aw_step(float dt); static uint8_t s_balled;      /* the ball that lies still has been counted */
#define AWCALL (s_state == ST_HOLED || s_state == ST_THOLE || s_state == ST_TCALL)
static int aw_pending(void);
enum { PG_CARDS, PG_HOLE, PG_CLUBS, PG_GREEN, PG_MATCH, PG_REPLAY, PG_STATS, NPG }; static int s_pg; static void pg_open(int p), film_start(void), film_step(void), film_end(void), film_none(void);      /* pages.inc */
static int s_ev; static void ev_save(void); static int ev_last(void);
static uint32_t my_bag(void) { const uint32_t b = s_sv.bag; return b >> PUTTER == 1 && b & WEDGES && __builtin_popcount(b) <= 14 ? b : BAG14; }
static void save(void) { if (s_prac) return; if (s_ev) { ev_save(); return; } { s_sv.x = s_x; s_sv.y = s_y; s_sv.tee = s_tee; s_sv.magic = MAGIC; } s_sv.look = s_look; mote->save(0, &s_sv, sizeof s_sv); }
static void puff(float x, float y, float z, int n, float v, uint16_t c, uint16_t c2) { for (int i = 0; i < n; i++) { int k = s_nbits++ % 64; float a = rf() * 6.283f, q = v * (.3f + rf()); s_bits[k].x = x; s_bits[k].y = y; s_bits[k].z = z; s_bits[k].vx = cosf(a) * q; s_bits[k].vy = sinf(a) * q; s_bits[k].vz = v * (.6f + rf()); s_bits[k].t = .5f + rf() * .3f; s_bits[k].c = i & 1 ? c2 : c; } }
static uint32_t mixup(uint32_t a) { a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; return a ^ a >> 16; }
static NOINL void hole_paint(void) { if (H == &s_gh && !s_fresh) outline(); paint(s_map, H->far, 256, H->rows * 8, 1, 0, 0, s_work); s_fresh = 0; paint(s_close, H->near, CLOSE, CLOSE, 3, H->cx, H->cy, s_work); plant_all(); grow_all(); shadows(s_map, 256, H->rows * 8, 1, 0, 0); shadows(s_close, CLOSE, CLOSE, 3, H->cx, H->cy); }
static int s_fixed;      /* desk: style and light chosen from outside */
/* A hole is laid out and painted in small steps, so that a Thumby Color can show how far it is and still answer its buttons: load_begin, then load_step until it says 1. load_hole does it all at once. */
static struct { int n, st, y, relit, style, real; uint8_t on, lies; } s_ld;      /* lies: a whole hole is there to be drawn */
 static void (*s_then)(void);      /* s_then: what to do when it lies there, while the state is ST_LOAD */
enum { LD_PLAN, LD_LINES, LD_PLANTS, LD_FAR, LD_NEAR, LD_GROW, LD_SHADOWS, LD_LIGHT, LD_DONE };
static void load_stop(void) { if (s_ld.on) { s_ld.on = 0; s_painted = -1; s_fresh = 0; } }      /* half a hole is no hole */
static void load_begin(int n) { load_stop(); s_frontp = 0;
    uint32_t r = mixup(s_sv.seed + n * 977 + 5); if (s_prac) r = mixup(r + (uint32_t)(mote->micros() >> 10)); s_pin = r & 1; float a = (r >> 1 & 255) / 255.0f, b = (r >> 9 & 255) / 255.0f; s_wind.n = (uint8_t)(a * b * 9.99f + (r >> 17 & 1)); if (s_wind.n > 9) s_wind.n = 9; s_wind.dir = r >> 20 & 7;
#ifdef MOTE_HOST
    if (getenv("FW_WIND")) { s_wind.n = atoi(getenv("FW_WIND")) / 10; s_wind.dir = atoi(getenv("FW_WIND")) % 10; }
#endif
    int relit = 0; const int style = s_painted < 0 ? -1 : s_style; if (!s_fixed) { s_style = (uint8_t)hole_style(n); const int was = s_light; s_light = s_sv.light && s_sv.light <= NLIGHT ? s_sv.light - 1 : n >= NHOLE ? GC.land->light : s_style == 8 ? 4 : s_style == 9 || s_style >= 11 ? 0 : s_style == 1 || s_style == 10 ? 3 : 1; relit = was != s_light; if (relit || style != s_style) s_painted = -1; }
    s_ld.n = n; s_ld.st = LD_PLAN; s_ld.y = 0; s_ld.relit = relit; s_ld.style = style; s_ld.real = H->nreal > 0; s_ld.on = 1; }
static NOINL int load_step(void) {
    if (!s_ld.on) return 1; s_ld.lies = 0; const int rows = H->rows * 8;
    switch (s_ld.st) {
    case LD_PLAN: H = hole_ptr(s_ld.n); if (s_painted == s_ld.n && (H != &s_gh || s_fresh)) { s_pinx = H->pin[s_pin][0]; s_piny = H->pin[s_pin][1]; s_ld.st = LD_PLANTS; } break;
    case LD_LINES: outline_rows(s_ld.y, s_ld.y + 32); s_ld.y += 32; if (s_ld.y < rows) return 0; break;
    case LD_PLANTS: s_painted = s_ld.n; hole_load(s_ld.n, s_pin); plant_all(); if (s_ld.relit || s_ld.style != s_style || s_ld.real != (H->nreal > 0)) shades(); break;
    case LD_FAR: paint_band(s_ld.y, s_map, H->far, 256, rows, 1, 0, 0, s_work); s_ld.y += PBAND; if (s_ld.y < rows) return 0; s_fresh = 0; break;
    case LD_NEAR: if (s_frontp) break; paint_band(s_ld.y, s_close, H->near, CLOSE, CLOSE, 3, H->cx, H->cy, s_work); s_ld.y += PBAND; if (s_ld.y < CLOSE) return 0; break;
    case LD_GROW: if (!s_ld.y) plant_all(); if (grow_step(!s_ld.y++)) return 0; break;
    case LD_SHADOWS: shadows(s_map, 256, rows, 1, 0, 0); if (!s_frontp) shadows(s_close, CLOSE, CLOSE, 3, H->cx, H->cy); break;
    default: find_bursts(); relief_all(); s_ld.on = 0; s_ld.lies = 1; if (s_frontp) s_painted = -1; s_frontp = 0; }
    s_ld.y = 0; s_ld.st++; return !s_ld.on; }
static float load_part(void) {      /* how much is done, 0 to 1, by what each step takes: laying out a made-up hole takes as long as painting it */
    static const float W[2][LD_DONE] = { { 2, 5, 2, 62, 14, 7, 5, 3 }, { 9, 41, 1, 26, 11, 8, 3, 1 } }; const float *w = W[s_ld.n >= NHOLE]; if (!s_ld.on) return 1; float d = 0; for (int i = 0; i < s_ld.st; i++) d += w[i]; const int all = s_ld.st == LD_NEAR ? CLOSE : s_ld.st == LD_GROW ? 12 : H->rows * 8; return (d + w[s_ld.st] * CL((float)s_ld.y / all, 0, 1)) / 100; }
static void load_all(void) { while (!load_step()) { } if (s_then) { void (*f)(void) = s_then; s_then = 0; f(); } }
static void load_some(void) {      /* one frame's share: a fast machine is done at once, a Thumby Color does a step or two */
#ifdef MOTE_HOST
    if (getenv("FW_LOAD")) { if (load_step()) load_all(); return; } if (getenv("MOTE_DT_MS")) { load_all(); return; }
#endif
    const uint32_t t0 = (uint32_t)mote->micros(); while (s_ld.on && (uint32_t)mote->micros() - t0 < 14000) load_step(); if (!s_ld.on) load_all(); }
static void load_hole(int n) {
    load_begin(n);
#ifdef MOTE_HOST
    if (getenv("FW_TIME")) { double t[LD_DONE] = { 0 }, was = desk_us(), all = 0; while (s_ld.on) { const int st = s_ld.st; load_step(); const double now = desk_us(); t[st] += now - was; all += now - was; was = now; } fprintf(stderr, "TIME hole %d: made in %.2f ms;", n + 1, all / 1000); for (int i = 0; i < LD_DONE; i++) fprintf(stderr, " %.0f%%", 100 * t[i] / all); fprintf(stderr, "\n"); }
#endif
    while (!load_step()) { } }
static int near_ok(float x, float y) { float a = x - H->cx, b = y - H->cy; return a > 3 && b > 3 && a < CLOSE / 3 - 3 && b < CLOSE / 3 - 3; }
static int look_size(void); static void view_snap(void);
static void view_goal(float x, float y) {      /* where the top left corner should be to show a point well */
    const int was = s_lk, S = look_size(); s_lk = S > 1 ? S : 0;
    const int low = s_state == ST_FLY || s_state == ST_AFTER || s_state == ST_HOLED || s_state == ST_THOLE || s_state == ST_TCALL || s_state == ST_TRIVAL || (s_state == ST_INFO && s_pg == PG_REPLAY) ? 128 : 102;      /* while aiming the panel hides the last 26 rows, so the map may end behind it */
    if (s_view.v == V_NEAR) { s_vx = CL((x - H->cx) * 3 - 64, 0, CLOSE - 128); s_vy = CL((y - H->cy) * 3 - 52, 0, CLOSE - low); } else { s_vx = CL(x * S - 64, 0, 256 * S - 128); s_vy = CL(y * S - 52, 0, H->rows * 8 * S - low); if (s_lk != was) view_snap(); }
}
static void view_snap(void) { s_view.x = s_vx; s_view.y = s_vy; s_view.ix = (int)s_view.x; s_view.iy = (int)s_view.y; }
static void view_whole(int intro) { s_view.v = V_WHOLE; float k = H->rows * 8 / 122.0f; if (k < 3.4f) k = 3.4f; s_view.k = k; int w = (int)(256 / k); s_view.ox = intro ? 128 - w : 64 - w / 2; s_view.oy = 64 - (int)(H->rows * 4 / k); }
/* zoom. s_z: this shot is short, so the course is shown at twice its size; s_zl: how near the look at the target is: -1 the whole hole, 0 as always, 1 close */
static int s_z, s_zl, s_homev; static float s_lookd;
static int look_size(void) { return s_view.v != V_MAIN ? 1 : s_state == ST_AIM && s_look_on ? s_zl > 0 ? 3 : 1 : s_z ? 2 : 1; }      /* dots to a yard on the course */
/* hooks for the roguelike, all quiet in an ordinary round */
static int s_tour, s_who, s_mate; static void foresee(void); static int tour_lie(int k); static void tour_fire0(Shot *s); static void tour_fire1(void); static void tour_after(void); static void tour_fly(float dt); static void tour_step(void); static void tour_events(int e); static void sparks(void); static int more_moving(void); static void bag(int all); static int s_slow, s_reverse;
static float shown_yards(void) { if (s_s.club == PUTTER) return PUTTFT[s_s.putt] / 3.0f; float h, v; full_speed(s_s.club, s_lie, s_s.sy, 0, &h, &v); return h * v * 2 / GRAV; }      /* from here, on the flat, with this spin */
/* chips: near the green the shortest wedge has shorter bars too, as the putter has, so that the marker need not be stopped in the first inch. Shot.putt says which: 0 the full swing */
static const uint8_t CHIPY[5] = { 0, 45, 30, 18, 10 };
static float chip_more(float p) { if (!is_chip(&s_s, s_lie)) return 1; float h, v; full_speed(s_low | LOW, s_lie, 0, 0, &h, &v); const float q = sqrtf(p < .01f ? .01f : p); return 1 + chip_run(h * q, v * q, GREEN) / (h * v * q * q * 2 / GRAV); }      /* flight and run on a level green, times the flight */
static float chip_k(void) { if (s_s.club != s_low || !s_s.putt) return 1; const float full = shown_yards(), k = CHIPY[s_s.putt] / (full * chip_more(CHIPY[s_s.putt] / full * .66f)); return k < 1 ? k : 1; }      /* how much of a full swing the whole bar is */
static float chip_need(void) {      /* the power that brings a chip to the flag, flight and run, with the kind of ground it lands on; the slopes are for the player to read */
    float h, v, best = 0, least = 1e9f; full_speed(s_low | LOW, s_lie, 0, s_fwd, &h, &v); const float ux = (s_pinx - s_x) / (s_pdist + .01f), uy = (s_piny - s_y) / (s_pdist + .01f);
    for (int i = 6; i <= 20; i++) { const float c = s_pdist * i * .05f, p = need_power(s_low | LOW, s_lie, 0, s_fwd, c, s_pdh * i * .05f), q = sqrtf(p); int k = kind_at(s_x + ux * c, s_y + uy * c); if (k == WATER || k == OUTB) continue; const float off = fabsf(c + chip_run(h * q, v * q, k) - s_pdist); if (off < least - .01f) { least = off; best = p; } }
    return best > 0 ? best : need_power(s_low | LOW, s_lie, 0, s_fwd, s_pdist, s_pdh); }
static int club_ok(int c) { return c >= 0 && c < NCLUB && s_bag >> c & 1 && (c || s_tee) && (c != PUTTER || (near_ok(s_x, s_y) && (s_lie == FAIR || s_lie == ROUGH) && !s_tee)); }      /* can it be played from here? */
static int chip_ok(int i) { return !i || (!s_tee && s_pdist < 60 && CHIPY[i] < shown_yards() * .85f); }
static NOINL void preview(void); static void use_club(int k) { const int from = s_s.club; s_s.club = (uint8_t)k; s_s.putt = 0; if (from == PUTTER && k == s_low && chip_ok(4)) s_s.putt = 4; if (k == PUTTER) { s_s.sx = s_s.sy = 0; s_s.putt = suggest_putt(s_pdist * 3 * 1.2f, s_pdh * 3); } preview(); }
/* what the numbers and the dotted line show, worked out again after every change of aim, club or spin */
static SMALL void preview(void) {
    float dx = s_pinx - s_x, dy = s_piny - s_y; s_pdist = hypotf(dx, dy); s_pdh = height(s_pinx, s_piny, 0, 0) - height(s_x, s_y, 0, 0); lie_slope(s_x, s_y, s_s.aim, &s_fwd, &s_side); s_nline = 0; s_lhit = 0; if (s_s.club == PUTTER) { s_need = s_pdist * 3 / PUTTFT[s_s.putt]; if (s_tour) foresee(); return; }
    s_need = is_chip(&s_s, s_lie) ? chip_need() : need_power(s_s.club, s_lie, s_s.sy, s_fwd, s_pdist, s_pdh); const float ck = chip_k(); s_out_of_reach = s_need > ck; Shot s = s_s; s.err = 0; Wind calm = { 0, 0 }; Ball b;
    s_lnear = 1e9f; for (int pass = 0; pass < 2; pass++) { s.power = pass || s_out_of_reach ? ck : s_need; strike(&b, s_x, s_y, &s, s_lie, calm); b.ghost = 1; int n = 0, see = 0, run = -1, trunk = 0; float next = 0, leaves = 0; const float gap = s_view.v == V_NEAR || (s_look_on && s_homev == V_NEAR) ? 1.7f : s_z ? 2.5f : 5;
        while (b.st == B_FLY && !b.bounced && n++ < 1200) { ball_step(&b); const float d = hypotf(b.x - s_x, b.y - s_y); if (b.see > see) see = b.see; const float fine = gap > 2.5f ? 2.5f : gap;
            if ((d > next || (see && d > next - gap + fine)) && s_nline < NLINE && (!pass || d > s_ldist)) { next = d + (pass ? gap * 2 : gap); if (d <= gap && !see) continue;
                /* one crossing of a crown: yellow if it is only overhead or thin, red all along if there is a trunk or a lot of leaves */
                if (see < 2) { run = -1; } else if (run < 0) { run = s_nline; leaves = b.leaf; trunk = 0; } if (see == 3) trunk = 1; const int bad = see < 2 ? see > 0 : trunk || b.leaf - leaves > 3 ? 2 : 1; if (bad == 2) for (int i = run; i < s_nline; i++) s_line[i].see = 2;
                s_line[s_nline].x = (int16_t)(b.x * 8); s_line[s_nline].y = (int16_t)(b.y * 8); s_line[s_nline++].see = (uint8_t)bad; if (!pass) { if (bad > s_lhit) s_lhit = bad; if (bad == 2 && d < s_lnear) s_lnear = d; } see = 0; } }
        if (!pass) { s_lx = b.x; s_ly = b.y; s_ldist = hypotf(b.x - s_x, b.y - s_y); s_nsolid = s_nline; if (s_out_of_reach) break; } }
    if (s_tour) foresee();
}
static SMALL void next_shot(void) {      /* the ball lies: choose a place to aim at, a club, a view */
    const int from = s_view.v;
    s_state = ST_AIM; s_t = 0; s_lie = s_tee ? TEE : lie_at(s_x, s_y); if (s_lie == TEE && !s_tee) s_lie = FAIR; if (s_tour) s_lie = tour_lie(s_lie); memset(&s_s, 0, sizeof s_s); float tx, ty; int pin = next_target(s_x, s_y, s_lie, s_tee, &tx, &ty); s_s.club = suggest_club(s_x, s_y, s_lie, s_tee, tx, ty, pin); s_s.aim = atan2f(tx - s_x, s_y - ty); if (s_s.club == PUTTER) s_s.putt = suggest_putt(hypotf(s_pinx - s_x, s_piny - s_y) * 3, (height(s_pinx, s_piny, 0, 0) - height(s_x, s_y, 0, 0)) * 3);
    s_view.v = near_ok(s_x, s_y) && near_ok(s_pinx, s_piny) ? V_NEAR : V_MAIN; s_z = s_view.v == V_MAIN && fabsf(s_x - s_pinx) < 52 && fabsf(s_y - s_piny) < 38; s_zl = s_z || s_view.v == V_NEAR; s_mapped = s_look_on = 0; s_golf = 0; s_ntrail = 0; preview();
    if (s_lhit == 2 && s_lnear < 45 && s_s.club != PUTTER) { const int was = s_s.club; int c = club_step(was, 1); for (; c <= s_low; c = club_step(c, 1)) { s_s.club = c; preview(); if (s_lhit < 2) break; } if (c > s_low) { s_s.club = was; preview(); } }      /* trees close in front: a club that gets over them, if there is one */
    if (pin && !s_tee && s_s.club >= I9 && s_s.club <= s_low && s_need * shown_yards() < 36) { const Shot was = s_s; s_s.club = s_low; int i = 4; for (; i > 0; i--) if (chip_ok(i)) { s_s.putt = (uint8_t)i; preview(); if (s_need < chip_k() * .8f) break; } if (!i) s_s = was; preview(); }
    s_sayt = 0; if (s_view.v == V_NEAR || s_z) view_goal((s_x + s_pinx) / 2, (s_y + s_piny) / 2); else view_goal(s_x + sinf(s_s.aim) * 34, s_y - cosf(s_s.aim) * 34);
    if (s_view.v != from) view_snap();      /* the two maps are measured differently: never slide from one into the other */
}
static int s_nexth, s_psel; static void start_on(void) { film_none(); s_sv.hole = s_nexth; s_sv.st = 0; s_tee = 1; s_x = H->tee[0]; s_y = H->tee[1]; if (s_sv.fwd) { s_x = H->fwd[0]; s_y = H->fwd[1]; } s_state = ST_INTRO; s_t = 0; view_whole(1); save(); }
static void start_hole(int n) { s_nexth = n; load_begin(n); s_then = start_on; s_state = ST_LOAD; }
static void new_round(void) { s_prac = 0; s_sv.golfer = s_golfer = s_sv.pick; s_sv.on = 1; memset(s_sv.card, 0, sizeof s_sv.card); memset(s_sv.card18, 0, sizeof s_sv.card18); s_sv.seed = mixup((uint32_t)mote->micros() ^ (uint32_t)(s_time * 1000)); start_hole(CRS->first); }
static void made(int seed, const uint8_t *knob) { if (seed < 1 || seed > 6 * NMADE) seed = 1; for (int i = 0; i < NKNOB; i++) s_knob[i] = knob[i] > (i ? 5 : NLAND) ? 0 : knob[i]; if (GC.seed != (uint32_t)seed || memcmp(GC.knob, s_knob, NKNOB)) { gen_course((uint32_t)seed); s_made = -1; } }
#include "faves.inc"
static void resume_on(void) { film_none(); s_tee = s_sv.tee; if (*card_at(s_sv.hole)) { s_state = ST_CARD; s_t = 0; s_cardlast = 0; view_whole(0); return; } if (!s_sv.st) { s_nexth = s_sv.hole; start_on(); return; } s_x = s_sv.x; s_y = s_sv.y; next_shot(); view_snap(); }
static void resume(void) { s_prac = 0; if (s_sv.course == 2) made(s_sv.made, s_sv.knob); s_golfer = s_sv.golfer; load_begin(s_nexth = s_sv.hole); s_then = resume_on; s_state = ST_LOAD; }
static int total(int *par) { int t = 0, p = 0; for (int i = CRS->first; i < CRS->first + CRS->n; i++) if (*card_at(i)) { t += *card_at(i); p += hole_par(i); } if (par) *par = p; return t; }
static void fire(void) {
    if (s_tour) tour_fire0(&s_s); strike(&s_b, s_x, s_y, &s_s, s_lie, s_wind); s_sv.st++; aw_fire(); if (s_tour) tour_fire1(); film_start(); s_state = ST_FLY; s_t = 0; s_acc = 0; s_ntrail = 0; s_flyt = 0; s_wasnear = s_view.v == V_NEAR; mote->rumble(s_s.club == PUTTER ? .2f : .3f + .4f * s_s.power, s_s.club == PUTTER ? 30 : 60);
    { const float a = fabsf(s_s.err); shot_sound(s_s.club, s_s.power, a == 0 ? 1 : a < 2.5f ? .7f : a < 6 ? .35f : 0, s_lie); } if (s_s.club != PUTTER) { if (s_lie == SAND) puff(s_x, s_y, 0, 10, 5, RGB(236, 214, 146), RGB(200, 170, 110)); }
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) fprintf(stderr, "HIT hole %d shot %d %s p%.2f err %.1f aim %.0f lie %s (%.1f,%.1f) wind %d/%d\n", s_sv.hole + 1, s_sv.st, CLUB[s_s.club].name, s_s.power, s_s.err, s_s.aim * 57.3f, GNAME[s_lie], s_x, s_y, s_wind.n, s_wind.dir);
#endif
}
static int far18(void); 
static void cheer(int strokes) { const int d = strokes - H->par; if (d < 0) sfx(d < -1 || strokes == 1 ? S_GREAT : S_BIRDIE, 1); else if (d == 0) sfx(S_PAR, 1); if (d < 0) mote->rumble(strokes == 1 ? 1 : .5f, strokes == 1 ? 500 : 160); }
static void confetti(int strokes, float dt) {      /* round the flag while a score under par is called out; for a hole in one it goes on, with the sound once more */
    static const uint16_t C[5] = { GOLD, WHITE, RGB(255, 92, 92), RGB(96, 208, 255), RGB(140, 236, 110) }; const int d = strokes - H->par, ace = strokes == 1; if (d >= 0 || s_t > (ace ? 2.6f : d < -1 ? 1.4f : .7f)) return;
    const int was = (int)((s_t - dt) * 6), now = (int)(s_t * 6); if (now != was || s_t <= dt) { puff(s_pinx + rf() * 8 - 4, s_piny + rf() * 6 - 3, 1, ace ? 12 : 7, ace ? 13 : 9, C[now % 5], C[(now + 2) % 5]); if (ace && now == 6 && was < 6) sfx(S_GREAT, .8f); }
}
static void finish_hole(int strokes) {
    if (!s_prac) *card_at(s_sv.hole) = (int8_t)strokes; s_state = ST_HOLED; s_psel = 0; s_t = 0; s_newbest = 0; int16_t *b = best_at(s_sv.hole); if (!*b || strokes < *b) *b = strokes;
    cheer(strokes); if (s_prac) return; aw_done(strokes);
    if (s_ev && !(ev_last() && far18())) { save(); return; } if (s_ev || s_sv.hole == CRS->first + CRS->n - 1) { int t = total(0); int16_t *br = best_round(s_sv.course); s_sv.on = 0; if (!*br || t < *br) { s_newbest = *br != 0; if (s_sv.course == 2 && !*br) { int k = s_sv.toplast++ % 24; for (int q = 0; q < 24 && fv_kept(s_sv.topof[k]); q++) k = s_sv.toplast++ % 24; s_sv.topof[k] = made_id(); br = &s_sv.top[k]; } *br = (int16_t)t; } } save();
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) fprintf(stderr, "DONE hole %d in %d at %.1f s\n", s_sv.hole + 1, strokes, s_time);
#endif
}
static void after_shot(void) {      /* the ball has stopped, or is gone */
    if (s_tour) { tour_after(); return; } if (aw_waits()) return;
    if (s_b.st == B_IN) { finish_hole(s_sv.st); return; } const int most = H->par * 2 + 2; if (s_b.st == B_WET) { s_sv.st++; drop_spot(&s_b, &s_x, &s_y); s_tee = 0; } else if (s_b.st == B_OUT) s_sv.st++; else { s_x = s_b.x; s_y = s_b.y; s_tee = 0; }
    if (s_sv.st >= most) { finish_hole(most); return; } save(); next_shot();
}
static void burn_up(float x, float y);
static SMALL void fly(float dt) {
    static int let_go; const int down = held(MOTE_BTN_A) || held(MOTE_BTN_B); if (s_flyt < .4f) let_go = 0; else if (!down) let_go = 1; const int fast = let_go && down;      /* the press that struck the ball does not count, nor one that came a moment too late: the button must be up once after that */ s_flyt += dt; if (s_tour) tour_fly(dt); s_acc += dt * (fast ? 4 : 1) * (s_tour ? s_who || s_mate ? 1.5f : s_slow && s_b.st == B_FLY ? .35f : 1 : 1); if (s_acc > .4f) s_acc = .4f; if (s_golf > 3 && s_golf < 5) s_golf += dt * 5;
    while (s_acc >= STEP) { s_acc -= STEP; if (s_tour) tour_step(); if (!ball_moving(&s_b)) continue; ball_step(&s_b); film_step(); s_trt += STEP; if (s_trt > .035f && s_s.club != PUTTER) { s_trt = 0; int k = s_ntrail++ % 14; s_trail[k].x = s_b.x; s_trail[k].y = s_b.y; s_trail[k].z = s_b.z - height(s_b.x, s_b.y, 0, 0); } }
    const int e = (int)s_b.ev; s_b.ev = 0; aw_events(e); if (s_tour) { if (e) tour_events(e); sparks(); }
    if (e & (EV_TREE | EV_LEAF)) { const int hard = e & EV_TREE; leafy(.6f); puff(s_b.x, s_b.y, 4, hard ? 8 : 4, 5, RGB(104, 172, 76), RGB(44, 110, 54)); if (hard) { sfx(S_TRUNK, .5f); say("HIT A BRANCH", WHITE, 1); } }
    if (e & EV_TRUNK) { sfx(S_TRUNK, 1); mote->rumble(.4f, 60); puff(s_b.x, s_b.y, 1, 6, 5, RGB(150, 112, 74), RGB(104, 172, 76)); say("OFF THE TRUNK", WHITE, 1); }
    if (e & EV_LAND) { int k = s_b.evk; float v = s_b.evv / 30; if (v > .05f) { if (k == SAND) { sfx(S_SAND, 1); puff(s_b.x, s_b.y, 0, 8, 5, RGB(236, 214, 146), RGB(200, 170, 110)); } else { sfx(k == GREEN ? S_GREEN : S_LAND, .25f + v); puff(s_b.x, s_b.y, 0, (int)(1 + v * 4), 3, RGB(148, 218, 104), RGB(84, 146, 62)); } }
        if (s_view.v == V_MAIN && near_ok(s_b.x, s_b.y) && near_ok(s_pinx, s_piny)) { s_view.v = V_NEAR; s_wasnear = 1; s_golf = -1; s_ntrail = 0; view_goal((s_b.x + s_pinx) / 2, (s_b.y + s_piny) / 2); view_snap(); } }
    if (s_view.v == V_NEAR && !near_ok(s_b.x, s_b.y)) { s_view.v = V_MAIN; s_z = s_pdist < 60; view_goal(s_b.x, s_b.y); view_snap(); s_ntrail = 0; }
    if (e & EV_LIP) say("LIPPED OUT", WHITE, 1); if (e & EV_IN) { s_sayt = 0; sfx(S_CUP, 1); mote->rumble(.5f, 120); puff(s_pinx, s_piny, 0, 16, 7, GOLD, WHITE); } if (e & EV_WET && s_hot && !VOLC) { sfx(s_style == SKYS ? S_NO : S_SPLASH, 1); if (s_style != SKYS) puff(s_b.x, s_b.y, 0, 14, 7, RGB(150, 208, 244), WHITE); say(s_style == SKYS ? "OVER THE EDGE  +1" : s_style == FROST ? "THROUGH THE ICE  +1" : "IN THE WATER  +1", RGB(150, 208, 244), 2); } else if (e & EV_WET && s_hot) { sfx(S_BURN, 1); mote->rumble(.4f, 160); burn_up(s_b.x, s_b.y); puff(s_b.x, s_b.y, 0, 18, 9, RGB(255, 170, 50), RGB(255, 90, 16)); say("BURNT IN THE LAVA  +1", RGB(255, 170, 70), 2); } else if (e & EV_WET) { sfx(S_SPLASH, 1); puff(s_b.x, s_b.y, 0, 14, 7, RGB(150, 208, 244), WHITE); say("IN THE WATER  +1", RGB(150, 208, 244), 2); } if (e & EV_OUT) { sfx(S_NO, 1); say("OUT OF BOUNDS  +1", RGB(255, 150, 110), 2); }
    if (s_view.v == V_NEAR) { view_goal(s_b.x * .6f + s_pinx * .4f, s_b.y * .6f + s_piny * .4f); } else { float k = s_b.st == B_FLY && !s_b.bounced ? .42f : .1f; view_goal(s_b.x + s_b.vx * k, s_b.y + s_b.vy * k); }
    if (!ball_moving(&s_b) && !(s_tour && more_moving())) { s_state = ST_AFTER; s_t = 0; s_balled = 0; film_end(); if (s_b.st == B_REST) { char *p = s_say; int k = lie_at(s_b.x, s_b.y), d = (int)(hypotf(s_b.x - s_x, s_b.y - s_y) + .5f); if (s_s.club != PUTTER) { p = add(p, k == TEE ? "ROUGH" : GNAME[k]); p = add(p, "  "); p = num(p, d); add(p, "Y"); s_sayc = k == GREEN || k == FAIR ? GOLD : WHITE; s_sayt = 1.2f; } } }
}
static uint8_t s_spun;
static void turn(float dt) {
    int d = held(MOTE_BTN_RIGHT) - held(MOTE_BTN_LEFT); if (s_reverse == 1) d = -d; if (d) { float st = s_view.v == V_NEAR || (s_look_on && s_homev == V_NEAR) ? .0087f : .0131f; int go = hit(MOTE_BTN_LEFT) || hit(MOTE_BTN_RIGHT); s_turn += dt; if (go) { s_turn = 0; s_s.aim += d * st; } else if (s_turn > .22f) s_s.aim += d * dt * (s_turn < 1 ? .35f : 1.1f); if (go || s_turn > .22f) preview(); }
}
static SMALL void aim(float dt) {
    if (hit(MOTE_BTN_RB)) { pg_open(PG_CARDS); return; } if (hit(MOTE_BTN_MENU)) { s_state = ST_PAUSE; s_back = ST_AIM; s_sel = 0; sfx(S_TICK, 1); return; }
    if (s_mapped) { if (hit(MOTE_BTN_B) || hit(MOTE_BTN_A) || hit(MOTE_BTN_LB)) { s_mapped = 0; s_view.v = s_wasnear ? V_NEAR : V_MAIN; sfx(S_TICK, 1); } return; }
    if (held(MOTE_BTN_LB)) {      /* a look at the target. Left and right move it, up and down look further along the line */
        if (!s_look_on) { s_look_on = 1; s_homev = s_view.v; s_lookd = s_view.v == V_NEAR || s_ldist < 1 ? s_pdist : s_ldist; } const float was = s_ldist; turn(dt); if (s_homev == V_MAIN && s_ldist > 1 && was > 1) s_lookd += s_ldist - was;
        s_lookd = CL(s_lookd + (held(MOTE_BTN_UP) - held(MOTE_BTN_DOWN)) * (s_zl > 0 ? 60 : 150) * dt, 0, 650); { const int z = hit(MOTE_BTN_A) - hit(MOTE_BTN_B), to = (int)CL(s_zl + z, -1, 1), was = s_view.v; if (to != s_zl) { s_zl = to; sfx(S_TICK, 1); } const float x = s_x + sinf(s_s.aim) * s_lookd, y = s_y - cosf(s_s.aim) * s_lookd; if (s_zl < 0) { view_whole(0); return; } s_view.v = V_MAIN; view_goal(x, y); if (s_view.v != was) view_snap(); } return; }
    if (s_look_on) { s_look_on = 0; if (s_view.v != s_homev) { s_view.v = s_homev; if (s_view.v == V_NEAR || s_z) view_goal((s_x + s_pinx) / 2, (s_y + s_piny) / 2); else view_goal(s_x + sinf(s_s.aim) * 34, s_y - cosf(s_s.aim) * 34); view_snap(); } } if (hit(MOTE_BTN_B)) { s_wasnear = s_view.v == V_NEAR; s_mapped = 1; view_whole(0); sfx(S_TICK, 1); return; }
    turn(dt);
    int c = again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP); if (c) { if (s_s.club == PUTTER && s_lie == GREEN) { int k = s_s.putt - c; if (k >= 0 && k < 5) s_s.putt = k; } else if (s_s.club == s_low && s_s.putt + c >= 0 && s_s.putt + c < 5 && chip_ok(s_s.putt + c)) s_s.putt += c; else if (s_s.club == s_low && c > 0 && s_s.putt + 1 < 5 && chip_ok(s_s.putt + 2 < 5 ? s_s.putt + 2 : 4)) s_s.putt += s_s.putt + 2 < 5 ? 2 : 1; else { const int k = club_step(s_s.club, c); if (club_ok(k)) use_club(k); } preview(); sfx(S_TICK, 1); }
    if (s_view.v == V_NEAR || s_z) view_goal((s_x + s_pinx) / 2, (s_y + s_piny) / 2); else view_goal(s_x + sinf(s_s.aim) * 34, s_y - cosf(s_s.aim) * 34);
    if (hit(MOTE_BTN_A) && s_t > .15f) { s_state = ST_SWING; s_spun = 0; s_bar = 0; s_phase = 0; s_t = 0; s_power = 0; sfx(S_TICK, .6f); }
}
#define FULLSPIN 1.0f
static void unspin(void) { if (s_s.sx || s_s.sy) { s_s.sx = s_s.sy = 0; preview(); } }
static SMALL void swing(float dt) {      /* a press counts where the marker was drawn when it was pressed */
    const int putt = s_s.club == PUTTER; if (hit(MOTE_BTN_B) && s_phase < 2) { s_state = ST_AIM; s_golf = 0; unspin(); return; }
    /* holding a direction shapes the shot: right curves it right, left left, down stops it, up lets it run. The longer the more: all of it takes FULLSPIN seconds. A direction still held from aiming does not count until it has been let go */
    if (!putt) { static const uint8_t B[4] = { MOTE_BTN_LEFT, MOTE_BTN_RIGHT, MOTE_BTN_DOWN, MOTE_BTN_UP }; float d[4]; for (int i = 0; i < 4; i++) { if (!held(B[i])) s_spun |= 1 << i; d[i] = held(B[i]) && s_spun >> i & 1 ? 2 * dt / FULLSPIN : 0; } const float x = CL(s_s.sx + d[0] - d[1], -2, 2), y = CL(s_s.sy + d[3] - d[2], -2, 2); const int new = floorf(x * 5) != floorf(s_s.sx * 5) || floorf(y * 5) != floorf(s_s.sy * 5); s_s.sx = x; s_s.sy = y; if (new) preview(); }
    if (s_phase < 2) {
        if (hit(MOTE_BTN_A) && s_t > .05f) { s_power = s_bar < .02f ? .02f : s_bar; if (putt) { s_s.power = s_power; s_s.err = 0; s_golf = 4; fire(); return; } s_phase = 2; sfx(S_SET, 1); s_t = 0; return; }
        s_bar += (s_phase ? -1 : 1) * dt * (putt ? PUTTUP : UPSPEED) * s_calm; if (s_bar >= OVER) { s_bar = OVER - (s_bar - OVER); s_phase = 1; } if (s_bar <= 0) { s_state = ST_AIM; s_t = 0; s_golf = 0; unspin(); return; } s_golf = CL(s_bar * 3.2f, 0, 3);
    } else {
        int press = hit(MOTE_BTN_A) && s_t > .04f; if (!press) { const float was = s_bar / down_speed(s_power) / s_calm; if (was > .2f && was - dt <= .2f && !putt) sfx(S_SWISH, .25f + .75f * s_power); s_bar -= dt * down_speed(s_power) * s_calm; s_golf = CL(s_bar * 3.2f, 0, 3); } if (press || s_bar <= MISSED) { if (s_bar < MISSED) s_bar = MISSED; s_e = s_bar; swing_result(s_power, s_bar, &s_s.power, &s_s.err); s_s.power *= chip_k(); float a = fabsf(s_s.err); s_golf = 4;
            say(s_bar <= MISSED ? "MISSED THE MARK" : a == 0 ? (s_power > 1.005f ? "HUGE!" : "PERFECT") : a < 2.5f ? (s_e > 0 ? "A TOUCH RIGHT" : "A TOUCH LEFT") : s_e > 0 ? "EARLY: RIGHT" : "LATE: LEFT", a == 0 ? GOLD : a < 2.5f ? WHITE : RGB(255, 150, 110), 1.1f); fire(); }
    }
}
#include "screens.inc"
#ifdef MOTE_HOST
#include "sim.inc"
#include "robot.inc"
#endif
static SMALL void g_init(void) { take_row(12);
    if (mote->load(0, &s_sv, sizeof s_sv) < (int)((char *)s_sv.best2 - (char *)&s_sv) || s_sv.magic != MAGIC) { memset(&s_sv, 0, sizeof s_sv); s_sv.look = s_look; } if (s_sv.course == 5) s_sv.on = 0; if (s_sv.course >= NCOURSE || s_sv.course == 5) s_sv.course = 0; if (s_sv.golfer >= NGOLFER) s_sv.golfer = 0; if (s_sv.pick >= NGOLFER) s_sv.pick = 0; s_golfer = s_sv.pick; set_bag(my_bag()); if (s_sv.course == 2 && s_sv.hole >= 30) s_sv.hole = (uint8_t)(NHOLE + (s_sv.hole - 12) % 18);      /* made-up holes come after the real ones, and move when a course is added */ if (s_sv.hole >= HOLES || course_of(s_sv.hole) != s_sv.course) s_sv.on = s_sv.hole = 0; s_look = 5; s_set = s_sv.shots == OLDSET;
    s_map = mote->alloc(MAXROWS * 8 * 256); s_close = mote->alloc(CLOSE * CLOSE); s_tree = mote->alloc(MAXTREE * sizeof(Tree)); s_strip = mote->alloc(4 * 800); s_prof = mote->alloc(96 * (PROF + 1)); memset(s_prof, 0, 96 * (PROF + 1)); s_work = mote->alloc(SROWS * 256 * 3); paint_start();
#ifdef MOTE_HOST
    if (getenv("FW_SKY")) s_sv.light = (uint8_t)atoi(getenv("FW_SKY"));      /* 1 to 5: the light every hole is played in */
    if (getenv("FW_STYLE")) { s_fixed = 1; s_style = atoi(getenv("FW_STYLE")); if (getenv("FW_LIGHT")) s_light = atoi(getenv("FW_LIGHT")); }
    if (getenv("FW_TREES")) trees_dump();
    if (getenv("FW_LOOK")) s_look = atoi(getenv("FW_LOOK")); if (getenv("FW_ROUNDS") || getenv("FW_CHECK") || getenv("FW_VALUES")) sim_main();
#endif
#ifdef MOTE_HOST
    if (getenv("FW_KNOB")) for (int i = 0; i < NKNOB && getenv("FW_KNOB")[i]; i++) s_knob[i] = (uint8_t)(getenv("FW_KNOB")[i] - (i || getenv("FW_KNOB")[i] < 65 ? 48 : 55)); gen_course(getenv("FW_GEN") ? atoi(getenv("FW_GEN")) : 1);
#else
    gen_course(1);
#endif
    shades(); letters(); ring_start(); if (mote->load(2, &C, sizeof C) < (int)((char *)&C.g - (char *)&C) || C.magic != CMAGIC) memset(&C, 0, sizeof C); if (C.vers == 1 && C.game[0] == RU_MATCH) C.game[0] = RU_STROKE; stop_renew(); C.vers = 3;      /* 0.23 had put match play there by itself */ cup_renew(&C.e[L_CAREER]); cup_renew(&C.e[L_CUP]); if (mote->load(1, &R, sizeof R) != (int)sizeof R || R.magic != RMAGIC) memset(&R, 0, sizeof R); if (s_sv.on && s_sv.hole < 12) s_sv.on = 0; if (!s_sv.course) s_sv.course = 1; aw_load(); st_load(); fv_load(); front_load();
#ifdef MOTE_HOST
    if (getenv("FW_DUMP")) { const int from = atoi(getenv("FW_DUMP")) < 13 ? 12 : atoi(getenv("FW_DUMP")) - 1; static uint16_t fb[128 * 128]; for (int n = getenv("FW_GEN") ? NHOLE : from; n < (getenv("FW_GEN") ? HOLES : NHOLE); n++) { load_hole(n); static uint16_t all[256 * MAXROWS * 8]; s_view.v = V_MAIN; s_seen[0].x = s_seen[1].x = -999; for (int y = 0; y < H->rows * 8; y += 128) for (int x = 0; x < 256; x += 128) { s_view.ix = x; s_view.iy = y; course(fb, 0, 128); for (int j = 0; j < 128 && y + j < H->rows * 8; j++) memcpy(all + (y + j) * 256 + x, fb + j * 128, 256); } char f[64]; if (getenv("FW_CLOSE")) {      /* and as the close view paints it, three dots a yard */
            static uint16_t big_[768 * MAXROWS * 24]; const int hh = H->rows * 24; s_lk = 3; s_lkok = 0; for (int y = 0; y < hh; y += 128) for (int x = 0; x < 768; x += 128) { s_view.ix = x; s_view.iy = y; lk_step(1); course(fb, 0, 128); for (int j = 0; j < 128 && y + j < hh; j++) memcpy(big_ + (y + j) * 768 + x, fb + j * 128, 256); } s_lk = 0; s_lkok = 0; s_nearis = 0; snprintf(f, sizeof f, "close%d.raw", n + 1); FILE *q = fopen(f, "wb"); fwrite(big_, 1536, hh, q); fclose(q); }
        snprintf(f, sizeof f, "hole%d.raw", n + 1); FILE *o = fopen(f, "wb"); fwrite(all, 512, H->rows * 8, o); fclose(o); snprintf(f, sizeof f, "kind%d.raw", n + 1); o = fopen(f, "wb"); for (int i = 0; i < H->rows * 8 * 256; i++) fputc(kind_at(i % 256 + .5f, i / 256 + .5f), o); fclose(o); snprintf(f, sizeof f, "info%d.txt", n + 1); o = fopen(f, "w"); fprintf(o, "%d %d %d %d %d %d", H->par, H->tee[0], H->tee[1], H->pin[0][0], H->pin[0][1], H->nroute); for (int i = 0; i < H->nroute; i++) fprintf(o, " %d %d", H->route[i][0], H->route[i][1]); fprintf(o, "\n%d %d %d %d %s;%s;%s\n", H->fwd[0], H->fwd[1], H->pin[1][0], H->pin[1][1], H->name, n >= NHOLE ? GC.name : "", n >= NHOLE ? GC.land->name : ""); for (int j = 0; j < H->rows; j++) for (int i = 0; i < 32; i++) fprintf(o, "%.2f ", height(i * 8 + 4, j * 8 + 4, 0, 0)); fprintf(o, "\n"); for (int i = 0; i < H->nreal; i++) fprintf(o, "%d %d %d ", H->real[i].x, H->real[i].y, H->real[i].kind); fclose(o); } exit(0); }      /* every hole as one picture, a dot a yard */
    if (getenv("FW_RUNS")) { load_all(); run_sums(atoi(getenv("FW_RUNS"))); }
    if (getenv("FW_TOUR")) { load_all(); tour_new(); if (getenv("FW_FOE")) foe_scores(); }
    if (getenv("FW_COMP")) { load_all(); comp_test(getenv("FW_COMP")); }
    if (getenv("FW_HOLE")) { if (getenv("FW_LIGHT")) s_sv.light = (uint8_t)(atoi(getenv("FW_LIGHT")) + 1); if (getenv("FW_GOLFER")) s_sv.pick = s_sv.golfer = s_golfer = atoi(getenv("FW_GOLFER")); s_prac = getenv("FW_ROUND") == 0; s_sv.on = 1; s_sv.seed = getenv("FW_SEED") ? atoi(getenv("FW_SEED")) : 1; s_sv.course = (uint8_t)course_of(atoi(getenv("FW_HOLE")) - 1); s_sv.made = (uint16_t)GC.seed; memcpy(s_sv.knob, GC.knob, NKNOB); s_sv.fwd = getenv("FW_FWD") != 0; start_hole(atoi(getenv("FW_HOLE")) - 1); load_all(); if (getenv("FW_AT")) { int x, y; sscanf(getenv("FW_AT"), "%d,%d", &x, &y); s_x = x; s_y = y; s_tee = 0; s_sv.st = 1; next_shot(); view_snap(); } if (getenv("FW_CARD")) { const int n = atoi(getenv("FW_CARD")); s_prac = 0; for (int i = 0; i < n; i++) { const int g = CRS->first + i; *card_at(g) = (int8_t)(hole_par(g) + "0120111021101211101"[i] - '1' + (i == 7) * (n > 17 ? 6 : 0)); s_sv.hole = (uint8_t)g; } s_state = ST_CARD; s_back = ST_PAUSE; s_cardlast = n > 17; } if (getenv("FW_MAP")) { next_shot(); s_mapped = 1; view_whole(0); } }
#endif
}
static int lk_all(void) {      /* on the desk the look is painted at once when the clock is a made-up one, so that pictures come out the same */
#ifdef MOTE_HOST
    return getenv("MOTE_DT_MS") && !getenv("FW_LOAD");
#else
    return 0;
#endif
}
/* a tune in the menus; from the moment a hole is being laid out, the birds and the sea of that kind of course (the place of each STYLE, in tools/ambience/calls.py). A page opened from the pause menu is still on the course; the MUSIC line of that menu lets the tune be heard */
static void what_sounds(void) { static uint8_t on, paused; if (s_state == ST_LOAD) { on = s_nexth != MAPHOLE; paused = 0; } else if (s_state == ST_TITLE || s_state == ST_TMAP) on = paused = 0; else if (s_state == ST_PAUSE) paused = 1; else if (!PAGE(s_state)) paused = 0; music_want = (int8_t)(on && (paused || !PAGE(s_state)) && !(s_state == ST_PAUSE && s_sel == P_MUSIC) ? MU_PLACE + (s_style < HOTSTYLE ? s_style : 4) : 0); }
static SMALL void g_update(float dt) {
    static int first = 1; if (first) { first = 0; if (mote->set_fps_limit) mote->set_fps_limit(60); } if (dt > .1f) dt = .1f; s_time += dt; s_t += dt; what_sounds(); s_was = s_now; s_now = 0; const MoteInput *in = mote->input(); for (int b = 0; b < 9; b++) if (mote_pressed(in, b)) s_now |= 1 << b;
#ifdef MOTE_HOST
    if (getenv("FW_PLAY")) robot(dt); if (getenv("FW_MASH")) { static int keep, n; if (n-- <= 0) { n = (int)(dice() * 9); keep = dice() < .4f ? 0 : 1 << (int)(dice() * 9); if (dice() < .5f) keep = 1 << MOTE_BTN_A; } s_now = keep; if (atoi(getenv("FW_MASH")) == 2) { if (s_state == ST_INTRO || s_state == ST_AIM) front(); static int pg; if (s_state == ST_TITLE && ++pg % 40 == 0) { s_sel = pg / 40 % 3; s_now = 1 << MOTE_BTN_A; s_was = 0; } } }
#endif
    for (int b = 0; b < 4; b++) s_rep[b] = held(b) ? s_rep[b] + dt : 0; if (s_sayt > 0) s_sayt -= dt; if (aw_step(dt)) { s_t -= dt; if (s_sayt > 0) s_sayt += dt; water_step(s_time); return; } if (AWCALL && aw_pending()) s_was = s_now;      /* no going on before they have been seen */
    for (int i = 0; i < 64; i++) if (s_bits[i].t > 0) { s_bits[i].t -= dt; s_bits[i].x += s_bits[i].vx * dt; s_bits[i].y += s_bits[i].vy * dt; s_bits[i].z += s_bits[i].vz * dt; s_bits[i].vz -= 20 * dt; }
    water_step(s_time); if (s_ld.on) { load_some(); if (s_state == ST_LOAD) return; } if (s_state == ST_AIM) aim(dt); else if (s_state == ST_SWING) swing(dt); else if (s_state == ST_FLY) fly(dt); else if (s_state == ST_AFTER) { if (s_t > (s_b.st == B_REST ? s_s.club == PUTTER ? .35f : 1.0f : 1.2f) || (s_t > .2f && hit(MOTE_BTN_A))) after_shot(); } else menus(dt);
    if (s_view.v == V_WHOLE) return; if (PAGE(s_state)) return; if (s_shake > 0) s_shake -= dt; float k = 1 - expf(-dt * (s_look_on ? 9 : s_state == ST_FLY ? 7 : 5)); s_view.x += (s_vx - s_view.x) * k; s_view.y += (s_vy - s_view.y) * k; s_view.ix = (int)(s_view.x + .5f); s_view.iy = (int)(s_view.y + .5f);
    if (!s_onmap) lk_step(lk_all());
    s_gust = .5f + s_wind.n * .13f; { int moving = s_state == ST_FLY || s_state == ST_AFTER; proj(s_x, s_y, &s_seen[0].x, &s_seen[0].y); proj(moving ? s_b.x : s_x, moving ? s_b.y : s_y, &s_seen[1].x, &s_seen[1].y); }
}
static void g_band(uint16_t *fb, int y0, int y1) {
    if (s_onmap) { map_band(fb, y0, y1); return; } if (!s_ld.lies || s_ld.on) { for (int i = y0 * 128; i < y1 * 128; i++) fb[i] = RGB(14, 34, 30); return; }
    course(fb, y0, y1); if (s_view.v == V_WHOLE) return; const int end = (s_view.v == V_NEAR ? CLOSE : H->rows * 8 * (lk() ? lk() : 1)) - s_view.iy;      /* below the map: plain dark, sliding out of sight with the panel */
    for (int y = end < y0 ? y0 : end; y < y1; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = RGB(14, 34, 30);
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = g_band, .overlay = g_overlay };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Fairway", "austinio7116");
MOTE_GAME_VERSION("0.33.5");
