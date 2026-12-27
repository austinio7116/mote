/* Plays every sound of src/sounds.inc through the engine's mixer into <out>/<n>.raw (22050 Hz, 16 bit) and prints how loud each is; then a long random storm of them all, to try the mixer.
 * gcc -w -g -fsanitize=address,undefined -DMOTE_HOST=1 -Iengine/{core,math,render,assets,input,physics,audio} -Isdk -Igames/ironstride/src games/ironstride/design/sound_check.c engine/audio/mote_audio.c -lm */
#include <stdio.h>
#include <math.h>
#include "mote_audio.h"
#include "iron.h"
static MoteApi api; static MoteApi *mote = &api;
Mech g_mech[MAXMECH]; uint32_t rnd(void) { static uint32_t r = 7; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
#include "sounds.inc"
static int16_t b[22050 * 5];
int main(int c, char **v) {
    api.audio_set_stream = (void *)mote_audio_set_stream; syn_start();
    for (int i = 0; i < SX_N; i++) { mote_audio_init(); mote_audio_set_stream(clip_fill); memset(s_v, 0, sizeof s_v); s_pop = 0; s_duck = 1; for (int k = 0; k < SX_N; k++) s_since[k][0] = s_since[k][1] = 9; sfx(i, i == SX_CLICK || i == SX_LOCK ? .5f : .8f); int n = 0, last = 0, pk = 0; double e = 0; for (; n + 735 < 22050 * 4; n += 735) { mote_audio_render(b + n, 735); sfx_tick(735 / 22050.f); } for (int j = 0; j < n; j++) { int a = abs(b[j]); if (a > 90) last = j; if (a > pk) pk = a; e += (double)b[j] * b[j]; }
        printf("%2d %.2fs peak %.2f rms %.3f\n", i, last / 22050.f, pk / 32768.f, sqrt(e / (last + 1)) / 32768); char p[300]; snprintf(p, 300, "%s/%02d.raw", v[1], i); FILE *f = fopen(p, "wb"); fwrite(b, 2, last + 1, f); fclose(f); }
    long at = 0, over = 0, jump = 0; int was = 0; double e = 0; for (int f = 0; f < 30 * 300; f++) { for (int k = rnd() % 4; k; k--) { Vec3 p = v3((float)(rnd() % 600), 0, 0); sfx_at2(rnd() % SX_N, p, .3f + (rnd() & 255) / 255.f, (float)(rnd() % 8) - 4); } if (rnd() % 20 == 0) sfx_hush(rnd() % SX_N); mote_audio_render(b, 735); sfx_tick(735 / 22050.f); for (int j = 0; j < 735; j++, at++) { over += abs(b[j]) >= 31999; jump += abs(b[j] - was) > 24000; was = b[j]; e += (double)b[j] * b[j]; } }
    printf("storm of %.0f s: rms %.3f, at the limit %.4f%%, jumps %ld\n", at / 22050.f, sqrt(e / at) / 32768, 100.0 * over / at, jump); return 0;
}
