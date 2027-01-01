/* MotoKart 2: one challenge for each circuit. Each asks for one thing within a time; the time earns gold, silver or bronze. */
static struct { uint8_t kind, n, t[3]; } CH[16] = {         /* seconds for gold, silver, bronze */
    { CH_POP, 12, { 40, 55, 80 } }, { CH_HIT, 4, { 28, 45, 70 } }, { CH_TRICK, 5, { 45, 60, 90 } }, { CH_SLIDE, 15, { 24, 34, 50 } },
    { CH_CLEAN, 1, { 36, 40, 48 } }, { CH_TRICK, 5, { 60, 78, 100 } }, { CH_LEAD, 1, { 34, 48, 70 } }, { CH_SLIDE, 14, { 36, 50, 75 } },
    { CH_TRICK, 6, { 50, 65, 90 } }, { CH_POP, 14, { 42, 55, 80 } }, { CH_CLEAN, 1, { 35, 39, 46 } }, { CH_HIT, 5, { 22, 35, 55 } },
    { CH_LEAD, 1, { 30, 45, 65 } }, { CH_POP, 14, { 36, 50, 75 } }, { CH_HIT, 5, { 28, 42, 65 } }, { CH_TRICK, 6, { 44, 58, 80 } } };
#define NBAL 16
static struct { int16_t seg; float lat; uint8_t on; } s_bal[NBAL]; static float g_chn; static int g_chres; static const char *g_chwhy;      /* how much is done; the medal, 0: failed */
/* the last six drivers are won by playing */
static int medals(int best) { int n = 0; for (int i = 0; i < 16; i++) n += s_keep.chal[i] && s_keep.chal[i] <= best; return n; }
static uint8_t *trophy(int d, int c) { return d == 3 ? &s_keep.cupm[c] : &s_keep.cup[d][c]; }
static int cup_place(int c) { int b = 0; for (int d = 0; d < 4; d++) { const int t = *trophy(d, c); if (t && (!b || t < b)) b = t; } return b; }      /* the best place over all difficulties, 0: none yet */
static const char *const WINBY[6] = { "GET 3 MEDALS", "GET BREEZE TROPHY", "GET SKYLINE TROPHY", "GET EMBER TROPHY", "GET 6 GOLD MEDALS", "GET 8 MEDALS" };
static int drv_open(int d) {
#ifdef MOTE_HOST
    if (getenv("MK_DRV")) return 1;
#endif
    switch (d) { case 6: return medals(3) >= 3; case 7: return cup_place(0) > 0; case 8: return cup_place(2) > 0; case 9: return cup_place(1) > 0; case 10: return medals(1) >= 6; case 11: return medals(3) >= 8; } return 1;
}
static int drv_mask(void) { int m = 0; for (int d = 0; d < NDRV; d++) m |= drv_open(d) << d; return m; }
static int g_newdrv; static void new_driver(int had) { g_newdrv = 0; const int m = drv_mask() & ~had; for (int d = 0; d < NDRV; d++) if (m >> d & 1) g_newdrv = d; }      /* who has just been won, 0: nobody */
static int chal_on(void) { return g_mode == MODE_CHAL && !g_link; }
static int chal_kind(int k) { return chal_on() && CH[g_map_sel].kind == k; }
static void chal_goal(char *o) {
    static const char *const T[6] = { "POP 00 BALLOONS", "LAND 0 TRICKS", "SLIDE FOR 00 S", "HIT 0 KARTS", "TAKE THE LEAD", "ONE CLEAN LAP" }; const int k = CH[g_map_sel].kind, n = CH[g_map_sel].n; strcpy(o, T[k]); for (int i = 0; o[i]; i++) if (o[i] == '0') { if (o[i + 1] == '0') { o[i] = (char)('0' + n / 10); o[i + 1] = (char)('0' + n % 10); } else o[i] = (char)('0' + n % 10); break; }
}
static void chal_start(void) {
    const int k = CH[g_map_sel].kind, n = CH[g_map_sel].n; g_chn = 0; g_chres = 0; g_chwhy = "OUT OF TIME"; g_nk = k == CH_HIT || k == CH_LEAD ? NKART : 1; memset(s_bal, 0, sizeof s_bal);
    for (int i = 0; i < NBOX; i++) { box[i].active = 0; box[i].respawn = 1e9f; }
    if (k == CH_POP) for (int i = 0; i < n; i++) { int s = (i * 2 + 1) * g_ns / (n * 2); for (int q = 0; q < 30 && (sg[s].kind == K_GAP || sg[s].pad || sg[nx(s)].kind == K_GAP || sg[pv(s)].kind == K_GAP); q++) s = nx(s); s_bal[i].seg = (int16_t)s; s_bal[i].lat = sinf(i * 2.4f + 1) * fmaxf(0, sg[s].w - 1.8f); s_bal[i].on = 1; }
    if (g_nk > 1) for (int i = 1; i < g_nk; i++) {                /* the others are out on the circuit already: all round it, or in a group well ahead */
        Kart *o = &kart[i]; int s = k == CH_HIT ? i * g_ns / g_nk : g_ns / 10 + i * 3; for (int q = 0; q < 60; q++) { int bad = 0; for (int a = -2; a < 14; a++) bad |= sg[seg_go(s, a, 0)].kind == K_GAP; if (!bad) break; s = nx(s); } o->seg = s; o->pos = track_point(s, (i & 1 ? 1 : -1) * fminf(1.2f, sg[s].w - 1.5f)); o->yaw = atan2f(sg[s].f.x, sg[s].f.z); o->prog = sg[s].cum / t_total; o->half = o->prog > .5f; kart_ground(o, s); }
    else { kart[0].pos = sg[kart[0].seg].c; kart_ground(&kart[0], kart[0].seg); }
}
static void chal_count(float n) { if (g_state == ST_RACE) { const int was = (int)g_chn; g_chn += n; if ((int)g_chn != was && !chal_kind(CH_SLIDE)) { snd(S_BOX, 1); mote->rumble(.25f, 60); } } }
static void chal_fail(const char *why) { if (g_state == ST_RACE && chal_kind(CH_CLEAN) && g_racetime > .5f) { g_chwhy = why; g_chn = -1; } }
static int chal_run(float dt) {                                   /* 1 when it is over */
    const int k = CH[g_map_sel].kind; Kart *p = &kart[0];
    if (k == CH_POP) for (int i = 0; i < NBAL; i++) if (s_bal[i].on) { Vec3 b = track_point(s_bal[i].seg, s_bal[i].lat); if (flatd(b, p->pos) < 1.75f && fabsf(b.y - p->pos.y) < 2.5f) { s_bal[i].on = 0; b.y += 1.1f; burst(b, 16, MOTE_RGB565(255, 220, 90), MOTE_RGB565(250, 110, 100), 5); chal_count(1); } }
    if (k == CH_SLIDE && p->drifting && !p->air && p->speed > 7) chal_count(dt);
    if (k == CH_HIT && p->item == ITEM_NONE && p->item_cooldown <= 0 && p->spin <= 0) { p->item = ITEM_PLANE; p->left = 1; p->item_cooldown = 1.0f; }
    if (k == CH_LEAD && p->item == ITEM_NONE && p->item_cooldown <= 0 && p->boost <= 0 && p->spin <= 0) { p->item = ITEM_FIZZ; p->left = 1; p->item_cooldown = 1.0f; }      /* a new can as soon as the last has run out */
    if (k == CH_LEAD && p->place == 1 && g_racetime > 3) g_chn = 1;
    const int done = g_chn >= CH[g_map_sel].n; if (!done && g_chn >= 0 && g_racetime < CH[g_map_sel].t[2]) return 0;
    const int had = drv_mask(); if (done) { g_chres = g_racetime < CH[g_map_sel].t[0] ? 1 : g_racetime < CH[g_map_sel].t[1] ? 2 : 3; const uint16_t cs = (uint16_t)(g_racetime * 100); if (!s_keep.chtime[g_map_sel] || cs < s_keep.chtime[g_map_sel]) { s_keep.chtime[g_map_sel] = cs; s_keep.chal[g_map_sel] = (uint8_t)g_chres; } }
    new_driver(had); return 1;
}
static void chal_draw(void) {
    static const uint16_t BC[4] = { MOTE_RGB565(255, 92, 84), MOTE_RGB565(255, 208, 70), MOTE_RGB565(84, 206, 120), MOTE_RGB565(92, 164, 255) };
    if (chal_kind(CH_POP)) for (int i = 0; i < NBAL; i++) if (s_bal[i].on) { Vec3 b = track_point(s_bal[i].seg, s_bal[i].lat); if (!in_view(b, 90, 2)) continue; Vec3 g = b; g.y += .03f; mote->scene_add_shadow(g, .5f, .5f); mote_model_draw_ex(mote, &weight, b, m3_identity(), 1); b.y += 1.75f; b.x += .06f * sinf(g_racetime * 1.7f + i); mote_model_draw_palette(mote, &balloon, b, m3_identity(), 2.3f, &BC[i & 3], 1); }
}
