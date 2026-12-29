/* What B does without the ball, for a person: a computer player runs at him, B is pressed at a given distance, briefly or held.
   gcc -O2 -w -Isrc design/tackles.c -lm -o tackles && ./tackles */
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
#define STEP (1 / 120.f)
int main(void) { int bad = 0; for (int hold = 0; hold < 2; hold++) for (int dist = 8; dist <= 40; dist += 8) { int n = 0, won = 0, loose = 0, beat = 0, slid = 0, stood = 0, foul_ = 0; for (int s = 0; s < 400; s++) {
        s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 1, 0, 0, 3, 6, 6, 6, 6 }, r = { 1, 0, 1, 3, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); for (int i = 0; i < 22; i++) if (i % 11) P[i].x = i % 2 ? -90 : 90; Man *me = &P[5], *he = &P[11 + 9]; me->x = 0; me->y = 20; he->x = (s % 9 - 4) * .8f; he->y = 20 - dist - 6; he->fx = 0; he->fy = 1; he->vy = 40; me->fx = 0; me->fy = -1; G.state = ST_PLAY; G.owner = 11 + 9; G.kind = K_KICKOFF; G.ctl[0] = 5; B.x = he->x; B.y = he->y + 6; B.z = 0; n_poke = n_slide = 0; int mine = 0;
        const int len = hold ? 40 : 9; for (int k = 0; k < 90; k++) { Pad *p = &s_pad[0]; const int was = p->a; p->a = k < len; p->pa = p->a && !was; p->ra = was && !p->a; G.ctl[0] = 5; he->think = 9; match_tick(STEP); mine |= me->st == SLIDE; if (G.state != ST_PLAY) break; }
        n++; slid += mine; stood += n_poke > 0; if (G.state != ST_PLAY) foul_++; else if (G.owner >= 0 && TEAM(G.owner) == 0) won++; else if (G.owner < 0) loose++; else beat++; }
    printf("%s at %2d: standing tackle %3d%%  slide %3d%%  |  you have it %3d%%  loose %3d%%  he keeps it %3d%%  foul %3d%%\n", hold ? "hold A" : "tap A ", dist, stood * 100 / n, slid * 100 / n, won * 100 / n, loose * 100 / n, beat * 100 / n, foul_ * 100 / n); if (!hold && slid) bad = 1; }
    printf("%s\n", bad ? "BAD: a tap must never slide" : "a tap never slides"); return bad; }
