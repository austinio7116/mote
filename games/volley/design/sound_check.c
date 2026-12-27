/* Plays Volley's sounds through the game's mixer: first a rally on each kind of ground, as it would be heard, into <out>/rally<n>.raw (22050 Hz, 16 bit), with how loud each stroke
 * and bounce is; then every other sound into <out>/<n>.raw.
 * gcc -w -DMOTE_HOST=1 -Iengine/{core,math,render,assets,input,physics,audio} -Isdk -Igames/volley/src games/volley/design/sound_check.c engine/audio/mote_audio.c -lm */
#include <stdio.h>
#include <math.h>
#include "mote_audio.h"
#include "mote_api.h"
static float s_time; static MoteApi api; static MoteApi *mote = &api; static float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
#include "sounds.inc"
static int16_t b[22050 * 40]; static int n;
static void run(float s) { int pk = 0, was = n; for (float t = 0; t < s; t += 735 / 22050.f) { mote_audio_render(b + n, 735); sfx_tick(735 / 22050.f); n += 735; } }
static void loud(const char *w, int from, int len) { int pk = 0, clip = 0; double e = 0; for (int j = from; j < from + len; j++) { int a = abs(b[j]); if (a > pk) pk = a; clip += a >= 32760; e += (double)b[j] * b[j]; } printf("%s %.2f/%.3f%s  ", w, pk / 32768.f, sqrt(e / len) / 32768, clip > 2 ? " CLIPPED" : ""); }
static void put(const char *d, const char *name) { char p[300]; snprintf(p, 300, "%s/%s.raw", d, name); FILE *f = fopen(p, "wb"); fwrite(b, 2, n, f); fclose(f); }
int main(int c, char **v) {
    api.audio_play_sfx = mote_audio_play_sfx; api.audio_set_stream = (void *)mote_audio_set_stream; mote_audio_init(); sound_start();
    static const int SH[8] = { 1, 2, 1, 2, 3, 1, 2, 1 }; static const char *SN[] = { "", "flat", "spin", "slice", "lob" }, *G[] = { "hard", "clay", "grass", "hall" };
    for (int s = 0; s < 4; s++) { n = 0; printf("\n%s (peak/average over 0.1 s): ", G[s]); run(.4f); sfx_ground(s, .42f); run(.55f); sfx_ground(s, .42f); run(1.0f); int a = n; sfx_hit(1, 40, .9f, 1, 0); run(.1f); loud("serve", a, 2205); run(.45f); sfx_ground(s, .7f); run(.45f);
        for (int i = 0; i < 8; i++) { int far = !(i & 1); a = n; sfx_hit(SH[i], 22 + i * 1.5f, i == 5 ? .97f : .85f, 0, far); run(.1f); loud(SN[SH[i]], a, 2205); run(.75f); a = n; sfx_ground(s, far ? 1 : .7f); run(.1f); loud("bounce", a, 2205); run(.36f); }
        if (s & 1) { a = n; ohh(1); run(2.4f); loud("ohh", a, 22050); } a = n; applaud(s == 3 ? 1.5f : .5f + s * .3f); run(s == 3 ? 4 : 2.6f); loud("applause", a, 22050); char q[20]; sprintf(q, "rally%d", s); put(v[1], q); }
    printf("\n"); for (int i = 0; i < NSND; i++) { n = 0; for (int z = 0; z < SYN; z++) s_syn[z].on = 0; sfx(i, .8f); run(2.5f); printf("%2d ", i); loud("", 0, 11025); char q[20]; sprintf(q, "%02d", i); put(v[1], q); if (i % 6 == 5) printf("\n"); }
    return 0;
}
