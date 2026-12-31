/* Bodur, The Hill Comes Down: one stamp and the floor stands up round him; push, belly, both hands lift the other out of a rising rock; then he sits down and the whole hill with him */
static const uint8_t SHOW_BODUR[] = {
    K(0, 1), DURING(0, 20, 4, 1), LIVE, DUSTY(ME, 3, 9), GROW(6), SHAKEMAX(10), CHIPPED(ME, 2, 5), FROZEN,
    AT(20), SHAPE(FLOOR, ME0, 46, 110), CRACK(ME, 22), RING(ME, 24, 1, 10, 18), DUSTY(ME, 12, 13), SHAKE(70), SFX(SX_QUAKE, 10), TAKEN,
    AT(30), SHAPE(JET, FOE, 40, 80),
    AT(52), SHAPE(JET, FOE, 40, 105),
    AT(30), OR(52), WAVE(FCHEST, 9, 9), SHAKE(40), DUSTY(FOE, 6, 8), SFX(SX_HEAVY, 10),
    AT(76), SHAPE(PILLAR, FOE, 52, 135), CRACK(FOE, 16), CHIPPED(FOE, 14, 13), DUSTY(FOE, 8, 10), SHAKE(60), SFX(SX_WALL, 10), SFX(SX_QUAKE, 8),
    DURING(81, 110, 3, 0), MORE(0),
    K(80, 1), DURING(81, 110, 1, 0), GROW(6), SHAKEMAX(5),
    AT(112), SHAPE(FLOOR, FOE, 78, 175), SHAPE(BURST, FOE | Y(5), 40, 150), CRACK(FOE, 30), RING(FOE, 42, 0, 10, 30), RING(FOE, 16, 1, 10, 20), CHIPPED(FOE, 18, 17), DUSTY(FOE, 18, 19), WAVE(FOE | Y(3), 22, 14), GUST_BIG(IT, 50), SHAKE(120), PUSH(15), SFX(SX_QUAKE, 10), SFX(SX_WALL, 10), SFX(SX_KO, 9),
    AT(124), MORE(1), SHAKE(50), SFX(SX_QUAKE, 7),
    SHOW_END };
static void more_bodur(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) part(P_CHIP, v3(o.x + rns() * 1.0f, .05f, o.z + rns() * 1.0f), v3(rns() * .01f, .06f + rnf() * .05f, rns() * .01f), 50, .03f + rnf() * .03f, 0x7AA8);
    else shape(w, SH_PILLAR, v3(o.x - cam.R.x * 1.1f, 0, o.z - cam.R.z * 1.1f), d, 60, 1.0f);
}
