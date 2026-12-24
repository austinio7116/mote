/* What catches the light: ice, crystals and steel. There is no clock in here: it is a reflection, so it moves when you do and is still when you are. And there is no light laid over the
 * picture: every facet, panel, bevel and rivet that is drawn (design/facets.py finds them) is tilted some way of its kind, and a highlight goes over that one shape, its way and
 * at its moment, and ends where the shape ends. */
#include "facets.h"
static inline uint32_t scatter(uint32_t a) { a *= 2654435761u; a ^= a >> 15; a *= 2246822519u; return a ^ a >> 13; }
static int lum(uint16_t c) { return (c >> 11) * 2 + (c >> 5 & 63) * 2 + (c & 31); }
static float s_move;      /* how fast you are going, 0 to 1: a glint has arms only while it passes; at rest it is a bright point */
static NOINL void star(uint16_t *fb, int x, int y, float k, uint16_t c, int big) {      /* k: how squarely it throws the light at you, 0 to 1 */
    int r = (int)(k * big * s_move + .6f); if ((unsigned)x >= 128 || (unsigned)y >= 128) return; fb[y * 128 + x] = blend(fb[y * 128 + x], RGB(255, 255, 255), 14 + (int)(18 * k));
    for (int d = 1; d <= r; d++) { int q = 32 - d * 22 / (r + 1); static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (int i = 0; i < 4; i++) { int X = x + D[i][0] * d, Y = y + D[i][1] * d; if ((unsigned)X < 128 && (unsigned)Y < 128) fb[Y * 128 + X] = blend(fb[Y * 128 + X], c, q); } }
    if (r >= 3) for (int i = 0; i < 4; i++) { int X = x + (i & 1 ? 1 : -1), Y = y + (i & 2 ? 1 : -1); if ((unsigned)X < 128 && (unsigned)Y < 128) fb[Y * 128 + X] = blend(fb[Y * 128 + X], c, 9); }
}
static float s_ex, s_ey; static void shine_from(void) { float x = (h.mx1 + s_camx) * .65f, y = (h.my1 + s_camy) * .65f, d = fabsf(x - s_ex) + fabsf(y - s_ey); s_move += ((d > 1 ? 1 : d) - s_move) * .16f; s_ex = x; s_ey = y; }
/* how squarely a point at (x, y) in the world, tilted as q says, throws the light at you now */
static inline float facing(float x, float y, uint32_t q, float wide) { float a = (q & 63) * .09817477f, d = fcos(a) * (x - s_ex) + fsin(a) * (y - s_ey) + (float)(q >> 8 & 127); int n = (int)floorf(d); d -= (float)(n & ~127) + 64; if (d < 0) d = -d; return d < wide ? 1 - d / wide : -1; }
/* the brightest of seven texels of a piece of a picture; -1 when none is bright enough */
static int facet(const MoteImage *m, const uint16_t *p, int sx, int sy, int w, int hh, int least, uint32_t q) { int best = least, at_ = -1; for (int i = 0; i < 7; i++) { q = q * 1664525u + 1013904223u; int x = (int)((q >> 9) % (uint32_t)w), y = (int)((q >> 20) % (uint32_t)hh), u = (sy + y) * m->w + sx + x; uint16_t c = p[m->format == 2 ? m->indices[u] : u & 1 ? m->indices[u >> 1] & 15 : m->indices[u >> 1] >> 4]; if (c == 0xF81F || c == 0x07E0) continue; int l = lum(c); if (l > best) { best = l; at_ = y << 8 | x; } } return at_; }
static NOINL void glint(uint16_t *fb, const MoteImage *m, const uint16_t *p, int sx, int sy, int w, int hh, int x, int y, int least, uint32_t id, uint16_t c, int big) { uint32_t q = scatter(id); float k = facing(x + w / 2 + s_cx, y + hh / 2 + s_cy, q, 7); if (k < 0) return; int g = facet(m, p, sx, sy, w, hh, least, q); if (g >= 0) star(fb, x + (g & 255), y + (g >> 8), k, c, big); }
/* a square of the ground: x0 to x1, y0 to y1 of it, the rest is edge */
static HOT(facets) void facets(uint16_t *fb, int sc, int tx, int ty, int x0, int x1, int y0, int y1, uint16_t c) {
    const uint8_t *map = FACET[sc].map; const Facet *sh = FACET[sc].shape; int wx = tx * T, wy = ty * T, u0 = wx % 48, v0 = wy % 48, X = wx - s_cx, Y = wy - s_cy; if (X + x0 < 0) x0 = -X; if (X + x1 > 128) x1 = 128 - X; if (Y + y0 < 0) y0 = -Y; if (Y + y1 > 128) y1 = 128 - Y;
    struct { int32_t s; int16_t a, b; uint8_t id, k; } S[16], *f; for (int i = 0; i < 16; i++) S[i].id = 0;
    for (int j = y0; j < y1; j++) { const uint8_t *m = map + (v0 + j) * 48 + u0; uint16_t *d = fb + (Y + j) * 128 + X; for (int i = x0; i < x1; i++) { int id = m[i]; if (!id) continue; f = &S[id & 15]; if (f->id != id) {
            int cx = sh[id].x - u0 - i, cy = sh[id].y - v0 - j; cx = ((cx + 72) % 48) - 24 + wx + i; cy = ((cy + 72) % 48) - 24 + wy + j; uint32_t q = scatter((uint32_t)(id * 7919 + cx * 131 + cy * 50021)); float a = (q & 63) * .09817477f, ca = fcos(a), sa = fsin(a);
            f->id = (uint8_t)id; f->k = sh[id].k; f->a = (int16_t)(ca * 256); f->b = (int16_t)(sa * 256); f->s = (int32_t)((ca * (wx - s_ex) + sa * (wy - s_ey) + (float)(q >> 8 & 127)) * 256); }
        int v = BUMP[(f->s + f->a * i + f->b * j) >> 8 & 127]; if (v) d[i] = blend(d[i], c, v * f->k >> 4); } }
}
/* the light on a long rim: short soft runs of it that part and meet as you go by */
static HOT(rim) void rim(uint16_t *fb, int X, int Y, int w, int row, int k) {
    if ((unsigned)Y >= 128) return; uint16_t *r = fb + Y * 128; float o = (float)(row * 37 % 251); for (int i = X < 0 ? -X : 0; i < w && X + i < 128; i++) { float x = (float)(X + i + s_cx), v = fsin(x * .093f - s_ex * .121f + o) + fsin(x * .157f + s_ex * .067f - o) + fsin(x * .041f - s_ex * .083f + s_ey * .06f) - 1.35f; if (v > 0) r[X + i] = blend(r[X + i], RGB(255, 255, 255), (int)(k * (v > 1 ? 1 : v))); }
}
static NOINL void shine(uint16_t *fb) {
    if (s_course || s_homely) return; int sc = SCENE, ice = sc == 0, nest = sc == 4, x0 = s_cx / T, y0 = s_cy / T; const MoteImage *t = TER[sc]; const uint16_t *p = s_pal[1]; const uint16_t tint = ice ? RGB(208, 244, 255) : nest ? RGB(160, 255, 232) : sc == 1 ? RGB(255, 236, 168) : sc == 2 ? RGB(224, 200, 255) : RGB(232, 244, 255);
    for (int ty = y0; ty <= y0 + 11; ty++) for (int tx = x0; tx <= x0 + 11; tx++) {
        char c = at(tx, ty); int X = tx * T - s_cx, Y = ty * T - s_cy; uint32_t id = (uint32_t)(tx * 317 + ty * 5003); if (c == '.') { if (!(ice || nest)) continue; int foot = at(tx, ty + 1) == '#', roof = at(tx, ty - 1) == '#';      /* loose shards and crystals */
            for (int k = 0; k < 2; k++) if (foot) glint(fb, t, p, (tx & 1) * 12, 54, 12, 8, X, Y + 4, 90, id + k * 77777u, tint, 2); else if (roof) glint(fb, t, p, 24 + (tx & 1) * 12, 54, 12, 8, X, Y, 90, id + k * 77777u, tint, 2); continue; }
        if (c == '=') { rim(fb, X, Y, 12, ty, 26); continue; } if (c != '#' || dark(tx * 2, ty * 2) > (nest ? 16 : 11)) continue;
        int top = at(tx, ty - 1) != '#', l = at(tx - 1, ty) != '#' ? 2 : 0, r = at(tx + 1, ty) != '#' ? 10 : 12, b = at(tx, ty + 1) != '#' ? 9 : 12, a = top ? 5 : 0; if (top && !nest) { rim(fb, X, Y, 12, ty, 30); rim(fb, X, Y + 1, 12, ty, ice ? 24 : 16); }
        facets(fb, sc, tx, ty, l, r, a, b, tint);
        const uint8_t *q = FACET[sc].at + (ty & 3) * 4 + (tx & 3); for (int i = q[0]; i < q[1]; i++) { int g = FACET[sc].spark[i], gx = g & 15, gy = g >> 4; if (gy < a || gy >= b || gx < l || gx >= r) continue; float k = facing(tx * T + gx, ty * T + gy, scatter(id * 31u + i), 7); if (k > 0) star(fb, X + gx, Y + gy, k, tint, ice ? 3 : 2); } }
}
/* the same for things that lie about */
static void shine_on(uint16_t *fb, const Item *m, int i, int x, int y) {
    int cx, cy = 0, n = 2; const MoteImage *im = &live_img; const uint16_t *p = s_pal[4]; uint16_t c = RGB(240, 248, 255); switch (m->kind) { case COIN: im = THING[SKIN]; p = s_pal[2]; cx = 4; c = RGB(220, 255, 220); break; case BIG: im = THING[SKIN]; p = s_pal[2]; cx = 15; n = 4; c = RGB(255, 246, 200); break; case BOMB: im = THING[SKIN]; p = s_pal[2]; cx = 6; break;
    case KEG: cx = 2; break; case CRUSHER: cx = 7; y += 4; break; case TURRET: cx = 6; y += 4; break; case SPRING: cx = 10; break;
    case CASE: im = &gear_img; p = s_pal[5]; cx = 2; cy = 1; n = 3; break; case SEALED: im = &gear_img; p = s_pal[5]; cx = 1; cy = 3; n = 3; c = RGB(255, 224, 255); break; case RELIC: im = &gear_img; p = s_pal[5]; cx = m->dir ? m->dir + 1 : 0; cy = 3; n = 5; c = RGB(255, 246, 200); break; default: return; }
    while (n--) glint(fb, im, p, cx * 16, cy * 16, 16, 16, x - 8 - s_cx, y - 16 - s_cy, 90, (uint32_t)(i * 977 + n * 5557) + 12345u, c, 3);
}
