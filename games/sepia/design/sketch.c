/* sketch: works on layouts for one idea until it cannot be solved without that idea.
 * sketch seed seconds eels pikes parrots turners stones trench(0/1) ground(e.g. .wc) needs(mask) copies turned lo hi noflash */
#include <math.h>
#include <time.h>
#include "solve.h"
static uint32_t R = 1; static uint32_t rn(void) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; } static double rf(void) { return (rn() & 0xFFFFFF) / 16777216.0; }
static int nk[4], nb, trench, need, wc, wt, lo, hi, nof, ng; static double floor_ = 34; static uint8_t gr[4];
static int s_why; static Level s_init; static int s_has;
static int freec(const Level *l, int c) { if (l->ter[c] > 3 || c == l->start || c == l->pearl) return 0; for (int i = 0; i < l->nc; i++) if (l->cpos[i] == c) return 0; for (int i = 0; i < l->nb; i++) if (l->bpos[i] == c) return 0; return 1; }
static int spot(const Level *l) { for (int k = 0; k < 200; k++) { int c = rn() % NC; if (freec(l, c)) return c; } return -1; }
static int edge(int c) { int x = c % GW, y = c / GW; return !x || !y || x == GW - 1 || y == GH - 1; }
static double score(const Level *l, Result *r, int *sat) {
    g_without = 0; solve(l, r, 60000); *sat = 0; s_why = 0; if (r->over) return -200; double s = 0;
    if (r->len[1] < 0) return r->len[0] < 0 ? -150 + (r->states < 400 ? r->states * 0.05 : 20) : -40; if (r->len[0] < 0) return -60;
    int all = 1; for (int k = 0; k < 11; k++) if (need >> k & 1) { Result q; g_without = 1u << k; solve(l, &q, 150000); g_without = 0; if (q.over) { all = 0; s_why |= 1; s -= 5; } else if (q.len[0] < 0) s += 34; else { all = 0; s_why |= 2 | (256 << k); s += fmin(12, (q.len[0] - r->len[0]) * 1.0); } }
    for (int i = 0; i < l->nc; i++) { Level m = *l; Result q; m.nc--; for (int k = i; k < m.nc; k++) { m.kind[k] = m.kind[k + 1]; m.cpos[k] = m.cpos[k + 1]; m.cdir[k] = m.cdir[k + 1]; } solve(&m, &q, 60000); int d = q.len[0] < 0 ? 12 : abs(r->len[0] - q.len[0]); if (d < 2) { all = 0; s_why |= 4; s -= 14; } s += fmin(d, 8); }
    for (int i = 0; i < l->nb; i++) { Level m = *l; Result q; m.nb--; for (int k = i; k < m.nb; k++) m.bpos[k] = m.bpos[k + 1]; solve(&m, &q, 60000); int d = q.len[0] < 0 ? 12 : abs(r->len[0] - q.len[0]); if (d < 2) { all = 0; s_why |= 4; s -= 14; } s += fmin(d, 8); }
    int L = r->len[0], P = r->len[1]; if (L < lo) { s -= (lo - L) * 2; all = 0; s_why |= 128; } if (L > hi) s -= (L - hi) * 2; double key[2]; for (int p = 0; p < 2; p++) key[p] = r->copies[p] + 1.3 * r->turned[p] + 1.5 * r->blocked[p] + 0.35 * r->pushes[p] + 1.2 * r->fills[p] + 0.4 * r->eats[p];
    s += 7 * fmin(r->copies[0], wc); if (r->copies[0] < wc) all = 0, s_why |= 8; s += 8 * fmin(r->turned[0], wt); if (r->turned[0] < wt) all = 0, s_why |= 16;
    s += 3.2 * fmin(key[0], 9) - 0.45 * L - 2.2 * r->waits[0] - 1.2 * r->waits[1] - 2.0 * r->pace[0] - 1.0 * r->pace[1] + 1.6 * log2(1 + r->first[0]) + 0.5 * r->revisit[0];      /* decisions to a step, and how many places there are to go wrong before the way out */
    int dp = P - L; if (dp < 4) { s -= (4 - dp) * 3; all = 0; s_why |= 32; } if (dp > 14) s -= (dp - 14) * 1.2; s += 4 * fmin(4, key[1] - key[0]); if (key[1] - key[0] < 1) all = 0, s_why |= 64;
    /* tidiness: broad patches in a tight room cut out of the rock, no confetti */
    int un = 0, lone = 0, fl = 0, ww = 0, tr = 0, cnt[4] = { 0 }; for (int c = 0; c < NC; c++) { int t = l->ter[c], same = 0, wn = 0, nn = 0; for (int d = 0; d < 4; d++) { int n = rules_next(c, d); if (n >= 0) { nn++; wn += l->ter[n] == T_WALL; if (l->ter[n] == t) same++; else if (d == 1 || d == 2) un += t < 4 && l->ter[n] < 4; } else wn++; } if (t < 4) { cnt[t]++; fl++; if (!same) lone++; } if (t == T_WALL && wn == 0) ww++; tr += t == T_TRENCH; }
    s -= un * 0.6 + lone * 2.0 + ww * 2.0 + tr * 0.5 + fabs(fl - floor_) * 0.7; for (int k = 0; k < ng; k++) if (cnt[gr[k]] < 3) s -= 5; if (trench && !tr) s -= 5; *sat = all; return s;
}
static void mutate(Level *l) {
    int k = rn() % 16, c;
    if (k < 6) { int x = rn() % GW, y = rn() % GH, w = 1 + rn() % 3, h = 1 + rn() % 3, t = gr[rn() % ng]; if (rn() % 3 == 0) { int n = rules_next(y * GW + x, rn() & 3); if (n >= 0 && l->ter[n] < 6) t = l->ter[n]; } for (int j = y; j < y + h && j < GH; j++) for (int i = x; i < x + w && i < GW; i++) { c = j * GW + i; if (l->ter[c] == T_DEN) continue; if (t > 3 && !freec(l, c)) continue; l->ter[c] = (uint8_t)t; } }
    else if (k < 8) { c = rn() % NC; if (freec(l, c)) l->ter[c] = (trench && (rn() & 1)) ? T_TRENCH : T_WALL; else if (l->ter[c] == T_WALL || l->ter[c] == T_TRENCH) l->ter[c] = gr[rn() % ng]; if (rn() % 3 == 0) { int d = rn() & 1, q = c; for (int i = 0; i < 3 && (q = rules_next(q, d)) >= 0; i++) if (freec(l, q)) l->ter[q] = T_WALL; } }
    else if (k < 10) { c = rn() % NC; if (l->ter[c] == T_WALL || l->ter[c] == T_TRENCH) l->ter[c] = gr[rn() % ng]; }
    else if (k < 12 && l->nc) { int i = rn() % l->nc; if (rn() & 1) l->cdir[i] = rn() & 3; else if ((c = spot(l)) >= 0) l->cpos[i] = (uint8_t)c; }
    else if (k == 12) { if ((c = spot(l)) >= 0) l->pearl = (uint8_t)c; }
    else if (k == 13) { if ((c = spot(l)) >= 0 && edge(c)) { l->start = (uint8_t)c; } }
    else if (k == 14) { if ((c = spot(l)) >= 0 && edge(c)) { for (int i = 0; i < NC; i++) if (l->ter[i] == T_DEN) l->ter[i] = gr[rn() % ng]; l->ter[c] = T_DEN; } }
    else if (l->nb) { if ((c = spot(l)) >= 0) l->bpos[rn() % l->nb] = (uint8_t)c; }
    l->skin = l->ter[l->start] < 4 ? l->ter[l->start] : 0;
}
static void fresh(Level *l) {
    memset(l, 0, sizeof *l); l->noflash = (uint8_t)nof; l->start = l->pearl = NOWHERE; int n = 5 + rn() % 5; int sx[10], sy[10], st[10]; for (int i = 0; i < n; i++) { sx[i] = rn() % GW; sy[i] = rn() % GH; st[i] = gr[i < ng ? i : rn() % ng]; }
    for (int c = 0; c < NC; c++) { int b = 0, bd = 999; for (int i = 0; i < n; i++) { int dx = c % GW - sx[i], dy = c / GW - sy[i], d = dx * dx + dy * dy; if (d < bd) { bd = d; b = i; } } l->ter[c] = (uint8_t)st[b]; }
    for (int i = 0; i < 26; i++) { int c = rn() % NC; l->ter[c] = trench && i < 4 ? T_TRENCH : T_WALL; } int c; do c = rn() % NC; while (!edge(c)); l->ter[c] = T_DEN; do c = spot(l); while (!edge(c)); l->start = (uint8_t)c; l->pearl = (uint8_t)spot(l);
    for (int k = 0; k < 4; k++) for (int i = 0; i < nk[k]; i++) { c = spot(l); l->kind[l->nc] = (uint8_t)k; l->cdir[l->nc] = rn() & 3; l->cpos[l->nc++] = (uint8_t)c; } for (int i = 0; i < nb; i++) l->bpos[l->nb++] = (uint8_t)spot(l); l->skin = l->ter[l->start] < 4 ? l->ter[l->start] : 0;
}
int main(int c, char **v) {
    if (c < 16) return 1; R = (uint32_t)atoi(v[1]) * 2654435761u | 1; double secs = atof(v[2]); for (int i = 0; i < 4; i++) nk[i] = atoi(v[3 + i]); nb = atoi(v[7]); trench = atoi(v[8]); for (char *p = v[9]; *p; p++) gr[ng++] = (uint8_t)(strchr(TC, *p) - TC); need = atoi(v[10]); wc = atoi(v[11]); wt = atoi(v[12]); lo = atoi(v[13]); hi = atoi(v[14]); nof = atoi(v[15]); if (c > 16) floor_ = atof(v[16]);
    if (getenv("INIT")) { FILE *f = fopen(getenv("INIT"), "r"); char ln[256], rows[GH][64], sk = '.'; int n = 0; while (f && fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\n")] = 0; if (!strncmp(ln, "skin ", 5)) sk = ln[5]; else if (strlen(ln) == 20 && n < GH) strcpy(rows[n++], ln); } if (n == GH && parse(&s_init, rows, sk)) { s_has = 1; s_init.noflash = (uint8_t)nof; } else { printf("bad INIT\n"); return 1; } }
    struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a); Level best; double bs = -1e9; int bsat = 0, bwhy = 0; Result br; memset(&br, 0, sizeof br); double per = secs / 2;
    for (int run = 0; run < 2; run++) { Level cur; Result r; int sat; double cs = -1e9; for (int i = 0; i < 40; i++) { Level t; if (s_has) t = s_init; else fresh(&t); double s = score(&t, &r, &sat); if (s > cs) { cs = s; cur = t; } } double t0; clock_gettime(CLOCK_MONOTONIC, &b); t0 = (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9;
        for (;;) { clock_gettime(CLOCK_MONOTONIC, &b); double t = (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9, u = (t - t0) / per; if (u >= 1) break; double T = 9 * pow(1 - u, 1.5) + 0.05; Level m = cur; int n = 1 + rn() % 3; while (n--) mutate(&m); double s = score(&m, &r, &sat); if (s >= cs || rf() < exp((s - cs) / T)) { cs = s; cur = m; if (s + sat * 40 > bs + bsat * 40) { bs = s; best = m; bsat = sat; br = r; bwhy = s_why; } } } }
    printf("score %.1f %s why %x way %d pearl %d copies %d/%d turned %d/%d body %d push %d eat %d waits %d+%d positions %d\n%s\n%s\n", bs, bsat ? "ALL" : "partial", bwhy, br.len[0], br.len[1], br.copies[0], br.copies[1], br.turned[0], br.turned[1], br.blocked[0], br.pushes[0], br.eats[0], br.waits[0], br.pace[0], br.states, br.path[0], br.path[1]); printf("skin %c\n", TC[best.skin]); show(stdout, &best); return 0;
}
