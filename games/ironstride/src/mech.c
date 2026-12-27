/* Ironstride — the mechs: chassis and weapon tables, the walking body, drawing, damage. */
#include "iron.h"
typedef struct { const MoteModel *md, *fine; } Shape;          /* a part, and the small detail on it that is only drawn close to (0: none) */
typedef struct {
    Shape pelvis, torso, thigh, shin, foot, arm_l, arm_r;
    int bird; float hipx, lt, ls, footh, waist;
    Vec3 sh, eye, m_arm, m_side, m_ct, m_head; float ws, radius, stride, knee;   /* where weapons are hung: a forearm (from its shoulder), a side, the chest, by the head; ws: how big they are */
} ChassisMesh;
#include "chassis_meta.h"

const WeaponDef WEAPON[NWEAPON] = {
    /* name              tag     class         kind      salvo dmg   heat   reload range speed tons volleys colour           price */
    { "LIGHT LASER",    "LLAS", WC_ENERGY,    K_BEAM,   1,   3.0f, 0.035f, 1.6f, 160,   0, 0.5f,  0, RGB(255, 60, 50),    600 },
    { "MEDIUM LASER",   "MLAS", WC_ENERGY,    K_BEAM,   1,   5.0f, 0.065f, 2.4f, 270,   0, 1.0f,  0, RGB(90, 255, 110),  1400 },
    { "HEAVY LASER",    "HLAS", WC_ENERGY,    K_BEAM,   1,   9.0f, 0.15f,  3.6f, 420,   0, 5.0f,  0, RGB(90, 170, 255),  3600 },
    { "PULSE LASER",    "PULS", WC_ENERGY,    K_PULSE,  4,   1.7f, 0.085f, 2.0f, 220,   0, 2.0f,  0, RGB(255, 210, 60),  2400 },
    { "ION LANCE",      "ION",  WC_ENERGY,    K_BOLT,   1,  11.0f, 0.24f,  4.5f, 520, 260, 7.0f,  0, RGB(150, 190, 255), 5200 },
    { "FLAMER",         "FLAM", WC_ENERGY,    K_FLAME,  1,   1.2f, 0.045f, 0.35f, 70,   0, 1.0f,  0, RGB(255, 150, 40),   700 },
    { "MACHINE GUN",    "MG",   WC_BALLISTIC, K_MG,     1,   0.7f, 0.0f,   0.28f, 140,  0, 0.5f, 200, RGB(255, 230, 150), 300 },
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
    s->sh = v3_scale(c->sh, k); s->eye = v3_scale(c->eye, k); s->m_arm = v3_scale(c->m_arm, k); s->m_side = v3_scale(c->m_side, k); s->m_ct = v3_scale(c->m_ct, k); s->m_head = v3_scale(c->m_head, k); s->ws *= k;
    return s;
}
float mech_radius(const Mech *m) { return CM(m)->radius; }
float mech_height(const Mech *m) { const ChassisMesh *c = CM(m); return c->lt + c->ls + c->footh + c->waist + c->eye.y + 1.0f; }
Vec3 mech_centre(const Mech *m) { const ChassisMesh *c = CM(m); return v3(m->pos.x, m->pos.y + m->hip + c->waist + c->sh.y * 0.7f, m->pos.z); }
int mech_has(const Mech *m, int sec) { return sec < NSEC && m->inner[sec] > 0; }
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
    float a = fmaxf(clampf(fabsf(m->speed) / d->speed * 1.15f, 0, 1), m->pace * 0.35f), ph = m->phase + (side ? PI : 0);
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
    for (int i = 0; i < m->nwp; i++) m->wp[i].kick = fmaxf(0, m->wp[i].kick - dt * 5);
    for (int s = 0; s < 2; s++) m->kick[s] = fmaxf(0, m->kick[s] - dt * 4.5f);
    m->land = fmaxf(0, m->land - dt * 4);
    m->heat = fmaxf(0, m->heat - (m->sinks * 0.0105f - BIOME[g_biome].ambient) * dt * (m->shut > 0 ? 1.6f : 1.0f));
    if (!m->alive) {                                     /* going down: it topples and settles as a wreck */
        if (m->dying < 1) { m->dying = fminf(1, m->dying + dt / 1.3f); if (m->dying >= 1) { Vec3 mid = v3_add(m->pos, v3(0, 2, 0)); fx_boom(mid, c->radius * 1.3f); fx_dust(mid, c->radius * 1.4f, 8); ground_mark(m->pos, c->radius * 1.7f, 11); sfx_at(SX_BOOM, m->pos, 1.0f); } }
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
    float step = c->bird == 2 ? 4.0f : 2.0f * (c->lt + c->ls) * sinf(c->stride) * 1.15f;       /* (wheels and tracks have no legs to measure) */
    float before = m->phase; m->pace = approach(m->pace, turn != 0 ? 1 : 0, 3 * dt);
    m->phase += (m->speed + (fabsf(m->speed) < 2.5f && turn != 0 ? c->hipx * d->turn * 1.6f : 0)) / step * PI * dt;          /* turning on the spot it steps round */
    if (m->phase > 2 * PI) m->phase -= 2 * PI; if (m->phase < 0) m->phase += 2 * PI;
    /* a foot comes down each time the cycle passes a quarter and three quarters */
    int a = (int)floorf((before + PI * 0.5f) / PI), b = (int)floorf((m->phase + PI * 0.5f) / PI);
    if (a != b && (fabsf(m->speed) > 1.0f || turn != 0) && c->bird != 2) {
        m->step_l ^= 1; m->land = 1;
        { Mat3 l = yaw_frame(m->yaw); Vec3 fp = at(m->pos, &l, v3((b & 1) ? c->hipx : -c->hipx, 0, c->lt * 0.5f * clampf(m->speed / d->speed, -1, 1))); fp.y = world_h(fp.x, fp.z); ground_mark(fp, 0.45f + c->radius * 0.24f, 7); if (v3_len2(v3_sub(fp, V.pos)) < 200 * 200) fx_dust(fp, 0.7f + c->radius * 0.4f, d->cls > 1 ? 3 : 2); }
        float w = d->tons / 95.0f;
        /* your footfalls, and those of anything walking close by: every mech on the field stepping was a constant patter */
        /* at speed a foot lands four to eight times a second, which is a clatter: only those that keep a heavy walking pace are heard */
        if (m == PLAYER) { static float last; const float t = g_mission_t; if (t < last || t - last > 0.42f + 0.33f * w) { last = t; sfx_at2(SX_STEP, m->pos, 0.4f + 0.6f * w, (0.6f - w) * 5); } }
        else if (v3_len(v3_sub(m->pos, PLAYER->pos)) < 70) sfx_at(SX_STEP, m->pos, 0.5f * w);
        if (m == PLAYER) g_shake += 0.25f + 0.5f * w;
    }
    m->hip = fmaxf(leg_reach(m, 0), leg_reach(m, 1));
}
/* where everything is: the hip and the legs' frame, the torso's origin and frame, the arms' frame */
void mech_frames(const Mech *m, Vec3 *hip, Mat3 *legs, Vec3 *torso_o, Mat3 *torso, Mat3 *arms) {
    const ChassisMesh *c = CM(m);
    Mat3 L = yaw_frame(m->yaw);
    float sway = sinf(m->phase) * 0.055f * clampf(fabsf(m->speed) / CHASSIS[m->chassis].speed, 0, 1);
    Vec3 h = v3_add(v3(m->pos.x, m->pos.y + m->hip - m->land * m->land * 0.035f * m->hip * (c->bird == 2 ? 0 : 1), m->pos.z), v3_scale(L.r[0], -sway * m->hip * 0.6f));       /* it settles on to each foot, and leans over it */
    if (m->dying > 0 && c->bird != 2) {                  /* toppling forward about its feet */
        float a = m->dying * m->dying * 1.45f;
        L = m->fall == 1 ? pitch_frame(L, a) : m->fall >= 2 ? roll_frame(L, m->fall == 2 ? a : -a) : pitch_frame(L, -a);
        h = v3_add(m->pos, v3_scale(L.r[1], m->hip * (1 - 0.35f * m->dying)));
    }
    Mat3 T = yaw_frame(m->yaw + m->twist);
    if (m->dying > 0 && c->bird != 2) { float a = m->dying * m->dying * 1.45f; T = m->fall == 1 ? pitch_frame(T, a) : m->fall >= 2 ? roll_frame(T, m->fall == 2 ? a : -a) : pitch_frame(T, -a); }
    T = roll_frame(T, sway * 0.6f); T = pitch_frame(T, (m->kick[0] + m->kick[1]) * 0.035f - m->land * 0.02f);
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
/* where a weapon is hung: from the shoulder if it is in an arm, else from the waist. Two or three in the same place sit side by side */
static Vec3 mount(const Mech *m, const ChassisMesh *c, int wp) {
    int sec = m->wp[wp].sec, k = 0, n = 0; for (int i = 0; i < m->nwp; i++) if (m->wp[i].sec == sec) { if (i < wp) k++; n++; }
    float s = c->ws, sg = sec == S_LA || sec == S_LT ? -1 : 1, o = n > 1 ? k - (n - 1) * 0.5f : 0;
    if (sec == S_LA || sec == S_RA) return v3(c->m_arm.x + sg * o * 0.1f * s, c->m_arm.y - o * 0.62f * s, c->m_arm.z);
    if (sec == S_LT || sec == S_RT) return v3(sg * c->m_side.x, c->m_side.y + o * 0.6f * s, c->m_side.z);
    if (sec == S_HEAD) return c->m_head;
    return v3(n > 1 ? sg * o * 2 * fmaxf(c->m_ct.x, 0.45f * s) : c->m_ct.x, c->m_ct.y, c->m_ct.z);
}
Vec3 mech_muzzle(const Mech *m, int wp) {
    const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A;
    mech_frames(m, &hip, &L, &to, &T, &A);
    int sec = m->wp[wp].sec;
    if (c->bird == 2) return at(to, &T, v3(wp ? 0.9f : 0, c->m_ct.y, c->m_ct.z));
    Vec3 p = mount(m, c, wp); p.z += WEAPON_MESH[m->wp[wp].type].len * c->ws;
    if (sec == S_LA || sec == S_RA) return at(at(to, &T, v3(sec == S_LA ? -c->sh.x : c->sh.x, c->sh.y, c->sh.z)), &A, p);
    return at(to, &T, p);
}

/* ------------------------------------------------------------ drawing */
/* The models' colours that stand for something: the paint, a darker coat of it, the side's marking, a weapon's light */
#define KEY(b) (uint16_t)(0xF800 | (b))
enum { K_HULL = 31, K_HUL2 = 27, K_ACC = 23, K_LENS = 19 };
#define FINE_AT 46.0f
typedef struct { uint16_t hull, hul2, acc, lens, all; float dist; } Paint;
/* A part, drawn face by face with the game's light: the sun, the sky from above, a fill from where you stand (so what you look at is
 * never a black shape), the glint of the sun on paint, metal and glass, and the haze of distance. all: one colour for everything (a wreck) */
static Vec3 s_wv[256];
static NOINL void model1(const MoteModel *md, Vec3 pos, const Mat3 *b, const Paint *q) {
    const float dist = q->dist; Vec3 eye = v3_norm(v3_sub(V.pos, pos)), half = v3_norm(v3_add(V.sun, eye));
    const void *done = 0;
    for (int i = 0; i < md->count; i++) {
        const Mesh *me = &md->chunks[i]; const uint16_t key = me->color;
        if (dist > 170 && ((key & 0xF800) < 0x4000 || (key & 0xF800) == 0x7800)) continue;       /* far off, joints and barrels go too */
        const float u = 1.0f / 127;
        if (me->verts != done) { done = me->verts; const float sc = me->scale * (1.0f / 127.0f) * s_model_k; const Vec3 r0 = v3_scale(b->r[0], sc), r1 = v3_scale(b->r[1], sc), r2 = v3_scale(b->r[2], sc);
        for (int v = 0; v < me->nverts; v++) { float x = me->verts[v].x, y = me->verts[v].y, z = me->verts[v].z; s_wv[v] = v3(pos.x + r0.x * x + r1.x * y + r2.x * z, pos.y + r0.y * x + r1.y * y + r2.y * z, pos.z + r0.z * x + r1.z * y + r2.z * z); } }       /* all the colours of a part share one list of points */
        int own = key >= KEY(K_LENS) && (key & 0xFFE0) == 0xF800, glow = 0, shine = 5; uint16_t base = key;
        if (own) { base = key == KEY(K_HULL) ? q->hull : key == KEY(K_HUL2) ? q->hul2 : key == KEY(K_ACC) ? q->acc : q->lens; glow = key == KEY(K_LENS); }
        else if (key >= 0xF000) { glow = (key & 0x07E0) < 0x0400; shine = 16; } else if (key > 0x7000) shine = 12;           /* vents; the canopy; bright steel */
        if (q->all) { base = own && !glow ? q->all : scale565(q->all, 22); glow = 0; shine = 0; }
        for (int f = 0; f < me->nfaces; f++) {
            const MeshFace *fc = &me->faces[f]; const float nx = fc->nx * u, ny = fc->ny * u, nz = fc->nz * u;
            const Vec3 n = v3(b->r[0].x * nx + b->r[1].x * ny + b->r[2].x * nz, b->r[0].y * nx + b->r[1].y * ny + b->r[2].y * nz, b->r[0].z * nx + b->r[1].z * ny + b->r[2].z * nz), *a = &s_wv[fc->a];
            if (n.x * (V.pos.x - a->x) + n.y * (V.pos.y - a->y) + n.z * (V.pos.z - a->z) <= 0) continue;
            uint16_t c = base;
            if (!glow) {
                float s = v3_dot(n, V.sun), h = v3_dot(n, half), k = (g_indoor ? 0.52f : 0.36f) + 0.09f * n.y + 0.13f * v3_dot(n, eye) + (s > 0 ? 0.52f * s : 0); int ki = (int)(k * 32); if (ki > 32) ki = 32; if (ki < 5) ki = 5;
                c = scale565(base, ki); if (h > 0.9f && s > 0) c = mix565(c, 0xFFFF, (int)((h - 0.9f) * 10 * shine));
            }
            add_tri(*a, s_wv[fc->b], s_wv[fc->c], view_fog(c, dist));
        }
    }
}
static void model(const Shape *s, Vec3 pos, const Mat3 *b, const Paint *q) { model1(s->md, pos, b, q); if (s->fine && q->dist < FINE_AT) model1(s->fine, pos, b, q); }
static const uint16_t ACC_COL[4] = { RGB(236, 236, 226), RGB(30, 28, 32), RGB(240, 196, 60), RGB(210, 90, 40) };
static void paint(Paint *q, const Mech *m, int sec) {             /* the coat of one part, as battered as that part is */
    uint16_t h = m->boss && m->side == 1 ? RGB(128, 64, 170) : side_col(m->side);      /* a boss or a marked target wears purple */
    float full = CHASSIS[m->chassis].armor[sec], left = full > 0 ? clampf(m->armor[sec] / full, 0, 1) : 1;
    h = mix565(h, RGB(48, 42, 40), (int)((1 - left) * 21)); q->acc = mix565(ACC_COL[m->side & 3], RGB(48, 42, 40), (int)((1 - left) * 26)); q->hul2 = mix565(scale565(h, 22), RGB(60, 66, 80), 6);
    if (m->flash > 0) { int f = (int)(clampf(m->flash, 0, 1) * 14); h = mix565(h, 0xFFFF, f); q->hul2 = mix565(q->hul2, 0xFFFF, f); }
    q->hull = h;
}
/* ---- pieces shot off a mech: they tumble, trail smoke, and lie where they land */
typedef struct { const Shape *md; Vec3 p, v, spin; Mat3 b; float k, t, r; Paint q; } Chunk;
#define NCHUNK 10
static Chunk s_chunk[NCHUNK]; static int s_nextchunk;
void chunks_reset(void) { memset(s_chunk, 0, sizeof s_chunk); }
static void chunk_fly(const Mech *m, const Shape *md, Vec3 p, const Mat3 *b, float k, int sec, float up) {
    Chunk *c = &s_chunk[s_nextchunk]; s_nextchunk = (s_nextchunk + 1) % NCHUNK; Vec3 out = v3_sub(p, mech_centre(m)); out.y = 0; out = v3_scale(out, 1 / (v3_len(out) + 0.5f));
    c->md = md; c->p = p; c->b = *b; c->k = k; c->t = 0.001f; c->r = 0.5f * k; paint(&c->q, m, sec); c->q.all = 0; c->q.lens = RGB(60, 60, 70);
    c->q.hull = mix565(c->q.hull, RGB(48, 42, 40), 10); c->v = v3(out.x * (5 + frnd() * 7) + srnd() * 3, up + frnd() * 6, out.z * (5 + frnd() * 7) + srnd() * 3); c->spin = v3(srnd() * 5, srnd() * 3, srnd() * 5);
}
NOINL void chunks_update(float dt) {
    for (int i = 0; i < NCHUNK; i++) {
        Chunk *c = &s_chunk[i]; if (c->t <= 0) continue; c->t += dt; if (c->t > 60) { c->t = 0; continue; }
        if (c->t < 5 && (rnd() & 15) < (c->r < 0 ? 1 : 5)) fx_smoke(c->p, 1.4f * c->k, 1);
        if (c->r < 0) continue;
        c->v.y -= 20 * dt; c->p = v3_add(c->p, v3_scale(c->v, dt)); c->b = pitch_frame(roll_frame(c->b, c->spin.z * dt), c->spin.x * dt); { float s = sinf(c->spin.y * dt), k = cosf(c->spin.y * dt); for (int r = 0; r < 3; r++) { Vec3 q = c->b.r[r]; c->b.r[r] = v3(q.x * k + q.z * s, q.y, q.z * k - q.x * s); } }
        float g = world_h(c->p.x, c->p.z) + c->r;
        if (c->p.y < g) { c->p.y = g; if (c->v.y < -5) { fx_dust(c->p, 2.2f * c->k, 3); sfx_at(SX_FALL, c->p, 0.4f); c->v = v3(c->v.x * 0.5f, -c->v.y * 0.3f, c->v.z * 0.5f); c->spin = v3_scale(c->spin, 0.5f); } else { c->r = -1; ground_mark(c->p, 1.6f * c->k, 8); } }
    }
}
NOINL void chunks_draw(void) {
    for (int i = 0; i < NCHUNK; i++) { Chunk *c = &s_chunk[i]; if (c->t <= 0) continue; Vec3 d = v3_sub(c->p, V.pos); if (v3_dot(d, V.b.r[2]) < -5 || (c->q.dist = v3_len(d)) > 220) continue; s_model_k = c->k; model(c->md, c->p, &c->b, &c->q); }
}
static void arm_off(Mech *m, int s) {                            /* an arm goes flying, with what it carried */
    const ChassisMesh *c = CM(m); if (c->bird == 2) return; Vec3 hip, to; Mat3 L, T, A; mech_frames(m, &hip, &L, &to, &T, &A); Vec3 p = at(to, &T, v3(s ? c->sh.x : -c->sh.x, c->sh.y, c->sh.z)); float k = m->scale > 0 ? m->scale : 1;
    chunk_fly(m, s ? &c->arm_r : &c->arm_l, p, &A, k, s ? S_RA : S_LA, 7); fx_sparks(p, 8, RGB(255, 210, 110));
}
static NOINL void guns(const Mech *m, const ChassisMesh *c, Vec3 o, const Mat3 *b, int arm, Paint *q) {      /* the weapons hung on the body (arm -1) or on one arm (0, 1) */
    for (int i = 0; i < m->nwp; i++) {
        const Weapon *w = &m->wp[i]; int a = w->sec == S_LA ? 0 : w->sec == S_RA ? 1 : -1; if (a != arm || (!mech_has(m, w->sec) && m->alive)) continue;
        Vec3 p = mount(m, c, i); p.z -= w->kick * 0.55f * c->ws; q->lens = w->cd > 0 && WEAPON[w->type].cls == WC_ENERGY ? scale565(WEAPON[w->type].col, 13) : WEAPON[w->type].col; s_model_k = c->ws; model(&WEAPON_MESH[w->type].md, at(o, b, p), b, q);
    }
    s_model_k = m->scale > 0 ? m->scale : 1;
}
NOINL void mech_draw(const Mech *m) {
    const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A; static Paint q;
    float dist = v3_len(v3_sub(m->pos, V.pos));
    if (dist > V.fog1 + 20) return;
    { Vec3 d = v3_sub(mech_centre(m), V.pos); float z = v3_dot(d, V.b.r[2]); if (z < -12 * (m->scale > 1 ? m->scale : 1) || fabsf(v3_dot(d, V.b.r[0])) > z * V.tanh + 14 * (m->scale > 1 ? m->scale : 1)) return; }
    mech_frames(m, &hip, &L, &to, &T, &A);
    s_model_k = m->scale > 0 ? m->scale : 1; q.dist = dist; q.all = !m->alive && m->dying >= 1 ? RGB(58, 50, 46) : 0;       /* a burnt-out wreck */
    paint(&q, m, S_CT); model(&c->pelvis, hip, &L, &q);
    if (!m->nohead) { model(&c->torso, to, &T, &q); if (c->bird != 2) guns(m, c, to, &T, -1, &q); }
    if (c->bird == 2) return;
    for (int s = 0; s < 2; s++) {
        if (!mech_has(m, s ? S_RA : S_LA) || m->nohead) continue;
        Vec3 sh = at(to, &T, v3(s ? c->sh.x : -c->sh.x, c->sh.y, c->sh.z)); float sw = clampf(m->speed / CHASSIS[m->chassis].speed, -1, 1) * 0.07f * sinf(m->phase + (s ? PI : 0)); Mat3 F = pitch_frame(A, sw + m->kick[s] * 0.10f); sh = v3_sub(sh, v3_scale(A.r[2], m->kick[s] * 0.22f * c->ws));
        paint(&q, m, s ? S_RA : S_LA); model(s ? &c->arm_r : &c->arm_l, sh, &F, &q); guns(m, c, sh, &F, s, &q);
    }
    for (int s = 0; s < 2; s++) {
        float ta, sa; leg_pose(m, s, &ta, &sa);
        int gone = !mech_has(m, s ? S_RL : S_LL);
        if (gone) { ta = 0.5f; sa = -1.2f; }                                         /* a wrecked leg hangs bent */
        Vec3 hj = at(hip, &L, v3(s ? c->hipx : -c->hipx, 0, 0));
        Mat3 tf = pitch_frame(L, ta), sf = pitch_frame(L, sa);
        Vec3 knee = v3_add(hj, v3_scale(tf.r[1], -c->lt)), ankle = v3_add(knee, v3_scale(sf.r[1], -c->ls));
        float up = clampf((ankle.y - c->footh - m->pos.y) * 0.45f, 0, 0.5f); Mat3 ff = pitch_frame(L, m->alive && !gone ? -up * (sinf(m->phase + (s ? PI : 0)) > 0 ? -0.5f : 1) : 0);      /* the toe hangs as the foot leaves the ground, and lifts before it lands */
        paint(&q, m, s ? S_RL : S_LL); model(&c->thigh, hj, &tf, &q); model(&c->shin, knee, &sf, &q); model(&c->foot, ankle, &ff, &q);
    }
}

void mech_draw_at(int chassis, int side, Vec3 pos, float yaw, float phase, const uint8_t *wp) {
    static Mech show;
    memset(&show, 0, sizeof show);
    show.alive = 1; show.chassis = (uint8_t)chassis; show.side = (uint8_t)side; show.pos = pos; show.yaw = yaw; show.phase = phase;
    for (int k = 0; k < NSEC; k++) { show.inner[k] = CHASSIS[chassis].inner[k]; show.armor[k] = CHASSIS[chassis].armor[k]; }
    if (wp) { for (int i = 0; i < CHASSIS[chassis].nhp; i++) if (wp[i] != WP_NONE) mech_arm(&show, i, wp[i], 1); for (int i = 0; i < show.nwp; i++) if (wp[i] == WP_NONE) show.wp[i].sec = NSEC; } else mech_stock(&show, 0);
    show.hip = fmaxf(leg_reach(&show, 0), leg_reach(&show, 1));
    mech_draw(&show);
}
/* a mech of the company's, as it is: its damage, its weapons (none: as sold); tall: how high it stands. hi: the weapon to point out, *mz: where its muzzle is */
void mech_draw_bay(const BayMech *b, int side, Vec3 pos, float yaw, float phase, float tall, int wreck, int hi, Vec3 *mz) {
    static Mech w; memset(&w, 0, sizeof w); w.alive = 1; w.chassis = b->chassis; w.side = (uint8_t)side; w.pos = pos; w.yaw = yaw; w.phase = phase; if (phase != 0) w.speed = CHASSIS[b->chassis].speed * 0.8f;
    for (int k = 0; k < NSEC; k++) { w.inner[k] = b->inner[k]; w.armor[k] = b->armor[k]; } if (w.inner[S_CT] <= 0 && !wreck) w.inner[S_CT] = 1;
    for (int i = 0; i < CHASSIS[b->chassis].nhp; i++) { if (b->wp[i] != WP_NONE) mech_arm(&w, i, b->wp[i], 1); else { w.wp[i].sec = NSEC; if (i >= w.nwp) w.nwp = (uint8_t)(i + 1); } }
    w.hip = fmaxf(leg_reach(&w, 0), leg_reach(&w, 1)); if (tall > 0) { w.scale = tall / mech_height(&w); w.hip *= w.scale; } if (wreck) { w.alive = 0; w.dying = 1; w.fall = 2; }
    mech_draw(&w); if (mz && hi >= 0 && hi < CHASSIS[b->chassis].nhp) { w.wp[hi].sec = CHASSIS[b->chassis].hp[hi].sec; if (b->wp[hi] == WP_NONE) w.wp[hi].type = 0; *mz = mech_muzzle(&w, hi); }
}
void weapon_draw_at(int t, Vec3 pos, float yaw, float pitch, float k) {
    static Paint q; static Mech w; memset(&w, 0, sizeof w); for (int i = 0; i < NSEC; i++) w.armor[i] = w.inner[i] = 99; paint(&q, &w, S_CT); q.dist = 10; q.all = 0; q.lens = WEAPON[t].col; s_model_k = k; Mat3 b = pitch_frame(yaw_frame(yaw), pitch);
    model(&WEAPON_MESH[t].md, v3_sub(pos, v3_scale(b.r[2], WEAPON_MESH[t].len * k * 0.45f)), &b, &q); s_model_k = 1;
}
float weapon_len(int t) { return WEAPON_MESH[t].len; }

/* ---- a mech as a small figure seen from in front, for the cockpit's screens: for each dot, which section it is (+1) and how light (0..7, in the upper bits) */
static NOINL void fig_part(uint8_t *out, int8_t *zb, const MoteModel *md, Vec3 o, const Mat3 *b, float k, float y0, int sec, float cx, float hy) {
    const void *done = 0; for (int i = 0; i < md->count; i++) {
        const Mesh *me = &md->chunks[i]; if (me->verts != done) { done = me->verts; const float sc = me->scale / 127.0f; for (int v = 0; v < me->nverts; v++) { Vec3 p = at(o, b, v3(me->verts[v].x * sc, me->verts[v].y * sc, me->verts[v].z * sc)); s_wv[v] = v3(FIG_W * 0.5f - p.x * k, FIG_H - 0.5f - (p.y - y0) * k, p.z * k); } }
        for (int f = 0; f < me->nfaces; f++) {
            const MeshFace *fc = &me->faces[f]; const Vec3 A = s_wv[fc->a], B = s_wv[fc->b], C = s_wv[fc->c]; Vec3 n = at(v3(0, 0, 0), b, v3(fc->nx / 127.0f, fc->ny / 127.0f, fc->nz / 127.0f)); if (n.z <= 0.02f) continue;
            const float d = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); if (fabsf(d) < 0.02f) continue; int x0 = (int)fmaxf(0, fminf(A.x, fminf(B.x, C.x))), x1 = (int)fminf(FIG_W - 1, fmaxf(A.x, fmaxf(B.x, C.x))), yy0 = (int)fmaxf(0, fminf(A.y, fminf(B.y, C.y))), yy1 = (int)fminf(FIG_H - 1, fmaxf(A.y, fmaxf(B.y, C.y)));
            int lit = (int)clampf(3.2f + 2.6f * n.y - 1.6f * n.x * -1 + 1.4f * n.z, 1, 7);
            for (int y = yy0; y <= yy1; y++) for (int x = x0; x <= x1; x++) { float px = x + 0.5f, py = y + 0.5f, u = ((px - A.x) * (C.y - A.y) - (py - A.y) * (C.x - A.x)) / d, v = ((B.x - A.x) * (py - A.y) - (B.y - A.y) * (px - A.x)) / d; if (u < -0.02f || v < -0.02f || u + v > 1.02f) continue;
                int z = (int)clampf((A.z + (B.z - A.z) * u + (C.z - A.z) * v) * 4, -127, 126), q = y * FIG_W + x; if (z <= zb[q]) continue; zb[q] = (int8_t)z; int s = sec; if (sec == S_CT && cx > 0) { float mx = (FIG_W * 0.5f - px) / k; s = y < hy && fabsf(mx) < cx * 0.6f ? S_HEAD : mx > cx * 0.42f ? S_RT : mx < -cx * 0.42f ? S_LT : S_CT; }
                out[q] = (uint8_t)((s + 1) | lit << 4); } } }
}
NOINL void mech_figure(int chassis, uint8_t *out) {
    static Mech m; static int8_t zb[FIG_W * FIG_H]; memset(&m, 0, sizeof m); m.alive = 1; m.chassis = (uint8_t)chassis; for (int k = 0; k < NSEC; k++) m.inner[k] = m.armor[k] = 1; m.hip = leg_reach(&m, 0); memset(out, 0, FIG_W * FIG_H); memset(zb, -128, sizeof zb);
    const ChassisMesh *c = CM(&m); Vec3 hip, to; Mat3 L, T, A; mech_frames(&m, &hip, &L, &to, &T, &A); float tall = c->bird == 2 ? c->radius * 1.2f : mech_height(&m), k = fminf((FIG_H - 1) / (tall * 1.02f), FIG_W * 0.5f / (c->sh.x + c->ws * 0.9f + 0.2f)); if (c->bird == 2) k = FIG_W * 0.42f / c->radius;
    fig_part(out, zb, c->torso.md, to, &T, k, 0, S_CT, c->bird == 2 ? 0 : c->sh.x, FIG_H - (to.y + c->eye.y - 0.35f) * k); fig_part(out, zb, c->pelvis.md, hip, &L, k, 0, S_CT, 0, 0); if (c->bird == 2) return;
    for (int s = 0; s < 2; s++) { fig_part(out, zb, (s ? &c->arm_r : &c->arm_l)->md, at(to, &T, v3(s ? c->sh.x : -c->sh.x, c->sh.y, c->sh.z)), &A, k, 0, s ? S_RA : S_LA, 0, 0);
        float ta, sa; leg_pose(&m, s, &ta, &sa); Vec3 hj = at(hip, &L, v3(s ? c->hipx : -c->hipx, 0, 0)); Mat3 tf = pitch_frame(L, ta), sf = pitch_frame(L, sa); Vec3 kn = v3_add(hj, v3_scale(tf.r[1], -c->lt)), an = v3_add(kn, v3_scale(sf.r[1], -c->ls)); int e = s ? S_RL : S_LL;
        fig_part(out, zb, c->thigh.md, hj, &tf, k, 0, e, 0, 0); fig_part(out, zb, c->shin.md, kn, &sf, k, 0, e, 0, 0); fig_part(out, zb, c->foot.md, an, &L, k, 0, e, 0, 0); }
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
    m->alive = 0; m->dying = 0.001f; m->thr = 0; m->fall = (uint8_t)(rnd() & 3);
    { const ChassisMesh *c = CM(m); Vec3 hip, to; Mat3 L, T, A; if (c->bird != 2 && m != PLAYER) {
        for (int s = 0; s < 2; s++) if (mech_has(m, s ? S_RA : S_LA) && (rnd() & 1)) { arm_off(m, s); m->inner[s ? S_RA : S_LA] = 0; }
        if ((rnd() & 3) == 0) { mech_frames(m, &hip, &L, &to, &T, &A); chunk_fly(m, &c->torso, to, &T, m->scale > 0 ? m->scale : 1, S_CT, 12); m->nohead = 1; } } }      /* now and then the reactor goes, and takes the top off */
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
            fx_boom(mech_centre(m), 3.0f); sfx_at(SX_BREAK, m->pos, 1.0f);
            if (sec == S_LA || (sec == S_LT && mech_has(m, S_LA))) arm_off(m, 0);
            if (sec == S_RA || (sec == S_RT && mech_has(m, S_RA))) arm_off(m, 1);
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
    m->flash = 1; if (from == 0 && m->side == 1) { g_hitmark = 0.22f; if (!m->alive) g_killmark = 0.7f; }
    if (m == PLAYER) { Vec3 w = v3_sub(from > 0 && from < MAXMECH ? g_mech[from].pos : p, m->pos); g_hurt_at = atan2f(w.x, w.z); g_hurt = 1; g_shake += 0.6f + dmg * 0.12f; sfx(dmg < 1.1f ? SX_GLANCE : SX_HIT, 0.9f); if (g_api->rumble) g_api->rumble(0.5f, 90); }
    if (m->ai && m->target < 0 && from >= 0 && from < MAXMECH) m->target = (int8_t)from;
}
