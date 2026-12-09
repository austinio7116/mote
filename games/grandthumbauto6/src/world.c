/*
 * Grand Thumb Auto VI — the Thumb Keys: map, ground, sea + sky, buildings, palms.
 *
 * The whole world is assets/world.png (one pixel per 4 m tile, one colour per
 * tile type), baked to world.h. Tile types come from the image's palette, so the
 * map stays in flash: no per-tile RAM.
 */
#include "gt6.h"
#include <stdlib.h>
#include <stdio.h>
#include "world.h"
#include "palm.h"
#include "palm_lo.h"
#include "lamp.h"
#include "boat.h"
#include "sailboat.h"
#include "umbrella.rig.h"
#include "lounger.rig.h"
#include "glows.h"
#include "bld_house.rig.h"
#include "bld_shop.rig.h"
#include "bld_hotel.rig.h"
#include "bld_gas.rig.h"
#include "bld_police.rig.h"
#include "bld_shack.rig.h"
#include "bld_motel.rig.h"
#include "bld_warehouse.rig.h"
#include "bld_mansion.rig.h"
#include "bld_store.rig.h"
#include "bld_hangar.rig.h"
#include "bld_terminal.rig.h"
#include "bld_ctower.rig.h"
#include "palms.h"
#include "trees.h"
#include "bld_dhotel.rig.h"
#include "bld_dhotel_mid.rig.h"
#include "bld_shotel.rig.h"
#include "bld_shotel_mid.rig.h"
#include "bld_dshop.rig.h"
#include "bld_dshop_mid.rig.h"
#include "bld_dtower.rig.h"
#include "bld_dtower_mid.rig.h"
#include "bld_condo.rig.h"
#include "bld_condo_mid.rig.h"
#include "bld_tower.rig.h"
#include "bld_tower2.rig.h"

/* tile colours: keep in step with assets/gen_world.py TILES */
static const uint8_t TILE_RGB[T_COUNT][3] = {
    { 24, 72, 150 }, { 56, 196, 204 }, { 238, 222, 172 }, { 96, 170, 82 }, { 66, 66, 74 },
    { 204, 198, 186 }, { 128, 128, 136 }, { 150, 108, 68 }, { 40, 104, 62 }, { 222, 204, 170 },
    { 44, 120, 60 }, { 176, 186, 90 }, { 120, 160, 70 }, { 110, 150, 110 }, { 90, 90, 96 },
    { 120, 196, 96 }, { 140, 210, 110 }, { 150, 146, 140 },
    { 236, 120, 168 }, { 240, 176, 64 }, { 160, 120, 220 }, { 250, 60, 60 }, { 40, 60, 200 },
    { 200, 90, 40 }, { 60, 200, 120 }, { 250, 250, 90 }, { 90, 220, 250 }, { 180, 140, 110 },
    { 250, 160, 120 }, { 250, 110, 200 },
    { 120, 130, 150 }, { 210, 230, 250 }, { 250, 250, 250 },
};
static uint8_t s_pal_type[256];      /* palette index -> tile type */

int tile_at(int tx, int tz) {
    if (tx < 0 || tz < 0 || tx >= MAPW || tz >= MAPH) return T_DEEP;
    const MoteImage *im = &world_img;
    int i = tz * im->w + tx;
    if (im->format == 2) return s_pal_type[im->indices[i]];
    if (im->format == 1) return s_pal_type[(im->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15];
    uint16_t c = im->pixels[i];
    for (int t = 0; t < T_COUNT; t++)
        if (c == MOTE_RGB565(TILE_RGB[t][0], TILE_RGB[t][1], TILE_RGB[t][2])) return t;
    return T_GRASS;
}
int tile_world(float x, float z) { return tile_at((int)floorf(x / TILE), (int)floorf(z / TILE)); }
int tile_is_land(int t) { return t != T_DEEP && t != T_SHALLOW; }
int tile_is_plot(int t) { return t >= T_HOUSE; }
int tile_drivable(int t) { return t != T_DEEP && t != T_SHALLOW && t != T_MANGROVE && t != T_FOREST && !tile_is_plot(t); }

/* ---------------------------------------------------------------- buildings */
Building g_bld[MAXBLD];
int g_nbld;

static const uint16_t WALLS[] = {
    MOTE_RGB565(250, 190, 205), MOTE_RGB565(176, 232, 214), MOTE_RGB565(168, 212, 246), MOTE_RGB565(252, 238, 160),
    MOTE_RGB565(252, 206, 168), MOTE_RGB565(214, 196, 240), MOTE_RGB565(248, 248, 244), MOTE_RGB565(150, 220, 226) };
static const uint16_t ROOFS[] = {
    MOTE_RGB565(232, 236, 240), MOTE_RGB565(200, 206, 214), MOTE_RGB565(196, 96, 70), MOTE_RGB565(112, 150, 170) };
static const uint16_t ACCENTS[] = {
    MOTE_RGB565(40, 160, 160), MOTE_RGB565(244, 110, 110), MOTE_RGB565(70, 110, 200), MOTE_RGB565(250, 250, 250),
    MOTE_RGB565(60, 170, 90), MOTE_RGB565(250, 150, 40) };

/* a building's paint, from its plot (the same every time, so nothing is stored) */
static void bld_colors(const Building *b, uint16_t *w, uint16_t *r, uint16_t *a) {
    uint32_t hsh = hash2(b->tx, b->tz);
    int t = b->type;
    *w = WALLS[hsh % 8];
    *r = ROOFS[(hsh >> 8) % 4];
    *a = ACCENTS[(hsh >> 16) % 6];
    if (t == T_POLICE) { *w = MOTE_RGB565(236, 236, 232); *a = MOTE_RGB565(40, 70, 200); }
    if (t == T_GAS) { *r = MOTE_RGB565(240, 240, 240); *a = MOTE_RGB565(230, 40, 40); *w = MOTE_RGB565(250, 250, 250); }
    if (t == T_SHACK) { *w = MOTE_RGB565(176, 120, 70); *r = MOTE_RGB565(214, 182, 110); *a = MOTE_RGB565(250, 90, 60); }
    if (t == T_HANGAR) {
        if (b->tz > 100) { *w = MOTE_RGB565(92, 100, 70); *r = MOTE_RGB565(76, 84, 60); *a = MOTE_RGB565(70, 76, 54); }   /* army olive */
        else { *w = MOTE_RGB565(214, 220, 230); *r = MOTE_RGB565(176, 184, 196); *a = MOTE_RGB565(60, 120, 200); }
    }
    if (t == T_TERMINAL) { *w = MOTE_RGB565(248, 248, 244); *r = MOTE_RGB565(210, 214, 220); *a = MOTE_RGB565(40, 190, 200); }
    if (t == T_CTOWER) { *w = MOTE_RGB565(244, 240, 236); *r = MOTE_RGB565(200, 200, 206); *a = MOTE_RGB565(250, 90, 60); }
    if (t == T_WAREHOUSE) { *w = (hsh & 1) ? MOTE_RGB565(200, 196, 190) : MOTE_RGB565(150, 170, 196); *r = MOTE_RGB565(170, 170, 176); }
    if (t == T_MANSION) { *w = MOTE_RGB565(250, 248, 240); *r = MOTE_RGB565(206, 110, 76); *a = MOTE_RGB565(70, 200, 220); }
    if (t == T_STORE) { *w = MOTE_RGB565(240, 240, 236); *a = MOTE_RGB565(240, 60, 120); *r = MOTE_RGB565(200, 200, 200); }
    if (t == T_TOWER) { static const uint16_t TW[] = { MOTE_RGB565(236, 228, 240), MOTE_RGB565(180, 214, 236), MOTE_RGB565(250, 210, 200), MOTE_RGB565(200, 236, 226) };
                        *w = TW[hsh % 4]; *r = MOTE_RGB565(220, 220, 226); }
}
static void buildings_scan(void) {
    g_nbld = 0;
    for (int tz = 0; tz < MAPH; tz++)
        for (int tx = 0; tx < MAPW; tx++) {
            int t = tile_at(tx, tz);
            if (!tile_is_plot(t) || tile_at(tx - 1, tz) == t || tile_at(tx, tz - 1) == t) continue;
            if (g_nbld >= MAXBLD) return;
            int w = 1, h = 1;
            while (tile_at(tx + w, tz) == t) w++;
            while (tile_at(tx, tz + h) == t) h++;
            Building *b = &g_bld[g_nbld++];
            b->tx = (int16_t)tx; b->tz = (int16_t)tz; b->w = (uint8_t)w; b->h = (uint8_t)h; b->type = (uint8_t)t;
            /* face the side with the most street along it */
            int best = 0, bs = -1;
            for (int r = 0; r < 4; r++) {
                int n = 0;
                for (int k = 0; k < (r & 1 ? h : w); k++) {
                    int x = r == 0 ? tx + k : r == 1 ? tx + w : r == 2 ? tx + k : tx - 1;
                    int z = r == 0 ? tz + h : r == 1 ? tz + k : r == 2 ? tz - 1 : tz + k;
                    for (int d = 0; d < 2; d++) {
                        int xx = x + (r == 1 ? d : r == 3 ? -d : 0), zz = z + (r == 0 ? d : r == 2 ? -d : 0);
                        int tt = tile_at(xx, zz);
                        if (tt == T_ROAD || tt == T_WALK || tt == T_BRIDGE) n += 2;
                        else if (tt == T_PLAZA || tt == T_SAND) n += 1;
                    }
                }
                if (n > bs) { bs = n; best = r; }
            }
            if (t == T_MOTEL) best = (best == 2) ? 2 : 0;          /* the motel's long side faces out */
            if (t == T_HANGAR) {
                /* hangars open onto the runway side (or the clearing they stand in) */
                best = tile_at(tx + w / 2, tz - 2) == T_RUNWAY || tile_at(tx + w / 2, tz - 1) == T_RUNWAY ? 2 : 0;
                if (tz > 100) best = 3;                     /* the army shed: towards the track */
            }
            b->rot = (uint8_t)best;
        }
}

/* the model for a building at a detail level (0 full, 1 mid): the city gets the
 * deco set, in two variants per type chosen by the plot's hash */
static const MoteRig *bld_rig_lod(const Building *b, int mid, float *height) {
    int v = hash2(b->tx, b->tz) & 1;
    switch (b->type) {
    case T_HOTEL:
        *height = v ? 17.0f : 18.0f;
        return v ? (mid ? &bld_shotel_mid_rig : &bld_shotel_rig) : (mid ? &bld_dhotel_mid_rig : &bld_dhotel_rig);
    case T_TOWER:
        *height = v ? 57.0f : 50.0f;
        return v ? (mid ? &bld_condo_mid_rig : &bld_condo_rig) : (mid ? &bld_dtower_mid_rig : &bld_dtower_rig);
    case T_SHOP:
        if (b->tz < 180) { *height = 9.0f; return mid ? &bld_dshop_mid_rig : &bld_dshop_rig; }
        break;
    }
    return 0;
}
static const MoteRig *bld_rig(int t) {
    switch (t) {
    case T_SHOP: return &bld_shop_rig;
    case T_HOTEL: return &bld_hotel_rig;
    case T_GAS: return &bld_gas_rig;
    case T_POLICE: return &bld_police_rig;
    case T_SHACK: return &bld_shack_rig;
    case T_MOTEL: return &bld_motel_rig;
    case T_WAREHOUSE: return &bld_warehouse_rig;
    case T_MANSION: return &bld_mansion_rig;
    case T_STORE: return &bld_store_rig;
    case T_HANGAR: return &bld_hangar_rig;
    case T_TERMINAL: return &bld_terminal_rig;
    case T_CTOWER: return &bld_ctower_rig;
    case T_TOWER: return &bld_tower_rig;
    default: return &bld_house_rig;
    }
}
/* rough height of each building, for the distant blocks */
static float bld_height(int t) {
    switch (t) {
    case T_SHOP: return 8.0f; case T_HOTEL: return 17.0f; case T_GAS: return 5.0f; case T_POLICE: return 7.0f;
    case T_SHACK: return 5.0f; case T_MOTEL: return 6.5f; case T_WAREHOUSE: return 7.5f; case T_MANSION: return 9.0f;
    case T_STORE: return 4.2f; case T_TOWER: return 32.0f;
    case T_HANGAR: return 10.0f; case T_TERMINAL: return 9.0f; case T_CTOWER: return 29.0f; default: return 6.5f;
    }
}
/* collision footprint in model space (half extents + centre offset along z) */
static void bld_box(int t, float *hx, float *hz, float *oz) {
    *oz = 0;
    switch (t) {
    case T_SHOP:   *hx = 5.0f; *hz = 4.7f; break;
    case T_HOTEL:  *hx = 7.1f; *hz = 6.1f; break;
    case T_GAS:    *hx = 4.0f; *hz = 1.9f; *oz = -4.0f; break;
    case T_POLICE: *hx = 7.1f; *hz = 6.1f; break;
    case T_SHACK:  *hx = 3.1f; *hz = 2.6f; break;
    case T_MOTEL:  *hx = 11.1f; *hz = 2.9f; *oz = -0.6f; break;
    case T_WAREHOUSE: *hx = 9.1f; *hz = 7.1f; break;
    case T_MANSION: *hx = 7.1f; *hz = 4.6f; break;
    case T_STORE:  *hx = 5.6f; *hz = 4.6f; break;
    case T_HANGAR: *hx = 11.1f; *hz = 9.1f; break;
    case T_TERMINAL: *hx = 15.1f; *hz = 5.1f; break;
    case T_CTOWER: *hx = 3.6f; *hz = 3.6f; break;
    case T_TOWER:  *hx = 7.3f; *hz = 7.3f; break;
    default:       *hx = 3.7f; *hz = 3.1f; *oz = -0.4f; break;
    }
}
static void bld_centre(const Building *b, float *x, float *z) {
    *x = (b->tx + b->w * 0.5f) * TILE;
    *z = (b->tz + b->h * 0.5f) * TILE;
}
static float rot_yaw(int r) { return r == 0 ? 0.0f : r == 1 ? 1.5707963f : r == 2 ? 3.14159265f : -1.5707963f; }
/* the pavement in front of building i (where you'd pull up), and its colour key */
void world_bld_front(int i, float *x, float *z) {
    const Building *b = &g_bld[i];
    float cx, cz; bld_centre(b, &cx, &cz);
    float y = rot_yaw(b->rot), reach = ((b->rot & 1) ? b->w : b->h) * TILE * 0.5f + 2.5f;
    *x = cx + sinf(y) * reach; *z = cz + cosf(y) * reach;
}
float world_bld_top(int t) { return bld_height(t); }
uint16_t world_tile_rgb(int t) { return MOTE_RGB565(TILE_RGB[t][0], TILE_RGB[t][1], TILE_RGB[t][2]); }

/* ------------------------------------------------------------------- palms */
/* a palm grows on a sand or shore-grass tile by hash, kept clear of roads */
static int palm_at(int tx, int tz, float *px, float *pz, float *yaw) {
    int t = tile_at(tx, tz);
    uint32_t h = hash2(tx * 3 + 11, tz * 7 + 5);
    int chance;
    if (t == T_WALK) {
        /* street palms: on the pavement along a road, evenly spaced, never at a corner */
        int rn = tile_at(tx, tz - 1) == T_ROAD, rs = tile_at(tx, tz + 1) == T_ROAD;
        int rw = tile_at(tx - 1, tz) == T_ROAD, re = tile_at(tx + 1, tz) == T_ROAD;
        if (rn + rs + rw + re != 1) return 0;
        int along = (rn || rs) ? tx : tz;
        if (along % 3) return 0;
        for (int k = -1; k <= 1; k += 2) {           /* the pavement continues both ways (not a corner) */
            int a = (rn || rs) ? tile_at(tx + k, tz) : tile_at(tx, tz + k);
            if (a != T_WALK && !tile_is_plot(a)) return 0;
        }
        /* stand it near the kerb */
        float ox = rw ? 0.25f : re ? 0.75f : 0.5f, oz = rn ? 0.25f : rs ? 0.75f : 0.5f;
        *px = (tx + ox) * TILE; *pz = (tz + oz) * TILE;
        *yaw = ((h >> 24) & 255) / 255.0f * 6.28f;
        return 1;
    }
    if (t == T_SAND) chance = 14;
    else if (t == T_GRASS) chance = 5;
    else if (t == T_PLAZA) chance = 6;
    else return 0;
    if ((int)(h % 100) >= chance) return 0;
    for (int dz = -1; dz <= 1; dz++)
        for (int dx = -1; dx <= 1; dx++) {
            int n = tile_at(tx + dx, tz + dz);
            if (n == T_ROAD || n == T_BRIDGE || tile_is_plot(n)) return 0;
        }
    *px = (tx + 0.2f + ((h >> 8) & 255) / 255.0f * 0.6f) * TILE;
    *pz = (tz + 0.2f + ((h >> 16) & 255) / 255.0f * 0.6f) * TILE;
    *yaw = ((h >> 24) & 255) / 255.0f * 6.28f;
    return 1;
}

/* ---------------------------------------------------------- the look (tod) */
/* Three keyed looks, blended by time of day:
 *   DAY     pastel golden hour: periwinkle sky to a peach horizon, teal sea
 *   SUNSET  hot pink and orange, the sun low in the west
 *   NIGHT   indigo to magenta, stars, neon on the buildings, lit windows
 * tod: 0 = day, 0.5 = sunset, 0.62-0.95 = night, back to day at 1. */
typedef struct { uint16_t sky_top, sky_mid, sky_hz, sun, sea_hz, sea_lo, haze, cloud; float ground_k, night; } Look;
static const Look LK_DAY    = { MOTE_RGB565(92, 112, 206), MOTE_RGB565(176, 160, 222), MOTE_RGB565(252, 206, 186), MOTE_RGB565(255, 240, 200),
                                MOTE_RGB565(150, 214, 214), MOTE_RGB565(30, 130, 160), MOTE_RGB565(206, 190, 226), MOTE_RGB565(255, 220, 230), 1.0f, 0.0f };
static const Look LK_SUNSET = { MOTE_RGB565(70, 60, 160), MOTE_RGB565(220, 110, 170), MOTE_RGB565(255, 170, 110), MOTE_RGB565(255, 220, 120),
                                MOTE_RGB565(250, 150, 150), MOTE_RGB565(40, 80, 140), MOTE_RGB565(230, 150, 170), MOTE_RGB565(255, 170, 160), 0.85f, 0.25f };
static const Look LK_NIGHT  = { MOTE_RGB565(14, 12, 44), MOTE_RGB565(54, 28, 96), MOTE_RGB565(150, 52, 140), MOTE_RGB565(220, 220, 250),
                                MOTE_RGB565(90, 40, 110), MOTE_RGB565(10, 16, 44), MOTE_RGB565(60, 40, 100), MOTE_RGB565(90, 60, 130), 0.42f, 1.0f };
static Look s_lk;
static float s_tod;

static Look look_mix(const Look *a, const Look *b, float t) {
    Look o;
    o.sky_top = rgb_mix(a->sky_top, b->sky_top, t); o.sky_mid = rgb_mix(a->sky_mid, b->sky_mid, t);
    o.sky_hz = rgb_mix(a->sky_hz, b->sky_hz, t);    o.sun = rgb_mix(a->sun, b->sun, t);
    o.sea_hz = rgb_mix(a->sea_hz, b->sea_hz, t);    o.sea_lo = rgb_mix(a->sea_lo, b->sea_lo, t);
    o.haze = rgb_mix(a->haze, b->haze, t);          o.cloud = rgb_mix(a->cloud, b->cloud, t);
    o.ground_k = a->ground_k + (b->ground_k - a->ground_k) * t;
    o.night = a->night + (b->night - a->night) * t;
    return o;
}
void world_set_tod(float tod) {
    tod -= floorf(tod);
    s_tod = tod;
    if (tod < 0.35f) s_lk = LK_DAY;
    else if (tod < 0.5f) s_lk = look_mix(&LK_DAY, &LK_SUNSET, (tod - 0.35f) / 0.15f);
    else if (tod < 0.62f) s_lk = look_mix(&LK_SUNSET, &LK_NIGHT, (tod - 0.5f) / 0.12f);
    else if (tod < 0.92f) s_lk = LK_NIGHT;
    else s_lk = look_mix(&LK_NIGHT, &LK_DAY, (tod - 0.92f) / 0.08f);
}
float world_night(void) { return s_lk.night; }
/* golden hour (0..1): the sun low, everything backlit */
float world_gold(void) { float t = s_tod; return t > 0.3f && t < 0.6f ? clampf(1.0f - fabsf(t - 0.46f) / 0.14f, 0, 1) : 0.0f; }
/* which row of the plant sprites: day, dusk, or the violet silhouette —
 * at golden hour the palms go dark against the sky, like the poster */
static int plant_row(void) {
    float night = s_lk.night, gold = world_gold();
    if (night > 0.7f || gold > 0.55f) return 2;
    if (night > 0.3f || gold > 0.2f) return 1;
    return 0;
}

/* --------------------------------------------------------------- sky + sea */
static float s_yaw, s_pitch;
void world_sky_set(float yaw, float pitch) { s_yaw = yaw; s_pitch = pitch; }
#define FOCAL (64.0f / 0.6249f)       /* fov 64 */

/* the skyline: Port Thumb's towers on the horizon to the west, at fixed bearings */
static const struct { float az, w, h; } TOWER[] = {
    { -1.95f, 0.05f, 0.16f }, { -1.88f, 0.035f, 0.24f }, { -1.82f, 0.06f, 0.13f }, { -1.75f, 0.04f, 0.3f },
    { -1.69f, 0.05f, 0.2f }, { -1.62f, 0.03f, 0.36f }, { -1.56f, 0.05f, 0.18f }, { -1.49f, 0.045f, 0.26f },
    { -1.42f, 0.03f, 0.14f }, { -1.36f, 0.05f, 0.22f }, { -1.29f, 0.04f, 0.12f } };
#define NTOWER (int)(sizeof TOWER / sizeof TOWER[0])

void world_bg(uint16_t *fb, int y0, int y1) {
    const Look *L = &s_lk;
    float hz = 64.0f + FOCAL * tanf(clampf(s_pitch, -1.2f, 1.2f));      /* looking down lifts the horizon */
    float night = L->night;
    /* the sun (or moon) low over the sea */
    float sun_az = night > 0.6f ? 2.4f : -1.1f + s_tod * 1.6f;
    float da = wrap_pi(sun_az - s_yaw);
    int sx = 64 + (int)(FOCAL * tanf(clampf(da, -1.3f, 1.3f)));
    int sy = (int)(hz - FOCAL * (night > 0.6f ? 0.5f : 0.16f + 0.2f * (0.5f - s_tod > 0 ? 0.5f - s_tod : 0)));
    int sun_on = fabsf(da) < 0.85f;
    int sr = night > 0.6f ? 5 : 8;
    /* the skyline only when you look back toward town */
    float tw_px[NTOWER]; int tw_on[NTOWER];
    for (int i = 0; i < NTOWER; i++) {
        float d = wrap_pi(TOWER[i].az - s_yaw);
        tw_on[i] = fabsf(d) < 0.8f;
        tw_px[i] = 64 + FOCAL * tanf(clampf(d, -1.3f, 1.3f));
    }
    uint16_t tower_col = rgb_mix(L->sky_hz, L->sky_top, 0.45f);
    for (int y = y0; y < y1; y++) {
        uint16_t *row = fb + y * 128;
        if (y < hz) {
            float t = clampf((hz - y) / 170.0f, 0, 1);
            uint16_t c = t < 0.35f ? rgb_mix(L->sky_hz, L->sky_mid, t / 0.35f) : rgb_mix(L->sky_mid, L->sky_top, (t - 0.35f) / 0.65f);
            for (int x = 0; x < 128; x++) row[x] = c;
            /* long soft clouds, streaky like the poster skies */
            float cy = (hz - y) / FOCAL;
            for (int k = 0; k < 4; k++) {
                float band = 0.06f + k * 0.07f;
                float dd = fabsf(cy - band);
                if (dd > 0.012f) continue;
                float a = (1 - dd / 0.012f) * 0.55f;
                for (int x = 0; x < 128; x++) {
                    float az = s_yaw + atanf((x - 64) / FOCAL);
                    float n = sinf(az * (5 + k * 2) + k * 1.7f) + sinf(az * (11 + k) + k);
                    if (n > 0.6f) row[x] = rgb_mix(row[x], L->cloud, a * clampf(n - 0.6f, 0, 1));
                }
            }
            /* stars */
            if (night > 0.5f && ((y * 37) % 11) == 0)
                for (int x = (y * 53 + (int)(s_yaw * 90)) & 31; x < 128; x += 37) row[x] = rgb_mix(row[x], 0xFFFF, night * 0.8f);
            /* sun / moon with a glow */
            if (sun_on && y > sy - 22 && y < sy + 22) {
                for (int x = sx - 22; x <= sx + 22; x++) {
                    if (x < 0 || x > 127) continue;
                    int d2 = (x - sx) * (x - sx) + (y - sy) * (y - sy);
                    int gr2 = night > 0.6f ? 144 : 484;
                    if (d2 < sr * sr) row[x] = L->sun;
                    else if (d2 < gr2) row[x] = rgb_mix(row[x], L->sun, 0.45f * (1 - d2 / (float)gr2));
                }
            }
            /* towers */
            for (int i = 0; i < NTOWER; i++) {
                if (!tw_on[i]) continue;
                int top = (int)(hz - FOCAL * TOWER[i].h * 0.35f);
                if (y < top) continue;
                int hw = (int)(FOCAL * TOWER[i].w * 0.35f) + 1;
                for (int x = (int)tw_px[i] - hw; x <= (int)tw_px[i] + hw; x++) {
                    if (x < 0 || x > 127) continue;
                    uint16_t tc = tower_col;
                    if (night > 0.4f && ((x * 3 + y * 5) % 7) == 0 && ((x + y) & 1)) tc = MOTE_RGB565(255, 200, 120);
                    row[x] = tc;
                }
            }
        } else {
            float t = clampf((y - hz) / 60.0f, 0, 1);
            uint16_t c = rgb_mix(L->sea_hz, L->sea_lo, t);
            for (int x = 0; x < 128; x++) row[x] = c;
            /* the sky glittering on the water, strongest under the sun */
            if (((y * 7) & 3) == 0)
                for (int x = (y * 13) & 15; x < 128; x += 19) {
                    float k = 0.3f + (sun_on && abs(x - sx) < 14 ? 0.5f : 0);
                    row[x] = rgb_mix(c, night > 0.6f ? MOTE_RGB565(255, 120, 220) : L->sun, k);
                }
        }
    }
}

/* ------------------------------------------------------------------- relief */
/* Heights (metres): the sea is 0, beaches 0.35, land and roads 0.8, pavements and
 * squares 0.95 (a kerb), docks 1.0, and bridge decks ramp up to BRIDGE_TOP over the
 * water. Steps between them are drawn as slopes (beaches into the sea) or kerbs. */
#define H_SAND 0.35f
#define H_LAND 0.8f
#define H_WALK 0.95f
#define H_DOCK 1.05f
#define BRIDGE_TOP 5.6f
static float tile_h(int t) {
    switch (t) {
    case T_DEEP: case T_SHALLOW: return 0.0f;
    case T_SAND: return H_SAND;
    case T_WALK: case T_PLAZA: return H_WALK;
    case T_DOCK: return H_DOCK;
    case T_HOUSE: case T_SAFE: case T_MANSION: return H_LAND;
    case T_MARSH: return 0.45f;
    default: return tile_is_plot(t) ? H_WALK : H_LAND;
    }
}

/* bridges: each connected run of bridge tiles on the map becomes one bridge with
 * a smooth centreline (the tiles binned along its main axis), a width, and a
 * deck that ramps up from the shore to clear the water and back down. Works for
 * any direction: causeways, key-to-key spans, river crossings. */
#define MAXBR 64
#define BRPTS 72
typedef struct {
    int n;                       /* centreline points */
    float px[BRPTS], pz[BRPTS];  /* centreline, metres */
    float s[BRPTS];              /* distance along it */
    float len, hw, top;          /* length, half width, peak deck height */
    float x0, z0, x1, z1;        /* bounds */
} Bridge;
static Bridge s_br[MAXBR];
static int s_nbr;
#define BRTILES 2600
static int16_t s_bt[BRTILES][2];
static int16_t s_bcomp[BRTILES];

static void bridges_init(void) {
    int n = 0;
    for (int z = 0; z < MAPH; z++)
        for (int x = 0; x < MAPW; x++)
            if (tile_at(x, z) == T_BRIDGE && n < BRTILES) { s_bt[n][0] = (int16_t)x; s_bt[n][1] = (int16_t)z; s_bcomp[n] = -1; n++; }
    s_nbr = 0;
    static int16_t stack[BRTILES];
    for (int i = 0; i < n && s_nbr < MAXBR; i++) {
        if (s_bcomp[i] >= 0) continue;
        int c = s_nbr, sp = 0, cnt = 0;
        stack[sp++] = (int16_t)i; s_bcomp[i] = (int16_t)c;
        float sx = 0, sz = 0, sxx = 0, szz = 0, sxz = 0;
        int ids_lo = i;
        (void)ids_lo;
        while (sp) {
            int k = stack[--sp];
            float x = s_bt[k][0] + 0.5f, z = s_bt[k][1] + 0.5f;
            sx += x; sz += z; sxx += x * x; szz += z * z; sxz += x * z; cnt++;
            for (int j = 0; j < n; j++) {
                if (s_bcomp[j] >= 0) continue;
                int dx = s_bt[j][0] - s_bt[k][0], dz = s_bt[j][1] - s_bt[k][1];
                if (dx >= -1 && dx <= 1 && dz >= -1 && dz <= 1) { s_bcomp[j] = (int16_t)c; stack[sp++] = (int16_t)j; }
            }
        }
        if (cnt < 3) {                       /* too small to be a bridge: untag it, so the next
                                                bridge doesn't inherit these tiles under the same id */
            for (int j = 0; j < n; j++) if (s_bcomp[j] == c) s_bcomp[j] = -2;
            continue;
        }
        s_nbr++;
        Bridge *b = &s_br[c];
        /* main axis from the covariance */
        float mx = sx / cnt, mz = sz / cnt;
        float cxx = sxx / cnt - mx * mx, czz = szz / cnt - mz * mz, cxz = sxz / cnt - mx * mz;
        float ang = 0.5f * atan2f(2 * cxz, cxx - czz);
        float ax = cosf(ang), az = sinf(ang);
        float tmin = 1e9f, tmax = -1e9f;
        for (int j = 0; j < n; j++) if (s_bcomp[j] == c) {
            float t = (s_bt[j][0] + 0.5f - mx) * ax + (s_bt[j][1] + 0.5f - mz) * az;
            if (t < tmin) tmin = t; if (t > tmax) tmax = t;
        }
        float L = tmax - tmin + 1;
        int nb = (int)(L / 1.5f) + 2; if (nb > BRPTS) nb = BRPTS; if (nb < 2) nb = 2;
        float bs[BRPTS], bp[BRPTS]; int bc[BRPTS];
        for (int k = 0; k < nb; k++) { bs[k] = 0; bp[k] = 0; bc[k] = 0; }
        for (int j = 0; j < n; j++) if (s_bcomp[j] == c) {
            float x = s_bt[j][0] + 0.5f - mx, z = s_bt[j][1] + 0.5f - mz;
            float t = x * ax + z * az, p = -x * az + z * ax;
            int k = (int)((t - tmin) / L * (nb - 1) + 0.5f);
            if (k < 0) k = 0; if (k >= nb) k = nb - 1;
            bp[k] += p; bc[k]++;
        }
        /* fill empty bins, then smooth the perpendicular offset */
        float last = 0;
        for (int k = 0; k < nb; k++) { if (bc[k]) { bp[k] /= bc[k]; last = bp[k]; } else bp[k] = last; }
        for (int pass = 0; pass < 4; pass++)
            for (int k = 1; k < nb - 1; k++) bs[k] = (bp[k - 1] + 2 * bp[k] + bp[k + 1]) * 0.25f;
        for (int k = 1; k < nb - 1; k++) bp[k] = bs[k] ? bs[k] : bp[k];
        b->n = nb;
        b->x0 = b->z0 = 1e9f; b->x1 = b->z1 = -1e9f;
        float acc = 0;
        for (int k = 0; k < nb; k++) {
            float t = tmin - 0.5f + (L) * k / (nb - 1);
            float x = mx + ax * t - az * bp[k], z = mz + az * t + ax * bp[k];
            b->px[k] = x * TILE; b->pz[k] = z * TILE;
            if (k) acc += sqrtf((b->px[k] - b->px[k - 1]) * (b->px[k] - b->px[k - 1]) + (b->pz[k] - b->pz[k - 1]) * (b->pz[k] - b->pz[k - 1]));
            b->s[k] = acc;
            if (b->px[k] < b->x0) b->x0 = b->px[k]; if (b->px[k] > b->x1) b->x1 = b->px[k];
            if (b->pz[k] < b->z0) b->z0 = b->pz[k]; if (b->pz[k] > b->z1) b->z1 = b->pz[k];
        }
        b->len = acc;
        b->hw = clampf(cnt * TILE * TILE / (L * TILE) * 0.5f, 3.5f, 7.0f);
        b->top = clampf(b->len * 0.09f, 0.4f, 5.6f - 0.8f);
        b->x0 -= 10; b->z0 -= 10; b->x1 += 10; b->z1 += 10;
    }
}
static float br_deck(const Bridge *b, float s) {
    float d = s < b->len - s ? s : b->len - s;
    return 0.8f + clampf(d * 0.16f, 0, b->top);
}
/* nearest point on a bridge's centreline: distance along, perpendicular offset,
 * and the direction there. Returns -1 if not on it. */
static int br_locate(float x, float z, float *s_out, float *off, float *dx, float *dz) {
    for (int i = 0; i < s_nbr; i++) {
        Bridge *b = &s_br[i];
        if (x < b->x0 || x > b->x1 || z < b->z0 || z > b->z1) continue;
        float best = 1e9f; float bs = 0, bo = 0, bdx = 1, bdz = 0;
        for (int k = 0; k < b->n - 1; k++) {
            float ex = b->px[k + 1] - b->px[k], ez = b->pz[k + 1] - b->pz[k];
            float l2 = ex * ex + ez * ez; if (l2 < 1e-4f) continue;
            float tt = clampf(((x - b->px[k]) * ex + (z - b->pz[k]) * ez) / l2, 0, 1);
            float qx = b->px[k] + ex * tt, qz = b->pz[k] + ez * tt;
            float d2 = (x - qx) * (x - qx) + (z - qz) * (z - qz);
            if (d2 < best) {
                float l = sqrtf(l2);
                best = d2; bs = b->s[k] + tt * l; bdx = ex / l; bdz = ez / l;
                bo = ((x - qx) * -bdz + (z - qz) * bdx);
            }
        }
        if (best < (b->hw + 0.6f) * (b->hw + 0.6f)) { *s_out = bs; *off = bo; *dx = bdx; *dz = bdz; return i; }
    }
    return -1;
}
float world_height(float x, float z) {
    int t = tile_world(x, z);
    if (t == T_BRIDGE || t == T_DEEP || t == T_SHALLOW || t == T_ROAD) {
        float s, o, dx, dz;
        int i = br_locate(x, z, &s, &o, &dx, &dz);
        if (i >= 0) return br_deck(&s_br[i], s);
    }
    return t == T_BRIDGE ? 0.8f : tile_h(t);
}
/* on a bridge: a point `ahead` metres along it in the right-hand lane for a car
 * heading `yaw` (traffic steers by this, not by tiles) */
int world_bridge_target(float x, float z, float yaw, float ahead, float *tx, float *tz) {
    float s, o, dx, dz;
    int i = br_locate(x, z, &s, &o, &dx, &dz);
    if (i < 0) return 0;
    Bridge *b = &s_br[i];
    float fx = sinf(yaw), fz = cosf(yaw);
    int dir = fx * dx + fz * dz >= 0 ? 1 : -1;
    float st = clampf(s + dir * ahead, 0, b->len);
    /* walk the centreline to st */
    int k = 0;
    while (k < b->n - 2 && b->s[k + 1] < st) k++;
    float seg = b->s[k + 1] - b->s[k], tt = seg > 1e-3f ? (st - b->s[k]) / seg : 0;
    float cx = b->px[k] + (b->px[k + 1] - b->px[k]) * tt, cz = b->pz[k] + (b->pz[k + 1] - b->pz[k]) * tt;
    float ex = (b->px[k + 1] - b->px[k]) / (seg > 1e-3f ? seg : 1), ez = (b->pz[k + 1] - b->pz[k]) / (seg > 1e-3f ? seg : 1);
    /* right of travel: travel dir (dir*e) rotated to the right = (dz, -dx) in this space */
    float lane = b->hw * 0.45f;
    *tx = cx + dir * ez * lane;
    *tz = cz - dir * ex * lane;
    return 1;
}


/* ------------------------------------------------------------------- ground */
static Vec3 s_light = { 0.45f, 0.75f, 0.5f };
void world_set_light(Vec3 l) { s_light = l; }
static float lit(Vec3 n) { float d = v3_dot(n, s_light); return (0.55f + 0.5f * (d > 0 ? d : 0)) * s_lk.ground_k; }

static uint16_t ground_col(int t) {
    switch (t) {
    case T_SHALLOW:  return MOTE_RGB565(84, 214, 208);
    case T_SAND:     return MOTE_RGB565(248, 220, 186);
    case T_GRASS:    return MOTE_RGB565(92, 168, 120);
    case T_ROAD:     return MOTE_RGB565(84, 78, 102);
    case T_WALK:     return MOTE_RGB565(218, 202, 212);
    case T_BRIDGE:   return MOTE_RGB565(112, 104, 128);
    case T_DOCK:     return MOTE_RGB565(176, 126, 96);
    case T_MANGROVE: return MOTE_RGB565(60, 124, 96);
    case T_PLAZA:    return MOTE_RGB565(236, 210, 200);
    case T_HOUSE: case T_SAFE: case T_MANSION: return MOTE_RGB565(104, 176, 124);
    case T_FOREST:   return MOTE_RGB565(54, 122, 84);
    case T_FIELD:    return MOTE_RGB565(196, 196, 110);
    case T_GROVE:    return MOTE_RGB565(126, 170, 92);
    case T_MARSH:    return MOTE_RGB565(112, 150, 120);
    case T_RUNWAY:   return MOTE_RGB565(76, 72, 90);
    case T_PARK:     return MOTE_RGB565(110, 190, 118);
    case T_GOLF:     return MOTE_RGB565(134, 206, 120);
    case T_LOT:      return MOTE_RGB565(150, 144, 156);
    case T_WAREHOUSE: return MOTE_RGB565(150, 144, 156);
    default:         return MOTE_RGB565(222, 206, 210);
    }
}
static int ground_class(int t) {
    if (t == T_HOUSE || t == T_SAFE || t == T_MANSION) return T_HOUSE;    /* a yard */
    if (t == T_WAREHOUSE || t == T_HANGAR || t == T_TERMINAL || t == T_CTOWER) return T_LOT;
    if (tile_is_plot(t)) return T_PLAZA;
    return t;
}
/* coarser classes further out: fewer, longer runs where detail can't be seen */
static int ground_class_lod(int t, int lod) {
    /* far away the fine classes merge (fields and parks into grass, swamp into
     * forest, squares and lots into pavement); roads, pavements, sand and the
     * shallows keep their own colour at every distance, so nothing pops as the
     * detail changes */
    int c = ground_class(t);
    if (lod == 0) return c;
    if (c == T_FOREST || c == T_MANGROVE || c == T_MARSH) return T_FOREST;
    if (c == T_FIELD || c == T_GROVE) return T_FIELD;
    if (c == T_PLAZA || c == T_LOT) return T_WALK;
    if (c == T_PARK || c == T_GOLF || c == T_HOUSE) return T_GRASS;
    if (c == T_RUNWAY) return T_ROAD;
    if (lod >= 2 && c != T_SHALLOW && c != T_SAND && c != T_FOREST && c != T_DEEP && c != T_BRIDGE) return T_GRASS;
    return c;
}

/* how far the ground and islands go: 230 m on the street, further the higher
 * the camera (flying), set each frame in world_draw */
static float s_view_r = 230.0f;
static float s_haze_k = 1.0f;       /* lighter haze from up high: the map below stays clear */
#define VIEW_R s_view_r
#define DETAIL_R 48.0f      /* slopes, kerbs, props */
static uint16_t haze(uint16_t c, float d) {
    float k = clampf((d - 50.0f) / (VIEW_R - 50.0f), 0, 1);
    k = k * (2 - k) * 0.8f * s_haze_k;
    return k > 0 ? rgb_mix(c, s_lk.haze, k) : c;
}
static void quad_flat(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint16_t col) {
    g_api->scene_add_tri(a, b, c, col, 0);
    g_api->scene_add_tri(a, c, d, col, 0);
}
/* a quad shaded by its own normal under the key light */
static void quad_lit(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint16_t col, float dist) {
    Vec3 n = v3_norm(v3_cross(v3_sub(b, a), v3_sub(d, a)));
    if (n.y < 0) n = v3_scale(n, -1);
    float k = lit(n);
    if (fabsf(n.y) < 0.2f) k = 0.55f + 0.5f * fabsf(v3_dot(n, s_light));   /* walls: either side reads lit */
    quad_flat(a, b, c, d, haze(rgb_shade(col, k), dist));
}

/* the step between a high tile and a low one, drawn in the low tile from the
 * shared edge: a beach shelving into the sea, a bank, or a kerb */
static void step_quad(Vec3 e0, Vec3 e1, Vec3 out, float hi, float lo, int t_hi, int t_lo, float dist) {
    float run; uint16_t col;
    if (t_lo == T_SHALLOW || t_lo == T_DEEP) { run = 2.6f; lo = -0.25f; col = MOTE_RGB565(214, 200, 150); }
    else if (hi - lo < 0.2f) { run = 0.04f; col = MOTE_RGB565(226, 222, 214); }             /* kerb */
    else { run = 1.6f; col = t_lo == T_SAND ? MOTE_RGB565(232, 216, 168) : ground_col(t_hi); }
    Vec3 a = v3(e0.x, hi, e0.z), b = v3(e1.x, hi, e1.z);
    Vec3 c = v3(e1.x + out.x * run, lo, e1.z + out.z * run), d = v3(e0.x + out.x * run, lo, e0.z + out.z * run);
    quad_lit(a, b, c, d, col, dist);
}

static Vec3 s_cam;
/* ground shadows: the engine pool is shared with the cars, which draw after the
 * world — the world takes at most this many, so a car's shadow never drops out */
#define WORLD_SHADOWS 26
static int s_nshad;
/* shadows are the game's own geometry, not the engine's shadow decals (those
 * flickered on the device): a dark octagon drawn half-transparent on the ground */
void world_shadow(Vec3 c, Vec3 ax, Vec3 az) {
    if (g_test == 1) return;
    float dx = c.x - s_cam.x, dz = c.z - s_cam.z;
    if (dx * dx + dz * dz > 40.0f * 40.0f) return;
    static const float CS[8][2] = { { 1, 0 }, { 0.71f, 0.71f }, { 0, 1 }, { -0.71f, 0.71f }, { -1, 0 }, { -0.71f, -0.71f }, { 0, -1 }, { 0.71f, -0.71f } };
    Vec3 p[8];
    for (int k = 0; k < 8; k++) p[k] = v3(c.x + ax.x * CS[k][0] + az.x * CS[k][1], c.y + 0.05f, c.z + ax.z * CS[k][0] + az.z * CS[k][1]);
    uint16_t col = rgb_mix(MOTE_RGB565(6, 4, 18), MOTE_RGB565(2, 2, 8), s_lk.night);
    uint32_t fl = MOTE_DRAW_BLEND(MOTE_BLEND_ALPHA) | MOTE_DRAW_NO_DEPTH_WRITE;
    for (int k = 1; k < 7; k++) g_api->scene_add_tri(p[0], p[k], p[k + 1], col, fl);
}
static void wshadow(Vec3 p, float r, float k) {
    (void)k;
    if (s_nshad >= WORLD_SHADOWS) return;
    world_shadow(p, v3(r * 0.8f, 0, 0), v3(0, 0, r * 0.8f));
    s_nshad++;
}
/* flat ground: each row is split into runs of one class; a run identical to one
 * in the row above (same ends, same class) extends it, so a block of rows becomes
 * one quad instead of one per row */
typedef struct { int16_t x0, x1, z0; uint8_t cls, live; } GRun;
#define GRUNS 160
static GRun s_gr[GRUNS];
static int s_ngr;
static void ground_emit(const GRun *r, int z1, Vec3 cam) {
    float x0 = r->x0 * TILE, x1 = r->x1 * TILE, z0 = r->z0 * TILE, zz1 = z1 * TILE;
    float nx = cam.x < x0 ? x0 : cam.x > x1 ? x1 : cam.x, nz = cam.z < z0 ? z0 : cam.z > zz1 ? zz1 : cam.z;
    float dmin = sqrtf((nx - cam.x) * (nx - cam.x) + (nz - cam.z) * (nz - cam.z));
    int cls = r->cls;
    uint16_t col = ground_col(cls);
    if (cls == T_GRASS || cls == T_SAND || cls == T_HOUSE) col = rgb_shade(col, 0.96f + 0.06f * ((hash2(r->x0, r->z0) & 7) / 7.0f));
    float y = tile_h(cls);
    quad_flat(v3(x0, y, z0), v3(x1, y, z0), v3(x1, y, zz1), v3(x0, y, zz1), haze(rgb_shade(col, lit(v3(0, 1, 0))), dmin));
}
/* the map from the air: one class per 4x4-tile block, 4 bits each. A block with
 * a fair bit of road in it is road, so the street grid still shows from a plane;
 * otherwise the commonest of water, sand, woods, green and town. */
#define CW (MAPW / 4)
#define CH (MAPH / 4)
static uint8_t s_coarse[(CW * CH + 1) / 2];
static const uint8_t COARSE_T[8] = { T_DEEP, T_SHALLOW, T_SAND, T_FOREST, T_GRASS, T_WALK, T_ROAD, T_FIELD };
static void coarse_build(void) {
    for (int bz = 0; bz < CH; bz++)
        for (int bx = 0; bx < CW; bx++) {
            int n[8] = { 0 };
            for (int z = 0; z < 4; z++)
                for (int x = 0; x < 4; x++) {
                    int c = ground_class(tile_at(bx * 4 + x, bz * 4 + z));
                    int k = c == T_DEEP ? 0 : c == T_SHALLOW ? 1 : c == T_SAND ? 2 :
                            (c == T_FOREST || c == T_MANGROVE || c == T_MARSH) ? 3 :
                            (c == T_ROAD || c == T_BRIDGE || c == T_RUNWAY) ? 6 :
                            (c == T_FIELD || c == T_GROVE) ? 7 :
                            (c == T_WALK || c == T_PLAZA || c == T_LOT || c == T_DOCK) ? 5 : 4;
                    n[k]++;
                }
            int best = 0;
            for (int k = 1; k < 8; k++) if (n[k] > n[best]) best = k;
            if (n[6] >= 5) best = 6;
            int i = bz * CW + bx;
            s_coarse[i >> 1] = (uint8_t)((i & 1) ? (s_coarse[i >> 1] & 0x0F) | (best << 4) : (s_coarse[i >> 1] & 0xF0) | best);
        }
}
static int coarse_at(int tx, int tz) {
    int bx = tx >> 2, bz = tz >> 2;
    if (bx < 0 || bz < 0 || bx >= CW || bz >= CH) return T_DEEP;
    int i = bz * CW + bx;
    return COARSE_T[(s_coarse[i >> 1] >> ((i & 1) ? 4 : 0)) & 7];
}
#define GCH 4                       /* ground chunks are 1 << GCH tiles square */
static void draw_ground(Vec3 cam, Vec3 fwd) {
    int r = (int)(VIEW_R / TILE);
    int ctx = (int)(cam.x / TILE), ctz = (int)(cam.z / TILE);
    /* flat tops: the map in fixed 16x16-tile chunks. Each chunk picks its detail and
     * is culled as a whole, so the rectangles inside it depend on the map alone and
     * never get re-cut as the camera moves (a re-cut rectangle jumps to a new haze
     * shade — patches flickering on the road and the sea) */
    for (int cz = (ctz - r) >> GCH; cz <= (ctz + r) >> GCH; cz++)
        for (int cx = (ctx - r) >> GCH; cx <= (ctx + r) >> GCH; cx++) {
            float bx0 = (cx << GCH) * TILE, bx1 = bx0 + (1 << GCH) * TILE, bz0 = (cz << GCH) * TILE, bz1 = bz0 + (1 << GCH) * TILE;
            float nx = clampf(cam.x, bx0, bx1) - cam.x, nz = clampf(cam.z, bz0, bz1) - cam.z;
            float cd = sqrtf(nx * nx + nz * nz);
            if (cd > VIEW_R) continue;
            int behind = 1;
            for (int k = 0; k < 4 && behind; k++) {
                float px = ((k & 1) ? bx1 : bx0) - cam.x, pz = ((k & 2) ? bz1 : bz0) - cam.z;
                if (px * fwd.x + pz * fwd.z >= -14) behind = 0;
            }
            if (behind) continue;
            float ccx = (bx0 + bx1) * 0.5f - cam.x, ccz = (bz0 + bz1) * 0.5f - cam.z;
            float hy = cam.y > 6 ? cam.y - 6 : 0;
            float cc = sqrtf(ccx * ccx + ccz * ccz + hy * hy);   /* detail by the chunk's centre */
            int lod = cc < 56 ? 0 : cc < 120 ? 1 : cc < 250 ? 2 : 3;
            if (cam.y > 40 && lod == 2) lod = 3;           /* high up: the map, in 4x4-tile blocks */
            s_ngr = 0;
            int z_lo = cz << GCH, z_hi = z_lo + (1 << GCH);
            for (int tz = z_lo; tz <= z_hi; tz++) {
                for (int i = 0; i < s_ngr; i++) s_gr[i].live = 0;
                int in_map = tz >= 0 && tz < MAPH && tz < z_hi;
                int tx = cx << GCH, x_end = tx + (1 << GCH);
                while (in_map && tx < x_end) {
                    int cls = lod == 3 ? coarse_at(tx, tz) : ground_class_lod(tile_at(tx, tz), lod);
                    int x0 = tx;
                    if (cls == T_BRIDGE) { tx++; continue; }
                    if (lod == 3) while (tx < x_end && coarse_at(tx, tz) == cls) tx++;
                    else while (tx < x_end && ground_class_lod(tile_at(tx, tz), lod) == cls) tx++;
                    if (cls == T_DEEP) continue;
                    int j;
                    for (j = 0; j < s_ngr; j++)
                        if (!s_gr[j].live && s_gr[j].x0 == x0 && s_gr[j].x1 == tx && s_gr[j].cls == cls) break;
                    if (j < s_ngr) { s_gr[j].live = 1; continue; }
                    if (s_ngr < GRUNS) s_gr[s_ngr++] = (GRun){ (int16_t)x0, (int16_t)tx, (int16_t)tz, (uint8_t)cls, 1 };
                    else { GRun one = { (int16_t)x0, (int16_t)tx, (int16_t)tz, (uint8_t)cls, 0 }; ground_emit(&one, tz + 1, cam); }
                }
                int k = 0;
                for (int i = 0; i < s_ngr; i++) {
                    if (s_gr[i].live) { s_gr[k++] = s_gr[i]; continue; }
                    ground_emit(&s_gr[i], tz, cam);
                }
                s_ngr = k;
            }
        }
    /* steps between heights: slopes and kerbs, near only */
    for (int tz = ctz - (int)(DETAIL_R / TILE); tz <= ctz + (int)(DETAIL_R / TILE); tz++) {
        if (tz < 0 || tz >= MAPH) continue;
        float zc = (tz + 0.5f) * TILE, dz = zc - cam.z;
        /* steps: along this row (x edges) and to the next row (z edges), near only */
        if (fabsf(dz) > DETAIL_R) continue;
        int dr = (int)(DETAIL_R / TILE);
        for (int x = ctx - dr; x <= ctx + dr; x++) {
            float px = (x + 0.5f) * TILE - cam.x;
            if (px * fwd.x + dz * fwd.z < -10) continue;
            float dist = sqrtf(px * px + dz * dz);
            if (dist > DETAIL_R) continue;
            int t = tile_at(x, tz), tr = tile_at(x + 1, tz), td = tile_at(x, tz + 1);
            if (t == T_BRIDGE || t == T_DEEP) {} else {
                float h = tile_h(t);
                if (tr != T_BRIDGE) {
                    float h2 = tile_h(tr);
                    Vec3 e0 = v3((x + 1) * TILE, 0, tz * TILE), e1 = v3((x + 1) * TILE, 0, (tz + 1) * TILE);
                    if (h > h2 + 0.05f) step_quad(e0, e1, v3(1, 0, 0), h, h2, t, tr, dist);
                    else if (h2 > h + 0.05f) step_quad(e1, e0, v3(-1, 0, 0), h2, h, tr, t, dist);
                }
                if (td != T_BRIDGE) {
                    float h2 = tile_h(td);
                    Vec3 e0 = v3(x * TILE, 0, (tz + 1) * TILE), e1 = v3((x + 1) * TILE, 0, (tz + 1) * TILE);
                    if (h > h2 + 0.05f) step_quad(e1, e0, v3(0, 0, 1), h, h2, t, td, dist);
                    else if (h2 > h + 0.05f) step_quad(e0, e1, v3(0, 0, -1), h2, h, td, t, dist);
                }
            } (void)0;
        }
    }
}

/* road paint, after GrandThumbAuto's road_markings(): every road tile works out
 * which corridor it belongs to (an east-west or north-south road, how many
 * tiles wide, which row of it) and paints its slice of the markings —
 *   2-wide streets: a dashed centre line
 *   3-wide roads:   a double solid median
 *   4-wide and up:  a double solid median and dashed lane lines
 * zebra crossings with a stop bar on the inbound half at every junction face,
 * a yellow box round the big arterial crossings, and a dark gutter line along
 * the kerbs. Painted as flat quads just above the road, near the camera only. */
#define ROADW 5
static int s_paint_n;
static float s_paint_y;
static int roadlike(int x, int z) { return tile_at(x, z) == T_ROAD; }
static void corridor(int x, int z, int *o, int *p, int *span) {
    int eN = 0, eS = 0, eE = 0, eW = 0, cap = ROADW + 3;
    while (eN < cap && roadlike(x, z - 1 - eN)) eN++;
    while (eS < cap && roadlike(x, z + 1 + eS)) eS++;
    while (eW < cap && roadlike(x - 1 - eW, z)) eW++;
    while (eE < cap && roadlike(x + 1 + eE, z)) eE++;
    int vext = eN + eS + 1, hext = eW + eE + 1;
    if (vext <= ROADW && hext > ROADW) { *o = 1; *p = eN; *span = vext; }
    else if (hext <= ROADW && vext > ROADW) { *o = 2; *p = eW; *span = hext; }
    else { *o = 3; *p = 0; *span = 0; }
}
static int is_junction(int x, int z) {
    if (!roadlike(x, z)) return 0;
    int o, p, sp; corridor(x, z, &o, &p, &sp);
    return o == 3;
}
static void paint(float x0, float z0, float x1, float z1, uint16_t col) {
    if (s_paint_n >= 700) return;
    float y = s_paint_y;
    Vec3 a = v3(x0, y, z0), b = v3(x1, y, z0), c = v3(x1, y, z1), d = v3(x0, y, z1);
    g_api->scene_add_tri(a, b, c, col, 0);
    g_api->scene_add_tri(a, c, d, col, 0);
    s_paint_n += 2;
}
/* a line along x from xa to xb at z, solid or dashed (dashes phased to the world) */
static void line_x(float xa, float xb, float zc, float w, uint16_t col, int solid) {
    if (solid) { paint(xa, zc - w, xb, zc + w, col); return; }
    for (float x = floorf(xa / 4.0f) * 4.0f + 0.8f; x < xb; x += 4.0f) {
        float a0 = x < xa ? xa : x, b0 = x + 2.0f < xb ? x + 2.0f : xb;
        if (b0 > a0) paint(a0, zc - w, b0, zc + w, col);
    }
}
static void line_z(float za, float zb, float xc, float w, uint16_t col, int solid) {
    if (solid) { paint(xc - w, za, xc + w, zb, col); return; }
    for (float z = floorf(za / 4.0f) * 4.0f + 0.8f; z < zb; z += 4.0f) {
        float a0 = z < za ? za : z, b0 = z + 2.0f < zb ? z + 2.0f : zb;
        if (b0 > a0) paint(xc - w, a0, xc + w, b0, col);
    }
}
/* the lane lines of a corridor `span` tiles wide whose near edge is at e (metres),
 * painted where they fall inside [t0, t0 + TILE) across the road */
static void lane_lines(int span, float e, float t0, float a0, float a1, int along_x, uint16_t white) {
    float W = span * TILE, c = e + W * 0.5f;
    float pos[5]; int solid[5], n = 0;
    if (span == 2) { pos[n] = c; solid[n++] = 0; }
    else if (span >= 3) {
        pos[n] = c - 0.2f; solid[n++] = 1; pos[n] = c + 0.2f; solid[n++] = 1;
        if (span >= 4) { pos[n] = e + W * 0.25f; solid[n++] = 0; pos[n] = e + W * 0.75f; solid[n++] = 0; }
    }
    for (int i = 0; i < n; i++) {
        if (pos[i] < t0 - 0.2f || pos[i] >= t0 + TILE + 0.2f) continue;
        if (pos[i] >= t0 + TILE - 0.001f && pos[i] - t0 > TILE) continue;
        if (along_x) line_x(a0, a1, pos[i], 0.11f, white, solid[i]);
        else line_z(a0, a1, pos[i], 0.11f, white, solid[i]);
    }
}
static void draw_road_paint(Vec3 cam, Vec3 fwd) {
    if (g_test == 2) return;
    int r = 13;
    int ctx = (int)(cam.x / TILE), ctz = (int)(cam.z / TILE);
    s_paint_n = 0;
    s_paint_y = H_LAND + 0.08f;
    float k = lit(v3(0, 1, 0));
    uint16_t white = rgb_shade(MOTE_RGB565(226, 226, 232), k), zeb = rgb_shade(MOTE_RGB565(232, 232, 238), k);
    uint16_t ybox = rgb_shade(MOTE_RGB565(236, 196, 70), k), gutter = rgb_shade(MOTE_RGB565(44, 42, 52), k);
    for (int iz = 0; iz <= 2 * r; iz++)
        for (int ix = 0; ix <= 2 * r; ix++) {
            int tz = ctz + ((iz & 1) ? -(iz + 1) / 2 : iz / 2);
            int tx = ctx + ((ix & 1) ? -(ix + 1) / 2 : ix / 2);
            if (!roadlike(tx, tz)) continue;
            float x0 = tx * TILE, z0 = tz * TILE;
            float dx = x0 + 2 - cam.x, dz = z0 + 2 - cam.z;
            if (dx * fwd.x + dz * fwd.z < -6) continue;
            float d2 = dx * dx + dz * dz;
            if (d2 > 52.0f * 52.0f) continue;
            /* gutters along the kerbs */
            if (d2 < 34.0f * 34.0f) {
                if (tile_at(tx, tz - 1) == T_WALK) paint(x0, z0, x0 + TILE, z0 + 0.3f, gutter);
                if (tile_at(tx, tz + 1) == T_WALK) paint(x0, z0 + TILE - 0.3f, x0 + TILE, z0 + TILE, gutter);
                if (tile_at(tx - 1, tz) == T_WALK) paint(x0, z0, x0 + 0.3f, z0 + TILE, gutter);
                if (tile_at(tx + 1, tz) == T_WALK) paint(x0 + TILE - 0.3f, z0, x0 + TILE, z0 + TILE, gutter);
            }
            int o, p, span; corridor(tx, tz, &o, &p, &span);
            if (o == 1) {                                /* east-west road */
                int jw = is_junction(tx - 1, tz), je = is_junction(tx + 1, tz);
                float e = (tz - p) * TILE, c = e + span * TILE * 0.5f, half = span * TILE * 0.5f;
                if (!jw && !je) lane_lines(span, e, z0, x0, x0 + TILE, 1, white);
                else {
                    /* zebra across the junction face, stop bar behind it on the inbound half
                     * (traffic keeps right: eastbound in the -z half) */
                    float xa = je ? x0 + TILE - 2.1f : x0 + 0.3f;
                    for (float zz = z0 + 0.25f; zz < z0 + TILE - 0.3f; zz += 1.0f) paint(xa, zz, xa + 1.8f, zz + 0.55f, zeb);
                    float sa = je ? e : c, sb = je ? c : e + span * TILE;
                    if (sa < z0) sa = z0; if (sb > z0 + TILE) sb = z0 + TILE;
                    float bx = je ? x0 + TILE - 2.9f : x0 + 2.4f;
                    if (sb > sa + 0.05f) paint(bx, sa + 0.1f, bx + 0.5f, sb - 0.1f, white);
                    (void)half;
                }
            } else if (o == 2) {                         /* north-south road */
                int jn = is_junction(tx, tz - 1), js = is_junction(tx, tz + 1);
                float e = (tx - p) * TILE, c = e + span * TILE * 0.5f;
                if (!jn && !js) lane_lines(span, e, x0, z0, z0 + TILE, 0, white);
                else {
                    float za = js ? z0 + TILE - 2.1f : z0 + 0.3f;
                    for (float xx = x0 + 0.25f; xx < x0 + TILE - 0.3f; xx += 1.0f) paint(xx, za, xx + 0.55f, za + 1.8f, zeb);
                    /* southbound (+z) keeps the +x half */
                    float sa = js ? c : e, sb = js ? e + span * TILE : c;
                    if (sa < x0) sa = x0; if (sb > x0 + TILE) sb = x0 + TILE;
                    float bz = js ? z0 + TILE - 2.9f : z0 + 2.4f;
                    if (sb > sa + 0.05f) paint(sa + 0.1f, bz, sb - 0.1f, bz + 0.5f, white);
                }
            } else {
                /* a junction cell: big arterial crossings get a yellow box round them */
                int exL = 0, exR = 0, exU = 0, exD = 0;
                while (exL < 6 && is_junction(tx - 1 - exL, tz)) exL++;
                while (exR < 6 && is_junction(tx + 1 + exR, tz)) exR++;
                while (exU < 6 && is_junction(tx, tz - 1 - exU)) exU++;
                while (exD < 6 && is_junction(tx, tz + 1 + exD)) exD++;
                if (exL + exR + 1 >= 3 && exU + exD + 1 >= 3) {
                    if (!is_junction(tx - 1, tz)) paint(x0 + 0.3f, z0, x0 + 0.5f, z0 + TILE, ybox);
                    if (!is_junction(tx + 1, tz)) paint(x0 + TILE - 0.5f, z0, x0 + TILE - 0.3f, z0 + TILE, ybox);
                    if (!is_junction(tx, tz - 1)) paint(x0, z0 + 0.3f, x0 + TILE, z0 + 0.5f, ybox);
                    if (!is_junction(tx, tz + 1)) paint(x0, z0 + TILE - 0.5f, x0 + TILE, z0 + TILE - 0.3f, ybox);
                }
            }
        }
}

/* bridges: deck, edge beams, barriers, piers and a centre line along each
 * bridge's smooth centreline */
static void draw_bridges(Vec3 cam, Vec3 fwd) {
    uint16_t conc = MOTE_RGB565(200, 198, 192), deck = ground_col(T_BRIDGE);
    for (int i = 0; i < s_nbr; i++) {
        Bridge *b = &s_br[i];
        if (cam.x < b->x0 - 180 || cam.x > b->x1 + 180 || cam.z < b->z0 - 180 || cam.z > b->z1 + 180) continue;
        for (int k = 0; k < b->n - 1; k++) {
            float x0 = b->px[k], z0 = b->pz[k], x1 = b->px[k + 1], z1 = b->pz[k + 1];
            float dx = (x0 + x1) * 0.5f - cam.x, dz = (z0 + z1) * 0.5f - cam.z;
            if (dx * fwd.x + dz * fwd.z < -12) continue;
            float dist = sqrtf(dx * dx + dz * dz);
            if (dist > 180) continue;
            float ex = x1 - x0, ez = z1 - z0, l = sqrtf(ex * ex + ez * ez);
            if (l < 1e-3f) continue;
            float nx = -ez / l * b->hw, nz = ex / l * b->hw;
            float h0 = br_deck(b, b->s[k]), h1 = br_deck(b, b->s[k + 1]);
            quad_flat(v3(x0 - nx, h0, z0 - nz), v3(x1 - nx, h1, z1 - nz), v3(x1 + nx, h1, z1 + nz), v3(x0 + nx, h0, z0 + nz),
                      haze(rgb_shade(deck, lit(v3(0, 1, 0))), dist));
            for (int sd = -1; sd <= 1; sd += 2) {
                Vec3 e0 = v3(x0 + sd * nx, h0, z0 + sd * nz), e1 = v3(x1 + sd * nx, h1, z1 + sd * nz);
                if (h0 > 1.0f || h1 > 1.0f)
                    quad_lit(e0, e1, v3(e1.x, h1 - 1.2f, e1.z), v3(e0.x, h0 - 1.2f, e0.z), rgb_shade(conc, 0.85f), dist);
                if (dist < 110) {
                    float ix = -sd * nx / b->hw * 0.3f, iz = -sd * nz / b->hw * 0.3f;
                    Vec3 i0 = v3(e0.x + ix, h0, e0.z + iz), i1 = v3(e1.x + ix, h1, e1.z + iz);
                    quad_lit(v3(i0.x, h0 + 0.85f, i0.z), v3(i1.x, h1 + 0.85f, i1.z), i1, i0, conc, dist);
                    quad_flat(v3(i0.x, h0 + 0.85f, i0.z), v3(i1.x, h1 + 0.85f, i1.z), v3(e1.x, h1 + 0.85f, e1.z), v3(e0.x, h0 + 0.85f, e0.z),
                              haze(rgb_shade(conc, 1.05f), dist));
                }
            }
            if ((k % 4) == 0 && h0 > 2.0f) {
                float pc = x0, pz = z0, pw = 0.7f;
                float ux = ex / l * pw, uz = ez / l * pw, wx = nx * 0.7f, wz = nz * 0.7f;
                quad_lit(v3(pc - ux - wx, h0 - 1.2f, pz - uz - wz), v3(pc - ux + wx, h0 - 1.2f, pz - uz + wz), v3(pc - ux + wx, -2, pz - uz + wz), v3(pc - ux - wx, -2, pz - uz - wz), rgb_shade(conc, 0.75f), dist);
                quad_lit(v3(pc + ux - wx, h0 - 1.2f, pz + uz - wz), v3(pc + ux + wx, h0 - 1.2f, pz + uz + wz), v3(pc + ux + wx, -2, pz + uz + wz), v3(pc + ux - wx, -2, pz + uz - wz), rgb_shade(conc, 0.75f), dist);
            }
            if ((k & 1) == 0 && dist < 90)
                g_api->scene_add_line(v3(x0, h0 + 0.03f, z0), v3(x0 + ex * 0.6f, h0 + (h1 - h0) * 0.6f + 0.03f, z0 + ez * 0.6f), MOTE_RGB565(250, 210, 70));
        }
    }
}

/* ---------------------------------------------------------------- night FX */
enum { GL_WARM, GL_PINK, GL_CYAN, GL_VIOLET, GL_RED, GL_AMBER, GL_WHITE, GL_GREEN };
static const uint16_t NEON[] = { MOTE_RGB565(255, 70, 190), MOTE_RGB565(60, 230, 255), MOTE_RGB565(170, 90, 255), MOTE_RGB565(80, 255, 130) };
static const int NEON_GLOW[] = { GL_PINK, GL_CYAN, GL_VIOLET, GL_GREEN };
void world_glow(Vec3 p, int cell, float size) {
    g_api->scene_add_billboard(p, &glows_img, cell * 16, 0, 16, 16, size, MOTE_BLEND_ADD);
}
/* light spilled on the ground: an additive patch, so pavements and wet roads pick
 * up the colour of whatever is lit above them */
/* a soft round patch of coloured light lying on the ground: one textured quad per
 * glow colour (the dim row of glows.png), stretched by the draw basis */
static MeshVert s_pool_v[4] = { { -127, 0, -127 }, { 127, 0, -127 }, { 127, 0, 127 }, { -127, 0, 127 } };
static MeshFace s_pool_f[2] = { { 0, 2, 1, 0, 127, 0 }, { 0, 3, 2, 0, 127, 0 } };
static uint8_t  s_pool_uv[8][12];
static Mesh     s_pool_m[8];
static void pools_init(void) {
    for (int k = 0; k < 8; k++) {
        uint8_t u0 = (uint8_t)(k * 32 + 1), u1 = (uint8_t)(k * 32 + 30), v0 = 129, v1 = 254;
        uint8_t uv[12] = { u0, v0, u1, v1, u1, v0,   u0, v0, u0, v1, u1, v1 };
        memcpy(s_pool_uv[k], uv, 12);
        s_pool_m[k] = (Mesh){ .verts = s_pool_v, .faces = s_pool_f, .nverts = 4, .nfaces = 2, .color = 0xFFFF,
                              .scale = 1.0f, .bound_r = 12.0f, .texture = &glows_img, .face_uvs = s_pool_uv[k] };
    }
}
void world_light_pool(Vec3 c, Vec3 along, float len, float wid, int cell) {
#ifdef MOTE_HOST
    { static int np = -1; if (np < 0) np = getenv("GT6_NOPOOL") != 0; if (np) return; }
#endif
    Vec3 a = v3_norm(v3(along.x, 0, along.z)), s = v3(a.z, 0, -a.x);
    MoteObject o;
    o.pos = v3_add(c, v3_scale(a, len * 0.5f));
    o.basis.r[0] = v3_scale(s, wid);
    o.basis.r[1] = v3(0, 1, 0);
    o.basis.r[2] = v3_scale(a, len * 0.5f);
    o.mesh = &s_pool_m[cell & 7];
    o.color = 0;
    g_api->scene_add_object_ex(&o, MOTE_DRAW_BLEND(MOTE_BLEND_ADD) | MOTE_DRAW_NO_DEPTH_WRITE);
}
static Vec3 local_pt(Vec3 c, const Mat3 *m, float x, float y, float z) {
    return v3_add(c, v3_add(v3_add(v3_scale(m->r[0], x), v3_scale(m->r[1], y)), v3_scale(m->r[2], z)));
}

static void building_neon(const Building *b, Vec3 c, const Mat3 *m, float d, Vec3 cam) {
    uint32_t h = hash2(b->tx, b->tz);
    int nk = (int)(h % 4);
    uint16_t neon = NEON[nk];
    int glow = NEON_GLOW[nk];
    Vec3 front = m->r[2];
    switch (b->type) {
    case T_SHOP: {
        Vec3 a = local_pt(c, m, -5, 2.95f, 6.0f), e = local_pt(c, m, 5, 2.95f, 6.0f);
        g_api->scene_add_line(a, e, neon);
        g_api->scene_add_line(local_pt(c, m, -3.5f, 7.9f, 4.65f), local_pt(c, m, 3.5f, 7.9f, 4.65f), neon);
        world_glow(local_pt(c, m, 0, 7.6f, 4.9f), glow, 3.2f);
        if (d < 60) world_light_pool(local_pt(c, m, 0, 0.17f, 4.6f), front, 9.0f, 6.0f, glow);
        break; }
    case T_HOTEL:
        g_api->scene_add_line(local_pt(c, m, -7, 15.1f, 6.05f), local_pt(c, m, 7, 15.1f, 6.05f), neon);
        g_api->scene_add_line(local_pt(c, m, -7, 15.1f, 6.05f), local_pt(c, m, -7, 15.1f, -6.05f), neon);
        g_api->scene_add_line(local_pt(c, m, 7, 15.1f, 6.05f), local_pt(c, m, 7, 15.1f, -6.05f), neon);
        g_api->scene_add_line(local_pt(c, m, -7, 0.2f, 6.1f), local_pt(c, m, 7, 0.2f, 6.1f), neon);
        world_glow(local_pt(c, m, 6.7f, 8.2f, 6.6f), GL_PINK, 6.0f);
        world_glow(local_pt(c, m, 0, 18.0f, 0), glow, 5.0f);
        if (d < 70) world_light_pool(local_pt(c, m, 0, 0.17f, 6.0f), front, 10.0f, 8.0f, glow);
        break;
    case T_MOTEL:
        world_glow(local_pt(c, m, 12.5f, 7.4f, 4.4f), GL_PINK, 5.0f);
        g_api->scene_add_line(local_pt(c, m, -11, 3.05f, 3.95f), local_pt(c, m, 11, 3.05f, 3.95f), MOTE_RGB565(60, 230, 255));
        break;
    case T_GAS:
        g_api->scene_add_line(local_pt(c, m, -5.5f, 4.45f, 4.65f), local_pt(c, m, 5.5f, 4.45f, 4.65f), MOTE_RGB565(255, 60, 60));
        world_glow(local_pt(c, m, 4.8f, 5.8f, 4.5f), GL_AMBER, 3.0f);
        if (d < 60) world_light_pool(local_pt(c, m, 0, 0.17f, -3.0f), front, 10.0f, 6.0f, GL_WARM);
        break;
    case T_POLICE:
        world_glow(local_pt(c, m, -6, 8.2f, 7.5f), ((int)(g_api->micros() / 400000) & 1) ? GL_RED : GL_CYAN, 2.5f);
        break;
    case T_SHACK:
        for (int k = 0; k < 5; k++) world_glow(local_pt(c, m, -2.4f + k * 1.2f, 3.3f, 3.0f), k & 1 ? GL_AMBER : GL_WARM, 0.7f);
        break;
    default:   /* cottages: a porch light */
        world_glow(local_pt(c, m, 0, 3.2f, 3.4f), GL_WARM, 1.4f);
        if (d < 40) world_light_pool(local_pt(c, m, 0, 0.82f, 2.0f), front, 5.0f, 3.0f, GL_AMBER);
        break;
    }
    (void)cam;
}

static void far_block(Vec3 c, Mat3 m, float hx, float hz, float h, uint16_t col, float d, int lit_windows);
void world_block(Vec3 c, Mat3 m, float hx, float hz, float h, uint16_t col) {
    float dx = c.x - s_cam.x, dz = c.z - s_cam.z;
    float d = sqrtf(dx * dx + dz * dz);
    far_block(c, m, hx, hz, h, haze(col, d), d, 0);
}
void world_splash(Vec3 p, float t) {
    /* white water thrown up and falling back */
    for (int k = 0; k < 6; k++) {
        float a = k * 1.047f + t * 2.0f, r = 1.0f + t * 2.5f;
        float y = p.y + (3.0f - 4.0f * t) * t * 2.0f;
        if (y < p.y) y = p.y;
        world_glow(v3(p.x + cosf(a) * r, y, p.z + sinf(a) * r), 6, 1.6f - t);
    }
}
/* a distant building: five lit faces, flat colour (windows as lit dashes at night) */
static void far_block(Vec3 c, Mat3 m, float hx, float hz, float h, uint16_t col, float d, int lit_windows) {
    Vec3 X = v3_scale(m.r[0], hx), Z = v3_scale(m.r[2], hz), Y = v3(0, h, 0);
    Vec3 p[8];
    for (int i = 0; i < 8; i++)
        p[i] = v3_add(c, v3_add(v3_add(v3_scale(X, (i & 1) ? 1 : -1), v3_scale(Z, (i & 2) ? 1 : -1)), (i & 4) ? Y : v3(0, 0, 0)));
    static const uint8_t F[5][4] = { { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 4, 5, 7, 6 } };
    for (int f = 0; f < 5; f++) quad_lit(p[F[f][0]], p[F[f][1]], p[F[f][2]], p[F[f][3]], col, d);
    if (lit_windows)
        for (int k = 1; k < (int)(h / 3.2f); k += 2)
            g_api->scene_add_line(v3_add(p[2], v3(0, k * 3.2f, 0)), v3_add(p[3], v3(0, k * 3.2f, 0)), MOTE_RGB565(255, 200, 120));
}

static int s_dbg_full, s_dbg_mid;
/* the light for one building: the engine's ambient is a fixed quarter, so a
 * facade turned away from a single sun goes slate. Shading is worked out as each
 * object is submitted, so every building gets its own key light, coming from
 * the camera's side of it (raised, and swung a little to the right) — whatever
 * faces you can see are lit, and front and side still shade differently. */
static Vec3 bld_light(Vec3 cam, float cx, float cz) {
    float dx = cam.x - cx, dz = cam.z - cz, l = sqrtf(dx * dx + dz * dz);
    if (l < 1e-3f) { dx = 0; dz = 1; l = 1; }
    dx /= l; dz /= l;
    float rx = dz, rz = -dx;                       /* to the right, seen from the camera */
    return v3_norm(v3(dx * 0.72f + rx * 0.42f, 0.55f, dz * 0.72f + rz * 0.42f));
}
static float s_bld_r = 170.0f;
static void draw_buildings(Vec3 cam, Vec3 fwd) {
    float night = s_lk.night;
    int full = 0, mids = 0;
    /* visible buildings, nearest first, so the detail goes where you look */
    static uint16_t vis[MAXBLD], visd[MAXBLD];       /* distances in decimetres */
    int nv = 0;
    for (int i = 0; i < g_nbld; i++) {
        float cx, cz; bld_centre(&g_bld[i], &cx, &cz);
        float dx = cx - cam.x, dz = cz - cam.z;
        float d2 = dx * dx + dz * dz;
        if (d2 > s_bld_r * s_bld_r) continue;
        if (dx * fwd.x + dz * fwd.z < -18) continue;
        /* beyond the street view (from a plane) only the taller ones stand out */
        if (d2 > 170.0f * 170.0f && bld_height(g_bld[i].type) < 8.0f) continue;
        float d = sqrtf(d2);
        uint16_t dq = (uint16_t)(d * 10.0f);
        int j = nv++;
        while (j > 0 && visd[j - 1] > dq) { vis[j] = vis[j - 1]; visd[j] = visd[j - 1]; j--; }
        vis[j] = (uint16_t)i; visd[j] = dq;
    }
    if (nv > 420) nv = 420;                          /* nearest first: the far ones go */
    for (int k = 0; k < nv; k++) {
        const Building *b = &g_bld[vis[k]];
#ifdef MOTE_HOST
        { static int sk = -2; if (sk == -2) { const char *e = getenv("GT6_SKIPTYPE"); sk = e ? atoi(e) : -1; } if (b->type == sk) continue; }
#endif
        float cx, cz; bld_centre(b, &cx, &cz);
        float d = visd[k] * 0.1f;
        float hh = bld_height(b->type);
        const MoteRig *deco = bld_rig_lod(b, 0, &hh);
        const MoteRig *rig = deco ? deco : bld_rig(b->type);
        int far = d > 96.0f || (!deco && (d > 58.0f || full >= 16)) || (deco && mids >= 40);
        if (!far && deco && (d > 40.0f || full >= 10)) { rig = bld_rig_lod(b, 1, &hh); mids++; }
        if (far) {
            /* far: a painted block of the right footprint and height */
            float hx, hz, oz; bld_box(b->type, &hx, &hz, &oz);
            float yaw = rot_yaw(b->rot);
            Mat3 m = basis_yaw(yaw);
            Vec3 c0 = v3(cx + m.r[2].x * oz, tile_h(b->type), cz + m.r[2].z * oz);
            uint16_t wc, wr_, wa_; bld_colors(b, &wc, &wr_, &wa_);
            if (night > 0.01f) wc = rgb_mix(wc, MOTE_RGB565(46, 34, 84), 0.62f * night);
            Vec3 keep = s_light; s_light = bld_light(cam, cx, cz);
            far_block(c0, m, hx, hz, hh, haze(wc, d), d, night > 0.5f && b->type == T_TOWER);
            s_light = keep;
            continue;
        }
        if (!(deco && rig != deco)) full++;
        MoteRigLocal loc[5];
        mote_rig_eval(rig, 0, loc);
        uint16_t walls, roof, acc, glass = 0; bld_colors(b, &walls, &roof, &acc);
        if (night > 0.01f) {
            uint16_t dusk = MOTE_RGB565(46, 34, 84);
            walls = rgb_mix(walls, dusk, 0.62f * night);
            roof = rgb_mix(roof, dusk, 0.7f * night);
            acc = rgb_mix(acc, NEON[hash2(b->tx, b->tz) % 4], night);
            if (night > 0.5f) glass = MOTE_RGB565(255, 206, 130);                 /* the lights are on */
        }
        uint16_t pal[5] = { haze(walls, d), haze(roof, d), haze(acc, d), 0, glass };
        Mat3 m = basis_yaw(rot_yaw(b->rot));
        Vec3 c = v3(cx, tile_h(b->type), cz);
        if (g_test != 4) g_api->scene_set_sun(bld_light(cam, cx, cz));
        mote_rig_draw_locals_palette(g_api, rig, loc, c, m, 1.0f, pal);
        if (night > 0.5f && d < 110) building_neon(b, c, &m, d, cam);
    }
    s_dbg_full = full; s_dbg_mid = mids;
    g_api->scene_set_sun(s_light);                 /* back to the scene's light */
}

static void draw_palms(Vec3 cam, Vec3 fwd) {
    int r = 24;
    int ctx = (int)(cam.x / TILE), ctz = (int)(cam.z / TILE);
    int n_bb = 0;
    float night = s_lk.night;
    int row = plant_row();
    for (int iz = 0; iz <= 2 * r; iz++)
        for (int ix = 0; ix <= 2 * r; ix++) {
            int tz = ctz + ((iz & 1) ? -(iz + 1) / 2 : iz / 2);
            int tx = ctx + ((ix & 1) ? -(ix + 1) / 2 : ix / 2);
            float px, pz, yaw;
            if (!palm_at(tx, tz, &px, &pz, &yaw)) continue;
            float dx = px - cam.x, dz = pz - cam.z;
            if (dx * fwd.x + dz * fwd.z < -4) continue;
            float d2 = dx * dx + dz * dz;
            if (d2 > 95.0f * 95.0f) continue;
            float py = world_height(px, pz);
            uint32_t h = hash2(tx, tz);
            /* every palm is a painted sprite: no triangles */
            if (n_bb >= 70 || d2 < 7.0f * 7.0f || g_test == 3) continue;
            float ph = 9.5f + ((h >> 4) & 7) * 0.4f;
            g_api->scene_add_billboard(v3(px, py + ph * 0.5f, pz), &palms_img, (int)(h & 3) * 64, row * 96, 64, 96, ph, MOTE_BLEND_NONE);
            n_bb++;
            if (d2 < 34.0f * 34.0f) {
                /* on its own tile and no bigger than it: a shadow at pavement height that
                 * spilled over the road would float above it and slide as you drive */
                float sx = (tx + 0.5f) * TILE, sz = (tz + 0.5f) * TILE;
                wshadow(v3(sx, world_height(sx, sz) + 0.02f, sz), 1.5f, 0.35f);
            }
            if (night > 0.5f && d2 < 40.0f * 40.0f) {
                /* fairy lights wound up the trunk, like the strip at night */
                Mat3 m = basis_yaw(yaw);
                uint16_t lc = ((tx + tz) & 1) ? MOTE_RGB565(80, 255, 150) : MOTE_RGB565(80, 220, 255);
                for (int k = 0; k < 7; k++) {
                    float t = k / 7.0f, a = k * 1.9f;
                    Vec3 lp = local_pt(v3(px, py, pz), &m, 1.4f * t * t + cosf(a) * 0.32f, 7.0f * t, sinf(a) * 0.32f);
                    g_api->scene_add_point(lp, lc, 2);
                }
            }
        }
}

/* ------------------------------------------------------------------- props */
static const uint16_t CANOPY[][2] = {
    { MOTE_RGB565(240, 60, 60), MOTE_RGB565(250, 250, 250) }, { MOTE_RGB565(40, 120, 220), MOTE_RGB565(250, 250, 250) },
    { MOTE_RGB565(250, 210, 40), MOTE_RGB565(40, 170, 170) }, { MOTE_RGB565(250, 120, 170), MOTE_RGB565(250, 240, 200) } };
/* a painted plant sprite from trees.png (columns: oak, oak2, citrus, bush,
 * mangrove, hibiscus), standing on the ground at (x, y, z), `h` metres tall */
static int s_ntree_bb;
static void plant(int kind, float x, float y, float z, float h) {
    if (s_ntree_bb >= 60 || g_test == 3) return;
    float cdx = x - s_cam.x, cdz = z - s_cam.z;
    if (cdx * cdx + cdz * cdz < 7.0f * 7.0f) return;     /* a sprite in your face hides the road */
    float night = s_lk.night;
    int row = plant_row();
    if (g_api->scene_add_billboard(v3(x, y + h * 0.5f, z), &trees_img, kind * 64, row * 64, 64, 64, h, MOTE_BLEND_NONE)) s_ntree_bb++;
}

static int road_dir(int tx, int tz) {                 /* which neighbour is road: 0 +z, 1 +x, 2 -z, 3 -x, -1 none */
    if (tile_at(tx, tz + 1) == T_ROAD) return 0;
    if (tile_at(tx + 1, tz) == T_ROAD) return 1;
    if (tile_at(tx, tz - 1) == T_ROAD) return 2;
    if (tile_at(tx - 1, tz) == T_ROAD) return 3;
    return -1;
}

static void draw_props(Vec3 cam, Vec3 fwd) {
    float tsec = (float)(g_api->micros() % 100000000ull) * 1e-6f;
    int n_tree = 0, n_line = 0;
    s_ntree_bb = 0;
    int r = 16;
    int ctx = (int)(cam.x / TILE), ctz = (int)(cam.z / TILE);
    /* nearest rows and columns first, so the caps cut the far plants, not the near ones */
    for (int iz = 0; iz <= 2 * r; iz++)
        for (int ix = 0; ix <= 2 * r; ix++) {
            int tz = ctz + ((iz & 1) ? -(iz + 1) / 2 : iz / 2);
            int tx = ctx + ((ix & 1) ? -(ix + 1) / 2 : ix / 2);
            float x = (tx + 0.5f) * TILE, z = (tz + 0.5f) * TILE;
            float dx = x - cam.x, dz = z - cam.z;
            if (dx * fwd.x + dz * fwd.z < -6) continue;
            float d2 = dx * dx + dz * dz;
            if (d2 > 64.0f * 64.0f) continue;
            int t = tile_at(tx, tz);
            uint32_t h = hash2(tx * 5 + 1, tz * 11 + 7);
            if (t == T_WALK) {
                int rd = road_dir(tx, tz);
                if (rd >= 0 && ((tx * 7 + tz * 13) % 5) == 0) {
                    float yaw = rd * 1.5707963f;
                    Vec3 f = v3(sinf(yaw), 0, cosf(yaw));
                    Vec3 lp = v3(x + f.x * 1.2f, H_WALK, z + f.z * 1.2f);
                    mote_model_draw_ex(g_api, &lamp, lp, basis_yaw(yaw), 1.0f);
                    if (s_lk.night > 0.5f) {
                        Vec3 head = v3(lp.x + f.x * 1.2f, H_WALK + 5.0f, lp.z + f.z * 1.2f);
                        world_glow(head, GL_WARM, 2.2f);
                        world_light_pool(v3(head.x - f.x * 2.5f, H_LAND + 0.03f, head.z - f.z * 2.5f), f, 5.0f, 3.0f, GL_WARM);
                        /* the wet road: a long reflection streak running toward the camera */
                        Vec3 tc = v3_sub(cam, head);
                        world_light_pool(v3(head.x, H_LAND + 0.04f, head.z), tc, 9.0f, 0.7f, GL_AMBER);
                    }
                }
            } else if (t == T_SAND && (h % 100) < 9) {
                float px = x + ((h >> 8) & 7) * 0.2f - 0.7f, pz = z + ((h >> 12) & 7) * 0.2f - 0.7f;
                float yaw = ((h >> 16) & 255) / 255.0f * 6.28f;
                const uint16_t *cc = CANOPY[(h >> 24) & 3];
                MoteRigLocal loc[3]; mote_rig_eval(&umbrella_rig, 0, loc);
                uint16_t pal[3] = { 0, cc[0], cc[1] };
                mote_rig_draw_locals_palette(g_api, &umbrella_rig, loc, v3(px, H_SAND, pz), basis_yaw(yaw), 1.0f, pal);
                if (d2 < 34.0f * 34.0f) wshadow(v3(px + 0.6f, H_SAND + 0.02f, pz), 1.3f, 0.35f);
                if (d2 < 40.0f * 40.0f) {
                    MoteRigLocal l2[2]; mote_rig_eval(&lounger_rig, 0, l2);
                    uint16_t p2[2] = { 0, cc[(h >> 3) & 1] };
                    Mat3 m = basis_yaw(yaw);
                    mote_rig_draw_locals_palette(g_api, &lounger_rig, l2, v3_add(v3(px, H_SAND, pz), v3_scale(m.r[0], 1.1f)), m, 1.0f, p2);
                }
            } else if ((t == T_GRASS && tx < 150 && (h % 100) < 7) || (t == T_MANGROVE && (h % 100) < 45) || (t == T_HOUSE && (h % 100) < 4)) {
                /* bushes: a round bush, a hibiscus in the yards, a mangrove clump in the swamp */
                float px = x + ((h >> 12) & 7) * 0.25f - 0.9f, pz = z + ((h >> 15) & 7) * 0.25f - 0.9f;
                float sz = 1.0f + ((h >> 8) & 7) * 0.08f;
                if (t == T_MANGROVE) plant(4, px, tile_h(t), pz, 3.0f * sz);
                else if (t == T_HOUSE || ((h >> 20) & 3) == 0) plant(5, px, tile_h(t), pz, 2.0f * sz);
                else plant(3, px, tile_h(t), pz, 1.9f * sz);
            } else if ((t == T_FOREST || t == T_PARK) && (h % 100) < (t == T_FOREST ? 55 : 18) && n_tree < 70) {
                /* a broadleaf: trunk and a layered round canopy */
                float px = x + ((h >> 8) & 7) * 0.3f - 1.0f, pz = z + ((h >> 12) & 7) * 0.3f - 1.0f;
                float hh = 6.0f + ((h >> 16) & 7) * 0.4f;
                plant((h >> 24) & 1, px, H_LAND, pz, hh);
                n_tree++;
            } else if (t == T_GROVE && (tz & 1) == 0 && n_tree < 70) {
                /* citrus rows: small round trees dotted with oranges */
                float px = x, pz = z;
                plant(2, px, H_LAND, pz, 3.6f + ((h >> 8) & 3) * 0.2f);
                n_tree++;
            } else if (t == T_FIELD && d2 < 34.0f * 34.0f && n_line < 60) {
                uint16_t rc = rgb_shade(ground_col(T_FIELD), 0.8f);
                for (int k = 0; k < 3; k++) g_api->scene_add_line(v3(tx * TILE, H_LAND + 0.05f, tz * TILE + 0.6f + k * 1.3f), v3((tx + 1) * TILE, H_LAND + 0.05f, tz * TILE + 0.6f + k * 1.3f), rc);
                n_line += 3;
            } else if (t == T_MARSH && (h % 100) < 40 && n_line < 60) {
                for (int k = 0; k < 3; k++) {
                    float px = x + (((h >> (k * 4)) & 15) / 15.0f - 0.5f) * 3, pz = z + (((h >> (k * 4 + 2)) & 15) / 15.0f - 0.5f) * 3;
                    g_api->scene_add_line(v3(px, 0.45f, pz), v3(px + 0.15f, 1.7f, pz), MOTE_RGB565(150, 160, 90));
                }
                n_line += 3;
            } else if (t == T_RUNWAY && (tx & 1) == 0 && tile_at(tx, tz - 1) == T_RUNWAY && tile_at(tx, tz + 1) != T_RUNWAY && tile_at(tx, tz - 2) == T_RUNWAY) {
                g_api->scene_add_line(v3(tx * TILE + 0.5f, H_LAND + 0.04f, tz * TILE), v3(tx * TILE + 3.0f, H_LAND + 0.04f, tz * TILE), MOTE_RGB565(250, 250, 250));
            } else if (t == T_LOT && (tx % 2) == 0 && d2 < 40.0f * 40.0f && n_line < 60) {
                g_api->scene_add_line(v3(tx * TILE, H_LAND + 0.04f, tz * TILE + 0.5f), v3(tx * TILE, H_LAND + 0.04f, tz * TILE + 3.0f), MOTE_RGB565(240, 240, 240));
                n_line++;
            } else if (t == T_GOLF && (h % 400) == 0) {
                g_api->scene_add_line(v3(x, H_LAND, z), v3(x, H_LAND + 2.2f, z), MOTE_RGB565(240, 240, 240));
                g_api->scene_add_tri(v3(x, H_LAND + 2.2f, z), v3(x, H_LAND + 1.7f, z), v3(x + 0.7f, H_LAND + 1.95f, z), MOTE_RGB565(240, 40, 40), 0);
            } else if (t == T_DOCK && tile_at(tx + 1, tz) != T_DOCK && !tile_is_land(tile_at(tx + 1, tz)) && (tz % 3) == 0) {
                float bob = sinf(tsec * 1.3f + tx) * 0.06f;
                mote_model_draw_ex(g_api, &boat, v3(x + 3.2f, bob, z), basis_yaw(0.0f), 1.0f);
            }
        }
    /* sailboats offshore: few, far-reaching, gently bobbing */
    int rr2 = 40;
    for (int tz = ctz - rr2; tz <= ctz + rr2; tz += 4)
        for (int tx = ctx - rr2; tx <= ctx + rr2; tx += 4) {
            int bx = tx & ~3, bz = tz & ~3;
            uint32_t h = hash2(bx * 3 + 9, bz * 5 + 1);
            if ((h % 1000) > 22 || tile_at(bx, bz) != T_DEEP) continue;
            float x = bx * TILE, z = bz * TILE;
            float dx = x - cam.x, dz = z - cam.z;
            if (dx * fwd.x + dz * fwd.z < 0) continue;
            float yaw = ((h >> 10) & 255) / 255.0f * 6.28f;
            Mat3 m = basis_yaw(yaw);
            m3_rotate_local(&m, 2, sinf(tsec * 0.9f + bx) * 0.06f);
            mote_model_draw_ex(g_api, &sailboat, v3(x, 0.0f, z), m, 1.0f);
        }
}

void world_draw(Vec3 cam, Vec3 fwd) {
    s_cam = cam;
    s_nshad = 0;
    s_view_r = clampf(230.0f + (cam.y - 12.0f) * 2.0f, 230.0f, 520.0f);
    s_haze_k = clampf(1.0f - (cam.y - 20.0f) / 220.0f, 0.5f, 1.0f);
    s_bld_r = clampf(170.0f + (cam.y - 12.0f) * 1.6f, 170.0f, 400.0f);
    int c0 = g_api->scene_tri_count();
    draw_ground(cam, fwd);
    int c1 = g_api->scene_tri_count();
    draw_road_paint(cam, fwd);
    draw_bridges(cam, fwd);
    int c2 = g_api->scene_tri_count();
    draw_buildings(cam, fwd);
    int c3 = g_api->scene_tri_count();
    draw_palms(cam, fwd);
    int c4 = g_api->scene_tri_count();
    draw_props(cam, fwd);
    int c5 = g_api->scene_tri_count();
#ifdef MOTE_HOST
    static int dbg = -1; if (dbg < 0) dbg = getenv("GT6_TRIDBG") != 0;
    static int fr; if (dbg && ++fr % 15 == 0) fprintf(stderr, "TRI ground %d bridges %d bld %d palms %d props %d  full %d mid %d  shadows %d paint %d\n", c1 - c0, c2 - c1, c3 - c2, c4 - c3, c5 - c4, s_dbg_full, s_dbg_mid, s_nshad, s_paint_n);
#else
    (void)c0; (void)c1; (void)c2; (void)c3; (void)c4; (void)c5;
#endif
}

/* ------------------------------------------------------------------- places */
const char *world_place_name(float x, float z) {
    float tx = x / TILE, tz = z / TILE;
    if (tz > 296) return "MILE THUMB";
    if (tz > 232 && tx < 104) return "MARATHUMB";
    if (tz > 204 && tx < 192) return "PELICAN KEY";
    if (tz > 180) return "KEY LARGO";
    if (tx > 314) return "THUMB BEACH";
    if (tx > 258 && tz > 126) return "THE HARBOUR";
    if ((tx - 264) * (tx - 264) + (tz - 92) * (tz - 92) < 26 * 26) return "DOWNTOWN";
    if (tx > 196) return "PORT THUMB";
    if (tx < 86 && tz < 98) return "GULF SHORES";
    if (tx > 124 && tx < 192 && tz < 45) return "THUMB INTERNATIONAL";
    if (tz > 112) return "THE GATORGLADES";
    return "CITRUS COUNTY";
}
/* mile markers count down eastward to 0 at Port Thumb, like the real Keys */
int world_mile_marker(float x) { return (int)((MAPW * TILE - x) / 1609.0f * 40.0f); }

void world_init(void) {
    const MoteImage *im = &world_img;
    /* the baked palette only holds the colours in use: size it from the indices */
    int np = 0;
    if (im->format) {
        int n = im->w * im->h;
        for (int i = 0; i < n; i++) {
            int v = im->format == 2 ? im->indices[i] : (im->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15;
            if (v + 1 > np) np = v + 1;
        }
    }
    for (int i = 0; i < np; i++) {
        s_pal_type[i] = T_GRASS;
        for (int t = 0; t < T_COUNT; t++)
            if (im->palette[i] == MOTE_RGB565(TILE_RGB[t][0], TILE_RGB[t][1], TILE_RGB[t][2])) { s_pal_type[i] = (uint8_t)t; break; }
    }
    buildings_scan();
    coarse_build();
    bridges_init();
#ifdef MOTE_HOST
    if (getenv("GT6_BRDBG"))
        for (int i = 0; i < s_nbr; i++)
            fprintf(stderr, "bridge %d: n %d len %.0f hw %.1f top %.1f  (%.0f,%.0f) -> (%.0f,%.0f)\n", i, s_br[i].n, s_br[i].len, s_br[i].hw, s_br[i].top,
                    s_br[i].px[0] / TILE, s_br[i].pz[0] / TILE, s_br[i].px[s_br[i].n - 1] / TILE, s_br[i].pz[s_br[i].n - 1] / TILE);
#endif
    world_set_tod(0.1f);
    pools_init();
}

/* ---------------------------------------------------------------- statics */
int world_statics(float x, float z, float radius, MoteBody2D *out, int max) {
    int n = 0;
    for (int i = 0; i < g_nbld && n < max; i++) {
        const Building *b = &g_bld[i];
        float cx, cz; bld_centre(b, &cx, &cz);
        if (fabsf(cx - x) > radius + 16 || fabsf(cz - z) > radius + 16) continue;
        float hx, hz, oz; bld_box(b->type, &hx, &hz, &oz);
        float yaw = rot_yaw(b->rot);
        Vec3 f = v3(sinf(yaw), 0, cosf(yaw));
        float bx = cx + f.x * oz, bz = cz + f.z * oz;
        /* box local +x is along the model's x axis: angle = -yaw in plane terms */
        out[n++] = mote_body2d_box(bx, bz, (b->rot & 1) ? hz : hx, (b->rot & 1) ? hx : hz, 0.0f, 0.0f);
    }
    int r = (int)(radius / TILE) + 1, cx = (int)(x / TILE), cz = (int)(z / TILE);
    for (int tz = cz - r; tz <= cz + r && n < max; tz++)
        for (int tx = cx - r; tx <= cx + r && n < max; tx++) {
            float px, pz, yaw;
            if (palm_at(tx, tz, &px, &pz, &yaw)) out[n++] = mote_body2d_circle(px, pz, 0.35f, 0.0f);
        }
    /* bridge barriers: a wall along each edge of every raised bridge segment nearby */
    for (int i = 0; i < s_nbr; i++) {
        Bridge *br = &s_br[i];
        if (x < br->x0 - radius || x > br->x1 + radius || z < br->z0 - radius || z > br->z1 + radius) continue;
        for (int k = 0; k < br->n - 1 && n + 2 <= max; k++) {
            float x0 = br->px[k], z0 = br->pz[k], x1 = br->px[k + 1], z1 = br->pz[k + 1];
            float mx = (x0 + x1) * 0.5f, mz = (z0 + z1) * 0.5f;
            if ((mx - x) * (mx - x) + (mz - z) * (mz - z) > radius * radius) continue;
            if (br_deck(br, br->s[k]) < 1.3f && br_deck(br, br->s[k + 1]) < 1.3f) continue;
            float ex = x1 - x0, ez = z1 - z0, l = sqrtf(ex * ex + ez * ez);
            if (l < 1e-3f) continue;
            float nx = -ez / l, nz = ex / l, ang = atan2f(ez, ex);
            for (int sd = -1; sd <= 1; sd += 2)
                out[n++] = mote_body2d_box(mx + sd * nx * (br->hw + 0.3f), mz + sd * nz * (br->hw + 0.3f), l * 0.5f + 0.3f, 0.3f, ang, 0.0f);
        }
    }
    return n;
}

