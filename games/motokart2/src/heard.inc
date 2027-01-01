/* MotoKart 2: what a race sounds like: the engines, the tyres, the place. The game's side of sound.inc. */
#ifdef MOTE_HOST
static int race_auto(void) { return getenv("MOTE_KART_AUTO") != NULL; }
#else
static int race_auto(void) { return 0; }
#endif
/* the ground under the wheels: which recording, and how loud */
static int ground_sound(const Kart *k, float *g) {
    static const uint8_t M[18] = { 0, B_GRAVEL, B_SNOW, B_BOARDS, B_GRAVEL, B_METAL, B_SNOW, B_GRAVEL, B_METAL, 0, B_SAND, B_WATER, B_GRASS, B_GRAVEL, B_GRASS, 0, B_BOARDS, 0 };      /* as the surfaces are listed in track.inc; tarmac and flat stone are silent under the engine */
    const Vec3 d = v3_sub(k->pos, sg[k->seg].c); const float lat = v3_dot(d, sg[k->seg].r), w = sg[k->seg].w; *g = 1;
    if (lat < wash_at(k->seg, s_flow * .25f)) return B_WATER; if (fabsf(lat) > w + .6f) return g_map->land == LD_SNOW ? B_SNOW : g_map->land == LD_GRASS || g_map->land == LD_SWAMP ? B_GRASS : g_map->props == PR_DESERT || g_map->props == PR_PIER || g_map->props == PR_REEF ? B_SAND : B_GRAVEL;
    if (fabsf(lat) > w - .7f && !battle_on() && M[sg[k->seg].mat] == 0) { *g = 1.5f; return B_METAL; }      /* the blocks of the kerb */
    const int m = M[sg[k->seg].mat]; if (sg[k->seg].mat == RD_COBBLE) *g = .6f; return m;
}
/* the place you are in: things that move there, and now and then a sound from nearby (never at regular times) */
static void place_heard(float dt) {
    const Vec3 P = kart[0].pos; const float hz = flatd(P, sg[s_haz0].c); static float far_, wait; static int was_map = -1;
    if (was_map != g_map_sel || g_racetime < .1f) { was_map = g_map_sel; far_ = 5 + 6 * srnd01(); wait = 0; }
    static const struct { uint8_t props, id; float gain, semi, far; } AMB[] = { { PR_FOREST, S_OWL, 1, 0, .1f }, { PR_PIER, S_GULL, .9f, 0, 0 }, { PR_DESERT, S_EAGLE, 1, 0, 0 }, { PR_EMBER, S_LAVA, 1, 0, 0 }, { PR_SQUARE, S_CHURCH, .7f, 0, .1f }, { PR_RINK, S_SKATE, .8f, 0, .1f }, { PR_DAM, S_GULL, .5f, -2, .4f }, { PR_MARSH, S_OWL, .8f, 2, .2f } };
    if ((far_ -= dt) <= 0) { far_ = 13 + 14 * srnd01(); for (unsigned i = 0; i < sizeof AMB / sizeof *AMB; i++) if (AMB[i].props == g_map->props) { snd_at(AMB[i].id, AMB[i].gain, AMB[i].semi, AMB[i].far); if (AMB[i].id == S_CHURCH) for (int n = 1; n < 3; n++) snd_later(S_CHURCH, .7f, 0, 1.5f * n); } }
    #define EACH(T, OFF) (floorf(g_racetime / (T) - (OFF)) != floorf((g_racetime - dt) / (T) - (OFF)))
    wait -= dt;
    switch (g_map->props) {
    case PR_LANTERN: if (hz < 45 && EACH(8.4f, 0)) { const float g = .8f * (1 - hz / 60); snd_at(S_DRUM, g, 0, hz / 90); snd_later(S_DRUM, g * .6f, 3, .34f); snd_later(S_DRUM, g * .6f, 3, .52f); snd_later(S_DRUM, g, 0, .76f); } break;      /* the dragon's drum: long, short, short, long */
    case PR_MARSH: if (hz < 40 && EACH(FROG_T, .60f)) snd_at(S_FROG, .9f * (1 - hz / 55), -2, hz / 60); break;
    case PR_FARM: for (int n = 0; n < s_nthing && wait <= 0; n++) if (s_thing[n].m == &cow && flatd(P, s_thing[n].p) < 22) { snd(S_COW, .9f); wait = 14; }
        for (int n = 0; n < 4; n++) { Haz h, o; hazard(n, g_racetime, &h); hazard(n, g_racetime - dt, &o); const float d = flatd(P, h.p); static float hay; hay -= dt * .25f; if (d < 20 && h.on && o.on && hay <= 0 && floorf(h.a * .87f) != floorf(o.a * .87f)) hay = 1.6f + srnd01(), snd_at(S_LAND, .7f * (1 - d / 30), -4, .3f + d / 40); } break;      /* the bales come down */
    case PR_MOON: { const float a = rocket_up(g_racetime), o = rocket_up(g_racetime - dt); static float w; w -= dt; for (int n = 0; n < s_nthing; n++) if (s_thing[n].kind == TH_LAUNCH) { const float d = flatd(P, s_thing[n].p); if (a > .05f && o <= .05f && a > o && d < 90) snd_at(S_ROCKET, 1.1f * (1 - d / 110), 0, d / 140);
        if (a > .05f && w <= 0 && d < 90) { w = .06f; Vec3 p = s_thing[n].p; p.y += a - .6f; part(PT_SPARK, p, v3(prnd() * 2.5f, -9 - 4 * frand(), prnd() * 2.5f), .45f, .9f, n & 1 ? MOTE_RGB565(255, 214, 110) : MOTE_RGB565(255, 150, 60), 0); part(PT_PUFF, v3(p.x, s_thing[n].p.y + fminf(a, 3) * .5f, p.z), v3(prnd() * 7, .6f, prnd() * 7), .9f, 1.5f, 0, 2); } } break; }
    case PR_GEAR: for (int n = 0; n < 3; n++) { Haz h, o; hazard(n, g_racetime, &h); hazard(n, g_racetime - dt, &o); const float d = flatd(P, h.p); if (d < 26 && (h.a > 0) != (o.a > 0) && wait <= 0) { snd_at(S_CLUNK, .9f * (1 - d / 30), -2, d / 40); wait = .8f; } } break;
    case PR_RIDGE: for (int n = 0; n < 6; n++) { Haz h, o; hazard(n, g_racetime, &h); hazard(n, g_racetime - dt, &o); const float d = flatd(P, h.p); if (d < 60 && h.on && !o.on) { if (wait <= 0 && d < 40) { snd_at(S_THUNDER, 1.1f * (1 - d / 60), 0, d / 60); wait = 4 + 3 * srnd01(); } Vec3 p = h.p; p.y += .3f; burst(p, 16, MOTE_RGB565(255, 255, 250), MOTE_RGB565(255, 220, 120), 7); if (d < 14) mote->rumble(.5f, 160); } }
        if (sg[kart[0].seg].kind == K_BRIDGE) { static float w; w -= dt; const Seg *S = &sg[kart[0].seg]; if (w <= 0) { w = .10f; part(PT_PUFF, v3_add(kart[0].pos, v3_add(v3_scale(S->r, -5), v3_add(v3_scale(S->f, 2 + 5 * (prnd() + 1)), v3(0, .7f + prnd() * .5f, 0)))), v3_scale(S->r, 9 + 5 * gust(g_racetime)), .9f, .5f, 0, 2); } } break;
    case PR_REEF: if (wait <= 0 && flatd(P, sg[cp_seg(14.3f)].c) < 12) { snd(S_WHALE, 1); wait = 10; } break;
    case PR_SNOW: case PR_QUARRY: { Haz h; if (wait <= 0 && hazard(0, g_racetime, &h)) { const Vec3 d = v3_sub(h.p, P); const float f = d.x * sinf(kart[0].yaw) + d.z * cosf(kart[0].yaw); if (f > 5 && f < 34 && fabsf(d.x * cosf(kart[0].yaw) - d.z * sinf(kart[0].yaw)) < 9) { snd_at(S_TRUCKS, 1, 0, f / 60); wait = 11; } } break; }
    case PR_ROOF: { const float a = tram_at(g_racetime, 0), p = tram_at(g_racetime - dt, 0); if (hz < 45 && p < -58 && a >= -58) snd_at(S_TRAM, 1 - hz / 90, 0, hz / 90); break; }
    case PR_LIBRARY: if (s_cat >= 0 && hz < 45) { if (EACH(PAW_T, .30f)) snd_at(S_CAT, .9f, 0, hz / 90); if (EACH(PAW_T, .54f)) { snd_at(S_LAND, 1 - hz / 80, -5, .5f); if (hz < 12) mote->rumble(.4f, 90); } } break;
    }
}

static float voice_of(const Kart *k) { return powf(DR(k)->kg, -.32f); }      /* a light driver's engine sits higher, a heavy one's lower */
static void race_heard(float dt, int going) {
    const Kart *k = &kart[0]; const float sp = fabsf(k->speed) / KMAX_ROAD; static float rev, load, was; const int gas = going ? (mote_pressed(mote->input(), MOTE_BTN_A) || g_state == ST_FINISH || (race_auto() && sp > was - .002f)) || k->boost > 0 : mote_pressed(mote->input(), MOTE_BTN_A);
    float r = going ? .06f * gas + .94f * powf(mote_clampf(sp, 0, 1.4f), .85f) : gas ? .55f : 0; if (k->boost > 0) r += .10f; if (k->air) r += .10f; if (k->spin > 0) r *= .6f; rev += (r - rev) * (1 - expf(-dt * (going ? 9 : 5)));
    const float push = (sp - was) / (dt + 1e-4f); was = sp; load += (mote_clampf((k->boost > 0 ? 1 : gas ? .62f : .05f) + push * .5f, 0, 1) * (k->air ? .5f : 1) - load) * (1 - expf(-dt * 10));
    static float drift; drift += (srnd01() - .5f) * dt * .9f; drift *= 1 - dt; const float hold = g_state == ST_FINISH ? .45f : k->fall > 0 ? .25f : 1;
    s_want[ST_OWN].bank = B_ENGINE; s_want[ST_OWN].rate = (24 + 30 * rev) * voice_of(k) * (1 + drift * .25f); s_want[ST_OWN].bright = .25f + .75f * load; s_want[ST_OWN].gain = (.34f + .26f * mote_clampf(sp, 0, 1) + .26f * load) * hold;
    /* the two nearest others: louder and brighter as they come, higher coming and lower going */
    static int8_t who[NRIVAL] = { -1, -1 }; float d1 = 15, d2 = 15; int a = -1, b = -1; for (int i = 1; i < g_nk; i++) { if (kart[i].fall > 0) continue; const float d = v3_len(v3_sub(kart[i].pos, k->pos)); if (d < d1) { d2 = d1; b = a; d1 = d; a = i; } else if (d < d2) { d2 = d; b = i; } }
    for (int n = 0; n < NRIVAL; n++) { if (who[n] >= g_nk) who[n] = -1; if (who[n] >= 0 && who[n] != a && who[n] != b) { s_want[ST_RIV + n].gain = 0; if (s_st[ST_RIV + n].gain < .02f) who[n] = -1; continue; }
        if (who[n] < 0) { if (a >= 0 && who[n ^ 1] != a) who[n] = (int8_t)a; else if (b >= 0 && who[n ^ 1] != b) who[n] = (int8_t)b; else { s_want[ST_RIV + n].gain = 0; continue; } }
        const Kart *o = &kart[who[n]]; const Vec3 v = v3_sub(o->pos, k->pos); const float d = v3_len(v) + .5f, c = mote_clampf(1 - d / 16, 0, 1), os = fabsf(o->speed) / KMAX_ROAD;
        const float vr = ((sinf(o->yaw) * o->speed - sinf(k->yaw) * k->speed) * v.x + (cosf(o->yaw) * o->speed - cosf(k->yaw) * k->speed) * v.z) / d;      /* how fast it draws away */
        s_want[ST_RIV + n].bank = B_ENGINE; s_want[ST_RIV + n].rate = (24 + 30 * powf(mote_clampf(os, 0, 1.4f), .85f)) * voice_of(o) * (1 - mote_clampf(vr * .022f, -.13f, .13f)); s_want[ST_RIV + n].bright = c; s_want[ST_RIV + n].gain = .8f * c * sqrtf(c) * (going || os > .05f ? 1 : .5f) * hold; }
    /* tyres */
    float gg; const int m = ground_sound(k, &gg); static int8_t wet; const int roll = !k->air && k->fall <= 0 && going && sp > .08f;
    if (m && roll) { s_want[ST_TYRE].bank = (uint8_t)m; s_want[ST_TYRE].rate = .75f + .35f * mote_clampf(sp, 0, 1.3f); s_want[ST_TYRE].bright = .5f + .5f * sp; s_want[ST_TYRE].gain = gg * mote_clampf(sp * 1.2f, 0, 1.1f) * hold; } else s_want[ST_TYRE].gain = 0;
    if (roll && m == B_WATER && !wet && sp > .35f) snd(S_SPLASH, .9f); if (!k->air) wet = m == B_WATER;
    { const int soft = m == B_SNOW || m == B_WATER || m == B_SAND || m == B_GRASS || m == B_GRAVEL; const float c = mote_clampf(k->drift_charge / DRIFT3, 0, 1), g = k->fall > 0 || k->air || !going ? 0 : k->spin > 0 ? .5f * mote_clampf(sp * 2, 0, 1) : k->drifting ? (.35f + .65f * c) * (soft ? .30f : 1) : 0;
      s_want[ST_SLIDE].bank = B_SQUEAL; s_want[ST_SLIDE].gain = g; s_want[ST_SLIDE].rate = .93f + .12f * c; s_want[ST_SLIDE].bright = .35f + .5f * c; }
    /* somebody you have just passed */
    static uint8_t behind; static float said = 0; said -= dt; uint8_t now = 0; for (int i = 1; i < g_nk && i < 8; i++) if (kart[i].place > k->place) now |= (uint8_t)(1 << i);
    if (g_state == ST_RACE && g_racetime > 6 && !battle_on() && !g_link && !chal_on() && said <= 0) for (int i = 1; i < g_nk; i++) if ((now & ~behind) >> i & 1) { const float d = flatd(kart[i].pos, k->pos); if (d < 9) { snd_at(S_TOOT, .9f, (1 / voice_of(&kart[i]) - 1) * -10, d / 30); said = 7; } }
    behind = now; if (going) place_heard(dt);
}
