#include "rules.h"
#include <string.h>
#include <stdlib.h>
const int8_t DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
Log *g_log;
#define NOINL __attribute__((noinline))
uint32_t rnd(uint32_t *s) { uint32_t x = *s ? *s : 1; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x; return (x * 2654435761u) >> 8; }
static int ri(State *s, int n) { return (int)(rnd(&s->rng) % (uint32_t)n); }
static void ev(int e, int u, int x0, int y0, int x1, int y1, int v) { Log *l = g_log; if (l && l->n < NEV) l->e[l->n++] = (Ev){ (uint8_t)e, (uint8_t)u, (uint8_t)l->g, (int8_t)x0, (int8_t)y0, (int8_t)x1, (int8_t)y1, (int8_t)v }; }
static void beat(void) { if (g_log) g_log->g++; }
static int in(int x, int y) { return x >= 0 && y >= 0 && x < GW && y < GH; }
static int here(const Unit *u) { return u->k && u->hp > 0 && !(u->fl & F_OVER); }
int unit_at(const State *s, int x, int y) { for (int i = 0; i < NU; i++) if (s->u[i].x == x && s->u[i].y == y && here(&s->u[i])) return i; return -1; }
static int count(const State *s, int k) { int n = 0; for (int i = 0; i < NU; i++) n += s->u[i].k == k && here(&s->u[i]); return n; }
int hooks_left(const State *s) { return count(s, K_HOOK); }
int foes_left(const State *s) { int n = 0; for (int i = FOE0; i < NU; i++) n += s->u[i].k && s->u[i].hp > 0; return n; }
int tilt_far(const State *s) { int n = s->temper < 2 ? 2 : s->temper < 4 ? 3 : 8; n += HAS(s, R_OIL) + count(s, K_PIPER) + (s->hard && s->mv == M_TILT) + (s->goal == GOAL_STORM); return n > 8 ? 8 : n; }
static int foe_up(const State *s, int i, int t) { return i >= FOE0 && (s->u[i].up & t); }
static int apart(const Unit *a, const Unit *b) { return abs(a->x - b->x) + abs(a->y - b->y); }
int gift_open(const Unit *u, int g) { static const uint8_t NOT[NGIFT] = { U_HP, U_MOVE, U_1A | U_1B, U_1A | U_1B, U_SOFT, U_2A | U_2B, U_2A | U_2B }; return !(u->up & NOT[g]); }
static const int8_t BASE[NKIND][2] = { { 0, 0 }, { 3, 3 }, { 4, 2 }, { 3, 3 }, { 3, 3 }, { 3, 3 }, { 3, 3 }, { 3, 4 }, { 3, 3 }, { 1, 0 }, { 2, 3 }, { 4, 2 }, { 2, 2 }, { 2, 3 }, { 3, 2 }, { 3, 2 },
    /* bones, puffer, bosun, shellback, netter, piper, a pile */ { 2, 3 }, { 1, 2 }, { 3, 3 }, { 2, 2 }, { 2, 2 }, { 2, 3 }, { 1, 0 }, /* hookmaster, bell, net queen, powder, admiral, folk */ { 13, 2 }, { 14, 2 }, { 18, 3 }, { 18, 2 }, { 12, 3 }, { 2, 0 } };
void crew_init(Unit *u, int k) { memset(u, 0, sizeof *u); u->k = (int8_t)k; u->hp = u->max = BASE[k][0]; u->mv = BASE[k][1]; u->d = -1; }
/* ------------------------------------------------------------ harm */
enum { O_FEATHER, O_STEADY, O_LULLABY, O_GLOVES, O_LOCKET, O_HORN, O_CLOAK1, O_CLOAK2 };      /* relics that work once a battle */
static int once(State *s, int r, int o) { if (!HAS(s, r) || (s->once[o >> 3] >> (o & 7) & 1)) return 0; s->once[o >> 3] |= (uint8_t)(1 << (o & 7)); ev(E_RELIC, 0, 0, 0, 0, 0, r); return 1; }
static void won(State *s) { if (!s->over) s->over = 1, ev(E_FREE, 0, 0, 0, 0, 0, 0); }
static void lose(State *s) { if (!s->over) s->over = -1, ev(E_UNDER, 0, 0, 0, 0, 0, 0); }
static void temper(State *s, int v) { int t = s->temper + v; if (t < 0) t = 0; if (t > TEMPER) t = TEMPER; if (t != s->temper) { s->temper = (uint8_t)t; ev(E_TEMPER, 0, 0, 0, 0, 0, v); } }
static void dives(State *s) { if (s->over || s->temper < TEMPER) return; if (once(s, R_LULLABY, O_LULLABY)) { temper(s, -2); return; } lose(s); }
static void crew_left(State *s) { for (int i = 0; i < CREW; i++) if (s->u[i].hp > 0) return; if (!s->over) s->over = -2; }
static void folk_check(State *s) { if (s->goal != GOAL_RESCUE || s->over) return; if (s->lost > 1) lose(s); else if (!count(s, K_FOLK)) won(s); }
static void later(State *s, int cell, int what) { if (s->nbq < 6) s->bq[s->nbq] = (uint8_t)cell, s->bk[s->nbq++] = (uint8_t)what; }      /* 1 a burst, 2 it splits in two */
static void dead(State *s, int i) {
    Unit *u = &s->u[i]; int k = u->k, up = u->up, c = CELL(u->x, u->y);
    if (k == K_BONES) { u->k = K_PILE; u->hp = u->max = 1; u->d = -1; u->mv = 0; ev(E_KIND, i, u->x, u->y, u->x, u->y, K_PILE); return; }
    ev(E_DIE, i, u->x, u->y, u->x, u->y, 0); u->k = 0; u->hp = 0; if (i < FOE0) { s->lost++; folk_check(s); return; } if (k == K_PUFFER || (up & T_BURST)) later(s, c, 1); if (up & T_SPLIT) later(s, c, 2); if (IS_BOSS(k) && s->goal == GOAL_BOSS && k != K_ADMIRAL) won(s);
}
static void hurt(State *s, int i, int n) {
    Unit *u = &s->u[i]; int by = s->src, mine = by >= 0 && by < CREW; if (n <= 0 || u->k == K_HOOK || !here(u)) return;
    if (i < CREW) { if (s->guard) return; if (u->fl & F_SAFE) { if (by >= FOE0) for (int a = 0; a < CREW; a++) if (s->u[a].k == K_ANCHOR && (s->u[a].up & U_2B) && here(&s->u[a])) { s->src = -1; hurt(s, by, 1); s->src = (int8_t)by; break; } return; } }
    else if (i >= FOE0) {
        if (u->k == K_HOOKMASTER && count(s, K_HOOK)) { ev(E_SHELL, i, u->x, u->y, u->x, u->y, 0); return; }
        if ((u->k == K_SHELL || foe_up(s, i, T_ARMOUR)) && !(u->fl & F_HIT)) { u->fl |= F_HIT; ev(E_SHELL, i, u->x, u->y, u->x, u->y, 0); return; }
        if (mine) { if (HAS(s, R_WHET) && !(s->rb & 1)) s->rb |= 1, n++; if (HAS(s, R_BLOOD) && s->temper > 3) n++; } if (by >= FOE0 && by != i && HAS(s, R_MIRROR)) n++; if (u->fl & F_OPEN) n++; }
    u->hp = (int8_t)(u->hp - n); ev(E_HIT, i, u->x, u->y, u->x, u->y, n); int thorn = mine && foe_up(s, i, T_THORNY) && apart(u, &s->u[by]) == 1;
    if (u->hp <= 0) { if (i < CREW) { if (once(s, R_LOCKET, O_LOCKET)) { u->hp = 1; ev(E_HEAL, i, u->x, u->y, 0, 0, 1); return; } u->hp = 0; ev(E_DIE, i, u->x, u->y, u->x, u->y, 0); crew_left(s); } else { u->hp = 0; dead(s, i); if (mine && HAS(s, R_SOUP) && s->cnt[1] < 2 && here(&s->u[by]) && s->u[by].hp < s->u[by].max) { s->cnt[1]++; s->u[by].hp++; ev(E_HEAL, by, s->u[by].x, s->u[by].y, 0, 0, 1); } } }
    if (thorn) { s->src = -1; hurt(s, by, 1); s->src = (int8_t)by; }
}
static void gone(State *s, int c) { s->g[c] = G_FLAT; s->bh[c] = 0; }
static void chip(State *s, int x, int y, int n) { int c = CELL(x, y); if (s->g[c] != G_BLOCK) return; int h = s->bh[c] - n; ev(E_BLOCK, 0, x, y, x, y, h > 0 ? h : 0); if (h > 0) { s->bh[c] = (uint8_t)h; return; } gone(s, c); if (HAS(s, R_MORTAR)) for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && abs(s->u[i].x - x) + abs(s->u[i].y - y) == 1) hurt(s, i, 1); }
#define SEAHURT 3      /* what a boss loses by going over the edge */
static void fall(State *s, int i) {
    Unit *u = &s->u[i]; if (i < CREW) { int no = u->k == K_DIVER || s->guard || once(s, R_FEATHER, O_FEATHER); ev(E_FALL, i, u->x, u->y, u->x, u->y, !no); u->fl |= F_OVER; if (!no) { u->hp--; if (u->hp <= 0) { if (once(s, R_LOCKET, O_LOCKET)) u->hp = 1; else { u->hp = 0; crew_left(s); } } } return; }
    if (i < FOE0) { ev(E_FALL, i, u->x, u->y, u->x, u->y, 0); u->k = 0; u->hp = 0; s->lost++; folk_check(s); return; }
    s->sunk++; if (HAS(s, R_BONEDRUM) && !(s->rb & 2)) s->rb |= 2, temper(s, -1); if (HAS(s, R_PEARLNET) && s->cnt[0] < 3) s->cnt[0]++, s->loot++;
    if (IS_BOSS(u->k)) { ev(E_FALL, i, u->x, u->y, u->x, u->y, SEAHURT); u->hp = (int8_t)(u->hp - SEAHURT); if (u->hp > 0) { u->fl |= F_OVER; return; } int k = u->k; u->k = 0; u->hp = 0; if (s->goal == GOAL_BOSS && k != K_ADMIRAL) won(s); return; }
    ev(E_FALL, i, u->x, u->y, u->x, u->y, 0); u->k = 0; u->hp = 0;
}
/* one square. 1 moved, 0 stopped, -1 gone. ran: it was already moving, so the stop hurts */
static int step(State *s, int i, int d, int ran) {
    Unit *u = &s->u[i]; int x = u->x + DX[d], y = u->y + DY[d]; if (!in(x, y)) { ev(E_STEP, i, u->x, u->y, x, y, 0); fall(s, i); return -1; }
    int j = unit_at(s, x, y), wall = s->g[CELL(x, y)] == G_BLOCK; if (j >= 0 || wall) { if (ran) { int b = HAS(s, R_BELL); ev(E_BUMP, i, u->x, u->y, x, y, 0); hurt(s, i, 1 + (i >= FOE0 ? b + (j < 0 && HAS(s, R_THORN)) : 0)); if (j >= 0) hurt(s, j, 1 + (j >= FOE0 ? b : 0)); else chip(s, x, y, 1); } return 0; }
    ev(E_STEP, i, u->x, u->y, x, y, 0); u->x = (int8_t)x; u->y = (int8_t)y; return 1;
}
static void shove(State *s, int i, int d, int n) { if (s->u[i].k == K_HOOK) return; int k0 = s->u[i].k; for (int k = 0; k < n && here(&s->u[i]) && s->u[i].k == k0; k++) { beat(); if (step(s, i, d, 1) < 1) break; } }
static void push(State *s, int i, int d, int n) { shove(s, i, d, n + (i >= FOE0 && HAS(s, R_FISHHOOK))); }      /* a shove by the crew */
/* what bursts or splits does so once everything else has stopped, one after another */
static void settle(State *s) {
    int by = s->src; s->src = -1; for (int n = 0; n < s->nbq && n < 6 && s->over < 1; n++) { int x = s->bq[n] % GW, y = s->bq[n] / GW; beat();
        if (s->bk[n] == 1) { ev(E_BURST, 0, x, y, x, y, 0); for (int d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d], j; if (!in(X, Y) || (j = unit_at(s, X, Y)) < 0) continue; hurt(s, j, 1); if (here(&s->u[j])) shove(s, j, d, 1); } }
        else for (int d = 0, m = 0; d < 4 && m < 2; d++) { int X = x + DX[d], Y = y + DY[d]; if (!in(X, Y) || s->g[CELL(X, Y)] == G_BLOCK || unit_at(s, X, Y) >= 0) continue; for (int i = FOE0; i < NU; i++) if (!s->u[i].k) { crew_init(&s->u[i], K_DROWNED); s->u[i].hp = s->u[i].max = 1; s->u[i].x = (int8_t)X; s->u[i].y = (int8_t)Y; s->u[i].fl = F_MOVED; ev(E_SPAWN, i, X, Y, X, Y, K_DROWNED); m++; break; } } }
    s->nbq = 0; s->src = (int8_t)by; if (s->goal == GOAL_AMBUSH && !s->left && !s->nsp && !foes_left(s)) won(s);
}
/* everything loose slides: way[i] says where to, -1 stays. The one in front goes first, so a row moves together */
static void slide(State *s, int8_t *way, int far) {
    uint8_t ran[NU] = { 0 }; for (int i = 0; i < NU; i++) { Unit *u = &s->u[i]; if (!here(u) || u->k == K_HOOK || u->k == K_ANCHOR || s->g[CELL(u->x, u->y)] == G_MOSS || (u->fl & F_HELD) || (i < CREW && s->roots) || foe_up(s, i, T_HEAVY)) way[i] = -1; }
    for (int n = 0; n < far; n++) { uint8_t did[NU] = { 0 }; int any = 0; beat(); for (int i = 0; i < NU; i++) if ((n && IS_BOSS(s->u[i].k)) || (i < CREW && n == far - 1 && HAS(s, R_BOOTS))) way[i] = -1;
        for (;;) { int b = -1, bs = -999; for (int i = 0; i < NU; i++) if (way[i] >= 0 && !did[i] && here(&s->u[i])) { int k = s->u[i].x * DX[way[i]] + s->u[i].y * DY[way[i]]; if (k > bs) bs = k, b = i; } if (b < 0) break;
            did[b] = 1; int r = step(s, b, way[b], ran[b]); if (r > 0) { ran[b] = 1; any = 1; if (s->g[CELL(s->u[b].x, s->u[b].y)] == G_MOSS) way[b] = -1; } else way[b] = -1; }
        if (!any) break; }
}
/* ------------------------------------------------------------ your three */
int walks(const State *s, int i) { const Unit *u = &s->u[i]; if (i >= FOE0) return u->mv + ((u->up & T_QUICK) ? 2 : 0); return u->mv + ((u->up & U_MOVE) ? 1 : 0) + (HAS(s, R_FURY) && s->temper > 3) + (HAS(s, R_OAR) && s->round < 2 ? 2 : 0); }
static int edge(int x, int y) { return !x || !y || x == GW - 1 || y == GH - 1; }
void reach(const State *s, int c, int8_t *dist) {
    const Unit *u = &s->u[c]; int mv = walks(s, c), fly = u->k == K_KITE; uint8_t q[NCELL]; int h = 0, n = 0; memset(dist, -1, NCELL); if (!here(u) || (u->fl & (F_MOVED | F_ACTED))) { if (here(u)) dist[CELL(u->x, u->y)] = 0; return; }
    uint8_t full[NCELL]; for (int i = 0; i < NCELL; i++) full[i] = s->g[i] == G_BLOCK; for (int i = 0; i < NU; i++) if (i != c && here(&s->u[i])) full[CELL(s->u[i].x, s->u[i].y)] = i < CREW ? 2 : 1;
    dist[CELL(u->x, u->y)] = 0; q[n++] = (uint8_t)CELL(u->x, u->y); while (h < n) { int a = q[h++], x = a % GW, y = a / GW; if (dist[a] >= mv) continue; for (int d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d]; if (!in(X, Y)) continue; int b = CELL(X, Y); if (dist[b] >= 0 || (full[b] == 1 && !fly)) continue; dist[b] = (int8_t)(dist[a] + 1); q[n++] = (uint8_t)b; } }
    if (u->k == K_DIVER) for (int e = 0; e < NCELL; e++) if (dist[e] >= 0 && dist[e] < mv && edge(e % GW, e / GW)) { for (int b = 0; b < NCELL; b++) if (edge(b % GW, b / GW) && dist[b] < 0) dist[b] = (int8_t)mv; break; }
    for (int i = 0; i < NCELL; i++) if (full[i]) dist[i] = -1;
}
int path_to(const State *s, int c, int cell, uint8_t *out) {      /* the squares walked, for the picture; a dive or a flight is one leap */
    const Unit *u = &s->u[c]; int8_t p[NCELL]; uint8_t q[NCELL]; int h = 0, n = 0, a = CELL(u->x, u->y); memset(p, -1, sizeof p); p[a] = 4; q[n++] = (uint8_t)a;
    if (u->k != K_KITE) while (h < n) { int b = q[h++], x = b % GW, y = b / GW; for (int d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d], e = CELL(X, Y); if (!in(X, Y) || p[e] >= 0 || s->g[e] == G_BLOCK) continue; int j = unit_at(s, X, Y); if (j >= CREW) continue; p[e] = (int8_t)d; q[n++] = (uint8_t)e; } }
    int len = 0; uint8_t r[NCELL]; for (int b = cell; b != a && len < NCELL; ) { r[len++] = (uint8_t)b; if (p[b] < 0) { len = 0; break; } b -= DX[p[b]] + DY[p[b]] * GW; } if (!len || len > walks(s, c)) { out[0] = (uint8_t)cell; return 1; } for (int i = 0; i < len; i++) out[i] = r[len - 1 - i]; return len;
}
void crew_move(State *s, int c, int cell) { Unit *u = &s->u[c]; if (cell == CELL(u->x, u->y)) return; ev(E_WALK, c, u->x, u->y, cell % GW, cell / GW, 0); u->x = (int8_t)(cell % GW); u->y = (int8_t)(cell / GW); u->fl |= F_MOVED; }
static int warded(const State *s, int h) { for (int i = FOE0; i < NU; i++) if (s->u[i].k == K_WARDEN && here(&s->u[i]) && abs(s->u[i].x - s->u[h].x) + abs(s->u[i].y - s->u[h].y) == 1) return 1; return 0; }
static int first(const State *s, int x, int y, int d, int *bx, int *by) { *bx = x; *by = y; for (;;) { x += DX[d]; y += DY[d]; if (!in(x, y)) return -2; *bx = x; *by = y; int j = unit_at(s, x, y); if (j >= 0) return j; if (s->g[CELL(x, y)] == G_BLOCK) return -1; } }
int targets(const State *s, int c, uint8_t *t) {
    const Unit *u = &s->u[c]; int n = 0; uint8_t seen[NTARGET] = { 0 }; if (!here(u) || (u->fl & F_ACTED)) return 0;
#define ADD(v) do { if (!seen[v]) seen[v] = 1, t[n++] = (uint8_t)(v); } while (0)
    for (int d = 0; d < 4; d++) { int x = u->x + DX[d], y = u->y + DY[d]; if (!in(x, y)) continue; int j = unit_at(s, x, y); if (j >= 0 && (s->u[j].k == K_FOLK || (s->u[j].k == K_HOOK && !warded(s, j)))) ADD(CELL(x, y)); }
    switch (u->k) {
    case K_HARPOON: for (int d = 0; d < 4; d++) { int bx, by, j = first(s, u->x, u->y, d, &bx, &by); if (j == -2) continue; int far = abs(bx - u->x) + abs(by - u->y); if (j >= 0 && s->u[j].k != K_HOOK) { if (far > 1 || j >= FOE0) ADD(CELL(bx, by)); } else if (far > 1) ADD(CELL(bx, by)); } break;
    case K_ANCHOR: case K_DIVER: for (int d = 0; d < 4; d++) { int x = u->x + DX[d], y = u->y + DY[d]; if (!in(x, y)) continue; int j = unit_at(s, x, y); if ((j >= 0 && s->u[j].k != K_HOOK && (u->k == K_ANCHOR || j >= FOE0)) || s->g[CELL(x, y)] == G_BLOCK) ADD(CELL(x, y)); } break;
    case K_DRUM: case K_KITE: for (int d = 0; d < 4; d++) ADD(T_WAY + d); break;
    case K_SINGER: ADD(T_HERE); break;
    case K_GARDEN: for (int b = 0; b < NCELL; b++) { int x = b % GW, y = b / GW, r = abs(x - u->x) + abs(y - u->y), j; if (r > 3 || s->g[b] != G_FLAT) continue; j = unit_at(s, x, y); if (j < 0 || j < CREW) ADD(b); } break;
    case K_BOMB: for (int d = 0; d < 4; d++) for (int k = 2; k < 5; k++) { int x = u->x + DX[d] * k, y = u->y + DY[d] * k; if (in(x, y)) ADD(CELL(x, y)); } break;
    default: break; }
    /* the second thing each of them can do. Bosses cannot be turned, sent to sleep, dragged or carried */
#define TAME(i) (here(&s->u[i]) && !IS_BOSS(s->u[i].k))
#define ADD2(v) ADD((v) | T_TWO)
    int by[4]; for (int d = 0; d < 4; d++) by[d] = in(u->x + DX[d], u->y + DY[d]) ? unit_at(s, u->x + DX[d], u->y + DY[d]) : -1;      /* who stands beside */
    switch (u->k) {
    case K_HARPOON: ADD2(T_HERE); break;
    case K_ANCHOR: for (int i = 0; i < CREW; i++) if (i != c && here(&s->u[i]) && apart(u, &s->u[i]) <= 1 + !!(u->up & U_2A)) { ADD2(T_HERE); break; } break;
    case K_DRUM: case K_SINGER: for (int i = FOE0; i < NU; i++) if (TAME(i) && s->u[i].d >= 0 && apart(u, &s->u[i]) <= 2 + !!(u->up & U_2A)) { ADD2(T_HERE); break; } break;
    case K_DIVER: if (edge(u->x, u->y)) for (int d = 0; d < 4; d++) if (by[d] >= FOE0 && TAME(by[d])) ADD2(CELL(s->u[by[d]].x, s->u[by[d]].y)); break;
    case K_GARDEN: for (int b = 0; b < NCELL; b++) if (s->g[b] != G_FLAT && abs(b % GW - u->x) + abs(b / GW - u->y) <= 3) ADD2(b); break;
    case K_KITE: for (int d = 0; d < 4; d++) { if (by[d] < 0 || s->u[by[d]].k == K_HOOK || IS_BOSS(s->u[by[d]].k)) continue; int x = u->x - DX[d], y = u->y - DY[d]; if (in(x, y) ? s->g[CELL(x, y)] != G_BLOCK && unit_at(s, x, y) < 0 : by[d] >= FOE0) ADD2(CELL(u->x + DX[d], u->y + DY[d])); } break;
    case K_BOMB: for (int d = 0; d < 4; d++) for (int k = 2; k < 4 + !!(u->up & U_2B); k++) { int x = u->x + DX[d] * k, y = u->y + DY[d] * k; if (in(x, y) && s->g[CELL(x, y)] != G_BLOCK && unit_at(s, x, y) < 0) ADD2(CELL(x, y)); } break;
    default: break; }
    return n;
}
static int wayto(const Unit *u, int x, int y) { int dx = x - u->x, dy = y - u->y; return abs(dx) > abs(dy) ? dx > 0 ? RIGHT : LEFT : dy > 0 ? DOWN : UP; }
static void second(State *s, int c, int t, int x, int y, int j) {
    Unit *u = &s->u[c]; int a = (u->up & U_2A) != 0, b = (u->up & U_2B) != 0; u->fl |= F_TWO; ev(E_STRIKE, c, u->x, u->y, x, y, t | T_TWO);
    switch (u->k) {
    case K_HARPOON: case K_ANCHOR: for (int i = 0; i < CREW; i++) { Unit *q = &s->u[i]; if (!here(q) || apart(q, u) > 1 + a || (u->k == K_ANCHOR && i == c)) continue; q->fl |= u->k == K_HARPOON ? F_HELD : F_SAFE; ev(u->k == K_HARPOON ? E_HOLD : E_SAFE, i, q->x, q->y, q->x, q->y, 0); } if (b && u->k == K_HARPOON) for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && apart(&s->u[i], u) == 1) hurt(s, i, 1); break;
    case K_DRUM: case K_SINGER: for (int i = FOE0; i < NU; i++) { Unit *q = &s->u[i]; if (!TAME(i) || q->d < 0 || apart(q, u) > 2 + a) continue; if (u->k == K_SINGER) { q->d = -1; ev(E_SLEEP, i, q->x, q->y, q->x, q->y, 0); if (b) q->fl |= F_OPEN; } else { q->d = (int8_t)((q->d + 2) & 3); ev(E_TURN, i, q->x, q->y, q->x, q->y, q->d); if (b) push(s, i, wayto(u, q->x, q->y), 1); } } break;
    case K_DIVER: fall(s, j); if (b) s->loot = (uint8_t)(s->loot + 2); if (!a) fall(s, c); break;
    case K_GARDEN: if (!b) { if (s->g[t] == G_BLOCK) chip(s, x, y, 9); else gone(s, t), ev(E_GROW, c, x, y, x, y, G_FLAT); } for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && abs(s->u[i].x - x) + abs(s->u[i].y - y) <= 1) hurt(s, i, 1 + a); break;
    case K_KITE: { Unit *q = &s->u[j]; int X = 2 * u->x - x, Y = 2 * u->y - y; ev(E_STEP, j, x, y, X, Y, 0); if (!in(X, Y)) { fall(s, j); break; } q->x = (int8_t)X; q->y = (int8_t)Y; if (a && j >= FOE0) push(s, j, wayto(u, X, Y), 1); if (b && j < CREW && !(q->fl & F_ACTED)) q->fl &= (uint8_t)~(F_MOVED | F_NET); } break;
    case K_BOMB: { int ox = u->x, oy = u->y; ev(E_STEP, c, ox, oy, x, y, 0); u->x = (int8_t)x; u->y = (int8_t)y; for (int k = 0; k < 4; k++) { int X = ox + DX[k], Y = oy + DY[k]; if (!in(X, Y) || (j = unit_at(s, X, Y)) < 0 || j == c) continue; if (a && j >= FOE0) hurt(s, j, 1); if (here(&s->u[j])) push(s, j, k, 1); } } break;
    default: break; }
}
static void hook_free(State *s, int c, int j) {
    Unit *h = &s->u[j]; int x = h->x, y = h->y; h->k = 0; h->hp = 0; ev(E_DIE, j, x, y, x, y, 0); if (s->goal != GOAL_BOSS && !hooks_left(s)) { won(s); return; }
    if (HAS(s, R_FILE)) for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && abs(s->u[i].x - x) + abs(s->u[i].y - y) == 1) hurt(s, i, 2);
    if (c < 0) return; Unit *u = &s->u[c]; if (HAS(s, R_CHARM) && u->hp < u->max) u->hp++, ev(E_HEAL, c, u->x, u->y, 0, 0, 1); if (HAS(s, R_CROWBAR) && !(s->rb & 4)) s->rb |= 4, u->fl &= (uint8_t)~F_ACTED, ev(E_RELIC, 0, 0, 0, 0, 0, R_CROWBAR);
}
void crew_act(State *s, int c, int t) {
    int two = t & T_TWO; t &= T_TWO - 1; s->src = (int8_t)c;
    Unit *u = &s->u[c]; int pw = (u->up & U_1A) ? 1 : 0, sp = (u->up & U_1B) != 0, soft = (u->up & U_SOFT) != 0; u->fl |= F_ACTED | F_MOVED; int x = t < NCELL ? t % GW : u->x, y = t < NCELL ? t / GW : u->y, j = t < NCELL ? unit_at(s, x, y) : -1, d = t >= T_WAY && t < T_HERE ? t - T_WAY : wayto(u, x, y), far = abs(x - u->x) + abs(y - u->y); beat();
    if (!two && j >= 0 && s->u[j].k == K_FOLK && far == 1) { ev(E_PULL, c, u->x, u->y, x, y, 0); ev(E_SAVED, j, x, y, x, y, 0); s->u[j].k = 0; s->u[j].hp = 0; s->saved++; folk_check(s); return; }
    if (!two && j >= 0 && s->u[j].k == K_HOOK && far == 1) { int n = 1; if (s->u[j].hp > 1) n += once(s, R_GLOVES, O_GLOVES); ev(E_PULL, c, u->x, u->y, x, y, n); s->u[j].hp = (int8_t)(s->u[j].hp - n); s->pulled = 1; if (!soft && !once(s, R_STEADY, O_STEADY)) temper(s, 1); if (s->u[j].hp <= 0) hook_free(s, c, j); settle(s); dives(s); return; }
    if (two) second(s, c, t, x, y, j); else { ev(E_STRIKE, c, u->x, u->y, x, y, t);
    switch (u->k) {
    case K_HARPOON: if (j >= 0 && s->u[j].k != K_HOOK) { int b = (d + 2) & 3; if (j >= FOE0) hurt(s, j, 1 + pw); if (here(&s->u[j])) shove(s, j, b, far - 1); if (sp && j >= FOE0 && here(&s->u[j]) && apart(&s->u[j], u) == 1 && !IS_BOSS(s->u[j].k)) { int X = u->x + DX[b], Y = u->y + DY[b]; if (!in(X, Y) || (s->g[CELL(X, Y)] != G_BLOCK && unit_at(s, X, Y) < 0)) { beat(); ev(E_STEP, j, s->u[j].x, s->u[j].y, X, Y, 0); if (in(X, Y)) s->u[j].x = (int8_t)X, s->u[j].y = (int8_t)Y; else fall(s, j); } } } else shove(s, c, d, far - 1); break;
    case K_ANCHOR: if (sp) for (int k = 0; k < 4; k++) { int X = u->x + DX[k], Y = u->y + DY[k], q; if (k == d || !in(X, Y) || (q = unit_at(s, X, Y)) < FOE0) continue; hurt(s, q, 1); if (here(&s->u[q])) push(s, q, k, 2); } if (j >= 0) { if (j >= FOE0) hurt(s, j, 1 + pw); if (here(&s->u[j])) push(s, j, d, 2); } else chip(s, x, y, 9); break;
    case K_DIVER: if (j >= 0) { hurt(s, j, 2 + pw); if (sp && here(&s->u[j])) push(s, j, d, 2); } else chip(s, x, y, 9); break;
    case K_DRUM: s->mv = M_TILT; s->md = (uint8_t)d; s->hard = (uint8_t)pw; if (sp) temper(s, -1); break;
    case K_KITE: { int l[GW], n = 0; for (int k = 3; k; k--) { int X = u->x + DX[d] * k, Y = u->y + DY[d] * k; if (in(X, Y) && (j = unit_at(s, X, Y)) >= 0 && s->u[j].k != K_HOOK) l[n++] = j; } for (int k = 0; k < n; k++) { if (pw && l[k] >= FOE0) hurt(s, l[k], 1); if (here(&s->u[l[k]])) push(s, l[k], d, sp ? 3 : 2); } } break;
    case K_SINGER: temper(s, sp ? -3 : -2); for (int i = 0; i < NU; i++) if (i != c && here(&s->u[i]) && apart(&s->u[i], u) == 1) { if (i < FOE0) { if (s->u[i].k != K_HOOK && s->u[i].hp < s->u[i].max) { s->u[i].hp++; ev(E_HEAL, i, s->u[i].x, s->u[i].y, 0, 0, 1); } } else { if (pw) hurt(s, i, 1); if (here(&s->u[i])) push(s, i, wayto(u, s->u[i].x, s->u[i].y), 1); } } break;
    case K_GARDEN: { int w = 2 + pw + HAS(s, R_SEED); if (j >= 0 || sp) { s->g[t] = G_MOSS; ev(E_GROW, c, x, y, x, y, G_MOSS); if (j < 0) for (int k = 0; k < 4; k++) { int X = x + DX[k], Y = y + DY[k]; if (in(X, Y) && s->g[CELL(X, Y)] == G_FLAT && unit_at(s, X, Y) < 0) { s->g[CELL(X, Y)] = G_BLOCK; s->bh[CELL(X, Y)] = (uint8_t)(w - 1); ev(E_GROW, c, X, Y, X, Y, G_BLOCK); break; } } } else { s->g[t] = G_BLOCK; s->bh[t] = (uint8_t)w; ev(E_GROW, c, x, y, x, y, G_BLOCK); } } break;
    case K_BOMB: if (j >= 0) hurt(s, j, 2 + pw); chip(s, x, y, 9); for (int k = 0; k < 4; k++) { int X = x + DX[k], Y = y + DY[k]; if (in(X, Y) && (j = unit_at(s, X, Y)) >= 0) push(s, j, k, sp ? 2 : 1); } if (!soft) temper(s, 1); break;
    default: break; } }
    settle(s); dives(s);
}
/* ------------------------------------------------------------ the drowned */
int blow(const State *s, int i) { const Unit *u = &s->u[i]; int n = u->k == K_POWDER || u->k == K_ADMIRAL || (IS_BOSS(u->k) && s->tier > 1 && u->k != K_NETQUEEN) ? 2 : u->k == K_NET ? 0 : 1; if (n && (u->up & T_FIERCE)) n++; if (n && u->k != K_BOSUN) for (int j = FOE0; j < NU; j++) if (s->u[j].k == K_BOSUN && here(&s->u[j]) && apart(u, &s->u[j]) == 1) { n++; break; } return n; }
int strikes(const State *s, int i, uint8_t *c) {
    const Unit *u = &s->u[i]; int n = 0, x = u->x, y = u->y, k = u->k; if (!here(u) || u->d < 0) return 0;
    if (k == K_POWDER) { for (int q = 0; q < s->nmk; q++) c[n++] = s->mk[q]; return n; }
    if (k == K_ADMIRAL) { for (int q = -1; q < 2; q++) { int X = x + DX[u->d] + q * DY[u->d], Y = y + DY[u->d] + q * DX[u->d]; if (in(X, Y)) c[n++] = (uint8_t)CELL(X, Y); } return n; }
    if (k == K_BELL || k == K_NETQUEEN) { for (int d = 0; d < 4; d++) for (int q = 1; q < (k == K_BELL ? 2 : 4); q++) { int X = x + DX[d] * q, Y = y + DY[d] * q; if (!in(X, Y)) break; c[n++] = (uint8_t)CELL(X, Y); if (unit_at(s, X, Y) >= 0 || s->g[CELL(X, Y)] == G_BLOCK) break; } return n; }
    int line = HAS(s, R_SEAGLASS) ? 3 : 9, far = k == K_BRUTE ? 3 : k == K_GNAW || k == K_PIPER || k == K_PILE ? 0 : k == K_SPIT || k == K_LURE || k == K_NET || k == K_HOOKMASTER ? line : 1;
    for (int q = 0; q < far; q++) { x += DX[u->d]; y += DY[u->d]; if (!in(x, y)) break; c[n++] = (uint8_t)CELL(x, y); if (unit_at(s, x, y) >= 0 || s->g[CELL(x, y)] == G_BLOCK) break; } return n;
}
/* a blow that lands on nobody lands on the giant, unless moss takes it */
static void sore(State *s, int x, int y) { if (s->g[CELL(x, y)] == G_FLAT) temper(s, 1); }
static void netted(State *s, int j) { if (j < CREW && !(s->guard || (s->u[j].fl & F_SAFE))) s->u[j].fl |= F_NET, ev(E_NETTED, j, s->u[j].x, s->u[j].y, s->u[j].x, s->u[j].y, 0); }
static void strike(State *s, int i) {
    Unit *u = &s->u[i]; int d = u->d, bx = 0, by = 0, j, n = blow(s, i), dn = u->k; if (!here(u) || d < 0) return; uint8_t c[NSTRIKE]; int nc = strikes(s, i, c); s->src = (int8_t)i; beat(); ev(E_STRIKE, i, u->x, u->y, u->x + DX[d], u->y + DY[d], 0);
    if (WIDE(dn)) { int any = 0; for (int q = 0; q < nc; q++) { int x = c[q] % GW, y = c[q] / GW; j = unit_at(s, x, y); if (j == i) continue; if (j >= 0) { any = 1; if (dn == K_NETQUEEN) netted(s, j); hurt(s, j, n); } else chip(s, x, y, 1); } if (!any && nc && dn != K_NETQUEEN) temper(s, 1); return; }
    j = nc ? unit_at(s, c[nc - 1] % GW, c[nc - 1] / GW) : -1; if (nc) bx = c[nc - 1] % GW, by = c[nc - 1] / GW;
    switch (dn) {
    case K_DROWNED: case K_WARDEN: case K_BONES: case K_BOSUN: case K_SHELL: case K_PUFFER: if (!nc) break; if (j >= 0) hurt(s, j, n); else if (s->g[CELL(bx, by)] == G_BLOCK) chip(s, bx, by, 1); else sore(s, bx, by); break;
    case K_BRUTE: for (int k = 0; k < 3; k++) { bx = u->x + DX[d]; by = u->y + DY[d]; beat(); if (!in(bx, by)) { step(s, i, d, 0); return; } j = unit_at(s, bx, by); if (j >= 0) { ev(E_BUMP, i, u->x, u->y, bx, by, 0); hurt(s, j, n); if (here(&s->u[j])) shove(s, j, d, 2); return; } if (s->g[CELL(bx, by)] == G_BLOCK) { chip(s, bx, by, 2); return; } step(s, i, d, 0); } sore(s, u->x, u->y); break;
    case K_SPIT: if (j >= 0) hurt(s, j, n); else if (nc) chip(s, bx, by, 1); break;
    case K_NET: if (j >= 0) netted(s, j); break;
    case K_LURE: case K_HOOKMASTER: if (j >= 0 && s->u[j].k != K_HOOK) { shove(s, j, (d + 2) & 3, abs(bx - u->x) + abs(by - u->y) - 1); if (here(&s->u[j])) hurt(s, j, n); } break;
    case K_GNAW: temper(s, 1); break;
    default: break; }
}
void round_foes(State *s) { for (int i = 0; i < CREW; i++) s->u[i].fl &= (uint8_t)~F_NET; for (int i = FOE0; i < NU && !s->over; i++) { strike(s, i); settle(s); } s->src = -1; dives(s); }
/* ------------------------------------------------------------ the giant */
static void hardy(State *s, Unit *u) { if (s->tier + (s->tide > 2) > 2 && !IS_BOSS(u->k) && u->k != K_PUFFER) u->hp++, u->max++; }      /* in the third act everyone who climbs up has a heart more */
int giant_cells(const State *s, uint8_t *c) {
    int n = 0; switch (s->mv) {
    case M_WASH: for (int b = 0; b < NCELL; b++) { int x = b % GW, y = b / GW; if ((s->md == UP && !y) || (s->md == DOWN && y == GH - 1) || (s->md == LEFT && !x) || (s->md == RIGHT && x == GW - 1)) c[n++] = (uint8_t)b; } break;
    case M_FALL: for (int b = 0; b < NCELL; b++) if (s->g[b] == G_BLOCK) { int x = b % GW + DX[s->md], y = b / GW + DY[s->md]; if (in(x, y)) c[n++] = (uint8_t)CELL(x, y); } break;
    case M_CLAW: for (int y = 0; y < GH; y++) c[n++] = (uint8_t)CELL(s->mc, y); break;
    default: break; } return n;
}
void round_giant(State *s) {
    if (s->over) return; s->src = -1; int8_t way[NU]; uint8_t c[NCELL]; int n = giant_cells(s, c), far = tilt_far(s); beat(); ev(E_GIANT, 0, 0, 0, 0, 0, s->mv); beat();
    switch (s->mv) {
    case M_TILT: for (int i = 0; i < NU; i++) way[i] = (int8_t)s->md; slide(s, way, far); break;
    case M_TOSS: for (int i = 0; i < NU; i++) way[i] = s->u[i].x < GW / 2 ? LEFT : RIGHT; slide(s, way, far - 1); break;
    case M_RIPPLE: for (int i = 0; i < NU; i++) way[i] = ((s->u[i].y & 1) ^ (s->md & 1)) ? LEFT : RIGHT; slide(s, way, far); break;
    case M_WASH: for (int k = 0; k < n; k++) { int j = unit_at(s, c[k] % GW, c[k] / GW); if (j >= 0 && s->u[j].k != K_HOOK && s->u[j].k != K_ANCHOR && !(j < CREW && s->roots) && !foe_up(s, j, T_HEAVY) && !(s->u[j].fl & F_HELD) && s->g[c[k]] != G_MOSS) fall(s, j); } break;
    case M_FALL: { uint8_t was[NCELL]; memcpy(was, s->g, NCELL); for (int b = 0; b < NCELL; b++) if (was[b] == G_BLOCK) { int x = b % GW + DX[s->md], y = b / GW + DY[s->md]; ev(E_BLOCK, 0, b % GW, b / GW, b % GW, b / GW, 0); int bh = s->bh[b]; if (!in(x, y)) { gone(s, b); continue; } int j = unit_at(s, x, y); if (j >= 0) { gone(s, b); hurt(s, j, 2); } else if (was[CELL(x, y)] != G_BLOCK && s->g[CELL(x, y)] != G_BLOCK) { gone(s, b); s->g[CELL(x, y)] = G_BLOCK; s->bh[CELL(x, y)] = (uint8_t)bh; ev(E_GROW, 0, x, y, x, y, G_BLOCK); } } } break;
    case M_CLAW: for (int k = 0; k < n; k++) { int j = unit_at(s, c[k] % GW, c[k] / GW); if (j >= 0) hurt(s, j, 2); chip(s, c[k] % GW, c[k] / GW, 9); } break;
    default: if (s->round > 1 || !HAS(s, R_MILK)) temper(s, -1); break; }
    settle(s); if (s->over) return; if (!s->pulled && !count(s, K_ADMIRAL) && s->goal != GOAL_STORM) temper(s, HAS(s, R_ROPE) ? -2 : -1); s->pulled = s->guard = s->roots = s->hard = 0; beat();
    if (HAS(s, R_SPORES)) for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && s->g[CELL(s->u[i].x, s->u[i].y)] == G_MOSS) hurt(s, i, 1);
    if (HAS(s, R_CLOAK)) for (int i = 0; i < CREW; i++) { Unit *u = &s->u[i]; if (here(u) && u->hp < u->max && s->g[CELL(u->x, u->y)] == G_MOSS && (once(s, R_CLOAK, O_CLOAK1) || once(s, R_CLOAK, O_CLOAK2))) { u->hp++; ev(E_HEAL, i, u->x, u->y, 0, 0, 1); break; } }
    for (int k = 0; k < s->nsp; k++) { int x = s->sp[k] % GW, y = s->sp[k] / GW, j = unit_at(s, x, y); if (j >= 0) { ev(E_NOSPAWN, j, x, y, x, y, 0); if (j >= CREW || !HAS(s, R_CORK)) hurt(s, j, 1); if (s->left && s->goal == GOAL_AMBUSH) s->left--; continue; } if (s->g[s->sp[k]] == G_BLOCK) continue; for (int i = FOE0; i < NU; i++) if (!s->u[i].k) { Unit *u = &s->u[i]; crew_init(u, s->spk[k]); u->x = (int8_t)x; u->y = (int8_t)y; u->fl = F_MOVED; hardy(s, u); if (HAS(s, R_LANTERN) && u->hp > 1) u->hp--; ev(E_SPAWN, i, x, y, x, y, s->spk[k]); if (s->left) s->left--; break; } }
    s->nsp = 0; settle(s); if (s->over) return; if (++s->round > s->limit) { if (s->goal == GOAL_STORM) won(s); else lose(s); }
}
static int foe_pick(State *s) { static const uint8_t T[5][10] = {
    { K_DROWNED, K_DROWNED, K_DROWNED, K_BRUTE, K_DROWNED, K_DROWNED, K_BONES, K_DROWNED, K_DROWNED, K_PUFFER },
    { K_DROWNED, K_DROWNED, K_BRUTE, K_SPIT, K_GNAW, K_BONES, K_SPIT, K_PUFFER, K_DROWNED, K_NET },
    { K_DROWNED, K_BRUTE, K_SPIT, K_GNAW, K_LURE, K_WARDEN, K_BONES, K_PUFFER, K_SHELL, K_NET },
    { K_BOSUN, K_BRUTE, K_SPIT, K_GNAW, K_LURE, K_WARDEN, K_BONES, K_PIPER, K_SHELL, K_NET },
    { K_BOSUN, K_BRUTE, K_SPIT, K_LURE, K_BONES, K_WARDEN, K_BRUTE, K_PIPER, K_SHELL, K_PUFFER } };
    for (int t = 0; ; t++) { int k = T[s->tier > 4 ? 4 : s->tier][ri(s, 10)]; if (t < 9 && (((k == K_PIPER || k == K_BOSUN || k == K_GNAW) && count(s, k)) || (k == K_WARDEN && !hooks_left(s)))) continue; return k; } }
static void foe_think(State *s, int i) {
    Unit *u = &s->u[i]; if (u->k == K_PILE) { int8_t x = u->x, y = u->y; uint8_t up = u->up; crew_init(u, K_BONES); u->hp = 1; u->x = x; u->y = y; u->up = up; ev(E_KIND, i, x, y, x, y, K_BONES); }
    int8_t dist[NCELL]; int best = -9999, bc = CELL(u->x, u->y), bd = -1, ox = u->x, oy = u->y, shy = u->k == K_GNAW || u->k == K_PIPER || u->k == K_POWDER; u->fl = 0; if (u->k == K_POWDER) s->nmk = 0; reach(s, i, dist); int ways = shy || u->k == K_BELL || u->k == K_NETQUEEN ? 1 : 4;
    for (int b = 0; b < NCELL; b++) { if (dist[b] < 0) continue; u->x = (int8_t)(b % GW); u->y = (int8_t)(b / GW); int near = 99, base = ri(s, 4); for (int j = 0; j < FOE0; j++) if (here(&s->u[j]) && s->u[j].k != K_HOOK) { int q = apart(&s->u[j], u); if (q < near) near = q; } base -= shy ? -near : near; if (s->nsp && b == s->sp[0]) base -= 6; if (IS_BOSS(u->k) && edge(u->x, u->y)) base -= 5;
        if (u->k == K_WARDEN) for (int h = HOOK0; h < FOE0; h++) if (s->u[h].k == K_HOOK && here(&s->u[h]) && apart(&s->u[h], u) == 1) base += 14;
        for (int d = 0; d < ways; d++) { int v = base; u->d = (int8_t)d; if (!shy) { uint8_t c[NSTRIKE]; int n = strikes(s, i, c), j = -1; for (int q = WIDE(u->k) ? 0 : n - 1; q >= 0 && q < n; q++) { j = unit_at(s, c[q] % GW, c[q] / GW); if (j >= 0 && j < FOE0 && s->u[j].k != K_HOOK) v += 22 - s->u[j].hp * 2 - (j >= CREW) * 4; else if (j >= FOE0) v -= 12; } if (u->k == K_BRUTE && j < 0 && n < 3 && !(n && s->g[c[n - 1]] == G_BLOCK)) v -= 30; } if (v > best) best = v, bc = b, bd = d; } }
    u->x = (int8_t)ox; u->y = (int8_t)oy; u->d = (int8_t)bd; if (bc != CELL(ox, oy)) { beat(); ev(E_WALK, i, ox, oy, bc % GW, bc / GW, 0); u->x = (int8_t)(bc % GW); u->y = (int8_t)(bc / GW); }
    if (u->k == K_POWDER) for (int t = 0, j = ri(s, CREW); t < 12 && s->nmk < 3; t++, j = (j + 1) % CREW) { if (!here(&s->u[j])) continue; int x = s->u[j].x, y = s->u[j].y, d = ri(s, 6), c, dup = 0; if (d < 4) x += DX[d], y += DY[d]; if (!in(x, y)) continue; c = CELL(x, y); if (c == CELL(u->x, u->y) || s->g[c] == G_BLOCK) continue; for (int q = 0; q < s->nmk; q++) dup |= s->mk[q] == c; if (!dup) s->mk[s->nmk++] = (uint8_t)c; }
}
static void giant_think(State *s) {
    static const uint8_t T[NGIANT][6] = { { M_TILT, M_WASH, M_TILT, M_WASH, M_REST, M_TILT }, { M_TILT, M_TOSS, M_TOSS, M_TILT, M_REST, M_TILT }, { M_TILT, M_FALL, M_TILT, M_FALL, M_REST, M_REST }, { M_RIPPLE, M_TILT, M_RIPPLE, M_WASH, M_REST, M_RIPPLE }, { M_CLAW, M_TILT, M_CLAW, M_TILT, M_REST, M_CLAW }, { M_TILT, M_CLAW, M_FALL, M_WASH, M_RIPPLE, M_TOSS }, { M_TILT, M_WASH, M_TILT, M_WASH, M_REST, M_TILT } };
    int was = s->mv, m; for (int t = 0; ; t++) { m = T[s->giant][ri(s, 6)]; if (m == M_REST && (was == M_REST || s->goal == GOAL_STORM || s->temper > 3 || s->round < 2)) continue; if (m == was && m != M_TILT && t < 3) continue; break; } s->mv = (uint8_t)m; s->md = (uint8_t)(s->giant == CRAB && m == M_TILT ? (ri(s, 2) ? LEFT : RIGHT) : ri(s, 4)); s->mc = 0;
    if (m == M_CLAW) { int j = ri(s, CREW); for (int k = 0; k < CREW; k++, j = (j + 1) % CREW) if (here(&s->u[j])) break; int c = s->u[j].x + ri(s, 3) - 1; s->mc = (uint8_t)(c < 0 ? 0 : c > GW - 1 ? GW - 1 : c); }
}
static int spot(State *s) {      /* where one could climb up: by a hook, by the boss, or over the side */
    int x, y; if (s->goal == GOAL_BOSS) { for (int i = FOE0; i < NU; i++) if (IS_BOSS(s->u[i].k) && here(&s->u[i])) { int d = ri(s, 4), n = 1 + ri(s, 2); x = s->u[i].x + DX[d] * n; y = s->u[i].y + DY[d] * n; return in(x, y) ? CELL(x, y) : -1; } return -1; }
    if (s->goal == GOAL_HOOKS || s->goal == GOAL_GREAT) { int h = HOOK0 + ri(s, NHOOK), d = ri(s, 4); if (!here(&s->u[h])) return -1; x = s->u[h].x + DX[d]; y = s->u[h].y + DY[d]; return in(x, y) ? CELL(x, y) : -1; }
    x = ri(s, NCELL); return edge(x % GW, x / GW) ? x : -1;
}
static void spawn_think(State *s) {
    int n = 0, foes = foes_left(s), want = 2 * (s->tier > 1) + (s->tide > 1) + 1, cap = 4 + (s->tier > 1) + (s->tier + 1) / 2 + (s->tide > 2); s->nsp = 0; if (s->round >= s->limit) return;
    if (s->goal == GOAL_BOSS) want = 1 + (s->tier > 1) + (s->tide > 1) + count(s, K_BELL), cap = 5 + (s->tier > 1) + (s->tide > 2); if (s->goal == GOAL_STORM) want++, cap += 2; if (s->goal == GOAL_RESCUE) want++; if (s->goal == GOAL_AMBUSH) want = 2 + (s->tier > 1), want = s->left < want ? s->left : want, cap += 2;
    for (int t = 0; t < 60 && n < want && n < 4 && foes + n < cap; t++) { int c = spot(s), dup = 0; if (c < 0 || s->g[c] == G_BLOCK || unit_at(s, c % GW, c / GW) >= 0) continue; for (int q = 0; q < n; q++) dup |= s->sp[q] == c; if (dup) continue; s->sp[n] = (int8_t)c; s->spk[n++] = (int8_t)foe_pick(s); } s->nsp = (uint8_t)n;
}
static void plant(State *s, const Unit *u) { int c = -1, bd = 99; for (int b = 0; b < NCELL; b++) { int x = b % GW, y = b / GW, q = abs(x - u->x) + abs(y - u->y) + ri(s, 3); if (s->g[b] != G_FLAT || unit_at(s, x, y) >= 0 || q >= bd) continue; bd = q; c = b; } if (c < 0) return; for (int i = HOOK0; i < FOE0; i++) if (!s->u[i].k) { Unit *h = &s->u[i]; crew_init(h, K_HOOK); h->x = (int8_t)(c % GW); h->y = (int8_t)(c / GW); beat(); ev(E_PLANT, i, h->x, h->y, h->x, h->y, 0); return; } }
void round_next(State *s) {
    if (s->over) return; beat(); s->rb = 0; for (int i = 0; i < NU; i++) { Unit *u = &s->u[i]; if (i < CREW) { u->fl &= (uint8_t)~(F_MOVED | F_ACTED | F_HELD | F_SAFE | F_TWO); if (u->fl & F_NET) u->fl |= F_MOVED; } if ((u->fl & F_OVER) && u->hp > 0) { int bx = -1, by = 0, bd = 999; for (int b = 0; b < NCELL; b++) { int x = b % GW, y = b / GW, q = i < CREW ? abs(x - u->x) + abs(y - u->y) : abs(2 * x - GW + 1) + abs(2 * y - GH + 1); if ((edge(x, y) || i >= FOE0) && s->g[b] != G_BLOCK && unit_at(s, x, y) < 0 && q < bd) bd = q, bx = x, by = y; } if (bx >= 0) { u->x = (int8_t)bx; u->y = (int8_t)by; u->fl &= (uint8_t)~(F_OVER | F_NET); if (i < CREW) u->fl &= (uint8_t)~F_MOVED; ev(E_BACK, i, bx, by, bx, by, 0); } } }
    for (int i = FOE0; i < NU; i++) if (s->u[i].k == K_HOOKMASTER && here(&s->u[i]) && !hooks_left(s) && ++s->bt > 1) { s->bt = 0; plant(s, &s->u[i]); if (s->tier > 1 || s->tide > 1) plant(s, &s->u[i]); }
    giant_think(s); for (int i = FOE0; i < NU; i++) if (here(&s->u[i])) foe_think(s, i); spawn_think(s);
}
void herd_call(State *s, int g, int way) {
    if (!once(s, R_HORN, O_HORN)) s->herd &= (uint8_t)~(1u << g); s->src = -1; beat(); ev(E_CALL, 0, 0, 0, 0, 0, g); beat(); if (HAS(s, R_TOOTH)) temper(s, -1); if (HAS(s, R_HERDBELL)) for (int i = FOE0; i < NU; i++) hurt(s, i, 1);
    switch (g) { case WHALE: { int8_t w[NU]; for (int i = 0; i < NU; i++) w[i] = (int8_t)(i < FOE0 ? -1 : way); slide(s, w, 2); } break; case STAG: s->roots = 1; break; case TORTOISE: s->guard = 1; break; case MANTA: s->mv = M_REST; break;
    case CRAB: { int b = -1; for (int i = HOOK0; i < FOE0; i++) if (s->u[i].k == K_HOOK && here(&s->u[i]) && (b < 0 || s->u[i].hp > s->u[b].hp)) b = i; if (b >= 0) { Unit *u = &s->u[b]; ev(E_PULL, b, u->x, u->y, u->x, u->y, 1); s->pulled = 1; if (--u->hp <= 0) hook_free(s, -1, b); break; } for (int i = FOE0; i < NU; i++) if (here(&s->u[i]) && (b < 0 || s->u[i].hp > s->u[b].hp)) b = i; if (b >= 0) hurt(s, b, 2); } break; default: break; }
    settle(s);
}
/* ------------------------------------------------------------ a new back to climb */
static int giant_goal(int g) { return g == GOAL_HOOKS || g == GOAL_GREAT; }
void battle_make(State *s, const Setup *S, const Unit *crew, uint32_t seed) {
    static const uint8_t HOOKS[5] = { 3, 3, 4, 4, 5 }, TOUGH[5] = { 1, 2, 3, 4, 5 }, FOES[5] = { 3, 4, 4, 5, 5 }, LIM[5] = { 7, 7, 8, 8, 9 }, GLIM[NGOAL] = { 0, 6, 5, 8, 9, 9 }; int giant = S->giant, tier = S->tier, tide = S->tide, goal = S->goal; uint32_t r = seed ? seed : 1; const State *z = s; (void)z;
    for (int tries = 0; ; tries++) {
        memset(s, 0, sizeof *s); s->rel = S->rel; s->herd = S->herd; s->rng = r; s->giant = (uint8_t)giant; s->tier = (uint8_t)tier; s->tide = (uint8_t)tide; s->goal = (uint8_t)goal; s->boss = S->boss; s->elite = S->elite; s->src = -1; s->round = 1; s->limit = (uint8_t)((giant_goal(goal) && goal == GOAL_HOOKS ? LIM[tier] : GLIM[goal]) + (goal != GOAL_STORM && HAS(s, R_GLASS))); s->temper = (uint8_t)(tier > 1); for (int i = 0; i < 9; i++) ri(s, 2);
        int land = giant == LAND, great = goal == GOAL_GREAT; for (int i = 0; i < CREW; i++) { s->u[i] = crew[i]; s->u[i].fl = 0; s->u[i].d = -1; } int nb = (giant == TORTOISE ? 8 : giant == MANTA || giant == BOAT ? 3 : 5) + ri(s, 2), nm = 6 + ri(s, 3) - (giant == BOAT) * 3 + HAS(s, R_MOSSBAG) * 5; uint8_t used[NCELL] = { 0 };
        int cx = 1 + ri(s, 4), cy = 2 + ri(s, 2); for (int i = 0, k = 0; i < CREW; i++) { if (s->u[i].hp <= 0) continue; static const int8_t OX[4] = { 0, 2, 1, 1 }, OY[4] = { 0, 0, 1, 1 }; s->u[i].x = (int8_t)(cx + OX[k]); s->u[i].y = (int8_t)(cy + OY[k] - 0); used[CELL(cx + OX[k], cy + OY[k])] = 1; k++; }
        for (int i = 0; i < nb; ) { int b = ri(s, NCELL); if (used[b]) continue; used[b] = 1; s->g[b] = G_BLOCK; s->bh[b] = (uint8_t)(2 + HAS(s, R_SEED)); i++; }
        int nh = goal == GOAL_HOOKS || land ? HOOKS[tier] : goal == GOAL_RESCUE ? 5 : great ? 1 : S->boss == K_HOOKMASTER ? 2 : 0, ok = 1; for (int i = 0, t = 0; i < nh; ) { if (++t > 300) { ok = 0; break; } int b = ri(s, NCELL), x = b % GW, y = b / GW; if (used[b] || abs(x - cx - 1) + abs(y - cy) < (goal == GOAL_RESCUE ? 4 : 3) || (great && edge(x, y))) continue; int near = 0; for (int j = 0; j < i; j++) near |= abs(s->u[HOOK0 + j].x - x) + abs(s->u[HOOK0 + j].y - y) < (goal == GOAL_RESCUE ? 2 : 3); if (near) continue; used[b] = 1; Unit *u = &s->u[HOOK0 + i]; crew_init(u, goal == GOAL_RESCUE ? K_FOLK : K_HOOK); u->x = (int8_t)x; u->y = (int8_t)y; if (goal == GOAL_HOOKS && i < TOUGH[tier] + (tide > 3)) u->hp = u->max = 2; if (land && i < 2 + tide) u->hp = u->max = 2; if (great) u->hp = u->max = (int8_t)(6 + (tier > 1) + (tide > 2)); i++; }
        for (int i = 0; i < nm; i++) { int b = ri(s, NCELL); if (s->g[b] == G_FLAT) s->g[b] = G_MOSS; }
        int nf = FOES[tier] + (tide > 0) + S->elite - (goal == GOAL_BOSS), nw = great ? 2 : 0; for (int i = 0, t = 0; i < nf && ok; ) { if (++t > 400) { ok = 0; break; } int b = ri(s, NCELL), x = b % GW, y = b / GW, bs = !i && S->boss; if (used[b] || abs(x - cx - 1) + abs(y - cy) < 3 || (bs && edge(x, y)) || (i < nw && apart(&(Unit){ .x = (int8_t)x, .y = (int8_t)y }, &s->u[HOOK0]) != 1)) continue; used[b] = 1; Unit *u = &s->u[FOE0 + i]; crew_init(u, bs ? S->boss : i < nw ? K_WARDEN : foe_pick(s)); u->x = (int8_t)x; u->y = (int8_t)y; hardy(s, u); if (bs && tide > 1) u->hp = u->max = (int8_t)(u->max + 2);
            if (S->elite && i < 2 + (tier > 1) && u->k != K_PUFFER) { int q; do q = ri(s, NTRAIT); while (((1 << q) == T_ARMOUR && u->k == K_SHELL) || ((1 << q) == T_FIERCE && !blow(s, FOE0 + i)) || ((1 << q) == T_SPLIT && u->k == K_BONES)); u->up = (uint8_t)(1 << q); u->hp++; u->max++; } i++; }
        if (goal == GOAL_AMBUSH) s->left = (uint8_t)(5 + tier + (tier > 0) + (tide > 1));
        /* every hook must be within walking reach */
        uint8_t q[NCELL], seen[NCELL] = { 0 }; int h = 0, n = 0; q[n++] = (uint8_t)CELL(cx, cy); seen[q[0]] = 1; while (h < n) { int a = q[h++]; for (int d = 0; d < 4; d++) { int x = a % GW + DX[d], y = a / GW + DY[d]; if (!in(x, y)) continue; int b = CELL(x, y); if (seen[b]) continue; seen[b] = 1; if (s->g[b] != G_BLOCK) { int j = unit_at(s, x, y); if (j < 0 || s->u[j].k != K_HOOK) q[n++] = (uint8_t)b; } } }
        for (int i = HOOK0; i < FOE0; i++) if (s->u[i].k && !seen[CELL(s->u[i].x, s->u[i].y)]) ok = 0; r = s->rng; if (ok) break; }
    round_next(s); if (HAS(s, R_MILK)) s->mv = M_REST; if (HAS(s, R_BAIT)) for (int i = FOE0; i < NU; i++) if (s->u[i].k && !IS_BOSS(s->u[i].k)) s->u[i].d = -1;
}
/* ------------------------------------------------------------ the chart: days go left to right */
void chart_make(uint32_t seed, int act, Chart *c) {
    uint32_t r = (seed + (uint32_t)act * 7717u) ^ 0x9E3779B9u; for (int i = 0; i < 6; i++) rnd(&r); memset(c, 0, sizeof *c); uint8_t bag[5] = { 0, 1, 2, 3, 4 }; for (int i = 4; i > 0; i--) { int j = (int)(rnd(&r) % (uint32_t)(i + 1)); uint8_t t = bag[i]; bag[i] = bag[j]; bag[j] = t; } int nb = 5, v = (int)(rnd(&r) % 3), chest = (int)(rnd(&r) % 3), el = (int)(rnd(&r) % 3), g0 = act ? (int)(rnd(&r) % 4) : 0;
    c->boss = (uint8_t)(act == 0 ? K_HOOKMASTER + rnd(&r) % 2 : act == 1 ? K_NETQUEEN + rnd(&r) % 2 : K_ADMIRAL);
    for (int x = 0; x < COLS; x++) for (int y = 0; y < LANES; y++) { int k = 0, w = 0; if (x == COLS - 1) { if (y == 1) k = act == ACTS - 1 ? N_LAND : N_BOSS; } else if (x == 0) k = N_GIANT; else if (x == 2) k = y == el ? N_ELITE : N_GIANT; else if (x == 3) k = y == v ? N_VILLAGE : y == (v + 1) % 3 && chest ? N_CHEST : rnd(&r) & 1 ? N_ISLE : N_SEA; else { int q = (int)(rnd(&r) % 8); k = y == chest ? (q & 1 ? N_CHEST : N_AMBUSH) : q < 2 ? N_VILLAGE : q < 5 ? N_SEA : N_ISLE; }
        if (k == N_GIANT || k == N_ELITE || k == N_BOSS) { if (!nb) nb = 5; w = bag[--nb]; int gl = k == N_BOSS ? GOAL_BOSS : (g0++) & 3; if (k == N_ELITE && gl == GOAL_RESCUE) gl = GOAL_HOOKS; w |= gl << 4; } else if (k == N_LAND) w = LAND | GOAL_HOOKS << 4; else if (k == N_AMBUSH) w = BOAT | GOAL_AMBUSH << 4; else if (k) w = (int)(rnd(&r) % 200); c->kind[x][y] = (uint8_t)k; c->what[x][y] = (uint8_t)w; }
    for (int x = 0; x + 1 < COLS; x++) for (int y = 0; y < LANES; y++) { if (x == COLS - 2) { c->edge[x][y] = 2; continue; } int e = 1 << y; if (y == 1) e |= rnd(&r) & 1 ? 1 : 4; else if (rnd(&r) % 5 < 3) e |= 2; c->edge[x][y] = (uint8_t)e; }
}
void stop_setup(const Chart *c, int act, int col, int lane, Setup *b) { static const uint8_t T[ACTS][COLS] = { { 0, 0, 1, 1, 1 }, { 2, 2, 2, 2, 2 }, { 3, 3, 3, 3, 4 } }; int k = c->kind[col][lane], w = c->what[col][lane]; b->giant = (uint8_t)W_GIANT(w); b->goal = (uint8_t)W_GOAL(w); b->tier = T[act][col]; b->elite = k == N_ELITE; b->boss = k == N_BOSS || k == N_LAND ? c->boss : 0; }
