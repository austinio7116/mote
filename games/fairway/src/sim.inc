/* Only on the desk: golfers that play by themselves, and the measurements in design/README.md.
 * They use the rules in rules.inc exactly as the game does, and miss the way people do: by pressing too early or too late, and by misreading wind and slopes. */
typedef struct { const char *name; float time, read; } Golfer;      /* seconds off (standard deviation) on each press, share of wind and break misjudged */
static const Golfer GOLFER[4] = { { "PERFECT", .006f, .08f }, { "GOOD", .030f, .25f }, { "AVERAGE", .055f, .50f }, { "POOR", .085f, .75f } };
static uint32_t s_dice = 12345; static float dice(void) { s_dice ^= s_dice << 13; s_dice ^= s_dice >> 17; s_dice ^= s_dice << 5; return (s_dice >> 8) / 16777216.0f; }
static float gauss(void) { float u = dice() + 1e-7f; return sqrtf(-2 * logf(u)) * cosf(6.2831853f * dice()); }
static float lerp_tab(const float (*t)[2], int n, float x) { for (int i = 1; i < n; i++) if (x < t[i][0]) { float k = (x - t[i - 1][0]) / (t[i][0] - t[i - 1][0]); return t[i - 1][1] + k * (t[i][1] - t[i - 1][1]); } return t[n - 1][1]; }
/* strokes left from every 8-yard square, worked out backwards from the flag (a plain value iteration with a rough idea of how shots scatter) */
static float s_vals[HOLES][2][80][32], (*s_val)[32]; static uint8_t s_vok[HOLES][2]; static const Hole *s_vfor; static float s_vpin;
static void values(void) {
    s_vfor = H; s_vpin = s_pinx; int hn = H == &s_gh ? s_made : s_real, pn = s_pinx != H->pin[0][0]; s_val = s_vals[hn][pn]; static uint32_t s_vseed; if (s_vseed != GC.seed) { memset(s_vok + NHOLE, 0, 18 * sizeof *s_vok); s_vseed = GC.seed; } if (s_vok[hn][pn]) return; s_vok[hn][pn] = 1; static uint8_t kd[80][32]; for (int j = 0; j < H->rows; j++) for (int i = 0; i < 32; i++) { kd[j][i] = lie_at(i * 8 + 4, j * 8 + 4); float d = hypotf(i * 8 + 4 - s_pinx, j * 8 + 4 - s_piny); s_val[j][i] = kd[j][i] == GREEN ? 1.45f + d * .035f : 9; }
    for (int it = 0; it < 9; it++) for (int j = 0; j < H->rows; j++) for (int i = 0; i < 32; i++) { int k = kd[j][i]; if (k == GREEN || k == WATER || k == OUTB) continue; float best = 9, far = club_carry(W3, k), x = i * 8 + 4, y = j * 8 + 4; if (club_carry(I3, k) > far) far = club_carry(I3, k); if (k == SAND && far < 62) far = 62; if (k != DEEP && k != TREE && k != SAND) far += 14;
        for (int a = 0; a < 24; a++) for (float d = 10; d <= far; d += d < 40 ? 8 : 16) { float t = a * .2618f, v = 0; for (int q = -2; q <= 2; q++) { float u = t + q * .055f, e = d + (q & 1 ? .05f * d : -.02f * d), X = x + sinf(u) * e, Y = y - cosf(u) * e, w = q == 0 ? .4f : q & 1 ? .2f : .1f; if (k == TREE && d > 60) { float X1 = x + sinf(u) * 24, Y1 = y - cosf(u) * 24; if (kind_at(X1, Y1) == TREE) { X = X1; Y = Y1; } } int I = (int)(X / 8), J = (int)(Y / 8), pen = 0; for (int g = 0; g < 40 && (X < 0 || Y < 0 || I > 31 || J >= H->rows || kd[J][I] == WATER || kd[J][I] == OUTB); g++) { pen = 1; X -= sinf(u) * 8; Y += cosf(u) * 8; I = (int)(X / 8); J = (int)(Y / 8); } v += w * (s_val[J][I] + pen); } if (1 + v < best) best = 1 + v; }
        float add = k == DEEP ? .12f : k == TREE ? .40f : k == SAND ? .2f : k == ROUGH ? .05f : 0; if (best + add < s_val[j][i]) s_val[j][i] = best + add; }
}
static float to_go(float x, float y, int k) {      /* about how many more strokes from here */
    static const float P[][2] = { { 0, 1 }, { 3, 1.03f }, { 6, 1.2f }, { 12, 1.55f }, { 20, 1.8f }, { 35, 2.05f }, { 60, 2.3f }, { 100, 2.6f } }; float d = hypotf(x - s_pinx, y - s_piny); if (k == GREEN) return lerp_tab(P, 8, d * 3);
    static int was; if (s_vfor != H || s_vpin != s_pinx || was != (H == &s_gh ? s_made : s_real)) { was = H == &s_gh ? s_made : s_real; values(); } int i = (int)(x / 8), j = (int)(y / 8); i = i < 0 ? 0 : i > 31 ? 31 : i; j = j < 0 ? 0 : j >= H->rows ? H->rows - 1 : j; return s_val[j][i] + (d < 40 ? (d - 40) * .004f : 0) + d * .0006f;
}
static float value(const Ball *b) { if (b->st == B_IN) return 0; if (b->st == B_OUT) return 1 + to_go(b->sx, b->sy, kind_at(b->sx, b->sy)); if (b->st == B_WET) { float x, y; drop_spot(b, &x, &y); return 1 + to_go(x, y, kind_at(x, y)); } return to_go(b->x, b->y, lie_at(b->x, b->y)); }
static Ball play(float x, float y, Shot s, int lie, Wind w) { Ball b; strike(&b, x, y, &s, lie, w); run_out(&b); return b; }
static void human(Shot *s, const Golfer *g) {      /* what the fingers make of a plan */
    s->power *= 1 + gauss() * g->read * .12f; if (s->club != PUTTER) s->aim += gauss() * g->read * .03f;      /* and how far it will run is a guess */
    float p = s->power + gauss() * g->time * (s->club == PUTTER ? PUTTUP : UPSPEED); if (p < .02f) p = .02f; if (p > OVER) p = OVER; if (s->club == PUTTER) { s->power = p; return; } float e = gauss() * g->time * down_speed(p); if (e < MISSED) e = MISSED; swing_result(p, e, &s->power, &s->err);
}
static Shot plan_putt(float x, float y, const Golfer *g) {
    float gx, gy, h = height(x, y, 0, 0), up = (height(s_pinx, s_piny, &gx, &gy) - h) * 3, d = hypotf(s_pinx - x, s_piny - y) * 3, a0 = atan2f(s_pinx - x, y - s_piny); Shot s = { .club = PUTTER, .putt = suggest_putt(d, up), .aim = a0 }, best = s; float full = PUTTFT[s.putt], p0 = d / full; int most = 0; float miss = 1e9f; if (p0 > 1) p0 = 1;
    for (int i = 0; i < 16; i++) { float L = (d + up * 10 + 1 + i * (d * .03f + .4f) - d * .08f) / full; if (L < .04f) L = .04f; if (L > 1.08f) continue; int in = 0; float mid = 0; const float st = d > 25 ? .004f : .008f; for (int j = -45; j <= 45; j++) { s.power = L; s.aim = a0 + j * st; Ball b = play(x, y, s, GREEN, (Wind){ 0 }); if (b.st == B_IN) { in++; mid += s.aim; } else if (!most) { float m = hypotf(b.x - s_pinx, b.y - s_piny); if (m < miss) { miss = m; best = s; } } } if (in > most) { most = in; best = s; best.power = L; best.aim = mid / in; } }
    float r = 1 - fabsf(gauss()) * g->read; if (g->read > 0) { best.aim = a0 + (best.aim - a0) * r; best.power = p0 * 1.06f + (best.power - p0 * 1.06f) * r; } return best;
}
/* a golfer who does what the game suggests: its target, its club, the power the bar shows for the flag, and a share of the wind allowed for */
static Shot plan_plain(float x, float y, int lie, int tee, Wind w, const Golfer *g) {
    float tx, ty; int pin = next_target(x, y, lie, tee, &tx, &ty), c = suggest_club(x, y, lie, tee, tx, ty, pin), wn = (int)(w.n * (1 + gauss() * g->read) + .5f); Wind seen = { (uint8_t)(wn < 0 ? 0 : wn), w.dir }; Shot s = { .club = c, .aim = atan2f(tx - x, y - ty), .power = 1 }; float d = hypotf(tx - x, ty - y), f, sd, gx, gy, run = pin ? 3 + d * .035f : 0; lie_slope(x, y, s.aim, &f, &sd); if (d < 25) run = d * .3f;
    float ux = (tx - x) / d, uy = (ty - y) / d, ax = tx - ux * run, ay = ty - uy * run; if (pin) { s.power = need_power(c, lie, 0, f, d - run, height(tx, ty, &gx, &gy) - height(x, y, 0, 0)); if (s.power > 1) s.power = 1; if (s.power < .03f) s.power = .03f; }
    for (int i = 0; i < 4; i++) { Ball b; strike(&b, x, y, &s, lie, seen); int n = 0; while (b.st == B_FLY && !b.bounced && n++ < 2000) ball_step(&b); if (b.hit) break; float ex = ax - b.x, ey = ay - b.y, along = ex * ux + ey * uy, side = ex * -uy + ey * ux; s.aim += side / (d + 1); if (pin) { s.power *= 1 + along / (d + 1); if (s.power > 1) s.power = 1; if (s.power < .03f) s.power = .03f; } }
    return s;
}
static int s_plain;
/* force: 0 as he likes, 1 the easy way (route 1), 2 the bold line (B) */
static Shot plan_shot(float x, float y, int lie, int tee, Wind w, const Golfer *g, int force) {
    if (lie == GREEN) return plan_putt(x, y, g); if (s_plain && lie != TREE && !force) return plan_plain(x, y, lie, tee, w, g); float tx, ty; int pin = next_target(x, y, lie, tee, &tx, &ty); if (force == 2 && lie == FAIR) { tx = s_pinx; ty = s_piny; pin = 1; } else if (force == 1 && lie == FAIR) { tx = H->route[1][0]; ty = H->route[1][1]; pin = 0; } else if (force == 2 && H->bold[0]) { tx = H->bold[0]; ty = H->bold[1]; } if (force == 1 && lie != FAIR) { tx = H->route[0][0]; ty = H->route[0][1]; }
    int wn = (int)(w.n * (1 + gauss() * g->read) + .5f); Wind seen = { (uint8_t)(wn < 0 ? 0 : wn > 12 ? 12 : wn), w.dir }; struct { float v; Shot s; } top[14]; for (int i = 0; i < 14; i++) top[i].v = 1e8f; int nt = 14; float dh = height(s_pinx, s_piny, 0, 0) - height(x, y, 0, 0), dp = hypotf(s_pinx - x, s_piny - y), ap = atan2f(s_pinx - x, y - s_piny), at = atan2f(tx - x, y - ty);
    for (int c = club_top(tee); c < PUTTER; c++) if (s_bag >> c & 1) for (int j = 0; j < (lie == TREE || lie == DEEP ? 76 : 40); j++) {
        float a = j >= 40 ? (j - 40) * .1745f : force ? at + (j - 4) * .02f : j < 21 ? ap + (j - 10) * (dp < 40 ? .05f : .025f) : at + (j - 30) * .06f; if (force && j > 8) break; float f, sd; lie_slope(x, y, a, &f, &sd);
        for (int m = 0; m < 8; m++) { float p = m == 0 ? 1.0f : m == 1 ? .9f : m == 2 ? .8f : need_power(c, lie, 0, f, dp * (1.06f - .05f * (m - 3)) - (m - 3) * 2, dh); if (m > 2 && (p > 1 || j >= 21 || (force && !pin))) continue; if (p < .05f) continue; Shot s = { .club = c, .aim = a, .power = p }; Ball b = play(x, y, s, lie, seen); float v = value(&b);
            int k = 13; if (top[13].v <= v) continue; while (k > 0 && top[k - 1].v > v) { top[k] = top[k - 1]; k--; } top[k].v = v; top[k].s = s; } }
    int bi = 0; float bv = 1e9f; const int N = g->time > 0 ? 14 : 1; for (int i = 0; i < nt && top[i].v < 1e7f; i++) { float v = 0; uint32_t keep = s_dice; for (int k = 0; k < N; k++) { Shot s = top[i].s; human(&s, g); Ball b = play(x, y, s, lie, seen); v += value(&b); } if (i < nt - 1) s_dice = keep; if (v < bv) { bv = v; bi = i; } } return top[bi].s;
}
static struct { long shots, putts, wet, out, trees, gir, tap; } s_cnt; static int s_simlog;
static int s_forced_at[4][3];
static int sim_hole(int n, int pin, Wind w, const Golfer *g, int force) {
    if (s_style != hole_style(n)) { s_style = (uint8_t)hole_style(n); s_painted = -1; } hole_load(n, pin); float x = getenv("FW_FWD") ? H->fwd[0] : H->tee[0], y = getenv("FW_FWD") ? H->fwd[1] : H->tee[1]; int st = 0, lie = TEE; const int from = getenv("FW_FROM") != 0; if (from) { x = H->route[0][0]; y = H->route[0][1]; st = 1; lie = FAIR; } const int most = H->par * 2 + 2;
    while (st < most) { Shot s = plan_shot(x, y, lie, st == 0, w, g, st == from ? force : 0), t = s; human(&t, g); Ball b = play(x, y, t, lie, w); st++; s_cnt.shots++; if (lie == GREEN) s_cnt.putts++; if (b.hit) s_cnt.trees++;
        if (s_simlog) printf("  %d %-8s p%.2f->%.2f aim %.0f err %.1f from %s (%.0f,%.0f) to (%.0f,%.0f) %s, %.1f left\n", st, CLUB[s.club].name, s.power, t.power, s.aim * 57.3f, t.err, GNAME[lie], x, y, b.x, b.y, b.st == B_IN ? "IN" : b.st == B_WET ? "WATER" : b.st == B_OUT ? "OUT" : GNAME[kind_at(b.x, b.y)], hypotf(b.x - s_pinx, b.y - s_piny));
        if (b.st == B_IN) return st; if (b.st == B_WET) { drop_spot(&b, &x, &y); st++; s_cnt.wet++; } else if (b.st == B_OUT) { st++; s_cnt.out++; } else { x = b.x; y = b.y; } lie = lie_at(x, y); if (lie == GREEN && st <= H->par - 2) s_cnt.gir++;
    } return most;
}
static Wind sim_wind(void) { return (Wind){ (uint8_t)(dice() * dice() * 9.99f + dice() * 1.5f), (uint8_t)(dice() * 8) }; }
static void vals_file(int save) { FILE *f = fopen("fw_vals.bin", save ? "wb" : "rb"); if (!f) return; if (save) { fwrite(s_vals, sizeof s_vals, 1, f); fwrite(s_vok, sizeof s_vok, 1, f); } else if (fread(s_vals, sizeof s_vals, 1, f) != 1 || fread(s_vok, sizeof s_vok, 1, f) != 1) memset(s_vok, 0, sizeof s_vok); fclose(f); }      /* delete fw_vals.bin after changing a hole or the rules */
static void sim_main(void) {
    if (getenv("FW_GOLFER")) s_golfer = atoi(getenv("FW_GOLFER"));
    if (getenv("FW_LAND")) s_knob[K_LAND] = (uint8_t)atoi(getenv("FW_LAND"));
    if (getenv("FW_GEN")) gen_course(atoi(getenv("FW_GEN")));
    if (getenv("FW_STEEP")) { for (int n = getenv("FW_GEN") ? NHOLE : 12; n < (getenv("FW_GEN") ? HOLES : NHOLE); n++) { hole_load(n, 0); float in = 0, out = 0, c = 0, far = 0; int m = 0; for (int y = -26; y <= 26; y++) for (int x = -26; x <= 26; x++) { const float X = H->pin[0][0] + x, Y = H->pin[0][1] + y; if (X < 9 || Y < 9 || X > 246 || Y > H->rows * 8 - 9) continue; float a, b; height(X, Y, &a, &b); const float g = hypotf(a, b); const int k = kind_at(X, Y); if (k == GREEN) { c += g; m++; if (g > in) in = g; } else if (k != WATER) { if (g > out) out = g; far += 1; } } printf("%2d green mean %.3f most %.3f  round it most %.3f\n", n + 1, c / (m ? m : 1), in, out); } exit(0); }      /* how steep every green is, and the ground round it */
    vals_file(0); if (getenv("FW_VALUES")) { for (int n = 12; n < NHOLE; n++) for (int p = 0; p < 2; p++) { hole_load(n, p); values(); } vals_file(1); exit(0); }
    const char *e = getenv("FW_SEED"); if (e) s_dice = 7919u * atoi(e) + 13;
    if ((e = getenv("FW_ROUNDS"))) {      /* FW_ROUNDS=n FW_WHO=0..3 [FW_HOLE=1..9] [FW_FORCE=1|2] [FW_FROM=1: from the first corner, 1 lays up, 2 goes for the flag] [FW_PLAIN=1: does what the game suggests] [FW_LOG=1] */
        int N = atoi(e), who = getenv("FW_WHO") ? atoi(getenv("FW_WHO")) : 2, only = getenv("FW_HOLE") ? atoi(getenv("FW_HOLE")) : 0, force = getenv("FW_FORCE") ? atoi(getenv("FW_FORCE")) : 0; s_simlog = getenv("FW_LOG") != 0; s_plain = getenv("FW_PLAIN") != 0; double tot = 0, tq = 0; double sum[HOLES] = { 0 }; int dist[HOLES][8] = { { 0 } }, picked = 0;
        for (int r = 0; r < N; r++) { int t = 0; for (int n = 12; n < (only ? HOLES : 30); n++) { if (only == 100 ? n < NHOLE : only && n != only - 1) continue; Wind w = sim_wind(); if (getenv("FW_WIND")) { w.n = atoi(getenv("FW_WIND")) / 10; w.dir = atoi(getenv("FW_WIND")) % 10; } if (s_simlog) printf("hole %d wind %d/%d\n", n + 1, w.n, w.dir); int s = sim_hole(n, r & 1, w, &GOLFER[who], force); if (s >= hole_par(n) * 2 + 2) picked++; int d = s - hole_par(n); sum[n] += d; dist[n][d < -2 ? 0 : d > 5 ? 7 : d + 2]++; t += d; } tot += t; tq += t * t; }
        printf("%s%s force %d, %d rounds: %+.2f to par (sd %.2f); water %.2f out %.2f trees %.2f putts %.1f greens-in-reg %.1f a round; picked up %d\n", GOLFER[who].name, s_plain ? " plain" : "", force, N, tot / N, sqrt(tq / N - tot / N * tot / N), (double)s_cnt.wet / N, (double)s_cnt.out / N, (double)s_cnt.trees / N, (double)s_cnt.putts / N, (double)s_cnt.gir / N, picked);
        for (int n = 0; n < HOLES; n++) if ((n >= 12 && n < 30 && !only) || n == only - 1 || (only == 100 && n >= NHOLE)) { printf(" %d par %d %+.2f |", n + 1, hole_par(n), sum[n] / N); for (int k = 0; k < 8; k++) printf(" %3.0f%%", 100.0 * dist[n][k] / N); printf("   (-2 -1 par +1 +2 +3 +4 +5up)\n"); } exit(0); }
#include "checks.inc"
}
/* FW_TREES=file: every kind of tree the game can grow, its picture and seven grown ones, near and far, as raw 16-bit rows of 1200 */
static void trees_dump(void) {
    enum { W = 1240, RH = 170 }; int n = 0; for (int k = 0; k < NPLANT; k++) n += SPROUTOF[k] != 0; uint16_t *o = calloc(W * RH * n, 2); uint8_t *mem = malloc(20000); int row = 0; int made = 0, bytes = 0;
    for (int k = 0; k < NPLANT; k++) if (SPROUTOF[k]) { for (int v = 0; v < 8; v++) { Grown g = { PLANT[k].far, PLANT[k].near }; if (v || !g.far.px) { const int b = grow_one(k, k * 131 + v * 7919 + (getenv("FW_GEN") ? atoi(getenv("FW_GEN")) : 0), &g, mem, 20000); made++; bytes += b; }
            for (int m = 0; m < 2; m++) { const Leafpic *f = m ? &g.far : &g.near; for (int r = 0; r < f->h; r++) { int a, z; const uint8_t *q = leafrow(f, r, &a, &z); for (int x = a * 2; x < z * 2; x++) { const int c = q[x >> 1] >> ((x & 1) * 4) & 15, X = v * 155 + (m ? 110 : 0) + x, Y = row * RH + RH - 4 - f->h + r; if (c && X < W && Y >= 0) o[Y * W + X] = PLANT[k].col[c]; } } } } row++; }
    FILE *f = fopen(getenv("FW_TREES"), "wb"); fwrite(o, 2, W * RH * n, f); fclose(f); fprintf(stderr, "%d trees grown, %d bytes each\n", made, bytes / made); exit(0);
}
