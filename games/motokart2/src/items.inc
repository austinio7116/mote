/* MotoKart 2: the items. A parcel under a balloon holds one of them.
 *   FIZZ    a can of fizz: hold LB to shake it, let go and it pushes; the longer the shake the longer the push
 *   JAM     a pool of jam behind the kart: whoever drives in spins, and it dries up
 *   PLANE   a paper plane: it follows the road to the kart in front (thrown back: to the one behind), and loses a kart that slides away from it in time
 *   BROLLY  an umbrella over the back of the kart: it takes one hit and keeps the rain off
 *   MAGPIE  flies to a kart that is carrying something and brings it back
 *   RAIN    a cloud over every kart ahead: less grip, a weaker pull
 *   TRAIN   the kart is a steam engine for some seconds: it drives itself along the road and knocks over whatever it meets
 *   CHILLI  flames all round the kart: faster, also on grass; nothing harms it, and whoever touches it spins
 *   FIZZ3   three boosts, one for each press
 *   ROCKET  a firework: it follows the road to whoever leads, and its bang spins those close by too
 *   FREEZE  everybody ahead spins, loses what they carry, and is slow for a while
 *   BOWL    a bowling ball: rolls along the road, comes back off its sides, and knocks over every kart it meets
 *   PLANE3  three paper planes, each after another kart
 *   CHERRY  a cherry bomb: thrown ahead (or back); its bang spins everybody near it, whoever threw it too
 *   HORN    an air horn: spins those close by and blows away whatever is coming
 * PLANE, BOWL, PLANE3 and CHERRY go backwards with DOWN held.
 * With two players each works out what happens to its own kart; the other hears of it (see the link notes in game.c). */
#define A_IN 5.0f                                                  /* the arena: from 5 to 29 metres round its middle */
#define A_OUT 29.0f
#define NJAM 12
#define NGLIDE 12
#define NBIRD 4
#define JAM_T 16.0f
#define JAM_R 1.75f
#define BROLLY_T 10.0f
#define RAIN_T 9.0f
#define SHAKE_T 1.3f
#define HURT_T 4.5f                                                 /* so long after a spin nothing else can spin it */
typedef struct { Vec3 p, r, f; float t; int8_t owner; uint8_t id; float grace; int16_t seg; } Jam;
#define TRAIN_T 5.0f
#define TRAIN_SP 29.0f
#define CHILLI_T 7.0f
#define CALM_T 25.0f                                                /* so long after a rocket or a freeze there is no other of either */
typedef struct { Vec3 p, v; float yaw, t; int16_t seg; int8_t owner, to, dir; uint8_t id, on, lost, dodge, kind; } Glide;      /* all that flies or rolls: planes, rockets, balls, cherries. dir: 1 along the road, -1 back */
typedef struct { Vec3 p; float yaw, t, wait; int8_t owner, to; uint8_t on, back, item, got, left; } Bird;
static Jam s_jam[NJAM]; static Glide s_glide[NGLIDE]; static Bird s_bird[NBIRD]; static float s_rain, s_calm, s_hornt; static int s_rain_by, s_rain_on; static Vec3 s_cloud[NKART];      /* s_rain_on: a bit for each kart under a cloud */
 static uint8_t s_itemid;
static const char *const INAME[ITEM_TYPES] = { "", "FIZZ", "JAM", "PLANE", "UMBRELLA", "MAGPIE", "RAIN", "STEAM ENGINE", "CHILLI", "TRIPLE FIZZ", "ROCKET", "BIG FREEZE", "BOWLING BALL", "3 PLANES", "CHERRY BOMB", "AIR HORN" };
static char g_note[28]; static float g_note_t;                    /* a short line over the race */
static int note_waits(void) {                                     /* a hint about a button waits until the road ahead is straight and has no jump or crest: it must not hide either */
    if (g_note[0] != 'L' && g_note[0] != 'H') return 0; const Seg *a = &sg[kart[0].seg]; int i = kart[0].seg; float t = 0; for (int k = 0; k < 4; k++) { const Seg *b; for (int q = 0; q < 4; q++) { i = sg[i].next; if (sg[i].kind == K_GAP || sg[i].pad) return 1; } b = &sg[i]; if (a->f.y - b->f.y > .13f || a->f.y < -.16f) return 1; t = fmaxf(t, fabsf(a->f.z * b->f.x - a->f.x * b->f.z)); } return t > .42f || kart[0].spin > 0 || kart[0].drifting || (kart[0].air && kart[0].airt > .1f);
}
static float arena_r(Vec3 p); static int chal_on(void); static int battle_aim(const Kart *k); static Vec3 way_round(Vec3 p, Vec3 q); static int cup_holder(void);
static void note(const char *a, const char *b) { char *o = g_note; while (*a) *o++ = *a++; while (*b && o < g_note + 27) *o++ = *b++; *o = 0; g_note_t = 1.6f; }
static float race_pos(const Kart *k);
static void link_send_use(int kind, float x, float z, uint8_t id, float yaw, int how) { int16_t xi = (int16_t)(x * 128), zi = (int16_t)(z * 128); uint8_t m[10] = { 0xA5, 'U', (uint8_t)kind, (uint8_t)xi, (uint8_t)(xi >> 8), (uint8_t)zi, (uint8_t)(zi >> 8), id, (uint8_t)(int8_t)(angwrap(yaw) * 40.5845f), (uint8_t)how }; mote->link_send(m, 10); }      /* how: 1 backwards, 2 it is after you */
static void link_send_gone(int owner, uint8_t id, int lost) {      /* lost: 1 it has lost me, 2 it went off */ uint8_t m[4] = { 0xA5, 'X', (uint8_t)((owner == 0 ? 1 : 0) | lost << 1), id }; mote->link_send(m, 4); }
static void item_warn(Kart *k) { if (k->is_player) mote->rumble(.3f, 60); }

static int mighty(const Kart *k) { return k->train != 0 || k->chilli > 0; }      /* nothing harms it */
static int spin_out(Kart *k) {
    if (k->spin > 0 || k->ihit > 0 || k->fall > 0 || mighty(k)) return 0;        /* safe for a moment after a hit */
    if (k->is_player) chal_fail("YOU WERE HIT"); k->spin = 1.1f; { Vec3 q = k->pos; q.y += 0.5f; burst(q, 14, MOTE_RGB565(255, 220, 90), MOTE_RGB565(255, 255, 240), 5); } k->ihit = HURT_T; k->speed *= 0.25f; k->boost = k->foam = k->shake = 0; k->drifting = 0; k->drift_charge = 0; TELL(k, "spins");
    if (k->is_player) { mote->rumble(0.8f, 220); snd(S_BUMP, 1); snd(S_SKID, 1); } else { const float d = flatd(k->pos, kart[0].pos); if (d < 26) snd_at(S_SKID, .8f * (1 - d / 28), 1, d / 26); }
    return 1;
}
/* the umbrella takes the blow and is gone */
static int brolly_takes(Kart *k) {
    if (k->umb <= 0) return 0; k->umb = 0; k->ihit = fmaxf(k->ihit, .4f); Vec3 q = k->pos; q.y += 1; burst(q, 16, MOTE_RGB565(236, 96, 92), MOTE_RGB565(60, 180, 190), 6); TELL(k, "blocks"); if (k->is_player) { snd(S_BLOCK, 1); mote->rumble(.5f, 120); note("UMBRELLA BLOCKED IT", ""); } return 1;
}
/* a hit by something the umbrella helps against. 1: it spins */
static int hit(Kart *k, int by, const char *what) {
    if (k->spin > 0 || k->ihit > 0 || k->fall > 0 || mighty(k) || brolly_takes(k)) return 0; spin_out(k); TELL(k, what); if (k->is_player) note(what, ""); else if (by == 0 && !g_link) note("YOU HIT ", DR(k)->name); return 1;
}
static int triple(int item) { return item == ITEM_FIZZ3 || item == ITEM_PLANE3; }
static int goes_back(int item) { return item == ITEM_PLANE || item == ITEM_PLANE3 || item == ITEM_BOWL || item == ITEM_CHERRY; }      /* can be sent behind with DOWN */
static int leader(void) { int b = 0; for (int i = 1; i < g_nk; i++) if (race_pos(&kart[i]) > race_pos(&kart[b])) b = i; return b; }
/* how likely each item is, for the places 1 to 6. The leader gets what defends, the last what catches up */
static const uint8_t ODDS[ITEM_TYPES][6] = { { 0 },
    /* FIZZ   */ { 10, 14, 12, 10,  6,  3 }, /* JAM    */ { 38, 20, 12,  7,  3,  1 }, /* PLANE  */ {  0, 14, 14, 10,  5,  2 }, /* BROLLY */ { 32, 18, 10,  6,  3,  2 }, /* MAGPIE */ {  0,  8,  9,  8,  5,  3 },
    /* RAIN   */ {  0,  0,  2,  6,  8,  7 }, /* TRAIN  */ {  0,  0,  0,  0,  5, 18 }, /* CHILLI */ {  0,  0,  0,  5, 11, 17 }, /* FIZZ3  */ {  0,  0,  5, 10, 14, 15 }, /* ROCKET */ {  0,  0,  0,  2,  6,  8 },
    /* FREEZE */ {  0,  0,  0,  1,  5,  7 }, /* BOWL   */ {  0,  8, 12, 11,  8,  4 }, /* PLANE3 */ {  0,  0,  8, 11, 11,  8 }, /* CHERRY */ {  0,  4,  9, 11,  9,  5 }, /* HORN   */ { 20, 12,  8,  6,  4,  2 } };
static void give_item(Kart *k) {
    const float gap = battle_on() ? 0 : (race_pos(&kart[leader()]) - race_pos(k)) * t_total; float at = (float)k->place; if (battle_on()) at = 1 + (k->place - 1) * 4.0f / (float)(g_nk > 1 ? g_nk - 1 : 1); else if (k->place > 1) at = g_nk > 2 ? fminf(at, 2 + gap / 22) : 2 + fminf(4, gap / 30);      /* last, but close behind the leader, is not far behind */
    int c = (int)at - 1; if (c < 0) c = 0; if (c > 4) c = 4; const float t = mote_clampf(at - 1 - c, 0, 1); float w[ITEM_TYPES], sum = 0; int big = s_calm > 0; for (int i = 0; i < g_nk; i++) big |= kart[i].item == ITEM_ROCKET || kart[i].item == ITEM_FREEZE;      /* only one of these two about at a time */
    for (int i = 1; i < ITEM_TYPES; i++) {
        w[i] = ODDS[i][c] * (1 - t) + ODDS[i][c + 1] * t; const int all = i == ITEM_ROCKET || i == ITEM_FREEZE; if ((i == ITEM_RAIN && s_rain > 0) || (all && big)) w[i] = 0;
        if (battle_on() ? all || i == ITEM_TRAIN : g_racetime < 20 && (all || i == ITEM_TRAIN || i == ITEM_CHILLI || i == ITEM_RAIN)) w[i] = 0; sum += w[i];
    }
    float r = frand() * sum; int pick = ITEM_FIZZ; for (int i = 1; i < ITEM_TYPES; i++) { r -= w[i]; if (r <= 0 && w[i] > 0) { pick = i; break; } } k->item = pick; k->left = triple(pick) ? 3 : 1; k->item_cooldown = .4f;
#ifdef MOTE_HOST
    { char t_[24]; snprintf(t_, sizeof t_, "gets %s", INAME[pick]); TELL(k, t_); }
#endif
    static const char *const USE[ITEM_TYPES] = { "", "HOLD LB FOR A BOOST", "LB: DROP THE JAM", "LB: THROW THE PLANE", "LB: OPEN UMBRELLA", "LB: STEAL AN ITEM", "LB: RAIN ON LEADERS", "LB: BECOME A TRAIN", "LB: EAT THE CHILLI", "LB: BOOST 3 TIMES", "LB: ROCKET TO LEADER", "LB: FREEZE LEADERS", "LB: BOWL THEM OVER", "LB: THROW A PLANE", "LB: THROW THE BOMB", "LB: SPIN THOSE NEAR" };
    static uint16_t told; if (k->is_player && !(told >> pick & 1)) { told |= (uint16_t)(1 << pick); note(USE[pick], ""); g_note_t = 2.5f; }      /* the first time each one is held: what to press and what it does */
}
static void jam_put(Vec3 at, int seg, int owner, uint8_t id) {
    int b = 0; for (int i = 0; i < NJAM; i++) { if (s_jam[i].t <= 0) { b = i; break; } if (s_jam[i].t < s_jam[b].t) b = i; }
    float lat, pg, sy, w; Vec3 f, r; int i = track_query(at, seg, &lat, &pg, &sy, &f, &r, &w); at.y = floor_y(at.x, at.z, i, lat, w, sy); Jam *j = &s_jam[b]; j->p = at; j->r = v3_scale(v3_norm(sg[i].r), 1); j->f = v3_norm(v3_cross(j->r, v3(0, 1, 0))); { Vec3 g = v3_norm(v3_sub(sg[nx(i)].c, sg[i].c)); j->f = g; } j->t = JAM_T; j->owner = (int8_t)owner; j->id = id; j->grace = 1.2f; j->seg = (int16_t)i; j->seg = (int16_t)i;
}
static Glide *glide_put(int kind, Vec3 at, float yaw, int seg, int owner, int to, uint8_t id, int dir) {
    for (int i = 0; i < NGLIDE; i++) if (!s_glide[i].on) { Glide *g = &s_glide[i]; memset(g, 0, sizeof *g); g->on = 1; g->kind = (uint8_t)kind; g->dir = (int8_t)dir; g->p = at; g->yaw = yaw; g->seg = (int16_t)seg; g->owner = (int8_t)owner; g->to = (int8_t)to; g->id = id; g->dodge = kind == ITEM_PLANE && to > 0 && !g_link && frand() < .30f * DR(&kart[to])->nerve + .08f * level(); return g; }
    return 0;
}
/* what is coming at this kart, 0: nothing */
static const Glide *danger(const Kart *k, float within) {
    const Glide *b = 0; const int me = (int)(k - kart); for (int i = 0; i < NGLIDE; i++) { const Glide *g = &s_glide[i]; if (!g->on || g->lost || g->kind == ITEM_CHERRY) continue; const Vec3 d = v3_sub(k->pos, g->p); const float l = sqrtf(d.x * d.x + d.z * d.z); if (l >= within) continue;
        if (g->kind == ITEM_BOWL ? (g->owner != me || g->t > 1.2f) && d.x * sinf(g->yaw) + d.z * cosf(g->yaw) > .75f * l : g->to == me) { b = g; within = l; } } return b;
}
/* ---- bangs ---- */
#define NRING 3
static struct { Vec3 p; float t, r; uint16_t c; } s_ring[NRING]; static int s_ringn;
static void ring(Vec3 p, float r, uint16_t c) { s_ring[s_ringn].p = p; s_ring[s_ringn].t = .02f; s_ring[s_ringn].r = r; s_ring[s_ringn].c = c; s_ringn = (s_ringn + 1) % NRING; }
static float ear(Vec3 p, float far) { return mote_clampf(1 - flatd(p, kart[0].pos) / far, 0, 1); }      /* how loud something at p is */
static void blast(Vec3 p, float r, int by, int fire) {            /* fire: a rocket, all the colours; else a cherry */
    const float e = ear(p, 60); snd_at(fire ? S_FIREWORK : S_BLAST, .25f + .9f * e, 0, 1 - e); if (e > .6f) mote->rumble(e, 260); ring(p, r, fire ? MOTE_RGB565(255, 240, 170) : MOTE_RGB565(255, 160, 110));
    part(PT_BANG, v3_add(p, v3(0, 1.2f, 0)), v3(0, 1, 0), .42f, 3.8f, 0, 0); for (int n = 0; n < 5; n++) { const float a = n * TPI / 5 + p.x; part(n & 1 ? PT_BANG : PT_FIRE, v3_add(p, v3(cosf(a) * 1.6f, .7f + .8f * frand(), sinf(a) * 1.6f)), v3(cosf(a) * 4, 1.5f + 2 * frand(), sinf(a) * 4), .5f + .15f * frand(), 1.7f, 0, 0); }
    for (int n = 0; n < (fire ? 40 : 18); n++) { const float a = frand() * TPI, u = 3 + frand() * 6; part(PT_SPARK, v3_add(p, v3(0, .8f, 0)), v3(cosf(a) * r * (.6f + frand()), u, sinf(a) * r * (.6f + frand())), .6f + .5f * frand(), 1, fire ? PAPER[n % 6] : n & 1 ? MOTE_RGB565(255, 84, 92) : MOTE_RGB565(255, 214, 120), 0); }
    for (int n = 0; n < (g_link ? 1 : g_nk); n++) { Kart *k = &kart[n]; if (flatd(k->pos, p) < r && fabsf(k->pos.y - p.y) < 3.5f && hit(k, by, fire ? "A ROCKET HIT YOU" : by == n ? "YOUR OWN BOMB!" : "CHERRY BOMB HIT YOU")) { const Vec3 d = v3_sub(k->pos, p); k->vlat += mote_clampf(d.x * cosf(k->yaw) - d.z * sinf(k->yaw), -1, 1) * 4; } }
}
static void ice_up(Kart *k, int by, float t) {                    /* the big freeze reaches this kart */
    if (mighty(k) || k->fall > 0) return; const int soft = k->spin > 0 || k->ihit > 0; if (!soft && brolly_takes(k)) return; if (!soft) spin_out(k); k->ice = soft ? t * .5f : t; k->item = ITEM_NONE; k->shake = 0; k->boost = k->foam = 0; TELL(k, "is frozen"); Vec3 q = k->pos; q.y += .6f; burst(q, 14, 0xFFFF, MOTE_RGB565(170, 226, 255), 6); if (k->is_player) { note("YOU ARE FROZEN", ""); mote->rumble(.7f, 200); } (void)by;
}
static void freeze(int by) { snd(S_FREEZE, 1); s_calm = CALM_T; const float me = race_pos(&kart[by]); for (int n = 0; n < (g_link ? 1 : g_nk); n++) if (n != by && race_pos(&kart[n]) > me) ice_up(&kart[n], by, 2.4f + 1.6f * (kart[n].place == 1)); }
static void horn_go(int by) {                                     /* the air horn: those near it spin, what is coming is blown away */
    Kart *o = &kart[by]; Vec3 p = o->pos; p.y += .4f; o->horn = .8f; ring(p, 8, MOTE_RGB565(255, 230, 110)); const float e = ear(p, 40); snd_at(S_AIRHORN, .3f + .8f * e, 0, 1 - e);
    for (int n = 0; n < (g_link ? 1 : g_nk); n++) if (n != by && flatd(kart[n].pos, p) < 7 && fabsf(kart[n].pos.y - p.y) < 3) hit(&kart[n], by, "AIR HORN SPUN YOU");
    if (g_link && by) return; int got = 0; for (int i = 0; i < NGLIDE; i++) { Glide *g = &s_glide[i]; if (g->on && !g->lost && (g->owner != by || g->kind == ITEM_BOWL) && flatd(g->p, p) < 15) { g->on = 0; got = 1; burst(g->p, 14, 0xFFFF, MOTE_RGB565(255, 230, 110), 6); if (g_link && g->owner != by) link_send_gone(g->owner, g->id, 0); } }
    for (int i = 0; i < NBIRD; i++) { Bird *b = &s_bird[i]; if (b->on && !b->back && b->to == by && flatd(b->p, p) < 15) { b->back = 1; b->item = 255; b->t = 0; b->got = 1; got = 1; if (g_link) { uint8_t m[3] = { 0xA5, 'M', 255 }; mote->link_send(m, 3); } } }
    if (got) { TELL(o, "blows it away"); if (o->is_player) note("BLOWN AWAY!", ""); }
}
static void bird_put(Vec3 at, int owner, int to) { for (int i = 0; i < NBIRD; i++) if (!s_bird[i].on) { Bird *b = &s_bird[i]; memset(b, 0, sizeof *b); b->on = 1; b->p = at; b->owner = (int8_t)owner; b->to = (int8_t)to; return; } }
static int in_front(const Kart *k) { int b = -1; float bd = 1e9f; if (battle_on()) return battle_aim(k); if (chal_kind(CH_HIT) && k->is_player) { for (int i = 1; i < g_nk; i++) { float d = kart[i].prog - k->prog; if (d < 0) d += 1; if (d < bd) { bd = d; b = i; } } return b; } const float me = race_pos(k); for (int i = 0; i < g_nk; i++) { float d = race_pos(&kart[i]) - me; if (&kart[i] != k && d > 0 && d < bd) { bd = d; b = i; } } return b; }
static int behind(const Kart *k) { int b = -1; float bd = 1e9f; if (battle_on()) { for (int i = 0; i < g_nk; i++) if (&kart[i] != k) { const Vec3 d = v3_sub(kart[i].pos, k->pos); const float q = flatd(kart[i].pos, k->pos); if (d.x * sinf(k->yaw) + d.z * cosf(k->yaw) < -.5f * q && q < 45 && q < bd) { bd = q; b = i; } } return b; } const float me = race_pos(k); for (int i = 0; i < g_nk; i++) { const float d = (me - race_pos(&kart[i])) * t_total; if (&kart[i] != k && d > 0 && d < 90 && d < bd) { bd = d; b = i; } } return b; }
static int plane_for(const Kart *k, int back) {                   /* the next one that none of its planes is after yet */
    if (back) return behind(k); if (g_link) return 1 - (int)(k - kart); const int first = in_front(k); if (first < 0 || battle_on() || chal_on()) return first; const float me = race_pos(k); int b = -1; float bd = 1e9f; for (int i = 0; i < g_nk; i++) { const float d = race_pos(&kart[i]) - me; if (&kart[i] == k || d <= 0 || d >= bd) continue; int had = 0; for (int q = 0; q < NGLIDE; q++) had |= s_glide[q].on && !s_glide[q].lost && s_glide[q].kind == ITEM_PLANE && s_glide[q].owner == (int)(k - kart) && s_glide[q].to == i; if (!had) { bd = d; b = i; } } return b < 0 ? first : b;
}
static Vec3 cherry_to(const Kart *k, int back) {                  /* where a cherry comes down: on the kart that is about there, else on the road; never where the thrower will be */
    const float T = .85f, sn = sinf(k->yaw), cs = cosf(k->yaw); if (!g_link) for (int i = 0; i < g_nk; i++) if (&kart[i] != k && kart[i].fall <= 0) { const Kart *o = &kart[i]; Vec3 q = v3(o->pos.x + sinf(o->yaw) * o->speed * T, o->pos.y, o->pos.z + cosf(o->yaw) * o->speed * T), d = v3_sub(q, v3(k->pos.x + sn * k->speed * T, 0, k->pos.z + cs * k->speed * T)); const float a = (d.x * sn + d.z * cs) * (back ? -1 : 1), c = d.x * cs - d.z * sn; if (a > 8 && a < 24 && fabsf(c) < .35f * a + 1.5f) return q; }
    const float D = back ? -13 : fmaxf(k->speed, 0) * T + 14; if (battle_on()) { Vec3 q = v3(k->pos.x + sn * D, k->pos.y, k->pos.z + cs * D); const float r = arena_r(q), R_ = mote_clampf(r, A_IN + 1, A_OUT - 1); q.x *= R_ / r; q.z *= R_ / r; return q; }
    int i = k->seg; float l = 0; while (l < fabsf(D)) { i = back ? sg[i].prev : sg[i].next; l += fmaxf(sg[i].len, .2f); } const float lat = v3_dot(v3_sub(k->pos, sg[k->seg].c), sg[k->seg].r); return track_point(i, mote_clampf(lat, -sg[i].w + 1, sg[i].w - 1));
}
static Glide *cherry_put(Vec3 from, Vec3 to, int seg, int owner, uint8_t id) { const float T = .85f; Glide *g = glide_put(ITEM_CHERRY, from, 0, seg, owner, -1, id, 1); if (g) g->v = v3((to.x - from.x) / T, (to.y - from.y) / T + .5f * 15 * T, (to.z - from.z) / T); return g; }
static int carrier(const Kart *k) { int b = -1; float bd = 1e9f; const float me = race_pos(k); for (int i = 0; i < g_nk; i++) { if (&kart[i] == k || kart[i].item == ITEM_NONE) continue; float d = race_pos(&kart[i]) - me; if (d < 0) d = .5f - d; if (d < bd) { bd = d; b = i; } } return b; }
static void fizz_go(Kart *k) {                                    /* let go: the can sprays */
    const float s = mote_clampf(k->shake / SHAKE_T, 0, 1); k->boost = fmaxf(k->boost, 1.0f + 1.7f * s); k->foam = k->boost; k->shake = 0; k->item = ITEM_NONE; k->item_cooldown = .35f; Vec3 q = k->pos; q.y += .5f; burst(q, 8 + (int)(14 * s), 0xFFFF, MOTE_RGB565(196, 236, 246), 6); TELL(k, "uses FIZZ"); if (k->is_player) { snd(S_FIZZ, 1); snd(S_BIGBOOST, .55f + .5f * s); mote->rumble(.4f + .4f * s, 180); }
}
static void train_go(Kart *k) {                                   /* there it is, in a cloud of steam */
    k->train = TRAIN_T; k->spin = k->drift_charge = k->trick = k->sticky = k->ice = 0; k->drifting = 0; for (int n = 0; n < 9; n++) part(PT_PUFF, v3_add(k->pos, v3(prnd() * 1.6f, .3f + frand(), prnd() * 1.6f)), v3(prnd() * 5, 1 + frand(), prnd() * 5), .8f, 1.5f, 0, 2); { const float e = ear(k->pos, 60); snd_at(S_WHISTLE, .2f + .9f * e, k->is_player ? 0 : -1, 1 - e); }
}
static void chilli_go(Kart *k) { k->chilli = CHILLI_T; k->ice = k->sticky = 0; Vec3 q = k->pos; q.y += .4f; for (int n = 0; n < 7; n++) part(PT_FIRE, q, v3(prnd() * 6, 2 + 2 * frand(), prnd() * 6), .5f, .9f, 0, 0); burst(q, 14, MOTE_RGB565(255, 214, 90), MOTE_RGB565(255, 110, 50), 7); { const float e = ear(k->pos, 40); snd_at(S_FLARE, .2f + .9f * e, 0, 1 - e); } }
static void rain_on(int by) {                                     /* a cloud for everybody who is ahead at this moment; in a battle for everybody else */
    s_rain = RAIN_T; s_rain_by = by; s_rain_on = 0; for (int i = 0; i < g_nk; i++) if (i != by && (battle_on() || race_pos(&kart[i]) > race_pos(&kart[by]))) { s_rain_on |= 1 << i; s_cloud[i] = kart[i].pos; s_cloud[i].y += 9; if (i == 0) { item_warn(&kart[0]); note("RAIN CLOUD ON YOU", ""); } }
}
static void use_item(Kart *k, int back) {
    if (k->item == ITEM_NONE || k->item_cooldown > 0 || k->shake > 0 || k->train != 0) return; const int me = (int)(k - kart), kind = k->item, tell = g_link && k->is_player; const Vec3 f = v3(sinf(k->yaw), 0, cosf(k->yaw)); if (!goes_back(kind)) back = 0; const float e = ear(k->pos, 34);
    switch (kind) {
    case ITEM_FIZZ: k->shake = .001f; return;                     /* the rest when the button is let go */
    case ITEM_FIZZ3: k->boost = fmaxf(k->boost, 1.25f); k->foam = k->boost; { Vec3 q = k->pos; q.y += .5f; burst(q, 12, 0xFFFF, MOTE_RGB565(196, 236, 246), 6); } if (k->is_player) { snd(S_FIZZ, 1); snd(S_BIGBOOST, .8f); mote->rumble(.5f, 150); } break;
    case ITEM_JAM: { if (k->air || sg[k->seg].kind == K_GAP) return; Vec3 p = v3_sub(k->pos, v3_scale(f, 2.4f)); jam_put(p, k->seg, me, ++s_itemid); if (tell) link_send_use(kind, p.x, p.z, s_itemid, 0, 0); if (k->is_player) snd(S_JAMOUT, 1); break; }
    case ITEM_PLANE: case ITEM_PLANE3: { Vec3 p = v3_add(k->pos, v3_scale(f, back ? -1.8f : 1.8f)); p.y += .9f; const int to = plane_for(k, back); const float yaw = k->yaw + (back ? PI_ : 0); glide_put(ITEM_PLANE, p, yaw, k->seg, me, to, ++s_itemid, back ? -1 : 1); if (tell) link_send_use(ITEM_PLANE, p.x, p.z, s_itemid, yaw, back | (to >= 0) << 1); snd_at(S_PLANE, k->is_player ? 1 : .6f * e, 0, 1 - e); break; }
    case ITEM_BOWL: { Vec3 p = v3_add(k->pos, v3_scale(f, back ? -1.9f : 1.9f)); p.y += .4f; const float yaw = k->yaw + (back ? PI_ : 0); glide_put(kind, p, yaw, k->seg, me, -1, ++s_itemid, back ? -1 : 1); if (tell) link_send_use(kind, p.x, p.z, s_itemid, yaw, back); snd_at(S_ROLL, .3f + .9f * e, -2, 1 - e); break; }
    case ITEM_CHERRY: { Vec3 p = k->pos; p.y += 1.1f; const Vec3 q = cherry_to(k, back); cherry_put(p, q, k->seg, me, ++s_itemid); if (tell) link_send_use(kind, q.x, q.z, s_itemid, 0, back); snd_at(S_FUSE, .2f + .9f * e, 0, 1 - e); break; }
    case ITEM_ROCKET: { Vec3 p = v3_add(k->pos, v3_scale(f, 1.2f)); p.y += 1; glide_put(kind, p, k->yaw, k->seg, me, -1, ++s_itemid, 1); s_calm = CALM_T; if (tell) link_send_use(kind, p.x, p.z, s_itemid, k->yaw, 0); snd_at(S_LAUNCH, .3f + .9f * e, 0, 1 - e); for (int n = 0; n < 4; n++) part(PT_PUFF, p, v3(prnd() * 3 - f.x * 3, .6f, prnd() * 3 - f.z * 3), .6f, .9f, 0, 2); break; }
    case ITEM_FREEZE: if (tell) link_send_use(kind, k->pos.x, k->pos.z, 0, 0, 0); freeze(me); { Vec3 q = k->pos; q.y += .5f; ring(q, 9, MOTE_RGB565(180, 232, 255)); burst(q, 20, 0xFFFF, MOTE_RGB565(170, 226, 255), 7); } if (k->is_player) note("ALL AHEAD FROZEN", ""); break;
    case ITEM_HORN: horn_go(me); if (tell) link_send_use(kind, k->pos.x, k->pos.z, 0, 0, 0); break;
    case ITEM_TRAIN: if (battle_on()) return; train_go(k); if (k->is_player) mote->rumble(.6f, 300); break;
    case ITEM_CHILLI: chilli_go(k); if (k->is_player) mote->rumble(.6f, 200); break;
    case ITEM_BROLLY: k->umb = BROLLY_T; if (k->is_player) snd(S_UMBRELLA, 1); break;
    case ITEM_MAGPIE: { int to = carrier(k); if (to < 0) to = in_front(k); if (to < 0) to = me ? 0 : 1; Vec3 p = k->pos; p.y += 1.6f; bird_put(p, me, to); if (tell) link_send_use(kind, p.x, p.z, 0, 0, 0); if (k->is_player) snd(S_MAGPIE, 1); break; }
    case ITEM_RAIN: rain_on(me); if (tell) link_send_use(kind, k->pos.x, k->pos.z, 0, 0, 0); snd_at(S_THUNDER, k->is_player ? .9f : .6f, 0, k->is_player ? 0 : .3f); break;
    }
#ifdef MOTE_HOST
    { char t[32]; snprintf(t, sizeof t, "uses %s%s", INAME[kind], back ? " back" : ""); TELL(k, t); }
#endif
    if (triple(kind) && --k->left > 0) { k->item_cooldown = .3f; return; } k->item = ITEM_NONE; k->item_cooldown = .35f;
}
static int rained_on(const Kart *k) { return s_rain > 0 && (s_rain_on >> (int)(k - kart) & 1) && k->umb <= 0 && !mighty(k); }
static const Glide *chased(const Kart *k, float within) { const Glide *g = danger(k, within); return g && g->kind == ITEM_PLANE ? g : 0; }
/* a rival with something in its hands: is this the moment? */
static void rival_item(Kart *k, float dt, float curve, float ahead_w) {
    if (k->shake > 0) return; if (k->item == ITEM_NONE || k->item_cooldown > 0 || k->train != 0) return; const int me = (int)(k - kart); float rate = DR(k)->calm * (.7f + .2f * level()); int ok = 1, back = 0;
    float near = 99, fore = 99, aft = 99; int close = 0; for (int i = 0; i < g_nk; i++) if (i != me && kart[i].fall <= 0) { const Vec3 d = v3_sub(kart[i].pos, k->pos); const float a = d.x * sinf(k->yaw) + d.z * cosf(k->yaw), c = fabsf(d.x * cosf(k->yaw) - d.z * sinf(k->yaw)), q = flatd(kart[i].pos, k->pos); if (fabsf(d.y) > 3) continue; if (q < near) near = q; if (q < 6 && kart[i].ihit <= 0) close++; if (c < 1.6f + .10f * fabsf(a)) { if (a > 0 && a < fore) fore = a; if (a < 0 && -a < aft) aft = -a; } }      /* how far off are those in line with it */
    const Glide *g = danger(k, 26);
    switch (k->item) {
    case ITEM_FIZZ: case ITEM_FIZZ3: ok = curve < .20f && ahead_w > 3.4f && k->boost <= 0; break;
    case ITEM_JAM: if (aft < 4 || aft > 22) rate *= .12f; break;
    case ITEM_PLANE: case ITEM_PLANE3: { const int t = in_front(k); ok = t >= 0 && flatd(kart[t].pos, k->pos) < 55 && sg[k->seg].kind != K_GAP; if (!ok && aft > 4 && aft < 24) ok = back = 1; break; }
    case ITEM_BOWL: if (fore > 4 && fore < 26 && curve < .3f) rate *= 1.4f; else if (aft > 3 && aft < 16) back = 1; else rate *= .06f; break;
    case ITEM_CHERRY: if (fore > 6 && fore < 24) rate *= 1.4f; else if (aft > 5 && aft < 20) back = 1; else rate *= .06f; break;
    case ITEM_HORN: if (g && flatd(g->p, k->pos) < 13) rate = 2.5f + 2.5f * level(); else if (!close) rate *= k->place == 1 ? 0 : .04f; else rate *= k->place == 1 && close < 2 ? .25f : 1; break;      /* the leader keeps it for the rocket */
    case ITEM_BROLLY: if (g || rained_on(k)) rate = 6; else rate *= .18f; break;
    case ITEM_MAGPIE: ok = carrier(k) >= 0; break;
    case ITEM_RAIN: case ITEM_FREEZE: case ITEM_ROCKET: ok = k->place > 1; break;
    case ITEM_TRAIN: ok = k->fall <= 0 && !k->air; rate *= 2; break;
    case ITEM_CHILLI: rate *= 1.5f; break;
    }
    if (ok && frand() < dt * rate) use_item(k, back);
}
static void kart_items_run(Kart *k, float dt) {                   /* the clocks a kart carries */
    if (k->umb > 0) k->umb -= dt; if (k->sticky > 0) k->sticky -= dt; if (k->foam > 0) k->foam -= dt; if (k->chilli > 0) k->chilli -= dt; if (k->ice > 0) k->ice -= dt; if (k->horn > 0) k->horn -= dt;
    if (mighty(k)) { const float e = ear(k->pos, 34); if (k->train != 0 ? floorf(k->train * 7) != floorf((k->train + dt) * 7) : 0) snd_at(S_CHUFF, 1.1f * e, 0, 1 - e); if (k->chilli > .5f && floorf(k->chilli * 2.2f) != floorf((k->chilli + dt) * 2.2f)) snd_at(S_BURN, e, 0, 1 - e); }
    if (k->shake > 0) {                                           /* shaking: it goes off when let go, or by itself when it can hold no more */
        const float was = k->shake; k->shake += dt; if (k->is_player && (int)(was * 8) != (int)(k->shake * 8)) { snd(S_SHAKE, .7f + .3f * k->shake); mote->rumble(.12f + .2f * k->shake, 30); }
        int go = k->shake >= SHAKE_T; if (k->is_player && g_state == ST_RACE) { if (!mote_pressed(mote->input(), MOTE_BTN_LB)) go = 1; } else if (k->shake > .35f + .6f * DR(k)->nerve) go = 1; if (go) fizz_go(k);
    }
}
static void rocket_run(Glide *g, float dt) {
    const int L = leader(); if (L == g->owner || g->t > 24) { if (!g->lost) { g->lost = 1; g->t = 0; } }
    if (g->lost) { g->p.y += 13 * dt; g->p.x += sinf(g->yaw) * 9 * dt; g->p.z += cosf(g->yaw) * 9 * dt; if (g->t > .8f) { g->on = 0; const float e = ear(g->p, 60); snd_at(S_FIREWORK, .2f + .7f * e, 2, 1 - e); for (int n = 0; n < 44; n++) { const float a = frand() * TPI, u = prnd() * 2, c = sqrtf(1 - u * u) * 7; part(PT_SPARK, g->p, v3(cosf(a) * c, u * 7 + 2, sinf(a) * c), .7f + .4f * frand(), 1, PAPER[n % 6], 0); } } return; }      /* nobody is ahead of whoever sent it: it goes off in the sky */
    g->to = (int8_t)L; Kart *k = &kart[L]; float lat, pg, sy, w; Vec3 f, r; g->seg = (int16_t)track_query(g->p, g->seg, &lat, &pg, &sy, &f, &r, &w); const Vec3 d = v3_sub(k->pos, g->p); const float near = sqrtf(d.x * d.x + d.z * d.z), sp = (near < 45 ? 31 : 38) * fminf(1, .45f + g->t); const int on = near < 20 && v3_dot(d, sg[g->seg].f) > -2;
    const Vec3 to = on ? d : v3_sub(track_point(seg_go(g->seg, 4, k->seg >= g_ns), 0), g->p); g->yaw += angwrap(atan2f(to.x, to.z) - g->yaw) * mote_clampf(11 * dt, 0, 1); g->p.x += sinf(g->yaw) * sp * dt; g->p.z += cosf(g->yaw) * sp * dt; const float hy = on ? k->pos.y + .5f + near * .08f : (sg[g->seg].kind == K_GAP ? sg[g->seg].c.y : sy) + 2.4f; g->p.y += (hy - g->p.y) * mote_clampf(6 * dt, 0, 1);
    Vec3 q = v3_sub(g->p, v3(sinf(g->yaw) * .9f, 0, cosf(g->yaw) * .9f)); if (flatd(q, s_cp) < 45) { if (frand() < dt * 28) part(PT_PUFF, q, v3(prnd(), .4f, prnd()), .5f, .55f, 0, 2); if (frand() < dt * 34) part(PT_SPARK, q, v3(prnd() * 3, 1 + frand(), prnd() * 3), .4f, 1, PAPER[(int)(frand() * 5.9f)], 0); }
    if (L == 0 && near < 75) { static float say; say -= dt; if (say <= 0) { say = .62f; snd_at(S_INCOMING, .45f + .7f * (1 - near / 75), 3 * (1 - near / 75), near / 90); mote->rumble(.25f, 60); } }
    if (near < 1.9f && !(g_link && L)) { g->on = 0; if (g_link) link_send_gone(g->owner, g->id, 2); TELL(k, "is reached by the ROCKET"); blast(k->pos, 5.5f, g->owner, 1); }      /* two players: whoever is chased decides */
}
static void ball_run(Glide *g, float dt) {
    const float sp = 27; if (g->t > 7) { g->on = 0; burst(g->p, 10, MOTE_RGB565(120, 130, 240), 0xFFFF, 4); return; } float lat, pg, sy, w; Vec3 f, r; g->seg = (int16_t)track_query(g->p, g->seg, &lat, &pg, &sy, &f, &r, &w); int knock = 0;
    if (battle_on()) {                                            /* off the wall, the middle and whatever stands about */
        const float R_ = arena_r(g->p), nx_ = g->p.x / R_, nz_ = g->p.z / R_, v = sinf(g->yaw) * nx_ + cosf(g->yaw) * nz_; if ((R_ > 28.3f && v > 0) || (R_ < 5.8f && v < 0)) { g->yaw = atan2f(sinf(g->yaw) - 2 * v * nx_, cosf(g->yaw) - 2 * v * nz_); knock = 1; }
        for (int n = 0; n < s_nthing; n++) { Vec3 c; float q; if (!solid_at(n, &c, &q) || arena_r(c) < 1) continue; const float dx = g->p.x - c.x, dz = g->p.z - c.z, d = sqrtf(dx * dx + dz * dz) + 1e-3f; if (d > q + .5f) continue; const float u = (sinf(g->yaw) * dx + cosf(g->yaw) * dz) / d; if (u < 0) { g->yaw = atan2f(sinf(g->yaw) - 2 * u * dx / d, cosf(g->yaw) - 2 * u * dz / d); knock = 1; } }
    } else {
        const Vec3 F = v3_scale(sg[g->seg].f, g->dir), S = sg[g->seg].r; const float a = atan2f(F.x, F.z), e = angwrap(g->yaw - a), side = sinf(g->yaw) * S.x + cosf(g->yaw) * S.z, lim = fmaxf(w - .55f, .6f);
        if (fabsf(lat) > lim && side * lat > 0) { g->yaw = a - e * .8f; const float in = fabsf(lat) - lim; g->p.x -= S.x * (lat > 0 ? in : -in); g->p.z -= S.z * (lat > 0 ? in : -in); knock = fabsf(e) > .12f; } else g->yaw -= mote_clampf(e, -.6f, .6f) * 1.1f * dt;      /* the road is hollow: it comes back towards the middle by itself */
    }
    g->p.x += sinf(g->yaw) * sp * dt; g->p.z += cosf(g->yaw) * sp * dt; const float hy = (sg[g->seg].kind == K_GAP ? sg[g->seg].c.y : sy) + .62f; g->p.y += (hy - g->p.y) * mote_clampf(14 * dt, 0, 1); const float e = ear(g->p, 26);
    if (knock) { snd_at(S_WALL, .8f * e, 2, 1 - e); burst(g->p, 5, 0xFFFF, MOTE_RGB565(255, 220, 120), 3); } if (floorf(g->t * 2.6f) != floorf((g->t - dt) * 2.6f)) snd_at(S_ROLL, 1.1f * e, 0, 1 - e);
    for (int n = 0; n < (g_link ? 1 : g_nk); n++) { Kart *k = &kart[n]; if ((n == g->owner && g->t < .8f) || flatd(k->pos, g->p) > 1.45f || fabsf(k->pos.y - g->p.y) > 1.8f) continue; const int um = k->umb > 0 && k->ihit <= 0 && k->spin <= 0 && !mighty(k); if (hit(k, g->owner, "BOWLED OVER!")) { TELL(k, "bowled over"); snd_at(S_STRIKE, .2f + .9f * ear(k->pos, 40), 0, 0); k->vlat += lat > 0 ? -2.5f : 2.5f; } if (um || k->train != 0) { g->on = 0; if (g_link) link_send_gone(g->owner, g->id, 0); return; } }
}
static void cherry_run(Glide *g, float dt) {
    float lat, pg, sy, w; Vec3 f, r; g->seg = (int16_t)track_query(g->p, g->seg, &lat, &pg, &sy, &f, &r, &w); const float y = floor_y(g->p.x, g->p.z, g->seg, lat, w, sy) + .45f; int go = 0;
    if (!g->lost) { g->v.y -= 15 * dt; g->p = v3_add(g->p, v3_scale(g->v, dt)); if (g->v.y < 0 && g->p.y < y && sg[g->seg].kind != K_GAP) { g->p.y = y; g->lost = 1; g->t = 0; } if (g->p.y < sg[g->seg].c.y - 12 || g->t > 4) { g->on = 0; return; } } else if (g->t > .22f) go = 1;      /* lost: it lies there, about to go off */
    if (frand() < dt * 40) part(PT_SPARK, v3_add(g->p, v3(0, .75f, 0)), v3(prnd() * 3, 1.5f + frand(), prnd() * 3), .3f, 1, frand() < .5f ? MOTE_RGB565(255, 240, 150) : MOTE_RGB565(255, 160, 60), 0);
    for (int n = 0; n < g_nk && !go; n++) if ((n != g->owner || g->t > .5f || g->lost) && flatd(kart[n].pos, g->p) < 1.5f && fabsf(kart[n].pos.y - g->p.y) < 1.6f) go = 1;
    if (go) { g->on = 0; TELL(&kart[g->owner], "bomb goes off"); blast(v3_sub(g->p, v3(0, .4f, 0)), 5.5f, g->owner, 0); }
}
static void glides_run(float dt) {
    for (int i = 0; i < NGLIDE; i++) {
        Glide *g = &s_glide[i]; if (!g->on) continue; g->t += dt; if (g->kind != ITEM_PLANE) { (g->kind == ITEM_ROCKET ? rocket_run : g->kind == ITEM_BOWL ? ball_run : cherry_run)(g, dt); continue; } if (g->t > (g->lost ? 1.4f : g->to < 0 ? 3 : 9)) { g->on = 0; continue; } const float sp = 25;
        if (g->lost) { g->p.x += sinf(g->yaw) * sp * .8f * dt; g->p.z += cosf(g->yaw) * sp * .8f * dt; g->p.y += 3.2f * dt; continue; }
        float lat, pg, sy, w; Vec3 f, r; g->seg = (int16_t)track_query(g->p, g->seg, &lat, &pg, &sy, &f, &r, &w); Vec3 to = sg[g->seg].f; float hy = sg[g->seg].kind == K_GAP ? g->p.y - .3f : sy; float near = 99;
        if (g->to >= 0) { const Kart *k = &kart[g->to]; Vec3 d = v3_sub(k->pos, g->p); near = sqrtf(d.x * d.x + d.z * d.z); const float along = battle_on() ? 0 : v3_dot(d, sg[g->seg].f) * g->dir; if (battle_on() && near >= 5) { to = v3_sub(way_round(g->p, k->pos), g->p); } else if (near < 16 && along > -2) { to = d; hy = k->pos.y - .5f; } else { const int on = seg_go(g->seg, 3 * g->dir, kart[g->to].seg >= g_ns); const float tl = near < 45 ? mote_clampf(v3_dot(v3_sub(k->pos, sg[k->seg].c), sg[k->seg].r), -w + 1, w - 1) : 0; to = v3_sub(track_point(on, tl), g->p); } if (near < 5 && along < -1) { g->lost = 1; g->t = 0; continue; } }
        else if (battle_on()) to = v3(sinf(g->yaw), 0, cosf(g->yaw)); else to = v3_sub(track_point(seg_go(g->seg, 3 * g->dir, 0), 0), g->p);
        const float want = atan2f(to.x, to.z); g->yaw += angwrap(want - g->yaw) * mote_clampf(9 * dt, 0, 1); g->p.x += sinf(g->yaw) * sp * dt; g->p.z += cosf(g->yaw) * sp * dt; g->p.y += (hy + 1.0f - g->p.y) * mote_clampf(7 * dt, 0, 1);
        if (g->to < 0) continue; Kart *k = &kart[g->to]; if (g_link && g->to != 0) continue;                                     /* two players: whoever is chased decides */
        if (near < 11 && k->drifting && k->drift_charge > .30f && k->ihit <= 0) { g->lost = 1; g->t = 0; TELL(k, "dodges PLANE"); if (g_link) link_send_gone(g->owner, g->id, 1); if (k->is_player) note("YOU DODGED A PLANE", ""); continue; }
        if (near < 1.15f && fabsf(k->pos.y - g->p.y) < 2) { g->on = 0; if (hit(k, g->owner, "A PLANE HIT YOU") || (chal_kind(CH_HIT) && g->owner == 0)) { if (g->owner == 0 && chal_kind(CH_HIT)) chal_count(1); for (int q = 0; q < 8; q++) part(PT_PAPER, g->p, v3(prnd() * 4, 2 + frand() * 2, prnd() * 4), 1, 1, 0xFFFF, 0); } if (g_link) link_send_gone(g->owner, g->id, 0); }
    }
}
static void bird_took(Bird *b, int item) { b->item = (uint8_t)item; b->back = 1; b->t = 0; b->got = 1; }
static void birds_run(float dt) {
    for (int i = 0; i < NBIRD; i++) {
        Bird *b = &s_bird[i]; if (!b->on) continue; b->t += dt; Kart *o = &kart[b->owner], *v = &kart[b->to], *k = b->back ? o : v; Vec3 d = v3_sub(k->pos, b->p); d.y += 1.1f; const float fl = sqrtf(d.x * d.x + d.z * d.z), sp = 20 + 14 * fminf(1, b->t) + k->speed * .5f; d.y += fminf(4.5f, fl * .22f); const float l = v3_len(d) + 1e-3f, go = fminf(l, sp * dt); b->p = v3_add(b->p, v3_scale(d, go / l)); if (fl > .5f) b->yaw += angwrap(atan2f(d.x, d.z) - b->yaw) * mote_clampf(10 * dt, 0, 1);
        if (b->t > 9) { b->on = 0; continue; } if (l > 1.2f) continue;
        if (!b->back) {
            if (g_link && b->to == 1) { b->wait += dt; if (b->got || b->wait > 1.5f) { b->back = 1; b->t = 0; } continue; }     /* the other player says what it found */
            int it = 0; if (brolly_takes(v)) it = 255; else if (!mighty(v)) { it = v->item; if (it) { b->left = (uint8_t)v->left; v->item = ITEM_NONE; v->shake = 0; TELL(v, "is robbed"); if (v->is_player) { note(INAME[it], " STOLEN"); snd(S_MAGPIE, 1); item_warn(v); } } }
            if (g_link) { uint8_t m[3] = { 0xA5, 'M', (uint8_t)it }; mote->link_send(m, 3); } bird_took(b, it);
        } else { b->on = 0; if (g_link && b->owner == 1) continue; if (b->item == 255) { if (o->is_player) note("MAGPIE WAS BLOCKED", ""); continue; } if (o->item == ITEM_NONE) { o->item = b->item && b->item < ITEM_TYPES ? b->item : ITEM_FIZZ; o->left = triple(o->item) ? b->left ? b->left : 3 : 1; o->item_cooldown = .4f; if (o->is_player) { snd(S_BOX, 1); note(b->item && b->item < ITEM_TYPES ? "STOLE " : "GOT ", INAME[o->item]); } } }
    }
}
static void rain_run(float dt) {
    if (s_rain <= 0) return; s_rain -= dt; for (int i = 0; i < g_nk; i++) if (s_rain_on >> i & 1) { const Kart *k = &kart[i]; Vec3 w = k->pos; w.y += 3.5f; w = v3_add(w, v3_scale(v3(sinf(k->yaw), 0, cosf(k->yaw)), k->speed * .10f)); s_cloud[i] = v3_lerp(s_cloud[i], w, mote_clampf(9 * dt, 0, 1)); }
}
static void items_reset(void) {
    for (int p = 0; p < NBOX_PTS; p++) {                          /* rows of parcels spread round the lap, never over a gap or on narrow boards */
        int seg = p * g_ns / NBOX_PTS + 9; for (int k = 0; k < 20 && (sg[seg % g_ns].kind == K_GAP || sg[seg % g_ns].pad || sg[seg % g_ns].w < 3.6f || sg[nx(seg % g_ns)].kind == K_GAP); k++) seg++; seg %= g_ns;
        for (int c = 0; c < 4; c++) { ItemBox *b = &box[p * 4 + c]; b->seg = seg; b->lat = (c - 1.5f) * fminf(2.0f, (sg[seg].w - 1.0f) * 0.62f); b->active = 1; b->respawn = 0; }
    }
    memset(s_jam, 0, sizeof s_jam); memset(s_glide, 0, sizeof s_glide); memset(s_bird, 0, sizeof s_bird); memset(s_ring, 0, sizeof s_ring); s_rain = s_calm = 0; s_rain_on = 0; s_itemid = 0; g_note_t = 0;
}
static void items_sim(float dt) {
    const int nk = g_link ? 1 : g_nk;                             /* two players: only my own kart takes and is hit; the other unit answers for its kart */
    for (int i = 0; i < NBOX; i++) {
        if (!box[i].active) { box[i].respawn -= dt; if (box[i].respawn <= 0) box[i].active = 1; continue; } Vec3 bp = track_point(box[i].seg, box[i].lat);
        for (int n = 0; n < nk; n++) { Kart *k = &kart[n]; float dx = k->pos.x - bp.x, dz = k->pos.z - bp.z; if (dx * dx + dz * dz > 1.6f * 1.6f || fabsf(k->pos.y - bp.y) > 2.2f || k->item != ITEM_NONE || k->spin > 0 || k->train != 0) continue;
            give_item(k); box[i].active = 0; box[i].respawn = 3; if (g_link) { uint8_t m[3] = { 0xA5, 'B', (uint8_t)i }; mote->link_send(m, 3); } Vec3 q = bp; q.y += 1.4f; burst(q, 9, MOTE_RGB565(255, 220, 90), MOTE_RGB565(250, 110, 100), 4); if (k->is_player) snd(S_BOX, 1); break; }
    }
    for (int i = 0; i < NJAM; i++) if (s_jam[i].t > 0) {
        Jam *j = &s_jam[i]; j->t -= dt; if (j->grace > 0) j->grace -= dt; const float r = JAM_R * fminf(1, .35f + j->t / 4);
        for (int n = 0; n < nk; n++) { Kart *k = &kart[n]; if ((j->grace > 0 && n == j->owner) || k->air || k->spin > 0) continue; float dx = k->pos.x - j->p.x, dz = k->pos.z - j->p.z; if (dx * dx + dz * dz > r * r || fabsf(k->pos.y - j->p.y) > 1.2f) continue;
            if (k->train != 0 || k->ihit > 0 || k->fall > 0) continue; j->t = 0; burst(v3_add(k->pos, v3(0, .3f, 0)), 16, MOTE_RGB565(200, 26, 54), MOTE_RGB565(255, 112, 112), 5); if (k->chilli > 0) continue;      /* the flames boil it away */
            TELL(k, "in JAM"); spin_out(k); k->sticky = 1.0f; if (k->is_player) { snd(S_JAMHIT, 1); note(j->owner == n ? "YOUR OWN JAM!" : "YOU SLIPPED ON JAM", ""); } else if (j->owner == 0 && !g_link) note(DR(k)->name, " HIT YOUR JAM"); }
    }
    for (int a = 0; a < g_nk; a++) if (mighty(&kart[a])) for (int b = 0; b < (g_link ? 1 : g_nk); b++) {      /* steam engine and flames: whoever touches them */
        Kart *A = &kart[a], *B = &kart[b]; if (a == b || flatd(A->pos, B->pos) > (A->train != 0 ? 2.6f : 1.95f) || fabsf(A->pos.y - B->pos.y) > 1.8f || !hit(B, a, A->train != 0 ? "A TRAIN RAN INTO YOU" : "BURNT BY A CHILLI")) continue;
        const Vec3 d = v3_sub(B->pos, A->pos); const float side = d.x * cosf(B->yaw) - d.z * sinf(B->yaw); B->vlat += side > 0 ? 6 : -6; TELL(B, A->train != 0 ? "hit by the TRAIN" : "burnt"); if (A->train != 0) snd_at(S_STRIKE, .2f + .9f * ear(B->pos, 40), -3, 0); }
    if (s_calm > 0) s_calm -= dt; for (int i = 0; i < NRING; i++) if (s_ring[i].t > 0) { s_ring[i].t += dt * 1.9f; if (s_ring[i].t > 1) s_ring[i].t = 0; }
    glides_run(dt); birds_run(dt); rain_run(dt); if (g_note_t > 0 && !note_waits()) g_note_t -= dt;
}
/* what the other player's unit says */
static void items_heard(const uint8_t *m) {
    const int kind = m[2], dir = m[9] & 1 ? -1 : 1; const uint8_t id = m[7]; const float yaw = (int8_t)m[8] / 40.5845f; Kart *o = &kart[1]; Vec3 p = v3((int16_t)(m[3] | (m[4] << 8)) / 128.0f, o->pos.y, (int16_t)(m[5] | (m[6] << 8)) / 128.0f); const float e = ear(p, 34);
    switch (kind) {
    case ITEM_JAM: jam_put(p, o->seg, 1, id); break;
    case ITEM_PLANE: p.y += .9f; glide_put(kind, p, yaw, o->seg, 1, m[9] & 2 ? 0 : -1, id, dir); snd_at(S_PLANE, .2f + .7f * e, 0, 1 - e); break;
    case ITEM_BOWL: p.y += .4f; glide_put(kind, p, yaw, o->seg, 1, -1, id, dir); snd_at(S_ROLL, .3f + .9f * e, -2, 1 - e); break;
    case ITEM_CHERRY: { Vec3 a = o->pos; a.y += 1.1f; cherry_put(a, p, o->seg, 1, id); snd_at(S_FUSE, .2f + .9f * e, 0, 1 - e); break; }
    case ITEM_ROCKET: p.y += 1; glide_put(kind, p, yaw, o->seg, 1, -1, id, 1); s_calm = CALM_T; snd_at(S_LAUNCH, .3f + .9f * e, 0, 1 - e); break;
    case ITEM_FREEZE: freeze(1); break;
    case ITEM_HORN: horn_go(1); break;
    case ITEM_MAGPIE: p.y += 1.6f; bird_put(p, 1, 0); snd(S_MAGPIE, .6f); break;
    case ITEM_RAIN: rain_on(1); snd_at(S_THUNDER, .8f, 0, .1f); break;
    }
}
static void items_gone(int what, uint8_t id) { const int own = what & 1 ? 0 : 1; for (int i = 0; i < NGLIDE; i++) if (s_glide[i].on && s_glide[i].owner == own && s_glide[i].id == id) { Glide *g = &s_glide[i]; if (what & 4) { g->on = 0; blast(kart[1].pos, 5.5f, own, 1); } else if (what & 2) { g->lost = 1; g->t = 0; } else { g->on = 0; if (g->kind != ITEM_PLANE) burst(g->p, 14, 0xFFFF, MOTE_RGB565(255, 230, 110), 6); } } }

/* ---- how they look ---- */
static void pool_paint(Vec3 p, Vec3 rt, Vec3 fw, float s, int tex, int red) {      /* red: on red ground its rim is broad and pale. A spill, s metres from its middle to its edge */
    const Vec3 R = v3_scale(rt, s * 1.38f), F = v3_scale(fw, s * 1.38f); VV q[4] = { see(v3_sub(v3_sub(p, R), F), 0, 48, 1), see(v3_add(v3_sub(p, R), F), 0, 0, 1), see(v3_add(v3_add(p, R), F), 48, 0, 1), see(v3_sub(v3_add(p, R), F), 48, 48, 1) }; if (!off_side(q, 4)) quad_clip(q, tex, red ? 12 : 11);
}
static void items_ground(void) {                                  /* pools of jam and spilled ink, painted on the road */
    for (int i = 0; i < NJAM; i++) if (s_jam[i].t > 0) { const Jam *j = &s_jam[i]; Vec3 d = v3_sub(j->p, s_cp); if (v3_dot(d, d) > 70 * 70) continue; pool_paint(j->p, j->r, j->f, JAM_R * 1.1f * fminf(1, .35f + j->t / 4) * fminf(1, (JAM_T - j->t) * 5 + .3f), TX_JAM, sg[j->seg].mat == RD_CARPET); }
    for (int i = 0; i < s_nink; i++) { const Ink *k = &s_ink[i]; Vec3 d = v3_sub(k->p, s_cp); if (v3_dot(d, d) < 80 * 80) pool_paint(k->p, sg[k->seg].r, sg[k->seg].f, k->r, TX_INK, 0); }
}
static int ink_on(const Kart *k) { if (!k->air) for (int i = 0; i < s_nink; i++) { const float dx = k->pos.x - s_ink[i].p.x, dz = k->pos.z - s_ink[i].p.z; if (dx * dx + dz * dz < s_ink[i].r * s_ink[i].r && fabsf(k->pos.y - s_ink[i].p.y) < 1.5f) return 1; } return 0; }
static void bird_wings(Vec3 p, Mat3 b, float a, float s) { for (int e = -1; e <= 1; e += 2) { Mat3 w = b; const Vec3 X = v3_scale(b.r[0], (float)e); w.r[0] = v3_add(v3_scale(X, cosf(a)), v3_scale(b.r[1], sinf(a))); w.r[1] = v3_sub(v3_scale(b.r[1], cosf(a)), v3_scale(X, sinf(a))); mote_model_draw_ex(mote, &wing, v3_add(p, v3_scale(X, .08f * s)), w, s); } }
static Mat3 flat_basis(float yaw) { Mat3 b = m3_identity(); m3_rotate_local(&b, 1, yaw); return b; }
static void items_draw(const Mat3 *view) {
    for (int i = 0; i < NJAM; i++) if (s_jam[i].t > 0 && in_view(s_jam[i].p, 40, 1)) { const Jam *j = &s_jam[i]; Mat3 b; b.r[0] = v3_norm(v3_sub(v3_scale(j->r, -1), j->f)); b.r[1] = v3(0, 1, 0); b.r[2] = v3_cross(b.r[0], b.r[1]); if (j->t > 2.5f) mote_model_draw_ex(mote, &jar, v3_add(j->p, v3_add(v3_scale(j->r, 1.75f), v3_scale(j->f, 1.2f))), b, 1.6f); }
    for (int i = 0; i < NRING; i++) if (s_ring[i].t > 0 && in_view(s_ring[i].p, 80, 10)) { const float t = s_ring[i].t, u = 1 - (1 - t) * (1 - t), y = s_ring[i].p.y + .3f; const uint16_t c = shade(s_ring[i].c, 1.15f - t * .7f); for (int h = 0; h < 3; h++) { const float r = s_ring[i].r * u * (1 - .07f * h); Vec3 a = v3(s_ring[i].p.x + r, y, s_ring[i].p.z); for (int n = 1; n <= 16; n++) { const float q = n * TPI / 16; const Vec3 e = v3(s_ring[i].p.x + cosf(q) * r, y, s_ring[i].p.z + sinf(q) * r); mote->scene_add_line(a, e, c); a = e; } } }
    for (int i = 0; i < NBIRD; i++) if (s_bird[i].on && in_view(s_bird[i].p, 120, 2)) { const Bird *b = &s_bird[i]; Mat3 m = flat_basis(b->yaw); mote_model_draw_ex(mote, &magpie, b->p, m, 1.5f); bird_wings(b->p, m, .25f + .75f * sinf(b->t * 17), 1.5f); if (b->back && b->item && b->item < ITEM_TYPES) mote->scene_add_billboard(v3_add(b->p, v3(0, -.55f, 0)), &items_im[b->item - 1], 0, 0, 24, 24, .85f, MOTE_BLEND_NONE); }
    if (s_rain > 0) for (int o = 0, near = 0; o < g_nk; o++) if ((s_rain_on >> o & 1) && in_view(s_cloud[o], 120, 3)) {      /* the clouds, and their rain */
        const Vec3 C = s_cloud[o]; const float gone = fminf(1, s_rain * 2); mote->scene_add_billboard(C, &items_im[5], 0, 1, 24, 14, 1.35f * gone, MOTE_BLEND_NONE); mote->scene_add_billboard(v3_add(C, v3_scale(view->r[0], .9f)), &items_im[5], 0, 1, 24, 14, 1.0f * gone, MOTE_BLEND_NONE); const Vec3 k = kart[o].pos;
        for (int n = 0, N = near++ ? 8 : 16; n < N; n++) { float t = g_racetime * 2.6f + n * .37f; t -= floorf(t); const float a = n * 2.4f, r = .35f + (n % 5) * .28f; Vec3 p = v3(C.x + cosf(a) * r, C.y - .4f - t * (C.y - k.y - .2f), C.z + sinf(a) * r), q = p; q.y -= .38f; mote->scene_add_line(p, q, n & 1 ? MOTE_RGB565(150, 214, 240) : MOTE_RGB565(214, 240, 250)); }
    }
    mote->scene_set_sun(v3_add(v3_scale(view->r[2], -.7f), v3(0, .7f, 0)));      /* lit from the camera's side: their colours always show */
    for (int i = 0; i < NGLIDE; i++) if (s_glide[i].on && in_view(s_glide[i].p, 100, 1)) {
        const Glide *g = &s_glide[i]; Mat3 b = flat_basis(g->yaw); Vec3 s = g->p;
        if (g->kind == ITEM_ROCKET) { if (g->lost) m3_rotate_local(&b, 0, -1.2f); m3_rotate_local(&b, 2, g->t * 5); mote_model_draw_ex(mote, &fwork, g->p, b, 1.7f); mote->scene_add_billboard(v3_sub(g->p, v3_scale(b.r[2], .95f)), &fx_im[4 + (int)(g->t * 20) % 3], 0, 0, 14, 14, .85f, MOTE_BLEND_NONE); continue; }
        if (g->kind == ITEM_BOWL) { m3_rotate_local(&b, 0, fmodf(g->t * 27 / .62f, TPI)); mote_model_draw_ex(mote, &bowl, g->p, b, 1.25f); s.y -= .5f; if (sg[g->seg].kind != K_GAP) mote->scene_add_shadow(s, .55f, .5f); continue; }
        if (g->kind == ITEM_CHERRY) { if (!g->lost) m3_rotate_local(&b, 0, g->t * 6); mote_model_draw_ex(mote, &cherry, g->p, b, 1.5f * (g->lost ? 1 + g->t : 1)); mote->scene_add_billboard(v3_add(g->p, v3_scale(b.r[1], 1.05f)), &fx_im[4 + (int)(g_racetime * 18) % 3], 0, 28, 14, 14, .5f, MOTE_BLEND_NONE); s.y = ground_y(s.x, s.z, g->seg) + .03f; if (sg[g->seg].kind != K_GAP) mote->scene_add_shadow(s, .5f, .4f); continue; }
        m3_rotate_local(&b, 2, .22f * sinf(g->t * 5)); if (g->lost) m3_rotate_local(&b, 0, -.35f); mote_model_draw_ex(mote, &glider, g->p, b, 1.5f); s.y -= .95f; if (!g->lost && sg[g->seg].kind != K_GAP) mote->scene_add_shadow(s, .5f, .4f); }
}
static void loco_draw(const Kart *k, Vec3 g, const Mat3 *m, const MoteRig *rig, float dist) {      /* the steam engine, whoever drives it looking out of the cab */
    const float S = 1.75f; mote_model_draw_ex(mote, &loco, g, *m, S); if (dist < 20) for (int n = 0; n < 6; n++) { static const float Z[3] = { -.50f, -.08f, .34f }; Mat3 b = *m; m3_rotate_local(&b, 0, k->wheel_spin * .7f); mote_model_draw_ex(mote, &locow, v3_add(g, v3_add(v3_scale(m->r[0], (n & 1 ? .285f : -.285f) * S), v3_add(v3_scale(m->r[2], Z[n >> 1] * S), v3_scale(m->r[1], .19f * S)))), b, S); }
    if (dist < 30) for (int p = P_SUIT; p <= P_HELMET; p++) { const MoteRigPart *q = &rig->parts[p]; for (int c = 0; c < q->nchunks; c++) { MoteObject o = { .pos = v3_add(g, v3_add(v3_scale(m->r[1], .30f * S), v3_scale(m->r[2], -.40f * S))), .basis = *m, .mesh = &q->chunks[c] }; mote->scene_add_object_scaled(&o, S); } }
}
static void kart_items_draw(const Kart *k, Vec3 g, const Mat3 *m, float S) {      /* what a kart shows: the can on its back, the open umbrella */
    if (k->foam > 0 || k->shake > 0) { Mat3 b = *m; Vec3 p = v3_add(g, v3_add(v3_scale(m->r[1], .34f * S), v3_scale(m->r[2], -.44f * S))); if (k->shake > 0) p = v3_add(p, v3_scale(m->r[1], .06f * sinf(k->shake * 60))); m3_rotate_local(&b, 0, .18f); mote_model_draw_ex(mote, &can, p, b, 1.0f); }
    if (k->umb > 0) { Mat3 b = *m; m3_rotate_local(&b, 0, -.62f); float s = fminf(1, (BROLLY_T - k->umb) * 5 + .2f); if (k->umb < 1.5f && ((int)(k->umb * 8) & 1)) s *= .92f; Vec3 p = v3_add(g, v3_add(v3_scale(m->r[1], .66f * S), v3_scale(m->r[2], -.34f * S))); mote_model_draw_ex(mote, &brolly, p, b, .92f * s); }
    if (k->ice > 0) { mote->scene_set_sun(v3_add(v3_scale(s_cb.r[2], -1), v3(0, .4f, 0))); mote_model_draw_ex(mote, &icering, g, *m, S * fminf(1, .25f + fminf(k->ice * 2.5f, 1))); }
    if (k->horn > 0) { Mat3 b = *m; const float s = fminf(1, k->horn * 5) * (1 + .12f * sinf(k->horn * 70)); mote_model_draw_ex(mote, &airhorn, v3_add(g, v3_scale(m->r[1], .62f * S)), b, 1.35f * s); }
    if (k->chilli > 0) { const int f = (int)(g_racetime * 18); const float s = (k->chilli < 1.2f && (f & 2) ? .20f : .34f) * S; static const float X[7] = { -.34f, .34f, -.40f, .40f, -.20f, .20f, 0 }, Z[7] = { -.42f, -.42f, .10f, .10f, .52f, .52f, -.62f }; for (int n = 0; n < 7; n++) mote->scene_add_billboard(v3_add(g, v3_add(v3_scale(m->r[0], X[n] * S), v3_add(v3_scale(m->r[2], Z[n] * S), v3_scale(m->r[1], .20f * S)))), &fire_im[(f * 3 / 4 + n) % 3], 0, 0, 16, 16, s * (n == 6 ? 1.3f : 1), MOTE_BLEND_NONE); }
}
static void kart_items_fx(Kart *k, const Mat3 *m, float dt) {     /* foam, drops of jam, splashes */
    if (k->foam > 0) for (int n = 0; n < 2; n++) { Vec3 p = v3_add(k->pos, v3_add(v3_scale(m->r[2], -1.15f), v3(prnd() * .3f, .45f, prnd() * .3f))); if (frand() < dt * 18) part(PT_PUFF, p, v3(prnd() * 2 - m->r[2].x * 3, .6f + frand(), prnd() * 2 - m->r[2].z * 3), .45f, .55f, 0, 2); if (frand() < dt * 30) part(PT_SPARK, p, v3(prnd() * 3 - m->r[2].x * 5, 1.5f + frand() * 1.5f, prnd() * 3 - m->r[2].z * 5), .4f, 1, n ? 0xFFFF : MOTE_RGB565(196, 236, 246), 0); }
    if (k->train != 0) { Vec3 c = v3_add(k->pos, v3_add(v3_scale(m->r[2], 1.0f), v3_scale(m->r[1], 1.8f))); const Vec3 v = v3_scale(m->r[2], k->speed * .72f); if (frand() < dt * 15) part(PT_PUFF, c, v3(v.x + prnd(), 6.5f + frand(), v.z + prnd()), .55f, .75f, 0, 2); if (frand() < dt * 16) part(PT_PUFF, v3_add(k->pos, v3_scale(m->r[0], frand() < .5f ? -.6f : .6f)), v3(prnd() * 4, .5f, prnd() * 4), .4f, .6f, 0, 2); if (frand() < dt * 20) part(PT_SPARK, v3_add(k->pos, v3(prnd(), .1f, prnd())), v3(prnd() * 4, 1.5f, prnd() * 4), .3f, 1, MOTE_RGB565(255, 220, 120), 0); }
    if (k->chilli > 0 && frand() < dt * 26) part(frand() < .4f ? PT_FIRE : PT_SPARK, v3_add(k->pos, v3_add(v3_scale(m->r[2], -1), v3(prnd(), .3f, prnd()))), v3(prnd() * 2, 1.5f + frand(), prnd() * 2), .4f, .55f, MOTE_RGB565(255, 190, 80), 0);
    if (k->ice > 0 && frand() < dt * 10) part(PT_SPARK, v3_add(k->pos, v3(prnd() * 1.4f, .7f, prnd() * 1.4f)), v3(prnd(), .6f, prnd()), .5f, 1, frand() < .5f ? 0xFFFF : MOTE_RGB565(170, 226, 255), 0);
    if (k->sticky > 0 && frand() < dt * 20) part(PT_SPARK, v3_add(k->pos, v3(prnd(), .2f, prnd())), v3(prnd() * 2, 1.5f + frand(), prnd() * 2), .4f, 1, frand() < .5f ? MOTE_RGB565(236, 72, 92) : MOTE_RGB565(160, 26, 62), 0);
    if (rained_on(k) && frand() < dt * 24) part(PT_SPARK, v3_add(k->pos, v3(prnd() * 1.6f, 0, prnd() * 1.6f)), v3(prnd() * 2, 1.4f, prnd() * 2), .25f, 1, MOTE_RGB565(190, 230, 246), 0);
}
