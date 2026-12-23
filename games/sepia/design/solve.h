/* the checker: breadth-first over every position a level can reach, using the game's rules */
#include <stdio.h>
#include <stdlib.h>
#include "../src/rules.h"
#ifndef CAPB
#define CAPB 20
#endif
#define CAP (1 << CAPB)
typedef struct { State s; int par; uint8_t act; uint16_t dep, ev; } Node;
typedef struct { int len[2], first[2], pace[2]; char path[2][256]; int states, over; int copies[2], flashes[2], waits[2], turned[2], blocked[2], pushes[2], eats[2], fills[2], revisit[2], dyes[2], inks[2], drifts[2], mimics[2]; long seen; uint8_t been[NC], swum[NC]; } Result;
static __thread Node *N; static __thread int *H;
static unsigned hs(const State *s) { uint64_t w[6], h = 1469598103934665603ull; _Static_assert(sizeof(State) == 48, "state"); memcpy(w, s, 48); for (int i = 0; i < 6; i++) { h ^= w[i]; h *= 0x9E3779B97F4A7C15ull; h ^= h >> 31; } return (unsigned)h & (2 * CAP - 1); }
static const char ACT[] = "urdlAB";
/* limit: give up past so many positions. returns with len -1 where there is no way */
static void solve(const Level *l, Result *r, int limit) {
    if (!N) { N = malloc(sizeof(Node) * CAP); H = malloc(sizeof(int) * 2 * CAP); memset(H, 0xFF, sizeof(int) * 2 * CAP); }
    memset(r, 0, sizeof *r); r->len[0] = r->len[1] = -1; int n = 0, win[2] = { -1, -1 }, wa[2] = { 0 }; Did d; if (limit > CAP - 8) limit = CAP - 8;
    rules_start(l, &N[0].s); N[0].par = -1; N[0].dep = 0; N[0].ev = 0; H[hs(&N[0].s)] = 0; n = 1;
    if (rules_ter(l, &N[0].s, N[0].s.pos) != N[0].s.skin && rules_seer(l, &N[0].s, N[0].s.pos) >= 0) n = 0;
    for (int i = 0; i < n; i++) { if (win[0] >= 0 && win[1] >= 0) break; if (n > limit) { r->over = 1; break; }
        for (int z = 0; z < A_N; z++) { static const uint8_t OR[A_N] = { A_SKIN, A_UP, A_RIGHT, A_DOWN, A_LEFT, A_FLASH }; int a = OR[z]; State s = N[i].s; int q = rules_step(l, &s, a, &d); if (q == R_SEEN) r->seen++; if (q == R_NO || q == R_SEEN) continue;
            if (q == R_WIN) { int p = s.pearl; if (win[p] < 0) { win[p] = i; wa[p] = a; } continue; }
            unsigned h = hs(&s); while (H[h] >= 0 && memcmp(&N[H[h]].s, &s, sizeof s)) h = (h + 1) & (2 * CAP - 1); if (H[h] >= 0) continue; H[h] = n; N[n].s = s; N[n].par = i; N[n].act = (uint8_t)a; N[n].dep = N[i].dep + 1; N[n].ev = d.ev; n++; } }
    r->states = n; for (int i = 0; i < n; i++) { r->been[N[i].s.pos] = 1; for (int k = 0; k < l->nc; k++) r->swum[N[i].s.cpos[k]] = 1; for (int k = 0; k < l->nb; k++) r->swum[N[i].s.b[k] & 0x7F] = 1; }
    for (int p = 0; p < 2; p++) if (win[p] >= 0) { int L = N[win[p]].dep + 1; r->len[p] = L; if (L > 250) { r->len[p] = -1; continue; } r->path[p][L] = 0; r->path[p][L - 1] = ACT[wa[p]]; uint8_t vis[NC] = { 0 };
        r->first[p] = win[p]; 
        for (int i = win[p], k = L - 2; N[i].par >= 0; i = N[i].par, k--) { r->path[p][k] = ACT[N[i].act]; int e = N[i].ev; r->copies[p] += !!(e & E_SKIN); r->flashes[p] += !!(e & E_FLASH); r->turned[p] += !!(e & E_TURNED); r->waits[p] += N[i].act == A_SKIN && !(e & E_SKIN); r->blocked[p] += !!(e & E_BLOCKED); r->pushes[p] += !!(e & E_PUSH); r->eats[p] += !!(e & E_EAT); r->fills[p] += !!(e & E_FILL); r->dyes[p] += !!(e & E_DYE); r->inks[p] += !!(e & E_INK); r->drifts[p] += !!(e & (E_DRIFT | E_CARRY)); r->mimics[p] += !!(e & E_MIMIC); if (N[i].act < 4) { if (vis[N[i].s.pos]) r->revisit[p]++; vis[N[i].s.pos] = 1; } } for (int k = 1; k < L; k++) { const char *u = "urdl", *x = strchr(u, r->path[p][k]), *y = strchr(u, r->path[p][k - 1]); if (x && y && ((x - u) ^ 2) == (y - u)) r->pace[p]++; } }
    for (int i = 0; i < n; i++) { unsigned h = hs(&N[i].s); while (H[h] >= 0) { H[h] = -1; h = (h + 1) & (2 * CAP - 1); } }
}
/* ---- the text form: ground and things side by side */
static const char TC[] = ".wcr#~D_^>v<bB";
static void show(FILE *f, const Level *l) {
    for (int y = 0; y < GH; y++) { for (int x = 0; x < GW; x++) fputc(TC[l->ter[y * GW + x]], f); fputs("  ", f);
        for (int x = 0; x < GW; x++) { int c = y * GW + x; char k = ' '; if (l->ter[c] == T_WALL) k = '#'; if (l->ter[c] == T_DEN) k = 'D'; if (c == l->pearl) k = '*'; if (c == l->start) k = '@'; for (int i = 0; i < l->nc; i++) if (l->cpos[i] == c) k = l->kind[i] == C_MIMIC ? 'm' : (l->kind[i] == C_EEL ? "^>v<" : l->kind[i] == C_PIKE ? "urdl" : l->kind[i] == C_PARROT ? "NESW" : "nesw")[l->cdir[i]]; for (int i = 0; i < l->nb; i++) if (l->bpos[i] == c) k = "o/`"[l->bkind[i]]; for (int i = 0; i < l->ni; i++) if (l->ipos[i] == c) k = 'i'; fputc(k == ' ' ? '-' : k, f); } fputc('\n', f); }
}
static int isrow(const char *ln) { return strlen(ln) == 20 && ln[9] == ' ' && ln[10] == ' '; }
static int parse(Level *l, char rows[GH][64], char skin) { char m[GH * 20 + 1]; for (int y = 0; y < GH; y++) memcpy(m + y * 20, rows[y], 20); m[GH * 20] = 0; const char *q = strchr(TC, skin); int k = q && skin ? (int)(q - TC) : SKIN_NONE; return rules_parse(l, m, k > 3 ? SKIN_NONE : k); }
/* the level with one thing taken out: 0 a creature, 1 a stone or shell, 2 an ink sac */
static Level drop(const Level *l, int what, int i) { Level m = *l; if (what == 0) { m.nc--; for (int k = i; k < m.nc; k++) { m.kind[k] = m.kind[k + 1]; m.cpos[k] = m.cpos[k + 1]; m.cdir[k] = m.cdir[k + 1]; } } else if (what == 1) { m.nb--; for (int k = i; k < m.nb; k++) { m.bpos[k] = m.bpos[k + 1]; m.bkind[k] = m.bkind[k + 1]; } } else { m.ni--; for (int k = i; k < m.ni; k++) m.ipos[k] = m.ipos[k + 1]; } return m; }
/* ---- the thinking in a level. Swimming about is free; a deed is anything that changes what is possible:
   a new coat, a creature turned by a flash, a push, a patch dyed, a sac burst, coral eaten in your way, a wait. This finds the way home with the fewest deeds. */
#define E_DEED (E_SKIN | E_TURNED | E_PUSH | E_DYE | E_INK)
typedef struct { int deeds, steps, coats, turns, pushes, dyes, inks, waits, timed, kinds, tried, over, states, real; char path[256]; } Logic;      /* real: deeds, with one long push counted once */
static int deed(int a, int ev) { return !!(ev & E_DEED) || (a == A_FLASH) || (a == A_SKIN && !(ev & E_SKIN)); }
static uint64_t situation(const Level *l, const State *s) { uint64_t h = s->skin * 31 + s->pearl; for (int i = 0; i < l->nb; i++) h = h * 1000003 + s->b[i]; for (int i = 0; i < l->nc; i++) if (l->kind[i] == C_EEL) h = h * 1000003 + s->cdir[i]; for (int i = 0; i < l->np; i++) h = h * 1000003 + s->dye[i]; for (int i = 0; i < l->ni; i++) h = h * 1000003 + !!s->ink[i]; return h * 0x9E3779B97F4A7C15ull; }
static void logic(const Level *l, Logic *g, int pearl, int limit) {
    enum { MD = 60 }; static __thread int *co, *qs[2]; if (!N) { N = malloc(sizeof(Node) * CAP); H = malloc(sizeof(int) * 2 * CAP); memset(H, 0xFF, sizeof(int) * 2 * CAP); } if (!co) { co = malloc(sizeof(int) * CAP); qs[0] = malloc(sizeof(int) * CAP * 2); qs[1] = malloc(sizeof(int) * CAP * 7); }
    memset(g, 0, sizeof *g); g->deeds = -1; if (limit > CAP - 8) limit = CAP - 8; Did d; int n = 1, win = -1, wa = 0; rules_start(l, &N[0].s); N[0].par = -1; N[0].dep = N[0].ev = 0; H[hs(&N[0].s)] = 0; co[0] = 0; uint8_t *fin = calloc(CAP, 1);
    int nc = 1; qs[0][0] = 0; for (int c = 0; c < MD && nc && win < 0; c++) { int nn = 0;      /* all that can be reached with c deeds, breadth first, then c + 1 */
        for (int i = 0; i < nc && win < 0; i++) { int p = qs[0][i]; if (co[p] != c || fin[p]) continue; fin[p] = 1;
            for (int a = 0; a < A_N; a++) { State s = N[p].s; int q = rules_step(l, &s, a, &d); if (q == R_NO || q == R_SEEN) continue; int k = c + deed(a, d.ev); if (q == R_WIN) { if (pearl && !s.pearl) continue; win = p; wa = a; break; }
                unsigned h = hs(&s); while (H[h] >= 0 && memcmp(&N[H[h]].s, &s, sizeof s)) h = (h + 1) & (2 * CAP - 1); int t = H[h]; if (t < 0) { if (n >= limit) { g->over = 1; continue; } t = H[h] = n++; N[t].s = s; co[t] = 1 << 20; } if (co[t] <= k) continue; co[t] = k; N[t].par = p; N[t].act = a; N[t].ev = d.ev; N[t].dep = N[p].dep + 1;
                if (k == c) { if (nc < CAP * 2 - 1) qs[0][nc++] = t; } else if (nn < CAP * 7 - 1) qs[1][nn++] = t; } }
        if (win >= 0) break; nc = 0; for (int i = 0; i < nn; i++) if (co[qs[1][i]] == c + 1 && nc < CAP * 2 - 1) qs[0][nc++] = qs[1][i]; }
    g->states = n; if (win >= 0) { g->deeds = co[win]; g->steps = N[win].dep + 1; int L = g->steps; if (L < 250) { g->path[L] = 0; g->path[L - 1] = ACT[wa]; }
        for (int i = win, k = L - 2; N[i].par >= 0; i = N[i].par, k--) { int e = N[i].ev, a = N[i].act; if (L < 250) g->path[k] = ACT[a]; g->coats += !!(e & E_SKIN); g->turns += !!(e & E_TURNED); g->pushes += !!(e & E_PUSH); g->dyes += !!(e & E_DYE); g->inks += !!(e & E_INK); g->waits += a == A_SKIN && !(e & E_SKIN);
            State s = N[N[i].par].s; int q = rules_step(l, &s, A_SKIN, &d); if (!(d.ev & E_SKIN)) { if (q == R_OK) q = rules_step(l, &s, a, &d); g->timed += q == R_SEEN; } }      /* a turn later this move would have been seen: it had to be timed */
        { int prev = -1, runs = 0; Did e; State s = N[0].s; if (L < 250) for (int k = 0; k < L; k++) { int a = (int)(strchr(ACT, g->path[k]) - ACT); rules_step(l, &s, a, &e); int pu = e.ev & E_PUSH ? a : -1; runs += pu >= 0 && pu != prev; prev = pu; } g->real = g->deeds - g->pushes + runs; }
        g->kinds = !!g->coats + !!g->turns + !!g->pushes + !!g->dyes + !!g->inks + !!(g->timed + g->waits);
        uint64_t *S = malloc(8 * n); int m = 0; for (int i = 0; i < n; i++) if (co[i] < g->deeds) S[m++] = situation(l, &N[i].s); int cmp(const void *x, const void *y) { uint64_t p = *(uint64_t *)x, q = *(uint64_t *)y; return p < q ? -1 : p > q; } qsort(S, m, 8, cmp); for (int i = 0; i < m; i++) g->tried += !i || S[i] != S[i - 1]; free(S); }
    for (int i = 0; i < n; i++) { unsigned h = hs(&N[i].s); while (H[h] >= 0) { H[h] = -1; h = (h + 1) & (2 * CAP - 1); } } free(fin);
}
