/* The enemies: every frame is kept packed and opened into one of a few places in memory when it is first seen. */
#include "foes.h"
#define WARN .45f      /* this long they aim before a shot */
#define EBIG 7      /* places for the largest pictures */
#define ESLOT 23      /* and with those for the smaller ones */
#define EBYTES (EBIG * ECELL + (ESLOT - EBIG) * ESMALL)
static uint8_t *g_eb; static struct { const Ef *k; Fr fr; Sp sp; uint32_t t; } g_es[ESLOT]; static uint32_t g_etick; static int g_res;      /* how many of the large places the boss of this floor takes */
static void boss_draw(const Enemy *e);
static struct { float x, z, d, t; } g_ew[MAX_EN];      /* how far each has walked, which gives its step */
static const Foe FOE[4] = { { ef0, ep0 }, { ef1, ep1 }, { ef2, ep2 }, { ef3, ep3 } };
static const Sp *foe_cell(int type, int f, float k) {      /* k: how large a drawn pixel is on the screen; each distance has a picture of its own */
    static const uint8_t N[5] = { 112, 56, 40, 28, 20 }; int l = k > .70f ? 0 : k > .42f ? 1 : k > .30f ? 2 : k > .21f ? 3 : 4; const Ef *e; int o; for (;;) { e = &FOE[type].f[f * 5 + l]; int a = l ? EBIG : g_res, b = l ? ESLOT : EBIG; o = a; for (int i = a; i < b; i++) { if (g_es[i].k == e) { g_es[i].t = g_etick; return &g_es[i].sp; } if (g_es[i].t < g_es[o].t) o = i; } if (l || !g_es[o].k || g_es[o].t != g_etick) break; l = 1; }      /* no place left for a large one: the next size */
    if (!g_eb || (g_es[o].t == g_etick && g_es[o].k)) return 0;      /* more kinds of frame in view than places: this one waits a frame */
    uint8_t *d = g_eb + (o < EBIG ? o * ECELL : EBIG * ECELL + (o - EBIG) * ESMALL); { static const Od *const OD[2][4] = { { &eo0a, &eo1a, &eo2a, &eo3a }, { &eo0b, &eo1b, &eo2b, &eo3b } }; lz(d, e->d, e->w * e->h, e->h, OD[l > 0][type]); }
    g_es[o].k = e; g_es[o].t = g_etick; g_es[o].fr = (Fr){ { d, 0, 0 }, e->x, e->y, e->w, e->h }; g_es[o].sp = (Sp){ &g_es[o].fr, FOE[type].pal, 1, N[l], N[l], 0 }; return &g_es[o].sp;
}
static const float FOEU[5] = { .0094f, .0098f, .0098f, .0094f, .0106f };      /* the size of one drawn pixel in the world */
static void foe_tick(float dt) { g_etick++; for (int i = 0; i < g_nen; i++) { Enemy *e = &g_en[i]; float dx = e->x - g_ew[i].x, dz = e->z - g_ew[i].z, d = sqrtf(dx * dx + dz * dz); if (d > .0005f && d < .5f) { g_ew[i].d += d; g_ew[i].t = .12f; } else if (d >= .5f) g_ew[i].t = 0; else g_ew[i].t -= dt; g_ew[i].x = e->x; g_ew[i].z = e->z; } }
static void foe_draw(int type, int f, float x, float z, int flash, int odd) {
    int big = type == EN_BRUTE; float u = FOEU[type], vx, vz, y = -4 * u; if (!to_view(x, z, &vx, &vz)) return; put_mark(0, x, z, big ? .36f : .29f, 20); const Sp *s = foe_cell(type, f, u * FOC / (vz < .3f ? .3f : vz)); if (!s) return; put_sprite(s, 0, x, y, z, 112 * u, 0, 0);
    if (type == EN_BRUTE && f < 9) { Spr *g = put_sprite(&lampglow, 0, x - cam_fx * .03f, 52 * u - .17f, z - cam_fz * .03f, .34f, 1, 1); if (g) g->lr = 60; }
    if (flash) { const Ef *q = &FOE[type].f[30]; for (int j = 0; j < 1; j++) { float a = (j ? -q->mx : q->mx) * u; Spr *g = put_sprite(&fx_flash, odd & 1, x - cam_fx * .05f + cam_fz * a, q->my * u - .20f, z - cam_fz * .05f - cam_fx * a, big ? .5f : .4f, 1, 1); if (g) g->lr = 200; } }
}
static int foe_dead(int big, float t) { static const float A[2][4] = { { .09f, .21f, .35f, .50f }, { .14f, .32f, .50f, .66f } }; const float *a = A[big]; return t < a[0] ? 7 : t < a[1] ? 8 : t < a[2] ? 9 : t < a[3] ? 10 : 11; }
static void foe_list(int i) {
    static const float STEP[5] = { 4.2f, 3.4f, 5.2f, 4.2f, 3.2f };      /* frames of the walk in a unit of floor */
    Enemy *e = &g_en[i]; int t = e->type, f; if (t == EN_BOSS) { boss_draw(e); return; }
    if (!e->alive) f = foe_dead(t == EN_BRUTE, e->deadt); else if (t != EN_RUSH || !e->ph) f = e->hitflash > 0 || e->stag > .08f ? 7 : e->fireanim > (t == EN_RUSH ? 0 : .14f) ? 6 : t != EN_RUSH && (e->fireanim > 0 || (e->alerted && e->seen && e->firecd < WARN)) ? 5 : g_ew[i].t > 0 ? 1 + ((int)(g_ew[i].d * STEP[t]) & 3) : 0; else f = e->hitflash > 0 ? 7 : e->ph == 1 ? 12 : e->ph == 2 ? 13 : 5;
    foe_draw(t, f, e->x, e->z, f == 6 && t != EN_RUSH && e->fireanim > .2f, i);
}
