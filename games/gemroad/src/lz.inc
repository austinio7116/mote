/* Unpacking LZMA (the published format, pb = lp = 0). The whole output is the window, so it needs nothing but the table of odds. */
typedef struct { const uint8_t *in; uint32_t range, code; } Rc;
#define LZ_P (1846 + (0x300 << 1))
static uint16_t s_prob[LZ_P];
static inline int rc_bit(Rc *r, uint16_t *p) {
    uint32_t b = (r->range >> 11) * *p; int v; if (r->code < b) { r->range = b; *p = (uint16_t)(*p + ((2048 - *p) >> 5)); v = 0; } else { r->range -= b; r->code -= b; *p = (uint16_t)(*p - (*p >> 5)); v = 1; }
    if (r->range < (1u << 24)) { r->range <<= 8; r->code = r->code << 8 | *r->in++; } return v;
}
static HOT(rc_tree) int rc_tree(Rc *r, uint16_t *p, int bits) { int m = 1; for (int i = 0; i < bits; i++) m = m << 1 | rc_bit(r, p + m); return m - (1 << bits); }
static HOT(rc_rev) int rc_rev(Rc *r, uint16_t *p, int bits) { int m = 1, v = 0; for (int i = 0; i < bits; i++) { int b = rc_bit(r, p + m); m = m << 1 | b; v |= b << i; } return v; }
static HOT(rc_len) int rc_len(Rc *r, uint16_t *p) { if (!rc_bit(r, p)) return 2 + rc_tree(r, p + 2, 3); if (!rc_bit(r, p + 1)) return 10 + rc_tree(r, p + 130, 3); return 18 + rc_tree(r, p + 258, 8); }
static HOT(unlz) void unlz(const uint8_t *in, int lc, uint8_t *out, int n) {
    enum { MATCH = 0, REP = 192, REP0 = 204, REP1 = 216, REP2 = 228, REP0L = 240, SLOT = 432, SPEC = 688, ALIGN_ = 802, LEN = 818, RLEN = 1332, LIT = 1846 };
    for (int i = 0; i < LIT + (0x300 << lc); i++) s_prob[i] = 1024;
    Rc r = { in + 5, 0xFFFFFFFFu, (uint32_t)in[1] << 24 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 8 | in[4] }; uint32_t d0 = 0, d1 = 0, d2 = 0, d3 = 0; int st = 0, at = 0;
    while (at < n) {
        if (!rc_bit(&r, &s_prob[MATCH + (st << 4)])) {
            uint16_t *p = &s_prob[LIT + 0x300 * (at ? out[at - 1] >> (8 - lc) : 0)]; int m = 1;
            if (st >= 7) { int mb = out[at - d0 - 1]; while (m < 256) { mb <<= 1; int b = mb & 256, v = rc_bit(&r, p + 256 + b + m); m = m << 1 | v; if ((b >> 8) != v) break; } }
            while (m < 256) m = m << 1 | rc_bit(&r, p + m); out[at++] = (uint8_t)m; st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6; continue;
        }
        int len;
        if (rc_bit(&r, &s_prob[REP + st])) {
            if (!rc_bit(&r, &s_prob[REP0 + st])) { if (!rc_bit(&r, &s_prob[REP0L + (st << 4)])) { out[at] = out[at - d0 - 1]; at++; st = st < 7 ? 9 : 11; continue; } }
            else { uint32_t d; if (!rc_bit(&r, &s_prob[REP1 + st])) d = d1; else { if (!rc_bit(&r, &s_prob[REP2 + st])) d = d2; else { d = d3; d3 = d2; } d2 = d1; } d1 = d0; d0 = d; }
            len = rc_len(&r, &s_prob[RLEN]); st = st < 7 ? 8 : 11;
        } else {
            d3 = d2; d2 = d1; d1 = d0; len = rc_len(&r, &s_prob[LEN]); st = st < 7 ? 7 : 10; int s = rc_tree(&r, &s_prob[SLOT + ((len < 6 ? len - 2 : 3) << 6)], 6);
            if (s < 4) d0 = (uint32_t)s; else { int f = (s >> 1) - 1; d0 = (uint32_t)(2 | (s & 1)) << f; if (s < 14) d0 += (uint32_t)rc_rev(&r, &s_prob[SPEC] + d0 - s, f); else { for (int i = 0; i < f - 4; i++) { r.range >>= 1; int b = r.code >= r.range; if (b) r.code -= r.range; if (r.range < (1u << 24)) { r.range <<= 8; r.code = r.code << 8 | *r.in++; } d0 += (uint32_t)b << (f - 5 - i + 4); } d0 += (uint32_t)rc_rev(&r, &s_prob[ALIGN_], 4); } }
            if (d0 == 0xFFFFFFFFu) return;
        }
        if (len > n - at) len = n - at; const uint8_t *f = out + at - d0 - 1; for (int i = 0; i < len; i++) out[at + i] = f[i]; at += len;
    }
}
