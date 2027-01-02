/* What lies about, what you build with.   things WHAT SIZE > float rgba; alpha 2 where it shines by itself
 * 0-4 the guns in your hands   10-14 the same, lying on a card   15-31 the other cards   40 small medicine, 41 large, 42 a card in its case: 1.5 m wide and high, the ground an eighth from the bottom */
#define PARTS
#define THINGS
#include "ring.c"
/* STY: no soft corners, tubes with flat sides, everything thinner and chipped */
static float rn_(float r) { return STY ? r * .12f : r; } static float torz_(V p, float R, float r) { if (!STY) return torz(p, R, r); const float a = fabsf(sqrtf(p.x * p.x + p.y * p.y) - R), b = fabsf(p.z); return mx(mx(a, b), (a + b) * .72f) - r * .86f; }
static float cap_(V p, V a, V b, float ra, float rb) { if (!STY) return cap(p, a, b, ra, rb); V q = sub(p, a), d = sub(b, a); const float L_ = len(d); d = mul(d, 1 / L_); V s = norm(fabsf(d.z) < .8f ? cross(d, v(0, 0, 1)) : cross(d, v(0, 1, 0))), u = cross(d, s); const float h = dot(q, d), x = fabsf(dot(q, s)), y = fabsf(dot(q, u)), k = cl(h / L_, 0, 1); return mx(mx(mx(x, y), (x + y) * .74f) - (ra + (rb - ra) * k) * .88f, mx(-h - ra * .5f, h - L_ - rb * .5f)) * .9f; }
#define box(p, x, y, z, r) box(p, x, y, z, rn_(r))
#define cylz(p, r, h, e) cylz(p, r, h, rn_(e))
#define cylx(p, r, h, e) cylx(p, r, h, rn_(e))
#define cyly(p, r, h, e) cyly(p, r, h, rn_(e))
#define torz torz_
#define torx(p, R, r) torz_(v((p).z, (p).y, (p).x), R, r)
#define cap cap_
#define C(p, ax, ay, az, bx, by, bz, r, q) cap_(p, v(ax, ay, az), v(bx, by, bz), r, q)
static int T_, X_; static H gun2(V p);      /* X_: one of the second lot of crystals, drawn as 31 is */
static float tooth(V l, float a, float R, float z, float n, float r) { V q = rotz(l, a); return cap(q, v(0, R, z), v(0, R - n, z + n * .5f), r, r * .12f); }
static H thing(V p) { H h = { 1e9f, 0 }; V l = mul(to(gm, sub(p, go)), 100); const float R = sqrtf(l.x * l.x + l.y * l.y), A = atan2f(l.y, l.x) / DEG;
    switch (X_ ? X_ : T_) {
#include "stones2.inc"
    case 15: /* ember: fire in a cage */
        U(&h, cyly(sub(l, v(0, 7.6f, 0)), 5.2f, 1.5f, .5f), GUNB); U(&h, cyly(sub(l, v(0, -7.6f, 0)), 5.2f, 1.5f, .5f), GUNB); U(&h, cyly(sub(l, v(0, 9.6f, 0)), 2.2f, .9f, .3f), GUNC); for (int i = 0; i < 6; i++) { V q = roty(l, i * 60 + 10); U(&h, cap(q, v(0, -7, 4.7f), v(0, 7, 4.7f), .62f, .62f), GUNA); }
        { float f = E(l, 0, -2.6f, 0, 3.4f, 4.0f, 3.4f); f = smin(f, C(l, .2f, -1, 0, -1.2f + .7f * sinf(l.y), 5.6f, .3f, 2.3f, .3f), 1.5f); f = smin(f, C(l, 1.6f, -2, .6f, 2.2f, 3.0f, 1, 1.3f, .2f), 1); U(&h, f * .7f, HEAT); } break;
    case 16: /* cold: ice has broken its flask */
        U(&h, mx(cyly(sub(l, v(0, -5.4f, 0)), 5.0f, 3.2f, .6f), -99), GUNA); U(&h, mx(fabsf(l.y + 5.4f) - .6f, sqrtf(l.x * l.x + l.z * l.z) - 5.5f), GUNC); U(&h, cyly(sub(l, v(0, -8.8f, 0)), 5.6f, .8f, .3f), GUNB);
        for (int i = 0; i < 7; i++) { float a = i * 51.f, tl = i ? 26 + 10 * (i & 1) : 4, hi = i ? 7.6f - (i & 1) * 2.4f + (i % 3) : 13; V q = rotx(roty(sub(l, v(0, -3, 0)), a), tl); float r = i ? 1.25f : 2.0f; float w = mx(fabsf(q.x), mx(fabsf(q.x * .5f + q.z * .866f), fabsf(q.x * .5f - q.z * .866f))); U(&h, mx(mx(w - r, (w + (q.y - hi) * .45f) * .9f), -q.y) * .9f, TANK); } break;
    case 17: /* shock: a wound coil between two heads, and what jumps between them */
        for (int s = -1; s <= 1; s += 2) { U(&h, len(sub(l, v(s * 6.4f, 5.4f, 0))) - 2.5f, GUNB); U(&h, cap(l, v(s * 6.4f, 4, 0), v(s * 3.6f, -4, 0), .95f, 1.3f), GUNA); } U(&h, box(sub(l, v(0, -8.2f, 0)), 6.8f, 1.4f, 4, .5f), GUNA); for (int i = 0; i < 5; i++) { V q = sub(l, v(-4 + i * 2.f, -4.6f, 0)); U(&h, torx(q, 2.7f, .85f), GUNC); } U(&h, cylx(sub(l, v(0, -4.6f, 0)), 1.9f, 5.6f, .3f), GUNB);
        { float pr = -4.2f, py = 5.6f; for (int i = 1; i <= 7; i++) { float x = -4.2f + i * 1.2f, y = i == 7 ? 5.6f : 5.6f + (h1(i, 2, 8) - .5f) * 5.5f; U(&h, cap(l, v(pr, py, 0), v(x, y, 0), .42f, .42f), HEAT); if (i == 3) U(&h, cap(l, v(x, y, 0), v(x + 1.4f, 9.6f, 0), .32f, .1f), HEAT); if (i == 5) U(&h, cap(l, v(x, y, 0), v(x - .6f, .2f, 0), .32f, .1f), HEAT); pr = x; py = y; } } break;
    case 18: /* rot: something grows in the jar, and out of it */
        { float j = cyly(sub(l, v(0, -2.8f, 0)), 4.9f, 5.4f, 1.1f); float cut = -B(l, 2.4f, 1.0f, 4, 2.0f, 2.6f, 3, .5f); U(&h, cyly(sub(l, v(0, -8.4f, 0)), 5.5f, 1.1f, .3f), GUNB); U(&h, mx(mx(cyly(sub(l, v(0, 1.9f, 0)), 5.4f, 1.1f, .3f), cut), -99), GUNC); for (int i = 0; i < 4; i++) { V q = roty(l, 45 + i * 90); U(&h, cap(q, v(0, -8, 5.1f), v(0, 1.6f, 5.1f), .5f, .5f), GUNB); } U(&h, j, TANK);
          float f = 1e9f; static const float Q[6][4] = { { 0, 4.6f, 0, 3.5f }, { 3.2f, 6.0f, 1, 2.4f }, { -2.9f, 6.6f, 1.2f, 2.5f }, { .6f, 8.6f, 0, 2.1f }, { 4.6f, 2.4f, 3, 1.8f }, { 5.4f, -.8f, 2.8f, 1.2f } }; for (int i = 0; i < 6; i++) f = smin(f, len(sub(l, v(Q[i][0], Q[i][1], Q[i][2]))) - Q[i][3], 1.0f); f += .25f * sinf(l.x * 2.3f) * sinf(l.y * 2.1f) * sinf(l.z * 2.2f); U(&h, f * .8f, FLESH); for (int i = 0; i < 4; i++) U(&h, len(sub(l, v(Q[i][0] - .3f, Q[i][1] + .2f, Q[i][2] - Q[i][3] * .82f))) - .75f, CORE); } break;
    case 19: /* leech: a mouth on a hose */
        U(&h, mx(smax(cylz(l, 7.4f, 2.6f, 1.6f), -cylz(sub(l, v(0, 0, -2)), 5.4f, 3.0f, .8f), .5f), -99), FLESH); U(&h, mx(R - 5.6f, fabsf(l.z - 1.9f) - .5f), DARKM); for (int i = 0; i < 12; i++) U(&h, tooth(l, i * 30.f, 6.2f, -2.4f, 2.5f, .75f), BONE); for (int i = 0; i < 8; i++) U(&h, tooth(l, i * 45.f + 20, 4.6f, .2f, 2.2f, .6f), BONE); U(&h, torz(sub(l, v(0, 0, 1.6f)), 7.6f, .95f), GUNB); for (int i = 0; i < 6; i++) { V q = rotz(l, i * 60 + 15); U(&h, B(q, 0, 7.7f, 1.0f, .9f, .9f, 1.7f, .2f), GUNC); } U(&h, len(sub(l, v(0, 0, 1.4f))) - 1.7f, CORE); break;
    case 20: /* twin: two barrels from one chamber */
        for (int s = -1; s <= 1; s += 2) { V q = rotz(sub(l, v(s * 3.9f, 0, 0)), 0); float r = sqrtf(q.x * q.x + q.y * q.y); U(&h, mx(cylz(sub(q, v(0, 0, -2)), 3.1f, 8.6f, .4f), 2.0f - r), GUNB); U(&h, mx(cylz(sub(q, v(0, 0, -9.4f)), 3.8f, 1.5f, .5f), 2.0f - r), GUNA); U(&h, cylz(sub(q, v(0, 0, 0)), 2.0f, 5, .2f), DARKM); for (int i = 0; i < 2; i++) U(&h, mx(cylz(sub(q, v(0, 0, -4 + i * 4.2f)), 3.6f, .7f, .2f), 2 - r), GUNC); } U(&h, box(sub(l, v(0, 0, 8)), 7.6f, 4.4f, 3, 1), GUNA); U(&h, box(sub(l, v(0, 0, -1)), 1.5f, 1.6f, 6, .3f), GUNA); break;
    case 21: /* ricochet: a spring under a plate that has been hit */
        { float y = l.y + 1.2f, t = y / 2.5f, a = atan2f(l.z, l.x) / 6.2832f, k = rep(t - a, 1) * 2.5f, r = sqrtf(l.x * l.x + l.z * l.z) - 3.9f; U(&h, mx(sqrtf(k * k + r * r) - .82f, fabsf(y) - 6.2f) * .75f, GUNC); } U(&h, cyly(sub(l, v(0, -8.4f, 0)), 6.0f, 1.2f, .4f), GUNA); { float pl = cyly(sub(l, v(0, 6.6f, 0)), 7.4f, 1.3f, .4f); pl = smax(pl, -(len(sub(l, v(-2.2f, 9.0f, -2.6f))) - 2.2f), .5f); pl = smax(pl, -(len(sub(l, v(3.2f, 8.9f, -1))) - 1.7f), .5f); U(&h, pl, GUNB); } U(&h, cap(l, v(-2.2f, 7.5f, -2.6f), v(-7.0f, 11.5f, -4), .5f, .05f), HEAT); U(&h, cap(l, v(-2.2f, 7.5f, -2.6f), v(-1.2f, 12, -4), .5f, .05f), HEAT); U(&h, cap(l, v(-2.2f, 7.5f, -2.6f), v(2.8f, 11.6f, -3), .45f, .05f), HEAT); break;
    case 22: /* pierce: a drill */
        { float z = l.z + 2, r = 4.6f * cl((z + 10) / 13, 0, 1), tw = cosf(A * DEG * 2 - z * .9f); U(&h, mx(mx(R - r - .55f * tw * (r > .8f ? 1 : r), z - 4), -z - 10.5f) * .55f, GUNB); U(&h, cylz(sub(l, v(0, 0, 3.6f)), 5.3f, 1.5f, .4f), GUNC); U(&h, cylz(sub(l, v(0, 0, 7)), 4.2f, 2.5f, .6f), GUNA); U(&h, cylz(sub(l, v(0, 0, 10)), 2.0f, 2.2f, .3f), GUNB); } break;
    case 23: /* seeker: an eye that is held open */
        U(&h, len(l) - 5.3f, BONE); U(&h, len(sub(l, v(0, 0, -2.9f))) - 3.0f, CORE); U(&h, len(sub(l, v(0, 0, -4.9f))) - 1.45f, DARKM); for (int i = 0; i < 4; i++) { V q = rotz(l, i * 90 + 45); U(&h, smin(cap(q, v(0, 7.7f, 3), v(0, 6.9f, -2.4f), .95f, .8f), cap(q, v(0, 6.9f, -2.4f), v(0, 4.1f, -4.3f), .8f, .25f), .4f), GUNB); U(&h, B(q, 0, 7.6f, 3.4f, 1.5f, 1.2f, 1.6f, .3f), GUNA); } U(&h, torz(sub(l, v(0, 0, 3.6f)), 7.0f, 1.0f), GUNC); for (int i = 0; i < 3; i++) U(&h, cap(l, v(i * 1.5f - 1.5f, -1 + i, 4.5f), v(i * 3.f - 3, -9 + i * .6f, 7), .6f, .5f), FLESH); break;
    case 24: /* heavy: a hammer block on its piston */
        U(&h, smax(box(sub(l, v(0, 4.4f, 0)), 7.6f, 4.5f, 5.4f, .7f), (fabsf(l.x) + fabsf(l.y - 4.4f) - 10.4f) * .7071f, .3f), GUNA); for (int s = -1; s <= 1; s += 2) U(&h, box(sub(l, v(s * 5.2f, 4.4f, 0)), .9f, 4.75f, 5.65f, .2f), GUNC); U(&h, cyly(sub(l, v(0, -3.2f, 0)), 2.5f, 4, .2f), GUNB); U(&h, cyly(sub(l, v(0, -6.6f, 0)), 4.6f, 2.3f, .5f), GUNA); U(&h, cyly(sub(l, v(0, -4.2f, 0)), 5.2f, .7f, .2f), GUNC); U(&h, cyly(sub(l, v(0, -9.2f, 0)), 6.6f, .9f, .3f), GUNB); break;
    case 25: /* split: a shell that wants to come apart */
        { float y = l.y; U(&h, E(l, 0, 0, 0, 3.9f, 6.6f, 3.9f), HEAT); for (int j = 0; j < 5; j++) { float yy = -5.2f + j * 2.7f, rr = 4.3f * sqrtf(mx(1 - (yy / 8.2f) * (yy / 8.2f), .05f)); V q = roty(sub(l, v(0, yy, 0)), (j & 1) * 30); float a = atan2f(q.z, q.x) / DEG, k = rep(a, 60); V w = roty(q, k - a + 90 > 360 ? 0 : 0); float an = (a - k) * DEG; w = v(q.x * cosf(an) + q.z * sinf(an), q.y, -q.x * sinf(an) + q.z * cosf(an)); U(&h, box(rotz(sub(w, v(rr + .5f, 0, 0)), 14), .75f, 1.45f, 1.75f, .45f) * .8f, j & 1 ? GUNB : GUNC); } U(&h, cyly(sub(l, v(0, -8.8f, 0)), 3.3f, 1.3f, .4f), GUNA); U(&h, cap(l, v(0, 6.6f, 0), v(0, 10.6f, 0), 1.5f, .15f), GUNA); (void)y; } break;
    case 26: /* rush: a turbine */
        for (int i = 0; i < 9; i++) { V q = rotz(l, i * 40.f); V w = roty(sub(q, v(0, 4.2f, 0)), 38); U(&h, box(w, 1.55f, 2.9f, .28f, .15f) * .8f, GUNB); } U(&h, mx(E(l, 0, 0, -.4f, 2.2f, 2.2f, 3.4f), l.z - 2), GUNC); U(&h, mx(cylz(l, 8.9f, 2.6f, .6f), 7.5f - R), GUNA); U(&h, cylz(sub(l, v(0, 0, 3.4f)), 7.4f, .5f, .1f), HEAT); for (int i = 0; i < 4; i++) { V q = rotz(l, i * 90 + 20); U(&h, B(q, 0, 9.0f, 0, 1.3f, .9f, 2.1f, .25f), GUNC); } break;
    case 27: /* plate: armour, worn */
        { float pl = mx(E(l, 0, 0, 9, 12, 13.5f, 12.5f), -E(l, 0, 0, 11, 11.5f, 13, 12.3f)); pl = mx(pl, mx(fabsf(l.x) - 7.2f + .28f * mx(-l.y, 0), fabsf(l.y) - 8.6f)); pl = smax(pl, -(len(v(l.x, l.y - 10.4f, 0)) - 3.6f), .4f); pl = mx(pl, .35f - fabsf(l.x)); pl = mx(pl, .3f - fabsf(l.y + 2.4f)); U(&h, pl, GUNA); } for (int s = -1; s <= 1; s += 2) { U(&h, cap(l, v(s * 6.2f, 7.4f, -.4f), v(s * 5.6f, 11, 1.5f), 1.0f, .8f), GUNC); for (int i = 0; i < 2; i++) U(&h, len(sub(l, v(s * 5.2f, 5.2f - i * 9, -2.2f + i * .2f))) - .85f, GUNB); } U(&h, E(l, 2.6f, 2.6f, -3.1f, 1.4f, 1.0f, 1), DARKM); break;
    case 28: /* pump: a second heart */
        { float f = smin(E(l, -1.7f, 1.8f, 0, 4.6f, 4.8f, 4), smin(E(l, 2.6f, 1.2f, 0, 4.2f, 4.6f, 3.8f), E(l, .8f, -4, 0, 3.4f, 4.6f, 3.2f), 2.4f), 1.6f); f += .2f * sinf(l.x * 1.7f + l.y) * sinf(l.y * 1.6f); U(&h, f * .85f, FLESH); U(&h, mx(f - .55f, fabsf(l.x * .5f + l.y * .8f + .6f) - .9f), GUNB); U(&h, mx(f - .5f, fabsf(l.x * .8f - l.y * .5f - 1.5f) - .6f), GUNC); } U(&h, smin(cap(l, v(-1.5f, 5.5f, 0), v(-2.6f, 9.5f, 0), 1.6f, 1.5f), cap(l, v(-2.6f, 9.5f, 0), v(-6.5f, 10, 1), 1.5f, 1.4f), .5f), FLESH); U(&h, cap(l, v(2.4f, 5, 0), v(3.4f, 10.4f, 0), 1.5f, 1.5f), GUNB); U(&h, cyly(sub(l, v(3.4f, 9.8f, 0)), 2.1f, .6f, .2f), GUNC); U(&h, len(sub(l, v(1.6f, .4f, -3.6f))) - 1.6f, CORE); U(&h, torz(sub(l, v(1.6f, .4f, -4.0f)), 1.8f, .5f), GUNB); break;
    case 29: /* legs: a boot with a piston */
        U(&h, smax(box(sub(l, v(-1.4f, -7.4f, 0)), 7.4f, 2.2f, 3.8f, 1.0f), (-l.x + l.y * 1.0f - 3.0f) * .7071f, .6f), GUNA); U(&h, box(sub(l, v(-1.4f, -9.4f, 0)), 8.0f, .7f, 4.2f, .2f), DARKM); U(&h, cap(l, v(2.8f, -6, 0), v(3.4f, 4.5f, 0), 3.0f, 3.5f), GUNA); for (int i = 0; i < 3; i++) U(&h, torz(rotx(sub(l, v(3.1f, -3 + i * 3.2f, 0)), 90), 3.3f + i * .15f, .5f), GUNC); U(&h, cyly(sub(l, v(3.5f, 7.6f, 0)), 4.2f, 1.2f, .4f), GUNB); U(&h, cap(l, v(8.0f, -5, -1), v(8.0f, 2, -1), 1.3f, 1.3f), GUNB); U(&h, cap(l, v(8.0f, 2, -1), v(7.6f, 7.5f, -1), .7f, .7f), GUNC); U(&h, cap(l, v(8, -5.4f, -1), v(5, -7.5f, -1), .9f, .9f), GUNB); U(&h, B(l, -5.6f, -6.6f, -3.6f, 1.6f, .5f, .5f, .1f), HEAT); break;
    case 30: /* marrow: a bone that has been tapped */
        { V q = rotz(l, -38); U(&h, smin(cap(q, v(0, -6.4f, 0), v(0, 6.4f, 0), 1.9f, 1.9f), smin(smin(len(sub(q, v(-1.9f, 8.2f, 0))) - 2.5f, len(sub(q, v(1.9f, 8.0f, 0))) - 2.4f, .6f), smin(len(sub(q, v(-1.8f, -8.0f, 0))) - 2.4f, len(sub(q, v(1.9f, -8.2f, 0))) - 2.5f, .6f), .6f), 1.2f), BONE); U(&h, cyly(sub(q, v(0, 0, 0)), 2.9f, 2.6f, .4f), GUNB); U(&h, cyly(sub(q, v(0, 3.4f, 0)), 3.2f, .6f, .2f), GUNC); U(&h, cyly(sub(q, v(0, -3.4f, 0)), 3.2f, .6f, .2f), GUNC); U(&h, cap(q, v(2.4f, 0, -1), v(6.0f, 1.0f, -1.5f), 1.1f, 1.0f), GUNB); U(&h, cap(q, v(6, 1, -1.5f), v(7.8f, -3.6f, -1.5f), .9f, .8f), WIRE); U(&h, E(q, 7.9f, -6.2f, -1.5f, 1.3f, 1.9f, 1.3f), CORE); } break;
    case 31: /* mist: a mask that breathes red */
        { float m = mx(E(l, 0, 1, 2, 7.0f, 8.8f, 7.4f), l.z - 2.5f); for (int s = -1; s <= 1; s += 2) m = smax(m, -(ell(rotz(sub(l, v(s * 2.9f, 2.0f, -5)), s * -18), 2.1f, 1.2f, 3)), .4f); U(&h, m * .9f, GUNA); U(&h, B(l, 0, 2, -2.6f, 5.4f, 2.4f, .6f, .2f), EYE); U(&h, mx(B(l, 0, 6.4f, -4.4f, .7f, 3.6f, 2.4f, .3f), -99), GUNB); for (int s = -1; s <= 1; s += 2) { V q = roty(rotx(sub(l, v(s * 3.9f, -5.2f, -4.2f)), 18), s * 28); U(&h, cylz(q, 2.5f, 2.2f, .4f), GUNB); U(&h, mx(cylz(sub(q, v(0, 0, -2.2f)), 2.0f, .35f, .1f), fabsf(rep(q.y, 1.1f)) - .28f), GUNC); } U(&h, E(l, 0, -5.4f, -4.4f, 1.8f, 2.4f, 2), GUNA); } break;
    case 40: case 41: /* medicine: a field case; the large one is a canister */
        l = mul(sub(l, v(0, T_ == 40 ? 11 : 23, 0)), T_ == 40 ? 1.f : .62f); if (T_ == 40) { U(&h, box(l, 15, 10, 8, 1.6f), ARMOUR); U(&h, box(l, 15.5f, 1.2f, 8.5f, .4f), IRON); U(&h, B(l, 0, 3, -8.1f, 2.2f, 5.6f, .8f, .2f), EYE); U(&h, B(l, 0, 3, -8.1f, 5.6f, 2.2f, .8f, .2f), EYE); U(&h, mx(torz(sub(l, v(0, 10, 0)), 4, 1.1f), 10 - l.y), IRON); } else { U(&h, cyly(l, 8.6f, 9, .6f), TANK); for (int s = -1; s <= 1; s += 2) { U(&h, cyly(sub(l, v(0, s * 10.5f, 0)), 10, 3, 1), ARMOUR); } U(&h, cyly(sub(l, v(0, 14.6f, 0)), 4, 1.5f, .5f), IRON); for (int i = 0; i < 4; i++) { V q = roty(l, i * 90 + 45); U(&h, cap(q, v(0, -9, 9.2f), v(0, 9, 9.2f), 1.3f, 1.3f), IRON); } } h.d /= T_ == 40 ? 1.f : .62f; break;
    case 42: case 43: case 44: case 45: { V q = roty(sub(l, v(0, 52, 0)), (T_ - 42) * 15.f); float w = -1e9f; for (int i = 0; i < 6; i++) { V e = roty(q, i * 60.f); w = mx(w, mx(e.z - 8.5f, mx((e.z * .80f + fabsf(e.y + 0) * .46f) - 13.0f, -99))); } w = mx(w, fabsf(q.y) - 22); U(&h, w * .9f, TANK); } break;
    /* energy: a flat pack with lit bars */
    case 48: l = mul(sub(l, v(0, 14.4f, 0)), .625f); U(&h, B(l, 0, 0, 0, 12, 8.5f, 5, 1.4f), ARMOUR); U(&h, B(l, 0, 9, 0, 5, 1.2f, 2.4f, .5f), IRON); for (int i = -1; i < 2; i++) U(&h, B(l, i * 6.2f, 0, -4.6f, 2.1f, 5.6f, .9f, .4f), CORE); U(&h, B(l, 0, -7.4f, 0, 12.5f, 1.2f, 5.5f, .5f), IRON); h.d *= 1.6f; break;
    case 49: l = rotz(rotx(roty(sub(l, v(0, 75, 0)), -38), -24), 12); U(&h, box(l, 58, 35, 40, 4), ARMOUR); for (int i = -1; i <= 1; i++) U(&h, box(sub(l, v(i * 37, 0, 0)), 4.5f, 37.5f, 42.5f, 1.5f), IRON); for (int i = -1; i <= 1; i += 2) U(&h, box(sub(l, v(0, i * 31, 0)), 60, 4, 42, 1.5f), IRON); U(&h, box(sub(l, v(18, 0, -40)), 11, 12, 2.5f, 1), EYE); break;      /* cargo, thrown */
    default: return gun2(l); }
    if (STY && T_ < 40 && !glow(h.m)) { const float a = ns(l.x * .42f + 9, l.y * .42f, l.z * .42f), b = ns(l.x * 1.1f, l.y * 1.1f + 5, l.z * 1.1f); (void)b; h.d = (h.d + .12f + .8f * ss(.80f, .90f, a)) * .8f; }
    h.d *= .01f; return h; }
static H gun2(V l) { H h = { 1e9f, 0 }; const int g = T_ % 10; if (T_ < 3) return gun(add(go, from(gm, mul(l, .01f)))); if (T_ >= 10 && g < 3) { l.z += 14; V p = add(go, from(gm, mul(l, .01f))); return gun(p); } if (T_ >= 10) l.z += 13;
    if (g == 3) {      /* the breaker: four short bores, a drum of shells, a slide that is dragged back */
        V u = v(fabsf(l.x), l.y, l.z); for (int j = 0; j < 2; j++) { V q = sub(u, v(1.9f, j ? 1.9f : -1.9f, 16)); float r = sqrtf(q.x * q.x + q.y * q.y); U(&h, mx(cylz(q, 1.75f, 11, .2f), -cylz(sub(q, v(0, 0, 8)), 1.15f, 6, 0)), GUNB); (void)r; } U(&h, mx(box(sub(l, v(0, 0, 26.2f)), 4.5f, 4.5f, 1.5f, .7f), -mx(mn(len(v(u.x - 1.9f, l.y - 1.9f, 0)), len(v(u.x - 1.9f, l.y + 1.9f, 0))) - 1.4f, -99)), GUNC); U(&h, box(sub(l, v(0, 0, 13)), 4.6f, 4.5f, 3.4f, .8f), GUNA); for (int i = 0; i < 4; i++) U(&h, box(sub(l, v(0, 0, 10.4f + i * 1.75f)), 4.95f, 4.85f, .38f, .2f), DARKM);
        float b = box(sub(l, v(0, -.2f, -1)), 4.4f, 4.2f, 8.5f, .6f); b = smax(b, (fabsf(l.x) + l.y - 6.9f) * .7071f, .3f); U(&h, b, GUNA); U(&h, box(sub(l, v(0, 4.1f, 0)), 1.0f, .5f, 8, .2f), GUNB); for (int i = 0; i < 5; i++) { V q = sub(l, v(-3.9f, 2.6f, -5.5f + i * 2.9f)); q = rotz(q, 40); U(&h, cylx(q, 1.15f, 1.5f, .25f), GUNC); U(&h, cylx(sub(q, v(-1.3f, 0, 0)), 1.25f, .35f, .1f), HEAT); } U(&h, cap(l, v(4.4f, 2.0f, -6), v(5.0f, 1.0f, 9), .8f, .7f), WIRE); U(&h, box(sub(l, v(0, -6, -5)), 1.7f, 4, 2.4f, .8f), GRIP);
    } else {      /* the arc lamp: rings of copper round a tube of light, prongs at the end */
        U(&h, box(sub(l, v(0, -.4f, -1)), 3.9f, 3.5f, 7.5f, 1.1f), GUNA); U(&h, cylz(sub(l, v(0, .2f, 13)), 1.9f, 8.5f, .3f), TANK); for (int i = 0; i < 6; i++) U(&h, torz(sub(l, v(0, .2f, 7.5f + i * 2.3f)), 2.9f - i * .08f, .72f), GUNC); U(&h, cylz(sub(l, v(0, .2f, 22)), 3.1f, 1.1f, .4f), GUNA);
        for (int i = 0; i < 3; i++) { V q = rotz(sub(l, v(0, .2f, 0)), i * 120.f); U(&h, smin(cap(q, v(0, 2.5f, 22), v(0, 4.4f, 27), .75f, .65f), cap(q, v(0, 4.4f, 27), v(0, 1.6f, 32.5f), .65f, .2f), .4f), GUNB); } U(&h, len(sub(l, v(0, .2f, 29))) - 1.25f, HEAT); for (int i = 0; i < 3; i++) { V q = rotz(sub(l, v(0, .2f, 0)), i * 120.f); float a = h1(i, 1, 1) - .5f; U(&h, cap(q, v(0, 1, 29), v(a * 2.4f, 2.0f, 29.8f), .3f, .22f), HEAT); U(&h, cap(q, v(a * 2.4f, 2.0f, 29.8f), v(0, 3.4f, 29), .22f, .15f), HEAT); }
        for (int s = -1; s <= 1; s += 2) { U(&h, cap(l, v(s * 2.8f, 3.0f, -6), v(s * 4.6f, 2.6f, 3), .65f, .65f), WIRE); U(&h, cap(l, v(s * 4.6f, 2.6f, 3), v(s * 2.6f, 1.6f, 8), .65f, .6f), WIRE); } { V t = sub(l, v(0, 3.6f, -3)); U(&h, cylz(t, 1.9f, 3.6f, .5f), TANK); U(&h, cylz(sub(t, v(0, 0, 3.6f)), 2.2f, .7f, .2f), GUNC); U(&h, cylz(sub(t, v(0, 0, -3.6f)), 2.2f, .7f, .2f), GUNC); } U(&h, box(sub(l, v(0, -6, -4)), 1.6f, 4, 2.3f, .8f), GRIP); }
    h.d *= .01f; return h; }
static void ink(int m, float r, float g, float b) { PAINT[L][m][0] = r; PAINT[L][m][1] = g; PAINT[L][m][2] = b; }
int main(int c, char **a) { T_ = atoi(a[1]); if (T_ >= 60) X_ = T_, T_ = 31; const int S = atoi(a[2]), g = T_ % 10, hand = T_ < 10, card = T_ >= 10 && T_ < 40; L = T_ < 20 && g < 3 && T_ < 15 ? g : 1; setup(); PASS = 2; fogk = 0; if (hand) for (int i = 0; i < nlt; i++) LT[i].p = sub(LT[i].p, EYE0);
    if (T_ < 15 && g == 3) { ink(GUNA, .17f, .13f, .17f); ink(GUNB, .30f, .29f, .31f); ink(GUNC, .62f, .38f, .11f); ink(HEAT, 3.4f, .5f, .25f); ink(WIRE, .42f, .05f, .05f); } if (T_ < 15 && g == 4) { ink(GUNA, .09f, .16f, .20f); ink(GUNB, .33f, .33f, .36f); ink(GUNC, .70f, .30f, .12f); ink(HEAT, 3.0f, 1.9f, 6); ink(TANK, 1.3f, .7f, 2.6f); ink(WIRE, .07f, .06f, .09f); }
    if (T_ >= 15) { static const float K[25][6] = { [0] = { .30f, .13f, .05f, 5, 1.5f, .2f }, [1] = { .40f, .46f, .50f, .9f, 2.2f, 3.0f }, [2] = { .10f, .13f, .22f, 2.6f, 2.6f, 6 }, [3] = { .25f, .28f, .17f, 1.0f, 2.8f, .3f }, [4] = { .3f, .2f, .2f, 4, .3f, .25f }, [5] = { .26f, .28f, .31f, 4, 1.5f, .3f }, [6] = { .22f, .24f, .28f, 5, 3, .8f }, [7] = { .34f, .10f, .07f, 4, 1.5f, .3f }, [8] = { .2f, .22f, .25f, 1.0f, 3.6f, 3.4f }, [9] = { .46f, .30f, .07f, 4, 1.5f, .3f }, [10] = { .24f, .24f, .22f, 4.5f, 1.3f, .2f }, [11] = { .12f, .25f, .30f, 4, 1.5f, .3f }, [12] = { .27f, .34f, .30f, 4, 1.5f, .3f }, [13] = { .3f, .3f, .3f, 3.6f, .5f, .3f }, [14] = { .36f, .24f, .10f, 1.2f, 3.4f, 4 }, [15] = { .3f, .3f, .3f, 4.0f, .5f, .3f }, [16] = { .30f, .30f, .27f, 4.5f, .35f, .2f } }; const int k = T_ < 32 ? T_ - 15 : 1; ink(GUNA, K[k][0], K[k][1], K[k][2]); ink(HEAT, K[k][3], K[k][4], K[k][5]); ink(CORE, K[k][3] * .8f, K[k][4] * .8f, K[k][5] * .8f); ink(TANK, K[k][3] * .5f, K[k][4] * .5f, K[k][5] * .5f); ink(EYE, 4.2f, .4f, .2f); ink(GUNB, .30f, .31f, .33f); ink(GUNC, .55f, .36f, .14f); ink(FLESH, k == 3 ? .26f : .48f, k == 3 ? .30f : .13f, k == 3 ? .10f : .12f); ink(BONE, .74f, .68f, .54f); }
    if (T_ >= 40) { ink(ARMOUR, .62f, .60f, .54f); ink(EYE, 4, .35f, .2f); ink(TANK, 2.6f, .30f, .22f); ink(CORE, .25f, 1.6f, 2.0f); ink(HEAT, 3.2f, 1.6f, .3f); ink(BONE, 2.2f, 3.2f, 3.4f); ink(IRON, .2f, .21f, .23f); } if (T_ >= 42) ink(TANK, 1.5f, 2.3f, 2.7f); if (T_ >= 46) { ink(ARMOUR, .17f, .19f, .23f); ink(IRON, .36f, .25f, .11f); ink(CORE, .06f, .42f, .95f); } if (T_ == 49) { ink(ARMOUR, .46f, .50f, .34f); ink(IRON, .50f, .50f, .50f); ink(EYE, .8f, .55f, .08f); }
    if (X_) ink(IRON, .50f, .54f, .60f);
    switch (X_) {      /* the second lot of crystals: their colours */
    case 111: ink(HEAT,2.6f,.30f,.16f);ink(TANK,.30f,.05f,.05f);ink(GUNA,.20f,.20f,.21f);ink(GUNC,.46f,.33f,.14f);ink(WIRE,.3f,.3f,.3f); break;
    case 108: ink(GUNA,.16f,.26f,.42f);ink(GUNC,.58f,.38f,.12f); break;
    case 109: ink(GUNA,.34f,.16f,.08f);ink(HEAT,4,.5f,.3f); break;
    case 110: ink(GUNA,.09f,.10f,.13f);ink(GUNC,.56f,.36f,.12f); break;
    case 93: ink(GUNB,.45f,.06f,.10f);ink(CORE,.3f,1.6f,2.8f); break;
    case 94: ink(GUNC,.60f,.06f,.05f);ink(GUNA,.34f,.20f,.10f);ink(HEAT,.5f,2.2f,4); break;
    case 95: ink(GUNA,.34f,.19f,.09f);ink(BONE,.58f,.66f,.76f);ink(GUNC,.60f,.44f,.20f); break;
    case 96: ink(GUNA,.14f,.22f,.36f);ink(HEAT,4.6f,2.2f,.4f);ink(CORE,4.6f,2.2f,.4f); break;
    case 97: ink(GUNA,.58f,.34f,.05f);ink(EYE,.35f,.75f,1.1f);ink(BONE,1.2f,1.3f,1.4f);ink(GUNC,.2f,.2f,.23f); break;
    case 98: ink(FLESH,.10f,.20f,.55f);ink(BONE,.7f,.68f,.62f);ink(HEAT,3.6f,2.6f,.7f);ink(GUNC,.60f,.38f,.10f); break;
    case 99: ink(GUNA,.14f,.18f,.24f);ink(HEAT,4.4f,1.3f,.2f); break;
    case 100: ink(HEAT,4,.4f,.25f);ink(GUNA,.2f,.2f,.22f); break;
    case 101: ink(GUNA,.34f,.14f,.07f);ink(CORE,4,1.8f,.3f); break;
    case 102: ink(GUNA,.60f,.08f,.06f);ink(EYE,.6f,3.4f,.8f);ink(HEAT,1.0f,3.0f,5);ink(WIRE,.16f,.16f,.18f); break;
    case 103: ink(TANK,.12f,.95f,.62f);ink(GUNA,.13f,.17f,.20f);ink(BONE,.05f,.16f,.15f); break;
    case 104: ink(GUNA,.30f,.32f,.36f);ink(GUNB,.52f,.55f,.60f);ink(GUNC,.55f,.57f,.60f); break;
    case 105: ink(HEAT,4,.5f,.3f); break;
    case 106: ink(GUNA,.58f,.34f,.05f);ink(GUNC,.13f,.15f,.18f);ink(HEAT,.5f,2.8f,4.4f);ink(BONE,.5f,.55f,.6f); break;
    case 107: ink(GUNA,.16f,.24f,.34f);ink(HEAT,4.4f,.6f,.3f);ink(CORE,.5f,2.4f,4.6f);ink(GUNC,.52f,.50f,.46f); break;
    case 60: ink(GUNC,.62f,.06f,.05f);ink(HEAT,.6f,1.8f,5); break;
    case 61: ink(GUNA,.16f,.24f,.36f); break;
    case 62: ink(HEAT,.3f,2.6f,1.2f);ink(TANK,.45f,1.0f,.75f); break;
    case 63: ink(GUNC,.30f,.14f,.08f);ink(BONE,.62f,.68f,.78f);ink(GUNA,.42f,.08f,.08f); break;
    case 64: ink(GUNB,.14f,.24f,.20f);ink(TANK,.5f,1.6f,2.4f); break;
    case 65: ink(GUNA,.07f,.07f,.09f);ink(GUNC,.55f,.10f,.05f);ink(HEAT,6,3,.5f); break;
    case 66: ink(HEAT,1.4f,.8f,5);ink(GUNC,.30f,.16f,.44f); break;
    case 67: ink(GUNB,.45f,.06f,.10f);ink(CORE,.3f,1.6f,2.8f); break;
    case 68: ink(GUNA,.10f,.20f,.24f);ink(HEAT,4,.5f,.3f); break;
    case 69: ink(GUNC,.55f,.07f,.07f);ink(HEAT,3.2f,.4f,.3f); break;
    case 70: ink(GUNA,.06f,.22f,.12f);ink(HEAT,2.6f,4.6f,.5f); break;
    case 71: ink(GUNC,.60f,.24f,.10f);ink(HEAT,.5f,2.4f,5); break;
    case 72: ink(GUNC,.55f,.40f,.16f);ink(EYE,.35f,.75f,1.1f);ink(GUNB,.30f,.12f,.30f);ink(BONE,1.2f,1.3f,1.4f); break;
    case 73: ink(GUNA,.34f,.14f,.07f);ink(CORE,4,1.8f,.3f); break;
    case 74: ink(GUNA,.34f,.20f,.10f);ink(BONE,.52f,.56f,.62f); break;
    case 75: ink(HEAT,1.0f,3.2f,.3f);ink(FLESH,.34f,.10f,.34f); break;
    case 76: ink(GUNA,.16f,.20f,.13f);ink(HEAT,4.6f,.4f,.2f); break;
    case 77: ink(GUNA,.17f,.18f,.22f);ink(BONE,.42f,.85f,.95f); break;
    case 79: ink(BONE,.34f,.50f,.60f);ink(GUNB,.72f,.85f,.9f);ink(GUNC,.9f,.9f,.9f);ink(HEAT,4,.5f,.3f);ink(CORE,.5f,3,.5f);ink(TANK,.5f,.9f,4.2f); break;
    case 80: ink(GUNC,.60f,.40f,.12f); break;
    case 81: ink(BONE,.55f,.60f,.66f);ink(GUNC,.55f,.12f,.06f); break;
    case 82: ink(HEAT,.5f,2.0f,3.6f);ink(GUNA,.12f,.16f,.30f);ink(CORE,2.6f,3.2f,3.4f); break;
    case 83: ink(GUNA,.24f,.10f,.06f);ink(BONE,.60f,.52f,.40f); break;
    case 84: ink(HEAT,.4f,1.8f,4.4f);ink(TANK,.35f,.9f,1.6f);ink(GUNA,.14f,.18f,.26f); break;
    case 85: ink(GUNA,.46f,.08f,.06f);ink(HEAT,4.4f,3.2f,.6f);ink(GUNC,.60f,.26f,.10f); break;
    case 86: ink(FLESH,.55f,.05f,.10f);ink(GUNC,.46f,.28f,.13f);ink(BONE,.60f,.66f,.74f); break;
    case 87: ink(HEAT,4,.4f,.3f);ink(GUNC,.56f,.38f,.14f); break;
    case 88: ink(BONE,.42f,.34f,.60f);ink(HEAT,5,2.4f,.4f);ink(GUNA,.14f,.12f,.20f); break;
    case 89: ink(GUNA,.52f,.34f,.06f);ink(CORE,.4f,3.0f,1.6f);ink(WIRE,.2f,.2f,.22f); break;
    case 90: ink(CORE,3.6f,.3f,.2f); break;
    case 91: ink(GUNC,.70f,.44f,.05f);ink(HEAT,4,.5f,.2f);ink(BONE,.48f,.66f,.80f); break;
    case 92: ink(GUNA,.10f,.24f,.20f);ink(HEAT,.6f,3.6f,1.6f); break;
    }
    STY = c > 3 ? atoi(a[3]) : 0;
    V eye = v(0, 0, 0); float foc = FOC, mid = 60; if (hand) { LT[nlt].p = v(-.35f, .45f, .05f); LT[nlt++].c = v(.42f, .42f, .46f); gm = turn(5, 7, g == 4 ? 3 : 0); go = v(.115f, -.148f, .20f); }
    else { static const float W[17][3] = { { 12, 20, 0 }, { 14, 20, -6 }, { 8, 12, 4 }, { 16, 18, 0 }, { 14, 22, 0 }, { 22, 34, 0 }, { 14, 20, 8 }, { 24, 46, 24 }, { 8, 22, 0 }, { 22, 32, 10 }, { 12, 20, -14 }, { 10, 30, 0 }, { 0, 18, 0 }, { 6, 16, 0 }, { 12, 18, 0 }, { 4, 10, 0 }, { 4, 18, 0 } }; nlt = 0; sun = norm(v(-.55f, .70f, -.60f)); sunc = v(2.5f, 2.35f, 2.2f); amb0 = v(.10f, .09f, .11f); amb1 = v(.24f, .26f, .33f); LT[0].p = v(.35f, .05f, .45f); LT[0].c = v(1.5f, .75f, .35f); LT[1].p = v(-.3f, -.25f, .35f); LT[1].c = v(.25f, .35f, .55f); nlt = 2; foc = 128; mid = 64;
        if (T_ < 15) { gm = turn(0, 0, 0); M k = turn(14, 64, -14); gm = k; go = v(0, .0f, .74f); foc = 205 * (g == 0 ? 1.0f : g == 1 ? .95f : g == 2 ? 1.08f : g == 3 ? 1.05f : 1.06f); } else if (T_ < 40) { const float *w = W[T_ - 15]; gm = turn(-w[0], w[1], w[2]); static const float Z[17] = { .30f, .32f, .31f, .30f, .28f, .37f, .36f, .31f, .29f, .37f, .29f, .31f, .31f, .31f, .36f, .33f, .36f }; go = v(T_ == 20 ? -.03f : T_ == 30 ? -.012f : 0, T_ == 21 ? -.012f : T_ == 31 ? -.02f : T_ == 29 ? .008f : T_ == 24 ? .004f : 0, Z[T_ - 15]); foc = 156; } }
    if (STY) { sun = norm(v(.86f, .42f, -.30f)); sunc = STY == 2 ? v(5.0f, 2.3f, .9f) : v(4.6f, 4.4f, 4.3f); amb0 = STY == 1 ? v(.20f, .19f, .20f) : v(.07f, .05f, .05f); amb1 = STY == 1 ? v(.30f, .33f, .40f) : v(.13f, .15f, .20f); nlt = 0; LT[0].p = v(-.55f, .30f, .48f); LT[0].c = STY == 2 ? v(.5f, .9f, 1.5f) : v(1.0f, 1.25f, 1.6f); nlt = 1; }
    float *o = calloc(S * S * 4, 4); (void)c; (void)card;
#pragma omp parallel for schedule(dynamic, 2)
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { V e = eye, d; if (T_ >= 40) { e = v(0, 1.0f, -3); d = norm(sub(v(((x + .5f) / S - .5f) * 1.5f, (.875f - (y + .5f) / S) * 1.5f, 0), e)); } else d = norm(v(((x + .5f) / S * 128 - 64) / foc, (mid - (y + .5f) / S * 128) / foc, 1)); int m = 0; if (T_ >= 40) { gm = turn(0, T_ >= 42 && T_ < 46 ? 0 : 24, 0); go = v(0, 0, 0); } float t = march(e, d, T_ >= 40 ? 5 : 1.5f, &m, 260); if (t > 1e8f) continue; V r = lit(add(e, mul(d, t)), d, m, t); float *q = o + (y * S + x) * 4; q[0] = r.x; q[1] = r.y; q[2] = r.z; q[3] = glow(m) ? 2 : 1; }
    fwrite(o, 16, S * S, stdout); return 0; }
