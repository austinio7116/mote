/* Water and lava. Each square of the deck is 3 x 3 cells, each cell holds 0 to 12 of one or the other: it falls, spreads, finds its level.
 * Spilt lava cools away in a while, so it never shuts the way for good. Only what is near the hero moves. Where the two meet there is steam, and lava enough in one square turns to rock. Front layer only. */
#define LW (MW * 3)
#define LH (MH * 3)
#define FULL 12
#define WATER 0x10
#define LAVA 0x20
#define SPILT 0x40      /* it has fallen from where it was: such lava cools from the top until it is gone */
static uint8_t s_liq[LH][LW]; static int s_flown; static float s_hiss, s_pour;
static int liq(float x, float y) { int X = (int)(x * .25f), Y = (int)(y * .25f); if (s_lay || (unsigned)X >= LW || (unsigned)Y >= LH) return 0; int v = s_liq[Y][X]; if (!v) return 0; int top = Y * 4 + 4 - ((v & 15) + 2) / 3; if (y < top && !(Y && s_liq[Y - 1][X])) return 0; return v & 0x30; }
static NOINL void meet(int x, int y, int x2, int y2) {      /* water against lava */
    if ((s_liq[y][x] & 0x30) != LAVA) { int t = x; x = x2; x2 = t; t = y; y = y2; y2 = t; } int tx = x / 3, ty = y / 3, n = 0; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) n += (s_liq[ty * 3 + j][tx * 3 + i] & 0x30) == LAVA;
    s_liq[y2][x2] = 0; if (rnd(0, 1) < .5f) bit(1, x * 4 + 2, y * 4, rnd(-12, 12), rnd(-60, -25), rnd(.4f, .9f), RGB(216, 232, 240), 3); if (s_hiss <= 0) { sfx(S_STEAM, 1); s_hiss = .22f; }
    int free = fabsf(h.x - tx * T - 6) > 10 || fabsf(h.y - 6 - ty * T - 6) > 13; if (n >= 5 && s_maps[0][ty][tx] == '.' && free && !doorway(tx, ty)) { for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) s_liq[ty * 3 + j][tx * 3 + i] = 0; s_maps[0][ty][tx] = '#'; dug(tx, ty); } else s_liq[y][x] = 0;
}
/* a fall that comes down on something throws up drops of itself; lava also sparks and smokes */
static NOINL void drops(int x, int y, int lava) { if (rnd(0, 1) > (lava ? .1f : .05f) || (!(s_liq[y][x] & 15) && s_maps[0][y / 3][x / 3] != '#')) return; if (fabsf(x * 4 - s_camx) > 76 || fabsf(y * 4 - s_camy) > 76) return; float X = x * 4 + 2, Y = y * 4 - 2; if (rnd(0, 1) < (lava ? .05f : .22f)) { bit(1, X, Y, rnd(-16, 16), rnd(-34, -12), rnd(.3f, .7f), lava ? RGB(84, 66, 74) : RGB(206, 238, 250), 2); return; } bit(3, X, Y, rnd(-60, 60), -rnd(40, 125), rnd(.25f, .55f), lava ? rnd(0, 1) < .5f ? RGB(255, 214, 96) : RGB(255, 132, 40) : rnd(0, 1) < .5f ? RGB(232, 250, 255) : RGB(124, 208, 246), 1); }
static HOT(flow) void flow(void) {
    s_flown++; int slow = s_flown % 3 == 0, x0 = (int)(s_camx - 104) / 4, x1 = x0 + 52, y0 = (int)(s_camy - 104) / 4, y1 = y0 + 52, moved = 0; if (x0 < 1) x0 = 1; if (y0 < 1) y0 = 1; if (x1 > LW - 2) x1 = LW - 2; if (y1 > LH - 2) y1 = LH - 2; if (x0 > x1) return; uint8_t col[56]; for (int x = x0 - 1; x <= x1 + 1; x++) col[x - x0 + 1] = (uint8_t)(x / 3);
    int d = s_flown & 1 ? 1 : -1; for (int y = y1; y >= y0; y--) { uint8_t *r = s_liq[y], *b = s_liq[y + 1]; const char *tr = s_maps[0][y / 3], *tb = s_maps[0][(y + 1) / 3];
        for (int i = x0; i <= x1; i++) { int x = d > 0 ? i : x0 + x1 - i, v = r[x]; if (!v) continue; int k = v & 0x70, a = v & 15; if (k & LAVA && !slow) continue; const uint8_t *cc = col + x - x0 + 1; char u = tb[cc[0]]; int held = 1;
            /* in the air it tears into strings and drops */
            if (u != '#' && u < 'a') { int w = b[x]; if (w && ((w ^ k) & 0x30)) { meet(x, y, x, y + 1); continue; } int c = w & 15, m = FULL - c < a ? FULL - c : a; if (!w && m > 3 && !s_liq[y + 2][x] && ((x * 7 + s_flown * 5 + y * 3) & 15) < 5) m >>= 1;      if (m) { b[x] = (uint8_t)(k | SPILT | (c + m)); a -= m; moved += m; if (k & SPILT && m > 2) drops(x, y + 2, k & LAVA); } held = c + m == FULL; }
            if (a && held) { for (int s = 0; s < 2 && a; s++) { int e = s ? -d : d; char q = tr[cc[e]]; if (q == '#' || q >= 'a') continue; int w = r[x + e]; if (w && ((w ^ k) & 0x30)) { r[x] = (uint8_t)(k | a); meet(x, y, x + e, y); a = r[x] & 15; break; } int c = w & 15; if (a - c >= 2) { int m = (a - c) >> 1; r[x + e] = (uint8_t)(k | (w & SPILT) | (c + m)); a -= m; } } if (k & LAVA && a && !s_liq[y - 1][x] && (k & SPILT || (a < 7 && (u == '#' || u >= 'a'))) && !((s_flown / 3 * 7 + x * 13 + y) % 11)) a--; if (a == 1 && !((s_flown * 7 + x * 13 + y) & 63)) a = 0; }      /* the last film dries */
            r[x] = a ? (uint8_t)(k | a) : 0; } }
    if (moved > 90 && s_pour <= 0) { sfx(S_POUR, clampf(moved / 400.f, .3f, 1)); s_pour = .13f; }
}
static void pour(int tx, int ty, int kind, int brim) { for (int j = brim; j < 3; j++) for (int i = 0; i < 3; i++) s_liq[ty * 3 + j][tx * 3 + i] = (uint8_t)(kind | FULL | 0x80); }      /* 0x80: not proved yet, see dress */
static NOINL void splash(float x, float y, float v) { int k = liq(x, y + 3); uint16_t c = k == LAVA ? RGB(255, 190, 70) : RGB(170, 232, 255); for (int i = 0; i < 4 + (int)(v / 25); i++) bit(3, x + rnd(-4, 4), y, rnd(-55, 55), -rnd(.4f, 1.1f) * (40 + v * .6f), rnd(.3f, .6f), c, 1); if (v < 60) sfx(S_DROP, 1); else sfx(S_SPLASH, clampf(v / 160, .4f, 1)); }
/* ------------------------------------------------ things that happen a moment later: how one breakage leads to the next */
enum { E_GLASS = 1, E_CRUMB, E_BOOM }; typedef struct { float t, x, y; uint8_t k; } Event;
#ifdef MOTE_HOST
static uint16_t s_from[2 * MW * MH] __attribute__((aligned(4)));
#define from_begin()
#else
static uint16_t *s_from;      /* in the large block: the fixed one is full */
static void from_begin(void) { s_from = mote->alloc(2 * MW * MH * 2); }
#endif
#if defined(MOTE_HOST) && !defined(SHARED)
static Event s_ev[48];      /* the desk's robot looks for its way in the middle of play */
#else
#define s_ev ((Event *)(void *)s_from)      /* only wanted in play, and s_from only while a deck is made: deck_done() wipes it in between */
#endif
#define EV_CLEAR() memset(s_ev, 0, 48 * sizeof(Event))
static void later(int k, float x, float y, float t) { for (int i = 0; i < 48; i++) if (s_ev[i].k && s_ev[i].k == k && fabsf(s_ev[i].x - x) < 2 && fabsf(s_ev[i].y - y) < 2) return; for (int i = 0; i < 48; i++) if (!s_ev[i].k) { s_ev[i].k = (uint8_t)k; s_ev[i].x = x; s_ev[i].y = y; s_ev[i].t = t; return; } }
