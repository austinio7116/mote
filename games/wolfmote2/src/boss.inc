/* The four bosses.  Each has a room of its own (made in gen_try), shows every blow before it falls, leaves a place that is safe, and is open for a moment afterwards:
   then shots hurt it three times as much.  At half its health it changes and fights in another way.
     the Stag       lowers its head and charges in a straight line; it runs into the stone and is dazed.  Then it also fires the gun on its back at the place that lights up.
     the Hangman    throws a weight on a chain, in a line; stands bound to it until it is hauled back.  Then its chains sweep round, short and long in turn.
     the Choirmaster lights its guns from one side to the other and fires them in that order; then it must draw breath.  Then it runs at you and throws fire where the floor glows.
     the Surgeon    keeps to the walls: its lamp stops on you, then it shoots there; or it comes out with the saw, which sticks in the floor.  Then it runs and leaps. */
enum { BK_HANG, BK_CHOIR, BK_SURG, BK_STAG };
static const uint8_t BFLOOR[8] = { 0, BK_STAG + 1, 0, BK_HANG + 1, 0, BK_CHOIR + 1, 0, BK_SURG + 1 };
static const char *const BNAME[4] = { "THE HANGMAN", "THE CHOIRMASTER", "THE SURGEON", "THE STAG" };
static const int BHP[4] = { 2700, 4500, 5500, 2900 };      /* against the chain gun; less against somebody with weaker guns */
enum { A_WAIT, A_COMES, A_WALK, A_WARN, A_GO, A_OPEN, A_WARN2, A_GO2, A_CHANGE, A_BACK };
static struct { int k, i, on, act, n, form, open, face, hit, max, shots, order, lock; float t, len, dx, dz, gx, gz, a, r, sx, sz, shake, y, wx, wz, inv, snd, prev; } B;
typedef struct { float x, z, dx, dz, t; uint8_t kind, live; } Bolt;      /* 0 a bolt of fire along the floor, 1 a ball that comes down after t, 2 fire that breaks out of the floor after t */
static Bolt bolt[14];
/* ---------------------------------------------------------------- the picture: one place in memory for the frame it shows, in the room of three large frames of the others */
#include "bosses.h"
static const Ef *const BF[4] = { bf0, bf1, bf2, bf3 }; static const uint32_t *const BP_[4] = { bp0, bp1, bp2, bp3 };
#define BU .0102f      /* the size of one drawn pixel in the world */
static struct { const Ef *k; Fr fr; Sp sp; } g_bc; static uint8_t *g_bt; static Fr bt_fr[3]; static const Sp bt_sp[3] = { { &bt_fr[0], bp4, 1, 208, 132, 0 }, { &bt_fr[1], bp4, 1, 104, 66, 0 }, { &bt_fr[2], bp4, 1, 104, 66, 0 } };
static void boss_things(void) { int n = 0; for (int i = 0; i < 3; i++) n += bf4[i].w * bf4[i].h; g_bt = mote->alloc(n); n = 0; for (int i = 0; i < 3; i++) { const Ef *q = &bf4[i]; lz(g_bt + n, q->d, q->w * q->h, q->h, &bo4a); bt_fr[i] = (Fr){ { g_bt + n, 0, 0 }, q->x, q->y, q->w, q->h }; n += q->w * q->h; } }
static const Sp *boss_cell(int f, float k) {
    static const uint8_t H_[5] = { 132, 66, 47, 33, 24 }, W_[5] = { 208, 104, 74, 52, 38 }; int l = k > .70f ? 0 : k > .42f ? 1 : k > .30f ? 2 : k > .21f ? 3 : 4; const Ef *q = &BF[B.k][f * 5 + l]; if (g_bc.k == q) return &g_bc.sp;
    for (int i = 0; i < g_res; i++) g_es[i].k = 0; static const Od *const OD[2][4] = { { &bo0a, &bo1a, &bo2a, &bo3a }, { &bo0b, &bo1b, &bo2b, &bo3b } }; lz(g_eb, q->d, q->w * q->h, q->h, OD[l > 0][B.k]); g_bc.k = q; g_bc.fr = (Fr){ { g_eb, 0, 0 }, q->x, q->y, q->w, q->h }; g_bc.sp = (Sp){ &g_bc.fr, BP_[B.k], 1, W_[l], H_[l], 0 }; return &g_bc.sp;
}
static float b_warn(float s) { static const float K[3] = { 1.25f, 1, .85f }; s *= K[g_diff]; return s < .47f ? .47f : s; }
static void b_act(int a, float len) { B.act = a; B.t = 0; B.len = len; B.hit = 0; B.shots = 0; B.open = a == A_OPEN; B.prev = 0; }
static int b_inside(float x, float z, float m) { return x > g_ar.x + m && z > g_ar.z + m && x < g_ar.x + g_ar.w - m && z < g_ar.z + g_ar.h - m; }
static int b_pillar(float x, float z, float r) { for (int i = 0; i < g_nsc; i++) if (prop_tall(g_sc[i].type)) { float a = g_sc[i].x - x, b = g_sc[i].z - z; if (a * a + b * b < (r + .3f) * (r + .3f)) return 1; } return 0; }
static int b_free(float x, float z) { return b_inside(x, z, .72f) && !b_pillar(x, z, .42f); }
static int b_go(Enemy *e, float ax, float az, float s) {      /* a step that way, or round what stands there */
    static const float C[7] = { 1, .77f, .77f, .17f, .17f, -.5f, -.5f }, S[7] = { 0, .64f, -.64f, .98f, -.98f, .87f, -.87f }; float r = sqrtf(ax * ax + az * az); if (r < .001f) return 0; ax /= r; az /= r;
    for (int k = 0; k < 7; k++) { float q = S[k] * B.order, x = e->x + (ax * C[k] - az * q) * s, z = e->z + (az * C[k] + ax * q) * s; if (b_free(x, z)) { e->x = x; e->z = z; return 1; } } return 0;
}
static void b_hurts(float base, float fx, float fz) {      /* fx, fz: where the blow came from */
    static const float K[3] = { .68f, 1, 1.17f }; if (B.inv > 0 || state != ST_PLAY) return; B.inv = .30f; play(S_HURT, .8f); health -= (int)(base * K[g_diff] * (.85f + mote_frand() * .3f)); hurt = .26f; g_dmgdir = atan2f(fx - px, fz - pz); g_dmgt = .30f; if (health <= 0) { health = 0; state = ST_DEAD; play(S_DEATH, .8f); }
}
static void b_shove(float dx, float dz, float s) { for (int i = 0; i < 6; i++) { if (can_stand(px + dx * s / 6, pz)) px += dx * s / 6; if (can_stand(px, pz + dz * s / 6)) pz += dz * s / 6; } }
static void b_dust(float x, float z, float dx, float dz, int n) { for (int i = 0; i < n; i++) part(x + fr(-.35f, .35f), .02f, z + fr(-.35f, .35f), -dx * fr(.5f, 1.8f) + fr(-.4f, .4f), fr(.3f, 1.3f), -dz * fr(.5f, 1.8f) + fr(-.4f, .4f), fr(.25f, .5f), i & 1 ? MOTE_RGB565(150, 132, 108) : MOTE_RGB565(96, 84, 70), 2, 1); }
static void b_slam(float x, float z, float g) { play(S_SLAM, g); B.shake = .30f; if ((x - px) * (x - px) + (z - pz) * (z - pz) > 1.2f) debris(x, z, MOTE_RGB565(130, 120, 108), MOTE_RGB565(82, 76, 70), 14); }
static void b_bolt(int kind, float x, float z, float dx, float dz, float t) { for (int i = 0; i < 14; i++) if (!bolt[i].live) { bolt[i] = (Bolt){ x, z, dx, dz, t, (uint8_t)kind, 1 }; return; } }
static void b_bolts(float dt) {
    for (int i = 0; i < 14; i++) { Bolt *b = &bolt[i]; if (!b->live) continue; b->t -= dt; float a = px - b->x, c = pz - b->z, d = sqrtf(a * a + c * c);
        if (!b->kind) { b->x += b->dx * dt; b->z += b->dz * dt; a = px - b->x; c = pz - b->z; if (a * a + c * c < .32f * .32f) { b->live = 0; glow_at(b->x, b->z, 2, .25f); sparks(b->x, .4f, b->z, 0, 0, 6, 0); b_hurts(18, b->x - b->dx, b->z - b->dz); } else if (b->t <= 0 || is_blocked((int)b->x, (int)b->z) || b_pillar(b->x, b->z, .02f)) { b->live = 0; add_boom(b->x - b->dx * .03f, b->z - b->dz * .03f, 2); } }
        else if (b->t <= 0) { b->live = 0; add_boom(b->x, b->z, b->kind == 1 ? 1 : 2); if (b->kind == 1) { play(S_BOOM, .9f); B.shake = .22f; } else play(S_BREAK, .5f); if (d < (b->kind == 1 ? 1.0f : .72f)) b_hurts(b->kind == 1 ? 34 : 24, b->x, b->z); } }
}
static int b_dist_wall(Enemy *e, float dx, float dz) { int n = 0; while (n < 40 && b_free(e->x + dx * n * .2f, e->z + dz * n * .2f)) n++; return n; }

/* ---------------------------------------------------------------- the Stag */
static void stag_step(Enemy *e, float dt, float d, float ax, float az) {
    int two = B.form;
    if (B.act == A_WALK) { float v = two ? 1.7f : 1.1f, k = d < 2.4f ? -1 : d > 4.2f ? 1 : .25f; b_go(e, ax * k - az * B.order, az * k + ax * B.order, v * dt); if (B.t >= B.len) { if (two && (B.n++ & 1)) { b_act(A_WARN2, b_warn(1.05f)); play(S_GUNLIT, .8f); } else if (b_dist_wall(e, ax, az) > 4) { b_act(A_WARN, b_warn(two ? .80f : .95f)); play(S_STAGW, .9f); } else b_act(A_WALK, .5f); } }
    else if (B.act == A_WARN) { if (B.t < B.len - .30f) { B.dx = ax; B.dz = az; } if ((int)(B.t * 5.5f) != (int)(B.prev * 5.5f)) { b_dust(e->x, e->z, B.dx, B.dz, 8); play(S_STEP, .8f); } if (B.t >= B.len) b_act(A_GO, 9); }
    else if (B.act == A_GO) { float s = (two ? 6.3f : 5.4f) * dt; int n = (int)(s / .08f) + 1; for (int i = 0; i < n; i++) { float x = e->x + B.dx * s / n, z = e->z + B.dz * s / n; if (!b_free(x, z)) { int p = b_pillar(x, z, .42f); b_slam(e->x + B.dx * .5f, e->z + B.dz * .5f, 1); b_act(A_OPEN, (p ? 2.5f : 1.8f) * (two ? .85f : 1)); break; } e->x = x; e->z = z; }
        if ((int)(B.t * 9) != (int)(B.prev * 9)) { b_dust(e->x, e->z, B.dx, B.dz, 4); play(S_STEP, 1); } if (!B.hit && B.act == A_GO) { float a = px - e->x, b = pz - e->z; if (a * a + b * b < .74f * .74f) { B.hit = 1; b_hurts(40, e->x, e->z); float s2 = a * -B.dz + b * B.dx > 0 ? 1 : -1; b_shove(-B.dz * s2, B.dx * s2, .75f); } } }
    else if (B.act == A_WARN2) { if (B.t < B.len - .30f) { B.gx = px; B.gz = pz; } if (B.t >= B.len) { b_act(A_GO2, .45f); play(S_CANNON, .9f); B.shake = .15f; b_bolt(1, B.gx, B.gz, e->x, e->z, .40f); } }
    else if (B.act == A_GO2) { if (B.t >= B.len) b_act(A_OPEN, 1.6f); }
}
/* ---------------------------------------------------------------- the Hangman: B.r is how far out the weight is, wx wz where */
static void hang_step(Enemy *e, float dt, float d, float ax, float az) {
    if (B.act == A_WALK) { float k = d > 3.0f ? 1 : d < 1.8f ? -.6f : .2f; b_go(e, ax * k - az * B.order * .7f, az * k + ax * B.order * .7f, (B.form ? 1.25f : .95f) * dt); if (B.t >= B.len && d < (B.form ? 3.4f : 5) && b_inside(px, pz, 0)) { if (B.form) { B.r = B.n++ & 1 ? 3.1f : 2.2f; B.shots = 0; b_act(A_WARN2, b_warn(1.05f)); play(S_CHAINW, .9f); } else if (los(e->x, e->z, px, pz) || B.t > B.len + 1.2f) { b_act(A_WARN, b_warn(.95f)); play(S_CHAINW, .9f); } } }
    else if (B.act == A_WARN) { if (B.t < B.len - .26f) { B.dx = ax; B.dz = az; } if (B.t >= B.len) { b_act(A_GO, 2); B.r = .5f; play(S_KNIFE, .9f); } }
    else if (B.act == A_GO) { float s = 10.5f * dt; int n = (int)(s / .1f) + 1; for (int i = 0; i < n; i++) { B.r += s / n; B.wx = e->x + B.dx * B.r; B.wz = e->z + B.dz * B.r; float a = px - B.wx, b = pz - B.wz; if (a * a + b * b < .43f * .43f) { b_hurts(22, e->x, e->z); b_act(A_GO2, 1.0f); play(S_SLAM, .6f); return; } if (B.r > 5.4f || is_blocked((int)B.wx, (int)B.wz) || b_pillar(B.wx, B.wz, .06f)) { B.r -= .1f; B.wx = e->x + B.dx * B.r; B.wz = e->z + B.dz * B.r; b_slam(B.wx, B.wz, .8f); b_act(A_OPEN, 2.0f); return; } } }
    else if (B.act == A_GO2) { if (d > 1.05f && B.t < B.len) { float s = 6.5f * dt, x = px, z = pz; if (can_stand(px - ax * s, pz)) px -= ax * s; if (can_stand(px, pz - az * s)) pz -= az * s; if (fabsf(x - px) + fabsf(z - pz) < .01f) B.t = B.len; B.wx = px; B.wz = pz; B.r = d; } else b_act(A_OPEN, 1.0f); }      /* it hauls you in */
    else if (B.act == A_BACK) { B.r -= 9 * dt; B.wx = e->x + B.dx * B.r; B.wz = e->z + B.dz * B.r; if (B.r < .6f) { B.r = 0; b_act(A_WALK, .7f + mote_frand() * .5f); } }
    else if (B.act == A_WARN2) { if ((int)(B.t * 30) != (int)(B.prev * 30)) for (int i = 0; i < 5; i++) { float a = fr(0, 6.283f); float x = e->x + sinf(a) * B.r, z = e->z + cosf(a) * B.r; if (b_inside(x, z, 0)) part(x, .02f, z, 0, fr(.4f, .9f), 0, .22f, MOTE_RGB565(255, 160, 60), 2, 1); }      /* sparks on the floor show how far the chains will reach */
        if (B.t >= B.len) { b_act(A_GO2 + 10, .95f); B.a = atan2f(ax, az) - 1.9f * B.order; play(S_KNIFE, 1); play(S_CHAINS, .7f); } }
    else if (B.act == A_GO2 + 10) { float a0 = B.a; B.a += 3.8f / B.len * dt * B.order; float w = atan2f(px - e->x, pz - e->z), q = w - B.a; while (q > 3.1416f) q -= 6.2832f; while (q < -3.1416f) q += 6.2832f; float s = fabsf(B.a - a0) + .10f; if (!B.hit && fabsf(q) < s && d < B.r + .15f && los(e->x, e->z, px, pz)) { B.hit = 1; b_hurts(22, px + B.order * az, pz - B.order * ax); }
        if (B.t >= B.len) { B.order = -B.order; if (B.sx < 1) { B.sx++; B.r = B.r > 2.6f ? 2.2f : 3.1f; b_act(A_WARN2, b_warn(.85f)); play(S_CHAINW, .8f); } else { B.sx = 0; b_act(A_OPEN, 1.9f); } } }
}
/* ---------------------------------------------------------------- the Choirmaster */
static void choir_step(Enemy *e, float dt, float d, float ax, float az) {
    if (B.act == A_WALK) { float k = d < 2.5f ? -1 : d > 3.7f ? 1 : 0; b_go(e, ax * k - az * B.order, az * k + ax * B.order, (B.form ? 1.9f : 1.0f) * dt); if (B.t >= B.len) { B.order = mote_frand() < .5f ? 1 : -1; if (!B.form) { b_act(A_WARN, b_warn(1.15f)); play(S_ORGAN, .9f); } else if (B.n++ & 1) { b_act(A_WARN2, b_warn(.95f)); play(S_ORGAN, .9f); } else { b_act(A_WARN, b_warn(.80f)); play(S_ORGAN, .9f); } } }
    else if (B.act == A_WARN) { if (B.t < B.len - .35f) { B.dx = ax; B.dz = az; } if (B.t >= B.len) b_act(A_GO, B.form ? 1.5f : 7 * .14f); }
    else if (B.act == A_GO && !B.form) { while (B.shots < 7 && B.t >= B.shots * .14f) { float a = (B.shots - 3) * .20f * B.order, c = cosf(a), s = sinf(a), x = B.dx * c + B.dz * s, z = B.dz * c - B.dx * s; b_bolt(0, e->x + x * .45f, e->z + z * .45f, x * 5.6f, z * 5.6f, 2.0f); play(S_PIPE, .75f); B.shots++; } if (B.t >= B.len + .1f) { if (B.n % 3 == 2 && B.sx < 1) { B.sx = 1; B.order = -B.order; b_act(A_WARN, b_warn(.75f)); play(S_ORGAN, .8f); } else { B.sx = 0; B.n++; b_act(A_OPEN, 1.9f); } } }
    else if (B.act == A_GO) { float s = 4.6f * dt; int ok = b_free(e->x + B.dx * s, e->z + B.dz * s); if (ok) { e->x += B.dx * s; e->z += B.dz * s; } if (!B.hit && d < .80f) { B.hit = 1; b_hurts(31, e->x, e->z); float s2 = (px - e->x) * -B.dz + (pz - e->z) * B.dx > 0 ? 1 : -1; b_shove(-B.dz * s2, B.dx * s2, .7f); } if ((int)(B.t * 12) != (int)(B.prev * 12)) play(S_WALL, .7f); if (!ok || B.t >= B.len) b_act(A_OPEN, 1.6f); }
    else if (B.act == A_WARN2) { if (B.t >= .2f && !B.shots) { B.shots = 1; for (int i = 0; i < 6; i++) { float x = px, z = pz; if (i) for (int t = 0; t < 12; t++) { float a = i * 1.257f + fr(-.3f, .3f), r = fr(1.3f, 2.3f); x = px + sinf(a) * r; z = pz + cosf(a) * r; if (b_inside(x, z, .3f)) break; } if (b_inside(x, z, .2f)) b_bolt(2, x, z, 0, 0, b_warn(.95f) + i * .13f); } } if (B.t >= B.len) b_act(A_GO2, .75f); }
    else if (B.act == A_GO2) { if (B.t >= B.len) b_act(A_OPEN, 1.5f); }
}
/* ---------------------------------------------------------------- the Surgeon */
static void surg_step(Enemy *e, float dt, float d, float ax, float az) {
    if (!B.form) {
        if (B.act == A_WALK) {      /* along the walls, round the room */
            float l = e->x - g_ar.x, r = g_ar.x + g_ar.w - e->x, u = e->z - g_ar.z, w = g_ar.z + g_ar.h - e->z, m = l; float nx = -1, nz = 0; if (r < m) { m = r; nx = 1; nz = 0; } if (u < m) { m = u; nx = 0; nz = -1; } if (w < m) { m = w; nx = 0; nz = 1; }
            float tx = -nz * B.order, tz = nx * B.order, s = 2.1f * dt; if (m > .95f) { tx = tx * .4f + nx; tz = tz * .4f + nz; } if (!b_free(e->x + tx * s, e->z + tz * s)) { if (m < 1.0f) { tx = -nx; tz = -nz; if (!b_free(e->x + tx * s, e->z + tz * s) || 1) { B.order = -B.order; } } } else { float q = sqrtf(tx * tx + tz * tz); e->x += tx / q * s; e->z += tz / q * s; }
            if (B.t >= B.len) { if (++B.n % 3 == 0 || d < 1.8f) { b_act(A_WARN2, b_warn(.85f)); play(S_SAW, .9f); } else { b_act(A_WARN, b_warn(1.10f)); play(S_LAMPS, .8f); B.gx = px; B.gz = pz; } } }
        else if (B.act == A_WARN) { if (B.t < B.len - .36f) { float k = dt * 9; if (k > 1) k = 1; B.gx += (px - B.gx) * k; B.gz += (pz - B.gz) * k; } if (B.t >= B.len) { b_act(A_GO, .40f); play(S_RIFLE, 1); add_shot(e->x, .85f, e->z, B.gx, .3f, B.gz, 1); sparks(B.gx, .05f, B.gz, 0, 0, 8, 0); float a = px - B.gx, b = pz - B.gz; if (a * a + b * b < .42f * .42f && los(e->x, e->z, px, pz)) b_hurts(35, e->x, e->z); } }
        else if (B.act == A_GO) { if (B.t >= B.len) b_act(A_WALK, .8f + mote_frand() * .5f); }
        else if (B.act == A_WARN2) { if (B.t < B.len - .28f) { B.dx = ax; B.dz = az; B.r = d + .4f; if (B.r > 4.6f) B.r = 4.6f; } if (B.t >= B.len) { b_act(A_GO2, .9f); play(S_KNIFE, 1); } }
        else if (B.act == A_GO2) { float s = 7.0f * dt; int ok = B.r > 0 && b_free(e->x + B.dx * s, e->z + B.dz * s); if (ok) { e->x += B.dx * s; e->z += B.dz * s; B.r -= s; } float a = px - e->x, b = pz - e->z; if (!B.hit && a * a + b * b < .92f * .92f) { B.hit = 1; b_hurts(39, e->x, e->z); float s2 = a * -B.dz + b * B.dx > 0 ? 1 : -1; b_shove(-B.dz * s2, B.dx * s2, .8f); } if (!ok || B.t >= B.len) { b_slam(e->x + B.dx * .5f, e->z + B.dz * .5f, .7f); b_act(A_OPEN, 2.1f); } }
        return;
    }
    if (B.act == A_WALK) { float k = d < 2.2f ? -1 : d > 3.6f ? 1 : 0; b_go(e, ax * k - az * B.order, az * k + ax * B.order, 2.7f * dt); if ((int)(B.t * 7) != (int)(B.prev * 7)) play(S_WALL, .45f); if (B.t >= B.len) { b_act(A_WARN, b_warn(.72f)); play(S_SURGW, .9f); } }
    else if (B.act == A_WARN) { if (B.t < B.len - .20f) { B.gx = px; B.gz = pz; for (int i = 0; i < 12 && !b_free(B.gx, B.gz); i++) { B.gx += (e->x - B.gx) * .12f; B.gz += (e->z - B.gz) * .12f; } } if (B.t >= B.len) { b_act(A_GO, .58f); B.dx = (B.gx - e->x) / B.len; B.dz = (B.gz - e->z) / B.len; play(S_KNIFE, 1); } }
    else if (B.act == A_GO) { float s = B.t < B.len ? dt : dt - (B.t - B.len); if (s < 0) s = 0; e->x += B.dx * s; e->z += B.dz * s; float q = B.t / B.len; if (q > 1) q = 1; B.y = 4 * q * (1 - q) * .42f; if (B.t >= B.len) { B.y = 0; b_slam(e->x, e->z, .8f); float a = px - e->x, b = pz - e->z; if (a * a + b * b < .86f * .86f) { b_hurts(38, e->x, e->z); float r = sqrtf(a * a + b * b) + .01f; b_shove(a / r, b / r, .7f); } if (++B.n % 3 == 2) { b_act(A_WARN, b_warn(.60f)); play(S_SURGW, .9f); } else b_act(A_OPEN, 1.7f); } }
}
/* ---------------------------------------------------------------- all of them */
static void boss_change(Enemy *e) { B.form = 1; e->hp = B.max / 2; B.y = 0; B.r = 0; B.sx = 0; B.n = 0; memset(bolt, 0, sizeof bolt); b_act(A_CHANGE, 1.5f); play(S_BOSSCRY, 1); play(S_BOOM, .7f); add_boom(e->x, e->z, 2); B.shake = .4f; sparks(e->x, .7f, e->z, 0, 0, 16, 0); debris(e->x, e->z, MOTE_RGB565(110, 116, 126), MOTE_RGB565(60, 64, 74), 16); }
/* every shot, blow and blast on an enemy goes through here */
static void foe_dmg(Enemy *e, int dmg) {
    if (e->type != EN_BOSS) { e->hp -= dmg; return; } if (!B.on) { strcpy(g_msg, "GO IN TO FIGHT IT"); msg_t = 1.5f; return; } if (B.on != 1 || B.act == A_CHANGE || B.act == A_COMES) return; e->hp -= B.open ? dmg * 3 / 2 : (dmg + 1) / 2; if (!B.form && e->hp <= B.max / 2) boss_change(e);
}
static void foe_blood(Enemy *e, float dx, float dz, int much) { if (e->type == EN_BOSS && !B.open && !much) sparks(e->x - dx * .3f, fr(.4f, .8f), e->z - dz * .3f, -dx, -dz, 4, 0); else blood(e->x, e->z, dx, dz, much); }      /* on iron it only strikes sparks */
static void boss_load(int idx) { memset(&B, 0, sizeof B); memset(bolt, 0, sizeof bolt); B.i = -1; B.order = 1; g_bc.k = 0; g_res = 0; if (g_dm || !BFLOOR[idx & 7]) return; B.k = BFLOOR[idx & 7] - 1; g_res = (BCELL + ECELL - 1) / ECELL; for (int i = 0; i < g_nen; i++) if (g_en[i].type == EN_BOSS) { B.i = i; int f = owned[5] ? 100 : owned[8] ? 90 : owned[2] ? 74 : owned[3] || owned[4] ? 66 : 52; B.max = g_en[i].hp = BHP[B.k] * f / 100; } }
static void boss_supply(float dt) {      /* nobody is left without bullets in there: a box now and then when they run out */
    static float w; int left = 0; for (int i = 1; i < 4; i++) if (g_am[i] > 3) left = 1; if (g_am[0] > 9 || left) { w = 2; return; } for (int i = 0; i < g_npk; i++) if (!g_pk[i].taken && b_inside(g_pk[i].x, g_pk[i].z, 0) && (g_pk[i].type == PK_AMMO || g_pk[i].type == PK_AMMO2)) return; if ((w -= dt) > 0) return;
    int k = g_npk; for (int i = 0; i < g_npk; i++) if (g_pk[i].taken && b_inside(g_pk[i].x, g_pk[i].z, 0)) k = i; if (k >= MAX_PK) return; float x = px < g_ar.x + g_ar.w * .5f ? g_ar.x + 1.5f : g_ar.x + g_ar.w - 1.5f, z = pz < g_ar.z + g_ar.h * .5f ? g_ar.z + .5f : g_ar.z + g_ar.h - .5f; g_pk[k] = (Pickup){ x, z, PK_AMMO2, 0, 0 }; if (k == g_npk) g_npk++; anim(1, x, .1f, z, .5f, .5f); play(S_DOOR, .3f); w = 3;
}
static int pk_room(int must);
static void boss_dead(Enemy *e) {
    static const float P[5][2] = { { 0, 0 }, { .8f, .2f }, { -.8f, -.2f }, { .2f, .8f }, { -.2f, -.8f } }; B.on = 2; B.lock = 0; B.open = 0; B.r = 0; B.y = 0; memset(bolt, 0, sizeof bolt); play(S_BOSSCRY, 1); play(S_SLAM, .8f); B.shake = .4f; int n = 1; const uint8_t W[4] = { PK_HEALTH2, PK_AMMO2, PK_HEALTH2, owned[8] ? PK_CELLS : owned[7] ? PK_BALLS : owned[6] ? PK_FUEL : PK_AMMO };
    for (int j = 0; j < 4; j++) for (; n < 5; ) { float x = e->x + P[n][0], z = e->z + P[n][1]; n++; if (can_stand(x, z)) { int q = pk_room(0); if (q >= 0) g_pk[q] = (Pickup){ x, z, W[j], 0, 0 }; break; } }
}
static void boss_step(Enemy *e, float dt) {
    if (B.shake > 0) B.shake -= dt; if (B.inv > 0) B.inv -= dt; if (B.on == 0) {      /* asleep until you are well inside; then the door falls shut behind you */
        float a = px - (g_ar.dx + .5f), b = pz - (g_ar.dz + .5f); if (b_inside(px, pz, .3f) && a * a + b * b > 1.7f) { B.on = 1; B.lock = 1; int id = g_doorid[g_ar.dz][g_ar.dx]; if (id >= 0) g_dr[id].want = 0; e->alerted = 1; b_act(A_COMES, 1.6f); play(S_BOSSCRY, 1); play(S_DOOR, .8f); msg_t = 0; } return; }
    if (B.on != 1) return; if (B.k == BK_STAG ? B.act == A_GO : B.k == BK_CHOIR ? B.act == A_GO && B.form : B.k == BK_SURG && B.act == (B.form ? A_GO : A_GO2)) B.face = 1; else if (B.act == A_CHANGE || (B.act != A_OPEN && B.t > .26f)) B.face = 0; boss_supply(dt); B.prev = B.t; B.t += dt; float ax = px - e->x, az = pz - e->z, d = sqrtf(ax * ax + az * az) + .0001f; ax /= d; az /= d; e->seen = 1; b_bolts(dt); if (state != ST_PLAY) return;
    if (B.act == A_COMES || B.act == A_CHANGE) { if (B.t >= B.len) b_act(A_WALK, .5f); }
    else if (B.act == A_OPEN) { if (B.t >= B.len) { if (B.k == BK_HANG && !B.form && B.r > .6f) b_act(A_BACK, 1); else b_act(A_WALK, (B.k == BK_CHOIR ? .8f : .7f) + mote_frand() * .6f); if (mote_frand() < .5f && B.k != BK_HANG) B.order = -B.order; } }
    else if (B.k == BK_STAG) stag_step(e, dt, d, ax, az); else if (B.k == BK_HANG) hang_step(e, dt, d, ax, az); else if (B.k == BK_CHOIR) choir_step(e, dt, d, ax, az); else surg_step(e, dt, d, ax, az);
    if (B.act == A_WALK && !(B.k == BK_SURG && B.form) && (int)(B.t * 2.6f) != (int)(B.prev * 2.6f)) play(S_BSTEP, dist_gain(d, .2f, .6f));
    ax = px - e->x; az = pz - e->z; d = sqrtf(ax * ax + az * az) + .0001f; if (d < .78f && B.y < .05f && state == ST_PLAY) b_shove(ax / d, az / d, .78f - d);      /* nobody walks through it */
}
static void boss_follow(float dt) {
    if (g_dm || B.on != 1 || B.i < 0 || !g_en[B.i].alive) return; const Enemy *e = &g_en[B.i]; float a = atan2f(e->x - px, e->z - pz) - yaw, s = 1.8f * dt; a -= 6.28318f * floorf((a + 3.14159f) / 6.28318f); if (fabsf(a) > .50f || !los(px, pz, e->x, e->z)) return; yaw += a > s ? s : a < -s ? -s : a;
}
/* which picture, and whether it is turned round */
static int boss_side(const Enemy *e, int *mir) {      /* the Stag, the Choirmaster and the Surgeon after they have run past you: 1 seen from the side, 2 from behind, 0 from the front */
    float x = e->x - cam_x, z = e->z - cam_z, d = (sqrtf(x * x + z * z) + .001f) * (sqrtf(B.dx * B.dx + B.dz * B.dz) + .001f), a = (B.dx * x + B.dz * z) / d, s = (B.dx * z - B.dz * x) / d; int turns = B.act == A_WALK || B.act == A_WARN || B.act == A_WARN2; if (!B.face || a < -.55f) return 0; *mir = s > 0; return a > .60f && !turns ? 2 : 1;
}
static int boss_frame(const Enemy *e, int *mir) {
    int w = g_ew[B.i].t > 0; float s = g_ew[B.i].d; *mir = 0; if (!e->alive) return e->deadt < .55f ? 18 : 19; int q = (int)(s * 3.4f) & 3, A = B.act, f = B.form;
    if (B.k == BK_STAG) { int r = boss_side(e, mir); if (r) return 19 + r + 2 * f; *mir = 0; if (A == A_COMES) return B.t < .5f ? 0 : 5 + ((int)(B.t * 5) & 1); if (A == A_CHANGE) return B.t < .45f ? 10 : B.t < 1.0f ? 17 : 11; if (A == A_WARN) return f ? 15 : 5 + ((int)(B.t * 5.5f) & 1); if (A == A_GO) return (f ? 12 : 7) + (int)(B.t * 10) % 3; if (A == A_OPEN) return !f ? 10 : B.n & 1 ? 18 : 11; if (A == A_WARN2) return 16; if (A == A_GO2) return 17; return f ? (w ? 12 + (int)(s * 2.6f) % 3 : 11) : w ? 1 + q : 0; }
    if (B.k == BK_HANG) { if (A == A_COMES) return B.t < .6f ? 0 : 5; if (A == A_CHANGE) return B.t < .4f ? 7 : B.t < 1.1f ? 14 : 9; if (A == A_WARN) return 5; if (A == A_GO) return 6; if (A == A_GO2 || A == A_BACK) return 8; if (A == A_OPEN) return f ? 17 : 7; if (A == A_WARN2) return 14; if (A == A_GO2 + 10) return (B.t < B.len * .5f) == (B.order > 0) ? 15 : 16; return f ? (w ? 10 + q : 9) : w ? 1 + q : 0; }
    if (B.k == BK_CHOIR) { int r = boss_side(e, mir); if (r) return 19 + r; *mir = 0; q = (int)(s * 4.6f) & 3; if (A == A_COMES) return B.t < .5f ? 0 : B.t < .8f ? 5 : B.t < 1.1f ? 6 : 7; if (A == A_CHANGE) return B.t < .4f ? 9 : B.t < 1.1f ? 15 : 10; if (A == A_WARN && !f) { *mir = B.order < 0; float t = B.t / B.len; return t < .36f ? 5 : t < .72f ? 6 : 7; } if (A == A_GO && !f) return 8; if (A == A_WARN) return 15; if (A == A_GO) return 11 + ((int)(B.t * 12) & 3); if (A == A_WARN2 || A == A_GO2) return 16; if (A == A_OPEN) return f ? 17 : 9; return f ? (w ? 11 + q : 10) : w ? 1 + q : 0; }
    { int r = boss_side(e, mir); if (r) return 19 + r + 2 * f; *mir = 0; } q = (int)(s * 3.2f) & 3; if (A == A_COMES) return B.t < .5f ? 0 : 7; if (A == A_CHANGE) return B.t < .4f ? 9 : B.t < 1.0f ? 16 : 10; if (!f) { if (A == A_WARN) return 5; if (A == A_GO) return 6; if (A == A_WARN2) return 7; if (A == A_GO2) return 8; if (A == A_OPEN) return 9; return w ? 1 + q : 0; } if (A == A_WARN) return 15; if (A == A_GO) return 16; if (A == A_OPEN) return 17; return w ? 11 + q : 10;
}
static void b_thing(int i, float x, float y, float z) { const Fr *q = &bt_fr[i]; float u = i ? 2 * BU * 1.35f : BU, w = bt_sp[i].ch * u; put_sprite(&bt_sp[i], 0, x, y - (bt_sp[i].ch - q->y - q->h * .5f) * u, z, w, 0, 0); }      /* its middle at height y */
static void b_chain(float ax, float ay, float az, float bx, float by, float bz) { float dx = bx - ax, dy = by - ay, dz = bz - az, L = sqrtf(dx * dx + dy * dy + dz * dz); int n = (int)(L / .115f); if (n > 40) n = 40; for (int i = 1; i <= n; i++) { float t = (i - .3f) / n; b_thing(1 + (i & 1), ax + dx * t, ay + dy * t - .12f * 4 * t * (1 - t) * (ay > .3f), az + dz * t); } }
static void boss_draw(const Enemy *e) {
    float vx, vz; if (!to_view(e->x, e->z, &vx, &vz)) return; int mir, f = boss_frame(e, &mir); float x = e->x, z = e->z; put_mark(0, x, z, B.k == BK_CHOIR || (B.k == BK_SURG && B.form) ? .72f : .56f, B.y > 0 ? 16 : 24); if (B.act == A_GO && B.y > 0) put_mark(0, B.gx, B.gz, .6f, 20);
    if (e->alive && e->hitflash > .10f) { x += cam_fz * .012f * ((g_etick & 1) ? 1 : -1); z -= cam_fx * .012f * ((g_etick & 1) ? 1 : -1); } const Sp *s = boss_cell(f, BU * FOC / (vz < .3f ? .3f : vz)); Spr *g = put_sprite(s, 0, x, B.y - 4 * BU + (f >= 20 && B.act == A_GO && B.k != BK_SURG ? .055f * fabsf(sinf(B.t * 13)) : 0), z, 132 * BU, mir ? 3 : 0, 0); if (g) { int w = e->alive ? B.k == BK_CHOIR ? 176 : 158 : 120; if (g->lr < w) g->lr = (uint8_t)w; if (g->lg < w - 8) g->lg = (uint8_t)(w - 8); if (g->lb < w - 14) g->lb = (uint8_t)(w - 14); }      /* dark things in a dark room: it is always a little lighter than what is behind it */
    if (B.k == BK_SURG && !B.form && B.act == A_WARN) { float q = B.t / B.len; Spr *o = put_sprite(&lampglow, 0, x - cam_fx * .03f, .52f - .25f * q, z - cam_fz * .03f, .5f + .5f * q, 1, 1); if (o) { o->lr = B.t > B.len - .36f ? 255 : 170; } }      /* its lamp is on you; brightest once it stands still */
    if (B.k == BK_HANG && e->alive) { float hx = x - cam_fz * .34f - cam_fx * .3f, hz = z + cam_fx * .34f - cam_fz * .3f; if (!B.form && B.r > .4f) { float h = B.act == A_GO ? .55f - .035f * B.r : B.act == A_GO2 ? .42f : .15f; put_mark(0, B.wx, B.wz, .2f, 22); b_thing(0, B.wx, h, B.wz); b_chain(hx, .58f, hz, B.wx, h, B.wz); }
        if (B.act == A_GO2 + 10) for (int j = 0; j < 2; j++) { float a = B.a - j * .22f * B.order, r = B.r - j * .5f, h = .36f + .2f * j; b_chain(e->x + sinf(a) * .5f, .62f, e->z + cosf(a) * .5f, e->x + sinf(a) * r, h, e->z + cosf(a) * r); } }
    for (int i = 0; i < 14; i++) if (bolt[i].live) { const Bolt *b = &bolt[i]; int q = (int)(g_time * 16) + i;
        if (!b->kind) { put_mark(0, b->x, b->z, .14f, 0); put_sprite(&fx_fire, q % 3, b->x, .26f, b->z, .36f, 0, 1); Spr *o = put_sprite(&lampglow, 0, b->x - cam_fx * .02f, .06f, b->z - cam_fz * .02f, .76f, 1, 1); if (o) o->lr = 150; }
        else if (b->kind == 1) { put_mark(2, b->x, b->z, .55f, 14); float t = 1 - b->t / .40f; if (t < 0) t = 0; put_sprite(&fx_ball, 0, b->dx + (b->x - b->dx) * t, .95f * (1 - t) + 2.0f * t * (1 - t), b->dz + (b->z - b->dz) * t, .34f, 0, 0); }
        else { put_mark(2, b->x, b->z, .42f, 16); if (b->t < .5f) put_sprite(&fx_fire, q % 3, b->x, -.06f, b->z, .34f - .4f * b->t, 0, 1); } }
}
static void boss_lights(void) {      /* what glows on it lights the room, and the floor shows where a blow will land */
    if (B.on == 1) { const Enemy *e = &g_en[B.i]; float p = .8f + .2f * sinf(g_time * 11), k = B.act == A_CHANGE ? 1.6f : B.open ? 1.0f : B.form ? .7f : .35f; add_dl(e->x, e->z, 2.4f, (int)(130 * k * p), (int)(52 * k * p), (int)(14 * k * p));
        if (B.k == BK_STAG && B.act == A_WARN2) add_dl(B.gx, B.gz, 2.3f, (int)(250 * p), (int)(70 * p), 16); if (B.k == BK_SURG && !B.form && B.act == A_WARN) { if (B.t > B.len - .36f) add_dl(B.gx, B.gz, 1.7f, 255, 250, 225); else add_dl(B.gx, B.gz, 2.2f, 170, 166, 146); } if (B.k == BK_SURG && B.form && B.act == A_WARN) add_dl(B.gx, B.gz, 2.1f, (int)(230 * p), (int)(56 * p), 14);
        for (int i = 0; i < 14; i++) if (bolt[i].live) { const Bolt *b = &bolt[i]; if (!b->kind) { if (i & 1) add_dl(b->x, b->z, 1.6f, 150, 70, 20); } else add_dl(b->x, b->z, 1.3f, (int)(250 * p), (int)(76 * p), 14); } }
}
static void boss_bar(uint16_t *fb) {      /* name and health, over the picture */
    if (B.on != 1) return; const Enemy *e = &g_en[B.i]; float in = B.act == A_COMES ? B.t / 1.1f : 1; if (in > 1) in = 1; int w = 100, n = (int)(e->hp * w * in / B.max); if (n < 0) n = 0; if (e->hp > 0 && n < 1) n = 1; int blink = B.open && ((int)(g_time * 8) & 1); mote->draw_rect(fb, 13, 2, w + 2, 6, RGB(8, 6, 8), 1, 0, 128);
    mote->draw_rect(fb, 14, 3, w, 4, RGB(54, 18, 18), 1, 0, 128); mote->draw_rect(fb, 14, 3, n, 4, B.open ? blink ? RGB(255, 236, 150) : RGB(255, 170, 60) : RGB(200, 40, 30), 1, 0, 128); mote->draw_rect(fb, 14, 3, n, 1, B.open ? RGB(255, 250, 210) : RGB(255, 110, 84), 1, 0, 128); mote->draw_rect(fb, 14 + w / 2, 2, 1, 6, RGB(8, 6, 8), 1, 0, 128);
    { float a = atan2f(e->x - px, e->z - pz) - yaw; while (a > 3.1416f) a -= 6.2832f; while (a < -3.1416f) a += 6.2832f; if (fabsf(a) > .72f && ((int)(g_time * 5) & 3)) for (int i = 0; i < 7; i++) { int x = a > 0 ? 120 + i : 7 - i, h = 7 - i; mote->draw_rect(fb, x, 56 - h - 1, 1, 2 * h + 3, RGB(8, 6, 8), 1, 0, 128); mote->draw_rect(fb, x, 56 - h, 1, 2 * h + 1, B.act == A_WARN || B.act == A_WARN2 ? RGB(255, 80, 50) : RGB(255, 196, 80), 1, 0, 128); } }      /* where it is, when it is not in view */
    if (B.act == A_COMES) { const MoteFont *F = mote_fontw(g_fread, BNAME[B.k]) < 122 ? g_fread : g_fmed; mote_dim_box(fb, 0, 11, 128, 17, 6); shadowed(fb, F, 64, 13, RGB(255, 214, 96), BNAME[B.k]); }
}
static int boss_shake(void) { return B.shake > 0 && state == ST_PLAY ? (int)(sinf(g_time * 70) * B.shake * 9) : 0; }
static int boss_locked(void) { return B.on == 1 && B.lock; }
static int boss_named(void) { return B.on == 1 && B.act == A_COMES; }      /* its name is on the screen: every other line waits */
