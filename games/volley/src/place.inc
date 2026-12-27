/* The sound of a place, while there is no music: voices far and near, each at its own moment, height and distance, so nothing repeats. Made by tools/ambience/make.py (change it there).
 * A call is a line of points followed by one clean tone and its overtones (from recordings: tools/ambience/trace.py); a struck thing is a few notes that die away; the sea is a slow swell. */
typedef struct __attribute__((may_alias)) { const uint8_t *d; float ph, f0, f1, a, l0, l1, g, up; int16_t at, len; uint8_t left, call, on; float p[3], e[3]; } Pvo;      /* it lies where the band's voices lie: they are never heard together */
#define PNV 10
#define PV ((Pvo *)mu_V)
typedef struct { float next, g, up; uint8_t left, call; } Pon;
#define PON ((Pon *)&PV[PNV])
_Static_assert(sizeof(Pvo) * PNV + sizeof(Pon) * PMOST <= sizeof mu_V, "no room for the voices of a place");
#ifdef PLACE_CLIP
static volatile uint8_t place_empty;      /* nobody in the stands */
#endif
static struct { float swell[2], len[2], amp[2], l1, l2, l3; const Place *p; uint32_t at; } PS;
static float p_rnd(void) { return mu_ns() * .5f + .5f; }
static MU_SMALL float p_voice(int call, float g, float up) {      /* begins it; how long it lasts */
    int b = 0; float w = 9; for (int i = 0; i < PNV; i++) { if (!PV[i].on) { b = i; break; } if (PV[i].g < w) { w = PV[i].g; b = i; } } Pvo *v = &PV[b]; const Pcall *c = &PCALL[call]; memset(v, 0, sizeof *v); v->call = (uint8_t)call; v->g = g * expf((c->n ? c->v - 40 : 0) * .0575646f); v->up = up; v->on = 1; float t = 0;
    if (!c->n) { v->f0 = 200 * exp2f(c->h[0] * (1 / 46.f)) * up * (1 / mu_FS); for (int i = 0; i < 3; i++) v->e[i] = 1; return c->h[1] * .05f; }
    v->d = c->d; v->left = c->n; v->f1 = c->d[1]; v->l1 = c->d[2]; for (int i = 0; i < c->n; i++) t += c->d[i * 3]; return t * (32 / mu_FS);
}
static MU_SMALL void p_run(Pvo *v, float *o) {      /* 32 samples */
    const Pcall *c = &PCALL[v->call];
    if (!c->n) {      /* struck: glass (three notes), or a bowl that is stroked: it swells first, and its two notes beat */
        static const float R[2][3] = { { 1, 2.32f, 4.25f }, { 1, 1.0035f, 2.71f } }, A[2][3] = { { .7f, .28f, .12f }, { .5f, .5f, .10f } }; const int bowl = c->h[2]; const float T = c->h[1] * .05f; const float t = v->at * (32 / mu_FS); v->at++; const float up = bowl ? fminf(1, t / (T * .3f)) : 1;
        for (int k = 0; k < 3; k++) { const float f = v->f0 * R[bowl][k]; if (f > .45f || v->e[k] < .002f) continue; const float e = v->e[k] * (bowl && t < T * .3f ? 1 : expf(-32 / mu_FS * (k && !(bowl && k == 1) ? 9.f : 5.f) / T)); float a = v->e[k] * A[bowl][k] * v->g * v->a, da = (e * A[bowl][k] * v->g * up - a) * (1 / 32.f), p = v->p[k]; for (int i = 0; i < 32; i++) { a += da; p += f; o[i] += a * mu_si(p); } v->p[k] = p - (int)p; v->e[k] = e; } v->a = up; if (v->e[0] < .003f) v->on = 0; return; }
    if (v->at >= v->len) { if (!v->left) { v->on = 0; return; } v->f0 = v->f1; v->l0 = v->l1; v->len = v->d[0]; v->f1 = v->d[1]; v->l1 = v->d[2]; v->d += 3; v->left--; v->at = 0; if (!v->len) return p_run(v, o); }
    v->at++; const float u = (float)v->at / v->len, l = v->l0 + (v->l1 - v->l0) * u, f = 200 * exp2f((v->f0 + (v->f1 - v->f0) * u) * (1 / 46.f)) * v->up * (1 / mu_FS), a1 = l < 1 ? 0 : v->g * expf((l - 63) * .0863469f), da = (a1 - v->a) * (1 / 32.f);
    for (int k = 0; k < 6; k++) { const int h = k ? c->h[k - 1] : 15; if (!h || f * (k + 1) > .43f) continue; float a = v->a, p = v->ph; const float q = expf((h - 15) * .2302585f); if (a + a1 > 0) for (int i = 0; i < 32; i++) { a += da; p += f; o[i] += a * q * mu_si(p * (k + 1)); } }
    v->ph += f * 32; v->ph -= (int)v->ph; v->a = a1;
}
static MU_SMALL void place_begin(int k) { memset(mu_V, 0, sizeof mu_V); memset(&PS, 0, sizeof PS); PS.p = &PLACE_[k]; mu_br ^= (uint32_t)(uintptr_t)mote->micros() | 1; for (int i = 0; i < PS.p->n; i++) PON[i].next = PWHAT[PS.p->first + i].gap * .25f * (.1f + .7f * p_rnd()); PS.len[0] = 5; PS.len[1] = 7; PS.swell[1] = .5f; PS.amp[0] = .7f; PS.amp[1] = .5f; mu_ROOM = PS.p->room; }
static MU_SMALL void place_run(float *o) {
    memset(o, 0, 32 * sizeof *o); const Place *P = PS.p;
    for (int i = 0; i < P->n; i++) { Pon *w = &PON[i]; const Pwhat *q = &PWHAT[P->first + i]; if ((w->next -= 32 / mu_FS) > 0) continue;
        if (!w->left) { w->left = (uint8_t)(1 + (int)(p_rnd() * q->again)); w->g = expf(-.115129f * (q->soft + p_rnd() * q->deep)); w->up = 1 + (p_rnd() - .5f) * .01f * q->vary; w->call = q->call + (int)(p_rnd() * q->span); } else if (q->span > 1 && p_rnd() < .45f) w->call = q->call + (int)(p_rnd() * q->span);      /* a song: each phrase said a few times, then another */
        const float t = p_voice(w->call, w->g * (.85f + .15f * p_rnd()), q->tuned ? exp2f(PTUNE[(int)(p_rnd() * PTUNES)] * (1 / 12.f)) : w->up * (1 + (p_rnd() - .5f) * .012f)); w->next = --w->left ? t + q->rest * .01f * (.8f + .4f * p_rnd()) : t + q->gap * .25f * (.35f + 1.3f * p_rnd()); }
    for (int i = 0; i < PNV; i++) if (PV[i].on) p_run(&PV[i], o);
#ifdef PLACE_SEA
    if (P->sea) { float s = .12f; for (int k = 0; k < 2; k++) { PS.swell[k] += 32 / mu_FS / PS.len[k]; if (PS.swell[k] >= 1) { PS.swell[k] = 0; PS.len[k] = 6 + 5 * p_rnd(); PS.amp[k] = .45f + .55f * p_rnd(); } const float u = PS.swell[k], e = u < .3f ? u / .3f : (1 - u) / .7f; s += PS.amp[k] * e * e; }      /* waves: up quickly, back slowly, brighter as they break */
        const float c = .035f + .075f * s, g = P->sea * .10f * s; for (int i = 0; i < 32; i++) { const float x = mu_ns(); PS.l1 += (x - PS.l1) * c; PS.l2 += (PS.l1 - PS.l2) * c; PS.l3 += (PS.l2 - PS.l3) * .012f; o[i] += (PS.l2 - PS.l3) * g; } }
#endif
#ifdef PLACE_CLIP
    if (P->crowd && !place_empty) { const MoteSound *m = PCROWD[P->crowd - 1]; const int8_t *d = (const int8_t *)m->pcm; const uint32_t n = (uint32_t)m->count - 2, X = 5000; const float g = P->crowdv * (1 / 12800.f); for (int i = 0; i < 32; i++) { const uint32_t p = PS.at >> 1; float v = d[p] + (PS.at & 1 ? (d[p + 1] - d[p]) * .5f : 0); if (p >= n - X) { const float u = (float)(p - (n - X)) / X; v = v * sqrtf(1 - u) + d[p - (n - X)] * sqrtf(u); } o[i] += v * g; if (++PS.at >= n * 2) PS.at = X * 2; } }      /* half the usual rate; the end melts into the beginning */
#endif
}
