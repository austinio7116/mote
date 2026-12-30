/* Islefall — guns, loot, chests, and the sparks they make. */
#include "paint.h"
#ifdef MOTE_HOST
#define EVENT(what, id) do { if (getenv("ISLE_LOG")) fprintf(stderr, "EV %s %s\n", what, (id) ? "bot" : "you"); } while (0)
#else
#define EVENT(what, id) do { } while (0)
#endif
#include "boom.h"
#include "glow.h"
const GunDef GUN[IT_LASTGUN + 1] = {
    { "PICKAXE",  20, 0.45f, 2.2f, 0,      0,    0,  1, 0, 1 }, { "PISTOL",   23, 0.27f, 62,  0.016f, 1.2f, 12, 1, 1, 0 }, { "SMG",      13, 0.085f, 42, 0.040f, 1.6f, 28, 1, 1, 1 }, { "RIFLE",    25, 0.17f, 95,  0.019f, 1.9f, 30, 1, 1, 1 },
    { "SHOTGUN",  10, 0.95f, 17,  0.070f, 2.3f, 5,  9, 2, 0 }, { "SNIPER",   95, 1.5f,  260, 0.0015f, 2.4f, 3, 1, 4, 0 }, { "LAUNCHER", 85, 1.3f, 130,  0.008f, 2.6f, 2,  1, 8, 0 },
    { "REVOLVER", 46, 0.60f, 80,  0.009f, 1.9f, 6,  1, 2, 0 }, { "BURST RIFLE", 25, 0.52f, 100, 0.013f, 2.0f, 24, 1, 1, 1 }, { "MACHINE GUN", 21, 0.115f, 80, 0.030f, 3.8f, 60, 1, 1, 1 }, { "CROSSBOW", 76, 1.0f, 110, 0.003f, 1.5f, 1, 1, 3, 0 },
};
uint8_t g_parts;                                            /* taken after each circle, for all your weapons, for this match */
GunDef gun_of(const Actor *a, int t) {
    GunDef g = GUN[t]; if (a != ME || !g_parts || !t) return g; if (g_parts & 1) g.mag = (uint8_t)(g.mag + (g.mag + 1) / 2); if (g_parts & 2) g.reload *= 0.6f; if (g_parts & 4) g.range *= 1.3f; if (g_parts & 8) g.dmg *= 1.12f; if (g_parts & 16) g.rate *= 0.85f; if (g_parts & 32) g.spread *= 0.5f; return g;
}
const float RARE[5] = { 1, 1.08f, 1.16f, 1.25f, 1.35f };
const uint16_t RARECOL[5] = { RGB(176, 184, 190), RGB(94, 206, 84), RGB(64, 156, 250), RGB(190, 96, 246), RGB(255, 180, 40) };
Loot g_loot[NLOOT]; Chest g_chest[NCHEST]; int g_nchest; float g_shake;
typedef struct { Vec3 a, b; float t; uint16_t col; uint8_t kind, who; } Trace; static Trace s_tr[20]; static int s_ntr;
typedef struct { Vec3 p, v; float t, max, size; uint16_t col; uint8_t kind; } Part; static Part s_pt[70]; static int s_npt;      /* 0 a bit of stuff, 1 fire, 2 glow */
typedef struct { Vec3 p, v; float t, dmg; uint8_t on, from, nade; } Rocket; static Rocket s_rk[10];
Drop g_drop[2]; Pad g_pad[10]; static float s_dropt; static int s_ndrop;
static Part *part(int kind, Vec3 p, Vec3 v, float t, float size, uint16_t c) { Part *q = &s_pt[s_npt]; s_npt = (s_npt + 1) % 70; q->kind = (uint8_t)kind; q->p = p; q->v = v; q->t = q->max = t; q->size = size; q->col = c; return q; }
void fx_puff(Vec3 p, float size, uint16_t col, int n) { for (int i = 0; i < n; i++) part(0, v3_add(p, v3(srnd() * size * 0.5f, srnd() * size * 0.5f, srnd() * size * 0.5f)), v3(srnd() * 3, 2 + frnd() * 3, srnd() * 3), 0.4f + frnd() * 0.4f, 0.10f + 0.10f * frnd(), i & 1 ? col : mix565(col, 0xFFFF, 10)); }
void fx_boom(Vec3 p, float size) { part(1, p, v3(0, 1, 0), 0.45f, size * 2, 0xFFFF); part(2, p, v3(0, 0, 0), 0.15f, size * 3, 0xFFFF); fx_puff(p, size, RGB(255, 180, 70), 8); float d = v3_len(v3_sub(p, ME->pos)); if (d < 30) g_shake += 1.6f * (1 - d / 30); }
Item loot_roll(int good) {
    Item it = { 0, 0, 0 }; int r = rnd() % 100, q = rnd() % 100 + good * 14; it.rare = (uint8_t)(q < 48 ? 0 : q < 76 ? 1 : q < 94 ? 2 : q < 109 ? 3 : 4); if (it.rare > 4) it.rare = 4;
    it.type = (uint8_t)(r < 14 ? IT_PISTOL : r < 30 ? IT_SMG : r < 47 ? IT_RIFLE : r < 63 ? IT_SHOTGUN : r < 72 ? IT_REVOLVER : r < 82 ? IT_BURST : r < 88 ? IT_LMG : r < 92 ? IT_CROSSBOW : r < 97 ? IT_SNIPER : IT_LAUNCHER); if ((it.type == IT_SNIPER || it.type == IT_LAUNCHER || it.type == IT_LMG) && it.rare < 2) it.rare = 2; else if (it.type >= IT_REVOLVER && it.rare < 1) it.rare = 1; it.n = GUN[it.type].mag; return it;
}
void loot_drop(Vec3 p, Item it) { static int nx; int i = -1; for (int k = 0; k < NLOOT; k++) if (!g_loot[k].on) { i = k; break; } if (i < 0) { i = nx; nx = (nx + 1) % NLOOT; } Loot *l = &g_loot[i]; l->p = p; l->it = it; l->age = 0; l->on = 1; float g = fmaxf(fmaxf(land_h(p.x, p.z), 0), build_support(p, p.y)); l->p.y = g; }
static Item small(void) { Item it = { 0, 0, 0 }; int r = rnd() % 10; if (r < 4) { it.type = IT_AMMO; it.n = 36; } else if (r < 6) { it.type = IT_MATS; it.n = 40; } else if (r < 7) { it.type = IT_MEDKIT; it.n = 1; } else if (r < 8) { it.type = IT_GRENADE; it.n = 2; } else if (r < 9 || (rnd() & 1)) { it.type = IT_SHIELD; it.n = 2; } else { it.type = IT_PAD; it.n = 1; } return it; }
void fight_match(void) {
    memset(g_loot, 0, sizeof g_loot); memset(s_pt, 0, sizeof s_pt); memset(s_tr, 0, sizeof s_tr); memset(s_rk, 0, sizeof s_rk); memset(g_drop, 0, sizeof g_drop); memset(g_pad, 0, sizeof g_pad); s_dropt = 35; s_ndrop = 0; g_shake = 0;
    for (int k = 0; k < g_nhouse; k++) { const House *h = &g_house[k]; int n = 1 + h->floors / 2 + (rnd() & 1); for (int j = 0; j < n; j++) { int f = rnd() % h->floors; Vec3 p = v3(h->x + 1.3f + frnd() * (h->w - 2.6f), h->y + f * STOREY + 0.3f, h->z + 1.3f + frnd() * (h->d - 2.6f)); loot_drop(p, rnd() % 5 < 3 ? loot_roll(0) : small()); loot_drop(v3_add(p, v3(0.7f, 0, 0.2f)), small()); }
        { float s = rnd() & 1 ? -2.2f : h->d + 2.2f; Vec3 p = v3(h->x + frnd() * h->w, h->y + 0.3f, h->z + s); if (land_h(p.x, p.z) > 0.3f) loot_drop(p, rnd() % 5 < 3 ? loot_roll(0) : small()); } }
}
/* ------------------------------------------------------------ supply drops and launch pads */
void drop_send(Vec3 p, float height) { int k = g_drop[0].on ? 1 : 0; Drop *d = &g_drop[k]; deco_clear(p.x, p.z, 3); d->gy = fmaxf(land_h(p.x, p.z), build_support(p, p.y + 40)); d->p = v3(p.x, d->gy + height, p.z); d->on = 1; }
static NOINL void drops_update(float dt) {
    if (g_zone.phase >= 0 && s_ndrop < 5 && (s_dropt -= dt) <= 0) { s_dropt = 50;       /* somewhere open, inside where the haze will stop */
        for (int k = 0; k < 16; k++) { float an = frnd() * 6.283f, r = g_zone.nr * 0.75f * sqrtf(frnd()); Vec3 p = v3(g_zone.nx + cosf(an) * r, 0, g_zone.nz + sinf(an) * r); p.y = land_h(p.x, p.z); if (p.y < 0.6f || build_support(p, p.y + 40) > -50) continue; drop_send(p, 72); EVENT("drop", 1); s_ndrop++; hud_msg("SUPPLY DROP COMING DOWN", 3); sfx_in(SX_TASK, 0.8f, -5, 0); break; } }
    for (int i = 0; i < 2; i++) { Drop *d = &g_drop[i]; if (d->on == 1) { d->p.y -= 5 * dt; if (d->p.y <= d->gy) { d->p.y = d->gy; d->on = 2; sfx_at(SX_CRASH, d->p, 1); fx_puff(d->p, 2.5f, RGB(230, 220, 190), 8); } } else if (d->on == 2) d->p.y = fmaxf(land_h(d->p.x, d->p.z), build_support(d->p, d->p.y + 0.1f)); }
    for (int i = 0; i < 10; i++) { Pad *q = &g_pad[i]; if (!q->on) continue; if (q->t > 0) q->t -= dt; q->p.y = fmaxf(fmaxf(land_h(q->p.x, q->p.z), -0.9f), build_support(q->p, q->p.y + 0.1f)); if (q->t > 0) continue;
        for (int k = 0; k < NACT; k++) { Actor *a = &g_a[k]; if (a->st != A_GROUND || a->mt > 0 || dist2d(a->pos, q->p) > 1.0f || fabsf(a->pos.y - q->p.y) > 0.6f) continue; EVENT("launch", a->id); a->vel.y = 34; a->pos.y += 0.1f; a->grounded = 0; a->lift = 1; a->use = 0; q->t = 0.5f; sfx_at(SX_PAD, q->p, 1); fx_puff(q->p, 1.6f, RGB(110, 210, 255), 9); if (a == ME && g_api->rumble) g_api->rumble(0.8f, 160); } }
    static int lc; for (int k = 0; k < 10; k++) { lc = (lc + 1) % NLOOT; Loot *l = &g_loot[lc]; if (l->on) { float y = fmaxf(fmaxf(land_h(l->p.x, l->p.z), 0), build_support(l->p, l->p.y + 0.1f)); if (y < l->p.y - 0.05f) l->p.y = y; } }       /* what lay on a floor that has gone comes down too */
    static int cc; if (g_nchest) { cc = (cc + 1) % g_nchest; Chest *c = &g_chest[cc]; float y = fmaxf(land_h(c->p.x, c->p.z), build_support(c->p, c->p.y + 0.1f)); if (y < c->p.y - 0.05f) c->p.y = y; }
}
int pad_place(Actor *a, float ahead) {
    Item *it = &a->inv[a->slot]; if (it->type != IT_PAD || a->swim || !a->grounded || a->mt > 0) return 0; Vec3 f = yaw_frame(a->yaw).r[2], o = v3_add(a->pos, v3(0, 0.7f, 0)); if (world_ray(o, f, ahead + 0.7f, 0) < ahead + 0.6f) ahead = 0; Vec3 p = v3_add(a->pos, v3_scale(f, ahead)); p.y = fmaxf(land_h(p.x, p.z), build_support(p, a->pos.y)); if (p.y < -0.5f) return 0;
    static int nx; int k = -1; for (int i = 0; i < 10; i++) if (!g_pad[i].on) { k = i; break; } if (k < 0) { k = nx; nx = (nx + 1) % 10; } g_pad[k].p = p; g_pad[k].on = 1; g_pad[k].t = 0.35f; if (!--it->n) it->type = 0; sfx_at(SX_TAKEGUN, p, 0.9f); return 1;
}
int drop_wanted(const Actor *a, float reach, Vec3 *to) { for (int i = 0; i < 2; i++) { const Drop *d = &g_drop[i]; if (!d->on) continue; float l = dist2d(d->p, a->pos); if (l < 45 || (l < reach && (a->id * 7 + s_ndrop) % 5 < 2)) { *to = v3(d->p.x, d->gy, d->p.z); return 1; } } return 0; }
static NOINL void drops_draw(void) {
    for (int i = 0; i < 2; i++) { const Drop *d = &g_drop[i]; if (!d->on) continue; float l = v3_len(v3_sub(d->p, V.pos)); uint16_t c = view_fog(RGB(90, 210, 255), l * 0.5f); g_api->scene_add_line(v3(d->p.x, d->gy, d->p.z), v3(d->p.x, d->gy + 60, d->p.z), c); g_api->scene_add_line(v3(d->p.x + 0.12f, d->gy, d->p.z), v3(d->p.x + 0.12f, d->gy + 60, d->p.z), c);
        if (l > 260 || !in_view(v3_add(d->p, v3(0, 2, 0)), 3)) continue; float sw = d->on == 1 ? 0.12f * sinf(g_time * 1.7f) : 0; Mat3 b = roll_frame(yaw_frame(0.4f), sw); crate_frame(d->p, &b); if (d->on == 1) { drop_chute(d->p, &b); }
        else if (l < 60) g_api->scene_add_billboard(v3_add(d->p, v3(0, 0.9f, 0)), &glow_img, 0, 0, 0, 0, 2.6f + 0.4f * sinf(g_time * 4), MOTE_BLEND_ADD); }
    for (int i = 0; i < 10; i++) { const Pad *q = &g_pad[i]; if (!q->on || v3_len(v3_sub(q->p, V.pos)) > 70 || !in_view(q->p, 1.5f)) continue; Mat3 b = { { v3(0, 1, 0), v3(0, 0, 1), v3(1, 0, 0) } }; g_lmin = 0.2f; thing_draw(IT_PAD, v3_add(q->p, v3(0, 0.05f + (q->t > 0 ? q->t * 0.5f : 0), 0)), &b, 1.5f); g_lmin = 0; }
}
static int give(Actor *a, Item *it) {                /* into a pocket if it goes; 1 taken */
    if (it->type == IT_AMMO) { a->ammo = (int16_t)(a->ammo + it->n > 400 ? 400 : a->ammo + it->n); return 1; }
    if (it->type == IT_MATS) { a->mats = (int16_t)(a->mats + it->n > 500 ? 500 : a->mats + it->n); return 1; }
    if (!IS_GUN(it->type)) for (int k = 0; k < NSLOT; k++) if (a->inv[k].type == it->type && a->inv[k].n < 5) { a->inv[k].n += it->n; if (a->inv[k].n > 5) a->inv[k].n = 5; return 1; }
    for (int k = 0; k < NSLOT; k++) if (!a->inv[k].type) { a->inv[k] = *it; if (IS_GUN(it->type) && !IS_GUN(a->inv[a->slot].type)) a->slot = (uint8_t)k; if (!a->inv[a->slot].type) a->slot = (uint8_t)k; return 1; }
    return 0;
}
int loot_take(Actor *a, int player) {
    int offer = -1; float bd = 9;
    for (int i = 0; i < NLOOT; i++) { Loot *l = &g_loot[i]; if (!l->on) continue; float dx = l->p.x - a->pos.x, dz = l->p.z - a->pos.z, d = dx * dx + dz * dz; if (d > 1.7f * 1.7f || fabsf(l->p.y - a->pos.y) > 1.5f || l->age < 0.35f) continue;
        if (IS_GUN(l->it.type)) { int done = 0; for (int k = 0; k < NSLOT; k++) if (a->inv[k].type == l->it.type) { done = 2; if (a->inv[k].rare < l->it.rare) { Item o = a->inv[k]; a->inv[k] = l->it; l->it = o; l->age = -4; done = 1; } break; }     /* the same kind but better: simply traded up */
            if (done == 1) { if (player) sfx(SX_TAKEGUN, 1); continue; } if (done == 2) { if (l->it.n) { a->ammo = (int16_t)(a->ammo + l->it.n * GUN[l->it.type].cost); l->it.n = 0; if (player) sfx(SX_AMMO, 0.9f); } continue; }      /* one you have already: its rounds are yours */ }
        if (give(a, &l->it)) { l->on = 0; if (player) sfx(IS_GUN(l->it.type) ? SX_TAKEGUN : l->it.type == IT_AMMO ? SX_AMMO : SX_TAKE, 1); } else if (player && d < bd) { bd = d; offer = i; } }
    for (int i = 0; i < g_nchest; i++) { Chest *c = &g_chest[i]; if (c->open || fabsf(c->p.y - a->pos.y) > 1.6f || dist2d(c->p, a->pos) > 1.9f) continue; c->open = 1; if (player) ev_chest(); sfx_at(SX_CHEST, c->p, 1); fx_puff(v3_add(c->p, v3(0, 0.6f, 0)), 0.8f, RGB(255, 220, 90), 10);
        float an = c->yaw * 1.571f; for (int k = 0; k < 3; k++) { float q = an + (k - 1) * 0.8f; Vec3 p = v3_add(c->p, v3(sinf(q) * 1.1f, 0.4f, cosf(q) * 1.1f)); loot_drop(p, k == 1 ? loot_roll(1) : small()); } }
    for (int i = 0; i < 2; i++) { Drop *d = &g_drop[i]; if (d->on != 2 || dist2d(d->p, a->pos) > 2.2f || fabsf(d->p.y - a->pos.y) > 1.8f) continue; EVENT("crate", a->id); d->on = 0; sfx_at(SX_CHEST, d->p, 1); fx_puff(v3_add(d->p, v3(0, 1, 0)), 1.6f, RGB(255, 200, 70), 14);       /* a gold gun, always */
        static const uint8_t T[7] = { IT_RIFLE, IT_SHOTGUN, IT_BURST, IT_LMG, IT_SNIPER, IT_LAUNCHER, IT_CROSSBOW }; Item g = { T[rnd() % 7], 4, 0 }, e[3] = { { IT_SHIELD, 0, 3 }, { IT_PAD, 0, 2 }, { IT_AMMO, 0, 80 } }; g.n = GUN[g.type].mag; loot_drop(v3_add(d->p, v3(0, 0.3f, 0)), g); for (int k = 0; k < 3; k++) loot_drop(v3_add(d->p, v3(sinf(k * 2.09f) * 1.2f, 0.4f, cosf(k * 2.09f) * 1.2f)), e[k]); }
    return offer;
}
void loot_swap(Actor *a, int li) { Loot *l = &g_loot[li]; if (!l->on) return; Item o = a->inv[a->slot]; a->inv[a->slot] = l->it; a->reload = 0; if (o.type) { l->it = o; l->age = -0.5f; } else l->on = 0; sfx(SX_TAKEGUN, 1); }
/* ------------------------------------------------------------ shooting */
static void hit_actor(Actor *v, Vec3 p, float dmg, int from, int head) {
    float k = 1; if (from > 0 && v == ME) k = g_diff == 0 ? (g_land == 2 ? 0.4f : 0.5f) : g_diff == 1 ? 1.15f : 1.35f; else if (from > 0) k = 0.42f; int sh = v->sh > 0; actor_hurt(v, dmg * k, from, head); for (int i = 0; i < 4; i++) part(0, p, v3(srnd() * 4, 1 + frnd() * 3, srnd() * 4), 0.25f + frnd() * 0.2f, 0.035f + 0.03f * frnd(), sh ? RGB(110, 210, 255) : RGB(214, 60, 40));
    if (from == 0) { if (head) ev_head(); { extern float g_stop; g_stop = head ? 0.07f : 0.035f; if (v->st == A_OUT) g_stop = 0.10f; if (g_api->rumble) g_api->rumble(head ? 0.7f : 0.35f, 50); if (sh && v->sh <= 0) { fx_puff(actor_chest(v), 1.0f, RGB(150, 226, 255), 9); sfx(SX_GLASS, 0.7f); } } g_hitmark = head ? 0.3f : 0.18f; hud_dmg(v3_add(v->pos, v3(0, 2, 0)), (int)(dmg + 0.5f), head ? 1 : sh ? 4 : 3); sfx(head ? SX_HEAD : SX_BODY, head ? 1 : 0.85f); }
}
static uint32_t rnd_s(void) { static uint32_t r = 0x9E3779B9u; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }      /* chance for sounds only */
static void near_miss(Vec3 o, Vec3 d, float t) {      /* a shot that passes your head */
    const Vec3 q = v3_sub(v3_add(ME->pos, v3(0, 1.6f, 0)), o); const float s = v3_dot(q, d); if (s < 4 || s > t + 1) return; const float m = v3_len(v3_sub(q, v3_scale(d, s))); if (m < 1.8f) sfx_in(SX_WHIZ, 1 - m * 0.3f, 0, 0);
}
static void ray_shot(Actor *a, Vec3 o, Vec3 d, const GunDef *g, float dmg, float len, int show) {
    int pc; float t = world_ray(o, d, len, &pc); int who = -1, head = 0;
    for (int i = 0; i < NACT; i++) { Actor *v = &g_a[i]; float q; int h; if (v == a || v->st == A_OUT || v->st == A_PLANE) continue; if (actor_ray(v, o, d, t, &q, &h)) { t = q; who = i; head = h; } }
    if (who >= 0 && deco_blocks(o, d, t)) who = -1;
    if (show) build_glass(o, d, t); if (show && a != ME && who != 0 && ME->st == A_GROUND && a->inv[a->slot].type != IT_CROSSBOW) near_miss(o, d, t);
    Vec3 p = v3_add(o, v3_scale(d, t)); if (show && len > 3) { Trace *r = &s_tr[s_ntr]; s_ntr = (s_ntr + 1) % 20; r->who = a->id; r->b = p; r->t = 0.07f; r->kind = a->inv[a->slot].type; r->col = r->kind == IT_CROSSBOW ? RGB(206, 200, 184) : r->kind == IT_SNIPER ? RGB(255, 250, 226) : RGB(255, 226, 150); }
    if (who >= 0) { float fall = clampf(1.25f - t / g->range * 0.6f, 0.4f, 1); hit_actor(&g_a[who], p, dmg * fall * (head ? 1.7f : 1), a->id, head); }
    else if (pc >= 0) { if (show) { const int st = (g_pc[pc].look & 7) & 1; sfx_at(st ? SX_BSTONE : SX_BWOOD, p, 1); if (st && !(rnd_s() & 7)) sfx_at(SX_RICO, p, 0.8f); } build_damage(pc, dmg * (a == ME ? 1.0f : 0.8f)); if (a == ME) g_hitmark = 0.08f; if (rnd() & 1) fx_puff(p, 0.3f, RGB(230, 190, 130), 2); } else if (t < len - 0.1f && (rnd() & 1)) fx_puff(p, 0.2f, land_mapcol(p.x, p.z), 2);
}
int gun_fire(Actor *a, Vec3 aim) {
    Item *it = &a->inv[a->slot]; if (!IS_GUN(it->type) || a->cd > 0 || a->reload > 0 || a->use > 0 || a->swim || a->mt > 0) return 0; const GunDef gd = gun_of(a, it->type), *g = &gd;
    if (!it->n) { if (a->ammo >= g->cost) { a->reload = g->reload; if (a == ME) sfx(SX_DRY, 0.8f); } else if (a == ME) { hud_msg("NO AMMO", 0.8f); a->cd = 0.4f; sfx(SX_DRY, 1); } return 0; }
    it->n--; a->cd = g->rate; a->kick = 1; if (it->type == IT_BURST) { if (!a->burst) { a->burst = 3; a->baim = aim; } if (--a->burst) a->cd = 0.075f; } float mv = clampf(sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z) / 6, 0, 1), sp = g->spread * (1 + 0.6f * mv + (a->grounded ? 0 : 1.2f)) * (1 - 0.55f * a->focus); if (it->type == IT_SNIPER && a->focus < 0.4f) sp += 0.02f;
    static const uint8_t S[] = { SX_AXE, SX_PISTOL, SX_SMG, SX_RIFLE, SX_SHOTGUN, SX_SNIPER, SX_LAUNCH, SX_REVOLVER, SX_BURST, SX_LMG, SX_BOW }; if (a == ME) { sfx_in(S[it->type], g_parts & 64 ? 0.4f : 0.85f, g_parts & 64 ? -2 : 0, 0); if (it->type == IT_SHOTGUN && it->n) sfx_in(SX_PUMP, 0.9f, 0, 0.30f); if (it->type == IT_SNIPER && it->n) sfx_in(SX_SNBOLT, 1, 0, 0.45f); } else sfx_at(S[it->type], a->pos, 0.9f); Vec3 o = actor_eye(a); { static const uint8_t FL[11] = { 0, 26, 24, 34, 52, 58, 70, 40, 32, 38, 0 }; const int mute = a == ME && (g_parts & 64); if (FL[it->type] && !mute) part(3, o, v3(0, 0, 0), 0.06f, FL[it->type] * 0.01f, a->id); } if (a == ME) g_shake += g->dmg * g->pellets > 40 ? 0.5f : 0.12f;
    if (it->type != IT_CROSSBOW) for (int i = 1; i < NACT; i++) if (g_a[i].st == A_GROUND && &g_a[i] != a && dist2d(g_a[i].pos, a->pos) < (a == ME && (g_parts & 64) ? 18 : 55) && !g_a[i].heard) { g_a[i].heard = 2; if (g_a[i].foe < 0) g_a[i].foe = (int8_t)a->id; }
    Vec3 d = v3_norm(v3_sub(aim, o)); float dmg = g->dmg * RARE[it->rare];
    if (it->type == IT_LAUNCHER) { for (int k = 0; k < 10; k++) if (!s_rk[k].on) { s_rk[k].on = 1; s_rk[k].nade = 0; s_rk[k].p = v3_add(o, v3_scale(d, 0.8f)); s_rk[k].v = v3_scale(d, 38); s_rk[k].t = 4; s_rk[k].dmg = dmg; s_rk[k].from = a->id; break; } return 1; }
    for (int k = 0; k < g->pellets; k++) { Vec3 q = v3_norm(v3_add(d, v3(srnd() * sp, srnd() * sp, srnd() * sp))); ray_shot(a, o, q, g, dmg, g->range * 1.5f, k < 4); }
    return 1;
}
void grenade_throw(Actor *a, Vec3 to, int aimed) {
    Item *it = &a->inv[a->slot]; if (it->type != IT_GRENADE || a->cd > 0 || a->mt > 0) return; Vec3 o = v3_add(actor_eye(a), v3_scale(yaw_frame(a->yaw).r[0], 0.3f)), d = v3_sub(to, o); float D = sqrtf(d.x * d.x + d.z * d.z), T = 0.55f + D * 0.032f; if (D > 34) { d = v3_scale(d, 34 / D); T = 1.6f; } (void)aimed;
    for (int k = 0; k < 10; k++) if (!s_rk[k].on) { Rocket *r = &s_rk[k]; r->on = r->nade = 1; r->p = o; r->v = v3(d.x / T, (d.y + 7 * T * T) / T, d.z / T); r->t = 2.1f; r->dmg = 90; r->from = a->id; a->cd = 0.8f; a->swing = 1; if (!--it->n) it->type = 0; sfx_at(SX_PIN, o, 1); return; }
}
void actor_swing(Actor *a) {
    if (a->swing > 0 || a->cd > 0) return; a->swing = 1; a->cd = 0.42f; Vec3 t; int c, k; Mat3 f = yaw_frame(a->yaw);
    for (int i = 0; i < NACT; i++) { Actor *v = &g_a[i]; if (v == a || v->st != A_GROUND) continue; Vec3 d = v3_sub(v->pos, a->pos); if (v3_len(d) < 2.3f && v3_dot(d, f.r[2]) > 0.3f) { hit_actor(v, actor_chest(v), 20, a->id, 0); return; } }
    if (deco_near(a->pos, 1.6f, &t, &c, &k)) { int n = deco_hit(c, k); a->mats = (int16_t)(a->mats + n > 500 ? 500 : a->mats + n); fx_puff(t, 0.9f, k == 4 ? RGB(190, 194, 206) : RGB(120, 200, 80), 5); sfx_at(k == 4 ? SX_PICK : SX_AXE, t, 1); if (n >= 25 && k != 4) sfx_at(SX_TREE, t, 1); else if (n >= 25) sfx_at(SX_CRASH, t, 0.6f); if (a == ME) { ev_gather(n); hud_dmg(v3_add(t, v3(0, 0.8f, 0)), n, 1); g_shake += 0.15f; } return; }
    int pc; Vec3 o = v3_add(a->pos, v3(0, 1, 0)); if (build_ray(o, f.r[2], 2.4f, &pc) < 2.4f && pc >= 0) { build_damage(pc, 60); a->mats += 5; sfx_at(SX_AXE, o, 1); fx_puff(at(o, &f, v3(0, 0, 1.6f)), 0.5f, RGB(230, 190, 130), 4); }
}
int item_use(Actor *a, float dt) {
    Item *it = &a->inv[a->slot]; if (it->type != IT_MEDKIT && it->type != IT_SHIELD) return 0; int sh = it->type == IT_SHIELD; if (sh ? a->sh >= 100 : a->hp >= 100) { if (a == ME && a->use <= 0) hud_msg(sh ? "SHIELD IS FULL" : "HEALTH IS FULL", 0.6f); a->use = 0; return 0; }
    { const float u = a->use; if (sh) { if (u <= 0) sfx_at(SX_CORK, a->pos, 1); if (u < 0.45f && u + dt >= 0.45f) sfx_at(SX_GULP, a->pos, 1); if (u < 1.05f && u + dt >= 1.05f) sfx_at(SX_GULP, a->pos, 0.9f); } else { if (u <= 0) sfx_at(SX_TAKE, a->pos, 0.8f); if ((u < 0.5f && u + dt >= 0.5f) || (u < 1.9f && u + dt >= 1.9f)) sfx_at(SX_BANDAGE, a->pos, 1); if (u < 1.2f && u + dt >= 1.2f) sfx_at(SX_CLOTH, a->pos, 0.8f); } }
    a->use += dt; if (a->use >= (sh ? 1.8f : 3.0f)) { a->use = 0; if (sh) a->sh = fminf(100, a->sh + 40); else a->hp = 100; if (!--it->n) it->type = 0; if (a == ME) ev_heal(); sfx_at(sh ? SX_TAKE : SX_HEAL, a->pos, 1); fx_puff(actor_chest(a), 0.9f, sh ? RGB(104, 216, 226) : RGB(120, 214, 120), 7); part(4, a->pos, v3(0, 0, 0), 0.8f, (float)a->id, sh ? 6 : 8); } return 1;
}
static void reload_sound(const Actor *a, int t, float r0, float r1) {      /* what the hands do, each at its time; a: seconds left */
    const float R = gun_of(a, t).reload;
#define AT(s, id, v) if (r0 > (s) && r1 <= (s)) sfx_at(id, a->pos, v)
    if (t == IT_SHOTGUN) { const int n = 3; for (int k = 0; k < n; k++) AT(R * (0.85f - 0.24f * k), SX_SHELL, 1); AT(0.12f, SX_PUMP, 1); }
    else if (t == IT_REVOLVER) { AT(R * 0.95f, SX_CYL, 1); for (int k = 0; k < 3; k++) AT(R * (0.7f - 0.17f * k), SX_SHELL, 0.8f); AT(0.15f, SX_CYL, 1); }
    else if (t == IT_LAUNCHER) { AT(R * 0.9f, SX_BOLT, 0.9f); AT(R * 0.5f, SX_SHELL, 1); AT(0.2f, SX_MAGIN, 1); }
    else if (t == IT_CROSSBOW) { AT(R * 0.8f, SX_CLOTH, 0.9f); AT(0.2f, SX_BOLT, 0.8f); }
    else { AT(R * 0.93f, SX_MAGOUT, 1); AT(R * 0.42f, SX_MAGIN, 1); if (t == IT_SNIPER) { AT(0.25f, SX_BOLT, 1); } else AT(0.16f, SX_BOLT, 0.9f); }
#undef AT
}
void gun_tick(Actor *a, float dt) {
    if (a->cd > 0) a->cd -= dt; if (a->swing > 0) a->swing = fmaxf(0, a->swing - dt / 0.38f); if (a->flash > 0) a->flash -= dt * 5; if (a->kick > 0) a->kick = fmaxf(0, a->kick - dt * 8); if (a->heard > 0) a->heard = fmaxf(0, a->heard - dt);
    if (a->burst) { if (a->inv[a->slot].type != IT_BURST || a->reload > 0 || !a->inv[a->slot].n) a->burst = 0; else if (a->cd <= 0) gun_fire(a, a->baim); }
    Item *it = &a->inv[a->slot]; if (a->reload > 0) { if (!IS_GUN(it->type)) { a->reload = 0; return; } const float r0 = a->reload; a->reload -= dt; if (a == ME || dist2d(a->pos, ME->pos) < 12) reload_sound(a, it->type, r0, a->reload); if (a->reload <= 0) { const GunDef gd = gun_of(a, it->type), *g = &gd; int need = g->mag - it->n, can = a->ammo / g->cost; if (need > can) need = can; it->n += (uint8_t)need; a->ammo -= (int16_t)(need * g->cost); a->reload = 0; } }
}
extern int g_csee;
int see(const Actor *a, const Actor *b) { g_csee++; Vec3 o = actor_eye(a), d = v3_sub(actor_chest(b), o); float l = v3_len(d); if (l < 1) return 1; d = v3_scale(d, 1 / l); if (world_ray(o, d, l, 0) < l - 0.4f) { d = v3_norm(v3_sub(actor_eye(b), o)); if (world_ray(o, d, l, 0) < l - 0.4f) return 0; } return !deco_blocks(o, d, l); }
static void blast(Vec3 p, float dmg, int from) {
    fx_boom(p, 2.6f); sfx_at(SX_BOOM, p, 1); for (int i = 0; i < NACT; i++) { Actor *v = &g_a[i]; if (v->st != A_GROUND) continue; float d = v3_len(v3_sub(actor_chest(v), p)); if (d < 5) hit_actor(v, actor_chest(v), dmg * (1 - d / 6), from, 0); }
    for (int i = 0; i < g_npc; i++) if (g_pc[i].hp) { Vec3 c = v3(cellpos(g_pc[i].cx) + 2, ypos(g_pc[i].y) + 1.6f, cellpos(g_pc[i].cz) + 2); if (v3_len(v3_sub(c, p)) < 4.6f) build_damage(i, 170); }
}
NOINL void fight_update(float dt) {
    drops_update(dt);
#ifdef MOTE_HOST
    #include <time.h>
    struct timespec q0, q1; clock_gettime(CLOCK_MONOTONIC, &q0); build_update(dt); clock_gettime(CLOCK_MONOTONIC, &q1); static double mx; double us = (q1.tv_sec - q0.tv_sec) * 1e6 + (q1.tv_nsec - q0.tv_nsec) * 1e-3; if (us > mx + 5) { mx = us; if (getenv("ISLE_TIME")) fprintf(stderr, "COLLAPSE worst %.0f us\n", mx); }
#else
    build_update(dt);
#endif
    g_shake = fminf(2.5f, fmaxf(0, g_shake - dt * (1.5f + 4 * g_shake))); for (int i = 0; i < 20; i++) s_tr[i].t -= dt; for (int i = 0; i < NLOOT; i++) if (g_loot[i].on) g_loot[i].age += dt;
    for (int i = 0; i < 70; i++) { Part *q = &s_pt[i]; if (q->t <= 0) continue; q->t -= dt; q->p = v3_add(q->p, v3_scale(q->v, dt)); if (!q->kind) q->v.y -= 11 * dt; }
    for (int i = 0; i < 10; i++) { Rocket *r = &s_rk[i]; if (!r->on) continue; r->t -= dt;
        if (r->nade) { r->v.y -= 14 * dt; float sp = v3_len(r->v) + 1e-4f, st = sp * dt; Vec3 d = v3_scale(r->v, 1 / sp); float t = world_ray(r->p, d, st, 0); r->p = v3_add(r->p, v3_scale(d, fmaxf(0, t - 0.03f)));      /* it bounces, and goes off when its time is up */
            if (t < st - 1e-3f) { int flat = r->p.y - fmaxf(land_h(r->p.x, r->p.z), build_support(r->p, r->p.y)) < 0.25f; r->v = v3(r->v.x * (flat ? 0.5f : -0.35f), flat ? fabsf(r->v.y) * 0.35f : r->v.y, r->v.z * (flat ? 0.5f : -0.35f)); if (sp > 3) sfx_at(SX_BOUNCE, r->p, clampf(sp / 10, 0.35f, 1)); } if (r->t <= 0) { r->on = 0; blast(v3_add(r->p, v3(0, 0.3f, 0)), r->dmg, r->from); } continue; }
        r->v.y -= 5 * dt; float sp = v3_len(r->v), st = sp * dt; Vec3 d = v3_scale(r->v, 1 / sp); float t = world_ray(r->p, d, st, 0); int hit = t < st - 1e-3f || r->t <= 0;
        for (int k = 0; k < NACT; k++) { float q; int h; if (k != r->from && g_a[k].st == A_GROUND && actor_ray(&g_a[k], r->p, d, st + 0.3f, &q, &h)) hit = 1; } r->p = v3_add(r->p, v3_scale(d, t)); part(1, r->p, v3(0, 0.5f, 0), 0.25f, 0.6f, 0xFFFF); if (hit) { r->on = 0; blast(r->p, r->dmg, r->from); } }
}
NOINL static void flash_draw(Vec3 p, Vec3 d, float s, int k) {      /* a tongue of flame along the barrel and a star across it */
    Vec3 r = v3_norm(v3_cross(d, v3_sub(p, V.pos))), n = v3_norm(v3_cross(r, d)); const uint16_t hot = RGB(255, 246, 206), am = RGB(255, 178, 70); const float t = 0.4f + (k & 7) * 0.35f;
    g_api->scene_add_tri(v3_add(p, v3_scale(r, s * 0.24f)), v3_sub(p, v3_scale(r, s * 0.24f)), v3_add(p, v3_scale(d, s * 1.9f)), am, 0); g_api->scene_add_tri(v3_add(p, v3_scale(r, s * 0.13f)), v3_sub(p, v3_scale(r, s * 0.13f)), v3_add(p, v3_scale(d, s * 1.2f)), hot, 0);
    Vec3 x = V.b.r[0], y = V.b.r[1]; for (int i = 0; i < 4; i++) { float a = t + i * PI / 2, c = cosf(a), e = sinf(a); Vec3 u = v3_add(v3_scale(x, c), v3_scale(y, e)), w = v3_add(v3_scale(x, -e), v3_scale(y, c)); g_api->scene_add_tri(v3_add(p, v3_scale(w, s * 0.15f)), v3_sub(p, v3_scale(w, s * 0.15f)), v3_add(p, v3_scale(u, s * (i & 1 ? 0.7f : 1.0f))), i & 1 ? am : hot, 0); } (void)n;
}
void fight_draw(void) {
    drops_draw(); build_debris();
    for (int i = 0; i < NLOOT; i++) { const Loot *l = &g_loot[i]; if (!l->on) continue; float d = v3_len(v3_sub(l->p, V.pos)); if (d > 50 || !in_view(v3_add(l->p, v3(0, 0.5f, 0)), 1)) continue; loot_draw(l->it.type, l->it.rare, l->p, d, i); }
    for (int i = 0; i < g_nchest; i++) { const Chest *c = &g_chest[i]; if (c->open) continue; float d = v3_len(v3_sub(c->p, V.pos)); if (d > 60 || !in_view(c->p, 1)) continue; chest_draw(c->p, (c->yaw + 1) * 1.571f, 0); g_api->scene_add_billboard(v3_add(c->p, v3(0, 0.55f, 0)), &glow_img, 0, 0, 0, 0, clampf(0.55f + d * 0.075f, 0.9f, 3.2f) + 0.15f * sinf(g_time * 1.6f), MOTE_BLEND_ADD); }
    for (int i = 0; i < 20; i++) if (s_tr[i].t > 0) { Trace *r = &s_tr[i]; if (r->t > 0.069f) r->a = actor_muzzle(&g_a[r->who]); const float u = 1 - r->t / 0.07f, L = r->kind == IT_SNIPER ? 1 : r->kind == IT_CROSSBOW ? 0.18f : 0.55f, a = clampf(u * (1.3f - L * 0.5f), 0, 1), b = clampf(a + L, 0, 1); if (b > a) g_api->scene_add_line(v3_lerp(r->a, r->b, a), v3_lerp(r->a, r->b, b), r->col); }
    for (int i = 0; i < 10; i++) if (s_rk[i].on) { if (s_rk[i].nade) { { Mat3 b_ = pitch_frame(yaw_frame(i), g_time * 9); g_lmin = 0.3f; thing_draw(IT_GRENADE, s_rk[i].p, &b_, 1.1f); g_lmin = 0; } if (((int)(s_rk[i].t * 8)) & 1) g_api->scene_add_disc(v3_add(s_rk[i].p, v3(0, 0.2f, 0)), 0.09f, RGB(255, 60, 50)); } else g_api->scene_add_disc(s_rk[i].p, 0.16f, RGB(255, 140, 50)); }
    for (int i = 0; i < 70; i++) { const Part *q = &s_pt[i]; if (q->t <= 0) continue; { Vec3 e = v3_sub(q->p, V.pos); float near_ = v3_dot(e, V.b.r[2]); if (near_ < 0.4f || (q->kind != 1 && near_ < 1.4f)) continue; }      /* right in front of the camera a speck would fill the picture */
        float u = 1 - q->t / q->max; if (q->kind == 4) { rise_draw(g_a[(int)q->size].pos, u, q->col); continue; } if (q->kind == 3) { Vec3 fd, fp = hold_muzzle(&g_a[q->col], &fd); g_api->scene_add_billboard(fp, &glow_img, 0, 0, 0, 0, q->size * 1.8f, MOTE_BLEND_ADD); flash_draw(fp, fd, q->size * (1 - 0.4f * u), (int)(q - s_pt)); continue; } if (q->kind == 1) g_api->scene_add_billboard(q->p, &boom_img, (int)(u * 3.9f) * 32, 0, 32, 32, q->size * (0.6f + 0.6f * u), MOTE_BLEND_NONE); else if (q->kind == 2) g_api->scene_add_billboard(q->p, &glow_img, 0, 0, 0, 0, q->size, MOTE_BLEND_ADD); else g_api->scene_add_disc(q->p, q->size * (1 - u * 0.6f), q->col); }
}
