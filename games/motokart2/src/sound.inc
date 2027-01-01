/* MotoKart 2: the sounds. All of them are real recordings (assets/make_clips.py cuts them, design/SOURCES.md lists them), played by a small mixer of the game's own:
 *  - single sounds: S_BUMP, S_BELL ..., each with one to three takes, never the same pitch twice;
 *  - steady ones, B_ENGINE and the tyres on each kind of ground: never a loop, but short pieces from random places of the recording, faded one into the next.
 *    The engine is cut at its strokes: each piece is five to nine strokes long and hands over exactly on a stroke, at the speed the kart is doing.
 * The game only leaves requests; the voices belong to the sound side, which may be running at the same moment. */
#include "clips.h"
#ifdef MOTE_HOST
#define SND_HOT __attribute__((noinline))
#else
#define SND_HOT __attribute__((noinline, section(".ramtext.clip")))      /* runs from memory, not flash */
#endif
#define HZ 22050.0f
#define BLK 64
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static uint32_t s_srng = 0x77123u; static float srnd01(void) { s_srng = s_srng * 1664525u + 1013904223u; return (s_srng >> 8 & 0xFFFF) / 65536.0f; }

/* one place in a recording that is being read */
typedef struct { const uint8_t *d; uint32_t at, end; float frac, step; int16_t a, b; int8_t ix; } Head;
/* adds n samples, the loudness going evenly from g0 to g1, made duller by k; returns how many there were */
static SND_HOT int head_mix(Head *h, float *out, int n, float g0, float g1, float k, float *yy) {
    const uint8_t *d = h->d; uint32_t at = h->at; const uint32_t end = h->end; int a = h->a, b = h->b, ix = h->ix, i; float f = h->frac, y = *yy, g = g0; const float st = h->step, dg = (g1 - g0) / n;
    for (i = 0; i < n; i++) {
        for (f += st; f >= 1; f -= 1) { if (at >= end) goto done; const int c = d[at >> 1] >> ((at & 1) << 2) & 15, s = IMA[ix]; at++; int e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2; a = b; b = c & 8 ? b - e : b + e; if (b > 32767) b = 32767; else if (b < -32768) b = -32768; ix += IMAX[c & 7]; if (ix < 0) ix = 0; else if (ix > 88) ix = 88; }
        y += (a + (b - a) * f - y) * k; out[i] += y * g; g += dg;
    }
done: h->at = at; h->a = (int16_t)a; h->b = (int16_t)b; h->ix = (int8_t)ix; h->frac = f; *yy = y; return i;
}

/* ---- single sounds ---- */
#define VOICES 8
#define ASK 16
typedef struct { Head h; float gain, dull, y, loud; uint8_t on, id; } Voice;
static Voice s_v[VOICES]; static float s_pop, s_duck = 1, s_give = 1;
static struct { uint8_t id, clip; float gain, step, dull; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun;
static void voice_begin(int q) {
    int b = 0, same = 0, old = -1; float w = 1e9f;
    for (int i = 0; i < VOICES; i++) { if (!s_v[i].on) { if (w > -1) { w = -1; b = i; } continue; } if (s_v[i].id == s_ask[q].id) { same++; if (old < 0 || s_v[i].h.at > s_v[old].h.at) old = i; } if (s_v[i].loud < w) { w = s_v[i].loud; b = i; } }
    if (same >= 2) b = old;      /* two of a kind at once are enough: the older makes room. Else a free voice, or the faintest */
    Voice *v = &s_v[b]; if (v->on) s_pop += v->y * v->gain;      /* what is cut short dies away over a moment instead of clicking */
    const Clip *c = &CLIP[s_ask[q].clip]; memset(v, 0, sizeof *v); v->h.d = c->d; v->h.end = c->n; v->h.ix = c->ix; v->h.step = s_ask[q].step * c->rate; v->gain = s_ask[q].gain * c->gain; v->dull = s_ask[q].dull; v->loud = v->gain; v->id = s_ask[q].id; v->on = 1;
}

/* ---- steady sounds ---- */
#define NRIVAL 2
enum { ST_OWN, ST_RIV, ST_TYRE = ST_RIV + NRIVAL, ST_SLIDE, NSTEADY };
typedef struct { Head h; float y, dy; int16_t j, till; uint8_t on; } Piece;
typedef struct { Piece p[2]; float gain, rate, bright, fade; uint8_t cur, bank, last[6], nl; } Steady;
static Steady s_st[NSTEADY]; static volatile uint8_t s_beat; static uint8_t s_beat0; static int s_still;      /* the game's heart: when it stops (the console's own menu is open), the engine stops too */
static volatile struct { float gain, rate, bright; uint8_t bank; } s_want[NSTEADY];      /* what the game asks for: loudness, strokes a second (engine) or speed 1 = as recorded, how bright 0..1 */
static void piece_begin(Steady *s, int k) {
    const Bank *b = &BANK[s->bank]; Piece *p = &s->p[k]; int j = 0, len = b->n; float best = 9;
    if (s->bank == B_ENGINE) {
        len = 5 + (int)(srnd01() * 4.9f);
        for (int t = 0; t < 10; t++) { const int c = (int)(srnd01() * (b->n - 1)); if (c + len + 3 >= b->n || (c < b->join && c + len + 3 >= b->join)) continue; float d = fabsf(b->m[c].hz * .2f / s->rate - 1); for (int l = 0; l < 6; l++) if (abs(c - s->last[l]) < 7) d += 1; if (d < best) { best = d; j = c; } }
        s->last[s->nl++ % 6] = (uint8_t)j; p->till = (int16_t)(j + len);
    } else { len = 3 + (int)(srnd01() * 1.9f); int c = 0; for (int t = 0; t < 6; t++) { c = (int)(srnd01() * (b->n - len - 3)); if (c < 0) c = 0; if (abs(c - s->last[0]) > 2) break; } j = c; s->last[0] = (uint8_t)j; p->till = (int16_t)(j + len); }
    const Place *m = &b->m[j]; p->h = (Head){ b->c.d, m->at, b->c.n, 0, 0, m->p, m->p, (int8_t)m->ix }; p->j = (int16_t)j; p->y = p->dy = m->p; p->on = 1;
}
static float piece_step(const Steady *s, const Piece *p) { const Bank *b = &BANK[s->bank]; return s->bank == B_ENGINE ? s->rate / (b->m[p->j].hz * .2f) * b->c.rate : s->rate * b->c.rate; }
static void steady_mix(int i, float *out, float give) {
    Steady *s = &s_st[i]; const float g0 = s->gain, w = s_still > 5000 ? 0 : s_want[i].gain;
    if (s_want[i].bank != s->bank && g0 < .02f) { s->bank = s_want[i].bank; s->p[0].on = s->p[1].on = 0; s->rate = s_want[i].rate; }
    if (g0 < .003f && w < .003f) { s->gain = 0; s->p[0].on = s->p[1].on = 0; return; }
    if (!s->p[s->cur].on) { s->rate = s_want[i].rate; s->bright = s_want[i].bright; piece_begin(s, s->cur); }
    const float to = s_want[i].bank == s->bank ? w : 0; s->gain += (to - g0) * (to > g0 ? .035f : .05f); s->rate += (s_want[i].rate - s->rate) * .05f; s->bright += (s_want[i].bright - s->bright) * .05f;
    const Bank *b = &BANK[s->bank]; static float raw[BLK]; const int eng = s->bank == B_ENGINE;
    for (int k = 0; k < 2; k++) { Piece *p = &s->p[k]; if (!p->on) continue;
        p->h.step = piece_step(s, p); const uint32_t turn = b->m[p->till].at; const int now = s->cur == k; int off = BLK;
        if (now && p->h.at + p->h.frac + BLK * p->h.step >= turn) { off = (int)((turn - (p->h.at + p->h.frac)) / p->h.step); off = off < 0 ? 0 : off > BLK - 1 ? BLK - 1 : off; }
        /* how far into its fade: in over the first piece of the way, out after `turn` */
        const float over = eng ? 1.6f * 5 * BANK[B_ENGINE].c.rate * HZ / b->m[p->j].hz : 1.5f * 384;
        #define LEVEL(x) ({ const float in = mote_clampf(((x) - b->m[p->j].at) / over, 0, 1), ou = mote_clampf(1 - ((x) - (float)turn) / over, 0, 1); eng ? in * in * (3 - 2 * in) * ou * ou * (3 - 2 * ou) : sqrtf(in * ou); })
        const float x0 = p->h.at + p->h.frac, l0 = LEVEL(x0), l1 = LEVEL(x0 + BLK * p->h.step), amp = b->c.gain * give, B = s->bright;
        memset(raw, 0, sizeof raw); if (head_mix(&p->h, raw, BLK, l0 * g0 * amp, l1 * s->gain * amp, 1, &p->y) < BLK) p->on = 0;
        float y = p->dy; if (y > 3000 || y < -3000) y = 0; for (int n = 0; n < BLK; n++) { y += (raw[n] - y) * .28f; out[n] += y + (raw[n] - y) * B; } p->dy = y;      /* off the gas it is darker */
        if (!now && l1 <= 0) p->on = 0;
        if (off < BLK) { const int o = k ^ 1; piece_begin(s, o); Piece *q = &s->p[o]; q->h.step = piece_step(s, q); s->cur = (uint8_t)o;      /* the next piece starts within this block, exactly on the stroke */
            float l = mote_clampf((BLK - off) * q->h.step / over, 0, 1); l = eng ? l * l * (3 - 2 * l) : sqrtf(l); if (head_mix(&q->h, out + off, BLK - off, 0, l * s->gain * amp, 1, &q->y) < BLK - off) q->on = 0; break; }
    }
}
static int16_t s_buf[BLK]; static uint8_t s_left;
static void block_make(void) {      /* the next 64 samples */
    while (s_begun != s_asked) { __sync_synchronize(); voice_begin(s_begun % ASK); __sync_synchronize(); s_begun++; }
    if (s_beat != s_beat0) { s_beat0 = s_beat; s_still = 0; } else if (s_still < 100000) s_still += BLK;
    static float m[BLK], t[BLK]; float big = 0; memset(m, 0, sizeof m);
    for (int i = 0; i < VOICES; i++) { Voice *v = &s_v[i]; if (!v->on) continue; memset(t, 0, sizeof t); if (head_mix(&v->h, t, BLK, v->gain, v->gain, v->dull, &v->y) < BLK) { v->on = 0; s_pop += v->y * v->gain; } float top = 0; for (int q = 0; q < BLK; q++) { m[q] += t[q]; const float z = fabsf(t[q]); if (z > top) top = z; } v->loud = top / 32000 > v->loud * .8f ? top / 32000 : v->loud * .8f; if (top > big) big = top; }
    const float want = 1 - .45f * mote_clampf(big / 5000, 0, 1); s_give += (want - s_give) * (want < s_give ? .30f : .012f);      /* the engine and the tyres step back while something happens */
    static float l1, l2; memset(t, 0, sizeof t); for (int i = 0; i < NSTEADY; i++) steady_mix(i, t, s_give);
    for (int i = 0; i < BLK; i++) { l1 += (t[i] - l1) * .58f; l2 += (l1 - l2) * .58f; m[i] += l2; }      /* what is heard all the time has no hiss on top */
    float top = 1; for (int i = 0; i < BLK; i++) { m[i] += s_pop; s_pop *= .97f; const float z = fabsf(m[i]); if (z > top) top = z; } if (fabsf(s_pop) < 1) s_pop = 0;
    const float lim = top * s_duck > 26000 ? 26000 / top : s_duck + (1 - s_duck) * .012f, was = s_duck; s_duck = lim;      /* many at once: all of them a little quieter, instead of a crackle */
    for (int i = 0; i < BLK; i++) s_buf[i] = (int16_t)mote_clampf(m[i] * (was < lim ? was : lim + (was - lim) * (i < 8 ? 1 - i * .125f : 0)), -32000, 32000);
}
static int sound_fill(int16_t *out, int n) {
    for (int o = 0; o < n;) { if (!s_left) { block_make(); s_left = BLK; } const int c = n - o < s_left ? n - o : s_left; memcpy(out + o, s_buf + BLK - s_left, (size_t)c * 2); s_left = (uint8_t)(s_left - c); o += c; }
    return n;
}

/* ---- the game's side ---- */
static float s_heardat[S_COUNT_]; static uint8_t s_take[S_COUNT_]; static struct { float t, g, semi; uint8_t id; } s_later[8]; static float s_clock;
/* loudness 0..1; pitch in semitones; far 0 beside you .. 1 at the edge of hearing: quieter is up to the caller, duller is done here */
static void snd_at(int id, float gain, float semi, float far) {
    if (gain < .03f || s_clock - s_heardat[id] < SND[id].gap) return; const uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= ASK) return; s_heardat[id] = s_clock;
#ifdef MOTE_HOST
    if (getenv("SNDLOG")) fprintf(stderr, "SND %.2f %d %.2f %.1f %.2f\n", s_clock, id, gain, semi, far);
#endif
    int k = 0; if (SND[id].n > 1) { k = (int)(srnd01() * (SND[id].n - 1)); if (k >= s_take[id]) k++; s_take[id] = (uint8_t)k; }      /* never the same take twice in a row */
    const float v = SND[id].vary * (srnd01() * 2 - 1); const int q = h % ASK; s_ask[q].id = (uint8_t)id; s_ask[q].clip = (uint8_t)(SND[id].at + k); s_ask[q].gain = (gain > 1.3f ? 1.3f : gain) * (1 - .15f * srnd01() * (SND[id].vary > 0)); s_ask[q].step = powf(2, (semi + v) / 12); s_ask[q].dull = 1 / (1 + far * 6); __sync_synchronize(); s_asked = (uint8_t)(h + 1);
}
static void snd(int id, float gain) { snd_at(id, gain, 0, 0); }
static void snd_later(int id, float gain, float semi, float t) { for (int i = 0; i < 8; i++) if (s_later[i].t <= 0) { s_later[i].t = t; s_later[i].g = gain; s_later[i].semi = semi; s_later[i].id = (uint8_t)id; return; } }
static void snd_quiet(void) { for (int i = 0; i < NSTEADY; i++) s_want[i].gain = 0; }
static void snd_start(void) { for (int i = 0; i < S_COUNT_; i++) s_heardat[i] = -99; }
static void snd_tick(float dt) { s_beat++; s_clock += dt; for (int i = 0; i < 8; i++) if (s_later[i].t > 0 && (s_later[i].t -= dt) <= 0) snd_at(s_later[i].id, s_later[i].g, s_later[i].semi, 0); }
