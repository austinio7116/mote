/* test players for the rules: whole journeys down the river, thousands of times.
   gcc -DDESIGN -O3 -march=native -fopenmp -w -o /tmp/sim games/hanabi/design/sim.c games/hanabi/src/rules.c -lm ; /tmp/sim [runs] */
#include "../src/rules.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define FIGHTS (ROWS * LEVELS)
#define NONE 9
#define TORACK 8
#define POW (3 + ((s->lasting & L_STORE) != 0))
enum { P_RANDOM, P_GREEDY, P_CAREFUL };
typedef struct { int player, style, off; } Who;      /* style: which cards it drafts (0 = the best looking, by the table), off: a rule it does without */
typedef struct { int duels, greats, size, won, fights, rounds, close, deck[NCARD], played[NCARD], maxlost, shells, top, saved, waited, lostall; double lostper; int by, level[LEVELS]; } Run;
static long g_seen[NFOE], g_lost[NFOE];
static double g_val[NCARD]; static int g_hp = 60;
typedef struct { int8_t card, bonus, from, up; } Item;
#define ID(x) ((x) & (UPG - 1))
#define COST(i) up_cost(it[i].card | (it[i].up ? UPG : 0))
#define LIGHT(q) ((q).bonus + ((q).up ? up_value((q).card) : 0))
static int g_look = 9; static double g_wait = .9; static int g_norack, g_head, g_mode;      /* begin with some extra cards, of any style or of one: does a build pay? */
static double worth(const Show *s, const Item *it, const int *at, int n, int powder, int pl, int hp, int *lost, int *dealt) {
    Show t = *s; int spent = 0, racked = 0; double v = 0; for (int b = 0; b < BEATS; b++) t.sky[b].card = -1;
    for (int i = 0; i < n; i++) { const Card *c = &CARDS[it[i].card]; if (at[i] == NONE) { continue; } if (!it[i].from) spent += COST(i);
        if (c->kind == K_LASTING) { if (at[i] != 0) return -1e9; if (t.lasting & LBIT(c)) return -1e9; t.lasting |= LBIT(c); v += 3 + s->foe_hp * .10; continue; }
        if (at[i] == TORACK) { if (++racked > RACK + (int)CH(s->charms, M_SHELF) || g_norack) return -1e9; double w = (c->bright + it[i].bonus) * c->hang * .8 + (1.2 * g_wait * rack_gain(it[i].card, c->bright + it[i].bonus, t.lasting) * ((t.lasting & L_HOARD) ? 2 : 1)); v += w; t.wait += rack_guard(it[i].card); continue; }
        if (t.sky[at[i]].card >= 0) return -1e9; t.sky[at[i]].card = it[i].card; t.sky[at[i]].bonus = LIGHT(it[i]); t.sky[at[i]].rack = it[i].bonus; }
    if (spent > powder) return -1e9; t.spare = powder - spent; Result r; show_run(&t, &r); *lost = r.lost; *dealt = r.dealt;
    if (r.killbeat >= 0) return 1000 - 3 * r.lost + r.heal; if (pl == P_GREEDY) return r.dealt + v * .01;
    double left = 0; for (int b = 0; b < BEATS; b++) left += .8 * r.over[b] + ((t.lasting & (L_OWL | L_SOOT | L_FAN)) ? 1.2 : -.5) * r.haze[b]; if (t.lasting & L_FUSE) left += r.link; if (t.lasting & L_PAINT) left += 2. * (r.paint[0] + r.paint[1] + r.paint[2]);
    double danger = r.lost >= hp ? 500 : 0, w = 1.15 + 12.0 / (hp + 6); return r.dealt - w * r.lost + .9 * r.heal + 2 * r.draw + 4 * r.powder + 4 * r.stolen + v - danger + left;
}
static __thread int g_tries = 14;
/* one duel; returns what is left of the spirit */
static int duel(const int *deck, int nd, unsigned charms, int kind, int f, int *php, int *pc, int player, Run *R, uint32_t *g, int *full) {
        int fh = foe_hp(kind, f), draw[DECKMAX], nw = nd, disc[DECKMAX * 2], ns = 0, extra = 0; memcpy(draw, deck, sizeof(int) * nd); Item rack[RACK + 1]; int nr = 0; unsigned lasting = 0; Result last; memset(&last, 0, sizeof last); if (CH(charms, M_STARMAP)) fh = fh * 9 / 10; int was = (*php), carry = 0, more = 0, set_at = 0, fullhp = fh;
        for (int round = 0; fh > 0 && (*php) > 0 && round < 25; round++) {
            Show s; memset(&s, 0, sizeof s); s.lasting = lasting; s.charms = charms; s.foe_hp = fh; s.round = round; s.kind = kind; s.grow = (lasting & L_MOUNT) ? 2 * (round - set_at) : 0; show_next(&s, &last); int powder = POWDER + ((lasting & L_STORE) != 0) + (CH(charms, M_CRANE) && !round) + (CH(charms, M_MATCHBOX) ? carry : 0) + more; foe_plan(kind, f, round, round ? &last : 0, g, fh, fullhp, s.foe);
            if (FOES[kind].soak && round % 3 == 2) for (int i = 0; i < nr; i++) rack[i].bonus /= 2;
            Item it[HANDMAX + RACK + 1]; int n = 0; for (int i = 0; i < nr; i++) { it[n] = rack[i]; it[n++].from = 1; }
            if (CH(charms, M_WHISTLE) && !round) extra += 2; if (lasting & L_HANDS) extra += 2; for (int i = 0; i < DRAW + extra - FOES[kind].fewer && n < HANDMAX + RACK + 1; i++) { if (!nw) { memcpy(draw, disc, sizeof(int) * ns); nw = ns; ns = 0; if (!nw) break; } int k = rnd(g) % nw; it[n++] = (Item){ ID(draw[k]), 0, 0, (draw[k] & UPG) != 0 }; draw[k] = draw[--nw]; }
            int best[HANDMAX + RACK + 1], lo, de, blo = 0, bde = 0; double bv = -1e9; for (int i = 0; i < n; i++) best[i] = it[i].from ? TORACK : NONE;
            struct { double v; int l, d; } tops[24]; int nt = 0; int tries = player == P_RANDOM ? 1 : g_tries;
            if (player == P_RANDOM) { int sp = 0, used = 0, rk = nr; for (int i = 0; i < n; i++) { const Card *c = &CARDS[it[i].card]; if (!it[i].from && sp + COST(i) > powder) continue; int b = c->kind == K_LASTING ? 0 : rnd(g) % BEATS; if (c->kind == K_LASTING) { if (lasting & LBIT(c)) continue; int dup = 0; for (int j = 0; j < i; j++) dup |= best[j] == 0 && it[j].card == it[i].card; if (dup) continue; } else { if (used >> b & 1) continue; used |= 1 << b; } best[i] = b; if (!it[i].from) sp += COST(i); } worth(&s, it, best, n, powder, P_CAREFUL, (*php), &blo, &bde); }
            else for (int t = 0; t < tries; t++) {
                int at[HANDMAX + RACK + 1]; for (int i = 0; i < n; i++) at[i] = it[i].from ? TORACK : NONE; double v = worth(&s, it, at, n, powder, player, (*php), &lo, &de); int cl = lo, cd = de;
                if (t) for (int k = 0; k < 3; k++) { int i = rnd(g) % n, o = at[i]; at[i] = rnd(g) % 9; double q = worth(&s, it, at, n, powder, player, (*php), &lo, &de); if (q < -1e8) at[i] = o; else v = q, cl = lo, cd = de; }
                for (int go = 1, pass = 0; go && pass < 8; pass++) { go = 0; for (int i = 0; i < n; i++) { int o = at[i], bo = o; for (int q = 0; q <= NONE; q++) { if (q == o || (q == NONE && it[i].from)) continue; at[i] = q; double z = worth(&s, it, at, n, powder, player, (*php), &lo, &de); if (z > v + 1e-6) v = z, bo = q, cl = lo, cd = de, go = 1; } at[i] = bo; }
                    for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) { if (it[i].from != it[j].from && (at[i] == NONE || at[j] == NONE)) continue; int a = at[i]; at[i] = at[j]; at[j] = a; double z = worth(&s, it, at, n, powder, player, (*php), &lo, &de); if (z > v + 1e-6) v = z, cl = lo, cd = de, go = 1; else { at[j] = at[i]; at[i] = a; } } }
                if (nt < 24) tops[nt].v = v, tops[nt].l = cl, tops[nt++].d = cd; if (v > bv) bv = v, memcpy(best, at, sizeof best), blo = cl, bde = cd; }
            int alt = 0; for (int i = 0; i < nt; i++) if (tops[i].v > bv - 2.5 && (abs(tops[i].l - blo) >= 3 || abs(tops[i].d - bde) >= 4)) alt = 1; R->close += alt; R->rounds++;
            for (int b = 0; b < BEATS; b++) s.sky[b].card = -1; Item keep[RACK + 1]; int nk = 0;
            for (int i = 0; i < n; i++) { const Card *c = &CARDS[it[i].card]; if (best[i] != NONE) R->played[it[i].card]++; if (best[i] == NONE) { disc[ns++] = it[i].card | (it[i].up ? UPG : 0); continue; } if (!it[i].from) powder -= COST(i); if (c->kind == K_LASTING) { s.lasting |= LBIT(c); if (c->n == P_MOUNT) set_at = round; continue; } if (best[i] == TORACK) { s.wait += rack_guard(it[i].card); keep[nk] = it[i]; keep[nk].from = 1; nk++; continue; } if (it[i].from) R->saved++, R->waited += it[i].bonus; s.sky[best[i]] = (Shell){ it[i].card, LIGHT(it[i]), it[i].bonus }; disc[ns++] = it[i].card | (it[i].up ? UPG : 0); } carry = powder > 0 ? powder : 0; s.spare = carry;
            Result r; show_run(&s, &r); for (int b = 0; b < BEATS; b++) R->shells += s.sky[b].card >= 0; if (r.dealt > R->top) R->top = r.dealt; lasting = s.lasting; fh = foe_after(kind, fh, fullhp, &r); (*php) -= r.lost; R->lostall += r.lost; if (FOES[kind].purse) for (int b = 0; b < BEATS; b++) if (r.take[b] && (*pc) > 2) (*pc) -= 3; (*php) += r.heal; if ((*php) > g_hp) (*php) = g_hp; extra = r.draw + r.stolen; more = r.powder; last = r;
            nr = nk; for (int i = 0; i < nk; i++) { rack[i] = keep[i]; const Card *c = &CARDS[rack[i].card]; int b = rack[i].bonus + rack_gain(rack[i].card, CARDS[rack[i].card].bright + rack[i].bonus, lasting); rack[i].bonus = b > RACKTOP ? RACKTOP : b; }
        }
        *full = fullhp; return fh;
}
/* how well would this deck do further down? A few quick duels, the same ones for every card it is choosing between */
static double tryout(const int *deck, int nd, unsigned charms, int level, int f, uint32_t seed) {
    double v = 0; int old = g_tries; g_tries = 2; for (int i = 0; i < g_look; i++) { uint32_t g = (seed + i * 7919u) * 2654435761u | 1; rnd(&g); Run R; memset(&R, 0, sizeof R); int hp = 60, c = 0, full, k = i % 3 == 2 ? BOSS0 + rnd(&g) % NBOSS : level * NSMALL + rnd(&g) % NSMALL, d = f + 3 > 17 ? 17 : f + 3, left = duel(deck, nd, charms, k, d, &hp, &c, P_CAREFUL, &R, &g, &full); v += left <= 0 ? .5 + hp / 60. : -.5 * left / full; }
    g_tries = old; return v / g_look;
}
#ifndef HEAL
#define HEAL 5
#endif
static Run play(Who w, uint32_t seed) {
    uint32_t g = seed * 2654435761u | 1; for (int i = 0; i < 5; i++) rnd(&g); Run R; memset(&R, 0, sizeof R);
    int deck[DECKMAX] = { C_PEONY, C_PEONY, C_PEONY, C_PEONY, C_COMET, C_COMET, C_COMET, C_COMET, C_CROWN, C_MATCH }, nd = 10, hp = g_hp, coins = 30, lane = -1, polish = 0, cut = 40; unsigned charms = 0; for (int k = 0; k < g_head; k++) deck[nd++] = card_roll(&g, 3, 0, g_mode && w.style > 0 ? w.style : 0); River rv;
  for (int level = 0; level < LEVELS && hp > 0; level++) { river_make(seed * 7919u + 13, level, &rv); lane = -1;
    for (int y = 0; y < ROWS; y++) {
        int go[LANES * 2], ng = 0; for (int c = 0; c < LANES; c++) if (rv.kind[y][c] && (y == 0 || y == ROWS - 1 || (lane >= 0 && abs(c - lane) < 2 && (rv.edge[y - 1][lane] & (1 << (c - lane + 1)))))) go[ng++] = c; if (!ng) { R.fights = -999; hp = 0; break; }
        int bc = go[rnd(&g) % ng]; if (w.player != P_RANDOM) { double bq = -1e9; for (int i = 0; i < ng; i++) { int k = rv.kind[y][go[i]]; double q = (rnd(&g) & 255) / 256.0 + (k == N_REST ? (hp < g_hp * .6 ? 2 : .8) : k == N_ELITE ? (hp > g_hp * .7 ? 1 : -2) : k == N_SHOP ? (coins > 90 ? 1.5 : -.3) : k == N_EVENT ? .6 : .5); if (q > bq) bq = q, bc = go[i]; } }
        lane = bc; int node = rv.kind[y][lane], f = depth_of(level, y);
#define GIVECHARM() do { for (int t = 0; t < 40; t++) { int m = rnd(&g) % NCHARM; if (!CH(charms, m)) { charms |= 1u << m; break; } } } while (0)
#define POLISH() do { int bi = -1; double bq = -9; for (int j = 0; j < nd; j++) if (!(deck[j] & UPG)) { double q = CARDS[deck[j]].kind == K_LASTING ? 2 : up_value(deck[j]) + g_val[deck[j]]; if (q > bq) bq = q, bi = j; } if (bi >= 0) deck[bi] |= UPG; } while (0)
#define DROP() do { for (int j = 0; j < nd; j++) if (ID(deck[j]) == C_PEONY || ID(deck[j]) == C_COMET) { deck[j] = deck[--nd]; break; } } while (0)
        if (node == N_CHEST) { GIVECHARM(); R.fights++; continue; } if (node == N_REST) { if (hp < g_hp * .65) { hp += g_hp * 3 / 10 + (CH(charms, M_POT) ? 10 : 0); if (hp > g_hp) hp = g_hp; } else POLISH(); R.fights++; continue; }
        if (node == N_EVENT) { switch (rnd(&g) % 6) { case 0: if (hp > 25) { hp -= 9; GIVECHARM(); } break; case 1: POLISH(); break; case 2: DROP(); break; case 3: hp = hp + 10 > g_hp ? g_hp : hp + 10; break; case 4: coins += 30; break; default: if (nd < 40) deck[nd++] = card_roll(&g, f, 0, 0); } R.fights++; continue; }
        if (node == N_SHOP) { if (coins >= 85) { coins -= 85; GIVECHARM(); } if (coins >= cut) { coins -= cut; cut += 15; DROP(); } if (coins >= 45) { int o[4], bi = 0; double bq = -9; offer_make(&g, f, -1, deck, nd, o, 4); for (int i = 0; i < 4; i++) { int c = o[i]; if (g_val[c] > bq && coins >= "\44\64\120"[RARITY[c]]) bq = g_val[c], bi = c; } deck[nd++] = bi; coins -= "\44\64\120"[RARITY[bi]]; } R.fights++; continue; }
        int kind = rv.foe[y][lane], was = hp, full, fh = duel(deck, nd, charms, kind, f, &hp, &coins, w.player, &R, &g, &full);
        if (hp <= 0 || fh > 0) { hp = 0; R.by = kind; break; } R.fights++; g_seen[kind]++; g_lost[kind] += was - hp; hp += (node == N_BOSS ? g_hp * 2 / 5 : HEAL) + (CH(charms, M_TEA) ? 5 : 0); { int q = 18 + (int)(rnd(&g) % 8) + (node == N_ELITE ? 22 : node == N_BOSS ? 40 : 0); if (CH(charms, M_CAT)) q = q * 3 / 2; coins += q; } if (node == N_ELITE) GIVECHARM(); if (hp > g_hp) hp = g_hp;
        int o[3]; offer_make(&g, f, node == N_BOSS, deck, nd, o, 3); R.duels++; R.greats += node == N_ELITE; int pick = -1; double pv = w.style ? 0 : -.02;
        if (w.style == -2) { uint32_t sd = rnd(&g); double base = tryout(deck, nd, charms, level, f, sd); pv = base + .0; for (int i = 0; i < 3; i++) { deck[nd] = o[i]; double v = tryout(deck, nd + 1, charms, level, f, sd); if (v > pv) pv = v, pick = o[i]; } } else
        for (int i = 0; i < 3; i++) { int c = o[i]; double v; int have = 0; for (int j = 0; j < nd; j++) have += ID(deck[j]) == c; if (CARDS[c].kind == K_LASTING && have) continue;
            if (w.player == P_RANDOM || w.style < 0) v = (rnd(&g) & 255) / 256.0; else if (w.style) v = CARDS[c].style == w.style ? 2 + .3 * RARITY[c] - .4 * (have > 1) : CARDS[c].style == S_BASIC && nd < 24 ? .5 + g_val[c] : nd < 15 ? .1 : -1; else v = g_val[c] - .03 * have; if (v > pv) pv = v, pick = c; }
        if (pick >= 0 && nd < DECKMAX - 2) deck[nd++] = pick;
    }
    R.level[level] = hp > 0; }
    R.won = R.fights == FIGHTS; R.size = nd; for (int i = 0; i < nd; i++) R.deck[ID(deck[i])]++; return R;
}
static double batch(const char *name, Who w, int runs, int out) {
    double won = 0, fi = 0, ro = 0, cl = 0, held = 0, gr = 0, sz = 0, l1 = 0, l2 = 0, sh = 0, tp = 0; static int by[NFOE]; memset(by, 0, sizeof by);
#pragma omp parallel for reduction(+:won,fi,ro,cl,held,gr,sz,l1,l2,sh,tp) schedule(dynamic, 8)
    for (int i = 0; i < runs; i++) { Run r = play(w, i + 1); won += r.won; fi += r.fights; ro += r.rounds; cl += r.close; gr += r.greats; sz += r.size; sh += r.shells; tp += r.top; l1 += r.level[0]; l2 += r.level[1]; if (!r.won) __sync_fetch_and_add(&by[r.by], 1); if (w.style > 0) for (int c = 0; c < NCARD; c++) if (CARDS[c].style == w.style) held += r.deck[c]; }
    if (out) printf("%-22s level 1 %3.0f%%  2 %3.0f%%  wins %5.1f%%  stops made %4.1f  rounds a duel %4.1f  close calls %3.0f%%  elites %.1f  deck %4.1f  of its style %.1f  shells a show %.1f  best show %.0f\n", name, 100 * l1 / runs, 100 * l2 / runs, 100 * won / runs, fi / runs, ro / (fi + runs - won), 100 * cl / ro, gr / runs, sz / runs, held / runs, sh / ro, tp / runs); if (out == 2) for (int k = 0; k < NFOE; k++) printf("  %-14s cost %4.1f  ended %3d%s", FOES[k].name, g_lost[k] / (g_seen[k] + 1e-9), by[k], k % 4 == 3 || k == NFOE - 1 ? "\n" : ""); return won / runs;
}
static void cards(int runs, int out) {      /* runs that draft at random: how much does holding each card move the result? */
    static double in[NCARD], n[NCARD]; memset(in, 0, sizeof in); memset(n, 0, sizeof n); double all = 0;
#pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < runs; i++) { Run r = play((Who){ P_CAREFUL, -1 }, 900000 + i); double v = r.fights / (double)FIGHTS;
#pragma omp critical
        { all += v; for (int c = 0; c < NCARD; c++) if (r.deck[c]) { in[c] += v; n[c]++; } } }
    all /= runs; if (out) printf("each card, against an average deck (%.2f of a run):\n", all);
    /* decks that got further hold more cards, so compare with the average card, not with the average deck */
    double m = 0; for (int c = 5; c < NCARD; c++) m += in[c] / (n[c] + 1e-9); m /= NCARD - 5;
    for (int c = 0; c < NCARD; c++) { g_val[c] = in[c] / (n[c] + 1e-9) - m; if (out) printf("  %-14s %+5.1f%s", CARDS[c].name, 100 * g_val[c], c % 4 == 3 ? "\n" : ""); } if (out) printf("\n");
}
extern int g_off;
int main(int ac, char **av) {
    int runs = ac > 1 ? atoi(av[1]) : 400; if (ac > 2) g_hp = atoi(av[2]); for (int i = 0; i < 4 && ac > 3 + i; i++) g_tune[i] = atoi(av[3 + i]); if (getenv("OFF")) g_off = atoi(getenv("OFF")); if (getenv("NORACK")) g_norack = 1; cards(getenv("ONE") ? (getenv("CAL") ? atoi(getenv("CAL")) : 200) : runs * 2, !getenv("QUIET")); memset(g_seen, 0, sizeof g_seen); memset(g_lost, 0, sizeof g_lost);
    if (getenv("WAIT")) g_wait = atof(getenv("WAIT"));
    if (getenv("ONE")) { int st = atoi(getenv("ONE")); static const char *S[] = { "builder", "random", "best cards", "chain", "willow", "smoke", "finale", "mirror", "colour" }; g_head = getenv("HEAD") ? atoi(getenv("HEAD")) : 5; if (getenv("LOOK")) g_look = atoi(getenv("LOOK")); printf("%-10s", S[st + 2]); for (g_mode = 0; g_mode < (g_head ? 2 : 1); g_mode++) { double won = 0, sv = 0, wt = 0, lo = 0, ro = 0, sh = 0, fi = 0, tp = 0;
#pragma omp parallel for reduction(+:won,sv,wt,lo,ro,sh,fi,tp) schedule(dynamic, 4)
        for (int i = 0; i < runs; i++) { Run r = play((Who){ P_CAREFUL, st }, 5000 + i); won += r.won; sv += r.saved; wt += r.waited; lo += r.lostall; ro += r.rounds; sh += r.shells; fi += r.duels; tp += r.top; }
        printf("  | %s: wins %3.0f%% rounds %.1f lost/round %.1f shells %.1f saved/duel %.2f gain each %4.1f best %3.0f", g_mode ? "OWN" : "ANY", 100 * won / runs, ro / fi, lo / ro, sh / ro, sv / fi, wt / (sv + 1e-9), tp / runs); } printf("\n"); return 0; }
    batch("random play", (Who){ P_RANDOM, 0 }, runs, 1); batch("greedy play", (Who){ P_GREEDY, 0 }, runs, 1); batch("careful, any card", (Who){ P_CAREFUL, -1 }, runs, getenv("FOES") ? 2 : 1); batch("careful, good drafts", (Who){ P_CAREFUL, 0 }, runs, 1);
    static const char *N[] = { "", "careful, chain", "careful, willow", "careful, smoke", "careful, finale", "careful, mirror", "careful, colour" }; for (int s = 1; s < NSTYLE; s++) batch(N[s], (Who){ P_CAREFUL, s }, runs, 1);
    for (g_mode = 0, g_head = 5; g_mode < 2; g_mode++) { printf(g_mode ? "5 extra cards of the style:" : "5 extra cards, any style:  "); for (int s = 1; s < NSTYLE; s++) printf("  %s %2.0f%%", N[s] + 9, 100 * batch("", (Who){ P_CAREFUL, s }, runs, 0)); printf("\n"); } g_head = 0;
    if (getenv("ONLY")) return 0;
    double hold[NCARD] = { 0 }, wins = 0;      /* gate 3: is any card in nearly every winning deck? */
#pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < runs * 2; i++) { Run r = play((Who){ P_CAREFUL, 0 }, 500000 + i); if (r.won)
#pragma omp critical
        { wins++; for (int c = 0; c < NCARD; c++) hold[c] += r.deck[c] > 0; } }
    printf("in winning decks:"); for (int c = 4; c < NCARD; c++) if (hold[c] / (wins + 1e-9) > .45) printf(" %s %.0f%%", CARDS[c].name, 100 * hold[c] / wins); printf("\n"); return 0;
}
