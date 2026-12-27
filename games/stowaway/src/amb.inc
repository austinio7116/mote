/* The sound of each place, made as it plays: slow chords that never repeat the same way, a little moving air, and soft things far off (drips, night creatures, the hull settling).
 *  - every place is in a scale with E and B in it, because the coin sounds are E and B
 *  - six voices, each two notes a hair apart; each fades in, stays and fades out by itself, so there is no loop and no seam
 *  - an echo is the same note asked for again, softer: a real echo would need more memory than there is
 *  - numbers change every 64 samples and slide in between, so nothing clicks
 * The game writes only s_ambwant and s_ambvol; all the rest belongs to the sound side. design/ambbench.c plays the places into files. */
enum { A_DECK, A_BEHIND = 8, A_BOSS, A_HOME, A_WALK, NAMB };      /* the first eight are the kinds of deck, in the order of s_theme */
typedef struct { float gap; uint8_t vol, up, attack, fall, slide, wob, echo, rest, run; } Far;      /* mean seconds between; loudness; half-notes above the chord; attack 10 ms, fall 50 ms; slide in half-notes + 32 over its life; wobble; echoes, their distance 20 ms; notes in a run */
typedef struct { uint8_t ch[4][6]; float turn, pad, w2, w3, air, breath; uint8_t airn, sing; Far f[2]; } Amb;      /* four chords; seconds each; pad loudness, its 2nd and 3rd overtone; air: loudness, seconds a breath, the note it is centred on, how much it sings */
static const Amb AMB[NAMB] = {
    /* overgrown: a warm garden at night; small lights ringing upwards, a soft call among the leaves */
    [WILD] = { {{ 43, 55, 59, 62, 66, 69 }, { 52, 55, 59, 62, 66, 71 }, { 48, 55, 59, 64, 66, 71 }, { 50, 57, 62, 64, 66, 69 }}, 13, 1.0f, .16f, .05f, .5f, 9, 66, 3, {{ 5.5f, 46, 12, 5, 18, 32, 0, 2, 19, 3 }, { 9, 30, 12, 9, 7, 34, 6, 1, 26, 2 }} },
    /* flooded: slow water; drips that answer themselves, and once in a while something large and gentle singing far below */
    [FLOODED] = { {{ 40, 52, 59, 62, 67, 71 }, { 48, 55, 59, 62, 64, 71 }, { 45, 57, 60, 64, 67, 71 }, { 43, 55, 59, 62, 66, 69 }}, 15, .9f, .12f, .03f, 1.0f, 6, 62, 4, {{ 2.8f, 44, 24, 1, 3, 41, 0, 3, 13, 1 }, { 13, 50, 0, 60, 34, 27, 5, 1, 45, 2 }} },
    /* furnace: a deep glow, a slow bellows of warm air, embers falling */
    [FURNACE] = { {{ 40, 52, 59, 64, 66, 71 }, { 40, 52, 57, 61, 64, 71 }, { 42, 54, 57, 61, 64, 68 }, { 45, 52, 59, 61, 64, 68 }}, 14, .95f, .34f, .12f, 1.5f, 7, 57, 1, {{ 4.2f, 30, 24, 4, 9, 30, 0, 1, 15, 4 }, { 11, 48, 0, 45, 24, 32, 3, 0, 0, 1 }} },
    /* cargo hold: a great empty room; open chords, and the hull settling in long low notes */
    [CARGO] = { {{ 45, 52, 57, 62, 64, 71 }, { 50, 57, 62, 64, 66, 69 }, { 43, 50, 59, 62, 64, 69 }, { 40, 52, 59, 62, 64, 69 }}, 15, .9f, .24f, .08f, .7f, 12, 57, 3, {{ 7, 54, 0, 35, 26, 30, 2, 2, 42, 1 }, { 10, 34, 12, 12, 20, 32, 0, 3, 30, 2 }} },
    /* infested: strange but lovely; a slow pulse, and two creatures that call and answer */
    [INFESTED] = { {{ 40, 52, 59, 63, 66, 70 }, { 47, 54, 59, 63, 66, 70 }, { 49, 56, 59, 63, 66, 71 }, { 40, 52, 58, 63, 66, 68 }}, 12, .9f, .2f, .1f, .8f, 5, 58, 5, {{ 6, 42, 12, 16, 11, 37, 9, 1, 34, 2 }, { 3.4f, 52, 0, 9, 9, 31, 0, 1, 19, 1 }} },
    /* the derelict: nobody has been here for years; few notes, a slow tune half remembered */
    [HULK] = { {{ 45, 52, 57, 60, 64, 71 }, { 40, 52, 57, 62, 67, 71 }, { 41, 53, 57, 60, 64, 72 }, { 40, 52, 57, 62, 64, 71 }}, 17, .72f, .1f, .02f, .6f, 14, 64, 6, {{ 8, 50, 12, 6, 26, 32, 0, 3, 32, 4 }, { 15, 46, 0, 70, 30, 27, 4, 0, 0, 1 }} },
    /* the comet: ice; glass notes high up, and wind that sings with them */
    [COMET] = { {{ 52, 59, 64, 66, 71, 76 }, { 49, 56, 64, 66, 71, 75 }, { 45, 57, 64, 68, 71, 76 }, { 47, 59, 63, 66, 71, 78 }}, 14, .72f, .06f, .02f, .9f, 8, 76, 14, {{ 3.4f, 34, 12, 8, 30, 32, 0, 2, 22, 2 }, { 9, 26, 24, 10, 22, 32, 0, 3, 17, 1 }} },
    /* the black hole: the deepest; every far note sinks away */
    [HOLE] = { {{ 40, 47, 52, 59, 64, 66 }, { 40, 48, 52, 59, 64, 67 }, { 38, 50, 57, 59, 64, 66 }, { 40, 47, 54, 59, 62, 71 }}, 19, 1.0f, .26f, .1f, 1.0f, 17, 54, 6, {{ 5, 44, 12, 90, 44, 20, 0, 0, 0, 1 }, { 9, 38, 24, 50, 40, 20, 0, 1, 60, 1 }} },
    /* behind the hull: outside is the sky; still chords and stars */
    [A_BEHIND] = { {{ 48, 55, 59, 64, 66, 71 }, { 43, 55, 62, 66, 69, 71 }, { 52, 59, 62, 66, 71, 74 }, { 50, 57, 62, 66, 69, 76 }}, 16, .85f, .06f, .02f, .35f, 15, 71, 7, {{ 3.6f, 26, 24, 7, 24, 32, 0, 2, 24, 1 }, { 12, 30, 12, 40, 40, 32, 2, 0, 0, 2 }} },
    /* a great one: hardly there, low, holding its breath */
    [A_BOSS] = { {{ 40, 47, 52, 55, 59, 59 }, { 40, 48, 52, 55, 60, 60 }, { 40, 47, 52, 54, 59, 59 }, { 40, 45, 52, 57, 60, 60 }}, 12, .62f, .3f, .12f, .7f, 6, 52, 3, {{ 2.6f, 46, 0, 6, 9, 31, 0, 1, 14, 1 }, { 12, 34, 0, 60, 30, 29, 3, 0, 0, 1 }} },
    /* home: morning on the planet; open air, and small birds a long way off */
    [A_HOME] = { {{ 43, 55, 62, 66, 69, 71 }, { 45, 57, 61, 64, 69, 71 }, { 50, 57, 62, 66, 69, 76 }, { 47, 54, 62, 66, 69, 74 }}, 11, 1.0f, .14f, .04f, .6f, 8, 69, 3, {{ 4.5f, 26, 24, 3, 3, 35, 4, 1, 11, 4 }, { 6, 38, 12, 7, 24, 32, 0, 2, 26, 3 }} },
    /* the walk between decks, and the title: two calm chords and time to read */
    [A_WALK] = { {{ 52, 55, 59, 62, 66, 71 }, { 48, 55, 59, 64, 66, 71 }, { 52, 57, 59, 64, 67, 71 }, { 43, 55, 59, 62, 66, 71 }}, 12, .85f, .12f, .03f, .35f, 11, 64, 3, {{ 6, 40, 12, 7, 24, 32, 0, 2, 30, 2 }, { 13, 30, 12, 35, 30, 32, 2, 0, 0, 1 }} },
};
#define PADS 6
#define FARS 14
#define BT (64 / 22050.0f)      /* the usual block */
static volatile uint8_t s_ambwant = A_WALK, s_ambvol = 255, s_ambmix;      /* the place; how loud, 0 to 255; what is heard of it: 0 all, 1 the chords, 2 the place (only the listening page asks for 1 and 2) */
static struct { uint32_t p, q, i, j; float a, t, up, stay, down, lv; } s_pad[PADS];
static struct { uint32_t p; float f, a, e, k, dr, w, wp; uint16_t wait; uint8_t atk, on; } s_afar[FARS];
static struct { float lo, bd, sm, a, f, q, turn, br, vol, duck, g, since, next[2]; uint32_t rng; uint8_t at, ch; } s_air;
static float a_rnd(void) { s_air.rng = s_air.rng * 1664525u + 1013904223u; return (float)(s_air.rng >> 16) * (1 / 65536.f); }
static float a_note(float n) { return 440 * exp2f((n - 69) * (1 / 12.f)); }
static uint32_t a_inc(float hz) { return (uint32_t)(hz * 194783.6f); }      /* 2^32 / 22050 */
static inline float a_sin(uint32_t p) { const float *s = s_sin + (p >> 24); return s[0] + (s[1] - s[0]) * ((float)(p >> 8 & 0xffff) * (1 / 65536.f)); }
/* a voice begins again, on its note of the chord of this moment */
static void pad_begin(int v, const Amb *m, float up) { float hz = a_note(m->ch[s_air.ch][v]), d = .18f + .22f * a_rnd(); s_pad[v].i = a_inc(hz - d); s_pad[v].j = a_inc(hz + d); s_pad[v].t = 0; s_pad[v].up = up + 2.5f * a_rnd(); s_pad[v].stay = m->turn * (.35f + .5f * a_rnd()); s_pad[v].down = 4 + 3 * a_rnd(); s_pad[v].lv = (v == 0 ? .7f : v == 1 ? .8f : v == 5 ? .75f : .95f) * m->pad * (.75f + .25f * a_rnd()); }
static void far_begin(const Far *f, const Amb *m) {
    int n = 1 + (int)(a_rnd() * f->run), at = 2 + (int)(a_rnd() * 4), dir = f->slide < 32 ? -1 : 1; float wait = 0, vol = f->vol * (1 / 15.f) * (.6f + .4f * a_rnd());
    for (int k = 0; k < n; k++) { float hz = a_note(m->ch[s_air.ch][f->up || at < 4 ? at : at - 2] + f->up), v = vol;
        for (int e = 0; e <= f->echo; e++, v *= .42f) { int b = -1; for (int i = 0; i < FARS; i++) if (!s_afar[i].on) { b = i; break; } if (b < 0) return; float life = f->fall * .05f, w = wait + e * f->rest * .02f;      /* no free voice: that much less of it */
            s_afar[b].p = 0; s_afar[b].f = hz; s_afar[b].dr = exp2f((f->slide - 32) * (1 / 12.f) * BT / (life + f->attack * .01f)); s_afar[b].a = 0; s_afar[b].e = v; s_afar[b].k = expf(-BT * 3 / life); s_afar[b].w = f->wob * .0011f; s_afar[b].wp = a_rnd() * 6; s_afar[b].atk = f->attack; s_afar[b].wait = (uint16_t)(w / BT); s_afar[b].on = 1; }
        wait += f->rest * .02f * (.75f + .7f * a_rnd()) + f->attack * .004f; at += dir; if (at > 5) at = 3; if (at < 2) at = 4; vol *= .85f; }
}
/* the two loops that run for every sample */
static NOINL void amb_two(float *o, int N, uint32_t *P, uint32_t *Q, uint32_t i, uint32_t j, float a, float da, float w2, float w3) { uint32_t p = *P, q = *Q; const float c = w2 * .5f; for (int n = 0; n < N; n++) { p += i; q += j; float s = a_sin(p), t = a_sin(q); o[n] += a * (s * (1 + s * (w2 + s * w3)) + t * (1 + t * (w2 + t * w3)) - c - c); a += da; } *P = p; *Q = q; }
static NOINL void amb_one(float *o, int N, uint32_t *P, uint32_t i, float a, float da) { uint32_t p = *P; for (int n = 0; n < N; n++) { p += i; o[n] += a * a_sin(p); a += da; } *P = p; }
static NOINL void amb_air(float *o, int N, float a, float da, float f, float q) { float lo = s_air.lo, bd = s_air.bd, sm = s_air.sm; uint32_t r = s_air.rng; const float g = fminf(f * 1.6f, 1); for (int n = 0; n < N; n++) { r = r * 1664525u + 1013904223u; float x = (float)((int32_t)r >> 16) * (1 / 32768.f); lo += f * bd; bd += f * (x - lo - q * bd); sm += g * (bd - sm); o[n] += a * sm; a += da; } s_air.lo = lo; s_air.bd = bd; s_air.sm = sm; s_air.rng = r; }
/* one block of 64, added to the sounds; loud: how much the game is saying */
static NOINL void amb_block(int32_t *m, int N, float loud) {
    float o[64]; const float bt = N * (1 / 22050.f), IN = 1.f / N; memset(o, 0, sizeof o); int w = s_ambwant; if (!s_air.rng) { s_air.rng = 0x51c3a7u ^ (uint32_t)(uintptr_t)mote->micros(); s_air.at = 255; } if (w >= NAMB) w = A_WALK; const Amb *A = &AMB[w];
    if (s_air.at != w) { const int new = s_air.at != 255; s_air.since = 0; s_air.at = (uint8_t)w; s_air.ch = (uint8_t)(a_rnd() * 4) & 3; s_air.turn = A->turn; for (int k = 0; k < 2; k++) s_air.next[k] = 2 + A->f[k].gap * a_rnd();
        for (int v = 0; v < PADS; v++) if (new) { s_pad[v].stay = 0; s_pad[v].down = .9f + .5f * a_rnd(); s_pad[v].lv = s_pad[v].a; s_pad[v].t = s_pad[v].up; } else { s_pad[v].lv = s_pad[v].a = 0; s_pad[v].up = s_pad[v].stay = 0; s_pad[v].down = .2f + v * .5f; }
        for (int i = 0; i < FARS; i++) if (s_afar[i].wait) s_afar[i].on = 0, s_afar[i].wait = 0; else if (s_afar[i].on) s_afar[i].k = fminf(s_afar[i].k, .985f); }      /* the old place lets go within a second or two */
    { float to = s_ambvol * (1 / 255.f); s_air.vol += (to - s_air.vol) * (to < s_air.vol ? .012f : .004f); to = loud > .5f ? fmaxf(.35f, 1 - (loud - .5f) * .9f) : 1; s_air.duck += (to - s_air.duck) * (to < s_air.duck ? .08f : .003f); }
    if (s_air.vol < .002f && s_ambvol == 0) return;      /* off costs nothing */
    s_air.since += bt; if ((s_air.turn -= bt) <= 0) { s_air.turn = A->turn * (.8f + .5f * a_rnd()); s_air.ch = (uint8_t)((s_air.ch + 1 + (a_rnd() > .7f)) & 3); }
    const float pm = s_ambmix == 2 ? 0 : 1, fm = s_ambmix == 1 ? 0 : 1;
    for (int v = 0; v < PADS; v++) { float t = s_pad[v].t += bt, a, b = s_pad[v].up, c = b + s_pad[v].stay, d = c + s_pad[v].down; if (t >= d) { a = 0; pad_begin(v, A, s_air.since < 2.5f ? .8f : 3); } else { float k = t < b ? t / b : t < c ? 1 : 1 - (t - c) / s_pad[v].down; a = k * k * (3 - 2 * k) * s_pad[v].lv; } float was = s_pad[v].a; s_pad[v].a = a; if (was + a > 0 && pm > 0) amb_two(o, N, &s_pad[v].p, &s_pad[v].q, s_pad[v].i, s_pad[v].j, was, (a - was) * IN, A->w2, A->w3); }
    { float br = s_air.br += bt * 6.2831853f / A->breath; if (br > 62.831853f) br = s_air.br -= 62.831853f; float s = .62f + .38f * fsin(br) * fcos(br * .3f + 1), to = fm * 5 * A->air * s * s, was = s_air.a, fc = a_note(A->airn) * (1 + (A->sing > 8 ? .02f : .22f) * fsin(br * .7f)) * .000285f; if (!s_air.f) s_air.f = fc; s_air.f += (fc - s_air.f) * .01f; s_air.a += (to - was) * .006f; if (!s_air.q) s_air.q = 1.6f / A->sing; s_air.q += (1.6f / A->sing - s_air.q) * .01f; const float q = s_air.q; amb_air(o, N, was * q * 2.6f, (s_air.a - was) * q * 2.6f * IN, s_air.f, q); }
    if (fm > 0) for (int k = 0; k < 2; k++) if ((s_air.next[k] -= bt) <= 0) { s_air.next[k] = A->f[k].gap * (.4f + 1.3f * a_rnd()); far_begin(&A->f[k], A); }
    for (int i = 0; i < FARS; i++) if (s_afar[i].on) { if (s_afar[i].wait) { s_afar[i].wait--; continue; } float was = s_afar[i].a, at = s_afar[i].atk * .01f, to; if (s_afar[i].on == 1) { to = was + s_afar[i].e * bt / at; if (to >= s_afar[i].e) { to = s_afar[i].e; s_afar[i].on = 2; } } else { to = was * s_afar[i].k; if (to < .004f) { to = 0; s_afar[i].on = 0; } }
        s_afar[i].f *= s_afar[i].dr; float hz = s_afar[i].f; if (s_afar[i].w > 0) { s_afar[i].wp += bt * 28; hz *= 1 + s_afar[i].w * fsin(s_afar[i].wp); } s_afar[i].a = to; amb_one(o, N, &s_afar[i].p, a_inc(hz), was, (to - was) * IN); }
    float g1 = 400 * s_air.vol * s_air.duck, x = s_air.g, dg = (g1 - x) * IN; s_air.g = g1; for (int n = 0; n < N; n++) { m[n] += (int32_t)(o[n] * x); x += dg; }
}
static void amb_add(int32_t *m, int n) { float l = 0; for (int i = 0; i < SYN; i++) if (s_syn[i].on) l += s_syn[i].vol * s_syn[i].gain; amb_block(m, n, l); }
