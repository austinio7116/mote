/* Lin, Morning over the Marsh: she folds her wings and bows; beak, wing, wing, both, and the needle kick sends the other up; bands of silk catch the falling one and wind round, while she is in the air above; she comes down on one foot and stays standing on it while the petals fall */
static const uint8_t SHOW_LIN[] = {
    FROZEN, AT(16), SHAPE(FLOOR, ME0, 40, 75), SFX(SX_SWINGBIG, 7), TAKEN,
    AT(28), SHAPE(BURST, FCHEST, 26, 55), AT(40), OR(52), SHAPE(WHEEL, FCHEST, 26, 75),
    AT(28), OR(40), OR(52), SFX(SX_SWING, 10), SHAKE(20),
    AT(64), SHAPE(JET, FCHEST, 30, 80), WAVE(FCHEST, 6, 8), SFX(SX_SWINGBIG, 10), SHAKE(30),
    AT(76), SHAPE(PILLAR, FOE, 60, 100), WAVE(FCHEST, 8, 9), SHAKE(50), SFX(SX_HEAVY, 9),
    AT(90), SHAPE(STORM, FOE, 42, 105), SFX(SX_SWINGBIG, 9),
    DURING(85, 112, 1, 0), LIGHT(HIM, HANDS, 8), MORE(0),
    AT(112), SHAPE(BURST, FOE | Y(7), 40, 150), SHAPE(FLOOR, FOE, 66, 160), SHAPE(STORM, FOE, 50, 120), CRACK(FOE, 17), RING(FOE, 40, 0, 10, 22), RING(FOE, 15, 1, 10, 16), DUSTY(FOE, 10, 14), WAVE(FOE | Y(5), 20, 12), MORE(1), SHAKE(90), PUSH(12), SFX(SX_QUAKE, 8), SFX(SX_ZAP, 5), SFX(SX_KO, 8),
    DURING(113, 166, 2, 1), MORE(2),
    SHOW_END };
static void more_lin(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    const float a = t * 2.4f, r = .2f + rnf();
    if (n == 0) part(P_GLOW, v3_add(b->at[t & 1 ? B_HANDL : B_HANDR], ball(.08f)), v3(0, -.008f, 0), 34, .032f, t & 1 ? 0xFF7C : 0xFAB3);
    else if (n == 1) gust(!w, v3(0, -.05f, 0));
    else part(P_EMBER, v3(o.x + sinf(a) * r, 1.6f + rnf() * .8f, o.z + cosf(a) * r), v3(rns() * .012f, -.012f, rns() * .012f), 60, .026f, t & 2 ? 0xFFBC : 0xFB56);
}
