/* Everything that glows, burns, smokes or flies apart. These are only lists; fxdraw.inc draws them. Effects have random numbers of their own, so they never change how a battle goes. */
#include "fxart.h"
enum { B_DUST, B_SPARK, B_CHUNK, B_SMOKE, B_FLAME, B_MIST, B_MOTE, B_FALL };
typedef struct { float x, y, vx, vy, t, t0; uint16_t c; uint8_t kind, r; } Bit;
typedef struct { float x0, y0, x1, y1, t, t0; uint8_t kind, seed, wide; } Beam;      /* 0 railgun, 1 lightning, 2 cold, 3 lance */
typedef struct { float x, y, t; uint8_t set, pal, flip, on; } Boom;
typedef struct { float x, y, t, t0, r; uint16_t c; int8_t ux, uy; } Flare;      /* light, brightest at once; ux,uy: a tongue of it out of a barrel */
typedef struct { float x, y, t, t0, r; uint16_t c; } Ring;
typedef struct { float x, y, t, r; uint8_t kind; } Mark;      /* on the ground: 0 burnt, 1 frost */
#define NBIT 340
#define NBEAM 28
#define NBOOM 34
#define NFLARE 44
#define NRING 16
#define NMARK 26
static Bit s_bit[NBIT]; static Beam s_beam[NBEAM]; static Boom s_boom[NBOOM]; static Flare s_flare[NFLARE]; static Ring s_ring[NRING]; static Mark s_mark[NMARK]; static int s_bitn, s_beamn, s_boomn, s_flaren, s_ringn, s_markn; static uint32_t s_fseed = 7;
static float frnd(float a, float b) { s_fseed = s_fseed * 1664525u + 1013904223u; return a + (b - a) * (float)(s_fseed >> 8 & 0xffff) * (1 / 65536.f); }
static int frndi(int n) { int k = (int)frnd(0, (float)n); return k >= n ? n - 1 : k; }
static int fx_near(float x, float y) { return fabsf(x - s_camx) < 110 && fabsf(y - s_camy) < 110; }      /* nothing is spent on what cannot be seen */
static Bit *mote_(int kind, float x, float y, float vx, float vy, float t, uint16_t c, int r) { Bit *b = &s_bit[s_bitn = (s_bitn + 1) % NBIT]; *b = (Bit){ x, y, vx, vy, t, t, c, (uint8_t)kind, (uint8_t)r }; return b; }
static void bit(float x, float y, float vx, float vy, float t, uint16_t c) { mote_(B_DUST, x, y, vx, vy, t, c, 0); }
static void beam(float x0, float y0, float x1, float y1, int kind, float t, int wide) { s_beam[s_beamn = (s_beamn + 1) % NBEAM] = (Beam){ x0, y0, x1, y1, t, t, (uint8_t)kind, (uint8_t)frndi(250), (uint8_t)wide }; }
/* Where many weapons strike one place the bursts share it: a new one beside a young one is smaller, or not there at all. The creatures must stay in sight. */
static void boom(float x, float y, int set, int pal, float late) {
    if (late <= 0) for (int k = 0; k < NBOOM; k++) { const Boom *b = &s_boom[k]; if (!b->on || b->t < 0 || b->t > .36f) continue; float dx = b->x - x, dy = b->y - y, q = b->set == 3 ? 24 : b->set == 2 ? 20 : 12; if (dx * dx + dy * dy < q * q) { if (b->t < .16f || set == 0 || b->set == 0) { if (b->set >= set) return; } else if (b->set >= set) set--; } }
    s_boom[s_boomn = (s_boomn + 1) % NBOOM] = (Boom){ x, y, -late, (uint8_t)set, (uint8_t)pal, (uint8_t)frndi(2), 1 }; }
static void flare(float x, float y, float r, uint16_t c, float t, float ux, float uy) { for (int k = 0; k < NFLARE; k++) { const Flare *f = &s_flare[k]; if (f->t > f->t0 * .45f && fabsf(f->x - x) < 9 && fabsf(f->y - y) < 9 && f->r >= r * .8f) return; } s_flare[s_flaren = (s_flaren + 1) % NFLARE] = (Flare){ x, y, t, t, r, c, (int8_t)(ux * 100), (int8_t)(uy * 100) }; }
static void ring(float x, float y, float r, uint16_t c, float t) { s_ring[s_ringn = (s_ringn + 1) % NRING] = (Ring){ x, y, t, t, r, c }; }
static void mark(float x, float y, float r, int kind) { for (int k = 0; k < NMARK; k++) { Mark *m = &s_mark[k]; float dx = m->x - x, dy = m->y - y; if (m->t > 0 && m->kind == kind && dx * dx + dy * dy < r * r * .8f) { m->t = fmaxf(m->t, 7.8f); return; } } s_mark[s_markn = (s_markn + 1) % NMARK] = (Mark){ x, y, 9, r, (uint8_t)kind }; }
static void sparks(float x, float y, float ux, float uy, int n, float v, uint16_t c) { for (int k = 0; k < n; k++) { float a = frnd(0, 6.28f), q = frnd(.3f, 1) * v, w = frnd(0, .55f) * v; mote_(B_SPARK, x, y, ux * q + cosf(a) * w, uy * q + sinf(a) * w - v * .2f, frnd(.16f, .42f), c, 0); } }
static void smoke(float x, float y, float r, float t, uint16_t c) { mote_(B_SMOKE, x, y, frnd(-4, 4), frnd(-11, -4), t, c, (int)r); }
/* a burst of fire: size 0..3 */
static void blast(float x, float y, int set, int pal, int burn) {
    if (!fx_near(x, y)) return; static const float R[4] = { 9, 17, 27, 44 }; static const uint16_t L[NFXPAL] = { RGB(255, 150, 60), RGB(200, 90, 255), RGB(150, 230, 255), RGB(90, 170, 255), RGB(255, 80, 70) };
    boom(x, y, set, pal, 0); flare(x, y, R[set] * 1.5f, L[pal], .16f + .05f * (float)set, 0, 0); if (set) ring(x, y + 2, R[set] * 1.25f, L[pal], .2f + .07f * (float)set); if (burn) mark(x, y + 2, R[set] * .62f, 0);
    sparks(x, y, 0, -.3f, 3 + set * 5, 60 + 26.f * (float)set, L[pal]); for (int k = 0; k < set * 4; k++) { float a = frnd(0, 6.28f), v = frnd(24, 60 + 14.f * (float)set); mote_(B_CHUNK, x, y, cosf(a) * v, sinf(a) * v * .7f - 40, frnd(.35f, .8f), RGB(60, 50, 66), 1 + (k & 1)); } for (int k = 0; k < set * 2; k++) smoke(x + frnd(-R[set], R[set]) * .5f, y - frnd(0, R[set] * .5f), 2 + (float)set, frnd(.6f, 1.2f), RGB(74, 66, 86));
}
static void fx_step(float dt) {
    for (int k = 0; k < NBIT; k++) { Bit *b = &s_bit[k]; if (b->t <= 0) continue; b->t -= dt; b->x += b->vx * dt; b->y += b->vy * dt; float d; switch (b->kind) { case B_DUST: b->vy += 90 * dt; break; case B_SPARK: b->vy += 130 * dt; b->vx *= 1 - 1.5f * dt; break; case B_CHUNK: b->vy += 170 * dt; if (frnd(0, 1) < dt * 26) smoke(b->x, b->y, 1, .3f, RGB(84, 74, 92)); break; case B_FLAME: d = 1 - 3.1f * dt; b->vx *= d; b->vy = b->vy * d - 30 * dt; break; case B_MIST: d = 1 - 2.6f * dt; b->vx *= d; b->vy *= d; break; default: break; } }
    for (int k = 0; k < NBEAM; k++) if (s_beam[k].t > 0) s_beam[k].t -= dt; for (int k = 0; k < NBOOM; k++) if (s_boom[k].on) { s_boom[k].t += dt; if (s_boom[k].t > .052f * (float)FX_SET[s_boom[k].set].n) s_boom[k].on = 0; }
    for (int k = 0; k < NFLARE; k++) if (s_flare[k].t > 0) s_flare[k].t -= dt; for (int k = 0; k < NRING; k++) if (s_ring[k].t > 0) s_ring[k].t -= dt; for (int k = 0; k < NMARK; k++) if (s_mark[k].t > 0) s_mark[k].t -= dt;
}
static void fx_clear(void) { memset(s_bit, 0, sizeof s_bit); memset(s_beam, 0, sizeof s_beam); memset(s_boom, 0, sizeof s_boom); memset(s_flare, 0, sizeof s_flare); memset(s_ring, 0, sizeof s_ring); memset(s_mark, 0, sizeof s_mark); }
