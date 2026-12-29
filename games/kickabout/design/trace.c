/* Writes down a whole match, ten times a second, for design/patterns.py to draw.  gcc -O2 -w -Isrc design/trace.c -lm -o trace && ./trace SEED LEVEL0 LEVEL1 > match.txt
   Each line: time, state, owner, the last one who kicked, ball x y z, then x y of all 22 with what they do (r on a run, t skill move, s down or sliding, . else) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define KNOB(n, v) static float n = v; __attribute__((constructor)) static void n##_set(void) { if (getenv(#n)) n = atof(getenv(#n)); }
#include "play.inc"
static const char *mark_ = "-"; static void event(int e, float v) { if (e == E_SHOT) mark_ = "SHOT"; if (e == E_GOAL) mark_ = "GOAL"; if (e == E_SAVE) mark_ = "SAVE"; if (e == E_TACKLE) mark_ = "TACKLE"; }
static int kind_, to_;
#define DBG(k, p) do { kind_ = (k); } while (0)
#include "brain.inc"
#include "tick.inc"
int main(int c, char **v) { const int sd = c > 1 ? atoi(v[1]) : 1; s_rng = 1 + sd * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 1, 0, 1, c > 2 ? atoi(v[2]) : 4, 7, 7, 7, 7, 1 }, r = { sd % 5, 2, 1, c > 3 ? atoi(v[3]) : 4, 7, 7, 7, 7, 4 }; match_start(q, r, 240); printf("P %g %g %g %g %g %g %g\n", HX, HY, GW, BOXW, BOXD, CIRC, SPOT);
    for (int k = 0; k < 120 * 700 && G.state != ST_END; k++) { match_tick(1 / 120.f); if (k % 12 == 0 || *mark_ != '-') { printf("%.2f %d %d %d %s %d %.1f %.1f %.1f", k / 120.f, G.state, G.owner, G.lastkick, mark_, kind_, B.x, B.y, B.z); mark_ = "-"; for (int i = 0; i < NP; i++) printf(" %.1f %.1f %c", P[i].x, P[i].y, P[i].st == OFF ? 'o' : P[i].runt > 0 ? 'r' : P[i].trick ? 't' : P[i].st == SLIDE || P[i].st == DOWN ? 's' : '.'); puts(""); } } return 0; }
