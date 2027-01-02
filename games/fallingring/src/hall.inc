/* The hall: what a big tiled room does to a sound. Four delays that feed each other, each turn a little duller, after two short smears so that no single echo is heard. */
enum { H1 = 1031, H2 = 1327, H3 = 1523, H4 = 1811, HA = 142, HB = 379 }; static int16_t *s_h1, *s_h2, *s_h3, s_h4[H4], s_ha[HA], s_hb[HB]; static uint16_t h_1, h_2, h_3, h_4, h_a, h_b; static float h_f1, h_f2, h_f3, h_f4;
static inline int16_t h_16(float v) { return (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v); }
static inline float hall(float x) {      /* x: what is sent into the room; gives back only the room's answer */
    float a = s_ha[h_a], y = a - .6f * x; s_ha[h_a] = h_16(x + .6f * y); if (++h_a == HA) h_a = 0; a = s_hb[h_b]; x = a - .55f * y; s_hb[h_b] = h_16(y + .55f * x); if (++h_b == HB) h_b = 0;
    float p = s_h1[h_1], q = s_h2[h_2], r = s_h3[h_3], s = s_h4[h_4]; h_f1 += (p - h_f1) * .55f; h_f2 += (q - h_f2) * .5f; h_f3 += (r - h_f3) * .5f; h_f4 += (s - h_f4) * .45f;
    p = h_f1 * .857f; q = h_f2 * .820f; r = h_f3 * .796f; s = h_f4 * .763f; const float u = (p + q) * .5f, v = (p - q) * .5f, w = (r + s) * .5f, z = (r - s) * .5f; x *= .5f;      /* about 1.4 seconds until it is gone */
    s_h1[h_1] = h_16(u + w + x); s_h2[h_2] = h_16(v + z - x); s_h3[h_3] = h_16(u - w + x); s_h4[h_4] = h_16(v - z - x); if (++h_1 == H1) h_1 = 0; if (++h_2 == H2) h_2 = 0; if (++h_3 == H3) h_3 = 0; if (++h_4 == H4) h_4 = 0; return u + v + w; }
