/* Tumas, The Last Mouthful but One: a mouthful, and he falls into the other four times, wine flying; then he stands quite straight and everything goes quiet; one open hand, not even fast, and behind the other's back all the wine in the world comes out of the air */
static const uint8_t SHOW_TUMAS[] = {
    DURING(9, 22, 1, 0), LIVE, MORE(0), FROZEN, AT(9), SFX(SX_GRUNT2, 8), TAKEN,
    AT(30), OR(70), SHAPE(BURST, FCHEST, 28, 75), AT(44), SHAPE(WHEEL, FCHEST, 28, 75), AT(58), SHAPE(JET, FCHEST, 28, 75),
    AT(30), OR(58), SFX(SX_HEAVY, 9), AT(44), OR(70), SFX(SX_PUNCH, 9), OR(30), OR(58), SHAKE(30),
    K(84, 26), DURING(85, 110, 1, 0), GROW(50), GATHER(HIM, HANDR, 50), LIGHT(HIM, HANDR, 5),      /* nothing moves but the drops, and they hang */
    AT(112), SHAPE(JET, FCHEST, 64, 200), SHAPE(BURST, FCHEST, 44, 160), SHAPE(STORM, FOE, 56, 110), CRACK(ME0, 12), RING(FOE, 40, 0, 10, 24), RING(FOE, 15, 1, 10, 17), WAVE(FCHEST, 26, 15), DUSTY(FOE, 8, 13), MORE(1), SHAKE(110), PUSH(15), SFX(SX_THUNDER, 8), SFX(SX_QUAKE, 8), SFX(SX_KO, 10),
    AT(150), SFX(SX_GRUNT, 7),
    SHOW_END };
static void more_tumas(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    if (n) gust(!w, v3(d.x * .08f, .02f, d.z * .08f));
    for (int i = 0; i < (n ? 30 : 2); i++) { const float a = i * 2.4f, h = n ? rnf() : 0, s = n ? .05f : .012f, v = .01f + n * (.04f + .10f * h); part(P_DROP, v3_add(v3_mad(n ? S_.c : b->at[B_HEAD], d, .1f), v3(0, .02f + rns() * .3f * n, 0)), v3(d.x * v + sinf(a) * s, .01f + n * (.03f + .06f * rnf()), d.z * v + cosf(a) * s), n ? 60 : 26, .024f + .024f * h, n && i % 4 == 0 ? 0xFD56 : n ? 0xB0E8 : 0xD94B); }
}
