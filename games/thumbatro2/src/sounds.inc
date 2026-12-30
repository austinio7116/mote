/* What is heard. Cards, chips and coins are real recordings (assets/*.wav, cut by design/make_sounds.py; where each comes from: design/SOURCES.md); the few notes are .sfx recipes in assets/, played by synth.inc.
 * A sound that comes often has several recordings, which take turns and change a little in speed. */
#include "move1.h"
#include "move2.h"
#include "move3.h"
#include "move4.h"
#include "pick1.h"
#include "pick2.h"
#include "pick3.h"
#include "pick4.h"
#include "drop1.h"
#include "drop2.h"
#include "drop3.h"
#include "drop4.h"
#include "deal1.h"
#include "deal2.h"
#include "deal3.h"
#include "deal4.h"
#include "play1.h"
#include "play2.h"
#include "play3.h"
#include "play4.h"
#include "count1.h"
#include "count2.h"
#include "count3.h"
#include "count4.h"
#include "coin1.h"
#include "coin2.h"
#include "coin3.h"
#include "total1.h"
#include "shuffle1.h"
#include "tear1.h"
#include "take1.h"
#include "take2.h"
#include "ok1.h"
#include "ok2.h"
#include "note.sfx.h"
#include "bass.sfx.h"
#include "knock.sfx.h"
#include "synth.inc"
enum { S_MOVE, S_PICK, S_DROP, S_DEAL, S_PLAY, S_BASE, S_MULT, S_JOKER, S_TOTAL, S_WIN, S_LOSE, S_PACK, S_TAKE, S_NO, S_SHUFFLE, S_OK, S_COIN, NSND };
static struct { const MoteSound *p; float hz, v, t; } s_wait[24];      /* p 0: a note of hz; hz of a recording: its speed */
static MoteSound s_ring[8]; static MoteSfx s_nring[8]; static int s_ringn, s_nringn;
static void rec(const MoteSound *p, float speed, float v) { MoteSound *m = &s_ring[s_ringn++ & 7]; *m = *p; m->rate = (uint16_t)((p->rate ? p->rate : 22050) * speed); mote->audio_play(m, v); }
static void tone(const MoteSfx *p, float hz, float v) { MoteSfx *m = &s_nring[s_nringn++ & 7]; *m = *p; if (hz > 0) m->base_freq = sqrtf(hz / 3532 - .001f); syn_play(m, v); }
static void later(const MoteSound *p, float hz, float v, float t) { if (t <= 0) { if (p) rec(p, hz, v); else tone(&note_sfx, hz, v); return; } for (int i = 0; i < 24; i++) if (s_wait[i].t <= 0) { s_wait[i].p = p; s_wait[i].hz = hz; s_wait[i].v = v; s_wait[i].t = t; return; } }
static float any(float a, float b) { static uint32_t r = 5; r = r * 1664525u + 1013904223u; return a + (b - a) * (float)(r >> 16) / 65536.f; }      /* a little different each time */
enum { E_MOVE, E_PICK, E_DROP, E_DEAL, E_PLAY, E_COUNT, E_COIN, E_TOTAL, E_SHUFFLE, E_TEAR, E_TAKE, E_OK, NE };
static const MoteSound *const BANK[NE][4] = {
    { &move1_snd, &move2_snd, &move3_snd, &move4_snd },
    { &pick1_snd, &pick2_snd, &pick3_snd, &pick4_snd },
    { &drop1_snd, &drop2_snd, &drop3_snd, &drop4_snd },
    { &deal1_snd, &deal2_snd, &deal3_snd, &deal4_snd },
    { &play1_snd, &play2_snd, &play3_snd, &play4_snd },
    { &count1_snd, &count2_snd, &count3_snd, &count4_snd },
    { &coin1_snd, &coin2_snd, &coin3_snd },
    { &total1_snd },
    { &shuffle1_snd },
    { &tear1_snd },
    { &take1_snd, &take2_snd },
    { &ok1_snd, &ok2_snd } };
static const uint8_t BANKN[NE] = { 4, 4, 4, 4, 4, 4, 3, 1, 1, 1, 2, 2 };
static const MoteSound *one(int e) { static uint8_t last[NE]; const int n = BANKN[e]; if (n > 1) last[e] = (uint8_t)((last[e] + 1 + (int)any(0, n - 1.01f)) % n); return BANK[e][last[e]]; }      /* never the same recording twice in a row */
static int s_total;      /* the worth of the hand just played */
static void sfx(int id, int step) {
    if (!s_opt.sound) return;
    switch (id) {
    case S_MOVE: rec(one(E_MOVE), any(.96f, 1.05f), .16f); break;
    case S_PICK: rec(one(E_PICK), any(.98f, 1.05f), .5f); break;
    case S_DROP: rec(one(E_DROP), any(.95f, 1.02f), .58f); break;
    case S_DEAL: for (int i = 0; i < 4; i++) later(one(E_DEAL), any(.97f, 1.05f), .34f, .06f + i * .08f); break;
    case S_PLAY: rec(one(E_PLAY), any(.97f, 1.03f), .6f); break;
    case S_BASE: rec(one(E_COUNT), .92f + .03f * step, .5f); break;
    case S_MULT: rec(one(E_COUNT), .98f + .03f * step, .46f); tone(&knock_sfx, 0, .24f); break;
    case S_JOKER: rec(one(E_COUNT), 1.02f + .03f * step, .48f); later(0, 659, .13f, .001f); later(0, 988, .11f, .07f); break;
    case S_TOTAL: rec(one(E_PLAY), .85f, .6f); tone(&bass_sfx, 0, .3f); later(one(E_TOTAL), step ? 1.04f : 1, s_total < 100 ? .32f : .55f, .08f); break;
    case S_WIN: { static const float N[5] = { 523, 659, 784, 1047, 1319 }; for (int i = 0; i < 5; i++) later(0, N[i], i == 3 ? .26f : .2f, .02f + i * .11f + (i == 4 ? .02f : 0)); tone(&bass_sfx, 0, .28f); } break;
    case S_LOSE: later(0, 392, .2f, .05f); later(0, 330, .2f, .27f); later(0, 262, .24f, .52f); break;
    case S_PACK: later(one(E_TEAR), 1, .4f, .35f); for (int i = 0; i < 4; i++) later(one(E_DEAL), any(.97f, 1.05f), .32f, 1.0f + i * .09f); break;
    case S_TAKE: rec(one(E_TAKE), any(.98f, 1.03f), .42f); later(0, 523, .15f, .05f); later(0, 784, .15f, .14f); break;
    case S_NO: tone(&knock_sfx, 0, .42f); break;
    case S_SHUFFLE: rec(one(E_SHUFFLE), 1, .42f); break;
    case S_COIN: rec(one(E_COIN), .96f + .025f * step, .5f); break;
    case S_OK: rec(one(E_OK), 1, .32f); break;
    }
}
static void sound_start(void) { static int on; if (!on) { on = 1; syn_start(); } }
static void sound_tick(float dt) {
    for (int i = 0; i < 24; i++) if (s_wait[i].t > 0 && (s_wait[i].t -= dt) <= 0) { s_wait[i].t = 0; if (s_opt.sound) later(s_wait[i].p, s_wait[i].hz, s_wait[i].v, 0); }
}
