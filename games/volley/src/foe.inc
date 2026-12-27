/* The opponent: it runs and hits by exactly the rules of the player, and never sees the buttons. How good it is comes from its skill, how it plays from its style.
 * The bosses of the roguelike also learn: mind.inc. */
#ifndef EAGER
#define EAGER 1.0f         /* how much it likes to take the ball early */
#endif
typedef struct { float react, miss, push, pace, soft; } Hands;      /* seconds to see the ball, spread of its timing, how often it goes for the open side, its legs, how slowly it hits */
static const Hands HANDS[6] = { { .50f, .190f, .16f, .70f, 1.52f }, { .41f, .145f, .32f, .81f, 1.33f }, { .33f, .112f, .48f, .91f, 1.17f }, { .26f, .084f, .63f, .98f, 1.06f }, { .22f, .060f, .78f, 1.02f, 1 }, { .19f, .045f, .88f, 1.06f, .95f } };
static Hands s_h; static int s_foestyle, s_coach, s_net, s_quirk; static float s_react, s_lead, s_plan, s_tx, s_tz, s_wantx, s_deep; static int s_shot, s_chosen, s_letgo; static float s_ax, s_az;
static void foe_is(float skill, int style) { const float k = cl(skill, 0, .999f) * 5; const int i = (int)k; const float t = k - i, *a = (const float *)&HANDS[i], *c = (const float *)&HANDS[i + 1]; float *o = (float *)&s_h; for (int j = 0; j < 5; j++) o[j] = a[j] + (c[j] - a[j]) * t; s_foestyle = style; s_soft = s_h.soft; }
#ifndef TLEAN
#define TLEAN 1.3f        /* how far both twins move over to where they expect you to hit */
#endif
static int s_fooled, s_twins; static struct { float x, z, home, vx, stride; } s_twin; static int foe_magic(void); static int mind_plan(float y, int hurried, int *shot, float *ax, float *az);
static void foe_think(void) {
    const Hands *h = &s_h; Guy *p = &g_[1]; Pad *d = &pad[1]; d->press = 0; d->hold = 0; float tx = s_wantx, tz = s_net ? 4.2f : 12.0f + s_deep; if (s_rogue == 2 && !(b.live && b.by == 0)) tx = 0; if (s_net && b.live && b.by == 1) tx = cl(b.x * .25f, -1.4f, 1.4f);
    if (s_twins && !(b.live && b.by == 0)) tx = -s_twin.home + s_wantx * TLEAN;
    if (b.live && b.by == 0 && s_state == PLAY && !b.netted && s_rogue != 2) {
        if (s_react > 0) s_react -= STEP;
        else {
            if ((s_plan -= STEP) <= 0) {                                           /* look again ten times a second: where can it be met? */
                s_plan = .1f; float x, z; s_letgo = 0; if (!b.bounces) { land(&b, &x, &z); if (!inside(&b, x, z)) { float o = fmaxf(fabsf(x) - HW, fabsf(z) - (b.serve ? SBOX : HL)); if (o > .35f) s_letgo = 1; } }
                Ball q = b; if (s_rogue && !b.bounces) { q.kick = 0; if (b.magic == I_BANANA + 1) q.ax = 0; if (s_fooled) q.vx = -q.vx; } float t = 0, bs = -99; const float dt = 1.0f / 30, early = s_net ? 2.5f : 1; for (int i = 0; i < 90 && q.bounces < 2; i++) {
                    fly(&q, dt); t += dt; if (q.y < 0) bounce(&q); if (q.z < 1.2f || q.y > 2.3f || (!q.bounces && (q.serve || (!s_net && q.z > 6.5f) || (!s_net && p->z > 7)))) continue; if (q.bounces > 1 || q.z > 14.5f) break;
                    float side = q.x > p->x ? 1 : -1, ex = q.x - side * ASIDE, ez = q.z + FRONT, w = sqrtf((ex - p->x) * (ex - p->x) + (ez - p->z) * (ez - p->z)), slack = t - w / (RUN * h->pace * p->gift.run) - .06f, s = fminf(slack, .12f) * 8 - fabsf(q.y - 1.0f) * .5f - (s_net ? 0 : fabsf(ez - 11.6f) * .03f) - t * EAGER * early; if (s > bs) { bs = s; s_tx = ex; s_tz = ez; }
                }
                if (bs < -98) { s_tx = p->x; s_tz = p->z; }
            }
            tx = s_tx; tz = s_tz; Meet m = meet(&b, 1, p->z); if (s_letgo) { tx = p->x; tz = p->z; }
            else if (m.t < .5f && !s_chosen) {                                       /* choose the stroke; it may look at where you stand, as you may look at it */
                s_chosen = 1; const int mg = s_rogue ? foe_magic() : 0; float r = mote_frand(), open = g_[0].x > .4f ? -1 : g_[0].x < -.4f ? 1 : (mote_rand() & 1) ? 1 : -1; int hurried = fabsf(m.x - p->x) > 1.9f; s_lead = .07f + gauss() * h->miss; const float push = s_coach ? 0 : h->push;
                const float flat = s_foestyle == HITTER ? .55f : s_foestyle == SERVER ? .4f : .25f, sl = s_foestyle == NETTER ? .3f : .13f;
                s_ax = r < push ? open : r < push + .15f && !s_coach ? -open : 0; s_az = mote_frand() < push ? 1 : 0; r = mote_frand(); s_shot = r < flat * push * 1.6f ? FLAT : r > 1 - sl && !s_coach ? SLICE : SPIN; if (hurried) { s_shot = mote_frand() < (s_foestyle == RUNNER ? .4f : .25f) ? LOB : r < .5f ? SLICE : SPIN; if (mote_frand() < .5f) s_ax = 0; }
                if (s_shot == FLAT && m.y < .5f) s_shot = SPIN; if (m.y > 1.6f) s_shot = FLAT; if (g_[0].z > -7 && mote_frand() < .4f) s_shot = LOB; if (g_[0].z < -11 && !hurried && !s_coach && mote_frand() < (s_foestyle == NETTER ? .2f : .1f) * h->push * 1.5f) { s_shot = SLICE; s_az = -1; }
                if (s_net && p->z < 7.5f) { s_shot = m.y > 1.6f ? FLAT : SLICE; s_az = 0; if (s_ax == 0) s_ax = open; }
                if (!s_net && !s_coach && !hurried && s_shot != LOB && s_az > 0 && p->z < 11.8f && mote_frand() < (s_foestyle == NETTER ? .75f : s_foestyle == SERVER ? .3f : .08f)) s_net = 1;      /* a deep one, and in behind it */
                { int k_; float a_, z_; if (!(s_net && p->z < 7.5f) && mind_plan(m.y, hurried, &k_, &a_, &z_)) { s_shot = k_; s_ax = a_; s_az = z_; } }
                if (s_quirk && !(s_net && p->z < 7.5f)) { const float u = mote_frand(), side = p->x > 0 ? 1 : -1; switch (s_quirk) {      /* habits. (Its left is your left: aim is seen from the near side for both) */
                    case Q_LOB: if (u < .26f && m.y < 1.7f) s_shot = LOB; break; case Q_DROP: if (u < .24f && !hurried && g_[0].z < -9.5f) { s_shot = SLICE; s_az = -1; } break; case Q_LINE: if (u < .55f) s_ax = side * .85f; break; case Q_CROSS: if (u < .55f) s_ax = -side * .85f; break;
                    case Q_SLICE: if (u < .5f && m.y < 1.6f && s_shot != LOB) s_shot = SLICE; break; case Q_NET: if (!s_net && !hurried && s_shot != LOB && u < .5f && p->z < 12.6f) { s_net = 1; s_az = 1; } break; case Q_FLAT: if (u < .6f && m.y > .5f && s_shot != LOB) s_shot = FLAT; break; } }
                if (mg && s_shot != LOB) { s_shot = ITEM[mg - 1].kind + 1; s_net = 0; if (s_az < 0) s_az = 0; }
            }
            if (s_chosen == 1 && m.t <= s_lead && m.t < 98) { d->press = s_shot; s_chosen = 2; } if (s_chosen == 1 && p->past > 0 && -p->past <= s_lead) { d->press = s_shot; s_chosen = 2; }
            d->ax = s_ax; d->az = s_az; if (s_chosen == 2) d->hold = 0;
        }
    }
    float dx = tx - p->x, dz = -(tz - p->z), n = sqrtf(dx * dx + dz * dz); if (n < .08f) { d->mx = d->mz = 0; } else { float v = cl(n * 3.5f, 0, 1) * (b.live && b.by == 0 ? h->pace : .85f); d->mx = dx / n * v; d->mz = dz / n * v; }
}
