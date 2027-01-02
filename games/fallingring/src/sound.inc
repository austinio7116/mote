/* What is heard: real recordings (assets/sounds.py says which), each with its pitch, its loudness and how dull the distance makes it, and the hall they all ring in (hall.inc).
 * The game leaves a request; the voices belong to the sound side. */
#include "clips.h"
#include "hall.inc"
enum { NV = 10, NASK = 16 }; typedef struct { const Clip *c; uint32_t at; float gain, step, frac, dull, y, wet; int16_t a, b; int8_t ix; uint8_t round; } Voice; static Voice s_v[NV];
static struct { const Clip *c; float gain, step, dull, wet; } s_ask[NASK]; static volatile uint8_t s_asked, s_begun; static float s_hum = 1, s_humto = 1, s_pop, s_duck = 1, s_humstep = 1;      /* humstep: the hum of each place at its pitch */
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
/* dull: 1 beside you, towards 0 far off. wet: how much of it goes into the hall */
static void ask(const Clip *c, float gain, float pitch, float dull, float wet) { const uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= NASK || gain < .01f) return; const int q = h % NASK; s_ask[q].c = c; s_ask[q].gain = gain * c->gain; s_ask[q].step = pitch * c->rate; s_ask[q].dull = clampf_(dull, .06f, 1); s_ask[q].wet = wet; __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
static void begin_voice(Voice *v, const Clip *c, float gain, float step, float dull, float wet) { s_pop += v->c ? v->y * v->gain : 0; memset(v, 0, sizeof *v); v->gain = gain; v->step = step; v->dull = dull; v->wet = wet; v->a = v->b = c->p; v->ix = c->ix; v->c = c; }
static void mix_voice(Voice *v, float *dry, float *wet, int n, float k0, float k1) {
    const Clip *c = v->c; const uint8_t *d = c->d; uint32_t at = v->at; int a = v->a, b = v->b, ix = v->ix; float f = v->frac, y = v->y, g = v->gain * k0; const float dg = v->gain * (k1 - k0) / n, w = v->wet;
    for (int i = 0; i < n; i++) { for (f += v->step; f >= 1; f -= 1) { if (at >= c->n) { if (!v->round) { s_pop += y * g; v->c = 0; return; } at = 0; } const int q = d[at >> 1] >> ((at & 1) << 2) & 15, s = IMA[ix]; at++; int e = s >> 3; if (q & 4) e += s; if (q & 2) e += s >> 1; if (q & 1) e += s >> 2; a = b; b = q & 8 ? b - e : b + e; if (b > 32767) b = 32767; else if (b < -32768) b = -32768; ix += IMAX[q & 7]; if (ix < 0) ix = 0; else if (ix > 88) ix = 88; }
        y += (a + (b - a) * f - y) * v->dull; const float o = y * g; g += dg; dry[i] += o; wet[i] += o * w; }
    v->at = at; v->a = (int16_t)a; v->b = (int16_t)b; v->ix = (int8_t)ix; v->frac = f; v->y = y; }
static int snd_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); const int q = s_begun % NASK; int b = 1; uint32_t old = 0; for (int i = 1; i < NV; i++) { if (!s_v[i].c) { b = i; break; } if (s_v[i].at > old) { old = s_v[i].at; b = i; } } begin_voice(&s_v[b], s_ask[q].c, s_ask[q].gain, s_ask[q].step, s_ask[q].dull, s_ask[q].wet); __sync_synchronize(); s_begun++; }
    if (!s_v[0].c) { begin_voice(&s_v[0], c_hum, c_hum[0].gain, c_hum[0].rate, 1, 0); s_v[0].round = 1; }
    s_v[0].step = c_hum[0].rate * s_humstep; float m[64], w[64]; for (int o = 0; o < n; o += 64) { const int c = n - o > 64 ? 64 : n - o; memset(m, 0, sizeof m); memset(w, 0, sizeof w); const float h0 = s_hum; s_hum += (s_humto - s_hum) * .004f; mix_voice(&s_v[0], m, w, c, h0, s_hum); for (int i = 1; i < NV; i++) if (s_v[i].c) mix_voice(&s_v[i], m, w, c, 1, 1);
        float top = 1; for (int i = 0; i < c; i++) { m[i] += hall(w[i]) + s_pop; s_pop *= .97f; const float z = fabsf(m[i]); if (z > top) top = z; } if (fabsf(s_pop) < 1) s_pop = 0;
        const float want = top * s_duck > 30000 ? 30000 / top : s_duck + (1 - s_duck) * .012f, was = s_duck; s_duck = want;      /* many at once: all a little quieter, instead of a crackle */
        for (int i = 0; i < c; i++) out[o + i] = (int16_t)clampf_(m[i] * (was < want ? was : want + (was - want) * (i < 8 ? 1 - i * .125f : 0)), -32000, 32000); }
    return n; }
/* one of several takes, never the same twice running, each time a little different */
#define TAKE(c, N, gain, pitch, dull) do { static int l_; int q_ = (int)(rndf_() * N); if (q_ >= N) q_ = N - 1; if (q_ == l_) q_ = (q_ + 1) % N; l_ = q_; ask(&c[q_], (gain) * (.82f + .18f * rndf_()), (pitch) * (.96f + .08f * rndf_()), dull, .28f); } while (0)
static float rndf_(void) { static uint32_t s = 77; s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; }      /* of its own, so that what is heard never changes the place */
static float s_nextstep, s_legs; 
/* from a place: quieter and duller the farther it is */
#define FROM(c, N, gain, X, Y) do { const float dx_ = (X) - me.x, dy_ = (Y) - me.y, d_ = sqrtf(dx_ * dx_ + dy_ * dy_), k_ = 1 / (1 + d_ * .16f); TAKE(c, N, (gain) * k_, 1, .15f + .85f * k_); } while (0)
#define FROMP(c, N, gain, pitch, X, Y) do { const float dx_ = (X) - me.x, dy_ = (Y) - me.y, d_ = sqrtf(dx_ * dx_ + dy_ * dy_), k_ = 1 / (1 + d_ * .16f); TAKE(c, N, (gain) * k_, pitch, .15f + .85f * k_); } while (0)
