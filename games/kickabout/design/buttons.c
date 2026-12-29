/* Each way of pressing the buttons does what the help says.   prints what the ball did */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "play.inc"
#define DBG(k, p)
static int e_[32]; static void event(int e, float v) { e_[e]++; }
#include "brain.inc"
#include "tick.inc"
#include "bot.inc"
static void step(int a, int b, int r, float x, float y) { Pad *q = &s_pad[0], w = *q; q->x = x; q->y = y; q->pa = a && !w.a; q->pb = b && !w.b; q->pr = r && !w.r; q->ra = w.a && !a; q->rb = w.b && !b; q->a = a; q->b = b; q->r = r; match_tick(1 / 60.f); }
int main(void) {
    static const struct { const char *name, *keys; } T[] = { { "tap", "A5" }, { "hold", "A24" }, { "tap tap", "A5 .5 A5" }, { "slow tap tap", "A7 .7 A7" }, { "tap hold", "A5 .5 A24" }, { "RB on", "R4" }, { "B tap", "B4" }, { "B hold", "B24" }, { "B tap tap", "B4 .5 B4" }, { "RB+B", "F14" } };
    for (int k = 0; k < 10; k++) { int n = 0, flat = 0, high = 0, thr = 0, got = 0; float lead = 0, wait = 0, top = 0, sum = 0; int goals = 0; for (int s = 0; s < 60; s++) { s_rng = 5 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side a = { 0, 0, 0, 3, 6, 6, 6, 6 }, b = { 0, 0, 1, 3, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); match_start(a, b, 240); D_[0].cpu = 1; int g = 0; while (g++ < 9000 && !(G.state == ST_PLAY && G.owner > 0 && G.owner < 11 && free_at(0, B.x, B.y) > (k < 6 ? 24 : 14) && (k < 6 ? P[G.owner].y < 40 && P[G.owner].y > -70 : P[G.owner].y < -85 && fabsf(P[G.owner].x) < 40) && g > 300)) match_tick(1 / 60.f); D_[0].cpu = 0; G.ctl[0] = G.owner; const int o = G.owner; if (o < 0) continue; n++; s_aon[0] = 0; P[o].trick = 0;
            const char *p = T[k].keys; int t = 0, sent = -1, held = 0; while (*p) { const char c = *p++; int m = 0; if (c == ' ') continue; while (*p >= '0' && *p <= '9') m = m * 10 + *p++ - '0'; while (m--) { held++; step(c == 'A', c == 'B' || c == 'F', c == 'R' || c == 'F', 0, -1); t++; if (sent < 0 && G.owner < 0) { sent = t; break; } } if (sent >= 0) break; } while (sent < 0 && t < held + 30) { step(0, 0, 0, 0, -1); t++; if (G.owner < 0) sent = t; }
            if (sent < 0) continue; wait += (sent - held) / 60.f; const int j = G.recv; if (B.vz > 35) high++; else flat++; if (j >= 0) { const float d = len2(B.vx, B.vy); lead += s_aimy[0] - P[j].y; if (P[j].runt > 1) thr++; for (int q = 0; q < 240 && G.owner < 0 && G.state == ST_PLAY; q++) step(0, 0, 0, 0, 0); if (G.owner >= 0 && G.owner < 11) got++; (void)d; } else if (k > 5) { for (int q = 0; q < 200 && G.owner < 0 && G.state == ST_PLAY; q++) { step(0, 0, 0, 0, 0); if (B.z > top) top = B.z; } sum += top; top = 0; goals += G.state == ST_GOAL; } }
        printf("%-13s of %d: low %d high %d, man sent running %d, aimed %.0f ahead of him, reached a team-mate %d, waited %.2f s | skill moves %d shots %d, highest %.0f (bar 13), goals %d\n", T[k].name, n, flat, high, thr, -lead / fmaxf(1, flat + high), got, wait / fmaxf(1, flat + high), n_trick, e_[E_SHOT], sum / fmaxf(1, flat + high), goals); n_trick = 0; e_[E_SHOT] = 0; } }
