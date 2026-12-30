/* Islefall — people: how they move, how they look, what happens when they are hit. */
#include "paint.h"
Actor g_a[NACT];
const Outfit OUTFIT[NOUTFIT] = {      /* the cut of the clothes, the coat, the scarf and pack straps */
    { "SCOUT", 0, 0, 0 }, { "MARSH", 1, RGB(86, 116, 62), RGB(232, 202, 92) }, { "EMBER", 2, RGB(210, 72, 40), RGB(240, 222, 184) }, { "TINKER", 3, RGB(196, 146, 60), RGB(64, 66, 78) },
    { "SLATE", 0, RGB(104, 112, 130), RGB(110, 204, 236) }, { "HARVEST", 1, RGB(216, 192, 132), RGB(156, 54, 50) }, { "NIGHTJAR", 2, RGB(78, 66, 124), RGB(186, 124, 244) }, { "MARIGOLD", 3, RGB(242, 172, 40), RGB(250, 250, 240) },
    { "LARK", 0, RGB(42, 146, 146), RGB(250, 206, 90) }, { "CORAL", 1, RGB(232, 108, 104), RGB(250, 240, 222) }, { "PEPPER", 2, RGB(160, 32, 46), RGB(34, 34, 40) }, { "DELTA", 3, RGB(92, 108, 58), RGB(212, 92, 50) },
};
static uint32_t s_lit[32], s_shd[32]; Tex g_metex = { { 0 }, s_lit, s_shd, 0 };
static uint32_t dye1(uint32_t c, uint16_t to, float l0, int shade) {
    float r = (float)(c >> 11 & 31) * 8, g = (float)(c >> 21 & 63) * 4, b = (float)(c & 31) * 8, m = (r * 0.3f + g * 0.59f + b * 0.11f) / l0; float R = (to >> 11) * 8 * m, G = (to >> 5 & 63) * 4 * m, B = (to & 31) * 8 * m;
    if (shade) { const float q = 3.0f / (SH_R + SH_G + SH_B); R *= SH_R * q; G *= SH_G * q; B *= SH_B * q; } int a = (int)clampf(R / 8, 0, 31), e = (int)clampf(G / 4, 0, 63), f = (int)clampf(B / 8, 0, 31); uint32_t v = (uint32_t)(a << 11 | e << 5 | f); return (v | v << 16) & 0x07E0F81Fu;
}
int actor_dress(int k) {                                    /* your clothes, dyed for the island you are on; gives the picture to draw with */
    static int had = -1; const Outfit *o = &OUTFIT[k]; const int key = k * 4 + g_land; if (key == had) return TX_ME; had = key; const Tex *t = &TEX[TX_P0 + o->cut]; const Dye *d = &DYE[o->cut]; for (int i = 0; i < 6; i++) g_metex.lv[i] = t->lv[i]; g_metex.cut = t->cut; g_metex.pk = t->pk;
    for (int i = 0; i < 32; i++) { s_lit[i] = t->lit[i]; s_shd[i] = t->shd[i]; if (!o->coat) continue; int c = d->coat >> i & 1, s = d->scarf >> i & 1; if (c | s) { uint16_t to = c ? o->coat : o->scarf; float l = c ? d->lc : d->ls; s_lit[i] = dye1(t->lit[i], to, l, 0); s_shd[i] = dye1(t->shd[i], to, l, 1); } }
    return TX_ME;
}
Vec3 actor_eye(const Actor *a) { return v3_add(a->pos, v3(0, 1.55f, 0)); }
Vec3 actor_chest(const Actor *a) { return v3_add(a->pos, v3(0, 1.15f, 0)); }
Vec3 actor_muzzle(const Actor *a) { return hold_muzzle(a, 0); }
void actor_spawn(int i, int outfit) { Actor *a = &g_a[i]; memset(a, 0, sizeof *a); a->id = (uint8_t)i; a->outfit = (uint8_t)outfit; a->hp = 100; a->st = A_PLANE; a->target = a->foe = -1; a->mats = 20; }

int step_sound(const Actor *a) {      /* what is under the feet */
    const Vec3 p = a->pos; const float h = land_h(p.x, p.z); if (a->swim || (h < -0.15f && p.y < 0.1f)) return SX_WATER; if (p.y > h + 0.12f || build_support(p, p.y + 0.3f) > h + 0.02f) return SX_BOARDS;
    const int u = (int)((p.x + WORLD) * 0.5f), w = (int)((p.z + WORLD) * 0.5f); if ((unsigned)u > 319 || (unsigned)w > 319) return SX_GRASS; const int g = g_gmap[w * 160 + (u >> 1)] >> ((u & 1) << 2) & 7; return g == 4 || g == 5 || g == 7 ? SX_ROCK : SX_GRASS;
}
void actor_move(Actor *a, Vec3 want, int jump, float dt) {
    if (a->st == A_OUT || a->st == A_PLANE) return;
    int near = a == ME || dist2d(a->pos, ME->pos) < 125;
    if (a->st == A_FALL || a->st == A_GLIDE) {
        float g = fmaxf(land_h(a->pos.x, a->pos.z), 0), h = a->pos.y - g;
        if (a->st == A_FALL && h < 48) { a->st = A_GLIDE; sfx_at(SX_CHUTE, a->pos, 1); }
        float vy = a->st == A_FALL ? -27 : -8; a->vel.y = approach(a->vel.y, vy, 40 * dt); a->vel.x = approach(a->vel.x, want.x * 2.0f, 22 * dt); a->vel.z = approach(a->vel.z, want.z * 2.0f, 22 * dt);
        { Vec3 q = v3_add(a->pos, v3_scale(a->vel, dt)); if (near) build_push(&q, a->pos.y, 0.42f); a->pos = q; } a->pos.x = clampf(a->pos.x, -300, 300); a->pos.z = clampf(a->pos.z, -300, 300);
        float s = near ? build_support(a->pos, a->pos.y) : -100; g = fmaxf(fmaxf(land_h(a->pos.x, a->pos.z), -0.9f), s);
        if (a->pos.y <= g) { a->pos.y = g; a->st = A_GROUND; a->vel = v3(0, 0, 0); a->land = 0.3f; if (a == ME) { sfx_quiet(); sfx(SX_LAND, 1); sfx(step_sound(a), 1); g_shake += 0.4f; } }
        return;
    }
    if (a->mt > 0) {                                        /* climbing: up and over, then on */
        a->mt -= dt; float u = clampf(1 - a->mt / a->mdur, 0, 1); Vec3 p = v3_lerp(a->m0, a->m1, u * u * (3 - 2 * u)); float up = u < 0.5f ? lerpf(a->m0.y, a->mover, u * 2) : lerpf(a->mover, a->m1.y, (u - 0.5f) * 2); p.y = up; a->pos = p; a->grounded = 0; a->run = 0;
        if (a->mt <= 0) { a->mt = 0; a->pos = a->m1; Vec3 f = yaw_frame(a->yaw).r[2]; a->vel = v3(f.x * 3.5f, 0, f.z * 3.5f); a->land = 0.12f; } return; }
    if (a->lift) { if (a->grounded) a->lift = 0; else if (a->vel.y < 2) { a->lift = 0; if (a->pos.y - fmaxf(land_h(a->pos.x, a->pos.z), build_support(a->pos, a->pos.y)) > 3) { a->st = A_GLIDE; a->vel.y = 0; return; } } }
    float ground = land_h(a->pos.x, a->pos.z); a->swim = ground < -0.9f && a->pos.y < -0.4f; if (a->swim) want = v3_scale(want, 0.6f);
    float acc = a->grounded ? 46 : 16; a->vel.x = approach(a->vel.x, want.x, acc * dt); a->vel.z = approach(a->vel.z, want.z, acc * dt);
    a->vel.y -= 21 * dt; if (jump && a->grounded) { a->vel.y = 7.9f; a->grounded = 0; if (near) sfx_at(SX_CLOTH, a->pos, 0.9f); }
    Vec3 p = v3_add(a->pos, v3_scale(a->vel, dt)); float feet = a->pos.y;
    if (near) { build_push(&p, feet, 0.42f); deco_push(&p, 0.4f); if (build_under(p, feet) && !build_under(a->pos, feet)) { Vec3 q = v3(p.x, p.y, a->pos.z), r = v3(a->pos.x, p.y, p.z); if (!build_under(q, feet)) p = q; else if (!build_under(r, feet)) p = r; else { p.x = a->pos.x; p.z = a->pos.z; } } }
    float nh = land_h(p.x, p.z);
    if (nh - land_h(a->pos.x, a->pos.z) > 1.7f * (fabsf(p.x - a->pos.x) + fabsf(p.z - a->pos.z)) + 0.02f && nh > feet - 0.1f) { p.x = a->pos.x; p.z = a->pos.z; nh = land_h(p.x, p.z); }   /* too steep to climb */
    float s = near ? build_support(p, feet) : -100, g = fmaxf(fmaxf(nh, -0.9f), s);
    if (near && a->vel.y > 0 && p.y + 1.8f > build_ceiling(p, feet)) { a->vel.y = 0; p.y = a->pos.y; }
    int was = a->grounded; a->grounded = 0;
    if (p.y <= g || (was && a->vel.y <= 0 && p.y - g < 0.55f)) { if (!was && a->vel.y < -16) actor_hurt(a, fminf((-a->vel.y - 16) * 5, 60), -1, 0); if (!was) { a->land = 0.18f; if (near && a->vel.y < -3) { sfx_at(step_sound(a), p, 1.2f); if (a->vel.y < -9) sfx_at(SX_LAND, p, clampf(-a->vel.y / 22, 0.3f, 1)); } } p.y = g; a->vel.y = 0; a->grounded = 1; }
    p.x = clampf(p.x, -300, 300); p.z = clampf(p.z, -300, 300);
    float sp = sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z); a->run = approach(a->run, clampf(sp / 6, 0, 1), 6 * dt); float o = a->phase; a->phase += sp * dt * 1.55f; if (a->phase > 2 * PI) a->phase -= 2 * PI;
    if (a->grounded && ((o < PI) != (a->phase < PI)) && near) { const float q = dist2d(p, ME->pos); if (q < 24) sfx_at(step_sound(a), p, (a == ME ? 0.62f : 1.5f) * (0.45f + 0.55f * a->run)); }
    a->pos = p; if (a->land > 0) a->land -= dt;
}
int actor_vault(Actor *a) {
    if (a->st != A_GROUND || a->mt > 0 || a->swim) return 0; Vec3 to; float over; int pc, k = build_vault(a->pos, yaw_frame(a->yaw).r[2], a->pos.y, &to, &over, &pc); if (!k) return 0;
    a->m0 = a->pos; a->m1 = to; a->mover = k == 1 ? over - 0.1f : over + 0.05f; a->mdur = a->mt = k == 1 ? 0.42f : 0.28f + 0.12f * clampf(over - a->pos.y, 0, 2); a->use = 0; if (k == 1) build_smash(pc); sfx_at(SX_CLOTH, a->pos, 1); return k;
}
int actor_ray(const Actor *a, Vec3 o, Vec3 d, float maxd, float *t, int *head) {     /* an upright post, a bigger head on top */
    float ox = o.x - a->pos.x, oz = o.z - a->pos.z, A = d.x * d.x + d.z * d.z; if (A < 1e-6f) return 0; float tc = -(ox * d.x + oz * d.z) / A; if (tc < 0 || tc > maxd) return 0;
    float dx = ox + d.x * tc, dz = oz + d.z * tc, y = o.y + d.y * tc - a->pos.y, r = dx * dx + dz * dz; int h = y > 1.42f && y < 1.95f && r < 0.24f * 0.24f;
    if (!h && (y < 0 || y > 1.55f || r > 0.36f * 0.36f)) return 0; *t = tc; *head = h; return 1;
}
int alive_count(void) { int n = 0; for (int i = 0; i < NACT; i++) n += g_a[i].st != A_OUT; return n; }
void actor_hurt(Actor *a, float dmg, int from, int head) {
    if (a->st == A_OUT || a->st == A_PLANE) return; (void)head;
    float s = fminf(a->sh, dmg); if (from == -2) s = 0; a->sh -= s; a->hp -= dmg - s; a->flash = 1; a->heard = 3; if (from >= 0 && from != a->id) a->foe = (int8_t)from;
    if (a == ME) { g_shake += 0.3f + dmg * 0.012f; a->use = 0; if (from != -2) sfx(SX_HURT, clampf(0.55f + dmg * 0.012f, 0, 1)); if (g_api->rumble) g_api->rumble(clampf(dmg / 40, 0.2f, 1), 90); }
    if (a == ME && from > 0) { int s_ = 0; for (int k = 0; k < 4; k++) { if (g_threat[k].t > 0 && g_threat[k].who == from) { s_ = k; break; } if (g_threat[k].t < g_threat[s_].t) s_ = k; } g_threat[s_].who = (int8_t)from; g_threat[s_].t = 2.2f; }
    if (a->hp > 0.01f) return;
    { static int nf; Fallen *f = &g_fallen[nf = (nf + 1) % 6]; f->p = a->pos; f->t = 6; f->yaw = a->yaw; f->outfit = (uint8_t)(a == ME ? 100 + a->outfit : a->id); }
#ifdef MOTE_HOST
    if (getenv("ISLE_LOG")) fprintf(stderr, "KO %s %s\n", from == -1 ? "fall" : from == -2 ? "haze" : dmg > 900 ? "far" : "fight", from == 0 || a == ME ? "you" : "bots");
#endif
    a->hp = 0; a->place = (uint8_t)alive_count(); a->st = A_OUT; hud_feed(from >= 0 ? from : -1, a->id); sfx_at(SX_DOWN, a->pos, 1); fx_puff(a->pos, 1.0f, RGB(168, 150, 126), 7);
    if (from >= 0 && from != a->id) { g_a[from].kills++; g_a[from].sh = fminf(100, g_a[from].sh + 25); if (from == 0) { hud_msg("ENEMY OUT  +25 SHIELD", 1.6f); ev_out(ME->inv[ME->slot].type, dist2d(a->pos, ME->pos)); } }
    for (int k = 0; k < NSLOT; k++) if (a->inv[k].type) { float an = k * 1.6f; loot_drop(v3_add(a->pos, v3(cosf(an) * 0.9f, 0.4f, sinf(an) * 0.9f)), a->inv[k]); a->inv[k].type = 0; }
    Item am = { IT_AMMO, 0, 40 }, mt = { IT_MATS, 0, 40 }; loot_drop(v3_add(a->pos, v3(0.3f, 0.4f, 0)), am); loot_drop(v3_add(a->pos, v3(-0.4f, 0.4f, 0.3f)), mt);
}
/* ------------------------------------------------------------ drawing: joints, then a body of rings with its clothes laid round it */
static Mat3 bone(Vec3 a, Vec3 b, Vec3 fwd) { Mat3 m; m.r[1] = v3_norm(v3_sub(a, b)); m.r[0] = v3_norm(v3_cross(m.r[1], fwd)); m.r[2] = v3_cross(m.r[0], m.r[1]); return m; }      /* up runs from b back to a */
static Vec3 elbow(Vec3 s, Vec3 h, float l1, float l2, Vec3 pole) { Vec3 d = v3_sub(h, s); float L = v3_len(d); if (L > (l1 + l2) * 0.995f) L = (l1 + l2) * 0.995f; if (L < 0.08f) L = 0.08f; Vec3 u = v3_scale(d, 1 / fmaxf(v3_len(d), 1e-3f)); float a = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h2 = sqrtf(fmaxf(0, l1 * l1 - a * a)); Vec3 q = v3_sub(pole, v3_scale(u, v3_dot(pole, u))); return v3_add(v3_add(s, v3_scale(u, a)), v3_scale(v3_norm(q), h2)); }
/* the shadow: every limb laid on the ground along the sun, from the same joints as the body */
typedef struct { Vec3 a, b; float ra, rb; } Cap; static Cap s_cap[14]; static int s_ncap, s_shade;
static void cap(Vec3 a, Vec3 b, float ra, float rb) { if (s_shade && s_ncap < 14) s_cap[s_ncap++] = (Cap){ a, b, ra, rb }; }
static void arm(Vec3 s, Vec3 h, Vec3 pole, Vec3 fwd, int tx, int sd) {
    static const Ring U[3] = { { -0.29f, 0.044f, 0.048f, 0, 0 }, { -0.12f, 0.056f, 0.060f, 0, 0 }, { 0.03f, 0.060f, 0.066f, 0, 0 } }, F[4] = { { -0.36f, 0.026f, 0.034f, 0, 0 }, { -0.31f, 0.040f, 0.046f, 0, 0 }, { -0.255f, 0.033f, 0.035f, 0, 0 }, { 0.02f, 0.046f, 0.050f, 0, 0 } };
    Vec3 e = elbow(s, h, 0.29f, 0.29f, pole); Mat3 a = bone(s, e, fwd), b = bone(e, h, fwd); cap(s, e, 0.062f, 0.050f); cap(e, h, 0.048f, 0.040f); loft(s, &a, U + (sd < 6), 3 - (sd < 6), sd, tx, 0, 32, 44, 49, 1); loft(e, &b, F, 4, sd, tx, 0, 32, 49, 54, 1);
}
static void leg(Vec3 hip, const Mat3 *u, const Mat3 *l, int tx, int sd, const Mat3 *B) {
    static const Ring T_[3] = { { -0.44f, 0.060f, 0.066f, 0, 0 }, { -0.20f, 0.076f, 0.086f, 0, 0 }, { 0.04f, 0.086f, 0.100f, 0, 0 } }, S[4] = { { -0.45f, 0.050f, 0.056f, 0, 0 }, { -0.30f, 0.048f, 0.054f, 0, 0 }, { -0.16f, 0.060f, 0.070f, 0, -0.012f }, { 0.01f, 0.058f, 0.064f, 0, 0 } }; Vec3 k = v3_add(hip, v3_scale(u->r[1], -0.43f)); cap(hip, k, 0.092f, 0.070f); cap(k, v3_add(k, v3_scale(l->r[1], -0.46f)), 0.066f, 0.056f); loft(hip, u, T_, 3, sd, tx, 32, 64, 44, 52, 0.92f); loft(k, l, S, 4, sd, tx, 32, 64, 52, 62, 0.88f); (void)B;
    box(v3_add(k, v3_scale(l->r[1], -0.44f)), l, -0.045f, 0.045f, -0.05f, 0.035f, -0.06f, 0.165f, TX_SW, 7, 0, 0.9f);
}
static NOINL void chute_draw(Vec3 o, const Mat3 *b) {      /* a dark wing of cloth in seven strips, its lines meeting at the hands */
    for (int k = 0; k < 7; k++) { float a = (k - 3.5f) * 0.30f, c = a + 0.30f; Vec3 p[4] = { at(o, b, v3(sinf(a) * 2.3f, cosf(a) * 2.0f - 0.1f, 0.75f)), at(o, b, v3(sinf(c) * 2.3f, cosf(c) * 2.0f - 0.1f, 0.75f)), at(o, b, v3(sinf(c) * 2.15f, cosf(c) * 1.8f - 0.1f, -0.65f)), at(o, b, v3(sinf(a) * 2.15f, cosf(a) * 1.8f - 0.1f, -0.65f)) }; Vec3 n = v3_norm(v3_cross(v3_sub(p[3], p[0]), v3_sub(p[1], p[0]))); if (n.y < 0) n = v3_scale(n, -1); float l = v3_dot(n, v3_sub(V.pos, p[0])) > 0 ? sunlight(n) : 0.34f + 0.1f * sunlight(n); int c0 = k == 0 || k == 6 ? 0 : k & 1 ? 4 : 2, su = c0; PVx q[4]; for (int i = 0; i < 4; i++) q[i] = pv(p[i], su * 8 + 1 + (i == 1 || i == 2) * 6, 9 + (i >= 2) * 6, l); paint_poly(q, 4, TX_SW, K_CUT, 0);
        if (k == 0 || k == 3 || k == 6) for (int e = -1; e <= 1; e += 2) g_api->scene_add_line(p[k == 6 ? 1 : 0], at(o, b, v3(e * 0.26f * (k == 0 ? 1 : k == 6 ? 1 : 1) * (k == 0 ? -1 : 1) * (k == 3 ? e * e : 1), 0, 0)), RGB(60, 60, 66)); }
}
static NOINL void figure(int o, Vec3 pos, float yaw, float pitch, float phase, float run, int air, float crouch, int item, float swing, float kick, float flash) {
    int tx = o < 0 ? actor_dress(-1 - o) : TX_P1 + o % 3; Mat3 B = yaw_frame(yaw); float dist = v3_len(v3_sub(pos, V.pos)); const float sees = dist * V.tanh / 0.65f; int sd = sees < 7 ? 9 : sees < 10 ? 7 : sees < 34 ? 5 : 4; float s = sinf(phase), bob = fabsf(cosf(phase)) * 0.05f * run; int gun = IS_GUN(item);
    Vec3 hip = v3_add(pos, v3(0, 0.93f - crouch * 0.26f + bob - 0.05f * run - (gun ? 0.03f : 0), 0)); Mat3 T = pitch_frame(roll_frame(B, 0), air ? (air == 2 ? 0.1f : -1.15f) : -0.17f * run - 0.05f); if (!air) T = roll_frame(T, s * 0.04f * run); Mat3 A = pitch_frame(B, pitch); if (flash > 0) hip = v3_sub(hip, v3_scale(B.r[2], 0.05f * flash));
    if (gun && !air) { Mat3 q = yaw_frame(yaw + 0.42f); T = pitch_frame(q, -0.10f - 0.12f * run); }                 /* side on to the aim, the left shoulder leading */
    static const Ring BODY[6] = { { 0.02f, 0.155f, 0.120f, 0, 0 }, { 0.17f, 0.140f, 0.105f, 0, 0 }, { 0.36f, 0.180f, 0.125f, 0, 0.01f }, { 0.48f, 0.195f, 0.118f, 0, 0 }, { 0.545f, 0.135f, 0.095f, 0, 0 }, { 0.60f, 0.062f, 0.066f, 0, 0.01f } }, SKIRT[2] = { { -0.26f, 0.195f, 0.185f, 0, 0 }, { 0.03f, 0.158f, 0.124f, 0, 0 } };
    static const Ring HD[6] = { { -0.02f, 0.058f, 0.066f, 0, -0.01f }, { 0.055f, 0.080f, 0.098f, 0, 0.012f }, { 0.12f, 0.093f, 0.112f, 0, 0.008f }, { 0.185f, 0.096f, 0.112f, 0, 0 }, { 0.235f, 0.070f, 0.080f, 0, 0 }, { 0.258f, 0, 0, 0, 0 } };
    int coat = tx != TX_P3; loft(hip, &T, BODY, 6, sd, tx, 0, 64, 0, 17, 1); if (coat) { Ring k[2] = { SKIRT[0], SKIRT[1] }; k[0].rz += 0.05f * run; k[0].oz = -0.04f * run; if (dist < 60) loft(hip, &T, k, 2, sd, tx, 0, 64, 16, 27, 0.95f); }
    Vec3 nk = at(hip, &T, v3(0, 0.60f, 0.012f)); cap(at(hip, &T, v3(0, -0.12f, 0)), at(hip, &T, v3(0, 0.50f, 0)), 0.16f, 0.18f); cap(at(hip, &T, v3(0, 0.24f, -0.17f)), at(hip, &T, v3(0, 0.52f, -0.17f)), 0.13f, 0.13f); { const Mat3 *q = air == 1 ? &T : &A; cap(at(nk, q, v3(0, -0.03f, 0)), at(nk, q, v3(0, 0.17f, 0)), 0.075f, 0.105f); } loft(nk, air == 1 ? &T : &A, HD, 6, sd, tx, 0, 64, 28, 44, 1.05f);
    if (dist < 40) { box(hip, &T, -0.135f, 0.135f, 0.17f, 0.50f, -0.255f, -0.10f, tx, 1, 7, 1); box(hip, &T, -0.16f, 0.16f, 0.50f, 0.59f, -0.24f, -0.12f, TX_SW, tx == TX_ME ? 0 : 2, 1, 0.9f); if (dist < 12) { box(hip, &T, -0.10f, -0.07f, 0.16f, 0.50f, -0.262f, -0.25f, TX_SW, 7, 0, 1); box(hip, &T, 0.07f, 0.10f, 0.16f, 0.50f, -0.262f, -0.25f, TX_SW, 7, 0, 1); box(hip, &T, -0.135f, 0.135f, 0.34f, 0.36f, -0.262f, -0.25f, TX_SW, 6, 0, 1); } }
    Mat3 L = gun && !air ? yaw_frame(yaw + 0.42f * (1 - run)) : B; for (int k = 0; k < 2; k++) { float q = k ? s : -s, th = air == 1 ? -0.5f + 0.15f * k : air == 2 ? 0.35f + 0.1f * k : q * 0.80f * run + crouch * 0.7f + (gun ? (k ? -0.14f : 0.20f) * (1 - run) : 0), kn = air ? -0.7f : th - (0.22f + 0.95f * fmaxf(0, k ? -cosf(phase) : cosf(phase))) * run - crouch * 1.3f - (gun ? 0.16f * (1 - run) : 0);
        Mat3 u = pitch_frame(L, th), l = pitch_frame(L, kn); leg(at(hip, &L, v3(k ? 0.088f : -0.088f, -0.01f, 0)), &u, &l, tx, sd > 7 ? 7 : sd, &B); }
    Vec3 sR = at(hip, &T, v3(0.195f, 0.49f, 0)), sL = at(hip, &T, v3(-0.195f, 0.49f, 0)), dn = v3(0, -1, 0);
    if (air == 2) { Vec3 g = v3_add(hip, v3(0, 1.10f, 0)); arm(sR, v3_add(g, v3_scale(B.r[0], 0.26f)), v3_scale(B.r[0], 1), B.r[2], tx, sd); arm(sL, v3_add(g, v3_scale(B.r[0], -0.26f)), v3_scale(B.r[0], -1), B.r[2], tx, sd); Mat3 G = roll_frame(B, s * 0.05f); chute_draw(v3_add(hip, v3(0, 1.10f, 0)), &G); return; }
    if (air == 1) { arm(sR, at(sR, &T, v3(0.40f, 0.1f, 0.25f)), dn, B.r[2], tx, sd); arm(sL, at(sL, &T, v3(-0.40f, 0.1f, 0.25f)), dn, B.r[2], tx, sd); return; }
    if (gun) { Mat3 G; Vec3 grip, hl; const float gs = hold_sc(item, g_hold.aim); hold_pose(item, v3(pos.x, hip.y, pos.z), yaw, pitch, run, phase, kick, &g_hold, gs, &grip, &G, &hl); hold_draw(item, grip, &G, gs, dist); { float n, r = item == IT_LAUNCHER ? 0.075f : 0.030f; Vec3 m = hold_last(&n); cap(m, v3_sub(m, v3_scale(G.r[2], n * gs)), r * 0.7f, r * 1.4f); } Vec3 hr = at(grip, &G, v3(0, -0.045f, -0.02f));
        arm(sR, hr, v3_add(v3_scale(B.r[0], 0.7f), v3(0, -0.8f, 0)), B.r[2], tx, sd); arm(sL, hl, v3_add(v3_scale(B.r[0], -0.45f), v3(0, -0.9f, 0)), B.r[2], tx, sd); return; }
    float sw = swing > 0 ? sinf((1 - swing) * PI) : 0; Vec3 hr = at(sR, &B, v3(0.05f, item ? -0.22f : -0.42f + 0.55f * sw, (item ? 0.34f : 0.16f) - s * 0.22f * run + 0.25f * sw)), hl = at(sL, &B, v3(-0.05f, item ? -0.22f : -0.44f, (item ? 0.34f : 0.12f) + s * 0.22f * run)); if (item) { hr = at(sR, &B, v3(0.20f, -0.20f + 0.02f * s * run, 0.30f)); hl = at(sR, &B, v3(-0.06f, -0.24f, 0.36f)); } Vec3 pl = v3_scale(B.r[2], -1); arm(sR, hr, pl, B.r[2], tx, sd); arm(sL, hl, pl, B.r[2], tx, sd);
    if (item) { Mat3 Q = yaw_frame(yaw + PI * 0.5f - 0.25f); thing_draw(item, v3_add(v3_lerp(hl, hr, 0.75f), v3(0, 0.07f, 0)), &Q, item == IT_PAD ? 0.7f : 1.05f); return; }
    Mat3 K = pitch_frame(B, 0.55f - 1.9f * sw - PI * 0.32f); pick_draw(hr, &K);
}
static float s_len[NACT];                                     /* how long the shadow may be for each: walls stop it */
static void oval(Vec3 p, float g, float w) { float h = p.y - g; if (h > 6) return; float c = fmaxf(V.sun.y, 0.2f), L = 0.95f * sqrtf(1 - c * c) / c; if (L > 2.6f) L = 2.6f; Vec3 a = v3_norm(v3(-V.sun.x, 0, -V.sun.z)), e = v3(a.z, 0, -a.x), o = v3_add(p, v3_scale(a, h * 1.2f)), q[8]; for (int k = 0; k < 8; k++) { float an = k * PI / 4; Vec3 r = v3_add(o, v3_add(v3_scale(a, L * 0.8f + cosf(an) * (L * 0.8f + 0.22f) * (0.8f + 0.2f * w)), v3_scale(e, sinf(an) * 0.27f * w))); r.y = fmaxf(g, h < 0.3f ? land_h(r.x, r.z) : g) + 0.03f; q[k] = r; } paint_shadow(q, 8); }
#define SHAPE_IN 14.0f
#define SHAPE_OUT 20.0f
static float foot(Vec3 p, int *flat) { float t = land_h(p.x, p.z), b = build_support(p, p.y + 0.3f); if (t < 0) t = 0; *flat = b > t + 0.12f; return *flat ? b : t; }
static void shade_lay(Vec3 pos, int id, float dist) {          /* lay the joints down; far off the oval grows in */
    int flat; const float g = foot(pos, &flat), h = pos.y - g; if (h > 6 || (flat && V.pos.y < g)) return;      /* on a floor above you: nothing on your ceiling */ const float c = fmaxf(V.sun.y, 0.2f), s0 = sqrtf(1 - c * c), hi = 1.28f * fmaxf(0.3f, 1 - h * 0.09f); const Vec3 a = v3_norm(v3(-V.sun.x, 0, -V.sun.z)); float cot = fminf(s0 / c, 2.3f);
    if (id >= 0) { static uint8_t fr; if (((fr++ + id) & 3) == 0 || s_len[id] == 0) { int p_; float w = h < 1 ? build_ray(v3_add(pos, v3(0, 0.7f, 0)), a, 4.4f, &p_) : 4.4f; s_len[id] = s_len[id] == 0 ? w : approach(s_len[id], w, 0.6f); } cot = fminf(cot, fmaxf(s_len[id] - 0.12f, 0.15f) / 1.85f); }
    const float e_ = 0.4f, gx = flat || h > 0.5f ? 0 : (land_h(pos.x + e_, pos.z) - land_h(pos.x - e_, pos.z)) / (2 * e_), gz = flat || h > 0.5f ? 0 : (land_h(pos.x, pos.z + e_) - land_h(pos.x, pos.z - e_)) / (2 * e_);
    Vec3 p[2]; const Cap *was = 0; for (int i = 0; i < s_ncap; i++) { const Cap *k = &s_cap[i]; const float r[2] = { k->ra * hi, k->rb * hi }; int j = 0; if (was && was->b.x == k->a.x && was->b.y == k->a.y && was->b.z == k->a.z) { p[0] = p[1]; j = 1; } was = k;
        for (; j < 2; j++) { Vec3 q = j ? k->b : k->a; float up = fmaxf(q.y - g, 0), f = up * cot; const float sl = a.x * gx + a.z * gz; if (!flat) f *= clampf(1 / (1 + sl * cot), 0.5f, 1.35f); q.x += a.x * f; q.z += a.z * f; q.y = flat || h > 3 ? g : fmaxf(land_h(q.x, q.z), 0); p[j] = q; }
        float dx = p[1].x - p[0].x, dz = p[1].z - p[0].z, n = sqrtf(dx * dx + dz * dz); if (n < 0.04f) { dx = a.x; dz = a.z; } else { dx /= n; dz /= n; } const float st = 0.75f + 0.5f * cot * fabsf(dx * a.x + dz * a.z); Vec3 o[6]; int no = 0; const int six = k->ra > 0.07f && dist < 9;
        for (int e = 0; e < 6; e++) { const int tip = e == 0 ? -1 : e == 3; if (tip && !six) continue; const int z_ = e > 1 && e < 5; const float w = e == 1 || e == 2 ? 1 : tip ? 0 : -1, R = r[z_], t = six ? tip : z_ ? 0.6f : -0.6f, x = t * dx * R * st - w * dz * R, z = t * dz * R * st + w * dx * R; o[no++] = v3(p[z_].x + x, p[z_].y + x * gx + z * gz + 0.03f, p[z_].z + z); } paint_shadow(o, no); }
    if (dist > SHAPE_IN) oval(pos, g, (dist - SHAPE_IN) / (SHAPE_OUT - SHAPE_IN));
}
static int s_done[NACT];
static void shade_far(void) {                                 /* everyone without a shape: too far away, or not drawn */
    for (int i = 0; i < NACT; i++) { const Actor *a = &g_a[i]; if (s_done[i]) { s_done[i] = 0; continue; } if (a->st == A_OUT || a->st == A_PLANE || dist2d(a->pos, V.pos) > 60 || !in_view(a->pos, 4.5f)) continue; int f; const float g = foot(a->pos, &f); if (!f || V.pos.y > g) oval(a->pos, g, 1); } }
Fallen g_fallen[6];
void fallen_draw(void) {                             /* who is out falls backwards, lies a while, then sinks away */
    for (int i = 0; i < 6; i++) { Fallen *f = &g_fallen[i]; if (f->t <= 0) continue; f->t -= g_dt; if (dist2d(f->p, V.pos) > 60 || !in_view(f->p, 2)) continue; float u = clampf((6 - f->t) / 0.45f, 0, 1); u = u * u; Mat3 B = pitch_frame(yaw_frame(f->yaw), u * 1.50f); int tx = f->outfit >= 100 ? actor_dress(f->outfit - 100) : TX_P1 + f->outfit % 3, sd = dist2d(f->p, V.pos) < 12 ? 8 : 5; g_man = 1; g_lmin = 0.2f; Vec3 hip = v3_add(f->p, v3_add(v3(0, lerpf(0.92f, 0.13f, u) - fmaxf(0, 1 - f->t) * 0.4f, 0), v3_scale(yaw_frame(f->yaw).r[2], -0.5f * u)));
        static const Ring BD[5] = { { -0.2f, 0.185f, 0.13f, 0, 0 }, { 0.17f, 0.150f, 0.105f, 0, 0 }, { 0.40f, 0.190f, 0.12f, 0, 0 }, { 0.545f, 0.13f, 0.095f, 0, 0 }, { 0.60f, 0.06f, 0.06f, 0, 0 } }, HD[4] = { { 0, 0.07f, 0.08f, 0, 0 }, { 0.12f, 0.093f, 0.112f, 0, 0 }, { 0.21f, 0.085f, 0.1f, 0, 0 }, { 0.258f, 0, 0, 0, 0 } }; loft(hip, &B, BD, 5, sd, tx, 0, 64, 0, 27, 1); loft(at(hip, &B, v3(0, 0.6f, 0)), &B, HD, 4, sd, tx, 0, 64, 28, 44, 1);
        for (int k = -1; k <= 1; k += 2) { Mat3 L = roll_frame(B, k * 0.16f), M = pitch_frame(L, -0.25f * u * (k + 1)); leg(at(hip, &B, v3(k * 0.09f, 0, 0)), &L, &M, tx, sd, &B); Vec3 s = at(hip, &B, v3(k * 0.2f, 0.48f, 0)); arm(s, at(hip, &B, v3(k * (0.35f + 0.25f * u), 0.35f + 0.2f * u, 0.05f)), v3(0, -1, 0), B.r[2], tx, sd); } g_man = 0; g_lmin = 0; }
}
int on_glass(const Actor *a) { Vec3 d = v3_sub(actor_chest(a), V.pos); float z = v3_dot(d, V.b.r[2]); return z > 0.5f && fabsf(v3_dot(d, V.b.r[0])) < z * V.tanh && fabsf(v3_dot(d, V.b.r[1])) < z * V.tanh; }
/* someone a dot or two tall: three flat pieces turned to the eye */
static void speck(const Actor *a) {
    static const float P[3][7] = { { 0, 0.92f, 0.17f, 34, 62, 60, 54 }, { 0.90f, 1.50f, 0.23f, 20, 44, 16, 2 }, { 1.48f, 1.80f, 0.11f, 20, 44, 43, 30 } }; const int tx = TX_P1 + a->id % 3; const Vec3 r = v3_norm(v3(V.b.r[0].x, 0, V.b.r[0].z)); const float l = 0.35f + 0.65f * sunlight(v3_scale(V.b.r[2], -1));
    for (int i = 0; i < 3; i++) { const float *p = P[i]; const Vec3 w = v3_scale(r, p[2]); PVx q[4]; for (int k = 0; k < 4; k++) { const int up = k > 1, ri = k == 1 || k == 2; Vec3 o = v3_add(a->pos, v3(0, p[up], 0)); q[k] = pv(ri ? v3_add(o, w) : v3_sub(o, w), p[3 + ri], p[5 + up], l); } paint_poly(q, 4, tx, K_MAN, 0); }
}
void actor_draw(const Actor *a) {
    if (a->st == A_OUT || a->st == A_PLANE) return; float d = v3_len(v3_sub(a->pos, V.pos)); if (d > 260 || !in_view(v3_add(a->pos, v3(0, 1, 0)), 2.5f)) return;
    int air = a->st == A_FALL ? 1 : a->st == A_GLIDE ? 2 : 0; float cl = a->mt > 0 ? sinf(PI * clampf(1 - a->mt / a->mdur, 0, 1)) : 0; const Item *it = &a->inv[a->slot]; int item = a->swing > 0 ? 0 : it->type; if (a->swim) item = 0;
    if (a != ME && !air && d * V.tanh > 0.65f * 70) { speck(a); return; } g_man = 1; g_lmin = a == ME ? 0.22f : MAN_MIN; g_white = a != ME && a->flash > 0.86f; hold_of(a); const int from = paint_mark(); s_ncap = 0; s_shade = d < SHAPE_OUT && !a->swim;
    figure(a == ME ? -1 - a->outfit : a->id, a->pos, a->yaw, a->pitch, a->phase, a->grounded || air ? a->run : 0.6f, air, cl > 0 ? cl * 1.5f : a->land > 0 ? a->land * 3 : a->use > 0 ? 0.4f : 0, item, a->swing, a->kick, a->flash); hold_keep(a->id); g_man = g_white = 0; g_lmin = 0; if (s_shade) { const int mid = paint_mark(); shade_lay(a->pos, a->id, d); paint_first(from, mid); s_shade = 0; s_done[a->id] = 1; }

}
void actor_draw_at(int outfit, Vec3 pos, float yaw, float t, int item) { g_hold = (Hold){ 0, -1, 0, 0, 0, { 0, 0, 0 } }; const int from = paint_mark(); s_ncap = 0; s_shade = 1; figure(-1 - outfit, pos, yaw, 0.03f * sinf(t * 1.3f), 0, 0, 0, 0.04f + 0.04f * sinf(t * 2.1f), item, 0, 0, 0); const int mid = paint_mark(); shade_lay(pos, -1, 0); paint_first(from, mid); s_shade = 0; }
void actor_shadows(void) { shade_far(); }
