/* Every drawn frame of every gun.  A frame is a pose: where the gun is, what its parts do, where the hands are. */
static V v_off; static float r_up, r_left, r_roll;      /* the hands and the gun move together by these */
static void place(float x, float y, float z, float up, float left, float roll) { go = add(v(x, y, z), v_off); gm = turn(up + r_up, left + r_left, roll + r_roll); }
static float ip(const float *k, float t) { int i = (int)t; return k[i]; }
/* which movement a frame belongs to: 0 rest, 1 walking (n of 4), 2 being raised (n of 3), 3 firing (n) */
static int kind, nn;
static void body(int k, int n) {      /* the movements every gun shares, each a little differently */
    v_off = v(0, 0, 0); r_up = r_left = r_roll = 0; float h = gun == 1 ? 1 : gun == 4 ? 1.5f : 1.3f;
    if (k == 0 && n == 1) { v_off = v(.05f, -.18f, 0); r_up = .5f; }
    if (k == 1) { static const float X[4] = { -.55f, .1f, .6f, .1f }, Y[4] = { -.15f, -.55f, -.10f, -.50f }, L[4] = { -1.6f, 0, 1.5f, 0 }, O[4] = { 2.2f, .3f, -2.4f, -.3f }; v_off = v(X[n], Y[n] * h, 0); r_left = L[n] * h; r_roll = O[n] * h; r_up = Y[n] * 2 + .8f; }
    if (k == 2) { static const float Y[3] = { -8.5f, -4.4f, -1.2f }, U[3] = { 24, 12, 3 }, O[3] = { -26, -13, -3 }; v_off = v((2 - n) * .9f, Y[n], (n - 2) * .8f); r_up = -U[n] * (gun == 1 ? -1.1f : 1); r_roll = O[n]; r_left = gun == 1 ? 6 - 3 * n : 0; }
}
static void left_under(float gx, float gy, float gz, float ang) {      /* the left hand under the fore-end; ang: the barrels have dropped */
    V c = v(0, -1.6f, 5), o = add(rotx(sub(v(gx, gy, gz), c), ang), c), f = rotx(v(0, 0, 1), ang), u = rotx(v(0, 1, 0), ang);
    lh = (Hand){ G(o.x, o.y, o.z), axes(norm(add(v(-.25f, 0, 0), u)), f, norm(add(v(1, 0, 0), mul(u, .25f)))), 1, { { 0 } }, { v(-1.9f, 3.4f, -2.2f), v(-3.4f, 4.4f, -2.4f), v(-5.0f, 5.8f, -1.9f) }, add(v(-13, -27, 14), mul(v_off, .6f)) };
}
#include "frames6.h"
static void pose(int f) {
    memset(&q, 0, sizeof q); fcol = v(1.0f, .62f, .24f); if (gun != 1 && gun != 4 && gun != 8) { lhs = 1; pose6(f); return; }
    if (gun == 1) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-13 fire */
        if (f < 2) kind = 0, nn = f; else if (f < 6) kind = 1, nn = f - 2; else if (f < 9) kind = 2, nn = f - 6; else kind = 3, nn = f - 9; body(kind, nn);
        if (kind == 0 && nn == 1) q.c = -.4f;
        if (kind == 3) { static const float A[5] = { .12f, 1, .72f, 0, 0 }, U[5] = { 2.5f, 10, 12.5f, 7, 2.5f }, Z[5] = { -.6f, -2.6f, -2.0f, -1.0f, -.3f }, D[5] = { 0, .32f, .9f, 0, 0 }, L[5] = { 1.7f, .35f, 0, 0, 0 }; q.a = A[nn]; r_up = U[nn]; v_off = v(.1f * nn, .4f + U[nn] * .03f, Z[nn]); q.d = D[nn]; q.fl = L[nn]; q.b = nn < 1; q.c = nn < 3; r_roll = nn == 1 ? -3 : nn == 2 ? -4 : -1; }
        place(7.2f, -9.2f, 29, 3, 6, 3); mz = G(0, 3.5f, 14.5f);
        fist_bar(0, v(0, -3.9f, -2.6f), v(0, 1, .24f)); for (int k = 0; k < 3; k++) rh.c[0][k] = (float[]){ 68, 80 + 4 * q.c, 52 }[k]; two = 0;
    } else if (gun == 4) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-19 fire and load */
        if (f < 2) kind = 0, nn = f; else if (f < 6) kind = 1, nn = f - 2; else if (f < 9) kind = 2, nn = f - 6; else kind = 3, nn = f - 9; body(kind, nn); int hold = 1; V lo = v(0, 0, 0);
        if (kind == 3) {      /*                       flash  kick   falls  lever  drops  out    flying away   hand   home   shuts  shut  */
            static const float A[11] = { 0, 0, 0, 12, 34, 40, 40, 40, 38, 16, 0 }, U[11] = { 3, 15, 9, 6, 9, 11, 12, 12, 11, 7, -2 }, Z[11] = { -1.5f, -5.5f, -4.0f, -1.5f, -.5f, 0, 0, 0, 0, 0, 0 }, Y[11] = { .4f, 1.6f, .8f, .4f, 2.2f, 3.0f, 3.0f, 3.0f, 2.8f, 1.2f, -.5f }, E[11] = { 0, 0, 0, 1, 1, 1, 1, 1, 1, .6f, 0 };
            q.a = A[nn]; r_up = U[nn]; r_roll = nn < 3 ? -2 : nn < 10 ? 7 : 2; r_left = nn > 3 && nn < 10 ? 3 : 0; v_off = v(nn > 3 && nn < 10 ? -1.0f : 0, Y[nn], Z[nn]); q.e = E[nn]; q.b = nn < 3; q.fl = nn == 0 ? 3.2f : nn == 1 ? .6f : 0; q.c = nn == 4 ? .16f : nn == 5 ? .62f : nn == 6 ? 1.25f : 0; q.d = nn == 7 ? 1.0f : nn == 8 ? .60f : 0; hold = nn < 6 || nn > 8; if (nn == 5 || nn == 6) lo = v(0, 0, 0);
        } else q.b = 0;
        place(5.2f, -9.8f, 31, 4, 3, 0); mz = G(0, .3f, 51);
        fist_on(v(2.3f, -2.4f, -10.8f), v(-1, -.15f, 0), v(-.1f, .25f, 1)); u_ang = q.a; under(0, -1.9f, 10.5f, 4.9f); u_ang = 0;
        if (!hold) {      /* the right hand fetches two shells and pushes them home; the left keeps the barrels down */
            float d = nn == 6 ? 2.0f : q.d; V s = add(v(0, -1.6f, 5), rotx(v(0, -1.25f + d * 4.4f, -4.5f - d * 6), q.a)); if (nn == 6) s.y -= 28; over(s, rotx(v(0, 0, 1), q.a), 1.5f, 1, 2.4f, 0, 2.6f); }
        two = 1;
    } else if (gun == 8) {      /* 0-3 rest: the light runs along the cell; 4-7 walk, 8-10 raise, 11-14 fire, 15-17 vents */
        if (f < 4) kind = 0, nn = f; else if (f < 8) kind = 1, nn = f - 4; else if (f < 11) kind = 2, nn = f - 8; else if (f < 15) kind = 3, nn = f - 11; else kind = 4, nn = f - 15; body(kind, kind ? nn : nn > 1);
        q.d = .25f; q.a = kind < 2 ? nn / 4.f : .5f; if (kind == 2) q.d = .1f * nn;
        if (kind == 3) { static const float U[4] = { 1.5f, 2.4f, 1.2f, .4f }, Z[4] = { -1.3f, -1.6f, -.8f, -.3f }, D[4] = { 1, .75f, .55f, .8f }, C[4] = { 0, 0, .35f, .8f }, L[4] = { 1.8f, .5f, .15f, .4f }; q.a = nn / 4.f + .1f; r_up = U[nn]; v_off = v(0, .15f, Z[nn]); q.d = D[nn]; q.c = C[nn]; q.fl = L[nn]; q.b = nn == 0 ? .25f : .12f; r_roll = nn & 1 ? .8f : -.8f; }
        if (kind == 4) { static const float B[3] = { 1, .75f, .3f }; q.b = B[nn]; q.d = .35f - nn * .08f; r_up = .6f; r_roll = -3 + nn; v_off = v(-.2f, -.15f, 0); }
        place(8.0f, -9.8f, 34, 4, 6, 0); mz = G(0, .6f, 30); fcol = v(.25f, .6f, 1.3f);
        fist_bar(0, v(0, -6.0f, -5.4f), v(0, 1, .28f)); fist_bar(1, mixv(PL_A, PL_B, .5f), sub(PL_B, PL_A)); two = 1;
    }
}
