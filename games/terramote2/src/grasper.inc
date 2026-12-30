/* ------------------------------------------------------ the Rift Grasper ------
 * It does not walk: a rift opens in the air beside you and it hangs out of it. It draws its arms back and grabs (step away,
 * then strike while they are stretched), it pushes arms up through the ground under your feet (light warns), and then its
 * rift closes and opens on your other side. Torn open, it sends three arms at once and lumps of itself crawl after you. */
enum { GR_HANG = 1, GR_WIND, GR_GRAB, GR_ARMS, GR_CLOSE };
static void grasper_ai(Enemy *e, float dt) {
    float px, py; npc_nearest(e->x, e->y, &px, &py);
    float dx = px - e->x, ax = fabsf(dx); int f2 = e->phase, c = px_c(px);
    e->t += dt;
    if ((unsigned)c < WCOLS && py / TILE < world_surface_row(c) + 2) e->stuck += dt; else e->stuck = 0;          /* above the ground it has nothing to hold on to */
    if (e->stuck > 7 && e->st != S_DIE && e->st != S_SINK) go(e, S_SINK);
    switch (e->st) {
    case S_RISE:
        e->pose = P_FIVE; e->vx = e->vy = 0;
        if (e->t > 0.95f) { go(e, GR_HANG); e->blows = 0; if (count_kind(E_LUMP) < (f2 ? 2 : 1)) { npc_spawn_at(E_LUMP, e->x, e->y + 8); } }
        break;
    case GR_HANG:
        beat(e, f2 ? 5 : 3.6f, dt); turn(e, dx);
        if (e->t < (f2 ? 0.55f : 0.8f)) break;
        if (ax > 100 || fabsf(py - e->y - 29) > 44 || e->blows >= 3) { go(e, GR_CLOSE); break; }
        e->blows++;
        if (ax < 62 && !((e->plan++ % 3) == 2)) go(e, GR_WIND); else go(e, GR_ARMS);
        break;
    case GR_WIND: e->pose = P_WIND; if (e->t < 0.2f) turn(e, dx); if (e->t > (f2 ? 0.68f : 0.8f)) go(e, GR_GRAB); break;
    case GR_GRAB: e->pose = P_STRIKE; if (e->t > (f2 ? 0.95f : 1.2f)) go(e, GR_HANG); break;      /* the arms are stretched: strike */
    case GR_ARMS: e->pose = f2 ? P_SPIT : P_SIX; if (e->t > (f2 ? 2.3f : 2.5f)) go(e, GR_HANG); break;
    case GR_CLOSE:
        e->pose = P_FIVE;
        if (e->t > 0.75f) { e->back ^= 1; float side = e->back ? -1 : 1; e->x = mote_clampf(px + side * 36, 40, WCOLS * TILE - 40); e->y = py - 29; e->facing = (int8_t)-side; go(e, S_RISE); }
        break;
    case S_SINK: e->pose = P_FIVE; if (e->t > 0.9f) { npc_boss_leaves(e); return; } break;
    case S_DIE:                                                     /* the rift drags it back in */
        e->pose = P_END; if (mote_rand() % 3 == 0) { part_burst(e->x + mote_randf(-20, 20), e->y + mote_randf(-22, 22), GLOW(rgb(152, 236, 68)), 5, 80); g_shake = 0.1f; }
        if (e->t > 1.6f) { npc_boss_dead(e); return; }
        break;
    }
    if (f2 && e->pose < P_FORM2) e->pose += P_FORM2;
}
static void arms_under(float x, float y, int all) {
    for (int k = all ? -1 : 0; k <= (all ? 1 : 0); k++) { int g = ground_near((int)x + k * 34, (int)y, 14, 40); if (g >= 0) haz_new(HZ_ARM, x + k * 34, g, k < 0 ? -1 : 1); }
}
static void grasper_show(Enemy *e, int p, int q, int changed, float dt) {
    if (changed) {
        if (q == P_FIVE) { audio_sfx(SFX_DOOR, 0.9f); audio_sfx(SFX_ROAR, 0.35f); part_burst(e->x - e->facing * 12, e->y, GLOW(rgb(152, 236, 68)), 12, 70); }
        if (q == P_WIND) audio_sfx(SFX_SWING, 0.6f);
        if (q == P_STRIKE) audio_sfx(SFX_SWING, 1.0f);
        if (p == P_SIX || p == P_SPIT || q == P_SIX) npc_roar(0.5f);
    }
    if (q == P_SIX || p == P_SPIT) for (int k = 0; k < (p == P_SPIT ? 2 : 3); k++) {
        float a = p == P_SPIT ? 0.3f + k * 0.95f : 0.3f + k * 0.55f;
        if (e->pt > a && e->pt - dt <= a) { float x, y; arms_under(g_pl.x, g_pl.y, p == P_SPIT); if (net_peer_pos(&x, &y) && fabsf(x - g_pl.x) > 16) arms_under(x, y, 0); }
    }
    if (e->hp <= 0 || q == P_FIVE) return;
    if (q == P_STRIKE && e->pt < 0.24f && touch_me(e->x + e->facing * 20, e->y + 8, 17, 22)) hurt_me(34, e->x);
    else if (q < P_WIND && touch_me(e->x - e->facing * 6, e->y + 8, 9, 18)) hurt_me(18, e->x);
}
