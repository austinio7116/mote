/* The ten backdrops are packed (LZMA, nothing is lost) and unpacked into the engine's shared memory before they are wanted, a little in every
 * picture. Four fit there: the one you see, the one behind the hull and the ones that may come next. With no memory to unpack in, a soft copy
 * of the painting is drawn instead (PIC_SOFT) and all else is the same. */
#include "back_pack.h"
#define PICW 192
#define PICH 176
#define PIC_N (PICW * PICH)
#define PIC_SLOTS 4
#define PIC_KEEP 12288      /* left for the footsteps and other small sounds */
static uint8_t *s_slot[PIC_SLOTS]; static int8_t s_slotk[PIC_SLOTS]; static int s_nslot, s_slotn; static uint32_t s_slotu[PIC_SLOTS], s_picuse;
static uint16_t *s_prob;
#define PROBS (1846 + (768 << PIC_LC))
static struct { uint8_t *out; const uint8_t *in; uint32_t range, code, rep[4]; int pos, state, slot, k; } s_job = { .slot = -1 };
static int s_picmiss;      /* how often a backdrop had to be made on the spot: the tests want none */

static inline void z_norm(uint32_t *r, uint32_t *c, const uint8_t **in) { if (*r < 1u << 24) { *r <<= 8; *c = *c << 8 | *(*in)++; } }
static inline int z_bit(uint16_t *p, uint32_t *r, uint32_t *c, const uint8_t **in) { z_norm(r, c, in); uint32_t q = *p, b = (*r >> 11) * q; if (*c < b) { *r = b; *p = (uint16_t)(q + ((2048 - q) >> 5)); return 0; } *r -= b; *c -= b; *p = (uint16_t)(q - (q >> 5)); return 1; }
#define ZB(p) z_bit(p, &r, &c, &in)
#define ZTREE(p, bits, m) for (m = 1; m < 1u << (bits);) m = m << 1 | ZB((p) + m); m -= 1u << (bits)
/* where each table starts */
enum { Z_MATCH = 0, Z_REP = 192, Z_REP0 = 204, Z_REP1 = 216, Z_REP2 = 228, Z_LONG = 240, Z_SLOT = 432, Z_SPEC = 688, Z_ALIGN = 802, Z_LEN = 818, Z_RLEN = 1332, Z_LIT = 1846 };
static void z_begin(const uint8_t *in, uint8_t *out) { for (int i = 0; i < PROBS; i++) s_prob[i] = 1024; s_job.in = in + 5; s_job.out = out; s_job.range = 0xffffffffu; s_job.code = (uint32_t)in[1] << 24 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 8 | in[4]; s_job.pos = s_job.state = 0; memset(s_job.rep, 0, sizeof s_job.rep); }
/* goes on until the picture is whole (1) or the time is up (0) */
static NOINL int z_go(uint32_t due, int whole) {
    uint32_t r = s_job.range, c = s_job.code, r0 = s_job.rep[0], r1 = s_job.rep[1], r2 = s_job.rep[2], r3 = s_job.rep[3]; const uint8_t *in = s_job.in; uint8_t *out = s_job.out; int pos = s_job.pos, st = s_job.state, n = 0; uint16_t *P = s_prob;
    while (pos < PIC_N) {
        if (!whole && !(++n & 31) && (int32_t)((uint32_t)mote->micros() - due) >= 0) break;
        if (!ZB(P + Z_MATCH + st * 16)) {      /* one dot */
            uint16_t *l = P + Z_LIT + 768 * ((pos ? out[pos - 1] : 0) >> (8 - PIC_LC)); uint32_t s = 1;
            if (st >= 7) { uint32_t m = out[pos - 1 - (int)r0], f = 256; do { m <<= 1; uint32_t b = m & f; int d = ZB(l + f + b + s); s = s << 1 | (uint32_t)d; f &= d ? b : ~b; } while (s < 256); } else while (s < 256) s = s << 1 | (uint32_t)ZB(l + s);
            out[pos++] = (uint8_t)s; st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6; continue;
        }
        uint32_t len, m; uint16_t *L;
        if (!ZB(P + Z_REP + st)) { r3 = r2; r2 = r1; r1 = r0; st = st < 7 ? 7 : 10; L = P + Z_LEN; } else {
            if (!ZB(P + Z_REP0 + st)) { if (!ZB(P + Z_LONG + st * 16)) { st = st < 7 ? 9 : 11; if (r0 >= (uint32_t)pos) { pos = PIC_N; break; } out[pos] = out[pos - 1 - (int)r0]; pos++; continue; } }
            else { uint32_t d; if (!ZB(P + Z_REP1 + st)) d = r1; else { if (!ZB(P + Z_REP2 + st)) d = r2; else { d = r3; r3 = r2; } r2 = r1; } r1 = r0; r0 = d; }
            st = st < 7 ? 8 : 11; L = P + Z_RLEN;
        }
        if (!ZB(L)) { ZTREE(L + 2, 3, m); len = m + 2; } else if (!ZB(L + 1)) { ZTREE(L + 130, 3, m); len = m + 10; } else { ZTREE(L + 258, 8, m); len = m + 18; }
        if (L == P + Z_LEN) { uint32_t ls = len - 2 > 3 ? 3 : len - 2, sl; ZTREE(P + Z_SLOT + ls * 64, 6, sl); r0 = sl;
            if (sl > 3) { int nb = (int)(sl >> 1) - 1; r0 = (2 | (sl & 1)) << nb; if (sl < 14) { uint16_t *q = P + Z_SPEC + r0 - sl; uint32_t t = 1; for (int i = 0; i < nb; i++) { uint32_t b = (uint32_t)ZB(q + t); t = t << 1 | b; r0 |= b << i; } }
                else { uint32_t v = 0; for (int i = nb - 4; i; i--) { z_norm(&r, &c, &in); r >>= 1; uint32_t b = c >= r; if (b) c -= r; v = v << 1 | b; } r0 += v << 4; uint32_t t = 1; for (int i = 0; i < 4; i++) { uint32_t b = (uint32_t)ZB(P + Z_ALIGN + t); t = t << 1 | b; r0 += b << i; } } } }
        if (r0 >= (uint32_t)pos) { pos = PIC_N; break; }      /* cannot be: a damaged file must not write anywhere else */
        const uint8_t *s = out + pos - 1 - r0; if (len > (uint32_t)(PIC_N - pos)) len = (uint32_t)(PIC_N - pos); for (uint32_t i = 0; i < len; i++) out[pos + (int)i] = s[i]; pos += (int)len;
    }
    s_job.range = r; s_job.code = c; s_job.rep[0] = r0; s_job.rep[1] = r1; s_job.rep[2] = r2; s_job.rep[3] = r3; s_job.in = in; s_job.pos = pos; s_job.state = st; return pos >= PIC_N;
}
static void pic_memory(void) {
    int n = PIC_SLOTS;
#ifdef MOTE_HOST
    if (getenv("BW_SLOTS")) n = atoi(getenv("BW_SLOTS"));      /* BW_SLOTS=0..4: how many there is room for */
#endif
    uint32_t room = mote->arena_free ? mote->arena_free() : 0, own = PROBS * 2 + 8 + PIC_KEEP; while (n > 0 && room < own + (uint32_t)n * (PIC_N + 8)) n--;
    if (n < 1) return; s_prob = mote->alloc(PROBS * 2); if (!s_prob) return; for (s_nslot = 0; s_nslot < n; s_nslot++) { s_slotk[s_nslot] = -1; if (!(s_slot[s_nslot] = mote->alloc(PIC_N))) break; }
}
static int pic_find(int k) { for (int i = 0; i < s_nslot; i++) if (s_slotk[i] == k) return i; return -1; }
static void pic_begin(int k, const int8_t *want, int n) {      /* the place that has been idle longest is given up, but never one that is wanted */
    int b = -1; for (int i = 0; i < s_nslot; i++) { int w = 0; for (int j = 0; j < n; j++) w |= want[j] == s_slotk[i] && want[j] >= 0; if (!w && (b < 0 || s_slotk[i] < 0 || (s_slotk[b] >= 0 && s_slotu[i] < s_slotu[b]))) b = i; }
    if (b < 0) return; s_slotk[b] = -1; s_job.slot = b; s_job.k = k; z_begin(PIC_DATA + PIC_AT[k], s_slot[b]);
}
static void pic_done(void) { s_slotk[s_job.slot] = (int8_t)s_job.k; s_slotu[s_job.slot] = ++s_picuse; s_job.slot = -1; }
/* the dots of a backdrop, or 0 when there is no memory. One that is not ready is made at once */
static const uint8_t *pic(int k) {
    if (!s_nslot) return 0; int i = pic_find(k); if (i < 0) { s_picmiss++; if (s_job.slot < 0 || s_job.k != k) { int8_t w = (int8_t)k; pic_begin(k, &w, 1); }
#ifdef MOTE_HOST
        if (getenv("BW_PIC")) fprintf(stderr, "backdrop %d made at once, %d of %d dots were ready\n", k, s_job.pos, PIC_N);
#endif
        i = s_job.slot; z_go(0, 1); pic_done(); } s_slotu[i] = ++s_picuse; return s_slot[i];
}
/* what may be wanted soon is made in small pieces: called once in every picture */
static void pic_ahead(const int8_t *want, int n, int us) {
    if (!s_nslot) return; if (n > s_nslot) n = s_nslot; uint32_t due = (uint32_t)mote->micros() + (uint32_t)us;
    if (s_job.slot >= 0) { int w = 0; for (int j = 0; j < n; j++) w |= want[j] == s_job.k; if (!w) s_job.slot = -1; }
    for (int j = 0; j < n; j++) { if (want[j] < 0) continue; if (s_job.slot < 0) { if (pic_find(want[j]) >= 0) continue; pic_begin(want[j], want, n); if (s_job.slot < 0) return; } else if (s_job.k != want[j]) continue; if (!z_go(due, 0)) return; pic_done(); if ((int32_t)((uint32_t)mote->micros() - due) >= 0) return; }
}
