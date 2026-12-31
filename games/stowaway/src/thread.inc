/* The Stretched: one of the crew, torn out into cords between ceiling and floor. It hunts.
 * It hangs still till somebody is seen near it; then it goes hand over hand along the ceiling after him, slowly, and never stops. From afar an arm shoots out along a line it has shown, and
 * drags him in; near by it draws itself tight and comes down on the floor, and the shock runs along it both ways. Only when it lies there, or when its hand is stuck in the hull, can it be hurt:
 * five blows. With every one it is faster. THREAD  y the floor, vx how far it is up to the ceiling, state and t; all else is in s_th, for there is never more than one on a deck */
enum { TH_SLEEP, TH_WAKE, TH_HUNT, TH_TELL, TH_SLAM, TH_DOWN, TH_RISE, TH_AIM, TH_REACH, TH_STUCK, TH_DRAG, TH_BACK, TH_DIE };
#define TH_LIFE 5
static struct { Item *m; float hx[2], hy[2], sx[2], sy[2], gx[2], gy[2], g[2], bx, by, vx, vy, px, py, fx, lx, ly, tx, ty, inv, rest, open_, wave[2], hurt; int8_t arm, hp, wd[2], swing; } s_th;
static float ease1(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
static void th_state(Item *m, int s) { m->state = (uint8_t)s; m->t = 0; }
static float th_wild(void) { return (TH_LIFE - s_th.hp) * .25f; }      /* 0 at first, 1 when one blow is left */
static void th_send(int k, float x, float y, float secs) { s_th.sx[k] = s_th.hx[k]; s_th.sy[k] = s_th.hy[k]; s_th.gx[k] = x; s_th.gy[k] = y; s_th.g[k] = -secs; }      /* a hand goes there; g counts up to 0 */
static void th_die(Item *m) { if (m->state == TH_DIE) return; th_state(m, TH_DIE); s_freeze = .12f; sfx(S_CORD, 1); sfx(S_LOST, 1); quake(m->x, m->y, .3f); }
static int th_deaf(const Item *m) { return s_th.m == m && (m->state == TH_DIE || s_th.inv > 0); }
static int thread_beaten(Item *m, float vx) {
    (void)vx; if (s_th.m != m || m->state == TH_DIE) return 1; const int open_ = m->state == TH_DOWN || m->state == TH_STUCK || m->state == TH_DRAG;
    if (!open_ && !s_rough) { sfx(S_CLINK, .6f); sparks(m->x, m->y - 20, 4, 60, RGB(170, 190, 220)); if (m->state == TH_SLEEP) th_state(m, TH_WAKE); else if (m->state == TH_HUNT) s_th.rest = 0; return 1; }      /* the cords give, and it knows where you are */
    if (s_th.inv > 0) return 1; s_th.inv = s_rough ? .7f : .3f; s_th.hp -= s_rough ? 2 : 1; s_th.hurt = .16f; s_freeze = .06f; sparks(s_th.bx, s_th.by + 6, 12, 130, RGB(216, 255, 240)); for (int i = 0; i < 9; i++) bit(3, s_th.bx + rnd(-6, 6), s_th.by + rnd(0, 14), rnd(-90, 90), rnd(-120, 0), rnd(.4f, .9f), i & 1 ? RGB(185, 200, 220) : RGB(53, 207, 174), 1);
    if (s_th.hp <= 0) { th_die(m); return 1; } sfx(S_HIT, 1); sfx(S_CORD, .8f); if (m->state == TH_DRAG) { th_state(m, TH_BACK); th_send(s_th.arm, m->x + (s_th.arm ? 13 : -13), m->y - m->vx, .3f); } return 1;
}
/* the deck has turned over: it drops to what is the floor now, and its hands find the new ceiling */
static void th_turned(Item *m) { if (s_th.m != m || m->vx < 1) return; const float C = m->y - m->vx; for (int k = 0; k < 2; k++) { s_th.hx[k] = m->x + (k ? 9 : -9); s_th.hy[k] = C; s_th.g[k] = 0; s_th.wd[k] = 0; } s_th.bx = s_th.px = s_th.fx = m->x; s_th.by = fmaxf(C + 23, m->y - 56); s_th.py = m->y - 17; s_th.vx = s_th.vy = 0; s_th.swing = 0; if (m->state > TH_WAKE && m->state != TH_DIE) { th_state(m, TH_HUNT); s_th.rest = .8f; } }
/* may its middle be there? The same ceiling and the same floor, and nothing between */
static int th_fits(const Item *m, float x) { const int c = cellof(m->y - m->vx + 1), f = cellof(m->y - 1), tx = cellof(x); if (!solid(tx, c - 1) || !solid(tx, f + 1)) return 0; for (int y = c; y <= f; y++) if (solid(tx, y) || at(tx, y) == '^') return 0; return 1; }
/* how far an arm gets on that line before it meets the hull */
static void th_ray(float x, float y, float *tx, float *ty) { const float dx = *tx - x, dy = *ty - y, l = sqrtf(dx * dx + dy * dy) + .1f; float d = 0; const float far = fminf(l + 26, 128); while (d < far && !solid(cellof(x + dx / l * d), cellof(y + dy / l * d))) d += 3; *tx = x + dx / l * d; *ty = y + dy / l * d; }
static void th_ache(float from) { if (h.safe <= 0 && h.state != OUT) { s_by = THREAD; hero_hurt(from, s_th.m && (s_th.m->state == TH_SLAM || s_th.m->state == TH_DRAG) ? 2 : 1); } }
static NOINL void th_waves(Item *m) {      /* the shock along the floor: over it one must jump */
    for (int i = 0; i < 2; i++) { if (!s_th.wd[i]) continue; float *x = &s_th.wave[i]; *x += s_th.wd[i] * (128 + 40 * th_wild()) * STEP; const int c = cellof(*x), f = cellof(m->y + 2); if (solid(c, f - 1) || !solid(c, f) || fabsf(*x - m->x) > 116) { s_th.wd[i] = 0; continue; }
        if (rnd(0, 1) < .5f) bit(3, *x, m->y - 2, rnd(-24, 24), rnd(-120, -40), rnd(.2f, .5f), rnd(0, 1) < .4f ? RGB(216, 255, 240) : RGB(53, 207, 174), 1); if (fabsf(h.x - *x) < 7 && h.y > m->y - 8 && h.y < m->y + 3) th_ache(*x);
        for (int k = 0; k < NITEM; k++) { Item *c2 = &s_item[k]; if (c2->kind == POT && fabsf(c2->x - *x) < 5 && fabsf(c2->y - m->y) < 5 && k != h.carry) pot_break(c2); } }
}
static NOINL void th_fall(Item *m) {      /* it is on the floor */
    th_state(m, TH_DOWN); sfx(S_SNAP, 1); sfx(S_THUD, 1); quake(m->x, m->y, .5f); s_freeze = .04f; crush(m->x - 14, m->y - 44, m->x + 14, m->y, 0, m, 1); for (int i = 0; i < 2; i++) { s_th.wave[i] = m->x + (i ? 12 : -12); s_th.wd[i] = i ? 1 : -1; }
    for (int i = 0; i < 26; i++) { bit(3, m->x + rnd(-24, 24), m->y - 2, rnd(-110, 110), rnd(-170, -30), rnd(.4f, 1), i % 3 ? RGB(185, 200, 220) : RGB(255, 192, 80), i % 4 ? 1 : 2); if (i & 1) bit(3, m->x + rnd(-30, 30), m->y - m->vx + 3, 0, rnd(0, 40), rnd(.5f, 1), RGB(154, 134, 200), i & 2 ? 2 : 1); } dust(m->x, m->y, 12, 100, 26);
}
static NOINL void thread_step(Item *m) {
    const int tx = cellof(m->x);
    if (m->vx < 1 || s_th.m != m) { if (s_th.m && s_th.m != m && s_th.m->kind == THREAD) { m->kind = NONE; return; } int f = cellof(m->y - 1), c; while (f < s_lh - 1 && !solid(tx, f)) f++; c = f - 1; while (c > 0 && !solid(tx, c)) c--; const int hp = s_th.m == m ? s_th.hp : TH_LIFE; m->y = f * T; m->vx = (f - c - 1) * T; m->vy = 0; memset(&s_th, 0, sizeof s_th); s_th.m = m; s_th.hp = (int8_t)hp; th_state(m, TH_SLEEP);
        for (int k = 0; k < 2; k++) { s_th.hx[k] = m->x + (k ? 9 : -9); s_th.hy[k] = m->y - m->vx; } s_th.bx = s_th.px = s_th.fx = m->x; s_th.by = m->y - m->vx + 24; s_th.py = m->y - 20; }
    const float C = m->y - m->vx, F = m->y, dx = h.x - m->x, ad = fabsf(dx), w = th_wild(); const int here = h.state != OUT && h.state != ENTER && h.y > C && h.y - h.h < F + 2, st = m->state; m->t += STEP; s_th.inv -= STEP; s_th.hurt -= STEP;
    if (st != TH_DIE && (!solid(tx, cellof(F + 2)) || !solid(tx, cellof(C - 2)))) th_die(m);      /* nothing left to hold on to */
    /* the hands */
    for (int k = 0; k < 2; k++) if (s_th.g[k] < 0) { const float was = s_th.g[k]; s_th.g[k] = fminf(0, was + STEP); const float u = clampf(STEP / -was, 0, 1); s_th.hx[k] += (s_th.gx[k] - s_th.hx[k]) * u; s_th.hy[k] += (s_th.gy[k] - s_th.hy[k]) * u; if (s_th.g[k] >= 0 && st == TH_HUNT) { sfx(S_CORD, .16f); bit(3, s_th.hx[k], C + 2, rnd(-10, 10), rnd(0, 20), .5f, RGB(154, 134, 200), 1); } }
    /* the eye: it sees you before you are near */
    { const float ex = here ? h.x - s_th.bx : 40 * sinf(s_time * .7f), ey = here ? h.y - 8 - s_th.by : 20, l = sqrtf(ex * ex + ey * ey) + 1, q = st == TH_SLEEP ? 2 : 7; s_th.lx += (ex / l - s_th.lx) * q * STEP; s_th.ly += (ey / l - s_th.ly) * q * STEP; }
    const float rest = fmaxf(C + 23, F - 56); float wantx = m->x + 2.6f * sinf(s_time * 1.25f), wanty = rest, py = F - 17, k_ = 34, open_ = .25f + .1f * sinf(s_time * 2);
    switch (st) {
    case TH_SLEEP: open_ = 0; if (here && ad < 92 && on_view(m->x, C + 24) && m->t > .4f) { th_state(m, TH_WAKE); sfx(S_GROWL, 1); sfx(S_TENSE, .7f); } break;
    case TH_WAKE: wantx += sinf(m->t * 60) * 1.4f; open_ = m->t; if (m->t > 1.1f) { th_state(m, TH_HUNT); s_th.rest = .5f; } break;
    case TH_HUNT: { float ux, uy; den(m, &ux, &uy); ux -= m->x; const int far = !here || ad > 150; const int s = (far ? ux : dx) > 0 ? 1 : -1; if ((far ? fabsf(ux) : ad) > 9 && th_fits(m, m->x + s * 13)) m->x += s * (17 + 15 * w) * STEP; wantx = m->x + s * 4 + 2 * sinf(s_time * 3); 
        for (int k = 0; k < 2; k++) if (s_th.g[k] >= 0 && s_th.g[!k] >= 0 && fabsf(s_th.hx[k] - m->x - (k ? 8 : -8)) > 14) th_send(k, clampf(m->x + s * 13 + (k ? 6 : -6), m->x - 22, m->x + 22), C, .24f - .08f * w);
        s_th.rest -= STEP; if (here && s_th.rest <= 0 && on_view(m->x, F - 20)) { if (ad < 40) { th_state(m, TH_TELL); sfx(S_TENSE, 1); } else if (ad < 124 && h.y > C + 20) { th_state(m, TH_AIM); s_th.arm = dx > 0; sfx(S_WARN, .8f); } } } break;
    case TH_TELL: wantx = m->x + sinf(m->t * 75) * 1.5f; wanty = rest - 4 * ease1(m->t * 2); k_ = 60; open_ = .5f + m->t; if (rnd(0, 1) < .2f) bit(3, m->x + rnd(-16, 16), C + 2, 0, rnd(10, 40), .6f, RGB(154, 134, 200), 1);
        if (m->t > .75f - .2f * w) { th_state(m, TH_SLAM); sfx(S_SWING, 1); } break;
    case TH_SLAM: wanty = F - 29; k_ = 420; open_ = 1; if (m->t > .14f) th_fall(m); break;
    case TH_DOWN: wanty = F - 29 + 1.5f * sinf(m->t * 40) * expf(-m->t * 7); k_ = 90; open_ = .5f + .3f * sinf(m->t * 11); if (m->t > 1.35f - .3f * w) { th_state(m, TH_RISE); sfx(S_CORD, .6f); } break;
    case TH_RISE: if (m->t > .7f - .3f * w) { th_state(m, TH_HUNT); s_th.rest = .55f - .35f * w; } break;
    case TH_AIM: { const float lock = .42f - .1f * w; wantx = m->x - (s_th.arm ? 5 : -5); open_ = .6f; if (!s_th.swing) { s_th.swing = 1; th_send(s_th.arm, m->x - (s_th.arm ? 14 : -14), s_th.by - 6, .22f); } if (m->t < lock) { s_th.tx = h.x; s_th.ty = h.y - 6; th_ray(s_th.bx, s_th.by, &s_th.tx, &s_th.ty); }      /* from now on the line stays where it is */
        if (m->t > lock + .4f - .08f * w) { s_th.swing = 0; th_state(m, TH_REACH); const float ex = s_th.tx - s_th.hx[s_th.arm], ey = s_th.ty - s_th.hy[s_th.arm]; th_send(s_th.arm, s_th.tx, s_th.ty, sqrtf(ex * ex + ey * ey) / 560); sfx(S_SWING, 1); } } break;
    case TH_REACH: { const int a = s_th.arm; k_ = 60; open_ = 1; if (here && h.safe <= 0 && fabsf(h.x - s_th.hx[a]) < 9 && fabsf(h.y - 6 - s_th.hy[a]) < 11) { th_state(m, TH_DRAG); sfx(S_SNAP, 1); s_shake = fmaxf(s_shake, .15f); break; } if (s_th.g[a] >= 0) { th_state(m, solid(cellof(s_th.hx[a] + (s_th.tx > s_th.bx ? 3 : -3)), cellof(s_th.hy[a])) || solid(cellof(s_th.hx[a]), cellof(s_th.hy[a] + 3)) ? TH_STUCK : TH_BACK); if (m->state == TH_STUCK) { quake(s_th.hx[a], s_th.hy[a], .2f); sfx(S_BREAK, .8f); chips(s_th.hx[a], s_th.hy[a], 7, 70); } else th_send(a, m->x + (a ? 12 : -12), C, .3f); } } break;
    case TH_STUCK: wantx = m->x + sinf(m->t * 26) * 2; open_ = .8f; if (m->t > 1.05f - .3f * w) { th_state(m, TH_BACK); th_send(s_th.arm, m->x + (s_th.arm ? 12 : -12), C, .3f); } break;
    case TH_DRAG: { const int a = s_th.arm, s = m->x > h.x ? 1 : -1; open_ = 1; if (h.state == OUT || h.safe > 0) { th_state(m, TH_BACK); th_send(a, m->x + (a ? 12 : -12), C, .3f); break; } if (h.state != FREE) h.state = FREE; h.cool = .2f; h.rope = -1; h.vx = 0; h.vy = fminf(h.vy, 10); const int stop = walk_x(s * (150 + 60 * w) * STEP); s_th.hx[a] = h.x; s_th.hy[a] = h.y - 7; s_th.g[a] = 0;      /* a blow in time, and it lets go */
        if (fabsf(h.x - m->x) < 13 || stop || m->t > 1) { th_ache(m->x); h.vx = -s * 150; h.vy = -200; quake(h.x, h.y, .3f); sfx(S_HIT, 1); th_state(m, TH_BACK); th_send(a, m->x + (a ? 12 : -12), C, .3f); } } break;
    case TH_BACK: if (m->t > .55f - .2f * w) { th_state(m, TH_HUNT); s_th.rest = .7f - .45f * w; } break;
    case TH_DIE: { const float u = m->t; k_ = 50; open_ = 1; wanty = u < .7f ? rest + sinf(u * 90) * 3 : F - 24; wantx = m->x + sinf(u * 80) * 3; if (u > .7f) { k_ = 200; py = F - 12; } if (u < .7f && rnd(0, 1) < .3f) { bit(3, s_th.bx + rnd(-8, 8), s_th.by + rnd(4, 30), rnd(-100, 100), rnd(-90, 30), rnd(.4f, .9f), rnd(0, 1) < .5f ? RGB(185, 200, 220) : RGB(53, 207, 174), 1); if (rnd(0, 1) < .3f) sfx(S_CORD, .5f); } if (u >= .7f && u - STEP < .7f) for (int k = 0; k < 2; k++) th_send(k, m->x + (k ? 26 : -26), F - 2, .2f);
        if (u < 1.05f) break; m->kind = NONE; s_th.m = 0; s_log.beaten++; sfx(S_THUD, 1); sfx(S_GLASS, .8f); quake(m->x, F, .45f); dust(m->x, F, 16, 90, 26); for (int i = 0; i < 44; i++) { static const uint16_t K[5] = { RGB(238, 244, 250), RGB(127, 143, 180), RGB(185, 200, 220), RGB(53, 207, 174), RGB(143, 245, 207) }; bit(3, m->x + rnd(-16, 16), F - rnd(3, 26), rnd(-130, 130), rnd(-200, 0), rnd(.6f, 1.5f), K[i % 5], i % 3 ? 2 : 1); }
        Item *b = put(BIG, m->x, F - 16); if (b) { b->vy = -170; b->state = 1; } for (int i = 0; i < 6; i++) { Item *c = put(COIN, m->x, F - 14); if (c) { c->vx = (i - 2.5f) * 34; c->vy = -140 - 20 * (i & 1); c->state = 1; } } return; }
    }
    if (st == TH_HUNT || st == TH_TELL || st == TH_WAKE) { if (here && ad < 9 && h.y > s_th.by - 8 && h.y - h.h < F - 6) th_ache(m->x); }
    s_th.open_ += (clampf(open_, 0, 1) - s_th.open_) * 14 * STEP; { const float d = expf(-STEP * (k_ > 150 ? 22 : 7)); s_th.vx = (s_th.vx + (wantx - s_th.bx) * k_ * STEP * (k_ > 150 ? 4 : 1)) * d; s_th.vy = (s_th.vy + (wanty - s_th.by) * k_ * STEP * (k_ > 150 ? 4 : 1)) * d; s_th.bx += s_th.vx * STEP * 6; s_th.by += s_th.vy * STEP * 6; }
    s_th.px += (m->x - (s_th.bx - m->x) * .4f - s_th.px) * 6 * STEP; s_th.py += (py - s_th.py) * (st == TH_SLAM ? 40 : 8) * STEP; s_th.fx += (m->x - s_th.fx) * 2.2f * STEP; th_waves(m);
}
