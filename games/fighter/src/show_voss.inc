/* Voss, Every Night Since: the arm takes the other by the throat and lifts him; three times something goes over from him into the arm, and Voss looks away; then he puts him into the ground */
static void night_in(int w, Vec3 to, Vec3 from, float r) { for (int i = 0; i < 2; i++) { const Vec3 p = v3_add(from, ball(r)); part(P_GLOW, p, v3_scale(v3_sub(to, p), .07f), 15, .035f, i ? 0xEEBF : 0x9A7F); } gather(w, to, r); }
static const uint8_t SHOW_VOSS[] = {
    FROZEN, DURING(0, 28, 1, 0), LIGHT(HIM, HANDR, 5), MORE(0), AT(8), SFX(SX_BURN, 5), TAKEN,
    AT(30), SHAPE(BURST, FHEAD, 26, 60), SHAKE(40), SFX(SX_GRAB, 10),
    DURING(45, 106, 1, 0), MORE(1), LIGHT(HIM, HANDR, 7), SHAKEMAX(10),
    K(56, 32), AT(56), OR(72), OR(88), SHAPE(WHEEL, FCHEST, 24, 70), WAVE(FCHEST, 8, 8), SHAKE(40), GROW(30), SFX(SX_THUNDER, 6),
    AT(112), SHAPE(FLOOR, FOE, 66, 180), SHAPE(STORM, FOE, 54, 140), CRACK(FOE, 26), RING(FOE, 42, 0, 10, 28), CHIPPED(FOE, 14, 17), DUSTY(FOE, 8, 14), WAVE(FOE | Y(4), 26, 15), GUST_BIG(IT, 50), SHAKE(120), PUSH(15), SFX(SX_QUAKE, 10), SFX(SX_THUNDER, 9), SFX(SX_KO, 9),
    DURING(141, 166, 1, 0), MORE(2),
    SHOW_END };
static void more_voss(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    const Vec3 h = b->at[B_HANDR]; night_in(w, h, n == 0 ? h : n == 1 ? S_.c : at, n == 0 ? .8f : n == 1 ? .25f : .5f);
}
