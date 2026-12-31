/* Real recordings (design/clips.py says which), several takes of whatever repeats, played by a small mixer. The game only leaves a request;
 * the voices belong to the sound side, which may be running at the same moment. */
#include "clips.h"
#define VOICES 8
#define ASK 16
typedef struct { const Clip_ *c; uint32_t at, left; float gain, step, frac, loud; int16_t a, b; int8_t ix; uint8_t id, was; } Voice;      /* at: the bit to read next, left: samples still to come, was: the last code and the direction of the one before */
static Voice s_v[VOICES]; static float s_pop, s_duck = 1; static struct { const Clip_ *c; float gain, step; uint8_t id; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun; static uint8_t s_since[SX_N], s_last[SX_N];
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static void voice_begin(int q) {      /* a free voice, else the faintest */
    int b = 0; for (int i = 0; i < VOICES; i++) { if (!s_v[i].c) { b = i; break; } if (s_v[i].loud < s_v[b].loud) b = i; }
    Voice *v = &s_v[b]; if (v->c) s_pop += (v->a + (v->b - v->a) * v->frac) * v->gain;      /* what is cut short dies away over a moment instead of clicking */
    memset(v, 0, sizeof *v); v->gain = s_ask[q].gain; v->step = s_ask[q].step; v->id = s_ask[q].id; v->loud = 1e9f; v->ix = s_ask[q].c->ix; v->at = s_ask[q].c->at * 8; v->left = s_ask[q].c->n; __sync_synchronize(); v->c = s_ask[q].c;
}
static HOT void voice_mix(Voice *v, float *out, int n) {
    uint32_t at = v->at, left = v->left, was = v->was; int a = v->a, b = v->b, ix = v->ix; float f = v->frac, top = 0; const float st = v->step, g = v->gain;
    for (int i = 0; i < n; i++) {
        for (f += st; f >= 1; f -= 1) { if (!left) { v->c = 0; return; } left--; const uint8_t *const d = SND_ + (at >> 3); const uint32_t k = CODE_[was][(d[0] | d[1] << 8) >> (at & 7) & 63]; at += k >> 4; const int c = k & 15, s = IMA[ix]; was = (was & 8) << 1 | c; int e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2; a = b; b = c & 8 ? b - e : b + e; if (b > 32767) b = 32767; else if (b < -32768) b = -32768; ix += IMAX[c & 7]; if (ix < 0) ix = 0; else if (ix > 88) ix = 88; }
        const float o = (a + (b - a) * f) * g; out[i] += o; const float z = o < 0 ? -o : o; if (z > top) top = z;
    }
    v->at = at; v->left = left; v->was = (uint8_t)was; v->a = (int16_t)a; v->b = (int16_t)b; v->ix = (int8_t)ix; v->frac = f; v->loud = top > v->loud * .8f || v->loud > 1e8f ? top : v->loud * .8f;
}
static int snd_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); voice_begin(s_begun % ASK); __sync_synchronize(); s_begun++; }
    float m[64]; for (int o = 0; o < n; o += 64) {
        const int c = n - o > 64 ? 64 : n - o; memset(m, 0, sizeof m); for (int i = 0; i < VOICES; i++) if (s_v[i].c) voice_mix(&s_v[i], m, c);
        float top = 1; for (int i = 0; i < c; i++) { m[i] += s_pop; s_pop *= .97f; const float z = m[i] < 0 ? -m[i] : m[i]; if (z > top) top = z; } if (s_pop < 1 && s_pop > -1) s_pop = 0;
        const float want = top * s_duck > 30000 ? 30000 / top : s_duck + (1 - s_duck) * .012f, was = s_duck; s_duck = want;      /* many at once: all a little quieter, instead of a crackle */
        for (int i = 0; i < c; i++) { const float z = m[i] * (was < want ? was : want + (was - want) * (i < 8 ? 1 - i * .125f : 0)); out[o + i] = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); } }
    return n;
}
static uint16_t s_heard[SX_N];      /* for the desk */
static void sfx(int id, float v) {
    static const uint8_t GAP_[SX_N] = { [SX_STEP] = 7, [SX_ZAP] = 5, [SX_BURN] = 9, [SX_SWING] = 5, [SX_SWINGBIG] = 8, [SX_GRUNT] = 40, [SX_GRUNT2] = 40, [SX_QUAKE] = 10, [SX_THUNDER] = 20, [SX_FALL] = 8 };
    if (v < .03f || !SOUND[id].n || s_since[id] < GAP_[id] + 1 || (uint8_t)(s_asked - s_begun) >= ASK) return; s_since[id] = 0; s_heard[id]++; if (v > 1.1f) v = 1.1f;
    int t = SOUND[id].n > 1 ? (s_last[id] + 1 + rnd() % (SOUND[id].n - 1)) % SOUND[id].n : 0; s_last[id] = t; const Clip_ *c = &TAKE[SOUND[id].at + t]; const int q = s_asked % ASK;      /* never the same take twice in a row */
    s_ask[q].c = c; s_ask[q].gain = v * c->gain; s_ask[q].step = c->rate * (id >= SX_ROUND && id <= SX_WIN ? 1 : 1 + rns() * .035f); s_ask[q].id = id; __sync_synchronize(); s_asked++;
}
static void snd_start(void) { memset(s_since, 200, sizeof s_since); mote->audio_set_stream(snd_fill); }
static void snd_step(void) { for (int i = 0; i < SX_N; i++) if (s_since[i] < 250) s_since[i]++; }
