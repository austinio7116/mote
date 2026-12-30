/* Pictures: a card is put together from its paper, a picture of the chosen style (decks.h), its number, marks and edge, so that every card can lie on every paper; then laid on the screen, turned over or lit.
 * Everything is flat: areas of one colour, no shading. The colours of the table and the panels belong to the style too. */
#define CW 30
#define CH 42
#define KEY 0xF81F
#define C(r, g, b) MOTE_RGB565(r, g, b)
#define NDECK 5
static const Deck *S = &DECK[0]; static uint8_t s_suits;      /* the inks of the suits, from the options: 0 those of the style, 1 two colours, 2 four colours */
#define INKS (S->ink[s_suits])
#define WHITE (S->white)
#define GOLD  (S->gold)
#define BLUE  (S->blue)
#define RED   (S->red)
#define DIM   (S->dim)
#define NIGHT (S->night)
#define F_M mote->ui_font(MOTE_FONT_MED)
#define F_R mote->ui_font(MOTE_FONT_READ)
#define F_L mote->ui_font(MOTE_FONT_LARGE)
static float s_t;                                       /* seconds since the game was opened */

static inline uint16_t mix(uint16_t a, uint16_t b, int k) {      /* k of 32 parts b */
    uint32_t x = (a | (uint32_t)a << 16) & 0x07E0F81F, y = (b | (uint32_t)b << 16) & 0x07E0F81F; x = (x + (((y - x) * (uint32_t)k) >> 5)) & 0x07E0F81F; return (uint16_t)(x | x >> 16);
}
static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > 128) x1 = 128; if (y1 > 128) y1 = 128; for (; y < y1; y++) for (int i = x; i < x1; i++) fb[y * 128 + i] = c; }
static void shade(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int k) { int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > 128) x1 = 128; if (y1 > 128) y1 = 128; for (; y < y1; y++) for (int i = x; i < x1; i++) fb[y * 128 + i] = mix(fb[y * 128 + i], c, k); }
/* a flat panel with cut corners */
static void panel(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { box(fb, x + 1, y, w - 2, h, c); box(fb, x, y + 1, w, h - 2, c); }
static int text_w(const MoteFont *f, const char *s) { int w = 0; for (; *s; s++) w += f->glyphs[(uint8_t)*s - f->first].adv; return w; }
static int text(uint16_t *fb, const MoteFont *f, const char *s, int x, int y, uint16_t c) { 
#ifdef MOTE_HOST
    if (getenv("TA_CLIP") && *s && (x < 0 || y < 0 || y > 117 || x + text_w(f, s) > 129)) fprintf(stderr, "CLIP %d,%d to %d: %s\n", x, y, x + text_w(f, s), s);
#endif
    return mote->text_font(fb, f, s, x, y, c); }
static void text_c(uint16_t *fb, const MoteFont *f, const char *s, int cx, int y, uint16_t c) { text(fb, f, s, cx - text_w(f, s) / 2, y, c); }
/* words broken at the width; a word that begins with + takes the colour of what it adds: blue for base, red for mult. Returns the y below. */
static int text_wrap(uint16_t *fb, const MoteFont *f, const char *s, int x, int y, int w, int lh, uint16_t c) {
    char q[24]; int px = x; const int sp = f->glyphs[0].adv; uint16_t k = c;
    while (*s) {
        if (*s == '\n') { s++; px = x; y += lh; k = c; continue; }
        if (*s == ' ') { s++; continue; }
        int n = 0; while (s[n] && s[n] != ' ' && s[n] != '\n' && n < 23) { q[n] = s[n]; n++; } q[n] = 0;
        if (q[0] == '+') { const char *a = s + n; while (*a == ' ') a++; k = *a == 'm' ? RED : *a == 'b' ? BLUE : GOLD; } else if (strncmp(q, "base", 4) && strncmp(q, "mult", 4)) k = c;
        const int e = text_w(f, q); if (px > x && px + e > x + w) { px = x; y += lh; }
        if (fb) text(fb, f, q, px, y, k);
        px += e + sp; s += n;
    }
    return y + lh;
}
static char *num(char *o, int v) { char b[12]; int n = 0; if (v < 0) { *o++ = '-'; v = -v; } do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *o++ = b[--n]; *o = 0; return o; }
static char *cat(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }

static inline uint16_t pic_at(const Pic *p, int x, int y) { const int i = y * p->w + x, v = p->ix[i >> 1] >> (i & 1 ? 4 : 0) & 15; return v ? p->pal[v - 1] : KEY; }
static inline uint16_t sg(int x, int y) { return pic_at(&pic_signs, x, y); }
/* one sign from signs.png in its own colours, or in one colour */
static void sign(uint16_t *fb, int sx, int sy, int w, int h, int x, int y, int tint) {
    for (int j = 0; j < h; j++) { if ((unsigned)(y + j) > 127) continue; for (int i = 0; i < w; i++) { const uint16_t c = sg(sx + i, sy + j); if (c != KEY && (unsigned)(x + i) < 128) fb[(y + j) * 128 + x + i] = tint < 0 ? c : (uint16_t)tint; } }
}
enum { MK_PLUS, MK_TIMES, MK_WILD, MK_COIN, MK_CUT, MK_UP, MK_STEEL };

/* ---- one card, 30 x 42 ---- */
static uint8_t s_mk[CW * CH];                            /* what lies on top: 0 paper, 1 picture, 2 number, suit or sign, 3 the coin mark, which stays as it is */
static uint16_t s_cb[CW * CH]; static uint8_t s_faces;      /* 0 one large suit, 1 pips */
enum { PIC_COURT = 0, PIC_JOKER = 12, PIC_TAROT = 21, PIC_UP = 24, PIC_BACK = 25, PIC_ACE = 26, PIC_NUM = 30, PIC_ALL = 34 };
static void cb_pic(int n) {      /* two pixels to a byte; colour 0 lets the paper through */
    const uint8_t *q = S->ix + n * (CW * CH / 2); const uint16_t *pal = S->pal + (s_suits * PIC_ALL + n) * 15; uint16_t *d = s_cb;
    for (int i = 0; i < CW * CH / 2; i++, d += 2) { const int v = q[i], a = v & 15, b = v >> 4; if (a) d[0] = pal[a - 1], s_mk[i * 2] = 1; if (b) d[1] = pal[b - 1], s_mk[i * 2 + 1] = 1; }
    /* the number and suit in the corner, and the large suit of a number card, count as ink: the foil leaves them clean */
    if (n >= PIC_NUM) { for (int i = 0; i < CW * CH; i++) if (s_mk[i]) s_mk[i] = 2; } else if (n < PIC_JOKER || n >= PIC_ACE) for (int y = 3; y < 21; y++) for (int x = 2; x < 10; x++) if (s_mk[y * CW + x]) s_mk[y * CW + x] = 2;
}
static void cb_sign(int sx, int sy, int w, int h, int x, int y, int tint, int turn) { for (int j = 0; j < h; j++) { for (int i = 0; i < w; i++) { const uint16_t c = sg(sx + i, sy + (turn ? h - 1 - j : j)); if (c != KEY && (unsigned)(x + i) < CW && (unsigned)(y + j) < CH) { s_cb[(y + j) * CW + x + i] = tint < 0 ? c : (uint16_t)tint; s_mk[(y + j) * CW + x + i] = 2; } } } }
static void cb_ring(int k, uint16_t c) { for (int i = k; i < CW - k; i++) s_cb[k * CW + i] = s_cb[(CH - 1 - k) * CW + i] = c; for (int j = k; j < CH - k; j++) s_cb[j * CW + k] = s_cb[j * CW + CW - 1 - k] = c; }
/* the paper; what makes a card special is laid over it afterwards (foil.inc) */
enum { PA_PLAIN, PA_BONUS, PA_MULT, PA_WILD, PA_STEEL, PA_COIN, PA_RARE };
static void cb_paper(int t) {
    const uint16_t c = S->paper[t], d = mix(c, INKS[1], 5); uint16_t *p = s_cb; const int weave = S->flags & 2; memset(s_mk, 0, sizeof s_mk);
    for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++) *p++ = weave && !(i & 1) && !(j & 1) ? t ? d : S->weave : c;
}
static void cb_corners(void) { static const uint16_t K[12] = { 0, 1, CW, CW - 1, CW - 2, 2 * CW - 1, (CH - 1) * CW, (CH - 1) * CW + 1, (CH - 2) * CW, CH * CW - 1, CH * CW - 2, (CH - 1) * CW - 1 }; for (int i = 0; i < 12; i++) s_cb[K[i]] = KEY; if (S->flags & 1) { s_cb[CW + 1] = s_cb[2 * CW - 2] = s_cb[(CH - 2) * CW + 1] = s_cb[(CH - 1) * CW - 2] = S->edge; } }
#include "foil.inc"
static const uint8_t PIPS[11][11] = { { 0 }, { 0 }, { 2, 0x20, 0x24 }, { 3, 0x20, 0x22, 0x24 }, { 4, 0x10, 0x30, 0x14, 0x34 }, { 5, 0x10, 0x30, 0x22, 0x14, 0x34 }, { 6, 0x10, 0x30, 0x12, 0x32, 0x14, 0x34 }, { 7, 0x10, 0x30, 0x12, 0x32, 0x14, 0x34, 0x21 }, { 8, 0x10, 0x30, 0x12, 0x32, 0x14, 0x34, 0x21, 0x23 }, { 9, 0x10, 0x30, 0x15, 0x35, 0x16, 0x36, 0x14, 0x34, 0x22 }, { 10, 0x10, 0x30, 0x15, 0x35, 0x16, 0x36, 0x14, 0x34, 0x27, 0x28 } };
static const uint8_t PIPY[9] = { 4, 10, 16, 22, 28, 12, 20, 8, 24 };
static void compose(const Face *f, int ph) {      /* ph: where the card is, so that the light slips over it when it moves */
    int special = PA_PLAIN; uint16_t edge = S->edge;
    if (f->kind == CK_NORMAL) {
        static const uint8_t PAPER[7] = { PA_PLAIN, PA_BONUS, PA_MULT, PA_RARE, PA_WILD, PA_STEEL, PA_COIN }; const int t = PAPER[f->mod.type], r = f->rank_x, s = f->suit_y; const uint16_t k = INKS[s]; cb_paper(t);
        if (r >= 10) cb_pic((r - 10) * 4 + s); else if (r == 0) cb_pic(PIC_ACE + s);
        else {
            if (!s_faces) cb_pic(PIC_NUM + s); else { cb_sign(s * 8, 14, 7, 7, 2, 14, k, 0); const uint8_t *p = PIPS[r + 1]; for (int i = 1; i <= p[0]; i++) { const int y = PIPY[p[i] & 15]; cb_sign(32 + s * 6, 14, 5, 5, 5 + (p[i] >> 4) * 6, y, k, y > 16); } }
            cb_sign(r * 9, 22, r == 9 ? 9 : 8, 9, 2, 3, k, 0);
        }
        static const int8_t MARK[7] = { -1, MK_PLUS, MK_TIMES, -1, MK_WILD, MK_STEEL, MK_COIN }; const int m = MARK[f->mod.type];
        if (m == MK_COIN) {      /* a pale coin with a dark rim and a square hole */
            static const uint16_t COIN[9] = { 0x07C, 0x0FE, 0x1FF, 0x1C7, 0x1C7, 0x1C7, 0x1FF, 0x0FE, 0x07C }, RIM[9] = { 0x07C, 0x082, 0x101, 0x101, 0x101, 0x101, 0x101, 0x082, 0x07C };
            const int x = r >= 10 ? CW - 12 : 2, y = r >= 10 ? CH - 12 : 23;
            for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (j == 0 || j == 8 || (i >= (j == 1 || j == 7) && i <= 8 - (j == 1 || j == 7))) { if ((j == 0 || j == 8) && (i < 2 || i > 6)) continue; const int rim = RIM[j] >> i & 1, hole = !(COIN[j] >> i & 1); s_cb[(y + j) * CW + x + i] = rim || hole ? C(74, 30, 6) : j + i < 7 ? C(255, 252, 214) : C(255, 226, 120); s_mk[(y + j) * CW + x + i] = 3; }
        } else if (m >= 0) { const int x = r >= 10 ? CW - 11 : 2, y = r >= 10 ? CH - 11 : 24; if (r >= 10) for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if ((i % 8 && j % 8) || (i && j && i < 8) ) s_cb[(y - 1 + j) * CW + x - 1 + i] = S->paper[t], s_mk[(y - 1 + j) * CW + x - 1 + i] = 2; cb_sign(m * 8, 42, 7, 7, x, y, m == MK_WILD || m == MK_STEEL ? INKS[1] : -1, 0); }
        special = t;
    } else if (f->kind == CK_JOKER) {
        static const uint8_t PIC[13] = { 0, 0, 1, 2, 0, 0, 0, 7, 3, 8, 6, 5, 4 }; const int t = f->rarity == 0 ? PA_PLAIN : f->rarity == 1 ? PA_STEEL : PA_RARE; cb_paper(t); cb_pic(PIC_JOKER + PIC[f->mod.type]); special = t;
    } else {
        const int up = f->kind == CK_UPGRADE, line = WHITE, y = 32; cb_paper(PA_PLAIN); cb_pic(up ? PIC_UP : PIC_TAROT + f->kind - CK_TAROT_RANK);
        if (up) { cb_sign(104, 64, 3, 7, 10, y, line, 0); cb_sign((f->level_bonus == 1 ? 9 : 1) * 8, 64, f->level_bonus == 1 ? 2 : 4, 7, 15, y, line, 0); }
        else { if (f->kind == CK_TAROT_SUIT) cb_sign(f->param_suit * 8, 14, 7, 7, 3, y, line, 0); else cb_sign(f->param_rank * 8, 64, 7, 7, f->param_rank == 9 ? 3 : 4, y, line, 0);
            cb_sign((f->kind == CK_TAROT_UPRANK ? MK_UP : MK_CUT) * 8, 42, 7, 7, 12, y, line, 0); cb_sign((f->level_bonus > 2 ? 3 : 1) * 8, 64, 4, 7, 22, y, line, 0); }
        if (f->rarity == 2) special = PA_RARE; else if (S->flags & 1) edge = s_cb[CW * 20];
    }
    if (S->flags & 1) cb_ring(0, edge); cb_corners(); foil(special, ph, f->kind);
}
/* lays the made card down. turn: 0 face down .. 1 face up; hl: a gold edge */
static void lay(uint16_t *fb, int x, int y, float turn, int hl) {
    const float a = cosf(turn * 3.14159265f); int w = (int)(CW * fabsf(a) + .5f); if (w < 1) w = 1; if (turn >= 1 || turn <= 0) w = CW; const int h = CH, x0 = x + (CW - w) / 2; const uint16_t c = hl ? GOLD : NIGHT;
    if (x0 > 128 || x0 + w < -1 || y > 128 || y + h < -1) return;
    box(fb, x0 + 2, y - 1, w - 4, 1, c); box(fb, x0 + 2, y + h, w - 4, 1, c); box(fb, x0 - 1, y + 2, 1, h - 4, c); box(fb, x0 + w, y + 2, 1, h - 4, c);
    if (w > 4) for (int k = 0; k < 4; k++) { const int px = k & 1 ? x0 + w - 1 : x0, py = k & 2 ? y + h - 1 : y, dx = k & 1 ? -1 : 1, dy = k & 2 ? -1 : 1; box(fb, px + dx, py, 1, 1, c); box(fb, px, py + dy, 1, 1, c); }
    if (w == CW) { const int i0 = x0 < 0 ? -x0 : 0, i1 = x0 + CW > 128 ? 128 - x0 : CW; for (int j = 0; j < h; j++) { const int py = y + j; if ((unsigned)py > 127) continue; const uint16_t *s = s_cb + j * CW; uint16_t *d = fb + py * 128 + x0; for (int i = i0; i < i1; i++) if (s[i] != KEY) d[i] = s[i]; } return; }
    const int step = (CW << 16) / w;
    for (int j = 0; j < h; j++) { const int py = y + j; if ((unsigned)py > 127) continue; const uint16_t *s = s_cb + j * CW; uint16_t *d = fb + py * 128; int u = step / 2; for (int i = 0; i < w; i++, u += step) { const uint16_t q = s[u >> 16]; if (q != KEY && (unsigned)(x0 + i) < 128) d[x0 + i] = q; } }
}
static void back_make(void) { cb_paper(PA_PLAIN); cb_pic(PIC_BACK); if (S->flags & 1) cb_ring(0, S->edge); cb_corners(); }
static int is_rare(const Face *f) { return f->kind == CK_NORMAL ? f->mod.type == M_RARE : f->rarity == 2; }
static void draw_card(uint16_t *fb, const Card *c, int hl) {
    const int x = (int)floorf(c->x + .5f), y = (int)floorf(c->y - c->bump + .5f); if (x < -31 || x > 129) return;
    if (c->turn < .5f) back_make(); else { compose(&c->f, x + y * 2);
        if (is_rare(&c->f)) { int k = c->turn < 1 ? (int)(30 * (1 - c->turn) * 2) : (int)(c->bump * 5.5f); if (k > 28) k = 28; if (k > 0) for (int i = 0; i < CW * CH; i++) if (s_cb[i] != KEY) s_cb[i] = mix(s_cb[i], 0xFFFF, s_mk[i] == 2 && c->turn >= 1 ? k / 2 : k); } }      /* a rare card flashes as it turns up and as it scores */
    lay(fb, x, y, c->turn, hl);
}
/* the cloth of the table, one flat colour with a quiet pattern of the style */
static void table(uint16_t *fb) {
    const uint16_t a = S->table, b = S->mark; uint16_t *p = fb;
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int q; switch (S->pattern) {
        case 0: q = (x + y) % 6 == 0; break; case 1: q = !((x + y) & 15) || !((x - y) & 15); break; case 2: q = !(y & 7) && ((x >> 3) + (y >> 3)) & 1; break;
        case 3: { const int u = x & 15, v = y & 15; q = (u == 8 && v >= 7 && v <= 9) || (v == 8 && u >= 7 && u <= 9) || !(u | v); } break; default: { const int u = x % 12 - 6, v = y % 12 - 6; q = abs(u) + abs(v) < 2; } } *p++ = q ? b : a; }
}
/* a large number in the figures of the cards, twice their size, gold below and white above */
static void big_num(uint16_t *fb, int v, int cx, int y) {
    char b[12]; num(b, v); const int n = (int)strlen(b); int x = cx - n * 8;
    for (int pass = 0; pass < 2; pass++) { x = cx - n * 8; for (int k = 0; k < n; k++, x += 16) { const int d = b[k] - '0', sx = d >= 2 ? (d - 1) * 9 : d * 9, sy = d >= 2 ? 22 : 32;
        for (int j = 0; j < 18; j++) for (int i = 0; i < 14; i++) { if (sg(sx + i / 2, sy + j / 2) == KEY) continue; const int px = x + i, py = y + j;
            if (!pass) { for (int q = -1; q < 4; q++) for (int p = -1; p < 3; p++) if ((unsigned)(px + p) < 128 && (unsigned)(py + q) < 128) fb[(py + q) * 128 + px + p] = NIGHT; }
            else if ((unsigned)px < 128 && (unsigned)py < 128) fb[py * 128 + px] = GOLD; } } }
}
