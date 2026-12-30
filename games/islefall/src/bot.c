/* Islefall — the other players: where they drop, what they pick up, whom they fight. Those far from you are
 * worked out roughly (straight walks, fights settled by a throw of the dice); those near you play in full. */
#include "isle.h"
static float s_far;
void bots_match(void) {
    for (int i = 1; i < NACT; i++) { actor_spawn(i, (int)(rnd() % NOUTFIT)); Actor *a = &g_a[i]; a->skill = clampf(0.20f + 0.37f * g_diff + frnd() * 0.35f, 0, 1); a->dropat = (uint8_t)(rnd() % NPLACE); a->strafe = (rnd() & 1) ? 1 : -1;
        if (rnd() & 1) { float an = frnd() * 6.28f, r = 50 + frnd() * 140; a->goal = v3(cosf(an) * r, 0, sinf(an) * r); } else { const Place *p = &PLACE[a->dropat]; a->goal = v3(p->x + srnd() * p->r * 0.7f, 0, p->z + srnd() * p->r * 0.7f); } }
}
static int armed(const Actor *a) { for (int k = 0; k < NSLOT; k++) if (IS_GUN(a->inv[k].type) && (a->inv[k].n || a->ammo >= GUN[a->inv[k].type].cost)) return 1; return 0; }
static int best_gun(const Actor *a, float d) { int b = -1; float bs = -1; for (int k = 0; k < NSLOT; k++) { int t = a->inv[k].type; if (!IS_GUN(t) || (!a->inv[k].n && a->ammo < GUN[t].cost)) continue; float s = GUN[t].dmg * GUN[t].pellets / GUN[t].rate * RARE[a->inv[k].rare]; if (d > GUN[t].range) s *= 0.15f; if (t == IT_SNIPER && d > 45) s *= 3; if (t == IT_LAUNCHER && d < 9) s = 1; if (s > bs) { bs = s; b = k; } } return b; }
static void wall_up(Actor *a, Vec3 to) {               /* a wall between it and whoever is shooting */
    if (a->mats < 10 || a->swim) return; float dx = to.x - a->pos.x, dz = to.z - a->pos.z; int cx = cellof(a->pos.x), cz = cellof(a->pos.z), y = build_snap(cx, cz, a->pos.y), ok;
    if (fabsf(dx) > fabsf(dz)) ok = build_add(P_WX, dx > 0 ? cx + 1 : cx, cz, y, 0, 0, 100, 255); else ok = build_add(P_WZ, cx, dz > 0 ? cz + 1 : cz, y, 0, 0, 100, 255); if (ok) { a->mats -= 10; sfx_at(SX_HAMMER, a->pos, 1); }
}
static void think(Actor *a) {
    /* whom it can see */
    float bs = 1e9f; int bi = -1; Mat3 f = yaw_frame(a->yaw);
    for (int i = 0; i < NACT; i++) { Actor *b = &g_a[i]; if (b == a || b->st == A_OUT || b->st == A_PLANE) continue; Vec3 d = v3_sub(b->pos, a->pos); float l = v3_len(d); if (l > (g_zone.phase < 1 ? 45 : g_land == 2 ? 62 : 85)) continue;          /* early on they mind their business; the open white island would be a shooting range */
        int front = v3_dot(d, f.r[2]) > l * 0.2f; if (!front && l > 14 && a->foe != i) continue; float s = l * (a->foe == i ? 0.6f : 1) * (i == 0 ? 1.5f : 1); if (s < bs && see(a, b)) { bs = s; bi = i; } }
    if (bi >= 0) { if (a->foe != bi || a->mode != 2) { a->react = 0.9f - 0.55f * a->skill + frnd() * 0.3f; a->warn = 0; } a->foe = (int8_t)bi; if (armed(a) || bs < 8) { a->mode = 2; return; } } else if (a->mode == 2) { a->mode = 1; if (a->foe >= 0) a->goal = g_a[a->foe].pos; a->foe = -1; }
    if (zone_out(a->pos)) { a->mode = 3; float an = frnd() * 6.28f; a->goal = v3(g_zone.nx + cosf(an) * g_zone.nr * 0.6f, 0, g_zone.nz + sinf(an) * g_zone.nr * 0.6f); return; }
    /* the nearest thing worth having */
    float bd = armed(a) ? 28 : 60; int got = 0; Vec3 g = a->goal;
    for (int i = 0; i < NLOOT; i++) { const Loot *l = &g_loot[i]; if (!l->on || l->age < 0) continue; if (IS_GUN(l->it.type)) { int skip = 0, room = 0; for (int k = 0; k < NSLOT; k++) { if (a->inv[k].type == l->it.type && a->inv[k].rare >= l->it.rare) skip = 1; if (!a->inv[k].type) room = 1; } if (skip || !room) continue; } if (fabsf(l->p.y - a->pos.y) > 1.7f) continue; float d = v3_len(v3_sub(l->p, a->pos)); if (d < bd) { bd = d; g = l->p; got = 1; } }
    for (int i = 0; i < g_nchest; i++) { const Chest *c = &g_chest[i]; if (c->open) continue; if (fabsf(c->p.y - a->pos.y) > 1.7f) continue; float d = v3_len(v3_sub(c->p, a->pos)) * 0.7f; if (d < bd) { bd = d; g = c->p; got = 1; } }
    if (armed(a) && drop_wanted(a, 140, &g)) got = 1;
    if (got) { a->mode = 0; a->goal = g; return; }
    if (a->mode != 1 || dist2d(a->pos, a->goal) < 6) { a->mode = 1; if (rnd() & 1) { const Place *p = &PLACE[rnd() % NPLACE]; a->goal = v3(p->x, 0, p->z); } else { float an = frnd() * 6.28f, r = g_zone.nr * sqrtf(frnd()) * 0.8f; a->goal = v3(g_zone.nx + cosf(an) * r, 0, g_zone.nz + sinf(an) * r); }
        float dx = a->goal.x - g_zone.nx, dz = a->goal.z - g_zone.nz; if (dx * dx + dz * dz > g_zone.nr * g_zone.nr) a->goal = v3(g_zone.nx + dx * 0.4f, 0, g_zone.nz + dz * 0.4f); }
}
static int may_shoot(const Actor *a) { int n = 0; float d = dist2d(a->pos, ME->pos) + (on_glass(a) ? 0 : 25); for (int i = 1; i < NACT; i++) { const Actor *b = &g_a[i]; if (b == a || b->st != A_GROUND || b->foe != 0 || b->mode != 2 || b->react > 0) continue; if (dist2d(b->pos, ME->pos) + (on_glass(b) ? 0 : 25) < d) n++; } return n < 1 + g_diff + (g_diff > 0); }
static NOINL void play(Actor *a, float dt) {
    if (a->mt > 0) { actor_move(a, v3(0, 0, 0), 0, dt); return; }
    a->think -= dt; if (a->think <= 0) { a->think = 0.35f + frnd() * 0.3f; think(a); if (rnd() % 5 == 0) a->strafe = -a->strafe; if (a->mode != 2) loot_take(a, 0); }
    Vec3 want = v3(0, 0, 0); int jump = 0; a->focus = a->skill;
    if (a->grounded && ((a->mode == 3 && dist2d(a->pos, a->goal) > 25) || (a->mode == 2 && a->hp < 40 && a->flash > 0.5f && zone_out(a->goal) == 0))) for (int k = 0; k < NSLOT; k++) if (a->inv[k].type == IT_PAD) { a->slot = (uint8_t)k; if (pad_place(a, 0) && a->mode == 2) { Vec3 q = v3_sub(a->pos, a->foe >= 0 ? g_a[a->foe].pos : a->goal); float l = fmaxf(1, sqrtf(q.x * q.x + q.z * q.z)); a->goal = v3(a->pos.x + q.x / l * 45, 0, a->pos.z + q.z / l * 45); } break; }        /* caught in the haze, or losing: up and away */
    if (a->mode == 2 && a->foe >= 0 && g_a[a->foe].st != A_OUT) {
        Actor *b = &g_a[a->foe]; Vec3 d = v3_sub(b->pos, a->pos); float l = dist2d(a->pos, b->pos), yaw = atan2f(d.x, d.z); int s = best_gun(a, l); if (s >= 0 && s != a->slot && a->reload <= 0 && a->cd <= 0) a->slot = (uint8_t)s; int t = a->inv[a->slot].type; float r = IS_GUN(t) && s >= 0 ? GUN[t].range : 1.5f;
        if (a->react <= 0) a->warn += dt; a->yaw = wrap_pi(a->yaw + clampf(wrap_pi(yaw - a->yaw), -6 * dt, 6 * dt)); a->pitch = atan2f(b->pos.y - a->pos.y, fmaxf(l, 1)); if (a->react > 0) a->react -= dt;
        float in = l > r * 0.62f ? 1 : l < r * 0.25f && s >= 0 ? -0.8f : 0.1f; Mat3 f = yaw_frame(yaw); want = v3_add(v3_scale(f.r[2], in * 5.4f), v3_scale(f.r[0], a->strafe * 3.4f * (0.5f + a->skill * 0.5f)));
        if (s < 0) { want = v3_scale(f.r[2], 6); if (l < 2) actor_swing(a); }
        else if (a->react <= 0 && b == ME && !may_shoot(a)) { /* two at a time shoot at you; the others move */ }
        else if (a->react <= 0 && fabsf(wrap_pi(yaw - a->yaw)) < 0.15f && l < r * 1.25f) { float e = (b == ME ? 1 + (2.6f - 1.1f * g_diff) * clampf(1 - a->warn / (1.5f - 0.45f * g_diff), 0, 1) + (on_glass(a) ? 0 : (1.8f - 0.7f * g_diff) * clampf(1 - a->warn / 2.6f, 0, 1)) : 1) * (1.2f - a->skill) * (0.4f + l * 0.042f) * (1 + clampf(v3_len(b->vel) / 7, 0, 1) * 0.7f); Vec3 aim = v3_add(actor_chest(b), v3(srnd() * e, srnd() * e * 0.7f, srnd() * e)); if (gun_fire(a, aim) && !GUN[t].autof) a->cd += 0.25f * (1 - a->skill); else if (GUN[t].autof && rnd() % 60 == 0) a->react = 0.35f; }
        if (l > 8 && l < 28 && a->react <= 0 && rnd() % 240 == 0) for (int k = 0; k < NSLOT; k++) if (a->inv[k].type == IT_GRENADE) { int o = a->slot; a->slot = (uint8_t)k; a->cd = 0; grenade_throw(a, b->pos, 1); a->slot = (uint8_t)o; break; }
        if (a->flash > 0.9f && rnd() % 100 < 14 + 26 * a->skill) wall_up(a, b->pos); if (a->flash > 0.8f && (rnd() & 7) == 0) jump = 1;
        if (a->hp < 45 && a->mats >= 10 && rnd() % 90 == 0) wall_up(a, b->pos);
    } else {
        /* patch itself up when it is quiet */
        if (a->heard <= 0 && !zone_out(a->pos)) for (int k = 0; k < NSLOT; k++) if ((a->inv[k].type == IT_MEDKIT && a->hp < 60) || (a->inv[k].type == IT_SHIELD && a->sh < 55)) { if (a->slot != k) { a->slot = (uint8_t)k; a->use = 0; } if (item_use(a, dt)) { actor_move(a, want, 0, dt); return; } }
        Item *it = &a->inv[a->slot]; if (!IS_GUN(it->type)) { int s = best_gun(a, 30); if (s >= 0) a->slot = (uint8_t)s; } else if (it->n < GUN[it->type].mag / 2 && a->reload <= 0 && a->ammo >= GUN[it->type].cost) a->reload = GUN[it->type].reload;
        Vec3 d = v3_sub(a->goal, a->pos); float l = dist2d(a->goal, a->pos); if (l > 1.0f) { float yaw = atan2f(d.x, d.z); if (a->stuck > 0) { a->stuck -= dt; yaw += a->strafe * 1.5f; } a->yaw = wrap_pi(a->yaw + clampf(wrap_pi(yaw - a->yaw), -5 * dt, 5 * dt)); want = v3_scale(yaw_frame(a->yaw).r[2], 5.8f); }
        else { loot_take(a, 0); if (a->mode == 1) a->think = 0; } a->pitch = approach(a->pitch, 0, 2 * dt);
        Vec3 t; int c, k; if (a->mats < 60 && a->heard <= 0 && deco_near(a->pos, 1.2f, &t, &c, &k)) actor_swing(a);
    }
    Vec3 o = a->pos; actor_move(a, want, jump, dt);
    if (a->mode != 2 && v3_len2(want) > 4 && dist2d(o, a->pos) < 1.2f * dt) { if (a->stuck <= -0.3f && actor_vault(a)) a->stuck = 0; else if (a->stuck <= -0.5f) { a->stuck = 0.9f; a->strafe = (rnd() & 1) ? 1 : -1; if (rnd() % 3 == 0) { int pc; Vec3 e = v3_add(a->pos, v3(0, 1, 0)); if (build_ray(e, yaw_frame(a->yaw).r[2], 1.6f, &pc) < 1.6f && pc >= 0) build_damage(pc, 400); } if (rnd() % 4 == 0) { a->goal = v3_add(a->pos, v3(srnd() * 25, 0, srnd() * 25)); a->mode = 1; a->think = 2.5f; } } else if (a->stuck <= 0) { a->stuck -= dt; if (a->grounded && rnd() % 30 == 0) a->vel.y = 7.5f; } } else if (a->stuck < 0) a->stuck = 0;
}
static void rough(Actor *a, float dt) {                 /* far from you: walk straight, gather a little, now and then meet someone */
    a->think -= dt; if (zone_out(a->pos) && a->mode != 3) a->think = 0; if (dist2d(a->pos, a->goal) < 5) a->think = 0;
    if (a->think <= 0) { a->think = 6 + frnd() * 8; if (zone_out(a->pos)) { a->mode = 3; float an = frnd() * 6.28f; a->goal = v3(g_zone.nx + cosf(an) * g_zone.nr * 0.6f, 0, g_zone.nz + sinf(an) * g_zone.nr * 0.6f); } else { a->mode = 1; float an = frnd() * 6.28f, r = 25 + frnd() * 40; a->goal = v3_add(a->pos, v3(cosf(an) * r, 0, sinf(an) * r)); float dx = a->goal.x - g_zone.nx, dz = a->goal.z - g_zone.nz; if (dx * dx + dz * dz > g_zone.nr * g_zone.nr) a->goal = v3(g_zone.nx + dx * 0.5f, 0, g_zone.nz + dz * 0.5f); }
        if (a->mode == 1) drop_wanted(a, 170, &a->goal);
        for (int k = 0; k < NSLOT - 1; k++) if (!a->inv[k].type) { a->inv[k] = loot_roll(g_zone.phase > 2); a->ammo += 50; break; } if (!a->inv[NSLOT - 1].type && rnd() % 8 == 0) a->inv[NSLOT - 1] = (Item){ IT_PAD, 0, 1 }; if (a->sh < 60) a->sh += 25; if (a->hp < 100) a->hp = fminf(100, a->hp + 30); a->mats += 20; }
    float yaw = atan2f(a->goal.x - a->pos.x, a->goal.z - a->pos.z); a->yaw = yaw; if (land_h(a->pos.x + sinf(yaw) * 4, a->pos.z + cosf(yaw) * 4) < -0.8f && a->mode != 3) a->think = 0; actor_move(a, v3_scale(yaw_frame(yaw).r[2], 4.6f), 0, dt);
}
#ifdef MOTE_HOST
void bot_play(int i, float dt) { play(&g_a[i], dt); }       /* tests: the bot brain in your boots */
#endif
float g_calm;                                               /* seconds since anything happened to you */
static void stir(float dt) {                                /* too long without company: the nearest one turns your way */
    if (ME->st != A_GROUND || g_zone.phase < 0) { g_calm = 0; return; } g_calm += dt; int bi = -1; float bd = 1e9f; for (int i = 0; i < 4; i++) if (g_threat[i].t > 0) g_calm = 0; if (ME->target >= 0) g_calm = 0;
    for (int i = 1; i < NACT; i++) { const Actor *a = &g_a[i]; if (a->st != A_GROUND) continue; float d = dist2d(a->pos, ME->pos); if (d < 26 && see(ME, a)) g_calm = 0; if (d > 15 && d < bd && !zone_out(a->pos)) { bd = d; bi = i; } }
    static float nxt; nxt -= dt; if (g_calm < (g_diff == 0 ? 7 : 3.5f) || nxt > 0 || bi < 0) return; nxt = 2.5f; Actor *a = &g_a[bi]; if (a->mode == 2 && bd < 60) return; a->goal = v3_add(ME->pos, v3(srnd() * 6, 0, srnd() * 6)); a->mode = 1; a->think = 2.6f;
}
NOINL void bots_update(float dt) {
    stir(dt);
    static int fr; fr++; s_far += dt;
    for (int i = 1; i < NACT; i++) { Actor *a = &g_a[i]; if (a->st == A_OUT) continue; if (a->st == A_PLANE) continue; float d = dist2d(a->pos, ME->pos); gun_tick(a, dt);
        if (a->st != A_GROUND) { Vec3 g = v3_sub(a->goal, a->pos); g.y = 0; float l = v3_len(g); a->yaw = atan2f(g.x, g.z); actor_move(a, l > 2 ? v3_scale(g, 6.2f / l) : v3(0, 0, 0), 0, dt); if (a->st == A_GROUND) a->think = 0; continue; }
        if (d < 118) play(a, dt); else if ((fr + i) % 4 == 0) rough(a, dt * 4); }
    if (s_far > 1) { s_far = 0; for (int i = 1; i < NACT; i++) for (int j = i + 1; j < NACT; j++) { Actor *a = &g_a[i], *b = &g_a[j]; if (a->st != A_GROUND || b->st != A_GROUND) continue; if (dist2d(a->pos, ME->pos) < 118 || dist2d(b->pos, ME->pos) < 118 || dist2d(a->pos, b->pos) > 48 || g_time < 0) continue; if (rnd() % 1000 >= (g_zone.phase < 1 ? 3 : g_zone.phase < 2 ? 8 : 25)) continue; float pa = a->skill + frnd() + a->sh * 0.004f, pb = b->skill + frnd() + b->sh * 0.004f; Actor *w = pa > pb ? a : b, *l = w == a ? b : a; actor_hurt(l, 999, w->id, 0); w->sh = fmaxf(0, w->sh - 40); w->hp = fmaxf(20, w->hp - 30); } }
}
