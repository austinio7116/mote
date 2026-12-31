#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdarg.h>
#ifdef MOTE_HOST
#include <stdio.h>
#include <stdlib.h>
#endif
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
/* text with numbers: %d, %02d and %s only. The library's snprintf would bring in 24 KB */
__attribute__((format(printf, 3, 4))) static void put(char *t, int n, const char *f, ...) {
    va_list v; va_start(v, f); char *const end = t + n - 1;
    for (; *f && t < end; f++) {
        if (*f != '%') { *t++ = *f; continue; } f++; if (*f == 's') { for (const char *s = va_arg(v, const char *); *s && t < end; ) *t++ = *s++; continue; }
        const int two = *f == '0'; if (two) f += 2; int x = va_arg(v, int), k = 0; char d[12]; const bool neg = x < 0; unsigned u = neg ? 0u - (unsigned)x : (unsigned)x; do d[k++] = (char)('0' + u % 10); while (u /= 10); if (two && k < 2) d[k++] = '0'; if (neg) d[k++] = '-'; while (k && t < end) *t++ = d[--k];
    }
    *t = 0; va_end(v);
}
#include "fig.h"
#include "math.inc"
#include "body.inc"
#include "anim.inc"
#include "draw.inc"
#include "scene.inc"
#include "fighter.inc"
#include "look.inc"
#include "rules.inc"
#include "ai.inc"
#include "fx.inc"
#include "life.inc"
#include "view.inc"
#include "places.inc"
#include "sound.inc"
#include "hud.inc"
enum { PG_TITLE, PG_FIGHT, PG_PAUSE, PG_MOVES, PG_RESULT, PG_LOAD, PG_PICK, PG_NOTE, PG_SOLO, PG_ROAD, PG_END, PG_ENDS };
static uint8_t s_note, s_turn, s_next, s_wait, s_page, s_row, s_me, s_foe = 1, s_dme, s_dfoe, s_lent, s_night, s_level = 2, s_mode, s_dummy, s_auto, s_rest; static int s_top; static float s_acc; static uint8_t s_was[2], s_late;
/* s_lent: a second dress worn only because both are the same fighter; 1 mine, 2 the other's */
static bool s_taught;      /* the lesson has been offered */
static uint32_t s_seed = 1;
typedef struct { uint8_t magic, me, night, level, place, foe, dress; } Saved;      /* fighters by their number in the cast, which stays the same when others join */
static void keep(void) { const Saved v = { 0x63, ROSTER[s_me].no, (uint8_t)(s_night | s_taught << 1), s_level, s_placeno, ROSTER[s_foe].no, (uint8_t)((s_dme & 1) | (s_dfoe & 1) << 1 | (s_dme >> 1) << 2 | (s_dfoe >> 1) << 3) }; mote->save(0, &v, sizeof v); }
static int in_table(int no, int or) { for (int i = 0; i < FIGHTERS; i++) if (ROSTER[i].no == no) return i; return or; }
static bool pair_ok(int a, int b) { return a != b || ROSTER[a].alt; }      /* against oneself only with a second dress */
/* the next fighter for one side. The other side gives way: it takes the one just left */
static bool shut(int no); static void pick(uint8_t *who, uint8_t *other, int by, bool yield) { const uint8_t was = *who; do *who = (uint8_t)((*who + FIGHTERS + (by < 0 ? -1 : 1)) % FIGHTERS); while (shut(ROSTER[*who].no) || (!yield && !pair_ok(*who, *other))); if (!pair_ok(*who, *other)) *other = was; }
#include "link.inc"
#include "solostate.inc"
static void solo_help(Ai *a); static void les_first(int mode);
enum { R_FIGHT, R_TRAIN, R_LINK, R_HELP, R_PLACE, R_LIGHT, R_LEVEL, ROWS };
static void who_fights(int mode, int *a, int *b) { const bool any = mode == 2 && g_fd[0].id >= 0 && g_fd[1].id >= 0; *a = any ? g_fd[0].id : s_me; *b = any ? g_fd[1].id : s_foe; if (mode == 3) lk_sides(a, b); }
static bool unpack_go(int mode) { int a, b; who_fights(mode, &a, &b); return fighters_step(a, b, PLACES[s_placeno], 22000); }      /* one slice of about 0.04 s, so that page and sound go on */
static void match(int mode) {      /* 0 a fight, 1 practice, 2 the computer against itself behind the title, 3 two consoles */
    s_mode = mode; const bool any = mode == 2 && g_fd[0].id >= 0 && g_fd[1].id >= 0; int a, foe; who_fights(mode, &a, &foe); if (!any) { s_dress[lk_side()] = s_dme; s_dress[!lk_side()] = s_dfoe; } s_inkbase = s_night ? 1 : 0; fighters_load(a, foe, PLACES[s_placeno]); sim_start(&g_sim, a, foe, mode == 1, mode == 2 ? 2 : s_need, (int)(g_place->R * 1000 + .5f) - 420, 0); s_seed = s_seed * 69069 + 1 + (uint32_t)(mote->micros() & 1023); ai_start(&s_ai[0], mode == 2 ? 4 : s_level, s_seed); ai_start(&s_ai[1], mode == 2 ? 4 : s_level, s_seed ^ 0x5A5A);
    s_ai[1].ease = 0; look_start(a, foe); arena_reset(); view_reset(); s_red[0] = FULL_HP(0); s_red[1] = FULL_HP(1); s_nkeys = 0; s_mvname = 0; s_acc = 0; view_apart(); view_pose(0, false); view_pose(1, false); if (s_solo && mode != 2) solo_match(); if (mode == 0) solo_help(&s_ai[1]); les_first(mode);      /* both stand there at once, so the camera knows where to go */
}
static void ask(int mode) {      /* a match; if its fighters have to be unpacked first (half a second each), the page with the two names stands meanwhile */
    s_next = (uint8_t)mode; s_wait = 0; if (g_inram != PLACES[s_placeno] || (mode == 2 ? g_fd[0].id < 0 || g_fd[1].id < 0 : g_fd[0].id != s_me || g_fd[1].id != s_foe)) { s_page = PG_LOAD; return; }
    match(mode); s_page = mode == 2 ? PG_TITLE : PG_FIGHT;
}
static void one_step(uint8_t b0, uint8_t b1) {
    g_tick++; const bool frozen = g_sim.frz > 0; const uint8_t r0 = g_sim.round; const int ph = g_sim.phase; const uint8_t nr = g_sim.f[0].nr; sim_step(&g_sim, b0, b1); if (g_sim.round != r0) { view_reset(); arena_round(); s_red[0] = FULL_HP(0); s_red[1] = FULL_HP(1); } (void)ph;
    if (g_sim.train && g_sim.f[0].nr != nr && g_sim.f[0].mv >= 0) { s_mvname = move_name(0, g_sim.f[0].mv); s_mvt = 0; }
    fx_step(); view_apart(); view_pose(0, frozen); view_pose(1, frozen); for (int i = 0; i < g_sim.nev; i++) { const Event *e = &g_sim.ev[i]; on_event(e); arena_event(e->type, e->who, e->power, act[e->type == EV_HIT || e->type == EV_KO ? !e->who : e->who].b.at[B_CHEST]); } if (!frozen || g_sim.dark) view_moves(frozen);
    const float to = g_sim.dark || s_night_ > 0 ? 1 : s_inkbase; const float by = to > s_ink ? 1 / 26.0f : 1 / 44.0f; s_ink = to > s_ink ? fminf(to, s_ink + by) : fmaxf(to, s_ink - by);      /* the seams light up, then the world goes dark; and back */
    for (int w = 0; w < 2; w++) { act[w].white *= act[w].white < 0 ? .80f : .62f; if (fabsf(act[w].white) < .03f) act[w].white = 0; if (s_still > 4) act[w].white = -1; act[w].fxk = s_lightk[w]; if (s_hitt < 40 && s_red[w] > g_sim.f[w].hp) s_red[w] -= 1.4f; if (s_red[w] < g_sim.f[w].hp) s_red[w] = g_sim.f[w].hp; }
    if (s_hitt > 0) s_hitt--; if (s_sayt > 0) s_sayt--; s_keyt++; s_mvt++; arena_tide(g_sim.round, g_sim.clock, g_sim.phase == PH_FIGHT && !g_sim.train); arena_step(); snd_step();
}
static uint8_t pad(const MoteInput *in) {      /* one direction at a time: the newest one counts */
    static const uint8_t ID[4] = { MOTE_BTN_UP, MOTE_BTN_DOWN, MOTE_BTN_LEFT, MOTE_BTN_RIGHT }; int d = -1; uint32_t t = 0xFFFFFFFF; for (int i = 0; i < 4; i++) if (mote_pressed(in, ID[i]) && in->hold_ms[ID[i]] < t) { t = in->hold_ms[ID[i]]; d = i; }
    return (d >= 0 ? 1 << d : 0) | (mote_pressed(in, MOTE_BTN_A) ? B_A : 0) | (mote_pressed(in, MOTE_BTN_B) ? B_B : 0) | (mote_pressed(in, MOTE_BTN_LB) ? B_LB : 0) | (mote_pressed(in, MOTE_BTN_RB) ? B_RB : 0);
}
_Static_assert(DRAW_ROOM + FX_ROOM + SCENE_ROOM >= sizeof(PackRoom) + 8 + 24000 && sizeof(PackRoom) >= sizeof(MeshRoom) + 16 + MC_MAX * sizeof(FigCorner), "room to unpack a fighter: see design/pack.py");
static void g_init(void) {
    fighters_alloc(); draw_alloc(FX_ROOM + SCENE_ROOM); fx_alloc(); scene_alloc(); solo_load(); Saved v = { 0 }; const int got = mote->load(0, &v, sizeof v); if ((got == 7 && v.magic == 0x63) || (got == 6 && v.magic == 0x62) || (got == 5 && (v.magic == 0x61 || v.magic == 0x60))) { static const uint8_t OLD[6] = { 0, 2, 3, 7, 10, 6 }; s_placeno = v.magic == 0x60 ? OLD[v.place % 6] : v.place % NPLACES;      /* 0.5.0 had six places in another order */
        s_me = (uint8_t)in_table(v.me, 0); s_foe = (uint8_t)in_table(got >= 6 ? v.foe : !v.me, !s_me); if (!pair_ok(s_me, s_foe)) s_foe = !s_me; s_dme = wear_of(s_me, (v.dress & 1) | (v.dress >> 2 & 1) << 1); s_dfoe = wear_of(s_foe, (v.dress >> 1 & 1) | (v.dress >> 3 & 1) << 1); if (s_me == s_foe && s_dme == s_dfoe) s_dfoe = !s_dme; s_night = v.night & 1; s_taught = v.night >> 1 & 1; s_level = clampi(v.level, 1, 5); }
    if (shut(ROSTER[s_me].no)) s_me = 0; if (shut(ROSTER[s_foe].no)) s_foe = !s_me; snd_start(); ask(2);
#ifdef MOTE_HOST
    if (getenv("F_AUTO")) { if (getenv("F_PLACE")) s_placeno = atoi(getenv("F_PLACE")) % NPLACES; if (getenv("F_ME")) s_me = (uint8_t)(atoi(getenv("F_ME")) % FIGHTERS); if (getenv("F_FOE")) s_foe = (uint8_t)(atoi(getenv("F_FOE")) % FIGHTERS); s_auto = 1; s_night = atoi(getenv("F_AUTO")) > 1; s_page = PG_FIGHT; match(0); }
#endif
}
static void layout(int n) { view_camera(n); look_frame(); fx_lights(); arena_layout(); ghost_layout(); g_mirror = g_shadow = true; prep_open(); }      /* everything for one picture */
static void row(uint16_t *fb, int i, int y, const char *a, const char *b) { const uint16_t c = i < 0 ? RGB(130, 130, 146) : i == s_row ? RGB(255, 226, 130) : RGB(190, 190, 205); if (i == s_row) { shade(fb, 0, y - 1, 128, 13); box(fb, 0, y - 1, 2, 13, MINE[ROSTER[s_me].style]); } word(fb, 0, a, 8, y, c); if (b) word(fb, 0, b, 124 - text_w(0, b), y, i == s_row ? WHITE : c); }
/* what everybody can do comes first in the list of moves, and alone behind "How to play" */
static const char *const HOW[][2] = { { "Guard", "hold LB" }, { "Guard low blows", "hold LB and DOWN" }, { "Step aside", "tap UP or DOWN" }, { "Quick, kick, strong", "A,  B,  RB" }, { "Throw, when close", "LB with A" }, { "Out of a throw", "A at once" }, { "Get up", "any button" }, { "Super, bar full", "LB with RB" }, { "Turn a blow away", "LB just before it lands" }, { "Dash, or jump back", "the same way twice" }, { "Jump", "hold UP" }, { "Special blow", "DOWN, toward with RB" } };
enum { HOWS = sizeof HOW / sizeof HOW[0] }; static uint8_t s_help;
static int moves_n(void) { return HOWS + (s_help ? 0 : g_fd[lk_side()].d.nmove); }
#include "pick.inc"
#include "solo.inc"
#include "lesson.inc"
static void link_load(void) { s_next = 3; s_wait = 0; s_turn = 0; s_page = PG_LOAD; }
/* once a picture while two consoles are joined; true: nothing else to do for this picture */
static bool link_turn(float dt, bool menu) {
    lk_read(); LK.tick += dt; LK.quiet += dt; if (LK.note) { s_note = LK.note; lk_leave(LK.note != NOTE_LEFT && LK.note != NOTE_LOST); s_page = PG_NOTE; return false; }
    if (!LK.greeted) { if (LK.tick > .25f) { LK.tick = 0; lk_hello(); } return false; }
    if (LK.going && !LK.host && s_page != PG_LOAD) link_load();
    if (s_page == PG_PICK || s_page == PG_RESULT) {
        if (s_page == PG_RESULT && !LK.done) lk_buttons();      /* the other side may still need the last ones */
        if (LK.tick > .2f) { LK.tick = 0; lk_state(); } if (!LK.host && !pair_ok(s_me, s_foe)) pick(&s_me, &s_foe, 1, false); if (s_me == s_foe && s_dme == s_dfoe) { if (LK.host) s_dfoe = !s_dfoe; else { s_dme = !s_dme; if (s_dme) s_lent |= 1; } }      /* the host keeps the dress he has */
        if (LK.host && LK.ready && LK.oready && pair_ok(s_me, s_foe)) { LK.match++; lk_begin(lk_delay()); LK.going = 1; lk_go(); LK.tick = 0; link_load(); }
    }
    if (LK.host && LK.going && !LK.here && LK.tick > .15f) { LK.tick = 0; lk_go(); }
    if (s_page != PG_LOAD) return false;
    if (++s_wait <= 4) return true; s_wait = 5; if (!LK.loaded) { if (!unpack_go(3)) { snd_step(); return true; } match(3); LK.loaded = 1; LK.quiet = 0; } lk_buttons(); if (menu) { lk_leave(true); s_row = 0; ask(2); return true; }
    if (LK.here) { s_page = PG_FIGHT; LK.going = 0; LK.quiet = 0; s_acc = 0; return false; } return true;
}
static void link_fight(int n, uint8_t b, bool menu) {
#ifdef MOTE_HOST
    if (getenv("F_LINK")) b = ai_buttons(&s_ai[lk_side()], &g_sim, lk_side());
#endif
    if (LK.quiet > .6f && menu) { lk_leave(true); s_row = 0; ask(2); return; }
    const int k = lk_steps(n, b, menu && s_page == PG_FIGHT);
    for (int i = 0; i < k; i++) { uint8_t b0, b1; if (lk_next(&b0, &b1)) one_step(b0, b1); const bool end = g_sim.phase == PH_DONE; if (end || !(LK.f & 63)) lk_check(); if (end) { LK.wins[g_sim.f[0].wins > g_sim.f[1].wins ? 0 : 1]++; s_page = PG_RESULT; s_row = 0; return; } }
    if (LK.pause && s_page == PG_FIGHT) { s_page = PG_PAUSE; s_row = 0; } else if (!LK.pause && s_page != PG_FIGHT) s_page = PG_FIGHT;
}
static void g_update(float dt) {
    static bool paced; if (!paced) { paced = true; mote->set_fps_limit(60); }      /* here and not in g_init: the engine forgets it after that */
    if (LK.bye && !--LK.bye) mote->link_stop();
#ifdef MOTE_HOST
    lk_watch();
#endif
    if (LK.on && link_turn(dt, mote_just_pressed(mote->input(), MOTE_BTN_MENU))) return;
    if (s_page == PG_LOAD) {
        const MoteInput *i = mote->input(); if (s_turn && !s_late) {      /* the menu goes on; A waits until the place is there, and then the row stays */
            s_row = (uint8_t)((s_row + ROWS + (mote_just_pressed(i, MOTE_BTN_DOWN) ? 1 : 0) - (mote_just_pressed(i, MOTE_BTN_UP) ? 1 : 0)) % ROWS); const bool a = mote_just_pressed(i, MOTE_BTN_A), pl = s_row == R_PLACE; if (a && !pl) s_late = 1;
            const int by = !pl ? 0 : (a || mote_just_pressed(i, MOTE_BTN_RIGHT) ? 1 : 0) - (mote_just_pressed(i, MOTE_BTN_LEFT) ? 1 : 0); if (by) { s_placeno = (uint8_t)((s_placeno + NPLACES + by) % NPLACES); s_lall = 0; } }
        snd_step(); if (++s_wait <= 2) return; s_wait = 3; if (!unpack_go(s_next)) return; match(s_next); s_page = s_next == 2 ? PG_TITLE : PG_FIGHT; s_turn = 0; dt = 0; }      /* afterwards this picture is laid out like any other */
    if (s_page == PG_PICK) { pick_turn(mote->input()); return; }
    if (s_page == PG_ROAD) { road_turn(mote->input()); return; }
    const MoteInput *in = mote->input(); int n = 0; g_cap = -1; s_acc += dt * 60; if (s_acc > 4) s_acc = 4; while (s_acc >= .98f) { s_acc -= 1; n++; } if (s_acc < 0) s_acc = 0;
    const int go_ = (mote_just_pressed(in, MOTE_BTN_DOWN) ? 1 : 0) - (mote_just_pressed(in, MOTE_BTN_UP) ? 1 : 0), side = (mote_just_pressed(in, MOTE_BTN_RIGHT) ? 1 : 0) - (mote_just_pressed(in, MOTE_BTN_LEFT) ? 1 : 0); const bool ok = mote_just_pressed(in, MOTE_BTN_A) || (s_late && s_page == PG_TITLE), back = mote_just_pressed(in, MOTE_BTN_B), menu = mote_just_pressed(in, MOTE_BTN_MENU); s_late = 0;      /* A while a place came in counts now */
    if (s_page == PG_END) { end_turn(n, ok); return; }
    if ((go_ || side) && s_page != PG_FIGHT) sfx(SX_MOVE, .6f); if (ok && s_page != PG_FIGHT) sfx(SX_OK, .8f); uint8_t b[2] = { 0, 0 }; bool run = true; static uint8_t lift;
    if (s_page == PG_FIGHT) { b[0] = pad(in); lift &= b[0]; b[0] &= ~lift; } else lift = 0xFF;      /* what was held in a menu does not count in the fight */
    switch (s_page) {
    case PG_TITLE:
        { s_row = (uint8_t)((s_row + ROWS + go_) % ROWS); const int at = s_row, by = side ? side : ok ? 1 : 0; if (at == R_PLACE && by) { s_placeno = (uint8_t)((s_placeno + NPLACES + by) % NPLACES); s_rest = 40; } if (s_rest && !--s_rest && g_inram != PLACES[s_placeno]) { ask(2); s_turn = 1; return; }      /* the choice rests: the place comes in behind the menu, which stays */
        if (by && at == R_LIGHT) { s_night ^= 1; s_inkbase = s_night; } if (at == R_LEVEL) { if (by) s_lostrun = 0; if (side) s_level = clampi(s_level + side, 1, 5); else if (ok) s_level = s_level % 5 + 1; }
        if (ok && at == R_HELP) { s_page = PG_MOVES; s_top = 0; s_help = 1; break; } if (ok && at == R_LINK) { keep(); if (lk_meet()) pick_open(0); return; }
        if (ok && at == R_FIGHT) { s_page = PG_SOLO; s_row = 0; s_rest = 0; break; } if (ok && at == R_TRAIN) { pick_open(at); return; } } if (g_sim.phase == PH_DONE) match(2); break;
    case PG_SOLO: solo_menu(go_, ok, back || menu, side); if (s_page == PG_PICK || s_page == PG_ROAD) return; if (g_sim.phase == PH_DONE) match(2); break;
    case PG_ENDS: ends_turn(go_, ok, back || menu); if (s_page == PG_END) return; if (g_sim.phase == PH_DONE) match(2); break;
    case PG_FIGHT: if (s_les) { if (s_les == L_ASK) { run = false; if (ok) les_open(); else if (back || menu) s_les = 0; lift = 0xFF; break; } } if (LK.on) { run = false; link_fight(n, b[0], menu); break; } if (menu) { s_page = PG_PAUSE; s_row = 0; } if (s_mode == 0 && g_sim.phase == PH_DONE) { if (s_solo) { solo_done(); if (s_page != PG_RESULT && s_page != PG_FIGHT) return; } else { s_lostrun = g_sim.f[0].wins < g_sim.f[1].wins ? (uint8_t)(s_lostrun < 9 ? s_lostrun + 1 : 9) : 0; s_page = PG_RESULT; s_row = 0; } } break;
    case PG_NOTE: run = false; if (ok || back || menu) { s_row = 0; ask(2); if (s_page == PG_LOAD) return; } break;
    case PG_PAUSE: if (LK.on) { run = false; const bool own = LK.pause == 1 + lk_side(); const int k = own ? 3 : 1; s_row = (uint8_t)((s_row + k + go_) % k); if (own && !LK.asked && (back || menu || (ok && s_row == 0))) LK.asked = 1; else if (ok && s_row == k - 1) { lk_leave(true); s_row = 0; ask(2); if (s_page == PG_LOAD) return; break; } else if (own && ok && s_row == 1) { s_page = PG_MOVES; s_top = 0; } link_fight(n, 0, false); break; }
        { run = false; const bool dm = s_mode == 1 && !s_solo; const bool lm = dm && s_les; const int k = lm ? 4 : dm ? 5 : 3; s_row = (s_row + k + go_) % k; if (dm && !lm && s_row == 1 && (side || ok)) s_dummy = (s_dummy + (side < 0 ? 3 : 1)) % 4; if (back || menu) s_page = PG_FIGHT; if (ok) { if (lm && s_row == 1) { s_les = 0; s_page = PG_FIGHT; break; } const int r = lm ? (s_row ? s_row - 1 : 0) : dm && s_row > 1 ? s_row - 2 : s_row; if (dm && !lm && s_row == 1) break; if (dm && !lm && s_row == 2) { les_open(); s_page = PG_FIGHT; break; } if (r == 0) s_page = PG_FIGHT; else if (r == 1) { s_page = PG_MOVES; s_top = 0; } else { solo_home(); if (s_page == PG_LOAD) return; } } break; }
    case PG_MOVES: run = false; s_top = clampi(s_top + go_ + side * 4, 0, moves_n() - 4); if (back || menu || ok) { s_page = s_help ? PG_TITLE : PG_PAUSE; s_help = 0; } if (LK.on) link_fight(n, 0, false); break;
    case PG_RESULT: run = false; if (LK.on) { if (ok) { LK.ready = 1; LK.tick = 9; } else if (back || menu) { LK.ready = 0; LK.tick = 9; pick_open(0); return; } break; } if (s_solo || s_shot_ == 9) { solo_result_turn(n, ok, back || menu); if (s_page == PG_LOAD || s_page == PG_ROAD || s_page == PG_PICK) return; break; } if (ok) ask(0); else if (back || menu) { s_row = 0; ask(2); } break;
    }
    if (run) for (int i = 0; i < n; i++) {
        uint8_t p0 = b[0], p1; if (s_mode == 2 || s_auto) p0 = ai_buttons(&s_ai[0], &g_sim, 0);
        if (s_les && s_mode == 1) p1 = les_before(); else if (s_mode == 1) { const Ftr *f = &g_sim.f[0]; p1 = s_dummy == 1 ? B_LB | (f->mv >= 0 && move_of(0, f->mv)->ht == H_LOW ? B_DOWN : 0) : s_dummy == 2 ? B_DOWN : s_dummy == 3 ? ai_buttons(&s_ai[1], &g_sim, 1) : 0; keys_note(p0, s_was[0]); s_was[0] = p0; } else p1 = ai_buttons(&s_ai[1], &g_sim, 1);
        if (s_solo == SOLO_DROP) drop_before(); one_step(p0, p1); if (s_les) les_after(p0); if (s_solo && s_mode != 2) { if (s_solo == SOLO_DROP) drop_step(); else solo_step(); }
    }
    if (g_fd[0].id >= 0 && g_fd[1].id >= 0) layout(n);
}
static HOT void g_band(uint16_t *fb, int y0, int y1) {
    if (s_page == PG_LOAD || s_page == PG_PICK || s_page == PG_ROAD || (s_page == PG_END && s_wait < 3) || g_fd[0].id < 0 || g_fd[1].id < 0) return;
    const int me = __atomic_exchange_n(&g_busy, 1, __ATOMIC_ACQUIRE); Work *k = &g_work[me]; prep_share(k);
    for (int s = y0 >> 3; s < y1 >> 3; s++) {
        uint16_t *f = fb + s * 1024; memset(k->sh, 0, sizeof k->sh); memset(k->mc, 0, sizeof k->mc); memset(k->mz, 0, sizeof k->mz); memset(k->z, 0, sizeof k->z);
        for (int w = 0; w < 2; w++) { const Draw *D = &g_d[w]; const SH *S = g_sh[w]; for (int i = D->at[2][s]; i < D->at[2][s + 1]; i++) { const uint16_t *q = D->f + D->bin[2][i] * 3; shadow_fill(S + q[0], S + q[1], S + q[2], s * 8, k->sh[0]); } }
        strip_faces(k, s, 1); strip_faces(k, s, 0); strip_cover(k); if (s_still > 4) still_strip(f, s * 8); else strip_scene(k, f, s * 8); strip_resolve(k, f); if (s_still <= 4) { arena_water(k, f, s * 8); arena_over(k, f, s); } fx_strip(k, f, s);
    }
    if (!me) __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE);
}
static void g_overlay(uint16_t *fb) {
    static const char *const LEVEL[6] = { "", "Beginner", "Easy", "Middling", "Hard", "Master" };
    if (s_page == PG_LOAD) { versus(fb); if (!s_turn) return; }
    if (s_page == PG_PICK) { pick_page(fb); return; }
    if (s_page == PG_ROAD) { road_page(fb); return; } if (s_page == PG_END) { end_page(fb); return; }
    if (g_fd[0].id < 0 || g_fd[1].id < 0) torn(fb, MINE[ROSTER[s_me].style], MINE[ROSTER[s_foe].style], 104, 17); else if (s_page != PG_LOAD) fx_bend(fb);      /* its lists lie in the room where a place is being unpacked */
    if (s_page == PG_TITLE || s_turn) { shade(fb, 0, 0, 128, 21); mid(fb, 2, mote_game_name, 3, WHITE); const int top = 127 - ROWS * 12; shade(fb, 0, top - 1, 128, 129 - top); const char *const L[ROWS] = { "Single player", "Practice", "Two players", "How to play", PLACES[s_placeno]->name, "Light", "Computer" }, *const V[ROWS] = { 0, 0, 0, 0, s_row == R_PLACE ? "<>" : " ", s_night ? "Night" : "Day", LEVEL[s_level] };
        for (int i = 0; i < ROWS; i++) row(fb, i, top + i * 12, L[i], V[i]); return; }
    if (s_page == PG_SOLO) { solo_page(fb); return; } if (s_page == PG_ENDS) { ends_page(fb); return; }
    if (s_page == PG_NOTE) {
        static const char *const N[5][2] = { { "", "" }, { "The other side", "has left." }, { "The connection", "is lost." }, { "", "" }, { "The two fights differ.", "Please begin again." } }; char a[32], b[32]; shade(fb, 0, 34, 128, 62); mid(fb, 1, "TWO PLAYERS", 37, WHITE);
        if (s_note == NOTE_VERSION) { uint8_t v[3]; lk_version(v); put(a, sizeof a, "This game is %d.%d.%d,", v[0], v[1], v[2]); put(b, sizeof b, "the other is %d.%d.%d.", LK.ver[0], LK.ver[1], LK.ver[2]); mid(fb, 0, a, 51, WHITE); mid(fb, 0, b, 61, WHITE); mid(fb, 0, "Both must be the same.", 71, WHITE); } else { mid(fb, 0, N[s_note][0], 55, WHITE); mid(fb, 0, N[s_note][1], 67, WHITE); }
        mid(fb, 0, "A  title page", 82, RGB(255, 226, 130)); return; }
    if (s_page == PG_MOVES) {
        const int w = lk_side();
        for (int i = 0; i < 128 * 128; i++) fb[i] = (uint16_t)(fb[i] >> 3 & 0x18E3); mid(fb, 0, s_help ? "How to play" : g_fd[w].d.name, 1, s_help ? WHITE : MINE[act[w].who]); for (int i = 0; i < 4; i++) { const int m = s_top + i - HOWS; if (m >= g_fd[w].d.nmove) break; const int y = 15 + i * 28; word(fb, 0, m < 0 ? HOW[m + HOWS][0] : move_name(w, m), 4, y, m < 0 ? RGB(150, 226, 255) : RGB(255, 232, 160)); word(fb, 0, m < 0 ? HOW[m + HOWS][1] : move_keys(w, m), 4, y + 12, WHITE); } const int nm = moves_n(), h = 112 * 4 / nm; box(fb, 125, 15 + s_top * 112 / nm, 2, h, MINE[act[w].who]); return; }
    if (s_solo != SOLO_DROP && s_shot_ != 9) bars(fb); if (s_shot_ != 9) { words(fb); if (s_solo && s_mode != 2) solo_over(fb); } if (s_mode == 1 && !s_solo && s_page == PG_FIGHT) { if (s_les) les_over(fb); else show_keys(fb); }
    if (LK.on && g_sim.phase == PH_INTRO) { const int w = lk_side(); word(fb, 0, "YOU", w ? 126 - text_w(0, "YOU") : 3, 25, WHITE); }
    if (LK.on && LK.quiet > .6f && s_page != PG_RESULT) { shade(fb, 0, 100, 128, 28); mid(fb, 0, "Waiting for the other", 102, WHITE); mid(fb, 0, "MENU  leave", 114, RGB(190, 190, 205)); }
    if (LK.on && s_page == PG_PAUSE) { const bool own = LK.pause == 1 + lk_side(); shade(fb, 0, 34, 128, own ? 60 : 48); mid(fb, 1, "PAUSE", 36, WHITE); if (own) { row(fb, 0, 54, "Go on", 0); row(fb, 1, 66, "Moves", 0); row(fb, 2, 78, "Leave", 0); } else { mid(fb, 0, "The other side rests", 53, WHITE); row(fb, 0, 67, "Leave", 0); } return; }
    if (s_page == PG_PAUSE) { static const char *const D[4] = { "Stands", "Guards", "Crouches", "Fights" }; const bool lm = s_mode == 1 && !s_solo && s_les, dm = s_mode == 1 && !s_solo && !lm; shade(fb, 0, 34, 128, lm ? 72 : dm ? 84 : 60); mid(fb, 1, "PAUSE", 36, WHITE); int y = 54, i = 0; row(fb, i++, y, "Go on", 0); y += 12; if (dm) { row(fb, i++, y, "Opponent", D[s_dummy]); y += 12; row(fb, i++, y, "Lesson", 0); y += 12; } if (lm) { row(fb, i++, y, "Leave the lesson", 0); y += 12; } row(fb, i++, y, "Moves", 0); y += 12; row(fb, i, y, "Leave", 0); }
    if (s_page == PG_RESULT && (s_solo || s_shot_ == 9)) { solo_result(fb); return; }
    if (s_page == PG_RESULT) { char t[24]; const int w = g_sim.f[0].wins > g_sim.f[1].wins ? 0 : 1; shade(fb, 0, 84, 128, 44); put(t, sizeof t, "%s WINS", g_fd[w].d.name); mid(fb, 2, t, 86, MINE[act[w].who]); const bool l = LK.on; mid(fb, 0, l && LK.ready ? "Waiting for the other" : l && LK.oready ? "A  again: the other waits" : "A  again", 104, WHITE); mid(fb, 0, l ? "B  choose fighters" : "B  title page", 115, RGB(190, 190, 205)); }
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = g_band, .overlay = g_overlay };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Dawnfist", "austinio7116");      /* the name stands here and nowhere else */
MOTE_GAME_VERSION("0.16.3");
