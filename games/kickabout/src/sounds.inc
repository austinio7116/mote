/* Sounds: real recordings only (assets/make_clips.py says which). The crowd is only heard when something happens: a loop of it sounded like the same two chords for ever. */
#include "kick1.h"
#include "kick2.h"
#include "kick3.h"
#include "kick4.h"
#include "shot1.h"
#include "shot2.h"
#include "netting.h"
#include "post.h"
#include "pip.h"
#include "peep.h"
#include "roar.h"
#include "ohh.h"
#define CLIPS 8
typedef struct { const int8_t *d; uint32_t at, step, end; int32_t g, lp, was, wait; } Clip;      /* at, step, end: 1/4096 of a sample; lp: 256 as recorded, less is duller */
static Clip s_clip[CLIPS], s_new[CLIPS]; static volatile uint8_t s_asked, s_begun; static uint32_t s_seed2 = 99; static int s_quiet;
static float srnd(void) { s_seed2 = s_seed2 * 1664525u + 1013904223u; return (s_seed2 >> 8) * (1 / 16777216.f); }      /* its own dice: sounds never change a match */
static void clip(const MoteSound *m, float v, float pitch, float dull, float later) { const uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= CLIPS || v <= 0 || s_quiet) return; Clip *c = &s_new[h % CLIPS]; const float r = (m->rate ? m->rate : 22050) / 22050.f; c->d = (const int8_t *)m->pcm; c->at = 0; c->step = (uint32_t)(4096 * r * pitch); c->end = (uint32_t)(m->count - 2) << 12; c->g = (int32_t)(v * 256); c->lp = (int32_t)(256 * (1 - dull)); c->was = 0; c->wait = (int32_t)(later * 22050); __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
static int fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); int k = 0; for (int i = 0; i < CLIPS; i++) { if (!s_clip[i].d) { k = i; break; } if (s_clip[i].end - s_clip[i].at < s_clip[k].end - s_clip[k].at) k = i; } s_clip[k] = s_new[s_begun % CLIPS]; s_begun++; }
    memset(out, 0, (size_t)n * sizeof *out);
    for (int i = 0; i < CLIPS; i++) { Clip *c = &s_clip[i]; if (!c->d) continue; for (int j = 0; j < n; j++) { if (c->wait > 0) { c->wait--; continue; } if (c->at >= c->end) { c->d = 0; break; } const uint32_t p = c->at >> 12; const int32_t f = c->at & 4095; int32_t v = (c->d[p] * (4096 - f) + c->d[p + 1] * f) >> 4; c->at += c->step; c->was += ((v - c->was) * c->lp) >> 8; v = ((c->was * c->g) >> 8) + out[j]; out[j] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); } } return n; }
static void snd_kick(float v) { static const MoteSound *const K[4] = { &kick1_snd, &kick2_snd, &kick3_snd, &kick4_snd }; static int was; int k = (int)(srnd() * 4) & 3; if (k == was) k = (k + 1) & 3; was = k; clip(K[k], .25f + .45f * v, .92f + .16f * srnd(), .5f - .4f * fminf(v, 1), 0); }
static void snd_menu(int pick) { clip(&kick2_snd, pick ? .5f : .28f, pick ? 1.1f : 1.35f, pick ? 0 : .3f, 0); }
static float near_ball(void) { const float d = len2(B.x - s_cx, B.y - s_cy); return d < 80 ? 1 : .5f; }
static int s_run; static void run_event(int e, float v), rp_event(int e);
static void event(int e, float v) {
    rp_event(e); if (s_run) run_event(e, v);
    const float q = near_ball(); switch (e) {
    case E_KICK: snd_kick(v * q); break; case E_THROW: break; case E_TOUCH: snd_kick(.12f * q + (v > .8f ? .2f : 0)); break; case E_HEAD: clip(&kick3_snd, .4f * q, 1.3f, .4f, 0); break; case E_TACKLE: snd_kick(.45f * q); break;
    case E_SHOT: clip(srnd() < .5f ? &shot1_snd : &shot2_snd, .75f * q + .15f * v, .95f + .1f * srnd(), 0, 0); break; case E_BOUNCE: snd_kick(.10f * q); break;
    case E_SAVE: clip(&shot1_snd, .5f, .8f, .5f, 0); clip(&ohh_snd, .32f + .2f * v, .97f + .06f * srnd(), 0, .1f); mote->rumble(.25f, 60); break; case E_POST: clip(&post_snd, .7f, 1, 0, 0); clip(&ohh_snd, .5f, 1.03f, 0, .1f); mote->rumble(.4f, 80); break; case E_NEAR: clip(&ohh_snd, .45f, .97f + .06f * srnd(), 0, 0); break; case E_PENMISS: clip(&ohh_snd, .4f, 1, 0, 0); break;
    case E_NET: clip(&netting_snd, .7f, 1, 0, 0); break; case E_GOAL: { const int mine = D_[0].cpu == D_[1].cpu || !D_[(int)v].cpu; clip(&roar_snd, mine ? .80f : .34f, 1, mine ? 0 : .3f, .08f); if (mine) mote->rumble(.6f, 260); s_wild = mine ? 4.5f : 2; clip(&peep_snd, .22f, 1, 0, .7f); } break;
    case E_FOUL: clip(&pip_snd, .42f, 1, 0, .05f); if (v >= 0) mote->rumble(.3f, 60); break; case E_WHISTLE: clip(&pip_snd, .36f, 1, 0, 0); break; case E_HALF: clip(&pip_snd, .38f, 1, 0, 0); clip(&peep_snd, .36f, 1, 0, .42f); break; case E_FULL: clip(&pip_snd, .38f, 1, 0, 0); clip(&pip_snd, .38f, 1, 0, .4f); clip(&peep_snd, .38f, 1, 0, .8f); clip(&roar_snd, .3f, 1, .2f, 1); break; default: break; } }
