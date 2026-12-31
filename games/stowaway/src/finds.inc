/* the last things: who has the card, the beetle, a terminal, and a deck in the dark with a flashlight not far from the door */
/* About one deck in a ship has lost most of its weight. Never one of the first four, nor with a door on a clock, nor where it is dark: the way is found as if everything weighed what it should */
static int light_deck(void) { return s_find.low; }
static float airy(void) { return s_find.low ? .36f : 1; }
static inline uint32_t scatter(uint32_t a);
static int low_of(int deck) {
    if (s_dust.what) return 0;      /* what the dust machine shows must stay the only way to its prize */
#ifdef MOTE_HOST
    static int all = -1; if (all < 0) all = getenv("BW_LOW") != 0; if (all) return !(s_find.what >> F_RACE & 1) && s_theme < NTHEME && !is_boss(deck);
#endif
    return deck > 3 && deck < 16 && !is_boss(deck) && !secret_of(deck) && !s_side && s_theme < NTHEME && !(s_find.what >> F_RACE & 1) && scatter(s_ship ^ (uint32_t)(deck * 7919 + 11)) % 2 == 0; }
static int f_k; static int s_lowsay;      /* for the test: 1 it weighs little, 2 it was not to be */
/* A high leap leads to places nobody has proved. So: every spot that hangs together with the door through open air, more than any leap can reach; and from each of them there must be a way to the exit, with jumps he is sure to make there.
 * If one fails, everything weighs what it should on this deck. A piece at a time; 1 when it is known */
static NOINL int light_proof(int a, int b) {
    if (!d_ph) { s_find.low = 1; reach_begin(a); int n = 0; s_queue[n++] = (uint16_t)a; for (int k = 0; k < n; k++) { int i = s_queue[k], l = CELL_L(i), x = CELL_X(i), y = CELL_Y(i); for (int d = 0; d < 4; d++) { int X = x + (d == 0) - (d == 1), Y = y + (d == 2) - (d == 3), j = l * NCELL + Y * MW + X; if (X < 1 || Y < 1 || X >= s_lw - 1 || Y >= s_lh - 1 || BIT(s_seen, j) || !g_open(l, X, Y)) continue; SET(s_seen, j); s_queue[n++] = (uint16_t)j; }
            for (int e = 0; e < s_ndoor; e++) if (s_door[e].x == x && s_door[e].y == y) { int j = (l ^ 1) * NCELL + y * MW + x; if (!BIT(s_seen, j)) { SET(s_seen, j); s_queue[n++] = (uint16_t)j; } } }
        int m = 0; memset(s_seen, 0, sizeof s_seen); for (int k = 0; k < n; k++) { int i = s_queue[k], l = CELL_L(i), x = CELL_X(i), y = CELL_Y(i); if (!g_rest(l, x, y) || g_at(l, x, y) == '^') continue; SET(s_seen, i); s_from[i] = NOWHERE; s_queue[m++] = (uint16_t)i; } s_qn = m; d_ph = 1; return 0; }
    if (d_ph == 1) { if (reach_on()) { stuck_begin(b); d_ph = 2; } return 0; }
    if (!stuck_on()) return 0; int bad; d_ph = 0; if (stuck_count(&bad)) s_find.low = 0; s_lowsay = s_find.low ? 1 : 2; return 1;
}
static NOINL void finds(int deck) {
    if (TWO) return; int t[4] = { 0, 1, 2, 3 }; for (int i = 3; i > 0; i--) { int j = g_in(i + 1), q = t[i]; t[i] = t[j]; t[j] = q; } for (int i = 0; i < 4; i++) s_find.tune[i] = (uint8_t)t[i];
    if (s_find.what >> F_CARD & 1) for (int k = 0; k < 40 && !d_mark('N', 0); k++) { } if (s_findw >> F_BUG & 1) for (int k = 0; k < 20; k++) if (d_mark('\\', 0)) { s_find.what |= 1 << F_BUG; break; } if (s_find.what && g_in(3)) for (int k = 0; k < 9 && !d_mark('I', 0); k++) { }
    s_find.dark = deck > 1 && !secret_of(deck) && !s_side && g_in(6) == 0; if (!s_find.dark) { if (low_of(deck)) f_k = 8; return; } d_mark('K', 0); d_mark('K', 0); int X = (int)s_doorx / T, Y = (int)(s_doory - 1) / T, best = 9999, b = -1; for (int y = 3; y < s_lh - 3; y++) for (int x = 3; x < s_lw - 3; x++) { int d = abs(x - X) + abs(y - Y) * 2; if (d > 2 && d < best && d_stand(x, y) && BIT(s_seen, y * MW + x)) { best = d; b = y * MW + x; } } if (b >= 0) s_mark[0][b / MW][b % MW] = '3';
}
