/* How the bosses learn you: two neural networks of two hidden layers, trained here, on the console, during every match of every run:
 *   the reader  guesses your next stroke: where it goes, which shot, how well timed, how hard;
 *   the planner guesses how much a stroke of theirs will hurt you.
 * They see both players and how they move, the ball, your last three strokes, the score, the court, and counts of what you usually do when it is like this.
 * All four bosses watch every match and share what they know: the boss waits where the reader says and plays what the planner likes, each after its own taste. It is kept from run to run.
 * They start from what is true of many different players (brain.h, design/school.c). They never see the buttons. */
#ifndef N1
#define N1 32
#define N2 20
#endif
#define NC 28               /* what both see (common) */
#define NS (NC + 28)        /* the reader sees also the ball that comes */
#define NK 14
#define NP (NC + NK)        /* the planner sees also a stroke */
#define NO 12               /* left middle right; topspin flat slice lob drop; early clean late; power */
#define NMEM 256
typedef struct { float a[NS + 1][N1], c[N1 + 1][N2], o[N2 + 1][NO]; } Reader; typedef struct { float a[NP + 1][N1], c[N1 + 1][N2], o[N2 + 1]; } Planner;
#define NWEIGHT ((int)((sizeof(Reader) + sizeof(Planner)) / sizeof(float)))
enum { W_LEFT, W_RIGHT, W_RUNL, W_RUNR, W_SHORT, W_LOBBED, W_LOW, W_HIGH, W_FAST, W_CLOSE, W_SERVER, W_SERVEL, W_AFTER, W_JOINT = W_AFTER + 9, NWHEN = W_JOINT + 6 }; enum { H_LOW, H_LOB, H_DROP, H_FAST, H_LEFT, H_RIGHT, H_AGAINST, NHURT };
typedef struct { uint8_t went[NWHEN][3], shot[NWHEN][5], time[NWHEN][3], hurt[NHURT][2]; float stand, hold, power; uint16_t strokes, met[4], beat[4]; } Habits;      /* counts: where you hit, what and how well timed, by situation; how often such a stroke came and how often it cost you; where you wait, how long you aim, how hard you hit */
typedef struct { uint32_t magic; Habits h; float top[2]; int16_t w[(sizeof(Reader) + sizeof(Planner)) / sizeof(float)]; } Kept;      /* as it is saved */
#define BMAGIC 0x564d4e33u
#include "brain.h"
typedef struct { Reader r; Planner p; Habits h; Kept keep; struct { int8_t x[NS]; uint8_t dir, kind, time, power, serve; } mr[NMEM]; struct { int8_t x[NP]; uint8_t y; } mp[NMEM]; } Mind;
static Mind *m_; static int s_mindon, s_mindw, s_study, s_plays, s_dumb;      /* loaded; whose taste; does anybody watch; does the boss itself play */
static int s_nr, s_np, s_todo; static uint32_t s_mrng = 0x9d2c5681u;
static int s_have, s_open, s_hurts, s_said, s_hits, s_fools, s_guessed; static uint32_t s_when_; static struct { int8_t d, k; float q; } s_last[3] = { { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 } }; static float s_xr[NS], s_guess[NO], s_lean, s_say_, s_quiet;
static void score_of(float *s);      /* your hearts, theirs, are your lamps lit */
static float mrnd(void) { s_mrng ^= s_mrng << 13; s_mrng ^= s_mrng >> 17; s_mrng ^= s_mrng << 5; return (s_mrng & 0xffffff) / 16777216.0f; }
/* ---- the arithmetic. Hidden cells: v when positive, a tenth of it when negative */
#define LEAK .1f
static void layer(const float *a, const float *x, int n, float *h, int m, int bent) {      /* a[n + 1][m], the last row is what is always added */
    for (int k = 0; k < m; k++) h[k] = a[n * m + k]; for (int i = 0; i < n; i++, a += m) if (x[i] != 0) { const float v = x[i]; for (int k = 0; k < m; k++) h[k] += a[k] * v; } if (bent) for (int k = 0; k < m; k++) if (h[k] < 0) h[k] *= LEAK; }
static void back_(float *a, const float *x, int n, const float *h, float *e, int m, float *g, float rate) {      /* e: what each cell should have been more; g: the same for the layer below */
    if (h) for (int k = 0; k < m; k++) if (h[k] < 0) e[k] *= LEAK; if (g) for (int i = 0; i < n; i++) { float s = 0; const float *w = a + i * m; for (int k = 0; k < m; k++) s += w[k] * e[k]; g[i] = s; }
    for (int i = 0; i <= n; i++, a += m) { const float v = (i < n ? x[i] : 1) * rate; if (v != 0) for (int k = 0; k < m; k++) a[k] += e[k] * v; } }
static void soft_(float *s, int n) { float m = s[0], t = 0; for (int j = 1; j < n; j++) m = fmaxf(m, s[j]); for (int j = 0; j < n; j++) t += s[j] = expf(s[j] - m); for (int j = 0; j < n; j++) s[j] /= t; }
static void read_(const float *x, float *h, float *c, float *o) { layer(m_->r.a[0], x, NS, h, N1, 1); layer(m_->r.c[0], h, N1, c, N2, 1); layer(m_->r.o[0], c, N2, o, NO, 0); soft_(o, 3); soft_(o + 3, 5); soft_(o + 8, 3); }
static float plan_(const float *x, float *h, float *c) { float o; layer(m_->p.a[0], x, NP, h, N1, 1); layer(m_->p.c[0], h, N1, c, N2, 1); layer(m_->p.o, c, N2, &o, 1, 0); return o; }
#ifndef MRATE
#define MRATE .003f       /* how fast it learns */
#endif
#ifndef TRATE
#define TRATE .8f         /* how much faster in the school */
#endif
#ifndef PRATE
#define PRATE .008f
#endif
#ifndef AGAIN
#define AGAIN 10          /* how often a stroke is gone over again */
#endif
#ifndef RTRUST
#define RTRUST .85f       /* how far it trusts its guess, and its plan, in the end */
#endif
#ifndef PTRUST
#define PTRUST .85f
#endif
#ifndef PTEMP
#define PTEMP .05f        /* how often it plays the second best */
#endif
static float s_mrate = 1;
static void study_one(void) {      /* one step of learning for each network, from a remembered stroke: the newer, the likelier */
    float h[N1], c[N2], g1[N1], g2[N2];
    if (s_nr) { const int n = s_nr < NMEM ? s_nr : NMEM, i = (s_nr - 1 - (int)(powf(mrnd(), 1.4f) * n)) % NMEM; float x[NS], o[NO], e[NO]; for (int k = 0; k < NS; k++) x[k] = m_->mr[i].x[k] / 64.0f; read_(x, h, c, o);
        for (int j = 0; j < 3; j++) { e[j] = (j == m_->mr[i].dir) - o[j]; e[j + 8] = m_->mr[i].serve ? 0 : ((j == m_->mr[i].time) - o[j + 8]) * .4f; } for (int j = 0; j < 5; j++) e[j + 3] = ((j == m_->mr[i].kind) - o[j + 3]) * .5f; e[11] = cl(m_->mr[i].power / 128.0f - o[11], -.5f, .5f) * .3f;
        const float r = MRATE * s_mrate; back_(m_->r.o[0], c, N2, 0, e, NO, g2, r); back_(m_->r.c[0], h, N1, c, g2, N2, g1, r); back_(m_->r.a[0], x, NS, h, g1, N1, 0, r); }
    if (s_np) { const int n = s_np < NMEM ? s_np : NMEM, i = (s_np - 1 - (int)(powf(mrnd(), 1.4f) * n)) % NMEM; float x[NP]; for (int k = 0; k < NP; k++) x[k] = m_->mp[i].x[k] / 64.0f; float e = cl(m_->mp[i].y / 255.0f - plan_(x, h, c), -.6f, .6f);
        const float r = PRATE * s_mrate; back_(m_->p.o, c, N2, 0, &e, 1, g2, r); back_(m_->p.c[0], h, N1, c, g2, N2, g1, r); back_(m_->p.a[0], x, NP, h, g1, N1, 0, r); } }
static void mind_tick(void) { for (int i = 0; i < 3 && s_todo > 0; i++, s_todo--) study_one(); }      /* a few at a time: it is never felt */
/* ---- kept between runs: the numbers in two bytes each */
static void mind_save(void) { if (!s_mindon || s_dumb) return; Kept *k = &m_->keep; k->magic = BMAGIC; k->h = m_->h; const int n0 = sizeof(Reader) / sizeof(float); const float *f = (const float *)m_; for (int q = 0; q < 2; q++) { const int a = q ? n0 : 0, z = q ? NWEIGHT : n0; float t = 1e-6f; for (int i = a; i < z; i++) t = fmaxf(t, fabsf(f[i])); k->top[q] = t; for (int i = a; i < z; i++) k->w[i] = (int16_t)(f[i] / t * 32767); } mote->kv_save("mind", k, sizeof *k); }
static void mind_born(void) { memset(&m_->h, 0, sizeof m_->h); m_->h.power = .6f; float *f = (float *)m_; for (int i = 0; i < NWEIGHT; i++) f[i] = i < NBRAIN ? BRAIN[i] * (i < (int)(sizeof(Reader) / sizeof(float)) ? BRAINK : BRAINP) : 0; s_nr = s_np = s_todo = 0; }
static void mind_room(void) { if (!m_) { m_ = mote->alloc(sizeof(Mind)); memset(m_, 0, sizeof *m_); } }
static void mind_of(int w) {      /* a match of the roguelike: they watch. w: whose taste it is */
    s_mindw = w; if (s_mindon) return; s_mindon = 1; mind_born(); Kept *k = &m_->keep; const int n0 = sizeof(Reader) / sizeof(float);
    if (mote->kv_load("mind", k, sizeof *k) == (int)sizeof *k && k->magic == BMAGIC) { m_->h = k->h; float *f = (float *)m_; for (int i = 0; i < NWEIGHT; i++) f[i] = k->w[i] / 32767.0f * k->top[i >= n0]; } }
static void mind_forget(void) { s_mindon = 1; mind_born(); mind_save(); }
/* ---- what they see */
static int zone(float x) { return x < -1.35f ? 0 : x > 1.35f ? 2 : 1; }
static int kind_(void) { return b.shot == LOB ? 3 : b.shot == SLICE ? b.serve || g_[0].taz > -.3f ? 2 : 4 : b.shot == FLAT ? 1 : 0; }
static float share(const uint8_t *c, int n, int j, float even) { int s = 0; for (int i = 0; i < n; i++) s += c[i]; return (c[j] + even * 3) / (s + 3) - even; }      /* how much more often than usual */
static void count(uint8_t *c, int n, int j, int top) { int s = 0; for (int i = 0; i < n; i++) s += c[i]; if (s >= top) for (int i = 0; i < n; i++) c[i] -= c[i] >> 2; c[j]++; }
static void common(float *x) {      /* who stands where and runs how, what you did last, the score, the court */
    int n = 0; x[n++] = g_[0].x / 5; x[n++] = cl((g_[0].z + 11.5f) / 5, -1, 1.5f); x[n++] = g_[0].vx / RUN; x[n++] = g_[0].vz / RUN; x[n++] = g_[1].x / 5; x[n++] = cl((11.5f - g_[1].z) / 5, -1, 1.5f);
    for (int i = 0; i < 3; i++) { x[n++] = s_last[i].d == 0; x[n++] = s_last[i].d == 2; x[n++] = s_last[i].k >= 2; x[n++] = s_last[i].k == 1; x[n++] = s_last[i].q; }
    x[n++] = cl(s_rally / 12.0f, 0, 1.5f); score_of(x + n); n += 3; x[n++] = s_surf == CLAY; x[n++] = s_surf == GRASS; x[n] = 1; }      /* 28 */
static void see(int serving) {      /* what can be seen when the ball leaves the other side, or before you serve */
    if (!s_study) return; float *x = s_xr; memset(s_xr, 0, sizeof s_xr); s_have = 1; s_when_ = 0; common(x); x += NC; const int after = W_AFTER + s_last[0].d * 3 + s_last[1].d; int joint = s_boxx < 0 ? W_SERVER : W_SERVEL;
    if (serving) { x[0] = 1; x[1] = s_boxx; x[2] = s_second > 0; s_when_ = 1u << (s_boxx < 0 ? W_SERVER : W_SERVEL); }
    else { const Meet m = meet(&b, 0, g_[0].z); const int no = m.t > 98; const float dx = no ? 0 : m.x - g_[0].x, need = dx / (RUN * fmaxf(m.t, .3f)), own = dx * (g_[0].left ? -1 : 1); x[3] = no ? 0 : cl(m.x / 4, -1.5f, 1.5f); x[4] = cl(need, -1.3f, 1.3f); x[5] = cl(fabsf(need), 0, 1.3f); x[6] = m.z > -7; x[7] = no ? 0 : cl(m.y - 1, -1, 1); x[8] = cl(no ? 1 : 1.4f - m.t, -1, 1); x[9] = b.shot == LOB; x[10] = b.shot == SLICE; x[11] = b.shot == FLAT; x[12] = own < 0; x[13] = fabsf(dx) < .7f; x[14] = b.vx / 6; x[15] = m.v / 20;
        joint = W_JOINT + (m.x > 0) * 3 + (need < -.42f ? 0 : need > .42f ? 2 : 1); s_when_ = (x[3] < -.34f ? 1u << W_LEFT : x[3] > .34f ? 1u << W_RIGHT : 0) | (need < -.42f ? 1u << W_RUNL : need > .42f ? 1u << W_RUNR : 0) | (x[6] ? 1u << W_SHORT : 0) | (b.shot == LOB ? 1u << W_LOBBED : 0) | (m.y < .5f ? 1u << W_LOW : m.y > 1.45f ? 1u << W_HIGH : 0) | (m.t < 1 ? 1u << W_FAST : 0) | (fabsf(dx) < .7f ? 1u << W_CLOSE : 0) | 1u << after | 1u << joint; }
    { float s[9] = { 0 }; int n = 0; for (int i = 0; i < NWHEN; i++) if (s_when_ >> i & 1) { const Habits *h = &m_->h; if (i >= W_AFTER) break; n++; for (int j = 1; j < 5; j++) s[j + 1] += share(h->shot[i], 5, j, .2f); s[6] += share(h->time[i], 3, 0, .333f); s[7] += share(h->time[i], 3, 2, .333f); } for (int j = 2; j < 8; j++) x[16 + j] = n ? s[j] / n * 1.5f : 0;      /* what you usually do when it is like this */
      x[16] = share(m_->h.went[joint], 3, 0, .333f) * 2; x[17] = share(m_->h.went[joint], 3, 2, .333f) * 2; if (!serving) { x[24] = share(m_->h.went[after], 3, 0, .333f) * 2; x[25] = share(m_->h.went[after], 3, 2, .333f) * 2; } x[26] = m_->h.hold; x[27] = m_->h.stand / 4; }
    float h[N1], c[N2]; read_(s_xr, h, c, s_guess); s_guessed = 1; s_lean = s_deep = 0; if (!s_plays || s_dumb) return;
    /* where to wait: the place from which most of what is expected can be reached. Knowing nothing, that is the middle. Further in for a short one, further back for a hard one */
    const float n = m_->h.strokes, tr = RTRUST * n / (n + 25); float p[3], best = 1e9f, bx = 0; for (int j = 0; j < 3; j++) p[j] = s_guess[j] * tr + (1 - tr) / 3;
    for (int i = -14; i <= 14; i++) { const float q = i * .25f; float v = .012f * fabsf(q); for (int j = 0; j < 3; j++) { const float d = fabsf(q - (j - 1) * (serving ? 1.7f : 4.0f)) - (serving ? .4f : 1.3f); if (d > 0) v += p[j] * d * d; } if (v < best) { best = v; bx = q; } }
    if (serving) bx = cl(bx, -1.1f, 1.1f); s_lean = bx; s_deep = tr * (cl((s_guess[11] - .62f) * 5, -.5f, 1) - 3.2f * cl(s_guess[7] * 1.5f - .4f, 0, 1) - .8f * cl(s_guess[8] + s_guess[10] - .5f, 0, .5f)); if (!serving) s_wantx = bx; }
static void price_(int y) { if (!s_open) return; const int i = (s_np - 1) % NMEM; m_->mp[i].y = (uint8_t)y; s_todo += AGAIN; if (s_todo > 400) s_todo = 400; if (y > 128) for (int k = 0; k < NHURT; k++) if (s_hurts >> k & 1) m_->h.hurt[k][1]++; }
static void stroke_(float *x, int shot, float ax, float az, float y) {      /* a stroke of theirs, as it meets you */
    const float d = (ax * 3.3f - g_[0].x) / 5, v = g_[0].vx / RUN; x += NC; x[0] = shot == FLAT; x[1] = shot == SLICE; x[2] = shot == LOB; x[3] = ax; x[4] = az > 0; x[5] = az < 0; x[6] = cl(d, -1.5f, 1.5f); x[7] = cl(fabsf(d), 0, 1.5f); x[8] = cl(d * v, -1, 1); x[9] = x[2] * cl((g_[0].z + 11.5f) / 5, -1, 1.5f); x[10] = x[7] * x[0]; x[11] = x[5] * (g_[0].z < -11); x[12] = cl(y - 1, -1, 1); x[13] = d * (g_[0].left ? -1 : 1) < 0; }
static void mind_hit(int w) {      /* a stroke has been played */
    if (!s_study) return; Habits *H = &m_->h; if (w) {      /* theirs: watch what comes of it */
        H->stand += (g_[0].x - H->stand) * .03f; s_open = 0; if (!b.serve) { float x[NP]; const int az = s_az > 0 ? 1 : s_az < 0 ? -1 : 0, i = s_np++ % NMEM; common(x); stroke_(x, b.shot, s_ax, az, b.y); for (int k = 0; k < NP; k++) m_->mp[i].x[k] = (int8_t)(cl(x[k], -1.9f, 1.9f) * 64); m_->mp[i].y = 40; s_open = 1; const float *q = x + NC;
            s_hurts = (b.shot == SLICE && az >= 0 ? 1 << H_LOW : 0) | (b.shot == LOB ? 1 << H_LOB : 0) | (az < 0 ? 1 << H_DROP : 0) | (b.shot == FLAT ? 1 << H_FAST : 0) | (q[6] < -.45f ? 1 << H_LEFT : q[6] > .45f ? 1 << H_RIGHT : 0) | (q[8] < -.2f ? 1 << H_AGAINST : 0); for (int k = 0; k < NHURT; k++) if (s_hurts >> k & 1) { if (H->hurt[k][0] > 60) { H->hurt[k][0] /= 2; H->hurt[k][1] /= 2; } H->hurt[k][0]++; } }
        see(0); return; }
    if (s_open) price_((int)(25 + 90 * (1 - g_[0].contact))); s_open = 2 * (s_open > 0);      /* yours: how good an answer was it, and where was it meant to go */
    if (!s_have) return; s_have = 0; float x, z; Ball q = b; land(&q, &x, &z); const int sv = b.serve, d = sv ? fabsf(x - s_boxx * 2.35f) < .75f ? 1 : x < s_boxx * 2.35f ? 0 : 2 : g_[0].tax < -.35f ? 0 : g_[0].tax > .35f ? 2 : 1, k = kind_(), t = g_[0].lastq == 0 ? sv ? 1 : 2 : g_[0].lastq == 1 ? 0 : 1, i = s_nr++ % NMEM; const float pw = cl(fabsf(b.vz) / 24, 0, 1.9f);
    int gk = 0; for (int j = 1; j < 5; j++) if (s_guess[3 + j] > s_guess[3 + gk]) gk = j; LOGF("READ want %d guess %.2f %.2f %.2f kind %d guess %d lean %.2f deep %.2f n%d\n", d, s_guess[0], s_guess[1], s_guess[2], k, gk, s_lean, s_deep, H->strokes);
    for (int j = 0; j < NS; j++) m_->mr[i].x[j] = (int8_t)(cl(s_xr[j], -1.9f, 1.9f) * 64); m_->mr[i].dir = (uint8_t)d; m_->mr[i].kind = (uint8_t)k; m_->mr[i].time = (uint8_t)t; m_->mr[i].power = (uint8_t)(pw * 128); m_->mr[i].serve = (uint8_t)sv; s_todo += AGAIN; if (H->strokes < 60000) H->strokes++;
    for (int j = 0; j < NWHEN; j++) if (s_when_ >> j & 1) { count(H->went[j], 3, d, 40); count(H->shot[j], 5, k, 40); if (!sv) count(H->time[j], 3, t, 40); }
    if (!sv) { H->hold += (cl(g_[0].setT, 0, 1) - H->hold) * .05f; H->power += (pw - H->power) * .05f; s_last[2] = s_last[1]; s_last[1] = s_last[0]; s_last[0].d = (int8_t)d; s_last[0].k = (int8_t)k; s_last[0].q = 1 - g_[0].contact; }
    if (s_plays && fabsf(s_lean) > .55f) { const int side = s_lean < 0 ? 0 : 2; const int loud = fabsf(s_lean) > .9f && s_time > s_quiet; if (loud && d != 1) { s_say_ = .9f; s_quiet = s_time + 5; s_said = d == side ? 1 : 2; LOGF("SAY %d %d\n", s_said, s_frames); } if (d == side) { s_hits++; s_react *= .75f; } else if (d == 2 - side) { s_fools++; s_react *= 1.2f; } }
    if (s_plays && !s_dumb && gk == k && s_guess[3 + gk] > .6f) s_react *= .88f; }      /* it knew which shot was coming */
static void mind_point(int win, int why) { if (!s_study) return; if (s_open == 1) price_(win == 1 ? 255 : 0); else if (s_open == 2 && b.by == 0) price_(win == 1 ? 225 : why == WHY_WIN ? 0 : 20); s_open = 0; s_have = 0; }
/* the boss chooses a stroke: the one that should hurt you most, though not always the same */
static int mind_plan(float y, int hurried, int *shot, float *ax, float *az) {
    if (!s_plays || s_dumb) return 0; const float n = m_->h.strokes; if (mote_frand() > PTRUST * n / (n + 40)) return 0; float x[NP], h[N1], c[N2], v[24], top = -9; int o = 0; static const int8_t KIND[8][2] = { { FLAT, 1 }, { FLAT, 0 }, { SPIN, 1 }, { SPIN, 0 }, { SLICE, 1 }, { SLICE, -1 }, { LOB, 0 }, { LOB, 1 } }; common(x);
    for (int i = 0; i < 24; i++) { const int s = KIND[i / 3][0], a = i % 3 - 1, z = KIND[i / 3][1]; v[i] = -9; if ((s == FLAT && y < .5f) || (hurried && s == FLAT) || (y > 1.7f && s != FLAT) || (z < 0 && (hurried || g_[0].z > -10.5f))) continue; stroke_(x, s, a * .92f, z, y);
        v[i] = plan_(x, h, c) + (s_mindw == 0 ? (z > 0) * .05f - (s == FLAT) * .10f - (z < 0) * .10f : s_mindw == 1 ? (a != 0) * .06f : s_mindw == 2 ? (z < 0) * .07f + (s == SLICE || s == LOB) * .05f : 0)      /* the taste of each: safe and deep, wide, sly, none */
            + (s == LOB && g_[0].z < -9 ? -.08f : 0) - (a && hurried ? .04f : 0); if (v[i] > top) top = v[i]; }
    float sum = 0; for (int i = 0; i < 24; i++) sum += v[i] = v[i] < -8 ? 0 : expf((v[i] - top) / PTEMP); float r = mote_frand() * sum; while (o < 23 && (r -= v[o]) > 0) o++; if (v[o] <= 0) return 0; *shot = KIND[o / 3][0]; *ax = (o % 3 - 1) * .92f; *az = KIND[o / 3][1]; LOGF("PLAN shot%d ax%.1f az%.0f best %.2f\n", *shot, *ax, *az, top); return 1; }
/* what they have noticed, in words: only what they have really seen */
static int mind_words(const Habits *m, const char **a, const char **z, int k, int nth) {      /* k 0: what you do; 1: what hurts you. nth: the clearest, the next one.. */
    static const char *const W[NWHEN] = { "FROM YOUR LEFT SIDE", "FROM YOUR RIGHT SIDE", "WHEN YOU RUN LEFT", "WHEN YOU RUN RIGHT", "ON SHORT BALLS", "AFTER A LOB", "ON LOW BALLS", "ON HIGH BALLS", "ON FAST BALLS", "WHEN IT COMES AT YOU", "FROM THE RIGHT SIDE", "FROM THE LEFT SIDE" };
    static const char *const D[2][3] = { { "YOU HIT LEFT", "YOU HIT THE MIDDLE", "YOU HIT RIGHT" }, { "YOU SERVE LEFT", "YOU SERVE DOWN THE MIDDLE", "YOU SERVE RIGHT" } }, *const S_[5] = { "YOU PLAY TOPSPIN", "YOU HIT IT FLAT", "YOU SLICE", "YOU LOB", "YOU PLAY A DROP SHOT" }, *const T[3] = { "YOU HIT TOO EARLY", 0, "YOU HIT TOO LATE" };
    static const char *const H[NHURT] = { "LOW SLICES TROUBLE YOU", "LOBS TROUBLE YOU", "DROP SHOTS TROUBLE YOU", "FAST BALLS TROUBLE YOU", "BALLS TO THE LEFT HURT YOU", "BALLS TO THE RIGHT HURT YOU", "THE WRONG FOOT BEATS YOU" };
    if (k) { uint32_t used = 0; for (;; nth--) { int bi = -1; float bs = .16f; for (int i = 0; i < NHURT; i++) if (m->hurt[i][0] >= 5 && !(used >> i & 1)) { const float s = (m->hurt[i][1] - .5f) / m->hurt[i][0]; if (s > bs) { bs = s; bi = i; } } if (bi < 0) return 0; used |= 1u << bi; if (nth <= 0) { *a = H[bi]; *z = ""; return 1; } } }
    uint32_t used[4] = { 0 }; int kinds[4] = { 0 }; for (;; nth--) { int bt_ = -1, bi = 0, bj = 0; float bs = .05f;      /* which sort (where, serving, which shot, timing), when, what */
        for (int i = 0; i < W_AFTER; i++) for (int t = 0; t < 4; t++) { const int sv = i >= W_SERVER; if ((t == 1) != sv && t < 2) continue; if (sv && t == 3) continue; if (used[t] >> i & 1) continue; const uint8_t *c = t < 2 ? m->went[i] : t == 2 ? m->shot[i] : m->time[i]; const int nj = t == 2 ? 5 : 3; int n = 0; for (int j = 0; j < nj; j++) n += c[j]; if (n < 7) continue;
            for (int j = 0; j < nj; j++) { if (t == 3 && j == 1) continue; if (t == 2 && sv) continue; const float s = (c[j] - .5f) / n - (t == 2 ? .62f : t == 3 ? .30f : .50f) - kinds[t] * .2f; if (s > bs) { bs = s; bt_ = t; bi = i; bj = j; } } }
        if (bt_ < 0) return 0; used[bt_] |= 1u << bi; kinds[bt_]++; if (nth <= 0) { *a = bt_ < 2 ? D[bt_][bj] : bt_ == 2 ? S_[bj] : T[bj]; *z = W[bi]; return 1; } } }
