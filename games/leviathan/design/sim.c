/* Leviathan: computer players for the rules. gcc -O3 -march=native -fopenmp -w -o /tmp/levi/sim games/leviathan/design/sim.c games/leviathan/src/rules.c -lm
   whole journeys by a careful player (looks at how the round will end), a hasty one (ignores the giant's move) and a random one */
#include "../src/rules.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <omp.h>
enum { CAREFUL, HASTY, RANDOM };
#include "judge.h"
static double value(const State *a, int skill) { State s = *a; if (skill != RANDOM) { round_foes(&s); if (skill == CAREFUL || s.mv == M_REST) round_giant(&s); } return judge(&s); }
typedef struct { State s; double v; } Node;
typedef struct { int act[NKIND], used[NKIND], rounds, battles, under, wiped, sunk, bw[ACTS][COLS], bn[ACTS][COLS], gw[NGOAL], gn[NGOAL], ew, en, kw[NKIND], kn[NKIND], gr[NGOAL], hurt[NGOAL]; uint64_t rel; int up[CREW]; } Tally;
static int BEAM = 8;
#define BMAX 10
static void turn(State *s, int skill, uint32_t *r, Tally *t) {
    if (skill == RANDOM) { for (int c = 0; c < CREW; c++) { int8_t d[NCELL]; reach(s, c, d); int o[NCELL], n = 0; for (int b = 0; b < NCELL; b++) if (d[b] >= 0) o[n++] = b; if (n) crew_move(s, c, o[rnd(r) % n]); uint8_t q[NTARGET]; int m = targets(s, c, q); if (m) crew_act(s, c, q[rnd(r) % m]); if (s->over) return; } return; }
    static const uint8_t P[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } }; Node best; best.v = -1e9;
    /* the herd: called when it helps */
    State roots[16]; int nr = 0; roots[nr++] = *s; for (int g = 0; g < 5; g++) if (s->herd >> g & 1) for (int w = 0; w < (g == WHALE ? 4 : 1); w++) { roots[nr] = *s; herd_call(&roots[nr], g, w); if (roots[nr].over == 1) { *s = roots[nr]; return; } nr++; }
    for (int z = 0; z < nr; z++) for (int p = 0; p < 6; p++) { Node beam[BMAX]; int nb = 1; beam[0].s = roots[z]; beam[0].v = 0;
        for (int k = 0; k < CREW; k++) { int c = P[p][k]; Node nx[BMAX]; int nn = 0;
            for (int b = 0; b < nb; b++) { int8_t d[NCELL]; reach(&beam[b].s, c, d); int any = 0; for (int e = 0; e < NCELL; e++) { if (d[e] < 0) continue; State m = beam[b].s; crew_move(&m, c, e); uint8_t q[NTARGET]; int n = targets(&m, c, q); for (int a = -1; a < n; a++) { State x = m; if (a >= 0) crew_act(&x, c, q[a]); any = 1; double v = value(&x, skill) - (z ? 25 : 0); int i = nn < BEAM ? nn++ : nx[BEAM - 1].v < v ? BEAM - 1 : -1; if (i < 0) continue; while (i > 0 && nx[i - 1].v < v) nx[i] = nx[i - 1], i--; nx[i].s = x; nx[i].v = v; } }
                if (!any) { int i = nn < BEAM ? nn++ : -1; if (i >= 0) nx[i] = beam[b]; } }
            memcpy(beam, nx, sizeof beam); nb = nn; if (beam[0].s.over == 1) break; }
        if (nb && beam[0].v > best.v) best = beam[0]; if (best.s.over == 1) break; }
    *s = best.s; for (int i = 0; i < CREW; i++) { Unit *u = &s->u[i]; if (u->fl & F_ACTED) t->act[u->k]++; if (u->fl & F_TWO) t->used[u->k]++; }
}
static const char *S[3] = { "careful", "hasty", "random" }, *KN[NKIND] = { "", "harpooner", "anchor", "drummer", "diver", "gardener", "singer", "kite", "bomber" }, *GN[NGOAL] = { "hooks", "rescue", "storm", "great hook", "ambush", "boss" }, *BN[5] = { "hookmaster", "bell", "net queen", "powder", "admiral+land" };
static const char *RN[NRELIC] = { "oil", "bonedrum", "bell", "boots", "feather", "pearlnet", "fishhook", "seed", "thorn", "mortar", "cloak", "spores", "mossbag", "blood", "fury", "steady", "milk", "lullaby", "glass", "rope", "gloves", "file", "charm", "crowbar", "horn", "tooth", "herdbell", "lantern", "cork", "mirror", "seaglass", "bait", "fish", "locket", "oar", "whet", "soup", "purse", "ring", "spyglass" };
static int force = -1, norel = 0;
static void gift(uint32_t *r, Unit *c) { for (int q = 0; q < 40; q++) { int i = rnd(r) % 3, g = rnd(r) % NGIFT; if (!gift_open(&c[i], g)) continue; c[i].up |= (uint8_t)(1 << g); if (!g) c[i].max++, c[i].hp++; return; } }
static void relic(uint32_t *r, uint64_t *rel) { if (norel) return; for (int q = 0; q < 60; q++) { int k = rnd(r) % NRELIC; if (k == R_PURSE || k == R_RING || k == R_SPYGLASS || (*rel >> k & 1)) continue; *rel |= 1ull << k; return; } }
static void heal(Unit *c, int n) { for (int i = 0; i < CREW; i++) { c[i].hp = (int8_t)(c[i].hp + n); if (c[i].hp > c[i].max) c[i].hp = c[i].max; if (c[i].hp < 1) c[i].hp = 1; } }
/* the real chart, taking a way at random. The hull holds one loss, the Land none */
static int journey(uint32_t seed, int skill, int tide, const int *pick, Tally *t) {
    uint32_t r = seed * 2654435761u | 1; Unit crew[CREW]; for (int i = 0; i < CREW; i++) crew_init(&crew[i], pick[i]); int herd = 0, hull = 2, pearls = 0; uint64_t rel = force >= 0 ? 1ull << force : 0;
    for (int act = 0; act < ACTS; act++) { Chart c; chart_make(seed * 31 + 7, act, &c); int lane = rnd(&r) % 3;
        for (int col = 0; col < COLS; col++) { if (col) { int o[3], n = 0; for (int l = 0; l < 3; l++) if (c.kind[col][l] && (c.edge[col - 1][lane] >> l & 1)) o[n++] = l; if (!n) o[n++] = 1; lane = o[rnd(&r) % n]; }
            int k = c.kind[col][lane], fight = k == N_GIANT || k == N_ELITE || k == N_BOSS || k == N_LAND || k == N_AMBUSH;
            if (!fight) { if (k == N_CHEST) relic(&r, &rel); else if (k == N_VILLAGE) { heal(crew, 2); while (pearls >= 6) pearls -= 6, gift(&r, crew); if (hull < 2 && rnd(&r) % 2) hull++; } else { int q = rnd(&r) % 4; if (q < 2) heal(crew, 1 + q); else if (q == 2) gift(&r, crew); else pearls += 5; } continue; }
            Setup b; memset(&b, 0, sizeof b); stop_setup(&c, act, col, lane, &b); b.tide = (uint8_t)tide; b.herd = (uint8_t)herd; b.rel = rel; State s; battle_make(&s, &b, crew, rnd(&r)); int n = 0, before = crew[0].hp + crew[1].hp + crew[2].hp;
            while (!s.over) { turn(&s, skill, &r, t); if (!s.over) { round_foes(&s); round_giant(&s); round_next(&s); } if (++n > 30) break; }
            int w = s.over == 1, g = b.goal; t->rounds += n; t->battles++; t->bn[act][col]++; t->bw[act][col] += w; t->gn[g]++; t->gw[g] += w; t->gr[g] += n; t->hurt[g] += before - s.u[0].hp - s.u[1].hp - s.u[2].hp; if (b.elite) t->en++, t->ew += w; if (b.boss) t->kn[b.boss]++, t->kw[b.boss] += w; t->sunk += s.sunk;
            t->rel = rel; for (int i = 0; i < CREW; i++) t->up[i] = crew[i].up; if (k == N_LAND && w) return 1; if (!w) { if (s.over == -2) t->wiped++; else t->under++; if (k == N_LAND || --hull < 1) return 0; } else { if (b.giant < 5) herd |= 1 << b.giant; pearls += 3 + s.loot + (HAS(&s, R_PURSE) ? 3 : 0); if (k == N_BOSS || k == N_ELITE) relic(&r, &rel); gift(&r, crew); }
            for (int i = 0; i < CREW; i++) crew[i].hp = s.u[i].hp; heal(crew, (k == N_BOSS ? 3 : 1) + HAS(&s, R_FISH)); } }
    return 0;
}
int main(int ac, char **av) {      /* sim <journeys> <tide> [skill 0..2, or -1 for all] [relic from the start, or -1; -2: no relics at all] [seed to begin from] */
    int N = ac > 1 ? atoi(av[1]) : 40, tide = ac > 2 ? atoi(av[2]) : 0, only = ac > 3 ? atoi(av[3]) : -1, from = ac > 5 ? atoi(av[5]) : 0; force = ac > 4 ? atoi(av[4]) : -1; if (force == -2) norel = 1; int brief = force >= 0; if (only == CAREFUL && brief) BEAM = 5;
    for (int sk = 0; sk < 3; sk++) { if (only >= 0 && sk != only) continue; Tally t; memset(&t, 0, sizeof t); int w = 0, cn[NKIND] = { 0 }, cw[NKIND] = { 0 }, rn[NRELIC] = { 0 }, rw[NRELIC] = { 0 }, un[NKIND][NGIFT] = { { 0 } }, uw[NKIND][NGIFT] = { { 0 } };
#pragma omp parallel for schedule(dynamic) reduction(+ : w)
        for (int i = from; i < from + N; i++) { Tally q; memset(&q, 0, sizeof q); int pick[3]; uint32_t r = (uint32_t)i * 7919 + 13; do for (int k = 0; k < 3; k++) pick[k] = 1 + rnd(&r) % NCREW; while (pick[0] == pick[1] || pick[1] == pick[2] || pick[0] == pick[2]); int res = journey((uint32_t)i + 1, sk, tide, pick, &q); w += res;
#pragma omp critical
            { int *A = (int *)&t, *B = (int *)&q; for (size_t k = 0; k < offsetof(Tally, rel) / sizeof(int); k++) A[k] += B[k]; for (int k = 0; k < 3; k++) { cn[pick[k]]++; cw[pick[k]] += res; for (int g = 0; g < NGIFT; g++) if (q.up[k] >> g & 1) un[pick[k]][g]++, uw[pick[k]][g] += res; } for (int k = 0; k < NRELIC; k++) if (q.rel >> k & 1) rn[k]++, rw[k] += res; } }
        if (brief) { printf("%-10s %5.1f%%\n", RN[force], 100.0 * w / N); return 0; }
        printf("%s, tide %d: wins %.1f%% of %d journeys. %.1f battles each, %.1f rounds a battle. went under %d, crew lost %d, %.1f thrown in the sea a battle\n  won by stop:", S[sk], tide, 100.0 * w / N, N, (double)t.battles / N, (double)t.rounds / t.battles, t.under, t.wiped, (double)t.sunk / t.battles); for (int a = 0; a < ACTS; a++) { printf("  act %d", a + 1); for (int c = 0; c < COLS; c++) printf(" %d/%d", t.bw[a][c], t.bn[a][c]); }
        printf("\n  goals:"); for (int g = 0; g < NGOAL; g++) if (t.gn[g]) printf("  %s %.0f%% (%d, %.1f rounds, hearts lost %.1f)", GN[g], 100.0 * t.gw[g] / t.gn[g], t.gn[g], (double)t.gr[g] / t.gn[g], (double)t.hurt[g] / t.gn[g]); printf("\n  elites %.0f%% (%d)", t.en ? 100.0 * t.ew / t.en : 0, t.en); for (int b = 0; b < 5; b++) { int k = K_HOOKMASTER + b; if (t.kn[k]) printf("  %s %.0f%% (%d)", BN[b], 100.0 * t.kw[k] / t.kn[k], t.kn[k]); }
        printf("\n  with:"); for (int k = 1; k <= NCREW; k++) if (cn[k]) printf("  %s %.0f%%, second %.0f%%", KN[k], 100.0 * cw[k] / cn[k], t.act[k] ? 100.0 * t.used[k] / t.act[k] : 0); printf("\n  paths (1a 1b 2a 2b):"); for (int k = 1; k <= NCREW; k++) { static const int P[4] = { 2, 3, 5, 6 }; printf("  %s", KN[k]); for (int q = 0; q < 4; q++) printf(" %.0f", un[k][P[q]] ? 100.0 * uw[k][P[q]] / un[k][P[q]] : -1); }
        printf("\n  relics held:"); for (int k = 0; k < NRELIC; k++) if (rn[k]) printf(" %s %.0f", RN[k], 100.0 * rw[k] / rn[k]); printf("\n"); fflush(stdout); }
    return 0;
}
