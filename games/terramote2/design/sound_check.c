/* Every sound of the game as a WAV file, and its numbers.
 * gcc -O2 -DMOTE_HOST=1 -I sdk -I engine/math -I engine/render -I engine/assets -I engine/physics -I engine/core -I engine/input -I engine/audio -I games/terramote2/src games/terramote2/design/sound_check.c -lm -o /tmp/sc && /tmp/sc OUTDIR */
#include <stdio.h>
#include <stdlib.h>
#include "../src/audio.c"
Player g_pl;
const MoteApi *g_mote;
static void stream(int (*f)(int16_t *, int)) { (void)f; }
static int none(const char *k, void *d, int n) { (void)k; (void)d; (void)n; return 0; }
int main(int c, char **v) {
    static MoteApi api; api.audio_set_stream = stream; api.kv_load = none; mote = &api; audio_init();
    static const char *nm[SFX_COUNT] = { [SFX_DIG]="dig", [SFX_DIG_STONE]="dig_stone", [SFX_PLACE]="place", [SFX_CHOP]="chop", [SFX_SWING]="swing", [SFX_HURT]="hurt", [SFX_KILL]="kill", [SFX_JUMP]="jump",
        [SFX_COIN]="coin", [SFX_CRAFT]="craft", [SFX_EAT]="eat", [SFX_SHOOT]="shoot", [SFX_SPLASH]="splash", [SFX_ROAR]="roar", [SFX_DOOR]="door", [SFX_TICK]="tick" };
    for (int s = 0; s < SFX_COUNT; s++) {
        static int16_t b[33075]; int n = 33075, peak = 0, last = 0; double e = 0, z = 0;
        audio_sfx(s, 1); for (int o = 0; o < n; o += 256) sound_fill(b + o, n - o < 256 ? n - o : 256);
        for (int i = 0; i < n; i++) { int a = abs(b[i]); if (a > peak) peak = a; if (a > 200) last = i; }
        for (int i = 1; i <= last; i++) { e += (double)b[i] * b[i]; double d = b[i] - b[i - 1]; z += d * d; }
        printf("%-10s peak %5d  loudness %5.0f  length %.2f s  centre %4.0f Hz  first %d end %d\n", nm[s], peak, sqrt(e / (last + 1)), last / 22050., sqrt(z / (e + 1)) * 22050 / 6.2832, b[0], b[n - 1]);
        if (c > 1) { char p[256]; snprintf(p, sizeof p, "%s/%s.wav", v[1], nm[s]); FILE *f = fopen(p, "wb"); int d = n * 2, r = d + 36, k = 16, sr = 22050, br = 44100; short o1 = 1, t = 2, q = 16;
            fwrite("RIFF",1,4,f); fwrite(&r,4,1,f); fwrite("WAVEfmt ",1,8,f); fwrite(&k,4,1,f); fwrite(&o1,2,1,f); fwrite(&o1,2,1,f); fwrite(&sr,4,1,f); fwrite(&br,4,1,f); fwrite(&t,2,1,f); fwrite(&q,2,1,f); fwrite("data",1,4,f); fwrite(&d,4,1,f); fwrite(b,2,n,f); fclose(f); }
    }
    return 0;
}
