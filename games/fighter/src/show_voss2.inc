/* The second form, There Is No Morning: four rakes, then it stands back, breast torn open, and draws in all the light there is; then lets it out */
static const uint8_t SHOW_VOSS2[] = {
    FROZEN, AT(14), SHAPE(FLOOR, ME0, 40, 90), SFX(SX_BURN, 8), TAKEN,
    AT(28), SHAPE(JET, FCHEST, 24, 75), SFX(SX_HEAVY, 10), AT(46), OR(56), OR(66), SHAPE(WHEEL, FCHEST, 24, 75), SFX(SX_PUNCH, 10), OR(28), SHAKE(40),
    K(74, 37), DURING(75, 111, 1, 0), MORE(0), LIGHT(HIM, CHEST, 10), GROW(250), SHAKEMAX(25),
    DURING(75, 111, 12, 0), GROW(60), SHAPE(BURST, CHEST, 22, 50), GROW(50), SFX(SX_BURN, 5),
    AT(112), SHAPE(JET, CHEST, 60, 210), SHAPE(PILLAR, FOE, 60, 160), SHAPE(FLOOR, FOE, 66, 190), CRACK(FOE, 28), RING(FOE, 45, 0, 10, 30), RING(FOE, 20, 1, 10, 20), CHIPPED(FOE, 14, 18), WAVE(FCHEST, 30, 16), MORE(1), SHAKE(130), PUSH(16), SFX(SX_THUNDER, 10), SFX(SX_QUAKE, 10), SFX(SX_KO, 10),
    SHOW_END };
static void more_voss2(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; const Body *b = S_.b; (void)at; (void)o; (void)d; (void)b; (void)w; (void)t;
    const float k = n ? 1.6f : (74 - t) / 37.0f; if (!n) night_in(w, b->at[B_CHEST], v3_mad(b->at[B_CHEST], d, .4f), 1.6f + .6f * k);
    gust(!w, v3(d.x * .05f * k, n ? .06f : .01f, d.z * .05f * k));
}
