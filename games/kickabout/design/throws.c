/* Throw-ins, corners, goal kicks and free kicks: where the ball goes and who gets it, for a person pressing A in every direction and for the computer.
   gcc -O2 -w -Isrc design/throws.c -lm -o throws && ./throws */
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
#ifndef STEP
#define STEP (1 / 120.f)      /* as in the game: two steps to a picture */
#endif
int main(void) {
    static const char *const K[6] = { "", "throw-in", "corner", "goal kick", "free kick", "" }; int bad = 0;
    for (int kind = K_THROW; kind <= K_FREE; kind++) for (int cpu = 0; cpu < 2; cpu++) for (int d = 0; d < (cpu ? 1 : 9); d++) {
        int n = 0, in = 0, mine = 0, theirs = 0, again = 0, back = 0; for (int s = 0; s < 240; s++) { s_rng = 1 + s * 7919; Side q = { 1, 0, (uint8_t)cpu, 3, 7, 7, 7, 7 }, r = { 1, 0, 1, 3, 7, 7, 7, 7 }; match_start(q, r, 240); memset(s_pad, 0, sizeof s_pad); if (!cpu) G.ctl[0] = 10; const float sx = getenv("RIGHT") ? 1 : s & 1 ? 1 : -1; const float y = kind == K_THROW ? -120 + s % 9 * 30 : kind == K_CORNER ? -(HY - 1) : kind == K_GOALKICK ? HY - SIXD : -40 + s % 5 * 20; for (int i = 0; i < 22; i++) if (i % 11) P[i].y += y * .35f;
            restart(kind, 0, kind == K_FREE ? sx * 30 : kind == K_GOALKICK ? sx * 12 : sx * (kind == K_CORNER ? HX - 1 : HX), y); int k = 0; while (G.state != ST_TAKE && k++ < 1800) match_tick(STEP); for (int w = 0; w < 60; w++) match_tick(STEP);
            if (!cpu) { const float a = d * .785398f; if (d) { s_pad[0].x = roundf(cosf(a)); s_pad[0].y = roundf(sinf(a)); } for (int w = 0; w < 4; w++) { s_pad[0].a = w > 0 && w < 3; s_pad[0].pa = w == 1; s_pad[0].ra = w == 3; match_tick(STEP); } s_pad[0].pa = s_pad[0].ra = s_pad[0].a = 0; }
            k = 0; while (G.state == ST_TAKE && k++ < 1400) match_tick(STEP); n++; const int took = G.taker; int seen = fabsf(B.x) < HX - 1; k = 0; s_pad[0].x = s_pad[0].y = 0; while (G.state == ST_PLAY && G.owner < 0 && k++ < 600) { match_tick(STEP); if (fabsf(B.x) < HX - 1) seen = 1; } if (seen) in++; if (G.state != ST_PLAY) again++; else if (G.owner >= 0) { if (G.owner == took) back++; if (TEAM(G.owner)) theirs++; else mine++; } }
        printf("%-9s %-8s %s%d: came into play %3d%%  own side %3d%%  other side %3d%%  out again %3d%%  (taker himself %d%%)\n", K[kind], cpu ? "computer" : "person", d ? "dir " : "no dir", d, in * 100 / n, mine * 100 / n, theirs * 100 / n, again * 100 / n, back * 100 / n); if (kind == K_THROW && (in < n || again * 8 > n)) bad++; }
    printf("%s\n", bad ? "BAD throw-ins" : "throw-ins fine"); return bad; }
