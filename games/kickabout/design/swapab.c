/* Without the ball: A tackles, B changes player. A press at the very moment the ball changes hands does no harm. */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "play.inc"
static void event(int e, float v) { (void)e; (void)v; }
#include "brain.inc"
#include "tick.inc"
#define STEP (1 / 120.f)
static void set(int foe) { Side q = { 0, 0, 0, 3, 6, 6, 6, 6 }, r = { 0, 0, 1, 2, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); s_won[0] = 0; match_start(q, r, 240); for (int i = 0; i < 22; i++) if (!KEEPER(i)) { P[i].x = i < 11 ? -120 + i * 6 : 120 - i; P[i].y = -20 + 4 * (i % 11); } G.state = ST_PLAY; G.kind = 0; P[5].x = 0; P[5].y = 12; P[20].x = 0; P[20].y = 0; P[20].fx = 0; P[20].fy = 1; P[20].think = 9; B.x = 0; B.y = foe ? 4 : 8; G.owner = foe ? 20 : 5; G.last = G.owner; G.ctl[0] = 5; }
static void btn(int a, int b) { Pad *p = &s_pad[0]; const Pad w = *p; memset(p, 0, sizeof *p); p->a = a; p->b = b; p->pa = a && !w.a; p->ra = !a && w.a; p->pb = b && !w.b; p->rb = !b && w.b; P[20].think = 9; match_tick(STEP); }
int main(void) {
    int bad = 0, n = 0, sw = 0, tk = 0, ta = 0, sl = 0, lost = 0, keep = 0, mash = 0; for (int s = 0; s < 300; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); n++;
        set(1); for (int k = 0; k < 40; k++) btn(0, 0); if (G.owner == 20 && G.ctl[0] == 5) { P[5].y = 40; const int p0 = n_poke; btn(0, 1); sw += G.ctl[0] != 5; bad += n_poke != p0; }
        set(1); for (int k = 0; k < 6; k++) btn(0, 0); { const int p0 = n_poke, c = G.ctl[0]; btn(1, 0); tk += n_poke > p0; ta += G.ctl[0] != c; }
        set(1); for (int k = 0; k < 6; k++) btn(0, 0); P[5].tackle = 0; { const int s0 = n_slide; for (int k = 0; k < 60; k++) btn(1, 0); sl += n_slide > s0; }
        set(0); for (int k = 0; k < 40; k++) btn(0, 0); steal(20, 5, 0); btn(0, 1); lost += G.ctl[0] == 5;      /* a shot pressed too late */
        set(1); for (int k = 0; k < 6; k++) btn(0, 0); steal(5, 20, 0); for (int k = 0; k < 12; k++) btn(0, 0); const int g = G.passer; for (int k = 0; k < 9; k++) btn(1, 0); for (int k = 0; k < 24; k++) btn(0, 0); keep += G.owner == 5; (void)g;
        set(1); for (int k = 0; k < 6; k++) btn(0, 0); steal(5, 20, 0); for (int k = 0; k < 40; k++) btn(0, 0); for (int k = 0; k < 9; k++) btn(1, 0); for (int k = 0; k < 24; k++) btn(0, 0); mash += G.owner != 5; }
    printf("of %d: B changes player %d, A tackles %d (and changes player %d), A held slides %d, B just after losing the ball: same man %d, A just after winning it: ball kept %d, A a third of a second later: passed %d, wrong %d\n", n, sw, tk, ta, sl, lost, keep, mash, bad); return 0; }
