/* Recordings (clips.h), played by a small mixer. The game only leaves a request; the voices belong to the sound side, which may run at the same moment. */
#include "clips.h"
#define VOICES 8
#define ASK 16
typedef struct { const Clip *c; uint32_t at; float gain, step, frac, loud; int16_t a, b; int8_t ix; } Voice;
static Voice s_v[VOICES]; static float s_pop, s_duck = 1; static struct { const Clip *c; float gain, step; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun; static uint8_t s_since[SX_N], s_last[SX_N]; static uint32_t s_noise = 7;
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static void voice_begin(int q) {      /* a free voice, else the faintest */
    int b = 0; for (int i = 0; i < VOICES; i++) { if (!s_v[i].c) { b = i; break; } if (s_v[i].loud < s_v[b].loud) b = i; }
    Voice *v = &s_v[b]; if (v->c) s_pop += (v->a + (v->b - v->a) * v->frac) * v->gain;      /* what is cut short dies away over a moment instead of clicking */
    memset(v, 0, sizeof *v); v->gain = s_ask[q].gain; v->step = s_ask[q].step; v->loud = 1e9f; v->ix = s_ask[q].c->ix; __sync_synchronize(); v->c = s_ask[q].c;
}
static FK_HOT(voice_mix) void voice_mix(Voice *v, float *out, int n) {
    const uint8_t *d = v->c->d; uint32_t at = v->at; const uint32_t end = v->c->n; int a = v->a, b = v->b, ix = v->ix; float f = v->frac, top = 0; const float st = v->step, g = v->gain;
    for (int i = 0; i < n; i++) {
        for (f += st; f >= 1; f -= 1) {
            if (at >= end) { v->c = 0; return; }
            const int c = d[at >> 1] >> ((at & 1) << 2) & 15, s = IMA[ix]; at++; int e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2;
            a = b; b = c & 8 ? b - e : b + e; b = b > 32767 ? 32767 : b < -32768 ? -32768 : b; ix += IMAX[c & 7]; ix = ix < 0 ? 0 : ix > 88 ? 88 : ix;
        }
        const float o = (a + (b - a) * f) * g; out[i] += o; const float z = o < 0 ? -o : o; if (z > top) top = z;
    }
    v->at = at; v->a = (int16_t)a; v->b = (int16_t)b; v->ix = (int8_t)ix; v->frac = f; v->loud = top > v->loud * .8f || v->loud > 1e8f ? top : v->loud * .8f;
}
static int snd_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); voice_begin(s_begun % ASK); __sync_synchronize(); s_begun++; }
    float m[64];
    for (int o = 0; o < n; o += 64) {
        const int c = n - o > 64 ? 64 : n - o; memset(m, 0, sizeof m); for (int i = 0; i < VOICES; i++) if (s_v[i].c) voice_mix(&s_v[i], m, c);
        float top = 1; for (int i = 0; i < c; i++) { m[i] += s_pop; s_pop *= .97f; const float z = m[i] < 0 ? -m[i] : m[i]; if (z > top) top = z; }
        if (s_pop < 1 && s_pop > -1) s_pop = 0;
        const float want = top * s_duck > 30000 ? 30000 / top : s_duck + (1 - s_duck) * .012f, was = s_duck; s_duck = want;      /* many at once: all a little quieter, instead of a crackle */
        for (int i = 0; i < c; i++) { const float z = m[i] * (was < want ? was : want + (was - want) * (i < 8 ? 1 - i * .125f : 0)); out[o + i] = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); }
    }
    return n;
}
static void sfx(int id, float v) {
    if (v < .03f || s_since[id] < 4 || (uint8_t)(s_asked - s_begun) >= ASK) return;
    s_since[id] = 0; s_noise = s_noise * 1103515245u + 12345u; const int r = (int)(s_noise >> 16), n = CLIPS[id].n;
    const int t = n > 1 ? (s_last[id] + 1 + r % (n - 1)) % n : 0; s_last[id] = (uint8_t)t; const Clip *c = &TAKE[CLIPS[id].at + t]; const int q = s_asked % ASK;      /* never the same take twice in a row */
    s_ask[q].c = c; s_ask[q].gain = (v > 1.1f ? 1.1f : v) * c->gain; s_ask[q].step = c->rate * (1 + ((r >> 4) % 64 - 32) * .001f); __sync_synchronize(); s_asked++;
}
static void snd_start(void) { memset(s_since, 200, sizeof s_since); mote->audio_set_stream(snd_fill); }
static void snd_step(void) { for (int i = 0; i < SX_N; i++) if (s_since[i] < 250) s_since[i]++; }
