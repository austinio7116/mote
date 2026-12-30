/* TerraMote — lighting, sky/parallax background, wall layer, liquid overlay,
 * particles and floating damage text. */
#include "terra.h"
#include <math.h>

Part  g_part[MAX_PART];
FText g_ftext[MAX_FTEXT];

/* ------------------------------------------------------------ light grid ----
 * A window of tile lights around the camera, rebuilt every frame. Each cell
 * holds four lights side by side in one word: red, green and blue from torches,
 * lava and the like, and the open sky's light in the top byte. 16 steps to one
 * of the original's 15 levels. All four spread together: a step costs 16
 * through air and 48 through blocks (23 and 68 across a corner, which makes the
 * pools of light round). */
#define LW 44
#define LH 40
static uint32_t s_light[LW * LH];
static uint8_t  s_block[LW * LH];
static int s_lc0, s_lr0;                 /* window origin (tile coords) */
static uint8_t s_lm[18 * 18][3];         /* the same for the cells on the screen, as multipliers (128 = as painted) */
static int s_mc0, s_mr0;

#if defined(__ARM_FEATURE_DSP) && __ARM_FEATURE_DSP
#include <arm_acle.h>
static inline uint32_t spread(uint32_t have, uint32_t from, uint32_t cost) {
    uint32_t v = __uqsub8(from, cost);
    __usub8(v, have);                    /* sets a flag for each byte where v >= have */
    return __sel(v, have);
}
#else
static inline uint32_t spread(uint32_t have, uint32_t from, uint32_t cost) {
    uint32_t o = 0;
    for (int k = 0; k < 32; k += 8) {
        int f = (int)((from >> k) & 255) - (int)((cost >> k) & 255), h = (int)((have >> k) & 255);
        if (f > h) h = f;
        o |= (uint32_t)h << k;
    }
    return o;
}
#endif
#define L4(r, g, b, s) ((uint32_t)(r) | (uint32_t)(g) << 8 | (uint32_t)(b) << 16 | (uint32_t)(s) << 24)
static const uint32_t k_glow[T_COUNT] = {                     /* colour of each tile's own light */
    [T_GOLD] = L4(16, 14, 4, 0),       [T_DEMONITE] = L4(22, 12, 34, 0),  [T_HELLSTONE] = L4(88, 38, 14, 0),
    [T_TORCH] = L4(222, 186, 136, 0),   [T_FURNACE] = L4(112, 72, 28, 0),  [T_ALTAR] = L4(58, 18, 66, 0),
    [T_MUSH] = L4(26, 96, 118, 0),     [T_LANTERN] = L4(212, 188, 148, 0),[T_FIREPLACE] = L4(228, 184, 126, 0),
};

static inline int sun_level(void) {                           /* 0..15, as the spawning rules know it */
    float t = g_time, s;
    if (t < 0.04f)       s = 0.35f + 0.65f * (t / 0.04f);          /* dawn */
    else if (t < 0.56f)  s = 1.0f;                                  /* day */
    else if (t < 0.62f)  s = 1.0f - 0.80f * ((t - 0.56f) / 0.06f);  /* dusk */
    else if (t < 0.96f)  s = 0.20f;                                 /* night (moon) */
    else                 s = 0.20f + 0.15f * ((t - 0.96f) / 0.04f);
    return (int)(s * 15.0f + 0.5f);
}

void fx_light_update(void) {
    s_lc0 = g_cam_x / TILE - (LW - 16) / 2;
    s_lr0 = g_cam_y / TILE - (LH - 16) / 2;
    /* seed */
    for (int j = 0; j < LH; j++) {
        int r = s_lr0 + j;
        for (int i = 0; i < LW; i++) {
            int c = s_lc0 + i;
            uint32_t v = 0; uint8_t blk = 0;
            if ((unsigned)c < WCOLS && (unsigned)r < WROWS) {
                uint8_t t = g_fgm[r * WCOLS + c], b = g_bgm[r * WCOLS + c];
                int sr = world_surface_row(c);
                v = k_glow[t];
                blk = g_tiles[t].solid == 1;
                if (BG_IS_LAVA(b) && BG_LIQ(b)) { int k = 8 + BG_LIQ(b); v = spread(v, L4(k * 15, k * 9, k * 4, 0), 0); }
                if (r < sr && (!BG_WALL(b) || BG_WALL(b) == W_GLASS)) v |= L4(0, 0, 0, 240);
                else if (r <= sr && r >= sr - 1 && !blk) v |= L4(0, 0, 0, 240);       /* the surface cell itself */
                if (r >= ROW_HELL - 6) v = spread(v, L4(62, 26, 14, 0), 0);           /* glow of the underworld */
            }
            s_light[j * LW + i] = v; s_block[j * LW + i] = blk;
        }
    }
    /* a faint glow around the player so unlit caves are scary, not unplayable */
    if (g_state != GS_TITLE) {
        int pi = px_c(g_pl.x) - s_lc0, pj = ((int)g_pl.y - 8) / TILE - s_lr0;
        if (pi >= 0 && pi < LW && pj >= 0 && pj < LH)
            s_light[pj * LW + pi] = spread(s_light[pj * LW + pi], L4(94, 90, 82, 0), 0);
    }
    for (int k = 0; k < 16; k++) {                    /* the fire in a demon lights its own hide and the ground before it */
        float x, y; int l = boss_light(k, &x, &y); if (!l) continue;
        int pi = px_c(x) - s_lc0, pj = (int)y / TILE - s_lr0;
        if (pi >= 0 && pi < LW && pj >= 0 && pj < LH) s_light[pj * LW + pi] = spread(s_light[pj * LW + pi], l == 1 ? L4(190, 128, 84, 0) : l == 3 ? L4(150, 172, 138, 0) : L4(128, 104, 100, 0), 0);
    }
    /* two rounds of forward and backward passes over the eight neighbours */
    static const uint32_t near_[2] = { 0x10101010u, 0x30303030u }, corner[2] = { 0x17171717u, 0x44444444u };
    for (int round = 0; round < 2; round++) {
        for (int j = 0; j < LH; j++) {
            uint32_t *p = &s_light[j * LW]; const uint8_t *k = &s_block[j * LW];
            for (int i = 0; i < LW; i++) {
                uint32_t v = p[i], n = near_[k[i]], d = corner[k[i]];
                if (i) v = spread(v, p[i - 1], n);
                if (j) {
                    v = spread(v, p[i - LW], n);
                    if (i) v = spread(v, p[i - LW - 1], d);
                    if (i < LW - 1) v = spread(v, p[i - LW + 1], d);
                }
                p[i] = v;
            }
            for (int i = LW - 2; i >= 0; i--) p[i] = spread(p[i], p[i + 1], near_[k[i]]);
        }
        for (int j = LH - 1; j >= 0; j--) {
            uint32_t *p = &s_light[j * LW]; const uint8_t *k = &s_block[j * LW];
            for (int i = LW - 1; i >= 0; i--) {
                uint32_t v = p[i], n = near_[k[i]], d = corner[k[i]];
                if (i < LW - 1) v = spread(v, p[i + 1], n);
                if (j < LH - 1) {
                    v = spread(v, p[i + LW], n);
                    if (i < LW - 1) v = spread(v, p[i + LW + 1], d);
                    if (i) v = spread(v, p[i + LW - 1], d);
                }
                p[i] = v;
            }
            for (int i = 1; i < LW; i++) p[i] = spread(p[i], p[i - 1], near_[k[i]]);
        }
    }
    /* multipliers for the cells the screen can see: sky light times the colour
     * of the hour, plus the coloured lights, both on a curve that lifts the
     * half-dark a little and lets a torch burn slightly brighter than daylight */
    static uint8_t curve[256];
    if (!curve[255]) for (int i = 0; i < 256; i++) {
        float x = i / 168.0f; if (x > 1.45f) x = 1.45f;
        float y = x < 1 ? x * (1.32f - 0.32f * x) : 1.0f + (x - 1) * 0.42f;
        curve[i] = (uint8_t)(y * 128.0f + 0.5f);
    }
    int sun[3]; sky_light(sun);
    s_mc0 = (g_cam_x - TILE / 2) >> 3; s_mr0 = (g_cam_y - TILE / 2) >> 3;
    for (int j = 0; j < 18; j++)
        for (int i = 0; i < 18; i++) {
            int li = s_mc0 + i - s_lc0, lj = s_mr0 + j - s_lr0;
            uint32_t v = (unsigned)li < LW && (unsigned)lj < LH ? s_light[lj * LW + li] : 0;
            int c = s_mc0 + i, r = s_mr0 + j; uint8_t t = fg_at(c, r);
            if ((t == T_ROOF || IS_SLOPE(t)) && r < world_surface_row_natural(c)) v |= L4(0, 0, 0, 240);      /* a roof is seen from outside, however thick it is */
            int s = curve[v >> 24]; if (s > 128) s = 128;
            /* a lamp's rim fades to a dim brown, never to pure red */
            int hi = 0, ch[3];
            for (int k = 0; k < 3; k++) { ch[k] = (int)((v >> (k * 8)) & 255); if (ch[k] > hi) hi = ch[k]; }
            for (int k = 0; k < 3; k++) {
                int fl = hi * (k == 1 ? 158 : 126) >> 8; if (ch[k] < fl) ch[k] = fl;
                int a = s * sun[k] >> 8, b = curve[ch[k]];
                int m = a > b ? a + (a >= 100 ? 0 : b >> 3) : b + (a >> 3);     /* a lamp adds nothing to full daylight */
                s_lm[j * 18 + i][k] = (uint8_t)(m > 164 ? 164 : m);
            }
        }
}

uint8_t fx_light_at(int c, int r) {                           /* 0..15, for the spawning rules */
    int i = c - s_lc0, j = r - s_lr0;
    if (i >= 0 && i < LW && j >= 0 && j < LH) {
        uint32_t v = s_light[j * LW + i];
        int m = (int)(v >> 24) * sun_level() / 15;
        for (int k = 0; k < 24; k += 8) { int q = (int)((v >> k) & 255); if (q > m) m = q; }
        return (uint8_t)(m >> 4);
    }
    if ((unsigned)c < WCOLS && r < world_surface_row(c)) return (uint8_t)sun_level();
    return 0;
}

/* everything behind the engine's own tiles and sprites */
void fx_background(uint16_t *fb, int y0, int y1) {
    sky_draw(fb, y0, y1);
    land_draw(fb, y0, y1);
}

/* a wall somebody built: planks, bricks or glass from its tile sheet */
void fx_built_wall(uint16_t *fb, int c, int r, uint8_t w, int y0, int y1) {
    static const int8_t nb[8][2] = { {0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1} };
    if (w == W_WOOD || w == W_GLASS) {
        int sx = c * TILE - g_cam_x, sy = r * TILE - g_cam_y, open = 0;
        for (int k = 0; k < 8; k += 2) {
            int cc = c + nb[k][0], rr = r + nb[k][1];
            uint8_t nw = BG_WALL(bg_at(cc, rr));
            if (w == W_GLASS ? nw != W_GLASS : (!nw && g_tiles[fg_at(cc, rr)].solid != 1)) open |= 1 << (k >> 1);    /* n e s w */
        }
        if (w == W_WOOD) { land_built_wall(fb, c, r, 2, open, y0, y1); return; }
        for (int v = 0; v < 8; v++) {
            int y = sy + v; if (y < y0 || y >= y1) continue;
            for (int u = 0; u < 8; u++) {
                int x = sx + u; if ((unsigned)x >= MOTE_FB_W) continue;
                uint16_t *p = &fb[y * MOTE_FB_W + x];
                int wx = c * TILE + u, wy = r * TILE + v, edge = 0;
                if (((open & 1) && v == 0) || ((open & 8) && u == 0)) edge = 1;
                if (((open & 4) && v == 7) || ((open & 2) && u == 7)) edge = 2;
                {                                              /* glass: you see through it */
                    int d = (wx + wy) % 26;
                    if (edge) *p = edge == 1 ? LIT(rgb(150, 104, 62)) : LIT(rgb(98, 64, 42));
                    else {
                        int q = d < 2 || d == 4 ? 7 : 2;
                        uint16_t g = *p & GLOW_BIT;
                        int R = (*p >> 11) + ((28 - (*p >> 11)) * q >> 4), G = ((*p >> 5) & 63) + ((60 - ((*p >> 5) & 63)) * q >> 4), B = (*p & 31) + ((31 - (*p & 31)) * q >> 4);
                        *p = (uint16_t)(LIT(R << 11 | G << 5 | B) | g);
                    }
                }
            }
        }
        return;
    }
    land_built_wall(fb, c, r, w == W_STONEBRICK, 0, y0, y1);
}

/* --------------------------------------------------- animated light tiles ----
 * The static autotiles stay; a small overlay re-blits the FLAME art frames on
 * top so torches flicker, furnaces pulse, and fireplaces shed embers. */
#include "flames.h"     /* 4 frames, 12x8: row 0 the torch, row 1 the hearth */

/* the flames themselves are sprites behind everybody, so nobody burns by
 * standing in front of a torch. Each burns in its own time. */
void fx_submit_flames(void) {
    int ft = (int)(g_time * DAY_SECONDS * 6.0f), left = 40;
    int r0 = g_cam_y / TILE - 2, r1 = (g_cam_y + MOTE_FB_H - 1) / TILE;
    int c0 = g_cam_x / TILE - 2, c1 = (g_cam_x + MOTE_FB_W - 1) / TILE;
    for (int r = r0 < 0 ? 0 : r0; r <= r1 && r < WROWS; r++)
        for (int c = c0 < 0 ? 0 : c0; c <= c1 && c < WCOLS && left; c++) {
            uint8_t t = g_fgm[r * WCOLS + c];
            if (t != T_TORCH && t != T_FURNACE && t != T_FIREPLACE) continue;
            if (t != T_TORCH && (fg_at(c - 1, r) == t || fg_at(c, r - 1) == t)) continue;   /* its first square */
            int f = (ft + (int)(mote__at_hash(c, r) & 3)) & 3;
            MoteSprite s = {
                .img = &flames_img, .x = (int16_t)(c * TILE + (t == T_TORCH ? 0 : t == T_FURNACE ? 5 : 6)),
                .y = (int16_t)(r * TILE + (t == T_TORCH ? -1 : t == T_FURNACE ? 4 : 5)),
                .fx = (uint16_t)(f * 12), .fy = (uint16_t)(t == T_TORCH ? 0 : 8), .fw = (uint8_t)(t == T_TORCH ? 8 : 12), .fh = 8,
                .layer = 3, .flags = 0,
            };
            mote->scene2d_add(&s); left--;
        }
}

void fx_draw_flames(uint16_t *fb) {
    int r0 = g_cam_y / TILE, r1 = (g_cam_y + MOTE_FB_H - 1) / TILE;
    int c0 = g_cam_x / TILE, c1 = (g_cam_x + MOTE_FB_W - 1) / TILE;
    for (int r = r0; r <= r1; r++) {
        if ((unsigned)r >= WROWS) continue;
        for (int c = c0; c <= c1; c++) {
            if ((unsigned)c >= WCOLS) continue;
            uint8_t t = g_fgm[r * WCOLS + c];
            int sx = c * TILE - g_cam_x, sy = r * TILE - g_cam_y;
            if (t == T_FURNACE) {
                /* lit art is baked into the tiles; embers rise from the mouth */
                if (fg_at(c - 1, r) != T_FURNACE && fg_at(c, r - 1) != T_FURNACE &&
                    (mote_rand() % 12) == 0)
                    part_burst(c * TILE + 12, r * TILE + 12,
                               (mote_rand() & 1) ? GLOW(rgb(255, 170, 50)) : GLOW(rgb(255, 120, 30)), 1, 10);
            } else if (t == T_FIREPLACE) {
                /* anchor = top-left of the 3x2: embers rise from the hearth */
                if (fg_at(c - 1, r) != T_FIREPLACE && fg_at(c, r - 1) != T_FIREPLACE &&
                    (mote_rand() % 9) == 0)
                    part_burst(c * TILE + 12, r * TILE + 10,
                               (mote_rand() & 1) ? GLOW(rgb(255, 170, 50)) : GLOW(rgb(255, 120, 30)), 1, 14);
            }
        }
    }
}

/* ------------------------------------------------- liquids + darkness ------- */
/* row of the liquid's surface in column c near row r, world pixels; -1 = none */
static int surface_y(int c, int r) {
    if ((unsigned)c >= WCOLS) return -1;
    for (int q = r + 1; q >= r - 1; q--) {
        if ((unsigned)q >= WROWS || q < 1) continue;
        if (q == r + 1 && g_tiles[g_fgm[r * WCOLS + c]].solid == 1) continue;    /* a wall between: no slope */
        if (q == r - 1 && !BG_LIQ(g_bgm[r * WCOLS + c])) continue;
        int lv = BG_LIQ(g_bgm[q * WCOLS + c]);
        if (lv && !BG_LIQ(g_bgm[(q - 1) * WCOLS + c])) return q * TILE + TILE - (lv + 1 > TILE ? TILE : lv + 1);
    }
    return -1;
}
static inline uint16_t mixq(uint16_t a, uint16_t b, int q) {  /* q eighths of b over a; mark cleared */
    unsigned m = (((a & 0xF81Fu) * (8 - q) + (b & 0xF81Fu) * q) >> 3) & 0xF81Fu;
    unsigned g = (((a & 0x07C0u) * (8 - q) + (b & 0x07C0u) * q) >> 3) & 0x07C0u;
    return (uint16_t)(m | g);
}
static void draw_liquids(uint16_t *fb) {
    int r0 = g_cam_y / TILE, r1 = (g_cam_y + MOTE_FB_H - 1) / TILE;
    int c0 = g_cam_x / TILE, c1 = (g_cam_x + MOTE_FB_W - 1) / TILE;
    if (r1 > WROWS - 1) r1 = WROWS - 1;
    if (c1 > WCOLS - 1) c1 = WCOLS - 1;
    for (int c = c0; c <= c1; c++) {
        int deep = 0;                                          /* how much liquid lies above this cell */
        for (int r = r0 - 4 < 0 ? 0 : r0 - 4; r <= r1; r++) {
            uint8_t b = g_bgm[r * WCOLS + c];
            int lv = BG_LIQ(b);
            if (!lv) { deep = 0; continue; }
            int lava = BG_IS_LAVA(b), top = !deep, me = 0, lf = 0, rt = 0;
            if (r >= r0) {
                if (top) {                                     /* the surface runs level from cell to cell */
                    me = r * TILE + TILE - (lv + 1 > TILE ? TILE : lv + 1);
                    lf = surface_y(c - 1, r); rt = surface_y(c + 1, r);
                    if (lf < 0) lf = me; if (rt < 0) rt = me;
                }
                for (int u = 0; u < 8; u++) {
                    int x = c * TILE - g_cam_x + u;
                    if ((unsigned)x >= MOTE_FB_W) continue;
                    int y0 = r * TILE;
                    if (top) {
                        int o = u < 4 ? lf : rt, w = u < 4 ? 4 - u : u - 3;            /* half way to the neighbour at the seam */
                        y0 = (me * (8 - w) + o * w + 4) >> 3;
                        if (y0 < r * TILE) y0 = r * TILE;
                    }
                    for (int wy = y0; wy < r * TILE + TILE; wy++) {
                        int y = wy - g_cam_y; if ((unsigned)y >= MOTE_FB_H) continue;
                        uint16_t *p = fb + y * MOTE_FB_W + x;
                        int d = top ? wy - y0 : 8;
                        if (lava) {
                            int n = land_idx_at(6, c * TILE + u, wy);
                            uint16_t col = d == 0 && top ? rgb(255, 226, 120) : d == 1 && top ? rgb(255, 176, 56) :
                                           n > 2 ? rgb(250, 122, 30) : n ? rgb(232, 88, 20) : rgb(196, 56, 18);
                            *p = GLOW(mixq(*p, col, d == 0 ? 8 : 6));
                        } else if (top && d == 0) *p = mixq(*p, rgb(168, 224, 248), 6);
                        else if (top && d == 1)   *p = mixq(*p, rgb(92, 168, 232), 5);
                        else {
                            uint16_t col = deep < 2 ? rgb(34, 104, 248) : deep < 4 ? rgb(26, 82, 224) : rgb(18, 58, 190);
                            *p = mixq(*p, col, 4 + (deep > 2));
                        }
                    }
                }
            }
            deep++;
        }
    }
}

/* a soft round glow on top of the lit picture, for flames */
static void halo(uint16_t *fb, int cx, int cy, int R, int str) {
    for (int y = cy - R; y <= cy + R; y++) {
        if ((unsigned)y >= MOTE_FB_H) continue;
        for (int x = cx - R; x <= cx + R; x++) {
            if ((unsigned)x >= MOTE_FB_W) continue;
            int d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            int k = str * (R * R - d) / (R * R); if (k <= 0) continue;
            uint16_t p = fb[y * MOTE_FB_W + x];
            int r = (p >> 11) + k, g = ((p >> 5) & 63) + k, b = (p & 31) + (k >> 2);
            fb[y * MOTE_FB_W + x] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b));
        }
    }
}
void fx_draw_halos(uint16_t *fb) {
    int left = 14;
    int r0 = g_cam_y / TILE - 1, r1 = (g_cam_y + MOTE_FB_H) / TILE + 1, c0 = g_cam_x / TILE - 1, c1 = (g_cam_x + MOTE_FB_W) / TILE + 1;
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++) {
            if ((unsigned)r >= WROWS || (unsigned)c >= WCOLS || !left) continue;
            uint8_t t = g_fgm[r * WCOLS + c];
            int x = c * TILE - g_cam_x + 4, y = r * TILE - g_cam_y + 3;
            if (t == T_TORCH) { halo(fb, x, y, 12, 7); left--; }
            else if (t == T_LANTERN && fg_at(c, r - 1) != T_LANTERN) { halo(fb, x, y + 6, 13, 7); left--; }
            else if (t == T_FIREPLACE && fg_at(c - 1, r) != T_FIREPLACE && fg_at(c, r - 1) != T_FIREPLACE) { halo(fb, x + 8, y + 8, 16, 7); left--; }
        }
}

void fx_overlay_world(uint16_t *fb) {
    player_draw_ghost(fb);
    draw_liquids(fb);
    /* light: each 8 pixel stretch runs straight between the lights of the cells
     * around it. A pixel with the glow mark keeps the colour it was painted. */
    int ox = (g_cam_x - TILE / 2) & 7, oy0 = g_cam_y - TILE / 2;
    for (int y = 0; y < MOTE_FB_H; y++) {
        int wy = y + oy0, j = (wy >> 3) - s_mr0, fy = wy & 7;
        uint16_t *row = fb + y * MOTE_FB_W;
        const uint8_t (*A)[3] = &s_lm[j * 18], (*B)[3] = &s_lm[(j + 1) * 18];
        int vr = (A[0][0] * (8 - fy) + B[0][0] * fy), vg = (A[0][1] * (8 - fy) + B[0][1] * fy), vb = (A[0][2] * (8 - fy) + B[0][2] * fy);
        int x = -ox;
        for (int i = 1; x < MOTE_FB_W; i++, x += 8) {
            int nr = (A[i][0] * (8 - fy) + B[i][0] * fy), ng = (A[i][1] * (8 - fy) + B[i][1] * fy), nb = (A[i][2] * (8 - fy) + B[i][2] * fy);
            int dr = nr - vr, dg = ng - vg, db = nb - vb;
            if ((vr | vg | vb | nr | ng | nb) == 0) {          /* pitch dark */
                for (int u = 0; u < 8; u++) { int xx = x + u; if ((unsigned)xx < MOTE_FB_W && !(row[xx] & GLOW_BIT)) row[xx] = 0; }
            } else if (!(dr | dg | db) && vr == 1024 && vg == 1024 && vb >= 980) {      /* full daylight: as painted */
            } else {
                int cr = vr * 8, cg = vg * 8, cb = vb * 8;     /* 1.0 = 8192 */
                for (int u = 0; u < 8; u++, cr += dr, cg += dg, cb += db) {
                    int xx = x + u;
                    if ((unsigned)xx >= MOTE_FB_W) continue;
                    unsigned p = row[xx];
                    if (p & GLOW_BIT) continue;
                    int r = (int)(p >> 11) * cr >> 13, g = (int)((p >> 5) & 63) * cg >> 13, b = (int)(p & 31) * cb >> 13;
                    if (r > 31) r = 31;
                    if (g > 63) g = 63;
                    if (b > 31) b = 31;
                    row[xx] = (uint16_t)((r << 11) | (g << 5) | b);
                }
            }
            vr = nr; vg = ng; vb = nb;
        }
    }
    fx_draw_halos(fb);
}

/* ------------------------------------------------------------- particles ---- */
void part_burst(float x, float y, uint16_t col, int n, float speed) {
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < MAX_PART; i++) {
            if (g_part[i].t > 0) continue;
            float a = mote_randf(0, 6.28318f);
            float v = mote_randf(0.3f, 1.0f) * speed;
            float life = mote_randf(0.25f, 0.6f);
            g_part[i] = (Part){ x, y, cosf(a) * v, sinf(a) * v - speed * 0.4f, life, life, col, PFX_BURST };
            break;
        }
    }
}

/* a single spark with explicit velocity/lifetime/behaviour — the building
 * block of weapon swing trails and elemental effects. */
void part_spark(float x, float y, float vx, float vy, float life, uint16_t col, int fx_mode) {
    for (int i = 0; i < MAX_PART; i++) {
        if (g_part[i].t > 0) continue;
        g_part[i] = (Part){ x, y, vx, vy, life, life, col, (uint8_t)fx_mode };
        return;
    }
}

int element_pfx(uint8_t el) {
    switch (el) {
    case EL_FIRE:    return PFX_EMBER;
    case EL_ICE:     return PFX_CRYSTAL;
    case EL_POISON:  return PFX_BUBBLE;
    case EL_HOLY:    return PFX_HOLY;
    case EL_DEMONIC: case EL_ARCANE: return PFX_SWIRL;
    case EL_BLOOD:   return PFX_DROP;
    case EL_NATURE:  return PFX_LEAF;
    }
    return PFX_TRAIL;
}

/* radial burst whose particles BEHAVE like the element (on-hit flare, arrow trail) */
void part_element(float x, float y, uint8_t el, int n, float speed) {
    int mode = element_pfx(el);
    uint16_t col = element_color(el);
    for (int k = 0; k < n; k++) {
        float a = mote_randf(0, 6.28318f);
        float v = mote_randf(0.4f, 1.0f) * speed;
        part_spark(x, y, cosf(a) * v, sinf(a) * v, mote_randf(0.30f, 0.55f), col, mode);
    }
}
void parts_tick(float dt);
void parts_tick(float dt) {
    for (int i = 0; i < MAX_PART; i++) {
        Part *p = &g_part[i];
        if (p->t <= 0) continue;
        p->t -= dt;
        float age = p->t0 - p->t;
        switch (p->fx) {
        case PFX_BURST:   p->vy += 300.0f * dt; break;
        case PFX_TRAIL:   p->vx *= 0.90f; p->vy *= 0.90f; break;   /* smear drags to a stop */
        case PFX_EMBER:   p->vy -= 260.0f * dt;                     /* embers rise... */
                          p->vx += mote_randf(-160, 160) * dt;      /* ...and flicker sideways */
                          p->vx *= 0.93f; break;
        case PFX_CRYSTAL: p->vy += 90.0f * dt;                      /* shards settle gently */
                          if (p->vy > 24) p->vy = 24;
                          p->vx *= 0.92f; break;
        case PFX_BUBBLE:  p->vx = sinf(age * 13.0f + (float)i * 2.1f) * 20.0f;  /* wobble */
                          p->vy -= 70.0f * dt; break;               /* bubbling upward */
        case PFX_HOLY:    p->vy -= 120.0f * dt; p->vx *= 0.96f; break;  /* serene rise */
        case PFX_SWIRL: { float w = 8.5f * dt;                      /* velocity curls -> spirals */
                          float s = sinf(w), c0 = cosf(w);
                          float nvx = p->vx * c0 - p->vy * s;
                          p->vy = p->vx * s + p->vy * c0; p->vx = nvx; } break;
        case PFX_DROP:    p->vy += 520.0f * dt; break;              /* heavy droplets */
        case PFX_LEAF:    p->vx = sinf(age * 8.0f + (float)i) * 24.0f;  /* flutter */
                          p->vy = 18.0f; break;
        }
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        if ((p->fx == PFX_BURST || p->fx == PFX_DROP) &&
            world_solid_px((int)p->x, (int)p->y)) p->t = 0;
    }
    for (int i = 0; i < MAX_FTEXT; i++)
        if (g_ftext[i].t > 0) { g_ftext[i].t -= dt; g_ftext[i].y -= 14.0f * dt; }
}

void ftext_add(float x, float y, int val, uint16_t col) {
    int best = 0; float bt = 1e9f;
    for (int i = 0; i < MAX_FTEXT; i++) {
        if (g_ftext[i].t <= 0) { best = i; break; }
        if (g_ftext[i].t < bt) { bt = g_ftext[i].t; best = i; }
    }
    g_ftext[best] = (FText){ x, y, 0.9f, (int16_t)val, col };
}

/* particles draw BEFORE the held-weapon sprite (a trail must sit behind the
 * blade, not on top of it); the floating damage text stays above darkness. */
void fx_draw_particles(uint16_t *fb);
void fx_draw_ftext(uint16_t *fb);
void ui_figures(uint16_t *fb, const char *t, int x, int y, uint16_t col);
void fx_draw_particles(uint16_t *fb) {
    for (int i = 0; i < MAX_PART; i++) {
        Part *p = &g_part[i];
        if (p->t <= 0) continue;
        int sx = (int)p->x - g_cam_x, sy = (int)p->y - g_cam_y;
        uint16_t c = p->col;
        float f = p->t0 > 0 ? p->t / p->t0 : 1.0f;      /* 1 fresh .. 0 dying */
        int tw = ((int)(p->t * 9.0f) + i) & 3;           /* slow change of colour */
        switch (p->fx) {
        case PFX_EMBER:                                   /* hot -> dark colour ramp */
            c = f > 0.66f ? rgb(255, 244, 190) : f > 0.33f ? rgb(255, 150, 40) : rgb(160, 48, 18);
            break;
        case PFX_CRYSTAL: if (tw == 0) c = rgb(235, 250, 255); break;   /* glitter */
        case PFX_HOLY:    if (tw & 1)  c = rgb(255, 255, 255); break;   /* shimmer */
        case PFX_SWIRL:   if (tw == 0) c = rgb(255, 235, 255); break;   /* magic flicker */
        default: break;
        }
        if ((unsigned)sx >= MOTE_FB_W || (unsigned)sy >= MOTE_FB_H) continue;
        /* thins out over the last half of its life; magic and fire shine in the dark */
        int q = f > 0.5f ? 8 : 1 + (int)(f * 14.0f);
        int shine = p->fx == PFX_EMBER || p->fx == PFX_CRYSTAL || p->fx == PFX_HOLY || p->fx == PFX_SWIRL || p->fx == PFX_BUBBLE || (p->col & GLOW_BIT);
        uint16_t *d = fb + sy * MOTE_FB_W + sx;
        *d = mixq(*d, c, q);
        if (shine) *d = GLOW(*d);
        if (f > 0.45f && p->fx != PFX_TRAIL && sx + 1 < MOTE_FB_W) {     /* fresh ones are two pixels wide */
            d[1] = mixq(d[1], c, q > 5 ? 5 : q); if (shine) d[1] = GLOW(d[1]);
        }
    }
}
void fx_draw_ftext(uint16_t *fb) {
    for (int i = 0; i < MAX_FTEXT; i++) {
        if (g_ftext[i].t <= 0) continue;
        char buf[8];
        mote_itoa(g_ftext[i].val, buf);
        int n = 0; while (buf[n]) n++;
        ui_figures(fb, buf, (int)g_ftext[i].x - g_cam_x - n * 5 / 2, (int)g_ftext[i].y - g_cam_y, g_ftext[i].col);
    }
}

void fx_init(void) {
    land_init();
    for (int i = 0; i < MAX_PART; i++) g_part[i].t = 0;
    for (int i = 0; i < MAX_FTEXT; i++) g_ftext[i].t = 0;
}
