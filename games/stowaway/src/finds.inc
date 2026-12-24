/* the last things: who has the card, the beetle, a terminal, and a deck in the dark with a flashlight not far from the door */
static NOINL void finds(int deck) {
    if (TWO) return; int t[4] = { 0, 1, 2, 3 }; for (int i = 3; i > 0; i--) { int j = g_in(i + 1), q = t[i]; t[i] = t[j]; t[j] = q; } for (int i = 0; i < 4; i++) s_find.tune[i] = (uint8_t)t[i];
    if (s_find.what >> F_CARD & 1) for (int k = 0; k < 40 && !d_mark('N', 0); k++) { } if (s_findw >> F_BUG & 1) for (int k = 0; k < 20; k++) if (d_mark('\\', 0)) { s_find.what |= 1 << F_BUG; break; } if (s_find.what && g_in(3)) for (int k = 0; k < 9 && !d_mark('I', 0); k++) { }
    s_find.dark = deck > 1 && !secret_of(deck) && !s_side && g_in(6) == 0; if (!s_find.dark) return; d_mark('K', 0); d_mark('K', 0); int X = (int)s_doorx / T, Y = (int)(s_doory - 1) / T, best = 9999, b = -1; for (int y = 3; y < s_lh - 3; y++) for (int x = 3; x < s_lw - 3; x++) { int d = abs(x - X) + abs(y - Y) * 2; if (d > 2 && d < best && d_stand(x, y) && BIT(s_seen, y * MW + x)) { best = d; b = y * MW + x; } } if (b >= 0) s_mark[0][b / MW][b % MW] = '3';
}
