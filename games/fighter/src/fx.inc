/* Light, fire, bolts, dust: everything that flies about. Moved once a step, laid out once a frame, painted strip by strip on both cores.
 * Fire and lightning are not painted as coloured shapes. Tongues, ribbons and arcs add HEAT to a small field; a running noise eats at it, and a table makes
 * colours of what is left: white where it is hottest, the fighter's colour at the rim. So they melt into one body and are never the same twice.
 * Each fighter has his own field and table (slot 0 left, 1 right). Kinds of fighters: STYLE. */
enum { P_DROP, P_THIN, P_EMBER, P_DUST, P_GLOW, P_BOLT, P_FLAME, P_CHIP };
typedef struct { Vec3 p, v; float life, len, size; uint16_t col; uint8_t kind, seed, w; } Part;
typedef struct { int16_t x[3], y[3]; uint16_t z, col; uint8_t kind, k[3]; } Prim;      /* kinds: 0 line, 1 round light, 2 three corners, 3 smoke, 4 dark line, 5 solid three corners; + HEAT: adds heat to the field col */
#define HEAT 8
#define PARTS 210
#define PRIMS 900
#define TRAIL 9
typedef struct { Vec3 a[TRAIL], b[TRAIL]; uint8_t n, on, was, hot; float k; } Trail;      /* what a fist or foot leaves behind it */
static Part *g_part; static Prim *g_prim; static int g_nprim; static Trail g_trail[2][2]; static uint8_t g_pat; static uint32_t g_tick;
static float s_shake, s_push, s_lightk[2], s_dim = 32; static uint16_t *s_rowmask, *s_class; static int s_nclass[3]; static int s_still, s_stillw, s_night_;      /* s_night_: steps for which a super's night outlasts it */ static uint8_t (*g_noise)[64];
enum { FAM_FIRE, FAM_ARC };
static const struct { uint8_t fam, eat, run; float stop[6][5]; } STYLE[16] = {      /* family; how deep the noise eats; how fast it runs; heat, red, green, blue, how much it covers */
    { FAM_FIRE, 138, 5, { { 0, 0, 0, 0, 0 }, { .10f, .20f, .02f, .01f, .20f }, { .30f, .80f, .15f, .02f, .55f }, { .55f, 1, .48f, .06f, .80f }, { .80f, 1, .86f, .34f, .92f }, { 1, 1, 1, .86f, 1 } } },
    { FAM_ARC, 70, 7, { { 0, 0, 0, 0, 0 }, { .10f, .05f, .05f, .30f, .10f }, { .30f, .10f, .26f, .90f, .35f }, { .55f, .28f, .74f, 1, .65f }, { .80f, .74f, .96f, 1, .88f }, { 1, 1, 1, 1, 1 } } },
    { FAM_FIRE, 120, 1, { { 0, 0, 0, 0, 0 }, { .12f, .10f, .20f, .26f, .16f }, { .35f, .30f, .52f, .62f, .40f }, { .60f, .55f, .80f, .88f, .62f }, { .85f, .84f, .97f, 1, .85f }, { 1, 1, 1, 1, 1 } } },      /* ice: slow cold mist, and solid crystals */
    { FAM_FIRE, 60, 3, { { 0, 0, 0, 0, 0 }, { .10f, 0, .10f, .18f, .20f }, { .26f, .0f, .30f, .46f, .55f }, { .46f, .04f, .52f, .66f, .78f }, { .70f, .42f, .84f, .90f, .92f }, { 1, .94f, 1, 1, 1 } } },      /* water: thick, covers what lies behind, white where it breaks */
    { FAM_ARC, 40, 2, { { 0, 0, 0, 0, 0 }, { .12f, .22f, .16f, .05f, .12f }, { .34f, .62f, .46f, .16f, .30f }, { .60f, .95f, .78f, .36f, .55f }, { .82f, 1, .95f, .70f, .85f }, { 1, 1, 1, .95f, 1 } } },      /* shock: clear rings that push the air */
    { FAM_ARC, 60, 5, { { 0, 0, 0, 0, 0 }, { .10f, .30f, .0f, .05f, .20f }, { .32f, .86f, .06f, .12f, .55f }, { .58f, 1, .24f, .22f, .75f }, { .82f, 1, .66f, .56f, .90f }, { 1, 1, .95f, .92f, 1 } } },
    { FAM_FIRE, 70, 6, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.25f, 0.04f, 0.29f, 0.17f }, { 0.32f, 0.35f, 0.06f, 0.41f, 0.40f }, { 0.58f, 1.00f, 0.30f, 0.66f, 0.50f }, { 0.82f, 1.00f, 0.75f, 0.66f, 0.53f }, { 1.00f, 1.00f, 0.95f, 0.66f, 1.00f } } },
    { FAM_FIRE, 90, 1, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.16f, 0.10f, 0.05f, 0.33f }, { 0.32f, 0.23f, 0.14f, 0.07f, 0.76f }, { 0.58f, 0.60f, 0.42f, 0.22f, 0.95f }, { 0.82f, 0.82f, 0.67f, 0.46f, 1.00f }, { 1.00f, 0.91f, 0.78f, 0.56f, 1.00f } } },
    { FAM_FIRE, 120, 2, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.05f, 0.04f, 0.08f, 0.32f }, { 0.32f, 0.08f, 0.06f, 0.11f, 0.72f }, { 0.58f, 0.29f, 0.27f, 0.35f, 0.90f }, { 0.82f, 0.61f, 0.59f, 0.67f, 0.95f }, { 1.00f, 0.75f, 0.72f, 0.82f, 1.00f } } },
    { FAM_FIRE, 80, 2, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.05f, 0.13f, 0.03f, 0.28f }, { 0.32f, 0.08f, 0.19f, 0.05f, 0.64f }, { 0.58f, 0.30f, 0.55f, 0.16f, 0.80f }, { 0.82f, 0.68f, 0.80f, 0.43f, 0.84f }, { 1.00f, 0.85f, 0.91f, 0.55f, 1.00f } } }, { FAM_FIRE, 90, 5, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.25f, 0.16f, 0.13f, 0.24f }, { 0.32f, 0.36f, 0.23f, 0.19f, 0.56f }, { 0.58f, 0.85f, 0.56f, 0.44f, 0.70f }, { 0.82f, 0.95f, 0.84f, 0.76f, 0.73f }, { 1.00f, 1.00f, 0.96f, 0.89f, 1.00f } } }, { FAM_FIRE, 60, 4, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.25f, 0.16f, 0.05f, 0.30f }, { 0.32f, 0.35f, 0.23f, 0.07f, 0.68f }, { 0.58f, 0.82f, 0.60f, 0.24f, 0.85f }, { 0.82f, 0.94f, 0.82f, 0.53f, 0.89f }, { 1.00f, 1.00f, 0.92f, 0.66f, 1.00f } } }, { FAM_FIRE, 80, 3, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.34f, 0.04f, 0.15f, 0.28f }, { 0.32f, 0.49f, 0.06f, 0.22f, 0.64f }, { 0.58f, 0.94f, 0.35f, 0.56f, 0.80f }, { 0.82f, 0.98f, 0.72f, 0.82f, 0.84f }, { 1.00f, 1.00f, 0.88f, 0.93f, 1.00f } } }, { FAM_FIRE, 150, 3, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.12f, 0.01f, 0.04f, 0.33f }, { 0.32f, 0.16f, 0.01f, 0.06f, 0.76f }, { 0.58f, 0.55f, 0.05f, 0.17f, 0.95f }, { 0.82f, 0.82f, 0.22f, 0.25f, 1.00f }, { 1.00f, 0.94f, 0.29f, 0.28f, 1.00f } } }, { FAM_FIRE, 130, 6, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.08f, 0.25f, 0.24f, 0.17f }, { 0.32f, 0.11f, 0.35f, 0.35f, 0.40f }, { 0.58f, 0.47f, 0.85f, 0.78f, 0.50f }, { 0.82f, 0.80f, 0.95f, 0.91f, 0.53f }, { 1.00f, 0.94f, 1.00f, 0.96f, 1.00f } } }, { FAM_FIRE, 150, 2, { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.05f, 0.01f, 0.12f, 0.32f }, { 0.32f, 0.07f, 0.02f, 0.17f, 0.72f }, { 0.58f, 0.39f, 0.16f, 0.75f, 0.90f }, { 0.82f, 0.73f, 0.53f, 0.93f, 0.95f }, { 1.00f, 0.88f, 0.69f, 1.00f, 1.00f } } } };      /* magnetism: red lines of force, black filings on them */
static uint32_t g_hot[2][64]; static uint8_t g_keep[2][64];
static const uint16_t COL[16][4] = { { 0xFFF4, 0xFD04, 0xF9C0, 0x9880 }, { 0xFFFF, 0x9FFF, 0x2D9F, 0x197A }, { 0xFFFF, 0xCFFF, 0x7DFC, 0x3B32 }, { 0xEFFF, 0x7F7E, 0x1D58, 0x0AEF }, { 0xFFFB, 0xFF12, 0xDD08, 0x8300 }, { 0xFF7B, 0xFACA, 0xD0E4, 0x4841 }, { 0xFF74, 0xFCF4, 0xFA54, 0x506C }, { 0xE631, 0xBCAC, 0x9346, 0x3902 }, { 0xBDB9, 0x83F1, 0x420A, 0x1063 }, { 0xD731, 0x8DAA, 0x4C44, 0x1161 }, { 0xFF9B, 0xE5F4, 0xD46D, 0x59C5 }, { 0xFF34, 0xE5ED, 0xCCC7, 0x51C2 }, { 0xFEFC, 0xF4D7, 0xEAB1, 0x7866 }, { 0xEA48, 0xB947, 0x8845, 0x2801 }, { 0xEFFD, 0xAF5A, 0x76B8, 0x1ACA }, { 0xDD7F, 0x9B5B, 0x6137, 0x1005 } };
#define KIND(w) act[w].who      /* which element */      /* hot to cool, for each style */
#define WHITE 0xFFFF
#define SMOKE 0x39C8
#define STEAM 0xAD96
#define DUST 0x8C2F
static void hot_make(void) {      /* the two colour tables; and once the noise, which joins on to itself on all sides */
    for (int w = 0; w < 2; w++) for (int i = 0; i < 64; i++) { const float h = i / 63.0f; const float (*q)[5] = STYLE[act[w].who].stop; int j = 0; while (j < 4 && h > q[j + 1][0]) j++; const float t = (h - q[j][0]) / (q[j + 1][0] - q[j][0]); float v[4]; for (int c = 0; c < 4; c++) v[c] = mixf(q[j][c + 1], q[j + 1][c + 1], t); g_hot[w][i] = SPREAD(rgbf(v[0], v[1], v[2])); g_keep[w][i] = (uint8_t)(32 - v[3] * 32); }
    if (g_noise[1][1] | g_noise[9][5]) return;
    for (int o = 0; o < 3; o++) { const int n = 8 << o; uint32_t r = 77 + o; uint8_t g[32][32]; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; g[y][x] = (uint8_t)(r >> 9); }
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { const float fx = x * n / 64.0f, fy = y * n / 64.0f; const int X = (int)fx, Y = (int)fy; float a = fx - X, b = fy - Y; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); const float v = mixf(mixf(g[Y][X], g[Y][(X + 1) % n], a), mixf(g[(Y + 1) % n][X], g[(Y + 1) % n][(X + 1) % n], a), b); const int s = g_noise[y][x] + (int)(v * (o == 0 ? .55f : o == 1 ? .30f : .15f)); g_noise[y][x] = (uint8_t)(s > 255 ? 255 : s); } }
    for (int i = 0; i < 4096; i++) g_noise[i >> 6][i & 63] = (uint8_t)clampi((g_noise[i >> 6][i & 63] - 118) * 9 / 5 + 128, 0, 255);
}
static Part *part(int kind, Vec3 p, Vec3 v, float life, float size, uint16_t col) { Part *q = 0; for (int i = 0; i < PARTS; i++) { Part *c = &g_part[(g_pat + i) % PARTS]; if (c->life <= 0) { q = c; g_pat = (g_pat + i + 1) % PARTS; break; } } if (!q) return 0; q->p = p; q->v = v; q->life = q->len = life; q->size = size; q->col = col; q->kind = kind; q->seed = rnd(); q->w = 0; return q; }
static Vec3 ball(float r) { return v3(rns() * r, rns() * r, rns() * r); }
static void drops(Vec3 p, Vec3 dir, int n, float sp) { for (int i = 0; i < n; i++) { Vec3 v = v3_add(v3_scale(dir, sp * (.3f + rnf())), ball(sp * .75f)); v.y += sp * .45f; part(P_DROP, p, v, 16 + rnf() * 22, .02f + rnf() * .02f, COL[0][i % 3]); } }
static void thins(Vec3 p, Vec3 dir, int n, float sp, uint16_t c0, uint16_t c1) { for (int i = 0; i < n; i++) part(P_THIN, p, v3_add(v3_scale(dir, sp * (.2f + rnf())), ball(sp)), 6 + rnf() * 9, .02f, i & 1 ? c0 : c1); }
static void embers(Vec3 p, float r, int n) { for (int i = 0; i < n; i++) part(P_EMBER, v3_add(p, v3(rns() * r, rnf() * .2f, rns() * r)), v3(rns() * .008f, .012f + rnf() * .022f, rns() * .008f), 40 + rnf() * 60, .012f, COL[0][1 + (i & 1)]); }
static void puff(Vec3 p, Vec3 v, float life, float size, uint16_t col) { part(P_DUST, p, v, life, size, col); }
static void dust(Vec3 p, int n, float r) { for (int i = 0; i < n; i++) { const float a = rnf() * 2 * PI; puff(v3(p.x + sinf(a) * r * .4f, .05f + rnf() * .08f, p.z + cosf(a) * r * .4f), v3(sinf(a) * r * .035f, .004f + rnf() * .008f, cosf(a) * r * .035f), 18 + rnf() * 16, .12f + rnf() * .16f, DUST); } }
static void steam(Vec3 p, int n, float r) { for (int i = 0; i < n; i++) puff(v3(p.x + rns() * r, .05f, p.z + rns() * r), v3(rns() * .003f, .008f + rnf() * .010f, rns() * .003f), 40 + rnf() * 40, .10f + rnf() * .12f, STEAM); }
static void glow(int w, Vec3 p, float life, float size) { Part *q = part(P_GLOW, p, v3(0, 0, 0), life, size, 0); if (q) q->w = (uint8_t)(w + 1); }      /* a round of heat */
static void flame(int w, Vec3 p, Vec3 v, float life, float size) {
    if (act[w].who == 3) { if (rnd() & 1) { v.y = v.y * .8f + .02f; part(P_DROP, p, v3_scale(v, 1.2f), life * 1.5f, .02f, COL[3][rnd() & 1]); } size *= .55f; life *= .5f; } else if (act[w].who == 2) { size *= .8f; v.y *= .4f; }      /* water falls; cold mist hardly rises */ Part *q = part(P_FLAME, p, v, life, size, 0); if (q) q->w = (uint8_t)w; }
static void bolt(int w, Vec3 a, Vec3 b, float life, float jag) { Part *q = part(P_BOLT, a, v3_sub(b, a), life, jag, 0); if (q) q->w = (uint8_t)w; }
static void chips(Vec3 p, int n, float sp) { static const uint16_t C[3] = { 0x5AAC, 0x7B8E, 0x3988 }; for (int i = 0; i < n; i++) { const float a = rnf() * 2 * PI, s = sp * (.3f + rnf() * .7f); part(P_CHIP, v3(p.x + sinf(a) * .15f, .04f, p.z + cosf(a) * .15f), v3(sinf(a) * s * .55f, s * (.8f + rnf() * .6f), cosf(a) * s * .55f), 50 + rnf() * 40, .03f + rnf() * .055f, C[i % 3]); } }
static struct { float r, grow, k; Vec3 p; float w; uint16_t c; } s_ring[3]; static struct { Vec3 p; float r, k, seed, heat; uint8_t who; } s_crack[3];
static void ring(Vec3 p, float w, uint16_t c, float k, float grow) { int b = 0; for (int i = 0; i < 3; i++) if (s_ring[i].k < s_ring[b].k) b = i; s_ring[b].p = v3(p.x, 0, p.z); s_ring[b].r = .15f; s_ring[b].w = w; s_ring[b].c = c; s_ring[b].k = k; s_ring[b].grow = grow; }
static void crack(Vec3 p, float r, int who) { int b = 0; for (int i = 0; i < 3; i++) if (s_crack[i].k < s_crack[b].k) b = i; s_crack[b].p = v3(p.x, 0, p.z); s_crack[b].r = r; s_crack[b].k = 1; s_crack[b].heat = 1; s_crack[b].seed = rnf() * 6; s_crack[b].who = who; }
/* a wave in the air that bends the picture behind it */
static struct { Vec3 p; float r, grow, k; } s_wave[3];
static void wave(Vec3 p, float grow, float k) { int b = 0; for (int i = 0; i < 3; i++) if (s_wave[i].k < s_wave[b].k) b = i; s_wave[b].p = p; s_wave[b].r = .10f; s_wave[b].grow = grow; s_wave[b].k = k; }
/* what a blow leaves on the one it hit: he burns, or arcs crawl over him */
static struct { int16_t n; uint8_t w; } s_after[2];
/* the great shapes of the heavy blows */
enum { SH_BURST, SH_PILLAR, SH_FLOOR, SH_JET, SH_WHEEL, SH_STORM };
static struct { Vec3 p, d; float t, len, size; uint8_t kind, w, seed; } s_shape[4];
static void shape(int w, int kind, Vec3 p, Vec3 d, float len, float size) { int b = 0; for (int i = 0; i < 4; i++) if (s_shape[i].len - s_shape[i].t < s_shape[b].len - s_shape[b].t) b = i; s_shape[b].p = p; s_shape[b].d = d; s_shape[b].t = 0; s_shape[b].len = len; s_shape[b].size = size; s_shape[b].kind = kind; s_shape[b].w = w; s_shape[b].seed = rnd(); }
/* strength is gathered: ribbons run in from all round, on a winding way, into the fist or foot */
static struct { Vec3 to; float t, k, r; bool on; } s_gather[2];
static void gather(int w, Vec3 to, float r) { s_gather[w].to = to; s_gather[w].r = r; s_gather[w].on = true; }
static void fx_clear(void) { memset(g_ghost, 0, GHOSTS * sizeof(Ghost)); g_cap = -1; memset(g_part, 0, PARTS * sizeof(Part)); memset(g_trail, 0, sizeof g_trail); memset(s_ring, 0, sizeof s_ring); memset(s_crack, 0, sizeof s_crack); memset(s_wave, 0, sizeof s_wave); memset(s_after, 0, sizeof s_after); memset(s_shape, 0, sizeof s_shape); memset(s_gather, 0, sizeof s_gather); s_shake = s_push = 0; s_lightk[0] = s_lightk[1] = 0; g_nprim = 0; s_still = 0; s_night_ = 0; s_dim = 32; act[0].b.wind = act[1].b.wind = v3(0, 0, 0); hot_make(); }
static void fx_step(void) {
    for (Part *q = g_part; q < g_part + PARTS; q++) {
        if (q->life <= 0) continue; q->life -= 1; if (q->kind != P_BOLT) q->p = v3_add(q->p, q->v);
        if (q->kind == P_DROP || q->kind == P_CHIP) { q->v.y -= .0045f; q->v = v3_scale(q->v, q->kind == P_DROP ? .975f : .99f); if (q->p.y < .01f && q->v.y < 0) { q->p.y = .01f; q->v.y *= -.38f; q->v.x *= .6f; q->v.z *= .6f; } } else if (q->kind == P_THIN) q->v = v3_scale(q->v, .86f); else if (q->kind == P_EMBER) { q->v.x += rns() * .0012f; q->v.z += rns() * .0012f; } else if (q->kind == P_DUST) { q->v = v3_scale(q->v, .95f); q->size += .005f; }
        else if (q->kind == P_FLAME) { q->v = v3_scale(q->v, .90f); q->v.y += .0028f; if (q->life <= 0 && (q->seed & 3) == 0) { q->kind = P_DUST; q->col = SMOKE; q->life = q->len = 26; q->size *= .9f; q->v = v3_scale(q->v, .6f); } }
    }
    for (int i = 0; i < 3; i++) { if (s_ring[i].k > 0) { s_ring[i].r += s_ring[i].grow; s_ring[i].grow *= .93f; s_ring[i].k -= .045f; } if (s_crack[i].k > 0) { s_crack[i].k -= .0030f; s_crack[i].heat *= .985f; } if (s_wave[i].k > 0) { s_wave[i].r += s_wave[i].grow; s_wave[i].grow *= .95f; s_wave[i].k -= .055f; } }
    for (int i = 0; i < 4; i++) if (s_shape[i].t < s_shape[i].len && KIND(s_shape[i].w) == 2 && (int)s_shape[i].t == (int)(s_shape[i].len * .72f)) { const Vec3 p = s_shape[i].p; for (int j = 0; j < 14; j++) { const float a = rnf() * 2 * PI; part(P_CHIP, v3(p.x + sinf(a) * .5f, .1f + rnf() * .6f, p.z + cosf(a) * .5f), v3(sinf(a) * .03f, .03f + rnf() * .04f, cosf(a) * .03f), 40, .03f + rnf() * .04f, COL[2][1 + j % 2]); } }
    for (int i = 0; i < 4; i++) if (s_shape[i].t < s_shape[i].len) {
        s_shape[i].t++; const Vec3 p = s_shape[i].p, d = s_shape[i].d; const int w = s_shape[i].w, k = s_shape[i].kind; const float t = s_shape[i].t / s_shape[i].len, z = s_shape[i].size; if (STYLE[act[w].who].fam != FAM_FIRE || t > .7f || KIND(w) == 3 || KIND(w) > 5) continue;      /* fire also throws loose tongues */
        if (k == SH_PILLAR) for (int j = 0; j < 3; j++) flame(w, v3(p.x + rns() * .20f * z, rnf() * 1.1f * z, p.z + rns() * .20f * z), v3(rns() * .008f, .09f + rnf() * .07f * z, rns() * .008f), 16 + rnf() * 12, .23f * z);
        if (k == SH_JET) flame(w, v3_mad(p, d, rnf() * .5f), v3_add(v3_scale(d, .09f + rnf() * .05f), ball(.012f)), 12 + rnf() * 8, .16f * z);
        if (k == SH_FLOOR) { const float a = rnf() * 2 * PI, r = (.2f + t * 1.4f) * z; flame(w, v3(p.x + sinf(a) * r, .06f, p.z + cosf(a) * r), v3(sinf(a) * .02f, .02f + rnf() * .02f, cosf(a) * .02f), 16 + rnf() * 8, .14f * z); }
        if (k == SH_STORM) { const float a = rnf() * 2 * PI; flame(w, v3(p.x + sinf(a) * .7f, rnf() * 1.2f, p.z + cosf(a) * .7f), v3(cosf(a) * .05f, .035f, -sinf(a) * .05f), 14, .13f); }
    }
    static const uint8_t ON[8] = { B_CHEST, B_PELVIS, B_ARML, B_ARMR, B_SHINL, B_SHINR, B_SPINE, B_CLAVL };
    for (int w = 0; w < 2; w++) {
        if (s_after[w].n > 0) { s_after[w].n--; const Vec3 p = v3_add(act[w].b.at[ON[rnd() & 7]], ball(.09f)); if (STYLE[act[s_after[w].w].who].fam == FAM_FIRE) { if ((g_tick & 1) || s_after[w].n > 60) flame(s_after[w].w, p, v3(rns() * .004f, .010f, rns() * .004f), 12 + rnf() * 8, .10f + rnf() * .06f); if (g_tick % 9 == 0) puff(v3(p.x, p.y + .15f, p.z), v3(0, .014f, 0), 34, .10f, SMOKE); } else if (g_tick % 7 == 0) thins(p, v3(0, .5f, 0), 2, .05f, COL[act[s_after[w].w].who][0], COL[act[s_after[w].w].who][1]); }
        s_gather[w].k += ((s_gather[w].on ? 1 : 0) - s_gather[w].k) * (s_gather[w].on ? .14f : .34f); s_gather[w].t += 1; s_gather[w].on = false; if (s_gather[w].k < .03f) s_gather[w].k = 0;
        act[w].b.wind = v3_scale(act[w].b.wind, .93f); s_lightk[w] *= .90f; if (s_lightk[w] < .02f) s_lightk[w] = 0;
        for (int i = 0; i < 2; i++) { Trail *t = &g_trail[w][i]; if (!t->on) t->k *= .78f; if (t->k < .05f) t->n = 0; }
    }
    for (int i = 0; i < GHOSTS; i++) if (g_ghost[i].life) g_ghost[i].life--;
    s_shake *= .86f; s_push *= .90f; if (s_still > 0) s_still--; if (s_night_ > 0) s_night_--;
}
static void trail_add(int w, int i, Vec3 a, Vec3 b) { Trail *t = &g_trail[w][i]; if (!t->was) t->n = t->hot = 0; t->on = 1; t->k = 1; for (int j = TRAIL - 1; j > 0; j--) { t->a[j] = t->a[j - 1]; t->b[j] = t->b[j - 1]; } t->a[0] = a; t->b[0] = b; if (t->n < TRAIL) t->n++; }
/* ---- once a frame: everything becomes lines, rounds and corners on the screen ---- */
static Prim *prim(int kind, uint16_t col) { if (g_nprim >= PRIMS) return 0; Prim *p = &g_prim[g_nprim++]; p->kind = kind; p->col = col; p->z = 65535; return p; }
static inline int16_t s16(float v) { return (int16_t)clampf(v, -900, 1100); }
static void put_line(int kind, Vec3 a, Vec3 b, uint16_t c, float k0, float k1) { float x0, y0, z0, x1, y1, z1; if (!project(a, &x0, &y0, &z0) || !project(b, &x1, &y1, &z1)) return; Prim *p = prim(kind, c); if (!p) return; p->x[0] = s16(x0); p->y[0] = s16(y0); p->x[1] = s16(x1); p->y[1] = s16(y1); p->k[0] = (uint8_t)(clampf(k0, 0, 1) * 32); p->k[1] = (uint8_t)(clampf(k1, 0, 1) * 32); p->z = (uint16_t)clampf(ZK / (z0 - .12f), 0, 65535); }
static void put_round(int kind, Vec3 a, float r, uint16_t c, float k) { float x, y, z; if (!project(a, &x, &y, &z)) return; Prim *p = prim(kind, c); if (!p) return; p->x[0] = s16(x); p->y[0] = s16(y); p->x[1] = (int16_t)clampf(r * cam.f / z + .5f, 1, 90); p->k[0] = (uint8_t)(clampf(k, 0, 1) * 32); if (kind & HEAT) p->z = (uint16_t)clampf(ZK / (z - r * .6f), 0, 65535); }
static void put_heat(int w, Vec3 a, float r, float k) {      /* and what the wet floor shows of it */
    put_round(1 | HEAT, a, r, (uint16_t)w, k); if (r > .09f && a.y < 1.6f && g_nprim < PRIMS - 200) put_round(1 | HEAT, v3(a.x, -a.y * .8f, a.z), r, (uint16_t)w, k * .30f * (1 - a.y * .45f)); }
static void put_tri(int kind, const float *a, const float *b, const float *c, float ka, float kb, float kc, uint16_t col) { Prim *p = prim(kind, col); if (!p) return; const float *q[3] = { a, b, c }; const float k[3] = { ka, kb, kc }; for (int i = 0; i < 3; i++) { p->x[i] = s16(q[i][0]); p->y[i] = s16(q[i][1]); p->k[i] = (uint8_t)(clampf(k[i], 0, 1) * 31); } p->z = (uint16_t)clampf(ZK / (q[0][2] - .22f), 0, 65535); }
/* a ribbon on any way through space, always turned to the eye: hot along the middle, cool at both edges. Width in metres and heat run from the first to the last point */
#define RIB 14
static void rib(int w, const Vec3 *p, int n, float w0, float w1, float k0, float k1) {
    float q[RIB][3], L[3], R[3], l[3], r[3]; bool was = false; if (n > RIB) n = RIB; for (int i = 0; i < n; i++) if (!project(p[i], &q[i][0], &q[i][1], &q[i][2])) return;
    for (int i = 0; i < n; i++) {
        const float *a = q[i ? i - 1 : 0], *b = q[i < n - 1 ? i + 1 : i]; float dx = b[0] - a[0], dy = b[1] - a[1]; const float m = sqrtf(dx * dx + dy * dy) + .001f, t = (float)i / (n - 1), wd = fmaxf(.8f, mixf(w0, w1, t) * cam.f / q[i][2]); dx *= wd / m; dy *= wd / m;
        l[0] = q[i][0] + dy; l[1] = q[i][1] - dx; r[0] = q[i][0] - dy; r[1] = q[i][1] + dx; l[2] = r[2] = q[i][2];
        if (was) { const float t0 = (float)(i - 1) / (n - 1), ka = mixf(k0, k1, t0), kb = mixf(k0, k1, t); const float *c = q[i - 1], *d = q[i]; put_tri(2 | HEAT, c, d, L, ka, kb, 0, (uint16_t)w); put_tri(2 | HEAT, d, l, L, kb, 0, 0, (uint16_t)w); put_tri(2 | HEAT, c, d, R, ka, kb, 0, (uint16_t)w); put_tri(2 | HEAT, d, r, R, kb, 0, 0, (uint16_t)w); }
        memcpy(L, l, sizeof L); memcpy(R, r, sizeof R); was = true;
    }
}
/* a crooked arc that takes a new shape every other step: a broad cool ribbon round a thin white one */
static void arc(int w, Vec3 a, Vec3 b, float jag, float wide, float k, uint32_t seed, bool fork) {
    Vec3 p[9]; const Vec3 d = v3_sub(b, a); const int n = v3_len2(d) > .5f ? 8 : 5; uint32_t r = seed * 2654435761u + 77; p[0] = a;
    for (int i = 1; i <= n; i++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; const float t = (float)i / n, q = i < n ? jag : 0; p[i] = v3(a.x + d.x * t + ((r & 255) / 127.5f - 1) * q, a.y + d.y * t + ((r >> 8 & 255) / 127.5f - 1) * q, a.z + d.z * t + ((r >> 16 & 255) / 127.5f - 1) * q); if (fork && (r >> 24 & 3) == 1) { const Vec3 e = v3(p[i].x + ((r >> 3 & 255) / 127.5f - 1) * jag * 3, p[i].y + ((r >> 11 & 255) / 127.5f - 1) * jag * 3, p[i].z + ((r >> 19 & 255) / 127.5f - 1) * jag * 3); put_line(HEAT, p[i], e, (uint16_t)w, k * .9f, .1f); } }
    if (wide * cam.f > 1.7f * v3_len(v3_sub(a, cam.pos))) rib(w, p, n + 1, wide, wide * .7f, k * .55f, k * .45f);      /* a thinner one would not be seen */ for (int i = 0; i < n; i++) put_line(HEAT, p[i], p[i + 1], (uint16_t)w, k, k);
}
static void put_line2(int kind, Vec3 a, Vec3 b, uint16_t c, float k0, float k1) { const int n = g_nprim; put_line(kind, a, b, c, k0, k1); if (g_nprim > n) { float x, y, z; project(v3_lerp(a, b, .5f), &x, &y, &z); g_prim[n].z = (uint16_t)clampf(ZK / (z - .05f), 0, 65535); } }
/* broken plates: crooked arms that run out from the middle, dark, with the fighter's own light in them while it is hot */
static void crack_lay(int i) {
    const float R = s_crack[i].r * clampf((1 - s_crack[i].k) * 60 + .25f, 0, 1), k = clampf(s_crack[i].k * 4, 0, 1) * (1 - .8f * g_flood), heat = clampf(s_crack[i].heat * 1.3f - .1f, 0, 1); uint32_t r = (uint32_t)(s_crack[i].seed * 99991) * 2654435761u + 5; const int arms = R > 1.5f ? 9 : 6; const uint16_t hot = s_crack[i].who;
    for (int a = 0; a < arms; a++) { float an = (a + s_crack[i].seed) * 2 * PI / arms; Vec3 p = s_crack[i].p; p.y = .008f; const int n = 4; for (int j = 0; j < n; j++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; an += ((r & 255) / 127.5f - 1) * .55f; const float l = R / n * (.7f + (r >> 8 & 255) / 420.0f); const Vec3 q = v3(p.x + sinf(an) * l, p.y, p.z + cosf(an) * l); const float t0 = 1 - (float)j / n, t1 = 1 - (float)(j + 1) / n;
        put_line2(4, p, q, 0, k * (.4f + .5f * t0), k * (.3f + .5f * t1)); if (heat > .05f) put_line2(HEAT, p, q, hot, heat * (.35f + .65f * t0), heat * (.2f + .6f * t1)); if (j == 1 && (r >> 16 & 1)) { const float b = an + ((r >> 17 & 1) ? .9f : -.9f); const Vec3 e = v3(q.x + sinf(b) * l * .9f, p.y, q.z + cosf(b) * l * .9f); put_line2(4, q, e, 0, k * .6f, k * .3f); if (heat > .05f) put_line2(HEAT, q, e, hot, heat * .6f, heat * .15f); } p = q; } }
}

static Vec3 g_v_pos(int w) { const Vec3 p = act[w].b.at[B_PELVIS]; return v3(p.x, .1f, p.z); }
static Vec3 round_way(Vec3 c, float a, float r, float y) { return v3(c.x + sinf(a) * r, y, c.z + cosf(a) * r); }
/* a crystal: four flat sides that take the light differently, standing on p, k: how far it has grown */
static void crystal(Vec3 p, Vec3 u, float len, float wide, int seed) {
    const Vec3 s = v3_norm(v3_cross(u, fabsf(u.y) > .8f ? v3(1, 0, 0) : v3(0, 1, 0))), r = v3_cross(u, s); float q[6][3]; const float a = seed * 1.3f; const Vec3 m = v3_mad(p, u, len * .62f);
    for (int i = 0; i < 4; i++) { const float c = cosf(a + i * PI / 2) * wide, e = sinf(a + i * PI / 2) * wide; if (!project(v3_add(m, v3_add(v3_scale(s, c), v3_scale(r, e))), &q[i][0], &q[i][1], &q[i][2])) return; }
    if (!project(p, &q[4][0], &q[4][1], &q[4][2]) || !project(v3_mad(p, u, len), &q[5][0], &q[5][1], &q[5][2])) return;
    static const uint16_t C[4] = { 0xE7FF, 0x9EBE, 0x5CD8, 0x3B74 }; for (int f = 0; f < 4; f++) { const float *x = q[f], *y = q[(f + 1) & 3]; if ((x[0] - q[4][0]) * (y[1] - q[4][1]) - (x[1] - q[4][1]) * (y[0] - q[4][0]) > 0) continue; const int c = (f + seed) & 3; put_tri(5, q[4], x, y, .72f, .72f, .72f, C[c]); put_tri(5, q[5], y, x, 1, 1, 1, C[c]); }
}
static void needle(Vec3 a, Vec3 b, float wide) { float A[3], B[3], C[3]; const Vec3 m = v3_mad(v3_lerp(a, b, .4f), cam.R, wide); if (project(a, &A[0], &A[1], &A[2]) && project(b, &B[0], &B[1], &B[2]) && project(m, &C[0], &C[1], &C[2])) { put_tri(5, A, B, C, 1, 1, 1, 0x2104); } }
/* a line of force: from one pole in a wide bow to the other, iron filings along it */
static void force(int w, Vec3 p, Vec3 ax, Vec3 out, float r, float k, uint32_t seed) {
    Vec3 q[RIB]; for (int m = 0; m < 13; m++) { const float t = .10f + m * (PI - .20f) / 12, s = sinf(t), rr = r * s * s; q[m] = v3_add(p, v3_add(v3_scale(ax, rr * cosf(t) * 1.25f), v3_scale(out, rr * s))); if (q[m].y < .02f) q[m].y = .02f; }
    rib(w, q, 13, .034f, .034f, k, k); for (int m = 1; m < 12; m += 1) { const uint32_t h = (seed * 13 + m) * 2654435761u; if (h >> 30 == 0) continue; const Vec3 c = v3_lerp(q[m], q[m + 1], (h >> 20 & 15) / 15.0f), d = v3_scale(v3_norm(v3_sub(q[m + 1], q[m])), .05f + .05f * (h >> 24 & 7) / 7); needle(v3_sub(c, d), v3_add(c, d), .020f); }
}
static void hoop(int w, Vec3 c, Vec3 a, Vec3 b, float r, float wide, float k) { Vec3 q[RIB]; for (int m = 0; m < 14; m++) { const float t = m * 2 * PI / 13; q[m] = v3_add(c, v3_add(v3_scale(a, cosf(t) * r), v3_scale(b, sinf(t) * r))); } rib(w, q, 14, wide, wide, k, k); }
static bool shape_more(int i) {
    const int w = s_shape[i].w, el = KIND(w), kd = s_shape[i].kind; if (el < 2) return false; const float t = s_shape[i].t / s_shape[i].len, z = s_shape[i].size, T = s_shape[i].t, grow = 1 - powf(1 - clampf(t * 4.5f, 0, 1), 3), k = t < .1f ? .6f + t * 4 : clampf((1 - t) * 1.4f, 0, 1); const Vec3 p = s_shape[i].p, d = s_shape[i].d, up = v3(0, 1, 0), side = v3(d.z, 0, -d.x); const int sd = s_shape[i].seed; Vec3 q[RIB];
    #define H(n) (((uint32_t)(sd * 7 + (n)) * 2654435761u >> 22) / 1023.0f)
    if (el == 2) {
        const float melt = t > .72f ? (1 - t) / .28f : 1, g = grow * melt;
        if (kd == SH_FLOOR || kd == SH_PILLAR || kd == SH_STORM) { const int n = kd == SH_FLOOR ? 15 : 11; for (int j = 0; j < n; j++) { const float a = j * 2.4f + sd, r = kd == SH_FLOOR ? (.20f + 1.05f * sqrtf((j + .5f) / n)) * z : (.10f + .42f * sqrtf((j + .5f) / n)) * z, late = clampf(grow * 1.7f - r * .45f, 0, 1) * melt, l = (kd == SH_FLOOR ? .98f - .42f * r / z : 1.55f - 1.6f * r / z) * z * (.65f + .6f * H(j)); const Vec3 u = v3_norm(v3(sinf(a) * .75f * (r / z + .25f), 1, cosf(a) * .75f * (r / z + .25f))); if (late > .03f) crystal(v3(p.x + sinf(a) * r, 0, p.z + cosf(a) * r), u, l * late, kd == SH_FLOOR ? .115f * z * (.7f + .6f * H(j + 40)) : .12f * z * (.7f + .6f * H(j + 40)), j + sd); } }
        else for (int j = 0; j < 12; j++) { const float a = j * 2.4f, b = 1 - (j + .5f) / 6; Vec3 u = v3(sinf(a) * sqrtf(1 - b * b), b, cosf(a) * sqrtf(1 - b * b)); if (kd == SH_JET) u = v3_norm(v3_add(u, v3_scale(d, 1.4f))); crystal(v3_mad(p, u, .06f * z), u, (.40f + .45f * H(j)) * z * g, .055f * z, j + sd); }
        for (int j = 0; j < 5; j++) { const float a = j * 1.257f + sd, r = (.4f + 1.1f * grow) * z, y = kd == SH_FLOOR || kd == SH_PILLAR ? .10f : p.y; for (int m = 0; m < 8; m++) { const float s = m / 7.0f; q[m] = round_way(p, a + s * .9f, r * (.55f + .45f * s), y + s * .22f * (j & 1)); } rib(w, q, 8, .16f * z, .05f, k * .50f, k * .25f); }
        return true;
    }
    if (el == 3) {      /* water leaps up in jets that bend over and fall, round a turning column; or it is one great wave */
        const float out = 1 - (1 - t) * (1 - t);
        if (kd == SH_JET || kd == SH_WHEEL || kd == SH_BURST) for (int j = 0; j < 5; j++) { const float a0 = j * 1.257f + sd; for (int m = 0; m < 10; m++) { const float s = m / 9.0f, a = a0 + s * 2.2f + T * .10f, rr = (.10f + .85f * out * s) * z; q[m] = v3_add(v3_mad(p, d, kd == SH_JET ? s * 1.3f * z * out : 0), v3_add(v3_scale(cam.R, cosf(a) * rr), v3_scale(up, sinf(a) * rr - s * s * t * .7f))); if (q[m].y < .03f) q[m].y = .03f; } rib(w, q, 10, .15f * z * (1 - t * .5f), .03f, k, k * .7f); }
        else { const float hi = (kd == SH_FLOOR ? .8f : 2.0f) * z, wd = (kd == SH_FLOOR ? 1.25f : .80f) * z; for (int j = 0; j < 9; j++) { const float a = j * .698f + sd * .7f + T * .02f, h = hi * (.6f + .5f * H(j)), r = wd * (.7f + .5f * H(j + 9)); for (int m = 0; m < 10; m++) { const float s = m / 9.0f * clampf(t * 3, 0, 1), fall = clampf(t * 1.6f - .5f, 0, 1); q[m] = round_way(p, a + s * .5f, .10f * z + r * s * s, .03f + h * 3.2f * s * (1 - s * .93f) * (1 - fall * (1 - s)) * (1 - t * .35f)); } rib(w, q, 10, .13f * z * (1 - t * .5f), .035f, k * (1 - .3f * t), k * .8f); if ((s_shape[i].t < s_shape[i].len * .6f) && ((g_tick + j) & 7) == 0) part(P_DROP, q[8], v3(sinf(a) * .02f, .01f, cosf(a) * .02f), 26, .02f, COL[3][j & 1]); }
            if (kd == SH_PILLAR) for (int j = 0; j < 2; j++) { for (int m = 0; m < 12; m++) { const float s = m / 11.0f; q[m] = round_way(p, j * PI + s * 6 - T * .22f, (.16f + .14f * s) * z, .03f + s * hi * .85f * out); } rib(w, q, 12, .12f * z, .05f, k * .8f, k * .5f); } }
        return true;
    }
    if (el == 4) {
        const float out = 1 - (1 - t) * (1 - t);
        if (kd == SH_JET || kd == SH_WHEEL || kd == SH_BURST) { for (int j = 0; j < 4; j++) { const float u = clampf(out * 1.25f - j * .16f, 0, 1); if (u <= 0) continue; const Vec3 dd = kd == SH_BURST ? cam.F : d, s2 = kd == SH_BURST ? cam.R : side; const Vec3 c = v3_mad(p, dd, kd == SH_BURST ? 0 : u * 1.7f * z - .1f); hoop(w, c, s2, up, (.20f + .85f * u) * z, .10f * (1 - u * .5f), k * (1 - u * .55f)); } for (int j = 0; j < 9; j++) { const float a = j * .698f + sd; const Vec3 rd = v3_add(v3_scale(side, cosf(a)), v3_scale(up, sinf(a))); q[0] = v3_add(v3_mad(p, d, out * .9f * z), v3_scale(rd, (.10f + .35f * out) * z)); q[1] = v3_add(v3_mad(p, d, (out * 1.5f + .15f) * z), v3_scale(rd, (.14f + .62f * out) * z)); rib(w, q, 2, .018f, .004f, k * .8f, k * .3f); } }
        else for (int j = 0; j < 4; j++) { const float u = clampf(out * 1.3f - j * .17f, 0, 1); if (u <= 0) continue; const float r = kd == SH_FLOOR ? (.2f + 1.5f * u) * z : (.30f + .30f * u) * z; hoop(w, v3(p.x, kd == SH_FLOOR ? .05f + .10f * j : .05f + u * 2.1f * z, p.z), v3(1, 0, 0), v3(0, 0, 1), r, .07f, k * (1 - u * .5f)); }
        return true;
    }
    { const Vec3 ax = v3_norm(kd == SH_JET ? v3_add(d, v3_scale(up, .3f)) : v3_add(up, v3_scale(d, .35f))); const Vec3 a = v3_norm(v3_cross(ax, fabsf(ax.y) > .9f ? d : up)), b = v3_cross(ax, a); const float r = (.35f + .85f * grow) * z; const Vec3 c = kd == SH_FLOOR || kd == SH_PILLAR ? v3(p.x, .75f * z, p.z) : p;
      for (int j = 0; j < 7; j++) { const float an = j * .898f + T * .035f; force(w, c, ax, v3_add(v3_scale(a, cosf(an)), v3_scale(b, sinf(an))), r * (j & 1 ? 1 : .66f), k * .85f, j + sd); } }
    return true;
}
#include "elem2.inc"
static void shape_lay(int i) {
    if (s_shape[i].t < s_shape[i].len && s_shape[i].len && shape_two(i)) return;
    if (s_shape[i].t < s_shape[i].len && s_shape[i].len && shape_more(i)) return;
    const float t = s_shape[i].t / s_shape[i].len; if (t >= 1 || !s_shape[i].len) return; const Vec3 p = s_shape[i].p, d = s_shape[i].d; const float z = s_shape[i].size, out = 1 - (1 - t) * (1 - t) * (1 - t), k = t < .12f ? .5f + t * 4.2f : clampf((1 - t) * 1.35f, 0, 1); const int w = s_shape[i].w; const uint32_t sd = s_shape[i].seed + (g_tick >> 1) * 7; const bool fire = STYLE[act[w].who].fam == FAM_FIRE; Vec3 q[RIB]; const float T = s_shape[i].t;
    const Vec3 up = v3(0, 1, 0), side = v3(d.z, 0, -d.x);
    switch (s_shape[i].kind) {
    case SH_BURST: for (int j = 0; j < 7; j++) { const float a = j * .898f + s_shape[i].seed, b = ((j * 5) % 7) / 3.0f - 1; const Vec3 u = v3(sinf(a) * (1 - b * b * .6f), b, cosf(a) * (1 - b * b * .6f)); const float r0 = out * .55f * z * t * 1.4f, r1 = out * .75f * z + .08f; const Vec3 e = v3_mad(p, u, r1); if (fire) { for (int m = 0; m < 5; m++) { const float s = m / 4.0f; q[m] = v3_mad(p, u, mixf(r0, r1, s)); q[m].y += s * s * t * .30f; } rib(w, q, 5, .10f * z * (1 - t * .5f), .01f, k, k * .5f); } else arc(w, v3_mad(p, u, r0), e, .06f * z, .03f, k, sd + j * 31, true); } break;
    case SH_PILLAR:
        if (fire) for (int j = 0; j < 3; j++) { const float top = 2.3f * z * out; for (int m = 0; m < 12; m++) { const float s = m / 11.0f; q[m] = round_way(p, j * 2.09f + s * 5.2f + T * .30f, (.20f + .26f * s + .12f * t) * z, .03f + s * top); } rib(w, q, 12, .20f * z, .07f, k, k * .6f); }
        else { for (int j = 0; j < 2; j++) arc(w, v3(p.x, .02f, p.z), v3(p.x + (j - .5f) * .5f, 4.2f, p.z), .15f * z, .16f * z * (1 - t * .7f), k, sd + j * 17, true); for (int j = 0; j < 2; j++) { const float y = fmodf(t * 1.6f + j * .5f, 1); for (int m = 0; m < 13; m++) q[m] = round_way(p, m * PI / 6, (.30f + .55f * y) * z, .05f + y * 2.0f); rib(w, q, 13, .035f, .035f, k * (1 - y), k * (1 - y)); } } break;
    case SH_FLOOR: for (int j = 0; j < 9; j++) { const float a = j * .698f + s_shape[i].seed; const float r1 = (.25f + 1.45f * out) * z; if (fire) { for (int m = 0; m < 6; m++) { const float s = m / 5.0f; q[m] = round_way(p, a + s * .35f, r1 * (.25f + .75f * s), .04f + sinf(s * PI) * .42f * z * (1 - t)); } rib(w, q, 6, .13f * z, .03f, k * .9f, k * .5f); } else arc(w, v3(p.x, .05f, p.z), round_way(p, a, r1, .04f), .10f * z, .04f, k, sd + j * 13, j & 1); } break;
    case SH_JET:
        if (fire) for (int j = 0; j < 3; j++) { const float L = (.4f + 2.0f * out) * z, b0 = t > .4f ? (t - .4f) * .9f : 0; for (int m = 0; m < 10; m++) { const float s = mixf(b0, 1, m / 9.0f), r = (.04f + .26f * s) * z, a = j * 2.09f + s * 5 - T * .45f; q[m] = v3_add(v3_mad(p, d, s * L), v3_add(v3_scale(side, cosf(a) * r), v3_scale(up, sinf(a) * r + s * s * t * .25f))); } rib(w, q, 10, .10f * z, .20f * z, k, k * .35f); }
        else { const Vec3 e = v3_mad(p, d, 3.0f * z * fminf(1, t * 7)); q[0] = v3_mad(p, d, t * 1.2f); q[1] = v3_lerp(q[0], e, .5f); q[2] = e; rib(w, q, 3, .15f * z * (1 - t), .05f, k, k * .7f); arc(w, q[0], e, .10f, .02f, k, sd, true); for (int j = 0; j < 3; j++) { const Vec3 c = v3_mad(p, d, (.4f + j * .75f) * z); const float r = (.08f + (.5f - j * .10f) * out) * z, kk = clampf(k * 1.2f - j * .15f, 0, 1); for (int m = 0; m < 13; m++) { const float a = m * PI / 6; q[m] = v3_add(c, v3_add(v3_scale(side, cosf(a) * r), v3_scale(up, sinf(a) * r))); } rib(w, q, 13, .03f, .03f, kk * .7f, kk * .7f); } } break;
    case SH_WHEEL: for (int j = 0; j < (fire ? 2 : 4); j++) { const float r = (.28f + .72f * out) * z; for (int m = 0; m < 12; m++) { const float s = m / 11.0f; if (fire) { const float a = j * PI + T * .34f - s * 3.4f; q[m] = round_way(p, a, r * (1 - s * .25f), p.y + sinf(a + 1) * .30f * z); } else { const float a = s * PI, b = j * PI / 4 + T * .10f; uint32_t h = (sd + j * 40 + m) * 2654435761u; const float rr = r * (1 + ((h >> 24) / 255.0f - .5f) * .16f); q[m] = v3(p.x + sinf(a) * sinf(b) * rr, p.y + cosf(a) * rr, p.z + sinf(a) * cosf(b) * rr); } } rib(w, q, 12, fire ? .15f * z : .045f, fire ? .02f : .045f, k, fire ? k * .2f : k); } break;
    case SH_STORM: for (int j = 0; j < 4; j++) { const float g = clampf(t * 5, 0, 1) * clampf((1 - t) * 8, 0, 1), rr = (1.15f - .75f * t) * z; if (fire) { for (int m = 0; m < 12; m++) { const float s = m / 11.0f; q[m] = round_way(p, j * 1.571f + s * 3.6f - T * (.12f + .14f * t), rr * (.75f + s * .5f), .03f + s * (1.0f + 1.5f * t)); } rib(w, q, 12, .13f, .06f, g * (.55f + .4f * t), g * .30f); } else { const float a = j * 1.571f + T * .09f; const Vec3 b = round_way(p, a, rr * 1.4f, .1f), e = round_way(p, a + .5f, rr, 2.4f); arc(w, b, e, .16f, .05f, g * (.6f + .4f * t), sd + j * 23, true); if ((g_tick >> 2 & 3) == (uint32_t)j) arc(w, e, v3(p.x, 1.0f, p.z), .12f, .04f, g, sd + j * 57, true); } } break;
    }
}
static void cast(int w, Vec3 p, float r, float k) { if (g_nfxl >= 4 || k < .05f) return; FxLight *l = &g_fxl[g_nfxl++]; l->p = p; l->r = r; for (int i = 0; i < 3; i++) l->rgb[i] = (uint8_t)(clampf(ELEM[act[w].who][i] * k, 0, 1) * 255); }
static void fx_lights(void) {      /* what the floor and the wall need to know */
    g_nfxl = 0; for (int i = 0; i < 4; i++) if (s_shape[i].t < s_shape[i].len) { const float t = s_shape[i].t / s_shape[i].len; const bool arc_ = STYLE[act[s_shape[i].w].who].fam == FAM_ARC; cast(s_shape[i].w, s_shape[i].p, 1.1f + 1.2f * s_shape[i].size, (1 - t) * (arc_ ? .7f + .3f * ((g_tick >> 1) & 1) : .85f + .15f * sinf(g_tick * .9f))); }
    for (int w = 0; w < 2; w++) { if (s_gather[w].k > 0) cast(w, s_gather[w].to, 1.3f, s_gather[w].k * .6f); if (s_after[w].n > 0) cast(s_after[w].w, g_v_pos(w), .9f, clampf(s_after[w].n / 60.0f, 0, .5f)); }
    g_nring = 0; for (int i = 0; i < 3; i++) { if (s_ring[i].k > 0) { FloorRing *r = &g_ring[g_nring++]; r->p = s_ring[i].p; r->r = s_ring[i].r; r->w = s_ring[i].w; r->c = SPREAD(s_ring[i].c); r->k = clampf(s_ring[i].k, 0, 1); } }
}
static void fx_layout(void) {
    g_nprim = 0; for (int i = 0; i < 3; i++) if (s_crack[i].k > 0) crack_lay(i);
    for (int w = 0; w < 2; w++) {
        const bool fire = STYLE[act[w].who].fam == FAM_FIRE; if (s_gather[w].k > 0) { const float R = s_gather[w].r, K = s_gather[w].k; const Vec3 c = s_gather[w].to; put_heat(w, c, .10f + .12f * K * R, K * .8f);
            for (int j = 0; j < 6; j++) { const float u = fmodf(s_gather[w].t * .035f + j * .1667f, 1); Vec3 q[7]; for (int m = 0; m < 7; m++) { const float s = clampf(u - m * .045f, 0, 1), r = R * powf(1 - s, 1.3f); q[m] = round_way(c, j * 2.4f + s * 5.5f, r, mixf(.05f + (j & 1) * 1.7f, c.y, s * (2 - s))); } if (fire) rib(w, q, 7, .085f * R, .02f, K * clampf(u * 3, 0, 1), K * .6f); else if (v3_dot(v3_sub(q[3], c), cam.F) > 0 || q[3].y < c.y + .1f) arc(w, q[0], q[6], .07f * R, .015f, K * clampf(u * 3, 0, .9f), j * 19 + (g_tick >> 1), false); } }
        for (int i = 0; i < 2; i++) {      /* ribbons: a smooth curve through the last places of the fist or foot */
            const Trail *t = &g_trail[w][i]; if (t->n < 3) continue; if (t->hot && fire) { Vec3 q[TRAIL]; for (int j = 0; j < t->n; j++) q[j] = v3_lerp(t->a[j], t->b[j], .3f); rib(w, q, t->n, .15f, .05f, t->k, t->k * .45f); }      /* a strong blow: one stream of fire, not single flames */
            float A[3], B[3], C[3], D[3]; bool ok = project(t->a[0], &A[0], &A[1], &A[2]) && project(t->b[0], &B[0], &B[1], &B[2]);
            for (int j = 0; j + 1 < t->n && ok; j++) {
                const int p = j ? j - 1 : 0, r = j + 2 < t->n ? j + 2 : j + 1; const float len = v3_len(v3_sub(t->a[j + 1], t->a[j])); const int m = len > .30f ? 4 : len > .14f ? 2 : 1;
                for (int q = 1; q <= m && ok; q++) {
                    const float u = (float)q / m, u2 = u * u, u3 = u2 * u, c0 = -.5f * u3 + u2 - .5f * u, c1 = 1.5f * u3 - 2.5f * u2 + 1, c2 = -1.5f * u3 + 2 * u2 + .5f * u, c3 = .5f * (u3 - u2); Vec3 e = v3_add(v3_add(v3_scale(t->a[p], c0), v3_scale(t->a[j], c1)), v3_add(v3_scale(t->a[j + 1], c2), v3_scale(t->a[r], c3))), f = v3_add(v3_add(v3_scale(t->b[p], c0), v3_scale(t->b[j], c1)), v3_add(v3_scale(t->b[j + 1], c2), v3_scale(t->b[r], c3)));
                    ok = project(e, &C[0], &C[1], &C[2]) && project(f, &D[0], &D[1], &D[2]); if (!ok) break; const float g0 = j + u - 1.0f / m, g1 = j + u, k0 = t->k * (1 - g0 / (TRAIL - 1)) * (g0 < 1 ? .45f + g0 * .45f : .9f), k1 = t->k * (1 - g1 / (TRAIL - 1)) * (g1 < 1 ? .45f + g1 * .45f : .9f);
                    put_tri(2 | HEAT, A, C, B, k0, k1, 0, (uint16_t)w); put_tri(2 | HEAT, C, D, B, k1, 0, 0, (uint16_t)w); if (g0 < 4) put_line(HEAT, e, v3_mad(e, v3_sub(e, f), .02f), (uint16_t)w, k1 * .6f, .1f); memcpy(A, C, sizeof A); memcpy(B, D, sizeof B);
                }
            }
        }
        if (s_after[w].n > 0 && STYLE[act[s_after[w].w].who].fam == FAM_ARC) { static const uint8_t J[10] = { B_HEAD, B_CHEST, B_PELVIS, B_HANDL, B_HANDR, B_SHINL, B_SHINR, B_FOOTL, B_FOREL, B_FORER }; const uint32_t r = ((g_tick >> 2) + w) * 2654435761u; for (int j = 0; j < 2; j++) { const Vec3 a = act[w].b.at[J[(r >> (8 + j * 4) & 15) % 10]], b = act[w].b.at[J[(r >> (16 + j * 4) & 15) % 10]]; const Vec3 n = v3_scale(cam.F, -.12f); arc(s_after[w].w, v3_add(a, n), v3_add(b, n), .06f, .02f, clampf(s_after[w].n / 25.0f, .2f, .9f), r + j, true); } }
    }
    for (int i = 0; i < 4; i++) shape_lay(i);
    for (const Part *q = g_part; q < g_part + PARTS; q++) {
        if (q->life <= 0) continue; const float t = q->life / q->len;
        switch (q->kind) {
        case P_DROP: put_line(0, q->p, v3_mad(q->p, q->v, -2.2f), t > .6f || (q->col != COL[0][0] && q->col != COL[0][1]) ? q->col : COL[0][2], .3f + t, .1f); break;
        case P_THIN: put_line(0, q->p, v3_mad(q->p, q->v, -1.6f), q->col, t * 1.2f, 0); break;
        case P_EMBER: put_line(0, q->p, v3_add(q->p, v3(.004f, .012f, 0)), q->col, (q->seed + g_tick) & 4 ? t : t * .5f, t * .4f); break;
        case P_DUST: put_round(3, q->p, q->size, q->col, fminf(1, (1 - t) * 6) * t * .50f); break;
        case P_GLOW: if (q->w) { const bool a = STYLE[act[q->w - 1].who].fam == FAM_ARC; put_heat(q->w - 1, q->p, q->size * (1.3f - t * .3f) * (a ? .8f : 1), fminf(1, t * 1.4f) * (a ? .62f : 1)); } else put_round(1, q->p, q->size * (1.3f - t * .3f), q->col, t * t); break;
        case P_FLAME: put_heat(q->w, q->p, q->size * (.6f + .8f * (1 - t)), .80f * fminf(1, t * 1.5f)); break;
        case P_BOLT: arc(q->w, q->p, v3_add(q->p, q->v), q->size, q->size * .35f, t > .3f ? 1 : t * 3, q->seed + (g_tick >> 1), true); break;
        case P_CHIP: { const float a = q->seed + q->life * .21f, b = q->seed * 1.7f + q->life * .13f, s = q->size * fminf(1, t * 5); const Vec3 u = v3(cosf(a) * s, sinf(a) * s, sinf(b) * s * .5f), v = v3(-sinf(b) * s * .5f, cosf(a) * s * .6f, cosf(b) * s); float A[3], B[3], C[3], D[3]; if (project(v3_add(q->p, u), &A[0], &A[1], &A[2]) && project(v3_add(q->p, v), &B[0], &B[1], &B[2]) && project(v3_sub(q->p, u), &C[0], &C[1], &C[2]) && project(v3_sub(q->p, v), &D[0], &D[1], &D[2])) { const float l = .55f + .45f * fabsf(sinf(a + b)); put_tri(5, A, B, C, l, l, l, q->col); put_tri(5, A, C, D, l * .8f, l * .8f, l * .8f, q->col); } break; }
        }
    }
}
/* which piece is painted when, and in which strips */
static HOT void fx_lists(void) {
    { int n = 0; for (int c = 0; c < 3; c++) { for (int i = 0; i < g_nprim; i++) { const int k = g_prim[i].kind; if ((k & HEAT ? 1 : k >= 3 ? 0 : 2) == c) s_class[n++] = i; } s_nclass[c] = n; } }
    for (int i = 0; i < g_nprim; i++) { const Prim *p = &g_prim[i]; const int kd = p->kind & 7; int a, b; if (kd == 0 || kd == 4) { a = p->y[0] < p->y[1] ? p->y[0] : p->y[1]; b = p->y[0] + p->y[1] - a; a--; b++; } else if (kd == 2 || kd == 5) { a = p->y[0]; b = a; for (int j = 1; j < 3; j++) { if (p->y[j] < a) a = p->y[j]; if (p->y[j] > b) b = p->y[j]; } } else { a = p->y[0] - p->x[1]; b = p->y[0] + p->x[1]; }
        s_rowmask[i] = b < 0 || a > 127 ? 0 : (uint16_t)((0xFFFFu << ((a < 0 ? 0 : a) >> 3)) & (0xFFFFu >> (15 - ((b > 127 ? 127 : b) >> 3)))); }
}
/* keeps her shape of this picture */
static void ghost_keep(int w) { int b = 0; for (int i = 0; i < GHOSTS; i++) if (g_ghost[i].life < g_ghost[b].life) b = i; Ghost *g = &g_ghost[b]; g->who = w; g->life = g->len = 18; g->at = act[w].b.at[B_PELVIS]; g_cap = b; }
static void ghost_layout(void) { for (int i = 0; i < GHOSTS; i++) { Ghost *g = &g_ghost[i]; float x, y, z; if (!g->life || !project(g->at, &x, &y, &z)) { g->k = 0; continue; } if (i == g_cap) { g->sx = x; g->sy = y; g->k = 0; continue; } g->dx = (int16_t)clampf(x - g->sx, -200, 200); g->dy = (int16_t)clampf(y - g->sy, -200, 200); g->k = g->life * 15 / g->len; } }
static inline void add_px(uint16_t *p, uint32_t c, uint32_t k) { const uint32_t e = addsat(SPREAD(*p), scale32(c, k)); *p = FOLD(e); }
static inline void add_hot(uint8_t *h, int k) { k += *h; *h = (uint8_t)(k > 255 ? 255 : k); }
/* four bytes at once: added, stopping at 255; and two halves, each going round by itself */
#ifdef __ARM_FEATURE_DSP
static inline uint32_t add4(uint32_t a, uint32_t b) { uint32_t r; __asm__("uqadd8 %0, %1, %2" : "=r"(r) : "r"(a), "r"(b)); return r; }
static inline uint32_t add2(uint32_t a, uint32_t b) { uint32_t r; __asm__("uadd16 %0, %1, %2" : "=r"(r) : "r"(a), "r"(b)); return r; }
#else
static inline uint32_t add4(uint32_t a, uint32_t b) { uint32_t r = 0; for (int i = 0; i < 32; i += 8) { const uint32_t v = (a >> i & 255) + (b >> i & 255); r |= (v > 255 ? 255 : v) << i; } return r; }
static inline uint32_t add2(uint32_t a, uint32_t b) { return ((a & 0xFFFF) + (b & 0xFFFF)) >> 0 & 0xFFFF ? (((a & 0xFFFF) + (b & 0xFFFF)) & 0xFFFF) | ((a >> 16) + (b >> 16)) << 16 : ((a >> 16) + (b >> 16)) << 16; }
#endif
typedef uint32_t __attribute__((aligned(1), may_alias)) Four;      /* four bytes at any address */
/* n dots of heat in a row, from k on (8.8, sk more each). s: where a body stands in front, or 0 */
static inline __attribute__((always_inline)) void heat_run(uint8_t *h, int n, int k, int sk, const uint8_t *s) {
    if (n >= 4) { uint32_t a = (uint32_t)(k & 0xFFFF) | (uint32_t)(k + 2 * sk) << 16, b = (uint32_t)((k + sk) & 0xFFFF) | (uint32_t)(k + 3 * sk) << 16; const uint32_t d = ((uint32_t)(4 * sk) & 0xFFFF) * 0x10001u;
        for (; n >= 4; n -= 4, h += 4, k += 4 * sk) { uint32_t v = (a >> 8 & 0x00FF00FF) | (b & 0xFF00FF00), o; if (s) { v &= ~*(const Four *)s; s += 4; } o = add4(*(const Four *)h, v); *(Four *)h = o; a = add2(a, d); b = add2(b, d); } }
    for (; n > 0; n--, h++, k += sk) { if (s && *s++) continue; add_hot(h, k >> 8); }
}
/* n dots of a round flame in a row: (m - x * x) * c in 8.8, from x on; only additions from one four to the next */
static inline __attribute__((always_inline)) void heat_round(uint8_t *h, int n, int x, int m, int c, const uint8_t *s) {
#define AT_(i) ((uint32_t)((m - (x + (i)) * (x + (i))) * c) & 0xFFFF)
#define TO_(i) ((uint32_t)(-c * (8 * (x + (i)) + 16)) & 0xFFFF)
    if (n >= 4) { uint32_t a = AT_(0) | AT_(2) << 16, b = AT_(1) | AT_(3) << 16, da = TO_(0) | TO_(2) << 16, db = TO_(1) | TO_(3) << 16; const uint32_t dd = ((uint32_t)(-32 * c) & 0xFFFF) * 0x10001u;
        for (; n >= 4; n -= 4, h += 4, x += 4) { uint32_t v = (a >> 8 & 0x00FF00FF) | (b & 0xFF00FF00), o; if (s) { v &= ~*(const Four *)s; s += 4; } o = add4(*(const Four *)h, v); *(Four *)h = o; a = add2(a, da); b = add2(b, db); da = add2(da, dd); db = add2(db, dd); } }
    for (; n > 0; n--, h++, x++) { if (s && *s++) continue; add_hot(h, (int)(AT_(0) >> 8)); }
#undef AT_
#undef TO_
}
static HOT void prim_paint(const Work *W, uint16_t *fb, int top, const Prim *p, uint8_t *H) {      /* H: the heat field, for what gives heat */
    const int kind = p->kind & 7; const uint32_t c = SPREAD(p->col); if (H) H += p->col * 1024;
    if (kind == 0 || kind == 4) {
        const int dx = p->x[1] - p->x[0], dy = p->y[1] - p->y[0], ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, n = ax > ay ? ax : ay; int32_t x = p->x[0] * 65536 + 32768, y = p->y[0] * 65536 + 32768; const float in = n ? 65536.0f / n : 0; const int32_t sx = (int32_t)(dx * in), sy = (int32_t)(dy * in); int k = p->k[0] << 8; const int sk = n ? ((p->k[1] - p->k[0]) * 256) / n : 0; const bool flat = ax > ay;
        for (int j = 0; j <= n; j++, x += sx, y += sy, k += sk) {
            const int X = x >> 16, Y = (y >> 16) - top; if (X < 1 || X > 126 || Y < -1 || Y > 8) continue; const bool in_ = Y >= 0 && Y < 8; if (in_ && p->z < W->z[Y * 2][X * 2]) continue; const int q = k >> 8;
            if (H) { const int a = q * 7, b = q * 3; if (in_) { uint8_t *h = H + Y * 128 + X; add_hot(h, a); if (!flat) { add_hot(h - 1, b); add_hot(h + 1, b); } } if (flat) { if (Y >= 1) add_hot(H + (Y - 1) * 128 + X, b); if (Y < 7) add_hot(H + (Y + 1) * 128 + X, b); } continue; }
            const int h = q * 3 >> 3; if (kind == 4) { if (in_) { uint16_t *f = fb + Y * 128 + X; *f = FOLD(scale32(SPREAD(*f), 32 - q)); } continue; } if (in_) { add_px(fb + Y * 128 + X, c, q); if (!flat) { add_px(fb + Y * 128 + X - 1, c, h); add_px(fb + Y * 128 + X + 1, c, h); } } if (flat) { if (Y >= 1) add_px(fb + (Y - 1) * 128 + X, c, h); if (Y < 7) add_px(fb + (Y + 1) * 128 + X, c, h); } }
    } else if (kind == 2 || kind == 5) {
        int a = 0, b = 1, d = 2, t; const int16_t *Y = p->y, *X = p->x; if (Y[a] > Y[b]) { t = a; a = b; b = t; } if (Y[b] > Y[d]) { t = b; b = d; d = t; } if (Y[a] > Y[b]) { t = a; a = b; b = t; } if (Y[a] == Y[d]) return;
        const int y0 = Y[a] < top ? top : Y[a], y1 = Y[d] - 1 > top + 7 ? top + 7 : Y[d] - 1; const float il = 1.0f / (Y[d] - Y[a]), i1 = Y[b] > Y[a] ? 1.0f / (Y[b] - Y[a]) : 0, i2 = Y[d] > Y[b] ? 1.0f / (Y[d] - Y[b]) : 0;
        for (int y = y0; y <= y1; y++) {
            const float yy = y + .5f, u = (yy - Y[a]) * il; float xa = X[a] + (X[d] - X[a]) * u, ka = p->k[a] + (p->k[d] - p->k[a]) * u, xb, kb; if (yy < Y[b]) { const float v = (yy - Y[a]) * i1; xb = X[a] + (X[b] - X[a]) * v; kb = p->k[a] + (p->k[b] - p->k[a]) * v; } else { const float v = (yy - Y[b]) * i2; xb = X[b] + (X[d] - X[b]) * v; kb = p->k[b] + (p->k[d] - p->k[b]) * v; } if (xa > xb) { float q = xa; xa = xb; xb = q; q = ka; ka = kb; kb = q; }
            int x0 = (int)(xa + 1000.5f) - 1000, x1 = (int)(xb + 1000.5f) - 1000; if (x1 <= x0) continue; const int sk = (int)((kb - ka) * 2047 / (xb - xa)); int k = (int)(ka * 2047); if (x0 < 0) { k -= x0 * sk; x0 = 0; } if (x1 > 128) x1 = 128; const uint16_t *z = W->z[(y - top) * 2] + x0 * 2;
            if (H) { const int r = y - top; uint8_t *h = H + r * 128 + x0; if (p->z >= W->zmax[r]) heat_run(h, x1 - x0, k, sk, 0); else if (p->z < W->zmin[r]) heat_run(h, x1 - x0, k, sk, BODY(W) + r * 128 + x0); else for (int x = x0; x < x1; x++, h++, z += 2, k += sk) if (p->z >= *z) add_hot(h, k >> 8); }
            else if (kind == 5) { uint16_t *f = fb + (y - top) * 128 + x0; const uint16_t e = FOLD(scale32(c, p->k[0])); for (int x = x0; x < x1; x++, f++, z += 2) if (p->z >= *z) *f = e; }
            else { uint16_t *f = fb + (y - top) * 128 + x0; for (int x = x0; x < x1; x++, f++, z += 2, k += sk) if (p->z >= *z && k > 2046) add_px(f, c, (k + 32) >> 11); } }
    } else {
        const int r = p->x[1], cx = p->x[0], cy = p->y[0], ir = 65536 * 255 / (r * r + 1), kk = p->k[0]; const int off = (int)(g_tick >> 1);
        for (int y = 0; y < 8; y++) {
            const int dy = y + top - cy, m = r * r - dy * dy; if (m <= 0) continue; int hh = (int)sqrtf(m); int x0 = cx - hh, x1 = cx + hh; if (x0 < 0) x0 = 0; if (x1 > 127) x1 = 127; if (x0 > x1) continue; const uint16_t *z = W->z[y * 2];
            if (H && (p->z >= W->zmax[y] || p->z < W->zmin[y])) { heat_round(H + y * 128 + x0, x1 - x0 + 1, x0 - cx, m, (kk > 32 ? 32 : kk) * 2040 / (r * r + 1), p->z >= W->zmax[y] ? 0 : BODY(W) + y * 128 + x0); continue; }
            int e = (m - (x0 - cx) * (x0 - cx)) * ir, de = -(2 * (x0 - cx) + 1) * ir; const int de2 = 2 * ir, pz = p->z; z += x0 * 2;      /* e = (m - d * d) * ir, carried on by its differences */
            if (H) { uint8_t *h = H + y * 128 + x0; for (int x = x0; x <= x1; x++, h++, z += 2, e += de, de -= de2) if (pz >= *z) add_hot(h, (e >> 16) * kk >> 5); continue; }
            uint16_t *f = fb + y * 128 + x0;
            if (kind == 1) { for (int x = x0; x <= x1; x++, f++, z += 2, e += de, de -= de2) { if (pz < *z) continue; const int q = e >> 16; const uint32_t k = (uint32_t)(q * q * kk) >> 16; if (k) add_px(f, c, k); } continue; }
            const uint8_t *ns = g_noise[(y + top + off) & 63];
            for (int x = x0; x <= x1; x++, f++, z += 2, e += de, de -= de2) { if (pz < *z) continue; const int q = e >> 16; uint32_t k = ((uint32_t)(q * q * kk) >> 16) * ns[(x + cx) & 63] >> 7; if (!k) continue; if (k > 28) k = 28; *f = FOLD(mixs(SPREAD(*f), c, k)); } }
    }
}
static HOT void heat_paint(uint16_t *fb, int top, const uint8_t *H, int w) {
    const int eat = STYLE[act[w].who].eat, run = STYLE[act[w].who].run; const uint32_t t = g_tick * run >> 1, t2 = g_tick * run; const int pan = (int)(cam.yaw * cam.f), fire = STYLE[act[w].who].fam == FAM_FIRE;
    for (int y = 0; y < 8; y++, H += 128, fb += 128) {
        const int Y = y + top; const uint8_t *n1 = g_noise[((fire ? Y * 3 >> 2 : Y) + t) & 63], *n2 = g_noise[((fire ? Y : Y * 2) + t2 + 21) & 63]; const int sway = fire ? (g_noise[(Y + t) & 63][9] - 128) >> 5 : 0;      /* fire licks upwards: its noise is drawn out in height */ const uint32_t *q = (const uint32_t *)H;
        for (int x = 0; x < 128; x += 4) { if (!q[x >> 2]) continue; for (int i = x; i < x + 4; i++) { int h = H[i]; if (!h) continue; h -= (255 - ((n1[(i + (i >> 1) * fire + pan + sway) & 63] + n2[(i * 2 + i * fire + pan) & 63]) >> 1)) * eat >> 8; if (h < 4) continue; h >>= 2; const uint32_t e = addsat(scale32(SPREAD(fb[i]), g_keep[w][h]), g_hot[w][h]); fb[i] = FOLD(e); } }
    }
}
static HOT void fx_strip(Work *W, uint16_t *fb, int s) {
    const int top = s * 8; const uint16_t bit = 1u << s; int heat = 0;
    for (int i = 0; i < GHOSTS; i++) {
        const Ghost *g = &g_ghost[i]; if (!g->k) continue; const uint32_t c = SPREAD(COL[act[g->who].who][2]), e = SPREAD(0x5E3F);
        for (int y = 0; y < 8; y++) { const int Y = top + y - g->dy; if (Y < 1 || Y > 126) continue; const uint32_t *b = g->bits[Y], *u = g->bits[Y - 1], *d = g->bits[Y + 1]; if (!(b[0] | b[1] | b[2] | b[3])) continue; const uint16_t *z = W->z[y * 2]; uint16_t *f = fb + y * 128;
            for (int x = 1; x < 127; x++) { if (!(b[x >> 5] >> (x & 31) & 1)) continue; const int X = x + g->dx; if (X < 0 || X > 127 || z[X * 2]) continue; const bool in = (b[(x - 1) >> 5] >> ((x - 1) & 31) & 1) && (b[(x + 1) >> 5] >> ((x + 1) & 31) & 1) && (u[x >> 5] >> (x & 31) & 1) && (d[x >> 5] >> (x & 31) & 1); if (in) add_px(f + X, c, g->k); else add_px(f + X, e, g->k + (g->k >> 1)); } }
    }
    for (int j = 0; j < s_nclass[0]; j++) { const int i = s_class[j]; if (s_rowmask[i] & bit) prim_paint(W, fb, top, &g_prim[i], 0); }
    uint8_t *H = (uint8_t *)W->col;      /* the samples of the bodies are done with: their room serves as the field */
    for (int j = s_nclass[0]; j < s_nclass[1]; j++) { const int i = s_class[j]; if (!(s_rowmask[i] & bit)) continue; const int w = g_prim[i].col; if (!(heat >> w & 1)) { memset(H + w * 1024, 0, 1024); heat |= 1 << w; } prim_paint(W, fb, top, &g_prim[i], H); }
    for (int w = 0; w < 2; w++) if (heat >> w & 1) heat_paint(fb, top, H + w * 1024, w);
    for (int j = s_nclass[1]; j < s_nclass[2]; j++) { const int i = s_class[j]; if (s_rowmask[i] & bit) prim_paint(W, fb, top, &g_prim[i], 0); }
}
/* the one moment in which a super ends: no place any more, only rays round the one who is hit, and both as dark shapes before them */
static void still_strip(uint16_t *fb, int top) {
    float X, Y, Z; if (!project(act[!s_stillw].b.at[B_CHEST], &X, &Y, &Z)) { X = 64; Y = 64; } const uint8_t *n = g_noise[11], *m = g_noise[29]; const uint32_t *hot = g_hot[s_stillw]; const bool arc_ = STYLE[act[s_stillw].who].fam == FAM_ARC;
    for (int y = 0; y < 8; y++) { const float dy = y + top - Y; for (int x = 0; x < 128; x++) {
        const float dx = x - X, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, s = ax + ay + .5f, q = dx / s; const float a = (dy < 0 ? 1 - q : 3 + q) * 64; const int A = (int)a, r = (int)(ax > ay ? ax + ay * .4f : ay + ax * .4f); const int rag = (g_noise[(x + y * 3) & 63][(y + top) & 63] - 128) >> 3;
        int ray = (arc_ ? n[(A * 3 + (r >> 2 & 3)) & 63] : n[(A * 2) & 63]) + (m[(A * 5) & 63] >> 1) - 92 + rag; int h = ray > 96 ? 34 + (ray - 96) / 5 : ray > 70 ? 14 : 5; h += r < 46 ? (46 - r) : 0; if (h > 63) h = 63; fb[y * 128 + x] = FOLD(hot[h]); } }
}
/* after the strips: waves in the air shift the picture along their rim. work: room for rows not yet overwritten */
static HOT void fx_bend(uint16_t *fb) {
    int b = 0; for (int i = 1; i < 3; i++) if (s_wave[i].k > s_wave[b].k) b = i; float X, Y, Z; if (s_wave[b].k <= .04f || !project(s_wave[b].p, &X, &Y, &Z)) return;      /* the strongest one only */
    uint16_t (*keep)[128] = (uint16_t (*)[128])g_work[0].col; const float R = s_wave[b].r * cam.f / Z, wd = fminf(5 + R * .10f, 10), am = 7 * clampf(s_wave[b].k, 0, 1), iw = 1 / wd, out = (R + wd) * (R + wd), inn = R > wd ? (R - wd) * (R - wd) : 0; const int y0 = clampi((int)(Y - R - wd), 0, 128), y1 = clampi((int)(Y + R + wd) + 1, 0, 128), cx = (int)X;
    for (int y = y0 - 8; y < y1; y++) {      /* rows run ahead by eight into the store */
        if (y + 8 < y1 && y + 8 >= y0) memcpy(keep[(y + 8) & 15], fb + (y + 8) * 128, 256); if (y < y0) continue; const float dy = y - Y, o2 = out - dy * dy, n2 = inn - dy * dy; if (o2 <= 0) continue; const int half = (int)sqrtf(o2), in = n2 > 0 ? (int)sqrtf(n2) : 0;
        for (int part_ = 0; part_ < 2; part_++) {      /* left and right piece of the ring in this row */
            const int x0 = clampi(part_ ? cx + in : cx - half, 0, 128), x1 = clampi(part_ ? cx + half + 1 : cx - in, 0, 128); uint16_t *f = fb + y * 128;
            for (int x = x0; x < x1; x += 2) { const float dx = x - X, d = sqrtf(dx * dx + dy * dy) + .01f, g = 1 - fabsf(d - R) * iw; if (g <= 0) continue; const float s = am * g * (d > R ? 1.0f : -1.0f) / d; const int ux = (int)(dx * s), v = clampi(y + (int)(dy * s), y0 > y - 7 ? y0 : y - 7, y1 - 1 < y + 7 ? y1 - 1 : y + 7); const uint16_t *q = keep[v & 15]; const int u0 = clampi(x + ux, 0, 126); f[x] = q[u0]; if (x + 1 < x1) f[x + 1] = q[u0 + 1]; }
        }
    }
}
#define FX_ROOM (PARTS * sizeof(Part) + PRIMS * sizeof(Prim) + GHOSTS * sizeof(Ghost) + PRIMS * 4 + 32)
static void fx_alloc(void) { g_part = room(PARTS * sizeof(Part)); g_prim = room(PRIMS * sizeof(Prim)); g_noise = mote->alloc(4096); memset(g_noise, 0, 4096); g_ghost = room(GHOSTS * sizeof(Ghost)); s_rowmask = room(PRIMS * 4); s_class = s_rowmask + PRIMS; }
