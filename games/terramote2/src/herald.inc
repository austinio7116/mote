/* ------------------------------------------------------- the Bone Herald ------
 * In the air, out of reach of a blade, and only under the open sky: any roof or rock overhead stops it. It draws back its
 * head, dives at the place where you stood and sticks in the ground: that is the time to strike. Its scream shakes bones out
 * of the sky, a shadow first where each will fall. In its second form it dives twice and spits burning skulls. */
enum { HE_HOVER = 1, HE_WIND, HE_DIVE, HE_STUCK, HE_SCREAM, HE_SPIT };
enum { P_WIND = 3, P_STRIKE, P_FIVE, P_SIX, P_FORM2 = 7, P_SPIT = 14, P_END = 15 };      /* the pictures of the three demons that do not walk */
static int count_kind(int k) { int n = 0; for (int i = 0; i < MAX_ENEMIES; i++) n += g_en[i].kind == k; return n; }
/* glides towards a place: the speed grows and falls gently */
static void glide(Enemy *e, float tx, float ty, float top, float dt) {
    float dx = tx - e->x, dy = ty - e->y, d = sqrtf(dx * dx + dy * dy) + 0.01f, sp = d * 3.0f; if (sp > top) sp = top;
    float k = mote_clampf(dt * 5.0f, 0, 1); e->vx += (dx / d * sp - e->vx) * k; e->vy += (dy / d * sp - e->vy) * k;
    e->x += e->vx * dt; e->y += e->vy * dt;
}
static void beat(Enemy *e, float rate, float dt) { static const uint8_t W[4] = { 0, 1, 2, 1 }; e->walk += rate * dt; e->pose = W[(int)e->walk & 3]; }
static void turn(Enemy *e, float dx) { if (fabsf(dx) > 6) e->facing = dx > 0 ? 1 : -1; }
static void herald_ai(Enemy *e, float dt) {
    float px, py; npc_nearest(e->x, e->y, &px, &py);
    float dx = px - e->x; int f2 = e->phase, s = e->back ? -1 : 1; float slow = e->slow_t > 0 ? 0.75f : 1.0f;
    e->t += dt;
    if (e->st != S_DIE && e->st != S_SINK && !IS_NIGHT()) go(e, S_SINK);
    float sky = 1e9f;                                               /* never into a hill or under a roof */
    for (int k = -1; k <= 1; k++) { int c = px_c(e->x) + k * 2; if ((unsigned)c < WCOLS) { float q = world_surface_row(c) * TILE - 32.0f; if (q < sky) sky = q; } }
    float hy = py - 43; if (hy > sky) hy = sky; hy += 3 * sinf(e->walk * 0.8f);
    switch (e->st) {
    case S_RISE: beat(e, 9, dt); turn(e, dx); glide(e, px + s * 40, hy, 150, dt); if (e->t > 1.7f) go(e, HE_HOVER); break;
    case HE_HOVER: {
        beat(e, f2 ? 9 : 7, dt); turn(e, dx); glide(e, mote_clampf(px + s * 40, 40, WCOLS * TILE - 40), hy, (f2 ? 125 : 100) * slow, dt);
        if (e->t < (f2 ? 0.9f : 1.25f) || fabsf(dx) > 70 || fabsf(e->y - hy) > 34) break;
        int k = e->plan++ % 5;
        if (f2 && (k == 1 || k == 4) && count_kind(E_SKULL) < 3) go(e, HE_SPIT);
        else if (k == 2 || (f2 && k == 4)) go(e, HE_SCREAM);
        else { e->blows = 0; go(e, HE_WIND); }
        break;
    }
    case HE_WIND: {                                                 /* the head goes back; until just before the dive it still follows you */
        e->pose = P_WIND; float up = e->blows ? 0.62f : 0.78f;
        e->x += -e->facing * 14 * dt; e->y -= (e->blows ? 60 : 5) * dt;
        if (e->t < up - 0.34f) { turn(e, dx); int g = ground_near((int)px, (int)py, 10, 60); e->ax = px; e->ay = (g < 0 ? py : g) - 28.0f; }
        if (e->t > up) { float ux = e->ax - e->x, uy = e->ay - e->y, d = sqrtf(ux * ux + uy * uy) + 0.01f; if (uy < 8) uy = 8; e->vx = ux / d * 235 * slow; e->vy = uy / d * 235 * slow; if (e->vy < 60) e->vy = 60; e->hidden = 0; go(e, HE_DIVE); npc_roar(0.4f); }
        break;
    }
    case HE_DIVE:
        e->pose = P_STRIKE;
        for (int k = 0; k < 4; k++) {
            e->x += e->vx * dt / 4; e->y += e->vy * dt / 4;
            int in = world_solid_px((int)e->x + e->facing * 8, (int)e->y + 27) || world_solid_px((int)e->x + e->facing * 8, (int)e->y + 8);
            if (!in) e->hidden = 1;                                 /* it is in the open: the next solid thing stops it */
            if ((in && e->hidden) || e->t > 1.4f) { e->vx = e->vy = 0; go(e, HE_STUCK); return; }
        }
        break;
    case HE_STUCK: {                                                /* the time to strike back */
        int again = f2 && !e->blows; e->pose = P_FIVE;
        if (e->t > (again ? 0.45f : f2 ? 1.35f : 1.5f)) { if (again) { e->blows = 1; go(e, HE_WIND); } else { e->back ^= 1; go(e, HE_HOVER); } }
        break;
    }
    case HE_SCREAM: e->pose = P_SIX; e->vx = e->vy = 0; turn(e, dx); if (e->t > 1.5f) { e->back ^= 1; go(e, HE_HOVER); } break;
    case HE_SPIT:
        e->pose = P_SPIT; e->vx = e->vy = 0; if (e->t < 0.4f) turn(e, dx);
        for (int k = 0; k < 2; k++) { float a = 0.45f + k * 0.4f; if (e->t > a && e->t - dt <= a && count_kind(E_SKULL) < 3) { npc_spawn_at(E_SKULL, e->x + e->facing * 24, e->y - 4); smoke(e->x + e->facing * 24, e->y - 4, 6); audio_sfx(SFX_SHOOT, 0.8f); } }
        if (e->t > 1.2f) go(e, HE_HOVER);
        break;
    case S_SINK: beat(e, 11, dt); e->y -= 90 * dt; e->x -= e->facing * 40 * dt; if (e->t > 2.0f) { npc_boss_leaves(e); return; } break;
    case S_DIE:                                                     /* it falls out of the air and to pieces */
        e->pose = P_END; if (!world_solid_px((int)e->x, (int)e->y + 27)) { e->vy += 420 * dt; e->y += e->vy * dt; }
        if (mote_rand() % 3 == 0) { part_burst(e->x + mote_randf(-22, 22), e->y + mote_randf(-20, 20), rgb(224, 208, 168), 5, 80); g_shake = 0.1f; }
        if (e->t > 1.6f) { npc_boss_dead(e); return; }
        break;
    }
    if (f2 && e->pose < P_FORM2) e->pose += P_FORM2;
}
static void herald_show(Enemy *e, int q, int changed) {
    if (changed) {
        if (q == P_WIND) audio_sfx(SFX_SWING, 0.7f);
        if (q == P_FIVE) { part_burst(e->x + e->facing * 16, e->y + 28, rgb(150, 120, 100), 12, 90); part_burst(e->x + e->facing * 16, e->y + 26, rgb(224, 208, 168), 6, 70); g_shake = 0.25f; audio_sfx(SFX_DIG_STONE, 1.0f); if (fabsf(e->x - g_pl.x) < 90) mote->rumble(0.5f, 140); }
        if (q == P_SIX) {                                           /* the columns lie on a grid, so that both screens have them in the same places */
            npc_roar(1.0f); int m = (int)floorf(e->x / 32 + 0.5f);
            for (int k = 0; k < 6; k++) { static const int8_t D[6] = { 0, 2, -2, 1, -1, 3 }; float x = (m + (k == 5 && e->facing < 0 ? -3 : D[k])) * 32.0f; Haz *h = haz_new(HZ_BONE, x, e->y - 30, k & 1 ? -1 : 1); if (h) h->t = -0.16f * k; }
        }
    }
    if (q == P_STRIKE && e->hp > 0 && touch_me(e->x + e->facing * 6, e->y + 6, 13, 18)) hurt_me(22, e->x);
}
