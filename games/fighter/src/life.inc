/* What lives in the place and what the fight does to it: weather, splinters, marks on the wall, noise, the great moment.
 * Pictures only: it reads the fight and never changes it. */
typedef struct { Vec3 p, v; float life; uint16_t col; uint8_t size, spin; } Chip;
typedef struct { int16_t x, y; int8_t dx, dy; uint16_t z, col; uint8_t k, kind; } Dot;      /* kinds: 0 mixed line, 1 lighted line, 2 mixed block dx by dy */
#define CHIPS 36
#define MOTES 44
static Chip g_chip[CHIPS]; static Vec3 g_mote[MOTES]; static Dot g_dot[CHIPS + MOTES]; static uint8_t g_ndot, g_chipat; static float g_wind = 1, g_pour;
static void splinter(Vec3 p, Vec3 v, float life, uint16_t c, int size) { Chip *q = &g_chip[g_chipat++ % CHIPS]; q->p = p; q->v = v; q->life = life; q->col = c; q->size = size; q->spin = rnd(); }
static void splinters(Vec3 p, Vec3 out, int n, float sp) { const uint16_t *c = g_place->chip[s_ink > .6f]; for (int i = 0; i < n; i++) { Vec3 v = v3_add(v3_scale(out, sp * (.4f + rnf())), v3(rns() * sp, rnf() * sp * 1.6f, rns() * sp)); splinter(p, v, 40 + rnf() * 50, c[i % 3], 1 + (rnd() & 1)); } }
static void ripple(Vec3 p, float k) { int b = 0; for (int i = 0; i < 4; i++) if (g_rip[i].k < g_rip[b].k) b = i; g_rip[b].p = v3(p.x, 0, p.z); g_rip[b].r = .1f; g_rip[b].k = k; }
static void flash(float k, float r, float g, float b) { if (k < g_flash.k) return; g_flash.k = k; g_flash.r = r; g_flash.g = g; g_flash.b = b; }
static void mark(Vec3 p, float size) { static const uint8_t K[6] = { 0, 1, 2, 2, 1, 2 }; Mark *M; if (g_nmark < 6) M = &g_mark[g_nmark++]; else { memmove(g_mark, g_mark + 1, 5 * sizeof(Mark)); M = &g_mark[5]; } M->m = wall_m(p, 0); M->y = clampf(p.y, size * .35f, g_place->wallh - size * .20f); M->s = size; M->k = 1; M->kind = K[g_place->mat]; M->flip = rnd() & 1; }
static void stage_up(void) { if (!g_stage) { g_stage = 1; g_stage_t = 0; } }
/* The sea comes into the choir: dry in the first round, over the ankles in the second, deeper in each one after it, and it climbs through the last fifteen seconds. Looks only. */
static const Place place_drowned; static float g_deep;      /* metres over the floor */
static void arena_tide(int round, int clock, bool fight) {
    if (g_place != &place_drowned) { g_deep = g_flood = 0; return; }
    const float last = fight && clock < 900 ? 1 - clock / 900.0f : 0, to = fminf(.30f, (round > 0 ? .03f + .10f * round : 0) + .09f * last); g_deep += clampf(to - g_deep, -.0008f, .0008f); g_flood = clampf(g_deep / .10f, 0, 1);
}
static void arena_reset(void) { g_deep = 0;  g_stage = 0; g_stage_t = 0; g_loud = 0; g_cheer = 0; g_flood = 0; g_nmark = 0; g_gap.k = 0; g_flash.k = 0; g_pour = 0; g_slidev = 0; memset(g_decal, 0, sizeof g_decal); memset(g_chip, 0, sizeof g_chip); memset(g_rip, 0, sizeof g_rip); for (int i = 0; i < MOTES; i++) g_mote[i] = v3(rns() * 4, rnf() * 4, rns() * 4); }
static void arena_round(void) { g_loud = .5f; }      /* a new round: what is broken stays broken */
static void arena_event(int type, int who, int power, Vec3 at) {
    const Place *P = g_place; switch (type) {
    case EV_HIT: g_loud = fmaxf(g_loud, .15f + .25f * power); break; case EV_KO: g_loud = 1.6f; g_cheer = 2.2f; break; case EV_SUPER: g_loud = fmaxf(g_loud, .8f); break; case EV_GROUND: case EV_WAVE: g_loud = fmaxf(g_loud, .9f); break; case EV_LAND: if (g_flood > .3f || P->wet > 4) ripple(at, .8f); break;
    case EV_WALL: { Vec3 on; wall_m(at, &on); on.y = clampf(at.y, .3f, P->wallh - .1f); g_loud = 1.2f; if (P->mat != MAT_CLOTH) mark(on, .75f + .15f * power); const float a = atan2f(on.x, on.z); splinters(on, v3(-sinf(a), .3f, -cosf(a)), 22, .035f); break; }
    }
    if (P->event) P->event(type, who, power, at);
}
static void arena_step(void) {
    const Place *P = g_place; g_time++; g_slide += g_slidev * (1 / 60.0f); if (g_slide > 64) g_slide -= 64; g_loud *= .965f; g_cheer = g_cheer > .012f ? g_cheer - .012f : 0; if (g_loud < .01f) g_loud = 0; g_flash.k *= .86f; if (g_flash.k < .02f) g_flash.k = 0; if (g_stage) g_stage_t += 1 / 60.0f; for (int i = 0; i < 4; i++) if (g_rip[i].k > 0) { g_rip[i].r += .025f; g_rip[i].k -= .018f; }
    for (Chip *q = g_chip; q < g_chip + CHIPS; q++) { if (q->life <= 0) continue; q->life -= 1; q->p = v3_add(q->p, q->v); q->v.y -= .0042f; if (q->p.y < .015f) { q->p.y = .015f; q->v = v3(q->v.x * .5f, q->v.y * -.35f, q->v.z * .5f); if (fabsf(q->v.y) < .006f) q->v.y = 0; } }
    static const Vec3 V[8] = { { 0, 0, 0 }, { .012f, -.17f, .004f }, { .006f, -.013f, .004f }, { .014f, -.011f, .006f }, { .003f, .010f, .002f }, { .020f, -.001f, .006f }, { .01f, -.012f, .01f }, { .05f, -.03f, .01f } }; const Vec3 v = V[P->weather]; const float T = g_time * .03f; const Vec3 c = v3(cam.pos.x + cam.F.x * 4, 1.8f, cam.pos.z + cam.F.z * 4);
    if (P->weather) for (int i = 0; i < MOTES; i++) { Vec3 *p = &g_mote[i]; const float s = P->weather == W_RAIN ? 0 : .008f; p->x += v.x * g_wind + sinf(T + i) * s; p->y += v.y + (P->weather > 1 ? cosf(T * 1.3f + i * 2) * s * .5f : 0); p->z += v.z * g_wind + cosf(T * .8f + i * 3) * s; if (p->x < c.x - 4) p->x += 8; if (p->x > c.x + 4) p->x -= 8; if (p->z < c.z - 4) p->z += 8; if (p->z > c.z + 4) p->z -= 8; if (p->y < 0) p->y += 4; if (p->y > 4) p->y -= 4; }
    if (P->step) P->step();
}
static Dot *dot_at(Vec3 p, int kind, uint16_t c, float k) { float x, y, z; if (g_ndot >= CHIPS + MOTES || !project(p, &x, &y, &z) || z < 1.6f || x < -4 || x > 131 || y < -20 || y > 131) return 0; Dot *d = &g_dot[g_ndot++]; d->x = (int16_t)x; d->y = (int16_t)y; d->z = (uint16_t)clampf(ZK / z, 0, 65535); d->col = c; d->k = (uint8_t)(clampf(k, 0, 1) * 32); d->kind = kind; d->dx = d->dy = 1; return d; }
/* once a frame, after the camera */
static void arena_layout(void) {
    const Place *P = g_place; g_ndot = 0; const uint16_t wc = P->wcol[s_ink > .5f];
    for (const Chip *q = g_chip; q < g_chip + CHIPS; q++) if (q->life > 0) { Dot *d = dot_at(q->p, 2, q->col, q->life / 12); if (d) { const bool f = (q->spin + (int)(q->life * .3f)) & 1 && q->v.y != 0; d->dx = q->size + f; d->dy = q->size + !f; } }
    if (P->weather) for (int i = 0; i < MOTES; i++) { const float far = v3_len(v3_sub(g_mote[i], cam.pos)); if (g_stage == 0 && g_pour < 0) break; Dot *d; switch (P->weather) {
        case W_RAIN: d = dot_at(g_mote[i], 0, wc, .42f); if (d) { d->dx = 0; d->dy = (int8_t)clampf(26 / far, 2, 12); } break;
        case W_SNOW: d = dot_at(g_mote[i], 2, wc, .85f); if (d) d->dx = d->dy = far < 3.6f ? 2 : 1; break;
        case W_PETAL: case W_PAGE: d = dot_at(g_mote[i], 2, i & 1 ? wc : P->chip[s_ink > .5f][i % 3], .95f); if (d) { const int f = (g_time / 7 + i * 5) % 4, b = P->weather == W_PAGE ? 2 : 1; d->dx = b + (f & 1 ? 1 : f ? 2 : 1); d->dy = b + (f == 1); } break;
        case W_EMBER: d = dot_at(g_mote[i], 1, wc, (g_time + i * 7) & 8 ? .9f : .45f); break;
        case W_DUST: d = dot_at(g_mote[i], 0, wc, .22f); if (d) { d->dx = (int8_t)(cam.R.x > 0 ? 5 : -5); d->dy = 0; } break;
        case W_SPRAY: d = dot_at(g_mote[i], 0, wc, .3f); if (d) { d->dx = (int8_t)(cam.R.x * 7); d->dy = 3; } break; } }
}
/* what of a body is under the water: a point at depth z lies lower than the surface when its row is lower than the row of the surface at that depth, and 1/z is what the depth buffer holds */
static __attribute__((noinline)) void arena_water(const Work *W, uint16_t *fb, int top) {
    if (g_deep < .004f || top + 8 < cam.hz) return; const float per = (cam.pos.y - g_deep) * cam.f / ZK; const uint8_t *wp = g_atlas + g_place->spr[0].y * 256 + g_place->spr[0].x; Tint N; tint(&N, g_place->spr);
    for (int y = 0; y < 8; y++, fb += 128) {
        const float dy = y + top + .5f - cam.hz; if (dy <= 0) continue; const uint16_t *z = W->z[y * 2]; const int most = (int)fminf(65535, dy / per), T = g_time >> 3;
        for (int x = 0; x < 128; x++) {
            const int q = z[x * 2]; if (!q) continue; const int lap = (g_wave[(x * 3 + T * 5) & 63] - 128) * (most >> 5) >> 9; const int in = most + lap - q; if (in <= 0) continue;      /* the surface laps at the leg */
            const uint32_t c = SPREAD(fb[x]); if (in * 90 < most) { fb[x] = FOLD(addsat(scale32(c, 20), scale32(0x07E0F81Fu, 13))); continue; }      /* foam where it meets the body */
            fb[x] = FOLD(mixs(scale32(c, 24), N.c[wp[(((y + top) * 3 + T) & 63) * 256 + ((x + T) & 63)] >> N.sh & N.m & 255], 15)); }
    }
}
/* over the bodies, eight rows; hidden by whatever stands nearer */
static __attribute__((noinline)) void arena_over(const Work *W, uint16_t *fb, int s) {
    const int top = s * 8; for (const Dot *d = g_dot; d < g_dot + g_ndot; d++) {
        const uint32_t c = SPREAD(d->col); if (d->kind == 2) { if (d->y >= top + 8 || d->y + d->dy <= top) continue; for (int y = d->y; y < d->y + d->dy; y++) for (int x = d->x; x < d->x + d->dx; x++) { if (y < top || y >= top + 8 || (unsigned)x > 127 || W->z[(y - top) * 2][x * 2] > d->z) continue; uint16_t *f = fb + (y - top) * 128 + x; *f = FOLD(mixs(SPREAD(*f), c, d->k)); } continue; }
        const int ax = d->dx < 0 ? -d->dx : d->dx, ay = d->dy < 0 ? -d->dy : d->dy, n = (ax > ay ? ax : ay) + 1; if (d->y >= top + 8 || d->y + d->dy < top) continue;
        for (int i = 0; i < n; i++) { const int x = d->x + d->dx * i / n, y = d->y + d->dy * i / n - top; if ((unsigned)y > 7 || (unsigned)x > 127 || W->z[y * 2][x * 2] > d->z) continue; uint16_t *f = fb + y * 128 + x; const uint32_t e = SPREAD(*f); *f = FOLD(d->kind ? addsat(e, scale32(c, d->k)) : mixs(e, c, d->k)); }
    }
}
