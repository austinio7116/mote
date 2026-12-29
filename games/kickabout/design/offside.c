/* The offside rule: a pass to a man behind the last defender, one to a man level with him who then runs, and a throw-in to a man behind him.
   gcc -O2 -w -Isrc design/offside.c -lm -o offside && ./offside */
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
static int run(int how, float dx, float vy, int *play) { int n = 0; *play = 0; for (int s = 0; s < 200; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 6, 6, 6, 6 }, r = { 0, 0, 0, 3, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); const float f = FWD(0);
        for (int i = 1; i < 11; i++) { P[i].x = -80; P[i].y = -f * 60 + i; P[11 + i].x = 80; P[11 + i].y = f * (20 + i); } P[11].x = 0; P[11].y = f * (HY - 4); P[5].x = 0; P[5].y = f * 5; P[9].x = 10; P[9].y = f * (30 + dx); P[9].vy = f * vy; G.state = ST_PLAY; G.owner = 5; G.kind = K_KICKOFF; B.x = 0; B.y = f * 8; B.z = 0; if (how == 1) { G.state = ST_TAKE; G.kind = K_THROW; G.team = 0; G.taker = 5; G.ox = -HX; P[5].x = B.x = -HX + 1; P[9].x = -60; }
        G.offs = 0; pass_to(5, 9, P[9].x, P[9].y + f * vy * .6f, Q_PASS); for (int k = 0; k < 240 && !G.offs; k++) { match_tick(STEP); if (G.owner == 9) { (*play)++; break; } } n += G.offs; } return n / 2; }
int main(void) { int p, bad = 0, o; o = run(0, 15, 0, &p); printf("pass to a man 15 beyond the last defender: offside %d%%\n", o); bad |= o < 85; o = run(0, -1, 45, &p); printf("man level when it is played, then runs: offside %d%%, he gets it %d%%\n", o, p / 2); bad |= o > 0; o = run(0, -25, 0, &p); printf("man in front of the defenders: offside %d%%\n", o); bad |= o > 0; o = run(1, 15, 0, &p); printf("throw-in to a man beyond them: offside %d%%\n", o); bad |= o > 0; puts(bad ? "BAD" : "offside fine"); return bad; }
