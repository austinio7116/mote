/* Ironstride — the mechs: chassis and weapon tables, the walking body, drawing, damage. */
#include "iron.h"
typedef struct {
    const MoteModel *pelvis, *torso, *thigh, *shin, *foot, *arm_l, *arm_r;
    int bird; float hipx, lt, ls, footh, waist;
    Vec3 sh, eye, muz_arm, muz_torso; float radius, stride, knee;
} ChassisMesh;
#include "chassis_meta.h"

const WeaponDef WEAPON[NWEAPON] = {
    /* name              tag     class         kind      salvo dmg   heat   reload range speed tons volleys colour           price */
    { "LIGHT LASER",    "LLAS", WC_ENERGY,    K_BEAM,   1,   3.0f, 0.035f, 1.6f, 160,   0, 0.5f,  0, RGB(255, 60, 50),    600 },
    { "MEDIUM LASER",   "MLAS", WC_ENERGY,    K_BEAM,   1,   5.0f, 0.065f, 2.4f, 270,   0, 1.0f,  0, RGB(90, 255, 110),  1400 },
    { "HEAVY LASER",    "HLAS", WC_ENERGY,    K_BEAM,   1,   9.0f, 0.15f,  3.6f, 420,   0, 5.0f,  0, RGB(90, 170, 255),  3600 },
    { "PULSE LASER",    "PULS", WC_ENERGY,    K_PULSE,  4,   1.7f, 0.085f, 2.0f, 220,   0, 2.0f,  0, RGB(255, 210, 60),  2400 },
    { "ION LANCE",      "ION ", WC_ENERGY,    K_BOLT,   1,  11.0f, 0.24f,  4.5f, 520, 260, 7.0f,  0, RGB(150, 190, 255), 5200 },
    { "FLAMER",         "FLAM", WC_ENERGY,    K_FLAME,  1,   1.2f, 0.045f, 0.35f, 70,   0, 1.0f,  0, RGB(255, 150, 40),   700 },
    { "MACHINE GUN",    "MGUN", WC_BALLISTIC, K_MG,     1,   0.7f, 0.0f,   0.28f, 140,  0, 0.5f, 200, RGB(255, 230, 150), 300 },
    { "AUTOCANNON 30",  "AC30", WC_BALLISTIC, K_SHELL,  3,   1.6f, 0.02f,  1.5f, 480, 330, 6.0f, 45, RGB(255, 220, 120), 2200 },
    { "AUTOCANNON 60",  "AC60", WC_BALLISTIC, K_SHELL,  2,   4.0f, 0.045f, 2.6f, 380, 280, 9.0f, 24, RGB(255, 200, 100), 3800 },
    { "AUTOCANNON 120", "A120", WC_BALLISTIC, K_SHELL,  1,  15.0f, 0.10f,  4.6f, 230, 220, 14.0f, 8, RGB(255, 180, 80),  6200 },
    { "GAUSS RIFLE",    "GAUS", WC_BALLISTIC, K_SLUG,   1,  15.0f, 0.02f,  5.2f, 620, 600, 15.0f, 8, RGB(200, 240, 255), 8000 },
    { "ROCKET POD",     "RCKT", WC_MISSILE,   K_ROCKET, 6,   2.2f, 0.07f,  4.0f, 300, 170, 2.0f,  5, RGB(255, 200, 120), 1200 },
    { "VIPER 4",        "VIP4", WC_MISSILE,   K_SRM,    4,   2.6f, 0.07f,  3.6f, 240, 150, 3.0f,  6, RGB(255, 220, 140), 2000 },
    { "VIPER 6",        "VIP6", WC_MISSILE,   K_SRM,    6,   2.6f, 0.10f,  4.2f, 240, 150, 4.5f,  5, RGB(255, 220, 140), 3200 },
    { "LONGSPEAR 10",   "LS10", WC_MISSILE,   K_LRM,   10,   1.3f, 0.10f,  5.5f, 640, 130, 5.0f,  6, RGB(255, 240, 180), 3600 },
    { "LONGSPEAR 20",   "LS20", WC_MISSILE,   K_LRM,   20,   1.3f, 0.17f,  6.5f, 640, 130, 10.0f, 4, RGB(255, 240, 180), 6800 },
};
const ChassisDef CHASSIS[NCHASSIS] = {
    /* name       mesh class tons speed turn twist rate   armour: HD CT LT RT LA RA LL RL          inner                          sinks hardpoints, price, payload */
    { "KESTREL",  0, 0, 25, 30, 1.7f, 1.9f, 2.6f, { 8, 16, 12, 12, 8, 8, 12, 12 },       { 3, 8, 6, 6, 4, 4, 6, 6 },       10, 4,
      { { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_CT, WC_BALLISTIC }, { S_LT, WC_MISSILE } }, 18000, 9 },
    { "JACKAL",   1, 0, 35, 27, 1.6f, 1.8f, 2.4f, { 9, 22, 16, 16, 11, 11, 17, 17 },     { 3, 11, 8, 8, 5, 5, 8, 8 },      11, 5,
      { { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_CT, WC_ENERGY }, { S_LT, WC_MISSILE }, { S_RT, WC_BALLISTIC } }, 30000, 13 },
    { "LANCER",   2, 1, 45, 22, 1.3f, 1.6f, 2.0f, { 9, 28, 20, 20, 14, 14, 22, 22 },     { 3, 14, 10, 10, 7, 7, 10, 10 },  12, 5,
      { { S_LA, WC_BALLISTIC }, { S_RA, WC_ENERGY }, { S_LT, WC_MISSILE }, { S_RT, WC_ENERGY }, { S_CT, WC_ENERGY } }, 44000, 18 },
    { "VAGRANT",  3, 1, 55, 20, 1.2f, 1.7f, 2.0f, { 9, 32, 24, 24, 16, 16, 26, 26 },     { 3, 18, 12, 12, 8, 8, 12, 12 },  13, 5,
      { { S_LA, WC_MISSILE }, { S_RA, WC_MISSILE }, { S_CT, WC_ENERGY }, { S_CT, WC_ENERGY }, { S_LT, WC_BALLISTIC } }, 58000, 24 },
    { "WARDEN",   4, 2, 65, 16, 1.0f, 1.4f, 1.6f, { 9, 40, 28, 28, 22, 22, 30, 30 },     { 3, 21, 15, 15, 10, 10, 15, 15 }, 15, 7,
      { { S_LA, WC_BALLISTIC }, { S_RA, WC_BALLISTIC }, { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_LT, WC_MISSILE }, { S_RT, WC_MISSILE }, { S_CT, WC_ENERGY } }, 78000, 35 },
    { "RAVAGER",  5, 2, 75, 15, 0.95f, 1.3f, 1.5f, { 9, 46, 32, 32, 26, 26, 34, 34 },    { 3, 24, 17, 17, 12, 12, 17, 17 }, 16, 6,
      { { S_LA, WC_BALLISTIC }, { S_RA, WC_BALLISTIC }, { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_CT, WC_ENERGY }, { S_LT, WC_MISSILE } }, 96000, 42 },
    { "COLOSSUS", 6, 3, 95, 12, 0.75f, 1.2f, 1.3f, { 9, 56, 40, 40, 32, 32, 42, 42 },    { 3, 30, 21, 21, 16, 16, 21, 21 }, 18, 8,
      { { S_RT, WC_BALLISTIC }, { S_LT, WC_MISSILE }, { S_LA, WC_ENERGY }, { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_RA, WC_BALLISTIC }, { S_CT, WC_ENERGY }, { S_HEAD, WC_ENERGY } }, 132000, 60 },
    { "BEHEMOTH", 7, 3, 100, 11, 0.7f, 1.1f, 1.2f, { 9, 62, 44, 44, 34, 34, 44, 44 },    { 3, 32, 22, 22, 17, 17, 22, 22 }, 19, 8,
      { { S_LA, WC_BALLISTIC }, { S_RA, WC_BALLISTIC }, { S_LA, WC_ENERGY }, { S_RA, WC_ENERGY }, { S_LT, WC_MISSILE }, { S_RT, WC_MISSILE }, { S_CT, WC_BALLISTIC }, { S_HEAD, WC_ENERGY } }, 156000, 68 },
    { "RHINO",    8, 4, 40, 14, 0.9f, 3.2f, 1.6f, { 1, 34, 1, 1, 1, 1, 1, 1 },           { 1, 14, 1, 1, 1, 1, 1, 1 },      10, 2,
      { { S_CT, WC_BALLISTIC }, { S_CT, WC_BALLISTIC } }, 0, 0 },
    { "MULE",     9, 4, 30, 13, 0.9f, 0.1f, 0.1f, { 1, 26, 1, 1, 1, 1, 1, 1 },           { 1, 12, 1, 1, 1, 1, 1, 1 },      10, 0, { { 0, 0 } }, 0, 0 },
};
Mech g_mech[MAXMECH];

uint16_t side_col(int side) {
    static const uint16_t C[4] = { RGB(214, 178, 84), RGB(190, 56, 48), RGB(70, 130, 200), RGB(150, 150, 150) };
    return C[side & 3];
}
/* a chassis's measurements; for a mech built larger (a boss), the same scaled, kept per mech */
static ChassisMesh s_scaled[MAXMECH];
static float s_model_k = 1;
static const ChassisMesh *CM(const Mech *m) {
    const ChassisMesh *c = &CHASSIS_MESH[CHASSIS[m->chassis].mesh];
    if (m->scale <= 0 || m->scale == 1.0f) return c;
    ChassisMesh *s = &s_scaled[m->id % MAXMECH]; float k = m->scale;
    *s = *c; s->hipx *= k; s->lt *= k; s->ls *= k; s->footh *= k; s->waist *= k; s->radius *= k;
    s->sh = v3_scale(c->sh, k); s->eye = v3_scale(c->eye, k); s->muz_arm = v3_scale(c->muz_arm, k); s->muz_torso = v3_scale(c->muz_torso, k);
    return s;
}
float mech_radius(const Mech *m) { return CM(m)->radius; }
float mech_height(const Mech *m) { const ChassisMesh *c = CM(m); return c->lt + c->ls + c->footh + c->waist + c->eye.y + 1.0f; }
Vec3 mech_centre(const Mech *m) { const ChassisMesh *c = CM(m); return v3(m->pos.x, m->pos.y + m->hip + c->waist + c->sh.y * 0.7f, m->pos.z); }
int mech_has(const Mech *m, int sec) { return m->inner[sec] > 0; }
int mech_vehicle(const Mech *m) { return CM(m)->bird == 2; }
float mech_health(const Mech *m) {
    const ChassisDef *c = &CHASSIS[m->chassis]; float a = 0, b = 0;
    for (int i = 0; i < NSEC; i++) { a += fmaxf(0, m->armor[i]) + fmaxf(0, m->inner[i]); b += c->armor[i] + c->inner[i]; }
    return a / b;
}
void mech_spawn(int i, int chassis, int side, Vec3 pos, float yaw) {
    Mech *m = &g_mech[i]; const ChassisDef *c = &CHASSIS[chassis];
    memset(m, 0, sizeof *m);
    m->alive = 1; m->id = (uint8_t)i; m->side = (uint8_t)side; m->chassis = (uint8_t)chassis;
    m->pos = pos; m->pos.y = world_h(pos.x, pos.z); m->yaw = yaw; m->target = -1;
    for (int k = 0; k < NSEC; k++) { m->armor[k] = c->armor[k]; m->inner[k] = c->inner[k]; }
    m->sinks = c->sinks; m->skill = 0.5f; m->bay = 255; m->raid = -1;
    const ChassisMesh *g = CM(m); m->hip = g->lt + g->ls + g->footh;
}
void mech_arm(Mech *m, int slot, int type, int group) {
    const ChassisDef *c = &CHASSIS[m->chassis];
    if (slot >= c->nhp) return;
    Weapon *w = &m->wp[slot];
    w->type = (uint8_t)type; w->sec = c->hp[slot].sec; w->group = (uint8_t)group; w->cd = 0; w->burst = 0;
    w->ammo = (int16_t)(WEAPON[type].ammo ? WEAPON[type].ammo * (WEAPON[type].cls == WC_MISSILE ? 2 : 1) : -1);
    if (slot >= m->nwp) m->nwp = (uint8_t)(slot + 1);
}
/* the loadouts a chassis leaves the works with (variant 0), and a couple of others */
void mech_stock(Mech *m, int v) {
    static const uint8_t L[NCHASSIS][3][MAXWP][2] = {       /* { weapon, group } per hardpoint */
        { { { W_MLAS, 1 }, { W_MLAS, 1 }, { W_MG, 2 }, { W_ROCKET, 3 } },   { { W_PULSE, 1 }, { W_PULSE, 1 }, { W_MG, 2 }, { W_SRM4, 3 } },   { { W_SLAS, 1 }, { W_SLAS, 1 }, { W_AC_L, 2 }, { W_ROCKET, 3 } } },
        { { { W_MLAS, 1 }, { W_MLAS, 1 }, { W_SLAS, 1 }, { W_SRM4, 3 }, { W_MG, 2 } },   { { W_PULSE, 1 }, { W_PULSE, 1 }, { W_FLAMER, 2 }, { W_ROCKET, 3 }, { W_AC_L, 2 } },   { { W_LLAS, 1 }, { W_MLAS, 1 }, { W_MLAS, 1 }, { W_SRM4, 3 }, { W_MG, 2 } } },
        { { { W_AC_M, 2 }, { W_MLAS, 1 }, { W_SRM4, 3 }, { W_MLAS, 1 }, { W_SLAS, 1 } },   { { W_AC_L, 2 }, { W_LLAS, 1 }, { W_LRM10, 3 }, { W_MLAS, 1 }, { W_MLAS, 1 } },   { { W_MG, 2 }, { W_PULSE, 1 }, { W_SRM6, 3 }, { W_PULSE, 1 }, { W_FLAMER, 2 } } },
        { { { W_LRM10, 3 }, { W_LRM10, 3 }, { W_MLAS, 1 }, { W_MLAS, 1 }, { W_AC_L, 2 } },   { { W_SRM6, 3 }, { W_SRM6, 3 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_MG, 2 } },   { { W_LRM20, 3 }, { W_ROCKET, 3 }, { W_LLAS, 1 }, { W_MLAS, 1 }, { W_AC_L, 2 } } },
        { { { W_AC_M, 2 }, { W_AC_M, 2 }, { W_MLAS, 1 }, { W_MLAS, 1 }, { W_LRM10, 3 }, { W_LRM10, 3 }, { W_LLAS, 1 } },   { { W_GAUSS, 2 }, { W_AC_L, 2 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_SRM6, 3 }, { W_SRM6, 3 }, { W_MLAS, 1 } },
          { { W_AC_H, 2 }, { W_MG, 2 }, { W_ION, 1 }, { W_MLAS, 1 }, { W_SRM4, 3 }, { W_ROCKET, 3 }, { W_MLAS, 1 } } },
        { { { W_AC_H, 2 }, { W_AC_H, 2 }, { W_MLAS, 1 }, { W_MLAS, 1 }, { W_LLAS, 1 }, { W_SRM6, 3 } },   { { W_GAUSS, 2 }, { W_GAUSS, 2 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_MLAS, 1 }, { W_SRM4, 3 } },
          { { W_AC_M, 2 }, { W_AC_M, 2 }, { W_ION, 1 }, { W_ION, 1 }, { W_MLAS, 1 }, { W_LRM10, 3 } } },
        { { { W_GAUSS, 2 }, { W_LRM20, 3 }, { W_LLAS, 1 }, { W_MLAS, 1 }, { W_LLAS, 1 }, { W_AC_M, 2 }, { W_MLAS, 1 }, { W_SLAS, 1 } },
          { { W_AC_H, 2 }, { W_SRM6, 3 }, { W_ION, 1 }, { W_MLAS, 1 }, { W_ION, 1 }, { W_AC_L, 2 }, { W_PULSE, 1 }, { W_SLAS, 1 } },
          { { W_AC_H, 2 }, { W_LRM20, 3 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_AC_H, 2 }, { W_FLAMER, 1 }, { W_SLAS, 1 } } },
        { { { W_AC_H, 2 }, { W_AC_H, 2 }, { W_LLAS, 1 }, { W_LLAS, 1 }, { W_LRM20, 3 }, { W_LRM20, 3 }, { W_AC_M, 2 }, { W_MLAS, 1 } },
          { { W_GAUSS, 2 }, { W_GAUSS, 2 }, { W_ION, 1 }, { W_ION, 1 }, { W_SRM6, 3 }, { W_SRM6, 3 }, { W_AC_L, 2 }, { W_PULSE, 1 } },
          { { W_AC_M, 2 }, { W_AC_M, 2 }, { W_PULSE, 1 }, { W_PULSE, 1 }, { W_LRM10, 3 }, { W_SRM6, 3 }, { W_GAUSS, 2 }, { W_MLAS, 1 } } },
        { { { W_AC_M, 1 }, { W_MG, 1 } }, { { W_AC_L, 1 }, { W_MG, 1 } }, { { W_AC_H, 1 }, { W_MG, 1 } } },
        { { { 0, 0 } }, { { 0, 0 } }, { { 0, 0 } } },
    };
    const ChassisDef *c = &CHASSIS[m->chassis];
    for (int i = 0; i < c->nhp; i++) mech_arm(m, i, L[m->chassis][v % 3][i][0], L[m->chassis][v % 3][i][1]);
    m->group = 1;
}

/* ------------------------------------------------------------ the walk */
static void leg_pose(const Mech *m, int side, float *thigh, float *shin) {
    const ChassisMesh *c = CM(m); const ChassisDef *d = &CHASSIS[m->chassis];
    float a = clampf(fabsf(m->speed) / d->speed * 1.15f, 0, 1), ph = m->phase + (side ? PI : 0);
    float th = c->stride * a * sinf(ph), lift = c->knee * a * fmaxf(0, cosf(ph)) * 1.4f;
    if (c->bird) { *thigh = 0.62f + th * 0.8f; *shin = -0.5f + th * 0.6f - lift; }
    else { *thigh = 0.10f + th; *shin = -0.14f + th - lift; }
}
static float leg_reach(const Mech *m, int side) {
    const ChassisMesh *c = CM(m); float t, s; leg_pose(m, side, &t, &s);
    if (c->bird == 2) return c->footh;
    return c->lt * cosf(t) + c->ls * cosf(s) + c->footh;
}
void mech_move(Mech *m, float turn, float dt) {
    const ChassisDef *d = &CHASSIS[m->chassis]; const ChassisMesh *c = CM(m);
    for (int i = 0; i < m->nwp; i++) if (m->wp[i].cd > 0) m->wp[i].cd -= dt;
    if (m->flash > 0) m->flash -= dt * 4;
    m->heat = fmaxf(0, m->heat - (m->sinks * 0.0105f - BIOME[g_biome].ambient) * dt * (m->shut > 0 ? 1.6f : 1.0f));
    if (!m->alive) {                                     /* going down: it topples and settles as a wreck */
        if (m->dying < 1) { m->dying = fminf(1, m->dying + dt / 1.3f); if (m->dying >= 1) { fx_boom(mech_centre(m), c->radius * 1.6f); sfx_at(SX_BOOM, m->pos, 1.0f); } }
        m->speed = approach(m->speed, 0, 20 * dt);
        m->pos.y = world_h(m->pos.x, m->pos.z);
        return;
    }
    if (m->shut > 0) { m->shut -= dt; m->thr = 0; turn = 0; if (m->shut <= 0) m->heat = fminf(m->heat, 0.55f); }
    else if (m->heat >= 1.0f) { m->shut = 4.0f; sfx_at(SX_SHUTDOWN, m->pos, 1.0f); if (m == PLAYER) hud_msg("REACTOR SHUTDOWN", 3.0f); }
    float top = d->speed;
    int legs = mech_has(m, S_LL) + mech_has(m, S_RL);
    if (legs < 2) top *= 0.35f;                          /* a leg gone: it drags itself along */
    if (m->heat > 0.8f) top *= 0.8f;
    m->speed = approach(m->speed, m->thr * top, (d->cls < 2 ? 14.0f : 8.0f) * dt);
    m->yaw = wrap_pi(m->yaw + turn * d->turn * (legs < 2 ? 0.5f : 1) * dt);
    m->twist = clampf(m->twist, -d->twist, d->twist);
    m->pitch = clampf(m->pitch, -0.45f, 0.5f);
    Vec3 f = v3(sinf(m->yaw), 0, cosf(m->yaw));
    Vec3 np = v3_add(m->pos, v3_scale(f, m->speed * dt));
    /* steep ground slows it */
    float h0 = world_h(m->pos.x, m->pos.z), h1 = world_h(np.x, np.z), slope = (h1 - h0) / fmaxf(1e-3f, fabsf(m->speed) * dt);
    if (slope > 0.9f) { np = m->pos; m->speed *= 0.6f; }
    else if (slope > 0.35f) np = v3_add(m->pos, v3_scale(f, m->speed * dt * (1 - (slope - 0.35f))));
    if (world_push(&np, c->radius * 0.8f)) m->speed *= 0.9f;
    for (int i = 0; i < MAXMECH; i++) {                  /* and round each other */
        Mech *o = &g_mech[i];
        if (o == m || (!o->alive && o->dying <= 0)) continue;
        float dx = np.x - o->pos.x, dz = np.z - o->pos.z, rr = (c->radius + mech_radius(o)) * 0.8f, d2 = dx * dx + dz * dz;
        if (d2 < rr * rr && d2 > 1e-4f) { float l = sqrtf(d2); np.x += dx / l * (rr - l); np.z += dz / l * (rr - l); }
    }
    m->pos = np; m->pos.y = world_h(np.x, np.z);
    if (fabsf(m->speed) > 0.5f && v3_len2(v3_sub(m->pos, PLAYER->pos)) < 190.0f * 190.0f) world_trample(m->pos, c->radius * 0.75f + 1.0f, m->yaw, m == PLAYER);
    /* the stride: one cycle is two steps, each the reach of a swinging leg */
    float step = 2.0f * (c->lt + c->ls) * sinf(c->stride) * 1.15f;
    float before = m->phase;
    m->phase += m->speed / step * PI * dt;
    if (m->phase > 2 * PI) m->phase -= 2 * PI; if (m->phase < 0) m->phase += 2 * PI;
    /* a foot comes down each time the cycle passes a quarter and three quarters */
    int a = (int)floorf((before + PI * 0.5f) / PI), b = (int)floorf((m->phase + PI * 0.5f) / PI);
    if (a != b && fabsf(m->speed) > 1.0f && c->bird != 2) {
        m->step_l ^= 1;
        float w = d->tons / 95.0f;
        /* your footfalls, and those of anything walking close by: every mech on the field stepping was a constant patter */
        if (m == PLAYER) sfx(SX_STEP, 0.4f + 0.6f * w);
        else if (v3_len(v3_sub(m->pos, PLAYER->pos)) < 70) sfx_at(SX_STEP, m->pos, 0.5f * w);
        if (m == PLAYER) g_shake += 0.25f + 0.5f * w;
    }
    m->hip = fmaxf(leg_reach(m, 0), leg_reach(m, 1));
}
/* where everything is: the hip and the legs' frame, the torso's origin and frame, the arms' frame */
void mech_frames(const Mech *m, Vec3 *hip, Mat3 *legs, Vec3 *torso_o, Mat3 *torso, Mat3 *arms) {
    const ChassisMesh *c = CM(m);
    Mat3 L = yaw_frame(m->yaw);
    float sway = sinf(m->phase) * 0.035f * clampf(fabsf(m->speed) / CHASSIS[m->chassis].speed, 0, 1);
    Vec3 h = v3(m->pos.x, m->pos.y + m->hip, m->pos.z);
    if (m->dying > 0 && c->bird != 2) {                  /* toppling forward about its feet */
        float a = m->dying * m->dying * 1.45f;
        L = pitch_frame(L, -a);
        h = v3_add(m->pos, v3_scale(L.r[1], m->hip * (1 - 0.35f * m->dying)));
    }
    Mat3 T = yaw_frame(m->yaw + m->twist);
    if (m->dying > 0 && c->bird != 2) T = pitch_frame(T, -m->dying * m->dying * 1.45f);
    T = roll_frame(T, sway);
    *hip = h; *legs = L;
    *torso_o = v3_add(h, v3_scale(L.r[1], c->waist));
    *torso = pitch_frame(T, m->pitch * 0.35f);
    *arms = pitch_frame(T, m->pitch);
}
Vec3 mech_eye(const Mech *m, Mat3 *cam) {
    const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A;
    mech_frames(m, &hip, &L, &to, &T, &A);
    if (cam) { *cam = pitch_frame(yaw_frame(m->yaw + m->twist), m->pitch); *cam = roll_frame(*cam, sinf(m->phase) * 0.02f * clampf(fabsf(m->speed) / CHASSIS[m->chassis].speed, 0, 1)); }
    return at(to, &T, c->eye);
}
Vec3 mech_muzzle(const Mech *m, int wp) {
    const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A;
    mech_frames(m, &hip, &L, &to, &T, &A);
    int sec = m->wp[wp].sec;
    float off = ((wp * 5) % 3 - 1) * 0.25f;                /* weapons sharing a place sit a little apart */
    if (c->bird == 2) return at(to, &T, v3(wp ? 0.9f : 0, c->muz_torso.y, c->muz_torso.z));
    if (sec == S_LA || sec == S_RA) {
        Vec3 sh = at(to, &T, v3(sec == S_LA ? -c->sh.x : c->sh.x, c->sh.y, c->sh.z));
        return at(sh, &A, v3(c->muz_arm.x + off, c->muz_arm.y, c->muz_arm.z));
    }
    float x = sec == S_LT ? -fabsf(c->muz_torso.x) - 0.6f : sec == S_RT ? fabsf(c->muz_torso.x) + 0.6f : 0;
    if (c->muz_torso.x != 0 && (sec == S_LT || sec == S_RT)) x = sec == S_LT ? -fabsf(c->muz_torso.x) : fabsf(c->muz_torso.x);
    return at(to, &T, v3(x + off * 0.5f, sec == S_HEAD ? c->eye.y + 0.3f : c->muz_torso.y, c->muz_torso.z));
}

/* ------------------------------------------------------------ drawing */
#define HULL_KEY 0xF81F
#define GLOW_KEY RGB(255, 90, 40)
/* A part, drawn face by face with the game's own light: the sun, a fill from where you stand (so
 * what you look at is never a black shape), and the haze of distance. hull: the paint for this
 * side; all: one colour for everything (a wreck, or far off). */
static Vec3 s_wv[256];
static NOINL void model(const MoteModel *md, Vec3 pos, const Mat3 *b, uint16_t hull, uint16_t all, float dist) {
    for (int i = 0; i < md->count; i++) {
        const Mesh *me = &md->chunks[i];
        float sc = me->scale * (1.0f / 127.0f) * s_model_k;
        for (int v = 0; v < me->nverts; v++) s_wv[v] = at(pos, b, v3(me->verts[v].x * sc, me->verts[v].y * sc, me->verts[v].z * sc));
        uint16_t base = all ? all : me->color == HULL_KEY ? hull : me->color;
        int glow = !all && me->color == GLOW_KEY;
        for (int f = 0; f < me->nfaces; f++) {
            const MeshFace *fc = &me->faces[f];
            Vec3 n = v3_add(v3_scale(b->r[0], fc->nx * (1.0f / 127)), v3_add(v3_scale(b->r[1], fc->ny * (1.0f / 127)), v3_scale(b->r[2], fc->nz * (1.0f / 127))));
            Vec3 tc = v3_sub(V.pos, s_wv[fc->a]);
            float facing = v3_dot(n, tc);
            if (facing <= 0) continue;
            float k = glow ? 1.0f : 0.36f + 0.5f * fmaxf(0, v3_dot(n, V.sun)) + 0.2f * facing / (v3_len(tc) + 1e-3f);
            int ki = (int)(k * 32); if (ki > 32) ki = 32;
            add_tri(s_wv[fc->a], s_wv[fc->b], s_wv[fc->c], view_fog(scale565(base, ki), dist));
        }
    }
}
NOINL void mech_draw(const Mech *m) {
    const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A;
    float dist = v3_len(v3_sub(m->pos, V.pos));
    if (dist > V.fog1 + 20) return;
    { Vec3 d = v3_sub(mech_centre(m), V.pos); float z = v3_dot(d, V.b.r[2]); if (z < -12 * (m->scale > 1 ? m->scale : 1) || fabsf(v3_dot(d, V.b.r[0])) > z * V.tanh + 14 * (m->scale > 1 ? m->scale : 1)) return; }
    mech_frames(m, &hip, &L, &to, &T, &A);
    s_model_k = m->scale > 0 ? m->scale : 1;
    uint16_t hull = m->boss && m->side == 1 ? RGB(128, 64, 170) : side_col(m->side), all = 0;      /* a boss or a marked target wears purple */
    if (m->flash > 0) hull = mix565(hull, 0xFFFF, (int)(clampf(m->flash, 0, 1) * 26));
    if (!m->alive && m->dying >= 1) all = RGB(44, 40, 40);                          /* a burnt-out wreck */
    model(c->pelvis, hip, &L, hull, all, dist);
    if (mech_has(m, S_CT) || !m->alive) model(c->torso, to, &T, hull, all, dist);
    if (c->bird == 2) { if (dist < 260) g_api->scene_add_shadow(v3(m->pos.x, m->pos.y + 0.1f, m->pos.z), c->radius * 1.3f, 0.5f); return; }
    for (int s = 0; s < 2; s++) {
        if (!mech_has(m, s ? S_RA : S_LA)) continue;
        model(s ? c->arm_r : c->arm_l, at(to, &T, v3(s ? c->sh.x : -c->sh.x, c->sh.y, c->sh.z)), &A, hull, all, dist);
    }
    for (int s = 0; s < 2; s++) {
        float ta, sa; leg_pose(m, s, &ta, &sa);
        int gone = !mech_has(m, s ? S_RL : S_LL);
        if (gone) { ta = 0.5f; sa = -1.2f; }                                         /* a wrecked leg hangs bent */
        Vec3 hj = at(hip, &L, v3(s ? c->hipx : -c->hipx, 0, 0));
        Mat3 tf = pitch_frame(L, ta), sf = pitch_frame(L, sa);
        Vec3 knee = v3_add(hj, v3_scale(tf.r[1], -c->lt)), ankle = v3_add(knee, v3_scale(sf.r[1], -c->ls));
        model(c->thigh, hj, &tf, hull, all, dist); model(c->shin, knee, &sf, hull, all, dist); model(c->foot, ankle, &L, hull, all, dist);
    }
    if (dist < 260) g_api->scene_add_shadow(v3(m->pos.x, m->pos.y + 0.1f, m->pos.z), c->radius * 1.3f, 0.5f);
}

void mech_draw_at(int chassis, int side, Vec3 pos, float yaw, float phase) {
    static Mech show;
    memset(&show, 0, sizeof show);
    show.alive = 1; show.chassis = (uint8_t)chassis; show.side = (uint8_t)side; show.pos = pos; show.yaw = yaw; show.phase = phase;
    for (int k = 0; k < NSEC; k++) show.inner[k] = 1;
    show.hip = fmaxf(leg_reach(&show, 0), leg_reach(&show, 1));
    mech_draw(&show);
}
/* ------------------------------------------------------------ being hit */
int mech_ray(const Mech *m, Vec3 from, Vec3 dir, float maxd, float *t) {
    float r = CM(m)->radius * 0.85f;
    float ox = from.x - m->pos.x, oz = from.z - m->pos.z;
    float a = dir.x * dir.x + dir.z * dir.z, b = ox * dir.x + oz * dir.z, c = ox * ox + oz * oz - r * r;
    if (a < 1e-6f) return 0;
    float disc = b * b - a * c;
    if (disc < 0) return 0;
    float s = sqrtf(disc), t0 = (-b - s) / a, t1 = (-b + s) / a;
    if (t1 < 0 || t0 > maxd) return 0;
    float lo = m->pos.y, hi = m->pos.y + m->hip + CM(m)->waist + CM(m)->eye.y + 1.2f;
    /* through the column somewhere between going in and coming out? */
    float ya = from.y + dir.y * fmaxf(t0, 0), yb = from.y + dir.y * fminf(t1, maxd);
    if ((ya < lo && yb < lo) || (ya > hi && yb > hi)) return 0;
    float th = fmaxf(t0, 0);
    if (ya < lo || ya > hi) { if (fabsf(dir.y) < 1e-5f) return 0; th = ((ya < lo ? lo : hi) - from.y) / dir.y; }
    if (th > maxd) return 0;
    *t = th; return 1;
}
static void kill(Mech *m, int from) {
    if (!m->alive) return;
#ifdef MOTE_HOST
    if (getenv("IRON_DEATHS") && m == PLAYER) { fprintf(stderr, "PLAYER KILLED by %d:", from); for (int k = 0; k < NSEC; k++) fprintf(stderr, " %.0f/%.0f", m->armor[k], m->inner[k]); fprintf(stderr, "\n"); }
#endif
    m->alive = 0; m->dying = 0.001f; m->thr = 0;
    fx_boom(mech_centre(m), CM(m)->radius * 2.2f);
    sfx_at(SX_BIGBOOM, m->pos, 1.0f);
    (void)from;
}
static void section_hit(Mech *m, int sec, float dmg, int from) {
    static const int8_t INWARD[NSEC] = { -1, -1, S_CT, S_CT, S_LT, S_RT, S_LT, S_RT };
    for (int guard = 0; guard < 4 && dmg > 0 && sec >= 0; guard++) {
        if (m->inner[sec] <= 0) { sec = INWARD[sec]; continue; }           /* already gone: it goes on inward */
        float a = fminf(m->armor[sec], dmg); m->armor[sec] -= a; dmg -= a;
        if (dmg <= 0) break;
        float b = fminf(m->inner[sec], dmg); m->inner[sec] -= b; dmg -= b;
        if (m->inner[sec] <= 0) {
            m->inner[sec] = 0;
            fx_boom(mech_centre(m), 3.0f);
            if (sec == S_LT) { m->inner[S_LA] = 0; m->armor[S_LA] = 0; }   /* a side gone takes its arm */
            if (sec == S_RT) { m->inner[S_RA] = 0; m->armor[S_RA] = 0; }
            if (sec == S_CT || sec == S_HEAD) { kill(m, from); return; }
            if (!mech_has(m, S_LL) && !mech_has(m, S_RL)) { kill(m, from); return; }
            if (m == PLAYER) hud_msg(sec == S_LA ? "LEFT ARM DESTROYED" : sec == S_RA ? "RIGHT ARM DESTROYED" : sec == S_LT ? "LEFT TORSO DESTROYED" : sec == S_RT ? "RIGHT TORSO DESTROYED" : "LEG DESTROYED", 2.5f);
        }
        sec = INWARD[sec];
    }
}
void mech_hit(Mech *m, Vec3 p, float dmg, int from) {
    if (!m->alive) return;
    const ChassisMesh *c = CM(m);
    Mat3 T = yaw_frame(m->yaw + m->twist), L = yaw_frame(m->yaw);
    Vec3 d = v3_sub(p, m->pos);
    float lx = v3_dot(d, T.r[0]) / c->sh.x + srnd() * 0.45f, h = d.y;      /* a walking target: hits wander across the plate */
    dmg *= 0.6f;                                                             /* armour shrugs off more than the raw figures */
    if (m->side != 1 && from >= 0 && from < MAXMECH && g_mech[from].side == 1 && g_co.run.active) dmg *= g_co.run.world == 0 ? 0.75f : g_co.run.world == 1 ? 0.9f : 1.0f;   /* the first worlds go easier on you */
    int sec;
    if (c->bird == 2) sec = S_CT;
    else if (h < m->hip * 0.92f) sec = v3_dot(d, L.r[0]) < 0 ? S_LL : S_RL;
    else if (fabsf(lx) > 0.72f) sec = lx < 0 ? S_LA : S_RA;
    else if (fabsf(lx) < 0.3f) sec = (h > m->hip + c->waist + c->eye.y - 0.4f && (rnd() & 7) == 0) || (rnd() & 31) == 0 ? S_HEAD : S_CT;
    else sec = lx < 0 ? S_LT : S_RT;
    if ((sec == S_LA || sec == S_RA) && !mech_has(m, sec)) sec = sec == S_LA ? S_LT : S_RT;
    if (v3_dot(d, T.r[2]) < -0.4f * c->radius && sec >= S_CT && sec <= S_RT) dmg *= 1.4f;     /* from behind: thinner plate */
    section_hit(m, sec, dmg, from);
    m->flash = 1;
    if (m == PLAYER) { g_shake += 0.6f + dmg * 0.12f; sfx(SX_HIT, 0.9f); if (g_api->rumble) g_api->rumble(0.5f, 90); }
    if (m->ai && m->target < 0 && from >= 0 && from < MAXMECH) m->target = (int8_t)from;
}
