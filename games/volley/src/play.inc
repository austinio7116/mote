/* The tennis: court, ball, two players and the strokes. Everything is in metres and seconds and moves in fixed steps of STEP.
 * The near player (0) stands at negative z and hits towards positive z; the far one (1) the other way round. Both go through exactly the same code. */
#define STEP (1.0f / 120)
#define HW 4.6f            /* half the width of the court, singles */
#define HL 11.0f           /* half the length */
#define SBOX 6.2f          /* service line */
#define NET 0.95f
#ifndef RUN
#define RUN 4.2f           /* running speed, the same for both */
#endif
#ifndef PACE
#ifndef PACE
#define PACE .72f          /* all flight times times this */
#endif
#ifndef HEAT
#define HEAT .03f         /* each stroke of a rally makes the ball this much faster */
#endif
#ifndef HOT
#define HOT .5f            /* and at most this much */
#endif
#ifndef HURRY
#define HURRY .6f          /* what hitting on the run costs */
#endif
#ifndef WIDE
#define WIDE .6f           /* aiming aside means this far inside the line */
#endif
#ifndef PURE
#define PURE .86f          /* a perfect hit is this much quicker */
#endif
#ifndef QUICK
#define QUICK .60f         /* nothing crosses the court quicker, or nobody could answer */
#endif
#ifndef SAG
#define SAG 4.0f           /* metres a hopeless stroke lands shorter */
#endif
#ifndef WILD
#define WILD 1.05f         /* metres of scatter of a hopeless stroke */
#endif
#endif
#define ACC 42.0f          /* how fast they get there: 0.13 s */
#ifndef PLANT
#define PLANT .62f         /* a stroke asked for: from this long before the ball arrives the feet stand and the pad aims */
#endif
#ifndef FASTBALL
#define FASTBALL .012f    /* how much harder each metre a second makes it, above 14 */
#endif
#ifndef NETTED
#define NETTED 5.0f
#endif
#define AIM0 .8f           /* the target slides over the court while the pad is held: slowly at first, 1 is from the middle to the edge in a second */
#define AIM1 2.4f          /* ... up to this */
#define AIMUP .40f         /* ... after this long */
#define SOON 1.15f         /* a player who already stands well may plant his feet, and so aim, from this long before the ball arrives */
#define REACH 2.05f        /* racket's reach to the side */
#define ASIDE 1.25f        /* where the ball is best met */
#define FRONT 0.5f         /* the ball is met this far in front */
#define TOP_Y 2.75f        /* highest ball that can be hit */
#define TIRED .02f         /* after 20 strokes arms get tired: each one more is this much wilder, for both */
#define DYING .42f         /* a falling ball this low, after its bounce, is the last chance */
#define GRAV 9.8f
#ifndef FIRSTR
#define FIRSTR .34f        /* how wild a flat serve is */
#endif
#ifndef RETURN
#define RETURN .0235f
#endif
#ifndef PIPS
#define PIPS 0              /* no lights in real tennis */
#endif
#define LIGHT 3
enum { NONE, FLAT, SPIN, SLICE, LOB, NSHOT };
/* time of flight over 20 m, gravity in the air (spin pulls down, slice floats), speed kept upwards and forwards at the bounce, room over the net */
typedef struct { float t, g, up, on, room; } Shot;
static const Shot SHOT[NSHOT] = { { 0 }, { 1.02f, 9.8f, .74f, .74f, .22f }, { 1.14f, 13.0f, .84f, .74f, .45f }, { 1.38f, 7.4f, .50f, .72f, .35f }, { 2.05f, 9.8f, .62f, .62f, 1.6f } };
typedef struct { float x, y, z, vx, vy, vz, g, ax, up, on; int by, bounces, shot, serve, live, netted, magic, bang; float kick; } Ball;      /* magic: a card of the roguelike + 1; bang: it has done its trick; kick: it will jump aside at the bounce */
typedef struct { float mx, mz; int press, hold; float ax, az; } Pad;      /* what a player wants: run, stroke pressed just now, button still down, aim. Forward is +z for both. */
typedef struct { float run, power, control, serve, aim, reach; } Gift;      /* 1 is ordinary; reach: metres more */
enum { HARD, CLAY, GRASS, INDOOR, NSURF };
static const struct { const char *name; float up, on, slow; } SURF[NSURF] = { { "HARD", 1, 1, 1 }, { "CLAY", 1.12f, .88f, 1.05f }, { "GRASS", .84f, 1.09f, .97f }, { "INDOOR", .95f, 1.05f, .97f } }; static int s_surf;
enum { K_FORE, K_BACK, K_SLICE, K_REACHR, K_REACHL, K_OVER, K_LOBF, K_LOBB, K_VOLF, K_VOLB };
enum { SAY_NONE, SAY_LATE, SAY_EARLY, SAY_STRETCH, SAY_CLOSE, SAY_RUN, SAY_GOOD, SAY_PURE };
typedef struct { Gift gift; int left; float vis; float x, z, vx, vz; int arm; float armT, past, swing, stiff, blink, bx; int side, pose, pips, lastq, bent, hitshot, set, say; float stun, bend, stride, contact, slip, slipv, rel, tax, taz, setT, padT; } Guy;      /* set: feet planted, the pad aims; tax, taz: where it aims now; rel: since the button was let go */
static Ball b; static Guy g_[2]; static Pad pad[2];
/* the roguelike (rogue.inc); in every other match s_rogue is 0 and none of it does anything */
static int s_rogue, s_cond, s_snap[2], s_eff[3], s_heavy, s_parrot, s_snow, s_lastshot; static float s_sweet = 1; static struct { float x, z, r; int on; } s_wet; static int rg(int item); static int magic_for(int w, int shot, int serve); static int saved_out(void); static int kid_has_it(void); static void rogue_hit(int w, float q);
static int s_rally; static float s_heat, s_soft = 1, s_wind; static int R_have(int item);
static const float FWD[2] = { 1, -1 };
static float gauss(void) { return (mote_frand() + mote_frand() + mote_frand() + mote_frand() - 2) * 1.732f; }
static float cl(float v, float a, float z) { return v < a ? a : v > z ? z : v; }
enum { EV_HIT, EV_BOUNCE, EV_NET, EV_WHIFF, EV_BLINK, EV_BEND };
static void on_event(int ev, int who);
static void point_over(int winner, int why);
enum { WHY_WIN, WHY_OUT, WHY_NET, WHY_FAULT, WHY_ACE };

static void fly(Ball *q, float dt) { q->x += q->vx * dt + .5f * q->ax * dt * dt; q->z += q->vz * dt; q->y += q->vy * dt - .5f * q->g * dt * dt; q->vx += q->ax * dt; q->vy -= q->g * dt; }
static void bounce(Ball *q) { q->y = -q->y * q->up; if (q->y < 0) q->y = 0; q->vy = -q->vy * q->up; { const float top = q->magic == I_ROO + 1 ? 10.5f : s_cond == C_MOON ? 4.9f : s_cond == C_RUBBER ? 7.6f : 6.0f; if (q->vy > top) q->vy = top; }      /* never over his head: 1.8 m at most */
    q->vx *= q->on; q->vz *= q->on; q->ax *= s_cond == C_WIND ? .8f : .3f; q->g = s_cond == C_MOON ? GRAV * .62f : GRAV; if (q->kick) { q->vx += q->kick; q->kick = 0; } q->bounces++; if (q->bounces > 1) { q->up = .6f; q->on = .7f; } }
/* where and when it comes down next */
static float land(const Ball *q, float *x, float *z) { float t = (q->vy + sqrtf(q->vy * q->vy + 2 * q->g * (q->y > 0 ? q->y : 0))) / q->g; *x = q->x + q->vx * t + .5f * q->ax * t * t; *z = q->z + q->vz * t; return t; }
static int inside(const Ball *q, float x, float z) {
    float side = FWD[q->by]; if (z * side < 0) return 0;
    if (q->serve) { float box = s_boxx; return fabsf(z) <= SBOX + .08f && x * box >= -.08f && fabsf(x) <= HW + .08f; }
    return fabsf(x) <= HW + .08f && fabsf(z) <= HL + .08f;
}
/* When does the ball reach the plane in front of player w standing at depth z? Returns seconds (99 = never) and the place. `last` = it dies in front of him: that is the last chance. */
typedef struct { float t, x, y, z; int last, air; float v; } Meet;      /* air: met before it bounces */
static Meet meet(const Ball *q0, int w, float z) {
    Ball q = *q0; const float f = FWD[w], pl = z + f * FRONT, dt = 1.0f / 40; Meet m = { 99, 0, 0, 0, 0, 0, 0 };
    for (int i = 0; i < 130; i++) {
        float d = (q.z - pl) * f; if (d <= 0 && !(q.serve && !q.bounces)) { m.t = i * dt; m.x = q.x; m.y = q.y; m.z = q.z; m.v = fabsf(q.vz); m.air = !q.bounces; return m; }
        if (q.bounces && q.vy < 0 && q.y + q.vy * dt < DYING) { m.t = i * dt; m.x = q.x; m.y = q.y; m.z = q.z; m.v = fabsf(q.vz); m.last = 1; return m; }
        fly(&q, dt); if (q.y < 0) bounce(&q);
    }
    return m;
}
/* Where a stroke is meant to come down: ax -1..1 across, az -1 (short) .. 1 (deep). Metres, z counted from the net. The drawing asks the same question to show the target. */
static int aim_at(int w, int shot, float ax, float az, int serve, float y, float *tx, float *tz) {
    if (serve) { *tx = s_boxx * 2.35f + ax * 1.7f; *tz = shot == FLAT ? 5.6f : 5.1f; return 0; }
    *tx = ax * (HW - WIDE) + (1 - fabsf(ax)) * g_[w].x * .3f; *tz = az > 0 ? 8.5f + az * 1.2f : 8.5f + az * 2.1f; if (shot == LOB) *tz = 9.7f + az * .5f; if (shot == FLAT && y > 1.75f && az <= 0) *tz = 7.4f; if (shot == SLICE && az < -.3f) { *tz = 2.9f; return 1; } return 0; }
/* How well a stroke suits the ball where it is met: a = metres to the side, y = its height, line = going straight down the line rather than across. 1 is a natural stroke. */
static float fit(int shot, float a, float y, int line) {
    float q = 1; const int soft = shot == SLICE || shot == LOB;
    if (a > 1.55f) q *= 1 - (soft ? .16f : .42f) * (a - 1.55f) / (REACH - 1.55f);      /* stretched: only a slice or a lob is easy */
    if (a < .65f) q *= 1 - (soft ? .22f : .38f) * (.65f - a) / .65f;                     /* too close to the body to swing */
    if (y < .5f) q *= shot == FLAT ? .70f : shot == SPIN ? .90f : 1;                    /* low: it must be lifted */
    if (y > 1.45f) q *= shot == FLAT ? 1 : 1 - cl((y - 1.45f) / .6f, 0, 1) * (shot == SPIN ? .14f : .24f);      /* high: hit it flat */
    if (line && (a > 1.6f || y < .5f) && shot != LOB) q *= .94f; return q; }
/* All that makes a stroke hard but the timing: how it lies, how fast it comes, running. 1 is easy. The size of the target on the court comes from this. */
static float ease(int w, int shot, float a, float y, int line, float v, float rush, int serve) {
    float q = fit(shot, a, y, line); if (rush > 1.5f) q *= 1 - HURRY * (rush - 1.5f) / (RUN - 1.5f); if (serve) q *= cl(1.24f - v * RETURN, .55f, 1); else q *= 1 - cl((v - 14) * FASTBALL, 0, .16f); (void)w; return q; }
static float wild(int w, int shot, float q, int serve) { return cl(fmaxf((1 - q) / g_[w].gift.control, serve ? shot == FLAT ? FIRSTR : .06f : shot == FLAT ? .16f : .04f) + (s_rally > 20 ? (s_rally - 20) * TIRED : 0), 0, 1); }      /* hitting flat is never quite safe */
/* the target: the ball comes down somewhere inside it, always. Half its width and half its depth in metres; `aim` is the player's gift for it (things won later may change it) */
static void spread(int w, int shot, float off, int serve, int drop, float *rx, float *rz) { const float k = (s_rogue && !w && !serve && (shot == SPIN || shot == SLICE) ? 1 - .03f * s_eff[SPINS] : 1) / g_[w].gift.aim; *rx = ((serve ? .22f : .30f) + off * (serve ? 1.9f : shot == LOB ? 1.7f : 2.2f)) * k; *rz = ((serve ? .28f : .42f) + off * (serve ? 2.1f : drop ? 1.5f : shot == LOB ? 2.0f : 3.2f)) * k; }
static float sag(int shot, float off, int serve, int drop) { return serve || drop ? 0 : off * (shot == LOB ? 3.4f : SAG); }      /* a poor stroke falls short and slow: a present */
static int natural(float a, float y) { static const uint8_t O[4] = { SPIN, FLAT, SLICE, LOB }; int k = SPIN; float q = 0; for (int i = 0; i < 4; i++) { const float v = fit(O[i], a, y, 0); if (v > q + .02f) { q = v; k = O[i]; } } return k; }
static const float SLIDE[NSURF] = { .24f, .36f, .28f, .24f };      /* a stretched player slides on, longest on clay */
/* The stroke. Aim x -1..1, depth -1 (short) .. 1 (deep), quality 0..1. */
static void strike(int w, int shot, float ax, float az, float q, int serve) {
    const Shot *s = &SHOT[shot]; const int mg = s_rogue ? magic_for(w, shot, serve) : 0; const float f = FWD[w], off = mg == I_PAINT + 1 ? 0 : wild(w, shot, q, serve); float tx, tz, T = s->t, room = s->room; int smash = 0; const float at = b.y; const int early = !b.bounces;
    b.by = w; b.bounces = 0; b.shot = shot; b.serve = serve; b.live = 1; b.netted = 0; b.ax = 0; b.magic = mg; b.bang = 0; b.kick = 0; b.g = s->g; b.up = s->up * SURF[s_surf].up; b.on = s->on * SURF[s_surf].on;
    const int drop = aim_at(w, shot, ax, az, serve, at, &tx, &tz), lob = shot == LOB && !serve;
    if (serve) { T = shot == FLAT ? .76f : shot == SPIN ? .98f : shot == SLICE ? 1.08f : 1.5f; if (shot == SLICE) b.ax = 1; if (shot == LOB) { b.g = GRAV; b.up = .7f; } room = .12f; T /= g_[w].gift.serve; }
    else { if (drop) { T = 2.0f; b.up = .52f * SURF[s_surf].up; b.on = .45f; room = .3f; } if (shot == FLAT && at > 1.75f) { smash = 1; T *= .78f; b.up = .85f; } if (lob) T = 2.12f - .30f * az; }      /* a lob: UP sends it lower and quicker, DOWN very high, to win time */
    { float rx, rz; spread(w, shot, off, serve, drop, &rx, &rz); if (mg == I_PAINT + 1) { tx = (fabsf(ax) > .2f ? ax : -g_[1 - w].x) > 0 ? HW - .24f : .24f - HW; rx = .1f; } if (mg == I_BANANA + 1 && fabsf(tx) < 2.6f) tx = (tx + g_[1 - w].x * -.2f) > 0 ? 2.6f : -2.6f; tz -= sag(shot, off, serve, drop); const float t = mote_frand() * 6.2832f, r = sqrtf(mote_frand()); tx += cosf(t) * r * rx; tz += sinf(t) * r * rz; }
    if (!lob) { if (q > .95f) T *= PURE; else T *= 1 + off * .3f; if (!serve) T *= PACE / (1 + s_heat) * SURF[s_surf].slow / g_[w].gift.power; if (w) T *= s_soft; }
    if (s_rogue) {
        static const float FT[NITEM] = { [I_TRAIN] = .66f, [I_BOWL] = .90f, [I_PAINT] = .80f, [I_PARA] = 1.5f, [I_ALARM] = .72f }; static const float UP[NITEM] = { [I_ROO] = 1.75f, [I_WET] = .6f, [I_MOUSE] = .15f, [I_GUM] = .5f, [I_HOME] = 1.25f, [I_PARA] = .8f }, ON[NITEM] = { [I_ROO] = .85f, [I_MOUSE] = 1.1f, [I_GUM] = .1f, [I_HOME] = -.42f, [I_PARA] = .6f };
        if (mg) { const int m = mg - 1; if (FT[m]) T *= FT[m]; if (m == I_PARA) b.g *= .42f; if (UP[m]) b.up *= UP[m]; if (ON[m]) b.on *= ON[m]; if (m == I_TOP) b.kick = tx >= g_[1 - w].x ? 5.5f : -5.5f; if (m == I_SNAKE) b.kick = s_boxx * 5; }
        if (!w && !serve) { const int sp = s_eff[SPINS]; if (shot == SPIN) { b.up *= 1 + .02f * sp; if (sp >= PERK1 && !mg) b.kick = (tx >= g_[1].x ? 1 : -1) * (.9f + .16f * sp); } if (shot == SLICE && sp >= PERK2 && !mg) { b.up *= .5f; b.on *= .75f; } s_heavy = shot == FLAT && s_eff[POWER] >= PERK1; if (s_lastshot && s_lastshot != shot && R_have(I_JUGGLE)) T *= .91f; s_lastshot = shot; }
        if (w && s_parrot && !serve) { tx = g_[0].x; tz = 9; } if (w) s_parrot = 0; if (s_cond == C_RUBBER) b.up *= 1.3f; if (s_cond == C_MOON) { b.g *= .7f; T *= 1.2f; } if (s_cond == C_HOT) T *= .87f; if (s_cond == C_HEAVY) { T *= 1.13f; b.up *= .74f; } if (s_cond == C_QUAKE && !b.kick) b.kick = (mote_frand() < .5f ? -1 : 1) * (1.4f + mote_frand() * 1.8f); if (rg(I_CHILLI)) T *= .9f; }      /* a lob is never hit harder: its height is what it is for */
    tz *= f; float dx = tx - b.x, dz = tz - b.z, dist = sqrtf(dx * dx + dz * dz); if (dist < 3) dist = 3; T *= drop || lob ? .45f + .55f * dist / 20 : dist / 20; if (dist > 12 && !serve && T < QUICK * dist / 20 * (mg == I_TRAIN + 1 ? .74f : 1) * (s_rogue && !w ? 1 - .012f * s_eff[POWER] : 1)) T = QUICK * dist / 20 * (mg == I_TRAIN + 1 ? .74f : 1) * (s_rogue && !w ? 1 - .012f * s_eff[POWER] : 1); if (T < .28f) T = .28f;
    for (int i = 0; ; i++) {                                                      /* slower, so higher, until it clears the net */
        b.vy = (.5f * b.g * T * T - b.y) / T; b.vz = dz / T; float tn = -b.z / b.vz; float h = tn > 0 && tn < T ? b.y + b.vy * tn - .5f * b.g * tn * tn : 9;
        if (h > NET + room || i > 24) break; T *= 1.05f;
    }
    if (mg == I_BANANA + 1) { b.ax = (tx > 0 ? 1 : -1) * 6.5f / (T * T); dx -= .5f * b.ax * T * T; } else if (b.ax) { b.ax = s_boxx * 2.4f; dx -= .5f * b.ax * T * T; } else if (s_cond == C_WIND) { b.ax = s_wind; dx -= .5f * b.ax * T * T; } b.vx = dx / T; if (s_rogue) rogue_hit(w, q);
    if (off > .5f && !lob) b.vy -= mote_frand() * mote_frand() * (off - .4f) * NETTED;      /* a really bad one may find the net */
    s_rally++; s_heat = cl(s_rally * HEAT, 0, HOT); g_[w].hitshot = shot; g_[w].swing = 0;
    { const float own = (b.x - g_[w].x) * f * (g_[w].left ? -1 : 1); const int fore = own > 0; g_[w].pose = serve || smash || at > 2 ? K_OVER : lob ? fore ? K_LOBF : K_LOBB : fabsf(own) > 1.62f ? fore ? K_REACHR : K_REACHL : early && fabsf(g_[w].z) < 8 ? fore ? K_VOLF : K_VOLB : fore ? K_FORE : shot == SLICE ? K_SLICE : K_BACK; }
    g_[w].stiff = .14f; if (g_[w].pose == K_REACHR || g_[w].pose == K_REACHL) { LOGF("SLIDE %d at %.0f\n", w, s_t * 30.3f); g_[w].slip = SLIDE[s_surf]; g_[w].slipv = (b.x > g_[w].x ? 1 : -1) * fmaxf(2.2f, fabsf(g_[w].vx) * .85f); g_[w].stiff = SLIDE[s_surf]; } g_[w].bent = 0; g_[w].bend = 0; g_[w].contact = q; on_event(EV_HIT, w);
}
static float timing(float lead) { return lead < 0 ? .45f : lead <= .14f ? 1 : lead <= .26f ? .82f : lead <= .42f ? .68f : .55f; }      /* pressed this long before the ball arrived */
static void run_to(Guy *p, float wx, float wz) { float dx = wx - p->vx, dz = wz - p->vz, d = sqrtf(dx * dx + dz * dz), m = ACC * STEP; if (s_cond == C_RINK) m *= .16f; else if (s_snow && p == &g_[1]) m *= .09f; else if (s_wet.on && (p->x - s_wet.x) * (p->x - s_wet.x) + (p->z - s_wet.z) * (p->z - s_wet.z) < s_wet.r * s_wet.r) m *= .06f; if (d > m) { dx *= m / d; dz *= m / d; } p->vx += dx; p->vz += dz; }
/* The target slides while the pad is held, so time is what makes a stroke exact. The opponent has made up its mind already. */
static void slide_aim(Guy *p, const Pad *d, int w, float dt) {
    if (w) { p->tax = d->ax; p->taz = d->az; return; } if (!d->ax && !d->az) { p->padT = 0; return; }
    p->padT += dt; const float v = (AIM0 + (AIM1 - AIM0) * cl(p->padT / AIMUP, 0, 1)) * dt; p->tax = cl(p->tax + d->ax * v, -1, 1); p->taz = cl(p->taz + d->az * v, -1, 1); }
/* how far to the side the ball will be when it is met, if he runs there from now on */
static float will_be(const Guy *p, const Meet *m) { const float a = fabsf(m->x - p->x); if (a > .8f && a < 1.5f) return a; const float gap = fabsf(a - ASIDE), can = RUN * fmaxf(m->t - .05f, 0); return ASIDE + (a > ASIDE ? 1 : -1) * fmaxf(gap - can, 0); }
/* Where the target starts: where the stroke would go by itself when it is well timed. At arm's length the body turns through the ball and sends it across the court. Too close, the elbow is jammed and the
 * racket cannot come round; at full stretch the body cannot turn: both go straighter, or a little down the line. (Met early or late: pulled().) A low ball falls shorter, a high one goes deeper. */
static void aim_start(Guy *p, float a, int side, float y) { p->tax = -side * (a < ASIDE ? cl(.34f - (ASIDE - a) * .75f, -.18f, .34f) : cl(.34f - (a - ASIDE) * .60f, -.12f, .34f)); p->taz = cl((y - 1) * .5f, -.25f, .4f); p->padT = 0; }
/* Swung too early the ball is met in front and pulled across the court, too late and it goes down the line: added to the aim. The target that is shown is for good timing. */
static float pulled(float lead, float past, int side) { return side * (past > 0 ? .25f + cl(past / .13f, 0, 1) * .45f : lead > .14f ? -cl((lead - .14f) / .28f, 0, 1) * .6f : 0); }
static void guy_step(int w) {
    Guy *p = &g_[w]; Pad *d = &pad[w]; const float f = FWD[w], far_ = REACH + p->gift.reach; p->swing += STEP; if (p->stun > 0) { p->stun -= STEP; d->mx = d->mz = 0; d->press = 0; p->arm = 0; } if (p->stiff > 0) p->stiff -= STEP; if (p->blink > 0) p->blink -= STEP;
    float wx = d->mx, wz = d->mz * f, n = sqrtf(wx * wx + wz * wz); if (n > 1) { wx /= n; wz /= n; } wx *= RUN * p->gift.run; wz *= RUN * p->gift.run; if (p->stiff > 0) { wx *= .35f; wz *= .35f; }
    if (d->press) { p->arm = d->press; p->armT = p->rel = 0; } else if (p->arm) { p->armT += STEP; if (d->hold) p->rel = 0; else if ((p->rel += STEP) > .5f) p->arm = 0; }
    int planted = 0, mine = b.live && b.by != w && !b.netted && b.bounces < 2;
    if (mine) {
        Meet m = meet(&b, w, p->z); float dx = m.x - p->x; int gone = ((b.z - (p->z + f * FRONT)) * f <= 0 && !(b.serve && !b.bounces)) || (b.bounces && b.vy < 0 && b.y < DYING && fabsf(b.z - p->z) < 1.7f); if (gone) p->past += STEP; else p->past = 0;
        if (m.t < 98) p->side = dx >= 0 ? 1 : -1;
        const float gap = fabsf(dx) > .8f && fabsf(dx) < 1.5f ? 0 : fabsf(fabsf(dx) - ASIDE); const int well = !w && gap < .7f && m.y > .45f && m.y < 1.6f && fabsf(m.z - p->z) < 1;
        if (p->arm && !gone && m.t < (well || p->set ? SOON : fabsf(dx) < far_ + 1.0f && m.y < TOP_Y ? PLANT : .45f)) {   /* feet planted: the pad now aims, and he slides into place by himself */
            planted = 1; if (!p->set) { p->set = 1; p->setT = 0; aim_start(p, will_be(p, &m), p->side, m.y); } p->setT += STEP; slide_aim(p, d, w, STEP);
            float want = m.x - p->side * ASIDE, e = want - p->x; if (fabsf(dx) < 1.5f && fabsf(dx) > .8f) e = 0; wx = cl(e * 9, -RUN, RUN); wz = 0;
            if (m.last) wz = cl((m.z - f * .6f - p->z) * 9, -RUN, RUN);
        }
        if (p->arm && p->past < .13f && !(b.serve && !b.bounces)) {
            dx = b.x - p->x; int here = gone || (m.last && m.t < .03f && fabsf(b.z - p->z) < 1.7f), low = b.y <= TOP_Y; float a = fabsf(dx);
            if (here && low && a > far_ && a < far_ + 2.6f && p->pips >= LIGHT) { p->pips -= LIGHT; p->bx = p->x; p->x = b.x - (dx > 0 ? 1 : -1) * 1.0f; p->blink = .3f; p->vx = 0; dx = b.x - p->x; a = fabsf(dx); on_event(EV_BLINK, w); }
            if (here && low && a <= far_) { if (a > ASIDE) a = fmaxf(ASIDE, a - p->gift.reach);
                /* the timing: pressed just before the ball arrives, or held ready and let go then. Still holding: a safe, good stroke. */
                const int late = p->past > .02f && p->armT < p->past; const float lead = late ? -1 : p->rel > 0 ? p->rel : p->armT <= .14f ? p->armT : .2f; float q = timing(w ? lead : lead / s_sweet); p->lastq = late ? 0 : q >= 1 ? 3 : q > .8f ? 2 : 1; p->say = late ? SAY_LATE : q >= 1 ? SAY_PURE : q > .8f ? SAY_GOOD : SAY_EARLY;
                if (w) slide_aim(p, d, w, 0); else if (!p->set) aim_start(p, a, dx > 0 ? 1 : -1, b.y); const int line = p->tax * (dx > 0 ? 1 : -1) > .4f; const float ft = fit(p->arm, a, b.y, line), rush = s_rogue ? fabsf(p->vx) / p->gift.run * (!w && s_eff[SPEED] >= PERK1 ? .5f : 1) : fabsf(p->vx); if (s_rogue && !w && s_eff[SPEED] >= PERK1 && a > 1.55f) a -= (a - 1.55f) * .5f; q *= ease(w, p->arm, a, b.y, line, fabsf(b.vz), rush, b.serve);
                if (ft < .86f && !late) p->say = a > 1.55f ? SAY_STRETCH : a < .65f ? SAY_CLOSE : p->say == SAY_PURE ? SAY_GOOD : p->say; else if (rush > 2.4f && p->say >= SAY_GOOD) p->say = SAY_RUN;
                if (b.shot == SLICE && b.bounces && q < 1) q *= .93f; if (p->blink > 0) q *= .85f; if (s_rogue && s_snap[w]) q *= .62f; if (s_rogue && w && s_heavy) q *= .88f; if (b.magic == I_BOWL + 1) { q *= .45f; p->z -= f * .8f; p->vx = 0; }
                if (p->lastq == 3 && p->pips < PIPS && q > .95f) p->pips++;
                if (!w && !b.serve) p->tax = cl(p->tax + pulled(p->rel > 0 || p->armT <= .14f ? lead : !p->set || p->setT < .3f ? p->armT : 0, late ? p->past : 0, dx > 0 ? 1 : -1), -1.06f, 1.06f);
                int sh = p->arm; p->arm = 0; p->past = 0; p->side = dx >= 0 ? 1 : -1; p->set = 0; strike(w, sh, b.serve ? p->tax * .62f : p->tax, p->taz, q, 0); return;
            }
        }
        if (p->arm && p->past > .12f) { p->arm = 0; p->swing = 0; p->pose = p->side * f * (p->left ? -1 : 1) > 0 ? K_FORE : K_BACK; p->stiff = .3f; on_event(EV_WHIFF, w); }
    } else p->past = 0;
    if (!planted) p->set = 0;
    /* the bend: the button kept down after the stroke and a direction held. Costs a light, once a stroke, only before the net. */
    if (!s_rogue && b.live && b.by == w && b.bounces == 0 && !b.serve && !p->bent && d->hold && d->ax && p->pips >= LIGHT && p->swing > .13f && p->swing < .5f && b.z * f < 0) {
        p->bend += STEP; if (p->bend > .05f) { float x, z, T = land(&b, &x, &z); p->bent = 1; float to = cl(x + d->ax * 2.2f, -HW + .35f, HW - .35f) - x; if (to * d->ax > .5f) { p->pips -= LIGHT; b.ax = 2 * to / (T * T); on_event(EV_BEND, w); } }      /* never over the line */
    }
    if (p->slip > 0) { p->slip -= STEP; p->slipv *= 1 - 4.5f * STEP; wx = p->slipv; wz = 0; }
    run_to(p, wx, wz); p->x += p->vx * STEP; p->z += p->vz * STEP; p->x = cl(p->x, -7.2f, 7.2f); float a = p->z * -f; a = cl(a, 1.0f, 14.2f); p->z = -f * a; p->stride += sqrtf(p->vx * p->vx + p->vz * p->vz) * STEP;
}
static void ball_step(void) {
    if (!b.live) return; float z0 = b.z, y0 = b.y; fly(&b, STEP);
    if (b.magic == I_GULL + 1 && !b.bang && !b.bounces && b.vy < 0 && b.z * FWD[b.by] > -2) { float x, z; const float t = land(&b, &x, &z), far_ = FWD[b.by] * 9.8f; b.bang = 1; b.vx = ((g_[1 - b.by].x > 0 ? -1 : 1) * (HW - .7f) - b.x) / t; b.vz = (far_ - b.z) / t; on_event(EV_BLINK, b.by); }
    if (z0 * b.z <= 0 && z0 != b.z && !b.netted) { float k = z0 / (z0 - b.z), y = y0 + (b.y - y0) * k; if (y < NET && fabsf(b.x) < HW + .5f) { b.netted = 1; b.z = z0 > 0 ? .06f : -.06f; b.vz *= -.06f; b.vx *= .2f; b.ax = 0; if (b.vy > 0) b.vy = 0; on_event(EV_NET, b.by); if (s_state == PLAY) point_over(1 - b.by, b.serve ? WHY_FAULT : WHY_NET); } }
    if (b.y < 0) {
        float x = b.x, z = b.z; int was = b.bounces; bounce(&b); on_event(EV_BOUNCE, b.by); if (s_state != PLAY) return;
        if (was && b.by == 1 && s_rogue && kid_has_it()) return; if (was == 0 && !inside(&b, x, z) && !(s_rogue && b.by == 0 && !b.serve && saved_out())) point_over(1 - b.by, b.serve ? WHY_FAULT : WHY_OUT); else if (was == 1) point_over(b.by, b.serve ? WHY_ACE : WHY_WIN);
    } else if (s_state == PLAY && b.bounces && fabsf(b.z) > 19 && !(b.by == 1 && s_rogue && kid_has_it())) point_over(b.by, b.serve ? WHY_ACE : WHY_WIN);
}
