/* Plays every sound of src/sounds.inc through the engine's mixer into <out>/<n>.raw (22050 Hz, 16 bit), and prints how loud each is.
 * gcc -w -DMOTE_HOST=1 -Iengine/{core,math,render,assets,input,physics,audio} -Isdk -Igames/leviathan/src games/leviathan/design/sound_check.c engine/audio/mote_audio.c -lm */
#include <stdio.h>
#include <math.h>
#include "mote_audio.h"
#include "mote_api.h"
static float s_time; static MoteApi api; static MoteApi *mote = &api;
#include "sounds.inc"
int main(int c, char **v) {
    api.audio_play_sfx = mote_audio_play_sfx; api.audio_set_stream = (void *)mote_audio_set_stream; syn_start(); static int16_t b[22050 * 5];
    for (int i = 0; i < NSND; i++) { mote_audio_init(); for (int z = 0; z < SYN; z++) s_syn[z].on = 0; mote_audio_set_stream(syn_fill); s_time += 1; sfx(i, .8f); int n = 0, last = 0, pk = 0, clip = 0; double e = 0; for (; n + 735 < 22050 * 4; n += 735) { mote_audio_render(b + n, 735); sfx_tick(735 / 22050.f); s_time += 735 / 22050.f; } for (int j = 0; j < n; j++) { int a = abs(b[j]); if (a > 90) last = j; if (a > pk) pk = a; clip += a >= 32760; } for (int j = 0; j < last; j++) e += (double)b[j] * b[j];
        printf("%2d %.2fs peak %.2f rms %.3f clip %d | ", i, last / 22050.f, pk / 32768.f, sqrt(e / (last + 1)) / 32768, clip); char p[300]; snprintf(p, 300, "%s/%02d.raw", v[1], i); FILE *f = fopen(p, "wb"); fwrite(b, 2, last + 1, f); fclose(f); }
    return 0;
}
