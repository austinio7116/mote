/* The gun in the hand: which drawn frame is shown, its flash, smoke and light.  Looks only: how fast a gun fires is decided in game.c, and a new shot always cuts in at once. */
#include "guns.h"
typedef struct { uint8_t f, t; } Step;      /* frame, hundredths of a second */
typedef struct { const uint8_t *const *d; uint8_t w, h, n, at, rate; int8_t dx, dy; } Smk;      /* smoke: first seen and time a picture, in hundredths; from the muzzle, or from dx, dy on the screen when that is set */
typedef struct { const Gun g; uint8_t rest, walk, raise, vent, nfire, restt; Step fire[11]; uint8_t seq; const Sp *fl; uint8_t flt; Smk sm; } Arm;      /* seq: how many of the fire frames one shot takes, 0 for all */
#define SMK(n, at, rate, dx, dy) { n, n##_w, n##_h, n##_n, at, rate, dx, dy }
static const Arm ARM[9] = {
    [0] = { { gf0, gp0 }, 2, 2, 6, 0, 5, 110, { { 9, 4 }, { 10, 6 }, { 11, 7 }, { 12, 9 }, { 13, 11 } }, 0, 0, 0, { 0 } },
    [1] = { { gf1, gp1 }, 2, 2, 6, 0, 5, 90, { { 9, 3 }, { 10, 5 }, { 11, 7 }, { 12, 8 }, { 13, 6 } }, 0, &fl_pistol, 7, SMK(sm_pistol, 6, 10, 0, -2) },
    [2] = { { gf2, gp2 }, 2, 2, 6, 0, 6, 90, { { 9, 4 }, { 10, 4 }, { 11, 4 }, { 12, 4 }, { 13, 4 }, { 14, 4 } }, 3, &fl_smg, 5, SMK(sm_pistol, 14, 9, 0, -1) },
    [3] = { { gf3, gp3 }, 2, 2, 6, 0, 8, 110, { { 9, 4 }, { 10, 8 }, { 11, 9 }, { 12, 8 }, { 13, 11 }, { 14, 10 }, { 15, 9 }, { 16, 8 } }, 0, &fl_pump, 7, SMK(sm_pump, 6, 13, 0, 2) },
    [4] = { { gf4, gp4 }, 2, 2, 6, 0, 11, 110, { { 9, 4 }, { 10, 9 }, { 11, 11 }, { 12, 9 }, { 13, 9 }, { 14, 11 }, { 15, 14 }, { 16, 21 }, { 17, 19 }, { 18, 10 }, { 19, 9 } }, 0, &fl_double, 7, SMK(sm_double, 6, 12, 0, 4) },
    [5] = { { gf5, gp5 }, 1, 3, 7, 0, 6, 100, { { 10, 5 }, { 11, 4 }, { 12, 5 }, { 13, 4 }, { 14, 5 }, { 15, 4 } }, 2, &fl_chain, 5, SMK(sm_chain, 16, 15, 0, 1) },
    [6] = { { gf6, gp6 }, 3, 3, 7, 0, 3, 13, { { 10, 7 }, { 11, 7 }, { 12, 7 } }, 0, &fl_flame, 21, { 0 } },
    [7] = { { gf7, gp7 }, 2, 2, 6, 0, 9, 120, { { 9, 4 }, { 10, 9 }, { 11, 10 }, { 12, 11 }, { 13, 11 }, { 14, 13 }, { 15, 20 }, { 16, 16 }, { 17, 11 } }, 0, &fl_cannon, 8, SMK(sm_cannon, 7, 13, 0, 5) },
    [8] = { { gf8, gp8 }, 4, 4, 8, 15, 4, 16, { { 11, 4 }, { 12, 3 }, { 13, 4 }, { 14, 3 } }, 0, &fl_plasma, 6, SMK(sm_vent, 19, 12, 82, 60) } };
#define GW 128
#define GH 121
static uint8_t *g_gb; static const Gf *g_gshown; static float g_ft = 9, g_resting, g_walkhold; static float g_lastwalk; static uint8_t g_shotn;
static void unpack(const Gf *f, int g) { if (g_gshown == f || !g_gb) return; g_gshown = f; static const Od *const OD[9] = { &go0, &go1, &go2, &go3, &go4, &go5, &go6, &go7, &go8 }; lz(g_gb, f->d, f->w * f->h, f->w, OD[g]); }
#define FXB 9216      /* a flash and a puff of smoke, opened when they change */
static uint8_t *g_fxb; static const uint8_t *g_fxs[2]; static const uint8_t *opened(int slot, const uint8_t *s, int n, int st) { uint8_t *d = g_fxb + slot * FXB; if (g_fxs[slot] != s) { g_fxs[slot] = s; lz(d, s, n, st, slot ? &gos : &gof); } return d; }
static void flash_add(uint16_t *fb, const Sp *s, int f, int cx, int cy, float k, int lum) { if (!g_fxb) return; Fr r = s->f[f]; r.m[0] = opened(0, r.m[0], r.w * r.h, r.h); Sp q = *s; q.f = &r; pic_add(fb, &q, 0, cx, cy, k, lum, v_h); }
static void gun_shot(void) { g_ft = -1; g_shotn++; }
static void gun_tick(float dt) { if (g_ft < 0) g_ft = 0; else g_ft += dt; g_resting += dt; if (walk_t != g_lastwalk) g_walkhold = .10f; else if (g_walkhold > 0) g_walkhold -= dt; g_lastwalk = walk_t; }
static int gun_frame(const Arm *a) {
    float t = g_ft * 100; int q = a->seq ? a->seq : a->nfire, s0 = a->seq ? g_shotn % (a->nfire / q) * q : 0; for (int i = s0; i < s0 + q; i++) { if (t < a->fire[i].t) return a->fire[i].f; t -= a->fire[i].t; }
    if (g_raise > 0) { int i = (int)((1 - g_raise) * 3); return a->raise + (i > 2 ? 2 : i); }
    if (a->vent) { if (t > 3 && t < 38) return a->vent; if (t >= 38 && t < 60) return a->vent + 1; if (t >= 60 && t < 78) return a->vent + 2; }
    if (cur_w == 5 && t < 90) return (int)(t * (.42f - t * .0018f)) % 3;      /* the barrels run down */
    if (g_walkhold > 0) return a->walk + (((int)(walk_t * .6366f + .5f) + 1) & 3);
    return (int)(g_resting * 100 / a->restt) % a->rest;
}
static void puff(uint16_t *fb, const uint8_t *s, int w, int h, int x, int y, int r, int g, int b) { for (int j = 0; j < h; j++) { if (y + j < 0 || y + j >= v_h) continue; for (int i = 0; i < w; i++) { int k = s[j * w + i], X = x + i; if (!k || (unsigned)X >= 128) continue; uint16_t *o = &fb[(y + j) * 128 + X]; int R = *o >> 11, G = *o >> 5 & 63, B = *o & 31; R += (r - R) * k >> 3; G += (g - G) * k >> 3; B += (b - B) * k >> 3; *o = (uint16_t)(R << 11 | G << 5 | B); } } }
static void muzzle_at(float *x, float *y) { const Arm *a = &ARM[cur_w]; *x = 64; *y = 78; if (a->nfire) { const Gf *f = &a->g.f[a->fire[0].f]; *x = f->mx; *y = f->my; } }
static void arm(uint16_t *fb) {
    const Arm *a = &ARM[cur_w]; const Gf *f = &a->g.f[gun_frame(a)]; int l[3]; light_at(px, pz, 0, l); for (int i = 0; i < 3; i++) { l[i] = l[i] / 2 + 134; if (l[i] > 248) l[i] = 248; }
    int still = g_ft * 100 > 30 && g_raise <= 0, x = still && g_walkhold > 0 ? (int)(sinf(walk_t) * 2.4f) : 0, y = still && g_walkhold > 0 ? (int)(fabsf(sinf(walk_t)) * -2.4f + 1) : 0; float t = g_ft; const Gf *m = &a->g.f[a->fire[0].f];
    int ft = (int)(t * 100), hot = a->fl && ft < a->flt; const Sp *fl = a->fl; int two = fl && fl->n == 2;
    if (hot && cur_w != 8 && cur_w != 6) flash_add(fb, fl, two ? t > .035f : g_shotn % 3, f->mx, f->my - 1, 1, 255);
    unpack(f, (int)(a - ARM)); const uint8_t *s = g_gb; for (int j = 0; j < f->h; j++, s += f->w) { int Y = f->y + j + y; if (Y < 0) continue; if (Y >= v_h) break; for (int i = 0; i < f->w; i++) { int X = f->x + i + x; if (s[i] && (unsigned)X < 128) fb[Y * 128 + X] = shade(a->g.pal[s[i]], l[0], l[1], l[2], 1000); } }
    if (cur_w == 0 && ft >= 10 && ft < 22) flash_add(fb, &fl_slash, ft >= 17, 48, 48, 1, 255);
    if (cur_w == 6 && hot) flash_add(fb, fl, (g_shotn + ft / 7) % 3, f->mx, f->my - 15, 1, 255);
    if (cur_w == 8 && hot) flash_add(fb, fl, g_shotn % 3, f->mx, f->my, t < .035f ? 1 : .62f, 252);
    if (cur_w == 8 && t >= .06f) pic_add(fb, &blueglow, 0, f->mx + x, f->my + y + 1, .42f, t < .16f ? 180 : 70, v_h);
    const Smk *k = &a->sm; if (k->d && g_fxb && ft >= k->at && ft < k->at + k->n * k->rate) { int i = (ft - k->at) / k->rate, own = k->dx; puff(fb, opened(1, k->d[i], k->w * k->h, k->w), k->w, k->h, own ? k->dx : m->mx - k->w / 2, own ? k->dy : m->my - k->h + k->dy, cur_w == 8 ? 22 : l[0] >> 4, cur_w == 8 ? 54 : l[1] >> 3, cur_w == 8 ? 31 : l[2] >> 4); }
}
static int gun_new(void) { return ARM[cur_w].nfire; }
