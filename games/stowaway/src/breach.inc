/* Three minutes, and then the hull gives way: a pane cracks, blows out, and the air goes through it into space with all that is loose. More follow, faster.
 * You can still reach the exit; go through a hole and you are lost, whatever you carry. Magnetic soles hold on floors, walls and ladders, not in a jump. Not in the arenas, the black hole (it is outside already), at home or in the practice room. */
#define DECK_TIME 180.f
#define NHOLE 5
#define CRACKS 1.5f      /* seconds from the first crack to the burst */
#define REACH 104.f
typedef struct { float x, y, t, r, big; uint8_t on, lay; } Hole; static Hole s_hole[NHOLE];
static float s_left, s_over, s_nexth, s_tear, s_msgt, s_howl; static int s_msg;
static int timed(void) { return !s_course && !s_homely && s_deck < LAST && !is_boss(s_deck) && !TWO; }
static void breach_reset(void) {
    memset(s_hole, 0, sizeof s_hole); s_left = DECK_TIME; s_over = s_msgt = s_howl = 0; s_nexth = .6f; s_tear = 3;
#ifdef MOTE_HOST
    if (getenv("BW_TIME")) s_left = (float)atof(getenv("BW_TIME"));
#endif
}
static int clear3(int x, int y, int n) { for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) { char c = at(x + i, y + j); if (n > 1 && abs(i) == n && abs(j) == n) continue; if (c != '.') return 0; } return 1; }
static int off_doors(float x, float y, float far) { if (!s_lay && fabsf(x - s_exitx) < far && fabsf(y - s_exity) < far) return 0; if (!s_lay && s_x2 && fabsf(x - s_x2 * T - 6) < far && fabsf(y - s_exity) < far) return 0; for (int i = 0; i < s_ndoor; i++) if (fabsf(x - s_door[i].x * T - 6) < far * .5f && fabsf(y - s_door[i].y * T - 6) < far * .5f) return 0; return 1; }
static NOINL void new_hole(void) {
    Hole *o = 0; float worst = 150; for (int i = 0; i < NHOLE; i++) if (!s_hole[i].on) { o = &s_hole[i]; break; } if (!o) for (int i = 0; i < NHOLE; i++) { float d = fabsf(s_hole[i].x - h.x) + fabsf(s_hole[i].y - h.y); if (s_hole[i].lay != s_lay) d += 400; if (d > worst) { worst = d; o = &s_hole[i]; } } if (!o) return;
    for (int k = 0; k < 90; k++) { float a = rnd(0, 6.283f), d = rnd(46, 108); int x = cellof(h.x + cosf(a) * d), y = cellof(h.y - 14 + sinf(a) * d * .8f), n = k < 45 ? 1 : 0; if (x < 3 || y < 3 || x > s_lw - 4 || y > s_lh - 4 || !clear3(x, y, n)) continue; float X = x * T + 6, Y = y * T + 6; if (!off_doors(X, Y, 78)) continue; int near_ = 0; for (int i = 0; i < NHOLE; i++) if (s_hole[i].on && s_hole[i].lay == s_lay && fabsf(s_hole[i].x - X) + fabsf(s_hole[i].y - Y) < 62) near_ = 1; if (near_) continue;
        *o = (Hole){ X, Y, 0, 0, n ? rnd(12, 15) : 8, 1, (uint8_t)s_lay }; sfx(S_CRACK, 1); sfx(S_SCRAPE, .7f); return; }
}
static int in_sight(float x0, float y0, float x1, float y1) { for (int i = 1; i < 6; i++) if (solid(cellof(x0 + (x1 - x0) * i / 6), cellof(y0 + (y1 - y0) * i / 6))) return 0; return 1; }
/* how hard the air pulls at a point: 0 to 1, and which way */
static float draught(const Hole *o, float x, float y, float *ux, float *uy) { float dx = o->x - x, dy = o->y - y, d2 = dx * dx + dy * dy; if (!o->on || o->lay != s_lay || o->t < CRACKS || d2 > REACH * REACH) return 0; float d = sqrtf(d2) + .1f, k = 1 - d / REACH; *ux = dx / d; *uy = dy / d; return k * sqrtf(k) * fminf(1, .55f + s_over / 80); }
static NOINL void tear_off(void) {      /* hull above and beside you comes away; never what you stand on, nor by a door */
    for (int k = 0; k < 60; k++) { Hole *o = &s_hole[(int)rnd(0, NHOLE - .01f)]; if (!o->on || o->lay != s_lay || o->t < CRACKS) continue; int x = cellof(o->x + rnd(-80, 80)), y = cellof(o->y + rnd(-70, 60)); if (y > cellof(h.y) - 2 || at(x, y) != '#' || steel(x, y) || at(x, y - 1) == 'H' || at(x, y + 1) == 'H' || !off_doors(x * T + 6, y * T + 6, 50) || (at(x - 1, y) == '#' && at(x + 1, y) == '#' && at(x, y + 1) == '#' && at(x, y - 1) == '#')) continue; put_tile(x, y, '.'); if (at(x, y) != '.') continue; chips(x * T + 6, y * T + 6, 12, 70); dust(x * T + 6, y * T + 12, 4, 30, 10); sfx(S_BREAK, .7f); quake(x * T, y * T, .1f); return; }
}
static void to_space(const Hole *o) { h.hearts = 0; h.state = OUT; h.t = 0; s_still = 0; h.quick = 0; h.rope = -1; h.hurt = h.squash = 0; h.carry = -1; s_by = 103; s_endx = o->x; s_endy = o->y; s_pet = 0; s_freeze = .12f; sfx(S_SURGE, 1); sfx(S_HURT, .8f); }
static NOINL void breach_step(void) {
    if (!timed() || h.state == ENTER || s_won) return; if (s_dust.state == DS_SHOW) return; if (h.state != OUT) { float was = s_left; s_left -= STEP; if ((was > 60 && s_left <= 60) || (was > 30 && s_left <= 30)) { s_msg = s_left > 40 ? 60 : 30; s_msgt = 3; sfx(S_TICK, 1); sfx(S_BIG, .5f); } if (s_left < 10 && s_left > 0 && (int)was != (int)s_left) sfx(S_TICK, 1); if (was > 0 && s_left <= 0) { s_msg = 0; s_msgt = 4; s_shake = .5f; sfx(S_BOOM, 1); sfx(S_ALARM, 1); } }
    s_msgt -= STEP; if (s_left > 0) return; s_left = 0; s_over += STEP; if (h.state != OUT && (s_nexth -= STEP) <= 0) { s_nexth = clampf(7.5f - s_over * .06f, 3.2f, 7.5f); new_hole(); } if ((s_tear -= STEP) <= 0) { s_tear = clampf(1.5f - s_over * .012f, .55f, 1.5f); tear_off(); }
    float most = 0; for (int i = 0; i < NHOLE; i++) { Hole *o = &s_hole[i]; if (!o->on) continue; float was = o->t; o->t += STEP; int here = o->lay == s_lay; if (was < CRACKS) { if (here && rnd(0, 1) < .012f) { sfx(S_CRACK, .7f); quake(o->x, o->y, .05f); } if (o->t >= CRACKS && here) { sfx(S_GLASS, 1); sfx(S_BOOM, .8f); quake(o->x, o->y, .34f); for (int k = 0; k < 34; k++) { float a = k * .1848f; bit(k & 1 ? 0 : 3, o->x + cosf(a) * 8, o->y + sinf(a) * 8, cosf(a) * rnd(40, 170), sinf(a) * rnd(40, 170), rnd(.5f, 1.3f), k % 3 ? RGB(190, 232, 255) : RGB(255, 255, 255), k % 5 == 0 ? 2 : 1); } } continue; }
        o->big = fminf(o->big + .22f * STEP, 18); o->r = toward(o->r, o->big, 60 * STEP); if (!here) continue; float x, y, f; if ((f = draught(o, h.x, h.y - 7, &x, &y)) > most) most = f;
        if (s_tick & 1) { float dt = STEP * 2; for (int k = 0; k < NBIT; k++) { Bit *b = &s_bit[k]; if (b->t > 0 && (f = draught(o, b->x, b->y, &x, &y)) > 0) { b->vx += x * f * 1500 * dt; b->vy += y * f * 1500 * dt; if (fabsf(b->x - o->x) + fabsf(b->y - o->y) < o->r) b->t = 0; } }
            for (int k = 0; k < NITEM; k++) { Item *m = &s_item[k]; int q = m->kind; if (!q || m->lay != s_lay || k == h.carry || q == TURRET || q == CRUSHER || q == JET || q == SPRING || q == FAN || q == VAT || q == WARE || q == SEALED || q == GATE || q == FORGE || q == FROZEN || q == BOSS || q == RELIC || q == HOOK || (q >= RING && q <= MOVER)) continue; f = draught(o, m->x, m->y - 5, &x, &y); if (f <= .02f) continue; if (!in_sight(m->x, m->y - 5, o->x, o->y)) f *= .3f; float v = f * 190 * dt, nx = m->x + x * v, ny = m->y + y * v * 1.25f; if (!hits(nx - 3, m->y - 7, nx + 3, m->y - .5f)) m->x = nx; if (f > .3f && !hits(m->x - 3, ny - 7, m->x + 3, ny - .5f)) { m->y = ny; if (y < 0) m->vy = fminf(m->vy, 0); } if (!m->state && (q == COIN || q == BIG || q == MOREB || q == MORER || q == POT) && f > .2f) m->state = 1;
                if (fabsf(m->x - o->x) < o->r * .7f && fabsf(m->y - 5 - o->y) < o->r * .8f) { m->kind = NONE; for (int e = 0; e < 5; e++) bit(0, m->x, m->y - 5, rnd(-30, 30), rnd(-30, 30), .3f, RGB(200, 224, 255), 1); } } }
        if (!s_lay && !(s_tick & 3)) { int X = (int)(o->x + rnd(-46, 46)) >> 2, Y = (int)(o->y + rnd(-46, 46)) >> 2; if ((unsigned)X < LW && Y > 1 && Y < LH && s_liq[Y][X] && !s_liq[Y - 1][X]) { bit(0, X * 4 + 2, Y * 4, rnd(-10, 10), -40, .7f, s_liq[Y][X] & LAVA ? RGB(255, 168, 64) : RGB(150, 224, 255), 2); s_liq[Y][X] = 0; } } }
    if ((s_howl -= STEP) <= 0 && most > .03f) { s_howl = .42f; sfx(S_STEAM, .25f + .7f * most); } if (h.state == OUT || s_lay != s_lay) return;
    for (int i = 0; i < NHOLE; i++) { Hole *o = &s_hole[i]; float x, y, f = draught(o, h.x, h.y - 7, &x, &y); if (f <= 0) continue; if (!in_sight(h.x, h.y - 7, o->x, o->y)) f *= .35f; int mag = have(G_MAGB), held = h.state != FREE; if (mag && (h.state == CLING || (h.state == CLIMB && h.rope < 0) || (h.ground && h.state == FREE))) continue;      /* the soles hold on the hull, whatever the air does: just do not jump */
        f *= (have(G_HEAVY) ? .62f : 1) * (h.crouch && h.ground ? .75f : 1); if (held) { if (h.state == MANTLE || h.state == ZIP || f < .5f) { } else { h.state = FREE; h.cool = .3f; h.rope = -1; h.vy = 0; } } else { walk_x(x * f * 150 * STEP); h.vy += y * f * 1500 * STEP; if (y < 0 && y * f * 1500 < -930 && h.ground) { h.ground = 0; h.coyote = 0; } }
        float dx = o->x - h.x, dy = o->y - h.y + 7, near_ = o->r * .72f + 2; if (dx * dx + dy * dy < near_ * near_) { to_space(o); return; } }
}
