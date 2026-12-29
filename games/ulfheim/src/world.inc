/* The land: a grid of 15 x 15 pieces of 96 pixels, each cut in 8 x 8 squares of 12. The roads of all pieces make one tree that leads home. */
#define GW 15
enum { N_, E_, S_, W_ }; static const int8_t DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
static int8_t s_grid[GW][GW]; static uint8_t s_far[GW][GW], s_to[GW][GW]; static float s_togo[GW][GW];      /* the piece; how many pieces from home; which way home is; pixels of road from its middle to home */
static struct { int8_t x, y, side; } s_open[16]; static int s_nopen;      /* road ends at the edge of the land: x,y the empty place, side the way back into the land */
typedef struct { int8_t piece, gift; int16_t money; } Offer; static Offer s_offer[16][3]; static int s_fall = -1, s_fx, s_fy; static float s_lift; static uint32_t s_have;
static int piece_at(int x, int y) { return (unsigned)x < GW && (unsigned)y < GW ? s_grid[y][x] : -1; }
#define ROAD(p, s) (PIECE[p].arm[s].len > 0)
static int level_at(int cx, int cy) { int p = cx >= 0 && cy >= 0 ? piece_at(cx >> 3, cy >> 3) : -1; return p < 0 ? 0 : PIECE[p].cell[(cy & 7) * 8 + (cx & 7)] - '0'; }      /* 0 nothing can stand here, 1 to 3 height, 4 road */
/* the cursor is a square of the picture (s_cx, s_cv); s_cy is the square of land seen there. High ground is drawn 12 pixels up for each step, just one square. -1: a cliff face */
static int seen(int cx, int v) {      /* the height of the land seen in the middle of a square of the picture */
    int x = cx * 12 + 6, y = v * 12 + 6; if (x < 0) return 0; int gy = y >= 0 ? y / 96 : -1, ly = y - gy * 96, p = piece_at(x / 96, gy), q = ly >= 72 ? piece_at(x / 96, gy + 1) : -1, a = q >= 0 ? LAND_PX[q * 11520 + (ly - 72) * 96 + x % 96] : 0; if (!a && p >= 0) a = LAND_PX[p * 11520 + (ly + 24) * 96 + x % 96]; return a >> 6;      /* 3: a cliff face */
}
static int land_at(int cx, int v) { for (int h = 2; h > 0; h--) if (level_at(cx, v + h) == h + 1 && seen(cx, v) == h) return v + h; int l = level_at(cx, v); return (l == 1 || l == 4) && !seen(cx, v) ? v : -1; }
static void look_at(int cx, int cy) { int l = level_at(cx, cy); s_cx = cx; s_cv = cy - (l == 2 || l == 3 ? l - 1 : 0); s_cy = land_at(s_cx, s_cv); }
static void ways(void) {      /* from home outwards: which way is home, and where the land is open */
    static uint8_t q[GW * GW]; int a = 0, b = 0, c = GW / 2; memset(s_far, 255, sizeof s_far); s_far[c][c] = 0; s_to[c][c] = 4; s_togo[c][c] = 0; q[b++] = (uint8_t)(c * GW + c); s_nopen = 0;
    while (a < b) { int y = q[a] / GW, x = q[a] % GW, p = s_grid[y][x]; a++;
        for (int s = 0; s < 4; s++) { if (!ROAD(p, s)) continue; int nx = x + DX[s], ny = y + DY[s], n = piece_at(nx, ny); if ((unsigned)nx >= GW || (unsigned)ny >= GW) continue;
            if (n < 0) { int dup = 0; for (int k = 0; k < s_nopen; k++) dup |= s_open[k].x == nx && s_open[k].y == ny; if (!dup && s_nopen < 16) { s_open[s_nopen].x = (int8_t)nx; s_open[s_nopen].y = (int8_t)ny; s_open[s_nopen++].side = (int8_t)(s ^ 2); } continue; }
            if (s_far[ny][nx] != 255) continue; s_far[ny][nx] = (uint8_t)(s_far[y][x] + 1); s_to[ny][nx] = (uint8_t)(s ^ 2); s_togo[ny][nx] = s_togo[y][x] + PIECE[p].arm[s].len + PIECE[n].arm[s ^ 2].len; q[b++] = (uint8_t)(ny * GW + nx); } }
}
static void land_put(int x, int y, int p) { s_grid[y][x] = (int8_t)p; ways(); }
static void world_clear(void) { memset(s_grid, -1, sizeof s_grid); s_fall = -1; s_lift = 0; land_put(GW / 2, GW / 2, 0); }
static int fits(int p, int x, int y) { for (int s = 0; s < 4; s++) { int nx = x + DX[s], ny = y + DY[s], n = piece_at(nx, ny), r = ROAD(p, s); if ((unsigned)nx >= GW || (unsigned)ny >= GW) { if (r) return 0; continue; } if (n >= 0 && ROAD(n, s ^ 2) != r) return 0; } return 1; }
/* how many road ends have open country beyond them, enough for the land to go on growing there */
static int s_wide;      /* the largest stretch of open country any road end can still grow into */
static int roomy(void) {
    s_wide = 0; int need = 0; for (int k = 0; k < GW * GW; k++) need += s_grid[k / GW][k % GW] < 0; need = need / 3 > 20 ? need / 3 : 20;      /* a walled in pocket is not open country */
    static uint8_t mark[GW * GW], q[GW * GW]; static uint8_t size[GW * GW]; memset(mark, 0, sizeof mark); int id = 0, n = 0;
    for (int k = 0; k < s_nopen; k++) { int c = s_open[k].y * GW + s_open[k].x; if (!mark[c]) { int a = 0, b = 0; mark[c] = (uint8_t)++id; q[b++] = (uint8_t)c; while (a < b) { int y = q[a] / GW, x = q[a] % GW; a++; for (int s = 0; s < 4; s++) { int nx = x + DX[s], ny = y + DY[s]; if ((unsigned)nx < GW && (unsigned)ny < GW && s_grid[ny][nx] < 0 && !mark[ny * GW + nx]) { mark[ny * GW + nx] = (uint8_t)id; q[b++] = (uint8_t)(ny * GW + nx); } } } size[id] = (uint8_t)b; }
        int free_ = 0; for (int s = 0; s < 4; s++) { int nx = s_open[k].x + DX[s], ny = s_open[k].y + DY[s]; free_ += (unsigned)nx < GW && (unsigned)ny < GW && s_grid[ny][nx] < 0; } n += size[mark[c]] >= need && free_ > 0; if (free_ && size[mark[c]] > s_wide) s_wide = size[mark[c]]; } return n;
}
static int leaves_room(int p, int x, int y) { s_grid[y][x] = (int8_t)p; ways(); int n = roomy(); s_grid[y][x] = -1; ways(); return n; }
static int ends(int p) { int n = 0; for (int s = 0; s < 4; s++) n += ROAD(p, s); return n; }
/* ---- a creature on the road: which piece, by which arm it came in, whether it is past the middle, and how far along */
typedef struct { int8_t gx, gy, side, out; float s; } Spot;
static int spot_step(Spot *p, float d) {      /* 1 when it reaches home */
    p->s += d; for (int k = 0; k < 4; k++) { int c = s_grid[p->gy][p->gx]; float len = PIECE[c].arm[p->out ? s_to[p->gy][p->gx] : p->side].len; if (p->s < len) return 0; p->s -= len; if (!p->out) { if (s_to[p->gy][p->gx] == 4) return 1; p->out = 1; } else { int t = s_to[p->gy][p->gx]; p->gx = (int8_t)(p->gx + DX[t]); p->gy = (int8_t)(p->gy + DY[t]); p->side = (int8_t)(t ^ 2); p->out = 0; } } return 0;
}
static float spot_left(const Spot *p) { int c = s_grid[p->gy][p->gx]; float g = s_togo[p->gy][p->gx]; return p->out ? g - p->s : g + PIECE[c].arm[p->side].len - p->s; }
static void spot_xy(const Spot *p, float off, float *x, float *y, float *dx, float *dy) {
    int c = s_grid[p->gy][p->gx], a = p->out ? s_to[p->gy][p->gx] : p->side; float len = PIECE[c].arm[a].len, t = p->s / len; if (p->out) t = 1 - t; t = clampf(t * 11, 0, 10.99f); int i = (int)t; float f = t - (float)i; const int8_t *X = PIECE[c].arm[a].x, *Y = PIECE[c].arm[a].y;
    float ax = X[i], ay = Y[i], vx = X[i + 1] - ax, vy = Y[i + 1] - ay, l = sqrtf(vx * vx + vy * vy) + .01f, sg = p->out ? -1 : 1; *dx = sg * vx / l; *dy = sg * vy / l; *x = p->gx * 96 + ax + vx * f - *dy * off; *y = p->gy * 96 + ay + vy * f + *dx * off;
}
