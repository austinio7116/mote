/* Struck things. A sound is a handful of notes that start at once (or a moment later) and die away, and nothing else: no hiss anywhere. The notes are 4 bytes each (src/rings.h, made by design/rings.py, which also checks this against rebuild.py sample by sample).
 * A note is a point going round a circle that shrinks: four multiplications and two additions a sample. The game only leaves a request; the voices belong to the sound side, which may be running at the same moment. */
#ifdef MOTE_HOST
#define RING_HOT __attribute__((noinline))
#else
#define RING_HOT __attribute__((noinline, section(".ramtext.ring")))      /* runs from memory, not flash */
#endif
#include "rings.h"
#define RV 12
#define RCH 32      /* worked out this many samples at a time */
typedef struct { const uint8_t *b; float gain, pitch, dull; int wait; } RAsk;      /* gain 1: as loud as on the page it was chosen from; pitch: times higher; dull: how much of the top is taken off, 0 none */
typedef struct { float x, y, c, s, f, d; } RNote;
typedef struct { volatile uint8_t on; uint8_t cnt, live; int at, n; float glide; RAsk a; RNote z[RINGNOTES]; } RVoice;
static RVoice s_rv[RV];
static void ring_begin(const RAsk *a) {
    int b = 0; float w = 9; for (int i = 0; i < RV; i++) { if (!s_rv[i].on) { b = i; break; } const RVoice *v = &s_rv[i]; const float q = v->at < 0 ? 5 : v->a.gain * (1 - (float)v->at / v->n); if (q < w) { w = q; b = i; } }      /* a free voice, or the one nearest its end */
    RVoice *v = &s_rv[b]; v->a = *a; const uint8_t *p = a->b; v->n = p[0] << 6; v->cnt = p[1]; v->live = 0; v->at = -a->wait; v->glide = (int8_t)p[3] * 1.7328680f; v->on = 1;      /* 3 half tones in a tenth of a second, for each step of it */
}
static void ring_note(RVoice *v, int i) {
    const uint8_t *p = v->a.b + 4 + i * 4; const uint32_t q = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; const int kf = q & 1023, kd = q >> 10 & 63, ka = q >> 16 & 63, kp = q >> 22 & 31; RNote *z = &v->z[i];
    z->f = 60 * expf(kf * .0050486666f) * v->a.pitch; z->d = expf(-1 / (22050 * .0015f * expf(kd * .0894411048f)));
    float g = ka ? expf((ka - 63) * .086346940f) * v->a.gain : 0; if (z->f > 10800) g = 0; if (v->a.dull > 0 && z->f > 1200) g *= powf(1200 / z->f, v->a.dull);
    const float a = kp * .19634954f; z->x = g * cosf(a); z->y = -g * sinf(a); const float w = z->f * 2.8495171e-4f; z->c = z->d * cosf(w); z->s = z->d * sinf(w);
}
static RING_HOT void ring_run(RNote *z, float *o, int n) { float x = z->x, y = z->y; const float c = z->c, s = z->s; do { *o++ += x; const float t = x * c - y * s; y = x * s + y * c; x = t; } while (--n); z->x = x; z->y = y; }
static int ring_voice(RVoice *v, float *o, int n) {      /* 0 when it is over */
    if (v->at < 0) { const int w = -v->at < n ? -v->at : n; v->at += w; o += w; n -= w; if (!n) return 1; }
    if (n > v->n - v->at) n = v->n - v->at; float t[RCH]; memset(t, 0, n * 4); const int step = v->a.b[2] << 1;
    for (int i = 0; i < v->cnt; i++) {
        const int s = (v->a.b[7 + i * 4] >> 3) * step; int k = s - v->at; if (k >= n) continue; if (k >= 0) ring_note(v, i); else k = 0;
        RNote *z = &v->z[i]; const int m = n - k; if (fabsf(z->x) + fabsf(z->y) < 1e-5f) continue;
        if (v->glide) { const float c = v->glide, w = z->f * 6.2831853f * (expf(c * (v->at + k - s) / 22050.0f) * (expf(c * m / 22050.0f) - 1) / c) / m; z->c = z->d * cosf(w); z->s = z->d * sinf(w); }
        ring_run(z, t + k, m);
    }
    for (int i = 0; i < n; i++) { const int left = v->n - 1 - v->at - i; o[i] += left < 200 ? t[i] * left * (1 / 199.0f) : t[i]; }
    v->at += n; return v->at < v->n;
}
#define ASK 32
static RAsk s_ask[ASK]; static volatile uint8_t s_asked, s_begun;
static void ring_play(int r, float gain, float pitch, float dull, float wait) { const uint8_t h = s_asked; if (gain < .003f || (uint8_t)(h - s_begun) >= ASK) return; s_ask[h % ASK] = (RAsk){ RING[r].b, gain * RING[r].v, pitch, dull, (int)(wait * 22050) }; __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
/* Leaves brushed aside, the one sound here that is not struck: a soft shuffle in two sweeps, made of many small touches, with neither the low nor the sharp top of plain noise. */
static volatile float s_leafy; static struct { float gain, lo, hi, hi2, touch; int at, next; uint32_t r; } LF = { .r = 77 };
static void leafy(float v) { if (v > s_leafy) s_leafy = v; }
#define LEAFN 9900
static void leaf_mix(float *m, int n) {
    if (s_leafy > 0) { LF.gain = s_leafy; s_leafy = 0; LF.at = 0; LF.next = 0; } if (LF.gain <= 0) return;
    const float t = (float)LF.at / LEAFN, a = t < .46f ? t / .46f : 0, b = t > .38f ? (t - .38f) / .62f : 0, e = (4 * a * (1 - a) + 2.7f * b * (1 - b) * (1.5f - b)) * LF.gain * 1.15f;
    for (int i = 0; i < n; i++) {
        LF.r ^= LF.r << 13; LF.r ^= LF.r >> 17; LF.r ^= LF.r << 5; if (--LF.next <= 0) { LF.next = 130 + (int)(LF.r >> 23) * 2; LF.touch = .25f + (float)(LF.r & 255) * .0042f; }
        const float w = (float)(int32_t)LF.r * 4.6566e-10f; LF.hi += (w - LF.hi) * .55f; LF.hi2 += (LF.hi - LF.hi2) * .55f; LF.lo += (LF.hi2 - LF.lo) * .30f; LF.touch *= .9965f; m[i] += (LF.hi2 - LF.lo) * LF.touch * e; }
    if ((LF.at += n) >= LEAFN) LF.gain = 0;
}
static void ring_mix(float *m, int n) { while (s_begun != s_asked) { __sync_synchronize(); ring_begin(&s_ask[s_begun % ASK]); __sync_synchronize(); s_begun++; } memset(m, 0, n * 4); for (int i = 0; i < RV; i++) if (s_rv[i].on && !ring_voice(&s_rv[i], m, n)) s_rv[i].on = 0; leaf_mix(m, n); }
static int ring_fill(int16_t *out, int n) {
    float m[RCH]; for (int o = 0; o < n; o += RCH) { const int c = n - o > RCH ? RCH : n - o; ring_mix(m, c); for (int i = 0; i < c; i++) { float a = m[i], b = fabsf(a); if (b > .8f) { b = .8f + .2f * (1 - 1 / (1 + (b - .8f) * 5)); a = a < 0 ? -b : b; } out[o + i] = (int16_t)(a * 32600); } } return n;      /* several loud things at once are pressed together, never cut off flat */
}
#define MUSIC_LOUD .34f      /* against the game's sounds; 1 is as loud as they are */
#define PLACE_LOUD .07f      /* the sounds of the place, against the same */
#include "music.inc"
static void ring_start(void) { music_dip = .75f; music_start(ring_fill); music_want = 0; }
