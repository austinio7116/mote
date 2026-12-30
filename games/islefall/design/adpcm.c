/* The encoder for clips.h: looks ahead along the 48 best ways of coding instead of taking the nearest step at every sample; the player is unchanged. gcc -O2 -shared -fPIC */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static const int S[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int D[8] = {-1,-1,-1,-1,2,4,6,8};
#define B 48
typedef struct { double c; int p, ix, from; } N;
static int cmp(const void *a, const void *b) { double x = ((const N *)a)->c, y = ((const N *)b)->c; return x < y ? -1 : x > y; }
double encode(const double *x, int n, int ix0, uint8_t *code, double *out) {
    int *fr = malloc(sizeof(int) * n * B), *pv = malloc(sizeof(int) * n * B); N a[B], b[B * 16]; int na = 1; a[0] = (N){ 0, 0, ix0, 0 };
    for (int i = 0; i < n; i++) { int nb = 0; for (int k = 0; k < na; k++) for (int c = 0; c < 16; c++) { int s = S[a[k].ix], e = s >> 3; if (c & 4) e += s; if (c & 2) e += s >> 1; if (c & 1) e += s >> 2; int p = c & 8 ? a[k].p - e : a[k].p + e; p = p > 32767 ? 32767 : p < -32768 ? -32768 : p; int ix = a[k].ix + D[c & 7]; ix = ix < 0 ? 0 : ix > 88 ? 88 : ix; double d = x[i] - p; b[nb++] = (N){ a[k].c + d * d, p, ix, k << 4 | c }; }
        qsort(b, nb, sizeof *b, cmp); na = 0; for (int k = 0; k < nb && na < B; k++) { int same = 0; for (int j = 0; j < na && !same; j++) same = a[j].p == b[k].p && a[j].ix == b[k].ix; if (same) continue; a[na] = b[k]; fr[i * B + na] = b[k].from; pv[i * B + na] = b[k].p; na++; } }
    int k = 0; for (int i = n - 1; i >= 0; i--) { int f = fr[i * B + k]; out[i] = pv[i * B + k]; if (i & 1) code[i >> 1] = (uint8_t)((code[i >> 1] & 15) | (f & 15) << 4); else code[i >> 1] = (uint8_t)((code[i >> 1] & 240) | (f & 15)); k = f >> 4; }
    free(fr); free(pv); return a[0].c;
}
