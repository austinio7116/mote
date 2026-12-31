/* A fighter is one packed block (design/pack.py writes it, src/pack.inc unpacks it): body, picture, poses, moves and one row of facts.
 * Clips below OWN belong to all; a fighter's own begin there. Moves are counted from 0 in each fighter. */
#include "moves.h"
#include "movedata.h"
#include "pack.inc"
#include "fighters.h"
typedef struct { uint16_t name, keys; uint8_t clip, s, a, r, ht, dmg, react, limb, power, push, f0, f1, cancel, lift; int8_t adv, blk; int16_t fd, reach, width; uint16_t flags; int8_t next[3]; } Move;      /* name and keys: places in the text */
typedef struct __attribute__((packed)) {      /* exactly as pack.py writes it */
    uint16_t np, nc, nf, nsolid, nkey, ntext; uint8_t nch, nlit, nclip, nmove, style, nhit, idle, intro, win, walk, walkf, walkb, voice, lose, crouch, guard, low; uint16_t hp, gap;
    int16_t j[29][3], e[8][3]; uint8_t c[8][3]; int8_t button[7][3], special[4]; struct { uint8_t t, dmg, react, clip, y; } hit[6]; char name[12], ai[6][5]; uint8_t pal[192]; uint16_t ms[MS_N];
} FDef;
#define KEY_MAX 270
#define TEXT_MAX 1500
typedef struct { FDef d; Fig fig; Clip clip[64]; Move move[48]; Key *key; char *text; int8_t id, body; } Fighter;      /* who is here with moves and all; whose body and picture */
static Fighter g_fd[2]; static Key g_keys[2][KEY_MAX];
_Static_assert(sizeof(FDef) == 596 && sizeof(Move) == 32 && sizeof(Key) == 36, "design/pack.py writes these as they are");
static inline const Move *move_of(int w, int m) { return &g_fd[w].move[m]; }
static inline const Clip *clip_of(int w, int c) { return c < OWN ? &CLIP[c] : &g_fd[w].clip[c - OWN]; }
static inline const char *move_name(int w, int m) { return g_fd[w].text + g_fd[w].move[m].name; }
static inline const char *move_keys(int w, int m) { return g_fd[w].text + g_fd[w].move[m].keys; }
static void fighters_alloc(void) { for (int w = 0; w < 2; w++) { Fighter *F = &g_fd[w]; F->id = F->body = -1; F->fig.p = mote->alloc(MP_MAX * sizeof(FigPlace)); F->fig.n = mote->alloc(MC_MAX * 3); F->key = g_keys[w]; F->text = mote->alloc(TEXT_MAX); } }
/* Unpacking a fighter goes in steps, so that a page can go on meanwhile and change its mind: first the body with its picture, enough to show it; then the moves.
 * The working room is the room of the drawing. The places in the pictures (uv) belong to it, so they wait where the colour tables are. */
static struct { int8_t w; bool uvout; uint8_t id, part, stage; PackIO io; uint8_t *q; } g_ld = { .w = -1 };
#define RAW (g_room + ((sizeof(PackRoom) + 7) & ~7u))
static void uv_out(void) { if (!g_ld.uvout) for (int k = 0; k < 2; k++) if (g_fd[k].body >= 0) { uint8_t *uv = (uint8_t *)act[k].ramp; for (int i = 0; i < g_fd[k].fig.nv; i++) { uv[i * 2] = g_sv[k][i].u; uv[i * 2 + 1] = g_sv[k][i].v; } } g_ld.uvout = true; }
static void g_pl_off(void);
static void load_begin(int w, int id, int part) {
    uv_out(); g_pl_off(); g_ld.w = (int8_t)w; g_ld.id = (uint8_t)id; g_ld.part = (uint8_t)part; g_ld.stage = 0; g_ld.q = RAW; g_fd[w].id = -1; if (!part) g_fd[w].body = -1;
    g_ld.io = (PackIO){ .in = part ? ROSTER[id].mv : ROSTER[id].d, .lo = 0, .hi = 0xFFFFFFFFu }; for (int i = 0; i < 4; i++) g_ld.io.x = g_ld.io.x << 8 | *g_ld.io.in++; pack_room((PackRoom *)g_room);
}
static void load_end(void) { if (!g_ld.uvout) return; memset(g_room, 0, g_roomn); for (int w = 0; w < 2; w++) { act[w].made[0] = -1; const uint8_t *uv = (const uint8_t *)act[w].ramp; if (g_fd[w].body >= 0) for (int i = 0; i < g_fd[w].fig.nv; i++) { g_sv[w][i].u = uv[i * 2]; g_sv[w][i].v = uv[i * 2 + 1]; } } g_ld.uvout = false; g_ld.w = -1; }
/* the numbers of the body lie behind the packer's room; the body is put together in front of them */
static void body_make(int w) {
    Fighter *F = &g_fd[w]; const FDef *d = &F->d; Draw *D = &g_d[w]; MeshRoom *M = (MeshRoom *)g_room; FigCorner *C = (FigCorner *)(g_room + ((sizeof *M + 7) & ~7u)); uint8_t *q = RAW; for (int i = 0; i < MS_N; i++) { M->s[i] = q; q += d->ms[i]; }
    mesh_unpack(M, d->nsolid, d->nf - d->nsolid, F->fig.p, C, (uint16_t *)D->f); uint8_t *uv = (uint8_t *)act[w].ramp; for (int i = 0; i < d->nc; i++) { memcpy(F->fig.n[i], C[i].n, 3); uv[i * 2] = C[i].u; uv[i * 2 + 1] = C[i].v; }
    Fig *f = &F->fig; for (int i = 0; i < 29 * 3; i++) f->j[i / 3][i % 3] = d->j[i / 3][i % 3] * 1e-4f; for (int i = 0; i < 24; i++) f->e[i / 3][i % 3] = d->e[i / 3][i % 3] * 1e-4f; f->pal = d->pal; f->c = (const uint8_t (*)[3])d->c; f->np = d->np; f->nv = d->nc; f->nf = d->nf; f->nsolid = d->nsolid; f->nc = d->nch; f->sh = 7; f->nlit = d->nlit; F->body = (int8_t)g_ld.id;
}
/* goes on for so many bits (560 of them take about a thousandth of a second on the device); true when this part is done */
static bool load_step(int bits) {
    Fighter *F = &g_fd[g_ld.w]; FDef *d = &F->d; PackRoom *R = (PackRoom *)g_room; PackIO *io = &g_ld.io; io->left = bits; static const uint8_t BITS[MS_N] = { 3, 8, 8, 8, 8, 2, 8, 8, 8, 2, 4, 8, 8, 8 };
    for (;; g_ld.stage++) {
        const int s = g_ld.stage; if (!g_ld.part) {
            if (s == 0) { if (!pack_run(io, R, (uint8_t *)d, sizeof *d, 1, 8, 1, false)) return false; }
            else if (s <= MS_N) { const int n = d->ms[s - 1]; if (!pack_run(io, R, g_ld.q, n, MS_W[s - 1], BITS[s - 1], 1, false)) return false; g_ld.q += n; }
            else { if (!pack_run(io, R, (uint8_t *)g_d[g_ld.w].tex, 128 * 128, 128, 6, 0, false)) return false; body_make(g_ld.w); return true; }
        } else {
            if (s == 0) { if (!pack_run(io, R, (uint8_t *)F->key, d->nkey * sizeof(Key), sizeof(Key), 8, 1, false)) return false; }
            else if (s == 1) { if (!pack_run(io, R, RAW, d->nclip * 5, 5, 8, 1, false)) return false; }
            else if (s == 2) { if (!pack_run(io, R, (uint8_t *)F->move, d->nmove * sizeof(Move), sizeof(Move), 8, 1, false)) return false; }
            else { if (!pack_run(io, R, (uint8_t *)F->text, d->ntext, 1, 7, 1, false)) return false; const uint8_t *cl = RAW; const Key *k = F->key; for (int i = 0; i < d->nclip; i++, cl += 5) { F->clip[i] = (Clip){ k, cl[0], cl[1], cl[2], cl[3], cl[4] }; k += cl[0]; } F->id = (int8_t)g_ld.id; return true; }
        }
    }
}
/* a place is one packed block as well (maker/art.py writes it): five pictures, then the colours. It too comes in steps; g_inram stays empty until all of it is there */
static struct { const Place *p; uint8_t stage; PackIO io; } g_pl; static int s_ldone, s_lall;      /* and how far the whole loading is */
static void place_begin(const Place *p) { uv_out(); g_ld.w = -1; g_inram = 0; g_pl.p = p; g_pl.stage = 0; g_pl.io = (PackIO){ .in = p->data, .lo = 0, .hi = 0xFFFFFFFFu }; for (int i = 0; i < 4; i++) g_pl.io.x = g_pl.io.x << 8 | *g_pl.io.in++; pack_room((PackRoom *)g_room); }
static void g_pl_off(void) { g_pl.p = 0; }
static void floor_small(void);
static bool place_step(int bits) {
    const Place *p = g_pl.p; PackRoom *R = (PackRoom *)g_room; PackIO *io = &g_pl.io; io->left = bits; uint8_t *hi = (uint8_t *)(R + 1);
    const uint16_t W[5] = { 128, 128, 128, 128, 256 }, H[5] = { p->skyh, 12, 128, p->wallp, p->atlh }; uint8_t *q[5], *d = g_pram; for (int i = 0; i < 5; i++) { q[i] = d; d += W[i] * H[i]; }
    const int n4 = p->atl4 * 256; if (d + n4 > g_pram + sizeof g_pram || (n4 && hi + n4 > g_room + g_roomn)) { g_inram = p; g_pl.p = 0; return true; }
    for (;; g_pl.stage++) {
        const int s = g_pl.stage; if (s < 5) { if (!pack_run(io, R, q[s], W[s] * H[s], W[s], s == 2 ? 6 : 8, 0, false)) return false; }
        else if (s == 5) { if (n4 && !pack_run(io, R, d, n4, 256, 4, 0, false)) return false; }      /* two pictures in the same bytes */
        else if (s == 6) { if (n4) { if (!pack_run(io, R, hi, n4, 256, 4, 0, false)) return false; for (int i = 0; i < n4; i++) d[i] |= hi[i] << 4; } }
        else { if (!pack_run(io, R, g_ppal, sizeof g_ppal, 6, 8, 1, false)) return false; break; }
    }
    g_sky = q[0]; g_refl = q[1]; g_floor = q[2]; g_wall = q[3]; g_atlas = q[4]; floor_small(); g_inram = p; g_pl.p = 0; return true;
}
static void floor_small(void) {
    /* the floor made smaller, twice: four dots become the one colour nearest to their mean, by day and by night */
    const uint8_t *from = g_floor, *C = g_ppal + 1536; uint8_t *to = g_floor2; for (int n = 64; n >= 32; n >>= 1) {
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const uint8_t *s = from + y * n * 4 + x * 2, k[4] = { s[0], s[1], s[n * 2], s[n * 2 + 1] }; const int wet = (k[0] >> 5) + (k[1] >> 5) + (k[2] >> 5) + (k[3] >> 5) >= 2 ? 32 : 0; int m[6], best = 1 << 30, at = 0; for (int c = 0; c < 6; c++) m[c] = C[k[0] * 6 + c] + C[k[1] * 6 + c] + C[k[2] * 6 + c] + C[k[3] * 6 + c];
            for (int i = wet; i < wet + 32; i++) { int d = 0; for (int c = 0; c < 6; c++) { const int e = m[c] - C[i * 6 + c] * 4; d += e * e; } if (d < best) { best = d; at = i; } } to[y * n + x] = (uint8_t)at; }
        from = to; to += 4096; }
    for (int i = 0; i < 32; i++) g_warp[i] = (uint8_t)clampi((i * 3 >> 1) - 7, 0, 32);      /* between two dots: a narrower crossing than a plain mix, so edges stay clear */
}
/* who stands left and right. The places in the pictures are kept with the drawing; while loading they wait where the colour tables are, which are made anew afterwards */
static bool fighters_step(int a, int b, const Place *pl, int bits) {
    const int id[2] = { a, b }; if (g_fd[0].id == a && g_fd[1].id == b && g_inram == pl) { load_end(); g_place = pl; s_ldone = s_lall = 0; return true; }
    if (g_pl.p && g_pl.p != pl) g_pl.p = 0; if (g_ld.w >= 0 && g_ld.id != id[g_ld.w]) g_ld.w = -1;      /* the choice has moved on */
    if (!s_lall) { s_ldone = 0; for (int w = 0; w < 2; w++) s_lall += (g_fd[w].body != id[w] ? 225000 : 0) + (g_fd[w].id != id[w] ? 45000 : 0); if (g_inram != pl) s_lall += 375000; } if (bits < 1 << 29) s_ldone += bits;
    if (g_ld.w >= 0) { if (load_step(bits)) g_ld.w = -1; return false; }
    if (g_pl.p) { place_step(bits); return false; }
    for (int w = 0; w < 2; w++) for (int part = 0; part < 2; part++) if ((part ? g_fd[w].id : g_fd[w].body) != id[w]) { load_begin(w, id[w], part); return false; }
    place_begin(pl); return false;
}
static void fighters_load(int a, int b, const Place *pl) { while (!fighters_step(a, b, pl, 1 << 30)) { } }
