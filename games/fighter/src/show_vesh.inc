/* Vesh, Nobody There: the ring fills with smoke; she is seen only for the moment of each blow, every time on another side; the last one tears the smoke open */
static const uint8_t SHOW_VESH[] = {
    DURING(0, 26, 1, 0), LIVE, GUST(HIM, 20), MORE(0),
    DURING(0, 255, 1, 0), MORE(1), FROZEN,
    AT(6), SHAPE(FLOOR, ME0, 40, 100), TAKEN,
    AT(28), SHAPE(JET, FCHEST, 26, 90), SHAKE(30),
    AT(38), OR(55), OR(71), OR(90), MORE(2), SFX(SX_SWINGBIG, 8),
    AT(50), SHAPE_TO(BURST, 1, FHEAD, 22, 100), WAVE(FHEAD, 7, 8), SHAKE(35),
    AT(66), SHAPE_TO(WHEEL, 3, FSPINE, 22, 100), WAVE(FSPINE, 7, 8), SHAKE(35),
    AT(84), SHAPE_TO(BURST, 2, FHEAD, 22, 100), WAVE(FHEAD, 7, 8), SHAKE(35),
    DURING(31, 108, 2, 0), MORE(3),
    AT(112), SHAPE(PILLAR, FOE, 58, 135), SHAPE(FLOOR, FOE, 60, 160), SHAPE(BURST, FCHEST, 34, 170), CRACK(FOE, 20), RING(FOE, 40, 3, 10, 27), RING(FOE, 15, 1, 10, 19), WAVE(FOE | Y(10), 22, 13), GUST_BIG(IT, 50), SHAKE(90), PUSH(13), SFX(SX_THUNDER, 8), SFX(SX_KO, 9),
    SHOW_END };
static void more_vesh(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) for (int i = 0; i < 2; i++) { const float a = t * .8f + i * PI; puff(v3(at.x + sinf(a) * .7f, .1f, at.z + cosf(a) * .7f), v3(cosf(a) * .02f, .008f, -sinf(a) * .02f), 40, .26f, 0x39C8); }
    else if (n == 1) act[w].show = !(S_.taken && ((t > 38 && t < 46) || (t > 55 && t < 63) || (t > 71 && t < 80) || (t > 90 && t < 104)));
    else if (n == 2) for (int i = 0; i < 9; i++) puff(v3_add(S_.b->at[B_CHEST], ball(.3f)), v3_add(ball(.02f), v3(0, .006f, 0)), 26 + rnf() * 14, .30f, i & 1 ? 0x2945 : 0x4A8B);
    else { const float a = t * .5f, r = .5f + .7f * rnf(); puff(v3(o.x + sinf(a) * r, .15f + rnf() * 1.3f, o.z + cosf(a) * r), v3(cosf(a) * .025f, .004f, -sinf(a) * .025f), 34, .28f, t & 2 ? 0x2945 : 0x39C8); }
}
