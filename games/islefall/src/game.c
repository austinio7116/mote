/* Islefall — the module: the menu, the match from the plane to the last one standing, the camera, the controls. */
#include "isle.h"
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "plane.h"
#include "logo_a.h"
#include "logo_b.h"
#include "logo_c.h"
#include "pistol.sfx.h"
#include "smg.sfx.h"
#include "rifle.sfx.h"
#include "shotgun.sfx.h"
#include "sniper.sfx.h"
#include "missile.sfx.h"
#include "boom.sfx.h"
#include "hit.sfx.h"
#include "chop.sfx.h"
#include "build.sfx.h"
#include "jump.sfx.h"
#include "pickup.sfx.h"
#include "chest.sfx.h"
#include "heal.sfx.h"
#include "down.sfx.h"
#include "win.sfx.h"
#include "wind.sfx.h"
#include "click.sfx.h"
#include "ok.sfx.h"
#include "lock.sfx.h"
#include "step.sfx.h"
#include "warn.sfx.h"
#include "glass.sfx.h"
#include "bow.sfx.h"
const MoteApi *g_api; int g_ntri; float g_dt, g_time;
static uint32_t s_rng = 0x2468ACEu; uint32_t rnd(void) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return s_rng; }
static const MoteSfx *const SFX[SX_N] = { &pistol_sfx, &smg_sfx, &rifle_sfx, &shotgun_sfx, &sniper_sfx, &missile_sfx, &boom_sfx, &hit_sfx, &chop_sfx, &build_sfx, &jump_sfx, &pickup_sfx, &chest_sfx, &heal_sfx, &down_sfx, &win_sfx, &wind_sfx, &click_sfx, &ok_sfx, &lock_sfx, &step_sfx, &warn_sfx, &glass_sfx, &bow_sfx };
void sfx(int id, float v) { static uint32_t last[SX_N]; if (v < 0.04f) return; uint32_t n = (uint32_t)g_api->micros(); if (n - last[id] < 45000u) return; last[id] = n; g_api->audio_play_sfx(SFX[id], v > 1 ? 1 : v); }
void sfx_at(int id, Vec3 p, float v) { float d = v3_len(v3_sub(p, ME->pos)); if (id == SX_STEP && d > 22) return; sfx(id, v * clampf(1 - d / 130, 0, 1) * (d < 12 ? 1 : 0.35f + 7.8f / d)); }
enum { G_TITLE, G_DROP, G_PLAY, G_END }; static int s_st, s_sel, s_won, s_map, s_newlvl; static float s_tt, s_endt;
Zone g_zone; int g_alive, g_diff = 1; Vec3 g_plane, g_plane_dir;
#define MAGIC 0x494C4631u
static struct { uint32_t magic; int32_t xp; uint16_t games, wins, outs; uint8_t outfit, diff; } s_sv;
static const uint8_t UNLOCK[NOUTFIT] = { 1, 1, 2, 3, 4, 6, 8, 10, 1, 2, 5, 7 };
static int level(void) { return 1 + s_sv.xp / 400; }
static void save(void) { s_sv.magic = MAGIC; if (g_api->save) g_api->save(0, &s_sv, sizeof s_sv); }

/* ------------------------------------------------------------ the haze closes in */
static const float ZR[7] = { 185, 112, 64, 34, 15, 4, 0 }, ZW[7] = { 55, 40, 32, 26, 20, 14, 10 }, ZS[7] = { 42, 34, 28, 24, 20, 18, 14 }, ZD[7] = { 1, 2, 3, 5, 7, 10, 12 };
int zone_out(Vec3 p) { float x = p.x - g_zone.x, z = p.z - g_zone.z; return g_zone.phase >= 0 && x * x + z * z > g_zone.r * g_zone.r; }
static float s_zx, s_zz, s_zr, s_zt;
static void zone_next(void) { Zone *z = &g_zone; int k = z->phase; float room = z->r - ZR[k], a = frnd() * 6.283f, d = sqrtf(frnd()) * room * 0.75f; if (k == 0) d = frnd() * 60; z->nx = z->x + cosf(a) * d; z->nz = z->z + sinf(a) * d; for (int t = 0; t < 12 && land_h(z->nx, z->nz) < 1 && ZR[k] < 120; t++) { a += 0.6f; z->nx = z->x + cosf(a) * d; z->nz = z->z + sinf(a) * d; } z->nr = ZR[k]; z->t = ZW[k]; z->shrinking = 0; }
static void zone_tick(float dt) {
    Zone *z = &g_zone; if (z->phase < 0) return; z->t -= dt;
    if (z->shrinking) { float u = clampf(1 - z->t / s_zt, 0, 1); z->x = lerpf(s_zx, z->nx, u); z->z = lerpf(s_zz, z->nz, u); z->r = lerpf(s_zr, z->nr, u); }
    if (z->t <= 0) { if (!z->shrinking) { z->shrinking = 1; s_zx = z->x; s_zz = z->z; s_zr = z->r; s_zt = z->t = ZS[z->phase]; z->dps = ZD[z->phase]; hud_msg("THE HAZE IS CLOSING IN", 2.5f); sfx(SX_WARN, 0.8f); } else if (z->phase < 6) { z->phase++; zone_next(); } else z->t = 1; }
    static float tk; tk += dt; if (tk > 0.5f) { tk = 0; for (int i = 0; i < NACT; i++) if (g_a[i].st == A_GROUND && zone_out(g_a[i].pos)) actor_hurt(&g_a[i], z->dps * 0.5f, -2, 0); }
}
static void zone_draw(void) {                       /* a wall of coral light, seen through */
    if (g_zone.phase < 0) return; float r = g_zone.r; int n = 40; uint32_t f = MOTE_DRAW_BLEND(MOTE_BLEND_ALPHA) | MOTE_DRAW_NO_DEPTH_WRITE;
    for (int k = 0; k < n; k++) { float a = k * 2 * PI / n, b = a + 2 * PI / n; Vec3 p = v3(g_zone.x + cosf(a) * r, -1, g_zone.z + sinf(a) * r), q = v3(g_zone.x + cosf(b) * r, -1, g_zone.z + sinf(b) * r); float d = dist2d(p, V.pos); Vec3 m = v3_scale(v3_add(p, q), 0.5f); m.y = V.pos.y; if (d > 300 || !in_view(m, 2 * PI * r / n + 6)) continue;
        uint16_t c = k & 1 ? RGB(255, 84, 110) : RGB(255, 120, 120); Vec3 P = p, Q = q; P.y = Q.y = 34; Vec3 T = P, U = Q; T.y = U.y = 62; g_api->scene_add_tri(p, q, Q, c, f); g_api->scene_add_tri(p, Q, P, c, f); uint16_t c2 = RGB(255, 190, 170); if (d < 160) { g_api->scene_add_tri(P, Q, U, c2, f); g_api->scene_add_tri(P, U, T, c2, f); } }
}

/* ------------------------------------------------------------ the camera: over the shoulder, never through a wall */
static float s_yaw, s_pit, s_dist = 3.6f, s_fov = 66, s_lost, s_lift; static Vec3 s_eye, s_aim;
static void camera(Vec3 head, float yaw, float pit, float back, float right, float up, float fov, float dt) {
    Mat3 b = pitch_frame(yaw_frame(yaw), pit); { float w = world_ray(head, b.r[0], right + 0.3f, 0) - 0.3f; if (w < right) right = fmaxf(w, 0); } Vec3 o = v3_add(head, v3_add(v3_scale(b.r[0], right), v3(0, up, 0))); Vec3 d = v3_scale(b.r[2], -1); float t = world_ray(o, d, back + 0.3f, 0) - 0.3f; if (t > back) t = back; if (t < 0.4f) t = 0.4f;
    s_dist = t < s_dist ? t : approach(s_dist, t, 9 * dt); s_eye = v3_add(o, v3_scale(d, s_dist)); float sk = g_shake; s_eye = v3_add(s_eye, v3(sinf(g_time * 71) * sk * 0.05f, cosf(g_time * 57) * sk * 0.06f, 0)); float g = fmaxf(land_h(s_eye.x, s_eye.z), 0) + 0.35f; if (s_eye.y < g) s_eye.y = g;
    /* no room behind you: rise, and look down over your shoulder. shots still go where you were looking */
    s_aim = b.r[2]; float k = back < 2 ? 0 : clampf((1.9f - t) / 1.3f, 0, 1), ex; if (k > 0) k = fminf(k, clampf((world_ray(s_eye, v3(0, 1, 0), 1.3f, 0) - 0.3f) / 0.9f, 0, 1)); s_lift = approach(s_lift, k, 4 * dt); ex = s_lift * (g_lbheld ? 0.32f : 0.48f); if (s_lift > 0) { s_eye.y += s_lift * 0.75f; b = pitch_frame(yaw_frame(yaw), pit - ex); }
    s_fov = lerpf(s_fov, fov, fminf(1, 9 * dt)); V.pos = s_eye; V.b = b; V.tanh = tanf(s_fov * PI / 360); g_crossy = 64 - (int)(64 * tanf(ex) / V.tanh); g_api->scene_camera(&b, s_eye, s_fov);
}
static void look_at(Vec3 e, Vec3 t, float fov) { Vec3 f = v3_norm(v3_sub(t, e)), r = v3_norm(v3_cross(v3(0, 1, 0), f)); Mat3 b; b.r[0] = r; b.r[1] = v3_cross(f, r); b.r[2] = f; V.pos = e; V.b = b; V.tanh = tanf(fov * PI / 360); g_api->scene_camera(&b, e, fov); }

/* ------------------------------------------------------------ the match */
static void match_start(void) {
    s_rng ^= (uint32_t)g_api->micros() * 2654435761u | 1; land_match(); build_match(); fight_match(); bots_match(); actor_spawn(0, s_sv.outfit); g_diff = s_sv.diff;
    float a = frnd() * 6.283f; g_plane_dir = v3(sinf(a), 0, cosf(a)); Vec3 s = v3(g_plane_dir.z, 0, -g_plane_dir.x); g_plane = v3_add(v3_scale(g_plane_dir, -330), v3_scale(s, srnd() * 90)); g_plane.y = 135; ME->yaw = a; s_yaw = a; s_pit = -0.35f; memset(&g_zone, 0, sizeof g_zone); g_zone.phase = -1; g_zone.r = 400; g_alive = NACT; s_st = G_DROP; s_tt = 0; s_map = 0; s_won = 0; g_offer = -1; hud_msg("PICK A PLACE, THEN JUMP", 4);
    s_sv.games++;
}
static void match_end(int won) {
    s_won = won; s_st = G_END; s_endt = 0; int o = level(); if (won) { ME->place = 1; s_sv.wins++; sfx(SX_WIN, 1); } s_sv.outs += ME->kills; s_sv.xp += 30 + (NACT - ME->place) * 8 + ME->kills * 40 + (won ? 250 : 0); s_newlvl = level() > o ? level() : 0; save();
}
static int put(int kind, int cx, int cz, int y, int var) { if (ME->mats < 10) { hud_msg("NO MATERIALS: CHOP TREES", 1.2f); return 0; } if (!build_add(kind, cx, cz, y, var, 0, 120, 255)) return 0; ME->mats -= 10; sfx(SX_BUILD, 0.8f); deco_clear(cellpos(cx) + (kind == P_WX ? 0 : 2), cellpos(cz) + (kind == P_WZ ? 0 : 2), 2.3f); return 1; }
static NOINL void building(const MoteInput *in, float dt) {
    static float cd; if (cd > 0) cd -= dt; Actor *a = ME; Vec3 f = yaw_frame(a->yaw).r[2]; int dir = fabsf(f.z) > fabsf(f.x) ? (f.z > 0 ? 0 : 2) : (f.x > 0 ? 1 : 3); static const int8_t DX[4] = { 0, 1, 0, -1 }, DZ[4] = { 1, 0, -1, 0 };
    int cx = cellof(a->pos.x), cz = cellof(a->pos.z), y = build_snap(cx, cz, a->pos.y), nx = cellof(a->pos.x + f.x * 2.9f), nz = cellof(a->pos.z + f.z * 2.9f); if (nx == cx && nz == cz) { nx += DX[dir]; nz += DZ[dir]; }
    int ny = y; for (int i = 0; i < g_npc; i++) { const Piece *p = &g_pc[i]; if (p->hp && p->kind == P_RAMP && p->cx == cx && p->cz == cz && abs(p->y - y) < 9 && ypos(p->y) <= a->pos.y + 0.8f && a->pos.y < ypos(p->y) + STOREY + 0.8f) { y = p->y; ny = p->var == dir ? y + 8 : y; } }     /* on a ramp: the next one carries on up */
    int wk = dir & 1 ? P_WX : P_WZ, wx = cx + (dir == 1), wz = cz + (dir == 0), wy = y; if (!build_can(wk, wx, wz, wy)) wy += 8;
    int fk = a->grounded ? 1 : 0, fx = fk ? nx : cx, fz = fk ? nz : cz, fy = fk ? ny : build_snap(cx, cz, a->pos.y - 0.4f);
    build_ghost(wk, wx, wz, wy, 0, a->mats >= 10 && build_can(wk, wx, wz, wy)); (void)fy; if (cd > 0) return;
    if (mote_pressed(in, MOTE_BTN_B)) { if (put(wk, wx, wz, wy, 0)) cd = 0.22f; } else if (mote_pressed(in, MOTE_BTN_A)) { if (put(P_RAMP, nx, nz, ny, dir)) cd = 0.16f; }
    else if (mote_pressed(in, MOTE_BTN_DOWN)) { if (put(P_FLOOR, fx, fz, fy, 0)) cd = 0.2f; }
    else if (mote_just_pressed(in, MOTE_BTN_LB)) { int n = 0; n += put(P_WZ, cx, cz, y, 0); n += put(P_WZ, cx, cz + 1, y, 0); n += put(P_WX, cx, cz, y, 0); n += put(P_WX, cx + 1, cz, y, 0); if (n) { a->pos.x = clampf(a->pos.x, cellpos(cx) + 0.6f, cellpos(cx) + 3.4f); a->pos.z = clampf(a->pos.z, cellpos(cz) + 0.6f, cellpos(cz) + 3.4f); float h = build_support(a->pos, a->pos.y + 3); if (h > a->pos.y) a->pos.y = h; cd = 0.3f; } }
}
static int pick_target(float cone, float range) { int b = -1; float bs = 9; Vec3 f = yaw_frame(s_yaw).r[2]; for (int i = 1; i < NACT; i++) { const Actor *t = &g_a[i]; if (t->st == A_OUT || t->st == A_PLANE) continue; Vec3 d = v3_sub(t->pos, ME->pos); float l = v3_len(d); if (l > range || l < 0.1f) continue; float an = acosf(clampf(v3_dot(d, f) / l, -1, 1)); if (an > cone) continue; float s = an + l / 220; if (s < bs && see(ME, t)) { bs = s; b = i; } } return b; }
static NOINL void control(const MoteInput *in, float dt) {
    Actor *a = ME; float lr = (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT)), ud = (float)(mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN)); int A = mote_just_pressed(in, MOTE_BTN_A), B = mote_pressed(in, MOTE_BTN_B), lb = mote_pressed(in, MOTE_BTN_LB); static float turn, rb; static int rbu;
    /* RB: a tap is the next pocket; held, it is building */
    if (mote_pressed(in, MOTE_BTN_RB)) { rb += dt; if (rb > 0.2f || A || B || lb || ud < 0) rbu = 1; } else { if (rb > 0 && !rbu) { for (int k = 0; k < NSLOT; k++) { a->slot = (uint8_t)((a->slot + 1) % NSLOT); if (a->inv[a->slot].type) break; } a->reload = 0; a->use = 0; sfx(SX_CLICK, 0.5f); } rb = 0; rbu = 0; }
    g_building = rbu && a->st == A_GROUND; g_lbheld = lb && !g_building; Item *it = &a->inv[a->slot]; float range = it->type == IT_GRENADE ? 34 : IS_GUN(it->type) ? fminf(130, GUN[it->type].range * 1.25f) : 12;
    if (g_building) {
        if (mote_pressed(in, MOTE_BTN_A) && lr == 0) {      /* ramps: the view swings square to the grid, and you to the middle of the way */
            float q = lroundf(s_yaw / (PI / 2)) * (PI / 2); s_yaw = wrap_pi(s_yaw + clampf(wrap_pi(q - s_yaw), -3.5f * dt, 3.5f * dt)); a->yaw = s_yaw; Vec3 g = yaw_frame(q).r[2]; float m;
            if (fabsf(g.z) > 0.5f) { m = cellpos(cellof(a->pos.x)) + 2; a->pos.x = approach(a->pos.x, m, 2.5f * dt); } else { m = cellpos(cellof(a->pos.z)) + 2; a->pos.z = approach(a->pos.z, m, 2.5f * dt); } }
        building(in, dt); lb = 0; B = 0; A = 0; if (ud < 0) ud = 0; }
    /* LB: lock on. The view stays on them, left and right step sideways, and the aim draws in the longer you hold */
    if (lb && a->st == A_GROUND) {
        if (mote_just_pressed(in, MOTE_BTN_LB)) { a->target = (int8_t)pick_target(0.75f, range); a->focus = 0.1f; s_lost = 0; if (a->target >= 0) sfx(SX_LOCK, 0.5f); }
        if (a->target < 0 && mote_pressed(in, MOTE_BTN_LB)) { static float re; re += dt; if (re > 0.25f) { re = 0; a->target = (int8_t)pick_target(0.45f, range); if (a->target >= 0) sfx(SX_LOCK, 0.5f); } }
        if (a->target >= 0) { const Actor *t = &g_a[a->target]; static float ck; static int vis; ck -= dt; if (ck <= 0) { ck = 0.2f; vis = see(a, t); } s_lost = vis ? 0 : s_lost + dt; if (t->st == A_OUT || s_lost > 1.2f || dist2d(t->pos, a->pos) > range * 1.3f) { a->target = -1; } else {
                Vec3 d = v3_sub(actor_chest(t), v3_add(a->pos, v3(0, 1.75f, 0))); float l = sqrtf(d.x * d.x + d.z * d.z), wy = atan2f(d.x, d.z) - 0.55f / fmaxf(l, 1.5f), k = fminf(1, 10 * dt); s_yaw = wrap_pi(s_yaw + wrap_pi(wy - s_yaw) * k); s_pit = lerpf(s_pit, atan2f(d.y, l), k); float tv = clampf(v3_len(t->vel) / 7, 0, 1); a->focus = approach(a->focus, vis ? 1 - 0.3f * tv : 0.1f, dt * (1.5f - 0.6f * tv)); } }
        else a->focus = approach(a->focus, 0.45f, dt);
    } else { a->target = -1; a->focus = approach(a->focus, 0, 3 * dt); }
    if (!lb || a->target < 0) { if (!lb) { turn = approach(turn, lr * (B ? 1.5f : 2.7f), (lr != 0 ? 9 : 22) * dt); s_yaw = wrap_pi(s_yaw + turn * dt); lr = 0; }     /* turning starts gently, for fine aim */
        Vec3 f = yaw_frame(s_yaw).r[2]; float slope = atan2f(land_h(a->pos.x + f.x * 11, a->pos.z + f.z * 11) - land_h(a->pos.x, a->pos.z), 11); s_pit = approach(s_pit, a->st == A_GROUND ? clampf(slope * 0.6f, -0.5f, 0.45f) - 0.10f : -0.42f, 0.9f * dt); }
    else turn = 0;
    a->yaw = s_yaw; a->pitch = clampf(s_pit + 0.06f, -1, 1); Mat3 f = yaw_frame(s_yaw); Vec3 w = v3_add(v3_scale(f.r[2], ud), v3_scale(f.r[0], lr)); float l = v3_len(w); if (l > 1) w = v3_scale(w, 1 / l); float sp = a->use > 0 ? 2.4f : lb ? 4.6f : ud < 0 ? 4.0f : 6.6f; w = v3_scale(w, a->st == A_GROUND ? sp : 6.2f);
    if (a->st != A_GROUND) { if (!lb && ud == 0) w = v3(0, 0, 0); actor_move(a, w, 0, dt); static float wd; wd += dt; if (a->st == A_FALL && wd > 0.7f) { wd = 0; sfx(SX_WIND, 0.5f); } return; }
    /* things on the ground: small stuff by itself, a gun you have no room for on A */
    g_offer = loot_take(a, 1); int jump = 0; if (A) { if (g_offer >= 0) { loot_swap(a, g_offer); g_offer = -1; } else if (!actor_vault(a)) jump = 1; }
    if (!a->grounded && a->mt <= 0 && ud > 0 && a->vel.y < 3.5f) actor_vault(a);        /* in the air and pressing on: catch the ledge */
    { Vec3 q; float ov; int pc; g_climb = a->grounded && a->mt <= 0 ? build_vault(a->pos, f.r[2], a->pos.y, &q, &ov, &pc) : 0; } actor_move(a, w, jump, dt);
    it = &a->inv[a->slot]; Vec3 tp; int c, k;
    if (B && !g_building) {
        int swing = !it->type; if (a->target < 0 && !swing && mote_pressed(in, MOTE_BTN_B) && deco_near(a->pos, 1.1f, &tp, &c, &k) && v3_dot(v3_norm(v3_sub(tp, a->pos)), f.r[2]) > 0.55f && pick_target(0.5f, 40) < 0) swing = 1;
        if (swing) actor_swing(a); else if (it->type == IT_GRENADE) { if (mote_just_pressed(in, MOTE_BTN_B)) { Vec3 to; if (a->target >= 0) to = v3_add(g_a[a->target].pos, v3_scale(g_a[a->target].vel, 0.6f)); else { to = v3_add(a->pos, v3_scale(f.r[2], 17)); to.y = land_h(to.x, to.z); } grenade_throw(a, to, a->target >= 0); } }
        else if (it->type == IT_PAD) { if (mote_just_pressed(in, MOTE_BTN_B) && pad_place(a, 1.9f)) hud_msg("STEP ON IT TO FLY", 1.5f); }
        else if (!IS_GUN(it->type)) { if (!item_use(a, dt)) a->use = 0; }
        else { int fire = GUN[it->type].autof || mote_just_pressed(in, MOTE_BTN_B); static int tr; if (mote_just_pressed(in, MOTE_BTN_B)) tr = 1; if (tr && a->cd <= 0) { fire = 1; tr = 0; }
            if (fire) { Vec3 o = v3_add(V.pos, v3(0, -0.75f * s_lift, 0)), d = s_aim, aim; int tg = a->target >= 0 ? a->target : pick_target(it->type == IT_SHOTGUN ? 0.22f : 0.13f, range);      /* unlocked, a shot near someone still finds them */
                if (tg >= 0) { const Actor *t = &g_a[tg]; float D = v3_len(v3_sub(t->pos, a->pos)), e = (a->target >= 0 ? (1 - a->focus) * 0.028f : 0.032f) * D; aim = v3_add(actor_chest(t), v3(srnd() * e, srnd() * e + (a->focus > 0.9f ? 0.12f : 0), srnd() * e)); aim = v3_add(aim, v3_scale(t->vel, it->type == IT_LAUNCHER ? D / 38 : 0)); } else { int pc; float q = world_ray(o, d, 200, &pc); if (q < s_dist + 0.8f) q = 60; aim = v3_add(o, v3_scale(d, q)); }
                gun_fire(a, aim); } }
    } else if (a->use > 0) a->use = 0;
    if (IS_GUN(it->type) && !it->n && a->reload <= 0 && a->ammo >= GUN[it->type].cost && a->cd <= 0) a->reload = GUN[it->type].reload;
}
#ifdef MOTE_HOST
int g_auto; static Vec3 s_ag;                       /* ISLE_AUTO: a stand-in player, for tests */
static const MoteInput *autoplay(void) {
    static MoteInput in; static int fr; fr++; memset(&in, 0, sizeof in); Actor *a = ME; if (s_st == G_DROP && a->st == A_PLANE) { if (s_tt > 9) { in.just_pressed[MOTE_BTN_A] = in.held[MOTE_BTN_A] = 1; } s_ag = v3(PLACE[0].x + 8, 0, PLACE[0].z + 14); return &in; }
    float bd = 1e9f; int gun = IS_GUN(a->inv[a->slot].type); if (a->st == A_GROUND && fr % 20 == 0) { for (int i = 0; i < NLOOT; i++) if (g_loot[i].on && (!gun || g_loot[i].it.type == IT_AMMO) && fabsf(g_loot[i].p.y - a->pos.y) < 1.5f) { float d = dist2d(g_loot[i].p, a->pos); if (d < bd) { bd = d; s_ag = g_loot[i].p; } } if (gun || zone_out(a->pos)) { int b = -1; float q = 1e9f; for (int i = 1; i < NACT; i++) if (g_a[i].st == A_GROUND) { float d = dist2d(g_a[i].pos, a->pos); if (d < q) { q = d; b = i; } } if (b >= 0) s_ag = g_a[b].pos; if (zone_out(a->pos)) s_ag = v3(g_zone.nx, 0, g_zone.nz); } }
    int t = pick_target(0.7f, 60); if (t >= 0 && gun) { in.held[MOTE_BTN_LB] = 1; if (a->target < 0) in.just_pressed[MOTE_BTN_LB] = 1; if (a->focus > 0.6f) { in.held[MOTE_BTN_B] = 1; in.just_pressed[MOTE_BTN_B] = fr & 1; } in.held[(fr / 40) & 1 ? MOTE_BTN_LEFT : MOTE_BTN_RIGHT] = 1; return &in; }
    float y = wrap_pi(atan2f(s_ag.x - a->pos.x, s_ag.z - a->pos.z) - s_yaw); if (y > 0.12f) in.held[MOTE_BTN_RIGHT] = 1; if (y < -0.12f) in.held[MOTE_BTN_LEFT] = 1; if (fabsf(y) < 0.7f) in.held[MOTE_BTN_UP] = 1; if (fr % 70 == 0) in.just_pressed[MOTE_BTN_A] = in.held[MOTE_BTN_A] = 1; return &in;
}
#endif
static void g_init(void) {
    g_api = mote; g_api->scene_set_near(0.22f); if (!g_api->load || g_api->load(0, &s_sv, sizeof s_sv) < (int)sizeof s_sv || s_sv.magic != MAGIC) { memset(&s_sv, 0, sizeof s_sv); s_sv.diff = 1; }
    V.fog = RGB(178, 222, 250); V.fog0 = 105; V.fog1 = 330; land_init(); g_api->scene_set_sun(V.sun); land_match(); build_match(); g_zone.phase = -1; actor_spawn(0, s_sv.outfit);
#ifdef MOTE_HOST
    if (getenv("ISLE_SEED")) s_rng = hash32((uint32_t)atoi(getenv("ISLE_SEED"))) | 1; if (getenv("ISLE_AUTO")) g_auto = 1; if (getenv("ISLE_DEMO")) g_auto = 2;        /* 2: the stand-in presses the real buttons (for videos) */
    if (getenv("ISLE_END")) { match_start(); ME->st = A_GROUND; ME->pos = v3(-40, land_h(-40, 62), 62); ME->kills = 7; ME->place = 5; match_end(atoi(getenv("ISLE_END"))); }
    if (getenv("ISLE_AT")) { float x = 0, z = 0, y = 0; int gun = 3; sscanf(getenv("ISLE_AT"), "%f %f %f %d", &x, &z, &y, &gun); if (getenv("ISLE_OUTFIT")) s_sv.outfit = (uint8_t)atoi(getenv("ISLE_OUTFIT")); match_start(); g_plane.y = 900; s_st = G_PLAY; ME->st = A_GROUND; ME->pos = v3(x, land_h(x, z) + 0.1f, z); s_yaw = ME->yaw = y; s_pit = -0.1f; ME->inv[0].type = (uint8_t)gun; ME->inv[0].rare = 3; ME->inv[0].n = IS_GUN(gun) ? GUN[gun].mag : 3; ME->inv[1].type = IT_SHOTGUN; ME->inv[1].rare = 1; ME->inv[1].n = 5; ME->inv[2].type = IT_SHIELD; ME->inv[2].n = 3; ME->ammo = 120; ME->mats = 300; ME->sh = 60; hud_msg(0, 0); g_zone.phase = 0; g_zone.r = 400; zone_next(); if (getenv("ISLE_DROP")) { Vec3 q = at(ME->pos, &(Mat3){ { yaw_frame(y).r[0], v3(0, 1, 0), yaw_frame(y).r[2] } }, v3(2, 0, 15)); q.y = land_h(q.x, q.z); drop_send(q, (float)atof(getenv("ISLE_DROP"))); }
        if (getenv("ISLE_ZR")) { g_zone.x = x; g_zone.z = z; g_zone.r = (float)atof(getenv("ISLE_ZR")); }
        if (getenv("ISLE_WIN")) { int n = atoi(getenv("ISLE_WIN")); for (int i = 0; i < g_npc; i++) { const Piece *p = &g_pc[i]; const House *h = &g_house[p->house]; if (p->kind != P_WZ || p->var != W_WINDOW || fabsf(ypos(p->y) - h->y) > 0.1f || cellpos(p->cz) > h->z + 1 || n--) continue; ME->pos = v3(cellpos(p->cx) + 2, h->y, h->z - 3.4f); s_yaw = ME->yaw = 0; break; } }      /* outside the nth ground-floor window */
        for (int i = 1; i < NACT; i++) { g_a[i].st = A_GROUND; g_a[i].pos = g_a[i].goal; g_a[i].pos.y = land_h(g_a[i].pos.x, g_a[i].pos.z); g_a[i].grounded = 1; } if (getenv("ISLE_FOE")) { float d = (float)atof(getenv("ISLE_FOE")); for (int i = 1; i < 4; i++) { g_a[i].pos = at(ME->pos, &(Mat3){ { yaw_frame(y).r[0], v3(0, 1, 0), yaw_frame(y).r[2] } }, v3((i - 2) * 4.0f, 0, d + i)); g_a[i].pos.y = land_h(g_a[i].pos.x, g_a[i].pos.z); g_a[i].goal = g_a[i].pos; g_a[i].yaw = y + PI; g_a[i].inv[0] = (Item){ (uint8_t)(1 + i), 1, 20 }; g_a[i].ammo = 90; g_a[i].skill = 0; } } }
#endif
}
static NOINL void scene(void) {
    g_ntri = 0;
#ifdef MOTE_HOST
    if (getenv("ISLE_LINE")) { int n = atoi(getenv("ISLE_LINE")); static const uint8_t G[6] = { IT_REVOLVER, IT_BURST, IT_LMG, IT_CROSSBOW, IT_GRENADE, IT_SMG }; V.fog0 = 100; for (int k = 0; k < 3; k++) { Vec3 p = v3(-40 + (k - 1) * 1.15f, 0, 62); p.y = land_h(p.x, p.z); actor_draw_at((n % 100) * 3 + k, p, n >= 100 ? 0.35f : PI + 0.45f, k, G[((n % 100) * 3 + k) % 6]); } }
#endif
    land_view(); land_draw(); build_draw(); fight_draw(); for (int i = 0; i < NACT; i++) if (i || (v3_len(v3_sub(V.pos, v3_add(ME->pos, v3(0, 1.6f, 0)))) > 0.8f && s_st != G_TITLE)) actor_draw(&g_a[i]);
    if (s_st == G_DROP && g_plane.y < 500 && dist2d(g_plane, V.pos) < 320) { Mat3 b = yaw_frame(atan2f(g_plane_dir.x, g_plane_dir.z)); model_draw(&plane, g_plane, &b, 0, 1); } zone_draw();
}
static void title(const MoteInput *in, float dt) {
    s_tt += dt; int n = 3; if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_sel = (s_sel + 1) % n; sfx(SX_CLICK, 0.5f); } if (mote_just_pressed(in, MOTE_BTN_UP)) { s_sel = (s_sel + n - 1) % n; sfx(SX_CLICK, 0.5f); }
    int d = mote_just_pressed(in, MOTE_BTN_RIGHT) - mote_just_pressed(in, MOTE_BTN_LEFT); if (d && s_sel == 1) { s_sv.outfit = (uint8_t)((s_sv.outfit + NOUTFIT + d) % NOUTFIT); sfx(SX_CLICK, 0.5f); } if (d && s_sel == 2) { s_sv.diff = (uint8_t)((s_sv.diff + 3 + d) % 3); sfx(SX_CLICK, 0.5f); }
    if (mote_just_pressed(in, MOTE_BTN_A) && s_tt > 0.3f) { if (UNLOCK[s_sv.outfit] > level()) { hud_msg("NOT UNLOCKED YET", 1.2f); sfx(SX_WARN, 0.6f); } else { sfx(SX_OK, 0.9f); save(); match_start(); return; } }
    Vec3 p = v3(-40, 0, 62); p.y = land_h(p.x, p.z); float a = 0.35f + 0.06f * sinf(s_tt * 0.4f); Vec3 e = v3_add(p, v3(sinf(a) * -3.5f, 1.35f, cosf(a) * -3.5f)); look_at(e, v3_add(p, v3(0.0f, 1.22f, 0)), 50); ME->pos = p; scene(); actor_draw_at(s_sv.outfit, p, a + PI + 0.45f, s_tt, IT_RIFLE);
}
static void g_update(float dt) {
#ifdef MOTE_HOST
    { static int in; if (!in && getenv("ISLE_FAST")) { in = 1; for (int k = atoi(getenv("ISLE_FAST")); k > 1; k--) g_update(dt); in = 0; } }      /* tests: many steps to a frame */
#endif
    if (dt > 0.05f) dt = 0.05f; g_dt = dt; g_time += dt; hud_tick(dt); const MoteInput *in = g_api->input();
#ifdef MOTE_HOST
    if (g_auto) { static MoteInput m; if (s_st == G_TITLE) { memset(&m, 0, sizeof m); m.just_pressed[MOTE_BTN_A] = 1; in = &m; } else in = autoplay(); }
#endif
    if (s_st == G_TITLE) { title(in, dt); return; }
    if (mote_just_pressed(in, MOTE_BTN_MENU)) { if (s_map) { s_map = 0; } else s_map = 1; sfx(SX_CLICK, 0.5f); }
    if (s_map && mote_just_pressed(in, MOTE_BTN_B) && s_st != G_END) { s_map = 0; s_st = G_TITLE; s_tt = 0; g_zone.phase = -1; actor_spawn(0, s_sv.outfit); hud_msg(0, 0); return; }
    s_tt += dt; Actor *a = ME;
    if (s_st == G_DROP) { g_plane = v3_add(g_plane, v3_scale(g_plane_dir, 27 * dt)); int over = v3_dot(g_plane, g_plane_dir) > 215;
        for (int i = 1; i < NACT; i++) if (g_a[i].st == A_PLANE) { Vec3 g = v3_sub(g_a[i].goal, g_plane); if (v3_dot(g, g_plane_dir) < 55 + (i % 5) * 9 || over) { g_a[i].st = A_FALL; g_a[i].pos = v3_add(g_plane, v3(srnd() * 6, -3, srnd() * 6)); g_a[i].vel = v3_scale(g_plane_dir, 14); } }
        if (a->st == A_PLANE) { a->pos = g_plane; if ((mote_just_pressed(in, MOTE_BTN_A) && s_tt > 1.5f) || over) { a->st = A_FALL; a->pos.y -= 3; a->vel = v3_scale(g_plane_dir, 14); sfx(SX_WIND, 0.9f); hud_msg("STEER WITH THE D-PAD", 3); } }
        if (a->st == A_GROUND) { s_st = G_PLAY; g_zone.phase = 0; g_zone.x = g_zone.z = 0; g_zone.r = 330; zone_next(); hud_msg("FIND A WEAPON", 2.5f); } }
    gun_tick(a, dt); if (a->st == A_PLANE) { float lr = (float)(mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT)); s_yaw += lr * 1.6f * dt; a->yaw = s_yaw; } else if (a->st != A_OUT && s_st != G_END) {
#ifdef MOTE_HOST
        if (g_auto == 1 && a->st == A_GROUND) { extern void bot_play(int, float); a->skill = 0.7f; bot_play(0, dt); s_yaw = a->yaw; } else
#endif
        control(in, dt); }
#ifdef MOTE_HOST
    #include <time.h>
    static double T[3]; static int tn; extern int g_cdeco, g_cray, g_csee; struct timespec q0, q1, q2; clock_gettime(CLOCK_MONOTONIC, &q0);
#endif
    bots_update(dt);
#ifdef MOTE_HOST
    clock_gettime(CLOCK_MONOTONIC, &q1);
#endif
    fight_update(dt);
#ifdef MOTE_HOST
    if (getenv("ISLE_TOPPLE")) {      /* tests: 1 a tower and a run of ramps, then the bottom knocked out; 2 the nearest house, its ground floor gone */
        extern int build_loose(void), build_live(void); static int fr, y0, X, Z, bh; fr++; int m = atoi(getenv("ISLE_TOPPLE")); X = X ? X : cellof(a->pos.x); Z = Z ? Z : cellof(a->pos.z) + 4;
        if (fr == 1) { fprintf(stderr, "TOPPLE start: %d pieces, %d loose\n", build_live(), build_loose()); y0 = yof(land_h(cellpos(X) + 2, cellpos(Z) + 2));
            if (m == 1) for (int s = 0; s < 3; s++) { build_add(P_WX, X, Z, y0 + s * 8, 0, 0, 120, 255); build_add(P_WX, X + 1, Z, y0 + s * 8, 0, 0, 120, 255); build_add(P_WZ, X, Z, y0 + s * 8, 0, 0, 120, 255); build_add(P_WZ, X, Z + 1, y0 + s * 8, 0, 0, 120, 255); build_add(P_FLOOR, X, Z, y0 + s * 8 + 8, 0, 0, 120, 255); build_add(P_RAMP, X + 2 + s, Z, y0 + s * 8, 1, 0, 120, 255); }
            else { float bd = 1e9f; for (int i = 0; i < g_nhouse; i++) { float d = dist2d(a->pos, v3(g_house[i].x, 0, g_house[i].z)); if (d < bd) { bd = d; bh = i; } } }
            fprintf(stderr, "TOPPLE built: %d pieces, %d loose\n", build_live(), build_loose()); }
        if (fr == 40) for (int i = 0; i < g_npc; i++) { const Piece *p = &g_pc[i]; if (p->hp && (m == 1 ? p->house == 255 && p->y == y0 && p->cz >= Z && p->cz <= Z + 1 && p->cx >= X && p->cx <= X + 2 : p->house == bh && ypos(p->y) <= g_house[bh].y + 0.1f)) build_damage(i, 900); }
        if (fr == 45 || fr == 110) fprintf(stderr, "TOPPLE frame %d: %d pieces, %d loose\n", fr, build_live(), fr == 110 ? build_loose() : -1); }
#endif
#ifdef MOTE_HOST
    clock_gettime(CLOCK_MONOTONIC, &q2); T[0] += (q1.tv_sec - q0.tv_sec) * 1e6 + (q1.tv_nsec - q0.tv_nsec) * 1e-3; T[1] += (q2.tv_sec - q1.tv_sec) * 1e6 + (q2.tv_nsec - q1.tv_nsec) * 1e-3;
    if (++tn == 300) { if (getenv("ISLE_TIME")) fprintf(stderr, "TIME bots %.0f us, fight %.0f us a frame; deco_at %d, rays %d, see %d a frame\n", T[0] / 300, T[1] / 300, g_cdeco / 300, g_cray / 300, g_csee / 300); T[0] = T[1] = 0; tn = 0; g_cdeco = g_cray = g_csee = 0; }
#endif
    if (s_st != G_END) zone_tick(dt); g_alive = alive_count();
    if (s_st != G_END) { if (a->st == A_OUT) match_end(0); else if (g_alive == 1 && s_st == G_PLAY) match_end(1); }
    if (s_st == G_END) { s_endt += dt; if (s_won) { a->phase = s_endt * 6; if (a->grounded && fmodf(s_endt, 0.9f) < dt) a->vel.y = 6; actor_move(a, v3(0, 0, 0), 0, dt); if (rnd() % 6 == 0) fx_puff(v3_add(a->pos, v3(srnd() * 3, 2.5f + frnd() * 2, srnd() * 3)), 1, (uint16_t)rnd(), 4); } if (s_endt > 2.2f && mote_just_pressed(in, MOTE_BTN_A)) { s_st = G_TITLE; s_tt = 0; g_zone.phase = -1; actor_spawn(0, s_sv.outfit); sfx(SX_OK, 0.8f); return; } }
#ifdef MOTE_HOST
    { static int once, fr; if (s_st != G_END) once = 0; if (getenv("ISLE_LOG") && ++fr % 300 == 0 && s_st == G_PLAY) fprintf(stderr, "t %.0f alive %d zone %d r %.0f outs %d hp %.0f sh %.0f ammo %d mats %d at %.0f %.0f tris %d\n", s_tt, g_alive, g_zone.phase, g_zone.r, a->kills, a->hp, a->sh, a->ammo, a->mats, a->pos.x, a->pos.z, g_ntri); if (s_st == G_END && !once) { once = 1; if (getenv("ISLE_LOG")) fprintf(stderr, "END %s place %d outs %d after %.0f s\n", s_won ? "WON" : "OUT", a->place, a->kills, s_tt); } }
#endif
    Vec3 head = v3_add(a->pos, v3(0, 1.62f, 0));
    if (a->st == A_PLANE) camera(v3_add(g_plane, v3(0, 3, 0)), s_yaw, -0.32f, 21, 0, 3, 66, dt); else if (s_st == G_END) camera(v3_add(head, v3(0, -0.5f, 0)), s_yaw + PI + 0.5f + s_endt * 0.12f, -0.06f, 4.6f, 0, 0.1f, 56, dt);
    else if (a->st != A_GROUND) camera(head, s_yaw, s_pit, 6.5f, 0, 0.8f, 70, dt); else { int sn = g_lbheld && a->inv[a->slot].type == IT_SNIPER; camera(head, s_yaw, s_pit, g_building ? 5.4f : sn ? 1.2f : g_lbheld ? 2.7f : 3.7f, g_building ? 0.3f : 0.62f, g_building ? 0.9f : 0.22f, sn ? 26 : g_lbheld ? 54 : 66, dt); }
#ifdef MOTE_HOST
    if (getenv("ISLE_CAM")) { float c[6] = { 0 }; sscanf(getenv("ISLE_CAM"), "%f %f %f %f %f %f", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5]); look_at(v3(c[0], c[1], c[2]), v3(c[3], c[4], c[5]), 62); }
#endif
#ifdef MOTE_HOST
    if (getenv("ISLE_NODRAW")) return;
#endif
    scene();
#ifdef MOTE_HOST
    { static int mx; if (g_ntri > mx) mx = g_ntri; static int f2; if (getenv("ISLE_PROF") && ++f2 % 60 == 0) fprintf(stderr, "tris %d max %d pieces %d houses %d chests %d arena %u\n", g_ntri, mx, g_npc, g_nhouse, g_nchest, (unsigned)g_api->arena_free()); }
#endif
}
static void line2(uint16_t *fb, int y, const char *a, const char *v, int sel) { char b[40]; strcpy(b, a); strcat(b, v); if (sel) { hud_bigtext(fb, MOTE_FONT_MED, y, RGB(255, 226, 90), b); } else hud_bigtext(fb, MOTE_FONT_MED, y, 0xFFFF, b); }
static NOINL void g_overlay(uint16_t *fb) {
    char b[40], n[10];
#ifdef MOTE_HOST
    if (getenv("ISLE_NOUI")) return;
#endif
    if (s_st == G_TITLE) { static const MoteImage *const LG[3] = { &logo_a_img, &logo_b_img, &logo_c_img }; int k = 0;
#ifdef MOTE_HOST
        if (getenv("ISLE_LOGO")) k = atoi(getenv("ISLE_LOGO")) % 3;
#endif
        g_api->blit(fb, LG[k], 2, 3, 0, 0, 124, 34, 0, 0, 128); static const char *const D[3] = { "EASY", "NORMAL", "HARD" }; line2(fb, 84, "PLAY", "", s_sel == 0); int lk = UNLOCK[s_sv.outfit] > level(); strcpy(b, s_sel == 1 ? "< " : ""); strcat(b, OUTFIT[s_sv.outfit].name); strcat(b, s_sel == 1 ? " >" : ""); line2(fb, 97, "", b, s_sel == 1); strcpy(b, s_sel == 2 ? "< BOTS: " : "BOTS: "); strcat(b, D[s_sv.diff]); strcat(b, s_sel == 2 ? " >" : ""); line2(fb, 110, "", b, s_sel == 2);
        if (lk) { strcpy(b, "UNLOCKS AT LEVEL "); strcat(b, fmt_num(n, UNLOCK[s_sv.outfit])); hud_textc(fb, 64, 76, 2, b); } strcpy(b, "LV "); strcat(b, fmt_num(n, level())); hud_textc(fb, 14, 40, 1, b); strcpy(b, "WINS "); strcat(b, fmt_num(n, s_sv.wins)); hud_textc(fb, 111, 40, 1, b); hud_textc(fb, 64, 40, 3, "0.2 BETA"); return; }
#ifdef MOTE_HOST
    if (getenv("ISLE_CAM")) return;
#endif
    if (s_map) { for (int i = 0; i < 128 * 128; i++) fb[i] = scale565(fb[i], 8); hud_map(fb, 10, 3, 108, 1); hud_textc(fb, 64, 114, 3, "MENU: BACK TO THE GAME"); hud_textc(fb, 64, 121, 2, "B: LEAVE THE MATCH"); return; }
    if (s_st == G_END) { hud_bigtext(fb, MOTE_FONT_LARGE, 8, s_won ? RGB(255, 226, 90) : 0xFFFF, s_won ? "LAST ONE" : "KNOCKED OUT"); if (s_won) hud_bigtext(fb, MOTE_FONT_LARGE, 24, RGB(255, 226, 90), "STANDING!"); if (s_endt > 0.8f) { strcpy(b, "PLACE "); strcat(b, fmt_num(n, ME->place)); strcat(b, "  OUTS "); strcat(b, fmt_num(n, ME->kills)); hud_bigtext(fb, MOTE_FONT_MED, 102, 0xFFFF, b); } if (s_newlvl && s_endt > 1.4f) { strcpy(b, "LEVEL "); strcat(b, fmt_num(n, s_newlvl)); strcat(b, "!"); hud_bigtext(fb, MOTE_FONT_MED, 88, RGB(120, 240, 130), b); } if (s_endt > 2.2f) hud_textc(fb, 64, 116, 1, "A: CONTINUE"); return; }
    if (ME->st == A_PLANE) { hud_map(fb, 78, 78, 47, 1); int px_ = 78 + 23 + (int)(g_plane.x / 600 * 47), py = 78 + 23 - (int)(g_plane.z / 600 * 47); g_api->draw_line(fb, px_, py, px_ + (int)(g_plane_dir.x * 40), py - (int)(g_plane_dir.z * 40), 0xFFFF, 78, 125); hud_textc(fb, 38, 117, 1, "A: JUMP");
        { Vec3 f = yaw_frame(s_yaw).r[2]; int bi = -1; float bs = 0.80f; for (int i = 0; i < NPLACE; i++) { Vec3 d = v3(PLACE[i].x - g_plane.x, 0, PLACE[i].z - g_plane.z); float l = v3_len(d), q = v3_dot(d, f) / (l + 1); if (l < 230 && q > bs) { bs = q; bi = i; } } if (bi >= 0) hud_textc(fb, 64, 6, 3, PLACE[bi].name); }
        hud_textc(fb, 38, 108, 3, "MENU: MAP"); hud_msg(0, 0); return; }
    hud_draw(fb);
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .depth = 1, .max_tris = 5200, .max_lines = 260, .max_points = 8, .max_discs = 160, .max_billboards = 60, .max_shadows = 12 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Islefall", "austinio7116");
MOTE_GAME_VERSION("0.2.0");
