/* What each thing sounds like: real recordings (assets/make_clips.py says which), played by a small mixer of the game's: each at its pitch, duller and later the farther off it is.
 * The game only leaves a request; the voices belong to the sound side, which may be running at the same moment. */
#include "clips.h"
#ifdef MOTE_HOST
#define SND_HOT __attribute__((noinline))
#else
#define SND_HOT __attribute__((noinline, section(".ramtext.clip")))      /* runs from memory, not flash */
#endif
#define VOICES 10
#define ASK 16
typedef struct { const Clip *c; uint32_t at, end; float gain, step, frac, dull, y, fade, dfade; int16_t a, b; int8_t ix; uint8_t id; float loud; } Voice;
static Voice s_v[VOICES]; static float s_pop, s_duck = 1;
static struct { const Clip *c; float gain, step, dull, secs; uint8_t id; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun, s_hush = 255;
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static void clip_begin(int q) {
    int b = -1, same = 0, old = 0; float w = 1e9f; for (int i = 0; i < VOICES; i++) { if (!s_v[i].c) { if (b < 0 || s_v[b].c) { b = i; w = -1; } continue; } if (s_v[i].id == s_ask[q].id) { same++; if (s_v[i].at >= s_v[old].at || s_v[old].id != s_ask[q].id) old = i; } if (s_v[i].loud * s_v[i].fade < w) { w = s_v[i].loud * s_v[i].fade; b = i; } }
    if (same >= 3) b = old;      /* three of a kind at once are enough: the oldest makes room. Else a free voice, or the faintest */
    Voice *v = &s_v[b]; if (v->c) s_pop += v->y * v->gain * v->fade;      /* what is cut short dies away over a moment instead of clicking */
    memset(v, 0, sizeof *v); v->gain = s_ask[q].gain; v->step = s_ask[q].step; v->dull = s_ask[q].dull; v->id = s_ask[q].id; v->loud = v->gain * 8000; v->fade = 1; if (s_ask[q].secs > 0) v->dfade = 1 / (s_ask[q].secs * 22050); v->end = s_ask[q].c->n; v->ix = s_ask[q].c->ix; v->c = s_ask[q].c;
}
static SND_HOT void clip_mix(Voice *v, float *out, int n) {
    const uint8_t *d = v->c->d; uint32_t at = v->at; const uint32_t end = v->end; int a = v->a, b = v->b, ix = v->ix; float f = v->frac, y = v->y, fade = v->fade, top = 0; const float st = v->step, k = v->dull, g = v->gain, df = v->dfade;
    for (int i = 0; i < n; i++) {
        for (f += st; f >= 1; f -= 1) { if (at >= end) { v->c = 0; s_pop += y * g * fade; return; } const int c = d[at >> 1] >> ((at & 1) << 2) & 15, s = IMA[ix]; at++; int e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2; a = b; b = c & 8 ? b - e : b + e; if (b > 32767) b = 32767; else if (b < -32768) b = -32768; ix += IMAX[c & 7]; if (ix < 0) ix = 0; else if (ix > 88) ix = 88; }
        y += (a + (b - a) * f - y) * k; const float o = y * g * fade; out[i] += o; const float z = o < 0 ? -o : o; if (z > top) top = z; if (df > 0 && (fade -= df) <= 0) { v->c = 0; return; }
    }
    v->at = at; v->a = (int16_t)a; v->b = (int16_t)b; v->ix = (int8_t)ix; v->frac = f; v->y = y; v->fade = fade; v->loud = top > v->loud * .8f ? top : v->loud * .8f;
}
static int clip_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); clip_begin(s_begun % ASK); __sync_synchronize(); s_begun++; }
    if (s_hush != 255) { for (int i = 0; i < VOICES; i++) if (s_v[i].c && s_v[i].id == s_hush && s_v[i].dfade <= 0) s_v[i].dfade = 1 / 3300.0f; s_hush = 255; }
    float m[64]; for (int o = 0; o < n; o += 64) { const int c = n - o > 64 ? 64 : n - o; memset(m, 0, sizeof m); for (int i = 0; i < VOICES; i++) if (s_v[i].c) clip_mix(&s_v[i], m, c);
        float top = 1; for (int i = 0; i < c; i++) { m[i] += s_pop; s_pop *= .97f; const float z = m[i] < 0 ? -m[i] : m[i]; if (z > top) top = z; } if (s_pop < 1 && s_pop > -1) s_pop = 0;
        const float want = top * s_duck > 30000 ? 30000 / top : s_duck + (1 - s_duck) * .012f, was = s_duck; s_duck = want;      /* many at once: all of them a little quieter, instead of a crackle */
        for (int i = 0; i < c; i++) { float z = m[i] * (was < want ? was : want + (was - want) * (i < 8 ? 1 - i * .125f : 0)); out[o + i] = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); } }
    return n;
}
#define MUSIC_LOUD .40f      /* against the game's sounds; 1 is as loud as they are */
#include "music.inc"
static void syn_start(void) { music_start(clip_fill); music_want = 0; }

/* the clip, how loud, its pitch in semitones, the least time before the same sound again, and a little change of pitch each time (or none) */
static const struct { const Clip *c; float v; int8_t semi; float gap; uint8_t vary; } SND[SX_N] = {
    [SX_LASER] = { &laser_c, 1, 0, .05f, 1 }, [SX_HLASER] = { &hlaser_c, 1, 0, .05f, 1 }, [SX_PULSE] = { &pulse_c, 1, 0, .05f, 1 }, [SX_ION] = { &ion_c, 1, 0, .05f, 1 },
    [SX_CANNON] = { &cannon_c, 1, 0, .05f, 1 }, [SX_AC30] = { &ac30_c, 1, 0, .05f, 1 }, [SX_GAUSS] = { &gauss_c, 1, 0, .05f, 1 }, [SX_MG] = { &mgun_c, 1, 0, .5f, 1 },      /* one recording is a whole burst */
    [SX_MISSILE] = { &launch_c, 1, 0, .10f, 1 }, [SX_LRM] = { &launch_c, .9f, -2, .12f, 1 }, [SX_FLAME] = { &flame_c, 1, 0, .85f, 1 },
    [SX_BOOM] = { &boom_c, 1, 0, .07f, 1 }, [SX_BIGBOOM] = { &bigboom_c, 1, 0, .15f, 1 }, [SX_HIT] = { &crunch_c, 1, 0, .14f, 1 }, [SX_GLANCE] = { &ricochet_c, 1, 0, .30f, 1 }, [SX_BREAK] = { &torn_c, 1, 0, .10f, 1 },
    [SX_STEP] = { &stride_c, 1, 0, .40f, 1 }, [SX_TURN] = { &turning_c, 1, 0, .8f, 1 }, [SX_FALL] = { &wreck_c, 1, 0, .25f, 1 }, [SX_CRUMBLE] = { &collapse_c, 1, 0, .25f, 1 }, [SX_FAR] = { &faraway_c, 1, 0, 1, 1 },
    [SX_SHUTDOWN] = { &sink_c, 1, 0, .1f, 0 }, [SX_START] = { &rise_c, 1, 0, .1f, 0 }, [SX_WARN] = { &siren_c, 1, 0, .1f, 0 }, [SX_LOCK] = { &locked_c, 1, 0, .1f, 0 }, [SX_SCAN] = { &locked_c, .7f, -5, .1f, 0 },
    [SX_CLICK] = { &snap_c, 1, 0, .03f, 0 }, [SX_RADIO] = { &snap_c, .9f, -7, .1f, 0 }, [SX_EMPTY] = { &snap_c, 1, -12, .1f, 0 }, [SX_OK] = { &snap_c, 1.1f, -3, .1f, 0 }, [SX_COIN] = { &snap_c, 1, 4, .1f, 0 }, [SX_NO] = { &snap_c, 1, -9, .1f, 0 },
    [SX_WIN] = { &rise_c, .8f, 3, .1f, 0 }, [SX_LOSE] = { &sink_c, 1, -3, .1f, 0 },
};
static struct { float t, v, p, k; uint8_t id, on; } s_wait[16]; static float s_since[SX_N][2];
static float semis(float n) { return powf(2, n / 12); }
static void clip_ask(int id, float v, float p, float dull, float secs) { const uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= ASK) return; const int q = h % ASK; s_ask[q].c = SND[id].c; s_ask[q].gain = v * SND[id].c->gain; s_ask[q].step = p * SND[id].c->rate; s_ask[q].dull = dull; s_ask[q].secs = secs; s_ask[q].id = (uint8_t)id; __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
/* pitch in semitones; far 0 beside you .. 1 at the edge of hearing */
void sfx_play(int id, float vol, float semi, float far) {
    if (vol < 0.03f || !SND[id].c) return; if (vol > 1.2f) vol = 1.2f;
    const int off = far > 0.05f; float *s = &s_since[id][off]; if (*s < (off && id <= SX_BOOM ? fmaxf(SND[id].gap * 2, 0.15f + far * 1.2f) : off && id == SX_STEP ? 0.75f : SND[id].gap)) return; *s = 0;      /* a far battle is single thuds, not a carpet of them */
               /* the same sound piled on itself is just noise; somebody else's gun does not silence yours */
    const float p = semis(SND[id].semi + semi - far * 2 + (SND[id].vary ? srnd() * 0.6f : 0)), k = far < 0.05f ? 1 : 1 / (1 + far * 9);      /* no two shots quite alike */
    if (far < 0.1f) { clip_ask(id, vol * SND[id].v, p, k, id == SX_BOOM && semi > 1 ? 0.8f : id == SX_STEP ? 0.95f : 0); return; }
    for (int j = 0; j < 16; j++) if (!s_wait[j].on) { s_wait[j].on = 1; s_wait[j].id = (uint8_t)id; s_wait[j].t = far * 0.9f; s_wait[j].v = vol * SND[id].v; s_wait[j].p = p; s_wait[j].k = k; break; }      /* and sound takes its time to arrive */
}
void sfx(int id, float vol) { sfx_play(id, vol, 0, 0); }
void sfx_hush(int id) { s_hush = (uint8_t)id; }
static float s_contact;      /* seconds until the fight counts as over, for the music */
void sfx_at2(int id, Vec3 p, float vol, float semi) { if (id <= SX_FLAME) s_contact = 12; const float d = v3_len(v3_sub(p, PLAYER->pos)), f = clampf(d / 520, 0, 1); if (f < 1) sfx_play(id, vol * (1 - f) * (d < 30 ? 1 : 18 / d + 0.4f), semi, f); }
void sfx_at(int id, Vec3 p, float vol) { sfx_at2(id, p, vol, 0); }
void sfx_tick(float dt) {
    for (int i = 0; i < SX_N; i++) { s_since[i][0] += dt; s_since[i][1] += dt; }
    for (int j = 0; j < 16; j++) if (s_wait[j].on && (s_wait[j].t -= dt) <= 0) { clip_ask(s_wait[j].id, s_wait[j].v, s_wait[j].p, s_wait[j].k, s_wait[j].id == SX_BOOM ? 1.1f : 0); s_wait[j].on = 0; }
}
