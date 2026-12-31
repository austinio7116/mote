/* The five new great ones. No two are fought, or beaten, the same way:
 *   the Unfinished  has no weapon but what comes along its belt; knock the next part off its hook and it comes down after it
 *   the Copy        does what you do, on the other side of the middle; stand where its spikes are about to be. Then the Giant is out: make it miss
 *   the Swarm       cannot be hit at all; a barrel under its fist scatters it, and then there is the bright one
 *   the Climber     comes up the shaft. Six barrels on the way, five blows each, and only those you strike or throw: all six are its end. Whoever leaves some finds it at the top, where it tears the floor open
 *   the Ship        fires curtains of light; hang on its four plugs till they come out */
#define NMOTE 96
#define NPAST 14
#define BELT 78      /* how high over the floor */
static union {
    struct { int16_t x[NTRAIL], y[NTRAIL]; uint8_t at; float to, pitch, pull; int8_t fed;  uint8_t over, up; float hx, ax, cy; } eel;
    struct { float px, ax, ay, t, spin, aim, kick, wave[2]; int8_t pk, w, uses, next, dir, held; } six;
    struct { struct { int16_t x, y; uint8_t row, cell; int8_t face; } p[NPAST]; float swap, shot, run, wave[2]; uint8_t at, tick, side, leaps, n, fed, near, ran; } two;
    struct { int16_t x[NMOTE], y[NMOTE]; float ax, ay, keg; uint8_t at, chute, again; } bee;
    struct { float reach[2], t[2], ax[2], next, back, keg; int8_t on[2], top, chute; } up;      /* top: 1 you stand up there, 2 the floor is open */
    struct { float pull[4], t, len, still; int16_t bx[10]; int8_t n, step, held, wave, out; } ship;
} s_g;
#define s_eel s_g.eel
static int s_g_top(void) { return s_boss.kind == WORM && s_g.up.top == 2; }
#define FLOORY ((s_lh - 2) * (float)T)
#define MIDX (s_lw * T * .5f)
/* The first great one has two speeds. Those after it reach the second sooner, and have a last stage with something you have not seen */
static int fast_now(void) { return s_boss.kind == HORN ? s_boss.hp * 2 < s_boss.max : s_boss.kind == WORM ? s_boss.hp * 3 < s_boss.max * 2 || h.y < s_lh * T * .66f : s_boss.hp * 3 < s_boss.max * 2; }
static int last_now(void) { return s_boss.kind == HORN ? 0 : s_boss.kind == WORM ? h.y < s_lh * T * .38f : s_boss.hp * 3 <= s_boss.max; }
static void ache(float x, float y) { if (h.state != OUT) { if (h.safe <= 0) s_by = BOSS; hero_hurt(x, 1); } (void)y; }
static int on_hero(float x0, float y0, float x1, float y1) { return h.x + HALF - 1 > x0 && h.x - HALF + 1 < x1 && h.y > y0 && h.y - h.h < y1; }
/* ---- the Unfinished. 0 hovers with nothing, 1 takes aim, 2 strikes, 3 lies open, 4 fits a part */
static void six_part(float x) { s_g.six.pk = (int8_t)(1 + s_g.six.next++ % 3); s_g.six.dir = x < MIDX ? 1 : -1; s_g.six.px = s_g.six.dir > 0 ? 6 : s_lw * T - 6; }
static void six_drop(Item *m) { m->state = 3; m->t = fast_now() ? 2.5f : 3; m->vy = -60; s_g.six.w = 0; sfx(S_ROAR, 1); }
static void six_fit(Item *m) { s_g.six.w = s_g.six.pk; s_g.six.pk = 0; s_g.six.uses = s_g.six.w == 2 ? 2 : 3; m->state = 4; m->t = .7f; sfx(S_LATCH, 1); sparks(s_g.six.px, FLOORY - BELT + 20, 12, 120, RGB(255, 236, 150)); }
/* its gun turns with you, tilts to you (aim: down from level, whichever way it faces) and is held in close when you are near, so that the muzzle always points at what it shoots at */
static void six_aim(Item *m, float quick) {
    float dx = h.x - m->x; if (fabsf(dx) > 9) m->dir = dx > 0 ? 1 : -1; float out = clampf(fabsf(dx) - 16, 2, 32), X = m->x + m->dir * out, Y = m->y - 9 - (32 - out) * .25f; s_g.six.ax += (X - s_g.six.ax) * 12 * STEP; s_g.six.ay += (Y - s_g.six.ay) * 12 * STEP;
    float u = (h.x - s_g.six.ax) * m->dir, v = h.y - 7 - s_g.six.ay, a = clampf(atan2f(v, fmaxf(u, .1f)), -1.1f, 1.57f); s_g.six.aim = toward(s_g.six.aim, a, quick * STEP);
}
static void six_fire(Item *m, float speed) { float c = cosf(s_g.six.aim) * m->dir, s = sinf(s_g.six.aim), x = s_g.six.ax + c * 18, y = s_g.six.ay + s * 18; shoot(SHOT, x, y, c * speed, s * speed, m); sfx(S_BOLT, 1); for (int i = 0; i < 6; i++) bit(0, x, y, c * rnd(30, 130) - s * rnd(-50, 50), s * rnd(30, 130) + c * rnd(-50, 50), .22f, i & 1 ? RGB(255, 236, 200) : RGB(255, 110, 90), 1); s_g.six.kick = 1; m->x -= m->dir * 2; }
static void six_step(Item *m, int fast) {
    float F = FLOORY, hover = F - 27 + 2.5f * sinf(s_time * 2.6f); int w = s_g.six.w; s_g.six.spin += STEP * (w == 1 && m->state == 2 ? 26 : 9); s_g.six.kick = toward(s_g.six.kick, 0, 7 * STEP); s_g.six.held = 0;
    for (int i = 0; i < 2; i++) { float *x = &s_g.six.wave[i]; if (*x <= 0) continue; *x += (i ? 112 : -112) * STEP; if (*x < T + 4 || *x > (s_lw - 1) * T - 4) { *x = 0; continue; } if (rnd(0, 1) < .3f) dust(*x, F, 2, 30, 16); if (fabsf(h.x - *x) < 6 && h.y > F - 8) ache(*x, 0); }
    if (s_g.six.pk) { float to = m->x - s_g.six.px; if (fabsf(to) > 22) s_g.six.px += (to > 0 ? 1 : -1) * (fast ? 58 : 44) * STEP; else if (m->state == 0) { six_fit(m); return; } }
    switch (m->state) {
    case 0: m->y = toward(m->y, hover, 70 * STEP); if (!s_g.six.pk && m->t <= 0) six_part(m->x < MIDX ? s_lw * T : 0); if (s_g.six.pk) { m->x = clampf(m->x + (s_g.six.px > m->x ? 1 : -1) * 13 * STEP, 40, s_lw * T - 40); m->dir = s_g.six.px > m->x ? 1 : -1; } else face(m); break;
    case 4: m->y = toward(m->y, hover, 70 * STEP); s_g.six.ax = m->x + m->dir * 26; s_g.six.ay = m->y - 8; if (m->t <= 0) { m->state = 1; m->t = w == 3 ? 1.3f : .75f; } break;
    case 1: if (w == 2) { m->y = toward(m->y, hover, 70 * STEP); six_aim(m, 5); } else { face(m); } if (w == 2) ; else if (w == 3) { m->y = toward(m->y, F - 38, 90 * STEP); if (m->t > .38f) m->x = clampf(toward(m->x, h.x, (fast ? 104 : 84) * STEP), 34, s_lw * T - 34); s_g.six.ax = m->x; s_g.six.ay = m->y + 14; } else { m->y = toward(m->y, hover, 70 * STEP); float X = m->x + m->dir * (w == 1 ? 30 : 32), Y = w == 1 ? F - 11 : m->y - 8; s_g.six.ax += (X - s_g.six.ax) * 9 * STEP; s_g.six.ay += (Y - s_g.six.ay) * 9 * STEP; } if (w == 1 && rnd(0, 1) < .3f) bit(0, s_g.six.ax, F - 1, -m->dir * rnd(20, 90), rnd(-90, -20), .3f, RGB(255, 220, 110), 1);
        if (m->t <= 0) { m->state = 2; m->t = w == 1 ? 1.35f : w == 2 ? 1.5f : .75f; s_g.six.t = 0; sfx(w == 1 ? S_SURGE : w == 3 ? S_SWING : S_LATCH, 1); s_g.six.px += 0; m->vx = m->dir * clampf(fabsf(h.x - m->x) + 34, 70, 150); } break;
    case 2: { float was = s_g.six.t; s_g.six.t += STEP; float t = s_g.six.t;
        if (w == 1) { float k = sinf(clampf(t / 1.35f, 0, 1) * 3.14159f), X = clampf(m->x + m->dir * 30 + (m->vx - m->dir * 30) * k, T + 10, (s_lw - 1) * T - 10); s_g.six.ax = X; s_g.six.ay = F - 11; if (rnd(0, 1) < .6f) bit(0, X, F - 1, -m->dir * rnd(20, 130), rnd(-130, -20), .35f, rnd(0, 1) < .5f ? RGB(255, 220, 110) : RGB(255, 255, 230), 1); if (on_hero(X - 10, F - 20, X + 10, F)) ache(X, F); }
        if (w == 2) { m->y = toward(m->y, hover, 70 * STEP); float u = fmodf(t, .44f); int k = (int)(t / .44f); if (k < 3 && u < .26f) six_aim(m, fast ? 4.5f : 3.5f); else if (k < 3) s_g.six.held = 1; if (k < 3 && (int)(was / .44f + .13636f) != (int)(t / .44f + .13636f)) six_fire(m, fast ? 178 : 150); }      /* three shots: it follows you, holds its aim for a moment, and fires along it */
        if (w == 3) { float k = t < .16f ? t / .16f : t < .45f ? 1 : 1 - (t - .45f) / .3f; s_g.six.ax = m->x; s_g.six.ay = m->y + 14 + (F - 13 - m->y - 14) * clampf(k, 0, 1); if (t < .2f && on_hero(m->x - 14, m->y, m->x + 14, s_g.six.ay + 13)) ache(m->x, 0); if (was < .16f && t >= .16f) { crush(m->x - 14, F - 20, m->x + 14, F, 0, m, 1); quake(m->x, F, .4f); sfx(S_THUD, 1); dust(m->x, F, 12, 110, 28); if (fast) for (int s = 0; s < 2; s++) s_g.six.wave[s] = m->x + (s ? 18 : -18); } }
        if (m->t <= 0) { if (--s_g.six.uses > 0) { m->state = 1; m->t = w == 3 ? .95f : fast ? .45f : .6f; if ((fast || s_g.six.uses == 1) && !s_g.six.pk) six_part(m->x < MIDX ? s_lw * T : 0); } else { chips(s_g.six.ax, s_g.six.ay, 10, 110); sfx(S_BREAK, 1); s_g.six.w = 0; m->state = 0; m->t = .7f; } } break; }
    case 3: { m->vy = fminf(m->vy + 700 * STEP, 260); m->y += m->vy * STEP; if (m->y > F) { if (m->vy > 60) { quake(m->x, F, .4f); sfx(S_THUD, 1); dust(m->x, F, 14, 100, 26); chips(m->x, F - 10, 6, 100); } m->y = F; m->vy = 0; } if (rnd(0, 1) < .1f) bit(0, m->x + 8 * m->dir * -1, m->y - 36, rnd(-50, 50), rnd(-70, -10), .4f, RGB(255, 224, 130), 1); if (rnd(0, 1) < .05f) bit(1, m->x + rnd(-12, 12), m->y - 38, 0, -26, .8f, RGB(110, 110, 134), 2); if (m->t <= 0) { s_g.six.pk = (int8_t)(1 + s_g.six.next++ % 3); s_g.six.px = m->x; six_fit(m); m->t = 1; }      /* it always has one more part to hand */ break; }
    }
}
/* the part on its hook */
static int six_lash(float x0, float y0, float x1, float y1) { float x = s_g.six.px, y = FLOORY - BELT; if (!s_g.six.pk || x1 < x - 14 || x0 > x + 14 || y1 < y || y0 > y + 40) return 0; chips(x, y + 26, 14, 130); sparks(x, y + 24, 14, 150, RGB(255, 236, 150)); sfx(S_BREAK, 1); s_g.six.pk = 0; s_freeze = .07f; six_drop(s_boss.m); return 1; }
/* ---- the Copy. 0 in the suit, on the other side of the middle, 1 the suit bursts, and then the Giant: 2 comes after you on its knuckles, 3 open, 4 crouches, 5 leaps, 6 draws back, 7 swipes, 8 spits, 9 roars, 10 runs you down.
 * It lies open only when it has missed. Two pairs of traps, one of each pair up at a time; they never stop, and it can be made to land on them */
static float two_trap(int i) { static const int8_t C[4] = { 3, 6, 11, 14 }; return C[i] * T + 6; } static int two_up(int i) { return (i == 0 || i == 2) == !s_g.two.side; }
static float two_rise(int i) { if (s_boss.m->state == 1) return 0; float s = s_g.two.swap; int up = two_up(i); return s < 0 ? 0 : up ? s < .12f ? s / .12f : 1 : s > 2.7f ? .22f + .08f * sinf(s_time * 60) : s < .15f ? 1 - s / .15f : 0; }
static void two_do(Item *m, int state, float t) { m->state = (uint8_t)state; m->t = t; s_g.two.run = 0; }
static void two_after(Item *m, float open) { if (h.safe > .5f || h.state == OUT) two_do(m, 2, .7f); else two_do(m, 3, open); }      /* it struck home, or it missed */
static void two_wave(float x) { for (int i = 0; i < 2; i++) s_g.two.wave[i] = x + (i ? 20 : -20); }
static void two_step(Item *m, int fast) {
    float F = FLOORY, W = s_lw * T; int last = last_now();
    if (m->state != 1) { s_g.two.swap += STEP; if (s_g.two.swap > 3.4f) { s_g.two.swap = 0; s_g.two.side ^= 1; sfx(S_LATCH, 1); for (int i = 0; i < 4; i++) if (two_up(i)) sparks(two_trap(i), F - 2, 5, 90, RGB(255, 120, 140)); }
        for (int i = 0; i < 4; i++) if (two_up(i) && s_g.two.swap > .05f && h.state != OUT && fabsf(h.x - two_trap(i)) < 8 && h.y > F - 5) ache(two_trap(i) + (h.x < two_trap(i) ? 1 : -1), 0); }
    for (int i = 0; i < 2; i++) { float *x = &s_g.two.wave[i]; if (*x <= 0) continue; *x += (i ? 118 : -118) * STEP; if (*x < T + 4 || *x > W - T - 4) { *x = 0; continue; } if (rnd(0, 1) < .3f) dust(*x, F, 2, 30, 16); if (fabsf(h.x - *x) < 6 && h.y > F - 8) ache(*x, 0); }
    switch (m->state) {
    case 0: {
        if (++s_g.two.tick & 1) { int c, r = pose(&c), k = s_g.two.at = (uint8_t)((s_g.two.at + 1) % NPAST); s_g.two.p[k].x = (int16_t)(W - h.x); s_g.two.p[k].y = (int16_t)h.y; s_g.two.p[k].row = (uint8_t)r; s_g.two.p[k].cell = (uint8_t)c; s_g.two.p[k].face = (int8_t)-h.face; }
        int old = (s_g.two.at + 1) % NPAST; m->x += (s_g.two.p[old].x - m->x) * 30 * STEP; m->y += (s_g.two.p[old].y - m->y) * 30 * STEP; m->dir = s_g.two.p[old].face; if (h.state == OUT) break;
        if (m->t <= 0) { s_g.two.shot += STEP; if (s_g.two.shot > .5f) { s_g.two.shot = 0; m->t = 1.1f; int d = h.x > m->x ? 1 : -1; float t = .55f + fabsf(h.x - m->x) * .0024f; lob(m, m->x + d * 8, m->y - 9, h.x, t); if (++s_g.two.n & 1) lob(m, m->x + d * 8, m->y - 9, h.x + clampf(h.vx * t, -60, 60) + (fabsf(h.vx) < 20 ? d * -26 : 0), t + .15f); sfx(S_SWING, 1); } else if (rnd(0, 1) < .3f) { float a = rnd(0, 6.28f); bit(0, m->x + cosf(a) * 14, m->y - 8 + sinf(a) * 14, -cosf(a) * 50, -sinf(a) * 50, .25f, RGB(208, 112, 208), 1); } }
        for (int i = 0; i < 4; i++) { float x = two_trap(i); if (!two_up(i) || s_g.two.swap <= .05f || fabsf(m->x - x) >= 9 || m->y <= F - 5) continue; s_boss.inv = 0; boss_hit(3, m->x, m->y - 8); if (s_boss.hp <= 0) return; two_do(m, 1, .7f); m->x = clampf(m->x, 40, W - 40); m->y = F; face(m); sfx(S_ROAR, 1); quake(m->x, F, .4f); chips(m->x, F - 8, 16, 170); s_freeze = .1f; return; }
        break; }
    case 1: if (rnd(0, 1) < .7f) bit(0, m->x, m->y - 16, rnd(-170, 170), rnd(-170, 60), .45f, rnd(0, 1) < .5f ? RGB(255, 144, 56) : RGB(232, 240, 252), 1); if (m->t <= 0) { s_g.two.swap = 0; two_do(m, 2, .5f); } break;
    case 2: { float d = h.x - m->x, v = last ? 66 : fast ? 56 : 46; if (fabsf(d) > 10) face(m); if (fabsf(d) > 26) { float was = m->x; m->x = clampf(m->x + m->dir * v * STEP, 34, W - 34); s_g.two.run += fabsf(m->x - was); } if (h.state == OUT || m->t > 0) break;
        if (last && !s_g.two.ran) { s_g.two.ran = 1; two_do(m, 9, .7f); sfx(S_ROAR, 1); quake(m->x, F, .3f); break; }      /* the last stage begins with something new */
        if ((fabsf(d) < 24 && h.y < F - 34) || (fabsf(d) < 46 && s_g.two.near == 2)) { s_g.two.near = 0; two_do(m, 4, last ? .28f : .34f); s_g.two.leaps = 1; sfx(S_GROWL, 1); break; }      /* on its back, or too long at its side: up it goes */
        if (fabsf(d) < 46) { s_g.two.near++; two_do(m, 6, last ? .34f : fast ? .4f : .48f); sfx(S_GROWL, .8f); break; } if (m->t > -.45f) break;
        int k = s_g.two.n++ % (last ? 4 : 3); if (last && k == 3) { two_do(m, 9, .6f); sfx(S_ROAR, 1); quake(m->x, F, .3f); } else if (k == 1) { two_do(m, 8, .75f); s_g.two.fed = 0; sfx(S_GROWL, 1); } else { two_do(m, 4, last ? .34f : fast ? .4f : .5f); s_g.two.leaps = last ? 2 : 1; sfx(S_GROWL, 1); } break; }
    case 3: if (m->t <= 0) { two_do(m, 2, .15f); sfx(S_GROWL, 1); } break;
    case 4: face(m); if (m->t <= 0) { float t = .8f, to = clampf(h.x + h.vx * .3f, 34, W - 34); m->vx = (to - m->x) / t; m->vy = -.5f * 880 * t; two_do(m, 5, 2); sfx(S_SWING, 1); dust(m->x, F, 8, 80, 20); } break;
    case 5: m->vy += 880 * STEP; m->x += m->vx * STEP; m->y += m->vy * STEP; if (m->y < F || m->vy <= 0) break; m->y = F; quake(m->x, F, .35f); sfx(S_THUD, 1); dust(m->x, F, 14, 120, 24); two_wave(m->x);
        for (int i = 0; i < 4; i++) if (two_up(i) && fabsf(m->x - two_trap(i)) < 16) { s_boss.inv = 0; boss_hit(2, m->x, F - 10); if (s_boss.hp <= 0) return; two_do(m, 3, 2.4f); sfx(S_ROAR, 1); return; }
        if (--s_g.two.leaps > 0) two_do(m, 4, .3f); else two_after(m, last ? 1.35f : fast ? 1.5f : 1.7f); break;
    case 6: if (m->t <= 0) { two_do(m, 7, .42f); m->x = clampf(m->x + m->dir * 6, 34, W - 34); sfx(S_SWING, 1); (void)0; } break;
    case 7: if (m->t > .2f) { float a = m->x + m->dir * 54, b = m->x; if (on_hero(fminf(a, b), F - 36, fmaxf(a, b), F + 1)) ache(m->x, 0); } if (m->t <= 0) two_after(m, last ? .9f : fast ? 1.05f : 1.2f); break;
    case 8: face(m); if (!s_g.two.fed && m->t < .32f) { s_g.two.fed = 1; for (int i = -1; i < 2 + last; i++) lob(m, m->x + m->dir * 30, F - 52, h.x + i * 30, .72f + (i + 1) * .08f); sfx(S_SPIT, 1); } if (m->t <= 0) two_do(m, 2, .1f); break;
    case 9: face(m); if (rnd(0, 1) < .3f) dust(m->x, F, 2, 60, 20); if (m->t <= 0) two_do(m, 10, 3); break;
    case 10: { float v = 178 * STEP; m->x += m->dir * v; s_g.two.run += v; if (rnd(0, 1) < .3f) dust(m->x - m->dir * 20, F, 1, 40, 20); if (m->x > 36 && m->x < W - 36) break; m->x = clampf(m->x, 36, W - 36); quake(m->x, F, .5f); sfx(S_THUD, 1); chips(m->x + m->dir * 30, F - 24, 14, 150); two_do(m, 3, 1.9f); break; }
    }
}
/* ---- the Swarm. m->x, m->y: its middle. 0 a ball that drifts, 1 a fist over you, 2 the fist falls, 3 gathers itself, 4 a wave draws up at the wall, 5 the wave, 6 scattered: open, 7 a spear takes aim, 8 the spear */
static void bee_shape(int k, float *x, float *y) {
    unsigned q = (unsigned)k * 2654435769u; float a = (q >> 8 & 255) * (1 / 128.f) - 1, b = (q >> 16 & 255) * (1 / 128.f) - 1, w = k * 2.4f + s_time * (2.2f + (k & 3) * .5f); Item *m = s_boss.m; int st = m->state;
    if (st == 1 || st == 2) { *x = m->x + a * 13; *y = m->y + b * (k % 5 ? 10 : 13); if (k % 6 == 0) *y = m->y - 16 - (k & 7); return; } if (st == 4 || st == 5) { float u = a * 19; *x = m->x + u; *y = FLOORY - 2 - (b * .5f + .5f) * 20 * (1 - a * a * .7f) - 2 * sinf(s_time * 14 + u * .3f); return; }
    if (st == 7 || st == 8) { float u = a * 26, v = b * 5 * (1 - (a * .5f + .5f) * .9f); *x = m->x + s_g.bee.ax * u - s_g.bee.ay * v; *y = m->y + s_g.bee.ay * u + s_g.bee.ax * v; return; } if (st == 6 || s_boss.hp <= 0) { float r = 42 + 34 * fabsf(b); *x = m->x + cosf(w * .5f) * r * 1.3f; *y = clampf(FLOORY - 52 + sinf(w * .5f) * r * .9f, 20, FLOORY - 3); return; }
    float r = 5 + 13 * sqrtf(fabsf(a)); *x = m->x + cosf(w) * r; *y = m->y + sinf(w) * r;
}
static void bee_motes(void) { int st = s_boss.m->state; float e = st == 2 || st == 5 || st == 8 ? .62f : st == 6 ? .16f : .24f; for (int n = 0; n < NMOTE / 4; n++) { int k = s_g.bee.at = (uint8_t)((s_g.bee.at + 1) % NMOTE); float x, y; bee_shape(k, &x, &y); s_g.bee.x[k] = (int16_t)(s_g.bee.x[k] + (x * 16 - s_g.bee.x[k]) * e); s_g.bee.y[k] = (int16_t)(s_g.bee.y[k] + (y * 16 - s_g.bee.y[k]) * e); } }
static void bee_burst(Item *m) { m->state = 6; m->t = fast_now() ? 2.7f : 3.2f; m->vx = (h.x < m->x ? 1 : -1) * 22; sfx(S_ROAR, 1); s_freeze = .08f; sparks(m->x, m->y, 24, 220, RGB(208, 130, 240)); }
static void bee_step(Item *m, int fast) {
    float F = FLOORY, W = s_lw * T; bee_motes(); if ((s_g.bee.keg -= STEP) <= 0) { int n = 0; for (int i = 0; i < NITEM; i++) n += s_item[i].kind == KEG; s_g.bee.keg = fast ? 4.5f : 5.5f; if (n < 2) { s_g.bee.chute ^= 1; Item *b = put(KEG, s_g.bee.chute ? 3.5f * T : W - 3.5f * T, 5 * T); if (b) { b->state = 0; b->vy = 40; } sfx(S_LATCH, 1); } }
    switch (m->state) {
    case 0: { float to = clampf(h.x + (m->x > h.x ? 46 : -46), 30, W - 30); m->x += (to - m->x) * 1.7f * STEP; m->y += (F - 66 + 6 * sinf(s_time * 2) - m->y) * 3 * STEP; if (m->t > 0) break; int q = s_boss.n++ % (fast ? 4 : 3); if (q == 1) { m->state = 4; m->t = 1; m->dir = h.x > W / 2 ? 1 : -1; sfx(S_STEAM, 1); } else if (q == 3) { m->state = 7; m->t = .8f; sfx(S_STEAM, 1); } else { m->state = 1; m->t = 1; s_g.bee.again = 1; sfx(S_FLAP, 1); } break; }
    case 1: if (m->t > .28f) m->x = toward(m->x, clampf(h.x, 24, W - 24), (fast ? 130 : 108) * STEP); m->y += ((m->t > .28f ? F - 72 : F - 82) - m->y) * 7 * STEP; if (m->t <= 0) { m->state = 2; m->vy = 120; sfx(S_SWING, 1); } break;
    case 2: m->vy = fminf(m->vy + 1300 * STEP, 380); m->y += m->vy * STEP; if (on_hero(m->x - 14, m->y - 14, m->x + 14, m->y + 13)) ache(m->x, 0); if (m->y >= F - 12) { m->y = F - 12; m->state = 3; m->t = .75f; quake(m->x, F, .4f); sfx(S_THUD, 1); dust(m->x, F, 12, 120, 26); crush(m->x - 17, F - 24, m->x + 17, F, 0, m, 0); } break;
    case 3: if (m->t < .4f) m->y += (F - 60 - m->y) * 5 * STEP; if (m->t <= 0 && last_now() && s_g.bee.again && !(s_g.bee.again = 0)) { m->state = 1; m->t = .8f; sfx(S_FLAP, 1); break; } if (m->t <= 0) { m->state = 0; m->t = fast ? .5f : 1; } break;
    case 4: { float x = m->dir > 0 ? 22 : W - 22; m->x += (x - m->x) * 6 * STEP; m->y += (F - 10 - m->y) * 6 * STEP; if (m->t <= 0) { m->state = 5; m->x = x; m->t = 9; sfx(S_SURGE, 1); } break; }
    case 5: m->x += m->dir * (fast ? 158 : 134) * STEP; m->y = F - 10; if (rnd(0, 1) < .3f) dust(m->x, F, 1, 20, 14); if (on_hero(m->x - 13, F - 17, m->x + 13, F)) ache(m->x, 0); if (m->x < 20 || m->x > W - 20) { m->state = 3; m->t = .6f; } break;
    case 6: { m->x += m->vx * STEP; if (m->x < 40 || m->x > W - 40) m->vx = m->x < 40 ? 22 : -22; m->y += (F - 17 + 5 * sinf(s_time * 3.2f) - m->y) * 5 * STEP; if (m->t <= 0) { m->state = 0; m->t = .8f; sfx(S_FLAP, 1); } break; }
    case 7: { if (m->t > .3f) { float dx = h.x - m->x, dy = h.y - 6 - m->y, l = sqrtf(dx * dx + dy * dy) + 1; s_g.bee.ax = dx / l; s_g.bee.ay = dy / l; } m->y += (F - 84 - m->y) * 4 * STEP; if (m->t <= 0) { m->state = 8; m->t = 1.2f; sfx(S_SWING, 1); } break; }
    case 8: m->x += s_g.bee.ax * 330 * STEP; m->y += s_g.bee.ay * 330 * STEP; { float x = m->x + s_g.bee.ax * 16, y = m->y + s_g.bee.ay * 16; if (on_hero(x - 8, y - 8, x + 8, y + 8)) ache(m->x, 0); if (y > F - 2 || x < 14 || x > W - 14 || m->t <= 0) { m->x = clampf(m->x, 20, W - 20); m->state = 3; m->t = .8f; quake(x, F, .2f); sfx(S_THUD, .7f); } } break;
    }
}
/* ---- the Climber. m->y: the level of its lips. 0 below, 1 comes, 2 has swallowed something */
#define UPTOP 6      /* the row of the top floor; it is torn open from UPA to UPB */
#define UPA 5
#define UPB 8
#define UPLIP (9 * T + 5.f)      /* no higher than this: his rim stays under the ledges */
static void up_set(int x, int y, char c) { s_map[y][x] = c; dug(x, y); }      /* its floor gives way to nothing else */
/* when it is dead: what it broke is there again, or whoever falls would never get out */
static void up_mend(int all) { const int r = K_AT[K_BOSS] + WORM; for (int y = UPTOP; y < (all ? s_lh - 1 : UPTOP + 1); y++) for (int x = 1; x < s_lw - 1; x++) if (at(x, y) == '.' && r_at(r, 0, x, y) == '=') up_set(x, y, '='); }
static void up_top(Item *m) {
    if (!s_g.up.top) { if (h.state != OUT && h.ground && h.y <= UPTOP * T + 1 && m->state) s_g.up.top = 1; return; }
    if (s_g.up.top == 1) { if (m->state != 1 || m->y > UPLIP + 1) return; s_g.up.top = 2; s_g.up.keg = 1.2f; s_g.up.next = 1.6f; for (int x = UPA; x <= UPB; x++) { up_set(x, UPTOP, '.'); chips(x * T + 6, UPTOP * T + 4, 6, 150); } sfx(S_BREAK, 1); sfx(S_ROAR, 1); quake(MIDX, UPTOP * T, .5f); s_shake = .4f; s_freeze = .08f; return; }
    if ((s_g.up.keg -= STEP) > 0) return; int n = 0; for (int i = 0; i < NITEM; i++) n += s_item[i].kind == KEG; s_g.up.keg = 3.4f; if (n > 1) return; Item *b = put(KEG, s_g.up.chute ? 3.5f * T : s_lw * T - 3.5f * T, 3 * T); s_g.up.chute ^= 1; if (b) { b->state = 0; b->vy = 40; } sfx(S_LATCH, 1);
}
static void up_gulp(Item *m, float back) { m->state = 2; m->t = 1.5f; s_g.up.back = back; sfx(S_GULP, 1); quake(m->x, m->y, .4f); }
static void up_step(Item *m, int fast) {
#ifdef MOTE_HOST
    if (getenv("BW_LAZY") && !s_g.up.top) s_boss.hp = s_boss.max;      /* as if every barrel had been missed */
#endif
    float W = s_lw * T; if (m->state == 0) { s_shake = fmaxf(s_shake, m->t < 1 ? .1f : 0); if (m->t <= 0) { m->state = 1; s_g.up.next = 2.5f; sfx(S_ROAR, 1); } }
    else if (m->state == 1) { float d = m->y - h.y, v = (last_now() ? 31 : fast ? 28 : 23) + clampf((d - 54) * 1.4f, 0, 84); m->y -= v * STEP; if (rnd(0, 1) < .1f) dust(rnd(14, W - 14), m->y, 1, 30, 30); }
    else { if (m->t > .8f) m->y += s_g.up.back / .7f * STEP; if (m->t <= 0) m->state = 1; } m->y = clampf(m->y, UPLIP, (s_lh + 2) * T); up_top(m);
    int ty = cellof(m->y + 4); for (int x = 1; x < s_lw - 1; x++) if (at(x, ty) == '=') { put_tile(x, ty, '.'); chips(x * T + 6, ty * T + 4, 3, 90); if (!(x & 3)) sfx(S_BREAK, .7f); }
    for (int i = 0; i < NITEM; i++) { Item *e = &s_item[i]; if (!(e->kind == KEG || e->kind == BOMB) || i == h.carry || e->y < m->y + 8) continue; const int whole = e->kind == KEG && !e->state; float x = e->x; e->kind = NONE; if (m->state == 0) continue; if (whole) { sfx(S_GULP, .6f); continue; }      /* one nobody touched goes down whole and does nothing */ blast_new(x, m->y + 8, 1); sparks(x, m->y + 6, 20, 220, RGB(255, 208, 96)); sfx(S_BOOM, 1); s_boss.inv = 0; boss_hit(5, x, m->y); if (s_boss.hp <= 0) return; }
    if (h.state != OUT && h.y > m->y + 10) { int s = h.safe > 0; ache(h.x - h.face, 0); if (!s || h.y > m->y + 16) { h.state = FREE; h.vy = -345; h.vx = s_g.up.top == 2 ? (h.x < MIDX ? -72 : 72) : (MIDX - h.x) * .8f; h.rising = 1; h.rope = -1; up_gulp(m, 26); } }
    if (m->state == 1 && (s_g.up.next -= STEP) <= 0) { int s = h.x > MIDX; s_g.up.next = fast ? 2.4f : 3.3f; if (!s_g.up.on[s]) { s_g.up.on[s] = 1; s_g.up.t[s] = 0; s_g.up.ax[s] = s_g.up.top == 2 ? clampf(s ? s_lw * T - h.x : h.x, 24, 52) : 25; sfx(S_WARN, 1); } if (fast && !s_g.up.on[!s] && (last_now() || rnd(0, 1) < .5f)) { s_g.up.on[!s] = 1; s_g.up.t[!s] = -.45f; s_g.up.ax[!s] = s_g.up.top == 2 ? 40 : 25; } }
    for (int s = 0; s < 2; s++) { float to = 29 + 3 * sinf(s_time * 1.9f + s * 2); if (s_g.up.on[s]) { float t = s_g.up.t[s] += STEP; if (t < 0) t = 0; to = t < .75f ? 41 : t < 1.35f ? 90 : 28; if (t > 1.6f) s_g.up.on[s] = 0; if (t > .75f && t - STEP <= .75f) sfx(S_SWING, 1); } s_g.up.reach[s] += (to - s_g.up.reach[s]) * (to > 80 ? 15 : 7) * STEP; float x = s ? W - s_g.up.ax[s] : s_g.up.ax[s]; if (s_g.up.reach[s] > 44 && on_hero(x - 9, m->y - s_g.up.reach[s] + 3, x + 9, m->y)) ache(x, 0); }
}
/* ---- the Ship. 0 the curtains, 5 its eye hangs out: open */
#define PLUGX(i) ((i) & 1 ? s_lw * T - 27.f : 27.f)
#define PLUGY(i) ((i) < 2 ? FLOORY - 42 : FLOORY - 86)      /* where the hands go */
#define SHIPY (FLOORY - 58)
static void ship_curtain(int fast) {
    int n = 0, p = s_g.ship.out, s = s_g.ship.step++; if (p > 3) p = s % 3 == 1 ? 2 : s % 3 == 2 && last_now() ? 3 : 0; int16_t *b = s_g.ship.bx; s_g.ship.wave = 0; if (p > 3 || p == 0) { for (int i = s % 3; i < (s_lw - 2) / 2; i += 3) b[n++] = (int16_t)(24 + i * 24); } else if (p == 1) { s_g.ship.wave = s & 1 ? 1 : -1; for (int i = 0; i < (s_lw - 2) / 2; i++) if ((i + s) % 4 != 3) b[n++] = (int16_t)(24 + i * 24); } else if (p == 2) { for (int i = s & 1; i < (s_lw - 2) / 2; i += 2) b[n++] = (int16_t)(24 + i * 24); } else { for (int i = -2; i <= 2; i++) { int x = (int)h.x + i * 34; if (x > 16 && x < s_lw * T - 16) b[n++] = (int16_t)x; } }
    (void)fast; s_g.ship.n = (int8_t)n; s_g.ship.t = 0;
}
static float ship_warn(void) { static const float W[5] = { 1, .95f, .85f, .72f, .85f }; return W[s_g.ship.out > 4 ? 4 : s_g.ship.out] - (s_boss.m->state == 5 && last_now() ? .1f : 0); }
static float ship_beam(int i) { float t = s_g.ship.t; if (s_g.ship.wave) t -= .1f * (s_g.ship.wave > 0 ? i : s_g.ship.n - 1 - i); return t; }      /* the age of one beam */
static void ship_step(Item *m, int fast) {
    float F = FLOORY; if (m->t > 0 && !s_g.ship.step) { m->x = MIDX; m->y = SHIPY; return; } s_g.ship.t += STEP; float w = ship_warn(), end = w + .5f + (s_g.ship.wave ? 1.f : 0) + (m->state == 5 ? last_now() ? .75f : 1 : s_g.ship.out == 2 ? .15f : .6f); if (!s_g.ship.step || s_g.ship.t > end) { ship_curtain(fast); sfx(S_LATCH, .8f); }
    int on = 0; for (int i = 0; i < s_g.ship.n; i++) { float t = ship_beam(i), x = s_g.ship.bx[i]; if (t > w && t - STEP <= w) on = 1; if (t > w && t < w + .5f) { if (rnd(0, 1) < .12f) bit(0, x, F - 1, rnd(-60, 60), rnd(-90, -10), .3f, RGB(255, 170, 170), 1); if (h.state != OUT && t > w + .04f && fabsf(h.x - x) < 5) ache(x + (h.x < x ? 1 : -1), 0); } } if (on) { sfx(S_BEAM, 1); s_shake = fmaxf(s_shake, .05f); }
    if (m->state == 5) { s_g.ship.len = toward(s_g.ship.len, F - 10 - SHIPY, 150 * STEP); m->x = MIDX + 26 * sinf(s_time * 1.5f); m->y = SHIPY + s_g.ship.len + 8; }
}
static int ship_wants(void) { if (s_g.ship.held) return s_g.ship.held - 1; if (h.state != FREE || h.ground || h.cool > 0 || h.vy < -70 || h.hurt > 0 || h.carry >= 0) return -1; for (int i = 0; i < 4; i++) if (s_g.ship.pull[i] < 1 && fabsf(h.x - PLUGX(i)) < 9 && fabsf(h.y - 13 - PLUGY(i)) < 9) return i; return -1; }
/* hanging on a plug: the hero does nothing else. 1 while it lasts */
static int ship_hang(void) {
    if (!is_boss(s_deck) || s_course || s_boss.kind != QUEEN || s_boss.hp <= 0 || s_boss.m->state == 5) { if (s_boss.kind == QUEEN && s_g.ship.held) { s_g.ship.held = 0; if (h.state == HANG) h.state = FREE; } return 0; }
    int had = s_g.ship.held; if (had && h.state != HANG) { s_g.ship.held = 0; return 0; } int i = ship_wants(); if (i < 0) return 0; if (!had) { s_g.ship.held = (int8_t)(i + 1); h.state = HANG; h.t = 0; s_held = 0; h.rising = 0; h.crouch = 0; h.h = 13; h.want = 0; h.strike = 0; sfx(S_LEDGE, 1); }
    h.want -= STEP; h.cool -= STEP; h.safe -= STEP; h.hurt -= STEP; h.strike -= STEP; h.anim += STEP; h.ground = 0; h.squash += (0 - h.squash) * 13 * STEP; h.face = i & 1 ? 1 : -1; float p = s_g.ship.pull[i], pull = p * 5 + (p > .05f ? .8f * sinf(s_time * 44) : 0); h.x = PLUGX(i) - h.face * pull; h.y = PLUGY(i) + 13; h.vx = h.vy = 0;
    if (h.want > 0 || (in.my > 0 && h.t > .15f)) { int j = h.want > 0; s_g.ship.held = 0; h.state = FREE; h.cool = .3f; h.face = (int8_t)-h.face; h.vx = h.face * 70; h.want = 0; if (j) jump(190, S_LEAP); return 0; } h.t += STEP; if (rnd(0, 1) < .16f) bit(0, h.x + h.face * 6, h.y - 13, -h.face * rnd(10, 70), rnd(-60, 20), .3f, RGB(255, 224, 130), 1); if ((s_tick & 31) == 0) sfx(S_CLINK, .5f);
    if ((s_g.ship.pull[i] = p + STEP / 1.7f) >= 1) { s_g.ship.pull[i] = 1; s_g.ship.held = 0; s_g.ship.out++; h.state = FREE; h.cool = .3f; h.vx = -h.face * 90; h.vy = -120; h.ground = 0; sparks(h.x + h.face * 6, h.y - 13, 26, 220, RGB(255, 236, 150)); sfx(S_BOOM, .8f); sfx(S_ROAR, 1); s_boss.inv = 0; boss_hit(7, h.x, h.y - 13); s_shake = .4f; s_g.ship.t = 9; if (s_g.ship.out == 4) { s_boss.m->state = 5; s_g.ship.len = 0; } }
    return 1;
}
/* what a whip can reach besides the body of it */
static int great_lash(float x0, float y0, float x1, float y1) { return boss_on() && s_boss.m && s_boss.kind == HORN && s_boss.m->state != 3 && six_lash(x0, y0, x1, y1); }
static void great_begin(Item *m) { int k = s_boss.kind; memset(&s_g, 0, sizeof s_g); float F = FLOORY; if (k == HORN) { m->x = s_lw * T - 60; m->y = F - 27; s_g.six.next = 1; s_g.six.w = 1; s_g.six.uses = 2; m->state = 4; m->dir = -1;
#ifdef MOTE_HOST
        if (getenv("BW_PART")) { s_g.six.w = (int8_t)atoi(getenv("BW_PART")); s_g.six.next = (int8_t)(s_g.six.w - 1); s_g.six.uses = 9; }      /* to look at one of its parts for a while */
#endif
         } if (k == LANTERN) { for (int i = 0; i < NPAST; i++) { s_g.two.p[i].x = (int16_t)(s_lw * T - h.x); s_g.two.p[i].y = (int16_t)h.y; } m->x = s_lw * T - s_doorx; m->y = F; s_g.two.swap = -1.6f; } if (k == LOADER) { m->y = F - 70; s_g.bee.keg = 1; for (int i = 0; i < NMOTE; i++) { s_g.bee.x[i] = (int16_t)(m->x * 16); s_g.bee.y[i] = (int16_t)(m->y * 16); } } if (k == WORM) { m->x = MIDX; m->y = (s_lh + 2) * T; m->t = 3; s_g.up.ax[0] = s_g.up.ax[1] = 25; } if (k == QUEEN) { m->x = MIDX; m->y = SHIPY; } }
static void great_step(Item *m, int fast) { switch (s_boss.kind) { case HORN: six_step(m, fast); break; case LANTERN: two_step(m, fast); break; case LOADER: bee_step(m, fast); break; case WORM: up_step(m, fast); break; case QUEEN: ship_step(m, fast); break; } }
