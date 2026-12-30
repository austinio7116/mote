/* The foils: light on top of a finished card. The pictures stay flat; every effect is whole pixels in a few steps of colour.
 *   rare    a rainbow over paper and picture that drifts, and slips when the card moves; now and then a sharp bright band; glints
 *   steel   brushed metal (also uncommon jokers), coin   gold; a hard light sweeps over both
 *   bonus, mult, wild   printed foil: plus signs, crosses or a harlequin that light up in a wave, with a light running round the edge
 * Each style has its material: 0 Woodcut metal leaf in chips and cuts, 1 Hooded gilt lattice and a double gilt edge, 2 Animals foil in the shapes, 3 Night sky aurora and stars, 4 Embroidery thread and sequins */
static const uint16_t HUE[24] = { C(255, 84, 112), C(255, 104, 84), C(255, 136, 64), C(255, 170, 56), C(255, 206, 66), C(242, 232, 84), C(204, 238, 92), C(156, 232, 104), C(108, 226, 126), C(76, 220, 162), C(62, 218, 200), C(64, 210, 232), C(74, 190, 250), C(88, 166, 255), C(104, 142, 255), C(126, 122, 255), C(152, 108, 252), C(180, 100, 250), C(206, 98, 246), C(230, 98, 236), C(248, 98, 214), C(255, 96, 186), C(255, 92, 160), C(255, 88, 134) };
/* three steps of each metal, by day and for the dark paper of the Night sky; the last is the sweeping light */
static const uint16_t METAL[2][2][4] = { { { C(150, 166, 184), C(186, 200, 214), C(218, 228, 238), C(255, 255, 255) }, { C(208, 146, 34), C(238, 184, 62), C(255, 218, 112), C(255, 250, 220) } }, { { C(70, 84, 122), C(102, 118, 158), C(152, 170, 208), C(244, 250, 255) }, { C(92, 62, 20), C(126, 90, 28), C(172, 126, 44), C(255, 236, 160) } } };
static const uint16_t HARL[4] = { C(238, 60, 84), C(248, 190, 52), C(58, 184, 112), C(66, 128, 244) };
static const int8_t WAVE[32] = { 0, 1, 2, 2, 3, 3, 4, 4, 4, 4, 4, 3, 3, 2, 2, 1, 0, -1, -2, -2, -3, -3, -4, -4, -4, -4, -4, -3, -3, -2, -2, -1 };
static inline int lum(uint16_t c) { return (c >> 11) + (c >> 6 & 31) + (c & 31); }
static int metal_step(int m, int i, int j) {
    switch (m) {
    case 0: { const int h = (j * 37 + (i >> 2) * (j & 3) * 11) & 7; return h < 2 ? 0 : h < 6 ? 1 : 2; }          /* cut with a graver: short level strokes */
    case 1: return !((i + j) & 7) || !((i - j) & 7) ? 2 : ((i + j) >> 3 ^ (i - j) >> 3) & 1;                      /* a gilt lattice */
    case 2: return (i * 2 + j) / 11 % 3;                                                                        /* large facets */
    case 3: return !((j + WAVE[i & 31]) % 7) ? 2 : (i * 5 + j * 3) % 11 ? 1 : 0;                                    /* bands of cloud */
    default: return !(j % 7) ? 0 : (i >> 1) + j & 1 ? 2 : 1;                                                    /* laid thread */
    }
}
static inline void cb_put(int i, int j, uint16_t c, int k) { if ((unsigned)i < CW && (unsigned)j < CH) { uint16_t *p = &s_cb[j * CW + i]; if (*p != KEY) *p = mix(*p, c, k); } }
/* three places on a card where a glint opens and closes, one after the other */
static void glints(int tick, int ph, uint16_t c, int n) {
    static const uint8_t X[6] = { 24, 14, 7, 21, 25, 12 }, Y[6] = { 7, 35, 30, 27, 16, 5 };
    for (int g = 0; g < n; g++) { const int a = (tick + ph * 2 + g * 29) % 87; if (a > 11) continue; const int r = a < 3 ? 1 : a < 8 ? 2 : 1, x = X[g], y = Y[g]; cb_put(x, y, c, 32); for (int k = 1; k <= r; k++) { const int w = k == 1 ? 28 : 18; cb_put(x + k, y, c, w); cb_put(x - k, y, c, w); cb_put(x, y + k, c, w); cb_put(x, y - k, c, w); } }
}
/* the line round the card; k rings from the edge */
static void foil_edge(int k0, int k1, const uint16_t *col, int n, int step, int run) {
    for (int r = k0; r <= k1; r++) { const int w = CW - 1 - 2 * r, h = CH - 1 - 2 * r; for (int q = 0; q < 2 * (w + h); q++) { int i, j; if (q < w) i = r + q, j = r; else if (q < w + h) i = r + w, j = r + q - w; else if (q < 2 * w + h) i = r + w - (q - w - h), j = r + h; else i = r, j = r + h - (q - 2 * w - h);
        uint16_t *p = &s_cb[j * CW + i]; if (*p != KEY && (r < 2 || s_mk[j * CW + i] < 2)) *p = col[((unsigned)(q + run) / (unsigned)step) % (unsigned)n]; } }
}
static void foil(int t, int ph, int kind) {
    if (t == PA_PLAIN) return;
    const int m = (int)(S - DECK), night = m == 3, tick = (int)(s_t * 30) & 0xFFFF, o = tick / 3 + ph * 2;
    const int metal = t == PA_STEEL || t == PA_COIN, gold = t == PA_COIN; const uint16_t *M = METAL[night][gold];
    /* where the band of light stands: it crosses the card, then stays away for a while */
    const int period = t == PA_RARE ? 150 : metal ? 118 : 96, at = (tick * (metal ? 3 : 4) / 2 + ph * 3 + 4096 * period) % period - 6;
    const uint16_t type = t == PA_BONUS ? C(48, 128, 255) : C(255, 56, 84), lit = t == PA_BONUS ? C(200, 240, 255) : C(255, 226, 214);
    int curtain[CW]; if (night) for (int i = 0; i < CW; i++) curtain[i] = 15 + WAVE[(i + o / 2) & 31] * 2 + WAVE[(i * 3 - o) & 31];
    uint16_t *p = s_cb; const uint8_t *q = s_mk;
    for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++, p++, q++) {
        if (*p == KEY || *q == 3) continue; const int k = *q, d = i + (j >> 1) - at; uint16_t c = *p;
        if (t == PA_RARE) {
            if (k < 2) {
                int hue, w; const int l = k ? lum(c) : 0; w = k ? l > 66 ? 9 : l > 30 ? 6 : 6 : night ? 13 : 17;
                switch (m) {
                case 0: hue = (i / 3 * 7 + j / 3 * 5 + (o >> 1)) >> 1; if (!((i + j) & 3)) w = k ? w >> 1 : 5; break;            /* chips of leaf, and the cuts between them */
                case 1: hue = (i + j + o) >> 1; if (!((i + j) & 7) || !((i - j) & 7)) w = k ? w + 3 : 25; else if (!k) w = 13; break;   /* the lattice shines most */
                case 2: hue = ((i * 2 + j + o) / 9) * 3; w = !k ? 13 : kind == CK_UPGRADE && l < 42 ? l > 18 ? 22 : 5 : w + 3; break;                                              /* broad flat steps, strongest in the shapes */
                case 3: { const int a = abs(j - curtain[i]); hue = (i >> 1) + (j >> 2) + (o >> 1); if (!k) w = a < 4 ? 22 : a < 9 ? 15 : a < 15 ? 9 : 4; } break;
                default: hue = ((i >> 1) + (j >> 1) + (o >> 1)) * 2; if ((i >> 1) + j & 1) w += k ? 2 : 6; else w -= k ? 2 : 5; }     /* stitches, two pixels long */
                c = mix(c, HUE[(unsigned)hue % 24], w);
            }
            if (d >= 0 && d < 5) c = mix(c, 0xFFFF, k == 2 ? 6 : d == 0 || d == 4 ? 10 : 21);
        } else if (metal) {
            if (!k) c = M[metal_step(m, i, j)]; else if (k == 2 && gold && !night) c = s_suits == 2 ? mix(c, 0, 6) : mix(c, C(84, 30, 4), 15);      /* four suit colours only get darker on gold, so that they stay apart */
             else if (k == 1 && lum(c) < 30) c = mix(c, M[metal_step(m, i, j)], kind == CK_JOKER && (m == 0 || m == 2) ? 12 : 6);
            else if (m == 2 && gold && k == 1 && (c >> 11) > (c & 31) + 10 && (c >> 6 & 31) > 14 && i > 1 && j > 1 && i < CW - 2 && j < CH - 2 && !(q[1] && q[-1] && q[CW] && q[-CW])) c = C(96, 40, 8);      /* a gold animal keeps a dark edge on gold */
            if (d >= 0 && d < 6) c = mix(c, M[3], k == 2 ? 6 : d == 0 || d == 5 ? 12 : k ? 17 : 28); else if ((d == 8 || d == 9) && k < 2) c = mix(c, M[3], k ? 9 : 16);
        } else if (t == PA_WILD) {
            if (!k) { const int a = i + j - 2, b = i - j + 60, cell = ((a / 6) + (b / 6) * 3) & 3; c = mix(c, HARL[cell], d >= 0 && d < 9 ? 25 : 14); if (!(a % 6) || !(b % 6)) c = mix(c, night ? NIGHT : 0xFFFF, 14); }      /* a harlequin of four hard colours with a seam between */
            else if (d >= 0 && d < 4) c = mix(c, 0xFFFF, k == 2 ? 6 : 14);
        } else {
            const int x = i % 6, y = (j + (i / 6 & 1) * 3) % 6, sign = t == PA_BONUS ? (x == 2 && y >= 1 && y <= 3) || (y == 2 && x >= 1 && x <= 3) : (x == y && x >= 1 && x <= 3) || (x + y == 4 && x >= 1 && x <= 3), wave = d >= 0 && d < 12;
            if (!k) { if (sign) c = mix(c, wave ? lit : type, wave ? 30 : 15); else if (wave) c = mix(c, type, 7); }
            else if (d >= 3 && d < 7) c = mix(c, lit, k == 2 ? 16 : 14);
        }
        *p = c;
    }
    /* the edge, and the small lights */
    if (t == PA_RARE) { foil_edge(m == 2 ? 1 : 0, m == 1 ? 2 : 1, HUE, 24, m == 4 ? 3 : 2, o); if (m == 1) { static const uint16_t gilt[4] = { C(255, 214, 90), C(255, 246, 190), C(226, 160, 40), C(255, 214, 90) }; foil_edge(0, 0, gilt, 4, 5, o); } }
    else if (metal) { const uint16_t e[8] = { M[0], M[0], M[1], M[2], M[3], M[2], M[1], M[0] }; foil_edge(0, m == 1 ? 2 : 1, e, 8, 6, o); }
    else if (t == PA_WILD) foil_edge(0, 1, HARL, 4, 6, o);
    else { const uint16_t e[8] = { type, type, type, type, lit, 0xFFFF, lit, type }; foil_edge(0, 1, e, 8, 4, o); }
    if (night && (t == PA_RARE || gold)) for (int s = 0; s < 9; s++) { const int x = (s * 11 + 4) % 26 + 2, y = (s * 17 + 5) % 38 + 2; if (!s_mk[y * CW + x] && (tick / 5 + s * 5) % 9 < 5) cb_put(x, y, 0xFFFF, (tick / 5 + s * 5) % 9 == 2 ? 32 : 18); }
    if (m == 4 && (t == PA_RARE || gold)) for (int y = 5; y < CH - 3; y += 7) for (int x = 4 + (y % 2) * 4; x < CW - 3; x += 8) if (!s_mk[y * CW + x] && !s_mk[(y + 1) * CW + x + 1]) {      /* sequins: a small disc, one corner catches the light */
        const uint16_t c = gold ? M[2] : HUE[(unsigned)(x + y + o) % 24]; const int a = (tick / 6 + x + y) & 3; cb_put(x, y, c, 30); cb_put(x + 1, y, c, 30); cb_put(x, y + 1, c, 30); cb_put(x + 1, y + 1, c, 30); cb_put(x + (a == 1 || a == 2), y + (a >> 1), 0xFFFF, 32); }
    if (t == PA_RARE || gold) glints(tick, ph, 0xFFFF, t == PA_RARE ? 6 : 2);
}
