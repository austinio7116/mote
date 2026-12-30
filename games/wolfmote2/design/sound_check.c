/* Every sound of the game into one WAV file each, and its numbers: gcc ... design/sound_check.c -o /tmp/sc && /tmp/sc OUTDIR */
#include <stdio.h>
#include "../src/game.c"
static int nostream_; static void setst(int (*f)(int16_t *, int)) { (void)f; } static MoteApi api_;
static void rec_(const MoteSound *s, float g) { (void)s; (void)g; }      /* the recorded fire goes through the engine, not through here */
static void render(const char *dir, const char *name, float secs) {
    static int16_t b[22050 * 4]; int n = (int)(secs * 22050), hit_ = 0, peak = 0, last = 0; double e = 0; for (int i = 0; i < SYN; i++) s_syn[i].on = 0;
    for (int o = 0; o < n; o += 735) { sound_tick(1 / 30.f); syn_fill(b + o, n - o > 735 ? 735 : n - o); } for (int i = 0; i < n; i++) { int v = abs(b[i]); if (v > peak) peak = v; if (v > 32000) hit_++; if (v > 300) last = i; } int m = last ? last : 1; double z = 0; for (int i = 1; i < m; i++) { e += (double)b[i] * b[i]; double d = b[i] - b[i - 1]; z += d * d; }
    char p[256]; snprintf(p, sizeof p, "%s/%s.wav", dir, name); FILE *f = fopen(p, "wb"); int d = n * 2, r = d + 36, k = 16, sr = 22050, br = 44100; short one = 1, two = 2, bits = 16; fwrite("RIFF", 1, 4, f); fwrite(&r, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&k, 4, 1, f); fwrite(&one, 2, 1, f); fwrite(&one, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&two, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&d, 4, 1, f); fwrite(b, 2, n, f); fclose(f);
    printf("%-16s peak %5d  loud %5.0f  length %.2f s  centre %4.0f Hz  clipped %d\n", name, peak, sqrt(e / m), last / 22050., sqrt(z / (e + 1)) * 22050 / 6.2832, hit_);
}
int main(int c, char **v) {
    api_.audio_set_stream = setst; mote = &api_; syn_start(); mote_rand_seed(7); char nm[40];
    static const char *const sn[S_N] = { "pistol", "machinegun", "shotgun", "doubleshot", "cannon", "plasma", "flamer", "knife", "enemyshot", "hit", "death", "bigdeath", "hurt", "alert", "door", "secret", "boom", "step", "wallhit", "break", "pickup", "heal", "treasure", "key", "newgun", "locked", "move", "start", "cleared" };
    api_.audio_play = (void *)rec_; api_.audio_play_sfx = (void *)rec_; for (int i = 0; i < S_N; i++) { play(i, i == S_STEP ? .34f : .8f); render(v[1], sn[i], i == S_SECRET ? 3 : 2); }
    /* the loudest a fight gets: gun, enemies, hits and an explosion together */
    play(S_AUTO, .8f); play(S_ENEMY, .6f); play(S_HIT, .7f); play(S_BOOM, 1); play(S_HURT, .8f); render(v[1], "all_at_once", 2.5f);
}
