/* What lives in the Black Hole. Drawn in hole_draw.inc and thread_draw.inc */
#pragma GCC push_options
#pragma GCC optimize("Os")
static int can_float(const Item *m); static int is_pal(const Item *m); static int near_hero(const Item *m, float w, float up); static void crate(int x, int y, float vx); static void glass(int x, int y);
/* where each of them belongs: whoever has lost sight of him goes back there, so that they never gather */
static struct { const Item *m; float x, y; } s_den[4]; static int s_nden;
static NOINL void den(const Item *m, float *x, float *y) { int i = 0; const float H = s_lh * T; while (i < s_nden && s_den[i].m != m) i++; if (i == s_nden) { if (i == 4) { *x = m->x; *y = m->y; return; } s_nden++; s_den[i].m = m; s_den[i].x = m->x; s_den[i].y = s_flip ? H - m->y : m->y; } *x = s_den[i].x; *y = s_flip ? H - s_den[i].y : s_den[i].y; }
#include "thread.inc"
/* SINK  y is the middle + 8. It comes after you, slowly. It pulls, rests a moment, pulls again: far off it is a tug, close by nobody walks out of it, only a hold on a ladder, a rope or a ledge helps.
 * What it eats makes it bigger and stronger (vx: how much, vy: gems it holds); at three it cannot hold it any more and bursts. Swallowed, you lose two hearts and are spat across the room. */
enum { SI_REST, SI_PULL, SI_FED, SI_BURST };
#define SI_ON 2.7f
static struct { float x, y; } s_eat;      /* where the last thing it ate came from */
static float s_gulp; static Item *s_gulper;      /* you are in it */
static void sink_at(const Item *m, float *x, float *y) { const int i = (int)(m - s_item); *x = m->x + 4 * sinf(s_time * .8f + i); *y = m->y - 8 + 2 * sinf(s_time * 1.7f + i * 2); }
static void sink_fed(Item *m, float x, float y, float much) { if (m->state >= SI_FED) return; m->vx += much; s_eat.x = x; s_eat.y = y; sfx(S_GULP, .5f + .3f * fminf(much, 1)); if (m->vx >= 2.99f) th_state(m, SI_FED); }
static int sink_beaten(Item *m) { float x, y; sink_at(m, &x, &y); if (s_rough) sink_fed(m, x + (h.x > x ? 14 : -14), y, 1); else for (int i = 0; i < 6; i++) { const float a = rnd(0, 6.28f); bit(0, x + cosf(a) * 14, y + sinf(a) * 14, -cosf(a) * 50, -sinf(a) * 50, .24f, RGB(186, 170, 214), 1); } return 1; }
static float sink_grip(const Item *m, float l) { const float far = 104 + 8 * m->vx, f = clampf(1 - l / far, 0, 1); return f <= 0 ? 0 : (12 + 135 * f * f) * (1 + .12f * m->vx); }      /* dots a second, at l */
static NOINL void sink_eats(Item *m, float x, float y, float k) {      /* everything that is not fixed comes to it; what is near enough is gone */
    for (int i = 0; i < NITEM; i++) { Item *c = &s_item[i]; if (c == m || !c->kind || c->lay || i == h.carry) continue; const int foe = FOE(c->kind) && can_float(c) && !is_pal(c), shot = c->kind == SHOT || c->kind == GLOB || c->kind == BOLT, gem = c->kind == COIN; if (!foe && !shot && !gem && c->kind != BOMB && c->kind != POT && c->kind != KEG && c->kind != EGG) continue;
        const float cx = x - c->x, cy = y - c->y + 4, d = sqrtf(cx * cx + cy * cy) + .1f; if (d < 17 + 2 * m->vx) { if (!foe && !shot && !gem && !c->state && k <= 0) continue; const float ox = c->x, oy = c->y; c->kind = NONE; if (gem) { m->vy += 1; sfx(S_GULP, .3f); } else sink_fed(m, ox, oy, shot ? .34f : 1); if (m->state >= SI_FED) break; continue; } if (k <= 0) continue; const float g = sink_grip(m, d) * k * STEP; if (g <= 0) continue;
        if (foe || (gem && !c->state)) { const float ax = cx / d * g * .7f, ay = cy / d * g * .7f; if (gem) { if (d < 70) { c->state = 1; c->vy = -60; } continue; } if (!hits(c->x + ax - 4, c->y - 7, c->x + ax + 4, c->y - .2f)) c->x += ax; if (d < 44 && !hits(c->x - 4, c->y - 7 + ay, c->x + 4, c->y - .2f + ay)) { c->y += ay; c->vy = fminf(c->vy, 0); } continue; }
        c->vx += cx / d * g * 11; c->vy += cy / d * g * (shot ? 11 : 15); if (!shot && !c->state && c->kind != BOMB && d < 60) { c->state = 1; } }
}
static NOINL void sink_out(Item *m, float x) {      /* it spits you out, across the room, to the side where there is more of it */
    int way = 0; for (int s = -1; s < 2; s += 2) { int n = 0; while (n < 9 && !solid(cellof(h.x) + s * (n + 1), cellof(h.y - 6))) n++; way += s * n; } const int d = way ? way > 0 ? 1 : -1 : h.x < x ? -1 : 1; s_gulp = 0; s_gulper = 0; h.safe = 0; s_by = SINK; hero_hurt(x, 2); if (h.state != OUT) { h.vx = d * 250; h.vy = -230; h.hurt = .55f; } sfx(S_BURST, .8f); quake(h.x, h.y, .35f); for (int i = 0; i < 22; i++) bit(0, x, h.y - 6, d * rnd(20, 240), rnd(-190, 30), rnd(.3f, .8f), i & 1 ? RGB(186, 170, 214) : RGB(122, 98, 166), 1);
    for (int i = 0; i < 6 && s_coins > 0; i++) { s_coins--; m->vy += 1; } m->state = SI_REST; m->t = -5;
}
static NOINL void sink_step(Item *m) {
    float x, y; sink_at(m, &x, &y); const float dx = x - h.x, dy = y - h.y + 6, l = sqrtf(dx * dx + dy * dy) + .1f; const int here = h.state != OUT && h.state != ENTER, held = h.state == CLIMB || h.state == HANG || h.state == CLING; m->t += STEP;
    if (s_gulper == m) { if (m->state >= SI_FED || h.state == OUT) { s_gulp = 0; s_gulper = 0; } else { s_gulp -= STEP; h.state = FREE; h.rope = -1; const float nx = h.x + (x - h.x) * 14 * STEP, ny = h.y + (y + 6 - h.y) * 14 * STEP; if (!hits(nx - HALF, h.y - h.h, nx + HALF, h.y - .05f)) h.x = nx; if (!hits(h.x - HALF, ny - h.h, h.x + HALF, ny - .05f)) h.y = ny; h.vx = h.vy = 0; h.safe = .1f; if (s_gulp <= 0) sink_out(m, x); return; } }
    float ux, uy; den(m, &ux, &uy); ux -= m->x; uy -= m->y; const int far = !here || l > 160 || ux * ux + uy * uy > 190 * 190;      /* too far from where it belongs: back */
    if (m->state < SI_FED && l > 8 && (!far || fabsf(ux) + fabsf(uy) > 6)) { const float v = (far ? 12 : m->t < 0 ? -16 : m->state == SI_PULL ? 14 : 10) * STEP, ax = far ? clampf(ux * .1f, -1, 1) * v : dx < 0 ? v : -v, ay = clampf(far ? uy * .1f : -dy * .05f, -1, 1) * v; if (!hits(m->x + ax - 9, m->y - 17, m->x + ax + 9, m->y + 1)) m->x += ax; if (!hits(m->x - 9, m->y - 17 + ay, m->x + 9, m->y + 1 + ay)) m->y += ay; }      /* it comes after you */
    switch (m->state) {
    case SI_REST: sink_eats(m, x, y, 0); if (m->state == SI_REST && m->t > .9f && here && l < 112 && on_view(x, y)) { th_state(m, SI_PULL); sfx(S_PULL, 1); } break;
    case SI_PULL: { const float k = ease1(m->t * 1.4f) * ease1((SI_ON - m->t) * 2.5f); if (here && s_calm <= 0 && !held) { const float g = sink_grip(m, l) * k; walk_x(clampf(dx * .2f, -1, 1) * g * STEP); if (h.state == FREE && !h.ground) h.vy += clampf(dy * .1f, -1, 1) * g * 5 * STEP; else if (h.state == FREE && l < 34 && dy < -4 && k > .5f) { h.ground = 0; h.vy = -120; } }      /* so near it takes you off your feet */
        sink_eats(m, x, y, k); if (m->state == SI_PULL && m->t > SI_ON) th_state(m, SI_REST); } break;
    case SI_FED: if (m->t < .95f) break; th_state(m, SI_BURST); sfx(S_BURST, 1); quake(x, y, .4f); s_log.beaten++; if (here && l < 40) { s_by = SINK; hero_hurt(x, 1); } crush(x - 26, y - 26, x + 26, y + 26, dx > 0 ? -80 : 80, m, 0); { const int n = 5 + (int)fminf(m->vy, 11); for (int i = 0; i < n; i++) { Item *c = put(COIN, x, y); if (c) { c->vx = (i - (n - 1) * .5f) * 150 / n; c->vy = -90 - 20 * (i % 4); c->state = 1; } } } break;
    case SI_BURST: if (m->t > .7f) m->kind = NONE; return; }
    if (m->state < SI_FED && m->t > 0 && here && !s_gulper && fabsf(dx) < 11 + m->vx && fabsf(dy) < 13 + m->vx && h.safe <= 0 && s_calm <= 0) { s_gulper = m; s_gulp = .35f; sfx(S_GULP, 1); s_shake = fmaxf(s_shake, .2f); }
}
/* SKIP  state + 16 for every blow it has had, + 64 for every leap it made without a rest: three, and then it does not know where it is; dir * 2 is how far off it will be, or was */
enum { SK_IDLE, SK_TELL, SK_LEAP, SK_DAZE };
static int skip_way(const Item *m, float to) {      /* how far it can go along this floor */
    const float s = to < m->x ? -4 : 4; float x = m->x; for (int n = 0; n < 30; n++) { if ((to - x) * s <= 0) break; if (hits(x + s - 5, m->y - 20, x + s + 5, m->y - .1f) || !solid(cellof(x + s), cellof(m->y + 2)) || at(cellof(x + s), cellof(m->y - 2)) == '^') break; x += s; } return (int)((x - m->x) * .5f);
}
static int skip_beaten(Item *m) { const int hurt = m->state >> 4 & 3; if (hurt >= 2 || s_rough == 2) return 0; m->state = (uint8_t)((hurt + 1) << 4 | SK_DAZE); m->t = 1.1f; m->vx = 0; sfx(S_HIT, .8f); s_freeze = .05f; sparks(m->x, m->y - 16, 10, 110, RGB(230, 242, 122)); return 1; }
static NOINL int skip_step(Item *m) {
    const int st = m->state & 15, sc = m->state & 48, run = m->state >> 6; const float dx = h.x - m->x, dy = h.y - m->y; const int here = h.state != OUT && h.state != ENTER && fabsf(dy) < 30; m->t += STEP;
    if (st != SK_LEAP) { m->vx = 0; loose(m, 5, 20, 0); if (m->vy > 30 && st == SK_TELL) { m->state = (uint8_t)sc; m->t = 0; } }
    switch (st) {
    case SK_IDLE: { float ux, uy; den(m, &ux, &uy); ux -= m->x; const int far = fabsf(ux) > 190; if (!here || fabsf(dx) > 110 || m->vy != 0 || (far && fabsf(dx) > 60)) { if (m->t > 1) m->t = 1; if (m->vy == 0 && fabsf(ux) > 10 && (s_tick % 17) == 0) { m->dir = ux < 0 ? -1 : 1; m->x += skip_way(m, m->x + m->dir * 4) * 2; } break; } } m->dir = dx < 0 ? -1 : 1;
        if (fabsf(dx) > 46 && (s_tick % 17) == 0) { const int n = skip_way(m, m->x + m->dir * 4); m->x += n * 2; }      /* it is always a little nearer */
        if (m->t > .5f && fabsf(dx) < 104 && on_view(m->x, m->y)) { int n = skip_way(m, h.x + m->dir * 12); if (n > 5 || n < -5) { m->dir = (int8_t)n; m->state = (uint8_t)(sc | SK_TELL); m->t = 0; sfx(S_BLINK, 1); } } return m->t > .4f && near_hero(m, 8, 20);
    case SK_TELL: if (m->t < (run ? .5f : .85f)) return near_hero(m, 8, 20); { const float a = m->x, b = a + m->dir * 2; m->x = b; m->state = (uint8_t)(run << 6 | sc | SK_LEAP); m->t = 0; sfx(S_SKIP, 1); quake(b, m->y, .16f); crush(fminf(a, b) - 6, m->y - 19, fmaxf(a, b) + 6, m->y - .1f, m->dir * 3, m, 1); dust(b, m->y, 5, 40, 12); } break;
    case SK_LEAP: if (m->t > .3f) { if (run < 2 && here && fabsf(dx) < 110) { m->dir = dx < 0 ? -1 : 1; const int n = skip_way(m, h.x + m->dir * 14); if (n > 5 || n < -5) { m->dir = (int8_t)n; m->state = (uint8_t)((run + 1) << 6 | sc | SK_TELL); m->t = 0; sfx(S_BLINK, 1); break; } } m->state = (uint8_t)(sc | SK_DAZE); } return near_hero(m, 8, 20);
    case SK_DAZE: if (m->t > 1.75f) { m->state = (uint8_t)sc; m->t = 0; m->dir = m->dir < 0 ? -1 : 1; } return h.vy > 30 && h.y < m->y - 10 && near_hero(m, 9, 20);      /* onto its back while it does not know where it is */ }
    return 0;
}
/* SIDER  for it down is the wall over there. dir: the way it will fall; vx 1 when it has found its wall, and one more for every fall without a rest; vy blows taken */
#define SDY 11
enum { SD_CREEP, SD_TELL, SD_FALL, SD_DAZE };
static float sider_way(const Item *m) { const int ty = cellof(m->y - SDY); int x = cellof(m->x), n = 0; while (n < 30 && !solid(x + m->dir, ty)) { x += m->dir; n++; } return m->dir > 0 ? (x + 1) * T - 9 : x * T + 9; }
static int sider_beaten(Item *m) { if (m->state == SD_DAZE || s_rough) { m->vy = fabsf(m->vy) + 1; if (m->vy > 2.5f) return 0; sfx(S_HIT, .8f); s_freeze = .05f; sparks(m->x, m->y - SDY, 12, 120, RGB(255, 176, 136)); m->t = fmaxf(m->t, .9f); return 1; } sfx(S_THUD, .5f); sparks(m->x + (h.x > m->x ? 8 : -8), m->y - SDY, 5, 70, RGB(255, 236, 200)); return 1; }
static NOINL int sider_step(Item *m) {
    if (m->vx < 1) { const int ty = cellof(m->y - SDY), tx = cellof(m->x); int k = 1; for (; k < 20; k++) { if (solid(tx - k, ty)) { m->dir = 1; m->x = (tx - k + 1) * T + 9; break; } if (solid(tx + k, ty)) { m->dir = -1; m->x = (tx + k) * T - 9; break; } } m->vx = 1; m->t = 0; if (hits(m->x - 7, m->y - 20, m->x + 7, m->y - .1f)) { m->kind = NONE; return 0; } }
    const float dx = h.x - m->x, dy = h.y - 6 - (m->y - SDY); const int here = h.state != OUT && h.state != ENTER, back = cellof(m->x - m->dir * 11), held = solid(back, cellof(m->y - SDY)); m->t += STEP;
    switch (m->state) {
    case SD_CREEP: if (!held) { m->state = SD_FALL; m->t = 0; break; }
        if (here && fabsf(dy) < 80 && fabsf(dx) < 140 && on_view(m->x, m->y)) { if (fabsf(dy) > 2) { const float v = clampf(dy, -1, 1) * 46 * STEP, top = v < 0 ? m->y - 21 + v : m->y + v; if (!hits(m->x - 7, top - .1f, m->x + 7, top) && solid(back, cellof(v < 0 ? top + 1 : top - 1))) m->y += v; } if (m->t > .6f && fabsf(dy) < 9 && dx * m->dir > 14 && (sider_way(m) - h.x) * m->dir > -12) { m->state = SD_TELL; m->t = 0; sfx(S_LEAN, 1); } } else if (!here || fabsf(dy) > 110 || fabsf(dx) > 160) { float ux, uy; den(m, &ux, &uy); uy -= m->y; if (fabsf(uy) > 3) { const float v = clampf(uy, -1, 1) * 24 * STEP, top = v < 0 ? m->y - 21 + v : m->y + v; if (!hits(m->x - 7, top - .1f, m->x + 7, top) && solid(back, cellof(v < 0 ? top + 1 : top - 1))) m->y += v; } } return near_hero(m, 11, 20);
    case SD_TELL: if (m->t > .8f || !held) { m->state = SD_FALL; m->t = 0; sfx(S_ACROSS, 1); } return near_hero(m, 11, 20);
    case SD_FALL: { const float v = fminf(60 + 1300 * m->t, 420) * STEP * m->dir; m->x += v; crush(m->x - 8, m->y - 20, m->x + 8, m->y - 1, m->dir * 160, m, 1); const int fx = cellof(m->x + m->dir * 9); int hit = 0; for (int k = 0; k < 3; k++) { const int ty = cellof(m->y - 19 + k * 8); if (at(fx, ty) == 'k') crate(fx, ty, m->dir * 90); else if (solid(fx, ty)) hit = 1; if (at(fx, ty) == 'g') glass(fx, ty); } if (m->t > 3 || m->x < 6 || m->x > s_lw * T - 6) { m->kind = NONE; return 0; }
        if (hit) { m->x = m->dir > 0 ? fx * T - 9 : (fx + 1) * T + 9; m->dir = (int8_t)-m->dir; sfx(S_THUD, 1); quake(m->x, m->y, .42f); m->vx += 1; if (m->vx < 2.5f && here && fabsf(dy) < 90) { m->state = SD_TELL; m->t = .3f; sfx(S_LEAN, .8f); } else { m->state = SD_DAZE; m->t = 0; m->vx = 1; } for (int i = 0; i < 16; i++) bit(3, m->x - m->dir * 8, m->y - SDY + rnd(-8, 8), m->dir * rnd(8, 60), rnd(-60, 40), rnd(.5f, .9f), i & 1 ? RGB(127, 143, 180) : RGB(74, 86, 126), i % 3 ? 1 : 2); } return 0; }
    case SD_DAZE: if (m->t > 1.7f) { m->state = SD_CREEP; m->t = 0; } break; }
    return 0;
}
#pragma GCC pop_options
