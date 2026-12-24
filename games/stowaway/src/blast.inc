/* A bomb going off: a flash, a ring that runs out ahead of it, balls of fire that roll and cool, and the smoke they leave. */
#include "blast.h"
#define NBLAST 6
typedef struct { float x, y, t, k; uint8_t on, lay; } Blast; static Blast s_blast[NBLAST];      /* k: 1, or more for a great one */
static void blast_new(float x, float y, float k) { Blast *b = &s_blast[0]; for (int i = 0; i < NBLAST; i++) { if (!s_blast[i].on) { b = &s_blast[i]; break; } if (s_blast[i].t > b->t) b = &s_blast[i]; } *b = (Blast){ x, y, 0, k, 1, (uint8_t)s_lay }; }
static void blasts_step(void) { for (int i = 0; i < NBLAST; i++) if (s_blast[i].on && (s_blast[i].t += STEP) > 1.6f) s_blast[i].on = 0; }
static const int8_t BAY4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static NOINL void lit_ball(uint16_t *fb, float x, float y, float r, const uint16_t *c, int dim) {
    int R = (int)(r + .5f), cx = (int)(x + .5f), cy = (int)(y + .5f); if (R < 1 || cx + R < 0 || cx - R > 127 || cy + R < 0 || cy - R > 127) return; int q = (32 << 8) / (2 * R + 1);
    for (int j = -R; j <= R; j++) { int Y = cy + j; if ((unsigned)Y >= 128) continue; const uint8_t *b = BALL[((j + R) * q + q / 2) >> 8 & 31]; for (int i = -R; i <= R; i++) { int X = cx + i; if ((unsigned)X >= 128) continue; int l = b[((i + R) * q + q / 2) >> 8 & 31]; if (l == 255) continue; int k = ((l - dim) * 4 + BAY4[(Y & 3) * 4 + (X & 3)] * 3 + 8) >> 6; fb[Y * 128 + X] = c[k < 0 ? 0 : k > 4 ? 4 : k]; } }
}
/* smoke: lit from above, and full of holes as it thins; k 256 thick, 0 gone */
static NOINL void smoke(uint16_t *fb, float x, float y, float r, int k) {
    int R = (int)(r * 1.1f + .5f), cx = (int)(x + .5f), cy = (int)(y + .5f); if (R < 1 || k <= 0 || cx + R < 0 || cx - R > 127 || cy + R < 0 || cy - R > 127) return; int q = (int)(256 * 256 / (r * r)), s = (int)(256 / r);
    for (int j = -R; j <= R; j++) { int Y = cy + j; if ((unsigned)Y >= 128) continue; for (int i = -R; i <= R; i++) { int X = cx + i; if ((unsigned)X >= 128) continue; int d = ((i * i + j * j) * q) >> 8; if (d + RAG[(Y - cy) & 15][(X + cx) & 15] >= 256) continue; int b = BAY4[(Y & 3) * 4 + (X & 3)]; if (b * 16 >= (k * 3 * (294 - d)) >> 9) continue; int l = ((141 - (j * s >> 1) - (i * s >> 2)) * 3 + b * 13 + 24) >> 8; uint16_t *p = &fb[Y * 128 + X]; *p = blend(*p, SMOKE[l < 0 ? 0 : l > 3 ? 3 : l], 24); } }
}
static void hoop_draw(uint16_t *fb, int cx, int cy, float r, int k) { int o = (int)((r + 1.2f) * (r + 1.2f)), n = (int)((r - 1.2f) * (r - 1.2f)), R = (int)r + 2; for (int j = -R; j <= R; j++) { int Y = cy + j; if ((unsigned)Y >= 128) continue; int w = o - j * j; if (w < 0) continue; int a = (int)sqrtf((float)w), z = n - j * j, b = z > 0 ? (int)sqrtf((float)z) : -1; for (int i = b + 1; i <= a; i++) for (int s = -1; s <= 1; s += 2) { int X = cx + i * s; if ((unsigned)X < 128) fb[Y * 128 + X] = blend(fb[Y * 128 + X], 0xffff, k); } } }
static float pow6(float v) { return v <= 0 ? 0 : sqrtf(v) * (1 - .1f * (1 - v)); }
static NOINL void blast_draw(uint16_t *fb, const Blast *b) {
    float f = b->t, x = b->x - s_cx, y = b->y - s_cy, K = b->k, g; if (x < -90 || x > 218 || y < -90 || y > 218) return; const int N = sizeof PUFFS / sizeof *PUFFS;
    if (f < .45f) hoop_draw(fb, (int)x, (int)y, 78 * K * pow6(f / .45f), (int)(26 * (1 - f / .45f)));
    float o = fminf(1, f * 3), up = 26 * fmaxf(0, f - .15f), gr = fminf(1, f * 4); for (int i = 0; i < N; i++) smoke(fb, x + PUFFS[i].x * 26 * K * PUFFS[i].v * o, y - 6 + PUFFS[i].y * 18 * K * PUFFS[i].v * o - up, (8 + f * 5) * PUFFS[i].s * gr * K, (int)(243 - f * 154));
    for (int i = 0; i < N; i++) { g = (f * 1.15f - PUFFS[i].d * .5f) / .85f; if (g <= 0 || g >= 1) continue; float e = 1 - g, d = 34 * K * PUFFS[i].v * (1 - e * e * e), r = PUFFS[i].s * 10 * K * fminf(1, g * 7) * (1 - g * g * .35f), a = 1 - g * 1.35f - PUFFS[i].v * .12f, X = x + PUFFS[i].x * d, Y = y + PUFFS[i].y * d * .9f - 10 * g * g;
        if (a < .35f) { smoke(fb, X, Y, r * 1.35f, (int)((.35f + a) * 345)); continue; } lit_ball(fb, X, Y, r, HEAT[a > .85f ? 0 : a > .55f ? 1 : 2], a > .55f ? 0 : 9); if (a > .6f) lit_ball(fb, X - r * .15f, Y - r * .1f, r * .55f, HEAT[0], 0); }
    /* the small ones come in strings, as a great one goes: they light what is near them, and not the whole picture */
    int near = K < 1; if (f < .09f) glow(fb, (int)x, (int)y, near ? 30 : 90, 0xffff, (int)(30 * (1 - f / .09f))); else if (f < .5f) glow(fb, (int)x, (int)y, near ? 38 : 64, RGB(255, 168, 72), (int)(22 * (1 - f * 2)));
    if (f > .1f) glow(fb, (int)x, (int)y + 8, 26, RGB(255, 168, 72), (int)(19 * (1 - f / 1.6f)));
}
