/* MotoKart 2, a kart racer for the Thumby Color, made with Mote.
 *   track.inc    the circuit from its short list of points      circuits.h  those points (tools/circuits.py)
 *   ground.inc   the land and the road, painted dot by dot      sky.inc     the sky and far country
 *   scene.inc    what stands on the ground, and the karts       items.inc   the six items
 *   hud.inc      words and pictures over the race               sound.inc   the mixer
 *   heard.inc    what a race sounds like                       clips.h     the recordings (assets/make_clips.py)
 * Models are written by tools/gen_models.py, pictures by tools/gen_art.py and design/items/draw.py. */
#include "mote_api.h"
#include "mote_build.h"
#include "mote_anim3d.h" /* rigged-model runtime (parts spin/steer)       */
#include <math.h>
#include <string.h>
#include <stdlib.h>
#ifdef MOTE_HOST
#include <stdio.h>       /* MOTE_MK_DBG: print map index + track checksum */
#endif

#include "dr_rosie.rig.h"
#include "dr_rosie_l.rig.h"
#include "dr_rosie_f.rig.h"
#include "dr_brine.rig.h"
#include "dr_brine_l.rig.h"
#include "dr_brine_f.rig.h"
#include "dr_moss.rig.h"
#include "dr_moss_l.rig.h"
#include "dr_moss_f.rig.h"
#include "dr_tick.rig.h"
#include "dr_tick_l.rig.h"
#include "dr_tick_f.rig.h"
#include "dr_inka.rig.h"
#include "dr_inka_l.rig.h"
#include "dr_inka_f.rig.h"
#include "dr_sprout.rig.h"
#include "dr_sprout_l.rig.h"
#include "dr_sprout_f.rig.h"
#include "dr_pip.rig.h"
#include "dr_pip_l.rig.h"
#include "dr_pip_f.rig.h"
#include "dr_dent.rig.h"
#include "dr_dent_l.rig.h"
#include "dr_dent_f.rig.h"
#include "dr_zeb.rig.h"
#include "dr_zeb_l.rig.h"
#include "dr_zeb_f.rig.h"
#include "dr_bruno.rig.h"
#include "dr_bruno_l.rig.h"
#include "dr_bruno_f.rig.h"
#include "dr_mort.rig.h"
#include "dr_mort_l.rig.h"
#include "dr_mort_f.rig.h"
#include "dr_digby.rig.h"
#include "dr_digby_l.rig.h"
#include "dr_digby_f.rig.h"
#include "can.h"
#include "jar.h"
#include "glider.h"
#include "brolly.h"
#include "magpie.h"
#include "wing.h"
#include "parcel.h"
#include "balloon.h"
#include "loco.h"
#include "locow.h"
#include "bowl.h"
#include "cherry.h"
#include "fwork.h"
#include "airhorn.h"
#include "icering.h"
#include "gantry.h"
#include "stand.h"
#include "crowd1.h"
#include "crowd2.h"
#include "mill.h"
#include "sails.h"
#include "arch.h"
#include "lodge.h"
#include "gate_pier.h"
#include "gate_forest.h"
#include "gate_dust.h"
#include "gate_snow.h"
#include "oak.h"
#include "oak_f.h"
#include "cottage.h"
#include "cottage_f.h"
#include "church.h"
#include "church_f.h"
#include "chapel.h"
#include "cover.h"
#include "cover_f.h"
#include "hotair.h"
#include "hotair_f.h"
#include "trunk.h"
#include "balance.h"
#include "needle.h"
#include "pueblo.h"
#include "steer.h"
#include "snowman.h"
#include "pylon.h"
#include "gondola.h"
#include "groomer.h"
#include "boardback.h"
#include "gate_ember.h"
#include "crane.h"
#include "load.h"
#include "wheel.h"
#include "wheelbase.h"
#include "cabin.h"
#include "beacon.h"
#include "boat.h"
#include "boat_f.h"
#include "boulder.h"
#include "tower.h"
#include "tower_f.h"
#include "wallgate.h"
#include "hut.h"
#include "hut_f.h"
#include "rib.h"
#include "skull.h"
#include "spring.h"
#include "idol.h"
#include "gate_lib.h"
#include "gate_lantern.h"
#include "lanterns.h"
#include "lanterns_f.h"
#include "lantpost.h"
#include "fountain.h"
#include "belltower.h"
#include "belltower_f.h"
#include "stall.h"
#include "gate_storm.h"
#include "castgate.h"
#include "castlit.h"
#include "keeptower.h"
#include "ruinwall.h"
#include "stonering.h"
#include "bolt.h"
#include "strikemark.h"
#include "windsock.h"
#include "podium.h"
#include "goldcup.h"
#include "weight.h"
#include "gate_moon.h"
#include "dome.h"
#include "domewall.h"
#include "rocket.h"
#include "launchpad.h"
#include "lander.h"
#include "rover.h"
#include "moonyard.h"
#include "crater.h"
#include "moonbase.h"
#include "cogfloor.h"
#include "bigcog.h"
#include "bigcog_f.h"
#include "pendulum.h"
#include "clockface.h"
#include "clockhand.h"
#include "clockweight.h"
#include "mainspring.h"
#include "cuckoohouse.h"
#include "cuckoo.h"
#include "gate_gear.h"
#include "dragon.h"
#include "dragonb.h"
#include "gate_marsh.h"
#include "frog.h"
#include "mosstree.h"
#include "marshlamp.h"
#include "stilthut_m.h"
#include "mosstree_m.h"
#include "marshlamp_m.h"
#include "mosstree_f.h"
#include "gate_harvest.h"
#include "barn.h"
#include "barnin.h"
#include "barntrim.h"
#include "silo.h"
#include "pumpkin.h"
#include "windpump.h"
#include "pumpwheel.h"
#include "tractor.h"
#include "bale.h"
#include "scarecrow.h"
#include "farmhouse.h"
#include "marquee.h"
#include "fairstall.h"
#include "pad.h"
#include "bloom.h"
#include "stilthut.h"
#include "stilthut_f.h"
#include "punt.h"
#include "gate_quarry.h"
#include "truck.h"
#include "digger.h"
#include "bigwheel.h"
#include "beltleg.h"
#include "hopper.h"
#include "heap.h"
#include "shed.h"
#include "gate_reef.h"
#include "crab.h"
#include "wreck.h"
#include "whalerib.h"
#include "whaleskull.h"
#include "whale.h"
#include "temple.h"
#include "clam.h"
#include "diver.h"
#include "gate_roof.h"
#include "clock.h"
#include "blimp.h"
#include "board.h"
#include "tank.h"
#include "tram.h"
#include "xing.h"
#include "cow.h"
#include "fence.h"
#include "gate_dam.h"
#include "hall.h"
#include "runner.h"
#include "intake.h"
#include "logm.h"
#include "cat.h"
#include "paw.h"
#include "lamp.h"
#include "globe.h"
#include "globestand.h"
#include "inkpot.h"
#include "books.h"
#include "pics.h"        /* all flat pictures, a cell each: tools/pack_art.py */

MOTE_GAME_MODULE();
MOTE_GAME_META("MotoKart 2", "austinio7116");
MOTE_GAME_VERSION("2.10.0");
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

/* ===================================================================== */
/*  Tunables                                                             */
/* ===================================================================== */
#define NKART     6          /* 1 player + 5 AI                          */
#define LAPS      3
#define VIEW_DIST 95.0f      /* billboard cull distance                 */

#define KMAX_ROAD  15.5f     /* top speed on tarmac (m/s)               */
#define KMAX_GRASS  7.0f
#define KACCEL     11.0f
#define KBRAKE     18.0f
#define KDRAG       0.9f
#define KSTEER      2.4f      /* rad/s steering authority                */
#define BOOST_SPD  23.0f
#define RIDE_H      0.10f
#define GRAV       (g_map->props == PR_MOON || g_map->props == PR_BOWL ? 7.0f : 15.0f)      /* how fast a kart falls                    */
#define DRIFT1      0.7f      /* a slide held this long pays a small, a good or a great boost */
#define DRIFT2      1.5f
#define DRIFT3      2.6f
#define TRICK_T     0.5f      /* a trick in the air takes this long       */
#define FALL_T      0.9f      /* from going under to being put back       */

static const float TPI = 6.28318530718f;

/* AA UI fonts (ABI v47). NULL on older firmware -> helpers fall back to bitmap. */
static const MoteFont *g_fmed = 0;   /* ~11px 1.5x  -- labels / HUD / body */
static const MoteFont *g_fbig = 0;   /* ~15px 2x    -- headers / callouts  */

/* difficulty: 0 = EASY (the original feel), 1 = MEDIUM, 2 = HARD */
static int g_difficulty = 0;
static const char *DIFF_NAME[4]  = { "EASY", "MEDIUM", "HARD", "MIRROR" };      /* mirror: as hard, and every circuit the other way round */
/* rivals: top speed against the player's 15.5 m/s, and how much they slow for a bend. The small catch-up is the same at every level and never over 3%. */
static const float DIFF_AISPD[4] = { 0.93f, 1.03f, 1.12f, 1.12f };
static const float DIFF_CORNER[4]= { 0.55f, 0.44f, 0.34f, 0.34f };

/* ===================================================================== */
/*  Karts                                                                */
/* ===================================================================== */
typedef struct {
    Vec3  pos;
    float yaw;          /* heading, 0 = +Z */
    float speed;        /* along heading (m/s) */
    float vlat;         /* lateral slide velocity */
    float pitch, lean;  /* visual */
    int   seg;
    float prog;         /* 0..1 within lap */
    int   lap;
    int   place;
    int   driver;       /* 0..7 -> driver sprite + colour id */
    int   is_player;
    int   half;         /* passed the half-way checkpoint this lap */
    float laptime;      /* time on current lap */
    int   drifting, drift_dir;
    float drift_charge, boost;
    float spin;         /* spin-out timer */
    float ihit;         /* post-hit immunity (can't be spun again) */
    float umb;          /* the umbrella is up */
    float sticky;       /* in the jam, or just out of it */
    float foam;         /* the can on its back is spraying */
    float shake;        /* ... or being shaken: how long */
    float train, chilli, ice, horn;     /* a steam engine; in flames; frozen; blowing the horn: for how much longer */
    int   item, left;   /* held item (ITEM_*), and how many of it */
    float item_cooldown;
    float ai_offset, ai_off_t, ai_react;
    float wheel_spin;   /* accumulated wheel roll angle (rad)  */
    float vis_steer;    /* smoothed visual steer angle (rad)   */
    float vy; int air; float airt;      /* height: how fast it rises, whether it is off the ground, and for how long */
    float fall;         /* gone over the edge: time until it is put back */
    int   safe;         /* the last piece of road it stood on */
    float trick; int tdir, tricked;     /* a spin in the air */
    float slip;         /* time spent close behind another kart */
    int   cut;          /* a rival's choice at the next fork */
    int   remote;       /* 2P link: this kart is driven by the peer's packets */
} Kart;

/* rig part indices (match kart_parts[] order in kart.rig.h) */
enum { P_HULL = 0, P_ACCENT, P_TRIM, P_SUIT, P_HELMET, P_WHEEL_FL, P_WHEEL_FR, P_WHEEL_RL, P_WHEEL_RR };

static Kart kart[NKART];
/* the six drivers (working names). top, pull: speed and how fast it is reached; turn: how sharply it steers; kg: who gives way in a bump. For a rival also: nerve in
 * bends, how often it takes a shortcut, and how soon it uses an item. */
typedef struct { const char *name; float top, pull, turn, kg, nerve, cut, calm; uint16_t col; const MoteRig *rig, *lite, *far; const char *line; } Driver;
#define NDRV 12
#define MAXTRIS 3000                                               /* room for the triangles of the models in one picture */
static const Driver DRV[NDRV] = {
    /* name, top, pull, turn, kg, nerve, cut, calm, colour, models, then the line on the choosing page */
    { "ROSIE",  1.000f, 1.00f, 1.00f, 1.00f, 1.00f, .50f, 0.7f, MOTE_RGB565(232, 48, 48),   &dr_rosie_rig,  &dr_rosie_l_rig, &dr_rosie_f_rig, "GOOD AT EVERYTHING" },
    { "BRINE",  1.020f, 0.90f, 0.95f, 1.35f, 0.90f, .25f, 0.5f, MOTE_RGB565(252, 208, 60),  &dr_brine_rig,  &dr_brine_l_rig, &dr_brine_f_rig, "HARD TO PUSH ASIDE" },
    { "MOSS",   1.030f, 0.82f, 0.92f, 1.60f, 0.85f, .15f, 0.4f, MOTE_RGB565(120, 190, 80),  &dr_moss_rig,   &dr_moss_l_rig, &dr_moss_f_rig, "HIGHEST TOP SPEED" },
    { "TICK",   1.010f, 0.96f, 1.02f, 0.95f, 1.04f, .40f, 0.9f, MOTE_RGB565(250, 140, 70),  &dr_tick_rig,   &dr_tick_l_rig, &dr_tick_f_rig, "FAST, GOOD CORNERING" },
    { "INKA",   0.985f, 1.08f, 1.08f, 0.90f, 1.10f, .75f, 1.1f, MOTE_RGB565(182, 104, 240), &dr_inka_rig,   &dr_inka_l_rig, &dr_inka_f_rig, "GREAT CORNERING" },
    { "SPROUT", 0.970f, 1.22f, 1.12f, 0.70f, 1.12f, .90f, 1.4f, MOTE_RGB565(244, 110, 170), &dr_sprout_rig, &dr_sprout_l_rig, &dr_sprout_f_rig, "BEST ACCELERATION" },
    { "PIP",    0.985f, 1.14f, 1.08f, 0.75f, 1.05f, .60f, 1.2f, MOTE_RGB565(120, 214, 255), &dr_pip_rig,    &dr_pip_l_rig,   &dr_pip_f_rig,   "LIGHT AND NIMBLE" },
    { "DENT",   1.010f, 0.96f, 1.00f, 1.30f, 0.95f, .30f, 0.5f, MOTE_RGB565(104, 144, 240), &dr_dent_rig,   &dr_dent_l_rig,  &dr_dent_f_rig,  "STEADY AND HEAVY" },
    { "ZEB",    1.025f, 0.88f, 1.08f, 0.60f, 1.08f, .70f, 1.0f, MOTE_RGB565(80, 226, 190),  &dr_zeb_rig,    &dr_zeb_l_rig,   &dr_zeb_f_rig,   "FAST BUT VERY LIGHT" },
    { "BRUNO",  1.015f, 0.92f, 0.94f, 1.50f, 0.92f, .20f, 0.6f, MOTE_RGB565(196, 126, 72),  &dr_bruno_rig,  &dr_bruno_l_rig, &dr_bruno_f_rig, "HEAVY AND FAST" },
    { "MORT",   1.025f, 0.94f, 0.98f, 0.85f, 1.02f, .55f, 0.8f, MOTE_RGB565(214, 210, 232), &dr_mort_rig,   &dr_mort_l_rig,  &dr_mort_f_rig,  "FAST ON STRAIGHTS" },
    { "DIGBY",  0.980f, 1.18f, 0.97f, 1.20f, 0.95f, .45f, 0.6f, MOTE_RGB565(255, 240, 160), &dr_digby_rig,  &dr_digby_l_rig, &dr_digby_f_rig, "HEAVY, QUICK START" },
};
static int g_pick; static float g_pickt;  /* the page where the driver is chosen */
static int g_driver;                    /* who the player drives */
#define DR(k) (&DRV[(k)->driver])

/* ===================================================================== */
/*  Items                                                                */
/* ===================================================================== */
enum { ITEM_NONE, ITEM_FIZZ, ITEM_JAM, ITEM_PLANE, ITEM_BROLLY, ITEM_MAGPIE, ITEM_RAIN, ITEM_TRAIN, ITEM_CHILLI, ITEM_FIZZ3, ITEM_ROCKET, ITEM_FREEZE, ITEM_BOWL, ITEM_PLANE3, ITEM_CHERRY, ITEM_HORN, ITEM_TYPES };      /* what each does: items.inc */

#define NBOX_PTS 5            /* item-box rows around the lap          */
#define NBOX (NBOX_PTS * 4)   /* 4 boxes across the road at each point  */
typedef struct { int seg; float lat; int active; float respawn; } ItemBox;
static ItemBox box[NBOX];

/* ===================================================================== */
/*  Scenery                                                              */
/* ===================================================================== */
#define NTREE 150
typedef struct { Vec3 pos; float h; uint8_t f; int16_t seg; } Tree;
static Tree tree[NTREE];
static int  n_tree;

#define NSIGN 40
typedef struct { Vec3 pos; int dir; } Sign;
static Sign sgn[NSIGN];
static int  n_sign;

/* ===================================================================== */
/*  Audio: a streamed engine drone pitched to player speed               */
/* ===================================================================== */
static uint32_t g_eng_rng = 0x1234567u;      /* what frand() draws from */
#define SMALL __attribute__((optimize("Os")))      /* not run often enough to matter: made small instead of fast */
#include "sound.inc"

/* ===================================================================== */
/*  Helpers                                                              */
/* ===================================================================== */
static uint16_t shade(uint16_t base, float k) {
    int r = (base >> 11) & 0x1F, g = (base >> 5) & 0x3F, b = base & 0x1F;
    r = (int)(r * k); g = (int)(g * k); b = (int)(b * k);
    if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
    if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static uint16_t lerp565(uint16_t a, uint16_t b, float t) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int r = ar + (int)((br - ar) * t), g = ag + (int)((bg - ag) * t), c = ab + (int)((bb - ab) * t);
    return (uint16_t)((r << 11) | (g << 5) | c);
}

static Vec3 g_sun;
static float shade_k(Vec3 n) {
    float d = v3_dot(n, g_sun);
    if (d < 0) d = -d * 0.25f;        /* mild backlight, not black */
    return 0.55f + 0.6f * d;
}

static float frand(void) {
    g_eng_rng = g_eng_rng * 1664525u + 1013904223u;
    return ((g_eng_rng >> 8) & 0xFFFF) / 65536.0f;
}
#define BELT 3.2f                                                  /* how fast the belt of the quarry runs, metres a second */
#include "track.inc"
static float angwrap(float a) {
    while (a >  3.14159265f) a -= TPI;
    while (a < -3.14159265f) a += TPI;
    return a;
}

/* ===================================================================== */
/*  Game state                                                           */
/* ===================================================================== */
enum { ST_TITLE, ST_COUNT, ST_RACE, ST_FINISH, ST_LINK, ST_TABLE, ST_PODIUM };
enum { MODE_CUP, MODE_RACE, MODE_TIME, MODE_CHAL, MODE_TWO, MODE_BATTLE, NMODE };      /* the menu, in the order below */
static const uint8_t MENU[NMODE] = { MODE_CUP, MODE_RACE, MODE_BATTLE, MODE_TIME, MODE_CHAL, MODE_TWO };
enum { PG_MENU, PG_CUP, PG_MAP };
static int   g_mode, g_page, g_cup, g_bat2, g_arena, g_mir2;                  /* g_mir2: a mirrored race for two */
static int   g_state = ST_TITLE;
static float g_timer;
static float g_racetime;
static int   g_count;
static float g_title_spin;
static int   g_finish_place;
static float g_best_lap;
static float g_last_lap;
static int   g_msg_id; static float g_msg_t;
static int   g_auto_items; static float g_gomsg;          /* GO! stays up this long after the start */
static int   g_help;           /* the controls page is open */
static int   g_newbest;        /* the lap just driven was the best on this circuit */
static int   g_racebest;       /* ... and one of this race's laps still is */
static float g_fintime;        /* the whole race */

/* ===================================================================== */
/*  2P LINK RACE (engine ABI v43)                                        */
/* ===================================================================== */
/* Every message is 0xA5 magic + type + fixed payload; the parser resyncs on
 * any unknown type.  Wire:
 *   'H' proto nonce_lo nonce_hi driver          handshake, resent ~0.5s
 *   'S' map_sel (bit 5: who gets a cup taken by both, bit 6: mirrored; 16.. battle)  authority -> peer setup
 *   'C' what secs16 x16 z16                     the battle: 0 the cup stands at x, z; 1 I have it; 2 it is yours; 3 I have won
 *   'P' x16 z16 head8 speed8 lap8 prog8 flags8 more8  kart state @15Hz (+ keepalive); more: train, chilli, ice, then four bits for the item it carries
 *   'F' time32(ms)                              crossed the finish line
 *   'Q'                                         quit -> peer sees OPPONENT LEFT
 *   'B' idx8                                    I took item box idx
 *   'U' kind8 x16 z16 id8 head8 how8            I used item kind at (x,z); how: bit 0 backwards, bit 1 it is after you
 *   'X' what8 id8                               that paper plane is gone (bit 0: it was yours, bit 1: it lost me, bit 2: it went off at my kart)
 *   'M' item8                                   your magpie has reached me and took this (0 nothing, 255 sent away)
 *
 * TRACK SYNC: we DO NOT transmit the track.  Each unit rebuilds the SAME map
 * by INDEX (authority's g_map_sel, carried in 'S').  MotoKart's track is pure
 * CONTINUOUS float math (track_center_at) with NO discrete branch gated on a
 * trig result, so the sub-ULP sinf/cosf drift between x86 (Studio) and ARM
 * (device) cannot cascade into a different layout.  The remote kart is drawn
 * at its TRANSMITTED absolute x/z with its ground height derived on the LOCAL
 * road, and each unit counts its OWN laps/finish — so nothing cross-checks
 * track geometry between the two units and the drift stays invisible.  (The
 * random grid shuffle + scenery RNG are NOT shared: 2P uses a fixed side-by-
 * side grid, and scenery is local-only.)
 *
 * AI is disabled in 2P (the peer is the field). ITEMS run in 2P as EVENTS,
 * victim-authoritative like every cross-kart effect in the platform's games:
 *  - boxes are deterministic (same map -> same layout); a pickup replicates by
 *    index ('B'), and each unit only collects with its OWN kart.
 *  - jam, planes and magpies start on both units via 'U' and run on each, but whoever is chased decides: it reports 'X' for a plane, 'M' for a magpie.
 *  - rain always hangs over the other player. The umbrella, jam on the wheels, foam and whether something is carried ride in the 'P' flags. */
#define LINK_PROTO 6
static int      g_link;                 /* link mode engaged */
static int      g_peer_driver = 1;
static uint8_t  g_tie;                  /* battle: when both take the cup at once it is mine; tossed anew for each battle */
static int      g_authority;            /* nonce winner -> starts grid slot 0 */
static int      g_nk = NKART;           /* active karts (2 while linked) */
static uint16_t g_my_nonce, g_peer_nonce;
static int      g_sent_hello, g_got_hello, g_link_started, g_link_setup_map;
static float    g_link_hello_t, g_link_send_t, g_link_rx_age;
static float    rp_x, rp_z, rp_yaw, rp_speed;   /* remote kart replicated target */
static int      rp_lap, rp_prog, rp_flags;
static int      g_link_myfin, g_link_peerfin;
static uint32_t g_my_time_ms, g_peer_time_ms;
static int      g_link_result;          /* 0 racing/waiting 1 win 2 lose 3 lost 4 left 5 the same time */
static uint8_t  g_lk[16]; static int g_lk_len;

/* A best lap for each circuit (the original kept one for all three, though the circuits differ in length), and the choices made on the title. */
typedef struct { uint32_t magic, best[16]; uint8_t map, diff, oldsnd, driver, cup[3][4], mode, lastcup, mir2, spare, cupm[4], chal[16]; uint16_t chtime[16]; uint32_t bestm[16]; } Keep;
static int mirrored(void) { if (g_map_sel > 15) return 0; return g_link || g_mode == MODE_TWO ? g_mir2 : (g_mode == MODE_CUP || g_mode == MODE_RACE) && g_difficulty == 3; }
static int level(void) { return g_mode == MODE_CHAL ? 1 : g_difficulty; }      /* cup: the best place in each cup at each difficulty, 0 none. Longer than before 2.5: see load_best */
static Keep s_keep;
static void save_best(void) {
    if (g_map_sel > 15) { s_keep.diff = (uint8_t)g_difficulty; s_keep.driver = (uint8_t)g_driver; s_keep.mode = (uint8_t)g_mode; s_keep.mir2 = (uint8_t)(g_bat2 << 1); s_keep.spare = (uint8_t)((s_keep.spare & ~3) | g_arena); mote->save(0, &s_keep, sizeof s_keep); return; }      /* an arena has no lap times; spare: the arena, and from bit 2 the battles won */
    s_keep.magic = 0x334B4D32u; (mirrored() ? s_keep.bestm : s_keep.best)[g_map_sel] = (uint32_t)(g_best_lap * 1000.0f + 0.5f); s_keep.map = (uint8_t)g_map_sel; s_keep.diff = (uint8_t)g_difficulty; s_keep.oldsnd = 0; s_keep.driver = (uint8_t)g_driver; s_keep.mode = (uint8_t)g_mode; s_keep.lastcup = (uint8_t)g_cup; s_keep.mir2 = (uint8_t)(g_mir2 | g_bat2 << 1);
    static Keep was; if (memcmp(&was, &s_keep, sizeof was)) { was = s_keep; mote->save(0, &s_keep, sizeof s_keep); }
}
static void best_look(void) { g_best_lap = g_map_sel > 15 ? 0 : (mirrored() ? s_keep.bestm : s_keep.best)[g_map_sel] / 1000.0f; }
enum { CH_POP, CH_TRICK, CH_SLIDE, CH_HIT, CH_LEAD, CH_CLEAN }; static int chal_kind(int k); static void chal_count(float n), chal_fail(const char *why);      /* chal.inc */
static int drv_open(int d); static void load_best(void) {
    const int n = mote->load(0, &s_keep, sizeof s_keep); const int old = n == 72 || n == 88; if (old) memset((char *)&s_keep + n, 0, sizeof s_keep - n);      /* 72: a file from before the cups, 88: before the challenges; what it holds stays */
    if ((!old && n != (int)sizeof s_keep) || s_keep.magic != 0x334B4D32u || s_keep.map > 15 || s_keep.diff > 3) { memset(&s_keep, 0, sizeof s_keep); s_keep.map = 1; }
    g_difficulty = s_keep.diff; g_driver = s_keep.driver % NDRV; if (!drv_open(g_driver)) g_driver = 0; g_mode = s_keep.mode % NMODE; g_cup = s_keep.lastcup % 4; g_mir2 = s_keep.mir2 & 1; g_bat2 = s_keep.mir2 >> 1 & 1; g_arena = (s_keep.spare & 3) % 3;
}

/* ===================================================================== */
/*  Setup                                                                */
/* ===================================================================== */
static void kart_ground(Kart *k, int seg) { k->vy = k->airt = k->fall = k->trick = k->slip = 0; k->air = k->tricked = 0; k->safe = seg; k->cut = -1; }
static void items_reset(void);
static int grid_seg(int s) { return seg_back(4 + (s / 2) * 2); }     /* two karts to a row */
static uint32_t s_frames;                   /* pictures shown so far: how long the player has taken stirs the chance numbers */
static int g_drvwas; static int drv_open(int d);
static uint8_t g_cast[NKART] = { 0, 1, 2, 3, 4, 5 };              /* who is in the race; the player is number 0 */
static int cast_has(int d) { for (int i = 0; i < NKART; i++) if (g_cast[i] == d) return 1; return 0; }
static void cast_player(void) { for (int i = 1; i < NKART; i++) if (g_cast[i] == g_driver) { g_cast[0] = (uint8_t)g_driver; for (int d = 0; d < NDRV; d++) if (d != g_driver && !cast_has(d)) { g_cast[i] = (uint8_t)d; break; } } g_cast[0] = (uint8_t)g_driver; }
static void cast_new(void) { g_eng_rng ^= s_frames * 2654435761u; if (!g_eng_rng) g_eng_rng = 1; uint8_t d[NDRV]; for (int i = 0; i < NDRV; i++) d[i] = (uint8_t)i; for (int i = NDRV - 1; i > 0; i--) { int j = (int)(frand() * (i + 1)); if (j > i) j = i; const uint8_t t = d[i]; d[i] = d[j]; d[j] = t; } int n = 1; for (int i = 0; i < NDRV && n < NKART; i++) if (d[i] != g_driver) g_cast[n++] = d[i]; g_cast[0] = (uint8_t)g_driver; }      /* five others, new for each race or cup */
static SMALL void karts_reset(void) {
    cast_player();
    /* shuffle the grid SLOTS so the player (kart[0]) doesn't always start at the
     * front — Fisher-Yates over [0..NKART). slot decides the grid position; the
     * kart's identity (driver / is_player) stays tied to its index. */
    int slot[NKART]; for (int i = 0; i < NKART; i++) slot[i] = i;
    for (int i = NKART - 1; i > 0; i--) {
        int j = (int)(frand() * (i + 1)); if (j > i) j = i;
        int t = slot[i]; slot[i] = slot[j]; slot[j] = t;
    }
    if (g_mode == MODE_TIME) for (int i = 0; i < NKART; i++) slot[i] = i;
    for (int i = 0; i < NKART; i++) {
        Kart *k = &kart[i];
        int s = slot[i];
        int gseg = grid_seg(s);
        float lat = (s % 2 ? 1.0f : -1.0f) * 2.0f;
        k->pos = track_point(gseg, lat);   /* y already on the banked road plane */
        k->pos.y += RIDE_H;
        k->yaw = atan2f(sg[gseg].f.x, sg[gseg].f.z);
        k->speed = 0; k->vlat = 0; k->pitch = 0; k->lean = 0;
        k->seg = gseg; k->prog = sg[gseg].cum / t_total; k->lap = 0; k->place = s + 1;
        k->driver = i == 0 ? g_driver : g_cast[i]; k->is_player = (i == 0);
        k->half = 0; k->laptime = 0;
        k->drifting = 0; k->drift_dir = 0; k->drift_charge = 0; k->boost = 0;
        k->spin = k->ihit = k->umb = k->sticky = k->foam = k->shake = k->train = k->chilli = k->ice = k->horn = 0; k->left = 0;
        k->item = ITEM_NONE; k->item_cooldown = 0;
        k->wheel_spin = 0; k->vis_steer = 0; k->remote = 0; kart_ground(k, gseg);
        k->ai_offset = ((i * 1.7f) - 4.0f); k->ai_off_t = frand() * 6.0f;
        k->ai_react = 0.85f + 0.1f * i;
    }
}

static void show_reset(void);
static void camera_start(void);
static void map_make(void); static void trial_start(void); static void ghost_lap(uint32_t ms); static void draw_props_of_mode(void); static void chal_start(void); static int g_link_over(void);
static void battle_start(void); static int battle_on(void); static void battle_drive(Kart *k, float dt, float *steer, float *throttle, float *drift); static float battle_pace(const Kart *k); static float even(float v); static void battle_places(void); static void battle_draw(void); static int carries(const Kart *k);
static uint8_t s_fresh;                                           /* set up, but not drawn yet */
static SMALL void race_reset(void) {
    s_fresh = 1;
    if (g_mode != MODE_CUP) cast_new();
    g_link = 0; g_nk = g_mode == MODE_TIME ? 1 : NKART;      /* one player: all karts and items; a time trial has neither */
    karts_reset();
    items_reset(); if (g_mode == MODE_TIME) { for (int i = 0; i < NBOX; i++) { box[i].active = 0; box[i].respawn = 1e9f; } trial_start(); } if (g_mode == MODE_CHAL) chal_start(); if (battle_on()) battle_start();
    g_racetime = 0; g_count = 3; g_timer = 0;
    g_state = ST_COUNT;
    g_msg_t = 0; g_gomsg = 0; g_racebest = g_newbest = 0; show_reset(); camera_start();
}

static void bg_sky(uint16_t *fb, int y0, int y1);
static int in_view(Vec3 p, float far, float r);
#include "ground.inc"
#include "sky.inc"
static Vec3 cam_pos = {0, 8, -10}, cam_tgt = {0, 0, 0};
static float s_wind;           /* how far the windmill has turned */
static void items_ground(void); static void items_draw(const Mat3 *view); static void kart_items_draw(const Kart *k, Vec3 g, const Mat3 *m, float S); static void loco_draw(const Kart *k, Vec3 g, const Mat3 *m, const MoteRig *rig, float dist); static void kart_items_fx(Kart *k, const Mat3 *m, float dt);
#include "scene.inc"
#ifdef MOTE_HOST
#define TELL(k, what) do { if (getenv("MK_DBG")) fprintf(stderr, "@ %s %s %.1f seg %d\n", DR(k)->name, what, g_racetime, (k)->seg); } while (0)
#else
#define TELL(k, what) ((void)0)
#endif
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "items.inc"
#pragma GCC pop_options

/* (re)build everything for the currently-selected map */
static int map_ok(int m) {               /* the test build holds the circuits that are finished */
#ifdef MOTE_HOST
    if (getenv("MK_ALL")) return 1;
#endif
    return MAPS[m].state == 0;
}
static SMALL void load_map(int sel, int step) {      /* 0..15 the circuits, from 16 the arenas */
    (void)step; sel = sel < 16 ? (sel + 16) % 16 : 16 + (sel - 16 + 3) % 3; if (sel > 15) g_arena = sel - 16;
    g_map_sel = sel; g_map = &MAPS[sel]; best_look(); g_sun = v3_norm(v3(g_map->sun[0], g_map->sun[1], g_map->sun[2])); g_racetime = 0;
    track_build();
    terrain_build();
    ground_make();
#ifdef MOTE_HOST
    tex_say();
#endif
    sky_make();
    scene_make(); slots_make(); map_make();
    karts_reset();
    items_reset();
}

static void g_init(void) {
    mote->set_background_cb(bg_sky);
    mote->scene_set_near(NEARZ);
    load_best();
    load_map(s_keep.map, 1);
#ifdef MOTE_HOST
    if (getenv("MK_MAP")) load_map(atoi(getenv("MK_MAP")), 1);
    if (getenv("MK_ALL") && !getenv("MK_MENU")) { g_mode = getenv("MK_MODE") ? atoi(getenv("MK_MODE")) : MODE_RACE; g_page = PG_MAP; }      /* the test programs begin at the choice of circuit */
#endif
    snd_start();
    mote->audio_set_stream(sound_fill);
    if (mote->abi_version >= 47 && mote->ui_font) {
        g_fmed = mote->ui_font(MOTE_FONT_MED);   /* ~11px labels/HUD */
        g_fbig = mote->ui_font(MOTE_FONT_LARGE); /* ~15px headers    */
    }
    g_state = ST_TITLE;
    g_title_spin = 0;
}

/* ===================================================================== */
/*  Simulation                                                           */
/* ===================================================================== */
/* the player has finished a lap. The best is only written to flash when the race is over, so it never holds up a lap. */
static float s_vlean[NKART]; static float cam_yaw;
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "chal.inc"
#pragma GCC pop_options
 static void camera_jump(void);
static void lap_done(Kart *k) {
    if (battle_on()) { k->laptime = 0; return; }
    if (g_mode == MODE_CHAL && !g_link) { k->laptime = 0; if (chal_kind(CH_CLEAN)) chal_count(1); return; }
    g_last_lap = k->laptime; g_newbest = g_best_lap <= 0 || k->laptime < g_best_lap - .001f; if (g_newbest) { g_best_lap = k->laptime; g_racebest = 1; }
    if (g_mode == MODE_TIME && !g_link) ghost_lap((uint32_t)(k->laptime * 1000)); k->laptime = 0; if (k->lap < LAPS) { snd(S_BELL, 1); if (k->lap == LAPS - 1) { snd_later(S_BELL, 1, 0, .22f); snd_later(S_BELL, 1.1f, 0, .44f); } g_msg_id = 1; g_msg_t = 2.0f; }
}

/* ---- height, falling, and being put back ---- */
static SMALL void put_back(Kart *k) {
    int s = k->safe; for (int n = 0; n < 40; n++) { int bad = sg[s].kind == K_GAP || sg[s].pad; for (int a = 1; a < 13; a++) bad |= sg[seg_go(s, a, 0)].kind == K_GAP; if (!bad) break; s = sg[s].prev; }      /* never so near a jump that there is no run up to it */
    s = seg_go(s, -2, 0); const Seg *S = &sg[s]; k->pos = S->c; k->pos.y += RIDE_H + 0.6f; k->yaw = atan2f(S->f.x, S->f.z); k->speed = 7; k->vlat = 0; k->seg = s; kart_ground(k, s); k->ihit = 1.8f; k->spin = 0; k->drifting = 0; k->drift_charge = 0; k->boost = 0; k->air = 1; if (k->is_player) { cam_yaw = k->yaw; camera_jump(); }
}
static SMALL void go_under(Kart *k, float liq) {
    TELL(k, "falls"); if (k->is_player) chal_fail("YOU FELL OFF"); k->fall = FALL_T; k->trick = 0; k->drifting = 0; k->boost = 0; Vec3 p = k->pos; if (p.y < liq + .5f && liq > -90) { p.y = liq + .1f; const int lava = g_map->liq == LQ_LAVA; burst(p, 26, lava ? MOTE_RGB565(255, 170, 60) : MOTE_RGB565(236, 250, 255), lava ? MOTE_RGB565(255, 90, 30) : MOTE_RGB565(140, 210, 230), 7); }
    if (k->is_player) { mote->rumble(0.6f, 200); snd_at(S_AWW, .8f, 1, 0); if (p.y < liq + .5f && liq > -90) snd_at(S_SPLASH, 1.1f, g_map->liq == LQ_SEA ? 0 : -4, g_map->liq == LQ_SEA ? 0 : .3f); }
}
static SMALL void kart_height(Kart *k, float ground, float dt) {        /* on the ground it follows the road; over a crest or an edge it flies */
    const float g = ground + RIDE_H, was = k->pos.y; float fly = was + k->vy * dt - 0.5f * GRAV * dt * dt; if (k->boost > 0 && k->air && k->vy < 0) fly += 0.10f * GRAV * dt * dt;
    if (fly > g + 0.005f) { k->pos.y = fly; k->vy -= GRAV * dt; k->air = 1; k->airt += dt; return; }
    if (k->air && k->airt > 0.16f) {                              /* down again */
        const float hard = -k->vy; Vec3 p = k->pos; p.y = g + .1f; if (hard > 3) for (int n = 0; n < 5; n++) part(PT_PUFF, v3_add(p, v3(prnd(), 0, prnd())), v3(prnd() * 3, .8f, prnd() * 3), .4f, .7f, 0, SURF[sg[k->seg].mat].dust % 3);
        if (k->tricked && k->trick <= 0.12f) { k->boost = fmaxf(k->boost, 0.9f); if (k->is_player) { if (chal_kind(CH_TRICK)) chal_count(1); snd(S_BOOST, 1); mote->rumble(0.4f, 120); } } else if (k->is_player && hard > 3) mote->rumble(0.3f, 70);
        static float down; const float since = s_clock - down; if (k->is_player && hard > 2.4f) down = s_clock; if (k->is_player && hard > (since > 1.6f ? 2.4f : 6)) snd_at(S_LAND, .20f + .07f * mote_clampf(hard, 0, 11), 1.5f - hard * .25f, 0);
    }
    float v = (g - was) / dt; if (k->air) v = k->airt > 0.1f ? 0 : k->vy; k->vy += (mote_clampf(v, -9, 7) - k->vy) * (k->air ? 1 : 0.6f); k->pos.y = g; k->air = 0; k->airt = 0; k->trick = 0; k->tricked = 0;
}
static void wall_heard(const Kart *k, float how) {      /* one knock when it meets the wall, none while it leans along it */ static float t; const int fresh = s_clock - t > .5f; t = s_clock; if (fresh) snd(S_WALL, mote_clampf(fabsf(k->speed) / KMAX_ROAD * (.35f + .65f * how), 0, 1)); }
static SMALL void glance(Kart *k, float nx_, float nz_) {              /* in an arena: slides along whatever it drives into, from any side */
    const float dir = k->speed < 0 ? -1 : 1, hx = sinf(k->yaw) * dir, hz = cosf(k->yaw) * dir, in_ = hx * nx_ + hz * nz_; if (in_ <= 0) return;
    const float side = hx * nz_ - hz * nx_ > 0 ? 1 : -1, off = asinf(mote_clampf(in_, 0, 1)); k->yaw += side * off * (off < .5f ? .55f : .35f); k->speed *= 1 - .35f * mote_clampf(off, 0, 1); if (k->is_player && off > .12f) { mote->rumble(.25f + .4f * mote_clampf(off, 0, 1), 60); wall_heard(k, off); } k->vlat = 0;
}
static SMALL void edges(Kart *k, float *lat, float wid, Vec3 rgt, float roady) {      /* walls and rails: the kart glances off and loses a little speed */
    if (battle_on()) {                                            /* an arena is round: the same wall whichever way one drives */
        const float r = sqrtf(k->pos.x * k->pos.x + k->pos.z * k->pos.z) + 1e-3f, R = mote_clampf(r, 5.6f, 28.4f); if (r == R) return; const float s = r > R ? 1 : -1, nx_ = k->pos.x / r * s, nz_ = k->pos.z / r * s; k->pos.x *= R / r; k->pos.z *= R / r; glance(k, nx_, nz_); return;
    }
    const Seg *S = &sg[k->seg]; const float in = 0.55f, a = fabsf(*lat); if (a < wid - in || S->kind == K_GAP) return; const int e = *lat > 0, t = S->kind == K_TUNNEL ? E_WALL : S->et[e]; if (t != E_WALL && t != E_RAIL) return; if (t == E_RAIL && k->pos.y > roady + 1.3f) return; if (t == E_WALL && k->pos.y > roady + 5 && S->kind != K_TUNNEL) return;
    const float sd = e ? 1 : -1, back = a - (wid - in); if (back > 3) return; k->pos.x -= rgt.x * sd * back; k->pos.z -= rgt.z * sd * back; *lat = sd * (wid - in);
    const float road = atan2f(S->f.x, S->f.z), into = angwrap(k->yaw - road) * sd; if (into > 0) { k->yaw -= sd * into * (into < 0.5f ? 0.55f : 0.35f); const float lose = mote_clampf(into, 0, 1); k->speed *= 1 - 0.35f * lose; if (k->is_player && lose > 0.12f) { mote->rumble(0.25f + 0.4f * lose, 60); wall_heard(k, lose); } } if (k->vlat * sd > 0) k->vlat *= -0.4f;
}
/* how sharply the road turns over the next stretch: 0 straight .. 1 a right angle */
static float bend(int i, int n, int cut) { Vec3 a = sg[i].f, b = sg[seg_go(i, n, cut)].f; return 1 - mote_clampf((a.x * b.x + a.z * b.z) / (sqrtf((a.x * a.x + a.z * a.z) * (b.x * b.x + b.z * b.z)) + 1e-4f), 0, 1); }
static float gust(float t) { const float s = sinf(t * 1.35f); return .25f + .75f * s * s; }
static int back_held(void) { const MoteInput *in = mote->input(); return mote_pressed(in, MOTE_BTN_DOWN) && !mote_pressed(in, MOTE_BTN_LEFT) && !mote_pressed(in, MOTE_BTN_RIGHT); }      /* DOWN alone: what is thrown goes behind. While steering it never counts */
static SMALL void lap_count(Kart *k, float prog) { float dprog = prog - k->prog; if (prog > 0.45f && prog < 0.55f) k->half = 1; if (dprog < -0.5f && k->half) { k->lap++; TELL(k, "lap"); k->half = 0; k->cut = -1; if (k->is_player && g_state == ST_RACE) lap_done(k); } k->prog = prog; }
/* the steam engine: it drives itself down the middle of the road, over gaps too, and gives the kart back only where the road ahead is whole and nearly straight */
static SMALL void train_run(Kart *k, float dt) {
    k->train -= dt; k->fall = 0; k->air = 0; k->vy = 0; k->vlat = 0; k->drifting = 0; k->boost = k->foam = k->shake = 0; k->speed += (TRAIN_SP - k->speed) * mote_clampf(3.5f * dt, 0, 1); float lat, prog, sy, w; Vec3 f, r; k->seg = track_query(k->pos, k->seg, &lat, &prog, &sy, &f, &r, &w);
    const int s1 = seg_go(k->seg, 3, 0); const Vec3 d = v3_sub(track_point(s1, lat * .5f * (fabsf(lat) < w)), k->pos); const float want = atan2f(d.x, d.z), turn = angwrap(want - k->yaw); k->yaw += turn * mote_clampf(14 * dt, 0, 1); k->vis_steer = mote_clampf(turn * 3, -.4f, .4f); k->lean += (-turn * .3f - k->lean) * 6 * dt; s_vlean[k - kart] = k->lean * .5f;
    const float l = flatd(d, v3(0, 0, 0)), go = k->speed * dt; k->pos.x += d.x / l * go; k->pos.z += d.z / l * go; k->seg = track_query(k->pos, k->seg, &lat, &prog, &sy, &f, &r, &w); const Seg *S = &sg[k->seg]; if (S->kind != K_GAP && fabsf(lat) > w - .7f && fabsf(lat) < w + 2) { const float in = fabsf(lat) - (w - .7f); k->pos.x -= S->r.x * (lat > 0 ? in : -in); k->pos.z -= S->r.z * (lat > 0 ? in : -in); }
    const float y = (S->kind == K_GAP ? S->c.y : sy) + RIDE_H; k->pos.y += (y - k->pos.y) * mote_clampf(16 * dt, 0, 1); if (S->kind != K_GAP) k->safe = k->seg; k->pitch = f.y; k->wheel_spin += k->speed * dt / .3f; if (k->wheel_spin > 3 * TPI) k->wheel_spin -= 3 * TPI; k->ihit = fmaxf(k->ihit, .1f); lap_count(k, prog);
    if (k->train > .8f) return; int bad = k->seg >= g_ns || S->kind == K_GAP || fabsf(lat) > fmaxf(w - 2.2f, .8f), i = k->seg; for (int n = 0; n < 13 && !bad; n++) { i = sg[i].next; bad = sg[i].kind == K_GAP || sg[i].pad; } if (!bad && k->train > -5) bad = bend(k->seg, 5, 0) > .10f || bend(seg_go(k->seg, 5, 0), 6, 0) > .20f; if (bad) { if (fabsf(k->train) < .001f) k->train = -.001f; return; }
    k->train = 0; k->yaw = atan2f(S->f.x, S->f.z); k->speed = 20; k->boost = .8f; k->ihit = 1.6f; kart_ground(k, k->seg); TELL(k, "train ends"); for (int n = 0; n < 8; n++) part(PT_PUFF, v3_add(k->pos, v3(prnd() * 1.4f, .3f + frand(), prnd() * 1.4f)), v3(prnd() * 4, 1 + frand(), prnd() * 4), .8f, 1.4f, 0, 2); if (k->is_player) { mote->rumble(.4f, 150); snd(S_BOOST, .8f); }
}
static SMALL void kart_sim(Kart *k, float dt, int locked) {
    const int me = (int)(k - kart); if (k->item_cooldown > 0) k->item_cooldown -= dt; if (k->ihit > 0) k->ihit -= dt; if (k->trick > 0) k->trick = fmaxf(0, k->trick - dt);
    kart_items_run(k, dt); if (g_state == ST_RACE && k->spin <= 0) k->laptime += dt;
    if (k->train) { train_run(k, dt); return; }
    if (k->fall > 0) { k->fall -= dt; k->vy = fmaxf(k->vy - GRAV * dt, -7); k->pos.y += k->vy * dt; k->speed *= 1 - 2 * dt; if (k->fall <= 0) put_back(k); return; }
    float throttle = 0, steer = 0, want_drift = 0, lat, prog, surfy, wid; Vec3 fwd, rgt;

    int auto_drive = k->is_player && g_state == ST_FINISH && !g_link;   /* the race is over: the kart drives itself on round the circuit */
#ifdef MOTE_HOST
    auto_drive |= k->is_player && getenv("MOTE_KART_AUTO") != NULL; g_auto_items = getenv("MK_USE") != NULL; if (auto_drive && k->is_player && mote_just_pressed(mote->input(), MOTE_BTN_LB)) use_item(k, back_held());
#endif
    if (k->cut < 0) { k->cut = g_fork >= 0 && frand() < DR(k)->cut * (level() == 0 ? .5f : 1); }           /* made up anew each lap */
#ifdef MOTE_HOST
    if (getenv("MK_CUT") && k->is_player) k->cut = 1; { static int was[6]; const int c = k->seg >= g_ns; if (getenv("MK_DBG") && c != was[me]) printf("@ %s %s the shortcut %.1f\n", DR(k)->name, c ? "enters" : "leaves", g_racetime); was[me] = c; }
#endif
    if (!g_link && (!k->is_player || auto_drive) && !locked && !battle_on()) { static float still[8]; const int me = (int)(k - kart); still[me] = fabsf(k->speed) < 3 && k->spin <= 0 && !k->air ? still[me] + dt : 0; if (still[me] > 1.5f) { still[me] = 0; put_back(k); return; } }      /* a rival that has come to rest against something is set back on the road */
    if (k->is_player && !auto_drive && !locked && k->spin <= 0) {
        const MoteInput *in = mote->input();
        if (mote_pressed(in, MOTE_BTN_A)) throttle += 1.0f;
        if (mote_pressed(in, MOTE_BTN_B)) throttle -= 1.0f;
        const float hand = mirrored() ? -1.0f : 1.0f; if (mote_pressed(in, MOTE_BTN_LEFT))  steer -= hand;
        if (mote_pressed(in, MOTE_BTN_RIGHT)) steer += hand;
        if (mote_pressed(in, MOTE_BTN_RB)) want_drift = 1.0f;
        if (mote_just_pressed(in, MOTE_BTN_RB) && k->air && k->airt > 0.06f && !k->tricked) { k->tricked = 1; k->trick = TRICK_T; k->tdir = steer < 0 ? -1 : 1; snd(S_TRICK, 1); }
        if (mote_just_pressed(in, MOTE_BTN_LB)) use_item(k, back_held());
    } else if (!locked && k->spin <= 0 && battle_on()) { battle_drive(k, dt, &steer, &throttle, &want_drift); if (!auto_drive || g_auto_items) rival_item(k, dt, fabsf(steer) * .4f, 9);
    } else if (!locked && k->spin <= 0) {                         /* a rival: aims at a place down the road, slows for the bend it can see */
        const int look = 2 + (int)(k->speed * 0.26f), s1 = seg_go(k->seg, look, k->cut); const float room = fmaxf(0, fminf(sg[s1].w, sg[k->seg].w) - 1.5f), aim = mote_clampf(k->ai_offset, -room, room); Vec3 tgt = track_point(s1, aim);
        float err = angwrap(atan2f(tgt.x - k->pos.x, tgt.z - k->pos.z) - k->yaw); steer = mote_clampf(err * 2.8f, -1.0f, 1.0f);
#ifdef MOTE_HOST
        if (k->is_player && chal_kind(CH_POP)) for (int b = 0; b < NBAL; b++) if (s_bal[b].on) { Vec3 q = track_point(s_bal[b].seg, s_bal[b].lat), d = v3_sub(q, k->pos); if (v3_dot(d, sg[k->seg].f) > .5f && flatd(q, k->pos) < 12) { steer = mote_clampf(angwrap(atan2f(d.x, d.z) - k->yaw) * 4, -1, 1); k->cut = 0; } }
#endif
        float curve = fmaxf(bend(k->seg, look, k->cut), .9f * bend(seg_go(k->seg, look / 2, k->cut), look, k->cut)), tight = sg[s1].w < 3.8f ? .10f : 0, tgt_speed = KMAX_ROAD * DIFF_AISPD[chal_kind(CH_LEAD) && !k->is_player ? 0 : level()] * DR(k)->top * (1.0f - (DIFF_CORNER[level()] * curve + tight) / DR(k)->nerve);
        float lead = race_pos(&kart[0]) - race_pos(k); tgt_speed *= 1.0f + mote_clampf(lead * 0.10f, -0.03f, 0.03f); if (k->chilli > 0) tgt_speed *= 1.24f; throttle = (k->speed < tgt_speed) ? 1.0f : k->speed > tgt_speed + 3 ? -0.6f : -0.05f; want_drift = (curve > 0.30f && k->speed > 9.0f && sg[s1].w > 3.8f && !sg[seg_go(k->seg, 3, k->cut)].pad) ? 1.0f : 0.0f;
        for (int b = 0; b < NJAM; b++) if (s_jam[b].t > 1 && room > 1.2f) { Vec3 d = v3_sub(s_jam[b].p, k->pos); float a = d.x * sinf(k->yaw) + d.z * cosf(k->yaw), c = d.x * cosf(k->yaw) - d.z * sinf(k->yaw); if (a > 0 && a < 11 && fabsf(c) < 2.2f && fabsf(d.y) < 2) steer = mote_clampf(steer + (c > 0 ? -.8f : .8f), -1, 1); }
        { const Glide *g = chased(k, 10.5f); if (g && g->dodge && k->speed > 8) { want_drift = 1; if (fabsf(steer) < .4f) steer = v3_dot(v3_sub(k->pos, sg[k->seg].c), sg[k->seg].r) > 0 ? -.6f : .6f; k->drift_charge = fmaxf(k->drift_charge, .2f); } }
        { Haz h; Vec3 f = v3(sinf(k->yaw), 0, cosf(k->yaw)), r = v3(f.z, 0, -f.x); for (int n = 0; n < 8 && hazard(n, g_racetime + .45f, &h); n++) { Vec3 d = v3_sub(h.p, k->pos); float a = v3_dot(d, f), b = v3_dot(d, r); if (h.on && a > 1 && a < 9 && fabsf(b) < h.r + .8f && fabsf(d.y) < 4) { if (room > 1.6f) steer = mote_clampf(steer + (b > 0 ? -.8f : .8f), -1, 1); if (me % 2) throttle = -.4f; } } }      /* watches what swings or rolls across the road */
#ifdef MOTE_HOST
        if (k->is_player && chal_on() && g_state == ST_RACE) { if (chal_kind(CH_TRICK) && k->air && k->airt > .06f && !k->tricked) { k->tricked = 1; k->trick = TRICK_T; k->tdir = 1; } if (chal_kind(CH_SLIDE)) { want_drift = 1; if (k->drifting && steer * k->drift_dir < .35f && steer * k->drift_dir > -.2f) steer = k->drift_dir * .35f; } if (throttle >= 0 && k->speed < tgt_speed * 1.08f && !chal_kind(CH_CLEAN)) throttle = 1; if (k->item && (chal_kind(CH_HIT) || (chal_kind(CH_LEAD) && curve < .12f)) && fmodf(g_racetime, 1.5f) < .1f) use_item(k, 0); }      /* the test driver does what the challenge asks */
#endif
        if (!auto_drive || g_auto_items) rival_item(k, dt, curve, sg[s1].w);
        if (frand() < dt * 0.4f) k->ai_offset = mote_clampf((frand() - 0.5f) * 2.8f, -1.4f, 1.4f) * 1.6f; if (k->air && k->airt > .12f && !k->tricked && frand() < dt * 2.0f && k->vy > 0) { k->tricked = 1; k->trick = TRICK_T; k->tdir = 1; }
    }
    if (k->spin > 0) {
        k->spin -= dt; if (battle_on()) k->yaw += k->spin > 0.35f ? TPI / .75f * dt : 0; else if (k->spin > 0.35f) k->yaw += 11.0f * dt; else k->yaw += angwrap(atan2f(sg[k->seg].f.x, sg[k->seg].f.z) - k->yaw) * mote_clampf(12.0f * dt, 0, 1);         /* round and round, then settling to face along the road */
        k->speed += (-k->speed) * 2.0f * dt; throttle = 0; steer = 0; want_drift = 0;
    }
    k->seg = track_query(k->pos, k->seg, &lat, &prog, &surfy, &fwd, &rgt, &wid); const int on_road = fabsf(lat) < wid + 0.6f || k->air, sm = lat < wash_at(k->seg, s_flow * .25f) && !k->air ? RD_WATER : ink_on(k) ? RD_ICE : sg[k->seg].mat;
    if (sg[k->seg].pad && !k->air && on_road && k->boost < 0.5f) { k->boost = fmaxf(k->boost, 1.1f); if (k->is_player) { snd(S_BOOST, 1); mote->rumble(0.4f, 100); } }

    /* ---- slipstream: a second close behind another kart ---- */
    { int tow = 0; if (k->speed > 11 && !k->air && k->boost <= 0) for (int j = 0; j < g_nk; j++) { if (j == me || kart[j].fall > 0) continue; Vec3 d = v3_sub(kart[j].pos, k->pos); float a = d.x * sinf(k->yaw) + d.z * cosf(k->yaw), b = d.x * cosf(k->yaw) - d.z * sinf(k->yaw); if (a > 1.6f && a < 9 && fabsf(b) < 1.2f && kart[j].speed > 9) tow = 1; } k->slip = tow ? k->slip + dt : fmaxf(0, k->slip - dt * 2); if (k->slip > 1.1f) { k->slip = 0; k->boost = 0.9f; if (k->is_player) { snd(S_BOOST, 1); mote->rumble(0.3f, 100); } } }

    /* ---- speed ---- */
    float vmax = on_road ? KMAX_ROAD * (sm == RD_WATER && g_map->props == PR_DAM ? 1.10f : SURF[sm].top) : KMAX_GRASS; vmax *= DR(k)->top * battle_pace(k); if (!k->is_player) vmax *= DIFF_AISPD[chal_kind(CH_LEAD) ? 0 : level()] * 1.03f; const int wet = rained_on(k), hot = k->chilli > 0; if (wet) vmax *= .88f; if (hot) vmax = 19.8f * battle_pace(k) * (k->is_player ? 1 : .94f + .02f * level());
    if (k->boost > 0) { k->boost -= dt; vmax = BOOST_SPD; throttle = 1; } if (k->ice > 0) vmax = fminf(vmax, KMAX_ROAD * .55f);
    if (!k->air) {
        if (throttle > 0) k->speed += KACCEL * even(DR(k)->pull) * (wet ? .7f : 1) * throttle * (k->boost > 0 || hot ? 2.0f : 1) * dt; else if (throttle < 0) k->speed += (k->speed > 0 ? KBRAKE * throttle : KACCEL * 0.5f * throttle) * dt; k->speed -= fwd.y * 4.0f * dt;      /* hills pull a little */
        if (k->speed > vmax) k->speed += (vmax - k->speed) * (k->ice > 0 ? 4 : on_road || hot ? 2.2f : 5.0f) * dt; k->speed -= k->speed * KDRAG * dt * (on_road || hot ? 0.12f : 0.5f); if (k->speed < -6.0f) k->speed = -6.0f;
    }
    if (!on_road && k->is_player) chal_fail("YOU LEFT THE ROAD");
    if (!on_road && k->is_player && k->speed > KMAX_GRASS && ((int)(g_racetime * 30) % 3 == 0)) mote->rumble(0.25f, 30);

    /* ---- steering and sliding ---- */
    float speed_fac = mote_clampf(k->speed / 6.0f, -1.0f, 1.0f), turn = steer * KSTEER * even(DR(k)->turn) * speed_fac * (k->air ? 0.45f : 1); const float grip = hot ? fmaxf(SURF[sm].grip, 5.5f) : SURF[sm].grip * (wet || k->ice > 0 ? .5f : 1);
    if (want_drift && fabsf(steer) > 0.3f && k->speed > 7.0f && !k->air) {
        if (!k->drifting) { k->drifting = 1; k->drift_dir = steer > 0 ? 1 : -1; }
        turn = k->drift_dir * KSTEER * (steer * k->drift_dir < 0 ? 0.45f : 0.7f + 0.5f * fabsf(steer)) * speed_fac; const float was = k->drift_charge; k->drift_charge += dt * (steer * k->drift_dir > 0 ? 1 : 0.6f); k->vlat += k->drift_dir * -6.0f * dt;      /* steer against it for a wider slide */
        if (k->is_player && ((was <= DRIFT1 && k->drift_charge > DRIFT1) || (was <= DRIFT2 && k->drift_charge > DRIFT2) || (was <= DRIFT3 && k->drift_charge > DRIFT3))) mote->rumble(0.25f, 40);
    } else if (k->drifting && (!k->air || !want_drift)) {
        k->drifting = 0; if (k->drift_charge > DRIFT1) { k->boost = fmaxf(k->boost, k->drift_charge > DRIFT3 ? 1.6f : k->drift_charge > DRIFT2 ? 1.1f : 0.7f); if (k->is_player) { snd(k->drift_charge > DRIFT3 ? S_BIGBOOST : S_BOOST, k->drift_charge > DRIFT3 ? .8f : k->drift_charge > DRIFT2 ? 1 : .8f); mote->rumble(0.4f, 120); } } k->drift_charge = 0;
    }
    k->yaw += turn * dt; if (!k->air) { k->vlat -= turn * k->speed * dt * mote_clampf((6 - grip) * 0.16f, 0, 0.6f); k->vlat -= k->vlat * grip * dt; }      /* on ice, mud and wet sand it slides wide */

    /* ---- where that takes it ---- */
    k->pos.x += (sinf(k->yaw) * k->speed + cosf(k->yaw) * k->vlat) * dt; k->pos.z += (cosf(k->yaw) * k->speed - sinf(k->yaw) * k->vlat) * dt;
    if (g_map->props == PR_GEAR && !k->air && k->fall <= 0) for (int n = 0; n < g_map->nput; n++) if (g_map->put[n].m == TM_cogfloor) { const float x = k->pos.x - g_map->put[n].x * .1f, z = k->pos.z - g_map->put[n].z * .1f; if (x * x + z * z < 11.4f * 11.4f && fabsf(sg[k->seg].c.y - k->pos.y) < 3) { k->pos.x += z * COG_W * dt; k->pos.z -= x * COG_W * dt; } }      /* a cog in the road carries you round with it */
    if (g_map->props == PR_RIDGE && sg[k->seg].kind == K_BRIDGE && k->fall <= 0) { const Vec3 R = sg[k->seg].r; const float g = gust(g_racetime) * 3.0f; k->pos.x += R.x * g * dt; k->pos.z += R.z * g * dt; }      /* the wind on the rope bridge, from the left */
    if (g_map->props == PR_QUARRY && sg[k->seg].kind == K_BRIDGE && !k->air && k->fall <= 0) { k->pos.x += fwd.x * BELT * dt; k->pos.z += fwd.z * BELT * dt; }      /* the belt carries it up */
    k->seg = track_query(k->pos, k->seg, &lat, &prog, &surfy, &fwd, &rgt, &wid); edges(k, &lat, wid, rgt, surfy); surfy = floor_y(k->pos.x, k->pos.z, k->seg, lat, wid, surfy + (0));
    const Seg *S = &sg[k->seg]; const float roady = S->c.y, liq = liquid_at(k->pos.x, k->pos.z); kart_height(k, surfy, dt);
    if (!k->air && fabsf(lat) < wid && S->kind != K_GAP) k->safe = k->seg;
    if (!battle_on()) { const int open = S->kind == K_GROUND && S->et[lat > 0] == E_OPEN; if (k->pos.y < liq + (surfy < liq - .8f ? RIDE_H + .05f : -.75f)) go_under(k, liq); else if (k->pos.y < roady - (S->kind == K_GAP ? 11 : 2.4f) && !(open && !k->air)) go_under(k, liq); }
    k->pitch = fwd.y * 1.2f; if (fabsf(lat) > 70.0f || fmaxf(fabsf(k->pos.x), fabsf(k->pos.z)) > TWORLD - 4) go_under(k, liq);

    float want_lean = -turn * 0.10f - k->vlat * 0.02f; k->lean += (want_lean - k->lean) * 8.0f * dt; s_vlean[me] += (want_lean - s_vlean[me]) * 8.0f * dt;
    k->wheel_spin += k->speed * dt / 0.184f; if (k->wheel_spin > 3 * TPI) k->wheel_spin -= 3 * TPI; if (k->wheel_spin < -3 * TPI) k->wheel_spin += 3 * TPI;
    float want_steer = k->drifting ? k->drift_dir * 0.55f : steer * 0.45f; k->vis_steer += (want_steer - k->vis_steer) * 12.0f * dt;

    /* ---- laps ---- */
    lap_count(k, prog);
}

static SMALL void karts_collide(void) {
    for (int a = 0; a < g_nk; a++)
        for (int b = a + 1; b < g_nk; b++) {
            float dx = kart[b].pos.x - kart[a].pos.x;
            float dz = kart[b].pos.z - kart[a].pos.z;
            float d2 = dx * dx + dz * dz;
            const float rad = 1.7f;
            if (d2 < rad * rad && d2 > 1e-4f) {
                if (fabsf(kart[a].pos.y - kart[b].pos.y) > 1.5f || kart[a].fall > 0 || kart[b].fall > 0 || kart[a].train != 0 || kart[b].train != 0) continue; float d = sqrtf(d2), push = (rad - d) * 0.5f;
                float nx = dx / d, nz = dz / d;
                kart[a].pos.x -= nx * push; kart[a].pos.z -= nz * push;
                kart[b].pos.x += nx * push; kart[b].pos.z += nz * push;
                float s = (kart[a].speed - kart[b].speed) * 0.25f; const float wa = DR(&kart[a])->kg, wb = DR(&kart[b])->kg, sh = 2 * wb / (wa + wb);
                if (a == 0) { static float t[NKART]; const float w = kart[0].vlat - kart[b].vlat, how = fabsf(s) * .18f + fabsf(w) * .03f + push * 2.5f; if (s_clock - t[b] > .7f) snd_at(S_BUMP, mote_clampf(.25f + how, 0, 1), 1.5f - 2 * how, 0); t[b] = s_clock; }      /* yours: a new touch is heard, leaning on each other is not */
                kart[a].speed -= s * sh; kart[b].speed += s * (2 - sh); { float kick = 1.6f; kart[a].vlat -= (nx * cosf(kart[a].yaw) - nz * sinf(kart[a].yaw)) * kick * sh; kart[b].vlat += (nx * cosf(kart[b].yaw) - nz * sinf(kart[b].yaw)) * kick * (2 - sh); }
            }
        }
}

/* solid tree trunks — bump the kart out and scrub its speed (no pass-through) */
static SMALL void scenery_collide(void) {
    const float rr = 1.15f;        /* trunk radius + kart radius */
    for (int t = 0; t < n_tree; t++) {
        for (int k = 0; k < g_nk; k++) { if (kart[k].train != 0) continue;
            float dx = kart[k].pos.x - tree[t].pos.x, dz = kart[k].pos.z - tree[t].pos.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < rr * rr && d2 > 1e-4f && fabsf(kart[k].pos.y - tree[t].pos.y) < 2.5f) {
                float d = sqrtf(d2), nx = dx / d, nz = dz / d;
                kart[k].pos.x = tree[t].pos.x + nx * rr;   /* push out to the trunk surface */
                kart[k].pos.z = tree[t].pos.z + nz * rr;
                kart[k].speed *= 0.30f;                     /* solid bump: kill momentum */
                kart[k].vlat  *= 0.30f;
                if (kart[k].is_player) { mote->rumble(0.5f, 110); wall_heard(&kart[k], 3); }
            }
        }
    }
}

static SMALL void houses_collide(void) {     /* a road may pass over the top of them; the mill, lodge or the two legs of the rock arch in the middle, and the stand by the line, are solid too */
    for (int h = 0; h < s_nthing; h++) { Vec3 c; float r; if (!solid_at(h, &c, &r)) continue; r += 0.6f; for (int k = 0; k < g_nk; k++) { if (kart[k].train != 0) continue;
        float dx = kart[k].pos.x - c.x, dz = kart[k].pos.z - c.z, d2 = dx * dx + dz * dz;
        if (d2 < r * r && d2 > 1e-4f && kart[k].pos.y < s_thing[h].p.y + s_thing[h].m->chunks[0].bound_r * s_thing[h].s) { float d = sqrtf(d2); kart[k].pos.x = c.x + dx / d * r; kart[k].pos.z = c.z + dz / d * r; if (battle_on()) { glance(&kart[k], -dx / d, -dz / d); continue; } kart[k].speed *= 0.30f; kart[k].vlat *= 0.30f; if (kart[k].is_player) { mote->rumble(0.5f, 110); wall_heard(&kart[k], 3); } }
    } }
}

#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "heard.inc"
#pragma GCC pop_options
static SMALL void hazards_hit(void) { Haz h; for (int n = 0; n < 8 && hazard(n, g_racetime, &h); n++) if (h.on) for (int k = 0; k < (g_link ? 1 : g_nk); k++) { Vec3 d = v3_sub(kart[k].pos, h.p); if (d.x * d.x + d.z * d.z < h.r * h.r && fabsf(d.y) < 2.2f && kart[k].fall <= 0) { if (g_map->props == PR_DESERT) { Kart *K = &kart[k]; if (K->air || K->ihit > 0 || mighty(K)) continue; K->vy = 8.5f; K->air = 1; K->airt = .1f; K->pos.y += .1f; K->speed *= .72f; K->ihit = 1.2f; K->tricked = 1; K->trick = TRICK_T; K->tdir = 1; if (K->is_player) { snd(S_BIGBOOST, .8f); snd(S_TRICK, 1); mote->rumble(.5f, 200); note("CAUGHT IN A WHIRLWIND", ""); } continue; } if (mighty(&kart[k])) continue; spin_out(&kart[k]); kart[k].vlat += (d.x * cosf(kart[k].yaw) - d.z * sinf(kart[k].yaw)) * 1.5f; } } }
/* laps and part laps driven. Before the line is first crossed a kart is at 0.97 of a lap it has not begun: the original counted that as a lead, so whoever
 * crossed first dropped to last for a moment. */
static float race_pos(const Kart *k) { return k->lap + k->prog - (k->lap == 0 && !k->half && k->prog > 0.75f ? 1.0f : 0.0f); }
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "battle.inc"
#pragma GCC pop_options
static SMALL void update_places(void) {
    if (battle_on()) { battle_places(); return; }
    for (int a = 0; a < g_nk; a++) {
        int p = 1;
        float sa = race_pos(&kart[a]);
        for (int b = 0; b < g_nk; b++)
            if (b != a && race_pos(&kart[b]) > sa) p++;
        kart[a].place = p;
    }
}

/* ===================================================================== */
/*  Camera                                                               */
/* ===================================================================== */
/* what moves without touching the play: dust, marks, sizes, the windmill */
static SMALL void show_run(float dt) {
    s_wind += dt * 0.7f; s_flow += dt * 4; for (int i = 0; i < NBOX; i++) s_boxs[i] = box[i].active ? fminf(1, s_boxs[i] + dt * 4) : 0.05f; parts_run(dt); marks_run(dt); for (int i = 0; i < g_nk; i++) kart_fx(&kart[i], dt);
}
static void show_reset(void) { memset(s_part, 0, sizeof s_part); memset(s_mark, 0, sizeof s_mark); memset(s_mon, 0, sizeof s_mon); }

static float s_spun, s_slope;
static SMALL void cam_out(Vec3 *want) {                                /* never inside a snowman or a stall */
    if (ARENA) for (int n = 0; n < s_nthing; n++) { Vec3 c; float q; if (!solid_at(n, &c, &q)) continue; q += arena_r(c) < 1 ? 2.2f : q < 1 ? 1.8f : .9f; const float dx = want->x - c.x, dz = want->z - c.z, d = sqrtf(dx * dx + dz * dz); if (d < q && d > .05f) { want->x = c.x + dx / d * q; want->z = c.z + dz / d * q; } }
}
static SMALL void camera_want(float yaw, Vec3 *want, Vec3 *wtgt) {
#ifdef MOTE_HOST
    if (getenv("MK_LOOK")) yaw += atof(getenv("MK_LOOK"));      /* look aside, to see what stands there */
#endif
   
    Kart *k = &kart[0];
    Vec3 dir = v3(sinf(yaw), 0, cosf(yaw));
    float sp = fabsf(k->speed);
    float back = 3.9f + sp * 0.025f + (k->train != 0) * 1.3f;     /* closer; pulls back only slightly at speed */
    float high = 3.0f + sp * 0.04f;      /* sit higher to see the road ahead          */
    *want = v3_sub(k->pos, v3_scale(dir, back)); const float y = k->fall > 0 ? fmaxf(k->pos.y, sg[k->seg].c.y - 1) : k->pos.y;
    want->y = y + high - s_slope * back * 0.55f;
    *wtgt = v3_add(k->pos, v3_scale(dir, 11.0f)); wtgt->y = y + 0.7f + s_slope * 9.0f;      /* looks along the slope of the road, so climbs and drops can be read */
    float lat, pg, sy, w; Vec3 f, r; int i = track_query(*want, k->seg, &lat, &pg, &sy, &f, &r, &w); const Seg *S = &sg[i]; const int e = lat > 0, t = S->kind == K_TUNNEL ? E_WALL : S->kind == K_BRIDGE ? E_NONE : S->et[e];
    const float in = S->kind == K_TUNNEL ? .75f : .2f; if (t == E_WALL && fabsf(lat) > w - in && fabsf(lat) < w + 9) { float b = (fabsf(lat) - w + in) * (e ? 1 : -1); want->x -= r.x * b; want->z -= r.z * b; lat -= b; } if (S->kind == K_TUNNEL) want->y = fminf(want->y, sy + 5.75f - 2 * fabsf(lat) / (w + .3f));      /* always below the vault, clear of its sides */ else want->y = fmaxf(want->y, floor_y(want->x, want->z, i, lat, w, sy) + 1.5f);
    if (g_map->sea > -90) want->y = fmaxf(want->y, g_map->sea + 1);      /* never under water */
    cam_out(want);
    if (ARENA) for (int n = 0; n < s_nthing; n++) {               /* nothing between the camera and the kart: comes nearer and looks over */
        Vec3 c; float q; if (!solid_at(n, &c, &q)) continue; q -= .1f; const float dx = want->x - k->pos.x, dz = want->z - k->pos.z, l = sqrtf(dx * dx + dz * dz); if (l < .5f) continue; const float ux = dx / l, uz = dz / l, ex = c.x - k->pos.x, ez = c.z - k->pos.z, t = ex * ux + ez * uz, off = fabsf(ex * uz - ez * ux);
        if (t <= 0 || off >= q) continue; const float in = t - sqrtf(q * q - off * off) - .3f; if (in >= l) continue; const float m = fmaxf(in, 1.7f); want->x = k->pos.x + ux * m; want->z = k->pos.z + uz * m; want->y += (l - m) * .55f;
    }
    cam_out(want);
    if (g_map->props == PR_ROOF) { const Seg *B = &sg[cp_seg(9.5f)]; const Vec3 d = v3_sub(*want, B->c); const float a = d.x * B->f.x + d.z * B->f.z, l = d.x * B->r.x + d.z * B->r.z; if (fabsf(a) < 9 && fabsf(l) < 13) { const float q = mote_clampf((9 - fabsf(a)) / 4, 0, 1), b = (l - mote_clampf(l, -4.2f, 4.2f)) * q; want->x -= B->r.x * b; want->z -= B->r.z * b; if (want->y > B->c.y + 5.8f) want->y += (B->c.y + 5.8f - want->y) * q; } }      /* through the middle of the hole in the billboard, never close by its edge */
}
static float slope_ahead(void) { const Kart *k = &kart[0]; int a = k->seg, b = seg_go(a, 5, 0); if (sg[b].kind == K_GAP || sg[a].kind == K_GAP) return k->air ? -.10f : 0; return mote_clampf((sg[b].c.y - sg[a].c.y) / (flatd(sg[a].c, sg[b].c) + 1), -.34f, .34f); }
static void camera_jump(void) { s_slope = slope_ahead(); camera_want(cam_yaw, &cam_pos, &cam_tgt); }
static void camera_start(void) {          /* behind the kart and a little above, then down to its place during the count */
    cam_yaw = kart[0].yaw; s_slope = slope_ahead(); camera_want(cam_yaw, &cam_pos, &cam_tgt); Vec3 d = v3(sinf(cam_yaw), 0, cosf(cam_yaw)); cam_pos = v3_sub(cam_pos, v3_scale(d, 3.5f)); cam_pos.y += 2.6f;
}
static void paper(void) {                 /* coloured paper over the winners */
    for (int i = 0; i < 70; i++) { float a = cam_yaw + prnd() * 1.5f, r = 3.5f + frand() * 7; part(PT_PAPER, v3(kart[0].pos.x + sinf(a) * r + kart[0].speed * sinf(cam_yaw) * 0.5f, kart[0].pos.y + 2.8f + frand() * 3.5f, kart[0].pos.z + cosf(a) * r + kart[0].speed * cosf(cam_yaw) * 0.5f), v3(sinf(cam_yaw) * kart[0].speed + prnd() * 2, 1, cosf(cam_yaw) * kart[0].speed + prnd() * 2), 2.2f + frand(), 1, PAPER[i % 6], 0); }
}
static SMALL void camera_update(float dt) {
    /* in a spin the camera keeps looking down the road (the original's swung round and round with the kart) */
    Kart *k = &kart[0]; if (k->spin > 0 && battle_on()) {} else if (k->spin > 0) cam_yaw += angwrap(atan2f(sg[k->seg].f.x, sg[k->seg].f.z) - cam_yaw) * mote_clampf(3.0f * dt, 0, 1); else cam_yaw += angwrap(k->yaw - cam_yaw) * mote_clampf((s_spun > 0 ? 6.0f : 60.0f) * dt, 0, 1);
    if (k->spin > 0) s_spun = 0.5f; else if (s_spun > 0) s_spun -= dt;
    s_slope += (slope_ahead() - s_slope) * mote_clampf(2.2f * dt, 0, 1); Vec3 want, wtgt; camera_want(cam_yaw, &want, &wtgt);
    float s = 1.0f - expf((g_state == ST_COUNT ? -2.2f : -9.0f) * dt);
    cam_pos = v3_lerp(cam_pos, want, s); cam_out(&cam_pos);
    cam_tgt = v3_lerp(cam_tgt, wtgt, s);
}

/* ===================================================================== */
/*  Rendering                                                            */
/* ===================================================================== */
static void bg_sky(uint16_t *fb, int y0, int y1) { sky_paint(fb, y0, y1); ground_paint(fb, y0, y1); }

/* ===================================================================== */
/*  2P link plumbing                                                     */
/* ===================================================================== */
static void link_send1(uint8_t t) { uint8_t m[2] = {0xA5, t}; mote->link_send(m, 2); }
static void link_send_hello(void) {
    uint8_t m[6] = {0xA5, 'H', LINK_PROTO, (uint8_t)g_my_nonce, (uint8_t)(g_my_nonce >> 8), (uint8_t)g_driver};
    mote->link_send(m, 6);
}
static void link_send_state(void) {
    Kart *k = &kart[0];
    int16_t x = (int16_t)(k->pos.x * 128.0f), z = (int16_t)(k->pos.z * 128.0f);
    uint8_t flags = (uint8_t)((k->boost > 0 ? 1 : 0) | (k->drifting ? 2 : 0) | (k->drift_dir > 0 ? 4 : 0)
                            | (k->umb > 0 ? 8 : 0) | (k->sticky > 0 ? 16 : 0) | (k->foam > 0 ? 32 : 0)
                            | (k->item != ITEM_NONE ? 64 : 0) | (k->spin > 0 ? 128 : 0));
    uint8_t m[12] = {0xA5, 'P', (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)z, (uint8_t)(z >> 8),
                     (uint8_t)(int8_t)(angwrap(k->yaw) * 40.5845f),
                     (uint8_t)(int8_t)mote_clampf(k->speed * 5.0f, -127, 127),
                     (uint8_t)k->lap, (uint8_t)mote_clampf(k->prog * 255.0f, 0, 255), flags,
                     (uint8_t)((k->train != 0 ? 1 : 0) | (k->chilli > 0 ? 2 : 0) | (k->ice > 0 ? 4 : 0) | k->item << 4)};
    mote->link_send(m, 12);
}
static void link_send_finish(void) {
    uint8_t m[6] = {0xA5, 'F', (uint8_t)g_my_time_ms, (uint8_t)(g_my_time_ms >> 8),
                    (uint8_t)(g_my_time_ms >> 16), (uint8_t)(g_my_time_ms >> 24)};
    mote->link_send(m, 6);
}
static int g_link_over(void) { return g_link && g_link_result; }
static void battle_heard(const uint8_t *m);
static SMALL void link_handle(const uint8_t *m) {
    g_link_rx_age = 0;                        /* any message doubles as a keepalive */
    switch (m[1]) {
        case 'H': g_got_hello = 1; g_peer_driver = m[5] < NDRV ? m[5] : 1; g_peer_nonce = (uint16_t)(m[3] | (m[4] << 8)); break;
        case 'S': g_link_setup_map = m[2] & 31; g_mir2 = m[2] >> 6 & 1; g_bat2 = g_link_setup_map > 15; g_tie = !(m[2] & 32); g_link_started = 2; break;
        case 'P': {
            int16_t x = (int16_t)(m[2] | (m[3] << 8)), z = (int16_t)(m[4] | (m[5] << 8));
            rp_x = x / 128.0f; rp_z = z / 128.0f;
            rp_yaw = (int8_t)m[6] / 40.5845f; rp_speed = (int8_t)m[7] / 5.0f;
            rp_lap = m[8]; rp_prog = m[9]; rp_flags = m[10] | m[11] << 8;
        } break;
        case 'F': g_peer_time_ms = (uint32_t)m[2] | ((uint32_t)m[3] << 8)
                                 | ((uint32_t)m[4] << 16) | ((uint32_t)m[5] << 24);
            g_link_peerfin = 1;
            if (g_link_myfin && !g_link_result)
                g_link_result = g_my_time_ms == g_peer_time_ms ? 5 : g_my_time_ms < g_peer_time_ms ? 1 : 2;
            break;
        case 'Q': if (!g_link_result)          /* if I already finished, their bail = my win */
                      g_link_result = (g_link_myfin && !g_link_peerfin) ? 1 : 4;
            break;
        case 'B': { int i = m[2]; if (i < NBOX && box[i].active) { box[i].active = 0; box[i].respawn = 3.0f; } } break;
        case 'U': {                            /* peer used an item */
            items_heard(m);
        } break;
        case 'M': for (int i = 0; i < NBIRD; i++) if (s_bird[i].on && s_bird[i].owner == 0 && !s_bird[i].got) { s_bird[i].item = m[2]; s_bird[i].got = 1; break; } break;      /* what my magpie found */
        case 'X': items_gone(m[2], m[3]); break;
        case 'C': battle_heard(m); break;
    }
}
static SMALL void link_poll(void) {
    uint8_t chunk[64]; int n;
    while ((n = mote->link_recv(chunk, (int)sizeof chunk)) > 0)
        for (int i = 0; i < n; i++) {
            uint8_t b = chunk[i];
            if (g_lk_len == 0) { if (b == 0xA5) g_lk[g_lk_len++] = b; continue; }
            g_lk[g_lk_len++] = b;
            int t = g_lk[1];
            int want = t == 'P' ? 12 : t == 'U' ? 10 : t == 'F' ? 6 : t == 'H' ? 6 :
                       t == 'C' ? 9 : t == 'X' ? 4 : (t == 'S' || t == 'B' || t == 'M') ? 3 : t == 'Q' ? 2 : -1;
            if (want < 0) { g_lk_len = 0; continue; }        /* unknown type: resync */
            if (g_lk_len < want) continue;
            g_lk_len = 0; link_handle(g_lk);
        }
}
static void link_quit(void) {                    /* leave a link session back to the title */
    if (g_link) link_send1('Q');
    g_link = 0; g_nk = NKART; mote->link_stop();
    g_state = ST_TITLE; karts_reset(); show_reset();
}
/* place a linked kart on the fixed side-by-side grid (no random shuffle) */
static SMALL void link_place(Kart *k, int slot, int driver) {
    int gseg = grid_seg(slot);
    float lat = (slot % 2 ? 1.0f : -1.0f) * 2.0f;
    k->pos = track_point(gseg, lat); k->pos.y += RIDE_H;
    k->yaw = atan2f(sg[gseg].f.x, sg[gseg].f.z);
    k->speed = 0; k->vlat = 0; k->pitch = 0; k->lean = 0;
    k->seg = gseg; k->prog = sg[gseg].cum / t_total; k->lap = 0; k->place = slot + 1;
    k->driver = driver;
    k->half = 0; k->laptime = 0; k->drifting = 0; k->drift_dir = 0; k->drift_charge = 0; k->boost = 0;
    k->spin = k->ihit = k->umb = k->sticky = k->foam = k->shake = k->train = k->chilli = k->ice = k->horn = 0; k->left = 0;
    k->item = ITEM_NONE; k->item_cooldown = 0;
    k->wheel_spin = 0; k->vis_steer = 0; kart_ground(k, gseg);
}
static SMALL void link_race_reset(int authority) {
    g_authority = authority; g_nk = 2;
    int myslot = authority ? 0 : 1, pslot = authority ? 1 : 0;
    link_place(&kart[0], myslot, g_driver); kart[0].is_player = 1; kart[0].remote = 0;
    link_place(&kart[1], pslot, g_peer_driver); kart[1].is_player = 0; kart[1].remote = 1;
    rp_x = kart[1].pos.x; rp_z = kart[1].pos.z; rp_yaw = kart[1].yaw;
    rp_speed = 0; rp_lap = 0; rp_prog = (int)(kart[1].prog * 255.0f); rp_flags = 0;
    items_reset();               /* same deterministic box grid both units */
    g_racetime = 0; g_count = 3; g_timer = 0; g_state = ST_COUNT; g_msg_t = 0; g_gomsg = 0; g_racebest = g_newbest = 0; show_reset(); camera_start();
    g_link_myfin = g_link_peerfin = 0; g_link_result = 0; g_my_time_ms = g_peer_time_ms = 0;
    g_link_send_t = 0; g_link_rx_age = 0; if (g_bat2) battle_start();
#ifdef MOTE_HOST
    if (getenv("MOTE_MK_DBG")) {              /* confirm both units built the same track */
        uint32_t h = 2166136261u; const uint8_t *p = (const uint8_t *)sg;
        for (size_t i = 0; i < sizeof(Seg) * g_ns; i++) { h ^= p[i]; h *= 16777619u; }
        fprintf(stderr, "[MK] linked: authority=%d map=%d track_fnv=%08x\n",
                authority, g_map_sel, h);
    }
#endif
}
/* drive the peer's kart from its packets: lerp to target, then ride MY road */
static SMALL void remote_kart_update(Kart *k, float dt) {
    float kf = dt * 10.0f; if (kf > 1) kf = 1;    /* smoothing (k ~= dt*10) */
    k->pos.x += (rp_x - k->pos.x) * kf;
    k->pos.z += (rp_z - k->pos.z) * kf;
    k->yaw += angwrap(rp_yaw - k->yaw) * kf;
    k->speed = rp_speed;
    float lat, prog, surfy, wid; Vec3 fwd, rgt;
    k->seg = track_query(k->pos, k->seg, &lat, &prog, &surfy, &fwd, &rgt, &wid);
    { const float y = fmaxf(floor_y(k->pos.x, k->pos.z, k->seg, lat, wid, surfy), sg[k->seg].kind == K_GAP ? surfy : -900) + RIDE_H; k->pos.y += (y - k->pos.y) * (y > k->pos.y ? 1 : mote_clampf(7 * dt, 0, 1)); }      /* its height is not sent: it follows the road here, and eases down after an edge */
    k->pitch = fwd.y * 1.2f;
    k->lap = rp_lap; k->prog = prog;
    k->wheel_spin += k->speed * dt / 0.184f; if (k->wheel_spin > 3 * TPI) k->wheel_spin -= 3 * TPI;
    k->boost = (rp_flags & 1) ? 1.0f : 0.0f;
    k->drifting = (rp_flags & 2) ? 1 : 0;
    k->drift_dir = (rp_flags & 4) ? 1 : -1;
    /* item auras: arm the timer on the flag's rising edge, run it locally while
     * the flag holds (so star flash / mega scale / spin animate), drop on clear */
    if (rp_flags & 8)  { if (k->umb <= 0) k->umb = BROLLY_T; k->umb = fmaxf(k->umb - dt, 1.6f); } else k->umb = 0;
    k->sticky = rp_flags & 16 ? 1 : 0; k->foam = rp_flags & 32 ? 1 : 0; k->item = rp_flags >> 12 & 15;
    { const int a = rp_flags >> 8; if (a & 1) { if (k->train <= 0) train_go(k); k->train = .5f; } else k->train = 0; if (a & 2) { if (k->chilli <= 0) chilli_go(k); k->chilli = k->chilli < 1.3f ? 1.3f : k->chilli; } else k->chilli = 0; k->ice = a & 4 ? 1 : 0; if (k->horn > 0) k->horn -= dt; }
    if (rp_flags & 128){ if (k->spin   <= 0) k->spin   = 1.1f; k->yaw += 11.0f * dt; }
    else k->spin = 0;
    if (k->spin > 0) k->spin -= dt;
    k->drift_charge = k->drifting ? 1.0f : 0.0f;
    float want_steer = k->drifting ? k->drift_dir * 0.5f : 0.0f;
    k->vis_steer += (want_steer - k->vis_steer) * 12.0f * dt;
}

#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "cup.inc"
#pragma GCC pop_options
static void trial_start(void) { ghosts_load(); s_rec.n = 0; s_gk = kart[0]; }
/* ===================================================================== */
/*  Update                                                               */
/* ===================================================================== */
static SMALL void g_update(float dt) { s_frames++; snd_tick(dt);
    if (dt > 0.05f) dt = 0.05f;
    const MoteInput *in = mote->input();


    if (g_state == ST_TITLE) { snd_quiet();
        g_title_spin += dt; s_wind += dt * 0.7f; s_flow += dt * 4;
        if (g_help) {
            if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_A)) { g_help = 0; save_best(); }
            draw_title(); return;
        }
        const int left = mote_just_pressed(in, MOTE_BTN_LEFT), right = mote_just_pressed(in, MOTE_BTN_RIGHT), up = mote_just_pressed(in, MOTE_BTN_UP), down = mote_just_pressed(in, MOTE_BTN_DOWN), yes = mote_just_pressed(in, MOTE_BTN_A), back = mote_just_pressed(in, MOTE_BTN_B);
        if (g_pick) {                         /* who drives: the kart turns round, near the camera */
            g_pickt += dt; if (left || right) { g_driver = (g_driver + (right ? 1 : NDRV - 1)) % NDRV; g_pickt = 0; snd(S_MOVE, 1); karts_reset(); show_reset(); }
            kart[0].vis_steer = sinf(g_title_spin * 1.6f) * 0.35f; kart[0].wheel_spin += dt * 4;
            if (back) { g_pick = 0; if (!drv_open(g_driver)) { g_driver = g_drvwas; karts_reset(); show_reset(); } save_best(); draw_title(); return; }
            if (!drv_open(g_driver)) { draw_title(); return; }
            if (yes && g_mode != MODE_TWO) { g_pick = 0; save_best(); if (g_mode == MODE_CUP) gp_start(); else race_reset(); return; }
            draw_title();
            if (mote->abi_version >= 44 && ((yes && g_mode == MODE_TWO) || (g_mode == MODE_RACE && !mirrored() && mote_just_pressed(in, MOTE_BTN_LB)))) {  /* start 2P link */
                /* engine lobby: transport pick + connect + authority (2 beats 1) */
                int host = 0; if (g_mode != MODE_TWO) g_mir2 = g_bat2 = 0; save_best();
                MoteNetCfg cfg = { "MotoKart 2", LINK_PROTO, MOTE_NET_ALL };
                if (mote->net_lobby(&cfg, &host) == MOTE_NET_CONNECTED) {
                    g_my_nonce = (uint16_t)(host ? 2 : 1);
                    g_sent_hello = g_got_hello = g_link_started = 0; g_lk_len = 0; g_link_hello_t = 0;
                    g_link = 1; g_pick = 0; g_state = ST_LINK;
                }
            }
            return;
        }
        if (yes) snd(S_CHOOSE, 1); else if (back) snd_at(S_CHOOSE, .9f, -4, 0); else if (left || right || up || down) snd(S_MOVE, 1);
        if (g_page == PG_MENU) {
            if (up || down) { int q = 0; while (MENU[q] != g_mode) q++; g_mode = MENU[(q + (down ? 1 : NMODE - 1)) % NMODE]; } if (back) g_help = 1; if (yes) { g_page = g_mode == MODE_CUP ? PG_CUP : PG_MAP; if (g_mode == MODE_CUP) load_map(g_cup * 4, 1); else { if (g_mode == MODE_BATTLE || (g_mode == MODE_TWO && g_bat2)) load_map(16 + g_arena, 1); else if (g_map_sel > 15) load_map(s_keep.map & 15, 1); best_look(); } if (g_mode == MODE_BATTLE) g_difficulty = g_difficulty > 2 ? 2 : g_difficulty; }
        } else if (back) { g_page = PG_MENU; save_best(); if (g_map_sel > 15) load_map(s_keep.map, 1); }
        else if (g_page == PG_CUP) {
            if (left || right) { g_cup = (g_cup + (right ? 1 : NCUP - 1)) % NCUP; load_map(g_cup * 4, 1); } if (up || down) { g_difficulty = (g_difficulty + (down ? 1 : 3)) % 4; best_look(); } if (yes && cup_open(g_cup) && (g_difficulty < 3 || mirror_open())) { g_pick = 1; g_pickt = 0; g_drvwas = g_driver; }
        } else {
            if (left || right) load_map(g_map_sel > 15 ? 16 + (g_arena + (right ? 1 : 2)) % 3 : (g_map_sel + (right ? 1 : 15)) % 16, right ? 1 : -1); if ((up || down) && g_mode == MODE_RACE) { g_difficulty = (g_difficulty + (down ? 1 : 3)) % 4; best_look(); } if ((up || down) && g_mode == MODE_BATTLE) g_difficulty = (g_difficulty + (down ? 1 : 2)) % 3; if ((up || down) && g_mode == MODE_TWO) { const int o = ((g_bat2 ? 2 : g_mir2) + (down ? 1 : 2)) % 3, was = g_bat2; g_mir2 = o == 1; g_bat2 = o == 2; if (was != g_bat2) load_map(g_bat2 ? 16 + g_arena : s_keep.map, 1); best_look(); } if (yes && (!mirrored() || mirror_open())) { g_pick = 1; g_pickt = 0; g_drvwas = g_driver; }
        }
        /* idle-animate the showcased karts so the rig (spin + steering) is visible */
        for (int i = 0; i < NKART; i++) {
            kart[i].vis_steer = sinf(g_title_spin * 1.6f + i * 0.9f) * 0.42f;
            kart[i].wheel_spin += dt * 4.0f;
        }
        draw_title();
        return;
    }
    if (g_state == ST_TABLE) { g_tablet++; snd_quiet(); if (g_tablet > 20 && mote_just_pressed(in, MOTE_BTN_A)) { snd(S_CHOOSE, 1); if (++g_leg < 4) { load_map(g_cup * 4 + g_leg, 1); race_reset(); } else podium_start(); } if (g_state == ST_TABLE) draw_world(); return; }
    if (g_state == ST_PODIUM) {
        snd_quiet(); const float t0 = g_timer; g_timer += dt; if (gp_place() <= 3 && (int)(t0 / 1.6f) != (int)(g_timer / 1.6f)) paper(); show_run(dt); podium_draw_scene();
        if (g_timer > 1.5f && mote_just_pressed(in, MOTE_BTN_A)) { g_nk = NKART; g_state = ST_TITLE; g_page = PG_CUP; karts_reset(); show_reset(); } return;
    }

    if (g_state == ST_LINK) {                 /* handshake: swap nonces, higher = authority */
        g_link_hello_t -= dt;
        if (mote->link_status() != MOTE_LINK_CONNECTED) {
            g_sent_hello = g_got_hello = 0; g_lk_len = 0;   /* reconnect restarts handshake */
        } else {
            if (!g_sent_hello || g_link_hello_t <= 0) { link_send_hello(); g_sent_hello = 1; g_link_hello_t = 0.5f; }
            link_poll();
            if (g_got_hello && g_peer_nonce == g_my_nonce) {   /* 1-in-65536 tie: re-roll */
                g_my_nonce = (uint16_t)(mote->micros() * 2654435761u >> 8) ^ 0x5A5Au;
                g_got_hello = 0; link_send_hello();
            }
            if (g_link_started == 2) {                         /* peer rolled + sent the map */
                link_send_hello();
                load_map(g_link_setup_map, 1); link_race_reset(0);
                return;
            } else if (g_got_hello && g_my_nonce > g_peer_nonce) {   /* I'm the authority */
                link_send_hello();                             /* one final hello, then set up */
                g_tie = frand() < .5f; uint8_t m[3] = {0xA5, 'S', (uint8_t)(g_map_sel | (g_mir2 ? 64 : 0) | (g_tie ? 32 : 0))}; mote->link_send(m, 3);
                load_map(g_map_sel, 1); link_race_reset(1);
                return;
            }
        }
        g_title_spin += dt;
        for (int i = 0; i < NKART; i++) {
            kart[i].vis_steer = sinf(g_title_spin * 1.6f + i * 0.9f) * 0.42f;
            kart[i].wheel_spin += dt * 4.0f;
        }
        draw_title();
        snd_quiet();
        if (mote_just_pressed(in, MOTE_BTN_B)) link_quit();
        return;
    }

    /* linked upkeep (COUNT / RACE / FINISH): poll, keepalive, 15Hz state, end handling */
    if (g_link) {
        link_poll();
        g_link_rx_age += dt;
        if (mote->net_health() == MOTE_NET_LOST && !g_link_result) g_link_result = 3;   /* v45: engine-measured loss */
        g_link_send_t -= dt;
        if (g_link_send_t <= 0) { link_send_state(); g_link_send_t = 1.0f / 15.0f; }
        if ((g_link_result || g_state == ST_FINISH) && mote_just_pressed(in, MOTE_BTN_B)) {
            link_quit(); return;               /* B leaves once the race is over (still BRAKE mid-race) */
        }
    }

    static float s_early; if (g_state == ST_COUNT) { if (mote_pressed(in, MOTE_BTN_A)) s_early += dt; else s_early = 0;      /* how long A has been held: pressed in the last half second before GO, it pays a boost */
        if (g_timer == 0 && g_count == 3) snd(S_BELL, 1);
        g_timer += dt;
        if (g_timer >= 1.0f) {
            g_timer -= 1.0f; g_count--;
            if (g_count > 0) snd(S_BELL, 1);
            else { snd(S_HORN, 1); g_state = ST_RACE; g_gomsg = 0.9f; if (s_early > 0 && s_early < 0.55f && mote_pressed(in, MOTE_BTN_A)) { kart[0].boost = 1.0f; snd(S_BOOST, 1); mote->rumble(0.4f, 120); } if (!g_link) for (int i = 1; i < NKART; i++) if (frand() < .15f + .2f * level()) kart[i].boost = .7f; }      /* GO! means go: the original held every kart for one more second */
        }
        for (int i = 0; i < g_nk; i++) {
            if (g_link && kart[i].remote) remote_kart_update(&kart[i], dt);
            else kart_sim(&kart[i], dt, 1);
        }
        karts_collide();
        update_places();
        camera_update(dt); show_run(dt);
        race_heard(dt, 0);
        draw_world();
        return;
    }

    /* ST_RACE / ST_FINISH */
#ifdef MOTE_HOST
    { static int once; const char *e = getenv("MK_ITEM"); if (e && g_state == ST_RACE && g_racetime > 1.2f && kart[0].item == ITEM_NONE && !once) { kart[0].item = atoi(e); kart[0].left = 3; once = 1; }     /* test hooks: hold an item, start on a later lap, spin */
      static int two; e = getenv("MK_AT"); if (e && g_state == ST_RACE) { float x, z, y; if (sscanf(e, "%f %f %f", &x, &z, &y) == 3) { float bd = 1e9f; for (int q = 0; q < g_nall; q++) { float d = flatd(sg[q].c, v3(x, 0, z)); if (d < bd) { bd = d; kart[0].seg = q; } } kart[0].pos = v3(x, sg[kart[0].seg].c.y + .1f, z); kart[0].yaw = y; kart[0].speed = 0; } } e = getenv("MK_DONE"); if (e && g_state == ST_RACE && g_racetime > atof(e)) kart[0].lap = LAPS; e = getenv("MK_LAP"); if (e && g_state == ST_RACE && !two) { for (int i = 0; i < g_nk; i++) kart[i].lap = atoi(e); two = 1; } e = getenv("MK_SPIN"); if (e && g_state == ST_RACE && g_racetime > atof(e) && g_racetime < atof(e) + 0.05f) spin_out(&kart[0]); }
#endif
    g_racetime += dt;
    if (g_msg_t > 0) g_msg_t -= dt;
    if (g_gomsg > 0) g_gomsg -= dt;
    for (int i = 0; i < g_nk; i++) {
        if (g_link && kart[i].remote) remote_kart_update(&kart[i], dt);
        else kart_sim(&kart[i], dt, (battle_on() ? g_state == ST_FINISH : g_link && g_state == ST_FINISH && i == 0));
    }
    karts_collide();
    scenery_collide(); houses_collide(); hazards_hit();
    items_sim(dt);                     /* 2P too: see the link notes up top */
    update_places(); if (g_mode == MODE_TIME && !g_link) ghost_run(dt);
    camera_update(dt); show_run(dt);

    race_heard(dt, 1);

    if (battle_on()) {
        if (g_state == ST_RACE && (battle_run(dt) || g_link_over())) { g_state = ST_FINISH; g_timer = 0; g_fintime = g_racetime; g_finish_place = kart[0].place; mote->rumble(.5f, 200); const int won = g_batwin == 0; if (g_link && !g_link_result) g_link_result = won ? 1 : 2; if (!g_link && won && s_keep.spare < 252) s_keep.spare += 4; save_best(); snd(won ? S_CHEER : S_AWW, 1); if (won) paper(); }
        if (g_state == ST_FINISH) { g_timer += dt; if (g_link && g_batwin == 0 && (g_cupsay -= dt) <= 0 && g_timer < 4) link_send_cup(CUP_WON); if (!g_link && g_timer > 1) { if (mote_just_pressed(in, MOTE_BTN_A)) race_reset(); else if (mote_just_pressed(in, MOTE_BTN_B)) { g_state = ST_TITLE; g_page = PG_MAP; g_nk = NKART; karts_reset(); show_reset(); } } }
    } else if (chal_on()) {
        if (g_state == ST_RACE && chal_run(dt)) { g_state = ST_FINISH; g_finish_place = kart[0].place; g_timer = 0; g_fintime = g_racetime; mote->rumble(.5f, 200); save_best(); snd(g_chres ? S_CHEER : S_AWW, 1); if (g_chres) paper(); }
        if (g_state == ST_FINISH) { g_timer += dt; if (g_timer > 1 && !g_chres && mote_just_pressed(in, MOTE_BTN_A)) race_reset(); else if (g_timer > 1 && mote_just_pressed(in, g_chres ? MOTE_BTN_A : MOTE_BTN_B)) { g_state = ST_TITLE; g_page = PG_MAP; g_nk = NKART; karts_reset(); show_reset(); } }
    } else if (g_state == ST_RACE && kart[0].lap >= LAPS) {
        g_state = ST_FINISH; g_finish_place = kart[0].place; g_timer = 0; g_fintime = g_racetime;
        mote->rumble(0.6f, 300);
        save_best(); if (g_mode == MODE_TIME && !g_link) ghost_save(); if (g_mode == MODE_CUP && !g_link) gp_score();      /* written once, when the race is over */
        if (g_link && !g_link_myfin) {           /* 2P: report my finish time; lower time wins */
            g_link_myfin = 1;
            g_my_time_ms = (uint32_t)(g_racetime * 1000.0f);
            link_send_finish();
            if (g_link_peerfin && !g_link_result)
                g_link_result = g_my_time_ms == g_peer_time_ms ? 5 : g_my_time_ms < g_peer_time_ms ? 1 : 2;
        }
        { int won = g_link ? g_link_result ? g_link_result == 1 || g_link_result == 5 : 1 : g_finish_place <= 3; snd(won ? S_CHEER : S_AWW, 1); if (won) paper(); }
    }
    if (g_state == ST_FINISH && !chal_on() && !battle_on()) {
        g_timer += dt;
        /* SP: A continues. 2P: B returns to title (handled in the g_link upkeep block). */
        if (!g_link && g_timer > 1.0f && mote_just_pressed(in, MOTE_BTN_A)) { if (g_mode == MODE_CUP) { g_state = ST_TABLE; g_tablet = 0; } else { g_state = ST_TITLE; g_page = PG_MAP; g_nk = NKART; karts_reset(); show_reset(); } }   /* back on the grid for the title picture */
    }

    draw_world();
}

/* ===================================================================== */
/*  Overlay (HUD)                                                        */
/* ===================================================================== */
static void fmt_time(char *buf, float t) {
    int cs = (int)(t * 100.0f);
    int m = cs / 6000; cs %= 6000;
    int s = cs / 100; cs %= 100;
    buf[0] = '0' + (m % 10); buf[1] = ':';
    buf[2] = '0' + (s / 10); buf[3] = '0' + (s % 10); buf[4] = '.';
    buf[5] = '0' + (cs / 10); buf[6] = '0' + (cs % 10); buf[7] = 0;
}

static void mote_strcpy2(char *o, const char *a, const char *b) { while (*a) *o++ = *a++; while ((*o++ = *b++)) {} }
#pragma GCC push_options
#pragma GCC optimize ("Os")
#include "hud.inc"
#pragma GCC pop_options


static void g_overlay(uint16_t *fb) {
    if (s_fresh && g_state == ST_COUNT) return;
#ifdef MOTE_HOST
    { static int mt; int t = mote->scene_tri_count(); if (getenv("MK_DBG") && t > mt) { mt = t; fprintf(stderr, "model triangles %d state %d t %.1f\n", t, g_state, g_racetime); } }
    { static int gt, gv; if (getenv("MK_DBG") && (s_ngt > gt || s_ngv > gv)) { gt = s_ngt > gt ? s_ngt : gt; gv = s_ngv > gv ? s_ngv : gv; fprintf(stderr, "ground triangles %d corners %d things %d trees %d t %.1f\n", gt, gv, s_nthing, n_tree, g_racetime); } }
    ground_count();
#endif
    if (mirrored() && ((g_state == ST_TITLE && !g_pick && !g_help && g_page != PG_MENU) || g_state == ST_COUNT || g_state == ST_RACE || g_state == ST_FINISH)) for (int y = 0; y < 128; y++) { uint16_t *a = fb + y * 128, *b = a + 127; while (a < b) { const uint16_t t = *a; *a++ = *b; *b-- = t; } }      /* a mirrored circuit is the same circuit seen in a mirror; the steering is turned round to suit */
    if (g_state == ST_TITLE) { if (g_help) hud_help(fb); else if (g_pick) hud_pick(fb); else hud_title(fb); return; }
    if (g_state == ST_LINK)  { hud_link(fb); return; }
    if (g_state == ST_TABLE) { hud_table(fb); return; }
    if (g_state == ST_PODIUM) { hud_podium(fb); return; }
    hud_race(fb);
    if (g_state == ST_FINISH) hud_finish(fb);
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = {
        .max_tris = MAXTRIS,
        .depth          = 1,
        .max_billboards = 170,   /* trees, plants, signs, item boxes, puffs, flames */
        .max_shadows    = 48,
        .max_points     = 110,
        .max_discs      = 0,
        .max_lines      = 110,   /* lightning */
    },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
