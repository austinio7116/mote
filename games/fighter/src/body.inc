/* From a pose to bones: hips, back and head turn; hands and feet are put in a place and the arms and legs follow. */
typedef struct {
    Vec3 pel; Quat qp, qc, qh;      /* hips: place over the ground; turn of hips, chest, head in the fighter's own frame (z = towards the opponent) */
    Vec3 hand[2]; float elbow[2], twist[2];      /* from the shoulder, in metres; how far the elbow stands out; turn of the fist */
    Vec3 foot[2]; float fyaw[2], fpit[2], knee[2];      /* ankle over the ground (0 = standing on it) */
} Pose;
typedef struct { Vec3 p[5], o[5]; } Chain;
typedef struct {
    const Fig *f; Bone m[NBONE];      /* bones: from the rest shape into the world */
    Vec3 at[NBONE];                    /* joints in the world */
    Chain ch[4]; bool hung; float size; float leg, arm, sole; Vec3 wind, tread[2][4]; bool raw, own; uint16_t sewn[4]; float back[4][4]; float fist[2], stand, neck;      /* length of legs and arms against the body for which all poses are written (Ilve, 1.78 m) */
} Body;

static Vec3 jv(const Fig *f, int b) { return v3(f->j[b][0], f->j[b][1], f->j[b][2]); }
/* where a body treads: heel and ball of each foot, root and tip of its toes, taken from its skin; sole: how far these lie under the zero of the body */
static void body_soles(Body *b) {
    const Fig *f = b->f; b->sole = b->stand = 0; for (int k = 0; k < 2; k++) { const int h = k ? B_HANDR : B_HANDL; const Vec3 r = jv(f, h); b->fist[k] = .06f; for (int n = 0; n < f->np; n++) if (f->p[n].a == h && f->p[n].w > 200) b->fist[k] = fmaxf(b->fist[k], .9f * v3_len(v3_sub(v3(f->p[n].p[0] * 1e-4f, f->p[n].p[1] * 1e-4f, f->p[n].p[2] * 1e-4f), r))); }
    for (int c = 0; c < f->nc; c++) { const Vec3 r = jv(f, B_X + f->c[c][1]); float m = 9; b->sewn[c] = 0; for (int n = 0; n < f->np; n++) { const FigPlace *p = &f->p[n]; if (p->a >= B_X || (p->b >= B_X && p->w < 255)) continue; const float d = v3_len2(v3_sub(v3(p->p[0] * 1e-4f, p->p[1] * 1e-4f, p->p[2] * 1e-4f), r)); if (d < m) { m = d; b->sewn[c] = n; } }
        const Vec3 pe = jv(f, B_PELVIS), ce = jv(f, B_CHEST); const int k_ = f->c[c][2] & 15; for (int i = 1; i <= k_ && i <= 4; i++) { const Vec3 q = i < k_ ? jv(f, B_X + f->c[c][1] + i) : v3(f->e[c][0], f->e[c][1], f->e[c][2]); b->back[c][i - 1] = .045f + mixf(pe.z, ce.z, clampf((q.y - pe.y) / (ce.y - pe.y), 0, 1)) - q.z; } }      /* the place of the clothes to which a hanging thing is sewn */
    for (int k = 0; k < 2; k++) for (int i = 0; i < 2; i++) {
        const int bn = (k ? B_FOOTR : B_FOOTL) + i; float low = 9; for (int n = 0; n < f->np; n++) if (f->p[n].a == bn && f->p[n].w > 127) low = fminf(low, f->p[n].p[1] * 1e-4f);
        Vec3 *q = &b->tread[k][i * 2]; q[0] = v3(0, 0, 9); q[1] = v3(0, 0, -9); if (low > 8) { q[0] = q[1] = jv(f, bn); continue; } if (-low > b->sole) b->sole = -low;
        for (int n = 0; n < f->np; n++) { const FigPlace *p = &f->p[n]; if (p->a != bn || p->w <= 127) continue; const Vec3 v = v3(p->p[0] * 1e-4f, p->p[1] * 1e-4f, p->p[2] * 1e-4f); if (v.y > low + .015f) continue; if (v.z < q[0].z) q[0] = v3(v.x, low, v.z); if (v.z > q[1].z) q[1] = v3(v.x, low, v.z); }
    }
}
/* puts bone b so that its joint lies at `at` and the axes that were A at rest are B now */
static void bone_put(Body *b, int i, const Bone *rest, const Bone *now, Vec3 at) {
    Bone *m = &b->m[i]; const Vec3 r[3] = { v3(rest->x.x, rest->y.x, rest->z.x), v3(rest->x.y, rest->y.y, rest->z.y), v3(rest->x.z, rest->y.z, rest->z.z) };
    m->x = bdir(now, r[0]); m->y = bdir(now, r[1]); m->z = bdir(now, r[2]); m->t = v3(0, 0, 0); m->t = v3_sub(at, bdir(m, jv(b->f, i))); b->at[i] = at;
}
static void bone_same(Body *b, int i, const Bone *turn, Vec3 at) { Bone *m = &b->m[i]; *m = *turn; m->t = v3(0, 0, 0); m->t = v3_sub(at, bdir(m, jv(b->f, i))); b->at[i] = at; }
static void frame_of(Bone *o, Vec3 d, Vec3 hinge) { o->x = d; o->y = hinge; o->z = v3_cross(d, hinge); o->t = v3(0, 0, 0); }
static Vec3 hinge_of(Vec3 d, Vec3 pole) { Vec3 h = v3_cross(d, pole); float l = v3_len2(h); if (l < 1e-6f) { h = v3_cross(d, v3(.1f, .2f, 1)); l = v3_len2(h); } return v3_scale(h, 1 / sqrtf(l)); }
static Vec3 spin(Vec3 v, Vec3 k, float a) { const float c = cosf(a), s = sinf(a); return v3_add(v3_add(v3_scale(v, c), v3_scale(v3_cross(k, v), s)), v3_scale(k, v3_dot(k, v) * (1 - c))); }

/* arm or leg: upper bone u, lower l, end e; from S to T, bending towards pole */
static void limb(Body *b, int u, Vec3 S, Vec3 T, Vec3 pole, float tw) {
    const Fig *f = b->f; const Vec3 ju = jv(f, u), jl = jv(f, u + 1), je = jv(f, u + 2);
    Vec3 du = v3_sub(jl, ju), dl = v3_sub(je, jl), dt = v3_sub(je, ju); const float a = v3_len(du) * b->size, c = v3_len(dl) * b->size, dd = v3_dot(dt, dt);
    Vec3 rp = v3_sub(du, v3_scale(dt, v3_dot(du, dt) / dd)); if (u >= B_THIGHL) rp = v3(0, 0, 1);      /* the way it bends at rest */
    const Vec3 rh = hinge_of(v3_norm(dt), rp); static Bone r0, r1, n0, n1; frame_of(&r0, v3_norm(du), rh); frame_of(&r1, v3_norm(dl), rh);
    /* the hinge must stand square on both bones */
    r0.y = hinge_of(r0.x, v3_cross(rh, r0.x)); r0.z = v3_cross(r0.x, r0.y); r1.y = hinge_of(r1.x, v3_cross(rh, r1.x)); r1.z = v3_cross(r1.x, r1.y);
    Vec3 to = v3_sub(T, S); float d = v3_len(to); const float most = (a + c) * .996f, least = fmaxf(fabsf(a - c) * 1.05f + .06f, b->raw ? 0 : (a + c) * (u >= B_THIGHL ? .20f : .24f));      /* no joint folds flat */ Vec3 dir = d > 1e-5f ? v3_scale(to, 1 / d) : v3(0, -1, 0); d = clampf(d, least, most);
    const Vec3 h = hinge_of(dir, pole), side = v3_cross(h, dir);      /* side: square to the line, towards the pole */
    const float ca = clampf((a * a + d * d - c * c) / (2 * a * d), -1, 1), sa = sqrtf(1 - ca * ca);
    const Vec3 K = v3_add(S, v3_add(v3_scale(dir, a * ca), v3_scale(side, a * sa))), E = v3_mad(S, dir, d);
    frame_of(&n0, v3_scale(v3_sub(K, S), 1 / a), h); frame_of(&n1, v3_scale(v3_sub(E, K), 1 / c), h);
    bone_put(b, u, &r0, &n0, S);
    if (tw != 0) { n1.y = spin(n1.y, n1.x, tw * .45f); n1.z = v3_cross(n1.x, n1.y); } bone_put(b, u + 1, &r1, &n1, K);
    if (tw != 0) { n1.y = spin(n1.y, n1.x, tw * .55f); n1.z = v3_cross(n1.x, n1.y); } bone_put(b, u + 2, &r1, &n1, E);
}
/* b no further from a than this angle */
static Quat q_near(Quat a, Quat b, float most) { const float d = fabsf(a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z), an = 2 * acosf(d < 1 ? d : 1); return an > most ? q_mix(a, b, most / an) : b; }
/* a point kept out of the round body from A to B */
static Vec3 keep_out(Vec3 T, Vec3 A, Vec3 B, float r) { const Vec3 ab = v3_sub(B, A); const Vec3 q = v3_sub(T, v3_mad(A, ab, clampf(v3_dot(v3_sub(T, A), ab) / (v3_len2(ab) + 1e-6f), 0, 1))); const float l = v3_len(q); return l < r && l > 1e-3f ? v3_mad(T, q, r / l - 1) : T; }
/* the foot F (and its toes) no further turned from the shin than an ankle goes */
static void ankle(Bone *F, Bone *T2, const Bone *S, float most) {
    const float tr = v3_dot(F->x, S->x) + v3_dot(F->y, S->y) + v3_dot(F->z, S->z), an = acosf(clampf((tr - 1) * .5f, -1, 1)); if (an <= most) return;
    Vec3 k = v3_add(v3_add(v3_cross(S->x, F->x), v3_cross(S->y, F->y)), v3_cross(S->z, F->z)); const float l = v3_len(k); k = l > .05f ? v3_scale(k, 1 / l) : S->x; const float a = most - an;
    Bone *B[2] = { F, T2 }; for (int i = 0; i < 2; i++) { B[i]->x = spin(B[i]->x, k, a); B[i]->y = spin(B[i]->y, k, a); B[i]->z = spin(B[i]->z, k, a); }
}
static void body_pose_(Body *b, const Pose *p, Vec3 pos, float yaw);
/* the pose, and once more a little higher if a part of the body would lie in the floor */
static void body_pose(Body *b, const Pose *p, Vec3 pos, float yaw) {
    if (b->raw) { body_pose_(b, p, pos, yaw); return; }
    static Pose q; q = *p; q.qc = q_near(q.qp, q.qc, 1.15f); q.qh = q_near(q.qc, q.qh, b->neck); body_pose_(b, &q, pos, yaw); if (pos.y < -.02f) return;
    for (int n = 0; n < 2; n++) {
        static const uint8_t J[8][2] = { { B_HEAD, 0 }, { B_CHEST, 11 }, { B_PELVIS, 11 }, { B_NECK, 7 }, { B_SHINL, 5 }, { B_SHINR, 5 }, { B_FOREL, 4 }, { B_FORER, 4 } }; float low = b->at[B_HEAD].y + b->m[B_HEAD].y.y * .09f - .10f;
        for (int i = 1; i < 8; i++) low = fminf(low, b->at[J[i][0]].y - J[i][1] * .01f); low = fminf(low, -b->stand);      /* who stands on the hands is carried by them */
        if (low > -.012f) break; q.pel.y -= low; body_pose_(b, &q, pos, yaw);
    }
}
static Bone W, R, C, H, S, N, Q, F, T2;      /* body_pose_ and its legs; not on the stack: a core of the console has 4 KB, the system 1.5 of them */
#define PT(v) bpt(&W, v)
#define NEXT(par, i) v3_add(at_, bdir(par, v3_scale(v3_sub(jv(f, i), jp_), s)))
static __attribute__((noinline)) void body_legs(Body *b, const Pose *p, Vec3 pos, float yaw, Vec3 at) {
    const Fig *f = b->f; const float s = b->size; const Quat qy = q_ypr(yaw, 0, 0); const Vec3 j0 = jv(f, 0); Vec3 at_, jp_;
    at_ = at; jp_ = j0;
    for (int k = 0; k < 2; k++) {
        const int t = k ? B_THIGHR : B_THIGHL; const float sd = k ? -1 : 1; const Vec3 S_ = NEXT(&R, t); const Vec3 jf = jv(f, t + 2), jt = jv(f, t + 3); const float y0 = atan2f(jt.x - jf.x, jt.z - jf.z);
        const float pt = p->fpit[k], fy = p->fyaw[k]; q_bone(q_mul(qy, q_ypr(fy - y0, 0, 0)), &T2);
        /* lean about the foot's own cross axis */
        { const Vec3 ax = bdir(&W, v3(cosf(fy), 0, -sinf(fy))); F.x = spin(T2.x, ax, pt); F.y = spin(T2.y, ax, pt); F.z = spin(T2.z, ax, pt); }
        Vec3 A = PT(v3(p->foot[k].x, p->foot[k].y + jf.y * s, p->foot[k].z)); const Vec3 ball = v3_scale(v3_sub(v3(jt.x, jf.y * .25f, jt.z), jf), s);
        if (pt > 0) A = v3_sub(v3_add(A, bdir(&T2, ball)), bdir(&F, ball));      /* heel up: it turns about the ball of the foot */
        const float flat = clampf(1 - p->foot[k].y / .10f, 0, 1); if (pt > 0 && flat > 0) { const Vec3 ax = bdir(&W, v3(cosf(fy), 0, -sinf(fy))); const float q = pt * (1 - flat); T2.x = spin(T2.x, ax, q); T2.y = spin(T2.y, ax, q); T2.z = spin(T2.z, ax, q); } else T2 = F;      /* the toes stay flat while the heel rises */
        { A.y += b->sole; const Vec3 *q = b->tread[k]; const Vec3 J = v3_add(A, bdir(&F, v3_scale(v3_sub(jt, jf), s))); float low = 0; for (int i = 0; i < 2; i++) { low = fminf(low, A.y + bdir(&F, v3_scale(v3_sub(q[i], jf), s)).y); low = fminf(low, J.y + bdir(&T2, v3_scale(v3_sub(q[2 + i], jt), s)).y); } A.y -= low; }      /* no part of the sole goes into the floor */
        Vec3 pole = bdir(&W, v3(sinf(fy) * .5f, .0f, cosf(fy) * .5f + .3f)); pole = v3_add(pole, v3_scale(R.z, .6f)); Vec3 dir = v3_norm(v3_sub(A, S_)); if (v3_dot(dir, v3_norm(pole)) > .7f) pole = v3_add(pole, v3_scale(R.y, .9f)); pole = spin(pole, dir, -sd * p->knee[k]); limb(b, t, S_, A, pole, 0);
        const Vec3 E = b->at[t + 2]; if (!b->raw) { const float fr = clampf(fmaxf((E.y - .16f) / .14f, (.36f - at.y) / .08f), 0, 1); if (fr > 0) ankle(&F, &T2, &b->m[t + 1], mixf(PI, 1.0f, fr)); } bone_same(b, t + 2, &F, E); const Vec3 tt = v3_add(E, bdir(&F, v3_scale(v3_sub(jt, jf), s))); bone_same(b, t + 3, &T2, tt);
    }
}
static void body_pose_(Body *b, const Pose *p, Vec3 pos, float yaw) {
    b->stand = 0; const Fig *f = b->f; const float s = b->size; const Quat qy = q_ypr(yaw, 0, 0); q_bone(qy, &W); W.t = pos;
    const Quat qp = q_mul(qy, p->qp), qc = q_mul(qy, p->qc), qh = q_mul(qy, p->qh); q_bone(qp, &R); q_bone(qc, &C); q_bone(qh, &H); q_bone(q_mix(qp, qc, .5f), &S);
    if (s != 1) { }
    Vec3 j0 = jv(f, 0), at = PT(p->pel); at.y += b->sole * clampf(p->pel.y / f->j[0][1] * 3 - 1, 0, 1); bone_same(b, B_PELVIS, &R, at);
    Vec3 at_ = at, jp_ = j0; Vec3 a1 = NEXT(&R, B_SPINE); bone_same(b, B_SPINE, &S, a1); at_ = a1; jp_ = jv(f, B_SPINE); Vec3 a2 = NEXT(&S, B_CHEST); bone_same(b, B_CHEST, &C, a2);
    at_ = a2; jp_ = jv(f, B_CHEST); Vec3 an = NEXT(&C, B_NECK); q_bone(q_mix(qc, qh, .45f), &N); bone_same(b, B_NECK, &N, an); at_ = an; jp_ = jv(f, B_NECK); bone_same(b, B_HEAD, &H, NEXT(&N, B_HEAD));
    at_ = a2; jp_ = jv(f, B_CHEST);
    for (int k = 0; k < 2; k++) {
        const int c = k ? B_CLAVR : B_CLAVL; const float sd = k ? -1 : 1; Vec3 cl = NEXT(&C, c); const Vec3 rest = bdir(&C, v3_scale(v3_sub(jv(f, c + 1), jv(f, c)), s)), sh = v3_add(cl, rest); Vec3 T = v3_add(sh, bdir(&W, p->hand[k])); if (!b->raw) { T = keep_out(T, v3_add(b->at[B_PELVIS], bdir(&R, v3(0, -.04f, 0))), an, .135f); T = keep_out(T, b->at[B_HEAD], v3_add(b->at[B_HEAD], bdir(&H, v3(0, .10f, 0))), .125f); const float fl = mixf(.045f, b->fist[k], clampf(v3_norm(v3_sub(sh, T)).y * 1.3f, 0, 1)); if (T.y < fl && pos.y > -.02f) { if (C.y.y < .2f) b->stand = fmaxf(b->stand, (fl - T.y) * clampf((b->at[B_PELVIS].y - .40f) * 4, 0, 1));      /* only with the hips up: who lies on the floor is not carried by his arms */ T.y = fl; } }      /* a hand goes neither into the body nor into the floor */
        /* the shoulder goes a little with the hand */
        Vec3 want = v3_norm(v3_sub(T, cl)), have = v3_norm(rest); Vec3 k_ = v3_cross(have, want); float l = v3_len(k_); Q = C; if (l > 1e-4f) { const float reach = clampf(v3_len(p->hand[k]) / .55f, 0, 1), an_ = atan2f(l, v3_dot(have, want)) * .30f * reach * reach; k_ = v3_scale(k_, 1 / l); Q.x = spin(C.x, k_, an_); Q.y = spin(C.y, k_, an_); Q.z = spin(C.z, k_, an_); }
        bone_same(b, c, &Q, cl); const Vec3 S_ = v3_add(cl, bdir(&Q, v3_scale(v3_sub(jv(f, c + 1), jv(f, c)), s)));
        Vec3 dir = v3_norm(v3_sub(T, S_)), pole = bdir(&C, v3(0, -.75f, -.65f)); pole = spin(pole, dir, -sd * p->elbow[k]); limb(b, c + 1, S_, T, pole, sd * p->twist[k]);
        if (!b->raw) { const Vec3 M = v3_lerp(b->at[c + 2], b->at[c + 3], .6f), O = keep_out(keep_out(M, v3_add(b->at[B_PELVIS], bdir(&R, v3(0, -.04f, 0))), an, .125f), b->at[B_HEAD], v3_add(b->at[B_HEAD], bdir(&H, v3(0, .10f, 0))), .115f); const Vec3 d = v3_sub(O, M); if (v3_len2(d) > 1e-5f) { T = v3_mad(T, d, 1.5f); if (T.y < .045f && pos.y > -.02f) T.y = .045f; pole = spin(bdir(&C, v3(0, -.75f, -.65f)), v3_norm(v3_sub(T, S_)), -sd * (p->elbow[k] + .35f)); limb(b, c + 1, S_, T, pole, sd * p->twist[k]); } }      /* nor the forearm through the body */
    }
    body_legs(b, p, pos, yaw, at);
#undef NEXT
#undef PT
}
/* hanging cloth and hair: beads on strings, a sixtieth of a second at a time */
/* a cape stays behind the back: p, at least w behind the line from the hips to the shoulders */
static Vec3 behind(const Body *b, const Bone *P, Vec3 p, float w) { const Vec3 a = v3_mad(b->at[B_PELVIS], P->y, -.15f), ae = v3_sub(v3_mad(b->at[B_CHEST], P->y, .16f), a); const float t = v3_dot(v3_sub(p, a), ae) / (v3_len2(ae) + 1e-6f); if (t <= 0) return p; const float z = v3_dot(v3_sub(p, v3_mad(a, ae, fminf(t, 1))), P->z); return z > -w ? v3_mad(p, P->z, -w - z) : p; }
static void body_hang(Body *b, bool move) {
    const Fig *f = b->f;
    for (int c = 0; c < f->nc; c++) {
        const int par = f->c[c][0], x = B_X + f->c[c][1], n = f->c[c][2] & 15, soft = f->c[c][2] >> 4; Chain *h = &b->ch[c]; const Bone *P = &b->m[par]; Vec3 rest[5];
        for (int i = 0; i <= n; i++) rest[i] = bpt(P, i < n ? jv(f, x + i) : v3(f->e[c][0], f->e[c][1], f->e[c][2]));
        if (!b->own && par != B_HEAD) { const FigPlace *s = &f->p[b->sewn[c]]; const Vec3 r = v3(s->p[0] * 1e-4f, s->p[1] * 1e-4f, s->p[2] * 1e-4f), d = v3_sub(v3_lerp(bpt(&b->m[s->b], r), bpt(&b->m[s->a], r), s->w / 255.f), bpt(P, r)); for (int i = 0; i <= n; i++) rest[i] = v3_add(rest[i], d); }      /* it goes with the cloth it is sewn to, not with the bone */
        if (!b->hung) for (int i = 0; i <= n; i++) h->p[i] = h->o[i] = rest[i];
        else if (!move && !b->own) {      /* while the picture stands still after a blow the body still jumps into its pose: the seam goes with it, the end stays behind, the more the further down, and swings after */
            const Vec3 d = v3_sub(rest[0], h->p[0]); for (int i = 0; i <= n; i++) {
                const Vec3 was = h->p[i]; h->p[i] = v3_mad(was, d, 1 - (float)i / n); if (i) { const Vec3 e = v3_sub(h->p[i], h->p[i - 1]); h->p[i] = v3_mad(h->p[i - 1], e, v3_len(v3_sub(rest[i], rest[i - 1])) / (v3_len(e) + 1e-6f)); if (par == B_CHEST) h->p[i] = behind(b, P, h->p[i], b->back[c][i - 1]); if (h->p[i].y < .02f) h->p[i].y = .02f; }
                h->o[i] = v3_add(h->o[i], v3_sub(h->p[i], was)); } }
        if (move || !b->hung) {
            h->p[0] = rest[0]; const float stiff = soft ? .056f / soft / soft : par == B_HEAD ? .035f : .07f;      /* soft cloth hangs, it does not stand out like a board */
            for (int i = 1; i <= n; i++) { Vec3 v = v3_scale(v3_sub(h->p[i], h->o[i]), .955f); const float vl = v3_len(v); if (vl > .12f) v = v3_scale(v, .12f / vl); h->o[i] = h->p[i]; Vec3 q = v3_add(h->p[i], v); q.y -= .0019f; q = v3_mad(q, b->wind, (float)i / n); h->p[i] = v3_lerp(q, rest[i], b->own ? stiff : stiff * (1.12f - .37f * i / n)); }      /* the further down the freer */
            for (int it = 0; it < 2; it++) for (int i = 1; i <= n; i++) {
                const float L = v3_len(v3_sub(rest[i], rest[i - 1])); Vec3 d = v3_sub(h->p[i], h->p[i - 1]); const float l = v3_len(d) + 1e-6f; h->p[i] = v3_mad(h->p[i - 1], d, L / l);
                if (par == B_HEAD) { Vec3 q = v3_sub(h->p[i], v3_lerp(b->at[B_CHEST], b->at[B_NECK], .45f)); const float r = v3_len(q); if (r < .17f) h->p[i] = v3_mad(h->p[i], q, .17f / (r + 1e-4f) - 1); }
                else for (int k = 0; k < 2; k++) { const Vec3 a = b->at[k ? B_THIGHR : B_THIGHL], e = b->at[k ? B_SHINR : B_SHINL], ae = v3_sub(e, a); const float t = clampf(v3_dot(v3_sub(h->p[i], a), ae) / v3_len2(ae), 0, 1.2f); Vec3 q = v3_sub(h->p[i], v3_mad(a, ae, t)); const float r = v3_len(q); if (r < .125f) h->p[i] = v3_mad(h->p[i], q, .125f / (r + 1e-4f) - 1); }
                if (!b->own) { if (par == B_CHEST) h->p[i] = behind(b, P, h->p[i], b->back[c][i - 1]); const float top = h->p[i - 1].y - L * (par == B_CHEST ? .35f : mixf(-.75f, .12f, clampf(P->y.y * 2 - .8f, 0, 1))); if (h->p[i].y > top) h->p[i].y = top; }      /* cloth and hair fly out, they do not stand up while he does */
                if (h->p[i].y < .02f) h->p[i].y = .02f;
            }
        }
        for (int i = 0; i < n; i++) {
            const Vec3 r0 = jv(f, x + i), r1 = i + 1 < n ? jv(f, x + i + 1) : v3(f->e[c][0], f->e[c][1], f->e[c][2]); Bone r, q; frame_of(&r, v3_norm(v3_sub(r1, r0)), v3(0, 0, 0)); r.y = hinge_of(r.x, v3(0, 0, 1)); r.z = v3_cross(r.x, r.y);
            frame_of(&q, v3_norm(v3_sub(h->p[i + 1], h->p[i])), v3(0, 0, 0)); q.y = hinge_of(q.x, P->z); q.z = v3_cross(q.x, q.y); bone_put(b, x + i, &r, &q, h->p[i]);
        }
    }
    b->hung = true;
}
