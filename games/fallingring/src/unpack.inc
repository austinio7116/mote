/* Opens a packed picture (packed by design/guns/pack.c, which includes this file too and opens every one again to check it).
   Each dot is guessed from the dots beside it: the one before, then the ones in the line before; only when no guess fits is its colour spelt out.  Every yes or no is an arithmetic
   code whose odds follow what has come so far in this picture; a picture starts from the odds of its group (Od), so that any can be opened on its own. */
#if defined MOTE_HOST || defined PACKTOOL
#define RAMF(n) __attribute__((noinline))
#else
#define RAMF(n) __attribute__((noinline, section(".ramtext." #n)))      /* runs from memory, not flash */
#endif
typedef struct { uint8_t rate, bits; uint8_t p[256 + 256]; } Od;      /* odds: 4 questions for each of 64 surroundings, then the colour bit by bit */
static RAMF(lz) void lz(uint8_t *d, const uint8_t *s, int n, int st, const Od *o) {      /* n dots in lines of st */
    static uint16_t P[512]; for (int i = 0; i < 512; i++) P[i] = (uint16_t)(o->p[i] << 4 | 8); static const uint8_t none[256]; const int R = o->rate, B = o->bits;
    uint32_t r = 0xffffffffu, c = (uint32_t)s[0] << 24 | s[1] << 16 | s[2] << 8 | s[3]; s += 4;
    #define ASK(pr, yes, no) { uint16_t *q_ = (pr); uint32_t v_ = *q_, m_ = (r >> 12) * v_; if (c < m_) { r = m_; *q_ = (uint16_t)(v_ + ((4096 - v_) >> R)); if (r < 1u << 24) { r <<= 8; c = c << 8 | *s++; } yes; } else { r -= m_; c -= m_; *q_ = (uint16_t)(v_ - (v_ >> R)); if (r < 1u << 24) { r <<= 8; c = c << 8 | *s++; } no; } }
    const uint8_t *l1 = none, *l2 = none;
    for (uint8_t *end = d + n; d < end; d += st) { int a = 0, e = 0, x = 0, b = l1[0], w = st < end - d ? st : (int)(end - d);
        for (int y = 0; y < w; y++) { int f = l2[y], g = y + 1 < st ? l1[y + 1] : 0, v; uint16_t *t = P + ((a == b) | (b == x) << 1 | (b == g) << 2 | (a == e) << 3 | (b == f) << 4 | (a == x) << 5) * 4;
            ASK(t, { v = a; goto got; }, {}) if (b != a) ASK(t + 1, { v = b; goto got; }, {}) if (x != a && x != b) ASK(t + 2, { v = x; goto got; }, {}) if (g != a && g != b && g != x) ASK(t + 3, { v = g; goto got; }, {})
            v = 1; for (int i = 0; i < B; i++) ASK(P + 256 + v, v = v * 2 + 1, v = v * 2) v -= 1 << B;
            got: d[y] = (uint8_t)v; e = a; a = v; x = b; b = g; }
        l2 = l1; l1 = d; }
}
