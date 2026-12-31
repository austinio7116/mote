/* Playing alone: the Night Road (eight fights and an ending), survival and time attack. Nothing of this is known to the rules of a fight. */
#include "story.inc"
static void solo_save(void) { mote->save(1, &s_road, s_road.magic ? sizeof s_road : 0); }
static void rec_save(void) { mote->save(2, &s_rec, sizeof s_rec); }
static void solo_load(void) {
    if (mote->load(1, &s_road, sizeof s_road) != sizeof s_road || s_road.magic != 0x71 || s_road.step >= STEPS || s_road.level < 1 || s_road.level > 5 || in_table(s_road.who, -1) < 0) memset(&s_road, 0, sizeof s_road);
    if (mote->load(2, &s_rec, sizeof s_rec) != sizeof s_rec || s_rec.magic != 0x72) { memset(&s_rec, 0, sizeof s_rec); s_rec.magic = 0x72; s_rec.gentle = 1; }
    if (s_rec.casts != FIGHTERS) { s_rec.casts = FIGHTERS; memset(s_rec.best, 0, sizeof s_rec.best); memset(s_rec.split, 0, sizeof s_rec.split); }      /* other opponents: the old times say nothing any more */
}
static const Story *story_of(int i) { for (unsigned k = 0; k < sizeof STORY / sizeof STORY[0]; k++) if (STORY[k].no == ROSTER[i].no) return &STORY[k]; return 0; }
static uint32_t roll(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return *r >> 4; }
static int rival_of(int me) { const Story *S = story_of(me); const int r = S ? in_table(S->rival, -1) : -1; return r >= 0 && r != me ? r : (me + 1) % FIGHTERS; }
static int last_one(int me) { return in_table(NO_VOSS, !me); }
/* who stands at a fight of the road, where and when. The same seed gives the same road, so it need not be kept */
static void road_at(int me, uint32_t seed, int step, int *foe, int *wear, int *place, int *night) {
    int8_t list[FIGHTERS]; uint8_t where[NPLACES]; int n = 0; uint32_t r = seed * 2654435761u + 77; const int rv = rival_of(me), la = last_one(me); for (int i = 0; i < FIGHTERS; i++) if (i != me && i != rv && i != la && ROSTER[i].no < NO_VOSS) list[n++] = (int8_t)i; for (int i = 0; i < NPLACES; i++) where[i] = (uint8_t)i;
    for (int i = n - 1; i > 0; i--) { const int k = roll(&r) % (i + 1); const int8_t q = list[i]; list[i] = list[k]; list[k] = q; } for (int i = NPLACES - 1; i > 0; i--) { const int k = roll(&r) % (i + 1); const uint8_t q = where[i]; where[i] = where[k]; where[k] = q; }
    static const uint8_t AT[STEPS] = { 0, 1, 2, 0, 3, 4, 0, 0 }, NIGHT[STEPS] = { 0, 0, 0, 0, 1, 1, 1, 1 }; *night = NIGHT[step]; *wear = 0; const Story *S = story_of(rv);
    if (step == 3) { *foe = rv; *place = S ? S->home : 4; } else if (step == 6) { *foe = ROSTER[me].alt ? me : rv; *wear = !s_dme; *place = 1; } else if (step == 7) { *foe = la; *place = 9; }
    else { const int k = AT[step]; *foe = n ? list[k % n] : rv; *wear = k >= n && ROSTER[*foe].alt; int q = 0; for (int i = 0; i < NPLACES; i++) if (where[i] != 1 && where[i] != 9 && where[i] != (S ? S->home : 4) && q++ == k) *place = where[i]; }
    *place %= NPLACES;
}
/* how well the computer plays: the road begins gently and climbs a little with every fight; surviving climbs with the wins */
static int solo_skill(void) {
    static const int8_t UP[STEPS] = { -10, -8, -6, -4, -2, 0, 2, 3 };
    if (s_solo == SOLO_SURVIVAL) return clampi(10 + s_wins * 3, 0, 80); if (s_solo != SOLO_ROAD) return SKILL[s_level];
    return s_road.level == 5 ? s_road.step ? 80 : 75 : SKILL[s_road.level] + UP[s_road.step];
}
/* the help after lost fights: felt at once, and more with every further one. On Master half of it, on the road alone */
static uint8_t s_lostrun;      /* fights lost one after the other in "One fight" */
static int help_of(int lost, int level) { const int n = lost > 6 ? 6 : lost, k = n ? 5 + n * 5 : 0; return level == 5 ? k / 2 : k; }
static void solo_help(Ai *a) { a->help = s_rec.gentle && (s_solo == SOLO_ROAD ? s_road.level : s_level) < 5 && (s_solo == SOLO_ROAD || !s_solo); a->ease = (int16_t)(!s_rec.gentle ? 0 : s_solo == SOLO_ROAD ? help_of(s_road.losses, s_road.level) : !s_solo && s_level < 5 ? help_of(s_lostrun, s_level) : 0); }
static bool words_for_beginners(void) { return !LK.on && (s_mode == 1 || (s_mode == 0 && (s_solo == SOLO_ROAD ? s_road.level : s_level) < 3)); }
static void solo_keep(void) { s_keepat[0] = (int8_t)s_foe; s_keepat[1] = (int8_t)s_dfoe; s_keepat[2] = (int8_t)s_placeno; s_keepat[3] = (int8_t)s_night; s_keepat[4] = 1; }
static int8_t s_watch = -1;      /* an ending seen again: who was chosen before */
static void solo_leave(void) { if (s_watch >= 0) { s_me = (uint8_t)s_watch; s_watch = -1; } if (s_keepat[4]) { s_foe = (uint8_t)s_keepat[0]; s_dfoe = (uint8_t)s_keepat[1]; s_placeno = (uint8_t)s_keepat[2]; s_night = (uint8_t)s_keepat[3]; s_keepat[4] = 0; if (s_me == s_foe && s_dme == s_dfoe) s_dfoe = !s_dme; if (!pair_ok(s_me, s_foe)) s_foe = !s_me; } s_solo = 0; s_need = 2; s_lent = 0; }
static void solo_home(void) { solo_leave(); s_row = 0; ask(2); }
/* the next opponent is set, with place and light */
static void solo_next(void) {
    int foe = 0, wear = 0, place = 0, night = 0;
    if (s_solo == SOLO_ROAD) road_at(s_me, s_road.seed[0] | s_road.seed[1] << 8, s_road.step, &foe, &wear, &place, &night);
    else if (s_solo == SOLO_TIME) { int n = 0, l[FIGHTERS]; for (int i = 0; i < FIGHTERS; i++) if (ROSTER[i].no < NO_VOSS2) l[n++] = i; foe = l[s_wins % n]; wear = s_wins >= n && ROSTER[foe].alt; place = (s_wins * 5 + 2) % NPLACES; night = s_wins & 1; }
    else { uint32_t r = s_seed * 69069 + 5 + s_wins; for (int k = 0; k < 40; k++) { foe = roll(&r) % FIGHTERS; if (foe != s_foe && foe != s_me && !shut(ROSTER[foe].no)) break; } if (shut(ROSTER[foe].no)) foe = !s_me; place = s_placeno; night = s_night; if (s_wins % 3 == 0) { place = roll(&r) % NPLACES; night = roll(&r) & 1; } }
    if (foe == s_me) { if (!ROSTER[foe].alt) foe = !s_me; else wear = !s_dme; } s_foe = (uint8_t)foe; s_dfoe = (uint8_t)wear; s_placeno = (uint8_t)place; s_night = (uint8_t)night; s_need = s_solo == SOLO_ROAD ? 2 : 1; s_second = 0;
}
static void road_open(void) { solo_next(); pick_open(4); s_page = PG_ROAD; s_page_t = 0; s_talk = s_road.step == 3 || s_road.step == 7; }
static void solo_new(int kind) {      /* the fighter has been chosen */
    keep(); solo_keep(); s_solo = (uint8_t)kind; s_wins = s_hurt = s_newbest = 0; s_time = 0; s_gap = 0; s_hp = -1; s_shot_ = 0;
    if (kind == SOLO_ROAD) { s_seed = s_seed * 69069 + 1 + (uint32_t)(mote->micros() & 0xFFFF); s_road = (Road){ 0x71, ROSTER[s_me].no, s_dme, 0, s_level, 0, { (uint8_t)(s_seed >> 8), (uint8_t)(s_seed >> 16) }, 0, 0 }; solo_save(); road_open(); return; }
    solo_next(); ask(0);
}
static void solo_goon(void) { solo_keep(); s_solo = SOLO_ROAD; s_me = (uint8_t)in_table(s_road.who, 0); s_dme = wear_of(s_me, s_road.dress); road_open(); }
/* after match(): what the way of playing changes in it */
static void solo_match(void) {
    s_ai[1].skill = (int16_t)solo_skill(); if (s_solo == SOLO_SURVIVAL && s_hp > 0) { g_sim.f[0].hp = (int16_t)s_hp; s_red[0] = s_hp; } if (s_solo == SOLO_SURVIVAL) s_hurt = 0;
}
static void drop_open(void);
static void end_open(int shot) {
    const Story *S = story_of(s_me); s_shot_ = (uint8_t)shot; const Shot *q = &S->shot[shot]; int foe = q->who < 0 ? -1 : in_table(q->who, -1); if (foe < 0 || !pair_ok(foe, s_me)) foe = !s_me; s_foe = (uint8_t)foe; s_dfoe = 0; if (s_foe == s_me) s_dfoe = !s_dme; s_placeno = q->place % NPLACES; s_night = q->night; s_page = PG_END; s_wait = 0; s_page_t = 0;
}
static void road_done(void) {      /* the last door */
    const int no = ROSTER[s_me].no; s_newbest = !s_rec.mark[no] && ROSTER[s_me].alt; s_rec.mark[no] |= s_road.level == 5 ? 3 : 1; if (ROSTER[s_foe].no >= NO_VOSS) s_rec.voss = 1; rec_save(); s_road.magic = 0; solo_save(); if (story_of(s_me)) end_open(0); else { s_shot_ = 9; s_page = PG_RESULT; }
}
static void solo_done(void) {      /* a fight is over */
    const bool won = g_sim.f[0].wins > g_sim.f[1].wins; s_count = 9; s_page_t = 0; s_row = 0;
    if (s_solo == SOLO_ROAD) {
        if (!won) { if (s_road.losses < 200) s_road.losses++; if (s_road.tries < 250) s_road.tries++; solo_save(); s_page = PG_RESULT; return; }
        if (s_road.step == STEPS - 1) { const int two = in_table(NO_VOSS2, -1); if (two >= 0 && !s_second) { s_second = 1; s_foe = (uint8_t)two; s_dfoe = 0; s_need = 1; ask(0); return; } road_done(); return; }      /* he gets up once more */
        const int was = s_road.step; s_road.step++; s_road.losses = 0; solo_save(); if (was == 2 || was == 5) drop_open(); else road_open(); return;
    }
    if (s_solo == SOLO_SURVIVAL) {
        const int full = FULL_HP(0); if (won) { s_wins++; s_hp = g_sim.f[0].hp + (s_hurt ? full / 5 : full / 4); if (s_hp > full) s_hp = full; solo_next(); ask(0); return; }
        uint8_t *m = &s_rec.most[ROSTER[s_me].no]; if (s_wins > *m) { *m = s_wins; s_newbest = 1; rec_save(); } s_page = PG_RESULT; return;
    }
    if (won) { static uint16_t split[STEPS]; split[s_wins] = (uint16_t)clampi(s_time / 6, 0, 65535); s_gap = s_rec.split[s_wins] ? (int)split[s_wins] - s_rec.split[s_wins] : 0; s_wins++;
        if (s_wins == STEPS) { uint16_t *b = &s_rec.best[ROSTER[s_me].no]; const uint16_t t = split[STEPS - 1]; if (!*b || t < *b) { *b = t; s_newbest = 1; } if (!s_rec.split[STEPS - 1] || t < s_rec.split[STEPS - 1]) { memcpy(s_rec.split, split, sizeof split); s_newbest = 2; } if (s_newbest) rec_save(); s_page = PG_RESULT; return; } solo_next(); }
    ask(0);      /* lost: the same one again, and the clock goes on from where it was */
}
/* once a step of the rules */
static void solo_step(void) { if (s_solo == SOLO_TIME && g_sim.phase == PH_FIGHT && !g_sim.dark) s_time++; for (int i = 0; i < g_sim.nev; i++) if (g_sim.ev[i].type == EV_THROWN && g_sim.ev[i].who == 1) s_hurt = 1; }

/* Ten lanterns fall one after the other; hand or foot has to meet them in the air. The rules think there is somebody lying two metres and a half ahead, whom nobody sees. */
#define DROPS 10
static struct { Vec3 p; float v; uint8_t on; } s_fall[3]; static uint8_t s_fell, s_broke; static int s_dropt;
static void drop_open(void) { s_solo = SOLO_DROP; s_foe = (uint8_t)(g_fd[1].id >= 0 ? g_fd[1].id : s_foe); s_need = 2; memset(s_fall, 0, sizeof s_fall); s_fell = s_broke = 0; s_dropt = -110; ask(1); }
static void drop_before(void) {
    Ftr *f = &g_sim.f[0], *o = &g_sim.f[1]; act[1].show = 0; go(o, ST_DOWN, C_LAND_BACK, 60); o->t = 5; o->y = 0; o->kx = o->kz = 0; o->hp = FULL_HP(1); o->x = f->x + f->fx * 2400 / 1024 * Q; o->z = f->z + f->fz * 2400 / 1024 * Q; f->meter = 0;      /* no super here */
}
static void drop_step(void) {
    act[1].show = 0; if (s_dropt < 100000) s_dropt++; const Ftr *f = &g_sim.f[0]; const float sc = 1.0f / (Q * 1000), fx = f->fx / 1024.0f, fz = f->fz / 1024.0f; int up = 0;
    if (s_dropt >= 0 && s_fell < DROPS && s_dropt % 115 == 0) for (int i = 0; i < 3; i++) if (!s_fall[i].on) { const float a = .40f + rnf() * 1.8f; Vec3 p = v3(f->x * sc + fx * a, 3.0f, f->z * sc + fz * a); const float r = sqrtf(p.x * p.x + p.z * p.z), most = g_place->R - .5f; if (r > most) { p.x *= most / r; p.z *= most / r; } s_fall[i].p = p; s_fall[i].v = .013f + .0012f * s_fell; s_fall[i].on = 1; s_fell++; break; }
    const Move *m = f->st == ST_ATTACK && f->mv >= 0 ? move_of(0, f->mv) : 0; const bool hot = m && f->t >= m->s - 2 && f->t <= m->s + m->a + 1;
    for (int i = 0; i < 3; i++) if (s_fall[i].on) {
        Vec3 *p = &s_fall[i].p; p->y -= s_fall[i].v; bool hit = false; if (hot) for (int k = 0; k < 4; k++) { static const uint8_t E[4] = { B_HANDL, B_HANDR, B_TOEL, B_TOER }; if (v3_len(v3_sub(act[0].b.at[E[k]], *p)) < .36f) hit = true; }
        if (hit) { s_fall[i].on = 0; s_broke++; thins(*p, v3(0, .4f, 0), 16, .10f, 0xFFF6, 0xFD20); part(P_GLOW, *p, v3(0, 0, 0), 9, .45f, 0xFE8A); wave(*p, .05f, .5f); for (int k = 0; k < 8; k++) part(P_EMBER, *p, ball(.05f), 24 + rnf() * 20, .03f, 0xFD20); s_shake = fmaxf(s_shake, 1.4f); g_sim.frz = 3; sfx(SX_HEAVY, .8f); }
        else if (p->y < .12f) { s_fall[i].on = 0; chips(*p, 6, .05f); dust(*p, 4, .4f); sfx(SX_WALL, .5f); } else up++;
    }
    if (s_fell >= DROPS && !up && s_dropt % 115 > 70) { s_road.things = (uint8_t)(s_road.things + s_broke); solo_save(); s_page = PG_RESULT; s_page_t = 0; }
}
static void drop_draw(uint16_t *fb) {
    static const char *const L[13] = { "....##....", "...#..#...", "..DDDDDD..", ".DoooooD..", ".oYYYYYYo.", "oYWWWWYYYo", "oYWWWWYYYo", "oYWWWYYYYo", "oYYYYYYYYo", ".oYYYYYYo.", "..oYYYYo..", "..DDDDDD..", "...R..R..." };
    for (int i = 0; i < 3; i++) if (s_fall[i].on) { float x, y, z; if (!project(s_fall[i].p, &x, &y, &z)) continue; const float k = cam.f / z * .036f; const int w = (int)(10 * k + .5f), h = (int)(13 * k + .5f), x0 = (int)x - w / 2 + (int)(2 * sinf(s_fall[i].p.y * 5)), y0 = (int)y - h / 2;
        for (int b = 0; b < h; b++) for (int a = 0; a < w; a++) { const char c = L[b * 13 / h][a * 10 / w]; const int px = x0 + a, py = y0 + b; if (c == '.' || px < 0 || py < 0 || px > 127 || py > 127) continue; fb[py * 128 + px] = c == '#' ? RGB(60, 50, 60) : c == 'D' ? RGB(90, 40, 30) : c == 'o' ? RGB(214, 84, 30) : c == 'Y' ? RGB(255, 170, 60) : c == 'W' ? RGB(255, 236, 170) : RGB(190, 40, 40); } }
}
/* words over several lines, broken where they fit; returns how many lines. fb 0: only counted */
static int lines(uint16_t *fb, const char *s, int y, uint16_t c) {
    char l[40]; int n = 0; while (*s) { int k = 0, cut = 0; while (s[k] && k < 39) { l[k] = s[k]; l[k + 1] = 0; if (s[k] == ' ') cut = k; if (text_w(0, l) > 122) break; k++; } if (!s[k]) cut = k; else if (!cut) cut = k; l[cut] = 0; if (fb) mid(fb, 0, l, y + n * 11, c); n++; s += cut; while (*s == ' ') s++; } return n;
}
/* the endings: the bodies of the game, set in a place, with a slow eye */
#define WAY_R 2.3f      /* walkers go round the ring for as long as one looks */
static float end_way(void) { return s_page_t * .011f / WAY_R; }
static Vec3 way_at(float a, float out) { return v3(-cosf(a) * (WAY_R + out), 0, sinf(a) * (WAY_R + out)); }
static void end_pose(int w, int from, int clip, int t, float x, float z, float yaw) {
    const FDef *d = &g_fd[w].d; const Clip *c = from == 0 ? &CLIP[clip] : clip_of(w, from == 1 ? d->idle : from == 2 ? d->win : from == 3 ? d->intro : d->walk); float at = t == 255 ? (float)s_page_t : t; if (!c->loop && at > c->len - 1) at = c->len - 1;
    if (from == 0 && clip == C_STROLL) at = (s_page_t + w * 23) / act[w].b.leg; Pose p; clip_pose(c, at, &act[w].b, &p); for (int k = 0; k < 2; k++) if (p.foot[k].y < 0) p.foot[k].y = 0; Vec3 pos = v3(x, 0, z); if (from == 0 && clip == C_STROLL) { const float a = end_way() + z / WAY_R; pos = way_at(a, x); yaw = a; }
    g_v[w].pos = pos; body_pose(&act[w].b, &p, pos, yaw); body_hang(&act[w].b, true); act[w].show = 1;
}
static void end_layout(void) {
    const Shot *q = &story_of(s_me)->shot[s_shot_]; const float cm = .01f; end_pose(0, q->from, q->clip, q->t, q->x * cm, q->z * cm, q->yaw * DEG); act[1].show = q->who >= 0; if (q->who >= 0) end_pose(1, q->wfrom, q->wclip, q->wt, q->wx * cm, q->wz * cm, q->wyaw * DEG); else g_v[1].pos = v3(0, 0, 3);
    const float k = ease(0, 420, s_page_t), D = q->d * cm * (1.12f - .12f * k), h = q->h * cm, go = q->from == 0 && q->clip == C_STROLL ? end_way() : 0, y = (q->cyaw + 8 * (1 - k)) * DEG + go; const Vec3 at = go > 0 ? way_at(go, 0) : v3(q->tx * cm, 0, q->tz * cm); cam_set(v3(at.x - sinf(y) * D, h, at.z - cosf(y) * D), y, 208, 0); cam.hz = q->feet - h * 208 / D; look_frame(); fx_lights(); arena_layout(); ghost_layout(); g_mirror = g_shadow = true; prep_open();
}
static void end_turn(int n, bool ok) {
    if (++s_wait <= 2) return; if (s_wait == 3) { if (!unpack_go(0)) { s_wait = 2; snd_step(); return; } match(0); g_sim.phase = PH_FIGHT; s_page = PG_END; s_page_t = 0; s_ink = s_inkbase; }
    if (s_wait > 200) s_wait = 200; for (int i = 0; i < n; i++) { g_tick++; s_page_t++; fx_step(); arena_step(); snd_step(); } if (ok && s_page_t > 50) { if (s_shot_ == 0) end_open(1); else if (s_watch >= 0) { s_shot_ = 0; solo_home(); return; } else { s_page = PG_RESULT; s_page_t = 0; s_shot_ = 9; } if (s_page == PG_END) return; } end_layout();
}
/* the page between two fights */
static void road_turn(const MoteInput *in) {
    const bool ok = mote_just_pressed(in, MOTE_BTN_A), back = mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU); s_page_t++; s_blink++; snd_step(); if (back) { sfx(SX_BACK, .8f); solo_home(); return; }
    if (ok) { sfx(SX_OK, .8f); if (s_talk) { s_talk = false; s_page_t = 0; return; } ask(0); if (s_page == PG_FIGHT) layout(0); return; } pick_step();
}
static void face14(uint16_t *fb, int no, int x0, int y0, int dark) { for (int y = 0; y < 14; y++) for (int x = 0; x < 14; x++) { const int k = FACE_[no][32 + y * 7 + (x >> 1)] >> ((x & 1) << 2) & 15; const uint16_t c = (uint16_t)(FACE_[no][k * 2] | FACE_[no][k * 2 + 1] << 8); fb[(y0 + y) * 128 + x0 + x] = dark ? (uint16_t)(c >> 1 & 0x7BEF) : c; } }
static void road_page(uint16_t *fb) {
    char t[40]; torn(fb, MINE[ROSTER[s_me].style], MINE[ROSTER[s_foe].style], 88, 22); pick_busts(fb); shade(fb, 0, 78, 128, 50); word(fb, 2, ROSTER[s_me].name, 3, 62, WHITE); word(fb, 2, ROSTER[s_foe].name, 125 - text_w(2, ROSTER[s_foe].name), 62, WHITE);
    if (s_talk) { const Story *a = story_of(s_me), *b = story_of(s_foe); const bool last = s_road.step == 7; const char *q = last ? a ? a->door : "Open." : a ? a->rivals : "Again."; const char *z = last ? ROSTER[s_foe].no == NO_VOSS ? "Everybody who comes here wants something." : "Nobody has come this far for a long time." : b && b->rival == ROSTER[s_me].no ? b->rivals : "Come, then.";
        const int n = lines(0, q, 0, 0); lines(fb, q, 80, RGB(255, 236, 190)); if (s_page_t > 45) lines(fb, z, 82 + n * 11, WHITE); return; }
    for (int i = 0; i < STEPS; i++) {
        int foe, wear, place, night; road_at(s_me, s_road.seed[0] | s_road.seed[1] << 8, i, &foe, &wear, &place, &night); const int x = i * 16 + 1; if (i <= s_road.step) face14(fb, ROSTER[foe].no & 15, x, 92, i < s_road.step); else { box(fb, x, 92, 14, 14, RGB(20, 18, 28)); word(fb, 0, "?", x + 4, 93, RGB(90, 86, 104)); }
        if (i < s_road.step) star(fb, x + 9, 101, RGB(255, 214, 90)); if (i == s_road.step && (s_blink >> 4 & 3)) { box(fb, x - 1, 91, 16, 1, WHITE); box(fb, x - 1, 106, 16, 1, WHITE); box(fb, x - 1, 91, 1, 16, WHITE); box(fb, x + 14, 91, 1, 16, WHITE); }
    }
    put(t, sizeof t, "Fight %d of %d", s_road.step + 1, STEPS); word(fb, 0, t, 3, 79, WHITE); if (s_road.tries) { put(t, sizeof t, s_road.tries == 1 ? "%d loss" : "%d losses", s_road.tries); word(fb, 0, t, 125 - text_w(0, t), 79, RGB(190, 190, 205)); }
    word(fb, 0, PLACES[s_placeno]->name, 3, 110, RGB(255, 236, 190)); word(fb, 0, "A", 119, 110, WHITE);
}
/* the menu */
enum { SR_ON, SR_ROAD, SR_ONE, SR_SURV, SR_TIME, SR_ENDS, SR_HELP, SR_N };
static int solo_rows(uint8_t *r) { int n = 0; bool ends = false; for (int i = 0; i < FIGHTERS; i++) ends |= s_rec.mark[ROSTER[i].no] && story_of(i); for (int i = 0; i < SR_N; i++) if (!(i == SR_ON && !s_road.magic) && !(i == SR_ENDS && !ends)) r[n++] = (uint8_t)i; return n; }
static void solo_menu(int by, bool ok, bool back, int side) {
    uint8_t r[SR_N]; const int n = solo_rows(r); s_row = (uint8_t)((s_row + n + by) % n); if (back) { s_page = PG_TITLE; s_row = 0; return; } const int at = r[s_row]; if (at == SR_HELP && (ok || side)) { s_rec.gentle ^= 1; rec_save(); return; } if (!ok) return;
    if (at == SR_ON) solo_goon(); else if (at == SR_ONE) pick_open(0); else if (at == SR_ENDS) { s_page = PG_ENDS; s_row = 0; } else pick_open(4 + (at == SR_ROAD ? SOLO_ROAD : at == SR_SURV ? SOLO_SURVIVAL : SOLO_TIME));
}
static void solo_page(uint16_t *fb) {
    uint8_t r[SR_N]; const int n = solo_rows(r), top = 127 - n * 12; shade(fb, 0, 0, 128, 21); mid(fb, 1, "SINGLE PLAYER", 5, WHITE); shade(fb, 0, top - 1, 128, 129 - top); static const char *const L[SR_N] = { "Go on", "The Night Road", "One fight", "Survival", "Time attack", "Endings", "Easier after a loss" }; char t[16]; put(t, sizeof t, "fight %d", s_road.step + 1);
    for (int i = 0; i < n; i++) row(fb, i, top + i * 12, L[r[i]], r[i] == SR_ON ? t : r[i] == SR_ROAD && s_road.magic ? "new" : r[i] == SR_HELP ? s_rec.gentle ? "On" : "Off" : 0);
}
static int ends_list(uint8_t *l) { int n = 0; for (int i = 0; i < FIGHTERS; i++) if (s_rec.mark[ROSTER[i].no] && story_of(i)) l[n++] = (uint8_t)i; return n; }
static void clock_text(char *t, int n, int tenths) { put(t, n, "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10); }
/* right half of the page for choosing, when nobody is chosen for the other side */
static void solo_side(uint16_t *fb, int kind) {
    const int no = ROSTER[s_me].no; char t[24]; const uint16_t c = RGB(255, 236, 190); if (kind == SOLO_ROAD) { word(fb, 1, "The Night", 66, 8, WHITE); word(fb, 1, "Road", 94, 22, WHITE); word(fb, 0, "eight fights", 70, 40, c); if (s_rec.mark[no]) word(fb, 0, s_rec.mark[no] & 2 ? "done: Master" : "done", s_rec.mark[no] & 2 ? 66 : 100, 52, RGB(255, 214, 90)); return; }
    word(fb, 1, kind == SOLO_TIME ? "Time" : "Survival", kind == SOLO_TIME ? 94 : 74, 8, WHITE); if (kind == SOLO_TIME) word(fb, 1, "attack", 86, 22, WHITE); if (kind == SOLO_SURVIVAL) { word(fb, 0, "one bar of", 76, 26, c); word(fb, 0, "health", 94, 37, c); put(t, sizeof t, "best %d", s_rec.most[no]); if (!s_rec.most[no]) return; } else { if (!s_rec.best[no]) return; clock_text(t, sizeof t, s_rec.best[no]); }
    word(fb, 0, t, 125 - text_w(0, t), 52, RGB(255, 214, 90));
}
static void solo_result(uint16_t *fb) {
    char t[32], u[16]; const uint16_t gold = RGB(255, 214, 90), dim = RGB(190, 190, 205);
    if (s_shot_ == 9) { const int k = s_newbest ? 13 : 0; shade(fb, 0, 34, 128, 58 + k); if (k) mid(fb, 0, "New: outfit 3, with LB", 79, RGB(150, 240, 255)); mid(fb, 1, "The Night Road", 37, WHITE); put(t, sizeof t, "%s has gone it all", ROSTER[s_me].name); mid(fb, 0, t, 53, gold); put(t, sizeof t, "Losses %d   Lanterns %d", s_road.tries, s_road.things); mid(fb, 0, t, 65, WHITE); mid(fb, 0, "A  title page", 79 + k, dim); return; }
    shade(fb, 0, 78, 128, 50);
    if (s_solo == SOLO_DROP) { put(t, sizeof t, "%d of %d", s_broke, DROPS); mid(fb, 2, t, 82, gold); mid(fb, 0, s_broke == DROPS ? "Every one of them!" : "lanterns broken", 100, WHITE); mid(fb, 0, "A  go on", 114, dim); return; }
    if (s_solo == SOLO_ROAD) { put(t, sizeof t, "%d", s_count); mid(fb, 2, t, 80, gold); mid(fb, 0, "A  try again", 101, WHITE); mid(fb, 0, "B  stop here", 114, dim); return; }
    if (s_solo == SOLO_SURVIVAL) put(t, sizeof t, s_wins == 1 ? "%d win" : "%d wins", s_wins); else clock_text(t, sizeof t, s_time / 6); mid(fb, 2, t, 81, gold);
    if (s_newbest) put(t, sizeof t, s_newbest == 2 ? "The best of all" : "A new best"); else { if (s_solo == SOLO_SURVIVAL) put(u, sizeof u, "%d", s_rec.most[ROSTER[s_me].no]); else clock_text(u, sizeof u, s_rec.best[ROSTER[s_me].no]); put(t, sizeof t, "best %s", u); } mid(fb, 0, t, 101, WHITE); mid(fb, 0, "A  again    B  title page", 114, dim);
}
static void solo_result_turn(int n, bool ok, bool back) {
    s_page_t += n; if (s_shot_ == 9) { if (ok || back) { s_shot_ = 0; solo_home(); } return; }
    if (s_solo == SOLO_DROP) { if ((ok || back) && s_page_t > 20) { s_solo = SOLO_ROAD; road_open(); } return; }
    if (s_solo == SOLO_ROAD) { if (s_page_t >= 60) { s_page_t = 0; if (s_count) s_count--; else { solo_home(); return; } } if (ok) { if (s_second) { solo_next(); } ask(0); } else if (back) solo_home(); return; }
    if (ok) { const int k = s_solo; solo_leave(); solo_new(k); } else if (back) solo_home();
}
static void ends_turn(int by, bool ok, bool back) { uint8_t l[FIGHTERS]; const int n = ends_list(l); s_row = (uint8_t)((s_row + n + by) % n); if (back) { s_page = PG_SOLO; s_row = 0; } else if (ok) { const int i = l[s_row]; solo_keep(); s_watch = (int8_t)s_me; s_me = (uint8_t)i; s_dme = 0; end_open(0); } }
static void ends_page(uint16_t *fb) { uint8_t l[FIGHTERS]; const int n = ends_list(l), from = s_row > 6 ? s_row - 6 : 0; shade(fb, 0, 0, 128, 128); mid(fb, 1, "ENDINGS", 5, WHITE); for (int i = from; i < n && i < from + 7; i++) row(fb, i, 30 + (i - from) * 12, ROSTER[l[i]].name, s_rec.mark[ROSTER[l[i]].no] & 2 ? "Master" : 0); }
static void end_page(uint16_t *fb) { if (s_wait < 3) { memset(fb, 0, 128 * 128 * 2); return; } const char *t = story_of(s_me)->shot[s_shot_].say; const int n = lines(0, t, 0, 0); shade(fb, 0, 128 - n * 11 - 5, 128, n * 11 + 5); if (s_page_t > 25) lines(fb, t, 126 - n * 11, WHITE); if (s_page_t < 24) for (int i = 0; i < 128 * 128; i++) { const uint32_t c = fb[i]; const int k = s_page_t; fb[i] = (uint16_t)(((c >> 11) * k / 24) << 11 | ((c >> 5 & 63) * k / 24) << 5 | (c & 31) * k / 24); } }
static void solo_versus(uint16_t *fb) {
    char t[32], u[16]; if (s_solo == SOLO_SURVIVAL) put(t, sizeof t, s_wins == 1 ? "%d win" : "%d wins", s_wins); else if (s_solo == SOLO_TIME) { clock_text(u, sizeof u, s_time / 6); put(t, sizeof t, "%d of %d   %s", s_wins + 1, STEPS, u); } else if (s_second) put(t, sizeof t, "He gets up once more"); else return;
    mid(fb, 0, t, 106, WHITE); if (s_solo == SOLO_TIME && s_gap) { const int g = s_gap < 0 ? -s_gap : s_gap; put(t, sizeof t, "%d.%d s %s", (int)(g / 10), (int)(g % 10), s_gap < 0 ? "ahead of the best" : "behind the best"); mid(fb, 0, t, 116, s_gap < 0 ? RGB(140, 240, 150) : RGB(255, 170, 130)); }
}
/* small things over a fight */
static void solo_over(uint16_t *fb) {
    char t[24]; if (s_solo == SOLO_DROP) { drop_draw(fb); shade(fb, 0, 0, 128, 14); put(t, sizeof t, "%d", s_broke); word(fb, 0, "Lanterns", 3, 2, WHITE); word(fb, 0, t, 60, 2, RGB(255, 214, 90)); put(t, sizeof t, "%d left", DROPS - s_fell); word(fb, 0, t, 125 - text_w(0, t), 2, RGB(190, 190, 205)); if (s_dropt < 0) mid(fb, 0, "Hit them as they fall", 40, WHITE); return; }
    if (s_solo == SOLO_TIME) { clock_text(t, sizeof t, s_time / 6); mid(fb, 0, t, 14, WHITE); } if (s_solo == SOLO_SURVIVAL) { put(t, sizeof t, s_wins == 1 ? "%d win" : "%d wins", s_wins); mid(fb, 0, t, 14, WHITE); }
}
