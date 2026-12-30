/* The lettering GRIMHOLD 3D as solid letters, and a fortress to stand behind it.   title STYLE SCENE HORIZON SCALE > raw floats (128 x 128 pixels, times SCALE: light, hot light, 0, 1 + material + depth*.0004)
   One camera for everything: the eye at 0,0,0, z away from it, 91.4 pixels to one unit at a distance of one, as in the game; HORIZON is the row of the picture at the height of the eye.
   STYLE 0 carved stone, 1 forged iron, 2 iron with fire inside, 9 no letters.  SCENE 0 nothing, 1 the fortress. */
#include <stdint.h>
#include "../guns/sculpt.h"
enum { STONE, IRON, STUD, FIRE, WALL, ROOF, LIT, ROCK, WOOD, CHAIN };
#define FO 91.4f
static int ST, SC; static float HY;
typedef struct { float a, b, c, d; int e; } Sg;      /* a stroke, and which of its ends is free (1 the first, 2 the second) */
typedef struct { int n; float w; Sg s[10]; } Gl;
static const Gl G_[10] = {
 { 7, 10, { { 9, 11.2f, 7.2f, 13, 1 }, { 7.2f, 13, 2.8f, 13, 0 }, { 2.8f, 13, 1, 11.2f, 0 }, { 1, 11.2f, 1, 2.8f, 0 }, { 1, 2.8f, 2.8f, 1, 0 }, { 2.8f, 1, 9, 1, 0 }, { 9, 0, 9, 6.6f, 0 } } },
 { 7, 10, { { 1, 0, 1, 14, 3 }, { 1, 13, 7, 13, 0 }, { 7, 13, 8.8f, 11.4f, 0 }, { 8.8f, 11.4f, 8.8f, 8.6f, 0 }, { 8.8f, 8.6f, 7, 7, 0 }, { 7, 7, 1, 7, 0 }, { 5.2f, 6.6f, 9.2f, .2f, 0 } } },
 { 1, 2, { { 1, 0, 1, 14, 3 } } },
 { 4, 12, { { 1, 0, 1, 14, 3 }, { 1, 13.4f, 6, 5.4f, 0 }, { 6, 5.4f, 11, 13.4f, 0 }, { 11, 0, 11, 14, 3 } } },
 { 3, 10, { { 1, 0, 1, 14, 3 }, { 9, 0, 9, 14, 3 }, { 1, 7, 9, 7, 0 } } },
 { 8, 10, { { 2.8f, 13, 7.2f, 13, 0 }, { 7.2f, 13, 9, 11.2f, 0 }, { 9, 11.2f, 9, 2.8f, 0 }, { 9, 2.8f, 7.2f, 1, 0 }, { 7.2f, 1, 2.8f, 1, 0 }, { 2.8f, 1, 1, 2.8f, 0 }, { 1, 2.8f, 1, 11.2f, 0 }, { 1, 11.2f, 2.8f, 13, 0 } } },
 { 2, 8, { { 1, 0, 1, 14, 3 }, { 1, 1, 8, 1, 2 } } },
 { 6, 10, { { 1, 0, 1, 14, 3 }, { 1, 13, 7, 13, 0 }, { 7, 13, 9, 11, 0 }, { 9, 11, 9, 3, 0 }, { 9, 3, 7, 1, 0 }, { 7, 1, 1, 1, 0 } } },
 { 9, 9.6f, { { 1, 11.6f, 2.6f, 13, 1 }, { 2.6f, 13, 7, 13, 0 }, { 7, 13, 8.6f, 11.4f, 0 }, { 8.6f, 11.4f, 8.6f, 9, 0 }, { 8.6f, 9, 7, 7.3f, 0 }, { 7, 7.3f, 8.8f, 5.4f, 0 }, { 8.8f, 5.4f, 8.8f, 2.8f, 0 }, { 8.8f, 2.8f, 7, 1, 0 }, { 7, 1, 1, 1, 2 } } },
 { 2, 0, { { 3.6f, 7.3f, 7, 7.3f, 1 } } } };
static float mix(float a, float b, float t) { return a + (b - a) * t; } static float fr(float x) { return x - floorf(x); }
static float h2(int a, int b) { return hash3(a, b, 5); }
/* flat distance to a letter; core: distance to the middle line of the nearest stroke */
static float glyph(int g, float x, float y, float hw, float *core) {
    float d = 1e9f; const Gl *q = &G_[g]; int n = q->n; *core = 1e9f;
    for (int i = 0; i < n + (g == 8); i++) { Sg s = i < n ? q->s[i] : G_[9].s[0]; float dx = s.c - s.a, dy = s.d - s.b, L = sqrtf(dx * dx + dy * dy); dx /= L; dy /= L; float u = (x - s.a) * dx + (y - s.b) * dy, v_ = (x - s.a) * -dy + (y - s.b) * dx, e0 = s.e & 1 ? 0 : hw * .42f, e1 = s.e & 2 ? 0 : hw * .42f, w = hw, k;
        float o; if (ST) {      /* free ends of upright strokes run out into points, the lower ones longer */
            float lo = s.e & 1 && dy > .9f ? (ST == 1 ? 3.0f : 2.2f) : 0, hi = s.e & 2 && dy > .9f ? 1.5f : 0; if (u < 0 && lo) w = hw * (1 + u / lo), e0 = lo; if (u > L && hi) w = hw * (1 - (u - L) / hi), e1 = hi; }
        o = mx(fabsf(v_) - w, mx(-e0 - u, u - L - e1)) * (ST ? .8f : 1); d = mn(d, o); k = mx(fabsf(v_), mx(-u, u - L)); *core = mn(*core, k);
        if (!ST && fabsf(dy) > .9f) for (int j = 0; j < 2; j++) if (s.e >> j & 1) { float yy = j ? s.d : s.b, c = (j ? yy - y : y - yy); float sw = hw + 1.35f * ss(2.2f, .1f, c); d = mn(d, mx(fabsf(x - s.a) - sw, mx(-c, c - 2.4f)) * .7f); } }
    return d;
}
typedef struct { float x, y, s, dep; int g, id; } Pl; static Pl pl[10]; static int np;
static void place(void) {      /* GRIMHOLD across the top, 3D below it on the left, larger strokes */
    static const int W[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; float w = 0, gap = 2.6f; for (int i = 0; i < 8; i++) w += G_[W[i]].w + (i ? gap : 0); float s = 120 / w, x = -60; float top = HY - 4, H = 14 * 1.38f; for (int i = 0; i < 8; i++) { pl[np++] = (Pl){ x, top - H, s, ST == 1 ? 5.5f : 6.5f, W[i], i }; x += (G_[W[i]].w + gap) * s; }
    x = -58; pl[np++] = (Pl){ x, HY - 47, 1.62f, 8, 8, 8 }; pl[np++] = (Pl){ x + 11.9f * 1.62f, HY - 47, 1.62f, 8, 7, 9 };
}
static void letters(H *h, V p) {
    for (int i = 0; i < np; i++) { const Pl *q = &pl[i]; float sy = i < 8 ? 1.38f : 1.30f, z = p.z - FO + (i > 7 ? 1.5f : 0); float cx = (p.x - q->x) / q->s, cy = (p.y - q->y) / sy; if (cx < -5 || cy < -8 || cx > G_[q->g].w + 5 || cy > 20 || z < -8 || z > 22) { float b = mx(mx(mx(q->x - 5 - p.x, p.x - q->x - G_[q->g].w * q->s - 5), mx(q->y - 6 - p.y, p.y - q->y - 25)), mx(-5 - z, z - 18)); h->d = mn(h->d, mx(b, 1.f)); if (b > .5f) continue; }
        float core, hw = i < 8 ? ST == 0 ? 1.75f : 1.70f : 1.85f, d = glyph(q->g, cx, cy, hw, &core) * mn(q->s, sy), T = q->dep; if (d - 6 > h->d) { h->d = mn(h->d, d - 5); continue; }
        if (ST == 0) {      /* cut stone: the face rises to a ridge, edges chipped, weather in the pores */
            float n = noise(v(p.x * .5f + i * 9, p.y * .5f, z * .4f)), n2 = noise(v(p.x * 1.5f, p.y * 1.5f + i, z)); d += .55f * mx(n - .45f, 0) * (i < 8 ? 1 : .5f) + .10f * n2; float face = -z - 1.15f * mn(mx(-d, 0), 2.2f); float o = mx(d, mx(face, z - T)); float cr = fabsf(sinf(p.x * .31f + i * 2.1f + 1.3f * noise(v(p.x * .4f, p.y * .4f, 3 + i))) * 6 + (p.y - q->y - 9)) - .22f; if (i < 8 && h2(i, 3) > .45f) o = mx(o, -mx(cr, z - 1.2f)); U(h, o * .75f, STONE); }
        else if (ST == 1) {      /* beaten plate over a heavier back, studs along the strokes */
            float b = .12f * noise(v(p.x * .55f, p.y * .55f, i)); float o = mx(d + b, mx(-z - mn(mx(-d, 0) * 1.2f, .8f), z - T)); U(h, o * .8f, IRON); U(h, mx(d + 1.0f, fabsf(z + .9f) - .35f) * .8f, IRON); const Gl *g = &G_[q->g]; if (i > 7) for (int k = 0; k < g->n; k++) { const Sg *s = &g->s[k]; float L = hypotf(s->c - s->a, s->d - s->b); int m = L > 9 ? 3 : 1; for (int j = 0; j < m; j++) { float t = m > 1 ? .10f + j * .40f : .5f; V c = v(q->x + mix(s->a, s->c, t) * q->s, q->y + mix(s->b, s->d, t) * sy, FO - 1.3f - (i > 7 ? 1.5f : 0)); if (L > 2.8f) U(h, len(sub(p, c)) - .85f, STUD); } } }
        else {      /* dark iron, split open along the middle, burning inside */
            float w = .62f + .40f * noise(v(p.x * .35f, p.y * .35f, 7 + i)); float o = mx(d, mx(-z - 1.0f * mn(mx(-d, 0), 1.0f), z - T)); o = mx(o, -mx((core - w) * mn(q->s, sy), z - 2.4f)); U(h, o * .75f, IRON); U(h, mx(d + .5f, mx(1.7f - z, z - T + 1)), FIRE); } }
}
/* ---- the fortress.  Its middle stands at x 0, z 0 of its own ground, y 0 is the ground */
static float roundt(V q, float r, float hh) { return mx(sqrtf(q.x * q.x + q.z * q.z) - r, fabsf(q.y - hh * .5f) - hh * .5f); }
static float teeth(float a, float y, float top, float n) { return mx(y - top - 7, fabsf(fr(a * n) - .5f) < .27f ? y - top - 7 : y - top); }
static void tower(H *h, V p, float x, float z, float r, float top, int hat, int id) {
    V q = sub(p, v(x, 0, z)); float R = sqrtf(q.x * q.x + q.z * q.z); if (R - r - 14 > h->d) return; float a = atan2f(q.x, q.z) / 6.2832f, y = q.y; float flare = r + 3.5f * ss(top - 16, top - 9, y) + 5 * ss(26, 0, y); float o = mx(R - flare + .5f * (fabsf(fr(y / 9.f) - .5f) > .43f), mx(-y, fabsf(fr(a * 10 + .25f) - .5f) < .28f ? y - top - 6 : y - top)); o = mx(o, -mx(R - r + 1, top - 2 - y)); 
    for (int k = 0; k < 3; k++) { float wa = a - (.5f + (h2(id, k) - .5f) * .25f), wy = top * (.35f + .2f * k); float sl = mx(fabsf(wa) * 6.28f * r - 1.5f, mx(fabsf(y - wy) - 5, 0)); if (sl < 2) { int lit = h2(id + 7, k) > .45f; if (sl < 0) { U(h, mx(o, sl) + .8f, lit ? LIT : ROCK); o = mx(o, -(sl)); } } }
    U(h, o * .7f, WALL);
    if (hat) { float t = (y - top - 2) / (hat * 1.f); float rr = (r + 1) * (1 - t) * (1 - .35f * sinf(3.14f * cl(t, 0, 1))); U(h, mx(R - rr, mx(top + 2 - y, y - top - 2 - hat)) * .55f, ROOF); for (int k = 0; k < 6; k++) { float an = k * 1.047f + .3f; V b = v(sinf(an) * (r + 3), top + 4, cosf(an) * (r + 3)); U(h, cap(q, b, add(b, v(sinf(an) * 4, 15, cosf(an) * 4)), 1.5f, .1f), ROOF); } }
}
static void wall(H *h, V p, V a, V b, float th, float top) { V d = sub(b, a); float L = sqrtf(d.x * d.x + d.z * d.z); d = mul(d, 1 / L); V q = sub(p, a); float u = q.x * d.x + q.z * d.z, w = q.x * -d.z + q.z * d.x; float o = mx(mx(fabsf(u - L / 2) - L / 2, fabsf(w) - th), mx(-q.y, fabsf(fr(u / 11) - .5f) < .28f ? q.y - top - 7 : q.y - top)); if (fabsf(fr(q.y / 10) - .5f) > .44f) o += .5f; U(h, o * .8f, WALL); }
static V FP = { 88, 0, 300 };
static void fortress(H *h, V p) {
    V q = sub(p, FP); q.y += 38;      /* the eye is 38 above the bridge */
    /* rock under everything, falling away into the dark on both sides of the bridge */
    { float R = sqrtf(q.x * q.x * .8f + q.z * q.z), top = 2 - mx(R - 118, 0) * 1.6f; float n = noise(v(q.x * .05f, q.y * .035f, q.z * .05f)) * 16 + noise(v(q.x * .16f, q.y * .1f, q.z * .16f)) * 6; U(h, (q.y - top - (n - 11) * ss(96, 124, R)) * .45f, ROCK); }
    /* the bridge from under our feet to the gate */
    { V a = v(-FP.x, 0, -FP.z), d = norm(v(FP.x - 8, 0, FP.z - 60)); V r = sub(q, a); float u = r.x * d.x + r.z * d.z, w = r.x * -d.z + r.z * d.x; float o = mx(fabsf(w) - 15, mx(q.y - (.5f * (fabsf(fr(u / 13) - .5f) < .44f)), -16 - q.y)); o = mx(o, u - 268); U(h, o * .8f, WALL); float ar = fr(u / 74) - .5f; o = mx(fabsf(w) - 12, mx(q.y + 8, -(q.y + 24 + 60 * ar * ar * 4 * .3f))); (void)ar;
      for (int s = -1; s < 2; s += 2) { float pw = fabsf(w - s * 15) - 2.2f; U(h, mx(pw, mx(-14 - q.y, mx(q.y - 7, u - 268))) * .8f, WALL); float pu = (fr(u / 58) - .5f) * 58; if (u > 20 && u < 270) { V c = v(w - s * 15, q.y, pu); U(h, mx(mx(fabsf(c.x) - 3.4f, fabsf(c.z) - 3.4f), mx(q.y - 17, -60 - q.y)) * .7f, WALL); U(h, cap(c, v(0, 17, 0), v(0, 30, 0), 1.6f, .2f), ROOF); } } }
    /* walls, gate and towers */
    wall(h, q, v(-86, 0, -20), v(-26, 0, -66), 7, 46); wall(h, q, v(26, 0, -66), v(92, 0, -26), 7, 46); wall(h, q, v(-86, 0, -20), v(-60, 0, 70), 7, 46);
    tower(h, q, -26, -66, 15, 74, 0, 1); tower(h, q, 26, -66, 15, 74, 0, 2); tower(h, q, -88, -18, 17, 78, 34, 3); tower(h, q, 94, -24, 17, 66, 30, 4);
    { V g = sub(q, v(0, 0, -66)); float o = mx(mx(fabsf(g.x) - 20, fabsf(g.z) - 9), mx(-g.y, fabsf(fr(g.x / 9) - .5f) < .28f ? g.y - 66 : g.y - 60)); float ar = mx(fabsf(g.x) - 10, g.y > 26 ? sqrtf(g.x * g.x + (g.y - 26) * (g.y - 26)) - 10 : -1); U(h, mx(o, -mx(ar, g.z - 4)) * .8f, WALL); U(h, mx(ar, fabsf(g.z - 3) - 1), LIT); for (int i = -2; i < 3; i++) U(h, cap(g, v(i * 4.4f, 9, -5), v(i * 4.4f, 40, -5), 1.0f, 1.0f), CHAIN), U(h, cap(g, v(i * 4.4f, 9, -5), v(i * 4.4f, 3, -5), 1.0f, .1f), CHAIN); for (int j = 0; j < 4; j++) U(h, cap(g, v(-10, 12 + j * 7, -5), v(10, 12 + j * 7, -5), .8f, .8f), CHAIN); }
    /* the keep: a tall black block with horns at its corners */
    { V k = sub(q, v(4, 0, 22)); k = roty(k, 24); float w = 34 - 5 * ss(0, 60, k.y), top = 138; float o = mx(mx(fabsf(k.x), fabsf(k.z)) - w - 4 * ss(top - 16, top - 9, k.y), mx(-k.y, k.y - top)); for (int s = -1; s < 2; s += 2) for (int t = -1; t < 2; t += 2) { float b = mx(fabsf(k.x - s * w), fabsf(k.z - t * w)) - 6; o = mn(o, mx(b, k.y - top - 4)); U(h, cap(k, v(s * w, top, t * w), v(s * (w + 10), top + 40, t * (w + 10)), 5.5f, .2f), ROOF); }
      if (fabsf(fr(k.y / 11) - .5f) > .44f) o += .6f; for (int s = 0; s < 2; s++) for (int j = 0; j < 4; j++) for (int i = -1; i < 2; i++) { float e = s ? k.x : k.z, f = s ? k.z : k.x; if (e > 0) continue; float wy = 44 + j * 24, r = mx(fabsf(f - i * 15) - 2.0f, fabsf(k.y - wy) - 6.5f); if (r < 0) { U(h, mx(o + 1.5f, r), h2(i + 5 * s + 9, j + 3) > .38f ? LIT : ROCK); o = mx(o, -r); } } U(h, o * .7f, WALL); }
    tower(h, q, 46, 34, 13, 164, 46, 8); tower(h, q, -44, 30, 12, 118, 40, 9);
    /* cages on beams out over the drop */
    for (int s = -1; s < 2; s += 2) { V a = v(s * 26 - 14 * (s < 0), 58, -80), b = add(a, v(s * 22, 3, -14)); U(h, cap(q, a, b, 1.6f, 1.3f), WOOD); V c = add(b, v(0, -16, 0)); U(h, cap(q, b, c, .5f, .5f), CHAIN); V k = sub(q, add(c, v(0, -9, 0))); if (len(k) < 16) { float r = sqrtf(k.x * k.x + k.z * k.z); float an = fr(atan2f(k.x, k.z) / 6.2832f * 7) - .5f; U(h, mx(fabsf(r - 4.5f) - .6f, mx(fabsf(an) * 4 - .5f, fabsf(k.y) - 9)) * .6f, CHAIN); for (int j = -1; j < 2; j++) U(h, mx(fabsf(r - 4.6f) - .8f, fabsf(k.y - j * 8) - .8f), CHAIN); } else U(h, len(k) - 12, CHAIN); }
}
static H map(V p) { H h = { 1e9f, 0 }; if (ST < 9) letters(&h, p); if (SC == 1) fortress(&h, p); return h; }
int main(int c, char **a) {
    ST = atoi(a[1]); SC = atoi(a[2]); HY = atof(a[3]); float S = atof(a[4]); if (ST < 9) place(); int W = 128 * S; float *o = calloc(W * W * 4, 4);
    #pragma omp parallel for schedule(dynamic, 4) num_threads(8)
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { V d = norm(v((x + .5f) / S - 64, HY - (y + .5f) / S, FO)); float t = ST < 9 ? 60 : 90; int m = -1; for (int i = 0; i < 420 && t < 900; i++) { H h = map(mul(d, t)); if (h.d < .02f + t * .0003f) { m = h.m; break; } t += h.d * .8f; } if (m < 0) continue;
        V p = mul(d, t); float e = .08f + t * .0008f; static const V T[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V n = v(0, 0, 0); for (int i = 0; i < 4; i++) n = add(n, mul(T[i], map(add(p, mul(T[i], e))).d)); n = norm(n);
        int L_ = m < WALL; float k = L_ ? 1 : 7, ao = 1; for (int i = 1; i <= 4; i++) { float h = i * 1.1f * k; ao -= mx(h - map(add(p, mul(n, h))).d, 0) * .13f / i / k; } ao = cl(ao, .08f, 1);
        V L = norm(L_ ? v(-.62f, .55f, -.62f) : v(-.75f, .50f, .15f)); float sh = 1; for (float s = .6f * k; s < 40 * k;) { float h = map(add(p, add(mul(L, s), mul(n, .1f * k)))).d; sh = mn(sh, 7 * h / s); if (h < .02f * k) { sh = 0; break; } s += cl(h, .4f * k, 6 * k); } sh = cl(sh, 0, 1);
        float nd = mx(dot(n, L), 0) * sh, x_ = .74f * nd + (.10f + .14f * (n.y * .5f + .5f)) * ao, hot = 0; V r = sub(d, mul(n, 2 * dot(d, n))); if (m == IRON || m == STUD || m == CHAIN) x_ = .55f * nd + .10f * ao + (.65f * ss(.45f, .95f, dot(r, norm(v(-.4f, .8f, -.45f)))) + .18f * ss(.5f, .95f, dot(r, norm(v(.9f, .1f, -.4f))))) * ao * (.35f + .65f * sh);
        if (L_) hot = mx(-n.y, 0) * ao * .9f + mx(dot(n, norm(v(.7f, -.6f, -.4f))), 0) * .35f * ao;      /* the glow from below */
        if (m == FIRE) { x_ = .16f + .62f * noise(v(p.x * .45f, p.y * .35f, 2)); hot = 0; } if (m == LIT) x_ = .75f + .25f * noise(v(p.x * .3f, p.y * .2f, 2)); if (L_ && ST == 1 && m == IRON) x_ *= .62f + .40f * fr((p.y - (p.y > HY - 26 ? HY - 24.5f : HY - 48)) / 23); if (ST == 2 && m == IRON) x_ *= .55f; float *w = o + (y * W + x) * 4; w[0] = x_; w[1] = hot; w[2] = n.y; w[3] = 1 + m + cl(t, 0, 2400) * .0004f; }
    fwrite(o, 16, W * W, stdout); return 0;
}
