/* frames: 0 stands, 1-4 walks, 5 aims, 6 fires, 7 is hit, 8-10 falls, 11 lies */
static float HIP = 4.4f, SHO = 10.5f, SHY = 24.5f, HIPY = 0;
static void both(float x0, float z0, float y0, float x1, float z1, float y1) { q.foot[0] = v(x0, y0, z0); q.foot[1] = v(x1, y1, z1); }
static void weapon(float x, float y, float z, float up, float left, float roll) { q.wp = v(x, y, z); q.wu = up; q.wl = left; q.wr = roll; }
static void hold(float a, float ay, float b, float by) { M m = turn(q.wu, 180 + q.wl, q.wr); q.hand[0] = add(q.wp, from(m, v(0, ay, a))); q.hand[1] = add(q.wp, from(m, v(0, by, b))); }
static void pose_watch(int f) {
    q.pel = v(0, 48, 0); both(-7, 1, 0, 6.5f, -2, 0); q.tz = -1; q.hy = 6; weapon(-3.5f, 62, -10, 36, 62, 0); hold(-3, -2.4f, 12, -1.8f);
    if (f >= 1 && f <= 4) { int s = f == 3 || f == 4, pass = f == 2 || f == 4; float a = pass ? 1.5f : -9, b = pass ? 1 : 10; q.pel = v((s ? 1 : -1) * (pass ? 1.6f : .6f), pass ? 49 : 46.6f, 0); both(-6, s ? a : b, s ? (pass ? 6 : 0) : pass ? 0 : 1.5f, 6, s ? b : a, s ? (pass ? 0 : 1.5f) : pass ? 6 : 0); q.tx = 6; q.ty = (s ? 1 : -1) * (pass ? 2 : 9); q.tz = (s ? 1 : -1) * (pass ? 2.5f : 0); q.cloth = pass ? 1.5f : 0; q.hy = -q.ty; weapon(-3.5f + q.pel.x, q.pel.y + 13 - (pass ? 0 : 1), -11, 33 + (s ? 4 : 0), 62 + q.ty * .5f, 0); hold(-3, -2.4f, 12, -1.8f); }
    if (f == 5 || f == 6) { q.pel = v(1, 45, 3); both(-9, 6, 0, 8, -7, 0); q.ty = -24; q.tx = 5; q.hy = 20; q.hx = 6; q.hz = 9; weapon(-4.0f, 68.5f, -14, -3, -8, 0); if (f == 6) { q.pel.z += 2; q.pel.y -= 1; q.tx = -3; q.wp.z += 5; q.wp.y += 1; q.wu = 4; q.fl = 1.1f; } hold(-3, -2.4f, 15, -2.0f); }
    if (f == 7) { q.pel = v(3, 46, 5); both(-9, -4, 0, 9, 6, 0); q.tx = -16; q.tz = -13; q.ty = 22; q.hx = -18; q.hz = 12; q.hy = -14; weapon(-17, 51, -10, 58, 60, 0); hold(-3, -2, 8, -2); q.hand[1] = v(9, 70, -9); q.elb[1] = v(1, .2f, .2f); }
    if (f == 8) { q.pel = v(3, 33, 4); both(-10, -3, 0, 8, 13, 0); q.tx = 26; q.tz = 7; q.ty = 8; q.hx = 24; q.hz = -8; weapon(-24, 30, -8, 64, 25, 0); hold(0, -2, 8, -2); q.hand[1] = v(0, 47, -13); q.cloth = -6; }
    if (f == 9) { q.g = v(4, 0, 0); q.pel = v(4, 24, 5); both(-8, 16, 0, 9, 19, 0); q.tx = 42; q.tz = 22; q.hx = 26; q.hz = 18; weapon(-31, 9, -8, 14, 74, 60); q.hand[0] = v(-13, 13, -16); q.hand[1] = v(6, 37, -11); q.cloth = -14; }
    if (f == 10) { q.g = v(17, 4, 0); q.rz = 56; q.pel = v(0, 26, 4); both(-3, 12, 12, 1, 9, 5); q.tx = 26; q.tz = 6; q.hx = 14; q.hz = 26; q.hand[0] = v(-17, 32, -9); q.hand[1] = v(9, 34, -14); q.wp = v(0, -99, 0); q.cloth = -9; }
    if (f == 11) { q.g = v(41, 13, 0); q.rz = 86; q.pel = v(1, 40, 0); both(-3.6f, 2, 3, 7, -9, 8); q.tx = 10; q.tz = 3; q.hx = 6; q.hz = 14; q.hy = 24; q.hand[0] = v(-4, 82, -9); q.elb[0] = v(-.2f, 0, -1); q.hand[1] = v(3, 46, -14); q.elb[1] = v(.8f, 0, -.8f); q.wp = v(0, -99, 0); q.cloth = -4; }
}
static void pose_boiler(int f) {
    HIP = 9.5f; SHO = 20.5f; SHY = 28; HIPY = -5; LEG1 = 17; LEG2 = 16; ARM1 = 15; ARM2 = 17; q.hd = v(0, 39, -3); q.elb[0] = v(-1, -.2f, .5f); q.elb[1] = v(1, -.1f, .5f);
    q.pel = v(0, 40, 0); both(-13, 0, 0, 13, 0, 0); weapon(-28, 41, -10, -52, 6, 0); q.hand[1] = v(31, 36, -8);
    if (f >= 1 && f <= 4) { int s = f >= 3, pass = f == 2 || f == 4; float sg = s ? 1 : -1; q.pel = v(sg * (pass ? 5.0f : 1.5f), pass ? 41 : 38, 0); float a = pass ? -1 : -9, b = pass ? 0 : 7; both(-12.5f, s ? a : b, s ? (pass ? 8 : 0) : (pass ? 0 : 2), 12.5f, s ? b : a, s ? (pass ? 0 : 2) : (pass ? 8 : 0)); q.tz = sg * (pass ? 7 : 2); q.ty = sg * (pass ? 2 : 9); q.tx = 5; q.hz = -q.tz * .6f; weapon(-28 + q.pel.x - q.tz * .3f, 40 + sg * (pass ? 2.5f : 1), -10 + sg * (pass ? 0 : 5), -46, 6, 0); q.hand[1] = v(31 + q.pel.x - q.tz * .3f, 36 - sg * (pass ? 2.5f : 1), -8 - sg * (pass ? 0 : 6)); q.o1 = sg * -1.4f; }
    if (f == 5 || f == 6) { q.pel = v(2, 38, 2); both(-15, -6, 0, 15, 6, 0); q.ty = 12; q.tx = 3; q.hy = -8; weapon(-22, 57, -18, 0, 0, 0); q.hand[1] = v(32, 40, -4); if (f == 6) { q.pel.z = 4; q.tx = -4; q.ty = 17; q.wp.z += 6; q.wp.y += 2; q.wu = 4; q.o2 = .5f; q.fl = 1.3f; } }
    if (f == 7) { q.pel = v(3, 38, 5); both(-15, -3, 0, 14, 7, 0); q.tx = -10; q.tz = -9; q.ty = -14; q.hz = -12; q.hx = -8; weapon(-31, 46, -6, -30, 40, 0); q.hand[1] = v(34, 57, -10); q.o1 = 2; }
    if (f == 8) { q.g = v(0, 2, 0); q.pel = v(2, 27, 3); both(-15, -4, -2, 13, 12, -2); q.tx = 20; q.tz = 7; q.hx = 16; q.hz = 10; weapon(-29, 25, -14, -62, 12, 0); q.hand[1] = v(29, 21, -16); q.o1 = 2; }
    if (f == 9) { q.g = v(0, 7, 0); q.pel = v(1, 20, 6); both(-14, 15, -4, 14, 17, -4); q.tx = 42; q.tz = -10; q.hx = 26; q.hz = -16; weapon(-29, 12, -18, -28, 30, 0); q.hand[1] = v(27, 8, -22); q.o1 = -99; }
    if (f == 10) { q.g = v(0, 9, 6); q.pel = v(1, 17, 12); both(-15, 24, 3, 15, 26, 3); q.tx = 66; q.tz = 8; q.hx = 20; q.hz = 14; weapon(-33, 9, -14, -8, 36, 0); q.hand[1] = v(33, 8, -18); q.o1 = -99; }
    if (f == 11) { q.g = v(0, 8, 8); q.pel = v(0, 16, 14); both(-16, 34, 4, 17, 32, 4); q.tx = 84; q.tz = 4; q.hx = 12; q.hz = 22; weapon(-35, 9, -10, 0, 52, 0); q.hand[1] = v(37, 8, -14); q.o1 = -99; }
    q.hand[0] = q.wp;
}
/* the same step with the other foot: left and right change places */
static void swap_(V *a) { V t = a[0]; a[0] = v(-a[1].x, a[1].y, a[1].z); a[1] = v(-t.x, t.y, t.z); }
static void mirror(void) { swap_(q.foot); swap_(q.hand); swap_(q.elb); swap_(q.bl); q.pel.x = -q.pel.x; q.ty = -q.ty; q.tz = -q.tz; q.hy = -q.hy; q.hz = -q.hz; }
/* 12 crouches for the leap, 13 in the air */
static void pose_hound(int f) {
    HIP = 5; SHO = 10; SHY = 23; LEG1 = 19; LEG2 = 19; ARM1 = 15; ARM2 = 15; q.hd = v(0, 27, -4); q.elb[1] = v(1, -.5f, .3f); q.bl[0] = v(-.55f, -.55f, -.55f); q.bl[1] = v(.35f, .9f, -.2f);
    q.pel = v(3, 32, 6); both(-13, -6, 0, 13, 6, 0); q.tx = 44; q.tz = 5; q.ty = 8; q.hx = -34; q.hz = -8; q.hand[0] = v(-20, 25, -16); q.hand[1] = v(24, 53, -10);
    if (f >= 1 && f <= 4) { int pass = f == 2 || f == 4; q.hz = 0; q.tz = pass ? 3 : -5; q.ty = pass ? 2 : -10; q.hy = -q.ty; q.tx = pass ? 40 : 50; q.hx = pass ? -32 : -40; if (pass) { q.pel = v(-1, 36, 5); both(-7, 0, 0, 8, -5, 15); q.hand[0] = v(-23, 36, -14); q.hand[1] = v(24, 34, -8); q.bl[0] = v(-.8f, .5f, -.2f); q.bl[1] = v(.85f, -.3f, -.3f); } else { q.pel = v(1, 31, 2); both(-9, -15, 1, 11, 14, 8); q.hand[0] = v(-24, 26, 4); q.hand[1] = v(20, 47, -26); q.bl[0] = v(-.75f, -.55f, .2f); q.bl[1] = v(.45f, .85f, -.2f); } if (f > 2) mirror(); }
    if (f == 5) { q.pel = v(0, 35, 6); both(-14, -6, 0, 13, 5, 0); q.tx = 8; q.tz = -3; q.ty = 0; q.hx = 2; q.hz = 4; q.hand[0] = v(-26, 72, 2); q.hand[1] = v(27, 75, 2); q.elb[0] = v(-1, -.2f, .4f); q.elb[1] = v(1, -.2f, .4f); q.bl[0] = v(-.35f, .92f, .1f); q.bl[1] = v(.4f, .9f, .1f); }
    if (f == 6) { q.pel = v(2, 27, 0); both(-14, -12, 0, 14, 10, 1); q.tx = 50; q.tz = -6; q.ty = -12; q.hx = -42; q.hz = 6; q.hy = 12; q.hand[0] = v(-13, 28, -32); q.hand[1] = v(17, 16, -28); q.elb[0] = v(-1, .2f, .2f); q.elb[1] = v(1, .2f, .2f); q.bl[0] = v(-.72f, -.62f, -.3f); q.bl[1] = v(.80f, -.32f, -.4f); }
    if (f == 7) { q.pel = v(4, 33, 8); both(-10, -5, 0, 13, 8, 0); q.tx = 4; q.tz = -20; q.ty = 24; q.hx = -8; q.hz = -16; q.hand[0] = v(-30, 48, -6); q.hand[1] = v(30, 34, 2); q.bl[0] = v(-.7f, .7f, 0); q.bl[1] = v(.9f, -.45f, 0); }
    if (f == 8) { q.pel = v(3, 21, 6); both(-12, 10, 0, 12, 14, 0); q.tx = 34; q.tz = 12; q.ty = 10; q.hx = 12; q.hz = 14; q.hand[0] = v(-25, 16, -10); q.hand[1] = v(12, 32, -20); q.bl[0] = v(-.93f, -.3f, -.2f); q.bl[1] = v(0, -99, 0); }
    if (f == 9) { q.g = v(0, 3, 0); q.pel = v(4, 15, 8); both(-10, 20, 0, 13, 20, 0); q.tx = 66; q.tz = 14; q.hx = 10; q.hz = 20; q.hand[0] = v(-24, 6, -16); q.hand[1] = v(18, 5, -20); q.bl[0] = v(-.98f, .05f, -.2f); q.bl[1] = v(0, -99, 0); }
    if (f == 10) { q.g = v(12, 5, 0); q.rz = 56; q.pel = v(0, 20, 4); both(-1, 14, 16, 1, 8, 9); q.tx = 30; q.tz = 6; q.hx = 14; q.hz = 22; q.hand[0] = v(-13, 38, -10); q.hand[1] = v(6, 22, -16); q.bl[0] = q.bl[1] = v(0, -99, 0); }
    if (f == 11) { q.g = v(34, 9, 0); q.rz = 87; q.pel = v(1, 34, 0); both(-3, 4, 4, 7, -10, 10); q.tx = 14; q.tz = 4; q.hx = 4; q.hz = 12; q.hy = 26; q.hand[0] = v(-3, 77, -10); q.elb[0] = v(-.2f, 0, -1); q.hand[1] = v(5, 38, -14); q.elb[1] = v(.8f, 0, -.8f); q.bl[0] = q.bl[1] = v(0, -99, 0); }
    if (f == 12) { q.pel = v(0, 20, 9); both(-14, -3, 0, 14, 4, 0); q.tx = 56; q.tz = 0; q.ty = 0; q.hx = -56; q.hz = 0; q.hand[0] = v(-31, 25, 4); q.hand[1] = v(31, 27, 4); q.elb[0] = v(-.6f, .8f, .3f); q.elb[1] = v(.6f, .8f, .3f); q.bl[0] = v(-.62f, .78f, 0); q.bl[1] = v(.62f, .78f, 0); }
    if (f == 13) { q.pel = v(1, 44, 2); both(-10, 20, 22, 11, 16, 30); q.tx = 58; q.tz = 5; q.ty = 0; q.hx = -52; q.hz = -5; q.hand[0] = v(-27, 74, -14); q.hand[1] = v(27, 77, -14); q.elb[0] = v(-1, 0, .2f); q.elb[1] = v(1, 0, .2f); q.bl[0] = v(-.42f, .9f, 0); q.bl[1] = v(.42f, .9f, 0); }
}
static void pose_mask(int f) {
    LEG1 = 24; LEG2 = 24; SHO = 9.5f; q.pel = v(-1, 50, 0); both(-7, -2, 0, 7, 2, 0); q.tz = 2; q.hd = v(0, 30, -1); q.hz = -5; q.hy = -8; weapon(-6, 59, -11, -24, -62, 0); hold(-3, -4, 14, -1.5f); q.cloth = 2;
    if (f >= 1 && f <= 4) { int s = f > 2, pass = f == 2 || f == 4; float sg = s ? 1 : -1, a = pass ? 1.5f : -10, b = pass ? 1 : 11; q.pel = v(sg * (pass ? 1.4f : .5f), pass ? 51 : 48, 0); both(-6, s ? a : b, s ? (pass ? 7 : 0) : pass ? 0 : 1.5f, 6, s ? b : a, s ? (pass ? 0 : 1.5f) : pass ? 7 : 0); q.tx = 9; q.ty = sg * (pass ? 2 : 8); q.tz = sg * (pass ? 2 : 0); q.hy = -q.ty; q.hx = -4; q.hz = 0; weapon(-6 + q.pel.x, q.pel.y + 9 - (pass ? 0 : 1), -12, -22 + sg * 2, -62 + q.ty * .4f, 0); hold(-3, -4, 14, -1.5f); q.cloth = sg * (pass ? 5 : 2) + 3; }
    if (f == 5 || f == 6) { q.pel = v(1, 47, 3); both(-9, 6, 0, 9, -8, 0); q.ty = -22; q.tx = 6; q.hy = 20; q.hx = 6; q.hz = 7; weapon(-5, 70, -15, -2, -7, 0); if (f == 6) { q.pel.z += 2; q.pel.y -= 1; q.tx = -2; q.wp.z += 4; q.wp.y += 1; q.wu = 4; q.fl = 1.1f; q.cloth = 6; } hold(-3, -4, 13, -2); }
    if (f >= 9) q.o1 = -99;
    if (f == 7) { q.pel = v(3, 47, 5); both(-9, -4, 0, 9, 6, 0); q.tx = -14; q.tz = -13; q.ty = 20; q.hx = -14; q.hz = 10; q.hy = -12; weapon(-15, 50, -10, -46, -30, 0); hold(-3, -4, 8, -2); q.hand[1] = v(12, 70, -9); q.elb[1] = v(1, .2f, .2f); q.cloth = -6; }
    if (f == 8) { q.pel = v(3, 33, 4); both(-10, -3, 0, 8, 13, 0); q.tx = 26; q.tz = 8; q.ty = 8; q.hx = 22; q.hz = -8; weapon(-22, 26, -9, -40, 30, 0); hold(-3, -4, 8, -2); q.hand[1] = v(0, 47, -13); q.cloth = -4; }
    if (f == 9) { q.g = v(0, 2, 0); q.pel = v(4, 24, 5); both(-8, 16, 0, 9, 19, 0); q.tx = 44; q.tz = 20; q.hx = 24; q.hz = 16; weapon(-27, 6, -10, 4, 70, 80); q.hand[0] = v(-15, 11, -16); q.hand[1] = v(6, 37, -11); q.cloth = -10; }
    if (f == 10) { q.g = v(17, 4, 0); q.o2 = -1; q.rz = 56; q.pel = v(0, 26, 4); both(-3, 12, 12, 1, 9, 5); q.tx = 26; q.tz = 6; q.hx = 14; q.hz = 22; q.hand[0] = v(-17, 32, -9); q.hand[1] = v(9, 34, -14); q.wp = v(0, -999, 0); q.cloth = -6; }
    if (f == 11) { q.g = v(38, 12, 0); q.rz = 86; q.pel = v(1, 40, 0); both(-3.6f, 2, 3, 7, -9, 8); q.tx = 10; q.tz = 3; q.hx = 6; q.hz = 12; q.hy = 22; q.hand[0] = v(-4, 82, -9); q.elb[0] = v(-.2f, 0, -1); q.hand[1] = v(3, 46, -14); q.elb[1] = v(.8f, 0, -.8f); q.wp = v(0, -999, 0); q.cloth = 0; }
}
static void pose_machine(int f) {
    HIP = 9.5f; SHO = 26; SHY = 24; LEG1 = 20; LEG2 = 20; ARM1 = 17; ARM2 = 14; q.pel = v(0, 45, 0); both(-14, -3, 0, 14, 3, 0); q.hd = v(0, 39, -2); weapon(-31, 39, -9, -14, 0, 0); q.hand[1] = v(31, 39, -9); q.elb[0] = v(-1, 0, .3f); q.elb[1] = v(1, 0, .3f);
    if (f >= 1 && f <= 4) { int s = f >= 3, pass = f == 2 || f == 4; float sg = s ? 1 : -1; q.pel = v(sg * (pass ? 3.6f : 1), pass ? 46 : 43.5f, 0); float a = pass ? -1 : -10, b = pass ? 0 : 8; both(-13, s ? a : b, s ? (pass ? 8 : 0) : (pass ? 0 : 2), 13, s ? b : a, s ? (pass ? 0 : 2) : (pass ? 8 : 0)); q.tz = sg * (pass ? 4 : 1); q.ty = sg * (pass ? 2 : 7); q.tx = 3; q.hz = -q.tz * .8f; q.hy = -q.ty * .7f; weapon(-31 + q.pel.x, 39 + sg * (pass ? 1.5f : 1), -9 + sg * (pass ? 0 : 5), -14, 0, 0); q.hand[1] = v(31 + q.pel.x, 39 - sg * (pass ? 1.5f : 1), -9 - sg * (pass ? 0 : 5)); }
    if (f == 5 || f == 6) { q.pel = v(0, 42.5f, 2); both(-16, -5, 0, 16, 5, 0); q.tx = 4; weapon(-28, 59, -24, 0, 0, 0); q.hand[1] = v(28, 59, -24); q.o2 = 1; if (f == 6) { q.pel.z = 5; q.tx = -4; q.wp.z += 7; q.wp.y += 2; q.wu = 3; q.hand[1] = v(28, 61, -17); q.fl = 1.2f; q.o2 = 2; } }
    if (f == 7) { q.pel = v(3, 43, 5); both(-16, -3, 0, 14, 7, 0); q.tx = -7; q.tz = -8; q.ty = -12; q.hz = -10; q.hy = -10; weapon(-33, 44, -6, -20, 26, 0); q.hand[1] = v(35, 55, -8); }
    if (f == 8) { q.g = v(0, 1, 0); q.pel = v(2, 30, 3); both(-15, -4, -1, 13, 12, -1); q.tx = 18; q.tz = 7; q.hx = 14; q.hz = 9; weapon(-32, 22, -12, -50, 8, 0); q.hand[1] = v(31, 22, -14); }
    if (f == 9) { q.g = v(0, 5, 0); q.pel = v(1, 22, 6); both(-14, 15, -4, 14, 17, -4); q.tx = 40; q.tz = -9; q.hx = 22; q.hz = -14; weapon(-32, 10, -18, -30, 24, 0); q.hand[1] = v(30, 8, -20); q.o1 = -99; }
    if (f == 10) { q.g = v(0, 7, 6); q.pel = v(1, 18, 12); both(-15, 26, 3, 15, 28, 3); q.tx = 66; q.tz = 8; q.hx = 18; q.hz = 12; weapon(-36, 8, -12, -8, 34, 0); q.hand[1] = v(36, 8, -16); q.o1 = -99; }
    if (f == 11) { q.g = v(0, 7, 8); q.pel = v(0, 17, 14); both(-16, 36, 4, 17, 34, 4); q.tx = 84; q.tz = 4; q.hx = 6; q.hz = 18; weapon(-38, 8, -8, 0, 48, 0); q.hand[1] = v(39, 8, -12); q.o1 = -99; }
    q.hand[0] = q.wp;
}
static void pose(int f) { q.elb[0] = v(-1, -.6f, .3f); q.elb[1] = v(1, -.6f, .3f); q.hd = v(0, 32, -1); if (K == 0) pose_watch(f); else if (K == 1) pose_boiler(f); else if (K == 2) pose_hound(f); else if (K == 3) pose_mask(f); else pose_machine(f); }
static void rig(void) {
    Rg = eul(q.rx, q.ry, q.rz); Rt = eul(-q.tx, q.ty, q.tz); Rh = eul(-q.tx - q.hx, q.ty + q.hy, q.tz + q.hz); Rw = turn(q.wu, 180 + q.wl, q.wr);
    neck = add(q.pel, from(Rt, q.hd)); for (int i = 0; i < 2; i++) { float s = i ? 1 : -1; hipj[i] = add(q.pel, v(s * HIP, HIPY, 0)); knee[i] = ik(hipj[i], add(q.foot[i], v(0, 4, 1)), LEG1, LEG2, v(s * .35f, 0, -1)); sho[i] = add(q.pel, from(Rt, v(s * SHO, SHY, 0))); V d = sub(q.hand[i], sho[i]); float L = len(d), m = ARM1 + ARM2 - .1f; hnd[i] = L > m ? add(sho[i], mul(d, m / L)) : q.hand[i]; elb[i] = ik(sho[i], hnd[i], ARM1, ARM2, q.elb[i]); }
    if (K == 1 || K == 4) q.wp = hnd[0]; mz = add(q.g, from(Rg, add(q.wp, from(Rw, v(0, K == 3 ? 0 : 1, K == 0 ? 38 : K == 3 ? 35 : 30)))));
}
