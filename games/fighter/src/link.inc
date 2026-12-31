/* Two consoles, one fight. Both work out the whole fight for themselves from the same buttons (rules.inc); only buttons cross the wire.
 * What is pressed now counts LK.d steps later on both sides, so that it has arrived over there by then. The host is the left fighter.
 *
 * A message: 0xB7, length n, n bytes (the first says what it is), two bytes of check. What arrives damaged is skipped; buttons are sent
 * again until the other side has said that it has them.
 *   H version(3) fighters places heard                 greeting, repeated until the other side's has come
 *   S match fighter place light state stamp(2) echo(2)    the choice of this side, and the time a message takes; state: 1 ready, 2 and 4 outfit (0 to 2), 8 busy unpacking
 *   G match left right place light delay               the host begins a fight; light: 1 night, 2 and 4 outfit left, 8 and 16 outfit right
 *   I match first(2) want(2) n buttons...              buttons from step `first`; `want`: the next step this side has nothing for
 *   C match step(2) sum(4)                             check sum of the rules after that step, every 64 steps
 *   B why                                              this side leaves; why: a NOTE_, 0 when the player wanted it */
#define LK_PROTO 1
#define LK_RING 64
#define LK_MIN 3
#define LK_MAX 14
enum { NOTE_NONE, NOTE_LEFT, NOTE_LOST, NOTE_VERSION, NOTE_SUM };
static struct {
    uint8_t on, host, match, greeted, ready, oready, d, here, done, going, loaded, pause, asked, note, bye, wins[2], rx[48], ver[3], latch; int8_t place, night, foe; int rxn; float quiet, tick;
    uint8_t in[2][LK_RING]; uint16_t f, made, got, sent;      /* the next step; steps made by this side, got from the other; what the other side has of ours */
    uint16_t stamp, took[8]; uint8_t ntook; uint32_t mine[4], theirs[4]; uint16_t minef[4], theirsf[4]; uint8_t minek, theirsk; int waits;
} LK;
static uint16_t lk_crc(const uint8_t *p, int n) { uint16_t c = 0xFFFF; while (n--) { c ^= (uint16_t)(*p++ << 8); for (int i = 0; i < 8; i++) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); } return c; }
static uint32_t lk_sum(void) { const uint8_t *p = (const uint8_t *)&g_sim; uint32_t h = 2166136261u; for (unsigned i = 0; i < sizeof g_sim; i++) h = (h ^ p[i]) * 16777619u; return h; }
#ifdef MOTE_HOST
static int s_lkn;      /* pictures since the start */
/* F_LINK: every change of state on stderr, so that a run without a fight explains itself */
static void lk_say(const char *what) { if (getenv("F_LINK")) fprintf(stderr, "state picture %d ms %u page %d row %d on %d host %d greeted %d ready %d other %d going %d loaded %d here %d match %d note %d wire %d: %s\n", s_lkn, (unsigned)(mote->micros() / 1000), s_page, s_row, LK.on, LK.host, LK.greeted, LK.ready, LK.oready, LK.going, LK.loaded, LK.here, LK.match, LK.note, LK.on ? (int)mote->link_status() : -1, what); }
static void lk_watch(void) {
    static uint32_t was = ~0u; static int page = -1; const uint32_t v = LK.on | LK.host << 1 | LK.greeted << 2 | LK.ready << 3 | LK.oready << 4 | LK.going << 5 | LK.loaded << 6 | LK.here << 7 | LK.note << 8 | (uint32_t)LK.match << 16; s_lkn++;
    const MoteInput *in = mote->input(); if ((LK.on || s_page != PG_FIGHT) && (mote_just_pressed(in, MOTE_BTN_A) || mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) && s_page != PG_FIGHT) lk_say(mote_just_pressed(in, MOTE_BTN_A) ? "A pressed" : mote_just_pressed(in, MOTE_BTN_B) ? "B pressed" : "MENU pressed");
    if (v != was || page != s_page) { was = v; page = s_page; lk_say(LK.on && s_page == PG_PICK ? LK.greeted ? LK.ready ? "ready" : "choosing" : "joined, greeting" : s_page == PG_LOAD && LK.on ? "begin" : "-"); }
}
#endif
static uint16_t lk_ms(void) { return (uint16_t)(mote->micros() / 1000); }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static void wr16(uint8_t *p, int v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void lk_put(const uint8_t *p, int n) { uint8_t b[52]; b[0] = 0xB7; b[1] = (uint8_t)n; memcpy(b + 2, p, n); wr16(b + 2 + n, lk_crc(p, n)); mote->link_send(b, n + 4); }
extern const char mote_game_version[]; extern const char *const mote_game_name;
static void lk_version(uint8_t *v) { const char *s = mote_game_version; for (int i = 0; i < 3; i++) { v[i] = 0; while (*s >= '0' && *s <= '9') v[i] = (uint8_t)(v[i] * 10 + *s++ - '0'); if (*s) s++; } }
static void lk_hello(void) { uint8_t p[7] = { 'H', 0, 0, 0, FIGHTERS, NPLACES, LK.greeted }; lk_version(p + 1); lk_put(p, 7); }
static uint8_t lk_mine(void) { return (uint8_t)(LK.ready | s_dme << 1 | (g_ld.w >= 0 ? 8 : 0)); }
static void lk_state(void) { uint8_t p[10] = { 'S', LK.match, s_me, s_placeno, s_night, lk_mine() }; const uint16_t now = lk_ms() | 1; if (g_ld.w < 0 && (!LK.stamp || (uint16_t)(now - LK.stamp) > 2000)) { LK.stamp = now; wr16(p + 6, now); } lk_put(p, 10); }
static void lk_buttons(void) {
    int n = (uint16_t)(LK.made - LK.sent); if (n > 32) n = 32; uint8_t p[40] = { 'I', LK.match }; wr16(p + 2, LK.sent); wr16(p + 4, LK.got); p[6] = (uint8_t)n; for (int i = 0; i < n; i++) p[7 + i] = LK.in[!LK.host][(LK.sent + i) % LK_RING]; lk_put(p, 7 + n);
}
static void lk_sums(void) { for (int i = 0; i < 4; i++) if ((LK.minek & LK.theirsk) >> i & 1 && LK.minef[i] == LK.theirsf[i]) { if (LK.mine[i] != LK.theirs[i]) LK.note = NOTE_SUM; LK.minek &= (uint8_t)~(1 << i); LK.theirsk &= (uint8_t)~(1 << i); } }
static void lk_check(void) { const int i = LK.f >> 6 & 3; uint8_t p[8] = { 'C', LK.match }; const uint32_t h = lk_sum(); LK.mine[i] = h; LK.minef[i] = LK.f; LK.minek |= (uint8_t)(1 << i); wr16(p + 2, LK.f); wr16(p + 4, (int)(h & 0xFFFF)); wr16(p + 6, (int)(h >> 16)); lk_put(p, 8); lk_sums();
#ifdef MOTE_HOST
    if (getenv("F_LINK")) fprintf(stderr, "sum match %d step %d %08x\n", LK.match, LK.f, (unsigned)h);
#endif
}
static void lk_sides(int *a, int *b) { *a = LK.host ? s_me : s_foe; *b = LK.host ? s_foe : s_me; }
static void lk_go(void) { int a, b; lk_sides(&a, &b); const uint8_t p[7] = { 'G', LK.match, (uint8_t)a, (uint8_t)b, s_placeno, (uint8_t)(s_night | s_dme << 1 | s_dfoe << 3), LK.d }; lk_put(p, 7); }
static void lk_begin(int delay) {      /* from here on the steps are counted; the first `delay` of them have no buttons */
    LK.d = (uint8_t)delay; LK.f = 0; LK.made = LK.got = LK.sent = (uint16_t)delay; memset(LK.in, 0, sizeof LK.in); LK.here = LK.loaded = LK.done = LK.pause = LK.asked = LK.ready = LK.oready = LK.minek = LK.theirsk = 0; LK.waits = 0; LK.quiet = 0;
}
static void lk_message(const uint8_t *p, int n) {
    switch (p[0]) {
    case 'H': if (n < 7) return; { uint8_t v[3]; lk_version(v); memcpy(LK.ver, p + 1, 3); if (memcmp(v, p + 1, 3) || p[4] != FIGHTERS || p[5] != NPLACES) LK.note = NOTE_VERSION; LK.greeted = 1; if (!p[6]) lk_hello(); } break;
    case 'S': if (n < 10 || p[2] >= FIGHTERS || p[3] >= NPLACES) return;
        if (rd16(p + 6)) { uint8_t e[10]; memcpy(e, p, 10); e[0] = 'S'; e[1] = LK.match; e[2] = s_me; e[3] = s_placeno; e[4] = s_night; e[5] = lk_mine(); wr16(e + 6, 0); e[8] = p[6]; e[9] = p[7]; lk_put(e, 10); }      /* a stamp goes straight back */
        else if (LK.stamp && rd16(p + 8) == LK.stamp) { if (!(p[5] & 8) && g_ld.w < 0) LK.took[LK.ntook++ & 7] = (uint16_t)((lk_ms() | 1) - LK.stamp); LK.stamp = 0; }      /* unpacking makes slow pictures, which there are none of in a fight */
        if (p[1] != LK.match || LK.going) return; s_foe = p[2]; LK.oready = p[5] & 1; s_dfoe = wear_ok(p[5] >> 1 & 3); LK.done = 1; if (!LK.host) { s_placeno = p[3]; s_night = p[4] & 1; } break;
    case 'G': if (n < 7 || LK.host || p[1] == LK.match || p[2] >= FIGHTERS || p[3] >= FIGHTERS || p[4] >= NPLACES || p[6] < 1 || p[6] > LK_MAX) return; LK.match = p[1]; s_foe = p[2]; s_me = p[3]; s_placeno = p[4]; s_night = p[5] & 1; s_dfoe = wear_ok(p[5] >> 1 & 3); s_dme = wear_ok(p[5] >> 3 & 3); lk_begin(p[6]); LK.going = 1; break;
    case 'I': if (n < 7 || p[1] != LK.match || p[6] > n - 7) return; { const uint16_t at = rd16(p + 2), want = rd16(p + 4); LK.here = 1; if ((int16_t)(want - LK.sent) > 0 && (int16_t)(LK.made - want) >= 0) LK.sent = want;
        for (int i = 0; i < p[6]; i++) if ((uint16_t)(at + i) == LK.got && (uint16_t)(LK.got - LK.f) < LK_RING - 1) { LK.in[LK.host][LK.got % LK_RING] = p[7 + i]; LK.got++; LK.quiet = 0; } } break;
    case 'C': if (n < 8 || p[1] != LK.match) return; { const uint16_t f = rd16(p + 2); const int i = f >> 6 & 3; LK.theirsf[i] = f; LK.theirs[i] = rd16(p + 4) | (uint32_t)rd16(p + 6) << 16; LK.theirsk |= (uint8_t)(1 << i); lk_sums(); } break;
    case 'B': if (!LK.note) LK.note = n > 1 && (p[1] == NOTE_SUM || p[1] == NOTE_VERSION) ? p[1] : NOTE_LEFT; break;
    }
}
static void lk_read(void) {
    for (int turn = 0; turn < 24; turn++) {
        const int got = mote->link_recv(LK.rx + LK.rxn, (int)sizeof LK.rx - LK.rxn); if (got <= 0) break; LK.rxn += got;
        for (int at = 0;;) {
            while (at < LK.rxn && LK.rx[at] != 0xB7) at++; const int left = LK.rxn - at, n = left > 1 ? LK.rx[at + 1] : 1; if (left > 1 && (n < 1 || n > (int)sizeof LK.rx - 4)) { at++; continue; }
            if (left < 2 || left < n + 4) { memmove(LK.rx, LK.rx + at, left); LK.rxn = left; break; }
            if (rd16(LK.rx + at + 2 + n) != lk_crc(LK.rx + at + 2, n)) { at++; continue; } lk_message(LK.rx + at + 2, n); at += n + 4;
        }
    }
    if (!LK.note && (mote->link_status() != MOTE_LINK_CONNECTED || mote->net_health() == MOTE_NET_LOST)) LK.note = NOTE_LOST;
}
/* how many steps ahead: the slowest but one of the last eight round trips there and back, halved, and one to spare */
static int lk_delay(void) {
#ifdef MOTE_HOST
    if (getenv("F_DELAY")) return atoi(getenv("F_DELAY"));
#endif
    int a = 0, b = 0; for (int i = 0; i < 8; i++) { const int v = LK.took[i]; if (v > a) { b = a; a = v; } else if (v > b) b = v; } return clampi((b * 60 + 1999) / 2000 + 1, LK_MIN, LK_MAX); }
static void lk_close(void) { if (LK.bye) { LK.bye = 0; mote->link_stop(); } }
static void lk_leave(bool tell) {      /* out of it: own place and light again; the wire is let go a moment later, so that the farewell gets through */
    if (!LK.on) return; if (tell) { const uint8_t p[2] = { 'B', LK.note }; lk_put(p, 2); } LK.on = LK.going = 0; LK.bye = 12; s_placeno = (uint8_t)LK.place; s_night = (uint8_t)LK.night; s_foe = (uint8_t)LK.foe; s_dfoe = s_me == s_foe ? !s_dme : 0; if (!pair_ok(s_me, s_foe)) s_foe = !s_me;
}
static bool lk_meet(void) {      /* the engine's own page for finding one another */
    const MoteNetCfg C = { mote_game_name, LK_PROTO, MOTE_NET_ALL }; lk_close(); int host = 0;
#ifdef MOTE_HOST
    lk_say("joining page opens");
#endif
    const int got = mote->net_lobby(&C, &host);
#ifdef MOTE_HOST
    lk_say(got == MOTE_NET_CONNECTED ? "joining page: connected" : "joining page: left without the other");
#endif
    if (got != MOTE_NET_CONNECTED) return false;
    memset(&LK, 0, sizeof LK); LK.on = 1; LK.host = host != 0; LK.place = (int8_t)s_placeno; LK.night = (int8_t)s_night; LK.foe = (int8_t)s_foe; LK.tick = 9; for (int i = 0; i < 8; i++) LK.took[i] = 60; return true;
}
/* the steps that may be taken now, at most n. b: what is pressed on this console */
static int lk_steps(int n, uint8_t b, bool menu) {
    const int have = (int16_t)(LK.got - LK.f); if (menu && !LK.asked) LK.asked = 1; int k = n < have ? n : have; if (k < 0) k = 0; if (k < n) LK.waits += n - k;
    if (!k) LK.latch |= b & 0xF0; else { b |= LK.latch; LK.latch = 0; }      /* a tap while nothing moves is not lost */
    for (int i = 0; i < k; i++) { uint8_t v = b; if (LK.asked == 1) { v = B_UP | B_DOWN; LK.asked = 2; } LK.in[!LK.host][LK.made++ % LK_RING] = v; }      /* no pad gives up and down together: that says pause, or go on */
    lk_buttons(); return k;
}
/* buttons of the next step; false: the fight rests */
static bool lk_next(uint8_t *b0, uint8_t *b1) {
    *b0 = LK.in[0][LK.f % LK_RING]; *b1 = LK.in[1][LK.f % LK_RING]; LK.f++; const uint8_t was = LK.pause;
    for (int w = 0; w < 2; w++) { uint8_t *b = w ? b1 : b0; if ((*b & 3) == 3) { *b = 0; if (!LK.pause) LK.pause = (uint8_t)(1 + w); else if (LK.pause == 1 + w && was) LK.pause = 0; } }
    if (LK.pause != was) LK.asked = 0; return !LK.pause;
}
/* what the pages show and do */
static int lk_side(void) { return LK.on && !LK.host; }      /* which fighter is played on this console */
