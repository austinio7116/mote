/* sky L > the sky all round as far as it is drawn, 480 x 128 at SS: a pixel is 1/76 of a radian across and of the tangent of the height; the planet stands in the middle */
#define PARTS
#include "ring.c"
int main(int c, char **a) { L = atoi(a[1]); setup(); const int S = 4; const V P = norm(PC); const float at = atan2f(P.x, P.z); float *o = calloc(480 * 128 * S * S * 4, 4);
#pragma omp parallel for
    for (int y = 0; y < 128 * S; y++) for (int x = 0; x < 480 * S; x++) { float u = ((x + .5f) / S - 240) / 76 * (6.2831853f / (480 / 76.f)) + at, w = (62 - (y + .5f) / S) / 76; V s = sky(norm(v(sinf(u), w, cosf(u)))); float *q = o + (y * 480 * S + x) * 4; q[0] = s.x; q[1] = s.y; q[2] = s.z; q[3] = 1; } fwrite(o, 16, 480 * 128 * S * S, stdout); }
