/* Boostball: what the arena is made of. The outline is a rectangle with round corners; every surface (stands, roof, adverts, glass) runs all
 * the way round it at some distance out and some height. Included by game.c. */
#include "crowd_blue.h"
#include "crowd_orange.h"
#include "crowd_blue_up.h"
#include "crowd_orange_up.h"
#include "boards.h"
#include "ribbon.h"
#include "roof.h"
#include "boxes.h"
#include "netting.h"
#include "shine.h"
#include "sky_city.h"
#include "crowd_blue_day.h"
#include "crowd_orange_day.h"
#include "crowd_blue_up_day.h"
#include "crowd_orange_up_day.h"
#include "sky_dusk.h"
#include "sky_day.h"
#include "sky_neon.h"
#include "containers.h"
#include "fence.h"
#include "roof_day.h"
#include "neon.h"
#include "beam.h"

/* the outline: pieces with outward directions at both ends, and how far round each starts, in metres */
typedef struct { float x0, z0, x1, z1; Vec3 n0, n1; float at, len; int8_t end, corner; } Seg;      /* end: 0 blue's half, 1 orange's */
#define MAXSEG 20
static Seg seg[MAXSEG]; static int nseg;
static void seg_add(float x0, float z0, float x1, float z1, Vec3 n0, Vec3 n1, int corner) {
    float at = nseg ? seg[nseg - 1].at + seg[nseg - 1].len : 0; seg[nseg] = (Seg){ x0, z0, x1, z1, n0, n1, at, sqrtf((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0)), (int8_t)(z0 + z1 > 0), (int8_t)corner }; nseg++;
}
static void corner_add(int sx, int sz, int rev) {
    const float ex = AW - CR, ez = AL - CR; const int N = 3;
    for (int i = 0; i < N; i++) {
        float a0 = (float)i / N * 1.5707963f, a1 = (float)(i + 1) / N * 1.5707963f; if (rev) { float t = 1.5707963f - a0; a1 = 1.5707963f - a1; a0 = t; }
        Vec3 n0 = v3(sx * cosf(a0), 0, sz * sinf(a0)), n1 = v3(sx * cosf(a1), 0, sz * sinf(a1)); seg_add(sx * ex + n0.x * CR, sz * ez + n0.z * CR, sx * ex + n1.x * CR, sz * ez + n1.z * CR, n0, n1, 1);
    }
}
static void screens(void);
static void perim_build(void) {      /* round once, from the middle of the right side */
    const float ex = AW - CR, ez = AL - CR; const Vec3 R = v3(1, 0, 0), L = v3(-1, 0, 0), F = v3(0, 0, 1), B = v3(0, 0, -1); nseg = 0;
    seg_add(AW, 0, AW, ez, R, R, 0); corner_add(1, 1, 0); seg_add(ex, AL, -ex, AL, F, F, 0); corner_add(-1, 1, 1); seg_add(-AW, ez, -AW, 0, L, L, 0);
    seg_add(-AW, 0, -AW, -ez, L, L, 0); corner_add(-1, -1, 0); seg_add(-ex, -AL, ex, -AL, B, B, 0); corner_add(1, -1, 1); seg_add(AW, -ez, AW, 0, R, R, 0);
}
/* the stands behind each goal sit further back (blending round the corners), so the camera has room behind a car that is deep in its own goal */
static Vec3 seg_pt(const Seg *s, int end, float d, float y) { Vec3 n = end ? s->n1 : s->n0; if (d > 0) d += END_PUSH * n.z * n.z; return end ? v3(s->x1 + n.x * d, y, s->z1 + n.z * d) : v3(s->x0 + n.x * d, y, s->z0 + n.z * d); }

/* ---- the pitch: markings and light, a quarter of it, made once ---------- */
static uint16_t s_floor[FG_W * FG_H];
static float line_d(float x, float z, float x0, float z0, float x1, float z1) { float dx = x1 - x0, dz = z1 - z0, t = clampf(((x - x0) * dx + (z - z0) * dz) / (dx * dx + dz * dz), 0, 1); return hypotf(x - x0 - dx * t, z - z0 - dz * t); }
static void floor_build(void) {
    for (int j = 0; j < FG_H; j++) for (int i = 0; i < FG_W; i++) {
        float x = i * .25f, z = j * .25f, d = z, q; const float bz = AL - 5;
#define NEAR_(e) (q = (e), d = q < d ? q : d)
        NEAR_(fabsf(hypotf(x, z) - 4)); NEAR_(hypotf(x, z) - .22f); NEAR_(line_d(x, z, 0, bz, 6.5f, bz)); NEAR_(line_d(x, z, 6.5f, bz, 6.5f, AL)); NEAR_(line_d(x, z, 0, AL, GW, AL));
        if (z < bz) NEAR_(fabsf(hypotf(x, z - (AL - 3.2f)) - 3.4f));                                        /* the arc outside the box */
        for (int k = 0; k < NPAD; k++) if (pad[k].x >= -.01f && pad[k].z >= -.01f) NEAR_(fabsf(hypotf(x - pad[k].x, z - pad[k].z) - (pad[k].big ? 1.25f : .72f)));
        d = (d - .1f) * 64 + 128; float l = .62f; static const float P[4][3] = { { 6.5f, 5.5f, 6.5f }, { 7, 16, 6 }, { 0, 0, 6 }, { 0, 21, 5 } };      /* pools of light */
        for (int k = 0; k < 4; k++) { float r = hypotf(x - P[k][0], z - P[k][1]) / P[k][2]; l += .34f * expf(-r * r); }
        float w = AW - x < AL - z ? AW - x : AL - z; if (z < AL && w < 2.5f) l *= .8f + .08f * w;                    /* the boards keep a little light off the edge */
        s_floor[j * FG_W + i] = (uint16_t)((uint16_t)clampf(l * 240, 0, 240) << 8 | (uint16_t)clampf(d, 0, 255));
    }
    s_fgrid = s_floor;
}
/* ---- the four arenas, one for each league; the walls and the goals are in the same place in all of them */
typedef struct { const char *name; const MoteImage *sky; uint16_t grass[2], line, step; float tint, dark, light; uint8_t day, glow; float amb[3], sun[3], ring[3], low[3], ground[3]; Vec3 sundir; } Venue;
static const Venue VENUE[4] = {
    { "THE YARD", &sky_dusk_img, { MOTE_RGB565(84, 86, 104), MOTE_RGB565(74, 76, 95) }, MOTE_RGB565(255, 206, 96), MOTE_RGB565(70, 50, 62), .24f, .46f, .74f, 0, GL_WARM, { .56f, .46f, .52f }, { .85f, .56f, .34f }, { 1.4f, .95f, .55f }, { .42f, .22f, .26f }, { .16f, .14f, .17f }, { .75f, .5f, -.43f } },
    { "CITY STADIUM", &sky_city_img, { MOTE_RGB565(58, 158, 84), MOTE_RGB565(44, 134, 72) }, MOTE_RGB565(236, 244, 250), MOTE_RGB565(44, 48, 70), .34f, .42f, .74f, 0, GL_WARM, { .46f, .50f, .62f }, { .62f, .60f, .54f }, { 1.5f, 1.45f, 1.3f }, { .16f, .17f, .30f }, { .10f, .30f, .14f }, { .3f, .85f, -.4f } },
    { "NATIONAL PARK", &sky_day_img, { MOTE_RGB565(112, 184, 72), MOTE_RGB565(88, 162, 62) }, MOTE_RGB565(255, 255, 255), MOTE_RGB565(150, 160, 178), .20f, .66f, .42f, 1, GL_HOT, { .62f, .68f, .78f }, { .75f, .70f, .58f }, { .9f, .95f, 1.0f }, { .45f, .62f, .85f }, { .22f, .38f, .14f }, { .45f, .8f, -.4f } },
    { "WORLD ARENA", &sky_neon_img, { MOTE_RGB565(30, 92, 112), MOTE_RGB565(24, 74, 98) }, MOTE_RGB565(130, 250, 255), MOTE_RGB565(255, 70, 200), .24f, .40f, .84f, 0, GL_HOT, { .46f, .46f, .68f }, { .55f, .55f, .62f }, { 1.3f, 1.2f, 1.7f }, { .34f, .14f, .50f }, { .06f, .24f, .32f }, { .3f, .85f, -.4f } },
};
static struct { float amb[3], sun[3], ring[3], low[3], ground[3]; float ring_y; } LIT;      /* what falls on the cars and the ball */
static void floor_colours(void) {      /* mown stripes, each end tinted toward the team defending it */
    const Venue *v = &VENUE[g_venue]; g_sun = v3_norm(v->sundir); memcpy(LIT.amb, v->amb, sizeof v->amb * 5); LIT.ring_y = .40f; mote->scene_set_sun(g_sun);
    for (int i = 0; i < FZ; i++) {
        float z = (i + .5f) * .5f - 25, t = clampf((fabsf(z) - 7) / 15, 0, 1) * (mc.puck ? .2f : v->tint), ins = fabsf(z) > AL; int st = (int)floorf((z + AL) / 3.5f) & 1; const uint16_t *tc = TEAM_COL[z > 0];
        uint16_t b = mc.puck ? (st ? MOTE_RGB565(206, 226, 244) : MOTE_RGB565(190, 214, 238)) : v->grass[st]; b = lerp565(b, tc[0], t); if (ins) b = lerp565(TEAM_DARK[z > 0], tc[0], .25f);
        for (int k = 0; k < 32; k++) s_fl[i][k] = shade(b, v->dark + k * v->light * (1 / 31.f));
    }
    s_fline = ax5(mc.puck ? MOTE_RGB565(214, 44, 56) : v->line);
}

/* ---- surfaces ----------------------------------------------------------- */
static ATex T_CROWD[2][2][2], T_BOARDS, T_RIBBON, T_ROOF[2], T_BOXES, T_NET, T_SHINE, T_CONT, T_FENCE, T_NEON, T_BEAM, T_SCREEN; static uint8_t s_scr[32 * 16]; static uint16_t s_scrp[6]; static const uint8_t *s_sky; static const uint16_t *s_skyp;
static ATex atex(const MoteImage *im, int lw, int lh) { return (ATex){ im->indices, im->palette, (uint8_t)lw, (uint8_t)lh, (uint8_t)(lh < 5 ? lh : 5) }; }
/* a strip of the way round between two (distance out, height) edges; su, sv: dots a metre; seen only from inside */
static float s_slide;      /* moving words */
static void strip(const Seg *s, float d0, float y0, float d1, float y1, const ATex *t, float su, float v0, float v1, int kind, uint16_t col) {
    Vec3 p[4] = { seg_pt(s, 0, d0, y0), seg_pt(s, 1, d0, y0), seg_pt(s, 1, d1, y1), seg_pt(s, 0, d1, y1) }, N = v3_cross(v3_sub(p[1], p[0]), v3_sub(p[3], p[0]));
    if (v3_dot(N, v3_sub(s_ac, p[0])) <= 0) return;
    Vec3 dir = v3_norm(v3(s->x1 - s->x0, 0, s->z1 - s->z0)); float uv[4][2]; for (int i = 0; i < 4; i++) { uv[i][0] = (s->at + v3_dot(v3_sub(p[i], v3(s->x0, p[i].y, s->z0)), dir)) * -su + s_slide; uv[i][1] = i < 2 ? v0 : v1; }
    ap_add(p, uv, 4, kind, t, col);
}
static void flatq(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int kind, const ATex *t, float u1, float v1, uint16_t col) { Vec3 p[4] = { a, b, c, d }; const float uv[4][2] = { { 0, 0 }, { u1, 0 }, { u1, v1 }, { 0, v1 } }; ap_add(p, uv, 4, kind, t, col); }
#define KB_H   1.1f      /* adverts */
#define T1_D0  3.6f      /* lower stand */
#define T1_Y0  0.6f
#define T1_D1  9.0f
#define T1_Y1  5.4f
#define BAL_Y  6.5f      /* the lit strip between the stands */
#define T2_D0  9.2f      /* upper stand */
#define T2_D1 14.5f
#define T2_Y1 11.5f
#define ROOF_Y 14.0f
static float g_cheer;     /* crowd on its feet (seconds left) */
static const ATex *stand(const Seg *s, int k) { int up = g_cheer > 0 && (g_state != ST_GOAL || g_goal_team == s->end) && ((int)(g_time * 6 + k * .5f) & 1); return &T_CROWD[VENUE[g_venue].day][(int)s->end][up]; }

/* fine lines with soft edges: the frame of the glass, the lights along the adverts */
typedef struct { float x0, y0, x1, y1; uint16_t col; uint8_t a; } ALine;
#define MAXAL 72
static ALine s_al[MAXAL]; static int s_nal;
static void al_add(Vec3 a, Vec3 b, uint16_t col, float w) {
    if (s_nal >= MAXAL) return; Vec3 p[2] = { v3_sub(a, s_ac), v3_sub(b, s_ac) }; for (int i = 0; i < 2; i++) p[i] = v3(v3_dot(p[i], s_ab.r[0]), v3_dot(p[i], s_ab.r[1]), v3_dot(p[i], s_ab.r[2]));
    if (p[0].z < .3f && p[1].z < .3f) return; for (int i = 0; i < 2; i++) if (p[i].z < .3f) p[i] = v3_lerp(p[i], p[1 - i], (.3f - p[i].z) / (p[1 - i].z - p[i].z));
    float k0 = s_afoc / p[0].z, k1 = s_afoc / p[1].z, t = w * (k0 + k1) * .5f; ALine *l = &s_al[s_nal]; l->x0 = 64 + p[0].x * k0; l->y0 = 64 - p[0].y * k0; l->x1 = 64 + p[1].x * k1; l->y1 = 64 - p[1].y * k1; l->col = col; l->a = (uint8_t)(clampf(t, .18f, 1) * 32);
    if ((l->x0 < 0 && l->x1 < 0) || (l->x0 > 127 && l->x1 > 127) || (l->y0 < 0 && l->y1 < 0) || (l->y0 > 127 && l->y1 > 127)) return; s_nal++;
}
static void al_paint(uint16_t *fb, int y0, int y1) {
    for (int i = 0; i < s_nal; i++) {
        const ALine *l = &s_al[i]; float dx = l->x1 - l->x0, dy = l->y1 - l->y0; const uint32_t c = ax5(l->col); const int steep = fabsf(dy) > fabsf(dx);
        float a0 = steep ? l->y0 : l->x0, a1 = steep ? l->y1 : l->x1, b0 = steep ? l->x0 : l->y0, b1 = steep ? l->x1 : l->y1; if (a0 > a1) { float t = a0; a0 = a1; a1 = t; t = b0; b0 = b1; b1 = t; }
        float g = a1 - a0 > .01f ? (b1 - b0) / (a1 - a0) : 0; int s = (int)ceilf(clampf(a0 - .5f, 0, 127)), e = (int)clampf(a1 - .5f, -1, 127); if (steep) { if (s < y0) s = y0; if (e > y1 - 1) e = y1 - 1; }
        for (int a = s; a <= e; a++) { float b = b0 + (a + .5f - a0) * g - .5f; int q = (int)floorf(b), f = (int)((b - q) * l->a); for (int k = 0; k < 2; k++) { int x = steep ? q + k : a, y = steep ? a : q + k; if (x < 0 || x > 127 || y < y0 || y >= y1) continue; uint16_t *o = fb + y * 128 + x; *o = a565(amix(ax5(*o), c, (uint32_t)(k ? f : l->a - f))); } }
    }
}

/* the sky, all the way round */
static ARENA_HOT void sky_paint(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) {
        float yv = (63.5f - y) / s_afoc; Vec3 h = v3_add(s_ab.r[2], v3_scale(s_ab.r[1], yv)); uint16_t *o = fb + y * 128; int U = 0, V = 0, dU = 0, dV = 0; if (h.y < -.02f) { for (int x = 0; x < 128; x++) o[x] = MOTE_RGB565(16, 18, 30); continue; }
        for (int s = 0; s <= 4; s++) {
            Vec3 d = v3_add(h, v3_scale(s_ab.r[0], (s * 32 - 64) / s_afoc)); float az = atan2f(d.x, d.z), el = d.y / sqrtf(d.x * d.x + d.z * d.z); int u = (int)(az * (512 / TPI) * 65536), v = (int)((63 - el * 62) * 65536); if (v < 0) v = 0;
            if (s) { int w = u - U; if (w < -(256 << 16)) w += 512 << 16; if (w > 256 << 16) w -= 512 << 16; dU = w >> 5; dV = (v - V) >> 5; for (int x = s * 32 - 32; x < s * 32; x++, U += dU, V += dV) { int j = V >> 16; o[x] = s_skyp[s_sky[(j < 0 ? 0 : j > 63 ? 63 : j) * 512 + (U >> 16 & 511)]]; } }
            U = u; V = v;
        }
    }
}
static void arena_back(uint16_t *fb, int y0, int y1) { sky_paint(fb, y0, y1); arena_paint(fb, y0, y1); al_paint(fb, y0, y1); }

/* the big screens over each end: the score, or GOAL, in lamps */
static void scr_text(const char *t, int x, int y, int c) {
    static const char AL_[] = "0123456789-GOAL"; static const uint8_t F[15][5] = { { 14, 17, 17, 17, 14 }, { 4, 12, 4, 4, 14 }, { 30, 1, 14, 16, 31 }, { 30, 1, 14, 1, 30 }, { 18, 18, 31, 2, 2 }, { 31, 16, 30, 1, 30 }, { 14, 16, 30, 17, 14 }, { 31, 1, 2, 4, 4 }, { 14, 17, 14, 17, 14 }, { 14, 17, 15, 1, 14 }, { 0, 0, 14, 0, 0 }, { 15, 16, 19, 17, 15 }, { 14, 17, 17, 17, 14 }, { 14, 17, 31, 17, 17 }, { 16, 16, 16, 16, 31 } };
    for (; *t; t++, x += 6) { const char *q = strchr(AL_, *t); if (!q) continue; for (int j = 0; j < 10; j++) for (int i = 0; i < 5; i++) if (F[q - AL_][j / 2] >> (4 - i) & 1 && x + i < 32) s_scr[(y + j) * 32 + x + i] = (uint8_t)c; }
}
static void screens(void) {
    s_scrp[0] = MOTE_RGB565(10, 12, 26); s_scrp[1] = TEAM_COL[0][1]; s_scrp[2] = TEAM_COL[1][1]; s_scrp[3] = 0xFFFF; s_scrp[4] = MOTE_RGB565(120, 130, 160); s_scrp[5] = TEAM_COL[g_goal_team & 1][0];
    const int goal = g_state == ST_GOAL; const int bg = goal && ((int)(g_time * 5) & 1) ? 5 : 0; for (int i = 0; i < 512; i++) s_scr[i] = (uint8_t)(i < 32 || i >= 480 || (i & 31) == 0 || (i & 31) == 31 ? 4 : bg);
    if (goal) scr_text("GOAL", 5, 3, 3); else { char b[2] = { (char)('0' + g_score[0] % 10), 0 }; scr_text(b, 5, 3, 1); scr_text("-", 13, 3, 3); b[0] = (char)('0' + g_score[1] % 10); scr_text(b, 21, 3, 2); }
    for (int e = -1; e <= 1; e += 2) { const float z = e * (AL + END_PUSH + 7.6f); flatq(v3(-e * 5.5f, 13.6f, z), v3(e * 5.5f, 13.6f, z), v3(e * 5.5f, 8.6f, z), v3(-e * 5.5f, 8.6f, z), AP_TEX, &T_SCREEN, 32, 16, 0); }
}

/* once a frame, when the camera has moved */
static void arena_setup(const Mat3 *b, Vec3 c, float fov) {
    s_ab = *b; s_ac = c; s_afoc = 64 / tanf(fov * .00872665f); s_nap = 0; s_nal = 0; const int n = nseg;
#define ALL for (int k = 0; k < n; k++)
    s_sky = VENUE[g_venue].sky->indices; s_skyp = VENUE[g_venue].sky->palette;
    if (g_venue == 0) {      /* a wall of containers with a low stand in front */
        ALL strip(&seg[k], 8.6f, .3f, 8.6f, 8.6f, &T_CONT, 7.7f, 64, 0, AP_TEX, 0);
        ALL strip(&seg[k], T1_D0, T1_Y0, 7.2f, 3.8f, stand(&seg[k], k), 8.89f, 64, 24, AP_TEX, 0);
    } else {
        const ATex *lit = g_venue == 3 ? &T_NEON : &T_RIBBON; const float run = g_venue == 3 ? g_time * 14 : 0;
        ALL strip(&seg[k], T2_D1, T2_Y1, T2_D1, ROOF_Y, &T_BOXES, 6.4f, 16, 0, AP_TEX, 0);
        ALL strip(&seg[k], T2_D0, BAL_Y, T2_D1, T2_Y1, stand(&seg[k], k), 8.89f, 64, 0, AP_TEX, 0);
        ALL strip(&seg[k], T2_D1, ROOF_Y, 8, ROOF_Y + 1.4f, &T_ROOF[VENUE[g_venue].day], 5, 0, 32, AP_TEX, 0);
        if (g_venue == 3) { s_slide = -run; ALL strip(&seg[k], 8, ROOF_Y + 1.2f, 8, ROOF_Y + 2.5f, &T_NEON, 6.2f, 8, 0, AP_TEX, 0); }
        s_slide = run; ALL strip(&seg[k], T1_D1, T1_Y1, T1_D1, BAL_Y, lit, 7.3f, 8, 0, AP_TEX, 0); s_slide = 0;
        ALL strip(&seg[k], T1_D0, T1_Y0, T1_D1, T1_Y1, stand(&seg[k], k + 3), 8.89f, 64, 0, AP_TEX, 0);
        screens();
        if (g_venue == 3) for (int i = 0; i < 8; i++) {      /* searchlights swinging over the roof */
            const float a = i * .7854f + .39f, sw = sinf(g_time * .5f + i * 1.9f) * .5f; const Vec3 o = v3(sinf(a) * (AW + 7), ROOF_Y + 1.4f, cosf(a) * (AL + 9)), d = v3(sinf(a + 1.57f) * sw * 24 - sinf(a) * 9, 26, cosf(a + 1.57f) * sw * 24 - cosf(a) * 9), r = v3_scale(v3_norm(v3_cross(d, v3_sub(s_ac, o))), 1), t = v3_add(o, d);
            flatq(v3_sub(t, v3_scale(r, 3.4f)), v3_add(t, v3_scale(r, 3.4f)), v3_add(o, v3_scale(r, .5f)), v3_sub(o, v3_scale(r, .5f)), AP_ADD, &T_BEAM, 15.4f, 63, 0);
        }
    }
    { const float X = AW + .2f, Z = AL + GD; Vec3 p[4] = { v3(-X, 0, -Z), v3(X, 0, -Z), v3(X, 0, Z), v3(-X, 0, Z) }; const float uv[4][2] = { { -X, -Z }, { X, -Z }, { X, Z }, { -X, Z } }; ap_add(p, uv, 4, AP_FLOOR, 0, 0); }
    const uint16_t conc = VENUE[g_venue].day ? MOTE_RGB565(120, 128, 146) : g_venue ? MOTE_RGB565(30, 33, 48) : MOTE_RGB565(58, 46, 62);
    ALL { const Seg *s = &seg[k]; int g = !s->corner && s->n0.z != 0; strip(s, g ? GD : 0, .3f, T1_D0, .3f, 0, 0, 0, 0, AP_FLAT, conc); strip(s, T1_D0, .3f, T1_D0, T1_Y0 + .5f, 0, 0, 0, 0, AP_FLAT, VENUE[g_venue].step); }
    for (int e = -1; e <= 1; e += 2) {      /* the nets */
        const float z0 = e * AL, z1 = e * (AL + GD); const uint16_t c = MOTE_RGB565(226, 232, 244); const float k = 36;
        if (c && s_ac.z * e < AL + GD) flatq(v3(-GW, 0, z1), v3(GW, 0, z1), v3(GW, GH, z1), v3(-GW, GH, z1), AP_NET, &T_NET, 2 * GW * k, GH * k, c);
        for (int sx = -1; sx <= 1; sx += 2) if (s_ac.x * sx < GW) flatq(v3(sx * GW, 0, z0), v3(sx * GW, 0, z1), v3(sx * GW, GH, z1), v3(sx * GW, GH, z0), AP_NET, &T_NET, GD * k, GH * k, c);
        if (s_ac.y < GH) flatq(v3(-GW, GH, z0), v3(GW, GH, z0), v3(GW, GH, z1), v3(-GW, GH, z1), AP_NET, &T_NET, 2 * GW * k, GD * k, c);
    }
    const int yard = g_venue == 0, wk = yard ? AP_NET : AP_ADD; const ATex *wall = yard ? &T_FENCE : &T_SHINE; const float ws = yard ? 16 : 6.4f; const uint16_t wc = MOTE_RGB565(176, 160, 170);
    ALL {
        const Seg *s = &seg[k]; const uint16_t led = TEAM_COL[(int)s->end][1], frame = VENUE[g_venue].day ? MOTE_RGB565(236, 242, 250) : yard ? MOTE_RGB565(150, 130, 150) : MOTE_RGB565(120, 140, 180);
        if (!s->corner && s->n0.z != 0) {      /* a goal in the middle of this one */
            Seg a = *s, b2 = *s, m = *s; float w = AW - CR, f = s->x0 > 0 ? 1 : -1; a.x1 = f * GW; b2.x0 = -f * GW; b2.at += w + GW; m.x0 = f * GW; m.x1 = -f * GW; m.at += w - GW;
            strip(&a, 0, 0, 0, KB_H, &T_BOARDS, 14.5f, 16, 0, AP_TEX, 0); strip(&b2, 0, 0, 0, KB_H, &T_BOARDS, 14.5f, 16, 0, AP_TEX, 0);
            strip(&a, 0, KB_H, 0, AH, wall, ws, 64, 0, wk, wc); strip(&b2, 0, KB_H, 0, AH, wall, ws, 64, 0, wk, wc); strip(&m, 0, GH, 0, AH, wall, ws, 38, 0, wk, wc);
        } else { strip(s, 0, 0, 0, KB_H, &T_BOARDS, 14.5f, 16, 0, AP_TEX, 0); strip(s, 0, KB_H, 0, AH, wall, ws, 64, 0, wk, wc); }
        Vec3 p = seg_pt(s, 0, 0, 0), q = seg_pt(s, 1, 0, 0); if (v3_dot(v3_cross(v3_sub(q, p), v3(0, 1, 0)), v3_sub(s_ac, p)) <= 0) continue;
        int np = s->corner ? 1 : 3; for (int i = 0; i < np; i++) { Vec3 a = v3_lerp(p, q, (float)i / np); al_add(v3(a.x, KB_H, a.z), v3(a.x, AH, a.z), frame, .09f); }
        al_add(v3(p.x, AH, p.z), v3(q.x, AH, q.z), MOTE_RGB565(200, 214, 240), .16f);
        if (s->corner || s->n0.z == 0) al_add(v3(p.x, KB_H, p.z), v3(q.x, KB_H, q.z), led, .16f);
    }
}
static void stadium_build(void) {
    perim_build(); floor_build(); const MoteImage *C[2][2][2] = { { { &crowd_blue_img, &crowd_blue_up_img }, { &crowd_orange_img, &crowd_orange_up_img } }, { { &crowd_blue_day_img, &crowd_blue_up_day_img }, { &crowd_orange_day_img, &crowd_orange_up_day_img } } };
    for (int i = 0; i < 8; i++) T_CROWD[i >> 2][i >> 1 & 1][i & 1] = atex(C[i >> 2][i >> 1 & 1][i & 1], 7, 6);
    T_BOARDS = atex(&boards_img, 8, 4); T_RIBBON = atex(&ribbon_img, 8, 3); T_ROOF[0] = atex(&roof_img, 6, 5); T_ROOF[1] = atex(&roof_day_img, 6, 5); T_BOXES = atex(&boxes_img, 6, 4); T_NET = atex(&netting_img, 6, 6); T_SHINE = atex(&shine_img, 6, 6); T_CONT = atex(&containers_img, 7, 6); T_FENCE = atex(&fence_img, 6, 6); T_NEON = atex(&neon_img, 8, 3); T_BEAM = atex(&beam_img, 4, 6); T_BEAM.mips = 2;
    T_SCREEN = (ATex){ s_scr, s_scrp, 5, 4, 1 };
}
/* floodlights along the edge of the roof; in the yard, on masts at the corners */
static void draw_lights(void) {
    if (g_venue && (g_cheer > 0 || g_state == ST_TITLE || g_state == ST_COUNT)) for (int i = 0; i < 2; i++) { const Seg *s = &seg[mote_rand() % nseg]; const float t = frand(), u = frand(); const int hi = mote_rand() & 1; mote->scene_add_billboard(v3_lerp(seg_pt(s, 0, hi ? T2_D0 + 5 * u : T1_D0 + 5 * u, (hi ? BAL_Y + 4.8f * u : T1_Y0 + 4.5f * u) + 1), seg_pt(s, 1, hi ? T2_D0 + 5 * u : T1_D0 + 5 * u, (hi ? BAL_Y + 4.8f * u : T1_Y0 + 4.5f * u) + 1), t), &glows_img, GL_HOT * 16, 0, 16, 16, 1.5f, MOTE_BLEND_ADD); }      /* cameras in the crowd */
    const int g = VENUE[g_venue].glow * 16; if (VENUE[g_venue].day) return;
    for (int k = 0; k < nseg; k++) {
        const Seg *s = &seg[k]; if (g_venue == 0) { if (s->corner && seg[(k + 1) % nseg].corner && seg[(k + nseg - 1) % nseg].corner) { Vec3 p = v3_lerp(seg_pt(s, 0, 8, 12), seg_pt(s, 1, 8, 12), .5f); for (int i = 0; i < 6; i++) mote->scene_add_billboard(v3_add(p, v3((i % 3 - 1) * 1.1f * s->n0.z, (i / 3) * 1.1f, -(i % 3 - 1) * 1.1f * s->n0.x)), &glows_img, g, 0, 16, 16, 2.6f, MOTE_BLEND_ADD); } continue; }
        int m = s->corner ? 1 : 4; for (int i = 0; i < m; i++) mote->scene_add_billboard(v3_lerp(seg_pt(s, 0, 8, ROOF_Y + 1.2f), seg_pt(s, 1, 8, ROOF_Y + 1.2f), (i + .5f) / m), &glows_img, g, 0, 16, 16, 2.4f, MOTE_BLEND_ADD);
    }
}
