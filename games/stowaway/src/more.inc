/* The frost boots, the spark glove, the still clock and the hot core. */
/* ---- frost boots: water freezes where you tread, and the ice is slippery; lava gets a crust that holds for half a second */
#define NCRUST 96
static struct { int16_t x; float y, t; uint8_t hot; } s_crust[NCRUST]; static int s_oncrust, s_wascrust, s_crustn;      /* x in cells of the flow, four dots wide */
static NOINL int wet_top(int X, float a, float b, float *top) {      /* the still surface of a pool in this column between two heights: 1 water, 2 lava */
    for (int Y = (int)(a * .25f) - 1; Y <= (int)(b * .25f); Y++) { if ((unsigned)X >= LW || Y < 1 || Y >= LH - 1) continue; int v = s_liq[Y][X]; if (!v || s_liq[Y - 1][X] || solid(X / 3, Y / 3)) continue; if (v & SPILT && !solid(X / 3, (Y + 1) / 3) && (s_liq[Y + 1][X] & 15) < 7) continue; float t = Y * 4 + 4 - ((v & 15) + 2) / 3; if (t < a || t > b) continue; *top = t; return v & LAVA ? 2 : 1; } return 0;
}
static int crust_at(int X, float y) { for (int i = 0; i < NCRUST; i++) if (s_crust[i].hot && s_crust[i].x == X && fabsf(s_crust[i].y - y) < 5) return i; return -1; }
/* the ice under a sole that comes down from y to ny */
static NOINL int crust_under(float x, float y, float ny, float *top) { if (s_lay || s_inl || h.state == OUT || !have(G_ICEB)) return 0; int X = (int)(x * .25f), k = wet_top(X, y - (s_wascrust && h.ground ? 5 : .02f), ny, top); if (!k) return 0; if (k == 2) { int i = crust_at(X, *top); if (i >= 0 && s_crust[i].t <= 0) return 0; } return k; }
static NOINL void crust_step(void) {
    if (s_oncrust && h.ground && h.state == FREE) { int lava = s_oncrust == 2, X = (int)(h.x * .25f); for (int d = -2; d <= 2; d++) { float y; int k = wet_top(X + d, h.y - 5, h.y + 5, &y); if (!k || (k == 2) != lava) continue; int i = crust_at(X + d, y); if (i >= 0) { s_crust[i].y = y; if (!lava) s_crust[i].t = 3; continue; } if (lava && (d < -1 || d > 1)) continue; for (i = 0; i < NCRUST; i++) if (!s_crust[i].hot) break; if (i == NCRUST) continue; s_crust[i].x = (int16_t)(X + d); s_crust[i].y = y; s_crust[i].t = lava ? .5f : 3; s_crust[i].hot = (uint8_t)k; s_crustn = 1; if (!((X + d) % 3)) sfx(S_FREEZE, lava ? .7f : 1); for (int j = 0; j < 2; j++) bit(0, (X + d) * 4 + 2, y - 1, rnd(-26, 26), rnd(-50, -14), rnd(.2f, .5f), lava ? RGB(255, 190, 96) : RGB(232, 252, 255), 1); if (lava && rnd(0, 1) < .4f) bit(1, (X + d) * 4 + 2, y - 2, rnd(-8, 8), rnd(-40, -20), rnd(.4f, .7f), RGB(176, 176, 190), 2); } }
    if (!s_crustn) return; s_crustn = 0; for (int i = 0; i < NCRUST; i++) if (s_crust[i].hot) { s_crustn = 1; float was = s_crust[i].t; s_crust[i].t -= STEP; float x = s_crust[i].x * 4 + 2, y = s_crust[i].y; if (was > 0 && s_crust[i].t <= 0) for (int j = 0; j < 3; j++) bit(3, x + rnd(-2, 2), y, rnd(-24, 24), rnd(-50, -10), rnd(.25f, .5f), s_crust[i].hot == 2 ? j ? RGB(72, 40, 52) : RGB(255, 168, 64) : j ? RGB(200, 240, 255) : RGB(120, 200, 244), 1); if (s_crust[i].t < (s_crust[i].hot == 2 ? -.8f : 0)) s_crust[i].hot = 0; }
}
/* a pool is never quite level: the feet follow it */
static NOINL void crust_walk(void) { int k = s_wascrust = s_oncrust; if (!k) return; s_oncrust = 0; if (!h.ground || h.state != FREE || h.drop > 0) return; float y; if (wet_top((int)(h.x * .25f), h.y - 6, h.y + 5, &y) != k || !crust_under(h.x, y, y + .1f, &y)) return; if (y < h.y ? room(h.x, y, h.h) : room(h.x, y, h.h)) { h.y = toward(h.y, y, 60 * STEP); if (h.y > y) h.y = fmaxf(y, h.y - 1); s_oncrust = k; } }
/* ---- spark glove: a machine you strike goes dead and you hold its power; the next strike lets it out, and water carries it through the whole pool */
static int boss_open(void); static int s_charge; static float s_arct, s_poolt; static struct { float x0, y0, x1, y1; } s_arc[6]; static int s_arcn;
#define PW 26      /* the pool that is lit, in squares */
static uint32_t s_pool_[PW]; static int s_poolx, s_pooly;
static int s_wetk = WATER; static int wet_sq(int x, int y) { if ((unsigned)x >= MW || (unsigned)y >= MH) return 0; for (int j = 0; j < 3; j++) if ((s_liq[y * 3 + j][x * 3 + 1] & 0x30) == s_wetk) return 1; return 0; }
static int in_pool(float x, float y) { int X = cellof(x) - s_poolx, Y = cellof(y) - s_pooly; return s_poolt > 0 && (unsigned)X < PW && (unsigned)Y < PW && s_pool_[Y] >> X & 1; }
static void shocked(Item *m, float vx) { if (m->kind == CHARGER) m->state = 3; if (m->kind == GUARD) m->state = 2; sparks(m->x, m->y - 6, 9, 120, RGB(208, 255, 250)); beaten(m, vx); }
static int is_pal(const Item *m); static int s_overg, s_overok; static float s_overs; static int can_shock(const Item *m) { return FOE(m->kind) && !is_pal(m) && m->kind < TRADER && !buried(m) && m->lay == s_lay; }
static NOINL void pool_find(int tx, int ty) {
    s_poolx = tx - PW / 2; s_pooly = ty - PW / 2; memset(s_pool_, 0, sizeof s_pool_); s_pool_[PW / 2] = 1u << PW / 2; for (int go = 1, n = 0; go && n < 60; n++) { go = 0; for (int y = 0; y < PW; y++) for (int x = 0; x < PW; x++) { if (s_pool_[y] >> x & 1 || !((x && s_pool_[y] >> (x - 1) & 1) || (x < PW - 1 && s_pool_[y] >> (x + 1) & 1) || (y && s_pool_[y - 1] >> x & 1) || (y < PW - 1 && s_pool_[y + 1] >> x & 1)) || !wet_sq(s_poolx + x, s_pooly + y)) continue; s_pool_[y] |= 1u << x; go = 1; } }
}
static NOINL void pool_lit(int tx, int ty) {
    pool_find(tx, ty); s_poolt = .7f; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (can_shock(m) && liq(m->x, m->y - 3) == WATER && in_pool(m->x, m->y - 4)) shocked(m, 0); } if (liq(h.x, h.y - 4) == WATER && in_pool(h.x, h.y - 5)) { s_by = JELLY; h.safe = fminf(h.safe, 0); hero_hurt(h.x + h.face, 1); }
}
static int works(const Item *m) { return m->kind == GATEL || m->kind == SWEEP || m->kind == TURRET || m->kind == CRUSHER || m->kind == SNIPER || m->kind == JET; }
static NOINL void spark_strike(void) {
    if (!have(G_SPARK) || s_inl || h.struck) return; float x0 = h.x + (h.face > 0 ? -1 : -19), x1 = x0 + 20, y0 = h.y - 20, y1 = h.y + 1; if (!s_charge) { for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!works(m) || m->lay != s_lay || m->x < x0 - 4 || m->x > x1 + 4) continue; int beam = m->kind == GATEL && m->y - T < y1 && down_to(m->x, m->y - T + 2) > y0; if (!beam && (m->y < y0 - 2 || m->y - 12 > y1)) continue;
            int k = m->kind; float x = m->x, y = beam ? h.y - 9 : m->y - 6; m->kind = HUSK; m->state = (uint8_t)k; m->t = 0; if (k == SNIPER) { m->vx = x + m->dir * 20; m->vy = m->y + 10; } s_charge = 1; h.struck = 1; s_freeze = .07f; s_shake = fmaxf(s_shake, .08f); sfx(S_ZAP, 1); sfx(S_LATCH, .7f); for (int j = 0; j < 14; j++) { float u = j / 13.f; bit(0, x + (h.x + h.face * 6 - x) * u, y + (h.y - 9 - y) * u, rnd(-40, 40), rnd(-40, 40), .15f + u * .3f, j & 1 ? RGB(255, 246, 170) : RGB(208, 255, 250), 1 + (j & 1)); } return; } return; }
    int wx = -1, wy = 0; for (int k = 4; k < 22 && wx < 0; k += 4) for (int j = -8; j < 16; j += 4) if (liq(h.x + h.face * k, h.y + j) == WATER && !solid(cellof(h.x + h.face * k), cellof(h.y + j))) { wx = cellof(h.x + h.face * k); wy = cellof(h.y + j); break; }
    float x = h.x + h.face * 8, y = h.y - 9; Item *hit[5]; int n = 0; float reach = 64; s_arcn = 0; for (int go = 1; go && n < 5; reach = 46) { Item *b = 0; float bd = reach * reach; go = 0; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; int old = 0; if (!(can_shock(m) || (m->kind == BOSS && boss_open())) || (!n && (m->x - h.x) * h.face < -4)) continue; for (int q = 0; q < n; q++) old |= hit[q] == m; if (old) continue; float my = m->y - (m->kind == BOSS ? 18 : 6), dx = m->x - x, dy = my - y, d = dx * dx + dy * dy; if (d >= bd || (!n && fabsf(dy) > 34) || !in_sight(x, y, m->x, my)) continue; bd = d; b = m; } if (!b) break; hit[n++] = b; go = 1; float my = b->y - (b->kind == BOSS ? 18 : 6); s_arc[s_arcn].x0 = x; s_arc[s_arcn].y0 = y; s_arc[s_arcn].x1 = x = b->x; s_arc[s_arcn++].y1 = y = my; }
    if (wx < 0 && !n) return; s_charge = 0; h.struck = 1; s_arct = .3f; s_freeze = .06f; s_shake = fmaxf(s_shake, .14f); sfx(S_ARC, 1); for (int i = 0; i < n; i++) if (hit[i]->kind == BOSS) boss_hit(3, hit[i]->x, hit[i]->y - 18); else shocked(hit[i], h.face * 90); if (wx >= 0) { if (s_arcn < 6) { s_arc[s_arcn].x0 = h.x + h.face * 8; s_arc[s_arcn].y0 = h.y - 9; s_arc[s_arcn].x1 = wx * T + 6; s_arc[s_arcn++].y1 = wy * T + 8; } pool_lit(wx, wy); }
}
/* ---- the still clock: for a while all but you goes at a tenth of the speed. Once, then it is gone */
#define STILL_T 6.f
static float s_stillt, s_lag; static int s_stilln;
static int still_mode(void) {      /* BW_CLOCK=1: only while you stand, to compare */
#ifdef MOTE_HOST
    static int m = -1; if (m < 0) m = getenv("BW_CLOCK") ? atoi(getenv("BW_CLOCK")) : 0; return m;
#endif
    return 0;
}
static int still_now(void) { return s_stillt > 0 && !(still_mode() && (in.mx || in.jump || !h.ground || h.strike > 0)); }
static int world_waits(void) { if (!still_now()) { s_stilln = 0; return 0; } return s_stilln = (s_stilln + 1) % 10; }      /* one step of the world to ten of yours */
static int world_stays(void) { return still_now() && s_stilln; }
static void still_step(void) { if (s_stillt <= 0 || (still_mode() && !still_now())) return; float was = s_stillt; s_stillt -= STEP; if ((int)(was * 2) != (int)(s_stillt * 2)) sfx(S_TOCK, s_stillt < 1.5f ? 1.3f : .8f); if (s_stillt <= 0) { s_stillt = 0; sfx(S_WAKE, 1); } }
static void still_use(void) { s_stillt = STILL_T; s_stilln = 0; s_tool = -1; belt_order(0, -1); tell(163); sfx(S_STILL, 1); s_freeze = .12f; for (int i = 0; i < 24; i++) { float a = i * .2618f; bit(0, h.x, h.y - 7, cosf(a) * 120, sinf(a) * 120, .4f, i & 1 ? RGB(255, 236, 170) : RGB(200, 220, 248), 1); } }
/* ---- the hot core: bring it to the way out and the hearts are filled. Struck, thrown or dropped it goes off two seconds later; taken up again in time it is quiet */
static int s_core; static void boom(float x, float y); static int s_big; static void drop_from(Item *m);
static void core_off(int thrown) { if (!s_core) return; Item *m = put(CORE, h.x + h.face * 3, h.y - 6); if (!m) return; s_core = 0; m->state = 1; m->t = 2; m->vx = thrown ? h.face * (in.my < 0 ? 50 : in.my > 0 ? 10 : 165) + h.vx * .4f : -h.face * 60; m->vy = thrown ? in.my < 0 ? -230 : in.my > 0 ? 40 : -100 : -150; if (hits(m->x - 4, m->y - 10, m->x + 4, m->y - 1)) m->x = h.x; if (thrown) { h.throwing = .24f; sfx(S_SWING, 1); } sfx(S_CORE, 1); }
static int core_take(void) { if (s_core || h.carry >= 0) return 0; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind != CORE || m->lay != s_lay || fabsf(m->x - h.x) > 10 || fabsf(m->y - h.y) > 6) continue; m->kind = NONE; s_core = 1; h.squash = .1f; sfx(S_PICK, 1); sfx(S_CORE, .5f); if (s_log.core != 1) { tell(164); } s_log.core = 1; return 1; } return 0; }
static void core_step(Item *m) {
    loose(m, 4, 11, .3f); if (m->vy == 0 && m->state) m->vx *= .96f; if (!m->state) { if (rnd(0, 1) < .02f) bit(4, m->x + rnd(-3, 3), m->y - 12, 0, -rnd(10, 26), rnd(.4f, .8f), RGB(255, 216, 120), 1); return; }
    float was = m->t; m->t -= STEP; int q = m->t < .7f ? 12 : 6; if ((int)(was * q) != (int)(m->t * q)) { sfx(S_FUSE, 1); bit(0, m->x + rnd(-4, 4), m->y - 6, rnd(-60, 60), rnd(-90, -20), .3f, RGB(255, 240, 180), 1); } if (m->t > 0) return; float x = m->x, y = m->y - 5; m->kind = NONE; s_big = 2; boom(x, y);
}
static void core_home(void) { if (!s_core) return; s_core = 0; s_log.core = 2; h.hearts = (int8_t)(h.hearts > 7 ? 9 : h.hearts + 2); sfx(S_BIG, 1); }
/* now and then, from the ninth deck on, one of the jars is a core */
static void core_place(void) { s_core = 0; if (s_course || s_deck < 8 || is_boss(s_deck) || s_theme >= NTHEME) return; uint32_t q = (s_seedrun * 2654435761u ^ (uint32_t)(s_deck * 7919 + 13)) * 1664525u + 1013904223u; int say = (int)(q >> 20) % 5; 
#ifdef MOTE_HOST
    if (getenv("BW_CORE")) say = 0;
#endif
    if (say) return; int n = 0; Item *b = 0; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind != POT || m->lay || fabsf(m->x - s_exitx) + fabsf(m->y - s_exity) < 170 || fabsf(m->x - s_doorx) + fabsf(m->y - s_doory) < 60) continue; n++; q = q * 1664525u + 1013904223u; if ((q >> 8) % n == 0) b = m; } if (b) { b->kind = CORE; b->state = 0; b->t = 0; } }
#include "pump.inc"
#include "collar.inc"
static void more_reset(void) { pump_reset(); collar_reset(); s_overg = s_overok = 0; s_overs = 0; memset(s_crust, 0, sizeof s_crust); s_oncrust = s_crustn = 0; s_charge = 0; s_arct = s_poolt = 0; s_stillt = 0; }
static void more_step(void) { pump_step(); if (s_overs > 0) s_overs -= STEP; collar_step(); if (!world_stays()) ray_step(); crust_step(); still_step(); if (s_arct > 0) s_arct -= STEP; if (s_poolt > 0) s_poolt -= STEP; if (s_charge && rnd(0, 1) < .03f) bit(0, h.x + h.face * 4 + rnd(-3, 3), h.y - 7 + rnd(-3, 3), rnd(-30, 30), rnd(-40, 10), .2f, RGB(208, 255, 250), 1); if (s_core && rnd(0, 1) < .04f) bit(4, h.x + rnd(-3, 3), h.y - 24, 0, -rnd(14, 30), rnd(.3f, .7f), RGB(255, 216, 120), 1); }
