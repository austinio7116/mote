/* Ironstride — weapons fire: instant beams, flying shots and missiles, explosions, smoke and sparks. */
#include "iron.h"

float g_shake;
typedef struct { uint8_t on, kind, side, from; int8_t target; Vec3 p, v; float life, dmg, age; uint16_t col; } Shot;
#define NSHOT 56
static Shot s_shot[NSHOT];
typedef struct { Vec3 a, b; uint16_t col; float life, max, wide; } Beam;
#define NBEAM 30
static Beam s_beam[NBEAM]; static int s_nextbeam;
enum { P_BOOM, P_SMOKE, P_DARK, P_SPARK, P_GLOW, P_DUST, P_FLASH, P_FLAME };
typedef struct { Vec3 p, v; float life, max, size; uint8_t kind, f, lit; uint16_t col; } Part;      /* life longer than max: not begun yet; lit: it throws light on the ground */
#define NPART 120
static Part s_part[NPART]; static int s_nextpart;

void combat_reset(void) { memset(s_shot, 0, sizeof s_shot); memset(s_beam, 0, sizeof s_beam); memset(s_part, 0, sizeof s_part); g_shake = 0; chunks_reset(); }
static Part *part(int kind, Vec3 p, Vec3 v, float life, float size) {
    Part *q = &s_part[s_nextpart]; s_nextpart = (s_nextpart + 1) % NPART;
    q->kind = (uint8_t)kind; q->p = p; q->v = v; q->life = q->max = life; q->size = size; q->col = RGB(255, 190, 110); q->f = (uint8_t)rnd(); q->lit = 0; return q;
}
void fx_smoke(Vec3 p, float size, int dark) { part(dark ? P_DARK : P_SMOKE, p, v3(srnd() * 1.2f + 0.8f, 3 + frnd() * 2, srnd() * 1.2f), (dark ? 2.4f : 1.5f) + frnd(), size); }
void fx_sparks(Vec3 p, int n, uint16_t col) { for (int i = 0; i < n; i++) part(P_SPARK, p, v3(srnd() * 13, 3 + frnd() * 13, srnd() * 13), 0.3f + frnd() * 0.5f, 1)->col = col; }
void fx_dust(Vec3 p, float size, int n) { for (int i = 0; i < n; i++) { const float a = frnd() * 6.283f; part(P_DUST, v3_add(p, v3(cosf(a) * size * 0.4f, 0.4f, sinf(a) * size * 0.4f)), v3(cosf(a) * size * 0.9f, 0.7f + frnd() * 0.8f, sinf(a) * size * 0.9f), 0.7f + frnd() * 0.6f, size); } }
/* a blast: a flash, billows of fire going off one after another, sparks, smoke, and a burn on the ground if it is near enough */
void fx_boom(Vec3 p, float size) {
    const float d = v3_len(v3_sub(p, PLAYER->pos)), up = p.y - world_h(p.x, p.z); const int big = size > 2.6f, near = d < 330;
    Part *g = part(P_GLOW, p, v3(0, 0, 0), big ? 0.34f : 0.16f, size * (big ? 6.0f : 4.2f)); g->lit = up < size * 2 + 2;
    part(P_BOOM, p, v3(0, 1.5f, 0), big ? 0.75f : 0.42f, size * 2.3f);
    for (int i = 0; i < (big ? near ? 4 : 2 : 0); i++) { Part *q = part(P_BOOM, v3_add(p, v3(srnd() * size * 0.9f, frnd() * size * 0.8f, srnd() * size * 0.9f)), v3(srnd() * 2, 2 + frnd() * 3, srnd() * 2), 0.6f, size * (1.1f + frnd() * 0.7f)); q->life += 0.06f + frnd() * 0.24f; }
    for (int i = 0; i < (big ? 4 : 1); i++) { Part *q = part(P_DARK, v3_add(p, v3(srnd() * size * 0.5f, frnd() * size * 0.5f, srnd() * size * 0.5f)), v3(srnd() * 1.6f + 0.8f, 2.5f + frnd() * 3, srnd() * 1.6f), (big ? 2.4f : 0.9f) + frnd(), size * 1.3f); q->life += big ? 0.25f : 0.12f; }
    fx_sparks(p, big ? near ? 9 : 4 : 3, RGB(255, 190, 90));
    if (up < size + 1) { ground_mark(p, size * 1.3f, 13); if (big && near) { Vec3 f = v3(p.x, p.y - up + 0.3f, p.z); fx_dust(f, size * 1.4f, 4); } }
    if (d < size * 14) g_shake += clampf(size * 3.0f / (d + 4), 0, 1.5f);
}
static void beam(Vec3 a, Vec3 b, uint16_t col, float life, float wide) {
    Beam *q = &s_beam[s_nextbeam]; s_nextbeam = (s_nextbeam + 1) % NBEAM;
    q->a = a; q->b = b; q->col = col; q->life = q->max = life; q->wide = wide;
}
static int enemies(int a, int b) { return (a == 1) != (b == 1); }       /* side 1 against everyone else */

/* something instant along a ray: who or what does it reach first? Returns the distance; applies the damage. */
static float strike(int from_mech, int side, Vec3 o, Vec3 dir, float range, float dmg, int heat_it) {
    int hs = -1, hm = -1;
    float best = world_ray(o, dir, range, &hs);
    for (int i = 0; i < MAXMECH; i++) {
        Mech *m = &g_mech[i]; float t;
        if (i == from_mech || !m->alive || !enemies(side, m->side)) continue;
        if (mech_ray(m, o, dir, best, &t) && t < best) { best = t; hm = i; }
    }
    Vec3 p = v3_add(o, v3_scale(dir, best));
    if (hm >= 0) {
        mech_hit(&g_mech[hm], p, dmg, from_mech);
        if (heat_it) g_mech[hm].heat += 0.012f;
        fx_sparks(p, 2, RGB(255, 220, 120));
    } else if (hs >= 0) { struct_damage(hs, dmg); fx_sparks(p, 2, RGB(255, 200, 100)); }
    else if (best < range) { if ((rnd() & 3) == 0) fx_smoke(p, 1.5f, 0); }
    return best;
}
static void spawn_shot(int kind, int side, int from, int target, Vec3 p, Vec3 v, float life, float dmg, uint16_t col) {
    for (int i = 0; i < NSHOT; i++) if (!s_shot[i].on) {
        Shot *s = &s_shot[i];
        s->on = 1; s->kind = (uint8_t)kind; s->side = (uint8_t)side; s->from = (uint8_t)from; s->target = (int8_t)target;
        s->p = p; s->v = v; s->life = life; s->dmg = dmg; s->age = 0; s->col = col; return;
    }
}
static const uint8_t KSND[] = { SX_LASER, SX_PULSE, SX_ION, SX_MG, SX_CANNON, SX_GAUSS, SX_MISSILE, SX_MISSILE, SX_LRM, SX_FLAME };
/* one shot leaves the barrel */
static NOINL void emit(Mech *m, int wi) {
    Weapon *w = &m->wp[wi]; const WeaponDef *d = &WEAPON[w->type];
    Vec3 mz = mech_muzzle(m, wi);
    Vec3 dir = v3_sub(m->aim, mz); float len = v3_len(dir);
    if (len < 1) dir = v3(sinf(m->yaw + m->twist), 0, cosf(m->yaw + m->twist)); else dir = v3_scale(dir, 1 / len);
    float spread = d->kind == K_MG ? 0.02f : d->kind == K_ROCKET ? 0.05f : d->kind == K_SRM ? 0.035f : d->kind == K_LRM ? 0.06f : d->kind == K_SHELL ? 0.008f : d->kind == K_FLAME ? 0.05f : 0;
    spread += (1 - m->skill) * (m == PLAYER ? 0 : 0.03f);
    if (spread > 0) dir = v3_norm(v3_add(dir, v3(srnd() * spread, srnd() * spread, srnd() * spread)));
    int me = (int)(m - g_mech);
    sfx_at2(d->kind == K_BEAM && d->dmg > 7 ? SX_HLASER : d->kind == K_SHELL && d->dmg < 3 ? SX_AC30 : KSND[d->kind], mz, m == PLAYER ? 0.8f : 0.6f, d->kind == K_SHELL && d->dmg > 3 && d->dmg < 9 ? 4 : d->kind == K_BEAM && d->dmg < 4 ? 3 : d->kind == K_ROCKET ? 2 : 0);      /* the bigger the gun, the deeper */
    switch (d->kind) {
    case K_BEAM: case K_PULSE: { float t = strike(me, m->side, mz, dir, d->range, d->dmg, 0); Vec3 e = v3_add(mz, v3_scale(dir, t)); beam(mz, e, d->col, d->kind == K_PULSE ? 0.09f : 0.26f, d->kind == K_PULSE ? 0.16f : 0.12f + d->dmg * 0.022f);
        if (t < d->range - 1) { Part *q = part(P_GLOW, v3_sub(e, v3_scale(dir, 0.3f)), v3(0, 0, 0), 0.2f, 2.2f + d->dmg * 0.25f); q->col = d->col; q->lit = 1; } break; }
    case K_MG: { float t = strike(me, m->side, mz, dir, d->range, d->dmg, 0); float u = 0.15f + frnd() * 0.4f; beam(v3_add(mz, v3_scale(dir, t * u)), v3_add(mz, v3_scale(dir, t * (u + 0.25f))), RGB(255, 214, 120), 0.05f, 0.07f); break; }
    case K_FLAME: {
        float t = strike(me, m->side, mz, dir, d->range, d->dmg, 1);
        for (int k = 0; k < 2; k++) { Part *q = part(P_FLAME, v3_add(mz, v3_scale(dir, 1)), v3_scale(dir, t * 2.0f * (0.6f + 0.4f * frnd())), 0.42f, 4.0f); q->lit = k; }
        break; }
    case K_LRM: { Vec3 v = v3_norm(v3_add(dir, v3(0, 0.75f, 0))); spawn_shot(d->kind, m->side, me, m->target, mz, v3_scale(v, d->speed), d->range / d->speed * 1.6f, d->dmg, d->col); break; }
    default: spawn_shot(d->kind, m->side, me, d->kind == K_SRM ? m->target : -1, mz, v3_scale(dir, d->speed), d->range / d->speed, d->dmg, d->col); break;
    }
    { const float s = d->kind == K_SLUG ? 6 : d->kind == K_SHELL ? 2.4f + d->dmg * 0.16f : d->kind == K_MG ? 1.7f : d->kind >= K_ROCKET && d->kind <= K_LRM ? 2.2f : 1.6f + d->dmg * 0.06f; Vec3 f = v3_add(mz, v3_scale(dir, 0.5f));
      Part *q = part(P_GLOW, f, v3(0, 0, 0), 0.09f, s * 1.5f); q->col = d->cls == WC_ENERGY || d->kind == K_SLUG ? d->col : RGB(255, 170, 80);
      if (d->cls != WC_ENERGY) part(P_FLASH, f, v3(0, 0, 0), 0.07f, s); if (d->kind == K_SHELL || d->cls == WC_MISSILE) part(P_SMOKE, f, v3_add(v3_scale(dir, 3), v3(0, 1, 0)), 0.8f, s * 0.6f); }
    w->kick = d->cls == WC_BALLISTIC ? 1 : 0.4f; if (w->sec == S_LA || w->sec == S_RA) { float k = d->kind == K_SLUG || d->dmg > 10 ? 1.4f : d->kind == K_SHELL ? 0.6f + d->dmg * 0.08f : d->kind == K_MG ? 0.15f : d->cls == WC_MISSILE ? 0.3f : 0.2f; float *q = &m->kick[w->sec == S_RA]; if (*q < k) *q = k; }
    if (m == PLAYER) g_shake += d->kind == K_SLUG ? 1.0f : d->kind == K_SHELL ? 0.25f + d->dmg * 0.05f : d->kind == K_BOLT ? 0.5f : d->kind >= K_ROCKET && d->kind <= K_LRM ? 0.12f : 0;
}
static int trigger(Mech *m, int i) {
    Weapon *w = &m->wp[i]; const WeaponDef *d = &WEAPON[w->type];
    if (w->cd > 0 || w->burst || w->ammo == 0 || !mech_has(m, w->sec) || m->shut > 0 || !m->alive) return 0;
    if (d->kind == K_LRM && m->target < 0) return 0;                       /* needs something to home on */
    w->cd = d->reload; w->burst = d->salvo; w->bt = 0;
    if (w->ammo > 0) w->ammo--;                                            /* ammunition is counted in volleys */
    m->heat += d->heat;
    return 1;
}
int combat_trigger(Mech *m, int i) { return trigger(m, i); }
void combat_fire(Mech *m, int group, int all) {
    for (int i = 0; i < m->nwp; i++) if (all || m->wp[i].group == group) trigger(m, i);
}
void turret_fire(int st, Vec3 to) {
    Struct *s = &g_st[st]; Vec3 mz = v3(s->x, s->y0 + s->h * 0.8f, s->z);
    Vec3 d = v3_norm(v3_add(v3_sub(to, mz), v3(srnd() * 4, srnd() * 3, srnd() * 4)));
    mz = v3_add(mz, v3_scale(d, s->d * 2.4f));
    spawn_shot(K_SHELL, s->side, 255, -1, mz, v3_scale(d, 260), 2.0f, 4.0f, RGB(255, 200, 110));
    part(P_GLOW, mz, v3(0, 0, 0), 0.09f, 4.0f); part(P_FLASH, mz, v3(0, 0, 0), 0.07f, 3.0f);
    sfx_at2(SX_AC30, mz, 0.7f, -2);
}
NOINL void combat_update(float dt) {
    chunks_update(dt);
    g_shake = fmaxf(0, g_shake - dt * (2.0f + g_shake * 3));
    if (g_shake > 2.5f) g_shake = 2.5f;
    /* salvos in progress */
    for (int i = 0; i < MAXMECH; i++) {
        Mech *m = &g_mech[i];
        if (!m->alive) continue;
        for (int k = 0; k < m->nwp; k++) {
            Weapon *w = &m->wp[k];
            if (!w->burst) continue;
            w->bt -= dt;
            while (w->burst && w->bt <= 0) {
                if (!mech_has(m, w->sec)) { w->burst = 0; break; }
                emit(m, k); w->burst--;
                int kd = WEAPON[w->type].kind;
                w->bt += kd == K_PULSE ? 0.07f : kd == K_SHELL ? 0.11f : kd == K_LRM ? 0.05f : 0.08f;
            }
        }
        /* a damaged mech smokes */
        if (mech_health(m) < 0.5f && (rnd() & 31) < 2) fx_smoke(mech_centre(m), 2.5f, 1);
    }
    for (int i = 0; i < MAXMECH; i++) { Mech *m = &g_mech[i]; if (m->alive || m->dying < 1) continue; const float d2 = v3_len2(v3_sub(m->pos, V.pos)); if (d2 > 420 * 420) continue;      /* a wreck burns, and its smoke is seen from far off */
        if (frnd() < dt * 2.2f) { Part *q = part(P_DARK, v3_add(m->pos, v3(srnd() * 1.5f, 3, srnd() * 1.5f)), v3(1.2f, 5 + frnd() * 2, srnd()), 3.4f, 3.2f); (void)q; }
        if (d2 < 200 * 200 && frnd() < dt * 9) { Part *q = part(P_FLAME, v3_add(m->pos, v3(srnd() * 2.2f, 1.2f, srnd() * 2.2f)), v3(0.6f, 3 + frnd() * 2, 0), 0.6f, 2.4f); q->lit = 1; } }
    for (int i = 0; i < g_nst; i++) {
        Struct *s = &g_st[i];
        if (!s->alive && s->type != ST_WALL && (rnd() & 127) < 3 && v3_len2(v3_sub(V.pos, v3(s->x, s->y0, s->z))) < 400 * 400) part(P_DARK, v3(s->x + srnd() * s->w * 0.5f, s->y0 + 3, s->z + srnd() * s->d * 0.5f), v3(1.2f, 5, 0), 3.4f, 5);
        else if (s->alive && s->type == ST_FACTORY && (rnd() & 63) < 2 && v3_len2(v3_sub(V.pos, v3(s->x, s->y0, s->z))) < 300 * 300)
            fx_smoke(v3(s->x + s->w - 3, s->y0 + s->h * 2.3f, s->z - s->d + 3), 3, 0);      /* the works are working */
    }
    for (int i = 0; i < NSHOT; i++) {
        Shot *s = &s_shot[i];
        if (!s->on) continue;
        s->age += dt; s->life -= dt;
        if (s->life <= 0) { s->on = 0; if (s->kind >= K_ROCKET) fx_boom(s->p, 1.5f); continue; }
        /* missiles steer */
        if ((s->kind == K_SRM || s->kind == K_LRM) && s->target >= 0 && g_mech[s->target].alive) {
            float sp = v3_len(s->v);
            Vec3 want = v3_norm(v3_sub(mech_centre(&g_mech[s->target]), s->p));
            float rate = s->kind == K_SRM ? 1.6f : s->age < 0.55f ? 0 : 3.0f;
            Vec3 cur = v3_scale(s->v, 1 / sp);
            s->v = v3_scale(v3_norm(v3_add(cur, v3_scale(v3_sub(want, cur), fminf(1, rate * dt)))), sp);
        }
        if (s->kind == K_SHELL || s->kind == K_ROCKET) s->v.y -= 6.0f * dt;         /* shells drop a little */
        float sp = v3_len(s->v), step = sp * dt; Vec3 dir = v3_scale(s->v, 1 / sp);
        int hs = -1, hm = -1;
        float best = world_ray(s->p, dir, step, &hs); int ground = best < step && hs < 0;
        for (int k = 0; k < MAXMECH; k++) {
            Mech *m = &g_mech[k]; float t;
            if (k == s->from || !m->alive || !enemies(s->side, m->side)) continue;
            if (mech_ray(m, s->p, dir, best, &t) && t < best) { best = t; hm = k; }
        }
        Vec3 np = v3_add(s->p, v3_scale(dir, best));
        if (hm >= 0 || hs >= 0 || ground) {
            if (hm >= 0) mech_hit(&g_mech[hm], np, s->dmg, s->from);
            else if (hs >= 0) struct_damage(hs, s->dmg);
            float size = s->kind == K_SLUG ? 2.5f : s->kind == K_BOLT ? 2.2f : s->dmg > 8 ? 3.0f : 1.4f;
            fx_boom(np, size); sfx_at2(SX_BOOM, np, 0.5f + size * 0.12f, 5 - size * 2);
            /* a blast catches what stands close by */
            if (s->kind >= K_ROCKET || s->dmg > 8)
                for (int k = 0; k < MAXMECH; k++) { Mech *m = &g_mech[k]; if (k != hm && m->alive && enemies(s->side, m->side) && v3_len(v3_sub(mech_centre(m), np)) < 7) mech_hit(m, np, s->dmg * 0.3f, s->from); }
            s->on = 0; continue;
        }
        if (s->kind == K_SLUG) beam(s->p, np, s->col, 0.5f, 0.22f);            /* the gauss slug leaves its path glowing */
        s->p = np;
        if (s->kind >= K_ROCKET && s->kind <= K_LRM && (rnd() & 1) && v3_len2(v3_sub(s->p, V.pos)) < 300 * 300) part(P_SMOKE, s->p, v3(srnd() * 0.5f, 0.6f, srnd() * 0.5f), 0.8f, 1.2f);
    }
    for (int i = 0; i < NBEAM; i++) if (s_beam[i].life > 0) s_beam[i].life -= dt;
    for (int i = 0; i < NPART; i++) {
        Part *q = &s_part[i];
        if (q->life <= 0) continue;
        q->life -= dt; if (q->life > q->max) continue;
        q->p = v3_add(q->p, v3_scale(q->v, dt));
        if (q->kind == P_SPARK) q->v.y -= 22 * dt;
        if (q->kind == P_SMOKE || q->kind == P_DARK) { q->size += dt * (1.2f + q->size * 0.25f); q->v = v3_scale(q->v, 1 - 0.6f * dt); }
        if (q->kind == P_DUST) { q->size += dt * q->size * 0.8f; q->v = v3_scale(q->v, 1 - 2.2f * dt); }
    }
}
NOINL void combat_draw(void) {
    chunks_draw();
    const uint8_t *g = BIOME[g_biome].mid; const uint16_t dust = RGB(g[0], g[1], g[2]), dust0 = scale565(dust, 19), dust1 = mix565(dust, 0xFFFF, 9);
    for (int i = 0; i < NPART; i++) {                                     /* smoke and dust first, light over them */
        Part *q = &s_part[i]; if (q->life <= 0 || q->life > q->max) continue; const float u = 1 - q->life / q->max;
        if (q->kind == P_SMOKE) fx_puff(q->p, q->size, q->f, RGB(116, 118, 124), RGB(226, 226, 228), 0.62f * (1 - u));
        else if (q->kind == P_DARK) fx_puff(q->p, q->size * 1.5f, q->f, RGB(22, 20, 22), RGB(98, 92, 90), 0.85f * fminf(1, (1 - u) * 1.6f) * fminf(1, u * 8 + 0.3f));
        else if (q->kind == P_DUST) fx_puff(q->p, q->size * 1.2f, q->f, dust0, dust1, 0.7f * (1 - u));
    }
    for (int i = 0; i < NPART; i++) {
        Part *q = &s_part[i]; if (q->life <= 0 || q->life > q->max) continue; const float u = 1 - q->life / q->max;
        switch (q->kind) {
        case P_BOOM: fx_fire(q->p, q->size * (0.75f + 0.55f * u), (int)(u * 5.99f), u > 0.7f ? (1 - u) * 3.3f : 1); break;
        case P_FLAME: fx_fire(q->p, q->size * (0.45f + 0.9f * u), 1 + (int)(u * 4.99f), (1 - u) * 1.1f); break;
        case P_FLASH: fx_fire(q->p, q->size, 10, 1); break;
        case P_SPARK: { const float w = (1 - u) * (1 - u); fx_beam(q->p, v3_sub(q->p, v3_scale(q->v, 0.05f)), 0.05f, q->col, w * 1.2f); break; }
        case P_GLOW: fx_glow(q->p, q->size, q->col, (1 - u) * 1.1f); break;
        }
        if (q->lit) ground_light(q->p, q->kind == P_GLOW ? q->size * 1.6f : 9, q->col, (1 - u) * (q->kind == P_GLOW ? 1.0f : 0.5f));
    }
    for (int i = 0; i < NBEAM; i++) { Beam *q = &s_beam[i]; if (q->life > 0) { const float k = q->life / q->max; fx_beam(q->a, q->b, q->wide * (0.6f + 0.8f * k), q->col, 0.25f + 0.85f * k); } }
    for (int i = 0; i < NSHOT; i++) {
        Shot *s = &s_shot[i]; if (!s->on) continue; const Vec3 d = v3_norm(s->v);
        if (s->kind == K_BOLT) { fx_glow(s->p, 5.5f, s->col, 0.9f); fx_glow(s->p, 1.8f, 0xFFFF, 1); for (int k = 0; k < 2; k++) fx_beam(s->p, v3_add(v3_sub(s->p, v3_scale(d, 2 + frnd() * 4)), v3(srnd() * 1.8f, srnd() * 1.8f, srnd() * 1.8f)), 0.08f, s->col, 1); ground_light(s->p, 12, s->col, 0.5f); }
        else if (s->kind >= K_ROCKET) { fx_beam(v3_sub(s->p, v3_scale(d, 1.6f)), s->p, 0.13f, RGB(150, 150, 156), 0.9f); fx_glow(v3_sub(s->p, v3_scale(d, 1.9f)), 2.6f, RGB(255, 160, 70), 1); }
        else fx_beam(v3_sub(s->p, v3_scale(d, s->kind == K_SLUG ? 20 : 6)), s->p, s->kind == K_SLUG ? 0.3f : 0.1f + s->dmg * 0.012f, s->col, 1.1f);
    }
}
