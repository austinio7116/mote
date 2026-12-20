/* Ironstride — the other pilots: enemies that hunt or guard, and the player's squad. */
#include "iron.h"
int g_order, g_bot;                      /* the squad's orders: 0 form on me, 1 attack my target, 2 hold where you are */

static int hostile(const Mech *a, const Mech *b) { return (a->side == 1) != (b->side == 1); }
int mech_visible(const Mech *a, const Mech *b) {
    Vec3 e = mech_centre(a), t = mech_centre(b), d = v3_sub(t, e); float l = v3_len(d);
    if (l < 1) return 1;
    return world_ray(e, v3_scale(d, 1 / l), l, 0) >= l - 1.0f;
}
static NOINL void pilot(Mech *m, float dt) {
    const ChassisDef *c = &CHASSIS[m->chassis];
    if (m->ai == AI_HOLD) { m->thr = 0; mech_move(m, 0, dt); return; }
    if (m->ai == AI_CONVOY) {                                    /* a hauler: along its road at a steady pace, come what may */
        Vec3 to = v3_sub(m->goal, m->pos); float dy = wrap_pi(atan2f(to.x, to.z) - m->yaw);
        m->thr = approach(m->thr, fabsf(dy) > 1.0f ? 0.3f : 9.5f / c->speed, dt);
        mech_move(m, clampf(dy * 3, -1, 1), dt); return;
    }
    m->ai_t -= dt;
    /* who to fight: the nearest hostile it can find, looked for now and then */
    if (m->ai_t <= 0 || (m->target >= 0 && !g_mech[m->target].alive)) {
        m->ai_t = 0.6f + frnd() * 0.6f;
        float best = m->ai == AI_GUARD ? 420.0f : 750.0f; int bi = -1;
        for (int i = 0; i < MAXMECH; i++) {
            Mech *o = &g_mech[i];
            if (o == m || !o->alive || !hostile(m, o)) continue;
            float d = v3_len(v3_sub(o->pos, m->pos));
            if (i == m->target) d *= 0.75f;                     /* it sticks with the one it has */
            if (m->side == 0 && PLAYER->target == i) d *= 0.6f; /* the squad favours the player's target */
            if (d < best) { best = d; bi = i; }
        }
        m->target = (int8_t)bi;
        if (m->ai == AI_FOLLOW && g_order == 1 && PLAYER->target >= 0) m->target = PLAYER->target;
        if (m->ai == AI_RAID && bi >= 0 && best > 230) m->target = -1;            /* raiders keep to their errand unless something is close */
        if (m == PLAYER) {                                                      /* (the test pilot: buildings to knock down, when there are no mechs near) */
            float bs = 900; m->raid = -1;
            for (int i = 0; i < g_nst; i++) { Struct *s = &g_st[i]; if (!s->alive || s->side != 1 || (s->type != ST_HQ && s->type != ST_HANGAR && s->type != ST_DISH)) continue;
                float d = v3_len(v3_sub(v3(s->x, m->pos.y, s->z), m->pos)); if (d < bs) { bs = d; m->raid = (int8_t)i; } }
            if (m->raid >= 0 && bi >= 0 && best > 200) m->target = -1;
        }
        if ((rnd() & 3) == 0) m->strafe = -m->strafe;
        if (m->strafe == 0) m->strafe = (rnd() & 1) ? 1 : -1;
    }
    float turn = 0;
    Vec3 dest = m->goal; float want_thr = 0; int fight = m->target >= 0;
    if (m == PLAYER) { if (m->raid >= 0) dest = v3(g_st[m->raid].x, 0, g_st[m->raid].z); else if (g_nav_on) dest = g_nav; }   /* (the test pilot: on to the next nav point) */
    else if (m->ai == AI_FOLLOW && g_order == 2) dest = m->goal;
    else if (m->ai == AI_FOLLOW) {                               /* in formation behind the player */
        Mat3 pf = yaw_frame(PLAYER->yaw);
        dest = at(PLAYER->pos, &pf, v3(((m->id & 1) ? 1 : -1) * 22.0f * ((m->id + 1) / 2), 0, -24.0f));
        if (fight && g_order != 1 && v3_len(v3_sub(g_mech[m->target].pos, PLAYER->pos)) > 520) fight = 0;
    }
    if (fight) {
        Mech *t = &g_mech[m->target];
        Vec3 to = v3_sub(t->pos, m->pos); float dist = v3_len(to);
        /* the range it likes: where most of its guns reach */
        float pref = 0; int n = 0;
        for (int i = 0; i < m->nwp; i++) if (m->wp[i].ammo != 0 && mech_has(m, m->wp[i].sec)) { pref += WEAPON[m->wp[i].type].range; n++; }
        pref = n ? clampf(pref / n * 0.55f, 60, 330) : 60;
        float bearing = atan2f(to.x, to.z), head;
        if (dist > pref * 1.2f) { head = bearing; want_thr = 1; }
        else if (dist < pref * 0.55f) { head = bearing + m->strafe * 1.9f; want_thr = 0.7f; }      /* too close: peel away */
        else { head = bearing + m->strafe * 1.35f; want_thr = 0.65f; }                             /* circle */
        if (n == 0) { head = bearing + PI; want_thr = 1;          /* nothing left to shoot with: run, and once well clear, it is gone */
            if (m->side == 1 && v3_len(v3_sub(m->pos, PLAYER->pos)) > 600) { m->alive = 0; m->dying = 0; hud_msg("A HOSTILE HAS FLED", 2.5f); return; } }
        float dy = wrap_pi(head - m->yaw);
        turn = clampf(dy * 3, -1, 1);
        /* the torso follows the target; lead it a little, with the pilot's own error */
        Vec3 tc = mech_centre(t), eye = mech_centre(m);
        Vec3 tv = v3_scale(v3(sinf(t->yaw), 0, cosf(t->yaw)), t->speed);
        Vec3 aim = v3_add(tc, v3_scale(tv, dist / 300.0f));
        float err = (1 - m->skill) * dist * 0.035f;
        aim = v3_add(aim, v3(sinf(g_mech[0].phase * 0.7f + m->id * 2.1f) * err, cosf(m->phase * 0.9f + m->id) * err * 0.4f, cosf(g_mech[0].phase * 0.5f + m->id * 1.3f) * err));
        Vec3 ad = v3_sub(aim, eye);
        float ab = atan2f(ad.x, ad.z), tw = wrap_pi(ab - m->yaw);
        m->twist = approach(m->twist, clampf(tw, -c->twist, c->twist), c->twist_rate * dt);
        m->pitch = approach(m->pitch, atan2f(ad.y, sqrtf(ad.x * ad.x + ad.z * ad.z)), 1.5f * dt);
        m->aim = aim;
        float off = fabsf(wrap_pi(ab - (m->yaw + m->twist)));
        if (off < 0.07f && m->heat < 0.72f && mech_visible(m, t)) {
            float room = 0.8f - m->heat;
            for (int i = 0; i < m->nwp; i++) {
                const WeaponDef *w = &WEAPON[m->wp[i].type];
                if (dist > w->range || (w->kind == K_LRM && dist < 110) || w->heat > room) continue;
                if (combat_trigger(m, i)) room -= w->heat;
            }
        }
    } else if ((m->ai == AI_RAID || m == PLAYER) && m->raid >= 0 && g_st[m->raid].alive && v3_len(v3_sub(v3(g_st[m->raid].x, m->pos.y, g_st[m->raid].z), m->pos)) < 200) {
        /* at its mark: stand off and pour fire into the building */
        Struct *st = &g_st[m->raid];
        Vec3 aim = v3(st->x, st->y0 + st->h * 0.5f, st->z), ad = v3_sub(aim, mech_centre(m)); float dist = v3_len(ad);
        float ab = atan2f(ad.x, ad.z), tw = wrap_pi(ab - m->yaw);
        turn = clampf(tw * 2, -1, 1); want_thr = dist > 120 ? 0.5f : 0;
        m->twist = approach(m->twist, clampf(tw, -c->twist, c->twist), c->twist_rate * dt);
        m->pitch = approach(m->pitch, atan2f(ad.y, sqrtf(ad.x * ad.x + ad.z * ad.z)), 1.5f * dt);
        m->aim = aim;
        if (fabsf(wrap_pi(ab - (m->yaw + m->twist))) < 0.1f && m->heat < 0.7f)
            for (int i = 0; i < m->nwp; i++) if (dist < WEAPON[m->wp[i].type].range && WEAPON[m->wp[i].type].kind != K_LRM) combat_trigger(m, i);
    } else {
        Vec3 to = v3_sub(dest, m->pos); float dist = v3_len(to);
        m->twist = approach(m->twist, 0, c->twist_rate * dt); m->pitch = approach(m->pitch, 0, dt);
        if (dist > (m->ai == AI_FOLLOW ? 12.0f : 25.0f)) {
            float dy = wrap_pi(atan2f(to.x, to.z) - m->yaw);
            turn = clampf(dy * 3, -1, 1);
            want_thr = fabsf(dy) > 1.2f ? 0.3f : m->ai == AI_FOLLOW ? clampf(dist / 60.0f, 0.3f, 1) : 0.6f;
        }
        Mat3 f = yaw_frame(m->yaw + m->twist); m->aim = at(mech_centre(m), &f, v3(0, 0, 300));
    }
    /* walking into a wall or a slope and getting nowhere: turn off to one side for a while, then try again */
    if (m->unstick > 0) { m->unstick -= dt; turn = m->unstick > 2.0f ? (m->strafe ? m->strafe : 1) : 0; want_thr = 0.9f; }      /* turn away, then walk on a while */
    else if (m->thr > 0.3f && fabsf(m->speed) < 1.5f) { m->stuck += dt; if (m->stuck > 1.5f) { m->stuck = 0; m->unstick = 3.0f; m->strafe = (rnd() & 1) ? 1 : -1; } }
    else m->stuck = fmaxf(0, m->stuck - dt);
    m->thr = approach(m->thr, want_thr, 1.5f * dt);
    mech_move(m, turn, dt);
}
NOINL void ai_update(float dt) {
    for (int i = g_bot ? 0 : 1; i < MAXMECH; i++) {
        Mech *m = &g_mech[i];
        if (!m->alive) { if (m->dying > 0) mech_move(m, 0, dt); continue; }
        if (i == 0) { pilot(m, dt); continue; }
        if (m->ai == AI_NONE) { mech_move(m, 0, dt); continue; }
        pilot(m, dt);
    }
    /* gun turrets: they track the nearest enemy and put a shell out every couple of seconds */
    for (int i = 0; i < g_nst; i++) {
        Struct *s = &g_st[i];
        if (s->type != ST_TURRET || !s->alive) continue;
        float best = 340; int bi = -1;
        for (int k = 0; k < MAXMECH; k++) {
            Mech *o = &g_mech[k];
            if (!o->alive || (o->side == 1) == (s->side == 1)) continue;
            float d = v3_len(v3_sub(o->pos, v3(s->x, o->pos.y, s->z)));
            if (d < best) { best = d; bi = k; }
        }
        s->cd -= dt;
        if (bi < 0) continue;
        Vec3 tc = mech_centre(&g_mech[bi]);
        float want = atan2f(tc.x - s->x, tc.z - s->z), dy = wrap_pi(want - s->aim);
        s->aim = wrap_pi(s->aim + clampf(dy, -1.2f * dt, 1.2f * dt));
        if (fabsf(dy) < 0.1f && s->cd <= 0) { s->cd = 2.2f; turret_fire(i, tc); }
    }
}
