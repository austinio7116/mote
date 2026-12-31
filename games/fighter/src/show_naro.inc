/* Naro, Spring Flood: water comes up out of the floor, turns round them and stands higher with every blow; the knee sends up the fountain, the elbow brings it all down */
static const uint8_t SHOW_NARO[] = {
    MIDWAY(6), DURING(0, 26, 1, 0), GATHER(HIM, ME | Y(9), 130), GUST(HIM, 40),
    DURING(0, 26, 2, 1), LIVE, MORE(0), FROZEN,
    AT(4), OR(16), RING(ME, 16, 1, 9, 10),
    AT(26), SHAPE(FLOOR, ME0, 34, 90), WAVE(CHEST, 10, 10), SHAKE(40), SFX(SX_FALL, 10), TAKEN,
    AT(29), SHAPE(BURST, FCHEST, 26, 100),
    K(34, 36), AT(46), OR(70), GROW(25), SHAPE(JET, FHEAD, 24, 90),
    AT(58), GROW(25), SHAPE(WHEEL, FHEAD, 24, 90),
    AT(46), OR(58), OR(70), GROW2(40), WAVE(FHEAD, 7, 6), GROW(6), RING(MID, 12, 1, 10, 13), MORE(1), GROW(100), SHAKE(30), SFX(SX_HEAVY, 7),
    AT(34), SHAPE(STORM, MID, 50, 62),
    DURING(33, 108, 1, 0), GUST(IT, 30), MORE(2),
    AT(86), SHAPE(PILLAR, FOE, 44, 125), SHAPE(FLOOR, FOE, 40, 110), CRACK(FOE, 14), RING(FOE, 26, 0, 10, 20), WAVE(FCHEST, 12, 10), SHAKE(60), SFX(SX_QUAKE, 9),
    AT(112), SHAPE(FLOOR, FOE, 60, 180), SHAPE(PILLAR, FOE, 54, 140), CRACK(FOE, 26), RING(FOE, 40, 0, 10, 28), RING(FOE, 16, 2, 10, 19), WAVE(FOE | Y(5), 19, 12), SHAKE(90), PUSH(12), SFX(SX_QUAKE, 10), SFX(SX_FALL, 10), SFX(SX_KO, 8),
    DURING(119, 158, 1, 0), MORE(3),
    AT(128), STEAMY(FOE, 12, 15),
    SHOW_END };
static void more_naro(int w, int t, int n) {
    const Vec3 at = S_.at, o = S_.o, d = S_.d; (void)at; (void)o; (void)d; (void)w; (void)t;
    const Vec3 mid = S_.mid; if (n == 0) { const float a = t * .7f; part(P_DROP, v3(at.x + sinf(a) * .8f, .05f, at.z + cosf(a) * .8f), v3(-sinf(a) * .012f, .06f + rnf() * .03f, -cosf(a) * .012f), 34, .025f, COL[3][t >> 1 & 1]); }
    else if (n == 1) { const Vec3 c = S_.f->at[B_HEAD]; drops(c, v3_add(d, v3(0, .4f, 0)), 12, .06f); for (int i = 0; i < 12; i++) part(P_DROP, c, v3_add(v3_scale(d, .03f + rnf() * .06f), ball(.06f)), 34, .03f, COL[3][i & 1]); }
    else if (n == 2) { const float a = t * .42f, r = 1.25f; const Vec3 p = v3(mid.x + sinf(a) * r, .06f, mid.z + cosf(a) * r); part(P_DROP, p, v3(cosf(a) * .05f, .07f + rnf() * .05f, -sinf(a) * .05f), 40, .03f, COL[3][t & 1]); if (t % 3 == 0) flame(w, v3(p.x, .1f, p.z), v3(cosf(a) * .04f, .05f, -sinf(a) * .04f), 20, .22f); }
    else for (int i = 0; i < 2; i++) part(P_DROP, v3(o.x + rns() * 1.8f, 3.0f, o.z + rns() * 1.8f), v3(0, -.05f, 0), 46, .02f, COL[3][1 + (i & 1)]);      /* what went up rains down */
}
