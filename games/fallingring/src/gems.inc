/* ---------------- what the crystals do ---------------- beyond what stands in wound() and shot_() */
enum { NHIT = 5, NMINE = 6 }; typedef struct { float d; int8_t f, g, el; uint8_t kid, lucky; } Struck; static Struck s_hq[NHIT]; static int s_nhq;      /* who was hit in this picture, and how hard: worked off in aftermath() */
static struct { float x, y, z, d, t; uint8_t g; } s_mine[NMINE]; static float s_ward, s_safe, s_block, s_thorn; static int8_t s_by_ = -1; static int s_kill0;
static float s_crit = 1; static int s_el = -1, s_ghost, s_fuse, s_kid, s_lucky; static uint32_t s_passed, s_full; static uint8_t s_nth[2];
#define SEES(...) (s_ghost || sees(__VA_ARGS__))
static void wound(Foe *f, float d, int from); static void spark(float x, float y, float z, float v, float r, float t, const uint8_t *c); static void burst(float x, float y, float z, float r, float d, const Foe *not_);
static inline float own_(const Foe *f) { return KIND[f->who].hp * harder(.16f) * (f->part >= 0 ? NOW.tough * .1f : 1); }
/* fire, frost and lightning can come from the prism as well */
static int lv_(const Gun *g, int p) { return has(g, p) ? run.lvl[p] : p - P_EMBER == s_el && has(g, P_PRISM) ? run.lvl[P_PRISM] : 0; }
/* you are hit: the shield takes a real blow, thorns remember who it was. 1: nothing happens to you */
static NOINL int warded(float d) { if (s_safe > 0) return 1; if (run.lvl[P_THORNS] && s_who >= 0) { s_by_ = s_who; s_thorn = much(P_THORNS, 14, 8) + d; } if (d < 3 || !run.lvl[P_SHIELD] || s_ward > 0) return 0; s_ward = much(P_SHIELD, 18, -4); s_block = .5f; me.shake = .15f; TAKE(c_ping, N_PING, 1, .7f, 1); mote->rumble(.25f, 70); return 1; }
static NOINL void revive(void) { run.lvl[P_SERUM] = 0; me.hp = maxhp() * .5f; s_safe = 2; s_block = 1; say(PART[P_SERUM].name, "You are alive again"); TAKE(c_stone, N_STONE, 1, .8f, 1); }
/* a shot of yours strikes: how much more it does */
static NOINL float keen(Foe *f, float d, const Gun *g) { if (s_kid) return d; const float own = own_(f); if (has(g, P_NEEDLE) && (f->hp > own * .95f || s_full >> (f - s_foe) & 1)) d *= much(P_NEEDLE, 2, .5f); if (has(g, P_SCYTHE) && f->hp < own * .5f) d *= much(P_SCYTHE, 1.5f, .25f);
    if (has(g, P_SCOPE)) { const float dx = f->x - me.x, dy = f->y - me.y; d *= 1 + much(P_SCOPE, .6f, .25f) * clampf_((sqrtf(dx * dx + dy * dy) - 4) * (1 / 7.f), 0, 1); } if (has(g, P_CLOCK)) d *= 1 + f->clock;
    if (run.lvl[P_TAGS]) { int n = run.kills - s_kill0; if (n > 15) n = 15; d *= 1 + n * much(P_TAGS, .03f, .015f); } return d * s_crit; }
static NOINL void noted(Foe *f, float d, int g) { int k = 0; while (k < s_nhq && (s_hq[k].f != f - s_foe || s_hq[k].g != g)) k++; if (k >= NHIT) return; if (k == s_nhq) s_hq[s_nhq++] = (Struck){ 0, (int8_t)(f - s_foe), (int8_t)g, (int8_t)s_el, (uint8_t)s_kid, 0 }; s_hq[k].d += d; s_hq[k].lucky |= s_crit > 1 || s_lucky; if (has(&s_gun[g], P_VENOM)) { f->ven += d * much(P_VENOM, .45f, .2f); f->venl = run.lvl[P_VENOM]; } }
/* poison goes over to those who stand near */
static NOINL void spread(Foe *f) { static const uint8_t G[3] = { 150, 235, 20 }; const float q = f->ven * .5f + 10 + 8 * f->venl; for (int i = 0; i < 5; i++) spark(f->x, f->y, f->z + 1, 5, .26f, .5f, G); for (int i = 0; i < s_nfoe; i++) { Foe *o = &s_foe[i]; const float dx = o->x - f->x, dy = o->y - f->y; if (o == f || o->st >= DYING || dx * dx + dy * dy > 20 || fabsf(o->z - f->z) > 2) continue; if (o->ven < q) o->ven = q; o->venl = f->venl; } f->ven = 0; }
/* the fifth shot, and a mine */
static NOINL void blow_(float x, float y, float z, float d) { static const uint8_t C[3] = { 255, 140, 40 }, W[3] = { 255, 230, 170 }; static float t_; if (fabsf(s_time - t_) > .12f) { t_ = s_time; FROM(c_burst, N_BURST, 1, x, y); } for (int i = 0; i < 6; i++) spark(x, y, z, 6, .16f, .42f, C); spark(x, y, z, 0, 1.5f, .24f, C); spark(x, y, z, 0, .7f, .14f, W); burst(x, y, z, 2.4f, d, 0); }
static NOINL void pop(float x, float y, float z, float d, int g) { (void)g; const int k = s_ghost; s_ghost = 0; blow_(x, y, z, fmaxf(6, d * much(P_FUSE, 1.1f, .5f))); s_ghost = k; }
/* a shot has come to a wall */
static NOINL void landed(float x, float y, float z, float d, int g) { if (!has(&s_gun[g], P_MINE) || s_kid) return; d = clampf_(d * much(P_MINE, 1.2f, .5f), much(P_MINE, 14, 7), 110); int k = 0; for (int i = 0; i < NMINE; i++) { const float dx = s_mine[i].x - x, dy = s_mine[i].y - y; if (s_mine[i].t > 0 && dx * dx + dy * dy < .5f) { k = i; break; } if (s_mine[i].t < s_mine[k].t) k = i; } s_mine[k].x = x; s_mine[k].y = y; s_mine[k].z = z; s_mine[k].d = d; s_mine[k].t = 25; }
