/* MotoKart 2: the menu, the Grand Prix (four races, points, the podium, trophies) and the time trial against your own best lap. */
#define NCUP 4
static const struct { const char *name; uint16_t col; } CUP[NCUP] = { { "BREEZE CUP", MOTE_RGB565(126, 226, 150) }, { "EMBER CUP", MOTE_RGB565(255, 158, 96) }, { "SKYLINE CUP", MOTE_RGB565(130, 200, 255) }, { "THUNDER CUP", MOTE_RGB565(206, 166, 255) } };      /* the four circuits of cup c are maps c * 4 .. c * 4 + 3 */
static const uint8_t PTS[NKART] = { 10, 7, 5, 3, 2, 1 };
static int g_leg, g_tablet, g_newcup;                             /* which race of the four; how long the table has been up; 1 + the cup that has just opened */
static uint8_t g_pts[NDRV], g_gain[NDRV], g_order[NKART];         /* by driver; and the drivers from first to last */
static int cup_open(int c) { return c < 2 || (c == 2 ? cup_place(0) || cup_place(1) : cup_place(2)); }
static int mirror_open(void) { return g_mode == MODE_TWO || cup_place(3) > 0; }
static void gp_start(void) { g_leg = 0; memset(g_pts, 0, sizeof g_pts); memset(g_gain, 0, sizeof g_gain); cast_new(); for (int i = 0; i < NKART; i++) g_order[i] = g_cast[i]; load_map(g_cup * 4, 1); race_reset(); }
static void gp_score(void) {                                      /* the places at the moment the player crosses the line count */
    memset(g_gain, 0, sizeof g_gain); for (int i = 0; i < NKART; i++) { const int p = kart[i].place; if (p >= 1 && p <= NKART) { g_gain[kart[i].driver] = PTS[p - 1]; g_pts[kart[i].driver] += PTS[p - 1]; } }
    for (int i = 0; i < NKART; i++) g_order[i] = g_cast[i]; for (int i = 1; i < NKART; i++) for (int j = i; j > 0; j--) { const int a = g_order[j - 1], b = g_order[j]; if (g_pts[b] > g_pts[a] || (g_pts[b] == g_pts[a] && g_gain[b] > g_gain[a])) { g_order[j - 1] = (uint8_t)b; g_order[j] = (uint8_t)a; } else break; }      /* equal points: the better last race is in front */
}
static int gp_place(void) { for (int i = 0; i < NKART; i++) if (g_order[i] == g_driver) return i + 1; return NKART; }
static Vec3 s_podp; static Mat3 s_podb;
static void podium_start(void) {
    const int p = gp_place(), had = drv_mask(); g_newcup = 0; int was[NCUP]; for (int c = 0; c < NCUP; c++) was[c] = cup_open(c); uint8_t *t = trophy(g_difficulty, g_cup); if (p <= 3 && (!*t || p < *t)) *t = (uint8_t)p; for (int c = 0; c < NCUP; c++) if (cup_open(c) && !was[c]) g_newcup = c + 1; new_driver(had); save_best();
    karts_reset(); items_reset(); show_reset(); g_nk = 3; const int s = seg_back(9); const Seg *S = &sg[s]; s_podb.r[1] = v3(0, 1, 0); s_podb.r[2] = v3_norm(v3(-S->f.x, 0, -S->f.z)); s_podb.r[0] = v3_cross(s_podb.r[1], s_podb.r[2]); s_podp = S->c; s_podp.y += .02f;
    static const float X[3] = { 0, 2.7f, -2.7f }, H[3] = { 1.5f, 1.0f, .6f }; for (int i = 0; i < 3; i++) { Kart *k = &kart[i]; k->driver = g_order[i]; k->is_player = 0; k->seg = s; k->pos = v3_add(s_podp, v3_scale(s_podb.r[0], X[i])); k->pos.y += H[i] + RIDE_H; k->yaw = atan2f(s_podb.r[2].x, s_podb.r[2].z); k->speed = 0; k->item = ITEM_NONE; }
    g_state = ST_PODIUM; g_timer = 0; cam_yaw = kart[0].yaw + PI_; if (p <= 3) { snd(S_FANFARE, 1); snd_later(S_CHEER, .8f, 0, .8f); } else snd(S_AWW, 1);
}
static void podium_draw_scene(void) {
    const float a = kart[0].yaw + .42f * sinf(g_timer * .45f), r = 8.8f - 1.6f * sstep(0, 2.5f, g_timer); Vec3 c = s_podp; c.y += 1.75f; Vec3 e = v3(c.x + sinf(a) * r, c.y + 1.5f, c.z + cosf(a) * r); cam_pos = e; draw_scene(e, c, 60, kart[0].seg);
}
/* ---- time trial: the best lap is kept as a trail of places, five to a second ---- */
#define GH_N 236                                                  /* 47 seconds */
typedef struct { uint16_t n; uint8_t driver, map; uint32_t ms; int16_t p[GH_N][2]; } Ghost;
static struct { uint32_t magic; Ghost g[4]; } s_gh; static Ghost s_rec; static int s_ghset = -1, s_ghnew; static Kart s_gk;
#define GH_MAGIC 0x324B4748u
typedef char ghosts_fit[sizeof s_gh <= 4088 ? 1 : -1];
static void ghosts_load(void) { const int q = g_map_sel / 4; if (q == s_ghset) return; s_ghset = q; if (mote->load(1 + q, &s_gh, sizeof s_gh) != (int)sizeof s_gh || s_gh.magic != GH_MAGIC) memset(&s_gh, 0, sizeof s_gh); s_gh.magic = GH_MAGIC; for (int i = 0; i < 4; i++) if (s_gh.g[i].n > GH_N || s_gh.g[i].driver >= NDRV) s_gh.g[i].n = 0; }
static void ghost_lap(uint32_t ms) { Ghost *g = &s_gh.g[g_map_sel & 3]; if (s_rec.n > 20 && s_rec.n < GH_N && (!g->n || ms < g->ms)) { *g = s_rec; g->ms = ms; g->driver = (uint8_t)g_driver; g->map = (uint8_t)g_map_sel; s_ghnew = 1; } s_rec.n = 0; }
static void ghost_save(void) { if (s_ghnew) { s_ghnew = 0; mote->save(1 + s_ghset, &s_gh, sizeof s_gh); } }
static void ghost_run(float dt) {
    const Kart *k = &kart[0]; const int i = (int)(k->laptime * 5); if (i == s_rec.n && i < GH_N) { s_rec.p[i][0] = (int16_t)(k->pos.x * 128); s_rec.p[i][1] = (int16_t)(k->pos.z * 128); s_rec.n++; }
    const Ghost *g = &s_gh.g[g_map_sel & 3]; if (!g->n || g_state != ST_RACE) return; const float f = k->laptime * 5; int a = (int)f; if (a > g->n - 2) return; const float u = f - a; const float x0 = g->p[a][0] / 128.0f, z0 = g->p[a][1] / 128.0f, x1 = g->p[a + 1][0] / 128.0f, z1 = g->p[a + 1][1] / 128.0f;
    if (a == 0) s_gk.seg = kart[0].seg; s_gk.driver = g->driver; s_gk.pos.x = x0 + (x1 - x0) * u; s_gk.pos.z = z0 + (z1 - z0) * u; if ((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0) > .05f) s_gk.yaw += angwrap(atan2f(x1 - x0, z1 - z0) - s_gk.yaw) * mote_clampf(10 * dt, 0, 1); else s_gk.yaw = atan2f(sg[s_gk.seg].f.x, sg[s_gk.seg].f.z);
    float lat, prog, y, wid; Vec3 fw, r; s_gk.seg = track_query(s_gk.pos, s_gk.seg, &lat, &prog, &y, &fw, &r, &wid); y = fmaxf(floor_y(s_gk.pos.x, s_gk.pos.z, s_gk.seg, lat, wid, y), sg[s_gk.seg].kind == K_GAP ? y : -900) + RIDE_H; s_gk.pos.y = a == 0 || y > s_gk.pos.y ? y : s_gk.pos.y + (y - s_gk.pos.y) * mote_clampf(7 * dt, 0, 1); s_gk.pitch = fw.y * 1.2f; s_gk.speed = 1;
}
static void ghost_draw(void) {                                    /* the driver of that lap in one pale blue */
    const Ghost *g = &s_gh.g[g_map_sel & 3]; if (g_mode != MODE_TIME || g_state != ST_RACE || !g->n || (int)(kart[0].laptime * 5) > g->n - 2 || flatd(s_gk.pos, kart[0].pos) < 1.2f || !in_view(s_gk.pos, 110, 2)) return;
    static MoteRigLocal loc[9]; const MoteRig *rig = DRV[g->driver].far; mote_rig_eval(rig, 0, loc); Mat3 m = m3_identity(); m3_rotate_local(&m, 1, s_gk.yaw); m3_rotate_local(&m, 0, -s_gk.pitch); Vec3 p = s_gk.pos; p.y -= RIDE_H - .015f; mote_rig_draw_locals_tint(mote, rig, loc, p, m, KART_LOOK, MOTE_RGB565(150, 206, 255));
}
static void draw_props_of_mode(void) { if (g_state == ST_PODIUM) mote_model_draw_ex(mote, &podium, s_podp, s_podb, 1); else if (g_state != ST_TITLE) { chal_draw(); ghost_draw(); battle_draw(); } }
