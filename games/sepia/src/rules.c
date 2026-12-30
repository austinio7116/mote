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
void rules_patches(Level *l) {
    l->np = l->garden = 0; memset(l->patch, NOWHERE, sizeof l->patch); for (int c = 0; c < NC; c++) { if (l->ter[c] >= T_BUD) l->garden = 1; if (l->ter[c] != T_PALE || l->patch[c] != NOWHERE) continue; uint8_t st[NC]; int n = 0; st[n++] = (uint8_t)c; l->patch[c] = l->np;
        while (n) { int q = st[--n]; for (int d = 0; d < 4; d++) { int m = rules_next(q, d); if (m >= 0 && l->ter[m] == T_PALE && l->patch[m] == NOWHERE) { l->patch[m] = l->np; st[n++] = (uint8_t)m; } } } l->np++; }
}
int rules_parse(Level *l, const char *map, int skin) {
    static const char T[] = ".wcr#~D_^>v<bB", K[] = "^>v<urdlNESWnesw"; memset(l, 0, sizeof *l); memset(l->ter, T_WALL, sizeof l->ter); l->skin = (uint8_t)skin; l->start = l->pearl = NOWHERE; int ok = 1;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { int c = y * GW + x; char a = map[y * 20 + x], b = map[y * 20 + 11 + x]; const char *q = a ? strchr(T, a) : 0; if (!q) { ok = 0; continue; } l->ter[c] = (uint8_t)(q - T);
        if (b == '@') l->start = (uint8_t)c; else if (b == '*') l->pearl = (uint8_t)c; else if (b == 'D') l->ter[c] = T_DEN;
        else if (b == 'o' || b == '/' || b == '`') { if (l->nb < MAXB) { l->bkind[l->nb] = b == 'o' ? B_STONE : b == '/' ? B_RISE : B_FALL; l->bpos[l->nb++] = (uint8_t)c; } else ok = 0; }
        else if (b == 'i') { if (l->ni < MAXI) l->ipos[l->ni++] = (uint8_t)c; else ok = 0; } else if (b == 'm') { if (l->nc < MAXC) { l->kind[l->nc] = C_MIMIC; l->cpos[l->nc++] = (uint8_t)c; } else ok = 0; }
        else if (b && b != '-' && b != '#' && (q = strchr(K, b))) { if (l->nc < MAXC) { l->kind[l->nc] = (uint8_t)((q - K) / 4); l->cdir[l->nc] = (uint8_t)((q - K) & 3); l->cpos[l->nc++] = (uint8_t)c; } else ok = 0; } }
    rules_patches(l); return ok && l->np <= MAXP && l->start != NOWHERE;
}
void rules_start(const Level *l, State *s) {
    memset(s, 0, sizeof *s); s->pos = l->start; s->skin = l->skin;
    for (int i = 0; i < MAXC; i++) { s->cpos[i] = i < l->nc ? l->cpos[i] : NOWHERE; s->cdir[i] = i < l->nc ? l->cdir[i] : 0; }
    for (int i = 0; i < MAXB; i++) s->b[i] = i < l->nb ? l->bpos[i] : NOWHERE;
}
int rules_ter(const Level *l, const State *s, int c) {
    int t = l->ter[c]; if (t < T_CORAL || t == T_SLATE || t == T_WALL) return t;
    if (t == T_CORAL && (s->eaten[c >> 3] >> (c & 7) & 1)) return T_SAND;
    if (t == T_TRENCH) for (int i = 0; i < l->nb; i++) if (s->b[i] == (c | 0x80)) return T_SLATE;
    if (t == T_PALE) { int k = s->dye[l->patch[c]]; return k ? k - 1 : T_PALE; }
    if (t >= T_BUD) return ((t == T_BLOOM) ^ (s->clock >= BREATH)) ? T_CORAL : T_WEED;
    return t;
}
int rules_creature(const Level *l, const State *s, int c) { for (int i = 0; i < l->nc; i++) if (s->cpos[i] == c) return i; return -1; }
int rules_stone(const Level *l, const State *s, int c) { for (int i = 0; i < l->nb; i++) if (s->b[i] == c) return i; return -1; }
int rules_inked(const Level *l, const State *s, int c) { for (int i = 0; i < l->ni; i++) if (s->ink[i] > 1) { int p = l->ipos[i], dx = p % GW - c % GW, dy = p / GW - c / GW; if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) return 1; } return 0; }
/* does anything stop a look at this cell */
int rules_opaque(const Level *l, const State *s, int c) {
    int t = l->ter[c]; if (t == T_WALL || t == T_DEN || rules_inked(l, s, c)) return 1; int b = rules_stone(l, s, c);
    if (b >= 0) return l->bkind[b] && !WO(WO_MIRROR) ? 0 : !WO(WO_STONESHADE); b = rules_creature(l, s, c); if (b >= 0) return l->kind[b] == C_MIMIC ? !WO(WO_MIMICSHADE) : !WO(WO_FISHSHADE); return 0;
}
int rules_look(const Level *l, const State *s, int c, int *d) {
    int q = rules_next(c, *d); if (q < 0) return q; int b = rules_stone(l, s, q); if (b >= 0 && l->bkind[b] && !WO(WO_MIRROR)) *d = l->bkind[b] == B_RISE ? *d ^ 1 : 3 - *d; return q;
}
int rules_seer(const Level *l, const State *s, int c) {
    if (l->ni && rules_inked(l, s, c)) return -1;
#ifdef QUICK      /* the level search only: the same answer sooner where no look can bend. design/same.c compares the two */
    int bent = 0; for (int i = 0; i < l->nb; i++) bent |= l->bkind[i]; if (!bent || WO(WO_MIRROR)) {
        const int cx = c % GW, cy = c / GW; for (int i = 0; i < l->nc; i++) { const int k = l->kind[i]; if (k == C_PARROT || k == C_MIMIC) continue; const int p = s->cpos[i], x = p % GW, y = p / GW, d = s->cdir[i]; int st;
            if (d == D_UP) { if (x != cx || y <= cy) continue; st = -GW; } else if (d == D_DOWN) { if (x != cx || y >= cy) continue; st = GW; } else if (d == D_LEFT) { if (y != cy || x <= cx) continue; st = -1; } else { if (y != cy || x >= cx) continue; st = 1; }
            if (l->ni && rules_inked(l, s, p)) continue; int q = p + st; while (q != c && rules_creature(l, s, q) < 0 && !rules_opaque(l, s, q)) q += st; if (q == c) return i;
            if (WO(WO_FISHSHADE | WO_MIMICSHADE)) goto slow; }
        return -1; } slow:
#endif
    for (int k = 0; k < 4; k++) { int d = k, n = 0; for (int q = rules_look(l, s, c, &d); q >= 0 && n < 99; q = rules_look(l, s, q, &d), n++) {       /* outwards from the cell: the first creature that way, if it looks back */
        if (l->ni && rules_inked(l, s, q)) break; int i = rules_creature(l, s, q); if (i >= 0 && l->kind[i] != C_PARROT && l->kind[i] != C_MIMIC && s->cdir[i] == (d ^ 2)) return i; if (rules_opaque(l, s, q)) break; } }
    return -1;
}
static int seen(const Level *l, const State *s, Did *did) {
    if (rules_ter(l, s, s->pos) == s->skin) return 0; int i = rules_seer(l, s, s->pos); if (i < 0) return 0; did->seer = (uint8_t)i; return 1;
}
void rules_fish(const Level *l, State *s, unsigned held, int body, Did *did) {
    for (int i = 0; i < l->nc; i++) { if (held >> i & 1) continue; int k = l->kind[i];
        if (k == C_TURNER) { s->cdir[i] = (s->cdir[i] + 1) & 3; continue; } if (k == C_EEL || k == C_MIMIC) continue;
        int n = rules_next(s->cpos[i], s->cdir[i]); int t = n < 0 ? T_WALL : l->ter[n], me = n >= 0 && n == s->pos && body;
        if (me && WO(WO_BODY)) { did->seer = (uint8_t)i; did->ev |= 0x8000; return; }
        if (t == T_WALL || t == T_DEN || me || rules_creature(l, s, n) >= 0 || (rules_stone(l, s, n) >= 0 && !WO(WO_STONESTOP))) { s->cdir[i] ^= 2; if (me) did->ev |= E_BLOCKED; continue; }      /* fish swim over trenches */
        s->cpos[i] = (uint8_t)n; if (k == C_PARROT && !WO(WO_EAT) && l->ter[n] == T_CORAL && !(s->eaten[n >> 3] >> (n & 7) & 1)) { s->eaten[n >> 3] |= (uint8_t)(1 << (n & 7)); did->ev |= E_EAT; } }
}
static void burst(const Level *l, State *s, int c, Did *did) { if (WO(WO_INK)) return; for (int i = 0; i < l->ni; i++) if (l->ipos[i] == c && !s->ink[i]) { s->ink[i] = INK_NEW; did->ev |= E_INK; } }
/* you have come to a cell: what it does */
static void arrive(const Level *l, State *s, Did *did) {
    int n = s->pos; if (n == l->pearl && !s->pearl) { s->pearl = 1; did->ev |= E_PEARL; } burst(l, s, n, did);
    if (l->ter[n] == T_PALE && !WO(WO_PALE) && s->skin < 4 && !s->dye[l->patch[n]]) { s->dye[l->patch[n]] = (uint8_t)(s->skin + 1); did->ev |= E_DYE; }
}
int rules_sea(const Level *l, State *s, Did *did) {
    int t = l->ter[s->pos]; did->mid = s->pos;
    if (t >= T_CUR && t < T_BUD && !WO(WO_DRIFT)) { int n = rules_next(s->pos, t - T_CUR), u = n < 0 ? T_WALL : rules_ter(l, s, n); if (u != T_WALL && u != T_TRENCH && rules_creature(l, s, n) < 0 && rules_stone(l, s, n) < 0) { s->pos = (uint8_t)n; did->ev |= E_DRIFT; if (u == T_DEN) return R_WIN; arrive(l, s, did); } }
    if (!WO(WO_CARRY)) for (int i = 0; i < l->nb; i++) { int c = s->b[i]; if (c & 0x80) continue; t = l->ter[c]; if (t < T_CUR || t >= T_BUD) continue; int n = rules_next(c, t - T_CUR), u = n < 0 ? T_WALL : rules_ter(l, s, n); if (u == T_WALL || u == T_DEN || n == s->pos || rules_creature(l, s, n) >= 0 || rules_stone(l, s, n) >= 0) continue;
        did->ev |= E_CARRY; if (u == T_TRENCH && !WO(WO_FILL)) { s->b[i] = (uint8_t)(n | 0x80); did->ev |= E_FILL; } else if (u != T_TRENCH) { s->b[i] = (uint8_t)n; burst(l, s, n, did); } }
    for (int i = 0; i < l->ni; i++) if (s->ink[i] > 1) s->ink[i]--;
    if (l->garden && !WO(WO_BREATH)) { s->clock = (uint8_t)((s->clock + 1) % (2 * BREATH)); if (s->clock % BREATH == 0) did->ev |= E_BREATH; }
    return R_OK;
}
int rules_step(const Level *l, State *s, int a, Did *did) {
    unsigned held = 0; did->ev = 0; did->seer = NOWHERE; did->mid = s->pos;
    if (a < 4) {
        int n = rules_next(s->pos, a); if (n < 0) return R_NO; int t = rules_ter(l, s, n); if (t == T_WALL || t == T_TRENCH) return R_NO;
        if (!WO(WO_MIMIC)) { unsigned todo = 0; for (int i = 0; i < l->nc; i++) if (l->kind[i] == C_MIMIC) todo |= 1u << i;      /* the mimics swim as you do, those in front first */
            while (todo) { int b = -1, bv = -99; for (int i = 0; i < l->nc; i++) if (todo >> i & 1) { int x = s->cpos[i] % GW, y = s->cpos[i] / GW, v = a == D_UP ? -y : a == D_DOWN ? y : a == D_LEFT ? -x : x; if (v > bv) { bv = v; b = i; } } todo &= ~(1u << b);
                int m = rules_next(s->cpos[b], a); if (m < 0) continue; int u = l->ter[m]; if (u == T_WALL || u == T_DEN || rules_creature(l, s, m) >= 0 || (rules_stone(l, s, m) >= 0)) continue; s->cpos[b] = (uint8_t)m; did->ev |= E_MIMIC; } }
        if (rules_creature(l, s, n) >= 0) return R_NO;
        int b = rules_stone(l, s, n); if (b >= 0) { if (WO(WO_PUSH)) return R_NO; int m = rules_next(n, a); if (m < 0) return R_NO; int u = rules_ter(l, s, m); if (u == T_WALL || u == T_DEN || rules_creature(l, s, m) >= 0 || rules_stone(l, s, m) >= 0) return R_NO;
            did->ev |= E_PUSH; if (u == T_TRENCH) { if (WO(WO_FILL)) return R_NO; s->b[b] = (uint8_t)(m | 0x80); did->ev |= E_FILL; } else { s->b[b] = (uint8_t)m; burst(l, s, m, did); } }
        s->pos = (uint8_t)n; if (t == T_DEN) return R_WIN; arrive(l, s, did);
    } else if (a == A_SKIN) { int t = rules_ter(l, s, s->pos); if (t == s->skin || t > T_SLATE) { if (WO(WO_WAIT)) return R_NO; } else { s->skin = (uint8_t)t; did->ev |= E_SKIN; }
    } else { if (l->noflash || WO(WO_FLASH)) return R_NO; did->ev |= E_FLASH;
        if (!l->ni || !rules_inked(l, s, s->pos)) for (int k = 0; k < 4; k++) { int d = k, n = 0; for (int q = rules_look(l, s, s->pos, &d); q >= 0 && n < 99; q = rules_look(l, s, q, &d), n++) { if (l->ni && rules_inked(l, s, q)) break; if (d != k && WO(WO_FLASHBEND)) break; int i = rules_creature(l, s, q);
            if (i >= 0) { if (l->kind[i] == C_MIMIC) break; if (WO(WO_FLASHFISH) && l->kind[i] != C_EEL) break; if (WO(WO_FLASHEEL) && l->kind[i] == C_EEL) break; if (s->cdir[i] != (d ^ 2)) did->ev |= E_TURNED; s->cdir[i] = (uint8_t)(d ^ 2); held |= 1u << i; break; } if (rules_opaque(l, s, q)) break; } } }
    if (seen(l, s, did)) return R_SEEN;
    rules_fish(l, s, held, 1, did); if (did->ev & 0x8000) return R_SEEN;
    if (rules_sea(l, s, did) == R_WIN) return R_WIN;
    return seen(l, s, did) ? R_SEEN : R_OK;
}
