/* Ironstride — the cockpit: the cabin (assets/gen_cockpit.py), which sways with the walk and is lit by the world outside, its three screens, the gauges in its posts, and what is
 * drawn on the glass. Three places for words, so nothing is written over anything else: under the compass (g_hud_y, line by line), the two sides below that, and the band under the crosshair. */
#include "iron.h"
#include "font5.h"
#include "cockpit_a.h"
#include "cockpit_b.h"
#include "cockpit_c.h"

extern float g_aim_range; extern int g_aim_on;       /* what the crosshair is on (game.c) */
extern int g_cockpit, g_zoom; extern uint8_t g_los[MAXMECH];
float g_hitmark, g_killmark, g_hurt, g_hurt_at, g_cabin; int g_hud_y;
static const char *s_msg; static float s_msg_t, s_msg_n, s_t, s_static, s_seen[NSEC], s_secflash[NSEC], s_glow; 
#define NFIG 5
static uint8_t s_fig[NFIG][FIG_W * FIG_H]; static int8_t s_figof[NFIG];
void hud_msg(const char *s, float t) { s_msg = s; s_msg_t = t; s_msg_n = 0; sfx(SX_RADIO, 0.7f); }
int hud_talking(void) { return s_msg_t > 0 && s_msg; }
void hud_tick(float dt) {
    s_t += dt; if (s_msg_t > 0) s_msg_t -= dt; s_msg_n += dt * 40; if (g_hitmark > 0) g_hitmark -= dt; if (g_killmark > 0) g_killmark -= dt; if (g_hurt > 0) g_hurt -= dt * 0.9f; if (s_static > 0) s_static -= dt; s_glow = fmaxf(g_cabin, s_glow - dt * 4); g_cabin = 0;
    for (int k = 0; k < NSEC; k++) { float v = PLAYER->armor[k] + PLAYER->inner[k]; if (v < s_seen[k] - 0.01f) { s_secflash[k] = 0.5f; if (g_hurt > 0.9f) s_static = 0.16f; } s_seen[k] = v; if (s_secflash[k] > 0) s_secflash[k] -= dt; }
}

/* ---- letters */
static const uint16_t INK[6] = { RGB(120, 255, 140), RGB(255, 200, 70), RGB(255, 92, 72), RGB(255, 255, 255), RGB(120, 224, 255), RGB(150, 84, 76) };
static int glyph(int c) { if (c >= 'a' && c <= 'z') c -= 32; return c < 32 || c > 95 ? 0 : c - 32; }
int hud_textw(const char *s) { int w = 0; for (; *s; s++) w += FONT5[glyph(*s)][0] + 1; return w ? w - 1 : 0; }
static inline void px(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c; }
static inline void mixpx(uint16_t *fb, int x, int y, uint16_t c, int k) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = mix565(fb[y * 128 + x], c, k); }
void hud_ink(uint16_t *fb, int x, int y, uint16_t col, const char *s, int shade) {      /* shade: a dark edge below right, for words out on the glass */
    for (; *s; s++) { const uint8_t *g = FONT5[glyph(*s)]; for (int j = 0; j < 5; j++) for (int i = 0; i < g[0]; i++) if (g[1 + j] >> (4 - i) & 1) { if (shade) { mixpx(fb, x + i + 1, y + j + 1, 0, 22); } } if (!shade) { for (int j = 0; j < 5; j++) for (int i = 0; i < g[0]; i++) if (g[1 + j] >> (4 - i) & 1) px(fb, x + i, y + j, col); } else for (int j = 0; j < 5; j++) for (int i = 0; i < g[0]; i++) if (g[1 + j] >> (4 - i) & 1) px(fb, x + i, y + j, col); x += g[0] + 1; }
}
void hud_text(uint16_t *fb, int x, int y, int col, const char *s) { hud_ink(fb, x, y, INK[col], s, 0); }
static char *num(char *o, int v) { char b[8]; int n = 0; if (v < 0) { *o++ = '-'; v = -v; } do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 7); while (n) *o++ = b[--n]; *o = 0; return o; }
void hud_num(uint16_t *fb, int x, int y, int col, int v) { char b[12]; num(b, v); hud_text(fb, x, y, col, b); }
static void rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int fill) { g_api->draw_rect(fb, x, y, w, h, c, fill, 0, 128); }
static void line(uint16_t *fb, int x0, int y0, int x1, int y1, uint16_t c) { g_api->draw_line(fb, x0, y0, x1, y1, c, 0, 128); }
static void veil(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int k) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) mixpx(fb, i, j, c, k); }
int hud_board(uint16_t *fb, int y, const char *s, uint16_t col) {      /* too long for one line: broken at a space near the middle */
    int w = hud_textw(s); if (w > 92) { char a[40]; int n = (int)strlen(s), cut = -1; for (int i = 0; i < n && i < 39; i++) if (s[i] == ' ' && (cut < 0 || abs(i - n / 2) < abs(cut - n / 2))) cut = i; if (cut > 0) { memcpy(a, s, (size_t)cut); a[cut] = 0; y = hud_board(fb, y, a, col); return hud_board(fb, y - 1, s + cut + 1, col); } }
    veil(fb, 64 - w / 2 - 3, y, w + 6, 8, RGB(4, 10, 12), 20); hud_ink(fb, 64 - w / 2, y + 2, col, s, 0); return y + 9;
}

#define GREEN RGB(110, 255, 130)
#define AMBER RGB(255, 200, 60)
#define RED   RGB(255, 80, 60)
#define CYAN  RGB(110, 220, 255)
static uint16_t cond(float f) { return f > 0.66f ? RGB(96, 236, 128) : f > 0.4f ? RGB(220, 232, 80) : f > 0.18f ? RGB(255, 160, 50) : RGB(255, 70, 56); }
/* a mech's figure, each section coloured by what it has left (0..1; less than 0: gone, only a dark shape); flash: sections just hit */
NOINL void hud_figure(uint16_t *fb, int x, int y, int chassis, const float *left, uint32_t flash) {
    static uint32_t s_use[NFIG], s_n; int q = -1, old = 0; for (int i = 0; i < NFIG; i++) { if (s_figof[i] == chassis + 1) q = i; if (s_use[i] < s_use[old]) old = i; } if (q < 0) { q = old; s_figof[q] = (int8_t)(chassis + 1); mech_figure(chassis, s_fig[q]); } s_use[q] = ++s_n;
    uint16_t col[NSEC][8]; for (int s = 0; s < NSEC; s++) { uint16_t c = left[s] < 0 ? RGB(66, 40, 44) : cond(left[s]); if ((flash >> s & 1) && ((int)(s_t * 14) & 1)) c = 0xFFFF; for (int k = 0; k < 8; k++) col[s][k] = k > 5 ? mix565(c, 0xFFFF, (k - 5) * 7) : scale565(c, 7 + k * 5); }
    const uint8_t *p = s_fig[q]; for (int j = 0; j < FIG_H; j++) for (int i = 0; i < FIG_W; i++, p++) if (*p) px(fb, x + i, y + j, col[(*p & 15) - 1][*p >> 4]);
}
static void figure(uint16_t *fb, int x, int y, const Mech *m, int which) { const ChassisDef *c = &CHASSIS[m->chassis]; float f[NSEC]; uint32_t fl = 0; for (int s = 0; s < NSEC; s++) { f[s] = m->inner[s] <= 0 ? -1 : (m->armor[s] + m->inner[s]) / (float)(c->armor[s] + c->inner[s]); if (!which && s_secflash[s] > 0) fl |= 1u << s; } hud_figure(fb, x, y, m->chassis, f, fl); }

/* ---- the cabin: its colours are worked out afresh each frame, from the sun outside (brighter when you face it), the fires near by, and the alarm; its lamps shine by themselves */
static NOINL void cabin(uint16_t *fb, int ox, int oy, const Mech *p, float heading) {
    const MoteImage *ck = g_cockpit == 1 ? &cockpit_b_img : g_cockpit == 2 ? &cockpit_c_img : &cockpit_a_img; static uint16_t lut[64]; const Biome *b = &BIOME[g_biome];
    float face = 0.5f + 0.5f * (sinf(heading) * V.sun.x + cosf(heading) * V.sun.z) / 0.74f, k = 0.95f + 0.5f * face, R = 0.5f * k * (b->sunc[0] + b->sky_hor[0]) / 255.0f, G = 0.5f * k * (b->sunc[1] + b->sky_hor[1]) / 255.0f, B = 0.5f * k * (b->sunc[2] + b->sky_hor[2]) / 255.0f; R = fmaxf(R * 0.8f + 0.18f, 0.6f); G = fmaxf(G * 0.8f + 0.18f, 0.6f); B = fmaxf(B * 0.8f + 0.2f, 0.66f);
    float f = clampf(s_glow, 0, 1.2f) * 0.8f; R += f; G += f * 0.62f; B += f * 0.25f; int hot = p->heat > 0.8f || p->shut > 0; float al = hot ? 0.5f + 0.5f * sinf(s_t * 9) : 0; al = fmaxf(al, clampf(g_hurt - 0.6f, 0, 0.4f)); R += al * 0.4f; G -= al * 0.12f; B -= al * 0.12f;
    static const uint16_t LAMP[3][4] = { { RGB(12, 44, 20), RGB(28, 112, 48), RGB(80, 224, 112), RGB(208, 255, 208) }, { RGB(60, 36, 8), RGB(148, 84, 12), RGB(240, 160, 32), RGB(255, 232, 160) }, { RGB(58, 12, 12), RGB(140, 28, 24), RGB(232, 64, 48), RGB(255, 176, 144) } };
    for (int i = 0; i < 64; i++) { uint16_t c = ck->palette[i]; if (c == ck->key) { lut[i] = c; continue; } int lamp = -1; for (int l = 0; l < 3; l++) for (int q = 0; q < 4; q++) if (LAMP[l][q] == c) lamp = l;
        if (lamp >= 0) { int on = lamp == 0 ? p->shut <= 0 : lamp == 1 ? p->heat < 0.55f || ((int)(s_t * 5) & 1) : !hot || ((int)(s_t * 6) & 1); lut[i] = on ? c : scale565(c, 11); continue; }
        int r = (int)((c >> 11) * R), g = (int)((c >> 5 & 63) * G), bl = (int)((c & 31) * B); lut[i] = (uint16_t)((r > 31 ? 31 : r < 0 ? 0 : r) << 11 | (g > 63 ? 63 : g < 0 ? 0 : g) << 5 | (bl > 31 ? 31 : bl < 0 ? 0 : bl)); }
    for (int y = 0; y < 128; y++) { int v = y + 12 - oy; if ((unsigned)v >= 152) continue; const uint8_t *s = ck->indices + v * 160 + 16 - ox; uint16_t *d = fb + y * 128; for (int x = 0; x < 128; x++) { uint16_t c = lut[s[x]]; if (c != 0xF81F) d[x] = c; } }
}
/* a screen's dark glass: a little light at its middle, and the lines of the picture */
static void screen(uint16_t *fb, int x, int y, int w, int h, int dead) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int e = i < 2 || j < 2 || i >= w - 2 || j >= h - 2; px(fb, x + i, y + j, dead ? RGB(6, 8, 10) : j & 1 ? e ? RGB(6, 18, 18) : RGB(8, 26, 26) : e ? RGB(8, 24, 24) : RGB(12, 36, 34)); } }
static void snow(uint16_t *fb, int x, int y, int w, int h) { uint32_t q = (uint32_t)(s_t * 60) * 7919u + (uint32_t)x; for (int j = 0; j < h; j++) { q = hash32(q + (uint32_t)j); if (q & 1) for (int i = 0; i < w; i++) if (hash32(q + (uint32_t)i) % 5 < 2) mixpx(fb, x + i, y + j, RGB(200, 255, 230), 14); } }
static NOINL void radar(uint16_t *fb, int X, int Y, const Mech *p, float heading) {      /* 38 x 28, you a little below the middle, up is where the guns point; 450 m to the top */
    int cx = X + 19, cy = Y + 15; const float S = 14 / 450.0f; const Mat3 f = yaw_frame(heading); const float hs = tanf(35 * PI / 180);
    for (int j = 0; j < 28; j++) for (int i = 0; i < 38; i++) { int dx = i - 19, dy = 15 - j; if (dy > 0 && abs(dx) < dy * hs) mixpx(fb, X + i, Y + j, RGB(60, 170, 120), 5); int r2 = dx * dx + dy * dy; if ((r2 >= 42 && r2 < 56) || (r2 >= 182 && r2 < 208)) mixpx(fb, X + i, Y + j, RGB(70, 200, 130), 10); }
    float sw = s_t * 2.2f; for (int r = 1; r < 24; r++) { int x = (int)(sinf(sw) * r), y = (int)(cosf(sw) * r); if (abs(x) < 19 && y < 15 && y > -13) mixpx(fb, cx + x, cy - y, RGB(120, 255, 170), 12); }
#define ON_RADAR(P, x, y) Vec3 d_ = v3_sub(P, p->pos); int x = (int)lroundf(v3_dot(d_, f.r[0]) * S), y = (int)lroundf(v3_dot(d_, f.r[2]) * S)
    for (int i = 0; i < g_nst; i++) if (g_st[i].alive) { ON_RADAR(v3(g_st[i].x, p->pos.y, g_st[i].z), x, y); if (abs(x) > 18 || y > 14 || y < -12) continue; int gun = g_st[i].type == ST_TURRET && g_st[i].side == 1; if (gun) px(fb, cx + x, cy - y, AMBER); else mixpx(fb, cx + x, cy - y, RGB(110, 160, 150), 14); }
    if (g_nav_on) { ON_RADAR(g_nav, x, y); float k = fmaxf(fabsf((float)x) / 17, y > 0 ? y / 13.0f : -y / 11.0f); if (k > 1) { x = (int)(x / k); y = (int)(y / k); } px(fb, cx + x, cy - y - 1, CYAN); px(fb, cx + x - 1, cy - y, CYAN); px(fb, cx + x + 1, cy - y, CYAN); px(fb, cx + x, cy - y + 1, CYAN); }
    for (int i = 1; i < MAXMECH; i++) { const Mech *m = &g_mech[i]; if (!m->alive) continue; ON_RADAR(m->pos, x, y); float k = fmaxf(fabsf((float)x) / 17, y > 0 ? y / 13.0f : -y / 11.0f); int edge = k > 1; if (edge) { x = (int)(x / k); y = (int)(y / k); } uint16_t c = m->side == 1 ? (m->boss ? RGB(230, 130, 255) : RED) : CYAN; if (edge) c = scale565(c, 20);
        px(fb, cx + x, cy - y, c); if (!edge) { px(fb, cx + x + 1, cy - y, c); px(fb, cx + x, cy - y + 1, c); px(fb, cx + x + 1, cy - y + 1, c); } if (p->target == i && ((int)(s_t * 5) & 1)) { px(fb, cx + x - 1, cy - y - 1, 0xFFFF); px(fb, cx + x + 2, cy - y - 1, 0xFFFF); px(fb, cx + x - 1, cy - y + 2, 0xFFFF); px(fb, cx + x + 2, cy - y + 2, 0xFFFF); } }
    float ls = sinf(-p->twist), lc = cosf(-p->twist); for (int r = 2; r < 6; r++) px(fb, cx + (int)lroundf(ls * r), cy - (int)lroundf(lc * r), RGB(255, 236, 150)); px(fb, cx, cy, 0xFFFF); px(fb, cx - 1, cy + 1, 0xFFFF); px(fb, cx + 1, cy + 1, 0xFFFF);      /* the short bright line: which way the legs walk */
}
static NOINL void weapons(uint16_t *fb, int X, int Y, const Mech *p) {      /* 32 x 26: the three groups, and the weapons of the chosen one; the same kind counts once, with how many are ready */
    for (int g = 1; g <= 3; g++) { int has = 0; for (int i = 0; i < p->nwp; i++) has |= p->wp[i].group == g; int on = g == p->group, x = X + 1 + (g - 1) * 10; if (on) rect(fb, x, Y + 1, 9, 6, AMBER, 1); else if (has) rect(fb, x, Y + 1, 9, 6, RGB(24, 70, 62), 1); char b[2] = { (char)('0' + g), 0 }; hud_ink(fb, x + 3, Y + 1, on ? RGB(40, 20, 0) : has ? RGB(130, 200, 180) : RGB(30, 66, 62), b, 0); }
    struct { uint8_t type, n, up, ready; int ammo; float load; } r[MAXWP]; int nr = 0; for (int i = 0; i < p->nwp; i++) { const Weapon *w = &p->wp[i]; if (w->group != p->group) continue; int k = 0; while (k < nr && r[k].type != w->type) k++; if (k == nr) { nr++; memset(&r[k], 0, sizeof r[k]); r[k].type = w->type; r[k].ammo = -1; } r[k].n++; if (!mech_has(p, w->sec)) continue; r[k].up++; if (w->ammo >= 0) r[k].ammo = (r[k].ammo < 0 ? 0 : r[k].ammo) + w->ammo; float l = w->ammo == 0 ? 0 : w->cd > 0 ? 1 - w->cd / WEAPON[w->type].reload : 1; r[k].load += l; if (l >= 1) r[k].ready++; }
    int first = nr > 3 ? (int)(s_t * 0.5f) % (nr - 2) : 0; for (int k = 0; k < 3 && k + first < nr; k++) { int i = k + first, y = Y + 8 + k * 6, dead = !r[i].up || r[i].ammo == 0; float l = r[i].up ? clampf(r[i].load / r[i].up, 0, 1) : 0; if (!dead) veil(fb, X, y, (int)(32 * l), 6, l >= 1 ? RGB(40, 170, 90) : RGB(200, 130, 30), 9);
        uint16_t c = dead ? RGB(190, 60, 54) : r[i].ready == r[i].up ? RGB(170, 255, 180) : r[i].ready ? RGB(220, 240, 130) : RGB(255, 190, 80); hud_ink(fb, X + 1, y, c, WEAPON[r[i].type].tag, 0); char b[12]; if (r[i].ammo >= 0) { num(b, r[i].ammo); hud_ink(fb, X + 31 - hud_textw(b), y, c, b, 0); } else if (r[i].n > 1) { b[0] = '*'; num(b + 1, r[i].up); b[0] = 'x'; hud_ink(fb, X + 31 - hud_textw(b), y, dead ? c : RGB(100, 190, 150), b, 0); } if (dead) line(fb, X + 1, y + 2, X + hud_textw(WEAPON[r[i].type].tag), y + 2, RED); }
}
static void segs(uint16_t *fb, int x, int y1, int n, int lit, uint16_t (*col)(int)) { for (int i = 0; i < n; i++) { uint16_t c = col(i); if (i >= lit) c = scale565(c, 6); for (int k = 0; k < 5; k++) { px(fb, x + k, y1 - i * 3, c); px(fb, x + k, y1 - i * 3 - 1, scale565(c, 24)); } } }
static uint16_t heatcol(int i) { return i > 11 ? RGB(255, 60, 40) : i > 7 ? RGB(255, 180, 40) : RGB(90, 220, 200); } static uint16_t thrcol(int i) { return i < 4 ? RGB(255, 180, 60) : i > 12 ? RGB(190, 255, 160) : RGB(80, 230, 120); }
/* broken glass: a star of cracks, the same ones each time */
static NOINL void cracks(uint16_t *fb, int cx, int cy, int seed, int len) { for (int a = 0; a < 7; a++) { float d = a * 0.9f + (hash32((uint32_t)(seed + a)) & 255) / 400.0f, x = cx, y = cy; int n = len / 2 + (int)(hash32((uint32_t)(seed * 3 + a)) % (uint32_t)len); for (int i = 0; i < n; i++) { if (i % 6 == 0) d += ((int)(hash32((uint32_t)(seed + a * 31 + i)) & 255) - 128) / 300.0f; x += cosf(d); y += sinf(d); mixpx(fb, (int)x, (int)y, RGB(236, 246, 255), 20); mixpx(fb, (int)x + 1, (int)y + 1, RGB(10, 20, 30), 12); } } }

static void corner(uint16_t *fb, int sx, int sy, int w, int h, int k, uint16_t col) { for (int a = 0; a < 4; a++) { int cx = sx + ((a & 1) ? w : -w), cy = sy + ((a & 2) ? h : -h), dx = (a & 1) ? -1 : 1, dy = (a & 2) ? -1 : 1; line(fb, cx, cy, cx + dx * k, cy, col); line(fb, cx, cy, cx, cy + dy * k, col); } }
static void arrow(uint16_t *fb, int right, int y, uint16_t c) { for (int i = 0; i < 4; i++) for (int j = -(3 - i); j <= 3 - i; j++) { int x = right ? 104 + i : 23 - i; px(fb, x, y + j, c); } }
/* what is marked out in the world: the mechs in view, the way to go */
static NOINL void marks(uint16_t *fb, const Mech *p, float heading) {
    if (g_nav_on) { int sx, sy; Vec3 d = v3_sub(g_nav, p->pos); float dist = sqrtf(d.x * d.x + d.z * d.z), brg = wrap_pi(atan2f(d.x, d.z) - heading); Vec3 n = v3(g_nav.x, world_h(g_nav.x, g_nav.z) + 9, g_nav.z); if (dist > 25 && fabsf(brg) < 1.2f && view_project(n, &sx, &sy) && sx > 16 && sx < 112) { if (sy < 40) sy = 40; if (sy > 82) sy = 82; for (int i = -3; i <= 3; i++) { int q = 3 - abs(i); px(fb, sx + i, sy - q, CYAN); px(fb, sx + i, sy + q, CYAN); } px(fb, sx, sy, CYAN); if (abs(sx - 64) > 15 || abs(sy - 64) > 14) { char b[12]; num(b, (int)dist); hud_ink(fb, sx - hud_textw(b) / 2, sy + 6, CYAN, b, 1); } } }
    for (int i = 1; i < MAXMECH; i++) {
        const Mech *m = &g_mech[i]; int sx, sy, tx, ty; if (!m->alive) continue; Vec3 c = mech_centre(m); float dist = v3_len(v3_sub(c, V.pos)); int sel = p->target == i; uint16_t col = m->side == 1 ? (m->boss ? RGB(226, 130, 255) : RED) : CYAN;
        float brg = wrap_pi(atan2f(c.x - p->pos.x, c.z - p->pos.z) - heading); int in = dist < 700 && view_project(c, &sx, &sy) && sx > 10 && sx < 118; if (sel && !in) { if ((int)(s_t * 4) & 1) arrow(fb, brg > 0, 64, col); continue; } if (!in || !view_project(v3(c.x, m->pos.y + mech_height(m), c.z), &tx, &ty)) continue;
        int h = sy - ty; if (h < 5) h = 5; if (h > 40) h = 40; if (sy < -20 || sy > 110) continue; int hid = !g_los[i]; if (hid) col = scale565(col, 15);
        if (m->side != 1) { for (int q = 0; q < 3; q++) { px(fb, sx - q, ty - 3 - q, col); px(fb, sx + q, ty - 3 - q, col); } continue; } corner(fb, sx, sy, h, h, sel ? 3 : 1, col);
    }
}
static NOINL void reticle(uint16_t *fb, const Mech *p) {
    uint16_t c = g_aim_on ? RED : GREEN; int R = g_aim_on ? 8 : 10; for (int a = 0; a < 56; a++) { float t = a * 2 * PI / 56; float q = fmodf(t + PI / 4, PI / 2); if (q < 0.32f || q > PI / 2 - 0.32f) continue; int x = 64 + (int)lroundf(cosf(t) * R), y = 64 + (int)lroundf(sinf(t) * R); mixpx(fb, x + 1, y + 1, 0, 10); px(fb, x, y, c); }
    px(fb, 64, 64, c); for (int k = 0; k < 3; k++) { px(fb, 64 - R - 1 - k + 3, 64, c); px(fb, 64 + R + 1 + k - 3, 64, c); px(fb, 64, 64 + R + 1 + k - 3, c); }
    int n = 0, i0 = 0; for (int i = 0; i < p->nwp; i++) n += p->wp[i].group == p->group && mech_has(p, p->wp[i].sec); for (int i = 0; i < p->nwp; i++) { const Weapon *w = &p->wp[i]; if (w->group != p->group || !mech_has(p, w->sec)) continue; int x = 64 - n * 2 + i0++ * 4 + 1; uint16_t q = w->ammo == 0 ? RGB(150, 50, 44) : w->cd > 0 ? AMBER : GREEN; px(fb, x, 76, q); px(fb, x + 1, 76, q); px(fb, x, 77, q); px(fb, x + 1, 77, q); }      /* a dot for each weapon of the group: green, ready */
    if (g_hitmark > 0 || g_killmark > 0) { int kill = g_killmark > 0; uint16_t q = kill ? RED : 0xFFFF; for (int k = 3; k < (kill ? 8 : 6); k++) { px(fb, 64 - k, 64 - k, q); px(fb, 64 + k, 64 - k, q); px(fb, 64 - k, 64 + k, q); px(fb, 64 + k, 64 + k, q); } }
    if (g_aim_range < 790) { char b[10]; num(b, (int)g_aim_range); hud_ink(fb, 49 - hud_textw(b), 62, g_aim_on ? RGB(255, 140, 120) : GREEN, b, 1); } if (g_zoom) hud_ink(fb, 41, 70, AMBER, g_zoom == 1 ? "X2" : "X4", 1);
    if (g_hurt > 0) { float a = wrap_pi(g_hurt_at - (p->yaw + p->twist)); for (int k = -9; k <= 9; k++) { float t = a + k * 0.05f; for (int r = 17; r < 20; r++) mixpx(fb, 64 + (int)lroundf(sinf(t) * r), 64 - (int)lroundf(cosf(t) * r), RED, (int)(30 * clampf(g_hurt * 1.6f, 0, 1))); } }      /* where the fire comes from */
    if (fabsf(p->twist) > 0.03f) { int tw = (int)lroundf(p->twist / CHASSIS[p->chassis].twist * 16); for (int k = -16; k <= 16; k++) if (!(k & 3)) mixpx(fb, 64 + k, 80, GREEN, k ? 12 : 24); int s = tw > 0 ? 1 : -1; for (int k = 0; k != tw; k += s) px(fb, 64 + k, 80, GREEN); for (int j = -1; j <= 1; j++) px(fb, 64 + tw, 80 + j, 0xFFFF); }      /* how far the guns are turned from the way you walk */
}
static NOINL void compass(uint16_t *fb, int ox, int oy, const Mech *p, float heading) {
    int deg = (int)(heading * 57.2958f), y = 9 + oy; deg = ((deg % 360) + 360) % 360; veil(fb, 28 + ox, y - 2, 73, 9, RGB(4, 12, 16), 13); for (int d = -34; d <= 34; d++) { int a = ((deg + d) % 360 + 360) % 360, x = 64 + d + ox; if (a % 45 == 0) { static const char *const D[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" }; const char *s = D[a / 45]; int w = hud_textw(s); if (x - w / 2 > 28 + ox && x + w / 2 < 100 + ox) hud_ink(fb, x - w / 2, y, a % 90 ? RGB(150, 210, 190) : AMBER, s, 0); } else if (a % 15 == 0) { px(fb, x, y + 2, GREEN); px(fb, x, y + 3, GREEN); } else if (a % 5 == 0) mixpx(fb, x, y + 3, GREEN, 14); }
    for (int k = 0; k < 3; k++) for (int j = -k; j <= k; j++) px(fb, 64 + ox + j, y + 7 + k, k == 2 || abs(j) == k ? AMBER : AMBER);
    for (int i = 1; i < MAXMECH; i++) if (g_mech[i].alive && g_mech[i].side == 1) { Vec3 d = v3_sub(g_mech[i].pos, p->pos); if (d.x * d.x + d.z * d.z > 700 * 700) continue; float b = wrap_pi(atan2f(d.x, d.z) - heading) * 57.2958f; if (fabsf(b) < 35) { px(fb, 64 + (int)b + ox, y - 2, RED); px(fb, 64 + (int)b + ox, y - 1, RED); } }
    if (g_nav_on) { Vec3 d = v3_sub(g_nav, p->pos); int x = 64 + (int)clampf(wrap_pi(atan2f(d.x, d.z) - heading) * 57.2958f, -34, 34) + ox; for (int k = -2; k <= 2; k++) for (int j = -(2 - abs(k)); j <= 2 - abs(k); j++) px(fb, x + k, y + 7 + j, CYAN); }
}
/* the controls, one at a time, in the first fight of all: each stays until you have done it */
static NOINL int hints(uint16_t *fb, const Mech *p) {
    static uint8_t at, grp, moved; static float yaw0, tw0, pt0, since; extern int g_bot; if (g_co.missions > 0 || at > 5 || g_bot || g_contract.type == M_BOSS) return 0; static const char *const H[6] = { "HOLD LB, PRESS UP: WALK", "HOLD LB, LEFT OR RIGHT: TURN", "D-PAD: AIM", "A: FIRE   B: FIRE ALL", "TAP RB: NEXT WEAPON GROUP", "HOLD RB, PRESS UP: ZOOM" };
    if (!moved) { moved = 1; yaw0 = p->yaw; tw0 = p->twist; pt0 = p->pitch; grp = p->group; since = s_t; } int hot = 0; for (int i = 0; i < p->nwp; i++) hot |= p->wp[i].cd > 0;
    int ok = at == 0 ? p->thr > 0.2f : at == 1 ? fabsf(wrap_pi(p->yaw - yaw0)) > 0.25f : at == 2 ? fabsf(p->twist - tw0) + fabsf(p->pitch - pt0) > 0.15f : at == 3 ? hot : at == 4 ? p->group != grp : g_zoom > 0; if (s_t - since > 14) ok = 1;
    if (ok && s_t - since > 1.5f) { at++; moved = 0; return 0; } hud_board(fb, g_hud_y, H[at], RGB(255, 226, 130)); return 1;
}
NOINL void hud_draw(uint16_t *fb, float swx, float swy) {
    const Mech *p = PLAYER; int ox = (int)lroundf(swx), oy = (int)lroundf(swy); if (ox < -4) ox = -4; if (ox > 4) ox = 4; if (oy < -4) oy = -4; if (oy > 4) oy = 4; float heading = p->yaw + p->twist, left = mech_health(p); int dead = p->shut > 0 || !p->alive;
    if (left < 0.62f || p->armor[S_HEAD] <= 0) cracks(fb, 32 + ox, 36 + oy, 5, 16); if (left < 0.36f) cracks(fb, 96 + ox, 78 + oy, 23, 22);
    if (!dead) { marks(fb, p, heading); reticle(fb, p); }
    cabin(fb, ox, oy, p, heading);
    segs(fb, 4 + ox, 79 + oy, 15, dead ? 0 : (int)ceilf(clampf(p->heat, 0, 1) * 15), heatcol); { int t = (int)lroundf(p->thr * 11), lit = 4 + t; for (int i = 0; i < 15; i++) { int on = !dead && (t >= 0 ? i >= 4 && i < lit : i < 4 && i >= lit); uint16_t c = thrcol(i); if (!on) c = scale565(c, 6); for (int k = 0; k < 5; k++) { px(fb, 119 + ox + k, 79 + oy - i * 3, c); px(fb, 119 + ox + k, 78 + oy - i * 3, scale565(c, 24)); } } for (int k = 0; k < 5; k++) px(fb, 119 + ox + k, 68 + oy, RGB(220, 230, 230)); }
    screen(fb, 4 + ox, 100 + oy, 32, 26, dead); screen(fb, 45 + ox, 98 + oy, 38, 28, dead); screen(fb, 92 + ox, 100 + oy, 32, 26, dead);
    if (!dead) {
        figure(fb, 4 + ox, 100 + oy, p, 0); { int n = (int)ceilf(left * 11); for (int i = 0; i < 11; i++) for (int k = 0; k < 3; k++) px(fb, 31 + ox + k, 123 + oy - i * 2, i < n ? cond(left) : RGB(24, 60, 56)); }
        radar(fb, 45 + ox, 98 + oy, p, heading); weapons(fb, 92 + ox, 100 + oy, p); if (s_static > 0) { snow(fb, 4 + ox, 100 + oy, 32, 26); snow(fb, 45 + ox, 98 + oy, 38, 28); snow(fb, 92 + ox, 100 + oy, 32, 26); }
    } else if ((int)(s_t * 2) & 1) { hud_ink(fb, 50 + ox, 109 + oy, RED, "OFFLINE", 0); }
    if (dead) { if (p->alive) hud_board(fb, 52, "SHUT DOWN: COOLING", RED); g_hud_y = 20 + oy; if (s_msg_t > 0 && s_msg) hud_board(fb, g_hud_y, s_msg, 0xFFFF); return; }
    compass(fb, ox, oy, p, heading); g_hud_y = 21 + oy;
    const int msg = s_msg_t > 0 && s_msg; int say = msg;
    if (!say) say = hints(fb, p);
    if (!say || g_contract.type == M_BOSS) mission_hud(fb);
    if (p->target >= 0 && g_mech[p->target].alive && !say) { const Mech *t = &g_mech[p->target]; int x = 87 + ox, y = g_hud_y + (g_hud_y > 21 + oy ? 2 : 0), hid = !g_los[p->target]; uint16_t c = hid ? RGB(232, 150, 130) : RGB(255, 160, 140); const char *nm = CHASSIS[t->chassis].name; hud_ink(fb, 111 + ox - hud_textw(nm), y, c, nm, 1); figure(fb, x, y + 7, t, 1); char b[12]; char *e = num(b, (int)v3_len(v3_sub(t->pos, p->pos))); *e++ = 'M'; *e = 0; hud_ink(fb, 111 + ox - hud_textw(b), y + 35, c, b, 1); if (hid) hud_ink(fb, 111 + ox - hud_textw("HIDDEN"), y + 42, c, "HIDDEN", 1); }
    if (msg) { char b[40]; int n = (int)s_msg_n; if (n > 39) n = 39; strncpy(b, s_msg, 39); b[39] = 0; if (n < (int)strlen(b)) b[n] = 0; if (b[0]) hud_board(fb, g_hud_y, b, 0xFFFF); }
    if (p->heat > 0.8f && (int)(s_t * 5) & 1) hud_board(fb, 44, "TOO HOT", RED);
    { char b[8]; num(b, (int)(fabsf(p->speed) * 3.6f + 0.5f)); int w = hud_textw(b); hud_ink(fb, 120 + ox - w / 2, 84 + oy, RGB(150, 255, 170), b, 0); num(b, (int)(p->heat * 100)); w = hud_textw(b); hud_ink(fb, 6 + ox - w / 2 + (w > 10 ? 2 : 0), 84 + oy, p->heat > 0.8f ? RED : RGB(150, 230, 220), b, 0); }
}
