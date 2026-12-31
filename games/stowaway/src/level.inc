/* The ship, deck by deck. Rooms are drawn by hand (rooms/<kind>.txt, packed into rooms.h by design/rooms.py); here they are chosen, fitted together,
 * and the result is walked through on paper before anybody sees it: from every place you can get to there is a way to the exit with no bomb and no rope,
 * or the deck is thrown away and another one made. Two layers: 0 the decks, 1 behind the hull, joined by hatches at the same spot in both. */
#include "rooms.h"
#define RW 10
#define RH 8
#define EDGE 3
#define NDOOR 8
#define NCELL (MW * MH)
#define NOWHERE 0xffff
typedef struct { int8_t deck, gw, gh, start, exit, style, slide; int8_t off[6]; uint8_t need[36], up[36]; uint16_t tries, rests, ladders; } Plan;      /* need: 1 left, 2 right, 4 up, 8 down; up: the way below is climbed, not fallen down; off: how far each column has slid */
static Plan s_plan; static struct { int16_t x, y; } s_door[NDOOR]; static int s_ndoor; static int s_lw, s_lh; static uint32_t s_gen; static uint8_t s_seen[2 * NCELL / 8 + 1], s_good[2 * NCELL / 8 + 1], s_used[NROOM / 8 + 1], s_lately[NROOM / 8 + 1]; static uint16_t s_queue[2 * NCELL]; static int s_qn;
static int s_wares; static uint8_t s_before[NROOM / 8 + 1];      /* s_lately as it was when this deck was begun: with it a run that is gone on with finds the same deck */
static uint32_t g_rand(void) { s_gen ^= s_gen << 13; s_gen ^= s_gen >> 17; s_gen ^= s_gen << 5; return s_gen; }
static int g_in(int n) { return (int)((g_rand() >> 4) % (uint32_t)n); }
#define BIT(a, i) ((a)[(i) >> 3] >> ((i) & 7) & 1)
#define SET(a, i) ((a)[(i) >> 3] |= (uint8_t)(1 << ((i) & 7)))
/* ------------------------------------------------ where a hero can go. A place is a cell he can be still in: feet on something, or on a ladder */
#include "zone_data.inc"
static int s_soft;      /* 1: think of everything that can break as broken: weak floors, glass and what it held, crates */
/* the lanes of the sliders and lifts, in squares: where the top of the platform goes. Drawn into the rooms: a run of - , a column of | in the middle of a hole three wide */
#define NMOVER 8
#define MOVW 15      /* half as wide as it is */
typedef struct { uint8_t x0, y0, x1, y1, lift; } Mover; static Mover s_mover[NMOVER]; static int s_nmover;
/* two rings that are one place, each at the end of its floor with hull behind it, so nobody has to walk through one to get by: ( and ) in the rooms */
#define NHOOP 4
static uint8_t s_hoop[NHOOP][2]; static int s_nhoop; static int hoop_at(int x, int y) { for (int i = 0; i < s_nhoop; i++) if (s_hoop[i][0] == x && s_hoop[i][1] == y) return i; return -1; }
static char g_look(int l, int x, int y) { if (TWO) { int o = l != s_flip; if (o) y = s_lh - 1 - y; if (y < 0) return '#'; char c = s_maps[0][y][x]; return c == (o ? '^' : 'V') ? '#' : o && c == 'V' ? '^' : c >= 'a' ? s_soft ? '.' : '#' : c; } char c = s_maps[l][y][x]; if (c == '.' && !l && s_liq[y * 3 + 2][x * 3 + 1] & LAVA) return '^'; if (c >= 'a') return s_soft && c != 'd' ? '.' : '#'; return c; }

#ifdef MOTE_HOST
static char s_cls[2][MH][MW];      /* the desk's robot looks for its way in the middle of play */
#else
#define s_cls ((char (*)[MH][MW])((char *)s_dark + 2 * MH * MW))
#endif
static int s_fast;      /* while the route finder runs, every square is looked up once and kept: '~' is water */
static inline char g_at(int l, int x, int y) { if ((unsigned)x >= MW || (unsigned)y >= MH) return '#'; if (s_fast) { char q = s_cls[l][y][x]; return q == '~' ? '.' : q & 127; } return g_look(l, x, y); }
static inline int g_wet(int l, int x, int y) { if (s_fast) return (unsigned)x < MW && (unsigned)y < MH && (s_cls[l][y][x] == '~' || s_cls[l][y][x] & 128); return (TWO ? l == s_flip : !l) && !s_soft && (unsigned)x < MW && (unsigned)y < MH && s_liq[y * 3 + 2][x * 3 + 1] & WATER; }
static inline int g_open(int l, int x, int y) { return g_at(l, x, y) != '#'; }
static int g_thin(int l, int x, int y) { char c = g_at(l, x, y); return c == '=' || (c == 'H' && g_at(l, x, y - 1) != 'H' && g_at(l, x, y - 1) != '#'); }
static int g_foot(int l, int x, int y) { return !g_open(l, x, y + 1) || g_thin(l, x, y + 1); }
static int g_rest(int l, int x, int y) { char c = g_at(l, x, y); return c != '#' && c != '^' && (c == 'H' || g_foot(l, x, y) || g_wet(l, x, y)); }
static int g_fall(int l, int x, int y) { for (;; y++) { char c = g_at(l, x, y); if (c == '#' || c == 'O' || y >= MH) return -1; if (g_wet(l, x, y)) return y; if (g_foot(l, x, y)) return c == '^' ? -1 : y; } }
static int g_clear(int l, int x0, int x1, int y0, int y1) { if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { char c = g_at(l, x, y); if (c == '#' || c == 'O') return 0; } return 1; }
/* a thin platform the hero would come down on in the middle of a jump */
static int g_ledge(int l, int x0, int x1, int y) { if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } for (int x = x0; x <= x1; x++) if (g_thin(l, x, y) || g_thin(l, x, y - 1)) return 1; return 0; }
/* no spikes to brush against: on the far side anywhere on the way down, on the near side below the start */
static int g_safe(int l, int n, int s, int y0, int y1) { for (int y = y0; y <= y1; y++) if (g_at(l, n + s, y) == '^' || (y1 > y0 && g_at(l, n - s, y) == '^')) return 0; return 1; }
enum { WALK = 1, DROPOFF, THROUGH, CLIMBUP, CLIMBDN, JUMP, HATCH, SWIM, TURN, RIDE, HOOP };
/* where a ring at (x, y) drops you, k squares to one side, once the place is turned over; -1 against a wall, -2 on spikes */
static int s_nring; static uint8_t s_ring[16][2]; static int g_near(int l, int x0, int x1, int y0, int y1) { if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } for (int i = 0; i < s_nring; i++) { int x = s_ring[i][0], y = l == s_flip ? s_ring[i][1] : s_lh - 1 - s_ring[i][1]; if (x >= x0 - 1 && x <= x1 + 1 && y >= y0 && y <= y1) return 1; } return 0; }      /* a ring in the way of a jump would turn the place over in the middle of it */
static int g_turned(int l, int x, int y, int k) { int m = l ^ 1, Y = s_lh - 1 - y, s = k > 0 ? 1 : -1; for (int i = s; k && i != k + s; i += s) if (!g_open(m, x + i, Y) || !g_open(m, x + i, Y + 1)) return -1; int t = Y; while (t < s_lh && g_open(m, x + k, t) && !(g_foot(m, x + k, t) && (t > Y + 2 || !g_open(m, x + k, t + 1)))) t++; return g_at(m, x + k, t) == '^' ? -2 : t < s_lh && g_open(m, x + k, t) ? t : -1; }
/* nothing in the way of the platform or of whoever is on it */
static int lane_ok(int l, const Mover *q) { int a = q->x0 - q->lift, b = q->x1 + q->lift; if (!g_clear(l, a, b, q->y0 - 2, q->y1)) return 0; for (int y = q->y0 - 2; y <= (q->lift ? q->y1 : q->y0 - 1); y++) for (int x = a; x <= b; x++) { char c = g_at(l, x, y); if (c == '^' || c == 'H' || c == '=') return 0; } return 1; }
static int hoop_side(int l, int x, int y) { int a = g_open(l, x - 1, y), b = g_open(l, x + 1, y), s = b ? 1 : -1; if (a == b || g_wet(l, x, y) || g_at(l, x, y) != '.' || !g_foot(l, x, y) || g_at(l, x, y - 1) != '.' || !g_open(l, x + s, y - 1) || g_at(l, x + s, y) != '.' || !g_foot(l, x + s, y)) return 0; return s; }      /* which way out of it, or 0 if it cannot stand there */
static int lanes_ok(void) { for (int i = 0; i < s_nhoop; i++) { int x = s_hoop[i][0], y = s_hoop[i][1], s = hoop_side(0, x, y); if (!s || s_maps[0][y + 1][x] != '#' || s_maps[0][y + 1][x + s] != '#') return 0; } for (int i = 0; i < s_nmover; i++) if (!lane_ok(0, &s_mover[i])) return 0; return 1; }
/* a place from which you get on, or on to which you get off */
static int lane_port(int l, const Mover *q, int x, int y) {
    if (x < q->x0 - 2 || x > q->x1 + 2 || y < q->y0 - 1 || y > (q->lift ? q->y1 : q->y0) || !g_rest(l, x, y) || !g_foot(l, x, y) || g_at(l, x, y) == 'H' || !g_open(l, x, y - 1)) return 0; int e = x < q->x0 ? q->x0 : x > q->x1 ? q->x1 : x, up = y == q->y0 && !q->lift; if (!g_clear(l, x, e, y - 1 - up, y)) return 0; for (int k = x; k != e; k += e > k ? 1 : -1) if (k != x && g_at(l, k, y) == '^') return 0; return 1; }
typedef int (*Edge)(int l, int x, int y, int kind);      /* told each move; stop when it answers 1 */
/* never counts on stopping dead in front of spikes */
static int moves(int l, int x, int y, Edge f) {
#define GO(L, X, Y, K) do { if (f(L, X, Y, K)) return 1; } while (0)
    if (g_wet(l, x, y)) {      /* swimming: any way there is water, and out over a rim one higher */
        for (int d = 0; d < 4; d++) { int X = x + (d == 0) - (d == 1), Y = y + (d == 2) - (d == 3); if (g_wet(l, X, Y) && g_open(l, X, Y) && g_open(l, X, Y - 1)) GO(l, X, Y, SWIM); } if (!g_wet(l, x, y - 1) && !g_thin(l, x, y - 1) && !g_thin(l, x, y - 2) && g_clear(l, x, x, y - 2, y - 1)) for (int s = -1; s <= 1; s += 2) if (g_rest(l, x + s, y - 1) && g_foot(l, x + s, y - 1) && !g_open(l, x + s, y) && g_open(l, x + s, y - 2) && g_at(l, x + 2 * s, y - 1) != '^') GO(l, x + s, y - 1, SWIM); return 0; }
    int foot = g_foot(l, x, y), lad = g_at(l, x, y) == 'H', tall = g_open(l, x, y - 1), t;
    for (int s = -1; s <= 1; s += 2) { int n = x + s; if (!g_open(l, n, y) || g_at(l, n, y) == '^') continue; if (!foot && (!tall || !g_open(l, n, y - 1))) continue; if (tall && !g_open(l, n, y - 1) && g_at(l, x, y + 1) == 'H') continue; if (g_rest(l, n, y)) GO(l, n, y, WALK); if (!g_foot(l, n, y) && (t = g_fall(l, n, y)) >= 0 && g_safe(l, n, s, y, t) && !(TWO && g_near(l, x, n, y - 1, t))) GO(l, n, t, DROPOFF); }
    if (foot && g_at(l, x, y + 1) == '=' && !g_thin(l, x, y + 2) && (t = g_fall(l, x, y + 1)) >= 0) GO(l, x, t, THROUGH);
    if (g_at(l, x, y + 1) == 'H') GO(l, x, y + 1, CLIMBDN); else if (lad && !foot && (t = g_fall(l, x, y)) >= 0) GO(l, x, t, CLIMBDN);
    if (lad && tall && g_open(l, x, y - 2) && g_rest(l, x, y - 1)) GO(l, x, y - 1, CLIMBUP);
    if (tall && foot) {
        int slow = s_theme == HULK || light_deck(), most = slow ? 4 : 3; if (TWO) for (int u = 1; u <= 3 && g_open(l, x, y - u); u++) if (g_at(l, x, y - u) == 'O') { for (int k = -1; k <= 1; k++) if ((t = g_turned(l, x, y - u, k)) >= 0) GO(l ^ 1, x + k, t, TURN); break; }
        for (int u = 1; u <= 2; u++) if (g_open(l, x, y - u - 1) && g_thin(l, x, y - u + 1) && g_rest(l, x, y - u) && g_at(l, x, y - u + 1) == '=' && g_clear(l, x, x, y - u - 1, y)) GO(l, x, y - u, JUMP);
        for (int s = -1; s <= 1; s += 2) {
            for (int u = 1; u <= most; u++) { int n = x + s, v = y - u, block = !g_open(l, n, v + 1); if (!g_rest(l, n, v) || !g_foot(l, n, v) || g_at(l, n + s, v) == '^') continue; if (!g_clear(l, x, x, y - (u < most ? u + 1 : most), y)) continue; if (u == most && !block) continue; if (u > 1 && (g_thin(l, x, y - 1) || (u > 2 && g_thin(l, x, y - 2)) || (u > 3 && g_thin(l, x, y - 3)))) continue; if (!block && !g_open(l, n, v - 1)) continue; GO(l, n, v, JUMP); }
            int hi = g_clear(l, x, x, y - 3, y), lo = g_clear(l, x, x, y - 2, y); for (int d = 2; d <= (slow ? 6 : 4) && (hi || lo); d++) {
                int n = x + s * d; if (!g_clear(l, x + s, n - s, y - 2, y)) break; if (d > 2 && !g_clear(l, x + s, n - s, y - 3, y)) break; if (d > 2 && !hi) break; if (d > 4 && !g_clear(l, x, n - s, y - 5, y)) break; if (slow && d > 3 && (g_ledge(l, x, n, y - 1) || g_ledge(l, x, n, y - 3))) break; if (TWO && g_near(l, x, n, y - 4, y)) break; if (g_ledge(l, x, n - s, y)) break; int full = hi && g_clear(l, x + s, n, y - 3, y - 2);
                int over = g_ledge(l, n, n, y); if (!over && g_clear(l, n, n, y - 1, y) && (full || (d == 2 && g_open(l, n, y - 2) && g_at(l, x + s, y) != '^' && (g_foot(l, x + s, y) || g_fall(l, x + s, y) >= 0)))) { if (g_rest(l, n, y) && g_foot(l, n, y)) { if (g_safe(l, n, s, y - 2, y)) GO(l, n, y, JUMP); } else if (!g_foot(l, n, y) && (t = g_fall(l, n, y)) >= 0 && g_safe(l, n, s, y - 2, t) && !(TWO && g_near(l, n, n, y, t))) GO(l, n, t, JUMP); }
                if (full && d <= 3 && !g_thin(l, n, y - 1) && g_clear(l, n, n, y - 2, y - 1) && g_rest(l, n, y - 1) && g_foot(l, n, y - 1) && g_at(l, n + s, y - 1) != '^' && g_at(l, n + s, y - 2) != '^') GO(l, n, y - 1, JUMP);
                if (full && d == 2 && g_at(l, n + s, y - 2) != '^' && g_rest(l, n, y - 2) && g_foot(l, n, y - 2)) GO(l, n, y - 2, JUMP);
            }
        }
    }
    if (tall && foot && !l && !TWO) for (int i = 0; i < s_nmover; i++) { const Mover *q = &s_mover[i]; if (!lane_port(l, q, x, y) || !lane_ok(l, q)) continue;
        for (int Y = q->y0 - 1; Y <= (q->lift ? q->y1 : q->y0); Y++) for (int X = q->x0 - 2; X <= q->x1 + 2; X++) { if (X == x && Y == y) continue; if (q->lift ? abs(X - q->x0) < 2 || (Y == y && abs(x - q->x0) < 2) : X >= q->x0 && X <= q->x1) continue; if (lane_port(l, q, X, Y)) GO(l, X, Y, RIDE); }
        if (!q->lift) for (int X = q->x0 + 1; X < q->x1; X++) if ((t = g_fall(l, X, q->y0)) >= 0 && !(X == x && t == y)) GO(l, X, t, RIDE); }
    if (foot && !l && !TWO && (t = hoop_at(x, y)) >= 0) GO(l, s_hoop[t ^ 1][0], s_hoop[t ^ 1][1], HOOP);
    for (int i = 0; i < s_ndoor; i++) if (s_door[i].x == x && s_door[i].y == y && foot && g_rest(l ^ 1, x, y)) GO(l ^ 1, x, y, HATCH);
    return 0;
}
/* while a deck is made nothing lives on it yet, so the list of things is free to hold every move that reach() found, for stuck() to follow backwards */
static int s_making, s_en; 
#define s_edge_to ((uint16_t *)(void *)&s_stuff)
#define NEDGE ((int)(sizeof s_stuff / 2))
static void e_note(int v) { if (s_en < NEDGE) s_edge_to[s_en] = (uint16_t)v; s_en++; }
static int s_node; static int e_reach(int l, int x, int y, int k) { (void)k; int i = l * NCELL + y * MW + x; if (s_making) e_note(i); if (!BIT(s_seen, i)) { SET(s_seen, i); s_from[i] = (uint16_t)s_node; s_queue[s_qn++] = (uint16_t)i; } return 0; }
static int e_good(int l, int x, int y, int k) { (void)k; return BIT(s_good, l * NCELL + y * MW + x); }
#define CELL_L(i) ((i) >= NCELL)
#define CELL_X(i) ((i) % NCELL % MW)
#define CELL_Y(i) ((i) % NCELL / MW)
static NOINL void classify(void) { s_fast = 0; for (int l = 0; l < 2; l++) for (int y = 0; y < s_lh; y++) for (int x = 0; x < s_lw; x++) { char c = g_look(l, x, y); s_cls[l][y][x] = g_wet(l, x, y) ? c == '.' ? '~' : (char)(c | 128) : c; } }
/* both of these can stop when the frame's share of time is gone, and go on in the next one: while a deck is made the picture must run smoothly */
static uint32_t s_due; static int s_slice, s_rq; static int late(void) { return s_slice && (int32_t)((uint32_t)mote->micros() - s_due) >= 0; }
static NOINL void reach_begin(int start) { classify(); s_fast = 0; memset(s_seen, 0, sizeof s_seen); s_qn = s_rq = 0; s_en = 0; SET(s_seen, start); s_from[start] = NOWHERE; s_queue[s_qn++] = (uint16_t)start; }
static NOINL int reach_on(void) { s_fast = 1; while (s_rq < s_qn) { s_node = s_queue[s_rq++]; moves(CELL_L(s_node), CELL_X(s_node), CELL_Y(s_node), e_reach); if (s_making) e_note(NOWHERE); if (!(s_rq & 15) && late()) break; } s_fast = 0; return s_rq >= s_qn; }
static void reach(int start) { int was = s_slice; s_slice = 0; reach_begin(start); reach_on(); s_slice = was; }
/* how many of the places you can get to have no way on to the exit; the first of them in *bad */
/* (straight after reach, on the same squares) */
static int s_sq, s_se, s_smore;
static void stuck_begin(int exit) { memset(s_good, 0, sizeof s_good); SET(s_good, exit); s_smore = 1; s_sq = -1; }
static NOINL int stuck_on(void) {
    int kept = s_making && s_en <= NEDGE; s_fast = 1; for (;;) { if (s_sq < 0) { if (!s_smore) break; s_smore = 0; s_sq = s_qn - 1; s_se = s_en - 1; }
        while (s_sq >= 0) { int i = s_queue[s_sq--]; if (kept) { int ok = BIT(s_good, i); for (s_se--; s_se >= 0 && s_edge_to[s_se] != NOWHERE; s_se--) if (!ok && BIT(s_good, s_edge_to[s_se])) { ok = 1; SET(s_good, i); s_smore = 1; } } else if (!BIT(s_good, i) && moves(CELL_L(i), CELL_X(i), CELL_Y(i), e_good)) { SET(s_good, i); s_smore = 1; } if (!(s_sq & 31) && late()) { s_fast = 0; return 0; } } }
    s_fast = 0; return 1;
}
static int stuck_count(int *bad) { int n = 0; *bad = -1; for (int q = 0; q < s_qn; q++) if (!BIT(s_good, s_queue[q])) { n++; if (*bad < 0) *bad = s_queue[q]; } return n; }
static int stuck(int exit, int *bad) { int was = s_slice; s_slice = 0; stuck_begin(exit); stuck_on(); s_slice = was; return stuck_count(bad); }
/* a hole with no way out gets a ladder, up to the nearest place that has one */
static char s_mark[2][MH][MW];      /* what is to stand there: put out when the deck is finished; - is kept clear for a platform or a ring */
static NOINL int rescue(void) {
    int best = 99, bx = 0, by = 0, bl = 0, bt = 0; for (int q = 0; q < s_qn; q++) { int i = s_queue[q]; if (BIT(s_good, i)) continue; int l = CELL_L(i), x = CELL_X(i), y = CELL_Y(i); if (!g_foot(l, x, y)) continue;
        for (int r = y; r > y - 16; r--) { char c = g_at(l, x, r); if ((c != '.' && c != 'H') || !g_open(l, x, r - 1) || (!l && !TWO && s_mark[0][r][x] == '-')) break; if (r < y && g_open(l, x, r - 1) && y - r < best) for (int s = -1; s <= 1; s += 2) { int j = l * NCELL + r * MW + x + s; if (g_rest(l, x + s, r) && BIT(s_seen, j) && BIT(s_good, j)) { best = y - r; bx = x; by = y; bl = l; bt = r; } } } }
    if (best == 99) return 0; for (int r = bt + 1; r <= by; r++) { if (TWO) s_maps[0][bl ? s_lh - 1 - r : r][bx] = 'H'; else s_maps[bl][r][bx] = 'H'; } s_plan.ladders++; return 1;
}
/* ------------------------------------------------ choosing rooms */
static uint32_t s_ship;
#include "vault.inc"
#include "dust_put.inc"
static char r_at(int r, int mir, int x, int y) { const Room *m = &ROOM[r]; return room_sq(m->at + y * m->w + (mir ? m->w - 1 - x : x)); }
static int16_t s_put[36]; static uint8_t s_sub[36];      /* room + 1, times 2, and mirrored; which square of it */
static int fits(int r, int gx, int gy) {
    const Room *m = &ROOM[r]; int w = m->w / RW, h_ = m->h / RH; if (m->mv && (TWO || s_nmover + (m->mv & 15) > NMOVER || s_nhoop + (m->mv >> 4 & 3) * 2 > NHOOP)) return 0; if (gx + w > s_plan.gw || gy + h_ > s_plan.gh || (w > 1 && s_plan.off[gx] != s_plan.off[gx + 1])) return 0;
    for (int j = 0; j < h_; j++) for (int i = 0; i < w; i++) { int c = (gy + j) * 6 + gx + i; if ((m->kind == K_DUST && s_plan.need[c] & (j == h_ - 1 ? 12 : 15)) || (m->kind >= K_LUNG && s_plan.need[c] & ((j ? 0 : 4) | (j == h_ - 1 ? 8 : 0)))) return 0; if (s_put[c] || (w * h_ > 1 && (c == s_plan.start || c == s_plan.exit))) return 0; } return 1;
}
static void place(int r, int mir, int gx, int gy) { const Room *m = &ROOM[r]; SET(s_used, r); s_nmover += m->mv & 15; s_nhoop += (m->mv >> 4 & 3) * 2; for (int j = 0; j < m->h / RH; j++) for (int i = 0; i < m->w / RW; i++) { int c = (gy + j) * 6 + gx + i; s_put[c] = (int16_t)(r * 2 + 2 + mir); s_sub[c] = (uint8_t)(j << 4 | i); } }
/* any room of these kinds that fits, not used on this deck, and rather one not seen for a while */
#define CLOSED (1u << K_CARD | 1u << K_HOLLOW | 1u << K_RACE | 1u << K_NEST | 1u << K_VEND | 1u << K_WORKS)      /* these have no way through on the right */
static int s_must; static int choose(uint32_t kinds, int gx, int gy) { for (int fresh = 1; fresh >= 0; fresh--) { int n = 0, got = -1; for (int r = 0; r < NROOM; r++) { if (!(kinds >> ROOM[r].kind & 1) || (s_must && !(ROOM[r].mv & s_must)) || BIT(s_used, r) || (fresh && BIT(s_lately, r))) continue; if (fits(r, gx, gy) && g_in(++n) == 0) { int mir = g_in(2); if (1u << ROOM[r].kind & CLOSED) { int c = gy * 6 + gx, L = 0, Rr = 0; for (int j = 0; j < ROOM[r].h / RH; j++) { L |= s_plan.need[c + j * 6] & 1; Rr |= s_plan.need[c + j * 6 + ROOM[r].w / RW - 1] & 2; } if (L && Rr) { n--; continue; } if (L) mir = 0; if (Rr) mir = 1; } got = r * 2 + mir; } } if (got >= 0) { place(got >> 1, got & 1, gx, gy); return 1; } } return 0; }
/* ------------------------------------------------ the way through, and how the columns stand against each other */
enum { DOWN, UP, ACROSS, SPIRAL, CHASM, NSTYLE };
static int s_pc; static void go_to(int c) { Plan *p = &s_plan; int d = c - s_pc; if (d == 1) { p->need[s_pc] |= 2; p->need[c] |= 1; } if (d == -1) { p->need[s_pc] |= 1; p->need[c] |= 2; } if (d == 6) { p->need[s_pc] |= 8; p->need[c] |= 4; } if (d == -6) { p->need[s_pc] |= 4; p->need[c] |= 8; p->up[c] = 1; } s_pc = c; }
static void go_x(int x) { while (s_pc % 6 != x) go_to(s_pc + (x > s_pc % 6 ? 1 : -1)); }
static void go_y(int y) { while (s_pc / 6 != y) go_to(s_pc + (y > s_pc / 6 ? 6 : -6)); }
static void slide(int gw) {      /* floors that never run on level for long */
    int8_t *o = s_plan.off; int k = s_plan.slide = (int8_t)g_in(6), v = 0, d = g_in(2) ? 1 : -1, lo = 0; for (int x = 0; x < gw; x++) { o[x] = (int8_t)v; if (k == 0) v += 2 * d; else if (k == 1) v = v ? 0 : 3 * d; else if (k == 2) v += (x < (gw - 1) / 2 ? 3 : -3) * d; else { int s = g_in(10); s = s < 3 ? 0 : s < 5 ? 1 : s < 8 ? 2 : 3; v += g_in(2) ? s : -s; if (v > 3) v -= 2 * s; if (v < -3) v += 2 * s; } }
    for (int x = 0; x < gw; x++) if (o[x] < lo) lo = o[x]; int hi = 0; for (int x = 0; x < gw; x++) { o[x] = (int8_t)(o[x] - lo); if (o[x] > hi) hi = o[x]; } if (hi > 6) for (int x = 0; x < gw; x++) o[x] = (int8_t)(o[x] * 6 / hi);
}
static int zone_kind(void) { static const uint8_t Z[NPLACE] = { 0, K_TIDE, K_LADLE, K_CRANE, K_LUNG }; return s_plan.deck > 0 && !TWO ? Z[s_theme] : 0; }
static NOINL int plan(int gw, int gh) {
    memset(s_put, 0, sizeof s_put); memset(s_used, 0, sizeof s_used); Plan *p = &s_plan; memset(p->need, 0, sizeof p->need); memset(p->up, 0, sizeof p->up); memset(&s_nook, 0, sizeof s_nook); p->gw = (int8_t)gw; p->gh = (int8_t)gh; slide(gw); if ((s_dustw || zone_kind()) && gw > 1) { int x = g_in(gw - 1); if (g_in(2)) p->off[x] = p->off[x + 1]; else p->off[x + 1] = p->off[x]; }
    int st = p->style, sx = g_in(gw), flip = g_in(2); if (st == DOWN || st == UP) { int s = st == DOWN ? 1 : -1, y = s > 0 ? 0 : gh - 1; s_pc = y * 6 + sx; p->start = (int8_t)s_pc; for (int k = 0; k < gh; k++, y += s) { int to = g_in(gw), x = s_pc % 6; if ((!k || k == gh - 1) && to == x) to = x ? x - 1 : 1; go_x(to); if (k < gh - 1) go_y(y + s); } }
    if (st == ACROSS) { int x = flip ? gw - 1 : 0, s = flip ? -1 : 1; s_pc = g_in(gh) * 6 + x; p->start = (int8_t)s_pc; for (int k = 1; k < gw; k++) { go_x(x + k * s); go_y(g_in(gh)); } }
    if (st == SPIRAL) { int x0 = flip ? gw - 1 : 0, x1 = gw - 1 - x0, top = g_in(3) > 0, y0 = top ? 0 : gh - 1, y1 = gh - 1 - y0, mx = 1 + g_in(gw - 2); s_pc = y0 * 6 + x0; p->start = (int8_t)s_pc; go_x(x1); go_y(y1); go_x(mx); go_y(1 + g_in(gh - 2)); }
    if (st == CHASM) { int c = 1 + g_in(gw - 2), s = flip ? 1 : -1; s_pc = c + s; p->start = (int8_t)s_pc; go_x(c); go_y(gh - 1); go_x(c + (g_in(3) ? -s : s)); }
    p->exit = (int8_t)s_pc; if (p->start == p->exit) return 0;
    if (!choose(1u << K_START, p->start % 6, p->start / 6) || !choose(1u << K_EXIT, p->exit % 6, p->exit / 6)) return 0;
    if (s_dustw && p->tries < 150) {      /* the copying machine's room first, it is the hardest to place: any of its rooms, anywhere beside the way, closed above and below. -1: draw another plan */
        int nr = 0, got = -1, at_ = 0; for (int r = K_AT[K_DUST]; r < K_AT[K_DUST + 1]; r++) { int n = 0, a = 0; if (!dust_fits(r - K_AT[K_DUST]) || (p->tries < 90 && r - K_AT[K_DUST] != dust_pick())) continue; for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { int k = 0; for (int i = -1; i < 3; i++) if (x + i >= 0 && x + i < gw) k |= p->need[y * 6 + x + i] | p->need[(y + (y < gh - 1)) * 6 + x + i]; if (k && fits(r, x, y) && g_in(++n) == 0) a = y * 6 + x; } if (n && g_in(++nr) == 0) { got = r; at_ = a; } } if (got < 0) return -1; place(got, g_in(2), at_ % 6, at_ / 6); }
    if (s_denw && p->tries < 150) {      /* the box for the small hero: beside the way, never on it, and always with a door to it */
        const int r = K_AT[K_NEST + s_denw - 1]; int n = 0, c = 0, m = 0; for (int q = 0; q < gh * 6; q++) { if (q % 6 >= gw || p->need[q] || !fits(r, q % 6, q / 6)) continue; for (int s = 0; s < 2; s++) { const int x = q % 6 + (s ? 1 : -1); if (x < 0 || x >= gw || !p->need[q + (s ? 1 : -1)] || g_in(++n)) continue; c = q; m = s; } }
        if (!n) return -1; place(r, m, c % 6, c / 6); p->need[c] |= m ? 2 : 1; p->need[c + (m ? 1 : -1)] |= m ? 1 : 2; }
    if (p->tries < 150) for (int f = 0; f < NFIND; f++) { static const uint8_t K[NFIND] = { K_HOLLOW, K_CARD, K_LIGHTS, 0, K_RACE }; if (!(s_findw >> f & 1) || !K[f]) continue; int got = 0; for (int k = 0; k < 40 && !got; k++) { int x = g_in(gw), y = g_in(gh); if (k < 28 && !p->need[y * 6 + x]) continue; got = choose(1u << K[f], x, y); } if (!got) return 0; }
    const int z = zone_kind(); if (z && p->tries < 150) for (int first = 1, n = 1 + (g_in(3) == 0); n; n--) {      /* a room or two with the great thing of this zone, on the way if one fits there */
        int c = -1, m = 0; for (int q = 0; q < gh * 6; q++) { if (q % 6 >= gw) continue; int ok = 0; for (int r = K_AT[z]; r < K_AT[z + 1] && !ok; r++) ok = !BIT(s_used, r) && fits(r, q % 6, q / 6); if (!ok) continue; const int w = p->need[q] ? 4 : 1; m += w; if (g_in(m) < w) c = q; } if (c < 0) { if (first && p->tries < 60) return -1; break; } first = 0; for (int k = 0; k < 6 && !choose(1u << z, c % 6, c / 6); k++) { } }
    int hall = 1 + g_in(gw * gh > 15 ? 3 : 2); for (int k = 0; k < 24 && hall; k++) if (choose(1u << K_HALL, g_in(gw), g_in(gh))) hall--;
    if (!TWO && g_in(5) < 2 && p->tries < 150) { s_must = 48; for (int k = 0; k < 8 && !s_nhoop; k++) (void)choose(1u << K_BIG | 1u << K_HALL | 1u << K_SIDE, g_in(gw), g_in(gh)); s_must = 0; }      /* two decks in five are sure of a pair of rings */
    if (!TWO && p->deck > 0 && p->tries < 150) { if (g_in(4) == 0) { s_must = 128; for (int k = 0; k < 8 && !choose(1u << K_BIG | 1u << K_HALL, g_in(gw), g_in(gh)); k++) { } } s_must = 64; for (int k = 0, n = p->deck < 2 ? 0 : p->deck < 12 ? 1 + (g_in(4) + p->deck > 8) : p->deck - 10; k < 14 && n; k++) n -= choose(1u << K_BIG | 1u << K_HALL | 1u << K_SIDE, g_in(gw), g_in(gh)); s_must = 0; }      /* and from the third on of a laser or two, in the last part of up to four, one in four of a glass door and mirrors */
    int big = 1 + g_in(gw * gh / 8 + 1); for (int k = 0; k < 14 && big; k++) if (choose(1u << K_BIG, g_in(gw), g_in(gh))) big--;
    for (int c = 0; c < gh * 6; c++) { if (c % 6 >= gw || !p->need[c] || s_put[c]) continue; if (s_theme >= NTHEME && g_in(100) < (TWO ? 60 : 62) && choose(1u << (K_HULK + s_theme - HULK), c % 6, c / 6)) continue; if (!choose(1u << K_SIDE | 1u << K_DROP | 1u << K_LAND | 1u << K_SHAFT, c % 6, c / 6)) return 0; }
    for (int c = 0; c < gh * 6; c++) { if (c % 6 >= gw || s_put[c] || g_in(100) < 14) continue; if (s_theme >= NTHEME && g_in(100) < 40 && choose(1u << (K_HULK + s_theme - HULK), c % 6, c / 6)) continue; choose(g_in(100) < 62 ? 1u << K_POCKET : 1u << K_SIDE | 1u << K_LAND | 1u << K_DROP, c % 6, c / 6); }      /* one in seven stays solid hull */
    return 1;
}
static void stamp(int l, int r, int mir, int X, int Y) {
    const Room *m = &ROOM[r]; if (m->kind == K_DUST) dust_stamp(r - K_AT[K_DUST], mir, X, Y); if (m->kind >= K_NEST) { static const uint8_t A[3][3] = { { 3, 1, 7 }, { 4, 2, 6 }, { 2, 0, 7 } }; const uint8_t *a = A[m->kind - K_NEST]; s_nook.kind = (uint8_t)(m->kind - K_NEST + 1); s_nook.dir = mir ? -1 : 1; s_nook.X = (uint8_t)X; s_nook.Y = (uint8_t)Y; s_nook.room = (uint8_t)(r - K_AT[K_NEST]); s_nook.mir = (uint8_t)mir; const int in = m->kind == K_VEND ? 8 : 9; s_nook.x0 = (uint8_t)(X + (mir ? 9 - in : a[0])); s_nook.x1 = (uint8_t)(X + (mir ? 9 - a[0] : in)); s_nook.y0 = (uint8_t)(Y + a[1]); s_nook.y1 = (uint8_t)(Y + a[2]); } int once = g_in(2); (void)once; for (int y = 0; y < m->h; y++) for (int x = 0; x < m->w; x++) { char c = r_at(r, mir, x, y), t = '.', k = 0; int q = g_in(100); if (mir) c = c == '<' ? '>' : c == '>' ? '<' : c == '{' ? '}' : c == '}' ? '{' : c == '/' ? '`' : c == '`' ? '/' : c == ',' ? '\'' : c == '\'' ? ',' : c;
        switch (c) { case 'S': t = '#'; k = '#'; break; case 'f': t = 'f'; break; case 'd': t = 'd'; k = '#'; break; case 'T': t = 'w'; find_stamp(c, X + x, Y + y, mir, y + 1 < m->h ? r_at(r, mir, x, y + 1) : 0); break; case ':': case '"': t = 'f'; k = c; find_stamp(c, X + x, Y + y, mir, 0); break; case ']': case '[': k = c; find_stamp(c, X + x, Y + y, mir, 0); break; case 'Y': if (ROOM[r].kind >= K_CARD && ROOM[r].kind <= K_RACE) { k = '2'; break; } k = c; break; case ';': t = 's'; break; case '0': k = ROOM[r].kind == K_LUNG ? Z_LUNG : ROOM[r].kind == K_LADLE ? Z_LADLE : ROOM[r].kind == K_CRANE ? Z_CRANE : ROOM[r].kind == K_TIDE ? Z_BASIN : k; break; case '#': case '=': case 'H': case '^': case '_': case 'v': case '-': case '|': case '(': case ')': t = c; break; case 'n': case '*': t = c; break; case '1': t = q < 50 ? '#' : '.'; break; case '2': t = q < 55 ? '=' : '.'; break; case '3': t = q < 50 ? '^' : '.'; break; case '?': k = q < 45 ? 'o' : q < 66 ? 'p' : q < 71 ? 'b' : q < 76 ? 'r' : 0; break; case 'm': if (q < 62) k = 'w'; break; case 'h': if (q < 75) k = 'h'; break; case '.': case ' ': break; default: k = c; }
        if (m->kind >= K_NEST && in_den(X + x, Y + y) && t != 'd') { t = '#'; k = '#'; }      /* shut, until he is there */
        if (t == '.' && !k && (ROOM[r].kind == K_RACE || ROOM[r].kind == K_LIGHTS || ROOM[r].kind == K_DUST || (ROOM[r].kind >= K_LUNG && ROOM[r].kind <= K_CRANE))) k = '-'; s_maps[l][Y + y][X + x] = t; s_mark[l][Y + y][X + x] = k; }      /* where time counts nothing is put in the way */
    if (m->kind >= K_NEST) for (int i = 1; i < 3; i++) s_mark[l][Y + 6][DENX - s_nook.dir * i] = '-';      /* before the way in nothing stands, and no hatch: UP means one thing there */
}
/* the back of a hatch: a place behind the hull whose own hatch lands on somewhere you can stand; a passage has two */
static int s_wants, s_hid = -1;      /* 1 a trader, 2 a vat, 4 the sealed case, 8 the door to a hidden world, 16 its relic, 32 the forge; the hatch that only the Lens shows */
static int secret_of(int deck) {      /* where on the ship the hidden way runs: it is another deck in another ship, but always in reach */
    int a = 1 + (int)(s_ship >> 19 & 1), f = 9 + (int)(s_ship >> 22 & 1), r = 5 + (int)(s_ship >> 25 & 1); return deck == a ? 4 : deck == 4 ? 8 : s_side && deck == r ? 16 : deck == f ? 32 : 0;
}
static int b_want, b_tries;
static int basin(int x, int y) {      /* where the tide will come nobody can go through a hatch: he swims */
    int B = -1; for (int i = 0; i < NCELL && B < 0; i++) if (s_mark[0][i / MW][i % MW] == Z_BASIN) B = i; if (B < 0) return 0; const int X = B % MW; int Y = B / MW; while (Y < s_lh - 2 && s_maps[0][Y + 1][X] == '.') Y++; if (y > Y || y < Y - 2) return 0;
    for (int i = X; i != x; i += x > X ? 1 : -1) if (s_maps[0][Y][i] == '#') return 0; return 1; }
static NOINL int behind(int more) {      /* -1: there is more to do */
    static uint8_t busy[MH / 4 + 1][MW / 4 + 1]; int did = 0; if (!more) { s_hid = -1; int must = secret_of(s_plan.deck); s_wants = (s_plan.deck > 0 && g_in(100) < ((s_plan.deck & 3) == 1 ? 95 : 45)) | (g_in(100) < 34) << 1 | must;
    b_want = 3 + (s_plan.gw * s_plan.gh > 16) + g_in(2); b_tries = 0; memset(busy, 0, sizeof busy); }
    while (b_want > 0 && s_ndoor < NDOOR - 1 && b_tries++ < 240) { if (!(b_tries & 3) && did++ && late()) { b_tries--; return -1; } int tries = b_tries;
        int kd = s_wants & 4 ? K_SEAL : s_wants & 8 ? K_GATE : s_wants & 16 ? K_RELIC : s_wants & 32 ? K_FORGE : s_wants & 1 && tries < 120 ? K_SHOP : s_wants & 2 && tries < 170 ? K_VAT : K_BACK, r = K_AT[kd] + g_in(K_AT[kd + 1] - K_AT[kd]), mir = g_in(2); if (BIT(s_used, r) || (tries < 180 && kd == K_BACK && BIT(s_lately, r))) continue; const Room *m = &ROOM[r]; int dx[2], dy[2], n = 0; for (int y = 0; y < m->h; y++) for (int x = 0; x < m->w; x++) if (r_at(r, mir, x, y) == '@' && n < 2) { dx[n] = x; dy[n++] = y; } if (!n) continue;
        for (int k = 0; k < (n > 1 ? 60 : 10); k++) {
            int i = s_queue[g_in(s_qn)], x = CELL_X(i), y = CELL_Y(i), a = g_in(n), X = x - dx[a], Y = y - dy[a]; if (CELL_L(i) || X < 1 || Y < 1 || X + m->w > s_lw - 1 || Y + m->h > s_lh - 1) continue; int ok = 1;
            for (int d = 0; d < n && ok; d++) { int px = X + dx[d], py = Y + dy[d]; ok = !basin(px, py) && g_rest(0, px, py) && g_at(0, px, py) == '.' && !g_open(0, px, py + 1) && g_open(0, px, py - 1) && BIT(s_seen, py * MW + px) && !s_mark[0][py][px] && g_at(0, px - 1, py) != '^' && g_at(0, px + 1, py) != '^' && g_at(0, px - 1, py) != 'H' && g_at(0, px + 1, py) != 'H'; for (int e = 0; e < s_ndoor; e++) if (abs(s_door[e].x - px) < 4 && abs(s_door[e].y - py) < 3) ok = 0; if (abs(px * T - (int)s_doorx) < 30 && abs(py * T - (int)s_doory) < 30) ok = 0; if (abs(px * T - (int)s_exitx) < 30 && abs(py * T - (int)s_exity) < 30) ok = 0; }
            for (int q = Y / 4; q <= (Y + m->h - 1) / 4 && ok; q++) for (int p = X / 4; p <= (X + m->w - 1) / 4; p++) if (busy[q][p]) ok = 0; if (!ok) continue;
            for (int q = Y / 4; q <= (Y + m->h - 1) / 4; q++) for (int p = X / 4; p <= (X + m->w - 1) / 4; p++) busy[q][p] = 1;
            stamp(1, r, mir, X, Y); SET(s_used, r); for (int d = 0; d < n; d++) { s_door[s_ndoor].x = (int16_t)(X + dx[d]); s_door[s_ndoor++].y = (int16_t)(Y + dy[d]); s_mark[1][Y + dy[d]][X + dx[d]] = 0; } if (kd == K_GATE || kd == K_FORGE) s_hid = s_ndoor - 1; if (kd >= K_SEAL && kd <= K_FORGE) { s_wants &= 3; b_want++; } b_want -= n; if (kd == K_SHOP) s_wants &= ~1; if (kd == K_VAT) s_wants &= ~2; break;
        }
    } return !(s_wants & 60);
}
static int find_mark(char c) { for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (s_mark[0][y][x] == c) return y * MW + x; return -1; }
/* one try; 1 when it is sound */
#ifdef MOTE_HOST
static int s_why[8], s_blame[NROOM];
#define NO(k) (s_why[k]++, 0)
#else
#define NO(k) 0
#endif
/* ------------------------------------------------ the joins. Rooms are drawn whole; where two meet, a way is cut to suit the pair of them */
static int col_x(int gx) { return EDGE + gx * RW; } static int row_y(int gx, int gy) { return EDGE + s_plan.off[gx] + gy * RH; }
static void cut(int x, int y, char c) { if (x < EDGE || x >= s_lw - EDGE || y < EDGE || y >= s_lh - 1 || s_mark[0][y][x] == '#' || s_maps[0][y][x] == 'f' || s_maps[0][y][x] == 'w') return; s_maps[0][y][x] = c; if (c == '#') s_mark[0][y][x] = 0; }
static int near_door(int x, int y) { for (int i = -1; i <= 1; i++) for (int j = -2; j <= 0; j++) if ((unsigned)(x + i) < MW && y + j > 0 && (s_mark[0][y + j][x + i] == 'D' || s_mark[0][y + j][x + i] == 'E')) return 1; return 0; }
static int same_room(int a, int b) { return s_put[a] && s_put[a] == s_put[b]; }
/* side by side: 0 shut, 1 a door, 2 a crawl, 3 a window high up, 4 no wall at all */
static void join_side(int c, int how) {
    int gx = c % 6, x = col_x(gx) + RW - 1, a = row_y(gx, c / 6), b = row_y(gx + 1, c / 6), lo = (a > b ? a : b) + 1, hi = (a < b ? a : b) + RH - 2; if (!s_put[c] || !s_put[c + 1]) how = 0;
    for (int i = 0; i < 2; i++) for (int y = 1; y < RH - 1; y++) if (how != 4) cut(x + i, (i ? b : a) + y, '#'); if (!how) return; int y0 = how == 1 ? hi - 1 - g_in(2) : how == 2 ? hi : lo, y1 = how == 3 ? lo + 1 : hi; if (y0 < lo) y0 = lo;
    for (int y = y0; y <= y1; y++) for (int i = 0; i < 2; i++) if (s_maps[0][y][x + i] == '#') cut(x + i, y, '.'); 
    for (int i = 0; i < 2; i++) for (int y = y0; y <= y1; y++) if (s_maps[0][y][x + (i ? 2 : -1)] == '#' && how != 4) cut(x + (i ? 2 : -1), y, '.');
    if (how == 4) for (int i = 0; i < 2; i++) for (int y = (i ? b : a) + 1; y < (i ? b : a) + RH - 1; y++) if (s_maps[0][y][x + i] == '#' && (y < lo || y > hi) && s_maps[0][y][x + (i ? 2 : -1)] != '#') cut(x + i, y, '.');      /* the taller room keeps its height right up to the step */
}
static int shut_in(int c) { return s_put[c] && ROOM[(s_put[c] - 2) >> 1].kind >= K_DUST; }      /* no hole in the floor or the ceiling of these */
/* one above the other: 0 shut, 1 a hole, 2 a wide gap, 3 a floor you drop through, 4 no floor at all */
static void join_down(int c, int how) {
    int gx = c % 6, X = col_x(gx), y = row_y(gx, c / 6) + RH - 1, up = s_plan.up[c]; if (!s_put[c] || !s_put[c + 6] || shut_in(c) || shut_in(c + 6)) how = 0; int w = how == 1 ? 2 + g_in(2) : how == 2 ? 4 + g_in(2) : how == 3 ? 3 + g_in(4) : how == 4 ? 8 : 0, x0 = 1 + g_in(9 - w > 0 ? 9 - w : 1);
    for (int x = 0; x < RW; x++) { int in = how && x >= x0 && x < x0 + w && !near_door(X + x, y); if (!in) { if (s_maps[0][y][X + x] != '_' && s_maps[0][y][X + x] != 'v') cut(X + x, y, '#'); cut(X + x, y + 1, '#'); } else { cut(X + x, y, how == 3 ? '=' : '.'); if (s_mark[0][y][X + x] != '#') s_mark[0][y][X + x] = 0; cut(X + x, y + 1, '.'); } }
    if (!how) return; int m = x0 + w / 2; if (!up && g_in(3)) return;
    if (how == 3 || g_in(2)) { int x = X + (how == 3 ? m : g_in(2) ? x0 : x0 + w - 1); if (s_maps[0][y][x] == '#') return; for (int r = y; r < s_lh - 2; r++) { char q = s_maps[0][r][x]; if (q == '#' || q == '_' || q == 'v' || q == '^') break; cut(x, r, 'H'); } }      /* a ladder */
    else for (int r = y + 2, s = g_in(2); r < y + RH - 1; r += 2, s ^= 1) for (int i = 0; i < 2; i++) { int x = X + m + (s ? i : -1 - i); if (s_maps[0][r][x] == '.') cut(x, r, '='); }      /* or steps */
}
static NOINL void joins(void) {
    int gw = s_plan.gw, gh = s_plan.gh, open = 18 + g_in(45); for (int c = 0; c < gh * 6; c++) { int x = c % 6, n = s_plan.need[c]; if (x >= gw) continue;
        if (x + 1 < gw && !same_room(c, c + 1)) { int q = g_in(100), how = n & 2 ? (q < open ? 4 : q < 88 ? 1 : 2) : q < 26 ? 0 : q < 26 + open ? 4 : q < 88 ? 1 : q < 94 ? 2 : 3; if (s_plan.style == CHASM && (n & 12) == 12) how = q < 75 ? 4 : 1; join_side(c, how); }
        if (c / 6 + 1 < gh && !same_room(c, c + 6)) { int q = g_in(100), how = n & 8 ? (q < 30 ? 1 : q < 60 ? 2 : q < 80 ? 3 : 4) : q < 45 ? 0 : q < 62 ? 1 : q < 78 ? 2 : q < 90 ? 3 : 4; if (s_plan.style == CHASM && n & 8) how = 4; join_down(c, how); } }
    for (int x = 0; x < gw; x++) for (int i = 0; i < RW; i++) { int X = col_x(x) + i, y = row_y(x, 0); cut(X, y, '#'); y = row_y(x, gh - 1) + RH - 1; if (s_maps[0][y][X] != '_' && s_maps[0][y][X] != 'v') cut(X, y, '#'); }
    for (int y = 0; y < s_lh; y++) { s_maps[0][y][EDGE] = '#'; s_mark[0][y][EDGE] = 0; s_maps[0][y][s_lw - EDGE - 1] = '#'; s_mark[0][y][s_lw - EDGE - 1] = 0; }
    /* a ladder that leads nowhere is taken away */
    for (int x = EDGE; x < s_lw - EDGE; x++) for (int y = 1; y < s_lh - 1; y++) if (s_maps[0][y][x] == 'H' && s_maps[0][y - 1][x] != 'H') { int e = y; while (s_maps[0][e][x] == 'H') e++; int use = s_maps[0][y - 1][x] != '#'; for (int r = y; r < e - 2 && !use; r++) for (int s = -1; s <= 1; s += 2) if (g_open(0, x + s, r) && g_foot(0, x + s, r)) use = 1; if (!use) for (int r = y; r < e; r++) s_maps[0][r][x] = '.'; y = e; }
}
static int s_from_, s_to_, s_pass, s_tries;
static uint16_t s_star[24]; static int s_nstar;
static NOINL int attempt(int gw, int gh) {
    memset(&s_find, 0, sizeof s_find); memset(&s_dust, 0, sizeof s_dust); s_nstar = s_nmover = s_nhoop = 0; memset(s_liq, 0, sizeof s_liq); s_lw = gw * RW + EDGE * 2; s_lh = gh * RH + EDGE * 2; memset(s_maps, '#', sizeof s_maps); memset(s_mark, 0, sizeof s_mark); s_ndoor = 0; s_plan.ladders = 0; { int q, more = 5; while ((q = plan(gw, gh)) < 0 && more--) s_nmover = s_nhoop = 0; if (q <= 0) return NO(0); }
    for (int x = 0; x < gw; x++) if (gh * RH + EDGE * 2 + s_plan.off[x] > s_lh) s_lh = gh * RH + EDGE * 2 + s_plan.off[x];
    for (int c = 0; c < gh * 6; c++) if (s_put[c] && !s_sub[c]) stamp(0, (s_put[c] - 2) >> 1, s_put[c] & 1, col_x(c % 6), row_y(c % 6, c / 6)); joins();
    for (int y = 1; y < s_lh - 1; y++) for (int x = 1; x < s_lw - 1; x++) { char *c = &s_maps[0][y][x]; if (*c == '_' || *c == 'v') *c = (char)(s_maps[0][y + 1][x] != '#' ? '#' : *c | 128); }      /* sunken floors, where there is hull enough */
    for (int i = 0; i < NCELL; i++) { char *c = &s_maps[0][i / MW][i % MW]; if (*c & 128) *c = (*c & 127) == 'v' ? '^' : '.'; }
    for (int y = 1; y < s_lh - 1; y++) for (int x = 1; x < s_lw - 1; x++) { char *c = &s_maps[0][y][x]; if (*c == 'n') *c = TWO ? 'V' : '.'; if (TWO && (*c == 'k' || *c == 'g')) *c = '.'; if (*c == '*') { *c = '.'; if (s_nstar < 24) s_star[s_nstar++] = (uint16_t)(y * MW + x); } if ((*c == '^' && s_maps[0][y + 1][x] != '#') || (*c == 'V' && s_maps[0][y - 1][x] != '#')) *c = '.'; }      /* spikes stand on something */
    s_nmover = 0; for (int y = 1; y < s_lh - 1; y++) for (int x = 1; x < s_lw - 1; x++) { char c = s_maps[0][y][x]; if (c != '-' && c != '|') continue; int n = 0, d = c == '|'; while (s_maps[0][y + n * d][x + n * !d] == c) { s_maps[0][y + n * d][x + n * !d] = '.'; s_mark[0][y + n * d][x + n * !d] = '-'; n++; } if (n < (d ? 3 : 5) || s_nmover >= NMOVER) return NO(6); Mover *q = &s_mover[s_nmover++]; *q = (Mover){ (uint8_t)x, (uint8_t)y, (uint8_t)(x + (n - 1) * !d), (uint8_t)(y + (n - 1) * d), (uint8_t)d }; if (!lane_ok(0, q)) return NO(6); }
    s_nhoop = 0; for (int y = 1; y < s_lh - 1; y++) for (int x = 1; x < s_lw - 1; x++) { if (s_maps[0][y][x] != '(') continue; int best = 9999, bx = 0, by = 0; for (int Y = y - 15; Y < y + 16; Y++) for (int X = x - 19; X < x + 20; X++) if (Y > 0 && X > 0 && Y < s_lh && X < s_lw && s_maps[0][Y][X] == ')' && abs(X - x) + abs(Y - y) < best) { best = abs(X - x) + abs(Y - y); bx = X; by = Y; }
        if (best == 9999 || s_nhoop > NHOOP - 2) return NO(6); s_maps[0][y][x] = s_maps[0][by][bx] = '.'; s_hoop[s_nhoop][0] = (uint8_t)x; s_hoop[s_nhoop++][1] = (uint8_t)y; s_hoop[s_nhoop][0] = (uint8_t)bx; s_hoop[s_nhoop++][1] = (uint8_t)by; for (int k = -1; k < 2; k++) s_mark[0][y][x + k] = s_mark[0][by][bx + k] = '-'; }
    if (!lanes_ok()) return NO(6);
    int a = find_mark('D'), b = find_mark('E'); if (a < 0 || b < 0) return 0; s_doorx = a % MW * T + 6; s_doory = a / MW * T + T; s_exitx = b % MW * T + 6; s_exity = b / MW * T + T;
    s_from_ = a; s_to_ = b; s_pass = s_tries = 0; return 1;
}
/* the rings that turn the place over: always half way between a floor and a ceiling, so the way back is as good as the way there, and never over spikes */
static NOINL void rings(void) { s_nring = 0; s_hid = -1; int want = 4 + s_plan.gw * s_plan.gh / 4; for (int k = -s_nstar; k < 900 && (k < 0 || s_nring < want) && s_nring < 16; k++) { int x = k < 0 ? s_star[-1 - k] % MW : 4 + g_in(s_lw - 8), y = k < 0 ? s_star[-1 - k] / MW : 4 + g_in(s_lh - 8), a = y, b = y, ok = 1; if (s_maps[0][y][x] != '.' || (k >= 0 && s_mark[0][y][x] == '-')) continue; while (s_maps[0][a - 1][x] == '.') a--; while (s_maps[0][b + 1][x] == '.') b++; int n = b - a + 1; if (s_maps[0][a - 1][x] != '#' || s_maps[0][b + 1][x] != '#' || n < 5 || n > 7 || b - y < 2 || y - a < 2 || b - y > 3 || y - a > 3) continue; for (int i = 0; i < s_nring; i++) if (k >= 0 && abs(s_ring[i][0] - x) < 7 && abs(s_ring[i][1] - y) < 6) ok = 0; if (!BIT(s_seen, b * MW + x) && !BIT(s_seen, NCELL + (s_lh - 1 - a) * MW + x) && k >= 0 && k < 600) continue; if (abs(x * T - (int)s_doorx) < 30 && abs(y * T - (int)s_doory) < 60) continue; if (abs(x * T - (int)s_exitx) < 30 && abs(y * T - (int)s_exity) < 60) continue;
        for (int d = -2; d <= 2 && ok; d++) if (g_turned(0, x, y, d) == -2 || g_turned(1, x, s_lh - 1 - y, d) == -2) ok = 0; if (!ok) continue; s_maps[0][y][x] = 'O'; s_mark[0][y][x] = 0; s_ring[s_nring][0] = (uint8_t)x; s_ring[s_nring++][1] = (uint8_t)y; } }
static int s_ph, s_more;      /* 1 finding every place, 2 finding the way on from each, 3 looking for room behind the hull */
static NOINL int prove(void) {      /* one look at it: 0 more to do, 1 sound, -1 thrown away. A look a frame, so the picture never stands still */
    int a = s_from_, b = s_to_, bad; if (s_ph == 3) { int r = behind(s_more); s_more = 1; if (r < 0) return 0; s_ph = 0; if (!r) { (void)NO(2); return -1; } s_pass = 1; s_tries = 0; return 0; } if (!s_ph) { reach_begin(a); s_ph = 1; } if (s_ph == 1) { if (!reach_on()) return 0; s_ph = 0; if (TWO && !s_pass) { rings(); s_pass = 1; return 0; } if (!BIT(s_seen, b)) { (void)NO(1 + s_pass); return -1; } stuck_begin(b); s_ph = 2; } if (!stuck_on()) return 0; s_ph = 0; if (stuck_count(&bad)) { if (s_tries++ > 12 || !rescue()) { (void)NO(3); return -1; } return 0; } if (!s_pass) { s_more = 0; s_ph = 3; return 0; }
    int d = 0, turns = 0; for (int i = b; i != a && i != NOWHERE; i = s_from[i]) { d++; if (TWO && i != a && CELL_L(i) != CELL_L(s_from[i])) turns++; } if (TWO && turns < 2 && s_plan.tries < 60) { (void)NO(5); return -1; } s_plan.rests = (uint16_t)s_qn; if (!finds_seen()) { (void)NO(7); return -1; } if (d > (s_plan.style == CHASM ? 8 : 13)) return 1; (void)NO(4); return -1;
}
#include "dress.inc"
static const uint8_t SHAPE[NSTYLE][4][2] = { { { 4, 4 }, { 3, 5 }, { 4, 5 }, { 3, 6 } }, { { 4, 4 }, { 3, 5 }, { 4, 4 }, { 3, 6 } }, { { 5, 3 }, { 6, 3 }, { 6, 2 }, { 5, 4 } }, { { 4, 4 }, { 5, 3 }, { 4, 5 }, { 5, 4 } }, { { 4, 4 }, { 3, 5 }, { 5, 5 }, { 3, 6 } } };
static int s_shape; static uint8_t s_step;
static int theme_of(int deck, int side) { static const uint8_t TH[4] = { WILD, FLOODED, FURNACE, INFESTED }; int a = area_of(deck) & 3; return deck >= 16 ? HOLE : a == 1 && side ? (s_branch ? COMET : HULK) : a == 1 && s_branch ? CARGO : TH[a]; }
static int8_t s_canpic = -1;      /* the backdrop of the run that is kept */
static int skin_of(int t) { return t == HULK ? 1 : t == COMET ? 0 : t == HOLE ? 2 : t ? 4 + t : 3; }      /* the backdrop of each kind of deck */
/* a deck is made a piece at a time, so there is always a picture moving meanwhile */
static NOINL void make_begin(uint32_t seed, int deck) {
    memset(&s_find, 0, sizeof s_find); memset(&s_dust, 0, sizeof s_dust); s_inl = 0; s_onb = -1; s_flip = s_nring = 0; s_ph = d_ph = 0;    s_ship = seed * 2654435761u; s_gen = seed * 2654435761u + (uint32_t)deck * 40503u + 12345u; if (!s_gen) s_gen = 1; for (int i = 0; i < 8; i++) g_rand(); s_plan.style = (int8_t)((seed * 7u + (uint32_t)deck * 3u + g_in(2)) % NSTYLE); s_shape = g_in(deck < 2 ? 2 : 4); s_plan.tries = 0; s_step = 0; s_making = 1; s_plan.deck = (int8_t)deck; finds_choose(deck); if (!deck) memset(s_lately, 0, sizeof s_lately);      /* the same seed is the same ship */
    memcpy(s_before, s_lately, sizeof s_before); s_wares = 0; s_theme = theme_of(deck, s_side); dust_choose(deck);
}
/* the great ones wait in places drawn whole */
static NOINL void arena(int k) {
    const Room *m = &ROOM[K_AT[K_BOSS] + k]; int r = K_AT[K_BOSS] + k; memset(s_maps, '#', sizeof s_maps); memset(s_mark, 0, sizeof s_mark); memset(s_liq, 0, sizeof s_liq); s_ndoor = s_nmover = s_nhoop = 0; s_x2 = 0; s_hid = -1; s_lw = m->w; if (k == NBOSS) { memset(s_item, 0, sizeof s_item); } s_lh = m->h; if (s_lh < 15) s_lh = 15; s_dug = 1;
    for (int y = 0; y < m->h; y++) for (int x = 0; x < m->w; x++) { char c = r_at(r, 0, x, y); s_maps[0][y][x] = strchr("#=H^gkc", c) ? c : '.'; if (c == '~' || c == '&') { pour(x, y, c == '~' ? WATER : LAVA, 0); for (int q = 0; q < 9; q++) s_liq[y * 3 + q / 3][x * 3 + q % 3] &= 0x7f; } else if (c == 'D') { s_doorx = x * T + 6; s_doory = y * T + T; } else if (c == 'E') { s_exitx = x * T + 6; s_exity = y * T + T; } else if (c == 'N') { if (k != QUEEN || SEC(SEC_STAR)) s_x2 = x; } else if (c == 'B') { s_mark[0][y][x] = 'B'; } else if (c == 'x') s_mark[0][y][x] = c; }
}
static NOINL int make_step(int deck) {      /* 1 when it is ready */
    s_x2 = 0; if (is_boss(deck)) { s_making = 0; memset(s_item, 0, sizeof s_item); arena(boss_of(deck)); return 1; }
    if (!s_step) { if (++s_plan.tries == 50) s_plan.style = DOWN; if (s_plan.tries > 200) { s_plan.tries = 150; s_shape = g_in(4); s_findw = 0; s_dustw = 0; }      /* never a deck that is not sound: ask for less, and go on */ const uint8_t *q = SHAPE[s_plan.style][s_shape]; if (attempt(q[0], q[1])) s_step = 2; return 0; }
    if (s_step == 2) { int r = prove(); if (r > 0) { s_step = 1; dress_begin(); } else if (r < 0) s_step = 0; return 0; } if (!dress(deck)) return 0;
    int n = 0; for (int r = 0; r < NROOM; r++) { if (BIT(s_used, r)) SET(s_lately, r); n += BIT(s_lately, r); } if (n > NROOM * 2 / 5) memcpy(s_lately, s_used, sizeof s_used); s_making = 0; memset(s_item, 0, sizeof s_item); return 1;
}
static void make_deck(uint32_t seed, int deck) { make_begin(seed, deck); while (!make_step(deck)) { } }
