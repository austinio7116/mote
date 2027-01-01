/* MotoKart 2: everything that stands on the ground: karts, trees, boards, item boxes, buildings, and the dust, sparks and flames. */
#define KART_LOOK 1.6f                                            /* how large a kart is drawn. Contact between karts was always worked out for this size (they push apart at 1.7 metres). */
#define NDECO 96
#define NSTART 6
typedef struct { Vec3 c, a, b; } Shade;
typedef struct { int16_t y, ya, yb; } TreeShade;                 /* only its heights are kept, in 256ths of a metre from the foot; the rest follows from the sun and the size of the tree */
static TreeShade s_treesh[NTREE]; static struct { Vec3 p; uint8_t f, big; } s_deco[NDECO]; static int s_ndeco;
typedef struct { Vec3 p; Mat3 b; float r, s; const MoteModel *m; uint16_t col; int8_t kind; } Thing;       /* a building or other large thing; r: how wide it is to a kart, 0 if it cannot be met */
enum { TH_PLAIN, TH_BOAT, TH_WHEEL, TH_STAND, TH_SPIN, TH_ORBIT, TH_ROLL, TH_PLOUGH, TH_TURN, TH_BOB, TH_PEEK, TH_HAND, TH_LAUNCH };
typedef struct { Vec3 p; float r; int16_t seg; } Ink; static Ink s_ink[5]; static int s_nink;      /* spilled ink: no grip on it */ 
#define NTHING 36
#define THM_(n) &n,
static const MoteModel *const THM[] = { THINGS_ALL(THM_) };
static const MoteModel *const MIRROR[][2] = { { &stilthut, &stilthut_m }, { &mosstree, &mosstree_m }, { &marshlamp, &marshlamp_m } };      /* how each looks in still water */
static Thing s_thing[NTHING]; static int s_nthing; static int s_haz0, s_haz1, s_crane = -1;
static int16_t cp_seg_cache[4], cp_seg_cache4[6];
static uint16_t *s_farpx; static MoteImage s_midimg, s_farimg[3];
/* six pictures for each kind of country: 0..11 in tree.png, 100.. in props.png. The first four grow beside the road, the last two stand on the edges of bridges. */
static const uint8_t PICS[19][6] = { { 0, 1, 2, 3, 0, 0 }, { 6, 7, 100, 100, 101, 102 }, { 4, 5, 6, 7, 0, 0 }, { 108, 108, 109, 109, 108, 108 }, { 8, 9, 10, 11, 0, 0 }, { 104, 105, 106, 107, 0, 0 }, { 110, 110, 111, 111, 0, 0 }, { 112, 112, 113, 112, 0, 0 }, { 114, 115, 115, 115, 0, 0 }, { 116, 117, 116, 117, 0, 0 }, { 118, 118, 119, 118, 0, 0 }, { 120, 121, 121, 121, 0, 0 }, { 122, 122, 123, 122, 0, 0 }, { 124, 125, 124, 125, 0, 0 }, { 126, 127, 126, 127, 0, 0 }, { 128, 128, 129, 128, 0, 0 }, { 108, 108, 109, 109, 108, 108 }, { 8, 9, 10, 11, 0, 0 }, { 128, 128, 129, 128, 0, 0 } };
static const uint8_t PHIGH[30] = { 27, 36, 48, 22, 58, 52, 38, 28, 36, 60, 26, 56, 30, 30, 60, 34, 34, 44, 34, 30, 90, 32, 58, 28, 52, 42, 64, 50, 30, 50 };      /* tenths of a metre */
#define PIC(f) PICS[g_map->props][f]
static const MoteImage *pic_img(int f) { return PIC(f) >= 100 ? &props_im[PIC(f) - 100] : &tree_im[PIC(f)]; }

/* ---- the height of the ground, as the karts ride it ---- */
static float ground_y(float x, float z, int seg) { float lat, pg, sy, w; Vec3 f, r; int i = track_query(v3(x, 0, z), seg, &lat, &pg, &sy, &f, &r, &w); float y = floor_y(x, z, i, lat, w, sy); return y; }
static void shade_make(Shade *s, Vec3 foot, float len, float wide, int seg) {     /* a shadow lying on the ground, away from the sun */
    float dx = -g_sun.x / g_sun.y, dz = -g_sun.z / g_sun.y, l = sqrtf(dx * dx + dz * dz); float cx = foot.x + dx * len * 0.34f, cz = foot.z + dz * len * 0.34f, ax = dx * len * 0.54f, az = dz * len * 0.54f, bx = -dz / l * wide, bz = dx / l * wide;
    float y = ground_y(cx, cz, seg), ya = ground_y(cx + ax, cz + az, seg), yb = ground_y(cx + bx, cz + bz, seg); if (fabsf(y - foot.y) > 1.2f) y = foot.y; if (fabsf(ya - y) > 1.5f) ya = y; if (fabsf(yb - y) > 1.5f) yb = y; s->c = v3(cx, y + 0.02f, cz); s->a = v3(ax, ya - y, az); s->b = v3(bx, yb - y, bz);
}
static float tree_wide(int f, float h) { const int k = PIC(f); return h * (k == 4 || k == 5 || k == 6 || k == 7 || k == 101 || k == 102 ? 0.13f : 0.24f); }
static void tree_shade(int n) { Shade s; shade_make(&s, tree[n].pos, tree[n].h, tree_wide(tree[n].f, tree[n].h), tree[n].seg); s_treesh[n].y = (int16_t)mote_clampf((s.c.y - tree[n].pos.y) * 256, -32000, 32000); s_treesh[n].ya = (int16_t)(s.a.y * 256); s_treesh[n].yb = (int16_t)(s.b.y * 256); }
static SMALL void tree_shadow(int n, float k) { const float dx = -g_sun.x / g_sun.y, dz = -g_sun.z / g_sun.y, l = sqrtf(dx * dx + dz * dz), h = tree[n].h, w = tree_wide(tree[n].f, h); const TreeShade *t = &s_treesh[n]; const Vec3 p = tree[n].pos; mote->scene_add_shadow_ex(v3(p.x + dx * h * .34f, p.y + t->y * (1 / 256.0f), p.z + dz * h * .34f), v3(dx * h * .54f, t->ya * (1 / 256.0f), dz * h * .54f), v3(-dz / l * w, t->yb * (1 / 256.0f), dx / l * w), k); }
static int open_water(Vec3 p) { return flatd(p, v3(26, 0, -16)) < 25 || flatd(p, v3(-36, 0, 6)) < 27; }      /* two places in the marsh where nothing grows, so that the houses are seen whole in the water */
static float road_dist(float x, float z, int *at) { float bd = 1e9f; for (int i = 0; i < g_nall; i++) { float dx = x - sg[i].c.x, dz = z - sg[i].c.z, d = sqrtf(dx * dx + dz * dz) - sg[i].w; if (d < bd) { bd = d; if (at) *at = i; } } return bd; }
static uint16_t haze565(uint16_t c, float k) { return lerp565(c, s_hzcol, k); }
static void far_trees(void) {                                     /* smaller pictures for distant trees, paler with the haze */
    if (!s_farpx) s_farpx = mote->alloc((18 * 28 * 6 + 9 * 14 * 6 * 3) * 2); if (!s_farpx) return; uint16_t *p = s_farpx;
    for (int lv = 0; lv < 4; lv++) {
        int n = lv ? 4 : 2, w = 36 / n, h = 56 / n; MoteImage *o = lv ? &s_farimg[lv - 1] : &s_midimg; memset(o, 0, sizeof *o); o->pixels = p; o->w = (uint16_t)(w * 6); o->h = (uint16_t)h; o->key = MOTE_KEY_MAGENTA; const float hz = lv == 0 ? 0.03f : lv == 1 ? 0.12f : lv == 2 ? 0.27f : 0.42f;
        for (int f = 0; f < 6; f++) { const MoteImage *im = pic_img(f); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int r = 0, g = 0, b = 0, q = 0; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { uint16_t c = mote_img_texel(im, x * n + i, y * n + j); if (c == im->key) continue; r += c >> 11; g += c >> 5 & 63; b += c & 31; q++; }
            uint16_t c = MOTE_KEY_MAGENTA; if (q * (PIC(f) >= 100 ? 3 : 2) >= n * n) { c = haze565((uint16_t)(r / q << 11 | g / q << 5 | b / q), fminf(.8f, hz * (g_map->haze / 0.0062f))); if (c == MOTE_KEY_MAGENTA) c ^= 1; } p[y * w * 6 + f * w + x] = c;
        } }
        p += w * 6 * h;
    }
}
static Thing *thing(const MoteModel *m, float x, float y, float z, float yaw, float s, float r, int kind) { if (s_nthing >= NTHING) return &s_thing[NTHING - 1]; Thing *t = &s_thing[s_nthing++]; t->m = m; t->p = v3(x, y, z); t->b = m3_identity(); m3_rotate_local(&t->b, 1, yaw); t->s = s; t->r = r; t->kind = (int8_t)kind; t->col = 0; return t; }
static int cp_seg(float u) { Vec3 a = main_at(u); int b = 0; float bd = 1e9f; for (int i = 0; i < g_ns; i++) { Vec3 d = v3_sub(sg[i].c, a); float q = v3_dot(d, d); if (q < bd) { bd = q; b = i; } } return b; }
static void tree_put(Vec3 p, int f, int seg) {
    if (n_tree >= NTREE) return; const int k = PIC(f); float h = k >= 100 ? PHIGH[k - 100] * 0.1f * (0.9f + frand() * 0.25f) : 4.4f + frand() * 2.8f; tree[n_tree].pos = p; tree[n_tree].f = (uint8_t)f; tree[n_tree].h = h; tree[n_tree].seg = (int16_t)seg; tree_shade(n_tree); n_tree++;
}
static int in_view(Vec3 p, float far, float r);
static int s_cat = -1;
static void puts_make(void) {                                      /* the things of the circuit's own list */
    for (int i = 0; i < g_map->nput; i++) { const Put *P = &g_map->put[i]; for (int k = 0; k < P->n; k++) {
        float x = P->x * .1f, z = P->z * .1f, y; Mat3 b = m3_identity();
        if (P->u >= 0) { const Seg *S = &sg[cp_seg((P->u + k * P->du) * .01f)]; const Vec3 R = v3_norm(v3(S->r.x, 0, S->r.z)); b.r[0] = R; b.r[2] = v3(-R.z, 0, R.x); Vec3 p = v3_add(S->c, v3_add(v3_scale(R, x), v3_scale(b.r[2], z))); x = p.x; z = p.z; y = P->y == -9999 ? ground_y(x, z, (int)(S - sg)) : S->c.y + P->y * .1f; } else y = P->y == -9999 ? terr_height(x, z) : P->y * .1f;
        m3_rotate_local(&b, 1, P->yaw * (TPI / 360)); Thing *t = thing(THM[P->m], x, y, z, 0, P->s * .025f, P->r * .1f, P->kind); t->b = b; t->col = P->col; if (P->m == TM_cat) s_cat = (int)(t - s_thing); } }
    s_nink = 0; for (int i = 0; i < 5; i++) if (g_map->ink[i].r) { Ink *k = &s_ink[s_nink++]; k->seg = (int16_t)cp_seg(g_map->ink[i].u * .01f); k->p = track_point(k->seg, g_map->ink[i].x * .1f); k->p.y += .03f; k->r = g_map->ink[i].r * .1f; }
}
/* ---- the city: blocks of buildings below and about the roofs, and the tram on its bridge ---- */
#define NBLOCK 60
#define TRAM_T 11.0f                                              /* how often it comes, seconds */
#define TRAM_V 24.0f
typedef struct { int16_t x, z; uint8_t hx, hz, h, l; } Block; static Block s_block[NBLOCK]; static int s_nblock; static Vec3 s_tram, s_tramd;
static void city_make(void) {
    s_nblock = 0; if (g_map->props != PR_ROOF) return; s_haz0 = cp_seg(4.45f); s_tram = sg[s_haz0].c; s_tramd = v3_norm(v3(sg[s_haz0].r.x, 0, sg[s_haz0].r.z));
    for (int gz = -5; gz <= 5; gz++) for (int gx = -6; gx <= 6; gx++) {
        const uint32_t q = hash2(gx + 9, gz + 9, 201); const float x = gx * 25.0f + (q & 7) - 3, z = gz * 25.0f + (q >> 3 & 7) - 3; float hx = 6.5f + (q >> 6 & 3), hz = 6.5f + (q >> 8 & 3), r = fmaxf(hx, hz) + 1; int at; const float d = road_dist(x, z, &at); if (d < r + 1.5f || fabsf((x - s_tram.x) * s_tramd.z - (z - s_tram.z) * s_tramd.x) < r + 4 || x * x + z * z < 14 * 14 || s_nblock >= NBLOCK) continue;
        const float near = sg[at].c.y; float h = d < 16 ? near - 9 + (q >> 10 & 15) * .55f : 12 + (q >> 10 & 31); if (fabsf(x) > 120 || fabsf(z) > 90) h += 8; Block *b = &s_block[s_nblock++]; b->x = (int16_t)x; b->z = (int16_t)z; b->hx = (uint8_t)hx; b->hz = (uint8_t)hz; b->h = (uint8_t)h; if (q >> 16 & 1 && h < near + 2) thing(&tank, x + 2, h, z - 1, (q >> 20 & 7) * .4f, 1.25f, 0, TH_PLAIN);
    }
}
static void city_draw(void) {
    for (int i = 0; i < s_nblock; i++) { const Block *b = &s_block[i]; const Vec3 c = v3(b->x, 0, b->z); if (!in_view(v3(c.x, b->h * .5f, c.z), 155, 13)) continue; box4(c, v3(b->hx, 0, 0), v3(0, 0, b->hz), 0, b->h, TX_WALL, 5.2f, -1); if (s_cp.y > b->h) { quad4(v3(c.x - b->hx, b->h, c.z - b->hz), v3(c.x + b->hx, b->h, c.z - b->hz), v3(c.x + b->hx, b->h, c.z + b->hz), v3(c.x - b->hx, b->h, c.z + b->hz), TX_LAND2, 64, 64, .92f, 0); } }
    const Seg *S = &sg[s_haz0]; const Vec3 D = s_tramd, A = v3(D.z, 0, -D.x); for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 5; k++) {      /* its bridge */
        const float a = e * (S->w + .3f + k * 19.0f), b = e * (S->w + .3f + (k + 1) * 19.0f); Vec3 p = v3_add(s_tram, v3_scale(D, (a + b) * .5f)); if (!in_view(p, 130, 12)) continue; box4(v3(p.x, 0, p.z), v3_scale(A, 1.7f), v3_scale(D, 9.5f), S->c.y - 1.3f, S->c.y - .06f, TX_ROAD2, 8, .8f); Vec3 q = v3_add(s_tram, v3_scale(D, b)); box4(v3(q.x, 0, q.z), v3_scale(A, .7f), v3_scale(D, .7f), 0, S->c.y - 1.3f, TX_WALL, 8, -1); }
}
static float tram_at(float t, int k) { t -= TRAM_T * floorf(t / TRAM_T); return -105 + t * TRAM_V - k * 9.4f; }
static SMALL void scene_make(void) {                                    /* what stands beside the road, once the road and land are made */
    uint32_t keep = g_eng_rng; g_eng_rng = 0xC0FFEEu + (uint32_t)g_map_sel * 7919u; n_tree = n_sign = s_nthing = 0; s_crane = s_cat = -1; const int tr = g_map->terr;
    for (int i = 3; i < g_nall && n_tree < NTREE * 5 / 8; i += 1) for (int e = 0; e < 2; e++) {
        const Seg *S = &sg[i]; const float sd = e ? 1 : -1, rc = S->reach[e] * 0.1f; if (S->kind == K_GAP || S->kind == K_TUNNEL || S->et[e] == E_NONE) continue; Vec3 p;
        if (S->kind == K_BRIDGE && g_map->props == PR_MARSH) { if ((i + e * 3) % 5 || S->c.y > 3) continue; const int fr = (int)(frand() * 4) & 3; p = track_point(i, sd * (S->w + (fr < 2 ? 1.8f : 6) + frand() * 7)); if (road_dist(p.x, p.z, 0) < 1.4f) continue; if (open_water(p)) continue; p.y = fmaxf(terr_height(p.x, p.z), g_map->sea) - .05f; tree_put(p, fr, i); continue; }      /* bulrushes and willows in the water by the boards */
        if (S->kind == K_BRIDGE) { if (!PIC(4) || i % 7 != 3 || S->et[e] != E_RAIL) continue; p = track_point(i, sd * (S->w + 0.55f)); tree_put(p, 4 + (i / 7 & 1), i); continue; }
        if ((i + e * 2) % 4) continue; if (S->et[e] == E_OPEN && rc > 4) { float off = S->w + 2.6f + frand() * fminf(rc - 3, 7.5f); p = track_point(i, sd * off); if (road_dist(p.x, p.z, 0) < 2.2f) continue; p.y = floor_y(p.x, p.z, i, sd * off, S->w, p.y); const int fr = (int)(frand() * 4) & 3; if (g_map->props == PR_MARSH) { p = track_point(i, sd * (S->w + (fr < 2 ? 2.8f : 6) + frand() * 6)); if (road_dist(p.x, p.z, 0) < 2.4f || open_water(p)) continue; p.y = fmaxf(terr_height(p.x, p.z), g_map->sea) - .05f; } else if (g_map->sea > -90 && p.y < g_map->sea + .2f) continue; tree_put(p, fr, i); }
        else if (S->et[e] == E_WALL && g_map->wall != WL_HOUSES && rc > 4 && S->eh[e] > 12) { float h = S->eh[e] * 0.2f; p = track_point(i, sd * (S->w + .8f + h * .1f + frand() * 3)); p.y = S->c.y + h - .1f; tree_put(p, (int)(frand() * 4) & 3, i); }
    }
    for (int tries = 0; tries < 1500 && n_tree < NTREE; tries++) {
        float x = (frand() * 2 - 1) * (TWORLD - 6), z = (frand() * 2 - 1) * (TWORLD - 6); int at = 0; float d = road_dist(x, z, &at); if (d < 12 || d > (tr == TR_CONE ? 70 : 52)) continue; float y = terr_height(x, z); if (g_map->sea > -90 && y < g_map->sea + .7f) continue; if (liquid_at(x, z) > y) continue; if (tr == TR_DEEP) continue; if (fabsf(terr_height(x + 2, z) - y) > 2 || fabsf(terr_height(x, z + 2) - y) > 2) continue; tree_put(v3(x, y - .1f, z), (int)(frand() * (g_map->props == PR_PIER ? 2 : 4)) & 3, at);
    }
    s_ndeco = 0; for (int tries = 0; tries < 700 && s_ndeco < NDECO; tries++) {
        int i = (int)(frand() * g_nall) % g_nall, e = frand() < 0.5f; const Seg *S = &sg[i]; if (S->kind != K_GROUND || S->et[e] != E_OPEN || S->reach[e] < 45) continue; float off = S->w + 1.3f + frand() * fminf(S->reach[e] * .1f - 2, 8.2f); Vec3 p = track_point(i, (e ? 1 : -1) * off); if (road_dist(p.x, p.z, 0) < 1.0f) continue; p.y = floor_y(p.x, p.z, i, (e ? 1 : -1) * off, S->w, p.y); if (g_map->sea > -90 && p.y < g_map->sea + .1f) continue;
        static const uint8_t DS[19] = { 0, 9, 3, 2, 6, 12, 0, 2, 2, 9, 0, 2, 2, 2, 2, 5, 2, 6, 5 }; int f = DS[g_map->props]; if (g_map->props == PR_DAM && land_kind(p.x, p.z) == TX_LAND2) f = frand() < .6f ? 1 : 0; s_deco[s_ndeco].p = p; s_deco[s_ndeco].f = (uint8_t)(f == 2 || f == 5 ? f == 5 ? 2 : 2 : f + (int)(frand() * 3) % 3); s_deco[s_ndeco].big = (uint8_t)(50 + frand() * 45); s_ndeco++;
    }
    for (int i = 2; i < g_nall && n_sign < NSIGN && !ARENA; i += 4) {        /* corner boards, on the outside of each bend */
        if (i >= g_ns || sg[i].kind == K_GAP || sg[i].kind == K_TUNNEL) continue; Vec3 f0 = sg[seg_go(i, -2, 0)].f, f1 = sg[seg_go(i, 2, 0)].f; float turn = f0.z * f1.x - f0.x * f1.z; if (fabsf(turn) < 0.30f) continue; int e = turn > 0 ? 0 : 1; int t = sg[i].et[e]; if (t == E_NONE) continue;
        float off = sg[i].kind == K_BRIDGE || t == E_DROP ? .5f : t == E_WALL ? -.3f : t == E_RAIL ? .6f : 2.4f; if (t == E_OPEN && sg[i].reach[e] < 30) continue; Vec3 p = track_point(i, (e ? 1 : -1) * (sg[i].w + off)); p.y += t == E_WALL ? 1.6f : .70f + (t == E_RAIL ? .5f : 0); sgn[n_sign].pos = p; sgn[n_sign].dir = turn > 0 ? 0 : 1; n_sign++;
    }
    if (g_map->props == PR_PIER) {
        s_crane = cp_seg(8.05f); { const Seg *S = &sg[s_crane]; Thing *t = thing(&crane, S->c.x, S->c.y, S->c.z, 0, 1, 0, TH_PLAIN); Vec3 R = v3_norm(v3(S->r.x, 0, S->r.z)); t->b.r[0] = R; t->b.r[2] = v3(-R.z, 0, R.x); }
        thing(&wheelbase, 64, 2.7f, -56, 1.0f, 1, 0, TH_WHEEL); thing(&beacon, 4, -.2f, -46, .5f, 1.25f, 7, TH_PLAIN); thing(&boat, -40, 0, 36, 1.3f, 1.5f, 0, TH_BOAT); thing(&boat, -8, 0, 34, -1.9f, 1.4f, 0, TH_BOAT); thing(&boat, 18, 0, 34, .4f, 1.4f, 0, TH_BOAT); thing(&boat, 74, 0, 10, 2.4f, 1.4f, 0, TH_BOAT); thing(&boat, -30, 0, -44, -.6f, 1.6f, 0, TH_BOAT); thing(&boat, 118, 0, -30, .2f, 1.7f, 0, TH_BOAT);
    }
    puts_make(); city_make();
    if (s_cat >= 0) s_haz0 = seg_go(cp_seg(7.35f), -3, 0);
    if (g_map->props == PR_FOREST) s_haz0 = cp_seg(8.0f); if (g_map->props == PR_SNOW) { s_haz0 = cp_seg(.9f); s_haz1 = cp_seg(2.9f); } if (g_map->props == PR_DESERT) { static const float U[4] = { 1.5f, 12.75f, 15.6f, 17.5f }; for (int k = 0; k < 4; k++) cp_seg_cache[k] = (int16_t)cp_seg(U[k]); }
    if (g_map->props == PR_LANTERN) s_haz0 = cp_seg(7.95f); if (g_map->props == PR_MARSH) s_haz0 = cp_seg(12.5f); if (g_map->props == PR_QUARRY) { s_haz0 = cp_seg(1.3f); s_haz1 = cp_seg(4.4f); } if (g_map->props == PR_REEF) { cp_seg_cache[0] = (int16_t)cp_seg(4.6f); cp_seg_cache[1] = (int16_t)cp_seg(9.45f); cp_seg_cache[2] = (int16_t)cp_seg(17.5f); }
    if (g_map->props == PR_DAM) { s_haz0 = cp_seg(5.05f); s_haz1 = cp_seg(8.75f); cp_seg_cache[0] = (int16_t)cp_seg(1.25f); cp_seg_cache[1] = (int16_t)cp_seg(2.55f); }
    if (g_map->props == PR_FARM) { static const float U[4] = { 3.75f, 4.5f, 5.3f, 17.35f }; for (int k = 0; k < 4; k++) cp_seg_cache[k] = (int16_t)cp_seg(U[k]); }
    if (g_map->props == PR_RIDGE) { static const float U[6] = { 3.4f, 5.4f, 7.2f, 11.4f, 13.5f, 16.6f }; for (int k = 0; k < 6; k++) cp_seg_cache4[k] = (int16_t)cp_seg(U[k]); }
    if (g_map->props == PR_GEAR) { static const float U[3] = { 2.1f, 9.0f, 16.3f }; for (int k = 0; k < 3; k++) cp_seg_cache[k] = (int16_t)cp_seg(U[k]); }
    if (g_map->props == PR_MOON) { s_haz0 = cp_seg(10.4f); s_haz1 = cp_seg(13.6f); }
    if (g_map->props == PR_EMBER) { s_haz0 = cp_seg(2.6f); s_haz1 = cp_seg(5.6f); for (int k = 0; k < 4; k++) cp_seg_cache[k] = (int16_t)cp_seg(8.7f + k * .85f); }
    { int best = -1, bs = 0; float bq = 0; for (int e = 3; e < 16; e++) for (int s = 0; s < 2; s++) { const Seg *S = &sg[e]; int t = S->et[s]; if (S->kind != K_GROUND || !(t == E_OPEN || (t == E_RAIL && g_map->props == PR_PIER)) || S->reach[s] < 100) continue; Vec3 p = track_point(e, (s ? 1 : -1) * (S->w + 11)), f = track_point(e, (s ? 1 : -1) * (S->w + 5)); float q = 200; for (int n = 0; n < n_tree; n++) { q = fminf(q, flatd(tree[n].pos, p)); q = fminf(q, flatd(tree[n].pos, f)); } q -= fabsf(e - 7) * .4f; if (best < 0 || q > bq) { bq = q; best = e; bs = s; } }        /* the stand, where nothing hides it; on a barge at the harbour */
      if (best >= 0 && !ARENA) { const Seg *S = &sg[best]; const float sd = bs ? 1 : -1; Vec3 p = track_point(best, sd * (S->w + (g_map->props == PR_PIER ? 7 : 11))), x = v3_norm(v3(S->r.x * -sd, 0, S->r.z * -sd)); Thing *t = thing(&stand, p.x, g_map->props == PR_PIER ? 1.6f : terr_height(p.x, p.z) - .2f, p.z, 0, 1.25f, g_map->props == PR_PIER ? 0 : 5.5f, TH_STAND); t->b.r[0] = x; t->b.r[1] = v3(0, 1, 0); t->b.r[2] = v3_cross(x, v3(0, 1, 0)); } }
    for (int n = 0; n < n_tree; n++) for (int h = 0; h < s_nthing; h++) if (s_thing[h].r > 0 && flatd(tree[n].pos, s_thing[h].p) < s_thing[h].r + 4) { tree[n] = tree[--n_tree]; s_treesh[n] = s_treesh[n_tree]; n--; break; }
    far_trees(); g_eng_rng = keep;
}
static int solid_at(int n, Vec3 *c, float *r) { if (n >= s_nthing || s_thing[n].r <= 0) return 0; *c = s_thing[n].p; *r = s_thing[n].r; return 1; }      /* circles a kart cannot drive into */
static void box_at(float x, float z, float yaw, float hx, float hz, float y0, float y1, int tex, float sc, float top) { float c = cosf(yaw), s = sinf(yaw); box4(v3(x, 0, z), v3(c * hx, 0, -s * hx), v3(s * hz, 0, c * hz), y0, y1, tex, sc, top); }
static void lava_fall(float a, float r0, float r1, float wide) {  /* lava running down the side of the volcano, over the land */
    const float *p = g_map->pool; float ca = cosf(a), sa = sinf(a); Vec3 l0 = { 0 }, l1 = { 0 }; const int N = 7; for (int k = 0; k <= N; k++) { float r = r0 + (r1 - r0) * k / N, w = wide * (1 + .5f * k / N) * (k == N ? .6f : 1), x = p[0] + ca * r, z = p[1] + sa * r; Vec3 q0 = v3(x - sa * w, terr_height(x - sa * w, z + ca * w) + .35f, z + ca * w), q1 = v3(x + sa * w, terr_height(x + sa * w, z - ca * w) + .35f, z - ca * w); if (k) { float v0 = r * 7 - (r1 - r0) / N * 7 - s_flow * 9, v1 = r * 7 - s_flow * 9; VV q[4] = { see(l0, 0, v0, 1), see(q0, 0, v1, 1), see(q1, 26, v1, 1), see(l1, 26, v0, 1) }; if (!off_side(q, 4)) quad_clip(q, TX_LIQ, 3); } l0 = q0; l1 = q1; }
}
static void dam_fall(int a, int b) {                              /* water let out through the face of the dam */
    for (int i = a; i < b; i++) { const Seg *A = &sg[i], *B = &sg[i + 1]; const float da = A->w + 1.3f, db = B->w + 1.3f; Vec3 p = v3_add(A->c, v3_scale(A->r, da)), q = v3_add(B->c, v3_scale(B->r, db)); if (!in_view(p, 150, 26)) continue; const float u0 = A->cum * 7, u1 = u0 + A->len * 7; float y[4] = { -9, -14, -20, -28 }, o[4] = { .1f, .7f, 2.2f, 5.0f };
        for (int k = 0; k < 3; k++) { const float v0 = -y[k] * 5 - s_flow * 26, v1 = -y[k + 1] * 5 - s_flow * 26; VV Q[4] = { see(v3_add(p, v3_add(v3_scale(A->r, o[k]), v3(0, y[k], 0))), u0, v0, 1), see(v3_add(p, v3_add(v3_scale(A->r, o[k + 1]), v3(0, y[k + 1], 0))), u0, v1, 1), see(v3_add(q, v3_add(v3_scale(B->r, o[k + 1]), v3(0, y[k + 1], 0))), u1, v1, 1), see(v3_add(q, v3_add(v3_scale(B->r, o[k]), v3(0, y[k], 0))), u1, v0, 1) }; if (!off_side(Q, 4)) quad_clip(Q, TX_ROAD2, 3); } }
}
static void banner(void) {                                        /* the start squares hung over the line, front and back, in the frame the model leaves open for them */
    static const struct { uint8_t props; float w, y, h, z; } BN[] = { { PR_PIER, 5.0f, 4.72f, 1.1f, .08f }, { PR_EMBER, 3.5f, 5.3f, 1.1f, .12f }, { PR_LIBRARY, 5.4f, 4.75f, 1.4f, .10f }, { PR_DAM, 5.6f, 4.6f, 1.3f, .10f }, { PR_ROOF, 6.4f, 5.0f, 1.6f, .12f }, { PR_FOREST, 5.2f, 5.4f, 1.44f, .12f }, { PR_DESERT, 5.2f, 5.58f, 1.44f, .12f }, { PR_SNOW, 5.3f, 5.28f, 1.44f, .12f }, { PR_LANTERN, 5.2f, 5.4f, 1.44f, .12f }, { PR_MARSH, 5.2f, 5.4f, 1.44f, .12f }, { PR_QUARRY, 5.2f, 5.4f, 1.44f, .12f }, { PR_REEF, 5.2f, 5.4f, 1.44f, .12f }, { PR_FARM, 5.2f, 5.4f, 1.44f, .12f }, { PR_RIDGE, 5.2f, 5.4f, 1.44f, .12f }, { PR_GEAR, 5.2f, 5.4f, 1.44f, .12f }, { PR_MOON, 5.2f, 5.4f, 1.44f, .12f }, { 255, 4.9f, 5.73f, .84f, .14f } };
    if (ARENA || !in_view(sg[0].c, 120, 8)) return; int k = 0; while (BN[k].props != g_map->props && BN[k].props != 255) k++; const Vec3 F = v3_norm(v3(sg[0].f.x, 0, sg[0].f.z)), R = v3(F.z, 0, -F.x); const float w = BN[k].w + .015f, y0 = BN[k].y - .165f, y1 = y0 + BN[k].h + .03f;
    for (int e = -1; e <= 1; e += 2) { Vec3 c = v3_add(sg[0].c, v3_scale(F, e * (BN[k].z - .04f))); if (v3_dot(v3_sub(s_cp, c), F) * e < 0) continue; const Vec3 a = v3_sub(c, v3_scale(R, w)), b = v3_add(c, v3_scale(R, w)); quad4(v3(a.x, c.y + y0, a.z), v3(a.x, c.y + y1, a.z), v3(b.x, c.y + y1, b.z), v3(b.x, c.y + y0, b.z), TX_START, 64, 16, .94f, 0); }
}
static void scene_decals(void) {                                  /* what lies flat on the land, painted after it */
    if (g_map->props != PR_LIBRARY) return; static const int8_t PP[5][4] = { { -14, -26, 24, 40 }, { 10, -10, -50, 38 }, { -34, -16, 80, 35 }, { 54, -4, 10, 38 }, { -92, -66, 15, 40 } };      /* sheets of paper on the desk */
    for (int i = 0; i < 5; i++) { const Vec3 c = v3(PP[i][0], g_map->pool[3] - .8f, PP[i][1]); if (!in_view(c, 90, 6)) continue; const float a = PP[i][2] * (TPI / 360), s = PP[i][3] * .025f; const Vec3 X = v3(cosf(a) * 2.6f * s, 0, -sinf(a) * 2.6f * s), Z = v3(sinf(a) * 3.6f * s, 0, cosf(a) * 3.6f * s); VV q[4] = { see(v3_sub(v3_sub(c, X), Z), 0, 0, 1), see(v3_add(v3_sub(c, X), Z), 0, 64, 1), see(v3_add(v3_add(c, X), Z), 128, 64, 1), see(v3_sub(v3_add(c, X), Z), 128, 0, 1) }; if (!off_side(q, 4)) quad_clip(q, TX_ROAD3, 9); }
}
static void scene_ground(void) {
    banner();
    if (g_map->props == PR_ROOF) city_draw();
    if (g_map->props == PR_DAM) { const int a = cp_seg_cache[0], b = cp_seg_cache[1]; dam_fall(a, a + 5); dam_fall(b, b + 5); }                                  /* flat-sided things painted with the ground's surfaces */
    if (g_map->props == PR_PIER) { box_at(64, -56, 1.0f, 8, 5, -2, 2.7f, TX_WALL, 8, .95f); for (int k = 0; k < s_nthing; k++) if (s_thing[k].kind == TH_STAND) { Thing *t = &s_thing[k]; Vec3 c = v3_add(t->p, v3_scale(t->b.r[0], -1.6f)); box4(c, v3_scale(t->b.r[0], 3.4f), v3_scale(t->b.r[2], 6.6f), -1, 1.6f, TX_RAIL, 8, .9f); } }
    if (g_map->props == PR_EMBER) { lava_fall(3.75f, 44, 58, 2.6f); lava_fall(.35f, 40, 31, 1.8f); lava_fall(-.55f, 40, 31, 2.2f); }
}

/* ---- what moves about the circuit and can hit a kart: worked out from the clock alone, so two linked players see the same ---- */
typedef struct { Vec3 p; float r, a; int on; } Haz;
#define MILL_W .55f                                               /* how fast the sails turn */
#define PAW_T 4.4f
#define PAW_YAW -.80f                                              /* its toes point a little toward whoever comes along the road */
#define PI_ 3.14159265f
#define ROCKET_T 26.0f                                             /* the rocket on Moon Yard: stands, takes off, comes down again */
static float rocket_up(float t) { float q = t / ROCKET_T + .135f; q -= floorf(q); const float a = sstep(.50f, .72f, q) * (1 - sstep(.80f, 1.0f, q)); return a * a * 90; }
#define BOLT_T 4.6f
#define COG_W  .32f                                                /* how fast the cogs in the road turn, radians a second */
#define PEND_T 4.4f
#define FROG_T 2.1f                                                /* one hop and one rest */
static void shuttle(float q, float lane, Haz *h) {                /* against the way of the race on one side from s_haz1 to s_haz0, turns, and back on the other */
    const int len = s_haz1 - s_haz0; q -= floorf(q); const int back = q > .5f; const float s = back ? (q - .5f) * 2 * len : len - q * 2 * len; int i = (int)s; const float f = s - i; if (i >= len) i = len - 1; const Seg *S = &sg[s_haz0 + i], *N = &sg[S->next]; const float e = fminf(s, len - s), side = sstep(0, 3, e) * (back ? 1 : -1);
    h->p = v3_add(v3_lerp(S->c, N->c, f), v3_scale(S->r, lane * side)); h->p.y += .1f; h->a = atan2f(S->f.x, S->f.z) + (back ? 0 : PI_) + (1 - fabsf(side)) * PI_ * .5f * (s < len / 2 ? -1 : 1) * (back ? 1 : -1); h->on = 1;
}
static SMALL int hazard(int n, float t, Haz *h) {
    if (g_map->props == PR_PIER && s_crane >= 0) { if (n) return 0; const Seg *S = &sg[s_crane]; float th = .60f * sinf(t * 1.25f); Vec3 R = v3_norm(v3(S->r.x, 0, S->r.z)); h->a = th; h->p = v3_add(S->c, v3_add(v3_scale(R, 8.8f * sinf(th)), v3(0, 9.9f - 8.8f * cosf(th), 0))); h->r = 1.75f; h->on = h->p.y - S->c.y < 2.4f; return 1; }
    if (g_map->props == PR_EMBER) {
        if (n < 3) { const int len = s_haz1 - s_haz0; float s = t * 3.4f + n * len / 3.0f; int lap = (int)(s / len); s -= lap * len; float f = len - s; int i = s_haz0 + (int)f; f -= (int)f; const Seg *S = &sg[i], *N = &sg[S->next]; float lat = 2.7f * sinf(s * .13f + n * 2.1f + lap); if (s > len - 6) lat += (s - len + 6) * 1.9f; Vec3 p = v3_add(v3_lerp(S->c, N->c, f), v3_scale(S->r, lat)); float over = lat - S->w; if (over > 0) p.y -= over * over * .8f; p.y += 1.0f; if (s < 3) p.y += (3 - s) * (3 - s) * 1.6f; h->p = p; h->r = 1.55f; h->a = s * 2; h->on = 1; return 1; }
        if (n < 7) { int k = n - 3, i = cp_seg_cache[k]; const Seg *S = &sg[i]; float q = t * .30f + k * .27f; q -= floorf(q); h->p = track_point(i, (k & 1 ? 1 : -1) * S->w * .55f); h->r = 1.5f; h->a = q; h->on = q > .30f && q < .56f; return 1; }
    }
    if (g_map->props == PR_FOREST) {                              /* the four sails of the mill, each its last few metres, when it hangs low before the arch */
        if (n > 3) return 0; const Seg *S = &sg[s_haz0]; const Vec3 F = v3_norm(v3(S->f.x, 0, S->f.z)), R = v3(F.z, 0, -F.x); const float a = MILL_W * t + n * TPI / 4, L = 13.7f; h->p = v3_add(v3_add(S->c, v3_scale(F, -4.8f)), v3_add(v3_scale(R, L * sinf(a)), v3(0, 16.0f - L * cosf(a), 0))); h->r = 1.25f; h->a = a; h->on = cosf(a) > .9f; return 1; }
    if (g_map->props == PR_DESERT && n < 4) {                     /* whirlwinds: they wander across the road and die down again */
        const Seg *S = &sg[cp_seg_cache[n]]; float q = t / 7.5f + n * .31f; q -= floorf(q); h->p = track_point(cp_seg_cache[n], (S->w + 4) * sinf(q * TPI + n)); h->p.y += .3f; h->r = 1.35f; h->a = mote_clampf(fminf(q, .86f - q) * 9, 0, 1); h->on = h->a > .6f; return 1; }
    if (g_map->props == PR_SNOW) { if (n) return 0; shuttle(t * 2.2f / (2 * (s_haz1 - s_haz0)), 2.5f, h); h->r = 2.3f; return 1; }      /* the groomer */
    if (g_map->props == PR_FARM && n < 4) {                       /* round bales rolling over the hill road, from the field above to the one below */
        const Seg *S = &sg[cp_seg_cache[n]]; float q = t / 6.2f + n * .29f; q -= floorf(q); const float w = S->w + 9, x = w * (1 - q * 2.4f), sd = n == 1 ? -1 : 1; h->p = track_point(cp_seg_cache[n], sd * x); if (fabsf(x) > S->w + 1) h->p.y += (terr_height(h->p.x, h->p.z) - h->p.y) * mote_clampf((fabsf(x) - S->w - 1) / 3, 0, 1); h->p.y += 1.42f + .5f * fabsf(sinf(q * 21)) * (1 - q); h->r = 1.7f; h->a = q * 2.4f * w / 1.42f; h->on = q < .82f; return 1; }
    if (g_map->props == PR_RIDGE && n < 6) {                      /* lightning: a ring lights up on the road, draws together, and there it strikes */
        float q = t / BOLT_T + n * .37f; const int lap = (int)floorf(q); q -= lap; h->p = track_point(cp_seg_cache4[n], ((int)((lap * 7 + n * 5) % 3) - 1) * sg[cp_seg_cache4[n]].w * .52f); h->r = 1.7f; h->a = q; h->on = q > .50f && q < .60f; return 1; }
    if (g_map->props == PR_MOON && n < 2) { shuttle(t * 2.4f / (2 * (s_haz1 - s_haz0)) + n * .5f, 2.7f, h); h->r = 2.2f; return 1; }      /* two rovers on the way round the far side */
    if (g_map->props == PR_GEAR && n < 3) {                       /* pendulums over the road: they swing right across it */
        const int i = cp_seg_cache[n]; const Seg *S = &sg[i]; h->a = .50f * sinf(t * TPI / PEND_T + n * 2.1f); h->p = track_point(i, sinf(h->a) * 16.4f); h->p.y = S->c.y + .6f + 16.4f * (1 - cosf(h->a)); h->r = 1.9f; h->on = 1; return 1; }
    if (g_map->props == PR_QUARRY && n < 2) { shuttle(t * 2.5f / (2 * (s_haz1 - s_haz0)) + n * .5f, 2.9f, h); h->r = 2.2f; return 1; }      /* two dumper trucks on the terraces */
    if (g_map->props == PR_LANTERN && n < 4) {                    /* the paper dragon dances in a ring over the market square: its head and three lengths of body */
        const Seg *S = &sg[s_haz0]; const Vec3 F = v3_norm(v3(S->f.x, 0, S->f.z)), R = v3(F.z, 0, -F.x); const float a = t * .62f - n * .40f, x = 7.6f * cosf(a), z = 4.6f * sinf(a); h->p = v3_add(S->c, v3_add(v3_scale(R, x), v3_scale(F, z))); h->p.y += .16f * fabsf(sinf(t * 5 + n * 1.3f)); const Vec3 d = v3_add(v3_scale(R, -7.6f * sinf(a)), v3_scale(F, 4.6f * cosf(a))); h->a = atan2f(d.x, d.z) + .22f * sinf(t * 3 - n * 1.1f); h->r = 1.35f; h->on = 1; return 1; }
    if (g_map->props == PR_MARSH) {                               /* the giant frog: from one side to the middle of the road, sits, to the other side, and back */
        if (n) return 0; const Seg *S = &sg[s_haz0]; const float w = S->w + 2.6f, L[5] = { -w, .5f, w, -.5f, -w }, q = t / FROG_T; const int k = (int)q & 3; const float f = q - (int)q, u = sstep(.66f, 1, f), v = mote_clampf((f - .66f) / .34f, 0, 1), x = L[k] + (L[k + 1] - L[k]) * u; h->p = track_point(s_haz0, x); h->p.y += 3.6f * 4 * v * (1 - v);
        const float y0 = atan2f(-S->f.x, -S->f.z), to = (k < 2 ? 1 : -1) * -PI_ * .42f * (sstep(.42f, .58f, f)); h->a = y0 + to;      /* it looks at whoever comes, and turns to the side before it leaps */ h->r = 1.9f; h->on = h->p.y - S->c.y < 1.7f; return 1; }
    if (g_map->props == PR_REEF && n < 3) { const int i = cp_seg_cache[n]; const Seg *S = &sg[i]; h->p = track_point(i, (S->w + 2.4f) * sinf(t * .55f + n * 2.1f)); h->a = atan2f(-S->f.x, -S->f.z); h->r = 1.7f; h->on = 1; return 1; }      /* crabs, walking to their side across the road */
    if (g_map->props == PR_LIBRARY && s_cat >= 0) {               /* the cat's paw: it lifts, waits a moment, slaps down and drags back */
        if (n) return 0; const Seg *S = &sg[s_haz0]; float q = t / PAW_T; q -= floorf(q); const float w = S->w; float x, y;
        if (q < .30f) { x = w + 2.6f; y = .3f; } else if (q < .50f) { float f = sstep(.30f, .42f, q); x = w + 2.6f - f * (w + 2.0f); y = .3f + 3.2f * f; } else if (q < .54f) { float f = (q - .50f) / .04f; x = .6f - f * .8f; y = 3.5f * (1 - f * f); } else { float f = sstep(.64f, .98f, q); x = -.2f + f * (w + 2.8f); y = .3f * f; }
        h->p = v3_add(track_point(s_haz0, x), v3(0, y, 0)); h->a = q; h->r = 1.7f; h->on = q > .50f && q < .86f && y < 1.6f; return 1; }
    if (g_map->props == PR_ROOF && n < 6) { const float a = tram_at(t, n >> 1) + (n & 1 ? 2.3f : -2.3f); h->p = v3_add(s_tram, v3_scale(s_tramd, a)); h->p.y += .9f; h->r = 2.3f; h->a = 0; h->on = fabsf(a) < sg[s_haz0].w + 3; return 1; }      /* the tram: three cars, two circles each */
    if (g_map->props == PR_DAM && n < 4) {                        /* logs on the spillway, slower than the karts; each goes over the lip and another follows */
        const int len = s_haz1 - s_haz0; float s = t * 3.1f + n * len / 4.0f; const int lap = (int)(s / len); s -= lap * len; int i = s_haz0 + (int)s; const float f = s - (int)s; const Seg *S = &sg[i], *N = &sg[S->next]; const float lat = 3.4f * sinf(n * 2.3f + lap * 1.7f + s * .05f);
        h->p = v3_add(v3_lerp(S->c, N->c, f), v3_scale(S->r, lat)); h->p.y += .28f + .07f * sinf(t * 3 + n); if (s < 4) h->p.y -= (4 - s) * .35f; h->r = 1.5f; h->a = .35f * sinf(t * .7f + n * 2 + lap); h->on = s > 3; return 1; }
    return 0;
}
static SMALL void hazards_draw(void) {
    Haz h; for (int n = 0; n < 8 && hazard(n, g_racetime, &h); n++) {
        if (!in_view(h.p, 120, 4)) continue;
        if (g_map->props == PR_PIER) { const Seg *S = &sg[s_crane]; Mat3 b = s_thing[0].b; m3_rotate_local(&b, 2, h.a); mote_model_draw_ex(mote, &load, h.p, b, 1); Vec3 top = v3(S->c.x, S->c.y + 9.7f, S->c.z), hook = v3_add(h.p, v3_scale(b.r[1], 2.7f)); for (int e = -1; e <= 1; e += 2) { Vec3 o = v3_scale(b.r[2], e * .18f); mote->scene_add_line(v3_add(top, o), v3_add(hook, o), MOTE_RGB565(52, 58, 76)); } float up = h.p.y - S->c.y - .9f; Vec3 g = h.p; g.y = S->c.y + .04f; float lat = v3_dot(v3_sub(g, S->c), S->r); if (fabsf(lat) < S->w) mote->scene_add_shadow_ex(g, v3_scale(b.r[0], 1.7f), v3_scale(b.r[2], 1.2f), .55f - up * .08f); }
        else if (g_map->props == PR_FOREST) { if (n) continue; const Seg *S = &sg[s_haz0]; Mat3 b; b.r[2] = v3_norm(v3(S->f.x, 0, S->f.z)); b.r[1] = v3(0, 1, 0); b.r[0] = v3_cross(b.r[1], b.r[2]); Vec3 p = v3_add(S->c, v3_scale(b.r[2], -4.8f)); p.y += 16.0f; m3_rotate_local(&b, 2, h.a); mote_model_draw_ex(mote, &sails, p, b, 1.12f); }
        else if (g_map->props == PR_DESERT) { if (h.a <= 0) continue; Vec3 g = h.p; g.y -= .25f; mote->scene_add_shadow(g, 1.3f * h.a, .4f * h.a); for (int k = 0; k < 9; k++) { const float a = g_racetime * 9 + k * 1.9f, r = .25f + k * .13f, y = k * .62f; const Vec3 p = v3_add(h.p, v3(cosf(a) * r, y * h.a, sinf(a) * r)); mote->scene_add_billboard(p, &fx_im[k > 5 ? 1 : 0], 0, 14, 14, 14, (.8f + k * .2f) * h.a, MOTE_BLEND_NONE); } }
        else if (g_map->props == PR_FARM) { if (!h.on) continue; const Seg *S = &sg[cp_seg_cache[n]]; const float q = h.a * 1.42f / (S->w + 9) / 2.4f, k = 1.05f * fminf(1, fminf(q * 14, (.82f - q) * 14)); Mat3 b; b.r[2] = v3_scale(v3_norm(v3(S->r.x, 0, S->r.z)), n == 1 ? 1 : -1); b.r[1] = v3(0, 1, 0); b.r[0] = v3_cross(b.r[1], b.r[2]); m3_rotate_local(&b, 0, h.a); Vec3 g = track_point(cp_seg_cache[n], v3_dot(v3_sub(h.p, S->c), S->r)); if (fabsf(v3_dot(v3_sub(h.p, S->c), S->r)) < S->w) { g.y += .04f; mote->scene_add_shadow(g, 1.4f * k, .5f); } if (flatd(h.p, s_cp) > 2.6f) mote_model_draw_ex(mote, &bale, h.p, b, k); }
        else if (g_map->props == PR_MOON) { Mat3 b = m3_identity(); m3_rotate_local(&b, 1, h.a); Vec3 g = h.p; g.y += .02f; mote->scene_add_shadow(g, 2.3f, .5f); if (flatd(h.p, s_cp) > 3) mote_model_draw_ex(mote, &rover, h.p, b, .95f); }
        else if (g_map->props == PR_GEAR) { const Seg *S = &sg[cp_seg_cache[n]]; Mat3 b; b.r[2] = v3_norm(v3(S->f.x, 0, S->f.z)); b.r[1] = v3(0, 1, 0); b.r[0] = v3_cross(b.r[1], b.r[2]); m3_rotate_local(&b, 2, h.a); if (flatd(h.p, s_cp) > 3.2f) mote_model_draw_ex(mote, &pendulum, v3(S->c.x, S->c.y + 18.9f, S->c.z), b, 1); if (fabsf(sinf(h.a) * 16.4f) < S->w - 1) { Vec3 g = track_point(cp_seg_cache[n], sinf(h.a) * 16.4f); g.y += .05f; mote->scene_add_shadow(g, 2.0f, .55f); } }
        else if (g_map->props == PR_RIDGE) { const float q = h.a; if (q < .12f || q > .66f) continue; const Seg *S = &sg[cp_seg_cache4[n]]; Mat3 b; b.r[0] = S->r; b.r[2] = S->f; b.r[1] = v3_cross(b.r[2], b.r[0]); m3_rotate_local(&b, 1, g_racetime * 1.6f); Vec3 g = h.p; g.y += .10f;
            if (q < .50f) { const uint16_t c1 = lerp565(MOTE_RGB565(255, 190, 40), MOTE_RGB565(255, 255, 240), sstep(.2f, .5f, q)), c[2] = { c1, c1 }; mote_model_draw_palette(mote, &strikemark, g, b, 1.2f + 2.4f * (1 - sstep(.12f, .48f, q)), c, 2); m3_rotate_local(&b, 1, 1.5f); g.y += .02f; mote_model_draw_palette(mote, &strikemark, g, b, 1.1f, c, 2); }
            else if (q < .58f) { Vec3 d = v3_sub(s_cp, h.p); Mat3 z = m3_identity(); m3_rotate_local(&z, 1, atan2f(d.x, d.z) + ((int)(q * 60) & 1 ? 3.1f : 0)); mote_model_draw_ex(mote, &bolt, h.p, z, 1); mote->scene_add_shadow(g, 1.6f, .7f); }
            else mote->scene_add_shadow(g, 1.5f, .6f * (.66f - q) / .08f); }
        else if (g_map->props == PR_SNOW) { Mat3 b = m3_identity(); m3_rotate_local(&b, 1, h.a); mote_model_draw_ex(mote, &groomer, h.p, b, 1.12f); Vec3 g = h.p; g.y += .02f; mote->scene_add_shadow_ex(g, v3_scale(b.r[0], 2.4f), v3_scale(b.r[2], 3.0f), .5f); }
        else if (g_map->props == PR_QUARRY || g_map->props == PR_LANTERN || g_map->props == PR_MARSH || g_map->props == PR_REEF) {
            const int pr = g_map->props; Mat3 b = m3_identity(); m3_rotate_local(&b, 1, h.a); float d2; const int i = track_near(h.p, pr == PR_QUARRY || pr == PR_LANTERN || pr == PR_MARSH ? s_haz0 : cp_seg_cache[n], &d2); (void)d2; const Seg *S = &sg[i]; if (pr == PR_QUARRY) m3_rotate_local(&b, 0, -asinf(mote_clampf(S->f.y, -.4f, .4f)) * cosf(h.a - atan2f(S->f.x, S->f.z)));      /* it follows the slope */
            if (flatd(h.p, s_cp) < (pr == PR_QUARRY ? 5.4f : 3.2f)) continue;      /* never seen from inside */
            Vec3 g = h.p; if (pr == PR_MARSH) { g.y = track_point(s_haz0, v3_dot(v3_sub(h.p, S->c), S->r)).y; if (h.p.y - g.y > .1f) m3_rotate_local(&b, 0, -.35f + .18f * (h.p.y - g.y) * 0); }
            g.y += .04f; const float hw = pr == PR_QUARRY ? 2.1f : pr == PR_LANTERN ? 1.3f : 2.3f, hl = pr == PR_QUARRY ? 3.7f : pr == PR_LANTERN ? 1.4f : 1.9f, k = pr == PR_MARSH ? 1 - .10f * (h.p.y - g.y) : 1; mote->scene_add_shadow_ex(g, v3_scale(b.r[0], hw * k), v3_scale(v3_norm(v3(b.r[2].x, 0, b.r[2].z)), hl * k), .5f);
            if (pr == PR_MARSH) { const float f = g_racetime / FROG_T - floorf(g_racetime / FROG_T), dn = sstep(.44f, .62f, f) * (1 - sstep(.66f, .70f, f)) + .7f * (1 - sstep(0, .10f, f)); b.r[1] = v3_scale(b.r[1], 1 - .34f * dn); b.r[0] = v3_scale(b.r[0], 1 + .12f * dn); }      /* down low before the leap and on landing */
            mote_model_draw_ex(mote, pr == PR_QUARRY ? &truck : pr == PR_MARSH ? &frog : pr == PR_REEF ? &crab : n ? &dragonb : &dragon, h.p, b, 1); }
        else if (g_map->props == PR_ROOF) { if (n & 1) continue; Mat3 b; b.r[2] = s_tramd; b.r[1] = v3(0, 1, 0); b.r[0] = v3_cross(b.r[1], b.r[2]); Vec3 p = v3_add(s_tram, v3_scale(s_tramd, tram_at(g_racetime, n >> 1))); mote_model_draw_ex(mote, &tram, p, b, 1); }
        else if (g_map->props == PR_DAM) { const int i = track_near(h.p, s_haz0 + (int)(fmodf(g_racetime * 3.1f + n * (s_haz1 - s_haz0) / 4.0f, (float)(s_haz1 - s_haz0))), &(float){ 0 }); const Seg *S = &sg[i]; Mat3 b; b.r[2] = S->f; b.r[0] = S->r; b.r[1] = v3_cross(b.r[2], b.r[0]); m3_rotate_local(&b, 1, h.a); m3_rotate_local(&b, 0, g_racetime * 1.2f + n); mote_model_draw_ex(mote, &logm, h.p, b, 1.15f); }
        else if (g_map->props == PR_LIBRARY) { const Seg *S = &sg[s_haz0]; Mat3 b; b.r[0] = v3_norm(v3(S->r.x, 0, S->r.z)); b.r[1] = v3(0, 1, 0); b.r[2] = v3_cross(b.r[0], b.r[1]); m3_rotate_local(&b, 1, PAW_YAW); const float up = h.p.y - S->c.y, lift = h.a > .30f && h.a < .54f ? mote_clampf(up * .11f, 0, .38f) : 0; m3_rotate_local(&b, 2, -lift); mote_model_draw_ex(mote, &paw, h.p, b, 1.25f);
            if (h.a > .26f && h.a < .54f) { const float f = sstep(.26f, .50f, h.a); Vec3 g = track_point(s_haz0, -.2f); g.y += .04f; mote->scene_add_shadow(g, .9f + 1.5f * f, .30f + .35f * f); }      /* where it will land, before it lands */
            else { const float lat = v3_dot(v3_sub(h.p, S->c), S->r); if (lat < S->w) { Vec3 g = h.p; g.y = S->c.y + .04f; mote->scene_add_shadow(g, 2.1f, .55f); } } }
        else if (n < 3) { Mat3 b = m3_identity(); m3_rotate_local(&b, 1, h.a * .13f); m3_rotate_local(&b, 0, -h.a); mote_model_draw_ex(mote, &boulder, h.p, b, 1.12f); Vec3 g = h.p; g.y -= .97f; mote->scene_add_shadow(g, 1.2f, .55f); }
        else { const float q = h.a; Vec3 g = h.p; g.y += .05f; mote->scene_add_shadow(g, 1.0f, .5f);      /* a spout: the ground glows first, then fire stands up */
            if (q < .30f && q > .06f) { Vec3 p = h.p; p.y += .25f; mote->scene_add_billboard(p, &fx_im[4 + (int)(g_racetime * 14) % 3], 0, 0, 14, 14, .5f + q, MOTE_BLEND_NONE); }
            if (h.on) for (int k = 0; k < 5; k++) { float up = fminf(1, (q - .30f) * 14) * (q > .48f ? (.56f - q) * 12.5f : 1); Vec3 p = h.p; p.y += .5f + k * .82f * up; mote->scene_add_billboard(p, &fx_im[4 + ((int)(g_racetime * 18) + k) % 3], 0, 0, 14, 14, 1.9f - k * .24f, MOTE_BLEND_NONE); } }
    }
}

/* ---- dust, sparks, paper ---- */
enum { PT_SPARK, PT_PUFF, PT_PAPER, PT_STAR, PT_FIRE, PT_BANG };
typedef struct { Vec3 p, v; float t, life, size; uint16_t col; uint8_t kind, row; } Part;
#define NPART 140
static Part s_part[NPART]; static int s_pnext;
static float prnd(void) { return frand() - 0.5f; }
static SMALL void part(int kind, Vec3 p, Vec3 v, float life, float size, uint16_t col, int row) { Part *q = &s_part[s_pnext]; s_pnext = (s_pnext + 1) % NPART; q->p = p; q->v = v; q->t = 0; q->life = life; q->size = size; q->col = col; q->kind = (uint8_t)kind; q->row = (uint8_t)row; }
static SMALL void parts_run(float dt) {
    for (int i = 0; i < NPART; i++) { Part *q = &s_part[i]; if (q->life <= 0) continue; q->t += dt; if (q->t >= q->life) { q->life = 0; continue; } q->p = v3_add(q->p, v3_scale(q->v, dt)); if (q->kind == PT_SPARK) q->v.y -= 9 * dt; else if (q->kind == PT_PAPER) { q->v.y += (-1.4f - q->v.y) * 2 * dt; q->v.x *= 1 - dt; q->v.z *= 1 - dt; } else q->v = v3_scale(q->v, 1 - 2 * dt); }
}
static SMALL void parts_draw(void) {
    for (int i = 0; i < NPART; i++) {
        const Part *q = &s_part[i]; if (q->life <= 0) continue; float a = q->t / q->life;
        if (q->kind == PT_PUFF) { if (v3_dot(v3_sub(q->p, s_cp), s_cb.r[2]) < 1.8f) continue; int k = (int)(a * 4); mote->scene_add_billboard(q->p, &fx_im[k > 3 ? 3 : k], 0, q->row * 14, 14, 14, q->size * (0.6f + 0.9f * a), a < 0.35f && q->row ? MOTE_BLEND_NONE : MOTE_BLEND_ALPHA); }
        else if (q->kind == PT_FIRE) mote->scene_add_billboard(q->p, &fire_im[(i + (int)(q->t * 14)) % 3], 0, 0, 16, 16, q->size * (a < .3f ? .5f + 1.7f * a : 1.45f * (1 - a)), MOTE_BLEND_NONE);
        else if (q->kind == PT_BANG) { const int f = a < .15f ? 0 : a < .5f ? 1 : a < .75f ? 2 : 3; mote->scene_add_billboard(q->p, &bang_im[f], 0, 0, 24, 24, q->size * (.85f + .3f * a), MOTE_BLEND_NONE); }
        else if (q->kind == PT_STAR) mote->scene_add_billboard(q->p, &fx_im[4 + (int)(a * 2.99f)], 0, 28, 14, 14, q->size, MOTE_BLEND_NONE);
        else if (q->kind == PT_PAPER) { if (((int)(q->t * 9 + i) & 3) || a < 0.2f) mote->scene_add_point(q->p, q->col, 2); else mote->scene_add_point(q->p, shade(q->col, 0.7f), 1); }
        else mote->scene_add_point(q->p, a < 0.4f ? q->col : shade(q->col, 0.75f), a < 0.5f ? 2 : 1);
    }
}
static const uint16_t PAPER[6] = { MOTE_RGB565(250, 90, 80), MOTE_RGB565(255, 214, 70), MOTE_RGB565(90, 210, 120), MOTE_RGB565(90, 170, 255), MOTE_RGB565(220, 120, 240), MOTE_RGB565(255, 255, 255) };
static SMALL void burst(Vec3 p, int n, uint16_t c1, uint16_t c2, float s) { for (int i = 0; i < n; i++) part(PT_SPARK, p, v3(prnd() * s, 1.2f + frand() * s * 0.6f, prnd() * s), 0.35f + frand() * 0.3f, 1, i & 1 ? c1 : c2, 0); }

/* ---- tyre marks ---- */
static int ink_on(const Kart *k); typedef struct { Vec3 a, b, c, d; float t; uint8_t what; } Mark;     /* what: 0 rubber, 1 jam, 2 ink */
#define NMARK 72
static Mark s_mark[NMARK]; static int s_mnext; static Vec3 s_mlast[NKART][2]; static uint8_t s_mon[NKART]; static float s_mdist[NKART], s_inked[NKART]; static uint8_t s_wetof[NKART];
static struct { Vec3 a, b, c, d; } s_slot[NSTART * 3];             /* the painted places on the grid */
static SMALL void slots_make(void) {
    for (int s = 0; s < NSTART; s++) {
        int g = grid_seg(s); float lat = (s % 2 ? 1.0f : -1.0f) * 2.0f; Vec3 C = v3_add(track_point(g, lat), v3_scale(sg[g].f, 1.15f)), R = sg[g].r, F = sg[g].f; C.y += 0.01f;
#define Q_(n, x0, x1, z0, z1) s_slot[n].a = v3_add(C, v3_add(v3_scale(R, x0), v3_scale(F, z0))); s_slot[n].b = v3_add(C, v3_add(v3_scale(R, x0), v3_scale(F, z1))); s_slot[n].c = v3_add(C, v3_add(v3_scale(R, x1), v3_scale(F, z1))); s_slot[n].d = v3_add(C, v3_add(v3_scale(R, x1), v3_scale(F, z0)));
        Q_(s * 3, -0.95f, 0.95f, -0.10f, 0.10f) Q_(s * 3 + 1, -0.95f, -0.79f, -1.3f, -0.10f) Q_(s * 3 + 2, 0.79f, 0.95f, -1.3f, -0.10f)
#undef Q_
    }
}
static void mark_quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int tex, float k) { VV q[4] = { see(a, 0, 0, k), see(b, 0, 0, k), see(c, 0, 0, k), see(d, 0, 0, k) }; if (!off_side(q, 4)) quad_clip(q, tex, 5); }
static void marks_draw(void) {
    for (int i = 0; i < NSTART * 3; i++) { Vec3 d = v3_sub(s_slot[i].a, s_cp); if (v3_dot(d, d) < 45 * 45) mark_quad(s_slot[i].a, s_slot[i].b, s_slot[i].c, s_slot[i].d, TX_PAINT, 1); }
    for (int i = 0; i < NMARK; i++) if (s_mark[i].t > 0) { Vec3 d = v3_sub(s_mark[i].a, s_cp); if (v3_dot(d, d) < 40 * 40) { const Mark *z = &s_mark[i]; if (!z->what) mark_quad(z->a, z->b, z->c, z->d, TX_MARK, 1 - 0.34f * fminf(1, z->t)); else { const float k = .72f * fminf(1, z->t * 2.5f), u = z->what - 1; VV q[4] = { see(z->a, u, 0, k), see(z->b, u, 0, k), see(z->c, u, 0, k), see(z->d, u, 0, k) }; if (!off_side(q, 4)) quad_clip(q, TX_STAIN, 6); } } }
}
static void marks_run(float dt) { for (int i = 0; i < NMARK; i++) if (s_mark[i].t > 0) s_mark[i].t -= dt * 0.4f; }

/* ---- a kart ---- */
static float s_vlean[NKART];
static Vec3 s_up[NKART];
static SMALL Mat3 kart_basis(const Kart *k) {                           /* the kart stands on the road, square to its slope */
    int i = k->seg, j = sg[i].next; float t = mote_clampf(v3_dot(v3_sub(k->pos, sg[i].c), sg[i].f) / fmaxf(sg[i].len, 0.1f), 0, 1); Vec3 R = v3_lerp(sg[i].r, sg[j].r, t), F = v3_lerp(sg[i].f, sg[j].f, t), U = v3_norm(v3_cross(F, R));
    float lat = fabsf(v3_dot(v3_sub(k->pos, sg[i].c), sg[i].r)), on = mote_clampf((sg[i].w + 11 - lat) * 0.5f, 0, 1); if (k->air) { F = v3_norm(v3(sinf(k->yaw), mote_clampf(k->vy * .05f, -.35f, .35f), cosf(k->yaw))); U = v3_norm(v3_cross(F, v3(cosf(k->yaw), 0, -sinf(k->yaw)))); } else U = v3_norm(v3_lerp(v3(0, 1, 0), U, on)); { Vec3 *u = &s_up[k - kart]; if (v3_dot(*u, *u) < .5f) *u = U; *u = v3_norm(v3_lerp(*u, U, .30f)); U = *u; }
    float tw = k->trick > 0 ? (1 - k->trick / TRICK_T) * TPI * k->tdir : 0; Vec3 f = v3(sinf(k->yaw + tw), 0, cosf(k->yaw + tw)); f = v3_norm(v3_sub(f, v3_scale(U, v3_dot(f, U)))); Mat3 m; m.r[0] = v3_cross(U, f); m.r[1] = U; m.r[2] = f; return m;
}
static SMALL void kart_fx(Kart *k, float dt) {                          /* the dust, sparks and marks a kart leaves; once a frame */
    int n = (int)(k - kart); const float S = KART_LOOK;
    Vec3 dc = v3_sub(k->pos, cam_pos); if (v3_dot(dc, dc) > 45 * 45) { s_mon[n] = 0; return; }
    Mat3 m = kart_basis(k); Vec3 g = k->pos; g.y -= RIDE_H; int i = k->seg; float lat = fabsf(v3_dot(v3_sub(k->pos, sg[i].c), sg[i].r)); int off = lat > sg[i].w + 0.3f; if (k->air || k->fall > 0) { s_mon[n] = 0; return; } float sp = fabsf(k->speed);
    Vec3 w[2] = { v3_add(g, v3_add(v3_scale(m.r[0], -0.265f * S), v3_scale(m.r[2], -0.27f * S))), v3_add(g, v3_add(v3_scale(m.r[0], 0.265f * S), v3_scale(m.r[2], -0.27f * S))) };
    if (k->sticky > .9f) { s_inked[n] = 2.0f; s_wetof[n] = 1; } else if (ink_on(k)) { s_inked[n] = 1.0f; s_wetof[n] = 2; } else if (s_inked[n] > 0) s_inked[n] -= dt; const int wet = s_inked[n] > 0 ? s_wetof[n] : 0; int skid = !off && sp > 2 && (k->drifting || k->spin > 0.3f || wet);
    if (skid && s_mon[n]) { Vec3 d = v3_sub(w[0], s_mlast[n][0]); if (v3_dot(d, d) > 0.45f) for (int q = 0; q < 2; q++) { Vec3 x = v3_scale(m.r[0], (wet ? .085f : 0.055f) * S); Mark *z = &s_mark[s_mnext]; s_mnext = (s_mnext + 1) % NMARK; z->a = v3_sub(s_mlast[n][q], x); z->b = v3_sub(w[q], x); z->c = v3_add(w[q], x); z->d = v3_add(s_mlast[n][q], x); z->t = wet ? .8f : 2.2f; z->what = (uint8_t)wet; s_mlast[n][q] = w[q]; } }
    else if (skid) { s_mlast[n][0] = w[0]; s_mlast[n][1] = w[1]; } s_mon[n] = (uint8_t)skid;
    const int dust = off ? g_map->land == LD_SNOW ? 2 : g_map->land == LD_GRASS || g_map->land == LD_SWAMP ? 0 : 1 : SURF[sg[i].mat].dust, spray = !off && dust == 3, row = spray ? 0 : dust; const Vec3 back = v3_scale(m.r[2], -1.2f);
    s_mdist[n] += dt * (off ? sp * 1.3f : skid && !wet ? 14 : dust ? sp * 0.45f : 0); if (sp < 1.5f) s_mdist[n] = 0;
    while (s_mdist[n] > 1) { s_mdist[n] -= 1; Vec3 p = w[frand() < 0.5f]; p.y += 0.12f; if (spray) part(PT_SPARK, p, v3(back.x + prnd() * 3, 1.6f + frand() * 1.6f, back.z + prnd() * 3), 0.4f, 1, frand() < 0.5f ? MOTE_RGB565(236, 248, 252) : MOTE_RGB565(150, 214, 226), 0); else if (off && dust == 0 && frand() < 0.6f) part(PT_SPARK, p, v3(back.x + prnd() * 2, 1.4f + frand() * 1.6f, back.z + prnd() * 2), 0.45f, 1, frand() < 0.5f ? MOTE_RGB565(90, 176, 74) : MOTE_RGB565(120, 84, 56), 0); else part(PT_PUFF, p, v3(back.x + prnd(), 0.5f + frand() * 0.5f, back.z + prnd()), 0.45f + frand() * 0.25f, 0.55f + frand() * 0.25f, 0, row); }
    if (k->drifting && k->drift_charge > 0.4f) {
        uint16_t c = k->drift_charge > DRIFT3 ? MOTE_RGB565(236, 120, 255) : k->drift_charge > DRIFT2 ? MOTE_RGB565(120, 190, 255) : k->drift_charge > DRIFT1 ? MOTE_RGB565(255, 150, 50) : MOTE_RGB565(255, 234, 130);
        for (int q = 0; q < 2; q++) { Vec3 p = w[q]; p.y += 0.06f; part(PT_SPARK, p, v3(back.x * 1.5f - k->drift_dir * m.r[0].x * 2 + prnd() * 2.4f, 1 + frand() * 1.8f, back.z * 1.5f - k->drift_dir * m.r[0].z * 2 + prnd() * 2.4f), 0.22f + frand() * 0.2f, 1, frand() < 0.3f ? MOTE_RGB565(255, 255, 240) : c, 0); }
    }
    kart_items_fx(k, &m, dt);
}
static __attribute__((noinline)) void draw_kart(Kart *k) {
    int n = (int)(k - kart); Mat3 m = kart_basis(k); const float S = KART_LOOK; Vec3 g = k->pos; g.y -= RIDE_H - 0.015f; Vec3 d = v3_sub(k->pos, cam_pos); const float dist = v3_len(d);
    if (dist < 60 && k->fall <= 0) { Vec3 sh = g; if (k->air) { float fy = ground_y(k->pos.x, k->pos.z, k->seg); if (sg[k->seg].kind == K_GAP || g.y - fy > 12) fy = -999; sh.y = fy + .03f; } if (sh.y > -900) mote->scene_add_shadow_ex(sh, v3_scale(m.r[0], 0.40f * S), v3_scale(m.r[2], 0.62f * S), 0.55f); }
    Mat3 body = m; m3_rotate_local(&body, 2, s_vlean[n]);
    const Driver *D = DR(k); const int race = g_state != ST_TITLE && g_state != ST_PODIUM && g_state != ST_LINK; int ahead = 0; if (n && race) for (int q = 1; q < g_nk; q++) ahead += q != n && v3_len(v3_sub(kart[q].pos, cam_pos)) + (q > n ? .01f : 0) < dist;      /* in a race a kart is some 30 pixels wide: the simpler model is all that shows, and only the three nearest rivals need it */
    const MoteRig *rig = dist > 9 || (ahead > (ARENA ? 0 : 1) && dist > 4.2f) ? D->far : dist > (n && race ? 2.2f : 6.5f) ? D->lite : D->rig; static MoteRigLocal loc[9]; mote_rig_eval(rig, 0, loc); MoteQuat roll = mote_quat_axis(v3(1, 0, 0), k->wheel_spin), steer = mote_quat_axis(v3(0, 1, 0), k->vis_steer);
    loc[P_WHEEL_FL].rot = loc[P_WHEEL_FR].rot = mote_quat_mul(steer, roll); loc[P_WHEEL_RL].rot = loc[P_WHEEL_RR].rot = roll; loc[P_HELMET].rot = mote_quat_axis(v3(0, 1, 0), k->vis_steer * 0.9f); if (k->driver == 3) loc[P_ACCENT].rot = mote_quat_axis(v3(0, 0, 1), k->wheel_spin * 0.33f);      /* the head looks into the bend; the clockwork key turns */
    if (k->train != 0) { loco_draw(k, g, &body, rig, dist); return; }
    uint16_t pal[9] = { 0 }; if (k->ice > 0) for (int p = 0; p < 9; p++) pal[p] = p == P_HULL || p == P_HELMET ? MOTE_RGB565(150, 214, 250) : p == P_ACCENT || p == P_SUIT ? MOTE_RGB565(206, 240, 255) : MOTE_RGB565(112, 176, 232);      /* frozen: all of ice */
    mote_rig_draw_locals_palette(mote, rig, loc, g, body, S, pal); if (dist < 45) kart_items_draw(k, g, &body, S);
    if (k->boost > 0 && k->foam <= 0) for (int q = -1; q <= 1; q += 2) {          /* flames from both exhausts */
        Vec3 e = v3_add(g, v3_add(v3_scale(m.r[2], -0.60f * S), v3_add(v3_scale(m.r[0], q * 0.075f * S), v3_scale(m.r[1], 0.09f * S)))); mote->scene_add_billboard(e, &fx_im[4 + ((int)(g_racetime * 20) + (q > 0)) % 3], 0, 0, 14, 14, 0.24f * S * (k->boost > 0.25f ? 1 : 0.4f + k->boost * 2.4f), MOTE_BLEND_NONE);
    }
    if (k->spin > 0) for (int q = 0; q < 3; q++) { float a = g_racetime * 5 + q * TPI / 3; mote->scene_add_billboard(v3_add(g, v3(cosf(a) * 0.42f * S, 0.78f * S, sinf(a) * 0.42f * S)), &fx_im[5], 0, 28, 14, 14, 0.24f * S, MOTE_BLEND_NONE); }
}

static int in_view(Vec3 p, float far, float r);
static SMALL void lift_draw(void) {                                     /* the lift up the mountain: cables over the pylons, cabins going up on one side and down on the other */
    static const Vec3 P[4] = { { 40, 36, -34 }, { 35.3f, 44, -16 }, { 30.6f, 52, 2 }, { 14, 55, 66 } }; const Vec3 D = v3_norm(v3(P[3].x - P[0].x, 0, P[3].z - P[0].z)), R = v3(D.z, 0, -D.x);
    for (int e = -1; e <= 1; e += 2) {
        const Vec3 o = v3_scale(R, e * 2.9f); for (int k = 0; k < 3; k++) mote->scene_add_line(v3_add(P[k], o), v3_add(P[k + 1], o), MOTE_RGB565(62, 72, 100));
        for (int k = 0; k < 4; k++) { float q = s_wind * .034f + k * .25f; q -= floorf(q); if (e > 0) q = 1 - q; const float u = q * 3; int i = (int)u; if (i > 2) i = 2; const Vec3 p = v3_add(v3_lerp(P[i], P[i + 1], u - i), o); if (!in_view(p, 150, 5)) continue; Mat3 b; b.r[2] = D; b.r[1] = v3(0, 1, 0); b.r[0] = R; mote_model_draw_ex(mote, &gondola, p, b, 1.25f); }
    }
}
static float s_boxs[NBOX];                                        /* a box that comes back grows to its size */
/* ---- the whole picture ---- */
static int in_view(Vec3 p, float far, float r) { Vec3 d = v3_sub(p, s_cp); float z = v3_dot(d, s_cb.r[2]); return z > -r && z < far && fabsf(v3_dot(d, s_cb.r[0])) < (z > 0 ? z : 0) * (64 / s_cf) + r; }
/* between the camera and the player's kart, where it would hide the kart */
static int hides(Vec3 p) { Vec3 d = v3_sub(p, s_cp); float z = v3_dot(d, s_cb.r[2]); return z < 3.0f || (z < 5.6f && fabsf(v3_dot(d, s_cb.r[0])) < 2.4f); }
static int s_all;                             /* triangles in the last picture */
static const MoteModel *from_afar(const MoteModel *m) {             /* the simpler make of it, for more than 40 metres */
    static const MoteModel *const F[][2] = { { &cottage, &cottage_f }, { &lanterns, &lanterns_f }, { &belltower, &belltower_f }, { &hut, &hut_f }, { &stilthut, &stilthut_f }, { &bigcog, &bigcog_f }, { &church, &church_f }, { &cover, &cover_f }, { &oak, &oak_f }, { &hotair, &hotair_f }, { &tower, &tower_f }, { &boat, &boat_f }, { &mosstree, &mosstree_f } };
    for (int i = 0; i < (int)(sizeof F / sizeof *F); i++) if (F[i][0] == m) return F[i][1]; return m;
}
static SMALL void draw_scene(Vec3 eye, Vec3 at, float fov, int seg) {
    Mat3 basis = mote_camera_look(eye, at); const Vec3 key2 = v3_add(g_sun, v3_scale(basis.r[2], g_pick ? -1.8f : g_map->props == PR_DESERT || g_map->props == PR_REEF || g_map->props == PR_MARSH || g_map->props == PR_FARM || g_map->props == PR_RIDGE || g_map->props == PR_GEAR || g_map->props == PR_MOON ? -1.7f : -0.75f)); mote->scene_set_sun(key2); mote->scene_camera(&basis, eye, fov); cam_pos = eye; cam_tgt = at;
    ground_begin(&basis, eye, fov, seg); marks_draw(); if (g_state != ST_TITLE) items_ground(); sky_begin();
    for (int i = 0; i < n_tree; i++) if (in_view(tree[i].pos, 135, 4)) {
        float h = tree[i].h, z = v3_dot(v3_sub(tree[i].pos, eye), basis.r[2]), px = z > 1 ? h * s_cf / z : 99; Vec3 c = v3(tree[i].pos.x, tree[i].pos.y + h * 0.5f - 0.05f, tree[i].pos.z); int f = tree[i].f; if (hides(tree[i].pos)) continue;
        if (z < 48 && f < 4) tree_shadow(i, .36f);
        if (g_map->props == PR_MARSH && px > 14) mote->scene_add_billboard(v3(c.x, 2 * g_map->sea - c.y + .1f, c.z), &mirror_im[PIC(f) - 110], 0, 0, 36, 56, h, MOTE_BLEND_NONE);      /* and upside down in the water */
        if (px > 38) mote->scene_add_billboard(c, pic_img(f), 0, 0, 36, 56, h, MOTE_BLEND_NONE); else if (px > 19) mote->scene_add_billboard(c, &s_midimg, f * 18, 0, 18, 28, h, MOTE_BLEND_NONE); else { const MoteImage *q = &s_farimg[z < 48 ? 0 : z < 80 ? 1 : 2]; mote->scene_add_billboard(c, q, f * 9, 0, 9, 14, h, MOTE_BLEND_NONE); }
    }
    for (int i = 0; i < s_ndeco; i++) if (in_view(s_deco[i].p, 26, 1)) { float h = s_deco[i].big * 0.01f; int f = s_deco[i].f; mote->scene_add_billboard(v3(s_deco[i].p.x, s_deco[i].p.y + h * 0.46f, s_deco[i].p.z), f > 8 ? &deco2_im[f - 9] : &deco_im[f], 0, 0, 20, 14, h, MOTE_BLEND_NONE); }
    for (int i = 0; i < n_sign; i++) if (in_view(sgn[i].pos, 80, 2) && !hides(sgn[i].pos)) mote->scene_add_billboard(sgn[i].pos, &sign_im[sgn[i].dir], 0, 0, 40, 24, 1.4f, MOTE_BLEND_NONE);
    { Vec3 key = v3_add(v3_add(v3_scale(basis.r[2], -0.55f), v3_scale(basis.r[0], -0.38f)), v3(0, 0.75f, 0)); mote->scene_set_sun(key); }      /* the karts go in first, so that a crowded picture never costs them a part; they are lit from over the camera's shoulder, so their colours always show */
    for (int i = 0; i < (g_state == ST_TITLE || g_state == ST_LINK ? (g_pick ? 1 : NKART) : g_nk); i++) if (i == 0 || in_view(kart[i].pos, 120, 2)) draw_kart(&kart[i]);
    mote->scene_set_sun(key2);      /* light thrown back by the ground reaches the shaded sides; in the red canyon there is more of it */
#ifdef MOTE_HOST
    const int tc0 = mote->scene_tri_count();
#endif
    if (!ARENA && in_view(sg[0].c, 120, 8)) { Mat3 b; b.r[1] = v3(0, 1, 0); b.r[2] = v3_norm(v3(sg[0].f.x, 0, sg[0].f.z)); b.r[0] = v3_cross(b.r[1], b.r[2]); mote_model_draw_ex(mote, g_map->props == PR_PIER ? &gate_pier : g_map->props == PR_EMBER ? &gate_ember : g_map->props == PR_LIBRARY ? &gate_lib : g_map->props == PR_DAM ? &gate_dam : g_map->props == PR_ROOF ? &gate_roof : g_map->props == PR_FOREST ? &gate_forest : g_map->props == PR_DESERT ? &gate_dust : g_map->props == PR_SNOW ? &gate_snow : g_map->props == PR_LANTERN ? &gate_lantern : g_map->props == PR_MARSH ? &gate_marsh : g_map->props == PR_QUARRY ? &gate_quarry : g_map->props == PR_REEF ? &gate_reef : g_map->props == PR_FARM ? &gate_harvest : g_map->props == PR_RIDGE ? &gate_storm : g_map->props == PR_GEAR ? &gate_gear : g_map->props == PR_MOON ? &gate_moon : &gantry, v3_sub(sg[0].c, v3(0, 0.15f, 0)), b, 1); }
    if (g_map->props == PR_ROOF) { const Seg *S = &sg[s_haz0]; const float a = tram_at(g_racetime, 0); const int on = a > -62 && a < 40 && ((int)(g_racetime * 5) & 1); static const uint16_t XC[2] = { MOTE_RGB565(120, 40, 50), MOTE_RGB565(255, 74, 60) }; const uint16_t c = XC[on]; Mat3 b; b.r[2] = v3_norm(v3(S->f.x, 0, S->f.z)); b.r[1] = v3(0, 1, 0); b.r[0] = v3_cross(b.r[1], b.r[2]);      /* lamps that flash when it is near */
        for (int e = -1; e <= 1; e += 2) mote_model_draw_palette(mote, &xing, v3_add(v3_add(S->c, v3_scale(b.r[2], -3.2f)), v3_scale(b.r[0], e * (S->w - .1f))), b, 1, &c, 1); }
    if ((g_state != ST_TITLE && g_state != ST_LINK) || s_crane >= 0 || g_map->props == PR_FOREST) hazards_draw(); if (g_map->props == PR_SNOW) lift_draw();
#ifdef MOTE_HOST
    { static int mt; const int n = mote->scene_tri_count() - tc0; if (getenv("MK_DBG") && n > mt) { mt = n; fprintf(stderr, "triangles of standing things %d t %.1f\n", n, g_racetime); } }
#endif
#ifdef MOTE_HOST
    const int tc1 = mote->scene_tri_count();
#endif
    items_draw(&basis);
    { Vec3 key = v3_add(v3_add(v3_scale(basis.r[2], -0.55f), v3_scale(basis.r[0], -0.38f)), v3(0, 0.75f, 0)); mote->scene_set_sun(key); }                          /* karts are lit from over the camera's shoulder, */
    if (g_state != ST_TITLE && g_state != ST_LINK) for (int i = 0; i < NBOX; i++) {
        Vec3 bp = track_point(box[i].seg, box[i].lat); if (!in_view(bp, 90, 1)) continue; if (!box[i].active) continue; Vec3 g = bp; g.y += 0.03f;
        bp.y += 0.42f + 0.06f * sinf(g_racetime * 3.0f + i); const float z = v3_dot(v3_sub(bp, eye), basis.r[2]), s = s_boxs[i];      /* a parcel under a balloon */
        if (z < 30) mote->scene_add_shadow(g, 0.45f, 0.45f); if (z < 34) { Mat3 cb = m3_identity(); m3_rotate_local(&cb, 1, g_racetime * 0.9f + i); mote_model_draw_ex(mote, &parcel, bp, cb, 1.15f * s); }
        static const uint16_t BC[4] = { MOTE_RGB565(255, 92, 84), MOTE_RGB565(255, 208, 70), MOTE_RGB565(84, 206, 120), MOTE_RGB565(92, 164, 255) }; bp.y += 1.22f * s; bp.x += .05f * sinf(g_racetime * 1.7f + i); mote_model_draw_palette(mote, &balloon, bp, m3_identity(), 1.35f * s, &BC[i & 3], 1);
    }
    draw_props_of_mode();
    mote->scene_set_sun(key2); int left_out = 0; static int s_crowd; if (s_all > MAXTRIS * 95 / 100 || g_map->props == PR_SQUARE) s_crowd = 1; else if (s_all < MAXTRIS * 78 / 100) s_crowd = 0;      /* a crowded picture takes the simpler makes from nearer by, until there is room again */
    for (int pass = 0; pass < 3; pass++)      /* what stands about comes last, the near things first: should a picture ever be full, only something far away is left out */
    for (int n = 0; n < s_nthing; n++) { const Thing *t = &s_thing[n]; float away; const MoteModel *tm; if (t->m == &marshlamp && flatd(t->p, s_cp) > 52) continue; { const float big = t->m->chunks[0].bound_r * t->s; if (!in_view(t->p, t->kind == TH_ORBIT ? 260 : fminf(190, 24 + 11 * big), 4 + big + (t->kind == TH_ORBIT ? 90 : 0)) ) continue; away = flatd(t->p, s_cp) - big; if (pass != (away < 18 ? 0 : away < 40 ? 1 : 2)) continue; tm = away > (s_crowd ? 18 : 60) ? from_afar(t->m) : t->m; if (pass && mote->scene_tri_count() + tm->tris / 2 > MAXTRIS) { left_out++; continue; } } Vec3 p = t->p; Mat3 b = t->b; if (t->kind == TH_BOAT) { p.y += .12f * sinf(s_wind * 1.6f + n * 2); m3_rotate_local(&b, 2, .05f * sinf(s_wind * 1.2f + n)); } if (t->kind == TH_ORBIT) { const float a = s_wind * .045f; p.x += 78 * cosf(a); p.z += 62 * sinf(a); m3_rotate_local(&b, 1, -a); } if (t->kind == TH_SPIN) m3_rotate_local(&b, 1, s_wind * .25f); if (t->kind == TH_ROLL) m3_rotate_local(&b, 2, s_wind * .5f); if (t->kind == TH_TURN) m3_rotate_local(&b, 1, g_racetime * COG_W); if (t->kind == TH_LAUNCH) p.y += rocket_up(g_racetime); if (t->kind == TH_BOB) p.y += 5 * sinf(s_wind * .35f + n * 1.7f); if (t->kind == TH_HAND) m3_rotate_local(&b, 2, -.105f * floorf(s_wind * 1.4f)); if (t->kind == TH_PEEK) { const float a = s_wind * .10f, q = a - floorf(a); p = v3_add(p, v3_scale(b.r[2], 4.4f * sstep(.0f, .04f, q) * (1 - sstep(.28f, .34f, q)))); } if (t->kind == TH_PLOUGH) { const float a = s_wind * .20f + n; p = v3_add(p, v3_add(v3_scale(b.r[0], 4.5f * sinf(a)), v3_scale(b.r[2], 13 * cosf(a)))); m3_rotate_local(&b, 1, atan2f(4.5f * cosf(a), -13 * sinf(a))); p.y = terr_height(p.x, p.z) + .05f; }      /* up one row and down the next */ if (n == s_cat) { Vec3 d = v3_sub(eye, p); float a = atan2f(d.x, d.z) - atan2f(b.r[2].x, b.r[2].z); while (a > PI_) a -= TPI; while (a < -PI_) a += TPI; m3_rotate_local(&b, 1, mote_clampf(a, -.7f, .7f)); } if (g_map->props == PR_MARSH) for (int k = 0; k < (int)(sizeof MIRROR / sizeof *MIRROR); k++) if (MIRROR[k][0] == t->m && flatd(p, s_cp) < (k == 0 ? 95 : k == 1 ? 60 : 32)) { mote->scene_set_sun(v3(key2.x, -key2.y, key2.z)); mote_model_draw_ex(mote, MIRROR[k][1], v3(p.x, 2 * g_map->sea - p.y, p.z), b, t->s); mote->scene_set_sun(key2); } if (t->col) mote_model_draw_palette(mote, tm, p, b, t->s, &t->col, 1); else { if (t->kind == TH_TURN) mote->scene_set_sun(v3(.18f, 1, .12f)); mote_model_draw_ex(mote, tm, p, b, t->s); if (t->kind == TH_TURN) mote->scene_set_sun(key2); }
        if (t->kind == TH_STAND && in_view(t->p, 60, 8)) { mote_model_draw_ex(mote, &crowd1, p, b, t->s); mote_model_draw_ex(mote, &crowd2, p, b, t->s); }
        if (t->kind == TH_WHEEL) { Vec3 q = p; q.y += 11.2f; m3_rotate_local(&b, 2, s_wind * .35f); mote_model_draw_ex(mote, &wheel, q, b, 1); static const uint16_t CC[4] = { MOTE_RGB565(236, 86, 74), MOTE_RGB565(74, 158, 214), MOTE_RGB565(252, 208, 84), MOTE_RGB565(102, 190, 120) }; for (int k = 0; k < 8; k++) { float a = k * TPI / 8; Vec3 c = v3_add(q, v3_add(v3_scale(b.r[0], cosf(a) * 8.95f), v3_scale(b.r[1], sinf(a) * 8.95f))); mote_model_draw_palette(mote, &cabin, c, t->b, 1.25f, &CC[k & 3], 1); } } }
    s_all = mote->scene_tri_count(); parts_draw();
#ifdef MOTE_HOST
    { static int over, frames, mx; frames++; const int all = mote->scene_tri_count(); if (all >= MAXTRIS) over++; static int lo, los; if (left_out) { lo++; los += left_out; } if (getenv("MK_TRI") && all > mx && all > 2000) { mx = all; fprintf(stderr, "TRI %d: before the standing things %d, gate and hazards %d, the rest %d; over in %d of %d frames, t %.1f\n", all, tc0, tc1 - tc0, all - tc1, over, frames, g_racetime); } if (getenv("MK_TRI") && frames % 1000 == 0) fprintf(stderr, "OVER %d of %d, pictures with something left out %d (%d things)\n", over, frames, lo, los); }
#endif
}
static void draw_world(void) { s_fresh = 0; draw_scene(cam_pos, cam_tgt, 64.0f, kart[0].seg); }
static void draw_title(void) {                                    /* in front of the player's kart on the grid, moving slowly from side to side */
    if (g_pick) { Vec3 c = kart[0].pos; c.y += 0.06f; static const uint16_t R[NDRV] = { 255, 232, 290, 235, 268, 310, 290, 290, 285, 260, 262, 262 }; const float b = kart[0].yaw + 0.8f + g_pickt * 0.7f, r = R[g_driver] * 0.01f; draw_scene(v3(c.x + sinf(b) * r, c.y + 0.38f * r, c.z + cosf(b) * r), c, 60.0f, seg_back(5)); return; }
    Vec3 f = kart[0].pos; f.y += 0.20f; float a = kart[0].yaw + 0.75f + 0.55f * sinf(g_title_spin * 0.25f), r = 4.0f; Vec3 eye = v3(f.x + sinf(a) * r, f.y + 1.25f, f.z + cosf(a) * r); float gy = ground_y(eye.x, eye.z, seg_back(5)) + 0.9f; if (eye.y < gy) eye.y = gy; draw_scene(eye, f, 60.0f, seg_back(5));
}
