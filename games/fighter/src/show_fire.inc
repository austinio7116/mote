/* Brack: the ground glows up and breaks open under him */
static const uint8_t SHOW_FIRE[] = {
    DURING(0, 28, 1, 0), GATHER(HIM, HANDS, 125), GUST(HIM, 35), MORE(0),
    AT(8), LIVE, CHIPPED(ME, 6, 5), FROZEN,
    AT(28), CRACK(TIP, 24), SHAPE(FLOOR, TIP | Y0, 40, 135), WAVE(TIP | Y(2), 14, 10), RING(ME, 25, 1, 10, 20), CHIPPED(TIP, 14, 13), STEAMY(TIP, 8, 10), SHAKE(70), DUSTY(ME, 8, 10), SFX(SX_QUAKE, 10), TAKEN,
    AT(38), SHAPE(STORM, FOE, 76, 100),
    DURING(37, 110, 1, 0), GUST(IT, 40), MORE(1),
    DURING(85, 110, 1, 0), GATHER(HIM, FOE | Y(9), 150),
    AT(60), OR(74), SHAPE(BURST, FCHEST, 24, 130), CRACK(FOE, 12),
    AT(113), SHAPE(PILLAR, FOE, 62, 160), SHAPE(FLOOR, FOE, 54, 170), WAVE(FOE | Y(9), 17, 12), SHAKE(70), SFX(SX_QUAKE, 10),
    AT(112), CRACK(FOE, 28), RING(FOE, 35, 0, 10, 26), MORE(2), CHIPPED(FOE, 16, 15), WAVE(FOE | Y(9), 17, 12), SHAKE(90), PUSH(12), SFX(SX_QUAKE, 10), SFX(SX_KO, 8),
    AT(126), STEAMY(FOE, 16, 14),
    SHOW_END };
static void more_fire(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) { if (g_tick & 1) { const float a = rnf() * 2 * PI; flame(w, v3(at.x + sinf(a) * .55f, .05f, at.z + cosf(a) * .55f), v3(-sinf(a) * .012f, .05f, -cosf(a) * .012f), 20, .11f); embers(at, .8f, 1); } return; }
    if (n == 2) { drops(v3(o.x, .2f, o.z), v3(0, 1.6f, 0), 26, .09f); embers(o, 1.2f, 20); return; }
    if (t % 6 == 0) { const float a = t * .9f; drops(v3(o.x + sinf(a) * .7f, .1f, o.z + cosf(a) * .7f), v3(0, 1.2f, 0), 5, .06f); s_shake = fmaxf(s_shake, 2); sfx(SX_BURN, .7f); } if (t & 1) embers(o, .9f, 1);
}
