/* Moves are lists of key poses; between them everything runs on curves. */
#define NCH 34
typedef struct { uint8_t t, how; int8_t c[NCH]; } Key;      /* t: sixtieths from the start. how: 0 flows through, 1 stops there, 2 hits there; +4 left foot stands, +8 right foot stands */
typedef struct { const Key *k; uint8_t n, len, loop, tumble, lead; } Clip;      /* tumble: 1 hands and feet lie as the hips lie, 2 they go round with the hips; lead: how many steps the hips are ahead of the limbs */
static const float CHS[NCH] = { .01f, .01f, .01f, 4 * DEG, 3 * DEG, 3 * DEG, 2 * DEG, 2 * DEG, 2 * DEG, 2 * DEG, 2 * DEG, 2 * DEG, .01f, .01f, .01f, 3 * DEG, 3 * DEG, .01f, .01f, .01f, 3 * DEG, 3 * DEG, .015f, .015f, .015f, 3 * DEG, 3 * DEG, 3 * DEG, .015f, .015f, .015f, 3 * DEG, 3 * DEG, 3 * DEG };
/* the numbers of a clip at time t, from channel j0 up to j1 */
static HOT int clip_at(const Clip *c, float t, int j0, int j1, float *v) {
    const Key *k = c->k; int i = 0; const int n = c->n; if (c->loop) { t = fmodf(t, c->len); if (t < 0) t += c->len; } if (t < 0) t = 0; while (i < n - 1 && t >= k[i + 1].t) i++;
    const Key *a = k + i, *b = i + 1 < n ? k + i + 1 : a; const float span = b->t - a->t, u = span > 0 ? clampf((t - a->t) / span, 0, 1) : 0;
    const Key *z = i > 0 ? a - 1 : c->loop ? k + n - 2 : a, *y = i + 2 < n ? b + 1 : c->loop ? k + 1 : b; const float dz = z < a ? a->t - z->t : c->loop ? k[n - 1].t - k[n - 2].t : 1, dy = y > b ? y->t - b->t : c->loop ? k[1].t - k[0].t : 1;
    const int ha = a->how & 3, hb = b->how & 3; const float u2 = u * u, u3 = u2 * u, h1 = 2 * u3 - 3 * u2 + 1, h2 = u3 - 2 * u2 + u, h3 = 1 - h1, h4 = u3 - u2;
    for (int j = j0; j < j1; j++) {
        const float A = a->c[j], B = b->c[j], d = B - A; float ma, mb;
        if (ha) ma = 0; else { const float d0 = A - z->c[j]; ma = d0 * d <= 0 ? 0 : (d0 / dz + d / span) * .5f * span; }
        if (hb == 1) mb = 0; else if (hb == 2) mb = d * 1.6f; else { const float d1 = y->c[j] - B; mb = d1 * d <= 0 ? 0 : (d1 / dy + d / span) * .5f * span; }
        if (span <= 0) ma = mb = 0; v[j] = (A * h1 + ma * h2 + B * h3 + mb * h4) * CHS[j];
    }
    return ((a->how & b->how) >> 2) & 3;
}
/* where the head looks while the body turns: it stays on the opponent as long as the neck allows, then comes round faster than the shoulders and is there first */
static float spot(float y) {
    if (y < 0) return -spot(-y); while (y > 2 * PI) y -= 2 * PI; const float N = 72 * DEG; if (y < N) return -y; if (y < 160 * DEG) return -N; if (y < 225 * DEG) return -N + (y - 160 * DEG) / (65 * DEG) * 2 * N; return y < 2 * PI - N ? N : 2 * PI - y;
}
static Vec3 round_(Vec3 v, float a) { const float c = cosf(a), s = sinf(a); return v3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z); }
/* the pose of a clip at time t; stand: the height of the hip joint when standing up straight. Blows run up the body: the hips go first, the chest after them, then the limb.
 * turn: if given, how far the body has turned and tipped over in the air. Returns which feet stand (1 left, 2 right). */
static HOT int clip_pose_at(const Clip *c, float t, const Body *b, Pose *o, const float *turn) {
    const float stand = b->f->j[0][1];
    float v[NCH], q[9]; const int feet = clip_at(c, t, 0, NCH, v); const float yaw0 = v[3]; memcpy(q, v, sizeof q);
    if (c->lead) { const float L = c->lead * clampf(t / 5, 0, 1) * clampf((c->len - t) / 9, 0, 1); clip_at(c, t + L, 0, 6, v); clip_at(c, t + L * .35f, 3, 9, q); v[6] = q[6]; v[7] = q[7]; v[8] = q[8]; }
    for (int s = 0; s < 3; s++) { v[s] *= b->leg; v[12 + s] *= b->arm; v[17 + s] *= b->arm; v[22 + s] *= b->leg; v[28 + s] *= b->leg; }      /* a long body steps far */
    if (turn) { v[3] = q[3] = turn[0]; v[4] = q[4] = turn[1]; v[5] = q[5] = 0; }
    o->pel = v3(v[0], v[1] + stand, v[2]); const bool lies = c->tumble == 1; o->qp = lies ? q_mul(q_ypr(0, v[4], 0), q_ypr(v[3], 0, v[5])) : q_ypr(v[3], v[4], v[5]); o->qc = q_mul(lies ? q_mul(q_ypr(0, q[4], 0), q_ypr(q[3], 0, q[5])) : q_ypr(q[3], q[4], q[5]), q_ypr(v[6], v[7], v[8]));      /* in the air and on the ground: the fall outside, the twist about the long axis inside it */
    if (c->tumble == 2) { const float y = q[3] + v[6]; v[9] = y + spot(y); } o->qh = q_ypr(v[9], v[10], v[11]);
    for (int s = 0; s < 2; s++) { const float *h = v + 12 + s * 5, *f = v + 22 + s * 6; o->hand[s] = v3(h[0], h[1], h[2]); o->elbow[s] = h[3]; o->twist[s] = h[4]; o->foot[s] = v3(f[0], f[1], f[2]); o->fyaw[s] = f[3]; o->fpit[s] = f[4]; o->knee[s] = f[5]; }
    if (c->tumble == 2) for (int s = 0; s < 2; s++) { o->hand[s] = round_(o->hand[s], q[3]); o->foot[s] = round_(o->foot[s], yaw0); o->fyaw[s] += yaw0; }
    if (c->tumble == 1) {      /* written for an upright body; turned as one with the hips */
        Bone R; q_bone(o->qp, &R); o->qh = q_mul(o->qp, o->qh); for (int s = 0; s < 2; s++) { o->hand[s] = bdir(&R, o->hand[s]); Vec3 f = o->foot[s]; f.y -= stand; f = v3_add(o->pel, bdir(&R, f)); const float lo = .02f; if (f.y < lo) f.y = lo; o->foot[s] = f; }
    }
    return feet;
}
static int clip_pose(const Clip *c, float t, const Body *b, Pose *o) { return clip_pose_at(c, t, b, o, 0); }
static void pose_mix(Pose *a, const Pose *b, float t) {      /* a towards b */
    a->pel = v3_lerp(a->pel, b->pel, t); a->qp = q_mix(a->qp, b->qp, t); a->qc = q_mix(a->qc, b->qc, t); a->qh = q_mix(a->qh, b->qh, t);
    for (int s = 0; s < 2; s++) { a->hand[s] = v3_lerp(a->hand[s], b->hand[s], t); a->elbow[s] = mixf(a->elbow[s], b->elbow[s], t); a->twist[s] = mixf(a->twist[s], b->twist[s], t); a->foot[s] = v3_lerp(a->foot[s], b->foot[s], t); a->fyaw[s] += wrapa(b->fyaw[s] - a->fyaw[s]) * t; a->fpit[s] = mixf(a->fpit[s], b->fpit[s], t); a->knee[s] = mixf(a->knee[s], b->knee[s], t); }
}
