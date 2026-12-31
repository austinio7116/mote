/* Asko, All Hands Overboard: the iron leg becomes a pole; whatever is iron in the floor comes up, hangs in the air with the other, and falls when she brings the leg down */
static const uint8_t SHOW_ASKO[] = {
    DURING(0, 28, 1, 0), GATHER(HIM, LEGR, 110), LIGHT(HIM, LEGR, 7),
    DURING(0, 28, 2, 0), LIVE, MORE(0), FROZEN,
    AT(14), SHAPE(BURST, ME | Y(9), 26, 90), TAKEN,
    AT(31), SHAPE(JET, FCHEST, 24, 110),
    AT(58), SHAPE(WHEEL, FCHEST, 28, 120), CRACK(FOE, 12), WAVE(FCHEST, 10, 9), CHIPPED(FOE, 8, 10), SHAKE(40), SFX(SX_WALL, 10),
    AT(84), SHAPE(PILLAR, FOE, 34, 130), CRACK(FOE, 18), RING(FOE, 20, 1, 10, 16), SHAKE(50), SFX(SX_WALL, 10), SFX(SX_QUAKE, 7),
    DURING(61, 112, 1, 0), MORE(1),
    DURING(87, 112, 1, 0), SHAKEMAX(15), LIGHT(IT, FPELVIS, 7),
    DURING(87, 112, 7, 0), SHAPE(BURST, FPELVIS, 18, 95),
    AT(112), SHAPE(FLOOR, FOE, 58, 180), SHAPE(BURST, FOE | Y(3), 40, 150), CRACK(FOE, 30), RING(FOE, 40, 0, 10, 28), RING(FOE, 14, 2, 10, 19), CHIPPED(FOE, 24, 18), WAVE(FOE | Y(4), 19, 12), DUSTY(FOE, 12, 14), SHAKE(100), PUSH(13), SFX(SX_QUAKE, 10), SFX(SX_WALL, 10), SFX(SX_KO, 8),
    DURING(114, 140, 2, 1), MORE(2),
    AT(128), STEAMY(FOE, 8, 14),
    SHOW_END };
static void more_asko(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) { const float a = rnf() * 2 * PI, r = .5f + rnf() * .8f; part(P_CHIP, v3(at.x + sinf(a) * r, .03f, at.z + cosf(a) * r), v3(-sinf(a) * .012f, .035f, -cosf(a) * .012f), 44, .02f + rnf() * .03f, 0x31A7); return; }
    if (n == 1) { const Vec3 c = S_.f->at[B_PELVIS]; const float a = t * 2.4f, r = .5f + rnf() * .9f; part(P_CHIP, v3(o.x + sinf(a) * r, .04f, o.z + cosf(a) * r), v3((c.x - o.x - sinf(a) * r) * .02f, .05f + rnf() * .02f, (c.z - o.z - cosf(a) * r) * .02f), 50, .025f + rnf() * .045f, t & 1 ? 0x31A7 : 0x5AEB); return; }      /* iron rises and stays round the one who hangs there */
    const float a = t * 2.4f, r = .3f + rnf() * 1.4f; part(P_CHIP, v3(o.x + sinf(a) * r, 2.6f, o.z + cosf(a) * r), v3(0, -.10f, 0), 40, .03f + rnf() * .05f, 0x31A7);
}
