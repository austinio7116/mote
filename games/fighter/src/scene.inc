/* The place: sky, far bands, things that stand round the ring, the wall, floor and what lies beyond it.
 * Everything that is not sky or floor is a picture on an upright plane, laid out once a frame as a list of screen columns
 * (scene_prepare) and painted eight rows at a time on both cores (strip_scene). No division for a single pixel. */
typedef struct { uint8_t x, y, w, h, lp, sh; } Spr;      /* lp > 0: half a byte a dot, 15 colours of its own (list lp of the place), in the lower (sh 0) or upper (sh 4) half of the bytes. In the atlas, 256 dots wide; one spare dot stands all round it. w = 0: 256 */
enum { I_FACE, I_FLAT, I_BAND, I_TURN };      /* turns to the eye; stands across the way to the middle (yaw turns it); runs all round, w times; turns like a wheel */
enum { H_ADD = 1, H_FLIP = 2, H_SOLID = 4, H_BEFORE = 8, H_AFTER = 16, H_SKY = 32 };      /* adds light; mirrored; no holes; only before / after the place's great moment; never in the floor's mirror */
enum { M_NONE, M_SWAY, M_BOB, M_ROUND, M_SWING, M_HOP, M_PASS, M_SPIN, M_BLINK, M_TIP };      /* leans in the wind; up and down; walks round; hangs and swings; jumps when it is loud; crosses by now and then; turns; comes and goes */
typedef struct { uint8_t spr, kind, how, move; int16_t ang, r, y, w, h, yaw; uint8_t n, rate, amp, ph; } Item;      /* angles 0..4095, lengths in cm; n pictures, rate steps each */
typedef struct { uint8_t from, n, mode, rate; } Glow;      /* colours that live: 1 fire, 2 slow pulse, 3 running lights, 4 faulty tube */
enum { E_SAME, E_WATER, E_VOID, E_LAVA, E_GROUND };      /* what lies beyond the ring: like the floor, a picture with waves, nothing, fire, a picture that lies still */
enum { W_NONE, W_RAIN, W_SNOW, W_PETAL, W_EMBER, W_DUST, W_PAGE, W_SPRAY };
enum { MAT_METAL, MAT_WOOD, MAT_STONE, MAT_ICE, MAT_CLOTH, MAT_GLASS };
typedef struct Place {
    const char *name; const uint8_t *data;      /* packed: sky 128 x skyh, mirror 128 x 12, floor 128 x 128, wall 128 x wallp, atlas 256 x atlh, 8 bits a dot, then 256 x atl4 twice, for the two halves of the bytes; then the colours, see g_ppal */
    const Spr *spr; const uint8_t (*lp)[16]; const Item *item; const Glow *glow; uint8_t nitem, nglow, skyh, hor, skyn, wallp, atlh, atl4, sides, walln, wallkey, edge, weather, mat, wet, mir; float skyv, R, wallh, turn;
    uint16_t chip[2][3], wcol[2]; float key[2][3], back[2][3], amb[2], kstr[2], rimk[2]; void (*step)(void); void (*event)(int type, int who, int power, Vec3 at);
} Place;
static const Place *g_place; static uint8_t g_pram[47104], g_ppal[1920];      /* the pictures; 256 colours of the scene and 64 of the floor (from 32 on wet), each red green blue as fought by day, then by night */
static uint8_t g_floor2[64 * 64 + 32 * 32];      /* the floor at half and at a quarter of its size, for the parts far away: they would glitter otherwise */
static const uint8_t *g_sky, *g_refl, *g_floor, *g_wall, *g_atlas; static const Place *g_inram;
static uint32_t g_flx2[64], g_time; static uint8_t g_stage; static float s_ink, g_stage_t, g_loud, g_flood, g_cheer; static struct { float k, r, g, b; } g_flash;
#define RING_R (g_place->R)
static uint8_t g_extra; static int16_t g_wave[64]; static struct { float m, w, k; } g_gap;      /* waves beyond the ring; a hole broken into the wall: where, how wide, how deep 0..1 */

typedef struct { uint8_t spr, x0, x1, how, a, solid, mir; uint16_t col; int16_t y0, y1; float z; int32_t shear; int32_t du, dv, u0, v0; } Vis;      /* one thing in this picture */
typedef struct { int16_t top, bot; uint16_t u, vst; } Col;      /* sixteenths of a row; place in its picture; its rows for one screen row, 8.8 */
#define VIS 64
#define COLS 900
static Vis *g_vis; static uint8_t g_order[VIS], g_nvis; static Col *g_col; static int g_ncol;
#define SCENE_ROOM (VIS * sizeof(Vis) + COLS * sizeof(Col) + 16)
static void scene_alloc(void) { g_vis = room(VIS * sizeof(Vis)); g_col = room(COLS * sizeof(Col)); }
static inline Col *col_at(int i) { return g_col + i; }
static int col_new(int n) { int i = g_ncol; if (i + n <= COLS) { g_ncol += n; return i; } return -1; }
static int16_t g_wlo, g_whi;      /* rows in which there is any wall */
static uint16_t g_skyu[128], g_refu[128]; static uint16_t g_wv[128]; static int16_t g_wt16[128]; static uint32_t g_wadd[128]; static float g_wmt[128]; static uint8_t g_warp[32];      /* wall: rows per screen row, metres along it, exact upper edge, light */
typedef struct { Vec3 p; float r; uint8_t rgb[3]; } FxLight; static FxLight g_fxl[4]; static uint8_t g_nfxl;      /* light from blows, filled by fx.inc */
typedef struct { float m, y, s, k; uint8_t kind, flip; } Mark; static Mark g_mark[6]; static uint8_t g_nmark;      /* what bodies did to the wall */
typedef struct { float x, z, yaw, w, l, k; uint8_t spr, how; } Decal; static Decal g_decal[3];      /* a picture lying on the floor: 1 mixed in, 2 light */
static float g_slide, g_slidev;      /* the ground beyond slides past: metres now, metres a second */
typedef struct { Vec3 p; float r, k; } Ripple; static Ripple g_rip[4];

static void place_colours(const uint8_t *a, int n, float t, uint32_t *wide, uint16_t *flat) {      /* t: 0 the first colouring, 1 the second */
    const int k = (int)(t * 256 + .5f), F = (int)(clampf(g_flash.k, 0, 1) * 256), fr = (int)(g_flash.r * 512), fg = (int)(g_flash.g * 512), fb = (int)(g_flash.b * 512); const uint8_t *b = a + 3;
    for (int i = 0; i < n; i++, a += 6, b += 6) { int R = a[0] * 256 + (b[0] - a[0]) * k, G = a[1] * 256 + (b[1] - a[1]) * k, B = a[2] * 256 + (b[2] - a[2]) * k; if (F) { R += (R >> 8) * (fr * F >> 8); G += (G >> 8) * (fg * F >> 8); B += (B >> 8) * (fb * F >> 8); if (R > 65535) R = 65535; if (G > 65535) G = 65535; if (B > 65535) B = 65535; } const uint16_t c = (uint16_t)((R >> 11) << 11 | (G >> 10) << 5 | B >> 11); if (wide) wide[i] = SPREAD(c); if (flat) flat[i] = c; }
}
static void place_set(const Place *p, float t) {
    place_colours(g_ppal, 256, t, g_panx, 0); place_colours(g_ppal + 1536, 64, t, g_flx2, g_flx);
    for (int i = 0; i < p->nglow; i++) { const Glow *g = &p->glow[i]; for (int j = 0; j < g->n; j++) { const uint32_t T = g_time; uint32_t k = 32; const float q = T * (g->rate * .01f);
        if (g->mode == 1) k = (uint32_t)(24 + 5 * sinf(q * 1.7f + j) + 4 * sinf(q * 2.9f + 1)); else if (g->mode == 2) k = (uint32_t)(21 + 11 * sinf(q * .5f)); else if (g->mode == 3) k = (T / g->rate + j) % g->n < 2 ? 32 : 9; else if (g->mode == 4) k = ((T / 5) * 2654435761u >> 28) < 3 || (T % 400) > 372 ? 8 : 32;
        g_panx[g->from + j] = scale32(g_panx[g->from + j], k); } }
}
static uint32_t mix32(uint32_t a, uint32_t b, uint32_t t) { return (a + (((b - a) * t) >> 5)) & 0x07E0F81Fu; }      /* t 0..32 */
static inline uint32_t mixs(uint32_t a, uint32_t b, uint32_t t) { return ((a * (32 - t) + b * t) >> 5) & 0x07E0F81Fu; }
typedef struct { Vec3 p; float r, w; uint32_t c; float k; } FloorRing; static FloorRing g_ring[4]; static uint8_t g_nring;      /* rings of light on the floor */
#define FRAC(f) g_warp[(f) >> 3 & 31]

/* ---- once a frame: where everything is on the screen ---- */
static Vis *vis_new(void) { if (g_nvis >= VIS) return 0; Vis *v = &g_vis[g_nvis++]; memset(v, 0, sizeof *v); v->a = 32; return v; }
static void vis_col(Col *c, float z, float y0, float h, int sh) { const float k = cam.f / z, bot = cam.hz + (cam.pos.y - y0) * k, top = bot - h * k; c->top = (int16_t)clampf(top * 16, -30000, 30000); c->bot = (int16_t)clampf(bot * 16, -30000, 30000); c->vst = (uint16_t)clampf(sh * 256 / (h * k), 1, 65535); }
static void lay_item(const Item *it) {
    if ((it->how & H_BEFORE && g_stage) || (it->how & H_AFTER && !g_stage)) return;
    float a = it->ang * (2 * PI / 4096), r = it->r * .01f, y = it->y * .01f, h = it->h * .01f, tip = 0; const float w = it->w * .01f, T = g_time * (1 / 60.0f), ph = it->ph * (2 * PI / 256), amp = it->amp * .01f; float shear = 0; int spr = it->spr; if (it->n > 1) spr += (g_time / (it->rate ? it->rate : 8) + it->ph) % it->n;
    if (it->kind != I_BAND) switch (it->move) { case M_SWAY: shear = amp * (sinf(T * 1.3f + ph) * .6f + sinf(T * 2.9f + ph * 2) * .25f + g_loud * sinf(T * 21 + ph) * .5f); break; case M_BOB: y += amp * sinf(T * .9f + ph); break; case M_ROUND: a += T * amp * .1f; break; case M_SWING: shear = -amp * (sinf(T * 1.1f + ph) + g_loud * sinf(T * 9 + ph)); break; case M_HOP: y += .05f * (1 + sinf(T * 3 + ph)) * .5f + g_loud * amp * fabsf(sinf(T * 13 + ph)); break; case M_BLINK: if (((g_time + it->ph * 7) / (it->rate ? it->rate : 30)) % 3 == 0) return; break; }
    if (it->move == M_TIP) {      /* a pot that tips, pours and rights itself again, 14 seconds a round; what flows out of it has the same phase */
        float q = T / 14 + it->ph * (1 / 256.0f); q = (q - floorf(q)) * 14; const float up = clampf((q - 1) / 1.6f, 0, 1), dn = clampf((q - 8) / 1.6f, 0, 1); tip = up * up * (3 - 2 * up) - dn * dn * (3 - 2 * dn);
        if (it->kind != I_TURN) { const float fall = clampf((q - 2.2f) / .55f, 0, 1), end = clampf((q - 8.3f) / .55f, 0, 1); if (fall <= 0 || end >= 1) return; if (!(it->how & H_ADD)) { const float top = y + h * (1 - end * end); y += h * (1 - fall * fall); h = top - y; if (h < .1f) return; } }
    }
    const Spr *s = &g_place->spr[spr]; const int sw = s->w ? s->w : 256, sh = s->h;
    if (it->kind == I_BAND) {
        const float ox = cam.pos.x, oz = cam.pos.z, cc = ox * ox + oz * oz - r * r; if (cc > -1) return; const int at = col_new(128); if (at < 0) return; Vis *v = vis_new(); if (!v) return; v->spr = spr; v->how = it->how; v->x0 = 0; v->x1 = 128; v->col = at; v->z = r; int lo = 30000, hi = -30000, last = -1; float up = 0;
        const float rep = it->w * (1 / (2 * PI)), sc = it->move == M_ROUND ? T * amp * .1f : 0;
        for (int x = 0; x < 128; x++) { Col *c = col_at(at) + x; const float q = (x - 63.5f) / cam.f, dx = cam.F.x + cam.R.x * q, dz = cam.F.z + cam.R.z * q, A = dx * dx + dz * dz, B = ox * dx + oz * dz, t = (-B + sqrtf(B * B - A * cc)) / A; float u = sc + 8 - atan2f(ox + dx * t, oz + dz * t) * rep; u -= (int)u; if (u < 0) u += 1; if (it->move == M_HOP) { const int who = (int)(u * sw / it->yaw); if (who != last) { last = who; up = .04f * sinf(T * 3 + who * 2) + g_loud * amp * fabsf(sinf(T * (11 + who % 3) + who * 1.7f)) + (g_cheer > .05f ? fminf(g_cheer, 1) * amp * 1.7f * fabsf(sinf(T * (4.6f + who % 3 * .5f) + who * 2.4f)) : 0); } } vis_col(c, t, y + up, h, sh);      /* yaw: how many dots one of the crowd is wide */ c->u = (uint16_t)(u * sw * 256 * .9999f); if (c->top < lo) lo = c->top; if (c->bot > hi) hi = c->bot; }
        v->y0 = lo >> 4; v->y1 = hi >> 4; return;
    }
    float px = sinf(a) * r, pz = cosf(a) * r; if (it->move == M_PASS) { const float per = it->rate * 2.0f; float q = T * it->amp * .1f + it->ph * per / 256; q -= floorf(q / per) * per; q -= per / 2; px += cosf(a) * q; pz -= sinf(a) * q; }
    const float dx = px - cam.pos.x, dz = pz - cam.pos.z, z = dx * cam.F.x + dz * cam.F.z, lat = dx * cam.R.x + dz * cam.R.z; const bool longone = it->kind == I_FLAT && w > 9; if (z < 1.2f && !longone) return;
    /* what stands between the eye and the ring is left out, softly */
    const float zo = -(cam.pos.x * cam.F.x + cam.pos.z * cam.F.z), lo_ = -(cam.pos.x * cam.R.x + cam.pos.z * cam.R.z); int al = 32; if (z < zo + .5f && !longone) { const float over = fabsf(lat - lo_) - RING_R - w * .3f; al = (int)(clampf(fmaxf(over, (z - zo) * 2), 0, 1) * 32); if (al < 2) return; }
    if (it->kind == I_FLAT) {
        const float b = a + it->yaw * (2 * PI / 4096), tx = -cosf(b) * w / 2, tz = sinf(b) * w / 2; float ax = (dx - tx) * cam.R.x + (dz - tz) * cam.R.z, az = (dx - tx) * cam.F.x + (dz - tz) * cam.F.z, bx = (dx + tx) * cam.R.x + (dz + tz) * cam.R.z, bz = (dx + tx) * cam.F.x + (dz + tz) * cam.F.z; if (az < .4f && bz < .4f) return; float ka = 0, kb = 1; if (az < .4f) ka = (.4f - az) / (bz - az); else if (bz < .4f) kb = (.4f - az) / (bz - az); const float cax = ax + (bx - ax) * ka, caz = az + (bz - az) * ka, cbx = ax + (bx - ax) * kb, cbz = az + (bz - az) * kb;
        float xa = 64 + cax * cam.f / caz, xb = 64 + cbx * cam.f / cbz; const bool back = xa > xb; if (back) { const float q = xa; xa = xb; xb = q; } int x0 = (int)ceilf(clampf(xa - .5f, -1, 129)), x1 = (int)ceilf(clampf(xb - .5f, -1, 129)); if (x0 < 0) x0 = 0; if (x1 > 128) x1 = 128; if (x0 >= x1) return; const int at = col_new(x1 - x0); if (at < 0) return;
        Vis *v = vis_new(); if (!v) return; v->spr = spr; v->how = it->how; v->x0 = x0; v->x1 = x1; v->col = at; v->a = al; v->z = z; int lo = 30000, hi = -30000; const float Dx = bx - ax, Dz = bz - az;
        for (int x = x0; x < x1; x++) { Col *c = col_at(at) + x - x0; const float q = (x - 63.5f) / cam.f, k = clampf((q * az - ax) / (Dx - q * Dz), 0, 1), t = az + k * Dz; vis_col(c, t, y, h, sh); c->u = (uint16_t)clampf(((it->how & H_FLIP) ? 1 - k : k) * sw * 256, 0, sw * 256 - 1); if (c->top < lo) lo = c->top; if (c->bot > hi) hi = c->bot; }
        v->y0 = lo >> 4; v->y1 = hi >> 4; return;
    }
    const float k = cam.f / z, wide = it->kind == I_TURN ? sqrtf(w * w + h * h) * k : w * k, xl = 64 + lat * k - wide / 2; const float ex = fabsf(shear) * k; int x0 = (int)ceilf(clampf(xl - ex - .5f, -1, 129)), x1 = (int)ceilf(clampf(xl + wide + ex - .5f, -1, 129)); if (x0 < 0) x0 = 0; if (x1 > 128) x1 = 128; if (x0 >= x1) return;
    if (it->kind == I_TURN) {
        Vis *v = vis_new(); if (!v) return; v->spr = spr; v->how = it->how | 128; v->x0 = x0; v->x1 = x1; v->z = z; v->a = al; const float cy = cam.hz + (cam.pos.y - y - h / 2) * k, cx = 64 + lat * k, an = it->move == M_TIP ? tip * amp * (it->how & H_FLIP ? 1 : -1) : ph + (it->move == M_SPIN ? T * it->amp * .05f * (it->how & H_FLIP ? -1 : 1) : 0), px_ = sw / (w * k), ca = cosf(an) * px_, sa = sinf(an) * px_; v->y0 = (int16_t)clampf(cy - wide / 2, -999, 999); v->y1 = (int16_t)clampf(cy + wide / 2, -999, 999); v->du = (int)(ca * 65536); v->dv = (int)(sa * 65536); v->u0 = (int)((sw * .5f + (.5f - cx) * ca - (.5f - cy) * sa - .5f) * 65536); v->v0 = (int)((sh * .5f + (.5f - cx) * sa + (.5f - cy) * ca - .5f) * 65536); return;
    }
    const int at = col_new(1); if (at < 0) return; Vis *v = vis_new(); if (!v) return; v->spr = spr; v->how = it->how; v->x0 = x0; v->x1 = x1; v->col = at; v->a = al; v->z = z; Col *c0 = col_at(at); vis_col(c0, z, y, h, sh); c0->u = 0; v->y0 = c0->top >> 4; v->y1 = c0->bot >> 4; const float us = sw * 256 / (w * k); v->shear = (int32_t)(shear * k * us); if (it->move == M_SWING) v->how |= 64;
    float u = (x0 + .5f - xl) * us; if (it->how & H_FLIP) { u = sw * 256 - u; }
    v->u0 = (int32_t)((u - 128) * 1024); v->du = (int32_t)((it->how & H_FLIP ? -us : us) * 1024);
    v->solid = 1;      /* one column is enough for all; u counts from the picture's edge and may lie outside it */
}
static float wall_round(void) { const Place *P = g_place; return P->sides ? 2 * P->sides * P->R * tanf(PI / P->sides) : 2 * PI * P->R; }
static float wall_diff(float a, float b) { const float w = wall_round(); float d = fmodf(a - b, w); if (d > w / 2) d -= w; if (d < -w / 2) d += w; return d; }
static float wall_m(Vec3 p, Vec3 *on) {      /* how far along the wall the nearest place on it is */
    const Place *P = g_place; const float a = atan2f(p.x, p.z); if (!P->sides) { if (on) *on = v3(sinf(a) * P->R, p.y, cosf(a) * P->R); return a * P->R; }
    const float step = 2 * PI / P->sides, half = P->R * tanf(step / 2); int i = (int)floorf(wrapa(a - P->turn) / step + .5f); if (i < 0) i += P->sides; const float b = P->turn + i * step, qx = sinf(b), qz = cosf(b); const float l = qz * p.x - qx * p.z; if (on) *on = v3(qx * P->R + qz * l, p.y, qz * P->R - qx * l); return i * 2 * half + half + l;
}
static __attribute__((noinline)) void scene_prepare(void) {
    const Place *P = g_place; const float ox = cam.pos.x, oz = cam.pos.z, R = P->R, cc = ox * ox + oz * oz - R * R, zo = -(ox * cam.F.x + oz * cam.F.z), lo = -(ox * cam.R.x + oz * cam.R.z); const float iw = P->walln / wall_round();
    const int n = P->sides; const float half = n ? R * tanf(PI / n) : 0, side = 2 * half; float vx[2] = { 0, 0 }, vz[2] = { 0, 0 }, vm[2] = { 0, 0 }; if (n) { const float rc = R / cosf(PI / n); float bl = 99, br = -99; for (int i = 0; i < n; i++) { const float an = P->turn + (i + .5f) * 2 * PI / n, X = sinf(an) * rc - ox, Z = cosf(an) * rc - oz, l = X * cam.R.x + Z * cam.R.z, d = X * cam.F.x + Z * cam.F.z; if (l < bl) { bl = l; vx[0] = l; vz[0] = d; vm[0] = (i + 1) * side; } if (l > br) { br = l; vx[1] = l; vz[1] = d; vm[1] = (i + 1) * side; } } }
    float sd[12][2]; for (int i = 0; i < n && i < 12; i++) { const float b = P->turn + i * 2 * PI / n; sd[i][0] = sinf(b); sd[i][1] = cosf(b); }
    for (int x = 0; x < 128; x++) {
        const float s = (x - 63.5f) / cam.f, dx = cam.F.x + cam.R.x * s, dz = cam.F.z + cam.R.z * s, an = cam.yaw - atanf(s); float turn = -an * (1 / (2 * PI)); turn -= floorf(turn); g_skyu[x] = (uint16_t)(turn * P->skyn * 32768); g_refu[x] = (uint16_t)(turn * 32767);
        /* the wall goes all round; where the eye stands outside, it is cut away in front and its ends run on towards the eye, so it never stops in the picture */
        float t = 0, m = 0, nx, nz;
        if (!n) { const float e = lo + (s > 0 ? R : -R); if (s != 0 && e / s > 0 && e / s < zo) { t = e / s; nx = cam.R.x * (s > 0 ? 1 : -1); nz = cam.R.z * (s > 0 ? 1 : -1); m = (cam.yaw + (s > 0 ? -PI / 2 : PI / 2)) * R + (s > 0 ? -(zo - t) : zo - t); }
            else { const float A = dx * dx + dz * dz, B = ox * dx + oz * dz, D = B * B - A * cc; t = (-B + sqrtf(D > 0 ? D : 0)) / A; nx = (ox + dx * t) / R; nz = (oz + dz * t) / R; m = atan2f(nx, nz) * R; } }
        else { const int j = s > 0; const float e = s != 0 ? vx[j] / s : -1; if (e > 0 && e < vz[j]) { t = e; nx = cam.R.x * (j ? 1 : -1); nz = cam.R.z * (j ? 1 : -1); m = vm[j] + (j ? -(vz[j] - t) : vz[j] - t); }
            else { t = 99; nx = 0; nz = 1; for (int i = 0; i < n; i++) { const float qx = sd[i][0], qz = sd[i][1], k = qx * dx + qz * dz; if (k < .0001f) continue; const float q = (R - qx * ox - qz * oz) / k; if (q < t) { t = q; nx = qx; nz = qz; m = i * side + half + (qz * (ox + dx * t) - qx * (oz + dz * t)); } } } }
        if (t < .3f) t = .3f; const float k = cam.f / t, top = cam.hz + (cam.pos.y - P->wallh) * k, bot = cam.hz + cam.pos.y * k; g_wt16[x] = (int16_t)clampf(top * 16, -30000, 30000); g_wtop[x] = (int16_t)clampf(ceilf(top - .5f), -900, 900); g_wbot[x] = (int16_t)clampf(ceilf(bot - .5f), -900, 900); g_wv[x] = (uint16_t)clampf(P->wallp * 256 / (P->wallh * k), 1, 65535); g_wmt[x] = m;
        float u = -m * iw; u -= floorf(u); g_wu[x] = (uint16_t)(u * 32767); g_wsh[x] = (uint8_t)clampf(32 * (.80f + .26f * (nx * lk.key.x + nz * lk.key.z) * -1), 12, 32);
        uint32_t add = 0; const float X = ox + dx * t, Z = oz + dz * t; for (int i = 0; i < g_nfxl; i++) { const FxLight *L = &g_fxl[i]; const float ex = X - L->p.x, ez = Z - L->p.z, d2 = ex * ex + ez * ez; if (d2 >= L->r * L->r) continue; float q = 1 - sqrtf(d2) / L->r; q *= q * .8f; add = addsat(add, SPREAD((uint16_t)((int)(L->rgb[0] * q) >> 3 << 11 | (int)(L->rgb[1] * q) >> 2 << 5 | (int)(L->rgb[2] * q) >> 3))); } g_wadd[x] = add;
    }
    if (g_gap.k > 0) for (int x = 0; x < 128; x++) { const float d = fabsf(wall_diff(g_wmt[x], g_gap.m)) / g_gap.w; if (d >= 1) continue; const uint32_t j = ((uint32_t)(int)floorf(g_wmt[x] * 7) * 2654435761u) >> 28; const float cut = clampf((1 - d) * 5, 0, 1) * (.58f + j * .008f) * g_gap.k;      /* the low wall under the glass stays */
        g_wtop[x] = (int16_t)(g_wtop[x] + (g_wbot[x] - g_wtop[x]) * cut); }
    g_wlo = 999; g_whi = -999; for (int x = 0; x < 128; x++) { if (g_wtop[x] < g_wlo) g_wlo = g_wtop[x]; if (g_wbot[x] > g_whi) g_whi = g_wbot[x]; }
    for (int i = 0; i < 64; i++) g_wave[i] = (int16_t)(sinf(i * (2 * PI / 64) * 5 + g_time * .035f) * 230 + sinf(i * (2 * PI / 64) * 2 - g_time * .021f) * 200);
    g_extra = g_nfxl || g_nring; for (int i = 0; i < 3; i++) if (g_decal[i].k > .02f) g_extra = 1; for (int i = 0; i < 4; i++) if (g_rip[i].k > 0) g_extra = 1;
    g_nvis = 0; g_ncol = 0; for (int i = 0; i < P->nitem; i++) lay_item(&P->item[i]);
    if (P->mir) for (int i = 0, n0 = g_nvis; i < n0; i++) {      /* a floor like glass shows the things upside down as well */
        const Vis *o = &g_vis[i]; if (o->how & 128 || o->z > 200 ) continue; const int at = col_new(o->solid ? 1 : o->x1 - o->x0); if (at < 0) continue; Vis *v = vis_new(); if (!v) break; *v = *o; v->col = at; v->mir = 1; v->a = (uint8_t)(o->a * P->mir >> 5); int lo = 30000, hi = -30000; const int base = (int)((2 * cam.hz + 2 * cam.pos.y * cam.f / o->z) * 16);
        for (int x = o->x0; x < (o->solid ? o->x0 + 1 : o->x1); x++) { const Col *c = col_at(o->col) + x - o->x0; Col *d = col_at(at) + x - o->x0; *d = *c; d->top = (int16_t)clampi(base - c->bot, -30000, 30000); d->bot = (int16_t)clampi(base - c->top, -30000, 30000); if (d->top < lo) lo = d->top; if (d->bot > hi) hi = d->bot; }
        v->y0 = lo >> 4; v->y1 = hi >> 4; }
    for (int i = 0; i < g_nvis; i++) { int j = i; while (j > 0 && g_vis[g_order[j - 1]].z < g_vis[i].z) { g_order[j] = g_order[j - 1]; j--; } g_order[j] = i; }      /* far things first */
}
/* ---- eight rows ---- */
/* a row of sky: first its two rows of dots made one, as far as they are seen, then across */
static HOT void sky_row(uint16_t *f, int y, int v, bool wall, const uint8_t *hid) {      /* hid: what the bodies hide in this row */
    const int hm = g_place->skyh - 1; if (v < 0) v = 0; if (v >= hm << 8) v = (hm << 8) - 1; const uint8_t *r = g_sky + (v >> 8) * 128; const uint32_t fy = (v & 255) >> 3; uint32_t t[130]; const int a = g_skyu[0] >> 8 & 127, n = (((g_skyu[127] >> 8) - a) & 127) + 2; uint32_t lp = 0xFFFFFFFF, lc = 0;
    if (n > 128) return; for (int i = 0; i < n; i++) { const int x = (a + i) & 127; const uint32_t p = (uint32_t)r[x] << 8 | r[128 + x]; if (p != lp) { lp = p; lc = mixs(g_panx[r[x]], g_panx[r[128 + x]], fy); } t[i] = lc; }
    const int u0 = a << 8; for (int x = 0; x < 128; x++) { if (hid[x] & 3) continue; const uint32_t u = (g_skyu[x] - u0) & 0x7FFF, i = u >> 8, p = t[i], q = t[i + 1]; const uint32_t c = p == q ? p : mixs(p, q, (u & 255) >> 3); f[x] = FOLD(c); }
}
static HOT uint32_t sky_at(uint32_t u, int v) { const int hm = g_place->skyh - 1; if (v < 0) v = 0; if (v >= hm << 8) v = (hm << 8) - 1; const uint8_t *r = g_sky + (v >> 8) * 128; const int x = u >> 8 & 127, x2 = (x + 1) & 127; const uint32_t fx = (u & 255) >> 3, fy = (v & 255) >> 3; return mixs(mixs(g_panx[r[x]], g_panx[r[x2]], fx), mixs(g_panx[r[128 + x]], g_panx[r[128 + x2]], fx), fy); }
static inline uint32_t refl_at(uint32_t u, int v) { if (v < 0) v = 0; if (v >= 11 << 8) v = (11 << 8) - 1; const uint8_t *r = g_refl + (v >> 8) * 128; const int x = u >> 8 & 127, x2 = (x + 1) & 127; const uint32_t fx = (u & 255) >> 3, fy = (v & 255) >> 3; return mixs(mixs(g_panx[r[x]], g_panx[r[x2]], fx), mixs(g_panx[r[128 + x]], g_panx[r[128 + x2]], fx), fy); }
typedef uint16_t __attribute__((aligned(1))) Two;      /* two dots at once, at any address */
#define PAIR(q) (*(const Two *)(q))
/* four dots of a picture; dot 0 lets the ground through, so edges are soft */
typedef struct { const uint32_t *c; uint32_t m, sh, own[16]; } Tint;      /* how the dots of a picture become colours */
static void tint(Tint *t, const Spr *s) { t->c = g_panx; t->m = 0xFFFF; t->sh = 0; if (!s->lp) return; const uint8_t *L = g_place->lp[s->lp]; for (int i = 0; i < 16; i++) t->own[i] = g_panx[L[i]]; t->c = t->own; t->m = 0x0F0F; t->sh = s->sh; }
static inline uint32_t tap(const Tint *t, const uint8_t *q, uint32_t fx, uint32_t fy, uint32_t bg) {
    const uint32_t *C = t->c; const uint32_t p = PAIR(q) >> t->sh & t->m, r = PAIR(q + 256) >> t->sh & t->m; if (p == r) { const uint32_t e = p & 255; if (e == p >> 8) return e ? C[e] : bg; }      /* much of a picture is calm */
    const uint32_t a = p & 255, b = p >> 8, c = r & 255, d = r >> 8;
    return mixs(mixs(a ? C[a] : bg, b ? C[b] : bg, fx), mixs(c ? C[c] : bg, d ? C[d] : bg, fx), fy);
}
/* the same for a picture that is not made larger: the nearest row, mixed across only */
static inline uint32_t tap1(const Tint *t, const uint8_t *q, uint32_t fx, uint32_t bg) { const uint32_t *C = t->c, p = PAIR(q) >> t->sh & t->m, a = p & 255, b = p >> 8; if (a == b) return a ? C[a] : bg; return mixs(a ? C[a] : bg, b ? C[b] : bg, fx); }
#define SMALL(c) ((c)->vst > 190)
static bool chord(float px, float pz, float sx, float sz, float r, int *a, int *b) {      /* where a row of the floor lies inside a circle round (0, 0) */
    const float A = sx * sx + sz * sz, B = px * sx + pz * sz, D = B * B - A * (px * px + pz * pz - r * r); if (D <= 0) return false; const float q = sqrtf(D); *a = (int)clampf(ceilf((-B - q) / A), 0, 128); *b = (int)clampf(ceilf((-B + q) / A), 0, 128); return *a < *b;
}
static bool ring_span(float px, float pz, float sx, float sz, float R, int *a, int *b) {
    const int n = g_place->sides; if (!n) return chord(px, pz, sx, sz, R, a, b); float lo = 0, hi = 128;
    for (int i = 0; i < n; i++) { const float an = g_place->turn + i * 2 * PI / n, qx = sinf(an), qz = cosf(an), k = qx * sx + qz * sz, e = R - qx * px - qz * pz; if (k > 1e-6f) { if (e / k < hi) hi = e / k; } else if (k < -1e-6f) { if (e / k > lo) lo = e / k; } else if (e < 0) return false; }
    if (lo >= hi) return false; *a = (int)clampf(ceilf(lo), 0, 128); *b = (int)clampf(ceilf(hi), 0, 128); return *a < *b;
}
#define BEHIND(x) ((unsigned)(y - g_wtop[x]) < (unsigned)(g_wbot[x] - g_wtop[x]))
/* what lies on the floor: pictures, light of blows, rings, ripples. Not in the fast memory: small loops, and only the rows they touch */

/* The rows of the pictures. They are small on purpose: all they need stays in registers. C holds the 15 colours of the picture, C[0] what is behind it. k->mz says what is covered: 1 by a body, 2 at or below the top of the wall, 4 behind the wall itself, 8 the same for a wall with gaps, which covers nothing */
typedef struct { uint16_t *f; const uint8_t *hid; const uint8_t *q; uint32_t *C; uint32_t sh, A, no; int32_t vo, vs, H, nx; } Row;
#define DOT(P, R, FX, FY) { const uint32_t p_ = (P), r_ = (R); if (p_ | r_) { const uint32_t bg = SPREAD(f[x]); if (!add) C[0] = bg; uint32_t e = p_ == r_ && (p_ & 255) == p_ >> 8 ? C[p_ & 255] : mixs(C[p_ & 255], C[p_ >> 8], FX); if (p_ != r_) e = mixs(e, mixs(C[r_ & 255], C[r_ >> 8], FX), FY); if (add) e = addsat(bg, scale32(e, A)); else if (part) e = mixs(bg, e, A); f[x] = FOLD(e); } }
static HOT __attribute__((noinline)) void row_turn(const Row *K, int x, const int x1, int32_t u, int32_t v, const int32_t du, const int32_t dv, const uint32_t W, const uint32_t H, const bool add) {      /* the picture lies turned: across the floor, or a wheel */
    uint16_t *const f = K->f; const uint8_t *const hid = K->hid; uint32_t *const C = K->C; const uint32_t sh = K->sh, A = K->A; const bool part = true;
    for (; x < x1; x++, u += du, v += dv) { if ((uint32_t)u >= W || (uint32_t)v >= H || hid[x] & K->no) continue; const uint8_t *q = K->q + (v >> 16) * 256 + (u >> 16); DOT(PAIR(q) >> sh & 0x0F0F, PAIR(q + 256) >> sh & 0x0F0F, FRAC(u >> 8 & 255), FRAC(v >> 8 & 255)) }
}
static __attribute__((noinline)) void floor_extra(uint16_t *fb, int y, int a, int b, float x0, float z0, float SX, float SZ, bool wall, const uint8_t *hid) {
    const Place *P = g_place;
    for (int i = 0; i < 3; i++) {
        const Decal *D = &g_decal[i]; if (D->k <= .02f) continue; int p, q; const float ax = x0 - D->x, az = z0 - D->z, rr = .5f * sqrtf(D->w * D->w + D->l * D->l); if (!chord(ax, az, SX, SZ, rr, &p, &q)) continue; if (p < a) p = a; if (q > b) q = b;
        const Spr *S = &P->spr[D->spr]; const float cy = cosf(D->yaw), sy = sinf(D->yaw), ku = S->w / D->w * 65536, kv = S->h / D->l * 65536; const int du = (int)((SX * cy - SZ * sy) * ku), dv = (int)((SX * sy + SZ * cy) * kv); int u = (int)((ax * cy - az * sy) * ku) + S->w * 32768 + du * p, v = (int)((ax * sy + az * cy) * kv) + S->h * 32768 + dv * p; const uint8_t *T = g_atlas + S->y * 256 + S->x; const uint32_t W = (uint32_t)S->w << 16, H = (uint32_t)S->h << 16, k1 = (uint32_t)(D->k * 32); Tint N; tint(&N, S);
        N.own[0] = 0; const Row K = { fb, hid, T, N.own, N.sh, k1, 5, 0, 0, 0, 256 }; row_turn(&K, p, q, u, v, du, dv, W, H, D->how == 2);
    }
    const float lit = 120 + 136 * s_ink;
    for (int i = 0; i < g_nfxl; i++) { const FxLight *L = &g_fxl[i]; int p, q; const float ax = x0 - L->p.x, az = z0 - L->p.z; if (!chord(ax, az, SX, SZ, L->r, &p, &q)) continue; if (p < a) p = a; if (q > b) q = b; const float ir = 1 / (L->r * L->r); for (int x2 = p; x2 < q; x2 += 2) { const float X = ax + SX * x2, Z = az + SZ * x2, e = 1 - (X * X + Z * Z) * ir; if (e <= 0) continue; const int k = (int)(e * e * lit), lr = L->rgb[0] * k >> 8, lg = L->rgb[1] * k >> 8, lb = L->rgb[2] * k >> 8; if (!(lr | lg | lb)) continue; for (int x = x2; x < x2 + 2 && x < q; x++) { if (hid[x] & 5) continue; const int c = fb[x]; int r = c >> 11, g = c >> 5 & 63, b_ = c & 31; r += (r * 3 + 9) * lr >> 9; g += (g * 3 + 18) * lg >> 9; b_ += (b_ * 3 + 9) * lb >> 9; fb[x] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b_ > 31 ? 31 : b_));      /* light brings out the colour of the floor; it does not cover it */ } } }
    for (int i = 0; i < g_nring; i++) { const FloorRing *r = &g_ring[i]; int p, q; const float ax = x0 - r->p.x, az = z0 - r->p.z, in = r->r - r->w * 3; if (!chord(ax, az, SX, SZ, r->r + r->w, &p, &q)) continue; if (p < a) p = a; if (q > b) q = b; const float iw = 1 / r->w; for (int x = p; x < q; x++) { if (hid[x] & 5) continue; const float X = ax + SX * x, Z = az + SZ * x, d2 = X * X + Z * Z; if (in > 0 && d2 < in * in) continue; const float d = sqrtf(d2) - r->r, e = d < 0 ? 1 + d * iw * (1 / 3.0f) : 1 - d * iw; if (e > 0) fb[x] = FOLD(addsat(SPREAD(fb[x]), scale32(r->c, (uint32_t)(e * e * r->k * 32)))); } }
    for (int i = 0; i < 4; i++) { const Ripple *r = &g_rip[i]; int p, q; if (r->k <= 0) continue; const float ax = x0 - r->p.x, az = z0 - r->p.z; if (!chord(ax, az, SX, SZ, r->r, &p, &q)) continue; if (p < a) p = a; if (q > b) q = b; for (int x = p; x < q; x++) { if (wall && BEHIND(x)) continue; const float X = ax + SX * x, Z = az + SZ * x, d = r->r - sqrtf(X * X + Z * Z); if (d < .16f) { const uint32_t e = SPREAD(fb[x]); fb[x] = FOLD(d < .08f ? addsat(e, scale32(SPREAD(0xBDF7), (uint32_t)(r->k * 9))) : scale32(e, 32 - (uint32_t)(r->k * 9))); } } }
}
static HOT void floor_row(Work *k, uint16_t *fb, int y, int yy) {
    const Place *P = g_place; const float dy = y + .5f - cam.hz, z = cam.pos.y * cam.f / dy, s = z / cam.f, step = z * 32 * sqrtf(z / cam.pos.y) / cam.f;      /* dots of the floor to a point of the screen, across and into the picture taken together */
    const int lv = step < 1.5f ? 0 : step < 3.0f ? 1 : 2; const uint8_t *FT = lv == 0 ? g_floor : lv == 1 ? g_floor2 : g_floor2 + 4096; const int fm = 127 >> lv, fs = 7 - lv; const float fk = 32 >> lv, fo = lv == 0 ? 0 : lv == 1 ? .25f : .375f; const float x0 = cam.pos.x + cam.F.x * z - cam.R.x * 63.5f * s, z0 = cam.pos.z + cam.F.z * z - cam.R.z * 63.5f * s, SX = cam.R.x * s, SZ = cam.R.z * s; const bool wall = !P->wallkey, wet = g_mirror; const uint8_t *hid = HIDDEN(k) + yy * 128;
    int a = 0, b = 0, ra = 0, rb = 0; if (!ring_span(x0, z0, SX, SZ, P->R, &a, &b)) a = b = 0; if (!ring_span(x0, z0, SX, SZ, P->R + .20f, &ra, &rb)) ra = rb = 0;
    const int mv = (int)((11 - 2.0f - dy * (12 / .42f / cam.f) * .75f) * 256); const uint32_t gl = (uint32_t)clampf(5 + z * 1.55f, 0, 21) + P->wet;     /* flatter to the eye, brighter the mirror */
    /* beyond the ring */
    const uint32_t rim = g_panx[1], rimd = scale32(rim, 13);      /* the top of the wall we look over: a lit edge, the rest in shade */ const uint32_t fz = (uint32_t)clampf((z - 5) * 1.1f, 0, 26);
    if (a > 0 || b < 128) {
        const bool same = P->edge == E_SAME; const float K = same ? fk * 256 : 24 * 256, o = same ? fo * 256 : 0; const int wx = (int)((x0 + 64) * K - o), wz = (int)((z0 + 64 + g_slide) * K - o), sx = (int)(SX * K), sz = (int)(SZ * K); const int T = g_time; const int rp = P->edge == E_WATER || P->edge == E_LAVA;
        const uint8_t *ap = g_atlas + P->spr[0].y * 256 + P->spr[0].x; Tint N; tint(&N, P->spr);      /* picture 0 is always the ground outside, 64 x 64 */
        for (int x = 0; x < 128; x++) {
            if (x == a && b > a) { x = b; if (x >= 128) break; } if (hid[x] & 5) continue; uint32_t c;
            if (x >= ra && x < rb && y >= g_wbot[x]) c = (x < a ? a - x : x - b) < 2 ? rim : rimd; else if (P->edge == E_VOID) { c = sky_at(g_skyu[x], (P->hor << 8) + (int)(dy * P->skyv * 256 / cam.f)); }
            else if (P->edge == E_SAME) { const int u = wx + sx * x, v = wz + sz * x, X = u >> 8 & fm, Y = (v >> 8 & fm) << fs, X2 = (X + 1) & fm, Y2 = (((v >> 8) + 1) & fm) << fs; c = mixs(mixs(mixs(g_flx2[FT[Y + X]], g_flx2[FT[Y + X2]], FRAC(u & 255)), mixs(g_flx2[FT[Y2 + X]], g_flx2[FT[Y2 + X2]], FRAC(u & 255)), FRAC(v & 255)), g_panx[2], fz + 5); }
            else { int u = wx + sx * x, v = wz + sz * x; if (rp) { u += g_wave[v >> 8 & 63]; v += T * 9; } const uint8_t *q = ap + (v >> 8 & 63) * 256 + (u >> 8 & 63); c = tap(&N, q, FRAC(u & 255), FRAC(v & 255), 0);
                if (P->edge == E_WATER) { const int rr = ((q[0] & 3) - 1) * 64; c = mixs(c, refl_at(g_refu[x] + rr / 2, mv + rr * 2), gl + 5 > 27 ? 27 : gl + 5); } c = mixs(c, g_panx[2], fz); }
            fb[x] = FOLD(c);
        }
    }
    if (a >= b) return;
    /* the floor */
    const float K = fk * 65536; int sx = (int)(SX * K), sz = (int)(SZ * K), wx = (int)((x0 + 32) * K - fo * 65536) + sx * a, wz = (int)((z0 + 32) * K - fo * 65536) + sz * a; const uint32_t fl = P->edge == E_WATER ? (uint32_t)(g_flood * 26) : 0; const int T2 = g_time; const uint8_t *wp = g_atlas + P->spr[0].y * 256 + P->spr[0].x; Tint N; if (fl) tint(&N, P->spr);
    for (int x = a; x < b; x++, wx += sx, wz += sz) {
        if (hid[x] & 5) continue; const int X = wx >> 16 & fm, X2 = (X + 1) & fm, Y = (wz >> 16 & fm) << fs, Y2 = (((wz >> 16) + 1) & fm) << fs; const uint8_t t = FT[Y + X]; const uint32_t fx = FRAC(wx >> 8 & 255), fy = FRAC(wz >> 8 & 255);
        const uint8_t t2 = FT[Y + X2], t3 = FT[Y2 + X], t4 = FT[Y2 + X2]; uint32_t c = t == t2 && t3 == t4 && t == t3 ? g_flx2[t] : mixs(mixs(g_flx2[t], g_flx2[t2], fx), mixs(g_flx2[t3], g_flx2[t4], fx), fy); if (k->sh[yy][x]) c = scale32(c, t >= 32 ? 17 : 13);
        if (fl) { const int vv = ((wz >> 16) << lv) + (T2 >> 3), uu = ((wx >> 16) << lv) + (g_wave[vv & 63] >> 7); c = mixs(scale32(c, 32 - (fl >> 1)), N.c[wp[(vv & 63) * 256 + (uu & 63)] >> N.sh & N.m & 255], fl * 3 >> 2); const int gw = g_wave[(uu * 2 + (vv >> 1)) & 63] + g_wave[(vv * 3 - (T2 >> 2)) & 63]; if (gw > 420) c = addsat(c, scale32(0x07E0F81Fu, gw > 560 ? fl >> 1 : fl >> 2)); }      /* the sea comes over the floor */
        if (t >= 32 || fl) { const int rr = (t & 3) << 7; uint32_t m = refl_at(g_refu[x] + (rr >> 3), mv + rr); if (wet && k->mc[yy][x]) m = mixs(m, SPREAD(k->mc[yy][x]), 22); uint32_t w = t >= 32 ? (gl + 6 > 27 ? 27 : gl + 6) : 0; if (fl > w) w = fl; c = mixs(c, m, w); }
        else if (wet) { const uint32_t m = k->mc[yy][x] ? SPREAD(k->mc[yy][x]) : refl_at(g_refu[x], mv); c = mixs(c, m, gl >> 1); }
        fb[x] = FOLD(c);
    }
    if (g_extra) floor_extra(fb, y, a, b, x0, z0, SX, SZ, wall, hid);
}
/* turning wheels and sails; in flash, they are few */
static __attribute__((noinline)) void item_turned(const Work *k, const Vis *V, const Spr *s, Tint *N, uint16_t *fb, int top, int y0, int y1) {
    N->own[0] = 0; for (int y = y0; y < y1; y++) { const Row K = { fb + (y - top) * 128, HIDDEN(k) + (y - top) * 128, g_atlas + (s->y - 1) * 256 + s->x - 1, N->own, N->sh, V->a, 3, 0, 0, 0, 256 }; row_turn(&K, V->x0, V->x1, V->u0 + V->x0 * V->du - y * V->dv + 65536, V->v0 + V->x0 * V->dv + y * V->du + 65536, V->du, V->dv, (uint32_t)(s->w + 1) << 16, (uint32_t)(s->h + 1) << 16, V->how & H_ADD); }
}
static inline __attribute__((always_inline)) void row_up_(const Row *K, int x, const int x1, int32_t U, const int32_t dU, const uint32_t fy, const bool add, const bool part) {
    uint16_t *const f = K->f; const uint8_t *const hid = K->hid; const uint8_t *const R = K->q; uint32_t *const C = K->C; const uint32_t sh = K->sh, A = K->A, no = K->no; const int nx = K->nx;
    for (; x < x1; x++, U += dU) { if (hid[x] & no) continue; const uint8_t *q = R + (U >> 18); DOT(PAIR(q) >> sh & 0x0F0F, PAIR(q + nx) >> sh & 0x0F0F, g_warp[U >> 13 & 31], fy) }
}
static inline __attribute__((always_inline)) void row_col_(const Row *K, const Col *c, const int Y, int x, const int x1, const bool add, const bool part) {
    uint16_t *const f = K->f; const uint8_t *const hid = K->hid; uint32_t *const C = K->C; const uint32_t sh = K->sh, A = K->A; const int nx = K->nx, half = nx ? -128 : 0;
    for (; x < x1; x++, c++) { if (hid[x] & K->no || Y < c->top || Y >= c->bot) continue; const int v = K->vo + (((Y - c->top) * c->vst >> 4) + half) * K->vs; if (v >= K->H) continue; const uint32_t u = c->u; const uint8_t *q = K->q + (v >> 8) * 256 + (u >> 8); DOT(PAIR(q) >> sh & 0x0F0F, PAIR(q + nx) >> sh & 0x0F0F, FRAC(u & 255), FRAC(v & 255)) }
}
static HOT __attribute__((noinline)) void row_up(const Row *K, int x, int x1, int32_t U, int32_t dU, uint32_t fy) { row_up_(K, x, x1, U, dU, fy, false, false); }
static __attribute__((noinline)) void row_up_part(const Row *K, int x, int x1, int32_t U, int32_t dU, uint32_t fy) { row_up_(K, x, x1, U, dU, fy, false, true); }
static HOT __attribute__((noinline)) void row_up_add(const Row *K, int x, int x1, int32_t U, int32_t dU, uint32_t fy) { row_up_(K, x, x1, U, dU, fy, true, false); }
static HOT __attribute__((noinline)) void row_col(const Row *K, const Col *c, int Y, int x, int x1) { row_col_(K, c, Y, x, x1, false, false); }
static __attribute__((noinline)) void row_col_rare(const Row *K, const Col *c, int Y, int x, int x1, bool add) { row_col_(K, c, Y, x, x1, add, !add); }
static HOT void item_strip(Work *k, const Vis *V, uint16_t *fb, int top) {
    const Spr *s = &g_place->spr[V->spr]; const uint8_t *S = g_atlas + s->y * 256 + s->x; int y0 = V->y0 > top ? V->y0 : top, y1 = V->y1 + 1 < top + 8 ? V->y1 + 1 : top + 8; if (V->mir && y0 <= cam.hz) y0 = (int)cam.hz + 1; const int W = (s->w ? s->w : 256) << 18, add = V->how & H_ADD; Tint N; tint(&N, s);
    if (V->how & 128) { item_turned(k, V, s, &N, fb, top, y0, y1); return; }
    const Col *C = col_at(V->col); const int H = s->h << 8; Row K; K.C = N.own; K.sh = N.sh; K.A = V->a; K.no = V->mir ? 5 : 3; K.H = H; K.vo = V->mir ? H - 256 + (SMALL(C) ? 255 : 0) : 0; K.vs = V->mir ? -1 : 1; N.own[0] = 0; K.nx = SMALL(C) ? 0 : 256; const int half = K.nx ? -128 : 0;
    for (int y = y0; y < y1; y++) {
        const int Y = y * 16 + 8; K.f = fb + (y - top) * 128; K.hid = HIDDEN(k) + (y - top) * 128; K.q = S;
        if (!V->solid) { if (!add && V->a >= 32) row_col(&K, C, Y, V->x0, V->x1); else row_col_rare(&K, C, Y, V->x0, V->x1, add); continue; }
        if (Y < C->top || Y >= C->bot) continue; int v = K.vo + (((Y - C->top) * C->vst >> 4) + half) * K.vs; if (v >= H) continue; int32_t U = V->u0; if (V->shear) { const int up = V->how & 64 ? Y - C->top : C->bot - Y; int du = -V->shear * up / (C->bot - C->top); if (V->how & H_FLIP) du = -du; U += du * 1024; }
        int x = V->x0, x1 = V->x1; const int dU = V->du; while (x < x1 && (U < -(256 << 10) || U >= W)) { x++; U += dU; } int32_t E = U + dU * (x1 - 1 - x); while (x < x1 && (E < -(256 << 10) || E >= W)) { x1--; E -= dU; }
        K.q = S + (v >> 8) * 256; const uint32_t fy = FRAC(v & 255); if (add) row_up_add(&K, x, x1, U, dU, fy); else if (V->a >= 32) row_up(&K, x, x1, U, dU, fy); else row_up_part(&K, x, x1, U, dU, fy);
    }
}
/* dents, cracks, splinters: 1 dark, 2 light, 3 a hole; from the shared kit */
#include "kit.h"
static __attribute__((noinline)) void marks_strip(uint16_t *fb, int top) {
    const float tall = g_place->wallh; for (int n = 0; n < g_nmark; n++) { const Mark *M = &g_mark[n]; const uint8_t *T = kit_marks[M->kind]; const float is = 64 / M->s;
        for (int x = 0; x < 128; x++) { const float d = wall_diff(g_wmt[x], M->m); int u = (int)(d * is + 32); if (d * is < -32 || u > 63) continue; if (M->flip) u = 63 - u; const float per = g_wv[x] * tall / (g_place->wallp * 256.0f);      /* metres a row */
            for (int yy = 0; yy < 8; yy++) { const int y = top + yy; if (!BEHIND(x)) continue; const float h = tall - (y + .5f - g_wt16[x] * .0625f) * per; const int v = (int)((M->y - h) * is + 32); if (v < 0 || v > 63) continue; const int q = T[v * 16 + (u >> 2)] >> ((u & 3) * 2) & 3; if (!q) continue; uint16_t *f = fb + yy * 128 + x; const uint32_t e = SPREAD(*f); *f = FOLD(q == 1 ? scale32(e, 21) : q == 3 ? scale32(e, 11) : addsat(e, scale32(e, 16)) ); } } }
}
static HOT void wall_strip(uint16_t *fb, int top, const uint8_t *hid) {
    const Place *P = g_place; const int hh = P->wallp - 1; const bool key = P->wallkey; const uint32_t no = key ? 9 : 5;
    for (int yy = 0; yy < 8; yy++, fb += 128, hid += 128) { const int y = top + yy, Y = y * 16 + 8; if (y < g_wlo || y > g_whi) continue; for (int x = 0; x < 128; x++) {
        if ((hid[x] & no) != no - 1) continue; int v = (Y - g_wt16[x]) * g_wv[x] >> 4; if (v < 0) v = 0; if (v >= hh << 8) v = (hh << 8) - 1; const uint32_t u = g_wu[x]; const int X = u >> 8, X2 = (X + 1) & 127; const uint8_t *q = g_wall + (v >> 8) * 128; const uint32_t a = q[X], b = q[X2], c = q[128 + X], d = q[128 + X2]; uint32_t bg = 0; if (key) { if (!(a | b | c | d)) continue; bg = SPREAD(fb[x]); } else if (a == b && c == d && a == c) { uint32_t e = scale32(g_panx[a], g_wsh[x]); if (g_wadd[x]) e = addsat(e, g_wadd[x]); fb[x] = FOLD(e); continue; }
        const uint32_t fx = FRAC(u & 255), fy = FRAC(v & 255); const uint32_t s = g_wsh[x]; uint32_t A = g_panx[a], B = g_panx[b], C = g_panx[c], D = g_panx[d]; if (key) { if (!a) A = bg; if (!b) B = bg; if (!c) C = bg; if (!d) D = bg; } uint32_t e = mixs(mixs(A, B, fx), mixs(C, D, fx), fy); if (!key) e = scale32(e, s); if (g_wadd[x]) e = addsat(e, g_wadd[x]); fb[x] = FOLD(e); } }
}
static HOT void strip_scene(Work *k, uint16_t *fb, int top) {
    const Place *P = g_place; const int step = (int)(P->skyv * 256 / cam.f); const bool key = P->wallkey, wall = !key; uint8_t *hid = HIDDEN(k);
    if (top + 7 >= g_wlo) for (int yy = 0; yy < 8; yy++) { const int y = top + yy; uint8_t *h = hid + yy * 128; if (y > g_whi) { if (!key) for (int i = 0; i < 32; i++) ((uint32_t *)h)[i] |= 0x02020202; } else if (y >= g_wlo) for (int x = 0; x < 128; x++) if (y >= g_wtop[x]) h[x] |= key ? (y < g_wbot[x]) * 8 : y < g_wbot[x] ? 6 : 2; }      /* the wall covers too */
    for (int yy = 0; yy < 8; yy++) { const int y = top + yy; uint16_t *f = fb + yy * 128; if (y + .5f - cam.hz > .5f) { floor_row(k, f, y, yy); continue; } const int v = (P->hor << 8) + (int)((y + .5f - cam.hz) * step); sky_row(f, y, v, wall, hid + yy * 128); }
    for (int i = 0; i < g_nvis; i++) { const Vis *V = &g_vis[g_order[i]]; if (V->y1 >= top && V->y0 < top + 8) item_strip(k, V, fb, top); }
    wall_strip(fb, top, hid); if (g_nmark) marks_strip(fb, top);
    if (lk.dim < 32) for (int i = 0; i < 1024; i++) fb[i] = FOLD(scale32(SPREAD(fb[i]), lk.dim));
}
