/* Two consoles, one fight. Both work out the whole fight for themselves from the same buttons; only buttons go over the wire.
 * What is pressed now counts `delay` steps later on both sides, so that it has arrived over there by then. The host is the left fighter.
 * The kit does not know the wire: give fk_link_open two functions, `send` and `recv`, like link_send and link_recv of Mote.
 *
 *   fk_link_open(&L, host, my_game_number, mote->link_send, mote->link_recv);     after net_lobby has joined the two
 *   once a picture:   switch (fk_link_turn(&L, milliseconds)) {
 *     FK_LINK_GREET   waiting for the first word of the other
 *     FK_LINK_PICK    choosing: write your choice into L.mine[0..3], read the other's from L.other[0..3]; L.ready = 1 when you are done
 *     FK_LINK_FIGHT   L.begun is 1 once: call fk_begin(&g, left, right, false, L.seed) with fk_link_choice(&L, 0) and (&L, 1) and set L.begun = 0. Then
 *                       for (int k = fk_link_steps(&L, wanted, buttons, pause pressed); k > 0; k--) { uint8_t l, r; if (fk_link_next(&L, &l, &r)) fk_step(&g, l, r); fk_link_made(&L, &g); }
 *     FK_LINK_GONE    it is over; L.why says why }
 *   fk_link_leave(&L) says goodbye. After the fight (FK_OVER) both are in FK_LINK_PICK again.
 *
 * A message: 0xB7, length n, n bytes (the first says what it is), two bytes of check. What arrives damaged is skipped, and buttons are sent
 * again until the other side has said that it has them.
 *   H kit game(2) heard                            greeting, until the other's has come
 *   S match state choice(4) stamp(2) echo(2)       the choice of this side, and how long a message takes there and back. state: 1 ready, 2 choosing (not in the fight)
 *   G match delay seed(4) left(4) right(4)         the host begins a fight
 *   I match first(2) want(2) n buttons...          buttons from step `first`; `want`: the first step this side has nothing for
 *   C match step(2) sum(4)                         check sum of the fight after that step, every 64 steps
 *   B why                                          this side leaves */
#define FK_LINK_KIT 2      /* change it whenever the rules of the kit change: two that differ must not fight */
#define FK_LINK_RING 64
#ifndef FK_LINK_MIN
#define FK_LINK_MIN 3      /* steps of delay, at least and at most */
#define FK_LINK_MAX 14
#endif
enum { FK_LINK_GREET, FK_LINK_PICK, FK_LINK_FIGHT, FK_LINK_GONE };
enum { FK_WHY_NONE, FK_WHY_LEFT, FK_WHY_LOST, FK_WHY_VERSION, FK_WHY_SUM };      /* the other left; the wire is dead; another version; the two fights differ */
typedef struct {
    int (*send)(const void *, int); int (*recv)(void *, int);
    uint8_t phase, why, host, ready, oready, begun, paused, mine[4], other[4], left[4], right[4]; uint32_t seed; uint8_t delay; uint16_t waits;      /* for the game to read */
    uint16_t game; uint8_t match, heard, here, asked, over, seen, latch, nrx, rx[48], ntook, minek, theirsk;
    uint8_t in[2][FK_LINK_RING]; uint16_t f, made, got, sent;      /* the next step; steps made by this side, got from the other; what the other has of ours */
    uint16_t now, last, quiet, stamp, took[8], minef[4], theirsf[4]; uint32_t sum[4], theirs[4];
} FkLink;
static uint16_t fk_crc(const uint8_t *p, int n) { uint16_t c = 0xFFFF; while (n--) { c ^= (uint16_t)(*p++ << 8); for (int i = 0; i < 8; i++) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); } return c; }
static uint16_t fk_r16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static void fk_w16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t fk_r32(const uint8_t *p) { return fk_r16(p) | (uint32_t)fk_r16(p + 2) << 16; }
static void fk_w32(uint8_t *p, uint32_t v) { fk_w16(p, v); fk_w16(p + 2, v >> 16); }
static void fk_link_put(FkLink *L, const uint8_t *p, int n) { uint8_t b[52]; b[0] = 0xB7; b[1] = (uint8_t)n; memcpy(b + 2, p, (size_t)n); fk_w16(b + 2 + n, fk_crc(p, n)); L->send(b, n + 4); }
static void fk_link_gone(FkLink *L, int why) { if (L->phase != FK_LINK_GONE) { L->phase = FK_LINK_GONE; L->why = (uint8_t)why; } }
static void fk_link_hello(FkLink *L) { uint8_t p[5] = { 'H', FK_LINK_KIT, 0, 0, L->heard }; fk_w16(p + 2, L->game); fk_link_put(L, p, 5); }
static void fk_link_tell(FkLink *L, const uint8_t *echo) {      /* the choice; a stamp goes straight back to its sender */
    uint8_t p[11] = { 'S', L->match, (uint8_t)(L->ready | (L->phase == FK_LINK_PICK) << 1) }; memcpy(p + 3, L->mine, 4); if (echo) memcpy(p + 9, echo, 2); else if (!L->stamp || (uint16_t)(L->now - L->stamp) > 2000) { L->stamp = L->now | 1; fk_w16(p + 7, L->stamp); } fk_link_put(L, p, 11);
}
static void fk_link_buttons(FkLink *L) {
    int n = (uint16_t)(L->made - L->sent); if (n > 32) n = 32; uint8_t p[40] = { 'I', L->match }; fk_w16(p + 2, L->sent); fk_w16(p + 4, L->got); p[6] = (uint8_t)n; for (int i = 0; i < n; i++) p[7 + i] = L->in[!L->host][(L->sent + i) % FK_LINK_RING]; fk_link_put(L, p, 7 + n);
}
static void fk_link_go(FkLink *L) { uint8_t p[15] = { 'G', L->match, L->delay }; fk_w32(p + 3, L->seed); memcpy(p + 7, L->left, 4); memcpy(p + 11, L->right, 4); fk_link_put(L, p, 15); }
static void fk_link_start(FkLink *L) {      /* from here on the steps are counted; the first `delay` of them have no buttons */
    L->f = 0; L->made = L->got = L->sent = L->delay; memset(L->in, 0, sizeof L->in); L->here = L->asked = L->paused = L->ready = L->oready = L->minek = L->theirsk = L->latch = L->over = L->seen = 0; L->waits = 0; L->quiet = L->now; L->phase = FK_LINK_FIGHT; L->begun = 1;
}
static void fk_link_sums(FkLink *L) { for (int i = 0; i < 4; i++) if ((L->minek & L->theirsk) >> i & 1 && L->minef[i] == L->theirsf[i]) { if (L->sum[i] != L->theirs[i]) { const uint8_t p[2] = { 'B', FK_WHY_SUM }; fk_link_put(L, p, 2); fk_link_gone(L, FK_WHY_SUM); } L->minek &= (uint8_t)~(1 << i); L->theirsk &= (uint8_t)~(1 << i); } }
static void fk_link_message(FkLink *L, const uint8_t *p, int n) {
    switch (p[0]) {
    case 'H': if (n < 5) return; if (p[1] != FK_LINK_KIT || fk_r16(p + 2) != L->game) { if (!p[4]) fk_link_hello(L); fk_link_gone(L, FK_WHY_VERSION); return; } L->heard = 1; if (L->phase == FK_LINK_GREET) L->phase = FK_LINK_PICK; if (!p[4]) fk_link_hello(L); break;
    case 'S': if (n < 11) return; if (fk_r16(p + 7)) fk_link_tell(L, p + 7); else if (L->stamp && fk_r16(p + 9) == L->stamp) { L->took[L->ntook++ & 7] = (uint16_t)((L->now | 1) - L->stamp); L->stamp = 0; }
        if (p[1] != L->match || !(p[2] & 2)) return; L->seen = 1; L->quiet = L->now; if (L->phase != FK_LINK_PICK) return; memcpy(L->other, p + 3, 4); L->oready = p[2] & 1; break;
    case 'G': if (n < 15 || L->host || p[1] == L->match || L->phase == FK_LINK_GONE || p[2] < 1 || p[2] > FK_LINK_MAX) return; L->match = p[1]; L->delay = p[2]; L->seed = fk_r32(p + 3); memcpy(L->left, p + 7, 4); memcpy(L->right, p + 11, 4); memcpy(L->other, p + 7, 4); fk_link_start(L); break;
    case 'I': if (n < 7 || p[1] != L->match || p[6] > n - 7) return; { const uint16_t at = fk_r16(p + 2), want = fk_r16(p + 4); L->here = 1; if ((int16_t)(want - L->sent) > 0 && (int16_t)(L->made - want) >= 0) L->sent = want;
        for (int i = 0; i < p[6]; i++) if ((uint16_t)(at + i) == L->got && (uint16_t)(L->got - L->f) < FK_LINK_RING - 1) { L->in[L->host][L->got % FK_LINK_RING] = p[7 + i]; L->got++; } L->quiet = L->now; } break;
    case 'C': if (n < 8 || p[1] != L->match) return; { const uint16_t f = fk_r16(p + 2); const int i = f >> 6 & 3; L->theirsf[i] = f; L->theirs[i] = fk_r32(p + 4); L->theirsk |= (uint8_t)(1 << i); fk_link_sums(L); } break;
    case 'B': if (n > 1) fk_link_gone(L, p[1]); break;
    default: break;
    }
}
static void fk_link_read(FkLink *L) {
    for (int turn = 0; turn < 24; turn++) {
        const int got = L->recv(L->rx + L->nrx, (int)sizeof L->rx - L->nrx); if (got <= 0) break; L->nrx = (uint8_t)(L->nrx + got);
        for (int at = 0;;) {
            while (at < L->nrx && L->rx[at] != 0xB7) at++; const int left = L->nrx - at, n = left > 1 ? L->rx[at + 1] : 1; if (left > 1 && (n < 1 || n > (int)sizeof L->rx - 4)) { at++; continue; }
            if (left < 2 || left < n + 4) { memmove(L->rx, L->rx + at, (size_t)left); L->nrx = (uint8_t)left; break; }
            if (fk_r16(L->rx + at + 2 + n) != fk_crc(L->rx + at + 2, n)) { at++; continue; } fk_link_message(L, L->rx + at + 2, n); at += n + 4;
        }
    }
}
static void fk_link_open(FkLink *L, bool host, uint16_t game, int (*send)(const void *, int), int (*recv)(void *, int)) { memset(L, 0, sizeof *L); L->host = host; L->game = game; L->send = send; L->recv = recv; for (int i = 0; i < 8; i++) L->took[i] = 60; }
/* how many steps ahead: the slowest but one of the last eight round trips, halved, and one to spare */
static int fk_link_delay(const FkLink *L) { int a = 0, b = 0; for (int i = 0; i < 8; i++) { const int v = L->took[i]; if (v > a) { b = a; a = v; } else if (v > b) b = v; } return fk_clamp((b * 60 + 1999) / 2000 + 1, FK_LINK_MIN, FK_LINK_MAX); }
static const uint8_t *fk_link_choice(const FkLink *L, int side) { return side ? L->right : L->left; }
static int fk_link_turn(FkLink *L, uint32_t ms) {
    if (!L->now) L->last = L->quiet = (uint16_t)ms; L->now = (uint16_t)ms; if (L->phase == FK_LINK_GONE) return L->phase; fk_link_read(L); const uint16_t since = (uint16_t)(L->now - L->last);
    switch (L->phase) {
    case FK_LINK_GREET: if (since > 250) { L->last = L->now; fk_link_hello(L); } break;
    case FK_LINK_PICK: if (L->over && !L->seen) fk_link_buttons(L);      /* the other may still need the last ones of the fight */
        if (since > 200) { L->last = L->now; fk_link_tell(L, 0); }
        if (L->host && L->ready && L->oready && L->phase == FK_LINK_PICK) { L->match++; L->delay = (uint8_t)fk_link_delay(L); L->seed = L->seed * 1664525u + L->now + 1; memcpy(L->left, L->mine, 4); memcpy(L->right, L->other, 4); fk_link_start(L); fk_link_go(L); L->last = L->now; } break;
    case FK_LINK_FIGHT: if (L->host && !L->here && since > 150) { L->last = L->now; fk_link_go(L); } break;
    default: break;
    }
    if (L->phase != FK_LINK_GONE && (uint16_t)(L->now - L->quiet) > 8000 && L->phase != FK_LINK_GREET) fk_link_gone(L, FK_WHY_LOST);      /* eight seconds without a word */
    return L->phase;
}
/* how long nothing has come, in milliseconds: show a word such as "Waiting" after half a second */
static int fk_link_quiet(const FkLink *L) { return (uint16_t)(L->now - L->quiet); }
/* the steps that may be taken now, at most n. b: what is pressed here. pause: the pause button was pressed, by either side it stops both; the one who asked for it goes on again */
static int fk_link_steps(FkLink *L, int n, uint8_t b, bool pause) {
    const int have = (int16_t)(L->got - L->f), room = FK_LINK_RING - 1 - (uint16_t)(L->made - L->sent); if (pause && !L->asked) L->asked = 1; int k = n < have ? n : have; if (k > room) k = room; if (k < 0) k = 0; if (k < n) L->waits = (uint16_t)(L->waits + n - k); if ((b & 3) == 3) b &= (uint8_t)~3;
    if (!k) L->latch |= b & FK_BUTTONS; else { b |= L->latch; L->latch = 0; }      /* a tap while nothing moves is not lost */
    for (int i = 0; i < k; i++) { uint8_t v = b; if (L->asked == 1) { v = FK_UP | FK_DOWN; L->asked = 2; } L->in[!L->host][L->made++ % FK_LINK_RING] = v; }      /* no pad gives up and down together: that says pause, or go on */
    fk_link_buttons(L); return k;
}
/* the buttons of the next step; false: the fight rests, do not step */
static bool fk_link_next(FkLink *L, uint8_t *left, uint8_t *right) {
    uint8_t v[2] = { L->in[0][L->f % FK_LINK_RING], L->in[1][L->f % FK_LINK_RING] }; const uint8_t was = L->paused; L->f++;
    for (int w = 0; w < 2; w++) if ((v[w] & (FK_UP | FK_DOWN)) == (FK_UP | FK_DOWN)) { v[w] = 0; if (w == !L->host) L->asked = 0; if (!L->paused) L->paused = (uint8_t)(1 + w); else if (L->paused == 1 + w && was) L->paused = 0; }
    *left = v[0]; *right = v[1]; return !L->paused;
}
/* after each step, whether it moved or not: compares the two fights now and then, and notices the end */
static void fk_link_made(FkLink *L, const FkFight *g) {
    const bool end = g->phase == FK_OVER; if (end || !(L->f & 63)) { const int i = L->f >> 6 & 3; uint8_t p[8] = { 'C', L->match }; L->sum[i] = fk_sum(g); L->minef[i] = L->f; L->minek |= (uint8_t)(1 << i); fk_w16(p + 2, L->f); fk_w32(p + 4, L->sum[i]); fk_link_put(L, p, 8); fk_link_sums(L); }
    if (end && L->phase == FK_LINK_FIGHT) { L->phase = FK_LINK_PICK; L->over = 1; L->last = L->now; }
}
static void fk_link_leave(FkLink *L) { if (L->phase == FK_LINK_GONE) return; const uint8_t p[2] = { 'B', FK_WHY_LEFT }; fk_link_put(L, p, 2); L->phase = FK_LINK_GONE; L->why = FK_WHY_NONE; }      /* let go of the wire a few pictures later, so that this gets through */
