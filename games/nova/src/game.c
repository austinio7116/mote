/*
 * Nova — a small-planet 3D platformer for the Thumby Color.
 *
 * Nova, a fox with a comet-tail scarf, and Pom, the owl chick who rides on her
 * head, cross the Garden Adrift: little planets, each with its own gravity. Find
 * the toadstool hidden on each planet and bounce on it three times, higher every
 * time; the third bounce flings you across the sky to the next planet.
 *
 * Controls: D-pad walks (relative to the camera), A jumps, A again in the air and
 * Pom flaps for one more lift. LB/RB turn the camera.
 *
 * The planets are traced exactly, pixel by pixel, after the 3D scene, and
 * composited against the scene's depth buffer: the surface is a true sphere from
 * any angle, so whatever stands on it stands exactly on it, anything round the
 * back is hidden and things beyond the horizon show only above it. Ground
 * shadows are part of that surface shading. Everything else (Nova and Pom, trees,
 * toadstools) is sphere impostors and small meshes, shaded by the same rules
 * (soft ramp, lilac shadows, a pale rim of light); flowers and clouds are
 * billboards.
 *
 * Host hooks: NOVA_PLANET=<n> start there; NOVA_DBG=1 prints the player's state.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
#include <string.h>
#ifdef MOTE_HOST
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#endif
#include "nova_head.h"
#include "nova_body.h"
#include "pom.h"
#include "planet_b.h"
#include "planet_b2.h"
#include "planet_b3.h"
#include "planet_c.h"
#include "frost_a.h"
#include "ember_a.h"
#include "ember_b.h"
#include "ember_c.h"
#include "ember_flowers.h"
#include "smoke.h"
#include "flame.h"
#include "flicker.h"
#include "fireball.h"
#include "embers.h"
#include "glow.h"
#include "magmaw_skull.h"
#include "magmaw_jaw.h"
#include "cinder_shell.h"
#include "cinder_head.h"
#include "spitter_skin.h"
#include "spitter_head.h"
#include "coal.h"
#include "crust.h"
#include "volcano_a.h"
#include "volcano_b.h"
#include "volcano_c.h"
#include "obsidian_a.h"
#include "obsidian_b.h"
#include "obsidian_c.h"
#include "basalt_a.h"
#include "magmarock_a.h"
#include "magmarock_b.h"
#include "basalt_b.h"
#include "basalt_c.h"
#include "snow_monster.h"
#include "snowmon_arm.h"
#include "snowmon_legs.h"
#include "snowmon_jaw.h"
#include "snowmon_mouth.h"
#include "snowmon_maw.h"
#include "snowmon_lip.h"
#include "snowmon_jawlow.h"
#include "ice_spike.h"
#include "fang.h"
#include "frost_flowers.h"
#include "frost_b.h"
#include "frost_c.h"
#include "crystal_a.h"
#include "crystal_b.h"
#include "crystal_c.h"
#include "canopy_a.h"
#include "canopy_b.h"
#include "flowers.h"
#include "cloud.h"
#include "sparkle.h"
#include "coin.h"
#include "life.h"
#include "star.h"
#include "logo_a.h"
#include "sfx_acorn.h"
#include "sfx_alert.h"
#include "sfx_arrive.h"
#include "sfx_bop.h"
#include "sfx_bounce1.h"
#include "sfx_bounce2.h"
#include "sfx_bounce3.h"
#include "sfx_clear.h"
#include "sfx_coin.h"
#include "sfx_coins_out.h"
#include "sfx_confirm.h"
#include "sfx_fail.h"
#include "sfx_flap.h"
#include "sfx_heart.h"
#include "sfx_launch.h"
#include "sfx_snap.h"
#include "sfx_splash.h"
#include "sfx_hurt.sfx.h"
#include "sfx_jump.sfx.h"
#include "sfx_land.sfx.h"
#include "sfx_menu.sfx.h"
#include "sfx_popup.sfx.h"
#include "sfx_sprinkler.sfx.h"
/* the sounds: a baked sample, or a synth recipe streamed live */
#define SND(n)  mote->audio_play(&sfx_##n##_snd, 1.0f)
#define SFX(n)  mote->audio_play_sfx(&sfx_##n##_sfx, 1.0f)
#include "ear.h"
#include "scarf.h"
#include "trunk.h"
#include "toadstool.h"
#include "jaw_a.h"
#include "jaw_b.h"
#include "jaw_c.h"
#include "trap_leaf.h"
#include "bee_body.h"
#include "bee_head.h"
#include "lady_shell.h"
#include "lady_head.h"
#include "snap_head.h"
#include "snail_shell.h"
#include "snail_body.h"
#include "mole.h"
#include "burr.h"
#include "thistle.h"
#include "thorn.h"
#include "wing.h"
#include "fstem.h"
#include "trunk2.h"
#include "leaf_soft.h"
#include "blossom_soft.h"
#include "pine_soft.h"

MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

#define NEAR 0.1f
static float s_t;
static float s_fov = 60.0f;      /* the camera's field of view (the tracer must match) */
static int s_cur_pl;            /* the planet Nova's on, this frame */
static uint32_t s_us_bg;             /* host: microseconds a frame in the planet tracer */
#ifdef MOTE_HOST
static uint32_t now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000000u + t.tv_nsec / 1000); }
#endif
static Vec3 s_sun, s_cam;
static Mat3 s_camb;
static int behind_cam(Vec3 p) { return v3_dot(v3_sub(p, s_cam), s_camb.r[2]) < -0.5f; }   /* not worth drawing */

/* ================================================================ looks */
/* a fast atan2 (|error| < 0.005 rad): the texture lookups do one or two per pixel */
static inline float fatan2(float y, float x) {
    float ax = fabsf(x), ay = fabsf(y);
    float mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax;
    float a = mn / (mx + 1e-12f), q = a * a;
    float r = ((-0.0464964749f * q + 0.15931422f) * q - 0.327622764f) * q * a + a;
    if (ay > ax) r = 1.57079637f - r;
    if (x < 0) r = 3.14159274f - r;
    return y < 0 ? -r : r;
}
static uint16_t img_albedo(Vec3 n, const MoteImage *im) {
    float u = fatan2(n.z, n.x) * 0.1591549f + 0.5f;
    float ny = n.y < -1 ? -1 : n.y > 1 ? 1 : n.y;
    float v = fatan2(ny, sqrtf(fmaxf(0, 1 - ny * ny))) * 0.3183099f + 0.5f;
    int tu = (int)(u * im->w), tv = (int)(v * im->h);
    if (tu < 0) tu = 0; else if (tu >= im->w) tu = im->w - 1;
    if (tv < 0) tv = 0; else if (tv >= im->h) tv = im->h - 1;
    int i = tv * im->w + tu;
    int c = im->format == 1 ? (im->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15 : im->indices[i];
    return im->palette[c];
}
static inline float fatan2(float y, float x);
/* a table sine (512 steps a turn): the pixel shaders (water, ice, lava) call it many times a pixel */
/* The Thumby Color runs the game on a 4 KB stack per core with no guard: a big function folded
 * into its caller keeps its frame alive under everything the caller goes on to call. The large
 * update and draw functions are kept out of line so their frames come and go one at a time. */
#define NOINL __attribute__((noinline))
static int s_npal[16];                 /* how many palette colours each planet's texture really has (the baker writes no more) */
static float s_sintab[512];
static float s_vtab[257];              /* asin as a texture row fraction, by y from -1 to 1 */
static void fast_tables(void) {
    for (int i = 0; i < 512; i++) s_sintab[i] = sinf(i * 6.2831853f / 512.0f);
    for (int i = 0; i <= 256; i++) s_vtab[i] = asinf(i / 128.0f - 1.0f) * 0.3183099f + 0.5f;
}
static inline float fsin(float x) { return s_sintab[(int)(x * 81.487331f) & 511]; }
static int img_index(Vec3 n, const MoteImage *im) {
    float u = fatan2(n.z, n.x) * 0.1591549f + 0.5f;
    float ny = n.y < -1 ? -1 : n.y > 1 ? 1 : n.y;
    float v = s_vtab[(int)((ny + 1.0f) * 128.0f)];
    int tu = (int)(u * im->w), tv = (int)(v * im->h);
    if (tu < 0) tu = 0; else if (tu >= im->w) tu = im->w - 1;
    if (tv < 0) tv = 0; else if (tv >= im->h) tv = im->h - 1;
    int i = tv * im->w + tu;
    return im->format == 1 ? (im->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15 : im->indices[i];
}
/* soft shading for everything: a gentle ramp, shadows leaning lilac, a pale rim
 * of light round the edge, a pin-prick highlight */
typedef struct { const MoteImage *img; uint16_t col; uint8_t matte, emit, hotpaint; } Look;
/* shadows lean to TINT, edges catch RIM: lilac and pale in the Garden and Frost Drift; in Ember
 * Isles the world is lit by its lava, deep red shadows and edges glowing orange */
static uint16_t TINT = MOTE_RGB565(150, 130, 210), RIM = MOTE_RGB565(255, 236, 240);
static inline uint16_t mix565(uint16_t a, uint16_t b, float t) {
    if (t <= 0) return a;
    if (t >= 1) return b;
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (int)((br - ar) * t)) << 11) | ((ag + (int)((bg - ag) * t)) << 5) | (ab + (int)((bb - ab) * t)));
}
static inline uint16_t scale565(uint16_t c, float k) {
    int r = (int)((c >> 11) * k), g = (int)(((c >> 5) & 63) * k), b = (int)((c & 31) * k);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static uint16_t shade(uint16_t c, float diff, float spec, float nz) {
    float k = 0.6f + 0.4f * diff;
    c = scale565(c, k);
    c = mix565(c, TINT, (1.0f - k) * 0.65f);
    if (nz < 0.32f) c = mix565(c, RIM, (0.32f - nz) * 1.1f);
    if (spec > 0.985f) c = mix565(c, 0xFFFF, 0.45f);
    return c;
}
static uint16_t look_shade(Vec3 nl, Vec3 nw, float diff, float spec, float nz, void *ud) {
    (void)nw;
    const Look *L = (const Look *)ud;
    if (L->emit) return mix565(L->col, MOTE_RGB565(255, 240, 160), fmaxf(0, nz - 0.5f));    /* glowing: hottest facing you */
    uint16_t c = L->img ? img_albedo(nl, L->img) : L->col;
    if (L->hotpaint && (c >> 11) >= 30 && (c & 31) <= 16 && ((c >> 5) & 63) >= 28) return c;    /* painted glowing cracks shine on their own */
    return shade(c, diff, L->matte ? 0.0f : spec, nz);
}

enum { T_HEAD, T_BODY, T_POM, T_CANOPY, T_BLOSSOM, T_BEEB, T_BEEH, T_LSHELL, T_LHEAD, T_SNAP, T_SSHELL, T_SBODY, T_MOLE, T_BURR, T_THISTLE,
       T_LEAF, T_BLOSS, T_PINE, T_CINDER, T_CINDERHEAD, T_SPITSKIN, T_SPITHEAD, T_COAL, T_CRUSTTEX,
       T_FUR, T_CREAM, T_SOCK, T_WHITE, T_GREY, T_BLACK, T_PINK, T_GREEN, T_BROWN, T_DIRT, T_SNAILSKIN, T_WATER, T_APPLE, T_PETAL, T_GOLD, T_THROAT, T_ICE, T_ICEDEEP, T_ICEGLOW, T_MOUTH, T_THROATDK, T_NAVY, T_LILAC, T_ORANGE, T_MAGMA, T_CRUST, T_COUNT };
static MoteSphereTex s_tex[T_COUNT];
static Look s_look[T_COUNT];
static void textures(void) {
    const MoteImage *img[T_COUNT] = { &nova_head_img, &nova_body_img, &pom_img, &canopy_a_img, &canopy_b_img, &bee_body_img, &bee_head_img,
                                      &lady_shell_img, &lady_head_img, &snap_head_img, &snail_shell_img, &snail_body_img, &mole_img, &burr_img, &thistle_img,
                                      &leaf_soft_img, &blossom_soft_img, &pine_soft_img,
                                      &cinder_shell_img, &cinder_head_img, &spitter_skin_img, &spitter_head_img, &coal_img, &crust_img };
    const uint16_t flat[T_COUNT] = { [T_FUR] = MOTE_RGB565(244, 128, 52), [T_CREAM] = MOTE_RGB565(252, 236, 214), [T_SOCK] = MOTE_RGB565(70, 44, 44),
                                     [T_WHITE] = MOTE_RGB565(250, 250, 248), [T_GREY] = MOTE_RGB565(222, 220, 226), [T_BLACK] = MOTE_RGB565(48, 38, 48),
                                     [T_PINK] = MOTE_RGB565(255, 150, 176), [T_GREEN] = MOTE_RGB565(120, 200, 130), [T_BROWN] = MOTE_RGB565(160, 108, 70),
                                     [T_DIRT] = MOTE_RGB565(150, 120, 100), [T_SNAILSKIN] = MOTE_RGB565(190, 230, 160), [T_WATER] = MOTE_RGB565(170, 220, 255),
                                     [T_APPLE] = MOTE_RGB565(240, 70, 80), [T_PETAL] = MOTE_RGB565(255, 196, 220),
                                     [T_GOLD] = MOTE_RGB565(252, 206, 84), [T_THROAT] = MOTE_RGB565(150, 36, 70),
                                     [T_ICE] = MOTE_RGB565(200, 236, 250), [T_ICEDEEP] = MOTE_RGB565(30, 80, 120), [T_ICEGLOW] = MOTE_RGB565(150, 255, 236),
                                     [T_MOUTH] = MOTE_RGB565(54, 40, 92), [T_THROATDK] = MOTE_RGB565(22, 12, 44),
                                     [T_NAVY] = MOTE_RGB565(54, 64, 120), [T_LILAC] = MOTE_RGB565(186, 170, 244), [T_ORANGE] = MOTE_RGB565(255, 160, 70),
                                     [T_MAGMA] = MOTE_RGB565(255, 110, 30), [T_CRUST] = MOTE_RGB565(70, 50, 56) };
    for (int i = 0; i < T_COUNT; i++) {
        s_look[i] = (Look){ .img = i < T_FUR ? img[i] : 0, .col = flat[i],
                            .matte = i == T_LEAF || i == T_BLOSS || i == T_PINE || i == T_CANOPY || i == T_BLOSSOM, .emit = i == T_MAGMA,
                            .hotpaint = i == T_CINDER || i == T_CINDERHEAD || i == T_COAL || i == T_CRUSTTEX };
        s_tex[i] = (MoteSphereTex){ .shade_mode = MOTE_SHADE_CUSTOM, .shade = look_shade, .ud = &s_look[i] };
    }
}

/* the sky: lilac above to peach below */
static uint16_t s_sky[128];
/* Frost Drift (galaxy 2) look candidates: A mint and lilac, B crisp winter, C aurora night */
typedef struct {
    const MoteImage *tex; uint8_t sky[3][3];
    uint16_t ice_deep, ice_light, shore, snow_out; const MoteModel *crystal; int aurora;
} FrostLook;
static const FrostLook FROST[3] = {
    { &frost_a_img, { { 176, 200, 240 }, { 214, 236, 246 }, { 250, 226, 240 } }, MOTE_RGB565(130, 210, 224), MOTE_RGB565(214, 246, 248), MOTE_RGB565(250, 255, 255), MOTE_RGB565(232, 248, 244), &crystal_a, 0 },
    { &frost_b_img, { { 90, 160, 240 }, { 170, 214, 250 }, { 236, 246, 255 } }, MOTE_RGB565(96, 164, 236), MOTE_RGB565(200, 232, 255), MOTE_RGB565(255, 255, 255), MOTE_RGB565(246, 250, 255), &crystal_b, 0 },
    { &frost_c_img, { { 24, 22, 70 }, { 70, 54, 130 }, { 150, 110, 180 } }, MOTE_RGB565(40, 170, 180), MOTE_RGB565(150, 250, 236), MOTE_RGB565(220, 228, 255), MOTE_RGB565(196, 204, 240), &crystal_c, 1 },
};
/* Ember Isles (galaxy 3) look candidates: A sunset ember, B obsidian inferno, C magma twilight */
typedef struct {
    const MoteImage *tex; uint8_t sky[3][3];
    uint16_t lava[3], crust; const MoteModel *volcano, *spire, *basalt;
} EmberLook;
static const EmberLook EMBER[3] = {
    { &ember_a_img, { { 120, 90, 170 }, { 250, 150, 140 }, { 255, 214, 150 } },
      { MOTE_RGB565(200, 50, 30), MOTE_RGB565(255, 130, 40), MOTE_RGB565(255, 232, 130) }, MOTE_RGB565(150, 84, 80), &volcano_a, &obsidian_a, &basalt_a },
    { &ember_b_img, { { 16, 6, 14 }, { 110, 20, 24 }, { 255, 120, 40 } },
      { MOTE_RGB565(170, 20, 10), MOTE_RGB565(255, 110, 20), MOTE_RGB565(255, 240, 150) }, MOTE_RGB565(30, 24, 30), &volcano_b, &obsidian_b, &basalt_b },
    { &ember_c_img, { { 40, 24, 80 }, { 120, 50, 120 }, { 250, 120, 110 } },
      { MOTE_RGB565(180, 30, 90), MOTE_RGB565(255, 100, 80), MOTE_RGB565(255, 220, 130) }, MOTE_RGB565(50, 52, 76), &volcano_c, &obsidian_c, &basalt_c },
};
static int s_ember = 1;            /* Ember Isles' look: B, obsidian inferno (NOVA_EMBER to compare) */
static uint16_t lava_col(Vec3 nw, float t) {
    /* crisp, not smeared: the flow falls into four hard steps (deep red, orange, gold, white-hot)
     * with thin bright lines of current running through it */
    const EmberLook *L = &EMBER[s_ember];
    float f = fsin(nw.x * 31 + t * 0.9f + 2 * fsin(nw.z * 23 - t * 0.6f)) + fsin(nw.y * 27 - t * 0.7f + 2 * fsin(nw.x * 17 + t * 0.5f));
    float line = fsin(nw.x * 60 - nw.z * 45 + t * 1.6f + 3 * fsin(nw.y * 21 + t * 0.4f));
    if (line > 0.93f) return L->lava[2];
    int step = (int)((f + 2.0f) * 1.1f);                     /* 0..4 */
    static uint16_t pal[3][5];
    static int built = -1;
    if (built != s_ember) {
        for (int k = 0; k < 3; k++) {
            const EmberLook *E = &EMBER[k];
            pal[k][0] = E->lava[0]; pal[k][1] = mix565(E->lava[0], E->lava[1], 0.6f); pal[k][2] = E->lava[1];
            pal[k][3] = mix565(E->lava[1], E->lava[2], 0.55f); pal[k][4] = E->lava[2];
        }
        built = s_ember;
    }
    return pal[s_ember][step < 0 ? 0 : step > 4 ? 4 : step];
}
static int s_frost = 2;            /* Frost Drift's look: C, aurora night (NOVA_FROST to compare) */
static int s_skygal = -1;          /* the sky built for: 0 the Garden, 1 Frost Drift */
static NOINL void sky_build(void) {
    static const uint8_t KG[3][3] = { { 150, 170, 240 }, { 220, 206, 250 }, { 255, 222, 220 } };
    const uint8_t (*K)[3] = s_skygal == 1 ? FROST[s_frost].sky : s_skygal == 2 ? EMBER[s_ember].sky : KG;
    for (int y = 0; y < 128; y++) {
        float t = y / 127.0f, a = t < 0.55f ? t / 0.55f : (t - 0.55f) / 0.45f;
        const uint8_t *c0 = t < 0.55f ? K[0] : K[1], *c1 = t < 0.55f ? K[1] : K[2];
        s_sky[y] = MOTE_RGB565((int)(c0[0] + (c1[0] - c0[0]) * a), (int)(c0[1] + (c1[1] - c0[1]) * a), (int)(c0[2] + (c1[2] - c0[2]) * a));
    }
}
static void trace_band(uint16_t *fb, int by0, int by1);
/* the aurora's tables: per column the curtain's line and strength (each frame), per row offset its
 * falloff and colour (once); and a fixed scatter of stars */
#define AUR_UP 24
#define AUR_SPAN 42
#define NSTAR 70
static int16_t s_aur_yc[128]; static uint8_t s_aur_a[128];
static uint8_t s_aur_w[AUR_SPAN]; static uint16_t s_aur_c[AUR_SPAN];
static uint8_t s_star[NSTAR][2];
static inline uint16_t blend565(uint16_t a, uint16_t b, int al) {      /* al 0..256 */
    int r = ((a >> 11) * (256 - al) + (b >> 11) * al) >> 8, g = (((a >> 5) & 63) * (256 - al) + ((b >> 5) & 63) * al) >> 8,
        bl = ((a & 31) * (256 - al) + (b & 31) * al) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}
static void aurora_tables(void) {
    for (int d = 0; d < AUR_SPAN; d++) {
        float u = (d - AUR_UP) / 11.0f;
        float w = u > 0 ? expf(-u * u * 3) : expf(-u * u * 0.5f);
        s_aur_w[d] = (uint8_t)(w * 140);
        s_aur_c[d] = mix565(MOTE_RGB565(110, 255, 180), MOTE_RGB565(255, 140, 230), u < 0 ? fminf(1, -u / 2.0f) : 0);
    }
    for (int k = 0; k < NSTAR; k++) { uint32_t h = (uint32_t)k * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; s_star[k][0] = (uint8_t)(h & 127); s_star[k][1] = (uint8_t)((h >> 8) % 90); }
}
static NOINL void aurora_frame(void) {
    for (int x = 0; x < 128; x++) {
        s_aur_yc[x] = (int16_t)(34 + 9 * sinf(x * 0.05f + s_t * 0.25f) + 5 * sinf(x * 0.13f - s_t * 0.4f));
        s_aur_a[x] = (uint8_t)(255 * (0.55f + 0.45f * sinf(x * 0.31f + s_t * 0.8f + sinf(x * 0.07f) * 3)));
    }
}
static void sky_bg(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) { uint16_t c = s_sky[y]; uint16_t *r = fb + y * 128; for (int x = 0; x < 128; x++) r[x] = c; }
    if (s_skygal == 1 && FROST[s_frost].aurora) {
        /* stars, and curtains of aurora in the upper sky (green below fading to pink above). The
         * curtain's line and strength are worked out once a frame per column (aurora_frame);
         * here each pixel is a table look-up and an integer blend */
        for (int k = 0; k < NSTAR; k++) if (s_star[k][1] >= y0 && s_star[k][1] < y1) fb[s_star[k][1] * 128 + s_star[k][0]] = MOTE_RGB565(240, 240, 255);
        for (int y = y0; y < y1 && y < 72; y++) {
            uint16_t *row = fb + y * 128;
            for (int x = 0; x < 128; x++) {
                int d = y - s_aur_yc[x] + AUR_UP;             /* rows from the top of the curtain's reach */
                if ((unsigned)d >= AUR_SPAN) continue;
                int al = (s_aur_w[d] * s_aur_a[x]) >> 8;
                if (al > 2) row[x] = blend565(row[x], s_aur_c[d], al);
            }
        }
    }
#ifdef MOTE_HOST
    uint32_t t0 = now_us();
    trace_band(fb, y0, y1);
    s_us_bg += now_us() - t0;
#else
    trace_band(fb, y0, y1);
#endif
}

/* ================================================================ drawing helpers */
static Mat3 frame_on(Vec3 up, Vec3 fwd_hint) {
    Vec3 f = v3_sub(fwd_hint, v3_scale(up, v3_dot(fwd_hint, up)));
    if (v3_dot(f, f) < 1e-6f) f = v3_cross(up, v3(1, 0, 0));
    f = v3_norm(f);
    Mat3 m; m.r[0] = v3_cross(up, f); m.r[1] = up; m.r[2] = f; return m;
}
static Vec3 at(Vec3 base, const Mat3 *m, float x, float y, float z) {
    return v3_add(base, v3_add(v3_add(v3_scale(m->r[0], x), v3_scale(m->r[1], y)), v3_scale(m->r[2], z)));
}
static int s_nball, s_ntri, s_nbb;   /* what was sent this frame (for NOVA_PROF) */
static inline void bb(Vec3 p, const MoteImage *im, int fx, int fy, int fw, int fh, float h, int blend) {
    s_nbb++; mote->scene_add_billboard(p, im, fx, fy, fw, fh, h, blend);
}

static int s_prof[6][2];             /* by part: nova, scenery, jet, foes, rest */
static void ball(Vec3 p, float r, const Mat3 *m, int t) { s_nball++; mote->scene_add_sphere_tex(p, r, m, &s_tex[t]); }

/* small meshes, lit by the same rules, drawn as triangles */
static void toon_mesh(const Mesh *ch, Vec3 pos, const Mat3 *m, float s) {
    float vs = ch->scale * s / 127.0f;
    for (int i = 0; i < ch->nfaces; i++) {
        const MeshFace *f = &ch->faces[i];
        const MeshVert *vv[3] = { &ch->verts[f->a], &ch->verts[f->b], &ch->verts[f->c] };
        Vec3 p[3];
        for (int k = 0; k < 3; k++)
            p[k] = v3_add(pos, v3_add(v3_add(v3_scale(m->r[0], vv[k]->x * vs), v3_scale(m->r[1], vv[k]->y * vs)), v3_scale(m->r[2], vv[k]->z * vs)));
        Vec3 n = v3_norm(v3_add(v3_add(v3_scale(m->r[0], f->nx), v3_scale(m->r[1], f->ny)), v3_scale(m->r[2], f->nz)));
        Vec3 ctr = v3_scale(v3_add(v3_add(p[0], p[1]), p[2]), 1.0f / 3.0f);
        Vec3 view = v3_norm(v3_sub(s_cam, ctr));
        float facing = v3_dot(n, view);
        if (facing < 0) { n = v3_scale(n, -1); facing = -facing; }      /* thin parts: light the side we see */
        float diff = v3_dot(n, s_sun); if (diff < 0) diff = 0;
        float spec = v3_dot(n, v3_norm(v3_add(s_sun, view)));
        uint16_t col = ch->face_colors ? ch->face_colors[i] : ch->color;
        /* very dark colours (a throat, a cave) stay dark: no rim light, no lift */
        if ((col >> 11) < 10 && ((col >> 5) & 63) < 18) { mote->scene_add_tri(p[0], p[1], p[2], col, 0); continue; }
        /* hot colours (lava, a crater's throat, glowing tips) shine on their own: no shading */
        if ((col >> 11) == 31 && (col & 31) <= 9 && ((col >> 5) & 63) <= 56) { mote->scene_add_tri(p[0], p[1], p[2], col, 0); continue; }
        s_ntri++;
        mote->scene_add_tri(p[0], p[1], p[2], shade(col, diff, spec, facing), 0);
    }
}
static void toon_model(const MoteModel *md, Vec3 pos, const Mat3 *m, float s) {
    for (int c = 0; c < md->count; c++) toon_mesh(&md->chunks[c], pos, m, s);
}

/* ================================================================ the galaxy */
/* each planet: centre, radius, surface, and its pond (direction + angular radius,
 * as painted in the texture by gen_assets.py) */
typedef struct { Vec3 c; float r; const MoteImage *tex; float px, py, pz, prad; float gap; } Planet;
#define NPL 12
#define BOSS_PL 3      /* the Garden's last planet: Queen Bloomjaw's */
#define GAL2_PL 4      /* Frost Drift: planets 4, 5, 6, and 7 the boss's */
#define FBOSS_PL 7     /* Frost Drift's last planet: the snowball fight */
#define GAL3_PL 8      /* Ember Isles: planets 8, 9, 10, and 11 Magmaw's */
#define EBOSS_PL 11    /* Ember Isles' last planet: Magmaw's lava lake */
static int is_frost(int k) { return k >= GAL2_PL && k <= FBOSS_PL; }
static int is_ember(int k) { return k >= GAL3_PL; }
/* each galaxy is its own place: only the one you're in is drawn, traced and moved */
static int galaxy_of(int k) { return k <= BOSS_PL ? 0 : k <= FBOSS_PL ? 1 : 2; }
static int s_gal;                  /* the galaxy on show this frame */
static int shown(int k) { return galaxy_of(k) == s_gal; }
/* centres are worked out at start: each planet sits straight out along the
 * previous planet's toadstool, `gap` metres of open sky between them */
static Planet PL[NPL] = {
    { {   0,  0,    0 },  9.0f, &planet_b_img,  0.5f, 0.35f, -0.8f, 0.3f, 0 },
    { {   0,  0,    0 },  6.5f, &planet_b2_img, -0.6f, -0.3f, 0.7f, 0.3f, 17 },
    { {   0,  0,    0 }, 11.0f, &planet_b3_img, 0.1f, 0.9f, 0.4f, 0.3f, 19 },
    { {   0,  0,    0 },  8.0f, &planet_b_img,  0.5f, 0.35f, -0.8f, 0.22f, 16 },     /* Queen Bloomjaw's */
    { {   0,  0,    0 },  9.0f, &frost_a_img,  0.5f, 0.35f, -0.8f, 0.24f, 45 },     /* Frost Drift: its first planet, far off */
    { {   0,  0,    0 },  7.5f, &frost_a_img,  0.5f, 0.35f, -0.8f, 0.3f, 18 },
    { {   0,  0,    0 }, 10.0f, &frost_a_img,  0.5f, 0.35f, -0.8f, 0.22f, 20 },
    { {   0,  0,    0 },  9.0f, &frost_a_img,  0.5f, 0.35f, -0.8f, 0.2f, 18 },     /* the snowball fight */
    { {   0,  0,    0 },  9.0f, &planet_c_img, 0.5f, 0.35f, -0.8f, 0.3f, 45 },     /* Ember Isles */
    { {   0,  0,    0 },  7.5f, &planet_c_img, 0.5f, 0.35f, -0.8f, 0.3f, 18 },
    { {   0,  0,    0 }, 10.0f, &planet_c_img, 0.5f, 0.35f, -0.8f, 0.28f, 20 },
    { {   0,  0,    0 }, 10.0f, &planet_c_img, 0.5f, 0.35f, -0.8f, 0.5f, 20 },     /* Magmaw's lava lake */
};
static int s_water[NPL][16];                     /* which palette entries are water */
static int s_lava[NPL][16];                      /* ... and lava (painted LAVA_KEY) */
static Vec3 pond_dir(int k) { return v3_norm(v3(PL[k].px, PL[k].py, PL[k].pz)); }
static int on_water(int k, Vec3 dir) { return acosf(fminf(1, v3_dot(dir, pond_dir(k)))) < PL[k].prad * 0.92f; }
/* what stands on each planet: trees (direction, size, blossom?) and the toadstool */
typedef struct { int pl; float x, y, z, s; int blossom; } Tree;
static const Tree TREES[] = {
    { 0, 0.75f, 0.75f, 0.1f, 1.0f, 1 }, { 0, -0.7f, 0.8f, 0.0f, 1.15f, 0 }, { 0, -0.3f, 0.75f, -0.6f, 0.9f, 1 },
    { 0, 0.45f, 0.7f, -0.55f, 1.05f, 0 }, { 0, -0.75f, 0.35f, 0.55f, 0.85f, 1 }, { 0, 0.2f, -0.2f, -0.95f, 1.1f, 1 },
    { 0, -0.25f, -0.35f, -0.9f, 0.95f, 0 }, { 0, 0.9f, 0.1f, 0.4f, 1.2f, 0 }, { 0, -0.9f, -0.1f, -0.3f, 1.0f, 1 },
    { 0, 0.3f, 0.55f, 0.8f, 0.9f, 1 }, { 0, -0.4f, -0.8f, 0.3f, 1.1f, 0 }, { 0, 0.6f, -0.7f, 0.2f, 0.95f, 1 },
    { 1, 0.2f, 1, 0.3f, 1.0f, 1 }, { 1, -0.6f, 0.7f, 0.2f, 0.8f, 0 }, { 1, 0.8f, 0.2f, 0.5f, 0.9f, 1 }, { 1, -0.4f, -0.6f, 0.6f, 1.0f, 0 },
    { 2, 0.5f, 0.8f, 0.3f, 1.2f, 0 }, { 2, -0.5f, 0.8f, -0.2f, 1.0f, 1 }, { 2, 0.0f, 0.6f, -0.8f, 1.1f, 1 }, { 2, 0.8f, -0.1f, -0.5f, 0.9f, 0 },
    { 2, -0.8f, -0.2f, 0.5f, 1.1f, 1 }, { 2, 0.3f, -0.85f, 0.4f, 1.0f, 0 }, { 2, 0.7f, 0.5f, -0.4f, 1.2f, 1 },
    { 2, -0.6f, 0.3f, 0.7f, 1.0f, 0 }, { 2, -0.3f, 0.2f, -0.9f, 1.3f, 0 }, { 2, 0.9f, -0.4f, 0.1f, 1.0f, 1 }, { 2, -0.9f, -0.5f, -0.2f, 1.1f, 1 },
    { 3, 0.4f, 0.9f, 0.1f, 0.9f, 1 }, { 3, -0.5f, 0.8f, 0.3f, 0.8f, 1 },
};
#define NTREE (int)(sizeof TREES / sizeof TREES[0])
/* each planet's toadstool: tucked away from where you arrive */
static float SHROOM[NPL][3] = { { 0.1f, -0.3f, -0.95f }, { 0.9f, -0.4f, -0.2f }, { -0.2f, -0.9f, -0.4f }, { 0.0f, 1.0f, 0.0f },
                                { -0.7f, 0.2f, -0.65f }, { 0.3f, -0.8f, 0.5f }, { 0.85f, 0.3f, -0.4f }, { 0, 1, 0 },
                                { 0.6f, -0.3f, -0.75f }, { -0.5f, 0.75f, 0.4f }, { 0.2f, -0.6f, 0.78f }, { 0, 1, 0 } };   /* the launchers: toadstools, ice jets, volcanoes */
/* where you land on each planet: the first where the game starts, the rest facing
 * back along the way you came (set with the centres) */
static float START[NPL][3] = { { 0, 1, 0.42f } };
static Vec3 dir3(const float *d) { return v3_norm(v3(d[0], d[1], d[2])); }
/* a boss stands about 8 m round from where you land on its planet, in plain sight */
static void boss_spot(int k) {
    Vec3 st = v3_norm(v3(START[k][0], START[k][1], START[k][2]));
    Vec3 ax = v3_norm(v3_cross(st, fabsf(st.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
    float a = 8.0f / PL[k].r, c = cosf(a), sn = sinf(a);
    Vec3 bd = v3_add(v3_add(v3_scale(st, c), v3_scale(v3_cross(ax, st), sn)), v3_scale(ax, v3_dot(ax, st) * (1 - c)));
    SHROOM[k][0] = bd.x; SHROOM[k][1] = bd.y; SHROOM[k][2] = bd.z;
}
static void galaxy_layout(void) {
    /* each planet straight out along the one before's launcher, with open sky between; you
     * land facing back the way you came. The bosses' launchers grow where they stood. */
    for (int k = 1; k < NPL; k++) {
        if (k - 1 == BOSS_PL || k - 1 == FBOSS_PL) boss_spot(k - 1);
        else if (k - 1 >= GAL2_PL) {
            /* the launcher is always well round the planet from where you land: a journey, not a step */
            Vec3 st = v3_norm(v3(START[k - 1][0], START[k - 1][1], START[k - 1][2])), sh = v3_norm(v3(SHROOM[k - 1][0], SHROOM[k - 1][1], SHROOM[k - 1][2]));
            if (v3_dot(st, sh) > -0.2f) {
                Vec3 side = v3_norm(v3_cross(st, fabsf(st.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
                sh = v3_norm(v3_add(v3_scale(st, -0.75f), v3_scale(side, 0.66f)));
                SHROOM[k - 1][0] = sh.x; SHROOM[k - 1][1] = sh.y; SHROOM[k - 1][2] = sh.z;
            }
        }
        Vec3 sd = v3_norm(v3(SHROOM[k - 1][0], SHROOM[k - 1][1], SHROOM[k - 1][2]));
        PL[k].c = v3_add(PL[k - 1].c, v3_scale(sd, PL[k - 1].r + PL[k].gap + PL[k].r));
        START[k][0] = -sd.x; START[k][1] = -sd.y; START[k][2] = -sd.z;
    }
    /* Magmaw's lake lies 9 m round from where you land; its volcano will rise from the middle */
    boss_spot(EBOSS_PL);
    { Vec3 bd = dir3(SHROOM[EBOSS_PL]); Vec3 st = dir3(START[EBOSS_PL]);
      bd = v3_norm(v3_add(bd, v3_scale(v3_sub(bd, st), 0.12f)));
      SHROOM[EBOSS_PL][0] = bd.x; SHROOM[EBOSS_PL][1] = bd.y; SHROOM[EBOSS_PL][2] = bd.z;
      PL[EBOSS_PL].px = bd.x; PL[EBOSS_PL].py = bd.y; PL[EBOSS_PL].pz = bd.z; }
}

static Vec3 on_planet(int pl, Vec3 dir, float h) { return v3_add(PL[pl].c, v3_scale(dir, PL[pl].r + h)); }

/* ground shadows: soft dark ovals the planet shading darkens (exact on the curve) */
#define NSHADOW 48
static struct { int pl; Vec3 p; float r2; int slime; } s_sh[NSHADOW];
static int s_nsh;
static void add_shadow(int pl, Vec3 dir, float r) {          /* r < 0: a slime patch instead */
    if (s_nsh >= NSHADOW) return;
    s_sh[s_nsh].pl = pl; s_sh[s_nsh].p = on_planet(pl, dir, 0); s_sh[s_nsh].r2 = r * r; s_sh[s_nsh].slime = r < 0; s_nsh++;
}

static int s_tree_near = 1;     /* the detailed trunk only close to */
static void tree_style(int st, Vec3 base, const Mat3 *m, float s, float t);
static NOINL void draw_tree(const Tree *t, int i) {
    Vec3 up = v3_norm(v3(t->x, t->y, t->z));
    if (v3_dot(up, v3_norm(v3_sub(s_cam, PL[t->pl].c))) < -0.35f) return;          /* round the back */
    if (behind_cam(on_planet(t->pl, up, 0))) return;
    Mat3 m = frame_on(up, v3(sinf(i * 2.3f), 0, cosf(i * 2.3f)));
    Vec3 base = on_planet(t->pl, up, -0.05f);
    int st = t->blossom ? 2 : (i % 4 == 0 ? 3 : i % 4 == 1 ? 4 : i % 4 == 2 ? 0 : 1);
    float far = v3_len(v3_sub(base, s_cam));
    if (t->pl != s_cur_pl) return;                  /* trees on other planets: too small to see */
    s_tree_near = far < 11.0f;
    if (far > 16.0f) {
        /* far off: a plain trunk and one round crown */
        float sc = t->s * 0.85f;
        toon_mesh(&trunk_mesh, base, &m, sc * 1.4f);
        ball(at(base, &m, 0, 1.95f * sc, 0), 0.9f * sc, &m, st == 2 ? T_BLOSS : st == 4 ? T_PINE : T_LEAF);
        return;
    }
    tree_style(st, base, &m, t->s * 0.85f, s_t + i);
    add_shadow(t->pl, up, 0.95f * t->s);
}
static float s_squash;     /* the toadstool's squash after a bounce */
static uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
/* a fly agaric: the stalk and its skirt are a mesh, the bulb at the foot a ball,
 * and the cap is traced like the planets (a dome cut flat underneath, white warts
 * all over, gills below), so it's smooth and spotted for no triangles */
#define CAP_R    1.3f          /* the cap's sphere */
#define NCAPS    (NPL + 1)     /* every planet's, and the step beside the giant one */
#define CAP_TOP  1.62f         /* the crown, above the foot */
#define CAP_RIM  1.0f          /* the rim, above the foot */
#define NWART 44
static Vec3 s_wart[NWART]; static float s_wartc[NWART];
static struct { Vec3 base, r, up, f; float sq, sc; } s_caps[NCAPS];
static int s_ncap;
static void warts_build(void) {
    /* spread over the dome: a golden-angle spiral down from the crown */
    for (int i = 0; i < NWART; i++) {
        float t = (i + 0.5f) / NWART;
        float y = 1.0f - t * 0.72f, rr = sqrtf(1 - y * y), a = i * 2.39996f;
        s_wart[i] = v3(cosf(a) * rr, y, sinf(a) * rr);
        float sz = 0.075f + 0.05f * ((hash32((uint32_t)i * 7919u) & 255) / 255.0f) * (1.2f - t);
        s_wartc[i] = cosf(sz);
    }
}
static float shroom_scale(int pl);
static void draw_toadstool(int pl, Vec3 up, float sc);
static Vec3 step_dir(void);
static float step_scale(void);
static NOINL void draw_shroom(int pl) {
    float sc = shroom_scale(pl);
    if (pl == BOSS_PL && step_scale() > 0.01f) draw_toadstool(pl, step_dir(), step_scale());   /* the step up to the giant */
    if (sc <= 0.01f) return;
    draw_toadstool(pl, dir3(SHROOM[pl]), sc);
}
static NOINL void draw_toadstool(int pl, Vec3 up, float sc) {
    Mat3 m = frame_on(up, v3(0, 0, 1));
    Vec3 base = on_planet(pl, up, -0.05f);
    float sq = 1.0f - 0.25f * s_squash;
    Mat3 ms = m; ms.r[1] = v3_scale(m.r[1], sq);
    toon_model(&toadstool, base, &ms, sc);
    ball(at(base, &m, 0, 0.12f * sc, 0), 0.42f * sc, &m, T_WHITE);    /* the bulb at the foot */
    if (s_ncap < NCAPS) { s_caps[s_ncap].base = base; s_caps[s_ncap].r = m.r[0]; s_caps[s_ncap].up = up; s_caps[s_ncap].f = m.r[2]; s_caps[s_ncap].sq = sq; s_caps[s_ncap].sc = sc; s_ncap++; }
    add_shadow(pl, up, 1.2f * sc);
}
static NOINL void draw_flowers(int pl) {
    if (pl != s_cur_pl) return;                     /* only on the planet you're on */
    int n = (int)(26 * PL[pl].r * PL[pl].r / 36.0f);
    if (n > 60) n = 60;
    Vec3 tocam = v3_norm(v3_sub(s_cam, PL[pl].c));
    for (int i = 0; i < n; i++) {
        uint32_t h = hash32((uint32_t)(pl * 977 + i * 131));
        Vec3 d = v3_norm(v3((h & 255) / 127.5f - 1, ((h >> 8) & 255) / 127.5f - 1, ((h >> 16) & 255) / 127.5f - 1));
        if (v3_dot(d, tocam) < 0.2f || on_water(pl, d)) continue;
        if (behind_cam(on_planet(pl, d, 0))) continue;
        Vec3 p = on_planet(pl, d, 0.13f);
        bb(p, is_frost(pl) ? &frost_flowers_img : is_ember(pl) ? &ember_flowers_img : &flowers_img, (i % 4) * 16, 0, 16, 16, 0.3f, MOTE_BLEND_NONE);
    }
}

/* ================================================================ baddies and hazards
 * Each is drawn standing at `base` in the frame m (right, up, forward), t = time. */
static Mat3 roll_frame(const Mat3 *m, float a) {          /* turned about the forward axis */
    Mat3 e = *m;
    e.r[0] = v3_add(v3_scale(m->r[0], cosf(a)), v3_scale(m->r[1], -sinf(a)));
    e.r[1] = v3_add(v3_scale(m->r[0], sinf(a)), v3_scale(m->r[1], cosf(a)));
    return e;
}
/* a baddie's pose, set by the game for the one being drawn: height, the snap's reach,
 * how far up out of the ground, the warning mound. on = 0 in the model viewer, where
 * each animates by its own clock instead. */
static struct { int on; float h, lunge, up, mound; } s_pose;
static NOINL void draw_bumble(Vec3 base, const Mat3 *m, float t) {
    float h = s_pose.on ? s_pose.h : 1.1f + 0.1f * sinf(t * 3.0f);
    Mat3 ob = *m; ob.r[1] = m->r[2]; ob.r[2] = v3_scale(m->r[1], -1);   /* stripes run along the body */
    ball(at(base, m, 0, h, -0.06f), 0.3f, &ob, T_BEEB);
    ball(at(base, m, 0, h + 0.08f, 0.3f), 0.21f, m, T_BEEH);
    ball(at(base, m, 0, h - 0.06f, -0.38f), 0.05f, m, T_BLACK);         /* the sting */
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(base, m, sx * 0.09f, h + 0.33f, 0.36f), 0.04f, m, T_BLACK);
        Mat3 w = roll_frame(m, sx * (0.5f + 0.45f * sinf(t * 40.0f)));
        if (sx < 0) { w.r[0] = v3_scale(w.r[0], -1); }
        toon_mesh(&wing_mesh, at(base, m, sx * 0.08f, h + 0.22f, -0.02f), &w, 1.0f);
    }
}
static NOINL void draw_clunk(Vec3 base, const Mat3 *m, float t) {
    ball(at(base, m, 0, 0.24f, -0.05f), 0.38f, m, T_LSHELL);
    ball(at(base, m, 0, 0.2f, 0.33f), 0.2f, m, T_LHEAD);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int k = -1; k <= 1; k++)
            ball(at(base, m, sx * 0.34f, 0.05f + 0.03f * fmaxf(0, sinf(t * 10 + k * 2 + sx)), k * 0.2f), 0.05f, m, T_BLACK);
}
static NOINL void draw_snapper(Vec3 base, const Mat3 *m, float t) {
    Mat3 st = *m; st.r[1] = v3_scale(m->r[1], 1.6f);
    toon_mesh(&fstem_mesh, base, &st, 1.0f);
    for (int sx = -1; sx <= 1; sx += 2) ball(at(base, m, sx * 0.2f, 0.1f, 0.05f), 0.16f, m, T_GREEN);
    float lunge = s_pose.on ? s_pose.lunge : 0.15f * fmaxf(0, sinf(t * 2.5f));
    /* the stem bends out to the head as it reaches */
    /* the neck: a chain of green from the top of the stem out to the head, close enough to read as one */
    if (lunge > 0.04f) {
        int nk = 2 + (int)(lunge * 7);
        for (int k = 1; k <= nk; k++) {
            float u = k / (float)(nk + 1);
            ball(at(base, m, 0, 0.78f + (0.95f - lunge * 0.28f - 0.78f) * u + 0.08f * sinf(u * 3.1416f), lunge * u), 0.085f, m, T_GREEN);
        }
    }
    ball(at(base, m, 0, 0.95f - fmaxf(0, lunge) * 0.28f, lunge), 0.33f, m, T_SNAP);     /* dipping as it reaches */
}
static NOINL void draw_shellby(Vec3 base, const Mat3 *m, float t) {
    float crawl = 0.03f * sinf(t * 4.0f);
    ball(at(base, m, 0, 0.13f, -0.26f), 0.13f, m, T_SNAILSKIN);
    ball(at(base, m, 0, 0.15f, 0.0f + crawl), 0.17f, m, T_SNAILSKIN);
    ball(at(base, m, 0, 0.2f, 0.27f + crawl), 0.18f, m, T_SBODY);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(base, m, sx * 0.07f, 0.4f, 0.31f + crawl), 0.035f, m, T_SNAILSKIN);
        ball(at(base, m, sx * 0.08f, 0.5f, 0.32f + crawl), 0.06f, m, T_BLACK);
    }
    ball(at(base, m, 0, 0.44f, -0.12f), 0.34f, m, T_SSHELL);
}
static NOINL void draw_pop(Vec3 base, const Mat3 *m, float t) {
    float up = s_pose.on ? s_pose.up : 0.5f + 0.5f * sinf(t * 1.5f);  /* up out of the hole and down again */
    float mound = s_pose.on ? s_pose.mound : 1.0f;
    if (mound <= 0) return;
    ball(at(base, m, 0, -0.25f - 0.3f * (1 - mound), 0), 0.55f * (0.5f + 0.5f * mound), m, T_DIRT);   /* the mound */
    if (up <= 0.02f) return;
    ball(at(base, m, 0, -0.05f + up * 0.3f, 0.05f), 0.3f, m, T_MOLE);
    for (int sx = -1; sx <= 1; sx += 2) ball(at(base, m, sx * 0.22f, 0.08f + up * 0.25f, 0.24f), 0.08f, m, T_PINK);
}
static NOINL void draw_burr(Vec3 base, const Mat3 *m, float t) {
    /* it rolls: the whole ball turns about its right axis */
    float a = t * 3.0f;
    Mat3 r = *m;
    r.r[1] = v3_add(v3_scale(m->r[1], cosf(a)), v3_scale(m->r[2], sinf(a)));
    r.r[2] = v3_add(v3_scale(m->r[2], cosf(a)), v3_scale(m->r[1], -sinf(a)));
    Vec3 c = at(base, m, 0, 0.4f, 0);
    ball(c, 0.38f, m, T_BURR);
    for (int i = 0; i < 12; i++) {
        float y = 1 - (i + 0.5f) / 6.0f, rr = sqrtf(fmaxf(0, 1 - y * y)), az = i * 2.39996f;
        Vec3 d = v3(cosf(az) * rr, y, sinf(az) * rr);
        Vec3 dw = v3_add(v3_add(v3_scale(r.r[0], d.x), v3_scale(r.r[1], d.y)), v3_scale(r.r[2], d.z));
        if (v3_dot(dw, m->r[2]) > 0.7f && fabsf(v3_dot(dw, m->r[0])) < 0.5f) continue;     /* keep its face clear */
        Mat3 tm = frame_on(dw, m->r[0]);
        toon_mesh(&thorn_mesh, v3_add(c, v3_scale(dw, 0.33f)), &tm, 1.0f);
    }
}
static NOINL void draw_thistles(Vec3 base, const Mat3 *m, float t) {
    (void)t;
    static const float P3[3][3] = { { 0, 0, 0 }, { 0.35f, 0, -0.25f }, { -0.3f, 0, 0.2f } };
    for (int k = 0; k < 3; k++) {
        Vec3 b = at(base, m, P3[k][0], 0, P3[k][2]);
        float hh = 0.55f + 0.15f * k;
        /* the stem runs right up into the head: the mesh is 0.5 tall, drawn at 0.6 */
        Mat3 st = *m; st.r[1] = v3_scale(m->r[1], (hh + 0.05f) / (0.5f * 0.6f));
        toon_mesh(&fstem_mesh, b, &st, 0.6f);
        Vec3 hd = at(b, m, 0, hh + 0.12f, 0);
        ball(hd, 0.17f, m, T_THISTLE);
        for (int i = 0; i < 6; i++) {
            float az = i * 1.047f;
            Vec3 d = v3_norm(v3_add(v3_add(v3_scale(m->r[0], cosf(az)), v3_scale(m->r[2], sinf(az))), v3_scale(m->r[1], 0.5f)));
            Mat3 tm = frame_on(d, m->r[1]);
            toon_mesh(&thorn_mesh, v3_add(hd, v3_scale(d, 0.13f)), &tm, 0.8f);
        }
    }
}
static NOINL void draw_sprinkler(Vec3 base, const Mat3 *m, float t) {
    ball(at(base, m, 0, -0.05f, 0), 0.24f, m, T_GREY);
    /* a jet of water, on for a while then off: droplets up and falling back */
    float on = sinf(t * 1.2f) > -0.2f ? 1.0f : 0.0f;
    for (int i = 0; i < 12 && on; i++) {
        float ph = fmodf(t * 1.6f + i / 12.0f, 1.0f);
        float h = 3.2f * ph * (1.6f - ph);
        float spread = 0.25f * ph;
        bb(at(base, m, spread * cosf(i * 2.1f), 0.2f + h, spread * sinf(i * 2.1f)), &sparkle_img, 0, 0, 0, 0, 0.16f, MOTE_BLEND_ADD);
    }
    ball(at(base, m, 0, 0.25f, 0), 0.08f, m, T_WATER);
}
static NOINL void draw_acorn(Vec3 base, const Mat3 *m, float t) {
    /* falling from the tree above; its shadow grows on the ground first */
    float ph = fmodf(t * 0.5f, 1.0f);
    float h = 3.5f * (1 - ph * ph);
    Vec3 p = at(base, m, 0, 0.25f + h, 0);
    ball(p, 0.2f, m, T_BROWN);
    ball(at(base, m, 0, 0.42f + h, 0), 0.16f, m, T_DIRT);
    ball(at(base, m, 0, 0.56f + h, 0), 0.04f, m, T_DIRT);
}
/* ---- Queen Bloomjaw, the Garden's boss (design candidates v = 0 A classic trap, 1 B bloom
 * queen, 2 C friendly face). A rosette of leaves, a thick neck curving up and over, and the
 * trap: two jaw meshes hinged at the back, open by `open` radians. */
static Mat3 pitch_frame(const Mat3 *m, float a) {          /* turned about the side axis: + tips the front up */
    Mat3 o = *m;
    o.r[2] = v3_add(v3_scale(m->r[2], cosf(a)), v3_scale(m->r[1], sinf(a)));
    o.r[1] = v3_sub(v3_scale(m->r[1], cosf(a)), v3_scale(m->r[2], sinf(a)));
    return o;
}
static void draw_bloomjaw_pose(int v, Vec3 base, const Mat3 *m, float t, float open, const Vec3 *head, Vec3 hfwd);
static NOINL void draw_bloomjaw(int v, Vec3 base, const Mat3 *m, float t, float open) {
    draw_bloomjaw_pose(v, base, m, t, open, 0, v3(0, 0, 0));
}
/* head == 0: at rest (the viewer). Otherwise the hinge at *head, the jaws pointing along hfwd */
static NOINL void draw_bloomjaw_pose(int v, Vec3 base, const Mat3 *m, float t, float open, const Vec3 *head, Vec3 hfwd) {
    const MoteModel *jaw = v == 0 ? &jaw_a : v == 1 ? &jaw_b : &jaw_c;
    /* the leaves round the foot */
    for (int k = 0; k < 7; k++) {
        float az = k * 0.8976f + 0.3f;
        Mat3 lm = frame_on(m->r[1], v3_add(v3_scale(m->r[2], cosf(az)), v3_scale(m->r[0], sinf(az))));
        toon_model(&trap_leaf, at(base, m, 0, 0.05f, 0), &lm, 1.05f + 0.12f * (k & 1));
    }
    /* the neck: up, then over towards the front, swaying */
    float sway = 0.12f * sinf(t * 1.3f);
    Vec3 p0 = at(base, m, 0, 0.2f, 0), p1 = at(base, m, sway, 2.9f, -0.5f), p2 = at(base, m, sway * 1.5f, 2.6f, 0.35f);
    if (head) {                                            /* the neck rises, then arches out to the head */
        p2 = *head;
        Vec3 hz = v3_sub(*head, base);
        float hh = v3_dot(hz, m->r[1]);
        Vec3 flat = v3_sub(hz, v3_scale(m->r[1], hh));
        p1 = v3_add(v3_add(base, v3_scale(m->r[1], fmaxf(2.9f, hh + 0.6f))), v3_scale(flat, -0.12f));
    }
    for (int k = 0; k <= 20; k++) {                      /* close-packed, so it reads as one stalk */
        float u = k / 20.0f, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), c = u * u;
        Vec3 q = v3_add(v3_add(v3_scale(p0, a), v3_scale(p1, b)), v3_scale(p2, c));
        ball(q, 0.3f - 0.1f * u, m, T_GREEN);
    }
    /* the head: tipped to look down the way ahead, the jaws apart by `open` */
    Mat3 hm = pitch_frame(m, -0.3f);
    if (head) { hm.r[2] = v3_norm(hfwd); hm.r[0] = v3_norm(v3_cross(m->r[1], hm.r[2])); hm.r[1] = v3_cross(hm.r[2], hm.r[0]); }
    Vec3 h = p2;
    float S = 1.55f;
    Mat3 up = pitch_frame(&hm, open), lo = pitch_frame(&hm, -open * 0.55f);
    lo.r[1] = v3_scale(lo.r[1], -1);                               /* the lower jaw: the same shell, mirrored */
    ball(at(h, &hm, 0, 0, 0.12f), 0.34f, &hm, T_THROAT);           /* the throat, filling the hinge */
    toon_model(jaw, h, &up, S);
    toon_model(jaw, h, &lo, S);
    if (open > 0.15f) ball(at(h, &hm, 0, -0.08f, 0.5f), 0.22f, &hm, v == 1 ? T_APPLE : T_PINK);    /* a tongue */
    if (v == 0) {
        /* A: a little crown of pink flowers on the back of the head */
        for (int k = 0; k < 5; k++) {
            float az = (k - 2) * 0.45f;
            Vec3 c = at(h, &up, sinf(az) * 0.34f * S * 0.5f, 0.36f * S * 0.95f, (0.2f + 0.08f * cosf(az)) * S);
            for (int q = 0; q < 5; q++) ball(v3_add(c, v3_add(v3_scale(up.r[0], 0.07f * cosf(q * 1.2566f)), v3_scale(up.r[2], 0.07f * sinf(q * 1.2566f)))), 0.06f, &up, T_PETAL);
            ball(v3_add(c, v3_scale(up.r[1], 0.03f)), 0.045f, &up, T_GOLD);
        }
    } else if (v == 1) {
        /* B: a ruff of big petals round the back of the head, and a golden crown */
        for (int k = 0; k < 9; k++) {
            float az = k * 0.698f;
            ball(at(h, &hm, cosf(az) * 0.55f, sinf(az) * 0.5f, -0.2f), 0.3f, &hm, (k & 1) ? T_PETAL : T_PINK);
        }
        for (int k = 0; k < 5; k++) {
            float az = (k - 2) * 0.32f;
            ball(at(h, &up, sinf(az) * 0.3f, 0.36f * S * 0.9f + 0.08f + 0.06f * (k == 2), (0.24f + 0.05f * cosf(az)) * S), 0.07f + 0.02f * (k == 2), &up, T_GOLD);
        }
    } else {
        /* C: big eyes on top of the head, rosy cheeks, a ring of daisies */
        for (int sx = -1; sx <= 1; sx += 2) {
            Vec3 e = at(h, &up, sx * 0.17f * S, 0.42f * S, 0.38f * S);           /* big eyes, sitting up on top */
            ball(e, 0.2f * S, &up, T_WHITE);
            ball(v3_add(e, v3_add(v3_scale(up.r[2], 0.17f), v3_scale(up.r[1], 0.05f))), 0.1f * S, &up, T_BLACK);
            ball(v3_add(e, v3_add(v3_scale(up.r[2], 0.27f), v3_add(v3_scale(up.r[1], 0.13f), v3_scale(up.r[0], 0.05f * sx)))), 0.03f * S, &up, T_WHITE);
            ball(at(h, &up, sx * 0.4f * S, 0.12f * S, 0.75f * S), 0.07f * S, &up, T_PINK);
        }
        for (int k = 0; k < 6; k++) {
            float az = (k - 2.5f) * 0.5f;
            Vec3 c = at(h, &up, sinf(az) * 0.36f * S * 0.6f, 0.36f * S * 0.85f, (0.18f + 0.05f * cosf(az)) * S);
            ball(c, 0.075f, &up, T_WHITE); ball(v3_add(c, v3_scale(up.r[1], 0.04f)), 0.04f, &up, T_GOLD);
        }
    }
}
static float ang_between(Vec3 a, Vec3 b) { return acosf(fmaxf(-1.0f, fminf(1.0f, v3_dot(a, b)))); }
/* ---- Frost Drift scenery: snowy pines, ice crystal clusters, snow drifts */
static void flame_at(Vec3 p, float h, float t);
/* ---- an Ember Isles volcano (the launcher): smoking, lava running down it; charge 0..1 as it
 * rumbles to blow (more smoke, sparks, a shake); rise 0..1 as Magmaw's grows out of the lake */
static NOINL void draw_volcano(int pl, float charge, float rise) {
    const EmberLook *L = &EMBER[s_ember];
    Vec3 vd = dir3(SHROOM[pl]); Mat3 vm = frame_on(vd, v3(0, 0, 1));
    Vec3 vb = on_planet(pl, vd, -0.1f - 2.8f * (1 - rise));
    if (charge > 0) vb = v3_add(vb, v3_scale(vm.r[0], 0.05f * charge * sinf(s_t * 50)));
    toon_model(L->volcano, vb, &vm, 1.0f);
    /* the crater burns: a glow over it and a tongue of flame out of the throat */
    bb(at(vb, &vm, 0, 2.8f, 0), &glow_img, 0, 0, 0, 0, 2.6f + 0.3f * sinf(s_t * 5), MOTE_BLEND_ADD);
    flame_at(at(vb, &vm, 0, 3.0f, 0), 0.9f + 0.6f * charge, s_t);
    int ns = 6 + (int)(charge * 6);
    for (int k = 0; k < ns; k++) {
        float u = fmodf(s_t * (0.35f + charge) + k / (float)ns, 1.0f);
        bb(at(vb, &vm, 0.5f * sinf(k * 2.1f + u * 2), 3.4f + u * 3.5f, 0.4f * cosf(k * 1.3f)), &smoke_img, 0, 0, 0, 0, 0.8f + 1.6f * u, MOTE_BLEND_NONE);
    }
    for (int k = 0; k < 8 + (int)(charge * 10); k++) {
        float u = fmodf(s_t * (0.9f + charge * 2) + k / 8.0f, 1.0f);
        bb(at(vb, &vm, (1.2f * u) * sinf(k * 2.4f), 2.5f + 3.0f * u - 2.5f * u * u, (1.2f * u) * cosf(k * 2.4f)), &sparkle_img, 0, 0, 0, 0, 0.14f, MOTE_BLEND_ADD);
    }
    if (charge > 0.6f) for (int q = 0; q < 3; q++) flame_at(at(vb, &vm, 0, 2.8f + q * 0.7f, 0), 1.2f, s_t + q * 0.3f);
    add_shadow(pl, vd, 2.0f);
}
/* ---- Ember Isles scenery: obsidian spires, basalt columns, glowing magma boulders, the volcano,
 * embers rising through the air */
static NOINL void draw_ember_scenery(int pl) {
    if (pl != s_cur_pl) return;                     /* other planets: too small to see */
    const EmberLook *L = &EMBER[s_ember];
    Vec3 tocam = v3_norm(v3_sub(s_cam, PL[pl].c));
    const int NS = 70;
    for (int i = 0; i < NS; i++) {
        uint32_t h = hash32((uint32_t)(i * 6007 + 41));
        float yy = 1 - 2 * (i + 0.5f) / NS, rr0 = sqrtf(fmaxf(0, 1 - yy * yy)), th = i * 2.39996f + ((h >> 4) & 255) / 255.0f * 0.5f;
        Vec3 d = v3_norm(v3(rr0 * cosf(th), yy, rr0 * sinf(th)));
        if (v3_dot(d, tocam) < 0.05f) continue;
        if (ang_between(d, pond_dir(pl)) < PL[pl].prad + 0.15f) continue;
        if (ang_between(d, dir3(START[pl])) < 0.3f || ang_between(d, dir3(SHROOM[pl])) * PL[pl].r < 3.2f) continue;
        Vec3 base = on_planet(pl, d, -0.05f);
        if (behind_cam(base)) continue;
        Mat3 m = frame_on(d, v3(sinf(i * 1.7f), 0.2f, cosf(i * 1.7f)));
        float sz = 0.7f + 0.5f * ((h >> 24) & 255) / 255.0f;
        switch (i % 5) {
        case 0: case 3: {                      /* rocks split by glowing magma: a big one and a smaller beside it */
            toon_model(i & 1 ? &magmarock_b : &magmarock_a, base, &m, 1.3f * sz);
            if (v3_len(v3_sub(base, s_cam)) < 14.0f) toon_model(&magmarock_a, at(base, &m, 0.8f * sz, -0.05f, 0.3f * sz), &m, 0.6f * sz);
            add_shadow(pl, d, 0.6f * sz);
            break;
        }
        case 1: toon_model(L->basalt, base, &m, sz); add_shadow(pl, d, 0.6f * sz); break;
        case 2: {                              /* a magma boulder: dark crust split over a glowing core */
            ball(at(base, &m, 0, 0.3f * sz, 0), 0.45f * sz, &m, T_CRUSTTEX);
            ball(at(base, &m, 0.3f * sz, 0.15f * sz, 0.2f * sz), 0.25f * sz, &m, T_CRUSTTEX);
            break;
        }
        default: break;
        }
    }
    /* embers drifting up round you */
    if (pl == s_cur_pl) {
        Vec3 up = v3_norm(v3_sub(s_cam, PL[pl].c));
        Mat3 cm = frame_on(up, s_camb.r[2]);
        for (int i = 0; i < 24; i++) {
            uint32_t h = hash32((uint32_t)i * 2246822519u + 7);
            float rise = fmodf(s_t * (0.4f + ((h >> 20) & 255) / 700.0f) + ((h >> 12) & 255) / 64.0f, 4.0f);
            Vec3 p = at(s_cam, &cm, ((h & 255) / 255.0f - 0.5f) * 9 + 0.4f * sinf(s_t * 1.3f + i), -3.5f + rise * 1.6f, 1.5f + ((h >> 8) & 255) / 255.0f * 7);
            if (i % 4 == 3) bb(p, &smoke_img, 0, 0, 0, 0, 0.1f, MOTE_BLEND_NONE);       /* a flake of ash */
            else bb(p, &sparkle_img, 0, 0, 0, 0, 0.07f + 0.04f * (i & 1), MOTE_BLEND_ADD);
        }
    }
}
static NOINL void draw_frost_scenery(int pl) {
    if (pl != s_cur_pl) return;                     /* other planets: too small to see */
    Vec3 tocam = v3_norm(v3_sub(s_cam, PL[pl].c));
    /* spread evenly over the planet (a golden-angle spiral, jittered), pines in twos and threes
     * with crystals between */
    const int NS = 64;
    for (int i = 0; i < NS; i++) {
        uint32_t h = hash32((uint32_t)(i * 7919 + 17));
        float yy = 1 - 2 * (i + 0.5f) / NS, rr0 = sqrtf(fmaxf(0, 1 - yy * yy)), th = i * 2.39996f + ((h >> 4) & 255) / 255.0f * 0.5f;
        Vec3 d = v3_norm(v3(rr0 * cosf(th), yy, rr0 * sinf(th)));
        if (ang_between(d, pond_dir(pl)) < PL[pl].prad + 0.2f) continue;
        if (ang_between(d, dir3(START[pl])) < 0.3f) continue;
        if (ang_between(d, dir3(SHROOM[pl])) * PL[pl].r < 2.6f) continue;         /* the launcher's clearing */
        if (v3_dot(d, tocam) < 0.05f) continue;                                 /* round the back */
        Vec3 base = on_planet(pl, d, -0.05f);
        if (behind_cam(base)) continue;
        Mat3 m = frame_on(d, v3(sinf(i * 2.1f), 0.3f, cosf(i * 2.1f)));
        float sz = 0.8f + 0.4f * ((h >> 24) & 255) / 255.0f;
        if (i % 5 == 4) continue;                     /* clearings */
        if (i % 5 != 2 && v3_len(v3_sub(base, s_cam)) > 14.0f) {       /* a far pine: one ball and its snow */
            ball(at(base, &m, 0, 0.9f * sz, 0), 0.55f * sz, &m, T_PINE);
            ball(at(base, &m, 0, 1.35f * sz, 0), 0.28f * sz, &m, T_WHITE);
            continue;
        }
        if (i % 5 != 2) {
            /* a snowy pine: tiers of needles, each with snow on its shoulders, and a snow cap */
            toon_mesh(&trunk_mesh, base, &m, 0.6f * sz);
            for (int k = 0; k < 3; k++) {
                float y = (0.55f + 0.42f * k) * sz, rr = (0.55f - 0.14f * k) * sz;
                ball(at(base, &m, 0, y, 0), rr, &m, T_PINE);
                ball(at(base, &m, 0.1f * rr, y + rr * 0.55f, 0.05f * rr), rr * 0.6f, &m, T_WHITE);      /* snow on the tier */
            }
            ball(at(base, &m, 0, 1.75f * sz, 0), 0.16f * sz, &m, T_WHITE);
            add_shadow(pl, d, 0.6f * sz);
        } else {
            /* a cluster of ice crystals, leaning out */
            const MoteModel *cm = FROST[s_frost].crystal;
            static const float CL[4][3] = { { 0, 0, 1.2f }, { 0.4f, 0.5f, 0.8f }, { -0.38f, -0.4f, 0.75f }, { 0.1f, 2.4f, 0.6f } };
            int nq = v3_len(v3_sub(base, s_cam)) > 12.0f ? 1 : 3;
            for (int q = 0; q < nq; q++) {
                Mat3 cmx = m;
                float lean = CL[q][0] != 0 || q ? 0.35f : 0;
                Vec3 dir = v3_add(m.r[1], v3_add(v3_scale(m.r[0], sinf(CL[q][1]) * lean), v3_scale(m.r[2], cosf(CL[q][1]) * lean)));
                cmx = frame_on(v3_norm(dir), m.r[2]);
                toon_model(cm, at(base, &m, CL[q][0] * 0.5f * sz, 0, 0), &cmx, CL[q][2] * sz * 1.5f);
            }
            add_shadow(pl, d, 0.45f * sz);
        }
    }
    /* falling snow, drifting round the camera (not in the aurora night: the sky moves there) */
    if (!FROST[s_frost].aurora && pl == s_cur_pl) {
        Vec3 up = v3_norm(v3_sub(s_cam, PL[pl].c));
        Mat3 cm = frame_on(up, s_camb.r[2]);
        for (int i = 0; i < 22; i++) {
            uint32_t h = hash32((uint32_t)i * 2654435761u + 3);
            float fall = fmodf(s_t * (0.5f + ((h >> 20) & 255) / 600.0f) + ((h >> 12) & 255) / 64.0f, 4.0f);
            Vec3 p = at(s_cam, &cm, ((h & 255) / 255.0f - 0.5f) * 9 + 0.3f * sinf(s_t + i), 2.5f - fall * 1.6f, 1.5f + ((h >> 8) & 255) / 255.0f * 7);
            bb(p, &sparkle_img, 0, 0, 0, 0, 0.09f, MOTE_BLEND_NONE);
        }
    }
    /* soft snow drifts */
    for (int i = 0; i < 10; i++) {
        uint32_t h = hash32((uint32_t)(i * 104729 + 5));
        Vec3 d = v3_norm(v3((h & 255) / 127.5f - 1, ((h >> 8) & 255) / 127.5f - 1, ((h >> 16) & 255) / 127.5f - 1));
        if (ang_between(d, pond_dir(pl)) < PL[pl].prad + 0.1f || v3_dot(d, tocam) < 0.1f) continue;
        Vec3 base = on_planet(pl, d, 0);
        if (behind_cam(base)) continue;
        Mat3 m = frame_on(d, v3(0, 0, 1));
        ball(at(base, &m, 0, -0.25f, 0), 0.5f, &m, T_WHITE);
    }
}
static int jet_ready(int pl);
static float s_jetch, s_jetblast; static int s_jetpl;
/* ---- Frost Drift's launcher, the ice jet (design candidates v = 0 A crystal geyser, 1 B frozen
 * fountain, 2 C ice flower). charge 0..1 builds up (frost wisps, a shake), blast > 0 is the jet. */
static NOINL void draw_icejet(int v, Vec3 base, const Mat3 *m, float t, float charge, float blast) {
    float sh = charge > 0 && blast <= 0 ? 0.03f * charge * sinf(t * 60) : 0;
    Vec3 b = v3_add(base, v3_scale(m->r[0], sh));
    float top = 0.05f;                                         /* where the jet comes out */
    if (v == 0) {
        /* A: a glowing vent ringed with snow, crystals leaning out round it */
        ball(at(b, m, 0, -0.42f, 0), 0.5f, m, T_ICEDEEP);
        ball(at(b, m, 0, -0.38f, 0), 0.38f, m, T_ICEGLOW);
        for (int k = 0; k < 10; k++) { float a = k * 0.628f; ball(at(b, m, cosf(a) * 0.62f, -0.12f, sinf(a) * 0.62f), 0.2f, m, T_WHITE); }
        for (int k = 0; k < 6; k++) {
            float a = k * 1.047f + 0.3f;
            Vec3 dir = v3_add(m->r[1], v3_scale(v3_add(v3_scale(m->r[0], cosf(a)), v3_scale(m->r[2], sinf(a))), 0.55f));
            Mat3 cm = frame_on(v3_norm(dir), m->r[2]);
            toon_model(&crystal_c, at(b, m, cosf(a) * 0.82f, -0.05f, sinf(a) * 0.82f), &cm, 0.75f + 0.25f * (k & 1));
        }
    } else if (v == 1) {
        /* B: a frozen fountain: a mound of ice in tiers, icicles round the top, the vent glowing at its peak */
        ball(at(b, m, 0, -0.1f, 0), 0.85f, m, T_ICE);
        ball(at(b, m, 0, 0.55f, 0), 0.6f, m, T_ICE);
        ball(at(b, m, 0, 1.0f, 0), 0.4f, m, T_ICEGLOW);
        for (int k = 0; k < 8; k++) {
            float a = k * 0.785f;
            Mat3 cm = frame_on(v3_scale(m->r[1], -1), m->r[2]);
            toon_model(&crystal_c, at(b, m, cosf(a) * 0.62f, 0.95f, sinf(a) * 0.62f), &cm, 0.45f);
        }
        top = 1.3f;
    } else {
        /* C: an ice flower: six long crystal petals round a glowing core; they open as it charges */
        ball(at(b, m, 0, 0.15f, 0), 0.38f, m, T_ICEGLOW);
        float open = 0.45f + 0.35f * (blast > 0 ? 1 : charge);
        for (int k = 0; k < 6; k++) {
            float a = k * 1.047f;
            Vec3 dir = v3_add(v3_scale(m->r[1], cosf(open)), v3_scale(v3_add(v3_scale(m->r[0], cosf(a)), v3_scale(m->r[2], sinf(a))), sinf(open)));
            Mat3 cm = frame_on(v3_norm(dir), m->r[1]);
            toon_model(&crystal_c, at(b, m, cosf(a) * 0.25f, 0.05f, sinf(a) * 0.25f), &cm, 1.5f);
        }
        for (int k = 0; k < 6; k++) { float a = k * 1.047f + 0.52f; ball(at(b, m, cosf(a) * 0.5f, -0.1f, sinf(a) * 0.5f), 0.22f, m, T_WHITE); }
        top = 0.45f;
    }
    /* charging: frost wisps rising off it */
    if (charge > 0 && blast <= 0)
        for (int k = 0; k < 6; k++) {
            float u = fmodf(t * 1.6f + k * 0.17f, 1.0f);
            bb(at(b, m, 0.3f * sinf(k * 2.1f + t), top + u * 1.2f * charge, 0.3f * cosf(k * 2.1f + t)), &sparkle_img, 0, 0, 0, 0, 0.14f, MOTE_BLEND_ADD);
        }
    /* the jet: a column of icy spray, mist rolling out at its foot */
    if (blast > 0) {
        float hgt = 6.0f * fminf(1, blast * 3);
        for (int k = 0; k < 16; k++) {
            float u = fmodf(k / 16.0f + t * 2.5f, 1.0f);
            float wob = 0.12f * sinf(k * 1.7f + t * 9);
            bb(at(b, m, wob, top + u * hgt, wob * 0.7f), &cloud_img, 0, 0, 0, 0, 0.55f + 0.5f * u, MOTE_BLEND_NONE);
            bb(at(b, m, -wob * 2, top + u * hgt * 0.9f, wob), &sparkle_img, 0, 0, 0, 0, 0.22f, MOTE_BLEND_ADD);
        }
        for (int k = 0; k < 6; k++) { float a = k * 1.047f + t; bb(at(b, m, cosf(a) * 0.9f, top * 0.3f + 0.2f, sinf(a) * 0.9f), &cloud_img, 0, 0, 0, 0, 0.6f, MOTE_BLEND_NONE); }
    }
}
/* ---- Frost Drift's boss: a hulking snow brute bristling with ice spikes (meshes from gen_assets.py
 * snow_monster()). wind: -1 the follow-through of a throw .. 0 arms hanging .. 1 the right arm
 * raised up and back with a snowball in its fist. */
static void spike_at(Vec3 p, Vec3 dir, Vec3 hint, float len) {
    Mat3 sm = frame_on(v3_norm(dir), hint);
    toon_model(&ice_spike, p, &sm, len);
}
/* a point on the body's surface (the rings of gen_assets.py snow_monster(), smoothed): height y,
 * angle a round it (0 = straight ahead), and its outward direction */
static void snowmon_surface(float y, float a, Vec3 *p, Vec3 *n) {
    static const float RY[8][3] = { { 0.95f, 0.75f, 0.66f }, { 1.35f, 1.0f, 0.86f }, { 1.8f, 1.18f, 0.98f }, { 2.25f, 1.3f, 1.02f },
                                    { 2.6f, 1.26f, 0.98f }, { 2.88f, 1.08f, 0.88f }, { 3.08f, 0.8f, 0.7f }, { 3.2f, 0.45f, 0.42f } };
    int k = 0;
    while (k < 6 && y > RY[k + 1][0]) k++;
    float u = (y - RY[k][0]) / (RY[k + 1][0] - RY[k][0]); u = u < 0 ? 0 : u > 1 ? 1 : u;
    float rx = RY[k][1] + (RY[k + 1][1] - RY[k][1]) * u, rz = RY[k][2] + (RY[k + 1][2] - RY[k][2]) * u;
    float z0 = -0.15f + (y - 0.95f) * 0.42f;
    *p = v3(sinf(a) * rx, y, z0 + cosf(a) * rz);
    *n = v3_norm(v3(sinf(a) / rx, 0.25f, cosf(a) / rz));
}
/* ================================================================ Frost Drift's baddies and hazards (models) */
static NOINL void draw_slidey(Vec3 base, const Mat3 *m, float t, int sliding) {
    /* a penguin: navy back, white front, orange beak and feet, a pink scarf; belly-slides */
    Mat3 b = sliding ? pitch_frame(m, -1.45f) : *m;              /* flat on its tummy */
    Vec3 o = sliding ? at(base, m, 0, 0.34f, 0) : base;
    float w = sliding ? 0 : 0.06f * sinf(t * 6);
    ball(at(o, &b, 0, 0.42f, -0.06f), 0.36f, &b, T_NAVY);
    ball(at(o, &b, 0, 0.4f, 0.1f), 0.3f, &b, T_WHITE);
    Vec3 hd = at(o, &b, 0, 0.88f + w * 0.3f, 0.02f);
    ball(hd, 0.24f, &b, T_NAVY);
    ball(at(hd, &b, 0, -0.02f, 0.1f), 0.17f, &b, T_WHITE);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(hd, &b, sx * 0.08f, 0.05f, 0.21f), 0.045f, &b, T_BLACK);
        ball(at(o, &b, sx * 0.36f, 0.45f + w, 0), 0.1f, &b, T_NAVY);               /* flippers */
        ball(at(o, &b, sx * 0.34f, 0.33f + w, 0.02f), 0.09f, &b, T_NAVY);
        ball(at(o, &b, sx * 0.13f, 0.05f, 0.12f), 0.09f, &b, T_ORANGE);             /* feet */
    }
    ball(at(hd, &b, 0, -0.06f, 0.26f), 0.07f, &b, T_ORANGE);                         /* beak */
    for (int k = 0; k < 8; k++) { float a = k * 0.785f; ball(at(o, &b, cosf(a) * 0.22f, 0.67f, sinf(a) * 0.2f + 0.02f), 0.07f, &b, T_PINK); }
}
static NOINL void draw_frostbite(Vec3 base, const Mat3 *m, float t, int cracked) {
    /* an ice beetle: a navy body under a dome of ice crystals (cracked: just stubs left) */
    ball(at(base, m, 0, 0.26f, -0.02f), 0.36f, m, T_NAVY);
    if (!cracked) {
        ball(at(base, m, 0, 0.36f, -0.05f), 0.38f, m, T_ICE);
        for (int k = 0; k < 7; k++) {
            float a = k * 0.9f, r = k ? 0.22f : 0;
            spike_at(at(base, m, cosf(a) * r, 0.6f, -0.05f + sinf(a) * r), v3_add(m->r[1], v3_add(v3_scale(m->r[0], cosf(a) * 0.5f * (k > 0)), v3_scale(m->r[2], sinf(a) * 0.5f * (k > 0)))), m->r[2], k ? 0.32f : 0.42f);
        }
    } else
        for (int k = 0; k < 4; k++) { float a = k * 1.57f + 0.4f; spike_at(at(base, m, cosf(a) * 0.2f, 0.5f, sinf(a) * 0.2f), m->r[1], m->r[2], 0.12f); }
    Vec3 hd = at(base, m, 0, 0.22f, 0.36f);
    ball(hd, 0.17f, m, T_NAVY);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(hd, m, sx * 0.08f, 0.05f, 0.13f), 0.05f, m, T_ICEGLOW);
        spike_at(at(hd, m, sx * 0.07f, 0.1f, 0.1f), v3_add(m->r[2], v3_add(v3_scale(m->r[1], 0.8f), v3_scale(m->r[0], sx * 0.4f))), m->r[1], 0.18f);   /* antennae */
        for (int k = -1; k <= 1; k++)
            ball(at(base, m, sx * 0.36f, 0.05f + 0.03f * fmaxf(0, sinf(t * 10 + k * 2 + sx)), k * 0.18f), 0.05f, m, T_BLACK);
    }
}
static NOINL void draw_flurry(Vec3 base, const Mat3 *m, float t, float h) {
    /* a frost bat: a round lilac body, big ears of ice, wings of frost, little fangs */
    Vec3 c = at(base, m, 0, h + 0.1f * sinf(t * 5), 0);
    ball(c, 0.22f, m, T_LILAC);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(c, m, sx * 0.08f, 0.05f, 0.19f), 0.05f, m, T_WHITE);
        ball(at(c, m, sx * 0.08f, 0.05f, 0.23f), 0.025f, m, T_BLACK);
        spike_at(at(c, m, sx * 0.1f, 0.14f, 0), v3_add(m->r[1], v3_scale(m->r[0], sx * 0.45f)), m->r[2], 0.26f);
        /* bat wings: a fan of ice struts, flapping */
        float flap = 0.5f * sinf(t * 12);
        for (int q = 0; q < 3; q++) {
            Vec3 d = v3_add(v3_scale(m->r[0], sx), v3_add(v3_scale(m->r[1], 0.5f - 0.45f * q + flap), v3_scale(m->r[2], -0.15f * q)));
            spike_at(at(c, m, sx * 0.17f, 0.02f, -0.02f), d, m->r[2], 0.5f - 0.08f * q);
        }
        ball(at(c, m, sx * 0.3f, 0.02f + flap * 0.12f, -0.04f), 0.09f, m, T_LILAC);
    }
    Mat3 fm = *m;
    for (int k = -1; k <= 1; k += 2) toon_mesh(&fang_mesh, at(c, m, k * 0.05f, -0.07f, 0.2f), &fm, 0.5f);
}
static NOINL void draw_rollo(Vec3 base, const Mat3 *m, float t, int curled, float size) {
    /* a snow critter: curled up, a snowball with its ears tucked; uncurled, a fluffball with a face */
    if (curled) {
        Mat3 r = pitch_frame(m, t * 6);
        Vec3 c = at(base, m, 0, 0.5f * size, 0);
        ball(c, 0.5f * size, &r, T_WHITE);
        for (int k = 0; k < 6; k++) { float a = k * 1.047f; ball(at(c, &r, cosf(a) * 0.45f * size, sinf(a) * 0.45f * size, 0.1f * size), 0.12f * size, &r, T_WHITE); }
        ball(at(c, &r, 0.18f * size, 0.3f * size, 0.36f * size), 0.08f * size, &r, T_ICEGLOW);
        ball(at(c, &r, -0.18f * size, 0.3f * size, 0.36f * size), 0.08f * size, &r, T_ICEGLOW);
        return;
    }
    Vec3 c = at(base, m, 0, 0.42f, 0);
    ball(c, 0.42f, m, T_WHITE);
    for (int k = 0; k < 8; k++) { float a = k * 0.785f; ball(at(c, m, cosf(a) * 0.36f, sinf(a) * 0.36f, -0.1f), 0.13f, m, T_WHITE); }
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(c, m, sx * 0.14f, 0.1f, 0.36f), 0.08f, m, T_BLACK);
        ball(at(c, m, sx * 0.13f, 0.13f, 0.41f), 0.025f, m, T_WHITE);
        ball(at(c, m, sx * 0.25f, -0.04f, 0.33f), 0.06f, m, T_PINK);
        spike_at(at(c, m, sx * 0.2f, 0.32f, 0), v3_add(m->r[1], v3_scale(m->r[0], sx * 0.6f)), m->r[2], 0.3f);     /* blue ear tufts */
        ball(at(base, m, sx * 0.2f, 0.06f, 0.15f), 0.11f, m, T_WHITE);
    }
    ball(at(c, m, 0, -0.06f, 0.41f), 0.05f, m, T_NAVY);
}
static NOINL void draw_puffle(Vec3 base, const Mat3 *m, float t, int blowing) {
    /* a cloud sprite: a puff of cloud with a round face; blowing, its cheeks puff and a gust streams out */
    Vec3 c = at(base, m, 0, 1.3f + 0.1f * sinf(t * 2), 0);
    for (int k = 0; k < 7; k++) { float a = k * 0.898f; ball(at(c, m, cosf(a) * 0.3f, sinf(a) * 0.18f + 0.05f, -0.08f), 0.2f + 0.04f * (k & 1), m, T_WHITE); }
    ball(c, 0.3f, m, T_WHITE);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(c, m, sx * 0.1f, 0.06f, 0.26f), 0.045f, m, T_NAVY);
        ball(at(c, m, sx * 0.17f, -0.05f, 0.24f), blowing ? 0.09f : 0.05f, m, T_PINK);
    }
    ball(at(c, m, 0, -0.08f, 0.29f), blowing ? 0.06f : 0.03f, m, T_NAVY);
    if (blowing)
        for (int k = 0; k < 8; k++) {
            float u = fmodf(t * 1.5f + k * 0.125f, 1.0f);
            bb(at(c, m, 0.15f * sinf(k * 2.3f + t * 3), -0.1f - 0.4f * u, 0.4f + u * 2.2f), &sparkle_img, 0, 0, 0, 0, 0.1f + 0.08f * u, MOTE_BLEND_ADD);
        }
}
static NOINL void draw_bigsnowball(Vec3 base, const Mat3 *m, float t, float size) {
    Mat3 r = pitch_frame(m, t * 2.5f);
    Vec3 c = at(base, m, 0, size, 0);
    ball(c, size, &r, T_WHITE);
    for (int k = 0; k < 9; k++) { float a = k * 0.698f; ball(at(c, &r, cosf(a) * size * 0.9f, sinf(a) * size * 0.9f, ((k * 37) % 7 - 3) * 0.12f * size), 0.22f * size, &r, T_WHITE); }
}
static NOINL void draw_icicles(Vec3 base, const Mat3 *m, float t) {
    /* icicles under the tiers of a snowy pine, one dropping, its shadow growing below */
    toon_mesh(&trunk_mesh, base, m, 0.7f);
    for (int k = 0; k < 3; k++) {
        float y = 0.65f + 0.48f * k, rr = 0.62f - 0.15f * k;
        ball(at(base, m, 0, y, 0), rr, m, T_PINE);
        ball(at(base, m, 0.1f * rr, y + rr * 0.55f, 0.05f * rr), rr * 0.6f, m, T_WHITE);
        for (int q = 0; q < 6; q++) { float a = q * 1.047f + k; spike_at(at(base, m, cosf(a) * rr * 0.9f, y - rr * 0.3f, sinf(a) * rr * 0.9f), v3_scale(m->r[1], -1), m->r[2], 0.42f + 0.1f * (q & 1)); }
    }
    float ph = fmodf(t * 0.5f, 1.0f), h = 2.0f * (1 - ph * ph);
    spike_at(at(base, m, 0.9f, 0.1f + h, 0.3f), v3_scale(m->r[1], -1), m->r[2], 0.6f);
}
static NOINL void draw_aurora_beam(Vec3 c, Vec3 axis, float r, float t) {
    /* a wall of aurora light standing round the planet on a great circle that turns about `axis` */
    Mat3 f = frame_on(axis, v3(1, 0, 0));
    float spin = t * 0.5f;
    for (int k = 0; k < 48; k++) {
        float a0 = spin + k * 0.1309f, a1 = a0 + 0.1309f;
        Vec3 d0 = v3_add(v3_scale(f.r[0], cosf(a0)), v3_scale(f.r[2], sinf(a0))), d1 = v3_add(v3_scale(f.r[0], cosf(a1)), v3_scale(f.r[2], sinf(a1)));
        for (int h = 0; h < 10; h++) {
            float hh = 0.08f + 0.09f * h + 0.05f * sinf(a0 * 3 + t * 2 + h);
            uint16_t col = mix565(MOTE_RGB565(110, 255, 190), MOTE_RGB565(255, 150, 230), h / 9.0f);
            mote->scene_add_line(v3_add(c, v3_scale(d0, r + hh)), v3_add(c, v3_scale(d1, r + hh)), col);
        }
    }
}
static NOINL void draw_thinice(Vec3 base, const Mat3 *m, float t) {
    /* a sheet of thin ice: pale, cracked in a star */
    for (int k = 0; k < 7; k++) {
        float a = k * 0.8976f + 0.2f;
        Vec3 p0 = at(base, m, 0, 0.02f, 0), p1 = at(base, m, cosf(a) * 0.7f, 0.02f, sinf(a) * 0.7f);
        mote->scene_add_line(p0, p1, MOTE_RGB565(255, 255, 255));
        mote->scene_add_line(p1, at(base, m, cosf(a + 0.3f) * 0.95f, 0.02f, sinf(a + 0.3f) * 0.95f), MOTE_RGB565(220, 240, 255));
    }
    (void)t;
}
/* ================================================================ Ember Isles' baddies and hazards (models) */
/* ---- fire, the way modern stylised games make it (a "noise erosion" flame shader, done here in
 * software on a tiny texture): two layers of noise scroll upward at different speeds, the first
 * bending the second; a flame-shaped mask (wide at the base, tapering to a point) is cut out of
 * it; the result steps through a crisp colour ramp (dark red > red > orange > gold > white-hot), so
 * where the noise dips below the mask the edges erode into licking tongues. Four flames side by
 * side, 16 x 32 each, every one scrolling at its own speed; ~2000 pixels a frame of integer table
 * look-ups. The texture's pixels are palette indices, so there's nothing to convert. */
#define FIRE_W 64
#define FIRE_H 32
#define FIRE_SLOT 16
static uint8_t s_fheat[FIRE_W * FIRE_H];
static uint16_t s_fpal[8];
static MoteImage s_fire_img = { 0, FIRE_W, FIRE_H, 0xF81F, 0, 2, s_fheat, s_fpal };
static uint8_t s_fnoise[32 * 32];                     /* tileable value noise, 0..255 */
static uint8_t s_fmask[FIRE_SLOT * FIRE_H];           /* the flame's shape, 0..255 */
static void fire_init(void) {
    static const uint8_t P[8][3] = { {0,0,0}, {150,22,24}, {214,44,26}, {250,98,30}, {255,152,44}, {255,206,84}, {255,240,170}, {255,255,240} };
    for (int i = 0; i < 8; i++) s_fpal[i] = i == 0 ? 0xF81F : MOTE_RGB565(P[i][0], P[i][1], P[i][2]);
    /* value noise: random lattice at 8x8, smoothly interpolated to 32x32, wrapping */
    uint8_t lat[8 * 8]; uint32_t r = 0x2545F491u;
    for (int i = 0; i < 64; i++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; lat[i] = (uint8_t)(r >> 24); }
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        int gx = x / 4, gy = y / 4; float fx = (x % 4) / 4.0f, fy = (y % 4) / 4.0f;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        float a = lat[(gy & 7) * 8 + (gx & 7)], b = lat[(gy & 7) * 8 + ((gx + 1) & 7)];
        float c = lat[((gy + 1) & 7) * 8 + (gx & 7)], d = lat[((gy + 1) & 7) * 8 + ((gx + 1) & 7)];
        s_fnoise[y * 32 + x] = (uint8_t)((a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy);
    }
    /* the flame's shape: a teardrop, a round bulb at the bottom (no flat base) drawing up into a
     * point; hottest low in the bulb */
    for (int y = 0; y < FIRE_H; y++) for (int x = 0; x < FIRE_SLOT; x++) {
        float v = 1.0f - (y + 0.5f) / FIRE_H;                 /* 0 at the bottom, 1 at the top */
        float u = ((x + 0.5f) / FIRE_SLOT - 0.5f);            /* -0.5..0.5 across */
        const float bc = 0.28f, br = 0.24f;                   /* the bulb's centre and radius */
        float r = v < bc ? sqrtf(fmaxf(0, br * br - (v - bc) * (v - bc) * 0.9f)) * 1.75f
                         : br * 1.75f * powf(fmaxf(0, 1.0f - (v - bc) / (1.0f - bc)), 1.3f);
        float m = r > 0.01f ? 1.0f - fabsf(u) / r : 0;
        m = m < 0 ? 0 : m;
        float hot = 1.02f - 0.5f * fabsf(v - bc) / (1.0f - bc);
        s_fmask[y * FIRE_SLOT + x] = (uint8_t)(255 * fminf(1.0f, powf(m, 0.4f) * hot));
    }
}
#define FBALL 16
static uint8_t s_fball[FBALL * FBALL];
static MoteImage s_fball_img = { 0, FBALL, FBALL, 0xF81F, 0, 2, s_fball, s_fpal };
static NOINL void fire_step(void) {
    int t = (int)(s_t * 60);
    /* the fireball: a round mask, eroded by noise flowing outward and round */
    for (int y = 0; y < FBALL; y++) for (int x = 0; x < FBALL; x++) {
        int dx = 2 * x - FBALL + 1, dy = 2 * y - FBALL + 1;
        int r2 = dx * dx + dy * dy;                          /* up to ~450 */
        int m = 255 - r2 * 255 / 225; if (m < 0) m = 0;
        int n1 = s_fnoise[((y + t / 2) & 31) * 32 + ((x * 2 + t / 3) & 31)], n2 = s_fnoise[((y * 2 - t / 2) & 31) * 32 + ((x - t / 4 + (n1 >> 5)) & 31)];
        int h = m + 60 - ((255 - ((n1 + n2) >> 1)) * 3 >> 2);
        if (m == 0 && h < 42) h = 0;
        s_fball[y * FBALL + x] = (uint8_t)(h < 42 ? 0 : h < 72 ? 1 : h < 100 ? 2 : h < 140 ? 3 : h < 175 ? 4 : h < 205 ? 5 : h < 232 ? 6 : 7);
    }
    for (int sl = 0; sl < 4; sl++) {
        int s1 = t * (2 + sl) / 3, s2 = t * (4 + sl) / 3, ox = sl * 9;
        for (int y = 0; y < FIRE_H; y++) {
            const uint8_t *mrow = s_fmask + y * FIRE_SLOT;
            uint8_t *out = s_fheat + y * FIRE_W + sl * FIRE_SLOT;
            for (int x = 0; x < FIRE_SLOT; x++) {
                int m = mrow[x];
                if (!m) { out[x] = 0; continue; }
                int n1 = s_fnoise[(((y + s1) >> 0) & 31) * 32 + ((x * 2 + ox) & 31)];
                int n2 = s_fnoise[(((y * 2 + s2) >> 1) & 31) * 32 + ((x + ox + (n1 >> 5)) & 31)];
                int h = m - ((255 - ((n1 + n2) >> 1)) * 3 >> 2) + 40;    /* the mask, eroded by the noise */
                out[x] = (uint8_t)(h < 42 ? 0 : h < 72 ? 1 : h < 100 ? 2 : h < 140 ? 3 : h < 175 ? 4 : h < 205 ? 5 : h < 232 ? 6 : 7);
            }
        }
    }
}
static void flame_at(Vec3 p, float h, float t) {          /* a flame, h tall (t picks which of the four) */
    int slot = ((int)(fabsf(t) * 7.0f)) & 3;
    bb(v3_add(p, v3_scale(v3_sub(s_cam, p), 0.02f)), &glow_img, 0, 0, 0, 0, h * 1.1f, MOTE_BLEND_ADD);   /* its glow */
    bb(p, &s_fire_img, slot * FIRE_SLOT, 0, FIRE_SLOT, FIRE_H, h, MOTE_BLEND_NONE);
}
/* ---- particles: embers, sparks, smoke. Each goes white-hot > gold > orange > red > dark > smoke
 * over its life and drifts up */
#define NPART 56
static struct { int pl; Vec3 p, v; float t, life, sz; } s_part[NPART];
static int s_partn;
static void part_emit(int pl, Vec3 p, Vec3 v, float life, float sz) {
    int i = s_partn++ % NPART;
    s_part[i].pl = pl; s_part[i].p = p; s_part[i].v = v; s_part[i].t = 0; s_part[i].life = life; s_part[i].sz = sz;
}
static NOINL void parts_update(float dt) {
    for (int i = 0; i < NPART; i++) {
        if (s_part[i].life <= 0) continue;
        s_part[i].t += dt;
        if (s_part[i].t >= s_part[i].life) { s_part[i].life = 0; continue; }
        Vec3 up = v3_norm(v3_sub(s_part[i].p, PL[s_part[i].pl].c));
        s_part[i].v = v3_add(v3_scale(s_part[i].v, 1.0f - 2.0f * dt), v3_scale(up, 2.5f * dt));   /* drag, and heat rising */
        s_part[i].p = v3_add(s_part[i].p, v3_scale(s_part[i].v, dt));
    }
}
static NOINL void parts_draw(void) {
    for (int i = 0; i < NPART; i++) {
        if (s_part[i].life <= 0 || s_part[i].pl != s_cur_pl || behind_cam(s_part[i].p)) continue;
        float u = s_part[i].t / s_part[i].life;
        int fr = (int)(u * 6); if (fr > 5) fr = 5;
        if (fr == 5 && s_part[i].sz < 0.34f) continue;       /* small sparks just go out */
        bb(s_part[i].p, &embers_img, fr * 8, 0, 8, 8, s_part[i].sz * (fr == 5 ? 1.6f : 1.0f - 0.35f * u), MOTE_BLEND_NONE);
    }
}
static void fireball_at(int pl, Vec3 p, Vec3 vel, float sz, float t) {
    /* a fireball: a hot core, shedding embers behind it as it flies */
    bb(p, &glow_img, 0, 0, 0, 0, sz * 2.2f, MOTE_BLEND_ADD);
    bb(p, &s_fball_img, 0, 0, FBALL, FBALL, sz, MOTE_BLEND_NONE);
    uint32_t h = hash32((uint32_t)(t * 1000) + (uint32_t)(p.x * 100));
    Vec3 j = v3(((h & 255) / 255.0f - 0.5f) * 0.6f, (((h >> 8) & 255) / 255.0f - 0.5f) * 0.6f, (((h >> 16) & 255) / 255.0f - 0.5f) * 0.6f);
    part_emit(pl, v3_sub(p, v3_scale(vel, 0.03f)), v3_add(v3_scale(vel, 0.15f), j), 0.45f, sz * 0.55f);
}
static NOINL void draw_cinderbug(Vec3 base, const Mat3 *m, float t, int doused) {
    /* a charcoal beetle, glowing cracks in its shell, flames burning on its back (doused: smoke) */
    ball(at(base, m, 0, 0.3f, -0.05f), 0.4f, m, T_CINDER);
    Vec3 hd = at(base, m, 0, 0.24f, 0.38f);
    ball(hd, 0.21f, m, T_CINDERHEAD);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int k = -1; k <= 1; k++) ball(at(base, m, sx * 0.38f, 0.05f + 0.03f * fmaxf(0, sinf(t * 10 + k * 2 + sx)), k * 0.2f), 0.05f, m, T_BLACK);
    }
    if (!doused) { flame_at(at(base, m, -0.1f, 0.95f, -0.08f), 0.8f, t); flame_at(at(base, m, 0.14f, 0.85f, 0.05f), 0.6f, t + 0.3f); }
    else if (((int)(t * 3)) & 1) bb(at(base, m, 0, 0.85f, 0), &smoke_img, 0, 0, 0, 0, 0.4f, MOTE_BLEND_NONE);
}
static NOINL void draw_spitter(Vec3 base, const Mat3 *m, float t, float puff) {
    /* a red salamander: head, a wriggling body and a tapering tail, gold spots; cheeks puff to spit */
    for (int k = 0; k < 6; k++) {
        float z = 0.25f - k * 0.22f, w = 0.12f * sinf(t * 6 - k * 0.9f);
        ball(at(base, m, w, 0.2f - k * 0.015f, z), 0.2f - k * 0.025f, m, T_SPITSKIN);
    }
    Vec3 hd = at(base, m, 0, 0.32f, 0.5f);
    ball(hd, 0.26f, m, T_SPITHEAD);
    for (int sx = -1; sx <= 1; sx += 2) {
        if (puff > 0.05f) ball(at(hd, m, sx * (0.17f + 0.06f * puff), -0.04f, 0.1f), 0.05f + 0.09f * puff, m, T_ORANGE);
        for (int k = 0; k < 2; k++) ball(at(base, m, sx * 0.2f, 0.06f, 0.25f - k * 0.5f), 0.07f, m, T_APPLE);
    }
    if (puff > 0.5f) { ball(at(hd, m, 0, -0.02f, 0.3f), 0.12f, m, T_MAGMA); flame_at(at(hd, m, 0, 0.1f, 0.35f), 0.4f, t); }
}
static NOINL void draw_flicker(Vec3 base, const Mat3 *m, float t) {
    /* a living flame: a big flickering flame with a face, an ember at its foot */
    Vec3 c = at(base, m, 0.15f * sinf(t * 3), 0.1f + 0.08f * sinf(t * 5), 0);
    flame_at(at(c, m, 0, 0.55f, 0), 1.2f, t);                 /* a living flame: real fire, with eyes */
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(c, m, sx * 0.08f, 0.45f, 0.12f), 0.055f, m, T_WHITE);
        ball(at(c, m, sx * 0.08f, 0.45f, 0.16f), 0.03f, m, T_BLACK);
    }
}
static NOINL void draw_magmite(Vec3 base, const Mat3 *m, float t, int hiding) {
    /* a rock crab: a shell of magma rock; peeking out, its eyes on stalks and its claws show */
    toon_model(&magmarock_a, at(base, m, 0, hiding ? -0.15f : 0.05f, 0), m, 0.9f);
    if (hiding) return;
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(base, m, sx * 0.12f, 0.75f, 0.32f), 0.07f, m, T_MAGMA);
        ball(at(base, m, sx * 0.12f, 0.62f, 0.3f), 0.03f, m, T_BLACK);
        Vec3 cl = at(base, m, sx * 0.42f, 0.2f + 0.05f * sinf(t * 4 + sx), 0.42f);
        ball(cl, 0.13f, m, T_APPLE); ball(at(cl, m, sx * 0.06f, 0.08f, 0.08f), 0.08f, m, T_APPLE);
        for (int k = -1; k <= 1; k++) ball(at(base, m, sx * 0.45f, 0.04f, k * 0.18f), 0.05f, m, T_BLACK);
    }
}
static NOINL void draw_fizzle(Vec3 base, const Mat3 *m, float t, int lit) {
    /* a grumpy lump of coal with a fuse burning on top; lit, it glows red and swells */
    float sw = lit ? 1.0f + 0.12f * fabsf(sinf(t * 14)) : 1.0f;
    Vec3 c = at(base, m, 0, 0.36f * sw, 0);
    ball(c, 0.36f * sw, m, T_COAL);
    if (lit) { bb(c, &glow_img, 0, 0, 0, 0, 1.4f + 0.4f * sinf(t * 14), MOTE_BLEND_ADD);
               if (((int)(t * 20)) % 3 == 0) part_emit(s_cur_pl, at(c, m, 0, 0.55f, 0), v3(sinf(t * 7) * 2, 2.5f, cosf(t * 5) * 2), 0.5f, 0.12f); }
    for (int sx = -1; sx <= 1; sx += 2) ball(at(base, m, sx * 0.17f, 0.05f, 0.08f), 0.09f, m, T_CRUST);
    ball(at(c, m, 0, 0.38f, 0), 0.04f, m, T_BROWN);
    flame_at(at(c, m, 0, 0.56f, 0), lit ? 0.45f : 0.25f, t);
}
static void fireball_at(int pl, Vec3 p, Vec3 vel, float sz, float t);
static NOINL void draw_fireball(Vec3 p, float t) {               /* (the viewer's) a fireball */
    fireball_at(s_cur_pl, p, v3(0, -3, 0), 0.6f, t);
}
static NOINL void draw_snowmon(Vec3 base, const Mat3 *m, float t, float wind) {
    float breathe = 0.03f * sinf(t * 1.8f);
    Mat3 bm = *m; bm.r[1] = v3_scale(m->r[1], 1.0f + breathe);
    toon_model(&snow_monster, base, &bm, 1.0f);
    toon_mesh(&snowmon_legs_mesh, base, m, 1.0f);
    /* ice shards growing all over it: big along the back and shoulders, smaller round the sides */
    static const float SH[][4] = {         /* height, angle round (0 = front), length, tilt up */
        { 3.15f, 3.14f, 1.0f, 0.9f }, { 2.9f, 2.7f, 1.05f, 0.7f }, { 2.9f, -2.7f, 1.05f, 0.7f }, { 2.6f, 3.14f, 1.1f, 0.4f },
        { 2.55f, 2.3f, 0.9f, 0.5f }, { 2.55f, -2.3f, 0.9f, 0.5f }, { 2.2f, 2.85f, 0.85f, 0.3f }, { 2.2f, -2.85f, 0.85f, 0.3f },
        { 1.8f, 3.14f, 0.7f, 0.1f }, { 1.7f, 2.4f, 0.6f, 0.1f }, { 1.7f, -2.4f, 0.6f, 0.1f },
        { 3.0f, 1.6f, 0.9f, 1.2f }, { 3.0f, -1.6f, 0.9f, 1.2f }, { 2.85f, 2.05f, 0.8f, 1.0f }, { 2.85f, -2.05f, 0.8f, 1.0f },
        { 3.18f, 0.9f, 0.6f, 1.4f }, { 3.18f, -0.9f, 0.6f, 1.4f }, { 3.22f, 0.3f, 0.5f, 1.6f }, { 3.22f, -0.3f, 0.5f, 1.6f },
        { 2.3f, 1.5f, 0.45f, 0.2f }, { 2.3f, -1.5f, 0.45f, 0.2f }, { 1.6f, 1.3f, 0.4f, 0.0f }, { 1.6f, -1.3f, 0.4f, 0.0f },
        { 1.3f, 1.9f, 0.45f, 0.0f }, { 1.3f, -1.9f, 0.45f, 0.0f },
    };
    for (unsigned k = 0; k < sizeof SH / sizeof SH[0]; k++) {
        Vec3 p, n;
        snowmon_surface(SH[k][0], SH[k][1], &p, &n);
        n = v3_norm(v3_add(n, v3(0, SH[k][3], 0)));
        Vec3 wp = at(base, m, p.x * 0.96f, p.y * (1 + breathe), p.z * 0.96f);
        Vec3 wd = v3_add(v3_add(v3_scale(m->r[0], n.x), v3_scale(m->r[1], n.y)), v3_scale(m->r[2], n.z));
        spike_at(wp, wd, m->r[2], SH[k][2]);
    }
    /* the mouth, carved into its face like a jack-o'-lantern's grin: the upper lip with its icicle
     * teeth, and the jaw below, which drops to open it: wider as it winds up, a roar as it throws */
    float gape = 0.12f + 0.04f * sinf(t * 2.2f) + 0.3f * fabsf(wind);
    Mat3 fm = pitch_frame(m, -0.22f);
    Vec3 mc = at(base, m, 0, 2.5f, 1.56f);
    toon_model(&snowmon_lip, mc, &fm, 1.25f);
    Mat3 jm = fm;                                              /* the jaw slides straight down */
    toon_model(&snowmon_jawlow, v3_sub(mc, v3_scale(fm.r[1], gape * 0.55f)), &jm, 1.25f);
    /* glowing eyes deep under the brow */
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(base, m, sx * 0.34f, 3.0f, 1.66f), 0.14f, m, T_ICEGLOW);
        spike_at(at(base, m, sx * 0.12f, 3.14f, 1.64f), v3_add(v3_scale(m->r[0], sx), v3_add(v3_scale(m->r[1], 0.45f), v3_scale(m->r[2], 0.3f))), m->r[2], 0.5f);   /* a brow of ice */
    }
    /* the arms: reaching forward, hands spread into claws of ice; the right swings up to throw */
    for (int sx = -1; sx <= 1; sx += 2) {
        float w = sx > 0 ? wind : 0;
        Mat3 am = roll_frame(m, -sx * (0.35f + 0.04f * sinf(t * 1.5f + sx)));
        float a = w > 0 ? 0.6f + w * 2.4f : 0.6f + w * 0.9f;           /* forward-reaching .. raised overhead */
        am = pitch_frame(&am, a + 0.08f * sinf(t * 1.3f + sx));
        Vec3 sh = at(base, m, sx * 1.15f, 2.5f, 0.45f);
        toon_mesh(&snowmon_arm_mesh, sh, &am, 0.95f);
        spike_at(at(sh, &am, sx * 0.25f, -1.1f, -0.25f), v3_add(v3_scale(am.r[2], -1), v3_scale(am.r[0], sx * 0.5f)), am.r[1], 0.6f);
        spike_at(at(sh, &am, sx * 0.3f, -0.5f, -0.1f), v3_add(v3_scale(am.r[2], -0.5f), v3_add(v3_scale(am.r[0], sx), v3_scale(am.r[1], 0.4f))), am.r[1], 0.5f);
        /* the claws: four long shards fanning out of the hand */
        Vec3 hand = at(sh, &am, 0, -2.35f, 0.2f);
        for (int c = 0; c < 4; c++) {
            float f = (c - 1.5f) * 0.38f;
            Vec3 cd = v3_add(v3_scale(am.r[1], -1), v3_add(v3_scale(am.r[0], sx * f), v3_scale(am.r[2], 0.55f)));
            spike_at(at(hand, &am, sx * f * 0.3f, -0.2f, 0.15f), cd, am.r[2], 0.75f + 0.15f * (c == 1 || c == 2));
        }
        spike_at(at(hand, &am, -sx * 0.3f, 0, 0.2f), v3_add(v3_scale(am.r[0], -sx), v3_scale(am.r[2], 0.6f)), am.r[1], 0.5f);   /* a thumb */
        if (sx > 0 && w > 0.05f) ball(at(hand, &am, 0, -0.2f, 0.45f), 0.45f, &am, T_WHITE);   /* the snowball in its grip */
        /* crystals round each foot */
        for (int c = 0; c < 3; c++) {
            float aa = (c - 1) * 0.7f;
            spike_at(at(base, m, sx * 0.72f + sinf(aa) * 0.5f, 0.1f, 0.15f + cosf(aa) * 0.5f), v3_add(m->r[1], v3_add(v3_scale(m->r[0], sinf(aa) * 0.8f), v3_scale(m->r[2], cosf(aa) * 0.8f))), m->r[2], 0.45f);
        }
    }
}
/* ---- Frost Drift's boss, the snowball thrower (design candidates v = 0 A ice snowman, 1 B yeti,
 * 2 C frost golem). wind 0..1 raises the throwing arm with a snowball in its hand. */
static void sb_arm(Vec3 sh, const Mat3 *m, float side, float wind, float len, float r, int tex, int hand, Vec3 *tip) {
    /* an arm from the shoulder: hanging out to the side, or raised up and back to throw */
    float a = 0.9f - wind * 2.6f;                               /* down-and-out .. up-and-back */
    Vec3 dir = v3_norm(v3_add(v3_add(v3_scale(m->r[0], side * cosf(0.6f) * (1 - wind * 0.6f)), v3_scale(m->r[1], -cosf(a))), v3_scale(m->r[2], -sinf(a) * 0.6f * wind)));
    for (int k = 1; k <= 4; k++) ball(v3_add(sh, v3_scale(dir, len * k / 4.0f)), r * (1 - 0.1f * k), m, tex);
    *tip = v3_add(sh, v3_scale(dir, len + r * 0.6f));
    if (hand >= 0) ball(*tip, r * 1.1f, m, hand);
}
static NOINL void draw_snowboss(int v, Vec3 base, const Mat3 *m, float t, float wind) {
    Vec3 tip;
    if (v == 0) {
        /* A: an ice snowman: three snowballs, coal eyes and smile, an icicle nose, a pink scarf,
         * a crown of ice, twig arms */
        float bob = 0.04f * sinf(t * 2);
        ball(at(base, m, 0, 0.9f, 0), 1.0f, m, T_WHITE);
        ball(at(base, m, 0, 2.25f + bob, 0), 0.75f, m, T_WHITE);
        Vec3 hd = at(base, m, 0, 3.25f + bob, 0.05f);
        ball(hd, 0.56f, m, T_WHITE);
        for (int sx = -1; sx <= 1; sx += 2) {
            ball(at(hd, m, sx * 0.2f, 0.12f, 0.5f), 0.08f, m, T_BLACK);
            ball(at(hd, m, sx * 0.34f, -0.08f, 0.42f), 0.08f, m, T_PINK);
        }
        for (int k = -2; k <= 2; k++) ball(at(hd, m, k * 0.09f, -0.22f + 0.012f * k * k * 4, 0.5f), 0.04f, m, T_BLACK);
        Mat3 nm = frame_on(m->r[2], m->r[1]);
        toon_model(&crystal_c, at(hd, m, 0, -0.02f, 0.48f), &nm, 0.42f);            /* the icicle nose */
        for (int k = 0; k < 12; k++) { float a = k * 0.5236f; ball(at(base, m, cosf(a) * 0.62f, 2.82f + bob, sinf(a) * 0.62f), 0.15f, m, T_PINK); }
        ball(at(base, m, 0.5f, 2.6f + bob, 0.55f), 0.14f, m, T_PINK);
        for (int k = 0; k < 3; k++) ball(at(base, m, 0, 2.55f - k * 0.3f + bob, 0.72f - k * 0.02f), 0.07f, m, T_BLACK);
        for (int k = 0; k < 5; k++) {
            float a = (k - 2) * 0.45f;
            Mat3 cm = frame_on(v3_norm(v3_add(m->r[1], v3_scale(v3_add(v3_scale(m->r[0], sinf(a)), v3_scale(m->r[2], -0.2f)), 0.4f))), m->r[2]);
            toon_model(&crystal_c, at(hd, m, sinf(a) * 0.32f, 0.38f, cosf(a) * 0.1f), &cm, 0.45f + 0.15f * (k == 2));
        }
        sb_arm(at(base, m, -0.7f, 2.4f + bob, 0), m, -1, 0, 1.0f, 0.08f, T_BROWN, -1, &tip);
        sb_arm(at(base, m, 0.7f, 2.4f + bob, 0), m, 1, wind, 1.0f, 0.08f, T_BROWN, -1, &tip);
        if (wind > 0.05f) ball(tip, 0.3f, m, T_WHITE);
    } else if (v == 1) {
        /* B: a yeti: one huge round fluffy body, big eyes, a wide mouth with two teeth, ice horns,
         * big soft arms and feet */
        float bob = 0.06f * sinf(t * 2.4f);
        Vec3 bd = at(base, m, 0, 1.55f + bob, 0);
        ball(bd, 1.45f, m, T_WHITE);
        for (int k = 0; k < 14; k++) { float a = k * 0.4488f; ball(at(bd, m, cosf(a) * 1.3f, sinf(a) * 1.3f * 0.9f, -0.25f), 0.3f, m, T_WHITE); }   /* fluff round the edge */
        ball(at(bd, m, 0, -0.25f, 0.55f), 0.95f, m, T_CREAM);                       /* the tummy */
        for (int sx = -1; sx <= 1; sx += 2) {
            ball(at(bd, m, sx * 0.42f, 0.55f, 1.12f), 0.3f, m, T_WHITE);
            ball(at(bd, m, sx * 0.4f, 0.55f, 1.38f), 0.14f, m, T_BLACK);
            ball(at(bd, m, sx * 0.36f, 0.62f, 1.5f), 0.05f, m, T_WHITE);
            Mat3 hm = frame_on(v3_norm(v3_add(m->r[1], v3_scale(m->r[0], sx * 0.6f))), m->r[2]);
            toon_model(&crystal_c, at(bd, m, sx * 0.75f, 1.05f, 0.1f), &hm, 0.7f);     /* ice horns */
            ball(at(base, m, sx * 0.65f, 0.15f, 0.35f), 0.4f, m, T_WHITE);              /* feet */
        }
        ball(at(bd, m, 0, 0.05f, 1.32f), 0.32f, m, T_THROAT);                           /* the mouth */
        for (int sx = -1; sx <= 1; sx += 2) ball(at(bd, m, sx * 0.1f, 0.25f, 1.48f), 0.08f, m, T_WHITE);
        sb_arm(at(bd, m, -1.25f, 0.1f, 0.1f), m, -1, 0, 1.1f, 0.38f, T_WHITE, -1, &tip);
        sb_arm(at(bd, m, 1.25f, 0.1f, 0.1f), m, 1, wind, 1.1f, 0.38f, T_WHITE, -1, &tip);
        if (wind > 0.05f) ball(tip, 0.32f, m, T_WHITE);
    } else {
        /* C: a frost golem: chunks of glacier ice, glowing eyes, crystals growing from its shoulders */
        float bob = 0.03f * sinf(t * 1.6f);
        for (int sx = -1; sx <= 1; sx += 2) ball(at(base, m, sx * 0.5f, 0.45f, 0), 0.45f, m, T_ICEDEEP);
        ball(at(base, m, 0, 1.65f + bob, 0), 1.05f, m, T_ICE);
        Vec3 hd = at(base, m, 0, 2.95f + bob, 0.15f);
        ball(hd, 0.55f, m, T_ICE);
        for (int sx = -1; sx <= 1; sx += 2) {
            ball(at(hd, m, sx * 0.2f, 0.05f, 0.47f), 0.11f, m, T_ICEGLOW);
            for (int k = 0; k < 3; k++) {
                float a = k * 0.6f - 0.6f;
                Mat3 cm = frame_on(v3_norm(v3_add(m->r[1], v3_add(v3_scale(m->r[0], sx * (0.6f + 0.3f * k)), v3_scale(m->r[2], a)))), m->r[2]);
                toon_model(&crystal_c, at(base, m, sx * (0.8f + 0.1f * k), 2.35f + bob, -0.3f + 0.25f * k), &cm, 0.8f - 0.15f * k);
            }
        }
        ball(at(hd, m, 0, -0.25f, 0.42f), 0.12f, m, T_ICEDEEP);                          /* a grim little mouth */
        sb_arm(at(base, m, -1.0f, 2.1f + bob, 0), m, -1, 0, 1.3f, 0.36f, T_ICE, T_ICEDEEP, &tip);
        sb_arm(at(base, m, 1.0f, 2.1f + bob, 0), m, 1, wind, 1.3f, 0.36f, T_ICE, T_ICEDEEP, &tip);
        if (wind > 0.05f) ball(v3_add(tip, v3_scale(m->r[1], 0.3f)), 0.32f, m, T_WHITE);
    }
}
/* ---- tree designs (candidates) */
static void tree_style(int st, Vec3 base, const Mat3 *m, float s, float t) {
    if (st == 4) {                                   /* E topiary: three stacked balls, tapering */
        Mat3 tm = *m; tm.r[1] = v3_scale(m->r[1], 0.6f);
        if (s_tree_near) toon_mesh(&trunk2_mesh, base, &tm, s); else toon_mesh(&trunk_mesh, base, &tm, s * 1.4f);
        ball(at(base, m, 0, 1.05f * s, 0), 0.72f * s, m, T_PINE);
        ball(at(base, m, 0, 1.7f * s, 0), 0.54f * s, m, T_PINE);
        ball(at(base, m, 0, 2.2f * s, 0), 0.36f * s, m, T_PINE);
        return;
    }
    if (s_tree_near) toon_mesh(&trunk2_mesh, base, m, s); else toon_mesh(&trunk_mesh, base, m, s * 1.4f);
    if (st == 0 || st == 3) {                        /* A round oak / D apple tree: a leafy, lumpy round crown */
        float cy = 1.95f * s;
        ball(at(base, m, 0, cy, 0), 0.74f * s, m, T_LEAF);
        /* a ring of bulges round the middle, two on top: a lumpy, leafy outline */
        static const float BU[8][4] = { { 0.0f, 0.05f, 0, 0.44f }, { 1.26f, -0.12f, 0, 0.4f }, { 2.51f, 0.1f, 0, 0.42f }, { 3.77f, -0.08f, 0, 0.4f },
                                        { 5.03f, 0.12f, 0, 0.43f }, { 0.6f, 0.55f, 1, 0.38f }, { 3.4f, 0.6f, 1, 0.36f }, { 2.0f, -0.42f, 0, 0.34f } };
        for (int i = 0; i < 8; i++) {
            float a = BU[i][0], rr = BU[i][2] ? 0.36f : 0.62f;
            Vec3 c = at(base, m, cosf(a) * rr * s, cy + BU[i][1] * s, sinf(a) * rr * s);
            ball(c, BU[i][3] * s, m, T_LEAF);
            if (st == 3 && i < 7) {
                /* an apple nestled in each bulge, just peeping out */
                Vec3 out = v3_norm(v3_sub(c, at(base, m, 0, cy, 0)));
                Mat3 o2 = frame_on(out, m->r[1]);
                ball(at(c, &o2, 0.12f * s, 0.3f * s, 0.12f * s), 0.11f * s, m, T_APPLE);
            }
        }
        if (st == 3) {                               /* and two fallen on the grass */
            ball(at(base, m, 0.55f * s, 0.07f, 0.35f * s), 0.1f * s, m, T_APPLE);
            ball(at(base, m, -0.45f * s, 0.07f, 0.5f * s), 0.1f * s, m, T_APPLE);
        }
        return;
    }
    /* B cloud / C blossom: five balls in a soft cloud */
    int tx = st == 2 ? T_BLOSS : T_LEAF;
    ball(at(base, m, 0, 1.95f * s, 0), 0.72f * s, m, tx);
    ball(at(base, m, 0.58f * s, 1.65f * s, 0.12f * s), 0.52f * s, m, tx);
    ball(at(base, m, -0.58f * s, 1.68f * s, -0.08f * s), 0.54f * s, m, tx);
    ball(at(base, m, 0.05f * s, 1.62f * s, 0.55f * s), 0.5f * s, m, tx);
    ball(at(base, m, -0.05f * s, 1.66f * s, -0.55f * s), 0.5f * s, m, tx);
    ball(at(base, m, 0.18f * s, 2.45f * s, 0.05f * s), 0.42f * s, m, tx);
    if (st == 2)                                     /* petals drifting down */
        for (int i = 0; i < 5; i++) {
            float ph = fmodf(t * 0.25f + i * 0.2f, 1.0f);
            float a = i * 1.7f + t * 0.8f;
            ball(at(base, m, (0.5f + 0.3f * i / 5.0f) * cosf(a) * s, (1.5f - 1.4f * ph) * s, (0.5f + 0.2f * i / 5.0f) * sinf(a) * s), 0.045f * s, m, T_PETAL);
        }
}
static int s_treeview = -1;

typedef void (*DrawFn)(Vec3, const Mat3 *, float);
static const struct { const char *name; DrawFn fn; } THINGS[] = {
    { "BUMBLE", draw_bumble }, { "CLUNK", draw_clunk }, { "SNAPPER", draw_snapper }, { "SHELLBY", draw_shellby },
    { "POP", draw_pop }, { "BURR", draw_burr }, { "THISTLES", draw_thistles }, { "SPRINKLER", draw_sprinkler }, { "ACORNS", draw_acorn } };
#define NTHING (int)(sizeof THINGS / sizeof THINGS[0])
static int s_lineup = -1;
/* the sheet of baddies: one on the start planet, a couple of steps from Nova,
 * turned three-quarters to a camera close in */
static void lineup_place(Vec3 *tp, Vec3 *tup, Mat3 *tm) {
    Vec3 up = v3_norm(v3(0, 1, 0.42f));
    Mat3 m0 = frame_on(up, v3(0, -0.3f, -1));
    *tp = on_planet(0, v3_norm(v3_sub(at(on_planet(0, up, 0), &m0, 1.0f, 0, 0.6f), PL[0].c)), 0);
    *tup = v3_norm(v3_sub(*tp, PL[0].c));
    *tm = frame_on(*tup, v3_add(v3_scale(m0.r[2], -1), v3_scale(m0.r[0], -0.6f)));
}

/* ================================================================ the planets, traced */
/* the planets and toadstool caps, traced for the rows [by0, by1): called from the
 * background pass, on both cores (each its own band), after the depth is cleared and
 * before any geometry, writing colour AND depth, so the scene then hides behind a
 * planet exactly where it should */
/* each planet's ground, already shaded: its palette colours by 16 steps of light. Built when the
 * galaxy on show changes (its light does), before any band is traced */
static uint16_t s_lut[NPL][16][16];
static NOINL void lut_build(void) {
    for (int k = 0; k < NPL; k++)
        for (int a = 0; a < s_npal[k]; a++) for (int b2 = 0; b2 < 16; b2++) s_lut[k][a][b2] = shade(PL[k].tex->palette[a], (b2 + 0.5f) / 16.0f, 0, 1.0f);
}
static void trace_band(uint16_t *fb, int by0, int by1) {
    uint16_t *depth = mote->depth_buffer ? (uint16_t *)mote->depth_buffer() : 0;
    if (!depth) return;
    const float f = 64.0f / tanf(s_fov * 0.5f * 3.14159265f / 180.0f);     /* fov 60 */
    const float K = 65535.0f * NEAR;
    /* far planets first, so a near one is laid over them */
    int order[NPL]; float dist[NPL];
    for (int k = 0; k < NPL; k++) { order[k] = k; dist[k] = v3_len(v3_sub(PL[k].c, s_cam)); }
    for (int a = 0; a < NPL; a++) for (int b = a + 1; b < NPL; b++) if (dist[order[b]] > dist[order[a]]) { int t = order[a]; order[a] = order[b]; order[b] = t; }
    for (int oi = 0; oi < NPL; oi++) {
        int k = order[oi];
        if (!shown(k)) continue;
        const Planet *P = &PL[k];
        Vec3 w = v3_sub(P->c, s_cam);
        Vec3 v = v3(v3_dot(w, s_camb.r[0]), v3_dot(w, s_camb.r[1]), v3_dot(w, s_camb.r[2]));   /* view space */
        float D = v3_len(v), r = P->r;
        if (v.z < -r) continue;
        /* the bounding box of the sphere's cone on screen (whole screen when close) */
        int x0 = 0, x1 = 128, y0 = 0, y1 = 128;
        if (D > r * 1.05f && v.z > r) {
            float a = asinf(r / D);
            float ax = atan2f(v.x, v.z), ay = atan2f(v.y, v.z);
            if (fabsf(ax) + a < 1.4f && fabsf(ay) + a < 1.4f) {
                x0 = (int)floorf(64 + f * tanf(ax - a)) - 1; x1 = (int)ceilf(64 + f * tanf(ax + a)) + 1;
                y0 = (int)floorf(64 - f * tanf(ay + a)) - 1; y1 = (int)ceilf(64 - f * tanf(ay - a)) + 1;
                if (x0 < 0) x0 = 0;
                if (y0 < 0) y0 = 0;
                if (x1 > 128) x1 = 128;
                if (y1 > 128) y1 = 128;
            }
        }
        if (y0 < by0) y0 = by0;
        if (y1 > by1) y1 = by1;
        if (y0 >= y1) continue;
        float cc = v3_dot(v, v) - r * r;
        Vec3 vcam_w = v3_scale(s_camb.r[2], -1);
        Vec3 H = v3_norm(v3_add(s_sun, vcam_w));
        Vec3 pd = pond_dir(k);
        float pond_cos = cosf(P->prad * 1.18f);
        /* the shadows on this planet, with their rows and columns on screen, so each
         * pixel only looks at the few that could reach it */
        uint8_t sh[NSHADOW]; int nsh = 0; int16_t sy0[NSHADOW], sy1[NSHADOW], sx0[NSHADOW], sx1[NSHADOW];     /* (small types: this runs on a 4 KB stack) */
        for (int i = 0; i < s_nsh; i++) {
            if (s_sh[i].pl != k) continue;
            Vec3 w2 = v3_sub(s_sh[i].p, s_cam);
            float z = v3_dot(w2, s_camb.r[2]);
            if (z < 0.2f) continue;
            float sx = 64 + f * v3_dot(w2, s_camb.r[0]) / z, sy = 64 - f * v3_dot(w2, s_camb.r[1]) / z;
            float sr = f * sqrtf(s_sh[i].r2) / z + 2;
            if (!(sr < 4000.0f && fabsf(sx) < 8000.0f && fabsf(sy) < 8000.0f)) { sx = 64; sy = 64; sr = 4000; }     /* huge on screen: everywhere */
            sx0[nsh] = (int16_t)(sx - sr); sx1[nsh] = (int16_t)(sx + sr + 1); sy0[nsh] = (int16_t)(sy - sr); sy1[nsh] = (int16_t)(sy + sr + 1);
            sh[nsh++] = (uint8_t)i;
        }
        /* this planet's ground, already shaded: 16 palette colours by 16 steps of light */
        const uint16_t (*lut)[16] = s_lut[k];
        const float inv_r = 1.0f / r;
        for (int py = y0; py < y1; py++) {
            float dy = -(py + 0.5f - 64.0f) / f;
            uint8_t rsh[NSHADOW]; int nr = 0;                      /* shadows touching this row */
            for (int i = 0; i < nsh; i++) if (py >= sy0[i] && py < sy1[i]) rsh[nr++] = (uint8_t)i;
            for (int px = x0; px < x1; px++) {
                float dx = (px + 0.5f - 64.0f) / f;
                /* ray (dx, dy, 1) against the sphere at v */
                float a = dx * dx + dy * dy + 1.0f;
                float b = dx * v.x + dy * v.y + v.z;
                float disc = b * b - a * cc;
                if (disc < 0) continue;
                float t = (b - sqrtf(disc)) / a;           /* view z of the nearest hit */
                if (t < NEAR) continue;
                uint16_t d16 = (uint16_t)(K / t);
                int idx = py * 128 + px;
                if (d16 <= depth[idx]) continue;            /* a nearer planet is already here */
                depth[idx] = d16;
                /* the surface normal, view space then world */
                Vec3 nv = v3((dx * t - v.x) * inv_r, (dy * t - v.y) * inv_r, (t - v.z) * inv_r);
                Vec3 nw = v3_add(v3_add(v3_scale(s_camb.r[0], nv.x), v3_scale(s_camb.r[1], nv.y)), v3_scale(s_camb.r[2], nv.z));
                float diff = v3_dot(nw, s_sun); if (diff < 0) diff = 0;
                /* how squarely the surface faces you is sqrt(disc / a) / r: the rim test needs no root,
                 * and the few pixel shaders that want the value work it out */
                int rim = disc < 0.1024f * a * r * r;
#define FACING() (sqrtf(disc / a) * inv_r)
                uint16_t c;
                int wi = img_index(nw, P->tex);
                if (s_lava[k][wi]) { fb[idx] = lava_col(nw, s_t); continue; }      /* the lava veins and rivers: glowing, moving */
                /* the pond, drawn as a true circle: water, then a pale sandy shore */
                float pdot = v3_dot(nw, pd);
                float pa = pdot > pond_cos ? acosf(fminf(1, pdot)) / P->prad : 2.0f;
                if (pa < 1.0f && is_ember(k)) {
                    /* a lake of lava: plates of dark crust drifting on it, bright where they part,
                     * hottest round the shore */
                    float g = fsin(nw.x * 38 + s_t * 0.3f) * fsin(nw.z * 41 - s_t * 0.25f) * fsin(nw.y * 36 + s_t * 0.2f);
                    if (g > 0.2f) fb[idx] = shade(EMBER[s_ember].crust, diff, 0, FACING());              /* a crust plate */
                    else if (g > 0.15f || pa > 0.9f) fb[idx] = EMBER[s_ember].lava[2];                 /* its glowing edge, and the shore */
                    else fb[idx] = lava_col(nw, s_t);
                    continue;
                }
                if (pa < 1.0f && is_frost(k)) {
                    /* frozen: pale ice, deeper towards the middle, cracks, a frosty rim, the sky's sheen */
                    const FrostLook *L = &FROST[s_frost];
                    c = mix565(L->ice_deep, L->ice_light, fminf(1, pa * pa * 1.3f));
                    float cr1 = fsin((nw.x * 0.9f + nw.y * 0.3f) * 70.0f + fsin(nw.z * 40.0f) * 2.0f);
                    float cr2 = fsin((nw.z * 0.8f - nw.x * 0.5f) * 55.0f + fsin(nw.y * 33.0f) * 2.5f);
                    if (fabsf(cr1) < 0.06f || fabsf(cr2) < 0.05f) c = mix565(c, 0xFFFF, 0.55f);
                    if (pa > 0.86f) c = mix565(c, 0xFFFF, (pa - 0.86f) * 5.0f);
                    if (v3_dot(nw, H) > 0.93f) c = mix565(c, 0xFFFF, 0.6f);
                    float facing = FACING();
                    if (facing < 0.5f) c = mix565(c, L->ice_light, (0.5f - facing) * 1.4f);
                    fb[idx] = shade(c, diff, 0, facing);
                    continue;
                }
                if (pa < 1.0f) {
                    /* deeper in the middle, rings spreading out across it, glints of
                     * sun on the crests, and the sky in it at a glancing angle */
                    c = mix565(MOTE_RGB565(70, 118, 222), MOTE_RGB565(150, 210, 250), pa * pa);
                    float w = fsin(pa * 26.0f - s_t * 2.6f) + 0.45f * fsin((nw.x * 0.8f + nw.z * 0.6f) * 90.0f + s_t * 1.4f);
                    if (w > 1.05f) c = mix565(c, MOTE_RGB565(214, 240, 255), 0.5f);
                    else if (w < -1.1f) c = mix565(c, MOTE_RGB565(54, 96, 196), 0.35f);
                    if (pa > 0.9f) c = mix565(c, MOTE_RGB565(230, 246, 255), (pa - 0.9f) * 6.0f);   /* foam at the edge */
                    if (v3_dot(nw, H) > 0.9f && w > 0.8f) c = 0xFFFF;
                    { float facing = FACING(); if (facing < 0.45f) c = mix565(c, MOTE_RGB565(226, 214, 252), (0.45f - facing) * 1.6f); }
                    fb[idx] = c;
                    continue;
                }
                if (pa < 1.18f) { c = is_frost(k) ? FROST[s_frost].shore : is_ember(k) ? mix565(EMBER[s_ember].lava[1], EMBER[s_ember].crust, fminf(1, (pa - 1.0f) * 9)) : MOTE_RGB565(244, 234, 214);
                                  if (is_ember(k) && pa < 1.06f) { fb[idx] = c; continue; } goto lit; }
                int insh = 0;
                for (int j = 0; j < nr; j++) if (px >= sx0[rsh[j]] && px < sx1[rsh[j]]) { insh = 1; break; }
                if (!rim && !insh && !s_water[k][wi]) {          /* the common pixel: plain ground, straight from the table */
                    fb[idx] = lut[wi][(int)(diff * 15.99f)];
                    continue;
                }
                c = P->tex->palette[wi];
                if (s_water[k][wi]) c = is_frost(k) ? FROST[s_frost].snow_out : MOTE_RGB565(150, 216, 176);   /* (the texture's own pond, outside the circle) */
            lit:
                /* a shadow falls here? */
                for (int j = 0; j < nr; j++) {
                    int si = rsh[j];
                    if (px < sx0[si] || px >= sx1[si]) continue;
                    Vec3 e = v3_sub(v3_add(P->c, v3_scale(nw, r)), s_sh[sh[si]].p);
                    float q = v3_dot(e, e) / s_sh[sh[si]].r2;
                    if (q < 1.0f) { c = mix565(c, s_sh[sh[si]].slime ? MOTE_RGB565(220, 250, 230) : MOTE_RGB565(70, 90, 140), 0.42f * (1.0f - q * q)); break; }
                }
                fb[idx] = shade(c, diff, 0, rim ? FACING() : 1.0f);     /* no shine on a planet: from afar it becomes a pale disc */
#undef FACING
            }
        }
    }
    /* the toadstool caps */
    for (int ci = 0; ci < s_ncap; ci++) {
        const Vec3 B = s_caps[ci].base, Rx = s_caps[ci].r, Uy = s_caps[ci].up, Fz = s_caps[ci].f;
        float sq = s_caps[ci].sq, sc = s_caps[ci].sc, isc = 1.0f / sc;
        Vec3 cw = v3_add(B, v3_scale(Uy, (CAP_TOP - CAP_R + 0.4f) * sq * sc));
        Vec3 w = v3_sub(cw, s_cam);
        Vec3 v = v3(v3_dot(w, s_camb.r[0]), v3_dot(w, s_camb.r[1]), v3_dot(w, s_camb.r[2]));
        if (v.z < -1.5f * sc) continue;
        float br = 1.45f * sc;
        int x0 = 0, x1 = 128, y0 = 0, y1 = 128;
        float D = v3_len(v);
        if (D > br * 1.05f && v.z > br) {
            float a = asinf(br / D), ax = atan2f(v.x, v.z), ay = atan2f(v.y, v.z);
            if (fabsf(ax) + a < 1.4f && fabsf(ay) + a < 1.4f) {
                x0 = (int)floorf(64 + f * tanf(ax - a)) - 1; x1 = (int)ceilf(64 + f * tanf(ax + a)) + 1;
                y0 = (int)floorf(64 - f * tanf(ay + a)) - 1; y1 = (int)ceilf(64 - f * tanf(ay - a)) + 1;
                if (x0 < 0) x0 = 0;
                if (y0 < 0) y0 = 0;
                if (x1 > 128) x1 = 128;
                if (y1 > 128) y1 = 128;
            }
        }
        if (y0 < by0) y0 = by0;
        if (y1 > by1) y1 = by1;
        if (x0 >= x1 || y0 >= y1) continue;
        /* the ray in the cap's own frame (its height squashed back out) */
        Vec3 oc = v3_sub(s_cam, B);
        Vec3 o = v3(v3_dot(oc, Rx) * isc, v3_dot(oc, Uy) / sq * isc, v3_dot(oc, Fz) * isc);   /* in cap units */
        Vec3 cen = v3(0, CAP_TOP - CAP_R, 0);
        Vec3 oo = v3_sub(o, cen);
        float rim_r2 = CAP_R * CAP_R - (CAP_RIM - cen.y) * (CAP_RIM - cen.y);
        for (int py = y0; py < y1; py++) {
            float dy = -(py + 0.5f - 64.0f) / f;
            for (int px = x0; px < x1; px++) {
                float dx = (px + 0.5f - 64.0f) / f;
                Vec3 dw = v3_add(v3_add(v3_scale(s_camb.r[0], dx), v3_scale(s_camb.r[1], dy)), s_camb.r[2]);   /* view z = t */
                Vec3 d = v3(v3_dot(dw, Rx) * isc, v3_dot(dw, Uy) / sq * isc, v3_dot(dw, Fz) * isc);
                float a = v3_dot(d, d), b = v3_dot(oo, d), c = v3_dot(oo, oo) - CAP_R * CAP_R;
                float disc = b * b - a * c;
                if (disc < 0) continue;
                float t = (-b - sqrtf(disc)) / a;
                Vec3 hl = v3_add(o, v3_scale(d, t));
                uint16_t col; Vec3 nw; int gills = 0;
                if (hl.y >= CAP_RIM && t > NEAR) {
                    Vec3 nl = v3_scale(v3_sub(hl, cen), 1.0f / CAP_R);
                    /* red, going orange towards the rim; white warts all over */
                    float h = (hl.y - CAP_RIM) / (CAP_TOP - CAP_RIM);
                    col = mix565(MOTE_RGB565(246, 128, 70), MOTE_RGB565(232, 50, 56), h < 0.6f ? h / 0.6f : 1.0f);
                    for (int i = 0; i < NWART; i++) if (v3_dot(nl, s_wart[i]) > s_wartc[i]) { col = MOTE_RGB565(255, 250, 238); break; }
                    Vec3 ne = v3(nl.x, nl.y / sq, nl.z);              /* the squashed dome's normal */
                    nw = v3_norm(v3_add(v3_add(v3_scale(Rx, ne.x), v3_scale(Uy, ne.y)), v3_scale(Fz, ne.z)));
                } else if (o.y < CAP_RIM && d.y > 0) {
                    /* from below: the gills, a flat disc under the cap */
                    t = (CAP_RIM - o.y) / d.y;
                    Vec3 hp = v3_add(o, v3_scale(d, t));
                    float rr = hp.x * hp.x + hp.z * hp.z;
                    if (rr > rim_r2 || t < NEAR) continue;
                    float ga = atan2f(hp.z, hp.x);
                    col = sinf(ga * 26.0f) > 0.3f ? MOTE_RGB565(232, 214, 196) : MOTE_RGB565(246, 234, 220);
                    nw = v3_scale(Uy, -1); gills = 1;
                } else continue;
                uint16_t d16 = (uint16_t)(K / t);
                int idx = py * 128 + px;
                if (d16 <= depth[idx]) continue;
                depth[idx] = d16;
                float il = 1.0f / sqrtf(v3_dot(dw, dw));
                float facing = -v3_dot(nw, dw) * il;
                if (facing < 0) facing = -facing;
                float diff = v3_dot(nw, s_sun); if (diff < 0) diff = gills ? 0.3f : 0;
                fb[idx] = shade(col, diff, v3_dot(nw, v3_norm(v3_sub(s_sun, v3_scale(dw, il)))), facing);
            }
        }
    }

}

/* ================================================================ Nova */
/* the sparkle trail behind Nova as she flies */
#define NTRAIL 72
static struct { Vec3 p; float t; } s_trail[NTRAIL];
static int s_trail_next; static float s_trail_emit;
static NOINL void trail_update(float dt, int flying, Vec3 at_) {
    for (int i = 0; i < NTRAIL; i++) if (s_trail[i].t > 0) s_trail[i].t -= dt;
    if (!flying) return;
    s_trail_emit -= dt;
    while (s_trail_emit <= 0) {
        s_trail_emit += 0.012f;
        uint32_t h = hash32((uint32_t)(s_t * 1000) + s_trail_next * 77);
        Vec3 j = v3(((h & 255) / 255.0f - 0.5f) * 0.6f, (((h >> 8) & 255) / 255.0f - 0.5f) * 0.6f, (((h >> 16) & 255) / 255.0f - 0.5f) * 0.6f);
        s_trail[s_trail_next].p = v3_add(at_, j); s_trail[s_trail_next].t = 1.0f;
        s_trail_next = (s_trail_next + 1) % NTRAIL;
    }
}
static NOINL void trail_draw(void) {
    for (int i = 0; i < NTRAIL; i++) {
        float t = s_trail[i].t;
        if (t <= 0) continue;
        float tw = 0.5f + 0.5f * sinf(s_t * 20.0f + i);              /* twinkle */
        bb(s_trail[i].p, &sparkle_img, 0, 0, 0, 0, (0.14f + 0.3f * t) * (0.6f + 0.4f * tw), MOTE_BLEND_ADD);
    }
}

enum { ST_WALK, ST_AIR, ST_FLY };
static struct {
    int pl, st, flapped, bounces;
    Vec3 pos, vt;          /* position; tangential velocity */
    float vu;              /* speed away from the planet */
    Vec3 fwd;              /* facing, along the surface */
    float anim, flap_t;
    Vec3 f0, f1, fc; float ft, fdur; int fto;    /* the flight between planets */
    int hearts; float inv, slip;                 /* health; flashing after a hit; on slime */
    float frozen; int carry;                     /* frozen stiff (Frostbite); carrying: 1 a snowball, 2 a lit Fizzle */
} N;
static float s_fuse;                             /* the carried Fizzle's fuse */
static void foes_reset(int pl);
static float s_grace;          /* just arrived: a moment's grace before anything can hurt you */

static Vec3 s_cfwd, s_cup, s_ctgt, s_campos;     /* the camera's heading along the surface, its up */
static float s_msg_t; static const char *s_msg;

/* ---- the game round the play: the title, lives, game over, the ending */
enum { M_TITLE, M_PLAY, M_OVER, M_END };
static int s_mode = M_TITLE, s_sel, s_lives = 3, s_won;
static float s_mode_t, s_fade;
static float s_dying;          /* out of hearts: counting down to the retry (or game over) */
static float s_orbit;          /* the camera circling by itself (title, ending) */
#define SAVE_MAGIC 0x41564f4eu
static struct { uint32_t magic; int32_t coins; uint8_t gal, done; uint16_t stars; } s_save;   /* the galaxy reached; a bit per planet whose every coin has been collected */
static void save_stars(void);
static void save_game(void);
static void lose(void) { N.hearts = 0; N.inv = 0; s_dying = 1.8f; s_msg = "OH NO!"; s_msg_t = 1.8f; SND(fail); }

static NOINL void place_on(int pl) {
    if (pl != N.pl || N.hearts <= 0) foes_reset(pl);
    s_grace = 2.5f;
    N.pl = pl; N.st = ST_WALK;
    Vec3 d = dir3(START[pl]);
    N.pos = on_planet(pl, d, 0);
    N.vt = v3(0, 0, 0); N.vu = 0; N.bounces = 0;
    N.fwd = frame_on(d, v3(0, -0.3f, -1)).r[2];
    if (pl == BOSS_PL || pl == FBOSS_PL || pl == EBOSS_PL) N.fwd = frame_on(d, v3_sub(dir3(SHROOM[pl]), d)).r[2];      /* facing the boss */
    s_cfwd = N.fwd; s_cup = d;
    s_msg = pl == BOSS_PL ? "QUEEN BLOOMJAW!" : pl == FBOSS_PL ? "THE FROST BRUTE!" : is_frost(pl) ? "FIND THE ICE JET" : pl == EBOSS_PL ? "MAGMAW!" : pl >= GAL3_PL ? "FIND THE VOLCANO" : "FIND THE TOADSTOOL"; s_msg_t = 3.0f;
}

static NOINL void draw_nova(void) {
    Vec3 up = N.st == ST_FLY ? s_cup : v3_norm(v3_sub(N.pos, PL[N.pl].c));
    Mat3 m = frame_on(up, N.fwd);
    Vec3 base = N.pos;
    static float wade;
    float wtarget = N.st == ST_WALK && on_water(N.pl, up) ? 0.28f : 0.0f;
    wade += (wtarget - wade) * 0.2f;
    base = v3_sub(base, v3_scale(up, wade));
    float sp = v3_len(N.vt), walk = N.st == ST_WALK && sp > 0.3f ? 1.0f : 0.0f;
    float ph = N.anim * 2.6f;
    float bob = 0.02f * sinf(s_t * 3.0f) + walk * 0.04f * fabsf(sinf(ph));
    float air = N.st != ST_WALK ? 1.0f : 0.0f;
    for (int sx = -1; sx <= 1; sx += 2) {
        float s2 = sinf(ph + (sx > 0 ? 0 : 3.14159f));
        ball(at(base, &m, sx * 0.1f, 0.085f + air * 0.05f + walk * 0.05f * fmaxf(0, s2), 0.04f + walk * 0.12f * s2), 0.085f, &m, T_SOCK);
    }
    ball(at(base, &m, 0, 0.33f + bob, 0), 0.23f, &m, T_BODY);
    for (int sx = -1; sx <= 1; sx += 2) {
        float swing = walk * 0.08f * sinf(ph + (sx > 0 ? 3.14159f : 0)), lift = air * 0.14f;
        ball(at(base, &m, sx * (0.22f + air * 0.03f), 0.37f + bob + lift, 0.06f + swing), 0.075f, &m, T_FUR);
        ball(at(base, &m, sx * (0.24f + air * 0.06f), 0.29f + bob + lift * 1.6f, 0.09f + swing * 1.3f), 0.055f, &m, T_SOCK);
    }
    float sw = 0.05f * sinf(s_t * 2.2f) + walk * 0.06f * sinf(ph);
    ball(at(base, &m, 0.06f + sw * 0.3f, 0.25f, -0.26f), 0.12f, &m, T_FUR);
    ball(at(base, &m, 0.14f + sw * 0.6f, 0.39f + air * 0.05f, -0.38f), 0.15f, &m, T_FUR);
    ball(at(base, &m, 0.18f + sw, 0.57f + air * 0.1f, -0.44f), 0.14f, &m, T_FUR);
    ball(at(base, &m, 0.18f + sw, 0.72f + air * 0.12f, -0.44f), 0.11f, &m, T_CREAM);
    toon_model(&scarf, at(base, &m, 0, 0.56f + bob, 0), &m, 1.0f);
    for (int k = 0; k < 2; k++) {
        float a = s_t * 2.0f + k * 2.1f;
        bb(at(base, &m, 0.12f + 0.06f * sinf(a), 0.99f + 0.12f * k + 0.04f * cosf(a), -0.9f - 0.1f * k),
                                  &sparkle_img, 0, 0, 0, 0, 0.09f + 0.02f * k, MOTE_BLEND_ADD);
    }
    float hb = bob * 1.2f;
    ball(at(base, &m, 0, 0.81f + hb, 0.02f), 0.3f, &m, T_HEAD);
    for (int sx = -1; sx <= 1; sx += 2) {
        float a = sx * 0.42f;
        Mat3 e = m;
        e.r[0] = v3_add(v3_scale(m.r[0], cosf(a)), v3_scale(m.r[1], -sinf(a)));
        e.r[1] = v3_add(v3_scale(m.r[0], sinf(a)), v3_scale(m.r[1], cosf(a)));
        toon_model(&ear, at(base, &m, sx * 0.17f, 0.99f + hb, -0.02f), &e, 1.15f);
    }
    /* Pom: bobbing on her head, wings out and beating when flapping */
    float pb = 0.025f * sinf(s_t * 4.0f + 1.0f);
    float fl = N.flap_t > 0 ? 1.0f : 0.0f, beat = fl * sinf(s_t * 30.0f);
    ball(at(base, &m, 0, 1.16f + hb + pb + fl * 0.08f, 0), 0.15f, &m, T_POM);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(base, &m, sx * (0.15f + fl * 0.1f), 1.13f + hb + pb + fl * (0.1f + 0.08f * beat), -0.02f), 0.055f + fl * 0.02f, &m, T_GREY);
        ball(at(base, &m, sx * 0.085f, 1.3f + hb + pb + fl * 0.08f, 0.0f), 0.04f, &m, T_GREY);
    }
    if (N.st != ST_FLY) {
        Vec3 d = v3_sub(N.pos, PL[N.pl].c);
        float h = v3_len(d) - PL[N.pl].r;
        if (!on_water(N.pl, v3_norm(d))) add_shadow(N.pl, v3_norm(d), 0.34f / (1.0f + h * 0.35f));
    }
}

/* ================================================================ play */
#define GRAV 16.0f
#define SPEED 3.6f

static NOINL void nova_update(const MoteInput *in, float dt) {
    if (N.flap_t > 0) N.flap_t -= dt;
    if (s_squash > 0) s_squash -= dt * 3.0f;
    if (N.st == ST_FLY) {
        /* across the sky to the next planet, on a curve */
        N.ft += dt / N.fdur;
        float t = N.ft > 1 ? 1 : N.ft, u = 1 - t;
        N.pos = v3_add(v3_add(v3_scale(N.f0, u * u), v3_scale(N.fc, 2 * u * t)), v3_scale(N.f1, t * t));
        Vec3 tan = v3_add(v3_scale(v3_sub(N.fc, N.f0), 2 * u), v3_scale(v3_sub(N.f1, N.fc), 2 * t));
        Vec3 upn = v3_norm(v3_sub(N.pos, PL[N.fto].c));
        s_cup = v3_norm(v3_add(s_cup, v3_scale(v3_sub(upn, s_cup), fminf(1, dt * 1.5f))));
        N.fwd = v3_norm(tan);
        if (N.ft >= 1) {
            foes_reset(N.fto);
            s_grace = 2.5f;
            SND(arrive);
            N.pl = N.fto; N.st = ST_AIR; N.vu = -1.0f; N.vt = v3(0, 0, 0); N.bounces = 0; N.flapped = 1;
            /* facing on along the camera's view, so the camera is behind her */
            N.fwd = frame_on(v3_norm(v3_sub(N.pos, PL[N.pl].c)), s_camb.r[2]).r[2];
            s_cfwd = N.fwd;
            s_msg = N.pl == BOSS_PL ? "QUEEN BLOOMJAW!" : N.pl == GAL2_PL ? "FROST DRIFT!" : N.pl == FBOSS_PL ? "THE FROST BRUTE!" :
                    N.pl == GAL3_PL ? "EMBER ISLES!" : N.pl == EBOSS_PL ? "MAGMAW!" : is_frost(N.pl) ? "FIND THE ICE JET" :
                    is_ember(N.pl) ? "FIND THE VOLCANO" : "FIND THE TOADSTOOL";
            s_msg_t = N.pl == GAL3_PL ? 6.0f : 2.5f;
            if (s_won) { s_won = 0; s_mode = M_END; s_mode_t = 0; s_msg_t = 0; s_save.done = 1; save_game(); SND(clear); }      /* home: the ending */
            else if (s_mode == M_PLAY && (N.pl == GAL2_PL || N.pl == GAL3_PL)) { s_save.gal = (uint8_t)galaxy_of(N.pl); save_game(); }
        }
        return;
    }
    Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
    /* the D-pad, relative to the camera, laid flat on the ground here */
    Mat3 cm = frame_on(up, s_cfwd);
    float lr = (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT));
    float ud = (float)(mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN));
    Vec3 want = v3_add(v3_scale(cm.r[0], lr), v3_scale(cm.r[2], ud));
    float wl = v3_len(want);
    if (wl > 0.01f) {
        want = v3_scale(want, 1.0f / wl);
        N.fwd = v3_norm(v3_add(N.fwd, v3_scale(v3_sub(want, N.fwd), fminf(1, 12 * dt))));
    }
    int wet = N.st == ST_WALK && on_water(N.pl, up);
    Vec3 target_v = wl > 0.01f ? v3_scale(want, wet ? SPEED * 0.55f : SPEED) : v3(0, 0, 0);
    float acc = N.st == ST_WALK ? (N.slip > 0 ? 1.6f : 14.0f) : 5.0f;     /* slime: she slides */
    N.vt = v3_add(N.vt, v3_scale(v3_sub(target_v, N.vt), fminf(1, acc * dt)));
    if (mote_just_pressed(in, MOTE_BTN_A)) {
        if (N.st == ST_WALK) { N.vu = 7.0f; N.st = ST_AIR; N.flapped = 0; SFX(jump); }
        else if (!N.flapped) { N.vu = fmaxf(N.vu, 0) + 5.2f; N.flapped = 1; N.flap_t = 0.45f; SND(flap); }
    }
    if (N.st == ST_AIR) N.vu -= GRAV * dt;
    N.pos = v3_add(N.pos, v3_scale(v3_add(N.vt, v3_scale(up, N.vu)), dt));
    /* in the air, a much nearer planet takes over: jump off one, fall onto the next */
    if (N.st == ST_AIR) {
        float bd = v3_len(v3_sub(N.pos, PL[N.pl].c)) - PL[N.pl].r;
        for (int k = 0; k < NPL; k++) { if (galaxy_of(k) != galaxy_of(N.pl)) continue; float d = v3_len(v3_sub(N.pos, PL[k].c)) - PL[k].r; if (d < bd * 0.7f) { bd = d; N.pl = k; } }
    }
    Vec3 c = PL[N.pl].c;
    Vec3 d = v3_sub(N.pos, c); float dl = v3_len(d);
    Vec3 nup = v3_scale(d, 1.0f / dl);
    /* carry the velocity and facing round the curve */
    float vl = v3_len(N.vt);
    Vec3 vt = v3_sub(N.vt, v3_scale(nup, v3_dot(N.vt, nup)));
    N.vt = v3_len(vt) > 1e-4f ? v3_scale(v3_norm(vt), vl) : v3(0, 0, 0);
    N.fwd = frame_on(nup, N.fwd).r[2];
    /* the ground: exactly the sphere */
    if (dl <= PL[N.pl].r && N.vu <= 0) {
        N.pos = v3_add(c, v3_scale(nup, PL[N.pl].r));
        if (N.st == ST_AIR) { if (on_water(N.pl, nup)) SND(splash); else SFX(land); }
        N.st = ST_WALK; N.vu = 0; N.flapped = 0; N.bounces = 0;
    } else if (N.st == ST_WALK) N.pos = v3_add(c, v3_scale(nup, PL[N.pl].r));
    if (N.st == ST_WALK) N.anim += v3_len(N.vt) * 0.4f * dt * 4.0f;
    /* walking into the pond */
    { static int wet; int w = N.st == ST_WALK && on_water(N.pl, nup); if (w && !wet) SND(splash); wet = w; }
    /* trees: round trunks to walk round */
    for (int i = 0; i < NTREE; i++) {
        const Tree *t = &TREES[i];
        if (t->pl != N.pl) continue;
        Vec3 tp = on_planet(t->pl, v3_norm(v3(t->x, t->y, t->z)), 0);
        Vec3 dd = v3_sub(N.pos, tp);
        Vec3 flat = v3_sub(dd, v3_scale(nup, v3_dot(dd, nup)));
        float r = 0.3f + 0.12f * t->s, l = v3_len(flat);
        if (l < r && l > 1e-4f && v3_dot(dd, nup) < 0.9f * t->s) N.pos = v3_add(N.pos, v3_scale(flat, (r - l) / l));
    }
    /* the step beside the giant toadstool: one big spring up */
    if (N.pl == BOSS_PL && step_scale() > 0.7f) {
        Vec3 sd = step_dir();
        float sc = step_scale();
        Vec3 dd = v3_sub(N.pos, on_planet(N.pl, sd, CAP_TOP * sc - 0.05f));
        float hgt = v3_dot(dd, sd), fl = v3_len(v3_sub(dd, v3_scale(sd, hgt)));
        if (N.vu <= 0 && hgt < 0.15f && hgt > -0.8f && fl < 1.15f * sc) {
            N.vu = 11.5f; N.st = ST_AIR; N.flapped = 0; SND(bounce1); s_msg = "BOING!"; s_msg_t = 0.8f;
        }
    }
    /* the toadstool: land on the cap and it bounces you, higher each time */
    {
        Vec3 sd = dir3(SHROOM[N.pl]);
        float sc = shroom_scale(N.pl);
        Vec3 top = on_planet(N.pl, sd, CAP_TOP * sc - 0.05f);
        Vec3 dd = v3_sub(N.pos, top);
        Vec3 flat = v3_sub(dd, v3_scale(sd, v3_dot(dd, sd)));
        float hgt = v3_dot(dd, sd);
        if (sc > 0.9f && N.vu <= 0 && hgt < 0.15f && hgt > -0.8f && v3_len(flat) < 1.15f * sc) {
            N.bounces++; s_squash = 1.0f;
            if (N.bounces == 1) SND(bounce1); else if (N.bounces == 2) SND(bounce2);
            else if (N.pl < BOSS_PL) SND(launch); else SND(clear);
            if (N.bounces >= 3 && N.pl <= BOSS_PL) {
                /* the third: up and away to the next planet */
                N.st = ST_FLY; N.fto = N.pl + 1; N.ft = 0;
                N.f0 = N.pos;
                Vec3 arrive = dir3(START[N.fto]);
                N.f1 = on_planet(N.fto, arrive, 0);
                Vec3 mid = v3_scale(v3_add(N.f0, N.f1), 0.5f);
                float dist = v3_len(v3_sub(N.f1, N.f0));
                Vec3 side = v3_norm(v3_cross(sd, fabsf(sd.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
                N.fc = v3_add(mid, v3_scale(side, dist * 0.22f));      /* a gentle bow, not a straight line */
                N.fdur = dist / 11.0f + 0.5f;
                s_msg = N.pl == BOSS_PL ? "OFF TO THE NEXT GALAXY!" : "WHEEE!"; s_msg_t = N.pl == BOSS_PL ? 3.0f : 1.5f;
            } else {
                N.vu = 6.0f + N.bounces * 2.4f; N.st = ST_AIR; N.flapped = 0;
                s_msg = N.bounces == 1 ? "BOING!" : "BOING!!"; s_msg_t = 0.8f;
            }
        }
    }
    /* drifted off into space: back to where you landed */
    if (s_dying <= 0 && v3_len(v3_sub(N.pos, PL[N.pl].c)) > PL[N.pl].r + 30) {
        N.hearts--;
        if (N.hearts <= 0) lose();
        else { SFX(hurt); place_on(N.pl); s_msg_t = 2.0f; }
    }
#ifdef MOTE_HOST
    { static int dbg = -1, fr; if (dbg < 0) dbg = getenv("NOVA_DBG") != 0;
      if (dbg && ++fr % 15 == 0) fprintf(stderr, "pl %d st %d pos (%.2f %.2f %.2f) h %.3f vt %.2f vu %.2f bounces %d\n", N.pl, N.st, N.pos.x, N.pos.y, N.pos.z,
          v3_len(v3_sub(N.pos, PL[N.pl].c)) - PL[N.pl].r, v3_len(N.vt), N.vu, N.bounces); }
#endif
}

/* ================================================================ baddies and hazards, in play */
enum { F_BUMBLE, F_CLUNK, F_SNAPPER, F_SHELLBY, F_POP, F_BURR, F_THISTLE, F_SPRINKLER,
       F_SLIDEY, F_FROSTBITE, F_FLURRY, F_ROLLO, F_PUFFLE, F_BIGSNOW, F_ICEPINE, F_BEAM, F_THINICE,
       F_CINDER, F_SPITTER, F_FLICKER, F_MAGMITE, F_FIZZLE, F_LEAPER, F_VENT, F_EBOULDER, F_METEOR, F_NTYPE };
/* what lives on each planet */
static const uint8_t PLANET_FOES[NPL][16] = {
    { F_BUMBLE, F_BUMBLE, F_CLUNK, F_CLUNK, F_POP, F_POP, F_THISTLE, F_SNAPPER, 255 },
    { F_SNAPPER, F_SNAPPER, F_SHELLBY, F_BUMBLE, F_SPRINKLER, F_SPRINKLER, 255 },
    { F_BURR, F_BURR, F_CLUNK, F_CLUNK, F_POP, F_BUMBLE, F_THISTLE, F_THISTLE, F_SPRINKLER, 255 },
    { 255 },                                   /* the last planet: only the Queen */
    { F_SLIDEY, F_SLIDEY, F_FROSTBITE, F_FROSTBITE, F_PUFFLE, F_ICEPINE, F_ICEPINE, F_THINICE, 255 },             /* Frost 1: meet them */
    { F_FLURRY, F_FLURRY, F_ROLLO, F_ROLLO, F_BIGSNOW, F_THINICE, F_THINICE, F_PUFFLE, 255 },                      /* Frost 2 */
    { F_BEAM, F_SLIDEY, F_FROSTBITE, F_FROSTBITE, F_FLURRY, F_ROLLO, F_PUFFLE, F_BIGSNOW, F_ICEPINE, F_ICEPINE, F_THINICE, 255 },  /* Frost 3 */
    { 255 },                                   /* the Frost Brute's */
    { F_CINDER, F_CINDER, F_FIZZLE, F_FIZZLE, F_MAGMITE, F_SPITTER, F_VENT, F_VENT, F_LEAPER, F_LEAPER, 255 },          /* Ember 1: meet them */
    { F_SPITTER, F_SPITTER, F_FLICKER, F_FLICKER, F_MAGMITE, F_MAGMITE, F_FIZZLE, F_EBOULDER, F_LEAPER, F_LEAPER, 255 }, /* Ember 2 */
    { F_CINDER, F_CINDER, F_FLICKER, F_SPITTER, F_FIZZLE, F_FIZZLE, F_EBOULDER, F_VENT, F_VENT, F_METEOR, F_LEAPER, F_MAGMITE, 255 }, /* Ember 3 */
    { F_FIZZLE, F_FIZZLE, F_FIZZLE, 255 },     /* Magmaw's: the bombs to feed it */
};
#define NFOE 40
static struct {
    uint8_t type, pl, alive;
    Vec3 d, f, d0, f0;        /* where on the planet (unit direction) and heading; and at the start */
    float ph;                 /* its own clock offset */
    float charge;             /* Clunk: spotted you (for its sound) */
    uint8_t st;               /* what it is doing: see each one in foes_update */
    float tm;                 /* time in that */
    float hv;                 /* Bumble: height; Snapper: reach */
    Vec3 aim;                 /* where it is going for (a direction on the planet) */
    int hp;                   /* Frostbite: 2 with its shell, 1 cracked */
    float size;               /* Rollo / the giant snowball: how big it has grown */
} s_foe[NFOE];
static int s_nfoe;
#define NSLIME 12
static Vec3 s_slime[NSLIME]; static int s_nslime, s_slime_pl = -1; static float s_slime_t;
static struct { int tree; float t; } s_acorn = { -1, 0 };
static float s_acorn_cd;

static void foes_place(void) {
    s_nfoe = 0;
    for (int k = 0; k < NPL; k++)
        for (int i = 0; i < 16 && PLANET_FOES[k][i] != 255 && s_nfoe < NFOE; i++) {
            /* a spot clear of the landing place, the toadstool, the pond and the others */
            float clear = 2.4f / PL[k].r;
            Vec3 d = v3(0, 1, 0);
            for (int tries = 0; tries < 200; tries++) {
                uint32_t h = hash32((uint32_t)(k * 7919 + i * 104729 + tries * 31337));
                d = v3_norm(v3((h & 1023) / 511.5f - 1, ((h >> 10) & 1023) / 511.5f - 1, ((h >> 20) & 1023) / 511.5f - 1));
                if (ang_between(d, dir3(START[k])) < clear * 1.3f) continue;
                if (ang_between(d, dir3(SHROOM[k])) < clear) continue;
                if (ang_between(d, pond_dir(k)) < PL[k].prad + clear * 0.5f) continue;
                int near = 0;
                for (int j = 0; j < s_nfoe; j++) if (s_foe[j].pl == k && ang_between(d, s_foe[j].d) < clear) near = 1;
                if (!near) break;
            }
            if (PLANET_FOES[k][i] == F_LEAPER) {       /* fireballs leap from the lava lake's edge */
                Vec3 pd = pond_dir(k), ax = v3_norm(v3_cross(pd, v3(0.3f, 1, 0.2f)));
                float a = i * 2.4f, c = cosf(PL[k].prad * 0.7f), sn = sinf(PL[k].prad * 0.7f);
                Vec3 sd = v3_norm(v3_add(v3_scale(ax, cosf(a)), v3_scale(v3_cross(pd, ax), sinf(a))));
                d = v3_norm(v3_add(v3_scale(pd, c), v3_scale(sd, sn)));
            }
            s_foe[s_nfoe].type = PLANET_FOES[k][i]; s_foe[s_nfoe].pl = (uint8_t)k;
            s_foe[s_nfoe].d0 = d; s_foe[s_nfoe].f0 = frame_on(d, v3(0.3f, 0.2f, 1)).r[2];
            s_foe[s_nfoe].ph = i * 1.37f + k * 0.7f;
            s_nfoe++;
        }
}
#ifdef MOTE_HOST
/* NOVA_FOETEST=type: one baddie of that type a few steps in front of Nova on the first planet, the rest gone */
static void foes_test(void) {
    if (!getenv("NOVA_FOETEST")) return;
    int ty = atoi(getenv("NOVA_FOETEST"));
    float ahead = getenv("NOVA_FOEDIST") ? (float)atof(getenv("NOVA_FOEDIST")) : 4.0f;
    int tp = getenv("NOVA_PLANET") ? atoi(getenv("NOVA_PLANET")) : 0;
    Vec3 sd = dir3(START[tp]);
    Mat3 m = frame_on(sd, v3(0, -0.3f, -1));            /* Nova's heading at the start */
    s_foe[0].type = (uint8_t)ty; s_foe[0].pl = (uint8_t)tp;
    s_foe[0].d0 = v3_norm(v3_add(sd, v3_scale(m.r[2], ahead / PL[tp].r)));
    s_foe[0].f0 = v3_scale(m.r[2], -1); s_foe[0].ph = 0;
    s_nfoe = 1;
}
#endif
static void boss_reset(void);
static void fb_reset(void);
static void mw_reset(void);
static NOINL void foes_reset(int pl) {
    if (pl == BOSS_PL) boss_reset();
    if (pl == FBOSS_PL) fb_reset();
    if (pl == EBOSS_PL) mw_reset();
    for (int i = 0; i < s_nfoe; i++)
        if (s_foe[i].pl == pl) { s_foe[i].alive = 1; s_foe[i].d = s_foe[i].d0; s_foe[i].f = s_foe[i].f0; s_foe[i].charge = 0;
                                 s_foe[i].st = 0; s_foe[i].tm = 0; s_foe[i].hv = s_foe[i].type == F_BUMBLE ? 1.3f : s_foe[i].type == F_FLURRY ? 1.6f : 0;
                                 s_foe[i].hp = 2; s_foe[i].size = s_foe[i].type == F_BIGSNOW ? 0.7f : 1.0f; }
    s_nslime = 0; s_slime_pl = pl;
}
/* ================================================================ coins */
/* the placed coins: patterns laid out once per planet (an arc to follow, a ring round
 * the pond, a circle round a tree, a line up over a jump); collected ones stay
 * collected. And the coins a knocked-out baddie throws, which bounce, settle and
 * fade if you leave them too long. */
#define NCOIN 320
static struct { uint8_t pl, got; Vec3 d; float h; } s_coin[NCOIN];
static int s_ncoin, s_coins;
static uint8_t s_pcoin[NPL], s_pgot[NPL];      /* each planet's placed coins, and how many of them you have */
#define NLOOSE 12
static struct { int pl; Vec3 p, v; float t; } s_loose[NLOOSE];
static float s_coin_flash;
static void coin_add(int pl, Vec3 d, float h) {
    if (s_ncoin >= NCOIN) return;
    s_coin[s_ncoin].pl = (uint8_t)pl; s_coin[s_ncoin].d = v3_norm(d); s_coin[s_ncoin].h = h; s_coin[s_ncoin].got = 0; s_ncoin++;
}
static int spot_clear(int k, Vec3 d, float m) {
    float r = PL[k].r;
    if (ang_between(d, dir3(START[k])) * r < 1.6f + m) return 0;
    if (ang_between(d, dir3(SHROOM[k])) * r < 1.8f + m) return 0;
    for (int i = 0; i < NTREE; i++)
        if (TREES[i].pl == k && ang_between(d, v3_norm(v3(TREES[i].x, TREES[i].y, TREES[i].z))) * r < 0.7f * TREES[i].s + m) return 0;
    return 1;
}
/* rotate unit d about axis a by angle t */
static Vec3 rot_about(Vec3 d, Vec3 a, float t) {
    return v3_add(v3_add(v3_scale(d, cosf(t)), v3_scale(v3_cross(a, d), sinf(t))), v3_scale(a, v3_dot(a, d) * (1 - cosf(t))));
}
static void coins_count(void) {
    memset(s_pcoin, 0, sizeof s_pcoin); memset(s_pgot, 0, sizeof s_pgot);
    for (int i = 0; i < s_ncoin; i++) if (s_pcoin[s_coin[i].pl] < 255) s_pcoin[s_coin[i].pl]++;
}
static NOINL void coins_place_raw(void) {
    s_ncoin = 0;
    for (int k = 0; k < NPL; k++) {
        if (k == EBOSS_PL) continue;
        float r = PL[k].r;
        /* a ring round the pond's shore */
        Vec3 pd = pond_dir(k);
        Vec3 side = v3_norm(v3_cross(pd, fabsf(pd.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
        Vec3 rim = rot_about(pd, side, PL[k].prad * 1.32f);
        for (int i = 0; i < 10; i++) { Vec3 d = rot_about(rim, pd, i * 6.2831853f / 10); if (spot_clear(k, d, 0)) coin_add(k, d, 0.45f); }
        /* a circle round the first tree on the planet */
        for (int t = 0; t < NTREE; t++) if (TREES[t].pl == k) {
            Vec3 td = v3_norm(v3(TREES[t].x, TREES[t].y, TREES[t].z));
            Vec3 ts = v3_norm(v3_cross(td, fabsf(td.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
            Vec3 c0 = rot_about(td, ts, (1.3f * TREES[t].s + 0.6f) / r);
            for (int i = 0; i < 6; i++) coin_add(k, rot_about(c0, td, i * 6.2831853f / 6), 0.45f);
            break;
        }
        /* arcs to follow, between the landing place and the toadstool, and round the far side */
        Vec3 a0 = dir3(START[k]), a1 = dir3(SHROOM[k]);
        Vec3 ax = v3_cross(a0, a1);
        if (v3_len(ax) < 1e-3f) ax = v3_cross(a0, v3(1, 0, 0));
        ax = v3_norm(ax);
        float span = ang_between(a0, a1);
        for (int i = 1; i < 12; i++) {
            Vec3 d = rot_about(a0, ax, span * i / 12.0f);
            d = rot_about(d, a0, 0.0f);
            Vec3 off = rot_about(d, v3_norm(v3_cross(d, ax)), 2.2f / r);    /* beside the straight path */
            if (spot_clear(k, off, 0) && ang_between(off, pd) > PL[k].prad * 1.2f) coin_add(k, off, 0.45f);
        }
        /* a jump: a hump of coins up and over */
        uint32_t h = hash32((uint32_t)k * 977u + 5u);
        Vec3 jd = v3_norm(v3((h & 255) / 127.5f - 1, ((h >> 8) & 255) / 127.5f - 1, ((h >> 16) & 255) / 127.5f - 1));
        for (int tries = 0; tries < 40 && !spot_clear(k, jd, 1.5f); tries++) { h = hash32(h); jd = v3_norm(v3((h & 255) / 127.5f - 1, ((h >> 8) & 255) / 127.5f - 1, ((h >> 16) & 255) / 127.5f - 1)); }
        Vec3 jx = v3_norm(v3_cross(jd, v3(0.3f, 1, 0.2f)));
        for (int i = 0; i < 5; i++) {
            float u = (i - 2) / 2.0f;
            coin_add(k, rot_about(jd, jx, u * 1.6f / r), 0.45f + 1.7f * (1 - u * u));
        }
    }
}
static void coins_drop(int pl, Vec3 at, int n) {          /* a knocked-out baddie's coins */
    Vec3 up = v3_norm(v3_sub(at, PL[pl].c));
    Mat3 m = frame_on(up, v3(0, 0, 1));
    for (int k = 0; k < n; k++) {
        int slot = -1;
        for (int i = 0; i < NLOOSE; i++) if (s_loose[i].t <= 0) { slot = i; break; }
        if (slot < 0) return;
        float a = k * 6.2831853f / n + s_t;
        s_loose[slot].pl = pl; s_loose[slot].p = v3_add(at, v3_scale(up, 0.3f));
        s_loose[slot].v = v3_add(v3_scale(up, 5.5f), v3_add(v3_scale(m.r[0], 1.6f * cosf(a)), v3_scale(m.r[2], 1.6f * sinf(a))));
        s_loose[slot].t = 9.0f;
    }
}
static void got_coin(Vec3 p) {
    SND(coin);
    s_coins++; s_coin_flash = 0.25f;
#ifdef MOTE_HOST
    if (getenv("NOVA_DBG")) fprintf(stderr, "coin %d\n", s_coins);
#endif
    s_trail[s_trail_next].p = p; s_trail[s_trail_next].t = 0.5f; s_trail_next = (s_trail_next + 1) % NTRAIL;
    if (s_coins % 50 == 0 && N.hearts < 3) { N.hearts++; s_msg = "A HEART BACK!"; s_msg_t = 1.2f; SND(heart); }
}
static NOINL void coins_update(float dt) {
    if (s_coin_flash > 0) s_coin_flash -= dt;
#ifdef MOTE_HOST
    { static int once; if (getenv("NOVA_DROPTEST") && !once && s_t > 0.3f) { once = 1;
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c)); coins_drop(N.pl, v3_add(N.pos, v3_scale(N.fwd, 1.5f)), 3); (void)up; } }
#endif
    if (N.st == ST_FLY) return;
    Vec3 nc = v3_add(N.pos, v3_scale(v3_norm(v3_sub(N.pos, PL[N.pl].c)), 0.5f));
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_DBG") && ++fr % 30 == 0) { float best = 1e9f; int cnt = 0;
        for (int i = 0; i < s_ncoin; i++) if (s_coin[i].pl == N.pl) { cnt++; float l = v3_len(v3_sub(on_planet(N.pl, s_coin[i].d, s_coin[i].h), nc)); if (l < best) best = l; }
        fprintf(stderr, "coins on planet %d: %d of %d, nearest %.2f\n", N.pl, cnt, s_ncoin, best); } }
#endif
    for (int i = 0; i < s_ncoin; i++) {
        if (s_coin[i].got || s_coin[i].pl != N.pl) continue;
        Vec3 p = on_planet(s_coin[i].pl, s_coin[i].d, s_coin[i].h);
        if (v3_len(v3_sub(p, nc)) < 0.75f) {
            s_coin[i].got = 1; got_coin(p);
            int cp = s_coin[i].pl;
            if (++s_pgot[cp] == s_pcoin[cp] && !(s_save.stars >> cp & 1)) {       /* the planet's last coin: its star */
                s_save.stars |= (uint16_t)(1 << cp); save_stars();
                s_msg = "ALL COINS! A STAR!"; s_msg_t = 2.5f; SND(clear);
            }
        }
    }
    for (int i = 0; i < NLOOSE; i++) {
        if (s_loose[i].t <= 0) continue;
        s_loose[i].t -= dt;
        const Planet *P = &PL[s_loose[i].pl];
        Vec3 e = v3_sub(s_loose[i].p, P->c); float l = v3_len(e); Vec3 up = v3_scale(e, 1 / l);
        s_loose[i].v = v3_sub(s_loose[i].v, v3_scale(up, GRAV * dt));
        s_loose[i].p = v3_add(s_loose[i].p, v3_scale(s_loose[i].v, dt));
        e = v3_sub(s_loose[i].p, P->c); l = v3_len(e); up = v3_scale(e, 1 / l);
        if (l < P->r + 0.3f) {                         /* bounce on the ground, losing most of it */
            s_loose[i].p = v3_add(P->c, v3_scale(up, P->r + 0.3f));
            float vn = v3_dot(s_loose[i].v, up);
            if (vn < 0) s_loose[i].v = v3_sub(v3_scale(s_loose[i].v, 0.6f), v3_scale(up, 1.45f * vn * 0.6f));
        }
        if (s_loose[i].pl == N.pl && s_loose[i].t < 8.7f && v3_len(v3_sub(s_loose[i].p, nc)) < 0.8f) { s_loose[i].t = 0; got_coin(s_loose[i].p); }
    }
}
static NOINL void coins_draw(void) {
    int fr = (int)(s_t * 10) & 7;
    for (int i = 0; i < s_ncoin; i++) {
        if (s_coin[i].got) continue;
        int pl = s_coin[i].pl;
        if (!shown(pl) || v3_len(v3_sub(PL[pl].c, s_cam)) > 45) continue;
        if (v3_dot(s_coin[i].d, v3_norm(v3_sub(s_cam, PL[pl].c))) < -0.2f) continue;     /* round the back */
        if (behind_cam(on_planet(pl, s_coin[i].d, 0))) continue;
        Vec3 p = on_planet(pl, s_coin[i].d, s_coin[i].h + 0.06f * sinf(s_t * 3 + i));
        bb(p, &coin_img, ((fr + i) & 7) * 16, 0, 16, 16, 0.6f, MOTE_BLEND_NONE);
    }
    for (int i = 0; i < NLOOSE; i++) {
        if (s_loose[i].t <= 0) continue;
        if (s_loose[i].t < 2.0f && ((int)(s_t * 10) & 1)) continue;          /* blinking: about to go */
        bb(s_loose[i].p, &coin_img, ((fr + i) & 7) * 16, 0, 16, 16, 0.45f, MOTE_BLEND_NONE);
    }
}

static void burst(Vec3 p) {                    /* a puff of sparkles */
    for (int k = 0; k < 14; k++) {
        uint32_t h = hash32((uint32_t)k * 2654435761u + (uint32_t)(s_t * 997));
        Vec3 j = v3(((h & 255) / 255.0f - 0.5f) * 1.2f, (((h >> 8) & 255) / 255.0f) * 1.0f, (((h >> 16) & 255) / 255.0f - 0.5f) * 1.2f);
        s_trail[s_trail_next].p = v3_add(p, j); s_trail[s_trail_next].t = 0.8f;
        s_trail_next = (s_trail_next + 1) % NTRAIL;
    }
}
static NOINL void hurt(Vec3 from) {
    if (N.inv > 0 || s_grace > 0 || s_dying > 0) return;
    N.hearts--; N.inv = 1.6f;
    Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
    Vec3 away = v3_sub(N.pos, from); away = v3_sub(away, v3_scale(up, v3_dot(away, up)));
    float l = v3_len(away);
    N.vt = l > 1e-3f ? v3_scale(away, 4.5f / l) : v3_scale(N.fwd, -4.5f);
    N.vu = 5.0f; N.st = ST_AIR; N.flapped = 1;
    if (mote->rumble) mote->rumble(0.6f, 120);
    if (N.hearts <= 0) lose();
    else { s_msg = "OUCH!"; s_msg_t = 0.8f; SFX(hurt); }
}
/* move a thing along its planet's surface: forward, turning */
static void slide(Vec3 *d, Vec3 *f, float r, float speed, float turn, float dt) {
    if (turn != 0) { Vec3 side = v3_cross(*d, *f); *f = v3_norm(v3_add(v3_scale(*f, cosf(turn * dt)), v3_scale(side, sinf(turn * dt)))); }
    *d = v3_norm(v3_add(*d, v3_scale(*f, speed * dt / r)));
    *f = v3_norm(v3_sub(*f, v3_scale(*d, v3_dot(*f, *d))));
}
/* its body for hits: centre height, radius, and the top (for stomps); stompable? */
static int body(int i, float t, float *ch, float *cr, float *top, float *fwd_off) {
    (void)t; *fwd_off = 0;
    switch (s_foe[i].type) {
    case F_BUMBLE:  *ch = s_foe[i].hv; *cr = 0.38f; *top = *ch + 0.38f; return 1;
    case F_CLUNK:   *ch = 0.24f; *cr = 0.42f; *top = 0.64f; return 1;
    case F_SNAPPER: *ch = 0.95f - 0.28f * fmaxf(0, s_foe[i].hv); *cr = 0.38f; *top = *ch + 0.35f; *fwd_off = s_foe[i].hv; return 1;   /* the head, where it is drawn */
    case F_SHELLBY: *ch = 0.42f; *cr = 0.38f; *top = 0.8f; return 1;
    case F_POP: {   if (s_foe[i].st != 2) return -1;      /* underground: nothing to hit */
                    float up = fminf(1, s_foe[i].tm / 0.15f);
                    *ch = -0.05f + up * 0.3f; *cr = 0.34f; *top = *ch + 0.32f; return 1; }
    case F_BURR:    *ch = 0.4f; *cr = 0.48f; *top = 0.85f; return 0;
    case F_THISTLE: *ch = 0.4f; *cr = 0.6f; *top = 0.9f; return 0;
    case F_SPRINKLER: *ch = 0.2f; *cr = 0.55f; *top = 0.3f; return 2;
    case F_SLIDEY:  if (s_foe[i].st == 2) { *ch = 0.35f; *cr = 0.45f; *top = 0.7f; return 0; }   /* sliding: can't be bopped */
                    *ch = 0.5f; *cr = 0.36f; *top = 1.05f; return 1;
    case F_FROSTBITE: *ch = 0.3f; *cr = 0.42f; *top = s_foe[i].hp > 1 ? 0.95f : 0.62f; return s_foe[i].hp > 1 ? 0 : 1;
    case F_FLURRY:  *ch = s_foe[i].hv; *cr = 0.3f; *top = *ch + 0.28f; return 1;
    case F_ROLLO:   if (s_foe[i].st == 2) { *ch = 0.5f * s_foe[i].size; *cr = 0.5f * s_foe[i].size; *top = 2 * *ch; return 0; }
                    *ch = 0.42f; *cr = 0.42f; *top = 0.86f; return s_foe[i].st == 3 ? 1 : 0;   /* only dizzy can it be bopped */
    case F_PUFFLE:  *ch = 1.3f; *cr = 0.38f; *top = 1.62f; return 1;
    case F_BIGSNOW: *ch = s_foe[i].size; *cr = s_foe[i].size; *top = 2 * s_foe[i].size; return 0;
    case F_ICEPINE: case F_BEAM: case F_THINICE: return -1;                     /* handled in their own ways */
    case F_CINDER:  *ch = 0.3f; *cr = 0.42f; *top = 0.75f; return 1;           /* bop: the first puts its flames out */
    case F_SPITTER: *ch = 0.25f; *cr = 0.4f; *top = 0.55f; return 1;
    case F_FLICKER: *ch = 0.6f; *cr = 0.35f; *top = 1.2f; return 0;            /* a flame: no bopping it */
    case F_MAGMITE: if (s_foe[i].st == 1) return -1;                             /* hiding: just a rock */
                    *ch = 0.35f; *cr = 0.45f; *top = 0.85f; return 1;
    case F_FIZZLE:  if (s_foe[i].st == 1) return -1;                             /* lit: pick it up! */
                    *ch = 0.36f; *cr = 0.38f; *top = 0.75f; return 1;
    case F_EBOULDER: *ch = 0.6f; *cr = 0.75f; *top = 1.3f; return 0;
    case F_LEAPER: case F_VENT: case F_METEOR: return -1;
    }
    return -1;
}
static void foe_ko(int i, Vec3 c);
#define NFIRE 10
static struct { int on, pl; Vec3 p, v, tgt; float T, t; } s_fire[NFIRE];
static void fire_launch(int pl, Vec3 from, Vec3 tgt_dir, float T) {      /* a fireball arcing onto tgt_dir */
    for (int i = 0; i < NFIRE; i++) if (!s_fire[i].on) {
        Vec3 tgt = on_planet(pl, tgt_dir, 0.2f);
        Vec3 g = v3_scale(v3_norm(v3_sub(v3_scale(v3_add(from, tgt), 0.5f), PL[pl].c)), -GRAV);
        s_fire[i].on = 1; s_fire[i].pl = pl; s_fire[i].p = from; s_fire[i].tgt = tgt_dir; s_fire[i].T = T; s_fire[i].t = 0;
        s_fire[i].v = v3_sub(v3_scale(v3_sub(tgt, from), 1.0f / T), v3_scale(g, 0.5f * T));
        return;
    }
}
static NOINL void fires_update(float dt, Vec3 nup) {
    for (int i = 0; i < NFIRE; i++) {
        if (!s_fire[i].on) continue;
        if (s_fire[i].pl != N.pl) { s_fire[i].on = 0; continue; }
        const Planet *P = &PL[s_fire[i].pl];
        s_fire[i].v = v3_sub(s_fire[i].v, v3_scale(v3_norm(v3_sub(s_fire[i].p, P->c)), GRAV * dt));
        s_fire[i].p = v3_add(s_fire[i].p, v3_scale(s_fire[i].v, dt));
        s_fire[i].t += dt;
        if (v3_len(v3_sub(s_fire[i].p, v3_add(N.pos, v3_scale(nup, 0.5f)))) < 0.6f) { hurt(s_fire[i].p); s_fire[i].on = 0; burst(s_fire[i].p); continue; }
        if (s_fire[i].t > 0.2f && v3_len(v3_sub(s_fire[i].p, P->c)) < P->r + 0.15f) { s_fire[i].on = 0; burst(s_fire[i].p); SND(acorn); }
    }
}
static NOINL void fires_draw(void) {
    for (int i = 0; i < NFIRE; i++) if (s_fire[i].on && s_fire[i].pl == s_cur_pl) {
        fireball_at(s_fire[i].pl, s_fire[i].p, s_fire[i].v, 0.6f, s_t + i * 0.37f);
        if (s_fire[i].T > 0.5f) add_shadow(s_fire[i].pl, s_fire[i].tgt, 0.15f + 0.3f * fminf(1, s_fire[i].t / s_fire[i].T));
    }
}
/* a lit Fizzle goes off: everything near is knocked out, and you're hurt if you're too close */
static int mw_bomb(Vec3 p);
static void explode_fx(int pl, Vec3 p) {
    for (int k = 0; k < 10; k++) {
        uint32_t h = hash32((uint32_t)k * 2654435761u + (uint32_t)(s_t * 997));
        part_emit(pl, p, v3(((h & 255) / 127.5f - 1) * 5, ((h >> 8) & 255) / 255.0f * 6, (((h >> 16) & 255) / 127.5f - 1) * 5), 0.7f, 0.4f);
    }
}
static void launch_to(int to, Vec3 sd);
static NOINL void explode(int pl, Vec3 p) {
    for (int k = 0; k < 20; k++) {
        uint32_t h = hash32((uint32_t)k * 2654435761u + (uint32_t)(s_t * 997));
        Vec3 v = v3(((h & 255) / 127.5f - 1) * 5, ((h >> 8) & 255) / 255.0f * 6, (((h >> 16) & 255) / 127.5f - 1) * 5);
        part_emit(pl, p, v, 0.6f + 0.4f * ((h >> 24) & 255) / 255.0f, 0.35f);
    }
    SND(snap); SND(bop);
    if (mote->rumble) mote->rumble(0.7f, 200);
    if (v3_len(v3_sub(N.pos, p)) < 1.8f) hurt(p);
    for (int i = 0; i < s_nfoe; i++) {
        if (!s_foe[i].alive || s_foe[i].pl != pl) continue;
        int ty = s_foe[i].type;
        if (ty == F_LEAPER || ty == F_VENT || ty == F_METEOR || ty == F_EBOULDER) continue;
        if (v3_len(v3_sub(on_planet(pl, s_foe[i].d, 0.4f), p)) < 2.0f) foe_ko(i, on_planet(pl, s_foe[i].d, 0.4f));
    }
    if (pl == EBOSS_PL) mw_bomb(p);
}
static void foe_ko(int i, Vec3 c) {
    s_foe[i].alive = 0;
    coins_drop(s_foe[i].pl, c, s_foe[i].type == F_BUMBLE ? 2 : 3);
    SND(bop); SND(coins_out);
    burst(c);
}
/* Magmaw's state (its fight is further on) */
enum { MW_SWIM, MW_RISE, MW_SPIT, MW_ROAR, MW_LUNGE, MW_HURT, MW_DIVE, MW_DIE, MW_GONE };
static struct { int st, hp, shots; float tm, ang, h, gape, rise, cool; Vec3 head, face; } MW;
/* the Frost Brute's state (its fight is further on) */
enum { FB_IDLE, FB_WIND, FB_THROW, FB_SWIND, FB_STOMP, FB_HURT, FB_DIE, FB_GONE };
static struct { int st, hp, rollnext, guard; float tm, wind, sink, jet, ring; Vec3 face; } FB;   /* guard: shrugging snowballs off until it has hit back */
static Vec3 fb_up(void) { return dir3(SHROOM[FBOSS_PL]); }
static Vec3 fb_base(void) { return on_planet(FBOSS_PL, fb_up(), -0.05f - 4.0f * FB.sink); }
static int fb_hit_by_snowball(Vec3 p);
/* ---- snowballs: lying about Frost Drift to pick up (walk over one), B throws it; where it
 * lands it lies again. A hit knocks out most baddies; Frostbite's shell takes one to crack. */
#define NSB 40
static struct { int pl; Vec3 d; int on; } s_sb[NSB];
static struct { int on, pl, bomb; Vec3 p, v; } s_throw;
static void snowballs_place(void) {
    for (int i = 0; i < NSB; i++) {
        int pl = GAL2_PL + i / 10, j = i % 10;       /* ten a planet (a couple spare on the brute's for its throws) */
        uint32_t h = hash32((uint32_t)i * 7717u + 99);
        Vec3 d = v3_norm(v3((h & 255) / 127.5f - 1, ((h >> 8) & 255) / 127.5f - 1, ((h >> 16) & 255) / 127.5f - 1));
        if (j < 3) {                                 /* a few right by where you land */
            Vec3 st = dir3(START[pl]); Mat3 m = frame_on(st, v3(0, 0, 1));
            d = v3_norm(v3_add(st, v3_scale(v3_add(v3_scale(m.r[0], cosf(j * 2.1f)), v3_scale(m.r[2], sinf(j * 2.1f))), 1.8f / PL[pl].r)));
        }
        s_sb[i].pl = pl; s_sb[i].d = d; s_sb[i].on = pl != FBOSS_PL || j < 3;
    }
    s_throw.on = 0;
}
static NOINL void snowballs_update(const MoteInput *in, float dt) {
    if (N.st == ST_FLY) return;
    int pl = N.pl;
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[pl].c));
    if (N.carry == 2) {                               /* the Fizzle in your hands: its fuse is burning */
        s_fuse -= dt;
        if (s_fuse <= 0) { N.carry = 0; explode(pl, v3_add(N.pos, v3_scale(nup, 1.0f))); }
    }
    if (!N.carry)
        for (int i = 0; i < NSB; i++)
            if (s_sb[i].on && s_sb[i].pl == pl && ang_between(s_sb[i].d, nup) * PL[pl].r < 0.6f && N.st == ST_WALK) {
                s_sb[i].on = 0; N.carry = 1; SND(confirm); break;
            }
    if (N.carry && mote_just_pressed(in, MOTE_BTN_B) && !s_throw.on && N.frozen <= 0) {
        s_throw.bomb = N.carry == 2;
        N.carry = 0; s_throw.on = 1; s_throw.pl = pl;
        s_throw.p = v3_add(N.pos, v3_scale(nup, 1.3f));
        s_throw.v = v3_add(v3_add(v3_scale(N.fwd, 10.0f), v3_scale(nup, 3.0f)), v3_scale(N.vt, 0.5f));
        /* a helping hand: if a baddie is ahead and in range, the throw arcs onto it */
        int best = -1; float bd = 9.5f;
        for (int i = 0; i < s_nfoe; i++) {
            if (!s_foe[i].alive || s_foe[i].pl != pl) continue;
            float ch, cr, top, fo;
            if (body(i, s_t, &ch, &cr, &top, &fo) < 0) continue;
            Vec3 c = v3_add(v3_add(on_planet(pl, s_foe[i].d, 0), v3_scale(s_foe[i].d, ch)), v3_scale(s_foe[i].f, fo));
            Vec3 to = v3_sub(c, s_throw.p);
            float l = v3_len(to);
            Vec3 flat = v3_sub(to, v3_scale(nup, v3_dot(to, nup)));
            if (l < bd && v3_len(flat) > 0.3f && v3_dot(v3_norm(flat), N.fwd) > 0.8f) { bd = l; best = i; s_throw.v = c; }
        }
        if (pl == FBOSS_PL && FB.st < FB_DIE) {          /* the brute is always a target */
            Vec3 c = v3_add(fb_base(), v3_scale(fb_up(), 2.0f));
            Vec3 to = v3_sub(c, s_throw.p), flat = v3_sub(to, v3_scale(nup, v3_dot(to, nup)));
            float l = v3_len(to);
            if (l < 14.0f && v3_len(flat) > 0.3f && v3_dot(v3_norm(flat), N.fwd) > 0.7f && l < bd + 4) { bd = l; best = 99; s_throw.v = c; }
        }
        if (pl == EBOSS_PL && s_throw.bomb && (MW.st == MW_ROAR || MW.st == MW_SPIT)) {     /* into Magmaw's mouth */
            Vec3 c = MW.head, to = v3_sub(c, s_throw.p), flat = v3_sub(to, v3_scale(nup, v3_dot(to, nup)));
            float l = v3_len(to);
            if (l < 15.0f && v3_len(flat) > 0.3f && v3_dot(v3_norm(flat), N.fwd) > 0.6f) { bd = l; best = 98; s_throw.v = c; }
        }
        if (best >= 0) {
            Vec3 c = s_throw.v;
            float T = 0.25f + bd / 12.0f;
            Vec3 g = v3_scale(v3_norm(v3_sub(v3_scale(v3_add(s_throw.p, c), 0.5f), PL[pl].c)), -GRAV);
            s_throw.v = v3_sub(v3_scale(v3_sub(c, s_throw.p), 1.0f / T), v3_scale(g, 0.5f * T));
        }
        SFX(jump);
    }
    if (!s_throw.on) return;
    const Planet *P = &PL[s_throw.pl];
    Vec3 e = v3_sub(s_throw.p, P->c);
    s_throw.v = v3_sub(s_throw.v, v3_scale(v3_norm(e), GRAV * dt));
    s_throw.p = v3_add(s_throw.p, v3_scale(s_throw.v, dt));
    /* a hit? */
    if (s_throw.bomb) {
        int hit = v3_len(v3_sub(s_throw.p, P->c)) < P->r + 0.3f;
        if (s_throw.pl == EBOSS_PL && MW.st < MW_DIE && v3_len(v3_sub(s_throw.p, MW.head)) < 1.5f) hit = 1;
        for (int i = 0; i < s_nfoe && !hit; i++) {
            if (!s_foe[i].alive || s_foe[i].pl != s_throw.pl) continue;
            float ch, cr, top, fo;
            if (body(i, s_t, &ch, &cr, &top, &fo) < 0) continue;
            if (v3_len(v3_sub(v3_add(on_planet(s_throw.pl, s_foe[i].d, 0), v3_scale(s_foe[i].d, ch)), s_throw.p)) < cr + 0.3f) hit = 1;
        }
        if (hit) { s_throw.on = 0; explode(s_throw.pl, s_throw.p); }
        return;
    }
    if (fb_hit_by_snowball(s_throw.p)) { s_throw.on = 0; return; }
    for (int i = 0; i < s_nfoe; i++) {
        if (!s_foe[i].alive || s_foe[i].pl != s_throw.pl) continue;
        float ch, cr, top, fo;
        if (body(i, s_t, &ch, &cr, &top, &fo) < 0 && s_foe[i].type != F_POP) continue;
        Vec3 c = v3_add(v3_add(on_planet(s_throw.pl, s_foe[i].d, 0), v3_scale(s_foe[i].d, ch)), v3_scale(s_foe[i].f, fo));
        if (v3_len(v3_sub(c, s_throw.p)) < cr + 0.25f) {
            int ty = s_foe[i].type;
            if (ty == F_BIGSNOW || ty == F_THISTLE || ty == F_SPRINKLER || ty == F_BURR) { burst(s_throw.p); }      /* it just bounces off these */
            else if (ty == F_FROSTBITE && s_foe[i].hp > 1) { s_foe[i].hp = 1; burst(c); SND(snap); s_msg = "CRACK!"; s_msg_t = 0.8f; }
            else if (ty == F_ROLLO && s_foe[i].st == 2) { s_foe[i].st = 3; s_foe[i].tm = 0; burst(c); SND(bop); }   /* stopped mid-roll */
            else { foe_ko(i, c); s_msg = "SPLAT!"; s_msg_t = 0.6f; }
            s_throw.on = 0;
            /* the snow lands at its feet */
            for (int k = 0; k < NSB; k++) if (!s_sb[k].on) { s_sb[k].on = 1; s_sb[k].pl = s_throw.pl; s_sb[k].d = v3_norm(v3_sub(c, P->c)); break; }
            return;
        }
    }
    if (v3_len(v3_sub(s_throw.p, P->c)) < P->r + 0.2f) {
        s_throw.on = 0; burst(s_throw.p); SFX(land);
        for (int k = 0; k < NSB; k++) if (!s_sb[k].on) { s_sb[k].on = 1; s_sb[k].pl = s_throw.pl; s_sb[k].d = v3_norm(v3_sub(s_throw.p, P->c)); break; }
    }
}
static NOINL void snowballs_draw(void) {
    for (int i = 0; i < NSB; i++) {
        if (!s_sb[i].on || !shown(s_sb[i].pl) || v3_len(v3_sub(PL[s_sb[i].pl].c, s_cam)) > 50) continue;
        if (v3_dot(s_sb[i].d, v3_norm(v3_sub(s_cam, PL[s_sb[i].pl].c))) < -0.2f || behind_cam(on_planet(s_sb[i].pl, s_sb[i].d, 0))) continue;
        Mat3 m = frame_on(s_sb[i].d, v3(0, 0, 1));
        ball(on_planet(s_sb[i].pl, s_sb[i].d, 0.2f), 0.24f, &m, T_WHITE);
        if (((int)(s_t * 2 + i)) % 3 == 0) bb(on_planet(s_sb[i].pl, s_sb[i].d, 0.5f), &sparkle_img, 0, 0, 0, 0, 0.12f, MOTE_BLEND_ADD);
        add_shadow(s_sb[i].pl, s_sb[i].d, 0.25f);
    }
    if (s_throw.on) { Mat3 m = frame_on(v3_norm(v3_sub(s_throw.p, PL[s_throw.pl].c)), v3(0, 0, 1));
                      if (s_throw.bomb) draw_fizzle(v3_sub(s_throw.p, v3_scale(m.r[1], 0.36f)), &m, s_t, 1); else ball(s_throw.p, 0.24f, &m, T_WHITE); }
    if (N.carry == 2 && N.st != ST_FLY) {
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c)); Mat3 m = frame_on(up, N.fwd);
        draw_fizzle(v3_add(N.pos, v3_scale(up, 1.25f)), &m, s_t * (1.0f + (3.0f - s_fuse)), 1);
    }
    if (N.carry == 1 && N.st != ST_FLY) {
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c)); Mat3 m = frame_on(up, N.fwd);
        ball(v3_add(N.pos, v3_scale(up, 1.5f)), 0.26f, &m, T_WHITE);
    }
    if (N.frozen > 0) {                              /* frozen stiff: shards of ice round her */
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c)); Mat3 m = frame_on(up, N.fwd);
        for (int k = 0; k < 7; k++) { float a = k * 0.8976f; spike_at(at(N.pos, &m, cosf(a) * 0.42f, 0.1f + 0.25f * (k & 1), sinf(a) * 0.42f), v3_add(up, v3_scale(v3_add(v3_scale(m.r[0], cosf(a)), v3_scale(m.r[2], sinf(a))), 0.4f)), m.r[2], 0.7f); }
    }
}
/* one baddie's thinking for a frame: each galaxy's kinds in a function of their own, so no one
 * function's frame holds every kind's working (the Thumby Color's stack is 4 KB) */
static NOINL int foe_think_garden(int i, int pl, float dt, float t, float r, Vec3 nup, float nh, Vec3 to, float dist) {
    Vec3 *d = &s_foe[i].d, *f = &s_foe[i].f;
    (void)pl; (void)dt; (void)t; (void)r; (void)nup; (void)nh; (void)to; (void)dist; (void)d; (void)f;
        switch (s_foe[i].type) {
        case F_BUMBLE: {
            /* 0 patrol: circles. 1 chase: drifts after you, slowly. 2 wind-up: rises and shakes.
             * 3 sting: dives at where you were. 4 back up, and a rest before it chases again. */
            float side = v3_dot(to, v3_cross(*d, *f));
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm, *hv = &s_foe[i].hv;
            *tm += dt;
            if (*st == 0) {
                slide(d, f, r, 1.6f, 0.55f, dt); *hv += (1.3f + 0.1f * sinf(t * 3) - *hv) * fminf(1, 3 * dt);
                if (dist < 8.0f && N.st != ST_FLY) { *st = 1; *tm = 0; }
            } else if (*st == 1) {
                slide(d, f, r, dist > 1.1f ? 1.3f : 0, side > 0 ? 2.2f : -2.2f, dt);
                *hv += (1.3f + 0.1f * sinf(t * 3) - *hv) * fminf(1, 3 * dt);
                if (dist > 11.0f || N.st == ST_FLY) { *st = 0; *tm = 0; }
                else if (dist < 1.6f && *tm > 1.0f) { *st = 2; *tm = 0; s_foe[i].aim = nup; }
            } else if (*st == 2) {
                *hv += (1.75f - *hv) * fminf(1, 6 * dt);
                slide(d, f, r, 0, side > 0 ? 3.0f : -3.0f, dt);
                if (*tm > 0.55f) { *st = 3; *tm = 0; s_foe[i].aim = nup; SND(alert); }
            } else if (*st == 3) {
                /* the dive: down and across to where you stood */
                float a = ang_between(*d, s_foe[i].aim) * r;
                if (a > 0.05f) { Vec3 g = v3_norm(v3_sub(s_foe[i].aim, v3_scale(*d, v3_dot(s_foe[i].aim, *d))));
                                 *d = v3_norm(v3_add(*d, v3_scale(g, fminf(a, 6.0f * dt) / r))); }
                *hv += (0.45f - *hv) * fminf(1, 10 * dt);
                if (*tm > 0.4f) { *st = 4; *tm = 0; }
            } else {
                *hv += (1.3f - *hv) * fminf(1, 2 * dt);
                if (*tm > 1.4f) { *st = 1; *tm = 0; }
            }
            break;
        }
        case F_CLUNK: {
            /* 0 wander. 1 spotted you: turns to you and wiggles. 2 charge, straight on.
             * 3 dizzy: a rest before it can spot you again. */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            if (*st == 0) {
                slide(d, f, r, 0.8f, 0.4f * sinf(t * 0.3f), dt);
                if (dist < 6.0f && N.st != ST_FLY) { *st = 1; *tm = 0; SND(alert); }
            } else if (*st == 1) {
                slide(d, f, r, 0, side > 0 ? 3.0f : -3.0f, dt);
                if (*tm > 0.8f) { *st = 2; *tm = 0; }
            } else if (*st == 2) {
                slide(d, f, r, 4.5f, side > 0 ? 0.35f : -0.35f, dt);
                if (*tm > 2.0f) { *st = 3; *tm = 0; }
            } else {
                slide(d, f, r, 0, 2.0f, dt);                                 /* spins on the spot, dizzy */
                if (*tm > 1.2f) { *st = 0; *tm = 0; }
            }
            break;
        }
        case F_SNAPPER: {
            /* rooted. Faces you; 1 when you are close in front, pulls its head back and shakes,
             * 2 snaps out a long way, 3 holds, 4 draws back; then a short rest. */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm, *hv = &s_foe[i].hv;
            float side = v3_dot(to, v3_cross(*d, *f));
            float ahead = v3_dot(v3_norm(to), *f);
            *tm += dt;
            if (*st == 0) {
                if (dist < 6.0f) slide(d, f, r, 0, side > 0 ? 2.0f : -2.0f, dt);
                *hv += (0 - *hv) * fminf(1, 6 * dt);
                if (dist < 2.1f && ahead > 0.6f && *tm > 0.6f) { *st = 1; *tm = 0; }
            } else if (*st == 1) {
                *hv = -0.22f + 0.04f * sinf(*tm * 60);
                if (*tm > 0.45f) { *st = 2; *tm = 0; SND(snap); }
            } else if (*st == 2) {
                *hv = -0.22f + 1.52f * fminf(1, *tm / 0.12f);           /* out to 1.3 m: reaches all it set off for */
                if (*tm > 0.12f) { *st = 3; *tm = 0; }
            } else if (*st == 3) {
                if (*tm > 0.3f) { *st = 4; *tm = 0; }
            } else {
                *hv = 1.3f * (1 - fminf(1, *tm / 0.6f));
                if (*tm > 0.6f) { *st = 0; *tm = 0; }
            }
            break;
        }
        case F_SHELLBY:
            slide(d, f, r, 0.45f, 0.25f, dt);
            /* the slime trail */
            s_slime_t -= dt;
            if (s_slime_t <= 0) { s_slime_t = 0.5f; s_slime[s_nslime % NSLIME] = *d; s_nslime++; }
            break;
        case F_BURR: slide(d, f, r, 2.8f, 0.15f, dt); break;
        case F_POP: {
            /* 0 hidden underground (nothing shows). When you come near it tunnels under where you
             * stand: 1 the ground there shakes and heaps up, 2 it bursts out (and throws you if you
             * are still on it), stays up to be bopped, 3 sinks away, and rests. */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            *tm += dt;
            if (*st == 0) {
                if (dist < 6.0f && *tm > 1.8f && N.st == ST_WALK) { *st = 1; *tm = 0; *d = nup; s_foe[i].f = frame_on(nup, N.fwd).r[2]; *f = v3_scale(s_foe[i].f, -1);
                    if (mote->rumble) mote->rumble(0.35f, 900); }
            } else if (*st == 1) {
                if (*tm > 1.0f) {
                    *st = 2; *tm = 0; SFX(popup); burst(on_planet(pl, *d, 0.2f));
                    float under = ang_between(nup, *d) * r;
                    if (under < 0.7f && nh < 0.4f) hurt(on_planet(pl, *d, 0));
                }
            } else if (*st == 2) {
                if (*tm > 2.2f) { *st = 3; *tm = 0; }
            } else {
                if (*tm > 0.4f) { *st = 0; *tm = 0; }
            }
            break;
        }
        default: break;
        }
    return 0;                      /* (1: nothing more for this one this frame) */
}
static NOINL int foe_think_frost(int i, int pl, float dt, float t, float r, Vec3 nup, float nh, Vec3 to, float dist) {
    Vec3 *d = &s_foe[i].d, *f = &s_foe[i].f;
    (void)pl; (void)dt; (void)t; (void)r; (void)nup; (void)nh; (void)to; (void)dist; (void)d; (void)f;
        switch (s_foe[i].type) {
        case F_SLIDEY: {
            /* 0 waddles about; seeing you: 1 crouches and wiggles, 2 belly-slides straight at you,
             * 3 gets up (bop it now), then back to waddling */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            if (*st == 0) { slide(d, f, r, 0.6f, dist < 8 ? (side > 0 ? 2.0f : -2.0f) : 0.3f * sinf(t * 0.4f), dt);
                            if (dist < 8.0f && *tm > 1.6f && N.st != ST_FLY) { *st = 1; *tm = 0; } }
            else if (*st == 1) { slide(d, f, r, 0, side > 0 ? 3.0f : -3.0f, dt); if (*tm > 0.45f) { *st = 2; *tm = 0; SFX(land); } }
            else if (*st == 2) { slide(d, f, r, 6.0f, 0, dt); if (*tm > 1.4f) { *st = 3; *tm = 0; } }
            else if (*tm > 1.0f) { *st = 0; *tm = 0; }
            break;
        }
        case F_FROSTBITE: {
            /* trundles after you when you are near; its icy shell freezes you if you touch it */
            float side = v3_dot(to, v3_cross(*d, *f));
            if (dist < 7.0f) slide(d, f, r, 0.9f, side > 0 ? 1.5f : -1.5f, dt);
            else slide(d, f, r, 0.4f, 0.3f * sinf(t * 0.3f), dt);
            break;
        }
        case F_FLURRY: {
            /* 0 circles high; near you: 1 rises and hovers, 2 dives at where you were,
             * 3 lingers low (bop it now), 4 climbs back up */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm, *hv = &s_foe[i].hv;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            if (*st == 0) { slide(d, f, r, 2.0f, dist < 9 ? (side > 0 ? 1.2f : -1.2f) : 0.8f, dt); *hv += (1.7f - *hv) * fminf(1, 3 * dt);
                            if (dist < 5.0f && *tm > 1.2f && N.st != ST_FLY) { *st = 1; *tm = 0; } }
            else if (*st == 1) { *hv += (2.3f - *hv) * fminf(1, 5 * dt); slide(d, f, r, 0, side > 0 ? 3.0f : -3.0f, dt);
                                 if (*tm > 0.5f) { *st = 2; *tm = 0; s_foe[i].aim = nup; SND(alert); } }
            else if (*st == 2) { float a = ang_between(*d, s_foe[i].aim) * r;
                                 if (a > 0.05f) { Vec3 g = v3_norm(v3_sub(s_foe[i].aim, v3_scale(*d, v3_dot(s_foe[i].aim, *d))));
                                                  *d = v3_norm(v3_add(*d, v3_scale(g, fminf(a, 7.0f * dt) / r))); }
                                 *hv += (0.45f - *hv) * fminf(1, 8 * dt); if (*tm > 0.5f) { *st = 3; *tm = 0; } }
            else if (*st == 3) { if (*tm > 1.1f) { *st = 4; *tm = 0; } }
            else { *hv += (1.7f - *hv) * fminf(1, 2 * dt); if (*tm > 1.0f) { *st = 0; *tm = 0; } }
            break;
        }
        case F_ROLLO: {
            /* 0 pootles about; seeing you: 1 curls up, 2 rolls at you, growing (jump it!),
             * 3 uncurls dizzy (bop it now) */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            if (*st == 0) { s_foe[i].size = 1; slide(d, f, r, 0.5f, 0.4f * sinf(t * 0.5f), dt);
                            if (dist < 8.0f && *tm > 1.5f && N.st != ST_FLY) { *st = 1; *tm = 0; } }
            else if (*st == 1) { slide(d, f, r, 0, side > 0 ? 3.0f : -3.0f, dt); if (*tm > 0.5f) { *st = 2; *tm = 0; } }
            else if (*st == 2) { slide(d, f, r, 4.5f, side > 0 ? 0.25f : -0.25f, dt); s_foe[i].size = 1.0f + 0.25f * *tm;
                                 if (*tm > 2.6f) { *st = 3; *tm = 0; burst(on_planet(pl, *d, 0.5f)); } }
            else if (*tm > 2.2f) { *st = 0; *tm = 0; }
            break;
        }
        case F_PUFFLE: {
            /* floats near home, turning to face you; every so often it blows a freezing gust that
             * pushes you along (towards the thin ice, over the edge of things) */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            slide(d, f, r, 0, side > 0 ? 1.5f : -1.5f, dt);
            if (*st == 0) { if (*tm > 2.0f && dist < 7.0f) { *st = 1; *tm = 0; SFX(sprinkler); } }
            else {
                float ahead = v3_dot(v3_norm(to), *f);
                if (dist < 6.5f && ahead > 0.6f && N.st != ST_FLY) {
                    Vec3 push = v3_sub(*f, v3_scale(nup, v3_dot(*f, nup)));
                    N.vt = v3_add(N.vt, v3_scale(push, 9.0f * dt));
                }
                if (*tm > 2.0f) { *st = 0; *tm = 0; }
            }
            break;
        }
        case F_BIGSNOW:
            /* rolls round and round the planet, growing, until it crumbles and starts again small */
            slide(d, f, r, 2.6f, 0.08f, dt);
            s_foe[i].size += 0.08f * dt;
            if (s_foe[i].size > 1.5f) { burst(on_planet(pl, *d, 1.0f)); s_foe[i].size = 0.6f; }
            break;
        case F_ICEPINE: {
            /* a snowy pine hung with icicles: linger under it and one drops (its shadow grows first) */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            *tm += dt;
            Vec3 drop = v3_norm(v3_add(*d, v3_scale(*f, 0.85f / r)));
            if (*st == 0) { if (ang_between(nup, *d) * r < 1.7f && N.st == ST_WALK) { *st = 1; *tm = 0; s_foe[i].aim = drop; } }
            else if (*st == 1) {
                if (*tm > 1.2f) {
                    if (ang_between(s_foe[i].aim, nup) * r < 0.55f && nh < 0.5f) hurt(on_planet(pl, s_foe[i].aim, 0));
                    burst(on_planet(pl, s_foe[i].aim, 0.2f)); SND(acorn);
                    *st = 2; *tm = 0;
                }
            } else if (*tm > 2.5f) { *st = 0; *tm = 0; }
            /* its trunk is solid */
            Vec3 tp = on_planet(pl, *d, 0), dd = v3_sub(N.pos, tp);
            Vec3 fl = v3_sub(dd, v3_scale(nup, v3_dot(dd, nup)));
            float l = v3_len(fl);
            if (l < 0.35f && l > 1e-4f) N.pos = v3_add(N.pos, v3_scale(fl, (0.35f - l) / l));
            return 1;
        }
        case F_BEAM: {
            /* an arc of aurora light from pole to pole (d), sweeping round; jump it as it passes */
            Mat3 fr = frame_on(*d, *f);
            float ph = s_t * 0.45f + s_foe[i].ph;
            Vec3 nrm = v3_add(v3_scale(fr.r[0], -sinf(ph)), v3_scale(fr.r[2], cosf(ph)));    /* the arc's plane */
            Vec3 tow = v3_add(v3_scale(fr.r[0], cosf(ph)), v3_scale(fr.r[2], sinf(ph)));      /* its side of the planet */
            float off = fabsf(v3_dot(nup, nrm)) * r;
            if (off < 0.3f && v3_dot(nup, tow) > 0 && fabsf(v3_dot(nup, *d)) < 0.88f && nh < 0.95f && N.st != ST_FLY) hurt(N.pos);
            return 1;
        }
        default: break;
        }
    return 0;                      /* (1: nothing more for this one this frame) */
}
static NOINL int foe_think_ember(int i, int pl, float dt, float t, float r, Vec3 nup, float nh, Vec3 to, float dist) {
    Vec3 *d = &s_foe[i].d, *f = &s_foe[i].f;
    (void)pl; (void)dt; (void)t; (void)r; (void)nup; (void)nh; (void)to; (void)dist; (void)d; (void)f;
        switch (s_foe[i].type) {
        case F_CINDER: {
            float side = v3_dot(to, v3_cross(*d, *f));
            if (dist < 6.0f) slide(d, f, r, 1.1f, side > 0 ? 1.8f : -1.8f, dt);
            else slide(d, f, r, 0.5f, 0.4f * sinf(t * 0.4f), dt);
            break;
        }
        case F_SPITTER: {
            /* keeps its distance, faces you; every so often puffs its cheeks and spits a fireball */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            *tm += dt;
            slide(d, f, r, dist < 3.0f ? -0.8f : 0.2f, side > 0 ? 2.0f : -2.0f, dt);
            if (*st == 0) { s_foe[i].hv += (0 - s_foe[i].hv) * fminf(1, 6 * dt); if (dist < 10.0f && *tm > 2.4f && N.st != ST_FLY) { *st = 1; *tm = 0; } }
            else { s_foe[i].hv = fminf(1, *tm / 0.6f);
                   if (*tm > 0.65f) { fire_launch(pl, on_planet(pl, *d, 0.5f), nup, 0.9f); SFX(jump); *st = 0; *tm = 0; } }
            break;
        }
        case F_FLICKER: {
            float side = v3_dot(to, v3_cross(*d, *f));
            slide(d, f, r, dist < 9 ? 1.7f : 0.8f, (dist < 9 ? (side > 0 ? 2.2f : -2.2f) : 0) + 2.0f * sinf(t * 3.1f), dt);
            break;
        }
        case F_MAGMITE: {
            /* 0 out and about; you come near: 1 it hides (just a rock) and peeks out again 2 a moment
             * later (bop it then), back in if you're still there */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            *tm += dt;
            if (*st == 0) { slide(d, f, r, 0.5f, 0.5f * sinf(t * 0.6f), dt); if (dist < 3.2f) { *st = 1; *tm = 0; } }
            else if (*st == 1) { if (*tm > 1.8f) { *st = 2; *tm = 0; } }
            else if (*tm > 1.1f) { *st = dist < 3.2f ? 1 : 0; *tm = 0; }
            break;
        }
        case F_FIZZLE: {
            /* waddles after you; bopped, its fuse is lit: grab it and throw it (B) before it goes off */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float side = v3_dot(to, v3_cross(*d, *f));
            if (*st == 0) { if (dist < 8.0f) slide(d, f, r, 1.3f, side > 0 ? 2.0f : -2.0f, dt); else slide(d, f, r, 0.4f, 0.5f * sinf(t * 0.5f), dt); }
            else {
                *tm += dt;
                if (*tm > 3.0f) { s_foe[i].alive = 0; explode(pl, on_planet(pl, *d, 0.4f)); }
            }
            break;
        }
        case F_LEAPER: {
            /* a fireball leaps out of the lava every few seconds, the lava glowing before it does */
            float *tm = &s_foe[i].tm;
            *tm += dt;
            if (*tm > 3.2f) {
                *tm = 0;
                Vec3 out = v3_norm(v3_sub(*d, pond_dir(pl)));
                if (v3_len(out) < 1e-3f) out = *f;
                Vec3 land = v3_norm(v3_add(*d, v3_scale(v3_norm(v3_sub(out, v3_scale(*d, v3_dot(out, *d)))), 2.2f / r)));
                fire_launch(pl, on_planet(pl, *d, 0.1f), land, 1.1f);
            }
            return 1;
        }
        case F_VENT: {
            /* rumbles, then a column of fire */
            float ph = fmodf(t, 4.5f);
            s_foe[i].st = ph < 1.4f ? 0 : ph < 2.4f ? 1 : ph < 3.6f ? 2 : 0;
            if (s_foe[i].st == 2) {
                Vec3 rel = v3_sub(N.pos, on_planet(pl, *d, 0));
                float h = v3_dot(rel, *d), fl = v3_len(v3_sub(rel, v3_scale(*d, h)));
                if (fl < 0.75f && h < 4.0f) hurt(on_planet(pl, *d, 0.5f));
            }
            return 1;
        }
        case F_EBOULDER: slide(d, f, r, 2.4f, 0.06f, dt); break;
        case F_METEOR: {
            /* burning rocks fall from the sky near you, each with a shadow growing where it'll land */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            *tm += dt;
            if (*st == 0) { if (*tm > 2.2f && N.st != ST_FLY) {
                    uint32_t h = hash32((uint32_t)(s_t * 1000));
                    Mat3 nm = frame_on(nup, v3(0, 0, 1));
                    float a = (h & 1023) / 162.9f, rr = ((h >> 10) & 255) / 255.0f * 2.4f;
                    s_foe[i].aim = v3_norm(v3_add(nup, v3_scale(v3_add(v3_scale(nm.r[0], cosf(a)), v3_scale(nm.r[2], sinf(a))), rr / r)));
                    *st = 1; *tm = 0; } }
            else if (*tm > 1.4f) {
                if (ang_between(nup, s_foe[i].aim) * r < 0.85f && nh < 0.6f) hurt(on_planet(pl, s_foe[i].aim, 0));
                burst(on_planet(pl, s_foe[i].aim, 0.2f)); SND(acorn); if (mote->rumble) mote->rumble(0.4f, 100);
                *st = 0; *tm = 0;
            }
            return 1;
        }
        case F_THINICE: {
            /* thin ice: it cracks while you stand on it, and gives way after a moment; it freezes over again */
            uint8_t *st = &s_foe[i].st; float *tm = &s_foe[i].tm;
            float on = ang_between(nup, *d) * r < 1.0f && nh < 0.05f && N.st == ST_WALK;
            if (*st == 0) { if (on) { s_foe[i].hv += dt; if (s_foe[i].hv > 1.1f) { *st = 1; *tm = 0; SND(splash); hurt(on_planet(pl, *d, 0)); N.vu = 7; N.st = ST_AIR; } }
                            else s_foe[i].hv = fmaxf(0, s_foe[i].hv - dt * 0.3f); }
            else { *tm += dt; if (*tm > 4.0f) { *st = 0; s_foe[i].hv = 0; } }
            return 1;
        }
        default: break;
        }
    return 0;                      /* (1: nothing more for this one this frame) */
}
static NOINL void foes_update(float dt) {
    if (s_grace > 0) s_grace -= dt;
#ifdef MOTE_HOST
    if (getenv("NOVA_FOETEST")) { static int fr; if (++fr % 5 == 0) fprintf(stderr, "foe st %d tm %.2f hv %.2f dist %.2f hearts %d alive %d\n",
        s_foe[0].st, s_foe[0].tm + 100 * s_foe[0].hp + 1000 * N.carry + 10000 * (N.frozen > 0), s_foe[0].hv, ang_between(v3_norm(v3_sub(N.pos, PL[N.pl].c)), s_foe[0].d) * PL[N.pl].r, N.hearts, s_foe[0].alive); }
#endif
    if (N.inv > 0) N.inv -= dt;
    N.slip = 0;
    int pl = N.pl;
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[pl].c));
    float nh = v3_len(v3_sub(N.pos, PL[pl].c)) - PL[pl].r;
    for (int i = 0; i < s_nfoe; i++) {
        if (s_foe[i].pl != pl || !s_foe[i].alive) continue;
        if (s_foe[i].type == F_FIZZLE && s_foe[i].st == 1 && !N.carry && N.st != ST_FLY &&
            v3_len(v3_sub(on_planet(pl, s_foe[i].d, 0.36f), v3_add(N.pos, v3_scale(nup, 0.4f)))) < 0.8f) {
            /* you pick the lit Fizzle up: its fuse keeps burning */
            s_foe[i].alive = 0; N.carry = 2; s_fuse = 3.0f - s_foe[i].tm; SND(confirm);
            continue;
        }
        float t = s_t + s_foe[i].ph, r = PL[pl].r;
        Vec3 *d = &s_foe[i].d, *f = &s_foe[i].f;
        /* where Nova is, along this planet's surface */
        Vec3 to = v3_sub(nup, v3_scale(*d, v3_dot(nup, *d)));
        float dist = ang_between(nup, *d) * r;
        int ty = s_foe[i].type;
        if (ty >= F_CINDER || ty == F_THINICE ? foe_think_ember(i, pl, dt, t, r, nup, nh, to, dist) :
            ty >= F_SLIDEY ? foe_think_frost(i, pl, dt, t, r, nup, nh, to, dist) : foe_think_garden(i, pl, dt, t, r, nup, nh, to, dist)) continue;
        /* touching Nova? */
        float ch, cr, top, fo;
        int kind = body(i, t, &ch, &cr, &top, &fo);
        if (kind < 0 || N.st == ST_FLY) continue;
        Vec3 base = on_planet(pl, *d, 0);
        Vec3 c = v3_add(v3_add(base, v3_scale(*d, ch)), v3_scale(*f, fo));
        Vec3 nc = v3_add(N.pos, v3_scale(nup, 0.45f));
        Vec3 rel = v3_sub(nc, c);
        float flat = v3_len(v3_sub(rel, v3_scale(*d, v3_dot(rel, *d))));
        if (kind == 2) {                                  /* a sprinkler: when it's on, up you go */
            if (sinf(t * 1.2f) > -0.2f && flat < 0.75f && nh < 0.6f) { SFX(sprinkler); N.vu = 11.0f; N.st = ST_AIR; N.flapped = 0; s_msg = "WHOOSH!"; s_msg_t = 0.8f; }
            continue;
        }
        float feet = v3_dot(v3_sub(N.pos, base), *d);
        if (kind == 1 && N.vu < 0 && N.inv < 0.8f && feet > top - 0.35f && flat < cr + 0.3f) {   /* not straight after a hit */
            /* a bop on the head */
            if (s_foe[i].type == F_CINDER && s_foe[i].hp > 1) { s_foe[i].hp = 1; burst(c); SFX(sprinkler); s_msg = "FIZZ!"; s_msg_t = 0.6f; }
            else if (s_foe[i].type == F_FIZZLE) { s_foe[i].st = 1; s_foe[i].tm = 0; SFX(popup); s_msg = "IT'S LIT! GRAB IT!"; s_msg_t = 1.2f; }
            else foe_ko(i, c);
            N.vu = 6.5f; N.st = ST_AIR; N.flapped = 0;
            s_msg = "BOP!"; s_msg_t = 0.6f;
            continue;
        }
        if (v3_len(rel) < cr + 0.3f) {
            if (s_foe[i].type == F_FROSTBITE && s_foe[i].hp > 1 && N.inv <= 0) { N.frozen = 1.0f; s_msg = "BRR! FROZEN!"; s_msg_t = 1.0f; }
            hurt(c);
        }
    }
    if (is_frost(pl) && N.st == ST_WALK && on_water(pl, nup)) N.slip = 1;     /* the frozen pond */
    if (is_ember(pl)) {
        fires_update(dt, nup);
        /* lava burns: you're thrown up out of it */
        if (N.st == ST_WALK && (on_water(pl, nup) || s_lava[pl][img_index(nup, PL[pl].tex)]) && ang_between(nup, dir3(START[pl])) * PL[pl].r > 1.6f) {
            hurt(N.pos);
            N.vu = 9.0f; N.st = ST_AIR; N.flapped = 0; SND(splash);
        }
    }
    /* on Shellby's slime? */
    if (s_slime_pl == pl && N.st == ST_WALK)
        for (int k = 0; k < NSLIME && k < s_nslime; k++) if (ang_between(nup, s_slime[k]) * PL[pl].r < 0.45f) N.slip = 1;
    /* acorns: stand under a tree and one may drop */
    if (s_acorn_cd > 0) s_acorn_cd -= dt;
    if (s_acorn.tree < 0 && s_acorn_cd <= 0 && N.st == ST_WALK && pl == 2) {
        for (int i = 0; i < NTREE; i++) {
            if (TREES[i].pl != pl) continue;
            Vec3 td = v3_norm(v3(TREES[i].x, TREES[i].y, TREES[i].z));
            if (ang_between(td, nup) * PL[pl].r < 1.6f) { s_acorn.tree = i; s_acorn.t = 0; break; }
        }
    }
    if (s_acorn.tree >= 0) {
        s_acorn.t += dt;
        if (s_acorn.t > 1.3f) {
            Vec3 td = v3_norm(v3(TREES[s_acorn.tree].x, TREES[s_acorn.tree].y, TREES[s_acorn.tree].z));
            Vec3 m0 = frame_on(td, v3(0, 0, 1)).r[0];
            Vec3 drop = v3_norm(v3_add(td, v3_scale(m0, 0.7f / PL[pl].r)));
            if (ang_between(drop, nup) * PL[pl].r < 0.55f && nh < 0.5f) hurt(on_planet(pl, drop, 0));
            burst(on_planet(pl, drop, 0.2f));
            SND(acorn);
            s_acorn.tree = -1; s_acorn_cd = 2.5f;
        }
    }
}
static NOINL void foes_draw(void) {
    for (int i = 0; i < s_nfoe; i++) {
        if (!s_foe[i].alive) continue;
        int pl = s_foe[i].pl;
        if (!shown(pl) || v3_len(v3_sub(PL[pl].c, s_cam)) > 60) continue;
        Vec3 d = s_foe[i].d;
        if (s_foe[i].type == F_METEOR) {              /* a burning rock on its way down, its shadow growing */
            if (s_foe[i].st == 1 && pl == s_cur_pl) {
                float u = s_foe[i].tm / 1.4f;
                Vec3 p = on_planet(pl, s_foe[i].aim, 0.3f + 9.0f * (1 - u));
                fireball_at(pl, p, v3_scale(s_foe[i].aim, -6), 0.9f, s_t);
                add_shadow(pl, s_foe[i].aim, 0.2f + 0.6f * u);
            }
            continue;
        }
        if (s_foe[i].type == F_BEAM) {
            Mat3 fr = frame_on(d, s_foe[i].f);
            float ph = s_t * 0.45f + s_foe[i].ph;
            Vec3 tow = v3_add(v3_scale(fr.r[0], cosf(ph)), v3_scale(fr.r[2], sinf(ph)));
            /* the arc from near one pole to near the other, through `tow` */
            for (int k = 0; k < 22; k++) {
                float a0 = 0.5f + k * 0.0985f, a1 = a0 + 0.0985f;
                Vec3 d0 = v3_add(v3_scale(d, cosf(a0)), v3_scale(tow, sinf(a0))), d1 = v3_add(v3_scale(d, cosf(a1)), v3_scale(tow, sinf(a1)));
                if (v3_dot(d0, v3_norm(v3_sub(s_cam, PL[pl].c))) < -0.2f) continue;
                for (int hh = 0; hh < 10; hh++) {
                    float h = 0.08f + 0.09f * hh + 0.04f * sinf(a0 * 5 + s_t * 3 + hh);
                    uint16_t col = mix565(MOTE_RGB565(110, 255, 190), MOTE_RGB565(255, 150, 230), hh / 9.0f);
                    mote->scene_add_line(on_planet(pl, d0, h), on_planet(pl, d1, h), col);
                }
            }
            continue;
        }
        if (v3_dot(d, v3_norm(v3_sub(s_cam, PL[pl].c))) < -0.3f) continue;     /* round the back */
        Vec3 base = on_planet(pl, d, 0);
        if (behind_cam(base)) continue;
        Mat3 m = frame_on(d, s_foe[i].f);
        float t = s_t + s_foe[i].ph;
        if (s_foe[i].type >= F_SLIDEY) {
            int st = s_foe[i].st; float tm = s_foe[i].tm;
            switch (s_foe[i].type) {
            case F_SLIDEY:
                if (st == 1) m = roll_frame(&m, 0.3f * sinf(tm * 30));
                draw_slidey(base, &m, t, st == 2); break;
            case F_FROSTBITE: draw_frostbite(base, &m, t, s_foe[i].hp < 2); break;
            case F_FLURRY:
                if (st == 1) base = v3_add(base, v3_scale(m.r[0], 0.05f * sinf(tm * 60)));
                draw_flurry(base, &m, t, s_foe[i].hv - 0.1f); break;
            case F_ROLLO:
                if (st == 3) m = frame_on(d, v3_add(m.r[2], v3_scale(m.r[0], sinf(tm * 8))));      /* dizzy: wobbling round */
                draw_rollo(base, &m, t * (st == 2 ? 2.0f : 1.0f), st == 1 || st == 2, s_foe[i].size); break;
            case F_PUFFLE: draw_puffle(base, &m, t, st == 1); break;
            case F_CINDER: draw_cinderbug(base, &m, t, s_foe[i].hp < 2); break;
            case F_SPITTER: draw_spitter(base, &m, t, s_foe[i].hv); break;
            case F_FLICKER: draw_flicker(base, &m, t); break;
            case F_MAGMITE: draw_magmite(base, &m, t, st == 1); break;
            case F_FIZZLE: draw_fizzle(base, &m, st == 1 ? t * (1 + tm) : t, st == 1); break;
            case F_EBOULDER: { Mat3 rm = pitch_frame(&m, s_t * 3); toon_model(&magmarock_a, at(base, &m, 0, 0.6f, 0), &rm, 1.5f); break; }
            case F_LEAPER:                                   /* the lava glows before a fireball leaps */
                if (tm > 2.3f) bb(on_planet(pl, d, 0.2f), &glow_img, 0, 0, 0, 0, 1.0f + 1.5f * (tm - 2.3f), MOTE_BLEND_ADD);
                continue;
            case F_VENT:
                ball(at(base, &m, 0, -0.15f, 0), 0.45f, &m, T_CRUSTTEX);
                if (st == 1) { base = v3_add(base, v3_scale(m.r[0], 0.04f * sinf(s_t * 60))); flame_at(at(base, &m, 0, 0.45f, 0), 0.5f, t);
                               if (((int)(s_t * 15)) % 2 == 0) part_emit(pl, at(base, &m, 0, 0.3f, 0), v3(sinf(s_t * 9) * 1.5f, 2.5f, cosf(s_t * 7) * 1.5f), 0.5f, 0.16f); }
                if (st == 2) for (int q = 0; q < 5; q++) flame_at(at(base, &m, 0.1f * sinf(q * 2.0f + s_t * 5), 0.5f + q * 0.75f, 0), 1.5f - q * 0.12f, t + q * 0.2f);
                continue;
            case F_BIGSNOW: draw_bigsnowball(base, &m, s_t * 2.6f / s_foe[i].size, s_foe[i].size); break;
            case F_ICEPINE: {
                toon_mesh(&trunk_mesh, base, &m, 0.7f);
                for (int k = 0; k < 3; k++) {
                    float y = 0.65f + 0.48f * k, rr = 0.62f - 0.15f * k;
                    ball(at(base, &m, 0, y, 0), rr, &m, T_PINE);
                    ball(at(base, &m, 0.1f * rr, y + rr * 0.55f, 0.05f * rr), rr * 0.6f, &m, T_WHITE);
                    for (int q = 0; q < 2; q++) { float a = q * 3.1416f + k * 1.05f; spike_at(at(base, &m, cosf(a) * rr * 0.9f, y - rr * 0.3f, sinf(a) * rr * 0.9f), v3_scale(m.r[1], -1), m.r[2], 0.5f + 0.1f * q); }
                }
                if (st == 1) {                       /* one falling, its shadow growing */
                    float ph = tm / 1.2f, h = 1.7f * (1 - ph * ph);
                    Mat3 am = frame_on(s_foe[i].aim, v3(0, 0, 1));
                    spike_at(at(on_planet(pl, s_foe[i].aim, 0), &am, 0, 0.1f + h, 0), v3_scale(am.r[1], -1), am.r[2], 0.6f);
                    add_shadow(pl, s_foe[i].aim, 0.12f + 0.3f * ph);
                }
                add_shadow(pl, d, 0.7f);
                continue;
            }
            case F_THINICE: {
                float crack = st ? 1 : s_foe[i].hv / 1.1f;
                if (st == 1) { ball(at(base, &m, 0, -1.9f, 0), 2.0f, &m, T_ICEDEEP); continue; }   /* broken through: dark water */
                ball(at(base, &m, 0, -1.94f, 0), 2.0f, &m, T_ICE);                              /* a glassy sheet */
                int nk = 3 + (int)(crack * 5);
                for (int k = 0; k < nk; k++) {
                    float a = k * 0.8976f + 0.2f, L = 0.35f + 0.6f * crack;
                    mote->scene_add_line(at(base, &m, 0, 0.07f, 0), at(base, &m, cosf(a) * L, 0.07f, sinf(a) * L), MOTE_RGB565(255, 255, 255));
                    mote->scene_add_line(at(base, &m, cosf(a) * L, 0.07f, sinf(a) * L), at(base, &m, cosf(a + 0.35f) * L * 1.3f, 0.07f, sinf(a + 0.35f) * L * 1.3f), MOTE_RGB565(70, 120, 200));
                }
                continue;
            }
            default: break;
            }
            add_shadow(pl, d, s_foe[i].type == F_FLURRY || s_foe[i].type == F_PUFFLE ? 0.3f : s_foe[i].type == F_BIGSNOW ? s_foe[i].size : 0.42f);
            continue;
        }
        static const DrawFn FN[F_NTYPE] = { draw_bumble, draw_clunk, draw_snapper, draw_shellby, draw_pop, draw_burr, draw_thistles, draw_sprinkler };
        int st = s_foe[i].st; float tm = s_foe[i].tm;
        s_pose.on = 1; s_pose.h = s_foe[i].hv; s_pose.lunge = s_foe[i].hv; s_pose.up = 0; s_pose.mound = 0;
        switch (s_foe[i].type) {
        case F_BUMBLE:
            if (st == 2) base = v3_add(base, v3_scale(m.r[0], 0.05f * sinf(tm * 70)));        /* shaking: about to sting */
            if (st == 3) m = frame_on(d, v3_add(s_foe[i].f, v3_scale(d, -0.8f)));              /* nose down in the dive */
            break;
        case F_CLUNK:
            if (st == 1) {                                                                     /* the wiggle, and a hop */
                float w = 0.45f * sinf(tm * 26);
                m = frame_on(d, v3_add(m.r[2], v3_scale(m.r[0], w)));
                m = roll_frame(&m, 0.25f * sinf(tm * 26 + 1));
                base = v3_add(base, v3_scale(d, 0.12f * fabsf(sinf(tm * 13))));
            } else if (st == 3) base = v3_add(base, v3_scale(d, 0.03f * fabsf(sinf(tm * 20))));
            break;
        case F_POP:
            if (st == 0) { s_pose.on = 0; continue; }                                          /* underground */
            if (st == 1) {                                                                     /* the warning */
                s_pose.mound = 0.3f + 0.7f * fminf(1, tm / 1.0f); s_pose.up = 0;
                base = v3_add(base, v3_scale(m.r[0], 0.06f * sinf(tm * 55)));
                if (((int)(tm * 12)) != ((int)((tm - 0.034f) * 12))) {
                    uint32_t h = hash32((uint32_t)(tm * 1000) + i * 77);
                    Vec3 j = v3_add(v3_scale(m.r[0], ((h & 255) / 255.0f - 0.5f) * 1.0f), v3_scale(m.r[2], (((h >> 8) & 255) / 255.0f - 0.5f) * 1.0f));
                    s_trail[s_trail_next].p = v3_add(on_planet(pl, d, 0.1f), j); s_trail[s_trail_next].t = 0.35f;
                    s_trail_next = (s_trail_next + 1) % NTRAIL;
                }
            } else if (st == 2) { s_pose.mound = 1; s_pose.up = fminf(1, tm / 0.15f) * (1 + 0.15f * sinf(fminf(tm, 0.6f) * 15) * (0.6f - fminf(tm, 0.6f))); }
            else { s_pose.mound = 1 - tm / 0.4f; s_pose.up = 1 - tm / 0.4f; }
            break;
        default: break;
        }
        FN[s_foe[i].type](base, &m, t);
        s_pose.on = 0;
        add_shadow(pl, d, s_foe[i].type == F_BUMBLE ? 0.3f : 0.42f);
    }
    /* slime: glistening patches on the ground */
    if (s_slime_pl >= 0)
        for (int k = 0; k < NSLIME && k < s_nslime; k++) add_shadow(s_slime_pl, s_slime[k], -0.4f);
    /* an acorn falling, its shadow growing first */
    if (s_acorn.tree >= 0) {
        int pl = N.pl;
        Vec3 td = v3_norm(v3(TREES[s_acorn.tree].x, TREES[s_acorn.tree].y, TREES[s_acorn.tree].z));
        Mat3 m = frame_on(td, v3(0, 0, 1));
        Vec3 drop = v3_norm(v3_add(td, v3_scale(m.r[0], 0.7f / PL[pl].r)));
        Mat3 dm = frame_on(drop, v3(0, 0, 1));
        float ph = s_acorn.t / 1.3f, h = 2.6f * (1 - ph * ph);
        Vec3 base = on_planet(pl, drop, 0);
        ball(at(base, &dm, 0, 0.2f + h, 0), 0.18f, &dm, T_BROWN);
        ball(at(base, &dm, 0, 0.34f + h, 0), 0.14f, &dm, T_DIRT);
        add_shadow(pl, drop, 0.12f + 0.3f * ph);
    }
}

/* ================================================================ Queen Bloomjaw, the Garden's boss */
/* She stands where the last planet's toadstool would be, watching you. Come within reach and
 * she rears back, jaws wide, shaking; then lunges to where you stood. If she misses, her
 * head sticks in the ground for a moment: bop it. Each bop makes her quicker; after one she
 * also spits seed pods that sprout thistles when you keep away, after two she snaps twice
 * before she sticks. Three bops: she withers into the ground and the giant toadstool grows. */
enum { BJ_IDLE, BJ_WIND, BJ_LUNGE, BJ_STUCK, BJ_BACK, BJ_HURT, BJ_SPIT, BJ_DIE, BJ_GONE };
static struct {
    int st, hits, second, spits; float tm;
    Vec3 face;                 /* which way she looks, along the ground */
    Vec3 head, hfwd, from;     /* the hinge, the way the jaws point; where a move started */
    float open, sink, giant;
    Vec3 aim;                  /* the ground she is snapping at */
} BJ;
#define NPOD 6
#define NBTH 8
static struct { Vec3 p, v; int on; } s_pod[NPOD];
static Vec3 s_bth[NBTH]; static int s_nbth;            /* the thistles her pods grew */
#define BJ_REACH 5.0f
static Vec3 bj_up(void) { return dir3(SHROOM[BOSS_PL]); }
static Vec3 bj_base(void) { return on_planet(BOSS_PL, bj_up(), -0.05f - 3.6f * BJ.sink); }
static float ease(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static float shroom_scale(int pl) {
    if (pl >= GAL2_PL) return 0;                           /* no toadstools beyond the Garden */
    if (pl != BOSS_PL) return 1.0f;
    if (BJ.st != BJ_GONE) return 0;
    float g = BJ.giant;                                    /* grows, overshoots a little, settles */
    return 2.0f * (ease(g) + 0.12f * sinf(fminf(g, 1) * 3.1416f));
}
static Vec3 step_dir(void) {                               /* 3.2 m from the giant, towards where you land */
    Vec3 up = bj_up(), st = dir3(START[BOSS_PL]);
    Vec3 t = v3_sub(st, v3_scale(up, v3_dot(st, up)));
    t = v3_len(t) > 1e-3f ? v3_norm(t) : frame_on(up, v3(0, 0, 1)).r[2];
    float a = 3.2f / PL[BOSS_PL].r;
    return v3_norm(v3_add(v3_scale(up, cosf(a)), v3_scale(t, sinf(a))));
}
static float step_scale(void) { return BJ.st == BJ_GONE ? 0.8f * ease((BJ.giant - 0.5f) * 2) : 0; }
static void bj_rest(Vec3 *head, Vec3 *fwd, float lift) {
    Vec3 up = bj_up(), b = bj_base();
    *head = v3_add(v3_add(b, v3_scale(up, 2.6f + lift)), v3_scale(BJ.face, 0.35f - lift * 0.8f));
    *fwd = v3_norm(v3_add(v3_scale(BJ.face, cosf(0.3f - lift)), v3_scale(up, -sinf(0.3f - lift))));
}
static void boss_reset(void) {
    if (BJ.st >= BJ_DIE) return;                           /* beaten stays beaten */
    Vec3 up = bj_up();
    BJ.st = BJ_IDLE; BJ.tm = 0; BJ.hits = 0; BJ.second = 0; BJ.spits = 0; BJ.open = 0.3f; BJ.sink = 0; BJ.giant = 0;
    BJ.face = frame_on(up, v3_sub(dir3(START[BOSS_PL]), up)).r[2];
    bj_rest(&BJ.head, &BJ.hfwd, 0);
    for (int i = 0; i < NPOD; i++) s_pod[i].on = 0;
    s_nbth = 0;
}
static void bj_take_aim(Vec3 up, Vec3 to, float dist, float r) {
    float a = fminf(dist, BJ_REACH) / r;
    Vec3 tv = v3_len(to) > 1e-3f ? v3_norm(to) : BJ.face;      /* straight under her: snap along her gaze */
    BJ.aim = on_planet(BOSS_PL, v3_norm(v3_add(v3_scale(up, cosf(a)), v3_scale(tv, sinf(a)))), 0);
}
static NOINL void boss_update(float dt) {
    if (N.pl != BOSS_PL) return;
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_BOSSDBG") && ++fr % 6 == 0) fprintf(stderr, "bj st %d tm %.2f hits %d hearts %d dist %.2f pods %d %d %d thistles %d giant %.2f\n",
        BJ.st, BJ.tm, BJ.hits, N.hearts, ang_between(v3_norm(v3_sub(N.pos, PL[BOSS_PL].c)), bj_up()) * PL[BOSS_PL].r,
        s_pod[0].on, s_pod[1].on, s_pod[2].on, s_nbth, BJ.giant); }
#endif
    Vec3 up = bj_up(), base = bj_base();
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[BOSS_PL].c));
    float r = PL[BOSS_PL].r;
    float dist = ang_between(nup, up) * r;
    Vec3 to = v3_sub(nup, v3_scale(up, v3_dot(nup, up)));
    Vec3 nground = on_planet(BOSS_PL, nup, 0);
    float speed = 1.0f + 0.3f * BJ.hits;                    /* quicker after each bop */
    BJ.tm += dt * (BJ.st == BJ_STUCK || BJ.st == BJ_DIE || BJ.st == BJ_GONE ? 1.0f : speed);
    if (BJ.st <= BJ_WIND || BJ.st == BJ_SPIT) {             /* keep an eye on you */
        if (v3_len(to) > 1e-3f) BJ.face = v3_norm(v3_add(BJ.face, v3_scale(v3_sub(v3_norm(to), BJ.face), fminf(1, 2.5f * dt))));
        BJ.face = v3_norm(v3_sub(BJ.face, v3_scale(up, v3_dot(BJ.face, up))));
    }
    Vec3 rh, rf;
    switch (BJ.st) {
    case BJ_IDLE:
        bj_rest(&rh, &rf, 0.05f * sinf(s_t * 1.6f));
        BJ.head = v3_add(BJ.head, v3_scale(v3_sub(rh, BJ.head), fminf(1, 4 * dt))); BJ.hfwd = rf;
        BJ.open += (0.3f + 0.1f * sinf(s_t * 2) - BJ.open) * fminf(1, 4 * dt);
        if (BJ.tm > 1.3f - 0.3f * BJ.hits && N.st != ST_FLY) {
            if (dist < BJ_REACH + 0.6f) { BJ.st = BJ_WIND; BJ.tm = 0; BJ.from = BJ.head; bj_take_aim(up, to, dist, r); }   /* locked on: move! */
            else if (BJ.hits >= 1) { BJ.st = BJ_SPIT; BJ.tm = 0; BJ.spits = 0; }
        }
        break;
    case BJ_WIND: {
        float wt = BJ.second ? 0.35f : 0.8f;
        bj_rest(&rh, &rf, 0.55f);
        Vec3 shake = v3_scale(v3_cross(up, BJ.face), 0.06f * sinf(BJ.tm * 70));
        BJ.head = v3_add(v3_add(BJ.from, v3_scale(v3_sub(rh, BJ.from), ease(BJ.tm / 0.3f))), shake); BJ.hfwd = rf;
        BJ.open += (1.0f - BJ.open) * fminf(1, 8 * dt);
        if (BJ.tm > wt) {
            /* lunge at where you stood when she reared back */
            BJ.st = BJ_LUNGE; BJ.tm = 0; BJ.from = BJ.head; SND(snap);
        }
        break;
    }
    case BJ_LUNGE: {
        float u = ease(BJ.tm / 0.26f);
        Vec3 aup = v3_norm(v3_sub(BJ.aim, PL[BOSS_PL].c));
        Vec3 dirh = v3_sub(BJ.aim, base); dirh = v3_norm(v3_sub(dirh, v3_scale(aup, v3_dot(dirh, aup))));
        Vec3 end = v3_add(v3_add(BJ.aim, v3_scale(aup, 0.55f)), v3_scale(dirh, -0.5f));
        BJ.head = v3_add(BJ.from, v3_scale(v3_sub(end, BJ.from), u));
        BJ.hfwd = v3_norm(v3_add(v3_scale(dirh, 0.55f), v3_scale(aup, -0.83f * u)));
        BJ.open = 1.0f - u;
        /* the jaws: do they catch you? */
        Vec3 jc = v3_add(BJ.head, v3_scale(BJ.hfwd, 0.8f));
        if (N.inv <= 0 && v3_len(v3_sub(jc, v3_add(N.pos, v3_scale(nup, 0.45f)))) < 1.0f) {
            hurt(jc); BJ.st = BJ_BACK; BJ.tm = 0; BJ.from = BJ.head; BJ.second = 0;
        } else if (BJ.tm >= 0.26f) {
            if (mote->rumble) mote->rumble(0.5f, 150);
            burst(BJ.aim);
            if (BJ.hits >= 2 && !BJ.second) { BJ.second = 1; BJ.st = BJ_WIND; BJ.tm = 0; BJ.from = BJ.head; bj_take_aim(up, to, dist, r); }   /* again! */
            else { BJ.second = 0; BJ.st = BJ_STUCK; BJ.tm = 0; }
        }
        break;
    }
    case BJ_STUCK: {
        /* stuck fast: wriggling to get free. This is your moment */
        Vec3 side = v3_cross(up, BJ.face);
        BJ.head = v3_add(BJ.head, v3_scale(side, 0.02f * sinf(BJ.tm * 30)));
        BJ.open = 0;
        if (((int)(BJ.tm * 5)) != ((int)((BJ.tm - dt) * 5))) burst(v3_add(BJ.head, v3_scale(nup, 0.8f)));
        Vec3 hup = v3_norm(v3_sub(BJ.head, PL[BOSS_PL].c));
        Vec3 top = v3_add(BJ.head, v3_scale(hup, 0.75f));
        Vec3 rel = v3_sub(N.pos, top);
        float h = v3_dot(rel, hup), fl = v3_len(v3_sub(rel, v3_scale(hup, h)));
        if (N.vu < 0 && N.inv < 0.8f && h > -0.5f && h < 0.6f && fl < 1.1f) {
            BJ.hits++; SND(bop); burst(top);
            N.vu = 9.0f; N.st = ST_AIR; N.flapped = 0;
            if (mote->rumble) mote->rumble(0.8f, 200);
            if (BJ.hits >= 3) { BJ.st = BJ_DIE; BJ.tm = 0; s_msg = "SHE'S BEATEN!"; s_msg_t = 2.5f; coins_drop(BOSS_PL, top, 10); SND(coins_out); }
            else { BJ.st = BJ_HURT; BJ.tm = 0; BJ.from = BJ.head; s_msg = BJ.hits == 1 ? "BOP! TWO MORE!" : "BOP! ONE MORE!"; s_msg_t = 1.5f; }
            break;
        }
        if (BJ.tm > 2.4f - 0.4f * BJ.hits) { BJ.st = BJ_BACK; BJ.tm = 0; BJ.from = BJ.head; }
        break;
    }
    case BJ_BACK:
        bj_rest(&rh, &rf, 0);
        BJ.head = v3_add(BJ.from, v3_scale(v3_sub(rh, BJ.from), ease(BJ.tm / 0.7f)));
        BJ.hfwd = v3_norm(v3_add(BJ.hfwd, v3_scale(v3_sub(rf, BJ.hfwd), fminf(1, 6 * dt))));
        BJ.open += (0.3f - BJ.open) * fminf(1, 4 * dt);
        if (BJ.tm > 0.7f) { BJ.st = BJ.hits >= 1 && (BJ.spits++ & 1) == 0 ? BJ_SPIT : BJ_IDLE; BJ.tm = 0; }
        break;
    case BJ_HURT: {
        /* reeling back, jaws wide, shaking her head */
        bj_rest(&rh, &rf, 0.8f);
        Vec3 shake = v3_scale(v3_cross(up, BJ.face), 0.15f * sinf(BJ.tm * 25) * (1 - fminf(1, BJ.tm / 1.2f)));
        BJ.head = v3_add(v3_add(BJ.from, v3_scale(v3_sub(rh, BJ.from), ease(BJ.tm / 0.4f))), shake); BJ.hfwd = rf;
        BJ.open = 1.1f;
        if (BJ.tm > 1.2f) { BJ.st = BJ_SPIT; BJ.tm = 0; BJ.from = BJ.head; }
        break;
    }
    case BJ_SPIT: {
        bj_rest(&rh, &rf, 0.25f);
        BJ.head = v3_add(BJ.head, v3_scale(v3_sub(rh, BJ.head), fminf(1, 5 * dt))); BJ.hfwd = rf;
        BJ.open = 0.3f + 0.6f * fmaxf(0, sinf(BJ.tm * 9));
        int want = 1 + BJ.hits, fired = 0;
        for (int i = 0; i < NPOD; i++) fired += s_pod[i].on > 1;     /* on = 2: fired this volley */
        if (BJ.tm > 0.45f && fired < want && BJ.tm > 0.45f + 0.25f * fired) {
            for (int i = 0; i < NPOD; i++) if (!s_pod[i].on) {
                /* lobbed at where you are, a little spread */
                Vec3 m0 = v3_add(BJ.head, v3_scale(BJ.hfwd, 0.9f));
                Mat3 nm = frame_on(nup, BJ.face);
                Vec3 tgt = v3_add(nground, v3_add(v3_scale(nm.r[0], (fired - 0.5f * (want - 1)) * 1.3f), v3_scale(nm.r[2], 0.4f * fired)));
                float T = 1.1f;
                Vec3 g = v3_scale(v3_norm(v3_sub(v3_scale(v3_add(m0, tgt), 0.5f), PL[BOSS_PL].c)), -GRAV);
                s_pod[i].p = m0; s_pod[i].v = v3_sub(v3_scale(v3_sub(tgt, m0), 1 / T), v3_scale(g, 0.5f * T));
                s_pod[i].on = 2; SFX(popup);
                break;
            }
        }
        if (BJ.tm > 0.6f + 0.25f * want) {
            for (int i = 0; i < NPOD; i++) if (s_pod[i].on == 2) s_pod[i].on = 1;
            BJ.st = BJ_IDLE; BJ.tm = 0;
        }
        break;
    }
    case BJ_DIE:
        /* wilting: the head droops, then she sinks away into the ground */
        BJ.sink = ease((BJ.tm - 0.8f) / 2.2f);
        bj_rest(&rh, &rf, -1.2f * ease(BJ.tm / 0.8f));
        BJ.head = rh; BJ.hfwd = v3_norm(v3_add(rf, v3_scale(up, -0.8f * ease(BJ.tm / 0.8f))));
        BJ.open = 0.2f;
        if (((int)(BJ.tm * 6)) != ((int)((BJ.tm - dt) * 6))) burst(v3_add(base, v3_scale(up, 1.0f + 2.0f * (1 - BJ.sink))));
        if (BJ.tm > 3.0f) { BJ.st = BJ_GONE; BJ.tm = 0; BJ.giant = 0; s_nbth = 0; SND(heart); s_msg = "A GIANT TOADSTOOL!"; s_msg_t = 2.5f; }
        break;
    case BJ_GONE:
        if (BJ.giant < 1) {
            BJ.giant = fminf(1, BJ.giant + dt / 2.5f);
            if (((int)(BJ.giant * 12)) != ((int)((BJ.giant - dt / 2.5f) * 12))) burst(on_planet(BOSS_PL, up, 4.0f * ease(BJ.giant)));
        }
        break;
    }
    /* her foot is solid */
    if (BJ.st < BJ_DIE) {
        Vec3 dd = v3_sub(N.pos, base);
        Vec3 fl = v3_sub(dd, v3_scale(nup, v3_dot(dd, nup)));
        float l = v3_len(fl);
        if (l < 0.75f && l > 1e-4f && v3_dot(dd, nup) < 3.0f) N.pos = v3_add(N.pos, v3_scale(fl, (0.75f - l) / l));
    }
    /* the seed pods: flying, then where they land a thistle grows */
    for (int i = 0; i < NPOD; i++) {
        if (!s_pod[i].on) continue;
        Vec3 e = v3_sub(s_pod[i].p, PL[BOSS_PL].c);
        s_pod[i].v = v3_sub(s_pod[i].v, v3_scale(v3_norm(e), GRAV * dt));
        s_pod[i].p = v3_add(s_pod[i].p, v3_scale(s_pod[i].v, dt));
        if (v3_len(v3_sub(s_pod[i].p, v3_add(N.pos, v3_scale(nup, 0.45f)))) < 0.55f) { hurt(s_pod[i].p); s_pod[i].on = 0; burst(s_pod[i].p); continue; }
        if (v3_len(v3_sub(s_pod[i].p, PL[BOSS_PL].c)) < r + 0.1f) {
            s_pod[i].on = 0; burst(s_pod[i].p); SND(acorn);
            if (s_nbth < NBTH && BJ.st < BJ_DIE) s_bth[s_nbth++] = v3_norm(v3_sub(s_pod[i].p, PL[BOSS_PL].c));
        }
    }
    for (int k = 0; k < s_nbth; k++)
        if (ang_between(nup, s_bth[k]) * r < 0.75f && v3_len(v3_sub(N.pos, on_planet(BOSS_PL, nup, 0))) < 0.9f) hurt(on_planet(BOSS_PL, s_bth[k], 0.4f));
}
/* ================================================================ the Frost Brute: a snowball fight */
/* It stands where Frost Drift's last ice jet will be, turns to face you, winds up and hurls big
 * snowballs at where you are (their shadows show where they'll land). Missed ones lie in the
 * snow: pick them up and throw them back (B). Five hits beat it; it throws volleys of three
 * after two, and rolls a giant snowball at you on its last legs. Get too close and it pounds the
 * ground: a ring of shock spreads out (jump it). Beaten, it slumps into the snow and the ice jet
 * rises where it stood. */
#define NFBS 6
static struct { int on; Vec3 p, v, tgt; float T, t; } s_fbs[NFBS];
static struct { int on; Vec3 d, f; float size, tm; } s_roll;
static void fb_reset(void) {
    if (FB.st >= FB_DIE) return;                           /* beaten stays beaten */
    Vec3 up = fb_up();
    FB.st = FB_IDLE; FB.hp = 5; FB.tm = 0; FB.guard = 0; FB.wind = 0; FB.sink = 0; FB.jet = 0; FB.ring = 0; FB.rollnext = 0;
    FB.face = frame_on(up, v3_sub(dir3(START[FBOSS_PL]), up)).r[2];
    for (int i = 0; i < NFBS; i++) s_fbs[i].on = 0;
    s_roll.on = 0;
}
static void sb_drop(int pl, Vec3 d) {                       /* a snowball left lying in the snow */
    for (int k = 0; k < NSB; k++) if (!s_sb[k].on) { s_sb[k].on = 1; s_sb[k].pl = pl; s_sb[k].d = v3_norm(d); return; }
}
static void fb_throw(Vec3 tgt_dir) {
    Vec3 up = fb_up();
    Vec3 side = v3_cross(up, FB.face);
    Vec3 from = v3_add(v3_add(fb_base(), v3_scale(up, 3.8f)), v3_add(v3_scale(FB.face, 0.4f), v3_scale(side, -1.0f)));
    for (int i = 0; i < NFBS; i++) if (!s_fbs[i].on) {
        Vec3 tgt = on_planet(FBOSS_PL, tgt_dir, 0.35f);
        float T = 1.05f;
        Vec3 g = v3_scale(v3_norm(v3_sub(v3_scale(v3_add(from, tgt), 0.5f), PL[FBOSS_PL].c)), -GRAV);
        s_fbs[i].on = 1; s_fbs[i].p = from; s_fbs[i].tgt = tgt_dir; s_fbs[i].T = T; s_fbs[i].t = 0;
        s_fbs[i].v = v3_sub(v3_scale(v3_sub(tgt, from), 1.0f / T), v3_scale(g, 0.5f * T));
        return;
    }
}
static int fb_hit_by_snowball(Vec3 p) {                    /* Nova's snowball: does it hit the brute? */
    if (N.pl != FBOSS_PL || FB.st >= FB_DIE) return 0;
    Vec3 c = v3_add(fb_base(), v3_scale(fb_up(), 2.0f));
    if (v3_len(v3_sub(c, p)) > 1.6f) return 0;
    if (FB.st == FB_HURT || FB.guard) {               /* shrugged off: the snow just falls */
        burst(p); SFX(land);
        sb_drop(FBOSS_PL, v3_add(fb_up(), v3_scale(FB.face, 2.2f / PL[FBOSS_PL].r)));
        return 1;
    }
    FB.guard = 1;
    FB.hp--; FB.st = FB.hp <= 0 ? FB_DIE : FB_HURT; FB.tm = 0; FB.wind = -1;
    SND(bop); burst(p);
    if (mote->rumble) mote->rumble(0.6f, 150);
    if (FB.hp <= 0) { s_msg = "IT'S BEATEN!"; s_msg_t = 2.5f; coins_drop(FBOSS_PL, c, 10); SND(coins_out); }
    else { static const char *M[5] = { "", "ONE MORE!", "TWO MORE!", "THREE MORE!", "SPLAT! FOUR MORE!" }; s_msg = M[FB.hp]; s_msg_t = 1.2f; }
    {   /* the snow scatters a few metres off, to one side */
        Vec3 up = fb_up(), side = v3_cross(up, FB.face);
        float a = (FB.hp & 1) ? 1 : -1;
        sb_drop(FBOSS_PL, v3_add(up, v3_scale(v3_add(v3_scale(FB.face, 0.6f), v3_scale(side, a)), 4.5f / PL[FBOSS_PL].r)));
    }
    return 1;
}
static NOINL void fb_update(float dt) {
    if (N.pl != FBOSS_PL) return;
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_BOSSDBG") && ++fr % 6 == 0) { int sb = 0; for (int i = 0; i < NSB; i++) sb += s_sb[i].on && s_sb[i].pl == FBOSS_PL;
        fprintf(stderr, "fb st %d hp %d hearts %d carry %d lying %d dist %.1f jet %.2f\n", FB.st, FB.hp, N.hearts, N.carry, sb,
                ang_between(v3_norm(v3_sub(N.pos, PL[FBOSS_PL].c)), fb_up()) * PL[FBOSS_PL].r, FB.jet); } }
#endif
    Vec3 up = fb_up(), base = fb_base();
    float r = PL[FBOSS_PL].r;
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[FBOSS_PL].c));
    float nh = v3_len(v3_sub(N.pos, PL[FBOSS_PL].c)) - r;
    float dist = ang_between(nup, up) * r;
    Vec3 to = v3_sub(nup, v3_scale(up, v3_dot(nup, up)));
    FB.tm += dt;
    if (FB.st <= FB_SWIND && v3_len(to) > 1e-3f) {
        FB.face = v3_norm(v3_add(FB.face, v3_scale(v3_sub(v3_norm(to), FB.face), fminf(1, 2.0f * dt))));
        FB.face = v3_norm(v3_sub(FB.face, v3_scale(up, v3_dot(FB.face, up))));
    }
    switch (FB.st) {
    case FB_IDLE:
        FB.wind += (0 - FB.wind) * fminf(1, 5 * dt);
        if ((FB.tm > (FB.hp >= 4 ? 1.9f : 1.4f) || (dist < 3.4f && FB.tm > 0.5f)) && N.st != ST_FLY) { FB.st = dist < 3.4f ? FB_SWIND : FB_WIND; FB.tm = 0; }
        break;
    case FB_WIND:
        FB.wind = ease(FB.tm / 0.8f);
        if (FB.tm > 0.85f) {
            if (FB.hp <= 1 && (FB.rollnext ^= 1)) {
                /* a giant snowball, rolled straight at you */
                s_roll.on = 1; s_roll.d = v3_norm(v3_add(up, v3_scale(FB.face, 1.6f / r))); s_roll.f = FB.face; s_roll.size = 0.7f; s_roll.tm = 0;
            } else {
                Vec3 side = v3_norm(v3_cross(nup, v3_len(to) > 1e-3f ? v3_norm(to) : FB.face));
                int n = FB.hp >= 4 ? 1 : 3;
                for (int k = 0; k < n; k++) fb_throw(v3_norm(v3_add(nup, v3_scale(side, (k - (n - 1) * 0.5f) * 1.7f / r))));
            }
            SFX(jump); FB.st = FB_THROW; FB.tm = 0;
        }
        break;
    case FB_THROW:
        FB.wind = -1 + ease(FB.tm / 0.5f);
        if (FB.tm > 0.5f) { FB.st = FB_IDLE; FB.tm = 0; FB.guard = 0; }
        break;
    case FB_SWIND:
        FB.wind = 0.8f + 0.1f * sinf(FB.tm * 40);
        if (FB.tm > 0.6f) { FB.st = FB_STOMP; FB.tm = 0; FB.ring = 1.0f; SND(acorn); if (mote->rumble) mote->rumble(0.7f, 250); }
        break;
    case FB_STOMP:
        FB.wind = -0.6f;
        FB.ring += 6.0f * dt;
        if (fabsf(dist - FB.ring) < 0.45f && nh < 0.3f && N.st != ST_FLY) {
            hurt(N.pos);
            Vec3 aw = v3_sub(nup, v3_scale(up, v3_dot(nup, up)));                       /* and thrown back */
            if (v3_len(aw) > 1e-3f) N.vt = v3_scale(v3_norm(v3_sub(aw, v3_scale(nup, v3_dot(aw, nup)))), 6.0f);
        }
        if (FB.ring > 7.5f) { FB.st = FB_IDLE; FB.tm = 0; FB.guard = 0; }
        break;
    case FB_HURT:
        if (FB.tm > 0.9f) { FB.st = dist < 3.4f ? FB_SWIND : FB_WIND; FB.tm = 0; }     /* it hits straight back */
        break;
    case FB_DIE:
        FB.sink = ease((FB.tm - 0.6f) / 2.4f);
        FB.wind = 0;
        if (((int)(FB.tm * 6)) != ((int)((FB.tm - dt) * 6))) burst(v3_add(base, v3_scale(up, 1.0f + 2.5f * (1 - FB.sink))));
        if (FB.tm > 3.0f) { FB.st = FB_GONE; FB.tm = 0; FB.jet = 0; SND(heart); s_msg = "THE ICE JET!"; s_msg_t = 2.5f; }
        break;
    case FB_GONE:
        if (FB.jet < 1) { FB.jet = fminf(1, FB.jet + dt / 2.0f); if (((int)(FB.jet * 10)) != ((int)((FB.jet - dt / 2.0f) * 10))) burst(on_planet(FBOSS_PL, up, 0.5f)); }
        break;
    }
    /* its body is solid */
    if (FB.st < FB_DIE) {
        Vec3 dd = v3_sub(N.pos, base), fl = v3_sub(dd, v3_scale(nup, v3_dot(dd, nup)));
        float l = v3_len(fl);
        if (l < 1.3f && l > 1e-4f && v3_dot(dd, nup) < 3.6f) N.pos = v3_add(N.pos, v3_scale(fl, (1.3f - l) / l));
    }
    /* its snowballs: flying, landing (where they stay to be thrown back) */
    for (int i = 0; i < NFBS; i++) {
        if (!s_fbs[i].on) continue;
        Vec3 e = v3_sub(s_fbs[i].p, PL[FBOSS_PL].c);
        s_fbs[i].v = v3_sub(s_fbs[i].v, v3_scale(v3_norm(e), GRAV * dt));
        s_fbs[i].p = v3_add(s_fbs[i].p, v3_scale(s_fbs[i].v, dt));
        s_fbs[i].t += dt;
        if (v3_len(v3_sub(s_fbs[i].p, v3_add(N.pos, v3_scale(nup, 0.5f)))) < 0.7f) { hurt(s_fbs[i].p); }
        if (v3_len(v3_sub(s_fbs[i].p, PL[FBOSS_PL].c)) < r + 0.3f) {
            s_fbs[i].on = 0; burst(s_fbs[i].p); SFX(land);
            sb_drop(FBOSS_PL, v3_sub(s_fbs[i].p, PL[FBOSS_PL].c));
        }
    }
    /* the rolled snowball */
    if (s_roll.on) {
        s_roll.tm += dt;
        Vec3 tr = v3_sub(nup, v3_scale(s_roll.d, v3_dot(nup, s_roll.d)));
        float side = v3_dot(tr, v3_cross(s_roll.d, s_roll.f));
        slide(&s_roll.d, &s_roll.f, r, 4.2f, side > 0 ? 0.35f : -0.35f, dt);
        s_roll.size = 0.7f + 0.2f * s_roll.tm;
        if (ang_between(nup, s_roll.d) * r < s_roll.size + 0.35f && nh < s_roll.size) hurt(on_planet(FBOSS_PL, s_roll.d, s_roll.size));
        if (s_roll.tm > 3.6f) { s_roll.on = 0; burst(on_planet(FBOSS_PL, s_roll.d, 0.6f)); sb_drop(FBOSS_PL, s_roll.d); sb_drop(FBOSS_PL, v3_add(s_roll.d, v3_scale(s_roll.f, 0.12f))); }
    }
}
static NOINL void fb_draw(void) {
    if (s_cur_pl != FBOSS_PL) return;               /* only on its planet */
    if (!shown(FBOSS_PL) || v3_len(v3_sub(PL[FBOSS_PL].c, s_cam)) > 70) return;
    Vec3 up = fb_up();
    if (FB.st != FB_GONE) {
        Mat3 m = frame_on(up, FB.face);
        Vec3 b = fb_base();
        if (FB.st == FB_HURT) b = v3_add(b, v3_scale(m.r[0], 0.12f * sinf(FB.tm * 40) * (1 - FB.tm)));
        if (FB.st == FB_STOMP && FB.tm < 0.2f) b = v3_sub(b, v3_scale(up, 0.15f));
        draw_snowmon(b, &m, s_t, FB.wind);
        add_shadow(FBOSS_PL, up, 1.6f * (1 - FB.sink));
    }
    for (int i = 0; i < NFBS; i++) if (s_fbs[i].on) {
        Mat3 m = frame_on(v3_norm(v3_sub(s_fbs[i].p, PL[FBOSS_PL].c)), v3(0, 0, 1));
        ball(s_fbs[i].p, 0.42f, &m, T_WHITE);
        add_shadow(FBOSS_PL, s_fbs[i].tgt, 0.2f + 0.45f * fminf(1, s_fbs[i].t / s_fbs[i].T));   /* where it will land */
    }
    if (s_roll.on) { Mat3 m = frame_on(s_roll.d, s_roll.f); draw_bigsnowball(on_planet(FBOSS_PL, s_roll.d, 0), &m, s_roll.tm * 4.2f / s_roll.size, s_roll.size); add_shadow(FBOSS_PL, s_roll.d, s_roll.size); }
    if (FB.st == FB_STOMP) {                      /* the ring of shock, spreading over the snow */
        Mat3 m = frame_on(up, FB.face);
        float a = FB.ring / PL[FBOSS_PL].r;
        for (int k = 0; k < 36; k++) {
            float t0 = k * 0.1745f, t1 = t0 + 0.1745f;
            Vec3 d0 = v3_add(v3_scale(up, cosf(a)), v3_scale(v3_add(v3_scale(m.r[0], cosf(t0)), v3_scale(m.r[2], sinf(t0))), sinf(a)));
            Vec3 d1 = v3_add(v3_scale(up, cosf(a)), v3_scale(v3_add(v3_scale(m.r[0], cosf(t1)), v3_scale(m.r[2], sinf(t1))), sinf(a)));
            for (int h = 0; h < 3; h++) mote->scene_add_line(on_planet(FBOSS_PL, d0, 0.1f + 0.15f * h), on_planet(FBOSS_PL, d1, 0.1f + 0.15f * h), h ? MOTE_RGB565(200, 236, 255) : 0xFFFF);
        }
    }
}
/* ================================================================ Magmaw, Ember Isles' boss */
/* A giant lava salamander in the lake on the last planet. It swims (a burning fin circling),
 * rears up at the shore nearest you, spits fireballs, then ROARS with its mouth wide: throw a lit
 * Fizzle in (bop a Fizzle to light it, pick it up, B). Three bombs beat it; it spits more each
 * time. Beaten, it sinks and a volcano rises from the lake to carry you home. */
static Vec3 mw_lake(void) { return pond_dir(EBOSS_PL); }
static Vec3 mw_edge(Vec3 toward, float frac) {              /* a point in the lake, frac of the way out towards `toward` */
    Vec3 L = mw_lake(), t = v3_sub(toward, v3_scale(L, v3_dot(toward, L)));
    t = v3_len(t) > 1e-3f ? v3_norm(t) : frame_on(L, v3(0, 0, 1)).r[2];
    float a = PL[EBOSS_PL].prad * frac;
    return v3_norm(v3_add(v3_scale(L, cosf(a)), v3_scale(t, sinf(a))));
}
static void mw_reset(void) {
    if (MW.st >= MW_DIE) return;
    MW.st = MW_SWIM; MW.hp = 3; MW.tm = 0; MW.h = 0; MW.gape = 0; MW.rise = 0; MW.ang = 0;
    MW.face = mw_edge(dir3(START[EBOSS_PL]), 0.7f);
    MW.head = on_planet(EBOSS_PL, MW.face, -2);
}
static int mw_bomb(Vec3 p) {
    if (MW.st != MW_ROAR && MW.st != MW_SPIT) return 0;
    if (v3_len(v3_sub(p, MW.head)) > 2.4f) return 0;
    MW.hp--; MW.tm = 0; MW.st = MW.hp <= 0 ? MW_DIE : MW_HURT;
    if (MW.hp <= 0) { s_msg = "MAGMAW IS BEATEN!"; s_msg_t = 3.0f; coins_drop(EBOSS_PL, on_planet(EBOSS_PL, dir3(START[EBOSS_PL]), 0.5f), 10); SND(coins_out); }
    else { s_msg = MW.hp == 2 ? "BOOM! TWO MORE!" : "BOOM! ONE MORE!"; s_msg_t = 1.5f; }
    return 1;
}
static NOINL void mw_update(float dt) {
    if (N.pl != EBOSS_PL) return;
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_BOSSDBG") && ++fr % 10 == 0) fprintf(stderr, "mw st %d hp %d hearts %d h %.2f rise %.2f\n", MW.st, MW.hp, N.hearts, MW.h, MW.rise);
      if (getenv("NOVA_MWTEST") && MW.st == MW_ROAR && MW.tm > 1.0f) explode(EBOSS_PL, MW.head); }
#endif
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[EBOSS_PL].c));
    MW.tm += dt;
    float want_h = 0, want_g = 0.15f;
    switch (MW.st) {
    case MW_SWIM:
        MW.ang += dt * 1.2f;
        if (MW.tm > 2.6f && N.st != ST_FLY) {
            MW.st = MW_RISE; MW.tm = 0; MW.face = mw_edge(nup, 0.72f);
            /* its bombs come back while it is under */
            for (int i = 0; i < s_nfoe; i++) if (s_foe[i].pl == EBOSS_PL && s_foe[i].type == F_FIZZLE && !s_foe[i].alive && N.carry != 2 && !s_throw.on) {
                s_foe[i].alive = 1; s_foe[i].st = 0; s_foe[i].tm = 0; s_foe[i].d = s_foe[i].d0; s_foe[i].f = s_foe[i].f0; }
        }
        break;
    case MW_RISE: want_h = 1; if (MW.tm > 0.7f) { MW.st = MW_SPIT; MW.tm = 0; MW.shots = 0; } break;
    case MW_SPIT: {
        want_h = 1; want_g = 0.4f + 0.4f * fabsf(sinf(MW.tm * 8));
        int n = 1 + (3 - MW.hp);
        if (MW.shots < n && MW.tm > 0.3f + 0.45f * MW.shots) {
            Mat3 nm = frame_on(nup, v3(0, 0, 1));
            float a = MW.shots * 2.4f;
            Vec3 tgt = MW.shots == 0 ? nup : v3_norm(v3_add(nup, v3_scale(v3_add(v3_scale(nm.r[0], cosf(a)), v3_scale(nm.r[2], sinf(a))), 1.6f / PL[EBOSS_PL].r)));
            fire_launch(EBOSS_PL, MW.head, tgt, 1.0f); SFX(jump); MW.shots++;
        }
        if (MW.tm > 0.6f + 0.45f * n) { MW.st = MW_ROAR; MW.tm = 0; SND(alert); if (mote->rumble) mote->rumble(0.5f, 300); }
        break;
    }
    case MW_ROAR: want_h = 1; want_g = 1.0f; if (MW.tm > 3.0f - 0.4f * (3 - MW.hp)) { MW.st = MW_DIVE; MW.tm = 0; } break;
    case MW_HURT: want_h = 1; want_g = 0.6f; if (MW.tm > 1.3f) { MW.st = MW_DIVE; MW.tm = 0; } break;
    case MW_DIVE: want_h = 0; if (MW.tm > 0.6f) { MW.st = MW_SWIM; MW.tm = 0; } break;
    case MW_DIE: want_h = 1 - ease(MW.tm / 2.5f); want_g = 0.8f;
        if (((int)(MW.tm * 8)) != ((int)((MW.tm - dt) * 8))) explode_fx(EBOSS_PL, MW.head);
        if (MW.tm > 3.0f) { MW.st = MW_GONE; MW.tm = 0; MW.rise = 0; SND(heart); s_msg = "A VOLCANO RISES!"; s_msg_t = 2.5f; }
        break;
    case MW_GONE: if (MW.rise < 1) MW.rise = fminf(1, MW.rise + dt / 3.0f); break;
    }
    if (MW.st != MW_DIE) MW.h += (want_h - MW.h) * fminf(1, 6 * dt); else MW.h = want_h;
    MW.gape += (want_g - MW.gape) * fminf(1, 8 * dt);
    if (MW.st >= MW_RISE && MW.st <= MW_HURT) MW.face = v3_norm(v3_add(MW.face, v3_scale(v3_sub(mw_edge(nup, 0.72f), MW.face), fminf(1, 1.5f * dt))));
    MW.head = on_planet(EBOSS_PL, MW.face, -1.5f + 4.0f * MW.h);
    if (MW.st == MW_HURT) MW.head = v3_add(MW.head, v3_scale(frame_on(MW.face, v3(0, 0, 1)).r[0], 0.25f * sinf(MW.tm * 30)));
}
static NOINL void mw_draw(void) {
    if (s_cur_pl != EBOSS_PL || MW.st == MW_GONE) return;
    Vec3 L = mw_lake();
    if (MW.st == MW_SWIM || MW.st == MW_DIVE) {             /* its back and burning fin, circling */
        Mat3 lm = frame_on(L, v3(0, 0, 1));
        for (int k = 0; k < 4; k++) {
            float a = MW.ang - k * 0.22f, rr = PL[EBOSS_PL].prad * 0.5f;
            Vec3 d = v3_norm(v3_add(v3_scale(L, cosf(rr)), v3_scale(v3_add(v3_scale(lm.r[0], cosf(a)), v3_scale(lm.r[2], sinf(a))), sinf(rr))));
            Mat3 m = frame_on(d, v3(0, 0, 1));
            ball(on_planet(EBOSS_PL, d, -0.25f), 0.7f - 0.1f * k, &m, T_SPITSKIN);
            if (k < 3) flame_at(on_planet(EBOSS_PL, d, 0.75f - 0.1f * k), 1.0f - 0.2f * k, s_t + k);
        }
        if (MW.h < 0.05f) return;
    }
    Vec3 up = MW.face;
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[EBOSS_PL].c));
    Vec3 fw = v3_sub(nup, v3_scale(up, v3_dot(nup, up)));
    fw = v3_len(fw) > 1e-3f ? v3_norm(fw) : frame_on(up, v3(0, 0, 1)).r[2];
    Mat3 bm = frame_on(up, fw);
    /* the neck, up out of the lava, a mane of fire down its back */
    Vec3 foot = on_planet(EBOSS_PL, up, -1.0f);
    for (int k = 0; k < 6; k++) {
        float u = k / 5.0f;
        Vec3 p = v3_add(v3_add(foot, v3_scale(v3_sub(MW.head, foot), u)), v3_scale(fw, -0.5f * sinf(u * 3.1416f)));
        ball(p, 0.75f - 0.1f * u, &bm, T_SPITSKIN);
        if (k > 1) flame_at(v3_add(p, v3_add(v3_scale(fw, -0.6f), v3_scale(up, 0.5f))), 1.1f, s_t + k * 0.3f);
    }
    /* the head: skull and jaw (their +y points out of the face), the jaw dropping as it gapes */
    Vec3 out = v3_norm(v3_add(fw, v3_scale(up, -0.25f + 0.35f * MW.gape)));
    Mat3 hm; hm.r[1] = out; hm.r[0] = v3_norm(v3_cross(up, out)); hm.r[2] = v3_cross(hm.r[0], out);
    hm.r[2] = v3_scale(hm.r[2], v3_dot(hm.r[2], up) < 0 ? -1.0f : 1.0f);
    Vec3 hp = v3_sub(MW.head, v3_scale(out, 0.6f));
    toon_model(&magmaw_skull, hp, &hm, 1.3f);
    float ja = 0.15f + 0.75f * MW.gape;
    Mat3 jm = hm; jm.r[1] = v3_norm(v3_add(v3_scale(hm.r[1], cosf(ja)), v3_scale(hm.r[2], -sinf(ja)))); jm.r[2] = v3_cross(jm.r[0], jm.r[1]);
    if (v3_dot(jm.r[2], hm.r[2]) < 0) jm.r[2] = v3_scale(jm.r[2], -1);
    toon_model(&magmaw_jaw, hp, &jm, 1.3f);
    for (int sx = -1; sx <= 1; sx += 2) {
        ball(at(hp, &hm, sx * 0.75f, 0.9f, 0.95f), 0.26f, &hm, T_GOLD);
        ball(at(hp, &hm, sx * 0.78f, 1.08f, 0.98f), 0.12f, &hm, T_BLACK);
    }
    if (MW.gape > 0.5f) {                                    /* the furnace of its throat: aim here */
        Vec3 th = v3_add(hp, v3_add(v3_scale(out, 0.9f), v3_scale(hm.r[2], -0.1f)));
        ball(th, 0.5f, &hm, T_MAGMA);
        bb(v3_add(th, v3_scale(out, 0.5f)), &glow_img, 0, 0, 0, 0, 2.6f + 0.4f * sinf(s_t * 12), MOTE_BLEND_ADD);
    }
}
/* ---- the volcanoes: walk up to one and it rumbles, then blows you to the next planet */
static float s_volch;
static NOINL void volcano_update(float dt) {
    int pl = N.pl;
    if (!is_ember(pl) || N.st == ST_FLY || (pl == EBOSS_PL && !(MW.st == MW_GONE && MW.rise >= 1))) { s_volch = 0; return; }
    Vec3 vd = dir3(SHROOM[pl]);
    Vec3 nup = v3_norm(v3_sub(N.pos, PL[pl].c));
    float d = ang_between(nup, vd) * PL[pl].r;
    /* its cone is solid: you climb no further than its foot */
    if (d < 2.3f && d > 1e-3f && N.st != ST_FLY) {
        Vec3 out = v3_norm(v3_sub(nup, v3_scale(vd, v3_dot(nup, vd))));
        Vec3 nd = v3_norm(v3_add(v3_scale(vd, cosf(2.3f / PL[pl].r)), v3_scale(out, sinf(2.3f / PL[pl].r))));
        N.pos = on_planet(pl, nd, v3_len(v3_sub(N.pos, PL[pl].c)) - PL[pl].r);
    }
    if (d < 3.1f) {
        if (s_volch == 0) { SND(alert); if (mote->rumble) mote->rumble(0.5f, 1200); }
        s_volch += dt / 1.3f;
        if (s_volch >= 1) {
            s_volch = 0;
            N.pos = on_planet(pl, vd, 3.0f);
            for (int k = 0; k < 24; k++) { uint32_t h = hash32((uint32_t)k * 2654435761u); part_emit(pl, N.pos, v3_add(v3_scale(vd, 6), v3(((h & 255) / 127.5f - 1) * 4, ((h >> 8 & 255) / 127.5f - 1) * 4, ((h >> 16 & 255) / 127.5f - 1) * 4)), 0.9f, 0.4f); }
            if (pl == EBOSS_PL) {
                /* home: the galaxies are safe, and everything is ready to play again */
                launch_to(0, vd); N.fdur = fminf(N.fdur, 7.0f);
                s_won = 1; s_msg = "HOME WE GO!"; s_msg_t = 3.0f;
            } else { launch_to(pl + 1, vd); s_msg = "KABOOM!"; s_msg_t = 1.5f; }
            SND(launch); SND(snap);
        }
    } else s_volch = fmaxf(0, s_volch - dt);
}
/* ---- the ice jets: stand on one, it charges, and blasts you off to the next planet */
static void launch_to(int to, Vec3 sd) {
    N.st = ST_FLY; N.fto = to; N.ft = 0;
    N.f0 = N.pos;
    N.f1 = on_planet(to, dir3(START[to]), 0);
    Vec3 mid = v3_scale(v3_add(N.f0, N.f1), 0.5f);
    float dist = v3_len(v3_sub(N.f1, N.f0));
    Vec3 side = v3_norm(v3_cross(sd, fabsf(sd.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)));
    N.fc = v3_add(mid, v3_scale(side, dist * 0.22f));
    N.fdur = dist / 11.0f + 0.5f;
}
static int jet_ready(int pl) { return is_frost(pl) && (pl != FBOSS_PL || (FB.st == FB_GONE && FB.jet >= 1)); }
static NOINL void jets_update(float dt) {
    if (s_jetblast > 0) s_jetblast -= dt;
    int pl = N.pl;
    if (!jet_ready(pl) || N.st == ST_FLY) { s_jetch = 0; return; }
    Vec3 jd = dir3(SHROOM[pl]);
    float d = ang_between(v3_norm(v3_sub(N.pos, PL[pl].c)), jd) * PL[pl].r;
    if (d < 0.9f && N.st == ST_WALK) {
        if (s_jetch == 0) SFX(sprinkler);
        s_jetch += dt;
        if (s_jetch > 1.0f) {
            s_jetch = 0; s_jetblast = 0.9f; s_jetpl = pl;
            launch_to(pl + 1, jd);
            SND(launch); s_msg = pl == FBOSS_PL ? "OFF TO THE NEXT GALAXY!" : "WHOOSH!"; s_msg_t = 1.5f;
        }
    } else s_jetch = 0;
}
static NOINL void boss_draw(void) {
    if (s_cur_pl != BOSS_PL) return;                /* only on her planet: from elsewhere she's a speck */
    if (!shown(BOSS_PL) || v3_len(v3_sub(PL[BOSS_PL].c, s_cam)) > 70) return;
    Vec3 up = bj_up();
    if (BJ.st != BJ_GONE) {
        Mat3 m = frame_on(up, BJ.face);
        draw_bloomjaw_pose(0, bj_base(), &m, s_t, BJ.open, &BJ.head, BJ.hfwd);
        add_shadow(BOSS_PL, up, 1.5f * (1 - BJ.sink));
        Vec3 hd = v3_norm(v3_sub(BJ.head, PL[BOSS_PL].c));
        add_shadow(BOSS_PL, hd, 0.8f);
    }
    for (int i = 0; i < NPOD; i++) if (s_pod[i].on) {
        Mat3 m = frame_on(v3_norm(v3_sub(s_pod[i].p, PL[BOSS_PL].c)), v3(0, 0, 1));
        ball(s_pod[i].p, 0.2f, &m, T_GREEN); ball(at(s_pod[i].p, &m, 0, 0.12f, 0.08f), 0.08f, &m, T_PINK);
    }
    for (int k = 0; k < s_nbth; k++) {
        Mat3 m = frame_on(s_bth[k], v3(0, 0, 1));
        draw_thistles(on_planet(BOSS_PL, s_bth[k], 0), &m, s_t);
        add_shadow(BOSS_PL, s_bth[k], 0.5f);
    }
}

/* the camera: above and behind, looking down the way ahead (Nova low on the
 * screen); it swings round behind her lazily as she walks, LB/RB turn it */
static NOINL void camera_update(const MoteInput *in, float dt) {
    Vec3 up = N.st == ST_FLY ? s_cup : v3_norm(v3_sub(N.pos, PL[N.pl].c));
    s_cup = v3_norm(v3_add(s_cup, v3_scale(v3_sub(up, s_cup), fminf(1, 4 * dt))));
    float spin = (float)(mote_pressed(in, MOTE_BTN_RB) - mote_pressed(in, MOTE_BTN_LB)) * 2.0f * dt + s_orbit * dt;
    Mat3 cf = frame_on(s_cup, s_cfwd);
    s_cfwd = v3_norm(v3_add(v3_scale(cf.r[2], cosf(spin)), v3_scale(cf.r[0], sinf(spin))));
    float sp = v3_len(N.vt);
    if (N.st == ST_FLY) s_cfwd = v3_norm(v3_add(s_cfwd, v3_scale(v3_sub(N.fwd, s_cfwd), fminf(1, 2 * dt))));
    else if (sp > 1.0f && v3_dot(N.fwd, s_cfwd) > -0.3f) s_cfwd = v3_norm(v3_add(s_cfwd, v3_scale(v3_sub(N.fwd, s_cfwd), fminf(1, 1.2f * dt))));
    /* in the Queen's fight the camera keeps her in view (LB/RB still look round, then it drifts back) */
    if (((N.pl == BOSS_PL && BJ.st < BJ_DIE) || (N.pl == FBOSS_PL && FB.st < FB_DIE) || (N.pl == EBOSS_PL && MW.st < MW_DIE)) && N.st != ST_FLY && !spin) {
        Vec3 tb = v3_sub(N.pl == BOSS_PL ? bj_base() : N.pl == FBOSS_PL ? fb_base() : on_planet(EBOSS_PL, pond_dir(EBOSS_PL), 0), N.pos); tb = v3_sub(tb, v3_scale(s_cup, v3_dot(tb, s_cup)));
        if (v3_len(tb) > 0.5f) s_cfwd = v3_norm(v3_add(s_cfwd, v3_scale(v3_sub(v3_norm(tb), s_cfwd), fminf(1, 2.5f * dt))));
    }
    cf = frame_on(s_cup, s_cfwd);
    float back = N.st == ST_FLY ? 6.0f : 2.8f, high = N.st == ST_FLY ? 3.5f : 3.0f;
    Vec3 want = v3_add(N.pos, v3_add(v3_scale(cf.r[2], -back), v3_scale(s_cup, high)));
    Vec3 tgt = v3_add(N.pos, v3_add(v3_scale(cf.r[2], 3.5f), v3_scale(s_cup, 0.3f)));
    if (s_orbit != 0) {                            /* title and ending: circling her, in the middle of the screen between the words */
        want = v3_add(N.pos, v3_add(v3_scale(cf.r[2], -3.6f), v3_scale(s_cup, 2.0f)));
        tgt = v3_add(N.pos, v3_scale(s_cup, 0.75f));
    }
    float k = fminf(1, 6 * dt);
    s_campos = v3_add(s_campos, v3_scale(v3_sub(want, s_campos), k));
    s_ctgt = v3_add(s_ctgt, v3_scale(v3_sub(tgt, s_ctgt), k));
    /* keep the camera out of the ground */
    for (int p = 0; p < NPL; p++) {
        Vec3 e = v3_sub(s_campos, PL[p].c); float l = v3_len(e);
        if (l < PL[p].r + 0.6f) s_campos = v3_add(PL[p].c, v3_scale(e, (PL[p].r + 0.6f) / l));
    }
    /* a camera basis with the planet's up, not the world's */
    Vec3 f = v3_norm(v3_sub(s_ctgt, s_campos));
    Vec3 r = v3_norm(v3_cross(s_cup, f));
    s_camb.r[0] = r; s_camb.r[1] = v3_cross(f, r); s_camb.r[2] = f;
    if (s_lineup >= 0) {
        Vec3 tp, tup; Mat3 tm;
        lineup_place(&tp, &tup, &tm);
        float back = s_treeview >= 0 ? 5.0f : 3.0f, hi = s_treeview >= 0 ? 1.8f : 1.4f, look = s_treeview >= 0 ? 1.3f : 0.55f, side = -0.6f;
#ifdef MOTE_HOST
        if (getenv("NOVA_REVIEW")) { back = 2.1f; hi = 0.95f; look = 0.5f; side = 0; }
        if (getenv("NOVA_BOSS")) { back = 6.0f; hi = 2.3f; look = 1.9f; side = 0; }
#endif
        s_campos = v3_add(tp, v3_add(v3_scale(tm.r[2], back), v3_add(v3_scale(tup, hi), v3_scale(tm.r[0], side))));
        s_cup = tup;
        Vec3 ff = v3_norm(v3_sub(v3_add(tp, v3_scale(tup, look)), s_campos));
        Vec3 rr = v3_norm(v3_cross(s_cup, ff));
        s_camb.r[0] = rr; s_camb.r[1] = v3_cross(ff, rr); s_camb.r[2] = ff;
    }
#ifdef MOTE_HOST
    /* a posed shot for pictures: "back up side look fov", relative to Nova and her heading */
    if (getenv("NOVA_CAM")) {
        float b = 3, h = 1, sd = 0, lk = 0.6f, fv = 60, ah = 0;
        sscanf(getenv("NOVA_CAM"), "%f %f %f %f %f %f", &b, &h, &sd, &lk, &fv, &ah);     /* ...and how far ahead of her to look */
        Vec3 up = N.st == ST_FLY ? s_cup : v3_norm(v3_sub(N.pos, PL[N.pl].c));
        Mat3 nf = frame_on(up, N.fwd);
        s_campos = v3_add(N.pos, v3_add(v3_scale(nf.r[2], -b), v3_add(v3_scale(up, h), v3_scale(nf.r[0], sd))));
        Vec3 ff = v3_norm(v3_sub(v3_add(v3_add(N.pos, v3_scale(up, lk)), v3_scale(nf.r[2], ah)), s_campos));
        Vec3 rr = v3_norm(v3_cross(up, ff));
        s_camb.r[0] = rr; s_camb.r[1] = v3_cross(ff, rr); s_camb.r[2] = ff;
        s_cam = s_campos;
        s_fov = fv; mote->scene_camera(&s_camb, s_campos, fv);
        s_sun = v3_norm(v3_add(v3_add(v3_scale(s_camb.r[2], -0.55f), v3_scale(s_camb.r[1], 0.75f)), v3_scale(s_camb.r[0], -0.35f)));
        mote->scene_set_sun(s_sun);
        return;
    }
#endif
    s_cam = s_campos;
    mote->scene_camera(&s_camb, s_campos, 60.0f);
    /* the light rides with the camera: from above, behind and a little left of the
     * view, so whatever you look at, on any side of any planet, is lit */
    s_sun = v3_norm(v3_add(v3_add(v3_scale(s_camb.r[2], -0.55f), v3_scale(s_camb.r[1], 0.75f)), v3_scale(s_camb.r[0], -0.35f)));
    mote->scene_set_sun(s_sun);
}

static void save_game(void) {
    s_save.magic = SAVE_MAGIC; s_save.coins = s_coins;
    if (mote->save) mote->save(0, &s_save, sizeof s_save);
}
static void save_stars(void) {                     /* a star is kept at once; the coins to continue with stay as they were */
    s_save.magic = SAVE_MAGIC;
    if (mote->save) mote->save(0, &s_save, sizeof s_save);
}
static int star_count(void) { int n = 0; for (int k = 0; k < NPL; k++) n += s_save.stars >> k & 1; return n; }
static int star_planets(void) { int n = 0; for (int k = 0; k < NPL; k++) n += s_pcoin[k] > 0; return n; }
/* "a/b" */
static void frac(char *b, int a, int of) {
    int n = 0;
    if (a >= 10) b[n++] = (char)('0' + a / 10 % 10);
    b[n++] = (char)('0' + a % 10); b[n++] = '/';
    if (of >= 10) b[n++] = (char)('0' + of / 10 % 10);
    b[n++] = (char)('0' + of % 10); b[n] = 0;
}
static void coins_place(void) { coins_place_raw(); coins_count(); }
static int has_save(void) { return s_save.magic == SAVE_MAGIC && (s_save.gal > 0 || s_save.done); }
/* stand her at a planet's landing spot, whole again, everything there as it began, the camera behind her */
static void restart_at(int pl) {
    N.hearts = 0; place_on(pl); N.hearts = 3;
    N.inv = 0; N.carry = 0; N.frozen = 0; N.slip = 0; s_dying = 0;
    Mat3 cf = frame_on(s_cup, s_cfwd);
    s_campos = v3_add(N.pos, v3_add(v3_scale(cf.r[2], -2.8f), v3_scale(s_cup, 3.0f)));
    s_ctgt = v3_add(N.pos, v3_scale(cf.r[2], 3.5f));
}
static void start_game(int cont) {
    int gal = cont ? s_save.gal : 0;
    s_coins = cont ? s_save.coins : 0;
    s_lives = 3; s_won = 0;
    coins_place(); snowballs_place(); boss_reset(); fb_reset(); mw_reset();
    restart_at(gal == 2 ? GAL3_PL : gal == 1 ? GAL2_PL : 0);
    s_mode = M_PLAY; s_mode_t = 0; s_fade = 1;
}
static void to_title(void) {
    restart_at(0);
    s_mode = M_TITLE; s_mode_t = 0; s_sel = 0; s_msg_t = 0; s_fade = 1;
}

static void g_init(void) {
#ifdef MOTE_HOST
    if (getenv("NOVA_PROF")) fprintf(stderr, "arena free %u\n", (unsigned)mote->arena_free());
#endif
#ifdef MOTE_HOST
    if (getenv("NOVA_FROST")) s_frost = atoi(getenv("NOVA_FROST")) % 3;
#endif
#ifdef MOTE_HOST
    if (getenv("NOVA_EMBER")) s_ember = atoi(getenv("NOVA_EMBER")) % 3;
#endif
    for (int k = GAL2_PL; k <= FBOSS_PL; k++) PL[k].tex = FROST[s_frost].tex;
    for (int k = GAL3_PL; k < NPL; k++) PL[k].tex = EMBER[s_ember].tex;
    galaxy_layout();
    foes_place();
#ifdef MOTE_HOST
    foes_test();
#endif
    coins_place();
    snowballs_place();
#ifdef MOTE_HOST
    if (getenv("NOVA_CARRY")) N.carry = 1;
#endif
    N.hearts = 3; N.pl = -1;
    if (!mote->load || mote->load(0, &s_save, sizeof s_save) < (int)sizeof s_save || s_save.magic != SAVE_MAGIC || s_save.gal > 2) memset(&s_save, 0, sizeof s_save);
#ifdef MOTE_HOST
    {   /* any test hook starts straight in the game; NOVA_MODE shows a screen: title, saved (title with a save), over, end */
        extern char **environ;
        for (char **e = environ; *e; e++) if (!strncmp(*e, "NOVA_", 5) && strncmp(*e, "NOVA_MODE", 9)) s_mode = M_PLAY;
        const char *m = getenv("NOVA_MODE");
        if (m) {
            s_mode = !strcmp(m, "over") ? M_OVER : !strcmp(m, "end") ? M_END : M_TITLE;
            if (!strcmp(m, "saved")) { s_save.magic = SAVE_MAGIC; s_save.gal = 1; } else if (s_mode == M_TITLE) memset(&s_save, 0, sizeof s_save);
            if (getenv("NOVA_MODE_T")) s_mode_t = (float)atof(getenv("NOVA_MODE_T"));
            if (getenv("NOVA_STARS")) s_save.stars = (uint16_t)atoi(getenv("NOVA_STARS"));
        }
    }
#endif
    fast_tables(); textures(); sky_build(); warts_build(); aurora_tables();
    for (int k = 0; k < NPL; k++) {
        const MoteImage *im = PL[k].tex; int top = 0;
        for (int i = 0; i < im->w * im->h / 2; i++) { int v = im->indices[i]; if ((v >> 4) > top) top = v >> 4; if ((v & 15) > top) top = v & 15; }
        s_npal[k] = top + 1;
    }
    for (int k = 0; k < NPL; k++)
        for (int i = 0; i < s_npal[k]; i++) {
            uint16_t c = PL[k].tex->palette[i];
            int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
            s_water[k][i] = b > r + 50 && b > g + 10;
            s_lava[k][i] = is_ember(k) && r >= 232 && g <= 72 && b <= 40;
        }
    mote->set_background_cb(sky_bg);
    s_sun = v3_norm(v3(-0.4f, 0.6f, 0.75f));
    mote->scene_set_sun(s_sun);
    mote->scene_set_near(NEAR);
    int start = 0;
#ifdef MOTE_HOST
    if (getenv("NOVA_PLANET")) start = atoi(getenv("NOVA_PLANET")) % NPL;
#endif
    place_on(start);
#ifdef MOTE_HOST
    if (getenv("NOVA_DIR")) {                      /* start facing a given way: "x y z  fx fy fz" */
        float d[6] = { 0, 1, 0, 0, 0, -1 };
        sscanf(getenv("NOVA_DIR"), "%f %f %f %f %f %f", &d[0], &d[1], &d[2], &d[3], &d[4], &d[5]);
        Vec3 up = v3_norm(v3(d[0], d[1], d[2]));
        N.pos = on_planet(start, up, 0); N.fwd = frame_on(up, v3(d[3], d[4], d[5])).r[2];
        s_cup = up; s_cfwd = N.fwd;
    }
    if (getenv("NOVA_ATVOLC")) {                   /* stand a few metres from this planet's launcher, facing it */
        float back = (float)atof(getenv("NOVA_ATVOLC"));
        Vec3 vd = dir3(SHROOM[N.pl]), st = dir3(START[N.pl]);
        Vec3 t = v3_norm(v3_sub(st, v3_scale(vd, v3_dot(st, vd))));
        float ang = back / PL[N.pl].r;
        Vec3 d = v3_norm(v3_add(v3_scale(vd, cosf(ang)), v3_scale(t, sinf(ang))));
        N.pos = on_planet(N.pl, d, 0);
        N.fwd = frame_on(d, v3_sub(vd, d)).r[2]; s_cfwd = N.fwd; s_cup = d;
    }
    if (getenv("NOVA_WIN")) { MW.st = MW_GONE; MW.rise = 1; }      /* Magmaw already beaten, the volcano up */
    if (getenv("NOVA_LIVES")) s_lives = atoi(getenv("NOVA_LIVES"));
    if (getenv("NOVA_LASTCOIN")) for (int k = 0; k < NPL; k++) if (s_pcoin[k]) s_pgot[k] = (uint8_t)(s_pcoin[k] - 1);   /* the next coin is each planet's last */
    if (getenv("NOVA_COINDBG")) for (int k = 0; k < NPL; k++) fprintf(stderr, "planet %d: %d coins\n", k, s_pcoin[k]);
    if (getenv("NOVA_LINEUP")) s_lineup = atoi(getenv("NOVA_LINEUP")) % NTHING;
    if (getenv("NOVA_TREE")) { s_treeview = atoi(getenv("NOVA_TREE")) % 5; s_lineup = 0; }
    if (getenv("NOVA_ONSHROOM")) {                 /* dropped above the toadstool */
        N.pos = on_planet(start, dir3(SHROOM[start]), 3.0f); N.st = ST_AIR; N.vu = 0; N.flapped = 1;
        s_cup = dir3(SHROOM[start]); s_cfwd = frame_on(s_cup, v3(0, 0, -1)).r[2];
    }
#endif
    Mat3 cf = frame_on(s_cup, s_cfwd);
    s_campos = v3_add(N.pos, v3_add(v3_scale(cf.r[2], -2.8f), v3_scale(s_cup, 3.0f)));
    s_ctgt = v3_add(N.pos, v3_scale(cf.r[2], 3.5f));
}

static void g_update(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    s_t += dt;
    if (s_msg_t > 0) s_msg_t -= dt;
    const MoteInput *in = mote->input();
    /* the galaxy on show: the one you're in, or, half way through a flight to another, the one ahead */
    s_gal = galaxy_of(N.st == ST_FLY && N.ft > 0.5f ? N.fto : N.pl);
    if (s_gal != s_skygal) {
        s_skygal = s_gal; sky_build();
        TINT = s_gal == 2 ? MOTE_RGB565(110, 20, 40) : MOTE_RGB565(150, 130, 210);
        RIM = s_gal == 2 ? MOTE_RGB565(255, 120, 40) : MOTE_RGB565(255, 236, 240);
        lut_build();
    }
    if (s_gal == 1) aurora_frame();
    if (s_gal == 2) { static int fi; if (!fi) { fire_init(); fi = 1; } fire_step(); parts_update(dt); }
#ifdef MOTE_HOST
    /* NOVA_BOSSBOT: a test pilot for the fight. Walks up to the Queen, side-steps her snaps,
     * and jumps on her head when it is stuck */
    static MoteInput bot;
    if (getenv("NOVA_BOSSBOT") && N.pl == FBOSS_PL && FB.st < FB_DIE) {
        /* the snowball fight: fetch the nearest snowball, then face the brute and throw from range,
         * stepping sideways while its snowballs are in the air */
        memset(&bot, 0, sizeof bot);
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
        Vec3 want = v3(0, 0, 0);
        Vec3 tob = v3_sub(fb_base(), N.pos); tob = v3_sub(tob, v3_scale(up, v3_dot(tob, up)));
        float db = v3_len(tob);
        int flying = 0; for (int i = 0; i < NFBS; i++) flying |= s_fbs[i].on;
        if (!N.carry) {
            float bd = 1e9f; Vec3 bt = v3(0, 0, 0);
            for (int i = 0; i < NSB; i++) if (s_sb[i].on && s_sb[i].pl == N.pl) {
                Vec3 t2 = v3_sub(on_planet(N.pl, s_sb[i].d, 0), N.pos); t2 = v3_sub(t2, v3_scale(up, v3_dot(t2, up)));
                if (v3_len(t2) < bd) { bd = v3_len(t2); bt = t2; }
            }
            if (bd < 1e8f) want = v3_scale(bt, 1.0f / fmaxf(bd, 1e-3f));
        } else {
            want = v3_scale(tob, 1.0f / fmaxf(db, 1e-3f));              /* face it (walking towards it turns her) */
            if (db < 12.0f && v3_dot(N.fwd, want) > 0.85f) { bot.just_pressed[MOTE_BTN_B] = 1; bot.held[MOTE_BTN_B] = 1; }
        }
        if (flying) want = v3_add(want, v3_scale(v3_norm(v3_cross(up, tob)), 1.0f));
        if (FB.st == FB_STOMP && N.st == ST_WALK && fabsf(ang_between(up, fb_up()) * PL[N.pl].r - FB.ring) < 1.2f) { bot.just_pressed[MOTE_BTN_A] = 1; bot.held[MOTE_BTN_A] = 1; }
        if (v3_len(want) > 0.05f) {
            Mat3 cm = frame_on(up, s_cfwd);
            float f = v3_dot(want, cm.r[2]), rgt = v3_dot(want, cm.r[0]), wl = v3_len(want);
            if (f > 0.38f * wl) bot.held[MOTE_BTN_UP] = 1;
            if (f < -0.38f * wl) bot.held[MOTE_BTN_DOWN] = 1;
            if (rgt > 0.38f * wl) bot.held[MOTE_BTN_RIGHT] = 1;
            if (rgt < -0.38f * wl) bot.held[MOTE_BTN_LEFT] = 1;
        }
        in = &bot;
    } else if (getenv("NOVA_BOSSBOT") && N.pl == FBOSS_PL && FB.st == FB_GONE && FB.jet >= 1) {
        memset(&bot, 0, sizeof bot);                   /* onto the ice jet */
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
        Vec3 tj = v3_sub(on_planet(N.pl, fb_up(), 0), N.pos); tj = v3_sub(tj, v3_scale(up, v3_dot(tj, up)));
        if (v3_len(tj) > 0.4f) {
            Mat3 cm = frame_on(up, s_cfwd); Vec3 want = v3_norm(tj);
            float f = v3_dot(want, cm.r[2]), rgt = v3_dot(want, cm.r[0]);
            if (f > 0.38f) bot.held[MOTE_BTN_UP] = 1;
            if (f < -0.38f) bot.held[MOTE_BTN_DOWN] = 1;
            if (rgt > 0.38f) bot.held[MOTE_BTN_RIGHT] = 1;
            if (rgt < -0.38f) bot.held[MOTE_BTN_LEFT] = 1;
        }
        in = &bot;
    } else if (getenv("NOVA_BOSSBOT") && N.pl == BOSS_PL) {
        memset(&bot, 0, sizeof bot);
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
        Vec3 want = v3(0, 0, 0);
        Vec3 tob = v3_sub(bj_base(), N.pos); tob = v3_sub(tob, v3_scale(up, v3_dot(tob, up)));
        float db = v3_len(tob);
        static int jumped;
        if (BJ.st == BJ_GONE) {
            if (BJ.giant >= 1) {                       /* the step, then onto the giant toadstool */
                static int sprung;
                if (N.st == ST_WALK) sprung = 0;
                if (N.st == ST_AIR && N.vu > 8.0f) sprung = 1;
                Vec3 ts = v3_sub(on_planet(N.pl, step_dir(), 0), N.pos); ts = v3_sub(ts, v3_scale(up, v3_dot(ts, up)));
                Vec3 tg = sprung ? tob : ts;
                float dg = v3_len(tg);
                if (dg > 0.25f) want = v3_scale(tg, 1.0f / dg);
                if (N.st == ST_WALK && !sprung && dg < 1.6f) { bot.just_pressed[MOTE_BTN_A] = 1; bot.held[MOTE_BTN_A] = 1; }
            }
        } else if (BJ.st == BJ_WIND || BJ.st == BJ_LUNGE) {
            want = v3_norm(v3_cross(up, tob));          /* side-step */
        } else if (BJ.st == BJ_STUCK) {
            Vec3 th = v3_sub(BJ.head, N.pos); th = v3_sub(th, v3_scale(up, v3_dot(th, up)));
            float dh = v3_len(th);
            if (dh > 0.3f) want = v3_scale(th, 1.0f / dh);
            if (N.st == ST_WALK && dh < 2.2f && !jumped) { bot.just_pressed[MOTE_BTN_A] = 1; bot.held[MOTE_BTN_A] = 1; jumped = 1; }
            if (N.st == ST_AIR && N.vu < 1.0f && !N.flapped && dh < 1.5f) { bot.just_pressed[MOTE_BTN_A] = 1; bot.held[MOTE_BTN_A] = 1; }
        } else {
            jumped = 0;
            if (db > 4.0f) want = v3_scale(tob, 1.0f / db);
        }
        if (v3_len(want) > 0.1f) {
            Mat3 cm = frame_on(up, s_cfwd);
            float f = v3_dot(want, cm.r[2]), rgt = v3_dot(want, cm.r[0]);
            if (f > 0.38f) bot.held[MOTE_BTN_UP] = 1;
            if (f < -0.38f) bot.held[MOTE_BTN_DOWN] = 1;
            if (rgt > 0.38f) bot.held[MOTE_BTN_RIGHT] = 1;
            if (rgt < -0.38f) bot.held[MOTE_BTN_LEFT] = 1;
        }
        in = &bot;
    }
#endif
    /* the screens round the game: the title, running out of hearts, game over, the ending */
    static MoteInput s_none, s_fake;
    const MoteInput *pad = in;                       /* the real buttons, for the menus */
    s_mode_t += dt;
    if (s_fade > 0) s_fade -= dt * 2.5f;
    s_orbit = s_mode == M_TITLE || s_mode == M_END ? 0.35f : 0;
    if (s_mode == M_PLAY && s_dying > 0) {
        in = &s_none;
        s_dying -= dt;
        if (s_dying <= 0) {
            if (--s_lives > 0) { restart_at(N.pl); s_fade = 1; }
            else { s_dying = 0; s_mode = M_OVER; s_mode_t = 0; s_sel = 0; s_msg_t = 0; }
        }
    } else if (s_mode == M_TITLE) {
        in = &s_none; s_grace = 1;
        if (has_save() && (mote_just_pressed(pad, MOTE_BTN_UP) || mote_just_pressed(pad, MOTE_BTN_DOWN))) { s_sel ^= 1; SFX(menu); }
        if (s_mode_t > 0.5f && mote_just_pressed(pad, MOTE_BTN_A)) { SND(confirm); start_game(has_save() && s_sel == 0); }
    } else if (s_mode == M_OVER) {
        in = &s_none;
        if (mote_just_pressed(pad, MOTE_BTN_UP) || mote_just_pressed(pad, MOTE_BTN_DOWN)) { s_sel ^= 1; SFX(menu); }
        if (s_mode_t > 0.6f && mote_just_pressed(pad, MOTE_BTN_A)) {
            SND(confirm);
            if (s_sel == 0) {                        /* again, from the start of this galaxy */
                int g = galaxy_of(N.pl);
                s_lives = 3; restart_at(g == 2 ? GAL3_PL : g == 1 ? GAL2_PL : 0);
                s_mode = M_PLAY; s_mode_t = 0; s_fade = 1;
            } else to_title();
        }
    } else if (s_mode == M_END) {
        /* home: she hops about while the sky sparkles, and the words go by */
        s_grace = 1;
        memset(&s_fake, 0, sizeof s_fake);
        if (N.st == ST_WALK && fmodf(s_mode_t, 1.3f) < dt) { s_fake.just_pressed[MOTE_BTN_A] = 1; s_fake.held[MOTE_BTN_A] = 1; }
        in = &s_fake;
        if (s_mode_t > 9.0f && mote_just_pressed(pad, MOTE_BTN_A)) { SND(confirm); to_title(); }
    }
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_DIE") && ++fr == atoi(getenv("NOVA_DIE"))) lose(); }     /* out of hearts at this frame */
#endif
#ifdef MOTE_HOST
    /* a tester's shortcut: hold LB and RB and press B to skip to the next planet */
    if (s_mode == M_PLAY && s_dying <= 0 && mote_pressed(in, MOTE_BTN_LB) && mote_pressed(in, MOTE_BTN_RB) && mote_just_pressed(in, MOTE_BTN_B) && N.st != ST_FLY)
        place_on(N.pl + 1 < NPL ? N.pl + 1 : 0);
#endif
    if (N.frozen > 0) { static MoteInput still; N.frozen -= dt; N.vt = v3(0, 0, 0); in = &still; }   /* frozen stiff */
    if (s_mode != M_OVER) nova_update(in, dt);
    if (s_lineup < 0 && s_mode == M_PLAY) { foes_update(dt); coins_update(dt); boss_update(dt); fb_update(dt); snowballs_update(in, dt); jets_update(dt); mw_update(dt); volcano_update(dt); }
    else if (s_lineup < 0 && s_mode != M_OVER) coins_update(dt);
    trail_update(dt, N.st == ST_FLY, v3_add(N.pos, v3_scale(s_cup, 0.5f)));
    camera_update(in, dt);
#ifdef MOTE_HOST
    { static int fr; if (getenv("NOVA_PROF") && ++fr % 30 == 0) fprintf(stderr, "frame: planet %d balls %d tris %d bb %d trace_us %u  nova %d/%d scenery %d/%d foes %d/%d\n", N.pl, s_nball, s_ntri, s_nbb, s_us_bg / 30, s_prof[0][0], s_prof[0][1], s_prof[1][0], s_prof[1][1], s_prof[3][0], s_prof[3][1]); }
    s_prof[1][0] = s_prof[1][1] = 0;
#endif
    { static int f2; if (++f2 % 30 == 0) s_us_bg = 0; }
    s_nball = 0; s_ntri = 0; s_nbb = 0;
    s_nsh = 0; s_ncap = 0; s_cur_pl = N.pl;
    /* Nova first: she always gets her spheres, whatever else is in view */
    int show_nova = N.inv <= 0 || ((int)(s_t * 12) & 1);
#ifdef MOTE_HOST
    if (getenv("NOVA_REVIEW")) show_nova = 0;
#endif
    { int b0 = s_nball, t0 = s_ntri; if (show_nova) draw_nova(); s_prof[0][0] = s_nball - b0; s_prof[0][1] = s_ntri - t0; }
    for (int k = 0; k < NPL; k++) {
        if (!shown(k)) continue;
        float d = v3_len(v3_sub(PL[k].c, s_cam));
        if (d > 70) continue;
        draw_shroom(k);
        if (d < 40) draw_flowers(k);
        if (d < 50 && is_ember(k)) draw_ember_scenery(k);
        if (d < 50 && is_frost(k)) {
            { int b0 = s_nball, t0 = s_ntri; draw_frost_scenery(k); s_prof[1][0] += s_nball - b0; s_prof[1][1] += s_ntri - t0; }
#ifdef MOTE_HOST
            if (!getenv("NOVA_JET") && !getenv("NOVA_SNOWBOSS") && !getenv("NOVA_FROSTTHING"))
#endif
            {
                if ((jet_ready(k) && k == s_cur_pl) || (s_jetblast > 0 && s_jetpl == k)) {
                    Vec3 jd = dir3(SHROOM[k]); Mat3 jm = frame_on(jd, v3(0, 0, 1));
                    draw_icejet(0, on_planet(k, jd, 0), &jm, s_t, N.pl == k ? s_jetch : 0, s_jetblast > 0 && s_jetpl == k ? 1.0f - s_jetblast : 0);
                    add_shadow(k, jd, 0.9f);
                }
            }
        }
#ifdef MOTE_HOST
        if (k == GAL3_PL && getenv("NOVA_EMBERTHING")) {
            Vec3 jd = v3_norm(v3_add(dir3(START[k]), v3_scale(N.fwd, 0.3f)));      /* just ahead of Nova */
            float y = getenv("NOVA_YAW") ? (float)atof(getenv("NOVA_YAW")) * 3.14159265f / 180.0f : 0;
            Mat3 jm = frame_on(jd, v3(cosf(y), 0, sinf(y)));
            Vec3 b = on_planet(k, jd, 0);
            int alt = getenv("NOVA_ALT") != 0;
            switch (atoi(getenv("NOVA_EMBERTHING"))) {
            case 0: draw_cinderbug(b, &jm, s_t, alt); break;
            case 1: draw_spitter(b, &jm, s_t, alt); break;
            case 2: draw_flicker(b, &jm, s_t); break;
            case 3: draw_magmite(b, &jm, s_t, alt); break;
            case 4: draw_fizzle(b, &jm, s_t, alt); break;
            case 5: draw_fireball(at(b, &jm, 0, alt ? 0.3f : 1.6f, 0), s_t); break;
            case 6: for (int q = 0; q < 5; q++) flame_at(at(b, &jm, 0.1f * sinf(q * 2.0f + s_t * 5), 0.4f + q * 0.7f, 0), 1.3f - q * 0.12f, s_t + q * 0.2f);   /* a vent erupting */
                    ball(at(b, &jm, 0, -0.1f, 0), 0.4f, &jm, T_CRUST); break;
            case 7: { Mat3 r = pitch_frame(&jm, s_t * 3); toon_model(&magmarock_a, at(b, &jm, 0, 0.6f, 0), &r, 1.6f); break; }   /* a rolling boulder */
            case 8: { float h = alt ? 0.5f : 3.0f; draw_fireball(at(b, &jm, 0, h, 0), s_t); add_shadow(k, jd, alt ? 0.6f : 0.25f); break; }   /* a falling rock */
            }
            add_shadow(k, jd, 0.45f);
        }
        if (k == GAL2_PL && getenv("NOVA_FROSTTHING")) {
            Vec3 jd = dir3(SHROOM[k]);
            float y = getenv("NOVA_YAW") ? (float)atof(getenv("NOVA_YAW")) * 3.14159265f / 180.0f : 0;
            Mat3 jm = frame_on(jd, v3(cosf(y), 0, sinf(y)));
            Vec3 b = on_planet(k, jd, 0);
            int alt = getenv("NOVA_ALT") != 0;
            switch (atoi(getenv("NOVA_FROSTTHING"))) {
            case 0: draw_slidey(b, &jm, s_t, alt); break;
            case 1: draw_frostbite(b, &jm, s_t, alt); break;
            case 2: draw_flurry(b, &jm, s_t, alt ? 0.5f : 1.2f); break;
            case 3: draw_rollo(b, &jm, s_t, alt, 1.0f); break;
            case 4: draw_puffle(b, &jm, s_t, alt); break;
            case 5: draw_bigsnowball(b, &jm, s_t, 1.0f); break;
            case 6: draw_icicles(b, &jm, s_t); break;
            case 7: draw_aurora_beam(PL[k].c, v3_norm(v3(0.6f, 0.2f, 0.75f)), PL[k].r, s_t); break;
            case 8: draw_thinice(b, &jm, s_t); break;
            }
            add_shadow(k, jd, 0.45f);
        }
        if (k == GAL2_PL && getenv("NOVA_SNOWBOSS")) {
            Vec3 jd = dir3(SHROOM[k]);
            float y = getenv("NOVA_YAW") ? (float)atof(getenv("NOVA_YAW")) * 3.14159265f / 180.0f : 0;
            Mat3 jm = frame_on(jd, v3(cosf(y), 0, sinf(y)));
            float wv = getenv("NOVA_WIND") ? (float)atof(getenv("NOVA_WIND")) : 0;
            if (atoi(getenv("NOVA_SNOWBOSS")) == 3) draw_snowmon(on_planet(k, jd, 0), &jm, s_t, wv);
            else draw_snowboss(atoi(getenv("NOVA_SNOWBOSS")), on_planet(k, jd, 0), &jm, s_t, wv);
            add_shadow(k, jd, 1.4f);
        }
        if (k == GAL2_PL && getenv("NOVA_JET")) {
            Vec3 jd = dir3(SHROOM[k]);
            Mat3 jm = frame_on(jd, v3(0, 0, 1));
            float ch = getenv("NOVA_JETCH") ? (float)atof(getenv("NOVA_JETCH")) : 0, bl = getenv("NOVA_JETBL") ? (float)atof(getenv("NOVA_JETBL")) : 0;
            draw_icejet(atoi(getenv("NOVA_JET")), on_planet(k, jd, 0), &jm, s_t, ch, bl);
            add_shadow(k, jd, 0.9f);
        }
#endif
    }
    for (int i = 0; i < NTREE && s_treeview < 0 && s_gal == 0; i++)
        if (v3_len(v3_sub(PL[TREES[i].pl].c, s_cam)) < 70) draw_tree(&TREES[i], i);
    /* clouds drifting in the open sky */
    static const float CL[][4] = { { -24, 4, -30, 8 }, { 34, -4, -36, 10 }, { -34, -10, -14, 9 }, { 2, 30, -40, 7 }, { 38, 10, -12, 8 },
                                   { -30, 30, -72, 9 }, { 36, 26, -84, 10 }, { -14, 50, -110, 8 } };
    for (int i = 0; i < 8 && !is_frost(N.pl) && !is_ember(N.pl); i++) {
        Vec3 cp = v3(CL[i][0] + 0.6f * sinf(s_t * 0.2f + i), CL[i][1], CL[i][2]);
        /* never in the way: not near the camera, nor anywhere along the view to Nova */
        Vec3 a = s_cam, ab = v3_sub(N.pos, s_cam);
        float t = v3_dot(v3_sub(cp, a), ab) / fmaxf(1e-3f, v3_dot(ab, ab));
        if (t < 0) t = 0;
        if (t > 1.5f) t = 1.5f;
        Vec3 near = v3_add(a, v3_scale(ab, t));
        if (v3_len(v3_sub(cp, near)) < CL[i][3] * 0.8f + 2.0f) continue;
        if (v3_len(v3_sub(cp, s_cam)) < CL[i][3] + 6.0f) continue;
        int inside = 0;
        for (int k = 0; k < NPL; k++) if (v3_len(v3_sub(cp, PL[k].c)) < PL[k].r + CL[i][3]) inside = 1;
        if (inside) continue;
        bb(cp, &cloud_img, 0, 0, 0, 0, CL[i][3], MOTE_BLEND_NONE);
    }
    if (s_lineup >= 0) {
        Vec3 tp, tup; Mat3 tm;
        lineup_place(&tp, &tup, &tm);
        if (s_treeview >= 0) { tree_style(s_treeview, tp, &tm, 1.0f, s_t); add_shadow(0, tup, 0.95f); }
#ifdef MOTE_HOST
        else if (getenv("NOVA_BOSS")) {
            Mat3 dm = tm;
            if (getenv("NOVA_YAW")) { float y = (float)atof(getenv("NOVA_YAW")) * 3.14159265f / 180.0f;
                dm = frame_on(tup, v3_add(v3_scale(tm.r[2], cosf(y)), v3_scale(tm.r[0], sinf(y)))); }
            float op = getenv("NOVA_OPEN") ? (float)atof(getenv("NOVA_OPEN")) : 0.6f;
            draw_bloomjaw(atoi(getenv("NOVA_BOSS")), tp, &dm, s_t, op); add_shadow(0, tup, 1.4f);
        }
#endif
        else {
            Mat3 dm = tm; float tt = s_t;
#ifdef MOTE_HOST
            if (getenv("NOVA_YAW")) {             /* turn the model (not the camera) to see another side */
                float y = (float)atof(getenv("NOVA_YAW")) * 3.14159265f / 180.0f;
                dm = frame_on(tup, v3_add(v3_scale(tm.r[2], cosf(y)), v3_scale(tm.r[0], sinf(y))));
            }
            if (getenv("NOVA_REVIEW") && THINGS[s_lineup].fn == draw_acorn) tt = 1.9f;    /* just landing */
#endif
            THINGS[s_lineup].fn(tp, &dm, tt); add_shadow(0, tup, 0.45f);
        }
    }
    if (s_gal == 2) { fires_draw(); parts_draw(); mw_draw();
                      if (is_ember(N.pl) && N.st != ST_FLY && (N.pl != EBOSS_PL || MW.st == MW_GONE)) draw_volcano(N.pl, s_volch, N.pl == EBOSS_PL ? ease(MW.rise) : 1.0f); }
    if (s_lineup < 0) { int b0 = s_nball, t0 = s_ntri; foes_draw(); s_prof[3][0] = s_nball - b0; s_prof[3][1] = s_ntri - t0; coins_draw(); boss_draw(); fb_draw(); snowballs_draw(); }
    trail_draw();
    if (s_mode == M_END) {
        /* sparkling bursts in the sky all round her */
        for (int k = 0; k < 5; k++) {
            float ph = s_mode_t / 1.7f + k * 0.37f; int n = (int)ph; float u = ph - n, e = 1 - (1 - u) * (1 - u);
            uint32_t h = hash32((uint32_t)(n * 5 + k + 1) * 2654435761u);
            float a = (h & 1023) / 1023.0f * 6.2832f, rad = 5.0f + (h >> 10 & 255) / 64.0f, hi = 3.5f + (h >> 18 & 255) / 70.0f;
            Vec3 c = v3_add(N.pos, v3_add(v3_scale(s_cup, hi), v3_add(v3_scale(s_camb.r[0], cosf(a) * rad), v3_scale(s_camb.r[2], sinf(a) * rad))));
            for (int q = 0; q < 12; q++) {
                float b = q * 0.5236f, rr = (q & 1 ? 2.3f : 1.5f) * e;
                bb(v3_add(c, v3_add(v3_scale(s_camb.r[0], cosf(b) * rr), v3_scale(s_camb.r[1], sinf(b) * rr - 1.4f * u * u))), &sparkle_img, 0, 0, 0, 0, 0.14f + 0.3f * (1 - u), MOTE_BLEND_NONE);
            }
        }
    }
}

static void heart(uint16_t *fb, int x, int y, uint16_t c) {
    static const char *H[7] = { ".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X...", "......." };
    for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (H[j][i] == 'X') fb[(y + j) * 128 + x + i] = c;
}
static void dim(uint16_t *fb, int k) {              /* the whole screen darker: k of 256 */
    if (k < 0) k = 0;
    for (int i = 0; i < 128 * 128; i++) { uint16_t c = fb[i]; fb[i] = (uint16_t)((((c >> 11) * k >> 8) << 11) | ((((c >> 5) & 63) * k >> 8) << 5) | ((c & 31) * k >> 8)); }
}
/* a centred line with a dark edge, readable over anything; mark: a sparkle beside it (the menu's choice) */
static void say(uint16_t *fb, int size, int y, uint16_t col, const char *s, int mark) {
    const MoteFont *f = mote->ui_font ? mote->ui_font(size) : 0;
    static const int8_t O[5][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 } };
    for (int k = 0; k < 5; k++) mote_ftextc(mote, fb, f, 64 + O[k][0], y + O[k][1], MOTE_RGB565(40, 24, 70), s);
    mote_ftextc(mote, fb, f, 64, y, col, s);
    if (mark) mote->blit(fb, &sparkle_img, 64 - mote_fontw(f, s) / 2 - 11, y + 3, 0, 0, 8, 8, 0, 0, 128);
}
/* the stars earned, of the planets that have one: a gold star and "3/12", centred */
static void stars_line(uint16_t *fb, int y) {
    char b[8]; frac(b, star_count(), star_planets());
    const MoteFont *f = mote->ui_font(MOTE_FONT_MED);
    int w = mote_fontw(f, b) + 11;
    mote->blit(fb, &star_img, 64 - w / 2, y + 2, 0, 0, 9, 9, 0, 0, 128);
    for (int k = 0; k < 4; k++) mote->text_font(fb, f, b, 64 - w / 2 + 11 + (k == 0) - (k == 1), y + (k == 2) - (k == 3), MOTE_RGB565(40, 24, 70));
    mote->text_font(fb, f, b, 64 - w / 2 + 11, y, MOTE_RGB565(255, 236, 120));
}
static const MoteImage *logo(void) { return &logo_a_img; }
static void g_overlay(uint16_t *fb) {
#ifdef MOTE_HOST
    struct timespec ts0, ts1; clock_gettime(CLOCK_MONOTONIC, &ts0);
#endif
    /* (the planets are traced in the background pass now) */
#ifdef MOTE_HOST
    if (getenv("NOVA_DDBG")) {
        Vec3 up = v3_norm(v3_sub(N.pos, PL[N.pl].c));
        Vec3 hp = v3_add(N.pos, v3_scale(up, 0.8f));
        Vec3 w = v3_sub(hp, s_cam);
        float z = v3_dot(w, s_camb.r[2]);
        float f = 64.0f / tanf(s_fov * 0.5f * 3.14159265f / 180.0f);
        int sx = (int)(64 + f * v3_dot(w, s_camb.r[0]) / z), sy = (int)(64 - f * v3_dot(w, s_camb.r[1]) / z);
        const uint16_t *dep = mote->depth_buffer();
        if (sx >= 0 && sx < 128 && sy >= 0 && sy < 128)
            fprintf(stderr, "head at (%d %d) z %.2f expect d %u, buffer %u (z %.2f) pix %04x\n", sx, sy, z, (unsigned)(65535.0f * NEAR / z), dep[sy * 128 + sx], 65535.0f * NEAR / (dep[sy * 128 + sx] + 1e-3f), fb[sy * 128 + sx]);
    }
#endif
#ifdef MOTE_HOST
    { static int prof = -1, fr; static uint32_t acc; if (prof < 0) prof = getenv("NOVA_PROF") != 0;
      clock_gettime(CLOCK_MONOTONIC, &ts1); acc += (uint32_t)((ts1.tv_sec - ts0.tv_sec) * 1000000 + (ts1.tv_nsec - ts0.tv_nsec) / 1000); if (prof && ++fr % 30 == 0) { fprintf(stderr, "trace %u us/frame\n", acc / 30); acc = 0; } }
#endif
    int hud = s_lineup < 0 && s_mode == M_PLAY;
#ifdef MOTE_HOST
    if (getenv("NOVA_CAM")) hud = 0;
#endif
    if (hud) {
        for (int k = 0; k < 3; k++) heart(fb, 3 + k * 9, 3, k < N.hearts ? MOTE_RGB565(255, 90, 120) : MOTE_RGB565(120, 100, 140));
        char lb[2] = { (char)('0' + (s_lives > 9 ? 9 : s_lives)), 0 };       /* her lives */
        mote->blit(fb, &life_img, 34, 2, 0, 0, 9, 9, 0, 0, 128);
        mote->text_font(fb, mote->ui_font(MOTE_FONT_MED), lb, 45, 1, MOTE_RGB565(255, 255, 255));
    }
    if (hud) {
        char b[8]; int n = s_coins, len = 0; char t[8];
        do { t[len++] = (char)('0' + n % 10); n /= 10; } while (n && len < 7);
        for (int k = 0; k < len; k++) b[k] = t[len - 1 - k];
        b[len] = 0;
        const MoteFont *ft = mote->ui_font(MOTE_FONT_MED);
        int w = len * 8;
        mote->blit_ex(fb, &coin_img, 120 - w - 3, 7, 0, 0, 16, 16, 0, 0.625f, MOTE_BLEND_NONE, 0, 128);
        mote->text_font(fb, ft, b, 125 - w, 1, s_coin_flash > 0 ? MOTE_RGB565(255, 255, 255) : MOTE_RGB565(255, 230, 120));
    }
    if (hud && N.st != ST_FLY && s_pcoin[N.pl]) {       /* this planet's coins, and its star (gold once every one has been collected) */
        char b[8]; frac(b, s_pgot[N.pl], s_pcoin[N.pl]);
        const MoteFont *ft = mote->ui_font(MOTE_FONT_MED);
        int w = mote_fontw(ft, b);
        mote->blit(fb, &star_img, 125 - w - 11, 116, s_save.stars >> N.pl & 1 ? 0 : 9, 0, 9, 9, 0, 0, 128);
        for (int k = 0; k < 4; k++) mote->text_font(fb, ft, b, 126 - w + (k == 0) - (k == 1), 115 + (k == 2) - (k == 3), MOTE_RGB565(40, 24, 70));    /* a dark edge: it sits over pale ground */
        mote->text_font(fb, ft, b, 126 - w, 115, MOTE_RGB565(255, 255, 255));
    }
    if (hud && N.pl == EBOSS_PL && MW.st < MW_DIE)
        for (int k = 0; k < 3; k++) heart(fb, 51 + k * 9, 118, k < MW.hp ? MOTE_RGB565(255, 150, 40) : MOTE_RGB565(120, 100, 140));
    if (hud && N.pl == FBOSS_PL && FB.st < FB_DIE)
        for (int k = 0; k < 5; k++) heart(fb, 42 + k * 9, 118, k < FB.hp ? MOTE_RGB565(150, 230, 255) : MOTE_RGB565(120, 100, 140));
    if (hud && N.pl == BOSS_PL && BJ.st < BJ_DIE)
        for (int k = 0; k < 3; k++) heart(fb, 51 + k * 9, 118, k < 3 - BJ.hits ? MOTE_RGB565(110, 210, 110) : MOTE_RGB565(120, 100, 140));
    if (s_msg_t > 0 && s_msg && hud) {
        const MoteFont *f = mote->ui_font ? mote->ui_font(MOTE_FONT_MED) : 0;
        mote_ftextc(mote, fb, f, 64, 10, MOTE_RGB565(255, 255, 255), s_msg);
    }
    const uint16_t WH = MOTE_RGB565(255, 255, 255), YL = MOTE_RGB565(255, 236, 120), GR = MOTE_RGB565(200, 196, 220);
    int blink = fmodf(s_t, 1.0f) < 0.6f;
    if (s_lineup >= 0) return;
    if (s_mode == M_PLAY) {
        if (s_dying > 0 && s_dying < 0.6f) dim(fb, (int)(256 * s_dying / 0.6f));       /* out to black, and back in */
        else if (s_fade > 0) dim(fb, (int)(256 * (1 - s_fade)));
    } else if (s_mode == M_TITLE) {
        if (s_fade > 0) dim(fb, (int)(256 * (1 - s_fade)));
        const MoteImage *lg = logo();
        mote->blit(fb, lg, (128 - lg->w) / 2, 5 + (int)(1.5f + 1.5f * sinf(s_t * 2.0f)), 0, 0, lg->w, lg->h, 0, 0, 128);
        int st = star_count();
        if (has_save()) {
            say(fb, MOTE_FONT_MED, st ? 86 : 96, s_sel == 0 ? YL : GR, "CONTINUE", s_sel == 0);
            say(fb, MOTE_FONT_MED, st ? 99 : 110, s_sel == 1 ? YL : GR, "NEW GAME", s_sel == 1);
        } else if (blink) say(fb, MOTE_FONT_MED, st ? 98 : 106, WH, "PRESS A", 0);
        if (st) stars_line(fb, 114);
    } else if (s_mode == M_OVER) {
        dim(fb, 256 - (int)(150 * fminf(1, s_mode_t * 2)));
        say(fb, MOTE_FONT_LARGE, 26, WH, "GAME OVER", 0);
        say(fb, MOTE_FONT_MED, 66, s_sel == 0 ? YL : GR, "TRY AGAIN", s_sel == 0);
        say(fb, MOTE_FONT_MED, 82, s_sel == 1 ? YL : GR, "QUIT", s_sel == 1);
    } else if (s_mode == M_END) {
        if (s_mode_t < 4.0f) {
            say(fb, MOTE_FONT_LARGE, 14, YL, "YOU DID IT!", 0);
            if (s_mode_t > 1.2f) { say(fb, MOTE_FONT_MED, 96, WH, "THE GALAXIES", 0); say(fb, MOTE_FONT_MED, 110, WH, "ARE SAFE!", 0); }
        } else if (s_mode_t < 8.5f) {
            const MoteImage *lg = logo();
            mote->blit(fb, lg, (128 - lg->w) / 2, 6, 0, 0, lg->w, lg->h, 0, 0, 128);
            say(fb, MOTE_FONT_MED, 96, GR, "A GAME BY", 0); say(fb, MOTE_FONT_MED, 110, WH, "AUSTINIO7116", 0);
        } else {
            char b[24]; int n = s_coins, len = 0; char t[8];
            do { t[len++] = (char)('0' + n % 10); n /= 10; } while (n && len < 7);
            for (int k = 0; k < len; k++) b[k] = t[len - 1 - k];
            memcpy(b + len, " COINS", 7);
            say(fb, MOTE_FONT_LARGE, 14, YL, "THE END", 0);
            say(fb, MOTE_FONT_MED, 84, WH, b, 0);
            stars_line(fb, 98);
            if (blink && s_mode_t > 9.0f) say(fb, MOTE_FONT_MED, 112, GR, "PRESS A", 0);
        }
    }
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = { .max_lines = 600, .max_tris = 2800, .depth = 1, .max_tex_spheres = 240, .max_billboards = 300 },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Nova", "austinio7116");
MOTE_GAME_VERSION("1.0.0");
