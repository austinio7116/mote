/* Drava, Last Order: she stands to attention, the arm hisses; piston, hook, beam; then every valve is shut, the arm glows, and the whole pressure goes off at once */
static const uint8_t SHOW_DRAVA[] = {
    DURING(0, 26, 2, 1), LIVE, MORE(0), FROZEN,
    AT(142), SFX(SX_WALL, 5),      /* heels together, and she salutes */
    AT(18), SHAPE(FLOOR, ME0, 40, 90), SHAKE(30), SFX(SX_WALL, 8), TAKEN,
    AT(28), SHAPE(JET, FCHEST, 34, 85), WAVE(FCHEST, 8, 9), SHAKE(40), SFX(SX_HEAVY, 10),
    AT(44), SHAPE(BURST, FCHEST, 26, 70), SHAKE(30),
    AT(58), SHAPE(WHEEL, FCHEST, 34, 100), WAVE(FCHEST, 8, 9), CHIPPED(FOE, 5, 8), SHAKE(50), SFX(SX_HEAVY, 10),
    K(64, 48), DURING(65, 112, 1, 0), LIGHT(HIM, HANDR, 9), GROW(90), GATHER(HIM, HANDR, 60), GROW(250), SHAKEMAX(5),
    DURING(65, 112, 3, 0), MORE(1), AT(72), OR(86), OR(98), GROW(50), SFX(SX_BURN, 5),
    AT(112), SHAPE(JET, FCHEST, 60, 170), SHAPE(BURST, FCHEST, 40, 170), SHAPE(FLOOR, FOE, 62, 150), CRACK(FOE, 24), RING(FOE, 42, 0, 10, 28), RING(FOE, 15, 1, 10, 19), CHIPPED(FOE, 12, 16), DUSTY(FOE, 10, 15), WAVE(FCHEST, 24, 14), MORE(2), SHAKE(110), PUSH(14), SFX(SX_QUAKE, 10), SFX(SX_THUNDER, 8), SFX(SX_KO, 9),
    DURING(117, 160, 3, 0), MORE(0),
    SHOW_END };
static void more_drava(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    if (n == 2) { gust(!w, v3(d.x * .06f, .03f, d.z * .06f)); return; }
    puff(b->at[t & 1 ? B_HANDR : B_FORER], v3(rns() * .012f - (n ? d.x * .03f : 0), .030f, rns() * .012f - (n ? d.z * .03f : 0)), 32, n ? .16f : .11f, 0xEF5C);
}
