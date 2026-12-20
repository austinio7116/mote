/* Ironstride — weapons fire: instant beams, flying shots and missiles, explosions, smoke and sparks. */
#include "iron.h"
#include "boom.h"
#include "smoke.h"
#include "glow.h"

float g_shake;
typedef struct { uint8_t on, kind, side, from; int8_t target; Vec3 p, v; float life, dmg, age; uint16_t col; } Shot;
#define NSHOT 56
static Shot s_shot[NSHOT];
typedef struct { Vec3 a, b; uint16_t col; float life; uint8_t wide; } Beam;
#define NBEAM 14
static Beam s_beam[NBEAM]; static int s_nextbeam;
enum { P_BOOM, P_SMOKE, P_DARK, P_SPARK, P_GLOW };
typedef struct { Vec3 p, v; float life, max, size; uint8_t kind; uint16_t col; } Part;
#define NPART 72
static Part s_part[NPART]; static int s_nextpart;

void combat_reset(void) { memset(s_shot, 0, sizeof s_shot); memset(s_beam, 0, sizeof s_beam); memset(s_part, 0, sizeof s_part); g_shake = 0; }
static Part *part(int kind, Vec3 p, Vec3 v, float life, float size) {
    Part *q = &s_part[s_nextpart]; s_nextpart = (s_nextpart + 1) % NPART;
    q->kind = (uint8_t)kind; q->p = p; q->v = v; q->life = q->max = life; q->size = size; q->col = 0xFFFF; return q;
}
void fx_smoke(Vec3 p, float size, int dark) { part(dark ? P_DARK : P_SMOKE, p, v3(srnd() * 1.5f, 3 + frnd() * 2, srnd() * 1.5f), 1.6f + frnd(), size); }
void fx_sparks(Vec3 p, int n, uint16_t col) { for (int i = 0; i < n; i++) part(P_SPARK, p, v3(srnd() * 9, 3 + frnd() * 9, srnd() * 9), 0.4f + frnd() * 0.5f, 1)->col = col; }
void fx_boom(Vec3 p, float size) {
    part(P_BOOM, p, v3(0, 2, 0), 0.5f, size * 2.2f);
    part(P_GLOW, p, v3(0, 0, 0), 0.18f, size * 3.5f);
    for (int i = 0; i < 3; i++) part(P_DARK, v3_add(p, v3(srnd() * size * 0.4f, frnd() * size * 0.4f, srnd() * size * 0.4f)), v3(srnd() * 2, 3 + frnd() * 3, srnd() * 2), 1.4f + frnd(), size * 1.1f);
    fx_sparks(p, 5, RGB(255, 200, 90));
    float d = v3_len(v3_sub(p, PLAYER->pos));
    if (d < size * 14) g_shake += clampf(size * 3.0f / (d + 4), 0, 1.5f);
}
static void beam(Vec3 a, Vec3 b, uint16_t col, float life, int wide) {
    Beam *q = &s_beam[s_nextbeam]; s_nextbeam = (s_nextbeam + 1) % NBEAM;
    q->a = a; q->b = b; q->col = col; q->life = life; q->wide = (uint8_t)wide;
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
static const uint8_t KSND[] = { SX_LASER, SX_PULSE, SX_ION, SX_MG, SX_CANNON, SX_GAUSS, SX_MISSILE, SX_MISSILE, SX_MISSILE, SX_FLAME };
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
    sfx_at(KSND[d->kind], mz, m == PLAYER ? 0.8f : 0.6f);
    switch (d->kind) {
    case K_BEAM: case K_PULSE: { float t = strike(me, m->side, mz, dir, d->range, d->dmg, 0); beam(mz, v3_add(mz, v3_scale(dir, t)), d->col, d->kind == K_PULSE ? 0.07f : 0.2f, d->dmg > 6); break; }
    case K_MG: { float t = strike(me, m->side, mz, dir, d->range, d->dmg, 0); beam(v3_add(mz, v3_scale(dir, t * 0.3f)), v3_add(mz, v3_scale(dir, t * 0.6f)), d->col, 0.04f, 0); break; }
    case K_FLAME: {
        float t = strike(me, m->side, mz, dir, d->range, d->dmg, 1);
        for (int k = 0; k < 2; k++) { Part *q = part(P_BOOM, v3_add(mz, v3_scale(dir, 3)), v3_scale(dir, t * 2.2f * (0.6f + 0.4f * frnd())), 0.4f, 3.5f); (void)q; }
        break; }
    case K_LRM: { Vec3 v = v3_norm(v3_add(dir, v3(0, 0.75f, 0))); spawn_shot(d->kind, m->side, me, m->target, mz, v3_scale(v, d->speed), d->range / d->speed * 1.6f, d->dmg, d->col); break; }
    default: spawn_shot(d->kind, m->side, me, d->kind == K_SRM ? m->target : -1, mz, v3_scale(dir, d->speed), d->range / d->speed, d->dmg, d->col); break;
    }
    part(P_GLOW, v3_add(mz, v3_scale(dir, 0.6f)), v3(0, 0, 0), 0.07f, d->kind == K_SHELL || d->kind == K_SLUG ? 3.2f : 1.8f)->col = d->col;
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
    part(P_GLOW, mz, v3(0, 0, 0), 0.07f, 3.0f);
    sfx_at(SX_CANNON, mz, 0.7f);
}
NOINL void combat_update(float dt) {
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
    for (int i = 0; i < MAXMECH; i++) { Mech *m = &g_mech[i]; if (!m->alive && m->dying >= 1 && (rnd() & 63) < 2) fx_smoke(v3_add(m->pos, v3(0, 2, 0)), 3.5f, 1); }
    for (int i = 0; i < g_nst; i++) {
        Struct *s = &g_st[i];
        if (!s->alive && s->type != ST_WALL && (rnd() & 127) < 2) fx_smoke(v3(s->x, s->y0 + 3, s->z), 4, 1);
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
            fx_boom(np, size); sfx_at(SX_BOOM, np, 0.5f + size * 0.12f);
            /* a blast catches what stands close by */
            if (s->kind >= K_ROCKET || s->dmg > 8)
                for (int k = 0; k < MAXMECH; k++) { Mech *m = &g_mech[k]; if (k != hm && m->alive && enemies(s->side, m->side) && v3_len(v3_sub(mech_centre(m), np)) < 7) mech_hit(m, np, s->dmg * 0.3f, s->from); }
            s->on = 0; continue;
        }
        s->p = np;
        if (s->kind >= K_ROCKET && s->kind <= K_LRM && (rnd() & 3) == 0) part(P_SMOKE, s->p, v3(0, 0.5f, 0), 0.5f, 1.3f);
    }
    for (int i = 0; i < NBEAM; i++) if (s_beam[i].life > 0) s_beam[i].life -= dt;
    for (int i = 0; i < NPART; i++) {
        Part *q = &s_part[i];
        if (q->life <= 0) continue;
        q->life -= dt; q->p = v3_add(q->p, v3_scale(q->v, dt));
        if (q->kind == P_SPARK) q->v.y -= 22 * dt;
        if (q->kind == P_SMOKE || q->kind == P_DARK) { q->size += dt * 1.6f; q->v = v3_scale(q->v, 1 - 0.8f * dt); }
    }
}
NOINL void combat_draw(void) {
    for (int i = 0; i < NBEAM; i++) {
        Beam *q = &s_beam[i];
        if (q->life <= 0) continue;
        g_api->scene_add_line(q->a, q->b, q->col);
        Vec3 o = v3_scale(V.b.r[1], 0.12f + (q->wide ? 0.1f : 0));
        g_api->scene_add_line(v3_add(q->a, o), v3_add(q->b, o), mix565(q->col, 0xFFFF, 14));
        if (q->wide) g_api->scene_add_line(v3_sub(q->a, o), v3_sub(q->b, o), q->col);
    }
    for (int i = 0; i < NSHOT; i++) {
        Shot *s = &s_shot[i];
        if (!s->on) continue;
        Vec3 tail = v3_sub(s->p, v3_scale(v3_norm(s->v), s->kind == K_SLUG ? 26 : s->kind == K_SHELL ? 9 : 4));
        g_api->scene_add_line(tail, s->p, s->col);
        if (s->kind == K_BOLT) { g_api->scene_add_billboard(s->p, &glow_img, 0, 0, 0, 0, 3.2f, MOTE_BLEND_ADD); g_api->scene_add_disc(s->p, 0.5f, 0xFFFF); }
        else if (s->kind >= K_ROCKET) { g_api->scene_add_billboard(tail, &glow_img, 0, 0, 0, 0, 1.8f, MOTE_BLEND_ADD); g_api->scene_add_disc(s->p, 0.3f, RGB(230, 230, 230)); }
        else g_api->scene_add_disc(s->p, 0.25f, 0xFFFF);
    }
    for (int i = 0; i < NPART; i++) {
        Part *q = &s_part[i];
        if (q->life <= 0) continue;
        float u = 1 - q->life / q->max;
        switch (q->kind) {
        case P_BOOM: { int f = (int)(u * 4); if (f > 3) f = 3; g_api->scene_add_billboard(q->p, &boom_img, f * 32, 0, 32, 32, q->size * (0.6f + 0.6f * u), MOTE_BLEND_ADD); break; }
        case P_SMOKE: g_api->scene_add_billboard(q->p, &smoke_img, u > 0.5f ? 16 : 0, 0, 16, 16, q->size, MOTE_BLEND_ALPHA); break;
        case P_DARK: g_api->scene_add_billboard(q->p, &smoke_img, u > 0.4f ? 32 : 16, 0, 16, 16, q->size, MOTE_BLEND_ALPHA); break;
        case P_SPARK: g_api->scene_add_point(q->p, q->col, v3_len(v3_sub(q->p, V.pos)) < 60 ? 2 : 1); break;
        case P_GLOW: g_api->scene_add_billboard(q->p, &glow_img, 0, 0, 0, 0, q->size, MOTE_BLEND_ADD); break;
        }
    }
}
