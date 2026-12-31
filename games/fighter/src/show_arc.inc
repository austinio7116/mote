/* Ilve: lightning from above into her hands, then into the other */
static const uint8_t SHOW_ARC[] = {
    DURING(0, 30, 1, 0), GATHER(HIM, CHEST, 120), MORE(0), FROZEN,
    AT(29), RING(ME, 20, 1, 10, 20), WAVE(CHEST, 12, 10), STEAMY(ME, 6, 6), MORE(1), TAKEN,
    AT(42), OR(54), OR(68), SHAPE(BURST, FCHEST, 20, 125),
    AT(84), SHAPE(WHEEL, FCHEST, 20, 125),
    AT(42), OR(54), OR(68), OR(84), MORE(2), CRACK(FOE, 9), WAVE(FCHEST, 7, 7), SFX(SX_ZAP, 10),
    AT(58), SHAPE(STORM, FOE, 56, 100),
    DURING(89, 111, 1, 0), GATHER(IT, FCHEST, 1), SHAKEMAX(16), MORE(3),
    AT(113), SHAPE(PILLAR, FOE, 56, 150), SHAPE(FLOOR, FOE, 56, 170), WAVE(FOE | Y(9), 17, 12), SHAKE(70), SFX(SX_THUNDER, 8),
    AT(112), SHAPE(PILLAR, FOE, 30, 100), CRACK(FOE, 26), RING(FOE, 30, 0, 10, 28), RING(FOE, 12, 2, 10, 19), CHIPPED(FOE, 14, 14), WAVE(FOE | Y(9), 19, 12), SHAKE(90), PUSH(12), SFX(SX_THUNDER, 10),
    AT(126), STEAMY(FOE, 16, 14),
    SHOW_END };
static void more_arc(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    if (n == 0) { gust(w, v3(rns() * .004f, .003f, rns() * .004f)); if (g_tick % 3 == 0) { const Vec3 q = ball(.9f); bolt(w, v3(at.x + q.x + cam.F.x * .8f, 2.8f + q.y * .5f, at.z + q.z + cam.F.z * .8f), v3_mad(S_.b->at[g_tick & 1 ? B_HANDL : B_HANDR], cam.F, .45f), 6, .10f); } }      /* behind her, so that her face stays free */
    else if (n == 1) for (int i = 0; i < 6; i++) { const float a = i * PI / 3; bolt(w, v3(at.x, .05f, at.z), v3(at.x + sinf(a) * 1.4f, .04f, at.z + cosf(a) * 1.4f), 14, .09f); }
    else if (n == 2) bolt(w, v3(o.x + rns() * .6f, 4.4f, o.z + rns() * .6f), S_.c, 9, .16f);
    else if (t & 1) { const Vec3 q = ball(1.3f); bolt(w, v3(o.x + q.x, 3.4f, o.z + q.z), S_.c, 5, .16f); }
}
