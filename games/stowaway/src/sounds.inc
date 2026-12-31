/* What each thing sounds like. The background and the notes: amb.inc. Nearly everything else: foley.inc, made from the recipes chosen in design/recipes*.txt (design/fol_bake.py -> foley_notes.h).
 * Two are still recipes of the older kind (assets/<name>.sfx, played by synth.inc): the bounce and the spit. */
#include "synth.inc"
#include "leap.sfx.h"
#include "ding.sfx.h"
#include "splash.sfx.h"
#include "boing.sfx.h"
enum { S_STEP, S_JUMP, S_LEAP, S_LAND, S_THUD, S_LEDGE, S_LINE, S_PICK, S_ROPE, S_HOOK, S_SWING, S_HIT, S_STOMP, S_CLINK, S_HURT, S_BREAK, S_GLASS, S_BOOM, S_FUSE, S_TICK, S_BOING, S_FLAME, S_BOLT, S_BEAM, S_STEAM, S_SHOCK, S_SCRAPE, S_LATCH, S_CRACK, S_SPLASH, S_DROP, S_POUR, S_GULP, S_WARN, S_CROAK, S_COO, S_SPIT, S_FLAP, S_CLOTH, S_GROWL, S_ROAR, S_ALARM, S_SURGE, S_COIN, S_BIG, S_WIN, S_MOVE, S_CHOOSE, S_NO, S_LAMP, S_LIT, S_DUST, S_LOST, S_PRIZE, S_RISE, S_BLOOM, S_BLOOM2, S_FREEZE, S_ZAP, S_ARC, S_STILL, S_TOCK, S_WAKE, S_CORE, S_FULL, S_FLOAT, S_OVER, S_TAME, S_TENSE, S_SNAP, S_CORD, S_PULL, S_BURST, S_BLINK, S_SKIP, S_LEAN, S_ACROSS, S_WEIGHT, NSND };      /* THUD: a long fall. LEDGE, LINE: caught by hand. STEP: one foot a little louder than the other, always quiet */
#include "foley.inc"
#include "foley_notes.h"
#include "dust_notes.h"
/* The game only asks; the sound side begins them (as in synth.inc) */
static struct { uint8_t id; float v, up; } s_folask[16]; static volatile uint8_t s_folasked, s_folbegun; static float s_folb[32]; static int s_folhave;
static int sound_fill(int16_t *out, int n) {
    n = syn_fill(out, n); if (!s_fol) return n; while (s_folbegun != s_folasked) { __sync_synchronize(); const int a = s_folbegun % 16, id = s_folask[a].id; const __typeof__(&FOL[0]) q = fol_of(id); fol_begin(q->k, q->n, q->gain * s_folask[a].v, q->vary, s_folask[a].up); __sync_synchronize(); s_folbegun++; }
    for (int i = 0; i < n; i++) { if (!s_folhave) { memset(s_folb, 0, sizeof s_folb); fol_fill(s_folb); s_folhave = 32; } int v = out[i] + (int)(s_folb[32 - s_folhave--] * 16000), a = v < 0 ? -v : v; if (a > 22000) { a = 22000 + (a - 22000) / 3; if (a > 32000) a = 32000; v = v < 0 ? -a : a; } out[i] = (int16_t)v; } return n;
}
/* the room you are in: how long it rings, how dull its walls are, how much of it is heard */
static const float WALLS[12][3] = { { .74f, .6f, .22f }, { .84f, .4f, .36f }, { .78f, .5f, .28f }, { .89f, .4f, .42f }, { .76f, .62f, .26f }, { .88f, .55f, .38f }, { .86f, .22f, .36f }, { .92f, .6f, .46f }, { .8f, .5f, .2f }, { .84f, .55f, .3f }, { .6f, .7f, .12f }, { .8f, .55f, .28f } };
static void sound_start(void) { fol_memory(); fol_room(WALLS[0][0], WALLS[0][1], WALLS[0][2]); if (mote->audio_set_stream) mote->audio_set_stream(sound_fill); }
static float s_last[NSND], s_spitat;      /* the same sound twice in a moment is one sound */
static NOINL void sfx_up(int id, float v, float up) {
    if (s_last[id] > 0 && fabsf(s_time - s_last[id]) < .07f) return; s_last[id] = s_time; if (id == S_STEP) { static uint8_t foot; v = (foot ^= 1) ? 1.15f : .85f; } if (id == S_BOING) { syn_play(&boing_sfx, .15f * v); return; } if (id == S_SPIT) { syn_play(&leap_sfx, .09f * v); s_spitat = s_time + .03f; return; }
    const uint8_t h = s_folasked; if (!fol_of(id)->n || (uint8_t)(h - s_folbegun) >= 16) return; s_folask[h % 16].id = (uint8_t)id; s_folask[h % 16].v = v; s_folask[h % 16].up = up; __sync_synchronize(); s_folasked = (uint8_t)(h + 1);
}
static void sfx(int id, float v) { sfx_up(id, v, 1); }
static void sfx_tick(float dt) { (void)dt; if (s_spitat > 0 && s_time >= s_spitat) { s_spitat = 0; syn_play(&splash_sfx, .075f); } const int w = s_ambwant < 12 ? s_ambwant : 0; fol_room(WALLS[w][0], WALLS[w][1], WALLS[w][2]); }
