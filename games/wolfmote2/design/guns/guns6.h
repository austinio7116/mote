/* The other six guns.  The same kit, each with a shape, materials and movement of its own. */
/* ---- 0: the knife.  A trench knife: a broad leaf blade, a brass bow over the fingers.  Local y runs up the blade. */
static float KT = 62;      /* how the blade is turned to the hand */
static void knife1(H *h, V l) { if (len(sub(l, v(0, 8, 0))) - 20 > h->d) return;
    { float rg = .10f * sinf(l.y * 4.2f); U(h, cyly(sub(l, v(0, -.6f, 0)), 1.12f + rg, 4.6f, .3f), WALNUT); U(h, ell(sub(l, v(0, -5.7f, .1f)), 1.5f, .9f, 1.6f), BRASS); U(h, cap(l, v(0, -6.2f, .1f), v(0, -7.5f, .2f), .8f, .35f), STEEL); }
    { float g = smin(cap(l, v(0, 4.4f, 1.0f), v(0, 3.4f, 4.6f), .55f, .62f), smin(cap(l, v(0, 3.4f, 4.6f), v(0, -4.0f, 4.7f), .62f, .62f), cap(l, v(0, -4.0f, 4.7f), v(0, -5.6f, 1.2f), .62f, .55f), .4f), .4f); for (int i = 0; i < 4; i++) g = smin(g, len(sub(l, v(0, 2.7f - i * 2.0f, 5.2f))) - .62f, .3f); U(h, g, BRASS); }
    V b = roty(sub(l, v(0, 4.9f, 0)), KT); U(h, box(b, .75f, .45f, 2.5f, .3f), BRASS); U(h, box(sub(b, v(0, .7f, 0)), .6f, .35f, 1.5f, .1f), STEEL);
    float y = cl(b.y, 0, 21), w = y < 13 ? 2.05f + .65f * ss(2, 12, y) : 2.7f * sqrtf(mx(1 - (y - 13) * (y - 13) / 66, 0)); V c = v(b.x, b.y - 10.6f, b.z); float th = .52f * (1 - fabsf(b.z) / (w + .3f)) + .05f; float d = mx(mx((fabsf(b.x) - th) * .9f, (fabsf(b.z) - w) * .8f), fabsf(c.y) - 10.4f);
    int full = fabsf(b.z) < .62f && b.y < 13 && b.y > 1.5f; U(h, d * .8f, full ? BLUED : fabsf(b.z) > w - .55f ? SILVER : STEEL);
}
static void knife(H *h, V p) { const float k = .86f; H t = { h->d / k, h->m }; knife1(&t, sub(mul(to(gm, sub(p, go)), 1 / k), v(0, 1.5f, 0))); h->d = t.d * k; h->m = t.m; }
#define CH_A v(-8.6f, -5.6f, 6.6f)
#define CH_B v(-7.6f, 5.0f, 7.6f)
#define SG_A v(-7.6f, -8.2f, 18.0f)
#define SG_B v(-.9f, -.2f, 18.6f)
#define FL_A v(-9.2f, -6.8f, 18.4f)
#define FL_B v(-1.0f, .8f, 19.4f)
#define CN_A v(-9.6f, -6.6f, 9.0f)
#define CN_B v(-7.4f, 3.4f, 10.6f)
/* ---- 2: the machine gun.  A round pan of cartridges on top that turns with every shot, a barrel in a pierced jacket.   a: pan, degrees  b: bolt back 0..1  d: empty case flying  c: trigger */
static void smg(H *h, V p) {
    V l = to(gm, sub(p, go)); if (len(sub(l, v(0, 0, 8))) - 24 > h->d) return;
    U(h, cylz(sub(l, v(0, .6f, -.8f)), 1.75f, 7.4f, .25f), BLUED); { V e = sub(l, v(0, .6f, -8.6f)); float a = atan2f(e.y, e.x); U(h, cylz(e, 1.95f + .08f * sinf(a * 14), .7f, .15f), STEEL); U(h, cylz(sub(e, v(0, 0, -.7f)), 1.1f, .25f, .1f), BRASS); }
    U(h, mx(box(sub(l, v(1.6f, .9f, .2f)), .5f, .28f, 3.4f, .05f), -9), BLACK); { float z = 2.6f - q.b * 4.2f; U(h, cap(l, v(1.5f, .9f, z), v(3.3f, 1.3f, z), .34f, .38f), STEEL); U(h, len(sub(l, v(3.4f, 1.35f, z))) - .62f, SILVER); }
    { V m = roty(rotz(sub(l, v(-2.5f, 2.7f, .6f)), -50), q.a); float a = atan2f(m.x, m.z), r = sqrtf(m.x * m.x + m.z * m.z), k = fabsf(sinf(a * 5)); float d = cyly(m, 4.1f, .95f, .35f); if (r > 1.9f && r < 3.6f && k < .20f && m.y > .5f) d += .16f; U(h, d, k < .20f && r > 1.9f && r < 3.7f && m.y > .5f ? BLACK : BLUED); U(h, mx(cyly(sub(m, v(0, .1f, 0)), 4.22f, .32f, .1f), 3.7f - r), STEEL); U(h, cyly(sub(m, v(0, .95f, 0)), 1.35f, .35f, .15f), BRASS); U(h, box(sub(m, v(0, 1.35f, 0)), .95f, .28f, .28f, .1f), STEEL); }
    U(h, box(sub(rotz(l, -50), v(0, 1.9f, .6f)), 1.0f, .8f, 1.5f, .1f), STEEL);
    { V b = sub(l, v(0, .6f, 14)); float a = atan2f(b.y, b.x), z = (b.z + 6.0f) / 2.4f, i = floorf(z), f = z - i - .5f, n = 6.2832f / 6, o = a + ((int)i & 1 ? n * .5f : 0); o = o - n * floorf(o / n + .5f); float hole = len(v(o * 1.55f, f * 2.4f, 0)) - .56f; float j = cylz(b, 1.75f, 7.4f, .1f); if (fabsf(b.z) < 6.2f) j = mx(j, -mx(hole, -(sqrtf(b.x * b.x + b.y * b.y) - 1.1f))); U(h, j, BLUED); U(h, cylz(sub(b, v(0, 0, .6f)), .75f, 8.4f, .1f), COPPER); }
    U(h, mx(cylz(sub(l, v(0, .6f, 21.6f)), 1.95f, .8f, .2f), -cylz(sub(l, v(0, .6f, 22.4f)), .7f, 1, 0)), STEEL); U(h, box(sub(l, v(0, 2.9f, 21.4f)), .22f, .8f, .5f, .1f), BLACK); U(h, len(sub(l, v(0, 3.7f, 21.4f))) - .34f, BRASS); U(h, cylz(sub(l, v(0, .6f, 6.6f)), 2.05f, .55f, .15f), BRASS);
    { V g = rotx(sub(l, v(0, -4.2f, -4.0f)), 14); U(h, box(g, 1.35f, 4.2f, 1.8f, .8f), WALNUT); U(h, box(sub(g, v(0, -4.3f, 0)), 1.45f, .3f, 1.95f, .15f), BRASS); } U(h, mx(torx(sub(l, v(0, -2.0f, -.4f)), 1.7f, .3f), -5), BLUED);
    { U(h, cap(l, SG_A, SG_B, 1.35f, 1.25f), WALNUT); U(h, len(sub(l, SG_A)) - 1.5f, BRASS); U(h, cylz(sub(l, v(0, .6f, SG_B.z)), 2.05f, 1.5f, .3f), STEEL); }
    if (q.d > 0) { V r = roty(rotz(sub(l, v(1.8f + q.d * 6.4f, 2.0f + q.d * 4.6f, 1 - q.d * 3)), q.d * 230), 50); U(h, cylz(r, .5f, 1.15f, .08f), BRASS); }
}
/* ---- 3: the pump shotgun.  One long barrel over its magazine tube, a ribbed walnut slide that the left hand works.   a: slide back 0..1  c: shell flying out 0..1  b: breech open */
static void pump(H *h, V p) {
    V l = to(gm, sub(p, go));
    U(h, smin(cap(l, v(0, -1.4f, -8.5f), v(0, -5.4f, -19), 1.6f, 2.2f), box(sub(l, v(0, -.9f, -7.6f)), 1.7f, 1.7f, 1.8f, .9f), 1.0f), WALNUT);
    { V b = sub(l, v(0, -.1f, -1.2f)); float d = box(b, 1.95f, 2.5f, 6.4f, .7f); d = smax(d, (fabsf(b.x) + b.y - 3.5f) * .7071f, .3f); float port = box(sub(b, v(1.6f, .9f, 1.4f)), .9f, .95f, 2.4f, .2f); d = mx(d, -port); U(h, d, BLUED); U(h, box(sub(b, v(.75f - q.b * .3f, .9f, 1.4f - q.b * 1.5f)), .7f, .75f, 2.2f, .1f), q.b > .5f ? DARK : SILVER); U(h, box(sub(b, v(0, -.6f, -.4f)), 2.02f, .16f, 5.4f, .05f), BRASS); U(h, cylx(sub(b, v(0, -1.6f, -3.4f)), .42f, 2.12f, .1f), BRASS); U(h, cylx(sub(b, v(0, -1.6f, 3.0f)), .42f, 2.12f, .1f), BRASS); U(h, cyly(sub(b, v(0, 2.45f, -5.2f)), .55f, .25f, .1f), RED); }
    U(h, torx(sub(l, v(0, -3.4f, -4.6f)), 1.7f, .3f), BLUED);
    { V b = sub(l, v(0, 1.0f, 24)); float bore = cylz(b, 1.05f, 24, 0); U(h, mx(cylz(b, 1.55f, 20, .12f), -bore), TUBE); U(h, mx(cylz(sub(b, v(0, 0, 18.9f)), 1.78f, 1.2f, .15f), -bore), STEEL); U(h, box(sub(b, v(0, 1.75f, -.5f)), .40f, .18f, 19.0f, .05f), BLACK); for (int i = 0; i < 7; i++) U(h, box(sub(b, v(0, 1.5f, -17 + i * 5.6f)), .3f, .3f, .4f, .05f), BLACK); U(h, len(sub(b, v(0, 2.35f, 18.8f))) - .48f, BRASS); U(h, cylz(sub(b, v(0, 0, -19)), 1.95f, 1.0f, .2f), STEEL); }
    { V b = sub(l, v(0, -1.85f, 20)); U(h, cylz(b, 1.22f, 15.5f, .2f), BLUED); U(h, cylz(sub(b, v(0, 0, 15.6f)), 1.42f, .9f, .3f), BRASS); U(h, mx(box(sub(l, v(0, -.4f, 33.5f)), 1.7f, 2.9f, .7f, .5f), -9), STEEL); }
    { V b = sub(l, v(0, -1.7f, 17.5f - q.a * 7.0f)); float r = sqrtf(b.x * b.x + b.y * b.y), rib = fabsf(b.z / 1.5f - floorf(b.z / 1.5f + .5f)) * 1.5f; float d = cylz(b, 2.55f, 5.6f, .7f); if (rib < .30f && fabsf(b.z) < 4.8f) d += .28f; (void)r; d = mx(d, b.y - 2.1f); U(h, d, WALNUT); U(h, mx(cylz(sub(b, v(0, 0, 5.4f)), 2.3f, .5f, .15f), b.y - 2.1f), STEEL); U(h, mx(cylz(sub(b, v(0, 0, -5.4f)), 2.3f, .5f, .15f), b.y - 2.1f), STEEL); V r2 = v(fabsf(b.x) - 1.5f, b.y - .1f, b.z + 9); U(h, box(r2, .16f, .3f, 5, .05f), STEEL); }
    if (q.c > 0) { V a = sub(l, v(2.4f + q.c * 6.0f, 1.2f + q.c * 6.5f, .4f - q.c * 2)); a = rotz(roty(a, 40 + q.c * 90), q.c * 160); U(h, cylz(sub(a, v(0, 0, 1.0f)), 1.05f, 1.9f, .15f), RED); U(h, cylz(sub(a, v(0, 0, -1.3f)), 1.14f, .7f, .1f), BRASS); }
}
/* ---- 5: the chain gun.  Six turning barrels before a drum of a motor; the left hand on the carrying handle, a belt running in from the right.   a: barrels, degrees  b: belt 0..1  d: case flying */
static void chaing(H *h, V p) {
    V l = to(gm, sub(p, go)); if (len(sub(l, v(3, 0, 10))) - 34 > h->d) return;
    { V b = sub(l, v(0, 0, -2)); float a = atan2f(b.y, b.x), d = cylz(b, 4.0f, 6.4f, .7f); float s = fabsf(a / .5236f - floorf(a / .5236f + .5f)) * .5236f * 4.1f; if (s < .42f && b.z > -4.4f && b.z < 1.2f) d += .4f; U(h, d, s < .42f && b.z > -4.4f && b.z < 1.2f ? DARK : GREEN); U(h, cylz(sub(b, v(0, 0, 3.4f)), 4.35f, .7f, .15f), BRASS); U(h, cylz(sub(b, v(0, 0, -5.6f)), 4.35f, .6f, .2f), STEEL); U(h, cylz(sub(b, v(0, 0, -6.8f)), 2.3f, .7f, .3f), BLUED); V q6 = rotz(v(b.x, b.y, b.z), 30); float aa = atan2f(q6.y, q6.x), n = 1.0472f; aa -= n * floorf(aa / n + .5f); float rr = sqrtf(b.x * b.x + b.y * b.y); U(h, len(v(rr * cosf(aa) - 3.3f, rr * sinf(aa), b.z + 6.5f)) - .42f, BRASS); }
    V c = rotz(l, q.a); for (int i = 0; i < 6; i++) { V b = sub(rotz(c, i * 60), v(0, 2.5f, 17)); U(h, mx(cylz(b, .98f, 13.5f, .1f), -cylz(sub(b, v(0, 0, 14)), .62f, 5, 0)), TUBE); }
    U(h, cylz(sub(l, v(0, 0, 14)), .9f, 14, .1f), BLUED);
    for (int i = 0; i < 3; i++) { static const float Z[3] = { 6.4f, 16.5f, 27.6f }; V b = sub(c, v(0, 0, Z[i])); float a = atan2f(b.y, b.x); float d = cylz(b, 3.65f + .16f * cosf(a * 6), i == 2 ? .8f : .6f, .15f); for (int k = 0; k < 6; k++) d = mx(d, -cylz(sub(rotz(b, k * 60), v(0, 2.5f, 0)), i == 2 ? .66f : .9f, 3, 0)); U(h, d, i == 2 ? STEEL : BRASS); }
    /* the side handle: a walnut bar between two steel arms, bolted to the collar in front of the drum */
    { V A = CH_A, B = CH_B, d = norm(sub(B, A)); U(h, cap(l, A, B, 1.25f, 1.25f), WALNUT); for (int i = 0; i < 2; i++) { V e = i ? B : A, r = v(e.x * .36f, e.y * .62f, e.z); U(h, cap(l, e, r, .72f, .85f), STEEL); U(h, len(sub(l, add(e, mul(d, i ? .5f : -.5f)))) - 1.42f, BRASS); } }
    /* the feed: a brass mouth and the belt hanging in a curve */
    U(h, box(sub(l, v(4.6f, .4f, 1.0f)), 1.5f, 1.5f, 2.4f, .3f), STEEL);
    for (int i = -1; i < 8; i++) { float t = (i + q.b) * 1.32f; V o = v(5.4f + 3.6f * (1 - expf(-t * .28f)) + t * .16f, 1.0f - t * t * .13f, 1.0f); if (t < -.4f) continue; V b = sub(l, o); U(h, cylz(sub(b, v(0, 0, -.5f)), .56f, 1.7f, .1f), BRASS); U(h, cap(b, v(0, 0, 1.2f), v(0, 0, 2.3f), .48f, .14f), COPPER); U(h, box(sub(b, v(0, -.55f, -.3f)), .42f, .35f, .5f, .1f), BLACK); }
    { V g = rotx(sub(l, v(0, -6.2f, -6.0f)), 10); U(h, box(g, 1.4f, 4.0f, 1.8f, .8f), WALNUT); }
    if (q.d > 0) { V r = roty(rotz(sub(l, v(4.6f + q.d * 6, 3.0f + q.d * 6, -2 - q.d * 2)), q.d * 200), 40); U(h, cylz(r, .56f, 1.6f, .08f), BRASS); }
}
/* ---- 6: the flamer.  A red fuel bottle slung beside a long lance, a brass wheel and dial facing the player, a small pilot flame that never goes out.   a: flicker 0..2  b: burning  e: needle */
static void flamer(H *h, V p) {
    V l = to(gm, sub(p, go));
    { V b = sub(l, v(0, .8f, 0)); U(h, box(sub(b, v(0, -.3f, -3.2f)), 1.7f, 1.8f, 4.8f, .5f), BLUED); U(h, cylz(sub(b, v(0, 0, 14)), 1.0f, 13, .1f), STEEL); float a = atan2f(b.y, b.x), z = (b.z - 7) / 2.6f, i = floorf(z), f = z - i - .5f, n = 6.2832f / 5; a += ((int)i & 1) * n * .5f; a -= n * floorf(a / n + .5f); float d = mx(cylz(sub(b, v(0, 0, 14)), 1.95f, 7.6f, .1f), 1.6f - sqrtf(b.x * b.x + b.y * b.y)); d = mx(d, -(len(v(a * 1.9f, f * 2.6f, 0)) - .62f)); U(h, d, BLUED);
      for (int k = 0; k < 2; k++) U(h, torz(sub(b, v(0, 0, 6.6f + k * 14.9f)), 1.85f, .36f), STEEL); float r = sqrtf(b.x * b.x + b.y * b.y), t = cl((b.z - 24) / 5, 0, 1), R = 1.2f + 1.5f * t; U(h, smax(fabsf(r - R + .25f) - .28f, fabsf(b.z - 26.6f) - 2.8f, .1f), STEEL); U(h, torz(sub(b, v(0, 0, 29.3f)), 2.45f, .36f), BLACK); U(h, cylz(sub(b, v(0, 0, 25)), 1.3f, .5f, .1f), q.b > 0 ? FLAME : DARK); }
    /* the pilot */
    { V a = v(0, 4.2f, 27.6f); U(h, cap(l, v(1.0f, 2.0f, 4), v(.7f, 3.3f, 9), .32f, .32f), BRASS); U(h, cap(l, v(.7f, 3.3f, 9), v(0, 3.7f, 26.6f), .30f, .30f), BRASS); U(h, cylz(sub(l, v(0, 3.7f, 27)), .62f, .7f, .1f), BRASS); static const float FX[3] = { -.2f, .35f, 0 }, FH[3] = { 4.0f, 3.2f, 4.6f }; int i = (int)q.a % 3; U(h, cap(l, a, add(a, v(FX[i], FH[i], 1.0f)), .85f, .16f), FLAME); }
    /* the bottle, its straps, its valve wheel, the dial */
    { V b = sub(l, v(-4.2f, -3.4f, .2f)); float d = mx(cylz(b, 3.0f, 7.2f, 1.5f), -9); U(h, d, RED); U(h, cylz(sub(b, v(0, 0, 3.4f)), 3.14f, .55f, .1f), STEEL); U(h, cylz(sub(b, v(0, 0, -3.8f)), 3.14f, .55f, .1f), STEEL); U(h, cylz(sub(b, v(0, 0, -7.7f)), 1.0f, .9f, .2f), BRASS); V w = sub(b, v(0, 0, -9.0f)); U(h, torz(w, 1.75f, .36f), BRASS); for (int i = 0; i < 3; i++) U(h, cap(rotz(w, i * 60 + q.e * 20), v(-1.6f, 0, 0), v(1.6f, 0, 0), .24f, .24f), BRASS); U(h, len(w) - .55f, STEEL);
      for (int i = 0; i < 8; i++) { float t0 = i / 8.f, t1 = (i + 1) / 8.f; V A = v(-4.2f + t0 * 3.0f, -1.2f + t0 * 2.4f + sinf(t0 * 3.14f) * 1.8f, 6.6f + t0 * 4), B = v(-4.2f + t1 * 3.0f, -1.2f + t1 * 2.4f + sinf(t1 * 3.14f) * 1.8f, 6.6f + t1 * 4); U(h, cap(l, A, B, .52f, .52f), BLACK); } }
    { V a = sub(l, v(.1f, 2.6f, -6.4f)); a = rotx(a, 24); U(h, cylz(a, 1.75f, .6f, .15f), BRASS); U(h, cylz(sub(a, v(0, 0, -.4f)), 1.38f, .3f, .05f), DIAL); V n = rotz(sub(a, v(0, -.3f, -.75f)), 50 - q.e * 100); U(h, box(sub(n, v(0, .5f, 0)), .16f, .75f, .08f, .02f), RED); }
    { V g = rotx(sub(l, v(0, -4.6f, -4.6f)), 14); U(h, box(g, 1.3f, 4.2f, 1.8f, .8f), WALNUT); } U(h, torx(sub(l, v(0, -2.2f, -.9f)), 1.7f, .3f), BLUED);
    U(h, cap(l, FL_A, FL_B, 1.35f, 1.25f), WALNUT); U(h, len(sub(l, FL_A)) - 1.5f, BRASS); U(h, cylz(sub(l, v(0, .8f, FL_B.z)), 2.25f, 1.5f, .3f), STEEL);
}
/* ---- 7: the cannon.  A short ship's gun carried on the hip: a fat iron barrel that runs back in its cradle, a brass breech that swings open.   a: barrel back 0..1  b: breech open 0..1  c: old case out  d: new shell 1 in the hand .. 0 home */
static void bigshell(H *h, V a, int spent) { U(h, cylz(a, 2.0f, 2.6f, .15f), BRASS); U(h, cylz(sub(a, v(0, 0, -2.5f)), 2.25f, .35f, .1f), BRASS); U(h, cylz(sub(a, v(0, 0, -2.9f)), .75f, .15f, .05f), COPPER); if (!spent) { U(h, smax(ell(sub(a, v(0, 0, 2.4f)), 1.95f, 1.95f, 4.2f), -(a.z - 2.4f), .1f), RED); } else U(h, cylz(sub(a, v(0, 0, 2.5f)), 1.7f, .3f, .05f), DARK); }
static void cannon(H *h, V p) {
    V l = to(gm, sub(p, go));
    /* cradle, two recoil cylinders */
    U(h, box(sub(l, v(0, -3.9f, 5)), 2.6f, 1.0f, 10.5f, .5f), GREEN); { V a = v(fabsf(l.x) - 3.5f, l.y + 1.9f, l.z - 7); U(h, cylz(a, 1.1f, 7.5f, .3f), GREEN); U(h, cylz(sub(a, v(0, 0, 7.6f - 0)), .62f, 2.6f, .1f), SILVER); U(h, cylz(sub(a, v(0, 0, -7.4f)), 1.25f, .6f, .2f), BRASS); }
    { V a = v(fabsf(l.x) - 4.0f, l.y - .4f, l.z - 4); U(h, cylx(a, 1.5f, .7f, .2f), STEEL); U(h, cylx(sub(a, v(.5f, 0, 0)), .7f, .5f, .15f), BRASS); }
    /* the barrel */
    V b = sub(l, v(0, .7f, -q.a * 6.5f)); float bore = cylz(sub(b, v(0, 0, 14)), 2.35f, 16, 0); float R = 3.5f - .5f * cl((b.z - 4) / 16, 0, 1); U(h, mx(cylz(sub(b, v(0, 0, 9)), R, 14, .3f), -bore), TUBE); U(h, mx(smin(torz(sub(b, v(0, 0, 22.4f)), 3.0f, .95f), torz(sub(b, v(0, 0, 20.6f)), 2.95f, .4f), .3f), -bore), STEEL); for (int i = 0; i < 2; i++) U(h, mx(cylz(sub(b, v(0, 0, 3 + i * 9.5f)), R + .28f, .7f, .2f), -bore), BRASS);
    U(h, box(sub(b, v(0, 3.7f, 20.6f)), .24f, .9f, .4f, .1f), BLACK); U(h, len(sub(b, v(0, 4.6f, 20.6f))) - .42f, BRASS);
    /* breech ring and its door, hinged on the left */
    { V r = sub(b, v(0, 0, -6)); U(h, mx(box(r, 3.9f, 3.9f, 1.8f, 1.0f), -cylz(r, 2.35f, 4, 0)), CASE); if (q.b > .05f) U(h, cylz(sub(b, v(0, 0, -5.0f)), 2.4f, .4f, 0), DARK);
      V d = roty(sub(r, v(-3.9f, 0, -1.9f)), -q.b * 118); d = sub(d, v(3.9f, 0, -.7f)); U(h, cylz(d, 3.3f, .75f, .25f), BRASS); U(h, cylz(sub(d, v(0, 0, -.6f)), 2.2f, .5f, .2f), STEEL); U(h, cylz(sub(d, v(0, 0, -1.1f)), .8f, .6f, .2f), BRASS); V w = rotz(sub(d, v(0, 0, -1.4f)), -35 - q.b * 80); U(h, cap(w, v(0, 0, 0), v(3.6f, 0, -.2f), .42f, .5f), STEEL); U(h, len(sub(w, v(3.9f, 0, -.3f))) - .85f, WALNUT); U(h, cap(l, v(-4.2f, -1.6f, -7.6f - q.a * 6.5f), v(-4.2f, 3.0f, -7.6f - q.a * 6.5f), .6f, .6f), STEEL); }
    if (q.c > 0) { V a = sub(b, v(q.c * 2.5f, q.c * 2.4f, -9 - q.c * 5)); a = rotx(a, -q.c * 60); bigshell(h, a, 1); }
    if (q.d > 0) bigshell(h, sub(b, v(q.d * 1.6f, -q.d * .8f, -4 - q.d * 7.5f)), 0);
    /* the side handle on the cradle */
    { V A = CN_A, B = CN_B, d = norm(sub(B, A)); U(h, cap(l, A, B, 1.3f, 1.3f), WALNUT); for (int i = 0; i < 2; i++) { V e = i ? B : A, r = v(-3.4f, i ? -.8f : -3.4f, e.z); U(h, cap(l, e, r, .8f, .95f), GREEN); U(h, len(sub(l, add(e, mul(d, i ? .4f : -.4f)))) - 1.35f, BRASS); } }
    { V g = rotx(sub(l, v(3.0f, -6.6f, -2.4f)), 14); U(h, box(g, 1.3f, 4.0f, 1.8f, .8f), WALNUT); }
}
