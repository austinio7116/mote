/* The guns of WolfMote 2, modelled.   guns GUN FRAME SCALE > raw floats (113 * SCALE rows of 128 * SCALE, r g b a), and the muzzle's place on stderr */
#include "sculpt.h"
/* one frame: where the gun is and which way it points, what its parts are doing */
typedef struct { float x, y, z, up, left, roll; float a, b, c, d, e; float fl; float lx, ly, lz, lg; } P;
static P q; static M gm; static V go; static float F = 140; static V mz; static V fcol; static Hand rh, lh; static int two; static int gun, side; static float lhs = 1;
static inline V G(float x, float y, float z) { return add(go, from(gm, v(x, y, z))); }
static M axes(V x, V y, V z) { return (M){ from(gm, x), from(gm, y), from(gm, z) }; }
/* ------------------------------------------------ the pistol: a heavy service automatic, blued, with brass fittings and walnut grips.   a: slide back 0..1  b: hammer down 1  c: finger on the trigger */
static void pistol(H *h, V p) {
    V l = to(gm, sub(p, go)); if (len(sub(l, v(0, 0, 4))) - 16 > h->d) return; float s = q.a * 4.2f;
    /* frame and grip */
    U(h, box(sub(l, v(0, 1.0f, 3.6f)), 1.2f, 1.0f, 7.2f, .25f), BLUED);
    { V g = rotx(sub(l, v(0, -4.0f, -2.6f)), 14); U(h, box(g, 1.15f, 5.0f, 2.3f, .7f), BLUED); U(h, box(sub(g, v(0, -.2f, 0)), 1.62f, 4.0f, 1.9f, .8f), WALNUT); U(h, cylx(sub(g, v(0, 1.2f, .2f)), .55f, 1.72f, .1f), BRASS); U(h, box(sub(g, v(0, -5.1f, 0)), 1.35f, .4f, 2.5f, .2f), BRASS); }
    U(h, mx(torx(sub(l, v(0, -1.3f, 4.6f)), 1.9f, .32f), -5), BLUED); U(h, cap(l, v(0, .2f, 4.2f), v(0, -2.0f, 4.9f - q.c * .8f), .34f, .28f), BRASS);
    /* barrel, seen when the slide goes back */
    U(h, cylz(sub(l, v(0, 3.5f, 7.6f)), .82f, 6.6f, .1f), STEEL); U(h, cylz(sub(l, v(0, 2.0f, 9)), .5f, 4.6f, .1f), STEEL);
    /* slide: flat sides, a bevel along the top, sighting rib */
    V t = sub(l, v(0, 3.3f, 4.2f - s)); float b = box(t, 1.62f, 1.75f, 8.6f, .16f); V u = v(fabsf(t.x), t.y, t.z); b = smax(b, (u.x + u.y - 2.45f) * .7071f, .12f);
    if (t.z < -2.6f && t.z > -7.9f) { float k = (t.z + t.y * .35f) / 1.3f; k = fabsf(k - floorf(k) - .5f) * 1.3f; b = mx(b, -(mx(.24f - k, 1.38f - u.x) * -1 > 0 ? 9 : -mx(.24f - k, 1.38f - u.x)) * 0 + b); if (k < .30f && u.x > 1.1f && t.y < 1.35f && t.y > -1.0f) b = mx(b, (u.x - 1.28f)); }
    { float port = box(sub(t, v(.9f, 1.4f, .9f)), 1.1f, 1.0f, 1.9f, .1f); b = mx(b, -port); } b = mx(b, -cylz(sub(l, v(0, 3.5f, 14)), .95f, 9, .0f));
    U(h, b, BLUED); U(h, box(sub(t, v(0, 1.86f, .2f)), .42f, .22f, 8.2f, .08f), BLACK); U(h, box(sub(t, v(0, -1.35f, .6f)), 1.68f, .12f, 7.9f, .05f), BRASS);
    U(h, box(sub(l, v(.35f, 3.5f, 5.2f)), 1.0f, .9f, 1.7f, .2f), STEEL);
    /* sights: two posts behind, a brass bead in front */
    { V r = sub(t, v(0, 2.25f, -7.4f)); float n = mx(box(r, 1.0f, .48f, .5f, .1f), -box(sub(r, v(0, .35f, 0)), .36f, .5f, 1, .02f)); U(h, n, BLACK); V a = v(fabsf(r.x) - .68f, r.y - .1f, r.z + .5f); U(h, len(a) - .2f, SILVER); U(h, cap(t, v(0, 2.0f, 7.6f), v(0, 2.55f, 7.6f), .24f, .24f), BRASS); }
    /* hammer */
    { V r = rotx(sub(l, v(0, 1.4f, -4.9f)), q.b > .5f ? -6 : 13); U(h, box(sub(r, v(0, .9f, 0)), .42f, 1.3f, .40f, .12f), STEEL); V k = sub(r, v(0, 2.6f, -.25f)); U(h, torz(k, .78f, .27f), STEEL); U(h, box(sub(r, v(0, 3.5f, -.45f)), .62f, .22f, .5f, .1f), SILVER); }
    { V r = sub(l, v(0, 1.2f, -4.05f)); U(h, box(r, 1.25f, .85f, .5f, .15f), STEEL); V a = v(fabsf(r.x) - .82f, r.y + .1f, r.z + .5f); U(h, len(a) - .24f, BRASS); }
    U(h, box(sub(l, v(-1.35f, 1.7f, -1.6f)), .28f, .34f, 1.2f, .12f), STEEL); U(h, box(sub(l, v(-1.3f, .4f, 1.4f)), .22f, .28f, 1.7f, .1f), STEEL);
    if (q.d > 0) { V r = roty(rotz(sub(l, v(1.6f + q.d * 5.2f, 5.2f + q.d * 4.2f, 4 - q.d * 2)), q.d * 200), 60); U(h, cylz(r, .52f, 1.1f, .08f), BRASS); }
}
/* ------------------------------------------------ the double shotgun: two wide barrels, brass side plates, outside hammers.   a: broken open, degrees  b: hammers down  c: old shells: how far out (0 none)  d: new shells: 1 in the hand .. 0 home  e: lever */
static void shellhead(H *h, V a) { U(h, cylz(a, 1.5f, .12f, .05f), BRASS); U(h, mx(cylz(sub(a, v(0, 0, -.06f)), 1.58f, .16f, .04f), -cylz(a, 1.18f, 1, 0)), BRASS); U(h, cylz(sub(a, v(0, 0, -.1f)), .72f, .12f, .02f), DARK); U(h, cylz(sub(a, v(0, 0, -.2f)), .50f, .14f, .05f), COPPER); }
static float DSX = 2.15f;
static void dbl(H *h, V p) {
    V l = to(gm, sub(p, go)); 
    /* stock and receiver */
    U(h, smin(cap(l, v(0, -1.6f, -8), v(0, -5.6f, -19), 1.75f, 2.3f), box(sub(l, v(0, -1.2f, -6.4f)), 1.9f, 1.7f, 2.2f, .9f), 1.0f), WALNUT);
    float r = box(sub(l, v(0, -.3f, -3.4f)), 3.3f, 2.2f, 3.6f, .7f); U(h, r, CASE); if (l.y > 1.4f) { float e = mx(fabsf(l.x) - 2.55f, fabsf(l.z + 3.5f) - 2.75f); if (fabsf(e) < .17f) U(h, r - .04f, BRASS); } U(h, box(sub(l, v(0, -.5f, -3.4f)), 3.5f, 1.25f, 2.7f, .5f), BRASS); { V a = v(fabsf(l.x) - 3.5f, l.y + .5f, l.z + 3.4f); U(h, torx(a, .72f, .13f), STEEL); U(h, len(a) - .3f, STEEL); }
    U(h, box(sub(l, v(0, 1.6f, -4.2f)), .6f, .35f, 2.4f, .2f), BLUED); { V a = roty(sub(l, v(0, 2.0f, -3.6f)), q.e * 32); U(h, cap(a, v(0, 0, 0), v(0, .15f, -3.6f), .42f, .5f), BRASS); }
    { V a = v(fabsf(l.x) - 2.3f, l.y, l.z); a = rotx(sub(a, v(0, 1.2f, -5.2f)), q.b > .5f ? -26 : 34); U(h, smin(box(sub(a, v(0, .8f, 0)), .36f, 1.1f, .5f, .2f), cap(a, v(0, 1.6f, 0), v(0, 2.3f, -.9f), .4f, .3f), .3f), STEEL); }
    { V a = sub(l, v(0, -3.2f, -5.0f)); U(h, torx(a, 1.6f, .28f), BLUED); }
    /* barrels turn about the hinge */
    V b = rotx(sub(l, v(0, -1.6f, 5.0f)), -q.a); b = add(b, v(0, 1.6f, 4)); U(h, box(sub(l, v(0, -1.9f, 2.6f)), 2.6f, .6f, 3.4f, .3f), CASE); U(h, cylx(sub(l, v(0, -1.6f, 5)), .8f, 3.0f, .1f), STEEL);
    V m = v(fabsf(b.x) - DSX, b.y - .35f, b.z - 25);
    float t = cylz(m, 2.0f, 25, .12f), bore = cylz(m, 1.45f, 29, 0); t = mx(t, -bore); U(h, t, TUBE); U(h, mx(cylz(m, 2.2f, 25.1f, .1f), mx(fabsf(m.z - 24.0f) - .9f, -bore)), STEEL); U(h, mx(cylz(m, 2.18f, 25.1f, .1f), mx(fabsf(m.z + 24) - 1.0f, -bore)), STEEL);
    U(h, box(sub(b, v(0, 1.35f, 25)), .42f, .3f, 24.6f, .1f), BLACK); U(h, len(sub(b, v(0, 2.25f, 48.4f))) - .48f, BRASS); U(h, box(sub(b, v(0, .2f, 25)), .8f, .8f, 24.8f, .1f), BLUED);
    { V a = sub(b, v(0, -1.35f, 12)); float w = smin(box(a, 4.9f, 1.7f, 9.4f, 1.3f), ell(sub(a, v(0, -.3f, 7)), 4.2f, 1.8f, 3.6f), .8f); if (l.z > 0 || q.a > 5) { float gr = fabsf(b.z - 12 - floorf((b.z - 12) / 2.4f + .5f) * 2.4f); if (fabsf(b.x) > 4.2f && gr < .3f && fabsf(b.z - 11) < 6.5f) w += .3f; } U(h, w, WALNUT); U(h, box(sub(b, v(0, -1.1f, 21)), 1.5f, .9f, .9f, .4f), BRASS); }
    if (!(q.a > 8 && q.c == 0 && q.d > .02f)) shellhead(h, sub(m, v(0, 0, -24.5f))); else U(h, cylz(add(m, v(0, 0, 24.0f)), 1.42f, .5f, .05f), DARK);
    if (q.c > 0) { V a = v(fabsf(b.x) - DSX - q.c * 1.6f, b.y - .35f - q.c * 7.5f, b.z + 1.2f + q.c * 5.5f); a = rotx(a, q.c * -130); U(h, cylz(sub(a, v(0, 0, 1.4f)), 1.4f, 1.9f, .15f), RED); U(h, cylz(sub(a, v(0, 0, -.9f)), 1.5f, .75f, .1f), BRASS); shellhead(h, sub(a, v(0, 0, -1.6f))); }
    if (q.d > 0) { V a = v(fabsf(b.x) - DSX * (1 - .12f * q.d), b.y - .35f - q.d * 4.4f, b.z + 1.0f + q.d * 6); U(h, cylz(sub(a, v(0, 0, 1.8f)), 1.4f, 2.1f, .15f), RED); U(h, cylz(sub(a, v(0, 0, -.7f)), 1.5f, .75f, .1f), BRASS); shellhead(h, sub(a, v(0, 0, -1.4f))); }
}
/* ------------------------------------------------ the plasma gun: a glass cell between copper coils, three claws holding the charge.   a: charge along the coils 0..1  b: vents open  c: ball between the claws  d: heat of the coils */
#define PL_A v(-9.0f, -6.4f, 8.3f)
#define PL_B v(-8.8f, 3.6f, 9.7f)
static void plasma(H *h, V p) {
    V l = to(gm, sub(p, go)); if (len(sub(l, v(0, 0, 10))) - 30 > h->d) return;
    /* body */
    { V a = v(fabsf(l.x), l.y, l.z); float b = box(sub(l, v(0, 0, -4.8f)), 2.95f, 3.0f, 4.2f, .6f); b = smax(b, (a.x + l.y - 4.4f) * .7071f, .3f);
      for (int i = 0; i < 3; i++) { float z = l.z + 7.2f - i * 2.0f; b = mx(b, -box(v(a.x - 2.4f, l.y - 1.9f, z), 1.2f, 1.1f, .55f, .1f)); if (q.b > 0) U(h, box(sub(rotz(v(a.x - 2.95f, l.y - 1.55f, z), -45 + q.b * 58), v(0, 1.0f, 0)), .13f, 1.05f, .74f, .08f), SILVER); }
      U(h, b, GREEN); U(h, box(sub(l, v(0, 1.6f, -5.2f)), 1.8f, .8f, 2.9f, .1f), HOT); U(h, box(sub(l, v(0, -.7f, -4.8f)), 3.08f, .3f, 3.9f, .1f), BRASS); }
    /* dial on the back, facing the player */
    { V a = sub(l, v(0, .9f, -9.0f)); U(h, cylz(a, 1.75f, .55f, .15f), BRASS); U(h, cylz(sub(a, v(0, 0, -.35f)), 1.4f, .3f, .05f), DIAL); V n = rotz(sub(a, v(0, -.4f, -.7f)), 60 - q.a * 120); U(h, box(sub(n, v(0, .5f, 0)), .14f, .7f, .08f, .02f), ORANGE); }
    /* spine and lower rail */
    U(h, box(sub(l, v(0, -2.4f, 12)), 1.7f, .9f, 11, .4f), STEEL); U(h, box(sub(l, v(0, -3.4f, 14)), 1.9f, .9f, 5.5f, .5f), WALNUT);
    /* the cell */
    U(h, cylz(sub(l, v(0, .6f, 11.0f)), 2.6f, 11.2f, .3f), GLOW);
    for (int i = 0; i < 3; i++) { float z = 5.4f + i * 5.8f; U(h, torz(sub(l, v(0, .6f, z)), 2.70f, .48f), COPPER); U(h, box(sub(l, v(0, -2.0f, z)), 1.1f, .8f, .9f, .1f), STEEL); }
    U(h, cylz(sub(l, v(0, .6f, .1f)), 3.0f, .8f, .25f), STEEL); U(h, mx(cylz(sub(l, v(0, .6f, 22.4f)), 2.9f, 1.0f, .3f), -cylz(sub(l, v(0, .6f, 23)), 1.6f, 2, .1f)), STEEL); U(h, torz(sub(l, v(0, .6f, 23.3f)), 2.7f, .3f), BRASS);
    /* claws */
    for (int i = 0; i < 3; i++) { V a = rotz(sub(l, v(0, .6f, 0)), i * 120); U(h, smin(cap(a, v(0, 2.7f, 22.5f), v(0, 3.9f, 26.5f), .7f, .6f), cap(a, v(0, 3.9f, 26.5f), v(0, 2.2f, 31), .6f, .28f), .4f), STEEL); U(h, len(sub(a, v(0, 2.15f, 31.2f))) - .38f, COPPER); }
    if (q.c > 0) U(h, len(sub(l, v(0, .6f, 28.5f))) - 1.7f * q.c, GLOW);
    /* the loop: a copper ring at the side, its outer part a walnut grip */
    { static const V P[7] = { { -2.2f, 3.0f, 9.6f }, { -5.4f, 5.2f, 9.9f }, { -8.2f, 3.6f, 9.7f }, { -9.4f, -1.4f, 9.0f }, { -8.6f, -6.2f, 8.3f }, { -5.6f, -7.6f, 8.2f }, { -1.6f, -4.2f, 8.6f } }; for (int i = 0; i < 6; i++) U(h, cap(l, P[i], P[i + 1], .8f, .8f), STEEL); U(h, smin(cap(l, P[2], P[3], 1.25f, 1.3f), cap(l, P[3], P[4], 1.3f, 1.25f), .3f), WALNUT); }
    { V g = rotx(sub(l, v(0, -6.2f, -5.4f)), 16); U(h, box(g, 1.3f, 4.2f, 1.9f, .8f), WALNUT); }
}
#include "guns6.h"
static H map(V p) {
    H h = { 1e9f, 0 }; if (!side) hand(&h, p, &rh); if (two && !side) { if (lhs == 1) hand(&h, p, &lh); else { Hand k = lh; H t = { h.d / lhs, -1 }; k.elbow = add(lh.o, mul(sub(lh.elbow, lh.o), 1 / lhs)); hand(&t, add(lh.o, mul(sub(p, lh.o), 1 / lhs)), &k); if (t.m >= 0) h.d = t.d * lhs, h.m = t.m; } }
    if (gun == 1) pistol(&h, p); else if (gun == 4) dbl(&h, p); else if (gun == 8) plasma(&h, p); else if (gun == 0) knife(&h, p); else if (gun == 2) smg(&h, p); else if (gun == 3) pump(&h, p); else if (gun == 5) chaing(&h, p); else if (gun == 6) flamer(&h, p); else cannon(&h, p); return h;
}
/* ---- light: one lamp high on the left, a little sky, a warm floor; and the flash when there is one */
static V env(V r) { float u = r.y; V c = mixv(v(.13f, .085f, .055f), v(.035f, .035f, .045f), ss(-.7f, .0f, u)); c = mixv(c, v(.20f, .24f, .32f), ss(.05f, .75f, u)); V k = norm(v(-.60f, .72f, -.05f)); float s = ss(.76f, .92f, dot(r, k)), g = sqrtf(r.x * r.x + r.y * r.y) + 1e-4f, w = ss(.90f, .985f, (r.x * -.55f + r.y * .835f) / g) * ss(.05f, .35f, g); c = add(c, mul(v(2.6f, 2.25f, 1.75f), mx(s, w * .85f)));      /* a lamp, and the streak it draws along a barrel */ s = ss(.86f, .98f, dot(r, norm(v(.9f, .30f, .1f)))); return add(c, mul(v(.40f, .55f, .80f), s)); }
static Mt mat(int m, V p) {
    V l = to(gm, sub(p, go)); switch (m) {
    case SKIN: return (Mt){ v(.60f, .355f, .255f), 0, .25f }; case NAIL: return (Mt){ v(.90f, .63f, .50f), 0, .5f }; case SLEEVE: return (Mt){ v(.19f, .21f, .125f), 0, .05f }; case CUFF: return (Mt){ v(.28f, .30f, .175f), 0, .05f }; case LEATHER: return (Mt){ v(.25f, .13f, .07f), 0, .4f };
    case STEEL: return (Mt){ v(.70f, .72f, .76f), 1, .7f }; case TUBE: return (Mt){ v(.36f, .42f, .54f), 1, .8f }; case CASE: { float n = noise(mul(l, .9f)); return (Mt){ mixv(v(.50f, .47f, .49f), v(.50f, .54f, .62f), ss(.2f, .9f, n)), 1, .55f }; } case SILVER: return (Mt){ v(.92f, .92f, .92f), 1, .6f }; case BLUED: return (Mt){ v(.24f, .29f, .42f), 1, .85f }; case BLACK: return (Mt){ v(.05f, .055f, .07f), 0, .5f }; case BRASS: return (Mt){ v(.95f, .66f, .25f), 1, .7f }; case COPPER: return (Mt){ v(.93f, .45f, .24f), 1, .7f };
    case WALNUT: { float n = noise(v(l.x * 1.3f, l.y * 1.6f, l.z * .22f)); float g = .5f + .5f * sinf((l.x * .8f + l.y * 1.5f) * 2.4f + n * 7 + l.z * .12f); return (Mt){ mixv(v(.26f, .10f, .04f), v(.50f, .22f, .08f), .2f + g * .22f), 0, .55f }; }
    case RED: return (Mt){ v(.72f, .07f, .05f), 0, .5f }; case DARK: return (Mt){ v(.01f, .01f, .012f), 0, 0 }; case GREEN: return (Mt){ v(.17f, .23f, .25f), .6f, .6f }; case DIAL: return (Mt){ v(.30f, .24f, .12f), 0, .4f, v(.40f, .26f, .07f) }; case ORANGE: return (Mt){ v(.9f, .2f, .05f), 0, .2f, v(.5f, .08f, 0) };
    case GLOW: { float z = l.z; float w = .55f + .45f * cosf((z - 4 - q.a * 18) * .35f); w = .55f + .45f * w * (.6f + q.d * .4f) + q.d * .35f; if (z > 25) w = 1.5f; return (Mt){ v(.1f, .2f, .4f), 0, .8f, v(.03f * w + .22f * w * w * w, .36f * w + .42f * w * w * w, 1.7f * w) }; }
    case HOT: return (Mt){ v(.05f, .05f, .06f), 0, 0, mul(v(.20f, .62f, 1.25f), .55f + q.b * 1.3f + q.d * .4f) };
    case FLAME: { V d = sub(l, v(0, 4.2f, 27.6f)); float k = d.y > -.5f && l.y > 3 ? cl(1 - d.y / 4.2f, 0, 1) : 1; return (Mt){ v(.3f, .1f, .02f), 0, 0, v(1.1f + .9f * k, .30f + 1.2f * k, .02f + .8f * k * k) }; }
    } return (Mt){ v(.5f, .5f, .5f), 0, .2f };
}
static V shade(V o, V d, float t, int m) {
    V p = add(o, mul(d, t)); float e = .035f; static const V T[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V n = v(0, 0, 0); float cv = 0, w = .22f; for (int i = 0; i < 4; i++) { n = add(n, mul(T[i], map(add(p, mul(T[i], e))).d)); cv += map(add(p, mul(T[i], w * .577f))).d; } n = norm(n); cv = cl(cv / w * .9f, -1, 1);
    Mt a = mat(m, p); float ao = 1; for (int i = 1; i <= 4; i++) { float h = i * .55f; ao -= mx(h - map(add(p, mul(n, h))).d, 0) * .34f / (i * 1.0f); } ao = cl(ao, .12f, 1);
    V L = norm(v(-.55f, .78f, -.42f)); float sh = 1; for (float s = .25f; s < 14; ) { float h = map(add(p, add(mul(L, s), mul(n, .05f)))).d; sh = mn(sh, 5 * h / s); if (h < .01f) { sh = 0; break; } s += cl(h, .12f, 1.5f); } sh = cl(sh, 0, 1);
    float nl = mx(dot(n, L), 0) * sh; V r = sub(d, mul(n, 2 * dot(d, n))); float fr = powf(1 - mx(-dot(d, n), 0), 4);
    V amb = mixv(v(.13f, .09f, .07f), v(.21f, .23f, .29f), n.y * .5f + .5f); float rim = mx(dot(n, norm(v(.9f, .15f, .15f))), 0);
    V di = add(add(mul(v(1.45f, 1.26f, .98f), nl), mul(amb, ao)), mul(v(.10f, .15f, .24f), rim * ao)); if (m == SKIN || m == NAIL) { di = add(di, mul(v(.20f, .05f, .02f), ss(-.35f, .35f, dot(n, L)) * ao)); }
    V c = mul(v(a.alb.x * di.x, a.alb.y * di.y, a.alb.z * di.z), 1 - a.metal * .82f); V ev = env(r); if (m == BLUED) ev = mul(ev, dot(n, n) > 0 ? .62f : 1); float so = (.35f + .65f * sh) * ao, k = a.metal > 0 ? a.metal : a.gloss * (.05f + .5f * fr); V tint = a.metal > 0 ? mixv(a.alb, v(1, 1, 1), fr * .5f) : v(1, 1, 1); c = add(c, mul(v(ev.x * tint.x, ev.y * tint.y, ev.z * tint.z), k * so));
    V hv = norm(sub(L, d)); float sp = powf(mx(dot(n, hv), 0), 14 + 90 * a.gloss) * a.gloss * sh; c = add(c, mul(tint, sp * (a.metal > 0 ? 1.5f : .5f)));
    if (a.metal > 0 && cv > .02f) c = add(c, mul(tint, cl(cv, 0, .6f) * .75f * (.3f + .7f * sh) * ao)); else if (cv > 0) c = mul(c, 1 + cv * .5f); if (cv < 0) c = mul(c, 1 + cv * .45f);
    if (gun == 8 && m != GLOW) { V l = to(gm, sub(p, go)); V g = sub(v(0, .6f, cl(l.z, 1, 22)), l); float r2 = dot(g, g); float f = mx(dot(to(gm, n), norm(g)), 0) * .7f + .3f; c = add(c, mul(v(a.alb.x * .16f, a.alb.y * .55f, a.alb.z * 1.2f), (.8f + q.d * 1.5f) * f * 7 / (r2 + 5))); }
    if (q.fl > 0) { V g = sub(mz, p); float r2 = dot(g, g); V gn = norm(g); float f = mx(dot(n, gn), 0) * .85f + .22f; float s2 = powf(mx(dot(r, gn), 0), 12) * (a.metal > 0 ? 1.4f : .2f); V b = mul(fcol, q.fl * 420 / (r2 + 260) * ao); c = add(c, v((a.alb.x * f + s2 * tint.x) * b.x, (a.alb.y * f + s2 * tint.y) * b.y, (a.alb.z * f + s2 * tint.z) * b.z)); }
    return add(c, a.glow);
}
/* ---- frames */
static void hset(Hand *h, float a0, float a1, float a2, float i0, float i1, float i2) { for (int i = 0; i < 4; i++) { h->c[i][0] = i ? a0 : i0; h->c[i][1] = i ? a1 : i1; h->c[i][2] = i ? a2 : i2; } }
#include "frames.h"
/* the gun alone, from its right side, for the floor and the status bar: no nearness, a lamp in the same place */
static void sideview(int S, float half, float squash) {
    static const float MID[9] = { 9, 2.6f, 7, 10, 14, 10, 9, 7, 10.5f }; side = 1; pose(0); two = 0; q.a = gun == 8 ? .5f : 0; q.b = q.c = q.d = q.e = q.fl = 0; v_off = v(0, 0, 0); float T = .20f; gm = (M){ norm(v(0, T, -1)), norm(v(0, 1, T)), v(1, 0, 0) }; go = v(0, 0, 60); if (gun == 6 || gun == 2) gm.x = norm(v(0, -T, 1));      /* seen from its other side, where the bottle and the pan are, and turned round */ if (gun == 0) { float c = cosf(62 * DEG), n = sinf(62 * DEG); gm = (M){ v(0, -n, -c), v(1, 0, 0), v(0, c, -n) }; }
    int W = 128 * S, HH = 121 * S; float *o = calloc(W * HH * 4, 4), k = 2 * half / W;
    #pragma omp parallel for schedule(dynamic, 4) num_threads(2)
    for (int y = 0; y < HH; y++) for (int x = 0; x < W; x++) { V O = v((x + .5f - W / 2) * k / squash + MID[gun], -(y + .5f - HH / 2) * k, 0), d = v(0, 0, 1); float t = 30; int m = -1; for (int i = 0; i < 160 && t < 90; i++) { H h = map(add(O, mul(d, t))); if (h.d < .01f) { m = h.m; break; } t += h.d * .8f; } if (m < 0) continue; V s = shade(O, d, t, m); float *q_ = o + (y * W + x) * 4; q_[0] = s.x; q_[1] = s.y; q_[2] = s.z; q_[3] = 1 + m + mn(t, 99) * .01f; }
    fwrite(o, 4, W * HH * 4, stdout); fprintf(stderr, "0 0 0\n");
}
int main(int c, char **a) {
    gun = atoi(a[1]); int f = atoi(a[2]), S = atoi(a[3]); if (f == 100) { sideview(S, atof(a[4]), atof(a[5])); return 0; } pose(f); int W = 128 * S, HH = 121 * S;      /* eight rows more than are seen, for the gun to rise into */ float *o = calloc(W * HH * 4, 4);
    #pragma omp parallel for schedule(dynamic, 4) num_threads(2)
    for (int y = 0; y < HH; y++) for (int x = 0; x < W; x++) { V d = norm(v(((x + .5f) / S - 64) / F, -((y + .5f) / S - 56) / F, 1)); float t = 5; int m = -1; for (int i = 0; i < 110 && t < 90; i++) { H h = map(mul(d, t)); if (h.d < .004f * t * .2f + .004f) { m = h.m; break; } t += h.d * .9f; } if (m < 0) continue; V s = shade(v(0, 0, 0), d, t, m); float *q_ = o + (y * W + x) * 4; q_[0] = s.x; q_[1] = s.y; q_[2] = s.z; q_[3] = 1 + m + mn(t, 99) * .01f; }
    fwrite(o, 4, W * HH * 4, stdout); fprintf(stderr, "%.1f %.1f %.1f", 64 + F * mz.x / mz.z, 56 - F * mz.y / mz.z, mz.z);
    for (int i = 0; i < 1 + two; i++) { const Hand *k = i ? &lh : &rh; V A = k->elbow, B = hl(k, WRIST), C = hl(k, v(0, 0, 4)); float t = 0; if (A.z < 10) t = (10 - A.z) / (B.z - A.z); A = mixv(A, B, t); fprintf(stderr, " %.1f %.1f %.1f %.1f %.1f %.1f %.1f", bend_of(k), 64 + F * A.x / A.z, 56 - F * A.y / A.z, 64 + F * B.x / B.z, 56 - F * B.y / B.z, 64 + F * C.x / C.z, 56 - F * C.y / C.z); }
    fprintf(stderr, "\n"); return 0;
}
