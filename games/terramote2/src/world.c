/* TerraMote — world planes, generation, tile operations, liquids, growth. */
#include "terra.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int world_surface_row_uncached(int c);
int world_biome(int c);

uint8_t *g_fgm, *g_bgm;
static uint8_t g_surf[WCOLS];          /* first solid row per column (cache) */
Chest g_chests[MAX_CHESTS];

/* ---------------------------------------------------------- value noise ---- */
static uint32_t wg_rng;
static uint32_t wrand(void) { wg_rng ^= wg_rng << 13; wg_rng ^= wg_rng >> 17; wg_rng ^= wg_rng << 5; return wg_rng; }
static int wrandi(int lo, int hi) { return lo + (int)(wrand() % (uint32_t)(hi - lo + 1)); }
static float wrandf(void) { return (float)(wrand() & 0xFFFF) / 65535.0f; }

static uint32_t hash2(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static float vnoise2(float x, float y, uint32_t s) {   /* 0..1 */
    int xi = (int)x - (x < 0); int yi = (int)y - (y < 0);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(xi, yi, s) & 0xFFFF) / 65535.0f;
    float b = (hash2(xi + 1, yi, s) & 0xFFFF) / 65535.0f;
    float c = (hash2(xi, yi + 1, s) & 0xFFFF) / 65535.0f;
    float d = (hash2(xi + 1, yi + 1, s) & 0xFFFF) / 65535.0f;
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm2(float x, float y, uint32_t s, int oct) {
    float v = 0, amp = 0.5f, f = 1;
    for (int i = 0; i < oct; i++) { v += amp * vnoise2(x * f, y * f, s + i * 101u); amp *= 0.5f; f *= 2; }
    return v;
}

/* ------------------------------------------------------------- accessors ---- */
static uint8_t g_surf_nat[WCOLS];      /* first NATURAL solid per column: ignores
                                          player-structural tiles, so the sky/hills
                                          backdrop paints behind built roofs/walls */
static int natural_solid(uint8_t t) {
    if (g_tiles[t].solid != 1) return 0;
    if (t == T_WOOD || t == T_ROOF || t == T_BRICK_CLAY || t == T_BRICK_STONE) return 0;
    if (t == T_CHEST || t == T_DOOR_C || t == T_WORKBENCH || t == T_ANVIL) return 0;
    return t <= T_OBSIDIAN;               /* dirt..obsidian terrain family */
}
static void surf_update_col(int c) {
    int r = 0;
    while (r < WROWS - 1 && !g_tiles[g_fgm[r * WCOLS + c]].solid) r++;
    g_surf[c] = (uint8_t)r;
    r = 0;
    while (r < WROWS - 1 && !natural_solid(g_fgm[r * WCOLS + c])) r++;
    g_surf_nat[c] = (uint8_t)r;
}
int world_surface_row_natural(int c) {
    if ((unsigned)c >= WCOLS) return ROW_SURFACE_MAX;
    return g_surf_nat[c];
}
/* ---- fog of war -------------------------------------------------------- */
uint8_t g_explored[(EXP_W * EXP_H + 7) / 8];
int world_explored(int c, int r) {
    int cc = c >> 1, cr = r >> 1;
    if ((unsigned)cc >= EXP_W || (unsigned)cr >= EXP_H) return 0;
    int i = cr * EXP_W + cc;
    return (g_explored[i >> 3] >> (i & 7)) & 1;
}
void world_explore_view(void) {
    /* reveal the camera view plus a small margin */
    int c0 = (g_cam_x / TILE - 2) >> 1, c1 = ((g_cam_x + MOTE_FB_W) / TILE + 2) >> 1;
    int r0 = (g_cam_y / TILE - 2) >> 1, r1 = ((g_cam_y + MOTE_FB_H) / TILE + 2) >> 1;
    for (int cr = r0; cr <= r1; cr++) {
        if ((unsigned)cr >= EXP_H) continue;
        for (int cc = c0; cc <= c1; cc++) {
            if ((unsigned)cc >= EXP_W) continue;
            int i = cr * EXP_W + cc;
            g_explored[i >> 3] |= (uint8_t)(1 << (i & 7));
        }
    }
}

void world_explore_round(int c, int r, int rx, int ry) {
    for (int cr = (r - ry) >> 1; cr <= (r + ry) >> 1; cr++)
        for (int cc = (c - rx) >> 1; cc <= (c + rx) >> 1; cc++) {
            float u = (cc * 2 - c) / (float)rx, v = (cr * 2 - r) / (float)ry;
            if ((unsigned)cc >= EXP_W || (unsigned)cr >= EXP_H || u * u + v * v > 1.0f) continue;
            int i = cr * EXP_W + cc;
            g_explored[i >> 3] |= (uint8_t)(1 << (i & 7));
        }
}

void world_rebuild_caches(void) {
    for (int c = 0; c < WCOLS; c++) surf_update_col(c);
}

int world_surface_row(int c) {
    if ((unsigned)c >= WCOLS) return ROW_SURFACE_MAX;
    return g_surf[c];
}
void world_set_fg(int c, int r, uint8_t t) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return;
    g_fgm[r * WCOLS + c] = t;
    if (r <= g_surf[c] + 1) surf_update_col(c);
    net_raw_fg(c, r, t);              /* co-op host: every fg change replicates */
}
static void set_bg_wall(int c, int r, uint8_t w) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return;
    uint8_t b = g_bgm[r * WCOLS + c];
    g_bgm[r * WCOLS + c] = (uint8_t)((b & 0xF0) | (w & 0x0F));
}
void world_set_wall(int c, int r, uint8_t wall);
void world_set_wall(int c, int r, uint8_t wall) {   /* player wall place/remove */
    set_bg_wall(c, r, wall);
    net_raw_wall(c, r, wall);
}
static void set_liq(int c, int r, int level, int lava) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return;
    uint8_t b = g_bgm[r * WCOLS + c];
    uint8_t nb = (uint8_t)((b & 0x0F) | ((level & 7) << 4) | (lava && level ? 0x80 : 0));
    if (nb == b) return;
    g_bgm[r * WCOLS + c] = nb;
    net_raw_liq(c, r, (uint8_t)((level & 7) | (lava && level ? 8 : 0)));
}
void world_set_liq_raw(int c, int r, uint8_t packed) {      /* guest: apply 'L' delta */
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return;
    uint8_t b = g_bgm[r * WCOLS + c];
    int lv = packed & 7, lava = (packed >> 3) & 1;
    g_bgm[r * WCOLS + c] = (uint8_t)((b & 0x0F) | (lv << 4) | (lava && lv ? 0x80 : 0));
}
/* wall op shared by local play + remote application: W_NONE knocks the wall
 * out with an item refund, anything else paints it */
void world_wall_op(int c, int r, uint8_t w) {
    if (w != W_NONE) { world_set_wall(c, r, w); return; }
    uint8_t old = BG_WALL(bg_at(c, r));
    if (!old) return;
    world_set_wall(c, r, W_NONE);
    uint8_t back = old == W_WOOD ? I_WALL_WOOD : old == W_STONE ? I_WALL_STONE
                 : old == W_GLASS ? I_WALL_GLASS : old == W_CLAYBRICK ? I_WALL_CLAYBRICK
                 : old == W_STONEBRICK ? I_WALL_STONEBRICK : I_NONE;
    if (back) drops_add(back, 1, c * TILE + 4, r * TILE + 4);
    part_burst(c * TILE + 4, r * TILE + 4, rgb(120, 100, 70), 4, 40);
}

/* ---------------------------------------------------------- building pieces ---- */
/* the forms of one item stand side by side; the large arch is three tiles, its corner counts */
uint8_t piece_base(uint8_t t) {
    if (t < T_RAIL_WOOD) return t;
    if (IS_STAIR(t)) return (uint8_t)(t - ((t - T_STAIR_WOOD_U) & 1));
    if (IS_HALF(t)) return (uint8_t)(t - ((t - T_HALF_WOOD_L) & 1));
    if (IS_ARCH(t)) return (uint8_t)(t - ((t - T_ARCH) & 7));
    if (IS_CURTAIN(t)) return (uint8_t)(t - ((t - T_CURT_RED) & 3));
    if (t == T_BED_R) return T_BED_L;
    if (IS_SLOPE(t)) return (uint8_t)(t - ((t - T_SLOPE) & 3));
    return t;
}
uint8_t piece_turn(uint8_t t, int d) {
    uint8_t b = piece_base(t);
    if (IS_ARCH(t)) {                                          /* left, right, large left, large right */
        int k = (t - b) & 7, f = (k >> 2) + (k & 3 ? 2 : 0);
        f = (f + d) & 3;
        return (uint8_t)(b + (f & 1) * 4 + (f >> 1));
    }
    int n = IS_CURTAIN(t) || IS_SLOPE(t) ? 4 : IS_STAIR(t) || IS_HALF(t) || t == T_BED_L || t == T_BED_R ? 2 : 1;
    return (uint8_t)(b + (t - b + d + n) % n);
}
/* which form the thing in hand has now: turned with the building cursor, else after the way the explorer faces */
static uint8_t s_form[I_SLOPE_LOW - I_RAIL_WOOD + 1];
int piece_forms(uint8_t item) { uint8_t t = g_items[item].place; return item >= I_RAIL_WOOD && item <= I_SLOPE_LOW && piece_turn(t, 1) != t; }
void piece_turn_item(uint8_t item, int d) { uint8_t *f = &s_form[item - I_RAIL_WOOD]; *f = piece_turn(*f ? *f : g_items[item].place, d); }
uint8_t piece_now(uint8_t item) {
    uint8_t t = g_items[item].place;
    if (g_items[item].kind != IK_BLOCK || !piece_forms(item)) return t;
    if (g_build_on) { uint8_t f = s_form[item - I_RAIL_WOOD]; return f ? f : t; }
    return g_pl.facing > 0 ? (IS_ARCH(t) || t == T_BED_L ? piece_turn(t, 1) : t) : IS_STAIR(t) || IS_SLOPE(t) ? piece_turn(t, 1) : t;
}
/* the tiles a thing takes, seen from the one it is put at: how many, and their places and numbers */
int piece_cells(uint8_t t, int8_t (*at)[2], uint8_t *what) {
    if (IS_ARCH(t) && ((t - T_ARCH) & 3)) {
        int s = (t - T_ARCH) & 4 ? -1 : 1; uint8_t b = (uint8_t)(t - ((t - T_ARCH) & 3));
        at[0][0] = at[0][1] = 0; at[1][0] = (int8_t)s; at[1][1] = 0; at[2][0] = 0; at[2][1] = 1;
        for (int i = 0; i < 3; i++) what[i] = (uint8_t)(b + 1 + i);
        return 3;
    }
    int w, h, n = 0; world_piece_size(t, &w, &h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++, n++) { at[n][0] = (int8_t)x; at[n][1] = (int8_t)-y; what[n] = t; }
    return n;
}
/* steep roofs climb two tiles for one along, low ones one for two: which half of the pair is this? */
int piece_part(int c, int r, uint8_t t) {
    int k = t - T_SLOPE, n = 0;
    if (k == 4 || k == 5) { while (n < 32 && fg_at(c, r + 1 + n) == t) n++; return n & 1; }
    if (k == 8) { while (n < 64 && c - 1 - n >= 0 && fg_at(c - 1 - n, r) == t) n++; return n & 1; }
    if (k == 9) { while (n < 64 && fg_at(c + 1 + n, r) == t) n++; return n & 1; }
    return 0;
}
/* rows of the tile that are solid: first row in the low byte, end in the high one */
static int piece_rows(int c, int r, uint8_t t) {
    if (IS_HALF(t)) return HALF_HIGH(t) ? 0x0400 : 0x0804;
    if (IS_SLOPE(t)) return t == T_SLOPE + 10 || ((t == T_SLOPE + 8 || t == T_SLOPE + 9) && !piece_part(c, r, t)) ? 0x0804 : 0x0800;
    return 0;
}
int world_solid_px(int wx, int wy) {
    if (wx < 0 || wx >= WORLD_W) return 1;
    if (wy < 0) return 0;
    if (wy >= WORLD_H) return 1;
    uint8_t t = fg_at(wx / TILE, wy / TILE);
    if (t < T_RAIL_WOOD) return g_tiles[t].solid == 1;
    int q = piece_rows(wx / TILE, wy / TILE, t), v = wy & 7;
    return v >= (q & 255) && v < q >> 8;
}
int world_top_px(int wx, int wy) {
    int r = wy / TILE; uint8_t t = fg_at(wx / TILE, r);
    return r * TILE + (t < T_RAIL_WOOD ? 0 : piece_rows(wx / TILE, r, t) & 255);
}
int world_low_px(int wx, int wy) {
    int r = wy / TILE; uint8_t t = fg_at(wx / TILE, r);
    return r * TILE + (IS_HALF(t) && HALF_HIGH(t) ? 4 : TILE);
}
int world_stairs(float x, float y0, float y1, float *y) {
    int c = (int)x / TILE, hit = 0; float u = x - c * TILE;
    if (x < 0 || c >= WCOLS || y1 < 0) return 0;
    for (int r = y0 < TILE ? 0 : (int)y0 / TILE - 1; r <= (int)y1 / TILE; r++) {
        uint8_t t = fg_at(c, r); if (!IS_STAIR(t)) continue;
        float s = r * TILE + (STAIR_UP(t) ? TILE - u : u);
        if (s >= y0 && s <= y1 && (!hit || s < *y)) { *y = s; hit = 1; }
    }
    return hit;
}
/* standable: solids + platform tops when falling onto them */
int world_stand_px(int wx, int wy, float vy, float feet_y) {
    if (world_solid_px(wx, wy)) return 1;
    if (wy < 0 || wy >= WORLD_H) return 0;
    int r = wy / TILE;
    if (g_tiles[fg_at(wx / TILE, r)].solid == 2 && vy >= 0 &&
        feet_y <= (float)(r * TILE) + 2.0f)
        return 1;
    if (world_branch_stand(wx, wy, vy, feet_y)) return 1;   /* tree branches hold you */
    return world_canopy_stand(wx, wy, vy, feet_y);           /* ...and crown tops */
}

/* ----------------------------------------------------------------- chests ---- */
Chest *world_chest_at(int c, int r) {
    /* normalise to the 2x2 anchor (top-left) by scanning the 4 possible offsets */
    for (int i = 0; i < MAX_CHESTS; i++) {
        if (g_chests[i].c < 0) continue;
        if (c >= g_chests[i].c && c <= g_chests[i].c + 1 &&
            r >= g_chests[i].r && r <= g_chests[i].r + 1) return &g_chests[i];
    }
    return 0;
}
Chest *world_chest_create(int c, int r) {
    for (int i = 0; i < MAX_CHESTS; i++) {
        if (g_chests[i].c < 0) {
            g_chests[i].c = (int16_t)c; g_chests[i].r = (int16_t)r;
            for (int s = 0; s < CHEST_SLOTS; s++) g_chests[i].s[s] = (Slot){ 0, 0 };
            net_chest_created(c, r);
            return &g_chests[i];
        }
    }
    return 0;
}
void world_chest_remove(int c, int r) {
    Chest *ch = world_chest_at(c, r);
    if (ch) { ch->c = -1; net_chest_removed(c, r); }
}

/* -------------------------------------------------------------- mining ---- */
static void drop_tile_item(int c, int r, uint8_t t) {
    uint8_t it = g_tiles[t].drop;
    if (t == T_LEAF && (wrand() % 12) == 0) it = I_ACORN;
    if (it) drops_add(it, 1, c * TILE + TILE / 2, r * TILE + TILE / 2);
}

/* remove a full multi-tile piece around (c,r): flood over the same tile id
 * within a small box (all our furniture is <= 2x3). Returns anchor col/row. */
/* how many tiles a thing covers, from its lower left one */
void world_piece_size(uint8_t t, int *w, int *h) {
    *w = *h = 1;
    if (t == T_WORKBENCH || t == T_ANVIL) *w = 2;
    else if (t == T_TABLE || t == T_FIREPLACE || t == T_FURNACE) { *w = 3; *h = 2; }
    else if (t == T_CHAIR || t == T_LANTERN) *h = 2;
    else if (t == T_CHEST) *w = *h = 2;
    else if (t == T_DOOR_C || t == T_DOOR_O) *h = 3;
    else if (t == T_BED_L || t == T_BED_R) { *w = 4; *h = 2; }
}
uint8_t g_exact;                         /* building cursor: this one piece, not its neighbour of the same kind */
static void remove_piece(int c, int r, uint8_t t) {
    if (g_exact) {
        int w, h, c0 = c, r0 = r; world_piece_size(t, &w, &h);
        while (fg_at(c0 - 1, r) == t && c0 > 0) c0--;
        while (fg_at(c, r0 + 1) == t && r0 < WROWS - 1) r0++;
        c0 = c - (c - c0) % w; r0 = r + (r0 - r) % h;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (fg_at(c0 + x, r0 - y) == t) world_set_fg(c0 + x, r0 - y, T_AIR);
        return;
    }
    for (int dr = -2; dr <= 2; dr++)
        for (int dc = -2; dc <= 2; dc++) {
            int cc = c + dc, rr = r + dr;
            if (fg_at(cc, rr) == t) {
                /* connected? conservative: same id in the 3x5 box is one piece
                 * for 2-wide/3-tall furniture (placement enforces spacing). */
                world_set_fg(cc, rr, T_AIR);
            }
        }
}

uint16_t tile_chip(uint8_t t) {
    switch (t) {
    case T_STONE: case T_FURNACE: case T_ANVIL: case T_BRICK_STONE: case T_CHAIN: return rgb(150, 156, 172);
    case T_COPPER: return rgb(236, 144, 76);
    case T_IRON: return rgb(216, 200, 176);
    case T_GOLD: return rgb(252, 212, 72);
    case T_DEMONITE: case T_ALTAR: return rgb(168, 116, 244);
    case T_SAND: return rgb(228, 200, 124);
    case T_SNOW: return rgb(226, 238, 250);
    case T_EBON: return rgb(116, 78, 160);
    case T_CLAY: case T_ROOF: case T_BRICK_CLAY: return rgb(196, 110, 74);
    case T_ASH: return rgb(104, 88, 90);
    case T_HELLSTONE: return GLOW(rgb(252, 128, 40));
    case T_OBSIDIAN: return rgb(92, 74, 150);
    case T_WOOD: case T_TRUNK: case T_WORKBENCH: case T_CHEST: case T_DOOR_C: case T_DOOR_O: case T_PLATFORM:
    case T_TABLE: case T_CHAIR: case T_BEAM: return rgb(196, 146, 88);
    case T_RAIL_WOOD: case T_STAIR_WOOD_U: case T_STAIR_WOOD_D: case T_HALF_WOOD_L: case T_HALF_WOOD_H: case T_FRAME_WOOD:
    case T_BED_L: case T_BED_R: case T_BOOKCASE: case T_ARCH ... T_ARCH + 7: return rgb(196, 146, 88);
    case T_HALF_CLAY_L: case T_HALF_CLAY_H: case T_ARCH + 8 ... T_ARCH + 15: case T_SLOPE ... T_SLOPE_END: return rgb(196, 110, 74);
    case T_RAIL_STONE: case T_STAIR_STONE_U: case T_STAIR_STONE_D: case T_HALF_STONE_L: case T_HALF_STONE_H: case T_FRAME_LEAD:
    case T_ARCH + 16 ... T_ARCH_END: return rgb(150, 156, 172);
    case T_CURT_RED ... T_CURT_RED_END: return rgb(168, 48, 52);
    case T_CURT_GREEN ... T_CURT_GREEN_END: return rgb(60, 124, 84);
    case T_FLOWER: case T_SAPLING: case T_LEAF: return rgb(96, 180, 72);
    case T_MUSH: return GLOW(rgb(112, 224, 236));
    }
    return rgb(158, 108, 70);
}

void world_mine_tile(int c, int r) {
    uint8_t t = fg_at(c, r);
    if (t == T_AIR || g_tiles[t].hardness == 0) return;
    if (r >= WROWS - 2) return;                          /* bedrock floor */
    audio_sfx_at(audio_dig_id(t), 0.9f,
                 c * TILE + 4, r * TILE + 4);
    part_burst(c * TILE + 4, r * TILE + 4, tile_chip(t), 7, 48);
    if (t == T_TRUNK) { world_hit_tree(c, r); return; }
    if (t == T_CHEST) {
        Chest *ch = world_chest_at(c, r);
        if (ch) {
            for (int s = 0; s < CHEST_SLOTS; s++)
                if (ch->s[s].item && ch->s[s].count)
                    drops_add(ch->s[s].item, ch->s[s].count, c * TILE, r * TILE);
            int ac = ch->c, ar = ch->r;
            ch->c = -1;
            net_chest_removed(ac, ar);
            remove_piece(ac, ar, T_CHEST);
        }
        drops_add(I_CHEST, 1, c * TILE + 4, r * TILE + 4);
        return;
    }
    if (t == T_WORKBENCH || t == T_FURNACE || t == T_ANVIL ||
        t == T_DOOR_C || t == T_DOOR_O || t == T_ALTAR ||
        t == T_TABLE || t == T_CHAIR || t == T_LANTERN || t == T_FIREPLACE) {
        remove_piece(c, r, t);
        drop_tile_item(c, r, t);
        return;
    }
    if (t == T_BED_L || t == T_BED_R) {                  /* 4 x 2: its own eight tiles, never those of the next bed */
        int c0 = c, r0 = r;
        while (c0 > 0 && fg_at(c0 - 1, r) == t) c0--;
        while (r0 < WROWS - 1 && fg_at(c, r0 + 1) == t) r0++;
        c0 = c - (c - c0) % 4; r0 = r + (r0 - r) % 2;
        for (int k = 0; k < 8; k++) if (fg_at(c0 + (k & 3), r0 - (k >> 2)) == t) world_set_fg(c0 + (k & 3), r0 - (k >> 2), T_AIR);
        drop_tile_item(c, r, t);
        return;
    }
    if (IS_ARCH(t) && ((t - T_ARCH) & 3)) {              /* a large arch goes as one: corner, along, down */
        int k = (t - T_ARCH) & 3, s = (t - T_ARCH) & 4 ? -1 : 1, cc = k == 2 ? c - s : c, cr = k == 3 ? r - 1 : r; uint8_t b = (uint8_t)(t - k);
        if (fg_at(cc, cr) == b + 1) world_set_fg(cc, cr, T_AIR);
        if (fg_at(cc + s, cr) == b + 2) world_set_fg(cc + s, cr, T_AIR);
        if (fg_at(cc, cr + 1) == b + 3) world_set_fg(cc, cr + 1, T_AIR);
        drop_tile_item(c, r, t);
        return;
    }
    world_set_fg(c, r, T_AIR);
    if (t == T_GRASS) t = T_DIRT;                       /* drops dirt */
    drop_tile_item(c, r, t);
    if (fg_at(c, r - 1) == T_TRUNK) world_hit_tree(c, r - 1);   /* no floating trees */
    /* breaking support drops decor sitting on top */
    uint8_t up = fg_at(c, r - 1);
    if (up == T_FLOWER || up == T_MUSH || up == T_SAPLING || up == T_TORCH) {
        world_set_fg(c, r - 1, T_AIR);
        drop_tile_item(c, r - 1, up);
    }
}

int world_hit_tree(int c, int r) {
    /* fell the whole trunk from here up: it BREAKS APART into logs that pop out
     * and fall (a drop per segment), and the leaf crown scatters — not a vanish */
    int wood = 0, top = r;
    while (fg_at(c, top) == T_TRUNK) top--;
    for (int rr = r; rr > top; rr--) {
        world_set_fg(c, rr, T_AIR);
        drops_add_v(I_WOOD, 1 + (int)(wrand() % 2), c * TILE + 4, rr * TILE + 4,
                    wrandf() * 110.0f - 55.0f, -(90.0f + wrandf() * 60.0f));  /* logs BURST out and tumble */
        part_burst(c * TILE + 4, rr * TILE + 4, rgb(120, 84, 46), 3, 45);         /* splinters */
        wood++;
    }
    /* leaf crown -> falling leaf particles + the odd acorn */
    for (int rr = top - 3; rr <= top + 3; rr++)
        for (int cc = c - 3; cc <= c + 3; cc++)
            if (fg_at(cc, rr) == T_LEAF) {
                world_set_fg(cc, rr, T_AIR);
                part_burst(cc * TILE + 4, rr * TILE + 4, rgb(70, 160, 60), 4, 55);
                if ((wrand() % 12) == 0) drops_add(I_ACORN, 1, cc * TILE + 4, rr * TILE + 4);
            }
    if ((wrand() % 5) < 3) drops_add(I_ACORN, 1 + (int)(wrand() % 2), c * TILE + 4, top * TILE);
    audio_sfx_at(SFX_CHOP, 1.0f, c * TILE + 4, r * TILE + 4);
    return wood;
}

/* furniture floor: a real solid OR a platform, so platforms serve as floors */
static int furn_floor(int c, int r) {
    uint8_t t = fg_at(c, r), s = g_tiles[t].solid;
    return s == 1 || s == 2 || (IS_HALF(t) && HALF_HIGH(t));   /* the upper half block is flush with the tile's top */
}

int world_place_tile(int c, int r, uint8_t tile) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS - 2) return 0;
    /* multi-tile furniture */
    if (tile == T_WORKBENCH || tile == T_ANVIL) {
        if (fg_at(c, r) || fg_at(c + 1, r)) return 0;
        if (!furn_floor(c, r + 1) || !furn_floor(c + 1, r + 1)) return 0;
        world_set_fg(c, r, tile); world_set_fg(c + 1, r, tile);
        return 1;
    }
    if (tile == T_TABLE || tile == T_FIREPLACE || tile == T_FURNACE) {   /* 3 wide x 2 tall */
        for (int dc = 0; dc < 3; dc++)
            if (fg_at(c + dc, r) || fg_at(c + dc, r - 1)) return 0;
        for (int dc = 0; dc < 3; dc++)
            if (!furn_floor(c + dc, r + 1)) return 0;
        for (int dc = 0; dc < 3; dc++) { world_set_fg(c + dc, r, tile); world_set_fg(c + dc, r - 1, tile); }
        return 1;
    }
    if (tile == T_CHAIR || tile == T_LANTERN) {          /* 1 wide x 2 tall */
        if (fg_at(c, r) || fg_at(c, r - 1)) return 0;
        if (!furn_floor(c, r + 1)) return 0;
        world_set_fg(c, r, tile); world_set_fg(c, r - 1, tile);
        return 1;
    }
    if (tile == T_CHEST) {
        if (fg_at(c, r) || fg_at(c + 1, r) || fg_at(c, r - 1) || fg_at(c + 1, r - 1)) return 0;
        if (!furn_floor(c, r + 1) || !furn_floor(c + 1, r + 1)) return 0;
        if (tile == T_CHEST && !world_chest_create(c, r - 1)) return 0;
        world_set_fg(c, r, tile); world_set_fg(c + 1, r, tile);
        world_set_fg(c, r - 1, tile); world_set_fg(c + 1, r - 1, tile);
        return 1;
    }
    if (tile == T_DOOR_C) {
        if (fg_at(c, r) || fg_at(c, r - 1) || fg_at(c, r - 2)) return 0;
        if (!furn_floor(c, r + 1)) return 0;
        world_set_fg(c, r, tile); world_set_fg(c, r - 1, tile); world_set_fg(c, r - 2, tile);
        return 1;
    }
    if (tile == T_BED_L || tile == T_BED_R) {
        for (int k = 0; k < 4; k++) if (fg_at(c + k, r) || fg_at(c + k, r - 1) || !furn_floor(c + k, r + 1)) return 0;
        for (int k = 0; k < 8; k++) world_set_fg(c + (k & 3), r - (k >> 2), tile);
        return 1;
    }
    if (IS_ARCH(tile) && ((tile - T_ARCH) & 3)) {        /* large arch: (c, r) is its corner */
        int s = (tile - T_ARCH) & 4 ? -1 : 1; uint8_t b = (uint8_t)(tile - ((tile - T_ARCH) & 3));
        if (fg_at(c, r) || fg_at(c + s, r) || fg_at(c, r + 1)) return 0;
        if (!(fg_at(c - s, r) || fg_at(c, r - 1) || BG_WALL(bg_at(c, r)))) return 0;
        world_set_fg(c, r, (uint8_t)(b + 1)); world_set_fg(c + s, r, (uint8_t)(b + 2)); world_set_fg(c, r + 1, (uint8_t)(b + 3));
        return 1;
    }
    if (fg_at(c, r) != T_AIR) return 0;
    /* blocks need a neighbour to attach to (tile, wall, or platform chain) */
    int support = BG_WALL(bg_at(c, r)) ||
                  fg_at(c - 1, r) || fg_at(c + 1, r) || fg_at(c, r - 1) || fg_at(c, r + 1);
    if (!support) return 0;
    if (tile == T_TORCH || tile == T_FLOWER) {
        /* torches want a wall or adjacent solid; fine with the check above */
    }
    if (tile == T_SAPLING) {
        uint8_t below = fg_at(c, r + 1);
        if (below != T_GRASS && below != T_DIRT && below != T_SNOW) return 0;
    }
    world_set_fg(c, r, tile);
    return 1;
}

/* ------------------------------------------------------------ generation ----
 * Incremental: world_gen_step() runs one stage per call so the GS_GENERATING
 * screen can show progress (and the device never blocks one giant frame). */
static int gen_stage;
static int spawn_c = WCOLS / 2;

/* Biome layout — RANDOMIZED per seed. Snow / desert / corruption are placed as
 * non-overlapping bands scattered across the world (order + position + width all
 * from the seed); forest fills the rest and always surrounds spawn.
 * Set once by gen_biomes() at the start of generation. */
static int16_t g_bstart[3], g_bend[3];   /* special-biome bands */
static uint8_t g_bkind[3];               /* 1 snow · 2 desert · 3 corruption */
static int     g_nbands;
static int     g_corr_lo = -1, g_corr_hi = -1;   /* corruption band, for its gen */

static int biome_of(int c) {   /* 0 forest 1 snow 2 desert 3 corruption */
    for (int b = 0; b < g_nbands; b++)
        if (c >= g_bstart[b] && c < g_bend[b]) return g_bkind[b];
    return 0;
}
int world_biome(int c) { return biome_of(c); }

/* Place ALL THREE special biomes at random, split between a left and a right
 * zone (so spawn stays in a central forest). Zone-packed rather than
 * rejection-sampled, so every world always gets a snow, a desert AND a
 * corruption (a corruption-less world would be unbeatable). Seeded RNG. */
static void gen_biomes(void) {
    g_nbands = 0; g_corr_lo = g_corr_hi = -1;
    uint8_t kinds[3] = { 1, 2, 3 };
    for (int i = 2; i > 0; i--) {                      /* shuffle order */
        int j = (int)(wrand() % (uint32_t)(i + 1));
        uint8_t t = kinds[i]; kinds[i] = kinds[j]; kinds[j] = t;
    }
    int nleft = 1 + (int)(wrand() & 1);                /* 1 or 2 biomes left of spawn */
    const int half = 38;                               /* forest half-window at spawn */
    int zone[2][2] = { { 8, spawn_c - half }, { spawn_c + half, WCOLS - 8 } };
    int idx = 0;
    for (int z = 0; z < 2; z++) {
        int cnt = z == 0 ? nleft : 3 - nleft;
        if (cnt <= 0) continue;
        int zs = zone[z][0], ze = zone[z][1], gap = 6;
        /* corruption always hugs the WORLD EDGE: order it outermost in its
         * zone, and pin that zone's pack against the edge */
        int kz[3], has_corr = 0;
        for (int k = 0; k < cnt; k++) kz[k] = kinds[idx + k];
        for (int k = 0; k < cnt; k++)
            if (kz[k] == 3) {
                int want = z == 0 ? 0 : cnt - 1;
                int t2 = kz[want]; kz[want] = kz[k]; kz[k] = t2;
                has_corr = 1;
            }
        int pref[3], sum = 0;
        for (int k = 0; k < cnt; k++) {
            int kind = kz[k];
            pref[k] = kind == 1 ? 86 : kind == 2 ? 72 : 96;   /* snow/desert/corruption */
            sum += pref[k];
        }
        int avail = (ze - zs) - gap * (cnt + 1);
        for (int k = 0; k < cnt; k++)                  /* scale widths down to fit */
            if (sum > avail) pref[k] = pref[k] * avail / sum;
        int used = 0;
        for (int k = 0; k < cnt; k++) used += pref[k];
        int slack = (ze - zs) - gap * (cnt + 1) - used;
        if (slack < 0) slack = 0;
        int pos = zs + gap + (slack ? (int)(wrand() % (uint32_t)slack) : 0);
        if (has_corr) pos = z == 0 ? zs + gap : zs + gap + slack;   /* pin to edge */
        for (int k = 0; k < cnt; k++) {
            int kind = kz[k], w = pref[k];
            if (w >= 24) {
                g_bstart[g_nbands] = (int16_t)pos; g_bend[g_nbands] = (int16_t)(pos + w);
                g_bkind[g_nbands] = (uint8_t)kind;
                if (kind == 3) { g_corr_lo = pos; g_corr_hi = pos + w; }
                g_nbands++;
            }
            pos += w + gap;
        }
        idx += cnt;
    }
    if (getenv("TERRA_DBG"))
        for (int b = 0; b < g_nbands; b++) {
            char m[48];
            snprintf(m, sizeof m, "BIOME %d %d %d", g_bkind[b], g_bstart[b], g_bend[b]);
            mote->log(m);
        }
}
/* The bands are not stored with a world: they come out of its seed again. The
 * biome pass is the first thing a new world draws from the generator, so
 * replaying it gives the same bands. For loaded worlds and co-op guests. */
void world_rebuild_biomes(void) {
    wg_rng = g_seed | 1u;
    gen_biomes();
}

static void carve_worm(int c, int r, int len, int rad_max, uint8_t fill) {
    float x = c, y = r, ang = wrandf() * 6.28318f;
    for (int i = 0; i < len; i++) {
        int rad = 1 + (int)(wrand() % (uint32_t)rad_max);
        for (int dy = -rad; dy <= rad; dy++)
            for (int dx = -rad; dx <= rad; dx++) {
                if (dx * dx + dy * dy > rad * rad + 1) continue;
                int cc = (int)x + dx, rr = (int)y + dy;
                if ((unsigned)cc >= WCOLS || rr < 2 || rr >= WROWS - 2) continue;
                if (fill == T_AIR && g_fgm[rr * WCOLS + cc] == T_AIR) continue;
                g_fgm[rr * WCOLS + cc] = fill;
            }
        ang += (wrandf() - 0.5f) * 1.1f;
        x += 1.6f * cosf(ang);
        y += 1.0f * sinf(ang) + 0.12f;        /* slight downward drift */
        if (x < 3) x = 3;
        if (x > WCOLS - 4) x = WCOLS - 4;
        if (y < ROW_SURFACE_MIN) { y = ROW_SURFACE_MIN; ang = -ang; }
        if (y > WROWS - 6) { y = WROWS - 6; ang = -ang; }
    }
}

static void vein(int c, int r, int n, uint8_t ore, uint8_t host) {
    float x = c, y = r;
    for (int i = 0; i < n; i++) {
        for (int dy = 0; dy <= 1; dy++)
            for (int dx = 0; dx <= 1; dx++) {
                int cc = (int)x + dx, rr = (int)y + dy;
                if ((unsigned)cc >= WCOLS || (unsigned)rr >= WROWS) continue;
                uint8_t *p = &g_fgm[rr * WCOLS + cc];
                if (*p == host || *p == T_DIRT || *p == T_STONE) *p = ore;
            }
        x += (wrandf() - 0.5f) * 2.4f;
        y += (wrandf() - 0.5f) * 2.4f;
    }
}

static void plant_tree(int c, int ground_r, int h) {
    /* trunk only — the crown + branches are drawn as sprites over trunk tops */
    for (int i = 1; i <= h; i++) world_set_fg(c, ground_r - i, T_TRUNK);
}

static void chest_loot(Chest *ch, int depth_r) {
    int s = 0;
    ch->s[s++] = (Slot){ I_TORCH, (uint8_t)wrandi(4, 10) };
    if (wrand() & 1) ch->s[s++] = (Slot){ I_ARROW, (uint8_t)wrandi(8, 20) };
    if (depth_r > 130) ch->s[s++] = (Slot){ I_IRON_BAR, (uint8_t)wrandi(2, 5) };
    else ch->s[s++] = (Slot){ I_COPPER_BAR, (uint8_t)wrandi(2, 5) };
    if (depth_r > 160 && (wrand() & 1)) ch->s[s++] = (Slot){ I_GOLD_BAR, (uint8_t)wrandi(1, 3) };
    if (wrand() % 2 == 0) ch->s[s++] = (Slot){ I_POTION_HEAL, (uint8_t)wrandi(1, 3) };
    if (wrand() % 3 != 0) ch->s[s++] = (Slot){ I_COIN, (uint8_t)wrandi(3, 15) };
    if (depth_r > 110 && wrand() % 3 == 0) ch->s[s++] = (Slot){ I_MUSHROOM, (uint8_t)wrandi(1, 3) };
    if (depth_r > 120 && wrand() % 3 != 0 && s < CHEST_SLOTS) ch->s[s++] = (Slot){ I_LIFE_CRYSTAL, 1 };
}

void world_generate(uint32_t seed) {
    memset(g_explored, 0, sizeof(g_explored));   /* a fresh world is unexplored */
    g_seed = seed;
    gen_stage = 0;
}

int world_gen_step(void) {
    switch (gen_stage++) {
    case 0: {                                           /* terrain fill */
        wg_rng = g_seed | 1u;
        gen_biomes();                                   /* seed the biome layout first */
        for (int i = 0; i < MAX_CHESTS; i++) g_chests[i].c = -1;
        for (int c = 0; c < WCOLS; c++) {
            float n = fbm2(c * 0.012f, 3.7f, g_seed, 4);
            float n2 = fbm2(c * 0.055f, 9.1f, g_seed + 7, 2);
            int h = ROW_SURFACE_MIN + 8 + (int)(n * 20.0f + n2 * 5.0f);
            int biome = biome_of(c);
            if (biome == 2) h = (h * 2 + (ROW_SURFACE_MIN + 16)) / 3;   /* flatter desert */
            int dirt_end = h + 32 + (int)(fbm2(c * 0.03f, 21.0f, g_seed + 13, 2) * 14.0f);
            for (int r = 0; r < WROWS; r++) {
                uint8_t t = T_AIR, w = W_NONE;
                if (r >= ROW_HELL) {
                    t = T_ASH; w = W_ASH;
                    /* big hell caverns via noise */
                    float hn = fbm2(c * 0.045f, r * 0.06f, g_seed + 31, 3);
                    if (hn > 0.52f && r > ROW_HELL + 2 && r < WROWS - 3) { t = T_AIR; }
                } else if (r >= h) {
                    if (r < dirt_end) {
                        t = T_DIRT; w = (r > h + 1) ? W_DIRT : W_NONE;   /* grass is a cosmetic cap */
                        if (biome == 1) { t = (r <= h + 7) ? T_SNOW : T_DIRT; w = (r > h + 7) ? W_DIRT : ((r > h + 1) ? W_SNOW : W_NONE); }
                        if (biome == 2) { t = (r <= h + 14) ? T_SAND : T_DIRT; w = W_NONE; }
                        if (biome == 3 && r == h) t = T_DIRT;   /* corruption: bare dirt */
                    } else {
                        t = T_STONE; w = W_STONE;
                        if (biome == 3 && fbm2(c * 0.07f, r * 0.07f, g_seed + 41, 2) > 0.56f) t = T_EBON;
                    }
                }
                g_fgm[r * WCOLS + c] = t;
                g_bgm[r * WCOLS + c] = (uint8_t)w;
            }
        }
        return 12;
    }
    case 1: {                                           /* caves */
        for (int i = 0; i < 62; i++)
            carve_worm(wrandi(4, WCOLS - 5), wrandi(ROW_DIRT_END + 6, ROW_HELL - 14),
                       wrandi(24, 80), 2, T_AIR);
        for (int i = 0; i < 14; i++)                       /* shallow crawlspaces */
            carve_worm(wrandi(4, WCOLS - 5), wrandi(ROW_SURFACE_MAX + 10, ROW_DIRT_END + 10),
                       wrandi(14, 34), 1, T_AIR);
        /* surface entrances */
        for (int i = 0; i < 6; i++) {
            int c = wrandi(10, WCOLS - 10);
            if (c > WCOLS / 2 - 24 && c < WCOLS / 2 + 24) continue;
            carve_worm(c, world_surface_row_uncached(c) + 3, wrandi(16, 38), 1, T_AIR);
        }
        /* noise pockets deep down */
        for (int r = 135; r < ROW_HELL - 4; r++)
            for (int c = 3; c < WCOLS - 3; c++)
                if (fbm2(c * 0.09f, r * 0.09f, g_seed + 57, 3) > 0.655f)
                    g_fgm[r * WCOLS + c] = T_AIR;
        return 30;
    }
    case 2: {                                           /* ores + clay */
        for (int i = 0; i < 100; i++) vein(wrandi(4, WCOLS - 5), wrandi(ROW_SURFACE_MAX, 165), wrandi(4, 9), T_COPPER, T_STONE);
        for (int i = 0; i < 80; i++)  vein(wrandi(4, WCOLS - 5), wrandi(110, 195), wrandi(4, 8), T_IRON, T_STONE);
        for (int i = 0; i < 52; i++)  vein(wrandi(4, WCOLS - 5), wrandi(150, ROW_HELL - 4), wrandi(3, 7), T_GOLD, T_STONE);
        for (int i = 0; i < 60; i++)  vein(wrandi(4, WCOLS - 5), wrandi(ROW_SURFACE_MAX, 120), wrandi(4, 10), T_CLAY, T_DIRT);
        /* demonite deep in corruption */
        if (g_corr_lo >= 0)
            for (int i = 0; i < 10; i++)  vein(wrandi(g_corr_lo, g_corr_hi - 1), wrandi(120, 190), wrandi(3, 6), T_DEMONITE, T_STONE);
        /* hellstone in the underworld ash */
        for (int i = 0; i < 55; i++)  vein(wrandi(4, WCOLS - 5), wrandi(ROW_HELL + 4, WROWS - 6), wrandi(3, 7), T_HELLSTONE, T_ASH);
        return 45;
    }
    case 3: {                                           /* corruption chasms + altars */
        for (int i = 0; g_corr_lo >= 0 && i < 3; i++) {
            int c = wrandi(g_corr_lo + 6, g_corr_hi - 6);
            int top = 0; while (top < WROWS - 1 && !g_tiles[g_fgm[top * WCOLS + c]].solid) top++;
            int depth = wrandi(50, 80);
            for (int r = top; r < top + depth && r < ROW_HELL - 6; r++)
                for (int dc = -2; dc <= 2; dc++) {
                    int cc = c + dc;
                    if ((unsigned)cc >= WCOLS) continue;
                    g_fgm[r * WCOLS + cc] = T_AIR;
                    /* ebonstone lining */
                    for (int lc = -5; lc <= 5; lc++) {
                        int c2 = c + lc; int idx = r * WCOLS + c2;
                        if ((unsigned)c2 < WCOLS && (g_fgm[idx] == T_DIRT || g_fgm[idx] == T_STONE))
                            g_fgm[idx] = T_EBON;
                    }
                }
            /* demon altar at the bottom */
            int br = top + depth;
            if (br < ROW_HELL - 6) {
                while (br < ROW_HELL - 4 && !g_tiles[g_fgm[br * WCOLS + c]].solid) br++;
                g_fgm[(br - 1) * WCOLS + c] = T_ALTAR; g_fgm[(br - 1) * WCOLS + c + 1] = T_ALTAR;
                g_fgm[(br - 2) * WCOLS + c] = T_ALTAR; g_fgm[(br - 2) * WCOLS + c + 1] = T_ALTAR;
                vein(c - 3, br - 6, 8, T_DEMONITE, T_EBON);
            }
        }
        return 55;
    }
    case 4: {                                           /* liquids */
        /* underground water pockets */
        for (int r = 100; r < ROW_LAVA; r++)
            for (int c = 2; c < WCOLS - 2; c++)
                if (g_fgm[r * WCOLS + c] == T_AIR &&
                    fbm2(c * 0.05f, r * 0.05f, g_seed + 77, 2) > 0.635f)
                    set_liq(c, r, 7, 0);
        /* deep + hell lava */
        for (int r = ROW_LAVA; r < WROWS - 2; r++)
            for (int c = 2; c < WCOLS - 2; c++) {
                if (g_fgm[r * WCOLS + c] != T_AIR) continue;
                if (r >= ROW_HELL + 14 || (r < ROW_HELL &&
                    fbm2(c * 0.05f, r * 0.05f, g_seed + 78, 2) > 0.58f))
                    set_liq(c, r, 7, 1);
            }
        /* surface lakes: fill dips below the local water line */
        for (int i = 0; i < 6; i++) {
            int c = wrandi(12, WCOLS - 12);
            if (c > WCOLS / 2 - 34 && c < WCOLS / 2 + 34) continue;   /* not at spawn */
            int r0 = 0; while (r0 < WROWS - 1 && !g_tiles[g_fgm[r0 * WCOLS + c]].solid) r0++;
            if (biome_of(c) == 2) continue;
            for (int dc = -6; dc <= 6; dc++) {
                int cc = c + dc;
                int rr = 0; while (rr < WROWS - 1 && !g_tiles[g_fgm[rr * WCOLS + cc]].solid) rr++;
                for (int r = r0 > rr ? r0 : rr; r >= r0 - 2 && r > 2; r--)
                    if (!g_tiles[g_fgm[r * WCOLS + cc]].solid && r >= r0)
                        set_liq(cc, r, 7, 0);
            }
        }
        world_settle_liquids();       /* pool everything now, not when visited */
        return 68;
    }
    case 5: {                                           /* surface cache + flora */
        for (int c = 0; c < WCOLS; c++) surf_update_col(c);
        int last_tree = 0;
        for (int c = 4; c < WCOLS - 4; c++) {
            int r = g_surf[c];
            uint8_t ground = fg_at(c, r);
            int biome = biome_of(c);
            if ((ground == T_DIRT || (biome == 1 && ground == T_SNOW)) && fg_at(c, r - 1) == T_AIR) {
                int flat = fg_at(c - 1, r) != T_AIR && fg_at(c + 1, r) != T_AIR;
                if (flat && c - last_tree > 4 && wrand() % 3 != 0 && biome != 2 && biome != 3) {
                    plant_tree(c, r, wrandi(4, 7)); last_tree = c;
                } else if (wrand() % 6 == 0 && biome == 0) {
                    world_set_fg(c, r - 1, T_FLOWER);
                }
            }
        }
        /* glowing mushrooms on deep cave floors */
        for (int i = 0; i < 700; i++) {
            int c = wrandi(4, WCOLS - 5), r = wrandi(95, ROW_HELL - 6);
            if (fg_at(c, r) == T_AIR && !BG_LIQ(bg_at(c, r)) && g_tiles[fg_at(c, r + 1)].solid == 1 &&
                (fg_at(c, r + 1) == T_STONE || fg_at(c, r + 1) == T_DIRT))
                if (wrand() % 2 == 0) world_set_fg(c, r, T_MUSH);
        }
        return 80;
    }
    case 6: {                                           /* chests */
        int placed = 0;
        for (int tries = 0; tries < 9000 && placed < 26; tries++) {
            int c = wrandi(6, WCOLS - 8), r = wrandi(ROW_SURFACE_MAX + 20, ROW_HELL - 8);
            if (fg_at(c, r) != T_AIR || fg_at(c + 1, r) != T_AIR) continue;
            if (fg_at(c, r - 1) != T_AIR || fg_at(c + 1, r - 1) != T_AIR) continue;
            if (g_tiles[fg_at(c, r + 1)].solid != 1 || g_tiles[fg_at(c + 1, r + 1)].solid != 1) continue;
            if (BG_LIQ(bg_at(c, r))) continue;
            Chest *ch = world_chest_create(c, r - 1);
            if (!ch) break;
            chest_loot(ch, r);
            world_set_fg(c, r, T_CHEST); world_set_fg(c + 1, r, T_CHEST);
            world_set_fg(c, r - 1, T_CHEST); world_set_fg(c + 1, r - 1, T_CHEST);
            placed++;
        }
        return 90;
    }
    case 7: {                                           /* spawn area */
        spawn_c = WCOLS / 2;
        /* make sure the spawn pocket is safe: clear debris above EACH column's
         * own surface. (Clearing relative to the spawn column's row carved
         * higher neighbouring ground out from under its trees -> floaters.) */
        for (int dc = -4; dc <= 4; dc++) {
            int cc = spawn_c + dc;
            int rc = g_surf[cc];
            for (int rr = rc - 8; rr < rc; rr++) {
                uint8_t t = fg_at(cc, rr);
                if (t != T_LEAF && t != T_TRUNK) world_set_fg(cc, rr, T_AIR);
                set_liq(cc, rr, 0, 0);
            }
        }
        g_pl.spawn_c = (int16_t)spawn_c;
        g_pl.spawn_r = (int16_t)(g_surf[spawn_c] - 1);
        for (int c = 0; c < WCOLS; c++) surf_update_col(c);
        world_backfill_walls();        /* nothing below the surface line is sky-backed */
        return 100;
    }
    }
    return 100;
}

/* ------------------------------------------------------- wall backfill ------
 * Gen leaves the top ~2 soil rows wall-less so open trenches show sky — but
 * under an OVERHANG those same rows sit below the column's natural-surface
 * line, so digging them exposed the cave-black backdrop (user's bug report).
 * Give every cell BELOW the natural line a biome wall; the line itself stays
 * sky-backed. Runs at gen, and ONCE on loading an older save (meta flag) so
 * walls a player has axed out are never resurrected. */
static uint8_t backfill_wall_for(uint8_t t, int r) {
    switch (t) {
    case T_SNOW:      return W_SNOW;
    case T_EBON:      return W_EBON;
    case T_ASH: case T_HELLSTONE: return W_ASH;
    case T_STONE: case T_COPPER: case T_IRON: case T_GOLD:
    case T_DEMONITE: case T_OBSIDIAN: return W_STONE;
    case T_AIR:       return r >= ROW_HELL ? W_ASH : (r > ROW_DIRT_END ? W_STONE : W_DIRT);
    default:          return t <= T_OBSIDIAN ? W_DIRT : 0;   /* dirt/sand/clay/grass; skip built */
    }
}
void world_backfill_walls(void) {
    for (int c = 0; c < WCOLS; c++) {
        for (int r = g_surf_nat[c] + 1; r < WROWS - 1; r++) {
            uint8_t b = g_bgm[r * WCOLS + c];
            if (BG_WALL(b)) continue;
            uint8_t w = backfill_wall_for(g_fgm[r * WCOLS + c], r);
            if (w) g_bgm[r * WCOLS + c] = (uint8_t)((b & 0xF0) | w);
        }
    }
}

/* helper used before the surf cache exists */
int world_surface_row_uncached(int c) {
    int r = 0;
    while (r < WROWS - 1 && !g_tiles[g_fgm[r * WCOLS + c]].solid) r++;
    return r;
}

/* --------------------------------------------------------------- liquids ----
 * Cellular flow inside a window around the camera, alternating scan direction
 * to avoid left bias. Runs every other frame. */
static uint8_t liq_flip, liq_level;        /* liq_level: in play, not while a world is made (seeds stay as they were) */
static int liquid_pass(int c0, int c1, int r0, int r1) {
    int moved = 0;
    liq_flip ^= 1;
    for (int r = r1; r >= r0; r--) {
        for (int ci = c0; ci <= c1; ci++) {
            int c = liq_flip ? (c1 - (ci - c0)) : ci;
            uint8_t b = g_bgm[r * WCOLS + c];
            int lv = BG_LIQ(b);
            if (!lv) continue;
            int lava = BG_IS_LAVA(b) ? 1 : 0;
            /* settle into the cell below */
            uint8_t below_t = fg_at(c, r + 1);
            if (g_tiles[below_t].solid != 1) {
                uint8_t bb = g_bgm[(r + 1) * WCOLS + c];
                int blv = BG_LIQ(bb), blava = BG_IS_LAVA(bb) ? 1 : 0;
                if (blv && blava != lava) {              /* lava + water -> obsidian */
                    world_set_fg(c, r + 1, T_OBSIDIAN);
                    set_liq(c, r + 1, 0, 0);
                    set_liq(c, r, lv - 1 > 0 ? lv - 1 : 0, lava);
                    moved++;
                    continue;
                }
                if (blv < 7) {
                    int mv = 7 - blv; if (mv > lv) mv = lv;
                    set_liq(c, r + 1, blv + mv, lava);
                    lv -= mv; moved++;
                    set_liq(c, r, lv, lava);
                    if (!lv) continue;
                }
            }
            if (lv <= 1) continue;
            /* spread sideways: equalise with the lower neighbour */
            int dir = (liq_flip ? -1 : 1);
            for (int k = 0; k < 2; k++, dir = -dir) {
                int cc = c + dir;
                if (g_tiles[fg_at(cc, r)].solid == 1) continue;
                uint8_t nb = g_bgm[r * WCOLS + cc];
                int nlv = BG_LIQ(nb), nlava = BG_IS_LAVA(nb) ? 1 : 0;
                if (nlv && nlava != lava) {
                    world_set_fg(cc, r, T_OBSIDIAN);
                    set_liq(cc, r, 0, 0);
                    set_liq(c, r, lv - 1, lava);
                    moved++;
                    break;
                }
                if (nlv < lv - 1) {
                    set_liq(cc, r, nlv + 1, lava);
                    lv -= 1; moved++;
                    set_liq(c, r, lv, lava);
                    if (lv <= 1) break;
                } else if (liq_level && nlv == lv - 1) {
                    /* a slope of one step a tile would stay for ever: hand one part on to the
                     * first cell further along that is two lower, as long as the water is one surface */
                    int x = cc + dir, n = 0;
                    while (n < 24 && x >= c0 && x <= c1 && g_tiles[fg_at(x, r)].solid != 1) {
                        uint8_t xb = g_bgm[r * WCOLS + x]; int xl = BG_LIQ(xb);
                        if (xl && (BG_IS_LAVA(xb) ? 1 : 0) != lava) break;
                        if (xl > nlv) break;
                        if (xl < nlv) { set_liq(x, r, xl + 1, lava); lv -= 1; moved++; set_liq(c, r, lv, lava); break; }
                        x += dir; n++;
                    }
                    if (lv <= 1) break;
                }
            }
        }
    }
    return moved;
}

void world_liquid_tick(void) {
    int c0 = mote_clampi(g_cam_x / TILE - 22, 1, WCOLS - 2);
    int c1 = mote_clampi(g_cam_x / TILE + 38, 1, WCOLS - 2);
    int r0 = mote_clampi(g_cam_y / TILE - 20, 1, WROWS - 3);
    int r1 = mote_clampi(g_cam_y / TILE + 36, 1, WROWS - 3);
    liq_level = 1; liquid_pass(c0, c1, r0, r1); liq_level = 0;
}

/* co-op host: liquids also flow around the FRIEND's position */
void world_liquid_tick_at(int px, int py) {
    int c0 = mote_clampi(px / TILE - 30, 1, WCOLS - 2);
    int c1 = mote_clampi(px / TILE + 30, 1, WCOLS - 2);
    int r0 = mote_clampi(py / TILE - 28, 1, WROWS - 3);
    int r1 = mote_clampi(py / TILE + 28, 1, WROWS - 3);
    liq_level = 1; liquid_pass(c0, c1, r0, r1); liq_level = 0;
}

/* gen-time: run the automaton over the WHOLE world until it stops moving, so
 * worldgen water starts pooled instead of hanging mid-air until visited */
void world_settle_liquids(void) {
    for (int i = 0; i < 220; i++)
        if (!liquid_pass(1, WCOLS - 2, 1, WROWS - 3)) break;
}


/* ------------------------------------------------------------- growth ------ */
void world_grow_tick(void) {
    for (int i = 0; i < 30; i++) {
        int c = wrandi(2, WCOLS - 3), r = wrandi(2, WROWS - 3);
        uint8_t t = fg_at(c, r);
        if (t == T_SAPLING) {
            if (wrand() % 24 == 0 && fg_at(c, r - 4) == T_AIR && fg_at(c, r - 5) == T_AIR)
                plant_tree(c, r + 1, wrandi(4, 6));
        }
    }
}

/* ------------------------------------------------------------- title scene --
 * A real surface strip rendered by the normal engine path behind the title
 * menu — actual tiles, actual autotiling, actual tree crowns. Overwritten the
 * moment a world is generated or loaded. */
void world_title_scene(void) {
    memset(g_fgm, T_AIR, WCOLS * WROWS);
    memset(g_bgm, 0, WCOLS * WROWS);
    g_nbands = 0;                                  /* all forest */
    wg_rng = 424242u;
    g_seed = 424242u;                              /* stable title skyline (mountains seed off g_seed) */
    for (int c = 0; c < WCOLS; c++) {
        /* dead flat — any height change reads as a distracting terrace step
         * behind the menu; the hills and trees carry the visual variety */
        int sr = 66;
        for (int r = sr; r < WROWS && r < sr + 40; r++) {
            /* T_DIRT surface like the REAL gen (grass_cap sprites add the
             * green) — a T_GRASS tile row borders green on its BOTTOM edge
             * too and made a second grass line above the dirt */
            g_fgm[r * WCOLS + c] = (uint8_t)(r < sr + 12 ? T_DIRT : T_STONE);
            if (r > sr) set_bg_wall(c, r, r < sr + 12 ? W_DIRT : W_STONE);
        }
    }
    world_rebuild_caches();
    for (int c = 8; c < WCOLS - 8; c += wrandi(7, 13))    /* a healthy forest */
        if (wrand() % 4) plant_tree(c, g_surf[c], wrandi(4, 7));
    world_rebuild_caches();
}

/* --------------------------------------------------------- tree branches ----
 * Branches are cosmetic sprites derived in draw_trees (game.c) from a hash
 * rule — these functions mirror that EXACT rule so branches have physics:
 * stand on them (one-way, like platforms) and grapple onto them. */
static int branch_box(int c, int r, int *x0, int *y0) {
    if (fg_at(c, r) != T_TRUNK) return 0;
    if (fg_at(c, r - 1) != T_TRUNK || fg_at(c, r + 1) != T_TRUNK) return 0;   /* mid-trunk only */
    unsigned h = mote__at_hash(c, r);
    if (h % 4u) return 0;
    *x0 = ((h >> 4) & 1) ? c * TILE - 14 : c * TILE + 6;
    *y0 = r * TILE - 4;
    return 1;                                    /* sprite box is 16x12 */
}
int world_branch_px(int wx, int wy) {            /* anywhere on a branch (grapple) */
    for (int r = (wy - 7) / TILE; r <= (wy + 4) / TILE; r++)
        for (int c = (wx - 21) / TILE; c <= (wx + 14) / TILE; c++) {
            int x0, y0;
            if (!branch_box(c, r, &x0, &y0)) continue;
            if (wx >= x0 && wx < x0 + 16 && wy >= y0 && wy < y0 + 12) return 1;
        }
    return 0;
}
int world_branch_stand(int wx, int wy, float vy, float feet_y) {
    /* EXACTLY the platform rule, at the trunk cell's row: one flat TILE-ALIGNED
     * line (feet snap to r*TILE like any tile), not a pixel-precise arm — a
     * sub-tile surface fights the tile-based landing snap and jitters. */
    if (vy < 0) return 0;                        /* one-way: only when falling */
    int r = wy / TILE;
    if (feet_y > (float)(r * TILE) + 2.0f) return 0;
    for (int c = (wx - 21) / TILE; c <= (wx + 14) / TILE; c++) {
        int x0, y0;
        if (!branch_box(c, r, &x0, &y0)) continue;
        if (wx >= x0 && wx < x0 + 16) return 1;
    }
    return 0;
}

int world_canopy_px(int wx, int wy) {            /* inside a tree crown (grapple) */
    /* crowns are 40x28 sprites over trunk tops (draw_trees):
     * box x in [c*8-16, c*8+24), y in [r*8-20, r*8+8) */
    for (int r = (wy - 7) / TILE; r <= (wy + 20) / TILE; r++)
        for (int c = (wx - 23) / TILE; c <= (wx + 16) / TILE; c++) {
            if (fg_at(c, r) != T_TRUNK || fg_at(c, r - 1) == T_TRUNK) continue;
            int x0 = c * TILE - 16, y0 = r * TILE - 20;
            if (wx >= x0 && wx < x0 + 40 && wy >= y0 && wy < y0 + 28) return 1;
        }
    return 0;
}

int world_canopy_stand(int wx, int wy, float vy, float feet_y) {
    /* stand on tree crowns: same tile-aligned platform rule as branches —
     * the platform row is 2 tiles above the trunk top (crown sprite top is
     * r*8-20; feet at (r-2)*8 stand just inside the leafy dome) */
    if (vy < 0) return 0;
    int r = wy / TILE;
    if (feet_y > (float)(r * TILE) + 2.0f) return 0;
    int rt = r + 2;                                  /* trunk-top row for this platform */
    for (int c = (wx - 23) / TILE; c <= (wx + 16) / TILE; c++) {
        if (fg_at(c, rt) != T_TRUNK || fg_at(c, rt - 1) == T_TRUNK) continue;
        int x0 = c * TILE - 16;
        if (wx >= x0 && wx < x0 + 40) return 1;
    }
    return 0;
}
