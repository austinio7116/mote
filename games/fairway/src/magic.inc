/* The magic: what a ball can be told to do, and what can be done to a hole. Used by the roguelike (tour.inc); an ordinary round leaves all of it switched off and plays exactly as before.
 * rules.inc calls magic_air, magic_land and magic_roll while a ball moves, but only if the ball or the hole has some. */
enum { M_FIRE = 1, M_SKIP = 2, M_ICE = 4, M_GHOST = 8, M_DRILL = 16, M_RUBBER = 32, M_STICKY = 64, M_SPLIT = 128, M_BACK = 256, M_HOME = 512, M_BOLT = 1024, M_CANNON = 2048, M_FEATHER = 4096, M_BOMB = 8192, M_MOLE = 16384, M_VINE = 32768, M_CHUTE = 1 << 16, M_JUMP = 1 << 17, M_RUN = 1 << 18 };
enum { EV_BURN = 256, EV_FELL = 512, EV_SKIP = 1024, EV_FREEZE = 2048, EV_BOLT = 4096, EV_DIG = 8192, EV_BANG = 16384, EV_BOING = 32768, EV_PORTAL = 65536 };
static float s_gfly = GRAV;      /* what pulls the ball of the one who plays; less for a feather ball */
static const uint8_t MSLOT[2] = { 80, 128 };      /* paint.inc: below 80 is water and its bank, 128 to 143 sand */
static void magic_ground(void) {      /* what the ground now plays as */
    for (int i = 0; i < MSLOT[0]; i++) s_kind[i] = MG.ice ? ICE : MG.dry ? ROUGH : WATER; for (int i = 0; i < 16; i++) s_kind[MSLOT[1] + i] = MG.grass ? FAIR : SAND; MG.on = 1; }
static void magic_off(void) { if (!MG.on) return; memset(&MG, 0, sizeof MG); MG.cup = 1; magic_ground(); MG.on = 0; }
static void dip_at(float x, float y, float r, float d) { if (MG.ndip < 5) { MG.dip[MG.ndip++] = (Dip){ x, y, r, d }; MG.on = MG.redo = 1; } }
static float dips(float x, float y, float *gx, float *gy) { float h = 0; for (int i = 0; i < MG.ndip; i++) { const Dip *q = &MG.dip[i]; const float dx = x - q->x, dy = y - q->y, r2 = q->r * q->r, u = 1 - (dx * dx + dy * dy) / r2; if (u <= 0) continue; h -= q->d * u * u; *gx += 4 * q->d * u * dx / r2; *gy += 4 * q->d * u * dy / r2; } return h; }
static void magic_paint(float x, float y, int what);      /* 0 scorched, 1 fairway; draw.inc, or nothing where there is no picture */
static float near_flag(float x, float y, float *fx, float *fy) { float dx = s_pinx - x, dy = s_piny - y, d = sqrtf(dx * dx + dy * dy); if (MG.two) { const float a = MG.x2 - x, b = MG.y2 - y, e = sqrtf(a * a + b * b); if (e < d) { d = e; dx = a; dy = b; } } *fx = dx; *fy = dy; return d; }
static int through(Ball *b) {      /* a way through: in at the first ring, out at the second */
    if (MG.nport < 2 || b->ported) return 0; const float dx = b->x - MG.port[0][0], dy = b->y - MG.port[0][1]; if (dx * dx + dy * dy > 9) return 0; b->ported = 1; b->x = MG.port[1][0]; b->y = MG.port[1][1]; b->ev |= EV_PORTAL; return 1; }
static NOINL void magic_air(Ball *b) {
    const float dt = STEP; if (b->mag & M_BACK && b->vz < 0 && !b->bounced) { const float dx = b->sx - b->x, dy = b->sy - b->y, d = sqrtf(dx * dx + dy * dy) + .1f; b->vx += dx / d * 30 * dt; b->vy += dy / d * 30 * dt; }
    if (b->mag & M_HOME && !b->bounced && b->t > .5f) { float fx, fy; near_flag(b->x, b->y, &fx, &fy); const float z = b->z - height(b->x + fx, b->y + fy, 0, 0), q = b->vz * b->vz + 2 * s_gfly * (z > 0 ? z : 0), left = (b->vz + sqrtf(q)) / s_gfly + .15f; float ax = fx / left - b->vx, ay = fy / left - b->vy; const float a = sqrtf(ax * ax + ay * ay), m = 20 * dt; if (a > m) { ax *= m / a; ay *= m / a; } b->vx += ax; b->vy += ay; }
    if (b->mag & M_CHUTE) { if (b->vz < -5) b->vz = -5; if (b->vz < 0) { b->vx *= 1 - .7f * dt; b->vy *= 1 - .7f * dt; } }
    if (MG.nport > 1 && b->z - height(b->x, b->y, 0, 0) < 12 && through(b)) b->z = height(b->x, b->y, 0, 0) + 3;
}
/* where a ball that went under the ground comes up: as far along its way as there is dry ground, 40 yards at most */
static void dig(Ball *b) { const float v = sqrtf(b->vx * b->vx + b->vy * b->vy) + .01f, ux = b->vx / v, uy = b->vy / v; float bx = b->x, by = b->y; for (int i = 4; i <= 40; i += 2) { const float x = b->x + ux * i, y = b->y + uy * i; const int k = kind_at(x, y); if (k == OUTB) break; if (k != WATER && k != SAND && k != TREE) { bx = x; by = y; } } b->x = bx; b->y = by; b->z = height(bx, by, 0, 0); b->vz = 5; b->vx *= .4f; b->vy *= .4f; }
/* the ball meets the ground at its height. 1: that has been dealt with */
static NOINL int magic_land(Ball *b, int k) {
    const float v2 = b->vx * b->vx + b->vy * b->vy, v = sqrtf(v2) + .001f; uint32_t *m = &b->mag; if (b->ghost) return 0;
    if (*m & M_BOLT) { *m &= ~M_BOLT; b->ev |= EV_BOLT; b->x += b->vx / v * 28; b->y += b->vy / v * 28; b->z = height(b->x, b->y, 0, 0) + 2; b->vx *= .6f; b->vy *= .6f; b->vz = 0; b->bounced = 1; return 1; }
    if (k == OUTB) return 0;
    if (k == WATER) {
        if (*m & M_ICE) { MG.ice = 1; magic_ground(); *m &= ~M_ICE; b->ev |= EV_FREEZE; return 1; }
        if (*m & M_SKIP && v > 5 && b->hops < 9) { b->hops++; b->vz = b->vz < -9 ? 4.5f : -b->vz * .5f; if (b->vz < 2.6f) b->vz = 2.6f; b->vx *= .86f; b->vy *= .86f; b->bounced = 1; b->ev |= EV_SKIP; return 1; } return 0; }
    for (int i = 0; i < MG.ntramp; i++) { const float dx = b->x - MG.tramp[i][0], dy = b->y - MG.tramp[i][1]; if (dx * dx + dy * dy < 30 && b->hops < 12) { b->hops++; b->vz = 19; if (v < 14) { b->vx *= 14 / v; b->vy *= 14 / v; } b->bounced = 1; b->ev |= EV_BOING; return 1; } }
    if (*m & M_JUMP) { *m &= ~M_JUMP; b->vz = 13; b->vx *= .85f; b->vy *= .85f; b->bounced = 1; b->ev |= EV_BOING; return 1; }
    if (*m & M_MOLE) { *m &= ~M_MOLE; float fx, fy; const float d = near_flag(b->x, b->y, &fx, &fy); if (d < 55) { const float q = 1.4f / (d + .01f); b->x += fx - fx * q; b->y += fy - fy * q; b->z = height(b->x, b->y, 0, 0); b->vx = b->vy = 0; b->vz = 3.5f; b->bounced = 1; b->ev |= EV_DIG; return 1; } }
    if (*m & M_DRILL) { *m &= ~M_DRILL; b->ev |= EV_DIG; b->bounced = 1; dig(b); return 1; }
    if (*m & M_BOMB) { *m &= ~M_BOMB; b->ev |= EV_BANG; dip_at(b->x, b->y, 9, 1.5f); b->vx = b->vy = b->vz = 0; b->z = height(b->x, b->y, 0, 0); b->bounced = 1; b->st = B_ROLL; return 1; }
    if (*m & M_STICKY) { b->st = B_REST; b->vx = b->vy = b->vz = 0; b->ev |= EV_LAND; b->evk = k; b->evv = 4; return 1; }
    if (*m & M_CHUTE) { b->st = B_ROLL; b->vx *= .15f; b->vy *= .15f; b->vz = 0; b->ev |= EV_LAND; b->evk = k; b->evv = 3; b->bounced = 1; return 1; }
    if (*m & M_CANNON) { b->st = B_ROLL; b->vx *= .25f; b->vy *= .25f; b->vz = 0; b->ev |= EV_LAND; b->evk = k; b->evv = 30; b->bounced = 1; return 1; }
    if (*m & M_RUBBER && b->vz < -4 && b->hops < 9) { b->hops++; b->vz *= -.74f; b->vx *= .86f; b->vy *= .86f; b->bounced = 1; b->ev |= EV_BOING; return 1; }
    return 0;
}
/* 1: the ball has left the ground, or lies */
static NOINL int magic_roll(Ball *b, int k) {
    if (b->ghost) return 0; if (k == WATER && b->mag & (M_ICE | M_SKIP) && magic_land(b, k)) { if (k == WATER && !MG.ice) b->st = B_FLY; return 1; }
    if (b->mag & (M_VINE | M_FIRE) && k != GREEN && k != WATER && k != OUTB) magic_paint(b->x, b->y, b->mag & M_VINE ? 1 : 0);
    if (MG.ntramp) for (int i = 0; i < MG.ntramp; i++) { const float dx = b->x - MG.tramp[i][0], dy = b->y - MG.tramp[i][1]; if (dx * dx + dy * dy < 16 && b->hops < 12) { b->hops++; b->st = B_FLY; b->vz = 15; b->ev |= EV_BOING; return 1; } }
    if (through(b)) { b->z = height(b->x, b->y, 0, 0); return 0; }
    if (MG.magnet && k == GREEN) { float fx, fy; const float d = near_flag(b->x, b->y, &fx, &fy); if (d < 12 && d > .1f) { const float a = 9.5f * STEP; b->vx += fx / d * a - b->vx * 1.3f * STEP; b->vy += fy / d * a - b->vy * 1.3f * STEP; } }
    return 0;
}
