/* the wild ground of the new lands, measured in 1/16 yards like the basalt above. -1: painted like any other ground */
static int nearest_(int x, int y, int cell, int seed, int odds, int *d2) {      /* the nearest of some scattered places: its number, and how far it is, squared */
    const int i = (int)floorf(x / (float)cell), j = (int)floorf(y / (float)cell); uint32_t best = 0; *d2 = 1 << 28; for (int b = -1; b < 2; b++) for (int a = -1; a < 2; a++) { const uint32_t h = hash2(i + a + seed, j + b + 9); if ((int)(h & 255) > odds) continue; const int u = x - (i + a) * cell - (int)((h >> 8 & 255) * cell >> 8), v = y - (j + b) * cell - (int)((h >> 16 & 255) * cell >> 8), d = u * u + v * v * 3 / 2; if (d < *d2) { *d2 = d; best = h | 1; } } return (int)(best >> 24) + (best ? 1 : 0); }
static int land_ground(int k, int q, float e, int X, int Y, int S, int di, uint32_t h) {
    if (k != ROUGH && k != DEEP && k != TREE && k != OUTB) return -1; const int b = SLOT[k], x = X * 16 / S, y = Y * 16 / S, o = S == 1 ? 16 : 8;
    if (s_style == FROST) {      /* wind-blown snow: long low ridges, bare blue ice where it has been swept away, and here and there a deep crack */
        #define SN(x, y) (nzf((x) + (y) / 2 + 300, (y) * 2 - (x) / 3) + (nzf((x) * 2 + (y), (y) * 5 - (x)) >> 1) + (nzf((x) / 2, (y) / 2 + 200) >> 1))
        const int a = SN(x, y), rel = (a - SN(x - o, y - o)) * (S == 1 ? 5 : 8) / 8, w = nzf(x / 2 + 700, y / 2 + 90); int t = 5 + (rel > 330 ? 2 : rel > 120 ? 1 : rel < -330 ? -2 : rel < -120 ? -1 : 0);
        #undef SN
        if (k != ROUGH) { const int l = nzf(x / 2 + 40, y / 2 + 500) + (nzf(x + 90, y + 30) >> 2), c = abs((l % 1500) - 750), wide = (nzf(x / 3 + 20, y / 3 + 800) - 2100) / 26; if (wide > 0 && c < wide + 24) return c < wide ? b + 9 : rel > 0 ? b + 7 : b + 10; }
        if (w + di * 24 > 2900) return b + (rel > 150 ? 10 : 8); if ((h & 127) == 3) return b + 11; return b + t; }
    return -1;
}
