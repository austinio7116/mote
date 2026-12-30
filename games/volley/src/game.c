/* Volley (working title): tennis. play.inc: ball and strokes; foe.inc: the opponent; world.inc: the people of the tour; draw.inc: the picture; rogue.h, rogue.inc, roguedraw.inc: the roguelike; tour.inc: tournaments, career, numbers; front.inc: the pages; bot.inc: test players (desk only). */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
static int s_log, s_frames, s_auto;
#define LOGF(...) do { if (s_log) fprintf(stderr, __VA_ARGS__); } while (0)
static int env(const char *k, int d) { const char *e = getenv(k); return e ? atoi(e) : d; }
#else
#define LOGF(...) ((void)0)
#endif
#define DWN 6.3f           /* half the net */
enum { PAGES, READY, PLAY, POINT, BREAK, RESULT };
enum { FRIENDLY, SINGLE, CAREER, PRACTICE, ROGUE };
/* the match that is on, all that must be kept to go on with it later */
static struct { uint32_t magic; uint8_t on, kind, foe, venue, light, target, best, level; uint8_t pts[2], gm[2], sg[3][2], sets[2], set, tie, server, second; } M;
#define s_server M.server
#define s_second M.second
static int s_state, s_winner, s_sel, s_pause, s_moved, s_matchwon, s_ace, s_over, s_kmh; static int s_dropw; static float s_run_[2]; static float s_boxx = -1, s_toss, s_time, s_when, s_t; static char s_call[24], s_line[40];
static int s_warm, s_warmbest;      /* practice: strokes in a row */
#include "face.inc"
#include "kit.inc"
#include "rogue.h"
#include "play.inc"
#include "world.inc"
#include "foe.inc"
#include "mind.inc"
#include "sounds.inc"
static int s_row, s_tab, s_flown, s_flowpage;
static void awards_point(int win, int why), awards_match(int won), flow_add(int win), party_over(void); static int kind_at(int r, int c);
#include "draw.inc"
#include "tour.inc"
static int s_calls; static float s_hold;
static void ready(void); static void call_(const char *s); static void party_over(void) { if (s_party >= 0) { s_party = -1; s_when = s_time; s_t = 0; } }
static void match_new(int kind, int foe, int venue_, int light, int target, int best, int level);
#include "rogue.inc"
#ifdef MOTE_HOST
#include "bot.inc"
#endif
static void on_event(int ev, int who) {
    float loud = who ? .6f : 1;
    if (ev == EV_HIT) {
        if (g_[who].contact > .8f && !b.serve) { s_spark.x = b.x; s_spark.y = b.y; s_spark.z = b.z; s_spark.t = .22f; s_spark.n = g_[who].contact > .95f ? 8 : 5; s_spark.c = SHOTC[b.shot]; } if (who == 0 && g_[0].contact > .95f) s_hold = .045f;      /* a perfect one: the world stops for an instant */
        s_overhead[who] = !b.serve && g_[who].pose == K_OVER; sfx_hit(b.shot == FLAT ? 1 : b.shot == SPIN ? 2 : b.shot == SLICE ? 3 : 4, sqrtf(b.vx * b.vx + b.vz * b.vz), g_[who].contact, s_overhead[who] || (b.serve && b.shot == FLAT), who); if (g_[who].slip > 0 && s_surf == CLAY) sfxp(S_SKID, loud, srnd() * 3 - 1.5f); if (g_[who].contact > .95f) T_[who].pure++; memset(s_trail, 0, sizeof s_trail); s_chosen = 0;
        if (b.serve) { s_kmh = (int)(fabsf(b.vz) * 7.4f); if (s_kmh > T_[who].fast) T_[who].fast = (uint16_t)s_kmh; }
        if (who == 0) s_dropw = b.shot == SLICE && !b.serve && g_[0].taz < -.3f; if (who == 0) { s_react = s_h.react * (.85f + .3f * mote_frand()) * (b.serve ? .62f : 1); s_plan = 0; s_wantx = s_deep = 0; if (s_rogue) rogue_react(); if (g_[0].contact > .95f) mote->rumble(.35f, 40); } else { s_wantx = s_deep = 0; LOGF("TIME %.2f\n", meet(&b, 0, g_[0].z).t); if (!b.serve) { s_warm += M.kind == PRACTICE; } }
        if (s_rogue == 2 && !who) s_gun = (int)(sqrtf(b.vx * b.vx + b.vz * b.vz) * 5.2f); mind_hit(who); LOGF("HIT %d shot%d q%.2f v%.1f rally%d\n", who, b.shot, g_[who].contact, fabsf(b.vz), s_rally);
    } else if (ev == EV_BOUNCE) { if (b.bounces < 4) { sfx_ground(s_surf, (b.bounces > 1 ? .45f : 1) * (b.z > 0 ? .7f : 1)); if (b.bounces == 1) { puff(b.x, b.z, s_surf == CLAY ? 6 : s_surf == GRASS ? 3 : 0, 1.3f, dust_colour()); mark(b.x, b.z); if (s_rogue == 2 && b.by == 0 && s_state == PLAY) target_ball(); else if (s_rogue) rogue_bounce(); } } }
    else if (ev == EV_NET) sfx(S_NET, 1);
}
static void toss_ball(int w) { s_toss = .0001f; b.live = 0; b.by = w; b.x = g_[w].x + (w ? -.25f : .25f) * (g_[w].left ? -1 : 1); b.z = g_[w].z + FWD[w] * .3f; b.y = 1.3f; b.vx = b.vz = b.ax = 0; b.vy = 5.6f; b.g = GRAV; b.bounces = 0; b.serve = 1; b.shot = 0; sfx(S_TOSS, 1); }
static void serve_hit(int w, int shot, float ax) {
    float e = fabsf(s_toss - .60f), q = e <= .06f ? 1 : e <= .13f ? .82f : e <= .21f ? .6f : .15f; g_[w].lastq = q >= 1 ? 3 : q > .8f ? 2 : q > .5f ? 1 : 0; b.y = cl(b.y, 2.2f, 2.8f); if (!s_second) T_[w].first++; T_[w].serves += !s_second; s_state = PLAY; s_toss = 0; strike(w, shot, ax, 0, q, 1); }
static void call_(const char *s) { strcpy(s_call, s); }
static void pages_sound(void) { sfx(S_MENU, 1); }
static int in_place(int w) { const float x = w == s_server ? -s_boxx * 1.3f : s_boxx * 2.9f + (w == 1 && s_plays ? s_lean : 0), z = w == s_server ? HL + .4f : HL + 1.2f; if (w == 0 && (s_moved & 1)) return 1; return fabsf(g_[w].x - x) + fabsf(g_[w].z + FWD[w] * z) < .25f; }      /* nobody serves before both are ready */
static int match_final(void) { if (M.kind != SINGLE && M.kind != CAREER) return 0; const Event *e = &Q.e[M.kind == CAREER]; return e->round == rounds_(e->n) - 1; }
static int need_(void) { return M.tie ? 7 : 4; }
static int wins_game(int w) { return M.pts[w] + 1 >= need_() && M.pts[w] + 1 - M.pts[1 - w] >= 2; }
static int wins_set(int w) { return wins_game(w) && (M.tie || (M.gm[w] + 1 >= M.target && M.gm[w] + 1 - M.gm[1 - w] >= 2)); }
static int wins_match(int w) { return wins_set(w) && M.sets[w] + 1 >= M.best; }
static void score_call(void) {      /* what the umpire says before the point */
    const int a = M.pts[s_server], z = M.pts[1 - s_server]; s_call[0] = s_line[0] = 0; if (M.kind == PRACTICE) return; if (s_second) { call_(s_second > 1 ? "THIRD SERVE" : "SECOND SERVE"); return; } if (M.kind == ROGUE) { if (s_rogue == 1 && R.fh == 1) strcpy(s_line, "THEIR LAST HEART"); if (s_rogue == 1 && R.hearts == 1) strcpy(s_line, "YOUR LAST HEART"); return; } static const char *const W[4] = { "LOVE", "15", "30", "40" }; char *p = s_call;
    if (M.tie) { if (a + z) { p = num(p, a); p = add(p, " - "); num(p, z); } else call_("TIE-BREAK"); } else if (a >= 3 && z >= 3) { if (a == z) call_("DEUCE"); else { p = add(p, "ADVANTAGE "); add(p, last_of((a > z) == (s_server == 0) ? ME : M.foe)); } } else if (a + z) { p = add(p, W[a]); add(p, a == z ? " ALL" : " - "); if (a != z) add(s_call + strlen(s_call), W[z]); }
    for (int w = 0; w < 2; w++) if (wins_match(w)) strcpy(s_line, "MATCH POINT"); else if (wins_set(w)) strcpy(s_line, "SET POINT"); else if (wins_game(w) && w != s_server && !M.tie) strcpy(s_line, "BREAK POINT"); }
static void ready(void) {                                                       /* both walk to their places; the next point */
    int n = M.pts[0] + M.pts[1], even = !(n & 1); s_state = READY; s_when = s_time; s_boxx = (s_server == 0) == even ? -1 : 1; b.live = 0; b.serve = 0; s_toss = 0; s_rally = 0; s_heat = 0; s_react = 0; s_chosen = 0; s_moved = 0; s_net = 0; s_wantx = s_server == 0 ? s_boxx * 2.9f : 0; g_[0].arm = g_[1].arm = 0; g_[0].swing = g_[1].swing = 9; score_call(); if (s_line[0] == 'B' && !s_second) T_[1 - s_server].bpof++; s_warm = 0; s_lean = s_deep = 0; s_drib = 0; s_dropw = 0; if (s_rogue) rogue_ready(); if (s_line[0] == 'Y' && s_line[5] == 'L') sfx(S_LAST, 1); if (s_study && s_server == 0) see(1); }
static void point_over(int win, int why) {
    if (why != WHY_FAULT) mind_point(win, why); else s_have = 0;
    s_state = POINT; s_when = s_time; s_calls++; s_ace = 0; s_big = 0; for (int w = 0; w < 2; w++) s_habit[w] = (int)(srnd() * 4); s_line[0] = 0; LOGF("AT %.1f ", s_time); LOGF("POINT %d why%d rally%d by%d\n", win, why, s_rally, b.by);
    if (M.kind == PRACTICE) { if (s_warm > s_warmbest) s_warmbest = s_warm; s_winner = win; call_(why == WHY_OUT ? "OUT" : why == WHY_NET ? "NET" : why == WHY_FAULT ? "FAULT" : "MISSED"); ohh(why == WHY_OUT || why == WHY_FAULT ? .55f : .4f); return; }
    if (s_rogue == 2) { s_winner = why == WHY_FAULT ? -1 : 1; call_(why == WHY_OUT ? "OUT" : why == WHY_NET ? "NET" : why == WHY_FAULT ? "AGAIN" : "MISSED"); ohh(why == WHY_OUT || why == WHY_FAULT ? .55f : .4f); return; }
    if (why == WHY_FAULT) { if (!s_second || (win == 1 && s_second == 1 && rg(I_CAN))) { if (!s_second) T_[1 - win].first--; s_winner = -1; call_("FAULT"); ohh(.4f); return; } call_("DOUBLE FAULT"); T_[1 - win].df++; }
    else { call_(why == WHY_OUT ? "OUT" : why == WHY_NET ? "NET" : why == WHY_ACE ? "ACE!" : win == 0 ? "YOUR POINT" : ""); if (why == WHY_WIN && win) { char *p = add(s_call, "POINT "); add(p, last_of(M.foe)); } }
    s_winner = win; T_[win].points++; T_[0].played++; if (why == WHY_ACE) { T_[win].aces++; s_ace = 1; char *p = num(s_line, s_kmh); add(p, " KM/H"); } if (why == WHY_WIN) T_[win].winners++; if (why == WHY_OUT || why == WHY_NET) T_[1 - win].errors++; if (s_rally > T_[0].longest) T_[0].longest = (uint16_t)s_rally; if (M.kind != ROGUE && wins_game(win) && win != s_server && !M.tie) T_[win].bp++;
    s_big = M.kind != ROGUE && wins_game(win) ? wins_match(win) && match_final() ? 2 : 1 : s_rally >= 14; s_cheer = s_ace ? 1 : cl(.35f + s_rally * .07f, .4f, 1.3f); if (s_rally > 11) { char *p = add(s_line, "RALLY OF "); num(p, s_rally); } if (s_rogue) { rogue_point(win, why); if (R.fh <= s_dmg && !win) s_big = kind_at(R.row, R.col) == N_BOSS && R.world == 3 ? 2 : 1; }
    if (why == WHY_OUT || why == WHY_FAULT || (why == WHY_NET && s_rally > 3)) ohh(cl(.6f + s_rally * .05f, .6f, 1.2f)); applaud(M.kind == ROGUE && R.world == 0 ? s_cheer * .7f : s_cheer * (win ? .85f : 1.05f)); awards_point(win, why); flow_add(win); }
static void next(void) {                                                        /* after the call: count it */
    if (M.kind == PRACTICE) { s_second = 0; ready(); return; } if (s_winner < 0) { s_second = s_rogue == 2 ? 0 : s_second + 1; ready(); return; } s_second = 0; if (M.kind == ROGUE) { rogue_next(); return; } const int w = s_winner, g = wins_game(w), st = wins_set(w), mt = wins_match(w); M.pts[w]++;
    if (g) {
        M.gm[w]++; M.pts[0] = M.pts[1] = 0; LOGF("GAME %d  %d-%d\n", w, M.gm[0], M.gm[1]); if (M.tie) s_server ^= 1; s_server ^= 1; if (M.tie && st) s_server = (uint8_t)((M.gm[0] + M.gm[1] + s_first) & 1); M.tie = !st && M.gm[0] == M.target && M.gm[1] == M.target; T_[w].games++;
        if (st) { M.sg[M.set][0] = M.gm[0]; M.sg[M.set][1] = M.gm[1]; M.sets[w]++; T_[w].sets++; if (!mt) { M.set++; M.gm[0] = M.gm[1] = 0; } } s_over = mt ? 2 : st; s_state = mt ? RESULT : BREAK; s_when = s_time; s_t = 0; s_cheer = mt ? 2 : 1; if (mt || st || !w) sfx(mt ? w ? S_BEATEN : S_WON : st ? S_SET : S_GAME, 1); else ohh(.5f); if (mt || st) applaud(mt ? 1.6f : 1.1f); s_party = 0; b.live = 0; if (mt) { s_matchwon = w == 0; LOGF("MATCH %d\n", w); match_done(s_matchwon); } else match_keep(); return; }
    if (M.tie && ((M.pts[0] + M.pts[1]) & 1)) s_server ^= 1; ready(); }
static const float LEVELS[4] = { .06f, .20f, .45f, .80f };
static void suit_up(void) { s_hero = M.kind == ROGUE && R.who ? R.who : 0; venue(M.venue, M.light); g_[0].gift = GIFT[Y.style]; g_[0].left = Y.left; const int k = kit_of(ME, -1); dress(0, ME, k); g_[1].gift = GIFT[style_of(M.foe)]; g_[1].left = left_of(M.foe); dress(1, M.foe, kit_of(M.foe, k)); s_coach = M.kind == PRACTICE; foe_is(s_coach ? .55f : M.kind == FRIENDLY ? cl(LEVELS[M.level] + skill_on(M.foe, s_surf) * .13f, 0, 1) : skill_on(M.foe, s_surf), style_of(M.foe)); if (s_coach) s_h.miss = .035f; s_rogue = s_cond = s_twins = s_study = s_plays = 0; s_sweet = 1; s_quirk = M.foe < ME && !s_coach ? quirk_of(M.foe) : 0; if (M.kind == ROGUE) rogue_suit(); else s_party = -1; { const int d = s_cond && s_rogue ? s_cond : 0; if (d != s_tint) { s_tint = d; lights(); } } }
static void to_court(void) { suit_up(); s_party = -1; s_flown = 0; s_dropw = 0; memset(s_run_, 0, sizeof s_run_); for (int w = 0; w < 2; w++) { Guy *p = &g_[w]; p->x = w ? -1 : 1; p->z = w ? 12 : -12; p->vx = p->vz = 0; p->side = 1; p->swing = 9; p->arm = 0; p->stride = 0; } s_page = PG_COURT; s_pause = 0; memset(s_dust, 0, sizeof s_dust); s_time = 0; ready(); s_when = s_rogue ? 3.2f : 2.4f; }
static void match_new(int kind, int foe, int venue_, int light, int target, int best, int level) { memset(&M, 0, sizeof M); M.magic = MMAGIC; M.on = 1; M.kind = (uint8_t)kind; M.foe = (uint8_t)foe; M.venue = (uint8_t)venue_; M.light = (uint8_t)light; M.target = (uint8_t)target; M.best = (uint8_t)best; M.level = (uint8_t)level; memset(T_, 0, sizeof T_); s_first = M.server = kind == PRACTICE ? 1 : mote_rand() & 1; to_court(); }
static float s_foott[2]; static void feet(int w) { Guy *p = &g_[w]; const float v = fabsf(p->vx) + fabsf(p->vz) * .7f; const int n = (int)(p->stride * (v > 3.4f ? 1.65f : 1.5f)); static int was[2]; if (n != was[w]) { was[w] = n; if (v > 1.2f && s_foott[w] <= 0) { s_foott[w] = .11f; sfxp(S_STEP, (w ? .4f : .9f) * cl(v / 6, .4f, 1.1f), (n & 1) * 2 - 1 + srnd()); } } if (s_foott[w] > 0) s_foott[w] -= STEP; }
static void walk_back(void) {      /* after a point both turn round and walk to where the next one starts */
    const float t = s_time - s_when; if (t < .55f || s_winner < 0) return; for (int w = 0; w < 2; w++) { Pad *d = &pad[w]; Guy *p = &g_[w]; if (!w && (d->mx || d->mz)) continue; if (s_big && t < 1.3f) { d->mx = d->mz = 0; continue; } const float x = p->x > 0 ? 1.6f : -1.6f, dx = x - p->x, dz = -FWD[w] * (HL + .6f) - p->z, n = sqrtf(dx * dx + dz * dz); if (n < .3f) { d->mx = d->mz = 0; continue; } d->mx = dx / n * .36f; d->mz = dz / n * .36f * FWD[w]; } }
static void party(float dt) {      /* the match is over: joy, then the handshake at the net */
    if (s_party < 0) return; s_party += dt; const float t = s_party; for (int w = 0; w < 2; w++) { Guy *p = &g_[w]; p->swing += dt; p->arm = 0; const float x = w ? .62f : -.62f, z = w ? .95f : -.95f, dx = x - p->x, dz = z - p->z, n = sqrtf(dx * dx + dz * dz); const float v = t < (w == s_winner ? s_big > 1 ? 2.2f : 1.5f : .9f) ? 0 : fminf(n * 8, 5.2f); p->vx = n > .03f ? dx / n * v : 0; p->vz = n > .03f ? dz / n * v : 0; p->x += p->vx * dt; p->z += p->vz * dt; p->stride += v * dt; feet(w); } if (t > 5.4f) party_over(); }
static void step(void) {
    s_time += STEP; if (s_rogue) rogue_tick(); Pad *me = &pad[0];
    if (s_state == READY) {
        float t = s_time - s_when; for (int w = 0; w < 2; w++) {                       /* walk to the place */
            Guy *p = &g_[w]; float x = w == s_server ? -s_boxx * 1.3f : s_boxx * 2.9f + (w == 1 && s_plays ? s_lean : 0), z = w == s_server ? HL + .4f : HL + 1.2f, dx = x - p->x, dz = -FWD[w] * z - p->z, n = sqrtf(dx * dx + dz * dz);
            int free_ = w == 0 && t > .3f && n < 3 && (me->mx || me->mz) && !(s_server == 0 && s_toss > 0); p->swing += STEP;
            if (free_) { float lim = s_server == 0 ? 1.1f : 2.6f; float nx = p->x + me->mx * RUN * .7f * STEP, nz = p->z + me->mz * RUN * .7f * STEP; p->vx = me->mx * RUN * .7f; p->vz = s_server == 0 ? 0 : me->mz * RUN * .7f; if (fabsf(nx - x) < lim && (s_server || nx * s_boxx < -.15f)) p->x = nx; else p->vx = 0; if (s_server && fabsf(nz) > 8 && fabsf(nz) < 14) p->z = nz; p->stride += (fabsf(p->vx) + fabsf(p->vz)) * STEP; s_moved |= 1; }
            else if (w == 0 && (s_moved & 1)) p->vx = p->vz = 0;
            else { float v = cl(n * 7, 0, n > 2.5f ? 6.4f : 5.2f); p->vx = n > .02f ? dx / n * v : 0; p->vz = n > .02f ? dz / n * v : 0; p->x += p->vx * STEP; p->z += p->vz * STEP; p->stride += v * STEP; }
        }
        if (s_toss <= 0 && t > .2f && in_place(s_server)) { const float was = s_drib; s_drib += STEP; if (dribbling() && (int)(was * DRIBBLE + .5f) != (int)(s_drib * DRIBBLE + .5f)) sfx_ground(s_surf, s_server ? .28f : .42f); }      /* the ball is bounced before the serve */
        if (s_toss > 0) { s_toss += STEP; fly(&b, STEP); if (s_toss > 1.0f) s_toss = 0; }
        if (s_server == 0) { if (s_toss > 0) { slide_aim(&g_[0], me, 0, STEP); g_[0].taz = 0; } if (me->press) { if (s_toss <= 0) { if (t > .45f && in_place(1) && in_place(0)) { toss_ball(0); g_[0].tax = g_[0].taz = g_[0].padT = 0; g_[0].vx = 0; } } else if (s_toss > .25f) { s_served = me->press; serve_hit(0, me->press, g_[0].tax); } } }
        else { if (s_toss <= 0) { if (t > 1.45f && in_place(1) && in_place(0) && !dribbling() && s_drib > .3f) { toss_ball(1); s_lead = .60f + gauss() * s_h.miss * (s_second || s_coach ? .5f : 1); s_ax = mote_frand() < s_h.push && !s_coach ? (mote_rand() & 1) ? .8f : -.8f : 0; if (s_second) s_ax *= .5f; } } else if (s_rogue == 2 && R.drill == 1) { if (s_toss > .25f) feed_ball(); } else if (s_toss >= s_lead) serve_hit(1, s_second || s_coach ? SPIN : mote_frand() < .3f + .4f * s_h.push + (s_foestyle == SERVER ? .2f : 0) ? FLAT : SPIN, s_ax); if (s_state == PLAY && s_foestyle == NETTER && !s_coach && mote_frand() < .4f) s_net = 1; }
        me->press = 0; return; }
    if (s_state != PLAY && s_state != POINT) return;
    foe_think(); if (s_state == POINT) { pad[1].press = 0; pad[1].mx *= .4f; pad[1].mz *= .4f; walk_back(); } const float v0 = g_[0].vx, v1 = g_[1].vx; guy_step(0); guy_step(1); feet(0); feet(1); if (s_state == PLAY) { static int side[2]; for (int w = 0; w < 2; w++) { const int s = g_[w].vx > 2.4f ? 1 : g_[w].vx < -2.4f ? -1 : 0; if (s && side[w] && s != side[w]) sfxp(s_surf == CLAY ? S_SKID : S_STEP, w ? .4f : .8f, srnd() * 4 - 2); if (s) side[w] = s; } } me->press = 0; ball_step();
    for (int w = 0; w < 2 && s_state == PLAY; w++) s_run_[w] += sqrtf(g_[w].vx * g_[w].vx + g_[w].vz * g_[w].vz) * STEP; for (int w = 0; w < 2; w++) if (g_[w].slip > 0 && (mote_rand() & 3) < (s_surf == CLAY ? 4 : 2)) puff(g_[w].x + (g_[w].slipv > 0 ? .75f : -.75f), g_[w].z, 1, s_surf == CLAY ? 1.5f : .8f, dust_colour());      /* the slide */
    if (s_surf == CLAY) for (int w = 0; w < 2; w++) if (fabsf(w ? v1 : v0) > 3 && g_[w].stiff > 0 && (mote_rand() & 7) == 0) puff(g_[w].x, g_[w].z, 1, .9f, dust_colour());      /* sliding into it */
    if ((s_trailt += STEP) > .022f && b.live) { s_trailt = 0; float *t = s_trail[s_trailn]; t[0] = b.x; t[1] = b.y > 0 ? b.y : .01f; t[2] = b.z; s_trailn = (s_trailn + 1) % 10; }
    if (s_state == POINT && s_time - s_when > (s_winner < 0 ? .95f : s_big || s_ace || s_rally > 11 ? 2.3f : 1.7f)) next(); }
#include "awards.inc"
#include "front.inc"
#ifdef MOTE_HOST
#include "auto.inc"
#endif
static float s_acc;
static void tick(const MoteInput *in, float dt) {
    static const uint8_t KEY[NSHOT] = { 0, MOTE_BTN_A, MOTE_BTN_B, MOTE_BTN_LB, MOTE_BTN_RB }; const uint8_t *j = (const uint8_t *)in->just_pressed; s_t += dt;
    if (s_page != PG_COURT) { s_time += dt; front_menus(in); return; }
    if (s_state == RESULT && s_party >= 0) { s_time += dt; party(dt); if (j[MOTE_BTN_A] && s_party > .5f) party_over(); return; }
    if (s_state == BREAK || s_state == RESULT) { s_time += dt; if (s_state == RESULT && (j[MOTE_BTN_LEFT] || j[MOTE_BTN_RIGHT])) { s_flowpage ^= 1; sfx(S_MENU, .7f); } if ((s_time - s_when > .7f && j[MOTE_BTN_A]) || (s_state == BREAK && s_time - s_when > 3.2f)) { sfx(S_MENU, 1); if (s_state == RESULT) match_leave(); else { s_second = 0; ready(); } } return; }
    if (j[MOTE_BTN_MENU]) { s_pause = !s_pause; s_sel = 0; sfx(S_MENU, 1); return; }
    if (s_pause) { pause_menus(in); return; }
    Pad *p = &pad[0]; p->mx = p->ax = (float)(in->held[MOTE_BTN_RIGHT] - in->held[MOTE_BTN_LEFT]); p->mz = p->az = (float)(in->held[MOTE_BTN_UP] - in->held[MOTE_BTN_DOWN]); p->hold = 0; for (int i = 1; i < NSHOT; i++) { if (in->just_pressed[KEY[i]]) p->press = i; if (in->held[KEY[i]]) p->hold = 1; }
    if (s_spark.t > 0) s_spark.t -= dt; if (s_hold > 0) { s_hold -= dt; return; } if (rg(I_CAM) && coming()) { const Meet m = meet(&b, 0, g_[0].z); const float a = fabsf(m.x - g_[0].x); if (m.t < .6f && m.t > .02f && a > 1.75f && a < 4) dt *= .55f; } s_acc += dt; if (s_acc > .1f) s_acc = .1f; while (s_acc >= STEP) { s_acc -= STEP; step(); } }
static void camera(float dt) {      /* where it wants to look; it glides there */
    float x = 0, y = -72; if (s_page == PG_COURT) { y = 0; if (s_state == PLAY || s_state == READY) x = cl((b.live ? b.x : 0) * 2.4f + g_[0].x * 2.6f, -20, 20); if (s_state == PLAY && b.live && b.y > 2.5f) { const float v = b.z + HL, k = 436 / (40 + .893f * v - .45f * b.y); const float vp = g_[0].z + HL, feet = 101 - 436 / (40 + .893f * vp) * .45f * vp; y = cl(101 - k * (.45f * v + .893f * b.y) - 13, -cl(121 - feet, 0, 30), 0); }      /* it follows a high ball */ if (s_state == READY && s_time - s_when < 0) y = -58; if (s_state == POINT && s_time - s_when > .5f && s_winner >= 0) y = -10 - 12 * cl(s_cheer, 0, 1); if (s_state == BREAK) y = s_over ? -46 : -30; if (s_state == RESULT) y = s_party >= 0 ? -14 : -24; if (s_pause) y = s_pany; }
    const float k = 1 - expf(-dt * (s_state == PLAY ? 3.2f : 4.2f)); s_panx += (x - s_panx) * k; s_pany += (y - s_pany) * k; s_px = (int)cl(floorf(s_panx + .5f), -24, 24); s_py = (int)cl(floorf(s_pany + .5f), -72, 0); if (s_cheer > 0) s_cheer -= dt * .55f; }
static void g_init(void) {
    mind_room();
    letters(); sound_start(); mote_rand_seed((uint32_t)mote->micros() | 1); tour_load(); rogue_load(); awards_load(); g_[0].z = -12; g_[1].z = 12; g_[0].swing = g_[1].swing = 9;
#ifdef MOTE_HOST
    s_log = env("VOLLEY_LOG", 0); if (getenv("VOLLEY_FACE")) Y.face = (uint8_t)env("VOLLEY_FACE", 0); if (env("VOLLEY_SEED", 0)) { mote_rand_seed(env("VOLLEY_SEED", 0)); s_brng = env("VOLLEY_SEED", 0) * 7919 + 13; } s_bot = env("VOLLEY_BOT", -1); s_holds = env("VOLLEY_HOLD", 0); s_auto = env("VOLLEY_AUTO", 0); s_only = env("VOLLEY_ONLY", 0); s_dumb = env("VOLLEY_DUMB", 0); s_person = env("VOLLEY_PERSON", 1);
#endif
    front_go(PG_FRONT);
#ifdef MOTE_HOST
    if (getenv("VOLLEY_BOT") && env("VOLLEY_KIND", 0) < ROGUE) match_new(env("VOLLEY_KIND", 0), env("VOLLEY_FOE", 7), env("VOLLEY_VENUE", 0), env("VOLLEY_LIGHT", 0), env("VOLLEY_GAMES", 3), env("VOLLEY_BEST", 1), env("VOLLEY_LEVEL", 2)); if (getenv("VOLLEY_PAGE")) front_env(getenv("VOLLEY_PAGE")); rogue_env(); s_pany = s_page == PG_COURT ? -40 : -72;
#endif
}
static void what_sounds(void) {      /* a tune in the menus; at a court, the place itself: its bells, its crickets at night, the stands (tools/ambience/calls.py: ten by day, ten by night; no birds). They go quiet while a ball is in play */
    const int here = s_page == PG_COURT && !(s_pause && s_sel == 4); music_want = (int8_t)(here ? MU_PLACE + s_venue + (s_light == NIGHT ? 10 : 0) : 0); place_empty = M.kind == PRACTICE; place_hush = s_state == PLAY && !s_pause ? 165 : 255; }
static void g_update(float dt) {
#ifdef MOTE_HOST
    s_frames++;
#endif
    sfx_tick(dt); what_sounds(); mind_tick(); if (s_say_ > 0) s_say_ -= dt; award_tick(dt); static MoteInput mine; const MoteInput *in = mote->input();
#ifdef MOTE_HOST
    if (s_bot >= 0) { const uint8_t *q = (const uint8_t *)in->just_pressed; if (s_page != PG_COURT) { if (s_auto && (s_page == PG_RUN || s_page == PG_DRAW || s_page == PG_DONE || (s_page == PG_CAREER && Q.on))) { auto_pages(&mine, dt); in = &mine; } } else if (!s_pause && !q[MOTE_BTN_MENU]) { bot_play(&mine, dt); in = &mine; }      /* pages and the pause go by the real buttons */
        film_log(); }
#endif
    (void)mine; tick(in, dt); dust_tick(dt); camera(dt); }
static void g_overlay(uint16_t *fb) { if (s_page != PG_COURT) front_draw(fb); else { draw_world(fb); court_draw(fb); } award_toast(fb); }
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = band_, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Volley", "austinio7116");
MOTE_GAME_VERSION("0.12.1");
