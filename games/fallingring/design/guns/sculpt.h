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
enum { GLOVE, RIB, PLATE, STRIPE, RING, SUIT, SEAM, STEEL, DARKST, BRASS, COPPER, BLACK, YELLOW, WHITE, OLIVE, RUST, TEAL, RED, HOSE, DARK, DIAL, NEEDLE, GLOW, CELL, GEMA, GEMB, GEMC, NMAT };
typedef struct { float d; int m; } H; static inline void U(H *h, float d, int m) { if (d < h->d) { h->d = d; h->m = m; } }
/* a right hand: palm towards -x, fingers along +z, thumb side +y; left = 1 mirrors it */
typedef struct { V o; M r; int left; float c[4][3]; V th[3]; V elbow; int glove; } Hand;
static const float FL[4][3] = { { 4.3f, 2.6f, 2.1f }, { 4.7f, 3.0f, 2.3f }, { 4.4f, 2.8f, 2.2f }, { 3.5f, 2.1f, 1.9f } }; static const float FY[4] = { 3.0f, 1.0f, -.95f, -2.75f }, FR[4] = { 1.02f, 1.05f, 1.0f, .88f };
static int gs; /* 0 as it was  1 plain glove  2 bare fingers  3 padded suit glove  4 machine */
enum { SKIN = NMAT + 4, NAIL, PAD };
/* A hand in a thin leather glove.  Four fingers that stay four fingers (they meet the palm softly, each other not at all), joints, a thumb with its ball and the web behind it, a plain cuff. */
static const float GR_[4][4] = { { 1.00f, .92f, .82f, .68f }, { 1.02f, .94f, .84f, .70f }, { .98f, .90f, .80f, .66f }, { .86f, .78f, .70f, .58f } };
static void leather(H *h, V p, const Hand *q) {
    V l = to(q->r, sub(p, q->o)); if (q->left) l.x = -l.x; V e = to(q->r, sub(q->elbow, q->o)); if (q->left) e.x = -e.x; V w = v(.1f, -.2f, -5.2f);
    V ax = norm(sub(e, w)), pw = sub(l, w); float al = dot(pw, ax), LL = len(sub(e, w)); V e1 = norm(sub(v(0, 1, 0), mul(ax, ax.y))), e2 = cross(ax, e1); float r1 = dot(pw, e1), r2 = dot(pw, e2), R = sqrtf(r1 * r1 + r2 * r2 / (.78f * .78f));
    float arm = smax((R - 2.35f - 1.7f * ss(1, 16, al)) * .8f, mx(2.2f - al, al - LL - 26), .4f); if (mn(len(l) - 14, arm - 1) > h->d) return;
    /* the back of the hand: four bones from the wrist to the knuckles */
    float d = 1e9f; for (int i = 0; i < 4; i++) { float s = cap(l, v(.15f, FY[i] * .52f, -4.4f), v(.15f - (i == 0 || i == 3 ? .15f : 0), FY[i] * .97f, i == 1 ? 3.7f : i == 3 ? 2.9f : 3.4f), 1.45f, 1.12f); d = i ? smin(d, s, 1.1f) : s; }
    d = smin(d, ell(sub(l, v(-.95f, 1.9f, -2.1f)), 1.45f, 1.7f, 3.0f), .9f); d = smin(d, ell(sub(l, v(-.85f, -2.2f, -2.2f)), 1.25f, 1.4f, 2.9f), .9f);      /* the ball of the thumb, the heel */
    d = smin(d, smax((R - 2.15f) * .8f, mx(-al - 1, al - 3.4f), .4f), 1.3f);
    float F = 1e9f, crease = 1e9f;
    for (int i = 0; i < 4; i++) {
        V a = v(.25f - (i == 0 || i == 3 ? .15f : 0), FY[i], i == 1 ? 4.2f : i == 3 ? 3.4f : 3.9f); float t = 0, f = 1e9f, sp = (1.5f - i) * .02f;
        for (int j = 0; j < 3; j++) { t += q->c[i][j] * DEG; V dir = norm(v(-sinf(t), sp * cosf(t), cosf(t))), out = v(cosf(t), 0, sinf(t)), b = add(a, mul(dir, FL[i][j])); float s = cap(l, a, b, GR_[i][j], GR_[i][j + 1]), half = q->c[i][j] * DEG * .5f; V k = add(a, mul(v(cosf(t - half), 0, sinf(t - half)), .20f)); s = mn(s, len(sub(l, k)) - GR_[i][j] * 1.02f); f = j ? smin(f, s, .10f) : s;
            if (j) { V c = sub(l, a); crease = mn(crease, mx(mx(fabsf(dot(c, dir)) - .09f, len(c) - GR_[i][j] * 1.35f), .25f - dot(c, out))); } a = b; }
        F = mn(F, f); }
    d = smin(d, F, .30f);
    { float root = cap(l, v(-.5f, 1.9f, -2.8f), q->th[0], 1.35f, 1.12f), f = smin(cap(l, q->th[0], q->th[1], 1.10f, .96f), cap(l, q->th[1], q->th[2], .98f, .72f), .12f); d = smin(d, root, .9f); d = smin(d, f, .25f); }
    U(h, d + (crease < 0 ? .05f : 0), crease < 0 ? SEAM : GLOVE);
    /* the cuff: a turned edge, one line of stitching, then the sleeve */
    { float c = smax((R - 2.55f - .10f * (al - 2)) * .8f, fabsf(al - 3.3f) - 1.3f, .2f); U(h, c, fabsf(al - 4.1f) < .12f ? SEAM : GLOVE); U(h, arm, SUIT); }
}
static void hand(H *h, V p, const Hand *q) {
    if (gs == 1) { leather(h, p, q); return; }
    V l = to(q->r, sub(p, q->o)); if (q->left) l.x = -l.x; V e = q->elbow; e = to(q->r, sub(e, q->o)); if (q->left) e.x = -e.x;
    V w = v(.1f, -.2f, -5.2f);
    /* the forearm in its thick suit: straight from the elbow */
    V ax = norm(sub(e, w)), pw = sub(l, w); float al = dot(pw, ax), LL = len(sub(e, w)); V e1 = norm(sub(v(0, 1, 0), mul(ax, ax.y))), e2 = cross(ax, e1); float r1 = dot(pw, e1), r2 = dot(pw, e2), R = sqrtf(r1 * r1 + r2 * r2 / (.80f * .80f)), an = atan2f(r2, r1); float fr = 2.75f + 2.1f * ss(0, 17, al); float fa = smax((R - fr) * .8f, mx(-al - 1.2f, al - LL - 26), .5f);
    if (mn(len(l) - 14, fa - 3.2f) > h->d) return;
    /* the palm and its rubber */
    float d = box(v(l.x, l.y - .1f, l.z), 1.45f, 4.1f, 4.3f, 1.25f); d = smin(d, ell(sub(l, v(-.7f, 1.9f, -2.2f)), 2.0f, 2.3f, 3.3f), 1.2f); d = smin(d, smax((R - 2.7f) * .8f, mx(-al - 1.2f, al - 5), .5f), 1.8f);
    for (int i = 0; i < 4; i++) {
        V a = v(.25f - (i == 0 || i == 3 ? .15f : 0), FY[i], i == 1 ? 4.2f : i == 3 ? 3.4f : 3.9f); float t = 0, f = 1e9f, r = FR[i] * 1.10f, sp = (1.5f - i) * .02f; V dir = a;
        for (int j = 0; j < 3; j++) { t += q->c[i][j] * DEG; dir = norm(v(-sinf(t), sp * cosf(t), cosf(t))); V b = add(a, mul(dir, FL[i][j])), out = v(cosf(t), 0, sinf(t)); float r2 = r * (j == 2 ? .88f : .95f); f = smin(f, cap(l, a, b, r, r2), .18f);
            /* a hard plate on the back of every bone, and a rib at every joint */
            V m = sub(l, add(mixv(a, b, j == 2 ? .55f : .52f), mul(out, r * .74f))), k = v(dot(m, out), m.y, dot(m, dir)); if (!gs) U(h, box(k, .50f, r * .80f, FL[i][j] * (j == 2 ? .40f : .34f), .26f), PLATE); if (gs == 2 && j == 2) U(h, box(sub(k, v(.05f, 0, .5f)), .42f, r * .55f, .55f, .2f), NAIL); if (gs == 3 && j < 2) U(h, ell(sub(k, v(-.25f, 0, 0)), .75f, r * .95f, FL[i][j] * .40f), PAD); if (gs == 4) U(h, smax(box(k, .55f, r * .85f, FL[i][j] * .36f, .3f), -1e9f, .1f), STEEL);
            V c = sub(l, a); float along = dot(c, dir); if (j && gs != 1 && gs != 2) U(h, smax(len(sub(c, mul(dir, along))) - r - (gs == 4 ? .22f : .10f), fabsf(along) - (gs == 3 ? .16f : .26f), .1f), gs == 4 ? BRASS : RIB); if (gs == 2 && !j) U(h, smax(cap(l, a, b, r, r2) - .16f, along - 2.2f, .12f), GLOVE); if (gs == 1 && !j) U(h, len(sub(c, mul(out, .45f))) - r * .95f, GLOVE); a = b; r = r2; }
        d = smin(d, f, gs ? .22f : .35f); }
    { float f = smin(cap(l, v(-.6f, 2.4f, -2.4f), q->th[0], 1.6f, 1.35f), smin(cap(l, q->th[0], q->th[1], 1.28f, 1.22f), cap(l, q->th[1], q->th[2], 1.20f, 1.0f), .2f), .6f); d = smin(d, f, .7f); V m = mixv(q->th[1], q->th[2], .45f), td = norm(sub(q->th[2], q->th[1])), c = sub(l, m), up = norm(sub(v(-.35f, 1, 0), mul(td, dot(v(-.35f, 1, 0), td)))), sd = cross(td, up); if (!gs || gs == 4) U(h, box(sub(v(dot(c, up), dot(c, sd), dot(c, td)), v(.92f, 0, 0)), .42f, .85f, .95f, .25f), gs ? STEEL : PLATE); V c1 = sub(l, q->th[1]), t0 = norm(sub(q->th[1], q->th[0])); float al1 = dot(c1, t0); if (gs != 1) U(h, smax(len(sub(c1, mul(t0, al1))) - 1.36f, fabsf(al1) - .28f, .1f), RIB); }
    U(h, d, gs == 2 ? SKIN : GLOVE); if (gs == 2) U(h, smax(d - .2f, mx(mx(l.z - 3.6f, -(l.z + 5)), 1.75f - cap(l, mixv(q->th[0], q->th[1], .55f), q->th[2], 0, 0)), .2f), GLOVE);
    /* the back of the hand: a big plate with a stripe, the knuckles under a bar */
    { V b = sub(l, v(1.55f, .05f, -.5f)); float p2 = box(b, .62f, 3.1f, 2.5f, .45f); p2 = smax(p2, (fabsf(b.y) + fabsf(b.z) - 4.6f) * .7071f, .2f); if (!gs) { U(h, p2, fabsf(b.y - 1.1f) < .55f ? STRIPE : PLATE); U(h, box(sub(l, v(1.25f, .05f, 3.3f)), .72f, 3.5f, .62f, .4f), RING); } if (gs == 1) for (int i = 0; i < 4; i++) U(h, cap(l, v(1.25f, FY[i] * .55f, -2.6f), v(1.35f, FY[i] * .95f, 3.0f), .45f, .55f), GLOVE); if (gs == 3) { U(h, ell(sub(l, v(1.2f, .1f, -.3f)), 1.3f, 3.2f, 3.0f), PAD); } if (gs == 4) { for (int i = 0; i < 4; i++) { U(h, cap(l, v(1.5f, FY[i] * .7f, -2.8f), v(1.5f, FY[i] * .97f, 3.0f), .42f, .42f), BRASS); } U(h, ell(sub(l, v(1.2f, .0f, -2.4f)), 1.1f, 2.6f, 1.6f), STEEL); } }
    /* the ring that locks the glove on, then the sleeve with its folds and a plate along the arm */
    { float g = (R - 3.15f) * .8f; U(h, smax(g, fabsf(al - 2.6f) - 1.15f, .25f), RING); U(h, smax(g - .38f, fabsf(al - 2.6f) - .38f, .15f), DARKST); for (int i = 0; i < 4; i++) { float a = an - i * 1.5708f - .5f; a = a - 6.2832f * floorf(a / 6.2832f + .5f); U(h, smax(g - .62f, mx(fabsf(a) * 3.2f - .55f, fabsf(al - 2.6f) - .8f), .15f), BRASS); } }
    { float fold = .22f * sinf(al * 1.9f + .5f * sinf(an * 2 + al * .3f)); U(h, smax((R - fr - .75f - fold) * .72f, mx(3.6f - al, al - LL), .5f), SUIT); U(h, smax((fabsf(R - fr - .95f) - .40f) * .75f, fabsf(al - 4.5f) - .75f, .3f), SEAM); }
    { float w2 = fabsf(an - .55f); w2 = w2 > 3.1416f ? 6.2832f - w2 : w2; float pl = smax((R - fr - 1.55f) * .72f, mx((w2 - .85f) * fr, fabsf(al - 10.6f) - 4.4f), .5f); U(h, pl, fabsf(al - 8.0f) < .8f ? STRIPE : PLATE); }
}
typedef struct { V alb; float metal, gloss; V glow; } Mt;
static float hash3(int x, int y, int z) { unsigned n = (unsigned)(x * 374761393 + y * 668265263 + z * 1274126177); n = (n ^ n >> 13) * 1274126177u; return (n ^ n >> 16) % 65536 / 65535.f; }
static float noise(V p) { int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z); float a = p.x - x, b = p.y - y, c = p.z - z, r = 0; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c); for (int i = 0; i < 8; i++) r += hash3(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2)) * (i & 1 ? a : 1 - a) * (i & 2 ? b : 1 - b) * (i & 4 ? c : 1 - c); return r; }
