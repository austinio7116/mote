/* Demonstead — the building pieces (part of land.c): stairs, half blocks, arches, window frames, curtains,
 * bed, books, sloped roofs; the railings are drawn later, in front of the explorer. A tile holds only what the
 * piece is and which way it faces; ends, corners, hems, sills, posts and ridges come from the tiles beside it. */
#include "pieces_a.h"
#include "pieces_b.h"
#include "pieces_c.h"
#include "pieces_art.inc"

static MoteImage s_green; static uint16_t s_green_pal[16];     /* the same curtains in green */
static uint16_t s_tone[3][6];                                  /* tones of a wood, clay, stone arch */
static void pieces_init(void) {
    s_green = pieces_b_img; s_green.palette = s_green_pal;
    for (int i = 0; i < 16; i++) {
        uint16_t c = i < (int)(sizeof pieces_b_pal / 2) ? pieces_b_pal[i] : 0; int r = c >> 11, g = (c >> 5) & 63, b = c & 31;
        if (r > 6 && g < r && b < r && r - b > 4 && g < 22 && g * 2 < r * 3 / 2 + 6 && b * 2 > r / 2)          /* the four reds */
            c = r < 11 ? MOTE_RGB565(20, 52, 40) : r < 17 ? MOTE_RGB565(32, 80, 56) : r < 23 ? MOTE_RGB565(56, 116, 76) : MOTE_RGB565(100, 160, 104);
        s_green_pal[i] = c == pieces_b_img.key ? c : LIT(c);
    }
    static const uint8_t k[3] = { B_PLANK, B_CLAY, B_STONE };
    for (int m = 0; m < 3; m++) for (int i = 0; i < 6; i++) s_tone[m][i] = LIT(k_built[k[m]][i]);
}
#define PUT(x, y, c) do { int x_ = (x), y_ = (y); if ((unsigned)x_ < MOTE_FB_W && y_ >= y0 && y_ < y1) fb[y_ * MOTE_FB_W + x_] = LIT(c); } while (0)
static const uint16_t k_wd[5] = { MOTE_RGB565(72, 40, 24), MOTE_RGB565(112, 72, 40), MOTE_RGB565(152, 104, 56), MOTE_RGB565(192, 136, 80), MOTE_RGB565(232, 184, 128) };
static const uint16_t k_st[6] = { MOTE_RGB565(48, 48, 64), MOTE_RGB565(80, 80, 104), MOTE_RGB565(104, 112, 128), MOTE_RGB565(128, 136, 152), MOTE_RGB565(152, 160, 176), MOTE_RGB565(200, 208, 216) };

/* ------------------------------------------------------------------ window frames ---- */
/* 1 wood, 2 lead: a frame stands here, or something else does with glass behind it and a frame beside it, so
 * a curtain, a lamp or a table in front of a window does not cut a hole in the bars */
static int frame_at(int c, int r) {
    uint8_t t = fg_at(c, r);
    if (t == T_FRAME_WOOD || t == T_FRAME_LEAD) return t - T_FRAME_WOOD + 1;
    if (!t || filled(c, r) || BG_WALL(bg_at(c, r)) != W_GLASS) return 0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { uint8_t n = fg_at(c + x, r + y); if (n == T_FRAME_WOOD || n == T_FRAME_LEAD) return n - T_FRAME_WOOD + 1; }
    return IS_CURTAIN(t) ? 1 : 0;
}
static int curt_form(uint8_t t) { return (t - T_CURT_RED) & 3; }
static void draw_frame(uint16_t *fb, int c, int r, int kind, int sx, int sy, int y0, int y1) {
    int N = frame_at(c, r - 1), E = frame_at(c + 1, r), S = frame_at(c, r + 1), W = frame_at(c - 1, r);
    if (kind == 2) {                                           /* lead: small panes on the slant, in a dressed stone edge */
        for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) {
            int a = (c * 8 + u + r * 8 + v) & 7, b = (c * 8 + u - r * 8 - v) & 7;
            if (a == 7 || b == 0) PUT(sx + u, sy + v, k_st[a == 7 && b == 0 ? 3 : 1]);
        }
        for (int k = 0; k < 8; k++) {
            if (!W) { PUT(sx, sy + k, k_st[4]); PUT(sx + 1, sy + k, k_st[1]); }
            if (!E) { PUT(sx + 6, sy + k, k_st[3]); PUT(sx + 7, sy + k, k_st[1]); }
        }
        for (int k = 0; k < 8; k++) {
            if (!N) { PUT(sx + k, sy, k_st[4]); PUT(sx + k, sy + 1, k_st[1]); }
            if (!S) { PUT(sx + k, sy + 6, k_st[5]); PUT(sx + k, sy + 7, k_st[2]); }
        }
        return;
    }
    for (int k = 0; k < 8; k++) {
        if (E) PUT(sx + 7, sy + k, k_wd[2]);
        if (S) PUT(sx + k, sy + 7, k_wd[2]);
    }
    if (E && S) PUT(sx + 7, sy + 7, k_wd[3]);
    for (int k = 0; k < 8; k++) {
        if (!W) { PUT(sx, sy + k, k_wd[3]); PUT(sx + 1, sy + k, k_wd[1]); }
        if (!E) { PUT(sx + 6, sy + k, k_wd[3]); PUT(sx + 7, sy + k, k_wd[1]); }
    }
    for (int k = 0; k < 8; k++) {
        if (!N) { PUT(sx + k, sy, k_wd[3]); if (k || W) PUT(sx + k, sy + 1, k_wd[1]); }
        if (!S) { PUT(sx + k, sy + 6, k_wd[4]); PUT(sx + k, sy + 7, k_wd[1]); }
    }
    if (!N) {                                                  /* a pole runs from one open curtain to the other */
        int a = 1, b = 1;
        while (a < 6 && (fg_at(c - a, r) == T_FRAME_WOOD || fg_at(c - a, r) == T_FRAME_LEAD)) a++;
        while (b < 6 && (fg_at(c + b, r) == T_FRAME_WOOD || fg_at(c + b, r) == T_FRAME_LEAD)) b++;
        uint8_t l = fg_at(c - a, r), q = fg_at(c + b, r);
        if (IS_CURTAIN(l) && curt_form(l) == 0 && IS_CURTAIN(q) && curt_form(q) == 1)
            for (int k = 0; k < 8; k++) { PUT(sx + k, sy, MOTE_RGB565(248, 220, 112)); PUT(sx + k, sy + 1, MOTE_RGB565(136, 88, 16)); }
    }
}

/* ----------------------------------------------------------------------- curtains ---- */
static void draw_curtain(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    const MoteImage *im = t >= T_CURT_GREEN ? &s_green : &pieces_b_img;
    int form = curt_form(t), below = 0;
    uint8_t up = fg_at(c, r - 1);
    if (form == 2) {                                           /* the drape along the top */
        int l = fg_at(c - 1, r) == t, q = fg_at(c + 1, r) == t;
        mote->blit(fb, im, sx, sy, (l && q ? 5 : l ? 6 : q ? 4 : 7) * 8, 0, 8, 8, 0, y0, y1);
        return;
    }
    while (below < 3 && fg_at(c, r + 1 + below) == t) below++;
    if (form == 3) mote->blit(fb, im, sx, sy, (below ? 0 : 16) + (c & 1) * 8, 8, 8, 8, 0, y0, y1);
    else mote->blit(fb, im, sx, sy, (below > 2 ? 0 : below == 2 ? 1 : below == 1 ? 2 : 3) * 8, 0, 8, 8, form ? MOTE_SPR_HFLIP : 0, y0, y1);
    if (up != t && !(IS_CURTAIN(up) && curt_form(up) == 2))    /* the pole */
        for (int k = 0; k < 8; k++) { PUT(sx + k, sy, MOTE_RGB565(248, 220, 112)); PUT(sx + k, sy + 1, MOTE_RGB565(136, 88, 16)); }
}

/* ------------------------------------------------------------------------- arches ---- */
static void draw_arch(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    int k = t - T_ARCH, m = k >> 3, right = (k >> 2) & 1, part = k & 3, s = right ? -1 : 1;
    int cc = part == 2 ? c - s : c, cr = part == 3 ? r - 1 : r;                       /* the corner of the piece */
    int kind = m == 0 ? B_PLANK : m == 1 ? B_CLAY : B_STONE;
    const uint16_t *pal = s_tone[m];
    if (!filled(cc - s, cr) && !filled(cc, cr - 1)) {          /* in a window or an open wall: filled up like the wall round it */
        int w = BG_WALL(bg_at(cc - s, cr)); if (w != W_WOOD && w < W_CLAYBRICK) w = BG_WALL(bg_at(cc, cr - 1));
        if (w == W_WOOD) { kind = B_BOARD; pal = s_backpal[2]; }
        else if (w >= W_CLAYBRICK) { kind = w == W_CLAYBRICK ? B_CLAY : B_STONE; pal = s_backpal[w - W_CLAYBRICK]; }
    }
    const uint32_t *a = k_arch[(m == 0 ? 8 : 0) + right * 4 + part];
    for (int v = 0; v < 8; v++)
        for (int u = 0; u < 8; u++) {
            int q = (a[v] >> (u * 4)) & 15; if (!q) continue;
            PUT(sx + u, sy + v, q == 7 ? pal[s_built[kind][(r * 8 + v) & 63][(c * 8 + u) & 63]] : s_tone[m][q - 1]);
        }
}

/* -------------------------------------------------------------------- half blocks ---- */
static int half_at(int c, int r) { uint8_t t = fg_at(c, r); return IS_HALF(t) ? 1 + HALF_HIGH(t) : 0; }
static void draw_half(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    int hi = HALF_HIGH(t), m = (t - T_HALF_WOOD_L) >> 1, kind = m == 0 ? B_PLANK : m == 1 ? B_CLAY : B_STONE;
    int up = !filled(c, r - 1) && !(hi && half_at(c, r - 1) == 1), dn = hi || (!filled(c, r + 1) && half_at(c, r + 1) != 2);
    int lf = !filled(c - 1, r) && half_at(c - 1, r) != hi + 1, rt = !filled(c + 1, r) && half_at(c + 1, r) != hi + 1;
    if (!hi) up = 1;
    for (int k = 0; k < 4; k++) {
        int v = k + (hi ? 0 : 4);
        for (int u = 0; u < 8; u++) {
            int i = s_built[kind][(r * 8 + v) & 63][(c * 8 + u) & 63];
            if (kind == B_STONE && hi && k == 3) i = 1;
            if (up && k == 0) i = 5; else if (dn && k == 3) i = 0;
            else if (rt && u == 7) i = i > 2 ? i - 2 : 0; else if (lf && u == 0) i = i < 4 && i ? i + 1 : i;
            else if (up && k == 1 && kind == B_PLANK && i > 3) i = 3;
            PUT(sx + u, sy + v, k_built[kind][i]);
        }
    }
}

/* ------------------------------------------------------------------------- stairs ---- */
/* part 0: the tile itself; 1: the underside, which reaches into the tile below */
static void draw_stair(uint16_t *fb, uint8_t t, int part, int sx, int sy, int y0, int y1) {
    mote->blit(fb, &pieces_a_img, sx, sy, STAIR_UP(t) ? 48 : 56, (t >= T_STAIR_STONE_U ? 16 : 0) + part * 8, 8, 8, 0, y0, y1);
}

/* ------------------------------------------------------------------- sloped roofs ---- */
static int slope_in(int k, int part, int u, int v) {           /* is this pixel roof? k: 0..3 45, 4..7 steep, 8..11 low */
    int q = u < 4 ? u : 7 - u;
    switch (k) {
    case 0: return v >= 7 - u;            case 1: return v >= u;
    case 2: return v >= 7 - q;            case 3: return v >= q;
    case 4: return u >= (part ? 4 : 0) + ((7 - v) >> 1);      case 5: return 7 - u >= (part ? 4 : 0) + ((7 - v) >> 1);
    case 6: return v >= 6 - 2 * q;        case 7: return v >= 2 * q + 1;
    case 8: return v >= (part ? 0 : 4) + ((7 - u) >> 1);      case 9: return v >= (part ? 0 : 4) + (u >> 1);
    case 10: return v >= 7 - (q >> 1);    default: return v >= q >> 1;
    }
}
/* the inner side of a roof: roof above it and on its outer side. The same line, with the roof on the other side of it */
static int slope_under(int c, int r, int k) {
    if ((k & 3) > 1) return 0;
    if (k >= 4 && k < 8) r -= !piece_part(c, r, (uint8_t)(T_SLOPE + k));               /* from the top of the pair */
    return filled(c, r - 1) && (k >= 8 || filled(k & 1 ? c + 1 : c - 1, r));
}
static void slope_mask(int c, int r, uint8_t m[8]) {
    uint8_t t = fg_at(c, r);
    if (!IS_SLOPE(t)) { memset(m, filled(c, r) ? 255 : 0, 8); return; }
    int k = t - T_SLOPE, p = piece_part(c, r, t), inv = slope_under(c, r, k);
    for (int v = 0; v < 8; v++) { m[v] = 0; for (int u = 0; u < 8; u++) m[v] |= (uint8_t)((slope_in(k, p, u, v) != inv) << u); }
}
static int masonry(int c, int r) { uint8_t t = fg_at(c, r); return t == T_WOOD || t == T_BRICK_CLAY || t == T_BRICK_STONE; }
static void draw_slope(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    uint8_t q[24 + 1], w[8], e[8];                             /* rows of the tile above, this one, the one below */
    slope_mask(c, r - 1, q); slope_mask(c, r, q + 8); slope_mask(c, r + 1, q + 16);
    slope_mask(c - 1, r, w); slope_mask(c + 1, r, e);
    int k = t - T_SLOPE, bx = (c * 8) % 48;
    #define IN(u, v) ((u) < 0 ? w[v] >> 7 & 1 : (u) > 7 ? e[v] & 1 : q[8 + (v)] >> (u) & 1)
    for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) {
        if (!IN(u, v)) continue;
        int i = s_built[B_ROOF][(r * 8 + v) & 63][bx + u];
        int up = !(q[7 + v] >> u & 1), dn = !(q[9 + v] >> u & 1), lf = !IN(u - 1, v), rt = !IN(u + 1, v);
        if (up || (lf && !dn)) i = 5; else if (dn) i = 0; else if (rt) i = k >= 4 && k < 8 && !slope_under(c, r, k) ? 4 : i > 2 ? i - 2 : i ? 1 : 0;
        else if (!(q[6 + v] >> u & 1)) i = 1;
        PUT(sx + u, sy + v, k_built[B_ROOF][i]);
    }
    #undef IN
    /* lead in the joints: up a wall or chimney, and along the bottom of a valley */
    uint8_t R = fg_at(c + 1, r), L = fg_at(c - 1, r); int f = k & 3;
    for (int v = 0; v < 8; v++) {
        if ((f == 0 || f == 2) && masonry(c + 1, r) && q[8 + v] >> 7 & 1) PUT(sx + 7, sy + v, k_st[(q[7 + v] >> 7 & 1) ? 2 : 5]);
        if ((f == 1 || f == 2) && masonry(c - 1, r) && q[8 + v] & 1) PUT(sx, sy + v, k_st[(q[7 + v] & 1) ? 3 : 5]);
    }
    int a = f == 1 && IS_SLOPE(R) && ((R - T_SLOPE) & 3) == 0 ? 7 : f == 0 && IS_SLOPE(L) && ((L - T_SLOPE) & 3) == 1 ? 0 : f == 3 ? 3 : -1;
    if (a >= 0) for (int n = 0; n <= (f == 3); n++) {
        int v = 0; while (v < 8 && !(q[8 + v] >> (a + n) & 1)) v++;
        for (int j = 0; j < 2 && v + j < 8; j++) PUT(sx + a + n, sy + v + j, k_st[j ? 1 : 4]);
    }
}

/* ------------------------------------------------------------------------ bookcase ---- */
static void draw_books(uint16_t *fb, int c, int r, int sx, int sy, int y0, int y1) {
    int N = fg_at(c, r - 1) == T_BOOKCASE, E = fg_at(c + 1, r) == T_BOOKCASE, S = fg_at(c, r + 1) == T_BOOKCASE, W = fg_at(c - 1, r) == T_BOOKCASE;
    mote->blit(fb, &pieces_c_img, sx, sy, ((c + r * 5 + (r >> 1)) & 7) * 8, (r & 1) * 8, 8, 8, 0, y0, y1);
    for (int k = 0; k < 8; k++) {
        if (!S) { PUT(sx + k, sy + 6, k_wd[3]); PUT(sx + k, sy + 7, k_wd[1]); }
        if (!N) { PUT(sx + k, sy, k_wd[4]); PUT(sx + k, sy + 1, k_wd[2]); PUT(sx + k, sy + 2, k_wd[0]); }
    }
    for (int k = N ? 0 : 1; k < 8; k++) {
        if (!W) { PUT(sx, sy + k, k_wd[3]); PUT(sx + 1, sy + k, k_wd[1]); }
        if (!E) { PUT(sx + 6, sy + k, k_wd[3]); PUT(sx + 7, sy + k, k_wd[1]); }
    }
}

/* ----------------------------------------------------------------------- railings ---- */
/* 0 none, 1 level, 2 rising to the right, 3 falling */
static int rail_at(int c, int r) {
    if (!IS_RAIL(fg_at(c, r))) return 0;
    uint8_t b = fg_at(c, r + 1);
    return IS_STAIR(b) ? STAIR_UP(b) ? 2 : 3 : 1;
}
static void draw_rail(uint16_t *fb, int c, int r, int sx, int sy, int y0, int y1) {
    const MoteImage *im = &pieces_a_img;
    int form = rail_at(c, r), fy = fg_at(c, r) == T_RAIL_STONE ? 16 : 0, pw = fy ? 4 : 3;
    if (form == 1) {                                           /* it runs on into its own kind, a wall, a post or a door */
        #define ON(cc) (rail_at(cc, r) == 1 || filled(cc, r) || fg_at(cc, r) == T_DOOR_C || fg_at(cc, r) == T_BEAM)
        int l = ON(c - 1), q = ON(c + 1);
        mote->blit(fb, im, sx, sy, (l && q ? (!(c & 3) && rail_at(c - 1, r) == 1 && rail_at(c - 2, r) == 1 && rail_at(c + 1, r) == 1 && rail_at(c + 2, r) == 1 ? 0 : 1) : l ? 2 : q ? 0 : 3) * 8, fy, 8, 8, 0, y0, y1);
        #undef ON
        return;
    }
    int d = form == 2 ? 1 : -1;                                /* d: the side that lies higher */
    mote->blit(fb, im, sx, sy, form == 2 ? 32 : 40, fy, 8, 12, 0, y0, y1);
    int hi = rail_at(c + d, r - 1) == form || rail_at(c + d, r) == 1, lo = rail_at(c - d, r + 1) != 0;
    if (!lo) mote->blit(fb, im, d > 0 ? sx : sx + 8 - pw, sy + 4, d > 0 ? 0 : 24 - pw, fy, pw, 8, 0, y0, y1);
    if (!hi) mote->blit(fb, im, d > 0 ? sx + 8 - pw : sx, sy, d > 0 ? 24 - pw : 0, fy, pw, 8, 0, y0, y1);
}
void player_draw_asleep(uint16_t *fb);
void pieces_front(uint16_t *fb) {
    player_draw_asleep(fb);
    for (int r = g_cam_y / TILE - 1; r <= (g_cam_y + MOTE_FB_H - 1) / TILE; r++)
        for (int c = g_cam_x / TILE; c <= (g_cam_x + MOTE_FB_W - 1) / TILE; c++)
            if (IS_RAIL(fg_at(c, r))) draw_rail(fb, c, r, c * TILE - g_cam_x, r * TILE - g_cam_y, 0, MOTE_FB_H);
}

/* everything but the railings, with the tile's back wall already painted */
static void cell_piece(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    uint8_t up = fg_at(c, r - 1);
    if (IS_STAIR(up) && !filled(c, r)) draw_stair(fb, up, 1, sx, sy, y0, y1);
    if (!t) return;
    int f = frame_at(c, r);
    if (f) draw_frame(fb, c, r, f, sx, sy, y0, y1);
    if (t < T_RAIL_WOOD) return;
    if (IS_STAIR(t)) draw_stair(fb, t, 0, sx, sy, y0, y1);
    else if (IS_HALF(t)) draw_half(fb, c, r, t, sx, sy, y0, y1);
    else if (IS_ARCH(t)) draw_arch(fb, c, r, t, sx, sy, y0, y1);
    else if (IS_CURTAIN(t)) draw_curtain(fb, c, r, t, sx, sy, y0, y1);
    else if (t == T_BOOKCASE) draw_books(fb, c, r, sx, sy, y0, y1);
    else if (IS_SLOPE(t)) draw_slope(fb, c, r, t, sx, sy, y0, y1);
    else if (t == T_BED_L || t == T_BED_R) {
        int c0 = c, r0 = r;
        while (c0 > 0 && fg_at(c0 - 1, r) == t) c0--;
        while (r0 < WROWS - 1 && fg_at(c, r0 + 1) == t) r0++;
        mote->blit(fb, &pieces_b_img, sx, sy, (t == T_BED_R ? 32 : 0) + ((c - c0) & 3) * 8, 24 - ((r0 - r) & 1) * 8, 8, 8, 0, y0, y1);
    }
}
