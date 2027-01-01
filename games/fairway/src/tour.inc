/* The roguelike. A run goes through four worlds. Each is a made-up course with a map of paths; at every stop there is a match, a game of skill, a shop, an event or a famous hole, and at the top a boss.
 * Lose a match and the run is over. The sixty-four things (tour.h) are found on the way: a few in the first world, more kinds in each one after it, and the rare ones seldom.
 * What a thing does: to a ball or the ground in magic.inc; to clubs in gear(); to scores and money in here. */
#include "tour.h"
#pragma GCC push_options
#pragma GCC optimize("O2")
#include "rival.inc"
#pragma GCC pop_options
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "face.inc"
#pragma GCC pop_options
#define NWORLD 4
#define ROWS 6
#define COLS 4
#define NEVENT 14
enum { N_NONE, N_MATCH, N_RIVAL, N_SKILL, N_EVENT, N_SHOP, N_FAMOUS, N_REST, N_BOSS, N_SKINS };
enum { G_MATCH, G_PIN, G_LONG, G_PUTTS, G_BOARDS, G_FAMOUS };      /* what is being played */
enum { READY = 1, USED = 2, LENT = 4, TWICE = 8 };
static struct { uint32_t magic, seed; uint8_t on, world, row, col, stage, type, game, hole, nholes, set, level, xp, lv[3], snow, hot, glass, early, fly, best, runs, wins, cost, went[8]; int8_t up; uint8_t wide; int16_t money; uint8_t have[NITEM]; uint16_t foe; } R;      /* row: the next one to choose in; stage: 0 on the map, 1 in the middle of a stop */
#define RMAGIC 0x52554e32u
typedef struct { float x, y; int st, tee, done; } Side;
static Side s_sd[2]; static int s_first, s_msel, s_list[NITEM], s_nlist, s_all, s_pick3[3], s_npick, s_pickfor, s_shot, s_gscore, s_gbest, s_bet, s_dog, s_rabbit, s_penal, s_flagged, s_result, s_stolen, s_nboards, s_event, s_evdone, s_trickon; static uint32_t s_arm; static uint8_t s_fly[8], s_nfly; static int s_from_col; static int s_steer;
static struct { float x, y; uint8_t up; } s_board[3]; static Ball s_more[2]; static int s_nmore; static uint8_t s_node[ROWS][COLS], s_way[ROWS][COLS]; static uint16_t s_face[FACE * FACE]; static uint32_t s_faceof; static float s_cx, s_cy, s_endx, s_endy, s_shake; static int s_place, s_note; static Skill s_skill; static float s_foelong; static uint8_t s_trick; static char s_foename[24], s_matename[2][24]; static uint16_t s_mateface[2]; static Skill s_mateskill; static float s_matelong; /* in pairs: the partner of the player, and of the other one */ static int cup_four(void); static const char *s_line1, *s_line2; static int s_won, s_buy[3]; static Wind s_wbase; static struct { int16_t x, y; } s_path[80]; static int s_npath;
static float s_grav0 = GRAV; static uint8_t s_inhole; static void hold_save(void);
static uint32_t hashr(int a, int b) { return mixup(R.seed * 31u + (uint32_t)a * 7919u + (uint32_t)b * 104729u + R.world * 65537u); }
static int have(int i) { return R.have[i] != 0; }
/* ---- worlds, opponents, bosses */
enum { TR_NONE, TR_LONG, TR_FIRE, TR_SKIP, TR_HOME, TR_WIND, TR_FLAG, TR_STEAL, TR_PUTT, TR_UP, TR_ICE, TR_ALL, NTRICK };
static const char *const TRICK[NTRICK] = { "", "HITS IT 15% FURTHER", "ITS BALLS BURN THROUGH TREES", "ITS BALLS SKIP OVER WATER", "ITS BALLS BEND TO THE FLAG", "THE WIND IS AGAINST YOU", "MOVES THE FLAG AS YOU PLAY", "TAKES ONE OF YOUR POWERS", "HOLES EVERY SHORT PUTT", "STARTS ONE UP", "FREEZES ALL THE WATER", "A NEW TRICK ON EVERY HOLE" };
static const struct { const char *name, *says1, *says2; uint16_t face; uint8_t world, holes, trick; } BOSS[7] = {
    { "THE HEAD GREENKEEPER", "THOSE FLAGS ARE MINE.", "I PUT THEM WHERE I LIKE.", 18, 0, 3, TR_FLAG }, { "THE CLUB SECRETARY", "NOBODY GETS PAST ME", "WITHOUT A TIE.", 24, 0, 3, TR_UP },
    { "THE STORM CAPTAIN", "HEAR THAT WIND?", "IT WORKS FOR ME.", 16, 1, 6, TR_WIND }, { "THE ICE WARDEN", "WATER IS ONLY A ROAD", "THAT HAS NOT FROZEN.", 10, 1, 6, TR_ICE },
    { "THE CONJURER", "PICK A FLAG. ANY FLAG.", "MY BALL KNOWS THE WAY.", 45, 2, 9, TR_HOME }, { "THE DUCHESS OF SAND", "TREES? WHAT TREES?", "", 34, 2, 9, TR_FIRE },
    { "THE OLD CHAMPION", "EIGHTEEN HOLES.", "SHOW ME ALL YOU HAVE.", 25, 3, 18, TR_ALL } };
static const char *const WORLDN[NWORLD] = { "THE HOME COURSES", "THE COAST", "THE FAR SOUTH", "THE MOUNTAINS" };
static int land_of(int w) { static const uint8_t L[NWORLD][4] = { { 0, 2, 7, 11 }, { 1, 5, 8, 1 }, { 4, 10, 5, 4 }, { 6, 9, 3, 6 } }; static const uint8_t M[NWORLD][5] = { { 0, 2, 7, 11, 12 }, { 1, 5, 8, 13, 15 }, { 4, 10, 5, 4, 15 }, { 6, 9, 3, 6, 14 } }; return R.wide ? M[w][hashr(1, 1) % 5] : L[w][hashr(1, 1) % 4]; }
static int boss_of(void) { return R.world == 3 ? 6 : R.world * 2 + (int)(hashr(2, 2) & 1); }
static void portrait(uint32_t n) { if (s_faceof != n) { face(s_face, n); s_faceof = n; } }
static int s_stripof; static void strip_of(const uint8_t *who, int mark) { s_stripof = mark; for (int k = 0; k < 4; k++) { portrait(who[k]); for (int j = 0; j < 20; j++) for (int i = 0; i < 20; i++) { const uint16_t *q = &s_face[j * 2 * FACE + i * 2]; s_strip[k * 400 + j * 20 + i] = half(half(q[0], q[1]), half(q[FACE], q[FACE + 1])); } } }
static const char *const LAST[32] = { "FENN", "HOLLOWAY", "MARSH", "QUILL", "TARN", "BRAMLEY", "OSTLER", "PENHALLOW", "ROOK", "SEDGE", "THORNE", "VANE", "WINTLE", "YARROW", "ASHDOWN", "BIRKETT", "CASK", "DRUMMOND", "EVERLY", "FROST", "GARLAND", "HARKER", "INCE", "JESSOP", "KETTLE", "LORNE", "MALLOW", "NETTLE", "ORMEROD", "PIKE", "RUSK", "SPARROW" };
static void foe_make(void) {      /* who waits at this stop */
    s_line1 = s_line2 = ""; const float w = R.world; if (R.type == N_BOSS) { const int b = boss_of(); char *p = add(s_foename, ""); for (const char *q = BOSS[b].name; *q && p < s_foename + 23; q++) *p++ = *q; *p = 0; s_line1 = BOSS[b].says1; s_line2 = BOSS[b].says2; s_trick = BOSS[b].trick; s_skill = (Skill){ .046f - .006f * w, .38f - .06f * w }; s_foelong = 1.02f + .07f * w; R.foe = BOSS[b].face; return; }
    const uint32_t h = hashr(R.row * 8 + R.col, 50); R.foe = (uint16_t)(100 + h % 60000); char *p = s_foename; *p++ = (char)('A' + (h >> 16) % 23); *p++ = '.'; *p++ = ' '; add(p, LAST[h >> 21 & 31]); const int hard = R.type == N_RIVAL; s_trick = TR_NONE; if (hard) { static const uint8_t T[8] = { TR_LONG, TR_FIRE, TR_SKIP, TR_PUTT, TR_STEAL, TR_UP, TR_WIND, TR_HOME }; s_trick = T[(h >> 11) % (R.world ? 8 : 6)]; }
    s_skill = (Skill){ .060f - .006f * w - .001f * R.row - (hard ? .010f : 0), .56f - .07f * w - .01f * R.row - (hard ? .10f : 0) }; s_foelong = .94f + .06f * w + (hard ? .03f : 0) + (s_trick == TR_LONG ? .15f : 0); }
static NOINL void map_make(void) {      /* walkers go up from the bottom; where they tread there is a way */
    memset(s_node, 0, sizeof s_node); memset(s_way, 0, sizeof s_way); for (int w = 0; w < 4; w++) { int c = (int)(hashr(w, 100) % COLS); if (w == 1 && c == (int)(hashr(0, 100) % COLS)) c = (c + 2) % COLS; for (int r = 0; r < ROWS; r++) { s_node[r][c] = N_MATCH; if (r == ROWS - 1) break; int d = (int)(hashr(w * 16 + r, 101) % 3) - 1; if (c + d < 0 || c + d >= COLS) d = 0; if (d > 0 && s_way[r][c + 1] & 1) d = 0; if (d < 0 && s_way[r][c - 1] & 4) d = 0; s_way[r][c] |= 1 << (d + 1); c += d; } }
    for (int r = 1; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (s_node[r][c]) { const int u = (int)(hashr(r * 8 + c, 102) % 100); int t = u < 24 ? N_MATCH : u < 37 ? N_SKINS : u < 51 ? N_SKILL : u < 67 ? N_EVENT : u < 78 ? N_SHOP : u < 89 ? N_FAMOUS : N_RIVAL; if (t == N_RIVAL && r < 2) t = N_SKILL; if (r == ROWS - 1) t = u < 50 ? N_SHOP : N_REST; if (r == 3 && t == N_SHOP) t = N_RIVAL;
        for (int k = -1; k <= 1; k++) if (c + k >= 0 && c + k < COLS && s_way[r - 1][c + k] >> (1 - k) & 1 && s_node[r - 1][c + k] == t && t != N_MATCH && r != ROWS - 1) t = t == N_SKILL ? N_EVENT : N_MATCH; s_node[r][c] = (uint8_t)t; }
#ifdef MOTE_HOST
    if (getenv("FW_NODE")) for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (s_node[r][c]) s_node[r][c] = (uint8_t)atoi(getenv("FW_NODE"));
#endif
    }
static int open_(int c) { return c >= 0 && c < COLS && (R.row >= ROWS ? c == R.col : s_node[R.row][c] && (!R.row || (c - R.col >= -1 && c - R.col <= 1 && s_way[R.row - 1][R.col] >> (c - R.col + 1) & 1))); }
static int game_at(int r, int c) { return G_PIN + (int)(hashr(r * 8 + c, 66) % 4); }
static int event_at(int r, int c) {
#ifdef MOTE_HOST
    if (getenv("FW_EVENT")) return atoi(getenv("FW_EVENT"));
#endif
    int n = 0; for (int i = 0; i < r * COLS + c; i++) n += s_node[i / COLS][i % COLS] == N_EVENT; return 1 + (int)((hashr(5, 5) % NEVENT + (uint32_t)n * 3) % NEVENT); }      /* never the same one twice in a world */
/* ---- what is carried */
/* tournaments (comp.inc) use the matches and games of skill below, without cards, money or tricks: s_cm says so. s_bk: which board is shown. s_pm: the partners' scores on this hole when two play two, else 99 */
static void aw_match_hole(int won, int up), aw_match(int won, int sk), aw_card(int i), aw_worlds(int w), aw_prize(int pos); static uint8_t s_awbuys; static void aw_power(void), aw_stop(void), aw_extra(void), aw_low(void);
static int s_bk, s_cm, s_pm[2] = { 99, 99 }; static void cm_save(void); static void cm_over(int won); static void cm_end(void); static int cm_hole(int i); static void partners(void); static int cm_shared(void), cm_cup(void), cm_count(int won), cm_left(int left), friendly(int rule), s_gamenow;
static int run_on(void) { return R.on; }
/* skins: a match for money. Each hole is worth so much, and a tied one is added to the next. R.up counts the holes carried over, for nobody can win or lose the stop itself */
static void mc_hole(int won), pg_turn(int d); static int s_skin; static int skins(void) { return !s_cm && R.type == N_SKINS; } static int skin_worth(void) { return (20 + 10 * R.world) * (1 + R.up); }
static void rsave(void) { if (s_inhole) hold_save(); if (s_cm) { cm_save(); return; } R.magic = RMAGIC; mote->save(1, &R, sizeof R); }
static const struct { const char *name; float far, mark, calm; } CLUBSET[5] = { { "HIRED CLUBS", 1, 0, 0 }, { "STEEL SET", 1.02f, .08f, 0 }, { "FORGED SET", 1.04f, .16f, .02f }, { "TOUR SET", 1.06f, .24f, .04f }, { "FITTED SET", 1.08f, .32f, .06f } };
static void gear(int who) {      /* the clubs of whoever plays next */
    float all = 1; s_mark = s_calm = 1; if (who || s_mate) all = who ? s_foelong : s_matelong; else { all = CLUBSET[R.set].far + .02f * R.lv[0];      /* everything that makes the clubs longer is added up, never multiplied */
        s_mark = 1 + .22f * R.lv[1] + CLUBSET[R.set].mark; s_calm = 1 - .07f * R.lv[2] - CLUBSET[R.set].calm; if (s_calm < .6f) s_calm = .6f; if (have(I_GRANDAD)) { all -= .08f; s_mark *= 2; } if (have(I_DEVIL)) all += .3f; if (have(I_SNOWBALL)) all += .03f * (R.snow > 5 ? 5 : R.snow); }
    for (int i = 0; i < NCLUB; i++) s_ck[i] = all; if (!who && have(I_GLASS)) s_ck[DRIVER] += .25f; if (!who && have(I_HOCKEY)) s_ck[I3] *= .94f; s_ck[PUTTER] = 1; set_bag(who || s_mate ? BAG14 : my_bag() | (have(I_HOCKEY) ? B_(I3) : 0) | (have(I_GLASS) || have(I_THUNDER) ? B_(DRIVER) : 0)); MG.lipin = !who && have(I_BALM); if (MG.lipin) MG.on = 1; }
static void recharge(int most) { for (int i = 0; i < NITEM && most; i++) if (ITEM[i].type <= TB_HOLE && R.have[i] & USED && !(R.have[i] & LENT)) { R.have[i] = READY; most--; } }
static void gain(int i) { if (ITEM[i].type == TB_CADDY) for (int k = 0; k < NITEM; k++) if (ITEM[k].type == TB_CADDY) R.have[k] = 0; if (ITEM[i].type == TB_CLUB && (i == I_THUNDER || i == I_GLASS)) R.have[I_THUNDER] = R.have[I_GLASS] = 0; if (i == I_GLASS) R.glass = 0; R.have[i] = READY; aw_card(i); }
/* one thing not yet owned: how rare it may be depends on the world and the luck of the stop. kind: -1 anything but curses, else a type */
static int draw_item(int luck, int kind, const int *no, int nno) { float w[NITEM], all = 0; for (int i = 0; i < NITEM; i++) { const Item *q = &ITEM[i]; w[i] = 0; if (R.have[i] || q->world > R.world || (kind < 0 ? q->type == TB_CURSE : q->type != kind)) continue; int skip = 0; for (int k = 0; k < nno; k++) if (no[k] == i) skip = 1; if (skip) continue; w[i] = q->rare == COMMON ? 60 - 12 * luck : q->rare == UNCOMMON ? 26 + 6 * luck : 5 + 5 * luck + 2 * R.world; if (w[i] < 4) w[i] = 4; if (q->world == R.world && R.world) w[i] *= 1.6f; all += w[i]; }
    if (all <= 0) return -1; float r = rf() * all; for (int i = 0; i < NITEM; i++) if (w[i] > 0) { if (r < w[i]) return i; r -= w[i]; } return -1; }
static void earn(int m) { R.money = (int16_t)CL(R.money + m, 0, 9999); }
static void note(const char *t, uint16_t c) { say(t, c, 1.6f); }
/* ---- going from place to place */
#pragma GCC push_options
#pragma GCC optimize("O2")
#include "map.inc"
#pragma GCC pop_options
static void look_at(float *x, float *y) { if (s_go > .22f) { const Pt b = along(web_find(R.row - 1, s_from_col, R.row >= ROWS ? 0 : s_msel), (s_go - .22f) / .71f); *x = CL(b.x - 64, 0, 128); *y = CL(b.y - 60, 0, WROWS * 8 - 106); return; } const Pt q = spot(R.row >= ROWS ? ROWS : R.row, s_msel), p = R.row ? spot(R.row - 1, s_go > 0 ? s_from_col : R.col) : spot(-1, 0); *x = CL((q.x * 2 + p.x) / 3 - 64, 4, 124); *y = CL(R.row >= ROWS ? q.y - 52 : q.y - 44, 0, WROWS * 8 - 106); }
static void map_on(void) { s_state = ST_TMAP; s_t = 0; s_go = 0; s_peek = 0; map_make(); s_msel = 0; if (R.row >= ROWS) s_msel = R.col; else while (s_msel < COLS - 1 && !open_(s_msel)) s_msel++; magic_off(); rsave(); }
static void world_course(void) { uint8_t k[NKNOB] = { 0 }; k[K_LAND] = (uint8_t)(land_of(R.world) + 1); k[K_WATER] = (uint8_t)(R.world == 3 ? 0 : 3); s_sv.course = 2; made((int)(hashr(3, 3) % NMADE) + 1 + (R.wide > 1 ? NEWMADE : 0), k); }
static void map_ready(void) { map_pics(); s_onmap = 1; map_on(); float x, y; look_at(&x, &y); s_mapx = x; s_mapy = y;
#ifdef MOTE_HOST
    if (getenv("FW_MAPDUMP")) { static uint16_t fb[128 * 128], all[256 * WROWS * 8]; for (y = 0; y < WROWS * 8; y += 64) for (x = 0; x < 256; x += 128) { const float X = s_mapx, Y = s_mapy; s_mapx = x; s_mapy = y; map_band(fb, 0, 128); for (int j = 0; j < 64; j++) memcpy(all + ((int)y + j) * 256 + (int)x, fb + j * 128, 256); s_mapx = X; s_mapy = Y; } FILE *o = fopen("map.raw", "wb"); fwrite(all, 512, WROWS * 8, o); fclose(o); }
#endif
    }
static void to_map(void) { magic_off(); world_course(); map_make(); web_plan(); if (s_onmap && s_webkey == WB.key) { map_on(); return; } s_onmap = 0; load_begin(MAPHOLE); s_then = map_ready; s_nexth = MAPHOLE; s_state = ST_LOAD; }
static void stop_done(void) { for (int i = 0; i < NITEM; i++) if (R.have[i] & LENT) R.have[i] = 0; if (have(I_PIGGY)) earn(R.money / 10); if (R.type == N_BOSS) { R.world++; aw_worlds(R.world); R.row = 0; R.col = 0; recharge(99); if (R.world >= NWORLD) { R.on = 0; R.wins++; R.best = NWORLD; s_won = 1; R.stage = 0; rsave(); s_state = ST_TOVER; s_t = 0; return; } if (R.world > R.best) R.best = R.world; } else { R.went[R.row] = R.col; R.row++; if (R.fly) { R.fly = 0; for (int d = -1; d < 2; d++) if (R.row < ROWS - 1 + 1 && s_way[R.row - 1][R.col] >> (d + 1) & 1) { R.col = (uint8_t)(R.col + d); R.went[R.row] = R.col; R.row++; break; } } } R.stage = 0; to_map(); }
static void offer(int luck, int what) { s_npick = 0; for (int i = 0; i < 3; i++) { const int k = draw_item(luck, what, s_pick3, s_npick); if (k >= 0) s_pick3[s_npick++] = k; } s_sel = 0; s_t = 0; s_state = ST_TPICK; }
static void after_reward(void) { if (R.xp >= 2 + R.level / 2) { R.xp = 0; R.level++; s_state = ST_TLEVEL; s_sel = 0; s_t = 0; return; } stop_done(); }
static void hole_on(void); static void take(int who); static int hold_load(void); static void hold_on(int who);
static int real_course(void) {      /* the real course this stop is played on, or 0: every boss, each world another one, and about one match in three */
    if (R.type == N_BOSS) return course_at((int)((mixup(R.seed * 31u + 7u) + R.world) % NFIXED)); return R.game == G_MATCH && hashr(R.row * 8 + R.col, 67) % 100 < 35 ? course_at((int)(hashr(R.row * 8 + R.col, 68) % NFIXED)) : 0; }
static int real_hole(int par) {      /* a real hole of this par; for a long drive one that does not bend much */
    const int k = (int)(hashr(R.row * 8 + R.col, 69) % (NFIXED * 18)); for (int i = 0; i < NFIXED * 18; i++) { const int j = (k + i * 7) % (NFIXED * 18), n = COURSE[course_at(j / 18)].first + j % 18; const Hole *h = (const Hole *)&HOLE[n]; if (h->par != par) continue; const int16_t *t = R.world < 1 ? h->fwd : h->tee; if (par == 3 || !h->nroute) return n; const int16_t *q = h->nroute > 1 ? h->route[1] : h->pin[0]; const float ax = h->route[0][0] - t[0], ay = h->route[0][1] - t[1], bx = q[0] - h->route[0][0], by = q[1] - h->route[0][1]; if (ax * bx + ay * by > .93f * hypotf(ax, ay) * hypotf(bx, by)) return n; } return 13; }
static void hole_go(void) {      /* the next hole of this stop, or the one that was left half played */
    s_inhole = 0;
    if (s_cm) { magic_off(); s_sv.hole = (uint8_t)cm_hole(R.hole); s_nexth = s_sv.hole; load_begin(s_nexth); s_then = hole_on; s_state = ST_LOAD; s_onmap = 0; partners(); return; } magic_off(); s_sv.course = 2; int n = NHOLE; const int at = (int)(hashr(R.row * 8 + R.col, 60) % 18); static const uint8_t BEST[24] = { 18, 17, 41, 42, 45, 64, 65, 58, 29, 19, 36, 63, 100, 101, 94, 116, 117, 118, 134, 128, 154, 155, 151, 141 };
    if (R.game == G_FAMOUS) n = BEST[hashr(R.row, 61) % 24]; else if (R.game == G_PIN || R.game == G_LONG) n = real_hole(R.game == G_PIN ? 3 : 5); else if (R.game == G_MATCH) { const int c = real_course(); n = (c ? COURSE[c].first : NHOLE) + (R.type == N_BOSS ? R.hole % 18 : (at + R.hole) % 18); } else n = NHOLE + at;
    if (n < NHOLE) s_sv.course = (uint8_t)course_of(n); s_sv.fwd = R.world < 1; s_nexth = s_sv.hole = n; load_begin(n); s_then = hole_on; s_state = ST_LOAD; s_onmap = 0; }
static void new_ball(void) { s_sd[0] = (Side){ H->tee[0], H->tee[1], 0, 1, 0 }; if (s_sv.fwd) { s_sd[0].x = H->fwd[0]; s_sd[0].y = H->fwd[1]; }
    if (R.game == G_PUTTS) { static const uint8_t FT[5] = { 6, 9, 13, 18, 26 }; const float d = FT[s_shot > 4 ? 4 : s_shot] / 3.0f; for (int i = 0; i < 24; i++) { const float a = (hashr(s_shot, 62) % 24 + i) * .2618f, x = s_pinx + cosf(a) * d, y = s_piny + sinf(a) * d; if (kind_at(x, y) == GREEN) { s_sd[0].x = x; s_sd[0].y = y; break; } } s_sd[0].tee = 0; } s_sd[1] = s_sd[0]; }
static void hole_on(void) {
    s_shot = s_gscore = s_bet = s_flagged = s_penal = 0; s_gbest = R.game == G_PIN ? 9999 : 0; s_arm = 0; s_nfly = 0; s_nmore = 0; s_reverse = s_slow = s_steer = 0; s_wbase = s_wind; s_nboards = 0; s_result = 0; s_grav0 = s_gfly = GRAV; new_ball(); s_trickon = s_trick == TR_ALL ? 1 + (int)(hashr(R.hole, 63) % 6) : s_trick; if (R.game != G_MATCH) s_trickon = 0; if (s_trickon == TR_ICE) { MG.ice = 1; magic_ground(); shades(); s_nburst = 0; }
    if (R.game == G_BOARDS) { const float a0 = atan2f((H->nroute ? H->route[0][0] : s_pinx) - s_sd[0].x, s_sd[0].y - (H->nroute ? H->route[0][1] : s_piny)); for (int i = 0; i < 3; i++) { const float d = 75 + i * 45 + hashr(i, 64) % 20; float x = 0, y = 0; for (int q = 0; q < 12; q++) { const float a = a0 + ((int)(hashr(i, 65 + q) % 41) - 20) * .01f; x = s_sd[0].x + sinf(a) * d; y = s_sd[0].y - cosf(a) * d; const int k = kind_at(x, y); if (k != WATER && k != OUTB && k != TREE) break; } s_board[i].x = x; s_board[i].y = y; s_board[i].up = 1; } s_nboards = 3; }
    s_first = R.hole ? s_first : 0; const int who = hold_load(); s_inhole = 1; if (who == 0 || who == 1) { hold_on(who); return; } film_none(); s_who = 0; take(0); s_state = ST_INTRO; s_t = 0; s_golf = -1; view_whole(1); rsave(); }
static void enter_stop(int type) {
    aw_stop();
    R.type = (uint8_t)type; R.stage = 1; R.hole = 0; R.up = 0; recharge(99); s_dog = s_rabbit = s_stolen = 0; s_evdone = 0; s_trick = TR_NONE; s_sel = 0; s_t = 0;
    if (type == N_SKINS) { R.game = G_MATCH; foe_make(); R.nholes = 3; s_state = ST_TVS; rsave(); return; }
    if (type == N_MATCH || type == N_RIVAL || type == N_BOSS) { R.game = G_MATCH; foe_make(); R.nholes = type == N_BOSS ? BOSS[boss_of()].holes : type == N_RIVAL ? 3 : 1 + (R.row > 0) + (R.world > 1);
#ifdef MOTE_HOST
        if (getenv("FW_SHORT")) { R.nholes = 1; R.up = 1; }
#endif
         if (have(I_CROWN)) R.up++; if (R.early) { R.up++; R.early = 0; } if (R.cost) { R.up--; R.cost = 0; }
        if (have(I_THIEF)) { const int k = draw_item(1, (int)(rf() * 2.99f), 0, 0); if (s_trick != TR_ALL && R.type != N_BOSS) s_trick = TR_NONE; if (k >= 0) { R.have[k] = READY | LENT; s_stolen = k + 1; } } if (s_trick == TR_UP) R.up--; if (s_trick == TR_STEAL) for (int i = 0, k = (int)(rf() * NITEM); i < NITEM; i++, k = (k + 1) % NITEM) if (ITEM[k].type <= TB_HOLE && R.have[k] == READY) { R.have[k] = USED; s_stolen = -k - 1; break; }
        s_state = ST_TVS; rsave(); return; }
    if (type == N_SKILL) { R.game = (uint8_t)game_at(R.row, R.col); s_state = ST_TGAME; rsave(); return; } if (type == N_FAMOUS) { R.game = G_FAMOUS; s_state = ST_TGAME; rsave(); return; }
    if (type == N_SHOP) { s_awbuys = 0; for (int i = 0; i < 3; i++) s_buy[i] = draw_item(1, i ? -1 : (int)(rf() * 2.99f), s_buy, i); s_state = ST_TSHOP; rsave(); return; } s_event = type == N_REST ? 0 : event_at(R.row, R.col); s_state = ST_TEVENT; rsave(); }
static void tour_end(void) { s_inhole = 0; s_grav0 = GRAV; s_onmap = 0; magic_off(); for (int i = 0; i < NCLUB; i++) s_ck[i] = 1; set_bag(my_bag()); s_mark = s_calm = 1; s_gfly = GRAV; s_tour = 0; s_nmore = 0; s_sayt = 0; s_trick = 0; leave(); }
static void tour_on(void) { s_tour = 1; s_prac = 1; s_keep = s_sv; s_golfer = 0; s_sv.golfer = 0; s_sv.light = 0; }
static void tour_new(void) { const uint8_t b = R.best, w = R.wins; const uint8_t n = R.runs; memset(&R, 0, sizeof R); R.best = b; R.wins = w; R.runs = (uint8_t)(n + 1); R.on = 1; R.wide = 2; R.money = 30; R.seed = mixup((uint32_t)mote->micros() ^ (uint32_t)(s_time * 1000)) | 1;
#ifdef MOTE_HOST
    if (getenv("FW_TOUR")) { R.seed = (uint32_t)atoi(getenv("FW_TOUR")) * 7919u + 1; s_rnd = R.seed; if (getenv("FW_WORLD")) R.world = (uint8_t)atoi(getenv("FW_WORLD")); if (getenv("FW_OVER")) { s_won = atoi(getenv("FW_OVER")); foe_make(); R.on = 0; if (s_won) { R.world = NWORLD; R.wins = 1; } s_state = ST_TOVER; s_t = 0; return; } if (getenv("FW_ROW")) R.row = (uint8_t)atoi(getenv("FW_ROW")); if (R.row) { map_make(); while (R.col < COLS - 1 && !s_node[R.row - 1][R.col]) R.col++; for (int i = 0; i < 8; i++) R.went[i] = R.col; } if (getenv("FW_MONEY")) R.money = (int16_t)atoi(getenv("FW_MONEY")); if (getenv("FW_HAVE")) { const char *q = getenv("FW_HAVE"); if (*q == 'a') memset(R.have, READY, sizeof R.have); else while (*q) { const int i = atoi(q); if (i > 0 && i <= NITEM) R.have[i - 1] = READY; while (*q && *q != ',') q++; if (*q) q++; } } }
#endif
    tour_on(); s_pickfor = 0; offer(0, TB_BALL); s_pickfor = 1; }
static void tour_go(void) { tour_on(); if (!R.stage) { to_map(); return; } world_course(); map_make(); if (R.game == G_MATCH && R.type != N_SHOP && R.type != N_EVENT && R.type != N_REST) { foe_make(); hole_go(); } else if (R.type == N_SKILL || R.type == N_FAMOUS) hole_go(); else { R.stage = 0; to_map(); } }
/* ---- a shot */
static void take(int who) { s_who = who; s_mate = cup_four() && R.game == G_MATCH && (((who ? s_gscore : s_shot) + R.hole) & 1);      /* foursomes: the two of a pair hit in turn, and tee off in turn. s_shot and s_gscore count the strokes of each side, without penalties */
    s_x = s_sd[who].x; s_y = s_sd[who].y; s_tee = s_sd[who].tee; s_sv.st = (uint8_t)s_sd[who].st; gear(who); }
static int tour_lie(int k) { if (s_who) return k; if (k == SAND && have(I_WIZARD)) return FAIR; if ((k == ROUGH || k == DEEP) && have(I_GARDENER)) return FAIR; return k; }
static void blow(void) {      /* the wind for the one who plays now */
    s_wind = s_wbase; if (s_trickon == TR_WIND && !s_who) { const float a = atan2f(s_x - s_pinx, s_piny - s_y); s_wind.n = 7; s_wind.dir = (uint8_t)((int)floorf(a / .7854f + .5f) & 7); } if (have(I_COMPASS)) { const float a = atan2f(s_pinx - s_x, s_y - s_piny); s_wind.n = 9; s_wind.dir = (uint8_t)((int)floorf(a / .7854f + .5f) & 7); } }
static void calm(void) { s_wbase.n = 0; s_wind.n = 0; }
static void turn_now(void);
static void hole_over(int won) {      /* 1 mine, -1 theirs, 0 shared; in a game of skill the prize, 0 to 3 */
    aw_match_hole(won, R.up); if (R.game == G_MATCH) mc_hole(won); s_inhole = 0; s_result = won; s_state = ST_THOLE; s_t = 0; s_nmore = 0; s_golf = -1; if (R.game == G_MATCH) { if (skins()) { const int m = skin_worth() * (won > 0 && have(I_BLIND) ? 3 : 1); s_skin = won < 0 && m > R.money ? R.money : m; if (won) { earn(won * s_skin); R.up = 0; } else R.up++; } else R.up = (int8_t)(R.up + (s_cm ? cm_count(won) : won)); if (won) s_first = won < 0; if (s_bet) earn(won > 0 ? 40 : 0); if (won > 0 && !R.hole && have(I_EARLY)) R.early = 1; aw_low(); } sfx(won > 0 ? S_BIRDIE : won < 0 ? S_NO : S_PAR, 1);
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) fprintf(stderr, "TOUR world %d row %d type %d game %d hole %d/%d par %d: me %d%s, %s %d%s -> %d, up %d, $%d at %.0f s\n", R.world, R.row, R.type, R.game, R.hole + 1, R.nholes, H->par, s_sd[0].st, s_sd[0].done ? "" : "*", s_foename, s_sd[1].st, s_sd[1].done ? "" : "*", won, R.up, R.money, s_time);
#endif
}
/* a hole left half played goes on from the same shot. Everything about it is written down before every shot, apart from the run or the event itself; key says which hole it belongs to */
typedef struct { uint32_t key, arm; __typeof__(MG) mg; Side sd[2]; __typeof__(s_board) board; float pinx, piny, grav0; Wind wind; int16_t gbest; int8_t stolen; uint8_t who, pin, first, shot, gscore, bet, flagged, penal, dog, rabbit, trick, trickon, nboards, steer, slow, reverse, nfly, fly[8], burnt[(MAXTREE + 7) / 8], felled[(MAXTREE + 7) / 8]; } Hold;
static int ev_key(void), ev_slot(void);
static const char *hold_name(void) { static char t[6] = "hole0"; t[4] = (char)('0' + (s_cm ? ev_slot() : 4)); return t; }
static uint32_t hold_key(void) { uint32_t k = mixup((uint32_t)sizeof(Hold) + 1); const int v[8] = { (int)R.seed, R.hole, R.type, R.game, R.world, R.row, R.col, s_cm ? ev_key() : R.runs }; for (int i = 0; i < 8; i++) k = mixup(k * 31u + (uint32_t)v[i]); return k; }
static void hold_say(const char *w, const Hold *h) {
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) { int n = 0; for (int i = 0; i < MAXTREE; i++) n += (h->burnt[i / 8] >> (i & 7) & 1) + (h->felled[i / 8] >> (i & 7) & 1); fprintf(stderr, "HOLD %s who %d me %.2f %.2f %d %d %d foe %.2f %.2f %d %d %d pin %.2f %.2f wind %d %d arm %x fly %d shot %d best %d magic %d %d %d %d cup %.0f dips %d ports %d tramps %d gone %d grav %.1f\n", w, h->who, h->sd[0].x, h->sd[0].y, h->sd[0].st, h->sd[0].tee, h->sd[0].done, h->sd[1].x, h->sd[1].y, h->sd[1].st, h->sd[1].tee, h->sd[1].done, h->pinx, h->piny, h->wind.n, h->wind.dir, h->arm, h->nfly, h->shot, h->gbest, h->mg.on, h->mg.ice, h->mg.dry, h->mg.grass, h->mg.cup, h->mg.ndip, h->mg.nport, h->mg.ntramp, n, h->grav0); }
#else
    (void)w; (void)h;
#endif
}
static NOINL void hold_save(void) {
    Hold h; memset(&h, 0, sizeof h); h.key = hold_key(); h.arm = s_arm; h.mg = MG; memcpy(h.sd, s_sd, sizeof h.sd); memcpy(h.board, s_board, sizeof h.board); h.pinx = s_pinx; h.piny = s_piny; h.grav0 = s_grav0; h.wind = s_wbase; h.gbest = (int16_t)s_gbest; h.stolen = (int8_t)s_stolen; h.who = s_state == ST_INTRO ? 2 : (uint8_t)s_who;
    h.pin = (uint8_t)s_pin; h.first = (uint8_t)s_first; h.shot = (uint8_t)s_shot; h.gscore = (uint8_t)s_gscore; h.bet = (uint8_t)s_bet; h.flagged = (uint8_t)s_flagged; h.penal = (uint8_t)s_penal; h.dog = (uint8_t)s_dog; h.rabbit = (uint8_t)s_rabbit; h.trick = s_trick; h.trickon = (uint8_t)s_trickon; h.nboards = (uint8_t)s_nboards; h.steer = (uint8_t)s_steer; h.slow = (uint8_t)s_slow; h.reverse = (uint8_t)s_reverse; h.nfly = s_nfly; memcpy(h.fly, s_fly, 8);
    for (int i = 0; i < s_ntree; i++) { if (s_tree[i].flip & 2) h.burnt[i / 8] |= (uint8_t)(1 << (i & 7)); if (s_tree[i].flip & 4) h.felled[i / 8] |= (uint8_t)(1 << (i & 7)); }
    mote->kv_save(hold_name(), &h, sizeof h); hold_say("saved", &h); }
static NOINL int hold_load(void) {      /* whose shot it was: 0 mine, 1 theirs, 2 the hole had only been shown; -1: nothing is kept for this hole */
    Hold h; if (mote->kv_load(hold_name(), &h, sizeof h) != (int)sizeof h || h.key != hold_key()) return -1;
    s_arm = h.arm; MG = h.mg; memcpy(s_sd, h.sd, sizeof h.sd); memcpy(s_board, h.board, sizeof h.board); s_pinx = h.pinx; s_piny = h.piny; s_grav0 = h.grav0; s_wbase = h.wind; s_gbest = h.gbest; s_stolen = h.stolen; s_pin = h.pin; s_first = h.first; s_shot = h.shot; s_gscore = h.gscore; s_bet = h.bet; s_flagged = h.flagged; s_penal = h.penal; s_dog = h.dog; s_rabbit = h.rabbit; s_trick = h.trick; s_trickon = h.trickon; s_nboards = h.nboards; s_steer = h.steer; s_slow = h.slow; s_reverse = h.reverse; s_nfly = h.nfly > 8 ? 8 : h.nfly; memcpy(s_fly, h.fly, 8);
    for (int i = 0; i < s_ntree; i++) { const int f = (h.burnt[i / 8] >> (i & 7) & 1) * 2 + (h.felled[i / 8] >> (i & 7) & 1) * 4; if (f) { s_tree[i].flip |= (uint8_t)f; s_tree[i].r = 0; } }
    if (MG.on) { magic_ground(); shades(); s_nburst = 0; if (MG.ndip) relief_all(); } MG.redo = 0; hold_say("loaded", &h); return h.who; }
static void turn_save(void) { if (s_cm) hold_save(); else rsave(); }
static void rival_turn(void) { take(1); blow(); next_shot(); s_state = ST_TRIVAL; s_t = 0; s_note = 0; view_snap(); turn_save(); }
static void mate_turn(void) { if (!s_mate) return; s_state = ST_TRIVAL; s_t = 0; s_note = 0; view_snap(); }
static void my_turn(void) { take(0); blow(); next_shot(); s_reverse = s_reverse == 2 ? 1 : 0; mate_turn(); turn_save(); }
static void hold_on(int who) { s_gfly = s_arm & M_FEATHER ? s_grav0 * .74f : s_grav0; if (who) { rival_turn(); return; } take(0); blow(); next_shot(); view_snap(); mate_turn(); }
static void turn_now(void) {
    Side *a = &s_sd[0], *b = &s_sd[1]; if (R.game != G_MATCH) { my_turn(); return; } const int most = H->par * 2 + 2; for (int i = 0; i < 2; i++) if (!s_sd[i].done && s_sd[i].st >= most) { s_sd[i].done = 1; s_sd[i].st = most; }
    /* a side is through when its ball is in, or its partner's score cannot be beaten any more */
    const int pa = s_pm[0], pb = s_pm[1], ea = a->done || a->st + 1 >= pa, eb = b->done || b->st + 1 >= pb, fa = a->done && a->st < pa ? a->st : ea ? pa : (a->st + 1 < pa ? a->st + 1 : pa), fb = b->done && b->st < pb ? b->st : eb ? pb : (b->st + 1 < pb ? b->st + 1 : pb);      /* the score, or the best it can still be */
    if (friendly(0)) { if (a->done && b->done) { hole_over(a->st < b->st ? 1 : a->st > b->st ? -1 : 0); return; } } else { if (ea && eb) { hole_over(fa < fb ? 1 : fa > fb ? -1 : 0); return; } if (ea && fb > fa) { hole_over(1); return; } if (eb && fa > fb) { hole_over(-1); return; } }
    int w; if (ea || eb) w = ea; else if (a->tee && b->tee) w = s_first; else if (a->tee || b->tee) w = b->tee; else { const float da = hypotf(a->x - s_pinx, a->y - s_piny), db = hypotf(b->x - s_pinx, b->y - s_piny); w = db > da; } if (w) rival_turn(); else my_turn(); }
static void tour_fire0(Shot *s) {      /* before the ball is struck */
    if (s_who) return; const int pure = s->err == 0; if (s->club != PUTTER) { if (pure) { if (have(I_THUNDER) && s->club == DRIVER) { s->power *= 1 + .2f / s_ck[DRIVER]; mote->rumble(.8f, 160); sfx(S_GREAT, .6f); note("THUNDER!", GOLD); s_shake = .4f; } if (R.snow < 250) R.snow++; } else R.snow = 0; if (s->club == DRIVER && have(I_GLASS) && fabsf(s->err) > 2.5f && ++R.glass >= 3) { R.have[I_GLASS] = 0; aw(119); note("THE GLASS DRIVER BROKE", WARM); sfx(S_SPLASH, 1); }
        if (have(I_GAMBLE) && CLUB[s->club].kind == C_IRON) s->power *= rf() < .5f ? .9f : 1.1f; if (R.hot && s->club == DRIVER) { s_arm |= M_FIRE; s->power *= 1 + .1f / s_ck[DRIVER]; R.hot = 0; note("HOT STREAK!", RGB(255, 150, 60)); } if (have(I_HOCKEY) && s->club == I3) { s_arm |= M_RUN; s->sy = 2; } } }
static void tour_fire1(void) {
    s_sd[s_who].st = s_sv.st; if (cup_four()) { if (s_who) s_gscore++; else s_shot++; } if (s_who) { uint32_t m = 0; if (s_trickon == TR_FIRE) m = M_FIRE; if (s_trickon == TR_SKIP) m = M_SKIP; if (s_trickon == TR_HOME && s_s.club != PUTTER) m = M_HOME; if (s_trickon == TR_ICE) m = M_ICE; s_b.mag = m; return; }
    if (s_s.club != PUTTER || s_arm & (M_SKIP | M_ICE | M_VINE | M_FIRE)) { s_b.mag = s_arm; if (s_arm & M_CANNON) { s_b.wx = s_b.wy = 0; } if (s_arm & M_FEATHER) { s_b.wx *= 2.2f; s_b.wy *= 2.2f; }
        if (s_arm & M_SPLIT && s_s.club != PUTTER) { for (int i = 0; i < 2; i++) { Shot s = s_s; s.err += i ? 7 : -7; strike(&s_more[i], s_x, s_y, &s, s_lie, s_wind); s_more[i].mag = s_arm & ~(M_BOMB | M_MOLE); } s_nmore = 2; } s_arm = 0; }
    s_gfly = MG.on && s_gfly < GRAV - 1 ? s_gfly : GRAV; if (s_b.mag & M_FEATHER) s_gfly *= .74f; }
static void lose_flag(void) { s_pin ^= 1; s_pinx = H->pin[s_pin][0]; s_piny = H->pin[s_pin][1]; note("THE FLAG HAS MOVED!", WARM); sfx(S_NO, .6f); }
static void called(void) { const int d = s_sd[0].st - H->par; if (R.game == G_FAMOUS) hole_over(d < 0 ? 3 : d == 0 ? 2 : d == 1 ? 1 : 0); else turn_now(); }
static void tour_after(void) {      /* the ball has stopped */
#ifdef MOTE_HOST
    if (getenv("FW_ACE") && !s_who && s_sd[0].st == atoi(getenv("FW_ACE"))) s_b.st = B_IN;      /* the shot of that number goes in */
#endif
    s_gfly = s_grav0; Side *q = &s_sd[s_who]; if (MG.redo) { relief_all(); MG.redo = 0; } const int me = !s_who; s_slow = 0; s_nfly = 0; if (me) s_steer = 0;
    if (s_nmore) { Ball *best = &s_b; float bd = 1e9f; for (int i = 0; i < 3; i++) { Ball *b = i ? &s_more[i - 1] : &s_b; float d = hypotf(b->x - s_pinx, b->y - s_piny); if (R.game == G_LONG) d = 900 - hypotf(b->x - b->sx, b->y - b->sy); if (b->st == B_IN) d = -1; else if (b->st == B_WET || b->st == B_OUT) d += 600; if (d < bd) { bd = d; best = b; } } if (best != &s_b) s_b = *best; s_nmore = 0; }
    const int k = s_b.st == B_REST ? lie_at(s_b.x, s_b.y) : -1; if (aw_waits()) return;
    if (R.game >= G_PIN && R.game <= G_BOARDS) { const float d = hypotf(s_b.x - s_pinx, s_b.y - s_piny); s_shot++;
        if (R.game == G_PIN) { const int ft = s_b.st == B_IN ? 0 : k == GREEN || k == APRON || k == FAIR ? (int)(d * 3 + .5f) : 9999; if (ft < s_gbest) s_gbest = ft; s_gscore = s_gbest <= 8 ? 3 : s_gbest <= 20 ? 2 : s_gbest <= 40 ? 1 : 0; }
        if (R.game == G_LONG) { const int y = k == FAIR || k == ROUGH || k == GREEN || k == TEE || k == ROAD ? (int)(hypotf(s_b.x - s_sd[0].x, s_b.y - s_sd[0].y) + .5f) : 0; if (y > s_gbest) s_gbest = y; const float f = s_gbest / carry_of(DRIVER); s_gscore = f >= 1.14f ? 3 : f >= 1.07f ? 2 : f >= 1 ? 1 : 0; }
        if (R.game == G_PUTTS) { if (s_b.st == B_IN) s_gbest++; s_gscore = s_gbest >= 4 ? 3 : s_gbest - 1; if (s_gscore < 0) s_gscore = 0; } if (R.game == G_BOARDS) { s_gscore = 3 - s_board[0].up - s_board[1].up - s_board[2].up; s_gbest = s_gscore; }
        const int most = R.game == G_PUTTS ? 5 : R.game == G_BOARDS ? 5 : 3; if (s_shot >= most || (R.game == G_BOARDS && s_gscore == 3)) { hole_over(s_gscore); return; } new_ball(); my_turn(); view_snap(); return; }
    if (s_b.st == B_IN) { q->done = 1; const int d = q->st - H->par; if (me) { if (s_s.club == PUTTER && hypotf(s_b.x - s_x, s_b.y - s_y) > 5 && have(I_VAMPIRE)) recharge(1); if (d < 0) { earn((have(I_GAMBLE) ? 20 : 10) * -d); if (have(I_STREAK)) R.hot = 1; } if (d <= -2 && have(I_EAGLE)) recharge(99); s_state = ST_TCALL; s_t = 0; s_sayt = 0; s_golf = -1; cheer(q->st); return; } }      /* the score is called out before anything else happens */
    else { if (s_b.st == B_WET || s_b.st == B_OUT) { int fee = 1; if (me) { if (s_b.st == B_WET && have(I_RABBIT) && !s_rabbit) { s_rabbit = 1; fee = 0; note("RABBIT'S FOOT: FREE", GOLD); } else if (have(I_DOG) && !s_dog) { s_dog = 1; fee = 0; note("THE DOG FOUND IT", GOLD); s_b.st = B_WET; } else if (have(I_DEVIL)) fee = 2; } q->st += fee; if (s_b.st == B_WET) { drop_spot(&s_b, &q->x, &q->y); q->tee = 0; } }
        else { q->x = s_b.x; q->y = s_b.y; q->tee = 0; if (me && k == SAND && have(I_TOWEL)) { recharge(1); note("BEACH TOWEL: A POWER BACK", GOLD); } if (s_who && hypotf(q->x - s_pinx, q->y - s_piny) < (s_trickon == TR_PUTT ? 3.4f : .7f)) { q->done = 1; q->st++; } }
        if (R.game == G_FAMOUS && q->st >= H->par * 2 + 2) { hole_over(0); return; } }
    if (me && s_trickon == TR_FLAG && !s_flagged && !q->done) { s_flagged = 1; lose_flag(); } turn_now(); }
/* ---- using a power */
static uint16_t trail_colour(void) { const uint32_t m = s_b.mag; return m & M_FIRE ? RGB(255, 150, 40) : m & M_ICE ? RGB(150, 220, 255) : m & M_BOLT ? RGB(255, 250, 120) : m & M_HOME ? RGB(255, 150, 230) : m & M_GHOST ? RGB(200, 190, 255) : m & M_VINE ? RGB(130, 230, 90) : m & M_RUBBER ? RGB(255, 120, 120) : m & M_CANNON ? RGB(70, 70, 80) : WHITE; }
#pragma GCC push_options
#pragma GCC optimize("O2")
#include "fx.inc"
#pragma GCC pop_options
static int s_portal1;
static void spend(int i) { aw_power(); if (have(I_MIRROR) && !(R.have[i] & TWICE)) { R.have[i] |= TWICE; s_reverse = 2; } else R.have[i] = (uint8_t)(USED | (R.have[i] & LENT)); }
static void place(int i) { s_place = i; s_portal1 = 0; s_state = ST_TPLACE; s_t = 0; s_cx = i == I_MOVEFLAG ? s_pinx : s_lx; s_cy = i == I_MOVEFLAG ? s_piny : s_ly; s_view.v = near_ok(s_cx, s_cy) && i == I_MOVEFLAG ? V_NEAR : V_MAIN; }
static void again_aim(void) { const Shot k = s_s; next_shot(); if (k.club == s_s.club) s_s = k; else s_s.aim = k.aim; preview(); }
static void use(int i) {
    static const uint32_t F[16] = { M_FIRE, M_SKIP, M_ICE, M_GHOST, M_DRILL, M_RUBBER, M_STICKY, M_SPLIT, M_BACK, M_HOME, M_BOLT, M_CANNON, M_FEATHER, M_BOMB, M_MOLE, M_VINE }; sfx(S_SET, 1); s_state = ST_AIM; s_t = 0; const int real = i != I_PORTAL && i != I_TRAMP && i != I_MOVEFLAG; if (real) spend(i);
    if (i < I_SECOND) { s_arm |= F[i]; s_gfly = s_arm & M_FEATHER ? s_grav0 * .74f : s_grav0; preview(); return; } if (i < I_MAGNET) { if (i == I_STEER) s_steer = 1; else if (i == I_SLOW) s_slow = 1; else if (s_nfly < 8) s_fly[s_nfly++] = (uint8_t)i; return; }
    MG.on = 1; if (MG.cup < 1) MG.cup = 1; switch (i) {
    case I_MAGNET: MG.magnet = 1; break; case I_GIANT: MG.cup = 4; break; case I_TWOFLAGS: MG.two = 1; MG.x2 = H->pin[s_pin ^ 1][0]; MG.y2 = H->pin[s_pin ^ 1][1]; if (hypotf(MG.x2 - s_pinx, MG.y2 - s_piny) < 2) MG.x2 += 4; break; case I_FUNNEL: dip_at(s_pinx, s_piny, 13, 1.9f); break;
    case I_LUMBER: { const float sn = sinf(s_s.aim), cs = cosf(s_s.aim); int n = 0; for (int k = 0; k < s_ntree; k++) { Tree *t = &s_tree[k]; const float dx = t->x - s_x, dy = t->y - s_y, along = dx * sn - dy * cs, side = fabsf(dx * cs + dy * sn); if (along > -4 && along < s_ldist + 20 && side < 9 + t->r * .5f && !(t->flip & 6)) { t->r = 0; t->flip |= 4; if (n++ < 6) puff(t->x, t->y, 3, 6, 6, RGB(150, 112, 74), RGB(104, 172, 76)); } } sfx(S_TRUNK, 1); leafy(.6f); break; }
    case I_DROUGHT: MG.dry = 1; MG.ice = 0; magic_ground(); shades(); s_nburst = 0; break; case I_GRASS: MG.grass = 1; magic_ground(); shades(); break; case I_CALM: calm(); break; case I_LOWGRAV: s_grav0 = s_gfly = GRAV * .72f; break; default: place(i); return; }
    if (MG.redo) { relief_all(); MG.redo = 0; } again_aim(); }
static void bag(int all) { if (s_cm) return; s_all = all; s_nlist = 0; for (int i = 0; i < NITEM; i++) if (all ? have(i) : ITEM[i].type <= TB_HOLE && R.have[i] & READY) s_list[s_nlist++] = i; if (!s_nlist) { if (!all) { note("NO POWERS LEFT", PALE); return; } } s_back = s_state; s_state = ST_TBAG; s_sel = 0; s_t = 0; sfx(S_TICK, 1); }
static void placing(float dt) {
    const float v = (s_view.v == V_NEAR ? 14 : 70) * dt; const float x = s_cx + (held(MOTE_BTN_RIGHT) - held(MOTE_BTN_LEFT)) * v, y = s_cy + (held(MOTE_BTN_DOWN) - held(MOTE_BTN_UP)) * v; s_cx = CL(x, 2, 253); s_cy = CL(y, 2, H->rows * 8 - 3); view_goal(s_cx, s_cy); if (hit(MOTE_BTN_B)) { s_state = ST_AIM; s_t = 0; next_shot(); return; }
    const int k = kind_at(s_cx, s_cy), ok = s_place == I_MOVEFLAG ? k == GREEN : k != WATER && k != OUTB && k != TREE && k != ROOF; if (!hit(MOTE_BTN_A) || s_t < .15f) return; if (!ok) { sfx(S_NO, .6f); note(s_place == I_MOVEFLAG ? "ONLY ON THE GREEN" : "NOT THERE", WARM); return; } sfx(S_SET, 1); MG.on = 1;
    if (s_place == I_PORTAL) { MG.port[s_portal1][0] = s_cx; MG.port[s_portal1][1] = s_cy; if (!s_portal1) { MG.nport = 1; s_portal1 = 1; s_cx = s_cx * .3f + s_pinx * .7f; s_cy = s_cy * .3f + s_piny * .7f; return; } MG.nport = 2; } else if (s_place == I_TRAMP) { MG.tramp[MG.ntramp % 2][0] = s_cx; MG.tramp[MG.ntramp % 2][1] = s_cy; if (MG.ntramp < 2) MG.ntramp++; } else { s_pinx = s_cx; s_piny = s_cy; }
    spend(s_place); next_shot(); }
static NOINL void tour_fly(float dt) {      /* while my ball is in the air */
    if (s_who || s_b.st != B_FLY) return; const float v = hypotf(s_b.vx, s_b.vy) + .01f, ux = s_b.vx / v, uy = s_b.vy / v; const int d = held(MOTE_BTN_RIGHT) - held(MOTE_BTN_LEFT); if (d && (s_steer || s_slow)) { const float a = 26 * d * dt; s_b.vx -= uy * a; s_b.vy += ux * a; }
    if (!hit(MOTE_BTN_RB) || !s_nfly) return; const int i = s_fly[0]; for (int k = 1; k < s_nfly; k++) s_fly[k - 1] = s_fly[k]; s_nfly--; fx(X_SMASH, s_b.x, s_b.y, s_b.z - height(s_b.x, s_b.y, 0, 0), RGB(255, 220, 120)); sfx(S_DRIVE, .6f); puff(s_b.x, s_b.y, s_b.z - height(s_b.x, s_b.y, 0, 0), 12, 6, GOLD, WHITE); mote->rumble(.4f, 60);
    switch (i) { case I_SECOND: { const float a = s_s.aim; s_b.vx = sinf(a) * 34; s_b.vy = -cosf(a) * 34; s_b.vz = 21; note("SECOND SWING!", GOLD); break; } case I_BRAKE: s_b.vx *= .04f; s_b.vy *= .04f; s_b.vz = -14; s_b.wx = s_b.wy = s_b.ax = s_b.ay = 0; note("DOWN!", GOLD); break; case I_ROCKET: s_b.vx += ux * 30; s_b.vy += uy * 30; s_b.vz += 5; note("ROCKET!", GOLD); s_shake = .3f; break; case I_CHUTE: s_b.mag |= M_CHUTE; note("PARACHUTE", GOLD); break; case I_BOUNCE: s_b.mag |= M_JUMP; note("READY TO BOUNCE", GOLD); break;
        default: { float fx, fy; const float q = near_flag(s_b.x, s_b.y, &fx, &fy) + .1f; s_b.vx += fx / q * 13; s_b.vy += fy / q * 13; note("GUST!", GOLD); } } }
static void more_step(void) { for (int i = 0; i < s_nmore; i++) if (ball_moving(&s_more[i])) { ball_step(&s_more[i]); s_b.ev |= s_more[i].ev & (EV_BURN | EV_FELL | EV_SKIP | EV_FREEZE | EV_BOLT | EV_BOING | EV_DIG); s_more[i].ev = 0; } }
static int more_moving(void) { for (int i = 0; i < s_nmore; i++) if (ball_moving(&s_more[i])) return 1; return 0; }
static NOINL void tour_events(int e) {
    const float z = s_b.z - height(s_b.x, s_b.y, 0, 0); static const uint16_t FI = RGB(255, 150, 40), F2 = RGB(255, 220, 90); if (!s_who && e & (EV_TREE | EV_TRUNK | EV_BURN | EV_FELL) && have(I_BARK)) { earn(15); note("BARK COLLECTOR +$15", GOLD); }
    if (e & EV_BURN) { fx(X_FLAME, s_b.x, s_b.y, 0, FI); leafy(.6f); puff(s_b.x, s_b.y, z, 14, 8, FI, F2); } if (e & EV_FELL) { fx(X_SMASH, s_b.x, s_b.y, z, RGB(255, 210, 140)); sfx(S_TRUNK, 1); puff(s_b.x, s_b.y, z, 10, 7, RGB(150, 112, 74), RGB(104, 172, 76)); } if (e & EV_SKIP) { fx(X_RING, s_b.x, s_b.y, 0, RGB(200, 236, 255)); sfx(S_SPLASH, .4f); puff(s_b.x, s_b.y, 0, 8, 6, RGB(150, 208, 244), WHITE); }
    if (e & EV_FREEZE) { fx(X_FROST, s_b.x, s_b.y, 0, WHITE); shades(); s_nburst = 0; sfx(S_GREAT, .5f); puff(s_b.x, s_b.y, 0, 24, 9, RGB(190, 232, 255), WHITE); note("FROZEN!", RGB(190, 232, 255)); } if (e & EV_BOLT) { fx(X_BOLT, s_b.x, s_b.y, 0, WHITE); sfx(S_TRUNK, 1); s_shake = .3f; puff(s_b.x, s_b.y, 2, 18, 10, RGB(255, 250, 160), WHITE); note("LIGHTNING!", RGB(255, 250, 160)); }
    if (e & EV_DIG) { sfx(S_SAND, 1); puff(s_b.x, s_b.y, 0, 14, 7, RGB(130, 92, 60), RGB(92, 64, 44)); } if (e & EV_BANG) { fx(X_BOOM, s_b.x, s_b.y, 0, FI); sfx(S_DRIVE, 1); sfx(S_TRUNK, 1); relief_all(); MG.redo = 0; s_shake = .6f; mote->rumble(1, 250); puff(s_b.x, s_b.y, 1, 30, 14, FI, RGB(92, 64, 44)); note("BOOM!", FI); }
    if (e & EV_BOING) { fx(X_RING, s_b.x, s_b.y, 0, GOLD); sfx(S_GREEN, 1); puff(s_b.x, s_b.y, 0, 8, 6, WHITE, GOLD); } if (e & EV_PORTAL) { fx(X_RING, s_b.x, s_b.y, 1, RGB(200, 130, 255)); fx(X_SMASH, s_b.x, s_b.y, 1, RGB(255, 180, 90)); sfx(S_GREAT, .5f); puff(s_b.x, s_b.y, 1, 16, 8, RGB(190, 120, 255), RGB(255, 170, 80)); s_ntrail = 0; } }
static void tour_step(void) {      /* 120 times a second while something flies */
    if (s_nmore) more_step(); if (ball_moving(&s_b)) for (int i = 0; i < s_nboards; i++) for (int k = 0; k <= s_nmore; k++) { const Ball *b = k ? &s_more[k - 1] : &s_b; if (s_board[i].up && fabsf(b->x - s_board[i].x) < 4.5f && fabsf(b->y - s_board[i].y) < 4.5f && b->z - height(b->x, b->y, 0, 0) < 9) { s_board[i].up = 0; fx(X_SMASH, s_board[i].x, s_board[i].y, 8, RGB(255, 150, 90)); sfx(S_TRUNK, 1); sfx(S_BIRDIE, .7f); puff(s_board[i].x, s_board[i].y, 4, 20, 10, RGB(236, 70, 56), WHITE); note("SMASHED!", GOLD); } } }
static void sparks(void) { const uint32_t m = s_b.mag; if (!ball_moving(&s_b) || s_b.st != B_FLY) return; const float z = s_b.z - height(s_b.x, s_b.y, 0, 0); if (m & M_FIRE) puff(s_b.x, s_b.y, z, 1, 2, RGB(255, 150, 40), RGB(255, 220, 90)); if (m & M_ICE) puff(s_b.x, s_b.y, z, 1, 1, RGB(190, 232, 255), WHITE); if (m & (M_HOME | M_BOLT)) puff(s_b.x, s_b.y, z, 1, 1, RGB(255, 250, 160), RGB(255, 170, 240)); if (m & M_BOMB) puff(s_b.x, s_b.y, z, 1, 1, RGB(120, 120, 120), RGB(255, 150, 40)); }
static NOINL void foresee(void) {      /* the pool cue draws a putt, the Professor marks where a ball will finish */
    s_npath = 0; s_endx = 0; if (s_who) return; const int putt = s_s.club == PUTTER; if (!(putt && have(I_CUE)) && !have(I_PROF)) return; Shot s = s_s; s.err = 0; if (putt) { const float full = PUTTFT[s_s.putt]; s_need = CL((s_pdist * 3 + s_pdh * 30 + 1.5f) / full, .03f, 1.08f); s.power = s_need; } else s.power = s_need > 1 ? 1 : s_need;
    const float px = s_pinx, py = s_piny, x2 = MG.x2, y2 = MG.y2; Ball b; strike(&b, s_x, s_y, &s, s_lie, s_wind); int n = 0; while (ball_moving(&b) && n++ < 2400) { ball_step(&b); if (putt && have(I_CUE) && n % 14 == 0 && s_npath < 80) { s_path[s_npath].x = (int16_t)(b.x * 16); s_path[s_npath++].y = (int16_t)(b.y * 16); } } s_pinx = px; s_piny = py; MG.x2 = x2; MG.y2 = y2; if (have(I_PROF)) { s_endx = b.x; s_endy = b.y; } }
/* ---- events: a story and two answers */

static const struct { const char *name, *t[3], *a, *b; } EVENT[NEVENT + 1] = {
    { "PRACTICE GROUND", { "A QUIET MORNING.", "NOBODY ELSE IS HERE.", "" }, "PRACTISE: ONE STEP BETTER", "SELL LOST BALLS: $35" }, { "THE OLD BAG", { "A GOLF BAG STANDS IN THE", "BUSHES. IT IS HUMMING.", "" }, "TAKE ALL THAT IS IN IT", "HAND IT IN: $20" },
    { "THE BETTING TENT", { "HEADS OR TAILS?", "SAYS A MAN WITH ONE", "VERY OLD COIN." }, "BET $30 TO WIN $70", "WALK ON" }, { "THE LOST DOG", { "A WET DOG FOLLOWS YOU", "WITH SOMEBODY'S BALL.", "" }, "KEEP THE DOG AS CADDY", "TAKE IT HOME: $30" },
    { "THE CLUB MAKER", { "HER WORKSHOP SMELLS OF", "VARNISH AND HOT STEEL.", "" }, "BETTER CLUBS: $45", "JUST LOOK" }, { "THE OLD PRO", { "I CAN TEACH YOU ONE", "THING. BUT IT WILL", "COST YOU A POWER." }, "LEARN: ONE STEP BETTER", "NO, THANK YOU" },
    { "THUNDER", { "THE SKY GOES BLACK.", "THE NEXT MATCH IS SOON.", "" }, "PLAY ON: $60, 1 DOWN NEXT", "WAIT IT OUT" }, { "THE STRANGE MACHINE", { "IT HAS A SLOT, A LEVER", "AND A SMELL OF BURNING.", "" }, "SWAP A POWER FOR ANOTHER", "LEAVE IT ALONE" },
    { "THE WISHING WELL", { "THERE ARE A LOT OF", "GOLF BALLS DOWN THERE.", "" }, "THROW IN $25", "TAKE THE BALLS: $10" }, { "THE FORTUNE TELLER", { "SOMETHING RARE IS", "COMING. IT IS NOT", "ALTOGETHER NICE." }, "TAKE WHAT COMES", "WALK ON" },
    { "THE BALL DIVER", { "I FIND ALL SORTS DOWN", "THERE. SOME OF THEM", "STILL FIZZ." }, "BUY A MAGIC BALL: $25", "WALK ON" }, { "THE OLD CHAPEL", { "SOMEBODY PUTTS HERE AT", "NIGHT. NOBODY KNOWS WHO.", "" }, "BET $40 AGAINST THE GHOST", "LEAVE QUIETLY" },
    { "THE BEEKEEPER", { "HONEY MAKES HANDS CALM,", "SAYS THE BEEKEEPER,", "WAVING AT BEES." }, "HONEY, $35: A STEP BETTER", "NO BEES, THANK YOU" }, { "THE BALLOON", { "ROOM FOR ONE MORE!", "IT GOES WHERE THE WIND", "GOES." }, "FLY OVER THE NEXT STOP", "STAY ON THE GROUND" }, { "THE BRIDGE", { "NOBODY CROSSES FOR", "NOTHING, SAYS A VERY", "LARGE GOLFER." }, "PAY $30", "PLAY FOR IT" } };
static char s_after[2][32]; static int s_got = -1;
static void got(int k) { char *p = add(s_after[0], k < 0 ? "NOTHING AT ALL" : "YOU GOT:"); (void)p; add(s_after[1], k < 0 ? "" : ITEM[k].name); s_got = k; if (k >= 0) gain(k); }
static int any_power(void) { for (int i = 0, k = (int)(rf() * NITEM); i < NITEM; i++, k = (k + 1) % NITEM) if (ITEM[k].type <= TB_HOLE && have(k)) return k; return -1; }
static void answer(int b) {      /* what comes of it. s_evdone 1: say so, then go on; 2: then a step better */
    s_after[0][0] = s_after[1][0] = 0; s_got = -1; s_evdone = 1; s_t = 0; sfx(S_SET, 1); int k; if (b) { static const uint8_t PAY[NEVENT + 1] = { 35, 20, 0, 30, 0, 0, 0, 0, 10 }; if (s_event == 14) { enter_stop(N_RIVAL); return; } const int m = PAY[s_event]; earn(m); if (m) { char *p = add(s_after[0], "$"); num(p, m); } else add(s_after[0], "YOU WALK ON"); return; }
    switch (s_event) { case 0: s_evdone = 2; break; case 1: got(draw_item(1, -1, 0, 0)); k = draw_item(0, TB_CURSE, 0, 0); if (k >= 0) { gain(k); char *p = add(s_after[0], ITEM[k].name); (void)p; } break; case 2: if (R.money < 30) { add(s_after[0], "YOU HAVE NOT GOT $30"); break; } earn(-30); if (rf() < .5f) { earn(70); add(s_after[0], "HEADS! $70"); sfx(S_BIRDIE, 1); } else { add(s_after[0], "TAILS. IT IS GONE"); sfx(S_NO, 1); } break;
        case 3: got(I_DOG); break; case 4: if (R.money < 45) add(s_after[0], "YOU HAVE NOT GOT $45"); else if (R.set > 3) add(s_after[0], "YOURS ARE THE BEST ALREADY"); else { earn(-45); R.set++; add(s_after[0], "NEW CLUBS! 2% FURTHER,"); add(s_after[1], "AND EASIER TO HIT"); } break; case 5: k = any_power(); if (k < 0) add(s_after[0], "YOU HAVE NONE TO GIVE"); else { R.have[k] = 0; s_evdone = 2; } break;
        case 10: if (R.money < 25) add(s_after[0], "YOU HAVE NOT GOT $25"); else { earn(-25); got(draw_item(1, TB_BALL, 0, 0)); } break; case 11: if (R.money < 40) add(s_after[0], "YOU HAVE NOT GOT $40"); else if (rf() < .5f) { got(draw_item(3, TB_HOLE, 0, 0)); sfx(S_GREAT, .6f); } else { earn(-40); add(s_after[0], "IT NEVER MISSES."); add(s_after[1], "$40 GONE"); sfx(S_NO, 1); } break;
        case 12: if (R.money < 35) add(s_after[0], "YOU HAVE NOT GOT $35"); else { earn(-35); s_evdone = 2; } break; case 13: if (R.row + 1 < ROWS) { R.fly = 1; add(s_after[0], "UP YOU GO!"); } else add(s_after[0], "IT IS TIED DOWN TODAY"); break; case 14: if (R.money < 30) { enter_stop(N_RIVAL); return; } earn(-30); add(s_after[0], "YOU MAY PASS"); break;
        case 6: earn(60); R.cost = 1; add(s_after[0], "SOAKED, BUT $60 RICHER"); break; case 7: k = any_power(); if (k < 0) add(s_after[0], "YOU HAVE NONE TO SWAP"); else { const int n = draw_item(2, (int)(rf() * 2.99f), &k, 1); R.have[k] = 0; got(n); } break; case 8: if (R.money < 25) { add(s_after[0], "YOU HAVE NOT GOT $25"); break; } earn(-25); if (rf() < .55f) got(draw_item(2, -1, 0, 0)); else { add(s_after[0], "PLOP."); sfx(S_SPLASH, 1); } break; default: k = draw_item(0, TB_CURSE, 0, 0); got(k); earn(70); } }
/* ---- the pages */
static const uint8_t PRICE[3] = { 45, 75, 120 };
static int price(int row) { int p; if (row < 3) p = s_buy[row] < 0 ? 0 : PRICE[ITEM[s_buy[row]].rare]; else p = row == 3 ? 60 + 40 * R.set : 50 + 15 * R.level; return have(I_CROWN) ? p * 2 : p; }
static void match_over(int won) { if (won) { aw_match(1, 0); R.xp = (uint8_t)(R.xp + (R.type == N_BOSS ? 3 : R.type == N_RIVAL ? 2 : 1)); int m = R.type == N_BOSS ? 100 + 30 * R.world : R.type == N_RIVAL ? 60 : 35; m += 8 * R.world; if (have(I_BLIND)) m *= 3; earn(m); sfx(S_GREAT, 1); s_pickfor = 0; offer(R.type == N_BOSS ? 3 : R.type == N_RIVAL ? 2 : 0, -1); return; }
    if (have(I_SECWIND)) { R.have[I_SECWIND] = 0; R.up = 0; R.nholes = (uint8_t)(R.hole + 1); s_note = 1; hole_go(); return; } R.on = 0; R.stage = 0; if (R.world > R.best) R.best = R.world; s_won = 0; rsave(); s_state = ST_TOVER; s_t = 0; sfx(S_NO, 1); }
static void hole_next(void) { if (s_cm && R.game != G_MATCH) { cm_over(s_result); return; } if (R.game != G_MATCH) { if (s_result == 3) { s_pickfor = 0; offer(1, -1); } else { earn(s_result == 2 ? 45 : s_result == 1 ? 20 : 0); stop_done(); } return; }
    if (skins()) { if (++R.hole >= R.nholes) { if (!R.up || R.nholes >= 5) { aw_match(R.up ? 0 : 1, 1); stop_done(); return; } R.nholes++; } hole_go(); return; }      /* a tie on the last hole: one more, twice at most */
    R.hole++; const int left = R.nholes - R.hole; const int most = s_cm ? cm_left(left) : left, won = R.up > most || (left <= 0 && R.up > 0) ? 1 : -R.up > most || (left <= 0 && R.up < 0) ? -1 : 0; if (won || (left <= 0 && s_cm && cm_shared())) { if (s_cm) cm_over(won); else match_over(won > 0); return; } if (left <= 0) { R.nholes++; aw_extra(); } hole_go(); }
static NOINL void tour_menus(float dt) {
    const int a = hit(MOTE_BTN_A) && s_t > .2f, b = hit(MOTE_BTN_B) && s_t > .2f, dx = again(MOTE_BTN_RIGHT) - again(MOTE_BTN_LEFT), dy = again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP); int n = 0;
    switch (s_state) {
    case ST_TMAP: { float tx, ty; look_at(&tx, &ty); ty = CL(ty + s_peek, 0, WROWS * 8 - 106); const float k = 1 - expf(-dt * 4); s_mapx += (tx - s_mapx) * k; s_mapy += (ty - s_mapy) * k; if (s_go > 0) { const float was = s_go; s_go += dt * .62f; if (was < .22f && s_go >= .22f) sfx(S_DRIVE, 1); if (was < .93f && s_go >= .93f) sfx(S_GREEN, 1); if (s_go >= 1) { s_go = 0; enter_stop(R.row >= ROWS ? N_BOSS : s_node[R.row][s_msel]); } return; } if (held(MOTE_BTN_UP) || held(MOTE_BTN_DOWN)) s_peek = (int)CL(s_peek + (held(MOTE_BTN_DOWN) - held(MOTE_BTN_UP)) * 130 * dt, -260, 120); }
        if (dx) { s_peek = 0; int c = s_msel; for (int i = 0; i < COLS; i++) { c = (c + dx + COLS) % COLS; if (open_(c)) break; } if (c != s_msel) sfx(S_TICK, 1); s_msel = c; } if (hit(MOTE_BTN_RB) || hit(MOTE_BTN_LB)) { bag(1); return; } if (b || hit(MOTE_BTN_MENU)) { rsave(); tour_end(); return; } if (a) { sfx(S_SET, 1); s_peek = 0; if (R.row < ROWS) R.went[R.row] = (uint8_t)s_msel; const int from = R.col; (void)from; s_from_col = R.col; R.col = (uint8_t)s_msel; s_go = .001f; } return;
    case ST_TVS: if (a) { sfx(S_SET, 1); hole_go(); } return; case ST_TGAME: if (a) { sfx(S_SET, 1); hole_go(); } return;
    case ST_TPICK: n = s_npick; if (dx && s_sel < n) { s_sel = (s_sel + dx + n) % n; sfx(S_TICK, 1); } if (dy) { s_sel = s_sel < n ? n : n / 2; sfx(S_TICK, 1); } if (a && s_t > .5f) { if (s_sel < s_npick) { gain(s_pick3[s_sel]); sfx(S_BIRDIE, .8f); } else { earn(20); sfx(S_SET, 1); } if (s_pickfor) { s_pickfor = 0; to_map(); } else after_reward(); } return;
    case ST_TLEVEL: if (dy) { s_sel = (s_sel + dy + 3) % 3; sfx(S_TICK, 1); } if (a && s_t > .5f) { if (R.lv[s_sel] < 9) R.lv[s_sel]++; sfx(S_BIRDIE, .8f); stop_done(); } return;
    case ST_TSHOP: if (dx || dy) { s_sel = (s_sel + dx + dy * 3 + 6) % 6; sfx(S_TICK, 1); } if (b || (a && s_sel == 5)) { stop_done(); return; } if (a) { const int p = price(s_sel); if (!p || p > R.money || (s_sel == 3 && R.set > 3)) { sfx(S_NO, .6f); return; } earn(-p); sfx(S_BIRDIE, .7f); if (++s_awbuys >= 3) aw(105); if (s_sel < 3) { gain(s_buy[s_sel]); s_buy[s_sel] = -1; } else if (s_sel == 3) R.set++; else { R.level++; s_state = ST_TLEVEL; s_t = 0; s_sel = 0; } } return;
    case ST_TEVENT: { const Pt q = spot(R.row, R.col); const float k = 1 - expf(-dt * 5); s_mapy += (CL(q.y - 40, 0, WROWS * 8 - 62) - s_mapy) * k; s_mapx += (CL(q.x - 64, 0, 128) - s_mapx) * k; } if (s_evdone) { if (s_evdone == 2) { s_state = ST_TLEVEL; s_t = 0; s_sel = 0; return; } if (a) stop_done(); return; } if (dy) { s_sel ^= 1; sfx(S_TICK, 1); } if (a) answer(s_sel); return;
    case ST_TBAG: if (dx && s_nlist) { s_sel = (s_sel + dx + s_nlist) % s_nlist; sfx(S_TICK, 1); } if (dy && s_nlist > 3) { const int to = s_sel + dy * 3; if (to >= 0 && to / 3 <= (s_nlist - 1) / 3) { s_sel = to < s_nlist ? to : s_nlist - 1; sfx(S_TICK, 1); } } if (!s_all && hit(MOTE_BTN_RB) + hit(MOTE_BTN_LB)) { pg_turn(hit(MOTE_BTN_RB) ? 1 : -1); return; } if (b || hit(MOTE_BTN_RB) || (a && (s_all || !s_nlist))) { s_state = s_back; s_t = 0; s_sel = 0; return; } if (a) use(s_list[s_sel]); return;
    case ST_TPLACE: placing(dt); return;
    case ST_TCALL: view_goal(s_pinx, s_piny); confetti(s_sd[0].st, dt); if (s_t > .5f && hit(MOTE_BTN_RB)) { pg_open(PG_REPLAY); return; } if ((a && s_t > .5f) || s_t > (s_sd[0].st == 1 ? 6 : 3)) called(); return;
    case ST_THOLE: view_goal(s_pinx, s_piny); if (a && s_t > .5f) hole_next(); return;
    case ST_TOVER: if (a && s_t > .8f) tour_end(); return;
    case ST_TRIVAL: if (!s_note && s_t > .12f) { s_s = rival_shot(s_x, s_y, s_lie, s_tee, s_wind, s_mate && !s_who ? &s_mateskill : &s_skill); fingers(&s_s, s_mate && !s_who ? &s_mateskill : &s_skill); s_note = 1; s_golf = 0; } if (s_note) s_golf = CL((s_t - .5f) * 6, 0, 3); if (s_t > 1.15f || (hit(MOTE_BTN_A) && s_note)) { s_golf = 4; fire(); } return; } }
