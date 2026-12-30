/* The game's sounds: short layers (assets/ *.sfx, made by design/sounds.py) started together or a moment apart, played by the cheap player in synth.inc. */
#include "autocannon.sfx.h"
#include "blast.sfx.h"
#include "body.sfx.h"
#include "boombody.sfx.h"
#include "clank.sfx.h"
#include "crack.sfx.h"
#include "crash.sfx.h"
#include "drag.sfx.h"
#include "echo.sfx.h"
#include "fall.sfx.h"
#include "footl.sfx.h"
#include "footr.sfx.h"
#include "grind.sfx.h"
#include "groan.sfx.h"
#include "grunt.sfx.h"
#include "lowgroan.sfx.h"
#include "nope.sfx.h"
#include "ouch.sfx.h"
#include "ping1.sfx.h"
#include "ping2.sfx.h"
#include "ping3.sfx.h"
#include "ping4.sfx.h"
#include "plasmagun.sfx.h"
#include "punch.sfx.h"
#include "rack.sfx.h"
#include "rumble.sfx.h"
#include "shout.sfx.h"
#include "smack.sfx.h"
#include "stone.sfx.h"
#include "swish.sfx.h"
#include "thud.sfx.h"
#include "tick.sfx.h"
#include "synth.inc"
#include "fire_rec.h"
enum { S_PISTOL, S_AUTO, S_SHOTGUN, S_DOUBLE, S_CANNON, S_PLASMA, S_FIRE, S_KNIFE, S_ENEMY, S_HIT, S_DEATH, S_BIGDEATH, S_HURT, S_ALERT, S_DOOR, S_SECRET, S_BOOM, S_STEP, S_WALL, S_BREAK, S_PICK, S_HEAL, S_TREASURE, S_KEY, S_GUN, S_LOCKED, S_MOVE, S_OK, S_CLEAR,
    S_STAGW, S_GUNLIT, S_CHAINW, S_CHAINS, S_ORGAN, S_PIPE, S_SAW, S_LAMPS, S_RIFLE, S_SURGW, S_SLAM, S_BOSSCRY, S_BSTEP, S_N };
typedef struct { const MoteSfx *s; uint8_t at, vol; } Lay;      /* at: hundredths of a second, vol: percent */
static const Lay SND[S_N][4] = {
    [S_PISTOL] = { { &echo_sfx, 3, 40 }, { &body_sfx, 0, 80 }, { &punch_sfx, 0, 60 }, { &crack_sfx, 0, 62 } }, 
    [S_SHOTGUN] = { { &rack_sfx, 34, 46 }, { &rack_sfx, 47, 56 }, { &boombody_sfx, 0, 92 }, { &crack_sfx, 0, 66 } }, [S_DOUBLE] = { { &echo_sfx, 4, 60 }, { &clank_sfx, 78, 34 }, { &boombody_sfx, 0, 100 }, { &blast_sfx, 0, 64 } },
    [S_CANNON] = { { &echo_sfx, 5, 60 }, { &punch_sfx, 0, 90 }, { &clank_sfx, 70, 30 }, { &blast_sfx, 0, 96 } }, [S_FIRE] = { { &punch_sfx, 0, 26 } }, [S_KNIFE] = { { &swish_sfx, 0, 62 } },
    [S_ENEMY] = { { &echo_sfx, 3, 38 }, { &body_sfx, 0, 84 }, { &crack_sfx, 0, 40 } }, [S_HIT] = { { &smack_sfx, 0, 74 }, { &grunt_sfx, 2, 44 } }, [S_DEATH] = { { &smack_sfx, 0, 66 }, { &fall_sfx, 36, 74 }, { &groan_sfx, 2, 70 } }, [S_BIGDEATH] = { { &smack_sfx, 0, 70 }, { &fall_sfx, 38, 100 }, { &lowgroan_sfx, 2, 86 } },
    [S_HURT] = { { &smack_sfx, 0, 58 }, { &ouch_sfx, 1, 66 } }, [S_ALERT] = { { &shout_sfx, 0, 74 } }, [S_DOOR] = { { &thud_sfx, 40, 60 }, { &grind_sfx, 0, 84 } }, [S_SECRET] = { { &thud_sfx, 150, 70 }, { &drag_sfx, 0, 90 }, { &drag_sfx, 70, 80 } },
    [S_BOOM] = { { &rumble_sfx, 5, 84 }, { &punch_sfx, 0, 80 }, { &crash_sfx, 6, 34 }, { &blast_sfx, 0, 100 } }, [S_STEP] = { { &footl_sfx, 0, 90 } }, [S_WALL] = { { &stone_sfx, 1, 60 } }, [S_BREAK] = { { &thud_sfx, 0, 40 }, { &crash_sfx, 0, 80 } },
    [S_PICK] = { { &rack_sfx, 0, 46 }, { &rack_sfx, 7, 58 } }, [S_HEAL] = { { &ping1_sfx, 0, 30 }, { &ping3_sfx, 8, 34 } }, [S_TREASURE] = { { &ping3_sfx, 0, 28 }, { &ping4_sfx, 7, 32 } }, [S_KEY] = { { &ping1_sfx, 0, 34 }, { &ping2_sfx, 9, 34 }, { &ping4_sfx, 18, 40 } }, [S_GUN] = { { &rack_sfx, 0, 60 }, { &clank_sfx, 12, 30 }, { &ping3_sfx, 14, 28 } },
    [S_LOCKED] = { { &nope_sfx, 0, 40 }, { &nope_sfx, 13, 40 } }, [S_MOVE] = { { &tick_sfx, 0, 40 } }, [S_OK] = { { &ping1_sfx, 0, 26 }, { &ping3_sfx, 6, 30 } }, [S_CLEAR] = { { &ping1_sfx, 0, 34 }, { &ping2_sfx, 14, 34 }, { &ping3_sfx, 28, 36 }, { &ping4_sfx, 42, 42 } },
    /* the bosses: one warning each */
    [S_STAGW] = { { &lowgroan_sfx, 0, 92 }, { &drag_sfx, 4, 60 }, { &thud_sfx, 30, 80 } }, [S_GUNLIT] = { { &grind_sfx, 0, 80 }, { &rumble_sfx, 20, 60 } }, [S_CHAINW] = { { &grind_sfx, 0, 74 }, { &rack_sfx, 6, 40 }, { &groan_sfx, 10, 54 } }, [S_CHAINS] = { { &drag_sfx, 0, 70 }, { &swish_sfx, 0, 60 } },
    [S_ORGAN] = { { &lowgroan_sfx, 0, 70 }, { &groan_sfx, 16, 60 }, { &shout_sfx, 40, 40 } }, [S_PIPE] = { { &punch_sfx, 0, 60 }, { &body_sfx, 0, 46 } }, [S_SAW] = { { &grind_sfx, 0, 90 }, { &swish_sfx, 30, 60 } }, [S_LAMPS] = { { &rack_sfx, 0, 50 }, { &rack_sfx, 40, 60 }, { &swish_sfx, 2, 26 } }, [S_RIFLE] = { { &echo_sfx, 4, 60 }, { &boombody_sfx, 0, 80 }, { &crack_sfx, 0, 80 } },
    [S_SURGW] = { { &shout_sfx, 0, 70 }, { &groan_sfx, 6, 60 }, { &swish_sfx, 0, 40 } }, [S_SLAM] = { { &thud_sfx, 0, 90 }, { &blast_sfx, 0, 50 }, { &rumble_sfx, 4, 70 } }, [S_BOSSCRY] = { { &lowgroan_sfx, 0, 100 }, { &groan_sfx, 6, 80 }, { &rumble_sfx, 0, 80 } }, [S_BSTEP] = { { &thud_sfx, 0, 60 }, { &footl_sfx, 1, 50 } } };
static struct { const MoteSfx *s; float t, g; } s_wait[14];
static uint8_t s_foot;
static void play(int id, float gain) {
    if (id == S_AUTO || id == S_PLASMA) { mote->audio_play_sfx(id == S_AUTO ? &autocannon_sfx : &plasmagun_sfx, gain * .75f); return; }      /* these two were chosen from Indemnity Run: played exactly as before */
    if (id == S_FIRE) { static const MoteSound f = { fire_pcm, sizeof fire_pcm, 10200, 8, 0 }; mote->audio_play(&f, gain * .9f); }
    for (int i = 0; i < 4; i++) { const Lay *l = &SND[id][i]; if (!l->s) continue; const MoteSfx *s = l->s; if (id == S_STEP && (s_foot ^= 1)) s = &footr_sfx; float g = gain * l->vol * .0084f; if (!l->at) { syn_play(s, g); continue; } for (int j = 0; j < 14; j++) if (!s_wait[j].s) { s_wait[j].s = s; s_wait[j].t = l->at * .01f; s_wait[j].g = g; break; } }
}
static void sound_tick(float dt) { for (int j = 0; j < 14; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { syn_play(s_wait[j].s, s_wait[j].g); s_wait[j].s = 0; } }
