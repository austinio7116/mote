/* What each thing sounds like: a few recipes (assets/<name>.sfx, open them in the Studio's Audio tab) laid over each other, some a moment later.
 * The standalone Mote OS plays two recipes at once, so the first two rows of a sound carry it. */
#include "banga.sfx.h"
#include "bangb.sfx.h"
#include "card.sfx.h"
#include "caw.sfx.h"
#include "sigh.sfx.h"
#include "croak.sfx.h"
#include "skit.sfx.h"
#include "yowl.sfx.h"
#include "clank.sfx.h"
#include "growl.sfx.h"
#include "coin.sfx.h"
#include "dragon.sfx.h"
#include "farb.sfx.h"
#include "fox.sfx.h"
#include "glitter.sfx.h"
#include "greata.sfx.h"
#include "greatb.sfx.h"
#include "heron.sfx.h"
#include "lift.sfx.h"
#include "match.sfx.h"
#include "moon.sfx.h"
#include "moth.sfx.h"
#include "mount.sfx.h"
#include "n1.sfx.h"
#include "n2.sfx.h"
#include "n3.sfx.h"
#include "n4.sfx.h"
#include "n5.sfx.h"
#include "n6.sfx.h"
#include "no.sfx.h"
#include "out.sfx.h"
#include "paper.sfx.h"
#include "scream.sfx.h"
#include "smalla.sfx.h"
#include "snaps.sfx.h"
#include "taiko.sfx.h"
#include "trail.sfx.h"
#include "turt.sfx.h"
#include "undo.sfx.h"
typedef struct { const MoteSfx *s; float v, at; } Layer;
enum { S_MOVE, S_PICK, S_PUT, S_OK, S_UNDO, S_NO, S_COIN, S_LIFT, S_SCREAM, S_BOOM, S_BOOM2, S_BIG, S_SMALL, S_CRACKLE, S_GLITTER, S_OUT, S_ON, S_GOT, S_WIN, S_LOST, S_HERON, S_DRAGON, S_FOX, S_DRUMS, S_MOUNT, S_MOON, S_TURT, S_MOTH, S_CRY0, S_SIGH = S_CRY0, S_CAW, S_CROAK, S_SKIT, S_YOWL, S_CLANK, S_GROWL, NSND };
static const Layer SND[NSND][6] = {
    [S_LIFT] = {{ &lift_sfx, 0.50f, 0 }},
    [S_SCREAM] = {{ &scream_sfx, 0.10f, 0.05f }, { &lift_sfx, 0.50f, 0 }},
    [S_BOOM] = {{ &banga_sfx, 2.01f, 0 }, { &bangb_sfx, 0.60f, 0 }},
    [S_BOOM2] = {{ &farb_sfx, 1.95f, 0 }, { &bangb_sfx, 0.62f, 0 }},
    [S_BIG] = {{ &greata_sfx, 1.55f, 0 }, { &greatb_sfx, 0.72f, 0 }, { &glitter_sfx, 0.40f, 0.25f }},
    [S_SMALL] = {{ &smalla_sfx, 1.55f, 0 }, { &bangb_sfx, 0.34f, 0 }},
    [S_CRACKLE] = {{ &snaps_sfx, 1.33f, 0.1f }},
    [S_GLITTER] = {{ &glitter_sfx, 0.86f, 0.1f }},
    [S_MOVE] = {{ &card_sfx, 1.17f, 0 }},
    [S_PICK] = {{ &paper_sfx, 1.56f, 0 }},
    [S_PUT] = {{ &paper_sfx, 1.36f, 0 }, { &no_sfx, 0.87f, 0.05f }},
    [S_OK] = {{ &match_sfx, 1.23f, 0 }},
    [S_UNDO] = {{ &undo_sfx, 1.62f, 0 }},
    [S_NO] = {{ &no_sfx, 1.57f, 0 }},
    [S_COIN] = {{ &coin_sfx, 1.43f, 0 }, { &coin_sfx, 1.07f, 0.09f }},
    [S_OUT] = {{ &out_sfx, 1.12f, 0 }, { &n1_sfx, 0.27f, 0.02f }},
    [S_ON] = {{ &taiko_sfx, 0.87f, 0 }, { &taiko_sfx, 0.62f, 0.26f }, { &taiko_sfx, 0.87f, 0.52f }},
    [S_GOT] = {{ &n1_sfx, 0.54f, 0 }, { &n3_sfx, 0.53f, 0.1f }, { &n5_sfx, 0.54f, 0.2f }, { &n6_sfx, 0.30f, 0.3f }},
    [S_WIN] = {{ &n1_sfx, 0.59f, 0 }, { &n2_sfx, 0.60f, 0.14f }, { &n3_sfx, 0.59f, 0.28f }, { &n4_sfx, 0.64f, 0.42f }, { &n5_sfx, 0.59f, 0.7f }, { &n6_sfx, 0.36f, 0.7f }},
    [S_LOST] = {{ &taiko_sfx, 1.24f, 0 }, { &n3_sfx, 0.53f, 0.15f }, { &n2_sfx, 0.55f, 0.5f }, { &n1_sfx, 0.64f, 0.9f }},
    [S_HERON] = {{ &heron_sfx, 0.92f, 0 }},
    [S_DRAGON] = {{ &dragon_sfx, 1.35f, 0 }, { &trail_sfx, 0.60f, 0.3f }},
    [S_FOX] = {{ &fox_sfx, 1.58f, 0 }, { &fox_sfx, 1.23f, 0.2f }},
    [S_DRUMS] = {{ &taiko_sfx, 1.24f, 0 }, { &taiko_sfx, 0.99f, 0.14f }, { &taiko_sfx, 0.99f, 0.28f }, { &taiko_sfx, 1.24f, 0.5f }, { &taiko_sfx, 0.99f, 0.64f }},
    [S_MOUNT] = {{ &mount_sfx, 1.97f, 0 }, { &greatb_sfx, 1.00f, 0.2f }},
    [S_MOON] = {{ &moon_sfx, 1.21f, 0 }, { &greatb_sfx, 0.80f, 0.1f }},
    [S_TURT] = {{ &turt_sfx, 1.28f, 0 }},
    [S_MOTH] = {{ &moth_sfx, 2.37f, 0 }, { &moth_sfx, 1.85f, 0.18f }, { &moth_sfx, 1.32f, 0.34f }},
    [S_SIGH] = {{ &sigh_sfx, 1.0f, 0 }, { &paper_sfx, 0.8f, 0.05f }},
    [S_CAW] = {{ &caw_sfx, 1.0f, 0 }, { &caw_sfx, 0.8f, 0.24f }},
    [S_CROAK] = {{ &croak_sfx, 1.0f, 0 }, { &croak_sfx, 0.8f, 0.2f }},
    [S_SKIT] = {{ &skit_sfx, 1.0f, 0 }, { &skit_sfx, 0.8f, 0.09f }, { &skit_sfx, 1.0f, 0.2f }, { &skit_sfx, 0.7f, 0.27f }},
    [S_YOWL] = {{ &yowl_sfx, 1.0f, 0 }},
    [S_CLANK] = {{ &clank_sfx, 1.0f, 0 }, { &no_sfx, 0.8f, 0.02f }},
    [S_GROWL] = {{ &growl_sfx, 1.0f, 0 }, { &taiko_sfx, 0.8f, 0.1f }},
};
static struct { const MoteSfx *s; float v, t; } s_wait[16];                                     /* layers whose moment has not come */
static void play(const MoteSfx *s, float v) {                                                   /* noises come out a touch higher or lower each time, so no two bursts are the same */
    static MoteSfx var[16]; static uint32_t n, r = 77; if (s->wave != 3) { mote->audio_play_sfx(s, v); return; }
    MoteSfx *q = &var[n++ & 15]; r = r * 1664525u + 1013904223u; *q = *s; q->base_freq *= .93f + (float)(r >> 24) * (.14f / 255); mote->audio_play_sfx(q, v);
}
static void sfx(int id, float v) {
    for (int i = 0; i < 6 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { play(l->s, l->v * v); continue; } for (int j = 0; j < 16; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; break; } }
}
static void sfx_tick(float dt) { for (int j = 0; j < 16; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { play(s_wait[j].s, s_wait[j].v); s_wait[j].s = 0; } }
