/* Off the ball: a tap on B changes the player, a held B does nothing more, RB held closes down with the same man, faster than letting go.
   gcc -O2 -w -Isrc design/closedown.c -lm -o closedown && ./closedown */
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

int main(void) { static const char *const N[5] = { "no buttons", "RB held", "RB held, pointing away", "B held, pointing away", "B tapped" }; float d_[5] = { 0 }; for (int w = 0; w < 5; w++) { float at[3] = { 0 }, reach = 0; int same = 0, won = 0, goal = 0; const int n = 300; for (int s = 0; s < n; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 7, 7, 7, 7 }, r = { 0, 0, 1, 3, 7, 7, 7, 7 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240);
        const float f = FWD(0); for (int i = 0; i < 22; i++) if (!KEEPER(i)) { P[i].y = f * -20 + (i % 11 - 5) * 14; P[i].x = (i % 11 & 1 ? -1 : 1) * 70; } Man *o = &P[20], *m = &P[5]; o->x = 20 * (rnd() - .5f); o->y = 0; o->fx = 0; o->fy = -f; m->x = o->x + 30 * (rnd() - .5f); m->y = -f * 40; G.state = ST_PLAY; G.kind = 0; owner_set(20); G.ctl[0] = 5; int first = 99, stay = 1;
        for (int t = 0; t < 180; t++) { Pad *p = &s_pad[0]; const Pad was = *p; memset(p, 0, sizeof *p); p->r = w == 1 || w == 2; p->b = w == 3 ? t > 0 : w == 4 ? t > 0 && t < 8 : 0; p->y = w == 2 || w == 3 ? -f : 0; p->pb = p->b && !was.b; p->rb = !p->b && was.b; p->pr = p->r && !was.r; if (G.owner == 20) o->think = 9; match_tick(1 / 120.f); if (t < 60 && G.ctl[0] != 5) stay = 0; const float d = len2(m->x - B.x, m->y - B.y); if (t == 40) at[0] += d; if (t == 80) at[1] += d; if (t == 120) at[2] += d; if (d < 12 && first == 99) first = t; } same += stay; reach += first < 99; }
        printf("%-24s same man %3d%% | from the ball after 0.33 s %4.1f, 0.67 s %4.1f, 1 s %4.1f | in tackling range within 0.8 s %3.0f%%\n", N[w], same * 100 / n, at[0] / n, at[1] / n, at[2] / n, reach * 100 / n); } return 0; }
