/* Three places only the small hero gets into, one a ship: the nest, the vending machine and the machine with the red lever. Steel all round (steel()), one
 * hole to go in by, and inside he can neither grow nor put the potion down, so the way in is always the way out. Places inside are counted in dots from
 * where he comes in (u) and from the top of the box (v). */
#pragma GCC push_options
#pragma GCC optimize("Os")
#define DENW ((s_nook.x1 - s_nook.x0 + 1) * T)
#define DENV(y) ((y) - s_nook.y0 * T)
#define DENT (s_nook.y0 * T)
static float den_x(float u) { return s_nook.dir > 0 ? s_nook.x0 * T + u : (s_nook.x1 + 1) * T - u; }
static float den_u(float x) { return s_nook.dir > 0 ? x - s_nook.x0 * T : (s_nook.x1 + 1) * T - x; }
#define DENF ((s_nook.Y + 7) * T)      /* the floor he comes in on */
static int den_price(void) { return 100 + s_deck / 4 * 25; }
/* ---- the wheels: they bear him from above and take him along */
#define NWHEEL 3
static const struct { uint8_t x, y, r; int8_t s; } WHEEL[NWHEEL] = { { 27, 71, 12, 1 }, { 48, 59, 11, -1 }, { 37, 41, 9, 1 } };
static float wheel_top(int i, float u) { const float d = u - WHEEL[i].x, r = WHEEL[i].r + 1; return fabsf(d) > r * .84f ? 1e6f : WHEEL[i].y - sqrtf(r * r - d * d); }
static int den_under(float x, float y0, float y1, float *top) { if (s_nook.kind != DEN_WORKS || !s_nook.in) return -1; for (int i = 0; i < NWHEEL; i++) { const float y = wheel_top(i, den_u(x)) + DENT; if (y0 <= y + 2.5f && y1 >= y - (s_nook.was == i ? 2.5f : 0)) { *top = y; return i; } } return -1; }
/* ---- the pistons: from the floor, and one from above. x, how wide, how short and how long, when, and whether it hangs */
#define NPIST 3
static const struct { uint8_t x, w, a, b; float p; uint8_t down; } PIST[NPIST] = { { 62, 8, 8, 30, 0, 0 }, { 73, 8, 8, 30, 2.1f, 0 }, { 50, 6, 6, 30, 3.6f, 1 } };
static float pist_len(int i) { return PIST[i].a + (PIST[i].b - PIST[i].a) * clampf(.5f - .8f * cosf(s_nook.run * 1.9f + PIST[i].p), 0, 1); }
static void den_carve(void) {      /* now he is there, and it may be seen */
    s_nook.open = 1; for (int y = s_nook.y0; y <= s_nook.y1; y++) for (int x = s_nook.x0; x <= s_nook.x1; x++) { const char c = r_at(K_AT[K_NEST] + s_nook.room, s_nook.mir, x - s_nook.X, y - s_nook.Y); if (c == '.' || c == '=') { s_map[y][x] = c; dug(x, y); } }
}
static void den_gone(void) { if (s_nook.got) s_nook.got = 0; }
static void mother_step(void) {
    const float bed = DENT + T, u = den_u(h.x); int near_ = s_nook.in && h.state != OUT; float fy = DENF; while (fy > bed + 30 && solid(cellof(s_nook.mx), cellof(fy - 1))) fy -= T; const int loud = near_ && ((h.vy < -190 && !s_nook.on) || (h.ground && !s_nook.was && s_nook.cool > 105)); s_nook.on = h.vy < -120; s_nook.was = h.ground; if (!h.ground) s_nook.cool = h.vy;
    for (int i = 0; i < NITEM; i++) if (s_item[i].kind == BOMB && fabsf(s_item[i].x - s_nook.mx) < 90 && fabsf(s_item[i].y - s_nook.my) < 70) s_nook.noise = fminf(1, s_nook.noise + STEP);
    if (s_nook.mood < 2) { if (loud) { s_nook.noise += .27f; s_nook.t = 0; } s_nook.noise = clampf(s_nook.noise - .085f * STEP, 0, 1); if (near_ && fabsf(h.x - s_nook.mx) < 12 && h.y - 6 < s_nook.my) s_nook.noise = 1; }
    s_nook.t += STEP; if (s_nook.mood < 2 && s_nook.noise >= 1) { s_nook.mood = 2; s_nook.t = 0; sfx(S_ROAR, .8f); s_shake = fmaxf(s_shake, .2f); return; }
    if (s_nook.mood < 2) { s_nook.mood = s_nook.noise > .5f; const float to = bed + 18; s_nook.my = toward(s_nook.my, to, 40 * STEP); s_nook.mx = toward(s_nook.mx, den_x(56), 30 * STEP); return; }
    if (s_nook.mood == 2) { if (s_nook.t > .55f) { s_nook.mood = 3; s_nook.t = 0; s_nook.run = 0; } return; }
    if (s_nook.mood == 3 && !near_ && s_nook.t > .4f) { s_nook.mood = 4; s_nook.t = 0; } if (s_nook.mood == 4) { if (near_) { s_nook.mood = 3; return; } s_nook.my = toward(s_nook.my, bed + 18, 40 * STEP); if (s_nook.t > 2 && s_nook.my <= bed + 18.1f) { s_nook.mood = 0; s_nook.noise = .3f; } return; }
    if (s_nook.my < fy) { s_nook.my = fminf(fy, s_nook.my + 190 * STEP); if (s_nook.my >= fy) { sfx(S_THUD, 1); quake(s_nook.mx, fy, .2f); dust(s_nook.mx, fy, 7, 40, 22); s_nook.t = 0; } } else s_nook.my = toward(s_nook.my, fy, 110 * STEP);
    const int leap = fmodf(s_nook.t, 1.3f) > .75f; const float v = leap ? 118 : 26; float x = toward(s_nook.mx, h.x, v * STEP); if (den_u(x) < 35) x = den_x(35); if (den_u(x) > 59) x = den_x(59); s_nook.mx = x; (void)u;      /* never as far as the hole */
    if (near_ && h.safe <= 0 && fabsf(h.x - s_nook.mx) < 13 && h.y > s_nook.my - 17 && h.y - 6 < s_nook.my) { s_by = 104; hero_hurt(s_nook.mx, 1); if (s_nook.got) { den_gone(); sfx(S_LOST, .6f); } }
}
static void beast_put(float x, float y) { Item *m = put(LEAPER, x, y); if (!m) return; m->vy = -120; tame(m); s_gold = 1; }
static NOINL void den_begin(void) {
    if (s_beast > 0 && !is_boss(s_deck) && !s_course && !s_homely) { s_beast--; beast_put(h.x, h.y); } if (!s_nook.kind) return;
    s_nook.on = s_nook.was = -1; for (int i = 0; i < 4; i++) s_nook.gear[i] = -1; if (s_nook.kind == DEN_VEND) for (int i = 0; i < 4; i++) s_nook.gear[i] = (int8_t)any_gear(); if (s_nook.kind == DEN_NEST) { s_nook.gear[0] = (int8_t)(s_ship >> 5 & 1 ? 100 : any_gear()); s_nook.mx = den_x(56); s_nook.my = DENT + T + 18; s_nook.on = s_nook.was = 0; }
}
static void den_out(void) {      /* he is outside again */
    const float x = den_x(-8), y = DENF; if (!s_nook.got) return; if (s_nook.kind == DEN_VEND) { give(s_nook.gear[s_nook.got - 1], x, y); s_nook.gear[s_nook.got - 1] = -1; s_nook.done = 1; s_map[s_nook.Y + 6][DENX] = '#'; dug(DENX, s_nook.Y + 6); sfx(S_THUD, 1); sfx(S_LATCH, 1); alarm_call(den_x(-14), y - 6); }
    if (s_nook.kind == DEN_NEST) { if (s_nook.gear[0] == 100) { s_nook.done = 1; s_nook.ex = x; s_nook.ey = y; s_nook.hatch = 0; s_beast = 3; } else give(s_nook.gear[0], x, y); s_nook.gear[0] = -1; } s_nook.got = 0;
}
static NOINL void den_step(void) {
    if (s_gold && !pal()) { s_gold = 0; s_beast = 0; } if (!s_nook.kind || s_lay) { s_nook.in = 0; return; } const int alive = h.state != OUT && h.state != ENTER, cx = cellof(h.x), cy = cellof(h.y - 1), was = s_nook.in; const float u = den_u(h.x);
    if (alive && s_small && !s_nook.open && u > 1 && u < 14 && cy == s_nook.Y + 6) den_carve(); s_nook.in = (uint8_t)(alive && s_small && s_nook.open && (in_den(cx, cy) || (was && u > -4 && u < DENW && cy >= s_nook.y0 && cy <= s_nook.y1))); if (was && !s_nook.in && u < 6 && alive) den_out(); s_nook.front = toward(s_nook.front, s_nook.in, 3.5f * STEP);
    if (s_nook.kind == DEN_NEST) { mother_step(); if (s_nook.done && s_nook.done < 3) { s_nook.hatch += STEP; if (s_nook.done == 1 && s_nook.hatch > .7f) { s_nook.done = 2; sfx(S_CRACK, 1); } if (s_nook.hatch > 1.5f) { s_nook.done = 3; sfx(S_BREAK, .6f); for (int i = 0; i < 12; i++) bit(3, s_nook.ex, s_nook.ey - 5, rnd(-60, 60), rnd(-110, -20), rnd(.4f, .9f), i & 1 ? RGB(255, 216, 96) : RGB(255, 246, 190), 2); s_beast = 2; beast_put(s_nook.ex, s_nook.ey); } } return; }
    s_nook.cool = fmaxf(0, s_nook.cool - STEP); if (s_nook.cool <= 0 && fabsf(h.x - den_x(6)) < 150 && fabsf(h.y - DENF) < 60) { int by = alive && !s_nook.in && u > -20 && u < 0 && fabsf(h.vx) > 25 && fabsf(h.y - DENF) < 20; for (int i = 0; i < NITEM && !by; i++) { const Item *m = &s_item[i]; by = FOE(m->kind) && !m->lay && fabsf(den_u(m->x) + 8) < 14 && fabsf(m->y - DENF) < 16; } if (by && !s_nook.done) { s_nook.cool = 1.6f; sfx(s_nook.kind == DEN_VEND ? S_LATCH : S_CLINK, .5f); } }
    s_nook.t += STEP; if (s_nook.kind != DEN_WORKS) return;
    if (s_nook.done) { s_nook.noise = fmaxf(0, s_nook.noise - STEP * .8f); if (s_nook.left && (s_nook.ex -= STEP) <= 0) { s_nook.ex = .11f; s_nook.left--; Item *c = put(COIN, den_x(-5), DENF - 4); if (c) { c->vx = -s_nook.dir * rnd(10, 60); c->vy = -rnd(60, 160); c->state = 1; } sfx(S_COIN, .4f); } } else s_nook.noise = 1;      /* noise: how fast it all goes, from 1 */
    s_nook.run += STEP * s_nook.noise; s_nook.was = s_nook.on; if (s_nook.on >= 0 && h.ground && h.state == FREE && s_nook.in) { const int i = s_nook.on; const float r = WHEEL[i].r, d = s_nook.noise * 15 * STEP * WHEEL[i].s * (WHEEL[i].y + DENT - h.y) / r; s_ductok = 1; walk_x(d * s_nook.dir); s_ductok = 0; const float y = wheel_top(i, den_u(h.x)) + DENT; if (fabsf(y - h.y) < 4) h.y = y; } s_nook.on = -1;
    if (s_nook.in && !s_nook.done) for (int i = 0; i < NPIST; i++) { const float n = pist_len(i), a = DENV(h.y), hu = den_u(h.x), x = PIST[i].x + 0.f; if (hu + 3 < x || hu - 3 > x + PIST[i].w || (PIST[i].down ? a - 6 > T + n : a < 84 - n)) continue;
        for (int k = 0; k < 10; k++) bit(1, h.x, h.y - 3, rnd(-40, 40), rnd(-50, 10), rnd(.3f, .7f), RGB(216, 232, 255), 2); sfx(S_STEAM, 1); sfx(S_THUD, .7f); s_shake = fmaxf(s_shake, .14f); s_freeze = .06f; h.x = h.px = den_x(7); h.y = h.py = DENF; h.vx = h.vy = 0; h.ground = 1; h.want = 0; scarf_reset(); dust(h.x, h.y, 6, 30, 20); break; }
}
/* UP: what it does here */
#define LEVERU 76
static int den_shelf(int i, float *u, float *v) { *u = i & 1 ? 39 : 21; *v = i < 2 ? 24 : 48; return s_nook.gear[i] >= 0; }
static int den_near(void) {      /* 1 buy, 2 the lever, 3 the nest, from 10 on one of the things in the machine */
    if (!s_nook.kind || s_lay || !h.ground) return 0; const float u = den_u(h.x), v = DENV(h.y); if (s_nook.kind == DEN_VEND) { if (!s_nook.in) return !s_nook.done && u > -13 && u < 0 && fabsf(h.y - DENF) < 3; for (int i = 0; i < 4; i++) { float a, b; if (den_shelf(i, &a, &b) && s_nook.got != i + 1 && fabsf(u - a) < 7 && fabsf(v - b) < 3) return 10 + i; } return 0; }
    if (!s_nook.in) return 0; if (s_nook.kind == DEN_WORKS) return !s_nook.done && fabsf(u - LEVERU) < 8 && fabsf(v - 24) < 3 ? 2 : 0; return s_nook.gear[0] >= 0 && !s_nook.got && fabsf(u - 60) < 13 && fabsf(h.y - (DENF - 24)) < 3 ? 3 : 0;
}
static NOINL int den_up(void) {
    const int w = den_near(); if (!w) return 0; if (w >= 10) { s_nook.got = (uint8_t)(w - 9); sfx(S_PICK, 1); return 1; } if (w == 3) { s_nook.got = 1; if (s_nook.mood < 2) s_nook.noise += .2f; sfx(S_PICK, 1); sparks(h.x, h.y - 6, 6, 50, RGB(255, 236, 140)); return 1; }
    if (w == 1) { int k = 0, n = 0; for (int i = 0; i < 4; i++) if (s_nook.gear[i] >= 0 && g_in(++n) == 0) k = i; if (!n || s_coins < den_price()) { sfx(S_NO, 1); s_shake = .06f; return 1; } s_coins -= den_price(); sfx(S_BIG, 1); sfx(S_LATCH, 1); give(s_nook.gear[k], den_x(-6), DENF - 5); s_nook.gear[k] = -1; return 1; }
    s_nook.done = 1; s_nook.left = 10; s_nook.ex = .5f; sfx(S_LATCH, 1); sfx(S_THUD, 1); s_shake = fmaxf(s_shake, .25f); s_freeze = .08f; sparks(den_x(LEVERU), h.y - 7, 12, 90, RGB(255, 112, 112)); for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!works(m) || m->kind == JET) continue; const int k = m->kind; const float x = m->x; m->kind = HUSK; m->state = (uint8_t)k; m->t = 0; if (k == SNIPER) { m->vx = x + m->dir * 20; m->vy = m->y + 10; } } return 1;
}
#pragma GCC pop_options
