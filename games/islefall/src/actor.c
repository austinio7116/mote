/* Islefall — people: how they move, how they look, what happens when they are hit. */
#include "isle.h"
#include "models.h"
Actor g_a[NACT];
const Outfit OUTFIT[NOUTFIT] = {
    { "SCOUT",    0, 0, RGB(64, 150, 236),  RGB(60, 72, 110),  RGB(250, 110, 70),  RGB(246, 196, 150) },
    { "CROAK",    2, 0, RGB(110, 200, 80),  RGB(70, 110, 70),  RGB(120, 212, 88),  RGB(200, 140, 100) },
    { "APEX",     1, 0, RGB(236, 70, 70),   RGB(240, 240, 244), RGB(236, 70, 70),  RGB(230, 180, 140) },
    { "TINKER",   4, 1, RGB(250, 196, 60),  RGB(110, 80, 70),  RGB(150, 70, 60),   RGB(150, 98, 70) },
    { "BOLT",     3, 0, RGB(150, 160, 180), RGB(90, 96, 116),  RGB(230, 234, 240), RGB(150, 160, 180) },
    { "HARVEST",  5, 0, RGB(240, 236, 214), RGB(90, 130, 190), RGB(246, 214, 120), RGB(120, 78, 56) },
    { "NIGHTJAR", 1, 1, RGB(70, 60, 110),   RGB(44, 40, 66),   RGB(120, 90, 210),  RGB(200, 150, 120) },
    { "MARIGOLD", 4, 1, RGB(255, 130, 60),  RGB(250, 250, 250), RGB(255, 200, 70), RGB(246, 196, 160) },
    { "LARK",     6, 1, RGB(60, 196, 190),   RGB(50, 60, 100),  RGB(250, 206, 90),  RGB(250, 204, 164) },
    { "CORAL",    8, 1, RGB(255, 120, 130),  RGB(80, 90, 150),  RGB(120, 60, 110),  RGB(196, 134, 96) },
    { "PEPPER",   7, 1, RGB(214, 60, 74),    RGB(56, 60, 72),   RGB(60, 40, 44),    RGB(120, 78, 58) },
    { "DELTA",    6, 1, RGB(120, 140, 90),   RGB(110, 100, 80), RGB(200, 90, 50),   RGB(240, 190, 150) },
};
static const MoteModel *const HEAD[9] = { &head0, &head1, &head2, &head3, &head4, &head5, &head6, &head7, &head8 };
static const MoteModel *const ITEM[IT_N] = { &w_pick, &w_pistol, &w_smg, &w_rifle, &w_shotgun, &w_sniper, &w_launcher, &w_revolver, &w_burst, &w_lmg, &w_crossbow, &i_medkit, &i_shield, &i_grenade, &i_pad, &i_ammo, &i_mats };
static Vec3 s_wv[256];
NOINL void model_draw(const MoteModel *m, Vec3 pos, const Mat3 *b, const uint16_t *key, float scale) {
    static const uint16_t K[4] = { 0xF81F, 0x07FF, 0xFFE0, 0x07E0 }; float dist = v3_len(v3_sub(pos, V.pos));
    for (int i = 0; i < m->count; i++) { const Mesh *me = &m->chunks[i]; float s = me->scale * scale / 127; uint16_t c = me->color; if (key) for (int k = 0; k < 4; k++) if (c == K[k]) c = key[k];
        for (int v = 0; v < me->nverts; v++) s_wv[v] = at(pos, b, v3(me->verts[v].x * s, me->verts[v].y * s, me->verts[v].z * s));
        for (int f = 0; f < me->nfaces; f++) { const MeshFace *q = &me->faces[f]; Vec3 n = v3_scale(v3_add(v3_scale(b->r[0], q->nx), v3_add(v3_scale(b->r[1], q->ny), v3_scale(b->r[2], q->nz))), 1 / 127.0f);
            if (v3_dot(n, v3_sub(V.pos, s_wv[q->a])) > 0) add_tri(s_wv[q->a], s_wv[q->b], s_wv[q->c], lit(c, n, dist)); } }
}
void item_draw(int t, Vec3 p, float yaw, float sc) { Mat3 b = yaw_frame(yaw); if (t < IT_N) model_draw(ITEM[t], p, &b, 0, t == IT_PAD ? sc * 0.34f : sc); }
Vec3 actor_eye(const Actor *a) { return v3_add(a->pos, v3(0, 1.55f, 0)); }
Vec3 actor_chest(const Actor *a) { return v3_add(a->pos, v3(0, 1.15f, 0)); }
Vec3 actor_muzzle(const Actor *a) { Mat3 f = pitch_frame(yaw_frame(a->yaw), a->pitch); return at(v3_add(a->pos, v3(0, 1.32f, 0)), &f, v3(0.18f, 0, 0.85f)); }
void actor_spawn(int i, int outfit) { Actor *a = &g_a[i]; memset(a, 0, sizeof *a); a->id = (uint8_t)i; a->outfit = (uint8_t)outfit; a->hp = 100; a->st = A_PLANE; a->target = a->foe = -1; a->mats = 20; }

void actor_move(Actor *a, Vec3 want, int jump, float dt) {
    if (a->st == A_OUT || a->st == A_PLANE) return;
    int near = a == ME || dist2d(a->pos, ME->pos) < 125;
    if (a->st == A_FALL || a->st == A_GLIDE) {
        float g = fmaxf(land_h(a->pos.x, a->pos.z), 0), h = a->pos.y - g;
        if (a->st == A_FALL && h < 48) a->st = A_GLIDE;
        float vy = a->st == A_FALL ? -27 : -8; a->vel.y = approach(a->vel.y, vy, 40 * dt); a->vel.x = approach(a->vel.x, want.x * 2.0f, 22 * dt); a->vel.z = approach(a->vel.z, want.z * 2.0f, 22 * dt);
        { Vec3 q = v3_add(a->pos, v3_scale(a->vel, dt)); if (near) build_push(&q, a->pos.y, 0.42f); a->pos = q; } a->pos.x = clampf(a->pos.x, -300, 300); a->pos.z = clampf(a->pos.z, -300, 300);
        float s = near ? build_support(a->pos, a->pos.y) : -100; g = fmaxf(fmaxf(land_h(a->pos.x, a->pos.z), -0.9f), s);
        if (a->pos.y <= g) { a->pos.y = g; a->st = A_GROUND; a->vel = v3(0, 0, 0); a->land = 0.3f; if (a == ME) { sfx(SX_STEP, 1); g_shake += 0.4f; } }
        return;
    }
    if (a->mt > 0) {                                        /* climbing: up and over, then on */
        a->mt -= dt; float u = clampf(1 - a->mt / a->mdur, 0, 1); Vec3 p = v3_lerp(a->m0, a->m1, u * u * (3 - 2 * u)); float up = u < 0.5f ? lerpf(a->m0.y, a->mover, u * 2) : lerpf(a->mover, a->m1.y, (u - 0.5f) * 2); p.y = up; a->pos = p; a->grounded = 0; a->run = 0;
        if (a->mt <= 0) { a->mt = 0; a->pos = a->m1; Vec3 f = yaw_frame(a->yaw).r[2]; a->vel = v3(f.x * 3.5f, 0, f.z * 3.5f); a->land = 0.12f; } return; }
    if (a->lift) { if (a->grounded) a->lift = 0; else if (a->vel.y < 2) { a->lift = 0; if (a->pos.y - fmaxf(land_h(a->pos.x, a->pos.z), build_support(a->pos, a->pos.y)) > 3) { a->st = A_GLIDE; a->vel.y = 0; return; } } }
    float ground = land_h(a->pos.x, a->pos.z); a->swim = ground < -0.9f && a->pos.y < -0.4f; if (a->swim) want = v3_scale(want, 0.6f);
    float acc = a->grounded ? 46 : 16; a->vel.x = approach(a->vel.x, want.x, acc * dt); a->vel.z = approach(a->vel.z, want.z, acc * dt);
    a->vel.y -= 21 * dt; if (jump && a->grounded) { a->vel.y = 7.9f; a->grounded = 0; if (near) sfx_at(SX_JUMP, a->pos, 0.5f); }
    Vec3 p = v3_add(a->pos, v3_scale(a->vel, dt)); float feet = a->pos.y;
    if (near) { build_push(&p, feet, 0.42f); deco_push(&p, 0.4f); }
    float nh = land_h(p.x, p.z);
    if (nh - land_h(a->pos.x, a->pos.z) > 1.7f * (fabsf(p.x - a->pos.x) + fabsf(p.z - a->pos.z)) + 0.02f && nh > feet - 0.1f) { p.x = a->pos.x; p.z = a->pos.z; nh = land_h(p.x, p.z); }   /* too steep to climb */
    float s = near ? build_support(p, feet) : -100, g = fmaxf(fmaxf(nh, -0.9f), s);
    if (near && a->vel.y > 0 && p.y + 1.8f > build_ceiling(p, feet)) { a->vel.y = 0; p.y = a->pos.y; }
    int was = a->grounded; a->grounded = 0;
    if (p.y <= g || (was && a->vel.y <= 0 && p.y - g < 0.55f)) { if (!was && a->vel.y < -15) { float d = (-a->vel.y - 15) * 7; actor_hurt(a, d, -1, 0); } if (!was) a->land = 0.18f; p.y = g; a->vel.y = 0; a->grounded = 1; }
    p.x = clampf(p.x, -300, 300); p.z = clampf(p.z, -300, 300);
    float sp = sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z); a->run = approach(a->run, clampf(sp / 6, 0, 1), 6 * dt); float o = a->phase; a->phase += sp * dt * 1.55f; if (a->phase > 2 * PI) a->phase -= 2 * PI;
    if (a->grounded && ((o < PI) != (a->phase < PI)) && near) sfx_at(SX_STEP, p, a == ME ? 0.22f : 0.5f);
    a->pos = p; if (a->land > 0) a->land -= dt;
}
int actor_vault(Actor *a) {
    if (a->st != A_GROUND || a->mt > 0 || a->swim) return 0; Vec3 to; float over; int pc, k = build_vault(a->pos, yaw_frame(a->yaw).r[2], a->pos.y, &to, &over, &pc); if (!k) return 0;
    a->m0 = a->pos; a->m1 = to; a->mover = k == 1 ? over - 0.1f : over + 0.05f; a->mdur = a->mt = k == 1 ? 0.42f : 0.28f + 0.12f * clampf(over - a->pos.y, 0, 2); a->use = 0; if (k == 1) build_smash(pc); sfx_at(SX_JUMP, a->pos, 0.6f); return k;
}
int actor_ray(const Actor *a, Vec3 o, Vec3 d, float maxd, float *t, int *head) {     /* an upright post, a bigger head on top */
    float ox = o.x - a->pos.x, oz = o.z - a->pos.z, A = d.x * d.x + d.z * d.z; if (A < 1e-6f) return 0; float tc = -(ox * d.x + oz * d.z) / A; if (tc < 0 || tc > maxd) return 0;
    float dx = ox + d.x * tc, dz = oz + d.z * tc, y = o.y + d.y * tc - a->pos.y, r = dx * dx + dz * dz; int h = y > 1.42f && y < 1.95f && r < 0.24f * 0.24f;
    if (!h && (y < 0 || y > 1.55f || r > 0.36f * 0.36f)) return 0; *t = tc; *head = h; return 1;
}
int alive_count(void) { int n = 0; for (int i = 0; i < NACT; i++) n += g_a[i].st != A_OUT; return n; }
void actor_hurt(Actor *a, float dmg, int from, int head) {
    if (a->st == A_OUT || a->st == A_PLANE) return; (void)head;
    float s = fminf(a->sh, dmg); if (from == -2) s = 0; a->sh -= s; a->hp -= dmg - s; a->flash = 1; a->heard = 3; if (from >= 0 && from != a->id) a->foe = (int8_t)from;
    if (a == ME) { g_shake += 0.3f + dmg * 0.012f; a->use = 0; if (from != -2) sfx(SX_HIT, 0.9f); if (g_api->rumble) g_api->rumble(clampf(dmg / 40, 0.2f, 1), 90); }
    if (a->hp > 0.01f) return;
#ifdef MOTE_HOST
    if (getenv("ISLE_LOG")) fprintf(stderr, "KO %s %s\n", from == -1 ? "fall" : from == -2 ? "haze" : dmg > 900 ? "far" : "fight", from == 0 || a == ME ? "you" : "bots");
#endif
    a->hp = 0; a->place = (uint8_t)alive_count(); a->st = A_OUT; hud_feed(from >= 0 ? from : -1, a->id); sfx_at(SX_DOWN, a->pos, 1); fx_puff(actor_chest(a), 1.2f, OUTFIT[a->outfit].top, 8);
    if (from >= 0 && from != a->id) { g_a[from].kills++; g_a[from].sh = fminf(100, g_a[from].sh + 25); if (from == 0) { hud_msg("KNOCKED OUT!  +25 SHIELD", 1.6f); } }
    for (int k = 0; k < NSLOT; k++) if (a->inv[k].type) { float an = k * 1.6f; loot_drop(v3_add(a->pos, v3(cosf(an) * 0.9f, 0.4f, sinf(an) * 0.9f)), a->inv[k]); a->inv[k].type = 0; }
    Item am = { IT_AMMO, 0, 40 }, mt = { IT_MATS, 0, 40 }; loot_drop(v3_add(a->pos, v3(0.3f, 0.4f, 0)), am); loot_drop(v3_add(a->pos, v3(-0.4f, 0.4f, 0.3f)), mt);
}
/* ------------------------------------------------------------ drawing: joints worked out from the run, the aim, the fall */
static void limb(const MoteModel *up, const MoteModel *lo, Vec3 j, const Mat3 *u, const Mat3 *l, float len, const uint16_t *k) { model_draw(up, j, u, k, 1); model_draw(lo, v3_add(j, v3_scale(u->r[1], -len)), l, k, 1); }
static NOINL void figure(const Outfit *o, Vec3 pos, float yaw, float pitch, float phase, float run, int air, float crouch, int item, float swing, float kick, float flash) {
    uint16_t key[4] = { o->top, o->pants, o->hat, o->skin }; if (flash > 0) for (int k = 0; k < 4; k++) key[k] = mix565(key[k], 0xFFFF, (int)(clampf(flash, 0, 1) * 24));
    Mat3 B = yaw_frame(yaw); float s = sinf(phase), bob = fabsf(cosf(phase)) * 0.06f * run; float dist = v3_len(v3_sub(pos, V.pos));
    Vec3 hip = v3_add(pos, v3(0, 0.84f - crouch * 0.22f + bob - 0.05f * run, 0)); Mat3 T = pitch_frame(B, air ? (air == 2 ? 0.1f : -1.15f) : -0.16f * run); if (!air) T = roll_frame(T, s * 0.05f * run);
    if (dist > 62) {                                         /* far off: a body, a head, two strokes for legs */
        model_draw(o->fem ? &torso_f : &torso, hip, &T, key, 1.12f); model_draw(HEAD[o->head], at(hip, &T, v3(0, 0.58f, 0)), &B, key, 1.1f); for (int k = -1; k <= 1; k += 2) { Vec3 a = at(hip, &B, v3(k * 0.1f, 0, 0)), b = at(pos, &B, v3(k * 0.1f, 0, k * s * 0.4f * run)), w = v3_scale(B.r[0], 0.09f); add_quad(v3_sub(a, w), v3_add(a, w), v3_add(b, w), v3_sub(b, w), view_fog(o->pants, dist)); } return; }
    model_draw(o->fem ? &torso_f : &torso, hip, &T, key, 1);
    for (int k = 0; k < 2; k++) { float q = k ? s : -s, th = air == 1 ? -0.5f + 0.15f * k : air == 2 ? 0.35f + 0.1f * k : q * 0.85f * run + crouch * 0.7f, kn = air ? -0.7f : th - (0.25f + 0.75f * fmaxf(0, k ? -cosf(phase) : cosf(phase))) * run - crouch * 1.3f;
        Mat3 u = pitch_frame(B, th), l = pitch_frame(B, kn); limb(&thigh, &shin, at(hip, &B, v3((k ? 0.115f : -0.115f) * (o->fem ? 0.88f : 1), -0.02f, 0)), &u, &l, 0.40f, key); }
    Mat3 A = pitch_frame(B, pitch); float sw_ = o->fem ? 0.225f : 0.27f; Vec3 sR = at(hip, &T, v3(sw_, 0.47f, 0)), sL = at(hip, &T, v3(-sw_, 0.47f, 0)); model_draw(HEAD[o->head], at(hip, &T, v3(0, 0.57f, 0.01f)), air == 1 ? &T : &A, key, 1);
    if (air == 2) { Mat3 u = pitch_frame(B, PI * 0.93f); limb(&uparm, &forearm, sR, &u, &u, 0.29f, key); limb(&uparm, &forearm, sL, &u, &u, 0.29f, key); Mat3 G = roll_frame(B, s * 0.05f); model_draw(&glider, v3_add(hip, v3(0, 1.42f, 0)), &G, key, 1.25f); return; }
    if (air == 1) { Mat3 u = roll_frame(pitch_frame(B, -0.6f), 1.2f), v = roll_frame(pitch_frame(B, -0.6f), -1.2f); limb(&uparm, &forearm, sR, &v, &v, 0.29f, key); limb(&uparm, &forearm, sL, &u, &u, 0.29f, key); return; }
    if (IS_GUN(item)) {                                      /* both hands on the gun, laid where it is aimed */
        Mat3 G = pitch_frame(A, kick * 0.25f); Vec3 grip = at(v3(pos.x, hip.y + 0.44f, pos.z), &G, v3(0.17f, 0, 0.36f - kick * 0.08f)); Mat3 u = pitch_frame(roll_frame(B, 0.12f), 0.75f + pitch), l = pitch_frame(B, 1.65f + pitch), u2 = pitch_frame(roll_frame(B, -0.45f), 1.0f + pitch), l2 = roll_frame(pitch_frame(B, 1.6f + pitch), -0.35f);
        limb(&uparm, &forearm, sR, &u, &l, 0.29f, key); limb(&uparm, &forearm, sL, &u2, &l2, 0.29f, key); model_draw(ITEM[item], grip, &G, 0, item == IT_PAD ? 0.3f : 1.15f); return; }
    float sw = swing > 0 ? sinf((1 - swing) * PI) : 0; Mat3 u = pitch_frame(B, item ? 0.6f : 0.5f + 1.7f * sw - s * 0.4f * run), l = pitch_frame(B, item ? 1.7f : 1.1f + 1.5f * sw), u2 = pitch_frame(B, s * 0.8f * run + (item ? 0.6f : 0)), l2 = pitch_frame(B, s * 0.8f * run + 0.5f + 0.6f * run + (item ? 0.6f : 0));
    limb(&uparm, &forearm, sR, &u, &l, 0.29f, key); limb(&uparm, &forearm, sL, &u2, &l2, 0.29f, key); Vec3 hand = v3_add(v3_add(sR, v3_scale(u.r[1], -0.29f)), v3_scale(l.r[1], -0.32f));
    if (item) model_draw(ITEM[item], hand, &B, 0, item == IT_PAD ? 0.3f : 1); else { Mat3 K = pitch_frame(B, 0.5f - 1.9f * sw); model_draw(&w_pick, hand, &K, 0, 1); }
}
void actor_draw(const Actor *a) {
    if (a->st == A_OUT || a->st == A_PLANE) return; float d = v3_len(v3_sub(a->pos, V.pos)); if (d > 260 || !in_view(v3_add(a->pos, v3(0, 1, 0)), 2.5f)) return;
    int air = a->st == A_FALL ? 1 : a->st == A_GLIDE ? 2 : 0; float cl = a->mt > 0 ? sinf(PI * clampf(1 - a->mt / a->mdur, 0, 1)) : 0; const Item *it = &a->inv[a->slot]; int item = a->swing > 0 ? 0 : it->type; if (a->swim) item = 0;
    figure(&OUTFIT[a->outfit], a->pos, a->yaw, a->pitch, a->phase, a->grounded || air ? a->run : 0.6f, air, cl > 0 ? cl * 1.5f : a->land > 0 ? a->land * 3 : a->use > 0 ? 0.4f : 0, item, a->swing, a->kick, a->flash);
    if (d < 70 && !air) { float g = fmaxf(land_h(a->pos.x, a->pos.z), build_support(a->pos, a->pos.y)); g_api->scene_add_shadow(v3(a->pos.x, g + 0.04f, a->pos.z), 0.5f, 0.45f); }
}
void actor_draw_at(int outfit, Vec3 pos, float yaw, float t, int item) { figure(&OUTFIT[outfit], pos, yaw, 0.03f * sinf(t * 1.3f), 0, 0, 0, 0.04f + 0.04f * sinf(t * 2.1f), item, 0, 0, 0); g_api->scene_add_shadow(v3(pos.x, pos.y + 0.03f, pos.z), 0.5f, 0.45f); }
