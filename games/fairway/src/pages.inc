/* What the right trigger opens while aiming: pages about this shot, one after the other. And the pause menu, the same one everywhere, with the page about the course. */
static __typeof__(s_view) s_v0; static int s_z0, s_lk0, s_info0; static float s_vx0, s_vy0, s_t0;      /* what was on the screen before */
static int16_t s_far[PUTTER]; static int s_nfar;      /* where each club would land, one more every frame */
/* ---- my last shot, as it flew. A place every 8 steps of the ball (15 a second); when there is no more room every second one goes */
#define NFILM 144
static struct { int16_t p[NFILM][3]; uint8_t n, every, wait, land, hole, in, lie; float x, y; Shot s; } FILM;
static void film_start(void) { if (s_who || s_mate) return; FILM.n = FILM.wait = FILM.land = FILM.in = 0; FILM.every = 8; FILM.hole = (uint8_t)(s_sv.hole + 1); FILM.x = s_x; FILM.y = s_y; FILM.s = s_s; FILM.lie = (uint8_t)s_lie; }
static void film_put(void) { if (FILM.n >= NFILM) { FILM.n = NFILM / 2; FILM.every = (uint8_t)(FILM.every * 2); FILM.land /= 2; for (int i = 0; i < NFILM / 2; i++) memcpy(FILM.p[i], FILM.p[i * 2 + 1], sizeof FILM.p[0]); } const float z = s_b.z - height(s_b.x, s_b.y, 0, 0); int16_t *q = FILM.p[FILM.n++]; q[0] = (int16_t)(s_b.x * 32); q[1] = (int16_t)(s_b.y * 32); q[2] = (int16_t)(z > 0 ? z * 32 : 0); FILM.wait = 0; }
static void film_step(void) { if (s_who || s_mate) return; if (s_b.bounced && !FILM.land) FILM.land = (uint8_t)(FILM.n + 1); if (++FILM.wait >= FILM.every) film_put(); }
static void film_end(void) { if (s_who || s_mate) return; FILM.in = s_b.st == B_IN; film_put(); }
static void film_none(void) { FILM.n = 0; }
static int film_on(void) { return FILM.n && FILM.hole == s_sv.hole + 1; }
static void film_at(float f, float *x, float *y, float *z) { float v[2][3]; const int i = (int)f; for (int k = 0; k < 2; k++) { const int j = i + k > FILM.n ? FILM.n : i + k; if (!j) { v[k][0] = FILM.x; v[k][1] = FILM.y; v[k][2] = 0; } else for (int c = 0; c < 3; c++) v[k][c] = FILM.p[j - 1][c] / 32.0f; } f -= i; if (hypotf(v[1][0] - v[0][0], v[1][1] - v[0][1]) > 25) f = 0;      /* through a portal: not a line across the course */
    *x = v[0][0] + (v[1][0] - v[0][0]) * f; *y = v[0][1] + (v[1][1] - v[0][1]) * f; *z = v[0][2] + (v[1][2] - v[0][2]) * f; }
#define FILMLEAD .6f
static float film_now(void) { const float f = (s_t - FILMLEAD) / (STEP * FILM.every); return f < 0 ? 0 : f > FILM.n ? FILM.n : f; }
/* ---- the scores of the holes of a match, kept beside the run or the event so that older ones can still be read */
static struct { uint32_t key; uint8_t me[18], they[18]; int8_t won[18]; } MC;
static const char *mc_name(void) { static char t[4] = "mc0"; t[2] = (char)('0' + (s_cm ? ev_slot() : 4)); return t; }
static void mc_load(void) { const uint8_t h = R.hole; R.hole = 0; const uint32_t k = hold_key(); R.hole = h; if (MC.key == k) return; if (mote->kv_load(mc_name(), &MC, sizeof MC) != (int)sizeof MC || MC.key != k) { memset(&MC, 0, sizeof MC); MC.key = k; } }
static void mc_hole(int won) { if (R.hole > 17) return; mc_load(); for (int i = 0; i < 2; i++) { int s = s_sd[i].done ? s_sd[i].st : 99; if (s_pm[i] < s) s = s_pm[i]; (i ? MC.they : MC.me)[R.hole] = (uint8_t)(s < 99 ? s : 0); } MC.won[R.hole] = (int8_t)(1 + won); mote->kv_save(mc_name(), &MC, sizeof MC); }
/* ---- the pages of the right trigger */
static int cards_left(void) { if (!s_tour || s_cm) return 0; int n = 0; for (int i = 0; i < NITEM; i++) n += ITEM[i].type <= TB_HOLE && R.have[i] & READY; return n; }
static int pg_ok(int p) { switch (p) { case PG_CARDS: return cards_left(); case PG_CLUBS: return s_lie != GREEN; case PG_GREEN: return !(s_tour && have(I_BLIND)); case PG_MATCH: return s_tour ? R.game == G_MATCH : !s_prac; case PG_REPLAY: return film_on(); case PG_STATS: return st_hole_on(); } return 1; }
static void pg_view(void) { s_view = s_v0; s_z = s_z0; s_lk = s_lk0; s_vx = s_vx0; s_vy = s_vy0; }
static void pg_go(int p) {
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) fprintf(stderr, "PAGE %d from %d at %.2f me %d foe %d\n", p, s_info0, s_time, s_sd[0].st, s_sd[1].st);
#endif
    pg_view(); s_pg = p; s_t = 0; s_nfar = 0; if (p == PG_CARDS) { s_state = ST_AIM; bag(0); return; } s_state = ST_INFO; if (p == PG_HOLE) side_view(62); if (p == PG_CLUBS) s_kc = s_s.club; if (p == PG_GREEN) { s_view.v = V_NEAR; view_goal(s_pinx, s_piny); view_snap(); } if (p == PG_MATCH) { s_cardlast = 0; if (s_tour) mc_load(); } if (p == PG_REPLAY) { s_z = 0; s_view.v = V_WHOLE; } }
static void pg_turn(int d) { int p = s_pg; do p = (p + d + NPG) % NPG; while (!pg_ok(p)); sfx(S_TICK, 1); pg_go(p); }
static void pg_open(int p) { s_v0 = s_view; s_z0 = s_z; s_lk0 = s_lk; s_vx0 = s_vx; s_vy0 = s_vy; s_t0 = s_t; s_info0 = s_state; s_golf = s_info0 == ST_AIM ? 0 : s_golf; while (!pg_ok(p)) p++; sfx(S_TICK, 1); pg_go(p); }
static void pg_close(void) { pg_view(); s_state = s_info0; s_t = s_info0 == ST_AIM ? 0 : s_t0; sfx(S_TICK, 1); }
static void club_far(void) { if (s_nfar >= PUTTER) return; const int c = s_nfar++; if (!(s_bag >> c & 1)) { s_far[c] = 0; return; } Shot s = { .club = (uint8_t)c, .power = 1, .aim = atan2f(s_pinx - s_x, s_y - s_piny) }; Ball b; strike(&b, s_x, s_y, &s, s_lie, s_wind); b.ghost = 1; int n = 0; while (b.st == B_FLY && !b.bounced && n++ < 1500) ball_step(&b); s_far[c] = (int16_t)(hypotf(b.x - s_x, b.y - s_y) + .5f); }
static int club_best(void) { int k = club_top(s_tee); for (int c = k; c < PUTTER; c++) if (s_bag >> c & 1) if (s_far[c] >= s_pdist * .97f - 2 || (s_far[c] > s_far[k] && s_far[k] < s_pdist)) k = c; return k; }      /* the shortest one that gets there, or else the longest */
static void info_menus(float dt) {
    (void)dt; const int dx = again(MOTE_BTN_RIGHT) - again(MOTE_BTN_LEFT), d = hit(MOTE_BTN_RB) - hit(MOTE_BTN_LB) + (s_pg == PG_CLUBS ? 0 : dx); if (d && s_info0 == ST_AIM) { pg_turn(d < 0 ? -1 : 1); return; }
    if (s_pg == PG_CLUBS) { kit_move(0, dx, again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP)); if (hit(MOTE_BTN_A) && s_info0 == ST_AIM) { if (!club_ok(s_kc)) return; pg_close(); if (s_s.club != s_kc) use_club(s_kc); return; } }
    if (hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU) || (hit(MOTE_BTN_A) && s_pg != PG_REPLAY)) { pg_close(); return; } if (s_pg == PG_CLUBS) club_far(); if (s_pg != PG_REPLAY) return; if (hit(MOTE_BTN_A)) { s_t = 0; s_view.v = V_WHOLE; }
    if (s_t >= FILMLEAD && s_t - dt < FILMLEAD) shot_sound(FILM.s.club, FILM.s.power, 1, FILM.lie); const float f = film_now(), end = FILMLEAD + FILM.n * STEP * FILM.every; if (FILM.in && s_t >= end && s_t - dt < end) sfx(S_CUP, 1);
    float x, y, z; film_at(f, &x, &y, &z); const int v = near_ok(x, y) && near_ok(s_pinx, s_piny) && (near_ok(FILM.x, FILM.y) || (FILM.land && f >= FILM.land)) ? V_NEAR : V_MAIN, was = s_view.v; s_view.v = (uint8_t)v; view_goal(x, y); if (was != v) view_snap(); }
/* ---- the course, with all its holes to look through. Another hole has to be painted for it, so the one being played is put away first and painted again afterwards */
static struct { float x, y; int tee; Wind wind; uint8_t pin, other; } AWAY;
static void course_back(void) { s_x = AWAY.x; s_y = AWAY.y; s_tee = AWAY.tee; next_shot(); view_snap(); }
static void match_back(void) { hole_on(); if (s_state == ST_AIM) s_wind = AWAY.wind; }
static void course_open(void) { AWAY.x = s_x; AWAY.y = s_y; AWAY.tee = s_tee; AWAY.wind = s_wind; AWAY.pin = (uint8_t)s_pin; AWAY.other = 0; if (s_tour) turn_save(); s_v0 = s_view; s_lk0 = s_lk; s_z0 = s_z; s_vx0 = s_vx; s_vy0 = s_vy; s_hole = s_drawn = s_sv.hole; s_state = ST_CINFO; s_t = 0; }
static void course_menus(float dt) {
    const int d = again(MOTE_BTN_RIGHT) - again(MOTE_BTN_LEFT) + again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP) + hit(MOTE_BTN_RB) - hit(MOTE_BTN_LB), f = CRS->first; if (d) { show(f + (s_hole - f + (d < 0 ? 17 : 1)) % 18); sfx(S_TICK, 1); }
    if (hit(MOTE_BTN_B) || hit(MOTE_BTN_A) || hit(MOTE_BTN_MENU)) { sfx(S_TICK, 1); if (!AWAY.other) { pg_view(); s_state = ST_PAUSE; return; } if (s_tour) magic_off(); s_nexth = s_sv.hole; load_begin(s_nexth); s_wind = AWAY.wind; s_pin = AWAY.pin; s_then = s_tour ? match_back : course_back; s_state = ST_LOAD; return; }
    s_rest += dt; if (s_drawn != s_hole && s_rest > .16f && !s_ld.on) { AWAY.other = 1; load_begin(s_hole); s_then = show_on; } side_view(62); }
/* ---- the pause menu */
enum { P_ON, P_CARD, P_CUP, P_THINGS, P_COURSE, P_FAVE, P_LIGHT, P_LOOK, P_SHOTS, P_MUSIC, P_AROUND, P_HELP, P_BOARD, P_AGAIN, P_LEAVE, P_GIVE, NPAUSE };
static int p_ok(int i) { switch (i) { case P_CARD: return s_tour ? R.game == G_MATCH : !s_prac; case P_CUP: return s_cm && cm_cup(); case P_FAVE: return s_sv.course == 2; case P_THINGS: return s_tour && !s_cm; case P_LIGHT: case P_LOOK: return !s_tour || s_cm; case P_BOARD: return s_ev; case P_AGAIN: return !s_tour && !s_ev; case P_GIVE: return s_tour; } return 1; }
static void pause_menus(void) {
    const int a = hit(MOTE_BTN_A), dy = again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP), dx = again(MOTE_BTN_RIGHT) - again(MOTE_BTN_LEFT); if (dy) { do s_sel = (s_sel + dy + NPAUSE) % NPAUSE; while (!p_ok(s_sel)); sfx(S_TICK, 1); }
    if (dx || a) switch (s_sel) { case P_LIGHT: set_light(dx ? dx : 1); return; case P_LOOK: s_style = (s_style + (dx ? dx : 1) + NSTYLE) % NSTYLE; shades(); hole_paint(); find_bursts(); relief_all(); return; case P_MUSIC: music_turn(dx < 0 ? -1 : 1); sfx(S_TICK, 1); return; case P_AROUND: around_turn(dx < 0 ? -1 : 1); sfx(S_TICK, 1); return; case P_SHOTS: s_set ^= 1; s_sv.shots = s_set ? OLDSET : 0; shot_sound(s_s.club, 1, 1, s_lie); return; }
    if (hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU)) { s_state = ST_AIM; s_t = 0; return; } if (!a) return; s_t = 0;
    switch (s_sel) { case P_ON: s_state = ST_AIM; break; case P_CARD: if (s_tour) pg_open(PG_MATCH); else { s_state = ST_CARD; s_back = ST_PAUSE; s_cardlast = 0; } break; case P_CUP: cup_page(2); break; case P_THINGS: bag(1); break; case P_COURSE: course_open(); break; case P_FAVE: fv_flip(); break; case P_HELP: s_state = ST_HELP; s_back = ST_PAUSE; s_page = s_tour && !s_cm ? NHELP - 1 : 0; break;
    case P_BOARD: board(); s_state = ST_BOARD; s_bk = 1; break; case P_AGAIN: if (s_prac) start_hole(s_sv.hole); else new_round(); break;
    case P_LEAVE: if (!s_tour) leave(); else { rsave(); if (s_cm) cm_end(); else tour_end(); } break;
    case P_GIVE: if (s_cm) { if (R.game == G_MATCH) { R.up = -1; cm_over(-1); } else { s_gbest = R.game == G_PIN ? 9999 : 0; cm_over(0); } } else { R.on = R.stage = 0; if (R.world > R.best) R.best = R.world; s_won = 0; rsave(); s_state = ST_TOVER; } } }
