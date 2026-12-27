/* Islefall — the building grid: walls, floors and ramps on 4 m cells. Houses are made of the same pieces
 * players put up, so all of it can be walked through, shot at and knocked down. */
#include "isle.h"
Piece g_pc[MAXPIECE]; int g_npc; House g_house[NHOUSE]; int g_nhouse;
static uint16_t s_head[40 * 40], s_free; static uint8_t s_near[NHOUSE];
#define NIL 0xFFFF
static const uint16_t PAINT[8] = { RGB(222, 168, 104), RGB(250, 238, 214), RGB(238, 116, 96), RGB(116, 190, 226), RGB(250, 206, 96), RGB(182, 190, 204), RGB(206, 112, 72), RGB(148, 206, 150) };   /* 0 is player-built timber */
static int bk(int cx, int cz) { return (cz >> 2) * 40 + (cx >> 2); }
static int same(int a, int b) { return a == b; }
int build_can(int kind, int cx, int cz, int y) {
    if (cx < 1 || cz < 1 || cx > 158 || cz > 158 || y < 0 || y > 250) return 0;
    for (int i = s_head[bk(cx, cz)]; i != NIL; i = g_pc[i].next) { Piece *p = &g_pc[i]; if (p->cx == cx && p->cz == cz && same(p->kind, kind) && abs(p->y - y) < 5) return 0; }
    return 1;
}
int build_add(int kind, int cx, int cz, int y, int var, int look, int hp, int house) {
    if (!build_can(kind, cx, cz, y)) return 0;
    int i; if (s_free != NIL) { i = s_free; s_free = g_pc[i].next; } else if (g_npc < MAXPIECE) i = g_npc++; else return 0;
    Piece *p = &g_pc[i]; p->cx = (uint8_t)cx; p->cz = (uint8_t)cz; p->y = (uint8_t)y; p->kind = (uint8_t)kind; p->var = (uint8_t)var; p->look = (uint8_t)look; p->hp = (uint8_t)(hp / 2); p->house = (uint8_t)house;
    int b = bk(cx, cz); p->next = s_head[b]; s_head[b] = (uint16_t)i; return 1;
}
/* what holds what up: two pieces hold together where they share an edge; anything that cannot be traced to the ground comes down */
#define FALLING 0x80
typedef struct { Vec3 p, v; float t, a, w; uint16_t col; } Slab; static Slab s_sl[14]; static int s_nsl;
static Piece s_lost[24]; static uint8_t s_nlost; static uint16_t s_q[420]; static uint8_t s_vis[(MAXPIECE + 7) / 8]; static uint16_t s_fall[420]; static int s_nfall, s_ifall; static float s_fallt;
static void corners(const Piece *p, int8_t c[4][3], const Piece *o) {      /* its four corners on the lattice, about o */
    int x = p->cx - o->cx, z = p->cz - o->cz, y = p->y - o->y; static const uint8_t K[4][4][3] = { { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } }, { { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 1, 0, 1 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } } };
    for (int k = 0; k < 4; k++) { const uint8_t *q = K[p->kind & 3][k]; int up = q[2]; if (p->kind == P_RAMP) up = p->var == 0 ? q[1] : p->var == 1 ? q[0] : p->var == 2 ? !q[1] : !q[0]; c[k][0] = (int8_t)(x + q[0]); c[k][1] = (int8_t)(z + q[1]); c[k][2] = (int8_t)(y + up * 8); }
}
static int touching(const Piece *a, const Piece *b) {
    if (abs(a->cx - b->cx) > 1 || abs(a->cz - b->cz) > 1 || abs(a->y - b->y) > 9) return 0; int8_t p[4][3], q[4][3]; corners(a, p, a); corners(b, q, a); int n = 0;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) if (p[i][0] == q[j][0] && p[i][1] == q[j][1] && abs(p[i][2] - q[j][2]) <= 1) { n++; break; } return n >= 2;
}
static int footed(const Piece *p) {
    float y = ypos(p->y); if (p->house < NHOUSE) return y <= g_house[p->house].y + 0.1f;
    float x = cellpos(p->cx), z = cellpos(p->cz), dx = p->kind == P_WX ? 0 : CELL, dz = p->kind == P_WZ ? 0 : CELL, h = land_h(x + dx * 0.5f, z + dz * 0.5f); h = fmaxf(h, fmaxf(land_h(x, z), land_h(x + dx, z + dz))); if (dx > 0 && dz > 0) h = fmaxf(h, fmaxf(land_h(x + dx, z), land_h(x, z + dz))); return h > y - 0.75f;
}
/* every standing piece touching p: the next one after `from`, walking the up to four buckets around it */
#define TOUCH(p, body) { int b0 = ((p)->cx - 1) >> 2, b1 = ((p)->cx + 1) >> 2, d0 = ((p)->cz - 1) >> 2, d1 = ((p)->cz + 1) >> 2; for (int bz = d0; bz <= d1; bz++) for (int bx = b0; bx <= b1; bx++) { if (bx < 0 || bz < 0 || bx > 39 || bz > 39) continue; for (int i = s_head[bz * 40 + bx]; i != NIL; i = g_pc[i].next) if (g_pc[i].hp && !(g_pc[i].look & FALLING) && touching(p, &g_pc[i])) body } }
static NOINL void trace(int start) {      /* follow what it holds on to; if none of it stands on the ground, all of it falls */
    if (s_vis[start >> 3] & (1 << (start & 7))) return; int n = 0; s_q[n++] = (uint16_t)start; s_vis[start >> 3] |= (uint8_t)(1 << (start & 7));
    for (int k = 0; k < n; k++) { Piece c = g_pc[s_q[k]]; if (footed(&c)) return; TOUCH(&c, { if (!(s_vis[i >> 3] & (1 << (i & 7)))) { if (n >= 420) return; s_vis[i >> 3] |= (uint8_t)(1 << (i & 7)); s_q[n++] = (uint16_t)i; } }) }
    if (s_ifall >= s_nfall) s_ifall = s_nfall = 0; for (int k = 0; k < n && s_nfall < 420; k++) { g_pc[s_q[k]].look |= FALLING; s_fall[s_nfall++] = s_q[k]; }
}
static void drop(int i) { Piece *p = &g_pc[i]; int b = bk(p->cx, p->cz); uint16_t *l = &s_head[b]; while (*l != NIL && *l != i) l = &g_pc[*l].next; if (*l == NIL) return; *l = p->next; p->hp = 0; p->next = s_free; s_free = (uint16_t)i; }
void build_damage(int i, float dmg) {
    Piece *p = &g_pc[i]; if (!p->hp) return; int d = (int)(dmg * 0.5f + 0.5f); if (d < p->hp) { p->hp -= (uint8_t)d; return; }
    Vec3 c = v3(cellpos(p->cx) + (p->kind == P_WX ? 0 : 2), ypos(p->y) + 1.6f, cellpos(p->cz) + (p->kind == P_WZ ? 0 : 2)); fx_puff(c, 1.6f, PAINT[p->look & 7], 5); sfx_at(SX_CHOP, c, 1); if (s_nlost < 24 && !(p->look & FALLING)) s_lost[s_nlost++] = *p; drop(i);
}
NOINL void build_update(float dt) {
    for (int k = 0; k < 2 && s_nlost; k++) { Piece c = s_lost[--s_nlost]; static uint16_t nb[12]; int n = 0; TOUCH(&c, { if (n < 12) nb[n++] = (uint16_t)i; }) for (int j = 0; j < n; j++) { memset(s_vis, 0, sizeof s_vis); if (!(g_pc[nb[j]].look & FALLING)) trace(nb[j]); } }
    s_fallt -= dt; while (s_ifall < s_nfall && s_fallt <= 0) { s_fallt = fmaxf(s_fallt, -0.1f) + 0.05f; int i = s_fall[s_ifall++]; Piece *p = &g_pc[i]; if (!p->hp || !(p->look & FALLING)) continue;
        Vec3 c = v3(cellpos(p->cx) + (p->kind == P_WX ? 0 : 2), ypos(p->y) + (p->kind == P_FLOOR ? 0 : 1.6f), cellpos(p->cz) + (p->kind == P_WZ ? 0 : 2)); Slab *s = &s_sl[s_nsl]; s_nsl = (s_nsl + 1) % 14; s->p = c; s->v = v3(srnd() * 1.5f, -1, srnd() * 1.5f); s->t = 1.3f; s->a = frnd() * 6; s->w = srnd() * 4; s->col = PAINT[p->look & 7]; fx_puff(c, 2, s->col, 2); if (s_ifall == 1) sfx_at(SX_BOOM, c, 0.6f); else sfx_at(SX_CHOP, c, 0.8f); drop(i); }
    for (int i = 0; i < 14; i++) { Slab *s = &s_sl[i]; if (s->t <= 0) continue; s->t -= dt; s->v.y -= 16 * dt; s->p = v3_add(s->p, v3_scale(s->v, dt)); s->a += s->w * dt; float g = land_h(s->p.x, s->p.z); if (s->p.y < g + 0.3f) { s->t = 0; fx_puff(v3(s->p.x, g + 0.3f, s->p.z), 2, s->col, 3); } }
}
#ifdef MOTE_HOST
int build_loose(void) { int n = 0; for (int i = 0; i < g_npc; i++) if (g_pc[i].hp) { memset(s_vis, 0, sizeof s_vis); int q = s_nfall; trace(i); if (s_nfall > q || (g_pc[i].look & FALLING)) n++; } for (int i = 0; i < g_npc; i++) g_pc[i].look &= 0x7F; s_nfall = s_ifall = 0; return n; }      /* tests: how many pieces stand on nothing */
int build_live(void) { int n = 0; for (int i = 0; i < g_npc; i++) n += g_pc[i].hp > 0; return n; }
#endif
void build_debris(void) { for (int i = 0; i < 14; i++) { const Slab *s = &s_sl[i]; if (s->t <= 0 || !in_view(s->p, 2.5f)) continue; Mat3 b = pitch_frame(yaw_frame(s->a), s->a * 1.7f); uint16_t c = lit(s->col, b.r[1], v3_len(v3_sub(s->p, V.pos))); add_quad(at(s->p, &b, v3(-1.7f, 0, -1.4f)), at(s->p, &b, v3(1.7f, 0, -1.4f)), at(s->p, &b, v3(1.7f, 0, 1.4f)), at(s->p, &b, v3(-1.7f, 0, 1.4f)), c); } }
int build_snap(int cx, int cz, float feet) {       /* line up with anything already here; else the ground you stand on */
    int want = yof(feet), best = want, bd = 5;
    for (int z = cz - 1; z <= cz + 1; z++) for (int x = cx - 1; x <= cx + 1; x++) { if (x < 0 || z < 0 || x > 159 || z > 159) continue;
        for (int i = s_head[bk(x, z)]; i != NIL; i = g_pc[i].next) { Piece *p = &g_pc[i]; if (p->cx != x || p->cz != z) continue; int y = p->y; while (y > want + 4) y -= 8; while (y < want - 4) y += 8; if (abs(y - want) < bd) { bd = abs(y - want); best = y; } } }
    return best;
}
#define EACH(px, pz, r) for (int bz = (cellof((pz) - (r)) >> 2), bz1 = cellof((pz) + (r)) >> 2; bz <= bz1; bz++) for (int bx = (cellof((px) - (r)) >> 2), bx1 = cellof((px) + (r)) >> 2; bx <= bx1; bx++) if (bx >= 0 && bz >= 0 && bx < 40 && bz < 40) for (int i = s_head[bz * 40 + bx]; i != NIL; i = g_pc[i].next)
static float ramp_h(const Piece *p, float u, float w) { float t = p->var == 0 ? w : p->var == 1 ? u : p->var == 2 ? CELL - w : CELL - u; return ypos(p->y) + clampf(t / CELL, 0, 1) * STOREY; }
float build_support(Vec3 q, float feet) {
    float best = -100;
    EACH(q.x, q.z, 0) { const Piece *p = &g_pc[i]; if (p->kind != P_FLOOR && p->kind != P_RAMP) continue; float u = q.x - cellpos(p->cx), w = q.z - cellpos(p->cz); if (u < 0 || w < 0 || u >= CELL || w >= CELL) continue;
        float h = p->kind == P_FLOOR ? ypos(p->y) : ramp_h(p, u, w); if (h <= feet + 0.75f && h > best) best = h; }
    return best;
}
float build_ceiling(Vec3 q, float feet) {
    float best = 999;
    EACH(q.x, q.z, 0) { const Piece *p = &g_pc[i]; if (p->kind != P_FLOOR) continue; if (cellof(q.x) != p->cx || cellof(q.z) != p->cz) continue; float h = ypos(p->y); if (h > feet + 0.9f && h < best) best = h; }
    return best;
}
void build_push(Vec3 *q, float feet, float r) {
    EACH(q->x, q->z, 4.5f) { const Piece *p = &g_pc[i]; if (p->kind != P_WX && p->kind != P_WZ) continue; float y = ypos(p->y); if (feet + 0.6f > y + STOREY || feet + 1.7f < y) continue;
        float n = p->kind == P_WX ? q->x - cellpos(p->cx) : q->z - cellpos(p->cz), u = p->kind == P_WX ? q->z - cellpos(p->cz) : q->x - cellpos(p->cx);
        if (fabsf(n) >= r || u < -r * 0.5f || u > CELL + r * 0.5f) continue; if (p->var == W_DOOR && fabsf(u - 2) < 0.62f) continue;
        if (p->var == W_DOOR && fabsf(u - 2) < 1.05f) { if (p->kind == P_WX) q->z += u < 2 ? 0.06f : -0.06f; else q->x += u < 2 ? 0.06f : -0.06f; }      /* slip into the doorway */
        float mv = n >= 0 ? r - n : -r - n; if (p->kind == P_WX) q->x += mv; else q->z += mv; }
}
float build_ray(Vec3 o, Vec3 d, float maxd, int *hit) {
    float best = maxd; int bi = -1, last = -1, prev = -1;
    for (float s = 0; s < best + 4; s += 4) { int cx = cellof(o.x + d.x * s), cz = cellof(o.z + d.z * s); if (cx < 0 || cz < 0 || cx > 159 || cz > 159) continue; int b = bk(cx, cz); if (b == last || b == prev) continue; prev = last; last = b;
        for (int i = s_head[b]; i != NIL; i = g_pc[i].next) { const Piece *p = &g_pc[i]; float x = cellpos(p->cx), y = ypos(p->y), z = cellpos(p->cz), t;
            if (p->kind == P_WX || p->kind == P_WZ) { float dn = p->kind == P_WX ? d.x : d.z; if (fabsf(dn) < 1e-5f) continue; t = p->kind == P_WX ? (x - o.x) / dn : (z - o.z) / dn; if (t < 0.02f || t >= best) continue; float h = o.y + d.y * t - y, u = p->kind == P_WX ? o.z + d.z * t - z : o.x + d.x * t - x;
                if (h < 0 || h > STOREY || u < 0 || u > CELL) continue; if (p->var == W_DOOR && fabsf(u - 2) < 0.75f && h < 2.4f) continue; if (p->var >= W_WINDOW && fabsf(u - 2) < 0.95f && h > 1.05f && h < 2.25f) continue; }
            else if (p->kind == P_FLOOR) { if (fabsf(d.y) < 1e-5f) continue; t = (y - o.y) / d.y; if (t < 0.02f || t >= best) continue; float u = o.x + d.x * t - x, w = o.z + d.z * t - z; if (u < 0 || w < 0 || u > CELL || w > CELL) continue; }
            else { static const int8_t N[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } }; float k = STOREY / CELL, gx = N[p->var][0] * k, gz = N[p->var][1] * k; float bx = gx < 0 ? CELL : 0, bz = gz < 0 ? CELL : 0;   /* the plane y = g . (p - foot) */
                float den = d.y - gx * d.x - gz * d.z; if (fabsf(den) < 1e-5f) continue; t = -(o.y - y - gx * (o.x - x - bx) - gz * (o.z - z - bz)) / den; if (t < 0.02f || t >= best) continue; float u = o.x + d.x * t - x, w = o.z + d.z * t - z; if (u < 0 || w < 0 || u > CELL || w > CELL) continue; }
            best = t; bi = i; } }
    if (hit) *hit = bi; return best;
}
extern int g_cray;
void build_smash(int i) { Piece *p = &g_pc[i]; if (!p->hp || p->var != W_WINDOW || p->kind > P_WZ || p->kind == P_FLOOR) return; p->var = W_BROKEN; Vec3 c = v3(cellpos(p->cx) + (p->kind == P_WX ? 0 : 2), ypos(p->y) + 1.65f, cellpos(p->cz) + (p->kind == P_WZ ? 0 : 2)); fx_puff(c, 1.4f, RGB(190, 234, 255), 9); sfx_at(SX_GLASS, c, 0.9f); }
void build_glass(Vec3 o, Vec3 d, float len) {
    int last = -1; for (float s = 0; s < len + 4; s += 4) { float q = fminf(s, len); int cx = cellof(o.x + d.x * q), cz = cellof(o.z + d.z * q); if (cx < 0 || cz < 0 || cx > 159 || cz > 159) continue; int b = bk(cx, cz); if (b == last) continue; last = b;
        for (int i = s_head[b]; i != NIL; i = g_pc[i].next) { const Piece *p = &g_pc[i]; if (p->var != W_WINDOW || (p->kind != P_WX && p->kind != P_WZ)) continue; float dn = p->kind == P_WX ? d.x : d.z; if (fabsf(dn) < 1e-5f) continue; float t = p->kind == P_WX ? (cellpos(p->cx) - o.x) / dn : (cellpos(p->cz) - o.z) / dn; if (t < 0 || t > len) continue; float h = o.y + d.y * t - ypos(p->y), u = p->kind == P_WX ? o.z + d.z * t - cellpos(p->cz) : o.x + d.x * t - cellpos(p->cx); if (fabsf(u - 2) < 0.95f && h > 1.05f && h < 2.25f) build_smash(i); } }
}
int build_vault(Vec3 q, Vec3 dir, float feet, Vec3 *to, float *over, int *piece) {
    float best = 1.15f; int wi = -1, kind = 0; float top = 0;
    EACH(q.x, q.z, 4.5f) { const Piece *p = &g_pc[i]; if (p->kind != P_WX && p->kind != P_WZ) continue; float nd = p->kind == P_WX ? dir.x : dir.z; if (fabsf(nd) < 0.55f) continue; float n = p->kind == P_WX ? cellpos(p->cx) - q.x : cellpos(p->cz) - q.z; if (n * nd < 0 || fabsf(n) > best) continue; float u = p->kind == P_WX ? q.z - cellpos(p->cz) : q.x - cellpos(p->cx); if (u < 0 || u > CELL) continue; float y = ypos(p->y);
        if (p->var >= W_WINDOW && fabsf(u - 2) < 1.35f) { float sill = y + 1.05f - feet; if (sill > -0.5f && sill < 1.9f) { best = fabsf(n); wi = i; kind = 1; top = y + 1.05f; continue; } }
        float t = y + STOREY - feet; if (t > 0.6f && t < 2.15f) { best = fabsf(n); wi = i; kind = 2; top = y + STOREY; } }
    if (wi >= 0) { const Piece *p = &g_pc[wi]; int wx = p->kind == P_WX; float s = (wx ? dir.x : dir.z) > 0 ? 1 : -1; *to = q; if (wx) to->x = cellpos(p->cx) + s * 0.75f; else to->z = cellpos(p->cz) + s * 0.75f;
        if (kind == 1) { if (wx) to->z = cellpos(p->cz) + clampf(q.z - cellpos(p->cz), 1.5f, 2.5f); else to->x = cellpos(p->cx) + clampf(q.x - cellpos(p->cx), 1.5f, 2.5f); }
        else for (int k = 0; k < 2; k++) { Vec3 o = v3(q.x, top + 0.5f + k, q.z), d = v3_norm(v3_sub(v3(to->x, o.y, to->z), o)); if (build_ray(o, d, dist2d(q, *to), 0) < dist2d(q, *to) - 0.02f) return 0; }      /* something stands on the ledge */
        if (kind == 1) { EACH(to->x, to->z, 0) { const Piece *r = &g_pc[i]; if (r->kind != P_RAMP) continue; float a = to->x - cellpos(r->cx), b = to->z - cellpos(r->cz); if (a < 0 || b < 0 || a >= CELL || b >= CELL) continue; float h = ramp_h(r, a, b); if (h > top + 0.5f && h < top + 2.4f) return 0; } }      /* the stairs are in the way */
        float g = fmaxf(build_support(*to, kind == 1 ? top - 0.25f : top - 0.6f), land_h(to->x, to->z)); to->y = kind == 2 ? top + 0.02f : top - g < 1.7f ? g : top - 0.5f; if (kind == 2 && g > top - 0.7f) to->y = fmaxf(top, g); *over = fmaxf(top, to->y); *piece = wi; return kind; }
    /* a floor's edge with no wall under it */
    Vec3 e = v3_add(q, v3_scale(dir, 0.95f)); float h = build_support(e, feet + 1.35f); if (h > feet + 1.0f && build_ceiling(e, h) > h + 1.8f) { *to = v3(e.x, h, e.z); *over = h; *piece = -1; return 2; }
    return 0;
}
float world_ray(Vec3 o, Vec3 d, float maxd, int *piece) { g_cray++; float t = land_ray(o, d, maxd); int p; float b = build_ray(o, d, t, &p); if (piece) *piece = b < t ? p : -1; return b < t ? b : t; }

/* ------------------------------------------------------------ drawing */
static void wallq(int wx, float x, float y, float z, float u0, float u1, float h0, float h1, uint16_t c) {
    if (wx) add_quad(v3(x, y + h0, z + u0), v3(x, y + h0, z + u1), v3(x, y + h1, z + u1), v3(x, y + h1, z + u0), c); else add_quad(v3(x + u0, y + h0, z), v3(x + u1, y + h0, z), v3(x + u1, y + h1, z), v3(x + u0, y + h1, z), c);
}
static int s_glass;
static NOINL void piece_draw(const Piece *p, float dist) {
    float x = cellpos(p->cx), y = ypos(p->y), z = cellpos(p->cz); uint16_t c = PAINT[p->look & 7]; int mine = p->house == 255;
    if (p->kind == P_WX || p->kind == P_WZ) {
        int wx = p->kind == P_WX; float s = wx ? V.pos.x - x : V.pos.z - z; Vec3 n = wx ? v3(s > 0 ? 1 : -1, 0, 0) : v3(0, 0, s > 0 ? 1 : -1);
        uint16_t a = lit(c, n, dist), b = lit(scale565(c, 27), n, dist), t = lit(mix565(c, 0xFFFF, 14), n, dist);
        if (mine && dist < 45) { for (int k = 0; k < 4; k++) wallq(wx, x, y, z, 0, CELL, k * 0.8f, k * 0.8f + 0.72f, k & 1 ? b : a); wallq(wx, x, y, z, 0, CELL, 0.72f, 0.8f, scale565(b, 24)); wallq(wx, x, y, z, 0, CELL, 1.52f, 1.6f, scale565(b, 24)); wallq(wx, x, y, z, 0, CELL, 2.32f, 2.4f, scale565(b, 24)); wallq(wx, x, y, z, 0, CELL, 3.12f, 3.2f, scale565(b, 24)); }
        else if (p->var == W_DOOR) { if (s_glass) wallq(wx, x, y, z, 1.25f, 2.75f, 0, 2.4f, lit(RGB(120, 76, 56), n, dist)); wallq(wx, x, y, z, 0, 1.25f, 0, 2.4f, a); wallq(wx, x, y, z, 2.75f, CELL, 0, 2.4f, a); wallq(wx, x, y, z, 0, CELL, 2.4f, STOREY, dist < 50 ? t : a); }
        else if (p->var >= W_WINDOW) { wallq(wx, x, y, z, 0, CELL, 0, 1.05f, b); wallq(wx, x, y, z, 0, CELL, 2.25f, STOREY, a);
            if (!s_glass) { wallq(wx, x, y, z, 0, 0.9f, 1.05f, 2.25f, a); wallq(wx, x, y, z, 3.1f, CELL, 1.05f, 2.25f, a); wallq(wx, x, y, z, 0.9f, 1.05f, 1.05f, 2.25f, t); wallq(wx, x, y, z, 2.95f, 3.1f, 1.05f, 2.25f, t);
                if (p->var == W_WINDOW) { Vec3 q[4]; for (int k = 0; k < 4; k++) { float u = k == 1 || k == 2 ? 2.95f : 1.05f, h = y + (k >= 2 ? 2.25f : 1.05f); q[k] = wx ? v3(x, h, z + u) : v3(x + u, h, z); } uint32_t f = MOTE_DRAW_BLEND(MOTE_BLEND_ALPHA) | MOTE_DRAW_NO_DEPTH_WRITE; uint16_t g = RGB(150, 214, 246); g_api->scene_add_tri(q[0], q[1], q[2], g, f); g_api->scene_add_tri(q[0], q[2], q[3], g, f); } } else { uint16_t gl = lit(RGB(86, 130, 176), n, dist); if (dist > 42) wallq(wx, x, y, z, 0, CELL, 1.05f, 2.25f, gl); else { wallq(wx, x, y, z, 0, 1, 1.05f, 2.25f, a); wallq(wx, x, y, z, 1, 3, 1.05f, 2.25f, gl); wallq(wx, x, y, z, 3, CELL, 1.05f, 2.25f, a); } } }
        else { wallq(wx, x, y, z, 0, CELL, 0, 0.5f, b); wallq(wx, x, y, z, 0, CELL, 0.5f, STOREY, a); }
        return;
    }
    if (p->kind == P_FLOOR) { int up = V.pos.y > y; uint16_t a = lit(mine ? c : p->look & 8 ? c : RGB(206, 160, 112), v3(0, up ? 1 : -1, 0), dist); y += 0.02f;
        add_quad(v3(x, y, z), v3(x + CELL, y, z), v3(x + CELL, y, z + 2), v3(x, y, z + 2), a); add_quad(v3(x, y, z + 2), v3(x + CELL, y, z + 2), v3(x + CELL, y, z + CELL), v3(x, y, z + CELL), dist < 60 ? scale565(a, 29) : a); return; }
    float h[4]; for (int k = 0; k < 4; k++) h[k] = ramp_h(p, (k == 1 || k == 2) ? CELL : 0, k >= 2 ? CELL : 0);
    Vec3 q[4] = { v3(x, h[0], z), v3(x + CELL, h[1], z), v3(x + CELL, h[2], z + CELL), v3(x, h[3], z + CELL) }; Vec3 n = v3_norm(v3((h[0] - h[1]) + (h[3] - h[2]), 2 * CELL, (h[0] - h[3]) + (h[1] - h[2])));
    int above = v3_dot(n, v3_sub(V.pos, q[0])) > 0; uint16_t a = lit(c, above ? n : v3_scale(n, -1), dist);
    if (dist > 60) { add_quad(q[0], q[1], q[2], q[3], a); return; }
    int e = p->var & 1; Vec3 A = e ? q[0] : q[0], B = e ? q[3] : q[1], C = e ? q[1] : q[3], D = q[2];      /* treads across the climb */
    for (int k = 0; k < 4; k++) { float t0 = k / 4.0f, t1 = t0 + 0.25f; add_quad(v3_lerp(A, C, t0), v3_lerp(B, D, t0), v3_lerp(B, D, t1), v3_lerp(A, C, t1), k & 1 ? scale565(a, 28) : a); }
}
void build_ghost(int kind, int cx, int cz, int y, int var, int ok) {      /* where the next piece will go */
    float x = cellpos(cx), h = ypos(y), z = cellpos(cz); uint16_t c = ok ? RGB(90, 200, 255) : RGB(255, 80, 70); Vec3 q[4];
    if (kind == P_WX) { q[0] = v3(x, h, z); q[1] = v3(x, h, z + CELL); q[2] = v3(x, h + STOREY, z + CELL); q[3] = v3(x, h + STOREY, z); }
    else if (kind == P_WZ) { q[0] = v3(x, h, z); q[1] = v3(x + CELL, h, z); q[2] = v3(x + CELL, h + STOREY, z); q[3] = v3(x, h + STOREY, z); }
    else { Piece p = { 0 }; p.cx = (uint8_t)cx; p.cz = (uint8_t)cz; p.y = (uint8_t)y; p.var = (uint8_t)var; for (int k = 0; k < 4; k++) { float u = (k == 1 || k == 2) ? CELL : 0, w = k >= 2 ? CELL : 0; q[k] = v3(x + u, kind == P_FLOOR ? h + 0.05f : ramp_h(&p, u, w), z + w); } }
    uint32_t f = MOTE_DRAW_BLEND(MOTE_BLEND_ALPHA) | MOTE_DRAW_NO_DEPTH_WRITE; g_api->scene_add_tri(q[0], q[1], q[2], c, f); g_api->scene_add_tri(q[0], q[2], q[3], c, f);
    for (int k = 0; k < 4; k++) g_api->scene_add_line(q[k], q[(k + 1) & 3], 0xFFFF);
}
static void house_far(const House *h, float dist) {
    float x0 = h->x, x1 = h->x + h->w, z0 = h->z, z1 = h->z + h->d, y0 = h->y, y1 = y0 + h->h; Vec3 p = V.pos;
    if (p.x < x0 || p.x > x1) { float x = p.x < x0 ? x0 : x1; add_quad(v3(x, y0, z0), v3(x, y0, z1), v3(x, y1, z1), v3(x, y1, z0), lit(h->wall, v3(p.x < x0 ? -1 : 1, 0, 0), dist)); }
    if (p.z < z0 || p.z > z1) { float z = p.z < z0 ? z0 : z1; add_quad(v3(x0, y0, z), v3(x1, y0, z), v3(x1, y1, z), v3(x0, y1, z), lit(h->wall, v3(0, 0, p.z < z0 ? -1 : 1), dist)); }
    if (h->roof) { float m = (z0 + z1) * 0.5f, r = y1 + h->d * 0.4f; add_quad(v3(x0, y1, z0), v3(x1, y1, z0), v3(x1, r, m), v3(x0, r, m), lit(h->roof, v3(0, 0.78f, -0.62f), dist)); add_quad(v3(x0, y1, z1), v3(x1, y1, z1), v3(x1, r, m), v3(x0, r, m), lit(h->roof, v3(0, 0.78f, 0.62f), dist));
        add_tri(v3(x0, y1, z0), v3(x0, y1, z1), v3(x0, r, m), lit(h->wall, v3(-1, 0, 0), dist)); add_tri(v3(x1, y1, z0), v3(x1, y1, z1), v3(x1, r, m), lit(h->wall, v3(1, 0, 0), dist)); }
    else if (p.y > y1) add_quad(v3(x0, y1, z0), v3(x1, y1, z0), v3(x1, y1, z1), v3(x0, y1, z1), lit(h->wall, v3(0, 1, 0), dist));
}
NOINL void build_draw(void) {
    for (int k = 0; k < g_nhouse; k++) { const House *h = &g_house[k]; Vec3 c = v3(h->x + h->w / 2, h->y + h->h / 2, h->z + h->d / 2); float r = sqrtf(h->w * h->w + h->d * h->d) * 0.5f + h->h * 0.5f, d = v3_len(v3_sub(c, V.pos)); { float ex = fmaxf(fmaxf(h->x - V.pos.x, V.pos.x - h->x - h->w), 0), ez = fmaxf(fmaxf(h->z - V.pos.z, V.pos.z - h->z - h->d), 0), e = sqrtf(ex * ex + ez * ez); s_near[k] = e < 20 ? 2 : d - r < 50; } if (!s_near[k] && d < V.fog1 && in_view(c, r)) house_far(h, d); }
    for (int bz = 0; bz < 40; bz++) for (int bx = 0; bx < 40; bx++) { if (s_head[bz * 40 + bx] == NIL) continue; float x = bx * 16.0f - WORLD + 8 - V.pos.x, z = bz * 16.0f - WORLD + 8 - V.pos.z; if (x * x + z * z > 130 * 130) continue; if (x * V.b.r[2].x + z * V.b.r[2].z < -26) continue;
        for (int i = s_head[bz * 40 + bx]; i != NIL; i = g_pc[i].next) { const Piece *p = &g_pc[i]; if (p->house != 255) { int q = s_near[p->house]; if (!q) continue;
                if (q == 1) {                      /* from outside: only the shell on your side, its windows dark */
                    const House *h = &g_house[p->house]; if (p->kind == P_FLOOR && ypos(p->y) < h->y + h->h - 0.5f) continue; if (p->kind == P_RAMP && ypos(p->y) < h->y + h->h - 0.5f) continue;
                    if (p->kind == P_WX) { float x = cellpos(p->cx); if (x < h->x + 1 ? V.pos.x > x : V.pos.x < x) continue; } if (p->kind == P_WZ) { float z = cellpos(p->cz); if (z < h->z + 1 ? V.pos.z > z : V.pos.z < z) continue; } } }
            s_glass = p->house != 255 && s_near[p->house] == 1; Vec3 c = v3(cellpos(p->cx) + 2, ypos(p->y) + 1.6f, cellpos(p->cz) + 2); if (in_view(c, 2.8f)) piece_draw(p, v3_len(v3_sub(c, V.pos))); } }
}

/* ------------------------------------------------------------ the towns */
static uint32_t s_r; static uint32_t nx(void) { return s_r = hash32(s_r + 0x9E3779B9u); }
/* a house: w by d cells, floors, wall paint, roof paint (0: flat), a door towards the side given */
static void house(int cx, int cz, int w, int d, int fl, int paint, int roof, int y) {
    if (g_nhouse >= NHOUSE) return; int id = g_nhouse, hp = paint == 5 || paint == 6 ? 240 : 160; House *h = &g_house[g_nhouse++];
    h->x = cellpos(cx); h->z = cellpos(cz); h->w = w * CELL; h->d = d * CELL; h->y = ypos(y); h->h = fl * STOREY; h->floors = (uint8_t)fl; h->wall = PAINT[paint]; h->roof = roof ? PAINT[roof] : 0;
    int ds = nx() & 3, dc = 0;
    for (int f = 0; f < fl; f++) { int fy = y + f * 8;
        for (int k = 0; k < w; k++) { build_add(P_WZ, cx + k, cz, fy, f == 0 && ds == 0 && k == w / 2 ? W_DOOR : (nx() % 5 < 3 ? W_WINDOW : W_SOLID), paint, hp, id); build_add(P_WZ, cx + k, cz + d, fy, f == 0 && (ds == 1 || ds == 2) && k == w / 2 ? W_DOOR : (nx() % 5 < 3 ? W_WINDOW : W_SOLID), paint, hp, id); }
        for (int k = 0; k < d; k++) { build_add(P_WX, cx, cz + k, fy, f == 0 && (ds == 2 || ds == 0) && k == d / 2 ? W_DOOR : (nx() % 5 < 3 ? W_WINDOW : W_SOLID), paint, hp, id); build_add(P_WX, cx + w, cz + k, fy, f == 0 && (ds == 3 || ds == 1) && k == d / 2 ? W_DOOR : (nx() % 5 < 3 ? W_WINDOW : W_SOLID), paint, hp, id); }
        if (f + 1 < fl) { int sx = (f & 1) ? cx + w - 1 : cx; dc = sx; build_add(P_RAMP, sx, cz + (d > 2 ? 1 : 0), fy, 0, 1, 200, id);                 /* the stairs, and the floor above with a hole for them */
            for (int j = 0; j < d; j++) for (int i = 0; i < w; i++) if (!(cx + i == sx && j == (d > 2 ? 1 : 0))) build_add(P_FLOOR, cx + i, cz + j, fy + 8, 0, 0, hp, id); } }
    (void)dc; int ry = y + fl * 8;
    if (roof && d == 2) for (int k = 0; k < w; k++) { build_add(P_RAMP, cx + k, cz, ry, 0, roof, hp, id); build_add(P_RAMP, cx + k, cz + 1, ry, 2, roof, hp, id); }
    else { h->roof = 0; for (int j = 0; j < d; j++) for (int i = 0; i < w; i++) build_add(P_FLOOR, cx + i, cz + j, ry, 0, 8 | (roof ? roof : paint), hp, id); }
    if (g_nchest < NCHEST) { Chest *c = &g_chest[g_nchest++]; int top = fl - 1; c->p = v3(cellpos(cx + w - 1) + 2.4f, ypos(y + top * 8), cellpos(cz + d - 1) + 2.6f); c->yaw = (uint8_t)(nx() & 3); c->open = 0; if (top & 1 && w > 1) c->p.x = cellpos(cx) + 1.6f; }
}
void build_match(void) {
    memset(s_head, 0xFF, sizeof s_head); memset(s_sl, 0, sizeof s_sl); s_nlost = 0; s_nfall = s_ifall = 0; s_free = NIL; g_npc = 0; g_nhouse = 0; g_nchest = 0; s_r = 4242;
    for (int k = 0; k < NPLACE; k++) { const Place *P = &PLACE[k]; int cx = cellof(P->x), cz = cellof(P->z), y = yof(g_place_y[k]);
        switch (P->kind) {
        case 0: house(cx - 1, cz - 1, 2, 2, 5, 6, 5, y); house(cx - 9, cz - 7, 3, 3, 3, 1, 0, y); house(cx + 4, cz - 8, 3, 3, 3, 3, 0, y); house(cx - 9, cz + 3, 4, 2, 2, 2, 5, y); house(cx + 4, cz + 3, 3, 3, 3, 4, 0, y); house(cx - 3, cz + 6, 3, 2, 2, 7, 6, y); house(cx - 2, cz - 9, 3, 2, 2, 5, 2, y); house(cx + 8, cz - 2, 2, 3, 2, 1, 0, y); break;
        case 1: house(cx - 7, cz - 5, 5, 3, 1, 5, 0, y); house(cx + 1, cz - 6, 5, 3, 1, 3, 0, y); house(cx - 6, cz + 3, 4, 2, 2, 2, 5, y); house(cx + 2, cz + 2, 3, 3, 2, 6, 0, y); break;
        case 2: for (int i = 0; i < 6; i++) { static const int8_t O[6][2] = { { -8, -6 }, { -1, -8 }, { 5, -4 }, { -8, 2 }, { -1, 4 }, { 5, 3 } }; house(cx + O[i][0], cz + O[i][1], 3, 2, 1 + (i % 3 != 1), 1 + (i * 3 % 7), 1 + ((i * 2 + 5) % 7), y); } break;
        case 3: for (int i = 0; i < 5; i++) { static const int8_t O[5][2] = { { -8, -5 }, { 1, -7 }, { 5, 0 }, { -7, 3 }, { -1, 4 } }; house(cx + O[i][0], cz + O[i][1], 3, 2 + (i & 1), 1 + (i % 2), i & 1 ? 6 : 4, i & 1 ? 0 : 6, y); } break;
        case 4: house(cx - 3, cz - 1, 5, 2, 2, 6, 5, y); house(cx + 4, cz - 5, 2, 2, 1, 6, 5, y); house(cx - 6, cz - 6, 2, 2, 1, 6, 5, y); break;
        case 5: for (int i = 0; i < 5; i++) { static const int8_t O[5][2] = { { -6, -4 }, { 0, -6 }, { 4, -1 }, { -5, 3 }, { 1, 4 } }; house(cx + O[i][0], cz + O[i][1], 2, 2, 1, 6, 7, y); } break;
        case 6: house(cx - 6, cz - 6, 4, 2, 1, 5, 2, y); house(cx + 2, cz - 5, 2, 1, 1, 2, 0, y); house(cx + 3, cz - 2, 2, 1, 1, 3, 0, y); house(cx - 5, cz + 3, 2, 1, 1, 4, 0, y); house(cx - 5, cz + 3, 2, 1, 1, 2, 0, y + 9); house(cx + 1, cz + 3, 3, 3, 2, 5, 0, y); break;
        case 7: house(cx - 6, cz - 1, 3, 2, 2, 1, 2, y); house(cx - 6, cz + 4, 5, 2, 1, 2, 5, y); house(cx + 1, cz - 1, 2, 2, 3, 5, 5, y); break;
        case 8: house(cx - 1, cz - 1, 2, 2, 5, 1, 2, y); house(cx + 2, cz - 1, 2, 2, 1, 1, 2, y); break; } }
    /* lone cabins along the way, on any ground flat enough */
    for (int t = 0; t < 400 && g_nhouse < 54; t++) { float x = (float)((int)(nx() % 440) - 220), z = (float)((int)(nx() % 440) - 220), hh = land_h(x, z); int cx = cellof(x), cz = cellof(z); x = cellpos(cx); z = cellpos(cz); if (hh < 2.5f || hh > 32) continue;
        int ok = 1; for (int k = 0; k < NPLACE; k++) if (dist2d(v3(x, 0, z), v3(PLACE[k].x, 0, PLACE[k].z)) < PLACE[k].r + 26) ok = 0; for (int k = 0; k < g_nhouse; k++) if (dist2d(v3(x, 0, z), v3(g_house[k].x, 0, g_house[k].z)) < 46) ok = 0;
        float mn = 999, mxh = -999; for (int j = 0; j <= 2; j++) for (int i = 0; i <= 2; i++) { float q = land_h(x + i * 5, z + j * 4); mn = fminf(mn, q); mxh = fmaxf(mxh, q); } if (!ok || mxh - mn > 1.5f) continue;
        int y = yof(mxh) + 1; int id = g_nhouse; house(cx, cz, 2 + (nx() & 1), 2, 1, 1 + nx() % 7, 1 + nx() % 7, y); for (int j = 0; j < 2; j++) for (int i = 0; i < 3; i++) if (i < (int)(g_house[id].w / CELL)) build_add(P_FLOOR, cx + i, cz + j, y, 0, 0, 200, id); }
}
