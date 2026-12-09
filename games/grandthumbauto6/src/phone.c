/*
 * Grand Thumb Auto VI — the phone. Hold B to take it out (the game waits);
 * B puts it away or goes back a screen; Up/Down/Left/Right move, A opens.
 *
 *   THUMBTOK  the feed: the Keys' finest posting, and your own clips. POST
 *             captures this moment with a caption; likes and followers come in
 *             over the next half-minute (more for a better moment), and pay.
 *   MESSAGES  texts from your partner and from Lenny, who has work for you.
 *   MAP       the whole state, with the job, the safehouses, the date spots,
 *             your partner and you.
 */
#include "play.h"
#include <stdio.h>
#include "phone.sfx.h"

enum { PH_CLOSED, PH_HOME, PH_TOK, PH_MSG, PH_MAP };
static int s_screen, s_sel, s_scroll;

/* ---- messages ---- */
#define NMSG 8
static struct { const char *from; char text[128]; } s_msg[NMSG];
static int s_nmsg, s_unread;
static float s_toast_t; static const char *s_toast_from;
static float s_saved_t;
static void phone_toast_saved(void) { s_saved_t = 1.5f; }

void phone_text(const char *from, const char *text) {
    for (int i = NMSG - 1; i > 0; i--) s_msg[i] = s_msg[i - 1];
    s_msg[0].from = from;
    snprintf(s_msg[0].text, sizeof s_msg[0].text, "%s", text);
    if (s_nmsg < NMSG) s_nmsg++;
    s_unread++;
    s_toast_t = 3.0f; s_toast_from = from;
    play_sfx(&phone_sfx, 0.5f);
}

/* ---- ThumbTok ---- */
static const char *const FEED[][2] = {
    { "@KEYWESTKAREN", "WHO PARKED A BOAT IN THE DRIVE THRU" },
    { "@GATORGUY69", "FOUND A GATOR IN MY POOL. NAMED HIM STEVE. STEVE STAYS" },
    { "@THUMBNEWS", "LOCAL MAN ARRESTED FOR WALKING IGUANA ON A LEASH. IGUANA RELEASED" },
    { "@MIAMIVICEPRES", "THIS SUNSET HAS NO NOTES" },
    { "@CONCHQUEEN", "EIGHTH KEY LIME PIE TODAY. NOBODY SAY ANYTHING" },
    { "@PORTTHUMBPD", "PLEASE STOP POSTING YOUR CAR CHASES WITH #SENDIT" },
    { "@BEACHBUM_BRAD", "SUNBURNT IN THE SHAPE OF MY PHONE. WORTH IT" },
    { "@FLAMINGOFAN", "THE PINK ONES ARE BACK AT THE PIER" },
    { "@HURRICANEHANK", "STORM SEASON PREP: 40 CASES OF SODA AND A KAYAK" },
    { "@MILETHUMBMAYOR", "THE ROOSTERS ARE CITIZENS. LEAVE THEM BE" },
    { "@SPEEDBOATSAL", "LOST MY SUNGLASSES OFF SEVEN THUMB BRIDGE AGAIN" },
    { "@CLUBNEON", "LADIES NIGHT. GENTS NIGHT. EVERYONE NIGHT. EVERY NIGHT" },
};
#define NFEED (int)(sizeof FEED / sizeof FEED[0])
#define NMINE 4
static struct { char text[64]; int likes, target; float t; } s_mine[NMINE];
static int s_nmine, s_followers = 12;
static float s_post_cool;

static void post_clip(void) {
    int hype = 3;
    const char *cap = couple_caption(&hype);
    for (int i = NMINE - 1; i > 0; i--) s_mine[i] = s_mine[i - 1];
    snprintf(s_mine[0].text, sizeof s_mine[0].text, "%s", cap);
    s_mine[0].likes = 0;
    s_mine[0].target = hype * hype * 12 + s_followers / 4 + (int)(g_vibe * 0.5f);
    s_mine[0].t = 0;
    if (s_nmine < NMINE) s_nmine++;
    s_post_cool = 8.0f;
    missions_on_post(hype);
}

/* likes trickle in on the clips; each like pays a little and the followers grow */
void phone_tick(float dt) {
    if (s_toast_t > 0) s_toast_t -= dt;
    if (s_saved_t > 0) s_saved_t -= dt;
    if (s_post_cool > 0) s_post_cool -= dt;
    for (int i = 0; i < s_nmine; i++) {
        if (s_mine[i].likes >= s_mine[i].target) continue;
        s_mine[i].t += dt;
        int want = (int)(s_mine[i].target * clampf(s_mine[i].t / 25.0f, 0, 1));
        while (s_mine[i].likes < want) {
            s_mine[i].likes++;
            if ((s_mine[i].likes % 10) == 0) { g_cash += 5; s_followers++; }
            if ((s_mine[i].likes % 50) == 0) g_vibe = clampf(g_vibe + 1, 0, 100);
        }
    }
}

int phone_followers(void) { return s_followers; }
void phone_set_followers(int n) { s_followers = n; }
void phone_open(void) { s_screen = PH_HOME; s_sel = 0; s_scroll = 0; }

int phone_update(const MoteInput *in, float dt) {
    (void)dt;
    if (s_screen == PH_CLOSED) return 0;
    int up = mote_just_pressed(in, MOTE_BTN_UP), dn = mote_just_pressed(in, MOTE_BTN_DOWN);
    int lf = mote_just_pressed(in, MOTE_BTN_LEFT), rt = mote_just_pressed(in, MOTE_BTN_RIGHT);
    int a = mote_just_pressed(in, MOTE_BTN_A), b = mote_just_pressed(in, MOTE_BTN_B);
    switch (s_screen) {
    case PH_HOME:
        if (lf || up) s_sel = (s_sel + 5) % 6;
        if (rt || dn) s_sel = (s_sel + 1) % 6;
        if (a && s_sel == 5) { save_game(); phone_toast_saved(); break; }
        if (a && s_sel == 4) { s_screen = PH_CLOSED; couple_swap(); break; }   /* play as the other one */
        if (a && s_sel == 3) {                     /* call your partner: meet up, or see you later */
            if (couple_partner_mode()) couple_split(); else couple_request_meet();
            s_screen = PH_CLOSED; break;
        }
        if (a) { s_screen = s_sel == 0 ? PH_TOK : s_sel == 1 ? PH_MSG : PH_MAP; s_scroll = 0; if (s_screen == PH_MSG) s_unread = 0; }
        if (b) s_screen = PH_CLOSED;
        break;
    case PH_TOK:
        if (up && s_scroll > 0) s_scroll--;
        if (dn && s_scroll < s_nmine + NFEED - 1) s_scroll++;
        if (a && s_post_cool <= 0) { post_clip(); s_scroll = 0; }
        if (b) s_screen = PH_HOME;
        break;
    case PH_MSG:
        if (up && s_scroll > 0) s_scroll--;
        if (dn && s_scroll < s_nmsg - 1) s_scroll++;
        if (b) s_screen = PH_HOME;
        break;
    case PH_MAP:
        if (b || a) s_screen = PH_HOME;
        break;
    }
    return 1;
}

/* ---- drawing ---- */
#define PX0 14
#define PY0 6
#define PW 100
#define PH 116
static void fill(uint16_t *fb, int x0, int y0, int w, int h, uint16_t c) {
    for (int y = y0; y < y0 + h; y++) if (y >= 0 && y < 128)
        for (int x = x0; x < x0 + w; x++) if (x >= 0 && x < 128) fb[y * 128 + x] = c;
}
static int wrap(uint16_t *fb, const char *s, int x, int y, int cols, uint16_t col, int ymax) {
    char buf[24];
    while (*s && y < ymax) {
        int n = (int)strlen(s), cut = n;
        if (n > cols) { cut = cols; while (cut > 0 && s[cut] != ' ') cut--; if (cut == 0) cut = cols; }
        memcpy(buf, s, (size_t)cut); buf[cut] = 0;
        g_api->text(fb, buf, x, y, col);
        s += cut; while (*s == ' ') s++;
        y += 8;
    }
    return y;
}

void phone_overlay(uint16_t *fb) {
    /* the text notification, when the phone's away */
    if (s_screen == PH_CLOSED) {
        if (s_toast_t > 0 && s_toast_from) {
            char b[24]; snprintf(b, sizeof b, "TEXT: %s", s_toast_from);
            int w = 6 * (int)strlen(b) + 6;
            fill(fb, 64 - w / 2, 56, w, 11, MOTE_RGB565(30, 20, 50));
            g_api->text(fb, b, 64 - w / 2 + 3, 58, MOTE_RGB565(120, 255, 160));
        }
        return;
    }
    /* the handset: a dark body with a pastel screen */
    uint16_t body = MOTE_RGB565(24, 20, 36), scr = MOTE_RGB565(250, 244, 250), ink = MOTE_RGB565(40, 30, 60);
    uint16_t pink = MOTE_RGB565(255, 80, 170), teal = MOTE_RGB565(40, 190, 200);
    fill(fb, PX0 - 3, PY0 - 3, PW + 6, PH + 6, body);
    fill(fb, PX0, PY0, PW, PH, scr);
    fill(fb, PX0, PY0, PW, 9, MOTE_RGB565(60, 40, 90));
    char st[24]; int hh = (int)((g_tod - floorf(g_tod)) * 24 + 6) % 24;
    snprintf(st, sizeof st, "%02d:%02d", hh, (int)(g_time) % 60);
    g_api->text(fb, st, PX0 + 2, PY0 + 1, MOTE_RGB565(255, 255, 255));
    snprintf(st, sizeof st, "$%d", g_cash);
    g_api->text(fb, st, PX0 + PW - 2 - 6 * (int)strlen(st), PY0 + 1, MOTE_RGB565(120, 255, 160));
    int y = PY0 + 12;
    switch (s_screen) {
    case PH_HOME: {
        char callb[24];
        snprintf(callb, sizeof callb, "%s %s", couple_partner_mode() ? "BYE," : "MEET", couple_name(g_me ^ 1));
        char swb[24]; snprintf(swb, sizeof swb, "BE %s", couple_name(g_me ^ 1));
        const char *APP[6] = { "THUMBTOK", "MESSAGES", "MAP", callb, swb, s_saved_t > 0 ? "SAVED!" : "SAVE GAME" };
        const uint16_t ac[6] = { pink, teal, MOTE_RGB565(250, 190, 60), MOTE_RGB565(120, 200, 120), MOTE_RGB565(240, 120, 60), MOTE_RGB565(130, 110, 220) };
        for (int i = 0; i < 6; i++) {
            int yy = y + 1 + i * 16;
            fill(fb, PX0 + 6, yy, PW - 12, 14, i == s_sel ? ac[i] : MOTE_RGB565(232, 226, 238));
            g_api->text(fb, APP[i], PX0 + 14, yy + 3, i == s_sel ? MOTE_RGB565(255, 255, 255) : ink);
            if (i == 1 && s_unread) { char b[6]; snprintf(b, sizeof b, "%d", s_unread); fill(fb, PX0 + PW - 20, yy + 1, 11, 11, MOTE_RGB565(240, 40, 60)); g_api->text(fb, b, PX0 + PW - 17, yy + 3, 0xFFFF); }
        }
        break; }
    case PH_TOK: {
        char b[32];
        snprintf(b, sizeof b, "THUMBTOK  %d FOLLOW", s_followers);
        g_api->text(fb, b, PX0 + 2, y, pink);
        y += 9;
        fill(fb, PX0 + 2, y, PW - 4, 11, s_post_cool > 0 ? MOTE_RGB565(200, 190, 210) : pink);
        g_api->text(fb, s_post_cool > 0 ? "POSTED!" : "A: POST A CLIP", PX0 + 6, y + 2, 0xFFFF);
        y += 14;
        int idx = s_scroll;
        while (y < PY0 + PH - 10 && idx < s_nmine + NFEED) {
            const char *who, *txt; char likes[24];
            if (idx < s_nmine) { who = g_me ? "@ROXY.RIDES" : "@DEX.DRIVES"; txt = s_mine[idx].text; snprintf(likes, sizeof likes, "<3 %d", s_mine[idx].likes); }
            else { int k = (idx - s_nmine + (int)(g_time / 20)) % NFEED; who = FEED[k][0]; txt = FEED[k][1]; snprintf(likes, sizeof likes, "<3 %d", 40 + k * 173 % 900); }
            g_api->text(fb, who, PX0 + 2, y, idx < s_nmine ? pink : teal);
            y = wrap(fb, txt, PX0 + 2, y + 8, 16, ink, PY0 + PH - 2);
            g_api->text(fb, likes, PX0 + 2, y, MOTE_RGB565(200, 60, 120));
            y += 11;
            idx++;
        }
        break; }
    case PH_MSG: {
        g_api->text(fb, "MESSAGES", PX0 + 2, y, teal);
        y += 10;
        if (!s_nmsg) g_api->text(fb, "NO MESSAGES", PX0 + 6, y + 10, ink);
        for (int i = s_scroll; i < s_nmsg && y < PY0 + PH - 10; i++) {
            g_api->text(fb, s_msg[i].from, PX0 + 2, y, MOTE_RGB565(180, 60, 140));
            y = wrap(fb, s_msg[i].text, PX0 + 2, y + 8, 16, ink, PY0 + PH - 2) + 4;
        }
        break; }
    case PH_MAP: {
        /* the whole state, 4 tiles to a pixel; the markers on top */
        int mw = PW - 4, mh = PH - 14, mx0 = PX0 + 2, my0 = PY0 + 11;
        for (int py = 0; py < mh; py++)
            for (int px = 0; px < mw; px++) {
                int tx = px * MAPW / mw, tz = py * MAPH / mh;
                fb[(my0 + py) * 128 + mx0 + px] = world_tile_rgb(tile_at(tx, tz));
            }
        float mxs[12], mzs[12]; uint16_t mc[12];
        int n = couple_markers(mxs, mzs, mc, 11);
        n += missions_markers(mxs + n, mzs + n, mc + n, 12 - n);
        for (int i = 0; i < n; i++) {
            int px = mx0 + (int)(mxs[i] / TILE * mw / MAPW), py = my0 + (int)(mzs[i] / TILE * mh / MAPH);
            fill(fb, px - 1, py - 1, 3, 3, mc[i]);
        }
        float fx = g_onfoot ? g_fx : g_car[g_pc].x, fz = g_onfoot ? g_fz : g_car[g_pc].z;
        int px = mx0 + (int)(fx / TILE * mw / MAPW), py = my0 + (int)(fz / TILE * mh / MAPH);
        if (((int)(g_api->micros() / 250000)) & 1) fill(fb, px - 2, py - 2, 5, 5, 0xFFFF);
        fill(fb, px - 1, py - 1, 3, 3, MOTE_RGB565(20, 20, 20));
        break; }
    }
    g_api->text(fb, "B: BACK", PX0 + PW - 44, PY0 + PH - 8, MOTE_RGB565(150, 140, 170));
}
