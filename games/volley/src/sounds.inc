/* What each thing sounds like: a few recipes laid over each other, some a moment later, some at another pitch (in semitones). design/sounds.py makes the recipes; they open in the Studio's Audio tab.
 * Racket, ball and crowd are recordings of the real thing (assets/make_clips.py says which), a few of each, never twice the same way: a little higher or lower, louder the
 * harder the ball is struck, duller from the far end of the court. */
#include "synth.inc"
#include "whoosh.sfx.h"
#include "puff.sfx.h"
#include "grit.sfx.h"
#include "step.sfx.h"
#include "skid.sfx.h"
#include "tape.sfx.h"
#include "mesh.sfx.h"
#include "murmur.sfx.h"
#include "bird.sfx.h"
#include "cricket.sfx.h"
#include "breeze.sfx.h"
#include "charge.sfx.h"
#include "boing.sfx.h"
#include "splash.sfx.h"
#include "flutter.sfx.h"
#include "blast.sfx.h"
#include "bonk.sfx.h"
#include "frost.sfx.h"
#include "caw.sfx.h"
#include "note.sfx.h"
#include "spark.sfx.h"
#include "peg.sfx.h"
#include "card.sfx.h"
#include "coin.sfx.h"
#include "beat.sfx.h"
#include "flat.sfx.h"
#include "hit1.h"
#include "hit2.h"
#include "hit3.h"
#include "hit4.h"
#include "hit5.h"
#include "hit6.h"
#include "hard1.h"
#include "hard2.h"
#include "ohh1.h"
#include "ohh2.h"
#include "yeah.h"
#include "claps.h"
typedef struct { const MoteSfx *s; float v, at; int8_t semi; } Layer;
enum { S_NET, S_CORD, S_TOSS, S_STEP, S_SKID, S_GAME, S_SET, S_WON, S_BEATEN, S_CLAP,
    S_MENU, S_PICK, S_NO, S_LAMP, S_READY, S_LEVEL, S_HEART, S_HURT, S_LAST, S_CASH, S_TRAIN, S_JUMP, S_WET, S_FLY, S_THUNK, S_ICE, S_BIRD, S_BLINK, S_BEND, S_SAY, S_AWARD, S_MURMUR, S_CHIRP, S_CRICKET, S_BREEZE, NSND };
static const Layer SND[NSND][4] = {
                [S_NET] = {{ &tape_sfx, .50f, 0, 0 }, { &mesh_sfx, .50f, .015f, 0 }}, [S_CORD] = {{ &tape_sfx, .55f, 0, 4 }}, [S_TOSS] = {{ &card_sfx, .07f, 0, -5 }}, [S_STEP] = {{ &step_sfx, .20f, 0, 0 }}, [S_SKID] = {{ &skid_sfx, .24f, 0, 0 }},
    [S_GAME] = {{ &note_sfx, .22f, .05f, 0 }, { &note_sfx, .22f, .17f, 7 }}, [S_SET] = {{ &note_sfx, .22f, .05f, 0 }, { &note_sfx, .22f, .16f, 4 }, { &note_sfx, .24f, .27f, 7 }},
    [S_WON] = {{ &note_sfx, .24f, .05f, 0 }, { &note_sfx, .24f, .16f, 4 }, { &note_sfx, .24f, .27f, 7 }, { &note_sfx, .28f, .42f, 12 }}, [S_BEATEN] = {{ &note_sfx, .20f, .05f, 0 }, { &note_sfx, .20f, .22f, -4 }, { &note_sfx, .22f, .42f, -9 }},     [S_MENU] = {{ &peg_sfx, .24f, 0, 0 }}, [S_PICK] = {{ &card_sfx, .30f, 0, 0 }, { &peg_sfx, .26f, .03f, 5 }}, [S_NO] = {{ &peg_sfx, .26f, 0, -9 }, { &peg_sfx, .26f, .09f, -12 }}, [S_LAMP] = {{ &spark_sfx, .13f, .03f, 0 }}, [S_READY] = {{ &spark_sfx, .14f, .03f, 0 }, { &spark_sfx, .14f, .10f, 4 }, { &spark_sfx, .16f, .17f, 7 }}, [S_LEVEL] = {{ &note_sfx, .22f, 0, 5 }, { &note_sfx, .22f, .08f, 9 }, { &note_sfx, .24f, .16f, 12 }},
    [S_HEART] = {{ &note_sfx, .22f, 0, 4 }, { &note_sfx, .20f, .10f, 9 }}, [S_HURT] = {{ &flat_sfx, .30f, 0, 0 }, { &beat_sfx, .5f, 0, 0 }}, [S_LAST] = {{ &beat_sfx, .70f, 0, 0 }, { &beat_sfx, .5f, .20f, -2 }, { &beat_sfx, .70f, .85f, 0 }, { &beat_sfx, .5f, 1.05f, -2 }}, [S_CASH] = {{ &coin_sfx, .16f, 0, 0 }, { &coin_sfx, .14f, .08f, 3 }},
    [S_TRAIN] = {{ &charge_sfx, .34f, 0, 0 }, { &blast_sfx, .40f, .02f, 0 }, { &whoosh_sfx, .5f, .05f, 0 }}, [S_JUMP] = {{ &boing_sfx, .38f, 0, 0 }}, [S_WET] = {{ &splash_sfx, .50f, 0, 0 }}, [S_FLY] = {{ &flutter_sfx, .42f, 0, 0 }, { &whoosh_sfx, .3f, 0, -3 }}, [S_THUNK] = {{ &bonk_sfx, .60f, 0, 0 }, { &blast_sfx, .34f, 0, 0 }}, [S_ICE] = {{ &grit_sfx, .34f, 0, 0 }, { &puff_sfx, .4f, .01f, 3 }, { &grit_sfx, .2f, .07f, 4 }}, [S_BIRD] = {{ &caw_sfx, .16f, 0, 0 }, { &caw_sfx, .14f, .16f, -2 }, { &flutter_sfx, .3f, .05f, 3 }},
    [S_BLINK] = {{ &whoosh_sfx, .55f, 0, 5 }}, [S_BEND] = {{ &whoosh_sfx, .5f, 0, 2 }}, [S_SAY] = {{ &peg_sfx, .2f, 0, 9 }}, [S_AWARD] = {{ &note_sfx, .22f, 0, 7 }, { &note_sfx, .22f, .09f, 12 }, { &note_sfx, .22f, .18f, 16 }, { &spark_sfx, .10f, .30f, 12 }},
    [S_MURMUR] = {{ &murmur_sfx, .30f, 0, 0 }}, [S_CHIRP] = {{ &bird_sfx, .05f, 0, 0 }, { &bird_sfx, .045f, .10f, 3 }, { &bird_sfx, .035f, .19f, 1 }}, [S_CRICKET] = {{ &cricket_sfx, .035f, 0, 0 }, { &cricket_sfx, .035f, .12f, 0 }, { &cricket_sfx, .03f, .24f, 0 }}, [S_BREEZE] = {{ &breeze_sfx, .28f, 0, 0 }},
};
static struct { const MoteSfx *s; float v, t, p; } s_wait[16]; static uint32_t s_srng = 77; static float srnd(void) { s_srng = s_srng * 1664525u + 1013904223u; return (s_srng >> 8) / 16777216.0f; }      /* its own dice: sounds never change a match */
static void sfxp(int id, float v, float semi) { for (int i = 0; i < 4 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; const float p = powf(2, (l->semi + semi) / 12); if (l->at <= 0) { syn_play(l->s, l->v * v, p); continue; } for (int j = 0; j < 16; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; s_wait[j].p = p; break; } } }
static void sfx(int id, float v) { sfxp(id, v, 0); }
static void sfxd(int id, float v, float later) { const Layer *l = SND[id]; for (int i = 0; i < 4 && l[i].s; i++) for (int j = 0; j < 16; j++) if (!s_wait[j].s) { s_wait[j].s = l[i].s; s_wait[j].v = l[i].v * v; s_wait[j].t = l[i].at + later; s_wait[j].p = powf(2, l[i].semi / 12.0f); break; } }
/* ---- recordings, mixed in over the recipes */
#define CLIPS 8
typedef struct { const int8_t *d; uint32_t at, step, end; int32_t g, lp, was, fade; } Clip;      /* at, step, end: 1/4096 of a sample; lp 256 as recorded, less is duller; fade: over how many samples it dies away */
static Clip s_clip[CLIPS], s_new[CLIPS]; static volatile uint8_t s_nasked, s_nbegun;
static void clip(const MoteSound *m, float v, float pitch, float dull, float secs) {
    const uint8_t h = s_nasked; if ((uint8_t)(h - s_nbegun) >= CLIPS || v <= 0) return; Clip *c = &s_new[h % CLIPS]; const float r = (m->rate ? m->rate : 22050) / 22050.0f; float n = m->count - 2; if (secs > 0 && secs * 22050 * r < n) n = secs * 22050 * r;
    c->d = (const int8_t *)m->pcm; c->at = 0; c->step = (uint32_t)(4096 * r * pitch); c->end = (uint32_t)n << 12; c->g = (int32_t)(v * 256); c->lp = (int32_t)(256 * (1 - dull)); c->was = 0; c->fade = secs > 0 ? (int32_t)(n * .5f) : 1; __sync_synchronize(); s_nasked = (uint8_t)(h + 1);
}
static int clip_fill(int16_t *out, int n) {
    syn_fill(out, n);
    while (s_nbegun != s_nasked) { __sync_synchronize(); int k = 0; for (int i = 0; i < CLIPS; i++) { if (!s_clip[i].d) { k = i; break; } if (s_clip[i].end - s_clip[i].at < s_clip[k].end - s_clip[k].at) k = i; } s_clip[k] = s_new[s_nbegun % CLIPS]; s_nbegun++; }
    for (int i = 0; i < CLIPS; i++) { Clip *c = &s_clip[i]; if (!c->d) continue;
        for (int j = 0; j < n; j++) { if (c->at >= c->end) { c->d = 0; break; } const uint32_t p = c->at >> 12; const int32_t f = c->at & 4095, left = (int32_t)((c->end >> 12) - p); int32_t v = (c->d[p] * (4096 - f) + c->d[p + 1] * f) >> 4; c->at += c->step;      /* 8 bits to 16 */
            c->was += ((v - c->was) * c->lp) >> 8; v = (c->was * c->g) >> 8; if (left < c->fade) v = (int32_t)((int64_t)v * left / c->fade); v += out[j]; out[j] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); } }
    return n;
}
#define MUSIC_LOUD .40f      /* against the game's sounds; 1 is as loud as they are */
#define PLACE_LOUD .14f      /* the sounds of the place, against the same */
#include "crowdlow.h"
#include "music.inc"
static void sound_start(void) { syn_start(); music_dip = .6f; music_start(clip_fill); music_want = 0; }
static struct { const MoteSound *m; float v, p, dull, t; } s_late[4]; static void sfx_later(const MoteSound *m, float v, float p, float dull, float t) { for (int j = 0; j < 4; j++) if (!s_late[j].m) { s_late[j].m = m; s_late[j].v = v; s_late[j].p = p; s_late[j].dull = dull; s_late[j].t = t; return; } }
static const MoteSound *one_of(const MoteSound *const *l, int n) { static uint8_t was; int i = (int)(srnd() * n); if (i >= n) i = n - 1; if (i == was) i = (i + 1) % n; was = (uint8_t)i; return l[i]; }      /* never the same twice running */
/* ---- strokes, ground and shoes */
static void sfx_hit(int shot, float speed, float q, int smash, int far) {      /* shot 1 flat 2 topspin 3 slice 4 lob; speed in metres a second; q: how well it was hit */
    /* six clean strikes for every shot (the ones he chose): how hard, how high and how dull it sounds tells the shots apart. No noise is added */
    static const MoteSound *const HIT[6] = { &hit1_snd, &hit2_snd, &hit3_snd, &hit4_snd, &hit5_snd, &hit6_snd };
    const float v = (far ? .55f : 1) * cl(.50f + speed * .017f, .5f, 1), p = (.96f + srnd() * .08f) * cl(1.0f + (speed - 24) * .004f, .92f, 1.07f), dull = far ? .45f : 0; const MoteSound *m = one_of(HIT, 6);
    if (q < .42f) { clip(m, .60f * v, p * .78f, .5f, .07f); return; }                     /* off the frame: short and dead */
    if (smash) { clip(m, 1.0f * v, p * .90f, dull * .6f, 0); return; }
    if (shot == 3) { clip(m, .66f * v, p * 1.08f, dull + .15f, .10f); return; } if (shot == 4) { clip(m, .62f * v, p * .93f, dull + .2f, 0); return; }
    clip(m, .84f * v * (q > .95f ? 1.18f : 1), p * (shot == 2 ? 1.03f : 1), q > .7f ? dull : dull + .25f, 0);      /* well timed it cracks; late, it is duller */
}
static void sfx_ground(int surf, float v) {                                   /* in the order of the surfaces in play.inc: hard, clay, grass, a hall */
    static const MoteSound *const BALL[2] = { &hard1_snd, &hard2_snd }; const float p = .95f + srnd() * .1f; const MoteSound *m = one_of(BALL, 2);
    clip(m, (surf == 1 ? .56f : surf == 2 ? .50f : .60f) * v, p * (surf == 1 ? .93f : surf == 2 ? .86f : 1), surf == 1 ? .3f : surf == 2 ? .55f : 0, 0); if (surf == 3) { sfx_later(m, .14f * v, p, .5f, .075f); sfx_later(m, .06f * v, p, .7f, .16f); }      /* softer ground, softer sound; indoors, the walls answer */
}
/* ---- the crowd */
static void ohh(float much) { if (much <= 0) return; static uint8_t k; k ^= 1; const float p = .97f + srnd() * .07f; clip(k ? &ohh1_snd : &ohh2_snd, .34f * fminf(much, 1.2f), p, 0, 1.1f + much); }      /* so close: a point let go */
static void applaud(float much) { if (much <= 0) return; much = fminf(much, 1.6f); const float p = .97f + srnd() * .06f; clip(&claps_snd, .24f + .30f * much, p, .1f, 1.0f + much * 1.6f); if (much > .85f) clip(&yeah_snd, .22f * much, p, .1f, 0); if (much > 1.3f) { sfx_later(&yeah_snd, .26f, p * 1.09f, 0, .35f); sfx_later(&claps_snd, .38f, p * 1.12f, 0, .5f); } }
static void sfx_tick(float dt) {
    for (int j = 0; j < 16; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { syn_play(s_wait[j].s, s_wait[j].v, s_wait[j].p); s_wait[j].s = 0; }
    for (int j = 0; j < 4; j++) if (s_late[j].m && (s_late[j].t -= dt) <= 0) { clip(s_late[j].m, s_late[j].v, s_late[j].p, s_late[j].dull, 0); s_late[j].m = 0; }
}
