/* What each thing sounds like: short recipes (assets/<name>.sfx, written by design/sounds.py) laid over each other. synth.inc plays them. */
#include "synth.inc"
#define MUSIC_LOUD .45f      /* against the game's sounds; 1 is as loud as they are */
#include "music.inc"
#include "step.sfx.h"
#include "jump.sfx.h"
#include "leap.sfx.h"
#include "land.sfx.h"
#include "grab.sfx.h"
#include "swing.sfx.h"
#include "hit.sfx.h"
#include "break.sfx.h"
#include "boom.sfx.h"
#include "thud.sfx.h"
#include "ding.sfx.h"
#include "dong.sfx.h"
#include "hurt.sfx.h"
#include "rope.sfx.h"
#include "hook.sfx.h"
#include "fuse.sfx.h"
#include "menu.sfx.h"
#include "hiss.sfx.h"
#include "pour.sfx.h"
#include "splash.sfx.h"
#include "shot.sfx.h"
#include "click.sfx.h"
#include "flame.sfx.h"
#include "boing.sfx.h"
#include "croak.sfx.h"
#include "flap.sfx.h"
#include "growl.sfx.h"
#include "roar.sfx.h"
#include "breath.sfx.h"
#include "surge.sfx.h"
#include "gulp.sfx.h"
typedef struct { const MoteSfx *s; float v, at; } Layer;
enum { S_STEP, S_JUMP, S_LEAP, S_LAND, S_GRAB, S_SWING, S_HIT, S_BREAK, S_BOOM, S_COIN, S_BIG, S_HURT, S_ROPE, S_HOOK, S_FUSE, S_MENU, S_STOMP, S_WIN, S_ROAR, S_SURGE, S_GULP, S_HISS, S_POUR, S_SPLASH, S_GLASS, S_THUD, S_SHOT, S_CLICK, S_FLAME, S_BOING, S_CROAK, S_SPIT, S_FLAP, S_GROWL, S_SCRAPE, NSND };
static const Layer SND[NSND][4] = {
    [S_STEP] = {{ &step_sfx, .5f, 0 }}, [S_JUMP] = {{ &jump_sfx, .45f, 0 }}, [S_LEAP] = {{ &leap_sfx, .45f, 0 }}, [S_LAND] = {{ &land_sfx, .8f, 0 }}, [S_GRAB] = {{ &grab_sfx, .4f, 0 }, { &step_sfx, .6f, 0 }}, [S_SWING] = {{ &swing_sfx, .6f, 0 }},
    [S_HIT] = {{ &hit_sfx, .9f, 0 }}, [S_BREAK] = {{ &break_sfx, .7f, 0 }, { &ding_sfx, .15f, .02f }}, [S_BOOM] = {{ &boom_sfx, .62f, 0 }, { &thud_sfx, .5f, 0 }}, [S_COIN] = {{ &ding_sfx, .3f, 0 }, { &dong_sfx, .3f, .06f }}, [S_BIG] = {{ &ding_sfx, .35f, 0 }, { &dong_sfx, .35f, .08f }, { &ding_sfx, .3f, .16f }, { &dong_sfx, .35f, .24f }},
    [S_HISS] = {{ &hiss_sfx, .4f, 0 }}, [S_POUR] = {{ &pour_sfx, .4f, 0 }}, [S_SPLASH] = {{ &splash_sfx, .55f, 0 }}, [S_GLASS] = {{ &break_sfx, .3f, 0 }, { &ding_sfx, .22f, 0 }, { &dong_sfx, .16f, .04f }}, [S_THUD] = {{ &thud_sfx, .6f, 0 }, { &land_sfx, .5f, 0 }}, [S_SHOT] = {{ &shot_sfx, .4f, 0 }}, [S_CLICK] = {{ &click_sfx, .35f, 0 }}, [S_FLAME] = {{ &flame_sfx, .4f, 0 }}, [S_BOING] = {{ &boing_sfx, .5f, 0 }}, [S_CROAK] = {{ &croak_sfx, .4f, 0 }},
    [S_SPIT] = {{ &leap_sfx, .3f, 0 }, { &splash_sfx, .25f, .03f }}, [S_FLAP] = {{ &flap_sfx, .4f, 0 }}, [S_ROAR] = {{ &roar_sfx, .5f, 0 }, { &breath_sfx, .5f, .02f }, { &thud_sfx, .3f, 0 }}, [S_SURGE] = {{ &surge_sfx, .6f, 0 }}, [S_GULP] = {{ &gulp_sfx, .55f, 0 }}, [S_GROWL] = {{ &growl_sfx, .5f, 0 }}, [S_SCRAPE] = {{ &land_sfx, .35f, 0 }, { &pour_sfx, .3f, 0 }},
    [S_HURT] = {{ &hurt_sfx, .5f, 0 }, { &hit_sfx, .7f, 0 }}, [S_ROPE] = {{ &rope_sfx, .6f, 0 }}, [S_HOOK] = {{ &hook_sfx, .4f, 0 }}, [S_FUSE] = {{ &fuse_sfx, .25f, 0 }}, [S_MENU] = {{ &menu_sfx, .4f, 0 }}, [S_STOMP] = {{ &hit_sfx, .8f, 0 }, { &leap_sfx, .4f, .02f }}, [S_WIN] = {{ &jump_sfx, .4f, 0 }, { &ding_sfx, .4f, .12f }, { &dong_sfx, .4f, .24f }},
};
static struct { const MoteSfx *s; float v, t; } s_wait[12];
static float s_last[NSND];      /* the same sound twice in a moment is one sound */
static NOINL void sfx_tone(int id, float v, float x, float y, float tone);
static NOINL void sfx(int id, float v) { if (id >= 100) { sfx_tone(id, v, s_camx, s_camy, 1); return; } if (s_last[id] > 0 && fabsf(s_time - s_last[id]) < .07f) return; s_last[id] = s_time; for (int i = 0; i < 4 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { syn_play(l->s, l->v * v); continue; } for (int j = 0; j < 12; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; break; } } }
static void sfx_tick(float dt) { for (int j = 0; j < 12; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { syn_play(s_wait[j].s, s_wait[j].v); s_wait[j].s = 0; } }
#include "cook.inc"
