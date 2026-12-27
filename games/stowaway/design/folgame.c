/* The sounds exactly as the game makes them (src/sounds.inc): folgame OUT.raw cmd ...   Sid,volume a sound; Pn place; Vn background loudness; Wn write n seconds; Rn seed */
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
static float s_time = 1;
#include "sounds.inc"
static const MoteGameVtbl *mote_game_vtbl(void) { return 0; }
static void *al(size_t n) { return malloc(n); }
int main(int n, char **a) {
    static MoteApi m; memcpy(&m, &(MoteApi){ .alloc = (void *)al }, sizeof m); mote = &m; sines(); s_air.rng = 7; s_air.at = 255; s_ambvol = 0; sound_start(); FILE *f = fopen(a[1], "wb");
    for (int i = 2; i < n; i++) { char c = a[i][0]; float v = atof(a[i] + 1); if (c == 'P') s_ambwant = (int)v; else if (c == 'V') s_ambvol = (int)v; else if (c == 'R') s_frng = (uint32_t)v * 104729 + 3; else if (c == 'S') { int id; float g = 1; sscanf(a[i] + 1, "%d,%f", &id, &g); sfx(id, g); } else for (int left = (int)(v * 22050); left > 0; left -= 367) { int16_t b[367]; sfx_tick(367 / 22050.f); sound_fill(b, 367); fwrite(b, 2, 367, f); s_time += 367 / 22050.f; } }
    fclose(f); return 0;
}
