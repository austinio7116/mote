/* Used to make the listening pages, before the chosen sounds went into the game: it needs src as it was at commit 210ae0c9. For the game as it is now, use folgame.c. */
/* The new sounds (src/foley.inc, design/recipes.txt) and the ones in the game now, over the background: folbench OUT.raw RECIPES GAINS cmd ...
 *   Bname / Cname a new sound, @x loudness of the next; Nn a sound of the game now; Pn place, Vn background loudness; Wn write n seconds, Dn run without writing; Rn seed; X no change from one to the next, Qn room of place n */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
MOTE_GAME_MODULE();
#define NOINL
#define HOT(n)
#define HOT_(n)
enum { WILD, FLOODED, FURNACE, CARGO, INFESTED, NTHEME, HULK = NTHEME, COMET, HOLE, NPLACE };
static float s_time;
#include "sounds.inc"
#include "foley.inc"
static const MoteGameVtbl *mote_game_vtbl(void) { return 0; }
static struct { char nm[16], v; int n; float g; Stk k[8]; } R[220]; static int nr;
static const float ROOM[12][3] = { { .74f, .6f, .22f }, { .84f, .4f, .36f }, { .78f, .5f, .28f }, { .89f, .4f, .42f }, { .76f, .62f, .26f }, { .88f, .55f, .38f }, { .86f, .22f, .36f }, { .92f, .6f, .46f }, { .8f, .5f, .2f }, { .84f, .55f, .3f }, { .6f, .7f, .12f }, { .8f, .55f, .28f } };
static void load(const char *p, const char *gp) { FILE *f = fopen(p, "r"); char b[900], nm[16] = ""; const char *M[] = { "hull", "thin", "glass", "wood", "stone", "skin", "bell", "warm" };
    while (fgets(b, 900, f)) { if (b[0] == '@') { sscanf(b + 1, "%15s", nm); continue; } if ((b[0] != 'B' && b[0] != 'C' && (b[0] < '1' || b[0] > '6')) || b[1] != ' ') continue; strcpy(R[nr].nm, nm); R[nr].v = b[0]; R[nr].g = 1; int n = 0; for (char *t = strtok(b + 2, ";"); t; t = strtok(0, ";")) { Stk k = { 0 }; char c, m[12] = ""; while (*t == ' ') t++; c = *t++;
            if (c == 'H') { k.kind = K_BODY; if (sscanf(t, "%f %f %11s %f %f", &k.at, &k.f0, m, &k.dec, &k.amp) != 5) exit(printf("bad %s %s\n", nm, t)); int i = 0; while (i < 8 && strcmp(M[i], m)) i++; if (i == 8) exit(printf("bad %s\n", m)); k.mat = i; } else if (c == 'N') { k.kind = K_AIR; if (sscanf(t, "%f %f %f %f %f %f %f %f", &k.at, &k.f0, &k.f1, &k.q, &k.atk, &k.dec, &k.amp, &k.grain) < 7) exit(printf("bad %s %s\n", nm, t)); } else if (c == 'G') { k.kind = K_GLIDE; k.atk = .002f; if (sscanf(t, "%f %f %f %f %f %f", &k.at, &k.f0, &k.f1, &k.dec, &k.amp, &k.q) < 5) exit(printf("bad %s %s\n", nm, t)); if (k.dec > .19f) k.atk = .012f; } else if (c == 'V') { k.kind = K_VOICE; if (sscanf(t, "%f %f %f %11s %f %f %f %f", &k.at, &k.f0, &k.f1, m, &k.atk, &k.dec, &k.amp, &k.q) < 7) exit(printf("bad %s %s\n", nm, t)); k.mat = m[0] == 'a' ? 0 : m[0] == 'o' ? 1 : 2; } else if (c == 'P') { k.kind = K_DROPS; if (sscanf(t, "%f %f %f %f %f %f %f", &k.at, &k.f0, &k.f1, &k.grain, &k.atk, &k.dec, &k.amp) != 7) exit(printf("bad %s %s\n", nm, t)); } else if (c == 'Y') { k.kind = K_BEAST; if (sscanf(t, "%f %f %f %11s %f %f %f %f %f", &k.at, &k.f0, &k.f1, m, &k.atk, &k.dec, &k.amp, &k.grain, &k.q) != 9) exit(printf("bad %s %s\n", nm, t)); k.mat = m[0] == 'r' ? B_ROAR : m[0] == 'g' ? B_GROWL : m[0] == 'c' ? B_CREAK : B_HISS; } else exit(printf("bad %s %c\n", nm, c));
            R[nr].k[n++] = k; } R[nr++].n = n; } fclose(f); f = fopen(gp, "r"); char v; float g; if (f) { while (fscanf(f, "%15s %c %f", nm, &v, &g) == 3) for (int i = 0; i < nr; i++) if (R[i].v == v && !strcmp(R[i].nm, nm)) R[i].g = g; fclose(f); } }
int main(int n, char **a) {
    sines(); s_air.rng = 7; s_air.at = 255; load(a[2], a[3]); FILE *f = fopen(a[1], "wb"); float vary = 1, loud = 1; s_ambvol = 0; int most = 0;
    for (int i = 4; i < n; i++) { float v = atof(a[i] + 1); char c = a[i][0]; if (c == '@') loud = v; else if (c == 'X') vary = 0; else if (c == 'P') { s_ambwant = (int)v; fol_room(ROOM[(int)v][0], ROOM[(int)v][1], ROOM[(int)v][2]); } else if (c == 'Q') { fol_room(ROOM[(int)v][0], ROOM[(int)v][1], ROOM[(int)v][2]); } else if (c == 'V') s_ambvol = (int)v; else if (c == 'R') { s_air.rng = (uint32_t)v * 7919 + 1; s_frng = (uint32_t)v * 104729 + 3; } else if (c == 'N') { sfx((int)v, loud); loud = 1; } else if (c == 'B' || c == 'C' || (c >= '1' && c <= '6')) { int j = 0; while (j < nr && (R[j].v != c || strcmp(R[j].nm, a[i] + 1))) j++; if (j == nr) return printf("no %s\n", a[i]); fol_begin(R[j].k, R[j].n, R[j].g * loud, vary * (c == 'C' ? .004f : .06f)); loud = 1; } else for (int left = (int)(v * 22050); left > 0; left -= 32) { int16_t b[32]; float o[32] = { 0 }; syn_fill(b, 32); fol_fill(o); int m = 0; for (int q = 0; q < FOLS; q++) m += s_fol[q].on; if (m > most) most = m; for (int q = 0; q < 32; q++) { float x = b[q] + o[q] * 16000; float y = fabsf(x); if (y > 22000) { y = 22000 + (y - 22000) / 3; if (y > 32000) y = 32000; x = x < 0 ? -y : y; } b[q] = (int16_t)x; } if (c == 'W') fwrite(b, 2, 32, f); s_time += 32 / 22050.f; sfx_tick(32 / 22050.f); } }
    fclose(f); fprintf(stderr, "%d", most); return 0;
}
