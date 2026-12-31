/* Mirel, One More Song: she bows with her hand held out to somebody, goes onto her hands, and with every turn of her legs the wind turns with her, and beside her on the ground runs a second ring of wind, of the same step: the one she dances with */
static const uint8_t SHOW_MIREL[] = {
    FROZEN, DURING(7, 106, 1, 0), MORE(0), AT(22), SFX(SX_SWINGBIG, 8), TAKEN, MIDWAY(5), K(30, 60),
    AT(30), OR(46), OR(62), GROW(36), SHAPE(WHEEL, FCHEST, 30, 80), SHAPE(FLOOR, MID, 26, 80), AT(76), SHAPE(JET, FCHEST, 30, 108),
    AT(30), OR(46), OR(62), OR(76), SHAKE(30), SFX(SX_SWINGBIG, 8), SFX(SX_KICK, 9),
    AT(90), SHAPE(PILLAR, FOE, 60, 120), WAVE(FCHEST, 8, 10), SHAKE(50), SFX(SX_HEAVY, 10),
    AT(112), SHAPE(JET, FCHEST, 60, 180), SHAPE(STORM, FOE, 60, 160), SHAPE(FLOOR, FOE, 60, 170), RING(FOE, 40, 0, 10, 26), DUSTY(FOE, 16, 20), WAVE(FCHEST, 24, 15), MORE(1), GUST(HIM, 200), SHAKE(90), PUSH(14), SFX(SX_THUNDER, 5), SFX(SX_QUAKE, 7), SFX(SX_KO, 9),
    DURING(129, 168, 3, 0), MORE(2),
    SHOW_END };
static void more_mirel(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    if (n == 1) { gust(!w, v3(d.x * .10f, .04f, d.z * .10f)); return; }
    if (n == 2) { part(P_EMBER, v3(at.x + rns() * 1.2f, 2.1f, at.z + rns() * 1.2f), v3(d.x * .01f + rns() * .01f, -.014f, d.z * .01f), 90, .03f, t & 1 ? 0xFCC6 : 0xE2A4); return; }
    const bool e = t < 26; const float r = e ? .5f : .85f; const Vec3 m = v3_lerp(at, o, e ? 0 : .5f);
    for (int i = 0; i < 2; i++) { const float a = t * (e ? .12f : .23f) + i * PI, s = sinf(a) , c = cosf(a); const Vec3 q = v3(m.x + s * r, .15f + .5f * (1 + sinf(t * .11f + i * PI)), m.z + c * r); part(P_EMBER, q, v3(c * .03f, .012f, -s * .03f), 34, .030f, i ? 0xFCC6 : 0xE7FD); puff(v3(q.x, .08f, q.z), v3(c * .03f, .005f, -s * .03f), 18, .10f, 0xBF19); }
}
