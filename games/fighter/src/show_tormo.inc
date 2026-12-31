/* Tormo, Grand Finale: the lights go up for him, two chops with a small shell each, a rocket carries the other up; he comes down out of the middle of the whole firework */
static const uint8_t SHOW_TORMO[] = {
    DURING(0, 20, 1, 0), LIVE, MORE(0), FROZEN,
    AT(16), SHAPE(FLOOR, ME0, 40, 95), RING(ME, 20, 1, 10, 14), SHAKE(30), SFX(SX_BURN, 10), TAKEN,
    AT(28), OR(42), SHAPE(BURST, FCHEST, 30, 85), WAVE(FCHEST, 7, 7), SHAKE(30),
    AT(62), SHAPE(PILLAR, FOE, 50, 125), RING(FOE, 20, 1, 10, 18), CRACK(FOE, 11), SHAKE(50), SFX(SX_THUNDER, 7),
    AT(74), OR(82), OR(90), OR(98), MORE(1),
    DURING(89, 112, 1, 0), LIGHT(HIM, CHEST, 8), MORE(2),
    AT(112), SHAPE(FLOOR, FOE, 60, 170), SHAPE(PILLAR, FOE, 62, 160), SHAPE(BURST, FOE | Y(10), 40, 170), CRACK(FOE, 28), RING(FOE, 40, 0, 10, 28), RING(FOE, 15, 2, 10, 19), CHIPPED(FOE, 14, 15), DUSTY(FOE, 12, 15), WAVE(FOE | Y(5), 20, 13), GUST_BIG(IT, 40), SHAKE(100), PUSH(13), SFX(SX_QUAKE, 10), SFX(SX_THUNDER, 10), SFX(SX_KO, 8),
    DURING(121, 160, 1, 0), MORE(3),
    SHOW_END };
static void more_tormo(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) { const float a = t * 1.9f; for (int i = 0; i < 2; i++) part(P_DROP, v3(at.x + sinf(a + i * PI) * .9f, .05f, at.z + cosf(a + i * PI) * .9f), v3(rns() * .01f, .07f + rnf() * .05f, rns() * .01f), 34, .03f, COL[6][t & 1]); }
    else if (n == 1) { const int j = (t - 74) / 8; const float r = j & 1 ? .7f : -.6f; shape(w, SH_WHEEL, v3(o.x + r * cam.R.x, 1.9f + .3f * (j >> 1), o.z + r * cam.R.z), d, 34, 1.1f + .1f * j); sfx(j & 1 ? SX_THUNDER : SX_BURN, .7f); }
    else if (n == 2) for (int i = 0; i < 2; i++) part(P_DROP, v3_add(S_.b->at[i ? B_FOOTL : B_FOOTR], ball(.1f)), v3(rns() * .01f, .03f, rns() * .01f), 26, .03f, COL[6][i]);
    else part(P_DROP, v3(o.x + rns() * 1.6f, 2.8f, o.z + rns() * 1.6f), v3(rns() * .01f, -.03f, rns() * .01f), 50, .025f, COL[6][t & 1]);
}
