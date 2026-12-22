/* the checker: breadth-first over every position a level can reach, using the game's rules */
#include <stdio.h>
#include <stdlib.h>
#include "../src/rules.h"
#define CAPB 19
#define CAP (1 << CAPB)
typedef struct { State s; int par; uint8_t act; uint16_t dep, ev; } Node;
typedef struct { int len[2], first[2], pace[2]; char path[2][256]; int states, over; int copies[2], flashes[2], waits[2], turned[2], blocked[2], pushes[2], eats[2], fills[2], revisit[2]; long seen; uint8_t been[NC], swum[NC]; } Result;
static __thread Node *N; static __thread int *H;
static unsigned hs(const State *s) { const uint8_t *p = (const uint8_t *)s; uint64_t h = 1469598103934665603ull; for (unsigned i = 0; i < sizeof *s; i++) { h ^= p[i]; h *= 1099511628211ull; } h ^= h >> 29; return (unsigned)h & (2 * CAP - 1); }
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
        for (int i = win[p], k = L - 2; N[i].par >= 0; i = N[i].par, k--) { r->path[p][k] = ACT[N[i].act]; int e = N[i].ev; r->copies[p] += !!(e & E_SKIN); r->flashes[p] += !!(e & E_FLASH); r->turned[p] += !!(e & E_TURNED); r->waits[p] += N[i].act == A_SKIN && !(e & E_SKIN); r->blocked[p] += !!(e & E_BLOCKED); r->pushes[p] += !!(e & E_PUSH); r->eats[p] += !!(e & E_EAT); r->fills[p] += !!(e & E_FILL); if (N[i].act < 4) { if (vis[N[i].s.pos]) r->revisit[p]++; vis[N[i].s.pos] = 1; } } for (int k = 1; k < L; k++) { const char *u = "urdl", *x = strchr(u, r->path[p][k]), *y = strchr(u, r->path[p][k - 1]); if (x && y && ((x - u) ^ 2) == (y - u)) r->pace[p]++; } }
    for (int i = 0; i < n; i++) { unsigned h = hs(&N[i].s); while (H[h] >= 0) { H[h] = -1; h = (h + 1) & (2 * CAP - 1); } }
}
/* ---- the text form: ground and things side by side */
static const char TC[] = ".wcr#~D";
static void show(FILE *f, const Level *l) {
    for (int y = 0; y < GH; y++) { for (int x = 0; x < GW; x++) fputc(TC[l->ter[y * GW + x]], f); fputs("  ", f);
        for (int x = 0; x < GW; x++) { int c = y * GW + x; char k = ' '; if (l->ter[c] == T_WALL) k = '#'; if (l->ter[c] == T_DEN) k = 'D'; if (c == l->pearl) k = '*'; if (c == l->start) k = '@'; for (int i = 0; i < l->nc; i++) if (l->cpos[i] == c) k = (l->kind[i] == C_EEL ? "^>v<" : l->kind[i] == C_PIKE ? "urdl" : l->kind[i] == C_PARROT ? "NESW" : "nesw")[l->cdir[i]]; for (int i = 0; i < l->nb; i++) if (l->bpos[i] == c) k = 'o'; fputc(k == ' ' ? '-' : k, f); } fputc('\n', f); }
}
static int parse(Level *l, char rows[GH][64], char skin) {
    memset(l, 0, sizeof *l); l->pearl = l->start = NOWHERE; const char *q = strchr(TC, skin); l->skin = q && skin ? (uint8_t)(q - TC) : SKIN_NONE; if (l->skin > 3) l->skin = SKIN_NONE;
    for (int y = 0; y < GH; y++) { char *a = rows[y], *b; if (strlen(a) < GW + 2 + GW) return 0; b = a + GW + 2; for (int x = 0; x < GW; x++) { int c = y * GW + x; q = strchr(TC, a[x]); if (!q) return 0; l->ter[c] = (uint8_t)(q - TC); char k = b[x]; const char *z;
            if (k == '@') l->start = (uint8_t)c; else if (k == '*') l->pearl = (uint8_t)c; else if (k == 'D') l->ter[c] = T_DEN; else if (k == 'o') { if (l->nb < MAXB) l->bpos[l->nb++] = (uint8_t)c; }
            else if (k != '-' && k != '#' && (z = strchr("^>v<urdlNESWnesw", k))) { int i = (int)(z - "^>v<urdlNESWnesw"); if (l->nc >= MAXC) return 0; l->kind[l->nc] = (uint8_t)(i / 4); l->cdir[l->nc] = (uint8_t)(i & 3); l->cpos[l->nc++] = (uint8_t)c; } } }
    return l->start != NOWHERE;
}
