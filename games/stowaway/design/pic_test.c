/* every dot of the ten backdrops, unpacked whole and in slices of every size, against the pictures they were made from; and a damaged file, which must not write outside its picture */
#define _GNU_SOURCE
#include <stdio.h>
#include "../src/game.c"
#define back0_pal old0_pal
#include "../src/back0.h"
#undef back0_pal
#define back1_pal old1_pal
#include "../src/back1.h"
#undef back1_pal
#define back2_pal old2_pal
#include "../src/back2.h"
#undef back2_pal
#define back3_pal old3_pal
#include "../src/back3.h"
#undef back3_pal
#define back4_pal old4_pal
#include "../src/back4.h"
#undef back4_pal
#define back5_pal old5_pal
#include "../src/back5.h"
#undef back5_pal
#define back6_pal old6_pal
#include "../src/back6.h"
#undef back6_pal
#define back7_pal old7_pal
#include "../src/back7.h"
#undef back7_pal
#define back8_pal old8_pal
#include "../src/back8.h"
#undef back8_pal
#define back9_pal old9_pal
#include "../src/back9.h"
#undef back9_pal
static uint64_t now; static int step; static uint64_t tick(void) { return now += step; }
int main(void) {
    static MoteApi a; mote = &a; a.micros = tick; const uint8_t *WAS[10] = { back0_idx, back1_idx, back2_idx, back3_idx, back4_idx, back5_idx, back6_idx, back7_idx, back8_idx, back9_idx }; int bad = 0; bad += memcmp(back0_pal, old0_pal, sizeof old0_pal) + memcmp(back1_pal, old1_pal, sizeof old1_pal) + memcmp(back2_pal, old2_pal, sizeof old2_pal) + memcmp(back3_pal, old3_pal, sizeof old3_pal) + memcmp(back4_pal, old4_pal, sizeof old4_pal) + memcmp(back5_pal, old5_pal, sizeof old5_pal) + memcmp(back6_pal, old6_pal, sizeof old6_pal) + memcmp(back7_pal, old7_pal, sizeof old7_pal) + memcmp(back8_pal, old8_pal, sizeof old8_pal) + memcmp(back9_pal, old9_pal, sizeof old9_pal); s_prob = malloc(PROBS * 2); static uint8_t buf[PIC_N + 128];
    for (int pass = 0; pass < 4; pass++) for (int k = 0; k < 10; k++) { memset(buf, 0xA5, sizeof buf); z_begin(PIC_DATA + PIC_AT[k], buf + 64); int n = 1; step = 1; while (!z_go((uint32_t)now + (pass == 1 ? 1 : pass == 2 ? 7 : 60), pass == 0)) n++; int d = 0; for (int i = 0; i < PIC_N; i++) d += buf[64 + i] != WAS[k][i]; for (int i = 0; i < 64; i++) d += buf[i] != 0xA5 || buf[64 + PIC_N + i] != 0xA5; bad += d; if (pass) printf("%d in %d pieces: %d wrong; ", k, n, d); else printf("%d whole: %d wrong, read %d of %d; ", k, d, (int)(s_job.in - PIC_DATA - PIC_AT[k]), PIC_AT[k + 1] - PIC_AT[k]); if (k == 9) puts(""); }
    static uint8_t z[60000]; srand(1); for (int q = 0; q < 3000; q++) { for (int i = 0; i < 60000; i++) z[i] = rand() >> 7; memset(buf, 0xA5, sizeof buf); z_begin(z, buf + 64); z_go(0, 1); for (int i = 0; i < 64; i++) bad += buf[i] != 0xA5 || buf[64 + PIC_N + i] != 0xA5; }
    printf("%d wrong in all\n", bad); return bad != 0;
}
