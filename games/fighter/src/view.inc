/* What the rules mean in pictures: poses that run into one another, feet that stay where they stand, the camera, and what each event sets off. */
static void sfx(int id, float v);
#include "sfxid.inc"
typedef struct { Pose from, now; float mix, mixn; uint8_t nr, clip, step[2]; Vec3 plant[2], sfrom[2]; float pyaw[2], sfyaw[2]; bool down[2], fresh; float yaw, jit, lead; Vec3 pos, last; } View;
static View g_v[2]; static Sim g_sim;
static float s_camyaw, s_camd, s_camh, s_camx, s_camz, s_aim; static float s_sup; static int s_hits, s_hitw, s_hitt, s_hitd; static const char *s_say; static int s_sayt, s_saybig;
static float ft_yaw(const Ftr *f) { return atan2f(f->fx, f->fz); }
static float clip_time(int w, const Ftr *f) {
    const Clip *c = clip_of(w, f->clip); if (c->loop) return f->t; switch (f->st) { case ST_HIT: case ST_BLOCK: case ST_PARRIED: case ST_FREED: case ST_LAND: case ST_RISE: case ST_PARRY: { const float k = f->st == ST_LAND || f->st == ST_RISE ? 0 : 5; if (f->t <= k || f->len <= k + 1) return f->t; return k + (f->t - k) * (c->len - k) / (f->len - k); } case ST_SUPERED: return f->clip == C_A_LAUNCH ? (f->t < 34 ? f->t : 34) : f->t < 12 ? f->t : 12; default: return f->t; }
}
/* Weight. Head, chest and hips hang on springs that a blow pushes, a start or stop drags, and that swing back; in the air the body turns as fast as it was
 * sent and its arms and legs are loose ends with a weight of their own. None of this is known to the rules. */
enum { SP_HEADL, SP_HEADY, SP_CHESTL, SP_CHESTY, SP_DROP, SP_BACK, SPRINGS };
static float s_sx[2][SPRINGS], s_sv[2][SPRINGS]; static struct { Vec3 p[4], o[4]; float turn[2], goal[2], sink; Vec3 vel; bool loose; } g_w[2];
static void push(int w, int k, float v) { s_sv[w][k] = clampf(s_sv[w][k] + v, -.22f, .22f); }
static void springs(int w, Pose *p) {
    static const float K[SPRINGS] = { .15f, .13f, .070f, .070f, .085f, .070f }, D[SPRINGS] = { .30f, .30f, .20f, .20f, .26f, .24f }, M[SPRINGS] = { .8f, .8f, .55f, .6f, .22f, .16f }; float *x = s_sx[w], *v = s_sv[w];
    v[SP_CHESTL] += x[SP_HEADL] * .022f; v[SP_CHESTY] += x[SP_HEADY] * .022f; v[SP_BACK] += x[SP_CHESTL] * .003f; v[SP_DROP] += fabsf(x[SP_CHESTL]) * .003f;      /* the struck part goes first and drags the next one along */
    for (int i = 0; i < SPRINGS; i++) { v[i] -= x[i] * K[i] + v[i] * D[i]; x[i] = clampf(x[i] + v[i], -M[i], M[i]); }
    const Quat c = q_ypr(x[SP_CHESTY], x[SP_CHESTL], 0), h = q_ypr(x[SP_CHESTY] * .4f, x[SP_CHESTL] * .4f, 0); p->qp = q_mul(h, p->qp); p->qc = q_mul(c, p->qc); p->qh = q_mul(q_ypr(x[SP_HEADY] + x[SP_CHESTY] * .5f, x[SP_HEADL] + x[SP_CHESTL] * .5f, 0), p->qh);
    p->pel.y -= x[SP_DROP]; p->pel.z += x[SP_BACK]; for (int k = 0; k < 2; k++) { p->hand[k].z += x[SP_CHESTL] * .12f; p->hand[k].y -= x[SP_DROP] * .3f; }
}
/* arms and legs of a body that nobody holds up */
static void loose_ends(int w, Pose *p, Vec3 pos, float yaw, float grip) {
    const Body *b = &act[w].b; const float cy = cosf(yaw), sy = sinf(yaw); const Vec3 go = v3_sub(pos, g_v[w].last); const float ank = b->f->j[B_FOOTL][1] + b->sole;
    for (int i = 0; i < 4; i++) {
        const int leg = i >> 1, k = i & 1; const Vec3 A = v3_add(b->at[leg ? (k ? B_THIGHR : B_THIGHL) : k ? B_ARMR : B_ARML], go); const Vec3 q = leg ? v3(p->foot[k].x, p->foot[k].y + ank, p->foot[k].z) : p->hand[k];
        Vec3 T = v3(cy * q.x + sy * q.z, q.y, -sy * q.x + cy * q.z); T = v3_add(leg ? pos : A, T); Vec3 *P = &g_w[w].p[i], *O = &g_w[w].o[i]; Vec3 v = v3_scale(v3_sub(*P, *O), .955f); const float vl = v3_len(v); if (vl > .16f) v = v3_scale(v, .16f / vl);
        *O = *P; Vec3 n = v3_add(*P, v); n.y -= g_sim.f[w].st == ST_DOWN || g_sim.f[w].st == ST_LOSE ? .0045f : .0026f; n = v3_lerp(n, T, grip); const float most = leg ? .84f * b->leg : .55f * b->arm, least = leg ? .34f * b->leg : .20f * b->arm; Vec3 d = v3_sub(n, A); const float l = v3_len(d) + 1e-5f; if (l > most) n = v3_mad(A, d, most / l); else if (l < least) n = v3_mad(A, d, least / l);
        if (n.y < .05f) { n.y = .05f; n.x = mixf(n.x, O->x, .5f); n.z = mixf(n.z, O->z, .5f); } *P = n;
        const Vec3 r = v3_sub(n, leg ? pos : A); const Vec3 e = v3(cy * r.x - sy * r.z, r.y, sy * r.x + cy * r.z); if (leg) p->foot[k] = v3(e.x, e.y - ank, e.z); else p->hand[k] = e;
    }
}
static void ends_follow(int w) { static const uint8_t E[4] = { B_HANDL, B_HANDR, B_FOOTL, B_FOOTR }; for (int i = 0; i < 4; i++) { g_w[w].o[i] = g_w[w].p[i]; g_w[w].p[i] = act[w].b.at[E[i]]; } }
/* how fast it has to turn to come down on its back: always the same all the way, as nothing pushes it any more */
static void tumbling(int w, const Ftr *f, bool fresh) {
    if (fresh) {
        Bone R; q_bone(g_v[w].now.qp, &R); const float now = atan2f(R.y.z, R.y.y); g_w[w].turn[1] = now; g_w[w].turn[0] = 0; const float g = 44 + f->grav, n = (f->vy + sqrtf((float)f->vy * f->vy + 2 * g * (f->y > 0 ? f->y : 0))) / g; const int end = fall_end(f); const float more = n > 34 ? 2 * PI : 0;
        g_w[w].goal[0] = end == END_AWAY ? PI + more : end == END_SIDE ? 74 * DEG + more : end == END_SLIDE ? 30 * DEG : 0; g_w[w].goal[1] = f->clip == C_A_FLIP ? 272 * DEG : now > PI / 2 ? 270 * DEG : end == END_SLIDE ? -106 * DEG : -88 * DEG;
    }
    const float g = 44 + f->grav, y = f->y > 0 ? f->y : 0, n = fmaxf(1, (f->vy + sqrtf(fmaxf(0, (float)f->vy * f->vy + 2 * g * y))) / g); for (int i = 0; i < 2; i++) g_w[w].turn[i] += (g_w[w].goal[i] - g_w[w].turn[i]) / n; g_w[w].sink += (1 - g_w[w].sink) / n;
}
/* A blow goes to where the other's body really is. The rules know no height of a body, only high, middle and low; so that a high blow does not pass over somebody
 * with a low stance (or stop at the chest of a giant), back, arm and leg are bent to it during the wind-up. Seen only: nothing here goes back into the rules. */
static float s_bend[2][5], s_bendto[2][5], s_bendstep[2][5]; static uint8_t s_bendnr[2]; static float s_bendy[2];
#ifdef MOTE_HOST
int g_noaim;
#endif
static float shoulder_y(const Body *b, const Pose *p, int k) {
    const Fig *f = b->f; Bone R, S, C; q_bone(p->qp, &R); q_bone(p->qc, &C); q_bone(q_mix(p->qp, p->qc, .5f), &S); const int a = k ? B_ARMR : B_ARML;
    const Vec3 u = bdir(&R, v3_sub(jv(f, B_SPINE), jv(f, 0))), v = bdir(&S, v3_sub(jv(f, B_CHEST), jv(f, B_SPINE))), q = bdir(&C, v3_sub(jv(f, a), jv(f, B_CHEST))); return p->pel.y + (u.y + v.y + q.y) * b->size;
}
static void bend_to(int w, Pose *p, bool frozen) {
    const Ftr *f = &g_sim.f[w], *o = &g_sim.f[!w]; const Body *b = &act[w].b, *ob = &act[!w].b; float *x = s_bend[w], *to = s_bendto[w], *st = s_bendstep[w]; const Move *m = f->st == ST_ATTACK && f->mv >= 0 ? move_of(w, f->mv) : 0;
#ifdef MOTE_HOST
    if (g_noaim) return;
#endif
    const int in = m ? m->s - 8 : 0; const bool on = m && f->t >= in && f->t <= m->s + m->a + 2 && !(m->flags & (F_SUPER | F_FAR | F_RING | F_THROW)) && m->ht <= H_MID && !in_air(o) && o->st != ST_DOWN && o->st != ST_RISE && !(m->ht == H_HIGH && o->crouch);
    if (!on) { if (!frozen) for (int i = 0; i < 5; i++) { if (to[i] != 0 || st[i] == 0) { to[i] = 0; st[i] = fabsf(x[i]) / 10 + 1e-4f; } } }
    else if (f->t < m->s && !frozen) {
        const int l = m->limb;
        if (s_bendnr[w] != f->nr) { s_bendnr[w] = f->nr; Pose q; clip_pose_at(clip_of(w, f->clip), m->s, b, &q, 0); s_bendy[w] = l >= LIMB_BODY ? shoulder_y(b, &q, 0) : l == LIMB_LL || l == LIMB_RL ? q.foot[l == LIMB_RL].y + .10f : shoulder_y(b, &q, l != LIMB_L) + q.hand[l != LIMB_L].y; }
        const float head = ob->at[B_HEAD].y, pel = ob->at[B_PELVIS].y, ch = ob->at[B_CHEST].y, top = fmaxf(head, pel);
        const float hi = m->ht == H_HIGH ? top + .10f : fmaxf(pel, ch) + .12f, lo = m->ht == H_HIGH ? top - .08f : fminf(pel, ch) - .02f; float d = s_bendy[w] > hi ? hi - s_bendy[w] : s_bendy[w] < lo ? lo - s_bendy[w] : 0; d = clampf(d, -.80f, .28f); const float left = m->s - f->t < 1 ? 1 : m->s - f->t;
        for (int i = 0; i < 5; i++) { to[i] = i == 4 ? (l >= LIMB_BODY ? d : 0) : i == l || (l == LIMB_BOTH && i < 2) ? d : 0; st[i] = fabsf(to[i] - x[i]) / left; }
    }
    if (!frozen) for (int i = 0; i < 5; i++) x[i] = x[i] < to[i] ? fminf(to[i], x[i] + st[i]) : fmaxf(to[i], x[i] - st[i]);
    float low = fminf(fminf(x[0], x[1]), x[4]); if (low < 0) { const float n = -low, dn = n * .34f, a = n * .62f; const float y0 = shoulder_y(b, p, 0), y1 = shoulder_y(b, p, 1); p->pel.y -= dn; p->pel.z -= n * .10f; p->qp = q_mul(q_ypr(0, a * .5f, 0), p->qp); p->qc = q_mul(q_ypr(0, a, 0), p->qc); p->qh = q_mul(q_ypr(0, a * .4f, 0), p->qh);
        p->hand[0].y += fminf(0, x[0]) + y0 - shoulder_y(b, p, 0) - (x[0] < 0 ? 0 : y0 - shoulder_y(b, p, 0)); p->hand[1].y += fminf(0, x[1]) + (x[1] < 0 ? y1 - shoulder_y(b, p, 1) : 0); }
    for (int k = 0; k < 2; k++) { if (x[k] > 0) p->hand[k].y += x[k]; if (x[2 + k] != 0 && p->foot[k].y > .03f) p->foot[k].y = fmaxf(.05f, p->foot[k].y + x[2 + k]); }
}
/* one step of a fighter's pose */
static float s_stand[2]; enum { LOWST = 1 << ST_HIT | 1 << ST_BLOCK | 1 << ST_PARRY | 1 << ST_SIDEIN | 1 << ST_SIDEOUT | 1 << ST_DASH | 1 << ST_RUN | 1 << ST_LAND };
static void view_pose(int w, bool frozen) {
    View *v = &g_v[w]; const Ftr *f = &g_sim.f[w]; const float hip = act[w].b.f->j[0][1]; const float sc = 1.0f / (Q * 1000); static Pose p, q; float yaw = ft_yaw(f); const bool fresh = v->fresh, change = v->fresh || v->nr != f->nr; const bool air = f->st == ST_AIR;
    if (change) { v->from = v->now; v->nr = f->nr; const int st = f->st; v->mix = v->fresh ? 1 : 0; v->mixn = st == ST_HIT || st == ST_BLOCK || st == ST_WALL ? 3 : st == ST_AIR ? 4 : st == ST_ATTACK ? 4 : st == ST_DOWN || st == ST_HELD ? 4 : st == ST_GUARD || st == ST_PARRY ? 4 : 8; v->clip = f->clip; }
    if (air) { if (change || !frozen) tumbling(w, f, change); } else g_w[w].sink = f->st == ST_DOWN || f->st == ST_LOSE ? 1 : 0;
    v->mix += 1 / v->mixn; if (v->mix > 1) v->mix = 1; v->yaw = v->fresh ? yaw : v->yaw + wrapa(yaw - v->yaw) * .5f; yaw = v->yaw;
    clip_pose_at(clip_of(w, f->clip), clip_time(w, f), &act[w].b, &p, air ? g_w[w].turn : 0);
    if (air) { const float down = (hip - .17f) * easef(clampf(g_w[w].sink, 0, 1)); p.pel.y -= down; for (int k = 0; k < 2; k++) p.foot[k].y = fmaxf(.02f, p.foot[k].y - down); }
    if (change) { clip_pose(clip_of(w, g_fd[w].d.idle), 0, &act[w].b, &q); s_stand[w] = q.pel.y < hip - .25f ? q.pel.y + .04f : 9; }
    if ((LOWST >> f->st & 1) && p.pel.y > s_stand[w]) { const float d = p.pel.y - s_stand[w]; p.pel.y -= d; p.qc = q_mul(p.qc, q_ypr(0, d * 1.1f, 0)); p.qh = q_mul(p.qh, q_ypr(0, d * -.3f, 0)); }
    if (f->st == ST_WALKF || f->st == ST_WALKB) { p.pel.y -= .015f; p.qc = q_mul(p.qc, q_ypr(0, f->st == ST_WALKF ? .10f : -.05f, 0)); }
    if (f->charge) { const float k = f->charge / 26.0f * .012f; p.hand[1].x += rns() * k; p.hand[1].y += rns() * k; p.pel.y += rns() * k * .4f; }
    if (v->mix < 1) { q = v->from; pose_mix(&q, &p, v->mix * (2 - v->mix)); p = q; } v->now = p;
    Vec3 pos = v3(f->x * sc, f->y * sc, f->z * sc); v->jit *= .7f; if (frozen && v->jit > .002f) { const float j = (g_tick & 2 ? 1 : -1) * v->jit; pos.x += cosf(yaw) * j * .3f + sinf(yaw) * j; pos.z += cosf(yaw) * j; }
    { const float dx = pos.x - g_sim.f[!w].x * sc, dz = pos.z - g_sim.f[!w].z * sc, l = sqrtf(dx * dx + dz * dz) + .001f; pos.x += dx / l * v->lead; pos.z += dz / l * v->lead; }      /* shoved aside by a body that leans in */
    const Vec3 go = fresh ? v3(0, 0, 0) : v3_sub(pos, v->pos); v->last = fresh ? pos : v->pos; v->pos = pos; const float cy = cosf(yaw), sy = sinf(yaw);
    if (fresh) { memset(s_sx[w], 0, sizeof s_sx[w]); memset(s_sv[w], 0, sizeof s_sv[w]); memset(&g_w[w], 0, sizeof g_w[w]); }
    if (!frozen && act[w].who == 10 && !fresh) { const Move *m = f->st == ST_ATTACK && f->mv >= 0 ? move_of(w, f->mv) : 0; const int late = m && m->power ? f->t - m->s - m->a : f->st == ST_IDLE ? f->t % 112 - 60 : -1; if (late >= 0 && late < 9) for (int i = 0; i < 2; i++) puff(v3_add(act[w].b.at[B_CHEST], v3(-sy * .14f + cy * (i * .2f - .1f), .34f, -cy * .14f - sy * (i * .2f - .1f))), v3(-sy * .02f + rns() * .008f, .035f, -cy * .02f + rns() * .008f), 22 + rnf() * 12, .05f + (m ? .05f : 0), 0xEF5C); }
    if (!frozen && act[w].who == 15 && !fresh) for (int i = 0; i <= (g_fd[w].d.walkf > 100); i++) { const Vec3 q = v3_add(act[w].b.at[i ? B_HANDL : B_HANDR], ball(.05f)); puff(q, v3(rns() * .004f, -.010f - rnf() * .012f, rns() * .004f), 26 + rnf() * 14, .05f + rnf() * .05f, 0x2009); if (g_tick % 3 == 0) part(P_GLOW, q, v3(rns() * .004f, -.012f, rns() * .004f), 34, .022f, 0xA2BF); }
    if (!frozen) {      /* starting and stopping drag the upper body */
        const float ahead = (go.x - g_w[w].vel.x) * sy + (go.z - g_w[w].vel.z) * cy; g_w[w].vel = go; push(w, SP_CHESTL, -clampf(ahead, -.03f, .03f) * .9f); push(w, SP_HEADL, -clampf(ahead, -.03f, .03f) * .7f);
        if (f->st == ST_ATTACK && f->mv >= 0) { const Move *m = move_of(w, f->mv); if (f->t == m->s + m->a && m->power) { push(w, SP_CHESTL, .012f + .012f * m->power); push(w, SP_DROP, .006f + .005f * m->power); } }
    }
    if (!frozen && !air) springs(w, &p); else if (frozen && !air) { const float sx[SPRINGS] = { s_sx[w][0], s_sx[w][1], s_sx[w][2], s_sx[w][3], s_sx[w][4], s_sx[w][5] }, sv[SPRINGS] = { s_sv[w][0], s_sv[w][1], s_sv[w][2], s_sv[w][3], s_sv[w][4], s_sv[w][5] }; springs(w, &p); memcpy(s_sx[w], sx, sizeof sx); memcpy(s_sv[w], sv, sizeof sv); }
    const bool limp = (air || (f->st == ST_SUPERED && f->y > 0) || ((f->st == ST_DOWN || f->st == ST_LOSE) && f->clip != C_KNEEL && f->clip != g_fd[w].d.lose && f->t < 46)) && act[w].b.hung && !fresh; if (limp && !frozen) loose_ends(w, &p, pos, yaw, air ? .055f : f->st == ST_SUPERED ? .09f : .12f + f->t * .020f);
    else if (limp) { const Vec3 P[4] = { g_w[w].p[0], g_w[w].p[1], g_w[w].p[2], g_w[w].p[3] }, O[4] = { g_w[w].o[0], g_w[w].o[1], g_w[w].o[2], g_w[w].o[3] }; loose_ends(w, &p, pos, yaw, .02f); memcpy(g_w[w].p, P, sizeof P); memcpy(g_w[w].o, O, sizeof O); }
    /* feet: one that stands stays on its plate and turns on its ball; when the body has gone too far from it, it takes a quick step after it */
    const Fig *F = act[w].b.f; const float ball = v3_len(v3(F->j[B_TOEL][0] - F->j[B_FOOTL][0], 0, F->j[B_TOEL][2] - F->j[B_FOOTL][2])); const bool ground = pos.y < .02f && (clip_of(w, f->clip)->tumble != 1 || (f->st == ST_ATTACK && f->t < 12)) && f->st != ST_HELD && !limp;
    for (int k = 0; k < 2; k++) {
        if (ground && p.foot[k].y < 0) p.foot[k].y = 0; const Vec3 q = p.foot[k]; const Vec3 D = v3(pos.x + cy * q.x + sy * q.z, 0, pos.z - sy * q.x + cy * q.z); const float dyaw = yaw + p.fyaw[k];
        if (!ground || q.y > .03f || v->fresh) { v->down[k] = false; v->step[k] = 0; v->plant[k] = D; v->pyaw[k] = dyaw; continue; }
        if (!v->down[k]) { v->down[k] = true; v->step[k] = 0; v->plant[k] = D; v->pyaw[k] = dyaw; }
        const float bx = D.x + ball * sinf(dyaw), bz = D.z + ball * cosf(dyaw), hx = v->plant[k].x + ball * sinf(v->pyaw[k]), hz = v->plant[k].z + ball * cosf(v->pyaw[k]), ex = bx - hx, ez = bz - hz, e = sqrtf(ex * ex + ez * ez); const bool quick = f->st == ST_DASH || f->st == ST_HOP || f->st == ST_RUN || f->st == ST_ATTACK || f->st == ST_HIT || f->st == ST_BLOCK; float up = 0;
        if (!v->step[k] && e > (f->st == ST_ATTACK ? .10f : quick ? .20f : .13f) && (!v->step[!k] || e > .30f)) { v->step[k] = 1; v->sfrom[k] = v->plant[k]; v->sfyaw[k] = v->pyaw[k]; }
        else if (!v->step[k] && !frozen) { const float ea = wrapa(dyaw - v->pyaw[k]), a = fabsf(ea); if (a > .10f) { const float r = clampf(ea * .6f, -.50f, .50f); v->pyaw[k] += r; v->plant[k].x = hx - ball * sinf(v->pyaw[k]); v->plant[k].z = hz - ball * cosf(v->pyaw[k]); up = clampf(fabsf(r) * 1.6f, 0, .45f); } }
        float lift = 0; if (v->step[k]) { const int n = quick ? 5 : 8; const float t = (float)v->step[k] / n; if (!frozen) v->step[k]++; const float t_ = fminf(1, t * 1.18f), g = t_ * t_ * (3 - 2 * t_); const float far = (f->st == ST_WALKF ? .10f : f->st == ST_WALKB ? -.10f : 0); const Vec3 to = v3(D.x + sy * far, 0, D.z + cy * far); v->plant[k] = v3_lerp(v->sfrom[k], to, g > 1 ? 1 : g); v->pyaw[k] = v->sfyaw[k] + wrapa(dyaw - v->sfyaw[k]) * (g > 1 ? 1 : g); lift = sinf(PI * clampf(t, 0, 1)) * (quick ? .035f : .055f); if (t >= 1) { v->step[k] = 0; lift = 0; if (!quick || f->st == ST_RUN) sfx(SX_STEP, .5f); if (g_flood > .3f) ripple(v->plant[k], .6f); } }
        const float rx = v->plant[k].x - pos.x, rz = v->plant[k].z - pos.z; p.foot[k] = v3(cy * rx - sy * rz, q.y + lift, sy * rx + cy * rz); p.fyaw[k] = wrapa(v->pyaw[k] - yaw); if (lift > 0) p.fpit[k] += lift * 4; if (up > p.fpit[k]) p.fpit[k] = up;
    }
    if (v->fresh) { memset(s_bend[w], 0, sizeof s_bend[w]); s_bendnr[w] = (uint8_t)(f->nr - 1); } if (!limp) bend_to(w, &p, frozen);
    v->fresh = false; body_pose(&act[w].b, &p, pos, yaw); if (!limp && !frozen) ends_follow(w); if (!frozen || !act[w].b.hung) body_hang(&act[w].b, true); else body_hang(&act[w].b, false);
}
/* a blow lands: the part it meets goes first */
static void shove(int w, int limb, int power, bool blocked) {
    const Ftr *o = &g_sim.f[!w]; const int v = !w; const float k = (blocked ? .35f : 1) * (.045f + .045f * power); const Move *m = g_sim.f[w].mv >= 0 ? move_of(w, g_sim.f[w].mv) : 0; const int ht = m ? m->ht : H_MID; const float side = o->clip == C_H_LEFT ? -1 : o->clip == C_H_RIGHT ? 1 : (limb == LIMB_L || limb == LIMB_LL ? .35f : -.35f);
    if (ht == H_HIGH) { push(v, SP_HEADL, -k); push(v, SP_HEADY, side * k); push(v, SP_CHESTY, side * k * .3f); } else if (ht == H_LOW) { push(v, SP_DROP, k * .5f); push(v, SP_CHESTL, k * .5f); push(v, SP_HEADL, k * .3f); } else { push(v, SP_CHESTL, k * .75f); push(v, SP_BACK, -k * .4f); push(v, SP_HEADL, k * .55f); push(v, SP_CHESTY, side * k * .4f); }
    push(v, SP_DROP, k * .22f); if (blocked) push(w, SP_CHESTL, -.03f - .02f * power);
}
/* two bodies do not stand in one another: whoever is not attacking gives way */
static void view_apart(void) {
    const float sc = 1.0f / (Q * 1000); const Ftr *a = &g_sim.f[0], *b = &g_sim.f[1]; float dx = (b->x - a->x) * sc, dz = (b->z - a->z) * sc; const float l = sqrtf(dx * dx + dz * dz) + .001f; dx /= l; dz /= l; static const uint8_t IN[3] = { B_PELVIS, B_CHEST, B_HEAD }; float gap = 9;
    if (!act[0].b.hung || !act[1].b.hung) return; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { const Vec3 p = act[0].b.at[IN[i]], q = act[1].b.at[IN[j]]; if (fabsf(p.y - q.y) > .30f) continue; const float g = (q.x - p.x) * dx + (q.z - p.z) * dz; if (g < gap) gap = g; }
    const int give = a->st == ST_ATTACK || a->st == ST_THROW ? 1 : 0; const float miss = .40f - gap; g_v[!give].lead *= .85f; if (miss > 0) g_v[give].lead += miss * .7f; else g_v[give].lead += (miss > -.05f ? 0 : -g_v[give].lead * .12f); if (g_v[give].lead > .55f) g_v[give].lead = .55f;
}
static Vec3 limb_tip(int w, int limb) { const Body *b = &act[w].b; const int h = limb == LIMB_L ? B_HANDL : limb == LIMB_R || limb == LIMB_BOTH ? B_HANDR : limb == LIMB_LL ? B_TOEL : limb == LIMB_RL ? B_TOER : B_CHEST; return b->at[h]; }
static Vec3 mark_of(int w, int limb) {      /* where the blow meets the other's body */
    const Body *o = &act[!w].b, *b_ = &act[w].b; Vec3 t = limb_tip(w, limb); if ((limb == LIMB_LL || limb == LIMB_RL) && act[w].who > 1 && act[w].who != 8) { const Vec3 k = b_->at[limb == LIMB_LL ? B_SHINL : B_SHINR], d = v3_sub(k, t); Vec3 e = v3_sub(o->at[B_PELVIS], b_->at[B_PELVIS]); e.y = 0; if (d.y > .20f && d.x * e.x + d.z * e.z > -.02f) return v3_mad(v3_mad(k, e, .06f / (v3_len(e) + .1f)), cam.F, -.34f); }      /* a kick with the knee is marked at the knee, on the side one looks from */
    int best = B_CHEST; float bd = 9; static const uint8_t AT[6] = { B_HEAD, B_CHEST, B_PELVIS, B_SHINL, B_SHINR, B_NECK }; for (int i = 0; i < 6; i++) { const float d = v3_len(v3_sub(o->at[AT[i]], t)); if (d < bd) { bd = d; best = AT[i]; } }
    Vec3 p = o->at[best]; if (best == B_HEAD) p.y += .08f; return v3_lerp(p, t, bd < .5f ? .55f : .25f);
}
static void light(int w, Vec3 from, float k, const float c[3]) { Actor *A = &act[w]; A->fxdir = v3_norm(v3_sub(from, act[w].b.at[B_CHEST])); s_lightk[w] = k; A->fxr = c[0]; A->fxg = c[1]; A->fxb = c[2]; }
static bool words_for_beginners(void);
static void say(const char *t, int n, int big) { s_say = t; s_sayt = n; s_saybig = big; }
static const float PALE[3] = { .9f, .95f, 1 };
static Vec3 dir_of(int w) { const Ftr *f = &g_sim.f[w]; return v3(f->fx / 1024.0f, 0, f->fz / 1024.0f); }
static void gust(int w, Vec3 v) { act[w].b.wind = v3_add(act[w].b.wind, v); }
static void blow(int w, Vec3 p, int power, bool counter) {      /* the flash and what flies off, by whose blow it is */
    const bool fire = STYLE[act[w].who].fam == FAM_FIRE; const Vec3 d = dir_of(w), dir = v3(d.x, .15f, d.z); const float e = .5f + power * .35f;
    glow(w, p, 7 + power * 3, .15f + .10f * power);
    if (fire) { if (act[w].who == 0) drops(p, dir, 5 + power * 7, .035f + .012f * power); for (int i = 0; i < 3 + power * 4; i++) flame(w, v3_add(p, ball(.05f)), v3_add(v3_scale(dir, .02f + rnf() * .05f), ball(.03f + .014f * power)), 9 + rnf() * 6 + power * 3, .07f + .025f * power); if (power > 1) if (act[w].who == 0) embers(p, .25f, 10); }
    else { const int c = act[w].who; thins(p, dir, 5 + power * 6, .10f + .03f * power, COL[c][0], COL[c][1]); if (c == 1) for (int i = 0; i < 2 + power; i++) bolt(w, p, v3_add(p, ball(.24f + .15f * power)), 5 + power * 2, .06f); }
    if (counter) for (int i = 0; i < 8; i++) { const float a = i * PI / 4; part(P_THIN, p, v3_add(v3_scale(cam.R, cosf(a) * .16f), v3(0, sinf(a) * .16f, 0)), 10, .02f, 0xFFE6); }
    if (power > 0) wave(p, .035f + .022f * power, .35f + .22f * power); gust(!w, v3_scale(dir, .006f * (1 + power)));
    light(!w, v3_mad(p, dir, -.5f), clampf(e, 0, 1.2f), ELEM[act[w].who]); light(w, p, e * .6f, ELEM[act[w].who]);
}
/* a heavy blow has a shape of its own: what the blow does to the other decides which */
static void great(int w, const Move *m, Vec3 p, int power) {
    const Vec3 d = dir_of(w), o = g_v[!w].pos, floor = v3(o.x, 0, o.z); const float z = power > 2 ? 1.15f : .85f;
    switch (m->react) {
    case R_LAUNCH: shape(w, SH_PILLAR, floor, d, 34 + power * 5, z * .85f); crack(floor, .9f + .25f * power, w); chips(floor, 6 + power * 2, .10f); break;
    case R_KNOCK: shape(w, SH_JET, v3_mad(p, d, -.15f), d, 24 + power * 5, z); wave(v3_mad(p, d, .6f), .10f, .8f); break;
    case R_SPIN: shape(w, SH_WHEEL, p, d, 28 + power * 4, z); break;
    case R_SLAM: shape(w, SH_FLOOR, floor, d, 30 + power * 4, z); crack(floor, 1.1f + .2f * power, w); chips(floor, 8, .10f); break;
    default: shape(w, SH_BURST, p, d, 22 + power * 3, z * 1.2f); break;
    }
    s_after[!w].n = 30 + power * 22; s_after[!w].w = (uint8_t)w; if (act[w].who == 2 || act[w].who == 5) for (int i = 0; i < 6 + 5 * power; i++) { Part *q = part(P_CHIP, p, v3_add(v3_scale(d, .03f + rnf() * .05f), ball(.05f)), 40 + rnf() * 30, .02f + rnf() * .04f, act[w].who == 2 ? COL[2][1 + i % 2] : 0x31A7); if (q) q->v.y += .03f; }
    if (act[w].who == 4) { wave(p, .13f, 1.2f); dust(floor, 10, 1.1f); }
    steam(floor, 5, .5f); if (act[w].who == 1) for (int i = 0; i < 4; i++) { const float a = rnf() * 2 * PI; bolt(w, v3(o.x, .04f, o.z), v3(o.x + sinf(a) * .9f, .04f, o.z + cosf(a) * .9f), 14 + i * 3, .08f); }
}
static struct { Vec3 from, d; int t; } g_run[2];      /* something that runs along the floor towards the other */
static const uint8_t ELS[] = { SX_BURN, SX_WALL, SX_SWINGBIG, SX_SLIDE, SX_BURN, SX_SLIDE, SX_SWINGBIG, SX_FALL, SX_SWINGBIG, SX_THUNDER };
static void on_event(const Event *e) {
    const int w = e->who, c = act[w].who, pw = e->power;
    switch (e->type) {
    case EV_HIT: { shove(w, e->limb, pw, false); const Vec3 p = mark_of(w, e->limb); blow(w, p, pw, e->counter & 1); act[!w].white = .16f + .13f * pw; g_v[!w].jit = .014f + .012f * pw; s_shake = fmaxf(s_shake, .6f + pw * 1.5f); s_push = fmaxf(s_push, pw * .030f); if (pw > 1) { ring(g_v[!w].pos, .10f + pw * .04f, COL[c][1], .9f, .13f); dust(g_v[!w].pos, 5, .5f); if (!g_sim.f[w].sup && g_sim.f[w].mv >= 0) great(w, move_of(w, g_sim.f[w].mv), p, pw); }
        if (pw) mote->rumble(.25f * pw, 40 + 40 * pw); sfx(pw > 1 ? SX_HEAVY : pw ? (e->limb >= LIMB_LL ? SX_KICK : SX_PUNCH) : SX_JAB, 1); if (pw > 0) sfx(c > 5 ? ELS[c - 6] : c ? SX_ZAP : SX_BURN, .35f + .2f * pw); if (pw > 0) sfx(SX_GRUNT + (g_fd[!w].d.voice & 1), .8f); s_hits = g_sim.f[!w].combo; s_hitw = w; s_hitd = g_sim.f[!w].cdmg; s_hitt = 70; if (e->counter & 1) say("COUNTER", 36, 0); else if (e->counter & 2 && w == 1 && words_for_beginners()) say(move_of(w, e->mv)->ht == H_LOW ? "LOW" : "HIGH", 50, 0); break; }
    case EV_BLOCK: { shove(w, e->limb, pw, true); const Vec3 p = mark_of(w, e->limb); thins(p, v3(0, .3f, 0), 5 + pw * 3, .07f, 0xC69F, WHITE); part(P_GLOW, p, v3(0, 0, 0), 6, .18f + .06f * pw, 0x6BDF); if (pw) wave(p, .04f, .3f + .1f * pw); light(!w, p, .35f, PALE); s_shake = fmaxf(s_shake, .3f + pw * .6f); sfx(SX_BLOCK, .7f + .15f * pw); if (w == 1 && words_for_beginners()) { s_hitw = 1; say("GUARDED", 30, 0); } break; }
    case EV_PARRY: { const Vec3 p = v3_lerp(act[0].b.at[B_CHEST], act[1].b.at[B_CHEST], .5f); part(P_GLOW, p, v3(0, 0, 0), 14, .8f, WHITE); for (int i = 0; i < 18; i++) { const float a = i * PI / 9; part(P_THIN, p, v3_add(v3_scale(cam.R, cosf(a) * .15f), v3(0, sinf(a) * .15f, 0)), 13, .02f, i & 1 ? WHITE : COL[c][1]); } ring(g_v[w].pos, .16f, WHITE, 1, .17f); wave(p, .10f, 1); act[w].white = .7f; s_push = .06f; sfx(SX_PARRY, 1); say("PARRY", 40, 0); break; }
    case EV_ARMOUR: { const Vec3 p = mark_of(w, e->limb); part(P_GLOW, p, v3(0, 0, 0), 9, .4f, COL[!c][1]); act[!w].white = .5f; sfx(SX_BLOCK, 1); break; }
    case EV_WHIFF: break; case EV_SWING: sfx(pw > 1 ? SX_SWINGBIG : SX_SWING, .4f + .2f * pw); break;
    case EV_STEP: sfx(SX_STEP, .8f); break; case EV_DASH: dust(g_v[w].pos, 3, .35f); sfx(SX_SLIDE, .7f); break; case EV_JUMP: dust(g_v[w].pos, 3, .4f); sfx(SX_SWING, .5f); break;
    case EV_LAND: push(w, SP_DROP, .05f); dust(g_v[w].pos, pw ? 9 : 4, pw ? .8f : .4f); if (pw) { s_shake = fmaxf(s_shake, 1.8f); ring(g_v[w].pos, .10f, 0xB5B6, .45f, .10f); sfx(SX_FALL, 1); } else sfx(SX_STEP, 1); break;
    case EV_WALL: { const Vec3 p = act[w].b.at[B_CHEST]; wave(p, .08f, .8f); chips(g_v[w].pos, 6, .07f); thins(p, v3(0, .4f, 0), 14, .12f, 0xFE8C, WHITE); part(P_GLOW, p, v3(0, 0, 0), 12, .6f, 0xFE8C); dust(g_v[w].pos, 10, .7f); s_shake = 5; s_push = .08f; act[w].white = .6f; mote->rumble(.7f, 160); sfx(SX_WALL, 1); say("WALL", 36, 0); break; }
    case EV_KO: ring(g_v[!w].pos, .22f, COL[c][1], 1, .20f); wave(act[!w].b.at[B_CHEST], .13f, 1); s_after[!w].n = 170; s_after[!w].w = (uint8_t)w; if (!g_sim.f[w].sup) shape(w, SH_BURST, act[!w].b.at[B_CHEST], dir_of(w), 40, 1.6f); s_push = .16f; s_shake = 6; mote->rumble(1, 350); sfx(SX_KO, 1); say(g_sim.winner == 2 ? "DOUBLE K.O." : "K.O.", 110, 3)      /* 3: high up, above the fire */; break;
    case EV_SUPER: s_sup = 1; light(!w, act[w].b.at[B_CHEST], .8f, ELEM[c]); act[w].white = .22f; sfx(SX_SUPER, 1); if (!g_sim.train) say(move_name(w, e->mv), 60, 2); mote->rumble(.4f, 300); break;
    case EV_CHARGE: glow(w, limb_tip(w, e->limb), 9, pw ? .34f : .22f); wave(limb_tip(w, e->limb), .03f, pw ? .7f : .4f); if (c) thins(limb_tip(w, e->limb), v3(0, 0, 0), 8, .08f, COL[c][0], COL[c][1]); else drops(limb_tip(w, e->limb), v3(0, .5f, 0), 8, .03f); sfx(c > 5 ? ELS[c - 6] : c ? SX_ZAP : SX_BURN, pw ? .9f : .5f); break;
    case EV_GROUND: { const Vec3 p = limb_tip(w, e->limb), q = v3(p.x, 0, p.z); crack(p, 1.5f, w); ring(p, .20f, COL[c][1], 1, .16f); dust(p, 10, 1); chips(q, 12, .11f); steam(q, 7, .8f); wave(v3(p.x, .2f, p.z), .10f, 1); s_shake = 4.5f; shape(w, SH_FLOOR, q, dir_of(w), 40, 1.15f); if (STYLE[c].fam == FAM_ARC) shape(w, SH_PILLAR, q, dir_of(w), 16, .7f); gust(!w, v3(0, .02f, 0)); mote->rumble(.8f, 200); sfx(SX_QUAKE, 1); break; }
    case EV_WAVE: { const Move *m = move_of(w, e->mv); if (!(m->flags & F_FAR)) { blow(w, limb_tip(w, e->limb), 1, false); break; } const Vec3 a = v3(g_v[w].pos.x, 0, g_v[w].pos.z), d = dir_of(w); g_run[w].from = v3_mad(a, d, .45f); g_run[w].d = d; g_run[w].t = 1; crack(v3_mad(a, d, .5f), .8f, w); s_shake = 4; sfx(SX_QUAKE, 1); sfx(c ? SX_THUNDER : SX_BURN, 1); break; }
    case EV_GRAB: sfx(SX_GRAB, 1); if (e->who == 1 && words_for_beginners()) { s_hitw = 1; say("THROW: press A", 40, 0); } break; case EV_FREED: thins(act[w].b.at[B_CHEST], v3(0, .2f, 0), 10, .08f, WHITE, 0xC69F); say("ESCAPED", 36, 0); sfx(SX_PARRY, .7f); break; case EV_THROWN: sfx(SX_SWINGBIG, .9f); break;
    case EV_ROUND: { static const char *const R[] = { "ROUND 1", "ROUND 2", "ROUND 3", "ROUND 4", "ROUND 5", "ROUND 6", "ROUND 7", "ROUND 8", "ROUND 9" }; say(R[e->mv % 9], 62, 1); sfx(SX_ROUND, 1); break; } case EV_FIGHT: say("FIGHT", 44, 1); sfx(SX_FIGHT, 1); break;
    case EV_WINPOSE: sfx(SX_WIN, 1); break;
    }
}
/* the two great shows: what happens at which step. o: the one who is hit, at: who does it */
#include "showtab.inc"      /* the supers */
/* what a move draws behind it while it runs, what it gathers before it, and what a super sets off on its way */
static void view_moves(bool frozen) {
    float dim = 32; for (int w = 0; w < 2; w++) {
        if (s_after[w].n > 12 && (g_sim.f[w].st == ST_RISE || g_sim.f[w].st == ST_IDLE)) s_after[w].n = 12;      /* whoever gets up shakes it off */
        if (g_run[w].t > 0 && !frozen) { const int t = g_run[w].t++; if (t % 4 == 1) { const int i = t / 4; const Vec3 q = v3_mad(g_run[w].from, g_run[w].d, .62f * i); shape(w, SH_PILLAR, q, g_run[w].d, 20 + i * 4, .42f + i * .10f); if (i & 1) crack(q, .7f, w); chips(q, 3, .07f); steam(q, 1, .2f); } if (t > 16) g_run[w].t = 0; }
        const Ftr *f = &g_sim.f[w]; const bool arc_ = STYLE[act[w].who].fam == FAM_ARC; const Body *b = &act[w].b; for (int k = 0; k < 2; k++) { g_trail[w][k].was = g_trail[w][k].on; g_trail[w][k].on = 0; } if (arc_ && (f->st == ST_DASH || f->st == ST_HOP || f->st == ST_SIDEIN || f->st == ST_SIDEOUT || f->st == ST_RUN) && f->t % 5 == 2) ghost_keep(w); if (f->st != ST_ATTACK || f->mv < 0) continue; const Move *m = move_of(w, f->mv); const int from = m->s - (m->power > 1 ? 9 : 5), to = m->s + m->a + 3;
        if (m->power > 1 && !f->sup && f->t < m->s - 3 && f->t > 2) { gather(w, limb_tip(w, m->limb), m->power > 2 || f->charge ? .85f : .60f); gust(w, v3(0, .0016f, 0)); dim = fminf(dim, m->power > 2 ? 17 : 23); light(w, limb_tip(w, m->limb), .26f, ELEM[act[w].who]); }
        const bool sw = (f->t >= from && f->t <= to) || (f->sup == 2 && f->t > 34 && f->t < 118); if (sw) for (int k = 0; k < 2; k++) {
            int h = -1; if (m->limb == LIMB_BOTH || f->sup) h = arc_ && f->sup ? (k ? B_TOER : B_TOEL) : k ? B_HANDR : B_HANDL; else if (!k) h = m->limb == LIMB_L ? B_HANDL : m->limb == LIMB_R ? B_HANDR : m->limb == LIMB_LL ? B_TOEL : m->limb == LIMB_RL ? B_TOER : B_ARML; if (h < 0) continue;
            const Vec3 t = b->at[h], r = b->at[h == B_TOEL || h == B_TOER ? h - 2 : h - 1]; trail_add(w, k, v3_lerp(t, r, -.18f), v3_lerp(t, r, m->power > 1 || f->sup ? .75f : .45f)); if (m->power > 1 && !frozen) { if (arc_) { if (g_tick & 1 && act[w].who == 1) bolt(w, t, v3_add(t, ball(.24f)), 4, .05f); } else { Trail *T = &g_trail[w][k]; T->hot = 1; const Vec3 was = T->n > 1 ? T->a[1] : t; const int n = clampi((int)(v3_len(v3_sub(t, was)) / .16f), 1, 2); for (int i = 0; i < n; i++) flame(w, v3_lerp(v3_lerp(t, was, (float)i / n), r, rnf() * .4f), ball(.007f), 7 + rnf() * 4, .07f + rnf() * .04f); if (g_tick & 1 && act[w].who != 2) part(P_DROP, t, ball(.02f), 18, .02f, COL[act[w].who][1]); } } }
        if (arc_ && !frozen && ((m->power > 1 && f->t > m->s - 12 && f->t < m->s + 6) || (f->sup == 2 && f->t > 34 && f->t < 118)) && f->t % 4 == 0) ghost_keep(w);
        if (f->sup) { show_run(w, f->t, f->sup == 2, frozen); if (!frozen && f->sup == 2 && f->t == 112) { s_still = 24; s_night_ = 74; s_stillw = w; s_after[!w].n = 130; s_after[!w].w = (uint8_t)w; } }
    }
    for (int i = 0; i < 4; i++) if (s_shape[i].t < s_shape[i].len * .5f && s_shape[i].size > .7f) dim = fminf(dim, 24);
    s_dim += (dim - s_dim) * (dim < s_dim ? .16f : .07f); lk.dim = (uint16_t)(s_dim + .5f);
}
static int s_shot = -1;      /* which cut of a super the camera shows */
static void view_reset(void) { fx_clear(); for (int w = 0; w < 2; w++) { memset(&g_v[w], 0, sizeof g_v[w]); g_v[w].fresh = true; act[w].b.hung = false; act[w].white = act[w].tint = act[w].fxk = 0; act[w].show = 1; act[w].fxdir = v3(0, 1, 0); } s_camd = 0; s_shot = -1; memset(g_run, 0, sizeof g_run); s_hits = 0; s_hitt = 0; s_say = 0; s_sup = 0; s_ink = s_inkbase; }
/* the camera stands square to the line between the two, and follows it round */
static void view_camera(int steps) {
    s_sup += ((g_sim.dark ? 1 : 0) - s_sup) * .2f;
    const Vec3 a = g_v[0].pos, b = g_v[1].pos; float dx = b.x - a.x, dz = b.z - a.z; const float sep = sqrtf(dx * dx + dz * dz) + .001f; const float want = atan2f(dx / sep, dz / sep) - PI / 2 + PI; float high = fmaxf(a.y, b.y);
    /* all of both bodies belongs in the picture, also when one lies on the plates or flies */
    const float ux = dx / sep, uz = dz / sep, cx = (a.x + b.x) / 2, cz = (a.z + b.z) / 2; float lo = 9, hi = -9, tall = 0; static const uint8_t IN[5] = { B_HEAD, B_PELVIS, B_TOEL, B_TOER, B_CHEST }; for (int w = 0; w < 2; w++) for (int i = 0; i < 5; i++) { const Vec3 p = act[w].b.at[IN[i]]; const float q = (p.x - cx) * ux + (p.z - cz) * uz; if (q < lo) lo = q; if (q > hi) hi = q; const float y_ = p.y + (i || act[w].who < 10 ? 0 : fmaxf(0, act[w].b.f->j[B_HEAD][1] - 1.62f) * .6f); if (y_ > tall) tall = y_; }
    lo -= .20f; hi += .20f; const float off = clampf((lo + hi) / 2, -1.2f, 1.2f); float d = (hi - lo) * 208 / 122, mx = cx + ux * off, mz = cz + uz * off, yw = want, wide = 0, aim = 0; if (d < 3.95f) d = 3.95f; static float s_tall; const float up = clampf((tall - s_tall) / (steps > 0 ? steps : 1), 0, .09f); if (steps > 0) s_tall = tall; float dt_ = (tall + .15f + up * 9) * 208 / 104; if (dt_ > 6.4f) dt_ = 6.4f;      /* seen ahead: a body on its way up */
    if (d < dt_) d = dt_; if (d > 7) d = 7; float h = 1.12f + high * .20f;
    int shot = -1; for (int w = 0; w < 2; w++) if (g_sim.f[w].sup) {      /* a small film: near the face, from low down, round them, far off for the end. Between two shots the picture jumps */
        const Ftr *f = &g_sim.f[w]; const Vec3 me = g_v[w].pos, you = g_v[!w].pos; const float sd = w ? -1 : 1; const int t = f->t; wide = 1;
        if (t < 30) { const float k = ease(0, 1, (float)(34 - (g_sim.frz > 34 ? 34 : g_sim.frz) + t) / 40); mx = mixf(me.x, mx, .20f * k); mz = mixf(me.z, mz, .20f * k); aim = 1 - k * .5f; const float tl = act[w].who == 11 || act[w].who == 15 ? fmaxf(1, act[w].b.at[B_HEAD].y / 1.62f) : 1; d = (2.75f + .7f * k) * tl; yw += sd * (.75f - .5f * k); h = (1.0f + .1f * k) * tl; }
        else if (f->sup == 2) {
            if (t < 58) { shot = 1; yw -= sd * .55f; d = fmaxf(d * .82f, 3.2f); h = .45f; aim = .15f; }
            else if (t < 82) { shot = 2; const float k = (t - 58) / 24.0f; yw += sd * (.85f - .5f * k); d = fmaxf(3.0f, dt_ * .84f); h = 1.25f; mx = mixf(mx, you.x, .5f); mz = mixf(mz, you.z, .5f); aim = .35f; }
            else if (t < 112) { shot = 3; const float k = (t - 82) / 30.0f; yw -= sd * (.25f + .2f * k); d = 5.3f - 1.3f * k * k; h = .55f; mx = mixf(mx, you.x, .25f); mz = mixf(mz, you.z, .25f); aim = .2f; }
            else { shot = 4; const float k = ease(112, 165, t); d = fmaxf(4.6f + .5f * k, dt_); h = .8f + .8f * k; yw += sd * .25f * k; }
        } if (t >= 30 && shot != 2 && shot != 3 && d < dt_) d = dt_;
        if (shot > 1 && (act[0].who == 11 || act[0].who == 15) && (act[1].who == 11 || act[1].who == 15)) d *= shot == 4 ? 1.08f : 1.28f; }      /* two giants: a little further back, or they fill the picture and it gets slow */
    /* near the edge the eye swings towards the wall, so it is seen from inside and at a slant instead of end on; out over the near edge it rises a little */
    { const float fx = sinf(want), fz = cosf(want), lat = -mx * fz + mz * fx, dep = mx * fx + mz * fz; const float q = clampf((fabsf(lat) - RING_R * .42f) / (RING_R * .40f), 0, 1), n_ = clampf((-dep - RING_R * .45f) / (RING_R * .40f), 0, 1); yw -= (lat > 0 ? 1 : -1) * .34f * q * q * (3 - 2 * q); h += .16f * n_; }
    if (g_sim.phase == PH_INTRO && g_sim.round == 0) { const float k = ease(0, 100, g_sim.phase_t); yw += (1 - k) * .75f; d += (1 - k) * .55f; h -= (1 - k) * .45f; }
    static float s_low; float low = 0;      /* a winner who ends near the floor: the picture goes down to him, or the words of the result cover him */
    if (g_sim.phase >= PH_OVER && g_sim.phase_t > 60 && g_sim.winner < 2) { const Vec3 p = g_v[g_sim.winner].pos; const float k = ease(60, 110, g_sim.phase_t); mx = mixf(mx, p.x, k * .85f); mz = mixf(mz, p.z, k * .85f); const float tl = act[g_sim.winner].b.f->j[0][1]; d = mixf(d, 3.6f * tl, k); h = mixf(h, 1.2f * tl, k); aim = k * .8f; yw += (g_sim.winner ? -1 : 1) * k * .85f; low = k * clampf((1.40f * tl - act[g_sim.winner].b.at[B_HEAD].y) * 1.8f, 0, 1); }
    const float n = wide > 0 ? .16f : .12f; float k = 1; for (int i = 0; i < steps; i++) k *= 1 - n; k = 1 - k; if (d > s_camd + .3f) k = fminf(1, k * (d == dt_ ? 2.6f : 1.9f)); if (s_camd == 0 || (shot != s_shot && shot > 0)) { k = 1; s_camyaw = yw; } s_shot = shot;
    s_camyaw += wrapa(yw - s_camyaw) * k; s_camd += (d - s_camd) * k; s_camh += (h - s_camh) * k; s_aim += (aim - s_aim) * k; s_camx += (mx - s_camx) * k; s_camz += (mz - s_camz) * k;
    const float D = s_camd * (1 - s_push), sh = s_shake * .008f; const float y = s_camyaw + rns() * sh * .5f; cam_set(v3(s_camx - sinf(y) * D, s_camh, s_camz - cosf(y) * D), y, 208, 0); cam.hz = mixf(118 - s_camh * 208 / D, mixf(66, 78, clampf(s_sup, 0, 1)) + (1.30f - s_camh) * 208 / D, s_aim) + rns() * s_shake * .5f; s_low += (low - s_low) * k; if (s_low > .002f) cam.hz -= s_low * 208 / D;      /* the feet stay near the lower edge */
}
