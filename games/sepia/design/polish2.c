/* polish2: polish.c for the second chapter: simplifies a sketch without changing the puzzle, and keeps the board open.
 * polish2 seed seconds need,need < sketch */
#include <math.h>
#include <time.h>
#define CAPB 16
#include "solve.h"
static uint32_t R = 1; static uint32_t rn(void) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; } static unsigned need[8]; static int nneed, open0, lim = 40000;
static const struct { const char *n; unsigned f; } WOS[] = { { "body", WO_BODY }, { "flasheel", WO_FLASHEEL }, { "push", WO_PUSH }, { "fill", WO_FILL }, { "eat", WO_EAT }, { "flashfish", WO_FLASHFISH }, { "pale", WO_PALE }, { "ink", WO_INK }, { "drift", WO_DRIFT }, { "carry", WO_CARRY }, { "breath", WO_BREATH }, { "mirror", WO_MIRROR }, { "mimic", WO_MIMIC }, { "mimicshade", WO_MIMICSHADE }, { "flashbend", WO_FLASHBEND } };
static Result base; static Logic lb;
static int opens(const Level *l) { int n = 0; for (int c = 0; c < NC; c++) n += l->ter[c] != T_WALL; return n; }
static int holds(const Level *l, Result *r) {
    if (l->np > MAXP || opens(l) < open0) return 0; g_without = 0; solve(l, r, lim); if (r->over || r->len[0] < base.len[0] || r->len[0] > base.len[0] + 4 || r->len[1] < base.len[1] - 1 || r->len[1] > base.len[1] + 5 || r->states < base.states * 0.5 || r->len[1] - r->len[0] < 3) return 0;      /* the pearl stays a detour */
    for (int p = 0; p < 2; p++) if (r->copies[p] < base.copies[p] || r->turned[p] < base.turned[p] || r->dyes[p] < base.dyes[p] || r->inks[p] < base.inks[p] || r->drifts[p] < base.drifts[p] || r->pushes[p] < base.pushes[p] - 1 || r->waits[p] + r->pace[p] > base.waits[p] + base.pace[p]) return 0;
    { Logic g; logic(l, &g, 0, lim); if (g.deeds < 0 || g.over > lb.over || g.real < lb.real || g.kinds < lb.kinds || g.timed < lb.timed || g.tried < lb.tried * 0.7) return 0; }      /* it must take as much thinking as before */
    for (int k = 0; k < nneed; k++) { Result q; g_without = need[k]; solve(l, &q, lim); g_without = 0; if (q.len[0] >= 0 || q.over) return 0; }
    for (int w = 0; w < 3; w++) for (int i = 0; i < (w == 0 ? l->nc : w == 1 ? l->nb : l->ni); i++) { Level m = drop(l, w, i); Result q; solve(&m, &q, 60000); if (q.over) return 0; if (q.len[0] >= 0 && abs(q.len[0] - r->len[0]) < 2 && q.len[1] >= 0 && abs(q.len[1] - r->len[1]) < 2) return 0; } return 1;
}
static double mess(const Level *l, const Result *r) {
    double s = 0; for (int c = 0; c < NC; c++) { int t = l->ter[c], same = 0, w = 0, cu = t >= T_CUR && t < T_BUD; for (int d = 0; d < 4; d++) { int n = rules_next(c, d); if (n < 0) { w++; continue; } int u = l->ter[n]; if (u == t || (cu && u >= T_CUR && u < T_BUD)) same++; else if ((d == 1 || d == 2) && t != T_WALL && u != T_WALL) s += 1; if (u == T_WALL) w++; }
        if (t != T_WALL && t != T_DEN) { if (!same) s += 2.6; if (!r->been[c] && !r->swum[c] && t != T_TRENCH) s += 1.5; } if (t == T_WALL && w == 0) s += 1.0; if (t == T_WALL && w == 4) s -= 0; } return s;
}
int main(int c, char **v) {
    char ln[600], rows[GH][64], skin = '.'; int nr = 0; (void)c; R = (uint32_t)atoi(v[1]) * 2654435761u | 1; double secs = atof(v[2]); for (char *t = strtok(v[3], ","); t; t = strtok(0, ",")) for (unsigned q = 0; q < sizeof WOS / sizeof *WOS; q++) if (!strcmp(t, WOS[q].n)) need[nneed++] = WOS[q].f;
    while (fgets(ln, sizeof ln, stdin)) { ln[strcspn(ln, "\n")] = 0; if (!strncmp(ln, "skin ", 5)) skin = ln[5]; else if (isrow(ln) && nr < GH) strcpy(rows[nr++], ln); }
    Level l; Result r; if (nr < GH || !parse(&l, rows, skin)) { printf("no level\n"); return 1; } solve(&l, &base, lim); logic(&l, &lb, 0, lim); open0 = opens(&l) - 3; if (!holds(&l, &r)) { printf("does not hold to begin with\n"); return 1; }
    double m = mess(&l, &r), bm = m, cm = m; struct timespec a, b; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &a); Level best = l, cur = l;
    for (;;) { clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &b); double u = ((b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9) / secs; if (u >= 1) break; Level t = cur; int q = rn() % NC, w = 1 + rn() % 3 / 2 + (rn() % 6 == 0), h = 1 + rn() % 3 / 2, n = rules_next(q, rn() & 3), g = n < 0 || rn() % 8 == 0 ? T_WALL : t.ter[n]; if (g == T_DEN) continue;
        for (int y = q / GW; y < q / GW + h && y < GH; y++) for (int x = q % GW; x < q % GW + w && x < GW; x++) { int e = y * GW + x, busy = e == t.start || e == t.pearl; for (int i = 0; i < t.nc; i++) busy |= t.cpos[i] == e; for (int i = 0; i < t.nb; i++) busy |= t.bpos[i] == e; for (int i = 0; i < t.ni; i++) busy |= t.ipos[i] == e; if (t.ter[e] == T_DEN || (busy && g > 3)) continue; t.ter[e] = (uint8_t)g; } t.skin = t.ter[t.start]; rules_patches(&t);
        if (!memcmp(&t, &cur, sizeof t)) continue; Result q2; if (t.np > MAXP) continue; solve(&t, &q2, lim); if (q2.len[0] < 0) continue; double cost = mess(&t, &q2), T = 0.8 * (1 - u); if (cost > cm && (rn() & 0xFFFF) / 65536.0 > exp((cm - cost) / (T + 0.01))) continue; if (!holds(&t, &q2)) continue; cur = t; cm = cost; if (cost < bm) { bm = cost; best = t; } }
    solve(&best, &r, lim); printf("mess %.1f to %.1f  open %d way %d pearl %d coats %d/%d turned %d/%d push %d/%d dye %d/%d ink %d/%d drift %d/%d waits %d/%d positions %d\n%s\n%s\nskin %c\n", m, bm, opens(&best), r.len[0], r.len[1], r.copies[0], r.copies[1], r.turned[0], r.turned[1], r.pushes[0], r.pushes[1], r.dyes[0], r.dyes[1], r.inks[0], r.inks[1], r.drifts[0], r.drifts[1], r.waits[0] + r.pace[0], r.waits[1] + r.pace[1], r.states, r.path[0], r.path[1], TC[best.skin]); show(stdout, &best); return 0;
}
