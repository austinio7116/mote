/* What is seen: a sunlit town square, the fighters, light effects, bars. Nothing here changes the fight. */
#define RGB(r, g, b) MOTE_RGB565(r, g, b)
#define WHITE 0xFFFF
#define FLOOR 116
#define INK RGB(36, 64, 106)      /* the dark of the bars and round the letters */
enum { LIGHT_STAR, LIGHT_CUTS, LIGHT_SHARDS, LIGHT_RINGS, LIGHT_WHEEL };      /* the shape of the light where a blow lands */
typedef struct { uint16_t ground, band[3], ray[2], hit[3]; uint8_t light; } Theme;      /* the colours of a fighter: behind him on the pages, the band of the super, the rays of a last blow, the light of his blows (outside, middle, splinters) */
#define FIRE { RGB(255, 140, 50), RGB(255, 224, 100), RGB(255, 236, 160) }, LIGHT_STAR
static const Theme THEME[] = {
    [WHO_SORREL] = { RGB(39, 160, 176), { RGB(24, 140, 160), RGB(39, 172, 184), RGB(130, 224, 220) }, { RGB(255, 206, 96), RGB(255, 246, 210) }, FIRE },
    [WHO_TOLLEN] = { RGB(255, 138, 90), { RGB(240, 116, 66), RGB(255, 150, 90), RGB(255, 196, 130) }, { RGB(255, 170, 70), RGB(255, 224, 150) }, FIRE },
    [WHO_CORVANE] = { RGB(196, 70, 96), { RGB(170, 44, 78), RGB(204, 72, 98), RGB(255, 158, 150) }, { RGB(240, 98, 104), RGB(255, 206, 190) }, { RGB(52, 92, 168), RGB(150, 200, 240), RGB(255, 255, 255) }, LIGHT_CUTS },
    [WHO_MAREN] = { RGB(52, 92, 120), { RGB(30, 78, 104), RGB(44, 116, 138), RGB(140, 228, 220) }, { RGB(150, 226, 220), RGB(236, 255, 250) }, { RGB(31, 96, 112), RGB(140, 228, 220), RGB(255, 255, 255) }, LIGHT_SHARDS },
    [WHO_ARACELI] = { RGB(118, 72, 160), { RGB(84, 40, 128), RGB(122, 68, 168), RGB(224, 176, 246) }, { RGB(214, 160, 244), RGB(255, 246, 214) }, { RGB(108, 52, 152), RGB(216, 156, 240), RGB(255, 226, 130) }, LIGHT_RINGS },
    [WHO_BARNABO] = { RGB(232, 176, 48), { RGB(206, 140, 24), RGB(242, 188, 56), RGB(255, 232, 150) }, { RGB(255, 214, 90), RGB(255, 248, 214) }, { RGB(160, 24, 80), RGB(255, 208, 84), RGB(255, 248, 226) }, LIGHT_WHEEL } };
static FkCam s_cam; static float s_shake; static int s_hitst[2], s_hits[2], s_flash[2]; static uint8_t s_counter[2]; static float s_red[2];
static FkLive *s_live[2]; static uint8_t *s_town; static volatile uint8_t s_job; static uint8_t s_burst, s_burstof, s_front; static int s_near[2]; static uint8_t *s_letters; static uint16_t *s_snap; static uint8_t s_picks;
static inline void dot(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c; }
static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) fb[j * 128 + i] = c; }
static void shade(uint16_t *fb, int x, int y, int w, int h) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) { uint16_t *p = &fb[j * 128 + i]; *p = (uint16_t)((*p >> 2 & 0x39E7) + 0x018A); } }      /* towards the blue of the bars */
static inline void run(uint16_t *d, int n, uint16_t c) {      /* n points of one colour, two at a time */
    if (n <= 0) return;
    if ((uintptr_t)d & 2) { *d++ = c; n--; }
    typedef uint32_t __attribute__((may_alias)) Two; Two *w = (Two *)d; const uint32_t v = c * 0x10001u; for (; n >= 8; n -= 8, w += 4) { w[0] = v; w[1] = v; w[2] = v; w[3] = v; } d = (uint16_t *)w; while (n-- > 0) *d++ = c;
}
static float s_k = 1, s_kx, s_ky;      /* light shrinks round its own place with the camera */
static FK_HOT(tri) void tri(uint16_t *fb, float ax, float ay, float bx, float by, float cx, float cy, uint16_t c) {
    if (s_k != 1) { const float u = s_kx * (1 - s_k), v = s_ky * (1 - s_k); ax = ax * s_k + u; bx = bx * s_k + u; cx = cx * s_k + u; ay = ay * s_k + v; by = by * s_k + v; cy = cy * s_k + v; }
    float t = fminf(ay, fminf(by, cy)), d = fmaxf(ay, fmaxf(by, cy)); int y0 = t < 0 ? 0 : (int)t, y1 = d > 127 ? 127 : (int)d; const float X[3] = { ax, bx, cx }, Y[3] = { ay, by, cy };
    for (int y = y0; y <= y1; y++) {
        const float v = y + .5f; float l = 1e9f, r = -1e9f;
        for (int i = 0; i < 3; i++) { const int j = i == 2 ? 0 : i + 1; if ((Y[i] <= v) == (Y[j] <= v)) continue; const float x = X[i] + (X[j] - X[i]) * (v - Y[i]) / (Y[j] - Y[i]); if (x < l) l = x; if (x > r) r = x; }
        int a = l < 0 ? 0 : (int)(l + .5f), b = r > 128 ? 128 : (int)(r + .5f); run(fb + y * 128 + a, b - a, c);
    }
}
/* ---- words ---- */
static int wide(int f, const char *s) { static uint16_t none[128 * 4]; (void)none; int n = 0; const MoteFont *q = mote->ui_font(f); return q ? mote->text_font(0, q, s, 0, -200, 0) + n : 0; }
static void word(uint16_t *fb, int f, const char *s, int x, int y, uint16_t c) { mote->text_font(fb, mote->ui_font(f), s, x, y, c); }
static void edged(uint16_t *fb, int f, const char *s, int x, int y, uint16_t c, uint16_t e) { for (int i = 0; i < 9; i++) if (i != 4) word(fb, f, s, x + i % 3 - 1, y + i / 3 - 1, e); word(fb, f, s, x, y, c); }
static void mid(uint16_t *fb, int f, const char *s, int y, uint16_t c) { edged(fb, f, s, 64 - wide(f, s) / 2, y, c, INK); }
/* ---- light ---- */
enum { FX_HIT, FX_GUARD, FX_ARC, FX_DUST, FX_RING, FX_QUAKE, FX_RUSH, FX_CATCH };
typedef struct { uint8_t on, kind, t, power, var, who; int8_t face; int16_t x, y; } Fx; static Fx s_fx[12]; static uint8_t s_fxn, s_fxwho;
static void fx(int kind, int x, int y, int face, int power, int var) { s_fx[s_fxn++ % 12] = (Fx){ 1, (uint8_t)kind, 0, (uint8_t)power, (uint8_t)var, s_fxwho, (int8_t)face, (int16_t)x, (int16_t)y }; }
static void crescent(uint16_t *fb, float cx, float cy, float r0, float r1, float a0, float a1, int face, uint16_t c) {      /* thin at a0, full at a1; angles in degrees, 0 = ahead, 90 = up */
    float px = 0, py = 0, qx = 0, qy = 0; for (int i = 0; i <= 12; i++) { const float t = i / 12.f, a = (a0 + (a1 - a0) * t) * .0174533f, k = sqrtf(t), m = (r0 + r1) / 2, ro = m + (r1 - m) * k, ri = m + (r0 - m) * k, s = -sinf(a), x = cosf(a) * face, ox = cx + x * ro, oy = cy + s * ro, ix = cx + x * ri, iy = cy + s * ri;
        if (i) { tri(fb, px, py, ox, oy, ix, iy, c); tri(fb, px, py, ix, iy, qx, qy, c); }
        px = ox; py = oy; qx = ix; qy = iy; }
}
static void star(uint16_t *fb, float x, float y, float in, float out, int n, float turn, uint16_t c) { for (int i = 0; i < n; i++) { const float a = turn + i * 6.2832f / n, w = 3.1416f / n, r = out * (i % 3 == 0 ? 1.f : i % 3 == 1 ? .72f : .86f); tri(fb, x + cosf(a - w) * in, y + sinf(a - w) * in, x + cosf(a) * r, y + sinf(a) * r, x + cosf(a + w) * in, y + sinf(a + w) * in, c); tri(fb, x, y, x + cosf(a - w) * in, y + sinf(a - w) * in, x + cosf(a + w) * in, y + sinf(a + w) * in, c); } }
static void cut(uint16_t *fb, float ax, float ay, float bx, float by, float w, uint16_t c) { const float dx = bx - ax, dy = by - ay, l = w / fmaxf(sqrtf(dx * dx + dy * dy), .1f), mx = (ax + bx) / 2, my = (ay + by) / 2; tri(fb, ax, ay, mx - dy * l, my + dx * l, mx + dy * l, my - dx * l, c); tri(fb, bx, by, mx - dy * l, my + dx * l, mx + dy * l, my - dx * l, c); }      /* a line of light, pointed at both ends */
static void wheel(uint16_t *fb, float x, float y, float r, float turn, int face, uint16_t a, uint16_t b, uint16_t c) {      /* a windmill: seven bent sails */
    for (int pass = 0; pass < 2; pass++) for (int q = 0; q < 7; q++) { const float w = turn + q * .8976f, l = r * (q & 1 ? .8f : 1) * (pass ? .74f : 1), h = pass ? .5f : .72f; const float X = x + cosf(w) * l * face, Y = y + sinf(w) * l, U = x + cosf(w + h) * l * .62f * face, V = y + sinf(w + h) * l * .62f; tri(fb, x, y, X, Y, U, V, pass ? q & 1 ? c : b : a); }
    star(fb, x, y, r * .16f, r * .24f, 7, turn, a);
}
static void fx_draw(uint16_t *fb, bool front) {
    for (int i = 0; i < 12; i++) { Fx *e = &s_fx[i]; if (!e->on || (e->kind == FX_ARC || e->kind == FX_DUST || e->kind == FX_RUSH) == front) continue;
        const float x = fk_sx(&s_cam, e->x * FK_ONE), y = fk_sy(&s_cam, e->y * FK_ONE, FLOOR), t = e->t; s_k = fk_zoom(&s_cam) / 256.f; s_kx = x; s_ky = y;
        if (e->kind == FX_HIT) { const float k = .55f + .3f * e->power, z = t < 3 ? .7f + t * .15f : 1.15f - (t - 3) * .11f, turn = e->x * .7f + e->power; if (z <= 0) continue; const Theme *h = &THEME[e->who]; const uint16_t out = e->var ? h->light == LIGHT_RINGS ? RGB(214, 112, 20) : RGB(224, 60, 90) : h->hit[0];
            if (h->light == LIGHT_CUTS) { static const float D[3] = { -.62f, .5f, 1.5f }; const int n = e->power ? 3 : 2; for (int pass = 0; pass < 3; pass++) for (int q = 0; q < n; q++) { const float a = D[q] + ((e->x + e->y) & 3) * .09f, l = (q == 2 ? 20 : q ? 30 : 40) * k * z * (1 - pass * .14f), c = cosf(a) * e->face * l, u = sinf(a) * l; cut(fb, x - c, y - u, x + c, y + u, (4.4f - pass * 1.5f) * (z > 1 ? 1 : z) + e->power * .6f, pass == 0 ? out : pass == 1 ? h->hit[1] : WHITE); }
                for (int q = 0; q < 6; q++) { const float a = turn + q * 1.05f, d = (10 + t * 3.6f) * k, l = (8 - t * .6f) * k; if (l > 0) cut(fb, x + cosf(a) * d, y + sinf(a) * d, x + cosf(a) * (d + l), y + sinf(a) * (d + l), 1.4f, q & 1 ? WHITE : h->hit[1]); } continue; }
            if (h->light == LIGHT_SHARDS) {      /* broken ice: long and short splinters of unequal breadth round a hard corner, and pieces that fly off */
                static const uint8_t LONG[8] = { 34, 16, 27, 13, 36, 18, 24, 15 }; const uint16_t in[3] = { out, h->hit[1], WHITE }; for (int pass = 0; pass < 3; pass++) for (int q = 0; q < 8; q++) { const float a = q * .785f + ((q * 5 + e->x) & 3) * .14f - .2f, l = LONG[q] * k * z * (1 - pass * .27f), w = (q & 1 ? 5.6f : 7.6f) * k * z * (1 - pass * .3f), c = cosf(a) * e->face, u = sinf(a); tri(fb, x + c * l, y + u * l, x - u * w - c * 3, y + c * w - u * 3, x + u * w - c * 3, y - c * w - u * 3, in[pass]); }
                for (int q = 0; q < 6; q++) { const float a = turn + q * 1.1f, d = (14 + t * 3.2f) * k, l = (7 - t * .5f) * k, c = cosf(a), u = sinf(a); if (l > 0) { tri(fb, x + c * d, y + u * d, x + c * (d + l) - u * l * .5f, y + u * (d + l) + c * l * .5f, x + c * (d + l * .4f) + u * l * .6f, y + u * (d + l * .4f) - c * l * .6f, q & 1 ? h->hit[1] : WHITE); } } continue; }
            if (h->light == LIGHT_RINGS) {      /* a string is struck: round rings of sound that spread, and a long spindle of light */
                for (int q = 0; q < 2; q++) { const float r = (7 + (t - q * 3) * 3.1f) * k, w = (5.4f - (t - q * 3) * .42f) * k; if (t < q * 3 || w <= .8f) continue; for (int pass = 0; pass < 2; pass++) { const float o = pass ? 0 : 1.4f; const uint16_t v = !pass ? out : q ? h->hit[2] : h->hit[1]; float px = 0, py = 0, qx = 0, qy = 0; for (int i = 0; i <= 18; i++) { const float a = i * .34907f, c = cosf(a), u = sinf(a), X = x + c * (r + w * .5f + o), Y = y + u * (r + w * .5f + o), I = x + c * (r - w * .5f - o), J = y + u * (r - w * .5f - o); if (i) { tri(fb, px, py, X, Y, I, J, v); tri(fb, px, py, I, J, qx, qy, v); } px = X; py = Y; qx = I; qy = J; } } }
                const float l = 30 * k * z; for (int pass = 0; pass < 3; pass++) { const float m = l * (1 - pass * .2f), w = (5.2f - pass * 1.6f) * k * z; const uint16_t v = pass == 0 ? out : pass == 1 ? h->hit[1] : WHITE; cut(fb, x - m, y + m * .2f * e->face, x + m, y - m * .2f * e->face, w, v); cut(fb, x - m * .1f, y - m * .62f, x + m * .1f, y + m * .62f, w, v); } continue; }
            if (h->light == LIGHT_WHEEL) { wheel(fb, x, y, 27 * k * z, turn + t * .16f, e->face, out, h->hit[1], h->hit[2]); for (int q = 0; q < 6; q++) { const float a = turn + q * 1.05f, d = (16 + t * 3.4f) * k, l = 2.6f * k; if (t > 2) { const float c = x + cosf(a) * d, u = y + sinf(a) * d + t * t * .05f; tri(fb, c - l, u - l, c + l, u - l * .4f, c, u + l, q % 3 == 0 ? out : q % 3 == 1 ? h->hit[1] : WHITE); } } continue; }      /* a paper windmill and confetti */
            star(fb, x, y, 9 * k * z, 25 * k * z, 9, turn, out); star(fb, x, y, 6 * k * z, 17 * k * z, 9, turn, h->hit[1]); if (t < 7) star(fb, x, y, 4 * k * z, 9 * k * z, 9, turn, WHITE);
            for (int q = 0; q < 7; q++) { const float a = turn + q * .9f, d = (12 + t * 3.4f) * k, l = (9 - t * .7f) * k; if (l > 0) tri(fb, x + cosf(a) * d, y + sinf(a) * d, x + cosf(a) * (d + l), y + sinf(a) * (d + l), x + cosf(a + .12f) * d, y + sinf(a + .12f) * d, h->hit[2]); } }
        else if (e->kind == FX_GUARD) { const float r = 9 + t * 1.6f; if (t < 9) { crescent(fb, x - e->face * 8, y, r, r + 5 - t * .5f, -75, 0, -e->face, RGB(120, 210, 255)); crescent(fb, x - e->face * 8, y, r, r + 5 - t * .5f, 75, 0, -e->face, RGB(220, 246, 255)); } }
        else if (e->kind == FX_RING) { const float r = 8 + t * 4; for (int q = 0; q < 2; q++) for (int h = 0; h < 4; h++) crescent(fb, x, y, r - q * 9, r - q * 9 + fmaxf(5 - t * .35f, 1), h * 90, h * 90 + 92, 1, q ? RGB(255, 180, 60) : RGB(255, 240, 170)); }
        else if (e->kind == FX_CATCH) { const Theme *h = &THEME[e->who]; const float r = t < 5 ? 14 + t * 6 : 40 - (t - 5) * 2.4f; if (r > 4) wheel(fb, x, y, r, t * .3f, e->face, h->hit[0], h->hit[1], h->hit[2]); }
        else if (e->kind == FX_QUAKE) for (int q = -4; q < 5; q++) { const float h = (22 - fk_abs(q) * 4) * (t < 4 ? t / 4 : 1 - (t - 4) / 12), w = 5; if (h > 0) { tri(fb, x + q * 9 - w, y + 2, x + q * 9 + q * 2, y - h, x + q * 9 + w, y + 2, RGB(140, 84, 60)); tri(fb, x + q * 9 - w + 2, y + 2, x + q * 9 + q * 2, y - h * .7f, x + q * 9 + 1, y + 2, RGB(220, 160, 110)); } }
        else if (e->kind == FX_ARC) { if (t > 8) continue; static const int16_t A[3][2] = { { -150, 5 }, { -100, 75 }, { 130, -35 } }; const float a1 = A[e->var][1], a0 = A[e->var][0] + (a1 - A[e->var][0]) * t / 9, r = 34, th = 15 - t * 1.4f; crescent(fb, x - e->face * 14, y + 2, r - th, r + 3, a0, a1, e->face, RGB(255, 190, 90)); crescent(fb, x - e->face * 14, y + 2, r - th * .6f, r, a0, a1, e->face, RGB(255, 240, 190)); }
        else if (e->kind == FX_RUSH) { if (t < 12) for (int q = 0; q < 5; q++) { const float l = 34 - t * 2.6f, yy = y - 16 + q * 8 + (q & 1) * 2; tri(fb, x - e->face * (4 + q % 2 * 6), yy - 1.5f, x - e->face * (4 + l + q % 2 * 6), yy, x - e->face * (4 + q % 2 * 6), yy + 1.5f, RGB(200, 244, 255)); } }
        else for (int q = 0; q < 5; q++) { const float d = (q - 2) * (2 + t * .8f), r = (3.4f - t * .22f) * (1 - fk_abs(q - 2) * .15f); if (r > .4f) star(fb, x + d - e->face * t * .4f, y - r - t * .3f, r * .8f, r, 6, q, RGB(226, 214, 196)); }
    }
    s_k = 1;
}
static void fx_step(void) { static const uint8_t L[] = { 13, 9, 9, 13, 11, 16, 12, 18 }; for (int i = 0; i < 12; i++) if (s_fx[i].on && ++s_fx[i].t >= L[s_fx[i].kind]) s_fx[i].on = 0; }
/* what the rules report becomes light and sound */
static void news(const FkFight *g) {
    for (int i = 0; i < g->nev; i++) { const FkEvent *e = &g->ev[i]; const int face = g->f[e->who & 1].face; s_fxwho = g->f[e->who & 1].who;
        switch (e->what) {
        case FK_EV_HIT: s_near[0] = e->x; s_near[1] = e->y; fx(FX_HIT, e->x + (fk_move(&g->f[e->who]) && fk_move(&g->f[e->who])->kind == FK_SUPER && !e->power ? (g->t * 37 % 23) - 11 : 0), e->y + (e->power ? 0 : (g->t * 53 % 19) - 9), face, e->power, e->n); s_flash[!e->who] = 2; if (e->power > 1) s_front = 30; if (e->power > 1 && fk_move(&g->f[e->who]) && fk_move(&g->f[e->who])->kind == FK_SUPER) { s_burst = 34; s_burstof = g->f[e->who].who; for (int q = -2; q < 3; q++) fx(FX_DUST, (s_cam.x >> 8) + q * 26, 0, q < 0 ? -1 : 1, 0, 0); } s_shake = fmaxf(s_shake, e->power * 2.2f); s_hits[e->who] = g->f[!e->who].combo; s_hitst[e->who] = 70; if (e->n) s_counter[e->who] = 50; sfx(e->power ? SX_HEAVY : SX_HIT, e->power ? 1 : .8f); if (e->power > 1) mote->rumble(.7f, 160); else if (e->power) mote->rumble(.4f, 60); break;
        case FK_EV_GUARD: fx(FX_GUARD, e->x, e->y, face, 0, 0); sfx(SX_GUARD, .8f); break;
        case FK_EV_SOUND: { static const uint8_t S[SOUNDS] = { [SOUND_SWING] = SX_SWING, [SOUND_SWING_BIG] = SX_SWING_BIG, [SOUND_WIND] = SX_WIND, [SOUND_SUPER] = SX_SUPER, [SOUND_QUAKE] = SX_QUAKE, [SOUND_BELL] = SX_BELL, [SOUND_CUT] = SX_CUT, [SOUND_CUT_BIG] = SX_CUT_BIG, [SOUND_CHAIN] = SX_CHAIN, [SOUND_STEEL] = SX_STEEL, [SOUND_NOTE] = SX_NOTE, [SOUND_STRING] = SX_STRING, [SOUND_WHIP] = SX_WHIP, [SOUND_DRILL] = SX_DRILL, [SOUND_TWANG] = SX_TWANG, [SOUND_TADA] = SX_TADA }; sfx(S[e->n], 1); if (e->n == SOUND_QUAKE) { s_shake = 5; mote->rumble(.6f, 140); } break; }
        case FK_EV_EFFECT: if (e->n == EFFECT_RING) fx(FX_RING, e->x, e->y, face, 0, 0); else if (e->n == EFFECT_QUAKE) fx(FX_QUAKE, e->x, 0, face, 0, 0); else if (e->n == EFFECT_RUSH) fx(FX_RUSH, e->x, e->y, face, 0, 0); else fx(FX_ARC, e->x, e->y, face, 0, 0); break;
        case FK_EV_LAND: fx(FX_DUST, e->x, 0, 1, 0, 0); if (e->n == FK_FLYING) sfx(SX_FALL, .9f); else sfx(SX_STEP, .7f); break;
        case FK_EV_WALL: s_shake = 5; sfx(SX_WALL, 1); fx(FX_HIT, e->x, e->y, 1, 1, 0); break;
        case FK_EV_DASH: fx(e->y < 0 ? FX_RUSH : FX_DUST, e->x, e->y < 0 ? e->y - 36 : 0, face, 0, 0); sfx(SX_WIND, .5f); break;
        case FK_EV_JUMP: fx(FX_DUST, e->x, e->y, 1, 0, 0); sfx(SX_STEP, .5f); break;
        case FK_EV_CATCH: fx(FX_CATCH, (g->f[e->who].x >> 8) + face * 20, (g->f[e->who].y >> 8) - 62, face, 0, 0); s_counter[e->who] = 50; s_flash[e->who] = 3; sfx(SX_TWANG, 1); break;
        case FK_EV_ESCAPE: sfx(SX_GRAB, .8f); break;
        case FK_EV_KO: sfx(SX_KO, 1); s_shake = 9; if (g->winner < 2) { s_burst = 20; s_burstof = g->f[g->winner].who; for (int q = -2; q < 3; q++) fx(FX_DUST, (s_cam.x >> 8) + q * 26, 0, q < 0 ? -1 : 1, 0, 0); } mote->rumble(1, 300); break;
        case FK_EV_ROUND: sfx(SX_ROUND, .9f); break;
        default: break; } }
}
static void frame_both(const FkFight *g, bool now) {
    static int r[2][3]; for (int w = 0; w < 2; w++) { const FkLive *v = s_live[w]; int a = 24, b = 24, h = 76; if (v->fig && v->x1 > v->x0 && !now) { const float z = v->drawn > 0 ? 1 / v->drawn : 1; a = (int)((FK_LX - v->x0) * z); b = (int)((v->x1 - FK_LX) * z); h = (int)((FK_LY - v->y0) * z); if (g->f[w].face < 0) { const int c = a; a = b; b = c; } } for (int i = 0; i < FK_SHOTS; i++) { const FkShot *q = &g->shot[i]; if (q->on && q->owner == w && fk_char(&g->f[w])->shot[q->kind].tied) { const int d = (q->x - g->f[w].x) >> 8; if (d > 0) b = fk_most(b, d + 10); else a = fk_most(a, 10 - d); } }      /* what flies on its chain is a part of the figure */
        a = fk_clamp(a, 20, 84); b = fk_clamp(b, 20, 84); r[w][0] = now ? a : r[w][0] + fk_clamp(a - r[w][0], -1, 4); r[w][1] = now ? b : r[w][1] + fk_clamp(b - r[w][1], -1, 4); r[w][2] = now ? h : r[w][2] + fk_clamp(h - r[w][2], -2, 8); }      /* out quickly, back slowly: calm */
    fk_camera(&s_cam, g, r, FLOOR - 13, now); for (int w = 0; w < 2; w++) if (!s_live[w]->large) s_live[w]->zoom = s_picks ? 1 : fk_zoom(&s_cam) / 256.f;
}
static void view_reset(const FkFight *g) { memset(s_fx, 0, sizeof s_fx); s_live[0]->begun = s_live[1]->begun = 0; frame_both(g, true); s_shake = 0; for (int w = 0; w < 2; w++) { s_hitst[w] = s_flash[w] = s_counter[w] = 0; s_red[w] = g->f[w].hp; } }
static void big_end(void); static bool big_holds(const FkFight *g);
static void live_step(const FkFight *g) {      /* the poses of both figures move on */
    if (big_holds(g)) return;
    for (int w = 0; w < 2; w++) { int n, t; bool loop; const FkChar *c = fk_char(&g->f[w]); const FkCel *r; if (s_picks) { c = fk_cast[w ? s_picks >> 4 : (s_picks & 15) - 1]; const FkAnim *a = &c->anim[FK_A_IDLE]; r = a->cel; n = a->n; loop = true; t = g->t; } else r = fk_row(g, &g->f[w], &n, &loop, &t); if (c->figure) fk_live_step(s_live[w], c->figure, r, n, loop, t); }
}
static uint8_t s_ko;      /* how long K.O. stands there: it comes when the struck one is no longer behind it, so the last picture is free */
static void view_step(const FkFight *g) {
    live_step(g);
    if (g->phase != FK_KO) s_ko = 0; else { int top = 999; for (int w = 0; w < 2; w++) if (g->f[w].hp <= 0) top = fk_sy(&s_cam, g->f[w].y, FLOOR) + s_live[w]->y0 - FK_LY; if (s_ko || top > 48 || g->t > 36) s_ko += s_ko < 200; }
    news(g); if (g->freeze) return;
    if (s_burst) s_burst--;
    fx_step(); frame_both(g, false); s_shake *= .84f;
    for (int w = 0; w < 2; w++) { if (s_hitst[w]) s_hitst[w]--; if (s_counter[w]) s_counter[w]--; if (s_flash[w]) s_flash[w]--; if (!fk_is_stunned(&g->f[w]) && s_red[w] > g->f[w].hp) s_red[w] -= 8; if (s_red[w] < g->f[w].hp) s_red[w] = g->f[w].hp; }
}
/* ---- the town square ---- */
static uint8_t *s_piece[PIECES];
static void stage_start(void) { s_town = mote->alloc(TOWN_W * TOWN_H); fk_unpack(town_bits, town_odds, s_town, TOWN_W, TOWN_H); for (int i = 0; i < PIECES; i++) { s_piece[i] = mote->alloc((uint32_t)town_piece[i].w * town_piece[i].h); fk_unpack(town_bits + town_piece[i].at, town_odds, s_piece[i], town_piece[i].w, town_piece[i].h); } }
static void piece(uint16_t *fb, int k, int at, int y) {      /* something that stands at the back of the square. It keeps its size when the camera draws back, so its points stay clean */
    const int w = town_piece[k].w, h = town_piece[k].h, x = fk_sx(&s_cam, at * FK_ONE) - town_piece[k].ox; if (x >= 128 || x + w <= 0) return;
    for (int j = y - h < 0 ? h - y : 0; j < h && y - h + j < 128; j++) { const uint8_t *s = s_piece[k] + j * w; uint16_t *d = fb + (y - h + j) * 128 + x; for (int i = x < 0 ? -x : 0; i < w && x + i < 128; i++) if (s[i]) d[i] = town_colour[s[i]]; }
}
static FK_HOT(stage) void stage(uint16_t *fb, bool dark) {
    const float zoom = fk_zoom(&s_cam) / 256.f, cx = s_cam.x / 256.f; const int up = (int)(-(s_cam.y >> 8) * zoom), top = FLOOR - (int)(21 * zoom + .5f) + up, far = up / 2, reach = fk_rules.half + fk_rules.past - 64, l = fk_clamp(TOWN_W / 2 - 64 + (int)(cx * (TOWN_W / 2 - 64) / reach), 0, TOWN_W - 128);      /* what is far away keeps its size */
    for (int y = 0; y < 128 && y < top; y++) { const int r = fk_clamp(y - far, 0, TOWN_H - 1); const uint8_t *s = s_town + r * TOWN_W + l; uint16_t *d = fb + y * 128; for (int x = 0; x < 128; x++) d[x] = town_colour[s[x]]; }
    static const uint16_t STONE[4] = { RGB(228, 176, 136), RGB(216, 160, 124), RGB(236, 188, 148), RGB(220, 168, 132) }; const uint16_t gap = RGB(188, 128, 104); static const uint8_t ROW[5] = { 4, 9, 16, 25, 40 }; int row[5]; for (int j = 0; j < 5; j++) row[j] = (int)(ROW[j] * zoom + .5f);
    for (int y = top < 0 ? 0 : top; y < 128; y++) {      /* the floor: rows of stones that grow towards us */
        const int v = y - top; uint16_t *d = fb + y * 128; if (v < row[0]) { const uint16_t c = v < 2 ? RGB(248, 220, 176) : RGB(154, 96, 88); for (int x = 0; x < 128; x++) d[x] = c; continue; }
        int j = 0; while (j < 4 && v >= row[j + 1]) j++;
        if (v == row[j]) { for (int x = 0; x < 128; x++) d[x] = gap; continue; }
        const float w = (9 + (v / zoom - 4) * .42f) * zoom, z = w / 16.14f; float u = (-64 + cx * z) / w + (j & 1) * .5f + 64; const float k = 1 / w; int i = (int)u; float f = u - i;      /* 16.14: a stone where the fighters stand */
        uint16_t c = STONE[(i * 5 + j * 3) & 3]; for (int x = 0; x < 128; x++) { d[x] = f < k ? gap : c; f += k; if (f >= 1) { f -= 1; i++; c = STONE[(i * 5 + j * 3) & 3]; } }
    }
    static const struct { uint8_t what; int16_t at; } SET[] = { { PIECE_LAMP, -205 }, { PIECE_STALL, -150 }, { PIECE_LAMP, -80 }, { PIECE_FOUNTAIN, 0 }, { PIECE_LAMP, 80 }, { PIECE_STALL, 150 }, { PIECE_LAMP, 205 } };
    for (unsigned i = 0; i < sizeof SET / sizeof SET[0]; i++) piece(fb, SET[i].what, SET[i].at * fk_rules.half / 260, top + 3);
    piece(fb, PIECE_GATE, -fk_rules.half - 6, top + 3); piece(fb, PIECE_SHOP, fk_rules.half + 6, top + 3);      /* the two ends */
    if (dark) for (int i = 0; i < 128 * 128; i++) fb[i] = (uint16_t)((fb[i] >> 1 & 0x7BEF) - (fb[i] >> 3 & 0x18E3));
}
static void figure(uint16_t *fb, const FkFight *g, int w) {
    static uint16_t lit[2][128]; const FkFighter *f = &g->f[w]; const FkChar *c = fk_char(f); const uint16_t *col = c->colour[w == 1 && g->f[0].who == f->who];
    int x = fk_sx(&s_cam, f->x), y = fk_sy(&s_cam, f->y, FLOOR); if (f->stop && fk_is_stunned(f)) x += f->stop & 2 ? 1 : -1;
    const int zoom = fk_zoom(&s_cam); const bool ring = f->var[0] && g->f[!w].who == WHO_TOLLEN; if (s_flash[w] || (f->safe && (f->safe & 2))) { for (int i = 1; i < c->ncolour; i++) { const uint16_t v = col[i]; lit[w][i] = s_flash[w] ? c->figure ? col[(i & 3) == 3 ? i : i + 1] : WHITE : (uint16_t)((v >> 1 & 0x7BEF) + 0x7BEF); } col = lit[w]; }
    if (c->figure) fk_live_paint(fb, s_live[w], x, y, f->face, col); else fk_draw(fb, c, fk_picture(g, f), x, y, f->face, col);
    if (ring) { const int k = f->var[0] >> 3 & 3, top = c->figure ? y - (FK_LY - s_live[w]->y0) + 14 * zoom / 256 : y - 60; for (int q = -1; q < 2; q += 2) crescent(fb, x + q * 7, top, 7 + k * 2, 9 + k * 2, -40, 40, q, k & 1 ? RGB(255, 236, 160) : RGB(255, 184, 74)); }      /* he still rings */
}
/* ---- the slanted lettering ---- */
static void big_start(void) {
    int n = 0; for (int i = 0; i < LETTERS; i++) n += letter_at[i].w * letter_at[i].h;
    s_letters = mote->alloc((uint32_t)n); n = 0; for (int i = 0; i < LETTERS; i++) { fk_unpack(letter_bits + letter_at[i].at, letter_odds, s_letters + n, letter_at[i].w, letter_at[i].h); n += letter_at[i].w * letter_at[i].h; }
    s_snap = mote->alloc(128 * 128 * 2);
}
static int letter(uint16_t *fb, int k, int x, int y) {      /* gives the x behind it */
    const uint8_t *s = s_letters; for (int i = 0; i < k; i++) s += letter_at[i].w * letter_at[i].h;
    for (int j = 0; j < letter_at[k].h; j++) for (int i = 0; i < letter_at[k].w; i++, s++) if (*s && (unsigned)(x + i) < 128 && (unsigned)(y + j) < 128) fb[(y + j) * 128 + x + i] = letter_colour[*s];
    return x + letter_at[k].w;
}
static void letter_mid(uint16_t *fb, int k, int y) { letter(fb, k, 64 - letter_at[k].w / 2, y); }
static void letter_two(uint16_t *fb, int k, int q, int y) { const int w = letter_at[k].w + letter_at[q].w + 3, h = letter_at[k].h; letter(fb, q, letter(fb, k, 64 - w / 2, y) + 3, y + h - letter_at[q].h); }
static void counter(uint16_t *fb) {      /* high in the sky, in front of whoever jumps there */
    for (int w = 0; w < 2; w++) if (s_hitst[w] && s_hits[w] > 1) { const int n = s_hits[w], t = n / 10, u = n % 10, all = (t ? letter_at[t].w - 1 : 0) + letter_at[u].w + 2 + letter_at[L_HITS].w, y = 18 - (s_hitst[w] > 66 ? s_hitst[w] - 66 : 0); int x = w ? 125 - all : 3; if (t) x = letter(fb, t, x, y) - 1; x = letter(fb, u, x, y) + 2; letter(fb, L_HITS, x, y + letter_at[u].h - letter_at[L_HITS].h); }
        else if (s_counter[w]) letter(fb, L_COUNTER, w ? 125 - letter_at[L_COUNTER].w : 3, 21);
}
static void burst(uint16_t *fb, int who, int x, int y) {      /* the moment of a last blow: the town gives way to rays */
    const uint16_t a = THEME[who].ray[0], b = THEME[who].ray[1]; run(fb, 128 * 128, a);
    for (int q = 0; q < 14; q++) { const float g = q * .4488f + (s_burst >> 2) * .06f, w = q & 1 ? .13f : .19f; tri(fb, x, y, x + cosf(g - w) * 190, y + sinf(g - w) * 190, x + cosf(g + w) * 190, y + sinf(g + w) * 190, b); }
}
static float ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return 1 - (1 - t) * (1 - t) * (1 - t); }
/* ---- the large figures: drawn from their curves like the small ones, twice as large ----
 * They use the rooms of the two figures of the fight. In a super each room holds one half of the one figure, and the fight, which stands still, is a stored picture meanwhile */
static const struct { int8_t x, y; uint8_t hx, hy, cut; } BIG[] = {      /* where the feet stand in the band of the super (from the middle of the room), where the head is then, and the row that shares the work evenly between the cores */
    [WHO_SORREL] = { -12, 56, 80, 70, 68 }, [WHO_TOLLEN] = { -14, 62, 64, 56, 74 }, [WHO_CORVANE] = { 16, 76, 84, 62, 63 }, [WHO_MAREN] = { 34, 44, 84, 62, 68 }, [WHO_ARACELI] = { -44, 24, 72, 58, 65 }, [WHO_BARNABO] = { -8, 82, 64, 62, 79 } };
enum { BIG_NONE, BIG_TITLE, BIG_RESULT, BIG_SUPER };
static struct { uint8_t kind, who[2], stage, last; float t; } s_big; static uint8_t s_keep[2][sizeof(FkLive) - offsetof(FkLive, x0)];      /* stage 1: the fight is drawn once more and stored; 2: the round parts are measured; 3: there */
static void big_begin(void) { for (int i = 0; i < 2; i++) fk_large_begin(s_live[i], fk_cast[s_big.who[i]], FK_A_SUPER); s_big.stage = 2; }
static void big_end(void) {
    if (s_big.kind == BIG_SUPER) { if (s_big.stage > 1) for (int i = 0; i < 2; i++) { memcpy(&s_live[i]->x0, s_keep[i], sizeof s_keep[i]); s_live[i]->fresh = 1; } } else if (s_big.kind) for (int i = 0; i < 2; i++) memset(s_live[i], 0, sizeof(FkLive));
    s_big.kind = BIG_NONE;
}
static void big_page(int kind, int a, int b) {      /* which large figures this page wants */
    if (s_big.kind == BIG_SUPER ? kind == BIG_NONE : s_big.kind == kind && (!kind || (s_big.who[0] == a && s_big.who[1] == b))) return;
    big_end(); if (!kind) return;
    s_big.kind = (uint8_t)kind; s_big.who[0] = (uint8_t)a; s_big.who[1] = (uint8_t)b; s_big.t = 0; big_begin();
}
static bool big_super(const FkFight *g) { const FkMove *m = g->freeze ? fk_move(&g->f[g->freezer]) : 0; return m && m->kind == FK_SUPER; }
static void big_step(const FkFight *g, float steps) {      /* once a picture, before it is drawn. On the title they are drawn once and only slide in */
    if (!s_big.kind) { if (big_super(g)) { s_big.kind = BIG_SUPER; s_big.stage = 1; s_big.last = g->freeze; s_big.who[0] = s_big.who[1] = g->f[g->freezer].who; } return; }
    if (s_big.stage == 1) return;
    if (s_big.stage == 2) { s_big.stage = 3; return; }
    if (s_big.kind == BIG_SUPER) { const int w = s_big.who[0]; for (int i = 0; i < 2; i++) fk_large_step(s_live[i], fk_cast[w], FK_A_SUPER, 45 - g->freeze, 2, BIG[w].x, BIG[w].y, i ? BIG[w].cut - 2 : 14, i ? 112 : BIG[w].cut); return; }
    s_big.t += steps; for (int i = 0; i < 2; i++) { const int w = s_big.who[i], r = s_big.kind == BIG_RESULT; fk_large_step(s_live[i], fk_cast[w], FK_A_SUPER, r ? (int)s_big.t - 4 : 61, 2, r ? BIG[w].x : BIG[w].x + 31 - BIG[w].hx, BIG[w].y + (r ? 40 : 34) - BIG[w].hy, r && i ? 55 : 0, r ? i ? 91 : 57 : 76); }
}
static bool big_holds(const FkFight *g) {      /* the rooms belong to the large figures */
    if (s_big.kind == BIG_SUPER) { if (g->freeze && g->freeze <= s_big.last) s_big.last = g->freeze; else big_end(); } return s_big.kind != BIG_NONE;
}
static void big_store(const uint16_t *fb) {      /* the fight as it stands, then its rooms are free */
    if (s_big.kind != BIG_SUPER || s_big.stage != 1) return;
    memcpy(s_snap, fb, 128 * 128 * 2); for (int i = 0; i < 2; i++) memcpy(s_keep[i], &s_live[i]->x0, sizeof s_keep[i]); big_begin();
}
static void big_row(uint16_t *d, int y, int from, int to, bool flip, int slide, const uint16_t *col) {      /* one row of the figure at the row y of the room; from, to: which points of the screen may be touched */
    const FkLive *v = s_live[0]; if (s_big.kind == BIG_TITLE) v = s_live[flip]; else if (y >= (s_big.kind == BIG_SUPER ? BIG[s_big.who[0]].cut - 1 : 56)) v = s_live[1];
    if (!v->large || (unsigned)y >= FK_LH || y < v->y0 || y >= v->y1) return;
    const uint8_t *p = v->part + y * FK_LW, *c = v->col + y * FK_LW; const int o = 8 + slide; if (from < 0) from = 0; if (to > 128) to = 128;
    for (int x = from; x < to; x++) { const int i = (flip ? 127 - x : x) + o; if ((unsigned)i < FK_LW && p[i]) d[x] = col[c[i]]; }
}
static void split(uint16_t *fb, int l, int r) { for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { const int d = x * 32 + y * 5 - 2208; fb[y * 128 + x] = d < -32 ? THEME[l].ground : d > 64 ? THEME[r].ground : WHITE; } }
static void cut_in(uint16_t *fb, const FkFight *g) {      /* a super begins: a band across the picture, the large figure, the name */
    const FkFighter *f = &g->f[g->freezer]; const FkMove *m = fk_move(f); if (!m || m->kind != FK_SUPER) return;
    const int t = 50 - g->freeze, who = f->who, d = f->face > 0 ? 1 : -1; const float open = ease(t / 7.f) * (g->freeze < 7 ? g->freeze / 7.f : 1); const int half = (int)(41 * open), cy = 66; if (half < 1) return;
    const uint16_t c0 = THEME[who].band[0], c1 = THEME[who].band[1], c2 = THEME[who].band[2];
    for (int y = cy - half - 2; y < cy + half + 2; y++) for (int x = 0; x < 128; x++) { const int e = y + (x - 64) * d / 9; if (e < cy - half || e > cy + half) continue; const int j = e / 5, k = (x * d + t * 5 + j * 47) & 127; if ((unsigned)y < 128) fb[y * 128 + x] = e < cy - half + 2 || e > cy + half - 2 ? RGB(255, 255, 255) : k < 30 + (j * 13 & 15) ? (e % 5 == 2 ? c2 : c1) : c0; }
    if (s_big.kind == BIG_SUPER && s_big.stage == 3) { const int slide = (int)((1 - ease((t - 3) / 8.f)) * 110) - (t > 11 ? (t - 11) / 8 : 0) - (g->freeze < 7 ? (7 - g->freeze) * 16 : 0); const uint16_t *col = fk_cast[who]->colour[g->freezer && g->f[0].who == who];
        for (int y = cy - half - 6; y < cy + half + 8; y++) { if ((unsigned)y >= 128) continue; int l = 128, r = 0; for (int x = 0; x < 128; x++) { const int e = y + (x - 64) * d / 9; if (e >= cy - half + 2 && e <= cy + half - 2) { if (x < l) l = x; r = x + 1; } } big_row(fb + y * 128, y - 2, l, r, d < 0, slide, col); } }
    if (t > 9 && g->freeze > 5) { const int go = (int)((1 - ease((t - 9) / 7.f)) * 90); const int o = SUPER[who][0], t2 = SUPER[who][1], n = t2 ? t2 : o; if (t2) letter(fb, o, d > 0 ? 116 - letter_at[o].w + go : 12 - go, 97); letter(fb, n, d > 0 ? 125 - letter_at[n].w + go : 3 - go, t2 ? 108 : 97); }
}
static FkCam shaking(const FkFight *g) { const FkCam keep = s_cam; if (s_shake > .7f) { s_cam.y -= (int)(s_shake * FK_ONE) * ((g->t & 1) ? 1 : 0); s_cam.x += (int)(s_shake * 128) * ((g->t & 2) ? 1 : -1); } return keep; }
static uint8_t s_behind;      /* 1: the backdrop is wanted, 2: it is there */
static __attribute__((noinline, noclone)) void backdrop(uint16_t *fb, const FkFight *g) {      /* painted by the core that has finished its figure first */
    const FkCam keep = shaking(g); if (s_burst) burst(fb, s_burstof, fk_sx(&s_cam, s_near[0] * FK_ONE), fk_sy(&s_cam, s_near[1] * FK_ONE, FLOOR)); else stage(fb, g->freeze);
    for (int w = 0; w < 2; w++) { const int x = fk_sx(&s_cam, g->f[w].x), y = fk_sy(&s_cam, 0, FLOOR), r = (15 + (g->f[w].y >> 11)) * fk_zoom(&s_cam) / 256; for (int j = -2; j < 3; j++) { const int n = r - j * j * 2; for (int i = -n; i <= n; i++) if ((unsigned)(x + i) < 128 && (unsigned)(y + j) < 128) { uint16_t *p = &fb[(y + j) * 128 + x + i]; *p = (uint16_t)(*p >> 1 & 0x7BEF); } } }
    fx_draw(fb, false);      /* shadows and the light behind the fighters belong to it */
    s_cam = keep; s_behind = 2;
}
static void blade(uint16_t *fb, float ax, float ay, float bx, float by, float w, uint16_t c) { const float dx = bx - ax, dy = by - ay, l = 1 / fmaxf(sqrtf(dx * dx + dy * dy), .1f), nx = -dy * l * w, ny = dx * l * w, mx = ax + dx * .6f, my = ay + dy * .6f; tri(fb, ax, ay, mx + nx, my + ny, mx - nx, my - ny, c); tri(fb, bx, by, mx + nx, my + ny, mx - nx, my - ny, c); }
static void claw(uint16_t *fb, float ax, float ay, float x, float y, float turn, float open, int face, bool second) {      /* Maren's claw on its chain, as it flies: a, the cuff; x y, the joint */
    const float dx = x - ax, dy = y - ay, l = sqrtf(dx * dx + dy * dy), keep = s_k; const int n = (int)(l / 5); s_k = 1; for (int i = 0; i < n; i++) { const float u = (i + .5f) / fmaxf(n, 1), sag = sinf(u * 3.14f) * 2.5f, cx = ax + dx * u, cy = ay + dy * u + sag; if (i & 1) cut(fb, cx - 3, cy, cx + 3, cy, 1.4f, RGB(120, 130, 178)); else { cut(fb, cx - 4.4f, cy, cx + 4.4f, cy, 3.2f, RGB(74, 82, 128)); cut(fb, cx - 3.4f, cy, cx + 3.4f, cy, 2.2f, RGB(222, 226, 244)); dot(fb, (int)cx, (int)cy, RGB(74, 82, 128)); } }
    s_k = keep;
    static const uint16_t C1[2][3] = { { RGB(88, 102, 142), RGB(54, 62, 104), RGB(236, 232, 236) }, { RGB(124, 140, 180), RGB(184, 204, 224), WHITE } }, C2[2][3] = { { RGB(148, 64, 62), RGB(100, 40, 52), RGB(236, 232, 236) }, { RGB(192, 80, 68), RGB(240, 156, 128), WHITE } }; const uint16_t (*const C)[3] = second ? C2 : C1;      /* lower jaw, upper jaw: plate, back, teeth */
    static const int8_t Q[6][2] = { { 1, 1 }, { 12, 3 }, { 36, 3 }, { 36, 9 }, { 26, 20 }, { 12, 20 } }, B[6][2] = { { 2, 11 }, { 12, 20 }, { 26, 20 }, { 36, 9 }, { 24, 15 }, { 13, 15 } };
    for (int j = 0; j < 2; j++) { const int s = j ? -1 : 1; const float a = (turn + s * open) * .0174533f, c = cosf(a) * .86f, u = sinf(a) * .86f; float px[6], py[6], bx[6], by[6];
        #define AT(X, Y, ox, oy) do { const float p_ = (X) - 3, q_ = ((Y) - 3) * s; ox = x + (p_ * c - q_ * u) * face; oy = y + p_ * u + q_ * c; } while (0)
        for (int i = 0; i < 3; i++) { float ex, ey, fx_, fy_, gx, gy; const float t = 16.5f + i * 6.6f; AT(t - 2.4f, 4, ex, ey); AT(t, -6, fx_, fy_); AT(t + 2.4f, 4, gx, gy); tri(fb, ex, ey, fx_, fy_, gx, gy, C[j][2]); }
        for (int i = 0; i < 6; i++) { AT(Q[i][0], Q[i][1], px[i], py[i]); AT(B[i][0], B[i][1], bx[i], by[i]); }
        for (int i = 1; i < 5; i++) tri(fb, px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], C[j][0]);
        tri(fb, bx[0], by[0], bx[1], by[1], bx[5], by[5], C[j][1]); tri(fb, bx[1], by[1], bx[2], by[2], bx[5], by[5], C[j][1]); tri(fb, bx[2], by[2], bx[4], by[4], bx[5], by[5], C[j][1]); tri(fb, bx[2], by[2], bx[3], by[3], bx[4], by[4], C[j][1]);
        for (int i = 0; i < 3; i++) { float ex, ey, fx_, fy_, gx, gy, hx, hy; const float t = 13 + i * 6.4f; AT(t, 6, ex, ey); AT(t + 3.4f, 6, fx_, fy_); AT(t + 5.8f, 10.8f, gx, gy); AT(t + 2.4f, 10.8f, hx, hy); tri(fb, ex, ey, fx_, fy_, gx, gy, j ? RGB(255, 206, 74) : RGB(214, 148, 36)); tri(fb, ex, ey, gx, gy, hx, hy, j ? RGB(255, 206, 74) : RGB(214, 148, 36)); }
        #undef AT
    }
    star(fb, x, y, 6, 7, 6, 0, RGB(46, 48, 96)); star(fb, x, y, 3, 3.6f, 6, 0, RGB(255, 206, 74));
}
static void quill(uint16_t *fb, float x, float y, float turn, int face, bool home) {      /* a feather of his coat that spins, with the light it leaves behind */
    for (int i = 0; i < 2; i++) { crescent(fb, x, y, 8, 13, -turn + 180 * i - 100, -turn + 180 * i - 8, face, home ? RGB(255, 206, 190) : RGB(255, 236, 160)); }
    const float a = turn * .0174533f, c = cosf(a) * face, s = sinf(a); blade(fb, x - c * 13, y - s * 13, x + c * 13, y + s * 13, 4.6f, RGB(31, 28, 82)); blade(fb, x - c * 11, y - s * 11, x + c * 6, y + s * 6, 3.2f, RGB(85, 96, 180)); blade(fb, x + c * 2, y + s * 2, x + c * 12, y + s * 12, 3, RGB(236, 232, 236));
}
/* the note she leaves in the air: gold and violet, on five short lines that swing; it grows out of nothing and grows pale before it goes */
static void note(uint16_t *fb, float x, float y, int t, int life) {
    const float z = t < 8 ? .3f + t * .1f : t < 11 ? 1.2f - (t - 8) * .07f : 1, up = sinf(t * .09f) * 1.6f; const bool pale = life - t < 40 && (t >> 2 & 1); y += up;
    for (int q = -2; q < 3; q++) for (int i = -4; i < 4; i++) { const float a = sinf(t * .16f + q * .8f + i * .7f) * 1.5f, b = sinf(t * .16f + q * .8f + (i + 1) * .7f) * 1.5f, X = x + i * 5 * z, Y = y + q * 5 * z; tri(fb, X, Y + a - .85f, X + 5 * z, Y + b - .85f, X + 5 * z, Y + b + .85f, RGB(216, 156, 240)); tri(fb, X, Y + a - .85f, X, Y + a + .85f, X + 5 * z, Y + b + .85f, RGB(216, 156, 240)); }
    for (int pass = 0; pass < 3; pass++) { const float g = pass == 0 ? 1.5f : 0; const uint16_t c = pass == 0 ? RGB(74, 32, 112) : pass == 1 ? pale ? RGB(240, 214, 180) : RGB(255, 190, 60) : RGB(255, 240, 170);
        if (pass < 2) { cut(fb, x + 5 * z, y + (8 + g * 2) * z, x + 5 * z, y - (24 + g * 2) * z, (1.7f + g) * z, c); tri(fb, x + (5 - g) * z, y - (13 + g) * z, x + (14 + g) * z, y - (2 - g) * z, x + (5 - g) * z, y - (6 - g) * z, c); star(fb, x, y + 6 * z, (5.4f + g) * z, (6.4f + g) * z, 7, .3f, c); }
        else star(fb, x - 1.6f * z, y + 4.4f * z, 1.6f * z, 2.2f * z, 6, 0, c); }
}
static void fight_draw(uint16_t *fb, const FkFight *g) {
    if (s_behind != 2) backdrop(fb, g);
    s_behind = 0; const FkCam keep = shaking(g);
    if (s_front) s_front--; const int first = s_burst || s_front ? fk_is_stunned(&g->f[0]) : g->f[0].state == FK_ATTACK;      /* the one who strikes in front; at the biggest blows the one who is struck */ figure(fb, g, first); figure(fb, g, !first);
    int out = 0; for (int i = 0; i < FK_SHOTS; i++) if (g->shot[i].on) { const FkShot *s = &g->shot[i]; const int x = fk_sx(&s_cam, s->x), y = fk_sy(&s_cam, s->y, FLOOR); const int who = g->f[s->owner].who; const float p = (s->t & 7) * .3f; s_k = fk_zoom(&s_cam) / 256.f; s_kx = x; s_ky = y;
        if (who == WHO_MAREN) { out |= 1 << s->owner; const FkLive *v = s_live[s->owner]; const float z = v->drawn; const FkFighter *o = &g->f[s->owner]; const bool has = !s->left; claw(fb, fk_sx(&s_cam, o->x) + v->now.v[12] * z * o->face, fk_sy(&s_cam, o->y, FLOOR) + v->now.v[13] * z, x - (has ? s->face * 13 * s_k : 0), y, 0, has ? 14 : s->vx * s->face < 0 ? 8 : s->t < 3 ? 12 + s->t * 7 : 32, s->face, s->owner && g->f[0].who == who); }
        else if (who == WHO_CORVANE) quill(fb, x, y, s->t * 24, s->face, s->vx * s->face < 0);
        else if (who == WHO_ARACELI) note(fb, x, y, s->t, fk_char(&g->f[s->owner])->shot[s->kind].life);
        else if (who == WHO_TOLLEN) for (int q = 0; q < 3; q++) crescent(fb, x - s->face * 8, y, 14 + q * 5 + p, 17 + q * 5 + p, -70, 0, s->face, q & 1 ? RGB(255, 190, 70) : RGB(255, 236, 160)), crescent(fb, x - s->face * 8, y, 14 + q * 5 + p, 17 + q * 5 + p, 70, 0, s->face, q & 1 ? RGB(255, 190, 70) : RGB(255, 236, 160));
        else { crescent(fb, x, y, 2, 12, 200 - s->t * 24, 20 - s->t * 24, s->face, RGB(120, 226, 220)); crescent(fb, x, y, 4, 9, 20 - s->t * 24, -160 - s->t * 24, s->face, WHITE); } }
    for (int w = 0; w < 2; w++) { const FkLive *v = s_live[w]; const FkFighter *o = &g->f[w]; if (o->who != WHO_MAREN || !(v->now.flags & 2) || out >> w & 1) continue;      /* the claw is home, but the pose still has none: it sits on her hand */
        const float z = v->drawn, x = fk_sx(&s_cam, o->x) + v->now.v[12] * z * o->face, y = fk_sy(&s_cam, o->y, FLOOR) + v->now.v[13] * z; s_k = fk_zoom(&s_cam) / 256.f; s_kx = x; s_ky = y; claw(fb, x, y, x + 8 * o->face, y, 0, 8, o->face, w && g->f[0].who == o->who); }
    s_k = 1; fx_draw(fb, true); s_cam = keep; if (!s_burst && !g->freeze && g->phase != FK_KO && !g->train) counter(fb);
}
/* ---- bars ---- */
static void bar(uint16_t *fb, int side, int v, int red, int all, int wins) {
    const int full = v * 49 / all + (v > 0 && v * 49 < all), lost = red * 49 / all;
    for (int j = -1; j < 7; j++) { const int o = j < 0 ? 0 : (j + 1) / 2; for (int i = 2; i < 53; i++) { const int x = side ? 127 - i - o : i + o, u = 51 - i; const bool edge = j < 0 || j == 6 || i == 2 || i == 52; dot(fb, x, 4 + j, edge ? RGB(255, 246, 224) : u < full ? (j < 2 ? RGB(255, 200, 90) : RGB(255, 138, 74)) : u < lost ? RGB(214, 60, 78) : INK); } }
    for (int i = 0; i < fk_rules.rounds; i++) { const int x = side ? 74 + i * 7 : 49 - i * 7; for (int q = 0; q < 5; q++) for (int p = 0; p < 5; p++) { const int d = fk_abs(p - 2) + fk_abs(q - 2); if (d < 3) dot(fb, x + p, 13 + q, d == 2 ? INK : i < wins ? RGB(255, 224, 100) : RGB(80, 104, 138)); } }
}
static void clock_face(uint16_t *fb) { for (int y = -9; y < 10; y++) for (int x = -9; x < 9; x++) if ((x + .5f) * (x + .5f) + y * y < 82) dot(fb, 64 + x, 9 + y, INK); }
static void meter(uint16_t *fb, int side, int v) {
    for (int k = 0; k < 3; k++) for (int j = -1; j < 5; j++) for (int i = 0; i < 11; i++) { const int u = 3 + k * 11 + i + (4 - j) / 2, x = side ? 127 - u : u; const bool edge = j < 0 || j == 4 || i == 0 || i == 10; dot(fb, x, 121 + j, edge ? INK : k * 100 + i * 10 <= v && v ? (v >= (k + 1) * 100 ? (j < 1 ? RGB(140, 240, 208) : RGB(39, 196, 180)) : RGB(58, 140, 160)) : RGB(80, 104, 138)); }
}
static char *number(char *b, int v) { char t[8]; int n = 0; if (v < 0) { *b++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *b++ = t[--n]; *b = 0; return b; }
static void hud(uint16_t *fb, const FkFight *g) {
    char t[24]; for (int w = 0; w < 2; w++) { bar(fb, w, g->f[w].hp > 0 ? g->f[w].hp : 0, (int)s_red[w], fk_char(&g->f[w])->health, g->f[w].wins); meter(fb, w, g->f[w].meter); }
    clock_face(fb); if (g->train) strcpy(t, "--"); else number(t, (g->clock + 59) / 60);
    word(fb, MOTE_FONT_MED, t, 64 - wide(MOTE_FONT_MED, t) / 2, 4, WHITE);
    if (g->phase == FK_INTRO) { if (g->t < 62) letter_two(fb, L_ROUND, L_0 + g->round % 10, 24); else letter_mid(fb, L_FIGHT, 24); }
    if (g->phase == FK_KO) { const int n = L_NAME + g->f[g->winner & 1].who; if (g->t < 80) { if (s_ko) letter_mid(fb, g->f[0].hp > 0 && g->f[1].hp > 0 ? L_TIME : L_KO, 22 - (s_ko < 7 ? 7 - s_ko : 0)); } else if (g->winner == 2) letter_mid(fb, L_DRAW, 24); else letter_two(fb, n, L_WINS, 24); }
}
