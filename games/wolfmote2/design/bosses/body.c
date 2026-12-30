/* Four bosses to choose from, posed.   body KIND FRAME SCALE > raw floats (rows of W*SCALE: light, hot light, 0, 1 + material + depth*.004).
   One unit is one pixel of the finished picture.  x right, y up from the floor, z away from the player.  Seen in perspective from half a man's height, so that what leans forward is large.
   Frames: 0 stands, 1 a step, 2 winds up, 3 strikes, 4 second form, 5 second form strikes. */
#include <stdint.h>
#include "../guns/sculpt.h"
enum { COAT, COATIN, TROUS, BOOT, BELT, IRON, PLATE, BRS, SKN, WOOD, STL, RAG, FUR, EMBER, EYE, BLK, BONE, HOOD, BLOOD, GOLD, NM };
#define CW 208
#define CH 132
#define EYEZ -250.f
#define EYEY 48.f
static int K, F; typedef struct { V p; float s, r; } Lt; static Lt lt[8]; static int nl;      /* the fire in it: place, strength, reach */
static int gm = -1, wk = -1, gon; static M GR; static V GO; static int behind;      /* behind: seen from the back, with what only shows there; gm: the picture of the game (100 and up on the command line), wk: which quarter of a walk, GR GO: the whole figure turned and moved, for a fall */
static V out_(V p) { return gon ? add(GO, from(GR, p)) : p; }
static void light(V p, float s, float r) { lt[nl++] = (Lt){ out_(p), s, r }; }
static float wsin(void) { return sinf((wk + .5f) * 1.5708f); } static float wcos(void) { return cosf((wk + .5f) * 1.5708f); }
static float h1(int n) { return hash3(n, 7, 13); } static float tri(float x) { x -= floorf(x); return fabsf(x - .5f) * 2; } static float fr(float x) { return x - floorf(x); }
static float spk(V p, V a, V b, float r) { return cap(p, a, b, r, .12f); }
static V ik(V a, V c, float l1, float l2, V hint) { V d = sub(c, a); float D = mn(len(d), l1 + l2 - .01f); d = norm(d); float x = (l1 * l1 - l2 * l2 + D * D) / (2 * D), y = sqrtf(mx(l1 * l1 - x * x, 0)); V h = sub(hint, mul(d, dot(hint, d))); return add(a, add(mul(d, x), mul(norm(h), y))); }
static M along(V d, V n) { d = norm(d); V s = norm(cross(d, n)); return (M){ s, d, cross(s, d) }; }      /* y runs along d, z faces n */
static M eul(float x, float y, float z) { V a = v(1, 0, 0), b = v(0, 1, 0), c = v(0, 0, 1); a = roty(rotz(rotx(a, x), z), y); b = roty(rotz(rotx(b, x), z), y); c = roty(rotz(rotx(c, x), z), y); return (M){ a, b, c }; }
/* a flat plate from a to b facing n: half width wa at a and wb at b, half as thick as t */
static float slab(V p, V a, V b, V n, float wa, float wb, float t) { V d = sub(b, a); float L = len(d); V q = to(along(d, n), sub(p, a)); float w = wa + (wb - wa) * cl(q.y / L, 0, 1); return mx(mx(fabsf(q.x) - w, fabsf(q.z) - t), mx(-q.y, q.y - L)) * .8f; }
/* a chain through the points, links turned by turns */
static float chain(V p, const V *c, int n, float lk, float r) {
    float best = 1e9f, s0 = 0; for (int i = 0; i + 1 < n; i++) { V d = sub(c[i + 1], c[i]); float L = len(d); V u = mul(d, 1 / L), q = sub(p, c[i]); float a = dot(q, u); float far_ = len(sub(q, mul(u, cl(a, 0, L)))); if (far_ - lk < best) { M m = along(u, fabsf(u.z) > .8f ? v(0, 1, 0) : v(0, 0, -1)); V l = to(m, q); int k0 = (int)floorf((s0 + cl(a, 0, L)) / lk - .5f); for (int k = k0; k < k0 + 2; k++) { float y = l.y - ((k + .5f) * lk - s0); V e = k & 1 ? v(l.x, mx(fabsf(y) - lk * .30f, 0), l.z) : v(l.z, mx(fabsf(y) - lk * .30f, 0), l.x); float o = torz(e, lk * .36f, r); if (o < best) best = o; } } s0 += L; } return best; }
static void hang(V *o, int n, V a, V b, float sag) { for (int i = 0; i < n; i++) { float t = i / (n - 1.f); o[i] = mixv(a, b, t); o[i].y -= sag * 4 * t * (1 - t); } }
static float hook(V p, V a, float s) { V q = sub(p, a); float d = cap(q, v(0, 0, 0), v(0, -s, 0), s * .14f, s * .15f); V c = sub(q, v(s * .42f, -s, 0)); float t = torz(c, s * .42f, s * .15f); if (c.y > 0 && c.x > 0) t = cap(c, v(s * .42f, 0, 0), v(s * .50f, s * .35f, 0), s * .15f, .1f); else if (c.y > 0) t = 9; return mn(d, t); }
static float key(V p, V a, V d, float s) { V q = to(along(d, v(0, 0, -1)), sub(p, a)); float o = cap(q, v(0, 0, 0), v(0, s, 0), s * .07f, s * .07f); o = mn(o, torz(sub(q, v(0, -s * .2f, 0)), s * .2f, s * .075f)); return mn(o, mn(box(sub(q, v(s * .17f, s * .92f, 0)), s * .15f, s * .07f, s * .06f, 0), box(sub(q, v(s * .15f, s * .70f, 0)), s * .12f, s * .06f, s * .06f, 0))); }
/* a hand of claws at w: d the way the fingers go, n the back of the hand */
static void claw(H *h, V p, V w, V d, V n, float L, float curl, float r, int m, int tip) {
    if (len(sub(p, w)) - L * 2.4f > h->d) return; d = norm(d); V s = norm(cross(d, n)); n = cross(s, d); V pa = add(w, mul(d, L * .5f)); U(h, slab(p, sub(w, mul(d, r)), add(pa, mul(d, r)), n, r * 1.6f, r * 3.6f, r * 1.1f), m); float c = cosf(curl), z = sinf(curl);
    for (int i = 0; i < 4; i++) { float o = i - 1.5f; V b = add(pa, mul(s, o * r * 2.1f)), a = norm(add(d, mul(s, o * .20f))); V k = add(b, mul(a, L * (.55f + .06f * (i == 1 || i == 2)))), e = add(k, mul(add(mul(a, c), mul(n, -z)), L * (.85f + .1f * (i & 1)))); U(h, cap(p, b, k, r, r * .85f), m); U(h, len(sub(p, k)) - r * 1.15f, m); U(h, cap(p, k, e, r * .85f, .12f), tip); }
    { V b = add(w, add(mul(d, L * .1f), mul(s, -r * 3))), k = add(b, add(mul(s, -L * .4f), mul(d, L * .25f))), e = add(k, add(mul(d, L * .5f), mul(n, -L * .3f))); U(h, cap(p, b, k, r, r * .85f), m); U(h, cap(p, k, e, r * .85f, .12f), tip); } }
#include "hangman.h"
#include "dirge.h"
#include "surgeon.h"
#include "stag.h"
/* loose things: 0 the weight on the hangman's chain, 1 one link, 2 a link seen from its edge */
static void thing(H *h, V p) { p.y -= 20; if (F == 0) { V w = to(eul(8, -24, 9), p); float b = box(w, 9, 8.5f, 9, .4f); b = mx(b, (fabsf(w.x) + fabsf(w.y) - 15.6f) * .7f); U(h, b, BLK); U(h, mx(b - .7f, fabsf(fabsf(w.y) - 5.2f) - 1.1f), IRON); U(h, mx(b - .7f, fabsf(fabsf(w.x) - 6.0f) - 1.0f), IRON); for (int i = 0; i < 8; i++) { V c = v(i & 1 ? 8 : -8, i & 2 ? 7 : -7, i & 4 ? 8 : -8); U(h, spk(w, c, mul(c, 1.75f), 2.2f), STL); } U(h, spk(w, v(0, 0, -8), v(0, 0, -17), 3.0f), STL); U(h, spk(w, v(-8, 0, 0), v(-16, 1, 0), 2.6f), STL); U(h, spk(w, v(8, 0, 0), v(16, -1, 0), 2.6f), STL); }
    else { V q = rotz(p, F == 1 ? 24 : -20); V e = v(mx(fabsf(q.x) - 3.2f, 0), q.y, q.z); if (F == 2) e = v(e.x, q.z, q.y); U(h, torz(e, 2.6f, 1.2f), STL); } }
static H map(V p) { H h = { 1e9f, 0 }; if (gon) p = to(GR, sub(p, GO)); switch (K) { case 0: hangman(&h, p); break; case 1: dirge(&h, p); break; case 2: surgeon(&h, p); break; case 4: thing(&h, p); break; default: stag(&h, p); } return h; }
static V env(V r) { float c = .05f + .16f * ss(.05f, .8f, r.y) + 1.9f * ss(.74f, .95f, dot(r, norm(v(-.55f, .62f, -.56f)))) + .45f * ss(.80f, .97f, dot(r, norm(v(.92f, .25f, -.1f)))); return v(c, c, c); }
static V shade(V o, V d, float t, int m) {
    V p = add(o, mul(d, t)); static const V T[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V n = v(0, 0, 0); for (int i = 0; i < 4; i++) n = add(n, mul(T[i], map(add(p, mul(T[i], .12f))).d)); n = norm(n);
    int metal = m == IRON || m == PLATE || m == BRS || m == STL || m == GOLD; float ao = 1; for (int i = 1; i <= 4; i++) { float h = i * 1.5f; ao -= mx(h - map(add(p, mul(n, h))).d, 0) * .115f / i; } ao = cl(ao, .10f, 1);
    V L = norm(v(-.58f, .66f, -.48f)); float sh = 1; for (float s = .8f; s < 50;) { float h = map(add(p, add(mul(L, s), mul(n, .15f)))).d; sh = mn(sh, 6 * h / s); if (h < .02f) { sh = 0; break; } s += cl(h, .5f, 6); } sh = cl(sh, 0, 1);
    float nd = mx(dot(n, L), 0) * sh, up = n.y * .5f + .5f, rim = mx(dot(n, norm(v(.95f, .2f, .1f))), 0); V r = sub(d, mul(n, 2 * dot(d, n)));
    float x = .72f * nd + (.08f + .15f * up) * ao + .12f * rim * ao; if (metal) x = x * .66f + env(r).x * .85f * (.3f + .7f * sh) * ao; else x += powf(mx(dot(norm(sub(L, d)), n), 0), 18) * (m == BOOT || m == BELT || m == BLK || m == RAG || m == SKN ? .28f : .03f) * sh;
    float hot = 0; for (int i = 0; i < nl; i++) { V g = sub(lt[i].p, p); float R = lt[i].r, q = R * R / (dot(g, g) + R * R); hot += lt[i].s * q * q * mx(dot(n, norm(g)) + .15f, 0) * (.35f + .65f * ao); }
    if (m == EMBER) { x = .95f; for (int i = 0; i < nl; i++) x = mn(x, .30f + .11f * len(sub(p, lt[i].p))); x = 1.0f - mn(x, .85f) + .1f; hot = 0; } if (m == EYE) x = .9f, hot = 0; if (gm == 19 && (m == EMBER || m == EYE)) x *= .42f; return v(x + hot * .35f, hot, 0);
}
int main(int c, char **a) {
    K = atoi(a[1]); F = atoi(a[2]); if (F >= 100 && K < 4) {      /* what each picture of the game starts from; the poses themselves are in the four files */
        static const uint8_t BASE[4][24] = { { 0, 0, 0, 0, 0, 2, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 4, 4, 4 }, { 0, 0, 0, 0, 0, 2, 2, 2, 3, 3, 4, 4, 4, 4, 4, 5, 5, 4, 4, 4, 4, 4 }, { 0, 0, 0, 0, 0, 2, 3, 2, 3, 3, 4, 4, 4, 4, 4, 4, 5, 4, 4, 4, 3, 3, 5, 4 }, { 0, 0, 0, 0, 0, 2, 2, 3, 3, 3, 2, 4, 5, 5, 5, 4, 5, 5, 4, 4, 3, 2, 5, 4 } }; gm = F - 100; F = BASE[K][gm]; } float S = atof(a[3]); switch (K) { case 0: set_hangman(); break; case 1: set_dirge(); break; case 2: set_surgeon(); break; case 4: break; default: set_stag(); } if (gm == 19) nl = 0; int W = CW * S + .5f, HH = CH * S + .5f; float *o = calloc(W * HH * 4, 4);
    /* first look, with a thick ray for every 2 pixels: where is anything at all, and how near */
    static float near_[CH / 2 + 1][CW / 2 + 1];
    #pragma omp parallel for schedule(dynamic, 2) num_threads(8)
    for (int y = 0; y < CH / 2; y++) for (int x = 0; x < CW / 2; x++) { V O = v(0, EYEY, EYEZ), d = norm(sub(v(x * 2 + 1 - CW / 2, CH - 4 - (y * 2 + 1), 0), O)); float t = 110; near_[y][x] = 999; for (int i = 0; i < 200 && t < 380; i++) { float q = map(add(O, mul(d, t))).d, R = 1.6f * t / 250; if (q < R) { near_[y][x] = t; break; } t += mx(q * .75f - R * .3f, .4f); } }
    #pragma omp parallel for schedule(dynamic, 4) num_threads(8)
    for (int y = 0; y < HH; y++) for (int x = 0; x < W; x++) { V O = v(0, EYEY, EYEZ), d = norm(sub(v((x + .5f) / S - CW / 2, CH - 4 - (y + .5f) / S, 0), O)); int cy = (int)(y / S / 2), cx = (int)(x / S / 2); float t = cy < CH / 2 && cx < CW / 2 ? near_[cy][cx] - 1 : 999; int m = -1; for (int i = 0; i < 260 && t < 380; i++) { if (gon && O.y + d.y * t < 0) break; H h = map(add(O, mul(d, t))); if (h.d < .03f) { m = h.m; break; } t += h.d * .75f; } if (m < 0) continue; V s = shade(O, d, t, m); float *w = o + (y * W + x) * 4; w[0] = s.x; w[1] = s.y; w[3] = 1 + m + cl(t - 140, 0, 249) * .004f; }
    fwrite(o, 4, W * HH * 4, stdout); return 0;
}
