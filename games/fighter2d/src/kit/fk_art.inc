/* Drawings: unpacked when first needed and kept for a while, then painted with a set of colours. */
#ifndef FK_HOT      /* on a Thumby Color the busy loops run from memory */
#ifdef MOTE_HOST
#define FK_HOT(n) __attribute__((noinline))
#else
#define FK_HOT(n) __attribute__((noinline, section(".ramtext." #n)))
#endif
#endif
#define FK_SLOT 12288
#ifndef FK_KEEP
#define FK_KEEP 8      /* so many drawings are kept, 12 KB each */
#endif
static uint8_t *fk_room; static struct { const FkChar *c; int16_t pic; uint32_t last; } fk_kept[FK_KEEP]; static uint32_t fk_turn;
static void fk_art_start(void *(*alloc)(uint32_t)) { fk_room = alloc(FK_KEEP * FK_SLOT); memset(fk_kept, 0, sizeof fk_kept); }
/* the opposite of pack() in fkmake.py: every point is guessed from its neighbours, fine bits say whether the guess was right */
static FK_HOT(fk_unpack) void fk_unpack(const uint8_t *in, const uint8_t *odds, uint8_t *out, int w, int h) {
    uint32_t lo = 0, hi = 0xFFFFFFFFu, v = (uint32_t)in[0] << 24 | in[1] << 16 | in[2] << 8 | in[3]; in += 4; static const uint8_t none[512];      /* above the first row; nothing is wider */ const uint8_t *up = none;
#define FK_BIT(k, b) do { const uint32_t mid = lo + ((hi - lo) >> 8) * odds[k]; if (v <= mid) { hi = mid; b = 1; } else { lo = mid + 1; b = 0; } while (!((lo ^ hi) >> 24)) { lo <<= 8; hi = hi << 8 | 255; v = v << 8 | *in++; } } while (0)
    for (int y = 0; y < h; y++, up = out, out += w) {
        int l = 0, ll = 0, ul = 0, u = up[0];
        for (int x = 0; x < w; x++) {
            const int ur = x + 1 < w ? up[x + 1] : 0; int b, p;
            FK_BIT(l * 16 + (l == u) + 2 * (u == ul) + 4 * (u == ur) + 8 * (ll == l), b); p = l;
            if (!b) {
                if (u != l) { FK_BIT(1024 + u * 4 + (ul == l) + 2 * (ur == u), b); p = u; }
                if (!b && ur != l && ur != u) { FK_BIT(1280 + ur, b); p = ur; }
                if (!b) { int n = 1; for (int i = 0; i < 6; i++) { FK_BIT(1344 + l * 64 + n, b); n = n * 2 + b; } p = n & 63; }
            }
            out[x] = (uint8_t)p; ll = l; l = p; ul = u; u = ur;
        }
    }
#undef FK_BIT
}
static const uint8_t *fk_open_pic(const FkChar *c, int pic) {
    int old = 0; fk_turn++;
    for (int i = 0; i < FK_KEEP; i++) { if (fk_kept[i].c == c && fk_kept[i].pic == pic) { fk_kept[i].last = fk_turn; return fk_room + i * FK_SLOT; } if (fk_kept[i].last < fk_kept[old].last) old = i; }
    const FkPic *p = &c->pic[pic]; fk_kept[old].c = c; fk_kept[old].pic = (int16_t)pic; fk_kept[old].last = fk_turn; fk_unpack(c->bits + p->at, c->odds, fk_room + old * FK_SLOT, p->w, p->h); return fk_room + old * FK_SLOT;
}
static FK_HOT(fk_rows) void fk_rows(uint16_t *d, const uint8_t *s, int n, int h, int step, int sw, const uint16_t *col) {
    for (; h > 0; h--, d += 128, s += sw) { const uint8_t *q = s; for (int i = 0; i < n; i++, q += step) { const int c = *q; if (c) d[i] = col[c]; } }
}
/* paints a drawing with the feet at x, y of the picture. face: 1 to the right, -1 to the left. colour: a row of colours, [0] is not used */
static void fk_draw(uint16_t *fb, const FkChar *c, int pic, int x, int y, int face, const uint16_t *colour) {
    const FkPic *p = &c->pic[pic]; int l = face > 0 ? x + p->ox : x - p->ox - p->w, t = y + p->oy, a = l < 0 ? -l : 0, b = l + p->w > 128 ? 128 - l : p->w, r0 = t < 0 ? -t : 0, r1 = t + p->h > 128 ? 128 - t : p->h;
    if (a >= b || r0 >= r1) return;
    const uint8_t *s = fk_open_pic(c, pic); fk_rows(fb + (t + r0) * 128 + l + a, s + r0 * p->w + (face > 0 ? a : p->w - 1 - a), b - a, r1 - r0, face > 0 ? 1 : -1, p->w, colour);
}
/* the camera: the middle between both, a little higher when somebody flies. When they part it draws back: z is the size of the picture, 256 = full. Only whole steps of size stay, the change between two is quick, so nothing flickers */
typedef struct { int32_t x, y; int16_t z; uint8_t step, calm; } FkCam;
static int fk_zoom(const FkCam *m) { return m->z ? m->z : 256; }
static int fk_sx(const FkCam *m, int32_t x) { return (int)(((int64_t)(x - m->x) * fk_zoom(m)) >> 16) + 64; }
static int fk_sy(const FkCam *m, int32_t y, int floor) { return (int)(((int64_t)(y - m->y) * fk_zoom(m)) >> 16) + floor; }
/* reach: how far each drawing goes to the left, to the right and above its feet, in pixels of the stage; the camera frames what is seen, not the feet. room: free height between the bars and the floor */
static void fk_camera(FkCam *m, const FkFight *g, const int (*reach)[3], int room, bool now) {
    int32_t l[2], r[2], top = 0, low = -999 * FK_ONE; for (int w = 0; w < 2; w++) { const FkFighter *f = &g->f[w]; l[w] = f->x - reach[w][0] * FK_ONE; r[w] = f->x + reach[w][1] * FK_ONE; const int32_t t = f->y - reach[w][2] * FK_ONE; if (t < top) top = t; if (f->y > low) low = f->y; }
    /* three sizes: full, half way, the smallest of the rules */
    const int low_z = fk_rules.smallest * 256 / 100, size[3] = { 256, (256 + low_z) / 2, low_z }, d = fk_abs(g->f[0].x - g->f[1].x) >> 8; int want = 0; const int span = ((r[0] > r[1] ? r[0] : r[1]) - (l[0] < l[1] ? l[0] : l[1])) >> 8; while (want < 2 && (span * size[want] / 256 > (want == m->step ? 148 : 142) || d * size[want] / 256 > (want == m->step ? 82 : 78) || ((low - top) >> 8) * size[want] / 256 > room + (want == m->step ? 5 : 1))) want++;      /* too far apart, or one so high above the other that somebody would be cut */
    if (low_z == 256) want = 0;
    if (now) { m->step = (uint8_t)want; m->z = (int16_t)size[want]; m->calm = 0; } else if (want > m->step) { m->step = (uint8_t)want; m->calm = 0; } else if (want < m->step) { if (++m->calm > 75) { m->step = (uint8_t)want; m->calm = 0; } } else m->calm = 0;
    const int go = size[m->step] - m->z; m->z = (int16_t)(m->z + fk_clamp(go, -7, 7)); const int z = m->z;
    int32_t x = ((l[0] < l[1] ? l[0] : l[1]) + (r[0] > r[1] ? r[0] : r[1])) / 2, y = top + room * 256 / z * FK_ONE; const int edge = (fk_rules.half + fk_rules.past - 64 * 256 / z) * FK_ONE;      /* it looks past the wall, so nobody is cut there */
    if (y > 0) y = 0;
    const FkFighter *under = &g->f[g->f[1].y > g->f[0].y]; const int32_t keep = (under->state == FK_ATTACK && g->f[under == &g->f[0]].state != FK_ATTACK ? 16 : 14) * 256 / z * FK_ONE;
    if (y < low - keep) y = low - keep;      /* and never loses the lower one */
    const int wide = 124 * 256 / z * FK_ONE, mid = 62 * 256 / z * FK_ONE;
    if ((r[0] > r[1] ? r[0] : r[1]) - (l[0] < l[1] ? l[0] : l[1]) > wide) for (int w = 0; w < 2; w++) if (fk_is_stunned(&g->f[w]) && !fk_is_stunned(&g->f[!w]) && !(fk_move(&g->f[!w]) && fk_move(&g->f[!w])->kind == FK_SUPER)) x = g->f[w].x < g->f[!w].x ? l[w] + mid : r[w] - mid;      /* too wide for both: the one who is hit is seen whole, but a super shows both */
    const int half = (g->f[0].x + g->f[1].x) / 2, slack = (52 * 256 / z - (d < 104 * 256 / z ? d / 2 : 52 * 256 / z)) * FK_ONE; x = fk_clamp(x, half - slack, half + slack);      /* the feet of both are always well inside */
    x = fk_clamp(x, -edge, edge);
    if (now) { m->x = x; m->y = y; } else { m->x += (x - m->x) / 4; m->y += (y - m->y) / (y > m->y ? 6 : 2); }
}
