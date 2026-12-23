/* A test player: it looks one move ahead, and sometimes misses the best one, like a person. Plays every level many times and prints fair move counts.
 * gcc -O2 -fopenmp design/tune.c src/rules.c -o tune; ./tune games > design/tuned.txt */
#include "../src/rules.h"
#include "../src/levels.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int play(Game *g) { int n = 0; while (rules_wave(g)) { n++; int k = 0; while (rules_fall(g)) if (++k > 200) { fprintf(stderr, "never settles\n"); exit(1); } if (n > 60) { fprintf(stderr, "a very long turn\n"); break; } } return n; }
static double worth(const Game *g) { double v = 0; for (int i = 0; i < 3; i++) if (g->goal[i].type) { double f = (double)g->goal[i].got / g->goal[i].need; v += f * 100; if (g->goal[i].type == G_BOULDER) for (int k = 0; k < BN; k++) if (g->c[k].kind == K_BOULDER) { v += (k / BW) * 6; for (int y = k / BW + 1; y < BH; y++) { const Cell *q = &g->c[y * BW + k % BW]; v -= q->blk ? 3 * q->hp : q->lock ? 2 : 0; } }; if (g->goal[i].type == G_GREAT && g->ghp) v += (40 - g->ghp) * 2.2; }
    int hp = 0; for (int k = 0; k < BN; k++) { hp += g->c[k].blk == B_ROCK ? g->c[k].hp : 0; hp += g->c[k].lock; v += g->c[k].pw * 3 + (g->c[k].kind == K_OPAL ? 6 : 0); } return v - hp * .8 + g->moves * 4; }
static int game(const Level *l, int stop, uint32_t seed, int maxm, int *used, int *score, int *left) {
    Game g; rules_start(&g, l, stop, seed); g.moves = (int16_t)maxm; uint32_t r = seed * 977 + 5; *left = 0;
    for (int t = 0; t < maxm * 3 && g.moves > 0; t++) {
        int ba = -1, bb = 0; double bv = -1e9;
        for (int i = 0; i < BN; i++) for (int k = 0; k < 2; k++) { if (k ? i / BW == BH - 1 : i % BW == BW - 1) continue; int j = i + (k ? BW : 1); if (!rules_can(&g, i, j)) continue; r = r * 1664525u + 1013904223u; if ((r >> 16) % 100 < 45) continue;      /* didn't see it */
            Game h = g; h.rng ^= r | 1; rules_swap(&h, i, j); rules_wave(&h); for (int f = 0; f < 40 && rules_fall(&h); f++) ; double v = worth(&h) + (r >> 20) % 7; if (v > bv) { bv = v; ba = i; bb = j; } }
        if (ba < 0) { if (!rules_hint(&g, &ba, &bb)) { rules_shuffle(&g); if (!rules_hint(&g, &ba, &bb)) { if (getenv("WHERE")) fprintf(stderr, "stuck %d.%d\n", stop + 1, (int)(l - LEVEL) % 10 + 1); return -1; } } }
        rules_swap(&g, ba, bb); play(&g); if (rules_won(&g)) { *used = maxm - g.moves; *left = 0; for (int k = 0; k < 30 && rules_finale(&g); k++) play(&g); *score = g.score; return 1; } rules_turn(&g);
    }
    return 0;
}
static int cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
int main(int c, char **v) {
    int N = c > 1 ? atoi(v[1]) : 100, stuck = 0; static int M[NLEVEL], S2[NLEVEL], S3[NLEVEL], pc[NLEVEL];
#pragma omp parallel for schedule(dynamic) reduction(+:stuck)
    for (int n = 0; n < NLEVEL; n++) {
        int *u = malloc(sizeof(int) * (size_t)N), won = 0, stop = n / 10, k = n % 10, use, sc, left; for (int s = 0; s < N; s++) { int r = game(&LEVEL[n], stop, (uint32_t)(n * 1000 + s + 1), 90, &use, &sc, &left); if (r < 0) stuck++; u[s] = r == 1 ? use : 200; won += r == 1; }
        qsort(u, (size_t)N, sizeof(int), cmp);
        static const int WAVE[10] = { 6, 3, 0, -3, 5, -2, -5, 2, -6, -4 }; int want = (stop == 0 ? 97 : stop < 3 ? 93 : 91 - stop) + WAVE[k]; if (want > 98) want = 98;      /* how often the test player should win */
        int m = u[N * want / 100 < N ? N * want / 100 : N - 1]; if (m < 12) m = 12; if (m > 60) m = 60; M[n] = m; int w = 0, *q = malloc(sizeof(int) * (size_t)N);
        for (int s = 0; s < N; s++) { if (game(&LEVEL[n], stop, (uint32_t)(n * 1000 + s + 50001), m, &use, &sc, &left) == 1) q[w++] = sc + left * 420; }
        pc[n] = w * 100 / N; qsort(q, (size_t)w, sizeof(int), cmp); S2[n] = w ? q[w * 40 / 100] / 100 * 100 : 1000; S3[n] = w ? q[w * 78 / 100] / 100 * 100 : 2000; if (S2[n] > S3[n]) S2[n] = S3[n];
        free(u); free(q);
    }
    for (int n = 0; n < NLEVEL; n++) { printf("%d %d %d %d\n", n, M[n], S2[n], S3[n]); fprintf(stderr, "%d.%d:%d/%d%%%s", n / 10 + 1, n % 10 + 1, M[n], pc[n], n % 10 == 9 ? "\n" : " "); } fprintf(stderr, "stuck boards: %d\n", stuck); return 0;
}
