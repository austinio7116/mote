/* The music, made by tools/music/make_sea.py (change it there): notes, and the instruments that play them live, heard through moving water.
 * The game says music_want (which piece, -1 none), music_level (0 off to 255) and music_hush (how far to go down for the sound just made); everything else belongs to the sound side. */
#include "music_notes.h"
static float mv_out[32], mv_send[32]; static void mv_run(void);      /* the cuttlefish swimming: swim.inc */
enum { mu_SWELL, mu_SOFTKEY, mu_PAN, mu_LAMP, mu_WHALE, mu_BUB, mu_DEEP, mu_NSEA };
#define mu_FS 22050.f
#define mu_SV 26
typedef struct { uint8_t on, ins; int t; float f, f2, f3, g, len, p, q, r, e, w; } mu_SeaV;
static mu_SeaV mu_sv[mu_SV]; static float mu_SI[257]; static uint32_t mu_br = 9; static float mu_er[9];
static struct { int16_t echo[5000], c[4][760], a[2][140]; int ep, cp[4], ap[2]; float l[4], el, last, lastE, t, lo1, lo2, n1, n2, n3; float dark, light, surf, period, echoT, echoB, room; } mu_S = { .dark = 700, .light = 2000, .surf = .05f, .period = 9, .echoT = .75f, .echoB = .5f, .room = .4f };
static const int mu_CN[4] = { 487, 571, 653, 751 };
static float mu_rnd(void) { mu_br = mu_br * 1664525u + 1013904223u; return (float)(mu_br >> 16) * (1 / 65536.f); }
static inline float mu_si(float p) { p -= (int)p; p *= 256; int i = (int)p; return mu_SI[i] + (mu_SI[i + 1] - mu_SI[i]) * (p - i); }
static void mu_sea_init(void) { for (int i = 0; i < 257; i++) mu_SI[i] = sinf(i * 6.2831853f / 256); }
static float mu_hz(float m) { return 440 * powf(2, (m - 69) / 12) / mu_FS; }
static void mu_sea_note(int ins, float m, float m2, float m3, float len, float g) { int b = 0; float w = 1e9f; for (int i = 0; i < mu_SV; i++) { if (!mu_sv[i].on) { b = i; break; } float q = mu_sv[i].g * mu_sv[i].e; if (q < w) { w = q; b = i; } } mu_SeaV *v = &mu_sv[b]; memset(v, 0, sizeof *v); v->ins = ins; v->f = mu_hz(m); v->f2 = mu_hz(m2); v->f3 = mu_hz(m3); v->len = len; v->g = g; v->e = 1; v->p = mu_rnd(); v->q = mu_rnd(); v->w = mu_rnd(); if (ins != mu_SWELL && ins != mu_DEEP) v->p = v->q = 0; v->on = 1; }
static __attribute__((noinline)) void mu_sea_run(float *o) {      /* 32 samples */
    float wet[32] = { 0 }, dry[32] = { 0 }; mu_S.t += 32 / mu_FS; const float T = mu_S.t, drift = 1 + .0030f * sinf(T * .82f) + .0018f * sinf(T * 1.93f + 1), lap = .5f - .5f * cosf(T * 6.2831853f / mu_S.period);
    for (int i = 0; i < mu_SV; i++) { mu_SeaV *v = &mu_sv[i]; if (!v->on) continue; const float t = v->t / mu_FS, t1 = (v->t + 32) / mu_FS; float f = v->f * drift, e0, e1; v->t += 32;
#define mu_EDGE(x, A, L, Z) ((x) < 0 ? 0 : (x) < (A) ? .5f - .5f * cosf(3.1415927f * (x) / (A)) : (x) < (L) ? 1 : (x) < (L) + (Z) ? .5f + .5f * cosf(3.1415927f * ((x) - (L)) / (Z)) : 0)
        switch (v->ins) {
        case mu_SWELL: case mu_DEEP: { const float A = v->len * .38f, Z = v->len * .5f; e0 = mu_EDGE(t, A, v->len, Z) * (.72f + .28f * sinf(t * 1.3f + v->w * 6)); e1 = mu_EDGE(t1, A, v->len, Z) * (.72f + .28f * sinf(t1 * 1.3f + v->w * 6)); if (t > v->len + Z) { v->on = 0; break; } float a = v->g * e0, d = (v->g * e1 - a) / 32; const float k2 = v->ins == mu_DEEP ? .35f : .16f * (.4f + lap), fa = f * 1.0022f, fb = f * .9978f; for (int n = 0; n < 32; n++) { v->p += fa; v->q += fb; const float x = mu_si(v->p), y = mu_si(v->q); wet[n] += a * (x + y + k2 * (x * y * 2) + .05f * mu_si(v->p * 3)) * .5f; a += d; } v->p -= (int)v->p; v->q -= (int)v->q; v->e = e1 + .1f; break; }
        case mu_SOFTKEY: case mu_PAN: case mu_LAMP: { const float D = v->ins == mu_SOFTKEY ? 1.5f : v->ins == mu_PAN ? 1.0f : 2.2f, at = v->ins == mu_SOFTKEY ? .018f : v->ins == mu_PAN ? .006f : .05f; e0 = expf(-t / D) * (t < at ? t / at : 1); e1 = expf(-t1 / D) * (t1 < at ? t1 / at : 1); if (e1 < .002f && t > .2f) { v->on = 0; break; } v->e = e1; float a = v->g * e0, d = (v->g * e1 - a) / 32; const float h = expf(-t / (D * .25f)), r2 = v->ins == mu_LAMP ? 2.01f : 2, r3 = v->ins == mu_PAN ? 2.98f : 4; const float k2 = v->ins == mu_SOFTKEY ? .20f + .25f * h : v->ins == mu_PAN ? .42f * h + .1f : .10f, k3 = v->ins == mu_PAN ? .22f * h : .06f * h; for (int n = 0; n < 32; n++) { v->p += f; v->q += f * 1.0025f; wet[n] += a * (.6f * mu_si(v->p) + .4f * mu_si(v->q) + k2 * mu_si(v->p * r2) + k3 * mu_si(v->p * r3)); a += d; } break; }
        case mu_WHALE: { const float L = v->len; e0 = mu_EDGE(t, L * .25f, L * .6f, L * .45f); e1 = mu_EDGE(t1, L * .25f, L * .6f, L * .45f); if (t > L * 1.05f) { v->on = 0; break; } v->e = e1 + .1f; float u = t / L, w = u < .4f ? u / .4f : 1, z = u < .4f ? 0 : (u - .4f) / .65f; if (z > 1) z = 1; w = w * w * (3 - 2 * w); z = z * z * (3 - 2 * z); f = v->f * powf(v->f2 / v->f, w) * powf(v->f3 / v->f2, z) * drift * (1 + .006f * sinf(t * 27) * u); float a = v->g * e0, d = (v->g * e1 - a) / 32; for (int n = 0; n < 32; n++) { v->p += f; const float s = mu_si(v->p); wet[n] += a * (s * .8f + .26f * mu_si(v->p * 2 + .1f) + .14f * mu_si(v->p * 3) * e0); a += d; } v->p -= (int)v->p; break; }
        case mu_BUB: { const float D = .045f + .03f * v->w; e0 = t < 0 ? 0 : expf(-t / D) * (t < .004f ? t / .004f : 1); e1 = expf(-t1 / D); if (e1 < .003f) { v->on = 0; break; } v->e = e1; f = v->f * (1 + t * (7 + 5 * v->w)); float a = v->g * e0, d = (v->g * e1 - a) / 32; for (int n = 0; n < 32; n++) { v->p += f; dry[n] += a * mu_si(v->p); a += d; } break; }
        } }
    const float cut = mu_S.dark * powf(mu_S.light / mu_S.dark, .5f + .5f * sinf(T * .23f - 1.2f) * .7f + .3f * (lap - .5f)), k = 1 - expf(-6.2831853f * cut / mu_FS), sa = mu_S.surf * (.25f + .75f * lap * lap), sk = .02f + .05f * lap;
    for (int n = 0; n < 32; n++) { const float x = mu_rnd() * 2 - 1; mu_S.n1 += sk * (x - mu_S.n1); mu_S.n2 += sk * (mu_S.n1 - mu_S.n2); mu_S.n3 += .006f * (mu_S.n2 - mu_S.n3); const float s = (mu_S.n2 - mu_S.n3) * sa * 9; mu_S.lo1 += k * (wet[n] - mu_S.lo1); mu_S.lo2 += k * (mu_S.lo1 - mu_S.lo2); o[n] = mu_S.lo2 * .55f + wet[n] * .12f + dry[n] * .6f + s; dry[n] = mu_S.lo2 + dry[n] * 1.2f + mv_send[n]; }
    const int el = (int)(mu_S.echoT * 5512.5f);       /* the echo at a quarter of the rate, the room at half */
    for (int n = 0; n < 8; n++) { const float x = (dry[n * 4] + dry[n * 4 + 1] + dry[n * 4 + 2] + dry[n * 4 + 3]) * .25f; const float q = mu_S.echo[(mu_S.ep + 5000 - el) % 5000] * (1 / 12000.f); mu_S.el += .55f * (q - mu_S.el); float z = (x + mu_S.el * mu_S.echoB) * 12000; mu_S.echo[mu_S.ep] = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); if (++mu_S.ep == 5000) mu_S.ep = 0; mu_er[n + 1] = mu_S.el; }
    for (int n = 0; n < 32; n++) { const float u = mu_er[n / 4] + (mu_er[n / 4 + 1] - mu_er[n / 4]) * ((n & 3) + 1) * .25f; o[n] += u * .5f; dry[n] += u * .6f; } mu_er[0] = mu_er[8];
    for (int i = 0; i < 32; i += 2) { const float x = (dry[i] + dry[i + 1]) * .5f * 9000; float y = 0; for (int c = 0; c < 4; c++) { int16_t *b = &mu_S.c[c][mu_S.cp[c]]; const float q = *b; mu_S.l[c] += .45f * (q - mu_S.l[c]); float z = x + mu_S.l[c] * .88f; *b = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); if (++mu_S.cp[c] >= mu_CN[c]) mu_S.cp[c] = 0; y += q; } y *= .25f; for (int c = 0; c < 2; c++) { int16_t *b = &mu_S.a[c][mu_S.ap[c]]; const float q = *b, z = y + q * .6f; *b = (int16_t)(z > 32000 ? 32000 : z < -32000 ? -32000 : z); y = q - z * .6f; if (++mu_S.ap[c] >= (c ? 53 : 137)) mu_S.ap[c] = 0; } y *= mu_S.room / 9000; o[i] += (mu_S.last + y) * .5f; o[i + 1] += y; mu_S.last = y; }
}

static volatile int8_t music_want = -1; static volatile uint8_t music_level = 255; static volatile float music_hush;
static struct { const uint8_t *p; int left, piece, have; uint32_t t, next; float g, dip, vol, rest; int notes, last; uint32_t dice; float b[32]; } MU = { .piece = -1, .dip = 1, .dice = 1 };
static void mu_wait(void) { while (*MU.p == 255) { MU.next += 255; MU.p++; } MU.next += *MU.p; }
static void mu_top(void) { MU.t = 0; MU.next = 0; MU.p = MU_PIECE[MU.piece].b; MU.left = MU_PIECE[MU.piece].n; mu_wait(); }
static float mu_dice(float a, float b) { MU.dice = MU.dice * 1664525u + 1013904223u; return a + (b - a) * (float)(MU.dice >> 16) * (1 / 65536.f); }
/* the tune: two or three quiet low notes out of the chord that is sounding, then a rest. Never written down, so it never comes round again */
static void mu_tune(void) {
    if ((MU.rest -= 32 / 22050.f) > 0) return; if (MU.notes <= 0) MU.notes = mu_dice(0, 3) < 2 ? 2 : 3;
    int c[40], n = 0, near = 0;
    for (int i = 0; i < mu_SV; i++) { const mu_SeaV *v = &mu_sv[i]; if (!v->on || (v->ins != mu_SWELL && v->ins != mu_DEEP) || v->t > v->len * .9f * mu_FS) continue; int m = (int)(69.5f + 12 * log2f(v->f * mu_FS / 440)); while (m >= 55) m -= 12; while (m < 55) m += 12; for (; m <= 67 && n < 40; m += 12) { int k = 0; while (k < n && c[k] != m) k++; if (k == n) c[n++] = m; } }
    if (!n) { MU.rest = .5f; return; }      /* between two chords: a moment later */
    for (int k = 0; k < n; k++) if (c[k] != MU.last && (!MU.last || (c[k] - MU.last <= 7 && MU.last - c[k] <= 7))) c[near++] = c[k];
    if (!near) near = n; MU.last = c[(int)mu_dice(0, near - .001f)]; mu_sea_note(mu_LAMP, MU.last, MU.last, MU.last, 1, MU_PIECE[MU.piece].tune * mu_dice(.7f, 1));
    { const float w = mu_dice(0, 3); MU.rest = w < 1 ? 1.6f : w < 2 ? 2.2f : 2.9f; } if (--MU.notes <= 0) MU.rest += mu_dice(13, 27), MU.last = 0;
}
static void mu_block(void) {      /* 32 samples */
    const float goal = music_want == MU.piece && MU.piece >= 0 ? music_level * (1 / 255.f) : 0; MU.vol += fmaxf(-.0010f, fminf(.0010f, goal - MU.vol));      /* about a second and a half each way */
    if (music_want != MU.piece && MU.vol < .002f) { MU.piece = music_want; MU.vol = 0; memset(mu_sv, 0, sizeof mu_sv); memset(mu_er, 0, sizeof mu_er); memset(&mu_S, 0, sizeof mu_S); if (MU.piece >= 0) { const float *k = MU_PIECE[MU.piece].sea; mu_S.dark = k[0]; mu_S.light = k[1]; mu_S.surf = k[2]; mu_S.period = k[3]; mu_S.echoT = k[4]; mu_S.echoB = k[5]; mu_S.room = k[6]; mu_top(); MU.rest = 9; MU.notes = MU.last = 0; } }
    if (MU.piece < 0 || (MU.vol <= 0 && !goal)) { memset(MU.b, 0, sizeof MU.b); return; }
    while (MU.left && (float)MU.t * (250 / 22050.f) >= MU.next) { const uint8_t *p = MU.p; mu_sea_note(p[1], p[2] * .5f, p[2] * .5f, p[2] * .5f, p[3] * .05f, MU_PIECE[MU.piece].full * expf(p[4] * -.034538776f)); MU.p += 5; if (--MU.left) mu_wait(); }
    MU.t += 32; if (!MU.left && (float)MU.t * (250 / 22050.f) >= MU_PIECE[MU.piece].loop) mu_top();      /* what still sounds goes on under the new beginning */
    mu_tune(); mu_sea_run(MU.b);
}
static int music_fill(int16_t *out, int n) {
    for (int o = 0; o < n;) {
        if (!MU.have) { mv_run(); mu_block(); MU.have = 32; } const int c = n - o < MU.have ? n - o : MU.have; const float d0 = MU.g, want = 1 - music_hush; MU.dip += (want - MU.dip) * (want < MU.dip ? .06f : .003f) * c * (1 / 32.f);
        MU.g = MU.piece >= 0 ? MU.dip * MU.vol * MU.vol * MU_PIECE[MU.piece].gain * 32768 * MUSIC_LOUD : 0; float g = d0; const float dg = (MU.g - d0) / c;
        for (int i = 0; i < c; i++, g += dg) { const int v = (int)(MU.b[32 - MU.have + i] * g + mv_out[32 - MU.have + i] * 32768); out[o + i] = (int16_t)(v > 32500 ? 32500 : v < -32500 ? -32500 : v); }
        o += c; MU.have -= c; }
    return n;
}
/* the setting: ON, QUIET or OFF, kept by itself under the name "music" */
static uint8_t s_music; static const char *const MUSIC_[3] = { "MUSIC: ON", "MUSIC: QUIET", "MUSIC: OFF" };
static void music_set(int k) { s_music = (uint8_t)k; music_level = k == 0 ? 255 : k == 1 ? 165 : 0; }
static void music_turn(int d) { music_set((s_music + 3 + d) % 3); if (mote->kv_save) mote->kv_save("music", &s_music, 1); }
static void music_start(void) { uint8_t k = 0; if (!mote->kv_load || mote->kv_load("music", &k, 1) != 1 || k > 2) k = 0; music_set(k); MU.dice = (uint32_t)mote->micros() | 1; mu_sea_init(); if (mote->audio_set_stream) mote->audio_set_stream(music_fill); }
