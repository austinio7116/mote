/* The five enemies of WolfMote 2, posed.   body KIND FRAME SCALE > raw floats (H*SCALE rows of W*SCALE: r g b, 1 + material + depth*.005); joints on stderr.
   One unit is one pixel of the finished picture.  x right, y up from the floor, z away from the player: a figure faces -z. */
#include "../guns/sculpt.h"
enum { COAT, COATIN, TROUS, BOOT, BELT, IRON, PLATE, BRS, SKN, WOOD, STL, RAG, FUR, EMBER, EYE, BLK, BONE, HOOD, BLOOD, GOLD, NM };
#define CW 112
#define CH 112
typedef struct { V g; float rx, ry, rz; V pel; float tx, ty, tz; V foot[2]; V hand[2]; V elb[2]; V hd; float hx, hy, hz; V wp; float wu, wl, wr; int held; float fl; float cloth; float o1, o2; V bl[2]; } Po;
static Po q; static int K; static M Rg, Rt, Rh, Rw; static V hipj[2], knee[2], sho[2], elb[2], hnd[2], neck; static V mz;
static M eul(float x, float y, float z) { V a = v(1, 0, 0), b = v(0, 1, 0), c = v(0, 0, 1); a = roty(rotz(rotx(a, x), z), y); b = roty(rotz(rotx(b, x), z), y); c = roty(rotz(rotx(c, x), z), y); return (M){ a, b, c }; }
static V ik(V a, V c, float l1, float l2, V hint) { V d = sub(c, a); float D = mn(len(d), l1 + l2 - .01f); d = norm(d); float x = (l1 * l1 - l2 * l2 + D * D) / (2 * D), y = sqrtf(mx(l1 * l1 - x * x, 0)); V h = sub(hint, mul(d, dot(hint, d))); return add(a, add(mul(d, x), mul(norm(h), y))); }
/* a cone with an oval section: from a to b, half widths at each end, how deep for its width */
static float oval(V p, V a, V b, float ra, float rb, float dz) { V d = sub(b, a); float h = cl(dot(sub(p, a), d) / dot(d, d), 0, 1); V r = sub(p, add(a, mul(d, h))); float R = ra + (rb - ra) * h; r.z /= dz; return (len(r) - R) * mn(dz, 1); }
static float fold(V p, float ax, float n) { return sinf(atan2f(p.x - ax, -p.z) * n + p.y * .05f); }
#include "kinds.h"
#include "poses.h"
static H map(V p0) { H h = { 1e9f, 0 }; V p = to(Rg, sub(p0, q.g)); switch (K) { case 0: watch(&h, p); break; case 1: boiler(&h, p); break; case 2: hound(&h, p); break; case 3: mask(&h, p); break; default: machine(&h, p); } return h; }
static V env(V r) { V c = mixv(v(.12f, .08f, .06f), v(.04f, .04f, .055f), ss(-.7f, 0, r.y)); c = mixv(c, v(.20f, .24f, .33f), ss(.05f, .8f, r.y)); V k = norm(v(-.55f, .62f, -.56f)); c = add(c, mul(v(2.3f, 2.0f, 1.6f), ss(.72f, .95f, dot(r, k)))); return add(c, mul(v(.35f, .46f, .66f), ss(.80f, .97f, dot(r, norm(v(.92f, .25f, -.1f)))))); }
static V shade(V o, V d, float t, int m) {
    V p = add(o, mul(d, t)); static const V T[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V n = v(0, 0, 0); for (int i = 0; i < 4; i++) n = add(n, mul(T[i], map(add(p, mul(T[i], .12f))).d)); n = norm(n);
    int metal = m == IRON || m == PLATE || m == BRS || m == STL || m == GOLD; float ao = 1; for (int i = 1; i <= 4; i++) { float h = i * 1.5f; ao -= mx(h - map(add(p, mul(n, h))).d, 0) * .115f / i; } ao = cl(ao, .10f, 1);
    V L = norm(v(-.58f, .66f, -.48f)); float sh = 1; for (float s = .8f; s < 45;) { float h = map(add(p, add(mul(L, s), mul(n, .15f)))).d; sh = mn(sh, 6 * h / s); if (h < .02f) { sh = 0; break; } s += cl(h, .4f, 5); } sh = cl(sh, 0, 1);
    float nl = mx(dot(n, L), 0) * sh, up = n.y * .5f + .5f, rim = mx(dot(n, norm(v(.95f, .2f, .1f))), 0); V r = sub(d, mul(n, 2 * dot(d, n)));
    float x = .72f * nl + (.10f + .16f * up) * ao + .10f * rim * ao; if (metal) { V e = env(r); x = x * .62f + (e.x + e.y + e.z) * .30f * (.35f + .65f * sh) * ao; } else x += powf(mx(dot(norm(sub(L, d)), n), 0), 18) * (m == BOOT || m == BELT || m == BLK ? .35f : m == SKN ? .10f : .03f) * sh;
    /* the machine is painted, not polished: one even fall of light over each plate and a small soft shine */
    if (K == 4 && m == IRON) { float w = cl((dot(n, L) + .42f) / 1.42f, 0, 1); x = (.10f + .80f * w * (.55f + .45f * sh)) * (.55f + .45f * ao) + .05f * rim + .22f * ss(.90f, .985f, dot(norm(sub(L, d)), n)) * sh; }
    /* the choppers keep one brightness while they swing, so that they do not flash */
    if (K == 3 && metal) x = mn(x, m == PLATE ? .66f : .56f);
    if (K == 2 && (m == PLATE || m == STL)) x = (m == STL ? .74f : .50f) + .10f * dot(n, L) * (.4f + .6f * sh); if (K == 2 && m == IRON) x = mn(x, .74f);
    if (q.fl > 0) { V g = sub(mz, p); float r2 = dot(g, g); x += q.fl * mx(dot(n, norm(g)), 0) * 260 / (r2 + 260); }
    if (m == EMBER) { V g = K == 1 ? sub(to(Rt, sub(to(Rg, sub(p, q.g)), q.pel)), v(-1, 13, -17)) : v(0, 0, 0); x = K == 1 ? .74f - .052f * len(v(g.x * .8f, g.y, 0)) + .10f * sinf(g.x * 1.5f) : .22f + .36f * mx(-n.z, 0) + .12f * nl; } if (m == EYE) x = .9f; return v(x, x, x);
}
static const float WX[5] = { 1.17f, 1, 1.08f, 1.12f, 1 };      /* the thin ones a little broader than life, to carry in a dim room */
int main(int c, char **a) {
    K = atoi(a[1]); float S = atof(a[3]); memset(&q, 0, sizeof q); pose(atoi(a[2])); rig(); int W = CW * S + .5f, HH = CH * S + .5f; float *o = calloc(W * HH * 4, 4);
    #pragma omp parallel for schedule(dynamic, 4) num_threads(2)
    for (int y = 0; y < HH; y++) for (int x = 0; x < W; x++) { V O = v(((x + .5f) / S - CW / 2) / WX[K], CH - 4 - (y + .5f) / S, -70), d = v(0, 0, 1); float t = 0; int m = -1; for (int i = 0; i < 200 && t < 150; i++) { H h = map(add(O, mul(d, t))); if (h.d < .02f) { m = h.m; break; } t += h.d * .7f; } if (m < 0) continue; V s = shade(O, d, t, m); float *w = o + (y * W + x) * 4; w[0] = s.x; w[1] = s.y; w[2] = s.z; w[3] = 1 + m + mn(t, 199) * .005f; }
    fwrite(o, 4, W * HH * 4, stdout);
    #define OUT(n, P) { V z = add(q.g, from(Rg, P)); fprintf(stderr, n " %.1f %.1f %.1f\n", z.x * WX[K] + CW / 2, CH - 4 - z.y, z.z); }
    OUT("head", neck) OUT("hand0", hnd[0]) OUT("hand1", hnd[1]) OUT("wp", q.wp) V mb = to(Rg, sub(mz, q.g)); OUT("mz", mb) V dr = add(q.pel, from(Rt, v(-1, 17, -18))), ch = add(q.pel, from(Rt, v(0, 15, -7))); OUT("door", dr) OUT("chest", ch) return 0;
}
