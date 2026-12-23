/* how much thinking is in a level: hard levels.txt [n]. Swimming is free; see logic() in solve.h for what counts.
   real: deeds with one long push counted once
   deeds: the fewest changes that get you home | tried: how many different situations can be made with fewer | timed: moves that a turn later would have been seen */
#include "solve.h"
int main(int c, char **v) { FILE *f = fopen(v[1], "r"); int only = c > 2 ? atoi(v[2]) : 0, num = 0, nr = 0, nof = 0; char ln[256], name[64] = "", skin = '.', rows[GH][64]; if (!f) return 1;
    while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\r\n")] = 0; if (!strncmp(ln, "name ", 5)) { strncpy(name, ln + 5, 63); nr = nof = 0; } else if (!strncmp(ln, "skin ", 5)) skin = ln[5]; else if (!strncmp(ln, "noflash", 7)) nof = 1; else if (isrow(ln) && nr < GH) { strcpy(rows[nr++], ln); if (nr < GH) continue; num++; if (only && num != only) continue; Level l; if (!parse(&l, rows, skin)) return 2; l.noflash = nof;
        for (int p = 0; p < 2; p++) { Logic g; logic(&l, &g, p, CAP); printf("%d|%s|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s\n", num, name, p ? "pearl" : "home", g.deeds, g.steps, g.coats, g.turns, g.pushes, g.dyes, g.inks, g.waits, g.timed, g.kinds, g.tried, g.real, g.over ? "over" : ""); } } } return 0; }
