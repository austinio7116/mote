#include "rings.inc"
/* What the gadgets do in the hero's hands. B uses the tool, jump in the air the jetpack; the rest work by themselves. */
static void fire_tool(void) {
    if (s_inl) { dust_sign(1); return; } if (s_small && s_tool != G_SHRINK) { s_told = 162; s_toldt = 2.5f; sfx(S_NO, 1); return; }    if (s_toolt > s_time && s_toolt < s_time + 2) return; int g = s_tool, up = in.my < 0, dn = in.my > 0; float x = h.x + h.face * 5, y = h.y - (h.crouch ? 4 : 7); if (g == G_BLAST) { Item *m = put(BOLT, x, y); if (!m) return; int v = up ? -1 : dn && aloft(); m->vx = v ? 0 : h.face * 270; m->vy = v * 270; if (v) { m->x = x = h.x; m->y = y += v * 6; } else h.vx -= h.face * 26; m->t = .42f; m->dir = h.face; s_toolt = s_time + .38f; sfx(S_BOLT, .9f); sparks(v ? x : x + h.face * 6, y, 4, 60, RGB(176, 255, 232)); }
    if (g == G_FROST) { Item *m = put(FROST, x, y); if (!m) return; m->vx = h.face * (dn ? 90 : up ? 130 : 200); m->vy = dn ? 170 : up ? -150 : 0; m->t = .5f; m->dir = h.face; s_toolt = s_time + .5f; sfx(S_STEAM, .8f); }
    if (g == G_HOOK) { for (int i = 0; i < NITEM; i++) if (s_item[i].kind == HOOK) return; Item *m = put(HOOK, x, y - 3); if (!m) return; m->vx = up ? 0 : h.face * (dn ? 420 : 300); m->vy = up ? -420 : dn ? 0 : -300; m->t = up || dn ? .3f : .42f; if (up) m->x = h.x; s_toolt = s_time + .3f; sfx(S_ROPE, .8f); }
    if (g == G_CLOCK) { still_use(); return; } if (g == G_PUMP) pump_use(); if (g == G_RAY) ray_use(); if (g == G_COLLAR) collar_use(); if (g == G_RINGS) ring_throw(); if (g == G_SHRINK) { if (s_small && (s_nook.in || !grown())) { sfx(S_NO, 1); return; } s_small = !s_small; s_toolt = s_time + .35f; sfx(s_small ? S_GULP : S_BOING, 1); for (int k = 0; k < 14; k++) bit(0, h.x + rnd(-4, 4), h.y - rnd(0, 12), rnd(-40, 40), rnd(-50, 20), .4f, k & 1 ? RGB(240, 168, 232) : RGB(184, 104, 192), 2); }
    if (g == G_SWAP) { Item *m = put(SWAPB, x, y); if (!m) return; m->vx = up || dn ? 0 : h.face * 230; m->vy = up ? -230 : dn ? 230 : 0; if (up || dn) m->x = h.x; m->t = .6f; m->dir = h.face; s_toolt = s_time + .5f; sfx(S_BOLT, .7f); }
    if (g == G_SAW) { for (int i = 0; i < NITEM; i++) if (s_item[i].kind == SAW) return; Item *m = put(SAW, h.x, y); if (!m) return; m->vx = up || dn ? 0 : h.face * 260; m->vy = up ? -260 : dn && aloft() ? 260 : 0; if (dn && !aloft()) m->vx = h.face * 260; m->t = 0; m->dir = h.face; s_toolt = s_time + .3f; sfx(S_SWING, 1); sfx(S_SCRAPE, .6f); }
    if (g == G_SCAT) { s_toolt = s_time + .75f; sfx(S_BOOM, .45f); sfx(S_BOLT, 1); int air = dn && aloft(); float ax = up || air ? 0 : h.face, ay = up ? -1 : air ? 1 : 0; float n = 4; while (n < 40 && !solid(cellof(h.x + ax * n), cellof(y + ay * n))) n += 4; for (int k = -1; k <= 1; k++) { int tx = cellof(h.x + ax * (n + 2) + (ax ? 0 : k * 9)), ty = cellof(y + ay * (n + 2) + (ax ? k * 8 : 0)); glass(tx, ty); crate(tx, ty, ax * 120); } float x0 = ax ? h.x : h.x - 11, x1 = ax ? h.x + ax * n : h.x + 11, y0 = ax ? y - 10 : y, y1 = ax ? y + 9 : y + ay * n; crush(fminf(x0, x1), fminf(y0, y1), fmaxf(x0, x1), fmaxf(y0, y1), ax * 190, 0, 0);
        for (int k = 0; k < 22; k++) { float s = rnd(120, 260), a = rnd(-.45f, .45f); bit(0, h.x + ax * 7, y + ay * 7, (ax * cosf(a) - ay * sinf(a)) * s, (ay * cosf(a) + ax * sinf(a)) * s, rnd(.1f, .2f), k & 1 ? RGB(255, 224, 120) : RGB(255, 160, 72), 1); } if (air) { h.vy = -215; h.rising = 0; h.ground = 0; } else if (!up) h.vx = -h.face * 150; s_shake = fmaxf(s_shake, .07f); }
    if (g == G_WARP) { int dx = up || dn ? 0 : h.face, dy = up ? -1 : dn ? 1 : 0, got = 0; float nx = 0, ny = 0; for (int k = 4; k > 0 && !got; k--) { int tx = cellof(h.x) + dx * k, ty = cellof(h.y - 1) + dy * k; if (tx < 2 || ty < 3 || tx > s_lw - 3 || ty > s_lh - 3 || (!s_lay && in_den(tx, ty)) || solid(tx, ty) || solid(tx, ty - 1) || at(tx, ty) == '^' || liq(tx * T + 6, ty * T + 8) == LAVA) continue; nx = tx * T + 6; ny = ty * T + T - .1f; got = 1; } if (!got) { sfx(S_NO, 1); return; } s_toolt = s_time + .9f; for (int k = 0; k < 14; k++) { float u = k / 13.f; bit(0, h.x + (nx - h.x) * u, h.y - 7 + (ny - h.y) * u, rnd(-14, 14), rnd(-14, 14), .25f + u * .25f, k & 1 ? RGB(240, 168, 232) : RGB(208, 255, 240), 2); } h.x = h.px = nx; h.y = h.py = ny; h.vy = 0; h.h = 13; h.crouch = 0; h.ground = 0; h.coyote = .09f; h.state = FREE; scarf_reset(); sfx(S_CLOTH, .8f); sfx(S_BOING, .4f); }
    h.throwing = .24f;
}
/* the little drone keeps to your shoulder */
static float s_dronet; static void drone_step(void) {
    if (s_pack != G_DRONE || s_inl || h.state == OUT || (s_dronet -= STEP) > 0 || (s_tick & 7)) return; Item *best = 0; float bd = 76 * 76; for (int i = 0; i < NITEM; i++) { Item *e = &s_item[i]; if (!FOE(e->kind) || e->kind == TRADER || is_pal(e) || e->lay != s_lay || (e->kind == FLYER && e->state < 2) || (e->kind == EMBER && !e->state) || (e->kind == SHADE && e->state) || buried(e)) continue; float dx = e->x - h.x, dy = e->y - (e->kind == BOSS ? 18 : 5) - h.y + 16, d = dx * dx + dy * dy; if (d >= bd) continue; int ok = 1; for (int k = 1; k < 8 && ok; k++) if (solid(cellof(h.x + dx * k / 8), cellof(h.y - 16 + dy * k / 8))) ok = 0; if (ok) { bd = d; best = e; } }
    if (!best) return; if (best->kind == BOSS && !boss_open()) return; Item *m = put(BOLT, h.x - h.face * 7, h.y - 18); if (!m) return; float dx = best->x - m->x, dy = best->y - (best->kind == BOSS ? 18 : 5) - m->y, l = sqrtf(dx * dx + dy * dy) + 1; m->vx = dx / l * 220; m->vy = dy / l * 220; m->t = .5f; m->dir = dx < 0 ? -1 : 1; s_dronet = 1.5f; sfx(S_BOLT, .5f);
}
/* reeled in to where the hook holds */
static void step_zip(void) {
    h.t += STEP; float dx = h.rx - h.x, dy = h.stride - (h.y - 9), l = sqrtf(dx * dx + dy * dy); if (h.want > 0) { h.cool = .1f; float v = h.vx; jump(190, S_LEAP); h.vx = clampf(v, -120, 120); return; }
    int go = l > 9 && h.t < .8f && solid(cellof(h.rx), cellof(h.stride)); if (go) { h.vx = dx / l * 245; h.vy = dy / l * 245; if (fabsf(h.vx) > 20) h.face = h.vx > 0 ? 1 : -1; float ox = h.x, oy = h.y; h.drop = .05f; walk_x(h.vx * STEP); fall_y(h.vy * STEP); if (fabsf(h.x - ox) + fabsf(h.y - oy) < .4f) go = 0; } if (!go) { h.state = FREE; h.vy = h.vy < 0 ? -90 : 0; h.vx *= .4f; h.coyote = .12f; h.cool = 0; }
}
static void hammer(void) {      /* one square of hull to a blow */
    if (h.struck) return; if (s_inl) { h.struck = 1; dust_sign(1); return; } int up = in.my < 0, dn = in.my > 0; for (int k = 0; k < 3; k++) { int tx = cellof(up || dn ? h.x : h.x + h.face * 9), ty = dn ? cellof(h.y + 4) : up ? cellof(h.y - 16 - k * 3) : cellof(h.y - (k ? k == 2 ? 12 : 11 : 4)); char c = at(tx, ty); if (hollow_hit(tx, ty, 3)) { h.struck = 1; return; } if (c != '#' && c != 'c') continue; h.struck = 1; sfx(S_THUD, .7f); s_shake = fmaxf(s_shake, .08f); if (steel(tx, ty) || tx < 2 || ty < 2 || tx > s_lw - 3 || ty > s_lh - 3) { sparks(tx * T + 6, ty * T + 6, 8, 90, RGB(255, 236, 170)); return; }
        put_tile(tx, ty, '.'); chips(tx * T + 6, ty * T + 6, 9, 90); sfx(S_BREAK, .5f); for (int d = 0; d < 4; d++) unhold(tx + (d == 0) - (d == 1), ty + (d == 2) - (d == 3)); return; }
}
#include "over.inc"
static int s_jeton; static void jet_start(void) { over_start(); if (h.state == TURNED) return; if (s_inl && s_pack == G_JET && h.coyote <= 0 && h.want > .1f) { dust_sign(1); return; } if (s_pack == G_JET && s_jet > .06f && h.coyote <= 0 && h.want > .1f) { s_jeton = 1; h.want = 0; } }
static void jet_run(int mx) {
    (void)mx; if (h.ground) s_overok = 1; if (s_pack == G_BUB && s_bub > 0 && (s_bub -= STEP) <= 0) sfx(S_BOING, .4f); if (s_pack != G_JET) return; if (s_inl) { s_jeton = 0; return; } if (h.ground) { s_jeton = 0; s_jet = fminf(1, s_jet + 2.2f * STEP); return; } if (!in.jump || s_jet <= 0) { s_jeton = 0; return; } if (!s_jeton) return; s_jet -= STEP / 1.25f; h.vy = toward(h.vy, -96, 2500 * STEP); h.rising = 0;
    if (!(s_tick & 7)) { sfx(S_FLAME, .35f); crush(h.x - 4, h.y, h.x + 4, h.y + 13, 0, 0, 0); } for (int k = -1; k <= 1; k += 2) if (rnd(0, 1) < .5f) bit(0, h.x - h.face * 4 + k * 2, h.y - 3, rnd(-12, 12), rnd(60, 130), .18f, rnd(0, 1) < .5f ? RGB(255, 216, 96) : RGB(255, 140, 48), 1);
}
static int beside(int d, float far) { float x = h.x + d * (HALF + far); return hits(fminf(h.x, x), h.y - 10, fmaxf(h.x, x), h.y - 2); }
static int s_gliding; static void grip_slide(int mx) { s_gliding = s_pack == G_GLIDE && !s_inl && in.jump && !h.rising && h.vy > 20 && !h.ground; if (s_gliding) h.vy = fminf(h.vy, 36); if (h.vy > 70 && have(G_KICK) && mx && !h.ground && beside(mx, .6f)) { h.vy = 70; if (rnd(0, 1) < .06f) dust(h.x + mx * 4, h.y - 2, 1, 6, 6); } }
/* off a wall: any wall within reach of a foot, whichever way you hold; harder in the boots made for it */
static void kick(int d, float up, float out) { h.face = (int8_t)-d; jump(up, S_LEAP); h.vx = -d * out; h.cool = .1f; s_push_off = .13f; dust(h.x + d * 4, h.y - 4, 5, 16, 14); }
static int grip_jump(void) { if (!have(G_KICK) || h.ground) return 0; int d = beside(h.face, 3) ? h.face : beside(-h.face, 3) ? -h.face : 0; if (!d) return 0; kick(d, 218, 100); return 1; }
/* the gloves: on a wall you stay, UP and DOWN climb it, away or jump lets go */
static int wall_at(int d, float y) { return solid(cellof(h.x + d * (HALF + 1.5f)), cellof(y)); }
static int cling(int d) { if (s_small || !(have(G_GRIP) || have(G_MAGB)) || !d || h.carry >= 0 || h.cool > 0 || !wall(d, h.y - 10, h.y - 2) || !wall_at(d, h.y - 9) || liq(h.x, h.y - 2)) return 0; h.state = CLING; h.face = (int8_t)d; h.vx = h.vy = 0; h.ground = 0; h.rising = 0; h.coyote = 0; h.crouch = 0; h.h = 13; h.rope = -1; sfx(S_LEDGE, 1); return 1; }
static NOINL void step_cling(void) {
    int d = h.face; if (!wall_at(d, h.y - 9) || liq(h.x, h.y - 2)) { h.state = FREE; return; } if (h.want > 0) { if (have(G_KICK)) kick(d, 218, 100); else kick(d, 150, 74); return; } if (in.mx == -d) { h.state = FREE; h.cool = .12f; return; }
    if (in.my < 0) { int c = cellof(h.x + d * (HALF + 1.5f)), row = cellof(h.y - 13.5f); if (!solid(c, row) && solid(c, row + 1) && at(c, row) != '^' && room(c * T + 6, (row + 1) * T, 9)) { pull_up((row + 1) * T, d, 0); sfx(S_STEP, 1); return; } if (!wall_at(d, h.y - 9.5f)) return; }
    float v = in.my < 0 ? have(G_MAGB) ? -74 : -36 : in.my > 0 && wall_at(d, h.y - 8) ? have(G_MAGB) ? 82 : 62 : 0, was = h.y; if (!v) return; if (fall_y(v * STEP) > 0) { h.state = FREE; h.ground = 1; h.coyote = .09f; h.vy = 0; h.cool = .1f; return; }
    float o = h.stride; h.stride += was - h.y; if (h.stride < 0) { h.stride += 4800; o += 4800; } if ((int)(o / 7) != (int)(h.stride / 7)) { sfx(S_STEP, .5f); dust(h.x + d * 4, h.y - 11, 1, 6, 6); }
}
/* UP twice changes to the next tool, also in the air. UP twice and held puts the one in the hand down. By anything UP is for it does nothing, and any other button in between calls it off */
#define HOLD_T .45f
static void book_knows(void); static float s_uptap, s_uphold;      /* time since the second press while it is held; 0: not held */
static void tool_next(void) { if (!tools()) return; belt_order(1, -1); s_uphold = 0; s_swapt = .6f; if (tools() > 1) { s_teach = 0; if (!s_knows) { s_knows = 1; book_knows(); } } sfx(S_PICK, .7f); }
static void tool_now(int on) { if (on && s_uphold > 0) tool_next(); }      /* another button while UP is still down: the change comes first, then what the button does */
static void tool_held(int down, float dt) {
    s_swapt -= dt; if (s_toldt <= 0) s_teach -= dt; if (s_uphold <= 0) return; if (h.state != FREE || h.hurt > 0) { s_uphold = 0; return; } if (!down) { tool_next(); return; }
    if (!h.ground || s_tool < 0) return; if ((s_uphold += dt) > HOLD_T) { s_uphold = 0; put_down(); }
}
static int by_me(float x, float y) { return fabsf(x - h.x) < 12 && fabsf(y - h.y) < 8; }
static NOINL int up_twice(void) {
    float was = s_uptap; s_uptap = 0; if (!tools() || h.state != FREE || h.wet || h.carry >= 0 || fire_at() || at(cellof(h.x), cellof(h.y - 4)) == 'H' || by_me(s_exitx, s_exity) || (s_x2 && by_me(s_x2 * T + 6, s_exity))) return 0;
    for (int i = 0; i < NITEM; i++) { int k = s_item[i].kind; if ((k == TERM || k == GEAR || k == WARE || k == VAT || k == GATE || k == FORGE || k == CORE) && by_me(s_item[i].x, s_item[i].y)) return 0; }
    for (int i = 0; i < s_ndoor; i++) if (by_me(s_door[i].x * T + 6, s_door[i].y * T + T)) return 0;
    if (was > 0) { s_uphold = .001f; return 1; } s_uptap = .3f; return 0;
}
/* UP beside something: buy it, change over, or put a hand in the vat */
static int den_up(void); static int gear_up(void) {
    if (den_up() || fire_begin() || core_take()) return 1;     for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind == TERM && m->lay == s_lay && fabsf(m->x - h.x) < 9 && fabsf(m->y - h.y) < 4) { s_find.read ^= 1; sfx(S_CHOOSE, 1); return 1; } }
    Item *b = 0; float bd = 9; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if ((m->kind != GEAR && m->kind != WARE && m->kind != VAT && m->kind != GATE && m->kind != FORGE) || m->lay != s_lay || m->state % 2 || fabsf(m->y - h.y) > 4 || fabsf(m->x - h.x) >= bd) continue; bd = fabsf(m->x - h.x); b = m; } if (!b) return 0; float x = b->x, y = b->y; int w = b->dir;
    if (b->kind == VAT) { if (h.hearts < 2) { sfx(S_NO, 1); return 1; } h.hearts--; h.hurt = .3f; s_shake = .2f; b->state = 1; sfx(S_HURT, .8f); sfx(S_SPLASH, 1); sparks(x, y - 9, 18, 100, RGB(120, 255, 216)); give(w, x + h.face * -14, y - 6); return 1; }
    if (b->kind == GATE) { h.vx = 0; h.x = x; s_side = 1; s_found |= 256 << (s_branch ? 1 : 0); core_home(); sfx(S_WIN, 1); sparks(x, y - 9, 30, 130, RGB(240, 168, 232)); leave(2); return 1; }
    if (b->kind == FORGE) { int r = SEC(SEC_HEART) ? SEC_HEART : SEC(SEC_EYE) ? SEC_EYE : -1; if (r < 0 || !SEC(SEC_LENS)) { sfx(S_NO, 1); return 1; } s_secret = 0; b->state = 1; s_shake = .3f; sfx(S_FLAME, 1); sfx(S_THUD, 1); sparks(x, y - 12, 34, 150, RGB(255, 200, 88)); Item *c = put(RELIC, x, y - 14); if (c) { c->dir = SEC_STAR; c->vy = -200; c->vx = h.face * -18; c->t = -.7f; } return 1; }
    if (b->kind == WARE) { int c = s_wanted ? 0 : (int)b->vx; if (s_coins < c) { sfx(S_NO, 1); s_shake = .06f; return 1; } s_coins -= c; b->kind = NONE; sfx(S_BIG, 1); give(w, x, y - 9); return 1; }
    int old = wear(w); sfx(S_PICK, 1); if (old < 0) b->kind = NONE; else { b->dir = (int8_t)old; b->state = 1; b->t = 0; b->vy = -110; } return 1;
}
