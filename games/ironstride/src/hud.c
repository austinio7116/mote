/* Ironstride — the cockpit: the canopy frame, which sways with the walk, and its instruments. */
#include "iron.h"
#include "hudfont.h"
#include "cockpit_a.h"
#include "cockpit_b.h"
#include "cockpit_c.h"

extern float g_aim_range; extern int g_aim_on;       /* what the crosshair is on (game.c) */
extern int g_cockpit, g_zoom; extern uint8_t g_los[MAXMECH];
static const char *s_msg; static float s_msg_t;
void hud_msg(const char *s, float t) { s_msg = s; s_msg_t = t; }
void hud_tick(float dt) { if (s_msg_t > 0) s_msg_t -= dt; }

int hud_textw(const char *s) { return (int)strlen(s) * 4 - 1; }
void hud_text(uint16_t *fb, int x, int y, int col, const char *s) {
    for (; *s; s++, x += 4) {
        int c = *s; if (c >= 'a' && c <= 'z') c -= 32;
        if (c <= 32 || c > 95 || x < -3 || x > 127 || y < 0 || y > 122) continue;
        g_api->blit(fb, &hudfont_img, x, y, (c - 32) * 4, col * 6, 4, 6, 0, 0, 128);
    }
}
void hud_num(uint16_t *fb, int x, int y, int col, int v) {
    char b[8]; int n = 0, neg = v < 0; if (neg) v = -v;
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 6);
    if (neg) b[n++] = '-';
    char o[8]; for (int i = 0; i < n; i++) o[i] = b[n - 1 - i]; o[n] = 0;
    hud_text(fb, x, y, col, o);
}
static void textc(uint16_t *fb, int cx, int y, int col, const char *s) { hud_text(fb, cx - hud_textw(s) / 2, y, col, s); }
static void rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int fill) { g_api->draw_rect(fb, x, y, w, h, c, fill, 0, 128); }
static void line(uint16_t *fb, int x0, int y0, int x1, int y1, uint16_t c) { g_api->draw_line(fb, x0, y0, x1, y1, c, 0, 128); }
static void px(uint16_t *fb, int x, int y, uint16_t c) { if (x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = c; }

#define GREEN RGB(110, 255, 130)
#define AMBER RGB(255, 200, 60)
#define RED   RGB(255, 80, 60)
static uint16_t cond(float f) { return f > 0.6f ? GREEN : f > 0.25f ? AMBER : f > 0 ? RED : RGB(50, 40, 44); }
/* the little figure of a mech, each part coloured by what armour it has left */
static void doll(uint16_t *fb, int x, int y, const Mech *m) {
    const ChassisDef *c = &CHASSIS[m->chassis];
    static const int8_t R[NSEC][4] = { { 8, 0, 5, 4 }, { 8, 5, 5, 9 }, { 3, 5, 4, 8 }, { 14, 5, 4, 8 }, { 0, 5, 2, 10 }, { 19, 5, 2, 10 }, { 4, 15, 5, 9 }, { 12, 15, 5, 9 } };
    for (int s = 0; s < NSEC; s++) {
        float f = m->inner[s] <= 0 ? 0 : (m->armor[s] + m->inner[s]) / (float)(c->armor[s] + c->inner[s]);
        rect(fb, x + R[s][0], y + R[s][1], R[s][2], R[s][3], cond(f), 1);
    }
}
NOINL void hud_draw(uint16_t *fb, float swx, float swy) {
    const Mech *p = PLAYER; const ChassisDef *pc = &CHASSIS[p->chassis];
    int ox = (int)lroundf(swx), oy = (int)lroundf(swy);
    float heading = p->yaw + p->twist;
    /* ---- out in the world: boxes round what is in view */
    for (int i = 1; i < MAXMECH; i++) {
        const Mech *m = &g_mech[i]; int sx, sy, tx, ty;
        if (!m->alive) continue;
        Vec3 c = mech_centre(m); float dist = v3_len(v3_sub(c, V.pos));
        if (dist > 700 || !view_project(c, &sx, &sy)) continue;
        if (!view_project(v3(c.x, m->pos.y + mech_height(m), c.z), &tx, &ty)) continue;
        int h = sy - ty; if (h < 3) h = 3; if (h > 40) h = 40;
        if (sx < -20 || sx > 148 || sy < -20 || sy > 110) continue;
        uint16_t col = m->side == 1 ? (m->boss ? AMBER : RED) : RGB(110, 220, 255);
        int hid = !g_los[i];
        if (hid) col = m->side == 1 ? RGB(120, 44, 40) : RGB(50, 96, 116);          /* behind a hill or a building: its marks go dim */
        if (h < 5) h = 5;                                                            /* far off: the box stays big enough to find */
        int sel = p->target == i, w = h, k = sel ? 3 : 2;
        if (m->side != 1 && !sel) { px(fb, sx, ty - 3, col); px(fb, sx - 1, ty - 4, col); px(fb, sx + 1, ty - 4, col); continue; }   /* a friend: just a chevron over it */
        for (int a = 0; a < 4; a++) {
            int cx = sx + ((a & 1) ? w : -w), cy = sy + ((a & 2) ? h : -h), dx = (a & 1) ? -1 : 1, dy = (a & 2) ? -1 : 1;
            line(fb, cx, cy, cx + dx * k, cy, col); line(fb, cx, cy, cx, cy + dy * k, col);
        }
        if (sel) { char b[8]; int n = (int)dist, l = 0; char t[6]; do { t[l++] = (char)('0' + n % 10); n /= 10; } while (n); for (int q = 0; q < l; q++) b[q] = t[l - 1 - q]; b[l] = 'M'; b[l + 1] = 0;
                   textc(fb, sx, sy + h + 3, hid ? 5 : 2, b); if (hid) textc(fb, sx, sy - h - 8, 5, "HIDDEN"); }
    }
    /* ---- the crosshair, and under it the torso's turn against the legs */
    { uint16_t c = g_aim_on ? RED : GREEN;
      line(fb, 64 - 7, 64, 64 - 3, 64, c); line(fb, 64 + 3, 64, 64 + 7, 64, c); line(fb, 64, 64 - 7, 64, 64 - 3, c); line(fb, 64, 64 + 3, 64, 64 + 7, c); px(fb, 64, 64, c);
      if (g_aim_range < 790) { hud_num(fb, 74, 67, g_aim_on ? 2 : 0, (int)g_aim_range); }
      if (g_zoom) hud_text(fb, 46, 67, 1, g_zoom == 1 ? "2X" : "4X");
      int tw = (int)(p->twist / pc->twist * 18);
      line(fb, 64 - 18, 84, 64 + 18, 84, RGB(40, 110, 60)); line(fb, 64, 82, 64, 86, RGB(40, 110, 60));
      line(fb, 64 + tw, 81, 64 + tw, 87, GREEN); }
    /* ---- the canopy */
    { const MoteImage *ck = g_cockpit == 1 ? &cockpit_b_img : g_cockpit == 2 ? &cockpit_c_img : &cockpit_a_img;
      int x = -16 + ox, y = -12 + oy, fx = 0, fy = 0, fw = 160, fh = 152;
      if (x < 0) { fx = -x; fw += x; x = 0; } if (y < 0) { fy = -y; fh += y; y = 0; }
      if (fw > 128 - x) fw = 128 - x; if (fh > 128 - y) fh = 128 - y;
      g_api->blit(fb, ck, x, y, fx, fy, fw, fh, 0, 0, 128); }
    /* ---- a compass along the top: a mark every 30 degrees */
    { int deg = (int)(heading * 57.2958f); deg = ((deg % 360) + 360) % 360;
      for (int d = -40; d <= 40; d++) {
        int a = ((deg + d) % 360 + 360) % 360, x = 64 + d * 3 / 2 + ox, y = 13 + oy;
        if (x < 22 || x > 105) continue;
        if (a % 90 == 0) { char s[2] = { "NESW"[a / 90], 0 }; hud_text(fb, x - 1, y, 1, s); }
        else if (a % 30 == 0) line(fb, x, y + 1, x, y + 3, GREEN);
        else if (a % 10 == 0) px(fb, x, y + 2, RGB(50, 140, 70));
      }
      px(fb, 64 + ox, 20 + oy, AMBER); px(fb, 63 + ox, 21 + oy, AMBER); px(fb, 65 + ox, 21 + oy, AMBER);
      /* the nav point: a diamond on the compass where it lies, and how far */
      if (g_nav_on) {
        Vec3 d = v3_sub(g_nav, p->pos); float brg = wrap_pi(atan2f(d.x, d.z) - heading) * 57.2958f;
        int x = 64 + (int)clampf(brg * 1.5f, -42, 42) + ox, y = 22 + oy; uint16_t c = RGB(110, 220, 255);
        px(fb, x, y - 1, c); px(fb, x - 1, y, c); px(fb, x + 1, y, c); px(fb, x, y + 1, c); px(fb, x, y, c);
        hud_text(fb, 24 + ox, 32 + oy, 4, g_nav_name); hud_num(fb, 24 + ox, 39 + oy, 4, (int)sqrtf(d.x * d.x + d.z * d.z));
      } }
    /* ---- heat, up the left; throttle and speed, up the right */
    { int x = 4 + ox, y0 = 28 + oy, h = 56, f = (int)(clampf(p->heat, 0, 1) * h);
      rect(fb, x - 1, y0 - 1, 5, h + 2, RGB(20, 26, 22), 1);
      uint16_t c = p->heat > 0.8f ? RED : p->heat > 0.55f ? AMBER : GREEN;
      if (p->heat > 0.8f && ((int)(p->phase * 0) + (int)(g_api->micros() / 150000)) & 1) c = 0xFFFF;
      rect(fb, x, y0 + h - f, 3, f, c, 1);
      line(fb, x - 1, y0 + h / 5, x + 3, y0 + h / 5, RED);
      hud_text(fb, x - 2, y0 + h + 3, p->heat > 0.8f ? 2 : 0, "HT"); }
    { int x = 121 + ox, y0 = 28 + oy, h = 56, zero = y0 + (int)(h * 0.72f);
      rect(fb, x - 1, y0 - 1, 5, h + 2, RGB(20, 26, 22), 1);
      int f = (int)(p->thr * h * 0.72f);
      if (f >= 0) rect(fb, x, zero - f, 3, f + 1, GREEN, 1); else rect(fb, x, zero, 3, -f + 1, AMBER, 1);
      line(fb, x - 1, zero, x + 3, zero, 0xFFFF);
      int kph = (int)(fabsf(p->speed) * 3.6f); hud_num(fb, x - (kph > 99 ? 7 : kph > 9 ? 3 : 0), y0 + h + 3, 0, kph); }
    /* ---- the dash: your mech, the radar, the weapons */
    doll(fb, 6 + ox, 100 + oy, p);
    { int cx = 64 + ox, cy = 112 + oy, R = 13;
      g_api->draw_circle(fb, cx, cy, R, RGB(30, 90, 50), 0, 0, 128);
      px(fb, cx, cy, GREEN);
      float ls = sinf(-p->twist), lc = cosf(-p->twist);                   /* which way the legs point */
      line(fb, cx, cy, cx + (int)(ls * 5), cy - (int)(lc * 5), RGB(50, 140, 70));
      Mat3 f = yaw_frame(heading);
      for (int i = 1; i < MAXMECH; i++) {
        const Mech *m = &g_mech[i]; if (!m->alive) continue;
        Vec3 d = v3_sub(m->pos, p->pos); float x = v3_dot(d, f.r[0]) / 450.0f * R, y = v3_dot(d, f.r[2]) / 450.0f * R;
        float l = sqrtf(x * x + y * y); if (l > R) { x *= R / l; y *= R / l; }
        uint16_t c = m->side == 1 ? RED : RGB(110, 220, 255);
        px(fb, cx + (int)x, cy - (int)y, c); if (p->target == i) { px(fb, cx + (int)x + 1, cy - (int)y, c); px(fb, cx + (int)x, cy - (int)y - 1, c); px(fb, cx + (int)x - 1, cy - (int)y, c); px(fb, cx + (int)x, cy - (int)y + 1, c); }
      }
      for (int i = 0; i < g_nst; i++) if (g_st[i].alive && g_st[i].type == ST_TURRET && g_st[i].side == 1) {
        Vec3 d = v3(g_st[i].x - p->pos.x, 0, g_st[i].z - p->pos.z); float x = v3_dot(d, f.r[0]) / 450.0f * R, y = v3_dot(d, f.r[2]) / 450.0f * R;
        if (x * x + y * y < R * R) px(fb, cx + (int)x, cy - (int)y, AMBER);
      } }
    { int x = 99 + ox, y = 99 + oy, row = 0;
      char g[3] = { 'G', (char)('0' + p->group), 0 }; hud_text(fb, x + 20, y, 1, g);
      for (int i = 0; i < p->nwp && row < 4; i++) {
        const Weapon *w = &p->wp[i]; if (w->group != p->group) continue;
        int dead = !mech_has(p, w->sec) || w->ammo == 0, col = dead ? 2 : w->cd > 0 ? 1 : 0;
        int yy = y + (row ? 1 : 0) + row * 7; if (row == 0) yy = y;
        hud_text(fb, x, yy, col, WEAPON[w->type].tag);
        if (row > 0 && w->ammo >= 0) hud_num(fb, x + 17, yy, col, w->ammo);
        else if (row > 0 && w->cd > 0) { int b = (int)(8 * (1 - w->cd / WEAPON[w->type].reload)); line(fb, x + 18, yy + 2, x + 18 + b, yy + 2, AMBER); }
        row++;
      } }
    /* ---- who you have locked: name, and how much of it is left */
    if (p->target >= 0 && g_mech[p->target].alive) {
        const Mech *t = &g_mech[p->target];
        hud_text(fb, 117 + ox - hud_textw(CHASSIS[t->chassis].name), 32 + oy, 2, CHASSIS[t->chassis].name);
        doll(fb, 96 + ox, 39 + oy, t);
    }
    mission_hud(fb);
    if (s_msg_t > 0 && s_msg) textc(fb, 64, 25 + oy, 3, s_msg);
    if (p->shut > 0) textc(fb, 64, 50, 2, "SHUTDOWN");
    else if (p->heat > 0.8f && (g_api->micros() / 200000) & 1) textc(fb, 64, 50, 2, "HEAT CRITICAL");
}
