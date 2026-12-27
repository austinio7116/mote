/* Islefall — the glass: health, pockets, map, crosshair, the feed. */
#include "isle.h"
#include "hudfont.h"
#include "icons.h"
int g_building, g_offer = -1, g_lbheld, g_climb, g_crossy = 64; float g_hitmark;
static const char *s_msg; static float s_mt; static struct { int8_t k, v; float t; } s_feed[3]; static struct { Vec3 p; int16_t n; uint8_t col; float t; } s_dm[8]; static int s_nd;
static const char *const BN[24] = { "YOU", "PIP", "MOSS", "ZEPH", "RUSTY", "KIWI", "ODIN", "FERN", "JAX", "LUMA", "BISCUIT", "TANK", "SORA", "NIX", "WREN", "DUKE", "MANGO", "ECHO", "BRIAR", "VOLT", "POPPY", "GRIM", "INKY", "COMET" };
const char *actor_name(int i) { return i >= 0 && i < 24 ? BN[i] : "THE HAZE"; }
void hud_msg(const char *s, float t) { s_msg = s; s_mt = t; }
void hud_feed(int k, int v) { s_feed[2] = s_feed[1]; s_feed[1] = s_feed[0]; s_feed[0].k = (int8_t)k; s_feed[0].v = (int8_t)v; s_feed[0].t = 4; }
void hud_dmg(Vec3 p, int n, int col) { s_dm[s_nd].p = v3_add(p, v3(srnd() * 0.3f, 0, srnd() * 0.3f)); s_dm[s_nd].n = (int16_t)n; s_dm[s_nd].col = (uint8_t)col; s_dm[s_nd].t = 0.8f; s_nd = (s_nd + 1) & 7; }
void hud_tick(float dt) { if (s_mt > 0) s_mt -= dt; if (g_hitmark > 0) g_hitmark -= dt; for (int i = 0; i < 3; i++) if (s_feed[i].t > 0) s_feed[i].t -= dt; for (int i = 0; i < 8; i++) if (s_dm[i].t > 0) { s_dm[i].t -= dt; s_dm[i].p.y += dt * 1.2f; } }
void hud_text(uint16_t *fb, int x, int y, int col, const char *s) { for (; *s; s++, x += 4) { int c = *s; if (c >= 'a' && c <= 'z') c -= 32; if (c <= 32 || c > 95 || x < -3 || x > 127 || y < 0 || y > 122) continue; g_api->blit(fb, &hudfont_img, x, y, (c - 32) * 4, col * 6, 4, 6, 0, 0, 128); } }
static void shade(uint16_t *fb, int x0, int y0, int w, int h, int k) { for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (x >= 0 && y >= 0 && x < 128 && y < 128) fb[y * 128 + x] = scale565(fb[y * 128 + x], k); }
void hud_textc(uint16_t *fb, int cx, int y, int col, const char *s) { int w = (int)strlen(s) * 4; shade(fb, cx - w / 2 - 2, y - 1, w + 3, 7, 14); hud_text(fb, cx - w / 2, y, col, s); }
char *fmt_num(char *b, int v) { char t[8]; int n = 0, q = 0; if (v < 0) { b[q++] = '-'; v = -v; } do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 7); while (n) b[q++] = t[--n]; b[q] = 0; return b; }
void hud_num(uint16_t *fb, int x, int y, int col, int v) { char b[10]; hud_text(fb, x, y, col, fmt_num(b, v)); }
static void rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int f) { g_api->draw_rect(fb, x, y, w, h, c, f, 0, 128); }
static void line(uint16_t *fb, int a, int b, int c, int d, uint16_t k) { g_api->draw_line(fb, a, b, c, d, k, 0, 128); }
static void px(uint16_t *fb, int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < 128 && y < 128) fb[y * 128 + x] = c; }
void hud_bigtext(uint16_t *fb, int size, int y, uint16_t col, const char *s) { const MoteFont *f = g_api->ui_font(size); static const int8_t O[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, 2 }, { 0, 2 } }; for (int k = 0; k < 8; k++) mote_ftextc(g_api, fb, f, 64 + O[k][0], y + O[k][1], RGB(20, 34, 84), s); mote_ftextc(g_api, fb, f, 64, y, col, s); }
/* small: turned with you, 26 across, 1 px to 5 m. full: the island, north up */
NOINL void hud_map(uint16_t *fb, int x0, int y0, int size, int full) {
    float sc = full ? 600.0f / size : 5.0f; Mat3 f = yaw_frame(ME->yaw); Vec3 c = full ? v3(0, 0, 0) : ME->pos; int h = size / 2; if (full) { f = m3_identity(); }
#define MP(wx, wz, sx, sy) { float dx_ = (wx) - c.x, dz_ = (wz) - c.z; sx = x0 + h + (int)lroundf((dx_ * f.r[0].x + dz_ * f.r[0].z) / sc); sy = y0 + h - (int)lroundf((dx_ * f.r[2].x + dz_ * f.r[2].z) / sc); }
    for (int y = 0; y < size; y++) for (int x = 0; x < size; x++) { float u = (x - h) * sc, v = (h - y) * sc; float wx = c.x + f.r[0].x * u + f.r[2].x * v, wz = c.z + f.r[0].z * u + f.r[2].z * v; uint16_t k = land_mapcol(wx, wz); float zx = wx - g_zone.x, zz = wz - g_zone.z; if (g_zone.phase >= 0 && zx * zx + zz * zz > g_zone.r * g_zone.r) k = mix565(k, RGB(240, 70, 90), 14); px(fb, x0 + x, y0 + y, k); }
    for (int i = 0; i < g_nhouse; i++) { int a, b; MP(g_house[i].x + g_house[i].w / 2, g_house[i].z + g_house[i].d / 2, a, b); int w = full ? 1 : 2; for (int q = 0; q < w; q++) for (int p = 0; p < w; p++) if (a + p > x0 && a + p < x0 + size - 1 && b + q > y0 && b + q < y0 + size - 1) px(fb, a + p, b + q, full ? RGB(90, 70, 70) : g_house[i].wall); }
    if (g_zone.phase >= 0) for (int k = 0; k < 72; k++) { float a = k * 0.08727f; int p, q; MP(g_zone.nx + cosf(a) * g_zone.nr, g_zone.nz + sinf(a) * g_zone.nr, p, q); if (p >= x0 && q >= y0 && p < x0 + size && q < y0 + size) px(fb, p, q, 0xFFFF); }
    { int p, q; MP(ME->pos.x, ME->pos.z, p, q); px(fb, p, q, RGB(255, 240, 60)); px(fb, p - 1, q + 1, RGB(255, 240, 60)); px(fb, p + 1, q + 1, RGB(255, 240, 60)); px(fb, p, q - 1, 0xFFFF); if (full) { rect(fb, p - 2, q - 2, 5, 5, 0xFFFF, 0); } }
    for (int i = 1; i < NACT && !full; i++) if (g_a[i].st != A_OUT && g_a[i].cd > 0 && g_a[i].kick > 0) { int p, q; MP(g_a[i].pos.x, g_a[i].pos.z, p, q); if (p > x0 && q > y0 && p < x0 + size && q < y0 + size) { px(fb, p, q, RGB(255, 40, 40)); px(fb, p + 1, q, RGB(255, 40, 40)); } }   /* gunfire shows */
    if (full && size > 90) for (int i = 0; i < NPLACE; i++) { int p, q; MP(PLACE[i].x, PLACE[i].z, p, q); int w = (int)strlen(PLACE[i].name) * 2; p = p - w < x0 ? x0 + w : p + w > x0 + size ? x0 + size - w : p; hud_text(fb, p - w + 1, q + 4, 5, PLACE[i].name); hud_text(fb, p - w, q + 3, 3, PLACE[i].name); }
    for (int i = 0; i < 2; i++) if (g_drop[i].on && ((int)(g_time * 4) & 3)) { int p, q; MP(g_drop[i].p.x, g_drop[i].p.z, p, q); p = p < x0 + 2 ? x0 + 2 : p > x0 + size - 3 ? x0 + size - 3 : p; q = q < y0 + 2 ? y0 + 2 : q > y0 + size - 3 ? y0 + size - 3 : q; rect(fb, p - 1, q - 1, 3, 3, RGB(60, 200, 255), 1); rect(fb, p - 2, q - 2, 5, 5, 0xFFFF, 0); }      /* a supply drop, at the edge if it is further off */
    rect(fb, x0 - 1, y0 - 1, size + 2, size + 2, RGB(20, 34, 84), 0);
}
NOINL void hud_draw(uint16_t *fb) {
    const Actor *a = ME; char b[16]; const Item *it = &a->inv[a->slot];
    for (int i = 0; i < 8; i++) if (s_dm[i].t > 0) { int x, y; if (view_project(s_dm[i].p, &x, &y) && x > 0 && x < 120 && y > 2 && y < 118) { fmt_num(b, s_dm[i].n); int w = (int)strlen(b) * 2; hud_text(fb, x - w + 1, y + 1, 5, b); hud_text(fb, x - w, y, s_dm[i].col, b); } }
    if (zone_out(a->pos) && a->st == A_GROUND) for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = mix565(fb[y * 128 + x], RGB(240, 60, 90), 8);
    /* who is locked: brackets, a name, what it has left */
    if (a->target >= 0 && g_a[a->target].st != A_OUT) { const Actor *t = &g_a[a->target]; int x, y, u, v; if (view_project(v3_add(t->pos, v3(0, 0.9f, 0)), &x, &y) && view_project(v3_add(t->pos, v3(0, 2.0f, 0)), &u, &v)) { int h = clampf(y - v, 4, 40), k = 2 + h / 6, w = h * 2 / 3 + 2; uint16_t c = a->focus > 0.8f ? RGB(255, 70, 60) : RGB(255, 210, 70); for (int q = 0; q < 4; q++) { int cx = x + (q & 1 ? w : -w), cy = y + (q & 2 ? h : -h), dx = q & 1 ? -1 : 1, dy = q & 2 ? -1 : 1; line(fb, cx, cy, cx + dx * k, cy, c); line(fb, cx, cy, cx, cy + dy * k, c); }
            rect(fb, x - 8, y - h - 6, 17, 4, RGB(20, 24, 40), 1); if (t->sh > 0) line(fb, x - 7, y - h - 5, x - 7 + (int)(t->sh * 0.14f), y - h - 5, RGB(90, 200, 255)); line(fb, x - 7, y - h - 4, x - 7 + (int)(t->hp * 0.14f), y - h - 4, RGB(110, 240, 110)); } }
    /* the crosshair opens and closes with how true you shoot */
    if (a->st == A_GROUND && !g_building) { int Y = g_crossy, g = 3 + (int)((1 - a->focus) * 3) + (int)(a->kick * 3); uint16_t c = 0xFFFF; if (it->type == IT_SHOTGUN) g_api->draw_circle(fb, 64, Y, 9 + g / 2, c, 0, 0, 128); else { line(fb, 64 - g - 3, Y, 64 - g, Y, c); line(fb, 64 + g, Y, 64 + g + 3, Y, c); line(fb, 64, Y - g - 3, 64, Y - g, c); line(fb, 64, Y + g, 64, Y + g + 3, c); } px(fb, 64, Y, c);
        if (g_hitmark > 0) { uint16_t k = g_hitmark > 0.19f ? RGB(255, 210, 50) : 0xFFFF; for (int q = 2; q < 6; q++) { px(fb, 64 - q, Y - q, k); px(fb, 64 + q, Y - q, k); px(fb, 64 - q, Y + q, k); px(fb, 64 + q, Y + q, k); } } }
    hud_map(fb, 2, 2, 27, 0);
    /* top right: how many are left, how many you put out; the haze's clock */
    shade(fb, 97, 1, 30, 15, 12); hud_text(fb, 99, 2, 3, "LEFT"); hud_num(fb, 118, 2, 1, g_alive); hud_text(fb, 99, 9, 3, "OUTS"); hud_num(fb, 118, 9, 2, a->kills);
    if (g_zone.phase >= 0 && g_zone.t > 0) { int s = (int)g_zone.t; b[0] = (char)('0' + s / 60); b[1] = ':'; b[2] = (char)('0' + s % 60 / 10); b[3] = (char)('0' + s % 10); b[4] = 0; hud_textc(fb, 64, 2, g_zone.shrinking ? 2 : 4, b); if (zone_out(a->pos)) hud_textc(fb, 64, 10, 2, "GET OUT OF THE HAZE"); else if (g_zone.shrinking) hud_text(fb, 74, 2, 2, "CLOSING"); }
    for (int i = 0, y = 19; i < 3; i++) if (s_feed[i].t > 0) { const char *k = actor_name(s_feed[i].k), *v = actor_name(s_feed[i].v); int w = (int)(strlen(k) + strlen(v)) * 4 + 8, x = 126 - w; shade(fb, x - 1, y - 1, w + 2, 7, 14); hud_text(fb, x, y, s_feed[i].k == 0 ? 1 : 3, k); hud_text(fb, x + (int)strlen(k) * 4 + 2, y, 5, ">"); hud_text(fb, x + (int)strlen(k) * 4 + 8, y, s_feed[i].v == 0 ? 2 : 4, v); y += 7; }
    /* bottom left: shield over health */
    shade(fb, 1, 111, 50, 16, 12); rect(fb, 3, 113, 36, 4, RGB(24, 44, 84), 1); rect(fb, 3, 113, (int)(a->sh * 0.36f), 4, RGB(70, 170, 255), 1); hud_num(fb, 40, 113, 4, (int)a->sh); rect(fb, 3, 120, 36, 5, RGB(24, 60, 40), 1); rect(fb, 3, 120, (int)(a->hp * 0.36f), 5, a->hp > 35 ? RGB(90, 220, 90) : RGB(255, 80, 60), 1); hud_num(fb, 40, 120, a->hp > 35 ? 0 : 2, (int)(a->hp + 0.99f));
    /* bottom right: the pockets */
    if (!g_building) for (int k = 0; k < NSLOT; k++) { int x = 56 + k * 18, y = k == a->slot ? 113 : 116; const Item *q = &a->inv[k]; uint16_t c = IS_GUN(q->type) ? RARECOL[q->rare] : q->type ? RGB(110, 190, 200) : RGB(60, 70, 96); shade(fb, x, y, 17, 11, 12); rect(fb, x, y + 9, 17, 2, c, 1); if (q->type) { g_api->blit(fb, &icons_img, x + 2, y, q->type * 14, 0, 14, 9, 0, 0, 128); if (!IS_GUN(q->type)) hud_num(fb, x + 13, y + 3, 3, q->n); } if (k == a->slot) rect(fb, x - 1, y - 1, 19, 13, 0xFFFF, 0); }
    if (IS_GUN(it->type) && !g_building) { fmt_num(b, it->n); int w = (int)strlen(b) * 4; char r[8]; fmt_num(r, a->ammo / GUN[it->type].cost); int w2 = (int)strlen(r) * 4; shade(fb, 124 - w - w2 - 4, 104, w + w2 + 6, 7, 14); hud_text(fb, 126 - w2, 105, 5, r); hud_text(fb, 126 - w2 - 4 - w, 105, it->n ? 3 : 2, b); hud_text(fb, 126 - w2 - 4, 105, 5, "/"); if (a->reload > 0) { rect(fb, 54, 74, 21, 3, RGB(20, 24, 40), 1); rect(fb, 55, 75, (int)(19 * (1 - a->reload / GUN[it->type].reload)), 1, 0xFFFF, 1); } }
    { fmt_num(b, a->mats); shade(fb, 1, 103, 8 + (int)strlen(b) * 4, 7, 14); rect(fb, 2, 104, 5, 5, RGB(214, 160, 96), 1); line(fb, 2, 106, 6, 106, RGB(150, 100, 56)); hud_text(fb, 9, 104, a->mats < 10 ? 2 : 1, b); }
    if (a->use > 0) { float m = it->type == IT_SHIELD ? 1.8f : 3.0f; rect(fb, 48, 78, 33, 5, RGB(20, 24, 40), 1); rect(fb, 49, 79, (int)(31 * clampf(a->use / m, 0, 1)), 3, it->type == IT_SHIELD ? RGB(90, 200, 255) : RGB(110, 240, 110), 1); }
    if (g_building) { shade(fb, 55, 99, 72, 28, 12); hud_text(fb, 57, 101, 1, "BUILD, 10 A PIECE"); hud_text(fb, 57, 108, 3, "B WALL    A RAMP"); hud_text(fb, 57, 115, 3, "DOWN FLOOR"); hud_text(fb, 57, 121, 4, "LB  FOUR WALLS"); }
    if (g_climb && g_offer < 0 && !g_building) hud_textc(fb, 64, 94, 4, g_climb == 1 ? "A: THROUGH THE WINDOW" : "A: CLIMB");
    if (g_offer >= 0) { const Item *q = &g_loot[g_offer].it; const char *n = IS_GUN(q->type) ? GUN[q->type].name : q->type == IT_MEDKIT ? "MEDKIT" : q->type == IT_GRENADE ? "GRENADES" : q->type == IT_PAD ? "LAUNCH PAD" : "SHIELD"; char m[24]; strcpy(m, "A: TAKE "); strcat(m, n); hud_textc(fb, 64, 94, 1, m); if (IS_GUN(q->type)) rect(fb, 64 - (int)strlen(m) * 2, 100, (int)strlen(m) * 4, 1, RARECOL[q->rare], 1); }
    if (s_mt > 0 && s_msg) hud_textc(fb, 64, 40, 3, s_msg);
}
