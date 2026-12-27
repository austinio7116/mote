/* The picture. One camera high behind the near player, which leans a little after the play and looks up at the view between points. The place itself is a painted picture (venues.h), 176 x 200, of which the screen shows a window; light and shade come from its colours. */
#include "venues.h"
#include "people.h"
#define BGW 176
#define BGH 200
enum { DAY, EVENING, NIGHT, NLIGHT }; static const char *const LIGHTN[NLIGHT] = { "DAY", "EVENING", "NIGHT" };
static const uint8_t VSURF[NVENUE] = { GRASS, CLAY, HARD, HARD, CLAY, CLAY, HARD, CLAY, INDOOR, HARD }; 
#define MAPH 368      /* the map of the roguelike uses the same memory, 128 wide */
static uint8_t s_bg[128 * MAPH]; static uint16_t s_pal[256]; static int s_mapped, s_tint; static float s_mapy; static int s_light, s_px, s_py = -72; static float s_panx, s_pany = -72, s_cheer, s_wavet;
typedef struct { float x, y, k; } Pt;      /* k: dots to a metre there */
static Pt eye(float x, float y, float z) { float v = z + HL, d = 40 + .893f * v - .45f * y; Pt p; p.k = 436 / d; p.x = 64 + x * p.k - s_px; p.y = 101 - p.k * (.45f * v + .893f * y) - s_py; return p; }
static inline int px(float a) { return (int)floorf(a + .5f); }
static const uint16_t TINT[NCOND][3] = { { 256, 256, 256 }, { 200, 184, 286 }, { 196, 236, 290 }, { 118, 126, 176 }, { 300, 236, 170 }, { 270, 214, 236 }, { 196, 206, 226 }, { 262, 240, 262 }, { 226, 190, 300 }, { 224, 214, 190 }, { 250, 214, 190 }, { 300, 262, 170 } };      /* what a strange court does to the colours */
static void lights(void) {
    for (int i = 0; i < 128; i++) { const uint16_t c = VPAL[s_venue][i]; if (s_light == DAY || s_venue == ARENA) { s_pal[i] = c; s_pal[i | 128] = tone(c, 178, 180, 196); } else if (s_light == EVENING) { s_pal[i] = tone(c, 282, 246, 196); s_pal[i | 128] = tone(c, 158, 146, 170); } else { s_pal[i] = tone(c, 236, 244, 262); s_pal[i | 128] = tone(c, 58, 72, 118); } } if (s_tint) for (int i = 0; i < 256; i++) s_pal[i] = tone(s_pal[i], TINT[s_tint][0], TINT[s_tint][1], TINT[s_tint][2]); }
static void venue(int v, int light) {
    if (v == ARENA) light = NIGHT; if (v == s_venue && light == s_light) return; s_mapped = 0; s_venue = v; s_light = light; s_surf = VSURF[v]; unpack_tight(VDATA + VAT[v], s_bg, BGW, BGH, 7); lights(); if (v == ARENA) return;
    for (int y = 0; y < BGH; y++) for (int x = 0; x < BGW; x++) { uint8_t *q = &s_bg[y * BGW + x]; const float t = (173 - y) / 436.0f, vv = t < .5f ? 40 * t / (.45f - .893f * t) : 999, k = 436 / (40 + .893f * vv), X = (x - 88) / k, Z = vv - HL;
        if (light == NIGHT && y < VTOP[v]) *q |= 128; if (light == EVENING && ((y > 92 && X < -1.3f + .17f * Z) || (y <= 92 && y >= VTOP[v] && x < 62 - (92 - y) * .3f))) *q |= 128; } }
static void band_(uint16_t *fb, int y0, int y1) {
    if (s_mapped) { const uint8_t *q = s_bg + ((int)cl(s_mapy, 0, MAPH - 128) + y0) * 128; for (int i = y0 * 128; i < y1 * 128; i++) fb[i] = s_pal[*q++]; return; }
    const int wave = (int)(s_time * 9); for (int y = y0; y < y1; y++) { const int Y = cl(y + 72 + s_py, 0, BGH - 1); const uint8_t *q = s_bg + Y * BGW + 24 + s_px; uint16_t *o = fb + y * 128;
        if (Y > 125) { for (int x = 0; x < 128; x++) o[x] = s_pal[q[x]]; continue; }
        for (int x = 0; x < 128; x++) { int c = q[x]; if ((c & 127) >= CROWD0) { const int X = x + s_px; const uint32_t h = (uint32_t)((X >> 2) * 73 + (Y / 5) * 151) * 2654435761u >> 24; if ((s_cheer > 0 && ((h + wave * 37) & 255) < 120 * s_cheer) || ((h * 7 + (wave >> 3) * 53) & 255) < 5) c = q[x + BGW]; } o[x] = s_pal[c]; } }
    if (s_cheer > .3f && s_light == NIGHT && s_venue >= 0) for (int i = 0; i < 2; i++) { const int x = mote_rand() & 127, y = (int)(mote_rand() % 50) - s_py - 30; if (y >= y0 && y < y1 && y + 72 + s_py < 100 && y + 72 + s_py >= VTOP[s_venue]) { fb[y * 128 + x] = 0xFFFF; } }
}
static void dot(uint16_t *fb, int x, int y, uint16_t c, float a) { if ((unsigned)x < 128 && (unsigned)y < 128) { uint16_t *p = fb + y * 128 + x; *p = a >= 1 ? c : mix(*p, c, a); } }
static void oval(uint16_t *fb, float x, float y, float rx, float ry, uint16_t c, float a) { for (int j = (int)-ry - 1; j <= ry + 1; j++) for (int i = (int)-rx - 1; i <= rx + 1; i++) { float u = i / rx, v = j / ry; if (u * u + v * v <= 1.05f) dot(fb, px(x) + i, px(y) + j, c, a); } }
/* ---- dust, and the marks the ball leaves on clay */
static struct { float x, y, z, vx, vy, vz, t; uint16_t c; } s_dust[24]; static int s_dustn;
static void puff(float x, float z, int n, float up, uint16_t c) { while (n--) { s_dustn = (s_dustn + 1) % 24; s_dust[s_dustn].x = x + (mote_frand() - .5f) * .3f; s_dust[s_dustn].y = .05f; s_dust[s_dustn].z = z; s_dust[s_dustn].vx = (mote_frand() - .5f) * 2; s_dust[s_dustn].vy = up * (.4f + mote_frand()); s_dust[s_dustn].vz = (mote_frand() - .5f) * 1.6f; s_dust[s_dustn].t = .25f + mote_frand() * .25f; s_dust[s_dustn].c = c; } }
static void dust_tick(float dt) { for (int i = 0; i < 24; i++) if (s_dust[i].t > 0) { s_dust[i].t -= dt; s_dust[i].x += s_dust[i].vx * dt; s_dust[i].z += s_dust[i].vz * dt; s_dust[i].y += s_dust[i].vy * dt; s_dust[i].vy -= 5 * dt; if (s_dust[i].y < 0) s_dust[i].y = 0; } }
static void dust_draw(uint16_t *fb) { for (int i = 0; i < 24; i++) if (s_dust[i].t > 0) { Pt p = eye(s_dust[i].x, s_dust[i].y, s_dust[i].z); dot(fb, px(p.x), px(p.y), s_dust[i].c, cl(s_dust[i].t * 4, 0, .8f)); } }
static uint16_t dust_colour(void) { return s_surf == CLAY ? C(236, 160, 116) : s_surf == GRASS ? C(150, 190, 96) : C(200, 214, 230); }
static void mark(float x, float z) { if (s_surf != CLAY) return; const int a = s_px, c = s_py; s_px = s_py = 0; Pt p = eye(x, 0, z); s_px = a; s_py = c; const int X = px(p.x) + 24, Y = px(p.y) + 72; for (int i = 0; i < 2; i++) if ((unsigned)(X + i) < BGW && (unsigned)Y < BGH) s_bg[Y * BGW + X + i] ^= 128; }
/* ---- the players */
static struct { uint16_t c[16]; int body, left, pose; uint8_t pic[POSEMAX]; } s_fig[2];
/* how somebody is built goes with the hair of the portrait. In the order of BODY in design/players.py */
enum { B_MAN, B_WOMAN, B_BIG, B_LANKY, B_CURLY, B_JUNIOR, B_BUN, B_BOB }; static int body_of(int g, const Looks *l) { static const uint8_t K[9] = { B_MAN, B_LANKY, B_CURLY, B_BIG, B_JUNIOR, B_BOB, B_BUN, B_WOMAN, B_WOMAN }; const int k = K[l->cut]; if (l->fem && k == B_CURLY) return B_BOB; if (k == B_LANKY && face_of(g) % 3 == 0) return B_MAN; return k; }
static void dress(int w, int g, int kit) {      /* the figure of player g for side w */
    const Looks l = s_look[portrait(g)]; uint16_t *c = s_fig[w].c; const uint16_t *sk = FSKIN[l.skin], *hr = FHAIR[l.hair], *k = KIT[kit]; c[1] = sk[1]; c[2] = sk[2]; c[3] = sk[3]; c[4] = hr[0]; c[5] = hr[2]; for (int i = 0; i < 5; i++) c[6 + i] = k[i]; c[11] = k[5]; c[12] = C(48, 54, 66); c[13] = C(216, 218, 190); c[14] = l.hat ? C(248, 248, 250) : hr[1]; c[15] = k[6]; s_fig[w].body = body_of(g, &l); if (s_fig[w].body == B_BIG && !l.hat) c[14] = sk[3]; s_fig[w].left = left_of(g); s_fig[w].pose = -1; if (l.hat && kit == 0) c[14] = C(250, 250, 252); }
static int ghostly(void);
static void figure(uint16_t *fb, int w, int x, int y, int pose, int far) {
    typeof(s_fig[0]) *f = &s_fig[w]; const int key = pose + far * 100; const int8_t *q = MANBOX[f->body][far][pose]; if (f->pose != key) { unpack_tight(MANPIC + MANAT[f->body][far][pose], f->pic, q[2], q[3], 4); f->pose = key; }
    int see = 0; if (w && ghostly()) { see = (int)((.55f - g_[1].swing) * 14); if (see <= 0) see = -1; if (see > 7) see = 7; }      /* the Ghost is hardly there, but for the moment it hits */
    for (int j = 0; j < q[3]; j++) { const int Y_ = y + q[1] + j; if ((unsigned)Y_ >= 128) continue; for (int i = 0; i < q[2]; i++) { const int c = f->pic[j * q[2] + i]; if (!c) continue; const int X = f->left ? x - q[0] - i : x + q[0] + i; if ((unsigned)X < 128) fb[Y_ * 128 + X] = see ? mix(fb[Y_ * 128 + X], f->c[c], see < 0 ? .30f : .30f + see * .1f) : c == 13 && ((i + j) & 1) ? half(fb[Y_ * 128 + X], f->c[13]) : f->c[c]; } } }
static const uint16_t SHOTC[NSHOT] = { C(236, 240, 246), C(255, 146, 58), C(186, 244, 92), C(112, 214, 255), C(246, 156, 255) };      /* each stroke has its colour: the target, the trail, the hint */
/* the strokes: 11 pictures each, 0-3 back, 4-5 the swing, 6 the ball, 7-10 through */
static int after(float u) { return u < .05f ? 6 : u < .11f ? 7 : u < .20f ? 8 : u < .32f ? 9 : 10; }
/* what somebody does while no ball is in play. Only a game, a set, a match or a very long rally is worth a clenched fist (s_big); after any other point they turn round and walk back */
static int s_big, s_habit[2], s_overhead[2]; static float s_drib, s_party;      /* s_drib: the ball is bounced before a serve, how long already; s_party: since the match was won */
#define DRIBBLE 1.9f      /* bounces a second */
static int dribbling(void) { return s_state == READY && s_toss <= 0 && s_drib > 0 && fmodf(s_drib, 3.4f) < (s_second ? 1 : s_server ? 2 : 3) / DRIBBLE; }
static int stroll(const Guy *p, float rx, float rz) { const int k = (int)(p->stride * 3.0f) & 7; return (fabsf(rx) > fabsf(rz) * 1.3f ? rx > 0 ? P_WALKR : P_WALKL : rz > 0 ? P_WALK : P_AWAY) + k; }
static int pose_of(int w) {
    Guy *p = &g_[w]; const float f = FWD[w], m = p->left ? -1.0f : 1.0f, rx = p->vx * f * m, rz = p->vz * f, sp = sqrtf(rx * rx + rz * rz); const int fast = (int)(p->stride * 3.3f); const float u = p->swing;
    if (u < .42f) { static const uint8_t AT[10] = { P_FORE, P_BACK, P_SLICE, P_REACHR, P_REACHL, P_SERVE, P_LOBF, P_LOBB, P_VOLF, P_VOLB }; const int k = p->pose, a = AT[k]; if (k == K_OVER && s_overhead[w]) return P_SMASH + (u < .05f ? 8 : u < .10f ? 9 : u < .17f ? 10 : u < .25f ? 11 : u < .33f ? 12 : 13); if (k == K_OVER) return a + (u < .05f ? 8 : u < .10f ? 9 : u < .17f ? 10 : u < .27f ? 11 : 12); if (k == K_REACHR || k == K_REACHL) { const float e = p->slip > 0 ? 0 : u; return a + (u < .06f ? 3 : u < .11f ? 4 : u < .17f ? 5 : p->slip > .05f ? 6 : e < .36f ? 7 : 8); } return a + after(u); }
    if (s_state == READY && s_server == w && s_toss > 0) return P_SERVE + (s_toss < .10f ? 1 : s_toss < .22f ? 2 : s_toss < .33f ? 3 : s_toss < .47f ? 4 : s_toss < .53f ? 5 : s_toss < .58f ? 6 : 7);
    if (s_state == RESULT) {      /* the winner jumps, the loser bends down; then they meet at the net */
        const int won = (s_winner == 0) == (w == 0); if (sp > .5f) return sp > 3.4f ? fabsf(rx) > fabsf(rz) ? (rx > 0 ? P_RUNR : P_RUNL) + fast % 8 : P_RUNF + fast % 8 : stroll(p, rx, rz); if (fabsf(p->z) < 2.2f) return P_SHAKE + ((int)(s_party * 5) & 1); const float t = s_party; const int k = (int)(t * 4) & 1;
        if (!won) return P_SLUMP + ((int)(t * 1.6f) & 1); if (s_big > 1) return P_KNEEL + (t < .22f ? 0 : 1 + k); return P_WIN + (t < .12f ? 0 : t < .26f ? 1 : t < .52f ? 2 : t < .66f ? 3 : 4 + k); }
    if ((s_state == POINT && s_time - s_when > .3f) || s_state == BREAK) {
        if (sp > .5f && sp < 3.4f) return stroll(p, rx, rz); if (sp <= .5f && s_winner >= 0) { const float t = s_time - s_when; if (s_big && s_winner == w) return P_FIST + (t < .5f ? 0 : t < .62f ? 0 : t < .8f ? 1 : t < 1 ? 2 : t < 1.2f ? 1 : 2); if (s_big && s_state == POINT) return P_SLUMP + ((int)(t * 1.6f) & 1); return (s_habit[w] == 0 ? P_STRINGS : s_habit[w] == 1 ? P_WIPE : P_IDLE) + ((int)(t * 3) & (s_habit[w] < 2 ? 1 : 3)); } if (sp <= .5f) return P_IDLE + ((int)(s_time * 3) & 3); }
    if (s_state == READY && sp < .5f) { const float t = s_time - s_when; if (s_server == w) { if (t < 0 || !dribbling()) return t < 0 ? P_IDLE + ((int)(s_time * 3 + w * 2) & 3) : P_SERVE; return P_DRIBBLE + (((int)(s_drib * DRIBBLE * 4) + 1) & 3); } if (s_toss <= 0 && t > -.01f) return P_TWIRL + ((int)(s_time * (w ? 5.5f : 6.5f)) & 3); if (t < 0) return P_IDLE + ((int)(s_time * 3 + w) & 3); return P_READY + ((int)(s_time * 7) & 1); }
    if (s_state == PLAY && b.live && b.by != w && !b.netted && u > .5f) {      /* the racket goes back as the ball comes; it swings only when a stroke was asked for */
        const Meet t = meet(&b, w, p->z); const float side = (t.x - p->x) * f * m, a = fabsf(side); const int fore = side > 0, set = p->arm && p->set; if ((set || t.t < .42f) && (p->arm || a < REACH) && (sp < 2.2f || t.t < .2f)) {
            if (t.y > 2 && p->arm != SLICE && p->arm != LOB) return P_SMASH + (t.t > .34f ? 1 : t.t > .27f ? 2 : t.t > .20f ? 3 : t.t > .14f ? 4 : t.t > .10f ? 5 : t.t > .05f ? 6 : 7); if (a > 1.62f && t.t < .2f && a < REACH + .3f) return (fore ? P_REACHR : P_REACHL) + (t.t > .11f ? 0 : t.t > .05f ? 1 : 2);
            int k; if (set && p->setT > .58f - t.t) k = p->setT < .05f ? 0 : p->setT < .11f ? 1 : p->setT < .18f ? 2 : 3; else k = t.t > .33f ? 0 : t.t > .25f ? 1 : t.t > .17f ? 2 : 3; if (p->arm && t.t < .10f) k = t.t < .05f ? 5 : 4;
            return (p->arm == LOB ? fore ? P_LOBF : P_LOBB : t.air && fabsf(p->z) < 8 ? fore ? P_VOLF : P_VOLB : fore ? P_FORE : p->arm == SLICE ? P_SLICE : P_BACK) + k; } }
    if (s_state == PLAY && w == 0 && pad[0].mx * p->vx < 0 && fabsf(p->vx) > .8f && fabsf(p->vz) < 2 && !p->set) return pad[0].mx * f * m > 0 ? P_TURNR : P_TURNL;
    if (sp > .7f) { if (sp < 3 && s_state == READY) return stroll(p, rx, rz); if (fabsf(rx) > fabsf(rz) * .8f) { if (sp < 3.6f && s_state == PLAY) return (rx > 0 ? P_SIDER : P_SIDEL) + (int)(p->stride * 5.5f) % 6; return (rx > 0 ? P_RUNR : P_RUNL) + fast % 8; } return rz > 0 ? P_RUNF + fast % 8 : P_RUNB + (int)(p->stride * 3.6f) % 6; }
    if (s_state == PLAY && b.live && b.by != w && g_[1 - w].swing < .3f) return P_HOP + (g_[1 - w].swing > .14f);      /* a little jump as the other one hits, to be off quickly */
    return P_READY + (s_state == PLAY && b.by != w && ((int)(s_time * 7) & 1)); }
static void streak(uint16_t *fb, int w, int X, int Y, int k, int far) {      /* the way the racket's head has come */
    static const uint8_t FROM_[7][3] = { { P_FORE, 4, 9 }, { P_BACK, 4, 9 }, { P_SLICE, 5, 9 }, { P_LOBF, 4, 9 }, { P_LOBB, 4, 9 }, { P_SERVE, 7, 12 }, { P_SMASH, 7, 11 } }; const Guy *p = &g_[w]; int base = -1, lo = 0; for (int i = 0; i < 7; i++) if (k >= FROM_[i][0] + FROM_[i][1] && k <= FROM_[i][0] + FROM_[i][2]) { base = FROM_[i][0]; lo = FROM_[i][1] - 1; }
    if (base < 0) return; const int hit_ = p->swing < .42f; const uint16_t c = hit_ ? SHOTC[p->hitshot] : WHITE;
    for (int n = 0; n < 2; n++) { const int i = k - base - n; if (i <= lo) break; const int8_t *a = MANTIP[s_fig[w].body][far][base + i], *z = MANTIP[s_fig[w].body][far][base + i - 1]; const float s = s_fig[w].left ? -1 : 1, dx = (z[0] - a[0]) * s, dy = z[1] - a[1]; int q = (int)(fmaxf(fabsf(dx), fabsf(dy))) + 1;
        for (int j = 0; j < q; j++) { const float t = (float)j / q, al = (n ? .22f : .5f) * (1 - t * .55f); const int x = px(X + a[0] * s + dx * t), y = px(Y + a[1] + dy * t); dot(fb, x, y, c, al); dot(fb, x, y - 1, c, al * .6f); if (!far) dot(fb, x, y + 1, c, al * .6f); } } }
static void draw_guy(uint16_t *fb, int w) {
    Guy *p = &g_[w]; Pt f = eye(p->x, 0, p->z); const int far = w; const float r = far ? 6.5f : 8.5f; for (int j = -2; j <= 2; j++) for (int i = (int)-r; i <= r; i++) if ((i * i) / (r * r) + (j * j) / (far ? 2.6f : 4.6f) < 1 && (unsigned)(px(f.x) + i + 1) < 128 && (unsigned)(px(f.y) + j) < 128) { uint16_t *q = &fb[(px(f.y) + j) * 128 + px(f.x) + i + 1]; *q = tone(*q, 160, 162, 180); }
    int y = px(f.y); const int k = pose_of(w); if (w == 0 || !s_pause) { figure(fb, w, px(f.x), y - (k == P_HOP), k, far); streak(fb, w, px(f.x), y, k, far); } }
/* ---- what helps the eye: smooth rings and soft patches */
static void loop_(uint16_t *fb, float x, float y, float rx, float ry, float wide, uint16_t c, float a, float in) {      /* a ring `wide` dots thick, and its inside, `in` strong */
    for (int j = (int)(y - ry - 2); j <= y + ry + 2; j++) { if ((unsigned)j >= 128) continue; for (int i = (int)(x - rx - 2); i <= x + rx + 2; i++) { if ((unsigned)i >= 128) continue; const float u = (i - x) / rx, v = (j - y) / ry, d = sqrtf(u * u + v * v); if (d < .05f) { if (in > 0) dot(fb, i, j, c, in); continue; }
        const float g = sqrtf(u * u / (rx * rx) + v * v / (ry * ry)) / d, e = (d - 1) / g, q = cl(wide * .5f + .5f - fabsf(e), 0, 1) * a; if (q > .02f) dot(fb, i, j, c, q); else if (in > 0 && e < 0) dot(fb, i, j, c, in); } } }
static void target(uint16_t *fb, float x, float z, float r, float rz, uint16_t c, float a) { Pt p = eye(x, 0, z); const float up = p.y - eye(x, 0, z + rz).y; loop_(fb, p.x, p.y, fmaxf(r * p.k, 2.4f), fmaxf(up, 1.5f), 1.2f, c, a, a * .24f); dot(fb, px(p.x), px(p.y), WHITE, a); }
static void cross_(uint16_t *fb, float x, float z) { Pt p = eye(x, 0, z); const int X = px(p.x), Y = px(p.y); for (int i = -3; i <= 3; i++) for (int s = -1; s <= 1; s += 2) { dot(fb, X + i, Y + s * i * 2 / 3, C(255, 74, 66), 1); dot(fb, X + i + 1, Y + s * i * 2 / 3, C(60, 10, 14), .4f); } }
static struct { float x, y, z, t; int n; uint16_t c; } s_spark;
#define MEETR 4.4f         /* the hoop where the ball will be hit */
static float extra(const Guy *p, float t) { return p->arm && p->set ? RUN * p->gift.run * fmaxf(t - .06f, 0) : 0; }      /* a stroke is asked for: he runs these last metres by himself */
static int coming(void) { return s_state == PLAY && b.live && b.by == 1 && !b.netted && !(b.serve && !b.bounces && b.z > 0); }
static void rogue_marks(uint16_t *fb), rogue_ball(uint16_t *fb, float x, float y, float r), rogue_over(uint16_t *fb), rogue_twin(uint16_t *fb), rogue_score(uint16_t *fb); static int hidden(void);
static float s_trail[10][3]; static int s_trailn; static float s_trailt;
static void sphere(uint16_t *fb, float x, float y, float r) {      /* the ball: bright, with a thin dark rim, so that it is seen on every ground */
    const int X = px(x), Q = px(y); if (r > 1.35f) { r = cl(r, 1.5f, 2.7f); oval(fb, x, y, r + 1, r + 1, C(30, 36, 20), .6f); oval(fb, x, y, r, r, C(212, 236, 62), 1); dot(fb, X, Q, C(238, 252, 104), 1); dot(fb, X - 1, Q, C(242, 254, 120), 1); dot(fb, X, Q - 1, C(254, 255, 206), 1); dot(fb, X + 1, Q + 1, C(150, 170, 50), .8f); return; }
    for (int i = -1; i < 1; i++) { dot(fb, X + i, Q - 2, C(30, 36, 20), .5f); dot(fb, X + i, Q + 1, C(30, 36, 20), .5f); dot(fb, X - 2, Q + i, C(30, 36, 20), .5f); dot(fb, X + 1, Q + i, C(30, 36, 20), .5f); } box(fb, X - 1, Q - 1, 2, 2, C(232, 250, 92)); dot(fb, X - 1, Q - 1, C(254, 255, 206), 1); dot(fb, X, Q, C(190, 210, 66), 1); }
static void draw_ball(uint16_t *fb) {
    const int toss = s_state == READY && s_toss > 0; const int drib = dribbling(); if (drib) { const Guy *s = &g_[s_server]; const float u = fmodf(s_drib * DRIBBLE, 1) * 2 - 1, h_ = .1f + .85f * u * u; const Pt q = eye(s->x - .06f * FWD[s_server] * (s->left ? -1 : 1), h_, s->z + FWD[s_server] * .5f), g = eye(s->x, 0, s->z + FWD[s_server] * .5f); oval(fb, g.x + 1, g.y, 1.6f, .8f, C(10, 14, 24), .4f); sphere(fb, q.x, q.y, q.k * .13f); return; } if (!b.live && !toss) return; float y = b.y; const Guy *h = &g_[b.by]; if (s_rogue && hidden()) return; if (toss) y = b.y * 1.24f; else if (b.serve && h->swing < .2f) y += .62f * (1 - h->swing / .2f);
    Pt s = eye(b.x, 0, b.z), p = eye(b.x, y, b.z); float a = cl(b.y / 5, 0, 1); if (!toss) oval(fb, s.x + 1, s.y, 2.2f - a, 1, C(10, 14, 24), .7f - .35f * a);
    if (b.live && b.y > 2.4f) for (int Y_ = px(s.y) - 2; Y_ > p.y + 4; Y_ -= 4) dot(fb, px(s.x), Y_, WHITE, .4f);      /* high up: a line down to its shadow */
    const uint16_t tc = s_surf == CLAY && b.shot ? mix(SHOTC[b.shot], WHITE, .5f) : SHOTC[b.shot]; if (b.live) for (int i = 0; i < 10; i++) { int j = (s_trailn + i) % 10; if (!s_trail[j][1]) continue; Pt q = eye(s_trail[j][0], s_trail[j][1], s_trail[j][2]); dot(fb, px(q.x), px(q.y), tc, .12f + i * .07f); if (i > 4) dot(fb, px(q.x) + 1, px(q.y), tc, .06f * (i - 3)); if (i > 6) dot(fb, px(q.x), px(q.y) + 1, tc, .25f); }
    if (p.y < 2) { int x = px(p.x); for (int i = 0; i < 4; i++) for (int j = -i; j <= i; j++) dot(fb, x + j, 2 + i, GOLD, 1); return; }      /* above the picture */
    if (s_rogue && b.magic) { rogue_ball(fb, p.x, p.y, p.k); return; } sphere(fb, p.x, p.y, p.k * .15f * (1 + cl(b.y - 1.6f, 0, 4) * .14f)); }
static int s_served = SPIN;      /* the stroke of your last serve: its target is shown */
static void show_target(uint16_t *fb, int shot, float ax, float az, float q, float y, int serve, float *x, float *z) { const int drop = aim_at(0, shot, ax, az, serve, y, x, z); if (rg(I_LENS)) return; const float off = wild(0, shot, q, serve); float rx, rz; spread(0, shot, off, serve, drop, &rx, &rz); *z -= sag(shot, off, serve, drop); target(fb, *x, *z, rx, rz, SHOTC[shot], .95f); }
static void draw_marks(uint16_t *fb) {      /* on the ground, under everything */
    if (s_rogue) rogue_marks(fb); const Guy *p = &g_[0]; float x, z; if (s_state == READY && s_server == 0 && s_toss > 0) { show_target(fb, s_served, g_[0].tax, 0, 1, 2, 1, &x, &z); return; }
    if (s_state != PLAY || !b.live || b.netted) return;
    if (!b.bounces) { const float t = land(&b, &x, &z); if (!inside(&b, x, z)) cross_(fb, x, z); else { const float r = .3f + cl(t, 0, 1.2f) * .4f; const float near_ = coming() ? cl((meet(&b, 0, p->z).t - .35f) * 3, .25f, 1) : 1; target(fb, x, z, r, r * 1.4f, SHOTC[b.shot], .85f * near_); } }
    if (!coming()) return; const Meet m = meet(&b, 0, p->z); if (m.t > 2) return; float lx, lz; if (!b.bounces) { land(&b, &lx, &lz); if (!inside(&b, lx, lz) && !p->arm) return; }
    const float dx = m.x - p->x, a = cl((1.5f - m.t) * 3, 0, 1); if (a <= 0) return; const Pt h = eye(m.x, 0, m.z);
    oval(fb, h.x, h.y, 2.4f, 1.2f, C(10, 14, 24), .5f * a);
    if (p->arm && p->set) {                                                          /* the target */
        const float ax = b.serve ? p->tax * .62f : p->tax, at = will_be(p, &m);      /* where he will have got to by then */
        show_target(fb, p->arm, ax, p->taz, ease(0, p->arm, fabsf(at), m.y, ax * (dx > 0 ? 1 : -1) > .4f, m.v, 0, b.serve), m.y, 0, &x, &z); const Pt e = eye(x, 0, z); const float ex = e.x - h.x, ey = e.y - h.y, n = sqrtf(ex * ex + ey * ey); for (float t = 8; t < n - 5 && !rg(I_LENS); t += 6) dot(fb, px(h.x + ex * t / n), px(h.y + ey * t / n), SHOTC[p->arm], .55f); } }
static void draw_hoop(uint16_t *fb) {      /* over everything: where and when to hit */
    if (s_spark.t > 0) { const Pt q = eye(s_spark.x, s_spark.y, s_spark.z); const float u = 1 - s_spark.t / .22f; for (int i = 0; i < s_spark.n; i++) { const float t = i * 6.2832f / s_spark.n + .4f; for (int j = 0; j < 3; j++) { const float r = 3 + u * 9 + j; dot(fb, px(q.x + cosf(t) * r), px(q.y + sinf(t) * r), j == 1 ? WHITE : s_spark.c, (1 - u) * .95f); } } }
    if (s_state == READY && s_server == 0 && s_toss > 0 && s_toss < .82f) { const float t = .60f - s_toss; const Pt q = eye(b.x, 3.55f, b.z); const int now = fabsf(t) < .07f; loop_(fb, q.x, q.y, MEETR, MEETR, now ? 2 : 1, now ? GOLD : WHITE, now ? 1 : .6f, 0); if (t > .02f) loop_(fb, q.x, q.y, MEETR + t * 26, MEETR + t * 26, 1, WHITE, .75f, 0); return; }
    if (!coming()) return; const Guy *p = &g_[0]; const Meet m = meet(&b, 0, p->z); float x, z; if (m.t > .8f || p->past > .13f) return; if (!b.bounces) { land(&b, &x, &z); if (!inside(&b, x, z) && !p->arm) return; }
    const float a = fabsf(m.x - p->x), al = cl((.8f - m.t) * 6, 0, 1); if (a > REACH + extra(p, m.t) || m.y > TOP_Y || fabsf(m.z - p->z) > 1.7f) return; const Pt q = eye(m.x, m.y, m.z); const int now = m.t <= .14f, best = natural(a, m.y); const float ft = fit(p->arm ? p->arm : best, fminf(a, REACH), m.y, 0); const uint16_t c = p->arm ? SHOTC[p->arm] : ft > .86f ? WHITE : C(255, 186, 90);
    loop_(fb, q.x, q.y, MEETR, MEETR, now ? 2 : 1, now ? GOLD : c, now ? 1 : .7f * al, now ? .3f : .12f * al); if (m.t > .03f) { const float r = MEETR + 1 + m.t * 17; loop_(fb, q.x, q.y, r, r, 1.1f, now ? GOLD : c, .85f * al, 0); loop_(fb, q.x, q.y, r + 1.6f, r + 1.6f, 1, now ? GOLD : c, .22f * al, 0); }
    if (!p->arm && best != SPIN && m.t < .7f) { static const char *const K[NSHOT] = { "", "A", "B", "LB", "RB" }; const int X = px(q.x), Y = px(q.y) - 17; const int w = small_w(K[best]); dark(fb, X - w / 2 - 2, Y - 1, w + 3, 9); small(fb, K[best], X - w / 2, Y, SHOTC[best]); } }
static void draw_net(uint16_t *fb) {
    Pt l = eye(-DWN, 0, 0), t = eye(-DWN, NET, 0), r = eye(DWN, 0, 0); int y0 = px(t.y), y1 = px(l.y), x0 = px(l.x), x1 = px(r.x), xm = px(eye(0, 0, 0).x);
    for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < 128; x++) { for (int y = y0 + 1; y <= y1; y++) dot(fb, x, y, C(14, 20, 26), (x + y) & 1 ? .46f : .2f); dot(fb, x, y1 + 1, C(10, 14, 24), .3f); const int sag = abs(x - xm) < 14; dot(fb, x, y0 + sag, WHITE, 1); dot(fb, x, y0 + 1 + sag, C(214, 220, 228), .55f); }
    for (int y = y0 + 1; y <= y1; y++) dot(fb, xm, y, C(240, 240, 244), 1); for (int k = 0; k < 2; k++) for (int y = y0 - 1; y <= y1 + 1; y++) { dot(fb, k ? x1 : x0, y, C(60, 70, 78), 1); dot(fb, (k ? x1 : x0) + 1, y, C(30, 36, 44), 1); } }
/* ---- the score, as on television */
static const char *const PTS[4] = { "0", "15", "30", "40" };
static const char *points(int w, char *o) { int a = M.pts[w], z = M.pts[1 - w]; if (M.tie) { num(o, a); return o; } if (a >= 3 && z >= 3) return a > z ? "AD" : "40"; return PTS[a > 3 ? 3 : a]; }
#define SY 110
static void draw_score(uint16_t *fb) {
    char o[12]; int wide = 0; for (int w = 0; w < 2; w++) { const int q = small_w(w ? last_of(M.foe) : "YOU"); if (q > wide) wide = q; } const int x1 = 11 + wide + 4, cols = M.set + 1, xp = x1 + cols * 7, W = xp + 13; dark(fb, 1, SY, W, 17); box(fb, 1, SY + 8, W, 1, C(60, 78, 104)); box(fb, xp - 1, SY, 14, 17, C(28, 62, 112)); box(fb, xp - 1, SY + 8, 14, 1, C(60, 98, 150));
    for (int w = 0; w < 2; w++) { const int y = SY + 1 + w * 9; if (s_server == w) { box(fb, 4, y + 1, 3, 3, C(226, 244, 84)); PUT(fb, 4, y + 1, WHITE); } small(fb, w ? last_of(M.foe) : "YOU", 10, y, WHITE); for (int i = 0; i < cols; i++) { const int now = i == M.set, v = now ? M.gm[w] : M.sg[i][w], u = now ? M.gm[1 - w] : M.sg[i][1 - w]; num(o, v); small(fb, o, x1 + i * 7, y, now ? WHITE : v > u ? GOLD : PALE); } const char *q = points(w, o); small(fb, q, xp + 6 - small_w(q) / 2, y, WHITE); } }
static void lamp(uint16_t *fb, float x, float z, float r) {      /* a power cut: somebody holds a torch on each player, and on the ball */
    const Pt q = eye(x, 0, z); const float rx = r * q.k, ry = rx * .55f; for (int j = (int)-ry; j <= ry; j++) for (int i = (int)-rx; i <= rx; i++) { const float d = i * i / (rx * rx) + j * j / (ry * ry); const int X = px(q.x) + i, Y_ = px(q.y) + j; if (d < 1 && (unsigned)X < 128 && (unsigned)Y_ < 128) { uint16_t *p = &fb[Y_ * 128 + X]; const int k = 256 + (int)((1 - d) * 250); *p = tone(*p, k, k, k - (k - 256) / 3); } } }
static void draw_world(uint16_t *fb) {
    if (s_cond == C_DARK && s_rogue) { lamp(fb, g_[1].x, g_[1].z, 2.6f); lamp(fb, g_[0].x, g_[0].z, 2.3f); if (b.live) lamp(fb, b.x, b.z, 1.7f); }
    if (M.kind == ROGUE) { if (!s_pause && s_state <= POINT && s_time >= s_when) rogue_score(fb); } else if (M.kind != PRACTICE && !s_pause && (s_state == PLAY || s_state == READY) && !(s_state == READY && s_time < s_when)) draw_score(fb);      /* on the ground, under the players */
    draw_marks(fb); int behind = b.z > 0; if (behind && b.z > g_[1].z) draw_ball(fb); if (s_twins) rogue_twin(fb); draw_guy(fb, 1); if (behind && b.z <= g_[1].z) draw_ball(fb); draw_net(fb); if (!behind && b.z > g_[0].z) draw_ball(fb); draw_guy(fb, 0); if (!behind && b.z <= g_[0].z) draw_ball(fb); dust_draw(fb); draw_hoop(fb); if (s_rogue) rogue_over(fb); }
