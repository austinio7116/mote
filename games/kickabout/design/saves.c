/* Shots at the keeper by height and distance: how many go in, and how far the ball was from the hands or body that were drawn when he stopped it.
   gcc -O2 -w -Isrc design/saves.c -lm -o saves && ./saves */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define KNOB(n, v) static float n = v; __attribute__((constructor)) static void n##_set(void) { if (getenv(#n)) n = atof(getenv(#n)); }
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) {}
#include "brain.inc"
#include "tick.inc"
/* shooter FROM the goal, keeper OUT from his line; how it ends, how long it takes */

#ifndef OLD
#define GAP(m) gk_gap(m)
#else
static float GAP(const Man *m) { float ax = 0, az = 1.5f, bx = 0, bz = 12.5f; if (m->st == DIVE) { const float h = m->t < .36f ? 4.2f : 1.2f; ax = -m->fx * 4; bx = m->fx * 7.5f; az = bz = h; } const float px = B.x - m->x - ax, pz = B.z + 1.5f - az, ux = bx - ax, uz = bz - az, k = cl((px * ux + pz * uz) / fmaxf(.1f, ux * ux + uz * uz), 0, 1), ex = px - ux * k, ez = pz - uz * k, ey = B.y - m->y; return sqrtf(ex * ex + ez * ez + ey * ey * .7f); }
#endif
int main(void) { static const char *const H[4] = { "low", "half height", "high", "top corner" }; int far_ = 0, all = 0; for (int dist = 25; dist <= 70; dist += 15) for (int hh = 0; hh < 4; hh++) { int in = 0, sv = 0, bad = 0; const int n = 500; for (int s = 0; s < n; s++) { s_rng = 1 + s * 7919 + dist * 31 + hh; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 7, 7, 7, 7 }, r = { 0, 0, 1, 3, 7, 7, 7, 7 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); for (int i = 0; i < 22; i++) if (i != 8 && i != 11) { P[i].x = i & 1 ? -HX + 6 : HX - 6; P[i].y = 60; }
        const float f = FWD(0); Man *m = &P[8], *k = &P[11]; m->x = 50 * (rnd() - .5f); m->y = f * (HY - dist); m->fx = 0; m->fy = f; k->x = m->x * .3f; k->y = f * (HY - 6); G.state = ST_PLAY; G.kind = 0; owner_set(8); G.ctl[0] = 8; B.x = m->x; B.y = m->y + f * 2; const float side = hh == 3 ? (rnd() < .5f ? -.95f : .95f) : 1.8f * (rnd() - .5f); shot_(8, side, .3f + .5f * rnd(), hh == 0 ? 0 : hh == 1 ? .4f : 1);
        const int g0 = G.score[0], s0 = ST[1].saves; for (int t = 0; t < 300; t++) { const float gap = GAP(k); match_tick(1 / 120.f); if (ST[1].saves > s0) { sv++; all++; if (gap > 5.8f) { bad++; far_++; } break; } if (G.score[0] > g0) { in++; break; } if (G.state != ST_PLAY) break; } }
        printf("from %d %-12s goals %3d%% saved %3d%% missed %3d%% | saved without touching him %3d%%\n", dist, H[hh], in * 100 / n, sv * 100 / n, (n - in - sv) * 100 / n, sv ? bad * 100 / sv : 0); } printf("saves with the ball clear of the keeper: %d of %d\n", far_, all); return 0; }
