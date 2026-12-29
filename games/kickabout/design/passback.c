/* Passes back to the goalkeeper: he must get to them, not watch them roll into his goal. By a person (player 0's side) and the computer, along the ground and
   high, from everywhere in the back half, aimed at him and a little beside him.
   gcc -O2 -w -Isrc design/passback.c -lm -o passback && ./passback */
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
    s_ps = 1.4f; s_gs = 1.25f; int bad = 0;
    for (int cpu = 0; cpu < 2; cpu++) for (int high = 0; high < 2; high++) for (int who = 0; who < 2; who++) { int n = 0, own = 0, got = 0, theirs = 0, out = 0;
        for (int s = 0; s < 600; s++) { s_rng = 1 + s * 7919; Side q = { 1, 0, (uint8_t)cpu, 3, 6, 6, 6, 6 }, r = { 1, 0, 1, 3, 6, 6, 6, 6 }; match_start(q, r, 240); memset(s_pad, 0, sizeof s_pad);
            for (int w = 0; w < 240; w++) match_tick(1 / 120.f); G.state = ST_PLAY; G.kind = 0; G.shotlive = 0; const float y = 10 + s % 10 * (HY - 50) / 10, x = (s / 10 % 9 - 4) * 24; const int i = 2 + s % 3; P[i].x = x; P[i].y = y; P[i].st = RUN; B.x = x; B.y = y + 4; B.z = 0; G.owner = -1; owner_set(i);
            for (int j = 12; j < 22; j++) if (P[j].y > y - 20) P[j].y = y - 20 - j; for (int j = 1; j < 11; j++) if (j != i && P[j].y > y - 10) P[j].y = y - 10 - j * 3;
            pass_to(i, who ? 0 : -1, (s / 90 % 5 - 2) * 6, HY - 3, high ? Q_LOB : Q_PASS); int k = 0; for (; k < 1400 && G.state == ST_PLAY && G.owner < 0; k++) match_tick(1 / 120.f); n++; if (G.state == ST_GOAL) own++; else if (G.owner == 0) got++; else if (G.owner > 10) theirs++; else if (G.state != ST_PLAY) out++; }
        printf("%-8s %-5s %-16s keeper has it %3d%%  own goal %4.1f%%  other side %d%%  out %d%%\n", cpu ? "computer" : "person", high ? "high" : "low", who ? "meant for him" : "for nobody", got * 100 / n, own * 100.f / n, theirs * 100 / n, out * 100 / n); if (own * 100 > n) bad++; }
    printf("%s\n", bad ? "BAD own goals" : "passes back fine"); return bad; }
