/* Hesk, Black Winter: cold runs together in her open arms; at every squeeze ice grows higher round them both; at the end the sheet breaks */
static const uint8_t SHOW_HESK[] = {
    MIDWAY(5), DURING(0, 28, 1, 0), GATHER(HIM, HANDS, 150), GUST(HIM, 20),
    DURING(0, 28, 3, 0), LIVE, MORE(0), FROZEN,
    AT(28), RING(ME, 20, 1, 10, 16), WAVE(CHEST, 10, 9), CRACK(ME, 16), SHAKE(40), TAKEN,
    AT(31), SHAPE(FLOOR, MID, 30, 80), SFX(SX_GRAB, 10),
    K(38, 60), AT(58), OR(78), OR(98), GROW(45), SHAPE(FLOOR, MID, 28, 75), GROW2(50), WAVE(FCHEST, 6, 5), GROW(5), RING(MID, 10, 1, 9, 14), GROW(100), CRACK(MID, 10), GROW(200), SHAKE(25), GROW(30), SFX(SX_WALL, 5), MORE(1),
    DURING(39, 108, 1, 0), MORE(2),
    AT(112), SHAPE(FLOOR, FOE, 74, 155), CRACK(FOE, 30), RING(FOE, 40, 0, 10, 26), RING(FOE, 14, 2, 10, 18), CHIPPED(FOE, 16, 15), WAVE(FOE | Y(4), 19, 12), SHAKE(100), PUSH(12), SFX(SX_QUAKE, 10), SFX(SX_WALL, 10), SFX(SX_KO, 8),
    AT(114), SHAPE(PILLAR, FOE, 66, 125), SHAKE(70),
    AT(128), STEAMY(FOE, 16, 16),
    SHOW_END };
static void more_hesk(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    const Vec3 mid = S_.mid; if (n == 0) { const float a = t * .9f; flame(w, v3(at.x + sinf(a) * 1.1f, .06f, at.z + cosf(a) * 1.1f), v3(-sinf(a) * .03f, .004f, -cosf(a) * .03f), 26, .16f); }
    else if (n == 1) { act[!w].white = .5f; for (int i = 0; i < 8; i++) part(P_CHIP, v3_add(S_.c, ball(.3f)), v3_add(ball(.035f), v3(0, .03f, 0)), 44, .02f + rnf() * .03f, COL[2][1 + i % 2]); }
    else { if (t & 1) { const float a = t * .55f, r = 1.3f - .5f * (t - 38) / 70; flame(w, v3(mid.x + sinf(a) * r, .1f + rnf() * 1.4f, mid.z + cosf(a) * r), v3(cosf(a) * .05f, .004f, -sinf(a) * .05f), 18, .15f); } if (t % 5 == 0) part(P_CHIP, v3(mid.x + rns() * .9f, 2.2f, mid.z + rns() * .9f), v3(rns() * .02f, -.03f, rns() * .02f), 50, .015f, COL[2][0]); }
}
