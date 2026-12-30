/* What everything sounds like: real recordings (design/sounds.py says which), played by a small mixer of the game's: each at its pitch, duller, quieter and later the farther away it is.
 * The game only leaves a request; the voices belong to the sound side, which may be running at the same moment. */
#include "clips.h"
#ifdef MOTE_HOST
#define SND_HOT __attribute__((noinline))
#else
#define SND_HOT __attribute__((noinline, section(".ramtext.clip")))      /* runs from memory, not flash */
#endif
#define VOICES 9
#define ASK 16
typedef struct { const Clip *c; uint32_t at; float gain, step, frac, dull, y, loud; int16_t a, b; int8_t ix; uint8_t id, rank, dying; } Voice;
static Voice s_v[VOICES]; static float s_pop, s_level = 1, s_low = 1, s_lowto = 1;
static struct { const Clip *c; float gain, step, dull; uint8_t id, rank; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun, s_quiet;
static const int16_t IMA[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const int8_t IMAX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
/* how much a sound matters: when all voices are busy the least one makes room, and nothing makes room for a lesser one */
static int rank_of(int id) { return id <= SX_BOW || id == SX_BOOM || id == SX_WIN || id == SX_LOSE || id == SX_HURT ? 3 : id == SX_BODY || id == SX_HEAD || id == SX_DOWN || id == SX_GLASS || id == SX_CRASH || id == SX_CHUTE || id == SX_WHIZ || id == SX_THUNDER || id == SX_PLANE ? 2 : (id >= SX_GRASS && id <= SX_WATER) || id == SX_CLOTH || id == SX_FAR || id == SX_BWOOD || id == SX_BSTONE || id == SX_RICO ? 0 : 1; }
static void clip_begin(int q) {
    int b = -1, same = 0, old = -1; float w = 1e9f; const int rk = s_ask[q].rank;
    for (int i = 0; i < VOICES; i++) { const Voice *v = &s_v[i]; if (!v->c) { if (w >= 0) { b = i; w = -1; } continue; } if (v->id == s_ask[q].id && !v->dying) { same++; if (old < 0 || v->at > s_v[old].at) old = i; } if (v->rank <= rk) { const float k = v->rank * 20000 + v->loud; if (k < w) { w = k; b = i; } } }
    if (same >= (s_ask[q].id == SX_BOOM ? 2 : 3)) b = old; if (b < 0) return;      /* three of a kind at once are enough, and two explosions: the oldest makes room */
    if (s_ask[q].id <= SX_FARBIG || s_ask[q].id == SX_BOOM) for (int i = 0; i < VOICES; i++) { Voice *o = &s_v[i]; if (o->c && i != b && (o->id <= SX_FARBIG || (o->id == SX_BOOM && s_ask[q].id == SX_BOOM)) && o->at > 700 && o->loud < s_ask[q].gain * 16000) o->dying = 1; }      /* a new shot pushes down the tails of those before it: every blow stands out, a fight is never one long roar */
    Voice *v = &s_v[b]; if (v->c) s_pop += v->y * v->gain;      /* what is cut short dies away over a moment instead of clicking */
    memset(v, 0, sizeof *v); v->gain = s_ask[q].gain; v->step = s_ask[q].step; v->dull = s_ask[q].dull; v->id = s_ask[q].id; v->rank = (uint8_t)rk; v->loud = v->gain * 9000; v->ix = s_ask[q].c->ix; v->c = s_ask[q].c;
}
static SND_HOT void clip_mix(Voice *v, float *out, int n) {
    const uint8_t *d = v->c->d; uint32_t at = v->at; const uint32_t end = v->c->n; int a = v->a, b = v->b, ix = v->ix; float f = v->frac, y = v->y, top = 0, g = v->gain; const float st = v->step, k = v->dull, dg = v->dying ? 0.9986f : 1;
    for (int i = 0; i < n; i++) {
        for (f += st; f >= 1; f -= 1) { if (at >= end) { v->c = 0; s_pop += y * g; return; } const int c = d[at >> 1] >> ((at & 1) << 2) & 15, s = IMA[ix]; at++; int e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2; a = b; b = c & 8 ? b - e : b + e; if (b > 32767) b = 32767; else if (b < -32768) b = -32768; ix += IMAX[c & 7]; if (ix < 0) ix = 0; else if (ix > 88) ix = 88; }
        y += (a + (b - a) * f - y) * k; g *= dg; const float o = y * g; out[i] += o; const float z = o < 0 ? -o : o; if (z > top) top = z;
    }
    v->at = at; v->a = (int16_t)a; v->b = (int16_t)b; v->ix = (int8_t)ix; v->frac = f; v->y = y; v->gain = g; v->loud = top > v->loud * .8f ? top : v->loud * .8f; if (v->dying && g < 0.004f) v->c = 0;
}
static int clip_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); clip_begin(s_begun % ASK); __sync_synchronize(); s_begun++; }
    if (s_quiet) { for (int i = 0; i < VOICES; i++) if (s_v[i].c && (s_v[i].id == SX_PLANE || s_v[i].id == SX_FLAP)) s_v[i].dying = 1; s_quiet = 0; }
    float m[64], q[64]; for (int o = 0; o < n; o += 64) { const int c = n - o > 64 ? 64 : n - o; memset(m, 0, sizeof m); memset(q, 0, sizeof q);
        int big = 0; for (int i = 0; i < VOICES; i++) if (s_v[i].c) { if (s_v[i].id == SX_BOOM && s_v[i].loud > 7000) big = 1; clip_mix(&s_v[i], s_v[i].rank >= 3 ? m : q, c); }
        s_lowto = big ? 0.45f : 1; const float w0 = s_low; s_low += (s_lowto - s_low) * (big ? 0.12f : 0.012f);      /* under an explosion the small things step back for a moment */
        float top = 1; for (int i = 0; i < c; i++) { m[i] += q[i] * (w0 + (s_low - w0) * i * (1 / 64.0f)) + s_pop; s_pop *= .97f; const float z = m[i] < 0 ? -m[i] : m[i]; if (z > top) top = z; } if (s_pop < 1 && s_pop > -1) s_pop = 0;
        const float want = top * s_level > 30000 ? 30000 / top : s_level + (1 - s_level) * .012f, was = s_level; s_level = want;      /* many at once: all of them a little quieter, instead of a crackle */
        for (int i = 0; i < c; i++) { const float z = m[i] * (was < want ? was : want + (was - want) * (i < 8 ? 1 - i * .125f : 0)); out[o + i] = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); } }
    return n;
}
static uint32_t s_sr = 0x1234567; static float sfrnd(void) { s_sr ^= s_sr << 13; s_sr ^= s_sr >> 17; s_sr ^= s_sr << 5; return (s_sr & 0xFFFF) * (1 / 65536.0f); }      /* its own chance: a sound never changes a match */
static struct { float t, v, p, k; uint8_t id, on; } s_later[14]; static float s_since[SX_N][2]; static uint8_t s_last[SX_N];
#ifdef MOTE_HOST
int g_sfx_n[SX_N], g_sfx_f;
#endif
static float gap_of(int id) { return id <= SX_BOW ? 0.05f : id == SX_FAR || id == SX_FARBIG ? 0.24f : id == SX_BWOOD || id == SX_BSTONE ? 0.14f : id == SX_BODY ? 0.06f : id == SX_WHIZ || id == SX_RICO ? 0.35f : id == SX_HURT ? 0.18f : id == SX_CORK || id == SX_BANDAGE ? 1 : id == SX_CLOTH ? 0.25f : id == SX_CRASH || id == SX_WINDOW ? 0.3f : id == SX_BREAK ? 0.12f : 0.03f; }
static void clip_ask(int id, float v, float p, float dull) {
    const uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= ASK) return; const int q = h % ASK, n = FIRST[id + 1] - FIRST[id]; int k = 0; if (n > 1) { k = (s_last[id] + 1 + (int)(sfrnd() * (n - 1))) % n; s_last[id] = (uint8_t)k; }      /* never the same recording twice in a row */
    const Clip *c = &CLIP[FIRST[id] + k]; s_ask[q].c = c; s_ask[q].gain = v * c->gain; s_ask[q].step = p * c->rate; s_ask[q].dull = dull; s_ask[q].id = (uint8_t)id; s_ask[q].rank = (uint8_t)rank_of(id); __sync_synchronize(); s_asked = (uint8_t)(h + 1);
#ifdef MOTE_HOST
    g_sfx_n[id]++; if (getenv("ISLE_SFXLOG")) fprintf(stderr, "SFX %.2f %d %.2f f%d\n", g_time, id, v, g_sfx_f);
#endif
}
/* far: 0 beside you .. 1 at the edge of hearing; wait: seconds until it is heard; semi: pitch */
static void sfx_play(int id, float v, float semi, float far, float wait) {
    if (v < 0.03f) return; const int other = far > 0; float *s = &s_since[id][other]; if (wait <= 0 && *s < (other && id <= SX_BOW ? 0.13f : gap_of(id))) return;      /* the shots of others stay countable, yours are never left out */ *s = 0;
    const int fixed = id == SX_WIN || id == SX_LOSE || id == SX_TASK || id == SX_OK || id == SX_LOCK; const float p = exp2f((semi + (fixed ? 0 : (sfrnd() * 2 - 1) * 0.55f)) / 12), k = far < 0.04f ? 1 : 1 / (1 + far * 6); if (!fixed) v *= 1 - 0.14f * sfrnd(); wait += far * 0.35f;
    if (wait < 0.02f) { clip_ask(id, v, p, k); return; } for (int j = 0; j < 14; j++) if (!s_later[j].on) { s_later[j].on = 1; s_later[j].id = (uint8_t)id; s_later[j].t = wait; s_later[j].v = v; s_later[j].p = p; s_later[j].k = k; return; }
}
void sfx(int id, float v) { sfx_play(id, v, 0, 0, 0); }
void sfx_in(int id, float v, float semi, float wait) { sfx_play(id, v, semi, 0, wait); }
void sfx_at(int id, Vec3 p, float v) {
    const float d = v3_len(v3_sub(p, ME->pos)); float reach = id <= SX_BOW || id == SX_BOOM ? 170 : id >= SX_GRASS && id <= SX_LAND ? 24 : id == SX_BWOOD || id == SX_BSTONE || id == SX_RICO ? 40 : id == SX_CRASH || id == SX_BREAK || id == SX_TREE ? 90 : 55; if (d > reach) return;
    float semi = 0; if (id < SX_BOW && d > 45) { const int big = id == SX_SHOTGUN || id == SX_SNIPER || id == SX_REVOLVER || id == SX_LAUNCH; semi = big ? 0 : id == SX_PISTOL ? 1 : id == SX_LMG ? -3 : id == SX_SMG ? 2 : -1; id = big ? SX_FARBIG : SX_FAR; v *= 1.5f; } else if (id == SX_BOOM && d > 60) { id = SX_BOOMFAR; v *= 1.8f; }
    sfx_play(id, v * (1 - d / reach) * (d < 5 ? 1 : 0.25f + 3.75f / d), semi, id >= SX_FAR && id <= SX_FARBIG ? 0.13f + d / 500 : d / 170, 0);
}
void sfx_quiet(void) { s_quiet = 1; }      /* the plane is left, the flight is over */
static void sfx_tick(float dt) {
#ifdef MOTE_HOST
    g_sfx_f++;
#endif
    for (int i = 0; i < SX_N; i++) { s_since[i][0] += dt; s_since[i][1] += dt; }
    for (int j = 0; j < 14; j++) if (s_later[j].on && (s_later[j].t -= dt) <= 0) { s_later[j].on = 0; clip_ask(s_later[j].id, s_later[j].v, s_later[j].p, s_later[j].k); }
}
