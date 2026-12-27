/* What each thing sounds like: a few recipes laid over each other, some a moment later, some at another pitch (in semitones). The recipes are made by assets/make_sounds.py and open in the Studio's Audio tab.
 * The standalone Mote OS plays through the same generator (synth.inc). Your side rings (bells, wood, iron, a drum), the drowned rasp and gulp, and a hurt, a bump, a broken wall or a fall into the sea always sounds the same whoever caused it. */
#include "synth.inc"
#include "bell.sfx.h"
#include "ting.sfx.h"
#include "peg.sfx.h"
#include "tick.sfx.h"
#include "knock.sfx.h"
#include "thump.sfx.h"
#include "smack.sfx.h"
#include "crack.sfx.h"
#include "rubble.sfx.h"
#include "iron.sfx.h"
#include "iron2.sfx.h"
#include "chain.sfx.h"
#include "skin.sfx.h"
#include "swish.sfx.h"
#include "gust.sfx.h"
#include "splash.sfx.h"
#include "plop.sfx.h"
#include "drip.sfx.h"
#include "surf.sfx.h"
#include "creak.sfx.h"
#include "rustle.sfx.h"
#include "sprout.sfx.h"
#include "hum.sfx.h"
#include "fuse.sfx.h"
#include "blast.sfx.h"
#include "boom.sfx.h"
#include "snarl.sfx.h"
#include "claw.sfx.h"
#include "spit.sfx.h"
#include "gulp.sfx.h"
#include "gnash.sfx.h"
#include "groan.sfx.h"
#include "whale.sfx.h"
#include "whale2.sfx.h"
#include "stag.sfx.h"
#include "stone.sfx.h"
#include "manta.sfx.h"
#include "clack.sfx.h"
#include "land.sfx.h"
#include "quake.sfx.h"
#include "heave.sfx.h"
#include "slither.sfx.h"
#include "throb.sfx.h"
#include "ripple.sfx.h"
#include "breath.sfx.h"
#include "toll.sfx.h"
#include "toll2.sfx.h"
#include "toll3.sfx.h"
#include "pipe.sfx.h"
#include "blade.sfx.h"
#include "rattle.sfx.h"
#include "snap.sfx.h"
#include "netting.sfx.h"
#include "whistle.sfx.h"
#include "bellow.sfx.h"
#include "lap.sfx.h"
typedef struct { const MoteSfx *s; float v, at; int8_t semi; } Layer;
enum { S_MOVE, S_PICK, S_UNDO, S_NO, S_STEP, S_HARPOON, S_HOLD, S_ANCHOR, S_GUARD, S_DRUM, S_STARTLE, S_KNIFE, S_DRAG, S_GROW, S_THORNS, S_SONG, S_SLEEP, S_WIND, S_CARRY, S_BOOM, S_ROCKET, S_CLAW, S_BRUTE, S_SPIT, S_GNAW, S_LURE, S_HIT, S_HURT, S_DIE, S_BUMP, S_BLOCK, S_SPLASH, S_WAVE, S_RISE, S_HOOK, S_FREE, S_GIFT, S_WON, S_HEAL, S_ANGER, S_UNDER, S_WHALE, S_STAG, S_TORTOISE, S_MANTA, S_CRAB, S_LAND, S_TILT, S_SHAKE, S_SHED, S_RIPPLE, S_PINCH, S_SIGH, S_TOLL, S_PIPE, S_NET, S_BOMBS, S_BLADE, S_BONES, S_SNAP, S_BITE, S_LEADER, S_ROAR, S_STUCK, S_ABOARD, S_STAMP, S_LAP, NSND };
static const Layer SND[NSND][6] = {
    [S_MOVE] = {{ &tick_sfx, 0.53f, 0.00f, 0 }},
    [S_PICK] = {{ &peg_sfx, 0.47f, 0.00f, 7 }, { &peg_sfx, 0.47f, 0.06f, 12 }, { &tick_sfx, 0.34f, 0.00f, 0 }},
    [S_UNDO] = {{ &peg_sfx, 0.46f, 0.00f, 12 }, { &peg_sfx, 0.46f, 0.06f, 7 }},
    [S_NO] = {{ &knock_sfx, 0.48f, 0.00f, 2 }, { &knock_sfx, 0.48f, 0.10f, -2 }, { &tick_sfx, 0.24f, 0.00f, -6 }},
    [S_STEP] = {{ &knock_sfx, 0.33f, 0.00f, -2 }, { &tick_sfx, 0.26f, 0.00f, -6 }},
    [S_HARPOON] = {{ &swish_sfx, 0.76f, 0.00f, 3 }, { &chain_sfx, 0.35f, 0.05f, 0 }, { &knock_sfx, 0.69f, 0.16f, 2 }, { &smack_sfx, 0.48f, 0.16f, 0 }},
    [S_HOLD] = {{ &creak_sfx, 0.69f, 0.00f, 3 }, { &thump_sfx, 0.77f, 0.24f, 2 }, { &knock_sfx, 0.61f, 0.24f, 0 }},
    [S_ANCHOR] = {{ &swish_sfx, 0.70f, 0.00f, -5 }, { &iron_sfx, 0.35f, 0.13f, 0 }, { &iron2_sfx, 0.25f, 0.13f, 0 }, { &thump_sfx, 0.77f, 0.13f, 0 }},
    [S_GUARD] = {{ &iron_sfx, 0.53f, 0.00f, 5 }, { &iron2_sfx, 0.32f, 0.00f, 5 }, { &bell_sfx, 0.43f, 0.09f, 7 }, { &bell_sfx, 0.43f, 0.18f, 12 }},
    [S_DRUM] = {{ &skin_sfx, 0.87f, 0.00f, 5 }, { &smack_sfx, 0.87f, 0.00f, 4 }, { &skin_sfx, 0.87f, 0.17f, 5 }, { &smack_sfx, 0.77f, 0.17f, 4 }, { &skin_sfx, 0.98f, 0.34f, 0 }, { &smack_sfx, 0.98f, 0.34f, 0 }},
    [S_STARTLE] = {{ &skin_sfx, 0.44f, 0.00f, 9 }, { &smack_sfx, 0.44f, 0.00f, 9 }, { &skin_sfx, 0.52f, 0.08f, 9 }, { &skin_sfx, 0.59f, 0.16f, 9 }, { &smack_sfx, 0.59f, 0.16f, 9 }, { &iron2_sfx, 0.37f, 0.24f, 7 }},
    [S_KNIFE] = {{ &swish_sfx, 0.72f, 0.00f, 8 }, { &claw_sfx, 0.72f, 0.05f, 4 }, { &drip_sfx, 0.45f, 0.14f, 0 }},
    [S_DRAG] = {{ &gulp_sfx, 0.61f, 0.00f, 0 }, { &splash_sfx, 0.76f, 0.08f, -2 }, { &drip_sfx, 0.38f, 0.34f, 0 }, { &drip_sfx, 0.38f, 0.46f, 5 }},
    [S_GROW] = {{ &sprout_sfx, 0.40f, 0.00f, 0 }, { &rustle_sfx, 0.40f, 0.03f, 0 }, { &sprout_sfx, 0.40f, 0.12f, 7 }, { &knock_sfx, 0.40f, 0.22f, 3 }},
    [S_THORNS] = {{ &rustle_sfx, 0.53f, 0.00f, 3 }, { &crack_sfx, 0.68f, 0.05f, 3 }, { &crack_sfx, 0.60f, 0.12f, 7 }, { &crack_sfx, 0.53f, 0.18f, 10 }},
    [S_SONG] = {{ &hum_sfx, 0.45f, 0.00f, -4 }, { &hum_sfx, 0.39f, 0.22f, 0 }, { &hum_sfx, 0.39f, 0.44f, 3 }, { &bell_sfx, 0.19f, 0.44f, 12 }},
    [S_SLEEP] = {{ &bell_sfx, 0.47f, 0.00f, 19 }, { &bell_sfx, 0.47f, 0.18f, 15 }, { &bell_sfx, 0.47f, 0.36f, 12 }, { &bell_sfx, 0.51f, 0.56f, 7 }},
    [S_WIND] = {{ &gust_sfx, 0.80f, 0.00f, 0 }, { &swish_sfx, 0.46f, 0.12f, 2 }},
    [S_CARRY] = {{ &swish_sfx, 0.74f, 0.00f, -3 }, { &swish_sfx, 0.74f, 0.13f, 2 }, { &swish_sfx, 0.74f, 0.26f, 6 }, { &knock_sfx, 0.56f, 0.38f, 0 }},
    [S_BOOM] = {{ &blast_sfx, 0.89f, 0.00f, 3 }, { &boom_sfx, 0.44f, 0.00f, 3 }, { &rubble_sfx, 0.52f, 0.16f, 0 }},
    [S_ROCKET] = {{ &fuse_sfx, 0.47f, 0.00f, 0 }, { &blast_sfx, 0.65f, 0.13f, 5 }, { &swish_sfx, 0.84f, 0.13f, 7 }, { &thump_sfx, 0.75f, 0.42f, 0 }},
    [S_CLAW] = {{ &snarl_sfx, 0.63f, 0.00f, 5 }, { &claw_sfx, 1.05f, 0.10f, 0 }},
    [S_BRUTE] = {{ &snarl_sfx, 0.91f, 0.00f, 0 }, { &smack_sfx, 0.68f, 0.16f, -6 }, { &thump_sfx, 0.68f, 0.16f, 3 }, { &smack_sfx, 0.79f, 0.28f, -6 }, { &thump_sfx, 0.68f, 0.28f, 3 }},
    [S_SPIT] = {{ &gulp_sfx, 0.42f, 0.00f, 5 }, { &spit_sfx, 0.60f, 0.10f, 0 }},
    [S_GNAW] = {{ &gnash_sfx, 0.58f, 0.00f, 0 }, { &gnash_sfx, 0.58f, 0.09f, 3 }, { &gnash_sfx, 0.58f, 0.18f, 0 }, { &snarl_sfx, 0.26f, 0.00f, 7 }},
    [S_LURE] = {{ &chain_sfx, 0.38f, 0.00f, -5 }, { &swish_sfx, 0.51f, 0.00f, -3 }, { &gulp_sfx, 0.51f, 0.14f, 0 }},
    [S_HIT] = {{ &thump_sfx, 0.73f, 0.00f, 7 }, { &smack_sfx, 1.35f, 0.00f, 0 }, { &crack_sfx, 0.52f, 0.00f, 5 }},
    [S_HURT] = {{ &thump_sfx, 0.90f, 0.00f, 4 }, { &smack_sfx, 1.42f, 0.00f, -3 }, { &peg_sfx, 1.03f, 0.05f, 0 }, { &peg_sfx, 1.03f, 0.14f, -4 }},
    [S_DIE] = {{ &groan_sfx, 1.14f, 0.00f, 0 }, { &drip_sfx, 0.57f, 0.20f, -5 }, { &drip_sfx, 0.57f, 0.30f, 0 }},
    [S_BUMP] = {{ &knock_sfx, 0.73f, 0.00f, 0 }, { &thump_sfx, 0.44f, 0.00f, 7 }, { &smack_sfx, 0.51f, 0.00f, -5 }},
    [S_BLOCK] = {{ &crack_sfx, 0.81f, 0.00f, 0 }, { &knock_sfx, 0.72f, 0.00f, -3 }, { &rubble_sfx, 0.36f, 0.05f, 0 }},
    [S_SPLASH] = {{ &plop_sfx, 0.55f, 0.00f, 0 }, { &splash_sfx, 0.95f, 0.05f, 0 }, { &drip_sfx, 0.32f, 0.30f, 0 }, { &drip_sfx, 0.32f, 0.41f, 4 }},
    [S_WAVE] = {{ &surf_sfx, 1.17f, 0.00f, 0 }, { &splash_sfx, 0.54f, 0.60f, -3 }},
    [S_RISE] = {{ &plop_sfx, 0.85f, 0.00f, -3 }, { &drip_sfx, 0.71f, 0.08f, 0 }, { &drip_sfx, 0.71f, 0.16f, 4 }, { &snarl_sfx, 0.64f, 0.20f, 5 }},
    [S_HOOK] = {{ &creak_sfx, 1.07f, 0.00f, 0 }, { &iron_sfx, 0.59f, 0.26f, 0 }, { &iron2_sfx, 0.37f, 0.26f, 0 }, { &knock_sfx, 0.96f, 0.26f, -3 }},
    [S_FREE] = {{ &iron_sfx, 0.52f, 0.00f, 0 }, { &bell_sfx, 0.62f, 0.12f, 0 }, { &bell_sfx, 0.62f, 0.22f, 7 }, { &bell_sfx, 0.73f, 0.32f, 12 }, { &ting_sfx, 0.31f, 0.32f, 12 }, { &bell_sfx, 0.62f, 0.42f, 15 }},
    [S_GIFT] = {{ &bell_sfx, 0.47f, 0.00f, 12 }, { &bell_sfx, 0.47f, 0.09f, 15 }, { &bell_sfx, 0.52f, 0.18f, 19 }, { &ting_sfx, 0.26f, 0.18f, 19 }},
    [S_WON] = {{ &bell_sfx, 0.66f, 0.00f, 0 }, { &bell_sfx, 0.66f, 0.14f, 3 }, { &bell_sfx, 0.66f, 0.28f, 7 }, { &bell_sfx, 0.77f, 0.42f, 12 }, { &ting_sfx, 0.33f, 0.42f, 12 }, { &bell_sfx, 0.66f, 0.42f, 7 }},
    [S_HEAL] = {{ &bell_sfx, 0.37f, 0.00f, 7 }, { &bell_sfx, 0.37f, 0.07f, 12 }},
    [S_ANGER] = {{ &thump_sfx, 0.76f, 0.00f, 2 }, { &smack_sfx, 0.38f, 0.00f, -9 }, { &thump_sfx, 0.67f, 0.16f, -1 }, { &smack_sfx, 0.33f, 0.16f, -11 }, { &stone_sfx, 0.33f, 0.05f, 7 }},
    [S_UNDER] = {{ &land_sfx, 1.32f, 0.00f, 9 }, { &quake_sfx, 1.32f, 0.10f, 4 }, { &drip_sfx, 1.15f, 0.80f, -7 }, { &drip_sfx, 1.15f, 0.95f, -3 }, { &drip_sfx, 1.15f, 1.10f, 0 }},
    [S_WHALE] = {{ &whale_sfx, 0.79f, 0.00f, 0 }, { &whale2_sfx, 0.44f, 0.05f, 0 }},
    [S_STAG] = {{ &stag_sfx, 0.94f, 0.00f, 0 }, { &gust_sfx, 0.38f, 0.05f, 0 }},
    [S_TORTOISE] = {{ &stone_sfx, 1.47f, 0.00f, 0 }, { &quake_sfx, 0.86f, 0.00f, 3 }},
    [S_MANTA] = {{ &manta_sfx, 0.42f, 0.00f, 0 }, { &manta_sfx, 0.27f, 0.16f, 7 }},
    [S_CRAB] = {{ &clack_sfx, 0.85f, 0.00f, 0 }, { &clack_sfx, 0.85f, 0.09f, 0 }, { &clack_sfx, 0.85f, 0.18f, 3 }, { &quake_sfx, 0.47f, 0.00f, 5 }},
    [S_LAND] = {{ &land_sfx, 0.83f, 0.00f, 0 }, { &land_sfx, 0.83f, 0.10f, 12 }, { &land_sfx, 0.62f, 0.20f, 19 }, { &quake_sfx, 0.73f, 0.00f, 3 }},
    [S_TILT] = {{ &heave_sfx, 0.90f, 0.00f, 0 }, { &slither_sfx, 0.50f, 0.18f, 0 }, { &creak_sfx, 0.45f, 0.30f, -5 }},
    [S_SHAKE] = {{ &throb_sfx, 0.80f, 0.00f, 3 }, { &throb_sfx, 0.80f, 0.13f, 0 }, { &throb_sfx, 0.80f, 0.26f, 3 }, { &rubble_sfx, 0.40f, 0.08f, 0 }},
    [S_SHED] = {{ &heave_sfx, 0.60f, 0.00f, 3 }, { &crack_sfx, 0.60f, 0.14f, -4 }, { &rubble_sfx, 0.60f, 0.22f, 0 }, { &throb_sfx, 0.70f, 0.34f, 0 }},
    [S_RIPPLE] = {{ &ripple_sfx, 0.80f, 0.00f, 0 }, { &ripple_sfx, 0.80f, 0.16f, 4 }, { &slither_sfx, 0.40f, 0.10f, 3 }},
    [S_PINCH] = {{ &snap_sfx, 0.90f, 0.00f, -3 }, { &snap_sfx, 1.00f, 0.12f, -3 }, { &swish_sfx, 0.60f, 0.00f, -6 }, { &throb_sfx, 0.90f, 0.26f, 2 }},
    [S_SIGH] = {{ &breath_sfx, 2.20f, 0.00f, 0 }},
    [S_TOLL] = {{ &toll_sfx, 0.80f, 0.00f, 0 }, { &toll2_sfx, 0.40f, 0.00f, 0 }, { &toll3_sfx, 0.30f, 0.00f, 0 }, { &throb_sfx, 0.50f, 0.00f, 0 }},
    [S_PIPE] = {{ &pipe_sfx, 0.40f, 0.00f, 0 }, { &pipe_sfx, 0.40f, 0.20f, 3 }, { &pipe_sfx, 0.40f, 0.40f, -2 }},
    [S_NET] = {{ &swish_sfx, 0.60f, 0.00f, -2 }, { &netting_sfx, 0.75f, 0.06f, 0 }, { &thump_sfx, 0.45f, 0.24f, 3 }},
    [S_BOMBS] = {{ &whistle_sfx, 0.32f, 0.00f, 0 }, { &blast_sfx, 0.75f, 0.36f, 0 }, { &boom_sfx, 0.45f, 0.36f, 0 }, { &rubble_sfx, 0.35f, 0.50f, 0 }},
    [S_BLADE] = {{ &blade_sfx, 0.60f, 0.00f, 0 }, { &blade_sfx, 0.50f, 0.12f, 5 }, { &smack_sfx, 0.70f, 0.14f, 0 }},
    [S_BONES] = {{ &rattle_sfx, 0.60f, 0.00f, 0 }, { &claw_sfx, 0.70f, 0.10f, 2 }, { &knock_sfx, 0.40f, 0.10f, 7 }},
    [S_SNAP] = {{ &snarl_sfx, 0.40f, 0.00f, 7 }, { &snap_sfx, 0.90f, 0.10f, 0 }, { &knock_sfx, 0.60f, 0.10f, -4 }},
    [S_BITE] = {{ &gulp_sfx, 0.40f, 0.00f, 7 }, { &snap_sfx, 0.80f, 0.09f, 5 }, { &smack_sfx, 0.60f, 0.10f, 3 }},
    [S_LEADER] = {{ &bellow_sfx, 0.80f, 0.00f, 3 }, { &iron_sfx, 0.35f, 0.20f, -7 }, { &smack_sfx, 0.80f, 0.22f, -4 }, { &thump_sfx, 0.70f, 0.22f, 0 }},
    [S_ROAR] = {{ &bellow_sfx, 0.72f, 0.00f, 0 }, { &bellow_sfx, 0.45f, 0.10f, -5 }, { &toll_sfx, 0.50f, 0.30f, -2 }, { &throb_sfx, 0.80f, 0.30f, 0 }},
    [S_STUCK] = {{ &netting_sfx, 0.50f, 0.00f, 3 }, { &knock_sfx, 0.40f, 0.10f, -3 }},
    [S_ABOARD] = {{ &knock_sfx, 0.50f, 0.00f, 3 }, { &knock_sfx, 0.50f, 0.10f, 0 }, { &bell_sfx, 0.42f, 0.18f, 7 }, { &bell_sfx, 0.42f, 0.28f, 12 }},
    [S_STAMP] = {{ &thump_sfx, 0.80f, 0.00f, 0 }, { &plop_sfx, 0.50f, 0.05f, -5 }},
    [S_LAP] = {{ &lap_sfx, 1.60f, 0.00f, 0 }},
};
static struct { const MoteSfx *s; float v, t; int8_t semi; } s_wait[24];                         /* layers whose moment has not come */
static float semis(int n) { return powf(2, n / 12.0f); }
static void sfx(int id, float v) {
    static float at[NSND]; if (at[id] > 0 && s_time - at[id] < .05f && s_time >= at[id]) return; at[id] = s_time;      /* three bumps in one moment are one bump, not three times as loud */
    for (int i = 0; i < 6 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { syn_play(l->s, l->v * v, semis(l->semi)); continue; } for (int j = 0; j < 24; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; s_wait[j].semi = l->semi; break; } }
}
static void sfx_tick(float dt) { for (int j = 0; j < 24; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { syn_play(s_wait[j].s, s_wait[j].v, semis(s_wait[j].semi)); s_wait[j].s = 0; } }
