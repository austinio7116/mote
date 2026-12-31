#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#define HOT
#define PACK_ENCODE
#include "../src/pack.inc"
static PackRoom R;
/* streams: n, w, bits, kind for each; all in one coded run */
int pk_enc(uint8_t *b, const int *q, int ns, uint8_t *out) { PackIO io = { 0, 0, 0xFFFFFFFFu, 0, 0x7FFFFFFF, out }; pack_room(&R); for (int i = 0; i < ns; i++, q += 4) { pack_run(&io, &R, b, q[0], q[1], q[2], q[3], true); b += q[0]; } for (int i = 0; i < 4; i++) { *io.out++ = (uint8_t)(io.lo >> 24); io.lo <<= 8; } return (int)(io.out - out); }
void pk_dec(const uint8_t *in, const int *q, int ns, uint8_t *b) { PackIO io = { in, 0, 0xFFFFFFFFu, 0, 0x7FFFFFFF, 0 }; for (int i = 0; i < 4; i++) io.x = io.x << 8 | *io.in++; pack_room(&R); for (int i = 0; i < ns; i++, q += 4) { pack_run(&io, &R, b, q[0], q[1], q[2], q[3], false); b += q[0]; } }

static MeshRoom M;
int mesh_dec(const uint8_t *b, const int *len, int nf0, int nf1, FigPlace *P, FigCorner *C, uint16_t *F, int *left) { for (int i = 0; i < MS_N; i++) { M.s[i] = b; b += len[i]; } const uint8_t *e[MS_N]; for (int i = 0; i < MS_N; i++) e[i] = M.s[i] + len[i]; mesh_unpack(&M, nf0, nf1, P, C, F); *left = 0; for (int i = 0; i < MS_N; i++) *left += (int)(e[i] - M.s[i]); return M.np << 16 | M.nc; }
int mesh_room(void) { return (int)sizeof(MeshRoom); } int pack_size(void) { return (int)sizeof(PackRoom); }
