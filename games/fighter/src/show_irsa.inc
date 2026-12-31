/* Irsa, Let Off the Chain: roots run out from under her hands; every scratch leaves a green track in the air; at the end the thorns shut round the other and she comes down through them */
static const uint8_t SHOW_IRSA[] = {
    DURING(0, 18, 3, 0), LIVE, CHIPPED(ME, 2, 5), MORE(0), FROZEN,
    AT(12), SHAPE(FLOOR, ME0, 46, 100), CRACK(ME, 15), SHAKE(40), SFX(SX_WALL, 7), TAKEN,
    AT(26), SHAPE(JET, FOE, 40, 90), WAVE(FCHEST, 7, 7), SHAKE(30),
    AT(40), OR(60), SHAPE_TO(BURST, 3, FCHEST, 28, 90),
    AT(50), SHAPE_TO(BURST, 2, FABOVE, 28, 90),
    AT(40), OR(50), OR(60), WAVE(FCHEST, 5, 6), SHAKE(30), MORE(1),
    AT(78), SHAPE(PILLAR, FOE, 60, 120), CRACK(FOE, 14), CHIPPED(FOE, 8, 10), SHAKE(50), SFX(SX_WALL, 10),
    AT(90), SHAPE(STORM, FOE, 64, 100), SFX(SX_SLIDE, 10),
    AT(112), SHAPE(FLOOR, FOE, 74, 170), SHAPE(BURST, FOE | Y(8), 36, 160), CRACK(FOE, 26), RING(FOE, 40, 0, 10, 28), RING(FOE, 15, 2, 10, 19), CHIPPED(FOE, 12, 15), DUSTY(FOE, 12, 15), WAVE(FOE | Y(4), 20, 13), GUST_BIG(IT, 50), SHAKE(100), PUSH(13), SFX(SX_QUAKE, 10), SFX(SX_KO, 9),
    DURING(119, 160, 2, 1), MORE(2),
    SHOW_END };
static void more_irsa(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) part(P_DROP, v3(at.x + rns() * .6f, .05f, at.z + rns() * .6f), v3(0, .05f, 0), 30, .03f, COL[9][t & 1]);
    else if (n == 1) for (int i = 0; i < 5; i++) part(P_DROP, v3_add(S_.c, ball(.15f)), v3_add(ball(.05f), v3(0, .03f, 0)), 34, .035f, COL[9][i & 1]);
    else part(P_DROP, v3(o.x + rns() * 1.3f, 2.4f, o.z + rns() * 1.3f), v3(rns() * .015f, -.02f, rns() * .015f), 70, .03f, t & 2 ? 0x4C86 : 0x9E8B);
}
