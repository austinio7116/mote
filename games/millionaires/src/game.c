/*
 * We'll Be Millionaires -- a money-ladder quiz for the Thumby Color, built on
 * Mote. Fifteen questions from 100 pounds to a million, safe at 1,000 and
 * 32,000; three lifelines (50:50, ASK THE BAR, RING RODNEY); take the money
 * whenever you like. Questions on cue sports and a few on Only Fools and
 * Horses, each rung its own pool, harder as you climb; the ones you have seen
 * come round last (remembered between games).
 *
 * Made for the quiz machine in CueVR's Pit, where it runs on the cabinet's
 * screen through the arcade runtime; it plays the same on the Thumby Color.
 *
 * CONTROLS: the d-pad moves between the four answers and, above them, the
 * lifelines and TAKE THE MONEY; A chooses (and says FINAL ANSWER), B backs out.
 * The cabinet's own buttons arrive as chords of LB + RB with another button
 * (never pressed by accident on a d-pad): + UP / RIGHT / DOWN / LEFT answers
 * A / B / C / D, + A 50:50, + B ASK THE BAR, + UP + DOWN RING RODNEY, + LEFT +
 * RIGHT TAKE THE MONEY. Pressing an answer's button again says final answer.
 *
 * Saved (kv): the best you have taken home, games played, and which questions
 * you have seen. At the end of a game with money won, the amount is written
 * to the kv key "cuevr_payout" (CueVR's cabinet pays it out in notes; on the
 * Thumby Color it is an ordinary little blob nobody reads).
 *
 * Questions: assets/bank/levels_*.txt -> tools/make_bank.py -> src/bank.h.
 * Art and sounds: tools/gen_assets.py -> assets/ -> mote bake.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdio.h>
#include "bank.h"
#include "pound.h"
#include "lifelines.h"
#include "move.sfx.h"
#include "lockin.sfx.h"
#include "right.sfx.h"
#include "wrong.sfx.h"
#include "life.sfx.h"
#include "ring.sfx.h"
#include "win.sfx.h"
#include "cash.sfx.h"
#include "tick.sfx.h"

MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

static const int32_t LADDER[15] = { 100, 200, 300, 500, 1000, 2000, 4000, 8000, 16000, 32000,
                                    64000, 125000, 250000, 500000, 1000000 };
#define RGB MOTE_RGB565
enum { ST_ATTRACT, ST_LADDER, ST_ASK, ST_CONFIRM, ST_LOCKED, ST_REVEAL, ST_BAR, ST_RODNEY, ST_TAKE, ST_WIN, ST_END };
enum { LF_5050, LF_BAR, LF_RODNEY, LF_TAKE };

static int   st = ST_ATTRACT;
static float st_t;                 /* seconds in this state */
static int   rung;                 /* questions answered right (0..15) */
static int   qi;                   /* the question (QZ_BANK index) */
static int   ord[4];               /* answer shown in slot s is QZ_BANK[qi].a[ord[s]] (0 = right) */
static int   gone[4];              /* slot taken away by 50:50 */
static int   used[3];              /* lifelines used this game */
static int   cur;                  /* 0..3 an answer, 4..7 the top row */
static int   pick = -1;            /* the slot chosen */
static int   bar_pct[4];
static char  rod_line[96];
static int   take_home;            /* the amount at the end */
static int   new_best;
static int   chord_was;

static struct { char magic[4]; int32_t best; int32_t played; int32_t won_total; } sv;
static uint8_t seen[(QZ_N + 7) / 8 + 4];

/* ---- saving ------------------------------------------------------------ */
static void save_all(void) { if (mote->kv_save) mote->kv_save("wbm_save", &sv, sizeof sv); }
static void save_seen(void) {
    if (!mote->kv_save) return;
    seen[sizeof seen - 4] = (uint8_t)(QZ_N & 255); seen[sizeof seen - 3] = (uint8_t)(QZ_N >> 8);
    mote->kv_save("wbm_seen", seen, sizeof seen);
}
static void load_all(void) {
    memset(&sv, 0, sizeof sv);
    if (!mote->kv_load || mote->kv_load("wbm_save", &sv, sizeof sv) != (int)sizeof sv || memcmp(sv.magic, "WBM1", 4)) {
        memset(&sv, 0, sizeof sv); memcpy(sv.magic, "WBM1", 4);
    }
    memset(seen, 0, sizeof seen);
    if (mote->kv_load && mote->kv_load("wbm_seen", seen, sizeof seen) == (int)sizeof seen &&
        seen[sizeof seen - 4] == (uint8_t)(QZ_N & 255) && seen[sizeof seen - 3] == (uint8_t)(QZ_N >> 8)) return;
    memset(seen, 0, sizeof seen);          /* a different bank: start afresh */
}

/* ---- the questions ------------------------------------------------------- */
static int seen_has(int i) { return seen[i >> 3] & (1 << (i & 7)); }
/* a question for this rung: one not seen yet, at random; all seen, the rung starts again */
static void pick_question(void) {
    const int lv = rung + 1, a = QZ_LV[lv], b = QZ_LV[lv + 1];
    if (b <= a) { qi = 0; return; }
    int n = 0;
    for (int i = a; i < b; i++) if (!seen_has(i)) n++;
    if (!n) { for (int i = a; i < b; i++) seen[i >> 3] &= (uint8_t)~(1 << (i & 7)); n = b - a; }
    int k = (int)(mote_rand() % (uint32_t)n);
    for (int i = a; i < b; i++) if (!seen_has(i) && k-- == 0) { qi = i; break; }
    seen[qi >> 3] |= (uint8_t)(1 << (qi & 7));
    save_seen();
    for (int s = 0; s < 4; s++) { ord[s] = s; gone[s] = 0; }
    for (int s = 3; s > 0; s--) { const int j = (int)(mote_rand() % (uint32_t)(s + 1)), t = ord[s]; ord[s] = ord[j]; ord[j] = t; }
    cur = 0; pick = -1;
}
static int right_slot(void) { for (int s = 0; s < 4; s++) if (ord[s] == 0) return s; return 0; }
static const char *ans(int s) { return QZ_BANK[qi].a[ord[s]]; }

static void go(int s) { st = s; st_t = 0.0f; }
static int32_t banked(void) { return rung > 0 ? LADDER[rung - 1] : 0; }
static int32_t safe_amt(void) { return rung >= 10 ? 32000 : rung >= 5 ? 1000 : 0; }

static void end_game(int32_t amount) {
    take_home = amount; new_best = 0;
    sv.played++;
    if (amount > sv.best) { sv.best = amount; new_best = 1; }
    sv.won_total += amount;
    save_all();
    if (amount > 0) {
        if (mote->kv_save) mote->kv_save("cuevr_payout", &amount, sizeof amount);
        mote->audio_play_sfx(&cash_sfx, 0.8f);
    }
    go(ST_END);
}

/* ---- lifelines ----------------------------------------------------------- */
static void do_5050(void) {
    const int r = right_slot(); int w[3], n = 0;
    for (int s = 0; s < 4; s++) if (s != r) w[n++] = s;
    const int keep = w[mote_rand() % 3u];
    for (int s = 0; s < 4; s++) if (s != r && s != keep) gone[s] = 1;
    if (gone[cur & 3] && cur < 4) cur = r;
    used[LF_5050] = 1;
    mote->audio_play_sfx(&life_sfx, 0.7f);
}
/* ASK THE BAR: a hundred drinkers; each knows it (less often the higher you are)
 * or guesses among what is left */
static void do_bar(void) {
    const int lv = rung + 1; const float know = 0.90f - 0.05f * (float)(lv - 1);
    int v[4] = { 0, 0, 0, 0 }, live[4], nl = 0; const int r = right_slot();
    for (int s = 0; s < 4; s++) if (!gone[s]) live[nl++] = s;
    for (int p = 0; p < 100; p++) {
        if (mote_frand() < know) v[r]++;
        else v[live[mote_rand() % (uint32_t)nl]]++;
    }
    for (int s = 0; s < 4; s++) bar_pct[s] = v[s];
    used[LF_BAR] = 1;
    mote->audio_play_sfx(&life_sfx, 0.7f);
    go(ST_BAR);
}
/* RING RODNEY: right most of the time early on, less sure and less right later */
static void do_rodney(void) {
    const int lv = rung + 1, r = right_slot();
    const float knows = lv <= 5 ? 0.92f : lv <= 10 ? 0.70f : 0.45f;
    int say = r;
    const int k = mote_frand() < knows;
    if (!k) { int live[4], nl = 0; for (int s = 0; s < 4; s++) if (!gone[s]) live[nl++] = s; say = live[mote_rand() % (uint32_t)nl]; }
    const char L = (char)('A' + say);
    static const char *const SURE[] = { "It's %c, Del. Definitely %c.", "%c. I'm sure. I have got two GCEs, you know.",
                                        "Easy one, Del. %c.", "%c! Everyone knows that." };
    static const char *const UNSURE[] = { "I think it's %c... but don't quote me.", "Could be %c? Ask Uncle Albert.",
                                          "Erm... %c? Sorry Del, I'm guessing.", "Not a clue. %c, if you push me." };
    const int sure = k && (lv <= 10 || mote_frand() < 0.5f);
    const char *f = sure ? SURE[mote_rand() % 4u] : UNSURE[mote_rand() % 4u];
    snprintf(rod_line, sizeof rod_line, f, L, L);
    used[LF_RODNEY] = 1;
    mote->audio_play_sfx(&ring_sfx, 0.6f);
    go(ST_RODNEY);
}
static void use_top(int k) {
    if (k == LF_TAKE) { go(ST_TAKE); mote->audio_play_sfx(&move_sfx, 0.5f); return; }
    if (used[k]) return;
    if (k == LF_5050) do_5050(); else if (k == LF_BAR) do_bar(); else do_rodney();
}

/* ---- input --------------------------------------------------------------- */
/* the cabinet's buttons: LB + RB held, and with them (see the top) -- 1..4 an
 * answer, 5 50:50, 6 ASK THE BAR, 7 RING RODNEY, 8 TAKE THE MONEY; 0 none */
static int chord(const MoteInput *in) {
    if (!mote_pressed(in, MOTE_BTN_LB) || !mote_pressed(in, MOTE_BTN_RB)) return 0;
    const int u = mote_pressed(in, MOTE_BTN_UP), d = mote_pressed(in, MOTE_BTN_DOWN);
    const int l = mote_pressed(in, MOTE_BTN_LEFT), r = mote_pressed(in, MOTE_BTN_RIGHT);
    if (u && d) return 7;
    if (l && r) return 8;
    if (u) return 1; if (r) return 2; if (d) return 3; if (l) return 4;
    if (mote_pressed(in, MOTE_BTN_A)) return 5;
    if (mote_pressed(in, MOTE_BTN_B)) return 6;
    return 0;
}
static void nav(const MoteInput *in) {
    int c = cur;
    if (c < 4) {
        if (mote_just_pressed(in, MOTE_BTN_UP)) { do c--; while (c >= 0 && gone[c]); if (c < 0) c = 4; }
        else if (mote_just_pressed(in, MOTE_BTN_DOWN)) { int d = c; do d++; while (d < 4 && gone[d]); if (d < 4) c = d; }
    } else {
        if (mote_just_pressed(in, MOTE_BTN_LEFT) && c > 4) c--;
        else if (mote_just_pressed(in, MOTE_BTN_RIGHT) && c < 7) c++;
        else if (mote_just_pressed(in, MOTE_BTN_DOWN)) { c = 0; while (gone[c]) c++; }
    }
    if (c != cur) { cur = c; mote->audio_play_sfx(&move_sfx, 0.4f); }
}
static void choose(int s) { pick = s; cur = s; go(ST_CONFIRM); mote->audio_play_sfx(&move_sfx, 0.5f); }
static void lock_in(void) { go(ST_LOCKED); mote->audio_play_sfx(&lockin_sfx, 0.8f); }

static void g_init(void) {
    mote_rand_seed(mote->micros() ^ 0x5eed1234u);
    load_all();
    mote->scene_set_background(0);
    go(ST_ATTRACT);
}

static void g_update(float dt) {
    const MoteInput *in = mote->input();
    st_t += dt;
    const int ch = chord(in), ch_new = ch && ch != chord_was ? ch : 0;
    chord_was = ch;
    const int A = !ch && mote_just_pressed(in, MOTE_BTN_A), B = !ch && mote_just_pressed(in, MOTE_BTN_B);
    switch (st) {
    case ST_ATTRACT:
        if ((A || ch_new) && st_t > 0.4f) {
            rung = 0; used[0] = used[1] = used[2] = 0;
            mote->audio_play_sfx(&lockin_sfx, 0.6f);
            go(ST_LADDER);
        }
        break;
    case ST_LADDER:
        if (st_t > 2.4f || (st_t > 0.3f && (A || ch_new))) { pick_question(); go(ST_ASK); }
        break;
    case ST_ASK:
        if (ch_new >= 1 && ch_new <= 4) { if (!gone[ch_new - 1]) choose(ch_new - 1); }
        else if (ch_new >= 5) use_top(ch_new - 5);
        else if (!ch) {
            nav(in);
            if (A) { if (cur < 4) choose(cur); else use_top(cur - 4); }
        }
        break;
    case ST_CONFIRM:
        if (A || ch_new == pick + 1) lock_in();
        else if (ch_new >= 1 && ch_new <= 4 && !gone[ch_new - 1]) choose(ch_new - 1);
        else if (B) { go(ST_ASK); }
        break;
    case ST_LOCKED: {
        const float wait = 1.0f + 0.12f * (float)rung;
        if ((int)(st_t * 2.0f) != (int)((st_t - dt) * 2.0f)) mote->audio_play_sfx(&tick_sfx, 0.25f);
        if (st_t > wait) {
            if (ord[pick] == 0) mote->audio_play_sfx(rung == 14 ? &win_sfx : &right_sfx, 0.8f);
            else mote->audio_play_sfx(&wrong_sfx, 0.8f);
            go(ST_REVEAL);
        }
        break; }
    case ST_REVEAL:
        if (st_t > 2.6f || (st_t > 0.8f && (A || ch_new))) {
            if (ord[pick] == 0) { rung++; if (rung == 15) go(ST_WIN); else go(ST_LADDER); }
            else end_game(safe_amt());
        }
        break;
    case ST_BAR: case ST_RODNEY:
        if (st_t > (st == ST_RODNEY ? 1.6f : 0.5f) && (A || B || ch_new)) go(ST_ASK);
        else if (st == ST_RODNEY && st_t < 1.6f && (int)(st_t * 2.5f) != (int)((st_t - dt) * 2.5f)) mote->audio_play_sfx(&ring_sfx, 0.5f);
        break;
    case ST_TAKE:
        if (A || ch_new == 8) end_game(banked());
        else if (B || (ch_new && ch_new != 8)) go(ST_ASK);
        break;
    case ST_WIN:
        if (st_t > 4.0f) end_game(1000000);
        break;
    case ST_END:
        if (st_t > 1.5f && (A || ch_new)) go(ST_ATTRACT);
        break;
    }
}

/* ---- drawing ------------------------------------------------------------- */
static const MoteFont *F, *FL;
#define NAVY   RGB(14, 18, 60)
#define DEEP   RGB(4, 6, 26)
#define GOLD   RGB(255, 200, 60)
#define WHITE  RGB(240, 240, 245)
#define SILVER RGB(150, 160, 200)
#define BOXF   RGB(18, 26, 86)
#define ORANGE RGB(240, 140, 20)
#define GREEN  RGB(40, 190, 70)
#define REDC   RGB(210, 40, 40)
#define BLACK  RGB(0, 0, 0)

static void money_str(char *b, int32_t v) {
    char t[16]; snprintf(t, sizeof t, "%ld", (long)v);
    const int n = (int)strlen(t); int o = 0;
    for (int i = 0; i < n; i++) { b[o++] = t[i]; if ((n - 1 - i) % 3 == 0 && i < n - 1) b[o++] = ','; }
    b[o] = 0;
}
/* a pound sign and the amount; colour 0 white, 1 gold, 2 dark; big for the large font. Returns its width */
static int money_w(const MoteFont *f, int32_t v, int big) { char b[20]; money_str(b, v); return (big ? 10 : 7) + mote_fontw(f, b); }
static int money(uint16_t *fb, const MoteFont *f, int x, int y, int32_t v, int c, int big) {
    char b[20]; money_str(b, v);
    const uint16_t col = c == 0 ? WHITE : c == 1 ? GOLD : DEEP;
    if (big) mote->blit_ex(fb, &pound_img, (float)x + 4.0f, (float)y + 7.5f, c * 6, 0, 6, 9, 0.0f, 1.5f, MOTE_BLEND_NONE, 0, 128);
    else mote->blit(fb, &pound_img, x, y + 1, c * 6, 0, 6, 9, 0, 0, 128);
    return mote_ftext(mote, fb, f, b, x + (big ? 10 : 7), y, col);
}
static void money_c(uint16_t *fb, const MoteFont *f, int cx, int y, int32_t v, int c, int big) {
    money(fb, f, cx - money_w(f, v, big) / 2, y, v, c, big);
}
static void background(uint16_t *fb) {
    for (int y = 0; y < 128; y++) {
        const int t = y < 64 ? y : 127 - y;
        const uint16_t c = RGB(4 + t / 8, 4 + t / 10, 24 + t / 2);
        for (int x = 0; x < 128; x++) fb[y * 128 + x] = c;
    }
}
/* an answer's box: a bar with pointed ends */
static void lozenge(uint16_t *fb, int x0, int y0, int x1, int h, uint16_t fill, uint16_t edge) {
    const int m = h / 2;
    for (int j = 0; j < h; j++) {
        const int in = m - (j < m ? j : (h - 1 - j));
        const int y = y0 + j;
        mote->draw_line(fb, x0 + in, y, x1 - in, y, fill, 0, 128);
        mote->draw_pixel(fb, x0 + in, y, edge); mote->draw_pixel(fb, x1 - in, y, edge);
        if (j == 0 || j == h - 1) mote->draw_line(fb, x0 + in, y, x1 - in, y, edge, 0, 128);
    }
}
/* word-wrapped text in w px; returns the lines drawn (draws nothing when fb is NULL) */
static int wrap(uint16_t *fb, const MoteFont *f, const char *s, int x, int y, int w, int max_lines, uint16_t col, int centre) {
    char line[96]; int nl = 0; const char *p = s;
    while (*p && nl < max_lines) {
        int n = 0, last_sp = -1; line[0] = 0;
        while (p[n] && n < 95) {
            line[n] = p[n]; line[n + 1] = 0;
            if (mote_fontw(f, line) > w) break;
            if (p[n] == ' ') last_sp = n;
            n++;
        }
        int take = n;
        if (p[n] && last_sp > 0) take = last_sp;
        memcpy(line, p, (size_t)take); line[take] = 0;
        if (fb) { if (centre) mote_ftextc(mote, fb, f, x + w / 2, y + nl * f->line_h, col, line); else mote_ftext(mote, fb, f, line, x, y + nl * f->line_h, col); }
        nl++; p += take; while (*p == ' ') p++;
    }
    return nl;
}
static void top_row(uint16_t *fb, int sel_ok) {
    for (int k = 0; k < 4; k++) {
        const int x = 1 + k * 15, u = k < 3 && used[k];
        mote->blit(fb, &lifelines_img, x, 1, k * 14, u ? 11 : 0, 14, 11, 0, 0, 128);
        if (sel_ok && cur == 4 + k) mote->draw_rect(fb, x - 1, 0, 16, 13, GOLD, 0, 0, 128);
    }
    /* what this question is worth */
    const int32_t v = LADDER[rung < 15 ? rung : 14];
    money(fb, F, 126 - money_w(F, v, 0), 1, v, (rung == 4 || rung == 9 || rung == 14) ? 0 : 1, 0);
}
static void question_box(uint16_t *fb) {
    mote->draw_rect(fb, 1, 14, 126, 48, RGB(8, 10, 44), 1, 0, 128);
    mote->draw_rect(fb, 1, 14, 126, 48, SILVER, 0, 0, 128);
}
static void answers(uint16_t *fb) {
    const int r = right_slot();
    for (int s = 0; s < 4; s++) {
        const int y = 64 + s * 16;
        uint16_t fill = BOXF, edge = SILVER, tc = WHITE, lc = GOLD;
        if (gone[s]) { lozenge(fb, 1, y, 126, 15, RGB(8, 10, 40), RGB(60, 64, 100)); continue; }
        const int show_sel = (st == ST_ASK && cur == s);
        if (show_sel) { edge = GOLD; fill = RGB(34, 44, 130); }
        if (pick == s && (st == ST_CONFIRM || st == ST_LOCKED || st == ST_REVEAL)) { fill = ORANGE; tc = DEEP; lc = WHITE; edge = WHITE; }
        if (st == ST_REVEAL) {
            const int blink = ((int)(st_t * 6.0f) & 1) == 0 || st_t > 1.2f;
            if (s == r && blink) { fill = GREEN; tc = WHITE; lc = DEEP; edge = WHITE; }
            else if (s == pick && s != r) { fill = REDC; tc = WHITE; lc = DEEP; }
        }
        lozenge(fb, 1, y, 126, 15, fill, edge);
        char L[3] = { (char)('A' + s), ':', 0 };
        mote_ftext(mote, fb, F, L, 8, y + 2, lc);
        mote_ftext(mote, fb, F, ans(s), 18, y + 2, tc);
    }
}
static void panel(uint16_t *fb, uint16_t edge) {
    mote->draw_rect(fb, 4, 16, 120, 44, DEEP, 1, 0, 128);
    mote->draw_rect(fb, 4, 16, 120, 44, edge, 0, 0, 128);
}
static void lights(uint16_t *fb, float t) {
    for (int i = 0; i < 32; i++) {
        const int on = ((i + (int)(t * 8.0f)) % 4) == 0;
        const uint16_t c = on ? GOLD : RGB(70, 50, 20);
        int x, y;
        if (i < 8) { x = 4 + i * 17; y = 2; } else if (i < 16) { x = 123; y = 4 + (i - 8) * 15; }
        else if (i < 24) { x = 123 - (i - 16) * 17; y = 125; } else { x = 2; y = 123 - (i - 24) * 15; }
        mote->draw_rect(fb, x - 1, y - 1, 3, 3, c, 1, 0, 128);
    }
}

static void g_overlay(uint16_t *fb) {
    if (!F) { F = mote->ui_font(MOTE_FONT_MED); FL = mote->ui_font(MOTE_FONT_LARGE); }
    background(fb);
    switch (st) {
    case ST_ATTRACT: {
        lights(fb, st_t);
        mote_ftextc(mote, fb, FL, 64, 18, WHITE, "WE'LL BE");
        mote_ftextc(mote, fb, FL, 64, 36, GOLD, "MILLIONAIRES");
        mote->draw_line(fb, 14, 56, 113, 56, SILVER, 0, 128);
        mote_ftextc(mote, fb, F, 64, 62, SILVER, "15 QUESTIONS TO");
        money_c(fb, F, 64, 74, 1000000, 1, 0);
        if (sv.best > 0) { mote_ftextc(mote, fb, F, 44, 92, WHITE, "BEST"); money(fb, F, 62, 92, sv.best, 1, 0); }
        if (((int)(st_t * 2.0f) & 1) == 0) mote_ftextc(mote, fb, F, 64, 108, WHITE, "PRESS A TO PLAY");
        break; }
    case ST_LADDER: {
        /* the ladder: the rung you are playing for in orange, the safe rungs white */
        const int target = rung;                     /* 0-based: question rung+1 */
        int top = target + 5; if (top > 14) top = 14; int bot = top - 10; if (bot < 0) { bot = 0; top = 10; }
        for (int k = top, row = 0; k >= bot; k--, row++) {
            const int y = 3 + row * 11;
            const int safe = (k == 4 || k == 9 || k == 14);
            if (k == target) mote->draw_rect(fb, 2, y - 1, 124, 11, ORANGE, 1, 0, 128);
            char n[4]; snprintf(n, sizeof n, "%d", k + 1);
            const uint16_t c = k == target ? DEEP : k < target ? RGB(90, 96, 130) : safe ? WHITE : GOLD;
            mote_ftext(mote, fb, F, n, 6, y, c);
            const int ci = k == target ? 2 : (safe && k >= target) ? 0 : 1;
            if (k < target) { char b[20]; money_str(b, LADDER[k]); mote_ftext(mote, fb, F, b, 122 - mote_fontw(F, b), y, c); }
            else money(fb, F, 122 - money_w(F, LADDER[k], 0), y, LADDER[k], ci, 0);
        }
        break; }
    case ST_ASK: case ST_CONFIRM: case ST_LOCKED: case ST_REVEAL: case ST_BAR: case ST_RODNEY: case ST_TAKE: {
        top_row(fb, st == ST_ASK);
        question_box(fb);
        wrap(fb, F, QZ_BANK[qi].q, 4, 17, 120, 4, WHITE, 0);
        answers(fb);
        if (st == ST_CONFIRM) {
            panel(fb, GOLD);
            mote_ftextc(mote, fb, FL, 64, 22, WHITE, "FINAL ANSWER?");
            mote_ftextc(mote, fb, F, 64, 42, GOLD, "A  YES      B  NO");
        } else if (st == ST_TAKE) {
            panel(fb, GREEN);
            mote_ftextc(mote, fb, F, 64, 20, WHITE, "TAKE THE MONEY?");
            money_c(fb, F, 64, 32, banked(), 1, 0);
            mote_ftextc(mote, fb, F, 64, 45, GOLD, "A  YES      B  NO");
        } else if (st == ST_BAR) {
            panel(fb, RGB(225, 140, 30));
            mote_ftextc(mote, fb, F, 64, 17, WHITE, "THE BAR SAYS");
            for (int s = 0; s < 4; s++) {
                const int x = 16 + s * 26, h = gone[s] ? 0 : bar_pct[s] * 22 / 100;
                mote->draw_rect(fb, x, 50 - h, 14, h > 0 ? h : 1, gone[s] ? RGB(40, 40, 60) : RGB(225, 140, 30), 1, 0, 128);
                char L[2] = { (char)('A' + s), 0 }; mote_ftext(mote, fb, F, L, x + 4, 50, GOLD);
                if (!gone[s]) { char p[6]; snprintf(p, sizeof p, "%d", bar_pct[s]); mote_ftextc(mote, fb, F, x + 7, 40 - h < 27 ? 27 : 40 - h, WHITE, p); }
            }
        } else if (st == ST_RODNEY) {
            panel(fb, RGB(120, 200, 255));
            if (st_t < 1.6f) mote_ftextc(mote, fb, F, 64, 32, WHITE, ((int)(st_t * 3.0f) & 1) ? "RINGING..." : "RINGING");
            else { mote_ftext(mote, fb, F, "RODNEY:", 8, 18, RGB(120, 200, 255)); wrap(fb, F, rod_line, 8, 29, 112, 3, WHITE, 0); }
        } else if (st == ST_REVEAL && st_t > 0.6f && ord[pick] == 0) {
            panel(fb, GREEN);
            mote_ftextc(mote, fb, F, 64, 22, GREEN, "CORRECT!");
            money_c(fb, FL, 64, 36, LADDER[rung], 1, 1);
        } else if (st == ST_REVEAL && st_t > 0.6f) {
            panel(fb, REDC);
            mote_ftextc(mote, fb, F, 64, 22, REDC, "WRONG ANSWER");
            mote_ftextc(mote, fb, F, 64, 38, WHITE, "The right one was shown");
        }
        break; }
    case ST_WIN:
        lights(fb, st_t * 3.0f);
        mote_ftextc(mote, fb, FL, 64, 24, WHITE, "YOU'VE WON");
        money_c(fb, FL, 64, 50, 1000000, 1, 1);
        mote_ftextc(mote, fb, F, 64, 80, GOLD, "LOVELY JUBBLY!");
        break;
    case ST_END:
        lights(fb, st_t * 0.5f);
        if (take_home > 0) {
            mote_ftextc(mote, fb, F, 64, 22, WHITE, "YOU TAKE HOME");
            money_c(fb, FL, 64, 40, take_home, 1, 1);
        } else {
            mote_ftextc(mote, fb, F, 64, 30, WHITE, "YOU LEAVE WITH");
            mote_ftextc(mote, fb, FL, 64, 44, GOLD, "NOTHING");
        }
        if (new_best) mote_ftextc(mote, fb, F, 64, 70, GREEN, "YOUR BEST YET!");
        else if (sv.best > 0) { mote_ftextc(mote, fb, F, 40, 70, SILVER, "BEST"); money(fb, F, 58, 70, sv.best, 1, 0); }
        if (st_t > 1.5f && ((int)(st_t * 2.0f) & 1) == 0) mote_ftextc(mote, fb, F, 64, 100, WHITE, "PRESS A");
        break;
    }
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = { .max_sprites = 1 },     /* all drawn in the overlay: no scene pools */
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }

MOTE_GAME_META("We'll Be Millionaires", "austinio7116");
