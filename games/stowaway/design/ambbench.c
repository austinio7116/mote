/* Plays the background sounds (src/amb.inc) into a file, without the game: ambbench OUT.raw P3 W20 ...
 *   Pn place, Vn loudness 0-255, Mn mix (0 all, 1 chords, 2 the place), Wn wait n seconds, Dn the same but not written, Nn one of the game's sounds (sfx number), Rn seed, Bn samples asked for at a time
 *   build: design/ambbench.sh OUT */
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
static const MoteGameVtbl *mote_game_vtbl(void) { return 0; }
int main(int n, char **a) {
    sines(); s_air.rng = 7; s_air.at = 255; FILE *f = fopen(a[1], "wb"); static int16_t b[4096]; int bl = 512;
    for (int i = 2; i < n; i++) { float v = atof(a[i] + 1); switch (a[i][0]) { case 'P': s_ambwant = (int)v; break; case 'V': s_ambvol = (int)v; break; case 'M': s_ambmix = (int)v; break; case 'B': bl = (int)v; break; case 'R': s_air.rng = (uint32_t)v * 7919 + 1; break; case 'N': sfx((int)v, 1); break;
        case 'W': case 'D': for (int left = (int)(v * 22050); left > 0; left -= bl) { int c = left < bl ? left : bl; syn_fill(b, c); if (a[i][0] == 'W') fwrite(b, 2, c, f); s_time += c / 22050.f; sfx_tick(c / 22050.f); } } }
    fclose(f); return 0;
}
