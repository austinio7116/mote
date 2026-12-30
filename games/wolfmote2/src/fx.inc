/* Everything short lived: sparks, dust, blood, explosions, marks left behind, the shots themselves; and the list of figures for the picture. Looks only: nothing here changes play. */
typedef struct { float x, y, z, vx, vy, vz, t; uint16_t col; uint8_t size, grav; } Part;
static Part pt[72]; static int npt;
typedef struct { float x, y, z, t, len, wh; uint8_t kind, var; } Anim;      /* kind 0 explosion, 1 dust, 2 blood, 3 blue flash, 4 dark smoke */
static Anim an[24]; static int nan_;
typedef struct { float ax, az, bx, bz, y, wh; uint8_t kind, on; int8_t cx, cz; } Mark; static Mark mk[28]; static int nmk;      /* 0 bullet hole, 1 blood, 2 burn */
typedef struct { float x, z, r; uint8_t on; } Burn; static Burn burn[8]; static int nburn;
typedef struct { float ax, ay, az, bx, by, bz, t, len; uint8_t en; } Shot; static Shot sh_[16]; static int nsh;
typedef struct { float x, z, t; uint8_t kind; } Glow; static Glow gl[6]; static int ngl;      /* light left by a blast */
static float fr(float a, float b) { return a + mote_frand() * (b - a); }
static void part(float x, float y, float z, float vx, float vy, float vz, float t, uint16_t col, int size, int grav) { pt[npt++ % 72] = (Part){ x, y, z, vx, vy, vz, t, col, (uint8_t)size, (uint8_t)grav }; }
static void anim(int kind, float x, float y, float z, float wh, float len) { an[nan_++ % 24] = (Anim){ x, y, z, 0, len, wh, (uint8_t)kind, (uint8_t)(mote_rand() & 3) }; }
static void glow_at(float x, float z, int kind, float t) { gl[ngl++ % 6] = (Glow){ x, z, t, (uint8_t)kind }; }
static void fx_clear(void) { memset(pt, 0, sizeof pt); memset(an, 0, sizeof an); memset(mk, 0, sizeof mk); memset(burn, 0, sizeof burn); memset(sh_, 0, sizeof sh_); memset(gl, 0, sizeof gl); }
static void add_mark(const Hit *h, float x, float z, float y, float wh, int kind) {      /* flat on the wall that was hit */
    if (h->kind == 3 || h->kind == 0) return; float r = wh * .5f; mk[nmk++ % 28] = h->side ? (Mark){ x - r, z, x + r, z, y, wh, (uint8_t)kind, 1, (int8_t)h->cx, (int8_t)h->cz } : (Mark){ x, z - r, x, z + r, y, wh, (uint8_t)kind, 1, (int8_t)h->cx, (int8_t)h->cz };
}
static void sparks(float x, float y, float z, float nx, float nz, int n, int blue) { for (int i = 0; i < n; i++) part(x, y, z, nx * fr(.4f, 2.2f) + fr(-.9f, .9f), fr(-.2f, 1.9f), nz * fr(.4f, 2.2f) + fr(-.9f, .9f), fr(.12f, .34f), blue ? (i & 1 ? MOTE_RGB565(120, 200, 255) : MOTE_RGB565(230, 246, 255)) : i & 1 ? MOTE_RGB565(255, 190, 70) : MOTE_RGB565(255, 244, 190), 1, 1); }
/* a shot from ox, oz along dx, dz meets wall or door: dust, sparks, a hole */
static float wall_hit(float ox, float oz, float dx, float dz, int blue, float *hx, float *hz) {
    Hit h; DHit d[2]; cast_ray(ox, oz, dx, dz, &h, d); float t = h.t, x = ox + dx * (t - .02f), z = oz + dz * (t - .02f), nx = h.side ? 0 : dx > 0 ? -1 : 1, nz = h.side ? dz > 0 ? -1 : 1 : 0, y = fr(.40f, .60f); if (hx) { *hx = x; *hz = z; }
    add_mark(&h, ox + dx * t, oz + dz * t, y, blue ? .16f : .075f, blue ? 2 : 0); sparks(x, y, z, nx, nz, blue ? 7 : 5, blue); if (!blue) anim(1, x + nx * .05f, y - .10f, z + nz * .05f, .24f, .34f); return t;
}
static void blood(float x, float z, float dx, float dz, int much) {      /* dx, dz: the way the shot was going */
    anim(2, x - dx * .16f, .34f, z - dz * .16f, much ? .5f : .34f, .26f); for (int i = 0; i < (much ? 10 : 5); i++) part(x, fr(.4f, .62f), z, dx * fr(-.6f, 1.6f) + fr(-.7f, .7f), fr(0, 1.7f), dz * fr(-.6f, 1.6f) + fr(-.7f, .7f), fr(.3f, .6f), i & 1 ? MOTE_RGB565(170, 14, 14) : MOTE_RGB565(120, 6, 10), i & 1 ? 2 : 1, 1);
    if (much) { Hit h; DHit d[2]; cast_ray(x, z, dx, dz, &h, d); if (h.t < 1.9f) add_mark(&h, x + dx * h.t, z + dz * h.t, fr(.4f, .56f), fr(.34f, .5f), 1); }
}
static void add_boom(float x, float z, int big) {      /* the game's own calls: 1 an explosion, 2 a burst of flame, 0 a spark in the open */
    if (!big) { sparks(x, .45f, z, 0, 0, 5, 0); return; }
    if (big == 2) { anim(0, x, .14f, z, .72f, .30f); anim(4, x, .4f, z, .4f, .6f); glow_at(x, z, 2, .30f); burn[nburn++ % 8] = (Burn){ x, z, fr(.26f, .36f), 1 }; sparks(x, .4f, z, 0, 0, 6, 0); return; }      /* the flamer: a burst of flame that leaves the view clear */
    anim(0, x, .06f, z, 1.25f, .52f); for (int i = 0; i < 3; i++) anim(4, x + fr(-.3f, .3f), fr(.25f, .5f), z + fr(-.3f, .3f), fr(.4f, .6f), fr(.8f, 1.2f)); glow_at(x, z, 0, .45f); burn[nburn++ % 8] = (Burn){ x, z, fr(.45f, .6f), 1 };
    for (int i = 0; i < 14; i++) { float a = fr(0, 6.283f), v = fr(.8f, 3.2f); part(x, .4f, z, sinf(a) * v, fr(.8f, 3.2f), cosf(a) * v, fr(.35f, .8f), i % 3 ? MOTE_RGB565(255, 170, 60) : MOTE_RGB565(70, 62, 58), i % 3 ? 1 : 2, 1); }
}
static void debris(float x, float z, uint16_t a, uint16_t b, int n) { for (int i = 0; i < n; i++) part(x + fr(-.15f, .15f), fr(.1f, .5f), z + fr(-.15f, .15f), fr(-1.5f, 1.5f), fr(.4f, 2.3f), fr(-1.5f, 1.5f), fr(.5f, .9f), i & 1 ? a : b, i % 3 == 0 ? 3 : 2, 1); anim(1, x, .08f, z, .5f, .5f); }
static void add_shot(float ax, float ay, float az, float bx, float by, float bz, int en) { sh_[nsh++ % 16] = (Shot){ ax, ay, az, bx, by, bz, .09f, .09f, (uint8_t)en }; }
static void fx_tick(float dt) {
    for (int i = 0; i < 72; i++) { Part *p = &pt[i]; if (p->t <= 0) continue; p->t -= dt; if (p->grav) p->vy -= 6.5f * dt; p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt; if (p->y < .01f) { p->y = .01f; p->vx = p->vz = 0; p->vy = p->vy < -1.2f ? -p->vy * .3f : 0; } int cx = (int)p->x, cz = (int)p->z; if (cx < 0 || cz < 0 || cx >= MW || cz >= MH || (g_wall[cz][cx] && g_wall[cz][cx] != 3)) p->t = 0; }
    for (int i = 0; i < 24; i++) if (an[i].len > 0) { an[i].t += dt; if (an[i].kind == 4) an[i].y += dt * .22f; if (an[i].t >= an[i].len) an[i].len = 0; }
    for (int i = 0; i < 16; i++) if (sh_[i].t > 0) sh_[i].t -= dt; for (int i = 0; i < 6; i++) if (gl[i].t > 0) gl[i].t -= dt;
    for (int i = 0; i < 28; i++) if (mk[i].on && g_wall[mk[i].cz][mk[i].cx] == 0) mk[i].on = 0;      /* the wall it was on has gone */
}

static int gun_light;      /* the player's own shot this frame */
static void muzzle_at(float *x, float *y); static int gun_new(void);
static float g_foedt = .033f;
#include "foes.inc"
static void boss_lights(void); static int boss_shake(void);
#include "open.inc"
static void view_build(void) {
    cam_x = px; cam_z = pz; cam_fx = sinf(yaw); cam_fz = cosf(yaw); v_hor = v_h / 2 + boss_shake(); nspr = ndec = ndl = 0;
    if (muzzle > 0) { int q = WPN[cur_w].autofire ? 1 : 2; add_dl(px + cam_fx * .8f, pz + cam_fz * .8f, 3.4f, 34 * q, 25 * q, 11 * q); }      /* a machine gun must not make the whole picture flash */
    for (int i = 0; i < 6; i++) if (gl[i].t > 0) { float k = gl[i].t * 2.4f; if (k > 1) k = 1; gl[i].kind ? add_dl(gl[i].x, gl[i].z, 2.4f, (int)(20 * k), (int)(90 * k), (int)(200 * k)) : gl[i].kind == 2 ? add_dl(gl[i].x, gl[i].z, 2.8f, (int)(120 * k), (int)(62 * k), (int)(18 * k)) : add_dl(gl[i].x, gl[i].z, 4.2f, (int)(210 * k), (int)(112 * k), (int)(40 * k)); }
    for (int i = 0; i < 12; i++) if (g_pr[i].live && g_pr[i].kind != 1) g_pr[i].kind ? add_dl(g_pr[i].x, g_pr[i].z, 2.6f, 20, 80, 170) : add_dl(g_pr[i].x, g_pr[i].z, 3.2f, 190, 96, 30);
    for (int i = 0; i < g_nen; i++) if (g_en[i].alive && g_en[i].fireanim > .16f && g_en[i].type != EN_RUSH && g_en[i].type != EN_BOSS) add_dl(g_en[i].x, g_en[i].z, 2.6f, 130, 90, 36);
    boss_lights();
    if (g_dm && rp_hp > 0 && rp_fire_t > .12f) add_dl(rp_dx2, rp_dz2, 2.6f, 130, 90, 36);
    tex_open(); build_rays();
    for (int i = 0; i < 8; i++) if (burn[i].on) put_mark(2, burn[i].x, burn[i].z, burn[i].r, 13);
    for (int i = 0; i < g_nco; i++) { float g = g_co[i].t; put_mark(1, g_co[i].x, g_co[i].z, .16f + .24f * (g > 1 ? 1 : g), 0); }
    for (int i = 0; i < g_nsc; i++) {
        Scenery *s = &g_sc[i]; int t = s->type; const typeof(SCP[0]) *q = &SCP[t];
        if (t == SC_BANNER) { float ax = s->x, az = s->z, fx_ = ax - floorf(ax), fz_ = az - floorf(az), w = q->wh * .5f; if (fx_ < .3f || fx_ > .7f) { float x = floorf(ax) + (fx_ < .5f ? .012f : .988f); put_flat(&one_banner, x, az - w, x, az + w, q->y, q->wh); } else { float z = floorf(az) + (fz_ < .5f ? .012f : .988f); put_flat(&one_banner, ax - w, z, ax + w, z, q->y, q->wh); } continue; }
        static const uint8_t SHW[13] = { 24, 16, 27, 20, 24, 27, 36, 0, 0, 18, 30, 23, 0 }; if (SHW[t]) put_mark(0, s->x, s->z, SHW[t] * .0145f, 19);
        put_sprite(&props, q->cell, s->x, q->y - q->wh * .5f, s->z, q->wh, 0, q->glow);
        if (q->glow) { Spr *g = put_sprite(&lampglow, 0, s->x - cam_fx * .02f, (t == SC_HANGLAMP ? .62f : q->y + q->wh * (t == SC_CANDLE ? .40f : t == SC_TORCH ? .30f : .28f)) - q->wh * .62f, s->z - cam_fz * .02f, q->wh * 1.24f, 1, 1); if (g) { float f = .80f + .07f * sinf(g_time * 6.3f + i * 3.7f) + .05f * sinf(g_time * 14.1f + i * 1.3f); g->lr = (uint8_t)(150 * f); } }
    }
    for (int i = 0; i < g_npk; i++) {
        Pickup *p = &g_pk[i]; if (p->taken) continue; put_mark(0, p->x, p->z, p->type == PK_WEAPON ? .27f : p->type == PK_KEY || p->type == PK_KEY2 ? .11f : .2f, 18);
        if (p->type == PK_WEAPON) put_sprite(&gside, p->variant, p->x, 0, p->z, .30f, 0, 0); else if (p->type >= PK_FUEL && p->type <= PK_CELLS) put_sprite(&ammo3, p->type - PK_FUEL, p->x, 0, p->z, .28f, 0, 0);
        else { static const uint8_t TCELL[6] = { 2, 3, 4, 5, 6, 9 }; int c = p->type == PK_KEY || p->type == PK_KEY2 ? 10 : p->type == PK_TREAS ? TCELL[p->variant] : p->type == PK_AMMO ? 7 : p->type == PK_AMMO2 ? 8 : p->type == PK_HEALTH2 ? 1 : 0; float wh = p->type == PK_TREAS && p->variant == 4 ? .5f : .4f; if (p->type == PK_KEY2) put_sprite(&silverkey, 0, p->x, 0, p->z, .36f, 0, 0); else put_sprite(&props, c, p->x, 0, p->z, wh, 0, 0); }
    }
    if (g_dm) for (int i = 0; i < MAX_DROP; i++) if (dm_drop[i].live) { put_mark(0, dm_drop[i].x, dm_drop[i].z, .27f, 18); put_sprite(&gside, dm_drop_best(dm_drop[i].mask), dm_drop[i].x, .05f + .05f * sinf(g_time * 3 + i), dm_drop[i].z, .34f, 0, 0); }
    figure = 1;
    foe_tick(g_foedt);
    for (int i = 0; i < g_nen; i++) foe_list(i);
    if (g_dm) for (int i = 0; i < g_nco; i++) foe_draw(EN_CMDO, foe_dead(0, g_co[i].t), g_co[i].x, g_co[i].z, 0, 0);
    if (g_dm && rp_hp > 0 && dm_started) {      /* the other player is a Mask */
        static float wd, ox, oz; float a = rp_dx2 - ox, b = rp_dz2 - oz, d = sqrtf(a * a + b * b); if (d < .5f) wd += d; ox = rp_dx2; oz = rp_dz2;
        foe_draw(EN_CMDO, rp_hit_t > 0 ? 7 : rp_fire_t > .1f ? 6 : rp_fire_t > 0 ? 5 : rp_moving ? 1 + ((int)(wd * 4.2f) & 3) : 0, rp_dx2, rp_dz2, rp_fire_t > .14f, 0); }
    figure = 0;
    for (int i = 0; i < 28; i++) if (mk[i].on) put_flat(mk[i].kind == 1 ? &fx_splat : mk[i].kind ? &fx_scorch : &fx_hole, mk[i].ax, mk[i].az, mk[i].bx, mk[i].bz, mk[i].y, mk[i].wh);
    for (int i = 0; i < 12; i++) if (g_pr[i].live) { Proj P_ = g_pr[i], *p = &P_; float hy = .45f; { float k = 1 - (2.2f - P_.life) * 4.5f, mx, my; if (k > 0 && gun_new()) { muzzle_at(&mx, &my); k *= .55f / 91.4f; P_.x += cam_fz * (mx - 64) * k; P_.z -= cam_fx * (mx - 64) * k; hy -= (my - 62) * k; } }      /* it leaves from the gun's own mouth and joins the line of the shot */ int f = (int)(g_time * 16) + i; float w = p->kind == 0 ? .34f : p->kind == 1 ? .28f : .24f; put_mark(0, p->x, p->z, .14f, p->kind == 1 ? 14 : 0); put_sprite(p->kind == 0 ? &fx_fire : p->kind == 1 ? &fx_ball : &fx_plasma, p->kind == 0 ? f % 3 : p->kind == 1 ? 0 : f & 1, p->x, hy - w * .5f, p->z, w, 0, p->kind != 1); if (p->kind != 1) { Spr *g = put_sprite(p->kind ? &blueglow : &lampglow, 0, p->x - cam_fx * .02f, hy - w * 1.1f, p->z - cam_fz * .02f, w * 2.2f, 1, 1); if (g) g->lr = 170; } }
    for (int i = 0; i < 24; i++) if (an[i].len > 0) { Anim *a = &an[i]; float t = a->t / a->len; if (a->kind == 0) put_sprite(&fx_boom, (int)(t * 8) > 7 ? 7 : (int)(t * 8), a->x, a->y, a->z, a->wh, 0, 1); else if (a->kind == 2) put_sprite(&fx_blood, (int)(t * 4) > 3 ? 3 : (int)(t * 4), a->x, a->y, a->z, a->wh, 0, 0); else { Spr *s = put_sprite(&fx_puff, (int)(t * 4) > 3 ? 3 : (int)(t * 4), a->x, a->y, a->z, a->wh, 0, 0); if (s && a->kind == 4) { s->lr = s->lr * 2 / 5; s->lg = s->lg * 2 / 5; s->lb = s->lb * 2 / 5; } } }
    sort_sprites(); spr_open();
}
static int hidden(int x, int y, float z) { if ((unsigned)x >= 128 || y < 0 || y >= v_h || z > c_w[x].z) return 1; for (int i = 0; i < c_nd[x]; i++) if (z > c_d[i][x].z && y < c_d[i][x].y1) return 1; return 0; }
static void fx_draw(uint16_t *fb) {      /* over the finished picture: sparks, drops, shots */
    for (int i = 0; i < 72; i++) { Part *p = &pt[i]; float vx, vz; if (p->t <= 0 || !to_view(p->x, p->z, &vx, &vz)) continue; float k = FOC / vz; int x = (int)(64 + vx * k), y = (int)(v_hor + (.5f - p->y) * k), s = (int)(p->size * k * .011f + .7f); if (s < 1) s = 1; if (s > 4) s = 4; if (hidden(x, y, vz)) continue; mote->draw_rect(fb, x, y, s, s, p->col, 1, 0, v_h); }
    for (int i = 0; i < 16; i++) { Shot *s = &sh_[i]; if (s->t <= 0) continue; float ph = 1 - s->t / s->len, a = ph * 1.1f - .15f, b = a + .42f, ax, az, bx, bz; if (a < 0) a = 0; if (b > 1) b = 1; to_view(s->ax, s->az, &ax, &az); to_view(s->bx, s->bz, &bx, &bz);
        for (int j = 0; j < 40; j++) { float t = a + (b - a) * j * (1 / 39.f), z = az + (bz - az) * t; if (z < .2f) continue; float k = FOC / z; int x = (int)(64 + (ax + (bx - ax) * t) * k), y = (int)(v_hor + (.5f - (s->ay + (s->by - s->ay) * t)) * k); if (hidden(x, y, z)) continue; fb[y * 128 + x] = addc(fb[y * 128 + x], 0xFFD070, 60 + j * 4); } }
}
