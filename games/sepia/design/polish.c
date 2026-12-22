/* polish: simplify a sketch without changing the puzzle. Every edit must leave the answers as long and as rich,
 * the needs proved and every creature mattering. polish seed seconds needs noflash < sketch */
#include <math.h>
#include <time.h>
#include "solve.h"
static uint32_t R = 1; static uint32_t rn(void) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; } static int need;
static Result base;
static int holds(const Level *l, Result *r) {
    g_without = 0; solve(l, r, 120000); if (r->over || r->len[0] < base.len[0] || r->len[0] > base.len[0] + 2 || r->len[1] < base.len[1] - 1 || r->len[1] > base.len[1] + 3 || r->copies[0] < base.copies[0] || r->copies[1] < base.copies[1] || r->turned[0] < base.turned[0] || r->turned[1] < base.turned[1] || r->waits[0] + r->pace[0] > base.waits[0] + base.pace[0] || r->waits[1] + r->pace[1] > base.waits[1] + base.pace[1] || r->states < base.states * 0.6) return 0;
    for (int k = 0; k < 11; k++) if (need >> k & 1) { Result q; g_without = 1u << k; solve(l, &q, 120000); g_without = 0; if (q.len[0] >= 0 || q.over) return 0; }
    for (int i = 0; i < l->nc; i++) { Level m = *l; Result q; m.nc--; for (int k = i; k < m.nc; k++) { m.kind[k] = m.kind[k + 1]; m.cpos[k] = m.cpos[k + 1]; m.cdir[k] = m.cdir[k + 1]; } solve(&m, &q, 120000); if (q.len[0] >= 0 && abs(q.len[0] - r->len[0]) < 2) return 0; } return 1;
}
static double mess(const Level *l, const Result *r) {
    double s = 0; for (int c = 0; c < NC; c++) { int t = l->ter[c], same = 0, w = 0; for (int d = 0; d < 4; d++) { int n = rules_next(c, d); if (n < 0) { w++; continue; } if (l->ter[n] == t) same++; else if ((d == 1 || d == 2) && t < 4 && l->ter[n] < 4) s += 1; if (l->ter[n] == T_WALL) w++; }
        if (t < 4) { if (!same) s += 2.2; if (!r->been[c] && !r->swum[c]) s += 2.5; else s += 0.12; if (w >= 3 && c != l->start && c != l->pearl) s += 0.8; } if (t == T_WALL && w == 0) s += 1.5; if (t == T_TRENCH) s += 0.3; } return s;
}
int main(int c, char **v) {
    char ln[256], rows[GH][64], skin = '.', head[4][256]; int nr = 0, nh = 0; (void)c; R = (uint32_t)atoi(v[1]) * 2654435761u | 1; double secs = atof(v[2]); need = atoi(v[3]);
    while (fgets(ln, sizeof ln, stdin)) { ln[strcspn(ln, "\n")] = 0; if (!strncmp(ln, "skin ", 5)) skin = ln[5]; else if (strlen(ln) == 20 && ln[9] == ' ' && ln[10] == ' ' && nr < GH) strcpy(rows[nr++], ln); else if (nh < 4) strcpy(head[nh++], ln); }
    Level l; if (nr < GH || !parse(&l, rows, skin)) { printf("no level\n"); return 1; } l.noflash = (uint8_t)atoi(v[4]); solve(&l, &base, 120000); Result r; if (!holds(&l, &r)) { printf("does not hold to begin with\n"); need = 0; } double m = mess(&l, &r); struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a); Level best = l; double bm = m, cm = m; Level cur = l;
    for (;;) { clock_gettime(CLOCK_MONOTONIC, &b); double u = ((b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9) / secs; if (u >= 1) break; Level t = cur; int k = rn() % 10, q = rn() % NC;
        if (k < 7) { int w = 1 + (rn() % 3 == 0), h = 1 + (rn() % 3 == 0), n = rules_next(q, rn() & 3), g = n < 0 || rn() % 4 == 0 ? T_WALL : t.ter[n]; if (g > T_TRENCH) continue; for (int y = q / GW; y < q / GW + h && y < GH; y++) for (int x = q % GW; x < q % GW + w && x < GW; x++) { int e = y * GW + x, busy = e == t.start || e == t.pearl || t.ter[e] == T_DEN; for (int i = 0; i < t.nc; i++) busy |= t.cpos[i] == e; for (int i = 0; i < t.nb; i++) busy |= t.bpos[i] == e; if (busy && (g > 3 || t.ter[e] == T_DEN)) continue; t.ter[e] = (uint8_t)g; } t.skin = t.ter[t.start]; }
        else { int d = rn() & 3, ok = 1; Level z = t; for (int e = 0; e < NC; e++) z.ter[e] = T_WALL; for (int e = 0; e < NC && ok; e++) if (t.ter[e] != T_WALL) { int n = rules_next(e, d); if (n < 0) ok = 0; else z.ter[n] = t.ter[e]; } if (!ok) continue;      /* slide the whole room: towards the middle */
            z.start = (uint8_t)rules_next(t.start, d); z.pearl = (uint8_t)rules_next(t.pearl, d); for (int i = 0; i < t.nc; i++) z.cpos[i] = (uint8_t)rules_next(t.cpos[i], d); for (int i = 0; i < t.nb; i++) z.bpos[i] = (uint8_t)rules_next(t.bpos[i], d); t = z; }
        Result q2; if (!memcmp(&t, &cur, sizeof t)) continue; double cost; { solve(&t, &q2, 120000); cost = mess(&t, &q2); int x0 = GW, x1 = 0, y0 = GH, y1 = 0; for (int e = 0; e < NC; e++) if (t.ter[e] != T_WALL) { int x = e % GW, y = e / GW; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; } cost += 0.15 * (abs(x0 - (GW - 1 - x1)) + abs(y0 - (GH - 1 - y1))); }
        double T = 0.7 * (1 - u); if (cost > cm && (rn() & 0xFFFF) / 65536.0 > exp((cm - cost) / (T + 0.01))) continue; if (!holds(&t, &q2)) continue; cur = t; cm = cost; if (cost < bm) { bm = cost; best = t; } }
    solve(&best, &r, 120000); printf("mess %.1f to %.1f  way %d pearl %d copies %d/%d turned %d/%d body %d/%d push %d/%d eat %d/%d waits %d/%d positions %d\n%s\n%s\nskin %c\n", m, bm, r.len[0], r.len[1], r.copies[0], r.copies[1], r.turned[0], r.turned[1], r.blocked[0], r.blocked[1], r.pushes[0], r.pushes[1], r.eats[0], r.eats[1], r.waits[0] + r.pace[0], r.waits[1] + r.pace[1], r.states, r.path[0], r.path[1], TC[best.skin]); show(stdout, &best); return 0;
}
