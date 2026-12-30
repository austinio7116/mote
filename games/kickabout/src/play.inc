/* The match itself: ball, players, kicks, tackles, the rules. No drawing here, so design/sim.c can play hundreds of matches.
 * One unit is 1.3 pixels (ZOOM in view.inc). x to the right, y down the screen, z up. Team 0 attacks up the screen (y gets smaller), team 1 down. */
static float s_ps = 1.4f, s_gs = 1.25f, s_gw[2] = { 1, 1 };
#define PS s_ps           /* how big the pitch is against the first version; the roguelike has smaller ones */
#define GS s_gs           /* the same for goals and boxes; s_gw: one goal wider than the other, first the one at the top */
#define HX (100.f * PS)   /* half the width of the pitch */
#define HY (155.f * PS)   /* half its length */
#define GW (21.f * GS * s_gw[B.y > 0])    /* half a goal */
#define GH (17.f * (.5f + .5f * GS))      /* the bar */
#define BOXW (55.f * GS)
#define BOXD (50.f * GS)
#define SIXW (32.f * GS)
#define SIXD (18.f * GS)
#define SPOT (36.f * GS)
#define CIRC (28.f * GS)
#define GRAVITY 120.f
#define NP 22
#define TEAM(i) ((i) / 11)
#define KEEPER(i) ((i) % 11 == 0)
#define FWD(t) ((t) ? 1.f : -1.f)
static int wide(int t, float x, float y);
static uint32_t s_rng = 1; static uint32_t rnd32(void) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return s_rng; }
static float rnd(void) { return (rnd32() >> 8) * (1 / 16777216.f); }
static float gauss(void) { return (rnd() + rnd() + rnd() + rnd() - 2) * 1.73f; }
static float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float len2(float x, float y) { return sqrtf(x * x + y * y); }
#include "mods.inc"
#ifndef KNOB
#define KNOB(name, v) enum { name##_ }; static const float name = v
#endif
/* the feel of the game, tuned with design/sim.c */
KNOB(TEMPO, .82f);      /* everything a little slower than the first version */
KNOB(LOSS, .26f);       /* what giving the ball away costs, on top of the danger */
KNOB(FORW, .5f);       /* how much a team wants to get out of its half */
KNOB(BACKP, .055f);      /* what running backwards with it costs */
KNOB(FRONTK, .11f);     /* what a pass to a man in front of our keeper costs */
KNOB(OFFGO, .10f);      /* a runner starts this long after the pass */
KNOB(KEEPD, .006f);      /* a man running with the ball stays with the way he runs */
KNOB(NOISE, .4f);       /* how much a weaker team misjudges */
KNOB(SETTLE, .38f);     /* the computer first controls the ball */
KNOB(CHIPG, 1.6f);      /* a chip dips: it falls this much faster than other balls */
KNOB(CHIPZ, 15.5f);     /* how high it passes over the keeper */
KNOB(CHIPR, 13);        /* how high a keeper off his line reaches */
KNOB(CHIPB, 11);        /* how high it comes to the goal */
KNOB(CHIPV, 135);
KNOB(SHY, .6f);         /* with somebody near he would rather pass than run */
KNOB(SEEHIM, 24);       /* a man with the ball looks up when somebody comes this near */
KNOB(STANDO, 36);       /* a defender first stands this far off the ball */
KNOB(STANDN, 11);        /* closes in to this */
KNOB(CLOSEV, 10);       /* at this speed */
KNOB(HRUN, 135);        /* how fast a person's man steps into a tackle */
KNOB(HREACH, 7.5f);     /* how far his foot reaches */
KNOB(MATE, .21f);        /* how often a person's team-mates tackle by themselves */
KNOB(HPOKE, .25f);      /* a person's tackle works this much more often */
KNOB(CALM, .015f);       /* how much a man with room prefers to keep the ball a moment */
KNOB(HOLDT, 1.8f);      /* and for how long */
KNOB(ACC, 170);         /* how fast a man changes direction without the ball */
KNOB(ACCB, 135);        /* and with it */
KNOB(JOCKEY, 1.3f);        /* how far off a defender stands */
KNOB(NIP, .22f);        /* how often he wins it just by being there */
KNOB(POKET, .30f);      /* a standing tackle: how long the step lasts */
KNOB(POKEP, .53f);      /* how often it works */
KNOB(POKER, .6f);      /* how often a second the computer tries one when close */
KNOB(READ, .22f);       /* how late a defender reads a pass */
KNOB(THRU, .86f);        /* a pass into space is harder than it looks */
KNOB(REACT, .40f);      /* how long the other side stands when a pass is played */
KNOB(STANDM, 24);        /* a marker stands this far off his man, nearer in front of the goal */
KNOB(COVER, 47);        /* the second defender stays this far behind the first */
KNOB(HELPERS, 2);       /* how many men come to help the one on the ball */
KNOB(ROAM, 1.7f);       /* how far a man without the ball looks for free grass */
KNOB(ROOM, 38);         /* with this much space round him a man is free */
KNOB(CARRY, .03f);     /* how much a man with grass in front of him likes to run on */
KNOB(NEARG, 50);        /* how far from goal it starts to smell of a chance */
KNOB(SHOTD, 56);        /* how far out a shot is still worth it */
KNOB(SPACE, .08f);      /* what open grass is worth: round the man and in front of him */
KNOB(STALE, .06f);     /* what it costs to play the ball round and round in the same place */
KNOB(CROSS, .35f);      /* how much a man out wide near the goal line likes to put it in the middle */
KNOB(RUNP, .05f);       /* how often a forward looks for the ball behind the defence, when nobody else does */
KNOB(SHORT, .55f);      /* how far one of them drops back towards the ball */
KNOB(OFFER, .6f);       /* how much the men near the ball come to help */
KNOB(NEARO, 44);        /* how near the two helpers come */
KNOB(FARO, 66);
KNOB(SEEN, 40);         /* how much a pass prefers a man on the screen */
KNOB(SEENC, 3);         /* the same for the computer */
KNOB(TIGHT, .92f);      /* how close together a team plays */
KNOB(GIVEGO, .55f);     /* how often a man runs on after his pass */
KNOB(ONETWO, .5f);      /* how often the computer moves the ball on at once */
KNOB(SAFE, 100);        /* how much a person's pass prefers a man who will get it over the exact direction */
KNOB(KREACH, 4.6f);      /* how near the ball must come to his hands or body */
KNOB(KRISE, 100);         /* how fast his hands go up */
KNOB(KLAG, .75f);           /* how late he starts */
KNOB(KMISZ, .6f);      /* how well he judges the height */
KNOB(DIVEV, 1.35f);      /* how fast a keeper dives */
KNOB(OPEN, 2.6f);       /* how good a chance looks to the computer */
KNOB(THROWT, .40f); KNOB(THROWV, 300);      /* how long a throw is in the air */
KNOB(STAB, .10f);        /* slides */
enum { T_NONE, T_STEP, T_CUT, T_DRAG, T_SPIN, T_PUSH, T_CHOP, T_CRUYFF, T_GO, T_HEEL, T_ROLL, T_SOLE, T_FAKE, T_RAINBOW, T_ELASTIC, T_REVERSE, T_NUTMEG, T_N }; static int n_kind[8], n_cross, n_chead, n_trick, n_beat, n_first, n_poke, n_won, n_slide;
static float near0(float v, float d) { return v > d ? v - d : v < -d ? v + d : 0; }

typedef struct { float x, y, z, vx, vy, vz, spin, dip; } Ball;
enum { RUN, SLIDE, DOWN, JUMP, DIVE, CHEER, OFF, VOLLEY, BIKE, STOOP };      /* the last three: a volley, a bicycle kick, a diving header */
enum { A_NONE, A_HEAD, A_VOLLEY, A_BIKE, A_STOOP };
enum { Q_NONE, Q_PASS, Q_THROUGH, Q_LOB, Q_SHOT, Q_HIGH, Q_CHIP, Q_FINE };
typedef struct {
    float x, y, vx, vy, fx, fy;      /* fx, fy: where it looks, length 1 */
    float mx, my; uint8_t sprint;    /* what it wants: a direction, 0 to 1 */
    uint8_t st, pose_kick, yellow, q; uint8_t poked, face; float guard, poke, jos, hx, hy, t, cool, stam, step, kick, qt, qpow;      /* cool: cannot touch the ball yet; q: do this at the first touch */
    float tx, ty, runt, think; uint8_t wind, dk; float dh, dT; uint8_t role, hot, mark, kind, star, trick, tdone, chain; float ox, oy, tside, trt, tcool, fool, qx, qy, ax, ay;      /* a skill move, how far through it, where to; fool: wrong-footed; ax, ay: where a first-time pass or shot is aimed */
         /* the team's plan for it */
    float pace, skill, shoot, pass, tackle;      /* 0 to 1 */
} Man;
enum { ST_SETUP, ST_TAKE, ST_PLAY, ST_DEAD, ST_GOAL, ST_BREAK, ST_END };
enum { K_KICKOFF, K_THROW, K_CORNER, K_GOALKICK, K_FREE, K_PEN };
typedef struct { uint8_t formation, style, cpu, level; uint8_t att, mid, def, gk, team; } Side;      /* the four numbers: 1 to 9; team: which players these are */
typedef struct { uint16_t shots, target, pass, good, fouls, corners, yellow, red, saves; float poss; } Stat;
static Man P[NP]; static Ball B; static Side D_[2]; static Stat ST[2];
static struct {
    int state, kind, team, taker, owner, last, lastkick, recv, half, extra; float t, clock, length, ox, oy, held;      /* ox, oy: where the game starts again */
    int score[2], ctl[2], scorer, own, shootout, foulman; float kicked, after, charge[2], hold; int lastshot, shotlive, passer; float win; int offside, offs, assist, crossed;
    float ktx, holdx, holdy; int fresh, chip; float luck; int kguess, taken, pk[2][16], npk[2], pturn; int decide, next, reg[2];      /* decide: what follows a draw: 0 nothing, 1 extra time and then penalties, 2 penalties; next: what comes after this break; reg: the score before the penalties */
} G;
#define PN 26
typedef struct { float x[PN], y[PN], z[PN]; } Path;
static Path s_path; static float s_reach[NP];      /* where the ball will be, every tenth of a second; how soon each man can be at it */

enum { E_KICK, E_SHOT, E_TOUCH, E_POST, E_NET, E_SAVE, E_SLIDE, E_TACKLE, E_FOUL, E_OUT, E_GOAL, E_WHISTLE, E_BOUNCE, E_HEAD, E_NEAR, E_YELLOW, E_RED, E_FULL, E_KICKOFF, E_HALF, E_THROW, E_PENMISS };
static void event(int e, float v);

static float top_speed(int i) { const Man *m = &P[i]; float v = 38 + 13 * m->pace; const Side *d = &D_[TEAM(i)]; if (d->cpu) v *= .855f + .038f * d->level; return v * MOD_[TEAM(i)].speed * (s_slow[TEAM(i)] > 0 ? .45f : 1) * (s_size[i] < 1 ? .8f : s_size[i] > 1.95f ? 1.12f : 1); }
/* ---- ball */
static void ball_step(Ball *b, float dt) {
    const float up = b->z > .01f || b->vz > 0; if (b->spin) { const float a = b->spin * dt, c = cosf(a), s = sinf(a), vx = b->vx * c - b->vy * s; b->vy = b->vx * s + b->vy * c; b->vx = vx; b->spin *= 1 - 1.6f * dt; }
    if (up) { const float k = 1 - .25f * dt; b->vx *= k; b->vy *= k; b->vz -= GRAVITY * (1 + b->dip) * dt; } else { const float v = len2(b->vx, b->vy); if (v > .5f) { const float n = fmaxf(0, v - (.8f * v + 10) * W.slip * dt) / v; b->vx *= n; b->vy *= n; } else b->vx = b->vy = 0; b->spin *= 1 - 4 * dt; }
    if (W.windx || W.windy) { const float k = up ? dt : b->vx * b->vx + b->vy * b->vy > 400 ? dt * .4f : 0; b->vx += W.windx * k; b->vy += W.windy * k; }
    b->x += b->vx * dt; b->y += b->vy * dt; b->z += b->vz * dt; if (b->z < 0) { b->z = 0; if (b->vz < -26) { b->vz *= -W.bounce; b->vx *= .82f; b->vy *= .82f; } else b->vz = 0; }
}
static void path_of(Ball b, Path *p) { for (int k = 0; k < PN; k++) { p->x[k] = b.x; p->y[k] = b.y; p->z[k] = b.z; ball_step(&b, .05f); ball_step(&b, .05f); } }
static float reach_time(int i, const Path *p, float lag, int *at) {      /* how soon man i can be where the ball is */
    const Man *m = &P[i]; if (m->st == OFF) return 99; const float v = top_speed(i) * 1.12f, x = m->x + m->vx * .12f, y = m->y + m->vy * .12f, top = KEEPER(i) || m->q == Q_SHOT || m->q == Q_FINE ? 15 : 10; float late = lag; if (m->st == SLIDE || m->st == DOWN || m->st == DIVE) late += .4f; if (m->cool > late) late = m->cool;
    for (int k = 0; k < PN; k++) { if (p->z[k] > top) continue; const float t = k * .1f, dx = p->x[k] - x, dy = p->y[k] - y, r = v * fmaxf(0, t - late) + 4.5f; if (dx * dx + dy * dy <= r * r) { if (at) *at = k; return t; } }
    if (at) *at = PN - 1; return PN * .1f + len2(p->x[PN - 1] - x, p->y[PN - 1] - y) / v;
}
static float to_reach(float d) { return 78 + .8f * d; }      /* how fast a ball along the ground must start to arrive well after d */
static float roll_time(float d) { return logf(to_reach(d) / 70) * 1.25f + .05f; }
/* ---- kicks */
static void trail_add(int t, float x, float y);
static int s_tip = -1;      /* whose shot was going in when the other side touched it: if it goes in now, it is his goal and not an own goal */
static void owner_set(int i) {
    s_tip = -1;
    if (G.owner == i) return; G.owner = i; if (i < 0) return; const int t = TEAM(i); trail_add(t, B.x, B.y);
    if (G.lastkick >= 0 && G.lastkick != i && G.passer >= 0) { if (TEAM(G.passer) == t) ST[t].good++; } G.assist = G.passer >= 0 && TEAM(G.passer) == t && G.passer != i ? G.passer : -1; G.passer = -1; G.last = i; G.recv = -1; G.shotlive = 0; G.after = 0; B.vz = 0; B.spin = 0; G.hold = G.held = 0; P[i].think = SETTLE * (.8f + .4f * rnd()) * (D_[t].cpu ? 1.45f - .15f * D_[t].level : 1); if (D_[t].cpu && G.assist >= 0 && rnd() < ONETWO * (.4f + .15f * D_[t].level) * P[i].pass) P[i].think = .02f; if (!D_[t].cpu) G.ctl[t] = i;
}
static float offline(int t) {      /* the offside line for team t, on its way up: the last but one of the others, the ball, or the half way line */
    float a = -999, b = -999; const float f = FWD(t); for (int j = (1 - t) * 11; j < (1 - t) * 11 + 11; j++) if (P[j].st != OFF) { const float y = f * P[j].y; if (y > a) { b = a; a = y; } else if (y > b) b = y; } return fmaxf(fmaxf(b, f * B.y), 0); }
static int is_off(int i) { return FWD(TEAM(i)) * P[i].y > offline(TEAM(i)) + 3.5f; }      /* when in doubt he is onside */
static void offside_look(int i) {      /* the ball is played: remember who stands offside. None from a throw-in, a corner or a goal kick */
    G.offside = 0; if (W.nooff || G.shootout || (G.state == ST_TAKE && G.kind != K_FREE && G.kind != K_KICKOFF)) return; const int t = TEAM(i); const float l = offline(t) + 3.5f; for (int j = t * 11 + 1; j < t * 11 + 11; j++) if (j != i && P[j].st != OFF && FWD(t) * P[j].y > l) G.offside |= 1 << j; }
static int offside_hit(int i) {      /* he touches it: was he offside when it was played? */
    if (!(G.offside >> i & 1)) { G.offside = 0; return 0; } const Man *m = &P[i]; G.offside = 0; G.offs = 1; G.state = ST_DEAD; G.t = 0; G.kind = K_FREE; G.team = 1 - TEAM(i); G.ox = cl(m->x, -HX + 6, HX - 6); G.oy = cl(m->y, -HY + 20, HY - 20); G.owner = -1; G.passer = -1; G.recv = -1; G.shotlive = 0; B.vx *= .2f; B.vy *= .2f; event(E_WHISTLE, 1); return 1; }
static float shot_v(int i) { const int t = TEAM(i); s_firen = s_firet[t] > 0; if (s_firen) s_firet[t] = 0; return MOD_[t].shot * (s_firen ? 1.35f : 1) * (s_gift[i] == 1 ? 1.25f : 1) * (s_size[i] > 1.95f ? 1.3f : 1); }      /* how much harder this shot is; it may burn */
static void kick(int i, float vx, float vy, float vz, float spin) {
    s_tip = -1;
    offside_look(i); s_fireb = s_firen; s_firen = 0;
    Man *m = &P[i]; const float v = len2(vx, vy); B.vx = vx; B.vy = vy; B.vz = vz; B.spin = spin; B.dip = 0; if (v > 1) { m->fx = vx / v; m->fy = vy / v; } if (B.z < 1 && G.owner == i && !KEEPER(i)) { B.x = m->x + m->fx * 5; B.y = m->y + m->fy * 4; } m->cool = .35f; m->kick = .30f; m->pose_kick = G.state == ST_TAKE && G.kind == K_THROW ? 2 : v < 175 && vz < 20 ? 1 : 0; m->q = 0; G.owner = -1; G.last = G.lastkick = i; G.kicked = 0; G.chip = 0; G.luck = rnd(); G.recv = -1; G.charge[TEAM(i)] = 0; if (G.state == ST_TAKE) { G.state = ST_PLAY; G.taken = 1; m->cool = .6f; } }
static float tired(int i) { return P[i].stam < .25f ? 1.25f : 1; }
/* Whom a pass in this direction would go to: the angle first, then how far and how free. through: into the space in front. Gives the spot. */
static float try_pass(int i, int j, float x, float y, int kind); static float s_depth[2], s_far[2];      /* a person's through ball: how far ahead of him; a long ball: how far away */
static int pick(int i, float dx, float dy, int kind, float *ox, float *oy) {      /* a person's pass: whom does he mean? near the direction, and likely to get it */
    const int t = TEAM(i), throwing = G.state == ST_TAKE && G.kind == K_THROW, deep = s_depth[t] > 0 && kind != Q_PASS; int best = -1; float bs = 1e9f; const float far = throwing ? 95 : kind == Q_LOB ? 210 : 165;
    for (int j = t * 11; j < t * 11 + 11; j++) { if (j == i || P[j].st == OFF || (KEEPER(j) && FWD(t) * dy > -.5f)) continue; const Man *m = &P[j]; const float d0 = len2(m->x - P[i].x, m->y - P[i].y), w = kind == Q_LOB ? .5f + d0 / 240 : roll_time(d0);
        for (int n = 0; n < (deep ? 3 : 1); n++) { float x = m->x + m->vx * w * .8f, y = m->y + m->vy * w * .8f; const float D = s_depth[t] * (.55f + .4f * n); if (deep) { x += dx * D * .5f - x * .05f; y += FWD(t) * D * .9f; } else if (kind == Q_THROUGH) { x -= x * .06f; y += FWD(t) * 30; } else if (kind == Q_LOB) y += FWD(t) * 8;
            x = cl(x, throwing ? -HX + 13 : -HX + 6, throwing ? HX - 13 : HX - 6); y = cl(y, -HY + 12, HY - 12); const float ex = x - P[i].x, ey = y - P[i].y, d = len2(ex, ey); if (d < 14 || d > far) continue; const float c = (ex * dx + ey * dy) / d; if (c < (throwing ? .05f : .55f)) continue;
            const float off = fmaxf(0, fmaxf(fabsf(x - B.x) - 72, fabsf(y - B.y) - 66)); const float s = (1 - c) * 190 + (throwing || s_far[t] > 0 ? 0 : off * SEEN * .05f) + fabsf(d - (kind == Q_LOB ? s_far[t] > 0 ? s_far[t] : 110 : 52)) * .20f + (is_off(j) && !throwing && !(G.state == ST_TAKE && G.kind == K_CORNER) ? 70 : 0) + (1 - try_pass(i, j, x, y, kind)) * SAFE - (deep ? D * .18f : 0);
            if (s < bs) { bs = s; best = j; if (ox) { *ox = x; *oy = y; } } } }
    return best;
}
static void inward(float *dx, float *dy) {      /* the ball goes back into the pitch, whatever way he looks: throw-in, corner, goal kick */
    if (G.state != ST_TAKE) return; const float in = G.ox > 0 ? -1 : 1, up = G.oy > 0 ? -1 : 1; float x = *dx, y = *dy; if (G.kind == K_THROW) x = in * fmaxf(in * x, .38f); else if (G.kind == K_CORNER) { x = in * fmaxf(in * x, .45f); y = up * fmaxf(up * y, .12f); } else if (G.kind == K_GOALKICK) y = up * fmaxf(up * y, .40f); else return; const float w = len2(x, y); *dx = x / w; *dy = y / w; }
static void pass_to(int i, int j, float x, float y, int kind) {      /* a pass to a spot; j: who is meant to get it, or -1 */
    const Man *m = &P[i]; float dx = x - B.x, dy = y - B.y; float d = fmaxf(8, len2(dx, dy)); const Side *s = &D_[TEAM(i)]; float e = (.028f + .055f * (1 - m->pass)) * tired(i) * (s->cpu ? 2.1f - .30f * s->level : .5f) * gauss() / MOD_[TEAM(i)].pass; if (G.state == ST_TAKE) e *= .5f; const float c = cosf(e), n = sinf(e), ux = (dx * c - dy * n) / d, uy = (dx * n + dy * c) / d; const int t = TEAM(i);
    if (G.state == ST_TAKE && G.kind == K_THROW) { const float T = THROWT + d / THROWV, in = G.ox > 0 ? -1 : 1; float vx = ux, vy = uy; if (in * vx < .20f) { vx = in * .20f; vy = (vy < 0 ? -1 : 1) * .98f; } B.x = cl(B.x, -HX + 1, HX - 1); B.z = 15; kick(i, vx * d / T, vy * d / T, (GRAVITY * T * T * .5f - 13) / T, 0); P[i].cool = 1.1f; event(E_THROW, 1); }
    else if (kind == Q_LOB) { const float T = .55f + d / 210; kick(i, ux * d / T * 1.1f, uy * d / T * 1.1f, GRAVITY * T * .5f, 0); event(E_KICK, .8f); }
    else { const float v = fminf(kind == Q_THROUGH ? to_reach(d) * .95f : to_reach(d), 235) * (1 + .05f * gauss()); kick(i, ux * v, uy * v, d > 90 ? 12 : 0, 0); event(E_KICK, .45f + v / 500); }
    ST[t].pass++; G.passer = i; G.recv = j; n_kind[kind & 7]++; G.crossed = wide(t, B.x, B.y) && kind == Q_LOB && G.state == ST_PLAY; if (G.crossed) n_cross++; if (!KEEPER(i) && FWD(t) * (y - m->y) > -6 && i % 11 > 2 && G.state == ST_PLAY && rnd() < GIVEGO) P[i].runt = 1.3f + .7f * rnd();      /* he passes and goes */
    if (j >= 0) { P[j].cool = 0; if (!D_[t].cpu) G.ctl[t] = j; }
}
static void do_pass(int i, float dx, float dy, int kind) {      /* a person's pass: a direction, the game finds the man */
    if (kind == Q_HIGH) { s_depth[TEAM(i)] = 36; do_pass(i, dx, dy, Q_LOB); s_depth[TEAM(i)] = 0; return; }
    float x, y; const float l = len2(dx, dy); if (l < .1f) { dx = P[i].fx; dy = P[i].fy; } else { dx /= l; dy /= l; } inward(&dx, &dy); const int j = pick(i, dx, dy, kind, &x, &y); if (j >= 0) { pass_to(i, j, x, y, kind); return; }
    const float d = kind == Q_LOB ? 105 : 70; pass_to(i, -1, cl(P[i].x + dx * d, -HX - 20, HX + 20), P[i].y + dy * d, kind); }
static int s_air, s_airsay, n_air[5]; static float s_airt; static const float AIRV[5] = { 0, 165, 182, 176, 178 }, AIRE[5] = { 0, .045f, .035f, .055f, .035f };      /* a shot out of the air: how, how hard, how wild */
static void shot_(int i, float ax, float power, float high) {      /* ax: which side of the goal, -1 to 1; power 0 to 1; high: 0 along the grass, 1 at the bar */
    const Man *m = &P[i]; const int t = TEAM(i); const float gy = FWD(t) * HY, gx = ax * (GW - 3.5f), d0 = fmaxf(6, len2(gx - B.x, gy - B.y)); const int head = s_air == A_HEAD || s_air == A_STOOP || (!s_air && B.z > 8); const float v = (s_air ? AIRV[s_air] + (head ? 0 : 60 * power) : head ? 135 : 165 + 95 * power) * (.94f + .1f * m->shoot) * shot_v(i); s_shotair = s_air; s_shotd = d0; float press = 0; for (int k = (1 - t) * 11; k < (1 - t) * 11 + 11; k++) if (P[k].st != OFF) { const float q = len2(P[k].x - m->x, P[k].y - m->y); if (q < 14) press = fmaxf(press, 1 - q / 14); }
    const Side *s = &D_[t]; const float sg = (.035f + .055f * (1 - m->shoot) + .05f * press + .05f * near0(high, .85f) * 4.5f + (s_air ? AIRE[s_air] * (1.5f - m->skill) * (s_gift[i] == 2 ? .3f : 1) : head ? .05f : 0)) * tired(i) * (s->cpu ? 2.1f - .26f * s->level : .75f) * (G.kind == K_PEN && G.state == ST_TAKE ? .6f : 1) / MOD_[t].aim, e = sg * gauss(), c = cosf(e), n = sinf(e), ux = (gx - B.x) / d0, uy = (gy - B.y) / d0, T = d0 / v * 1.03f; const float zt = head ? 6 : 1.2f + (GH - 5.5f) * high * (.85f + .3f * rnd()) + sg * 55 * fabsf(gauss()) * (high > .3f);
    kick(i, (ux * c - uy * n) * v, (ux * n + uy * c) * v, (zt - B.z) / T + GRAVITY * T * .5f, 0); if (head) B.vz = cl(B.vz, -30, 10); G.after = .45f; G.fresh = -1; G.lastshot = i; G.shotlive = 1; G.passer = -1; ST[t].shots++; event(head ? E_HEAD : E_SHOT, .6f + .4f * power);
}
static void do_shot(int i, float ax, float power) { shot_(i, ax, power, power); }
static void chip(int i, float ax) {      /* just over the keeper where he stands now, as fast as that can be, and down again under the bar or in front of the line. He is on his line: an easy ball for him */
    const Man *m = &P[i], *k = &P[(1 - TEAM(i)) * 11]; const float gy = FWD(TEAM(i)) * (HY + 2), gx = ax * (GW - 5), dx = gx - B.x, dy = gy - B.y, d = fmaxf(12, len2(dx, dy)), at = cl(((k->x - B.x) * dx + (k->y - B.y) * dy) / d, 10, d - 3), g = GRAVITY * CHIPG, z0 = B.z;
    const float v = cl(sqrtf(g * .5f * (d - at) / fmaxf(.02f, (CHIPZ - z0) / at - (CHIPB - z0) / d)), 55, CHIPV) * (1 + (.02f + .03f * (1 - m->shoot)) * gauss()), t = at / v, e = (.025f + .045f * (1 - m->shoot)) * gauss(), c = cosf(e), n = sinf(e);
    s_shotair = 0; s_shotd = d; kick(i, (dx * c - dy * n) / d * v, (dx * n + dy * c) / d * v, ((CHIPZ - z0) / t + g * t * .5f) * (1 + .03f * gauss()), 0); G.chip = 1; B.dip = CHIPG - 1;
    G.after = .45f; G.fresh = -1; G.lastshot = i; G.shotlive = 1; G.passer = -1; ST[TEAM(i)].shots++; event(E_SHOT, .2f); }
static void clear_(int i, float dx, float dy, float power) { const float l = fmaxf(.1f, len2(dx, dy)), v = 110 + 80 * power, e = .15f * gauss(); G.passer = -1; kick(i, (dx * cosf(e) - dy * sinf(e)) / l * v, (dx * sinf(e) + dy * cosf(e)) / l * v, 45 + 55 * power, 0); event(E_KICK, 1); }
static void finesse(int i, float ax, float power) {      /* placed and curled: it starts wide of the post and comes back in */
    const Man *m = &P[i]; const int t = TEAM(i); const float gy = FWD(t) * HY, gx = (ax < 0 ? -1 : 1) * (GW - 2.6f), d = fmaxf(8, len2(gx - B.x, gy - B.y)), v = (162 + 42 * power + 10 * m->shoot) * shot_v(i), T = d / v, zt = 2.7f + 9.3f * power, vz = (zt - B.z) / T + GRAVITY * T * .5f, spin = (gx > 0 ? 1 : -1) * (FWD(t) < 0 ? -1 : 1) * 1.5f; float a = atan2f(gy - B.y, gx - B.x);
    for (int k = 0; k < 4; k++) { Ball b = B; b.vx = cosf(a) * v; b.vy = sinf(a) * v; b.vz = vz; b.spin = spin; b.z = fmaxf(b.z, .1f); int n = 0; while ((gy - b.y) * FWD(t) > 0 && n++ < 90) ball_step(&b, 1 / 60.f); a += atan2f(gy - B.y, gx - B.x) - atan2f(b.y - B.y, b.x - B.x); }
    s_shotair = 0; s_shotd = d; const float e = (.016f + .040f * (1 - m->shoot)) * tired(i) * gauss() / MOD_[t].aim; kick(i, cosf(a + e) * v, sinf(a + e) * v, vz, spin); G.after = .45f; G.fresh = -1; G.lastshot = i; G.shotlive = 1; G.passer = -1; ST[t].shots++; event(E_SHOT, .4f); }
enum { S_LOW, S_HIGH, S_CHIP, S_FINE };
#define SIDESHOT 130
static void shoot(int i, float dx, float dy, float power, int how) {      /* a person's shot: at the goal if it is anywhere in front, else a long ball that way */
    const int t = TEAM(i); const float gx = -P[i].x, gy = FWD(t) * HY - P[i].y, d = len2(gx, gy); float l = len2(dx, dy); float ux = l > .1f ? dx / l : P[i].fx, uy = l > .1f ? dy / l : P[i].fy; const int pen = G.state == ST_TAKE && G.kind == K_PEN;
    const int side = d < SIDESHOT && fabsf(uy) < .3f;      /* the d-pad gives one direction at a time: near the goal, LEFT or RIGHT alone is that corner */
    if (!pen && !side && (d > 175 || ((gx * ux + gy * uy) / fmaxf(1, d) < .1f && !(d < 60 && uy * FWD(t) > .1f)))) {      /* close in, anything towards that end is a shot */ clear_(i, ux, uy, power); return; }
    float ax; if (l > .1f && fabsf(ux) > .3f) ax = ux > 0 ? .95f : -.95f; else { ax = uy * FWD(t) > .3f && !pen ? (P[i].x + ux / fmaxf(.3f, fabsf(uy)) * fabsf(gy)) / GW : 0; ax = cl(ax, -.9f, .9f); } if (how == S_LOW && MOD_[t].bend && !s_air && !pen) { how = S_FINE; power = .25f; } if (how == S_FINE) finesse(i, fabsf(ax) > .3f ? ax : P[(1 - t) * 11].x > 0 ? -1 : 1, power); else if (how == S_CHIP) chip(i, ax); else if (how == S_LOW) shot_(i, ax, .55f, 0); else shot_(i, ax, .45f + .5f * power, power); }
static void do_slide(int i, float dx, float dy) { Man *m = &P[i]; if (m->st != RUN || m->cool > 0) return; m->poke = 0; n_slide++; const float l = len2(dx, dy); if (l > .1f) { m->fx = dx / l; m->fy = dy / l; } m->st = SLIDE; m->t = 0; m->hot = 0; m->vx = m->fx * 100; m->vy = m->fy * 100; event(E_SLIDE, 1); }
/* ---- starting again */
static int nearest(int t, float x, float y, int not) { int b = -1; float bd = 1e9f; for (int i = t * 11 + 1; i < t * 11 + 11; i++) if (P[i].st != OFF && i != not) { const float d = len2(P[i].x - x, P[i].y - y); if (d < bd) { bd = d; b = i; } } return b; }
static void restart(int kind, int team, float x, float y) {
    G.kind = kind; G.team = team; G.ox = x; G.oy = y; G.state = ST_SETUP; G.t = 0; G.owner = -1; G.recv = -1; G.passer = -1; G.shotlive = 0; G.taken = 0; G.offside = 0; G.after = 0; G.charge[0] = G.charge[1] = 0; G.taker = kind == K_GOALKICK ? team * 11 : kind == K_KICKOFF ? team * 11 + 10 : nearest(team, x, y, -1);
    if (kind == K_PEN) { float b = -1; for (int i = team * 11 + 1; i < team * 11 + 11; i++) if (P[i].st != OFF && P[i].shoot + .001f * (i % 11) > b) { b = P[i].shoot + .001f * (i % 11); G.taker = i; } if (G.shootout) for (int k = 0, n = G.npk[team] % 10; k < 11; k++) { const int i = team * 11 + 10 - (n + k) % 10; if (P[i].st != OFF) { G.taker = i; break; } } }
    if (P[G.taker].st == OFF) G.taker = nearest(team, x, y, -1); if (!D_[team].cpu) G.ctl[team] = G.taker; for (int i = 0; i < NP; i++) { P[i].q = 0; if (P[i].st != OFF && P[i].st != DOWN) P[i].st = RUN; }
}
static void steal(int i, int o, float push);
static void foul(int by, int on) {
    if (MOD_[TEAM(by)].nofoul) { steal(by, on, 50); return; } G.offs = 0;
    const int t = TEAM(on); const float x = P[on].x, y = P[on].y; ST[1 - t].fouls++; G.foulman = by; const float deep = FWD(t) * y; const int box = deep > HY - BOXD && fabsf(x) < BOXW; const float r = rnd(); const int last = deep > 60 && fabsf(x) < 60 && !box; event(E_FOUL, 1);
    if (r < (last ? .10f : .02f)) { P[by].st = OFF; ST[1 - t].red++; event(E_RED, by); } else if (r < (box || last ? .6f : .3f)) { ST[1 - t].yellow++; if (P[by].yellow) { P[by].st = OFF; ST[1 - t].red++; event(E_RED, by); } else event(E_YELLOW, by); P[by].yellow = 1; }
    G.state = ST_DEAD; G.t = 0; G.kind = box ? K_PEN : K_FREE; G.team = t; G.ox = box ? 0 : x; G.oy = box ? FWD(t) * (HY - SPOT) : cl(y, -HY + 20, HY - 20); G.owner = -1; }
static void out_(int kind, int team, float x, float y) { G.state = ST_DEAD; G.t = 0; G.kind = kind; G.team = team; G.ox = x; G.oy = y; G.owner = -1; if (kind == K_CORNER) ST[team].corners++; event(E_OUT, kind); }
static void goal(int t) { G.score[t] += 1 + s_worth[t] + ((MOD_[t].air2 && s_shotair) || (MOD_[t].far2 && s_shotd > 100)); s_worth[t] = 0; G.state = ST_GOAL; G.t = 0; G.team = 1 - t; G.scorer = G.lastkick; G.own = G.lastkick >= 0 && TEAM(G.lastkick) != t; if (G.own && G.lastshot >= 0 && G.shotlive && TEAM(G.lastshot) == t) { G.scorer = G.lastshot; G.own = 0; } const int tip = G.own && s_tip >= 0 && TEAM(s_tip) == t; if (tip) { G.scorer = s_tip; G.own = 0; } s_tip = -1; if (G.shotlive || (!G.own && !(tip && KEEPER(G.lastkick)))) ST[t].target++; G.owner = -1; event(E_GOAL, t); }
/* ---- the ball and the men meet */
static int air_way(int i, float z, int want) {      /* the ball comes through the air at this height and he means to shoot: how */
    const Man *m = &P[i]; const int t = TEAM(i); const float gx = -m->x, gy = FWD(t) * HY - m->y, gl = fmaxf(1, len2(gx, gy)), face = (m->fx * gx + m->fy * gy) / gl, v = len2(m->vx, m->vy); if (gl > 105 || KEEPER(i)) return A_NONE;
    if (z > 5 && (want || (D_[t].cpu && face < -.45f && v < 32 && z < 14 && G.luck < .35f * m->skill))) return A_BIKE; if (z > 3.5f && z < 12 && v > 34 && (m->vx * gx + m->vy * gy) / (gl * v) > .45f && gl < 66) return A_STOOP; return z < 9.5f ? A_VOLLEY : A_HEAD; }
static int air_shot(int i, int q) {
    Man *m = &P[i]; const int how = m->st == STOOP ? A_STOOP : air_way(i, B.z, q == Q_FINE); if (!how) return 0; static const uint8_t ST_[5] = { RUN, JUMP, VOLLEY, BIKE, STOOP }; const float vx = m->vx, vy = m->vy; if (m->st != STOOP) m->t = 0; m->st = ST_[how]; m->wind = 0; s_air = how; n_air[how]++; if (B.z > 13) B.z = 13; shoot(i, m->mx, m->my, fmaxf(.2f, m->qpow), m->qpow > .25f ? S_HIGH : S_LOW); s_air = 0; m->cool = .5f; if (how == A_BIKE) { m->fx = -m->fx; m->fy = -m->fy; m->vx *= .3f; m->vy *= .3f; } else if (how == A_STOOP) { m->vx = vx * 1.15f; m->vy = vy * 1.15f; }
    if (!D_[TEAM(i)].cpu) { s_airsay = how; s_airt = 1.3f; } return 1; }
static void air_ready(void) {      /* he sees it coming and swings: the picture starts a moment before the ball is there */
    for (int i = 0; i < NP; i++) { Man *m = &P[i]; m->wind = 0; if (G.owner >= 0 || m->st != RUN || (m->q != Q_SHOT && m->q != Q_FINE) || m->cool > 0) continue; Ball b = B; for (int k = 0; k < 3; k++) { ball_step(&b, .05f); const float d = len2(m->x + m->vx * .05f * (k + 1) - b.x, m->y + m->vy * .05f * (k + 1) - b.y); if (d < 5.5f && b.z > 3 && b.z < 17) { m->wind = (uint8_t)air_way(i, b.z, m->q == Q_FINE); break; } }
        if (m->wind || m->q == Q_FINE || KEEPER(i) || G.shootout) continue; const float gx = -m->x, gy = FWD(TEAM(i)) * HY - m->y, gl = fmaxf(1, len2(gx, gy)); if (gl > 75) continue;      /* the ball is going past in front of him: he throws himself at it */
        b = B; float bd = 1e9f, bx = 0, by = 0, bz = 0; int bk = 0; for (int k = 1; k <= 8; k++) { ball_step(&b, .04f); const float d = len2(m->x + m->vx * .04f * k - b.x, m->y + m->vy * .04f * k - b.y); if (d < bd) { bd = d; bk = k; bx = b.x; by = b.y; bz = b.z; } }
        const float dx = bx - m->x, dy = by - m->y, dl = fmaxf(1, len2(dx, dy)); if (bk < 2 || bk > 7 || bd < 5.4f || bz < 2.5f || bz > 13 || dl > 24 || (dx * gx + dy * gy) / (dl * gl) < .35f) continue;
        const float v = cl((dl - 4) / (.04f * bk), 45, 85); m->st = STOOP; m->t = 0; m->hot = 0; m->fx = dx / dl; m->fy = dy / dl; m->vx = m->fx * v; m->vy = m->fy * v; } }
/* a keeper's dive: dk 0 along the ground, 1 at half height, 2 up into the corner, 3 straight up; his hands are at dh after dT seconds. What is drawn is what stops the ball */
static const float HANDH[4] = { 1.2f, 4.2f, 10.8f, 13.8f }, HANDX[4] = { 8, 7.5f, 6.5f, 0 };
static float hand_h(const Man *m) { const float s = m->t / m->dT; if (s < 1) return 5 + (m->dh - 5) * (1 - (1 - s) * (1 - s)); const float a = m->t - m->dT; return fmaxf(m->dk == 3 ? 5 : 1.2f, m->dh - 75 * a * a - 6 * a); }
static void dive_(int i, float dx, float z, float T, float v) { Man *m = &P[i]; m->st = DIVE; m->t = 0; m->fy = 0; m->dT = fmaxf(.07f, T); m->dh = cl(z, 1.2f, fminf(19, 6 + KRISE * m->dT)); m->dk = fabsf(dx) < 5 ? 3 : m->dh < 3 ? 0 : m->dh < 8 ? 1 : 2; if (m->dk == 3) { m->fx = 0; m->fy = FWD(TEAM(i)); m->vx = cl(dx / m->dT, -25, 25); } else { m->fx = dx > 0 ? 1 : -1; m->vx = cl((dx - m->fx * HANDX[m->dk] * .8f) / m->dT, -v, v); if (m->vx * m->fx < 12) m->vx = m->fx * 12; } }
static float gk_gap(const Man *m) {      /* how far the ball is from the nearest part of him, from the feet to the hands */
    float ax = 0, az = 1.5f, bx = 0, bz = 12.5f; if (m->st == DIVE) { const float h = hand_h(m); if (m->dk == 3) { az = fmaxf(1.5f, h - 13); bz = h; } else { ax = -m->fx * 4; az = m->dk == 2 ? fmaxf(1.2f, h - 7) : h; bx = m->fx * HANDX[m->dk]; bz = h; } }
    const float px = B.x - m->x - ax, pz = B.z + 1.5f - az, ux = bx - ax, uz = bz - az, k = cl((px * ux + pz * uz) / fmaxf(.1f, ux * ux + uz * uz), 0, 1), ex = px - ux * k, ez = pz - uz * k, ey = B.y - m->y; return sqrtf(ex * ex + ez * ez + ey * ey * .7f); }
static int n_shut, n_shutheld, n_shuton;      /* shots that hit a man in the way, those he brought under control, those that still went on towards the goal */
KNOB(BLOCKP, .8f);      /* how often a hard shot comes off him */
static int off_body(int i, float v) {      /* a shot hits a man who did not mean to play it: it comes off him, more often the harder it is and the less gifted he is. Full on it comes back, at the edge it only changes its way */
    Man *m = &P[i]; n_shut++; if (rnd() > BLOCKP * cl((v - 85) / 80, 0, 1) * (1.2f - .7f * cl(m->skill, 0, 1.1f))) { n_shutheld++; return 0; }
    float nx = B.x - m->x, ny = B.y - m->y, l = len2(nx, ny); if (l < .1f) { nx = -B.vx; ny = -B.vy; l = v; } nx /= l; ny /= l; const float a = .35f * gauss(), c = cosf(a), z = sinf(a), x = nx * c - ny * z, y = nx * z + ny * c, in = B.vx * x + B.vy * y, keep = .45f + .3f * rnd();      /* a leg is not a flat wall */
    if (in < 0) { B.vx -= 1.45f * in * x; B.vy -= 1.45f * in * y; } B.vx *= keep; B.vy *= keep; B.vz = B.z > 9 ? 10 + 30 * rnd() : rnd() < .45f ? 22 + 45 * rnd() : 6; B.spin = 0; B.dip = 0; s_fireb = 0;
    const int t = TEAM(G.lastshot), on = B.vy * FWD(t) > 45; n_shuton += on; m->cool = .3f; m->vx *= .5f; m->vy *= .5f; G.last = i; G.passer = -1; G.recv = -1; G.offside = 0; if (on) { G.kicked = 0; Man *k = &P[(1 - t) * 11]; if (k->st == RUN) k->mark = -1; } else { G.shotlive = 0; G.lastkick = i; } event(E_TOUCH, 1); return 1; }      /* on target still: the keeper has to read it again */
static int going_in(int t) {      /* the ball as it flies now: a goal for team t? */
    Path p; path_of(B, &p); for (int k = 0; k < PN; k++) if (FWD(t) * p.y[k] >= HY) { float x = p.x[k], z = p.z[k]; if (k) { const float w = cl((HY - FWD(t) * p.y[k - 1]) / fmaxf(.1f, FWD(t) * (p.y[k] - p.y[k - 1])), 0, 1); x = p.x[k - 1] + (x - p.x[k - 1]) * w; z = p.z[k - 1] + (z - p.z[k - 1]) * w; } return fabsf(x) < GW && z < GH; } return 0; }
static void touch(int i) {
    if (offside_hit(i)) return;
    if (G.shotlive && G.lastshot >= 0 && TEAM(G.lastshot) != TEAM(i)) s_tip = going_in(TEAM(G.lastshot)) ? G.lastshot : -1;
    Man *m = &P[i]; const int t = TEAM(i); const float v = len2(B.vx, B.vy); const int high = B.z > 9; if (s_fireb && v > 90 && t != TEAM(G.last)) { if (m->st != DIVE) { m->st = DOWN; m->t = 0; } m->cool = .7f; event(E_SAVE, 1); return; }      /* a burning ball goes through anybody */
    if (KEEPER(i) && fabsf(m->x) < BOXW && FWD(t) * m->y < -HY + BOXD) {      /* hands */
        G.offside = 0; const int shot = G.shotlive && TEAM(G.lastshot) != t; const float pc = .95f - fmaxf(0, v - 110) / 190 - (m->st == DIVE ? .16f : 0) + .1f * m->skill; if (shot && TEAM(G.lastshot) != t) { ST[1 - t].target++; ST[t].saves++; event(E_SAVE, v / 250); } if (m->st != DIVE && B.z > 10.5f) { dive_(i, 0, B.z, .07f, 0); m->t = .06f; } if (rnd() < pc) { B.vx = B.vy = B.vz = 0; owner_set(i); G.hold = .001f; return; }
        if (shot && B.z > 11 && rnd() < .65f) { B.vx *= .5f; B.vy = -FWD(t) * 48; B.vz = 105; G.last = G.lastkick = i; m->cool = .5f; G.shotlive = 0; G.passer = -1; return; }      /* tipped over the bar */
        const float side = B.x > m->x ? 1 : -1; B.vx = side * (45 + 60 * rnd()); B.vy = FWD(t) * (rnd() < .4f ? -30 : 50 * rnd()); B.vz = 25 + 40 * rnd(); G.last = G.lastkick = i; m->cool = .5f; G.shotlive = 0; G.passer = -1; return; }
    if (m->q) { const int q = m->q; m->q = 0; if (len2(m->ax, m->ay) > .1f) { m->mx = m->ax; m->my = m->ay; } m->ax = m->ay = 0; n_first++; G.last = i; if (G.passer >= 0 && TEAM(G.passer) == t) ST[t].good++; if ((q == Q_SHOT || q == Q_FINE) && B.z > 3 && !G.shootout && air_shot(i, q)) return; if (high || B.z > 5) { m->st = JUMP; m->t = 0; } if (q == Q_SHOT || q >= Q_CHIP) { shoot(i, m->mx, m->my, m->qpow, q == Q_FINE ? S_FINE : q == Q_CHIP ? S_CHIP : m->qpow > .25f ? S_HIGH : S_LOW); return; } if (high) { const float k = .8f; float x, y; const int j = pick(i, m->mx || m->my ? m->mx : m->fx, m->mx || m->my ? m->my : m->fy, Q_PASS, &x, &y); if (j >= 0 && len2(x - m->x, y - m->y) < 90) { const float dx = x - B.x, dy = y - B.y; kick(i, dx * k * 1.1f, dy * k * 1.1f, 5, 0); G.recv = j; G.passer = i; if (!D_[t].cpu) G.ctl[t] = j; } else kick(i, m->fx * 85, m->fy * 85, 15, 0); event(E_HEAD, .6f); return; } do_pass(i, m->mx, m->my, q); return; }
    if (G.kind == K_THROW && G.passer >= 0 && TEAM(G.passer) == t && i != G.taker && G.kicked < 1.4f && !m->q && B.z < 17) { const float in = G.ox > 0 ? -1 : 1; if (in * m->fx < 0) { m->fx = in; m->fy = 0; } m->vx *= .4f; m->vy *= .4f; B.z = 0; B.vx = B.vy = B.vz = 0; owner_set(i); event(E_TOUCH, .6f); return; }      /* a throw is taken on the chest */
    if (G.shotlive && !KEEPER(i) && !G.shootout && G.lastkick != i && off_body(i, v)) { if (high) { m->st = JUMP; m->t = 0; } return; }
    if (high) { m->st = JUMP; m->t = 0; G.last = G.lastkick = i; m->cool = .15f; B.vx = m->fx * 30; B.vy = m->fy * 30; B.vz = -10; event(E_HEAD, .5f); return; }      /* down to its own feet */
    if (v > 150 && rnd() < (v - 150) / 130 * (1.1f - m->skill)) { B.vx = B.vx * .22f + 40 * gauss() * .5f; B.vy = B.vy * .22f + 40 * gauss() * .5f; B.vz = 12; if (G.lastkick < 0 || TEAM(i) != TEAM(G.lastkick)) G.passer = -1; G.last = G.lastkick = i; m->cool = .22f; event(E_TOUCH, 1); return; }      /* too hard: it jumps off the foot */
    B.z = 0; owner_set(i); event(E_TOUCH, .5f); }
static float s_won[2];      /* just won the ball: a press of A a moment too late is not a pass */
static void steal(int i, int o, float push) {      /* i takes the ball from o */
    s_steals[TEAM(i)]++; s_won[TEAM(i)] = .22f; G.passer = -1; P[o].cool = .55f; if (MOD_[TEAM(i)].trip) { P[o].st = DOWN; P[o].t = 0; } P[o].vx *= .4f; P[o].vy *= .4f; event(E_TACKLE, 1); G.shotlive = 0; if (push > 0) { G.owner = -1; G.last = G.lastkick = i; B.vx = P[i].fx * push + 20 * gauss(); B.vy = P[i].fy * push + 20 * gauss(); B.vz = 8; } else owner_set(i); }
static void poke_meets(int i, int o); static int t_open(const Man *m);
static void meet(float dt) {
    const int o = G.owner;
    if (o >= 0) {      /* the ball at somebody's feet: opponents reach for it */
        Man *m = &P[o]; if ((KEEPER(o) && G.hold > 0) || s_ghost[TEAM(o)] > 0 || s_size[o] > 1.95f) return;
        for (int i = (1 - TEAM(o)) * 11; i < (1 - TEAM(o)) * 11 + 11; i++) { Man *q = &P[i]; if (q->st == OFF || q->cool > 0) continue; const float db = len2(q->x - B.x, q->y - B.y), dm = len2(q->x - m->x, q->y - m->y);
            if (q->st == SLIDE) { const float fx = q->x + q->fx * 5, fy = q->y + q->fy * 5, d = fminf(db, len2(fx - B.x, fy - B.y)); if (d < 5.5f) { q->hot = 1; if (dm < 7) { m->st = DOWN; m->t = 0; } steal(i, o, 60 + 40 * rnd()); return; } if (!q->hot && fminf(dm, len2(fx - m->x, fy - m->y)) < 4) { const float behind = q->fx * m->fx + q->fy * m->fy; m->st = DOWN; m->t = 0; q->hot = 1; if (behind > .1f || rnd() < .4f) { foul(i, o); return; } steal(i, o, 50); return; } continue; }
            if (q->st != RUN) continue; if (q->fool > 0) continue; if (dm < 8) m->jos = .12f; if (q->poke > 0) { const float fx = q->x + q->fx * 5, fy = q->y + q->fy * 4.4f; if (!q->poked && fminf(db, len2(fx - B.x, fy - B.y)) < (D_[TEAM(i)].cpu ? 5.6f : HREACH)) { poke_meets(i, o); return; } continue; } if (KEEPER(i) && db < 7 && !(m->trick && !t_open(m))) { steal(i, o, 0); G.hold = FWD(1 - TEAM(o)) * q->y < -HY + BOXD && fabsf(q->x) < BOXW ? .001f : 0; return; }
            if (db < 5.2f) { const float face = -(q->fx * m->fx + q->fy * m->fy); float r = (4.2f + 4.f * q->tackle - 3.f * m->skill) * (.75f + .5f * face) * (m->sprint ? 1.4f : 1) * (m->trick ? t_open(m) ? 1 : .1f : 1) * (db < dm ? 1.5f : .7f); if (D_[TEAM(i)].cpu) r *= .15f + .20f * D_[TEAM(i)].level; r *= 1 - MOD_[TEAM(o)].glue; if (rnd() < r * NIP * dt) { steal(i, o, rnd() < .35f ? 45 : 0); return; } } }
        return; }
    int b = -1; float bd = 1e9f; for (int i = 0; i < NP; i++) { const Man *m = &P[i]; if (m->st == OFF || m->st == DOWN || m->cool > 0) continue; const int gk = KEEPER(i) && fabsf(m->x) < BOXW && FWD(TEAM(i)) * m->y < -HY + BOXD; const float r = gk ? KREACH * (s_gift[i] == 3 ? 1.2f : 1) * MOD_[TEAM(i)].reach * s_size[i] : m->st == SLIDE || m->st == STOOP ? 7 : 5.4f, top = gk ? G.chip && HY - fabsf(m->y) > 9 ? CHIPR : 19 : 17;      /* a chip goes over a keeper who has come out */
        if (B.z > top) continue; if ((m->q == Q_SHOT || m->q == Q_FINE) && !gk && B.z > 3 && m->st == RUN) { const float dx = m->x - B.x, dy = m->y - B.y; if (len2(dx, dy) > 2 && (B.vx - m->vx) * dx + (B.vy - m->vy) * dy > 0) continue; }      /* he waits until it is right in front of him */
        if (gk && G.shotlive && TEAM(G.lastshot) != TEAM(i)) { if (G.kicked < .19f && G.luck > .15f && fabsf(m->x - B.x) > 2.6f) continue; }      /* too quick for him: only what hits him stays out */
        float d = len2(m->x + (m->st == SLIDE || m->st == STOOP ? m->fx * 4 : 0) - B.x, m->y + (m->st == STOOP ? m->fy * 4 : 0) - B.y); if (gk) d = gk_gap(m); if (d < r && d - (gk ? 3 : 0) < bd) { bd = d - (gk ? 3 : 0); b = i; } }
    if (b >= 0) { if (P[b].st == SLIDE) { if (offside_hit(b)) return; P[b].hot = 1; G.last = G.lastkick = b; P[b].cool = .3f; G.passer = -1; if (P[b].q == Q_SHOT) { P[b].q = 0; shoot(b, P[b].mx, P[b].my, .4f, S_LOW); } else { B.vx = P[b].fx * 70; B.vy = P[b].fy * 70; B.vz = 10; } event(E_TACKLE, .7f); } else touch(b); }
}
static int shoe_(int s) { return G.shotlive && G.lastshot >= 0 && MOD_[TEAM(G.lastshot)].horseshoe && FWD(TEAM(G.lastshot)) == s; }      /* the lucky horseshoe: off the post and in */
static void posts(const Ball *w) {      /* the frame of the goal */
    for (int s = -1; s <= 1; s += 2) { const float gy = s * HY; if ((w->y - gy) * (B.y - gy) > 0 || w->y == B.y) continue; const float k = (gy - w->y) / (B.y - w->y), x = w->x + (B.x - w->x) * k, z = w->z + (B.z - w->z) * k; const float dp = fabsf(fabsf(x) - GW);
        if (shoe_(s) && z < GH + 2 && dp < 2.4f) { B.x = (x > 0 ? 1 : -1) * (GW - 4); B.vx *= -.3f; B.z = fminf(B.z, GH - 3); event(E_POST, 1); return; } if (z < GH + 1.5f && dp < 1.7f) { B.x = x; B.y = gy - s * 1.5f; B.vy *= -.6f; B.vx = (fabsf(x) > GW ? 1 : -1) * (x > 0 ? 1 : -1) * 40 + B.vx * .4f; G.lastkick = G.lastkick; event(E_POST, 1); return; } if (fabsf(x) < GW && fabsf(z - GH) < 1.4f && shoe_(s)) { B.z = GH - 4; B.vz = -30; event(E_POST, 1); return; } if (fabsf(x) < GW && fabsf(z - GH) < 1.4f) { B.y = gy - s * 1.5f; B.vy *= -.55f; B.vz = z > GH ? 30 : -20; event(E_POST, 1); return; } } }
static void net(void) {      /* a ball in the goal stays there */
    const float s = B.y > 0 ? 1 : -1, d = s * B.y - HY; if (d < 0) return; if (fabsf(B.x) > GW - 1.5f) { B.x = (B.x > 0 ? 1 : -1) * (GW - 1.5f); B.vx *= -.1f; } if (d > 9) { B.y = s * (HY + 9); B.vy *= -.06f; B.vx *= .4f; } if (B.z > GH - 1) { B.z = GH - 1; B.vz = fminf(B.vz, 0); } }
static void ball_rules(void) {
    const int t = G.last >= 0 ? TEAM(G.last) : 0; if (W.cage && !(fabsf(B.x) < GW && B.z < GH && fabsf(B.y) > HY)) {      /* boards all round */
        if (fabsf(B.x) > HX) { B.x = B.x > 0 ? HX : -HX; if (G.owner < 0 && B.vx * B.x > 0) { if (fabsf(B.vx) > 30) event(E_BOUNCE, 1); B.vx *= -.72f; } } if (fabsf(B.y) > HY) { B.y = B.y > 0 ? HY : -HY; if (G.owner < 0 && B.vy * B.y > 0) { if (fabsf(B.vy) > 30) event(E_BOUNCE, 1); B.vy *= -.72f; G.shotlive = 0; } } return; }
    if (fabsf(B.y) > HY + 1.5f) { const int up = B.y < 0, side = up ? 0 : 1;      /* side: who attacks this end */
        if (fabsf(B.x) < GW && B.z < GH) { event(E_NET, 1); goal(side); return; } if (G.shotlive && fabsf(B.x) < GW + 14 && B.z < GH + 16) event(E_NEAR, 1);
        if (t == side) out_(K_GOALKICK, 1 - side, B.x < 0 ? -12 : 12, (up ? -1 : 1) * (HY - SIXD)); else out_(K_CORNER, side, (B.x < 0 ? -1 : 1) * (HX - 1), (up ? -1 : 1) * (HY - 1)); return; }
    if (fabsf(B.x) > HX + 1.5f) out_(K_THROW, 1 - t, (B.x < 0 ? -1 : 1) * HX, cl(B.y, -HY + 6, HY - 6)); }
#include "skills.inc"
static int do_tackle(int i, float dx, float dy) {      /* standing up: a quick step and a foot in. meet() settles it when the foot gets to the ball */
    Man *m = &P[i]; if (m->st != RUN || m->cool > 0 || m->poke > 0 || m->fool > 0 || G.owner == i) return 0; const Man *q = G.owner >= 0 ? &P[G.owner] : 0; const float w = q ? .10f : .06f, bx = B.x + (q ? q->vx : B.vx) * w - m->x, by = B.y + (q ? q->vy : B.vy) * w - m->y, d = fmaxf(1, len2(bx, by));
    if (d < 34) { m->fx = bx / d; m->fy = by / d; } else if (len2(dx, dy) > .1f) { m->fx = dx; m->fy = dy; } m->poke = POKET; m->poked = 0; m->sprint = 0; n_poke++; return 1; }
static void poke_meets(int i, int o) {      /* the foot is at the ball: he wins it, knocks it loose, or is beaten */
    Man *m = &P[i]; const Man *q = &P[o]; m->poked = 1; const float behind = m->fx * q->fx + m->fy * q->fy; const Side *s = &D_[TEAM(i)]; const float p = (POKEP + .4f * (m->tackle - q->skill) + (s->cpu ? .05f * (s->level - 3) : HPOKE) + MOD_[TEAM(i)].poke - MOD_[TEAM(o)].glue * .5f) * (q->trick && !t_open(q) ? .15f : 1) * (behind > .5f ? .6f : 1);
    if (rnd() < p) { n_won++; const float r = rnd(); steal(i, o, r < .22f ? 45 : 0); m->poke = .10f; m->cool = r < .22f ? .1f : 0; return; } if (behind > .6f && rnd() < .12f) { P[o].st = DOWN; P[o].t = 0; foul(i, o); return; } m->poke = 0; m->fool = s->cpu ? .30f : .16f; m->cool = s->cpu ? .42f : .18f; event(E_TACKLE, .4f); }
/* ---- moving */
static void man_step(int i, float dt) {
    Man *m = &P[i]; if (m->st == OFF) { const float s = m->x < 0 ? -1 : 1; if (fabsf(m->x) < HX + 40) { m->fx = s; m->fy = 0; m->x += s * 40 * dt; m->step += 40 * dt; } return; } m->t += dt; if (m->cool > 0) m->cool -= dt; if (m->tcool > 0) m->tcool -= dt; if (m->jos > 0) m->jos -= dt; if (m->fool > 0) m->fool -= dt; if (m->trick && (G.owner != i || m->st != RUN || (m->trt += dt) >= SK[m->trick].len)) { const int keep = SK[m->trick].face == 2; m->trick = 0; m->tcool = .30f; if (G.owner == i && !keep) { m->fx = m->qx; m->fy = m->qy; } } if (m->kick > 0) m->kick -= dt; if (m->q && (m->qt -= dt) <= 0) m->q = 0;
    float wx = 0, wy = 0, acc = KEEPER(i) ? 260 : ACC;
    switch (m->st) {
    case SLIDE: if (m->t > .36f) acc = 330; else acc = 0; if (m->t > .62f) { m->st = DOWN; m->t = .15f; } wx = wy = 0; break;
    case DOWN: acc = 260; if (m->t > (MOD_[TEAM(i)].up ? .3f : .62f)) { m->st = RUN; m->cool = fmaxf(m->cool, 0); } break;
    case DIVE: acc = m->t > .3f ? 260 : 0; if (m->t > .85f) m->st = RUN; break;
    case CHEER: wx = m->mx * 40; wy = m->my * 40; break;
    case VOLLEY: acc = 90; if (m->t > .34f) m->st = RUN; break;
    case BIKE: acc = 30; if (m->t > .46f) { m->st = DOWN; m->t = .12f; } break;
    case STOOP: acc = m->t < .30f ? 0 : 260; if (m->t > .42f) { m->st = DOWN; m->t = .14f; } break;
    case JUMP: acc = 60; wx = m->vx; wy = m->vy; if (m->t > .32f) m->st = RUN; break;
    default: if (m->trick) { trick_move(i, &wx, &wy); acc = 900; break; }
        if (m->poke > 0) { m->poke -= dt; const int cpu = D_[TEAM(i)].cpu; { const float bx = B.x + B.vx * .05f - m->x, by = B.y + B.vy * .05f - m->y, d = len2(bx, by); if (d < 30 && d > 1 && !m->poked) { const float a = 1 - expf(-dt * (cpu ? 5 : 16)); float fx = m->fx + (bx / d - m->fx) * a, fy = m->fy + (by / d - m->fy) * a; const float w = fmaxf(.1f, len2(fx, fy)); m->fx = fx / w; m->fy = fy / w; } } const float s = m->poke > POKET * .4f ? cpu ? 92 : HRUN : 40; wx = m->fx * s; wy = m->fy * s; acc = 800; if (m->poke <= 0 && !m->poked) { m->fool = D_[TEAM(i)].cpu ? .16f : .05f; m->cool = D_[TEAM(i)].cpu ? .26f : .08f; } break; }
        if (m->fool > 0) { wx = m->vx * .8f; wy = m->vy * .8f; acc = 70; break; }
        { float l = len2(m->mx, m->my), v = top_speed(i); if (l > 1) { m->mx /= l; m->my /= l; l = 1; } if (m->sprint && l > .5f && m->stam > .02f) { v *= 1.27f; m->stam -= dt * (.20f - .06f * m->pace) * MOD_[TEAM(i)].stam; } else m->stam = fminf(1, m->stam + dt * .11f); if (G.owner == i) { v *= m->jos > 0 ? .84f : .9f;      /* a man at his shoulder slows him */
            acc = ACCB + 60 * m->skill; } if (G.state == ST_SETUP || G.state == ST_DEAD) v *= 1.45f; wx = m->mx * v; wy = m->my * v;
        const int face = m->face; m->face = 0; if (l > .1f && !(face && G.owner != i)) { const float a = 1 - expf(-dt * (G.owner == i ? 13 : 16)); float fx = m->fx + (m->mx / l - m->fx) * a, fy = m->fy + (m->my / l - m->fy) * a; const float q = len2(fx, fy); if (q < .2f) { fx = -m->fy; fy = m->fx; } else { fx /= q; fy /= q; } m->fx = fx; m->fy = fy; } else if (G.owner != i) { const float bx = B.x - m->x, by = B.y - m->y, q = fmaxf(1, len2(bx, by)), a = 1 - expf(-dt * 7); float fx = m->fx + (bx / q - m->fx) * a, fy = m->fy + (by / q - m->fy) * a; const float w = len2(fx, fy); if (w > .2f) { m->fx = fx / w; m->fy = fy / w; } else { m->fx = -m->fy; m->fy = m->fx; } } } }
    { float dx = wx - m->vx, dy = wy - m->vy; const float d = len2(dx, dy), a = acc * (m->st == RUN ? W.grip : 1) * dt; if (d > a && d > 0) { dx *= a / d; dy *= a / d; } m->vx += dx; m->vy += dy; } m->x += m->vx * dt; m->y += m->vy * dt; m->step += len2(m->vx, m->vy) * dt; m->x = cl(m->x, -HX - 13, HX + 13); m->y = cl(m->y, -HY - 11, HY + 11); if (W.cage) { m->x = cl(m->x, -HX + 2, HX - 2); if (!KEEPER(i)) m->y = cl(m->y, -HY + 2, HY - 2); } if (G.owner == i && KEEPER(i) && G.hold > 0) { const float f = FWD(TEAM(i)); m->x = cl(m->x, -BOXW + 4, BOXW - 4); m->y = f * cl(f * m->y, -HY + 5, -HY + BOXD - 4); }      /* the ball in his hands: he stays in his box, in front of the line */
}
static void apart(void) { if (G.owner >= 0 && KEEPER(G.owner) && G.hold > 0) for (int i = (1 - TEAM(G.owner)) * 11; i < (1 - TEAM(G.owner)) * 11 + 11; i++) if (P[i].st != OFF) { const float dx = P[i].x - P[G.owner].x, dy = P[i].y - P[G.owner].y, d = len2(dx, dy); if (d < 24 && d > .1f) { P[i].x += dx / d * fminf(1.2f, 24 - d); P[i].y += dy / d * fminf(1.2f, 24 - d); } }      /* the keeper has it: give him room */
    for (int i = 0; i < NP; i++) if (P[i].st != OFF) for (int j = i + 1; j < NP; j++) if (P[j].st != OFF) { const float dx = P[j].x - P[i].x, dy = P[j].y - P[i].y; if (fabsf(dx) > 6 || fabsf(dy) > 5) continue; const float d = len2(dx, dy); if (d < 5 && d > .01f) { const float k = (5 - d) * .25f / d; P[i].x -= dx * k; P[i].y -= dy * k; P[j].x += dx * k; P[j].y += dy * k; } } }
static void dribble(float dt) {      /* the ball runs a little ahead of the feet, further at a sprint */
    const int o = G.owner; Man *m = &P[o]; if (KEEPER(o) && G.hold > 0 && m->st == DIVE) { G.hold += dt * .3f; const float w = fminf(1, dt * 9), hz = fmaxf(0, hand_h(m) - 1); B.x += m->vx * dt; B.x += (m->x + m->fx * HANDX[m->dk] - B.x) * w; B.y = m->y + .3f; B.z = fminf(B.z + (hz - B.z) * w, fmaxf(hz, B.z - 60 * dt)); B.vx = m->vx; B.vy = m->vy; return; } if (KEEPER(o) && G.hold > 0) { G.hold += dt; B.x = m->x + m->fx * 3; B.y = m->y + m->fy * 2 + .5f; B.z = 5; B.vx = m->vx; B.vy = m->vy; return; }
    if (m->trick) { float x, y, z; const float bx = B.x, by = B.y, a = 1 - expf(-dt * 26); trick_ball(m, &x, &y, &z); B.x += (x - B.x) * a; B.y += (y - B.y) * a; B.z = z; B.vx = (B.x - bx) / fmaxf(dt, .001f); B.vy = (B.y - by) / fmaxf(dt, .001f); return; }
    const float v = len2(m->vx, m->vy), lead = 4.2f + v * .035f + (m->sprint && v > 45 ? 3.2f : 0) + 1.3f * sinf(m->step * .55f) * (v > 10), tx = m->x + m->fx * lead, ty = m->y + m->fy * lead * .85f, a = 1 - expf(-dt * (m->sprint ? 10 : 15)); const float x = B.x, y = B.y; B.x += (tx - B.x) * a; B.y += (ty - B.y) * a; B.z = 0; B.vx = (B.x - x) / fmaxf(dt, .001f); B.vy = (B.y - y) / fmaxf(dt, .001f); if (len2(B.x - m->x, B.y - m->y) > 24) { G.owner = -1; G.lastkick = o; } }
