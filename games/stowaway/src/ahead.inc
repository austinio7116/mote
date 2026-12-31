/* Desk builds only, BW_AUTO=3: hands that look ahead. The deck runs the same way twice from the same moment, so every so often the whole state of the game is kept,
 * several ways to go on are played out for two or three seconds, and the best of them is the one that is played for real. It has no other help. */
#ifndef __linux__
static int s_sim; static void ahead(float dt) { (void)dt; } static void ahead_tick(void) { } static void ahead_play(int first) { (void)first; } static int ahead_goal(void) { return 0; }
#else
#include <link.h>
#include <stdlib.h>
#define NSEG 5
typedef struct { int16_t n; int8_t mx, my, jump, whip, rope; } Seg;
typedef struct { Seg s[NSEG]; int n; } Way;
#define LMAX 900000
static struct Look { struct { uint8_t *at; size_t n; } part[4]; int parts; uint8_t *keep; uint32_t rng; Way now; int left, sims, tried[2], lost, hurts; uint8_t done[NITEM]; int deck, decision, saidhp; } *LK;
static int s_aut, s_sim, s_segi, s_segf; static float s_lookdt;
static uint32_t l_rnd(uint32_t n) { LK->rng = LK->rng * 1664525u + 1013904223u; return (LK->rng >> 8) % n; }
static int l_part(struct dl_phdr_info *in_, size_t sz, void *me) {
    (void)sz; uintptr_t want = (uintptr_t)&s_item, a = 0, b = 0, ra = 0, rb = 0; for (int i = 0; i < in_->dlpi_phnum; i++) { const ElfW(Phdr) *p = &in_->dlpi_phdr[i]; uintptr_t s = in_->dlpi_addr + p->p_vaddr; if (p->p_type == PT_LOAD && p->p_flags & PF_W && want >= s && want < s + p->p_memsz) { a = s; b = s + p->p_memsz; } if (p->p_type == PT_GNU_RELRO) { ra = s; rb = (s + p->p_memsz + 4095) & ~(uintptr_t)4095; } }
    if (!a) return 0; if (ra && rb > a) a = rb; (void)me; LK->part[0].at = (uint8_t *)a; LK->part[0].n = b - a; LK->parts = 1; return 1;
}
static void l_save(void) { memcpy(LK->keep, LK->part[0].at, LK->part[0].n); } static void l_load(void) { memcpy(LK->part[0].at, LK->keep, LK->part[0].n); }
static int no_weapon(int g) { return g == G_SWAP || g == G_WARP || g == G_SHRINK || g == G_RINGS || g == G_HOOK; }
static void g_update(float dt);
/* the hands: the way that is being played, and when it is over the route finder's */
static void ahead_play(int first) {
    if (s_deck >= LAST) { static int n; n++; in.mx = in.my = 0; in.up = 0; in.jump = h.vy < 0; if (h.x < 27 * T && n > 420) { in.mx = 1; if (h.ground && solid(cellof(h.x + 9), cellof(h.y - 6))) { h.want = .1f; in.jump = 1; } } if (n > 2100) leave(5); return; }      /* home: a walk among the ones that were saved */
    if (s_segi < LK->now.n) { const Seg *q = &LK->now.s[s_segi]; if (s_segf <= 0 && first) s_segf = q->n; in.mx = q->mx; in.my = q->my; in.up = 0; in.jump = q->jump; if (first && s_segf == q->n) { if (q->jump) h.want = .12f; if (q->whip) { if (q->mx) h.face = q->mx; use_hand(); } if (q->rope) use_rope(); } return; }
    bot_play();
}
static void ahead_tick(void) { if (s_segi < LK->now.n && s_segf > 0 && --s_segf <= 0) { s_segi++; s_segf = 0; if (s_segi >= LK->now.n) { s_wayn = s_wayi = 0; s_botwait = 0; } } }
static float l_far(void) { return s_wayi < s_wayn ? s_wayn - s_wayi : 0; }
static int l_hearts(void) { return h.hearts * 1 + (s_bub > 0 ? 0 : 0); }
/* BW_HUNT=1: it looks for the Stretched on the deck, and fights it */
static int l_hunt(void) { static int on = -1; if (on < 0) on = getenv("BW_HUNT") != 0; return on && s_th.m && s_th.m->kind == THREAD && s_th.m->state != TH_DIE && fabsf(s_th.m->x - h.x) < 130 && h.y > s_th.m->y - s_th.m->vx - 6 && h.y < s_th.m->y + 6; }
static float l_thread(void) { if (!l_hunt()) return 0; const Item *m = s_th.m; const float d = fabsf(m->x - h.x); return (m->state == TH_DOWN || m->state == TH_STUCK || m->state == TH_DRAG ? 25 - d * .3f : 0) - fmaxf(0, d - 50) * .2f; }
/* how good a place this is in one of the great fights, besides the blows struck */
static float l_fight(void) {
    if (!is_boss(s_deck) || s_boss.hp <= 0 || !s_boss.m) return 0; Item *m = s_boss.m; float d = fabsf(m->x - h.x), v = 0; switch (s_boss.kind) {
    case HORN: v = m->state == 3 ? 60 + m->t * 14 - d * .12f : s_g.six.pk ? 12 - fabsf(s_g.six.px - h.x) * .08f : 0; break; case LANTERN: { if (m->state) { v = m->state == 3 ? 20 - d * .1f : 0; break; } float b = 999; for (int i = 0; i < 4; i++) if (!two_up(i) == (s_g.two.swap < 2.6f) && fabsf(two_trap(i) - h.x) < b) b = fabsf(two_trap(i) - h.x); v = -b * .12f; break; }
    case LOADER: { if (m->state == 6) { v = 60 + m->t * 14 - d * .15f; break; } float b = 200; for (int i = 0; i < NITEM; i++) if (s_item[i].kind == KEG) b = fminf(b, fabsf(s_item[i].x - h.x)); v = -b * .1f; if (m->state == 1 || m->state == 2) for (int i = 0; i < NITEM; i++) if (s_item[i].kind == KEG && fabsf(s_item[i].x - m->x) < 14) v += 12; break; }
    case WORM: { v = -fmaxf(h.y, 6 * T) * .25f; if (h.y > m->y - 4) v -= 30; if (!s_g.up.top) break; float b = 160; for (int i = 0; i < NITEM; i++) if (s_item[i].kind == KEG && s_item[i].state == 0) b = fminf(b, fabsf(s_item[i].x + (s_item[i].x < MIDX ? -12 : 12) - h.x)); v -= b * .08f; break; } case QUEEN: if (m->state == 5) { v = 30 - d * .1f; break; } { float b = 999; for (int i = 0; i < 4; i++) { v += s_g.ship.pull[i] * 45; if (s_g.ship.pull[i] < 1) b = fminf(b, fabsf(PLUGX(i) - h.x) + fabsf(PLUGY(i) + 13 - h.y) * .6f); } v -= b * .08f; } break; } return v;
}
/* how well it went */
static float l_try(const Way *w, int frames, float *blow) {
    LK->now = *w; s_segi = s_segf = 0; const int hunt = l_hunt(), th0 = s_th.hp; const float thv = l_thread(); int hearts = l_hearts(), hp = s_boss.m ? s_boss.hp : 0, deck = s_deck, gems = s_coins, lay = s_lay; float x0 = h.x, y0 = h.y, fight0 = l_fight(), far0 = l_far(), hurt = 0; int f = 0, last = hearts, items = 0; for (int i = 0; i < NITEM; i++) items += s_item[i].kind == BIG || s_item[i].kind == PET || s_item[i].kind == GEAR || s_item[i].kind == MEDKIT || s_item[i].kind == CASE; LK->sims++;
    for (; f < frames; f++) { g_update(s_lookdt); if (l_hearts() < last) hurt += (last - l_hearts()) * (1.f + .5f * (frames - f) / frames); last = l_hearts(); if (h.state == OUT || s_scene != PLAY) { hurt += 12; break; } if (s_build || s_deck != deck || s_go == 2 || h.state == ENTER) break; }
    if (blow) *blow = hurt; float v = -100 * hurt; if (h.state == OUT || s_scene != PLAY) return v; if (s_build || s_deck != deck || s_go == 2 || h.state == ENTER) return v + 60 - f * .1f;
    int it = 0; for (int i = 0; i < NITEM; i++) it += s_item[i].kind == BIG || s_item[i].kind == PET || s_item[i].kind == GEAR || s_item[i].kind == MEDKIT || s_item[i].kind == CASE; if (is_boss(s_deck) && hp > 0) v += (hp - (s_boss.m ? s_boss.hp : 0)) * 30 + l_fight() - fight0; else { v += (items - it) * 9 + (s_coins - gems) * .3f; if (s_wayn) v += (far0 > 0 && lay == s_lay ? far0 - l_far() : 4) * 1.f; v += (fabsf(h.x - x0) + fabsf(h.y - y0)) * .02f; }
    if (hunt) v = -100 * hurt + (th0 - s_th.hp) * 60 + (s_th.hp > 0 ? l_thread() - thv : 0); if (h.state == FREE && !h.ground && h.vy > 200) v -= 5; return v;
}
static void l_ways(Way *w, int k) {
    memset(w, 0, sizeof *w); if (!k) return; static const int8_t W[][5] = { { 10, 0, 0, 0, 0 }, { 24, 0, 0, 0, 0 }, { 12, 1, 0, 0, 0 }, { 12, -1, 0, 0, 0 }, { 18, 1, 0, 1, 0 }, { 18, -1, 0, 1, 0 }, { 18, 0, 0, 1, 0 }, { 8, 1, 0, 0, 1 }, { 8, -1, 0, 0, 1 }, { 20, 0, 1, 0, 0 }, { 45, 0, 0, 0, 0 } };
    if (k <= 11) { const int8_t *q = W[k - 1]; w->n = 1; w->s[0] = (Seg){ q[0], q[1], q[2], q[3], q[4], 0 }; return; }
    w->n = 1 + (int)l_rnd(4); for (int i = 0; i < w->n; i++) { Seg *q = &w->s[i]; q->n = (int16_t)(3 + l_rnd(20)); q->mx = (int8_t)(l_rnd(5) < 2 ? -1 : l_rnd(5) < 3 ? 1 : 0); q->jump = l_rnd(5) < 2; q->my = (int8_t)(q->jump ? 0 : l_rnd(9) == 0 ? 1 : l_rnd(9) == 0 ? -1 : 0); q->whip = l_rnd(4) == 0; }
}
/* once a frame, before the frame is played */
static void ahead(float dt) {
    if (!LK) { LK = calloc(1, sizeof *LK); s_aut = 3; LK->rng = getenv("BW_LUCK") ? (uint32_t)atoi(getenv("BW_LUCK")) : 7; dl_iterate_phdr(l_part, 0); LK->keep = malloc(LK->part[0].n); LK->deck = -1; fprintf(stderr, "ahead: %zu bytes of state\n", LK->part[0].n); }
    if (s_sim || s_build || s_scene != PLAY || s_go || h.state == OUT || h.state == ENTER || s_won || s_menu) return; if (s_deck != LK->deck) { LK->deck = s_deck; memset(LK->done, 0, sizeof LK->done); LK->left = 0; }
    if (s_deck >= LAST || LK->left-- > 0) return; s_lookdt = dt; int boss = (is_boss(s_deck) && s_boss.hp > 0) || l_hunt(); if (h.ground && h.state == FREE && no_weapon(s_tool)) { for (int k = 0; k <= BELTS && no_weapon(s_tool); k++) belt_order(1, -1); s_swapt = .6f; if (boss && no_weapon(s_tool)) put_down(); } int deep = boss ? 80 : 75, most = boss ? 90 : 70; struct Look *me = LK; Way way, best; float v, top = -1e9f, blow, bestblow = 0; memset(&best, 0, sizeof best);
    int segi = s_segi, segf = s_segf; Way rest; memset(&rest, 0, sizeof rest); if (segi < LK->now.n) { for (int i = segi; i < LK->now.n; i++) rest.s[rest.n++] = LK->now.s[i]; if (segf > 0) rest.s[0].n = (int16_t)segf; }      /* what was meant to come next counts as a way too */
    int left0 = 0; l_save(); int hard = 0, use = 0; for (int k = -1; k < most; k++) { if (k < 0) { if (!rest.n) continue; way = rest; } else l_ways(&way, k); s_sim = 1; v = l_try(&way, deep, &blow); if (k == 0) v += 1; l_load(); LK = me; if (v > top) { top = v; best = way; bestblow = blow; use = k; } if (k == 0 && blow <= 0 && v > 3) break; if (k >= 0) hard = 1; if (k > 24 && bestblow <= 0 && top > (boss ? 18 : 6)) break; }
    (void)left0; LK->now = best; s_segi = s_segf = 0; LK->left = hard ? boss ? 9 : 14 : 24; if (!use && !hard) { if (boss) LK->left = 14; } LK->decision++; if (bestblow > 0) LK->lost++;
}
/* what to go for on a deck: the treasures it can get to, nearest first, and then the way out */
static int ahead_goal(void) {
    int here = LAY * NCELL + cellof(h.y - 1) * MW + cellof(h.x), best = -1, bd = 9999, bi = -1; static float since; static int deck = -1; if (deck != s_deck) { deck = s_deck; since = s_runt; } float stay = getenv("BW_LONG") ? (float)atof(getenv("BW_LONG")) : 55; if (s_runt - since > stay && !LAY) return bot_exit(); reach(here); if (getenv("BW_HUNT")) for (int i = 0; i < NITEM; i++) if (s_item[i].kind == THREAD) for (int q = 3; q < 9; q++) for (int s = -1; s < 2; s += 2) { const int g = (cellof(s_item[i].y + 2) - 1) * MW + cellof(s_item[i].x) + s * q; if (g != here && BIT(s_seen, g)) return g; } for (int i = 0; i < NITEM; i++) { const Item *m = &s_item[i]; int k = m->kind, w = k == PET ? 60 : k == GEAR ? 40 : k == CASE ? 40 : k == MEDKIT ? 40 : k == BIG ? 24 : k == CARD ? 40 : k == MOREB || k == MORER ? 10 : k == FIELD && !m->dir && s_find.card == 3 && !m->state ? 50 : 0; if (!w || m->lay != s_lay || LK->done[i] > 2) continue; if (k == GEAR && ((is_tool(m->dir) && tools() >= slots()) || (is_pack(m->dir) && s_pack >= 0))) continue; int gx = cellof(m->x), gy = cellof(m->y - 1); if (k == FIELD) gx -= (int)m->vx; int g = LAY * NCELL + gy * MW + gx; if (g == here || !BIT(s_seen, g)) continue; int n = 0; for (int j = g; j != here && n < 200; j = s_from[j]) n++; if (n > w) continue; n = n * 40 / w; if (n < bd) { bd = n; best = g; bi = i; } }
    if (best >= 0) { LK->done[bi]++; return best; } return bot_exit();
}
#endif
