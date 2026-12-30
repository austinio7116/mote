/* The arms.  Both elbows stay at one place for every weapon; the forearm runs straight from there, the hand goes on in its line and bends at the wrist no more than it may.  Fingers and thumb close until they touch what is really there. */
static const V EL_R = { 18, -23, 3 }, EL_L = { -19, -24, 9 }; static const V WRIST = { .1f, -.2f, -5.2f }; static float bend_r, bend_l; static int inline_only;
static H map(V p);
static float solid(V p) { int s = side; side = 1; float d = map(p).d; side = s; return d; }      /* how far to the gun alone */
static V hl(const Hand *q, V l) { if (q->left) l.x = -l.x; return add(q->o, from(q->r, l)); } static V hinv(const Hand *q, V w) { V l = to(q->r, sub(w, q->o)); if (q->left) l.x = -l.x; return l; }
static float bend_of(const Hand *q) { return acosf(cl(dot(q->r.z, norm(sub(hl(q, WRIST), q->elbow))), -1, 1)) / DEG; }
static V toward(V d, V want, float lim) { want = norm(want); float a = acosf(cl(dot(d, want), -1, 1)); if (a < 1e-3f) return d; V s = norm(sub(want, mul(d, dot(want, d)))); a = mn(a, lim * DEG); return add(mul(d, cosf(a)), mul(s, sinf(a))); }
/* the hand put to a place on the gun (the middle of the palm where the fingers begin), the palm facing one way, the hand wanting to point another; the arm decides */
static void reach(Hand *q, V at, V face, V want, float lim) {
    V L = v(-1.40f, 0, 2.4f); if (!(len(q->r.z) > .5f)) q->r.z = norm(sub(at, q->elbow)), q->o = at;
    for (int i = 0; i < 24; i++) { V d = norm(sub(i ? hl(q, WRIST) : at, q->elbow)), z = toward(d, want, lim), f = norm(sub(face, mul(z, dot(face, z)))), x = q->left ? f : mul(f, -1); q->r = (M){ x, cross(z, x), z }; q->o = v(0, 0, 0); q->o = sub(at, hl(q, L)); }
}
static V grad(V p) { static const V T[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V n = v(0, 0, 0); for (int i = 0; i < 4; i++) n = add(n, mul(T[i], solid(add(p, mul(T[i], .08f))))); return norm(n); }
static V rest_on(V p, float r) { for (int i = 0; i < 14; i++) { float d = solid(p); if (fabsf(d - r) < .02f) break; p = add(p, mul(grad(p), (r - d) * .7f)); } return p; }
/* moves the place along the palm's own direction until the palm meets the gun, the arm following */
static void press(Hand *q, V at, V face, V want, float lim) {
    face = norm(face); at = sub(at, mul(face, 3)); for (int k = 0; k < 60; k++) { reach(q, at, face, want, lim); float m = 9; for (int i = 0; i < 5; i++) for (int j = 0; j < 5; j++) m = mn(m, solid(hl(q, v(-1.40f, -2.4f + 1.2f * i, -.8f + 1.1f * j)))); if (m < .04f) break; at = add(at, mul(face, cl(m * .6f, .04f, .5f))); }
}
/* every joint bends until its bone lies on the gun, but no further than a finger can */
static void close_on(Hand *q, int first, float m0, float m1, float m2) {
    float M_[3] = { m0, m1, m2 };
    for (int i = first; i < 4; i++) { V a = v(.25f - (i == 0 || i == 3 ? .15f : 0), FY[i], i == 1 ? 4.2f : i == 3 ? 3.4f : 3.9f); float t = 0, r = FR[i];
        for (int j = 0; j < 3; j++) { float r2 = r * (j == 0 ? .93f : j == 1 ? .92f : .84f), sp = (1.5f - i) * .02f, c = j ? 0 : -20, best = c; int out = 0; for (; c <= M_[j]; c += 2) { float w = t + c * DEG, m = 9; V b = add(a, mul(norm(v(-sinf(w), sp * cosf(w), cosf(w))), FL[i][j])); for (int k = 2; k <= 6; k++) m = mn(m, solid(hl(q, mixv(a, b, k / 6.f))) - (r + (r2 - r) * k / 6.f)); if (m > -.08f) out = 1, best = c; else if (out) break; } if (!out) best = j ? 0 : -20;
            q->c[i][j] = best; t += best * DEG; a = add(a, mul(norm(v(-sinf(t), sp * cosf(t), cosf(t))), FL[i][j])); r = r2; } }
}
/* the thumb goes from its root along a line on the gun; two bones of a thumb's length */
static void thumb_on(Hand *q, V a, V b, V c) { V P[3] = { a, b, c }, last = v(0, 0, 0); static const float R_[3] = { 1.16f, 1.02f, .84f }, L[3] = { 0, 2.3f, 1.8f }; for (int i = 0; i < 3; i++) { V w = rest_on(P[i], R_[i]); if (i) w = rest_on(add(last, mul(norm(sub(w, last)), L[i])), R_[i]); last = w; q->th[i] = hinv(q, w); } }
static V gl(V w) { return to(gm, sub(w, go)); }
static float lim_now(void) { return kind < 2 ? 16 : 24; }
/* left palm under a fore-end of half width w whose middle is at x, y, z: the thumb forward along the near side, the fingers round the far one */
static float u_ang;      /* the barrels have dropped by this much about their hinge */
static V ug(float x, float y, float z) { V c = v(0, -1.6f, 5), r = add(rotx(sub(v(x, y, z), c), u_ang), c); return G(r.x, r.y, r.z); }
static void under(float x, float y, float z, float w) {
    memset(&lh, 0, sizeof lh); lh.left = 1; lh.elbow = EL_L; V face = from(gm, rotx(norm(v(.38f, .92f, 0)), u_ang)); press(&lh, ug(x + .2f, y - 2, z), face, from(gm, rotx(v(.75f, .1f, .6f), u_ang)), lim_now()); close_on(&lh, 0, 96, 84, 60);
    V c = v(0, -1.6f, 5), b = add(rotx(sub(gl(hl(&lh, v(-1.4f, 2.9f, -1.6f))), c), -u_ang), c); thumb_on(&lh, ug(x - w - 1.0f, y - .7f, b.z + .6f), ug(x - w - .6f, y + .3f, b.z + 2.8f), ug(x - w - .2f, y + .9f, b.z + 4.6f)); bend_l = bend_of(&lh);
}
/* right hand on a stock or grip: palm on its right side, thumb over the top */
static void right_on(V at, V face, V want, V t0, V t1, V t2) {
    memset(&rh, 0, sizeof rh); rh.elbow = EL_R; press(&rh, G(at.x, at.y, at.z), from(gm, face), from(gm, want), lim_now()); close_on(&rh, 1, 92, 84, 56); for (int j = 0; j < 3; j++) rh.c[0][j] = mx(rh.c[1][j], j == 1 ? 60 : 40); thumb_on(&rh, G(t0.x, t0.y, t0.z), G(t1.x, t1.y, t1.z), G(t2.x, t2.y, t2.z)); bend_r = bend_of(&rh);
}
/* a fist closed round a grip: the fingers go round to the far side, the thumb over the top; a finger's place in the hand is fixed, so nothing sticks out */
static void fist_on(V at, V face, V want) {
    memset(&rh, 0, sizeof rh); rh.elbow = EL_R; reach(&rh, G(at.x, at.y, at.z), from(gm, face), from(gm, want), lim_now()); hset(&rh, 76, 82, 52, 76, 82, 52); rh.th[0] = v(-1.8f, 4.1f, -.6f); rh.th[1] = v(-3.9f, 4.0f, 1.8f); rh.th[2] = v(-4.7f, 2.6f, 3.6f); bend_r = bend_of(&rh);
}
/* a closed fist round a bar: where the middle of the bar lies on the gun, and which way the bar runs (towards the thumb).  The arm says where the hand points, the bar only rolls it */
static void fist_bar(int left, V at, V bar) {
    Hand *q = left ? &lh : &rh; memset(q, 0, sizeof *q); q->left = left; q->elbow = left ? EL_L : EL_R; V a = G(at.x, at.y, at.z), b = from(gm, norm(bar)), g = v(-1.75f, 0, 2.2f), z = norm(sub(a, q->elbow));
    for (int i = 0; i < 6; i++) { V y = norm(sub(b, mul(z, dot(b, z)))), x = left ? cross(y, z) : cross(y, z); q->r = (M){ x, y, z }; q->o = v(0, 0, 0); q->o = sub(a, hl(q, g)); z = toward(norm(sub(hl(q, WRIST), q->elbow)), norm(sub(from(gm, v(left ? .15f : -.1f, .2f, 1)), mul(b, dot(b, from(gm, v(left ? .15f : -.1f, .2f, 1)))))), 16); }
    hset(q, 80, 84, 54, 80, 84, 54); q->th[0] = v(-2.3f, 3.6f, -.6f); q->th[1] = v(-3.7f, 3.6f, 1.4f); q->th[2] = v(-4.6f, 2.5f, 2.7f); if (left) bend_l = bend_of(q); else bend_r = bend_of(q);
}
/* the right hand comes over the top of a shell (or two side by side): the back of the hand towards us, bent fingers over the far side, the thumb on the near side.  at, along: middle and line of the load on the gun; r: thickness; slide: how far the brass stands out of the hand; push: the thumb lies on the brass */
static void over(V at, V along, float r, int two_, float slide, float push, float len_) {
    memset(&rh, 0, sizeof rh); Hand *q = &rh; q->elbow = EL_R; V a = G(at.x, at.y, at.z), ax = norm(from(gm, along)), g = v(-1.35f - r, slide, two_ ? 5.6f : 3.6f), z = norm(sub(a, EL_R));
    for (int i = 0; i < 8; i++) { V back = mul(ax, -1), y = norm(sub(back, mul(z, dot(back, z)))); q->r = (M){ cross(y, z), y, z }; q->o = v(0, 0, 0); q->o = sub(a, hl(q, g)); z = norm(sub(hl(q, WRIST), q->elbow)); }
    if (two_) hset(q, 26, 52, 58, 26, 52, 58); else hset(q, 40, 58, 50, 40, 58, 50);
    V b = add(at, mul(norm(along), -len_)); V tip = hinv(q, G(b.x, b.y, b.z)); q->th[0] = v(-2.0f, 3.6f, -1.2f);
    if (push > 0) { q->th[2] = add(tip, v(0, .9f, -.2f)); q->th[1] = add(mixv(q->th[0], q->th[2], .5f), v(-.4f, 1.0f, -.4f)); }
    else { q->th[2] = v(-1.35f - 2 * r - .5f, slide > 2 ? 3.6f : 3.2f, two_ ? 3.4f : 3.2f); q->th[1] = v(-1.35f - 1.5f * r - .6f, 3.8f, .4f); }
    bend_r = bend_of(q);
}
/* how the blade must be turned for its flat to face the eye */
static V roty(V, float); static float flat_on(void) { V m = add(go, from(gm, v(0, 13, 0))), d = to(gm, mul(norm(m), -1)); float best = 0, bv = -1; for (float a = -90; a < 90; a += 1) { float k = fabsf(roty(d, a).x); if (k > bv) bv = k, best = a; } return best; }
/* the knife: the arm swings from the elbow and the fist and blade are one piece with it.   where the fist is, how far the forearm has rolled over, the bend */
static void arm_knife(V at, float roll, float lean) {
    memset(&rh, 0, sizeof rh); rh.elbow = EL_R; V z = norm(sub(at, EL_R)), up = norm(sub(v(0, 1, 0), mul(z, z.y))), right = cross(up, z), y = add(mul(up, cosf(roll * DEG)), mul(right, -sinf(roll * DEG))); V x = cross(y, z); rh.r = (M){ x, y, z }; rh.o = sub(at, from(rh.r, v(-1.7f, 0, 2.2f)));
    float c = cosf(lean * DEG), s = sinf(lean * DEG); gm = (M){ x, add(mul(y, c), mul(z, s)), add(mul(z, c), mul(y, -s)) }; go = at; bend_r = bend_of(&rh);
}
