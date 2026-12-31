/* Orem, The Seventh Well: one open hand on the other's brow and he stands still; Orem kneels and lays his hand on the ground, and the desert comes: a wall of sand turns round the other, higher and higher; he claps his hands once, and all of it falls */
static const uint8_t SHOW_OREM[] = {
    FROZEN, AT(54), MORE(0), TAKEN,
    AT(30), SHAPE(BURST, FHEAD, 20, 35), SFX(SX_PARRY, 8),
    AT(54), SHAPE(FLOOR, FOE, 60, 100), CRACK(FOE, 12), SFX(SX_QUAKE, 8), SHAKE(40),
    K(54, 58), DURING(55, 112, 1, 0), MORE(1), GROW(250), SHAKEMAX(15), LIGHT(HIM, FOE, 6),
    DURING(55, 112, 14, 0), GROW(50), SHAPE(PILLAR, FOE, 30, 80), AT(60), OR(76), OR(92), GROW(30), SFX(SX_SWINGBIG, 7),
    AT(112), SHAPE(BURST, HANDS, 20, 50), SHAPE(STORM, FOE, 56, 135), SHAPE(FLOOR, FOE, 66, 190), CRACK(FOE, 24), RING(FOE, 42, 0, 10, 26), RING(FOE, 16, 1, 10, 18), DUSTY(FOE, 26, 20), CHIPPED(FOE, 10, 12), WAVE(FCHEST, 22, 13), SHAKE(100), PUSH(12), SFX(SX_QUAKE, 10), SFX(SX_THUNDER, 6), SFX(SX_KO, 8), MORE(2),
    DURING(147, 172, 1, 0), MORE(3),
    SHOW_END };
static void more_orem(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    const float k = (t - 54) / 58.0f; const int m = n == 1 ? 5 : n == 2 ? 26 : 0;
    if (n == 0) { if (!S_.taken) { shape(w, SH_FLOOR, v3(at.x, 0, at.z), d, 34, .7f); sfx(SX_WALL, .8f); } return; }
    if (n == 2) gust(!w, v3(0, -.06f, 0));
    for (int i = 0; i < m; i++) {      /* the wall: sheets of sand that lie on one round and climb; at the end they fall */
        const float a = n == 1 ? t * .19f + i * 1.2566f : i * 2.4f, r = n == 1 ? 1.05f - .30f * k : .3f + .8f * rnf(), s = sinf(a), c = cosf(a); const Vec3 p = v3(o.x + s * r, .1f + rnf() * 2.1f * k, o.z + c * r);
        puff(p, n == 1 ? v3(c * .09f, .014f, -s * .09f) : v3(0, -.05f - rnf() * .05f, 0), 20 + rnf() * 14, .20f + .16f * k, i & 1 ? 0xD52A : 0xB427); if (n == 1) part(P_CHIP, p, v3(c * .11f, .02f + rnf() * .02f, -s * .11f), 30, .02f + .02f * rnf(), 0xFF14); }
    if (n == 3) part(P_CHIP, v3_add(b->at[B_HANDL], ball(.03f)), v3(rns() * .004f, -.01f, rns() * .004f), 34, .018f, t & 1 ? 0xFF14 : 0xDDAC);      /* the last of it runs out of his hand */
}
