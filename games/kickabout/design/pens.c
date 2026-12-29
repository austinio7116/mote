/* Penalties and extra time.   gcc -O2 -w -Isrc design/pens.c -lm -o pens && ./pens
   How often a person's kicks go in, how often a person saves one, and whether a level match always ends with a winner. */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define KNOB(n, v) static float n = v
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) {}
#include "brain.inc"
#include "tick.inc"
#define STEP (1 / 120.f)
static void seed(int s) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); memset(s_pad, 0, sizeof s_pad); }
static int kick_(int s, int team, int lv, float x, int hold, int fine, int dive) {      /* one kick; 1: in */
    seed(s); Side q = { 0, 0, 0, 3, 7, 7, 7, 7 }, r = { 0, 0, 1, lv, 7, 7, 7, 7 }; match_start(q, r, 240); shootout(); G.pturn = team; pen_set(); int on = 0; for (int k = 0; k < 120 * 15; k++) { Pad *p = &s_pad[0]; const Pad w = *p; memset(p, 0, sizeof *p); if (team) { p->x = dive == 2 ? 0 : dive; p->y = dive == 2; } else if (G.state == ST_TAKE && G.t > .4f) { p->x = x; p->y = x ? 0 : -1; p->r = fine; p->b = on++ < hold; } p->pb = p->b && !w.b; p->rb = !p->b && w.b; match_tick(STEP); if (G.state == ST_GOAL) return 1; if (G.state == ST_DEAD) return 0; } return -1; }
int main(void) {
    const int n = 400; static const struct { const char *n; float x; int hold, fine; } S[] = { { "tap B, corner", 1, 9, 0 }, { "tap B, straight", 0, 9, 0 }, { "hold a little, corner", 1, 28, 0 }, { "hold half, corner", 1, 42, 0 }, { "hold to the end, corner", 1, 90, 0 }, { "RB and B, corner", -1, 20, 1 } };
    for (int k = 0; k < 6; k++) { printf("%-24s goes in at level", S[k].n); for (int lv = 1; lv < 6; lv += 2) { int in = 0, no = 0; for (int s = 0; s < n; s++) { const int g = kick_(s, 0, lv, S[k].x, S[k].hold, S[k].fine, 0); in += g > 0; no += g < 0; } printf("  %d: %d%%%s", lv, in * 100 / n, no ? " NOT TAKEN" : ""); } puts(""); }
    for (int d = -1; d < 3; d++) { printf("person %-14s keeps out at level", d == 0 ? "does nothing" : d == 2 ? "holds down" : d < 0 ? "dives left" : "dives right"); for (int lv = 1; lv < 6; lv += 2) { int in = 0; for (int s = 0; s < n; s++) in += kick_(s, 1, lv, 0, 0, 0, d) > 0; printf("  %d: %d%%", lv, 100 - in * 100 / n); } puts(""); }
    int w[2] = { 0 }, et = 0, pk = 0, bad = 0, kicks = 0, first = 0; float longest = 0; for (int s = 0; s < 300; s++) { seed(s + 5000); Side q = { 0, 0, 1, 3, 6, 6, 6, 6 }, r = { 1, 0, 1, 3, 6, 6, 6, 6 }; match_start(q, r, 120); G.decide = 1 + s % 2; G.half = 1; G.clock = 85; int was = 0, begin = -1; float t = 0; while (G.state != ST_END && t < 900) { match_tick(STEP); t += STEP; if (G.half == 2 && !was) { et++; was = 1; } if (G.shootout && begin < 0) { begin = G.pturn; pk++; first += begin; } } if (t > longest) longest = t; if (G.state != ST_END || G.score[0] == G.score[1] || G.npk[0] > 40 || abs(G.npk[0] - G.npk[1]) > 1) bad++; else w[G.score[1] > G.score[0]]++; kicks += G.npk[0] + G.npk[1]; }
    printf("300 matches level or not at 85 minutes: won %d, lost %d, without a winner %d | extra time %d, penalties %d (away side first %d), %.1f kicks, longest %.0f s\n", w[0], w[1], bad, et, pk, first, (float)kicks / pk, longest); return 0; }
