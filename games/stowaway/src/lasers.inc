/* Lasers. They are drawn into the rooms: ! a gate, two beams from the ceiling to the floor; % a sweeper that swings from the ceiling; + a trip wire; < > a sniper;
 * { } a lamp that never goes out, with / ` mirrors for the whip to turn, , ' mirrors that are bolted fast, and a thick glass door ; for it to melt. A bomb breaks that too: the light only saves you one. All but the wire burn creatures too, and set off barrels. */
static int in_sight(float x0, float y0, float x1, float y1);
#define GATE_ON(t) (fmodf(t, 2.4f) < 1.4f)
#define SWEEP_A(m) (sinf((m)->t * 1.2f) * .95f)
static void sweep_beam(const Item *m, float *X, float *Y, float *x1, float *y1);
#define BURN_T 2.f
static int s_burnx, s_burny, s_burnh; static float s_burn;      /* the glass door that is melting, its lowest square, how far it has got, 0 to 1, and where it is struck */
static float down_to(float x, float y) { int tx = cellof(x), ty = cellof(y); while (ty < MH && !solid(tx, ty)) ty++; return ty * T; }
static void ray_to(float *x, float *y, float dx, float dy, int most) { float X = *x, Y = *y; for (int i = 0; i < most; i++) { X += dx * 3; Y += dy * 3; if (solid(cellof(X), cellof(Y))) break; } *x = X; *y = Y; }
/* the sweeper hangs behind the room and its beam comes forward: only the foot of the beam, where it strikes, is where you are */
static void sweep_beam(const Item *m, float *X, float *Y, float *x1, float *y1) { float a = SWEEP_A(m), sx = sinf(a), sy = cosf(a); *X = m->x + sx * 9; *Y = m->y - 2 + sy * 9; *x1 = *X; *y1 = *Y; ray_to(x1, y1, sx, sy, 70); }
static int seg_near(float x0, float y0, float x1, float y1, float cx, float cy, float rx, float ry) { float dx = x1 - x0, dy = y1 - y0, k = clampf(((cx - x0) * dx + (cy - y0) * dy) / (dx * dx + dy * dy + .01f), 0, 1); return fabsf(x0 + dx * k - cx) < rx && fabsf(y0 + dy * k - cy) < ry; }
static NOINL void beam_burns(const Item *who, float x0, float y0, float x1, float y1) {
    if (h.state != OUT && seg_near(x0, y0, x1, y1, h.x, h.y - h.h * .5f, HALF + 1, h.h * .5f)) { if (h.safe <= 0) s_by = GATEL; hero_hurt(fabsf(x1 - x0) < 2 ? x0 : h.x + h.face, 1); }
    if ((s_tick + (int)(who - s_item)) & 7) return; for (int i = 0; i < NITEM; i++) { Item *e = &s_item[i]; if (e->lay != s_lay || i == h.carry || !(e->kind == KEG || (FOE(e->kind) && e->kind < TRADER && !buried(e) && !fixed(e->kind))) || !seg_near(x0, y0, x1, y1, e->x, e->y - 5, 5, 6)) continue; if (e->kind == KEG) { if (e->state != 3) { e->state = 3; e->t = .1f; } } else beaten(e, 0); }
}
static void beam_zap(float x, float y) { if (rnd(0, 1) < .22f) bit(0, x, y - 1, rnd(-40, 40), rnd(-80, -10), rnd(.15f, .4f), rnd(0, 1) < .5f ? RGB(255, 224, 120) : RGB(255, 150, 72), 1); }
/* the way of the lamp's light: corners into p, how many; what it ends on in *tx, *ty */
static int lamp_way(const Item *m, int16_t p[8][2], int *tx, int *ty) {
    int x = cellof(m->x), y = cellof(m->y - 6), dx = m->dir, dy = 0, n = 0; p[n][0] = (int16_t)(m->x + dx * 3); p[n++][1] = (int16_t)(m->y - 6);
    for (int k = 0; k < 90; k++) { x += dx; y += dy; if (solid(x, y)) break; const Item *q = 0; for (int i = 0; i < NITEM && !q; i++) if (s_item[i].kind == MIRROR && s_item[i].lay == m->lay && cellof(s_item[i].x) == x && cellof(s_item[i].y - 6) == y) q = &s_item[i]; if (!q) continue; if (n > 6) break; p[n][0] = (int16_t)(x * T + 6); p[n++][1] = (int16_t)(y * T + 6); if (q->t > 0) { *tx = *ty = 0; return n; } int t = dx; if (q->state) { dx = dy; dy = t; } else { dx = -dy; dy = -t; } }
    *tx = x; *ty = y; p[n][0] = (int16_t)(x * T + 6 - dx * 6); p[n++][1] = (int16_t)(y * T + 6 - dy * 6); return n;
}
/* the whole pane goes at once; hot: it was melted, not blown in */
static void pane_gone(int tx, int ty, int hot) { while (at(tx, ty + 1) == 's') ty++; for (; at(tx, ty) == 's'; ty--) { put_tile(tx, ty, '.'); for (int k = 0; k < 12; k++) bit(3, tx * T + rnd(1, 11), ty * T + rnd(0, 12), rnd(-90, 90), rnd(-120, 10), rnd(.4f, 1), k & 1 ? hot ? RGB(255, 176, 96) : RGB(200, 244, 255) : RGB(136, 212, 228), k % 5 ? 1 : 2); } sfx(S_GLASS, 1); }
static void lamp_step(Item *m) {
    if (m->state == 2) return; int16_t p[8][2]; int tx, ty, n = lamp_way(m, p, &tx, &ty); if (m->state == 1) { if ((m->t -= STEP) <= 0) { m->state = 2; sfx(S_CLICK, 1); } } else if (at(tx, ty) != 's') m->t = 0;
    else { while (at(tx, ty + 1) == 's') ty++; if (m->t == 0) sfx(S_FLAME, .8f); m->t += STEP; s_burnx = tx; s_burny = ty; s_burnh = p[n - 1][1]; s_burn = m->t / BURN_T; if (rnd(0, 1) < .25f) bit(1, tx * T + 6, p[n - 1][1], rnd(-14, 14), rnd(-50, -20), rnd(.3f, .7f), RGB(120, 108, 122), 2); if (s_burn >= 1) { s_burn = 0; pane_gone(tx, ty, 1); quake(tx * T, ty * T, .15f); m->state = 1; m->t = .5f; } }
    for (int i = 1; i < n; i++) beam_burns(m, p[i - 1][0], p[i - 1][1], p[i][0], p[i][1]); beam_zap(p[n - 1][0], p[n - 1][1]);
}
static void snipe_break(Item *m) { chips(m->x, m->y - 8, 8, 90); sparks(m->x, m->y - 10, 10, 120, RGB(255, 224, 140)); sfx(S_BREAK, .8f); m->kind = NONE; Item *c = put(COIN, m->x, m->y - 6); if (c) { c->state = 1; c->vy = -110; } }
/* a blow lands on it; 1: that was one of these */
/* a bomb wrecks the works of any of them: what is left is sparks, and the beam goes out */
static void works_break(Item *m) { float y = m->y - (m->kind == GATEL ? 4 : 7); chips(m->x, y, 9, 100); sparks(m->x, y, 14, 150, RGB(255, 96, 110)); for (int i = 0; i < 4; i++) bit(1, m->x + rnd(-4, 4), y, rnd(-14, 14), rnd(-40, -14), rnd(.5f, 1), RGB(96, 92, 112), 2); sfx(S_BREAK, 1); m->kind = NONE; }
static int laser_hit(Item *m, int blast) { if (m->kind < GATEL || m->kind > SNIPER) return 0; if (blast && m->kind != SNIPER) works_break(m); else if (m->kind == SNIPER) { if (blast) snipe_break(m); else if (h.struck < 1 || !(s_tick & 15)) { sparks(m->x, m->y - 9, 4, 80, 0xffff); sfx(S_CLICK, .7f); h.struck = 1; } } else if (m->kind == MIRROR && !m->dir && !blast && m->t <= 0) { m->state ^= 1; m->t = .3f; sfx(S_CLICK, 1); sfx(S_GLASS, .3f); sparks(m->x, m->y - 6, 5, 70, RGB(200, 255, 244)); } return 1; }
static NOINL void laser_step(Item *m) {
    float x = m->x, y = m->y; switch (m->kind) {
    case GATEL: { int was = GATE_ON(m->t); m->t += STEP; int on = GATE_ON(m->t); if (on && !was && on_view(x, y)) sfx(S_SHOT, .5f); if (!on) break; beam_burns(m, x, y - T + 6, x, down_to(x, y - T + 2) - 3); break; }
    case SWEEP: { if (!solid(cellof(x), cellof(y - T - 2))) { chips(x, y - 6, 8, 60); m->kind = NONE; break; } m->t += STEP; float X, Y, x1, y1; sweep_beam(m, &X, &Y, &x1, &y1); beam_burns(m, x1, y1 - 5, x1, y1); beam_zap(x1, y1); break; }
    case TRIP: if (m->state) { m->t += STEP; break; } if (h.state != OUT && fabsf(h.x - x) < 5 && h.y > y - 7 && h.y - h.h < y - 7) { m->state = 1; m->t = 0; sfx(S_GROWL, 1); sfx(S_CLICK, 1); noise(x, y, 160); float top = y - 14; while (top > y - 110 && !solid(cellof(x), cellof(top - 10))) top -= T; top = cellof(top - 10) * T + T + 6; for (int i = 0; i < 3; i++) { Item *c = put(FLYER, x + (i - 1) * 14, top + 4); if (!c) break; if (hits(c->x - 4, c->y - 8, c->x + 4, c->y)) c->x = x; c->state = 1; c->t = .5f + i * .25f; } } break;
    case BEAM: lamp_step(m); break; case MIRROR: if (m->t > 0) m->t -= STEP; break;
    case SNIPER: { if (!solid(cellof(x), cellof(y + 2))) { snipe_break(m); break; } m->t += STEP; float ey = y - 12, tx = h.x, ty = h.y - 6; int see = h.state != OUT && h.safe < .5f && fabsf(tx - x) < 118 && fabsf(ty - ey) < 90 && in_sight(x, ey, tx, ty);
        if (!m->state) { if (see && m->t > .5f) { m->state = 1; m->t = 0; m->vx = tx; m->vy = ty; sfx(S_CLICK, .6f); } break; }
        if (m->state == 1) { if (!see) { m->state = 0; m->t = 0; break; } m->dir = tx > x ? 1 : -1; m->vx = tx; m->vy = ty; if (m->t > 1.7f) { m->state = 2; m->t = 0; sfx(S_CLICK, 1); } }      /* the thread follows you; then it stands still, and that is when to move */
        else if (m->state == 2) { if (m->t > .3f) { m->state = 3; m->t = 0; sfx(S_SHOT, 1); sfx(S_FLAME, .5f); s_shake = fmaxf(s_shake, .06f); } }
        else if (m->state == 3) { if (m->t < .25f) { float dx = m->vx - x, dy = m->vy - ey, l = sqrtf(dx * dx + dy * dy) + .1f, X = x + dx / l * 10, Y = ey + dy / l * 10, x1 = X, y1 = Y; ray_to(&x1, &y1, dx / l, dy / l, 60); beam_burns(m, X, Y, x1, y1); beam_zap(x1, y1); } if (m->t > 1.2f) { m->state = 0; m->t = 0; } }
        break; }
    }
}
