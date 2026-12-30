/* What the enemies do while you see them.  Each kind has a way of its own, and each stands still and shows it for a moment before it hurts you:
   the Watchman steps aside between shots and runs for a corner when hit, the Boiler walks straight on, the Hound runs in a curve and leaps,
   the Mask shoots, hides and leans out again.  The bosses are in boss.inc.  They keep to their rooms: nobody walks through a door. */
#define LEAP .36f
#define HOUND_DMG 10      /* and up to six more */
#define HOUND_CD .7f
static int foe_free(int i, float x, float z, int all) {
    if (g_wall[(int)z][(int)x] == 3 || !can_stand(x, z)) return 0; float a = x - px, b = z - pz, c = g_en[i].x - px, d = g_en[i].z - pz; if (a * a + b * b < .64f && a * a + b * b < c * c + d * d) return 0;
    if (all) for (int k = 0; k < g_nen; k++) if (k != i && g_en[k].alive) { a = x - g_en[k].x; b = z - g_en[k].z; if (a * a + b * b < .36f) { c = g_en[i].x - g_en[k].x; d = g_en[i].z - g_en[k].z; if (a * a + b * b < c * c + d * d) return 0; } } return 1;
}
static int foe_go(int i, float dx, float dz, float s) {      /* a step of length s that way; along the wall if there is one */
    Enemy *e = &g_en[i]; float r = sqrtf(dx * dx + dz * dz); if (r < .01f) return 0; dx *= s / r; dz *= s / r; if (foe_free(i, e->x + dx, e->z + dz, 1)) { e->x += dx; e->z += dz; return 1; }
    if (fabsf(dx) > s * .3f && foe_free(i, e->x + dx, e->z, 1)) { e->x += dx; return 1; } if (fabsf(dz) > s * .3f && foe_free(i, e->x, e->z + dz, 1)) { e->z += dz; return 1; } return 0;
}
static void foe_round(int i, float ax, float az, float v, float dt) {      /* that way, and round whatever is in the way: a step to the side is kept up for a moment, and the same side until that is blocked too */
    static const float C[3] = { .5f, -.09f, -.5f }, S[3] = { .87f, 1, .87f }; Enemy *e = &g_en[i]; float s = v * dt; if (e->mt > 0) { e->mt -= dt; if (foe_free(i, e->x + e->gx * s, e->z + e->gz * s, 1)) { e->x += e->gx * s; e->z += e->gz * s; return; } e->mt = 0; }
    if (foe_free(i, e->x + ax * s, e->z + az * s, 1)) { e->x += ax * s; e->z += az * s; return; } if (e->side != 1 && e->side != -1) e->side = 1;
    for (int k = 0; k < 6; k++) { int n = k % 3; if (k == 3) e->side = -e->side; float q = S[n] * e->side, x = ax * C[n] - az * q, z = az * C[n] + ax * q; if (foe_free(i, e->x + x * s, e->z + z * s, 1)) { e->x += x * s; e->z += z * s; e->gx = x; e->gz = z; e->mt = .5f / v; return; } }
}
static int foe_to(int i, float x, float z, float s) { Enemy *e = &g_en[i]; float a = x - e->x, b = z - e->z, r = sqrtf(a * a + b * b); if (r < .03f) return 0; return foe_go(i, a, b, s < r ? s : r); }      /* 0: there, or stuck */
static int foe_hidden(float x, float z) { float a = x - px, b = z - pz, r = sqrtf(a * a + b * b) + .01f; a *= .2f / r; b *= .2f / r; return !los(x, z, px, pz) && !los(x - b, z + a, px, pz) && !los(x + b, z - a, px, pz); }      /* all of it, not just the middle */
static int foe_clear(float x, float z) { float a = x - px, b = z - pz, r = sqrtf(a * a + b * b) + .01f; a *= .16f / r; b *= .16f / r; return los(x - b, z + a, px, pz) && los(x + b, z - a, px, pz); }      /* the whole of it can be seen */
static int g_look;      /* one search for cover a frame is enough */
static float foe_try(int i, float cx, float cz, float best) {      /* is this a better place to hide?  Then it goes there */
    Enemy *e = &g_en[i]; float a = cx - e->x, b = cz - e->z, r = sqrtf(a * a + b * b); if (r < .3f || r >= best || r > 3.2f || (cx - px) * (cx - px) + (cz - pz) * (cz - pz) < 1.9f || !foe_free(i, cx, cz, 1) || !foe_hidden(cx, cz)) return best;
    int n = (int)(r * 4) + 1; for (int k = 1; k < n; k++) if (!foe_free(i, e->x + a * k / n, e->z + b * k / n, 0)) return best; e->gx = cx; e->gz = cz; return r;
}
static int foe_cover(int i) {      /* the nearest place, in a straight walk from here, where you do not see it: round a corner, or right behind a pillar or crates */
    Enemy *e = &g_en[i]; if (g_look) return 0; g_look = 1; float best = 9; int ex = (int)e->x, ez = (int)e->z;
    for (int k = 0; k < g_nsc; k++) if (prop_tall(g_sc[k].type)) { float x = g_sc[k].x, z = g_sc[k].z, a = x - px, b = z - pz, r = sqrtf(a * a + b * b); if (r < .5f || fabsf(x - e->x) > 3 || fabsf(z - e->z) > 3) continue; best = foe_try(i, x + a / r * .64f, z + b / r * .64f, best); }
    for (int z = ez - 3; z <= ez + 3; z++) for (int x = ex - 3; x <= ex + 3; x++) if (x > 0 && z > 0 && x < MW - 1 && z < MH - 1 && !g_block[z][x] && !g_wall[z][x]) best = foe_try(i, x + .5f, z + .5f, best); return best < 9;
}
static void foe_hurts(Enemy *e, int dmg) { health -= dmg; hurt = .22f; g_dmgdir = atan2f(e->x - px, e->z - pz); g_dmgt = .30f; if (health <= 0) { health = 0; state = ST_DEAD; play(S_DEATH, .8f); } }
static void hound_step(int i, int see, float d, float dt) {      /* 0 runs  1 crouches  2 in the air  3 choppers up */
    Enemy *e = &g_en[i]; float ax = (px - e->x) / d, az = (pz - e->z) / d; if (e->stag > 0) { e->ph = 0; if (e->firecd < .35f) e->firecd = .35f; return; }
    if (e->ph == 1) { if ((e->mt -= dt) <= 0) { float l = d - .55f; e->ph = 2; e->mt = LEAP; e->gx = ax * l / LEAP; e->gz = az * l / LEAP; play(S_KNIFE, dist_gain(d, .2f, .7f)); } return; }
    if (e->ph == 2) { float s = dt < e->mt ? dt : e->mt; if (foe_free(i, e->x + e->gx * s, e->z + e->gz * s, 0)) { e->x += e->gx * s; e->z += e->gz * s; } if ((e->mt -= dt) <= 0) { e->ph = 0; e->fireanim = .22f; e->firecd = HOUND_CD; if (d < .95f) { play(S_HIT, .7f); foe_hurts(e, HOUND_DMG + (int)(mote_frand() * 7)); } } return; }
    if (e->ph == 3) { if ((e->mt -= dt) <= 0) { e->ph = 0; e->fireanim = .22f; e->firecd = HOUND_CD; play(S_KNIFE, .6f); if (d < 1.15f) { play(S_HIT, .7f); foe_hurts(e, HOUND_DMG + (int)(mote_frand() * 7)); } } return; }
    if (e->fireanim > 0 || (!see && d >= 4.6f)) return; if (!see) { g_ego[i] = 0; e->relot = .3f; foe_round(i, ax, az, 2.0f, dt); return; } if (!e->side) e->side = i & 1 ? 1 : -1;
    if (e->firecd <= 0 && d < 1.05f) { e->ph = 3; e->mt = .42f; return; } if (e->firecd <= 0 && d < 2.5f && d > 1.3f) { float l = .2f; while (l < d - .85f && foe_free(i, e->x + ax * l, e->z + az * l, 0)) l += .2f; if (l >= d - .85f) { e->ph = 1; e->mt = WARN; play(S_ALERT, dist_gain(d, .1f, .4f)); return; } }      /* only when nothing is in the way of the leap */
    float vx = sinf(yaw), vz = cosf(yaw), front = -(ax * vx + az * vz);
    if (d < 1.9f && e->firecd > 0) { float k = -(ax * vz - az * vx) > 0 ? -1 : 1; if (front < .92f) { if (foe_go(i, -ax * 1.1f + vz * k * .9f, -az * 1.1f - vx * k * .9f, 2.3f * dt)) return; } if (foe_go(i, -ax, -az, 1.9f * dt)) return; }      /* after a blow it springs back, to where you can see it */
    float w = (d > 3.2f ? 1 : d < 1.2f ? 0 : (d - 1.2f) * .5f) * .85f, c = cosf(w), s = sinf(w) * e->side; if (d > .8f) foe_round(i, ax * c - az * s, az * c + ax * s, 2.3f, dt);      /* the curve: it comes in from the side and straightens */
}
static void foe_move(int i, int see, float d, float dt) {
    Enemy *e = &g_en[i]; int t = e->type, aim = see && e->firecd < WARN, hit = e->hp < e->lhp && e->lhp; e->lhp = e->hp; float ax = (px - e->x) / d, az = (pz - e->z) / d; if (t == EN_RUSH) { hound_step(i, see, d, dt); return; }
    if (hit && t == EN_GUARD) { if (!e->ph) { e->hx = e->x; e->hz = e->z; } e->ph = 1; e->mt = 2.2f; e->gx = 0; } if (e->stag > 0 || e->fireanim > 0) return; if (!see && e->firecd < WARN) e->firecd = WARN;
    if (e->ph) { g_ego[i] = 0; e->mt -= dt; } else if (!see && d < 4.6f) { g_ego[i] = 0; e->relot = .3f; foe_round(i, ax, az, 1.2f, dt); return; }      /* near but not in sight: it comes to look */
    if (t == EN_GUARD) {
        if (e->ph == 1) { if (!e->gx && g_look) return; if (!e->gx && !foe_cover(i)) { if (see) { e->ph = 0; e->mt = 0; } } else { if (e->firecd < WARN + .1f) e->firecd = WARN + .1f; foe_to(i, e->gx, e->gz, 1.9f * dt); } if (e->mt <= 0) { e->ph = e->gx ? 2 : 0; e->mt = e->gx ? 2.5f : 0; } return; }
        if (e->ph == 2) { if ((see && foe_clear(e->x, e->z)) || e->mt <= 0 || !foe_to(i, e->hx, e->hz, 1.3f * dt)) { e->ph = 0; e->mt = 0; } return; }      /* and comes out again where it went in */
        if (see && !aim) { if ((e->mt -= dt) <= 0) { float l = .45f + mote_frand() * .5f; for (int k = 0; k < 6; k++) { if (k == 2) l = .3f; e->side = e->side > 0 ? -1 : 1; float b = k > 3 ? .5f * e->side : 0, h = k > 3 ? 0 : l * e->side; if (b > 0 && d < 1.8f) { e->gx = 0; continue; } e->gx = e->x - az * h + ax * b; e->gz = e->z + ax * h + az * b; if (foe_clear(e->gx, e->gz) && foe_free(i, e->gx, e->gz, 1)) break; e->gx = k == 5 ? 0 : e->gx; }      /* in a passage it steps up or back instead */ e->mt = 1.1f + mote_frand() * .5f; } if (e->gx) foe_to(i, e->gx, e->gz, 1.05f * dt); }
    } else if (t == EN_CMDO) {      /* 1 goes and hides  2 leans out again */
        if (e->ph == 1) { foe_to(i, e->gx, e->gz, 1.7f * dt); if (e->mt <= 0) { e->ph = 2; e->mt = 2.5f; } return; }
        if (e->ph == 2) { if ((see && foe_clear(e->x, e->z)) || e->mt <= 0 || !foe_to(i, e->hx, e->hz, 1.3f * dt)) { e->ph = 0; if (see && e->firecd > .7f) e->firecd = .7f; } return; }
        if (see && !aim) { if (e->side == 2 && !g_look) { float hx = e->x, hz = e->z; if (foe_cover(i)) { e->hx = hx; e->hz = hz; e->ph = 1; e->mt = 1.3f + mote_frand() * .9f; e->side = 1; return; } e->side = mote_frand() < .5f ? 1 : -1; e->mt = 1.2f + mote_frand(); } if ((e->mt -= dt) <= 0) { e->mt = 1.2f + mote_frand(); e->side = e->side == 1 ? -1 : 1; } if (e->side == 3) { if (d > 2.2f) foe_go(i, ax, az, .8f * dt); return; }      /* no room to the side: a few steps up, then back */
            if (e->side != 2) { for (int k = 0; k < 6; k++) { float b = k % 3 == 2 ? -.6f : k % 3 || d >= 3.6f ? 0 : 1.1f, v = .8f * dt, x = (-az * e->side - ax * b) * v, z = (ax * e->side - az * b) * v; if (foe_free(i, e->x + x, e->z + z, 1)) { e->x += x; e->z += z; return; } if (k == 2) e->side = -e->side; } e->side = 3; e->mt = 1; } }
    } else if (see && !aim) { if (d > 2.0f) foe_round(i, ax, az, .8f, dt); }
}
