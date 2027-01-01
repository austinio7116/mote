/* MotoKart 2: the battle, in an arena. One gold cup. Whoever carries it collects seconds; touching the carrier takes it, and a carrier who is hit or falls drops it;
 * the first to HOLD_T seconds wins. After it changes hands nobody can take it for SAFE_T seconds (about three).
 * With two players the unit of the carrier decides when the cup is lost, and says so again until the other answers. */
#define HOLD_T 30
#define SAFE_T(k) (2.3f + .7f * DR(k)->kg)                       /* a heavy kart holds on to it a little longer: that makes up for its slow start */
#define BACK_T 5.0f                                                /* whoever lost it to a touch cannot take it straight back */
#define NARENA 3
static float s_since, g_hold[NKART], g_cupsafe, g_cupsay, s_binch[NKART], s_bback[NKART]; static Vec3 g_cupp; static int8_t g_cupat, g_batwin, g_cupgiven, g_cupwas;      /* seconds held; who carries it, -1: it stands at g_cupp; who has won, -1: nobody yet; who lost it last */
enum { CUP_FREE, CUP_MINE, CUP_YOURS, CUP_WON, CUP_TOUCH };
static int battle_on(void) { return g_link ? g_bat2 : g_mode == MODE_BATTLE; }
static void battle_start(void) {
    memset(g_hold, 0, sizeof g_hold); memset(s_binch, 0, sizeof s_binch); memset(s_bback, 0, sizeof s_bback); g_cupat = g_batwin = g_cupwas = -1; g_cupsafe = g_cupsay = 0; g_cupgiven = 0;
    const int turn = g_link ? g_ns / 4 : (int)(frand() * g_ns);
    for (int i = 0; i < g_nk; i++) { Kart *k = &kart[i]; const int slot = g_link ? (i ? 1 - (g_authority ? 0 : 1) : (g_authority ? 0 : 1)) : i, s = (turn + slot * g_ns / g_nk) % g_ns; k->pos = track_point(s, 3); k->pos.y += RIDE_H; k->seg = k->safe = s; k->yaw = atan2f(-k->pos.x, -k->pos.z); k->prog = sg[s].cum / t_total; if (k->remote) { rp_x = k->pos.x; rp_z = k->pos.z; rp_yaw = k->yaw; } }      /* all as far from one another, looking to the middle */
    for (int i = 0; i < g_nk; i++) kart[i].place = i + 1;
    const int s = g_link ? 0 : (turn + g_ns / (2 * g_nk) + (int)(frand() * g_nk) * g_ns / g_nk) % g_ns; g_cupp = track_point(s, g_link ? 0 : -6); g_cupp.y += .02f;      /* between two of them; for two players both halves of the arena are alike */
    static const float L[4] = { -8.5f, -3, 3, 8.5f }; for (int p = 0; p < NBOX_PTS; p++) for (int c = 0; c < 4; c++) { ItemBox *b = &box[p * 4 + c]; b->seg = ((p * 2 + 1) * g_ns / (NBOX_PTS * 2) + (c & 1) * (p < NBOX_PTS / 2 ? 3 : p > NBOX_PTS / 2 ? -3 : 0) + g_ns) % g_ns; b->lat = L[c]; }      /* the parcels stand all over the arena */
}
static float arena_r(Vec3 p) { return sqrtf(p.x * p.x + p.z * p.z); }
static float even(float v) { return battle_on() ? 1 + (v - 1) * .5f : v; }      /* in a battle everybody turns and starts at every moment: the drivers differ half as much in that */
static int carries(const Kart *k) { return battle_on() && g_cupat >= 0 && k == &kart[g_cupat]; }
static int cup_holder(void) { return g_cupat; }
static int battle_aim(const Kart *k) {                            /* whom a plane is thrown at: the carrier; the carrier throws at the nearest ahead of its nose */
    const int me = (int)(k - kart); if (g_cupat >= 0 && g_cupat != me) return g_cupat; int b = -1; float bd = 45; for (int i = 0; i < g_nk; i++) if (i != me) { const Vec3 d = v3_sub(kart[i].pos, k->pos); const float a = d.x * sinf(k->yaw) + d.z * cosf(k->yaw), q = flatd(kart[i].pos, k->pos); if (a > .5f * q && q < bd) { bd = q; b = i; } } return b;
}
static float battle_pace(const Kart *k) { static const float L[3] = { .76f, .83f, .88f }; return !battle_on() ? 1 : (k->is_player || g_link ? 1 : L[level() > 2 ? 2 : level()]) * (carries(k) ? (g_nk > 2 ? 1.10f : .87f) : 1); }      /* the carrier is a little faster than those after it; in a closed arena that alone does not save anybody. With one other player it is a little slower instead */

/* ---- how a rival drives here ---- */
static float clear_way(Vec3 p, Vec3 q) {                          /* 0: the straight way from p to q is free; else how badly something stands in it */
    float worst = 0; const float dx = q.x - p.x, dz = q.z - p.z, L2 = dx * dx + dz * dz + 1e-4f; const float t0 = mote_clampf(-(p.x * dx + p.z * dz) / L2, 0, 1), mx = p.x + dx * t0, mz = p.z + dz * t0, m = sqrtf(mx * mx + mz * mz); if (m < A_IN + 1) worst = A_IN + 1 - m;
    for (int n = 0; n < s_nthing; n++) { Vec3 c; float r; if (!solid_at(n, &c, &r) || arena_r(c) > A_OUT || arena_r(c) < 1) continue; r += 1.2f; const float t = mote_clampf(((c.x - p.x) * dx + (c.z - p.z) * dz) / L2, 0, 1), ax = p.x + dx * t - c.x, az = p.z + dz * t - c.z, d = sqrtf(ax * ax + az * az); const float cx = c.x - p.x, cz = c.z - p.z, d0 = sqrtf(cx * cx + cz * cz) + .01f; if (d0 < r) worst = fmaxf(worst, 3 * (cx * dx + cz * dz) / (d0 * sqrtf(L2)) + .6f); else if (d < r) worst = fmaxf(worst, r - d); }      /* close beside it already: any way that leads off is good */
    const float e = arena_r(q) - (A_OUT - 1.2f); return fmaxf(worst, e * 1.5f);
}
static Vec3 way_round(Vec3 p, Vec3 q) {                           /* the middle stands in the way: first to the side of it that is nearer to the goal */
    const float dx = q.x - p.x, dz = q.z - p.z, L2 = dx * dx + dz * dz + 1e-4f, t = mote_clampf(-(p.x * dx + p.z * dz) / L2, 0, 1), mx = p.x + dx * t, mz = p.z + dz * t, m = sqrtf(mx * mx + mz * mz); if (m > A_IN + 1.6f || t <= 0 || t >= 1) return q;
    float a = atan2f(p.z, p.x), b = angwrap(atan2f(q.z, q.x) - a); const float s = b > 0 ? 1 : -1, r = fmaxf(arena_r(p), A_IN + 2), off = acosf(mote_clampf((A_IN + 1.8f) / r, 0, 1)); a += s * fminf(fabsf(b), off + .35f); return v3((A_IN + 2.6f) * cosf(a), p.y, (A_IN + 2.6f) * sinf(a));
}
static float s_fway[NKART];                                      /* the way a carrier has chosen */
static Vec3 flee_to(const Kart *k) {                              /* of twenty ways the one that leads farthest from everybody and leaves the most room beyond */
    const int me = (int)(k - kart); const int safe = g_cupsafe > 1.0f; float best = -1e9f, ba = k->yaw; for (int n = 0; n < 20; n++) {
        const float a = k->yaw + n * (TPI / 20), turn = fabsf(angwrap(a - k->yaw)); float v = -turn * (safe ? 3.2f : 2.6f) - 1.2f * fabsf(angwrap(a - s_fway[me])); for (int far = 0; far < 3; far++) {
            const float D = far == 2 ? 20 : far ? 12 : 6, tm = D / 14 + turn * .3f; Vec3 q = v3(k->pos.x + sinf(a) * D, k->pos.y, k->pos.z + cosf(a) * D); const float bad = clear_way(k->pos, q); v -= fmaxf(0, bad) * (far == 2 ? .25f : far ? 1.2f : 5); const float r = arena_r(q); if (r > A_OUT - 2) { q.x *= (A_OUT - 2) / r; q.z *= (A_OUT - 2) / r; }      /* then on along the wall */
            float near = 18; for (int i = 0; i < g_nk; i++) if (i != me && kart[i].fall <= 0) { const Vec3 e = v3(kart[i].pos.x + sinf(kart[i].yaw) * kart[i].speed * tm * .7f, 0, kart[i].pos.z + cosf(kart[i].yaw) * kart[i].speed * tm * .7f); near = fminf(near, fminf(flatd(q, e), flatd(q, kart[i].pos) + 2)); } v += near * (far == 2 ? .7f : far ? .9f : safe ? .3f : 1.0f);
        }
        if (v > best) { best = v; ba = a; }
    } s_fway[me] = ba; return v3(k->pos.x + sinf(ba) * 9, k->pos.y, k->pos.z + cosf(ba) * 9);
}
static void battle_drive(Kart *k, float dt, float *steer, float *throttle, float *drift) {
    const int me = (int)(k - kart); Vec3 to; int calm = 0; const float skill = k->is_player ? 1 : level() * .5f;
    if (carries(k)) to = flee_to(k);
    else {
        const Vec3 cup = g_cupat < 0 ? g_cupp : kart[g_cupat].pos; const float d = flatd(cup, k->pos); int rank = 0; for (int i = 0; i < g_nk; i++) if (i != me && i != g_cupat && flatd(kart[i].pos, cup) < d) rank++;
        to = cup; if (g_cupat >= 0) {                             /* the nearest goes straight for the carrier, the next cuts across its way, the others come the other way round */
            const Kart *h = &kart[g_cupat]; const float lead = rank == 0 ? .75f : rank == 1 ? 1.5f : 1.1f, t = fminf(d / 16, 1.6f) * lead * (.45f + .55f * skill); to.x += sinf(h->yaw) * h->speed * t; to.z += cosf(h->yaw) * h->speed * t;
            if (rank >= 2 && d > 9) { const float a = atan2f(h->pos.z, h->pos.x), ha = sinf(h->yaw) * -sinf(a) + cosf(h->yaw) * cosf(a), b = a + (ha > 0 ? 1 : -1) * (rank >= 1 + level() ? 1.5f + .5f * (rank & 1) : .75f); const float r = mote_clampf(arena_r(h->pos) + (rank & 1 ? 5 : -5), A_IN + 3, A_OUT - 3);      /* the rest wait farther along its way */ to = v3(r * cosf(b), 0, r * sinf(b)); }
            if (g_cupsafe > .5f && d < 5) calm = 1;               /* it cannot be taken yet: keeps close */
        }
        const float r = arena_r(to), R = mote_clampf(r, A_IN + 1, A_OUT - 1); if (r > .1f) { to.x *= R / r; to.z *= R / r; }
        const int far = rank >= 1 + level() && g_cupat >= 0;      /* enough are after it: this one fetches a parcel first */
        if (k->item == ITEM_NONE && (d > 8 || far)) { float bd = far ? 30 : 9; for (int b = 0; b < NBOX; b++) if (box[b].active) { const Vec3 q = track_point(box[b].seg, box[b].lat); const float e = flatd(q, k->pos); if (e < bd && fabsf(angwrap(atan2f(q.x - k->pos.x, q.z - k->pos.z) - k->yaw)) < (far ? 1.6f : .5f)) { bd = e; to = q; } } }      /* a parcel on the way */
        to = way_round(k->pos, to);
    }
    float want = atan2f(to.x - k->pos.x, to.z - k->pos.z);
    { float bv = 1e9f, bw = want; for (int n = 0; n < 9; n++) { const float a = want + ((n + 1) / 2) * (n & 1 ? .32f : -.32f), D = fminf(8, flatd(to, k->pos)); const float v = clear_way(k->pos, v3(k->pos.x + sinf(a) * D, 0, k->pos.z + cosf(a) * D)) * 3 + fabsf(angwrap(a - want)) + .25f * fabsf(angwrap(a - k->yaw)); if (v < bv) { bv = v; bw = a; } } want = bw; }      /* round what stands in the way */
    if (!k->is_player && level() < 2) want += (level() ? .16f : .42f) * sinf(g_racetime * 1.7f + me * 2.4f);      /* on the easier levels they aim less well */
    float err = angwrap(want - k->yaw); *steer = mote_clampf(err * 2.6f, -1, 1); const float turn = fabsf(err); const float top = KMAX_ROAD * DIFF_AISPD[level()] * DR(k)->top * 1.03f * battle_pace(k), go = turn > 1.5f ? 6 : turn > .8f ? 9.5f : calm ? top * .85f : top; *throttle = k->speed < go ? 1 : k->speed > go + 2 ? -.7f : 0; *drift = turn > .6f && turn < 1.5f && k->speed > 9;
    for (int b = 0; b < NJAM; b++) if (s_jam[b].t > 1) { const Vec3 q = v3_sub(s_jam[b].p, k->pos); const float a = q.x * sinf(k->yaw) + q.z * cosf(k->yaw), c = q.x * cosf(k->yaw) - q.z * sinf(k->yaw); if (a > 0 && a < 9 && fabsf(c) < 2.0f) *steer = mote_clampf(*steer + (c > 0 ? -.8f : .8f), -1, 1); }
    s_binch[me] = fabsf(k->speed) < 2.5f && k->spin <= 0 && !k->air ? s_binch[me] + dt : 0; if (s_binch[me] > .8f) { s_binch[me] = 0; s_bback[me] = .8f; }      /* stuck: back a little, turning */
    if (s_bback[me] > 0) { s_bback[me] -= dt; *throttle = -1; *steer = k->speed < 0 ? (err > 0 ? 1 : -1) : 0; *drift = 0; if (k->speed > 0) k->speed = 0; }
}

/* ---- the cup ---- */
static void link_send_cup(int what) { const int t = (int)(g_hold[0] * 10); const int16_t x = (int16_t)(g_cupp.x * 128), z = (int16_t)(g_cupp.z * 128); const uint8_t m[9] = { 0xA5, 'C', (uint8_t)what, (uint8_t)t, (uint8_t)(t >> 8), (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)z, (uint8_t)(z >> 8) }; mote->link_send(m, 9); g_cupsay = .4f; }
static void cup_to(int i) {
    const int was = g_cupat; g_cupat = (int8_t)i; g_cupsafe = SAFE_T(&kart[i]); s_since = 0; for (int q = 0; q < g_nk; q++) if (q != i && !kart[q].remote && flatd(kart[q].pos, kart[i].pos) < 7) { kart[q].speed *= .55f; kart[q].boost = 0; }      /* those close by are slowed for a moment: it can get away */
    Vec3 q = kart[i].pos; q.y += 1.4f; burst(q, 16, MOTE_RGB565(255, 220, 90), MOTE_RGB565(255, 250, 220), 4); kart[i].boost = fmaxf(kart[i].boost, 1.6f); TELL(&kart[i], "has the CUP");
    if (i == 0) { snd(S_CUP, 1); mote->rumble(.4f, 120); note("YOU HAVE THE CUP", ""); } else { if (was == 0) { snd(S_CUPDROP, 1); mote->rumble(.5f, 160); } note(g_link ? "P2" : DR(&kart[i])->name, was == 0 ? " TOOK THE CUP" : " HAS THE CUP"); }
}
static void cup_drop(Vec3 p) {                                    /* it stands where the carrier was hit */
    TELL(&kart[g_cupat], "drops the CUP"); if (g_cupat == 0) note("YOU DROPPED THE CUP", ""); else note("THE CUP IS FREE", ""); g_cupwas = g_cupat; g_cupat = -1; g_cupsafe = .5f; const float r = arena_r(p), R = mote_clampf(r, A_IN + 1.5f, A_OUT - 2); p.x *= R / fmaxf(r, .1f); p.z *= R / fmaxf(r, .1f); float lat, pg, sy, w; Vec3 f, x; track_query(p, kart[0].seg, &lat, &pg, &sy, &f, &x, &w); int b = 0; float bd = 1e9f; for (int i = 0; i < g_ns; i++) { const float d = flatd(sg[i].c, p); if (d < bd) { bd = d; b = i; } } track_query(p, b, &lat, &pg, &sy, &f, &x, &w); p.y = sy + .02f; g_cupp = p;
}
static int battle_run(float dt) {                                 /* 1 when somebody has won */
    if (g_batwin >= 0) return 1; s_since += dt; if (g_cupsafe > 0) g_cupsafe -= dt;
    if (g_link) { g_cupsay -= dt; if (g_cupsay <= 0) { if (g_cupat == 0) link_send_cup(CUP_MINE); else if (g_cupgiven == CUP_YOURS && g_cupat == 1) link_send_cup(CUP_YOURS); else if (g_cupgiven == CUP_YOURS && g_cupat < 0) link_send_cup(CUP_FREE); } }
    if (g_cupat < 0) {
        int b = -1; float bd = 2.0f; if (g_cupsafe <= 0) for (int i = 0; i < (g_link ? 1 : g_nk); i++) { const Kart *k = &kart[i]; if (k->spin > 0 || k->fall > 0) continue; const float d = flatd(k->pos, g_cupp); if (d < bd && fabsf(k->pos.y - g_cupp.y) < 2) { bd = d; b = i; } } if (b >= 0) { g_cupgiven = 0; cup_to(b); if (g_link) link_send_cup(CUP_MINE); } return 0;
    }
    if (g_link && g_cupat && g_tie && s_since < .35f && g_hold[0] < 1 && g_hold[1] < 1 && !g_cupgiven && kart[0].spin <= 0 && flatd(kart[0].pos, g_cupp) < 2) { cup_to(0); link_send_cup(CUP_MINE); return 0; }      /* reached at the same moment: the units never start at quite the same time, so the toss decides */
    if (g_link && g_cupat) {                                      /* the other unit counts for its own kart; a touch seen here is reported to it */
        if (g_cupsafe <= 0 && kart[0].spin <= 0 && kart[0].fall <= 0 && flatd(kart[0].pos, kart[1].pos) < 2.05f && g_cupsay <= .25f) link_send_cup(CUP_TOUCH); return 0; }
    const Kart *h = &kart[g_cupat]; g_hold[g_cupat] += dt; if (g_hold[g_cupat] >= HOLD_T) { g_hold[g_cupat] = HOLD_T; g_batwin = g_cupat; if (g_link) { link_send_cup(CUP_WON); link_send_cup(CUP_WON); } return 1; }
    if (h->spin > 0 || h->fall > 0) { g_cupgiven = CUP_YOURS; cup_drop(h->pos); if (g_link) link_send_cup(CUP_FREE); return 0; }
    if (g_cupsafe <= 0) {
        int b = -1; float bd = 2.05f; for (int i = 0; i < g_nk; i++) if (i != g_cupat && !(g_nk > 2 && i == g_cupwas && s_since < BACK_T) && kart[i].spin <= 0 && kart[i].fall <= 0) { const float d = flatd(kart[i].pos, h->pos); if (d < bd && fabsf(kart[i].pos.y - h->pos.y) < 1.5f) { bd = d; b = i; } }      /* karts are pushed apart at 1.7: this is a touch */
        if (b >= 0) { g_cupwas = g_cupat; g_cupgiven = CUP_YOURS; cup_to(b); if (g_link) link_send_cup(CUP_YOURS); }
    }
    return 0;
}
static void battle_heard(const uint8_t *m) {                      /* from the other player */
    if (!g_bat2 || g_batwin >= 0) return; const int what = m[2]; if (what == CUP_TOUCH) { if (g_cupat == 0 && g_cupsafe <= .1f && kart[1].spin <= 0 && flatd(kart[0].pos, kart[1].pos) < 5) { g_cupwas = 0; g_cupgiven = CUP_YOURS; cup_to(1); link_send_cup(CUP_YOURS); } return; } const float secs = (m[3] | m[4] << 8) * .1f; g_hold[1] = secs;
    if (what == CUP_WON) { g_hold[1] = HOLD_T; g_batwin = 1; g_cupat = 1; }
    else if (what == CUP_MINE) { g_cupgiven = 0; if (g_cupat < 0 || (g_cupat == 0 && !g_tie && g_cupsafe > 0 && g_hold[0] < 1 && secs < 1)) cup_to(1); }      /* both took it at once: a toss at the start says whose it is */
    else if (what == CUP_YOURS) { if (g_cupat != 0) { g_cupgiven = 0; cup_to(0); } link_send_cup(CUP_MINE); }
    else if (g_cupat == 1) { cup_drop(v3((int16_t)(m[5] | m[6] << 8) / 128.0f, 0, (int16_t)(m[7] | m[8] << 8) / 128.0f)); g_cupgiven = 0; }
}
static void battle_places(void) { for (int a = 0; a < g_nk; a++) { int p = 1; for (int b = 0; b < g_nk; b++) p += b != a && (g_hold[b] > g_hold[a] || (g_hold[b] == g_hold[a] && b < a)); kart[a].place = p; } }
static Vec3 cup_pos(void) { if (g_cupat < 0) { Vec3 p = g_cupp; p.y += .25f; return p; } Vec3 p = kart[g_cupat].pos; p.y += 1.45f; return p; }
static void battle_draw(void) {
    if (!battle_on() || g_state == ST_TITLE) return; const Vec3 p = cup_pos(); if (g_cupat < 0) mote->scene_add_shadow(v3(g_cupp.x, g_cupp.y + .03f, g_cupp.z), .7f, .6f);
    if (in_view(p, 130, 2) && (g_cupat == 0 || v3_dot(v3_sub(p, s_cp), s_cb.r[2]) > 3.2f)) { Mat3 b = m3_identity(); m3_rotate_local(&b, 1, g_racetime * 1.8f); mote_model_draw_ex(mote, &goldcup, p, b, g_cupat < 0 ? 1.35f : g_cupat ? 1.15f : .8f); }
}
