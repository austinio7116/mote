/* Every restart, taken by a person with one tap of A, in nine directions: how long until the ball is played, and does his side get it.
   gcc -O2 -w -Isrc design/kickoff.c -lm -o kickoff && ./kickoff */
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
int main(void) { static const char *W[] = { "kick-off", "throw-in", "corner", "goal kick", "free kick" }; int bad = 0; for (int kind = 0; kind < 5; kind++) { float set = 0, wait = 0, worst = 0; int n = 0, own = 0, stuck = 0; for (int d = 0; d < 9; d++) for (int s = 0; s < 20; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 6, 6, 6, 6 }, r = { 0, 0, 1, 3, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); restart(kind, 0, kind == K_THROW ? HX : kind == K_CORNER ? HX - 1 : 0, kind == K_CORNER ? FWD(0) * (HY - 1) : kind == K_GOALKICK ? -FWD(0) * (HY - SIXD) : 0); float t = 0, ready = -1; int k = 0;
        for (; t < 14; k++) { Pad *p = &s_pad[0]; const Pad w = *p; memset(p, 0, sizeof *p); if (G.state == ST_TAKE) { if (ready < 0) ready = t; if (d) { p->x = cosf(d * .785398f); p->y = sinf(d * .785398f); } p->a = t > ready + .3f && t < ready + .38f; } p->pa = p->a && !w.a; p->ra = !p->a && w.a; match_tick(1 / 120.f); t += 1 / 120.f; if (G.state == ST_PLAY) break; }
        const float took = t - ready; n++; set += ready; wait += took; if (took > worst) worst = took; if (took > 1) stuck++; for (int j = 0; j < 300 && G.owner < 0 && G.state == ST_PLAY; j++) { s_pad[0] = (Pad){ 0 }; match_tick(1 / 120.f); } own += G.owner >= 0 && TEAM(G.owner) == 0; }
        printf("%-10s players in place after %.1f s, played %.2f s after that (longest %.2f), did not answer the button %d%%, own side gets it %d%%\n", W[kind], set / n, wait / n, worst, stuck * 100 / n, own * 100 / n); bad |= stuck > 0; } puts(bad ? "BAD" : "restarts fine"); return bad; }
