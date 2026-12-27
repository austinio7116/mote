/* Ironstride — the module: start-up, a mission's frame, the controls. */
#include "iron.h"
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
const MoteApi *g_api;
int g_ntri; float g_dt;
void hud_tick(float dt);
static uint32_t s_rng = 0x1234567u;
uint32_t rnd(void) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return s_rng; }

#include "sounds.inc"

float g_aim_range; int g_aim_on; int g_cockpit;
uint8_t g_los[MAXMECH];                    /* can you see it from the cockpit, or is there ground or a building in the way? */
static float s_swx, s_swy;                 /* the canopy's sway, in pixels */
static float s_look_t; static int s_centre;   /* just looked about by hand (the guns leave your aim alone a while); swinging back to the front */
static int s_ext;
int g_zoom;                                   /* 0 normal, 1 twice, 2 four times */
static const float ZOOM_FOV[3] = { 70, 35, 17.5f };                          /* an outside camera (for pictures) */
static float s_t;

extern int g_order, g_bot; int merc_screen(void);
void mission_abort(void);
enum { GS_BASE, GS_MISSION };
static int s_state = GS_BASE;
/* back at the company's base: a quiet apron for the mech on show to stand on */
static NOINL void enter_base(int title) {
    extern int merc_title_biome(void);
    world_gen(g_co.seed ^ 0x5151u, title ? merc_title_biome() : merc_biome()); combat_reset();
    world_site(0, 0, 70);
    memset(g_mech, 0, sizeof g_mech);
    s_state = GS_BASE;
}
static NOINL void enter_mission(void) {
    mission_start(&g_contract); sfx(SX_START, 0.8f);
    g_order = 0; g_zoom = 0; g_indoor = 0; s_state = GS_MISSION; s_swx = s_swy = 0; g_cockpit = g_co.cockpit;
}

static void g_init(void) {
    g_api = mote; syn_start();
    g_api->scene_set_near(0.4f);
    merc_init();
    enter_base(1);
#ifdef MOTE_HOST
    if (getenv("IRON_EXT")) s_ext = 1;
    if (getenv("IRON_BOT")) g_bot = 1;
    if (getenv("IRON_CR")) g_co.cr = atoi(getenv("IRON_CR"));
    if (getenv("IRON_REP")) { g_co.rep = (uint8_t)atoi(getenv("IRON_REP")); merc_init(); if (getenv("IRON_CR")) g_co.cr = atoi(getenv("IRON_CR")); g_co.rep = (uint8_t)atoi(getenv("IRON_REP")); }
    if (getenv("IRON_HQ")) { extern void merc_goto_hq(void); merc_goto_hq(); }      /* past the title, keeping what the hooks set */
    if (getenv("IRON_SCREEN")) { extern void merc_goto_hq(void); extern void merc_debug_screen(const char *); merc_goto_hq(); merc_debug_screen(getenv("IRON_SCREEN")); }
    if (getenv("IRON_MISSION")) {                      /* straight into a contract: type, and IRON_DIFF, IRON_BIOME, IRON_SEED, IRON_CHASSIS */
        g_contract.type = (uint8_t)(atoi(getenv("IRON_MISSION")) % M_NTYPE);
        g_contract.diff = (uint8_t)(getenv("IRON_DIFF") ? atoi(getenv("IRON_DIFF")) : 2);
        g_contract.biome = (uint8_t)(getenv("IRON_BIOME") ? atoi(getenv("IRON_BIOME")) % NBIOME : 0);
        g_contract.seed = getenv("IRON_SEED") ? (uint32_t)atoi(getenv("IRON_SEED")) : 7; g_contract.pay = 20000; g_contract.salvage = 6;
        if (getenv("IRON_BOSS")) { g_contract.type = M_BOSS; g_contract.boss = (uint8_t)(atoi(getenv("IRON_BOSS")) & 3); g_contract.diff = (uint8_t)(3 + g_contract.boss * 2); }
        if (getenv("IRON_SPECIAL")) g_contract.special = (uint8_t)atoi(getenv("IRON_SPECIAL"));
        if (getenv("IRON_CHASSIS")) { g_co.bay[0].chassis = (uint8_t)(atoi(getenv("IRON_CHASSIS")) % NMECHCH); const ChassisDef *c = &CHASSIS[g_co.bay[0].chassis]; static Mech t; memset(&t, 0, sizeof t); t.chassis = g_co.bay[0].chassis; mech_stock(&t, 0);
            for (int s = 0; s < NSEC; s++) { g_co.bay[0].armor[s] = c->armor[s]; g_co.bay[0].inner[s] = c->inner[s]; }
            for (int i = 0; i < MAXWP; i++) { g_co.bay[0].wp[i] = i < t.nwp ? t.wp[i].type : WP_NONE; g_co.bay[0].grp[i] = i < t.nwp ? t.wp[i].group : 1; } }
        if (getenv("IRON_COCKPIT")) g_co.cockpit = (uint8_t)(atoi(getenv("IRON_COCKPIT")) % 3);
        enter_mission();
        if (getenv("IRON_MDBG")) { extern void world_debug(void); world_debug(); }
    }
    if (getenv("IRON_LINEUP")) {                       /* the chassis in two rows in front of the camera, nobody fighting */
        g_contract.type = M_STRIKE; g_contract.diff = 1; g_contract.seed = 7; g_contract.biome = (uint8_t)(getenv("IRON_BIOME") ? atoi(getenv("IRON_BIOME")) : 0); enter_mission();
        for (int i = 1; i < MAXMECH; i++) g_mech[i].alive = 0;
        int first = getenv("IRON_FIRST") ? atoi(getenv("IRON_FIRST")) : 0;
        for (int i = 0; i < 5 && first + i < NCHASSIS; i++) { mech_spawn(1 + i, first + i, atoi(getenv("IRON_LINEUP")), v3(-30.0f + i * 15.0f, 0, 0), 0.0f); mech_stock(&g_mech[1 + i], 0); g_mech[1 + i].ai = AI_NONE;
                                             if (getenv("IRON_WALK")) { g_mech[1 + i].phase = 1.2f; g_mech[1 + i].speed = CHASSIS[first + i].speed * 0.9f; g_mech[1 + i].hip *= 0.97f; }
                                             if (getenv("IRON_YAW")) g_mech[1 + i].yaw = (float)atof(getenv("IRON_YAW")); }
        g_mech[0].pos = v3(0, 0, 0); g_mech[0].alive = 0; g_nav_on = 0; s_state = 99;
    }
#endif
}

/* The controls. The d-pad looks about: the torso twists left and right, the guns tip up and down, while
 * the legs carry on as they were. Hold LB and the d-pad drives instead: up and down the throttle, left
 * and right the legs (the whole mech turns). RB picks the next weapon group. A fires the group, B fires
 * everything. */
static NOINL void player_control(const MoteInput *in, float dt) {
    Mech *p = PLAYER; const ChassisDef *c = &CHASSIS[p->chassis];
    float turn = 0;
    int lb = mote_pressed(in, MOTE_BTN_LB), rb = mote_pressed(in, MOTE_BTN_RB), look = !lb && !rb;
    float zk = ZOOM_FOV[g_zoom] / 70.0f;                      /* zoomed in, the look moves finer */
    int ud = mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN), lr = mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT);
    if (p->alive && p->shut <= 0) {
        if (look) {
            p->twist = clampf(p->twist + lr * c->twist_rate * 0.8f * zk * dt, -c->twist, c->twist);
            p->pitch += (g_co.look_normal ? ud : -ud) * 0.9f * zk * dt;
        } else if (lb) {
            if (ud > 0) p->thr = fminf(1, p->thr + 0.9f * dt);
            if (ud < 0) p->thr = fmaxf(-0.4f, p->thr - 0.9f * dt);
            if (fabsf(p->thr) < 0.04f && !ud) p->thr = 0;
            turn = (float)lr;
        }
        /* LB tapped, not held: the torso swings back to face front */
        if (look && (ud || lr)) s_look_t = 2.5f;
        static float held;
        if (lb) held += dt; else { if (held > 0 && held < 0.25f) s_centre = 1; held = 0; }
        if (s_centre) { p->twist = approach(p->twist, 0, c->twist_rate * dt); p->pitch = approach(p->pitch, 0, 1.2f * dt); if (fabsf(p->twist) < 0.01f || (look && lr)) s_centre = 0; }
    }
    if (s_look_t > 0) s_look_t -= dt;
    { static float was, still, on; const int go = p->alive && p->shut <= 0 && fabsf(p->twist - was) > 0.25f * dt; was = p->twist; if (go) { if (still > 0.3f && !on) sfx(SX_TURN, 1.0f); on += dt; still = 0; } else if ((still += dt) > 0.12f && on > 0) { on = 0; sfx_hush(SX_TURN); } }      /* the body turning: heard once as it sets off, and fading when it stops */
    mech_move(p, turn, dt);
    /* RB tapped: the next weapon group. RB held with up or down: zoom in or out */
    static int rb_used;
    if (rb) {
        if (mote_just_pressed(in, MOTE_BTN_UP) && g_zoom < 2) { g_zoom++; rb_used = 1; sfx(SX_CLICK, 0.5f); }
        if (mote_just_pressed(in, MOTE_BTN_DOWN) && g_zoom > 0) { g_zoom--; rb_used = 1; sfx(SX_CLICK, 0.5f); }
        if (mote_pressed(in, MOTE_BTN_UP) || mote_pressed(in, MOTE_BTN_DOWN)) rb_used = 1;
    } else if (mote_just_released(in, MOTE_BTN_RB)) {
        if (!rb_used) {
            int has[4] = { 0 }; for (int i = 0; i < p->nwp; i++) has[p->wp[i].group & 3] = 1;
            for (int k = 0; k < 3; k++) { p->group = (uint8_t)(p->group % 3 + 1); if (has[p->group]) break; }
            sfx(SX_CLICK, 0.6f);
        }
        rb_used = 0;
    }
    if (mote_just_pressed(in, MOTE_BTN_A) && p->shut <= 0) { int n = 0, ok = 0; for (int i = 0; i < p->nwp; i++) if (p->wp[i].group == p->group) { n++; ok += p->wp[i].ammo != 0 && mech_has(p, p->wp[i].sec); } if (!ok) { sfx(SX_EMPTY, 0.9f); hud_msg(n ? "NOTHING LEFT TO FIRE" : "NO WEAPONS IN GROUP", 1.4f); } }
    if (mote_pressed(in, MOTE_BTN_B)) combat_fire(p, 0, 1);
    else if (mote_pressed(in, MOTE_BTN_A)) combat_fire(p, p->group, 0);
}
/* what the crosshair is on, how far off it is, and who is locked */
static NOINL void player_aim(float dt) {
    Mech *p = PLAYER; Mat3 cam; Vec3 eye = mech_eye(p, &cam);
    int hs; float best = world_ray(eye, cam.r[2], 800, &hs); g_aim_on = 0;
    for (int i = 1; i < MAXMECH; i++) {
        Mech *m = &g_mech[i]; float t;
        if (!m->alive || m->side != 1) continue;
        if (mech_ray(m, eye, cam.r[2], best, &t)) { best = t; g_aim_on = 1; }
    }
    if (hs >= 0 && g_st[hs].side == 1) g_aim_on = 1;
    g_aim_range = best;
    p->aim = v3_add(eye, v3_scale(cam.r[2], best < 40 ? 40 : best));
    /* a clear line to each mech: one looked at per frame, turn about (a long look over far ground is not cheap) */
    { static int k; k = k % (MAXMECH - 1) + 1;
      Mech *m = &g_mech[k];
      if (m->alive) { Vec3 d = v3_sub(mech_centre(m), eye); float l = v3_len(d); g_los[k] = l < 2 || world_ray(eye, v3_scale(d, 1 / l), l, 0) >= l - 2.0f; } }
    /* the lock: the enemy nearest the crosshair, kept unless another is clearly nearer it */
    float bs = 0.30f; int bi = -1;
    for (int i = 1; i < MAXMECH; i++) {
        Mech *m = &g_mech[i];
        if (!m->alive || m->side != 1) continue;
        Vec3 d = v3_sub(mech_centre(m), eye); float l = v3_len(d);
        if (l > 720) continue;
        float ang = acosf(clampf(v3_dot(d, cam.r[2]) / l, -1, 1));
        if (i == p->target) ang *= 0.6f;
        if (ang < bs) { bs = ang; bi = i; }
    }
    if (bi != p->target && bi >= 0) sfx(SX_LOCK, 0.5f);
    if (bi >= 0 || (p->target >= 0 && !g_mech[p->target].alive)) p->target = (int8_t)bi;
    /* the guns rise and fall to the locked target by themselves when you are turned on to it */
    if (p->target >= 0) {
        Vec3 d = v3_sub(mech_centre(&g_mech[p->target]), eye);
        float off = fabsf(wrap_pi(atan2f(d.x, d.z) - (p->yaw + p->twist)));
        if (off < 0.22f && s_look_t <= 0) p->pitch = approach(p->pitch, atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0.9f * dt);
    } else if (s_look_t <= 0) p->pitch = approach(p->pitch, 0, 0.25f * dt);
}

static NOINL void pause_menu(void) {
    const char *IT[] = { "RESUME", "SQUAD: ATTACK MY TARGET", "SQUAD: FORM ON ME", "SQUAD: HOLD HERE", "ABORT THE CONTRACT", g_co.look_normal ? "LOOK UP/DOWN: NORMAL" : "LOOK UP/DOWN: INVERTED", MUSIC_[s_music] };
    int r = g_api->menu("PAUSED", IT, 7); if (r == 6) { music_turn(1); hud_msg(MUSIC_[s_music], 2); }
    if (r == 5) { g_co.look_normal ^= 1; company_save(); hud_msg(g_co.look_normal ? "LOOK: NORMAL" : "LOOK: INVERTED", 2); }
    if (r == 1) { g_order = 1; hud_msg("SQUAD: ATTACKING", 2); }
    else if (r == 2) { g_order = 0; hud_msg("SQUAD: FORMING UP", 2); }
    else if (r == 3) { g_order = 2; for (int k = 1; k < 4; k++) g_mech[k].goal = g_mech[k].pos; hud_msg("SQUAD: HOLDING", 2); }
    else if (r == 4) { mission_abort(); merc_debrief(); enter_base(0); }
}
static void g_update(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    s_t += dt; g_dt = dt; sfx_tick(dt); if (s_state != GS_MISSION) s_contact = 0; else if (s_contact > 0) s_contact -= dt; music_want = s_contact > 0;
    const MoteInput *in = g_api->input();
#ifdef MOTE_HOST
    /* IRON_AUTO: a stand-in player for the menus (with IRON_BOT flying): A, A, then down, then back, until the screen changes */
    if (getenv("IRON_AUTO") && s_state == GS_BASE) {
        static MoteInput fake; static int last = -1, stay, fr;
        memset(&fake, 0, sizeof fake);
        if (++fr % 6 == 0) {
            int sc = merc_screen(); if (sc != last) { last = sc; stay = 0; }
            static const MoteBtnId SEQ[6] = { MOTE_BTN_A, MOTE_BTN_A, MOTE_BTN_DOWN, MOTE_BTN_A, MOTE_BTN_DOWN, MOTE_BTN_B };
            MoteBtnId b = sc == 10 ? MOTE_BTN_B : SEQ[stay++ % 6]; fake.just_pressed[b] = 1; fake.held[b] = 1;     /* (in a market: just leave) */
        }
        in = &fake;
    }
#endif
    if (s_state == GS_BASE) {
#ifdef MOTE_HOST
        if (getenv("IRON_SHOW")) {                      /* "chassis side yaw phase back high camyaw" */
            extern void merc_show(int, int, float, float, float, float, float);
            int ch = 0, sd = 0; float yw = 0, ph = 0, bk = 30, hi = 4, cy = 0; sscanf(getenv("IRON_SHOW"), "%d %d %f %f %f %f %f", &ch, &sd, &yw, &ph, &bk, &hi, &cy);
            merc_show(ch, sd, yw, ph, bk, hi, cy); s_ext = 1; return;
        }
#endif
        if (merc_update(in, dt)) { enter_mission(); return; }
        if (merc_screen() > 0 && g_biome != merc_biome()) enter_base(0);
        merc_scene(dt);
        return;
    }
    hud_tick(dt); { static float w; if ((w -= dt) < 0) { if (w > -1) sfx(SX_FAR, 0.6f + (rnd() & 127) / 256.0f); w = 20 + (rnd() & 255) / 8.0f; } }
    if (s_state == GS_MISSION && mote_just_pressed(in, MOTE_BTN_MENU)) { pause_menu(); if (s_state != GS_MISSION) return; }
    if (g_bot) { static MoteInput none; in = &none; } else
    player_control(in, dt);
    ai_update(dt);
    if (!g_bot) player_aim(dt); else { static int k; Mat3 cam; Vec3 eye = mech_eye(PLAYER, &cam); g_aim_range = world_ray(eye, cam.r[2], 800, 0); k = k % (MAXMECH - 1) + 1; Vec3 d = v3_sub(mech_centre(&g_mech[k]), eye); float l = v3_len(d); if (g_mech[k].alive) g_los[k] = l < 2 || world_ray(eye, v3_scale(d, 1 / l), l, 0) >= l - 2; }
    combat_update(dt);
    if (s_state == GS_MISSION && mission_update(dt)) {
#ifdef MOTE_HOST
        if (getenv("IRON_BOT")) fprintf(stderr, "  %s: ", g_contract.type == M_BOSS ? BOSS[g_contract.boss & 3].name : MISSION_NAME[g_contract.type]);
        if (getenv("IRON_BOT")) fprintf(stderr, "MISSION %s after %.0f s: kills %d, salvage %d, bonus %d, player health %d%%\n", g_result.won ? "WON" : "LOST", g_mission_t, g_result.kills, g_result.nsalv, g_result.bonus_done, (int)(mech_health(PLAYER) * 100));
#endif
        merc_debrief(); enter_base(0); return;
    }
    /* the camera: in the cockpit, shaken by steps, hits and the big guns */
    Mech *p = PLAYER; Mat3 cam; Vec3 eye = mech_eye(p, &cam);
    float sk = g_shake;
    float jx = sinf(s_t * 61) * sk, jy = cosf(s_t * 47) * sk;
    eye = v3_add(eye, v3_add(v3_scale(cam.r[0], jx * 0.05f), v3_scale(cam.r[1], jy * 0.07f)));
    cam = roll_frame(cam, jx * 0.006f);
    float fov = ZOOM_FOV[g_zoom];
#ifdef MOTE_HOST
    if (s_ext && getenv("IRON_EXT")) {                 /* IRON_EXT: stand back and look at the scene */
        float b = 30, h = 9, yaw = 0; sscanf(getenv("IRON_EXT"), "%f %f %f", &b, &h, &yaw);
        Mat3 f = yaw_frame(p->yaw + yaw);
        Vec3 tgt = v3_add(p->pos, v3(0, 6, 0));
        eye = v3_add(tgt, v3_add(v3_scale(f.r[2], -b), v3(0, h, 0)));
        Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw));
        cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw; fov = 50;
    }
    if (getenv("IRON_BOSSCAM")) {                       /* "distance height turn": look at the boss */
        float c[3] = { 40, 6, 0 }; sscanf(getenv("IRON_BOSSCAM"), "%f %f %f", &c[0], &c[1], &c[2]);
        for (int i = 4; i < MAXMECH; i++) if (g_mech[i].boss) {
            Mech *b = &g_mech[i]; Mat3 f = yaw_frame(b->yaw + c[2]);
            Vec3 tgt = v3_add(b->pos, v3(0, mech_height(b) * 0.5f, 0));
            eye = v3_add(b->pos, v3_add(v3_scale(f.r[2], c[0]), v3(0, c[1], 0))); eye.y = fmaxf(eye.y, world_h(eye.x, eye.z) + 2);
            Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw));
            cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw; fov = 55; s_ext = 1; break;
        }
    }
    if (getenv("IRON_CAM")) {                           /* "x y z  tx ty tz": a camera anywhere, heights above the ground there */
        float c[6] = { 0 }; sscanf(getenv("IRON_CAM"), "%f %f %f %f %f %f", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5]);
        eye = v3(c[0], world_h(c[0], c[2]) + c[1], c[2]); Vec3 tgt = v3(c[3], world_h(c[3], c[5]) + c[4], c[5]);
        Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw));
        cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw; fov = 60; s_ext = 1;
    }
#endif
    V.pos = eye; V.b = cam; V.tanh = tanf(fov * 0.5f * PI / 180);
    g_api->scene_camera(&cam, eye, fov);
    world_view();
    g_ntri = 0;
    world_draw();
#ifdef MOTE_HOST
    int nw = g_ntri;
#endif
    for (int i = s_ext && p->alive ? 0 : 1; i < MAXMECH; i++) if (g_mech[i].alive || g_mech[i].dying > 0) mech_draw(&g_mech[i]);
    combat_draw();
    if (s_state == GS_MISSION) mission_draw();
#ifdef MOTE_HOST
    { static int fr, mx, mw; if (g_ntri > mx) mx = g_ntri; if (nw > mw) mw = nw;
      if (getenv("IRON_PROF") && ++fr % 30 == 0) { fprintf(stderr, "tris %d (world %d) max %d (world %d) arena free %u\n", g_ntri, nw, mx, mw, (unsigned)g_api->arena_free()); } }
#endif
    /* the canopy sways against the view: with the stride, the turn, and every jolt */
    float a = clampf(fabsf(p->speed) / CHASSIS[p->chassis].speed, 0, 1);
    float wx = sinf(p->phase) * 2.2f * a + jx * 1.6f, wy = -fabsf(cosf(p->phase)) * 2.0f * a + 1.0f * a + jy * 1.8f;
    s_swx += (wx - s_swx) * fminf(1, 14 * dt); s_swy += (wy - s_swy) * fminf(1, 14 * dt);
}
static void g_overlay(uint16_t *fb) {
    paint_finish(fb);
#ifdef MOTE_HOST
    if (s_ext) return;
#endif
    if (s_state == GS_BASE) { merc_overlay(fb); return; }
    hud_draw(fb, s_swx, s_swy);
}
static const MoteGameVtbl k_vtbl = {
    .init = g_init, .update = g_update, .overlay = g_overlay,
    .config = { .depth = 1, .max_tris = 4200 },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Ironstride", "austinio7116");
MOTE_GAME_VERSION("1.3.0");
