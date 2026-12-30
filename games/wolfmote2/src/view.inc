/* The picture of the dungeon, drawn by the game itself: one ray a column finds the walls and doors, floor and ceiling are filled between them, then marks on floor
 * and walls, then figures and things from far to near. Every surface is lit from a map of the lamps' light (three points to a cell, worked out when a floor is made:
 * lamps do not shine through walls) and from what is burning at the moment: shots, fireballs, explosions.
 *   view_build()   once a frame, before drawing: rays, lights, list of figures.      view_band()  rows y0..y1 of the picture; both cores run it at once, so it only reads. */
#define FOC 91.40f                     /* 64 / tan 35 degrees: the original's field of view */
#define LM 3                           /* light points to a cell, each way */
#define LW (MAXW * LM)
#define LH (MAXH * LM)
static uint8_t *lmap; static uint16_t *ltmp;                      /* light of each point, r g b */
typedef struct { const uint8_t *t; const uint32_t *pal; float z; int16_t y0, y1; int32_t v, dv; uint8_t mask, lr, lg, lb; } Col;
static Col c_w[128], c_d[2][128]; static uint8_t c_nd[128];       /* walls; up to two half raised doors in front of them */
static int v_h = 113, v_hor = 56; static float cam_x, cam_z, cam_fx, cam_fz;
typedef struct { float x, z, r2, inv; uint8_t c[3]; } DLight; static DLight dl[10]; static int ndl;
static uint8_t fl_l[65][17][3];                                   /* light along each floor row, every 8 pixels */
static const Tx *tx_exit, *tx_silver, *tx_down, *tx_a, *tx_b, *tx_door, *tx_floor, *tx_ceil; static uint8_t amb[3] = { 120, 112, 104 };
typedef struct { float z; int16_t x0, x1; float sx, sy, k; const Fr *f; const uint32_t *pal; uint8_t kind, lr, lg, lb; float ax, az, bx, bz; } Spr;      /* kind 0 lit, 1 its light added, 2 flat on a wall, 3 mirrored */
#define MAXS 150
static Spr spr[MAXS]; static uint8_t sord[MAXS]; static int nspr;
typedef struct { float x, z, r; uint8_t kind, k, l[3]; int16_t y0, y1, x0, x1; float u0, uu, vv0, vv; } Dec;                                                /* marks on the floor: 0 shadow, 1 blood, 2 burn */
#define MAXD 90
static Dec dec[MAXD]; static int ndec;
static const int16_t BAY[4][4] = { { 600, 1080, 720, 1200 }, { 1320, 840, 1440, 960 }, { 780, 1260, 660, 1140 }, { 1500, 1020, 1380, 900 } };      /* rounds each colour up or down in turn, so that dim light does not fall in steps */
static inline uint16_t shade(uint32_t p, int r, int g, int b, int d) { return (uint16_t)((((p >> 16) * r + d) >> 11) << 11 | ((((p >> 8) & 255) * g + (d >> 1)) >> 10) << 5 | (((p & 255) * b + d) >> 11)); }

/* ---------------------------------------------------------------- light */
static void add_dl(float x, float z, float r, int cr, int cg, int cb) { if (ndl < 10) dl[ndl++] = (DLight){ x, z, r * r, 1 / (r * r), { (uint8_t)cr, (uint8_t)cg, (uint8_t)cb } }; }
static HOT(light_at) void light_at(float x, float z, float dist, int *o) {
    float gx = x * LM - .5f, gz = z * LM - .5f; if (gx < 0) gx = 0; if (gz < 0) gz = 0; if (gx > LW - 1.01f) gx = LW - 1.01f; if (gz > LH - 1.01f) gz = LH - 1.01f; int ix = (int)gx, iz = (int)gz, fx = (int)((gx - ix) * 64), fz = (int)((gz - iz) * 64); const uint8_t *p = lmap + (iz * LW + ix) * 3, *q = p + LW * 3; int a = (64 - fx) * (64 - fz), b = fx * (64 - fz), c = (64 - fx) * fz, d = fx * fz;
    int r = (p[0] * a + p[3] * b + q[0] * c + q[3] * d) >> 12, g = (p[1] * a + p[4] * b + q[1] * c + q[4] * d) >> 12, l = (p[2] * a + p[5] * b + q[2] * c + q[5] * d) >> 12;
    for (int i = 0; i < ndl; i++) { float dx = x - dl[i].x, dz = z - dl[i].z, e = dx * dx + dz * dz; if (e < dl[i].r2) { e = 1 - e * dl[i].inv; e *= e; r += (int)(dl[i].c[0] * e); g += (int)(dl[i].c[1] * e); l += (int)(dl[i].c[2] * e); } }
    int f = (int)(256 / (1 + dist * .045f)); r = r * f >> 8; g = g * f >> 8; l = l * f >> 8; o[0] = r > 248 ? 248 : r; o[1] = g > 248 ? 248 : g; o[2] = l > 248 ? 248 : l;
}
static int lit_clear(float x0, float z0, float x1, float z1) { float dx = x1 - x0, dz = z1 - z0; int n = (int)((fabsf(dx) + fabsf(dz)) * 5) + 1; float k = 1.f / n; for (int i = 1; i < n; i++) if (g_wall[(int)(z0 + dz * k * i)][(int)(x0 + dx * k * i)]) return 0; return 1; }
static void lamp(float x, float z, float R, float pr, float pg, float pb) {
    int x0 = (int)((x - R) * LM), x1 = (int)((x + R) * LM), z0 = (int)((z - R) * LM), z1 = (int)((z + R) * LM); if (x0 < 0) x0 = 0; if (z0 < 0) z0 = 0; if (x1 > MW * LM - 1) x1 = MW * LM - 1; if (z1 > MH * LM - 1) z1 = MH * LM - 1;
    for (int j = z0; j <= z1; j++) for (int i = x0; i <= x1; i++) { float sx = (i + .5f) / LM, sz = (j + .5f) / LM, dx = sx - x, dz = sz - z, d2 = dx * dx + dz * dz; if (d2 >= R * R || (g_wall[(int)sz][(int)sx] && g_wall[(int)sz][(int)sx] != 3)) continue; if (!lit_clear(x, z, sx, sz)) continue; float a = 1 - d2 / (R * R); a = a * a / (1 + .55f * d2) * 255; uint16_t *q = ltmp + (j * LW + i) * 3; q[0] += (uint16_t)(a * pr); q[1] += (uint16_t)(a * pg); q[2] += (uint16_t)(a * pb); }
}
static void bake_light(void) {
    for (int j = 0; j < LH; j++) for (int i = 0; i < LW; i++) for (int c = 0; c < 3; c++) ltmp[(j * LW + i) * 3 + c] = amb[c];
    for (int i = 0; i < g_nsc; i++) { Scenery *s = &g_sc[i]; float x = s->x, z = s->z;
        if (s->type == SC_LAMP) lamp(x, z, 5.5f, 1.15f, .95f, .58f); else if (s->type == SC_HANGLAMP) lamp(x, z, 5.8f, 1.15f, 1.02f, .74f); else if (s->type == SC_CANDLE) lamp(x, z, 5.0f, 1.15f, .84f, .44f);
        else if (s->type == SC_TORCH) { int cx = (int)x, cz = (int)z; lamp(x + (cx + .5f - x) * .5f, z + (cz + .5f - z) * .5f, 5.2f, 1.30f, .80f, .36f); } }
    if (g_exi >= 0) for (int k = 0; k < 4; k++) { static const int DX[4] = { 1, -1, 0, 0 }, DZ[4] = { 0, 0, 1, -1 }; int x = g_exi + DX[k], z = g_ezi + DZ[k]; if (x > 0 && z > 0 && x < MW && z < MH && !g_wall[z][x]) lamp(x + .5f - DX[k] * .3f, z + .5f - DZ[k] * .3f, 2.6f, .14f, .62f, .20f); }
    /* soften, open points only; walls take the light of the floor beside them; the floor is a little darker where it meets a wall */
    for (int j = 0; j < MH * LM; j++) for (int i = 0; i < MW * LM; i++) { uint8_t *o = lmap + (j * LW + i) * 3; int wl = g_wall[j / LM][i / LM], me = wl && wl != 3; int s[3] = { 0, 0, 0 }, n = 0, wn = 0;
        for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int x = i + a, z = j + b; if (x < 0 || z < 0 || x >= MW * LM || z >= MH * LM) continue; int w = g_wall[z / LM][x / LM]; if (w && w != 3) { wn++; continue; } int k = (a || b) ? 1 : 3; const uint16_t *q = ltmp + (z * LW + x) * 3; s[0] += q[0] * k; s[1] += q[1] * k; s[2] += q[2] * k; n += k; }
        for (int c = 0; c < 3; c++) { float v = n ? (float)s[c] / n : amb[c]; if (!me && wn) v *= 1 - .028f * wn; o[c] = (uint8_t)(252 * (1 - expf(-v * (1 / 116.f)))); } }
}

/* ---------------------------------------------------------------- rays */
static uint32_t cell_hash(int x, int z) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)z * 668265263u; h = (h ^ h >> 13) * 1274126177u; return h ^ h >> 16; }
static int door_axis(int x, int z) {      /* 1: you walk through it along z */
    int a = (g_wall[z][x > 0 ? x - 1 : 0] != 0) + (g_wall[z][x < MW - 1 ? x + 1 : x] != 0), b = (g_wall[z > 0 ? z - 1 : 0][x] != 0) + (g_wall[z < MH - 1 ? z + 1 : z][x] != 0); if (a != b) return a > b; a = (x > 0 && g_wall[z][x - 1] != 3 && g_wall[z][x - 1]) + (g_wall[z][x + 1] != 3 && g_wall[z][x + 1]); b = (z > 0 && g_wall[z - 1][x] != 3 && g_wall[z - 1][x]) + (g_wall[z + 1][x] != 3 && g_wall[z + 1][x]); return a >= b;
}
typedef struct { float t, u; const Tx *tx; uint8_t side, jamb, door, kind; int cx, cz; } Hit;      /* side: 0 a face looking along x, 1 along z; kind the g_wall number */
typedef struct { float t, u, open; const Tx *tx; uint8_t side; } DHit;
static HOT(cast_ray) int cast_ray(float ox, float oz, float dx, float dz, Hit *h, DHit *dh) {
    int cx = (int)ox, cz = (int)oz, sx = dx < 0 ? -1 : 1, sz = dz < 0 ? -1 : 1, side = 0, nd = 0; float ix = fabsf(dx) < 1e-6f ? 1e6f : fabsf(1 / dx), iz = fabsf(dz) < 1e-6f ? 1e6f : fabsf(1 / dz), tx = (dx < 0 ? ox - cx : cx + 1 - ox) * ix, tz = (dz < 0 ? oz - cz : cz + 1 - oz) * iz, t = 0; int pd = -1;
    h->tx = 0; h->jamb = h->door = 0;
    for (int n = 0; n < 64; n++) {
        if (tx < tz) { t = tx; tx += ix; cx += sx; side = 0; } else { t = tz; tz += iz; cz += sz; side = 1; }
        if (cx < 0 || cz < 0 || cx >= MW || cz >= MH) { h->t = t; h->u = 0; h->tx = tx_a; h->side = side; h->kind = 1; h->cx = cx; h->cz = cz; break; }
        int w = g_wall[cz][cx]; if (!w) { pd = -1; continue; }
        if (w == 3) { int id = g_doorid[cz][cx]; float op = id >= 0 ? g_dr[id].open : 0; int ax = door_axis(cx, cz); float td = ax ? (cz + .5f - oz) / (fabsf(dz) < 1e-6f ? 1e-6f : dz) : (cx + .5f - ox) / (fabsf(dx) < 1e-6f ? 1e-6f : dx), u = ax ? ox + dx * td - cx : oz + dz * td - cz; pd = id | ax << 8;
            if (td > 0 && u >= 0 && u < 1 && op < .985f) { const Tx *T = id >= 0 && g_dr[id].isexit ? tx_exit : id >= 0 && g_dr[id].issilver ? tx_silver : tx_door; if (op <= .002f) { h->t = td; h->u = u; h->tx = T; h->side = ax; h->door = 1; h->kind = 3; h->cx = cx; h->cz = cz; break; } if (nd < 2) dh[nd++] = (DHit){ td, u, op, T, (uint8_t)ax }; }
            continue; }
        if (w >= 4 && g_pw.active && g_pw.ix == cx && g_pw.iz == cz) { pd = -1; continue; }
        float u = side ? ox + dx * t : oz + dz * t; u -= floorf(u); if (side ? dz < 0 : dx > 0) u = 1 - u; h->t = t; h->u = u; h->side = side; h->kind = w; h->cx = cx; h->cz = cz; h->tx = w == 2 || w == 5 ? tx_b : tx_a;
        if (pd >= 0) { int id = pd & 255; if (id != 255 && g_dr[id].isexit && (pd >> 8) == side) h->tx = tx_down; else h->jamb = 1; }
        break;
    }
    if (g_pw.active) {      /* the secret wall on its way */
        float bx = g_pw.ix + g_pw.dx * g_pw.t, bz = g_pw.iz + g_pw.dz * g_pw.t, x0 = (bx - ox) / (fabsf(dx) < 1e-6f ? 1e-6f : dx), x1 = (bx + 1 - ox) / (fabsf(dx) < 1e-6f ? 1e-6f : dx), z0 = (bz - oz) / (fabsf(dz) < 1e-6f ? 1e-6f : dz), z1 = (bz + 1 - oz) / (fabsf(dz) < 1e-6f ? 1e-6f : dz), a = fminf(x0, x1), b = fminf(z0, z1), e = fminf(fmaxf(x0, x1), fmaxf(z0, z1)), s = fmaxf(a, b);
        if (s > 0 && s < e && s < h->t) { int sd = b > a; float u = sd ? ox + dx * s - bx : oz + dz * s - bz; if (sd ? dz < 0 : dx > 0) u = 1 - u; int w = g_wall[g_pw.iz][g_pw.ix]; h->t = s; h->u = u; h->side = sd; h->tx = w == 5 ? tx_b : tx_a; h->jamb = 0; h->door = 0; h->kind = w; h->cx = g_pw.ix; h->cz = g_pw.iz; int m = 0; for (int i = 0; i < nd; i++) if (dh[i].t < s) dh[m++] = dh[i]; nd = m; } }
    return nd;
}
static void set_col(Col *c, const Tx *tx, float t, float u, float lift, float wx, float wz, int side, int jamb) {
    float h = FOC / t; int m = h > 88 ? 0 : h > 44 ? 1 : 2, n = 128 >> m, uu = (int)(u * n); if (uu > n - 1) uu = n - 1; if (uu < 0) uu = 0; float top = v_hor - h * .5f - lift * h, bot = v_hor + h * .5f - lift * h, hi = v_hor - h * .5f; int y0 = (int)ceilf(hi - .5f), y1 = (int)ceilf(bot - .5f); if (y0 < 0) y0 = 0; if (y1 > v_h) y1 = v_h;
    c->t = tx->m[m] + uu * n; c->pal = tx->pal; c->z = t; c->y0 = (int16_t)y0; c->y1 = (int16_t)y1; c->dv = (int32_t)(n / h * 65536); c->v = (int32_t)((y0 + .5f - top) * (n / h) * 65536); c->mask = (uint8_t)(n - 1);
    int l[3]; light_at(wx, wz, t, l); int k = (side ? 256 : 214) * (jamb ? 180 : 256) >> 8; c->lr = (uint8_t)(l[0] * k >> 8); c->lg = (uint8_t)(l[1] * k >> 8); c->lb = (uint8_t)(l[2] * k >> 8);
}
static void build_rays(void) {
    for (int x = 0; x < 128; x++) {
        float k = (x + .5f - 64) * (1 / FOC), dx = cam_fx + cam_fz * k, dz = cam_fz - cam_fx * k; Hit h; DHit d[2]; int nd = cast_ray(cam_x, cam_z, dx, dz, &h, d); float t = h.t < .06f ? .06f : h.t, b = t - .07f > 0 ? t - .07f : 0;
        set_col(&c_w[x], h.tx, t, h.u, 0, cam_x + dx * b, cam_z + dz * b, h.side, h.jamb); c_nd[x] = (uint8_t)nd;
        for (int i = 0; i < nd; i++) { float q = d[i].t < .06f ? .06f : d[i].t, e = q - .07f > 0 ? q - .07f : 0; set_col(&c_d[i][x], d[i].tx, q, d[i].u, d[i].open, cam_x + dx * e, cam_z + dz * e, d[i].side, 0); }
    }
    int n = v_h - v_hor > v_hor ? v_h - v_hor : v_hor;
    for (int r = 0; r < n; r++) { float z = .5f * FOC / (r + .5f); for (int i = 0; i < 17; i++) { float k = (i * 8 - 64) * (1 / FOC); int l[3]; light_at(cam_x + (cam_fx + cam_fz * k) * z, cam_z + (cam_fz - cam_fx * k) * z, z, l); fl_l[r][i][0] = (uint8_t)l[0]; fl_l[r][i][1] = (uint8_t)l[1]; fl_l[r][i][2] = (uint8_t)l[2]; } }
}

/* ---------------------------------------------------------------- lists */
static inline int to_view(float x, float z, float *vx, float *vz) { float dx = x - cam_x, dz = z - cam_z; *vz = dx * cam_fx + dz * cam_fz; *vx = dx * cam_fz - dz * cam_fx; return *vz > .12f; }
/* a figure standing at x, z: y is the height of its cell's foot, wh the height of the whole cell */
static int figure;      /* 1 while enemies are listed: they must be seen in the darkest corner */
static Spr *put_sprite(const Sp *s, int f, float x, float y, float z, float wh, int kind, int glow) {
    float vx, vz; if (nspr >= MAXS || !to_view(x, z, &vx, &vz) || vz > 28) return 0; const Fr *q = &s->f[f]; float k = FOC / vz, px1 = wh * k / s->ch, sx = 64 + vx * k - s->cw * .5f * px1, sy = v_hor + (.5f - y - wh) * k; int mir = kind == 3; sx += (mir ? s->cw - q->x - q->w : q->x) * px1; sy += q->y * px1; if (sx > 128 || sx + q->w * px1 < 0) return 0;
    Spr *r = &spr[nspr++]; r->z = vz; r->sx = sx; r->sy = sy; r->k = px1; r->f = q; r->pal = s->pal; r->kind = (uint8_t)kind; int x0 = (int)ceilf(sx - .5f), x1 = (int)ceilf(sx + q->w * px1 - .5f); r->x0 = (int16_t)(x0 < 0 ? 0 : x0); r->x1 = (int16_t)(x1 > 128 ? 128 : x1);
    int l[3] = { 248, 248, 248 }; if (!glow) { light_at(x, z, vz, l); for (int i = 0; i < 3; i++) { l[i] = figure ? l[i] / 2 + 128 : l[i] * 9 / 8 + 14; if (l[i] < 96) l[i] = 96; if (l[i] > 248) l[i] = 248; } } r->lr = (uint8_t)l[0]; r->lg = (uint8_t)l[1]; r->lb = (uint8_t)l[2]; return r;
}
/* a picture flat on a wall, from a to b along the floor plan, its middle at height y */
static void put_flat(const Sp *s, float ax, float az, float bx, float bz, float y, float wh) {
    float x0, z0, x1, z1; if (nspr >= MAXS) return; int a = to_view(ax, az, &x0, &z0), b = to_view(bx, bz, &x1, &z1); if (!a && !b) return; int s0 = 0, s1 = 128; if (a && b) { float p = 64 + x0 * FOC / z0, q = 64 + x1 * FOC / z1; s0 = (int)floorf(fminf(p, q)); s1 = (int)ceilf(fmaxf(p, q)) + 1; if (s0 < 0) s0 = 0; if (s1 > 128) s1 = 128; if (s0 >= s1) return; }
    Spr *r = &spr[nspr++]; r->z = fmaxf(z0, z1); r->kind = 2; r->f = &s->f[0]; r->pal = s->pal; r->ax = x0; r->az = z0; r->bx = x1; r->bz = z1; r->sy = y + wh * .5f; r->k = wh; r->x0 = (int16_t)s0; r->x1 = (int16_t)s1; r->sx = s->ch; int l[3]; light_at((ax + bx) * .5f, (az + bz) * .5f, (z0 + z1) * .5f, l); r->lr = (uint8_t)l[0]; r->lg = (uint8_t)l[1]; r->lb = (uint8_t)l[2];
}
static void put_mark(int kind, float x, float z, float r, int k) {
    float vx, vz; to_view(x, z, &vx, &vz); if (ndec >= MAXD || vz < -r || vz > 18) return; float zn = vz - r < .3f ? .3f : vz - r, zf = vz + r; if (zf < .3f) return; int y0 = (int)(v_hor + .5f * FOC / zf), y1 = (int)(v_hor + .5f * FOC / zn) + 1; if (y1 > v_h) y1 = v_h; if (y0 >= y1) return; float s0 = 64 + (vx - r) * FOC / (vx - r < 0 ? zn : zf), s1 = 64 + (vx + r) * FOC / (vx + r > 0 ? zn : zf); if (s1 < 0 || s0 > 128) return;
    Dec *d = &dec[ndec++]; d->x = x; d->z = z; d->r = r; d->kind = (uint8_t)kind; d->k = (uint8_t)k; d->y0 = (int16_t)y0; d->y1 = (int16_t)y1; d->x0 = (int16_t)(s0 < 0 ? 0 : s0); d->x1 = (int16_t)(s1 > 128 ? 128 : s1 + 1); int l[3]; light_at(x, z, vz, l); for (int i = 0; i < 3; i++) d->l[i] = (uint8_t)l[i];
}
static void sort_sprites(void) { for (int i = 0; i < nspr; i++) { int j = i; float z = spr[i].z; while (j > 0 && spr[sord[j - 1]].z < z) { sord[j] = sord[j - 1]; j--; } sord[j] = (uint8_t)i; } }

/* ---------------------------------------------------------------- drawing */
static HOT(band_floor) void band_floor(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) {
        int up = y < v_hor, r = up ? v_hor - 1 - y : y - v_hor; float z = .5f * FOC / (r + .5f); const Tx *T = up ? tx_ceil : tx_floor; int bits = up ? 6 : 7; float step = z * (1 / FOC); int m = 0; { float s = step * (1 << bits); if (s > 2.6f) m = 2; else if (s > 1.3f) m = 1; } bits -= m; const uint8_t *t = T->m[m]; const uint32_t *pal = T->pal;
        float k = -63.5f * (1 / FOC); float wx = cam_x + (cam_fx + cam_fz * k) * z, wz = cam_z + (cam_fz - cam_fx * k) * z; int32_t u = (int32_t)(wx * 65536), v = (int32_t)(wz * 65536), du = (int32_t)(cam_fz * step * 65536), dv = (int32_t)(-cam_fx * step * 65536); const int sh = 16 - bits, ms = (1 << bits) - 1; uint16_t *o = fb + y * 128; const int16_t *by = BAY[y & 3];
        for (int i = 0; i < 16; i++) {
            const uint8_t *a = fl_l[r][i], *b = fl_l[r][i + 1]; int lr = a[0] << 8, lg = a[1] << 8, lb = a[2] << 8, dr = (b[0] - a[0]) * 32, dg = (b[1] - a[1]) * 32, db = (b[2] - a[2]) * 32; const Col *c = &c_w[i * 8];
            for (int x = 0; x < 8; x++, c++, o++) { if (y < c->y0 || y >= c->y1) *o = shade(pal[t[((v >> sh) & ms) << bits | ((u >> sh) & ms)]], lr >> 8, lg >> 8, lb >> 8, by[x & 3]); u += du; v += dv; lr += dr; lg += dg; lb += db; }
        }
    }
}
static HOT(band_col) void band_col(uint16_t *fb, int y0, int y1, const Col *c, int x) {
    int a = c->y0 > y0 ? c->y0 : y0, b = c->y1 < y1 ? c->y1 : y1; if (a >= b) return; const uint8_t *t = c->t; const uint32_t *pal = c->pal; int32_t v = c->v + c->dv * (a - c->y0), dv = c->dv; const int m = c->mask, lr = c->lr, lg = c->lg, lb = c->lb; uint16_t *o = fb + a * 128 + x; x &= 3;
    for (int y = a; y < b; y++, o += 128, v += dv) *o = shade(pal[t[(v >> 16) & m]], lr, lg, lb, BAY[y & 3][x]);
}
static HOT(band_marks) void band_marks(uint16_t *fb, int y0, int y1) {
    for (int i = 0; i < ndec; i++) { const Dec *d = &dec[i]; int a = d->y0 > y0 ? d->y0 : y0, b = d->y1 < y1 ? d->y1 : y1;
        for (int y = a; y < b; y++) { float z = .5f * FOC / (y - v_hor + .5f), s = z * (1 / FOC), k = (d->x0 + .5f - 64) * (1 / FOC), ir = 1 / d->r, u = (cam_x + (cam_fx + cam_fz * k) * z - d->x) * ir, v = (cam_z + (cam_fz - cam_fx * k) * z - d->z) * ir, du = cam_fz * s * ir, dv = -cam_fx * s * ir; uint16_t *o = fb + y * 128 + d->x0; const Col *c = &c_w[d->x0];
            for (int x = d->x0; x < d->x1; x++, o++, c++, u += du, v += dv) { float e = u * u + v * v; if (e >= 1 || y < c->y1) continue;
                if (d->kind == 1) { const Fr *f = &fx_pool.f[0]; int tu = (int)((u + 1) * 24) - f->x, tv = (int)((v + 1) * 24) - f->y; if (tu < 0 || tv < 0 || tu >= f->w || tv >= f->h) continue; int q = f->m[0][tu * f->h + tv]; if (q) *o = shade(fx_pool.pal[q], d->l[0], d->l[1], d->l[2], BAY[y & 3][x & 3]); continue; }
                e = (1 - e) * (d->kind ? 1 : 1 - e); int w = 32 - (int)(e * d->k); uint32_t p = *o; p = (p | p << 16) & 0x07E0F81F; p = (p * w >> 5) & 0x07E0F81F; *o = (uint16_t)(p | p >> 16); } } }
}
static inline uint16_t addc(uint16_t d, uint32_t p, int k) { int r = (d >> 11) + ((p >> 16) * k >> 11), g = (d >> 5 & 63) + ((p >> 8 & 255) * k >> 10), b = (d & 31) + ((p & 255) * k >> 11); return (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)); }
static HOT(band_sprite) void band_sprite(uint16_t *fb, int y0, int y1, const Spr *s) {
    const Fr *f = s->f; const uint32_t *pal = s->pal; const int lr = s->lr, lg = s->lg, lb = s->lb, kind = s->kind;
    for (int x = s->x0; x < s->x1; x++) { float z = s->z, sy, k; int u;
        if (kind == 2) { float c = (x + .5f - 64) * (1 / FOC), den = (s->ax - s->bx) - c * (s->az - s->bz); if (fabsf(den) < 1e-5f) continue; float q = (s->ax - c * s->az) / den; if (q < 0 || q >= 1) continue; z = s->az + q * (s->bz - s->az); if (z < .1f || z > c_w[x].z + .06f) continue; u = (int)(q * f->w); k = s->k * FOC / z / s->sx; sy = v_hor + (.5f - s->sy) * FOC / z + f->y * k; }
        else { if (z >= c_w[x].z) continue; k = s->k; sy = s->sy; u = (int)((x + .5f - s->sx) / k); if (kind == 3) u = f->w - 1 - u; }
        if (u < 0) u = 0; if (u >= f->w) u = f->w - 1; int m = k >= .8f || !f->m[1] ? 0 : k >= .4f || !f->m[2] ? 1 : 2; int h = f->h >> m; const uint8_t *t = f->m[m] + (u >> m) * h; int a = (int)ceilf(sy - .5f), b = (int)ceilf(sy + f->h * k - .5f); if (a < y0) a = y0; if (b > y1) b = y1;
        for (int i = 0; i < c_nd[x]; i++) if (c_d[i][x].z < z && c_d[i][x].y1 > a) a = c_d[i][x].y1;
        if (a >= b) continue; int32_t dv = (int32_t)(65536 / k) >> m, v = (int32_t)((a + .5f - sy) / k * 65536) >> m, lim = h << 16; uint16_t *o = fb + a * 128 + x;
        if (kind == 1) { for (int y = a; y < b; y++, o += 128, v += dv) { if (v >= lim) break; int q = t[v >> 16]; if (q) *o = addc(*o, pal[q], lr); } }
        else for (int y = a; y < b; y++, o += 128, v += dv) { if (v >= lim) break; int q = t[v >> 16]; if (q) *o = shade(pal[q], lr, lg, lb, BAY[y & 3][x & 3]); }
    }
}
static int v_dark;      /* 1: no picture of the dungeon this frame */
static void view_band(uint16_t *fb, int y0, int y1) {
    if (v_dark) { memset(fb + y0 * 128, 0, (y1 - y0) * 256); return; } if (y1 > v_h) y1 = v_h; if (y0 >= y1) return;
    band_floor(fb, y0, y1); for (int x = 0; x < 128; x++) band_col(fb, y0, y1, &c_w[x], x);
    band_marks(fb, y0, y1);
    for (int i = 1; i >= 0; i--) for (int x = 0; x < 128; x++) if (c_nd[x] > i) band_col(fb, y0, y1, &c_d[i][x], x);
    for (int i = 0; i < nspr; i++) band_sprite(fb, y0, y1, &spr[sord[i]]);
}
/* a small picture straight on the screen, corner at x, y */
static void pic(uint16_t *fb, const Sp *s, int f, int x, int y, int lr, int lg, int lb, int ymax) {
    const Fr *q = &s->f[f]; x += q->x; y += q->y; for (int i = 0; i < q->w; i++) { if ((unsigned)(x + i) >= 128) continue; const uint8_t *t = q->m[0] + i * q->h; for (int j = 0; j < q->h; j++) if (t[j] && y + j >= 0 && y + j < ymax) fb[(y + j) * 128 + x + i] = shade(s->pal[t[j]], lr, lg, lb, BAY[(y + j) & 3][(x + i) & 3]); }
}
static void pic_add(uint16_t *fb, const Sp *s, int f, int cx, int cy, float k, int lum, int ymax) {
    const Fr *q = &s->f[f]; int n = (int)(s->cw * k); float ik = 1 / k; for (int j = 0; j < n; j++) { int y = cy - n / 2 + j, v = (int)((j + .5f) * ik) - q->y; if (y < 0 || y >= ymax || v < 0 || v >= q->h) continue; for (int i = 0; i < n; i++) { int x = cx - n / 2 + i, u = (int)((i + .5f) * ik) - q->x; if ((unsigned)x >= 128 || u < 0 || u >= q->w) continue; int c = q->m[0][u * q->h + v]; if (c) fb[y * 128 + x] = addc(fb[y * 128 + x], s->pal[c], lum); } }
}
