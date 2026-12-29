/* The guns. One layer of a recipe is a thin sound, and four at once are dear to make on a Thumby Color. So while the title shows, each gun's sound is made once, from up to six recipes
 * laid over each other, shaped to strike hard and fall away, pressed so that it sounds loud, with a little of the valley's echo; and kept packed (4 bits a sample). After that a shot costs next to nothing to play,
 * and many can sound at once, each a shade higher or lower than the last. */
#include "g_crack.sfx.h"
#include "g_punch.sfx.h"
#include "g_sub.sfx.h"
#include "g_zing.sfx.h"
#include "g_ring.sfx.h"
#include "g_zap.sfx.h"
#include "g_wump.sfx.h"
#include "g_rush.sfx.h"
#include "g_chill.sfx.h"
#include "g_roar.sfx.h"
#include "g_hiss.sfx.h"
#include "g_boom.sfx.h"
#include "g_rumb.sfx.h"
#include "g_frizz.sfx.h"
#include "g_snap.sfx.h"
#include "g_rise.sfx.h"
#include "g_glass.sfx.h"
#include "g_scrap.sfx.h"
enum { S_RAIL = 100, S_PLASMA, S_LAUNCH, S_FROST, S_FIRE, S_ARC, S_LANCE, S_CHARGE, S_SPLAT, S_XSMALL, S_XBIG, S_SAW, S_HORN, S_VOID, S_THUMP, S_FLAK, S_BEAM, S_GAS, S_COOKED_END, S_XHUGE }; 
#define NCOOK (S_COOKED_END - 100)
typedef struct { const MoteSfx *s; float v, at, pitch, fall; } Part;      /* loudness, when it begins, higher or lower, how fast it dies (0: as the recipe says) */
typedef struct { float len, drive, echo, gap, loud, wander; Part p[6]; uint8_t half; } Dish;      /* gap: not again sooner than this; half: a low sound, kept at half the rate */
static const Dish DISH[NCOOK] = {
    [S_RAIL - 100] = { .len = .42f, 2.6f, .3f, .05f, .62f, .07f, { { &g_crack_sfx, 1.1f, 0, 1, 14 }, { &g_punch_sfx, 1.2f, 0, 1, 9 }, { &g_zing_sfx, .55f, .004f, 1.25f, 9 }, { &g_ring_sfx, .26f, .01f, 1.5f, 7 }, { &g_ring_sfx, .16f, .012f, 2.13f, 9 } } },
    [S_PLASMA - 100] = { .len = .17f, 2.2f, .12f, .045f, .4f, .1f, { { &g_zap_sfx, .7f, 0, 1.15f, 14 }, { &g_wump_sfx, 1.0f, 0, 1.2f, 15 }, { &g_snap_sfx, .5f, 0, 1, 30 }, { &g_punch_sfx, .6f, 0, 1.3f, 18 } } },
    [S_LAUNCH - 100] = { .half = 1, .len = .75f, 1.9f, .3f, .09f, .62f, .08f, { { &g_punch_sfx, 1.6f, 0, .72f, 9 }, { &g_snap_sfx, .8f, 0, .7f, 22 }, { &g_rush_sfx, .7f, .02f, .6f, 5 }, { &g_roar_sfx, 1.5f, .02f, 1.1f, 4.5f }, { &g_sub_sfx, .7f, 0, 1.2f, 7 } } },
    [S_FROST - 100] = { .half = 1, .len = 1.0f, 1.1f, .2f, .42f, .3f, .16f, { { &g_chill_sfx, 2.2f, 0, 1, 1.6f }, { &g_rush_sfx, .16f, .08f, .5f, 2.6f } } },      /* it sounds twice a second for as long as they come: nothing in it may ring or click */
    [S_FIRE - 100] = { .half = 1, .len = .55f, 1.5f, 0, .16f, .5f, .16f, { { &g_roar_sfx, 1.8f, 0, .8f, 1.6f }, { &g_rumb_sfx, 1.2f, 0, 1.6f, 1.5f }, { &g_rush_sfx, .22f, .02f, .6f, 2 }, { &g_snap_sfx, .3f, .13f, .6f, 22 }, { &g_snap_sfx, .24f, .27f, .8f, 22 } } },
    [S_ARC - 100] = { .len = .46f, 2.8f, .28f, .09f, .5f, .12f, { { &g_crack_sfx, 1.2f, 0, 1.1f, 20 }, { &g_frizz_sfx, .8f, 0, 1, 6 }, { &g_frizz_sfx, .5f, .05f, 1.62f, 8 }, { &g_snap_sfx, .7f, .07f, 1, 22 }, { &g_snap_sfx, .5f, .15f, 1.1f, 24 }, { &g_punch_sfx, .7f, 0, 1.1f, 12 } } },
    [S_LANCE - 100] = { 1.0f, 3.0f, .42f, .12f, .85f, .05f, { { &g_crack_sfx, 1.4f, 0, .8f, 10 }, { &g_sub_sfx, 1.5f, 0, 1, 4 }, { &g_zing_sfx, .9f, 0, .7f, 5 }, { &g_zing_sfx, .5f, .01f, 1.06f, 6 }, { &g_boom_sfx, .9f, .02f, 1, 4 }, { &g_ring_sfx, .16f, .02f, 1.1f, 4 } } },
    [S_CHARGE - 100] = { .half = 1, .len = .62f, 1.2f, .1f, .2f, .26f, .04f, { { &g_rise_sfx, .16f, 0, 1.3f, -3 }, { &g_rise_sfx, .1f, 0, 1.96f, -3 }, { &g_hiss_sfx, .02f, .15f, .9f, -3 } } },
    [S_SPLAT - 100] = { .len = .16f, 2.0f, .1f, .06f, .26f, .16f, { { &g_snap_sfx, .8f, 0, .7f, 18 }, { &g_wump_sfx, .9f, 0, .8f, 16 }, { &g_hiss_sfx, .3f, 0, 1, 14 } } },
    [S_XSMALL - 100] = { .half = 1, .len = .8f, 2.4f, .34f, .07f, .74f, .14f, { { &g_crack_sfx, 1.4f, 0, .7f, 16 }, { &g_boom_sfx, 1.5f, 0, 1.15f, 7 }, { &g_sub_sfx, 1.2f, 0, 1.1f, 7 }, { &g_scrap_sfx, .3f, .05f, 1, 8 }, { &g_rumb_sfx, .7f, .03f, 1.3f, 5 } } },
    [S_XBIG - 100] = { .half = 1, .len = 1.35f, 2.7f, .4f, .12f, .95f, .1f, { { &g_crack_sfx, 1.6f, 0, .6f, 12 }, { &g_boom_sfx, 1.6f, 0, .8f, 4 }, { &g_sub_sfx, 1.7f, 0, .8f, 4 }, { &g_scrap_sfx, .5f, .07f, .8f, 6 }, { &g_scrap_sfx, .35f, .22f, 1.2f, 8 }, { &g_rumb_sfx, 1.2f, .04f, 1, 2.6f } } },
    /* for the weapons that came with 0.9.0. The same rule as for the cold: what sounds again and again has no note and no click in it */
    [S_SAW - 100] = { .len = .32f, 2.0f, 0, .2f, .32f, .1f, { { &g_scrap_sfx, 1.2f, 0, .8f, 5 }, { &g_rumb_sfx, 1.2f, 0, 1.8f, 5 }, { &g_frizz_sfx, .5f, 0, .5f, 6 } } },
    [S_HORN - 100] = { .half = 1, .len = .95f, 2.2f, .35f, .12f, .8f, .06f, { { &g_roar_sfx, 2.2f, 0, .5f, 3 }, { &g_sub_sfx, 1.4f, 0, 1.3f, 4 }, { &g_rush_sfx, .5f, 0, .45f, 4 }, { &g_boom_sfx, .7f, 0, 1.3f, 8 } } },
    [S_VOID - 100] = { .half = 1, .len = 1.15f, 1.8f, .4f, .2f, .72f, .08f, { { &g_rumb_sfx, 1.6f, 0, .6f, 2.4f }, { &g_rush_sfx, .7f, 0, .32f, 2.4f }, { &g_sub_sfx, 1.2f, .05f, .6f, 3 }, { &g_chill_sfx, 1.2f, .1f, .5f, 2.6f } } },
    [S_THUMP - 100] = { .half = 1, .len = .85f, 2.6f, .3f, .1f, .8f, .08f, { { &g_punch_sfx, 1.9f, 0, .5f, 7 }, { &g_sub_sfx, 1.6f, 0, .85f, 5 }, { &g_scrap_sfx, .55f, .01f, .6f, 9 }, { &g_boom_sfx, .9f, 0, 1.4f, 9 }, { &g_rumb_sfx, .6f, .06f, 1, 5 } } },
    [S_FLAK - 100] = { .len = .24f, 2.6f, .25f, .06f, .42f, .12f, { { &g_crack_sfx, 1.2f, 0, 1.35f, 18 }, { &g_punch_sfx, 1.1f, 0, 1.45f, 14 }, { &g_snap_sfx, .6f, 0, .8f, 24 }, { &g_boom_sfx, .5f, .05f, 2, 16 } } },
    [S_BEAM - 100] = { .len = .55f, 2.3f, .3f, .1f, .52f, .06f, { { &g_rush_sfx, .9f, 0, 1.5f, 6 }, { &g_frizz_sfx, .7f, 0, .8f, 6 }, { &g_punch_sfx, 1.0f, 0, .9f, 9 }, { &g_sub_sfx, .8f, 0, 1.5f, 8 } } },
    [S_GAS - 100] = { .half = 1, .len = .7f, 1.8f, .1f, .12f, .55f, .12f, { { &g_wump_sfx, 1.3f, 0, .5f, 8 }, { &g_hiss_sfx, .8f, .03f, .6f, 4 }, { &g_rush_sfx, .4f, .02f, .5f, 4 } } }
};
#define PANTRY 170000      /* samples kept, two to a byte */
#define TAIL 1700
static uint8_t *s_pantry; static struct { uint32_t at, n; volatile uint8_t ready; } s_dish[NCOOK]; static float s_dishlast[NCOOK];
static const int16_t ADS[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 }; static const int8_t ADI[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static inline int ad_next(int code, int *pred, int *ix) { int st = ADS[*ix], d = st >> 3; if (code & 4) d += st; if (code & 2) d += st >> 1; if (code & 1) d += st >> 2; int p = *pred + (code & 8 ? -d : d); if (p > 32767) p = 32767; if (p < -32768) p = -32768; int i = *ix + ADI[code & 7]; *ix = i < 0 ? 0 : i > 88 ? 88 : i; return *pred = p; }
static void syn_pitch(Syn *g, float k) { g->fperiod /= k; g->period = (int)g->fperiod; }
/* a little of one dish at a time; called once a frame until all are done */
static NOINL int cook(int most) {
    static int d, pos, pred, ix, total; static Syn v[6]; static float echo[6][ECHO]; static uint8_t begun[6]; static float low, keep_; static int16_t tail[TAIL]; if (d >= NCOOK || !s_pantry) return 0; const Dish *q = &DISH[d]; int n = (int)(q->len * 22050) & ~1; if (total + (n >> q->half) > PANTRY) { d = NCOOK; return 0; }
    if (!pos) { memset(begun, 0, sizeof begun); memset(tail, 0, sizeof tail); pred = ix = 0; low = 0; s_dish[d].at = (uint32_t)total; s_dish[d].n = (uint32_t)(n >> q->half); }
    for (; most > 0 && pos < n; most -= 64) { float mix_[64] = { 0 }; for (int p = 0; p < 6 && q->p[p].s; p++) { const Part *a = &q->p[p]; int st = (int)(a->at * 22050) & ~63; if (pos < st) continue; if (!begun[p]) { begun[p] = 1; syn_set(&v[p], echo[p], a->s, 1); syn_pitch(&v[p], a->pitch); } if (!v[p].on) continue; int32_t m[64] = { 0 }; syn_full(&v[p], echo[p], m, 64); float w = a->v * expf(-a->fall * (float)(pos - st) / 22050) / 16000, z = expf(-a->fall * 64 / 22050); z = (z - 1) / 64 * w; for (int i = 0; i < 64; i++) { mix_[i] += (float)m[i] * w; w += z; } }
        for (int i = 0; i < 64 && pos < n; i++, pos++) { float x = mix_[i] * q->drive; x = x / (1 + fabsf(x)) * 1.25f; int t = pos % TAIL; float e = (float)tail[t] / 32768; low += (e - low) * .3f; x += low * q->echo * 1.5f; { float k = x > 1 ? 1 : x < -1 ? -1 : x; tail[t] = (int16_t)(k * 30000); } int left = n - pos; if (left < 900) x *= (float)left / 900; if (q->half) { if (!(pos & 1)) { keep_ = x; continue; } x = (x + keep_) * .5f; } int s = (int)(x * 24000); if (s > 32000) s = 32000; if (s < -32000) s = -32000;
            int df = s - pred, code = 0, st = ADS[ix]; if (df < 0) { code = 8; df = -df; } if (df >= st) { code |= 4; df -= st; } st >>= 1; if (df >= st) { code |= 2; df -= st; } st >>= 1; if (df >= st) code |= 1; ad_next(code, &pred, &ix); uint32_t o = (uint32_t)(total + (pos >> q->half)); if (o & 1) s_pantry[o >> 1] |= (uint8_t)(code << 4); else s_pantry[o >> 1] = (uint8_t)code; } }
    if (pos >= n) { __sync_synchronize(); s_dish[d].ready = 1; total += n >> q->half; pos = 0; d++; } return 1;
}
#define NPLATE 12
typedef struct { uint32_t at, end; int pred, ix, a, b; uint32_t frac, step; int gain; volatile uint8_t on; uint8_t id; } Plate; static Plate s_plate[NPLATE];
static struct { uint8_t id; int16_t gain; uint32_t step; } s_order[16]; static volatile uint8_t s_ordered, s_served;
static HOT(plates) void plates(int32_t *m, int n) {
    while (s_served != s_ordered) { __sync_synchronize(); int o = s_served % 16, id = s_order[o].id, best = 0, same = 0; int32_t low = 0x7fffffff; for (int k = 0; k < NPLATE; k++) { Plate *p = &s_plate[k]; if (!p->on) { if (low > -1) { low = -1; best = k; } continue; } same += p->id == id; int32_t w = (int32_t)(p->gain * (int)((p->end - p->at) >> 6)); if (w < low) { low = w; best = k; } } if (same < 4) { Plate *p = &s_plate[best]; p->at = s_dish[id].at; p->end = p->at + s_dish[id].n; p->pred = p->ix = p->a = p->b = 0; p->frac = 0; p->step = s_order[o].step; p->gain = s_order[o].gain; p->id = (uint8_t)id; p->on = 1; } __sync_synchronize(); s_served++; }
    for (int k = 0; k < NPLATE; k++) { Plate *p = &s_plate[k]; if (!p->on) continue; for (int i = 0; i < n; i++) { p->frac += p->step; while (p->frac >= 4096) { p->frac -= 4096; if (p->at >= p->end) { p->on = 0; break; } p->a = p->b; uint32_t o = p->at++; p->b = ad_next(s_pantry[o >> 1] >> (o & 1) * 4 & 15, &p->pred, &p->ix); } if (!p->on) break; m[i] += (p->a + (((p->b - p->a) * (int)p->frac) >> 12)) * p->gain >> 10; } }
}
/* a sound from a place: quieter the further it is from what is being looked at */
static void sfx(int id, float v);
static struct { float t, x, y; } s_later[3];
static NOINL void sfx_tone(int id, float v, float x, float y, float tone) {
    float dx = x - s_camx, dy = y - s_camy, d = sqrtf(dx * dx + dy * dy); v *= d < 60 ? 1 : 1 / (1 + (d - 60) * .016f); if (v < .1f) return; if (id < 100) { sfx(id, v); return; }
    if (id == S_XHUGE) { for (int k = 0; k < 3; k++) { s_later[k].t = .01f + .45f * (float)k + (k == 2 ? .35f : 0); s_later[k].x = x; s_later[k].y = y; } return; }      /* a titan goes down in three */
    int c = id - 100; const Dish *q = &DISH[c]; float gone = s_time - s_dishlast[c]; if (!s_dish[c].ready || (gone >= 0 && gone < q->gap) || (uint8_t)(s_ordered - s_served) >= 16) return; s_dishlast[c] = s_time; static uint32_t r = 5; r = r * 1664525u + 1013904223u; float w = ((float)(r >> 16) / 32768 - 1) * q->wander; int o = s_ordered % 16; s_order[o].id = (uint8_t)c; s_order[o].gain = (int16_t)(v * q->loud * 800); s_order[o].step = (uint32_t)(4096 * (1 + w) * tone) >> q->half; __sync_synchronize(); s_ordered++;
}
static void sfx_at(int id, float v, float x, float y) { sfx_tone(id, v, x, y, 1); }
static void later_tick(float dt) { for (int k = 0; k < 3; k++) if (s_later[k].t > 0 && (s_later[k].t -= dt) <= 0) { sfx_tone(S_XBIG, k == 2 ? 1.5f : 1.1f, s_later[k].x, s_later[k].y, k == 2 ? .55f : .8f); } }
#ifdef MOTE_HOST
static void cook_out(const char *dir) { while (cook(1 << 20)) ; for (int d = 0; d < NCOOK; d++) { char b[200]; snprintf(b, sizeof b, "%s/%02d.raw", dir, d); FILE *f = fopen(b, "wb"); int p = 0, i = 0; for (uint32_t k = 0; k < s_dish[d].n; k++) { uint32_t o = s_dish[d].at + k; int16_t v = (int16_t)ad_next(s_pantry[o >> 1] >> (o & 1) * 4 & 15, &p, &i); fwrite(&v, 2, 1, f); if (DISH[d].half) fwrite(&v, 2, 1, f); } fclose(f); fprintf(stderr, "dish %d samples %u ready %d\n", d, s_dish[d].n, s_dish[d].ready); } }
#endif
