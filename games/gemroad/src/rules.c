/* The Gem Road: the board. Stones fall, threes burst, fours are set in gold, and a set stone does what that stone really does. */
#include "rules.h"
#include <string.h>
#define X(i) ((i) % BW)
#define Y(i) ((i) / BW)
const uint8_t SETS[NSTOP][6] = {
 { AMBER, AMETHYST, EMERALD, SAPPHIRE, RUBY, PEARL }, { GARNET, AMBER, SAPPHIRE, PERIDOT, PEARL, AMETHYST }, { PERIDOT, GARNET, AMBER, AMETHYST, SAPPHIRE, PEARL }, { TURQUOISE, GARNET, AMBER, PERIDOT, AMETHYST, PEARL },
 { LAPIS, AMBER, PERIDOT, GARNET, PEARL, ROSE }, { SAPPHIRE, PERIDOT, GARNET, AMBER, TURQUOISE, ROSE }, { MOONSTONE, SAPPHIRE, AMBER, PERIDOT, GARNET, AMETHYST }, { RUBY, MOONSTONE, LAPIS, PERIDOT, AMBER, AMETHYST },
 { JADE, RUBY, AMBER, MOONSTONE, SAPPHIRE, AMETHYST }, { PEARL, JADE, RUBY, LAPIS, AMBER, AMETHYST }, { TURQUOISE, RUBY, AMBER, PEARL, PERIDOT, AMETHYST }, { ROSE, LAPIS, PERIDOT, AMBER, PEARL, MALACHITE },
 { MALACHITE, RUBY, AMBER, MOONSTONE, LAPIS, ROSE }, { TIGER, TURQUOISE, RUBY, PERIDOT, MOONSTONE, AMETHYST }, { DIAMOND, TIGER, MALACHITE, RUBY, LAPIS, ROSE }, { AQUA, RUBY, AMBER, MALACHITE, AMETHYST, TIGER },
 { TOPAZ, AQUA, GARNET, JADE, AMETHYST, DIAMOND }, { AMETHYST, TOPAZ, AQUA, JADE, RUBY, PEARL }, { EMERALD, AMETHYST, RUBY, TOPAZ, SAPPHIRE, DIAMOND }, { FIREOPAL, EMERALD, SAPPHIRE, AMETHYST, DIAMOND, TIGER }, { LABRADOR, RUBY, PERIDOT, PEARL, AMBER, ROSE } };
static uint32_t rnd(Game *g) { uint32_t x = g->rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return g->rng = x; }
static int pick(Game *g, int n) { return (int)((rnd(g) >> 7) % (uint32_t)n); }
static int in(int x, int y) { return x >= 0 && y >= 0 && x < BW && y < BH; }
static int plain(const Cell *c) { return c->kind >= 1 && c->kind <= 6 && !c->blk && !c->hole; }
static int loose(const Cell *c) { return c->kind && !c->blk && !c->lock && !c->hole; }
static void fx(Game *g, int type, int at, int to, int id, int lvl, int t) { if (g->nfx < NFX) { Fx *f = &g->fx[g->nfx++]; f->type = (uint8_t)type; f->at = (uint8_t)at; f->to = (uint8_t)to; f->id = (uint8_t)id; f->lvl = (uint8_t)lvl; f->t = (uint8_t)(t > 250 ? 250 : t); } }
static void goal(Game *g, int type, int kind, int n) { for (int i = 0; i < 3; i++) if (g->goal[i].type == type && (type != G_STONE || g->goal[i].kind == kind)) { g->goal[i].got += (int16_t)n; if (g->goal[i].got > g->goal[i].need) g->goal[i].got = g->goal[i].need; } }
int rules_won(const Game *g) { for (int i = 0; i < 3; i++) if (g->goal[i].type && g->goal[i].got < g->goal[i].need) return 0; return 1; }
int rules_power(const Game *g, int kind) { return kind >= 1 && kind <= 6 ? g->pow[kind - 1] : P_PLUS; }

/* ------------------------------------------------------------ finding threes */
static int same(const Game *g, int a, int b) { return plain(&g->c[a]) && plain(&g->c[b]) && g->c[a].kind == g->c[b].kind; }
static int run_at(const Game *g, int i) {
    int x = X(i), y = Y(i), n = 1, m = 1; if (!plain(&g->c[i])) return 0;
    for (int k = x - 1; k >= 0 && same(g, i, y * BW + k); k--) n++;
    for (int k = x + 1; k < BW && same(g, i, y * BW + k); k++) n++;
    for (int k = y - 1; k >= 0 && same(g, i, k * BW + x); k--) m++;
    for (int k = y + 1; k < BH && same(g, i, k * BW + x); k++) m++;
    return (n >= 3 ? n : 0) | (m >= 3 ? m : 0) << 4;
}
static int combo(const Cell *a, const Cell *b) { if (a->kind == K_BOULDER || b->kind == K_BOULDER) return 0; return a->kind == K_OPAL || b->kind == K_OPAL || (a->pw && b->pw); }
int rules_can(const Game *g, int a, int b) {
    int d = X(a) - X(b), e = Y(a) - Y(b); if (d * d + e * e != 1 || !loose(&g->c[a]) || !loose(&g->c[b])) return 0;
    if (combo(&g->c[a], &g->c[b])) return 1;
    if (g->c[a].kind == g->c[b].kind) return 0;
    Game *m = (Game *)g; uint8_t k = m->c[a].kind; m->c[a].kind = m->c[b].kind; m->c[b].kind = k; int r = run_at(g, a) || run_at(g, b); k = m->c[a].kind; m->c[a].kind = m->c[b].kind; m->c[b].kind = k; return r;
}
int rules_hint(const Game *g, int *a, int *b) {
    int best = 0; for (int i = 0; i < BN; i++) for (int k = 0; k < 2; k++) {
        if (k ? Y(i) == BH - 1 : X(i) == BW - 1) continue;
        int j = i + (k ? BW : 1); if (!rules_can(g, i, j)) continue;
        int v = 1 + (int)((uint32_t)(i * 7 + g->moves * 5) % 5); if (combo(&g->c[i], &g->c[j])) v += 40;
        Game *m = (Game *)g; uint8_t q = m->c[i].kind; m->c[i].kind = m->c[j].kind; m->c[j].kind = q; int r = run_at(g, i), s = run_at(g, j); q = m->c[i].kind; m->c[i].kind = m->c[j].kind; m->c[j].kind = q;
        v += ((r & 15) + (r >> 4) + (s & 15) + (s >> 4)) * 4; if (v > best) { best = v; *a = i; *b = j; }
    }
    return best;
}

/* ------------------------------------------------------------ bursting */
static void queue(Game *g, int at, int id, int lvl, int t, int kind) { int n = (int)(sizeof g->q / sizeof g->q[0]); if (g->qn < n) { g->q[g->qn].at = (uint8_t)at; g->q[g->qn].id = (uint8_t)id; g->q[g->qn].lvl = (uint8_t)lvl; g->q[g->qn].t = (uint8_t)(t > 240 ? 240 : t); g->q[g->qn].kind = (uint8_t)kind; g->qn++; } }
/* how: 1 matched, 2 by a power, 4 cuts straight through, 8 counts twice */
static void hit(Game *g, int i, int t, int how) {
    Cell *c = &g->c[i]; if (c->hole || g->mark[i]) return;
    if (t > g->len) g->len = (uint8_t)(t > 240 ? 240 : t);
    if (c->blk) {
        g->mark[i] = 1;
        switch (c->blk) {
        case B_ROCK: { int all = how & 4; c->hp = (uint8_t)(all || c->hp <= 1 ? 0 : c->hp - 1); fx(g, FX_ROCK, i, c->hp, c->bury, 0, t); g->score += 30; if (!c->hp) { c->blk = 0; c->kind = c->bury; c->bury = 0; c->pw = 0; goal(g, G_ROCK, 0, 1); if (c->kind) fx(g, FX_REVEAL, i, i, c->kind, 0, t); } break; }
        case B_GEODE: c->hp = (uint8_t)(how & 4 || c->hp <= 1 ? 0 : c->hp - 1); fx(g, FX_GEODE, i, c->hp, 0, 0, t); if (!c->hp) { c->blk = 0; c->kind = (uint8_t)(1 + pick(g, g->ncol)); c->pw = 2; c->age = 0; } break;
        case B_CLAM: fx(g, FX_CLAM, i, i, PEARL, 0, t); goal(g, G_PEARL, 0, how & 8 ? 2 : 1); g->score += 50; break;
        case B_SAND: c->blk = 0; g->sandhit = 1; goal(g, G_SAND, 0, 1); fx(g, FX_SAND, i, i, 0, 0, t); g->score += 30; break;
        case B_GREAT: if (g->ghp) { g->ghp--; fx(g, FX_GREAT, i, g->ghp, 0, 0, t); g->score += 60; if (!g->ghp) { goal(g, G_GREAT, 0, 1); for (int k = 0; k < BN; k++) if (g->c[k].blk == B_GREAT) { g->c[k].blk = 0; g->mark[k] = 1; } } } break;
        }
        return;
    }
    if (!c->kind || c->kind == K_BOULDER) return;
    g->mark[i] = 1;
    if (c->lock) { c->lock--; fx(g, FX_LOCK, i, c->lock, 0, 0, t); g->score += 20; return; }
    g->burst[i] = (uint8_t)(1 + t); g->was[i] = c->kind; g->waspw[i] = c->pw;
    if (c->kind == K_OPAL) { queue(g, i, OPAL, 1, t, 0); goal(g, G_OPAL, 0, 1); }
    else { goal(g, G_STONE, c->kind, how & 8 ? 2 : 1); if (c->pw) queue(g, i, g->pow[c->kind - 1], c->pw + (g->pow[c->kind - 1] == PEARL ? c->age : 0), t, c->kind); }
    g->score += 10 * (g->combo + 1) * (how & 8 ? 2 : 1); if (c->clay) { c->clay--; goal(g, G_CLAY, 0, 1); g->score += 20; }
    c->kind = 0; c->pw = 0; c->age = 0;
}
static void hxy(Game *g, int x, int y, int t, int how) { if (in(x, y)) hit(g, y * BW + x, t, how); }
static void ring(Game *g, int x, int y, int r, int t, int how) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if ((i < 0 ? -i : i) == r || (j < 0 ? -j : j) == r) hxy(g, x + i, y + j, t, how); }
static int any_of(Game *g, int kind, int notpw) { int n = 0, o = -1; for (int i = 0; i < BN; i++) if (plain(&g->c[i]) && !g->mark[i] && (!kind || g->c[i].kind == kind) && !(notpw && g->c[i].pw)) if (pick(g, ++n) == 0) o = i; return o; }
/* something the player still needs, or anything */
static int wanted(Game *g) {
    int n = 0, o = -1; for (int i = 0; i < BN; i++) { const Cell *c = &g->c[i]; if (g->mark[i] || c->hole) continue; int w = c->clay || c->lock || c->blk; for (int k = 0; k < 3; k++) if (g->goal[k].type == G_STONE && g->goal[k].got < g->goal[k].need && plain(c) && c->kind == g->goal[k].kind) w = 1; if (w && pick(g, ++n) == 0) o = i; }
    return o >= 0 ? o : any_of(g, 0, 0);
}
static int common(Game *g) { int n[7] = { 0 }, b = 1; for (int i = 0; i < BN; i++) if (plain(&g->c[i])) n[g->c[i].kind]++; for (int k = 2; k <= 6; k++) if (n[k] > n[b]) b = k; return b; }
static int cnt(int v) { return v < 0 ? -v : v; }
static void fire(Game *g, int at, int id, int lvl, int t, int kind) {
    int x = X(at), y = Y(at); fx(g, FX_POWER, at, at, id, lvl, t); g->score += 40 * lvl; t += 2;
    switch (id) {
    default: hxy(g, x - 1, y, t, 2); hxy(g, x + 1, y, t, 2); hxy(g, x, y - 1, t, 2); hxy(g, x, y + 1, t, 2); if (lvl > 1) ring(g, x, y, 1, t, 2); break;
    case AMBER: for (int k = 0; k < 2 + lvl * 2; k++) { int o = wanted(g); if (o < 0) break; fx(g, FX_LINK, at, o, id, lvl, t + k * 2); hit(g, o, t + 12 + k * 2, 2); } break;
    case GARNET: ring(g, x, y, 1, t, 2); if (lvl > 1) ring(g, x, y, 2, t + 3, 2); break;
    case PERIDOT: for (int r = 0; r < BH; r++) { hxy(g, x, y - r, t + r, 2); hxy(g, x, y + r, t + r, 2); if (lvl > 1) for (int s = -1; s < 2; s += 2) { hxy(g, x + s, y - r, t + r + 2, 2); hxy(g, x + s, y + r, t + r + 2, 2); } } break;
    case TURQUOISE: if (!g->over) { g->moves += (int16_t)lvl; fx(g, FX_MOVE, at, at, id, lvl, t); } else g->score += 200; hxy(g, x - 1, y, t, 2); hxy(g, x + 1, y, t, 2); hxy(g, x, y - 1, t, 2); hxy(g, x, y + 1, t, 2); break;
    case LAPIS: ring(g, x, y, 1, t, 2); for (int k = 0, n = 0; !g->over && g->waves < 12 && k < 60 && n < 3 + lvl * 2; k++) { int o = any_of(g, 0, 1); if (o < 0 || g->c[o].kind == kind || !kind) continue; g->c[o].kind = (uint8_t)kind; fx(g, FX_PAINT, at, o, id, lvl, t + 2 + n); if (t + 8 + n > g->len) g->len = (uint8_t)(t + 8 + n); n++; } break;
    case STARSAPH: case SAPPHIRE: for (int r = 1; r < BW; r++) { hxy(g, x - r, y, t + r, 2); hxy(g, x + r, y, t + r, 2); for (int s = -1; s < 2; s += 2) { hxy(g, x + r, y + s * r, t + r, 2); hxy(g, x - r, y + s * r, t + r, 2); if (lvl > 1) hxy(g, x, y + s * r, t + r, 2); } } break;
    case MOONSTONE: { static const int8_t W[8] = { 0, 1, 1, 0, 0, -1, -1, 0 }; for (int i = 0; i < BW; i++) { int d = cnt(i - x), v = y + W[(i - x + 8) & 7]; hxy(g, i, v, t + d * 2, 10); if (lvl > 1) hxy(g, i, v + 1, t + d * 2 + 1, 10); } break; }
    case RUBY: for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { int d = cnt(i) + cnt(j); if (d <= 2 || lvl > 1) hxy(g, x + i, y + j, t + d * 2, 2); } break;
    case JADE: for (int r = 1; y + r < BH; r++) { hxy(g, x, y + r, t + r, 6); if (lvl > 1) { hxy(g, x - 1, y + r, t + r, 6); hxy(g, x + 1, y + r, t + r, 6); } } for (int s = 1; s <= 1 + lvl; s++) { hxy(g, x - s, BH - 1, t + BH - y + s, 6); hxy(g, x + s, BH - 1, t + BH - y + s, 6); } break;
    case PEARL: for (int r = 1; r <= (lvl > 3 ? 3 : lvl > 1 ? 2 : 1); r++) ring(g, x, y, r, t + r * 3, 2); break;
    case OPAL: { int k = kind ? kind : common(g); for (int i = 0; i < BN; i++) if (plain(&g->c[i]) && g->c[i].kind == k && !g->mark[i]) { int d = cnt(X(i) - x) + cnt(Y(i) - y); fx(g, FX_LINK, at, i, id, lvl, t); if (lvl > 1 && !g->c[i].pw && !g->c[i].lock) g->c[i].pw = 1; hit(g, i, t + 6 + d, 2); } break; }
    case ROSE: ring(g, x, y, 1, t, 2); for (int k = 0; k < lvl; k++) { int o = any_of(g, kind, 0); if (o < 0) o = any_of(g, 0, 0); if (o < 0) break; fx(g, FX_LINK, at, o, id, lvl, t); hit(g, o, t + 10, 2); fx(g, FX_POWER, o, o, id, lvl, t + 10); ring(g, X(o), Y(o), 1, t + 12, 2); } break;
    case MALACHITE: ring(g, x, y, 2, t + 4, 2); if (lvl > 1) { ring(g, x, y, 1, t + 1, 2); ring(g, x, y, 3, t + 8, 2); } break;
    case TIGER: for (int r = 1; r < BW; r++) for (int s = 0; s < (lvl > 1 ? 3 : 1); s++) { int v = y + (s == 1 ? -1 : s == 2 ? 1 : 0); if (s) hxy(g, x, v, t + 2, 2); hxy(g, x - r, v, t + r, 2); hxy(g, x + r, v, t + r, 2); } break;
    case DIAMOND: for (int r = 1; r < BW; r++) { hxy(g, x - r, y, t + r, 6); hxy(g, x + r, y, t + r, 6); hxy(g, x, y - r, t + r, 6); hxy(g, x, y + r, t + r, 6); if (lvl > 1) { hxy(g, x - r, y - r, t + r, 6); hxy(g, x + r, y - r, t + r, 6); hxy(g, x - r, y + r, t + r, 6); hxy(g, x + r, y + r, t + r, 6); } } break;
    case AQUA: for (int j = 0; j < 1 + lvl; j++) for (int i = 0; i < BW; i++) hxy(g, i, BH - 1 - j, t + 3 + i + j * 3, 2); break;
    case AGATE: case TOPAZ: for (int r = 1; r < BW; r++) { hxy(g, x - r, y - r, t + r, 2); hxy(g, x + r, y - r, t + r, 2); hxy(g, x - r, y + r, t + r, 2); hxy(g, x + r, y + r, t + r, 2); } if (lvl > 1) ring(g, x, y, 1, t, 2); break;
    case AMETHYST: if (g->over || g->waves > 1) { ring(g, x, y, 1, t, 2); if (lvl > 1) ring(g, x, y, 2, t + 3, 2); break; }      /* it only grows early in a turn, or it would grow for ever */
        hxy(g, x - 1, y, t, 2); hxy(g, x + 1, y, t, 2); hxy(g, x, y - 1, t, 2); hxy(g, x, y + 1, t, 2); for (int k = 0; k < 1 + lvl; k++) { int o = any_of(g, 0, 1); if (o < 0) break; if (kind) g->c[o].kind = (uint8_t)kind; g->c[o].pw = 1; fx(g, FX_CHARGE, at, o, id, lvl, t + 3 + k * 2); g->mark[o] = 1; if (t + 10 > g->len) g->len = (uint8_t)(t + 10); } break;
    case EMERALD: for (int r = 1; r <= 2 + lvl; r++) for (int i = -r; i <= r; i++) hxy(g, x + i, y + r < BH ? y + r : y - (y + r - BH + 1), t + r * 3, 2); break;
    case FIREOPAL: { int a = x, b = y; for (int k = 0; k < 6 + lvl * 3; k++) { int o = -1, n = 0; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if ((i || j) && in(a + i, b + j)) { int p = (b + j) * BW + a + i; if (!g->mark[p] && !g->c[p].hole && (g->c[p].kind || g->c[p].blk) && pick(g, ++n) == 0) o = p; } if (o < 0) o = any_of(g, 0, 0); if (o < 0) break; fx(g, FX_LINK, b * BW + a, o, id, lvl, t + k * 2); hit(g, o, t + 2 + k * 2, 2); g->mark[o] = 1; a = X(o); b = Y(o); } break; }
    case LABRADOR: { int k = common(g), n = 0; for (int i = 0; i < BW; i++) for (int j = 0; j < BH; j++) { int p = j * BW + i; if (plain(&g->c[p]) && !g->mark[p] && (g->c[p].kind == k || (lvl > 1 && j == y))) { hit(g, p, t + 2 + i * 2 + (j & 1), 2); n++; } } (void)n; break; }
    }
}
int rules_wave(Game *g) {
    uint8_t hv[BN], done[BN]; int any = g->qn > 0 || g->fireall; g->nfx = 0; g->len = 0; memset(g->burst, 0, BN); memset(g->mark, 0, BN); memset(done, 0, BN);
    for (int i = 0; i < BN; i++) { hv[i] = (uint8_t)run_at(g, i); any |= hv[i]; }
    if (!any) return 0;
    struct { uint8_t at, kind, pw; } mk[12]; int nm = 0; uint8_t mine[BN], nmine = 0;
    for (int i = 0; i < BN; i++) if (hv[i] && !done[i]) {      /* gather every run that touches this one */
        uint8_t st[BN], cells[BN]; int n = 0, m = 0, k = g->c[i].kind, longest = 0, h = 0, v = 0, cross = -1, spot = -1; st[n++] = (uint8_t)i; done[i] = 1;
        while (n) { int p = st[--n]; cells[m++] = (uint8_t)p; int a = hv[p] & 15, b = hv[p] >> 4; if (a > longest) longest = a; if (b > longest) longest = b; h |= a; v |= b; if (a && b) cross = p; if (p == g->sa || p == g->sb) spot = p;
            for (int d = 0; d < 4; d++) { int q = d == 0 ? (X(p) ? p - 1 : -1) : d == 1 ? (X(p) < BW - 1 ? p + 1 : -1) : d == 2 ? p - BW : p + BW; if (q < 0 || q >= BN || done[q] || !hv[q] || g->c[q].kind != k) continue; if ((d < 2 && a && (hv[q] & 15)) || (d > 1 && b && (hv[q] >> 4))) { done[q] = 1; st[n++] = (uint8_t)q; } } }
        if (spot < 0) spot = cross >= 0 ? cross : cells[m / 2];
        int pw = longest >= 5 ? 9 : (h && v) ? 2 : longest == 4 ? 1 : 0;
        if (pw && !g->c[spot].lock && nm < 12) { mk[nm].at = (uint8_t)spot; mk[nm].kind = (uint8_t)k; mk[nm++].pw = (uint8_t)pw; }
        for (int j = 0; j < m; j++) mine[nmine++] = cells[j];
        g->score += 10 * (m - 3) * (g->combo + 1);
    }
    for (int j = 0; j < nmine; j++) hit(g, mine[j], 0, 1);
    if (g->fireall) { g->fireall = 0; int t = 0; for (int i = 0; i < BN; i++) if ((plain(&g->c[i]) && g->c[i].pw) || g->c[i].kind == K_OPAL) { g->c[i].lock = 0; hit(g, i, t, 2); t += 4; } }
    for (int j = 0; j < nmine; j++) { int p = mine[j]; if (X(p) && g->c[p - 1].blk) hit(g, p - 1, 1, 1); if (X(p) < BW - 1 && g->c[p + 1].blk) hit(g, p + 1, 1, 1); if (Y(p) && g->c[p - BW].blk) hit(g, p - BW, 1, 1); if (Y(p) < BH - 1 && g->c[p + BW].blk) hit(g, p + BW, 1, 1); }
    for (int j = 0; j < nm; j++) { Cell *c = &g->c[mk[j].at]; if (c->kind || c->blk) continue; c->kind = mk[j].pw == 9 ? K_OPAL : mk[j].kind; c->pw = mk[j].pw == 9 ? 0 : mk[j].pw; c->age = 0; g->mark[mk[j].at] = 1; fx(g, FX_SETON, mk[j].at, mk[j].at, mk[j].kind, mk[j].pw, 0); g->score += mk[j].pw == 9 ? 200 : 60; }
    g->qh = 0; while (g->qh < g->qn) { int k = g->qh++; fire(g, g->q[k].at, g->q[k].id, g->q[k].lvl, g->q[k].t, g->q[k].kind); }
    g->qh = g->qn = 0; g->sa = g->sb = -1; if (g->combo < 20) g->combo++; g->waves++; return 1;
}
void rules_swap(Game *g, int a, int b) {
    g->combo = 0; g->waves = 0; g->sandhit = 0; g->moves--; g->qh = g->qn = 0; memset(g->mark, 0, BN); g->len = 0; g->nfx = 0;
    Cell *p = &g->c[a], *q = &g->c[b]; uint8_t k = p->kind, w = p->pw, ag = p->age; int c = combo(p, q); p->kind = q->kind; p->pw = q->pw; p->age = q->age; q->kind = k; q->pw = w; q->age = ag; g->sa = (int8_t)a; g->sb = (int8_t)b;
    if (!c) return;
    Cell A = *p, B = *q; g->sa = g->sb = -1;                    /* two set stones, or an opal and anything: b is where the finger ended */
    if (A.kind == K_OPAL && B.kind == K_OPAL) { goal(g, G_OPAL, 0, 2); p->kind = q->kind = 0; queue(g, b, OPAL, 3, 0, 0); for (int k2 = 1; k2 <= g->ncol; k2++) queue(g, k2 & 1 ? a : b, OPAL, 1, (k2 - 1) * 4, k2); }
    else if (A.kind == K_OPAL || B.kind == K_OPAL) { int o = A.kind == K_OPAL ? a : b; const Cell *s = A.kind == K_OPAL ? &B : &A; goal(g, G_OPAL, 0, 1); g->c[o].kind = 0; queue(g, o, OPAL, s->pw ? 2 : 1, 0, s->kind); }
    else { int la = A.pw + 1 > 2 ? 2 : A.pw + 1, lb = B.pw + 1 > 2 ? 2 : B.pw + 1; goal(g, G_STONE, A.kind, 1); goal(g, G_STONE, B.kind, 1); for (int i = 0; i < 2; i++) { Cell *z = i ? q : p; if (z->clay) { z->clay--; goal(g, G_CLAY, 0, 1); } z->kind = 0; z->pw = 0; } queue(g, b, g->pow[B.kind - 1], lb + (g->pow[B.kind - 1] == PEARL ? B.age : 0), 0, B.kind); queue(g, b, g->pow[A.kind - 1], la + (g->pow[A.kind - 1] == PEARL ? A.age : 0), 5, A.kind); }
}

/* ------------------------------------------------------------ falling */
static int empty(const Cell *c) { return !c->kind && !c->blk && !c->hole; }
static int mouth(const Game *g, int i) { for (int y = Y(i) - 1; y >= 0; y--) if (!g->c[y * BW + X(i)].hole) return 0; return 1; }      /* where new stones come in */
static int stopped(const Game *g, int i) { for (int y = Y(i) - 1; y >= 0; y--) { const Cell *c = &g->c[y * BW + X(i)]; if (c->blk || c->hole || (c->kind && c->lock)) return 1; if (c->kind) return 0; } return 0; }
static void take(Game *g, int to, int from) { Cell *a = &g->c[to], *b = &g->c[from]; a->kind = b->kind; a->pw = b->pw; a->age = b->age; b->kind = 0; b->pw = 0; b->age = 0; g->dx[to] = (int8_t)(X(from) - X(to)); g->dy[to] = (int8_t)(Y(from) - Y(to)); }
int rules_fall(Game *g) {
    int moved = 0; memset(g->dx, 0, BN); memset(g->dy, 0, BN); uint8_t went[BN]; memset(went, 0, BN);
    for (int y = BH - 1; y >= 0; y--) for (int x = 0; x < BW; x++) { int i = y * BW + x; if (!empty(&g->c[i])) continue;
        if (mouth(g, i)) { int on = 0; for (int k = 0; k < BN; k++) on += g->c[k].kind == K_BOULDER; Cell *c = &g->c[i]; if (g->boul && on < 2 && (on == 0 || pick(g, 10) == 0)) { c->kind = K_BOULDER; g->boul--; } else c->kind = (uint8_t)(1 + pick(g, g->ncol)); c->pw = 0; c->age = 0; g->dx[i] = 0; g->dy[i] = -1; went[i] = 1; moved++; continue; }
        int u = i - BW; if (u >= 0 && loose(&g->c[u]) && !went[u]) { take(g, i, u); went[i] = 1; moved++; continue; }
        if (u >= 0 && stopped(g, i)) { int s = (g->moves + y) & 1 ? 1 : -1; for (int k = 0; k < 2; k++, s = -s) { int nx = x + s; if (nx < 0 || nx >= BW) continue; int d = (y - 1) * BW + nx; if (loose(&g->c[d]) && !went[d] && !empty(&g->c[y * BW + nx])) { take(g, i, d); went[i] = 1; moved++; break; } } }
    }
    if (!moved) for (int i = 0; i < BN; i++) if (g->c[i].kind == K_BOULDER && !g->c[i].blk) { int b = 1; for (int y = Y(i) + 1; y < BH; y++) if (!g->c[y * BW + X(i)].hole) b = 0; if (b) { g->c[i].kind = 0; goal(g, G_BOULDER, 0, 1); g->score += 300; g->burst[i] = 255; moved++; } }
    return moved;
}
void rules_turn(Game *g) {
    for (int i = 0; i < BN; i++) if (plain(&g->c[i]) && g->c[i].pw && g->pow[g->c[i].kind - 1] == PEARL && g->c[i].age < 3) g->c[i].age++;
    g->nfx = 0; if (g->spread && !g->sandhit) { int n = 0, to = -1, fr = 0; for (int i = 0; i < BN; i++) if (g->c[i].blk == B_SAND) for (int d = 0; d < 4; d++) { int q = d == 0 ? (X(i) ? i - 1 : -1) : d == 1 ? (X(i) < BW - 1 ? i + 1 : -1) : d == 2 ? i - BW : i + BW; if (q < 0 || q >= BN || !plain(&g->c[q]) || g->c[q].pw || g->c[q].lock) continue; if (pick(g, ++n) == 0) { to = q; fr = i; } }
        if (to >= 0) { Cell *c = &g->c[to]; c->kind = 0; c->blk = B_SAND; fx(g, FX_SAND, fr, to, 1, 0, 0); for (int k = 0; k < 3; k++) if (g->goal[k].type == G_SAND) g->goal[k].need++; } }
}
int rules_smash(Game *g, int at) { Cell *c = &g->c[at]; if (c->hole || c->kind == K_BOULDER || (!c->kind && !c->blk)) return 0; g->combo = 0; g->waves = 0; g->qh = g->qn = 0; g->nfx = 0; g->len = 0; memset(g->burst, 0, BN); memset(g->mark, 0, BN); g->sa = g->sb = -1; hit(g, at, 2, 6); while (g->qh < g->qn) { int k = g->qh++; fire(g, g->q[k].at, g->q[k].id, g->q[k].lvl, g->q[k].t, g->q[k].kind); } g->qh = g->qn = 0; return 1; }
void rules_shuffle(Game *g) {
    for (int t = 0; t < 400; t++) {
        for (int i = BN - 1; i > 0; i--) { int j = pick(g, i + 1); Cell *a = &g->c[i], *b = &g->c[j]; if (!plain(a) || !plain(b) || a->lock || b->lock) continue; uint8_t k = a->kind, p = a->pw, z = a->age; a->kind = b->kind; a->pw = b->pw; a->age = b->age; b->kind = k; b->pw = p; b->age = z; }
        int bad = 0, a, b; for (int i = 0; i < BN; i++) bad |= run_at(g, i); if (!bad && rules_hint(g, &a, &b)) return;
        if (t > 60) for (int i = 0; i < 6; i++) { int o = pick(g, BN); if (plain(&g->c[o]) && !g->c[o].lock) g->c[o].kind = (uint8_t)(1 + pick(g, g->ncol)); }
    }
    int shut = 1; for (int i = 0; i < BN; i++) if (loose(&g->c[i]) && ((X(i) < BW - 1 && loose(&g->c[i + 1])) || (i + BW < BN && loose(&g->c[i + BW])))) shut = 0;
    if (shut) for (int i = 0; i < BN; i++) if (g->c[i].blk == B_SAND || g->c[i].lock) { if (g->c[i].blk) goal(g, G_SAND, 0, 1); g->c[i].blk = 0; g->c[i].lock = 0; if (!g->c[i].kind) g->c[i].kind = (uint8_t)(1 + pick(g, g->ncol)); }      /* nothing can move at all: the wind takes the sand */
    for (int i = 0; i < BN; i++) { int j = X(i) < BW - 1 ? i + 1 : i - 1; if (plain(&g->c[i]) && loose(&g->c[i]) && loose(&g->c[j]) && g->c[j].kind != K_BOULDER) { g->c[i].kind = K_OPAL; g->c[i].pw = 0; return; } }      /* too cramped to swap anything: here is an opal */
    for (int i = 0; i + BW < BN; i++) if (plain(&g->c[i]) && loose(&g->c[i]) && loose(&g->c[i + BW]) && g->c[i + BW].kind != K_BOULDER) { g->c[i].kind = K_OPAL; g->c[i].pw = 0; return; }
}
int rules_finale(Game *g) { int n = 0; if (g->over && g->moves <= 0) return 0; g->over = 1; memset(g->mark, 0, BN); memset(g->burst, 0, BN); g->nfx = 0; g->len = 0; g->sa = g->sb = -1; while (g->moves > 0 && n < 10) { int o = any_of(g, 0, 1); if (o < 0) { g->moves = 0; break; } g->moves--; n++; g->score += 200; g->c[o].pw = 1; g->c[o].lock = 0; g->mark[o] = 1; fx(g, FX_CHARGE, o, o, 0, 1, n * 3); g->len = (uint8_t)(n * 3 + 6); } for (int i = 0; i < BN; i++) if ((plain(&g->c[i]) && g->c[i].pw) || g->c[i].kind == K_OPAL) n++; g->fireall = n > 0; return n; }

/* ------------------------------------------------------------ a level: 56 letters, read left to right, top to bottom */
void rules_start(Game *g, const Level *l, int stop, uint32_t seed) {
    memset(g, 0, sizeof *g); g->rng = seed * 2654435761u + 77u; if (!g->rng) g->rng = 1; g->stop = (uint8_t)stop; g->ncol = l->ncol; g->moves = l->moves; g->ghp = l->ghp; g->spread = l->spread; g->sa = g->sb = -1; int clay = 0, rock = 0, sand = 0;
    for (int k = 0; k < 6; k++) { g->set[k] = SETS[stop][k]; g->pow[k] = (uint8_t)(g->set[k] <= stop ? g->set[k] : P_PLUS); }
    for (int i = 0; i < BN; i++) { Cell *c = &g->c[i]; int s = 1; switch (l->map[i]) {
        case '_': c->hole = 1; s = 0; break; case 'c': c->clay = 1; break; case 'C': c->clay = 2; break; case 'l': c->lock = 1; break; case 'L': c->lock = 2; break; case 'x': c->lock = 1; c->clay = 1; break;
        case 'r': case 'R': case 'Q': c->blk = B_ROCK; c->hp = (uint8_t)(l->map[i] == 'r' ? 1 : l->map[i] == 'R' ? 2 : 3); rock++; s = 0; break;
        case 'b': case 'B': c->blk = B_ROCK; c->hp = l->map[i] == 'b' ? 1 : 2; c->bury = 1; rock++; s = 0; break; case 'h': case 'H': c->blk = B_ROCK; c->hp = l->map[i] == 'h' ? 1 : 2; c->bury = K_OPAL; rock++; s = 0; break;
        case 'g': c->blk = B_GEODE; c->hp = 3; s = 0; break; case 'o': c->blk = B_CLAM; s = 0; break; case 's': c->blk = B_SAND; sand++; s = 0; break; case 'j': c->kind = K_BOULDER; s = 0; break; case 'G': c->blk = B_GREAT; s = 0; break; }
        clay += c->clay; if (s) for (int t = 0; t < 40; t++) { c->kind = (uint8_t)(1 + pick(g, g->ncol)); if (!run_at(g, i)) break; } }
    int onb = 0; for (int i = 0; i < BN; i++) onb += g->c[i].kind == K_BOULDER;
    for (int k = 0; k < 3; k++) { Goal *o = &g->goal[k]; o->type = l->goal[k][0]; o->kind = l->goal[k][1]; o->need = l->goal[k][2]; if (o->type == G_CLAY) o->need = (int16_t)clay; if (o->type == G_ROCK) o->need = (int16_t)rock; if (o->type == G_SAND) o->need = (int16_t)sand; if (o->type == G_GREAT) o->need = 1; if (o->type == G_BOULDER) g->boul = (uint8_t)(o->need > onb ? o->need - onb : 0); }
    int a, b; for (int t = 0; t < 20 && !rules_hint(g, &a, &b); t++) rules_shuffle(g);
}
