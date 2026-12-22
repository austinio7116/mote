/* Sepia — the rules. See rules.h. */
#include "rules.h"
#ifdef DESIGN
unsigned g_without;
#define WO(x) (g_without & (x))
#else
#define WO(x) 0
#endif
int rules_next(int c, int d) {
    int x = c % GW, y = c / GW;
    switch (d) { case D_UP: return y ? c - GW : -1; case D_DOWN: return y < GH - 1 ? c + GW : -1; case D_LEFT: return x ? c - 1 : -1; default: return x < GW - 1 ? c + 1 : -1; }
}
void rules_start(const Level *l, State *s) {
    memset(s, 0, sizeof *s); s->pos = l->start; s->skin = l->skin;
    for (int i = 0; i < MAXC; i++) { s->cpos[i] = i < l->nc ? l->cpos[i] : NOWHERE; s->cdir[i] = i < l->nc ? l->cdir[i] : 0; }
    for (int i = 0; i < MAXB; i++) s->b[i] = i < l->nb ? l->bpos[i] : NOWHERE;
}
int rules_ter(const Level *l, const State *s, int c) {
    int t = l->ter[c];
    if (t == T_CORAL && (s->eaten[c >> 3] >> (c & 7) & 1)) return T_SAND;
    if (t == T_TRENCH) for (int i = 0; i < l->nb; i++) if (s->b[i] == (c | 0x80)) return T_SLATE;
    return t;
}
int rules_creature(const Level *l, const State *s, int c) { for (int i = 0; i < l->nc; i++) if (s->cpos[i] == c) return i; return -1; }
int rules_stone(const Level *l, const State *s, int c) { for (int i = 0; i < l->nb; i++) if (s->b[i] == c) return i; return -1; }
/* does anything stop a look at this cell */
static int opaque(const Level *l, const State *s, int c) {
    int t = l->ter[c]; if (t == T_WALL || t == T_DEN) return 1;
    if (rules_stone(l, s, c) >= 0) return !WO(WO_STONESHADE); if (rules_creature(l, s, c) >= 0) return !WO(WO_FISHSHADE); return 0;
}
int rules_seer(const Level *l, const State *s, int c) {
    for (int d = 0; d < 4; d++) for (int q = rules_next(c, d); q >= 0; q = rules_next(q, d)) {       /* outwards from the cell: the first creature that way, if it looks back */
        int i = rules_creature(l, s, q); if (i >= 0 && l->kind[i] != C_PARROT && s->cdir[i] == (d ^ 2)) return i; if (opaque(l, s, q)) break; }
    return -1;
}
static int seen(const Level *l, const State *s, Did *did) {
    if (rules_ter(l, s, s->pos) == s->skin) return 0; int i = rules_seer(l, s, s->pos); if (i < 0) return 0; did->seer = (uint8_t)i; return 1;
}
void rules_fish(const Level *l, State *s, unsigned held, int body, Did *did) {
    for (int i = 0; i < l->nc; i++) { if (held >> i & 1) continue; int k = l->kind[i];
        if (k == C_TURNER) { s->cdir[i] = (s->cdir[i] + 1) & 3; continue; } if (k == C_EEL) continue;
        int n = rules_next(s->cpos[i], s->cdir[i]); int t = n < 0 ? T_WALL : l->ter[n], me = n >= 0 && n == s->pos && body;
        if (me && WO(WO_BODY)) { did->seer = (uint8_t)i; did->ev |= 0x8000; return; }
        if (t == T_WALL || t == T_DEN || me || rules_creature(l, s, n) >= 0 || (rules_stone(l, s, n) >= 0 && !WO(WO_STONESTOP))) { s->cdir[i] ^= 2; if (me) did->ev |= E_BLOCKED; continue; }      /* fish swim over trenches */
        s->cpos[i] = (uint8_t)n; if (k == C_PARROT && !WO(WO_EAT) && l->ter[n] == T_CORAL && !(s->eaten[n >> 3] >> (n & 7) & 1)) { s->eaten[n >> 3] |= (uint8_t)(1 << (n & 7)); did->ev |= E_EAT; } }
}
int rules_step(const Level *l, State *s, int a, Did *did) {
    unsigned held = 0; did->ev = 0; did->seer = NOWHERE;
    if (a < 4) {
        int n = rules_next(s->pos, a); if (n < 0) return R_NO; int t = rules_ter(l, s, n); if (t == T_WALL || t == T_TRENCH || rules_creature(l, s, n) >= 0) return R_NO;
        int b = rules_stone(l, s, n); if (b >= 0) { if (WO(WO_PUSH)) return R_NO; int m = rules_next(n, a); if (m < 0) return R_NO; int u = rules_ter(l, s, m); if (u == T_WALL || u == T_DEN || rules_creature(l, s, m) >= 0 || rules_stone(l, s, m) >= 0) return R_NO;
            did->ev |= E_PUSH; if (u == T_TRENCH) { if (WO(WO_FILL)) return R_NO; s->b[b] = (uint8_t)(m | 0x80); did->ev |= E_FILL; } else s->b[b] = (uint8_t)m; }
        s->pos = (uint8_t)n; if (t == T_DEN) return R_WIN; if (n == l->pearl && !s->pearl) { s->pearl = 1; did->ev |= E_PEARL; }
    } else if (a == A_SKIN) { int t = rules_ter(l, s, s->pos); if (t == s->skin) { if (WO(WO_WAIT)) return R_NO; } else { s->skin = (uint8_t)t; did->ev |= E_SKIN; }
    } else { if (l->noflash || WO(WO_FLASH)) return R_NO; did->ev |= E_FLASH;
        for (int d = 0; d < 4; d++) for (int q = rules_next(s->pos, d); q >= 0; q = rules_next(q, d)) { int i = rules_creature(l, s, q);
            if (i >= 0) { if (WO(WO_FLASHFISH) && l->kind[i] != C_EEL) break; if (WO(WO_FLASHEEL) && l->kind[i] == C_EEL) break; if (s->cdir[i] != (d ^ 2)) did->ev |= E_TURNED; s->cdir[i] = (uint8_t)(d ^ 2); held |= 1u << i; break; } if (opaque(l, s, q)) break; } }
    if (seen(l, s, did)) return R_SEEN;
    rules_fish(l, s, held, 1, did); if (did->ev & 0x8000) return R_SEEN;
    return seen(l, s, did) ? R_SEEN : R_OK;
}
