/*
 * Grand Thumb Auto VI — Putt Putt Paradise: three holes of crazy golf, you
 * against your partner, played on a full screen while the world waits.
 *
 *   Left/Right   aim
 *   hold A       swing the power bar; let go to putt
 *
 * Walls bounce the ball, sand drags it, the pond costs a stroke and puts you
 * back on the tee, a fast ball lips out of the cup. On the third hole an
 * alligator patrols the channel. Your partner putts after you (not always
 * well), and the scores are compared at the end.
 */
#include "play.h"
#include <stdio.h>
#include "hurt.sfx.h"
#include "cash.sfx.h"

typedef struct { float x, y, w, h; } Box;
typedef struct {
    const char *name; int par;
    float sx, sy, cx, cy;           /* tee and cup */
    Box course;                     /* the fairway's outer edge */
    Box walls[5]; int nwalls;
    Box sand; Box water;            /* zero width = none */
    int gator;                      /* a moving alligator in the channel */
} Hole;
static const Hole HOLES[3] = {
    { "THE STRAIGHT", 2, 64, 108, 64, 28, { 34, 16, 60, 104 }, { { 46, 62, 22, 6 } }, 1, { 72, 40, 20, 14 }, { 0 }, 0 },
    { "DOGLEG", 3, 30, 108, 100, 30, { 14, 16, 104, 104 }, { { 14, 16, 60, 64 }, { 84, 82, 34, 38 } }, 2, { 74, 50, 30, 12 }, { 0 }, 0 },
    { "GATOR ALLEY", 3, 64, 112, 64, 24, { 20, 16, 88, 104 }, { { 20, 62, 30, 8 }, { 78, 62, 30, 8 } }, 2, { 0 }, { 26, 30, 24, 22 }, 1 },
};

static int s_on, s_hole, s_turn;            /* turn 0 you, 1 partner */
static int s_strokes[2][3];
static float s_bx[2], s_by[2], s_vx, s_vy;  /* both balls; only the one in play moves */
static int s_done[2];
static float s_aim, s_pow, s_pow_t, s_wait, s_gx;
static int s_charging, s_moving;
static const char *s_note; static float s_note_t;

static void note(const char *n) { s_note = n; s_note_t = 1.6f; }
static void tee(int who) { s_bx[who] = HOLES[s_hole].sx + (who ? 6 : -6); s_by[who] = HOLES[s_hole].sy; }

void minigolf_start(void) {
    s_on = 1; s_hole = 0; s_turn = 0;
    memset(s_strokes, 0, sizeof s_strokes);
    tee(0); tee(1); s_done[0] = s_done[1] = 0;
    s_aim = -1.5708f; s_moving = 0; s_charging = 0; s_wait = 0.6f;
    note("PUTT PUTT PARADISE");
}
int minigolf_active(void) { return s_on; }

static int inside(const Box *b, float x, float y) { return b->w > 0 && x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h; }

/* bounce the ball off a solid box (or off the inside of the course edge) */
static void bounce_box(float *x, float *y, const Box *b, int outer) {
    const float r = 2.0f;
    if (outer) {
        if (*x < b->x + r) { *x = b->x + r; s_vx = fabsf(s_vx) * 0.8f; }
        if (*x > b->x + b->w - r) { *x = b->x + b->w - r; s_vx = -fabsf(s_vx) * 0.8f; }
        if (*y < b->y + r) { *y = b->y + r; s_vy = fabsf(s_vy) * 0.8f; }
        if (*y > b->y + b->h - r) { *y = b->y + b->h - r; s_vy = -fabsf(s_vy) * 0.8f; }
        return;
    }
    float nx = clampf(*x, b->x, b->x + b->w), ny = clampf(*y, b->y, b->y + b->h);
    float dx = *x - nx, dy = *y - ny;
    if (dx * dx + dy * dy >= r * r) return;
    if (fabsf(dx) > fabsf(dy) || (dx == 0 && dy == 0 && fabsf(s_vx) > fabsf(s_vy))) { s_vx = -s_vx * 0.8f; *x = nx + (dx >= 0 ? r : -r); }
    else { s_vy = -s_vy * 0.8f; *y = ny + (dy >= 0 ? r : -r); }
}

static void putt(float ang, float pow) {
    s_vx = cosf(ang) * pow * 150; s_vy = sinf(ang) * pow * 150;
    s_moving = 1;
    s_strokes[s_turn][s_hole]++;
}

static void next_turn(void) {
    if (s_done[0] && s_done[1]) {
        s_hole++;
        if (s_hole >= 3) {
            /* the result: the date was the point, but bragging rights matter */
            int a = s_strokes[0][0] + s_strokes[0][1] + s_strokes[0][2], b = s_strokes[1][0] + s_strokes[1][1] + s_strokes[1][2];
            s_on = 0;
            extern void couple_minigolf_done(int you, int them);
            couple_minigolf_done(a, b);
            return;
        }
        tee(0); tee(1); s_done[0] = s_done[1] = 0; s_turn = 0;
        s_aim = atan2f(HOLES[s_hole].cy - s_by[0], HOLES[s_hole].cx - s_bx[0]);
        note(HOLES[s_hole].name);
        s_wait = 0.8f;
        return;
    }
    s_turn = s_done[0] ? 1 : s_done[1] ? 0 : s_turn ^ 1;
    s_aim = atan2f(HOLES[s_hole].cy - s_by[s_turn], HOLES[s_hole].cx - s_bx[s_turn]);
    s_wait = 0.7f;
}

int minigolf_update(const MoteInput *in, float dt) {
    if (!s_on) return 0;
    const Hole *h = &HOLES[s_hole];
    if (s_note_t > 0) s_note_t -= dt;
    s_gx = 64 + 7 * sinf(g_time * 1.6f);                     /* the gator swims to and fro across the channel */
    if (s_wait > 0) { s_wait -= dt; return 1; }
    int me = s_turn;
    if (s_moving) {
        for (int k = 0; k < 4; k++) {
            float sdt = dt / 4;
            s_bx[me] += s_vx * sdt; s_by[me] += s_vy * sdt;
            bounce_box(&s_bx[me], &s_by[me], &h->course, 1);
            for (int w = 0; w < h->nwalls; w++) bounce_box(&s_bx[me], &s_by[me], &h->walls[w], 0);
            if (h->gator) { Box g = { s_gx - 8, 64, 16, 6 }; bounce_box(&s_bx[me], &s_by[me], &g, 0); }
        }
        float drag = inside(&h->sand, s_bx[me], s_by[me]) ? 3.5f : 0.9f;
        s_vx -= s_vx * clampf(drag * dt, 0, 1); s_vy -= s_vy * clampf(drag * dt, 0, 1);
        float sp = sqrtf(s_vx * s_vx + s_vy * s_vy);
        float dx = s_bx[me] - h->cx, dy = s_by[me] - h->cy;
        if (dx * dx + dy * dy < 3.2f * 3.2f) {
            if (sp < 70) {
                s_done[me] = 1; s_moving = 0;
                note(s_strokes[me][s_hole] == 1 ? "HOLE IN ONE!" : me ? "IN!" : "IN THE HOLE!");
                if (s_strokes[me][s_hole] == 1) play_sfx(&cash_sfx, 0.6f);
                s_wait = 1.2f; next_turn(); return 1;
            }
            s_vx += dx * 8; s_vy += dy * 8;                    /* too fast: lips out */
        }
        if (inside(&h->water, s_bx[me], s_by[me])) {
            note("SPLASH! +1"); play_sfx(&hurt_sfx, 0.4f);
            s_strokes[me][s_hole]++; tee(me); s_moving = 0; s_wait = 1.0f;
            next_turn(); return 1;
        }
        if (sp < 4) {
            s_moving = 0;
            if (s_strokes[me][s_hole] >= 6) { s_done[me] = 1; note("PICKED UP"); }
            next_turn();
        }
        return 1;
    }
    if (me == 0) {
        s_aim += (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT)) * 1.6f * dt;
        if (mote_pressed(in, MOTE_BTN_A)) {
            s_charging = 1; s_pow_t += dt;
            s_pow = 0.5f - 0.5f * cosf(s_pow_t * 3.2f);
        } else if (s_charging) {
            s_charging = 0; s_pow_t = 0;
            putt(s_aim, 0.12f + s_pow * 0.88f);
        }
    } else {
        /* your partner: aims at the cup (or round a wall), give or take */
        float tx = h->cx, ty = h->cy;
        if (s_hole == 1 && s_by[1] > 82) { tx = 30; ty = 30; }                 /* play the dogleg */
        float a = atan2f(ty - s_by[1], tx - s_bx[1]) + ((float)(g_time * 977.0f - (int)(g_time * 977.0f)) - 0.5f) * 0.3f;
        float d = sqrtf((tx - s_bx[1]) * (tx - s_bx[1]) + (ty - s_by[1]) * (ty - s_by[1]));
        putt(a, clampf(0.16f + d / 120.0f + ((float)(g_time * 311.0f - (int)(g_time * 311.0f)) - 0.5f) * 0.18f, 0.15f, 1.0f));
    }
    return 1;
}

/* ---- drawing ---- */
static void fill(uint16_t *fb, float x0, float y0, float w, float h, uint16_t c) {
    for (int y = (int)y0; y < (int)(y0 + h); y++) if (y >= 0 && y < 128)
        for (int x = (int)x0; x < (int)(x0 + w); x++) if (x >= 0 && x < 128) fb[y * 128 + x] = c;
}
static void disc(uint16_t *fb, float cx, float cy, float r, uint16_t c) {
    for (int y = (int)(cy - r); y <= (int)(cy + r); y++)
        for (int x = (int)(cx - r); x <= (int)(cx + r); x++)
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = c;
}

void minigolf_overlay(uint16_t *fb) {
    if (!s_on) return;
    const Hole *h = &HOLES[s_hole < 3 ? s_hole : 2];
    /* the grounds: palms-and-pink paradise round a striped green */
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = ((x / 6 + y / 6) & 1) ? MOTE_RGB565(70, 150, 90) : MOTE_RGB565(62, 140, 84);
    fill(fb, h->course.x - 3, h->course.y - 3, h->course.w + 6, h->course.h + 6, MOTE_RGB565(250, 110, 170));
    for (int y = (int)h->course.y; y < (int)(h->course.y + h->course.h); y++)
        for (int x = (int)h->course.x; x < (int)(h->course.x + h->course.w); x++)
            fb[y * 128 + x] = ((y / 5) & 1) ? MOTE_RGB565(120, 214, 110) : MOTE_RGB565(108, 202, 100);
    if (h->sand.w > 0) { fill(fb, h->sand.x, h->sand.y, h->sand.w, h->sand.h, MOTE_RGB565(240, 222, 160)); }
    if (h->water.w > 0) {
        fill(fb, h->water.x, h->water.y, h->water.w, h->water.h, MOTE_RGB565(50, 170, 220));
        for (int k = 0; k < 4; k++) fill(fb, h->water.x + 3 + ((k * 7 + (int)(g_time * 8)) % (int)(h->water.w - 6)), h->water.y + 4 + k * 5, 4, 1, MOTE_RGB565(200, 240, 255));
    }
    for (int w = 0; w < h->nwalls; w++) {
        const Box *b = &h->walls[w];
        fill(fb, b->x, b->y, b->w, b->h, MOTE_RGB565(150, 90, 60));
        fill(fb, b->x, b->y, b->w, 2, MOTE_RGB565(250, 240, 220));
    }
    if (h->gator) {                                          /* the gator: a long green body, eyes and teeth */
        fill(fb, s_gx - 8, 64, 16, 6, MOTE_RGB565(60, 130, 60));
        fill(fb, s_gx + 6, 65, 5, 4, MOTE_RGB565(70, 150, 70));
        fb[64 * 128 + (int)s_gx + 4] = 0xFFFF; fb[64 * 128 + (int)s_gx + 6] = 0xFFFF;
        for (int k = 0; k < 4; k++) fb[69 * 128 + (int)s_gx + 6 + k] = 0xFFFF;
    }
    /* the cup and its flag */
    disc(fb, h->cx, h->cy, 3, MOTE_RGB565(20, 20, 24));
    fill(fb, h->cx, h->cy - 14, 1, 13, MOTE_RGB565(240, 240, 240));
    for (int k = 0; k < 5; k++) fill(fb, h->cx + 1, h->cy - 14 + k, 6 - k, 1, MOTE_RGB565(240, 50, 60));
    /* the balls: yours white, your partner's pink */
    for (int who = 0; who < 2; who++) {
        if (s_done[who]) continue;
        disc(fb, s_bx[who] + 1, s_by[who] + 1, 2, MOTE_RGB565(60, 110, 60));
        disc(fb, s_bx[who], s_by[who], 2, who ? MOTE_RGB565(255, 120, 190) : MOTE_RGB565(250, 250, 250));
    }
    /* the aim line and power bar on your turn */
    if (!s_moving && s_turn == 0 && s_wait <= 0 && !s_done[0]) {
        for (int k = 3; k < 22; k += 3) {
            int x = (int)(s_bx[0] + cosf(s_aim) * k), y = (int)(s_by[0] + sinf(s_aim) * k);
            if (x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = 0xFFFF;
        }
        fill(fb, 4, 118, 50, 6, MOTE_RGB565(40, 30, 50));
        fill(fb, 5, 119, 48 * (s_charging ? (0.12f + s_pow * 0.88f) : 0), 4, MOTE_RGB565(250, 200, 60));
        g_api->text(fb, s_charging ? "LET GO!" : "HOLD A", 58, 118, 0xFFFF);
    }
    char b[40];
    snprintf(b, sizeof b, "%d.%s PAR %d", s_hole + 1, h->name, h->par);
    fill(fb, 0, 0, 128, 9, MOTE_RGB565(40, 20, 60));
    g_api->text(fb, b, 2, 1, MOTE_RGB565(255, 220, 120));
    int you = 0, them = 0;
    for (int k = 0; k < 3; k++) { you += s_strokes[0][k]; them += s_strokes[1][k]; }
    snprintf(b, sizeof b, "%s %d  %s %d", couple_name(g_me), you, couple_name(g_me ^ 1), them);
    g_api->text(fb, b, 2, 10, MOTE_RGB565(250, 250, 250));
    if (s_turn == 1 && !s_moving) g_api->text(fb, "THEIR SHOT", 64, 118, MOTE_RGB565(255, 150, 210));
    if (s_note_t > 0 && s_note) mote_ftextc(g_api, fb, g_fmed, 64, 58, MOTE_RGB565(255, 230, 120), s_note);
}
