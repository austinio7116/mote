/* What each thing sounds like: a few recipes (assets/<name>.sfx, open them in the Studio's Audio tab) laid over each other, some a moment later.
 * The standalone Mote OS plays two recipes at once, so the first two rows of a sound carry it. */
#include "breath.sfx.h"
#include "bump.sfx.h"
#include "burst.sfx.h"
#include "drop.sfx.h"
#include "flash.sfx.h"
#include "gush.sfx.h"
#include "munch.sfx.h"
#include "n1.sfx.h"
#include "n2.sfx.h"
#include "n3.sfx.h"
#include "n4.sfx.h"
#include "n5.sfx.h"
#include "pick.sfx.h"
#include "push.sfx.h"
#include "seen.sfx.h"
#include "skin.sfx.h"
#include "swim.sfx.h"
#include "undo.sfx.h"
#define MUSIC_LOUD .50f      /* against the game's sounds; 1 is as loud as they are */
#include "music.inc"
#include "swim.inc"
typedef struct { const MoteSfx *s; float v, at; } Layer;
enum { S_SWIM, S_BUMP, S_PUSH, S_DROP, S_FLASH, S_MUNCH, S_PEARL, S_SEEN, S_SKIN, S_PICK, S_UNDO, S_HOME, S_BURST, S_GUSH, S_BREATH, S_DYE, NSND };
static const Layer SND[NSND][5] = {
    [S_BUMP] = {{ &bump_sfx, 2.63f, 0 }},
    [S_PUSH] = {{ &push_sfx, 1.95f, 0 }, { &bump_sfx, 1.17f, 0.08f }},
    [S_DROP] = {{ &drop_sfx, 1.95f, 0 }, { &push_sfx, 1.17f, 0.1f }},
    [S_FLASH] = {{ &flash_sfx, 1.00f, 0 }, { &n5_sfx, 0.32f, 0.03f }},
    [S_MUNCH] = {{ &munch_sfx, 1.43f, 0 }, { &munch_sfx, 1.00f, 0.16f }},
    [S_PEARL] = {{ &n3_sfx, 0.59f, 0 }, { &n4_sfx, 0.58f, 0.09f }, { &n5_sfx, 0.43f, 0.18f }},
    [S_SEEN] = {{ &seen_sfx, 2.02f, 0 }, { &bump_sfx, 2.05f, 0 }},
    [S_SKIN] = {{ &skin_sfx, 1.04f, 0 }, { &swim_sfx, 1.10f, 0.1f }},
    [S_PICK] = {{ &pick_sfx, 1.47f, 0 }},
    [S_UNDO] = {{ &undo_sfx, 1.31f, 0 }},
    [S_HOME] = {{ &n1_sfx, 0.59f, 0 }, { &n2_sfx, 0.60f, 0.13f }, { &n3_sfx, 0.59f, 0.26f }, { &n4_sfx, 0.63f, 0.39f }, { &n5_sfx, 0.32f, 0.6f }},
    [S_BURST] = {{ &burst_sfx, 0.52f, 0 }, { &drop_sfx, 1.2f, 0.03f }},
    [S_GUSH] = {{ &gush_sfx, 0.75f, 0 }},
    [S_BREATH] = {{ &breath_sfx, 0.36f, 0 }},
    [S_DYE] = {{ &skin_sfx, 0.9f, 0 }, { &gush_sfx, 0.9f, 0.06f }},
};
static struct { const MoteSfx *s; float v, t; } s_wait[16];                                     /* layers whose moment has not come */
static float s_hush;                 /* how long the music stays down for the pearl and for home, which have notes of their own */
static void sfx(int id, float v) {
    if (id == S_SWIM) { swim_ask++; return; }      /* made live: swim.inc */
    if (id == S_PEARL || id == S_HOME) { music_hush = .75f; s_hush = id == S_HOME ? 1.3f : .7f; }
    for (int i = 0; i < 5 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { mote->audio_play_sfx(l->s, l->v * v); continue; } for (int j = 0; j < 16; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; break; } }
}
static void sfx_tick(float dt) { for (int j = 0; j < 16; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { mote->audio_play_sfx(s_wait[j].s, s_wait[j].v); s_wait[j].s = 0; } }
