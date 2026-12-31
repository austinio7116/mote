/* The ceiling belt: a second jump in the air and he alone turns over. He falls upwards, runs along whatever is above him, and a jump brings him down again.
 * His box stays the one it was, only the way he falls is changed; he has to stand somewhere before it works again. */
static int s_overg, s_overok; static float s_overt, s_overs;      /* touching; may turn; since when, and the tumble that is left to draw */
static void over_start(void) {
    if (s_pack != G_OVER || h.coyote > 0 || h.want <= .1f) return; if (s_inl) { dust_sign(1); return; } if (!s_overok || s_small || h.carry >= 0 || s_core || liq(h.x, h.y - 5)) { return; }
    h.state = TURNED; h.want = 0; h.rising = 0; h.ground = 0; h.coyote = 0; h.crouch = 0; if (h.h < 13 && room(h.x, h.y, 13)) h.h = 13; h.vy = fminf(h.vy, -60); s_overok = s_overg = 0; s_overt = 0; s_overs = .2f; h.rope = -1; sfx(S_OVER, 1); for (int i = 0; i < 12; i++) { float a = i * .5236f; bit(0, h.x + cosf(a) * 9, h.y - 7 + sinf(a) * 9, -sinf(a) * 60, cosf(a) * 60, .3f, i & 1 ? RGB(150, 240, 110) : RGB(236, 255, 214), 1); }
}
static void over_end(float vy) { h.state = FREE; h.vy = vy; h.want = 0; h.cool = .15f; s_overg = 0; s_overs = .2f; h.squash = 0; }
static NOINL void step_over(void) {
    s_overt += STEP; if (h.hurt > 0 || s_pack != G_OVER || s_inl) { over_end(h.hurt > 0 ? h.vy : 20); return; } int lq = liq(h.x, h.y - 5); if (lq) { over_end(20); return; } int mx = in.mx;
    if (h.want > 0 && s_overt > .1f) { int g = s_overg; if (g) dust(h.x, h.y - h.h, 4, 30, -14); over_end(g ? 60 : 20); sfx(S_LEAP, .8f); return; }
    if (in.my && s_overt > .25f && h.cool <= 0) { float c = climb_at(); if (c >= 0) { h.state = CLIMB; h.rx = c; h.vx = h.vy = 0; s_overg = 0; sfx(h.rope >= 0 ? S_LINE : S_LEDGE, 1); return; } }
    float go = mx * 92.f, v; h.turning = 0; if (s_overg) { int back = mx && h.vx * mx < -8; h.vx = toward(h.vx, go, (mx ? back ? 1500 : 720 : 950) * STEP); h.turning = (uint8_t)(back && fabsf(h.vx) > 24); } else h.vx = toward(h.vx, go, (mx ? 680 : 300) * STEP); if (mx) h.face = (int8_t)mx;
    h.vy = fmaxf(h.vy - 920 * SLOW * STEP, -255 * (.45f + .55f * SLOW)); v = -h.vy; float ox = h.x; if (walk_x(h.vx * STEP)) h.vx = 0; int was = s_overg; s_overg = 0;
    for (float d = v * STEP; d > 0; d -= 1) { float s = d < 1 ? d : 1; if (hits(h.x - HALF, h.y - h.h - s, h.x + HALF, h.y - .05f)) { h.y = (cellof(h.y - h.h - s) + 1) * T + h.h; s_overg = 1; break; } h.y -= s; }
    int cx = cellof(h.x); if (at(cx, cellof(h.y - h.h + 1)) == 'V' && (v > 40 || !was) && !have(G_SPIKE) && (h.safe > 0 || (s_by = 101))) { hero_hurt(h.x - h.face, 1); over_end(40); return; }
    if (!s_overg) return; h.vy = 0; if (!was) { if (v > 60) { float k = clampf((v - 60) / 190, 0, 1); h.squash = .1f + .2f * k; dust(h.x, h.y - h.h, 3 + (int)(k * 6), 30 + 30 * k, -14); sfx(S_LAND, .35f + .65f * k); } crumble(cellof(h.x), cellof(h.y - h.h - 2)); }
    float o = h.stride; h.stride += fabsf(h.x - ox); if ((int)(o / 15) != (int)(h.stride / 15) && fabsf(h.vx) > 12) { sfx(S_STEP, .5f); if (rnd(0, 1) < .5f) dust(h.x - h.face * 3, h.y - h.h, 1, 12, -10); }
}
