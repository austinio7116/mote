/* A small sculpting kit: shapes as distances, hands that can hold things, light.  The guns are modelled with it and turned into pixels by draw.py.  Centimetres; x right, y up, z forward; the eye is at 0,0,0. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { float x, y, z; } V; typedef struct { V x, y, z; } M;      /* M: three axes */
static inline V v(float x, float y, float z) { return (V){ x, y, z }; }
static inline V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); } static inline V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); } static inline V mul(V a, float k) { return v(a.x * k, a.y * k, a.z * k); }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static inline float len(V a) { return sqrtf(dot(a, a)); } static inline V norm(V a) { return mul(a, 1 / (len(a) + 1e-9f)); }
static inline V cross(V a, V b) { return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); } static inline V mixv(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static inline V to(M m, V p) { return v(dot(p, m.x), dot(p, m.y), dot(p, m.z)); } static inline V from(M m, V p) { return add(add(mul(m.x, p.x), mul(m.y, p.y)), mul(m.z, p.z)); }
static inline float mn(float a, float b) { return a < b ? a : b; } static inline float mx(float a, float b) { return a > b ? a : b; } static inline float cl(float a, float l, float h) { return a < l ? l : a > h ? h : a; } static inline float ss(float a, float b, float x) { x = cl((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline float smin(float a, float b, float k) { float h = mx(k - fabsf(a - b), 0) / k; return mn(a, b) - h * h * k * .25f; } static inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
#define DEG .0174533f
/* nose up, nose left, top to the left; degrees */
static M turn(float up, float left, float roll) { float a = up * DEG, b = -left * DEG, c = roll * DEG; V z = v(sinf(b) * cosf(a), sinf(a), cosf(b) * cosf(a)), x = v(cosf(b), 0, -sinf(b)), y = cross(z, x); return (M){ add(mul(x, cosf(c)), mul(y, sinf(c))), add(mul(y, cosf(c)), mul(x, -sinf(c))), z }; }
static inline V rotx(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x, p.y * c - p.z * s, p.y * s + p.z * c); } static inline V rotz(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x * c - p.y * s, p.x * s + p.y * c, p.z); } static inline V roty(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x * c + p.z * s, p.y, -p.x * s + p.z * c); }
static inline float box(V p, float x, float y, float z, float r) { V q = v(fabsf(p.x) - x + r, fabsf(p.y) - y + r, fabsf(p.z) - z + r); return len(v(mx(q.x, 0), mx(q.y, 0), mx(q.z, 0))) + mn(mx(q.x, mx(q.y, q.z)), 0) - r; }
static inline float cylz(V p, float r, float h, float e) { float a = sqrtf(p.x * p.x + p.y * p.y) - r + e, b = fabsf(p.z) - h + e; return mn(mx(a, b), 0) + sqrtf(mx(a, 0) * mx(a, 0) + mx(b, 0) * mx(b, 0)) - e; }
static inline float cylx(V p, float r, float h, float e) { return cylz(v(p.z, p.y, p.x), r, h, e); } static inline float cyly(V p, float r, float h, float e) { return cylz(v(p.x, p.z, p.y), r, h, e); }
static inline float torz(V p, float R, float r) { float a = sqrtf(p.x * p.x + p.y * p.y) - R; return sqrtf(a * a + p.z * p.z) - r; } static inline float torx(V p, float R, float r) { return torz(v(p.z, p.y, p.x), R, r); }
static inline float cap(V p, V a, V b, float ra, float rb) { V q = sub(p, a), d = sub(b, a); float h = cl(dot(q, d) / dot(d, d), 0, 1); return len(sub(q, mul(d, h))) - ra - (rb - ra) * h; }
static inline float ell(V p, float x, float y, float z) { V q = v(p.x / x, p.y / y, p.z / z); float k = len(q), g = len(v(q.x / x, q.y / y, q.z / z)); return k * (k - 1) / (g + 1e-6f); }
/* what things are made of */
enum { SKIN, NAIL, SLEEVE, CUFF, STEEL, BLUED, BRASS, COPPER, WALNUT, BLACK, RED, GLASS, GLOW, HOT, SILVER, GREEN, LEATHER, DARK, DIAL, ORANGE, CASE, TUBE, FLAME, NMAT };
typedef struct { float d; int m; } H; static inline void U(H *h, float d, int m) { if (d < h->d) { h->d = d; h->m = m; } }
/* a right hand: palm towards -x, fingers along +z, thumb side +y; left = 1 mirrors it */
typedef struct { V o; M r; int left; float c[4][3]; V th[3]; V elbow; int glove; } Hand;
static const float FL[4][3] = { { 4.3f, 2.6f, 2.1f }, { 4.7f, 3.0f, 2.3f }, { 4.4f, 2.8f, 2.2f }, { 3.5f, 2.1f, 1.9f } }; static const float FY[4] = { 3.0f, 1.0f, -.95f, -2.75f }, FR[4] = { 1.02f, 1.05f, 1.0f, .88f };
static void hand(H *h, V p, const Hand *q) {
    V l = to(q->r, sub(p, q->o)); if (q->left) l.x = -l.x; V e = q->elbow; e = to(q->r, sub(e, q->o)); if (q->left) e.x = -e.x;
    V w = v(.1f, -.2f, -5.2f);
    /* the forearm: straight from the elbow, flatter than it is wide, narrowest at the wrist */
    V ax = norm(sub(e, w)), pw = sub(l, w); float al = dot(pw, ax), LL = len(sub(e, w)); V e1 = norm(sub(v(0, 1, 0), mul(ax, ax.y))), e2 = cross(ax, e1); float r1 = dot(pw, e1), r2 = dot(pw, e2), R = sqrtf(r1 * r1 + r2 * r2 / (.76f * .76f)), an = atan2f(r2, r1); float fr = 2.55f + 1.75f * ss(0, 17, al); float fa = smax((R - fr) * .8f, mx(-al - 1.2f, al - LL), .5f);
    if (mn(len(l) - 13, fa - 2.5f) > h->d) return;
    float d = box(v(l.x, l.y - .1f, l.z), 1.35f, 4.0f, 4.3f, 1.25f); d = smin(d, ell(sub(l, v(-.7f, 1.9f, -2.2f)), 1.9f, 2.2f, 3.2f), 1.2f); d = smin(d, fa, 2.2f); int m = SKIN; float dp = d;
    for (int i = 0; i < 4; i++) {
        V a = v(.25f - (i == 0 || i == 3 ? .15f : 0), FY[i], i == 1 ? 4.2f : i == 3 ? 3.4f : 3.9f); float t = 0, f = 1e9f, r = FR[i]; float sp = (1.5f - i) * .02f; V tip = a, dir = a;
        for (int j = 0; j < 3; j++) { t += q->c[i][j] * DEG; dir = norm(v(-sinf(t), sp * cosf(t), cosf(t))); V b = add(a, mul(dir, FL[i][j])); float r2 = r * (j == 0 ? .93f : j == 1 ? .92f : .84f); f = smin(f, cap(l, a, b, r, r2), .25f); a = b; r = r2; tip = b; }
        d = smin(d, f, .42f); V out = v(cosf(t), 0, sinf(t)); if (!q->glove) { V n = sub(l, add(tip, add(mul(out, r * .72f), mul(dir, .15f)))); float nl = mx(len(sub(n, mul(dir, dot(n, dir)))) - .52f, mx(fabsf(dot(n, dir)) - .75f, fabsf(dot(n, out)) - .42f)); if (nl < d + .02f && nl < .02f) { U(h, d - .05f, NAIL); } } }
    { float f = smin(cap(l, v(-.6f, 2.4f, -2.4f), q->th[0], 1.5f, 1.25f), smin(cap(l, q->th[0], q->th[1], 1.18f, 1.12f), cap(l, q->th[1], q->th[2], 1.12f, .92f), .25f), .6f); d = smin(d, f, .7f); }
    /* a fingerless leather glove: bare fingers, a rolled edge at the knuckles, a strap with a buckle at the wrist */
    { float g = smin(dp, d + .12f + mx(l.z - 4.6f, 0) * 3 + (l.z < 3.5f && l.x < -1.6f && len(sub(l, q->th[0])) > 2.2f ? 9 : 0), .1f) - .20f; if (l.z > 3.5f) g = mx(g, l.z - 4.9f - .25f * sinf(l.y * 1.9f)); U(h, g, LEATHER);
      /* the leather ends round the root of the thumb, with a rolled edge */
      { V t1 = mixv(q->th[0], q->th[1], .22f); float s = smin(cap(l, v(-.6f, 2.4f, -2.4f), q->th[0], 1.62f, 1.36f), cap(l, q->th[0], t1, 1.36f, 1.34f), .4f); V ta = norm(sub(q->th[1], q->th[0])); s = mx(s, dot(sub(l, t1), ta) - .1f); U(h, s, LEATHER); }
      if (l.x > .4f && l.z < 3.2f && l.z > -2.2f) { float s = fabsf(l.y - .1f) - 2.1f; if (fabsf(s) < .17f) U(h, g - .02f, WALNUT); }
      /* the band, square to the forearm */
      if (al > -1 && al < 4) { float g2 = (R - fr) * .8f; U(h, smax(g2 - .30f, fabsf(al - 1.4f) - 1.5f, .2f), LEATHER); U(h, smax(g2 - .55f, fabsf(al - 1.3f) - .75f, .15f), BLACK); V bk = v(r2 - 2.45f * .76f - .5f, r1, al - 1.3f); if (r2 > 0) U(h, mx(box(bk, .45f, 1.05f, 1.05f, .2f), -box(bk, 3, .5f, .5f, .05f)), STEEL); } }
    /* wrinkles where the wrist bends, then the rolled sleeve */
    U(h, d, m); float sl = smax((R - fr - .85f - .20f * sinf(al * 1.25f + sinf(an * 2) * 1.3f)) * .75f, mx(5.6f - al, al - LL), .3f); U(h, sl, SLEEVE); float cu = smax((fabsf(R - fr - 1.0f) - .42f) * .75f, fabsf(al - 6.4f) - 1.3f, .3f); U(h, cu, CUFF);
}
typedef struct { V alb; float metal, gloss; V glow; } Mt;
static float hash3(int x, int y, int z) { unsigned n = (unsigned)(x * 374761393 + y * 668265263 + z * 1274126177); n = (n ^ n >> 13) * 1274126177u; return (n ^ n >> 16) % 65536 / 65535.f; }
static float noise(V p) { int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z); float a = p.x - x, b = p.y - y, c = p.z - z, r = 0; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c); for (int i = 0; i < 8; i++) r += hash3(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2)) * (i & 1 ? a : 1 - a) * (i & 2 ? b : 1 - b) * (i & 4 ? c : 1 - c); return r; }
