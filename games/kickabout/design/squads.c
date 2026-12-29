/* The squads: what each kind of player is like, and whether it shows in play. gcc -O2 -w -Isrc design/squads.c -lm -o squads && ./squads */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) { }
#include "brain.inc"
#include "tick.inc"
int main(void) { int n[Y_N] = { 0 }; float a[Y_N][5] = { { 0 } }, lo[5] = { 9, 9, 9, 9, 9 }, hi[5] = { 0 }; for (int t = 0; t < 32; t++) for (int k = 0; k < 11; k++) { Man m = { 0 }; const int y = man_make(&m, t, k, t % 5, 7, 7, 7, 7); const float v[5] = { m.pace, m.skill, m.shoot, m.pass, m.tackle }; n[y]++; for (int i = 0; i < 5; i++) { a[y][i] += v[i]; if (k) { lo[i] = fminf(lo[i], v[i]); hi[i] = fmaxf(hi[i], v[i]); } } }
    printf("%-12s men  pace skill shot pass tackle\n", ""); for (int y = 0; y < Y_N; y++) printf("%-12s %3d  %.2f %.2f  %.2f %.2f %.2f\n", KIND[y].name, n[y], a[y][0] / n[y], a[y][1] / n[y], a[y][2] / n[y], a[y][3] / n[y], a[y][4] / n[y]); printf("lowest and highest: "); for (int i = 0; i < 5; i++) printf("%.2f-%.2f  ", lo[i], hi[i]); puts("");
    puts("\nstars:"); for (int t = 0; t < 32; t++) for (int k = 1; k < 11; k++) { Man m = { 0 }; const int y = man_make(&m, t, k, 0, 8, 8, 7, 7); if (m.star && t < 6) printf("team %d no %d %s, ", t, k + 1, KIND[y].name); } puts("");
    /* whole matches between equal sides, a different pair each time: what each kind does */
    static float goals[Y_N][2], tricks[Y_N][2], beat[Y_N][2], pos[Y_N][2], men[Y_N][2]; for (int g = 0; g < 96; g++) { s_rng = 99 + g * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { g % 5, 0, 1, 4, 7, 7, 7, 7, g % 32 }, r = { g / 5 % 5, 0, 1, 4, 7, 7, 7, 7, (g * 7 + 5) % 32 }; match_start(q, r, 240); for (int i = 0; i < 22; i++) men[P[i].kind][P[i].star]++; int st = 0, trk = 0, nb = n_beat;
        for (int k = 0; k < 120 * 700 && G.state != ST_END; k++) { const int o = G.owner; match_tick(1 / 120.f); if (G.state == ST_GOAL && st != ST_GOAL && G.scorer >= 0 && !G.own) goals[P[G.scorer].kind][P[G.scorer].star]++; st = G.state; if (o >= 0) { const Man *m = &P[o]; if (m->trick && !trk) tricks[m->kind][m->star]++; trk = m->trick; if (n_beat != nb) beat[m->kind][m->star] += n_beat - nb; } nb = n_beat; } }
    puts("a match each   men | goals per 100  skill moves  men beaten for each move"); for (int y = 1; y < Y_N; y++) for (int s = 0; s < 2; s++) if (men[y][s] > 5) printf("%-12s%s %4.0f | %6.1f  %6.2f  %5.2f\n", KIND[y].name, s ? "*" : " ", men[y][s], 100 * goals[y][s] / men[y][s], tricks[y][s] / men[y][s], beat[y][s] / fmaxf(1, tricks[y][s])); return 0; }
