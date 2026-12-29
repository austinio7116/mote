/* Every skill move through a person's buttons: does the right one come out, whom does it beat, does he keep the ball, how far does he get.
   gcc -O2 -w -Isrc design/skills.c -lm -o skills && ./skills */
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
static const char *const PACE[4] = { "standing", "running", "sprint", "RB twice" }, *const WAY[4] = { "forward", "side", "back", "nothing" };
int main(void) { static const uint8_t WANT[4][4] = { { T_HEEL, T_ROLL, T_SOLE, T_FAKE }, { T_STEP, T_CUT, T_DRAG, T_SPIN }, { T_PUSH, T_CHOP, T_CRUYFF, T_GO }, { T_RAINBOW, T_ELASTIC, T_REVERSE, T_NUTMEG } }; int bad = 0;
    for (int pc = 0; pc < 4; pc++) for (int w = 0; w < 4; w++) { const int k = WANT[pc][w]; int right = 0, n = 0; float go = 0; printf("%-9s %-8s %-14s", PACE[pc], WAY[w], SK[k].name); int res[5][2] = { { 0 } }; for (int sit = 0; sit < 5; sit++) for (int s = 0; s < 200; s++) {
        s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 6, 6, 6, 6 }, r = { 0, 0, 1, 3, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); memset(s_used, 0, sizeof s_used); s_rq[0] = s_ron[0] = s_rheld[0] = 0; match_start(q, r, 240); for (int i = 0; i < 22; i++) { P[i].x = i & 1 ? -95 : 95; P[i].y = -FWD(0) * 100; }
        const float f = FWD(0); Man *me = &P[8], *he = sit == 4 ? &P[11] : &P[11 + 4]; const float v = pc == 0 ? 0 : pc == 2 ? 58 : 44; me->x = 0; me->y = sit == 4 ? f * (HY - 60) : 0; me->fx = 0; me->fy = f; me->vx = 0; me->vy = f * v; he->x = sit == 2 ? 9 : 2; he->y = me->y + f * ((sit == 0 ? 45 : sit == 1 ? 32 : sit == 2 ? 1 : sit == 3 ? -9 : 32) + (sit < 2 && pc == 0 ? -12 : 0)); he->fy = -f; he->vy = sit == 0 ? -f * 45 : sit >= 2 && sit < 4 ? f * v : 0; G.state = ST_PLAY; G.kind = 0; G.owner = 8; G.ctl[0] = 8; B.x = 0; B.y = me->y + f * 5; B.z = 0; int got = 0, had = 1; const float y0 = me->y;
        for (int t = 0; t < 208; t++) { Pad *p = &s_pad[0]; const Pad was = *p; memset(p, 0, sizeof *p); p->y = pc == 0 ? 0 : f; p->l = pc == 2; if (t >= 40 && t < 78) { p->x = 0; p->y = 0; if (w == 0) p->y = f; if (w == 1) p->x = 1; if (w == 2) p->y = -f; } if (t >= 108) p->y = f; p->r = (t >= 40 + s % 14 && t < 48 + s % 14 + s % 5) || (pc == 3 && t >= 58 + s % 14 && t < 66 + s % 14); p->pr = p->r && !was.r; if (G.owner != 8) memset(p, 0, sizeof *p); if (t == 39 + s % 14 && G.owner == 8) { he->x = me->x + (sit == 2 ? 9 : 1); he->y = me->y + f * (sit == 0 ? 24 : sit == 1 ? 15 : sit == 2 ? 1 : sit == 3 ? -9 : 20); he->vx = 0; he->vy = sit == 0 ? -f * 45 : sit == 2 || sit == 3 ? me->vy : 0; he->fx = 0; he->fy = -f; he->poke = 0; he->fool = 0; he->st = RUN; } match_tick(1 / 120.f); if (t == 40 + s % 14 && G.owner != 8 && !got) { had = 0; break; } if (me->trick) got = me->trick; if (G.state != ST_PLAY) break; }
        if (!had) continue;      /* the ball was gone before the button */
        n++; right += got == k; go += f * (me->y - y0); res[sit][0] += G.owner >= 0 ? TEAM(G.owner) == 0 : 0; res[sit][1] += s_skbeat > 0; }
        printf(" right move %3d%% | keeps it (beaten): rushing %2d (%2d) waiting %2d (%2d) beside %2d (%2d) behind %2d (%2d) keeper %2d (%2d)\n", right * 100 / n, res[0][0] / 2, res[0][1] / 2, res[1][0] / 2, res[1][1] / 2, res[2][0] / 2, res[2][1] / 2, res[3][0] / 2, res[3][1] / 2, res[4][0] / 2, res[4][1] / 2); if (right * 100 / n < (k == T_NUTMEG ? 30 : 94)) bad = 1; }
    puts(bad ? "BAD" : "every move comes out"); return bad; }
