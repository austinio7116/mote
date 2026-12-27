/* The pictures: packed in flash (pack.h, made by design/pack.py), unpacked into RAM when a screen needs them.
 * The title has ten great stones turning at once; when it closes, their room goes to the sheets the game is played with. */
static uint16_t s_bg[128 * 128 + 256]; static int s_bgfor = -1;
#define BIGN (448 * 56)
#define ROOM (10 * BIGN)
static uint8_t *s_room, *s_side; static uint16_t s_bpal[10][256]; static MoteImage s_big[10]; static int8_t s_bigid[10]; static int s_nbig, s_game;
static uint8_t s_mini[28 * 121 + 512]; static uint16_t s_pal[9][256];
static MoteImage ui_img, gems_img, sets_img, mini_img, things_img, great_img, logo_img, mapsmall_img;
/* The colours come out just after the picture, so whatever lies there is filled afterwards. tmp: room for one more like it, used only by pictures whose frames are packed together */
static void unpack(int id, MoteImage *m, uint8_t *to, uint16_t *pal, uint8_t *tmp) {
    const Pack *p = &PACK[id]; int n = p->format == 2 ? p->w * p->h : p->w * p->h / 2; uint8_t *o = p->mixed ? tmp : to;
    unlz(PACKED + p->at, p->lc, o, n + p->npal * 2); for (int i = 0; i < p->npal; i++) pal[i] = (uint16_t)(o[n + i] << 8 | o[n + p->npal + i]);
    if (p->mixed) { int f = p->w / 8; for (int y = 0; y < p->h; y++) for (int x = 0; x < f; x++, o += 8) for (int k = 0; k < 8; k++) to[y * p->w + k * f + x] = o[k]; }
    memset(m, 0, sizeof *m); m->w = p->w; m->h = p->h; m->key = p->key; m->opaque = p->opaque; m->format = p->format; m->indices = to; m->palette = pal;
}
static const MoteImage *big_img(int id) { for (int i = 0; i < s_nbig; i++) if (s_bigid[i] == id) return &s_big[i]; return &s_big[0]; }
#define AT_GEMS 0
#define AT_SETS 43200
#define AT_GREAT 86400
#define AT_BIG 100800
#define AT_TMP (AT_BIG + BIGN)
#define AT_UI (AT_TMP + 43200 + 512)
static void art_game(int most) {      /* the sheets for playing, a few at a time so the music never waits */
    if (!s_game) { s_game = 1; s_nbig = 0; } for (; s_game < 5 && most > 0; s_game++, most--) { if (s_game == 1) unpack(PK_GEMS, &gems_img, s_room + AT_GEMS, s_pal[3], s_room + AT_TMP); if (s_game == 2) unpack(PK_SETS, &sets_img, s_room + AT_SETS, s_pal[4], s_room + AT_TMP); if (s_game == 3) unpack(PK_GREAT, &great_img, s_room + AT_GREAT, s_pal[5], s_room + AT_TMP); if (s_game == 4) unpack(PK_UI, &ui_img, s_room + AT_UI, s_pal[0], s_room + AT_TMP); }
}
static void art_big(int id) { if (s_nbig == 1 && s_bigid[0] == id) return; unpack(PK_BIG00 + id, &s_big[0], s_room + AT_BIG, s_bpal[0], s_room + AT_TMP); s_bigid[0] = (int8_t)id; s_nbig = 1; }
static void land_load(int p) {      /* unpacked into the back half of its place, then opened out into colours from the front */
    if (s_bgfor == p) return; s_bgfor = p; const Pack *q = &PACK[PK_LAND00 + p]; uint8_t *b = (uint8_t *)s_bg + 16384; uint16_t *pal = s_pal[6];
    unlz(PACKED + q->at, q->lc, b, 16384 + q->npal * 2); for (int i = 0; i < q->npal; i++) pal[i] = (uint16_t)(b[16384 + i] << 8 | b[16384 + q->npal + i]); for (int i = 0; i < 128 * 128; i++) s_bg[i] = pal[b[i]];
}
static void board_of(int lv, char *to) { uint8_t *b = (uint8_t *)s_bg; unlz(PACKED + MAPS_AT, MAPS_LC, b, (lv + 1) * 56); memcpy(to, b + lv * 56, 56); to[56] = 0; s_bgfor = -1; }
/* the world, in squares of 64: the nine that can be seen at once are kept open */
static uint8_t s_tile[9][4096]; static int8_t s_tid[9] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 }; static int s_wx, s_wy;
#define SLOT_(tx, ty) ((ty) % 3 * 3 + (tx) % 3)
static void world_at(float x, float y) { s_wx = (int)x; s_wy = (int)y; for (int ty = s_wy >> 6; ty <= (s_wy + 127) >> 6; ty++) for (int tx = s_wx >> 6; tx <= (s_wx + 127) >> 6; tx++) { int id = ty * (world_W / 64) + tx, k = SLOT_(tx, ty); if (s_tid[k] != id) { unlz(PACKED + WORLD_AT[id], WORLD_LC, s_tile[k], 4096); s_tid[k] = (int8_t)id; } } }
static HOT(world_paint) void world_paint(const Cv *v, int dim) {
    uint16_t pal[64]; for (int i = 0; i < (int)(sizeof WORLD_PAL / 2); i++) pal[i] = dim ? mix(WORLD_PAL[i], RGB(18, 10, 44), dim) : WORLD_PAL[i];
    for (int y = v->y0; y < v->y1; y++) { int Y = y + s_wy; uint16_t *d = v->p + y * 128; for (int x = 0; x < 128;) { int X = x + s_wx, n = 64 - (X & 63); if (n > 128 - x) n = 128 - x; const uint8_t *s = s_tile[SLOT_(X >> 6, Y >> 6)] + (Y & 63) * 64 + (X & 63); for (int i = 0; i < n; i++) d[x + i] = pal[s[i]]; x += n; } }
}
static void art_init(void) {
    s_room = mote->alloc(ROOM + 512); s_side = mote->alloc(8100 + 4800 + 7552 + 512); if (!s_room || !s_side) return; uint8_t *t = (uint8_t *)s_bg;
    unpack(PK_MINI, &mini_img, s_mini, s_pal[1], t);
    unpack(PK_THINGS, &things_img, s_side, s_pal[2], t); unpack(PK_LOGO, &logo_img, s_side + 8100, s_pal[7], t); unpack(PK_MAPSMALL, &mapsmall_img, s_side + 12900, s_pal[8], t);
    static const uint8_t T[10] = { RUBY, EMERALD, SAPPHIRE, AMETHYST, TIGER, JADE, MOONSTONE, TOPAZ, OPAL, DIAMOND }; for (int i = 0; i < 10; i++) { unpack(PK_BIG00 + T[i], &s_big[i], s_room + i * BIGN, s_bpal[i], t); s_bigid[i] = (int8_t)T[i]; } s_nbig = 10;
}
