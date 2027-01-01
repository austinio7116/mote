/* The golf itself: ground, height, clubs, flight, bounce, roll. No drawing, no buttons, nothing by chance.
 * Everything is in yards and seconds; x to the right, y down the screen, z up. An aim of 0 points up the screen and grows clockwise. */
enum { ROUGH, FAIR, GREEN, SAND, WATER, DEEP, TREE, OUTB, TEE, APRON, ROAD, ROOF, ROCK, ICE };      /* APRON is only for the picture: it plays as fairway */
static const char *const GNAME[14] = { "ROUGH", "FAIRWAY", "GREEN", "BUNKER", "WATER", "DEEP ROUGH", "TREES", "OUT", "TEE", "FAIRWAY", "PATH", "OUT", "ROCKS", "ICE" };
static uint8_t s_hot; static const char *s_haz = "LAVA"; static const char *ground_name(int k) { return k == WATER && s_hot ? s_haz : GNAME[k]; }
static int s_real = -1;      /* the real hole that lies unpacked; it shares its memory with the made-up ones */
static Hole s_rh; static const Hole *H = &s_rh; static NOINL void take_row(int n) { memset(&s_rh, 0, sizeof s_rh); memcpy(&s_rh, &HOLE[n], sizeof HOLE[n]); s_rh.wood = NOWOOD; } static float s_pinx, s_piny, s_hmax;
#define STEP (1 / 120.0f)
#define GRAV 20.0f          /* pulls a ball in the air down */
#define SLOPE 22.0f         /* pulls a ball on the ground downhill: this times the steepness */
#define TREEH 9.0f          /* how high the crowns are */
#define CUPR 0.40f          /* the hole, a little generous: 1.2 pixels of the close-up from its middle */
#define CUPV 2.7f           /* faster than this and it jumps over: about five feet too long on the flat */
#define WINDK 0.475f        /* one wind = about 2 yards on a full iron */
/* ground:                     bounce up, keeps of its speed along the ground, roll slows by (yards a second, a second), full distance from here for woods, irons, wedges */
static const struct { float e, keep, mu, wood, iron, wedge; } GROUND[14] = {
    [ICE] = { .30f, .93f, 1.1f, 1, 1, 1 },
    [ROUGH] = { .18f, .28f, 11, .75f, .85f, .92f }, [FAIR] = { .26f, .38f, 4.0f, 1, 1, 1 }, [GREEN] = { .20f, .30f, 2.2f, 1, 1, 1 }, [SAND] = { 0, .07f, 45, .30f, .55f, .85f }, [WATER] = { 0, 0, 99, 1, 1, 1 },
    [DEEP] = { .10f, .20f, 18, .45f, .65f, .80f }, [TREE] = { .10f, .20f, 18, .35f, .50f, .60f }, [OUTB] = { .2f, .3f, 12, 1, 1, 1 }, [TEE] = { .26f, .38f, 4.0f, 1, 1, 1 }, [APRON] = { .26f, .38f, 4.0f, 1, 1, 1 }, [ROAD] = { .50f, .72f, 3.0f, .9f, .95f, .9f }, [ROOF] = { .2f, .3f, 12, 1, 1, 1 }, [ROCK] = { .45f, .50f, 14, .40f, .60f, .75f } };
/* clubs: carry in yards on the flat without wind, seconds in the air, how well it takes backspin */
enum { DRIVER, W3, W5, I2, H3, W7, I3, H4, I4, H5, I5, I6, I7, I8, I9, PW, GW, SW, LW, PUTTER, NCLUB };      /* the longer, the earlier */
enum { C_WOOD, C_HYBRID, C_IRON, C_WEDGE, C_PUTTER };
static const struct { const char *name, *tag; uint8_t kind; float carry, air, bite; } CLUB[NCLUB] = { { "DRIVER", "DR", C_WOOD, 220, 3.10f, .05f }, { "3 WOOD", "3W", C_WOOD, 200, 3.05f, .06f }, { "5 WOOD", "5W", C_WOOD, 191, 3.06f, .065f }, { "2 IRON", "2I", C_IRON, 189, 2.98f, .06f }, { "3 HYBRID", "3H", C_HYBRID, 187, 3.08f, .07f }, { "7 WOOD", "7W", C_WOOD, 184, 3.08f, .07f },
    { "3 IRON", "3I", C_IRON, 182, 3.00f, .07f }, { "4 HYBRID", "4H", C_HYBRID, 177, 3.07f, .08f }, { "4 IRON", "4I", C_IRON, 173, 2.99f, .08f }, { "5 HYBRID", "5H", C_HYBRID, 169, 3.06f, .09f }, { "5 IRON", "5I", C_IRON, 165, 2.98f, .09f }, { "6 IRON", "6I", C_IRON, 150, 2.96f, .10f }, { "7 IRON", "7I", C_IRON, 135, 2.94f, .11f }, { "8 IRON", "8I", C_IRON, 120, 2.92f, .12f }, { "9 IRON", "9I", C_IRON, 105, 2.90f, .13f },
    { "P WEDGE", "PW", C_WEDGE, 88, 2.88f, .15f }, { "G WEDGE", "GW", C_WEDGE, 75, 2.84f, .16f }, { "S WEDGE", "SW", C_WEDGE, 62, 2.80f, .17f }, { "L WEDGE", "LW", C_WEDGE, 48, 2.78f, .18f }, { "PUTTER", "PT", C_PUTTER, 10, 0, 0 } };
/* The bag: a bit for every club in it. BAG14 is what a new player starts with, and what every opponent and partner carries */
#define B_(c) (1u << (c))
#define BAG11 (B_(DRIVER) | B_(W3) | B_(I3) | B_(I5) | B_(I6) | B_(I7) | B_(I8) | B_(I9) | B_(PW) | B_(SW) | B_(PUTTER))
#define BAG14 (BAG11 | B_(W5) | B_(I4) | B_(GW))
#define WEDGES (B_(PW) | B_(GW) | B_(SW) | B_(LW))
static int s_kc; static float s_kshut;      /* the club that is picked on the page of the bag (bag.inc) */
static uint32_t s_bag = BAG14; static int s_low = SW;      /* of whoever plays; s_low: the shortest club in it, the one for chips */
static void set_bag(uint32_t b) { s_bag = b; for (s_low = LW; !(b >> s_low & 1); s_low--); }
static int club_top(int tee) { int c = tee ? DRIVER : W3; while (!(s_bag >> c & 1)) c++; return c; }      /* the driver only from a tee */
static int club_step(int c, int d) { do c += d; while (c >= 0 && c < NCLUB && !(s_bag >> c & 1)); return c; }
/* The golfers: how far each club carries. The amateur is the table above; the pro is the average on the PGA Tour (Trackman, 2023) */
#define NGOLFER 3
static const char *const WHO[NGOLFER] = { "AMATEUR", "SCRATCH", "PRO" };
static const uint16_t LONGER[NGOLFER - 1][NCLUB] = { { 250, 226, 215, 211, 208, 204, 200, 195, 191, 186, 182, 170, 158, 146, 134, 120, 104, 88, 72, 10 }, { 282, 249, 236, 231, 228, 223, 218, 214, 209, 204, 199, 188, 176, 164, 152, 142, 124, 105, 85, 10 } };
static int s_golfer;
static float s_ck[NCLUB] = { [0 ... NCLUB - 1] = 1 };      /* the clubs of the one who plays: 1 = ordinary */
static float carry_of(int c) { return (s_golfer ? LONGER[s_golfer - 1][c] : CLUB[c].carry) * s_ck[c]; }
static float air_of(int c) { return s_golfer || s_ck[c] != 1 ? CLUB[c].air * powf(carry_of(c) / CLUB[c].carry, .4f) : CLUB[c].air; }      /* a longer hitter also hits it higher */
static const uint8_t PUTTFT[5] = { 10, 20, 40, 70, 110 };      /* how far a full putt rolls on the flat, in feet */

static uint8_t s_kind[256], *s_map; static int s_painted = -1; static void outline(void);      /* s_map: a byte for every yard; s_kind: which ground that byte is (paint.inc) */
static HOT(kind_at) int kind_at(float x, float y) { return x < 0 || y < 0 || x >= 256 || y >= H->rows * 8 ? OUTB : s_kind[s_map[(int)y * 256 + (int)x]]; }
typedef struct { float x, y, r, d; } Dip;      /* a round hollow in the ground: how wide, how deep */
static struct { uint8_t on, ice, dry, grass, magnet, lipin, two, nport, ntramp, ndip, redo; float cup, x2, y2, port[2][2], tramp[2][2]; Dip dip[5]; } MG = { .cup = 1 };      /* on: any of the rest; redo: the picture of the ground has to be made again */
static float dips(float x, float y, float *gx, float *gy);
/* The height map: one number for every 8 x 8 yards, smooth in between (a quadratic B-spline: no kinks in height or slope). */
static inline float spline(const int16_t *g, int w, int rows, float u, float v, float *du, float *dv) {
    const int i = (int)floorf(u), j = (int)floorf(v), R1 = rows - 1; u -= i; v -= j;
    const float a[3] = { .5f * (1 - u) * (1 - u), .5f + u * (1 - u), .5f * u * u }, b[3] = { .5f * (1 - v) * (1 - v), .5f + v * (1 - v), .5f * v * v }, da[3] = { u - 1, 1 - 2 * u, u }, db[3] = { v - 1, 1 - 2 * v, v }; float h = 0, hx = 0, hy = 0;
    for (int k = 0; k < 3; k++) { int jj = j - 1 + k; jj = jj < 0 ? 0 : jj > R1 ? R1 : jj; const int16_t *r = g + jj * w; float s = 0, d = 0; for (int q = 0; q < 3; q++) { int ii = i - 1 + q; ii = ii < 0 ? 0 : ii > w - 1 ? w - 1 : ii; float z = r[ii]; s += a[q] * z; d += da[q] * z; } h += b[k] * s; hx += b[k] * d; hy += db[k] * s; }
    *du = hx; *dv = hy; return h;
}
static HOT(height) float height(float x, float y, float *gx, float *gy) {
    float hx, hy, h = spline(H->high, 32, H->rows, x * .125f, y * .125f, &hx, &hy) * .01f; hx *= .00125f; hy *= .00125f;
    if (H->fine) { const float u = (x - H->cx + 3) * .5f, v = (y - H->cy + 3) * .5f; if (u > 1 && v > 1 && u < FINE - 1 && v < FINE - 1) { float a, b; h += spline(H->fine, FINE, FINE, u, v, &a, &b) * .001f; hx += a * .0005f; hy += b * .0005f; } }
    if (MG.ndip) h += dips(x, y, &hx, &hy); if (gx) { *gx = hx; *gy = hy; } return h;
}
/* The trees that a ball can hit: a trunk, a height where the branches begin, and a crown as wide at each height as it is in the picture (solids() in paint.inc). */
typedef struct { int16_t x, y; uint8_t kind, flip, deep, r, top; } Tree;      /* the foot; deep: other trees stand in front, so its lower half is in their shade; r: half yards of crown, 0 = a ball does not notice it; top: half yards of height */
#define MAXTREE 900
#define PROF 12
static Tree *s_tree; static int s_ntree; static uint8_t (*s_prof)[PROF + 1];      /* for each plant: how wide it is in twelve steps from the foot up, 32 = widest; then the step where the crown begins */
static uint32_t s_shade[MAXROWS]; static uint16_t s_from[MAXROWS + 1]; static float s_treemax; static void plant_all(void);      /* s_shade: a bit for every 8 x 8 yards with a crown over it; s_from: the first tree in each row */
enum { B_REST, B_FLY, B_ROLL, B_IN, B_WET, B_OUT };
enum { EV_LAND = 1, EV_TREE = 2, EV_LIP = 4, EV_IN = 8, EV_WET = 16, EV_OUT = 32, EV_TRUNK = 64, EV_LEAF = 128 };
typedef struct { float x, y, z, vx, vy, vz, ax, ay, wx, wy, bite, sx, sy, dryx, dryy, t, rollt; uint8_t st, evk, bounced, hit, ghost, see, hits, wait, chip, inleaf, lip, hops, ported; uint32_t ev, mag; float evv, leaf; } Ball;      /* ax, ay: bending in the air; wx, wy: wind; ev: what happened since somebody looked; ghost: the aiming line, which goes through everything and only notes in `see` what is there: 1 branches overhead, 2 leaves, 3 a trunk; leaf: yards of leaves so far */
typedef struct { uint8_t club, putt; float sx, sy, aim, power, err; } Shot;      /* sx, sy: spin, as where the ball is struck, -2..2 (right: curves left; high: runs on; low: stops); err: how far off the mark, in degrees */
typedef struct { uint8_t n, dir; } Wind;      /* dir: eighths, 0 = blows up the screen */
static const float DIRX[8] = { 0, .7071f, 1, .7071f, 0, -.7071f, -1, -.7071f }, DIRY[8] = { -1, -.7071f, 0, .7071f, 1, .7071f, 0, -.7071f };
static float club_carry(int c, int lie) { const int k = CLUB[c].kind; const float w = GROUND[lie].wood, i = GROUND[lie].iron, z = GROUND[lie].wedge; return carry_of(c) * (k == C_WOOD ? w : k == C_HYBRID ? (i * 3 + z) * .25f + (lie == ROUGH ? .03f : 0) : k == C_IRON ? i : c >= SW && lie == SAND ? .95f : c >= SW && lie == DEEP ? .9f : z); }
/* what a ball lies on. Another hole's green plays like fairway: nobody putts to a flag 300 yards off */
static int lie_at(float x, float y) { const int k = kind_at(x, y); return k == GREEN && (x - s_pinx) * (x - s_pinx) + (y - s_piny) * (y - s_piny) > 55 * 55 ? FAIR : k; }
/* how steep the ground is at a ball: along the aim (+ uphill) and across it (+ rising to the right) */
static void lie_slope(float x, float y, float aim, float *fwd, float *side) { float gx, gy, s = sinf(aim), c = cosf(aim); height(x, y, &gx, &gy); *fwd = gx * s - gy * c; *side = gx * c + gy * s; }
/* speed along the ground and up at full power, with the spin and the slope under the ball */
#define LOW 32      /* with the club: a chip, which flies as far but lower */
static void full_speed(int club, int lie, float sy, float fwd, float *vh, float *vz) {
    const int low = club & LOW; club &= LOW - 1;
    float T = air_of(club), k = sqrtf(club_carry(club, lie) / carry_of(club)), h = carry_of(club) / T * k, v = GRAV * T * .5f * k; if (sy > 0) v *= 1 - .075f * sy; else { v *= 1 - .03f * sy; h *= 1 + .03f * sy; }
    float t = .6f * atanf(fwd), s = sinf(t), c = cosf(t); *vh = h * c - v * s; *vz = v * c + h * s; if (low) { *vh *= 1.12f; *vz /= 1.12f; } if (*vz < 3) *vz = 3;
}
/* Chips (the shortest wedge with a shorter bar, Shot.putt) run on after they land, about half as far again as they flew on a level green; not out of a bunker. What a landing keeps of the speed along the ground: */
static int is_chip(const Shot *s, int lie) { return s->putt && s->club == s_low && lie != SAND; }
static float chip_keep(int k, float spin) { const float v = (k == GREEN ? .50f : .42f) - spin; return v < .06f ? .06f : v > .8f ? .8f : v; }
static int short_grass(int k) { return k == GREEN || k == FAIR || k == TEE || k == APRON; }
static float chip_run(float vh, float vz, int k) {      /* how far it hops and rolls after landing on level ground like that */
    float run = 0; const int nice = short_grass(k); for (int i = 0; i < 4; i++) { vh *= nice ? i ? .85f : chip_keep(k, 0) : GROUND[k].keep; vz *= GROUND[k].e; if (vz < 1.3f) break; run += 2 * vh * vz / GRAV; } return run + vh * vh / (2 * GROUND[k].mu); }
static void strike(Ball *b, float x, float y, const Shot *s, int lie, Wind w) {
    memset(b, 0, sizeof *b); b->x = b->dryx = b->sx = x; b->y = b->dryy = b->sy = y; b->z = height(x, y, 0, 0); float a = s->aim + s->err * .0174533f, sn = sinf(a), cs = -cosf(a);
    if (s->club == PUTTER) { float v = sqrtf(2 * GROUND[GREEN].mu * PUTTFT[s->putt] / 3.0f * s->power); b->vx = v * sn; b->vy = v * cs; b->st = B_ROLL; b->bite = 0; return; }
    float f, side, vh, vz, q = sqrtf(s->power < .01f ? .01f : s->power); lie_slope(x, y, s->aim, &f, &side); const int chip = is_chip(s, lie); full_speed(s->club | (chip ? LOW : 0), lie, s->sy, f, &vh, &vz); vh *= q; vz *= q; b->vx = vh * sn; b->vy = vh * cs; b->vz = vz; b->st = B_FLY;
    float bend = -1.6f * s->sx - 20 * side + s->err * .12f; if (side > .3f || side < -.3f) bend = -1.6f * s->sx - (side > 0 ? 6 : -6) + s->err * .12f; b->ax = -bend * cs; b->ay = bend * sn; b->bite = -s->sy * (.03f + CLUB[s->club].bite * .5f) + CLUB[s->club].bite; if (s->sy > 0) b->bite = CLUB[s->club].bite - .16f * s->sy; if (chip) { b->chip = 1; b->bite = s->sy * (s->sy > 0 ? -.09f : -.17f); }
    b->wx = DIRX[w.dir] * w.n * WINDK; b->wy = DIRY[w.dir] * w.n * WINDK;
}
#include "magic.inc"
static inline uint32_t hash2(int x, int y) { uint32_t h = (uint32_t)x * 0x9E3779B1u ^ (uint32_t)y * 0x85EBCA77u; h ^= h >> 15; h *= 0x2C1B3C6Du; return h ^ h >> 13; }
/* One step of a ball among trees. A trunk stops it dead or sends it off sideways. Leaves slow it a little for every yard, and in every yard it may meet a branch, more likely near the trunk:
 * so a ball that clips the edge of a crown mostly gets through, one into the heart of it mostly does not, and under the branches there is nothing but the trunk. */
static NOINL void meet_trees(Ball *b, float ground) {
    if (b->wait) b->wait--; const int cx = (int)b->x >> 3, cy = (int)b->y >> 3; b->see = 0; if (b->mag & M_GHOST || b->x < 0 || b->y < 0 || cx > 31 || cy >= H->rows || !(s_shade[cy] >> cx & 1)) { b->inleaf = 0; return; }
    const float z = b->z - ground, sx = b->vx * STEP, sy = b->vy * STEP, s2 = sx * sx + sy * sy; int in = 0; const int lo = cy > 2 ? cy - 2 : 0; if (z > s_treemax) { b->inleaf = 0; return; }
    const int eats = b->mag & (M_FIRE | M_CANNON); for (int i = s_from[lo]; i < s_ntree && s_tree[i].y < b->y + 16; i++) {
        const Tree *t = &s_tree[i]; const float R = t->r * .5f, top = t->top * .5f, dx = b->x - t->x, dy = b->y - t->y, d2 = dx * dx + dy * dy; if (!t->r || z >= top || d2 > (R + 1) * (R + 1)) continue; if (eats && (b->mag & M_FIRE || top < 11)) { if (b->ghost) continue; Tree *q = &s_tree[i]; q->r = 0; q->flip |= b->mag & M_FIRE ? 2 : 4; b->ev |= b->mag & M_FIRE ? EV_BURN : EV_FELL; continue; }      /* burnt or knocked down: it is gone */
       
        const uint8_t *p = s_prof[t->kind]; int step = (int)(z * PROF / top); if (step < 0) step = 0; const int crown = p[PROF]; const float w = R * p[step] / 32; if (d2 < R * R && b->see < 1) b->see = 1;
        if (step <= crown + (PROF - crown) / 2) {      /* the trunk, up into the middle of the crown; the nearest point of this step to it */
            float q = s2 > 0 ? (dx * sx + dy * sy) / s2 : 0; q = q < 0 ? 0 : q > 1 ? 1 : q; const float nx = dx - sx * q, ny = dy - sy * q, thick = .20f + .018f * top + (b->ghost ? .45f : 0); float d = sqrtf(nx * nx + ny * ny);
            if (d < thick) { if (b->ghost) b->see = 3; else { if (d < .01f) d = .01f; const float ux = nx / d, uy = ny / d, vn = b->vx * ux + b->vy * uy; b->x = t->x + ux * (thick + .03f); b->y = t->y + uy * (thick + .03f);
                if (vn < 0) { const float back = b->mag & M_RUBBER ? 2 : 1.45f, kept = b->mag & M_RUBBER ? .95f : .6f; b->vx = (b->vx - back * vn * ux) * kept; b->vy = (b->vy - back * vn * uy) * kept; b->vz *= .5f; if (vn < -1) { b->ev |= EV_TRUNK; b->hit = b->bounced = 1; } } return; } } }
        if (b->st != B_FLY || step < crown || d2 > w * w || (b->x - b->sx) * (b->x - b->sx) + (b->y - b->sy) * (b->y - b->sy) < 9) continue;      /* the first three yards are clear: there is room to swing */
        const float v = sqrtf(s2 + b->vz * b->vz * STEP * STEP); in = 1; b->leaf += v; if (b->ghost) { if (b->see < 2) b->see = 2; continue; }
        const float slow = 1 - .035f * v; b->vx *= slow; b->vy *= slow; if (b->vz > 0) b->vz *= slow; if (!b->inleaf) b->ev |= EV_LEAF;
        const uint32_t h = hash2((int)(b->x * 16) + i * 31, (int)(b->y * 16) + (int)(b->z * 16) * 977); if (b->wait || b->hits > 3 || (h & 4095) > 4096 * v * (.05f + .10f * (1 - sqrtf(d2) / (w + .01f)))) continue;
        const float keep = .12f + .45f * (h >> 12 & 255) / 255, turn = ((h >> 20 & 255) / 127.5f - 1) * 1.1f, c = cosf(turn), s = sinf(turn), u = b->vx; b->vx = (u * c - b->vy * s) * keep; b->vy = (u * s + b->vy * c) * keep; b->vz = b->vz > 0 ? b->vz * .25f : b->vz * .5f; b->hits++; b->wait = 10; b->hit = b->bounced = 1; b->ev |= EV_TREE; }
    b->inleaf = in;
}
static HOT(ball_step) void ball_step(Ball *b) {
    const float dt = STEP; b->t += dt; const int magic = b->mag || MG.on;
    if (b->st == B_FLY) {
        const float g = s_gfly; if (magic) magic_air(b);
        if (!b->bounced) { b->vx += (b->ax + b->wx) * dt; b->vy += (b->ay + b->wy) * dt; }
        b->x += b->vx * dt; b->y += b->vy * dt; b->z += b->vz * dt - .5f * g * dt * dt; b->vz -= g * dt; int k = kind_at(b->x, b->y); if (k != WATER) { b->dryx = b->x; b->dryy = b->y; } if (b->z > s_hmax + s_treemax) return;
        float gx, gy, h = height(b->x, b->y, &gx, &gy);
        meet_trees(b, h);
        if (b->z > h) return;
        b->z = h; if (magic && magic_land(b, k)) return; if (k == WATER) { b->st = B_WET; b->ev |= EV_WET; return; } if (k == OUTB) { b->st = B_OUT; b->ev |= EV_OUT; return; }
        { float dx = b->x - s_pinx, dy = b->y - s_piny; if (magic) { float fx, fy; const float d = near_flag(b->x, b->y, &fx, &fy); dx = d / MG.cup; dy = 0; if (!b->ghost && d / MG.cup < .45f && fx != s_pinx - b->x) { const float u_ = s_pinx, v_ = s_piny; s_pinx = MG.x2; s_piny = MG.y2; MG.x2 = u_; MG.y2 = v_; } } if (dx * dx + dy * dy < .2f) { b->st = B_IN; b->ev |= EV_IN; return; } }
        float il = 1 / sqrtf(1 + gx * gx + gy * gy), nx = -gx * il, ny = -gy * il, nz = il, vn = b->vx * nx + b->vy * ny + b->vz * nz, tx = b->vx - vn * nx, ty = b->vy - vn * ny, tz = b->vz - vn * nz; b->ev |= EV_LAND; b->evk = k; b->evv = -vn; if (vn > 0) vn = 0;
        float keep = GROUND[k].keep, e = GROUND[k].e; if (!b->bounced && (k == GREEN || k == FAIR || k == TEE)) { keep -= b->bite * (k == GREEN ? 1.3f : .8f); } if (b->chip && !b->hit && short_grass(k)) keep = b->bounced ? .85f : chip_keep(k, b->bite); b->bounced = 1; vn *= -e; b->vx = tx * keep + vn * nx; b->vy = ty * keep + vn * ny; b->vz = tz * keep + vn * nz;
        if (vn < 1.3f) { b->st = B_ROLL; b->vz = 0; } return;
    }
    if (b->st != B_ROLL) return;
    float gx, gy; b->z = height(b->x, b->y, &gx, &gy); int k = kind_at(b->x, b->y); if (magic && magic_roll(b, k)) return; if (k == WATER) { b->st = B_WET; b->ev |= EV_WET; return; } if (k == OUTB) { b->st = B_OUT; b->ev |= EV_OUT; return; } b->dryx = b->x; b->dryy = b->y;
    b->rollt += dt; float mu = b->mag & M_RUN ? GROUND[k].mu * .42f : GROUND[k].mu, v = sqrtf(b->vx * b->vx + b->vy * b->vy); if (b->rollt > 6) mu *= 1 + (b->rollt - 6);      /* nothing rolls for ever */
    float px = -SLOPE * gx, py = -SLOPE * gy, pull = sqrtf(px * px + py * py); if (v < .22f && pull <= mu) { b->st = B_REST; b->vx = b->vy = 0; return; }
    if (v > .001f) { float d = mu * dt; if (d > v) d = v; b->vx -= b->vx / v * d; b->vy -= b->vy / v * d; } b->vx += px * dt; b->vy += py * dt; b->x += b->vx * dt; b->y += b->vy * dt; meet_trees(b, b->z);
    if (magic && MG.two && !b->ghost) { float fx, fy; if (near_flag(b->x, b->y, &fx, &fy) < CUPR * MG.cup && fabsf(fx - (s_pinx - b->x)) > .5f) { const float u_ = s_pinx, v_ = s_piny; s_pinx = MG.x2; s_piny = MG.y2; MG.x2 = u_; MG.y2 = v_; } }
    float dx = b->x - s_pinx, dy = b->y - s_piny, d2 = (dx * dx + dy * dy) / (MG.cup * MG.cup); if (d2 < CUPR * CUPR) { if (v < CUPV * MG.cup * (1 - .45f * d2 / (CUPR * CUPR)) || (MG.lipin && !b->ghost)) { b->st = B_IN; b->x = s_pinx; b->y = s_piny; b->ev |= EV_IN; } else if (!b->lip) { b->lip = 1; b->vx *= .72f; b->vy *= .72f; } }
    else if (b->lip == 1) { b->lip = 2; b->ev |= EV_LIP; }      /* it touched the hole and got away: only now has it lipped out. Most that touch too fast are slowed and drop */
}
static int ball_moving(const Ball *b) { return b->st == B_FLY || b->st == B_ROLL; }
static void run_out(Ball *b) { int n = 0; while (ball_moving(b) && n++ < 6000) ball_step(b); if (ball_moving(b)) b->st = B_REST; }
/* What the numbers on the screen come from. "Plays like": the power (1 = full) that lands a ball `d` yards away and `dh` higher, times what the club carries from here on the flat. */
static float need_power(int club, int lie, float sy, float fwd, float d, float dh) {
    float vh, vz; full_speed(club, lie, sy, fwd, &vh, &vz); float lo = 0, hi = 4;
    for (int i = 0; i < 18; i++) { float p = (lo + hi) * .5f, q = sqrtf(p), u = vz * vz * p - 2 * s_gfly * dh; if (u < 0 || vh * q * (vz * q + sqrtf(u)) / s_gfly < d) lo = p; else hi = p; } return hi;
}
/* where to put the ball after water: where it crossed the edge, a step back */
static void drop_spot(const Ball *b, float *x, float *y) {
    float dx = b->sx - b->dryx, dy = b->sy - b->dryy, d = sqrtf(dx * dx + dy * dy); if (d < 1) d = 1; dx /= d; dy /= d; for (int i = 3; i < 60; i++) { float u = b->dryx + dx * i, v = b->dryy + dy * i, gx, gy; if (i >= d) break; int k = kind_at(u, v); if (k == WATER || k == TREE || k == OUTB || k == ROAD) continue; height(u, v, &gx, &gy); if (SLOPE * sqrtf(gx * gx + gy * gy) > GROUND[k].mu) continue; *x = u; *y = v; return; } *x = b->sx; *y = b->sy;
}
/* the easy way round: the next place to aim at. Returns 1 if that is the flag */
static float route_left(int i) { float x = s_pinx, y = s_piny, s = 0; for (int k = H->nroute - 1; k >= i; k--) { s += hypotf(H->route[k][0] - x, H->route[k][1] - y); x = H->route[k][0]; y = H->route[k][1]; } return s; }
static int next_target(float bx, float by, int lie, int tee, float *tx, float *ty) {
    float far = 0, d = hypotf(s_pinx - bx, s_piny - by); for (int c = club_top(tee); c <= s_low; c = club_step(c, 1)) if (club_carry(c, lie) > far) far = club_carry(c, lie); *tx = s_pinx; *ty = s_piny; if (H->par == 3 || d < far + 8) return 1;
    float left = 1e9f; for (int i = 0; i < H->nroute; i++) { float q = hypotf(H->route[i][0] - bx, H->route[i][1] - by) + route_left(i); if (q < left) left = q; }
    int best = -1; for (int i = 0; i < H->nroute; i++) { float q = hypotf(H->route[i][0] - bx, H->route[i][1] - by); if (q > far * .45f && q < far + 40 && route_left(i) < left - 40) best = i; } if (best < 0) return 1; *tx = H->route[best][0]; *ty = H->route[best][1]; return 0;
}
static int suggest_club(float bx, float by, int lie, int tee, float tx, float ty, int pin) {
    float d = hypotf(tx - bx, ty - by), dh = height(tx, ty, 0, 0) - height(bx, by, 0, 0), aim = atan2f(tx - bx, by - ty), f, s; lie_slope(bx, by, aim, &f, &s); if (lie == GREEN) return PUTTER; if (lie == SAND && d < 60) return s_low;
    const int top = club_top(tee); int best = top; float far = 0; for (int c = s_low; c >= top; c = club_step(c, -1)) { float p = need_power(c, lie, 0, f, d - (pin ? 3 : 12), dh); if (p <= 1.0f) return c; if (1 / p > far) { far = 1 / p; best = c; } } return best;
}
static int suggest_putt(float d_ft, float up_ft) { float d = d_ft + up_ft * SLOPE / GROUND[GREEN].mu; for (int i = 0; i < 5; i++) if (d * 1.12f + .8f <= PUTTFT[i]) return i; return 4; }
static const Hole *hole_ptr(int n);
static void hole_load(int n, int pin) { H = hole_ptr(n); s_pinx = H->pin[pin][0]; s_piny = H->pin[pin][1]; s_hmax = 0; for (int i = 0; i < H->rows * 32; i++) if (H->high[i] * .01f > s_hmax) s_hmax = H->high[i] * .01f; if (s_painted != n) { s_painted = n; outline(); plant_all(); } }
/* The swing: one = a full bar. How far off the mark the third press may be, and what it costs. e > 0: too early, stopped to the right of the mark, and the ball goes right. */
#define UPSPEED 1.0f        /* bars a second */
#define PUTTUP 1.05f
#define OVER 1.10f          /* the bar goes this far */
#define MISSED -.20f
static float down_speed(float p) { float v = p / .6f; return v > 1 ? 1 : v < .14f ? .14f : v; }
static float s_mark = 1, s_calm = 1;      /* the roguelike: a wider white mark, a slower marker */
static float fair_zone(float p) { return (p > 1.005f ? .010f : .025f) * s_mark; }
static void swing_result(float p, float e, float *power, float *deg) { float a = fabsf(e) - fair_zone(p); if (a < 0) a = 0; float d = a * (p > 1.005f ? 260 : 200); if (d > 20) d = 20; *deg = e < 0 ? -d : d; *power = p * (1 - (a > .17f ? .17f : a) * 1.4f); }
