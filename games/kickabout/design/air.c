/* Headers, volleys, bicycle kicks and diving headers through a person's buttons: a ball comes over from the side, B is pressed before it arrives.
   gcc -O2 -w -Isrc design/air.c -lm -o air && ./air */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) { (void)e; (void)v; }
#include "brain.inc"
#include "tick.inc"
int main(void) { static const char *const N[5] = { "none", "header", "volley", "bicycle", "diving" }, *const W[5] = { "standing, facing the goal", "running at the goal", "back to the goal", "with RB held", "ball going past in front" }; for (int w = 0; w < 5; w++) for (int far = 25; far <= 60; far += 35) { int how[5] = { 0 }, goal = 0, on = 0, got = 0; const int n = 400; for (int s = 0; s < n; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 7, 7, 7, 7 }, r = { 0, 0, 1, 3, 7, 7, 7, 7 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); for (int i = 0; i < 22; i++) if (i != 8 && i != 11) { P[i].x = i & 1 ? -HX + 6 : HX - 6; P[i].y = 60; }
        const float f = FWD(0); Man *m = &P[8]; m->x = 0; m->y = f * (HY - far); m->fx = 0; m->fy = w == 2 ? -f : f; m->vx = m->vy = 0; G.state = ST_PLAY; G.kind = 0; G.owner = -1; G.ctl[0] = 8; G.recv = 8; G.passer = 5; G.last = G.lastkick = 5; memset(n_air, 0, sizeof n_air); B = (Ball){ 0 }; B.x = 85; B.y = m->y + f * (w == 1 ? 14 : 0); const float T = 1.0f + .25f * rnd(), z = 2 + 12 * rnd(); B.vx = -(85 + 4 * gauss()) / T; B.vz = (z + GRAVITY * T * T * .5f) / T; if (w == 4) { B.y = m->y + f * 13; m->y -= f * 12; m->vy = f * 45; } if (w == 1) { m->y -= f * 30; m->vy = f * 50; }
        const int g0 = G.score[0]; for (int t = 0; t < 420; t++) { Pad *p = &s_pad[0]; const Pad was = *p; memset(p, 0, sizeof *p); p->b = t >= 40 && t < 52; p->r = w == 3 && t < 90; p->y = w == 1 || w == 4 ? f : 0; if (t > 30) p->x = s & 1 ? 1 : -1; if (w == 2 && t > 30) p->y = -f * .01f; p->pb = p->b && !was.b; p->rb = !p->b && was.b; p->pr = p->r && !was.r; match_tick(1 / 120.f); if (G.score[0] > g0 || G.state != ST_PLAY) break; } int k = 0; for (int a = 1; a < 5; a++) if (n_air[a]) k = a; how[k]++; if (getenv("V") && w == 0 && far == 60) printf("z %.1f how %d end %.2f %.2f B %.0f %.0f %.0f m %.0f %.0f q %d owner %d st %d\n", z, k, G.t, G.kicked, B.x, B.y, B.z, m->x, m->y, m->q, G.owner, G.state); goal += G.score[0] > g0; on += ST[0].target > 0; }
        printf("%-26s %2d out:", W[w], far); for (int a = 0; a < 5; a++) printf(" %s %d%%", N[a], how[a] * 100 / n); printf(" | goals %d%% saved %d%%\n", goal * 100 / n, on * 100 / n); } return 0; }
