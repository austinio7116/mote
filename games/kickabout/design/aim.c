/* A person who shoots with left or right held: does it go in?  One direction at a time, as the d-pad gives it.  HOLDS=1 keeps holding after the kick. */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) {}
#include "brain.inc"
#include "tick.inc"
#include "bot.inc"
static void hold(int b, int r, float x) { Pad *q = &s_pad[0], w = *q; q->x = x ? (x > 0 ? 1 : -1) : 0; q->y = x ? 0 : -1; q->pb = b && !w.b; q->rb = w.b && !b; q->pr = r && !w.r; q->b = b; q->r = r; }
int main(int c, char **v) {      /* one man through, only the keeper to beat.   aim KEEPER_OFF_HIS_LINE */
    const float out = c > 1 ? atof(v[1]) : 5; static const char *const N[5] = { "tap (low)", "hold .25 s", "hold .5 s", "tap tap (chip)", "RB + B (placed)" };
    for (int g = 0; g < 5; g++) { printf("%-16s", N[g]); for (int from = 25; from <= 125; from += 20) { int goal_ = 0, miss = 0, shots = 0, right = 0; const int n = 400; for (int k = 0; k < n; k++) { s_rng = 77 + k * 7919; for (int i = 0; i < 9; i++) rnd32(); Side a = { 0, 0, 0, 3, 6, 6, 6, 6 }, b = { 0, 0, 1, 3, 6, 6, 6, 6 }; match_start(a, b, 240); memset(s_pad, 0, sizeof s_pad); s_bon[0] = s_ron[0] = 0; for (int i = 1; i < 22; i++) if (i != 11) { P[i].x = 90; P[i].y = 100; P[i].st = RUN; } G.state = ST_PLAY; G.kind = 0; G.t = 0; P[10].x = (rnd() - .5f) * 50; P[10].y = -(HY - from); P[11].x = 0; P[11].y = -(HY - out); P[11].st = RUN; B = (Ball){ P[10].x, P[10].y - 2 }; G.owner = 10; G.ctl[0] = 10; const float x = P[10].x > 0 ? -1 : 1; float t = 0; const float len = g == 1 ? .25f : g == 2 ? .5f : g == 4 ? .2f : .08f;
                while (t < 4 && !G.score[0] && G.state == ST_PLAY) { const int b1 = (t > .05f && t < .05f + len) || (g == 3 && t > .2f && t < .28f); hold(b1, g == 4 && t < .3f, G.owner == 10 ? x : 0); match_tick(1 / 120.f); t += 1 / 120.f; } goal_ += G.score[0] > 0; shots += G.shotlive || G.score[0]; right += B.x * x > 0; miss += !G.score[0] && fabsf(B.y) > HY - 1; }
            printf("  from %d: %2d%% in, %2d%% wide/over, %3d%% to that side", from, goal_ * 100 / n, miss * 100 / n, right * 100 / n); } puts(""); } }
