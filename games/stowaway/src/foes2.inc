/* The third lot of creatures: mimic, welder, echo, ceiling mouth, hull worm, swarm, bomber. Drawn in gear_draw.inc, chosen in dress.inc. */
static int th_deaf(const Item *m); static int buried(const Item *m) { return (m->kind == THREAD && th_deaf(m)) || (m->kind == GRUB && m->state < 2) || (m->kind == ECHOER && m->state != 1) || (m->kind == ICEW && (m->state & 15) < 2); }      /* there is nothing there to hit */
static int fixed(int k) { return k == THREAD || k == SINK || k == SIDER || k == PUPPET || k == WELDER || k == MOUTH || k == GRUB || k == ECHOER || k == ICEW; }      /* they belong where they are */
static int any_gear(void); static void give(int what, float x, float y); static int pose(int *cell);
/* the echo: where you have been, a dot every 3 of your way. Stand still and so does it */
static void quake(float x, float y, float a);
#define NECHO 34
static struct { int16_t x, y; uint8_t row, cell; int8_t face; } s_trail[NECHO]; static int s_trailn, s_traili;
static void trail_reset(void) { s_trailn = s_traili = 0; }
static void trail_step(void) { int l = (s_traili + NECHO - 1) % NECHO; float d = s_trailn ? fabsf(h.x - s_trail[l].x) + fabsf(h.y - s_trail[l].y) : 9; if (d > 26) trail_reset(); else if (d < 3) return; int c, r = pose(&c); s_trail[s_traili].x = (int16_t)h.x; s_trail[s_traili].y = (int16_t)h.y; s_trail[s_traili].row = (uint8_t)r; s_trail[s_traili].cell = (uint8_t)c; s_trail[s_traili].face = h.face; s_traili = (s_traili + 1) % NECHO; if (s_trailn < NECHO) s_trailn++; }
static void puffs(float x, float y, int n, uint16_t c) { for (int i = 0; i < n; i++) bit(1, x + rnd(-5, 5), y - rnd(0, 12), rnd(-22, 22), rnd(-40, -4), rnd(.4f, .9f), c, 2); }
#include "hole.inc"
static void gems2(float x, float y) { for (int i = -1; i < 2; i += 2) { Item *c = put(COIN, x, y - 10); if (c) { c->vx = i * 50; c->vy = -140; c->state = 1; } } }
static int zone_beaten(Item *m, float vx), suit_step(Item *m), icew_step(Item *m); static NOINL int zone_struck(float x0, float y0, float x1, float y1, float vx);
/* a blow: 1 when that is not the end of it */
static int foe2_beaten(Item *m, float vx) {
    float x = m->x, y = m->y; switch (m->kind) {
    case MIMIC: if (m->state < 2) { m->state = m->state ? 2 : 1; m->t = .5f; m->vx = vx * .6f; m->vy = -110; sfx(S_GROWL, .8f); chips(x, y - 6, 5, 70); return 1; } m->kind = NONE; chips(x, y - 5, 14, 100); sparks(x, y - 6, 10, 110, RGB(255, 236, 140)); sfx(S_BREAK, 1); give(g_in(100) < 70 ? any_gear() : W_MED, x, y - 4); s_log.beaten++; return 1;
    case ECHOER: if (m->state != 1) return 1; puffs(x, y, 14, RGB(116, 62, 136)); m->state = 0; m->t = 7; trail_reset(); sfx(S_STEAM, .8f); return 1;
    case ICEW: case SUIT: return zone_beaten(m, vx); case THREAD: return thread_beaten(m, vx); case SINK: return sink_beaten(m);
    case SKIP: if (skip_beaten(m)) return 1; puffs(x, y, 10, RGB(169, 194, 46)); sparks(x, y - 14, 14, 140, RGB(255, 56, 96)); gems2(x, y); return 0; case SIDER: if (sider_beaten(m)) return 1; quake(x, y, .15f); for (int i = 0; i < 12; i++) bit(3, x + rnd(-6, 6), y - rnd(2, 14), rnd(-90, 90), rnd(-120, 0), rnd(.5f, 1.1f), i & 1 ? RGB(236, 84, 68) : RGB(255, 244, 220), i % 3 ? 2 : 1); gems2(x, y); return 0;
    case GRUB: return m->state < 2;
    case SWARM: if (m->state && m->t > 1.6f) return 1; m->dir = (int8_t)(m->dir < 2 ? 6 : m->dir / 2); sfx(S_FLAP, 1); if (m->dir < 2) { m->dir = 1; return 0; } m->state = 1; m->t = 2.4f; m->vx = vx * .25f; return 1;
    } return 0;
}
static NOINL int foe2_step(Item *m) {
    float dx = h.x - m->x, dy = h.y - m->y; int tx = cellof(m->x); switch (m->kind) {
    case ICEW: return icew_step(m); case SUIT: return suit_step(m); case THREAD: thread_step(m); return 0; case SINK: sink_step(m); return 0; case SKIP: return skip_step(m); case SIDER: return sider_step(m);
    case MIMIC: {      /* a case, but for one eye that opens now and then */
        m->t += m->state ? -STEP : STEP; loose(m, 5.5f, m->state ? 11 : 9, 0); if (!m->state) { m->vx = 0; if (fabsf(dx) < 24 && fabsf(dy) < 13 && h.state != OUT && h.safe <= 0) { m->state = 1; m->t = .45f; m->vy = -120; face(m); sfx(S_GROWL, 1); quake(m->x, m->y, .08f); } return 0; }
        if (m->vy != 0) return m->t < .3f; m->vx = 0; if (m->t > 0) return m->t < .3f; if (!floor_ahead(m, m->x + (dx > 0 ? 14 : -14), dx > 0 ? 1 : -1) || h.state == OUT) { m->t = .3f; face(m); if (rnd(0, 1) < .5f) m->vy = -90; return 1; } face(m); m->vy = -150; m->vx = m->dir * 74; m->t = .2f; if (on_view(m->x, m->y)) sfx(S_STEP, 1); return 1; }
    case WELDER: {      /* its feet hold on to the ceiling. A second and a half of sparks, then it has to cool */
        int ty = cellof(m->y - 15); if (!solid(tx, ty)) { loose(m, 5, 12, 0); if (m->vy == 0) { beaten(m, 0); return 0; } return 1; } m->vy = 0; m->y = (ty + 1) * T + 13; m->t += STEP; float nx = m->x + m->dir * 27 * STEP; int fx = cellof(nx + m->dir * 7); if (!solid(fx, ty) || solid(fx, ty + 1) || at(fx, ty + 1) == 'H') m->dir = (int8_t)-m->dir; else m->x = nx;
        float c = fmodf(m->t, 3.2f); int on = c > 1.7f; if (on && !m->state && on_view(m->x, m->y)) sfx(S_STEAM, .7f); m->state = (uint8_t)on; if (on && on_view(m->x, m->y) && (int)(m->t * 8) != (int)((m->t - STEP) * 8)) { Item *g = put(GLOB, m->x + rnd(-2, 2), m->y + 3); if (g) { g->dir = 2; g->vx = rnd(-9, 9); g->vy = 20; g->state = (uint8_t)(m - s_item); } } return 1; }
    case ECHOER: {
        if (h.state == OUT || h.state == ENTER || m->lay != s_lay) return 0; trail_step(); if (m->state != 1) { m->t -= STEP; if (m->t > 0) trail_reset(); if (s_trailn < NECHO) return 0; m->state = 1; m->t = 0; m->x = s_trail[s_traili].x; m->y = s_trail[s_traili].y; puffs(m->x, m->y, 16, RGB(116, 62, 136)); sfx(S_STEAM, 1); return 0; }
        m->t += STEP; if (s_trailn < NECHO) { m->state = 0; m->t = 2; puffs(m->x, m->y, 10, RGB(116, 62, 136)); return 0; } float X = s_trail[s_traili].x, Y = s_trail[s_traili].y; m->x += (X - m->x) * 14 * STEP; m->y += (Y - m->y) * 14 * STEP; if (rnd(0, 1) < .06f) bit(1, m->x + rnd(-3, 3), m->y - rnd(2, 12), 0, -14, .5f, RGB(76, 36, 104), 2); return m->t > .8f; }
    case MOUTH: {      /* vx: the ceiling it hangs from; t: how far the tongue is let down, and while it is hurt or full, the time that takes */
        int ty = cellof(m->y - 11); if (m->vx < 1) { ty = cellof(m->y - 6); while (ty > 0 && !solid(tx, ty)) ty--; m->vx = (ty + 1) * T; m->y = m->vx + 10; m->state = 0; m->t = 0; } if (!solid(tx, cellof(m->vx - 2))) { loose(m, 5, 9, 0); if (m->vy == 0) { beaten(m, 0); return 0; } return 1; }
        if (!m->state) { int n = 0; while (n < 9 && !solid(tx, cellof(m->vx) + n)) n++; float full = n * T - 20; m->t = toward(m->t, full, 60 * STEP); float tip = m->y + m->t; if (h.state != OUT && h.state != ENTER && h.safe <= 0 && fabsf(dx) < 4.5f && h.y - h.h < tip && h.y > m->y + 14 && m->t > 8) { m->state = 1; h.state = FREE; h.rope = -1; sfx(S_GULP, 1); s_shake = fmaxf(s_shake, .08f); } return fabsf(dy) < 14; }
        if (m->state == 1) {      /* it has you. Any blow of yours makes it let go: early, or up where you want to be */
            if (h.state == OUT || h.state == ENTER || h.state == HANG || h.state == MANTLE || fabsf(dx) > 14) { m->state = 2; m->t = 1.6f; return 0; } if (h.strike > .06f && h.strike < .2f) { m->state = 2; m->t = 2.6f; h.vy = -110; h.coyote = .1f; sparks(h.x, h.y - 15, 8, 90, RGB(255, 112, 144)); sfx(S_HIT, 1); return 0; }
            walk_x((m->x - h.x) * 12 * STEP); h.vx = 0; h.vy = -52; h.ground = 0; h.coyote = 0; h.rising = 0; m->t = h.y - h.h - m->y; if (m->t < 3) { m->state = 2; m->t = 2.6f; s_by = MOUTH; hero_hurt(m->x, 1); sfx(S_GULP, 1); } return 0; }
        m->t -= STEP; if (m->t <= 0) { m->state = 0; m->t = 0; } return fabsf(dy) < 14 && m->t < 1.5f; }
    case GRUB: {      /* 0 goes under the floor, 1 is about to come up, 2 is out, 3 has lost its floor */
        int ty = cellof(m->y + 1); if (m->state != 3 && !solid(tx, ty)) { m->state = 3; m->vy = 0; } if (m->state == 3) { loose(m, 4, 13, 0); m->vx = 0; if (m->vy == 0 && solid(tx, cellof(m->y + 1))) { m->state = 0; m->t = 1.5f; } return 1; }
        m->t -= STEP; if (!m->state) { if (m->t > 0 || h.state == OUT || fabsf(dx) > 96 || fabsf(dy) > 5 || !h.ground) return 0; if (fabsf(dx) < 4) { m->state = 1; m->t = .5f; sfx(S_SCRAPE, 1); quake(m->x, m->y, .1f); return 0; } int s = dx > 0 ? 1 : -1, fx = cellof(m->x + s * 6); if (at(fx, ty) != '#' || solid(fx, ty - 1) || steel(fx, ty)) return 0; m->x += s * 58 * STEP; m->dir = (int8_t)s; if (!(s_tick & 7)) bit(3, m->x + rnd(-4, 4), m->y - 1, rnd(-18, 18), rnd(-60, -20), .3f, CHIP[SKIN][s_tick >> 3 & 1], 1); if (!(s_tick & 31)) sfx(S_STEP, .7f); return 0; }
        if (m->state == 1) { if (rnd(0, 1) < .15f) bit(3, m->x + rnd(-5, 5), m->y - 1, rnd(-40, 40), rnd(-110, -40), .4f, CHIP[SKIN][s_tick & 1], 2); if (m->t <= 0) { m->state = 2; m->t = 1.5f; sfx(S_ROAR, .6f); chips(m->x, m->y - 3, 9, 100); crush(m->x - 5, m->y - 15, m->x + 5, m->y, 0, m, 1); } return 0; }
        if (m->t <= 0) { m->state = 0; m->t = 1.4f; dust(m->x, m->y, 4, 30, 10); return 0; } if (h.state != OUT && h.safe <= 0 && m->t < 1.42f && m->t > .15f && fabsf(dx) < 8 && h.y > m->y - 15 && h.y - h.h < m->y) { s_by = GRUB; hero_hurt(m->x, 1); } return 0; }
    case SWARM: {      /* dir: how many are left; state 1: scattered, and harmless until they find each other */
        m->t += m->state ? -STEP : STEP; if (m->dir < 2) m->dir = 12; if (m->state) { if (m->t <= 0) { m->state = 0; m->t = rnd(0, 3); } } float l = sqrtf(dx * dx + (dy - 6) * (dy - 6)) + 1, v = m->state ? 0 : l < 100 && h.state != OUT ? 31 : 0; m->vx = toward(m->vx, dx / l * v, 70 * STEP); m->vy = toward(m->vy, (dy - 6) / l * v + 9 * sinf(s_time * 2.3f + m->x * .05f), 70 * STEP); float nx = m->x + m->vx * STEP, ny = m->y + m->vy * STEP; if (!solid(cellof(nx), cellof(m->y - 4)) && !liq(nx, m->y)) m->x = nx; if (!solid(cellof(m->x), cellof(ny - 4)) && !liq(m->x, ny + 4)) m->y = ny; if (!m->state && l < 60 && !(s_tick & 63)) sfx(S_FLAP, .25f); return !m->state; }
    case BOMBER: {      /* back and forth up there, and one for you whenever you are below */
        m->t -= STEP; m->vy = 0; float nx = m->x + m->dir * (m->state ? 12 : 33) * STEP; if (solid(cellof(nx + m->dir * 8), cellof(m->y - 5)) || (fabsf(dx) > 130 && dx * m->dir < 0)) m->dir = (int8_t)-m->dir; else m->x = nx; m->y += sinf(s_time * 3 + m->x * .03f) * 5 * STEP;
        if (m->state) { if (m->t <= 0) { Item *b = put(BOMB, m->x, m->y + 6); if (b) { b->t = 1.25f; b->state = 1; b->vx = m->dir * 14; } sfx(S_LATCH, 1); m->state = 0; m->t = 3.4f; } return 1; }
        if (m->t <= 0 && fabsf(dx) < 26 && dy > 18 && dy < 110 && h.state != OUT) { for (int y = cellof(m->y + 2); y < cellof(h.y - 6); y++) if (solid(tx, y)) return 1; m->state = 1; m->t = .4f; sfx(S_FUSE, 1); } return 1; }
    } return 0;
}
