/* sketch2: the second chapter's workbench. Works on layouts for one idea until the level cannot be finished without it,
 * every creature, stone and sac matters, and most of the board is open water.
 *   sketch2 seed seconds key=value ...
 * e eels, p barracuda, n parrotfish, t lanternfish, m mimics, b boulders, r mirror shells, i ink sacs; T trenches, P pale, C current, G garden: at least so many cells; d thinking moves at least (see logic()); M at most; D rides on a current, on each way home
 * g grounds (.wcr)  need=a,b,c (names as in check.c)  w coats, k heads turned, lo hi length, F open cells.   INIT=file starts from a layout; POLISH=1 only tidies it */
#include <math.h>
#include <time.h>
#define CAPB 16
#include "solve.h"
static const struct { const char *n; unsigned f; } WOS[] = { { "flash", WO_FLASH }, { "body", WO_BODY }, { "push", WO_PUSH }, { "fill", WO_FILL }, { "eat", WO_EAT }, { "wait", WO_WAIT }, { "flashfish", WO_FLASHFISH }, { "flasheel", WO_FLASHEEL }, { "fishshade", WO_FISHSHADE }, { "stoneshade", WO_STONESHADE }, { "stonestop", WO_STONESTOP }, { "pale", WO_PALE }, { "ink", WO_INK }, { "drift", WO_DRIFT }, { "carry", WO_CARRY }, { "breath", WO_BREATH }, { "mirror", WO_MIRROR }, { "mimic", WO_MIMIC }, { "mimicshade", WO_MIMICSHADE }, { "flashbend", WO_FLASHBEND } };
#define NWO ((int)(sizeof WOS / sizeof *WOS))
static uint32_t R = 1; static uint32_t rn(void) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; } static double rf(void) { return (rn() & 0xFFFFFF) / 16777216.0; }
static int nk[5], nb, nr, ni, nT, nP, nC, nG, nD, nR, nM = 99, ng, wc = 3, wt, lo = 24, hi = 60, F = 46, lim = 14000; static unsigned need[8]; static int nneed; static uint8_t gr[4]; static char why[200];
static int obj(const Level *l, int c) { if (c == l->start || c == l->pearl) return 1; for (int i = 0; i < l->nc; i++) if (l->cpos[i] == c) return 1; for (int i = 0; i < l->nb; i++) if (l->bpos[i] == c) return 1; for (int i = 0; i < l->ni; i++) if (l->ipos[i] == c) return 1; return 0; }
static int spot(const Level *l) { for (int k = 0; k < 300; k++) { int c = rn() % NC; if (l->ter[c] < 4 && !obj(l, c)) return c; } return -1; }
static int edge(int c) { int x = c % GW, y = c / GW; return !x || !y || x == GW - 1 || y == GH - 1; }
static void fix(Level *l) { rules_patches(l); for (int c = 0; c < NC; c++) if (l->ter[c] == T_PALE && l->patch[c] >= MAXP) l->ter[c] = gr[0]; rules_patches(l); l->skin = l->ter[l->start] < 4 ? l->ter[l->start] : 0; }
/* floor: do not bother with the slow half unless the score could still reach this */
static double score(const Level *l, Result *r, int *sat, double floor_) {
    g_without = 0; *sat = 0; why[0] = 0; double s = 0; int all = 1;
    int un = 0, lone = 0, fl = 0, ww = 0, cnt[16] = { 0 }; for (int c = 0; c < NC; c++) { int t = l->ter[c], same = 0, wn = 0; int cu = t >= T_CUR && t < T_BUD; for (int d = 0; d < 4; d++) { int n = rules_next(c, d); if (n >= 0) { int u = l->ter[n]; wn += u == T_WALL; if (u == t || (cu && u >= T_CUR && u < T_BUD)) same++; else if (d == 1 || d == 2) un += t != T_WALL && u != T_WALL && t != T_DEN && u != T_DEN; } else wn++; } cnt[cu ? T_CUR : t]++; if (t != T_WALL) fl++; if (t != T_WALL && t != T_DEN && !same) lone++; if (t == T_WALL && !wn) ww++;
        if (cu) { int n = rules_next(c, t - T_CUR); if (n < 0 || l->ter[n] == T_WALL) s -= 4; else if (l->ter[n] >= T_CUR && l->ter[n] < T_BUD && ((l->ter[n] - T_CUR) ^ 2) == t - T_CUR) s -= 6; } }
    s -= un * 0.55 + lone * 3.0 + ww * 0.6 + fabs(fl - F) * 1.0; for (int k = 0; k < ng; k++) if (cnt[gr[k]] < 4) s -= 5;
    if (cnt[T_TRENCH] < nT) s -= 6 * (nT - cnt[T_TRENCH]), all = 0; if (cnt[T_TRENCH] > nT + 3) s -= cnt[T_TRENCH] - nT - 3; if (cnt[T_PALE] < nP) s -= 5 * (nP - cnt[T_PALE]), all = 0; if (cnt[T_PALE] > nP + 6) s -= cnt[T_PALE] - nP - 6; if (l->np > 3) s -= 4 * (l->np - 3); if (cnt[T_CUR] < nC) s -= 4 * (nC - cnt[T_CUR]), all = 0; if (cnt[T_CUR] > nC + 5) s -= cnt[T_CUR] - nC - 5; { int g = cnt[T_BUD] + cnt[T_BLOOM]; if (g < nG) s -= 4 * (nG - g), all = 0; if (g > nG + 8) s -= g - nG - 8; }
    solve(l, r, lim); if (r->over) return s - 200; if (r->len[1] < 0) return s + (r->len[0] < 0 ? -150 + (r->states < 400 ? r->states * 0.05 : 20) : -60); if (r->len[0] < 0) return s - 80;
    int L = r->len[0], P = r->len[1]; if (L < lo) { s -= (lo - L) * 2; all = 0; strcat(why, " short"); } if (L > hi) s -= (L - hi) * 2; double key[2]; for (int p = 0; p < 2; p++) key[p] = r->copies[p] + 1.3 * r->turned[p] + 1.5 * r->blocked[p] + 0.35 * r->pushes[p] + 1.2 * r->fills[p] + 0.4 * r->eats[p] + 1.0 * r->dyes[p] + 1.5 * r->inks[p] + 0.35 * r->drifts[p];
    s += 7 * fmin(r->copies[0], wc); if (r->copies[0] < wc) all = 0, strcat(why, " coats"); s += 8 * fmin(r->turned[0], wt); if (r->turned[0] < wt) all = 0, strcat(why, " turned");
    s += 3.0 * fmin(key[0], 14) - 0.30 * L - 2.2 * r->waits[0] - 1.2 * r->waits[1] - 2.0 * r->pace[0] - 1.0 * r->pace[1] + 1.8 * log2(1 + r->first[0]) + 0.4 * r->revisit[0];
    for (int p = 0; p < 2; p++) { s += 5 * fmin(r->drifts[p], nD); if (r->drifts[p] < nD) all = 0, strcat(why, " rides"); }
    if (nR) { Logic g; logic(l, &g, 0, lim); if (g.deeds < 0) return s - 60; s += 9 * fmin(g.real, nR) + 2 * fmin(fmax(0, g.real - nR), 4) + 3 * log2(1 + g.tried) + 5 * g.kinds - 1.2 * fmax(0, L - 4.0 * g.real) + 2 * fmin(g.timed, 4); if (g.real < nR) all = 0, strcat(why, " easy"); if (L > 5.0 * g.real + 4) all = 0, strcat(why, " swim"); if (g.real > nM) s -= 10 * (g.real - nM) + 2 * fmin(g.real - nR, 4), all = 0, strcat(why, " hard"); }
    int dp = P - L; if (dp < 3) { s -= (4 - dp) * 3; all = 0; strcat(why, " pearl"); } if (dp > 16) s -= (dp - 16) * 1.2; s += 3.5 * fmin(5, key[1] - key[0]); if (key[1] - key[0] < 1) all = 0, strcat(why, " pearlidea");
    { int c = l->start, x0 = GW, x1 = 0, y0 = GH, y1 = 0, n = 0; Did d; State q; uint8_t v[NC] = { 0 }; rules_start(l, &q); for (const char *w = r->path[1]; *w; w++) { rules_step(l, &q, (int)(strchr(ACT, *w) - ACT), &d); c = q.pos; if (!v[c]) n++; v[c] = 1; if (c % GW < x0) x0 = c % GW; if (c % GW > x1) x1 = c % GW; if (c / GW < y0) y0 = c / GW; if (c / GW > y1) y1 = c / GW; } s += 0.5 * fmin(n, 30) + 0.8 * (x1 - x0 + y1 - y0); }      /* the way wanders over the board */
    int idle = 0; for (int c = 0; c < NC; c++) if (l->ter[c] != T_WALL && l->ter[c] != T_DEN && l->ter[c] != T_TRENCH && !r->been[c] && !r->swum[c]) idle++; s -= idle * 1.0;
    int el = l->nc + l->nb + l->ni; double most = 34.0 * nneed + 8.0 * el; if (s + most < floor_) { strcat(why, " cut"); return s; }
    for (int k = 0; k < nneed; k++) { Result q; g_without = need[k]; solve(l, &q, lim * 3 / 2); g_without = 0; if (q.over) { all = 0; s -= 5; strcat(why, " ?need"); } else if (q.len[0] < 0) s += 34; else { all = 0; strcat(why, " need"); s += fmin(12, (q.len[0] - L) * 1.0); } }
    for (int w = 0; w < 3; w++) for (int i = 0; i < (w == 0 ? l->nc : w == 1 ? l->nb : l->ni); i++) { Level m = drop(l, w, i); Result q; solve(&m, &q, 60000); int a = q.over ? 0 : q.len[0] < 0 ? 12 : abs(L - q.len[0]), b = q.over ? 0 : q.len[1] < 0 ? 12 : abs(P - q.len[1]), d = a > b ? a : b; if (d < 2) { all = 0; s -= 14; strcat(why, " idle"); } s += fmin(d, 8); }
    *sat = all; return s;
}
static void special(Level *l) {
    int o[4], n = 0; if (nT) o[n++] = 0; if (nP) o[n++] = 1; if (nC) o[n++] = 2; if (nG) o[n++] = 3; if (!n) return; int k = o[rn() % n], c = rn() % NC, d = rn() & 3;
#define PUT(q, t) do { if (l->ter[q] != T_DEN && !obj(l, q)) l->ter[q] = (uint8_t)(t); } while (0)
    if (k == 0) PUT(c, T_TRENCH); else if (k == 1) { int e = rn() & 3, m = 1 + rn() % 3; for (int q = c; m-- && q >= 0; q = rules_next(q, e)) PUT(q, T_PALE); }
    else if (k == 2) { int m = 2 + rn() % 5; for (int q = c; m-- && q >= 0; q = rules_next(q, d)) { if (l->ter[q] == T_WALL && rn() % 3) break; PUT(q, T_CUR + d); } } else { int w = 1 + rn() % 3, h = 1 + rn() % 3, t = rn() % 3 ? T_BUD : T_BLOOM; for (int y = c / GW; y < c / GW + h && y < GH; y++) for (int x = c % GW; x < c % GW + w && x < GW; x++) if (l->ter[y * GW + x] != T_WALL || rn() % 2) PUT(y * GW + x, t); }
}
static void mutate(Level *l) {
    int k = rn() % 22, c;
    if (k < 7) { int x = rn() % GW, y = rn() % GH, w = 1 + rn() % 3, h = 1 + rn() % 3, t = gr[rn() % ng]; if (rn() % 3 == 0) { int n = rules_next(y * GW + x, rn() & 3); if (n >= 0 && l->ter[n] < 5) t = l->ter[n]; } for (int j = y; j < y + h && j < GH; j++) for (int i = x; i < x + w && i < GW; i++) { c = j * GW + i; if (l->ter[c] == T_DEN || (t > 3 && obj(l, c))) continue; l->ter[c] = (uint8_t)t; } }
    else if (k < 9) { c = rn() % NC; if (l->ter[c] == T_WALL) l->ter[c] = gr[rn() % ng]; else if (l->ter[c] != T_DEN && !obj(l, c)) l->ter[c] = T_WALL; }
    else if (k < 11) { c = rn() % NC; int n = rules_next(c, rn() & 3); if (n >= 0 && l->ter[n] < 4 && l->ter[c] != T_DEN) l->ter[c] = l->ter[n]; }
    else if (k < 14) special(l);
    else if (k < 17 && l->nc) { int i = rn() % l->nc; if (rn() & 1) { if (l->kind[i] != C_MIMIC) l->cdir[i] = rn() & 3; } else if ((c = spot(l)) >= 0) l->cpos[i] = (uint8_t)c; }
    else if (k == 17) { if ((c = spot(l)) >= 0) l->pearl = (uint8_t)c; } else if (k == 18) { if ((c = spot(l)) >= 0 && edge(c)) l->start = (uint8_t)c; }
    else if (k == 19) { if ((c = spot(l)) >= 0 && edge(c)) { for (int i = 0; i < NC; i++) if (l->ter[i] == T_DEN) l->ter[i] = gr[rn() % ng]; l->ter[c] = T_DEN; } }
    else if (k == 20 && l->nb) { int i = rn() % l->nb; if (l->bkind[i] && rn() % 3 == 0) l->bkind[i] = 3 - l->bkind[i]; else if ((c = spot(l)) >= 0) l->bpos[i] = (uint8_t)c; } else if (l->ni) { if ((c = spot(l)) >= 0) l->ipos[rn() % l->ni] = (uint8_t)c; }
    fix(l);
}
static void fresh(Level *l) {
    memset(l, 0, sizeof *l); l->start = l->pearl = NOWHERE; int n = 5 + rn() % 5; int sx[10], sy[10], st[10]; for (int i = 0; i < n; i++) { sx[i] = rn() % GW; sy[i] = rn() % GH; st[i] = gr[i < ng ? i : rn() % ng]; }
    for (int c = 0; c < NC; c++) { int b = 0, bd = 999; for (int i = 0; i < n; i++) { int dx = c % GW - sx[i], dy = c / GW - sy[i], d = dx * dx + dy * dy; if (d < bd) { bd = d; b = i; } } l->ter[c] = (uint8_t)st[b]; }
    for (int i = 0; i < NC - F; i++) l->ter[rn() % NC] = T_WALL; int c; do c = rn() % NC; while (!edge(c)); l->ter[c] = T_DEN; do c = spot(l); while (!edge(c)); l->start = (uint8_t)c; l->pearl = (uint8_t)spot(l);
    for (int k = 0; k < 5; k++) for (int i = 0; i < nk[k]; i++) { c = spot(l); l->kind[l->nc] = (uint8_t)k; l->cdir[l->nc] = k == C_MIMIC ? 0 : rn() & 3; l->cpos[l->nc++] = (uint8_t)c; } for (int i = 0; i < nb + nr; i++) { c = spot(l); l->bkind[l->nb] = i < nb ? B_STONE : 1 + (rn() & 1); l->bpos[l->nb++] = (uint8_t)c; } for (int i = 0; i < ni; i++) { c = spot(l); l->ipos[l->ni++] = (uint8_t)c; }
    for (int i = 0; i < 8; i++) special(l); fix(l);
}
int main(int c, char **v) {
    if (c < 4) return 1; R = (uint32_t)atoi(v[1]) * 2654435761u | 1; double secs = atof(v[2]);
    for (int i = 3; i < c; i++) { char *e = strchr(v[i], '='); if (!e) return 1; *e++ = 0; int n = atoi(e); const char *k = v[i];
        if (!strcmp(k, "need")) { for (char *t = strtok(e, ","); t; t = strtok(0, ",")) { int ok = 0; for (int q = 0; q < NWO; q++) if (!strcmp(t, WOS[q].n)) need[nneed++] = WOS[q].f, ok = 1; if (!ok) { printf("no such need %s\n", t); return 1; } } }
        else if (!strcmp(k, "g")) for (; *e; e++) gr[ng++] = (uint8_t)(strchr(TC, *e) - TC); else if (!strcmp(k, "lo")) lo = n; else if (!strcmp(k, "hi")) hi = n; else if (!strcmp(k, "lim")) lim = n;
        else switch (*k) { case 'e': nk[0] = n; break; case 'p': nk[1] = n; break; case 'n': nk[2] = n; break; case 't': nk[3] = n; break; case 'm': nk[4] = n; break; case 'b': nb = n; break; case 'r': nr = n; break; case 'i': ni = n; break; case 'T': nT = n; break; case 'P': nP = n; break; case 'C': nC = n; break; case 'G': nG = n; break; case 'D': nD = n; break; case 'd': nR = n; break; case 'M': nM = n; break; case 'w': wc = n; break; case 'k': wt = n; break; case 'F': F = n; break; default: return 1; } }
    Level init; int has = 0; if (getenv("INIT")) { FILE *f = fopen(getenv("INIT"), "r"); char ln[600], rows[GH][64], sk = '.'; int n = 0; while (f && fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\n")] = 0; if (!strncmp(ln, "skin ", 5)) sk = ln[5]; else if (isrow(ln) && n < GH) strcpy(rows[n++], ln); } if (n < GH || !parse(&init, rows, sk)) { printf("bad INIT\n"); return 1; } has = 1; }
    struct timespec a, b; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &a);
#define NOW() (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &b), (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9)
    Level best, cur; Result br, r; memset(&br, 0, sizeof br); double bs = -1e9; int bsat = 0, sat, evals = 0; char bwhy[200] = "";
    int runs = has ? 1 : 2; for (int run = 0; run < runs; run++) { double cs = -1e9, t0 = NOW(), per = secs / runs; int tries = 0; do { Level t; if (has) t = init; else fresh(&t); double s = score(&t, &r, &sat, -1e9); if (s > cs) { cs = s; cur = t; if (s + sat * 40 > bs + bsat * 40) { bs = s; best = t; bsat = sat; br = r; strcpy(bwhy, why); } } } while (!has && ++tries < 60 && NOW() - t0 < per * 0.12);
        for (;;) { double u = (NOW() - t0) / per; if (u >= 1) break; double T = (has ? 4 : 10) * pow(1 - u, 1.6) + 0.05; Level m = cur; int n = 1 + rn() % 3; while (n--) mutate(&m); evals++; double s = score(&m, &r, &sat, cs - 5 * T); if (s >= cs || rf() < exp((s - cs) / T)) { cs = s; cur = m; if (s + sat * 40 > bs + bsat * 40) { bs = s; best = m; bsat = sat; br = r; strcpy(bwhy, why); } } } }
    printf("score %.1f %s why%s way %d pearl %d coats %d/%d turned %d/%d body %d push %d dye %d/%d ink %d/%d drift %d/%d mimic %d waits %d+%d positions %d evals %d\n%s\n%s\nskin %c\n", bs, bsat ? "ALL" : "partial", bwhy, br.len[0], br.len[1], br.copies[0], br.copies[1], br.turned[0], br.turned[1], br.blocked[0], br.pushes[0], br.dyes[0], br.dyes[1], br.inks[0], br.inks[1], br.drifts[0], br.drifts[1], br.mimics[0], br.waits[0], br.pace[0], br.states, evals, br.path[0], br.path[1], TC[best.skin]); show(stdout, &best); return 0;
}
