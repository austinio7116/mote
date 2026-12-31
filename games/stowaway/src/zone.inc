/* What each part of the ship has for itself. Overgrown: pods. The comet: what follows you under the ice. The derelict: suits on a rail, one of them not empty.
 * Pictures in zone_draw.inc, places in zone_put.inc. None of these is hurt by a blast, and none stands where the way on would need it. */
#pragma GCC push_options
#pragma GCC optimize("Os")
/* POD  state 0 a bud, 1 a step, 2 a high one. t: how long it stays so; vy: how tall it is now; vx: not to be hit again yet, or just trodden on */
static const uint8_t PODH[3] = { 4, 15, 35 };
static void pod_step(Item *m) {
    m->vx = fmaxf(0, m->vx - STEP); if (m->state && (m->t -= STEP) <= 0) { m->state = 0; sfx(S_FLAP, .6f); } m->vy = toward(m->vy, PODH[m->state], (m->state ? 190 : 60) * STEP); const float top = m->y - m->vy;
    if (!m->state || h.state != FREE || h.vy < 30 || fabsf(h.x - m->x) > 9.5f || h.y < top - 2 || h.y > top + 5) return; h.y = top; h.vy = (in.jump ? -285 : -150) * (.5f + .5f * SLOW); h.rising = in.jump; h.ground = 0; h.coyote = 0; h.squash = -.18f; m->vx = .2f; sfx(S_BOING, in.jump ? 1 : .6f); for (int i = 0; i < 5; i++) bit(3, m->x + rnd(-6, 6), top, rnd(-40, 40), rnd(-60, -10), rnd(.4f, .8f), i & 1 ? RGB(108, 192, 80) : RGB(192, 240, 128), 1);
}
/* RAIL  state: which of the five is not empty, 9 when none is any more. vx: the side of it you were on; t: how much they swing */
#define SUITX(m, i) ((m)->x + ((i) - 2) * 13)
static Item *suit_off(Item *m) { const float x = SUITX(m, m->state); m->vy = m->state; m->state = 9; m->t = 1; Item *c = put(SUIT, x, m->y + 26); if (c) { c->t = .4f; c->dir = h.x > x ? 1 : -1; } sfx(S_LATCH, 1); sfx(S_GROWL, .8f); return c; }
static void rail_step(Item *m) {
    const int under = h.state != OUT && h.y > m->y + 18 && h.y < m->y + 104; if (under && fabsf(h.x - m->x) < 40 && fabsf(h.vx) > 20) m->t = fmaxf(m->t, .5f); m->t = fmaxf(0, m->t - .4f * STEP); if (m->state > 4) return; const float dx = h.x - SUITX(m, m->state); if (fabsf(dx) < 13) return; const float side = dx > 0 ? 1 : -1; if (under && fabsf(dx) < 44 && m->vx != 0 && side != m->vx) suit_off(m); m->vx = side;
}
/* SUIT  state 0 comes down, 1 runs, 2 is dazed, 3 leaps; 16: struck once */
static int suit_step(Item *m) {
    const float dx = h.x - m->x, dy = h.y - m->y, fell = m->vy; const int st = m->state & 15, was = m->state & 16; loose(m, 3.5f, 12, 0); const int on = m->vy == 0; m->t -= STEP;
    if (st == 0) { m->vx = 0; if (!on) { m->t = .4f; return 1; } if (fell > 60) { sfx(S_THUD, .7f); dust(m->x, m->y, 6, 40, 16); } if (m->t <= 0) m->state = (uint8_t)(1 | was); return 0; }
    if (st == 2) { if (on) m->vx = 0; if (m->t <= 0 && on) { m->state = (uint8_t)(1 | was); m->t = .3f; } return 0; }
    if (st == 3) { if (on) { m->state = (uint8_t)(1 | was); m->t = .75f; m->vx = 0; sfx(S_STEP, 1); } return 1; }
    if (!on) return 1; m->vx = 0; if (h.state == OUT || fabsf(dx) > 170 || fabsf(dy) > 100) return 1; if (fabsf(dx) > 5) m->dir = dx > 0 ? 1 : -1; if (m->t > .5f) return 1;
    if (m->t <= 0 && fabsf(dx) < 40 && fabsf(dy) < 22 && sees(m, 44, 24)) { m->state = (uint8_t)(3 | was); m->vy = -150 * (.4f + .6f * SLOW); m->vx = m->dir * 128; sfx(S_LEAP, 1); return 1; }
    const float nx = m->x + m->dir * 64 * STEP; const int fx = cellof(nx + m->dir * 5), fy = cellof(m->y - 2); if (at(fx, fy) == '^') return 1; if (solid(fx, fy)) { if (!solid(fx, fy - 1) || (!solid(fx, fy - 2) && !solid(cellof(m->x), fy - 2))) { m->vy = -232; m->vx = m->dir * 62; } return 1; }
    if (!floor_ahead(m, nx, m->dir) && dy < 8) { if (solid(cellof(m->x + m->dir * 34), fy + 1) && !solid(cellof(m->x + m->dir * 34), fy)) { m->vy = -200; m->vx = m->dir * 104; } return 1; }
    if (fabsf(dx) > 4) m->x = nx; if (!(s_tick % 22) && on_view(m->x, m->y)) sfx(S_STEP, .8f); return 1;
}
/* ICEW  state 0 swims under the floor, 1 is about to come up, 2 is out; 16: struck once. vx: where it lives */
static int icew_step(Item *m) {
    if (m->vx == 0) { m->vx = m->x; m->t = .5f; } const int ty = cellof(m->y + 1), tx = cellof(m->x), was = m->state & 16; const float dx = h.x - m->x, dy = h.y - m->y; const int alive = h.state != OUT && h.state != ENTER; m->t -= STEP;
    if (!solid(tx, ty)) { beaten(m, 0); return 0; }      /* the ice is gone from over it */
    switch (m->state & 15) {
    case 0: { const int here = alive && dy < 3 && dy > -64 && fabsf(dx) < 150; const float to = here ? h.x : m->vx, d = to - m->x; if (here && fabsf(d) < 4) { if (m->t <= 0 && h.ground && fabsf(dy) < 2) { m->state = (uint8_t)(1 | was); m->t = .62f; sfx(S_CRACK, 1); quake(m->x, m->y, .12f); } return 0; } if (fabsf(d) < 3) return 0; const int s = d > 0 ? 1 : -1, fx = cellof(m->x + s * 9); if (at(fx, ty) != '#' || solid(fx, ty - 1) || steel(fx, ty)) return 0; m->dir = (int8_t)s; m->x += s * (here ? 70 : 24) * STEP; if (here && !(s_tick & 63) && on_view(m->x, m->y)) sfx(S_SCRAPE, .4f); return 0; }
    case 1: if (rnd(0, 1) < .2f) bit(3, m->x + rnd(-8, 8), m->y - 1, rnd(-40, 40), rnd(-110, -30), .5f, s_tick & 1 ? 0xffff : RGB(148, 216, 236), 1 + (s_tick >> 1 & 1)); if (m->t <= 0) { m->state = (uint8_t)(2 | was); m->t = 1.55f; m->dir = dx > 0 ? 1 : -1; sfx(S_GLASS, 1); sfx(S_ROAR, .7f); quake(m->x, m->y, .22f); chips(m->x, m->y - 3, 16, 120); crush(m->x - 8, m->y - 25, m->x + 8, m->y, 0, m, 1); } return 0; }
    if (m->t <= 0) { m->state = (uint8_t)was; m->t = 1.2f; chips(m->x, m->y - 2, 5, 50); return 0; } return m->t > .3f;
}
static int zone_beaten(Item *m, float vx) {      /* 1: that was not the end of it */
    if (m->state & 16) { gems2(m->x, m->y); if (m->kind == SUIT) for (int i = 0; i < 9; i++) bit(3, m->x + rnd(-4, 4), m->y - rnd(1, 13), rnd(-70, 70) + vx * .3f, rnd(-120, -20), rnd(.6f, 1.2f), i & 1 ? RGB(132, 134, 140) : RGB(70, 72, 84), 2); return 0; }
    m->state |= 16; if (m->kind == ICEW) { m->t = .28f; sparks(m->x, m->y - 16, 10, 110, RGB(240, 168, 232)); return 1; } m->state = 18; m->t = .55f; m->vx = vx * .7f; m->vy = -90; m->y -= .5f; sparks(m->x, m->y - 9, 8, 90, RGB(255, 112, 144)); return 1;
}
static void crane_drop(Item *m);
/* a blow in this box: 1 when it met one of these */
static NOINL int zone_struck(float x0, float y0, float x1, float y1, float vx) {
    int n = 0; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind < POD || m->kind >= MOVER || m->lay != s_lay) continue;
        if (m->kind == POD) { const float top = m->y - m->vy - 6; if (m->vx > 0 || m->x + 6 < x0 || m->x - 6 > x1 || m->y < y0 || top > y1) continue; m->vx = .3f; m->state += m->state < 2; m->t = 10; n = 1; sfx(S_BOING, .8f); sfx(S_GULP, .5f); for (int k = 0; k < 8; k++) bit(3, m->x + rnd(-5, 5), m->y - m->vy, rnd(-60, 60), rnd(-90, -10), rnd(.4f, .9f), k & 1 ? RGB(108, 192, 80) : RGB(192, 240, 128), 1); }
        if (m->kind == CRANE && m->t <= 0 && m->x + 10 > x0 && m->x - 10 < x1 && m->y - 8 > y0 && m->y - 18 < y1) { m->t = .5f; n = 1; if (s_crane[m->state].load) crane_drop(m); else sfx(S_CLINK, .8f); }
        if (m->kind == RAIL) for (int k = 0; k < 5; k++) { const float x = SUITX(m, k); if (x + 5 < x0 || x - 5 > x1 || m->y + 8 > y1 || m->y + 26 < y0) continue; m->t = 1; n = 1; if (k == m->state) { Item *c = suit_off(m); if (c) { c->state = 16; beaten(c, vx); } } else sfx(S_CLOTH, 1); } }
    return n;
}
/* LUNG  living walls: x, y the left end of the floor, vx how long, vy how high. Every four seconds they close, but for the hollows, a hollow to every 40 dots. Red spots light up a second before */
#define LUNGT 4.f
static float lung_shut(const Item *m) { const float t = fmodf(m->t, LUNGT); return t < 2.4f ? .12f * clampf((t - 1.4f) * 2, 0, 1) : t < 2.7f ? .12f + .88f * (t - 2.4f) / .3f : t < 3.3f ? 1 : 1 - (t - 3.3f) / .7f; }
static float lung_at(const Item *m, float u) { const float d = fabsf(fmodf(u, 40) - 20); return clampf((d - 7) * .2f, 0, 1) * clampf(fminf(u, m->vx - u) * .12f, 0, 1); }      /* 0 in a hollow, 1 where they meet */
static void lung_step(Item *m) {
    const float was = fmodf(m->t, LUNGT); m->t += STEP; const float t = fmodf(m->t, LUNGT); const int seen = on_view(clampf(h.x, m->x, m->x + m->vx), m->y - m->vy / 2); if (seen && was < 1.4f && t >= 1.4f) sfx(S_CROAK, .7f); if (seen && was < 2.4f && t >= 2.4f) sfx(S_GULP, 1); if (was < 2.66f && t >= 2.66f) { if (seen) { sfx(S_THUD, .8f); s_shake = fmaxf(s_shake, .12f); } for (int i = 0; i < NITEM; i++) { Item *e = &s_item[i]; if (!FOE(e->kind) || e->kind >= TRADER || fixed(e->kind) || e->lay != m->lay || is_pal(e) || e->x < m->x || e->x > m->x + m->vx || e->y > m->y + 1 || e->y < m->y - m->vy || lung_at(m, e->x - m->x) < .7f) continue; if (e->kind == CHARGER) e->state = 3; beaten(e, 0); } }
    if (t < 2.62f || t > 3.4f || h.state == OUT || h.safe > 0 || h.x < m->x || h.x > m->x + m->vx || h.y > m->y + 1 || h.y - h.h < m->y - m->vy || lung_at(m, h.x - m->x) < .7f) return; s_by = LUNG; hero_hurt(h.x - h.face, 1);
}
/* LADLE  x the middle of the first of its three places, y the ceiling. vx: where it is, from x; vy: the floor; dir: which way the steps go up; state: which place is next. t runs to LADT and begins again */
#define LADT 2.9f
static void slag_set(int n, int k, int high) { const int x = s_slag[n].x + s_slag[n].dir * k; for (int j = 0; j < high; j++) { const int y = s_slag[n].y - j; const char c = s_maps[0][y][x]; if (c == 'l') continue; if (c != '.' || (fabsf(h.x - x * T - 6) < 10 && h.y > y * T + .5f && h.y - h.h < y * T + T)) return; put_tile(x, y, 'l'); } }
static void slag_melt(int n, int k) { const int x = s_slag[n].x + s_slag[n].dir * k; s_slag[n].t[k] = 0; for (int j = 0; j < 3; j++) { const int y = s_slag[n].y - j; if (s_maps[0][y][x] != 'l') continue; put_tile(x, y, '.'); for (int i = 0; i < 6; i++) bit(3, x * T + rnd(1, 11), y * T + rnd(2, 11), rnd(-20, 20), rnd(-20, 40), rnd(.4f, .9f), i & 1 ? RGB(255, 168, 72) : RGB(224, 120, 40), 2); } if (on_view(x * T, s_slag[n].y * T)) sfx(S_DROP, 1); }
static void ladle_step(Item *m) {
    const int n = m->state >> 4, k = m->state & 3, dir = m->dir; const float was = m->t, col = m->x + dir * k * T; m->t += STEP; const float t = m->t, go = dir * k * T; const int seen = on_view(col, m->y + 40); if (t < 1) m->vx += (go - m->vx) * fminf(1, 6 * STEP); if (seen && was < .1f && t >= .1f) sfx(S_LINE, 1); if (seen && was < 1.05f && t >= 1.05f) sfx(S_LATCH, .8f);
    for (int q = 0; q < 3; q++) if (s_slag[n].t[q] > 0) { float a = s_slag[n].t[q]; s_slag[n].t[q] += STEP; const int x = s_slag[n].x + dir * q, y = s_slag[n].y - q; if (a > 15) slag_melt(n, q); else if (a < .9f && h.safe <= 0 && h.state != OUT && !have(G_HEAT) && fabsf(h.x - x * T - 6) < 9 && h.y > y * T - 2 && h.y - h.h < y * T + 14) { s_by = LADLE; hero_hurt(h.x - h.face, 1); } }
    if (t > 1.4f && t < 2.4f) { if (was <= 1.4f && seen) sfx(S_POUR, 1); const int high = 1 + (int)((t - 1.4f) * 3); const float top = m->y + 24; if (high <= k + 1) slag_set(n, k, high); s_slag[n].t[k] = .01f; if (h.safe <= 0 && h.state != OUT && !have(G_HEAT) && fabsf(h.x - col) < 8 && h.y > top && h.y - h.h < m->vy) { s_by = LADLE; hero_hurt(col, 1); } if (!(s_tick & 7)) { crush(col - 4, top, col + 4, m->vy, 0, m, 0); sfx(S_FLAME, .3f); } if (rnd(0, 1) < .3f) bit(0, col + rnd(-3, 3), m->vy - 12 * (high < k + 1 ? high : k + 1), rnd(-60, 60), rnd(-90, -20), rnd(.2f, .5f), s_tick & 1 ? RGB(255, 246, 192) : RGB(255, 168, 72), 1); }
    if (t > LADT) { m->t = 0; m->state = (uint8_t)(n << 4 | (k + 1) % 3); if (seen) sfx(S_STEAM, .7f); }
}
/* CRANE  a magnet on a rail; x and y are the top of the magnet, and it bears you. It loads at one end, down by the floor. The red button over it lets go */
static void crane_drop(Item *m) { const int n = m->state; s_crane[n].load = 0; const int c = cellof(m->x - 6); sfx(S_LATCH, 1); sfx(S_CLINK, 1); for (int k = 0; k < 2; k++) { Item *b = put(BLOCK, (c + k) * T + 6, m->y + 18); if (b) { b->dir = 'k'; b->state = 1; b->vy = 20; b->t = 0; } } }
static void crane_step(Item *m, int i) {
    const int n = m->state, was = s_crane[n].phase; float dx = 0, dy = 0; s_crane[n].t += STEP; const float t = s_crane[n].t, to = was == CR_OUT ? s_crane[n].b : s_crane[n].a, v = 42 * STEP, w = 36 * STEP; m->t = fmaxf(0, m->t - STEP); const int seen = on_view(m->x, m->y);
    switch (was) {
    case CR_DOWN: if (!s_crane[n].load && s_crane[n].left && t > .5f) { s_crane[n].load = 1; s_crane[n].left--; s_crane[n].t = 0; if (seen) sfx(S_CLINK, 1); } else if (t > 2.2f) s_crane[n].phase = CR_UP; break;
    case CR_UP: dy = -fminf(w, m->y - s_crane[n].high); if (dy > -.001f) s_crane[n].phase = CR_OUT; break;
    case CR_OUT: case CR_BACK: { const float d = to - m->x; dx = clampf(d, -v, v); if (fabsf(d) < .01f) s_crane[n].phase = was == CR_OUT ? CR_FAR : CR_LOWER; break; }
    case CR_FAR: if (t > 1.4f) s_crane[n].phase = CR_BACK; break;
    default: { const float foot = m->y + (s_crane[n].load ? 19 : 7); const int under = h.state != OUT && fabsf(h.x - m->x) < 16 && h.y > foot && h.y - h.h < foot + 2; if (s_crane[n].low - m->y < .01f || hits(m->x - 11, foot, m->x + 11, foot + w)) { if (!under) s_crane[n].phase = CR_DOWN; } else if (!under) dy = fminf(w, s_crane[n].low - m->y); }
    }
    if (s_crane[n].phase != was) { s_crane[n].t = 0; if (seen) sfx(S_LATCH, .5f); } else if (seen && (dx != 0 || dy != 0) && !(s_tick % 40)) sfx(S_LINE, .5f); move_bear(m, i, dx, dy); m->vx = dx / STEP; m->vy = dy / STEP;
}
/* RAFT  two crates on the tide: the water of their basin goes up and down by two squares and takes them along. If a wall of it breaks, the tide ends */
static void raft_step(Item *m, int i) {
    const int n = m->state; m->t += STEP; const float w = tide_high(m->t); if (!(s_tick % 10) && fabsf(m->x - s_camx) < 240 && fabsf(m->y - s_camy) < 200) { const int x0 = s_tide[n].x0, x1 = s_tide[n].x1, y = s_tide[n].y; int ok = 1; for (int j = 0; j < 3 && ok; j++) ok = s_maps[0][y - j][x0 - 1] == '#' && s_maps[0][y - j][x1 + 1] == '#'; for (int x = x0; x <= x1 && ok; x++) ok = s_maps[0][y + 1][x] == '#' || s_maps[0][y + 1][x] >= 'a'; if (!ok) { m->dir = 9; }
        if (m->dir != 9) for (int r = 0; r < 10; r++) { int a = (int)((w - r) * FULL); a = a > FULL ? FULL : a < 2 ? 0 : a; const int Y = y * 3 + 2 - r; for (int X = x0 * 3; X < x1 * 3 + 3; X++) { const char c = s_maps[0][Y / 3][X / 3]; if (c != '.' && c != 'H' && c != '=') continue; if ((s_liq[Y][X] & 0x30) == LAVA) continue; s_liq[Y][X] = a ? (uint8_t)(WATER | a) : 0; } } }
    float to = (s_tide[n].y + 1) * T - w * 4 - 8 + 1.2f * sinf(s_time * 1.7f); if (m->dir == 9) { to = (s_tide[n].y + 1) * T - 12; for (int r = 0; r < 12; r++) if (liq(m->x, to + 11 - r * 4)) to = fminf(to, (s_tide[n].y + 1) * T - 12 - r * 4 + 4); } const float dy = clampf(to - m->y, -40 * STEP, 60 * STEP); move_bear(m, i, 0, dy); m->vy = dy / STEP;
}
static NOINL void zone_step(Item *m) { switch (m->kind) { case POD: pod_step(m); break; case RAIL: rail_step(m); break; case LUNG: lung_step(m); break; case LADLE: ladle_step(m); break; } }
#pragma GCC pop_options
