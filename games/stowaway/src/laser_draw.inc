#include "sniper.h"
/* how the lasers look: light laid on along the longer way, a few dots across */
static const uint16_t STEEL[5] = { RGB(44, 52, 86), RGB(62, 72, 116), RGB(92, 108, 152), RGB(152, 172, 216), RGB(232, 244, 255) };
#define L_RED RGB(255, 72, 96)
static NOINL void beam_draw(uint16_t *fb, float x0, float y0, float x1, float y1, uint16_t c, float w, float k) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); int steep = fabsf(dy) > fabsf(dx), n = (int)(steep ? fabsf(dy) : fabsf(dx)); if (n < 1 || w <= 0) return; float cs = n / l, R = w * 5; int r = (int)(R / cs) + 1; if (r > 15) r = 15; int8_t q[16]; for (int j = 0; j <= r; j++) { float d = j * cs, g = 1 - d / R; q[j] = (int8_t)(d <= w * .45f && w >= 1 ? -1 : d <= w ? (int)(32 * k) : g > 0 ? (int)(g * g * 17.6f * k) : 0); }
    for (int i = 0; i <= n; i++) { int X = (int)(x0 + dx * i / n + .5f), Y = (int)(y0 + dy * i / n + .5f); if (steep ? (unsigned)Y >= 128 : (unsigned)X >= 128) continue; for (int j = -r; j <= r; j++) { int a = q[j < 0 ? -j : j]; if (!a) continue; int u = steep ? X + j : X, v = steep ? Y : Y + j; if ((unsigned)u >= 128 || (unsigned)v >= 128) continue; uint16_t *p = &fb[v * 128 + u]; *p = a < 0 ? blend(*p, 0xffff, (int)(32 * k)) : blend(*p, c, a); } }
}
static void steel_box(uint16_t *fb, int x, int y, int w, int hh) { for (int j = 0; j < hh; j++) for (int i = 0; i < w; i++) dot(fb, x + i, y + j, STEEL[j == 0 ? 4 : j < hh / 2 ? 3 : j < hh - 1 ? 2 : 0]); }
static void lens(uint16_t *fb, int x, int y) { steel_box(fb, x - 4, y - 3, 8, 6); for (int k = 0; k < 6; k++) dot(fb, x - 1 + k % 3, y - 1 + k / 3, L_RED); }
static int s_far;      /* 1: it stands further back, and is a shade darker */
static void steel_ball(uint16_t *fb, int cx, int cy, int r, int seam) { static const int8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { float u = (float)x / r, v = (float)y / r, d = u * u + v * v; if (d > 1.05f) continue; float l = .42f * sqrtf(fmaxf(0, 1 - d)) - .3f * u - .55f * v + .38f - (seam && (!x || !y) ? .35f : 0); int i = (int)(l * 4 + .5f + (B[(y & 3) * 4 + (x & 3)] / 16.f - .47f) * .9f); dot(fb, cx + x, cy + y, STEEL[(i = i < 0 ? 0 : i > 4 ? 4 : i) > s_far ? i - s_far : 0]); } }
static void thick(uint16_t *fb, float x0, float y0, float x1, float y1, int w, uint16_t c) { for (int j = 0; j < w; j++) for (int i = 0; i < w; i++) rod(fb, x0 + i, y0 + j, x1 + i, y1 + j, c); }
/* the trip wire runs across the way you walk, from a small post at the back wall to a big one at the front. You go between them, so the front half is drawn over you */
static void wire_draw(uint16_t *fb, const Item *m, int front) {
    float x = m->x - s_cx, y = m->y - s_cy, k = !m->state ? 1 : m->t < 1.3f && ((int)(m->t * 8) & 1) ? .7f : 0, bx = x + 9, by = y - 11, fx = x - 8, fy = y - 2, mx = x, my = y - 7; int X = (int)(front ? fx : bx), Y = (int)(front ? fy : by);
    if (k > 0) { if (front) { beam_draw(fb, mx, my, fx, fy, L_RED, 1.1f, k); } else { beam_draw(fb, bx, by, (bx + mx) / 2, (by + my) / 2, L_RED, .6f, .6f * k); beam_draw(fb, (bx + mx) / 2, (by + my) / 2, mx, my, L_RED, .85f, .8f * k); } }
    if (front) { for (int j = 0; j < 9; j++) for (int i = 0; i < 5; i++) dot(fb, X - 2 + i, Y - 3 + j, STEEL[j == 0 ? 4 : i == 0 ? 3 : i == 4 ? 0 : j == 8 ? 0 : 2]); for (int i = 0; i < 4; i++) dot(fb, X - 1 + i % 2 + 1, Y - 1 + i / 2, i ? L_RED : 0xffff); }
    else { for (int j = 0; j < 12; j++) for (int i = 0; i < 3; i++) dot(fb, X - 1 + i, Y - 2 + j, STEEL[j == 0 ? 2 : i == 2 ? 0 : 1]); dot(fb, X, Y, L_RED); dot(fb, X - 1, Y, L_RED); }
}
static NOINL void lasers_front(uint16_t *fb) { for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (m->kind == TRIP && m->lay == s_lay && fabsf(m->x - s_cx - 64) < 90 && fabsf(m->y - s_cy - 64) < 90) wire_draw(fb, m, 1); } }
static NOINL void laser_draw(uint16_t *fb, Item *m) {
    float cx = s_cx, cy = s_cy, x = m->x - cx, y = m->y - cy; switch (m->kind) {
    case GATEL: { float c = fmodf(m->t, 2.4f); { float b = down_to(m->x, m->y - T + 2) - cy; if (c < 1.4f) { beam_draw(fb, x, y - 7, x, b - 5, L_RED, 1.3f, 1); glow(fb, (int)(x), (int)b - 4, 12, L_RED, 14); } else if (c > 2.1f) beam_draw(fb, x, y - 7, x, b - 5, L_RED, .4f, .5f); lens(fb, (int)(x), (int)y - 9); lens(fb, (int)(x), (int)b - 3); } break; }
    case SWEEP: {      /* it hangs at the back, thin and dim; the beam widens as it comes forward, and its foot is where you are */
        float X, Y, x1, y1; sweep_beam(m, &X, &Y, &x1, &y1); float dx = x1 - X, dy = y1 - Y; s_far = 1; for (int j = 0; j < 4; j++) for (int i = 0; i < 12; i++) dot(fb, (int)x - 6 + i, (int)y - 12 + j, STEEL[j == 0 ? 2 : j < 3 ? 1 : 0]); thick(fb, x - 1, y - 2, X - cx - 1, Y - cy - 1, 2, STEEL[0]); steel_ball(fb, (int)x, (int)y - 5, 5, 1); s_far = 0;
        for (int i = 0; i < 8; i++) { float a = i / 8.f, b = (i + 1) / 8.f; beam_draw(fb, X + dx * a - cx, Y + dy * a - cy, X + dx * b - cx, Y + dy * b - cy, L_RED, .7f + a * .9f, .45f + .5f * a); }
        int fx = (int)(x1 - cx), fy = (int)(y1 - cy); glow(fb, fx, fy - 1, 12, RGB(255, 96, 80), 18); for (int j = -5; j <= 1; j++) { int w = j < -3 ? 1 : j < -1 ? 2 : j < 1 ? 4 : 3; for (int i = -w; i <= w; i++) dot(fb, fx + i, fy + j, abs(i) == w ? L_RED : abs(i) == w - 1 && w > 2 ? RGB(255, 200, 120) : 0xffff); } break; }
    case TRIP: wire_draw(fb, m, 0); if (m->state && m->t < 2 && ((int)(m->t * 4) & 1)) glow(fb, (int)x, (int)y - 20, 60, RGB(200, 48, 72), 11); break;
    case BEAM: { int d = m->dir; if (m->state < 2) { int16_t p[8][2]; int tx, ty, n = lamp_way(m, p, &tx, &ty); float k = m->state ? m->t * 2 : 1; for (int i = 1; i < n; i++) beam_draw(fb, p[i - 1][0] - cx, p[i - 1][1] - cy, p[i][0] - cx, p[i][1] - cy, RGB(168, 255, 232), 1.2f, k); glow(fb, (int)(p[n - 1][0] - cx), (int)(p[n - 1][1] - cy), 13, s_burn > 0 ? RGB(255, 168, 72) : RGB(168, 255, 232), 15); } lens(fb, (int)x - d * 2, (int)y - 6); break; }
    case MIRROR: { float to = m->state ? .785f : -.785f, a = m->t > 0 ? to - (m->state ? 1.571f : -1.571f) * m->t / .3f : to, c = cosf(a) * 7, s = sinf(a) * 7; y -= 6; thick(fb, x - c - 1, y - s - 1, x + c - 1, y + s - 1, 4, STEEL[1]); thick(fb, x - c - 1, y - s - 1, x + c - 1, y + s - 1, 3, STEEL[3]); rod(fb, x - c, y - s, x + c, y + s, 0xffff); if (!m->dir) { disc(fb, (int)x, (int)y, 2, RGB(255, 200, 88), 32); if (fmodf(s_time, 1.6f) < .3f) glow(fb, (int)x, (int)y, 8, RGB(255, 224, 140), 14); } break; }
    case SNIPER: {      /* thirteen pictures of the gun, straight up to straight down, on a stand that stays as it is */
        int st = m->state; float ey = y - 12, tx = st ? m->vx - cx : x + m->dir * 40, ty = st ? m->vy - cy : ey + 6 + 9 * sinf(m->t * 1.3f), dx = tx - x, dy = ty - ey, l = sqrtf(dx * dx + dy * dy) + .1f; dx /= l; dy /= l; float X = x + dx * 15, Y = ey + dy * 15, kick = st == 3 ? 3.5f * fmaxf(0, 1 - m->t * 4) : 0, warm = st == 1 ? fminf(1, m->t / 1.7f) : st == 2 ? 1 : 0;
        int left = dx < 0, f = (int)(atan2f(dy, fabsf(dx)) * 3.8197f + 6.5f); f = f < 0 ? 0 : f > 12 ? 12 : f;
        if (st == 1 || st == 2) beam_draw(fb, X, Y, tx, ty, L_RED, st == 2 && ((int)(m->t * 30) & 1) ? .6f : .35f, .7f);
        if (st == 3 && m->t < .5f) { float x1 = X + cx, y1 = Y + cy; ray_to(&x1, &y1, dx, dy, 60); beam_draw(fb, X, Y, x1 - cx, y1 - cy, L_RED, 2.4f * (1 - m->t / .6f) + .3f, 1); glow(fb, (int)(x1 - cx), (int)(y1 - cy), 13, RGB(255, 168, 72), 17); }
        spr(fb, &sniper_img, sniper_pal, 216, 36, 28, 28, (int)x - 14, (int)y - 27, left, 256, 0); spr(fb, &sniper_img, sniper_pal, f % 7 * 36, f / 7 * 36, 36, 36, (int)(x - 18 - dx * kick + .5f), (int)(ey - 18 - dy * kick + .5f), left, 256, 0);
        if (warm > 0) { glow(fb, (int)X, (int)Y, 4 + (int)(8 * warm), st == 2 ? RGB(255, 232, 200) : L_RED, 8 + (int)(16 * warm)); for (int i = 0; i < 3; i++) { float a = m->t * 7 + i * 2.094f, r = 11 * (1 - fmodf(m->t * 1.6f + i * .33f, 1)); dot(fb, (int)(X + cosf(a) * r), (int)(Y + sinf(a) * r), RGB(255, 176, 176)); } }
        if (st == 3 && m->t < .14f) { glow(fb, (int)X, (int)Y, 18, RGB(255, 200, 160), 26); for (int i = -1; i < 2; i++) rod(fb, X, Y, X + dx * (i ? 5 : 10) - dy * i * 6, Y + dy * (i ? 5 : 10) + dx * i * 6, 0xffff); }
        break; }
    }
}
/* the thick glass door: too thick for the whip. Under the light it goes red from where it is struck, then yellow, and runs */
static void glass_door(uint16_t *fb, int tx, int ty, int X, int Y) {
    int top = at(tx, ty - 1) != 's', end = at(tx, ty + 1) != 's'; float hot = s_burn > 0 && tx == s_burnx && ty <= s_burny && ty > s_burny - 5 ? s_burn : 0; int hy = s_burnh - s_cy;
    for (int j = 0; j < 12; j++) { int V = Y + j; if ((unsigned)V >= 128) continue; int run = hot > .6f ? (int)((hot - .6f) * 6 * (.5f + .5f * sinf((ty * 12 + j) * .9f))) : 0; for (int i = 1 + run; i < 11 - run; i++) { int U = X + i; if ((unsigned)U >= 128) continue; uint16_t *p = &fb[V * 128 + U]; int edge = i == 1 + run || i == 10 - run, sh = (i * 2 + ty * 12 + j) % 29;
        uint16_t c = edge ? RGB(216, 248, 255) : RGB(112, 200, 216); int k = edge ? 25 : sh < 4 ? 24 : sh == 6 ? 18 : 11; if (sh < 4 && !edge) c = RGB(196, 240, 255); if (hot > 0) { float d = fabsf((float)(V - hy)) / 26, e = clampf(hot * 1.7f - d, 0, 1); if (e > 0) { c = blend(c, e > .75f ? RGB(255, 232, 128) : RGB(255, 96, 64), (int)(e * 31)); k += (int)(e * (30 - k)); } } *p = blend(*p, c, k); } }
    if (top) steel_box(fb, X, Y, 12, 3); if (end) steel_box(fb, X, Y + 9, 12, 3);
}
