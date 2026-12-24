static int s_ylim = FH;
static inline void soft(uint16_t *fb, int x, int y, uint16_t c, int k) { if (x >= 0 && y >= 0 && x < 128 && y < s_ylim) fb[y * 128 + x] = mix(fb[y * 128 + x], c, k); }
/* a picture from a sheet of 24 x 24 frames */
enum { Q_PLAIN, Q_SHADE, Q_GHOST, Q_DIM, Q_ROCK };
static NOINL void pic(uint16_t *fb, const uint8_t *sh, const uint16_t *pal, int fr, float cx, float cy, float sc, int mode) {
    const uint8_t *s = sh + fr * 576; float inv = 1 / sc; int full = sc == 1, R = full ? 12 : (int)(12 * sc) + 1, R1 = full ? 11 : R, X = (int)floorf(cx + 0.5f), Y = (int)floorf(cy + 0.5f);
    for (int y = -R; y <= R1; y++) for (int x = -R; x <= R1; x++) { int px = X + x, py = Y + y; if (px < 0 || py < 0 || px > 127 || py >= s_ylim) continue; int u, v; if (full) { u = x + 12; v = y + 12; } else { u = (int)floorf((x + 0.5f) * inv + 12); v = (int)floorf((y + 0.5f) * inv + 12); if (u < 0 || v < 0 || u > 23 || v > 23) continue; } int i = s[v * 24 + u]; uint16_t *d = &fb[py * 128 + px];
        if (!i) { if (mode == Q_PLAIN && ((u && s[v * 24 + u - 1]) || (u < 23 && s[v * 24 + u + 1]) || (v && s[v * 24 + u - 24]) || (v < 23 && s[v * 24 + u + 24]))) *d = mix(*d, RGB(12, 12, 44), 23); continue; }
        if (mode == Q_SHADE) *d = mix(*d, RGB(12, 14, 50), 15); else if (mode == Q_GHOST) *d = mix(*d, pal[i], 13); else if (mode == Q_ROCK) { int k = LIGHT(px, py); *d = k > 2 && (pal[i] & 31) > 13 ? mix(pal[i], RGB(150, 204, 244), k * 5 / 8) : pal[i]; } else if (mode == Q_DIM) { int k = LIGHT(px, py); uint16_t c = mix(RGB(34, 32, 76), pal[i], 18); *d = k > 3 ? mix(c, RGB(120, 186, 236), k * 5 / 8) : c; } else { int k = LIGHT(px, py); *d = k > 3 ? lift(pal[i], k >> 1) : pal[i]; } }
}
/* mother of pearl: soft colours lying across the ball, pushed about by the light that crosses it */
#define PR 4.75f      /* the pearl: ten across, big enough for its colours to be seen moving */
/* the pearl lies loose on the ground: its shade, a dark line round it, then the light on it */
static NOINL void pearl(uint16_t *fb, float cx, float cy) {
    int X = (int)floorf(cx + 0.5f), Y = (int)floorf(cy + 0.5f); for (int y = -6; y <= 8; y++) for (int x = -6; x <= 7; x++) { int px = X + x, py = Y + y; if (px < 0 || py < 0 || px > 127 || py >= FH) continue; float d = (x + 0.5f) * (x + 0.5f) + (y + 0.5f) * (y + 0.5f), e = (x - 1.0f) * (x - 1.0f) + (y - 1.6f) * (y - 1.6f); if (d < (PR + 0.9f) * (PR + 0.9f)) fb[py * 128 + px] = mix(fb[py * 128 + px], RGB(18, 14, 52), 24); else if (e < (PR + 0.8f) * (PR + 0.8f)) fb[py * 128 + px] = mix(fb[py * 128 + px], RGB(12, 14, 50), 13); }
}
static NOINL void sheen(uint16_t *fb, float cx, float cy) {
    int X = (int)floorf(cx + 0.5f), Y = (int)floorf(cy + 0.5f); float glim = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) glim += LIGHT(X + i * 2, Y + j * 2); static float g; g += (glim / 25 - g) * 0.12f;
    for (int y = -5; y <= 4; y++) for (int x = -5; x <= 4; x++) { float nx = (x + 0.5f) / PR, ny = (y + 0.5f) / PR, q = nx * nx + ny * ny; if (q > 1) continue; int px = X + x, py = Y + y; if (px < 0 || py < 0 || px > 127 || py >= FH) continue;
        float nz = sqrtf(1 - q), v = clampf(0.74f + 0.34f * (-0.48f * nx - 0.62f * ny) + 0.16f * nz, 0, 1), a = nx * 1.5f + ny * 2.7f + s_time * 0.55f + g * 0.42f, m = (1 - nz * 0.5f) * 58; int l = LIGHT(px, py);
        float r = 250 * v + m * (0.15f + 0.85f * cosf(a)), G = 244 * v + m * (0.05f + 0.75f * cosf(a - 2.2f)), b = 255 * v + 14 + m * (0.25f + 0.75f * cosf(a + 2.1f)); uint16_t c = RGB((int)clampf(r, 40, 255), (int)clampf(G, 40, 255), (int)clampf(b, 60, 255));
        if (l > 2) c = mix(c, 0xFFFF, l * 4 / 5); if ((x == -3 || x == -2) && y == -3) c = 0xFFFF; if (x == -3 && y == -2) c = 0xFFFF; if (x == -2 && y == -2) c = mix(c, 0xFFFF, 14); fb[py * 128 + px] = c; }
}
static inline int way8(float a) { return (int)lroundf(a / (PI / 4) + 64) & 7; }
static const uint8_t *const CS_[5] = { N_eel, N_pike, N_parrot, N_lantern, N_mimic }; static const uint16_t *const CP_[5] = { N_eelP, N_pikeP, N_parrotP, N_lanternP, N_mimicP };
static void glow(uint16_t *fb, float cx, float cy, int r, uint16_t col, int k) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { int d = x * x + y * y; if (d < r * r) { int px = (int)cx + x, py = (int)cy + y; if (px >= 0 && py >= 0 && px < 128 && py < s_ylim) { int q = k * (r * r - d) / (r * r); fb[py * 128 + px] = mix(lift(fb[py * 128 + px], q > 16 ? 16 : q), col, q / 2); } } } }
static void crit(uint16_t *fb, int kind, int seed, float x, float y, float ang, int mode) {
    int d = way8(ang), sp = kind == C_PIKE ? 11 : kind == C_PARROT ? 7 : kind == C_EEL ? 5 : 6, f = (int)(s_time * sp + seed * 3) & 7;
    if (kind == C_TURNER && mode == Q_PLAIN) { float lx = x + sinf(ang) * 9, ly = y - cosf(ang) * 9; int p = (int)(9 + 3 * sinf(s_time * 3 + seed)); glow(fb, lx, ly, 13, RGB(214, 255, 150), p); }
    pic(fb, CS_[kind], CP_[kind], d * 8 + f, x, y, 1, mode);
}
/* the cuttlefish: light and shade in the sheet, whatever it wears underneath */
/* going home: drawn frames of the dive (look/dive.py). A pixel with 64 on it is below the lip, so the rock hides it unless it is over the hole */
static struct { const uint8_t *pic; int hx, hy; } s_dive;
static inline int in_hole(int px, int py) { int u = px - s_dive.hx + 12, v = py - s_dive.hy + 12; return u >= 0 && v >= 0 && u < 24 && v < 24 && N_hole[v * 24 + u]; }
#define GLASS_IN 6      /* how much of the see-through body shows: inside, and round the rim (of 32). Always the same: hidden or not, moving or not */
#define GLASS_RIM 12
/* the eyes: fire in a black ring, on every ground. Truly round: each pixel takes the share of ring, fire, pupil and glint that falls in it, so they turn smoothly with the head */
static void eyes(uint16_t *fb, const uint8_t *s, int X, int Y, float ang, int mode) {
    const float R = 2.5f, r = 1.85f, SEP = 3.3f, PW = 1.2f, PH = 0.62f;      /* ring, fire, how far from the middle of the head, and the pupil: a little wider than tall */
    int n[2] = { 0, 0 }, in[2] = { 0, 0 }; float ex[2] = { 0, 0 }, ey[2] = { 0, 0 }, c = cosf(ang), g = sinf(ang); for (int v = 0; v < 24; v++) for (int u = 0; u < 24; u++) { int i = s[v * 24 + u]; if ((i & 63) < 16) continue; int k = (u - 11.5f) * c + (v - 11.5f) * g > 0; n[k]++; ex[k] += u; ey[k] += v; in[k] |= i & 64; }
    for (int k = 0; k < 2; k++) if (n[k]) { ex[k] = X - 11.5f + ex[k] / n[k]; ey[k] = Y - 11.5f + ey[k] / n[k]; }
    if (!s_dive.pic && n[0] && n[1]) { float mx = (ex[0] + ex[1]) / 2, my = (ey[0] + ey[1]) / 2; for (int k = 0; k < 2; k++) { float q = k ? SEP : -SEP; ex[k] = mx + c * q; ey[k] = my + g * q; } }
    for (int k = 0; k < 2; k++) { if (n[k] < 2) continue; float z = n[k] > 6 || !s_dive.pic ? 1 : n[k] > 3 ? 0.8f : 0.6f; int x0 = (int)floorf(ex[k] - R), y0 = (int)floorf(ey[k] - R);
        for (int y = y0; y <= y0 + 7; y++) for (int x = x0; x <= x0 + 7; x++) { if (x < 0 || y < 0 || x > 127 || y >= s_ylim || (in[k] && !in_hole(x, y))) continue; int ring = 0, fire = 0, pup = 0, gl = 0;
            for (int q = 0; q < 16; q++) { float dx = (x + (q & 3) * 0.25f + 0.125f - ex[k]) / z, dy = (y + (q >> 2) * 0.25f + 0.125f - ey[k]) / z, d = dx * dx + dy * dy; if (d > R * R) continue; ring++; if (d > r * r) continue; fire++; float a = dx * c + dy * g, b = -dx * g + dy * c; if (a * a / (PW * PW) + b * b / (PH * PH) < 1) pup++; if ((dx + r * 0.42f) * (dx + r * 0.42f) + (dy + r * 0.48f) * (dy + r * 0.48f) < 0.36f) gl++; }
            if (!ring) continue; uint16_t *f = &fb[y * 128 + x]; float h = clampf(0.5f + (y + 0.5f - ey[k]) / (2 * r), 0, 1); uint16_t e = h < 0.5f ? mix(RGB(255, 84, 12), RGB(255, 160, 24), (int)(h * 64)) : mix(RGB(255, 160, 24), RGB(255, 232, 110), (int)(h * 64) - 32); uint16_t o = mix(RGB(12, 8, 30), e, fire * 2); if (pup) o = mix(o, RGB(20, 8, 24), pup * 2); if (gl) o = mix(o, 0xFFFF, gl * 2); *f = mix(*f, o, mode == Q_GHOST ? ring : ring * 2); } }
}
/* now and then rainbow rings spread from the head over the coat: s_rings is how far through (0..1), below 0 for none; only a look, no one in the sea minds it */
static float s_rings = -1;
static NOINL uint16_t rings(uint16_t c, float al, float ac) {
    float t = s_rings, r = sqrtf((al - 7) * (al - 7) + ac * ac), e = r - t * 27; if (e >= 0) return c;
    float h = (r / 9 - t * 1.2f) * 2 * PI, k = 24 * clampf(sinf(t * PI) * 1.7f, 0, 1) * clampf(-e / 2, 0, 1) * (0.55f + 0.45f * cosf(r * 1.5f - t * 22)); if (k <= 0) return c;
    uint16_t rb = RGB((int)(150 + 105 * cosf(h)), (int)(150 + 105 * cosf(h - 2.09f)), (int)(150 + 105 * cosf(h + 2.09f))); int l = (((c >> 11) * 2 + ((c >> 5) & 63) * 2 + (c & 31)) * 32) / 220;
    return mix(c, l < 16 ? mul(rb, 18 + l, 18 + l, 18 + l) : lift(rb, (l - 14) / 3), (int)k);
}
static NOINL void cuttle(uint16_t *fb, int fr, float cx, float cy, float ang, float sc, int mode) {
    const uint8_t *s = s_dive.pic ? s_dive.pic : N_cuttle + (way8(ang) * 8 + (fr & 7)) * 576; float inv = 1 / sc; int R = (int)(12 * sc) + 1, X = (int)floorf(cx + 0.5f), Y = (int)floorf(cy + 0.5f); static const uint8_t K[16] = { 0, 15, 19, 23, 27, 31, 34, 38, 42, 46, 26, 30, 34, 38, 42, 45 }; static const uint16_t E[6] = { RGB(206, 212, 232), RGB(255, 255, 255), RGB(255, 255, 255), RGB(8, 6, 24), RGB(8, 6, 24), 0 };
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { int px = X + x, py = Y + y; if (px < 0 || py < 0 || px > 127 || py >= s_ylim) continue; int u = (int)floorf((x + 0.5f) * inv + 12), v = (int)floorf((y + 0.5f) * inv + 12); if (u < 0 || v < 0 || u > 23 || v > 23) continue; int i = s[v * 24 + u]; uint16_t *d = &fb[py * 128 + px];
        if (!i) { if (mode == Q_PLAIN && (!s_dive.pic || !(((u ? s[v * 24 + u - 1] : 0) | (u < 23 ? s[v * 24 + u + 1] : 0) | (v ? s[v * 24 + u - 24] : 0) | (v < 23 ? s[v * 24 + u + 24] : 0)) & 64) || in_hole(px, py)) && ((u && s[v * 24 + u - 1]) || (u < 23 && s[v * 24 + u + 1]) || (v && s[v * 24 + u - 24]) || (v < 23 && s[v * 24 + u + 24]))) *d = s_lit ? mix(*d, 0xFFFF, s_lit) : mix(*d, RGB(255, 255, 236), 14); continue; }
        if (i & 64) { if (mode == Q_SHADE || !in_hole(px, py)) continue; i &= 63; } if (mode == Q_SHADE) { *d = mix(*d, RGB(12, 14, 50), 15); continue; } uint16_t c; if (i > 15) c = E[i - 16 > 4 ? 4 : i - 16]; else {
            float dx = (x + 0.5f) * inv, dy = (y + 0.5f) * inv; float hx = dx - sinf(ang) * 6, hy = dy + cosf(ang) * 6; int t = s_wear, edge = 0; if (s_weart < 1) { float q = sqrtf(hx * hx + hy * hy) + (hash2(px, py) & 3) * 0.8f, w = s_weart * 20; if (q > w) t = s_was; else if (q > w - 3.4f) edge = q > w - 1.7f ? 2 : 1; }
            c = t <= T_SLATE ? tile(t, px - OX, py) : RGB(236, 226, 236); int k = K[i]; k = 32 + (k - 32) * 4 / 5; c = s_tint ? mul(c, k * s_tint[0] >> 5, k * s_tint[1] >> 5, k * s_tint[2] >> 5) : mul(c, k, k, k);
            { int in = (!u || !s[v * 24 + u - 1]) || (u > 22 || !s[v * 24 + u + 1]) || (!v || !s[v * 24 + u - 24]) || (v > 22 || !s[v * 24 + u + 24]); c = mix(c, t == T_SAND ? RGB(86, 128, 190) : RGB(206, 246, 255), in ? GLASS_RIM : GLASS_IN); }      /* a glassy body stays, so you can always find yourself */ if (edge) c = mix(c, edge == 2 ? RGB(255, 255, 236) : RGB(255, 214, 160), edge == 2 ? 26 : 12);
            if (s_glow > 0) { int h = ((int)(s_time * 60) + (int)(hy * 3 + hx)) & 15; c = mix(c, h < 5 ? RGB(255, 120, 200) : h < 10 ? RGB(120, 255, 240) : 0xFFFF, (int)(s_glow * 30)); } if (s_lit) c = mix(c, here_col(), s_lit); }
        if (i <= 15 && s_rings >= 0) { float dx = (x + 0.5f) * inv, dy = (y + 0.5f) * inv, sa = sinf(ang), ca = cosf(ang); c = rings(c, dx * sa - dy * ca, dx * ca + dy * sa); }
        int q = LIGHT(px, py); if (q > 3) c = lift(c, q >> 1); *d = mode == Q_GHOST ? mix(*d, c, 13) : c; }
    if (mode != Q_SHADE && sc == 1) eyes(fb, s, X, Y, ang, mode);
}
/* the sea bed of a level: rock standing up out of it, its shadow on the ground */
static int far_open(int x, int y, int dx, int dy, int n) { for (int k = 1; k <= n; k++) { int u = x + dx * k, v = y + dy * k; if (u < 0 || v < 0 || u >= FW || v >= FH) return 0; int g = ground_at(u, v); if (g != T_WALL && g != T_DEN) return k; } return 0; }
static uint16_t rock_px(int x, int y) {
    int dn = far_open(x, y, 0, 1, 7), up = far_open(x, y, 0, -1, 3), lf = far_open(x, y, -1, 0, 3), rt = far_open(x, y, 1, 0, 3); uint16_t c;
    if (dn && dn < 7) { c = tile(6, x, y); int k = 20 + dn * 5; c = mul(c, k + 6, k + 4, k + 10); if (dn == 1) c = mix(c, RGB(8, 8, 30), 16); if (dn == 6) c = RGB(126, 116, 190); else if (dn == 5) c = mix(c, RGB(110, 100, 172), 14); if (rt == 1) c = mix(c, RGB(8, 8, 30), 12); return c; }
    c = tile(4, x, y); if (up) c = mix(c, RGB(142, 134, 208), up == 1 ? 22 : up == 2 ? 9 : 4); if (lf) c = mix(c, RGB(142, 134, 208), lf == 1 ? 18 : lf == 2 ? 8 : 3); if (rt) c = mix(c, RGB(12, 12, 38), rt == 1 ? 16 : 7); return c;
}
/* the bed: sunlight thrown about by the waves, strongest on the open floor, faint on the reef tops */
static uint8_t s_kind[NC];
static NOINL void weeds(uint16_t *fb, int c, int from, int to) {      /* one cell of weed, blade by blade, a swell going through it */
    static const uint16_t W[7] = { RGB(12, 74, 68), RGB(20, 100, 72), RGB(34, 134, 70), RGB(62, 172, 74), RGB(124, 212, 86), RGB(196, 240, 122), RGB(244, 255, 190) }; int gx = c % GW, gy = c / GW, open = gy == 0 || s_kind[c - GW] != 1; const uint8_t *tn = TINT[chap() % 12];
    for (int k = from; k < to; k++) { int h = hash2(c * 31 + k, 7), h2 = hash2(k * 17 + 3, c), x = gx * CS + OX + (h * 14 >> 8), y = gy * CS + 1 + k * 13 / 15, n = 5 + (h2 & 3) + (h2 >> 6 & 1); if (open && n > y - gy * CS + 4) n = y - gy * CS + 4; if (n < 2) continue;
        float swell = sinf(s_time * 1.5f - x * 0.075f - y * 0.05f), tip = ((h >> 3 & 7) - 3.5f) * 0.35f + 2.2f * swell + 0.6f * sinf(s_time * 3.1f + h); int br = swell > 0.55f ? 1 : 0;
        for (int j = 0; j < n; j++) { float u = (float)j / (n - 1); int px = x + (int)lroundf(tip * u * u), py = y - j, i = (int)(u * 3.6f + (h2 >> 4 & 1)) + (u > 0.5f ? br : 0); if (px < 0 || py < 0 || px > 127 || py >= FH) continue; uint16_t q = mul(W[i > 6 ? 6 : i], tn[0], tn[1], tn[2]); int l = LIGHT(px, py); fb[py * 128 + px] = l > 4 ? lift(q, l >> 1) : q; } }
}
static NOINL void bed_new(uint16_t *fb) {
    light_step(); static const uint8_t GAIN[8] = { 32, 14, 20, 24, 30, 22, 12, 20 }; int deep = dark();
    for (int c = 0; c < NC; c++) { int t = rules_ter(&L, &S, c); s_kind[c] = t == T_WEED ? 1 : t == T_SAND ? 0 : t == T_CORAL ? 2 : t == T_SLATE ? 3 : t == T_WALL || t == T_DEN ? 4 : t == T_PALE ? 5 : t == T_TRENCH ? 6 : t >= T_CUR && t < T_BUD ? 8 + t - T_CUR : 7; }
    for (int y = 0; y < FH; y++) { uint16_t *d = fb + y * 128; const uint16_t *s = s_field + y * FW; const uint8_t *w = s_kind + y / CS * GW, *l = s_ca + y % 96 * 96;
        for (int x = 0; x < FW; x++) { int t = w[x / CS]; uint16_t c = s[x]; int k = l[(x + OX) % 96]; if (t >= 8) { c = race(c, x, y, t - 8); k = 0; } else k = k * GAIN[t] >> 5; if (deep) k >>= 1; d[x + OX] = k <= 0 ? c : t == 4 ? mix(c, RGB(120, 186, 236), k * 3 / 4) : lift(c, k); }
        d[0] = d[1]; d[127] = d[126]; }
    for (int c = 0; c < NC; c++) if (s_kind[c] == 1) weeds(fb, c, 0, 16);
    /* what lives on the rocks */
    for (int c = 0; c < NC; c++) if (L.ter[c] == T_WALL) { int h = hash2(c * 7 + s_lv, 91); if (h > 66) continue; int b = c + GW < NC ? s_kind[c + GW] : 4, k = hash2(c, s_lv + 5) % 6; float x, y; cell_xy(c, &x, &y); x += (h & 3) - 1.5f; y += (b == 4 ? 1 : -4) + (h >> 2 & 1); pic(fb, N_grow, N_growP, k * 8 + ((int)(s_time * 4 + h) & 7), x + 1, y + 2, 1, Q_SHADE); pic(fb, N_grow, N_growP, k * 8 + ((int)(s_time * 4 + h) & 7), x, y, 1, Q_DIM); }
    for (int i = 0; i < 22; i++) { float z = 0.4f + (i % 5) * 0.2f; int x = (int)(fmodf(i * 37.7f + s_time * 3 * z + 6 * sinf(s_time * 0.4f + i), 128)), y = (int)fmodf(i * 53.3f + s_time * 2.2f * z, FH); soft(fb, x, y, RGB(214, 246, 240), 6 + (int)(6 * sinf(s_time * 1.3f + i * 1.7f))); }
}
/* tiny fish going about over the rock: each shoal finds a winding way from edge to edge across rock cells only, and is drawn last */
#define NSHOAL 2
#define NFISH 15
typedef struct { float x, y, vx, vy, u, lag, ph, glint; uint8_t len, deep; } Fish;
static struct { uint8_t way[NC]; int8_t in[2], out[2]; int n, num, kind, mood; float at, wait, mt; Fish f[NFISH]; } s_shoal[NSHOAL]; static int s_shoalv = -1;
static int shoal_way(int q) {
    uint8_t from[NC]; uint16_t cost[NC], step[NC]; int a = -1, b = -1; for (int k = 0; k < 40 && a < 0; k++) { int c = (int)(rf() * (NC - 0.01f)), x = c % GW, y = c / GW; if (L.ter[c] == T_WALL && (x == 0 || y == 0 || x == GW - 1 || y == GH - 1)) a = c; } if (a < 0) return 0;
    uint8_t done[NC]; for (int c = 0; c < NC; c++) { cost[c] = 9999; step[c] = (uint16_t)(1 + (int)(rf() * 5.9f)); from[c] = 255; done[c] = 0; } cost[a] = 0; float best = 0;
    for (;;) { int c = -1; for (int i = 0; i < NC; i++) if (!done[i] && cost[i] < 9999 && (c < 0 || cost[i] < cost[c])) c = i; if (c < 0) break; done[c] = 1; int x = c % GW, y = c / GW, far = abs(x - a % GW) + abs(y - a / GW); if ((x == 0 || y == 0 || x == GW - 1 || y == GH - 1) && far >= 3) { float w = rf() * far; if (w > best) { best = w; b = c; } }
        for (int d = 0; d < 4; d++) { int m = rules_next(c, d); if (m < 0 || L.ter[m] != T_WALL || cost[c] + step[m] >= cost[m]) continue; cost[m] = cost[c] + step[m]; from[m] = (uint8_t)c; } }
    if (b < 0) return 0; int n = 0; for (int c = b; c != 255 && n < NC; c = from[c]) s_shoal[q].way[n++] = (uint8_t)c;      /* it runs from b back to a */
    for (int e = 0; e < 2; e++) { int c = e ? a : b, x = c % GW, y = c / GW; int8_t *o = e ? s_shoal[q].out : s_shoal[q].in; o[0] = x == 0 ? -1 : x == GW - 1 ? 1 : 0; o[1] = o[0] ? 0 : y == 0 ? -1 : 1; } s_shoal[q].n = n; return 1;
}
static void shoal_pt(int q, int i, float *x, float *y) { int n = s_shoal[q].n, k = i < 0 ? 0 : i >= n ? n - 1 : i, o = i < 0 ? -i : i >= n ? i - n + 1 : 0; const int8_t *d = i < 0 ? s_shoal[q].in : s_shoal[q].out; cell_xy(s_shoal[q].way[k], x, y); *x += d[0] * o * CS; *y += d[1] * o * CS; }
static void shoal_at(int q, float u, float *x, float *y) { int g = (int)floorf(u); float a, b, c, d, t = u - g; shoal_pt(q, g, &a, &b); shoal_pt(q, g + 1, &c, &d); *x = lerpf(a, c, t); *y = lerpf(b, d, t); }
static inline int on_rock(int x, int y) { x -= OX; x = x < 0 ? 0 : x >= FW ? FW - 1 : x; y = y < 0 ? 0 : y >= FH ? FH - 1 : y; return find_ground(x, y) == T_WALL; }
static int room(float x, float y) { int X = (int)floorf(x), Y = (int)floorf(y); return on_rock(X, Y) && on_rock(X - 3, Y) && on_rock(X + 3, Y) && on_rock(X, Y - 3) && on_rock(X, Y + 3); }
enum { CRUISE, MILL, DART };
static NOINL void shoals(uint16_t *fb, float dt) {
    /* back, side, belly: a silverside, a blue-grey chromis, an olive wrasse fry, a bronze cardinal, a dusky violet one */
    static const uint16_t F[5][3] = { { RGB(112, 134, 146), RGB(158, 178, 184), RGB(196, 206, 200) }, { RGB(66, 92, 128), RGB(94, 126, 158), RGB(140, 164, 180) }, { RGB(92, 108, 88), RGB(126, 140, 108), RGB(166, 172, 142) }, { RGB(100, 90, 82), RGB(136, 120, 102), RGB(170, 156, 134) }, { RGB(92, 82, 112), RGB(124, 112, 142), RGB(162, 152, 172) } };
    if (s_shoalv != s_lv) { s_shoalv = s_lv; for (int q = 0; q < NSHOAL; q++) { s_shoal[q].n = 0; s_shoal[q].wait = 0.8f + q * 5 + rf() * 2; } }
    if (dt > 0.07f) dt = 0.07f; float yx, yy; you_xy(1 - s_mv, &yx, &yy); int dk = dark();
    for (int q = 0; q < NSHOAL; q++) {
        if (!s_shoal[q].n) { if ((s_shoal[q].wait -= dt) > 0) continue; if (!shoal_way(q)) { s_shoal[q].wait = 2; continue; } s_shoal[q].at = -1; s_shoal[q].num = 5 + (int)(rf() * 6.9f); s_shoal[q].kind = (int)(rf() * 4.99f); s_shoal[q].mood = CRUISE; s_shoal[q].mt = 1.5f + rf() * 2;
            for (int i = 0; i < s_shoal[q].num; i++) { Fish *f = &s_shoal[q].f[i]; f->lag = rf() * 0.7f + rf() * 0.8f + (i % 5 == 4 ? rf() * 0.8f : 0); f->u = -1.2f - f->lag; shoal_at(q, f->u, &f->x, &f->y); f->x += rf() * 6 - 3; f->y += rf() * 6 - 3; f->vx = f->vy = 0; f->ph = rf() * 6.28f; f->glint = 0; f->len = (uint8_t)(4 + (rf() > 0.6f)); f->deep = (uint8_t)(rf() * 5.9f); } }
        int num = s_shoal[q].num, n = s_shoal[q].n; Fish *F0 = s_shoal[q].f; float mx = 0, my = 0; for (int i = 0; i < num; i++) { mx += F0[i].x; my += F0[i].y; } mx /= num; my /= num;
        if ((s_shoal[q].mt -= dt) < 0) { int m = s_shoal[q].mood, in = s_shoal[q].at > 1 && s_shoal[q].at < n - 1; s_shoal[q].mood = m == CRUISE ? (in && rf() < 0.6f ? MILL : DART) : m == MILL ? (rf() < 0.6f ? DART : CRUISE) : CRUISE; s_shoal[q].mt = s_shoal[q].mood == DART ? 0.35f + rf() * 0.4f : s_shoal[q].mood == MILL ? 1.2f + rf() * 2.2f : 1.4f + rf() * 2.6f; }
        if (s_mv > 0 && (mx - yx) * (mx - yx) + (my - yy) * (my - yy) < 24 * 24 && s_shoal[q].mood != DART) { s_shoal[q].mood = DART; s_shoal[q].mt = 0.6f; }      /* you came close: off they go */
        int mood = s_shoal[q].mood; float pace = mood == DART ? 3.6f : mood == MILL ? 0.12f : 1.25f + 0.45f * sinf(s_time * 1.1f + q * 2); s_shoal[q].at += dt * pace; if (s_shoal[q].at > n + 5) { s_shoal[q].n = 0; s_shoal[q].wait = 2 + rf() * 6; continue; }
        for (int i = 0; i < num; i++) { Fish *f = &F0[i]; float want = s_shoal[q].at - f->lag, gx, gy, px, py, ax = 0, ay = 0, ox = f->vx, oy = f->vy; int near = 0; shoal_at(q, f->u, &px, &py); float d2 = (px - f->x) * (px - f->x) + (py - f->y) * (py - f->y);
            if (d2 < 64 && f->u < want) f->u = fminf(want, f->u + dt * (pace + 2.2f)); shoal_at(q, f->u + 0.35f, &gx, &gy); gx -= f->x; gy -= f->y; float pull = mood == MILL ? 1.6f : 5; ax += gx * pull; ay += gy * pull;
            for (int j = 0; j < num; j++) if (j != i) { float dx = F0[j].x - f->x, dy = F0[j].y - f->y, r2 = dx * dx + dy * dy; if (r2 > 17 * 17) continue; near++; ax += (F0[j].vx - f->vx) * 0.45f + dx * 0.25f; ay += (F0[j].vy - f->vy) * 0.45f + dy * 0.25f; if (r2 < 36) { float k = 150 / (r2 + 2); ax -= dx * k; ay -= dy * k; } }
            float a = s_time * (0.9f + (i % 4) * 0.23f) + f->ph, w = mood == MILL ? 34 : 20; ax += w * sinf(a * 2.1f) + w * 0.6f * sinf(a * 5.3f); ay += w * cosf(a * 1.7f + 1) + w * 0.6f * sinf(a * 4.7f + 2); if (mood == MILL) { ax += -(f->y - my) * 3; ay += (f->x - mx) * 3; }      /* milling: they circle one another */
            f->vx += ax * dt; f->vy += ay * dt; float v = sqrtf(f->vx * f->vx + f->vy * f->vy) + 1e-4f, top = mood == DART ? 62 : mood == MILL ? 11 : 30, low = mood == MILL ? 3.5f : 8, k = v > top ? 1 + (top / v - 1) * fminf(1, dt * 6) : v < low ? low / v : 1; f->vx *= k; f->vy *= k; (void)near;
            float nx = f->x + f->vx * dt, ny = f->y + f->vy * dt; if (room(nx, ny) || !room(f->x, f->y)) { f->x = nx; f->y = ny; if (!room(nx, ny)) { f->vx += (px - nx) * dt * 40; f->vy += (py - ny) * dt * 40; } } else if (room(nx, f->y)) { f->x = nx; f->vy *= 0.3f; } else if (room(f->x, ny)) { f->y = ny; f->vx *= 0.3f; } else { f->vx = (px - f->x) * 3; f->vy = (py - f->y) * 3; }
            float turn = fabsf(ox * f->vy - oy * f->vx) / (v * v + 20); f->glint = fmaxf(f->glint - dt * 5, turn > 0.10f ? 1 : 0); }
        const uint16_t *c3 = F[s_shoal[q].kind]; for (int pass = 0; pass < 2; pass++) for (int i = 0; i < num; i++) { const Fish *f = &F0[i]; float v = sqrtf(f->vx * f->vx + f->vy * f->vy) + 1e-4f, dx = f->vx / v, dy = f->vy / v; int sx = fabsf(dy) > fabsf(dx), sy = !sx, len = f->len;
            for (int p = len - 1; p >= 0; p--) { float w = p * 0.22f * sinf(s_time * (7 + v * 0.22f) + f->ph - p * 0.9f); int X = (int)floorf(f->x + dx * (1.5f - p) - dy * w), Y = (int)floorf(f->y + dy * (1.5f - p) + dx * w), wide = p == 1 || (p == 2 && len > 4);
                if (!pass) { X += 1; Y += 3 + (f->deep < 4); if (X >= 0 && Y >= 0 && X < 128 && Y < FH && on_rock(X, Y)) soft(fb, X, Y, RGB(8, 10, 40), 9); continue; }
                for (int e = 0; e <= wide; e++) { int px = X + e * sx, py = Y + e * sy; if (px < 0 || py < 0 || px > 127 || py >= FH || !on_rock(px, py)) continue; uint16_t c = p == len - 1 ? c3[0] : e ? c3[0] : p == 0 ? c3[1] : c3[2]; if (f->glint > 0 && p == 1) c = mix(c, RGB(222, 234, 232), (int)(f->glint * 16)); int li = LIGHT(px, py); if (li > 3) c = lift(c, li >> 1); if (dk) { int d = (int)((px - yx) * (px - yx) + (py - yy) * (py - yy)); if (d > 1500) { int k = (d - 1500) / 260; c = mix(c, RGB(6, 10, 44), k > 12 ? 12 : k); } } fb[py * 128 + px] = mix(fb[py * 128 + px], c, (p == len - 1 ? 22 : 30) - f->deep); } } } }
}
/* what a watcher sees: a clear lane of light with specks drifting down it */
static inline int lane(int a, int w, int k0) { int e = w < 0 ? -1 - w : w, p = (a * 2 + 2800 - (int)(s_time * 44)) % 56; int swell = p < 16 ? 8 - abs(p - 8) : 0; int k = k0 + swell; if (e == 4) return k + 7; if (e == 3) return k * 3 / 4; k = k * 3 / 5 + 1; int h = hash2((a + 1400 - (int)(s_time * 9 * (1 + (w & 1)))) & 255, w * 5 + 11); return h > 247 ? k + 13 : k; }
/* ------------------------------------------------------------ the title */
static void kelp(uint16_t *fb, float bx, float by, float len, float ph, float w, uint16_t dk, uint16_t lt) {
    float x = bx; int n = (int)len; for (int i = 0; i < n; i++) { float u = i / len; x = bx + (3 + 7 * u) * u * sinf(s_time * 0.9f - u * 2.6f + ph) + 3 * sinf(u * 5 + ph); int y = (int)(by - i); if (y < 0) break; soft(fb, (int)x, y, dk, 32); soft(fb, (int)x + 1, y, lt, 32); 
        if (i % 5 == 2) { int sd = (i / 5) & 1 ? 1 : -1; float l = (w * (1.25f - u * 0.7f)) + (hash2(i, (int)w) & 1); for (int j = 0; j < (int)l; j++) { float v = j / l; float a = 1.6f * sinf(s_time * 1.5f + i * 0.4f + v * 2); int lx = (int)(x + sd * (1 + j * 0.8f)), ly = (int)(y - v * l * 0.75f + a * v); int th = (int)(1.3f + 2.4f * sinf(v * 2.9f)); for (int q = 0; q < th; q++) soft(fb, lx, ly + q, q == 0 ? lt : dk, 32); } } }
}
static int8_t s_ray[2][33]; static int s_rayy;
static float wob(float a) { return 0.5f + 0.25f * sinf(a) + 0.25f * sinf(a * 2.3f + 1.7f); }
static void ray_row(int8_t *o, int y) { for (int i = 0; i < 33; i++) { float a = (i * 4 - 92) / (y + 30.0f) * 9, b = wob(a + s_time * 0.23f) * wob(a * 2.1f - s_time * 0.31f + 2), k = (b - 0.30f) * 46 * (1 - y / 112.0f) * 4; o[i] = (int8_t)(k > 60 ? 60 : k < -60 ? -60 : k); } }      /* light coming down, spreading from the sun: every fourth pixel, in quarters */
static inline int ray(int x, int y) { int r = y & 3, i = x >> 2, q = x & 3; int a = s_ray[0][i] * (4 - q) + s_ray[0][i + 1] * q, b = s_ray[1][i] * (4 - q) + s_ray[1][i + 1] * q; int k = (a * (4 - r) + b * r) >> 6; return k < 0 ? 0 : k > 15 ? 15 : k; }
static void rays(int y) { if (y && (y & 3)) return; if (y && s_rayy == y) memcpy(s_ray[0], s_ray[1], 33); else ray_row(s_ray[0], y); ray_row(s_ray[1], y + 4); s_rayy = y + 4; }      /* call for each row in turn */
static NOINL void title_new(uint16_t *fb) {
    s_ylim = 128; light_step(); static const uint16_t SKY[5] = { RGB(170, 246, 226), RGB(64, 184, 192), RGB(28, 112, 160), RGB(20, 66, 128), RGB(16, 34, 88) };
    static float r1_[128], r2_[128], fl_[128]; if (fl_[0] == 0) for (int x = 0; x < 128; x++) { r1_[x] = 70 + 13 * sinf(x * 0.05f + 0.6f) + 5 * sinf(x * 0.17f) + 2 * sinf(x * 0.41f); r2_[x] = 86 + 11 * sinf(x * 0.043f + 3.4f) + 4 * sinf(x * 0.21f + 1) + 2 * sinf(x * 0.5f); fl_[x] = 102 + 2.5f * sinf(x * 0.06f + 2); }
    for (int y = 0; y < 128; y++) { if (y < 108) rays(y); int yy = y * 128 / 104, j = yy >> 5, r = yy & 31; if (j > 3) { j = 3; r = 32; } uint16_t row = mix(SKY[j], SKY[j + 1], r); float z = y < 34 ? 760.0f / (37 - y) : 0, fz = y > 98 ? 460.0f / (y - 86) : 0;
        for (int x = 0; x < 128; x++) { uint16_t c = row;
            if (y < 34) { int k = LIGHT((int)((x - 78) * z * 0.045f + 400), (int)(z * 1.4f - s_time * 5 + 960)); c = mix(c, RGB(246, 255, 236), k * (37 - y) * 2 / 42); }      /* the surface, from underneath */
            if (y < 108) { int k = ray(x, y); if (k) c = mix(c, RGB(206, 255, 232), k); }
            float r1 = r1_[x], r2 = r2_[x]; if (y > r1) c = mix(c, RGB(36, 116, 160), (int)clampf((y - r1) * 1.6f, 0, 15)); if (y > r2) c = mix(c, RGB(20, 70, 126), (int)clampf((y - r2) * 3, 0, 22));
            float fl = fl_[x]; if (y > fl) { int u = (int)((x - 64) * fz * 0.05f + 560), v = (int)(fz * 3); c = tile(0, u, v * 2); int k = LIGHT(u + 20, v * 3); c = lift(c, k * 5 / 4); int fog = (int)(24 - (y - fl) * 1.3f); if (fog > 0) c = mix(c, RGB(34, 100, 146), fog); if (y - fl < 1.2f) c = mix(c, RGB(150, 220, 210), 12); if (y > 112) c = mul(c, 32 - (y - 112), 32 - (y - 112), 33 - (y - 112) / 2); }
            fb[y * 128 + x] = c; } }
    for (int i = 0; i < 5; i++) kelp(fb, 20 + i * 24 + (i & 1) * 7, 100, 34 + i * 17 % 26, i * 1.9f, 4, RGB(20, 78, 118), RGB(34, 104, 134));
    for (int i = 0; i < 14; i++) { float t = s_time * 0.35f + i * 0.13f, x = 64 + 74 * sinf(t) + (i % 4) * 5, y = 49 + 8 * sinf(t * 2.1f) + (i % 5) * 4; int d = cosf(t) > 0 ? 1 : -1; soft(fb, (int)x, (int)y, RGB(236, 255, 236), 25); soft(fb, (int)x - d, (int)y, RGB(150, 226, 220), 24); soft(fb, (int)x - 2 * d, (int)y + (((int)(s_time * 8) + i) & 1), RGB(90, 180, 196), 20); }
    float by = 47 + 2.6f * sinf(s_time * 1.2f); int X0 = 14 + (int)lroundf(2.0f * sinf(s_time * 0.5f)), Y0 = (int)lroundf(by), f = (int)(s_time * 9) & 15;
    for (int y = -5; y <= 5; y++) for (int x = -40; x <= 40; x++) { float q = x * x / 1600.0f + y * y / 25.0f; if (q < 1) soft(fb, X0 + 52 + x, 113 + y, RGB(16, 24, 72), (int)(17 * (1 - q) + 3)); }
    /* it wears one ground after another, the change starting at its head */
    float ph = s_time * 0.30f; int w = (int)ph; float q = (ph - w) * 2.6f, cl = fmodf(s_time, 6.6f); static const uint16_t EYE_[5] = { RGB(150, 78, 26), RGB(224, 146, 44), RGB(255, 206, 78), RGB(255, 242, 170), RGB(255, 242, 170) };
    for (int y = 0; y < BIGH; y++) for (int x = 0; x < BIGW; x++) { int i = N_big[f * BIGW * BIGH + y * BIGW + x]; if (!i) continue; int m = i >> 4, v = i & 15, px = X0 + x, py = Y0 + y; if (px < 0 || px > 127) continue; uint16_t c;
        if (m == 3) c = EYE_[v > 3 ? 3 : v]; else if (m == 4) c = RGB(14, 12, 40); else if (m == 5) c = 0xFFFF; else {
            int t = (w + 2) & 3, edge = 0; if (q < 1.25f) { float d = x / (float)BIGW + 0.09f * sinf(y * 0.35f + s_time) + (hash2(x, y) & 15) / 200.0f; if (d > q) t = (w + 1) & 3; else if (d > q - 0.07f) edge = d > q - 0.03f ? 24 : 11; }
            c = tile(t, x + 9, y + 12); int k = m == 2 ? 13 + v * 2 : 9 + v * 27 / 10; if (m == 1 && cl > 3.6f) { float b = sinf(x * 0.21f + 0.06f * y - (cl - 3.6f) * 7); float a = clampf((cl - 3.6f) * 2, 0, 1) * clampf((6.6f - cl) * 2, 0, 1); if (b > 0.25f) k -= (int)(k * 0.42f * a); }      /* dark bands running along it, as real ones do when they hunt */
            c = mul(c, k, k, k + 1); if (m == 2) c = mix(c, RGB(255, 250, 236), v > 13 ? 18 : 5); if (m == 1 && v > 10) c = mix(c, RGB(230, 255, 240), (v - 10) * 3); if (edge) c = mix(c, RGB(255, 255, 230), edge); if (y < 22) { int l = LIGHT(px, py + (int)(y * y * 0.05f)); if (l > 3) c = lift(c, l * (24 - y) / 26); } }
        fb[py * 128 + px] = c; }
    /* near reef, then dark weed in front of everything */
    for (int s = 0; s < 3; s++) { static const int16_t R_[3][5] = { { 2, 127, 25, 19, 2 }, { 126, 128, 27, 24, 2 }, { 101, 131, 17, 14, 3 } }; for (int y = -R_[s][3]; y <= 0; y++) for (int x = -R_[s][2]; x <= R_[s][2]; x++) { float d = (float)(x * x) / (R_[s][2] * R_[s][2]) + (float)(y * y) / (R_[s][3] * R_[s][3]) + 0.10f * sinf(x * 0.7f + s) + 0.05f * sinf(x * 1.9f); int px = R_[s][0] + x, py = R_[s][1] + y; if (d > 1 || px < 0 || px > 127 || py > 127) continue; int k = 13 + (int)(20 * d * (y < 0 ? -y / (float)R_[s][3] : 0)); uint16_t c = mul(tile(R_[s][4], px + 5, py), k, k, k + 5); int l = LIGHT(px, py * 2); if (d > 0.5f) c = lift(c, l * 3 / 4); if (d > 0.9f) c = mix(c, RGB(190, 230, 220), 9); fb[py * 128 + px] = c; } }
    for (int i = 0; i < 3; i++) kelp(fb, (float)(i == 0 ? 3 : i == 1 ? 124 : 113), 128, i == 0 ? 74 : i == 1 ? 86 : 44, i * 2.2f + 0.7f, 8, RGB(8, 38, 52), RGB(18, 74, 66));
    /* the name: five letters, each in a skin that changes */
    int LX = 64 - LOGW / 2, LY = 5; for (int y = 0; y < LOGH; y++) for (int x = 0; x < LOGW; x++) if (N_logo[y * LOGW + x]) { soft(fb, LX + x + 1, LY + y + 2, RGB(8, 40, 84), 17); soft(fb, LX + x + 1, LY + y + 1, RGB(8, 40, 84), 17); }
    for (int y = 0; y < LOGH; y++) for (int x = 0; x < LOGW; x++) { int v = N_logo[y * LOGW + x], px = LX + x, py = LY + y; if (!v) continue; int n = x * 5 / LOGW; float p2 = s_time * 0.22f + n * 0.23f; int a = (int)p2; float g = (p2 - a) * 3.4f; int t = (a + n + 1) & 3, edge = 0; if (g < 1.3f) { float d = y / (float)LOGH + 0.10f * sinf(x * 0.5f + s_time * 2); if (d > g) t = (a + n) & 3; else if (d > g - 0.10f) edge = 20; } int k = 8 + v * 3; uint16_t c = mul(tile(t, x * 1 + 30, y + 40), k, k, k); if (v > 11) c = mix(c, RGB(255, 255, 240), (v - 11) * 6); if (edge) c = mix(c, 0xFFFF, edge); int l = LIGHT(px + 30, py + 11); if (l > 4) c = lift(c, l * 2 / 3); fb[py * 128 + px] = c; }
    for (int i = 0; i < 26; i++) { float z = 0.4f + (i % 5) * 0.25f; soft(fb, (int)fmodf(i * 37.7f + s_time * 4 * z, 128), (int)fmodf(i * 53.3f + 260 - s_time * 3 * z, 128), RGB(230, 255, 240), 7 + (int)(7 * sinf(s_time * 1.3f + i * 1.7f))); }
    if (rf() < 0.06f) bit(1, 20 + rf() * 12, 62, 0, -16, 2.6f, 0); bits(fb, s_dt); s_ylim = FH;
    for (int y = 106; y < 128; y++) for (int x = 24; x < 104; x++) { float q = (x - 64) * (x - 64) / 1600.0f + (y - 119) * (y - 119) / 130.0f; if (q < 1) fb[y * 128 + x] = mix(fb[y * 128 + x], RGB(10, 26, 66), (int)(27 * (1 - q * q))); }
    if (fmodf(s_tt, 1.4f) < 1.0f) big_text(fb, MOTE_FONT_MED, 64, 113, 0xFFFF, "PRESS A");
}
