/* TerraMote 2 — the ground, cave walls, grass and tree trunks.
 *
 * Every natural block is drawn here instead of from an 8 pixel tile sheet: the
 * material comes from a 64x64 picture sampled by WORLD position (assets/land.png,
 * made by design/make_land.py), so neighbouring blocks join into one piece of
 * ground. Where a block meets the open its edge is worn away and shaded, where
 * two materials meet the harder one breaks into the softer one, and the cave
 * wall behind falls into the shadow of the blocks in front of it.
 * Runs inside the background pass, so both cores share it. */
#include "terra.h"
#include <string.h>
#include "land.h"
#include "ores.h"
#include "bark.h"
#include "tiles_roof.tiles.h"

/* the 64 entry edge outlines, sampled by world position (values are pixels) */
static const uint8_t k_top[64] = {
    0,0,0,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0,1,1,0,0,0,0,1,0,0,0,0,0,1,1,
    1,0,0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,1,1,1,0,0,0,0,1,0,0,0,0,0 };
static const uint8_t k_side[64] = {
    0,0,1,1,1,2,1,1,0,0,0,1,1,0,0,1,2,2,1,1,0,0,1,1,0,0,0,1,1,2,1,0,
    0,1,1,1,0,0,1,2,2,1,1,0,0,0,1,0,0,1,1,2,1,1,0,0,1,1,1,0,0,1,1,0 };
static const uint8_t k_under[64] = {
    1,1,0,0,1,2,2,1,0,0,1,1,2,1,1,0,0,1,1,1,2,2,2,1,1,0,0,0,1,1,0,1,
    1,2,2,1,0,0,1,1,1,0,0,1,2,1,1,1,0,0,0,1,2,2,1,1,0,1,1,0,0,1,2,1 };
static const uint8_t k_join[64] = {
    1,2,2,3,3,2,1,1,0,1,1,2,3,4,3,2,2,1,0,0,1,1,2,2,3,3,2,2,1,1,2,3,
    4,3,2,1,1,0,0,1,2,3,3,2,2,1,1,2,2,3,2,1,0,1,1,2,3,3,4,3,2,1,1,0 };
static const uint8_t k_grass[64] = {
    3,3,2,2,3,4,3,2,2,3,3,4,4,3,2,2,3,5,4,3,2,2,3,3,2,3,4,3,3,2,2,3,
    4,3,2,2,3,3,5,4,3,2,3,3,2,2,3,4,4,3,2,3,3,2,2,4,5,3,2,2,3,3,4,3 };
static const uint8_t k_blade[64] = {              /* grass standing up into the cell above */
    0,1,0,2,0,0,1,0,1,3,0,0,0,1,2,0,0,1,0,0,2,1,0,0,1,0,3,1,0,0,0,1,
    0,2,0,1,0,0,0,1,2,0,0,0,1,0,1,0,0,3,1,0,0,2,0,0,1,0,0,1,0,2,0,0 };

/* tile -> material row in land.png; 255 = not ground */
static const uint8_t k_mat[T_COUNT] = {
    [T_AIR] = 255, [T_DIRT] = 0, [T_GRASS] = 0, [T_STONE] = 1, [T_WOOD] = 255, [T_TRUNK] = 255, [T_LEAF] = 255,
    [T_SAND] = 2, [T_SNOW] = 3, [T_EBON] = 4, [T_CLAY] = 5,
    [T_COPPER] = 1, [T_IRON] = 1, [T_GOLD] = 1, [T_DEMONITE] = 1,
    [T_ASH] = 6, [T_HELLSTONE] = 6, [T_OBSIDIAN] = 7,
    [T_TORCH] = 255, [T_WORKBENCH] = 255, [T_FURNACE] = 255, [T_ANVIL] = 255, [T_CHEST] = 255,
    [T_DOOR_C] = 255, [T_DOOR_O] = 255, [T_PLATFORM] = 255, [T_ALTAR] = 255, [T_MUSH] = 255, [T_FLOWER] = 255,
    [T_SAPLING] = 255, [T_TABLE] = 255, [T_CHAIR] = 255, [T_LANTERN] = 255, [T_FIREPLACE] = 255, [T_CHAIN] = 255,
    [T_ROOF] = 255, [T_BEAM] = 255, [T_BRICK_CLAY] = 255, [T_BRICK_STONE] = 255,
    [T_RAIL_WOOD ... T_COUNT - 1] = 255,
};
/* which material breaks into which where they meet: the higher number wins */
static const uint8_t k_rank[8] = { 1, 4, 0, 2, 5, 3, 2, 6 };
static const uint8_t k_wallmat[W_COUNT] = { 255, 0, 1, 255, 4, 6, 3, 255, 255, 255 };

#define SOLID(t) (g_tiles[t].solid == 1)
static inline int filled(int c, int r) {          /* a full block: covers the wall, stops an edge */
    uint8_t t = fg_at(c, r);
    return SOLID(t) && t != T_DOOR_C;
}
int land_is(uint8_t t) { return t < T_COUNT && k_mat[t] != 255; }

/* 0..4: how light the texture of a material is at a world pixel (lava uses it) */
int land_idx_at(int mat, int wx, int wy) {
    uint16_t c = land_pal[land_idx[(mat << 12) | ((wy & 63) << 6) | (wx & 63)]];
    int y = ((c >> 5) & 63);
    return y < 13 ? 0 : y < 17 ? 1 : y < 21 ? 2 : 3;
}

/* wall shades of the ground palette: 0 = open wall, 3 = right under a block */
static uint16_t s_wallpal[4][256];
static uint16_t scale565(uint16_t c, int m) {     /* m/16, keeps the "not lit" mark clear */
    int r = ((c >> 11) & 31) * m >> 4, g = ((c >> 5) & 63) * m >> 4, b = (c & 31) * m >> 4;
    if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
    return LIT((uint16_t)((r << 11) | (g << 5) | b));
}
static void built_init(void);
void land_init(void) {
    static const uint8_t lv[4] = { 134, 106, 80, 56 };         /* of 256 */
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 256; i++) {
            uint16_t c = land_pal[i < (int)(sizeof land_pal / 2) ? i : 0];
            int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
            int y = (r * 2 + g * 2 + b * 2) / 6;              /* a little greyer and cooler than the block */
            r = (r * 3 + y / 1 * 1) >> 2; g = (g * 3 + y * 2 * 1) >> 2; b = (b * 3 + y + 3) >> 2;
            r = r * lv[k] >> 8; g = g * lv[k] >> 8; b = b * (lv[k] + 8) >> 8;
            s_wallpal[k][i] = LIT((uint16_t)((r << 11) | (g << 5) | b));
        }
    built_init();
}

static const uint16_t *grass_ramp(int biome) {
    static const uint16_t g[4][5] = {
        { MOTE_RGB565(150,224,88), MOTE_RGB565(92,184,64), MOTE_RGB565(56,140,56), MOTE_RGB565(36,98,50), MOTE_RGB565(30,70,40) },
        { MOTE_RGB565(214,240,240), MOTE_RGB565(150,204,204), MOTE_RGB565(92,156,160), MOTE_RGB565(60,112,120), MOTE_RGB565(44,80,90) },
        { MOTE_RGB565(206,216,104), MOTE_RGB565(168,178,72), MOTE_RGB565(126,140,58), MOTE_RGB565(92,102,48), MOTE_RGB565(70,74,40) },
        { MOTE_RGB565(206,136,226), MOTE_RGB565(152,88,190), MOTE_RGB565(112,60,150), MOTE_RGB565(78,42,112), MOTE_RGB565(54,30,80) },
    };
    return g[biome & 3];
}
int land_grassy(int c, int r) {
    uint8_t t = fg_at(c, r);
    return (t == T_DIRT || t == T_GRASS) && r <= ROW_DIRT_END + 8 && r <= world_surface_row(c) + 3;
}

/* the natural wall behind one pixel; returns 0 where there is none */
static inline uint16_t wall_px(int mat, int wx, int wy, int shade) {
    unsigned i = (unsigned)((mat << 12) | (((wy + 29) & 63) << 6) | ((wx + 17) & 63));
    return s_wallpal[shade][land_idx[i]];
}

/* how deep in the shadow of the blocks around it a wall pixel lies (0..3).
 * Light comes from above and the left, so blocks above and to the left throw
 * the longer shadow. */
static inline int wall_shade(int nb, int u, int v) {
    int s = 0;
    if (nb & 1)  s = 3 - (v >> 1);                             /* block above */
    if (nb & 4)  { int k = 3 - u; if (k > s) s = k; }           /* block left */
    if (nb & 2)  { int k = u - 5; if (k > s) s = k; }           /* block right */
    if (nb & 8)  { int k = v - 5; if (k > s) s = k; }           /* block below */
    if (nb & 16) { int k = 3 - ((u + v) >> 1); if (k > s) s = k; }
    if (nb & 32) { int k = 2 - ((7 - u + v) >> 1); if (k > s) s = k; }
    return s < 0 ? 0 : s > 3 ? 3 : s;
}

static void cell_wall(uint16_t *fb, int c, int r, int sx, int sy, int y0, int y1) {
    uint8_t w = BG_WALL(g_bgm[r * WCOLS + c]);
    if (!w || w >= W_COUNT) return;
    int mat = k_wallmat[w];
    int nb = 0;
    if (filled(c, r - 1)) nb |= 1;
    if (filled(c + 1, r)) nb |= 2;
    if (filled(c - 1, r)) nb |= 4;
    if (filled(c, r + 1)) nb |= 8;
    if (!nb || !(nb & 5)) {
        if (filled(c - 1, r - 1)) nb |= 16;
        if (filled(c + 1, r - 1)) nb |= 32;
    } else { if (!(nb & 1) && filled(c + 1, r - 1)) nb |= 32; if (!(nb & 4) && !(nb & 1) && filled(c - 1, r - 1)) nb |= 16; }
    if (mat == 255) {                                          /* built wall: its own art, same shadow */
        fx_built_wall(fb, c, r, w, y0, y1);
        if (!nb) return;
        for (int v = 0; v < 8; v++) {
            int y = sy + v; if (y < y0 || y >= y1) continue;
            uint16_t *p = fb + y * MOTE_FB_W + sx;
            for (int u = 0; u < 8; u++) {
                if ((unsigned)(sx + u) >= MOTE_FB_W) continue;
                int s = wall_shade(nb, u, v);
                if (s && !(w == W_GLASS && (p[u] & GLOW_BIT))) p[u] = scale565(p[u], 16 - s * 3);
            }
        }
        return;
    }
    /* ragged end where the wall stops at the open sky */
    int open = 0;
    #define NOWALL(cc, rr) (!BG_WALL(bg_at(cc, rr)) && !filled(cc, rr))
    if (NOWALL(c, r - 1)) open |= 1;
    if (NOWALL(c + 1, r)) open |= 2;
    if (NOWALL(c - 1, r)) open |= 4;
    if (NOWALL(c, r + 1)) open |= 8;
    for (int v = 0; v < 8; v++) {
        int y = sy + v; if (y < y0 || y >= y1) continue;
        uint16_t *p = fb + y * MOTE_FB_W + sx;
        int wy = r * 8 + v;
        for (int u = 0; u < 8; u++) {
            if ((unsigned)(sx + u) >= MOTE_FB_W) continue;
            int wx = c * 8 + u, s = nb ? wall_shade(nb, u, v) : 0;
            if (open) {
                int d = 9;
                if (open & 1) { int k = v - k_side[wx & 63]; if (k < d) d = k; }
                if (open & 2) { int k = 7 - u - k_side[(wy + 9) & 63]; if (k < d) d = k; }
                if (open & 4) { int k = u - k_side[wy & 63]; if (k < d) d = k; }
                if (open & 8) { int k = 7 - v - k_side[(wx + 9) & 63]; if (k < d) d = k; }
                if (d < 0) continue;
                if (d == 0 && s < 2) s = 2;
            }
            p[u] = wall_px(mat, wx, wy, s);
        }
    }
}

/* small things on cave ceilings and floors: hanging stone, roots, tufts of grass.
 * They are part of the picture only; the hash keeps them the same every time. */
static void cell_trim(uint16_t *fb, int c, int r, int sx, int sy, int y0, int y1) {
    if (land_grassy(c, r + 1)) {                               /* grass blades */
        const uint16_t *g = grass_ramp(world_biome(c));
        for (int u = 0; u < 8; u++) {
            int x = sx + u; if ((unsigned)x >= MOTE_FB_W) continue;
            int h = k_blade[(c * 8 + u) & 63];
            for (int k = 0; k < h; k++) {
                int y = sy + 7 - k;
                if (y >= y0 && y < y1) fb[y * MOTE_FB_W + x] = LIT(k == h - 1 ? g[0] : k ? g[1] : g[2]);
            }
        }
        return;
    }
    uint8_t up = fg_at(c, r - 1);
    if (r < ROW_SURFACE_MIN || !land_is(up) || BG_LIQ(bg_at(c, r))) return;
    unsigned h = mote__at_hash(c * 3 + 1, r);
    int m = k_mat[up];
    if (m == 0 || m == 2 || m == 5) {                          /* roots out of the soil */
        if (m != 0 || (h & 3)) return;
        int u = 1 + ((h >> 4) & 3), len = 3 + ((h >> 7) & 3);
        for (int k = 0; k < len; k++) {
            int x = sx + u + (((h >> (10 + k)) & 1) ? k >> 1 : (k + 1) >> 1), y = sy + k;
            if (y >= y0 && y < y1 && (unsigned)x < MOTE_FB_W)
                fb[y * MOTE_FB_W + x] = LIT(k > len - 2 ? MOTE_RGB565(72, 48, 32) : MOTE_RGB565(112, 78, 50));
        }
        return;
    }
    if ((h & 7) > 2) return;                                   /* hanging stone */
    int u0 = (h >> 4) & 3, len = 3 + ((h >> 7) & 3), wid = 3 + ((h >> 9) & 1);
    for (int k = 0; k < len; k++) {
        int w = wid - k * wid / len; if (w < 1) w = 1;
        int y = sy + k; if (y < y0 || y >= y1) continue;
        for (int q = 0; q < w; q++) {
            int x = sx + u0 + ((wid - w) >> 1) + q; if ((unsigned)x >= MOTE_FB_W) continue;
            uint16_t col = land_pal[land_idx[(m << 12) | (((r * 8 + k) & 63) << 6) | ((c * 8 + q + 5) & 63)]];
            fb[y * MOTE_FB_W + x] = scale565(col, q == 0 ? 17 : q == w - 1 ? 9 : 13);
        }
    }
}

static void cell_trunk(uint16_t *fb, int c, int r, int sx, int sy, int y0, int y1) {
    int base = fg_at(c, r + 1) != T_TRUNK, top = fg_at(c, r - 1) != T_TRUNK;
    int bio = world_biome(c), row = bio == 3 ? 2 : (int)(mote__at_hash(c, 3) & 1);
    for (int v = top ? -4 : 0; v < 8; v++) {                  /* the top reaches up into the crown */
        int y = sy + v; if (y < y0 || y >= y1) continue;
        int yy = base ? 32 + v : ((r * 8 + v) & 31);          /* 40 high: 32 of bark, 8 of root */
        if (base && v < 0) yy = (r * 8 + v) & 31;
        for (int u = 0; u < 8; u++) {
            int x = sx + u; if ((unsigned)x >= MOTE_FB_W) continue;
            uint16_t p = mote_img_texel(&bark_img, row * 8 + u, yy);
            if (p != bark_img.key) fb[y * MOTE_FB_W + x] = p;
        }
    }
}

static inline uint16_t lift(uint16_t c, int k) {              /* k = -3..3 steps of edge light */
    static const uint8_t f[7] = { 7, 10, 13, 16, 19, 22, 25 };
    return k ? scale565(c, f[k + 3]) : c;
}

static void cell_ground(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    int mat = k_mat[t];
    const uint8_t *tex = land_idx + (mat << 12);
    /* neighbours: open air on N E S W and the four corners */
    int N = !filled(c, r - 1), E = !filled(c + 1, r), S = !filled(c, r + 1), W = !filled(c - 1, r);
    int NE = 0, SE = 0, SW = 0, NW = 0;
    if (!N && !E) NE = !filled(c + 1, r - 1);
    if (!S && !E) SE = !filled(c + 1, r + 1);
    if (!S && !W) SW = !filled(c - 1, r + 1);
    if (!N && !W) NW = !filled(c - 1, r - 1);
    /* harder neighbours break into this block */
    int jn = -1, je = -1, js = -1, jw = -1, rk = k_rank[mat], m2;
    #define HARDER(var, cc, rr, op) if (!op) { m2 = k_mat[fg_at(cc, rr)]; if (m2 != 255 && m2 != mat && k_rank[m2] > rk) var = m2; }
    HARDER(jn, c, r - 1, N) HARDER(je, c + 1, r, E) HARDER(js, c, r + 1, S) HARDER(jw, c - 1, r, W)
    int ore = t == T_COPPER ? 0 : t == T_IRON ? 1 : t == T_GOLD ? 2 : t == T_DEMONITE ? 3 : t == T_HELLSTONE ? 4 : -1;
    int open = N | E | S | W | NE | SE | SW | NW, join = (jn >= 0) | (je >= 0) | (js >= 0) | (jw >= 0);
    int xa = sx < 0 ? -sx : 0, xb = sx > MOTE_FB_W - 8 ? MOTE_FB_W - sx : 8;
    int wx0 = c * 8, wy0 = r * 8;

    if (!open && !join && ore < 0) {                           /* inside the ground: a straight copy */
        for (int v = 0; v < 8; v++) {
            int y = sy + v; if (y < y0 || y >= y1) continue;
            uint16_t *p = fb + y * MOTE_FB_W + sx;
            const uint8_t *q = tex + (((wy0 + v) & 63) << 6);
            for (int u = xa; u < xb; u++) p[u] = land_pal[q[(wx0 + u) & 63]];
        }
        return;
    }
    if (open) cell_wall(fb, c, r, sx, sy, y0, y1);             /* shows through the worn edge */
    int grass = (N | E | W) && land_grassy(c, r);
    const uint16_t *gr = grass ? grass_ramp(world_biome(c)) : 0;
    int stamp = ore >= 0 ? (int)(mote__at_hash(c, r) & 7) : 0;
    for (int v = 0; v < 8; v++) {
        int y = sy + v; if (y < y0 || y >= y1) continue;
        uint16_t *p = fb + y * MOTE_FB_W + sx;
        int wy = wy0 + v;
        for (int u = xa; u < xb; u++) {
            int wx = wx0 + u;
            int dN = 99, dE = 99, dS = 99, dW = 99;
            if (N) dN = v - k_top[wx & 63];
            if (W) dW = u - k_side[wy & 63];
            if (E) dE = 7 - u - k_side[(wy + 29) & 63];
            if (S) dS = 7 - v - k_under[wx & 63];
            if ((dN | dE | dS | dW) < 0) continue;
            if (N) { if (W && u + v < 2) continue; if (E && 7 - u + v < 2) continue; }
            if (S) { if (W && u + 7 - v < 4) continue; if (E && 14 - u - v < 4) continue; }
            uint16_t col;
            /* grass sits on the top and hangs a little way down the open sides */
            if (gr) {
                int dep = k_grass[wx & 63], g = -1;
                if (N && dN < dep) g = dN == 0 ? 0 : dN == 1 ? 1 : dN < dep - 1 ? 2 : 3;
                if (W && v < 5 + (k_grass[wy & 63] & 1) && dW < 2) { int k = dW ? 2 : 1; if (g < 0 || k < g) g = k; }
                if (E && v < 5 + (k_grass[wy & 63] & 1) && dE < 2) { int k = dE ? 3 : 3; if (g < 0) g = k; }
                if (NW && u + v < 2) g = 2;
                if (NE && 7 - u + v < 2) g = 3;
                if (g >= 0) { p[u] = LIT(gr[g]); continue; }
                if (N && dN == dep) { p[u] = scale565(land_pal[tex[((wy & 63) << 6) | (wx & 63)]], 11); continue; }
            }
            int m = -1;
            if (join) {
                if (jn >= 0 && v < k_join[wx & 63]) m = jn;
                else if (js >= 0 && 7 - v < k_join[(wx + 21) & 63]) m = js;
                else if (jw >= 0 && u < k_join[(wy + 7) & 63]) m = jw;
                else if (je >= 0 && 7 - u < k_join[(wy + 40) & 63]) m = je;
            }
            col = land_pal[(m >= 0 ? land_idx + (m << 12) : tex)[((wy & 63) << 6) | (wx & 63)]];
            if (ore >= 0 && m < 0) {
                uint8_t o = ores_idx[(ore * 8 + v) * 64 + stamp * 8 + u];
                uint16_t oc = ores_pal[o];
                if (oc != ores_img.key) { p[u] = oc; continue; }
            }
            if (open) {
                int k = 0;
                if (dN == 0) k = 2; else if (dN == 1) k = 1;
                if (dW == 0 && k < 1) k = 1;
                if (dE == 0) k -= 2; else if (dE == 1) k -= 1;
                if (dS == 0) k -= 3; else if (dS == 1) k -= 2; else if (dS == 2) k -= 1;
                if (NW && u + v < 1) k = 1;
                if ((SE && 14 - u - v < 2) || (SW && u + 7 - v < 1)) k = -2;
                if (k < -3) k = -3;
                col = lift(col, k);
            }
            p[u] = col;
        }
    }
}

/* ------------------------------------------------------- things people build ----
 * Planks, bricks, dressed stone and roof tiles are laid by world position, so a
 * wall reads as one piece of work: whole bricks, long boards, rows of shingles.
 * Outer corners of roofs and brickwork are cut to a slope; the outline of the cut
 * is the only thing taken from the tile sheet. */
enum { B_PLANK, B_CLAY, B_STONE, B_ROOF, B_BOARD, B_KINDS };       /* B_BOARD: the back wall of planks */
static const uint16_t k_built[4][6] = {      /* joint, dark, shade, face, light, edge light */
    { MOTE_RGB565(84,50,30), MOTE_RGB565(124,80,44), MOTE_RGB565(160,108,58), MOTE_RGB565(188,134,76), MOTE_RGB565(214,164,100), MOTE_RGB565(240,204,144) },
    { MOTE_RGB565(92,54,46), MOTE_RGB565(130,58,40), MOTE_RGB565(160,74,48), MOTE_RGB565(184,90,58), MOTE_RGB565(208,116,76), MOTE_RGB565(240,164,120) },
    { MOTE_RGB565(48,50,66), MOTE_RGB565(82,86,106), MOTE_RGB565(108,114,134), MOTE_RGB565(130,136,154), MOTE_RGB565(158,164,180), MOTE_RGB565(204,210,220) },
    { MOTE_RGB565(70,24,36), MOTE_RGB565(108,34,40), MOTE_RGB565(146,48,44), MOTE_RGB565(176,64,50), MOTE_RGB565(204,92,64), MOTE_RGB565(240,150,104) },
};
/* the patterns repeat every 64 pixels (shingles 48) and are worked out once */
#define B_W(k) ((k) == B_ROOF ? 48 : 64)
static uint8_t s_built[B_KINDS][64][64];
static int built_make(int kind, int wx, int wy) {
    switch (kind) {
    case B_PLANK: {                                            /* boards four high, 24 to 40 long */
        int row = wy >> 2, v = wy & 3, x = (wx + (int)(mote__at_hash(row, 5) & 31)) & 63, in = x & 31;
        unsigned h = mote__at_hash(x >> 5, row);
        if (v == 3) return 0;
        if (in == 0) return 1;
        if (v == 1 && (in == 2 || in == 30)) return 1;         /* nails */
        int k = 3 + ((h >> 3) % 3 == 0) - ((h >> 3) % 3 == 1);
        if (v == 0) return k + 1;
        if (v == 2 && in > 5 + (int)(h & 7) && in < 14 + (int)((h >> 6) & 7)) return k - 1;     /* grain */
        return k; }
    case B_CLAY: {                                             /* bricks 8 by 4, every other row shifted */
        int row = wy >> 2, v = wy & 3, x = (wx + ((row & 1) << 2)) & 63, u = x & 7;
        unsigned h = mote__at_hash(x >> 3, row);
        if (v == 3 || u == 7) return 0;
        int k = 3 - ((h & 7) < 2) + ((h & 7) == 7);
        return v == 0 ? k + 1 : u == 6 || v == 2 ? k - 1 : k; }
    case B_STONE: {                                            /* dressed blocks 8 high, long and short */
        int row = wy >> 3, v = wy & 7, x = (wx + (row & 1) * 9) & 63, in = x & 31, w = in < 18 ? 18 : 14, u = in < 18 ? in : in - 18;
        unsigned h = mote__at_hash((x >> 5) * 2 + (in >= 18), row);
        if (v == 7 || u == w - 1) return 0;
        if ((v == 0 || v == 6) && (u == 0 || u == w - 2)) return 1;
        int k = 3 - ((h & 3) == 0);
        if (v == 0 || u == 0) return k + 1;
        if (v == 6 || u == w - 2) return k - 1;
        if (((h >> 4) & 3) == 0 && v == 3 && u > 3 && u < 7) return k - 1;       /* a chip */
        return k; }
    case B_BOARD: {                                            /* wide old boards, end to end */
        int row = wy >> 3, v = wy & 7, x = (wx + row * 13) & 63, in = x & 31;
        unsigned h = mote__at_hash(x >> 5, row);
        if (v == 7 || in == 0) return 0;
        if (v == 0) return 3;
        if ((v == 2 + (int)((h >> 2) & 1) && in > (int)((h >> 5) & 7) && in < 14 + (int)((h >> 8) & 7)) || (v == 5 && in > 12 + (int)((h >> 11) & 7) && in < 27)) return 1;
        return 2 + (int)(h & 1) * 0; }
    default: {                                                 /* round-ended tiles, each row over the next */
        int row = wy >> 2, v = wy & 3, x = (wx + (row & 1) * 3) % 48, u = x % 6;
        unsigned h = mote__at_hash(x / 6, row);
        if (v == 3) return u == 0 || u == 5 ? 0 : 1 + (u == 2);
        if (u == 5) return 1;
        int k = 3 - ((h & 3) == 0);
        return v == 0 ? 1 + (u == 1 || u == 2) : u == 1 ? k + 1 : u == 4 ? k - 1 : k; }
    }
}
static uint16_t s_backpal[3][6];                              /* clay, stone and boards seen behind the room: dim */
static void pieces_init(void);
static void built_init(void) {
    for (int k = 0; k < B_KINDS; k++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < B_W(k); x++) s_built[k][y][x] = (uint8_t)built_make(k, x, y);
    static const uint16_t bd[6] = { MOTE_RGB565(54, 36, 28), MOTE_RGB565(82, 56, 36), MOTE_RGB565(96, 66, 42), MOTE_RGB565(114, 80, 50), MOTE_RGB565(120, 84, 52), 0 };
    for (int i = 0; i < 6; i++) {
        s_backpal[0][i] = scale565(k_built[B_CLAY][i], 8);
        s_backpal[1][i] = LIT(scale565(k_built[B_STONE][i], 8) + 2);
        s_backpal[2][i] = LIT(bd[i]);
    }
    pieces_init();
}
/* a built wall seen behind the room. which: 0 clay, 1 stone, 2 boards; open:
 * sides that end in the open air (1 n, 2 e, 4 s, 8 w) */
void land_built_wall(uint16_t *fb, int c, int r, int which, int open, int y0, int y1) {
    int kind = which == 0 ? B_CLAY : which == 1 ? B_STONE : B_BOARD, sx = c * 8 - g_cam_x;
    const uint16_t *pal = s_backpal[which];
    int xa = sx < 0 ? -sx : 0, xb = sx > MOTE_FB_W - 8 ? MOTE_FB_W - sx : 8;
    for (int v = 0; v < 8; v++) {
        int y = r * 8 + v - g_cam_y; if (y < y0 || y >= y1) continue;
        const uint8_t *q = &s_built[kind][(r * 8 + v) & 63][(c * 8) & 63];
        uint16_t *p = fb + y * MOTE_FB_W + sx;
        for (int u = xa; u < xb; u++) p[u] = pal[q[u]];
        if (!open) continue;
        if (((open & 1) && v == 0) || ((open & 4) && v == 7)) for (int u = xa; u < xb; u++) p[u] = pal[v ? 0 : 4];
        if ((open & 8) && xa == 0) p[0] = pal[4];
        if ((open & 2) && xb == 8) p[7] = pal[0];
    }
}
#include "pieces.inc"
static void cell_built(uint16_t *fb, int c, int r, uint8_t t, int sx, int sy, int y0, int y1) {
    int kind = t == T_WOOD ? B_PLANK : t == T_BRICK_CLAY ? B_CLAY : t == T_BRICK_STONE ? B_STONE : B_ROOF;
    static const int8_t nb[8][2] = { {0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1} };
    int m = 0, fx = 0, fy = 0;
    for (int k = 0; k < 8; k++) if (filled(c + nb[k][0], r + nb[k][1])) m |= 1 << k;
    if (kind != B_PLANK) { int cell = tiles_roof_at.lut[m]; fx = (cell & 7) * 8; fy = (cell >> 3) * 8; }
    int square = kind == B_PLANK;                             /* a corner that carries or meets a new piece stays square */
    if (kind == B_CLAY || kind == B_STONE) {
        uint8_t up = fg_at(c, r - 1), l = fg_at(c - 1, r), q = fg_at(c + 1, r);
        square = (up >= T_RAIL_WOOD && !(IS_HALF(up) && HALF_HIGH(up))) || IS_HALF(l) || IS_HALF(q) || IS_STAIR(l) || IS_STAIR(q);
    }
    int bx = (c * 8) % B_W(kind), xa = sx < 0 ? -sx : 0, xb = sx > MOTE_FB_W - 8 ? MOTE_FB_W - sx : 8;
    const uint16_t *pal = k_built[kind];
    if ((m & 0x55) == 0x55 && (kind == B_PLANK || m == 255)) {     /* inside the work: a straight copy */
        for (int v = 0; v < 8; v++) {
            int y = sy + v; if (y < y0 || y >= y1) continue;
            const uint8_t *q = &s_built[kind][(r * 8 + v) & 63][bx];
            uint16_t *p = fb + y * MOTE_FB_W + sx;
            for (int u = xa; u < xb; u++) p[u] = LIT(pal[q[u]]);
        }
        return;
    }
    #define CUT(uu, vv) (!square && mote_img_texel(&tiles_roof_img, fx + (uu), fy + (vv)) == tiles_roof_img.key)
    for (int v = 0; v < 8; v++) {
        int y = sy + v; if (y < y0 || y >= y1) continue;
        for (int u = 0; u < 8; u++) {
            int x = sx + u; if ((unsigned)x >= MOTE_FB_W || CUT(u, v)) continue;
            int i = s_built[kind][(r * 8 + v) & 63][bx + u];
            int up = v ? CUT(u, v - 1) : !(m & 1), dn = v < 7 ? CUT(u, v + 1) : !(m & 16);
            int lf = u ? CUT(u - 1, v) : !(m & 64), rt = u < 7 ? CUT(u + 1, v) : !(m & 4);
            if (up) i = 5; else if (dn) i = 0; else if (rt) i = i > 2 ? i - 2 : i ? 1 : 0; else if (lf) i = i < 4 && i ? i + 1 : i;
            if (kind == B_ROOF && !up && !dn && (v > 1 ? CUT(u, v - 2) : v == 1 ? !(m & 1) : 0)) i = 1;     /* shadow under the ridge */
            fb[y * MOTE_FB_W + x] = LIT(k_built[kind][i]);
        }
    }
    #undef CUT
}

/* everything behind the engine's own tiles and sprites, for screen rows y0..y1 */
void land_draw(uint16_t *fb, int y0, int y1) {
    int r0 = (y0 + g_cam_y) / TILE, r1 = (y1 - 1 + g_cam_y) / TILE;
    int c0 = g_cam_x / TILE, c1 = (g_cam_x + MOTE_FB_W - 1) / TILE;
    if (r1 > WROWS - 1) r1 = WROWS - 1;
    if (c1 > WCOLS - 1) c1 = WCOLS - 1;
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++) {
            uint8_t t = g_fgm[r * WCOLS + c];
            int sx = c * TILE - g_cam_x, sy = r * TILE - g_cam_y;
            if (k_mat[t] != 255) { cell_ground(fb, c, r, t, sx, sy, y0, y1); continue; }
            if (!(SOLID(t) && t != T_DOOR_C && t != T_ROOF && t != T_BRICK_CLAY && t != T_BRICK_STONE && !IS_SLOPE(t))) {
                cell_wall(fb, c, r, sx, sy, y0, y1);
                if (!SOLID(t)) cell_trim(fb, c, r, sx, sy, y0, y1);
            }
            if (t == T_WOOD || t == T_ROOF || t == T_BRICK_CLAY || t == T_BRICK_STONE) cell_built(fb, c, r, t, sx, sy, y0, y1);
            else cell_piece(fb, c, r, t, sx, sy, y0, y1);
        }
    /* trunks last: their tops reach into the cell above */
    for (int r = r0; r <= r1 + 1 && r < WROWS; r++)
        for (int c = c0; c <= c1; c++)
            if (g_fgm[r * WCOLS + c] == T_TRUNK)
                cell_trunk(fb, c, r, c * TILE - g_cam_x, r * TILE - g_cam_y, y0, y1);
}

/* what would stand there, in its own picture: put into the map for a moment, drawn, taken out again */
void land_ghost(uint16_t *fb, uint8_t what, int wall, int c, int r, int ok) {
    static uint16_t keep[24 * 32]; uint8_t was[8], q8[8]; int8_t at[8][2]; int n = 1, a0 = 0, a1 = 0, b0 = 0, b1 = 0;
    at[0][0] = at[0][1] = 0; q8[0] = what;
    if (!wall) n = piece_cells(what, at, q8);
    for (int i = 0; i < n; i++) {
        if (at[i][0] < a0) a0 = at[i][0]; if (at[i][0] > a1) a1 = at[i][0]; if (at[i][1] < b0) b0 = at[i][1]; if (at[i][1] > b1) b1 = at[i][1];
    }
    int x0 = (c + a0) * TILE - g_cam_x, y0 = (r + b0) * TILE - g_cam_y, W = (a1 - a0 + 1) * 8, H = (b1 - b0 + 1) * 8;
    if (c + a0 < 0 || c + a1 >= WCOLS || r + b0 < 0 || r + b1 >= WROWS) return;
    #define INFB(x, y) ((unsigned)(x) < MOTE_FB_W && (unsigned)(y) < MOTE_FB_H)
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) keep[v * 32 + u] = INFB(x0 + u, y0 + v) ? fb[(y0 + v) * MOTE_FB_W + x0 + u] : 0;
    uint8_t *m = wall ? g_bgm : g_fgm;
    #define CELL(i) m[(r + at[i][1]) * WCOLS + c + at[i][0]]
    for (int i = 0; i < n; i++) { was[i] = CELL(i); if (wall) CELL(i) = (uint8_t)((was[i] & 0xF0) | what); else if (!was[i]) CELL(i) = q8[i]; }
    const struct MoteAutotile *rules = wall ? 0 : tile_rules(what);
    for (int i = 0; i < n; i++) {
        int cc = c + at[i][0], rr = r + at[i][1], sx = cc * TILE - g_cam_x, sy = rr * TILE - g_cam_y; uint8_t t = q8[i];
        if (sx <= -8 || sx >= MOTE_FB_W || sy <= -8 || sy >= MOTE_FB_H || (!wall && was[i])) continue;
        if (wall) cell_wall(fb, cc, rr, sx, sy, 0, MOTE_FB_H);
        else if (IS_RAIL(t)) draw_rail(fb, cc, rr, sx, sy, 0, MOTE_FB_H);
        else if (t >= T_RAIL_WOOD) cell_piece(fb, cc, rr, t, sx, sy, 0, MOTE_FB_H);
        else if (k_mat[t] != 255) cell_ground(fb, cc, rr, t, sx, sy, 0, MOTE_FB_H);
        else if (rules) {
            int k = mote_autotile_mask(g_fgm, WCOLS, WROWS, cc, rr, t, rules->edge_is_solid), cell = rules->lut[k], tpr = rules->sheet->w / rules->tile_w;
            mote->blit(fb, rules->sheet, sx, sy, cell % tpr * rules->tile_w, cell / tpr * rules->tile_h, rules->tile_w, rules->tile_h, rules->xform[k], 0, MOTE_FB_H);
        } else cell_built(fb, cc, rr, t, sx, sy, 0, MOTE_FB_H);
    }
    for (int i = 0; i < n; i++) CELL(i) = was[i];
    #undef CELL
    uint16_t tint = ok ? MOTE_RGB565(96, 232, 104) : MOTE_RGB565(240, 40, 40);
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) {
        if (!INFB(x0 + u, y0 + v)) continue;
        uint16_t *p = &fb[(y0 + v) * MOTE_FB_W + x0 + u], q = *p;
        if (q == keep[v * 32 + u] && !wall) continue;
        *p = ok ? (uint16_t)(((q >> 1) & 0x7BEF) + ((q >> 2) & 0x39E7) + ((tint >> 2) & 0x39E7)) : (uint16_t)(((q >> 1) & 0x7BEF) + ((tint >> 1) & 0x7BEF));
    }
    #undef INFB
}

/* a piece of turf for the menus */
void land_strip(uint16_t *fb, int x, int y, int w, int h, int mat) {
    const uint16_t *g = grass_ramp(0);
    for (int u = 0; u < w; u++) {
        int sx = x + u; if ((unsigned)sx >= MOTE_FB_W) continue;
        int dep = k_grass[u & 63], b = k_blade[(u + 5) & 63];
        for (int k = 1; k <= b; k++) if (y - k >= 0) fb[(y - k) * MOTE_FB_W + sx] = g[k == b ? 0 : 1];
        for (int v = 0; v < h && y + v < MOTE_FB_H; v++)
            fb[(y + v) * MOTE_FB_W + sx] = v < dep ? g[v > 3 ? 3 : v] : land_pal[land_idx[(mat << 12) | ((v & 63) << 6) | (u & 63)]];
    }
}
