/* Unpacking, without loss. Every number is guessed bit by bit from what stands beside it (left, above, further back, same column); seven guesses are weighed
 * against one another and the weights learn on the way. The same code packs on the desk (PACK_ENCODE). Whole numbers only: the same on every machine.
 * A stream: symbols of `bits` bits in rows of `w`; kind 0 a picture, 1 a table (the column matters). */
#define PK_N 7      /* guesses from beside; one more says what followed the last time the same symbols came by */
#define PK_M 1024
#define PK_BITS 13
typedef struct { uint16_t t[PK_N][1 << PK_BITS]; int32_t wt[256][PK_N + 1]; uint16_t mt[32]; int32_t last[PK_M]; int16_t st[4096], sq[4096]; int32_t rate[16]; int i, mp, ml; bool on; } PackRoom;      /* working room, only while unpacking */
typedef struct { const uint8_t *in; uint32_t lo, hi, x; int left;      /* bits it may still do now */
#ifdef PACK_ENCODE
    uint8_t *out;
#endif
} PackIO;
static int pk_squash(int d) { static const int16_t T[33] = { 1, 2, 3, 6, 10, 16, 27, 45, 73, 120, 194, 310, 488, 747, 1101, 1546, 2047, 2549, 2994, 3348, 3607, 3785, 3901, 3975, 4022, 4050, 4068, 4079, 4085, 4089, 4092, 4093, 4094 }; if (d > 2047) return 4095; if (d < -2047) return 1; const int w = d & 127, i = (d >> 7) + 16; return (T[i] * (128 - w) + T[i + 1] * w + 64) >> 7; }
static void pack_room(PackRoom *R) {
    R->on = false;
    for (int i = 0; i < 4096; i++) { const int v = pk_squash(i - 2048); R->sq[i] = (int16_t)(v < 1 ? 1 : v > 4094 ? 4094 : v); }
    int pi = 0; for (int x = -2047; x <= 2047; x++) { const int v = pk_squash(x); for (int j = pi; j <= v; j++) R->st[j] = (int16_t)x; pi = v + 1; } for (int j = pi; j < 4096; j++) R->st[j] = 2047;
    static const uint8_t RATE[16] = { 128, 90, 64, 51, 42, 36, 32, 28, 25, 23, 21, 19, 18, 17, 16, 15 }; for (int i = 0; i < 16; i++) R->rate[i] = RATE[i];
}
/* true when all is done; false when the time given has run out: call it again with the same words */
static HOT bool pack_run(PackIO *io, PackRoom *R, uint8_t *b, int n, int w, int bits, int kind, bool enc) {
    if (!R->on) {
        for (int i = 0; i < PK_N; i++) for (int j = 0; j < 1 << PK_BITS; j++) R->t[i][j] = 2048 << 4; for (int i = 0; i < 256; i++) for (int j = 0; j <= PK_N; j++) R->wt[i][j] = 14000;
        for (int i = 0; i < 32; i++) R->mt[i] = 3000;
        for (int i = 0; i < PK_M; i++) R->last[i] = -1; R->on = true; R->i = 0; R->mp = -1; R->ml = 0;
    }
    int mp = R->mp, ml = R->ml; const int mn = kind ? 4 : 6, most = kind ? 13 : 15;
    for (int i = R->i; i < n; i++) {
        if (io->left <= 0) { R->i = i; R->mp = mp; R->ml = ml; return false; } io->left -= bits;
        const int x = i % w; const uint32_t W = x || kind ? (i ? b[i - 1] : 0) : i >= w ? b[i - w] : 0, N = i >= w ? b[i - w] : 0, NW = i > w ? b[i - w - 1] : 0, NE = i >= w ? b[i - w + 1] : 0, WW = i > 1 ? b[i - 2] : 0, NN = i >= 2 * w ? b[i - 2 * w] : 0, C = kind ? (uint32_t)x + 1 : 0;
        uint32_t c[PK_N]; c[0] = C; c[1] = W + C * 257; c[2] = N + C * 263; c[3] = W | N << 8 | C << 16; c[4] = kind ? (N | NN << 8 | C << 16) : (W | N << 8 | NW << 16); c[5] = kind ? (W | WW << 8 | C << 16) : (N | NE << 8 | W << 16); c[6] = kind ? ((N + W - NW) & 255) | C << 8 : (W | WW << 8 | NN << 16 | N << 24);
        for (int k = 0; k < PK_N; k++) { c[k] = (c[k] + 1) * 0x9E3779B1u * (uint32_t)(2 * k + 3); c[k] ^= c[k] >> 15; }
        if (mp >= 0 && b[mp] == b[i - 1]) { mp++; if (ml < 31) ml++; } else { mp = -1; ml = 0; }
        if (i >= mn) {
            uint32_t h = (uint32_t)x * (kind ? 0x01000193u : 0); for (int k = 1; k <= mn; k++) h = (h ^ b[i - k]) * 0x9E3779B1u; h >>= 22;
            if (mp < 0 && R->last[h] >= 0) { mp = R->last[h]; ml = 0; while (ml < 31 && ml < mp && b[mp - 1 - ml] == b[i - 1 - ml]) ml++; if (ml < mn) { mp = -1; ml = 0; } } R->last[h] = i;
        }
        const uint32_t want = mp >= 0 ? b[mp] | 1u << bits : 0;
        uint32_t node = 1, g = 1; struct { uint32_t at, o; int s; } u[PK_N] = { 0 }; const int flat = kind ? 0 : (W == N) + 2 * (N == NE) + 4 * (W == NW);
        for (int q = bits - 1; q >= 0; q--) {
            if (((bits - 1 - q) & 3) == 0) { g = 1;      /* four bits at a time share one place in the tables */
                #pragma GCC unroll 7
                for (int k = 0; k < PK_N; k++) { uint32_t h = c[k] + node * 0x3D4D51CBu; h ^= h >> 13; h *= 0x9E3779B1u; u[k].at = h >> (32 - PK_BITS); } }
            const int hit = want && (want >> (q + 1)) == node, wb = want >> q & 1; int32_t *const wt = R->wt[flat * 8 + (bits - 1 - q)]; int64_t sum = 0; const int16_t *const st = R->st; int sm = 0;
            
            #pragma GCC unroll 7
            for (int k = 0; k < PK_N; k++) { const uint32_t v = R->t[k][u[k].at ^ g]; const uint32_t cn = v & 15; int e = st[v >> 4]; if (cn < 3) e = e * (int)(cn + 1) >> 2; u[k].o = v; u[k].s = e; sum += (int64_t)wt[k] * e; }
            if (hit) { const int v = st[R->mt[ml]]; sm = wb ? v : -v; sum += (int64_t)wt[PK_N] * sm; }
            int d = (int)(sum >> 16); if (d > 2047) d = 2047; if (d < -2048) d = -2048; const int pr = R->sq[d + 2048];
            const uint32_t mid = io->lo + (uint32_t)(((uint64_t)(io->hi - io->lo) * (uint32_t)pr) >> 12); int y;
#ifdef PACK_ENCODE
            if (enc) { y = b[i] >> q & 1; } else
#endif
            y = io->x <= mid; (void)enc;
            if (y) io->hi = mid; else io->lo = mid + 1;
            while (((io->lo ^ io->hi) & 0xFF000000u) == 0) {
#ifdef PACK_ENCODE
                if (enc) *io->out++ = (uint8_t)(io->hi >> 24); else
#endif
                io->x = io->x << 8 | *io->in++;
                io->lo <<= 8; io->hi = io->hi << 8 | 255;
            }
            const int err = ((y << 12) - pr) * 12, aim = y ? 4095 : 0;
            const int32_t *const rate = R->rate;
            #pragma GCC unroll 7
            for (int k = 0; k < PK_N; k++) { wt[k] += (u[k].s * err + 8192) >> 14; const int v = u[k].o >> 4, cn = u[k].o & 15; R->t[k][u[k].at ^ g] = (uint16_t)((v + ((aim - v) * rate[cn] >> 8)) << 4 | (cn < most ? cn + 1 : cn)); }
            if (hit) { wt[PK_N] += (sm * err + 8192) >> 14; uint16_t *m = &R->mt[ml]; int v = *m; v += ((wb == y ? 4095 : 0) - v) >> 5; *m = (uint16_t)(v < 1 ? 1 : v > 4094 ? 4094 : v); }
            node = node * 2 + (uint32_t)y; g = g * 2 + (uint32_t)y;
        }
        if (!enc) b[i] = (uint8_t)(node - (1u << bits));
    }
    R->on = false; return true;
}

/* ---- bodies. The surface is walked from face to face; a place is guessed from the face beside it, the normals follow from the faces by rule. */
#ifdef PACK_ENCODE
typedef struct { int16_t p[3]; uint8_t a, b, w, n; } FigPlace;      /* a tenth of a millimetre; two bones, the share of the first; how many corners stand here */
typedef struct { int8_t n[3]; uint8_t u, v; } FigCorner;           /* in the order of the places */
#endif
enum { MS_OP, MS_SEEDH, MS_SEEDL, MS_POSH, MS_POSL, MS_BSAME, MS_BONE, MS_WT, MS_UV, MS_SEAM, MS_CREF, MS_CAND, MS_FARH, MS_FARL, MS_N };
static const uint8_t MS_W[MS_N] = { 1, 1, 1, 3, 3, 1, 2, 1, 2, 1, 1, 1, 1, 1 };
#define MP_MAX 900      /* places, corners, faces of one body */
#define MC_MAX 1900
#define MF_MAX 1300
typedef struct {
    const uint8_t *s[MS_N]; FigPlace P[MP_MAX]; uint16_t cp[MC_MAX], def[MC_MAX], cnext[MC_MAX], chead[MP_MAX], fhead[MP_MAX], fnext[MF_MAX * 3], f[MF_MAX][3], num[MC_MAX]; uint8_t uv[MC_MAX][2]; uint16_t st[MF_MAX * 3][3]; int np, nc, nf, nst;
} MeshRoom;
static int unz(int x) { return x & 1 ? -(x >> 1) - 1 : x >> 1; }
/* one corner: a new place or a known one, a new corner there or a known one */
static int mesh_corner(MeshRoom *R, int place, const int *g, const int *near, int nn, const int *uvg) {
    const bool fresh = place < 0; if (fresh) {
        FigPlace *q = &R->P[place = R->np++]; for (int i = 0; i < 3; i++) q->p[i] = (int16_t)(g[i] + unz(*R->s[MS_POSH]++ << 8 | *R->s[MS_POSL]++)); const int k = *R->s[MS_BSAME]++; const FigPlace *o = nn ? &R->P[R->cp[near[k < nn ? k : nn - 1]]] : 0;
        if (k == 3) { q->a = *R->s[MS_BONE]++; q->b = *R->s[MS_BONE]++; } else { q->a = o->a; q->b = o->b; } q->w = (uint8_t)(*R->s[MS_WT]++ + (o ? o->w : 0)); q->n = 0; R->chead[place] = R->fhead[place] = 0xFFFF;
    }
    int k = fresh ? 0 : *R->s[MS_CREF]++; if (k) { int c = R->chead[place]; for (int i = R->P[place].n - k; i > 0; i--) c = R->cnext[c]; return c; }      /* the list runs from the newest back */
    const int c = R->nc++; R->uv[c][0] = (uint8_t)(uvg[0] + *R->s[MS_UV]++); R->uv[c][1] = (uint8_t)(uvg[1] + *R->s[MS_UV]++); R->cp[c] = (uint16_t)place; R->def[c] = 0xFFFF; R->cnext[c] = R->chead[place]; R->chead[place] = (uint16_t)c; R->P[place].n++; return c;
}
static void mesh_face(MeshRoom *R, int a, int b, int c, int skip) {
    const int t = R->nf++; const int q[3] = { a, b, c }; for (int k = 0; k < 3; k++) { R->f[t][k] = (uint16_t)q[k]; if (R->def[q[k]] == 0xFFFF) R->def[q[k]] = (uint16_t)t; const int p = R->cp[q[k]]; R->fnext[t * 3 + k] = R->fhead[p]; R->fhead[p] = (uint16_t)(t * 3 + k); }
    for (int k = 0; k < 3; k++) if (k != skip) { uint16_t *e = R->st[R->nst++]; e[0] = (uint16_t)q[(k + 1) % 3]; e[1] = (uint16_t)q[k]; e[2] = (uint16_t)q[(k + 2) % 3]; }
}
static bool mesh_known(const MeshRoom *R, int pa, int pb, int lo) { for (int x = R->fhead[pa]; x != 0xFFFF; x = R->fnext[x]) if (x / 3 >= lo && R->cp[R->f[x / 3][(x % 3 + 1) % 3]] == pb) return true; return false; }
static void mesh_cross(const MeshRoom *R, int t, float *n) { const int16_t *a = R->P[R->cp[R->f[t][0]]].p, *b = R->P[R->cp[R->f[t][1]]].p, *c = R->P[R->cp[R->f[t][2]]].p; const int32_t u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, v[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }; for (int i = 0; i < 3; i++) { const int j = (i + 1) % 3, k = (i + 2) % 3; n[i] = (float)(u[j] * v[k] - u[k] * v[j]); } }
/* s: the streams, set in R->s. Gives places, corners in their order, faces. nf0: faces seen from one side only */
static void mesh_unpack(MeshRoom *R, int nf0, int nf1, FigPlace *P, FigCorner *C, uint16_t *F) {
    static const int Z[3] = { 0, 0, 0 }; R->np = R->nc = R->nf = R->nst = 0; int last = -1;
    for (int g = 0; g < 2; g++) {
        const int lo = R->nf, end = g ? nf0 + nf1 : nf0; if (g) last = -1;
        while (R->nf < end) {
            int c[3], near = last; R->s[MS_OP]++;      /* a new island */
            for (int k = 0; k < 3; k++) { const int p = (*R->s[MS_SEEDH]++ << 8 | *R->s[MS_SEEDL]++) - 1; int pg[3] = { 0, 0, 0 }, ug[2] = { 0, 0 }; if (near >= 0) { for (int i = 0; i < 3; i++) pg[i] = R->P[R->cp[near]].p[i]; ug[0] = R->uv[near][0]; ug[1] = R->uv[near][1]; } c[k] = mesh_corner(R, p, pg, &near, near >= 0, ug); near = c[k]; }
            mesh_face(R, c[0], c[1], c[2], -1);
            while (R->nst) {
                const uint16_t *e = R->st[--R->nst]; const int a = e[0], b = e[1], o = e[2], pa = R->cp[a], pb = R->cp[b], po = R->cp[o]; if (mesh_known(R, pa, pb, lo)) continue;
                const int op = *R->s[MS_OP]++; if (op == 1) continue; int p = -1;
                if (op == 2) { int want = *R->s[MS_CAND]++; uint16_t nb[128]; int n = 0; for (int i = R->nst - 1; i >= 0 && i >= R->nst - 60; i--) for (int k = 0; k < 2; k++) { const int x = R->cp[R->st[i][k]]; if (x == pa || x == pb) continue; int j = 0; while (j < n && nb[j] != x) j++; if (j == n) nb[n++] = (uint16_t)x; } p = nb[want]; }
                else if (op == 4) p = *R->s[MS_FARH]++ << 8 | *R->s[MS_FARL]++;
                const int seam = *R->s[MS_SEAM]++; int A = a, B = b; if (!(seam & 1)) { const int u[2] = { R->uv[a][0], R->uv[a][1] }; A = mesh_corner(R, pa, Z, &a, 1, u); } if (!(seam & 2)) { const int u[2] = { R->uv[b][0], R->uv[b][1] }; B = mesh_corner(R, pb, Z, &b, 1, u); }
                int pg[3], ug[2]; for (int i = 0; i < 3; i++) pg[i] = R->P[pa].p[i] + R->P[pb].p[i] - R->P[po].p[i]; for (int i = 0; i < 2; i++) ug[i] = seam == 3 ? R->uv[A][i] + R->uv[B][i] - R->uv[o][i] : (R->uv[A][i] + R->uv[B][i]) >> 1;
                const int nr[3] = { A, B, o }; last = mesh_corner(R, p, pg, nr, 3, ug); mesh_face(R, A, B, last, 0);
            }
        }
    }
    int n = 0; for (int p = 0; p < R->np; p++) {
        P[p] = R->P[p]; for (int c = R->chead[p]; c != 0xFFFF; c = R->cnext[c]) {
            float s[3] = { 0, 0, 0 }, d[3], q[3]; mesh_cross(R, R->def[c], d); const float dd = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
            for (int x = R->fhead[p]; x != 0xFFFF; x = R->fnext[x]) { mesh_cross(R, x / 3, q); const float t = q[0] * d[0] + q[1] * d[1] + q[2] * d[2]; if (x / 3 == R->def[c] || (t > 0 && t * t > .09f * dd * (q[0] * q[0] + q[1] * q[1] + q[2] * q[2]))) for (int i = 0; i < 3; i++) s[i] += q[i]; }
            const float l = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]); for (int i = 0; i < 3; i++) C[n].n[i] = l > 0 ? (int8_t)(s[i] * 120 / l) : 0; C[n].u = R->uv[c][0]; C[n].v = R->uv[c][1]; R->num[c] = (uint16_t)n++;
        }
    }
    for (int t = 0; t < R->nf; t++) for (int k = 0; k < 3; k++) *F++ = R->num[R->f[t][k]];
}
