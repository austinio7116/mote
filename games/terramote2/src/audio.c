/* TerraMote — every sound of the game, worked out as it plays; and the .sfx recipes
 * of the first TerraMote, which can be chosen in the GAME tab. */
#include "terra.h"
#include <math.h>
#include <string.h>

#include "dig.sfx.h"
#include "dig_stone.sfx.h"
#include "place.sfx.h"
#include "chop.sfx.h"
#include "swing.sfx.h"
#include "hurt.sfx.h"
#include "kill.sfx.h"
#include "jump.sfx.h"
#include "coin.sfx.h"
#include "craft.sfx.h"
#include "eat.sfx.h"
#include "shoot.sfx.h"
#include "splash.sfx.h"
#include "roar.sfx.h"
#include "door.sfx.h"
#include "tick.sfx.h"

static const MoteSfx *k_sfx[SFX_COUNT] = {
    [SFX_DIG] = &dig_sfx, [SFX_DIG_STONE] = &dig_stone_sfx, [SFX_PLACE] = &place_sfx,
    [SFX_CHOP] = &chop_sfx, [SFX_SWING] = &swing_sfx, [SFX_HURT] = &hurt_sfx,
    [SFX_KILL] = &kill_sfx, [SFX_JUMP] = &jump_sfx, [SFX_COIN] = &coin_sfx,
    [SFX_CRAFT] = &craft_sfx, [SFX_EAT] = &eat_sfx, [SFX_SHOOT] = &shoot_sfx,
    [SFX_SPLASH] = &splash_sfx, [SFX_ROAR] = &roar_sfx, [SFX_DOOR] = &door_sfx,
    [SFX_TICK] = &tick_sfx,
};

uint8_t g_old_sounds;                 /* GAME tab: the sounds of the first TerraMote */

/* ---- the new sounds ---------------------------------------------------------
 * Struck things ring: a pick on stone or an axe in a trunk is a handful of
 * tones, each dying away at its own pace, set off by a tap a few milliseconds
 * long. That gives clean chinks and chops with next to no hiss, and costs a few
 * multiplications a sample. Every part below is one voice; a sound is a short
 * list of parts, each with a delay. Pitch moves a little from hit to hit, so
 * digging does not sound like a machine. */
enum { P_STRIKE, P_GLIDE, P_PUFF, P_GROWL };
typedef struct {
    uint8_t sfx, type;
    uint16_t delay;                   /* ms */
    uint16_t f[5];                    /* STRIKE: tones in Hz · GLIDE: from, to, share of the octave (%) · PUFF: cut-off · GROWL: from, to */
    uint8_t  a[5];                    /* their loudness, 0..100 (GLIDE, PUFF, GROWL: a[0]) */
    uint16_t ms[5];                   /* time to die away (GLIDE, PUFF, GROWL: ms[0]) */
} Part_;
static const Part_ k_parts[] = {
    /* soil: a dull thud and two crumbs */
    { SFX_DIG, P_STRIKE, 0,  { 92, 168, 290 }, { 60, 34, 16 }, { 80, 55, 30 } },
    { SFX_DIG, P_PUFF,   0,  { 700 }, { 46 }, { 42 } },
    { SFX_DIG, P_PUFF,   48, { 1100 }, { 13 }, { 16 } },
    { SFX_DIG, P_PUFF,   83, { 1300 }, { 8 }, { 12 } },
    /* stone: a bright chink over a short knock */
    { SFX_DIG_STONE, P_STRIKE, 0, { 1870, 2790, 4130, 5560, 430 }, { 30, 24, 14, 7, 26 }, { 95, 70, 45, 30, 34 } },
    { SFX_DIG_STONE, P_PUFF,   0, { 2600 }, { 12 }, { 9 } },
    { SFX_DIG_STONE, P_STRIKE, 62, { 2480, 3710 }, { 5, 3 }, { 40, 28 } },
    /* wood: a round chop */
    { SFX_CHOP, P_STRIKE, 0, { 236, 512, 905, 1490, 2260 }, { 52, 36, 20, 10, 5 }, { 95, 62, 38, 22, 12 } },
    { SFX_CHOP, P_PUFF,   0, { 1500 }, { 16 }, { 12 } },
    { SFX_PLACE, P_STRIKE, 0, { 178, 366, 700 }, { 42, 24, 9 }, { 62, 40, 20 } },
    { SFX_PLACE, P_PUFF,   0, { 900 }, { 14 }, { 14 } },
    /* a swing: a breath of low air, no hiss */
    { SFX_SWING, P_PUFF,   0, { 620 }, { 24 }, { 95 } },
    { SFX_SWING, P_GLIDE,  0, { 210, 130, 10 }, { 6 }, { 90 } },
    { SFX_HURT, P_GLIDE,   0, { 330, 170, 40 }, { 40 }, { 150 } },
    { SFX_HURT, P_STRIKE,  0, { 118, 205 }, { 44, 20 }, { 90, 60 } },
    /* a creature gone: a wet pop and the drop after it */
    { SFX_KILL, P_GLIDE,   0, { 520, 105, 20 }, { 48 }, { 110 } },
    { SFX_KILL, P_PUFF,    0, { 1200 }, { 18 }, { 30 } },
    { SFX_KILL, P_GLIDE,   95, { 300, 640, 0 }, { 20 }, { 60 } },
    { SFX_JUMP, P_GLIDE,   0, { 205, 350, 12 }, { 20 }, { 90 } },
    /* coins: two clean notes */
    { SFX_COIN, P_STRIKE,  0, { 1976, 3960, 5390 }, { 26, 9, 5 }, { 140, 80, 50 } },
    { SFX_COIN, P_STRIKE,  74, { 2637, 5290, 7180 }, { 28, 9, 4 }, { 300, 130, 60 } },
    /* made: one ring of the hammer, then the thing set down */
    { SFX_CRAFT, P_STRIKE, 0, { 1046, 2110, 2890, 4420, 262 }, { 30, 18, 12, 7, 26 }, { 420, 260, 170, 90, 70 } },
    { SFX_CRAFT, P_STRIKE, 210, { 186, 392 }, { 26, 14 }, { 60, 40 } },
    { SFX_EAT, P_GLIDE,    0,   { 230, 420, 15 }, { 30 }, { 70 } },
    { SFX_EAT, P_GLIDE,    120, { 250, 470, 15 }, { 30 }, { 70 } },
    { SFX_EAT, P_GLIDE,    240, { 280, 560, 15 }, { 26 }, { 90 } },
    /* a bowstring */
    { SFX_SHOOT, P_STRIKE, 0, { 174, 349, 526, 707, 1420 }, { 38, 26, 15, 8, 8 }, { 130, 95, 70, 45, 14 } },
    { SFX_SHOOT, P_PUFF,   6, { 900 }, { 12 }, { 60 } },
    { SFX_SPLASH, P_PUFF,  0,   { 800 }, { 30 }, { 90 } },
    { SFX_SPLASH, P_GLIDE, 40,  { 380, 820, 0 }, { 18 }, { 50 } },
    { SFX_SPLASH, P_GLIDE, 105, { 520, 1050, 0 }, { 14 }, { 45 } },
    { SFX_SPLASH, P_GLIDE, 170, { 440, 930, 0 }, { 10 }, { 45 } },
    { SFX_ROAR, P_GROWL,   0,   { 96, 58 }, { 62 }, { 1150 } },
    { SFX_ROAR, P_GROWL,   30,  { 151, 83 }, { 34 }, { 900 } },
    { SFX_DOOR, P_STRIKE,  0,   { 142, 318, 610 }, { 40, 24, 10 }, { 90, 55, 26 } },
    { SFX_DOOR, P_STRIKE,  92,  { 205, 470, 1250 }, { 26, 14, 8 }, { 60, 36, 14 } },
    { SFX_TICK, P_STRIKE,  0,   { 830, 1660 }, { 17, 6 }, { 26, 14 } },
};
#define N_PARTS ((int)(sizeof k_parts / sizeof k_parts[0]))
#define RATE 22050.0f
#define VOICES 12
typedef struct {
    const Part_ *p;
    int wait, left, n;                /* samples until it starts, until it ends, tones */
    float y1[5], y2[5], c1[5], c2[5]; /* one ringing tone each: y = c1 y1 - c2 y2 */
    float gain, ph, w, dw, env, k, lp, lp2, tap;
    uint32_t rng;
} Voice;
static Voice s_v[VOICES];
#define ASK 16                        /* the game leaves requests, the sound side takes them */
static struct { uint8_t id; float gain, pitch; } s_ask[ASK];
static volatile uint8_t s_put, s_got;

static void voice_start(const Part_ *p, float gain, float pitch) {
    int b = 0, least = 1 << 30;
    for (int i = 0; i < VOICES; i++) {
        if (!s_v[i].p) { b = i; break; }
        if (s_v[i].left + s_v[i].wait < least) { least = s_v[i].left + s_v[i].wait; b = i; }
    }
    Voice *v = &s_v[b];
    memset(v, 0, sizeof *v);
    v->wait = (int)(p->delay * RATE / 1000.0f);
    v->gain = gain; v->rng = 0x9E3779B9u * (uint32_t)(p - k_parts + 1) + s_got * 7919u;
    float ms = p->ms[0];
    if (p->type == P_STRIKE) {
        ms = 0;
        for (int i = 0; i < 5 && p->a[i]; i++) {
            float w = 6.2831853f * p->f[i] * pitch / RATE, r = expf(-1.0f / (p->ms[i] * 0.42f * RATE / 1000.0f));
            v->c1[i] = 2.0f * r * cosf(w); v->c2[i] = r * r;
            v->y1[i] = 0; v->y2[i] = -p->a[i] * 0.01f * sinf(w) / r;      /* begins as a sine of that loudness */
            v->n = i + 1;
            if (p->ms[i] > ms) ms = p->ms[i];
        }
        ms *= 2.6f;
    } else if (p->type == P_PUFF) {
        v->k = 1.0f - expf(-6.2831853f * p->f[0] * pitch / RATE);
    } else {
        v->w = p->f[0] * pitch / RATE;
        v->dw = (p->f[1] - p->f[0]) * pitch / RATE / (ms * RATE / 1000.0f);
    }
    v->left = (int)(ms * RATE / 1000.0f); v->n = p->type == P_STRIKE ? v->n : v->left;
    v->p = p;
}
/* a sine for a phase in turns, good to a thousandth */
static inline float turn_sin(float t) {
    t -= (int)t; if (t > 0.5f) t -= 1.0f;
    float y = 8.0f * t - 16.0f * t * (t < 0 ? -t : t);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
}
static void voice_mix(Voice *v, float *out, int n) {
    int i = 0;
    if (v->wait >= n) { v->wait -= n; return; }
    i = v->wait; v->wait = 0;
    int m = n - i < v->left ? n : i + v->left;
    const Part_ *p = v->p;
    const float g = v->gain * p->a[0] * 0.01f;
    v->left -= m - i;
    if (p->type == P_STRIKE) {
        for (int k = 0; k < v->n; k++) {
            float y1 = v->y1[k], y2 = v->y2[k], c1 = v->c1[k], c2 = v->c2[k], gg = v->gain;
            for (int j = i; j < m; j++) { float y = c1 * y1 - c2 * y2; y2 = y1; y1 = y; out[j] += y * gg; }
            v->y1[k] = y1; v->y2[k] = y2;
        }
    } else if (p->type == P_PUFF) {
        float inv = 1.0f / (float)v->n;
        for (int j = i; j < m; j++) {                             /* noise with its top taken off twice */
            v->rng = v->rng * 1664525u + 1013904223u;
            float x = (float)((int32_t)v->rng) * (1.0f / 2147483648.0f), e = (float)(v->left + m - j) * inv;
            float at = 1.0f - e; at = at < 0.12f ? at * 8.33f : 1.0f;
            v->lp += (x - v->lp) * v->k; v->lp2 += (v->lp - v->lp2) * v->k;
            out[j] += v->lp2 * e * e * at * g * 2.4f;
        }
    } else {
        float inv = 1.0f / (float)v->n, oct = p->f[2] * 0.01f;
        for (int j = i; j < m; j++) {
            float e = (float)(v->left + m - j) * inv, at = 1.0f - e, s;
            v->ph += v->w; if (v->ph >= 1.0f) v->ph -= 1.0f; v->w += v->dw;
            if (p->type == P_GLIDE) {
                at = at < 0.06f ? at * 16.7f : 1.0f;
                s = turn_sin(v->ph) + oct * turn_sin(v->ph * 2.0f);
                out[j] += s * e * at * g;
            } else {                                              /* a throat: a buzz that beats, muffled */
                v->env += 27.0f / RATE; if (v->env >= 1.0f) v->env -= 1.0f;
                at = at < 0.10f ? at * 10.0f : 1.0f;
                s = turn_sin(v->ph) * 3.2f + turn_sin(v->ph * 2.0f) * 1.6f; s = s / (1.0f + (s < 0 ? -s : s));
                v->lp += (s - v->lp) * 0.16f; v->lp2 += (v->lp - v->lp2) * 0.16f;
                out[j] += v->lp2 * (0.72f + 0.28f * turn_sin(v->env)) * e * at * g * 1.5f;
            }
        }
    }
    if (v->left <= 0) v->p = 0;
}
static int sound_fill(int16_t *out, int n) {
    while (s_got != s_put) {
        __sync_synchronize();
        int a = s_got % ASK;
        for (int i = 0; i < N_PARTS; i++)
            if (k_parts[i].sfx == s_ask[a].id) voice_start(&k_parts[i], s_ask[a].gain, s_ask[a].pitch);
        __sync_synchronize();
        s_got++;
    }
    float mix[64];
    for (int o = 0; o < n; o += 64) {
        int c = n - o > 64 ? 64 : n - o, any = 0;
        for (int i = 0; i < c; i++) mix[i] = 0;
        for (int i = 0; i < VOICES; i++) if (s_v[i].p) { voice_mix(&s_v[i], mix, c); any = 1; }
        for (int i = 0; i < c; i++) {
            float x = mix[i];
            if (any && (x > 0.7f || x < -0.7f)) { float y = x < 0 ? -x : x; y = 0.7f + (y - 0.7f) / (1.0f + (y - 0.7f) * 3.3f); x = x < 0 ? -y : y; }   /* many at once bend instead of clipping */
            out[o + i] = (int16_t)(x * 26000.0f);
        }
    }
    return n;
}

void audio_sfx(int id, float gain) {
    if (id < 0 || id >= SFX_COUNT || !k_sfx[id]) return;
    if (g_old_sounds) { mote->audio_play_sfx(k_sfx[id], gain); return; }
    uint8_t h = s_put;
    if ((uint8_t)(h - s_got) >= ASK) return;
    int still = id == SFX_COIN || id == SFX_CRAFT || id == SFX_ROAR || id == SFX_TICK;
    s_ask[h % ASK].id = (uint8_t)id; s_ask[h % ASK].gain = gain;
    s_ask[h % ASK].pitch = still ? 1.0f : mote_randf(0.94f, 1.07f);
    __sync_synchronize();
    s_put = (uint8_t)(h + 1);
}

/* what digging a tile sounds like */
int audio_dig_id(uint8_t t) {
    if (!g_old_sounds)
        switch (t) {
        case T_WOOD: case T_TRUNK: case T_WORKBENCH: case T_CHEST: case T_DOOR_C: case T_DOOR_O: case T_PLATFORM:
        case T_TABLE: case T_CHAIR: case T_BEAM: case T_ROOF: case T_TORCH:
        case T_RAIL_WOOD: case T_STAIR_WOOD_U: case T_STAIR_WOOD_D: case T_HALF_WOOD_L: case T_HALF_WOOD_H: case T_ARCH ... T_ARCH + 7:
        case T_FRAME_WOOD: case T_CURT_RED ... T_CURT_RED + 3: case T_CURT_GREEN ... T_CURT_GREEN + 3: case T_BED_L: case T_BED_R: case T_BOOKCASE:
        case T_SLOPE ... T_SLOPE_END: return SFX_CHOP;
        case T_FLOWER: case T_SAPLING: case T_MUSH: case T_LEAF: case T_ASH: return SFX_DIG;
        case T_EBON: case T_OBSIDIAN: return SFX_DIG_STONE;
        }
    return t == T_STONE || t >= T_COPPER ? SFX_DIG_STONE : SFX_DIG;
}

/* a sound with a world position: quieter the further it is from OUR player
 * (co-op: the friend's actions are audible nearby, silent across the map) */
void audio_sfx_at(int id, float gain, float x, float y) {
    float dx = x - g_pl.x, dy = y - g_pl.y;
    float d2 = dx * dx + dy * dy;
    float g = 1.0f - d2 / (220.0f * 220.0f);
    if (g <= 0.05f) return;
    audio_sfx(id, gain * g);
}

/* Music was tried and removed — it grated on the small speaker. SFX only. */
void audio_music_tick(void) { }

void audio_init(void) {
    if (mote->kv_load("sounds", &g_old_sounds, 1) < 1) g_old_sounds = 0;
    g_old_sounds &= 1;
    mote->audio_set_stream(sound_fill);
}
