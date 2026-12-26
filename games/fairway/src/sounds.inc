/* What each thing sounds like: one to four recipes (assets/<name>.sfx) laid over each other, some a moment later. Short and unpitched for what repeats; notes only for a hole well played. */
#include "synth.inc"
#include "tick.sfx.h"
#include "crack.sfx.h"
#include "knock.sfx.h"
#include "chip.sfx.h"
#include "tock.sfx.h"
#include "thud.sfx.h"
#include "pat.sfx.h"
#include "sand.sfx.h"
#include "leaf.sfx.h"
#include "wet.sfx.h"
#include "plop.sfx.h"
#include "cup.sfx.h"
#include "ding.sfx.h"
#include "snap.sfx.h"
#include "dab.sfx.h"
#include "ping8.sfx.h"
#include "ping20.sfx.h"
#include "ping45.sfx.h"
#include "ping130.sfx.h"
#include "thump.sfx.h"
#include "boom.sfx.h"
#include "brush.sfx.h"
#include "spray.sfx.h"
#include "swish.sfx.h"
#include "chime.sfx.h"
#include "ping250.sfx.h"
enum { S_TICK, S_SET, S_DRIVE, S_IRON, S_PUTT, S_SANDHIT, S_PURE, S_LAND, S_GREEN, S_SAND, S_LEAVES, S_SPLASH, S_CUP, S_LIP, S_NO, S_PAR, S_BIRDIE, S_GREAT, S_SWISH, S_TRUNK, NSND };
typedef struct { const MoteSfx *s; int16_t note; float v, at; } Layer;      /* note: half tones up; from 60 on it is a pitch, in beats a second */
static const Layer SND[NSND][8] = {
    [S_TRUNK] = { { &knock_sfx, -5, .9f, 0 }, { &thump_sfx, 230, .6f, 0 }, { &tock_sfx, -9, .5f, .01f } },
    [S_TICK] = { { &tick_sfx, 0, .30f, 0 } }, [S_SET] = { { &tick_sfx, 5, .55f, 0 } },
    [S_DRIVE] = { { &crack_sfx, 0, .80f, 0 }, { &knock_sfx, 0, .90f, 0 } }, [S_IRON] = { { &chip_sfx, 0, .70f, 0 }, { &knock_sfx, 3, .55f, 0 } }, [S_PUTT] = { { &tock_sfx, 0, .80f, 0 } }, [S_SANDHIT] = { { &sand_sfx, 0, .9f, 0 }, { &knock_sfx, 0, .35f, 0 } },
    [S_PURE] = { { &ding_sfx, 19, .22f, .05f } }, [S_LAND] = { { &thump_sfx, 120, .7f, 0 }, { &dab_sfx, 0, .25f, 0 } }, [S_GREEN] = { { &thump_sfx, 175, .75f, 0 }, { &dab_sfx, 0, .3f, 0 } }, [S_SWISH] = { { &swish_sfx, 0, .07f, 0 } }, [S_SAND] = { { &sand_sfx, 0, .8f, 0 } }, [S_LEAVES] = { { &leaf_sfx, 0, .7f, 0 }, { &leaf_sfx, 0, .4f, .12f } },
    [S_SPLASH] = { { &wet_sfx, 0, .9f, 0 }, { &plop_sfx, 0, .5f, .05f } }, [S_CUP] = { { &ping45_sfx, 640, .7f, 0 }, { &ping20_sfx, 1010, .45f, 0 }, { &thump_sfx, 150, .6f, 0 }, { &ping45_sfx, 690, .5f, .085f }, { &ping20_sfx, 1090, .28f, .085f }, { &ping45_sfx, 725, .32f, .145f }, { &ping20_sfx, 760, .2f, .185f } }, [S_LIP] = { { &cup_sfx, 6, .6f, 0 } }, [S_NO] = { { &tock_sfx, -7, .6f, 0 }, { &tock_sfx, -12, .6f, .14f } },
    [S_PAR] = { { &ding_sfx, 0, .35f, .25f }, { &ding_sfx, 7, .35f, .40f } }, [S_BIRDIE] = { { &ding_sfx, 0, .38f, .25f }, { &ding_sfx, 4, .38f, .37f }, { &ding_sfx, 7, .40f, .49f }, { &ding_sfx, 12, .36f, .66f } },
    [S_GREAT] = { { &ding_sfx, 0, .4f, .25f }, { &ding_sfx, 7, .4f, .36f }, { &ding_sfx, 12, .4f, .47f }, { &ding_sfx, 16, .38f, .58f }, { &ding_sfx, 19, .36f, .75f } },
};
/* ---- the ball being struck. Six characters to choose from; each has a wood, an iron, a wedge and a putter.
 * hard: a part that only a full swing brings out.  ring: a part that sings on a clean strike and dies on a poor one.  low: a part that a poor strike adds */
enum { K_WOOD, K_IRON, K_WEDGE, K_PUTT }; enum { PT_ALL, P_HARD, P_RING };
typedef struct { const MoteSfx *s; int16_t hz; float v, at; uint8_t part; } Part;
#define NSET 6
static const char *const SETNAME[NSET] = { "BRIGHT STEEL", "LONG RING", "SWEET SPOT", "FORGED", "OLD PERSIMMON", "OLD GAME" };
/* struck metal: a click, a loud short part, and the same notes ringing on much more quietly, so that together they die away like a struck bar. No hiss and nothing that slides */
static const Part SHOT[NSET][4][8] = {
    { { { &snap_sfx, 0, .6f, 0, P_HARD }, { &ping20_sfx, 3150, .55f, 0, PT_ALL }, { &ping130_sfx, 3150, .30f, 0, P_RING }, { &ping130_sfx, 5080, .20f, 0, P_RING }, { &ping45_sfx, 7300, .12f, 0, P_RING }, { &ping8_sfx, 1250, .40f, 0, PT_ALL }, { &thump_sfx, 170, .16f, 0, PT_ALL } },
      { { &snap_sfx, 0, .5f, 0, P_HARD }, { &ping20_sfx, 3500, .50f, 0, PT_ALL }, { &ping130_sfx, 3500, .30f, 0, P_RING }, { &ping45_sfx, 5640, .18f, 0, P_RING }, { &ping8_sfx, 1500, .36f, 0, PT_ALL } },
      { { &snap_sfx, 0, .3f, 0, PT_ALL }, { &ping20_sfx, 3000, .42f, 0, PT_ALL }, { &ping130_sfx, 3000, .20f, 0, P_RING }, { &ping45_sfx, 4850, .12f, 0, P_RING }, { &ping8_sfx, 1300, .34f, 0, PT_ALL } },
      { { &ping8_sfx, 2500, .40f, 0, PT_ALL }, { &ping45_sfx, 2500, .24f, 0, PT_ALL }, { &ping20_sfx, 4050, .14f, 0, PT_ALL } } },
    { { { &snap_sfx, 0, .5f, 0, P_HARD }, { &ping20_sfx, 2650, .48f, 0, PT_ALL }, { &ping250_sfx, 2650, .30f, 0, P_RING }, { &ping130_sfx, 4300, .22f, 0, P_RING }, { &ping130_sfx, 6250, .12f, 0, P_RING }, { &ping8_sfx, 1050, .38f, 0, PT_ALL }, { &thump_sfx, 160, .14f, 0, PT_ALL } },
      { { &snap_sfx, 0, .45f, 0, P_HARD }, { &ping20_sfx, 2950, .46f, 0, PT_ALL }, { &ping250_sfx, 2950, .30f, 0, P_RING }, { &ping130_sfx, 4780, .20f, 0, P_RING }, { &ping8_sfx, 1300, .34f, 0, PT_ALL } },
      { { &snap_sfx, 0, .3f, 0, PT_ALL }, { &ping20_sfx, 2550, .40f, 0, PT_ALL }, { &ping250_sfx, 2550, .22f, 0, P_RING }, { &ping45_sfx, 4150, .14f, 0, P_RING }, { &ping8_sfx, 1150, .32f, 0, PT_ALL } },
      { { &ping20_sfx, 2150, .42f, 0, PT_ALL }, { &ping130_sfx, 2150, .24f, 0, PT_ALL }, { &ping20_sfx, 3480, .14f, 0, PT_ALL } } },
    { { { &snap_sfx, 0, .4f, 0, P_HARD }, { &ping20_sfx, 1980, .50f, 0, PT_ALL }, { &ping130_sfx, 1980, .32f, 0, P_RING }, { &ping130_sfx, 3960, .20f, 0, P_RING }, { &ping45_sfx, 5940, .12f, 0, P_RING }, { &ping8_sfx, 990, .40f, 0, PT_ALL }, { &thump_sfx, 165, .16f, 0, PT_ALL } },
      { { &snap_sfx, 0, .35f, 0, P_HARD }, { &ping20_sfx, 2350, .50f, 0, PT_ALL }, { &ping130_sfx, 2350, .32f, 0, P_RING }, { &ping130_sfx, 4700, .18f, 0, P_RING }, { &ping8_sfx, 1175, .36f, 0, PT_ALL } },
      { { &snap_sfx, 0, .25f, 0, PT_ALL }, { &ping20_sfx, 2090, .42f, 0, PT_ALL }, { &ping130_sfx, 2090, .22f, 0, P_RING }, { &ping45_sfx, 4180, .12f, 0, P_RING }, { &ping8_sfx, 1045, .32f, 0, PT_ALL } },
      { { &ping20_sfx, 1760, .44f, 0, PT_ALL }, { &ping45_sfx, 3520, .18f, 0, PT_ALL }, { &ping45_sfx, 1760, .20f, 0, PT_ALL } } },
    { { { &snap_sfx, 0, .8f, 0, P_HARD }, { &ping20_sfx, 4050, .50f, 0, PT_ALL }, { &ping45_sfx, 4050, .34f, 0, P_RING }, { &ping20_sfx, 6500, .20f, 0, P_RING }, { &ping8_sfx, 1500, .45f, 0, PT_ALL }, { &thump_sfx, 190, .14f, 0, PT_ALL } },
      { { &snap_sfx, 0, .7f, 0, P_HARD }, { &ping20_sfx, 4450, .50f, 0, PT_ALL }, { &ping45_sfx, 4450, .32f, 0, P_RING }, { &ping20_sfx, 7100, .18f, 0, P_RING }, { &ping8_sfx, 1850, .42f, 0, PT_ALL } },
      { { &snap_sfx, 0, .45f, 0, PT_ALL }, { &ping20_sfx, 3900, .42f, 0, PT_ALL }, { &ping45_sfx, 3900, .22f, 0, P_RING }, { &ping8_sfx, 1600, .38f, 0, PT_ALL } },
      { { &ping8_sfx, 3000, .44f, 0, PT_ALL }, { &ping20_sfx, 3000, .24f, 0, PT_ALL }, { &ping8_sfx, 1500, .24f, 0, PT_ALL } } },
    { { { &dab_sfx, 0, .45f, 0, PT_ALL }, { &ping8_sfx, 900, .60f, 0, PT_ALL }, { &ping20_sfx, 1450, .55f, 0, PT_ALL }, { &ping45_sfx, 2350, .30f, 0, P_RING }, { &ping45_sfx, 3700, .16f, 0, P_RING }, { &thump_sfx, 150, .18f, 0, PT_ALL } },
      { { &snap_sfx, 0, .5f, 0, P_HARD }, { &ping20_sfx, 2150, .50f, 0, PT_ALL }, { &ping45_sfx, 2150, .30f, 0, P_RING }, { &ping45_sfx, 3450, .20f, 0, P_RING }, { &ping8_sfx, 1050, .40f, 0, PT_ALL } },
      { { &snap_sfx, 0, .3f, 0, PT_ALL }, { &ping20_sfx, 1900, .44f, 0, PT_ALL }, { &ping45_sfx, 1900, .20f, 0, P_RING }, { &ping8_sfx, 950, .36f, 0, PT_ALL } },
      { { &ping8_sfx, 1500, .48f, 0, PT_ALL }, { &ping20_sfx, 1500, .24f, 0, PT_ALL }, { &ping8_sfx, 2400, .18f, 0, PT_ALL } } },
    { { { &chime_sfx, 2640, 0.80f, 0, PT_ALL }, { &chime_sfx, 3960, 0.42f, 0, P_RING }, { &ping8_sfx, 1320, .30f, 0, PT_ALL } },
      { { &chime_sfx, 3170, 0.72f, 0, PT_ALL }, { &chime_sfx, 4750, 0.34f, 0, P_RING } },
      { { &chime_sfx, 2640, 0.61f, 0, PT_ALL }, { &chime_sfx, 3520, 0.23f, 0, P_RING } },
      { { &chime_sfx, 1980, 0.49f, 0, PT_ALL } } } };
static uint8_t s_set; static MoteSfx s_tuned[48]; static uint8_t s_ntuned; static struct { MoteSfx *s; float v, at; } s_wait[20];
static void one(const MoteSfx *s, float ratio, int hz, float v, float at) {
    if (v < .01f) return; MoteSfx *t = &s_tuned[s_ntuned++ % 48]; *t = *s; if (hz) { const float b = hz * ratio / 3528.0f; t->base_freq = sqrtf(b); if (s->freq_ramp == 0) t->pha_offset = sqrtf(.0426f / (b + .001f)); } else t->base_freq *= sqrtf(ratio);      /* the offset keeps a sine clean: it is mixed with itself a little under half a wave late */
    if (at <= 0) syn_play(t, v); else for (int k = 0; k < 20; k++) if (!s_wait[k].s) { s_wait[k].s = t; s_wait[k].v = v; s_wait[k].at = at; break; }
}
static void sfx(int n, float vol) { for (int i = 0; i < 8 && SND[n][i].s; i++) { const Layer *l = &SND[n][i]; if (l->note >= 60) one(l->s, 1, l->note, l->v * vol, l->at); else one(l->s, powf(2, l->note / 12.0f), 0, l->v * vol, l->at); } }
/* power 0..1.1, clean 1 (struck perfectly) .. 0 (badly), lie: what the ball lay on */
static void shot_sound(int club, float power, float clean, int lie) {
    const int k = club == PUTTER ? K_PUTT : CLUB[club].kind <= C_HYBRID ? K_WOOD : club >= PW ? K_WEDGE : K_IRON; const float loud = k == K_PUTT ? .42f + .8f * power : .37f + .55f * power, hard = k == K_PUTT ? 1 : power * power, soft = lie == SAND ? .55f : lie == DEEP || lie == TREE ? .75f : lie == ROUGH ? .9f : 1;
    const float ratio = (k == K_IRON ? 1 + (182 - CLUB[club].carry) * .0023f : k == K_WOOD && club ? 1.07f : 1) * (k == K_PUTT ? 1 : .88f + .12f * clean) * (.94f + .06f * power);      /* a shorter iron speaks a little higher; a poor or a slow strike lower */
    for (int i = 0; i < 8 && SHOT[s_set][k][i].s; i++) { const Part *p = &SHOT[s_set][k][i]; one(p->s, p->hz ? ratio : 1, p->hz, p->v * loud * soft * (p->part == P_HARD ? hard : p->part == P_RING ? (.35f + .65f * power) * (clean > .99f ? 1.25f : .25f + .75f * clean) : 1), p->at); }
    if (k == K_PUTT) return; if (clean < .5f) { one(&ping45_sfx, 1, 690, .28f * loud * (1 - clean), 0); one(&ping45_sfx, 1, 1045, .22f * loud * (1 - clean), 0); }
    if (lie == SAND) { one(&spray_sfx, 1, 0, .5f * loud, .004f); one(&thump_sfx, 1, 105, .7f * loud, 0); } else if (lie == ROUGH || lie == DEEP || lie == TREE || lie == OUTB) one(&brush_sfx, 1, 0, (lie == ROUGH ? .10f : .26f) * loud, 0);
}
static void sounds_step(float dt) { for (int k = 0; k < 20; k++) if (s_wait[k].s && (s_wait[k].at -= dt) <= 0) { syn_play(s_wait[k].s, s_wait[k].v); s_wait[k].s = 0; } }
