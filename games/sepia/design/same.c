/* prints a sum of who sees what: every level, long random swims, every cell each turn, with each rule switched off in turn. Built with and without -DQUICK (the level search's
   quicker test for being seen) the two must print the same:   same levels.txt */
#include "solve.h"
int main(int c, char **v) { FILE *f = fopen(v[1], "r"); char ln[256], skin = '.', rows[GH][64]; int nr = 0, num = 0; uint64_t sum = 0; long asked = 0, yes = 0; uint32_t R = 7; if (!f) return 1;
    while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\r\n")] = 0; if (!strncmp(ln, "name ", 5)) nr = 0; else if (!strncmp(ln, "skin ", 5)) skin = ln[5]; else if (isrow(ln) && nr < GH) { strcpy(rows[nr++], ln); if (nr < GH) continue; num++; Level l; if (!parse(&l, rows, skin)) return 2;
        for (int w = -1; w < 20; w++) { g_without = 0; State s; Did d; rules_start(&l, &s); for (int k = 0; k < 1500; k++) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; State t = s; g_without = w < 0 ? 0 : 1u << w; int q = rules_step(&l, &t, R % A_N, &d); if (q == R_OK) s = t; else if (q == R_WIN) rules_start(&l, &s); sum = sum * 1000003 + q; for (int i = 0; i < NC; i++) { int y = rules_seer(&l, &s, i) >= 0; asked++; yes += y; sum = sum * 31 + y; } } } } }
    printf("%d levels, asked %ld, seen %ld, sum %016llx\n", num, asked, yes, (unsigned long long)sum); return 0; }
