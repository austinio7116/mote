/* ------------------------------------------------------- the Cinder Viper ------
 * It winds through the hot air of the underworld. It draws its blade back and sweeps low: a burning crescent flies off along
 * the ground (jump it) and the Viper hangs low, open to you. Coiled up, it shoots through the air in a wave: embers mark where
 * it will come down, stand between them. Burning in its second form, it spits fire on the ground and small serpents. */
enum { VI_FLY = 1, VI_WIND, VI_SWEEP, VI_TO, VI_COIL, VI_RUSH, VI_LOW, VI_SPIT };
#define WAVE_L 78.0f                                                /* from one low place to the next */
#define WAVE_N 1.5f
static float wave_y(float base, float d) { return base - 22 - 21 * (1 - cosf((d / WAVE_L - 0.5f) * 6.2831853f)); }
static void viper_ai(Enemy *e, float dt) {
    float px, py; npc_nearest(e->x, e->y, &px, &py);
    float dx = px - e->x; int f2 = e->phase, s = e->back ? -1 : 1; float slow = e->slow_t > 0 ? 0.8f : 1.0f;
    e->t += dt;
    if (py / TILE < ROW_HELL - 4) e->stuck += dt; else e->stuck = 0;
    if (e->stuck > 7 && e->st != S_DIE && e->st != S_SINK) go(e, S_SINK);
    switch (e->st) {
    case S_RISE: beat(e, 6, dt); turn(e, dx); glide(e, px + s * 42, py - 44, 170, dt); if (e->t > 1.7f) go(e, VI_FLY); break;
    case VI_FLY: {
        beat(e, f2 ? 6 : 4.5f, dt); turn(e, dx); glide(e, mote_clampf(px + s * 42, 40, WCOLS * TILE - 40), py - 42 + 6 * sinf(e->walk), (f2 ? 140 : 110) * slow, dt);
        if (e->t < (f2 ? 0.75f : 1.1f) || fabsf(dx) > 80) break;
        int k = e->plan++ % 4;
        if (f2 && k == 2) go(e, VI_SPIT); else if (k == 1 || k == 3) go(e, VI_TO); else go(e, VI_WIND);
        break;
    }
    case VI_WIND: {                                                 /* it comes down to you with the blade drawn back */
        e->pose = P_WIND; if (e->t < 0.4f) { turn(e, dx); int g = ground_near((int)px, (int)py, 10, 40); e->ax = px + s * 55; e->ay = (g < 0 ? py : g) - 29.0f; }
        glide(e, e->ax, e->ay, 190, dt); if (e->t > (f2 ? 0.8f : 0.95f)) { e->y = e->ay; e->vx = e->vy = 0; go(e, VI_SWEEP); }
        break;
    }
    case VI_SWEEP: e->pose = P_STRIKE; if (e->t > (f2 ? 1.2f : 1.5f)) { e->back ^= 1; go(e, VI_FLY); } break;      /* low, and open */
    case VI_TO: {                                                   /* to where the wave begins; then it stands still, so that both screens agree on the wave */
        beat(e, 8, dt); turn(e, dx); if (e->t < 0.3f) { int g = ground_near((int)px, (int)py, 10, 40); e->ax = (floorf((px + s * 56) / 8) + 0.5f) * 8; e->ay = (g < 0 ? py : g); }
        glide(e, e->ax, wave_y(e->ay, 0), 190, dt);
        if (e->t > 0.3f && (fabsf(e->x - e->ax) + fabsf(e->y - wave_y(e->ay, 0)) < 6 || e->t > 1.6f)) { e->x = e->ax; e->y = wave_y(e->ay, 0); e->vx = e->vy = 0; e->facing = (int8_t)-s; go(e, VI_COIL); }
        break;
    }
    case VI_COIL: e->pose = P_FIVE; if (e->t > (f2 ? 1.05f : 1.25f)) { e->walk = 0; go(e, VI_RUSH); npc_roar(0.5f); } break;
    case VI_RUSH:
        e->pose = P_SIX; e->walk += (f2 ? 165 : 145) * slow * dt; if (e->walk > WAVE_L * WAVE_N) e->walk = WAVE_L * WAVE_N;
        e->x = e->ax + e->facing * e->walk; e->y = wave_y(e->ay, e->walk);
        if (e->walk >= WAVE_L * WAVE_N) { e->y = e->ay - 28; e->walk = 0; go(e, VI_LOW); }
        break;
    case VI_LOW: beat(e, 3, dt); turn(e, dx); if (e->t > (f2 ? 1.5f : 1.9f)) { e->back = px < e->x ? 0 : 1; go(e, VI_FLY); } break;      /* out of breath, low above the ground */
    case VI_SPIT:
        e->pose = P_SPIT; e->vx = e->vy = 0; if (e->t < 0.4f) turn(e, dx);
        if (e->t > 0.8f && e->t - dt <= 0.8f && count_kind(E_SNAKE) < 2) { npc_spawn_at(E_SNAKE, e->x + e->facing * 22, e->y); smoke(e->x + e->facing * 22, e->y, 6); }
        if (e->t > 1.3f) go(e, VI_FLY);
        break;
    case S_SINK: beat(e, 9, dt); e->y += 90 * dt; if (e->t > 1.6f) { npc_boss_leaves(e); return; } break;
    case S_DIE:                                                     /* burnt out */
        e->pose = P_END; if (!world_solid_px((int)e->x, (int)e->y + 29)) e->y += 45 * dt;
        if (mote_rand() % 3 == 0) { part_burst(e->x + mote_randf(-20, 20), e->y + mote_randf(-22, 22), GLOW(rgb(255, 150, 40)), 5, 80); g_shake = 0.1f; }
        if (e->t > 1.6f) { npc_boss_dead(e); return; }
        break;
    }
    if (f2 && e->pose < P_FORM2) e->pose += P_FORM2;
}
static void fire_under(float x, float y, int side) {
    for (int k = 0; k < 2; k++) { int g = ground_near((int)x + k * side * 40, (int)y, 14, 40); if (g >= 0) haz_new(HZ_FIRE, x + k * side * 40, g, 1); }
}
static void viper_show(Enemy *e, int p, int q, int changed, float dt) {
    if (changed) {
        if (q == P_WIND) audio_sfx(SFX_SWING, 0.6f);
        if (q == P_STRIKE) { audio_sfx(SFX_SWING, 1.0f); audio_sfx(SFX_SHOOT, 0.8f); haz_new(HZ_CRESC, e->x + e->facing * 12, e->y + 23, e->facing); }
        if (q == P_FIVE) npc_roar(0.4f);
        if (p == P_SPIT) npc_roar(0.6f);
    }
    if (q == P_FIVE && e->pt > 0.25f && e->pt - dt <= 0.25f) {      /* where it will come down */
        float x0 = (floorf(e->x / 8) + 0.5f) * 8, base = e->y + 22 + 42;
        for (int k = 0; k < 2; k++) { float x = x0 + e->facing * WAVE_L * (k + 0.5f); int g = ground_near((int)x, (int)base, 20, 24); Haz *h = haz_new(e->phase ? HZ_FIRE : HZ_MARK, x, g < 0 ? base : g, 1); if (h && e->phase) h->t = -0.9f - k * 0.45f; }
    }
    if (p == P_SPIT && e->pt > 0.4f && e->pt - dt <= 0.4f) { float x, y; fire_under(g_pl.x, g_pl.y, e->facing); if (net_peer_pos(&x, &y) && fabsf(x - g_pl.x) > 24) fire_under(x, y, e->facing); audio_sfx(SFX_SHOOT, 0.8f); }
    if (e->hp <= 0) return;
    if (q == P_STRIKE && e->pt < 0.2f && touch_me(e->x + e->facing * 20, e->y + 14, 16, 16)) hurt_me(30, e->x);
    else if (q == P_SIX && touch_me(e->x, e->y, 9, 16)) hurt_me(28, e->x);
}
