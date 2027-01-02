/* Packs pictures for src/unpack.inc.  Reads: how many, then for each: group, dots in a line, dots, the dots.  Writes for each group 514 bytes of odds, then for each picture its length and bytes.   gcc -O2 pack.c -o pack */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define PACKTOOL
#include "../../src/unpack.inc"
typedef struct { int g, st, n; uint8_t *p, *o; int len; } Pic; static uint16_t P[512]; static int R, B; static double cost; static long hit[512][2]; static uint8_t *out; static uint64_t low; static uint32_t rng; static uint8_t cache; static int64_t csz; static int pos, real;
static void shift(void) { if ((uint32_t)low < 0xff000000u || (low >> 32)) { do { if (pos >= 0) out[pos] = (uint8_t)(cache + (low >> 32)); pos++; cache = 0xff; } while (--csz); cache = (uint8_t)(low >> 24); } csz++; low = (uint32_t)low << 8 & 0xffffffffu; }
static void ask(int i, int yes) { uint32_t v = P[i], m; cost -= log2((yes ? v : 4096 - v) / 4096.); hit[i][!yes]++; if (real) { m = (rng >> 12) * v; if (yes) rng = m; else { low += m; rng -= m; } if (rng < 1u << 24) { rng <<= 8; shift(); } } P[i] = yes ? v + ((4096 - v) >> R) : v - (v >> R); }
static void walk(const uint8_t *d, int n, int st) { static const uint8_t none[256]; const uint8_t *l1 = none, *l2 = none, *end = d + n;
    for (; d < end; d += st) { int a = 0, e = 0, x = 0, b = l1[0], w = st < end - d ? st : end - d; for (int y = 0; y < w; y++) { int f = l2[y], g = y + 1 < st ? l1[y + 1] : 0, v = d[y], t = ((a == b) | (b == x) << 1 | (b == g) << 2 | (a == e) << 3 | (b == f) << 4 | (a == x) << 5) * 4;
        ask(t, v == a); if (v != a) { int k = 0; if (b != a) { ask(t + 1, v == b); k = v == b; } if (!k && x != a && x != b) { ask(t + 2, v == x); k = v == x; } if (!k && g != a && g != b && g != x) { ask(t + 3, v == g); k = v == g; } if (!k) { int c = 1; for (int i = B - 1; i >= 0; i--) { ask(256 + c, v >> i & 1); c = c * 2 + (v >> i & 1); } } }
        e = a; a = v; x = b; b = g; } l2 = l1; l1 = d; } }
static void start(const Od *o) { R = o->rate; B = o->bits; for (int i = 0; i < 512; i++) P[i] = o->p[i] << 4 | 8; }
int main(void) { int N, G = 0; if (fread(&N, 4, 1, stdin) != 1) return 1; Pic *q = calloc(N, sizeof *q); for (int i = 0; i < N; i++) { if (fread(&q[i], 4, 3, stdin) != 3) return 1; q[i].p = malloc(q[i].n); if (fread(q[i].p, 1, q[i].n, stdin) != q[i].n) return 1; if (q[i].g >= G) G = q[i].g + 1; }
    static Od od[64]; for (int g = 0; g < G; g++) { int mx = 0; for (int i = 0; i < N; i++) if (q[i].g == g) for (int j = 0; j < q[i].n; j++) if (q[i].p[j] > mx) mx = q[i].p[j]; int bits = 1; while (mx >> bits) bits++; double best = 1e30; Od o = { 4, bits }; memset(o.p, 128, 512);
        for (int r = 4; r < 8; r++) { o.rate = r; for (int t = 0; t < 6; t++) {      /* the odds a picture should start from: where they are on average, found by going over all again and again */
                double sum = 0; static double av[512][2]; memset(av, 0, sizeof av); for (int i = 0; i < N; i++) if (q[i].g == g) { memset(hit, 0, sizeof hit); cost = 0; start(&o); walk(q[i].p, q[i].n, q[i].st); sum += ceil(cost / 8) + 4; for (int k = 0; k < 512; k++) { double z = hit[k][0] + hit[k][1], w = z > 60 ? 60 / z : 1; av[k][0] += hit[k][0] * w; av[k][1] += hit[k][1] * w; } }
                if (sum < best) { best = sum; od[g] = o; } for (int k = 0; k < 512; k++) { int v = (int)(256 * (av[k][0] + .4) / (av[k][0] + av[k][1] + .8)); o.p[k] = v < 2 ? 2 : v > 253 ? 253 : v; } } } }
    long all = 0, raw = 0; for (int i = 0; i < N; i++) { q[i].o = out = calloc(1, q[i].n * 2 + 64); low = 0; rng = 0xffffffffu; cache = 0; csz = 1; pos = -1; real = 1; start(&od[q[i].g]); walk(q[i].p, q[i].n, q[i].st); for (int k = 0; k < 5; k++) shift(); real = 0; q[i].len = pos; memset(out + pos, 0xa5, 32);      /* what comes after the end must not matter */
        uint8_t *t = malloc(q[i].n); lz(t, q[i].o, q[i].n, q[i].st, &od[q[i].g]); if (memcmp(t, q[i].p, q[i].n)) { fprintf(stderr, "picture %d does not open again\n", i); return 2; } free(t); all += q[i].len; raw += q[i].n; }
    for (int g = 0; g < G; g++) fwrite(&od[g], 1, 514, stdout); for (int i = 0; i < N; i++) { fwrite(&q[i].len, 4, 1, stdout); fwrite(q[i].o, 1, q[i].len, stdout); } fprintf(stderr, "%ld dots -> %ld bytes\n", raw, all); return 0; }
