/* Who gets the goal when the goalkeeper (or a defender) touches the ball on its way in: the shooter, if it was going in anyway. A pass back or a cross he
   carries in himself stays an own goal.      gcc -O2 -w -Isrc design/owngoal.c -lm -o owngoal && ./owngoal */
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
int main(void) {
    s_ps = 1.4f; s_gs = 1.25f; int goals = 0, clean = 0, tipped = 0, own = 0, wide_ = 0, bad = 0;
    for (int s = 0; s < 6000; s++) { s_rng = 1 + s * 7919; Side q = { 1, 0, 1, 3, 7, 7, 7, 7 }, r = { 1, 0, 1, 3, 5, 5, 5, 5 }; match_start(q, r, 240); for (int w = 0; w < 240; w++) match_tick(1 / 120.f);
        G.state = ST_PLAY; G.kind = 0; for (int j = 1; j < 22; j++) if (j != 11 && j != 9) P[j].y = 40 + j; P[11].x = 0; P[11].y = -HY + 7; P[11].st = RUN; const int i = 9; P[i].x = (s % 9 - 4) * 14; P[i].y = -HY + 40 + s % 6 * 14; B.x = P[i].x; B.y = P[i].y - 4; B.z = 0; G.owner = -1; owner_set(i);
        shot_(i, (s % 5 - 2) * .45f, .3f + s % 4 * .2f, s % 3 * .4f); int touched = 0, was = 0, k = 0; for (; k < 500 && G.state == ST_PLAY && (G.owner < 0 || G.owner == i); k++) { const int in = going_in(0); match_tick(1 / 120.f); if (!touched && G.last == 11) { touched = 1; was = in; } }
        if (G.state != ST_GOAL || G.team != 1) continue; goals++; if (!touched) { clean++; if (G.own) bad++; continue; } if (was) { tipped++; if (G.own || G.scorer != i) bad++; } else { wide_++; own += G.own; } }
    printf("%d goals: %d untouched, %d touched by the goalkeeper on their way in, %d touched when they were not going in (%d of these own goals)\n%s\n", goals, clean, tipped, wide_, own, bad ? "BAD: a shooter's goal was called an own goal" : "the shooter gets his goals"); if (bad) printf("%d wrong\n", bad); return bad > 0; }
