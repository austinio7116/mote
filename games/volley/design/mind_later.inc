/* The opponent. Its legs and arm are those of the player (guy_step); what it adds is a guess about where you will hit next.
 * The guess is learnt: two small softmax layers (direction, kind of stroke) over things it can SEE when it has hit the ball: which side you
 * must hit from, whether you have to run, where you went before, where it stands itself. One step of learning per stroke of yours. It never sees the buttons. */
enum { F_ONE, F_BL, F_BC, F_BR, F_RUNL, F_RUNR, F_SHORT, F_PL, F_PC, F_PR, F_ML, F_MC, F_MR, F_SD, F_SA, F_S2, NF };
typedef struct { uint32_t magic; float w[NF][3], k[NF][3]; uint16_t seen[NF], went[NF][3]; int32_t shots, won, lost; uint8_t level, sets, told, pad; } Mind;
#define MAGIC 0x564f4c33u
#ifndef EAGER
#define EAGER 1.0f         /* how much it likes to take the ball early */
#endif
#ifndef RATE
#define RATE .08f
#define FADE .995f
#define TRUST .60f         /* how far it trusts its guess in the end */
#define SLOW 60.0f         /* strokes until it trusts it half that far */
#endif
       /* what was learnt fades a little with every stroke in the same situation, so new habits count for more */
static Mind mind; static uint8_t s_f[NF]; static int s_have; static float s_pd[3] = { .333f, .333f, .334f }, s_pk[3] = { 1, 0, 0 }, s_wantx, s_sure, s_lean;
static int s_prev = 1, s_reads, s_fools, s_strokes, s_flag; static float s_flagT;
static int zone(float x) { return x < -1.35f ? 0 : x > 1.35f ? 2 : 1; }
static void soft(const float w[NF][3], const uint8_t *f, float *p) { float s[3] = { 0, 0, 0 }, t = 0, m; for (int i = 0; i < NF; i++) if (f[i]) for (int j = 0; j < 3; j++) s[j] += w[i][j]; m = fmaxf(s[0], fmaxf(s[1], s[2])); for (int j = 0; j < 3; j++) t += p[j] = expf(s[j] - m); for (int j = 0; j < 3; j++) p[j] /= t; }
static void learn(float w[NF][3], const uint8_t *f, int was) { float p[3]; soft(w, f, p); int n = 0; for (int i = 0; i < NF; i++) n += f[i]; float r = RATE * 3 / (n ? n : 1); for (int i = 0; i < NF; i++) if (f[i]) for (int j = 0; j < 3; j++) w[i][j] = w[i][j] * FADE + r * ((j == was) - p[j]); }
/* What it sees at the moment you will have to answer: taken once, when its own ball leaves (or before you serve). */
static void look(int serving) {
    memset(s_f, 0, sizeof s_f); s_f[F_ONE] = 1; s_f[F_PL + s_prev] = 1;
    if (serving) { s_f[s_boxx < 0 ? F_SD : F_SA] = 1; if (s_second) s_f[F_S2] = 1; s_f[F_PL + s_prev] = 0; }
    else {
        Meet m = meet(&b, 0, g_[0].z); float need = m.t > 98 ? 0 : (m.x - g_[0].x) / (RUN * (m.t > .3f ? m.t : .3f)); s_f[F_BL + zone(m.x)] = 1; if (need < -.42f) s_f[F_RUNL] = 1; if (need > .42f) s_f[F_RUNR] = 1; if (m.z > -7) s_f[F_SHORT] = 1; s_f[F_ML + zone(g_[1].x)] = 1;
    }
    s_have = 1; soft(mind.w, s_f, s_pd); soft(mind.k, s_f, s_pk); float tr = TRUST * mind.shots / (mind.shots + SLOW); for (int i = 0; i < 3; i++) s_pd[i] = s_pd[i] * tr + (1 - tr) / 3;
    /* Where to wait: the place from which it reaches most of what it expects. Knowing nothing, that is the middle. */
    static const float AT[3] = { -4.0f, 0, 4.0f }; float best = 1e9f, bx = 0, home = serving ? s_boxx * 2.9f : 0; for (int i = -12; i <= 12; i++) { float x = home + i * .25f, c = .012f * fabsf(i * .25f); for (int j = 0; j < 3; j++) { float at = serving ? s_boxx * 2.9f + (j - 1) * 2.0f : AT[j], d = fabsf(x - at) - (serving ? .4f : 1.3f); if (d > 0) c += s_pd[j] * d * d; } if (c < best) { best = c; bx = x; } }
    if (s_dumb) bx = home; s_wantx = bx; s_lean = bx - home; s_sure = fmaxf(s_pd[0], fmaxf(s_pd[1], s_pd[2]));
}
static void saw(float x, float z, int shot) {                                     /* you have hit: compare with what it expected, and learn */
    if (!s_have) return; s_have = 0; int serve = b.serve, d = serve ? (fabsf(x - s_boxx * 2.35f) < .75f ? 1 : x < s_boxx * 2.35f ? 0 : 2) : zone(x), k = shot == LOB ? 2 : z < 5 && !serve ? 1 : 0;
    int g = s_pd[0] > s_pd[1] ? 0 : 1; if (s_pd[2] > s_pd[g]) g = 2; if (!s_dumb && fabsf(s_lean) > .6f) { s_strokes++; int right = (s_lean < 0 && d == 0) || (s_lean > 0 && d == 2), wrong = (s_lean < 0 && d == 2) || (s_lean > 0 && d == 0); if (right) { s_reads++; LOGF("READ\n"); s_flag = 1; s_flagT = .7f; } if (wrong) { s_fools++; LOGF("FOOL\n"); s_flag = 2; s_flagT = .7f; } }
    LOGF("SAW %d %d g%d p%.2f |", d, k, g, s_pd[d]); for (int i = 0; i < NF; i++) LOGF("%d", s_f[i]); LOGF("\n");
    if (!s_dumb) { learn(mind.w, s_f, d); if (!serve) learn(mind.k, s_f, k); }
    for (int i = 0; i < NF; i++) if (s_f[i]) { if (mind.seen[i] > 60) { mind.seen[i] /= 2; for (int j = 0; j < 3; j++) mind.went[i][j] /= 2; } mind.seen[i]++; mind.went[i][d]++; }
    mind.shots++; if (!serve) s_prev = d;
}
/* What it says between games. The clearest habit it holds AND has really seen. */
static const char *const WHEN[NF] = { 0, "from your left side", 0, "from your right side", "when you run left", "when you run right", "on short balls", "after a ball left", 0, "after a ball right", 0, 0, 0, "when you serve from the right", "when you serve from the left", "on second serves" };
static const char *const WHERE[3] = { "LEFT", "the MIDDLE", "RIGHT" };
static int tell(char *o) {
    int bi = -1, bd = 0; float bs = .16f; for (int i = 0; i < NF; i++) if ((WHEN[i] || i == 0) && mind.seen[i] >= 5) { uint8_t f[NF] = { 0 }; float p[3]; f[F_ONE] = 1; f[i] = 1; soft(mind.w, f, p); for (int d = 0; d < 3; d++) { float real = (float)mind.went[i][d] / mind.seen[i], s = (p[d] < real ? p[d] : real) - .38f - (i == mind.told ? .12f : 0) + (i ? .04f : 0); if (s > bs) { bs = s; bi = i; bd = d; } } }
    if (bi < 0) { strcpy(o, mind.shots < 12 ? "It is still watching you." : "It cannot read you."); return 0; }
    mind.told = bi; strcpy(o, "It expects "); strcat(o, WHERE[bd]); if (bi) { strcat(o, " "); strcat(o, WHEN[bi]); } strcat(o, "."); return 1;
}
/* hands: how well it plays. The guess is the same at every level. */
typedef struct { float react, miss, push, pace, soft; } Hands;
static const Hands HANDS[4] = { { .42f, .150f, .30f, .80f, 1.35f }, { .33f, .110f, .48f, .92f, 1.16f }, { .26f, .080f, .65f, 1, 1.05f }, { .23f, .062f, .75f, 1, 1.02f } };
static float s_react, s_lead, s_plan, s_tx, s_tz; static int s_shot, s_chosen, s_letgo; static float s_ax, s_az;
static void foe_think(void) {
    const Hands *h = &HANDS[mind.level]; s_soft = h->soft; Guy *p = &g_[1]; Pad *d = &pad[1]; d->press = 0; d->hold = 0; float tx = s_wantx, tz = 12.0f;
    if (s_pk[1] > .4f) tz = 10.6f;
    if (b.live && b.by == 0 && s_state == PLAY && !b.netted) {
        if (s_react > 0) s_react -= STEP;
        else {
            if ((s_plan -= STEP) <= 0) {                                           /* look again ten times a second: where can it be met? */
                s_plan = .1f; float x, z; s_letgo = 0; if (!b.bounces) { land(&b, &x, &z); if (!inside(&b, x, z)) { float o = fmaxf(fabsf(x) - HW, fabsf(z) - (b.serve ? SBOX : HL)); if (o > .35f) s_letgo = 1; } }
                Ball q = b; float t = 0, bs = -99; const float dt = 1.0f / 30; for (int i = 0; i < 90 && q.bounces < 2; i++) {
                    fly(&q, dt); t += dt; if (q.y < 0) bounce(&q); if (q.z < 1.2f || q.y > 2.3f || (!q.bounces && (q.serve || q.z > 6.5f || p->z > 7))) continue; if (q.bounces > 1 || q.z > 14.5f) break;
                    float side = q.x > p->x ? 1 : -1, ex = q.x - side * .85f, ez = q.z + FRONT, w = sqrtf((ex - p->x) * (ex - p->x) + (ez - p->z) * (ez - p->z)), slack = t - w / (RUN * h->pace) - .06f, s = fminf(slack, .12f) * 8 - fabsf(q.y - 1.0f) * .5f - fabsf(ez - 11.6f) * .03f - t * EAGER; if (s > bs) { bs = s; s_tx = ex; s_tz = ez; }
                }
                if (bs < -98) { s_tx = p->x; s_tz = p->z; }
            }
            tx = s_tx; tz = s_tz; Meet m = meet(&b, 1, p->z); if (s_letgo) { tx = p->x; tz = p->z; }
            else if (m.t < .5f && !s_chosen) {                                       /* choose the stroke; it may look at where you stand, as you may look at it */
                s_chosen = 1; float r = mote_frand(), open = g_[0].x > .4f ? -1 : g_[0].x < -.4f ? 1 : (mote_rand() & 1) ? 1 : -1; int hurried = fabsf(m.x - p->x) > 1.5f; s_lead = .07f + gauss() * h->miss;
                s_ax = r < h->push ? open : r < h->push + .15f ? -open : 0; s_az = mote_frand() < h->push ? 1 : 0; r = mote_frand(); s_shot = r < .60f ? SPIN : r < .60f + .25f * h->push ? FLAT : SLICE; if (hurried) { s_shot = mote_frand() < .25f ? LOB : r < .5f ? SLICE : SPIN; if (mote_frand() < .5f) s_ax = 0; }
                if (m.y > 1.8f) s_shot = FLAT; if (g_[0].z > -7 && mote_frand() < .55f) s_shot = LOB; if (g_[0].z < -11 && !hurried && mote_frand() < .10f * h->push * 1.5f) { s_shot = SLICE; s_az = -1; }
            }
            if (s_chosen == 1 && m.t <= s_lead && m.t < 98) { d->press = s_shot; s_chosen = 2; } if (s_chosen == 1 && p->past > 0 && -p->past <= s_lead) { d->press = s_shot; s_chosen = 2; }
            d->ax = s_ax; d->az = s_az; if (s_chosen == 2) d->hold = 0;
        }
    }
    float dx = tx - p->x, dz = -(tz - p->z), n = sqrtf(dx * dx + dz * dz); if (n < .08f) { d->mx = d->mz = 0; } else { float v = cl(n * 3.5f, 0, 1) * (b.live && b.by == 0 ? h->pace : .85f); d->mx = dx / n * v; d->mz = dz / n * v; }
}
