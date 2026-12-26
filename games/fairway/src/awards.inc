/* The achievements (awards.h, from design/awards.py): what is counted, when each is earned, the banner that says so and the page that lists them.
 * They are looked for wherever the player's own ball is: the player's rounds, events, matches and Rogue Links. Practising a single hole does not count.
 * The numbers are places in the list of design/awards.py. */
#include "awards.h"
#pragma GCC push_options
#pragma GCC optimize("Os")      /* small rather than fast */
#define AWMAGIC 0x46574131u
typedef struct { uint32_t seed; uint8_t card[18], holes, one, three, chips; } AwRound;      /* a round that is on: my scores, how many holes were watched, one-putts, holes with three putts or more, chip-ins */
static struct { uint32_t magic, yards; uint8_t got[(NAWARD + 7) / 8], cards[(NITEM + 7) / 8], rounds[NCOURSE]; uint16_t holes, birdies, wet, branch, lands; uint8_t aces, done, beat, faces, majors;      /* bits: courses finished, beaten; kinds of golfer; majors won */
    uint8_t pure, birds, clean, irons, saves;      /* in a row: perfect strikes, birdies, holes without a bogey, holes without a wood, pars after a missed green */
    int8_t low; uint8_t extra, lost, power;      /* this match: the furthest down, on an extra hole, a skin lost, a power used */
    uint32_t key; uint8_t putts, sand, splash, pen, wood, gir, trap;      /* this hole; trap: played from a bunker by the green */
    AwRound rd[5]; } A;
static uint8_t s_awq[12], s_awn, s_awpic[169], s_awdirty; static float s_awt = -1, s_awlen, s_awfar; static uint32_t s_awev;
static struct { float x, y, d, drop; uint8_t lie; } s_aws;      /* the shot: from where, how far from the flag, how far down */
static int aw_got(int i) { return A.got[i >> 3] >> (i & 7) & 1; }
static int aw_count(void) { int n = 0; for (int i = 0; i < NAWARD; i++) n += aw_got(i); return n; }
static int bits_in(uint32_t v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
static int aw_cards(void) { int n = 0; for (unsigned i = 0; i < sizeof A.cards; i++) n += bits_in(A.cards[i]); return n; }
static NOINL void aw(int i) {
    if (aw_got(i)) return; A.got[i >> 3] |= (uint8_t)(1 << (i & 7)); s_awdirty = 1; if (s_awn < sizeof s_awq) s_awq[s_awn++] = (uint8_t)i;
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) { const char *q = AWTEXT; for (int k = 0; k < i * 2; k++) q += strlen(q) + 1; fprintf(stderr, "AWARD %d %s\n", i, q); }
#endif
    const int n = aw_count(); if (n >= NAWARD / 2) aw(126); if (n >= NAWARD - 1) aw(127); }
static void aw_save(void) { A.magic = AWMAGIC; mote->kv_save("awards", &A, sizeof A); s_awdirty = 0; }
/* how far along the ones that are counted are */
static int aw_prog(int i, int *of) {
    static const struct { uint8_t i; uint16_t of; } N[] = { { 5, 5 }, { 13, 10 }, { 35, 5 }, { 37, 50 }, { 39, 50 }, { 55, NFIXED }, { 57, NFIXED }, { 58, 10 }, { 70, OLDLAND }, { 89, 4 }, { 106, 32 }, { 107, 64 }, { 120, 100 }, { 121, 500 }, { 122, 2000 }, { 123, 100 }, { 124, 100 }, { 125, NGOLFER }, { 126, NAWARD / 2 }, { 127, NAWARD - 1 } };
    for (unsigned k = 0; k < sizeof N / sizeof *N; k++) if (N[k].i == i) { int most = 0; for (int c = 0; c < NCOURSE; c++) if (A.rounds[c] > most) most = A.rounds[c]; const int v[] = { A.aces, A.pure, A.saves, A.wet, A.branch, bits_in(A.done), bits_in(A.beat), most, bits_in(A.lands), bits_in(A.majors), aw_cards(), aw_cards(), A.holes, A.holes, A.holes, A.birdies, (int)(A.yards / 1760), bits_in(A.faces), aw_count(), aw_count() }; *of = N[k].of; return v[k] > N[k].of ? N[k].of : v[k]; } return -1; }
/* ---- what is played */
static int aw_on(void) { return s_tour ? !s_who && !s_mate : !s_prac; }
static int aw_hole_on(void) { return !s_tour || R.game == G_MATCH || R.game == G_FAMOUS; }      /* a real hole, not a game of skill */
static int aw_key(uint32_t *k) { int i = 4; if (s_tour) { if (!s_cm || R.game != G_MATCH || L_->off) return -1; *k = L_->seed + L_->round * 991u + 1; i = s_li; } else { *k = s_sv.seed + 7; if (s_ev) i = s_li; } return i; }
#include "stats.inc"
static AwRound *aw_round(void) {      /* the round this hole belongs to, or nothing: Rogue Links has none */
    uint32_t k; const int i = aw_key(&k); if (i < 0) return 0;
    AwRound *r = &A.rd[i]; if (r->seed != k) { memset(r, 0, sizeof *r); r->seed = k; } return r; }
static void aw_fire(void) {      /* struck */
    if (!aw_on()) return; const uint32_t key = mixup(s_sv.hole * 977u + (s_tour ? R.seed + R.row * 64u + R.hole : s_sv.seed)); if (s_sv.st == 1 || A.key != key) { A.key = key; A.putts = A.sand = A.splash = A.pen = A.wood = A.gir = A.trap = 0; }
    s_awev = 0; s_awfar = 0; s_aws.x = s_x; s_aws.y = s_y; s_aws.lie = (uint8_t)s_lie; s_aws.d = hypotf(s_x - s_pinx, s_y - s_piny); s_aws.drop = height(s_x, s_y, 0, 0) - height(s_pinx, s_piny, 0, 0); const int putt = s_s.club == PUTTER;
    if (!putt) { if (s_s.err == 0) { aw(12); if (A.pure < 250) A.pure++; if (A.pure >= 10) aw(13); if (s_power > 1.005f) aw(17); } else A.pure = 0; if (CLUB[s_s.club].kind == C_WOOD) A.wood = 1; if (s_lie == SAND && s_aws.d < 45) A.trap = 1; } else if (s_lie == GREEN && A.putts < 9) A.putts++; st_fire(); }
static void aw_events(int e) {
    if (!aw_on()) return; s_awev |= (uint32_t)e; if (e & EV_TRUNK) aw(38); if (e & EV_TREE && ++A.branch >= 50) { A.branch = 50; aw(39); } if (e & EV_LIP && s_s.club == PUTTER) aw(32);
    if (s_b.bounced) { const float d = hypotf(s_b.x - s_aws.x, s_b.y - s_aws.y); if (d > s_awfar) s_awfar = d; } }
static void aw_score(int st) {      /* the ball is in: the hole's score */
    const int par = H->par, d = st - par, h = s_sv.hole; AwRound *r = aw_round(); if (d == 0) aw(0); if (d == -1) aw(1); if (d == -2) aw(2); if (d <= -3) aw(3); if (d < 0) { if (A.birdies < 60000 && ++A.birdies >= 100) aw(123); if (++A.birds >= 3) { A.birds = 3; aw(6); } if (s_wind.n >= 9) aw(44); } else A.birds = 0;
    if (d <= 0) { if (++A.clean >= 9) { A.clean = 9; aw(7); } if (A.trap) aw(27); if (A.pen) aw(45); if (!A.gir) { if (++A.saves >= 5) { A.saves = 5; aw(35); } } } else { A.clean = 0; if (!A.gir) A.saves = 0; }
    if (r) { if (A.putts == 1 && ++r->one >= 9) aw(30); if (A.putts > 2) r->three++; }
    if (d < 0 && h == COURSE[1].first + 6) aw(60); if (d <= 0) { if (h == COURSE[1].first + 17) aw(61); if (h == COURSE[3].first + 11) aw(62); if (h == COURSE[6].first + 16) aw(65); if (h == COURSE[8].first + 14) aw(67); } if (d < 0 && h == COURSE[9].first + 17) aw(68); }
static void aw_ball(void) {      /* my ball has stopped, or is gone. The strokes do not hold the penalty yet */
    if (!aw_on()) return; st_ball(); const int in = s_b.st == B_IN, k = in ? GREEN : s_b.st == B_REST ? lie_at(s_b.x, s_b.y) : -1, putt = s_s.club == PUTTER, hole = aw_hole_on(), st = s_tour ? s_sd[0].st : s_sv.st, h = s_sv.hole, tee = s_aws.lie == TEE; const float d = hypotf(s_b.x - s_aws.x, s_b.y - s_aws.y), left = in ? 0 : hypotf(s_b.x - s_pinx, s_b.y - s_piny);
    if (k >= 0) { A.yards += (uint32_t)(d + .5f); if (A.yards >= 176000) aw(124); if (tee && s_s.club == DRIVER && !s_b.ported && k != ROOF) { if (d >= 300) aw(14); if (d >= 350) aw(15); if (d >= 400) aw(16); } }
    if (s_b.st == B_WET) { aw(36); if (++A.wet >= 50) { A.wet = 50; aw(37); } if (++A.splash >= 3) aw(46); A.pen = 1; } if (s_b.st == B_OUT) { aw(40); A.pen = 1; }
    if (k == SAND && !(s_aws.lie == SAND && d < 25) && ++A.sand >= 3) aw(42);
    if (k == GREEN && !putt) { if (s_s.sx * s_s.sx >= 3.9f && d > 20) aw(18); if (s_s.sy < 0 && !in && s_b.bounced && s_awfar - d >= 5 && !(s_awev & (EV_TREE | EV_TRUNK)) && !(s_b.mag & M_BACK)) aw(19); if (s_aws.d > 100 && left <= 1) aw(21); if (s_aws.lie == TREE) aw(43); if (s_awev & (EV_TREE | EV_TRUNK)) aw(47); if (s_awev & EV_SKIP) aw(116); if (s_awev & EV_BOING && MG.ntramp) aw(118);
        if (hole && tee && s_sv.st == 1) { if (H->par == 4 && s_s.club == DRIVER) aw(22); if (h == COURSE[4].first + 16) aw(64); if (h == COURSE[7].first + 15) aw(66); } }
    if (hole && k == GREEN && st <= H->par - 2) A.gir = 1;
    if (putt) { if (in) { if (d * 3 >= 30) aw(28); if (d * 3 >= 60) aw(29); if (s_aws.drop * 3 >= 2) aw(34); } else if (k == GREEN && left - CUPR * (MG.on ? MG.cup : 1) <= .09f) aw(33); }
    if (!in) return; if (!putt) { if (tee && (!hole || st == 1)) { aw(4); if (++A.aces >= 5) { A.aces = 5; aw(5); } } if (s_aws.d > 100) aw(20); if (s_aws.lie == SAND) aw(26); else if (!tee && s_aws.d <= 45) { aw(24); AwRound *r = hole ? aw_round() : 0; if (r && ++r->chips >= 2) aw(25); } }
    if (s_b.mag & M_FIRE) aw(115); if (s_b.ported) aw(117); if (hole) aw_score(st); }
static int aw_pending(void) { return s_awn; }
static int aw_waits(void) { if (!s_balled) { s_balled = 1; aw_ball(); } return s_awn && s_b.st != B_IN && aw_on(); }      /* counts the shot once; 1: there is something to show first */
static void aw_done(int st) {      /* a hole is over: my strokes, or 0 when nobody had to finish it */
    st_done(st); if (A.holes < 60000) A.holes++; if (A.holes >= 100) aw(120); if (A.holes >= 500) aw(121); if (A.holes >= 2000) aw(122); if (A.wood) A.irons = 0; else if (++A.irons >= 9) { A.irons = 9; aw(23); } s_awdirty = 1;
    const int par = H->par, c = s_sv.course; if (st >= par * 2 + 2) { aw(41); A.birds = A.clean = A.saves = 0; } else if (!st) A.birds = 0; AwRound *r = aw_round(); if (!r) return; const int i = s_sv.hole - CRS->first; if (i < 0 || i > 17 || !st) return; r->card[i] = (uint8_t)st; r->holes++;
    int n = 0, to = 0, two = 0, bird = 0, eagle = 0, even = 0; for (int q = 0; q < 18; q++) if (r->card[q]) { const int v = r->card[q] - hole_par(CRS->first + q); n++; to += v; two |= v == -2; eagle |= v <= -2; bird |= v == -1; even |= !v; } (void)two;
    if (c == 3 && i >= 10 && i <= 12) { int ok = 1; for (int q = 10; q < 13; q++) if (!r->card[q] || r->card[q] > hole_par(CRS->first + q)) ok = 0; if (ok) aw(63); }
    if (bird && eagle && even) aw(10); const int full = s_tour ? s_gamenow && n >= far_from() : s_ev ? ev_last() : s_sv.hole == CRS->first + CRS->n - 1; if (!full) return; st_round(n, to);
    if (st < par) aw(11); A.faces |= (uint8_t)(1 << s_golfer); if (A.faces == (1 << NGOLFER) - 1) aw(125); if (s_light == 4) aw(59);
    if (n == 18) { if (to < 0) aw(8); if (to <= -10) aw(9); if (r->holes >= 18 && !r->three) aw(31); if (A.rounds[c] < 200 && ++A.rounds[c] >= 10 && c != 2) aw(58);
        if (c == 2) { aw(69); int l = 0; while (l < NLAND && LAND[l].name != GC.land->name) l++; if (l < NLAND) A.lands |= (uint16_t)(1u << l); if (bits_in(A.lands) >= OLDLAND) aw(70); int asked = 0; for (int q = 0; q < NKNOB; q++) asked |= s_knob[q]; if (asked && !s_ev) aw(71); }
        else { const int t = turn_of(c); aw(48 + t); A.done |= (uint8_t)(1 << t); if (A.done == (1 << NFIXED) - 1) aw(55); if (to < 0) { aw(56); A.beat |= (uint8_t)(1 << t); if (A.beat == (1 << NFIXED) - 1) aw(57); } } }
    const uint32_t k = r->seed; memset(r, 0, sizeof *r); r->seed = k; }
/* ---- matches */
static void aw_match_hole(int won, int up) {      /* a hole of a match is over: up is what it stood at before */
    if (R.game == G_BOARDS && s_gbest == 3) aw(95); if (R.game == G_PUTTS && s_gbest == 5) aw(94); if (!aw_hole_on()) return; if (!R.hole) { A.low = 0; A.extra = A.lost = 0; } const int sk = skins() || friendly(RU_SKINS), worth = skins() ? 1 + up : 1 + L_->major; if (sk) { if (won > 0) { aw(77); if (worth >= 5) aw(78); } if (won < 0) A.lost = 1; }
    aw_done(s_sd[0].done && !cup_four() ? s_sd[0].st : 0); }
static void aw_low(void) { if (R.up < A.low) A.low = R.up; } static void aw_extra(void) { A.extra = 1; } static void aw_power(void) { if (!s_cm) A.power = 1; } static void aw_stop(void) { A.power = 0; }
static void aw_match(int won, int sk) {      /* and the match. sk: by skins */
    if (sk) { if (won > 0 && !A.lost) aw(79); if (won > 0) aw(72); return; } if (won == 0) aw(83); if (won <= 0) return; aw(72); if (s_cm && L_->level >= 2) aw(73); if (friendly(RU_STROKE)) return; if (A.low <= -3) aw(74); if (R.nholes - R.hole >= 5) aw(75); if (A.extra) aw(76);
    if (s_cm) return; aw(96); if (R.type == N_BOSS) { aw(108 + boss_of()); if (!A.power) aw(101); for (int i = 0; i < NITEM; i++) if (ITEM[i].type == TB_CURSE && have(i)) aw(102); } }
static void aw_prize(int pos) {      /* an event is over */
    if (pos != 1) return; const int t = L_->type; if (t == EV_STROKE) { aw(84); if (L_->major) { aw(88); if (s_li == L_CAREER && L_->level == 2) { static const uint8_t M[4] = { 13, 15, 16, 18 }; for (int i = 0; i < 4; i++) if (L_->name == M[i]) A.majors |= (uint8_t)(1 << i); if (A.majors == 15) aw(89); } } }
    if (t == EV_KNOCK) aw(91); if (t == EV_PIN) aw(92); if (t == EV_LONG) aw(93); if (t == EV_CUP) { aw(L_->team ? 81 : 80); int ok = 1; for (int i = 0; i < 5; i++) if (L_->card[i] < 0) ok = 0; if (ok) aw(82); } s_awdirty = 1; }
static void aw_card(int i) { A.cards[i >> 3] |= (uint8_t)(1 << (i & 7)); s_awdirty = 1; const int n = aw_cards(); if (n >= 32) aw(106); if (n >= NITEM) aw(107); }
static void aw_worlds(int w) { for (int i = 1; i <= w && i <= NWORLD; i++) aw(96 + i); }
static void aw_load(void) {      /* the first time: what older saves can show for */
#ifdef MOTE_HOST
    if (getenv("FW_AWARDS")) { memset(&A, 0, sizeof A); for (int i = 0; i < NAWARD; i++) if ((int)(mixup((uint32_t)i + 9) % 100) < atoi(getenv("FW_AWARDS"))) A.got[i >> 3] |= (uint8_t)(1 << (i & 7)); A.wet = 37; A.holes = 312; A.yards = 71000; return; }      /* so many in a hundred, for pictures */
#endif
    if (mote->kv_load("awards", &A, sizeof A) >= 40 && A.magic == AWMAGIC) return; memset(&A, 0, sizeof A); const int was = s_golfer;
    for (int t = 0; t < NFIXED; t++) for (s_golfer = 0; s_golfer < NGOLFER; s_golfer++) { const int c = course_at(t), b = *best_round(c); if (!b) continue; aw(48 + t); A.done |= (uint8_t)(1 << t); A.faces |= (uint8_t)(1 << s_golfer); if (b < COURSE[c].par) { aw(8); aw(56); A.beat |= (uint8_t)(1 << t); } if (b <= COURSE[c].par - 10) aw(9); } s_golfer = was;
    if (A.done == (1 << NFIXED) - 1) aw(55); if (A.beat == (1 << NFIXED) - 1) aw(57); if (A.faces == (1 << NGOLFER) - 1) aw(125); if (C.wins) aw(84); if (C.majors) { aw(88); } if (C.titles) aw(87); aw_worlds(R.best > R.world ? R.best : R.world); if (R.best) aw(96); for (int i = 0; i < NITEM; i++) if (R.have[i]) aw_card(i); s_awn = 0; }
/* ---- pictures */
static inline uint16_t aw_dot(const uint8_t *pic, int g, int x, int y) {      /* of the fifteen by fifteen */
    const uint16_t *T = AWTILE[g]; if (!y || !x) return x == 14 || y == 14 ? T[3] : T[0]; if (x == 14 || y == 14) return T[3]; const int v = pic[(y - 1) * 13 + x - 1]; return v > 1 ? AWPAL[v - 2] : T[(y > 6 ? 2 : 1) + (v ? 3 : 0)]; }
static int aw_group(int i) { int g = 0; while (AWFIRST[g + 1] <= i) g++; return g; }
static void aw_icon(uint16_t *fb, const uint8_t *pic, int i, int x0, int y0, int dim) { const int g = aw_group(i); for (int y = 0; y < 15; y++) if ((unsigned)(y0 + y) < 128) for (int x = 0; x < 15; x++) { uint16_t c = aw_dot(pic, g, x, y); if (dim) { const int m = ((c >> 11) * 2 + (c >> 5 & 63) + (c & 31) * 2) / 3; c = (uint16_t)((m * 8 >> 5) << 11 | (m * 18 >> 5) << 5 | (m * 11 >> 5)); } fb[(y0 + y) * 128 + x0 + x] = c; } }
static const char *aw_text(int k) { const char *q = AWTEXT; while (k--) q += strlen(q) + 1; return q; }
/* ---- the banner */
/* The game stands still while they are shown, one after the other, each for its full time: after my shot, or once the score has been called. */
static int aw_may(void) {
    if (s_ld.on || s_state == ST_LOAD || s_state == ST_SWING || s_state == ST_FLY || s_state == ST_TRIVAL) return 0; if (s_state == ST_AFTER) return s_balled && s_b.st != B_IN && !(s_tour && (s_who || s_mate)); return !AWCALL || s_t > .8f; }
static float aw_time(void) { return s_awn > 2 ? 1.5f : 2.2f; }
static int aw_step(float dt) {      /* 1: wait */
    if (R.on && !s_cm) { if (R.money >= 500) aw(104); if (R.set > 3) aw(103); } if (!aw_may()) return 0; if (s_awdirty) aw_save(); if (s_stdirty) st_save(); if (!s_awn) return 0;
    if (s_awt < 0) { const int i = s_awq[0]; unpack_tight(AWPIC + AWAT[i / 6], s_tmp, 13, 78, 7); memcpy(s_awpic, s_tmp + i % 6 * 169, 169); s_awt = 0; s_awlen = aw_time(); sfx(S_PURE, 1); sfx(S_SET, .7f); return 1; }
    s_awt += dt; if (s_awt > s_awlen) { s_awt = -1; for (int k = 1; k < s_awn; k++) s_awq[k - 1] = s_awq[k]; s_awn--; } return s_awn > 0; }
static void aw_banner(uint16_t *fb) {
    if (s_awt < 0 || !s_awn) return; const float end = s_awlen, in = s_awt < .18f ? s_awt / .18f : s_awt > end - .18f ? (end - s_awt) / .18f : 1; const int y = (int)(in * 20) - 20, i = s_awq[0]; const char *q = aw_text(i * 2);
    for (int j = 0; j < 20; j++) if (y + j >= 0) for (int x = 0; x < 128; x++) fb[(y + j) * 128 + x] = j == 19 ? GOLD : RGB(18, 30, 46); aw_icon(fb, s_awpic, i, 2, y + 2, 0); if (y > -3) { small(fb, "ACHIEVEMENT", 21, y + 3, PALE); small(fb, q, 21, y + 11, GOLD); } }
/* ---- the page */
static int s_awsel; static float s_awtop;
static void aw_open(void) { load_stop(); s_painted = -1; s_lkok = 0; for (int g = 0; g < (NAWARD + 5) / 6; g++) unpack_tight(AWPIC + AWAT[g], s_work + g * 1014, 13, 78, 7); s_state = ST_AWARDS; s_t = 0; }
static void aw_menus(int dx, int dy) {
    if (dx) s_awsel = (s_awsel + dx + NAWARD) % NAWARD; if (dy) s_awsel = (s_awsel + dy * 8 + NAWARD) % NAWARD; const int j = hit(MOTE_BTN_RB) - hit(MOTE_BTN_LB); if (j) { const int g = (aw_group(s_awsel) + j + NAWGROUP) % NAWGROUP; s_awsel = AWFIRST[g]; } if (dx || dy || j) sfx(S_TICK, 1);
    const float to = CL(s_awsel / 8 * 16 - 32, 0, (NAWARD + 7) / 8 * 16 - 80); s_awtop += (to - s_awtop) * .3f; if (fabsf(to - s_awtop) < .6f) s_awtop = to; }
static void aw_page(uint16_t *fb) {
    static const char *const G[NAWGROUP] = { "SCORING", "LONG GAME", "SHORT GAME", "IN TROUBLE", "THE COURSES", "BEST HOLES", "MATCHES", "TOURNAMENTS", "ROGUE LINKS", "BOSSES AND MAGIC", "THE LONG HAUL" }; char t[40], *p; for (int i = 0; i < 128 * 128; i++) fb[i] = RGB(16, 24, 36); const int top = (int)(s_awtop + .5f), blink = (int)(s_time * 3) & 1;
    for (int i = 0; i < NAWARD; i++) { const int x = i % 8 * 16, y = 13 + i / 8 * 16 - top; if (y < -2 || y > 93) continue; aw_icon(fb, s_work + i * 169, i, x, y, !aw_got(i)); }
    { const int x = s_awsel % 8 * 16 - 1, y = 12 + s_awsel / 8 * 16 - top; const uint16_t c = blink ? GOLD : WHITE; for (int k = 0; k < 17; k++) { PUT(fb, x + k, y, c); PUT(fb, x + k, y + 16, c); PUT(fb, x, y + k, c); PUT(fb, x + 16, y + k, c); } }
    box(fb, 0, 0, 128, 12, RGB(24, 40, 58)); small(fb, G[aw_group(s_awsel)], 3, 3, WHITE); p = num(t, aw_count()); p = add(p, " OF "); num(p, NAWARD); small(fb, t, 125 - small_w(t), 3, GOLD);
    box(fb, 0, 93, 128, 35, RGB(24, 40, 58)); box(fb, 0, 93, 128, 1, RGB(70, 104, 120)); const char *n = aw_text(s_awsel * 2), *w = aw_text(s_awsel * 2 + 1); smid(fb, n, 64, 97, aw_got(s_awsel) ? GOLD : PALE); int of, v = aw_prog(s_awsel, &of), y = 106; if (small_w(w) <= 122) { smid(fb, w, 64, y, WHITE); }
    else { int cut = 0; for (int i = 0; w[i]; i++) if (w[i] == ' ') { memcpy(t, w, i < 39 ? i : 39); t[i < 39 ? i : 39] = 0; if (i < 39 && small_w(t) <= 122) cut = i; } memcpy(t, w, cut); t[cut] = 0; smid(fb, t, 64, y, WHITE); y += 7; smid(fb, w + cut + 1, 64, y, WHITE); }
    if (aw_got(s_awsel)) smid(fb, "DONE!", 64, 120, RGB(140, 236, 110)); else if (v >= 0) { p = num(t, v); p = add(p, " OF "); num(p, of); smid(fb, t, 64, 120, BLUE); } }
#pragma GCC pop_options
