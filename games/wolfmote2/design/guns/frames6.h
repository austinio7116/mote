/* the frames of the six guns of guns6.h */
#include "grips.h"
static void grip(float x, float y, float z, V el) { rh = (Hand){ G(x, y, z), axes(v(1, 0, 0), norm(v(0, 1, -.12f)), norm(v(0, .12f, 1))), 0, { { 0 } }, { v(-2.6f, 4.2f, -1.5f), v(-4.0f, 4.3f, .9f), v(-4.2f, 4.2f, 3.2f) }, add(el, mul(v_off, .5f)) }; hset(&rh, 78, 72, 40, 8, 74 + 8 * q.c, 62); }
static void split6(int f, int rest, int fire) { if (f < rest) kind = 0, nn = f; else if (f < rest + 4) kind = 1, nn = f - rest; else if (f < rest + 7) kind = 2, nn = f - rest - 4; else kind = 3, nn = f - rest - 7; (void)fire; body(kind, nn); }
static void pose6(int f) {
    if (gun == 0) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-13 slash: back, across, through, low, home */
        split6(f, 2, 5); V at = v(10.6f, -11.0f, 34); float ro = 10, le = 40;      /* the fist moves on a circle about the elbow */
        if (kind == 1) at = add(at, mul(v_off, 1.2f)), ro += r_roll * .8f; if (kind == 0 && nn) at.y -= .2f; if (kind == 2) at = add(at, v((2 - nn) * .8f, v_off.y, 0)), ro -= (2 - nn) * 8;
        if (kind == 3) { static const float K[5][5] = { { 10.2f, -7.6f, 33, 16, 48 }, { 8.4f, -4.6f, 34, 40, 38 }, { 4.0f, -6.6f, 35, 66, 40 }, { 2.4f, -10.2f, 35, 84, 48 }, { 5.4f, -11.4f, 33, 48, 40 } }; at = v(K[nn][0], K[nn][1], K[nn][2]); ro = K[nn][3]; le = K[nn][4]; }
        arm_knife(at, ro, le); KT = flat_on() + (kind == 3 ? (float[]){ 14, 14, 54, 34, 10 }[nn] : 8); mz = v(0, 0, 40); hset(&rh, 78, 82, 52, 78, 82, 52); rh.th[0] = v(-2.7f, 3.7f, -1.2f); rh.th[1] = v(-3.9f, 3.9f, 1.4f); rh.th[2] = v(-3.6f, 3.4f, 3.6f); two = 0;
    } else if (gun == 2) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-14 fire: two shots of three, the pan going on a step each */
        split6(f, 2, 6); q.a = 8; if (kind == 0) q.c = 0; if (kind == 3) { int s = nn / 3, n = nn % 3; static const float U_[3] = { 1.2f, 2.8f, 1.2f }, Z[3] = { -.8f, -1.9f, -.7f }, B[3] = { .5f, 1, .3f }; q.a = 8 + s * 18 + n * 6; q.b = B[n]; q.c = 1; r_up = U_[n]; r_roll = s ? 1.6f : -1.4f; r_left = s ? -.6f : .5f; v_off = v(s ? .25f : -.2f, U_[n] * .08f, Z[n]); q.fl = n == 0 ? 1.7f : n == 1 ? .3f : 0; q.d = n == 0 ? .25f : n == 1 ? .75f : 0; }
        place(7.2f, -10.2f, 30, 12, 8, 0); mz = G(0, .6f, 24.5f); fist_bar(0, v(0, -4.6f, -4.2f), v(0, 1, .24f)); fist_bar(1, mixv(SG_A, SG_B, .42f), sub(SG_B, SG_A)); two = 1;
    } else if (gun == 3) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-16 fire: flash, kick, falls, slide back, shell out, shell away, slide home, settles */
        split6(f, 2, 8); if (kind == 3) { static const float A[8] = { 0, 0, 0, .55f, 1, 1, .4f, 0 }, U_[8] = { 3, 13, 9, 6, 8, 7, 4, -1.5f }, Z[8] = { -1.2f, -4.0f, -2.6f, -1.2f, -.8f, -.5f, .4f, .6f }, C[8] = { 0, 0, 0, 0, .3f, 1.1f, 0, 0 }; q.a = A[nn]; r_up = U_[nn]; v_off = v(0, (float[]){ .3f, 2.5f, 1.7f, .8f, .8f, .7f, .4f, -.15f }[nn], Z[nn]); q.c = C[nn]; q.b = nn > 2 && nn < 7 ? 1 : 0; r_roll = nn > 2 && nn < 7 ? -9 : -2; r_left = nn > 2 && nn < 7 ? 3 : 0; q.fl = nn == 0 ? 2.6f : nn == 1 ? .5f : 0; }
        place(6.4f, -9.1f, 34, 5, 6.5f, 0); mz = G(0, 1.0f, 46);
        fist_on(v(2.0f, -2.0f, -10.4f), v(-1, -.15f, 0), v(-.1f, .25f, 1)); under(0, -2.2f, 15.2f - q.a * 7.0f, 2.5f); two = 1;
    } else if (gun == 5) {      /* 0-2 the barrels at three turns, 3-6 walk, 7-9 raise, 10-15 fire: three turns, each with its flash and its fall */
        split6(f, 3, 6); if (kind == 0) { v_off = v(0, 0, 0); r_up = 0; q.a = nn * 20; q.b = nn / 3.f; } if (kind == 3) { int s = nn / 2, n = nn & 1; q.a = nn * 20 + 8; q.b = (nn % 3) / 3.f; r_up = n ? .4f : 1.3f; r_roll = s == 1 ? .9f : -.7f; v_off = v(s == 1 ? .2f : -.15f, n ? 0 : .18f, n ? -.5f : -1.2f); q.fl = n ? .5f : 1.9f; q.d = n ? .8f : .25f; }
        place(6.0f, -11.0f, 34, 11, 8, 0); mz = G(0, 0, 32); fist_bar(0, v(0, -6.4f, -6.2f), v(0, 1, .18f)); fist_bar(1, mixv(CH_A, CH_B, .5f), sub(CH_B, CH_A)); two = 1;
    } else if (gun == 6) {      /* 0-2 rest: the pilot flickers; 3-6 walk, 7-9 raise, 10-12 burning */
        split6(f, 3, 3); q.a = nn % 3; q.e = .72f; if (kind == 0) { v_off = v(0, nn == 1 ? -.1f : 0, 0); r_up = 0; } if (kind == 3) { q.b = 1; q.e = .45f + .08f * nn; r_up = .8f - nn * .4f; r_left = nn == 1 ? .5f : -.2f; v_off = v(nn == 2 ? .15f : 0, nn == 1 ? .12f : 0, -.8f - .3f * (nn & 1)); q.fl = 1.5f + .3f * (nn == 1); q.c = 1; fcol = v(1.1f, .50f, .14f); }
        place(7.4f, -10.0f, 32, 7, 7, 0); mz = G(0, .8f, 31); fist_bar(0, v(0, -5.0f, -4.8f), v(0, 1, .24f)); fist_bar(1, mixv(FL_A, FL_B, .42f), sub(FL_B, FL_A)); two = 1;
    } else if (gun == 7) {      /* 0-1 rest, 2-5 walk, 6-8 raise, 9-17 fire: flash, runs back, runs home, door opens, case out, case away, shell in the hand, shell home, door shut */
        split6(f, 2, 9); int hold = 1; if (kind == 3) { static const float A[9] = { .15f, 1, .45f, 0, 0, 0, 0, 0, 0 }, B[9] = { 0, 0, 0, .55f, 1, 1, 1, 1, .3f }, U_[9] = { 2, 9, 6, 6, 9, 9, 10, 9, 3 }, Z[9] = { -1, -4.0f, -2.6f, 0, 4, 8, 11, 14, 4 }, Y[9] = { .3f, 1.2f, .8f, .4f, .8f, 1.2f, 1.8f, 1.6f, 0 }; q.a = A[nn]; q.b = B[nn]; r_up = U_[nn]; v_off = v(nn > 3 && nn < 8 ? .8f : 0, Y[nn], Z[nn]); r_roll = nn > 3 && nn < 8 ? 5 : -1; q.c = nn == 4 ? .35f : nn == 5 ? 1.2f : 0; q.d = nn == 6 ? 1 : nn == 7 ? .66f : 0; q.fl = nn == 0 ? 3.0f : nn == 1 ? .7f : 0; hold = nn < 6 || nn > 7; }
        place(5.2f, -9.8f, 35, 5, 5, 0); mz = G(0, .7f, 26); fist_bar(0, v(3.0f, -6.8f, -2.6f), v(0, 1, .24f)); fist_bar(1, mixv(CN_A, CN_B, .5f), sub(CN_B, CN_A));
        if (!hold) { V s = v(q.d * 1.6f, .7f - q.d * .8f, -4 - q.d * 7.5f); if (nn == 7) s.z -= 2.6f; over(s, v(0, 0, 1), 2.0f, 0, nn == 6 ? 2.8f : 1.2f, 0, 3.0f); } two = 1;
    }
}
