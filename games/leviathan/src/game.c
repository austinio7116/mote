/*
 * Leviathan (working title) — tactics on the backs of living giants. rules.c is the whole battle, with no drawing; this file is the journey, and everything you see and hear.
 * A look ahead is the same rules played on a copy, so what it shows is what will happen.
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
#include "rules.h"
#include "hudfont.h"
#include "back0.h"
#include "back1.h"
#include "back2.h"
#include "back3.h"
#include "back4.h"
#include "back5.h"
#include "back6.h"
#include "sky0.h"
#include "sky1.h"
#include "sky2.h"
#include "sky3.h"
#include "sky4.h"
#include "sky5.h"
#include "sky6.h"
#include "giant0.h"
#include "giant1.h"
#include "giant2.h"
#include "giant3.h"
#include "giant4.h"
#include "giant5.h"
#include "giant6.h"
#include "giant7.h"
#include "bosses.h"
#include "folk.h"
#include "relics.h"
#include "goals.h"
#include "place0.h"
#include "place1.h"
#include "place2.h"
#include "crew.h"
#include "foes.h"
#include "props.h"
#include "soft.h"
#include "hook.h"
#include "words.h"
#include "claw.h"
#include "seatile.h"
#include "boat.h"
#include "figures.h"
#include "signs.h"
#include "herd.h"
#include "stops.h"
#include "gifts.h"
#include "logo.h"
#define NOINL __attribute__((noinline))
#define RGB MOTE_RGB565
#define MAGIC 0x4C455633u
#define TIDES 4
#define HULL 2
#define PRICE (HAS(&s_r, R_RING) ? 4 : 6)
#define RPRICE (PRICE + 5)
#define MEND PRICE
static const MoteImage *const BACK[7] = { &back0_img, &back1_img, &back2_img, &back3_img, &back4_img, &back5_img, &back6_img }, *const SKY[8] = { &sky0_img, &sky1_img, &sky2_img, &sky3_img, &sky4_img, &sky5_img, &sky3_img, &sky6_img }, *const GIANT[8] = { &giant0_img, &giant1_img, &giant2_img, &giant3_img, &giant4_img, &giant5_img, &giant7_img, &giant6_img }, *const PLACE[3] = { &place0_img, &place1_img, &place2_img };
static const char *const GNAME[NGIANT] = { "THE WHALE", "THE STAG", "THE TORTOISE", "THE MANTA", "THE CRAB", "THE LAND", "YOUR BOAT" };
static const char *const GSAY[NGIANT] = { "300 PEOPLE LIVE ON ITS BACK. NONE OF THEM HAS EVER SEEN ITS FACE.", "IT IS ALWAYS AUTUMN IN ITS FOREST. IT SHAKES WHEN IT IS FRIGHTENED.", "THE SNOW ON ITS BACK NEVER MELTS. WATCH OUT FOR FALLING ROCKS.", "IT GLIDES JUST UNDER THE SURFACE. ITS SKIN RIPPLES UNDER YOUR FEET.", "IT PICKED UP A HARBOUR YEARS AGO AND NEVER PUT IT DOWN. MIND THE CLAWS.", "THE OTHER GIANTS ARE ITS CHILDREN. IT WAS THE FIRST TO SINK.", "THERE IS NO WIND, BUT THEIR SHIP KEEPS COMING. THEY WANT YOUR BOAT." };
static const char *const HERD[5][2] = { { "WAVE", "ALL BUT YOUR CREW SLIDES 2, ANY WAY YOU LIKE." }, { "ROOTS", "YOUR CREW CANNOT SLIDE THIS ROUND." }, { "SHELL", "NOTHING CAN HURT YOUR CREW THIS ROUND." }, { "STILL AIR", "THE GIANT RESTS INSTEAD OF ITS MOVE." }, { "CLAW", "PULLS AT A HOOK, OR HITS THE STRONGEST ENEMY FOR 2." } };
static const struct { const char *name, *act; } CR[NCREW + 1] = { { 0, 0 }, { "HARPOONER", "HAULS IN THE FIRST THING HIT." }, { "ANCHOR", "KNOCKS A NEIGHBOUR 2 SQUARES." }, { "DRUMMER", "TILTS THE GIANT ANY WAY." }, { "DIVER", "CUTS A NEIGHBOUR FOR 2." }, { "GARDENER", "WALL, OR MOSS UNDER A FRIEND." }, { "SINGER", "CALMS THE GIANT BY 2." }, { "KITE", "A GUST: 3 IN LINE BLOWN 2 BACK." }, { "BOMBER", "BOMBS 2 TO 4 AWAY. +1 TEMPER." } };
#include "words.inc"
static const char *const MOVE[NMOVE] = { "REST", "TILT", "WAVE", "SHAKE", "FALL", "RIPPLE", "CLAW" };
static const char *const MOVESAY[NMOVE] = { "IT RESTS. TEMPER -1.", "EVERYTHING LOOSE WILL SLIDE.", "A WAVE WILL HIT THE BLUE EDGE.", "ALL SLIDES OUT FROM THE MIDDLE", "THE WALLS WILL FALL 1 SQUARE.", "ROWS WILL SLIDE BOTH WAYS.", "THE CLAW HITS THAT COLUMN: -2." };
/* what you meet between the giants */
enum { X_NONE, X_HEAL, X_EACH, X_ONE, X_PEARL, X_GIFT, X_HULL, X_JOIN, X_BET, X_RELIC };
static const struct { uint8_t fig; const char *name, *text; struct { const char *label; uint8_t e1; int8_t n1; uint8_t e2; int8_t n2; } o[3]; } MEET[10] = {
 { 5, "A LOST CALF", "A YOUNG GIANT IS CALLING FOR ITS MOTHER. THE DROWNED TOOK HER LONG AGO.", { { "TOW IT HOME: ALL -1, A GIFT", X_EACH, -1, X_GIFT, 1 }, { "SING IT TO SLEEP: ALL HEAL 1", X_HEAL, 1, 0, 0 }, { "ROW ON", 0, 0, 0, 0 } } },
 { 2, "A WRECK", "ANOTHER CREW TRIED TO SAVE THE GIANTS. THIS IS ALL THAT IS LEFT OF THEIR BOAT.", { { "SEARCH: +6 PEARLS, ONE HURT", X_PEARL, 6, X_ONE, -1 }, { "TAKE PLANKS: MEND THE BOAT", X_HULL, 1, 0, 0 }, { "ROW ON", 0, 0, 0, 0 } } },
 { 6, "LIGHTS BELOW", "HUNDREDS OF PINK LIGHTS ARE DRIFTING UNDER THE BOAT.", { { "SWIM AMONG THEM: ALL HEAL 2", X_HEAL, 2, 0, 0 }, { "NET A FEW: +4 PEARLS", X_PEARL, 4, 0, 0 }, { "ROW ON", 0, 0, 0, 0 } } },
 { 3, "ONE OF THE DROWNED", "IT HOLDS OUT ITS HANDS. IT DOES NOT WANT TO FIGHT. IT ONLY LOOKS COLD.", { { "GIVE IT 6 PEARLS: A RELIC", X_PEARL, -6, X_RELIC, 1 }, { "SIT WITH IT: ALL HEAL 1", X_HEAL, 1, 0, 0 }, { "ROW ON", 0, 0, 0, 0 } } },
 { 9, "THE TEETH", "SHARP ROCKS AHEAD. SOMETHING IS SHINING BETWEEN THEM.", { { "SAIL IN: +7 PEARLS, ONE HURT", X_PEARL, 7, X_ONE, -1 }, { "GO ROUND", 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 } } },
 { 0, "THE DROWNED BELL", "YOU CAN HEAR THIS BELL A DAY AWAY. UP CLOSE, IT WILL HURT.", { { "RING IT: ALL -1, A RELIC", X_EACH, -1, X_RELIC, 1 }, { "TAKE THE OFFERINGS: +5 PEARLS", X_PEARL, 5, 0, 0 }, { "LEAVE IT", 0, 0, 0, 0 } } },
 { 1, "THE OLD KEEPER", "AN OLD KEEPER WHO WAS BORN ON THE LAND AND STILL REMEMBERS ITS STREETS.", { { "PAY 3 PEARLS: A GIFT", X_PEARL, -3, X_GIFT, 1 }, { "REST AT THE FIRE: ALL HEAL 2", X_HEAL, 2, 0, 0 }, { "SAIL ON", 0, 0, 0, 0 } } },
 { 4, "A CHEST", "SOMEBODY HAS LEFT A CHEST ON THE BEACH. IT COULD BE A TRAP.", { { "OPEN IT: +9 PEARLS, OR A BITE", X_BET, 9, 0, 0 }, { "LEAVE IT SHUT", 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 } } },
 { 7, "THE SINGING STONE", "THE VERY FIRST CREW CARVED THEIR DRUM RHYTHMS INTO THIS STONE.", { { "LEARN THEM: ONE HURT, A GIFT", X_ONE, -1, X_GIFT, 1 }, { "COPY THEM TO SELL: +4 PEARLS", X_PEARL, 4, 0, 0 }, { "SAIL ON", 0, 0, 0, 0 } } },
 { 8, "PEOPLE ON THE SAND", "THEIR GIANT SANK. THEY SWAM ASHORE AND NEED YOUR HELP.", { { "SWAP ONE FOR A CREW MEMBER", X_JOIN, 0, 0, 0 }, { "SHARE A MEAL: ALL HEAL 2", X_HEAL, 2, 0, 0 }, { "PAY 3 PEARLS: MEND THE BOAT", X_PEARL, -3, X_HULL, 1 } } } };
/* ------------------------------------------------------------ what is kept */
enum { ST_TITLE, ST_CREW, ST_STORY, ST_HOW, ST_CHART, ST_ARRIVE, ST_FIGHT, ST_DONE, ST_GIFT, ST_VILLAGE, ST_MEET, ST_JOIN, ST_OVER, ST_RELIC, ST_KIT, ST_ACT };
typedef struct { uint32_t seed, rng; uint8_t on, tide, herd, pearls, hull, freed, shops; int8_t col, lane; uint8_t trail[COLS]; Unit crew[CREW]; uint8_t act, won; uint64_t rel; } Run;
typedef struct { uint32_t magic; uint8_t maxtide, wins, best, known, told; Run r; } Save;
static Save s_sv; static Run s_r; static Chart s_c; static Setup s_b;      /* s_b: the battle ahead */
static int s_st, s_sel, s_page, s_back, s_won, s_lost; static float s_t, s_time;
static uint32_t s_fx = 77;
#ifdef MOTE_HOST
static int s_auto;
#endif
static float rf(void) { return (rnd(&s_fx) & 0xFFFF) / 65535.0f; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
#include "sounds.inc"
static void go(int st) { s_st = st; s_t = 0; s_sel = 0; s_page = 0; }
static void save(int on) { s_sv.magic = MAGIC; s_r.on = (uint8_t)on; s_sv.r = s_r; if (mote->save) mote->save(0, &s_sv, sizeof s_sv); }
/* ------------------------------------------------------------ sparks and words in the air */
typedef struct { float x, y, vx, vy, t, g; uint16_t c; } Bit; typedef struct { float x, y, t; char s[14]; uint16_t c; } Word;
static Bit s_bit[110]; static Word s_word[7];
static void bit(float x, float y, float vx, float vy, float t, float g, uint16_t c) { static int n; Bit *b = &s_bit[n = (n + 1) % 110]; b->x = x; b->y = y; b->vx = vx; b->vy = vy; b->t = t; b->g = g; b->c = c; }
static void word(float x, float y, const char *s, uint16_t c) { static int n; Word *w = &s_word[n = (n + 1) % 7]; w->x = x; w->y = y; w->t = 1; strncpy(w->s, s, 13); w->s[13] = 0; w->c = c; }
static void burst(float x, float y, int n, float v, uint16_t c, uint16_t d, float g) { while (n--) { float a = rf() * 6.283f, q = v * (.3f + rf()); bit(x, y, cosf(a) * q, sinf(a) * q - v * .3f, .3f + rf() * .5f, g, n & 1 ? c : d); } }
static char *num(char *b, int v) { char t[8]; int n = 0; char *p = b; if (v < 0) { *p++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *p++ = t[--n]; *p = 0; return b; }
/* ------------------------------------------------------------ the battle on the screen */
#define GX 8
#define GY 14
enum { F_PLAN, F_WALK, F_ACT, F_LOOK, F_PLAY, F_MENU, F_HERD, F_WAY, F_PICK };
enum { A_PLAN, A_ACT, A_TURN, A_ROUND };
static State s_s, s_d, s_p, s_un[9]; static int s_nu; static Log s_log; static int s_f, s_cx, s_cy, s_who, s_nt, s_ti, s_ghost, s_after, s_msel; static uint8_t s_tg[NTARGET], s_path[NCELL], s_from[CREW + 1]; static int s_np; static int8_t s_dist[NCELL];
static int s_pi, s_pe; static float s_pt, s_pd, s_hover; static float s_ax[NU], s_ay[NU], s_lx[NU], s_ly[NU], s_lt[NU], s_fl[NU], s_hop[NU];
static float s_lean, s_pitch, s_leanto, s_pitchto, s_jump, s_shake, s_rip, s_washt, s_clawt, s_mad; static const char *s_say; static float s_sayt;
static uint16_t s_sea[32]; static int s_seag = -1;
static int s_two;      /* T_TWO while the second deed is being aimed */
static float s_peekt, s_dim[NU], s_zt; static uint32_t s_lit; static uint8_t s_z[NSTRIKE]; static int s_zn; static char s_ban[26]; static uint16_t s_banc;      /* how far into a look ahead; who the moment is about; the squares being struck; what is happening, in words */
static float bob(void) { return sinf(s_time * 1.3f) * .8f; }
static void at(float x, float y, float *sx, float *sy) { float bx = (x - 3.5f) * 14, by = (y - 2.5f) * 14, a = s_lean * .19f, c = cosf(a), n = sinf(a), q = 1 - .13f * fabsf(s_pitch); by *= q; *sx = 64 + bx * c - by * n; *sy = 56 + bx * n + by * c + s_pitch * 4 + bob() - s_jump; }
static void tell(const char *s) { s_say = s; s_sayt = 2.2f; }
static void sync(void) { s_d = s_s; for (int i = 0; i < NU; i++) s_ax[i] = s_d.u[i].x, s_ay[i] = s_d.u[i].y, s_hop[i] = 0; }
static void peek(int look) { s_p = s_s; Log *l = g_log; g_log = 0; if (look) { round_foes(&s_p); round_giant(&s_p); } else if (s_nt) crew_act(&s_p, s_who, s_tg[s_ti] | s_two); g_log = l; s_ghost = 1; s_peekt = 0; }
static void play(int after) { s_ban[0] = 0; s_zt = 0; s_after = after; s_f = F_PLAY; s_pi = s_pe = 0; s_pt = s_pd = 0; s_ghost = 0; }
static void log_on(void) { s_log.n = s_log.g = 0; g_log = &s_log; }
static int ready(int i) { const Unit *u = &s_s.u[i]; return u->hp > 0 && !(u->fl & (F_ACTED | F_OVER)); }
static void to_crew(int from) { for (int k = 0; k < CREW; k++) { int i = (from + k) % CREW; if (ready(i)) { s_who = i; s_cx = s_s.u[i].x; s_cy = s_s.u[i].y; return; } } }
static void plan(void) { s_f = F_PLAN; s_ghost = 0; s_hover = 0; int any = 0; for (int i = 0; i < CREW; i++) any |= ready(i); if (any) to_crew(s_who); else { s_f = F_LOOK; peek(1); } }
static void remember(void) { if (s_nu < 9) s_un[s_nu++] = s_s; }
static void fight_begin(void) {
    memset(&s_s, 0, sizeof s_s); g_log = 0; s_b.herd = s_r.herd; s_b.tide = s_r.tide; s_b.rel = s_r.rel; battle_make(&s_s, &s_b, s_r.crew, s_r.rng); sync(); s_nu = 0; s_lean = s_pitch = s_leanto = s_pitchto = s_jump = s_shake = s_rip = s_washt = s_clawt = 0; s_who = 0; s_seag = -1; memset(s_word, 0, sizeof s_word); memset(s_bit, 0, sizeof s_bit); memset(s_lt, 0, sizeof s_lt); memset(s_fl, 0, sizeof s_fl); go(ST_FIGHT); plan();
}
static void end_round(void) { log_on(); s_nu = 0; round_foes(&s_s); round_giant(&s_s); round_next(&s_s); g_log = 0; play(A_ROUND); }
static const char *const GDEED[NMOVE] = { " RESTS", " TILTS", " IS WASHED", " SHAKES", " SHEDS WALLS", " RIPPLES", " CLAWS" };
static void moment(const Ev *e) {      /* what the eye should be on, while a round plays */
    uint32_t b = 1u << e->u; switch (e->e) { case E_STRIKE: if (e->u >= FOE0) { strcpy(s_ban, FOE[s_d.u[e->u].k - K_DROWNED].deed); s_banc = RGB(255, 112, 72); s_lit = b; s_zn = strikes(&s_d, e->u, s_z); s_zt = .6f; for (int i = 0; i < 7; i++) s_word[i].t = 0; } else s_lit |= b; break; case E_GIANT: strcpy(s_ban, GNAME[s_d.giant]); strcat(s_ban, GDEED[e->v]); s_banc = RGB(255, 214, 120); s_lit = ~0u; s_zt = 0; break; case E_SPAWN: strcpy(s_ban, "MORE CLIMB UP"); s_banc = RGB(150, 240, 220); s_lit |= b; break; case E_WALK: if (e->u >= FOE0) { strcpy(s_ban, "THE DROWNED MOVE"); s_banc = RGB(168, 206, 232); for (int i = 0; i < 7; i++) s_word[i].t = 0; } s_lit = ~0u; s_zt = 0; break; case E_TEMPER: case E_BLOCK: case E_GROW: case E_CALL: case E_UNDER: break; default: s_lit |= b; } }
static void ev_begin(const Ev *e) {
    moment(e); float x, y; at(e->x1, e->y1, &x, &y); char b[8]; switch (e->e) {
    case E_STRIKE: if (e->u < CREW && e->v >= T_TWO) { static const uint8_t V2[NCREW + 1] = { 0, S_HOLD, S_GUARD, S_STARTLE, S_DRAG, S_THORNS, S_SLEEP, S_CARRY, S_ROCKET }; int k = s_d.u[e->u].k; float x0, y0; at(e->x0, e->y0, &x0, &y0); sfx(V2[k], .8f); s_lt[e->u] = 1; s_lx[e->u] = s_ly[e->u] = 0; if (k == K_BOMB) { burst(x0, y0, 34, 60, RGB(255, 200, 90), RGB(255, 110, 50), 40); s_shake = .4f; } else if (k == K_GARDEN) burst(x, y - 3, 30, 56, RGB(150, 240, 110), RGB(240, 255, 190), 60); else for (int i = 0; i < 28; i++) { float a = i * .2244f; bit(x0 + cosf(a) * 6, y0 + sinf(a) * 5, cosf(a) * 60, sinf(a) * 50, .4f, 0, k == K_HARPOON ? RGB(230, 196, 130) : k == K_ANCHOR ? RGB(130, 230, 255) : k == K_DRUM ? RGB(255, 180, 90) : k == K_SINGER ? RGB(170, 200, 255) : 0xFFFF); } break; }
        { s_lx[e->u] = (float)(e->x1 - e->x0); s_ly[e->u] = (float)(e->y1 - e->y0); float l = fabsf(s_lx[e->u]) + fabsf(s_ly[e->u]); if (l > 0) s_lx[e->u] /= l, s_ly[e->u] /= l; s_lt[e->u] = 1; int k = s_d.u[e->u].k; { static const uint8_t V[NKIND] = { [K_HARPOON] = S_HARPOON, [K_ANCHOR] = S_ANCHOR, [K_DRUM] = S_DRUM, [K_DIVER] = S_KNIFE, [K_GARDEN] = S_GROW, [K_SINGER] = S_SONG, [K_KITE] = S_WIND, [K_BOMB] = S_BOOM, [K_DROWNED] = S_CLAW, [K_BRUTE] = S_BRUTE, [K_SPIT] = S_SPIT, [K_GNAW] = S_GNAW, [K_LURE] = S_LURE, [K_WARDEN] = S_BRUTE, [K_BONES] = S_BONES, [K_PUFFER] = S_BITE, [K_BOSUN] = S_LEADER, [K_SHELL] = S_SNAP, [K_NET] = S_NET, [K_PIPER] = S_PIPE, [K_HOOKMASTER] = S_LURE, [K_BELL] = S_TOLL, [K_NETQUEEN] = S_NET, [K_POWDER] = S_BOMBS, [K_ADMIRAL] = S_BLADE }; sfx(V[k], .8f); }; if (k == K_BOMB) { burst(x, y, 34, 60, RGB(255, 200, 90), RGB(255, 110, 50), 40); s_shake = .4f; } if (k == K_POWDER) for (int i = 0; i < s_d.nmk; i++) { float X, Y; at(s_d.mk[i] % GW, s_d.mk[i] / GW, &X, &Y); burst(X, Y, 26, 56, RGB(255, 200, 90), RGB(255, 110, 50), 40); s_shake = .5f; } if (k == K_BELL) for (int i = 0; i < 44; i++) { float a = i * .143f; bit(x + cosf(a) * 8, y - 6 + sinf(a) * 7, cosf(a) * 70, sinf(a) * 60, .4f, 0, RGB(255, 224, 120)); } if (k == K_SINGER || k == K_PIPER) burst(x, y, 24, 34, RGB(255, 190, 230), RGB(255, 255, 255), -10); if (k == K_KITE) { int d = e->v - T_WAY; for (int i = 0; i < 26 && d >= 0 && d < 4; i++) bit(x + rf() * 14 - 7, y + rf() * 14 - 7, DX[d] * (70 + rf() * 60), DY[d] * (70 + rf() * 60), .35f, 0, RGB(230, 244, 255)); } if (k == K_HARPOON || k == K_LURE || k == K_HOOKMASTER || k == K_NET) { float x0, y0; at(s_ax[e->u], s_ay[e->u], &x0, &y0); int d = s_d.u[e->u].d; if (k != K_HARPOON && d >= 0) x = x0 + DX[d] * 40, y = y0 + DY[d] * 40; for (int i = 0; i < 22; i++) bit(x0 + (x - x0) * i / 22, y0 + (y - y0) * i / 22 - 3, 0, 0, .22f, 0, RGB(226, 214, 190)); } if (k == K_SPIT) { int d = s_d.u[e->u].d; for (int i = 0; i < 18 && d >= 0; i++) bit(x, y - 4, DX[d] * (120 + i * 9), DY[d] * (120 + i * 9), .4f, 0, RGB(250, 220, 90)); } } break;
    case E_HIT: s_fl[e->u] = 1; num(b, -e->v); word(x, y - 22, b, e->u < CREW ? RGB(255, 130, 100) : RGB(190, 255, 200)); burst(x, y - 5, 8, 34, RGB(255, 120, 90), RGB(255, 230, 170), 60); sfx(e->u < CREW ? S_HURT : S_HIT, .8f); break;
    case E_DIE: burst(x, y - 5, 26, 40, e->u >= FOE0 ? RGB(120, 220, 190) : RGB(255, 200, 120), RGB(210, 250, 240), -20); if (e->u >= HOOK0 && e->u < FOE0 && s_d.u[e->u].k == K_FOLK) { s_d.lost++; word(x, y - 16, "LOST", RGB(255, 130, 100)); sfx(S_HURT, .8f); } else if (e->u >= HOOK0 && e->u < FOE0) { s_shake = .5f; burst(x, y - 8, 30, 70, RGB(255, 220, 120), RGB(255, 140, 60), 90); word(x, y - 16, "FREE!", RGB(255, 220, 120)); sfx(S_FREE, .8f); } else if (e->u >= FOE0) sfx(S_DIE, .7f); break;
    case E_BUMP: s_shake = .2f; { float x0, y0; at(e->x0, e->y0, &x0, &y0); burst((x + x0) / 2, (y + y0) / 2 - 3, 8, 30, 0xFFFF, RGB(255, 230, 160), 0); } sfx(S_BUMP, .8f); break;
    case E_FALL: { s_hop[e->u] = 0; float X, Y; at(s_ax[e->u], s_ay[e->u], &X, &Y); for (int i = 0; i < 26; i++) bit(X + rf() * 12 - 6, Y + 2, rf() * 50 - 25, -30 - rf() * 60, .4f + rf() * .4f, 170, i & 1 ? 0xFFFF : RGB(170, 230, 240)); sfx(S_SPLASH, .8f); if (e->v) num(b, -e->v), word(X, Y - 12, b, 0xFFFF); } break;
    case E_BLOCK: burst(x, y - 4, e->v ? 6 : 18, 36, RGB(230, 210, 190), RGB(150, 130, 130), 90); sfx(S_BLOCK, .7f); break;
    case E_TEMPER: s_mad = 1; if (e->v > 0) sfx(S_ANGER, .8f); break;
    case E_GIANT: s_leanto = s_pitchto = 0; if (e->v == M_TILT) { s_leanto = (float)DX[s_d.md]; s_pitchto = (float)DY[s_d.md]; } if (e->v == M_FALL) { s_leanto = DX[s_d.md] * .5f; s_pitchto = DY[s_d.md] * .5f; } if (e->v == M_RIPPLE) s_rip = 1; if (e->v == M_WASH) { s_washt = 1; sfx(S_WAVE, .9f); } if (e->v == M_CLAW) { s_clawt = 1; } if (e->v == M_TOSS) { s_jump = .01f; s_shake = .8f; } { static const uint8_t V[NMOVE] = { S_SIGH, S_TILT, 0, S_SHAKE, S_SHED, S_RIPPLE, S_PINCH }; if (e->v != M_WASH) sfx(V[e->v], .9f); if (e->v != M_REST && s_d.giant != BOAT) sfx(S_WHALE + s_d.giant, .45f); } break;
    case E_SPAWN: if (s_d.left) s_d.left--; s_ax[e->u] = e->x0; s_ay[e->u] = e->y0; crew_init(&s_d.u[e->u], e->v); s_d.u[e->u].x = e->x0; s_d.u[e->u].y = e->y0; s_d.u[e->u].fl = F_MOVED; s_d.nsp = 0; sfx(S_RISE, .6f); burst(x, y, 16, 26, RGB(90, 190, 180), RGB(200, 250, 240), 20); break;
    case E_NOSPAWN: if (s_d.left && s_d.goal == GOAL_AMBUSH) s_d.left--; word(x, y - 14, "HELD", RGB(170, 255, 230)); sfx(S_STAMP, .7f); break;
    case E_BACK: s_ax[e->u] = e->x0; s_ay[e->u] = e->y0; s_d.u[e->u].fl &= (uint8_t)~F_OVER; burst(x, y, 12, 26, 0xFFFF, RGB(170, 230, 240), 60); break;
    case E_WALK: if (e->u >= FOE0) sfx(S_STEP, .3f); s_leanto = s_pitchto = s_rip = 0; break;
    case E_PULL: s_lx[e->u] = (float)(e->x1 - e->x0); s_ly[e->u] = (float)(e->y1 - e->y0); s_lt[e->u] = 1; s_shake = .5f; burst(x, y - 8, 14, 44, RGB(255, 210, 110), 0xFFFF, 60); sfx(S_HOOK, .8f); break;
    case E_GROW: s_d.g[CELL(e->x1, e->y1)] = (uint8_t)e->v; s_d.bh[CELL(e->x1, e->y1)] = 2; burst(x, y, 10, 22, RGB(160, 240, 130), RGB(230, 255, 190), 10); break;
    case E_CALL: tell(GNAME[e->v]); s_shake = .5f; sfx(S_WHALE + e->v, 1); break;
    case E_HEAL: sfx(S_HEAL, .8f); word(x, y - 14, "+1", RGB(150, 255, 170)); break;
    case E_HOLD: s_d.u[e->u].fl |= F_HELD; word(x, y - 22, "HELD", RGB(240, 210, 150)); break; case E_SAFE: s_d.u[e->u].fl |= F_SAFE; word(x, y - 22, "SAFE", RGB(130, 230, 255)); break; case E_SLEEP: s_d.u[e->u].d = -1; break; case E_TURN: s_d.u[e->u].d = e->v; word(x, y - 22, "TURNS", RGB(255, 200, 120)); break;
    case E_SHELL: word(x, y - 22, "NO HARM", RGB(200, 210, 230)); burst(x, y - 5, 8, 30, 0xFFFF, RGB(160, 180, 210), 60); sfx(S_BLOCK, .7f); break;
    case E_KIND: s_d.u[e->u].k = e->v; s_d.u[e->u].hp = s_d.u[e->u].max = 1; if (e->v == K_BONES) s_d.u[e->u].max = 2; s_d.u[e->u].d = -1; burst(x, y - 3, 12, 34, RGB(244, 236, 216), RGB(150, 140, 160), 90); sfx(e->v == K_PILE || e->v == K_BONES ? S_BONES : S_RISE, .6f); break;
    case E_BURST: burst(x, y - 4, 34, 70, RGB(200, 255, 130), RGB(255, 200, 90), 30); s_shake = .4f; sfx(S_BOOM, .8f); break;
    case E_SAVED: s_d.saved++; burst(x, y - 6, 20, 40, RGB(150, 255, 170), 0xFFFF, -20); word(x, y - 16, "ABOARD", RGB(150, 255, 170)); sfx(S_ABOARD, .8f); break;
    case E_NETTED: s_d.u[e->u].fl |= F_NET; word(x, y - 22, "NETTED", RGB(255, 236, 180)); sfx(S_STUCK, .7f); break;
    case E_PLANT: crew_init(&s_d.u[e->u], K_HOOK); s_ax[e->u] = s_d.u[e->u].x = e->x0; s_ay[e->u] = s_d.u[e->u].y = e->y0; burst(x, y, 20, 50, RGB(255, 214, 120), RGB(180, 120, 60), 80); word(x, y - 20, "A HOOK", RGB(255, 190, 60)); sfx(S_HOOK, .8f); break;
    case E_RELIC: tell(REL[e->v].name); sfx(S_GIFT, .5f); break;
    default: break; }
}
static float ev_len(const Ev *e) { static const float L[] = { .085f, .16f, .3f, .22f, .22f, .12f, .12f, .12f, .55f, .3f, .3f, .3f, .28f, .3f, .3f, .3f, .2f, .5f, .15f, .3f, .3f, .35f, .35f, .3f, .35f, .35f, .35f, .35f, .5f, .25f }; if (e->e == E_STEP && abs(e->x1 - e->x0) + abs(e->y1 - e->y0) > 1) return .3f; if (e->e == E_WALK && e->u < CREW) return .09f * s_np; float slow = 1; if (s_after == A_ROUND) { if (e->e == E_STRIKE) return .62f; if (e->e == E_HIT || e->e == E_DIE || e->e == E_FALL) return .36f; if (e->e == E_STEP) slow = 1.3f; } if (e->e == E_GIANT) return e->v == M_REST ? .7f : e->v == M_CLAW || e->v == M_WASH ? .7f : .6f; return L[e->e] * slow; }
static void ev_end(const Ev *e) {
    Unit *u = &s_d.u[e->u]; switch (e->e) {
    case E_STEP: case E_WALK: s_ax[e->u] = e->x1; s_ay[e->u] = e->y1; u->x = e->x1; u->y = e->y1; s_hop[e->u] = 0; break;
    case E_HIT: u->hp = (int8_t)(u->hp - e->v); break; case E_FALL: if (e->u < CREW || IS_BOSS(u->k)) { u->fl |= F_OVER; u->hp = (int8_t)(u->hp - e->v); if (u->hp <= 0 && e->u >= CREW) u->k = 0; } else u->k = 0; break; case E_SAVED: u->k = 0; break; case E_DIE: if (e->u >= CREW) u->k = 0; else u->hp = 0; break;
    case E_BLOCK: if (!e->v) s_d.g[CELL(e->x1, e->y1)] = G_FLAT; s_d.bh[CELL(e->x1, e->y1)] = (uint8_t)e->v; break; case E_TEMPER: s_d.temper = (uint8_t)(s_d.temper + e->v); break; case E_HEAL: u->hp++; break;
    case E_PULL: { int j = -1; for (int i = HOOK0; i < FOE0; i++) if (s_d.u[i].k && s_d.u[i].x == e->x1 && s_d.u[i].y == e->y1) j = i; if (j >= 0) s_d.u[j].hp = (int8_t)(s_d.u[j].hp - e->v < 0 ? 0 : s_d.u[j].hp - e->v); } break; default: break; }
}
static int deed_begin(void);
static void after(void) {
    sync(); s_leanto = s_pitchto = s_rip = 0; if (s_s.over) { s_won = s_s.over > 0; if (s_f != F_PLAY) return; g_log = 0; for (int i = 0; i < CREW; i++) { Unit *u = &s_r.crew[i]; int h = s_s.u[i].hp + (s_won && s_b.boss ? 3 : 1) + HAS(&s_r, R_FISH); u->hp = (int8_t)(h < 1 ? 1 : h > u->max ? u->max : h); u->fl = 0; } int g = s_s.giant; s_r.rng = s_s.rng; s_lost = 0;
        if (s_won) { s_r.won++; if (g != BOAT) s_r.freed++; if (g < 5) { s_r.herd |= (uint8_t)(1u << g); if (!(s_sv.known >> g & 1)) s_lost = g + 1; s_sv.known |= (uint8_t)(1u << g); } int left = s_s.limit - s_s.round, p = 3 + (left > 3 ? 3 : left < 0 ? 0 : left) + s_s.loot + 3 * HAS(&s_r, R_PURSE) + (g == BOAT) * 2; s_page = p; s_r.pearls = (uint8_t)(s_r.pearls + p > 99 ? 99 : s_r.pearls + p); } else if (s_r.hull) s_r.hull--;
        int p = s_page; go(ST_DONE); s_page = p; sfx(s_won ? S_WON : S_UNDER, 1); return; }
    if (s_after == A_ACT) { if (!deed_begin()) plan(); return; } plan();
}
static void play_step(float dt) {
    s_pt += dt; if (s_pt < s_pd) { float q = s_pt / s_pd; for (int i = s_pi; i < s_pe; i++) { const Ev *e = &s_log.e[i]; if (e->e == E_STEP) s_ax[e->u] = e->x0 + (e->x1 - e->x0) * q, s_ay[e->u] = e->y0 + (e->y1 - e->y0) * q; else if (e->e == E_WALK) { if (e->u < CREW && s_np > 0) { float f = q * s_np; int k = (int)f; f -= k; int a = k ? s_path[k - 1] : CELL(e->x0, e->y0), b = s_path[k < s_np ? k : s_np - 1]; s_ax[e->u] = a % GW + (b % GW - a % GW) * f; s_ay[e->u] = a / GW + (b / GW - a / GW) * f; s_hop[e->u] = 3 * sinf(f * 3.14f); } else { s_ax[e->u] = e->x0 + (e->x1 - e->x0) * ease(q); s_ay[e->u] = e->y0 + (e->y1 - e->y0) * ease(q); s_hop[e->u] = 3 * fabsf(sinf(q * 9)); } } else if (e->e == E_SPAWN) s_hop[e->u] = -12 * (1 - q); } return; }
    for (int i = s_pi; i < s_pe; i++) ev_end(&s_log.e[i]); s_pi = s_pe; if (s_pi >= s_log.n) { after(); return; }
    while (s_pe < s_log.n && s_log.e[s_pe].g == s_log.e[s_pi].g) s_pe++; s_pt = s_pd = 0; for (int i = s_pi; i < s_pe; i++) { ev_begin(&s_log.e[i]); float l = ev_len(&s_log.e[i]); if (l > s_pd) s_pd = l; }
}
#ifdef MOTE_HOST
/* a player for the desk: looks at how the round would end, one of the crew at a time */
#include "../design/judge.h"
static float worth(const State *a) { State s = *a; round_foes(&s); round_giant(&s); return (float)judge(&s); }
static void robot_fight(void) {
    static float w; w += .033f; if (w < .5f) return; w = 0; if (s_f == F_LOOK) { end_round(); return; } if (s_f == F_ACT) { s_f = F_PLAN; s_ghost = 0; }
    int best = -1, bb = -1, bi = -1; float bv = -1e9f; for (int i = 0; i < CREW; i++) { if (!ready(i)) continue; int8_t d[NCELL]; reach(&s_s, i, d); for (int b = 0; b < NCELL; b++) { if (d[b] < 0) continue; State m = s_s; crew_move(&m, i, b); uint8_t q[NTARGET]; int n = targets(&m, i, q); for (int k = -1; k < n; k++) { State x = m; if (k >= 0) crew_act(&x, i, q[k]); float v = worth(&x) - (k < 0 ? 3 : 0); if (v > bv) bv = v, bi = i, bb = b, best = k < 0 ? -1 : q[k]; } } }
    if (bi < 0) { s_f = F_LOOK; peek(1); return; } s_who = bi; remember(); if (bb != CELL(s_s.u[bi].x, s_s.u[bi].y)) { s_np = path_to(&s_s, bi, bb, s_path); log_on(); crew_move(&s_s, bi, bb); } else log_on(); if (best >= 0) crew_act(&s_s, bi, best); else s_s.u[bi].fl |= F_ACTED | F_MOVED; g_log = 0; play(A_PLAN);
}
#endif
typedef struct { uint8_t c, t; } Offer; static Offer s_of[3]; static int s_no, s_left, s_join;
static int s_again; static uint8_t s_or[3]; static int s_nor, s_rleft, s_rgood;      /* what is offered: gifts in s_of, relics in s_or; s_again: the spyglass is still to be used */
static int known(int k);
static uint8_t s_pick[3]; static int s_npick, s_tide;
#include "paint.inc"
static float s_hold[4];
static int dir(const MoteInput *in, float dt) { static const int B[4] = { MOTE_BTN_UP, MOTE_BTN_RIGHT, MOTE_BTN_DOWN, MOTE_BTN_LEFT }; int o = -1; for (int i = 0; i < 4; i++) { if (mote_just_pressed(in, B[i])) { s_hold[i] = 0; o = i; } else if (mote_pressed(in, B[i])) { s_hold[i] += dt; if (s_hold[i] > .32f) { s_hold[i] -= .1f; o = i; } } } return o; }
static void next_target(int d) {      /* the nearest one that way */
    if (s_nt < 2) return; if (s_tg[0] >= T_WAY && s_tg[0] < T_HERE) { for (int i = 0; i < s_nt; i++) if (s_tg[i] == T_WAY + d) s_ti = i; return; } const Unit *u = &s_s.u[s_who]; int t = s_tg[s_ti], x = t < NCELL ? t % GW : u->x + (t < T_HERE ? DX[t - T_WAY] : 0), y = t < NCELL ? t / GW : u->y + (t < T_HERE ? DY[t - T_WAY] : 0), b = -1, bs = 9999;
    for (int i = 0; i < s_nt; i++) { if (i == s_ti) continue; int k = s_tg[i], X = k < NCELL ? k % GW : u->x + (k < T_HERE ? DX[k - T_WAY] : 0), Y = k < NCELL ? k / GW : u->y + (k < T_HERE ? DY[k - T_WAY] : 0), f = (X - x) * DX[d] + (Y - y) * DY[d], s = abs((X - x) * DY[d]) + abs((Y - y) * DX[d]); if (f <= 0) continue; int v = f * 2 + s * 3; if (v < bs) bs = v, b = i; } if (b >= 0) s_ti = b;
}
static void herd_go(int g, int way) { remember(); log_on(); herd_call(&s_s, g, way); g_log = 0; play(A_PLAN); }
static void fight_update(const MoteInput *in, float dt) {
    int A = mote_just_pressed(in, MOTE_BTN_A), B = mote_just_pressed(in, MOTE_BTN_B), d = dir(in, dt); s_hover += dt; if (s_sayt > 0) s_sayt -= dt;
    float k = clampf(dt * 9, 0, 1); s_lean += (s_leanto - s_lean) * k; s_pitch += (s_pitchto - s_pitch) * k; if (s_shake > 0) s_shake -= dt * 1.6f; if (s_washt > 0) s_washt -= dt * 1.5f; if (s_clawt > 0) s_clawt -= dt * 1.4f; if (s_jump > 0) { static float t; t += dt; s_jump = 9 * sinf(t * 7); if (t > .44f) t = 0, s_jump = 0; } if (s_mad > 0) s_mad -= dt; for (int i = 0; i < NU; i++) { if (s_lt[i] > 0) s_lt[i] -= dt * 4; if (s_fl[i] > 0) s_fl[i] -= dt * 5; }
    s_peekt += dt; if (s_zt > 0) s_zt -= dt; for (int i = 0; i < NU; i++) { float to = s_f == F_PLAY && s_after == A_ROUND && !(s_lit >> i & 1); s_dim[i] += (to - s_dim[i]) * clampf(dt * 10, 0, 1); }
    if (s_f == F_PLAY) { static float held; held = mote_pressed(in, MOTE_BTN_A) ? held + dt : 0; play_step(held > .35f ? dt * 2.5f : dt); return; }      /* hold A to hurry */
#ifdef MOTE_HOST
    if (s_auto) { robot_fight(); return; }
#endif
    switch (s_f) {
    case F_PLAN: case F_WALK:
        if (d >= 0) { int x = s_cx + DX[d], y = s_cy + DY[d]; if (x >= 0 && y >= 0 && x < GW && y < GH) { s_cx = x; s_cy = y; s_hover = 0; sfx(S_MOVE, .6f); } }
        if (mote_just_pressed(in, MOTE_BTN_MENU)) { s_f = F_MENU; s_msel = 0; sfx(S_PICK, .5f); break; } if (mote_just_pressed(in, MOTE_BTN_LB)) { card_here(); break; } if (mote_just_pressed(in, MOTE_BTN_RB)) { s_f = F_LOOK; peek(1); sfx(S_PICK, .5f); break; }
        if (s_f == F_PLAN) { if (B) { if (s_nu) { s_s = s_un[--s_nu]; sync(); to_crew(s_who); sfx(S_UNDO, .6f); } break; } if (A) { int j = unit_at(&s_s, s_cx, s_cy); if (j < 0 || j >= CREW) { card_here(); break; } if (!ready(j)) { tell("DONE FOR THIS ROUND"); break; } s_who = j; if (s_s.u[j].fl & F_MOVED) { s_after = A_ACT; if (!deed_begin()) tell("NOTHING TO ACT ON FROM HERE"); } else { reach(&s_s, j, s_dist); s_f = F_WALK; } sfx(S_PICK, .6f); } }
        else { if (B) { s_f = F_PLAN; s_cx = s_s.u[s_who].x; s_cy = s_s.u[s_who].y; break; } if (A) { int c = CELL(s_cx, s_cy); if (s_dist[c] < 0) { tell("TOO FAR"); break; } if (c == CELL(s_s.u[s_who].x, s_s.u[s_who].y)) { if (deed_begin()) sfx(S_PICK, .6f); else { tell("NOTHING TO ACT ON FROM HERE"); s_f = F_PLAN; } break; } remember(); s_np = path_to(&s_s, s_who, c, s_path); log_on(); crew_move(&s_s, s_who, c); g_log = 0; sfx(S_STEP, .5f); play(A_ACT); } } break;
    case F_ACT: if (d >= 0) { int o = s_ti; next_target(d); if (o != s_ti) { peek(0); sfx(S_MOVE, .6f); } } if (mote_just_pressed(in, MOTE_BTN_LB)) { if (s_act) card_open(s_who, 0, s_act); break; } if (B) { s_f = F_PICK; s_ghost = 0; sfx(S_UNDO, .3f); break; } if (A) { remember(); log_on(); crew_act(&s_s, s_who, s_tg[s_ti] | s_two); g_log = 0; play(A_PLAN); } break;
    case F_PICK: if (d == UP || d == DOWN) { int lo = s_ac[0] ? 0 : 1, n = 3 - lo; deed_pick(lo + (s_act - lo + (d == DOWN ? 1 : n - 1)) % n); sfx(S_MOVE, .6f); } if (mote_just_pressed(in, MOTE_BTN_LB)) { card_open(s_who, 0, s_act); break; } if (B) { s_f = F_PLAN; s_cx = s_s.u[s_who].x; s_cy = s_s.u[s_who].y; sfx(S_UNDO, .3f); break; } if (A) { if (!s_nt) { sfx(S_NO, .5f); break; } s_two = s_act == 2 ? T_TWO : 0; s_f = F_ACT; peek(0); sfx(S_PICK, .6f); } break;
    case F_LOOK: if (A) { end_round(); break; } if (B || mote_just_pressed(in, MOTE_BTN_RB)) { int any = 0; for (int i = 0; i < CREW; i++) any |= ready(i); s_f = F_PLAN; s_ghost = 0; if (!any && s_nu) { s_s = s_un[--s_nu]; sync(); } to_crew(s_who); sfx(S_UNDO, .4f); } break;
    case F_MENU: if (d == UP) s_msel = (s_msel + 5) % 6; if (d == DOWN) s_msel = (s_msel + 1) % 6; if (d >= 0) sfx(S_PICK, .3f); if (s_msel == 5 && (A || d == LEFT || d == RIGHT)) { music_turn(d == LEFT ? -1 : 1); break; } if (B || mote_just_pressed(in, MOTE_BTN_MENU)) { s_f = F_PLAN; break; } if (A) { sfx(S_PICK, .6f); if (s_msel == 0) s_f = F_PLAN; else if (s_msel == 1) { if (!s_s.herd) { tell("YOU HAVE NOT FREED A GIANT YET"); s_f = F_PLAN; } else { s_f = F_HERD; s_msel = 0; while (!(s_s.herd >> s_msel & 1)) s_msel++; } } else if (s_msel == 2) { s_back = ST_FIGHT; s_f = F_PLAN; go(ST_KIT); } else if (s_msel == 3) { s_back = ST_FIGHT; s_f = F_PLAN; go(ST_HOW); } else { go(ST_TITLE); } } break;
    case F_HERD: if (d == LEFT || d == RIGHT) { do s_msel = (s_msel + (d == RIGHT ? 1 : 4)) % 5; while (!(s_s.herd >> s_msel & 1)); sfx(S_PICK, .3f); } if (B) { s_f = F_PLAN; break; } if (A) { if (s_msel == WHALE) { s_f = F_WAY; tell("WHICH WAY?"); } else herd_go(s_msel, 0); } break;
    case F_WAY: if (B) { s_f = F_PLAN; break; } if (d >= 0) herd_go(WHALE, d); break;
    default: break; }
}
/* ------------------------------------------------------------ the journey */
static int nx(int col) { return 24 + col * 36; } static int ny(int c, int l) { return 30 + l * 29 + (int)(4 * sinf(c * 2.1f + l * 1.7f)); }
static float s_cam, s_sail; static int s_to;
static int lanes(int *o) { int n = 0, c = s_r.col + 1; for (int l = 0; l < LANES; l++) if (c < COLS && s_c.kind[c][l] && (s_r.col < 0 || (s_c.edge[s_r.col][s_r.lane] >> l & 1))) o[n++] = l; if (!n && c < COLS) for (int l = 0; l < LANES; l++) if (s_c.kind[c][l]) o[n++] = l; return n; }
static void chart_begin(void) { int next = s_r.col >= COLS - 1 && s_r.act < ACTS - 1; if (next) { s_r.act++; s_r.col = -1; s_r.lane = 1; memset(s_r.trail, 0, sizeof s_r.trail); chart_make(s_r.seed, s_r.act, &s_c); s_cam = 0; } save(1); s_sail = -1; if (next || (s_r.act == 0 && s_r.col < 0 && !s_r.won)) { go(ST_ACT); return; } go(ST_CHART); }
static int can(int c, int t) { return gift_open(&s_r.crew[c], t); }
static void offer(void) { s_no = 0; for (int t = 0; t < 300 && s_no < 3; t++) { int c = (int)(rnd(&s_r.rng) % CREW), g = (int)(rnd(&s_r.rng) % NGIFT), dup = 0; if (!can(c, g)) continue; for (int i = 0; i < s_no; i++) dup |= s_of[i].c == c && (s_of[i].t == g || t < 100); if (!dup) s_of[s_no++] = (Offer){ (uint8_t)c, (uint8_t)g }; } }      /* one for each of the three while there is something for each */
static int relic_one(int good) { for (int t = 0; t < 400; t++) { int k = (int)(rnd(&s_r.rng) % NRELIC), w = good ? 4 - REL[k].often : REL[k].often; if (HAS(&s_r, k) || (int)(rnd(&s_r.rng) % 3) >= w) continue; return k; } return -1; }
static void relic_offer(void) { s_nor = 0; for (int t = 0; t < 60 && s_nor < 3; t++) { int k = relic_one(s_rgood), dup = k < 0; for (int i = 0; i < s_nor; i++) dup |= s_or[i] == k; if (!dup) s_or[s_nor++] = (uint8_t)k; } }
static void relic_add(int k) { s_r.rel |= 1ull << k; sfx(S_GIFT, .8f); }
static void gift_begin(int n) { s_left = n; offer(); if (!s_no || !n) { chart_begin(); return; } s_again = HAS(&s_r, R_SPYGLASS); go(ST_GIFT); }
static void relic_begin(int n, int good, int gifts) { s_rleft = n; s_rgood = good; s_left = gifts; relic_offer(); if (!s_nor) { gift_begin(gifts); return; } s_again = HAS(&s_r, R_SPYGLASS); go(ST_RELIC); }
static void give(int i) { Unit *u = &s_r.crew[s_of[i].c]; u->up |= (uint8_t)(1u << s_of[i].t); if (s_of[i].t == 0) u->max++, u->hp++; sfx(S_GIFT, .8f); }
static void heal(int n) { for (int i = 0; i < CREW; i++) { Unit *u = &s_r.crew[i]; int h = u->hp + n; u->hp = (int8_t)(h > u->max ? u->max : h < 1 ? 1 : h); } }
static int stranger(void) { uint32_t open = 7u | (uint32_t)s_sv.known << 3; for (int t = 0; t < 60; t++) { int k = 1 + (int)(rnd(&s_r.rng) % NCREW); if (t < 40 && !(open >> (k - 1) & 1)) continue; if (s_r.crew[0].k != k && s_r.crew[1].k != k && s_r.crew[2].k != k) return k; } return 0; }
/* a village's stalls: 0 rest, 1 and 2 gifts, 3 a relic, 4 mending the boat */
static int stall_price(int i) { return i == 0 ? 0 : i < 3 ? PRICE : i == 3 ? RPRICE : MEND; }
static int stall_open(int i) { return !(s_r.shops >> i & 1) && s_r.pearls >= stall_price(i) && (i == 0 || (i < 3 ? i <= s_no && can(s_of[i - 1].c, s_of[i - 1].t) : i == 3 ? s_nor > 0 : s_r.hull < HULL)); }
static int fight_at(int k) { return k == N_GIANT || k == N_LAND || k == N_ELITE || k == N_BOSS || k == N_AMBUSH; }
static void arrive(void) { int k = s_c.kind[s_r.col][s_r.lane]; if (fight_at(k)) { memset(&s_b, 0, sizeof s_b); stop_setup(&s_c, s_r.act, s_r.col, s_r.lane, &s_b); go(ST_ARRIVE); sfx(s_b.giant == BOAT ? S_WAVE : S_WHALE + s_b.giant, .8f); if (s_b.boss) sfx(S_ROAR, .7f); } else if (k == N_CHEST) relic_begin(1, 0, 0); else if (k == N_VILLAGE) { go(ST_VILLAGE); s_r.shops = 0; offer(); s_rgood = 0; relic_offer(); s_join = stranger(); } else { go(ST_MEET); } }
static int meet(void) { int w = s_c.what[s_r.col][s_r.lane]; return s_c.kind[s_r.col][s_r.lane] == N_SEA ? w % 5 : 5 + w % 5; }
static int s_gifts, s_relics; static const char *s_news;
static void effect(int e, int n) { switch (e) { case X_HEAL: heal(n); s_news = "EVERYONE FEELS BETTER."; break; case X_EACH: heal(n); s_news = "EVERYONE WAS HURT A LITTLE."; break; case X_ONE: { int i = (int)(rnd(&s_r.rng) % CREW); Unit *u = &s_r.crew[i]; if (u->hp > 1) u->hp--; s_news = "SOMEONE WAS HURT."; } break; case X_PEARL: s_r.pearls = (uint8_t)(s_r.pearls + n > 99 ? 99 : s_r.pearls + n); if (n > 0) s_news = "PEARLS!"; break; case X_GIFT: s_gifts = 1; break; case X_RELIC: s_relics = 1; break; case X_HULL: if (s_r.hull < HULL) s_r.hull++; s_news = "YOUR BOAT IS IN GOOD SHAPE."; break; case X_BET: if (rnd(&s_r.rng) & 1) { s_r.pearls = (uint8_t)(s_r.pearls + n > 99 ? 99 : s_r.pearls + n); s_news = "FULL OF PEARLS!"; } else { heal(-1); s_news = "THE CHEST BIT YOU!"; } break; default: break; } }
static int known(int k) { return k <= 3 || (s_sv.known >> (k - 4) & 1); }
static void run_begin(void) { uint32_t seed = (uint32_t)mote->micros() ^ (rnd(&s_fx) << 7) ^ 0x51u; memset(&s_r, 0, sizeof s_r); s_r.seed = seed; s_r.rng = seed * 2654435761u | 1; s_r.tide = (uint8_t)s_tide; s_r.hull = HULL; s_r.col = -1; s_r.lane = 1; for (int i = 0; i < CREW; i++) crew_init(&s_r.crew[i], s_pick[i]); chart_make(seed, 0, &s_c); s_cam = 0; }
static void crew_begin(void) { s_npick = 3; for (int i = 0; i < 3; i++) s_pick[i] = (uint8_t)(i + 1); s_tide = s_sv.maxtide; go(ST_CREW); s_sel = 8; }
static void g_init(void) { syn_start();
    if (!mote->load || mote->load(0, &s_sv, sizeof s_sv) < (int)sizeof s_sv || s_sv.magic != MAGIC) { memset(&s_sv, 0, sizeof s_sv); int got = mote->load ? mote->load(0, &s_sv, sizeof s_sv) : 0; if (got >= 12 && s_sv.magic == MAGIC - 1) memset(&s_sv.r, 0, sizeof s_sv.r); else memset(&s_sv, 0, sizeof s_sv); }      /* a journey from before the three acts cannot be sailed on, but whom and what was won stays */ go(ST_TITLE); s_sel = s_sv.r.on ? 0 : 1;
#ifdef MOTE_HOST
    const char *e; if ((e = getenv("LEVI_AUTO"))) { s_auto = 1; s_fx = (uint32_t)atoi(e) * 2654435761u | 1; } if ((e = getenv("LEVI_KNOWN"))) s_sv.known = (uint8_t)atoi(e); if ((e = getenv("LEVI_GO"))) { int col = 0, what = 0, tide = 0, seed = 1, show = ST_ARRIVE; sscanf(e, "%d,%d,%d,%d,%d", &show, &col, &what, &seed, &tide); for (int i = 0; i < 3; i++) s_pick[i] = (uint8_t)(i + 1); if ((e = getenv("LEVI_CREW"))) { int a = 1, b = 2, c = 3; sscanf(e, "%d,%d,%d", &a, &b, &c); s_pick[0] = (uint8_t)a; s_pick[1] = (uint8_t)b; s_pick[2] = (uint8_t)c; } s_tide = tide; run_begin(); s_r.rng = (uint32_t)seed * 2654435761u | 1; chart_make((uint32_t)seed, 0, &s_c); if ((e = getenv("LEVI_ACT"))) s_r.act = (uint8_t)atoi(e), chart_make((uint32_t)seed, s_r.act, &s_c); if ((e = getenv("LEVI_REL"))) s_r.rel = strtoull(e, 0, 16); if ((e = getenv("LEVI_UP"))) for (int i = 0; i < CREW; i++) s_r.crew[i].up = (uint8_t)strtol(e, 0, 16); s_r.pearls = 9; if ((e = getenv("LEVI_HERD"))) s_r.herd = (uint8_t)atoi(e), s_r.freed = 2; col = col > COLS - 1 ? COLS - 1 : col; s_r.col = (int8_t)col; s_r.lane = 1; s_cam = (float)(col * 36 - 30); int elite = 0, boss = 0; if ((e = getenv("LEVI_ELITE"))) elite = atoi(e); if ((e = getenv("LEVI_BOSS"))) boss = atoi(e); if (show == ST_FIGHT || show == ST_ARRIVE || show == ST_DONE) { s_c.kind[col][1] = what == LAND ? N_LAND : boss ? N_BOSS : elite ? N_ELITE : what == BOAT ? N_AMBUSH : N_GIANT; s_c.boss = (uint8_t)(what == LAND ? K_ADMIRAL : boss ? K_HOOKMASTER + boss - 1 : 0); int goal = what == BOAT ? GOAL_AMBUSH : boss ? GOAL_BOSS : (e = getenv("LEVI_GOAL")) ? atoi(e) : 0; s_c.what[col][1] = (uint8_t)(what | goal << 4); memset(&s_b, 0, sizeof s_b); stop_setup(&s_c, s_r.act, col, 1, &s_b); } else if (show != ST_CHART) s_c.what[col < 0 ? 0 : col][1] = (uint8_t)what; if (show == ST_FIGHT) fight_begin(); else if (show == ST_VILLAGE) { s_c.kind[col][1] = N_VILLAGE; arrive(); } else if (show == ST_GIFT) gift_begin(1); else if (show == ST_RELIC) relic_begin(1, what, 0); else if (show == ST_MEET) { s_c.kind[col][1] = what > 4 ? N_ISLE : N_SEA; go(show); } else if (show == ST_CHART) { chart_begin(); } else if (show == ST_DONE) { s_s.giant = (uint8_t)what; s_won = tide < 9; go(show); s_page = 6; } else if (show == ST_OVER) { s_won = tide < 9; go(show); } else go(show); }
#endif
}
#ifdef MOTE_HOST
static void text_tour(void);
static int s_ra, s_rd = -1;
static void robot(void) { static float w; w += .033f; s_ra = 0; s_rd = -1; if (w < .9f) return; w = 0; if (s_st == ST_GIFT || s_st == ST_ARRIVE || s_st == ST_DONE || s_st == ST_STORY || s_st == ST_OVER || s_st == ST_TITLE || s_st == ST_JOIN || s_st == ST_HOW || s_st == ST_RELIC || s_st == ST_ACT || s_st == ST_KIT) s_ra = 1; else if (s_st == ST_CREW) { s_sel = 8; s_ra = 1; } else if (s_st == ST_CHART) { if (rnd(&s_fx) & 1) s_rd = DOWN; else s_ra = 1; } else if (s_st == ST_VILLAGE || s_st == ST_MEET) { if (rnd(&s_fx) % 3) s_rd = DOWN; else s_ra = 1; } }
#endif
static void g_update(float dt) {
#ifdef MOTE_HOST
    int fast = s_auto && getenv("LEVI_FAST") ? 40 : 1; static int depth; if (fast > 1 && !depth) { depth = 1; for (int i = 1; i < fast; i++) g_update(dt); depth = 0; }
#endif
#ifdef MOTE_HOST
    { const char *w = getenv("LEVI_WIDE"); if (w && *w == '2') { s_tbon = 1; s_tbn = 0; snprintf(s_tbw, sizeof s_tbw, "play, screen %d step %d", s_st, s_f); } else if (w) text_tour(); }
#endif
    const MoteInput *in = mote->input(); s_t += dt; s_time += dt; sfx_tick(dt); { static float lap; if ((lap -= dt) < 0) { lap = 4.5f + rf() * 4; if (s_st == ST_TITLE || s_st == ST_ARRIVE || s_st == ST_CHART) sfx(S_LAP, .35f); } }      /* the sea against the boat, at no fixed beat */ for (int i = 0; i < 110; i++) { Bit *b = &s_bit[i]; if (b->t > 0) { b->t -= dt; b->x += b->vx * dt; b->y += b->vy * dt; b->vy += b->g * dt; } } for (int i = 0; i < 7; i++) if (s_word[i].t > 0) s_word[i].t -= dt * 1.1f, s_word[i].y -= dt * 11;
#ifdef MOTE_HOST
    { static int once; const char *e = getenv("LEVI_CARD"); if (e && !once && s_st == ST_FIGHT && s_time > .6f) { int k = 0, p = 0; sscanf(e, "%d,%d", &k, &p); once = 1; if (IS_CREW(k)) card_open(-1, k, p); else if (IS_FOE(k)) { s_s.u[FOE0].k = (int8_t)k; card_open(FOE0, 0, p); } else { if (k < 2) s_s.mv = (uint8_t)p; card_open(C_GIANT, 0, k); } } }      /* a kind and a page; 0,move or 1,move: the giant */
#endif
    if (s_card) { card_update(in, dt); return; }
    if (s_st == ST_FIGHT) { fight_update(in, dt); return; } int A = mote_just_pressed(in, MOTE_BTN_A), B = mote_just_pressed(in, MOTE_BTN_B), d = dir(in, dt);
#ifdef MOTE_HOST
    if (s_auto) { robot(); A = s_ra; if (s_rd >= 0) d = s_rd; }
#endif
    int u = d == UP, dn = d == DOWN; if (s_t < .15f) A = B = 0;
    switch (s_st) {
    case ST_TITLE: if (u || dn) { s_sel = (s_sel + (dn ? 1 : 2)) % 3; if (!s_sv.r.on && !s_sel) s_sel = dn ? 1 : 2; sfx(S_PICK, .4f); } if (A) { sfx(S_PICK, .7f); if (s_sel == 0) { s_r = s_sv.r; chart_make(s_r.seed, s_r.act, &s_c); s_cam = (float)(s_r.col * 36 - 30); chart_begin(); } else if (s_sel == 1) crew_begin(); else { s_back = ST_TITLE; go(ST_HOW); } } break;
    case ST_CREW: if (mote_just_pressed(in, MOTE_BTN_LB) && s_sel < 8 && known(s_sel + 1)) { card_open(-1, s_sel + 1, 0); break; } if (d >= 0) { sfx(S_PICK, .35f); if (s_sel == 8) { if (u) s_sel = 5; if (d == LEFT && s_tide) s_tide--; if (d == RIGHT && s_tide < s_sv.maxtide) s_tide++; } else { if (d == LEFT) s_sel = (s_sel & 4) | ((s_sel + 3) & 3); if (d == RIGHT) s_sel = (s_sel & 4) | ((s_sel + 1) & 3); if (u && s_sel > 3) s_sel -= 4; if (dn) s_sel = s_sel < 4 ? s_sel + 4 : 8; } }
        if (B) go(ST_TITLE), s_sel = 1; if (A) { if (s_sel == 8) { if (s_npick == 3) { run_begin(); if (s_sv.told) chart_begin(); else go(ST_STORY); sfx(S_GIFT, .6f); } else sfx(S_NO, .5f); } else { int k = s_sel + 1, w = -1; for (int i = 0; i < s_npick; i++) if (s_pick[i] == k) w = i; if (w >= 0) { for (int i = w; i < s_npick - 1; i++) s_pick[i] = s_pick[i + 1]; s_npick--; sfx(S_UNDO, .5f); } else if (known(k) && s_npick < 3) { s_pick[s_npick++] = (uint8_t)k; sfx(S_GIFT, .4f); } else sfx(S_NO, .5f); } } break;
    case ST_STORY: if (A) { sfx(S_PICK, .5f); if (++s_page > 2) { s_back = ST_CHART; go(ST_HOW); } else s_t = 0; } break;
    case ST_HOW: if (d == LEFT && s_page) s_page--, sfx(S_PICK, .4f); if (A || d == RIGHT) { sfx(S_PICK, .5f); if (++s_page > 5) { s_page = 0; B = 1; } } if (B) { s_sv.told = 1; if (s_back == ST_CHART) chart_begin(); else { int f = s_back; go(f); if (f == ST_TITLE) s_sel = 2; } } break;
    case ST_CHART: { int o[LANES], n = lanes(o); float to = clampf((float)(nx(s_r.col < 0 ? 0 : s_r.col) - 42), 0, (float)(nx(COLS - 1) - 98)); if (s_sail < 0) s_cam += (to - s_cam) * clampf(dt * 5, 0, 1); if (s_sail >= 0) { s_sail += dt * .9f; if (s_sail >= 1) { s_r.col++; s_r.lane = (int8_t)s_to; s_r.trail[s_r.col] = (uint8_t)(s_to + 1); arrive(); } break; } if (s_sel >= n) s_sel = 0; if ((u || dn) && n > 1) { s_sel = (s_sel + (dn ? 1 : n - 1)) % n; sfx(S_PICK, .4f); } if (A && n) { s_to = o[s_sel]; s_sail = 0; sfx(S_WAVE, .6f); } if (mote_just_pressed(in, MOTE_BTN_LB) && s_sail < 0) { s_back = ST_CHART; go(ST_KIT); break; } if (B) { go(ST_TITLE); s_sel = 0; } } break;
    case ST_ARRIVE: if (A && s_t > .8f) { sfx(S_PICK, .6f); fight_begin(); } break;
    case ST_DONE: if (A && s_t > 1.2f) { sfx(S_PICK, .6f); int land = s_s.giant == LAND, k = s_c.kind[s_r.col][s_r.lane]; if (land || !s_r.hull) { s_won = land && s_won; if (s_won) { s_sv.wins++; if (s_r.tide == s_sv.maxtide && s_sv.maxtide < TIDES) s_sv.maxtide++; } if (s_r.freed > s_sv.best) s_sv.best = s_r.freed; save(0); go(ST_OVER); } else if (s_won) { if (k == N_ELITE || k == N_BOSS) relic_begin(1, k == N_BOSS, 1); else gift_begin(1); } else chart_begin(); } break;
    case ST_ACT: if (A && s_t > .6f) { sfx(S_PICK, .5f); go(ST_CHART); } break;
    case ST_RELIC: if (d == LEFT || d == RIGHT) { s_sel = (s_sel + (d == RIGHT ? 1 : s_nor - 1)) % s_nor; sfx(S_PICK, .4f); } if (B && s_again) { s_again = 0; relic_offer(); s_t = 0; sfx(S_UNDO, .5f); break; } if (A && s_t > .5f) { relic_add(s_or[s_sel]); if (s_left) gift_begin(s_left); else chart_begin(); } break;
    case ST_KIT: { int n = 0; for (int k = 0; k < NRELIC; k++) n += HAS(&s_r, k); if (n) { if (d == LEFT) s_sel = (s_sel + n - 1) % n; if (d == RIGHT) s_sel = (s_sel + 1) % n; if (dn && s_sel + 8 < n) s_sel += 8; if (u && s_sel > 7) s_sel -= 8; if (d >= 0) sfx(S_PICK, .4f); } if (A || B || mote_just_pressed(in, MOTE_BTN_LB)) { int f = s_back; go(f); sfx(S_UNDO, .4f); } } break;
    case ST_GIFT: if (B && s_again) { s_again = 0; offer(); s_t = 0; sfx(S_UNDO, .5f); break; } if (mote_just_pressed(in, MOTE_BTN_LB)) { card_gift(s_sel); break; } if (d == LEFT || d == RIGHT) { s_sel = (s_sel + (d == RIGHT ? 1 : s_no - 1)) % s_no; sfx(S_PICK, .4f); } if (A && s_t > .5f) { give(s_sel); if (--s_left > 0) gift_begin(s_left); else chart_begin(); } break;
    case ST_VILLAGE: { int n = 7; if (mote_just_pressed(in, MOTE_BTN_LB) && s_sel > 0 && s_sel < 3 && s_sel <= s_no) { card_gift(s_sel - 1); break; } if (u || dn) { s_sel = (s_sel + (dn ? 1 : n - 1)) % n; sfx(S_PICK, .35f); } if (!A) break; if (s_sel == 6) { sfx(S_PICK, .5f); chart_begin(); break; } if (s_sel == 5) { if (s_join) { s_back = ST_CHART; go(ST_JOIN); sfx(S_PICK, .5f); } break; }
        if (!stall_open(s_sel)) { sfx(S_NO, .5f); break; } s_r.pearls = (uint8_t)(s_r.pearls - stall_price(s_sel)); s_r.shops |= (uint8_t)(1u << s_sel); if (s_sel == 0) heal(2), sfx(S_SONG, .6f); else if (s_sel < 3) give(s_sel - 1); else if (s_sel == 3) relic_add(s_or[0]); else s_r.hull++, sfx(S_GIFT, .6f); } break;
    case ST_MEET: { int m = meet(), n = 0; while (n < 3 && MEET[m].o[n].label) n++; if (s_page) { if (A && s_t > .3f) { if (s_relics) { s_relics = 0; relic_begin(1, 0, 0); } else if (s_gifts) { s_gifts = 0; gift_begin(1); } else chart_begin(); } break; } if (u || dn) { s_sel = (s_sel + (dn ? 1 : n - 1)) % n; sfx(S_PICK, .35f); } if (A) { int e = MEET[m].o[s_sel].e1, k = MEET[m].o[s_sel].n1; if (e == X_PEARL && k < 0 && s_r.pearls < -k) { sfx(S_NO, .6f); break; } if (!e) { sfx(S_PICK, .5f); chart_begin(); break; } if (e == X_JOIN) { s_join = stranger(); go(ST_JOIN); break; } s_news = "YOU SAIL ON."; s_gifts = s_relics = 0; effect(e, k); effect(MEET[m].o[s_sel].e2, MEET[m].o[s_sel].n2); sfx(S_SONG, .5f); s_page = 1; s_t = 0; } } break;
    case ST_JOIN: if (mote_just_pressed(in, MOTE_BTN_LB)) { card_open(-1, s_join, 0); break; } if (u || dn) { s_sel = (s_sel + (dn ? 1 : 3)) % 4; sfx(S_PICK, .35f); } if (A || B) { if (A && s_sel < 3) { Unit n; crew_init(&n, s_join); s_r.crew[s_sel] = n; sfx(S_GIFT, .6f); } chart_begin(); } break;
    case ST_OVER: if (A && s_t > 1.5f) { go(ST_TITLE); s_sel = 1; } break;
    default: break; }
}
#include "screens.inc"
#ifdef MOTE_HOST
#include "text_tour.inc"
#endif
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Leviathan", "austinio7116");
MOTE_GAME_VERSION("0.9.0");
