/* The close view of any spot, painted as the green is. Beyond the green there is no room for a finished picture, so a square of it follows the camera:
 * LKN x LKN tiles, first filled with the course as seen from afar and then painted one after the other from the middle of the screen outwards.
 * s_lk: dots to a yard, 3 for a look at the target, 2 for a pitch, 0 when the course is shown as always. The camera then counts in dots of that size from the corner of the course. */
#define LKT 18
#define LKN 9
#define LKW (LKT * LKN)
#define LKR (LKT + 48)
static uint8_t s_lkdone[LKN][LKN];      /* s_lkx, s_lky: its corner, in its dots */
#define LKMAP (s_work + 16384)
static void lk_shadows(uint8_t *map, int S, int ax, int ay) {      /* as shadows(), on one tile only */
    const Light *l = &LIGHT[s_light]; const float kx = l->sx * l->len / 14.0f, ky = l->sy * l->len / 14.0f + .12f; const int m = S == 2 ? 3 : 2;
    for (int i = 0; i < s_ntree; i++) { const Tree *t = &s_tree[i]; const Leafpic *f = leaves(t, 1); if (!f->px) continue; const int h = f->h * 2 / m, w = f->w * 2 / m, fx = t->x * S - ax, fy = t->y * S - ay, dn = (int)(h * ky) + 1; if (PLANT[t->kind].far.h <= 9 || fy >= LKT + 20 || fy + dn < -20 || fx < -80 * S || fx > LKT + 80 * S) continue;
        for (int v = fy < 0 ? -fy : 0; v <= dn && fy + v < LKT; v++) { const float up = v / ky; const int r = h - 1 - (int)up; if (r < 0) break; const int ox = fx - w / 2 + (int)(up * kx); if (ox >= LKT || ox + w <= 0) continue; int ea, eb; const uint8_t *px = leafrow(f, r * m >> 1, &ea, &eb);
            for (int x = ox < 0 ? -ox : 0; x < w && ox + x < LKT; x++) { int q = x * m >> 1; if (t->flip & 1) q = f->w - 1 - q; if (q >= ea * 2 && q < eb * 2 && px[q >> 1] >> ((q & 1) * 4) & 15) shade_dot(&map[(fy + v) * LKW + ox + x]); } }
        const int rx = w / 4, ry = w / 9 + 1; for (int v = -ry; v <= ry; v++) for (int u = -rx; u <= rx; u++) if (u * u * ry * ry + v * v * rx * rx < rx * rx * ry * ry && (unsigned)(fx + u) < LKT && (unsigned)(fy + v) < LKT) shade_dot(&map[(fy + v) * LKW + fx + u]); }
}
static NOINL void lk_tile(int tx, int ty) {
    const int S = s_lk, ax = s_lkx + tx * LKT, ay = s_lky + ty * LKT, rows = H->rows * 8; uint8_t *out = LKMAP + ty * LKT * LKW + tx * LKT; s_lkdone[ty][tx] = 1;
    { const int gx = ax - H->cx * 3, gy = ay - H->cy * 3; if (S == 3 && gx >= 0 && gy >= 0 && gx + LKT <= CLOSE && gy + LKT <= CLOSE) { for (int j = 0; j < LKT; j++) memcpy(out + j * LKW, s_close + (gy + j) * CLOSE + gx, LKT); return; } }      /* by the green the finished picture is there */
    uint8_t *K = s_work, *D = K + LKR * LKR, *Q = D + LKR * LKR, *G = Q + LKR * LKR; const int X0 = ax - 24, Y0 = ay - 24, u0 = (X0 + 24 * S) / S - 24, v0 = (Y0 + 24 * S) / S - 24, n = LKR / S + 4;
    for (int j = 0; j < n; j++) { const uint8_t *m = s_map + CLAMP(v0 - 1 + j, 0, rows - 1) * 256; for (int i = 0; i < n; i++) { const int q = m[CLAMP(u0 - 1 + i, 0, 255)]; G[j * n + i] = q < SL_WATER ? WATER : (q & 0xF0) == SLOT[SAND] ? SAND : s_kind[q]; } }      /* frozen or dried up by a card, it is still painted as water: only its colours change */
    /* a yard is 2 or 3 dots wide: each takes the ground that weighs most among the nine yards round it, which makes the edges round */
    static const uint8_t W[2][3][3] = { { { 18, 44, 2 }, { 2, 44, 18 } }, { { 22, 41, 1 }, { 8, 48, 8 }, { 1, 41, 22 } } };
    for (int r = 0; r < LKR; r++) { const int Y = Y0 + r, v = (Y + 24 * S) / S - 24, b = Y - v * S; for (int c = 0; c < LKR;) { const int X = X0 + c, u = (X + 24 * S) / S - 24; int a = X - u * S; const uint8_t *g = G + (v - v0 + 1) * n + u - u0 + 1; const int k = g[0], same = g[-1] == k && g[1] == k && g[-n] == k && g[n] == k && g[-n - 1] == k && g[-n + 1] == k && g[n - 1] == k && g[n + 1] == k;
        for (; a < S && c < LKR; a++, c++) { int best = k; if (!same) { uint16_t sum[16] = { 0 }; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) sum[g[(j - 1) * n + i - 1]] += W[S - 2][b][j] * W[S - 2][a][i]; for (int i = 0; i < 13; i++) if (sum[i] > sum[best]) best = i; } K[r * LKR + c] = (uint8_t)best; } } }
    memset(D, 75, LKR * LKR); memcpy(Q, K, LKR * LKR); const int w = LKR;
    #define NB(c, j, s) if (c) { if (K[j] != k) { if (d > 2) { d = 2; q = K[j]; } } else if (D[j] + s < d) { d = D[j] + s; q = Q[j]; } }
    for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) { int i = y * w + x, k = K[i], d = 75, q = k; NB(x > 0, i - 1, 3) NB(y > 0, i - w, 3) NB(x > 0 && y > 0, i - w - 1, 4) NB(x < w - 1 && y > 0, i - w + 1, 4) D[i] = d; Q[i] = q; }
    for (int y = w - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) { int i = y * w + x, k = K[i], d = D[i], q = Q[i]; NB(x < w - 1, i + 1, 3) NB(y < w - 1, i + w, 3) NB(x < w - 1 && y < w - 1, i + w + 1, 4) NB(x > 0 && y < w - 1, i + w - 1, 4) D[i] = d; Q[i] = q; }
    #undef NB
    for (int y = 0; y < LKT; y++) for (int x = 0; x < LKT; x++) { const int i = (y + 24) * w + x + 24, k = K[i], c = D[i]; float gx = 0, gy = 0; if (c < 40 || k == SAND) {
        #undef AT
        #define AT(j) (K[j] == k ? D[j] : -D[j])
        gx = AT(i + 2) - AT(i - 2); gy = AT(i + 2 * w) - AT(i - 2 * w); const float l = sqrtf(gx * gx + gy * gy); if (l > .01f) { gx /= l; gy /= l; } }
        #undef AT
        out[y * LKW + x] = (uint8_t)dot(k, Q[i], c, gx, gy, x + ax, y + ay, S); }
    if (s_style == SKYS) cliffs(out, LKW, LKT, LKT, S, ax, ay); if (STYLE[s_style].surf == 2) firelit(out, LKW, LKT, LKT, S, ax, ay); lk_shadows(out, S, ax, ay);
}
static void lk_afar(int tx, int ty) {      /* until it is painted: the course as it is seen from afar */
    const int S = s_lk; uint8_t *out = LKMAP + ty * LKT * LKW + tx * LKT; s_lkdone[ty][tx] = 0; for (int y = 0; y < LKT; y++) { const uint8_t *m = s_map + CLAMP((s_lky + ty * LKT + y) / S, 0, H->rows * 8 - 1) * 256; for (int x = 0; x < LKT; x++) out[y * LKW + x] = m[CLAMP((s_lkx + tx * LKT + x) / S, 0, 255)]; }
}
static void green_light(void) { s_near.x0 = H->cx; s_near.y0 = H->cy; s_near.per = 1 / 3.0f; relief(&s_near, 1000, s_glo, s_ghi); s_nearis = 0; }
static void lk_step(int all) {      /* once a frame, when the camera has moved */
    const int S = lk(); if (!S) { if (s_nearis && s_view.v == V_NEAR) green_light(); return; }
    int dx = s_view.ix - s_lkx, dy = s_view.iy - s_lky; const int fresh = s_lkok != S || dx < -LKW || dy < -LKW || dx > LKW * 2 || dy > LKW * 2;
    if (fresh || dx < 0 || dy < 0 || dx > LKW - 128 || dy > LKW - 128) {
        #define TO(v) (((v) - 8 + LKT) / LKT * LKT - LKT)
        const int nx = TO(s_view.ix) < 0 ? 0 : TO(s_view.ix), ny = TO(s_view.iy) < 0 ? 0 : TO(s_view.iy), a = (nx - s_lkx) / LKT, b = (ny - s_lky) / LKT; s_lkx = nx; s_lky = ny; s_lkok = (uint8_t)S;
        #undef TO
        for (int j_ = 0; j_ < LKN; j_++) for (int i_ = 0; i_ < LKN; i_++) { const int j = b < 0 ? LKN - 1 - j_ : j_, i = a < 0 ? LKN - 1 - i_ : i_, u = i + a, v = j + b; if (fresh || u < 0 || v < 0 || u >= LKN || v >= LKN || !s_lkdone[v][u]) { lk_afar(i, j); continue; } if (a || b) for (int y = 0; y < LKT; y++) memmove(LKMAP + (j * LKT + y) * LKW + i * LKT, LKMAP + (v * LKT + y) * LKW + u * LKT, LKT); s_lkdone[j][i] = 1; }
        s_near.x0 = (float)s_lkx / S; s_near.y0 = (float)s_lky / S; s_near.per = 1.0f / S; relief(&s_near, 760, s_glo, s_ghi); s_nearis = S; }
#ifdef MOTE_HOST
    if (fresh && getenv("FW_TIME")) { double a = desk_us(); for (int j = 0; j < LKN; j++) for (int i = 0; i < LKN; i++) lk_tile(i, j); double b = desk_us(); relief(&s_near, 760, s_glo, s_ghi); fprintf(stderr, "LOOK of size %d: all its tiles %.2f ms, light %.2f ms\n", S, (b - a) / 1000, (desk_us() - b) / 1000); }
    if (getenv("FW_LOAD")) all = 2;      /* as slow as a Thumby Color may be: one tile a frame */
#endif
    const uint32_t t0 = (uint32_t)mote->micros(); const float cx = (s_view.ix - s_lkx + 64) / (float)LKT - .5f, cy = (s_view.iy - s_lky + 56) / (float)LKT - .5f;
    do { int bi = -1, bj = 0; float bd = 1e9f; for (int j = 0; j < LKN; j++) for (int i = 0; i < LKN; i++) if (!s_lkdone[j][i]) { const float d = (i - cx) * (i - cx) + (j - cy) * (j - cy); if (d < bd) { bd = d; bi = i; bj = j; } } if (bi < 0) return; lk_tile(bi, bj); } while (all == 2 ? 0 : all || (uint32_t)mote->micros() - t0 < 7000);
}
