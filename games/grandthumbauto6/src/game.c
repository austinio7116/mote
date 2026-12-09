/*
 * Grand Thumb Auto VI — a spoof of the genre's next big thing, on the Thumby Color.
 * The Thumb Keys: a chain of islands, one highway, a couple on the run.
 *
 * Stage 1: the world and driving. See gt6.h for the file layout.
 */
#include <stddef.h>
#include "play.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef MOTE_HOST
#include <signal.h>
#include <execinfo.h>
#include <unistd.h>
static void segv(int sig) { void *b[48]; int n = backtrace(b, 48); backtrace_symbols_fd(b, n, 2); signal(sig, SIG_DFL); raise(sig); }
#endif
#include "pickups.h"
#include "logo.h"
#include "logo_glow.h"
#include "cash.sfx.h"
#include "crash.sfx.h"
#include "siren_hi.sfx.h"
#include "siren_lo.sfx.h"
#include "bust.sfx.h"
#include "hurt.sfx.h"

MOTE_GAME_MODULE();
MOTE_GAME_META("Grand Thumb Auto VI", "austinio7116");
MOTE_GAME_VERSION("1.0.0");
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

const MoteApi *g_api;
const MoteFont *g_fmed, *g_fbig;

int   g_pc = 0;                 /* the car you are driving */
Vec3  g_cam = { 0, 5, 0 };
static Vec3 g_tgt = { 0, 0, 0 };
float g_time;
static const char *g_place; static float g_place_t;
static int   g_showfps;
float g_tod = 0.1f;          /* 0 day, 0.5 sunset, ~0.75 night */
static float g_tod_fixed = -1;
/* on foot: where you are, which way you face, how far you've walked (for the
 * walk cycle); g_onfoot = 0 when driving g_car[g_pc] */
int   g_onfoot;
float g_fx, g_fz, g_fyaw, g_fanim, g_fspeed;
/* money, and how badly the police want you (0..5 stars) */
int   g_cash;
int   g_wanted;
static float g_heat_t;               /* seconds since your last crime */
static float g_bust_t;               /* seconds pinned by a cruiser */
static float g_ram_cd;
/* cash lying about on the pavements */
#define NCASH 8
static struct { int alive, amount; float x, z; } g_pick[NCASH];

/* SFX with a throttle (a pile-up mustn't stack dozens of voices), after GrandThumbAuto */
static void sfx(const MoteSfx *sx, float g);
void play_sfx(const MoteSfx *sx, float g) { sfx(sx, g); }
static void sfx(const MoteSfx *sx, float g) {
    if (!g_api->audio_play_sfx) return;
    static const MoteSfx *lp[8]; static uint32_t lt[8];
    uint32_t now = (uint32_t)g_api->micros();
    for (int i = 0; i < 8; i++) if (lp[i] == sx) { if (now - lt[i] < 55000u) return; lt[i] = now; g_api->audio_play_sfx(sx, g); return; }
    int o = 0; for (int i = 1; i < 8; i++) if (lt[i] < lt[o]) o = i;
    lp[o] = sx; lt[o] = now; g_api->audio_play_sfx(sx, g);
}
void crime(int stars) {
    if (g_wanted < 5) g_wanted += stars;
    if (g_wanted > 5) g_wanted = 5;
    g_heat_t = 0;
}
/* a big centre-screen message: SPLASH!, BUSTED, ... */
static const char *g_msg; static float g_msg_t; static uint16_t g_msg_col;
void say(const char *m, float t, uint16_t col) { g_msg = m; g_msg_t = t; g_msg_col = col; }

static void bg(uint16_t *fb, int y0, int y1) { world_bg(fb, y0, y1); }

/* ---- the engine: a streamed drone, two saws an octave apart and a breath of
 * noise, pitched by speed through the gears and louder on the throttle */
static volatile float g_eng_f = 50.0f, g_eng_a = 0.0f;
static float g_eng_ph, g_eng_ph2, g_eng_nz;
static uint32_t g_eng_rng = 0x2468ACEu;
static int engine_fill(int16_t *out, int n) {
    float inc = g_eng_f / 22050.0f, inc2 = inc * 0.5f, a = g_eng_a;
    for (int i = 0; i < n; i++) {
        g_eng_ph += inc;   if (g_eng_ph >= 1.0f) g_eng_ph -= 1.0f;
        g_eng_ph2 += inc2; if (g_eng_ph2 >= 1.0f) g_eng_ph2 -= 1.0f;
        g_eng_rng = g_eng_rng * 1664525u + 1013904223u;
        float nz = ((int)(g_eng_rng >> 9) & 0x3FFF) / 8192.0f - 1.0f;
        g_eng_nz += (nz - g_eng_nz) * 0.4f;
        float v = (g_eng_ph * 2 - 1) * 0.42f + (g_eng_ph2 * 2 - 1) * 0.4f + g_eng_nz * 0.18f;
        int sm = (int)(v * a * 6500.0f);
        out[i] = (int16_t)(sm > 32767 ? 32767 : sm < -32768 ? -32768 : sm);
    }
    return n;
}
static void engine_update(float thr, float dt) {
    float want_f = 0, want_a = 0;
    if (!g_onfoot && g_car[g_pc].alive && !g_car[g_pc].sunk) {
        float sp = fabsf(g_car[g_pc].speed);
        if (g_car[g_pc].model == CM_JETSKI) { want_f = 70 + sp * 6.5f; want_a = 0.22f + 0.4f * fabsf(thr); }
        else if (g_car[g_pc].model == CM_SKIPPER) { float t = g_car[g_pc].thr; want_f = 46 + t * 44 + sp * 0.3f; want_a = 0.2f + 0.35f * t; }
        else if (g_car[g_pc].model == CM_TANK) { want_f = 24 + sp * 2.2f; want_a = 0.3f + 0.25f * fabsf(thr); }
        else {
            /* four gears: the revs climb through each, then drop at the change */
            static const float GEAR[5] = { 0, 9, 18, 28, 60 };
            int g = 0; while (g < 3 && sp > GEAR[g + 1]) g++;
            float t = (sp - GEAR[g]) / (GEAR[g + 1] - GEAR[g]);
            want_f = 38 + 34 * t + g * 6 + fabsf(thr) * 8;
            want_a = 0.16f + 0.3f * fabsf(thr) + 0.08f * clampf(sp / 30, 0, 1);
        }
    }
    float k = clampf(10 * dt, 0, 1);
    g_eng_f += (want_f > 0 ? want_f : g_eng_f) * k - g_eng_f * k;
    g_eng_a += (want_a - g_eng_a) * clampf(6 * dt, 0, 1);
}

/* ---- saving: what matters between sessions, in one key-value blob */
#define SAVE_MAGIC 0x47543653u          /* "GT6S" */
typedef struct {
    uint32_t magic; uint16_t version, me;
    int32_t cash, followers;
    float vibe, tod, x, z;
    uint16_t paint; uint8_t model, onfoot;
    /* added with the guns: older saves end here, and load without them */
    uint8_t wown, weapon; uint16_t ammo[4];
    /* added with the story */
    uint8_t story, pad[3];
} SaveData;
#define SAVE_OLD_SIZE ((int)offsetof(SaveData, wown))
#define SAVE_GUNS_SIZE ((int)offsetof(SaveData, story))
static int g_nosave;
void save_game(void) {
    if (g_nosave || !g_api->kv_save) return;
    SaveData d;
    memset(&d, 0, sizeof d);
    d.magic = SAVE_MAGIC; d.version = 2; d.me = (uint16_t)g_me;
    d.cash = g_cash; d.followers = phone_followers(); d.vibe = g_vibe; d.tod = g_tod;
    d.x = g_onfoot ? g_fx : g_car[g_pc].x; d.z = g_onfoot ? g_fz : g_car[g_pc].z;
    d.model = (uint8_t)g_car[g_pc].model; d.paint = g_car[g_pc].paint; d.onfoot = (uint8_t)g_onfoot;
    d.wown = g_wown; d.weapon = (uint8_t)g_weapon; memcpy(d.ammo, g_ammo, sizeof d.ammo);
    d.story = (uint8_t)missions_story();
    g_api->kv_save("gt6save", &d, sizeof d);
}
static int load_game(SaveData *d) {
    if (g_nosave || !g_api->kv_load) return 0;
    memset(d, 0, sizeof *d);
    int n = g_api->kv_load("gt6save", d, sizeof *d);
    return (n == (int)sizeof *d || n == SAVE_OLD_SIZE || n == SAVE_GUNS_SIZE) && d->magic == SAVE_MAGIC && d->version == 2;
}

/* the first road tile found spiralling out from a tile */
int find_road(int tx, int tz, float *x, float *z) {
    for (int r = 0; r < 40; r++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dz) != r) continue;
                int t = tile_at(tx + dx, tz + dz);
                if (t == T_ROAD) { *x = (tx + dx + 0.5f) * TILE; *z = (tz + dz + 0.5f) * TILE; return 1; }
            }
    return 0;
}

static float g_camp = 0.15f, g_camp_s = 0.15f;
static float g_title_t;              /* the opening title card */
static void g_init(void) {
    g_api = mote;
#ifdef MOTE_HOST
    signal(SIGSEGV, segv);
#endif
    g_api->scene_set_sun(v3_norm(v3(0.45f, 0.75f, 0.5f)));
    g_api->set_background_cb(bg);
    g_api->scene_set_near(0.25f);
    if (g_api->abi_version >= 47 && g_api->ui_font) { g_fmed = g_api->ui_font(MOTE_FONT_MED); g_fbig = g_api->ui_font(MOTE_FONT_LARGE); }
    if (g_api->audio_set_stream) g_api->audio_set_stream(engine_fill);
    world_init();
    vehicles_init();
    peds_init();
    float x = 228 * TILE, z = 92 * TILE;           /* downtown Port Thumb */
    int model = CM_BAYSIDE;
    uint16_t paint = MOTE_RGB565(255, 92, 150);
#ifdef MOTE_HOST
    g_nosave = getenv("GT6_X") != 0 || getenv("GT6_NOSAVE") != 0;   /* test runs leave the save alone */
#endif
    SaveData sd; int loaded = load_game(&sd);
    if (loaded) {
        x = sd.x; z = sd.z; model = sd.model < CM_SKIPPER ? sd.model : CM_BAYSIDE; paint = sd.paint;
        g_cash = sd.cash; g_vibe = sd.vibe; g_tod = sd.tod; g_me = sd.me & 1;
        if (sd.wown) { g_wown = sd.wown | 3; g_weapon = sd.weapon & 3; memcpy(g_ammo, sd.ammo, sizeof g_ammo); }
        missions_set_story(sd.story);
    }
    find_road((int)(x / TILE), (int)(z / TILE), &x, &z);
#ifdef MOTE_HOST
    if (getenv("GT6_MODEL")) model = atoi(getenv("GT6_MODEL"));
    if (getenv("GT6_GUNS")) { g_wown = 15; g_ammo[1] = g_ammo[2] = g_ammo[3] = 200; g_weapon = atoi(getenv("GT6_GUNS")) & 3; }
    if (getenv("GT6_X")) { x = (float)atof(getenv("GT6_X")) * TILE; z = (float)atof(getenv("GT6_Z")) * TILE; }
#endif
    float yaw = vehicles_road_heading(x, z);
    /* a new game opens like the poster: golden hour on Thumb Beach's bay shore,
     * the two of you looking across the water at Port Thumb's towers, the car
     * parked up behind */
    int opening = !loaded && !g_nosave;
#ifdef MOTE_HOST
    if (getenv("GT6_OPENING")) opening = 1;
#endif
    float sx = 0, sz = 0;
    if (opening) {
        int tz = 44, sxt = -1;
        for (int dz = 0; dz < 40 && sxt < 0; dz++)
            for (int sgn = -1; sgn <= 1 && sxt < 0; sgn += 2) {
                tz = 52 + sgn * dz;
                for (int tx = 330; tx > 300 && sxt < 0; tx--) {
                    int t = tile_at(tx, tz), tw = tile_at(tx - 1, tz);
                    if (!((tw == T_SHALLOW || tw == T_DEEP) && ped_walkable(t))) continue;
                    /* an open bit of shore: no buildings beside you or behind you */
                    int clear = 1;
                    for (int cz = tz - 4; cz <= tz + 4 && clear; cz++)
                        for (int cx = tx; cx <= tx + 4; cx++) if (tile_is_plot(tile_at(cx, cz))) { clear = 0; break; }
                    if (clear) sxt = tx;
                }
            }
        if (sxt > 0) {
            sx = (sxt + 0.6f) * TILE; sz = (tz + 0.5f) * TILE;
            x = sx + 12; z = sz;
            find_road((int)(x / TILE), (int)(z / TILE), &x, &z);
            yaw = vehicles_road_heading(x, z);
            g_tod = 0.43f;
        } else opening = 0;
    }
    car_spawn(0, model, x, z, yaw, opening ? DRV_NONE : DRV_PLAYER);
    vehicles_spawn_special();
#ifdef MOTE_HOST
    /* GT6_PLANE=1: in a Skipper at the end of the runway; GT6_PLANE=2: in the tank */
    if (getenv("GT6_PLANE")) {
        int k = atoi(getenv("GT6_PLANE")) == 2 ? NCAR - 3 : NCAR - 1;
        if (k == NCAR - 1) { car_spawn(k, CM_SKIPPER, 133.0f * TILE, 20.5f * TILE, 1.5708f, DRV_PLAYER); g_car[k].keep = 1; }
        else g_car[k].driver = DRV_PLAYER;
        g_car[0].alive = 0; g_pc = k; g_onfoot = 0;
    }
#endif
#ifdef MOTE_HOST
    if (getenv("GT6_AUTODRIVE")) g_car[0].driver = DRV_AI;      /* tour the map hands-free */
#endif
    g_car[0].paint = paint;
    for (int i = 0; i < 12; i++) vehicles_spawn_traffic(x, z, 20, 90);
    for (int i = 0; i < 8; i++) vehicles_spawn_parked(x, z, 12, 80);
    g_cam = v3(x, 4, z - 8);
    if (opening) {
        g_onfoot = 1; g_fx = sx; g_fz = sz;
        g_fyaw = atan2f(266 * TILE - sx, 46 * TILE - sz);               /* looking across the bay at downtown */
        g_cam = v3(sx - sinf(g_fyaw) * 6.5f, 2.2f, sz - cosf(g_fyaw) * 6.5f);
        g_camp = 0.0f; g_camp_s = 0.0f;
        g_title_t = 6.5f;
    }
    couple_init();
#ifdef MOTE_HOST
    if (getenv("GT6_VIBE")) g_vibe = (float)atof(getenv("GT6_VIBE"));
    if (getenv("GT6_STORY")) { missions_set_story(atoi(getenv("GT6_STORY"))); }
    if (getenv("GT6_FOOT") && getenv("GT6_X")) {
        /* on foot exactly at GT6_X/GT6_Z (tiles), your partner beside you */
        g_onfoot = 1; g_fx = (float)atof(getenv("GT6_X")) * TILE; g_fz = (float)atof(getenv("GT6_Z")) * TILE; g_fyaw = 0;
        g_car[g_pc].driver = DRV_NONE;
        couple_place_partner(g_fx + 1.3f, g_fz, 0);
    }
#endif
    if (opening) couple_place_partner(sx - cosf(g_fyaw) * 1.3f, sz + sinf(g_fyaw) * 1.3f, g_fyaw);
    if (loaded) { phone_set_followers(sd.followers); say("WELCOME BACK", 3.0f, MOTE_RGB565(255, 160, 220)); }
#ifdef MOTE_HOST
    if (getenv("GT6_TOD")) g_tod_fixed = g_tod = (float)atof(getenv("GT6_TOD"));
    if (getenv("GT6_WANTED")) g_wanted = atoi(getenv("GT6_WANTED"));
    if (getenv("GT6_CASH")) g_cash = atoi(getenv("GT6_CASH"));
#endif
}

/* one camera, Up/Down to set its angle: from low behind the car (0) through the
 * usual chase view up to high over the city, looking almost straight down (1).
 * Further away as it climbs, so the high end shows the streets around you. */
float g_cam_tilt;
static void camera_update(float dt) {
    float cx = g_onfoot ? g_fx : g_car[g_pc].x, cz = g_onfoot ? g_fz : g_car[g_pc].z;
    float cyaw = g_onfoot ? g_fyaw : g_car[g_pc].yaw;
    Vec3 f = v3(sinf(cyaw), 0, cosf(cyaw));
    float sp = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
    g_camp_s += (g_camp - g_camp_s) * (1 - expf(-8 * dt));
    float p = g_camp_s;
    g_cam_tilt = p;
    float dist = 6.8f + p * p * 21.0f + sp * (0.05f + 0.1f * p);
    float el = (12.0f + 43.0f * p) * 0.017453f;
    if (g_onfoot) dist *= 0.65f;                 /* closer in on foot */
    float back = dist * cosf(el), up = dist * sinf(el);
    float a = p;
#ifdef MOTE_HOST
    { static float eb = -1, eu = -1; if (eb < 0) { const char *e = getenv("GT6_CAMBACK"); eb = e ? (float)atof(e) : 0; e = getenv("GT6_CAMUP"); eu = e ? (float)atof(e) : 0; }
      if (eb > 0) back = eb; if (eu > 0) up = eu; }
#endif
    float gy = world_height(cx, cz);
    int flying = !g_onfoot && g_car[g_pc].model == CM_SKIPPER;
    float fly_tilt = 0;
    if (!g_onfoot && (g_car[g_pc].model == CM_TANK || flying)) {
        /* the tank and the plane: further back, a fixed angle (Up/Down are theirs) */
        back = flying ? 14.0f + sp * 0.04f : 11.0f; up = flying ? 4.6f : 5.0f;
        gy = vehicles_base_y(g_pc);
        a = 0;
        if (flying && g_car[g_pc].air) {
            /* in the air: look down on the map, more the higher you are, from back
             * along that same slope so the plane stays mid-screen */
            Car *pc = &g_car[g_pc];
            float agl = pc->alt - world_height(pc->x, pc->z);
            fly_tilt = clampf(8.0f + agl * 0.14f, 8.0f, 34.0f) * 0.017453f;
            float dd = 12.0f + sp * 0.05f;
            back = dd * cosf(fly_tilt); up = dd * sinf(fly_tilt) + 1.6f;
        }
    }
    Vec3 want = v3(cx - f.x * back, gy + up, cz - f.z * back);
    float wy = world_height(want.x, want.z);
    if (want.y < wy + 1.2f) want.y = wy + 1.2f;
    /* where the camera looks: ahead of you and above the road, so you sit low in the
     * frame and the street opens up in front (GT6_LOOKY/GT6_AHEAD tune it on the host) */
    float look_up = 2.7f, ahead_k = 1.8f;
#ifdef MOTE_HOST
    { static float ly = -1, ak = -1; if (ly < 0) { const char *e = getenv("GT6_LOOKY"); ly = e ? (float)atof(e) : 0; e = getenv("GT6_AHEAD"); ak = e ? (float)atof(e) : 0; }
      if (ly > 0) look_up = ly; if (ak > 0) ahead_k = ak; }
#endif
    if (flying) {
        /* in the air: look down on the map, more the higher you are */
        ahead_k = 3.0f;
        look_up = g_car[g_pc].air ? -21.0f * tanf(fly_tilt) : 1.0f;
    }
    float ahead = (7.0f * (1 - a) + 5.0f * a) * (g_onfoot ? 0.45f : 1.0f) * ahead_k;
    Vec3 wt = v3(cx + f.x * ahead, gy + (g_onfoot ? 1.0f : look_up) * (1 - a) + 1.1f * a, cz + f.z * ahead);
    float k = 1 - expf(-6 * dt), k2 = 1 - expf(-9 * dt);
    g_cam = v3_lerp(g_cam, want, k);
    g_tgt = v3_lerp(g_tgt, wt, k2);
#ifdef MOTE_HOST
    {   /* GT6_FLY="x z dx dz h": a test camera gliding in a straight line at 12 m/s */
        static int fly = -1; static float fx, fz, fdx, fdz, fh, ft;
        if (fly < 0) { const char *e = getenv("GT6_FLY"); fly = e && sscanf(e, "%f %f %f %f %f", &fx, &fz, &fdx, &fdz, &fh) == 5; }
        if (fly) {
            ft += dt;
            float l = sqrtf(fdx * fdx + fdz * fdz);
            Vec3 d = v3(fdx / l, 0, fdz / l);
            g_cam = v3(fx * TILE + d.x * 12 * ft, fh, fz * TILE + d.z * 12 * ft);
            g_tgt = v3(g_cam.x + d.x * 10, fh - 1.5f, g_cam.z + d.z * 10);
        }
    }
#endif
}

/* a world point to the screen, with the camera this frame was drawn with */
static Mat3 g_cam_basis;
int project(Vec3 p, int *sx, int *sy) {
    Vec3 d = v3_sub(p, g_cam);
    float z = v3_dot(d, g_cam_basis.r[2]);
    if (z < 0.5f) return 0;
    float f = 64.0f / tanf(32.0f * 3.14159265f / 180.0f);
    *sx = (int)(64 + v3_dot(d, g_cam_basis.r[0]) * f / z);
    *sy = (int)(64 - v3_dot(d, g_cam_basis.r[1]) * f / z);
    return *sx > -10 && *sx < 138 && *sy > -10 && *sy < 138;
}

static float g_wasted_t;              /* WASTED on screen before you're back on your feet */
float g_hp = 100, g_armour = 0;
static float g_hurt_t, g_since_hit, g_run_over_cd;
/* Thumb Memorial: where you wake up after being wasted (a pavement downtown) */
static void hospital_spot(float *x, float *z) {
    for (int r = 0; r < 30; r++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dz) != r) continue;
                if (tile_at(244 + dx, 62 + dz) == T_WALK) { *x = (244 + dx + 0.5f) * TILE; *z = (62 + dz + 0.5f) * TILE; return; }
            }
    *x = 244 * TILE; *z = 62 * TILE;
}
static void wasted(void) {
    say("WASTED", 3.0f, MOTE_RGB565(255, 80, 80));
    g_cash -= g_cash / 10; g_wanted = 0; g_loot = 0;
    if (!g_onfoot) {
        Car *c = &g_car[g_pc];
        c->driver = DRV_NONE;
        g_onfoot = 1; g_fx = c->x + cosf(c->yaw) * 2.5f; g_fz = c->z - sinf(c->yaw) * 2.5f;
    }
    g_fspeed = 0;
    g_wasted_t = 3.0f;
    missions_on_fail("WASTED");
}
void player_hurt(float dmg) {
    if (g_wasted_t > 0 || dmg <= 0) return;
    float a = dmg < g_armour ? dmg : g_armour;
    g_armour -= a; dmg -= a;
    g_hp -= dmg;
    g_hurt_t = 0.35f; g_since_hit = 0;
    if (g_api->rumble) g_api->rumble(0.5f, 90);
    if (g_hp <= 0) { g_hp = 0; wasted(); }
}
static void g_update(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    g_time += dt;
    if (g_tod_fixed < 0) g_tod += dt / 480.0f;          /* a whole day every eight minutes */
    world_set_tod(g_tod);
    const MoteInput *in = g_api->input();
    /* B: a tap switches weapon on foot; held, it brings out the phone (the world waits) */
    static float b_t; static int b_used;
    int phone_up = phone_update(in, dt) || minigolf_update(in, dt) || couple_switching();
    if (!phone_up) phone_up = missions_update(in, dt);
    if (!phone_up) {
        if (mote_pressed(in, MOTE_BTN_B)) {
            b_t += dt;
            if (b_t > 0.35f && !b_used) { phone_open(); b_used = 1; phone_up = 1; }
        } else {
            /* a tap: on foot it switches weapon (who you play is on the phone now) */
            if (b_t > 0 && b_t <= 0.35f && !b_used && g_onfoot) weapons_next();
            b_t = 0; b_used = 0;
        }
    } else { b_used = 1; b_t = 0; }       /* B belongs to the phone while it's out: the press that
                                           * puts it away mustn't swap you or open it again */
    float thr = 0, brk = 0, steer = 0;
    if (phone_up) { g_eng_a *= 0.85f; goto render; }
    if (g_wasted_t > 0) {
        g_wasted_t -= dt;
        if (g_wasted_t <= 0) {
            /* out of Thumb Memorial, patched up */
            hospital_spot(&g_fx, &g_fz); g_fyaw = 0;
            g_cam = v3(g_fx, 4, g_fz - 6); g_tgt = v3(g_fx, 2, g_fz + 6);
            g_hp = 100; g_armour = 0;
            say("THUMB MEMORIAL", 2.5f, MOTE_RGB565(255, 230, 230));
        }
    }
    if (g_hurt_t > 0) g_hurt_t -= dt;
    g_since_hit += dt;
    if (g_since_hit > 5.0f && g_hp < 60.0f && g_wasted_t <= 0) g_hp += 4.0f * dt;    /* you get your breath back */
    float lr = (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT));
    float ud = (float)(mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN));
    g_fly_ud = 0;
    int model_now = g_onfoot ? -1 : g_car[g_pc].model;
    if (model_now == CM_SKIPPER) {
        /* flying: RB/LB open and close the throttle (LB brakes on the ground with it
         * closed), Left/Right bank (steer on the ground), Up climbs, Down dives */
        thr = mote_pressed(in, MOTE_BTN_RB) ? 1.0f : 0.0f;
        brk = mote_pressed(in, MOTE_BTN_LB) ? 1.0f : 0.0f;
        steer = lr; g_fly_ud = ud;
        Car *c = &g_car[g_pc];
        if (mote_just_pressed(in, MOTE_BTN_A) && !c->air && fabsf(c->speed) < 3.0f) {
            c->driver = DRV_NONE; c->thr = 0;
            Mat3 m = basis_yaw(c->yaw);
            g_fx = c->x - m.r[0].x * 2.0f; g_fz = c->z - m.r[0].z * 2.0f;
            g_fyaw = c->yaw; g_onfoot = 1;
        }
    } else if (model_now == CM_TANK) {
        /* the tank: RB forward, Down brakes and backs up, LB fires the gun */
        thr = mote_pressed(in, MOTE_BTN_RB) ? 1.0f : 0.0f;
        steer = lr;
        float fs = g_car[g_pc].speed;
        if (mote_pressed(in, MOTE_BTN_DOWN)) { if (fs > 0.8f) brk = 1; else thr = -0.6f; }
        if (mote_just_pressed(in, MOTE_BTN_A) && fabsf(fs) < 3.0f) {
            Car *c = &g_car[g_pc];
            c->driver = DRV_NONE;
            Mat3 m = basis_yaw(c->yaw);
            g_fx = c->x - m.r[0].x * 3.0f; g_fz = c->z - m.r[0].z * 3.0f;
            g_fyaw = c->yaw; g_onfoot = 1;
        }
    } else if (!g_onfoot) {
        thr = mote_pressed(in, MOTE_BTN_RB) ? 1.0f : 0.0f;
        brk = mote_pressed(in, MOTE_BTN_LB) ? 1.0f : 0.0f;
        steer = lr;
        g_camp = clampf(g_camp + ud * 0.45f * dt, 0, 1);
        /* LB, after GrandThumbAuto: a progressive brake, soft on a tap and harder the
         * longer it's held. Whether it brakes or reverses is decided when it's PRESSED:
         * pressed while moving, it holds the car at a stop and never reverses; pressed
         * fresh from a stop, it backs up. */
        static float bhold; static int revok;
        float fs = g_car[g_pc].speed;
        if (brk) { if (bhold == 0) revok = fs < 1.5f; bhold += dt; } else bhold = 0;
        if (brk) {
            if (revok) { thr = -0.6f; brk = 0; }
            else brk = 0.4f + clampf(bhold * 1.1f, 0, 1);
        }
        /* A: get out (slow down first) */
        int at_sea = g_car[g_pc].model == CM_JETSKI && (tile_world(g_car[g_pc].x, g_car[g_pc].z) == T_DEEP || tile_world(g_car[g_pc].x, g_car[g_pc].z) == T_SHALLOW);
        if (mote_just_pressed(in, MOTE_BTN_A) && fabsf(g_car[g_pc].speed) < 4.0f && !g_car[g_pc].sunk && !at_sea) {
            Car *c = &g_car[g_pc];
            c->driver = DRV_NONE;
            Mat3 m = basis_yaw(c->yaw);
            g_fx = c->x - m.r[0].x * 1.8f; g_fz = c->z - m.r[0].z * 1.8f;
            g_fyaw = c->yaw; g_onfoot = 1;
        }
    } else if (g_wasted_t <= 0) {
        /* on foot, GTA-style tank controls: Left/Right turn, Up/Down walk, RB runs */
        int run = mote_pressed(in, MOTE_BTN_RB);
        g_fyaw += lr * 3.0f * dt;
        float want = ud * (ud > 0 ? (run ? 6.0f : 2.2f) : 1.4f);
        g_fspeed += (want - g_fspeed) * clampf(10 * dt, 0, 1);
        float nx = g_fx + sinf(g_fyaw) * g_fspeed * dt, nz = g_fz + cosf(g_fyaw) * g_fspeed * dt;
        /* walls: buildings and the open sea stop you; you can wade in the shallows */
        for (int axis = 0; axis < 2; axis++) {
            float tx = axis ? g_fx : nx, tz = axis ? nz : g_fz;
            float lx = tx + sinf(g_fyaw) * 0.35f * (g_fspeed > 0 ? 1 : -1), lz = tz + cosf(g_fyaw) * 0.35f * (g_fspeed > 0 ? 1 : -1);
            int t = tile_world(lx, lz);
            if (tile_is_plot(t) || t == T_DEEP) continue;
            if (axis) g_fz = tz; else g_fx = tx;
        }
        if (tile_world(g_fx, g_fz) == T_SHALLOW) g_fspeed *= 1 - clampf(3 * dt, 0, 1);
        g_fanim += fabsf(g_fspeed) * dt;
        /* aiming slows you to a walk */
        if (weapons_pose() && g_fspeed > 2.2f) g_fspeed = 2.2f;
        /* A: get in the nearest car — if someone's driving, they're dragged out */
        if (mote_just_pressed(in, MOTE_BTN_A)) {
            int k = vehicles_nearest(g_fx, g_fz, 4.0f);
            if (k >= 0) {
                if (g_car[k].driver == DRV_AI) {
                    say("CARJACKED!", 1.5f, MOTE_RGB565(255, 120, 120));
                    couple_event(EV_CARJACK);
                    if (g_car[k].police) crime(2);
                    else for (int i = 0; i < NCAR; i++)
                        if (g_car[i].alive && g_car[i].police && (g_car[i].x - g_fx) * (g_car[i].x - g_fx) + (g_car[i].z - g_fz) * (g_car[i].z - g_fz) < 40 * 40) { crime(1); break; }
                }
                g_car[k].police = 0;
                g_car[k].driver = DRV_PLAYER;
                g_pc = k; g_onfoot = 0;
            }
        }
    }
    engine_update(thr, dt);
    weapons_update(in, dt, g_onfoot && g_wasted_t <= 0);
    float fx = g_onfoot ? g_fx : g_car[g_pc].x, fz = g_onfoot ? g_fz : g_car[g_pc].z;
    float spd_before = g_onfoot ? 0 : g_car[g_pc].speed;
    vehicles_update(dt, g_onfoot || g_car[g_pc].driver == DRV_AI ? -1 : g_pc, thr, brk, steer, fx, fz);
    /* anything that blew up this frame (a crash, the tank rolling over it) */
    for (int k; (k = vehicles_take_boom()) >= 0;) {
        if (k == g_pc && !g_onfoot) {
            /* you were in it. A plane coming down is the end of you; a car going
             * up throws you clear, badly hurt */
            Car *c = &g_car[k];
            if (c->model == CM_SKIPPER) { g_armour = 0; player_hurt(999); }
            else {
                c->driver = DRV_NONE;
                g_onfoot = 1; g_fx = c->x + cosf(c->yaw) * 2.8f; g_fz = c->z - sinf(c->yaw) * 2.8f; g_fspeed = 0;
                player_hurt(35);
            }
        }
        weapons_blow_up(k);
    }
    {   static float sp_t;
        if ((sp_t -= dt) <= 0) { sp_t = 5.0f; vehicles_spawn_special(); } }
    /* on foot, a car that hits you hurts */
    if (g_run_over_cd > 0) g_run_over_cd -= dt;
    if (g_onfoot && g_wasted_t <= 0 && g_run_over_cd <= 0)
        for (int i = 0; i < NCAR; i++) {
            Car *k = &g_car[i];
            if (!k->alive || k->air || fabsf(k->speed) < 6.0f) continue;
            float rx = g_fx - k->x, rz = g_fz - k->z;
            if (rx * rx + rz * rz > 9) continue;
            float sy = sinf(k->yaw), cy = cosf(k->yaw);
            float ahead = rx * sy + rz * cy, side = rx * cy - rz * sy;
            if (fabsf(side) < 1.3f && fabsf(ahead) < 2.6f) {
                player_hurt(fabsf(k->speed) * 1.2f);
                g_fx += (side > 0 ? cy : -cy) * 1.5f; g_fz += (side > 0 ? -sy : sy) * 1.5f;
                g_run_over_cd = 1.0f; sfx(&hurt_sfx, 0.6f);
                break;
            }
        }
    {   /* a tip-off, a few minutes in: where the army left its tank */
        static int tipped;
        if (!tipped && g_time > 200.0f && !couple_talking()) {
            tipped = 1;
            phone_text("UNKNOWN", "THE ARMY LEFT SOMETHING IN A SHED IN THE GATORGLADES, DOWN A DIRT TRACK OFF THE SWAMP ROAD. YOU DIDN'T HEAR IT FROM ME.");
        }
    }
    peds_update(dt, fx, fz);
    /* a hard hit (the speed gone in a moment): your partner has words */
    if (!g_onfoot && fabsf(spd_before) - fabsf(g_car[g_pc].speed) > 6.0f) { couple_event(EV_CRASH); sfx(&crash_sfx, 0.5f); }
    couple_update(dt);
    phone_tick(dt);
    /* ---- crime and the police */
    if (g_peds_knocked) { crime(g_peds_knocked); sfx(&hurt_sfx, 0.6f); couple_event(EV_HIT_PED); }
    g_heat_t += dt;
    g_chase_x = fx; g_chase_z = fz; g_chase_on = g_wanted > 0;
    g_chase_v = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
    int near_cop = -1; float near_d = 1e9f;
    for (int i = 0; i < NCAR; i++) {
        Car *k = &g_car[i];
        if (!k->alive || !k->police || k->driver != DRV_AI) continue;
        float d = sqrtf((k->x - fx) * (k->x - fx) + (k->z - fz) * (k->z - fz));
        if (d < near_d) { near_d = d; near_cop = i; }
    }
    if (g_wanted > 0) {
        /* more cruisers the more stars you have */
        static float cop_t;
        cop_t -= dt;
        int want_cops = g_wanted < 4 ? g_wanted : 4;
        static float flow_t;
        flow_t -= dt;
        if (flow_t <= 0) { flow_t = 0.5f; vehicles_flow_update(fx, fz); }
        int unit = g_wanted >= 5 ? 3 : g_wanted >= 4 ? 2 : 1;
        if (cop_t <= 0 && vehicles_police_count() < want_cops) { cop_t = 3.0f; vehicles_spawn_police(fx, fz, unit); }
        /* two stars and up: a unit that catches you stops, and its people get out shooting */
        if (g_wanted >= 2) {
            int armed = peds_count_role(R_COP) + peds_count_role(R_SWAT) + peds_count_role(R_SOLDIER);
            int cap = g_wanted * 2 + 1;
            float my_sp = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
            for (int i = 0; i < NCAR && armed < cap; i++) {
                Car *k = &g_car[i];
                if (!k->alive || !k->police || k->driver != DRV_AI || k->wreck) continue;
                float d = sqrtf((k->x - fx) * (k->x - fx) + (k->z - fz) * (k->z - fz));
                if (d > 22.0f || (my_sp > 7.0f && d > 9.0f)) continue;
                k->driver = DRV_NONE;
                int role = k->police == 3 ? R_SOLDIER : k->police == 2 ? R_SWAT : R_COP;
                for (int sd = -1; sd <= 1; sd += 2) {
                    peds_spawn_role(role, k->x + cosf(k->yaw) * 1.8f * sd, k->z - sinf(k->yaw) * 1.8f * sd);
                    armed++;
                }
            }
        }
        float foot = peds_hostile_nearest(fx, fz);
        if (foot < near_d) near_d = foot;
#ifdef MOTE_HOST
        { static int dbg = -1, fr; if (dbg < 0) dbg = getenv("GT6_CDBG") != 0;
          if (dbg && ++fr % 30 == 0) fprintf(stderr, "combat hp %.0f arm %.0f wanted %d cops %d swat %d army %d near %.0f kills %d\n", g_hp, g_armour, g_wanted,
              peds_count_role(R_COP), peds_count_role(R_SWAT), peds_count_role(R_SOLDIER), near_d, peds_kills(R_COP) + peds_kills(R_SWAT)); }
#endif
        /* lose them: out of sight and out of trouble, the stars fade one by one */
        if (g_heat_t > 20.0f && near_d > 45.0f) { g_wanted--; g_heat_t = 12.0f; }
        /* siren */
        static float siren_t; static int tone;
        siren_t -= dt;
        if (near_d < 70.0f && siren_t <= 0) { sfx(tone ? &siren_hi_sfx : &siren_lo_sfx, 0.3f * (1 - near_d / 90.0f)); tone ^= 1; siren_t = 0.44f; }
        /* busted: a cruiser alongside while you're stopped (or on foot) */
        /* (at one star; above that it's a fight) */
        float my_speed = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
        if (g_wanted <= 1 && near_cop >= 0 && near_d < 7.0f && my_speed < 2.0f) g_bust_t += dt; else g_bust_t = 0;
        if (g_bust_t > 2.0f) {
            say("BUSTED", 3.0f, MOTE_RGB565(120, 160, 255)); sfx(&bust_sfx, 0.8f);
            g_cash -= g_cash / 10;
            g_wanted = 0; g_bust_t = 0;
            /* back on the street outside the police station, in a car */
            float x = 262 * TILE, z = 80 * TILE;
            find_road(262, 80, &x, &z);
            for (int i = 0; i < NCAR; i++) if (g_car[i].police) g_car[i].alive = 0;
            if (g_onfoot) { g_onfoot = 0; }
            car_spawn(g_pc, CM_BAYSIDE, x, z, vehicles_road_heading(x, z), DRV_PLAYER);
            g_car[g_pc].paint = MOTE_RGB565(255, 92, 150);
            g_loot = 0;
            couple_event(EV_BUSTED);
            missions_on_fail("BUSTED");
        }
    } else {
        g_bust_t = 0;
        /* the chase is over: cruisers go back to patrolling */
    }
    /* ramming a cruiser, or taking a car in front of one, is a crime too */
    if (g_ram_cd > 0) g_ram_cd -= dt;
    int ram = 0;
    if (!g_onfoot && near_cop >= 0 && near_d < 5.0f && fabsf(g_car[g_pc].speed) > 9.0f) {
        Car *me = &g_car[g_pc], *k = &g_car[near_cop];
        float dx = k->x - me->x, dz = k->z - me->z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        ram = (dx * sinf(me->yaw) + dz * cosf(me->yaw)) / l > 0.6f;     /* it was in front of you */
    }
    if (ram && g_ram_cd <= 0) {
        crime(1); g_ram_cd = 2.0f; sfx(&crash_sfx, 0.6f);
    }
    /* ---- cash on the pavements */
    for (int i = 0; i < NCASH; i++) {
        if (!g_pick[i].alive) {
            uint32_t h = hash2((int)(g_time * 977) + i * 131, i * 71 + (int)fx);
            float a = (h & 1023) / 1023.0f * 6.2832f, r = 30 + ((h >> 10) & 1023) / 1023.0f * 90;
            float x = fx + sinf(a) * r, z = fz + cosf(a) * r;
            int t = tile_world(x, z);
            if (t == T_WALK || t == T_PLAZA || t == T_PARK || t == T_SAND) {
                g_pick[i].alive = 1; g_pick[i].x = x; g_pick[i].z = z;
                g_pick[i].amount = 50 * (1 + (int)((h >> 20) % 10));
            }
            continue;
        }
        float dx = g_pick[i].x - fx, dz = g_pick[i].z - fz, d2 = dx * dx + dz * dz;
        if (d2 > 160.0f * 160.0f) { g_pick[i].alive = 0; continue; }
        if (d2 < (g_onfoot ? 1.6f * 1.6f : 3.0f * 3.0f)) {
            g_cash += g_pick[i].amount; g_pick[i].alive = 0; couple_event(EV_CASH);
            static char cb[16]; snprintf(cb, sizeof cb, "+$%d", g_pick[i].amount);
            say(cb, 1.2f, MOTE_RGB565(120, 250, 140)); sfx(&cash_sfx, 0.6f);
        }
    }
    /* keep the streets busy: about sixteen cars on the move and eight parked */
    static float spawn_t;
    spawn_t -= dt;
    if (spawn_t <= 0) {
        spawn_t = 0.2f;
        if (vehicles_count(DRV_AI) < 16) vehicles_spawn_traffic(fx, fz, 75, 120);
        else if (vehicles_count(DRV_NONE) < 8) vehicles_spawn_parked(fx, fz, 60, 110);
    }
    /* drove into the sea: it sinks, then you're towed back to the nearest road */
    static float sunk_t;
    if (!g_onfoot && g_car[g_pc].sunk) {
        if (sunk_t == 0) { say("SPLASH!", 2.5f, MOTE_RGB565(120, 220, 255)); couple_event(EV_SINK); }
        sunk_t += dt;
        if (sunk_t > 2.2f) {
            Car *c = &g_car[g_pc];
            float x = c->x, z = c->z;
            find_road((int)(x / TILE), (int)(z / TILE), &x, &z);
            int model = c->model; uint16_t paint = c->paint;
            car_spawn(g_pc, model, x, z, vehicles_road_heading(x, z), DRV_PLAYER);
            g_car[g_pc].paint = paint;
            sunk_t = 0;
        }
    }
    if (g_msg_t > 0) g_msg_t -= dt;
    if (g_title_t > 0) g_title_t -= dt;

    camera_update(dt);
render:;
    if (couple_switching()) couple_switch_cam(dt, &g_cam, &g_tgt);
    missions_scene_cam(&g_cam, &g_tgt);
    float rfx = g_onfoot ? g_fx : g_car[g_pc].x, rfz = g_onfoot ? g_fz : g_car[g_pc].z;
    const char *pl = world_place_name(rfx, rfz);
    if (pl != g_place) { g_place = pl; g_place_t = 3.0f; }
    if (g_place_t > 0) g_place_t -= dt;

    Mat3 basis = mote_camera_look(g_cam, g_tgt);
    g_cam_basis = basis;
    Vec3 f = v3_norm(v3_sub(g_tgt, g_cam));
    world_sky_set(atan2f(f.x, f.z), asinf(clampf(f.y, -1, 1)));
    g_api->scene_camera(&basis, g_cam, 64.0f);
    /* key light rides with the camera: above, behind and to the right, so the
     * faces you look at are lit and their shading still shows the form */
    Vec3 rgt = v3(f.z, 0, -f.x);
    Vec3 light = v3_norm(v3_add(v3_add(v3_scale(v3(f.x, 0, f.z), -0.55f), v3_scale(rgt, 0.45f)), v3(0, 0.8f, 0)));
    g_api->scene_set_sun(light);
    world_set_light(light);
    Vec3 ff = v3_norm(v3(f.x, 0, f.z));
    peds_draw(g_cam, ff);
    if (g_onfoot) {
        if (g_wasted_t > 0) peds_draw_one(couple_look(), g_fx, g_fz, g_fyaw, 0, POSE_SUNBATHE, g_cam);
        else peds_draw_one(couple_look(), g_fx, g_fz, g_fyaw, g_fanim,
                      weapons_pose() ? POSE_AIM : fabsf(g_fspeed) > 3.5f ? POSE_RUN : POSE_WALK, g_cam);
        world_shadow(v3(g_fx, world_height(g_fx, g_fz), g_fz), v3(0.45f, 0, 0), v3(0, 0, 0.45f));
    }
    for (int i = 0; i < NCASH; i++) {
        if (!g_pick[i].alive) continue;
        float bob = 0.55f + 0.15f * sinf(g_time * 4 + i);
        g_api->scene_add_billboard(v3(g_pick[i].x, world_height(g_pick[i].x, g_pick[i].z) + bob, g_pick[i].z), &pickups_img, world_night() > 0.55f ? 16 : 0, 0, 16, 16, 0.8f, MOTE_BLEND_NONE);
        world_glow(v3(g_pick[i].x, world_height(g_pick[i].x, g_pick[i].z) + 0.2f, g_pick[i].z), 7, 1.4f);
    }
    couple_draw(g_cam, ff);
    weapons_draw(g_cam);
    missions_draw(g_cam);
    world_draw(g_cam, ff);
    vehicles_draw(g_cam, ff);
#ifdef MOTE_HOST
    static int dbg = -1; if (dbg < 0) dbg = getenv("GT6_DBG") != 0;
    static int fr; fr++;
    if (dbg && fr % 15 == 0) { fprintf(stderr, "wanted %d cops %d bust %.1f cash %d ", g_wanted, vehicles_police_count(), g_bust_t, g_cash);
        for (int i = 0; i < NCAR; i++) if (g_car[i].alive && g_car[i].police) fprintf(stderr, "[cop%d d %.0f spd %.1f tile %d %d] ", i, sqrtf((g_car[i].x - g_car[g_pc].x) * (g_car[i].x - g_car[g_pc].x) + (g_car[i].z - g_car[g_pc].z) * (g_car[i].z - g_car[g_pc].z)), g_car[i].speed, (int)(g_car[i].x / TILE), (int)(g_car[i].z / TILE)); }
    if (dbg && fr % 15 == 0) fprintf(stderr, "foot %d (%.1f %.1f) ", g_onfoot, g_fx / TILE, g_fz / TILE);
    if (dbg && fr % 15 == 0) fprintf(stderr, "tris %d ", g_api->scene_tri_count());
    if (dbg && fr % 15 == 0) fprintf(stderr, "f%d car (%.1f %.1f) tile (%d %d) yaw %.2f spd %.1f place %s\n", fr,
        g_car[0].x, g_car[0].z, (int)(g_car[0].x / TILE), (int)(g_car[0].z / TILE), g_car[0].yaw, g_car[0].speed, g_place);
#endif
}

/* the colour grade: shadows pulled toward violet, highlights toward warm, so the
 * flat-shaded scene reads like the painted key art (and neon-soaked at night) */
static void grade(uint16_t *fb) {
    /* the poster palette: every pixel's brightness is mapped onto a sunset ramp
     * (deep indigo shadows, dusky purple, pink mids, peach and cream highlights)
     * and mixed over its own colour, so the whole frame reads like the key art.
     * Strongest at golden hour, a little lighter by day, violet-neon at night. */
    float night = world_night();
    float tod = g_tod - floorf(g_tod);
    float gold = tod > 0.3f && tod < 0.6f ? 1.0f - fabsf(tod - 0.46f) / 0.16f : 0.0f;
    if (gold < 0) gold = 0;
    float k = 0.34f + 0.26f * gold + 0.1f * night;           /* how much of the ramp */
    static const uint8_t DAY[5][3] = { { 26, 14, 60 }, { 92, 46, 128 }, { 214, 110, 158 }, { 255, 172, 140 }, { 255, 236, 210 } };
    static const uint8_t NIGHT[5][3] = { { 14, 8, 40 }, { 60, 30, 110 }, { 170, 60, 170 }, { 255, 120, 200 }, { 255, 220, 250 } };
    static int16_t lr[256], lg[256], lb[256];
    for (int l = 0; l < 256; l++) {
        /* a contrast curve first: deep silhouettes, glowing lights */
        float u = l / 255.0f; u = u * u * (3 - 2 * u); u = u * u * (3 - 2 * u);
        float t = u * 4.0f; int i = (int)t; if (i > 3) i = 3; float f = t - i;
        float rr = DAY[i][0] + (DAY[i + 1][0] - DAY[i][0]) * f, gg = DAY[i][1] + (DAY[i + 1][1] - DAY[i][1]) * f, bb = DAY[i][2] + (DAY[i + 1][2] - DAY[i][2]) * f;
        float rn = NIGHT[i][0] + (NIGHT[i + 1][0] - NIGHT[i][0]) * f, gn = NIGHT[i][1] + (NIGHT[i + 1][1] - NIGHT[i][1]) * f, bn = NIGHT[i][2] + (NIGHT[i + 1][2] - NIGHT[i][2]) * f;
        lr[l] = (int16_t)(rr + (rn - rr) * night); lg[l] = (int16_t)(gg + (gn - gg) * night); lb[l] = (int16_t)(bb + (bn - bb) * night);
    }
    int K = (int)(k * 256);
    for (int i = 0; i < 128 * 128; i++) {
        uint16_t c = fb[i];
        int r = (c >> 8) & 0xF8, g = (c >> 3) & 0xFC, b = (c << 3) & 0xF8;
        int l = (r * 77 + g * 150 + b * 29) >> 8;
        /* keep the colour: a little extra saturation first */
        r += (r - l) >> 1; g += (g - l) >> 1; b += (b - l) >> 1;
        r += ((lr[l] - r) * K) >> 8; g += ((lg[l] - g) * K) >> 8; b += ((lb[l] - b) * K) >> 8;
        if (r < 0) r = 0; if (r > 255) r = 255; if (g < 0) g = 0; if (g > 255) g = 255; if (b < 0) b = 0; if (b > 255) b = 255;
        fb[i] = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
    }
}

int g_test;
static const char *const TEST_NAME[7] = { "", "TEST 1: NO SHADOWS", "TEST 2: NO ROAD PAINT", "TEST 3: NO SPRITES",
    "TEST 4: NO BLDG LIGHT", "TEST 5: NO GRADE", "TEST 6: NO TRAFFIC" };
static void g_overlay(uint16_t *fb) {
    if (g_test != 5) grade(fb);
    const uint16_t white = MOTE_RGB565(250, 250, 250);
    Car *c = &g_car[g_pc];
    char b[24];
    if (!g_onfoot && c->model == CM_SKIPPER) {
        /* the plane: airspeed, height and the throttle */
        snprintf(b, sizeof b, "%d", (int)(fabsf(c->speed) * 1.944f + 0.5f));
        mote_ftextc(g_api, fb, g_fbig, 112, 104, white, b);
        g_api->text(fb, "KTS", 104, 120, MOTE_RGB565(220, 220, 220));
        int alt = c->air ? (int)((c->alt - world_height(c->x, c->z)) * 3.28f) : 0;
        snprintf(b, sizeof b, "ALT %d", alt);
        g_api->text(fb, b, 74, 92, MOTE_RGB565(200, 230, 255));
        int tw = (int)(c->thr * 30);
        for (int y = 110; y < 114; y++) for (int x = 66; x < 96; x++)
            fb[y * 128 + x] = x - 66 < tw ? MOTE_RGB565(255, 170, 60) : MOTE_RGB565(60, 50, 80);
        if (!c->air && c->thr < 0.05f && fabsf(c->speed) < 1) g_api->text(fb, "RB THROTTLE", 2, 84, MOTE_RGB565(255, 230, 120));
        else if (!c->air && fabsf(c->speed) >= 24.0f) g_api->text(fb, "UP TO LIFT OFF", 2, 84, MOTE_RGB565(120, 255, 160));
        else if (!c->air && fabsf(c->speed) > 2) g_api->text(fb, "LIFT OFF AT 47 KTS", 2, 84, MOTE_RGB565(255, 230, 120));
    } else if (!g_onfoot) {
        snprintf(b, sizeof b, "%d", (int)(fabsf(c->speed) * 2.237f + 0.5f));
        mote_ftextc(g_api, fb, g_fbig, 112, 104, white, b);
        g_api->text(fb, "MPH", 104, 120, MOTE_RGB565(220, 220, 220));
    } else {
        if (vehicles_nearest(g_fx, g_fz, 4.0f) >= 0) g_api->text(fb, "A GET IN", 78, 88, MOTE_RGB565(255, 230, 120));
        if (!minigolf_active() && g_title_t <= 0 && !missions_paused()) weapons_hud(fb);
    }
    if (minigolf_active()) { minigolf_overlay(fb); return; }
    if (g_title_t > 0) {
        /* the title over the opening view: fades in, holds, fades out */
        float t = 6.5f - g_title_t;
        if (t > 0.8f && g_title_t > 0.6f) {
            int blink = g_title_t < 1.2f && ((int)(g_title_t * 10) & 1);
            if (!blink) {
                /* the logo: the neon's glow added first, then the letters */
                if (g_api->blit_ex) {
                    g_api->blit_ex(fb, &logo_glow_img, 35, 44, 0, 0, 0, 0, 0, 1.0f, MOTE_BLEND_ADD, 0, 128);
                    g_api->blit_ex(fb, &logo_img, 35, 44, 0, 0, 0, 0, 0, 1.0f, MOTE_BLEND_NONE, 0, 128);
                } else g_api->blit(fb, &logo_img, 2, 5, 0, 0, 0, 0, 0, 0, 128);
                if (t > 2.0f) mote_ftextc(g_api, fb, g_fmed, 64, 108, MOTE_RGB565(255, 236, 200), "THE THUMB KEYS");
            }
        }
        return;
    }
    couple_overlay(fb);
    if (g_msg_t > 0 && g_msg) mote_ftextc(g_api, fb, g_fbig, 64, 52, g_msg_col, g_msg);
    snprintf(b, sizeof b, "$%d", g_cash);
    g_api->text(fb, b, 126 - 6 * (int)strlen(b), 2, MOTE_RGB565(120, 250, 140));
    for (int i = 0; i < 5; i++) {
        int x = 97 + i * 6, y = 11;
        uint16_t sc = i < g_wanted ? ((((int)(g_time * 4)) & 1) && g_wanted >= 3 ? MOTE_RGB565(255, 80, 80) : MOTE_RGB565(250, 220, 60)) : MOTE_RGB565(70, 70, 90);
        /* a little star */
        for (int k = 0; k < 5; k++) { fb[(y + 2) * 128 + x + k] = sc; }
        fb[(y + 0) * 128 + x + 2] = sc; fb[(y + 1) * 128 + x + 1] = sc; fb[(y + 1) * 128 + x + 2] = sc; fb[(y + 1) * 128 + x + 3] = sc;
        fb[(y + 3) * 128 + x + 1] = sc; fb[(y + 3) * 128 + x + 3] = sc; fb[(y + 4) * 128 + x + 0] = sc; fb[(y + 4) * 128 + x + 4] = sc;
    }
    {   /* health (green to red) and armour (blue) under the stars */
        int hw = (int)(g_hp * 0.29f + 0.5f);
        uint16_t hc = g_hp > 50 ? MOTE_RGB565(110, 230, 120) : g_hp > 25 ? MOTE_RGB565(250, 200, 60) : MOTE_RGB565(250, 70, 70);
        for (int y = 18; y < 20; y++) for (int x = 97; x < 126; x++) fb[y * 128 + x] = x - 97 < hw ? hc : MOTE_RGB565(50, 36, 60);
        if (g_armour > 0) {
            int aw = (int)(g_armour * 0.29f + 0.5f);
            for (int x = 97; x < 97 + aw; x++) fb[21 * 128 + x] = MOTE_RGB565(90, 150, 255);
        }
    }
    if (g_hurt_t > 0) {
        /* hit: the screen's edges flash red */
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++) {
                if (!(x < 4 || x > 123 || y < 4 || y > 123)) { x = 123; continue; }
                uint16_t c = fb[y * 128 + x];
                fb[y * 128 + x] = (uint16_t)(0xC000 | (c & 0x3800) | ((c >> 1) & 0x03EF));
            }
    }
    if (g_place_t > 0) {
        mote_ftextc(g_api, fb, g_fmed, 64, 44, MOTE_RGB565(255, 230, 120), g_place);   /* below the HUD rows and the objective */
    }
    snprintf(b, sizeof b, "MM %d", world_mile_marker(g_onfoot ? g_fx : c->x));
    if (!couple_talking()) g_api->text(fb, b, 3, 120, white);
    phone_overlay(fb);
    missions_overlay(fb);
    if (g_showfps && g_api->perf) { uint32_t p[6]; g_api->perf(p); snprintf(b, sizeof b, "%u", (unsigned)p[0]); g_api->text(fb, b, 2, 2, MOTE_RGB565(120, 255, 120)); }
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = {
        .max_tris = 5000, .depth = 1,
        .max_shadows = 0, .max_lines = 160, .max_spheres = 0, .max_billboards = 240, .max_points = 130,
        .max_bodies = NCAR + 80, .max_contacts = 140, .max_tex_tris = 64,
    },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
