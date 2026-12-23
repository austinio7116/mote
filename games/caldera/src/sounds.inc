/* What each thing sounds like: a few recipes (assets/<name>.sfx, open them in the Studio's Audio tab) laid over each other, some a moment later.
 * synth.inc plays them, five at once. */
#include "synth.inc"
#include "boom.sfx.h"
#include "bump.sfx.h"
#include "burn.sfx.h"
#include "cool.sfx.h"
#include "flip.sfx.h"
#include "heart.sfx.h"
#include "high.sfx.h"
#include "hurt.sfx.h"
#include "low.sfx.h"
#include "menu.sfx.h"
#include "mid.sfx.h"
#include "moth.sfx.h"
#include "open.sfx.h"
#include "ping.sfx.h"
#include "queen.sfx.h"
#include "rise.sfx.h"
#include "rock.sfx.h"
#include "salam.sfx.h"
#include "smash.sfx.h"
#include "smith.sfx.h"
#include "spit.sfx.h"
#include "top.sfx.h"
typedef struct { const MoteSfx *s; float v, at; } Layer;
enum { S_FLIP, S_BONK, S_BUMP, S_NUDGE, S_BELL, S_COOL, S_BURN, S_GHURT, S_SMASH, S_CRACK, S_JAM, S_SPIT, S_OPEN, S_RISE, S_CUP, S_WARP, S_CATCH, S_BUBBLE, S_MENU, S_START, S_BLESS, S_WIN, S_HAMMER, S_FALL, S_SALAM, S_SMITH, S_QUEEN, S_MOTH, S_HEART, NSND };
static const Layer SND[NSND][6] = {
    [S_FLIP] = {{ &flip_sfx, 2.30f, 0 }},
    [S_BONK] = {{ &bump_sfx, 2.33f, 0 }, { &flip_sfx, 1.02f, 0 }},
    [S_BUMP] = {{ &bump_sfx, 2.59f, 0 }, { &ping_sfx, 0.31f, 0 }},
    [S_NUDGE] = {{ &hurt_sfx, 0.89f, 0 }},
    [S_BELL] = {{ &high_sfx, 0.87f, 0 }, { &ping_sfx, 0.43f, 0 }, { &mid_sfx, 0.43f, 0.02f }},
    [S_COOL] = {{ &cool_sfx, 1.95f, 0 }, { &top_sfx, 0.32f, 0.03f }},
    [S_BURN] = {{ &burn_sfx, 1.49f, 0 }, { &rock_sfx, 1.26f, 0 }},
    [S_GHURT] = {{ &smash_sfx, 1.66f, 0 }, { &hurt_sfx, 1.02f, 0.03f }},
    [S_SMASH] = {{ &smash_sfx, 1.50f, 0 }},
    [S_CRACK] = {{ &hurt_sfx, 1.15f, 0 }},
    [S_JAM] = {{ &burn_sfx, 0.89f, 0 }, { &cool_sfx, 1.08f, 0.1f }},
    [S_SPIT] = {{ &spit_sfx, 1.28f, 0 }},
    [S_OPEN] = {{ &open_sfx, 1.14f, 0 }, { &low_sfx, 0.54f, 0.15f }, { &high_sfx, 0.54f, 0.3f }},
    [S_RISE] = {{ &rise_sfx, 0.83f, 0 }},
    [S_CUP] = {{ &bump_sfx, 1.29f, 0 }, { &rise_sfx, 0.74f, 0.05f }},
    [S_WARP] = {{ &rise_sfx, 0.55f, 0 }, { &mid_sfx, 0.43f, 0.06f }, { &top_sfx, 0.37f, 0.16f }},
    [S_CATCH] = {{ &open_sfx, 0.63f, 0 }, { &mid_sfx, 0.65f, 0.05f }},
    [S_BUBBLE] = {{ &low_sfx, 0.54f, 0 }, { &mid_sfx, 0.54f, 0.09f }},
    [S_MENU] = {{ &menu_sfx, 1.75f, 0 }},
    [S_START] = {{ &open_sfx, 1.14f, 0 }, { &boom_sfx, 0.83f, 0.1f }},
    [S_BLESS] = {{ &low_sfx, 0.59f, 0 }, { &mid_sfx, 0.59f, 0.11f }, { &high_sfx, 0.60f, 0.22f }, { &top_sfx, 0.59f, 0.33f }},
    [S_WIN] = {{ &low_sfx, 0.65f, 0 }, { &mid_sfx, 0.65f, 0.16f }, { &high_sfx, 0.65f, 0.32f }, { &top_sfx, 0.64f, 0.48f }, { &ping_sfx, 0.37f, 0.64f }, { &high_sfx, 0.49f, 0.64f }},
    [S_HAMMER] = {{ &smith_sfx, 0.94f, 0 }, { &boom_sfx, 1.38f, 0.05f }, { &rock_sfx, 1.47f, 0.05f }},
    [S_FALL] = {{ &boom_sfx, 1.38f, 0 }, { &smash_sfx, 1.33f, 0.12f }, { &rock_sfx, 1.47f, 0.35f }, { &boom_sfx, 0.83f, 0.6f }},
    [S_SALAM] = {{ &salam_sfx, 1.44f, 0 }, { &burn_sfx, 0.60f, 0.2f }},
    [S_SMITH] = {{ &smith_sfx, 1.17f, 0 }, { &boom_sfx, 0.83f, 0.08f }},
    [S_QUEEN] = {{ &queen_sfx, 1.14f, 0 }, { &ping_sfx, 0.37f, 0.1f }},
    [S_MOTH] = {{ &moth_sfx, 1.80f, 0 }, { &moth_sfx, 1.26f, 0.22f }, { &rise_sfx, 0.37f, 0.1f }},
    [S_HEART] = {{ &heart_sfx, 1.22f, 0 }, { &heart_sfx, 0.98f, 0.28f }, { &heart_sfx, 1.22f, 0.95f }, { &heart_sfx, 0.98f, 1.23f }},
};
static struct { const MoteSfx *s; float v, t; } s_wait[16];                                     /* layers whose moment has not come */
static void sfx(int id, float v) {
    for (int i = 0; i < 6 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { syn_play(l->s, l->v * v); continue; } for (int j = 0; j < 16; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; break; } }
}
static void sfx_tick(float dt) { for (int j = 0; j < 16; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { syn_play(s_wait[j].s, s_wait[j].v); s_wait[j].s = 0; } }
