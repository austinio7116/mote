/*
 * Boostball — a 3D car football game for the Thumby Color, built on Mote.
 *
 * Rocket-powered cars, one giant ball, two goals. 1v1, 2v2 or 3v3 against AI
 * cars; jump, double jump, dodge-flip into the ball, boost, powerslide and
 * aerial control with full pitch / yaw / roll.
 *
 * Engine techniques on show:
 *   - an enclosed arena (rounded corners, goal boxes, pitch markings) built from
 *     immediate-mode triangles with self-computed sun shading
 *   - a rigged OBJ car (wheels steer + roll) tinted per team, drawn up to 6 times
 *   - the ball as a textured sphere impostor that rolls and spins
 *   - game-side 3D physics: car OBB vs ball sphere, arena + goal-frame collision
 *   - ball cam (camera keeps the ball in view) / car cam
 *   - soft ground shadows, boost flames, explosion particles
 *   - a streamed engine drone pitched to speed + recipe SFX
 *
 * All art lives as EDITABLE sources under assets/ (car.obj, ball.png, *.sfx;
 * gen_assets.py authors them) and is baked to src/*.h — tweak in Mote Studio.
 */
#include "mote_api.h"
#include "mote_build.h"
#include "mote_anim3d.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#ifdef MOTE_HOST
#include <stdlib.h>
#endif

#include "car.rig.h"          /* four bodies, one layout: body / trim / decal / 4 wheels */
#include "car_bruiser.rig.h"
#include "car_dart.rig.h"
#include "car_hammer.rig.h"
#include "puck.h"             /* ice puck model */
#include "ball.h"        /* ball_img: equirect ball texture */
#include "crowd_b.h"     /* stand crowds: blue end / orange end / sides */
#include "crowd_o.h"
#include "crowd_n.h"
#include "ads.h"         /* kickboard + balcony adverts */
#include "glass.h"       /* upper wall glass */
#include "net.h"         /* goal net (colour-keyed holes) */
#include "glows.h"       /* additive glows: warm / orange / blue / white-hot */
#include "puff.h"        /* smoke */
#include "marker.h"      /* team arrows over cars */
#include "logo.h"        /* title logo */
#include "beep.sfx.h"
#include "go.sfx.h"
#include "jump.sfx.h"
#include "boost.sfx.h"
#include "hit.sfx.h"
#include "goal.sfx.h"
#include "pad.sfx.h"
#include "bump.sfx.h"
#include "whistle.sfx.h"
#include "demo.sfx.h"

MOTE_GAME_MODULE();
MOTE_GAME_META("Boostball", "austinio7116");
MOTE_GAME_VERSION("1.0.0");
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

/* ===================================================================== */
/*  Tunables                                                             */
/* ===================================================================== */
#define AW   15.0f      /* arena half-width  (x)                         */
#define AL   21.0f      /* arena half-length (z) — goal lines at z=±AL   */
#define AH   10.0f      /* wall / ceiling height                         */
#define CR    5.0f      /* corner radius (plan view)                     */
#define GW    3.4f      /* goal half-width                               */
#define GH    4.0f      /* goal height                                   */
#define GD    3.0f      /* goal depth                                    */
#define END_PUSH 3.0f   /* extra room between each goal and the stands behind it */

/* ball radius + gravity are match settings (giant ball, low gravity, puck) */
static float g_br = 0.95f, g_grav = 9.5f;
#define BR    g_br
#define GRAV  g_grav
#define PUCK_Y 0.18f   /* the puck rides the ice at this height (centre)  */
#define BALL_MAX 30.0f

#define CHX   0.40f     /* car hitbox half extents                       */
#define CHY   0.20f
#define CHZ   0.70f
#define COFF  0.33f     /* hitbox centre above the car's ground point    */
#define CRAD  0.72f     /* car radius for walls / car-car                */

#define MAX_DRIVE  13.0f
#define MAX_BOOST  22.0f
#define SUPERSONIC 19.5f
#define MAX_REV     7.0f
#define BOOST_ACC  15.0f
#define BOOST_USE  33.0f
#define JUMP_V      5.0f
#define JUMP_HOLD  13.0f
#define DJUMP_V     4.4f
#define DODGE_V     6.0f
#define FLIP_TIME   0.55f
#define WHEEL_R     0.19f

#define MAXCAR   6
#define NPAD     18
#define NPART   150

static const float TPI = 6.28318530718f;

/* team colours: 0 = blue (defends -z, attacks +z), 1 = orange */
static const uint16_t TEAM_COL[2][3] = {
    { MOTE_RGB565(50, 120, 255), MOTE_RGB565(70, 190, 255), MOTE_RGB565(110, 90, 255) },
    { MOTE_RGB565(255, 130, 30), MOTE_RGB565(255, 190, 40), MOTE_RGB565(240, 80, 50) },
};
static const uint16_t TEAM_ACCENT[2] = { MOTE_RGB565(235, 245, 255), MOTE_RGB565(255, 235, 200) };
static const uint16_t TEAM_DARK[2] = { MOTE_RGB565(20, 40, 96), MOTE_RGB565(100, 44, 16) };
static const uint16_t TEAM_HUD[2]  = { MOTE_RGB565(40, 100, 230), MOTE_RGB565(235, 110, 20) };

/* ===================================================================== */
/*  State                                                                */
/* ===================================================================== */
typedef struct {
    float throttle, steer, pitch;   /* -1..1 (pitch: + = nose down / forward)       */
    int   roll;                     /* LEFT/RIGHT rolls instead of yaws in the air  */
    int   jump, jump_press, boost, slide;
} Ctrl;

typedef struct {
    Vec3  pos;          /* ground point under the car (origin of the model) */
    Vec3  vel;
    Mat3  rot;          /* r[0] right, r[1] up, r[2] forward                */
    Vec3  angv;         /* air rates: x pitch, y yaw, z roll (rad/s)        */
    float yaw;
    int   ground;
    float boost;        /* 0..100 */
    int   team, slot;
    int   jumped, dodged;
    float air_t, jump_t;
    float flip_t, flip_f, flip_s;   /* dodge animation: time left, fwd/side mix */
    float wheel_spin, vis_steer;
    int   boosting;
    float hit_cd;
    float dead_t;
    float bump_cd;
    Ctrl  c;
    /* AI */
    int   ai;
    float stuck_t, reverse_t;
    int   aj_state; float aj_t;     /* jump / dodge sequencing */
    float think_t; Vec3 aim;        /* re-aim time + current aim point */
    int   name;                     /* BOT_NAME index */
    float skill;                    /* AI skill 0 (easy) .. 3 (elite) */
    int   body;                     /* which car body (cosmetic) */
    float kick_delay, kick_off;     /* kickoff: reaction delay + approach offset (AI) */
} Car;

typedef struct { Vec3 pos, vel; Mat3 orient; Vec3 w; } Ball;
typedef struct { float x, z; int big; float t; } Pad;
typedef struct { Vec3 p, v; float life, max, size; uint8_t kind, cell; } Part;

static Car  car[MAXCAR];
/* events from the player's car this frame (lessons + challenges read them) */
enum { EV_JUMP = 1, EV_DJUMP = 2, EV_FFLIP = 4, EV_SFLIP = 8, EV_TOUCH = 16, EV_FLIPHIT = 32, EV_AIRHIT = 64 };
static int g_ev;
static int  g_ncar = 2;
static Ball ball;
static Pad  pad[NPAD];
static Part part[NPART];

enum { ST_TITLE, ST_CONTROLS, ST_COUNT, ST_PLAY, ST_GOAL, ST_OVER };

/* what kind of session is running */
enum { MK_EXHIB, MK_QUICK, MK_CAREER, MK_FREE, MK_LESSON, MK_CHAL };
typedef struct {
    int   kind;
    int   per;                     /* cars per team (free play / lessons / challenges: just you) */
    float skill_us, skill_them;    /* AI skill 0..3 for your team-mates and for the opponents */
    int   secs;                    /* match length */
    int   puck;                    /* ice puck instead of the ball */
    int   lowgrav, bigball, fast, infboost, golden;
} MatchCfg;
static MatchCfg mc = { MK_EXHIB, 3, 1, 1, 180, 0, 0, 0, 0, 0, 0 };
static int   g_state = ST_TITLE;
static int   g_score[2];
static float g_clock;             /* seconds left (or overtime elapsed) */
static int   g_overtime;
static float g_timer;             /* state timer */
static int   g_count;
static int   g_goal_team;
static float g_time;              /* free-running time (anims) */
static int   g_ballcam = 1;
static int   g_showfps;           /* LB on the title screen: frame-rate readout */
static float g_toast_t; static const char *g_toast; static int g_toast_big;
static void toast(const char *t, float secs, int big) { g_toast = t; g_toast_t = secs; g_toast_big = big; }
static int   g_last_touch = -1;
static float g_goal_speed; static int g_goal_scorer = -1;
static float g_crowd_swell;
static int   g_stat[4];            /* the player's goals, shots, saves, demolitions */
static Vec3  g_goal_pos;
static const char *BOT_NAME[8] = { "NOVA", "BOLT", "DASH", "FLUX", "ZIP", "RAZOR", "JINX", "ROCCO" };

/* ---- garage: cosmetic unlocks (every body drives the same) ---------------- */
#define NBODY   4
#define NSTRIPE 8
#define NTRAIL  8
static const char *BODY_NAME[NBODY] = { "STRIKER", "BRUISER", "DART", "HAMMER" };
static const int   BODY_COST[NBODY] = { 0, 600, 900, 1300 };
static const MoteRig *const BODY_RIG[NBODY] = { &car_rig, &car_bruiser_rig, &car_dart_rig, &car_hammer_rig };
static const char *STRIPE_NAME[NSTRIPE] = { "WHITE", "BLACK", "GOLD", "RED", "GREEN", "PURPLE", "CYAN", "PINK" };
static const uint16_t STRIPE_COL[NSTRIPE] = {
    MOTE_RGB565(240, 244, 250), MOTE_RGB565(24, 24, 30), MOTE_RGB565(255, 200, 40), MOTE_RGB565(230, 40, 40),
    MOTE_RGB565(60, 220, 90), MOTE_RGB565(160, 70, 240), MOTE_RGB565(60, 220, 240), MOTE_RGB565(255, 100, 190) };
#define STRIPE_COST 150
/* trails and goal blasts share one colour list; 0 = your team's colour, 7 cycles */
static const char *FX_NAME[NTRAIL] = { "TEAM", "FIRE", "ICE", "TOXIC", "VIOLET", "GOLD", "PINK", "RAINBOW" };
#define TRAIL_COST 300
#define BLAST_COST 400

/* ---- save data ---------------------------------------------------------- */
#define NDIV 4
#define TPD  6          /* teams in a division table, you included */
typedef struct {
    uint8_t active, div, season, round;   /* round 0-4 league, 5-7 cup, 8 season over */
    uint8_t cup_alive, promoted, league_pos, cup_result;   /* cup_result: rounds won, 3 = cup winners */
    uint8_t team[TPD];                    /* team ids; [0] is you */
    uint8_t pts[TPD], played[TPD], won[TPD], gf[TPD], ga[TPD];
    uint8_t order[5];                     /* league opponents, by table slot */
    uint8_t cup_opp[3];                   /* cup opponents, by team id */
    uint8_t titles[NDIV], cups[NDIV];
    uint8_t last_gf, last_ga, last_win;   /* the match just played (hub message) */
    uint16_t last_credits;
} Career;
typedef struct {
    uint8_t magic[2], ver, pad0;
    uint32_t credits;
    uint8_t own_body, own_stripe, own_trail, own_blast;   /* bit masks */
    uint8_t eq_body, eq_stripe, eq_trail, eq_blast;
    uint8_t lessons;                       /* bit per lesson finished */
    uint8_t stars[4];                      /* best stars per challenge */
    uint8_t ballcam, showfps, pad1;
    uint16_t best_trial_ds;                /* best time trial, tenths of a second */
    uint16_t wins, played;
    Career  cr;
} Save;
static Save sv;

static const char *MODE_NAME[3] = { "1 V 1", "2 V 2", "3 V 3" };
static const int   LEN_SEC[3]   = { 120, 180, 300 };
static const char *LEN_NAME[3]  = { "2 MIN", "3 MIN", "5 MIN" };

static const MoteFont *g_fmed = 0, *g_fbig = 0;

/* ball texture: the baker may pack <=16 colours at 4bpp; the sphere impostor
 * reads one index per byte, so unpack once at init */
static uint8_t       s_ball_idx[128 * 64];
static MoteSphereTex s_ball_tex;

/* ===================================================================== */
/*  Small helpers                                                        */
/* ===================================================================== */
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float frand(void) { return mote_frand(); }
static float wrap_pi(float a) { while (a > 3.14159265f) a -= TPI; while (a < -3.14159265f) a += TPI; return a; }

static uint16_t shade(uint16_t base, float k) {
    int r = (base >> 11) & 0x1F, g = (base >> 5) & 0x3F, b = base & 0x1F;
    r = (int)(r * k); g = (int)(g * k); b = (int)(b * k);
    if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static uint16_t lerp565(uint16_t a, uint16_t b, float t) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (int)((br - ar) * t)) << 11) | ((ag + (int)((bg - ag) * t)) << 5) | (ab + (int)((bb - ab) * t)));
}
static Vec3 g_sun;
static float shade_k(Vec3 n) {
    float d = v3_dot(n, g_sun);
    if (d < 0) d = -d * 0.3f;
    return 0.6f + 0.55f * d;
}
static Vec3 flat(Vec3 v) { return v3(v.x, 0, v.z); }
static Mat3 basis_from_yaw(float yaw) {
    Mat3 m;
    m.r[2] = v3(sinf(yaw), 0, cosf(yaw));
    m.r[1] = v3(0, 1, 0);
    m.r[0] = v3(m.r[2].z, 0, -m.r[2].x);
    return m;
}
static Vec3 car_center(const Car *k) { return v3_add(k->pos, v3_scale(k->rot.r[1], COFF)); }
static int  team_sign(int team) { return team == 0 ? 1 : -1; }   /* attack direction (z) */

/* ===================================================================== */
/*  Audio: engine drone (stream) + recipe SFX                             */
/* ===================================================================== */
static float g_eng_f = 60.0f, g_eng_a = 0.0f, g_eng_phase, g_eng_phase2, g_eng_noise;
static uint32_t g_eng_rng = 0x2468ACEu;
static float g_crowd_a = 0.05f, g_crowd_lp, g_crowd_lp2;
static int engine_fill(int16_t *out, int n) {
    float inc = g_eng_f / 22050.0f, inc2 = inc * 0.5f, a = g_eng_a;
    for (int i = 0; i < n; i++) {
        g_eng_phase += inc;   if (g_eng_phase >= 1.0f) g_eng_phase -= 1.0f;
        g_eng_phase2 += inc2; if (g_eng_phase2 >= 1.0f) g_eng_phase2 -= 1.0f;
        g_eng_rng = g_eng_rng * 1664525u + 1013904223u;
        float nz = ((int)(g_eng_rng >> 9) & 0x3FFF) / 8192.0f - 1.0f;
        g_eng_noise += (nz - g_eng_noise) * 0.5f;
        float v = (g_eng_phase * 2 - 1) * 0.45f + (g_eng_phase2 * 2 - 1) * 0.35f + g_eng_noise * 0.2f;
        /* crowd: band-limited roar from the same noise source */
        g_crowd_lp  += (nz - g_crowd_lp) * 0.08f;
        g_crowd_lp2 += (g_crowd_lp - g_crowd_lp2) * 0.08f;
        float crowd = (g_crowd_lp - g_crowd_lp2) * g_crowd_a * 9.0f;
        int s = (int)((v * a + crowd) * 7000.0f);
        out[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
    return n;
}
static void sfx(const MoteSfx *s, float g) { mote->audio_play_sfx(s, g); }

/* is a world point near enough to the player to be worth a sound? */
static float near_gain(Vec3 p) {
    float d = v3_len(v3_sub(p, car[0].pos));
    return d < 6 ? 1.0f : d > 40 ? 0.15f : 1.0f - (d - 6) / 40.0f;
}

/* ===================================================================== */
/*  FX: glow sparks (additive billboards), smoke (alpha billboards),     */
/*  shock rings, screen flash, camera shake                              */
/* ===================================================================== */
/* glows.png cells: 0 warm white, 1 orange, 2 blue, 3 white-hot */
enum { GL_WARM = 0, GL_ORANGE = 1, GL_BLUE = 2, GL_HOT = 3 };
static int team_glow(int team) { return team == 0 ? GL_BLUE : GL_ORANGE; }

enum { PK_SPARK, PK_SMOKE, PK_DEBRIS };
static int part_next;
static Part *part_new(void) {
    for (int k = 0; k < NPART; k++) {
        int i = (part_next + k) % NPART;
        if (part[i].life <= 0) { part_next = i + 1; return &part[i]; }
    }
    Part *p = &part[part_next % NPART]; part_next++;   /* full: recycle the oldest slot */
    return p;
}
static void spark(Vec3 p, Vec3 v, float life, float size, int cell) {
    Part *q = part_new();
    q->p = p; q->v = v; q->life = q->max = life; q->size = size; q->kind = PK_SPARK; q->cell = (uint8_t)cell;
}
static void smoke(Vec3 p, Vec3 v, float life, float size) {
    Part *q = part_new();
    q->p = p; q->v = v; q->life = q->max = life; q->size = size; q->kind = PK_SMOKE; q->cell = 0;
}
static Vec3 rand_dir(void) {
    Vec3 d;
    do d = v3(frand() * 2 - 1, frand() * 2 - 1, frand() * 2 - 1); while (v3_len2(d) > 1 || v3_len2(d) < 0.01f);
    return v3_norm(d);
}
static void burst(Vec3 p, int n, float spd, int cell_a, int cell_b) {
    for (int i = 0; i < n; i++) {
        Vec3 d = rand_dir(); d.y = fabsf(d.y) * 0.8f + 0.1f;
        spark(p, v3_scale(d, spd * (0.35f + 0.65f * frand())), 0.5f + 0.7f * frand(),
              0.25f + 0.35f * frand(), (i & 1) ? cell_a : cell_b);
    }
}

typedef struct { Vec3 p; float t, max, r; uint16_t col; } Ring;
#define NRING 8
static Ring ring[NRING];
static void shock(Vec3 p, float r, float t, uint16_t col) {
    for (int i = 0; i < NRING; i++) if (ring[i].t <= 0) {
        ring[i].p = p; ring[i].t = ring[i].max = t; ring[i].r = r; ring[i].col = col; return;
    }
}

static float g_flash, g_shake;
static Vec3 g_boom_p; static float g_boom_t; static int g_boom_cell;
static uint16_t g_flash_col = 0xFFFF;

static void parts_sim(float dt) {
    for (int i = 0; i < NPART; i++) {
        Part *q = &part[i];
        if (q->life <= 0) continue;
        q->life -= dt;
        if (q->kind == PK_SMOKE) {
            q->v = v3_scale(q->v, expf(-2.5f * dt));
            q->v.y += 0.8f * dt;
        } else {
            q->v.y -= GRAV * 0.55f * dt;
            q->v = v3_scale(q->v, expf(-1.2f * dt));
        }
        q->p = v3_add(q->p, v3_scale(q->v, dt));
        if (q->p.y < 0.05f) { q->p.y = 0.05f; q->v.y *= -0.35f; q->v.x *= 0.7f; q->v.z *= 0.7f; }
    }
    for (int i = 0; i < NRING; i++) if (ring[i].t > 0) ring[i].t -= dt;
    if (g_flash > 0) g_flash -= dt * 2.2f;
    if (g_boom_t > 0) g_boom_t -= dt;
    if (g_shake > 0) g_shake -= dt * 1.6f;
}

static void parts_draw(void) {
    for (int i = 0; i < NPART; i++) {
        Part *q = &part[i];
        if (q->life <= 0) continue;
        float k = q->life / q->max;
        if (q->kind == PK_SMOKE)
            mote->scene_add_billboard(q->p, &puff_img, 0, 0, 0, 0, q->size * (1.6f - 0.8f * k), MOTE_BLEND_ALPHA);
        else
            mote->scene_add_billboard(q->p, &glows_img, q->cell * 16, 0, 16, 16, q->size * (0.3f + 0.7f * k), MOTE_BLEND_ADD);
    }
    if (g_boom_t > 0) {                                  /* fireball: white core, team-colour bloom */
        float k = 1.0f - g_boom_t / 0.7f;
        mote->scene_add_billboard(g_boom_p, &glows_img, g_boom_cell * 16, 0, 16, 16, 3.0f + 9.0f * k, MOTE_BLEND_ADD);
        if (k < 0.5f) mote->scene_add_billboard(g_boom_p, &glows_img, GL_HOT * 16, 0, 16, 16, 5.0f * (1 - k * 2) + 1.0f, MOTE_BLEND_ADD);
    }
    for (int i = 0; i < NRING; i++) if (ring[i].t > 0) {
        float k = 1.0f - ring[i].t / ring[i].max;
        mote->scene_add_ring(ring[i].p, ring[i].r * (0.15f + 0.85f * k), ring[i].col);
        if (k < 0.6f) mote->scene_add_ring(ring[i].p, ring[i].r * (0.1f + 0.75f * k), MOTE_RGB565(255, 255, 255));
    }
}

/* ===================================================================== */
/*  Arena collision                                                      */
/* ===================================================================== */
/* push a sphere out of a segment (goal posts / crossbar) */
static int seg_collide(Vec3 *p, Vec3 *v, float r, Vec3 a, Vec3 b, float e) {
    Vec3 ab = v3_sub(b, a);
    float t = clampf(v3_dot(v3_sub(*p, a), ab) / v3_dot(ab, ab), 0, 1);
    Vec3 q = v3_add(a, v3_scale(ab, t));
    Vec3 d = v3_sub(*p, q);
    float l = v3_len(d);
    if (l >= r || l < 1e-5f) return 0;
    Vec3 n = v3_scale(d, 1.0f / l);
    *p = v3_add(q, v3_scale(n, r));
    float vn = v3_dot(*v, n);
    if (vn < 0) *v = v3_sub(*v, v3_scale(n, vn * (1 + e)));
    return 1;
}
static float bounce_axis(float *p, float *v, float lim, int upper, float e) {
    /* upper: p must stay <= lim, else >= lim; returns impact speed */
    if (upper ? (*p > lim) : (*p < lim)) {
        *p = lim;
        float imp = upper ? *v : -*v;
        if (imp > 0) { *v = -*v * e; return imp; }
    }
    return 0;
}

/* sphere of radius r inside the arena (+ goal boxes). Returns the largest
 * impact speed this step (for sounds). */
static float arena_sphere(Vec3 *p, Vec3 *v, float r, float e) {
    float imp = 0, k;
    if ((k = bounce_axis(&p->y, &v->y, r, 0, e)) > imp) imp = k;
    if (fabsf(v->y) < 0.6f && p->y <= r + 0.001f) v->y = 0;
    float zs = p->z < 0 ? -1.0f : 1.0f;
    if (fabsf(p->z) > AL) {                       /* inside a goal box */
        if ((k = bounce_axis(&p->x, &v->x,  GW - r, 1, e)) > imp) imp = k;
        if ((k = bounce_axis(&p->x, &v->x, -(GW - r), 0, e)) > imp) imp = k;
        if ((k = bounce_axis(&p->y, &v->y,  GH - r, 1, e)) > imp) imp = k;
        float az = fabsf(p->z), vz = v->z * zs;
        if ((k = bounce_axis(&az, &vz, AL + GD - r, 1, e)) > imp) imp = k;
        p->z = az * zs; v->z = vz * zs;
    } else {
        if ((k = bounce_axis(&p->y, &v->y, AH - r, 1, e)) > imp) imp = k;
        if ((k = bounce_axis(&p->x, &v->x,  AW - r, 1, e)) > imp) imp = k;
        if ((k = bounce_axis(&p->x, &v->x, -(AW - r), 0, e)) > imp) imp = k;
        int mouth = fabsf(p->x) < GW && p->y < GH;
        if (!mouth) {
            float az = fabsf(p->z), vz = v->z * zs;
            if ((k = bounce_axis(&az, &vz, AL - r, 1, e)) > imp) imp = k;
            p->z = az * zs; v->z = vz * zs;
        }
        float cx = AW - CR, cz = AL - CR;
        if (fabsf(p->x) > cx && fabsf(p->z) > cz) {   /* rounded corners */
            float sx = p->x < 0 ? -1.0f : 1.0f;
            float dx = fabsf(p->x) - cx, dz = fabsf(p->z) - cz, d = sqrtf(dx * dx + dz * dz);
            if (d > CR - r) {
                Vec3 n = v3(sx * dx / d, 0, zs * dz / d);
                *p = v3_sub(*p, v3_scale(n, d - (CR - r)));
                float vn = v3_dot(*v, n);
                if (vn > 0) { *v = v3_sub(*v, v3_scale(n, vn * (1 + e))); if (vn > imp) imp = vn; }
            }
        }
    }
    /* goal frames */
    if (fabsf(p->z) > AL - r - 0.1f && fabsf(p->z) < AL + r + 0.1f) {
        float gz = AL * zs;
        for (int s = -1; s <= 1; s += 2)
            if (seg_collide(p, v, r, v3(s * GW, 0, gz), v3(s * GW, GH, gz), e)) imp = imp > 3 ? imp : 3;
        if (seg_collide(p, v, r, v3(-GW, GH, gz), v3(GW, GH, gz), e)) imp = imp > 3 ? imp : 3;
    }
    return imp;
}

/* a car's footprint (circle in plan view) inside the arena + goals */
static void arena_car(Car *k) {
    Vec3 c = car_center(k);
    Vec3 p = v3(c.x, 1.0f, c.z), v = k->vel;
    float r = CRAD, zs = p.z < 0 ? -1.0f : 1.0f;
    if (fabsf(p.z) > AL) {
        bounce_axis(&p.x, &v.x,  GW - r * 0.7f, 1, 0.2f);
        bounce_axis(&p.x, &v.x, -(GW - r * 0.7f), 0, 0.2f);
        float az = fabsf(p.z), vz = v.z * zs;
        bounce_axis(&az, &vz, AL + GD - r, 1, 0.2f);
        p.z = az * zs; v.z = vz * zs;
    } else {
        bounce_axis(&p.x, &v.x,  AW - r, 1, 0.2f);
        bounce_axis(&p.x, &v.x, -(AW - r), 0, 0.2f);
        if (fabsf(p.x) > GW - r * 0.7f) {
            float az = fabsf(p.z), vz = v.z * zs;
            bounce_axis(&az, &vz, AL - r, 1, 0.2f);
            p.z = az * zs; v.z = vz * zs;
        }
        float cx = AW - CR, cz = AL - CR;
        if (fabsf(p.x) > cx && fabsf(p.z) > cz) {
            float sx = p.x < 0 ? -1.0f : 1.0f;
            float dx = fabsf(p.x) - cx, dz = fabsf(p.z) - cz, d = sqrtf(dx * dx + dz * dz);
            if (d > CR - r) {
                Vec3 n = v3(sx * dx / d, 0, zs * dz / d);
                p = v3_sub(p, v3_scale(n, d - (CR - r)));
                float vn = v3_dot(v, n);
                if (vn > 0) v = v3_sub(v, v3_scale(n, vn * 1.2f));
            }
        }
    }
    /* goal posts */
    for (int s = -1; s <= 1; s += 2) {
        Vec3 post = v3(s * GW, 1.0f, AL * zs);
        Vec3 d = v3_sub(p, post); d.y = 0;
        float l = v3_len(d);
        if (l < r * 0.7f && l > 1e-4f) {
            Vec3 n = v3_scale(d, 1.0f / l);
            p = v3_add(post, v3_scale(n, r * 0.7f)); p.y = 1.0f;
            float vn = v3_dot(v, n);
            if (vn < 0) v = v3_sub(v, v3_scale(n, vn * 1.2f));
        }
    }
    k->pos.x += p.x - c.x; k->pos.z += p.z - c.z;
    k->vel.x = v.x; k->vel.z = v.z;
    float top = (fabsf(k->pos.z) > AL) ? GH - 0.5f : AH - 0.6f;
    if (k->pos.y > top) { k->pos.y = top; if (k->vel.y > 0) k->vel.y = -k->vel.y * 0.2f; }
}

/* ===================================================================== */
/*  Setup                                                                */
/* ===================================================================== */
static void pads_reset(void) {
    int n = 0;
    /* six big pads: corners + midfield sides */
    float bx = AW - 2.2f, bz = AL - 3.6f;
    float bigs[6][2] = { {-bx,-bz},{bx,-bz},{-bx,bz},{bx,bz},{-(AW-1.6f),0},{AW-1.6f,0} };
    for (int i = 0; i < 6; i++) { pad[n].x = bigs[i][0]; pad[n].z = bigs[i][1]; pad[n].big = 1; pad[n].t = 0; n++; }
    /* twelve small pads */
    float sm[12][2] = { {0,-AL+4},{0,AL-4},{-5,-10},{5,-10},{-5,10},{5,10},
                        {-9,-4},{9,-4},{-9,4},{9,4},{0,-6},{0,6} };
    for (int i = 0; i < 12; i++) { pad[n].x = sm[i][0]; pad[n].z = sm[i][1]; pad[n].big = 0; pad[n].t = 0; n++; }
}

static int g_hover_ball;
static int g_noball;           /* time trial: no ball at all */
static float g_ball_gone;      /* lessons / challenges / free play: ball exploded, waiting to respawn */
static void ball_reset(void) {
    g_hover_ball = 0;
    ball.pos = v3(0, mc.puck ? PUCK_Y : BR, 0); ball.vel = v3(0, 0, 0); ball.w = v3(0, 0, 0);
    ball.orient = m3_identity();
}

static void car_place(Car *k, float x, float z) {
    k->pos = v3(x, 0, z); k->vel = v3(0, 0, 0);
    k->yaw = atan2f(-x, -z);                  /* face the centre spot */
    k->rot = basis_from_yaw(k->yaw);
    k->angv = v3(0, 0, 0); k->ground = 1; k->jumped = k->dodged = 0;
    k->flip_t = 0; k->air_t = k->jump_t = 0; k->boost = 33; k->dead_t = 0;
    k->stuck_t = k->reverse_t = 0; k->aj_state = 0; k->think_t = 0; k->aim = v3(0, 0, 0);
    k->boosting = 0; k->hit_cd = 0; k->bump_cd = 0;
    memset(&k->c, 0, sizeof k->c);
}

/* kickoff spots for the blue team (orange mirrors them) */
static void kickoff_reset(void) {
    static const float SP[5][2] = { {-7.5f,-12.5f}, {7.5f,-12.5f}, {-2.2f,-16.0f}, {2.2f,-16.0f}, {0,-18.5f} };
    int per = g_ncar / 2;
    int order[3];
    if (per == 1) { order[0] = mote_rand() % 5; }
    else {
        int sw = mote_rand() & 1;
        order[0] = sw ? 1 : 0; order[1] = sw ? 0 : 1; order[2] = 4;
        if (per == 3 && (mote_rand() & 1)) { int t = order[0]; order[0] = order[2]; order[2] = t; }
    }
    for (int i = 0; i < g_ncar; i++) {
        Car *k = &car[i];
        int s = order[k->slot];
        if (k->team == 0) car_place(k, SP[s][0], SP[s][1]);
        else              car_place(k, -SP[s][0], -SP[s][1]);
    }
    ball_reset();
    g_last_touch = -1;
    /* AI kickoffs differ every time: a short reaction delay and an approach a
     * little off-centre, so mirrored cars never meet the ball identically */
    for (int i = 0; i < g_ncar; i++) {
        car[i].kick_delay = frand() * (0.35f - 0.08f * car[i].skill);
        car[i].kick_off = (frand() - 0.5f) * 1.6f;
    }
}

static void mode_setup(void);
static void match_start(void) {
    int per = mc.per;
    g_ncar = (mc.kind == MK_FREE || mc.kind == MK_LESSON || mc.kind == MK_CHAL) ? 1 : per * 2;
    g_grav = mc.lowgrav ? 4.3f : 9.5f;
    g_br = mc.puck ? 1.10f : mc.bigball ? 1.6f : 0.95f;
    for (int i = 0; i < g_ncar; i++) {
        Car *k = &car[i];
        memset(k, 0, sizeof *k);
        k->team = i < per ? 0 : 1;
#ifdef MOTE_HOST
        if (getenv("BB_FLIP")) k->team = 1 - k->team;
#endif
        k->slot = i < per ? i : i - per;
        k->ai = i != 0 || mc.kind == MK_EXHIB;
        k->name = (int)((i + mote_rand()) % 8);
        k->skill = k->team == 0 ? mc.skill_us : mc.skill_them;
        k->body = (int)(mote_rand() % NBODY);
#ifdef MOTE_HOST
        if (getenv("BB_AI0")) k->ai = 1;
#endif
    }
    g_score[0] = g_score[1] = 0;
    memset(g_stat, 0, sizeof g_stat);
    for (int i = 1; i < g_ncar; i++)                           /* distinct bot names */
        for (int j = 1; j < i; j++) if (car[j].name == car[i].name) { car[i].name = (car[i].name + 1) % 8; j = 0; }
    g_clock = (float)mc.secs;
#ifdef MOTE_HOST
    if (getenv("BB_CLOCK")) g_clock = (float)atof(getenv("BB_CLOCK"));
#endif
    g_overtime = 0;
    pads_reset();
    kickoff_reset();
    for (int i = 0; i < NPART; i++) part[i].life = 0;
    g_state = ST_COUNT; g_timer = 0; g_count = 3;
    if (mc.kind == MK_EXHIB) g_state = ST_TITLE;
    else sfx(&beep_sfx, 0.8f);
    mode_setup();                  /* free play / lessons / challenges place things their own way */
}

/* ===================================================================== */
/*  Car simulation                                                       */
/* ===================================================================== */
static void car_respawn(Car *k) {
    float s = (float)team_sign(k->team);
    car_place(k, (k->slot - 1) * 3.0f, -s * (AL - 2.5f));
    k->yaw = k->team == 0 ? 0.0f : 3.14159265f;
    k->rot = basis_from_yaw(k->yaw);
}

static void car_land(Car *k) {
    Vec3 f = flat(k->rot.r[2]);
    if (v3_len2(f) < 0.01f) f = flat(v3_scale(k->rot.r[1], -1));
    k->yaw = atan2f(f.x, f.z);
    k->rot = basis_from_yaw(k->yaw);
    k->pos.y = 0; if (k->vel.y < 0) k->vel.y = 0;
    k->ground = 1; k->jumped = k->dodged = 0; k->flip_t = 0; k->air_t = 0;
    k->angv = v3(0, 0, 0);
}

static void car_sim(Car *k, float dt, int locked) {
    if (k->dead_t > 0) {
        k->dead_t -= dt;
        if (k->dead_t <= 0) car_respawn(k);
        return;
    }
    Ctrl *c = &k->c;
    if (locked) { c->throttle = 0; c->boost = 0; c->jump_press = 0; c->jump = 0; }
    k->hit_cd -= dt; k->bump_cd -= dt;
    int boosting = c->boost && k->boost > 0;
    k->boosting = boosting;
    if (boosting && !mc.infboost) { k->boost -= BOOST_USE * dt; if (k->boost < 0) k->boost = 0; }
    if (mc.infboost) k->boost = 100;

    if (k->ground) {
        Vec3 fwd = k->rot.r[2], rgt = k->rot.r[0];
        float vf = v3_dot(k->vel, fwd), vr = v3_dot(k->vel, rgt);
        float th = c->throttle;
        if (boosting) th = 1.0f;
        if (th > 0.05f) {
            if (vf < -0.5f) vf += 24.0f * th * dt;                       /* braking out of reverse */
            else if (vf < MAX_DRIVE) vf += th * (16.0f - 11.0f * vf / MAX_DRIVE) * dt;
        } else if (th < -0.05f) {
            if (vf > 0.5f) vf += 24.0f * th * dt;
            else if (vf > -MAX_REV) vf += th * 10.0f * dt;
        } else {
            float d = 5.0f * dt;
            vf = fabsf(vf) < d ? 0 : vf - (vf > 0 ? d : -d);
        }
        if (boosting) vf += BOOST_ACC * dt;
        if (vf > MAX_DRIVE && !boosting) vf -= 2.5f * dt;               /* momentum fades slowly */
        if (vf > MAX_BOOST) vf = MAX_BOOST;
        float grip = c->slide ? 1.6f : mc.puck ? 4.5f : 13.0f;
        vr *= expf(-grip * dt);
        float sp = fabsf(vf);
        float turn = c->steer * clampf(sp / 3.5f, 0, 1) * (3.3f - 1.5f * clampf(sp / MAX_BOOST, 0, 1));
        if (c->slide) turn *= 1.45f;
        if (vf < 0) turn = -turn;
        k->yaw = wrap_pi(k->yaw + turn * dt);
        k->rot = basis_from_yaw(k->yaw);
        k->vel = v3_add(v3_scale(k->rot.r[2], vf), v3_scale(k->rot.r[0], vr));
        k->vel.y = 0;
        k->pos = v3_add(k->pos, v3_scale(k->vel, dt));
        k->pos.y = 0;
        k->vis_steer += (c->steer * 0.45f - k->vis_steer) * (1 - expf(-12 * dt));
        k->wheel_spin += vf / WHEEL_R * dt;
        if (c->jump_press) {
            k->vel = v3_add(k->vel, v3_scale(k->rot.r[1], JUMP_V));
            k->ground = 0; k->jumped = 1; k->dodged = 0; k->jump_t = 0; k->air_t = 0;
            k->pos.y = 0.02f;
            if (k == &car[0]) { sfx(&jump_sfx, 0.6f); g_ev |= EV_JUMP; }
            smoke(v3(k->pos.x, 0.12f, k->pos.z), v3(0, 0.2f, 0), 0.5f, 0.8f);
        }
    } else {
        k->air_t += dt; k->jump_t += dt;
        /* second jump: dodge if a direction is held, else double jump */
        if (c->jump_press && !k->dodged && k->air_t < 1.4f) {
            float f = c->pitch, s = c->steer;
            k->dodged = 1;
            if (fabsf(f) > 0.3f || fabsf(s) > 0.3f) {
                float l = sqrtf(f * f + s * s); f /= l; s /= l;
                Vec3 df = v3_norm(flat(k->rot.r[2])), dr = v3_norm(flat(k->rot.r[0]));
                Vec3 dir = v3_add(v3_scale(df, f), v3_scale(dr, s));
                k->vel = v3_add(k->vel, v3_scale(dir, DODGE_V));
                k->vel.y = k->vel.y > 0 ? k->vel.y * 0.3f : k->vel.y * 0.5f;
                k->flip_t = FLIP_TIME; k->flip_f = f; k->flip_s = s;
                if (k == &car[0]) g_ev |= (fabsf(f) >= fabsf(s) ? EV_FFLIP : EV_SFLIP);
            } else {
                k->vel.y = (k->vel.y > 0 ? k->vel.y : 0) + DJUMP_V;
                if (k == &car[0]) g_ev |= EV_DJUMP;
            }
            if (k == &car[0]) sfx(&jump_sfx, 0.5f);
        }
        if (k->jumped && c->jump && k->jump_t < 0.22f && !k->dodged) k->vel.y += JUMP_HOLD * dt;
        k->vel.y -= GRAV * dt;
        if (boosting) k->vel = v3_add(k->vel, v3_scale(k->rot.r[2], BOOST_ACC * dt));
        float sp = v3_len(k->vel);
        if (sp > MAX_BOOST + 2) k->vel = v3_scale(k->vel, (MAX_BOOST + 2) / sp);

        if (k->flip_t > 0) {
            float a = TPI / FLIP_TIME * dt;
            if (k->flip_t < dt) a *= k->flip_t / dt;
            m3_rotate_local(&k->rot, 0, a * k->flip_f);
            m3_rotate_local(&k->rot, 2, -a * k->flip_s);
            k->flip_t -= dt;
        } else {
            float tp = c->pitch * 5.5f;
            float ty = c->roll ? 0 : c->steer * 4.5f;
            float tr = c->roll ? c->steer * 6.0f : 0;
            float s = 1 - expf(-10 * dt);
            k->angv.x += (tp - k->angv.x) * s;
            k->angv.y += (ty - k->angv.y) * s;
            k->angv.z += (tr - k->angv.z) * s;
            m3_rotate_local(&k->rot, 0, k->angv.x * dt);
            m3_rotate_local(&k->rot, 1, k->angv.y * dt);
            m3_rotate_local(&k->rot, 2, -k->angv.z * dt);
        }
        m3_orthonormalize(&k->rot);
        k->pos = v3_add(k->pos, v3_scale(k->vel, dt));
        k->wheel_spin += 4 * dt;
        /* floor contact */
        Vec3 cc = car_center(k);
        float low = cc.y - (fabsf(k->rot.r[0].y) * CHX + fabsf(k->rot.r[1].y) * CHY + fabsf(k->rot.r[2].y) * CHZ);
        if (low < 0.6f && k->rot.r[1].y < 0.6f && k->flip_t <= 0) {
            /* about to touch down on a side or the roof: roll upright */
            Vec3 up = v3_norm(v3_lerp(k->rot.r[1], v3(0, 1, 0), clampf(9 * dt, 0, 1)));
            Vec3 fw = k->rot.r[2];
            fw = v3_norm(v3_sub(fw, v3_scale(up, v3_dot(fw, up))));
            k->rot.r[1] = up; k->rot.r[2] = fw; k->rot.r[0] = v3_cross(up, fw);
        }
        if (low <= 0 && k->vel.y <= 0.5f) {
            if (k->vel.y < -4.0f)                           /* heavy landing: dust */
                for (int d = 0; d < 3; d++) smoke(v3(k->pos.x + frand() - 0.5f, 0.15f, k->pos.z + frand() - 0.5f),
                                                  v3(frand() * 2 - 1, 0.3f, frand() * 2 - 1), 0.8f, 0.7f);
            if (k->rot.r[1].y > 0.55f) car_land(k);
            else { k->pos.y -= low; k->vel.y = 2.0f; k->vel.x *= 0.8f; k->vel.z *= 0.8f; }
        }
    }
    arena_car(k);
}

/* ===================================================================== */
/*  Car <-> ball, car <-> car, pads                                      */
/* ===================================================================== */
/* is the ball on its way into the goal at z = side*AL? */
#ifdef MOTE_HOST
static int dbg_touch[2], dbg_shot[2], dbg_save[2];
#endif
static int on_target(Vec3 p, Vec3 v, int side) {
    float vz = v.z * side;
    if (vz < 1.0f) return 0;
    float t = (side * AL - p.z) / v.z;
    if (t < 0 || t > 3.0f) return 0;
    float x = p.x + v.x * t, y = p.y + v.y * t - 0.5f * GRAV * t * t;
    return fabsf(x) < GW + 0.3f && y < GH + 0.3f;
}

static void car_ball(Car *k, int idx) {
    if (k->dead_t > 0) return;
    Vec3 c = car_center(k);
    Vec3 d = v3_sub(ball.pos, c);
    if (v3_len2(d) > 9.0f) return;
    Vec3 p = m3_mul_v3_t(&k->rot, d);
    Vec3 q = v3(clampf(p.x, -CHX, CHX), clampf(p.y, -CHY, CHY), clampf(p.z, -CHZ, CHZ));
    Vec3 dl = v3_sub(p, q);
    float dist = v3_len(dl);
    if (dist >= BR) return;
    Vec3 nl = dist > 1e-4f ? v3_scale(dl, 1.0f / dist) : v3_norm(p);
    Vec3 n = m3_mul_v3(&k->rot, nl);
    float push_out = BR - dist;
    if (mc.puck) { n.y = 0; if (v3_len2(n) < 1e-4f) return; n = v3_norm(n); }
    /* a car on its wheels drives the ball along rather than scooping it up */
    else if (k->ground && n.y > 0) { n.y *= 0.6f; n = v3_norm(n); }
    g_hover_ball = 0;
    if (idx == 0) {
        g_ev |= EV_TOUCH;
        if (k->flip_t > 0) g_ev |= EV_FLIPHIT;
        if (ball.pos.y > 3.0f && !k->ground) g_ev |= EV_AIRHIT;
    }
    ball.pos = v3_add(ball.pos, v3_scale(n, push_out));
    Vec3 vrel = v3_sub(ball.vel, k->vel);
    float vn = v3_dot(vrel, n);
    if (vn >= 0) return;
    int threat = on_target(ball.pos, ball.vel, -team_sign(k->team));
    const float mr = 6.0f;                       /* car : ball mass */
    float j = -(1.0f + 0.55f) * vn * (mr / (mr + 1.0f));
    ball.vel = v3_add(ball.vel, v3_scale(n, j));
    k->vel = v3_sub(k->vel, v3_scale(n, j / mr));
    if (k->hit_cd <= 0) {
        /* the extra shove that makes hits feel punchy: mostly along the
         * contact, flattened, harder when the car is mid-dodge */
        Vec3 dir = v3_sub(ball.pos, c); dir.y *= mc.puck ? 0.0f : k->ground ? 0.25f : 0.4f; dir = v3_norm(dir);
        if (mc.puck) ball.w.y += v3_dot(v3_cross(n, k->vel), v3(0, 1, 0)) * 0.4f;
        float kick = 0.30f * -vn + 1.5f;
        if (k->flip_t > 0) kick *= 1.6f;
        ball.vel = v3_add(ball.vel, v3_scale(dir, kick));
        k->hit_cd = 0.12f;
        if (-vn > 5.0f) {                                    /* impact flash */
            Vec3 cp = v3_sub(ball.pos, v3_scale(n, BR));
            int hard = -vn > 12.0f;
            shock(cp, hard ? 2.2f : 1.4f, 0.22f, hard ? MOTE_RGB565(255, 240, 160) : MOTE_RGB565(200, 220, 255));
            for (int i = 0; i < (hard ? 10 : 5); i++)
                spark(cp, v3_add(v3_scale(rand_dir(), 4.0f), v3_scale(n, -2.0f)), 0.35f, 0.3f, hard ? GL_HOT : GL_WARM);
            if (hard && idx == 0) g_shake = 0.35f;
        }
        float g = clampf(-vn / 14.0f, 0.15f, 1.0f);
        sfx(&hit_sfx, g * near_gain(ball.pos));
        if (idx == 0) mote->rumble(0.3f + 0.5f * g, 70);
        g_last_touch = idx;
#ifdef MOTE_HOST
        dbg_touch[k->team]++;
        if (on_target(ball.pos, ball.vel, team_sign(k->team))) dbg_shot[k->team]++;
        if (threat && !on_target(ball.pos, ball.vel, -team_sign(k->team))) dbg_save[k->team]++;
#endif
        if (idx == 0 && !k->ai && g_state == ST_PLAY) {
            if (on_target(ball.pos, ball.vel, team_sign(k->team))) g_stat[1]++;
            if (threat && !on_target(ball.pos, ball.vel, -team_sign(k->team))) { g_stat[2]++; toast("SAVE!", 1.0f, 1); }
        }
    }
    float s = v3_len(ball.vel);
    if (s > BALL_MAX) ball.vel = v3_scale(ball.vel, BALL_MAX / s);
}

static void car_car(Car *a, Car *b, int ia, int ib) {
    if (a->dead_t > 0 || b->dead_t > 0) return;
    Vec3 ca = car_center(a), cb = car_center(b);
    Vec3 d = v3_sub(cb, ca);
    float l = v3_len(d), r2 = CRAD * 2 * 0.85f;
    if (l >= r2 || l < 1e-4f) return;
    Vec3 n = v3_scale(d, 1.0f / l);
    float push = (r2 - l) * 0.5f;
    a->pos = v3_sub(a->pos, v3_scale(n, push));
    b->pos = v3_add(b->pos, v3_scale(n, push));
    if (a->ground) a->pos.y = 0;
    if (b->ground) b->pos.y = 0;
    float va = v3_dot(a->vel, n), vb = v3_dot(b->vel, n);
    if (va - vb <= 0) return;
    /* demolition: a supersonic car driving into an opponent */
    if (a->team != b->team) {
        Car *att = 0, *vic = 0;
        if (v3_len(a->vel) > SUPERSONIC && va > 12) { att = a; vic = b; }
        else if (v3_len(b->vel) > SUPERSONIC && -vb > 12) { att = b; vic = a; }
        if (att && vic) {
            Vec3 vc = car_center(vic);
            burst(vc, 24, 9, team_glow(vic->team), GL_HOT);
            for (int s = 0; s < 6; s++) smoke(vc, v3_scale(rand_dir(), 2.0f), 1.2f, 1.1f);
            shock(vc, 3.0f, 0.35f, TEAM_COL[vic->team][1]);
            if (ia == 0 || ib == 0) g_shake = 0.6f;
            if (att == &car[0] && !car[0].ai) { g_stat[3]++; toast("DEMOLITION!", 1.2f, 0); }
            vic->dead_t = 2.5f;
            vic->pos = v3(0, -20, 0);
            sfx(&demo_sfx, near_gain(car_center(vic)));
            if (ia == 0 || ib == 0) mote->rumble(0.9f, 160);
            return;
        }
    }
    float j = (va - vb) * 0.65f;
    a->vel = v3_sub(a->vel, v3_scale(n, j));
    b->vel = v3_add(b->vel, v3_scale(n, j));
    if (a->bump_cd <= 0 && (ia == 0 || ib == 0) && va - vb > 4) {
        sfx(&bump_sfx, 0.6f); mote->rumble(0.4f, 60);
        a->bump_cd = 0.3f;
    }
}

static void pads_sim(float dt) {
    for (int i = 0; i < NPAD; i++) {
        Pad *p = &pad[i];
        if (p->t > 0) { p->t -= dt; continue; }
        float rr = p->big ? 1.2f : 0.8f;
        for (int j = 0; j < g_ncar; j++) {
            Car *k = &car[j];
            if (k->dead_t > 0 || k->pos.y > 1.0f || k->boost >= 100) continue;
            float dx = k->pos.x - p->x, dz = k->pos.z - p->z;
            if (dx * dx + dz * dz < rr * rr) {
                if (p->big) { k->boost = 100; p->t = 10; }
                else { k->boost += 12; if (k->boost > 100) k->boost = 100; p->t = 4; }
                if (j == 0) sfx(&pad_sfx, p->big ? 0.7f : 0.4f);
                for (int s = 0; s < (p->big ? 10 : 4); s++)
                    spark(v3(p->x, 0.5f, p->z), v3_add(v3_scale(rand_dir(), 2.5f), v3(0, 2, 0)), 0.5f, 0.3f, p->big ? GL_ORANGE : GL_WARM);
                break;
            }
        }
    }
}

/* ===================================================================== */
/*  Ball                                                                 */
/* ===================================================================== */
static float ball_sim(float dt) {
    float imp = 0;
    if (mc.puck) {
        /* the puck slides flat on the ice and spins about its axis */
        ball.pos = v3_add(ball.pos, v3_scale(v3(ball.vel.x, 0, ball.vel.z), dt));
        ball.pos.y = PUCK_Y; ball.vel.y = 0;
        imp = arena_sphere(&ball.pos, &ball.vel, BR, 0.75f);
        ball.pos.y = PUCK_Y; ball.vel.y = 0;
        float f = expf(-0.12f * dt);
        ball.vel.x *= f; ball.vel.z *= f;
        ball.w.y *= expf(-0.8f * dt);
        m3_rotate_local(&ball.orient, 1, ball.w.y * dt);
        m3_orthonormalize(&ball.orient);
        return imp;
    }
    if (g_hover_ball) return 0;    /* lessons: the ball waits in the air until touched */
    const int N = 2;
    float h = dt / N;
    for (int s = 0; s < N; s++) {
        ball.vel.y -= GRAV * h;
        ball.vel = v3_scale(ball.vel, 1.0f - 0.03f * h);
        ball.pos = v3_add(ball.pos, v3_scale(ball.vel, h));
        float k = arena_sphere(&ball.pos, &ball.vel, BR, 0.62f);
        if (k > imp) imp = k;
    }
    if (ball.pos.y <= BR + 0.01f) {
        /* rolling: friction + spin locked to the roll */
        float f = expf(-0.35f * dt);
        ball.vel.x *= f; ball.vel.z *= f;
        ball.w = v3_scale(v3_cross(v3(0, 1, 0), ball.vel), 1.0f / BR);
    }
    float wl = v3_len(ball.w);
    if (wl > 1e-3f) m3_rotate_world(&ball.orient, v3_scale(ball.w, 1.0f / wl), -wl * dt);
    m3_orthonormalize(&ball.orient);
    return imp;
}

/* ===================================================================== */
/*  AI                                                                   */
/* ===================================================================== */
/* AI skill s: 0 easy, 1 medium, 2 hard, 3 elite (career teams sit in between) */
static float ai_thr(float s)   { float t = 0.78f + 0.09f * s; return t > 1 ? 1 : t; }
static float ai_think_t(float s) { float t = 0.30f - 0.085f * s; return t < 0.04f ? 0.04f : t; }

static Vec3 predict_ball(float t) {
    Vec3 p = v3_add(ball.pos, v3_scale(ball.vel, t));
    float y = ball.pos.y + ball.vel.y * t - 0.5f * GRAV * t * t;
    if (y < BR) y = BR + (BR - y) * 0.4f;
    p.y = y;
    p.x = clampf(p.x, -(AW - BR), AW - BR);
    p.z = clampf(p.z, -(AL - BR), AL - BR);
    return p;
}

/* steer a car toward a point on the floor */
static void ai_drive_to(Car *k, Vec3 tgt, float thr, int may_boost, float dt) {
    Ctrl *c = &k->c;
    Vec3 to = flat(v3_sub(tgt, k->pos));
    float dist = v3_len(to);
    float want = atan2f(to.x, to.z);
    float err = wrap_pi(want - k->yaw);
    c->steer = clampf(err * 2.6f, -1, 1);
    c->throttle = thr;
    c->slide = fabsf(err) > 1.3f && v3_len(k->vel) > 5;
    if (fabsf(err) > 2.2f && dist < 4) { c->throttle = -1; c->steer = -c->steer; }
    c->boost = may_boost && fabsf(err) < 0.22f && dist > 6 && k->ground && k->boost > 5;
    (void)dt;
}

static void ai_think(Car *k, int idx, float dt) {
    Ctrl *c = &k->c;
    int jp = 0;
    c->jump_press = 0; c->pitch = 0; c->roll = 0;
    float s = (float)team_sign(k->team);
    Vec3 opp_goal = v3(0, 0, s * (AL + 1.0f));
    Vec3 own_goal = v3(0, 0, -s * AL);
    Vec3 cc = car_center(k);

    /* roles: the team car with the cheapest approach attacks the ball */
    float my_cost = 0, best = 1e9f; int attacker = -1, nteam = 0, rank = 0;
    for (int i = 0; i < g_ncar; i++) {
        Car *o = &car[i];
        if (o->team != k->team || o->dead_t > 0) continue;
        nteam++;
        Vec3 d = v3_sub(ball.pos, o->pos);
        float cost = v3_len(flat(d));
        if ((ball.pos.z - o->pos.z) * s < -1.0f) cost += 9.0f;   /* on the wrong side */
        if (i == 0 && !o->ai) cost -= 2.0f;                         /* trust the human */
        if (cost < best) { best = cost; attacker = i; }
        if (i == idx) my_cost = cost;
    }
    for (int i = 0; i < g_ncar; i++) {
        Car *o = &car[i];
        if (i == idx || o->team != k->team || o->dead_t > 0) continue;
        Vec3 d = v3_sub(ball.pos, o->pos);
        float cost = v3_len(flat(d)) + ((ball.pos.z - o->pos.z) * s < -1.0f ? 9.0f : 0);
        if (cost < my_cost) rank++;
    }
    (void)nteam;
    const float sk = k->skill;
    float thr = ai_thr(sk);

    /* stuck against a wall: back out */
    if (k->reverse_t > 0) {
        k->reverse_t -= dt;
        c->throttle = -1; c->steer = c->steer > 0 ? -1 : 1; c->boost = 0; c->slide = 0;
        c->jump = 0;
        return;
    }
    if (k->ground && c->throttle > 0.5f && v3_len(k->vel) < 1.0f) {
        k->stuck_t += dt;
        if (k->stuck_t > 0.9f) { k->stuck_t = 0; k->reverse_t = 0.7f; }
    } else k->stuck_t = 0;

    /* jump / dodge sequences run to completion */
    if (k->aj_state) {
        k->aj_t += dt;
        c->jump = k->aj_t < 0.18f;
        if (k->aj_state == 2 && k->aj_t > 0.12f && !k->dodged) {
            c->jump_press = 1; c->pitch = 1; c->steer = 0;
            k->aj_state = 0;
        } else if (k->aj_state == 3) {
            /* aerial: steer the nose at the ball and boost while it points there */
            if (k->ground && k->aj_t > 0.3f) k->aj_state = 0;
            else if (k->aj_t > 2.2f || g_last_touch == idx) { if (!k->ground) { c->boost = 0; c->pitch = 0; c->steer = 0; return; } k->aj_state = 0; }
            else {
                c->jump = k->aj_t < 0.2f;
                if (k->aj_t > 0.15f) {
                    Vec3 d = v3_norm(v3_sub(v3_add(ball.pos, v3_scale(ball.vel, 0.2f)), cc));
                    Vec3 l = m3_mul_v3_t(&k->rot, d);
                    c->pitch = clampf(-l.y * 3.0f, -1, 1);
                    c->steer = clampf(l.x * 3.0f, -1, 1);
                    c->roll = 0;
                    c->boost = l.z > 0.6f && k->boost > 0;
                } else { c->pitch = -1; c->boost = 0; }
                c->throttle = 1;
                return;
            }
        } else if (k->aj_state == 1 && k->aj_t > 0.25f && ball.pos.y > cc.y + 1.2f && !k->dodged && sk >= 0.8f) {
            c->jump_press = 1;                                  /* double jump to reach */
            k->aj_state = 0;
        } else if (k->aj_t > 0.6f) k->aj_state = 0;
        if (!k->ground) { c->throttle = 1; c->boost = 0; return; }
    }
    c->jump = 0;
    if (!k->ground) {                                           /* keep level in the air */
        c->pitch = clampf(k->rot.r[2].y * 2.0f, -1, 1);
        c->throttle = 0; c->boost = 0;
        return;
    }

    if (k->kick_delay > 0 && g_state == ST_PLAY) {
        k->kick_delay -= dt;
        c->throttle = 0; c->boost = 0; c->steer = 0;
        return;
    }
    k->think_t -= dt;
    Vec3 tgt = k->aim;
    int may_boost = sk > 0.5f || frand() < 0.02f;
    if (idx == attacker) {
        float dist = v3_len(flat(v3_sub(ball.pos, cc)));
        float t = clampf(dist / (v3_len(k->vel) + 6.0f), 0, 1.3f);
        Vec3 bp = predict_ball(t * clampf(0.5f + 0.25f * sk, 0, 1));
        if (k->think_t <= 0) {
            k->think_t = ai_think_t(sk);
            Vec3 aim_goal = v3(clampf(bp.x * 0.25f, -GW * 0.6f, GW * 0.6f), 0, opp_goal.z);
            if (sk < 1) aim_goal.x += (frand() - 0.5f) * 6 * (1 - sk);
            else if (sk > 2.4f) aim_goal.x = (frand() < 0.5f ? -1 : 1) * GW * 0.7f;   /* elite: aim for a corner */
            Vec3 shot = v3_norm(flat(v3_sub(aim_goal, bp)));
            /* defending deep: clear it to the side instead of shooting */
            if ((bp.z - own_goal.z) * s < 8.0f) shot = v3_norm(v3(bp.x > 0 ? 1.0f : -1.0f, 0, s * 1.2f));
            Vec3 behind = v3_sub(bp, v3_scale(shot, BR + 1.4f));
            Vec3 rel = flat(v3_sub(k->pos, bp));
            float ahead = v3_dot(rel, shot);
            if (ahead > -0.6f) {
                /* we're on the wrong side: loop round the ball */
                Vec3 side = v3(shot.z, 0, -shot.x);
                if (v3_dot(rel, side) < 0) side = v3_scale(side, -1);
                tgt = v3_add(v3_sub(bp, v3_scale(shot, 4.0f)), v3_scale(side, 3.2f));
            } else if (v3_len(flat(v3_sub(behind, k->pos))) < 3.0f || -ahead < 4.0f) {
                tgt = bp;                                          /* drive through it */
            } else tgt = behind;
            if (v3_len2(flat(ball.pos)) < 0.01f && v3_len2(ball.vel) < 0.01f) tgt.x += k->kick_off;   /* kickoff */
            k->aim = tgt;
        }
        float rbx = v3_len(flat(v3_sub(ball.pos, cc)));
        Vec3 tob = v3_norm(flat(v3_sub(ball.pos, cc)));
        float facing = v3_dot(tob, k->rot.r[2]);
        /* jump for a ball in the air in front of us */
        if (!mc.puck && sk >= 2.5f && ball.pos.y > 4.0f && ball.pos.y < 8.5f && rbx < 2.0f + ball.pos.y * 1.3f
            && facing > 0.85f && k->boost > 30 && ball.vel.y < 4.0f
            && (ball.pos.z - cc.z) * s > -1.0f) { jp = 1; k->aj_state = 3; k->aj_t = 0; }
        else if (!mc.puck && sk >= 0.8f && ball.pos.y > 2.0f && ball.pos.y < 5.0f && rbx < 1.0f + ball.pos.y * 0.9f && facing > 0.7f
            && ball.vel.y < 3.0f) { jp = 1; k->aj_state = 1; k->aj_t = 0; }
        /* dodge into a low ball for a power shot */
        else if (sk >= 1.8f && ball.pos.y < 1.8f && rbx < 3.2f && rbx > 1.6f && facing > 0.93f && v3_len(k->vel) > 7
                 && v3_dot(v3_sub(opp_goal, ball.pos), k->rot.r[2]) > 0) { jp = 1; k->aj_state = 2; k->aj_t = 0; }
        ai_drive_to(k, tgt, thr, may_boost, dt);
    } else {
        /* support / keeper: sit between the ball and our goal, face the ball */
        float back = (rank >= 1 && g_ncar >= 6 && rank == 2) ? 0.12f : 0.45f;
        Vec3 spot = v3_lerp(own_goal, flat(ball.pos), back);
        spot.z += s * 1.5f;
        spot.x = clampf(spot.x, -(AW - 3), AW - 3);
        /* low on boost and nothing urgent: grab the nearest big pad on our half */
        if (k->boost < 25 && (ball.pos.z - own_goal.z) * s > 14) {
            float bd = 1e9f;
            for (int i = 0; i < 6; i++) {
                if (pad[i].t > 0 || (pad[i].z - own_goal.z) * s > AL) continue;
                float dd = v3_len(flat(v3_sub(v3(pad[i].x, 0, pad[i].z), k->pos)));
                if (dd < bd) { bd = dd; spot = v3(pad[i].x, 0, pad[i].z); }
            }
        }
        float dd = v3_len(flat(v3_sub(spot, k->pos)));
        if (dd < 2.0f) {
            /* parked: turn to watch the ball */
            Vec3 to = flat(v3_sub(ball.pos, k->pos));
            float err = wrap_pi(atan2f(to.x, to.z) - k->yaw);
            c->steer = clampf(err * 2.0f, -1, 1);
            c->throttle = fabsf(err) > 0.4f ? 0.5f : 0.0f;
            c->boost = 0; c->slide = 0;
        } else ai_drive_to(k, spot, thr * clampf(dd / 5.0f, 0.4f, 1.0f), may_boost && dd > 12, dt);
    }
    if (jp) { c->jump_press = 1; c->jump = 1; }
}

/* ===================================================================== */
/*  Player input                                                         */
/* ===================================================================== */
static void player_ctrl(Car *k, const MoteInput *in) {
    Ctrl *c = &k->c;
    /* triggers drive: RB accelerates, LB brakes / reverses, both = powerslide.
     * The d-pad steers on the ground and tilts the car in the air, where LB
     * (no braking in the air) turns LEFT/RIGHT into a roll. */
    int up = mote_pressed(in, MOTE_BTN_UP), dn = mote_pressed(in, MOTE_BTN_DOWN);
    int lf = mote_pressed(in, MOTE_BTN_LEFT), rt = mote_pressed(in, MOTE_BTN_RIGHT);
    int gas = mote_pressed(in, MOTE_BTN_RB), brk = mote_pressed(in, MOTE_BTN_LB);
    c->throttle = (float)(gas - brk);
    c->slide = gas && brk;
    if (c->slide) c->throttle = 1.0f;
    c->pitch = (float)(up - dn);
    c->steer = (float)(rt - lf);
    c->roll = brk;
    c->jump = mote_pressed(in, MOTE_BTN_A);
    c->jump_press = mote_just_pressed(in, MOTE_BTN_A);
    c->boost = mote_pressed(in, MOTE_BTN_B);
}

/* ===================================================================== */
/*  Camera                                                               */
/* ===================================================================== */
static Vec3 cam_pos = { 0, 6, -30 }, cam_tgt = { 0, 0, 0 };

static void camera_clamp(Vec3 *p) {
    float lim_z = AL - 0.4f;
    /* the camera may follow the car into a goal, never wander in by itself */
    if (fabsf(car[0].pos.z) > AL - 0.5f && fabsf(p->x) < GW - 0.4f && p->y < GH - 0.3f) lim_z = AL + GD - 0.4f;
    p->x = clampf(p->x, -(AW - 0.4f), AW - 0.4f);
    p->z = clampf(p->z, -lim_z, lim_z);
    p->y = clampf(p->y, 0.4f, AH - 0.4f);
    float cx = AW - CR, cz = AL - CR;
    if (fabsf(p->x) > cx && fabsf(p->z) > cz) {
        float dx = fabsf(p->x) - cx, dz = fabsf(p->z) - cz, d = sqrtf(dx * dx + dz * dz);
        if (d > CR - 0.4f) {
            float k = (CR - 0.4f) / d;
            p->x = (p->x < 0 ? -1 : 1) * (cx + dx * k);
            p->z = (p->z < 0 ? -1 : 1) * (cz + dz * k);
        }
    }
}

/* The follow camera keeps its distance even when that puts it behind a wall:
 * the glass, adverts and goal nets are one-sided, so from outside they vanish
 * and you see your car through them. It only stays out of the stands. */
static void cam_bound(Vec3 *p) {
    p->x = clampf(p->x, -(AW + 3.2f), AW + 3.2f);
    p->z = clampf(p->z, -(AL + 3.4f + END_PUSH), AL + 3.4f + END_PUSH);
    p->y = clampf(p->y, 0.4f, AH - 0.3f);
}

static void camera_update(float dt, int snap) {
    Car *k = &car[0];
    Vec3 want, wtgt;
    if (g_state == ST_GOAL) {
        /* watch the explosion: drift back from it, slowly circling */
        Vec3 off = flat(v3_sub(cam_pos, g_goal_pos));
        float d = v3_len(off);
        if (d < 0.1f) off = v3(0, 0, g_goal_pos.z > 0 ? -1.0f : 1.0f), d = 1;
        float want_d = 7.0f + g_timer * 1.2f;
        float a = atan2f(off.x, off.z) + dt * 0.25f;
        want = v3_add(g_goal_pos, v3(sinf(a) * want_d, 0, cosf(a) * want_d));
        want.y = 2.5f + g_timer * 0.5f;
        wtgt = v3(g_goal_pos.x, 1.6f, g_goal_pos.z);
        snap = 0;
    } else if (k->dead_t > 0) {
        want = cam_pos; wtgt = ball.pos;
    } else {
        Vec3 c = car_center(k);
        Vec3 dir;
        if (g_ballcam && !g_noball && g_ball_gone <= 0) {
            dir = flat(v3_sub(ball.pos, c));
            if (v3_len2(dir) < 1.0f) dir = flat(k->rot.r[2]);
            dir = v3_norm(dir);
            wtgt = ball.pos;
            /* keep the car in frame: the look point never drops below it, and a
             * high ball only tilts the view so far */
            float hd = v3_len(flat(v3_sub(ball.pos, c)));
            wtgt.y = clampf(wtgt.y, c.y + 0.3f, c.y + 1.0f + hd * 0.45f);
        } else {
            dir = k->ground ? k->rot.r[2] : flat(k->vel);
            if (v3_len2(dir) < 0.5f) dir = flat(k->rot.r[2]);
            dir = v3_norm(dir);
            wtgt = v3_add(c, v3_add(v3_scale(dir, 8.0f), v3(0, 0.9f, 0)));
        }
        want = v3_sub(c, v3_scale(dir, 4.4f));
        want.y = c.y + 1.9f;
    }
#ifdef MOTE_HOST
    static int top = -1; if (top < 0) top = getenv("BB_TOPCAM") != 0;
    if (top) { cam_pos = v3(0, 40, -0.1f); cam_tgt = v3(0, 0, 0); return; }
    static int cc = -1; if (cc < 0) cc = getenv("BB_CARCAM") != 0;
    if (cc) { float an = g_time * 0.6f; Vec3 c = car_center(&car[0]);
              cam_pos = v3_add(c, v3(sinf(an) * 2.2f, 0.9f, cosf(an) * 2.2f)); cam_tgt = c; return; }
#endif
    int follow = g_state != ST_GOAL && k->dead_t <= 0;
    if (follow) cam_bound(&want);
    else camera_clamp(&want);
#ifdef MOTE_HOST
    if (getenv("BB_CAMDBG")) fprintf(stderr, "CAM car(%.2f %.2f %.2f) want(%.2f %.2f %.2f) pos(%.2f %.2f %.2f) tgt(%.2f %.2f %.2f) ball(%.2f %.2f %.2f)\n",
        k->pos.x, k->pos.y, k->pos.z, want.x, want.y, want.z, cam_pos.x, cam_pos.y, cam_pos.z, cam_tgt.x, cam_tgt.y, cam_tgt.z, ball.pos.x, ball.pos.y, ball.pos.z);
#endif
    float s = snap ? 1.0f : 1 - expf(-9 * dt), s2 = snap ? 1.0f : 1 - expf(-12 * dt);
    cam_pos = v3_lerp(cam_pos, want, s);
    cam_tgt = v3_lerp(cam_tgt, wtgt, s2);

    /* never tilt so far up (after a high ball) that your own car drops off
     * the bottom of the screen: keep it within ~17 degrees below the view
     * centre, which puts it no lower than about two-thirds down the screen */
    if (g_state != ST_GOAL && k->dead_t <= 0 && g_state != ST_TITLE) {
        Vec3 d = v3_sub(cam_tgt, cam_pos);
        float dl = v3_len(d);
        Vec3 v = v3_sub(car_center(k), cam_pos);
        float vh = v3_len(flat(v));
        if (dl > 0.01f && vh > 0.3f) {
            float hd = v3_len(flat(d));
            float e_view = atan2f(d.y, hd), e_car = atan2f(v.y, vh);
            const float MAXDOWN = 0.30f;
            if (e_view - e_car > MAXDOWN) {
                float e = e_car + MAXDOWN;
                Vec3 h = hd > 0.01f ? v3_scale(flat(d), 1.0f / hd) : v3_norm(flat(v));
                cam_tgt = v3_add(cam_pos, v3_scale(v3_add(v3_scale(h, cosf(e)), v3(0, sinf(e), 0)), dl));
            }
        }
    }
}

/* ===================================================================== */
/*  Rendering                                                            */
/* ===================================================================== */
/* camera state the sky pass reads (set in draw_world) */
static float g_cam_yaw, g_cam_pitch;
static const float FOCAL = 64.0f / 0.7002f;      /* fov 70: 64 / tan(35 deg) */

#define NSTAR 48
static float star_az[NSTAR], star_el[NSTAR]; static uint8_t star_b[NSTAR];

static void bg_sky(uint16_t *fb, int y0, int y1) {
    float hz = 64.0f - FOCAL * tanf(clampf(g_cam_pitch, -1.2f, 1.2f));
    for (int y = y0; y < y1; y++) {
        float t = clampf((hz - y) / 110.0f, 0, 1);          /* 0 at the horizon, 1 high up */
        int r = (int)(46 - 40 * t), g = (int)(44 - 36 * t), b = (int)(78 - 52 * t);
        if (y > hz) { r = 16; g = 18; b = 30; }
        uint16_t c = MOTE_RGB565(r, g, b);
        uint16_t *row = fb + y * 128;
        for (int x = 0; x < 128; x++) row[x] = c;
    }
    for (int i = 0; i < NSTAR; i++) {
        float da = wrap_pi(star_az[i] - g_cam_yaw);
        if (fabsf(da) > 0.75f) continue;
        int x = 64 + (int)(FOCAL * tanf(da));
        int y = (int)(hz - FOCAL * tanf(star_el[i]));
        if (x < 0 || x > 127 || y < y0 || y >= y1) continue;
        uint8_t v = star_b[i];
        fb[y * 128 + x] = MOTE_RGB565(v, v, v + 20 > 255 ? 255 : v + 20);
    }
}

static void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint16_t base, uint32_t fl) {
    Vec3 n = v3_norm(v3_cross(v3_sub(b, a), v3_sub(c, a)));
    uint16_t col = shade(base, shade_k(n));
    mote->scene_add_tri(a, b, c, col, fl);
    mote->scene_add_tri(a, c, d, col, fl);
}
static void quad_flat(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint16_t col, uint32_t fl) {
    mote->scene_add_tri(a, b, c, col, fl);
    mote->scene_add_tri(a, c, d, col, fl);
}

/* ---- static stadium geometry: textured quads built once ---------------- */
typedef struct {
    Mesh m; MeshVert v[4]; MeshFace f[2];
    uint8_t uv[12], uv2[12];      /* uv2: the crowd's cheering frame */
    Vec3 c; uint8_t kind;
} TQuad;
enum { TQ_FIELD, TQ_BOARD, TQ_CROWD, TQ_BALCONY, TQ_NET, TQ_GLASS };
#define MAXTQ 300
static TQuad tq[MAXTQ];
static int ntq;

/* p0 bottom-left, p1 bottom-right, p2 top-right, p3 top-left (as seen from the
 * side the face is lit from); uv rect u0..u1 x v0(top)..v1(bottom), 0..255 */
static TQuad *tquad(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, const MoteImage *img,
                    int u0, int v0, int u1, int v1, Vec3 face_toward, int kind) {
    if (ntq >= MAXTQ) return 0;
    TQuad *q = &tq[ntq++];
    /* keep the image the right way round for whoever looks at the lit side */
    if (v3_dot(v3_cross(v3_sub(p1, p0), v3_sub(p3, p0)), face_toward) > 0) {
        Vec3 t = p0; p0 = p1; p1 = t; t = p2; p2 = p3; p3 = t;
    }
    Vec3 P[4] = { p0, p1, p2, p3 };
    Vec3 c = v3_scale(v3_add(v3_add(p0, p1), v3_add(p2, p3)), 0.25f);
    /* opaque tiles overlap their neighbours by a few cm: shared edges between
     * separate meshes are not watertight, and a gap shows the sky through the floor */
    if (kind != TQ_GLASS && kind != TQ_NET)
        for (int i = 0; i < 4; i++) {
            Vec3 d = v3_sub(P[i], c);
            float l = v3_len(d);
            if (l > 0.01f) P[i] = v3_add(P[i], v3_scale(d, 0.05f / l));
        }
    float sc = 0.01f, br = 0;
    for (int i = 0; i < 4; i++) {
        Vec3 d = v3_sub(P[i], c);
        if (fabsf(d.x) > sc) sc = fabsf(d.x);
        if (fabsf(d.y) > sc) sc = fabsf(d.y);
        if (fabsf(d.z) > sc) sc = fabsf(d.z);
        if (v3_len(d) > br) br = v3_len(d);
    }
    for (int i = 0; i < 4; i++) {
        Vec3 d = v3_scale(v3_sub(P[i], c), 127.0f / (sc * 1.01f));
        q->v[i] = (MeshVert){ (int8_t)lrintf(d.x), (int8_t)lrintf(d.y), (int8_t)lrintf(d.z) };
    }
    Vec3 n = v3_scale(v3_norm(v3_cross(v3_sub(p1, p0), v3_sub(p3, p0))), -1);
    int8_t nx = (int8_t)lrintf(n.x * 127), ny = (int8_t)lrintf(n.y * 127), nz = (int8_t)lrintf(n.z * 127);
    q->f[0] = (MeshFace){ 0, 1, 2, nx, ny, nz };
    q->f[1] = (MeshFace){ 0, 2, 3, nx, ny, nz };
    uint8_t U0 = (uint8_t)u0, U1 = (uint8_t)u1, V0 = (uint8_t)v0, V1 = (uint8_t)v1;
    uint8_t uv[12] = { U0, V1, U1, V1, U1, V0,   U0, V1, U1, V0, U0, V0 };
    memcpy(q->uv, uv, 12); memcpy(q->uv2, uv, 12);
    q->m = (Mesh){ .verts = q->v, .faces = q->f, .nverts = 4, .nfaces = 2, .color = 0xFFFF,
                   .scale = sc * 1.01f, .bound_r = br + 0.05f, .texture = img, .face_uvs = q->uv };
    q->c = c; q->kind = (uint8_t)kind;
    return q;
}

/* the arena's outline in plan view: segments with outward normals */
typedef struct { float x0, z0, x1, z1; Vec3 n0, n1; uint8_t goal, end; } Seg;
#define MAXSEG 32
static Seg seg[MAXSEG];
static int nseg;
static void seg_add(float x0, float z0, float x1, float z1, Vec3 n0, Vec3 n1, int goal, int end) {
    seg[nseg++] = (Seg){ x0, z0, x1, z1, n0, n1, (uint8_t)goal, (uint8_t)end };
}
static void perim_build(void) {
    nseg = 0;
    float ex = AW - CR, ez = AL - CR;
    for (int s = -1; s <= 1; s += 2) {
        int end = s < 0 ? 1 : 2;
        Vec3 n = v3(0, 0, (float)s);
        seg_add(-ex, s * AL, -GW, s * AL, n, n, 0, end);
        seg_add(-GW, s * AL, GW, s * AL, n, n, 1, end);
        seg_add(GW, s * AL, ex, s * AL, n, n, 0, end);
        Vec3 m = v3((float)s, 0, 0);
        for (int i = 0; i < 5; i++)
            seg_add(s * AW, -ez + 2 * ez * i / 5, s * AW, -ez + 2 * ez * (i + 1) / 5, m, m, 0, 0);
    }
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            for (int i = 0; i < 3; i++) {
                float a0 = i * 1.5707963f / 3, a1 = (i + 1) * 1.5707963f / 3;
                Vec3 n0 = v3(sx * cosf(a0), 0, sz * sinf(a0)), n1 = v3(sx * cosf(a1), 0, sz * sinf(a1));
                seg_add(sx * ex + n0.x * CR, sz * ez + n0.z * CR, sx * ex + n1.x * CR, sz * ez + n1.z * CR,
                        n0, n1, 0, sz < 0 ? 1 : 2);
            }
}
/* a point d metres out from a segment end at height y */
/* the stands behind each goal sit further back (blending round the corners),
 * so the camera has room behind a car that is deep in its own goal */
static Vec3 seg_pt(const Seg *s, int end, float d, float y) {
    Vec3 n = end ? s->n1 : s->n0;
    if (d > 0) d += END_PUSH * n.z * n.z;
    return end ? v3(s->x1 + n.x * d, y, s->z1 + n.z * d)
               : v3(s->x0 + n.x * d, y, s->z0 + n.z * d);
}

/* stand profile: (distance out, height) */
#define KB_H   1.1f
#define T1_D0  3.6f
#define T1_Y0  0.6f
#define T1_D1  9.0f
#define T1_Y1  5.4f
#define BAL_Y  6.5f
#define T2_D0  9.2f
#define T2_D1 14.5f
#define T2_Y1 11.5f
#define ROOF_Y 14.0f

static void stadium_build(void) {
    ntq = 0;
    perim_build();
    Vec3 up = v3(0, 1, 0);
    for (int k = 0; k < nseg; k++) {
        Seg *s = &seg[k];
        Vec3 in = v3_scale(v3_add(s->n0, s->n1), -0.5f);
        const MoteImage *crowd = s->end == 1 ? &crowd_b_img : s->end == 2 ? &crowd_o_img : &crowd_n_img;
        int ad = k % 4;
        if (!s->goal)                                          /* advert kickboard */
            tquad(seg_pt(s, 1, 0, 0), seg_pt(s, 0, 0, 0), seg_pt(s, 0, 0, KB_H), seg_pt(s, 1, 0, KB_H),
                  &ads_img, 0, ad * 64, 255, ad * 64 + 63, in, TQ_BOARD);
        for (int r = 0; r < 2; r++) {                          /* lower tier: two bands of crowd */
            float t0 = r / 2.0f, t1 = (r + 1) / 2.0f;
            float d0 = T1_D0 + (T1_D1 - T1_D0) * t0, d1 = T1_D0 + (T1_D1 - T1_D0) * t1;
            float y0 = T1_Y0 + (T1_Y1 - T1_Y0) * t0, y1 = T1_Y0 + (T1_Y1 - T1_Y0) * t1;
            TQuad *q = tquad(seg_pt(s, 1, d0, y0), seg_pt(s, 0, d0, y0), seg_pt(s, 0, d1, y1), seg_pt(s, 1, d1, y1),
                             crowd, 0, 0, 255, 127, v3_add(in, up), TQ_CROWD);
            if (q) { uint8_t u2[12] = { 0,255, 255,255, 255,128,  0,255, 255,128, 0,128 }; memcpy(q->uv2, u2, 12); }
        }
        tquad(seg_pt(s, 1, T1_D1, T1_Y1), seg_pt(s, 0, T1_D1, T1_Y1), seg_pt(s, 0, T1_D1, BAL_Y), seg_pt(s, 1, T1_D1, BAL_Y),
              &ads_img, 0, ((k + 2) % 4) * 64, 255, ((k + 2) % 4) * 64 + 63, in, TQ_BALCONY);
        for (int r = 0; r < 2; r++) {                          /* upper tier */
            float t0 = r / 2.0f, t1 = (r + 1) / 2.0f;
            float d0 = T2_D0 + (T2_D1 - T2_D0) * t0, d1 = T2_D0 + (T2_D1 - T2_D0) * t1;
            float y0 = BAL_Y + (T2_Y1 - BAL_Y) * t0, y1 = BAL_Y + (T2_Y1 - BAL_Y) * t1;
            TQuad *q = tquad(seg_pt(s, 1, d0, y0), seg_pt(s, 0, d0, y0), seg_pt(s, 0, d1, y1), seg_pt(s, 1, d1, y1),
                             crowd, 0, 0, 255, 127, v3_add(in, up), TQ_CROWD);
            if (q) { uint8_t u2[12] = { 0,255, 255,255, 255,128,  0,255, 255,128, 0,128 }; memcpy(q->uv2, u2, 12); }
        }
    }
    /* goal nets (see-through: the texture's holes are colour-keyed) */
    for (int s = -1; s <= 1; s += 2) {
        float z0 = s * AL, z1 = s * (AL + GD);
        Vec3 back = v3(0, 0, -(float)s);
        tquad(v3(GW, 0, z1), v3(-GW, 0, z1), v3(-GW, GH, z1), v3(GW, GH, z1), &net_img, 0, 0, 255, 255, back, TQ_NET);
        tquad(v3(-GW, 0, z0), v3(-GW, 0, z1), v3(-GW, GH, z1), v3(-GW, GH, z0), &net_img, 0, 0, 255, 255, v3(1, 0, 0), TQ_NET);
        tquad(v3(GW, 0, z1), v3(GW, 0, z0), v3(GW, GH, z0), v3(GW, GH, z1), &net_img, 0, 0, 255, 255, v3(-1, 0, 0), TQ_NET);
        tquad(v3(-GW, GH, z0), v3(GW, GH, z0), v3(GW, GH, z1), v3(-GW, GH, z1), &net_img, 0, 0, 255, 255, v3(0, -1, 0), TQ_NET);
    }
    /* the glass upper walls go last: they blend over the crowd behind them */
    for (int k = 0; k < nseg; k++) {
        Seg *s = &seg[k];
        Vec3 in = v3_scale(v3_add(s->n0, s->n1), -0.5f);
        float yb = s->goal ? GH : KB_H;
        tquad(seg_pt(s, 1, 0, yb), seg_pt(s, 0, 0, yb), seg_pt(s, 0, 0, AH), seg_pt(s, 1, 0, AH),
              &glass_img, 0, 0, 255, 255, in, TQ_GLASS);
    }
    /* stars: fixed sky directions */
    for (int i = 0; i < NSTAR; i++) {
        star_az[i] = frand() * TPI - 3.14159265f;
        star_el[i] = 0.25f + frand() * 0.9f;
        star_b[i] = (uint8_t)(120 + (int)(frand() * 135));
    }
}

static float g_cheer;     /* crowd on its feet (seconds left) */
static Car   g_show;      /* the garage showroom car */
static int   g_gar_pick[4];   /* garage: body, stripe, trail, blast on show */
static int   g_garage;    /* drawing the garage instead of the match */

static void draw_stadium(void) {
    int cheer_frame = g_cheer > 0 && ((int)(g_time * 7.0f) & 1);
    for (int i = 0; i < ntq; i++) {
        TQuad *q = &tq[i];
        if (q->kind == TQ_CROWD) q->m.face_uvs = cheer_frame ? q->uv2 : q->uv;
        MoteObject o = { .pos = q->c, .basis = m3_identity(), .mesh = &q->m };
        if (q->kind == TQ_GLASS) mote->scene_add_object_ex(&o, MOTE_DRAW_BLEND(MOTE_BLEND_ALPHA) | MOTE_DRAW_NO_DEPTH_WRITE);
        else mote->scene_add_object(&o);
    }
    /* flat structure: concourse floor, fascia + roof, light rails */
    const uint16_t conc = MOTE_RGB565(30, 32, 44), fascia = MOTE_RGB565(24, 26, 38), roof = MOTE_RGB565(14, 16, 24);
    const uint16_t rail = MOTE_RGB565(170, 190, 220);
    for (int k = 0; k < nseg; k++) {
        Seg *s = &seg[k];
        /* concourse floor, starting behind the goal box so it never covers a car in the goal */
        float cin = s->goal ? GD : 0, cy = 0.3f;
        Vec3 i0 = v3(s->x0 + s->n0.x * cin, cy, s->z0 + s->n0.z * cin), i1 = v3(s->x1 + s->n1.x * cin, cy, s->z1 + s->n1.z * cin);
        quad_flat(i0, i1, seg_pt(s, 1, T1_D0, cy), seg_pt(s, 0, T1_D0, cy), conc, 0);
        quad_flat(seg_pt(s, 0, T1_D0, cy), seg_pt(s, 1, T1_D0, cy), seg_pt(s, 1, T1_D0, T1_Y0), seg_pt(s, 0, T1_D0, T1_Y0), shade(conc, 0.8f), 0);
        quad_flat(seg_pt(s, 0, T2_D1, T2_Y1), seg_pt(s, 1, T2_D1, T2_Y1), seg_pt(s, 1, T2_D1, ROOF_Y), seg_pt(s, 0, T2_D1, ROOF_Y), fascia, 0);
        quad_flat(seg_pt(s, 0, T2_D1, ROOF_Y), seg_pt(s, 1, T2_D1, ROOF_Y), seg_pt(s, 1, 8.0f, ROOF_Y + 1.4f), seg_pt(s, 0, 8.0f, ROOF_Y + 1.4f), roof, 0);
        /* glass frame: posts at the joins + a top rail; team-colour LED strip on the boards */
        mote->scene_add_line(seg_pt(s, 0, 0, KB_H), seg_pt(s, 0, 0, AH), MOTE_RGB565(90, 110, 150));
        mote->scene_add_line(seg_pt(s, 0, 0, AH), seg_pt(s, 1, 0, AH), rail);
        if (!s->goal) {
            uint16_t led = s->end == 1 ? TEAM_COL[0][1] : s->end == 2 ? TEAM_COL[1][1]
                         : (s->z0 + s->z1 < 0 ? TEAM_COL[0][0] : TEAM_COL[1][0]);
            mote->scene_add_line(seg_pt(s, 0, -0.02f, KB_H), seg_pt(s, 1, -0.02f, KB_H), led);
        }
        /* floodlight on the roof lip */
        Vec3 lp = v3_lerp(seg_pt(s, 0, 8.4f, ROOF_Y + 1.1f), seg_pt(s, 1, 8.4f, ROOF_Y + 1.1f), 0.5f);
        mote->scene_add_billboard(lp, &glows_img, GL_WARM * 16, 0, 16, 16, 2.6f, MOTE_BLEND_ADD);
    }
}

/* ---- the pitch: flat-shaded stripes + crisp line markings ---------------- */
static void floor_line(float x0, float z0, float x1, float z1, float w, uint16_t col) {
    Vec3 d = v3_norm(v3(x1 - x0, 0, z1 - z0));
    Vec3 n = v3(d.z * w, 0, -d.x * w);
    float y = 0.015f;
    Vec3 a = v3(x0 - n.x, y, z0 - n.z), b = v3(x0 + n.x, y, z0 + n.z);
    Vec3 c = v3(x1 + n.x, y, z1 + n.z), e = v3(x1 - n.x, y, z1 - n.z);
    quad_flat(a, b, c, e, col, MOTE_DRAW_NO_DEPTH_WRITE);
}

#define NXC 10
#define NZC 12
static void draw_floor(void) {
    float cw = 2 * AW / NXC, cl = 2 * AL / NZC;
    uint16_t g1 = MOTE_RGB565(46, 128, 72), g2 = MOTE_RGB565(40, 114, 64);
    if (mc.puck) { g1 = MOTE_RGB565(200, 222, 240); g2 = MOTE_RGB565(186, 210, 232); }   /* ice */
    float kf = shade_k(v3(0, 1, 0));
    for (int j = 0; j < NZC; j++) {
        float z0 = -AL + j * cl, z1 = z0 + cl;
        float zm = (z0 + z1) * 0.5f;
        uint16_t base = (j & 1) ? g1 : g2;
        /* tint the ends toward the team defending them */
        float t = clampf((fabsf(zm) - 8) / 14.0f, 0, 1) * (mc.puck ? 0.18f : 0.28f);
        base = lerp565(base, zm < 0 ? TEAM_COL[0][0] : TEAM_COL[1][0], t);
        uint16_t col = shade(base, kf);
        for (int i = 0; i < NXC; i++) {
            float x0 = -AW + i * cw, x1 = x0 + cw;
            quad_flat(v3(x0, 0, z0), v3(x1, 0, z0), v3(x1, 0, z1), v3(x0, 0, z1), col, 0);
        }
    }
    const uint16_t wl = mc.puck ? MOTE_RGB565(200, 40, 50) : MOTE_RGB565(225, 235, 240);
    floor_line(-AW, 0, AW, 0, 0.12f, wl);
    for (int i = 0; i < 20; i++) {
        float a0 = i * TPI / 20, a1 = (i + 1) * TPI / 20;
        floor_line(cosf(a0) * 4, sinf(a0) * 4, cosf(a1) * 4, sinf(a1) * 4, 0.1f, wl);
    }
    for (int s = -1; s <= 1; s += 2) {
        float z0 = s * AL, z1 = s * (AL - 5);
        floor_line(-6.5f, z1, 6.5f, z1, 0.1f, wl);
        floor_line(-6.5f, z0, -6.5f, z1, 0.1f, wl);
        floor_line(6.5f, z0, 6.5f, z1, 0.1f, wl);
        floor_line(-GW, z0, GW, z0, 0.14f, TEAM_COL[s > 0 ? 1 : 0][1]);
    }
}

static void post_box(Vec3 a, Vec3 b, float w, uint16_t col) {
    /* an axis-aligned beam from a to b (vertical post or crossbar), lit flat */
    float x0 = (a.x < b.x ? a.x : b.x) - w, x1 = (a.x > b.x ? a.x : b.x) + w;
    float y0 = (a.y < b.y ? a.y : b.y) - (a.y == b.y ? w : 0), y1 = (a.y > b.y ? a.y : b.y) + w;
    float z0 = a.z - w, z1 = a.z + w;
    quad_flat(v3(x0, y0, z0), v3(x1, y0, z0), v3(x1, y1, z0), v3(x0, y1, z0), col, 0);
    quad_flat(v3(x0, y0, z1), v3(x1, y0, z1), v3(x1, y1, z1), v3(x0, y1, z1), col, 0);
    quad_flat(v3(x0, y0, z0), v3(x0, y0, z1), v3(x0, y1, z1), v3(x0, y1, z0), shade(col, 0.8f), 0);
    quad_flat(v3(x1, y0, z0), v3(x1, y0, z1), v3(x1, y1, z1), v3(x1, y1, z0), shade(col, 0.8f), 0);
    quad_flat(v3(x0, y1, z0), v3(x1, y1, z0), v3(x1, y1, z1), v3(x0, y1, z1), col, 0);
}

static void draw_goals(void) {
    for (int s = -1; s <= 1; s += 2) {
        int team = s > 0 ? 1 : 0;
        float z0 = s * AL, z1 = s * (AL + GD);
        uint16_t fr = TEAM_COL[team][1];
        /* goal floor glows faintly in the team colour */
        quad_flat(v3(-GW, 0.005f, z0), v3(GW, 0.005f, z0), v3(GW, 0.005f, z1), v3(-GW, 0.005f, z1),
                  shade(TEAM_DARK[team], 1.4f), 0);
        post_box(v3(-GW, 0, z0), v3(-GW, GH, z0), 0.13f, fr);
        post_box(v3(GW, 0, z0), v3(GW, GH, z0), 0.13f, fr);
        post_box(v3(-GW, GH, z0), v3(GW, GH, z0), 0.13f, fr);
        /* LED edge on the goal line + glows on the frame corners */
        mote->scene_add_line(v3(-GW, 0.03f, z0), v3(GW, 0.03f, z0), fr);
        int gl = team_glow(team);
        mote->scene_add_billboard(v3(-GW, GH, z0), &glows_img, gl * 16, 0, 16, 16, 1.2f, MOTE_BLEND_ADD);
        mote->scene_add_billboard(v3(GW, GH, z0), &glows_img, gl * 16, 0, 16, 16, 1.2f, MOTE_BLEND_ADD);
    }
}

static void draw_pads(void) {
    for (int i = 0; i < NPAD; i++) {
        Pad *p = &pad[i];
        float r = p->big ? 0.9f : 0.5f;
        uint16_t col = p->t > 0 ? MOTE_RGB565(70, 70, 60) : p->big ? MOTE_RGB565(255, 160, 30) : MOTE_RGB565(250, 220, 70);
        for (int a = 0; a < 6; a++) {
            float a0 = a * TPI / 6, a1 = (a + 1) * TPI / 6;
            mote->scene_add_tri(v3(p->x, 0.02f, p->z), v3(p->x + r * cosf(a0), 0.02f, p->z + r * sinf(a0)),
                                v3(p->x + r * cosf(a1), 0.02f, p->z + r * sinf(a1)), col, MOTE_DRAW_NO_DEPTH_WRITE);
        }
        if (p->t > 0) continue;
        if (p->big) {
            float bob = 0.75f + 0.12f * sinf(g_time * 3 + i);
            mote->scene_add_sphere(v3(p->x, bob, p->z), 0.34f, MOTE_RGB565(255, 200, 80));
            mote->scene_add_billboard(v3(p->x, bob, p->z), &glows_img, GL_ORANGE * 16, 0, 16, 16,
                                      1.5f + 0.15f * sinf(g_time * 6 + i), MOTE_BLEND_ADD);
        } else {
            mote->scene_add_billboard(v3(p->x, 0.22f, p->z), &glows_img, GL_WARM * 16, 0, 16, 16,
                                      0.6f + 0.08f * sinf(g_time * 5 + i), MOTE_BLEND_ADD);
        }
    }
}

static int is_you(const Car *k) { return k == &car[0] && !k->ai; }
/* glow cell for a trail / blast choice (0 = team colour, 7 = rainbow) */
static int fx_cell(int choice, int team) {
    static const int cells[8] = { -1, GL_ORANGE, GL_BLUE, 4, 5, 6, 7, -2 };
    int c = cells[choice & 7];
    if (c == -1) return team_glow(team);
    if (c == -2) { static const int rb[6] = { GL_ORANGE, 6, 4, GL_BLUE, 5, 7 }; return rb[(int)(g_time * 8) % 6]; }
    return c;
}
static int car_trail_cell(const Car *k) {
    if (k == &g_show) return fx_cell(g_gar_pick[2], 0);
    return is_you(k) ? fx_cell(sv.eq_trail, k->team) : team_glow(k->team);
}

static Vec3 car_nozzle(const Car *k) {
    return v3_add(k->pos, v3_add(v3_scale(k->rot.r[2], -0.80f), v3_scale(k->rot.r[1], 0.27f)));
}

static void draw_car(Car *k, int idx) {
    if (k->dead_t > 0) return;
    Mat3 m = k->rot;
    Vec3 gnd = v3(k->pos.x, 0.03f, k->pos.z);
    float hgt = car_center(k).y;
    float st = clampf(0.5f - hgt * 0.07f, 0.1f, 0.5f);
    mote->scene_add_shadow_ex(gnd, v3_scale(v3_norm(flat(m.r[0])), 0.52f), v3_scale(v3_norm(flat(m.r[2])), 0.82f), st);

    int you = is_you(k) || k == &g_show;
    int body = k == &g_show ? g_gar_pick[0] : you ? sv.eq_body : k->body;
    int stripe = k == &g_show ? g_gar_pick[1] : sv.eq_stripe;
    const MoteRig *rig = BODY_RIG[body % NBODY];
    MoteRigLocal loc[7];
    mote_rig_eval(rig, 0, loc);
    MoteQuat roll  = mote_quat_axis(v3(1, 0, 0), k->wheel_spin);
    MoteQuat steer = mote_quat_axis(v3(0, 1, 0), k->vis_steer);
    loc[3].rot = mote_quat_mul(steer, roll);
    loc[4].rot = mote_quat_mul(steer, roll);
    loc[5].rot = roll;
    loc[6].rot = roll;
    uint16_t pal[7] = { TEAM_COL[k->team][k->slot % 3], 0, you ? STRIPE_COL[stripe % NSTRIPE] : TEAM_ACCENT[k->team], 0, 0, 0, 0 };
    mote_rig_draw_locals_palette(mote, rig, loc, k->pos, m, 1.0f, pal);

    Vec3 nz = car_nozzle(k);
    int tg = car_trail_cell(k);
    if (k->boosting) {
        /* rocket jet: a white-hot core and a team-colour plume */
        Vec3 back = v3_scale(m.r[2], -1);
        for (int i = 0; i < 4; i++) {
            Vec3 p = v3_add(nz, v3_scale(back, 0.10f + i * 0.20f));
            float sz = (0.62f - i * 0.12f) * (0.85f + 0.3f * frand());
            mote->scene_add_billboard(p, &glows_img, (i == 0 ? GL_HOT : tg) * 16, 0, 16, 16, sz, MOTE_BLEND_ADD);
        }
    } else {
        mote->scene_add_billboard(nz, &glows_img, GL_ORANGE * 16, 0, 16, 16, 0.22f, MOTE_BLEND_ADD);
    }
    /* headlights */
    for (int s = -1; s <= 1; s += 2) {
        Vec3 hl = v3_add(k->pos, v3_add(v3_add(v3_scale(m.r[2], 0.78f), v3_scale(m.r[1], 0.23f)), v3_scale(m.r[0], s * 0.22f)));
        mote->scene_add_billboard(hl, &glows_img, GL_WARM * 16, 0, 16, 16, 0.26f, MOTE_BLEND_ADD);
    }
    /* team arrow over every other car, so they read at a distance */
    if (idx != 0 && k != &g_show)
        mote->scene_add_billboard(v3_add(car_center(k), v3(0, 1.05f, 0)), &marker_img, k->team * 8, 0, 8, 8, 0.32f, MOTE_BLEND_NONE);
}

/* per-frame emitters: rocket trails, supersonic streaks, slide smoke, ball trail */
static void fx_emit(float dt) {
    static float acc;
    acc += dt;
    int tick = acc >= 1.0f / 30.0f;           /* emit at a steady 30 Hz whatever the frame rate */
    if (!tick) return;
    acc = 0;
    for (int i = 0; i < g_ncar; i++) {
        Car *k = &car[i];
        if (k->dead_t > 0) continue;
        float sp = v3_len(k->vel);
        if (k->boosting) {
            Vec3 nz = car_nozzle(k);
            Vec3 v = v3_add(v3_scale(k->vel, 0.25f), v3_scale(k->rot.r[2], -3.0f));
            spark(v3_add(nz, v3_scale(k->rot.r[2], -0.35f)), v, 0.42f, 0.5f, car_trail_cell(k));
            if (sp > SUPERSONIC) spark(v3_add(nz, v3(frand() * 0.3f - 0.15f, frand() * 0.2f, frand() * 0.3f - 0.15f)),
                                       v3_scale(k->vel, 0.1f), 0.3f, 0.3f, GL_HOT);
        }
        if (k->ground && k->c.slide && sp > 4) {
            for (int s = -1; s <= 1; s += 2) {
                Vec3 w = v3_add(k->pos, v3_add(v3_scale(k->rot.r[2], -0.45f), v3_scale(k->rot.r[0], s * 0.42f)));
                w.y = 0.15f;
                smoke(w, v3(frand() - 0.5f, 0.4f, frand() - 0.5f), 0.7f, 0.55f);
            }
        }
    }
    float bs = v3_len(ball.vel);
    if (bs > 11.0f && g_state == ST_PLAY && !g_noball && !mc.puck)
        spark(ball.pos, v3(0, 0, 0), 0.22f, BR * clampf(bs / 25.0f, 0.5f, 1.3f), bs > 20 ? GL_HOT : GL_WARM);
}

static void draw_ball(void) {
    if (g_noball || g_ball_gone > 0) return;
    if (g_state == ST_GOAL && g_timer > 0.02f) return;    /* exploded */
    if (mc.puck) {
        mote->scene_add_shadow(v3(ball.pos.x, 0.03f, ball.pos.z), BR * 1.05f, 0.5f);
        mote_model_draw_ex(mote, &puck, v3(ball.pos.x, 0, ball.pos.z), ball.orient, 1.0f);
        return;
    }
    float h = ball.pos.y - BR;
    mote->scene_add_shadow(v3(ball.pos.x, 0.03f, ball.pos.z), BR * clampf(1.0f - h * 0.05f, 0.5f, 1.0f),
                           clampf(0.6f - h * 0.05f, 0.12f, 0.6f));
    mote->scene_add_sphere_tex(ball.pos, BR, &ball.orient, &s_ball_tex);
}

static void draw_mode_world(void);
static void draw_world(void) {
    Vec3 cp = cam_pos;
    if (g_shake > 0) cp = v3_add(cp, v3_scale(rand_dir(), g_shake * 0.35f));
    Mat3 basis = mote_camera_look(cp, cam_tgt);
    Vec3 f = v3_norm(v3_sub(cam_tgt, cp));
    g_cam_yaw = atan2f(f.x, f.z);
    g_cam_pitch = asinf(clampf(f.y, -1, 1));
    mote->scene_camera(&basis, cp, 70.0f);
    draw_floor();
    draw_pads();
    draw_stadium();
    draw_goals();
    if (g_garage) { draw_car(&g_show, 0); parts_draw(); return; }
    for (int i = 0; i < g_ncar; i++) draw_car(&car[i], i);
    draw_ball();
    draw_mode_world();
    parts_draw();
}

/* ===================================================================== */
/*  Save, credits, career                                                */
/* ===================================================================== */
static void save_write(void) { if (mote->kv_save) mote->kv_save("bb_save", &sv, sizeof sv); }
static void save_defaults(void) {
    memset(&sv, 0, sizeof sv);
    sv.magic[0] = 'B'; sv.magic[1] = 'X'; sv.ver = 1;
    sv.own_body = 1; sv.own_stripe = 1; sv.own_trail = 1; sv.own_blast = 1;
    sv.ballcam = 1;
}
static void save_load(void) {
    save_defaults();
    Save t;
    if (mote->kv_load && mote->kv_load("bb_save", &t, sizeof t) == (int)sizeof t &&
        t.magic[0] == 'B' && t.magic[1] == 'X' && t.ver == 1) sv = t;
    else {                                         /* carry over the old win record */
        uint8_t o[8];
        if (mote->kv_load && mote->kv_load("bb_rec", o, sizeof o) == (int)sizeof o && o[0] == 'B' && o[1] == 'B') {
            sv.wins = (uint16_t)(o[3] | (o[4] << 8)); sv.played = (uint16_t)(o[5] | (o[6] << 8));
        }
    }
    g_ballcam = sv.ballcam; g_showfps = sv.showfps;
}
static int g_earned;              /* credits from the session just finished (results screens) */
static void earn(int c) { sv.credits += (uint32_t)c; g_earned += c; }

/* the leagues */
static const char *DIV_NAME[NDIV] = { "STREET LEAGUE", "CITY LEAGUE", "NATIONAL LEAGUE", "WORLD LEAGUE" };
static const char *CUP_NAME[NDIV] = { "STREET CUP", "CITY CUP", "NATIONAL CUP", "WORLD CUP" };
static const int   DIV_PER[NDIV]  = { 1, 2, 3, 3 };
static const float DIV_SKILL[NDIV] = { 0.3f, 1.1f, 1.9f, 2.6f };
#define NTEAM 24
static const char *TEAM_NAME[NTEAM] = {
    "ALLEY CATS", "SCRAPPERS", "ROAD RATS", "HUBCAPS", "GEARHEADS",
    "METRO", "HARBOUR", "SKYLINE", "IRONWORKS", "NEON",
    "TITANS", "VIPERS", "COMETS", "STORM", "RAPTORS",
    "GALAXY", "PHANTOMS", "THUNDER", "APEX", "VORTEX",
    "DYNASTY", "LEGENDS", "OLYMPUS", "EMPIRE" };
static float team_str(int id) { return id >= 20 ? 0.95f : 0.15f + 0.17f * (id % 5); }
static const char *tname(int id) { return id == 255 ? "YOU" : TEAM_NAME[id % NTEAM]; }
static const char *CUP_ROUND[3] = { "CUP QUARTER-FINAL", "CUP SEMI-FINAL", "CUP FINAL" };

static void career_new_season(void) {
    Career *c = &sv.cr;
    c->round = 0; c->cup_alive = 1; c->promoted = 0; c->league_pos = 0; c->cup_result = 0;
    c->team[0] = 255;
    for (int i = 0; i < 5; i++) c->team[i + 1] = (uint8_t)(c->div * 5 + i);
    memset(c->pts, 0, TPD); memset(c->played, 0, TPD); memset(c->won, 0, TPD);
    memset(c->gf, 0, TPD); memset(c->ga, 0, TPD);
    for (int i = 0; i < 5; i++) c->order[i] = (uint8_t)(i + 1);
    for (int i = 4; i > 0; i--) { int j = (int)(mote_rand() % (uint32_t)(i + 1)); uint8_t t = c->order[i]; c->order[i] = c->order[j]; c->order[j] = t; }
    /* cup: two teams from this division, then the final against a stronger guest */
    int a = (int)(mote_rand() % 5), b = (a + 1 + (int)(mote_rand() % 4)) % 5;
    c->cup_opp[0] = (uint8_t)(c->div * 5 + a);
    c->cup_opp[1] = (uint8_t)(c->div * 5 + b);
    c->cup_opp[2] = (uint8_t)(c->div < NDIV - 1 ? (c->div + 1) * 5 + (int)(mote_rand() % 3) : 20 + (int)(mote_rand() % 4));
}
static void career_new(void) {
    memset(&sv.cr, 0, sizeof sv.cr);
    sv.cr.active = 1; sv.cr.div = 0; sv.cr.season = 1;
    career_new_season();
    save_write();
}
static void table_add(int slot, int gf, int ga) {
    Career *c = &sv.cr;
    c->played[slot]++; c->gf[slot] = (uint8_t)(c->gf[slot] + gf); c->ga[slot] = (uint8_t)(c->ga[slot] + ga);
    if (gf > ga) { c->won[slot]++; c->pts[slot] += 3; }
}
/* a result between two AI teams, from their strengths */
static void sim_result(float sa, float sb, int *ga, int *gb) {
    *ga = (int)(frand() * 3.2f + sa * 1.6f); *gb = (int)(frand() * 3.2f + sb * 1.6f);
    if (*ga == *gb) { if (frand() < 0.5f + (sa - sb) * 0.5f) (*ga)++; else (*gb)++; }   /* overtime */
}
/* table order: points, goal difference, goals scored */
static void table_rank(int *ord) {
    Career *c = &sv.cr;
    for (int i = 0; i < TPD; i++) ord[i] = i;
    for (int i = 0; i < TPD; i++)
        for (int j = i + 1; j < TPD; j++) {
            int a = ord[i], b = ord[j];
            int ka = c->pts[a] * 1000 + (c->gf[a] - c->ga[a] + 100) * 10 + c->gf[a] / 4;
            int kb = c->pts[b] * 1000 + (c->gf[b] - c->ga[b] + 100) * 10 + c->gf[b] / 4;
            if (kb > ka) { ord[i] = b; ord[j] = a; }
        }
}
static int table_pos_of_you(void) {
    int ord[TPD]; table_rank(ord);
    for (int i = 0; i < TPD; i++) if (ord[i] == 0) return i + 1;
    return TPD;
}
/* the opponent of the next career match */
static int career_opp_id(void) {
    Career *c = &sv.cr;
    if (c->round < 5) return c->team[c->order[c->round]];
    if (c->round < 8) return c->cup_opp[c->round - 5];
    return 0;
}
static void career_start_match(void) {
    Career *c = &sv.cr;
    int opp = career_opp_id();
    mc = (MatchCfg){ MK_CAREER, DIV_PER[c->div], DIV_SKILL[c->div], 0, 180, 0, 0, 0, 0, 0, 0 };
    mc.skill_them = clampf(DIV_SKILL[c->div] + (team_str(opp) - 0.5f) * 0.9f + (c->round == 7 ? 0.25f : 0), 0, 3);
#ifdef MOTE_HOST
    if (getenv("BB_CLOCK")) mc.secs = atoi(getenv("BB_CLOCK"));
#endif
}
/* after a career match: table, the other results, rewards, next round */
static void career_result(int gf, int ga) {
    Career *c = &sv.cr;
    int win = gf > ga;
    c->last_gf = (uint8_t)gf; c->last_ga = (uint8_t)ga; c->last_win = (uint8_t)win;
    g_earned = 0;
    earn((win ? 100 : 40) + 10 * gf);
    if (c->round < 5) {
        int opp = c->order[c->round];
        table_add(0, gf, ga); table_add(opp, ga, gf);
        int rest[4], n = 0;
        for (int i = 1; i < TPD; i++) if (i != opp) rest[n++] = i;
        for (int k = 0; k < 4; k += 2) {
            int a = rest[k], b = rest[k + 1], x, y;
            sim_result(team_str(c->team[a]), team_str(c->team[b]), &x, &y);
            table_add(a, x, y); table_add(b, y, x);
        }
        c->round++;
        if (c->round == 5) {                                   /* league finished */
            c->league_pos = (uint8_t)table_pos_of_you();
            if (c->league_pos == 1) { c->titles[c->div]++; earn(400); }
            if (c->league_pos <= 2 && c->div < NDIV - 1) { c->promoted = 1; earn(200); }
        }
    } else if (c->round < 8) {
        if (win) {
            c->cup_result++;
            if (c->round == 7) { c->cups[c->div]++; earn(300); c->round = 8; }
            else c->round++;
        } else { c->cup_alive = 0; c->round = 8; }
    }
    c->last_credits = (uint16_t)g_earned;
    save_write();
}
static void career_next_season(void) {
    Career *c = &sv.cr;
    if (c->promoted && c->div < NDIV - 1) c->div++;
    c->season++;
    career_new_season();
    save_write();
}

/* ===================================================================== */
/*  Lessons                                                              */
/* ===================================================================== */
enum { CK_SPEED, CK_TURN, CK_REVERSE, CK_SLIDE, CK_TOUCH, CK_BOOSTUSE, CK_PADFILL, CK_SUPERSONIC,
       CK_JUMP, CK_DJUMP, CK_FFLIP, CK_SFLIP, CK_FLIPHIT, CK_PITCH, CK_ROLL, CK_HEIGHT, CK_AIRHIT, CK_GOAL, CK_SAVE };
enum { SU_NONE, SU_BALL_AHEAD, SU_BOOST_FULL, SU_BOOST_EMPTY, SU_HOVER, SU_SHOT1, SU_SHOT2, SU_BOUNCE, SU_SAVE };
typedef struct { const char *text; uint8_t check, setup; } Step;
#define NLESSON 5
static const char *LESSON_NAME[NLESSON] = { "DRIVING", "BOOST", "JUMPING", "AIR CONTROL", "SCORING" };
static const Step LESSON_STEPS[NLESSON][5] = {
    { { "HOLD RB TO DRIVE", CK_SPEED, SU_NONE },
      { "STEER WITH\nLEFT AND RIGHT:\nDRIVE A CIRCLE", CK_TURN, SU_NONE },
      { "HOLD LB TO BRAKE,\nKEEP HOLDING\nTO REVERSE", CK_REVERSE, SU_NONE },
      { "HOLD LB AND RB\nTOGETHER\nTO POWERSLIDE", CK_SLIDE, SU_NONE },
      { "DRIVE INTO\nTHE BALL", CK_TOUCH, SU_BALL_AHEAD } },
    { { "PRESS B TO BOOST", CK_BOOSTUSE, SU_BOOST_FULL },
      { "BOOST IS EMPTY:\nDRIVE OVER THE\nGLOWING PADS", CK_PADFILL, SU_BOOST_EMPTY },
      { "BOOST UNTIL YOU\nHIT TOP SPEED", CK_SUPERSONIC, SU_BOOST_FULL },
      { 0, 0, 0 }, { 0, 0, 0 } },
    { { "PRESS A TO JUMP", CK_JUMP, SU_NONE },
      { "JUMP, THEN PRESS\nA AGAIN TO\nDOUBLE JUMP", CK_DJUMP, SU_NONE },
      { "JUMP, THEN HOLD\nUP AND PRESS A\nTO FLIP FORWARD", CK_FFLIP, SU_NONE },
      { "JUMP, HOLD LEFT\nOR RIGHT, PRESS A\nTO FLIP SIDEWAYS", CK_SFLIP, SU_NONE },
      { "FLIP INTO THE\nBALL FOR A\nPOWER SHOT", CK_FLIPHIT, SU_BALL_AHEAD } },
    { { "JUMP, THEN HOLD\nUP OR DOWN TO\nTILT THE CAR", CK_PITCH, SU_NONE },
      { "IN THE AIR, HOLD\nLB WITH LEFT OR\nRIGHT TO ROLL", CK_ROLL, SU_NONE },
      { "JUMP, TILT BACK\nWITH DOWN, THEN\nBOOST TO FLY UP", CK_HEIGHT, SU_BOOST_FULL },
      { "FLY UP AND HIT\nTHE BALL IN\nTHE AIR", CK_AIRHIT, SU_HOVER },
      { 0, 0, 0 } },
    { { "SHOOT THE BALL\nINTO THE\nORANGE GOAL", CK_GOAL, SU_SHOT1 },
      { "NOW SCORE\nFROM AN ANGLE", CK_GOAL, SU_SHOT2 },
      { "HIT THE BALL\nAS IT BOUNCES", CK_GOAL, SU_BOUNCE },
      { "DEFEND YOUR GOAL:\nSTOP THIS SHOT", CK_SAVE, SU_SAVE },
      { 0, 0, 0 } },
};
static int   g_lesson, g_step;
static float g_lacc, g_ldone_t, g_lstep_t, g_reset_t;
static int   g_lfinished;
static int   g_last_screen_sel;

static int lesson_nsteps(int l) { int n = 0; while (n < 5 && LESSON_STEPS[l][n].text) n++; return n; }

static void place_you(float x, float z, float yaw) {
    car_place(&car[0], x, z);
    car[0].yaw = yaw; car[0].rot = basis_from_yaw(yaw);
}
/* launch the ball from p so it reaches target at the given speed */
static void launch_ball(Vec3 p, Vec3 target, float speed) {
    ball.pos = p; ball.w = v3(0, 0, 0);
    Vec3 d = v3_sub(target, p);
    float hd = v3_len(flat(d)), t = hd / speed;
    ball.vel = v3(d.x / t, (d.y + 0.5f * GRAV * t * t) / t, d.z / t);
}
static void lesson_step_setup(void) {
    const Step *st = &LESSON_STEPS[g_lesson][g_step];
    Car *k = &car[0];
    g_lacc = 0; g_lstep_t = 0; g_ball_gone = 0;
    ball_reset();
    ball.pos = v3(0, BR, 30);                          /* parked out of the way */
    g_noball = 1;
    switch (st->setup) {
    case SU_BALL_AHEAD: {
        g_noball = 0;
        Vec3 f = flat(k->rot.r[2]); if (v3_len2(f) < 0.1f) f = v3(0, 0, 1); f = v3_norm(f);
        Vec3 p = v3_add(k->pos, v3_scale(f, 9));
        p.x = clampf(p.x, -AW + 3, AW - 3); p.z = clampf(p.z, -AL + 5, AL - 5);
        ball.pos = v3(p.x, BR, p.z);
        break; }
    case SU_BOOST_FULL: k->boost = 100; break;
    case SU_BOOST_EMPTY: k->boost = 0; for (int i = 0; i < NPAD; i++) pad[i].t = 0; break;
    case SU_HOVER:
        g_noball = 0; k->boost = 100;
        place_you(0, -12, 0);
        ball.pos = v3(0, 4.8f, -3); ball.vel = v3(0, 0, 0); g_hover_ball = 1;
        break;
    case SU_SHOT1: g_noball = 0; place_you(0, 3, 0); ball.pos = v3(0, BR, 11); break;
    case SU_SHOT2: g_noball = 0; place_you(1.5f, 2, 0.4f); ball.pos = v3(7.5f, BR, 13); break;
    case SU_BOUNCE: g_noball = 0; place_you(0, 0, 0); ball.pos = v3(0, 6.0f, 10); ball.vel = v3(0, 0, -1.5f); break;
    case SU_SAVE:
        g_noball = 0; place_you(0, -AL + 1.6f, 0);
        launch_ball(v3((frand() - 0.5f) * 10, BR, -2), v3((frand() - 0.5f) * 4, 1.0f, -AL - 1), 15.0f);
        break;
    }
}
static void lesson_start(int l) {
    g_lesson = l; g_step = 0; g_ldone_t = 0; g_lfinished = 0; g_reset_t = 0;
    mc = (MatchCfg){ MK_LESSON, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    match_start();
    g_state = ST_PLAY;
    lesson_step_setup();
}
static void lesson_complete_step(void) {
    sfx(&pad_sfx, 0.8f);
    toast("NICE!", 0.9f, 1);
    g_ldone_t = 1.1f;
}
static void lesson_tick(float dt) {
    if (g_lfinished) return;
    Car *k = &car[0];
    g_lstep_t += dt;
    if (g_reset_t > 0) { g_reset_t -= dt; if (g_reset_t <= 0) lesson_step_setup(); return; }
    if (g_ldone_t > 0) {
        g_ldone_t -= dt;
        if (g_ldone_t <= 0) {
            g_step++;
            if (g_step >= lesson_nsteps(g_lesson)) {
                g_lfinished = 1; g_timer = 0; g_earned = 0;
                if (!(sv.lessons & (1 << g_lesson))) { sv.lessons |= (uint8_t)(1 << g_lesson); earn(50); }
                save_write();
                sfx(&go_sfx, 0.8f);
            } else lesson_step_setup();
        }
        return;
    }
    const Step *st = &LESSON_STEPS[g_lesson][g_step];
    float sp = v3_len(k->vel), vf = v3_dot(k->vel, k->rot.r[2]);
    int done = 0;
    switch (st->check) {
    case CK_SPEED: done = sp > 7; break;
    case CK_TURN: if (k->ground && sp > 2) g_lacc += fabsf(k->c.steer) * fabsf(vf) * dt * 0.3f; done = g_lacc > 6.3f; break;
    case CK_REVERSE: done = k->ground && vf < -2.5f; break;
    case CK_SLIDE: if (k->ground && k->c.slide && sp > 3) g_lacc += dt; done = g_lacc > 0.8f; break;
    case CK_TOUCH: done = (g_ev & EV_TOUCH) != 0; break;
    case CK_BOOSTUSE: if (k->boosting) g_lacc += dt; done = g_lacc > 1.0f; break;
    case CK_PADFILL: done = k->boost >= 24; break;
    case CK_SUPERSONIC: done = sp > SUPERSONIC; break;
    case CK_JUMP: done = (g_ev & EV_JUMP) != 0; break;
    case CK_DJUMP: done = (g_ev & EV_DJUMP) != 0; break;
    case CK_FFLIP: done = (g_ev & EV_FFLIP) != 0; break;
    case CK_SFLIP: done = (g_ev & EV_SFLIP) != 0; break;
    case CK_FLIPHIT: done = (g_ev & EV_FLIPHIT) != 0; break;
    case CK_PITCH: if (!k->ground) g_lacc += fabsf(k->angv.x) * dt; done = g_lacc > 3.0f; break;
    case CK_ROLL: if (!k->ground) g_lacc += fabsf(k->angv.z) * dt; done = g_lacc > 3.0f; break;
    case CK_HEIGHT: done = car_center(k).y > 4.0f; break;
    case CK_AIRHIT: done = (g_ev & EV_AIRHIT) != 0;
        if (!done && !g_hover_ball && ball.pos.y < BR + 0.05f) { toast("TRY AGAIN", 1.0f, 0); g_reset_t = 1.0f; }
        break;
    case CK_SAVE:
        if (g_lstep_t > 5.0f || (g_lstep_t > 0.5f && (ball.vel.z > 2.0f || v3_len(ball.vel) < 1.0f))) done = 1;
        break;
    default: break;
    }
    /* steps with a ball: start again if it ends up somewhere useless */
    if (!done && st->setup >= SU_SHOT1 && st->check == CK_GOAL && g_lstep_t > 10.0f) { toast("TRY AGAIN", 1.0f, 0); g_reset_t = 0.8f; }
    if (done) lesson_complete_step();
}

/* ===================================================================== */
/*  Challenges                                                           */
/* ===================================================================== */
enum { CH_STRIKER, CH_KEEPER, CH_AERIAL, CH_TRIAL, NCHAL };
static const char *CHAL_NAME[NCHAL] = { "STRIKER", "GOALKEEPER", "AERIALS", "TIME TRIAL" };
static const char *CHAL_DESC[NCHAL] = { "SCORE 8 SHOTS", "STOP 8 SHOTS", "HIT 8 HIGH BALLS", "10 GATES" };
static const int   CHAL_STARS[3][3] = { { 4, 6, 8 }, { 4, 6, 8 }, { 3, 5, 7 } };   /* score for 1/2/3 stars */
#define NTRY 8
#define NGATE 10
static const float GATE[NGATE][3] = {
    { 0, 1.2f, -8 }, { 9, 1.2f, -14 }, { 12.5f, 1.2f, 0 }, { 9, 2.6f, 12 }, { 0, 1.2f, 16.5f },
    { -9, 1.2f, 12 }, { -12.5f, 1.2f, 0 }, { -7, 2.6f, -8 }, { -9, 1.2f, -15.5f }, { 0, 1.2f, -2 } };
static const float TRIAL_STARS[3] = { 24.0f, 17.0f, 13.0f };    /* seconds for 1/2/3 stars */
static int   g_chal, g_try, g_chal_score, g_chal_phase, g_gate, g_chal_over, g_chal_newbest;
static float g_try_t, g_chal_res_t;
static int   g_try_ok;

static int chal_stars(int ch, int score, float t) {
    if (ch == CH_TRIAL) return t <= TRIAL_STARS[2] ? 3 : t <= TRIAL_STARS[1] ? 2 : t <= TRIAL_STARS[0] ? 1 : 0;
    int n = 0;
    for (int i = 0; i < 3; i++) if (score >= CHAL_STARS[ch][i]) n = i + 1;
    return n;
}
static void chal_try_setup(void) {
    Car *k = &car[0];
    g_try_t = 0; g_chal_phase = 0; g_ball_gone = 0; g_hover_ball = 0;
    ball_reset();
    k->boost = 100;
    switch (g_chal) {
    case CH_STRIKER: {
        static const float S[NTRY][9] = {     /* car x,z,yaw  ball x,y,z  ball vel x,y,z */
            { 0, 8, 0,      0, 0, 15,     0, 0, 0 },
            { -4, 4, 0.3f,  -2, 0, 11.5f, 0, 0, 0 },
            { 4, 2, 0.4f,   8, 0, 12,     0, 0, 0 },
            { 0, -2, 0,     0, 0, 7,      0, 0, -3 },
            { 0, 0, 0,      -9, 0, 13,    5, 0, 0 },
            { 0, 4, 0,      0, 5, 10,     0, 0, 0 },
            { -6, 0, 0.5f,  6, 0, 8,      -2, 0, 2 },
            { 0, 0, 0,      0, 7, 14,     0, -2, -3 } };
        const float *r = S[g_try % NTRY];
        place_you(r[0], r[1], r[2]);
        ball.pos = v3(r[3], r[4] > 0 ? r[4] : BR, r[5]); ball.vel = v3(r[6], r[7], r[8]);
        break; }
    case CH_KEEPER:
        place_you((frand() - 0.5f) * 2, -AL + 1.6f, 0);
        ball.pos = v3((frand() - 0.5f) * 14, 1.5f, -3 + frand() * 4);
        g_hover_ball = 1;                               /* held for a moment, then shot */
        break;
    case CH_AERIAL:
        place_you(0, -10, 0);
        ball.pos = v3((frand() - 0.5f) * 8, BR, -2 + frand() * 6);
        ball.vel = v3((frand() - 0.5f) * 2, 11.0f + frand() * 2.5f, -1.0f - frand());
        break;
    case CH_TRIAL:
        place_you(0, -15, 0);
        break;
    }
    if (g_chal == CH_TRIAL) g_noball = 1;
}
static void chal_start(int ch) {
    g_chal = ch; g_try = 0; g_chal_score = 0; g_gate = 0; g_chal_over = 0; g_chal_newbest = 0;
    mc = (MatchCfg){ MK_CHAL, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    match_start();
    g_noball = 0;
    chal_try_setup();
    g_clock = 0;
    g_state = ST_COUNT; g_timer = 0; g_count = 3;
}
static void chal_finish(void) {
    g_chal_over = 1; g_timer = 0; g_earned = 0;
    int stars = chal_stars(g_chal, g_chal_score, g_clock);
    if (g_chal == CH_TRIAL) {
        uint16_t ds = (uint16_t)(g_clock * 10 + 0.5f);
        if (!sv.best_trial_ds || ds < sv.best_trial_ds) { sv.best_trial_ds = ds; g_chal_newbest = 1; }
    }
    if (stars > sv.stars[g_chal]) { earn(40 * (stars - sv.stars[g_chal])); sv.stars[g_chal] = (uint8_t)stars; g_chal_newbest = 1; }
    save_write();
    sfx(stars ? &go_sfx : &whistle_sfx, 0.8f);
}
static void chal_try_end(int ok) {
    g_try_ok = ok; g_chal_phase = 1; g_chal_res_t = 1.2f;
    if (ok) { g_chal_score++; sfx(&pad_sfx, 0.8f); toast(g_chal == CH_KEEPER ? "SAVED!" : g_chal == CH_STRIKER ? "GOAL!" : "HIT!", 1.0f, 1); }
    else toast(g_chal == CH_KEEPER ? "CONCEDED" : "MISSED", 1.0f, 1);
}
static void chal_tick(float dt) {
    if (g_chal_over) return;
    if (g_chal == CH_TRIAL) {
        g_clock += dt;
        Vec3 c = car_center(&car[0]);
        Vec3 gp = v3(GATE[g_gate][0], GATE[g_gate][1], GATE[g_gate][2]);
        if (v3_len(v3_sub(c, gp)) < 2.4f) {
            sfx(&pad_sfx, 0.7f);
            for (int i = 0; i < 8; i++) spark(gp, v3_scale(rand_dir(), 3), 0.5f, 0.35f, 6);
            g_gate++;
            if (g_gate >= NGATE) chal_finish();
        }
        return;
    }
    if (g_chal_phase == 1) {
        g_chal_res_t -= dt;
        if (g_chal_res_t <= 0) {
            g_try++;
            if (g_try >= NTRY) chal_finish();
            else chal_try_setup();
        }
        return;
    }
    g_try_t += dt;
    switch (g_chal) {
    case CH_STRIKER:
        if (g_try_t > 9.0f) chal_try_end(0);
        break;
    case CH_KEEPER:
        if (g_hover_ball && g_try_t > 0.9f) {
            g_hover_ball = 0;
            float spd = 15.0f + frand() * 4 + g_try * 0.6f;
            launch_ball(ball.pos, v3((frand() - 0.5f) * 2 * (GW - 0.7f), 0.6f + frand() * 1.6f, -AL - 1), spd);
        }
        if (!g_hover_ball && (g_try_t > 6.0f || (g_try_t > 1.4f && (ball.vel.z > 3.0f || v3_len(ball.vel) < 1.5f)))) chal_try_end(1);
        break;
    case CH_AERIAL:
        if (g_ev & EV_AIRHIT) chal_try_end(1);
        else if ((g_try_t > 0.8f && ball.pos.y < BR + 0.1f) || g_try_t > 7.0f) chal_try_end(0);
        break;
    }
}

/* ===================================================================== */
/*  Mode hooks: setup, goals, extra world drawing                        */
/* ===================================================================== */
static void mode_setup(void) {
    g_noball = 0; g_ball_gone = 0;
    if (mc.kind == MK_FREE || mc.kind == MK_LESSON || mc.kind == MK_CHAL) {
        place_you(0, -10, 0);
        car[0].boost = 100;
    }
}

static void draw_mode_world(void) {
    if (mc.kind == MK_CHAL && g_chal == CH_TRIAL && !g_chal_over) {
        for (int i = g_gate; i < NGATE && i < g_gate + 3; i++) {
            Vec3 gp = v3(GATE[i][0], GATE[i][1], GATE[i][2]);
            int next = i == g_gate;
            mote->scene_add_ring(gp, 2.0f, next ? MOTE_RGB565(255, 210, 60) : MOTE_RGB565(120, 110, 60));
            if (next) {
                mote->scene_add_ring(gp, 1.8f + 0.15f * sinf(g_time * 8), MOTE_RGB565(255, 255, 200));
                mote->scene_add_billboard(gp, &glows_img, 6 * 16, 0, 16, 16, 1.6f, MOTE_BLEND_ADD);
            }
        }
    }
    if (mc.kind == MK_LESSON && g_hover_ball && !g_noball)
        mote->scene_add_ring(ball.pos, BR * 1.35f + 0.1f * sinf(g_time * 6), MOTE_RGB565(255, 220, 90));
}

/* ===================================================================== */
/*  Game flow                                                            */
/* ===================================================================== */
static void goal_fx(int team, int big) {
    int cell = team_glow(team);
    if (g_last_touch == 0 && !car[0].ai && team == 0) cell = fx_cell(sv.eq_blast, 0);
    g_boom_p = ball.pos; g_boom_t = 0.7f; g_boom_cell = cell;
    int n = big ? 70 : 30;
    for (int i = 0; i < n; i++) {
        Vec3 d = rand_dir();
        spark(ball.pos, v3_scale(d, 6.0f + 12.0f * frand()), 0.8f + 0.9f * frand(), 0.5f + 0.6f * frand(), (i % 3) ? cell : GL_HOT);
    }
    for (int i = 0; i < (big ? 12 : 5); i++) smoke(ball.pos, v3_scale(rand_dir(), 3.0f), 1.8f, 1.8f);
    shock(ball.pos, big ? 7.0f : 4.5f, 0.5f, TEAM_COL[team][1]);
    shock(ball.pos, 4.5f, 0.35f, MOTE_RGB565(255, 255, 255));
    if (big) { g_flash = 1.0f; g_flash_col = TEAM_COL[team][1]; g_shake = 1.0f; g_cheer = 5.0f; g_crowd_swell = 1.0f; }
    else { g_shake = 0.4f; g_crowd_swell = 0.5f; }
    sfx(&goal_sfx, big ? 1.0f : 0.7f);
    mote->rumble(big ? 0.8f : 0.5f, big ? 300 : 150);
}

static void goal_scored(int team) {
    /* practice modes: no scoreboard, the ball just comes back */
    if (mc.kind == MK_FREE || mc.kind == MK_LESSON || mc.kind == MK_CHAL) {
        goal_fx(team, 0);
        g_ball_gone = 1.4f;
        if (mc.kind == MK_LESSON) {
            const Step *st = &LESSON_STEPS[g_lesson][g_step];
            if (st->check == CK_GOAL && team == 0) lesson_complete_step();
            else { toast("TRY AGAIN", 1.0f, 0); g_reset_t = 1.2f; }
        } else if (mc.kind == MK_CHAL) {
            if (g_chal == CH_STRIKER) chal_try_end(team == 0);
            else if (g_chal == CH_KEEPER) chal_try_end(0);
        }
        ball.pos = v3(0, -40, 0); ball.vel = v3(0, 0, 0);    /* out of play until it respawns */
        return;
    }
    g_score[team]++;
#ifdef MOTE_HOST
    if (getenv("BB_DBG")) fprintf(stderr, "GOAL team %d  %d-%d  clock %.1f last %d\n", team, g_score[0], g_score[1], g_clock, g_last_touch);
#endif
    g_goal_team = team;
    g_state = ST_GOAL; g_timer = 0;
    g_goal_speed = v3_len(ball.vel) * 3.6f;
    g_goal_pos = ball.pos;
    if (g_last_touch == 0 && !car[0].ai && team == 0) g_stat[0]++;
    g_goal_scorer = g_last_touch;
    goal_fx(team, 1);
}

static void exhibition_start(void) {
    mc = (MatchCfg){ MK_EXHIB, 3, 1.2f, 1.2f, 180, 0, 0, 0, 0, 0, 0 };
    match_start();
    g_state = ST_TITLE;
}

static void end_match(void) {
    g_state = ST_OVER; g_timer = 0;
    sfx(&whistle_sfx, 0.9f);
    if (car[0].ai) return;                      /* AI-only test matches don't count */
    int win = g_score[0] > g_score[1];
    if (mc.kind == MK_CAREER) career_result(g_score[0], g_score[1]);
    else {
        g_earned = 0;
        earn((win ? 50 : 20) + 5 * g_score[0]);
        sv.played++; if (win) sv.wins++;
        save_write();
    }
}

static void play_step(float dt, int locked) {
    for (int i = 0; i < g_ncar; i++) if (car[i].ai && car[i].dead_t <= 0) ai_think(&car[i], i, dt);
    for (int i = 0; i < g_ncar; i++) car_sim(&car[i], dt, locked);
    static int rot;
    rot = (rot + 1) % g_ncar;
    for (int a = 0; a < g_ncar; a++)
        for (int b = a + 1; b < g_ncar; b++) {
            int i = (a + rot) % g_ncar, j = (b + rot) % g_ncar;
            car_car(&car[i], &car[j], i, j);
        }
    if (!locked && !g_noball && g_ball_gone <= 0) {
        float imp = ball_sim(dt);
        if (imp > 3.0f) sfx(&bump_sfx, clampf(imp / 20.0f, 0.1f, 0.5f) * near_gain(ball.pos));
        /* rotate who touches first each frame so no car is favoured by its slot */
        static int first;
        first = (first + 1) % g_ncar;
        for (int j = 0; j < g_ncar; j++) { int i = (first + j) % g_ncar; car_ball(&car[i], i); }
    }
    if (!locked) pads_sim(dt);
}

/* ===================================================================== */
/*  Front end: menus                                                     */
/* ===================================================================== */
enum { SCR_MAIN, SCR_QUICK, SCR_CAREER, SCR_CHAL, SCR_LESSONS, SCR_GARAGE, SCR_OPTIONS, SCR_CONTROLS };
static int g_screen = SCR_MAIN, g_sel, g_scroll;

/* quick-match settings */
static int q_mode = 0, q_puck = 0, q_diff = 1, q_len = 1, q_grav = 0, q_big = 0, q_fast = 0, q_inf = 0, q_gold = 0;
static const char *DIFF4_NAME[4] = { "EASY", "MEDIUM", "HARD", "ELITE" };
static const char *OFFON[2] = { "OFF", "ON" };
#define NQROW 10

static void quick_start(void) {
    mc = (MatchCfg){ MK_QUICK, q_mode + 1, (float)q_diff, (float)q_diff, LEN_SEC[q_len], q_puck, q_grav, q_big, q_fast, q_inf, q_gold };
#ifdef MOTE_HOST
    if (getenv("BB_CLOCK")) mc.secs = atoi(getenv("BB_CLOCK"));
#endif
    match_start();
}

static void go_screen(int s) { g_screen = s; g_sel = 0; g_scroll = 0; }
static void back_to_menu(int screen) {
    exhibition_start();
    g_screen = screen; g_sel = g_last_screen_sel; g_scroll = 0;
    g_garage = 0;
}

static int nav(const MoteInput *in, int n) {
    if (mote_just_pressed(in, MOTE_BTN_UP))   { g_sel = (g_sel + n - 1) % n; sfx(&beep_sfx, 0.2f); }
    if (mote_just_pressed(in, MOTE_BTN_DOWN)) { g_sel = (g_sel + 1) % n; sfx(&beep_sfx, 0.2f); }
    return mote_just_pressed(in, MOTE_BTN_RIGHT) - mote_just_pressed(in, MOTE_BTN_LEFT);
}
static int cyc(int v, int d, int n) { return (v + n + d) % n; }

/* garage rows: body, stripe, trail, blast — LEFT/RIGHT browse, A buys or fits */
static int gar_count(int row) { return row == 0 ? NBODY : row == 1 ? NSTRIPE : NTRAIL; }
static int gar_owned(int row, int i) {
    uint8_t m = row == 0 ? sv.own_body : row == 1 ? sv.own_stripe : row == 2 ? sv.own_trail : sv.own_blast;
    return (m >> i) & 1;
}
static int gar_cost(int row, int i) {
    return row == 0 ? BODY_COST[i] : row == 1 ? STRIPE_COST : row == 2 ? TRAIL_COST : BLAST_COST;
}
static void gar_equip(int row, int i) {
    if (row == 0) sv.eq_body = (uint8_t)i; else if (row == 1) sv.eq_stripe = (uint8_t)i;
    else if (row == 2) sv.eq_trail = (uint8_t)i; else sv.eq_blast = (uint8_t)i;
}
static const char *gar_name(int row, int i) { return row == 0 ? BODY_NAME[i] : row == 1 ? STRIPE_NAME[i] : FX_NAME[i]; }

static void front_update(const MoteInput *in, float dt) {
    int a = mote_just_pressed(in, MOTE_BTN_A), b = mote_just_pressed(in, MOTE_BTN_B);
    switch (g_screen) {
    case SCR_MAIN: {
        nav(in, 7);
        if (a) {
            g_last_screen_sel = 0;
            switch (g_sel) {
            case 0: if (!sv.cr.active) career_new(); go_screen(SCR_CAREER); break;
            case 1: go_screen(SCR_QUICK); break;
            case 2: go_screen(SCR_CHAL); break;
            case 3: go_screen(SCR_LESSONS); break;
            case 4: mc = (MatchCfg){ MK_FREE, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; match_start(); g_state = ST_PLAY;
                    toast("FREE PLAY", 1.5f, 1); camera_update(dt, 1); break;
            case 5: go_screen(SCR_GARAGE); g_garage = 1;
                    g_gar_pick[0] = sv.eq_body; g_gar_pick[1] = sv.eq_stripe; g_gar_pick[2] = sv.eq_trail; g_gar_pick[3] = sv.eq_blast; break;
            case 6: go_screen(SCR_OPTIONS); break;
            }
        }
        break; }
    case SCR_QUICK: {
        int d = nav(in, NQROW);
        if (d) {
            switch (g_sel) {
            case 0: q_mode = cyc(q_mode, d, 3); break;   case 1: q_puck = !q_puck; break;
            case 2: q_diff = cyc(q_diff, d, 4); break;   case 3: q_len = cyc(q_len, d, 3); break;
            case 4: q_grav = !q_grav; break;             case 5: q_big = !q_big; break;
            case 6: q_fast = !q_fast; break;             case 7: q_inf = !q_inf; break;
            case 8: q_gold = !q_gold; break;
            }
            sfx(&beep_sfx, 0.3f);
        }
        if (g_sel < g_scroll) g_scroll = g_sel;
        if (g_sel > g_scroll + 6) g_scroll = g_sel - 6;
        if (a && g_sel == 9) { g_last_screen_sel = 0; quick_start(); camera_update(dt, 1); }
        if (b) go_screen(SCR_MAIN);
        break; }
    case SCR_CAREER:
        if (a) {
            if (sv.cr.round >= 8) { career_next_season(); sfx(&go_sfx, 0.6f); }
            else { career_start_match(); match_start(); camera_update(dt, 1); }
        }
        if (b) go_screen(SCR_MAIN);
        break;
    case SCR_CHAL:
        nav(in, NCHAL);
        if (a) { g_last_screen_sel = g_sel; chal_start(g_sel); camera_update(dt, 1); }
        if (b) go_screen(SCR_MAIN);
        break;
    case SCR_LESSONS:
        nav(in, NLESSON);
        if (a) { g_last_screen_sel = g_sel; lesson_start(g_sel); camera_update(dt, 1); }
        if (b) go_screen(SCR_MAIN);
        break;
    case SCR_GARAGE: {
        int d = nav(in, 4);
        if (d) {
            int r = g_sel;
            g_gar_pick[r] = cyc(g_gar_pick[r], d, gar_count(r));
            if (gar_owned(r, g_gar_pick[r])) { gar_equip(r, g_gar_pick[r]); save_write(); }
            sfx(&beep_sfx, 0.3f);
        }
        if (a) {
            int r = g_sel, i = g_gar_pick[r];
            if (!gar_owned(r, i)) {
                int cost = gar_cost(r, i);
                if ((int)sv.credits >= cost) {
                    sv.credits -= (uint32_t)cost;
                    uint8_t *m = r == 0 ? &sv.own_body : r == 1 ? &sv.own_stripe : r == 2 ? &sv.own_trail : &sv.own_blast;
                    *m |= (uint8_t)(1 << i);
                    gar_equip(r, i); save_write();
                    sfx(&pad_sfx, 0.9f); toast("UNLOCKED!", 1.0f, 1);
                } else { sfx(&bump_sfx, 0.5f); toast("NOT ENOUGH CREDITS", 1.2f, 0); }
            }
        }
        if (b) {
            /* leaving: put back anything still on show that isn't yours */
            g_garage = 0; go_screen(SCR_MAIN);
        }
        g_show.yaw += dt * 0.7f;
        g_show.rot = basis_from_yaw(g_show.yaw);
        g_show.wheel_spin += dt * 2;
        g_show.boosting = g_sel == 2 && ((int)(g_time * 1.2f) & 1);
        break; }
    case SCR_OPTIONS: {
        int d = nav(in, 4);
        if (d && g_sel == 0) { g_ballcam = !g_ballcam; sv.ballcam = (uint8_t)g_ballcam; save_write(); }
        if (d && g_sel == 1) { g_showfps = !g_showfps; sv.showfps = (uint8_t)g_showfps; save_write(); }
        if (a && g_sel == 2) go_screen(SCR_CONTROLS);
        if (a && g_sel == 3) {
            static const char *const yn[2] = { "NO, KEEP IT", "YES, START OVER" };
            if (mote->menu("NEW CAREER?", yn, 2) == 1) { career_new(); toast("NEW CAREER", 1.2f, 1); }
        }
        if (b) go_screen(SCR_MAIN);
        break; }
    case SCR_CONTROLS:
        if (a || b) { go_screen(SCR_OPTIONS); g_sel = 2; }
        break;
    }
}

/* MENU during play: a pause menu that fits the mode */
static void pause_menu(void) {
    const char *items[5]; int act[5], n = 0;
    enum { P_RESUME, P_RESTART, P_CAMERA, P_QUIT, P_RESETBALL, P_SKIP };
    items[n] = "RESUME"; act[n++] = P_RESUME;
    if (mc.kind == MK_FREE) { items[n] = "RESET BALL"; act[n++] = P_RESETBALL; }
    if (mc.kind == MK_LESSON) { items[n] = "SKIP THIS STEP"; act[n++] = P_SKIP; }
    if (mc.kind == MK_QUICK || mc.kind == MK_CHAL || mc.kind == MK_LESSON) { items[n] = "RESTART"; act[n++] = P_RESTART; }
    items[n] = g_ballcam ? "CAMERA: BALL" : "CAMERA: CAR"; act[n++] = P_CAMERA;
    items[n] = "QUIT TO MENU"; act[n++] = P_QUIT;
    int r = mote->menu("PAUSED", items, n);
    if (r < 0) return;
    switch (act[r]) {
    case P_RESETBALL: ball_reset(); ball.pos = v3(0, 4, 0); g_ball_gone = 0; break;
    case P_SKIP: lesson_complete_step(); break;
    case P_RESTART:
        if (mc.kind == MK_QUICK) match_start();
        else if (mc.kind == MK_CHAL) chal_start(g_chal);
        else lesson_start(g_lesson);
        break;
    case P_CAMERA: g_ballcam = !g_ballcam; sv.ballcam = (uint8_t)g_ballcam; save_write(); break;
    case P_QUIT:
        back_to_menu(mc.kind == MK_CAREER ? SCR_CAREER : mc.kind == MK_CHAL ? SCR_CHAL :
                     mc.kind == MK_LESSON ? SCR_LESSONS : mc.kind == MK_QUICK ? SCR_QUICK : SCR_MAIN);
        break;
    }
}

static void g_init(void) {
    g_sun = v3_norm(v3(0.3f, 0.85f, -0.4f));
    mote->scene_set_sun(g_sun);
    mote->set_background_cb(bg_sky);
    mote->scene_set_near(0.15f);
    mote->audio_set_stream(engine_fill);
    if (mote->abi_version >= 47 && mote->ui_font) {
        g_fmed = mote->ui_font(MOTE_FONT_MED);
        g_fbig = mote->ui_font(MOTE_FONT_LARGE);
    }
    /* ball texture -> one palette index per byte */
    const MoteImage *bi = &ball_img;
    int n = bi->w * bi->h;
    if (bi->format == 1) for (int i = 0; i < n; i++) s_ball_idx[i] = (bi->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15;
    else if (bi->format == 2) memcpy(s_ball_idx, bi->indices, n);
    s_ball_tex = (MoteSphereTex){ .shade_mode = MOTE_SHADE_GLOSS, .tint = MOTE_RGB565(70, 76, 92),
                                  .tex_w = bi->w, .tex_h = bi->h };
    if (bi->format == 0) s_ball_tex.texels = bi->pixels;
    else { s_ball_tex.indices = s_ball_idx; s_ball_tex.palette = bi->palette; }
    mote_rand_seed(0xB00571u);
#ifdef MOTE_HOST
    if (getenv("BB_SEED")) mote_rand_seed((uint32_t)atoi(getenv("BB_SEED")) * 2654435761u + 12345u);
#endif
    stadium_build();
    save_load();
#ifdef MOTE_HOST
    if (getenv("BB_CREDITS")) sv.credits = (uint32_t)atoi(getenv("BB_CREDITS"));
#endif
    memset(&g_show, 0, sizeof g_show);
    g_show.team = 0; g_show.rot = basis_from_yaw(0); g_show.pos = v3(0, 0, 0);
    exhibition_start();
    g_screen = SCR_MAIN;
#ifdef MOTE_HOST
    /* jump straight into a lesson step ("2,3") or a challenge ("1") for tests */
    if (getenv("BB_LESSON")) {
        int l = 0, st = 0; sscanf(getenv("BB_LESSON"), "%d,%d", &l, &st);
        lesson_start(l); g_step = st; lesson_step_setup();
    }
    if (getenv("BB_CHAL")) chal_start(atoi(getenv("BB_CHAL")));
    if (getenv("BB_CSIM")) {                       /* career logic check: random results */
        career_new();
        int wr = atoi(getenv("BB_CSIM"));          /* win percentage */
        for (int m = 0; m < 60; m++) {
            Career *c = &sv.cr;
            if (c->round >= 8) {
                fprintf(stderr, "SEASON %d div %d: pos %d promoted %d cup %d titles %d%d%d%d cups %d%d%d%d credits %u\n",
                        c->season, c->div, c->league_pos, c->promoted, c->cup_result,
                        c->titles[0], c->titles[1], c->titles[2], c->titles[3], c->cups[0], c->cups[1], c->cups[2], c->cups[3], (unsigned)sv.credits);
                career_next_season(); continue;
            }
            int opp = career_opp_id();
            int win = (int)(frand() * 100) < wr;
            int gf = 1 + (int)(frand() * 3), ga = (int)(frand() * 3);
            if (!win) { int t = gf; gf = ga; ga = t; if (gf == ga) ga++; } else if (gf <= ga) gf = ga + 1;
            fprintf(stderr, "  r%d vs %-10s %d-%d\n", c->round, tname(opp), gf, ga);
            career_result(gf, ga);
        }
        exit(0);
    }
    if (getenv("BB_QUICK")) {                      /* "mode,level[,puck]" */
        int m = 0, d = 1, pk = 0; sscanf(getenv("BB_QUICK"), "%d,%d,%d", &m, &d, &pk);
        q_mode = m; q_diff = d; q_puck = pk; quick_start();
        if (getenv("BB_AI0")) car[0].ai = 1;
    }
    if (getenv("BB_FREE")) { mc = (MatchCfg){ MK_FREE, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; match_start(); g_state = ST_PLAY; }
#endif
}

static void g_update(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    const MoteInput *in = mote->input();
    g_time += dt;
    if (g_toast_t > 0) g_toast_t -= dt;
    if (g_cheer > 0) g_cheer -= dt;
    g_crowd_swell *= expf(-0.45f * dt);
    parts_sim(dt);
    fx_emit(dt);
    float sdt = mc.fast ? dt * 1.3f : dt;          /* FAST variation speeds the whole game up */

    if (g_state != ST_TITLE && g_state != ST_CONTROLS && g_state != ST_OVER && !car[0].ai &&
        mote_just_pressed(in, MOTE_BTN_MENU)) pause_menu();

    /* practice modes: an exploded ball comes back after a moment */
    if (g_ball_gone > 0) {
        g_ball_gone -= dt;
        if (g_ball_gone <= 0) {
            g_ball_gone = 0;
            if (mc.kind == MK_FREE) { ball_reset(); ball.pos = v3(0, 4, 0); }
        }
    }

    switch (g_state) {
    case ST_TITLE:
    case ST_CONTROLS: {
        if (!g_garage) {
            play_step(dt, 0);                      /* AI exhibition in the background */
            if (fabsf(ball.pos.z) > AL + BR) { ball_reset(); kickoff_reset(); }
        }
        front_update(in, dt);
        if (g_state != ST_TITLE) break;            /* a session just started */
        if (g_garage) {
            /* showroom: the car sits in the top half, above the menu */
            cam_pos = v3(0, 1.3f, -2.9f);
            cam_tgt = v3(0, -0.5f, 0);
            if (g_sel == 3 && fmodf(g_time, 1.6f) < dt) {      /* goal blast preview */
                int cell = fx_cell(g_gar_pick[3], 0);
                Vec3 p = v3(0, 1.6f, 1.5f);
                for (int i = 0; i < 26; i++) spark(p, v3_scale(rand_dir(), 4.0f + 4.0f * frand()), 0.7f, 0.4f, (i % 3) ? cell : GL_HOT);
                g_boom_p = p; g_boom_t = 0.5f; g_boom_cell = cell;
            }
        } else {
            float a = g_time * 0.12f;
            cam_pos = v3(sinf(a) * 12.5f, 6.0f, cosf(a) * 18.0f);
            cam_tgt = v3(sinf(a + 2.6f) * 4.0f, 1.0f, cosf(a + 2.6f) * 6.0f);
        }
        g_eng_a = 0;
        break;
    }
    case ST_COUNT:
        if (!car[0].ai) player_ctrl(&car[0], in);
        play_step(sdt, 1);
        g_timer += dt;
        if (g_timer >= 1.0f) {
            g_timer -= 1.0f; g_count--;
            if (g_count > 0) sfx(&beep_sfx, 0.8f);
            else { sfx(&go_sfx, 0.9f); g_state = ST_PLAY; toast("GO!", 0.8f, 1); }
        }
        if (mc.kind == MK_CAREER && g_count == 3 && g_timer < 0.05f) {
            static char vs[24]; snprintf(vs, sizeof vs, "VS %s", tname(career_opp_id()));
            toast(vs, 2.5f, 1);
        }
        camera_update(dt, 0);
        break;
    case ST_PLAY:
        if (!car[0].ai) player_ctrl(&car[0], in);
#ifdef MOTE_HOST
        if (getenv("BB_TRIALBOT") && mc.kind == MK_CHAL && g_chal == CH_TRIAL && g_gate < NGATE) {
            Vec3 gp = v3(GATE[g_gate][0], 0, GATE[g_gate][2]);
            ai_drive_to(&car[0], gp, 1.0f, 1, dt);
            car[0].c.boost = car[0].c.boost || atoi(getenv("BB_TRIALBOT")) > 1;
            car[0].c.jump_press = GATE[g_gate][1] > 2 && v3_len(flat(v3_sub(gp, car[0].pos))) < 5 && car[0].ground;
            if (g_chal_over) {}
        }
        if (getenv("BB_TRIALBOT") && g_chal_over) { fprintf(stderr, "TRIAL %.1f\n", g_clock); exit(0); }
#endif
        play_step(sdt, 0);
        if (mc.kind == MK_LESSON) {
            lesson_tick(dt);
            if (g_lfinished) { g_timer += dt; if (g_timer > 2.5f || (g_timer > 0.6f && mote_just_pressed(in, MOTE_BTN_A))) back_to_menu(SCR_LESSONS); }
        } else if (mc.kind == MK_CHAL) {
            chal_tick(sdt);
            if (g_chal_over) {
                g_timer += dt;
                if (g_timer > 0.8f && mote_just_pressed(in, MOTE_BTN_A)) chal_start(g_chal);
                else if (g_timer > 0.8f && mote_just_pressed(in, MOTE_BTN_B)) back_to_menu(SCR_CHAL);
            }
        } else if (mc.kind == MK_QUICK || mc.kind == MK_CAREER) {
            if (!g_overtime) {
                g_clock -= sdt;
                if (g_clock <= 0) {
                    g_clock = 0;
                    if (g_score[0] != g_score[1]) end_match();
                    else { g_overtime = 1; toast("OVERTIME", 2.0f, 1); sfx(&whistle_sfx, 0.6f); }
                }
            } else g_clock += sdt;
        }
        g_ev = 0;
        if (!g_noball && g_ball_gone <= 0 && fabsf(ball.pos.z) > AL + BR * 0.9f && g_state == ST_PLAY)
            goal_scored(ball.pos.z > 0 ? 0 : 1);
        camera_update(dt, 0);
        break;
    case ST_GOAL:
        g_timer += dt;
        for (int i = 0; i < g_ncar; i++) { car[i].c.throttle *= 0.9f; car[i].c.boost = 0; car[i].c.jump_press = 0; }
        for (int i = 0; i < g_ncar; i++) car_sim(&car[i], sdt, 0);
        if (g_timer > 3.2f) {
            if (g_overtime || g_clock <= 0 || mc.golden) end_match();
            else { kickoff_reset(); g_state = ST_COUNT; g_timer = 0; g_count = 3; sfx(&beep_sfx, 0.8f); camera_update(dt, 1); }
        }
        camera_update(dt, 0);
        break;
    case ST_OVER:
        g_timer += dt;
        for (int i = 0; i < g_ncar; i++) { car[i].c.throttle = 0; car[i].c.boost = 0; car[i].c.jump_press = 0; car_sim(&car[i], dt, 1); }
        if (g_timer > 1.0f) {
            if (mc.kind == MK_CAREER) {
                if (mote_just_pressed(in, MOTE_BTN_A) || mote_just_pressed(in, MOTE_BTN_B)) back_to_menu(SCR_CAREER);
            } else if (mote_just_pressed(in, MOTE_BTN_A)) match_start();
            else if (mote_just_pressed(in, MOTE_BTN_B)) back_to_menu(SCR_QUICK);
        }
        camera_update(dt, 0);
        break;
    }

#ifdef MOTE_HOST
    if (g_state == ST_OVER && getenv("BB_AI0") && g_timer > 2.5f) {
        fprintf(stderr, "FINAL %d-%d touches %d/%d shots %d/%d saves %d/%d\n", g_score[0], g_score[1],
                dbg_touch[0], dbg_touch[1], dbg_shot[0], dbg_shot[1], dbg_save[0], dbg_save[1]); exit(0);
    }
#endif
    /* engine drone follows the player's speed */
    if (g_state == ST_PLAY || g_state == ST_COUNT) {
        float sp = v3_len(car[0].vel);
        g_eng_f = 55.0f + sp * 6.0f + (car[0].boosting ? 25.0f : 0);
        g_eng_a = car[0].dead_t > 0 ? 0 : 0.10f + clampf(sp / MAX_BOOST, 0, 1) * 0.10f;
    } else g_eng_a *= 0.9f;
    int crowd = mc.kind == MK_QUICK || mc.kind == MK_CAREER;
    g_crowd_a = (crowd ? 0.06f : 0.03f) + 0.35f * g_crowd_swell;

    draw_world();
#ifdef MOTE_HOST
    static int dbg = -1; static int fr;
    if (dbg < 0) dbg = getenv("BB_DBG") != 0;
    static int trc = -1; if (trc < 0) trc = getenv("BB_TRACE") != 0;
    if (trc && g_state == ST_PLAY) {
        fprintf(stderr, "T %.1f %.2f %.2f %.2f", g_clock, ball.pos.x, ball.pos.y, ball.pos.z);
        for (int i = 0; i < g_ncar; i++) fprintf(stderr, " %.2f %.2f %.2f %.2f %d", car[i].pos.x, car[i].pos.z, car[i].yaw, car[i].pos.y, car[i].dead_t > 0);
        fprintf(stderr, "\n");
    }
    if (dbg && (++fr % 10) == 0)
        fprintf(stderr, "f%d st%d scr%d car0 p(%.2f %.2f %.2f) v(%.2f %.2f %.2f) g%d boost %.0f | ball (%.2f %.2f %.2f) | lesson %d step %d chal %d try %d score %d gate %d\n",
            fr, g_state, g_screen, car[0].pos.x, car[0].pos.y, car[0].pos.z, car[0].vel.x, car[0].vel.y, car[0].vel.z, car[0].ground,
            car[0].boost, ball.pos.x, ball.pos.y, ball.pos.z, g_lesson, g_step, g_chal, g_try, g_chal_score, g_gate);
#endif
}

/* ===================================================================== */
/*  HUD                                                                  */
/* ===================================================================== */
static void fmt_clock(char *b, float t, int ot) {
    int s = (int)(ot ? t : ceilf(t));
    int m = s / 60; s %= 60;
    int i = 0;
    if (ot) b[i++] = '+';
    b[i++] = (char)('0' + m % 10); b[i++] = ':'; b[i++] = (char)('0' + s / 10); b[i++] = (char)('0' + s % 10); b[i] = 0;
}

static uint16_t mix565(uint16_t a, uint16_t b, int t256) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (((br - ar) * t256) >> 8)) << 11) | ((ag + (((bg - ag) * t256) >> 8)) << 5) | (ab + (((bb - ab) * t256) >> 8)));
}
/* darken a screen rectangle (translucent panel) */
static void shade_rect(uint16_t *fb, int x, int y, int w, int h, int keep256) {
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j > 127) continue;
        uint16_t *row = fb + j * 128;
        for (int i = x; i < x + w; i++) {
            if (i < 0 || i > 127) continue;
            uint16_t c = row[i];
            int r = ((c >> 11) & 31) * keep256 >> 8, g = ((c >> 5) & 63) * keep256 >> 8, b = (c & 31) * keep256 >> 8;
            row[i] = (uint16_t)((r << 11) | (g << 5) | b);
        }
    }
}

static void boost_gauge(uint16_t *fb, float boost, int on) {
    (void)on;
    int cx = 112, cy = 112, r = 13;
    mote->draw_circle(fb, cx, cy, r + 1, MOTE_RGB565(10, 14, 30), 1, 0, 128);
    int n = (int)(boost * 0.28f + 0.5f);         /* 28 ticks round 270 degrees */
    for (int i = 0; i < 28; i++) {
        float a = 2.356f + i * (4.712f / 27);
        uint16_t c = i < n ? (boost > 99 ? MOTE_RGB565(255, 230, 90) : MOTE_RGB565(255, 150, 40)) : MOTE_RGB565(50, 56, 80);
        mote->draw_line(fb, cx + (int)(cosf(a) * (r - 4)), cy + (int)(sinf(a) * (r - 4)),
                        cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r), c, 0, 128);
    }
    mote_ftextfc(mote, fb, g_fmed, cx, cy - 5, MOTE_RGB565(240, 244, 250), "%d", (int)boost);
}

static void scoreboard(uint16_t *fb) {
    char tb[8];
    const int x0 = 33;
    shade_rect(fb, x0 + 18, 0, 26, 14, 60);
    mote->draw_rect(fb, x0, 0, 18, 14, TEAM_HUD[0], 1, 0, 128);
    mote->draw_rect(fb, x0 + 44, 0, 18, 14, TEAM_HUD[1], 1, 0, 128);
    mote->draw_line(fb, x0, 13, x0 + 17, 13, TEAM_COL[0][1], 0, 128);
    mote->draw_line(fb, x0 + 44, 13, x0 + 61, 13, TEAM_COL[1][1], 0, 128);
    mote_ftextfc(mote, fb, g_fmed, x0 + 9, 1, 0xFFFF, "%d", g_score[0]);
    mote_ftextfc(mote, fb, g_fmed, x0 + 53, 1, 0xFFFF, "%d", g_score[1]);
    fmt_clock(tb, g_clock, g_overtime);
    uint16_t tc = g_overtime ? MOTE_RGB565(255, 200, 80) : (g_clock < 30 && ((int)(g_time * 2) & 1) && g_state == ST_PLAY)
                ? MOTE_RGB565(255, 120, 90) : MOTE_RGB565(240, 244, 250);
    mote_ftextc(mote, fb, g_fmed, x0 + 31, 1, tc, tb);
}

/* arrow at the screen edge pointing to the ball when it is off screen */
static void ball_pointer(uint16_t *fb) {
    Mat3 b = mote_camera_look(cam_pos, cam_tgt);
    Vec3 d = m3_mul_v3_t(&b, v3_sub(ball.pos, cam_pos));
    if (d.z > 0.5f && fabsf(d.x / d.z) < 0.68f && fabsf(d.y / d.z) < 0.68f) return;
    float a = atan2f(-d.y, d.x);
    int cx = 64 + (int)(cosf(a) * 50), cy = 64 + (int)(sinf(a) * 50);
    for (int i = 0; i < 6; i++) {
        float w = (6 - i) * 0.9f;
        int px = cx - (int)(cosf(a) * i * 1.5f), py = cy - (int)(sinf(a) * i * 1.5f);
        mote->draw_line(fb, px - (int)(sinf(a) * w), py + (int)(cosf(a) * w),
                        px + (int)(sinf(a) * w), py - (int)(cosf(a) * w), i < 2 ? 0xFFFF : MOTE_RGB565(255, 190, 70), 0, 128);
    }
}

static const char *car_name(int i) { return i == 0 && !car[0].ai ? "YOU" : BOT_NAME[car[i].name]; }

static void banner(uint16_t *fb, int y, int h, uint16_t col, float t) {
    /* a team-colour band that sweeps in from the left */
    int w = (int)(128 * clampf(t * 5.0f, 0, 1));
    if (w <= 0) return;
    mote->draw_rect(fb, 0, y, w, h, col, 1, 0, 128);
    mote->draw_line(fb, 0, y, w - 1, y, mix565(col, 0xFFFF, 140), 0, 128);
    mote->draw_line(fb, 0, y + h - 1, w - 1, y + h - 1, mix565(col, 0, 120), 0, 128);
}

static void screen_flash(uint16_t *fb) {
    if (g_flash <= 0) return;
    int k = (int)(clampf(g_flash, 0, 1) * 150);
    for (int i = 0; i < 128 * 128; i++) fb[i] = mix565(fb[i], g_flash_col, k);
}

/* a small 5-point star (filled or outline) */
static void star_icon(uint16_t *fb, int cx, int cy, int r, uint16_t col, int filled) {
    int px[10], py[10];
    for (int i = 0; i < 10; i++) {
        float a = -1.5708f + i * 0.6283f, rr = (i & 1) ? r * 0.45f : (float)r;
        px[i] = cx + (int)lrintf(cosf(a) * rr); py[i] = cy + (int)lrintf(sinf(a) * rr);
    }
    if (filled)
        for (int i = 0; i < 10; i++) {          /* fan from the centre */
            int j = (i + 1) % 10;
            for (int t = 0; t <= 6; t++) {
                int x = px[i] + (px[j] - px[i]) * t / 6, y = py[i] + (py[j] - py[i]) * t / 6;
                mote->draw_line(fb, cx, cy, x, y, col, 0, 128);
            }
        }
    for (int i = 0; i < 10; i++) mote->draw_line(fb, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], col, 0, 128);
}
static void stars_row(uint16_t *fb, int cx, int cy, int n, int r) {
    for (int i = 0; i < 3; i++)
        star_icon(fb, cx + (i - 1) * (r * 2 + 3), cy, r, i < n ? MOTE_RGB565(255, 205, 50) : MOTE_RGB565(90, 96, 120), i < n);
}
static void tick_icon(uint16_t *fb, int x, int y, uint16_t col) {
    mote->draw_line(fb, x, y + 4, x + 3, y + 7, col, 0, 128);
    mote->draw_line(fb, x + 3, y + 7, x + 9, y, col, 0, 128);
    mote->draw_line(fb, x, y + 5, x + 3, y + 8, col, 0, 128);
    mote->draw_line(fb, x + 3, y + 8, x + 9, y + 1, col, 0, 128);
}

/* one menu list: label on the left, optional value centred at vx */
static void menu_rows(uint16_t *fb, int y0, int step, int n, int scroll, int vis,
                      const char *const *labels, const char *const *vals, int vx) {
    const uint16_t white = MOTE_RGB565(240, 244, 250), amber = MOTE_RGB565(250, 210, 70), dim = MOTE_RGB565(150, 165, 200);
    shade_rect(fb, 4, y0 - 2, 120, step * (n < vis ? n : vis) + 2, 70);
    for (int r = scroll; r < n && r < scroll + vis; r++) {
        int y = y0 + (r - scroll) * step;
        int sel = r == g_sel;
        if (sel) mote->draw_rect(fb, 4, y - 1, 120, step, MOTE_RGB565(40, 70, 150), 1, 0, 128);
        if (vals && vals[r]) {
            mote_ftext(mote, fb, g_fmed, labels[r], 8, y, sel ? white : dim);
            mote_ftextc(mote, fb, g_fmed, vx, y, sel ? amber : white, vals[r]);
            if (sel) { mote->text(fb, "<", vx - 36, y + 2, amber); mote->text(fb, ">", vx + 32, y + 2, amber); }
        } else mote_ftextc(mote, fb, g_fmed, 64, y, sel ? amber : white, labels[r]);
    }
    if (scroll > 0) mote->draw_line(fb, 62, y0 - 4, 66, y0 - 4, dim, 0, 128);
    if (scroll + vis < n) mote->draw_line(fb, 62, y0 + vis * step, 66, y0 + vis * step, dim, 0, 128);
}

static void screen_title(uint16_t *fb, const char *t) {
    shade_rect(fb, 0, 0, 128, 19, 60);
    mote_ftextc(mote, fb, g_fbig, 64, 2, MOTE_RGB565(255, 150, 50), t);
}

static void draw_front(uint16_t *fb) {
    const uint16_t white = MOTE_RGB565(240, 244, 250), amber = MOTE_RGB565(250, 210, 70), dim = MOTE_RGB565(150, 165, 200);
    switch (g_screen) {
    case SCR_MAIN: {
        mote->blit(fb, &logo_img, 2, 4, 0, 0, logo_img.w, logo_img.h, 0, 0, 128);
        static const char *const L[7] = { "CAREER", "QUICK MATCH", "CHALLENGES", "LESSONS", "FREE PLAY", "GARAGE", "OPTIONS" };
        menu_rows(fb, 37, 11, 7, 0, 7, L, 0, 64);
        mote_ftextfc(mote, fb, g_fmed, 64, 116, amber, "%u CREDITS", (unsigned)sv.credits);
        break; }
    case SCR_QUICK: {
        screen_title(fb, "QUICK MATCH");
        static const char *const L[NQROW] = { "MODE", "BALL", "LEVEL", "TIME", "GRAVITY", "BALL SIZE", "SPEED", "BOOST", "FIRST GOAL", "PLAY" };
        const char *v[NQROW] = { MODE_NAME[q_mode], q_puck ? "ICE PUCK" : "BALL", DIFF4_NAME[q_diff], LEN_NAME[q_len],
                                 q_grav ? "LOW" : "NORMAL", q_big ? "GIANT" : "NORMAL", q_fast ? "FAST" : "NORMAL",
                                 q_inf ? "UNLIMITED" : "NORMAL", q_gold ? "WINS" : "OFF", 0 };
        menu_rows(fb, 24, 12, NQROW, g_scroll, 7, L, v, 92);
        mote_ftextc(mote, fb, g_fmed, 64, 114, dim, g_sel == 9 ? "A TO START" : "B BACK");
        break; }
    case SCR_CAREER: {
        Career *c = &sv.cr;
        shade_rect(fb, 0, 0, 128, 128, 60);
        mote_ftextc(mote, fb, g_fmed, 64, 1, amber, DIV_NAME[c->div]);
        if (c->round >= 8) {
            mote_ftextfc(mote, fb, g_fmed, 64, 14, dim, "SEASON %d OVER", c->season);
            int y = 32;
            const char *ord[6] = { "1ST", "2ND", "3RD", "4TH", "5TH", "6TH" };
            mote_ftextfc(mote, fb, g_fmed, 64, y, white, "LEAGUE: %s", ord[(c->league_pos + 5) % 6]); y += 13;
            if (c->league_pos == 1) { mote_ftextc(mote, fb, g_fmed, 64, y, MOTE_RGB565(255, 205, 50), "CHAMPIONS!"); y += 13; }
            if (c->promoted) { mote_ftextc(mote, fb, g_fmed, 64, y, MOTE_RGB565(120, 230, 130), "PROMOTED!"); y += 13; }
            static const char *cupr[4] = { "OUT IN QUARTER", "OUT IN SEMI", "LOST THE FINAL", "CUP WINNERS!" };
            mote_ftextc(mote, fb, g_fmed, 64, y, c->cup_result == 3 ? MOTE_RGB565(255, 205, 50) : white, cupr[c->cup_result & 3]); y += 13;
            int tro = 0; for (int i = 0; i < NDIV; i++) tro += c->titles[i] + c->cups[i];
            mote_ftextfc(mote, fb, g_fmed, 64, y + 4, dim, "TROPHIES %d", tro);
            mote_ftextc(mote, fb, g_fmed, 64, 114, amber, "A NEXT SEASON");
            break;
        }
        if (c->round < 5) mote_ftextfc(mote, fb, g_fmed, 64, 13, dim, "SEASON %d  ROUND %d/5", c->season, c->round + 1);
        else mote_ftextfc(mote, fb, g_fmed, 64, 13, dim, "SEASON %d  %s", c->season, CUP_NAME[c->div]);
        int ord[TPD]; table_rank(ord);
        mote_ftextc(mote, fb, g_fmed, 96, 25, dim, "P");
        mote_ftextc(mote, fb, g_fmed, 116, 25, dim, "PTS");
        for (int i = 0; i < TPD; i++) {
            int t = ord[i], y = 36 + i * 10;
            int you = t == 0;
            if (you) mote->draw_rect(fb, 2, y - 1, 124, 11, MOTE_RGB565(40, 70, 150), 1, 0, 128);
            uint16_t col = you ? amber : (i < 2 && c->div < NDIV - 1 ? MOTE_RGB565(150, 230, 160) : white);
            mote_ftextf(mote, fb, g_fmed, 4, y, col, "%d %s", i + 1, tname(c->team[t]));
            mote_ftextfc(mote, fb, g_fmed, 96, y, col, "%d", c->played[t]);
            mote_ftextfc(mote, fb, g_fmed, 116, y, col, "%d", c->pts[t]);
        }
        if (c->round >= 5 && c->round < 8) {
            mote_ftextc(mote, fb, g_fmed, 64, 96, MOTE_RGB565(255, 205, 50), CUP_ROUND[c->round - 5]);
        } else if (c->played[0]) {
            mote_ftextfc(mote, fb, g_fmed, 64, 96, c->last_win ? MOTE_RGB565(120, 230, 130) : MOTE_RGB565(245, 120, 100),
                         "%s %d-%d  +%d", c->last_win ? "WON" : "LOST", c->last_gf, c->last_ga, c->last_credits);
        } else mote_ftextc(mote, fb, g_fmed, 64, 96, dim, "TOP 2 GO UP");
        mote_ftextfc(mote, fb, g_fmed, 64, 108, white, "A PLAY %s", tname(career_opp_id()));
        break; }
    case SCR_CHAL: {
        screen_title(fb, "CHALLENGES");
        for (int i = 0; i < NCHAL; i++) {
            int y = 24 + i * 24, sel = i == g_sel;
            shade_rect(fb, 4, y - 2, 120, 23, 70);
            if (sel) mote->draw_rect(fb, 4, y - 2, 120, 23, MOTE_RGB565(40, 70, 150), 1, 0, 128);
            mote_ftext(mote, fb, g_fmed, CHAL_NAME[i], 8, y, sel ? amber : white);
            if (i == CH_TRIAL && sv.best_trial_ds)
                mote_ftextf(mote, fb, g_fmed, 8, y + 11, dim, "BEST %d.%d SEC", sv.best_trial_ds / 10, sv.best_trial_ds % 10);
            else mote_ftext(mote, fb, g_fmed, CHAL_DESC[i], 8, y + 11, dim);
            stars_row(fb, 106, y + 9, sv.stars[i], 5);
        }
        mote_ftextc(mote, fb, g_fmed, 64, 117, dim, "A START  B BACK");
        break; }
    case SCR_LESSONS: {
        screen_title(fb, "LESSONS");
        for (int i = 0; i < NLESSON; i++) {
            int y = 25 + i * 16, sel = i == g_sel;
            shade_rect(fb, 4, y - 2, 120, 15, 70);
            if (sel) mote->draw_rect(fb, 4, y - 2, 120, 15, MOTE_RGB565(40, 70, 150), 1, 0, 128);
            mote_ftextf(mote, fb, g_fmed, 8, y, sel ? amber : white, "%d %s", i + 1, LESSON_NAME[i]);
            if (sv.lessons & (1 << i)) tick_icon(fb, 110, y + 1, MOTE_RGB565(120, 230, 130));
        }
        mote_ftextc(mote, fb, g_fmed, 64, 108, dim, "A START  B BACK");
        break; }
    case SCR_GARAGE: {
        shade_rect(fb, 0, 0, 128, 15, 60);
        mote_ftext(mote, fb, g_fmed, "GARAGE", 4, 1, MOTE_RGB565(255, 150, 50));
        mote_ftextf(mote, fb, g_fmed, 124 - 6 * 7, 1, amber, "%u", (unsigned)sv.credits);
        static const char *const L[4] = { "BODY", "STRIPE", "TRAIL", "GOAL" };
        const char *v[4];
        for (int r = 0; r < 4; r++) v[r] = gar_name(r, g_gar_pick[r]);
        menu_rows(fb, 74, 11, 4, 0, 4, L, v, 88);
        int r = g_sel, i = g_gar_pick[r];
        if (!gar_owned(r, i)) {
            int ok = (int)sv.credits >= gar_cost(r, i);
            mote_ftextfc(mote, fb, g_fmed, 64, 118, ok ? amber : MOTE_RGB565(245, 120, 100), "A BUY %d", gar_cost(r, i));
        } else mote_ftextc(mote, fb, g_fmed, 64, 118, MOTE_RGB565(120, 230, 130), "FITTED");
        if (r == 1 && !gar_owned(r, i)) {}       /* the preview already shows it */
        break; }
    case SCR_OPTIONS: {
        screen_title(fb, "OPTIONS");
        static const char *const L[4] = { "CAMERA", "FRAME RATE", "CONTROLS", "NEW CAREER" };
        const char *v[4] = { g_ballcam ? "BALL" : "CAR", g_showfps ? "SHOW" : "HIDE", 0, 0 };
        menu_rows(fb, 26, 13, 4, 0, 4, L, v, 96);
        break; }
    case SCR_CONTROLS: {
        shade_rect(fb, 2, 4, 124, 120, 50);
        mote_ftextc(mote, fb, g_fbig, 64, 7, MOTE_RGB565(255, 150, 50), "CONTROLS");
        static const char *rows[9][2] = {
            { "RB", "DRIVE" }, { "LB", "BRAKE" }, { "LB+RB", "SLIDE" }, { "A", "JUMP" },
            { "A AGAIN", "FLIP" }, { "B", "BOOST" }, { "AIR", "D-PAD TILTS" }, { "AIR LB", "ROLL" }, { "MENU", "PAUSE" } };
        for (int i = 0; i < 9; i++) {
            mote_ftext(mote, fb, g_fmed, rows[i][0], 8, 25 + i * 11, amber);
            mote_ftext(mote, fb, g_fmed, rows[i][1], 56, 25 + i * 11, white);
        }
        break; }
    }
}

/* lesson instructions panel + challenge status bar */
static void draw_mode_hud(uint16_t *fb) {
    const uint16_t white = MOTE_RGB565(240, 244, 250), amber = MOTE_RGB565(250, 210, 70), dim = MOTE_RGB565(150, 165, 200);
    if (mc.kind == MK_LESSON) {
        if (g_lfinished) {
            banner(fb, 40, 34, MOTE_RGB565(30, 140, 70), g_timer);
            if (g_timer > 0.15f) {
                mote_ftextc(mote, fb, g_fbig, 64, 42, 0xFFFF, "LESSON DONE");
                if (g_earned) mote_ftextfc(mote, fb, g_fmed, 64, 59, amber, "+%d CREDITS", g_earned);
            }
            return;
        }
        const char *t = LESSON_STEPS[g_lesson][g_step].text;
        int lines = 1; for (const char *p = t; *p; p++) if (*p == '\n') lines++;
        int h = 13 + lines * 11;
        shade_rect(fb, 0, 0, 128, h, 55);
        mote_ftextf(mote, fb, g_fmed, 3, 1, dim, "%s %d/%d", LESSON_NAME[g_lesson], g_step + 1, lesson_nsteps(g_lesson));
        mote->text_font(fb, g_fmed, t, 3, 12, g_ldone_t > 0 ? MOTE_RGB565(120, 230, 130) : white);
        return;
    }
    if (mc.kind == MK_CHAL) {
        shade_rect(fb, 0, 0, 128, 14, 55);
        if (g_chal == CH_TRIAL) {
            mote_ftextf(mote, fb, g_fmed, 3, 1, white, "GATE %d/%d", g_gate < NGATE ? g_gate + 1 : NGATE, NGATE);
            mote_ftextf(mote, fb, g_fmed, 84, 1, amber, "%d.%d", (int)g_clock, (int)(g_clock * 10) % 10);
        } else {
            mote_ftextf(mote, fb, g_fmed, 3, 1, white, "%s %d/%d", g_chal == CH_KEEPER ? "SHOT" : g_chal == CH_AERIAL ? "BALL" : "SHOT",
                        g_try < NTRY ? g_try + 1 : NTRY, NTRY);
            mote_ftextf(mote, fb, g_fmed, 92, 1, amber, "%d", g_chal_score);
            star_icon(fb, 84, 6, 4, MOTE_RGB565(255, 205, 50), 1);
        }
        if (g_chal_over) {
            int st = chal_stars(g_chal, g_chal_score, g_clock);
            shade_rect(fb, 0, 22, 128, 84, 50);
            banner(fb, 26, 20, st ? MOTE_RGB565(30, 140, 70) : MOTE_RGB565(150, 40, 40), g_timer);
            if (g_timer > 0.15f) mote_ftextc(mote, fb, g_fbig, 64, 28, 0xFFFF, CHAL_NAME[g_chal]);
            if (g_chal == CH_TRIAL) {
                if (g_gate >= NGATE) mote_ftextfc(mote, fb, g_fbig, 64, 50, white, "%d.%d SEC", (int)g_clock, (int)(g_clock * 10) % 10);
            } else mote_ftextfc(mote, fb, g_fbig, 64, 50, white, "%d / %d", g_chal_score, NTRY);
            stars_row(fb, 64, 75, st, 7);
            if (g_chal_newbest) mote_ftextfc(mote, fb, g_fmed, 64, 86, amber, g_earned ? "NEW BEST  +%d" : "NEW BEST", g_earned);
            mote_ftextc(mote, fb, g_fmed, 64, 99, dim, "A RETRY  B BACK");
        }
        return;
    }
    if (mc.kind == MK_FREE && g_time < 0) (void)white;
}

static void g_overlay(uint16_t *fb) {
    const uint16_t white = MOTE_RGB565(240, 244, 250), amber = MOTE_RGB565(250, 210, 70);
    const uint16_t dim = MOTE_RGB565(150, 165, 200);

    if (g_state == ST_TITLE || g_state == ST_CONTROLS) {
        draw_front(fb);
        if (g_toast_t > 0 && g_toast) {
            shade_rect(fb, 10, 56, 108, 16, 40);
            mote_ftextc(mote, fb, g_fmed, 64, 58, amber, g_toast);
        }
        return;
    }

    screen_flash(fb);
    int match = mc.kind == MK_QUICK || mc.kind == MK_CAREER;
    if (match) scoreboard(fb);
    else draw_mode_hud(fb);
    if (g_showfps && mote->perf) {
        uint32_t pf[6]; mote->perf(pf);
        char b[24]; snprintf(b, sizeof b, "%u FPS", (unsigned)pf[0]);
        mote->text(fb, b, 2, 18, MOTE_RGB565(120, 255, 120));
    }
    if (car[0].dead_t <= 0 && g_state != ST_OVER && !(mc.kind == MK_CHAL && g_chal_over) && !(mc.kind == MK_LESSON && g_lfinished))
        boost_gauge(fb, car[0].boost, car[0].boosting);
    if (g_state == ST_PLAY && car[0].dead_t <= 0 && !g_noball && g_ball_gone <= 0) ball_pointer(fb);

    if (g_state == ST_COUNT) {
        char b[4] = { (char)('0' + g_count), 0 };
        float k = 1.0f - g_timer;                                  /* pops on each beat */
        int r = 12 + (int)(k * k * 6);
        mote->draw_circle(fb, 64, 58, r + 1, MOTE_RGB565(255, 190, 70), 1, 0, 128);
        mote->draw_circle(fb, 64, 58, r - 1, MOTE_RGB565(14, 18, 34), 1, 0, 128);
        mote_ftextc(mote, fb, g_fbig, 64, 51, amber, b);
    }
    if (g_state == ST_GOAL) {
        banner(fb, 18, 30, TEAM_HUD[g_goal_team], g_timer);
        if (g_timer > 0.12f) {
            mote_ftextc(mote, fb, g_fbig, 64, 19, 0xFFFF, "GOAL!");
            if (g_goal_scorer >= 0)
                mote_ftextfc(mote, fb, g_fmed, 64, 35, MOTE_RGB565(255, 245, 220), "%s  %d KM/H",
                             car_name(g_goal_scorer), (int)(g_goal_speed + 0.5f));
        }
    }
    if (car[0].dead_t > 0 && g_state == ST_PLAY) {
        banner(fb, 86, 26, MOTE_RGB565(120, 24, 24), 2.5f - car[0].dead_t);
        mote_ftextc(mote, fb, g_fmed, 64, 88, 0xFFFF, "DESTROYED");
        mote_ftextfc(mote, fb, g_fmed, 64, 99, MOTE_RGB565(255, 200, 190), "BACK IN %d", (int)car[0].dead_t + 1);
    }
    if (g_state == ST_OVER) {
        int win = g_score[0] > g_score[1];
        shade_rect(fb, 0, 16, 128, 112, 70);
        banner(fb, 22, 22, win ? MOTE_RGB565(30, 140, 70) : MOTE_RGB565(150, 40, 40), g_timer);
        if (g_timer > 0.15f) mote_ftextc(mote, fb, g_fbig, 64, 25, 0xFFFF, win ? "YOU WIN" : "YOU LOSE");
        mote_ftextfc(mote, fb, g_fbig, 44, 50, TEAM_COL[0][1], "%d", g_score[0]);
        mote_ftextc(mote, fb, g_fbig, 64, 50, white, "-");
        mote_ftextfc(mote, fb, g_fbig, 84, 50, TEAM_COL[1][1], "%d", g_score[1]);
        static const char *sl[4] = { "GOALS", "SHOTS", "SAVES", "DEMOS" };
        for (int i = 0; i < 4; i++) {
            int x = 8 + i * 30;
            mote_ftextfc(mote, fb, g_fmed, x + 13, 70, white, "%d", g_stat[i]);
            mote->text(fb, sl[i], x + 13 - (int)strlen(sl[i]) * 3, 83, dim);
        }
        if (g_earned) mote_ftextfc(mote, fb, g_fmed, 64, 95, amber, "+%d CREDITS", g_earned);
        mote_ftextc(mote, fb, g_fmed, 64, 108, dim, mc.kind == MK_CAREER ? "A CONTINUE" : "A AGAIN   B MENU");
    }
    if (g_toast_t > 0 && g_toast) {
        int big = g_toast_big;
        int ty = (mc.kind == MK_LESSON || mc.kind == MK_CHAL) ? 52 : 20;   /* clear of the lesson text */
        int w = (int)strlen(g_toast) * (big ? 9 : 7) + 12; if (w > 124) w = 124;
        shade_rect(fb, 64 - w / 2, ty - 1, w, big ? 18 : 14, 60);
        mote_ftextc(mote, fb, big ? g_fbig : g_fmed, 64, ty, amber, g_toast);
    }
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = {
        .max_tris        = 3700,   /* 6 cars x 412 + pitch ~330 + stadium structure + goal frames */
        .max_tex_tris    = 560,    /* stands/boards/glass/nets ~480 */
        .depth           = 1,
        .max_tex_spheres = 2,
        .max_spheres     = 8,      /* big boost pad orbs */
        .max_shadows     = 10,
        .max_billboards  = 260,    /* particles 150 + floodlights + jets + lights + markers */
        .max_rings       = 16,     /* shock rings (2 per effect) */
        .max_points      = 16,
        .max_lines       = 96,     /* glass frame + LED strips + goal lines */
    },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
