/* The hero. The body is 7 wide and 13 tall (9 when low, so it goes through a hole one tile high); x is its middle, y the soles. */
#define NSC 8
static struct { float x, y, ox, oy; } s_sc[NSC];
static float s_still;      /* fallen: how long the body has lain where it came to rest */
static int s_backhit;      /* this swing has met something behind already */
static float s_push_off;      /* just off a wall: the way you hold does not count yet */
static void ring_clear(void); static void jet_start(void); static void jet_run(int mx); static int grip_jump(void); static int cling(int d); static void step_cling(void); static void step_over(void); static int aloft(void); static void step_zip(void); static void hammer(void); static void fire_tool(void); static int gear_up(void); static void grip_slide(int mx);
static int wall(int d, float y0, float y1) { float x = h.x + d * (HALF + .6f); return hits(fminf(h.x, x), y0, fmaxf(h.x, x), y1); }
static void hero_hurt(float from, int n) {
    if (s_calm > 0 || h.safe > 0 || h.state == OUT || h.state == ENTER || s_inl || saved()) return; h.hearts = (int8_t)(h.hearts - n); s_log.blows++; h.safe = 1.5f; h.hurt = .32f; h.state = FREE; h.rope = -1; h.vx = h.x < from ? -95 : 95; h.vy = -150; pet_off(); core_off(0); h.ground = 0; h.rising = 0; s_shake = fmaxf(s_shake, .18f); s_freeze = .06f; sfx(S_HURT, 1); sparks(h.x, h.y - 8, 10, 120, RGB(255, 90, 110));
    if (h.carry >= 0) { s_item[h.carry].state = 1; s_item[h.carry].vy = -90; h.carry = -1; } if (h.hearts <= 0 && have(G_PHOENIX)) { s_have &= ~GB(G_PHOENIX); h.hearts = 3; h.safe = 3; s_told = G_PHOENIX; s_toldt = 2.5f; sfx(S_FLAME, 1); sfx(S_WIN, 1); s_freeze = .2f; for (int i = 0; i < 40; i++) { float a = i * .157f; bit(0, h.x, h.y - 7, cosf(a) * rnd(60, 170), sinf(a) * rnd(60, 170) - 30, rnd(.4f, .9f), i % 3 ? RGB(255, 176, 64) : RGB(255, 246, 190), 2); } } if (h.hearts <= 0) { h.hearts = 0; h.state = OUT; h.t = 0; s_still = 0; h.quick = 0; h.vx = h.x < from ? -88 : 88; h.vy = -235; h.hurt = 0; h.squash = 0; s_freeze = .28f; s_shake = .3f; sparks(h.x, h.y - 8, 26, 190, RGB(255, 244, 214)); for (int i = 0; i < 9; i++) bit(3, h.x, h.y - 10, rnd(-90, 90), rnd(-150, -30), rnd(.6f, 1.3f), i & 1 ? RGB(232, 220, 208) : RGB(128, 232, 240), 1); }
}
static int grown(void) { int k = s_ductok; s_ductok = 0; int r = room(h.x, h.y, 13); s_ductok = k; return r; }      /* there is room here for one of full height */
static int den_under(float x, float y0, float y1, float *top); static int walk_x(float d) { int r = 0; while (d != 0) { float s = clampf(d, -1, 1); d -= s; if (fabsf(d) < .0001f) d = 0; if (hits(h.x + s - HALF, h.y - h.h, h.x + s + HALF, h.y - .05f)) { r = 1; float n = s > 0 ? cellof(h.x + s + HALF - .01f) * T - HALF : (cellof(h.x + s - HALF) + 1) * T + HALF; if ((n - h.x) * s > 0) h.x = n; break; } h.x += s; } return r; }
static int fall_y(float d) {      /* 1: stood on something, -1: struck the ceiling */
    while (d != 0) {
        float s = clampf(d, -1, 1); d -= s; if (fabsf(d) < .0001f) d = 0;
        if (s < 0) { if (hits(h.x - HALF, h.y + s - h.h, h.x + HALF, h.y - .05f)) {
                for (int k = 1; k <= 4; k++) for (int q = -1; q <= 1; q += 2) if (!hits(h.x + q * k - HALF, h.y + s - h.h, h.x + q * k + HALF, h.y - .05f)) { h.x += q * k; goto up; }      /* the corner of a block only nudges you aside */
                return -1; } up: h.y += s; continue; }
        float ny = h.y + s; int ty = cellof(ny - .001f); if (hits(h.x - HALF, h.y - h.h, h.x + HALF, ny)) { h.y = ty * T; return 1; }
        if (h.drop <= 0 && h.y <= ty * T + .01f && ny > ty * T && (thin(cellof(h.x - 2.5f), ty) || thin(cellof(h.x + 2.5f), ty))) { h.y = ty * T; return 1; } if (s_dust.state && h.drop <= 0) { float top; int q = block_under(h.x, h.y, ny, &top); if (q >= 0) { h.y = top; s_onb = q; return 1; } } if (s_movn && h.drop <= 0) { int q = mover_under(h.x, h.y, ny); if (q >= 0) { h.y = s_item[q].y; s_ride = q; return 1; } } if (h.drop <= 0 && s_nook.kind == DEN_WORKS) { float top; int q = den_under(h.x, h.y, ny, &top); if (q >= 0) { h.y = top; s_nook.on = (int8_t)q; return 1; } } if (h.drop <= 0) { float top; int k = float_under(h.y, ny, &top); if (k >= 0) { h.y = top; s_onfl = k; return 1; } } if (h.drop <= 0) { float top; int k = crust_under(h.x, h.y, ny, &top); if (k) { h.y = top; s_oncrust = k; return 1; } } h.y = ny;
    } return 0;
}
static int on_thin(void) { if (s_ride >= 0 || s_onb >= 0 || s_oncrust || s_onfl >= 0) return 1; int ty = cellof(h.y + .5f); return fabsf(h.y - ty * T) < .05f && !hits(h.x - HALF, h.y, h.x + HALF, h.y + 1) && (thin(cellof(h.x - 2.5f), ty) || thin(cellof(h.x + 2.5f), ty)); }
static float s_topx, s_topy, s_wasx, s_wasy;
static void pull_up(float top, int d, int quick) { s_wasx = h.x; s_wasy = h.y; s_topy = top; s_topx = d > 0 ? (cellof(h.x + HALF + 1)) * T + HALF + .5f : (cellof(h.x - HALF - 1) + 1) * T - HALF - .5f; h.state = MANTLE; h.t = 0; h.quick = (uint8_t)quick; h.face = (int8_t)d; h.vx = h.vy = 0; }
static float climb_at(void) { float best = -1; int tx = cellof(h.x); for (int d = -1; d <= 1; d++) { int x = tx + d; float c = x * T + 6; if (fabsf(c - h.x) < 7 && (at(x, cellof(h.y - 6)) == 'H' || at(x, cellof(h.y - 1)) == 'H')) best = c; } h.rope = -1; if (best >= 0) return best; if (s_inl) return -1; for (int i = 0; i < NROPE; i++) { Rope *r = &s_rope[i]; if (r->on && r->lay == s_lay && !r->flying && fabsf(r->x - h.x) < 6 && h.y - 4 > r->top && h.y - 10 < r->top + r->len) { h.rope = (int8_t)i; return r->x; } } return -1; }
static void jump(float v, int snd) { h.vy = -v * (light_deck() ? .87f : 1); h.rising = 1; h.want = 0; h.coyote = 0; h.ground = 0; h.state = FREE; h.rope = -1; h.squash = -.16f; sfx(snd, 1); }
/* in water: slow to sink, and a stroke whenever you ask for one; the last of them lifts you out */
static NOINL void step_swim(void) {
    if (!h.wet) { h.wet = 1; if (h.vy > 60) splash(h.x, h.y - 4, h.vy); h.vy *= .35f; } int mx = in.mx, out = liq(h.x, h.y - 13) != WATER; h.crouch = 0; if (h.h < 13 && room(h.x, h.y, 13)) h.h = 13; if (mx) h.face = (int8_t)mx; h.turning = 0; h.vx = toward(h.vx, mx * 58.f, 420 * STEP);
    if (h.want > 0) { h.want = 0; h.vy = out ? -205 : -118; h.rising = 1; h.squash = -.12f; h.ground = 0; sfx(S_DROP, out ? 1.4f : .8f); for (int i = 0; i < 3; i++) bit(4, h.x + rnd(-4, 4), h.y - 3, rnd(-10, 10), rnd(-30, -14), rnd(.3f, .8f), RGB(200, 240, 255), 1); }
    if (in.jump && !out && h.vy > -40 && !h.ground) h.vy = toward(h.vy, -44, 500 * STEP); else h.vy = toward(h.vy, in.my > 0 ? 90 : 46, (h.vy < 0 ? 330 : 240) * STEP); if (walk_x(h.vx * STEP)) h.vx = 0; int r = fall_y(h.vy * STEP); if (r < 0) h.vy = 0; h.ground = r > 0; if (r > 0) { h.vy = 0; h.coyote = .09f; } if (rnd(0, 1) < .012f) bit(4, h.x + h.face * 3, h.y - 10, 0, -26, .7f, RGB(220, 246, 255), 1);
    if (in.my < 0 && h.cool <= 0 && h.carry < 0) { float c = climb_at(); if (c >= 0) { h.state = CLIMB; h.rx = c; h.vx = h.vy = 0; h.wet = 0; } }
}
/* s_held: the DOWN that let you over the edge is not yet let go */
/* crawling out over an edge: round you turn, and down you go until you hang by your hands; by a ladder or a rope there, on to that */
static int lower(void) {
    if (s_small) return 0;
    int s = in.mx ? in.mx : h.vx > 0 ? 1 : -1, fr = cellof(h.y + .5f), co = cellof(h.x); if (!in.mx && fabsf(h.vx) < 8) s = solid(co - 1, fr) ? 1 : -1; int ci = co - s; if (h.carry >= 0 || fabsf(h.y - fr * T) > .05f || solid(co, fr) || thin(co, fr) || thin(co, fr + 1) || at(co, fr) == 'H' || !solid(ci, fr) || (h.x - (s > 0 ? co * T : (co + 1) * T)) * s > 6) return 0;
    for (int i = 0; i < NROPE; i++) { Rope *r = &s_rope[i]; if (r->on && !r->flying && r->lay == s_lay && cellof(r->x) == co && r->top <= h.y + 1 && r->top + r->len > h.y + 14 && room(r->x, h.y + 13, 13)) { h.state = CLIMB; h.rope = (int8_t)i; h.rx = r->x; h.y += 1.5f; h.crouch = 0; h.h = 13; h.vx = h.vy = 0; h.ground = 0; sfx(S_LINE, 1); return 1; } }
    float x = s > 0 ? co * T + HALF : (co + 1) * T - HALF; if (!room(x, h.y + 13, 13) || !room(x, h.y + 20, 13)) return 0;      /* one step down is only a step */
    s_wasx = h.x; s_wasy = h.y; s_topx = x; s_topy = h.y + 13; h.face = (int8_t)-s; h.state = HANG; h.t = -.2f; h.vx = h.vy = 0; h.ground = 0; h.coyote = 0; h.rising = 0; h.want = 0; h.crouch = 0; h.h = 13; s_held = 1; sfx(S_STEP, .8f); return 1;
}
/* the d-pad gives one direction at a time: walked up against a gap one square high, he goes down by himself and crawls in */
static int ducks(int d) { const float x = h.x + d * 1.5f; const int c = cellof(h.x + d * (HALF + 2)), r = cellof(h.y - 1); return !room(x, h.y, 13) && room(x, h.y, 9) && at(c, r) != '^' && solid(c, r - 1) && !solid(c, r); }
static void step_free(void) {
    crust_walk();
    int lq = liq(h.x, h.y - 5), hot = have(G_HEAT); if (hot && lq == LAVA) lq = WATER; if (!hot && liq(h.x, h.y - 2) == LAVA && h.safe <= 0) { s_by = 100; hero_hurt(h.x - h.face, 1); h.vy = -270; splash(h.x, h.y - 4, 120); for (int i = 0; i < 8; i++) bit(1, h.x + rnd(-4, 4), h.y - 6, rnd(-20, 20), rnd(-70, -20), rnd(.4f, .9f), RGB(90, 70, 80), 2); return; }
    if (lq == WATER) { step_swim(); return; } if (h.wet) { h.wet = 0; if (fabsf(h.vy) > 40) splash(h.x, h.y - 4, fabsf(h.vy)); }
    int mx = in.mx, was = h.ground; if (was) s_overok = 1; if (h.hurt > 0 || (s_push_off -= STEP) > 0) mx = 0; int low = h.ground && in.my > 0 && h.hurt <= 0; if (!low && !room(h.x, h.y, 13) && (h.h < 13 || room(h.x, h.y, 9))) low = 1; if (!low && h.crouch && !h.ground && !room(h.x, h.y, 13)) low = 1; if (!low && !s_small && h.ground && mx && ducks(mx)) low = 1; h.crouch = (uint8_t)low; h.h = low ? 9 : 13; if (s_small) { h.h = 6; h.crouch = 0; low = 0; if (!tool_had(G_SHRINK) && grown()) s_small = 0; }
    float top = low ? 36 : h.carry >= 0 || s_core ? 78 : 92, go = mx * top; int ice_ = slick(); h.turning = 0;
    if (h.hurt <= 0) { if (h.ground) { if (mx) { int back = h.vx * mx < -8; h.vx = toward(h.vx, go, (ice_ ? low ? 60 : back ? 540 : 400 : back ? 1500 : 720) * STEP); if (back && fabsf(h.vx) > 24) { h.turning = 1; if (rnd(0, 1) < .12f) dust(h.x + h.face * 3, h.y, 1, 20, 18); } } else h.vx = toward(h.vx, 0, (ice_ ? low ? 45 : 150 : 950) * STEP); if (ice_ && fabsf(h.vx) > 40 && (!mx || low || h.turning) && rnd(0, 1) < .1f) bit(0, h.x - h.face * 2, h.y - 1, -h.vx * .3f, rnd(-34, -8), .3f, RGB(224, 248, 255), 1); } else h.vx = toward(h.vx, go, (s_push_off > 0 ? 0 : mx ? 680 : 300) * STEP); if (mx) h.face = (int8_t)mx; }
    if (s_nook.in && in.my > 0 && h.ground && on_thin()) { h.drop = .16f; h.ground = 0; h.coyote = 0; h.vy = 30; }      /* so small he cannot duck: in there DOWN alone lets him through a shelf */
    if (h.want > 0) { if (h.coyote > 0) { if ((low || (s_small && in.my > 0)) && on_thin()) { h.drop = .16f; h.want = 0; h.ground = 0; h.coyote = 0; h.vy = 30; } else if (!low || room(h.x, h.y, 13)) { dust(h.x, h.y, 5, 34, 16); jump(have(G_SPRING) ? 262 : 224, have(G_SPRING) ? S_BOING : S_JUMP); } } else if (grip_jump()) return; else { jet_start(); if (h.state == TURNED) return; } } jet_run(mx); if (s_tam.i >= 0 && ride_on()) return;
    if (h.rising && (!in.jump || h.vy >= 0)) h.rising = 0;
    float g = h.vy < 0 ? (h.rising ? 790 : 2100) : 920; if (fabsf(h.vy) < 32 && in.jump) g = 430; g *= SLOW; h.vy = fminf(h.vy + g * STEP, 255 * (.45f + .55f * SLOW)); grip_slide(mx);
    if (walk_x(h.vx * STEP)) { h.vx = 0; push_crate(mx); } else s_push = 0; if (low && was && in.my > 0 && (mx || fabsf(h.vx) > 8 || h.look > .25f) && lower()) return; float v = h.vy; s_ride = s_onb = -1; s_oncrust = 0; s_onfl = -1; int r = fall_y(h.vy * STEP); if (r > 0) { int fy = cellof(h.y + 1); crumble(cellof(h.x - 2.5f), fy); crumble(cellof(h.x + 2.5f), fy); if (v > 235) { glass(cellof(h.x), fy); } } if (r < 0) { if (at(cellof(h.x), cellof(h.y - h.h - 2)) == 'V' && h.vy < -60 && (h.safe > 0 || (s_by = 101))) { hero_hurt(h.x - h.face, 1); h.vy = 20; } else h.vy = 0; h.rising = 0; } h.ground = r > 0;
    if (r > 0) { h.vy = 0; if (!was && v > 60) { float k = clampf((v - 60) / 190, 0, 1); h.squash = .1f + .2f * k; h.strike = h.strike; dust(h.x, h.y, 3 + (int)(k * 6), 30 + 30 * k, 14 + 10 * k); sfx(S_LAND, .35f + .65f * k); if (h.coyote <= 0) h.t = 0; } h.coyote = .09f; } else h.coyote -= STEP;
    int cx = cellof(h.x); if (h.vy >= 0 && at(cx, cellof(h.y - 1)) == '^' && fmodf(h.y - .01f, T) > 6 && (v > 40 || !was) && !have(G_SPIKE) && (h.safe > 0 || (s_by = 101))) hero_hurt(h.x - h.face, 1);
    if (h.hurt > 0) return;
    if (in.my < 0 && h.cool <= 0 && h.carry < 0) { float c = climb_at(); if (c >= 0 && (h.vy > -60 || in.up)) { h.state = CLIMB; h.rx = c; h.vx = h.vy = 0; h.crouch = 0; h.h = 13; sfx(h.rope >= 0 ? S_LINE : S_LEDGE, 1); return; } }
    if (in.my > 0 && (h.ground || (h.coyote > 0 && h.vy >= 0)) && h.cool <= 0 && h.carry < 0 && at(cx, cellof(h.y + 2)) == 'H') { h.state = CLIMB; h.rope = -1; h.rx = cx * T + 6; h.y += 1.5f; h.crouch = 0; h.h = 13; h.vx = 0; return; }
    if (!h.ground && h.carry < 0 && in.my <= 0 && !s_small) {      /* hands find an edge by themselves */
        int d = h.face; if (mx == -d) return; int c = cellof(h.x + d * (HALF + 1.5f)); float hand = h.y - 13; int row = cellof(hand + 1); float edge = row * T;
        if (mx == d && h.vy > -90) { int f = cellof(h.y - .5f); float e = f * T; if (solid(c, f) && !solid(c, f - 1) && h.y - e < 7 && wall(d, h.y - 5, h.y) && room(c * T + 6, e, 9)) { pull_up(e, d, 1); return; } }      /* feet nearly there: a step up */
        if (h.cool <= 0 && h.vy > -40 && hand >= edge - 1 && hand <= edge + 4 && solid(c, row) && !solid(c, row - 1) && at(c, row - 1) != '^' && wall(d, hand + 1, hand + 6) && (mx == d || h.vy > 50) && !(room(h.x, edge + 26, 12) == 0 && h.vy < 20 && 0)) { h.y = edge + 13; h.x = d > 0 ? c * T - HALF : (c + 1) * T + HALF; h.state = HANG; s_held = 0; h.t = 0; h.vx = h.vy = 0; h.rising = 0; h.crouch = 0; sfx(S_LEDGE, 1); dust(h.x + d * 4, edge, 2, 14, 6); return; }
    }
    if (mx && (h.ground ? in.my < 0 && room(h.x, h.y - 1.5f, 13) : h.vy > -30) && cling(mx) && was) h.y -= 1.5f;
}
static void step_hang(void) {
    if (h.t < 0) { h.t += STEP; float k = h.t < 0 ? 1 + h.t / .2f : 1, a = clampf(k * 1.8f, 0, 1), b = clampf(k * 1.5f - .5f, 0, 1); a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); h.x = s_wasx + (s_topx - s_wasx) * a; h.y = s_wasy + (s_topy - s_wasy) * b; if (h.t >= 0) { h.t = 0; h.x = s_topx; h.y = s_topy; sfx(S_LEDGE, 1); dust(h.x + h.face * 4, h.y - 13, 2, 14, 6); } return; } if (in.my <= 0) s_held = 0;
    int d = h.face; float edge = h.y - 13; h.t += STEP; int c = cellof(h.x + d * (HALF + 1.5f)); if (!solid(c, cellof(edge + 1))) { h.state = FREE; return; }
    if (in.my > 0 && !s_held) { h.cool = 0; if (cling(d)) return; h.state = FREE; h.cool = .22f; h.want = 0; return; } if (h.want > 0 && in.mx == -d) { h.face = (int8_t)-d; h.vx = -d * 92; h.cool = .12f; jump(205, S_LEAP); return; }
    if ((in.up || h.want > 0 || (in.my < 0 && h.t > .14f) || (in.mx == d && h.t > .1f)) && room(c * T + 6, edge, 9)) { h.want = 0; pull_up(edge, d, 0); sfx(S_STEP, 1); } else if (h.want > 0) { h.cool = .2f; jump(224, S_JUMP); }
}
static void step_mantle(void) {
    h.t += STEP / (h.quick ? .1f : .23f); float t = h.t > 1 ? 1 : h.t, a = clampf(t * 1.5f, 0, 1), b = clampf(t * 1.8f - .8f, 0, 1); a = a * (2 - a); b = b * b * (3 - 2 * b); h.y = s_wasy + (s_topy - s_wasy) * a; h.x = s_wasx + (s_topx - s_wasx) * b;
    if (h.t >= 1) { h.y = s_topy; h.x = s_topx; h.state = FREE; h.ground = 1; h.coyote = .09f; h.vy = 0; h.vx = in.mx == h.face ? h.face * 70 : 0; if (!room(h.x, h.y, 13)) { h.crouch = 1; h.h = 9; } else { h.crouch = 0; h.h = 13; } sfx(S_STEP, 1); }
}
/* a rope that goes on where this ladder or rope stops, above (up) or below */
static NOINL int next_rope(int up) { for (int i = 0; i < NROPE; i++) { Rope *r = &s_rope[i]; if (i == h.rope || !r->on || r->flying || r->lay != s_lay || fabsf(r->x - h.rx) > 2) continue; float a = r->top + 12, b = r->top + r->len + 9; if (up ? a < h.y - 1 && b >= h.y - 2 : b > h.y + 2 && a <= h.y + 2) { h.rope = (int8_t)i; return 1; } } return 0; }
static void step_climb(void) {
    float top, foot; if (h.rope >= 0) { Rope *r = &s_rope[h.rope]; top = r->top + 12; foot = r->top + r->len + 9; if (!r->on) { h.state = FREE; return; } } else { int tx = cellof(h.rx), ty = cellof(h.y - 4); if (at(tx, ty) != 'H') ty = cellof(h.y - 1); if (at(tx, ty) != 'H') ty = cellof(h.y + 2); if (at(tx, ty) != 'H') { if (!next_rope(0)) h.state = FREE; return; } int a = ty; while (at(tx, a - 1) == 'H') a--; top = a * T; foot = 9999; if (solid(tx, a - 1)) top += 13; }
    h.x += (h.rx - h.x) * 22 * STEP; if (in.mx) h.face = in.mx;
    if (h.want > 0) { h.cool = .2f; if (in.my > 0) { h.want = 0; h.state = FREE; h.vy = 20; return; } h.vx = in.mx * 88; jump(in.mx ? 200 : 215, S_LEAP); return; }
    float v = in.my < 0 ? -66 : in.my > 0 ? 84 : 0, was = h.y; if (v < 0) { h.y += v * STEP; if (hits(h.x - HALF, h.y - 13, h.x + HALF, h.y - 1) && solid(cellof(h.x), cellof(h.y - 13))) h.y = was; if (h.y <= top && !next_rope(1)) { h.y = top; if (h.rope >= 0 && at(cellof(h.rx), cellof(h.y - 4)) == 'H') h.rope = -1; else if (h.rope < 0 && !solid(cellof(h.rx), cellof(top) - 1)) { h.state = FREE; h.ground = 1; h.coyote = .09f; h.vy = 0; h.cool = .2f; } } }
    else if (v > 0) { h.drop = .05f; int r = fall_y(v * STEP); if (r > 0) { h.state = FREE; h.ground = 1; h.coyote = .09f; h.cool = .15f; } else if (h.y > foot || (h.rope < 0 && at(cellof(h.rx), cellof(h.y - 6)) != 'H' && at(cellof(h.rx), cellof(h.y)) != 'H')) { if (!next_rope(0)) { h.state = FREE; h.cool = .15f; } } }
    float o = h.stride; h.stride += was - h.y; if (h.stride < 0) { h.stride += 4800; o += 4800; } if ((int)(o / 9) != (int)(h.stride / 9)) sfx(S_STEP, .6f); h.vx = h.vy = 0;
}
static int ship_hang(void);
#include "ends.inc"
/* head over heels, down on the back, one bounce, and then it is quiet. quick: how often the ground has been touched */
static NOINL void fallen(void) {
    if (ends_step()) return; h.t += STEP; h.h = 9; h.crouch = 1; int wet = liq(h.x, h.y - 5) == WATER; if (h.quick >= 2) { float was = s_still; s_still += STEP; if (was < 1.32f && s_still >= 1.32f) sfx(S_LATCH, .6f); if (fall_y(2) > 0) return; h.quick = 1; h.vy = 0; }
    h.vy = fminf(h.vy + 760 * SLOW * STEP, wet ? 40 : 250); h.vx = toward(h.vx, 0, (h.quick ? 260 : wet ? 200 : 30) * STEP); if (walk_x(h.vx * STEP)) h.vx *= -.4f;
    float v = h.vy; int r = fall_y(h.vy * STEP); if (r < 0) h.vy = 20; if (r <= 0) return; int far = v > 90 && !h.quick; h.quick = far ? 1 : 2; h.vy = far ? -92 : 0; h.vx *= .5f; dust(h.x, h.y, far ? 9 : 4, far ? 64 : 30, far ? 24 : 12); sfx(S_THUD, far ? 1 : .45f); if (far) s_shake = fmaxf(s_shake, .14f);
}
static NOINL void hero_step2(void);
/* struck while he pulls himself round a corner, or something has come down against him: he is put to the nearest free place, 8 dots at most, so never through a wall */
static NOINL void unwedge(void) { if ((h.state != FREE && h.state != TURNED) || s_tam.ride || room(h.x, h.y, h.h)) return; static const int8_t D[8][2] = { { 1, 0 }, { -1, 0 }, { 0, -1 }, { 0, 1 }, { 1, -1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } }; for (int low = 0; low < 2; low++) for (int r = 1; r <= 16; r++) for (int i = 0; i < 8; i++) { float x = h.x + D[i][0] * r * .5f, y = h.y + D[i][1] * r * .5f; if (room(x, y, low ? 9 : h.h)) { h.x = x; h.y = y; if (low && h.h > 9) { h.h = 9; h.crouch = 1; } return; } } }
static int go_up(void);
static NOINL void hero_step(void) { movers_step(); dust_step();
#ifdef MOTE_HOST
    dust_pilot();
#endif
    s_ductok = s_small; hero_step2(); unwedge(); s_ductok = 0; }
static NOINL void hero_step2(void) {
    if (h.state != FREE) { s_ride = s_onb = -1; s_oncrust = 0; s_onfl = -1; } ring_clear();
    if (h.state == ENTER) { step_door(); return; } if (s_outt > 0) s_outt -= STEP;
    ring_step(); if (ship_hang()) return;
    h.want -= STEP; h.cool -= STEP; h.safe -= STEP; h.hurt -= STEP; h.drop -= STEP; h.strike -= STEP; h.throwing -= STEP; h.anim += STEP; h.squash += (0 - h.squash) * 13 * STEP; float ox = h.x; int og = h.ground;
    if (h.state == FREE && s_tam.ride) ride_step(); else if (h.state == FREE) step_free(); else if (h.state == TURNED) step_over(); else if (h.state == ZIP) step_zip(); else if (h.state == CLING) step_cling(); else if (h.state == HANG) step_hang(); else if (h.state == MANTLE) step_mantle(); else if (h.state == CLIMB) step_climb(); else { fallen(); return; }
    if (h.state == FREE && h.ground && og) { float o = h.stride; h.stride += fabsf(h.x - ox); float half = h.crouch ? 7 : 15.f; if ((int)(o / half) != (int)(h.stride / half) && fabsf(h.vx) > 12) { sfx(S_STEP, .5f); if (fabsf(h.vx) > 70) dust(h.x - h.face * 3, h.y, 1, 12, 14); } }
    h.still = in.mx || in.jump || h.state != FREE || !h.ground ? 0 : h.still + STEP; if (h.state == FREE && h.ground && fabsf(h.vx) < 5 && in.my) h.look += STEP; else h.look = 0;
    if (h.strike > .15f && s_tool != G_HAMMER) {      /* the swing starts behind you, over the shoulder: what flies or creeps up there is hit first. Only creatures, so nothing behind you is broken by accident */
        float x0 = h.x + (h.face > 0 ? -17 : 0), x1 = x0 + 17, y0 = h.y - 21, y1 = h.y; if (s_backhit <= 0 && great_lash(x0, y0, x1, y1)) { s_backhit = 1; h.struck = 1; } if (s_backhit <= 0 && boss_in(x0, y0, x1, y1)) { s_backhit = 1; boss_hit(1, h.x - h.face * 11, h.y - 10); h.struck = 1; s_freeze = .045f; }
        for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!FOE(m->kind) || m->kind >= TRADER || buried(m) || i == h.carry || m->lay != s_lay) continue; const int ex = wide_of(m) - 4; if ((ex && s_backhit) || m->x < x0 - 3 - ex || m->x > x1 + ex || m->y - 8 - ex * 2 > y1 || m->y < y0) continue; if (ex) s_backhit = 1; if (((m->kind == CHARGER && m->state != 3) || (m->kind == GUARD && m->state != 2)) && (h.x - m->x) * m->dir > 0) { if (!s_backhit) { s_backhit = 1; h.vx = h.face * 90; sparks(m->x + m->dir * 7, m->y - 6, 6, 90, RGB(255, 255, 255)); sfx(S_HIT, .6f); } } else { beaten(m, -h.face * 120); s_freeze = .055f; s_shake = fmaxf(s_shake, .1f); sfx(S_HIT, 1); } }
    }
    if (h.strike > .06f && h.strike < .2f) { spark_strike(); if (!h.struck && zone_struck(h.x + (h.face > 0 ? -1 : -17), h.y - 17, h.x + (h.face > 0 ? 17 : 1), h.y + 1, h.face * 120)) { h.struck = 1; s_freeze = .03f; sfx(S_HIT, .7f); } }
    if (h.strike > .06f && h.strike < .2f) {      /* the blow is felt a little in front, and above */
        float x0 = h.x + (h.face > 0 ? -1 : -17), x1 = x0 + 18, y0 = h.y - 17, y1 = h.y + 1;
        if (!h.struck) for (int k = 0; k < 3; k++) { int tx = cellof(k == 2 ? h.x : h.x + h.face * 9), ty = cellof(h.y - (k ? 17 : 6)); if (hollow_hit(tx, ty, 1) || (k < 2 && hollow_hit(cellof(h.x + h.face * 16), ty, 1))) { h.struck = 1; s_freeze = .04f; break; } if (at(tx, ty) == 'g' || at(tx, ty) == 'k' || at(tx, ty) == 'z') { glass(tx, ty); crate(tx, ty, h.face * 90); h.struck = 1; s_freeze = .03f; sfx(S_HIT, .7f); break; } }
        for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind == BOSS) { if (!h.struck && great_lash(x0, y0, x1, y1)) { h.struck = 1; continue; } if (!h.struck && boss_in(x0, y0, x1, y1)) { boss_hit(1, h.x + h.face * 11, h.y - 8); h.struck = 1; s_freeze = .045f; } continue; } if (i == h.carry || (FOE(m->kind) && buried(m)) || m->lay != s_lay) continue; const int ex = wide_of(m) - 4; if ((ex && h.struck) || m->x < x0 - 3 - ex || m->x > x1 + ex + (m->kind == MIRROR ? 9 : 3) || m->y - 8 - ex * 2 > y1 || m->y < y0 - (m->kind == MIRROR ? 9 : 0)) continue; if (laser_hit(m, 0)) { s_freeze = .03f; continue; } if (((m->kind == CHARGER && m->state != 3) || (m->kind == GUARD && m->state != 2)) && (h.x - m->x) * m->dir > 0) { if (!h.struck) { h.struck = 1; h.vx = -h.face * 130; sparks(m->x + m->dir * 7, m->y - 6, 6, 90, RGB(255, 255, 255)); sfx(S_HIT, .6f); } } else if (m->kind == BUG) { bug_got(m); } else if (m->kind == KEG) { if (m->state != 3) { m->state = 3; m->t = .45f; m->vx = h.face * 150; m->vy = -90; sfx(S_HIT, .8f); } } else if (FOE(m->kind)) { beaten(m, h.face * 120); s_freeze = .055f; s_shake = fmaxf(s_shake, .1f); sfx(S_HIT, 1); h.struck = 1; } else if (m->kind == CASE || m->kind == ALARM) { case_open(m); s_freeze = .04f; } else if (m->kind == EGG) { pot_break(m); s_freeze = .03f; } else if (m->kind == POT) { pot_break(m); s_freeze = .03f; } else if (m->kind == BOMB && !h.struck) { m->vx = h.face * 190; m->vy = -130; h.struck = 1; sfx(S_HIT, .6f); } }
    }
    if (h.strike > .06f && h.strike < .2f && s_tool == G_HAMMER) hammer(); if (!in.up) return;
    if (!s_tam.ride) { go_up(); return; } Item *m = pal(); if (!m || !h.ground) return; const float y = h.y; h.y = m->y; s_tam.ride = 0; if (go_up()) s_tam.off = .45f; else { h.y = y; s_tam.ride = 1; }      /* from the saddle: he gets down where there is something to go into or to take, and only there */
}
/* UP: what stands here is used, a hatch or the way out is gone through. 1 if it was */
static NOINL int go_up(void) {
    if (s_iris > .5f && h.ground && h.state == FREE && s_won == 0 && gear_up()) return 1;
    if (s_iris > .5f && h.ground && h.state == FREE && s_won == 0) for (int i = 0; i < s_ndoor; i++) if (fabsf(s_door[i].x * T + 6 - h.x) < 7 && fabsf(s_door[i].y * T + T - h.y) < 2) { go_in(1, s_door[i].x * T + 6); return 1; }      /* dead centre: the walls stand closer on the other side */
    if (h.state != OUT && h.state != ENTER && s_won == 0 && !s_lay && !s_flip && (fabsf(h.x - s_exitx) < 6 || (s_x2 && fabsf(h.x - s_x2 * T - 6) < 6)) && fabsf(h.y - s_exity) < 2 ) { if (boss_on()) { sfx(S_NO, 1); return 1; } { int two = s_x2 && fabsf(h.x - s_exitx) >= 6; if (s_x2 && s_deck < 4) s_branch = two; else if (s_x2) { s_deep = two; if (two) s_found |= 1 << 10; } } s_won = 1; s_banner = 0; sfx(S_WIN, 1); pet_home(); core_home(); go_in(s_course ? 4 : 2, fabsf(h.x - s_exitx) < 6 ? s_exitx : s_x2 * T + 6); return 1; }
    return 0;
}
static int aloft(void) { return h.state != FREE || !h.ground; }      /* on a ladder, a rope or in the air: DOWN then throws and shoots downwards */
/* crouched and facing an edge: what is let go of goes over it. 0 if there is no edge, else where it falls */
static NOINL float over_edge(void) { if (aloft() || in.my <= 0) return 0; int x = cellof(h.x + h.face * 9), ty = cellof(h.y - 4); if (solid(x, ty) || solid(x, ty + 1) || thin(x, ty + 1)) return 0; return x * T + (h.face > 0 ? 5.5f : 6.5f); }
static void throw_it(Item *m) { float ex = over_edge(); if (ex > 0) { m->state = 1; m->x = ex; m->y = h.y; m->vx = 0; m->vy = 40; h.throwing = .24f; sfx(S_SWING, .6f); return; } m->state = 1; float up = in.my < 0 ? -240 : -85; m->vx = in.my > 0 ? h.face * 18 : h.face * (in.my < 0 ? 60 : 185) + h.vx * .4f; m->vy = in.my > 0 ? 0 : up; m->x = h.x + h.face * 3; if (hits(m->x - 4, h.y - 11, m->x + 4, h.y - 3)) m->x = h.x; m->y = h.y - (in.my > 0 ? 0 : 5); if (in.my > 0) { if (aloft()) m->vy = 210; else m->state = 0; } h.throwing = .24f; sfx(S_SWING, .8f); }
static void use_hand(void) {
    if (s_core) { if (h.state == FREE || h.state == CLIMB) core_off(1); return; }
    if (h.carry >= 0) { Item *m = &s_item[h.carry]; h.carry = -1; int slant = in.my > 0 && h.state == FREE && !h.ground; throw_it(m); if (slant) { m->vx = h.face * 185; m->vy = 185; m->y = h.y - 5; } return; }      /* in the air with DOWN: what you hold flies 45 degrees down the way you face. A bomb out of the bag still goes straight down */ if ((h.state != FREE && h.state != CLIMB && h.state != TURNED) || h.strike > .05f) return;
    if (!aloft()) { int b = -1; float bd = 12; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; float d = fabsf(m->x - h.x - h.face * 4); if (m->lay == s_lay && (m->kind == POT || m->kind == BOMB || m->kind == KEG) && fabsf(m->y - h.y) < 5 && d < bd && (in.my > 0 || d < 8)) { bd = d; b = i; } } if (b >= 0) { h.carry = (int16_t)b; sfx(S_PICK, 1); h.squash = .1f; return; } }
    if (s_tool >= 0 && s_tool != G_HAMMER) { fire_tool(); return; }
    h.strike = .26f; h.struck = 0; s_backhit = 0; sfx(S_SWING, 1);
}
static void use_bomb(void) { if (s_inl) { dust_sign(1); return; } if (s_bombs <= 0 || h.state == MANTLE) { sfx(S_NO, 1); return; } Item *m = put(BOMB, h.x, h.y); if (!m) return; s_bombs--; int d = in.my; throw_it(m); if (d == 0) { m->vx = h.face * 120 + h.vx * .5f; m->vy = -120; } m->t = 1.9f; }
/* the tool is put down, and B is the whip again. It lies there until UP takes it */
static int put_down(void) { if (s_tool < 0) return 0; if (s_nook.in) { sfx(S_NO, 1); return 0; } Item *m = put(GEAR, h.x, h.y); if (!m) return 0; m->dir = (int8_t)s_tool; m->state = 2; s_tool = -1; belt_order(0, -1); h.throwing = .24f; sfx(S_PICK, .8f); return 1; }
static void use_rope(void) { if (s_inl) { dust_sign(1); return; }
    if (s_ropes <= 0 || h.state == MANTLE) { sfx(S_NO, 1); return; } Rope *r = 0; for (int i = 0; i < NROPE; i++) if (!s_rope[i].on) { r = &s_rope[i]; break; } if (!r) return;
    int tx = cellof(h.x), ty = cellof(h.y - 4); memset(r, 0, sizeof *r); r->lay = (uint8_t)s_lay;
    if (in.my > 0 && h.ground) for (int k = 0; k < 2; k++) { int d = k ? -h.face : h.face, x = cellof(h.x + d * 9); if (!solid(x, ty) && !solid(x, ty + 1) && !solid(x, ty + 2)) { r->x = x * T + 6; r->top = (ty + 1) * T; r->len = 2; r->full = 2; while (r->full < 110 && !solid(x, cellof(r->top + r->full))) r->full += 1; r->on = 1; s_ropes--; h.throwing = .24f; sfx(S_ROPE, 1); return; } }      /* over the lip, down */
    if (in.my > 0 && aloft()) { r->x = h.state == CLIMB ? h.rx : tx * T + 6; r->top = h.y - 12; r->full = 14; r->len = 2; while (r->full < 122 && !solid(tx, cellof(r->top + r->full))) r->full += 1; if (r->full < 24) { sfx(S_NO, 1); return; } r->on = 1; s_ropes--; h.throwing = .24f; sfx(S_ROPE, 1); return; }      /* off a ladder or in the air: down from where you are */
    int n = 0; while (n < 8 && !solid(tx, ty - 1 - n)) n++; if (!n) { sfx(S_NO, 1); return; } r->x = tx * T + 6; r->top = (ty - n) * T; r->y = h.y - 12; r->on = 1; r->flying = 1; s_ropes--; h.throwing = .24f; sfx(S_ROPE, 1);
}
static void neck(float *x, float *y) { *x = h.x - h.face * 1.5f; *y = h.y - (h.crouch ? 6 : h.state == HANG ? 7 : 8); }
static void scarf_reset(void) { float x, y; neck(&x, &y); for (int i = 0; i < NSC; i++) { s_sc[i].x = s_sc[i].ox = x - i * h.face * 1.2f; s_sc[i].y = s_sc[i].oy = y + i * .8f; } }
static NOINL void scarf_step(float dt) {
    float x, y; neck(&x, &y); s_sc[0].x = x; s_sc[0].y = y; if (dt > .034f) dt = .034f; for (int i = 1; i < NSC; i++) { float vx = (s_sc[i].x - s_sc[i].ox) * .9f, vy = (s_sc[i].y - s_sc[i].oy) * .9f; s_sc[i].ox = s_sc[i].x; s_sc[i].oy = s_sc[i].y; s_sc[i].x += vx + sinf(s_time * 5 + i * .9f) * 7 * dt - h.face * 3 * dt; s_sc[i].y += vy + 260 * dt * dt + sinf(s_time * 7 + i) * 3 * dt; }
    for (int k = 0; k < 3; k++) for (int i = 1; i < NSC; i++) { float dx = s_sc[i].x - s_sc[i - 1].x, dy = s_sc[i].y - s_sc[i - 1].y, l = sqrtf(dx * dx + dy * dy) + .001f; if (l > 1.7f) { float q = 1.7f / l; s_sc[i].x = s_sc[i - 1].x + dx * q; s_sc[i].y = s_sc[i - 1].y + dy * q; } }
}
