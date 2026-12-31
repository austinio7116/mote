/* Harl, Round Fifteen: at first the air itself runs into his fists; every fist sends a ring through the other, each one larger; the last uppercut lifts the floor in rings */
static const uint8_t SHOW_HARL[] = {
    DURING(0, 25, 1, 0), GATHER(HIM, HANDS, 130),
    DURING(0, 25, 6, 2), LIVE, RING(ME, 8, 1, 9, 5), SHAKEMAX(12), DUSTY(ME, 2, 8), FROZEN,
    AT(24), RING(ME, 22, 0, 10, 22), WAVE(CHEST, 14, 11), DUSTY(ME, 8, 11), SHAKE(40), TAKEN,
    K(31, 44), AT(42), OR(64), GROW(45), SHAPE(JET, FSPINE, 20, 65), GROW(4), GROW2(40), WAVE(FSPINE, 9, 7),
    AT(53), OR(75), GROW(45), SHAPE(JET, FHEAD, 20, 65), GROW(4), GROW2(40), WAVE(FHEAD, 9, 7),
    AT(75), RING(FOE, 20, 1, 10, 18), CRACK(FOE, 12),
    AT(42), OR(53), OR(64), OR(75), MORE(0), GROW(200), SHAKE(25), SFX(SX_HEAVY, 8),
    K(80, 1), DURING(81, 111, 1, 0), GROW(2), GATHER(HIM, HANDR, 80), GROW(5), SHAKEMAX(5),
    DURING(81, 111, 5, 0), MORE(1), RING(ME, 6, 1, 8, 4),
    DURING(81, 111, 1, 0), LIGHT(HIM, HANDR, 8),
    AT(112), SHAPE(PILLAR, FOE, 50, 150), SHAPE(FLOOR, FOE, 46, 160), SHAPE(BURST, FCHEST, 30, 160), CRACK(FOE, 28), RING(FOE, 40, 0, 10, 30), RING(FOE, 14, 2, 10, 20), CHIPPED(FOE, 16, 16), DUSTY(FOE, 14, 16), WAVE(FOE | Y(10), 22, 13), GUST_BIG(IT, 60), SHAKE(100), PUSH(14), SFX(SX_QUAKE, 10), SFX(SX_KO, 9),
    AT(122), SHAPE(FLOOR, FOE, 40, 190),
    AT(134), SHAPE(FLOOR, FOE, 40, 220),
    AT(122), OR(134), WAVE(FOE | Y(6), 16, 7), SHAKE(40),
    SHOW_END };
static void more_harl(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) { gust(!w, v3_scale(d, .03f)); thins(S_.f->at[t == 42 || t == 64 ? B_SPINE : B_HEAD], d, 10, .14f, COL[4][0], COL[4][1]); }
    else chips(at, 3, .05f + .001f * (t - 80));
}
