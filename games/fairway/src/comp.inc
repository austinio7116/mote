/* Tournaments: a career of seasons on three tours, single events, and the team cup. Rounds by strokes are ordinary rounds (s_ev) kept apart from the player's own; matches and games of skill are played by tour.inc without its magic (s_cm).
 * The other golfers are made up and always the same: each has a name, a face and a skill that never changes. What they score is worked out from numbers, not played, so a whole field costs nothing; only an opponent in a match really plays. */
enum { EV_STROKE, EV_KNOCK, EV_PIN, EV_LONG, EV_PUTTS, EV_BOARDS, NSINGLE, EV_CUP = NSINGLE, EV_GAME };      /* EV_GAME: a friendly game against one golfer */
enum { RU_STROKE, RU_MATCH, RU_SKINS, NRULE };      /* its rules, in Event.name; Event.major: skins carried over; Event.team: from the front tees */
enum { L_CAREER, L_SINGLE, L_CUP, L_GAME };      /* four events can be on at the same time */
#define FIELD 32      /* number 31 is the player */
#define ME 31
typedef struct { uint32_t seed; float x, y; int16_t before, res[2]; uint16_t made; uint8_t on, type, level, course, holes, golfer, name, major, round, rounds, hole, st, tee, off, foe, mhole, team; int8_t up, card[18]; uint8_t knob[NKNOB]; } Event;      /* holes: 0 the front nine, 1 the back nine, 2 all; in matches how many threes; off: a play-off is on; res: not used any more; card: in a cup the results of the player's five matches, then how many holes were left in each */
static struct { uint32_t magic, seed, money; Event e[3]; uint16_t pts[FIELD]; uint8_t on, tour, season, stop, golfer, full, picked, team, lastpos, wins, majors, titles, cups, set[6], look; Event g; uint8_t game[5], vers, courses, wide; } C;      /* the career; wide: 1 begun when there were 16 lands to choose from, 2 on the full-length courses; set: how the page of single events and of the cup was left; g: the friendly game; game: its rules, holes, level (0 nobody) and golfer, and the tees for the next round (a round that is on keeps the ones it began with) */
#define TEES C.game[4]
static Event *ev_at(int li) { return li == L_GAME ? &C.g : &C.e[li]; }
static int friendly(int rule) { return s_cm && C.g.type == EV_GAME && s_gamenow && C.g.name == rule; }
#define CMAGIC 0x46574332u
static int s_li; static Event *L_ = &C.e[0]; static __typeof__(R) s_rkeep;       /* the event that is on; a match or game of it; a round of it; what the board shows; the partners' scores on this hole */
static struct { uint8_t g, pos, tied; int16_t to; } s_bd[FIELD]; static int s_nbd, s_mypos, s_mytie, s_prize; static uint32_t s_won_m; static uint8_t s_won_p, s_sure;
static void csave(void) { C.magic = CMAGIC; mote->save(2, &C, sizeof C); }
static const char *const LEVEL[4] = { "CLUB", "NATIONAL", "WORLD", "LEGENDS" }, *const TOURN[3] = { "CLUB TOUR", "NATIONAL TOUR", "WORLD TOUR" }, *const SINGLE[NSINGLE] = { "TOURNAMENT", "KNOCKOUT", "NEAREST THE PIN", "LONG DRIVE", "PUTTING", "TARGETS" };
/* ---- the calendar: course 0 is a made-up one with that land */
static const struct { const char *name; uint8_t course, land, major; } STOP[] = { { "SPRING MEDAL", 0, 0, 0 }, { "MIDSUMMER PLATE", 0, 2, 0 }, { "SEASIDE TROPHY", 0, 1, 0 }, { "HARVEST CUP", 0, 7, 0 }, { "CLUB CHAMPIONSHIP", 6, 0, 1 },
    { "DESERT OPEN", 0, 4, 0 }, { "COASTAL CLASSIC", 9, 0, 0 }, { "LAKELAND OPEN", 0, 3, 0 }, { "LINKS TROPHY", 6, 0, 0 }, { "PINEWOOD OPEN", 0, 6, 0 }, { "NATIONAL FINAL", 8, 0, 1 },
    { "MOUNTAIN OPEN", 0, 6, 0 }, { "ISLAND GREEN OPEN", 4, 0, 0 }, { "THE AZALEA", 3, 0, 1 }, { "LONE TREE OPEN", 8, 0, 0 }, { "THE CLIFFTOP", 1, 0, 1 }, { "THE OLD LINKS", 6, 0, 1 }, { "GOLDEN COAST OPEN", 7, 0, 0 }, { "THE OCEAN FINAL", 9, 0, 1 },
    { "ALPINE CUP", 0, 6, 0 }, { "HILLSIDE MEDAL", 0, 3, 0 }, { "CLIFFTOP CLASSIC", 0, 8, 0 } };      /* the order they are played in is STOPS */
/* a career on real courses, or on made-up ones: each tour has its seven, which come back season after season; 0: a career begun before there was a choice */
enum { CO_MIXED, CO_REAL, CO_MADE }; static const uint8_t STOPREAL[22] = { 8, 4, 7, 1, 6, 3, 9, 1, 6, 4, 8, 7, 4, 3, 8, 1, 6, 7, 9, 3, 9, 7 };
static const char *const STOPN2[22] = { "SPRING MEDAL", "MIDSUMMER PLATE", "AUTUMN TROPHY", "HARVEST CUP", "CLUB CHAMPIONSHIP", "NEW YEAR OPEN", "SPRING CLASSIC", "NATIONAL PLATE", "SUMMER TROPHY", "AUTUMN OPEN", "NATIONAL FINAL", "WORLD OPEN", "CHAMPIONS TROPHY", "THE FIRST MAJOR", "MIDSUMMER OPEN", "THE SECOND MAJOR", "THE THIRD MAJOR", "HARVEST OPEN", "THE WORLD FINAL", "MAY CUP", "AUGUST MEDAL", "SOLSTICE CUP" };
static const char *stop_name(int k) { return C.courses == CO_MADE || (C.courses && !STOP[k].course) ? STOPN2[k] : STOP[k].name; } static int stop_course(int k) { return C.courses == CO_REAL ? STOPREAL[k] : C.courses ? 0 : STOP[k].course; }
static const uint8_t STOPS[3][8] = { { 0, 19, 1, 20, 2, 3, 4 }, { 5, 6, 7, 21, 8, 9, 10 }, { 11, 12, 13, 14, 15, 16, 17, 18 } }; static int nstop(void) { return C.tour == 2 ? 8 : 7; }
static void stop_renew(void) {      /* a season begun when the club tour had five events and the national tour six: go on from the same event */
    if (C.vers > 2 || !C.on || C.tour > 1) return; const int n = C.tour ? 6 : 5, was = C.tour * 5 + C.stop; if (C.stop >= n) { C.stop = 7; return; } for (int i = 0; i < 7; i++) if (STOPS[C.tour][i] == was) { C.stop = (uint8_t)i; return; } }
/* ---- the others */
static uint32_t who(int lv, int g) { return mixup(424242u + (uint32_t)lv * 977 + (uint32_t)g * 31337u); }
static uint16_t face_of(int lv, int g) { return (uint16_t)(100 + who(lv, g) % 60000); }
static char *name_of(char *p, int lv, int g) { if (g == ME) return add(p, "YOU"); *p++ = (char)('A' + (who(lv, g) >> 16) % 23); *p++ = '.'; *p++ = ' '; return add(p, LAST[(g * 5 + lv * 11) & 31]); }
static float skill_of(int lv, int g) { static const float M[4] = { 5.5f, 2, -1, -4 }; return M[lv] + (g - 15) * .3f; }      /* strokes over par in eighteen holes: number 0 is the best */
static int far_from(void) { return L_->holes == 2 ? 18 : 9; }
static int first_of(int round) { return COURSE[L_->course].first + (L_->holes == 2 ? 0 : (L_->holes ^ round) & 1 ? 9 : 0); }      /* a second round of nine is the other nine */
static int ai_hole(int g, int round, int i, int par) {      /* what number g takes for a hole */
    const uint32_t h = mixup(L_->seed + (uint32_t)g * 7919u + (uint32_t)round * 65537u + (uint32_t)i * 104729u), f = mixup(L_->seed ^ (uint32_t)(g * 40503)); const float e = (skill_of(L_->level, g) + ((f & 255) / 255.f - .5f) * 3) / 18, u = (h >> 8 & 0xFFFF) / 65536.f; const float eagle = par == 5 ? .02f + (e < 0 ? -e * .1f : 0) : .003f, bird = CL((par == 5 ? .26f : par == 3 ? .12f : .16f) - .42f * e, .02f, .6f), bog = CL((par == 5 ? .13f : .19f) + .5f * e, .03f, .5f), dbl = CL(.02f + .09f * e, .003f, .2f);
    return u < eagle ? par - 2 : u < eagle + bird ? par - 1 : u > 1 - dbl ? par + 2 : u > 1 - dbl - bog ? par + 1 : par; }
static int ai_to(int g, int round, int n) { int t = 0; for (int r = 0; r <= round; r++) { const int f = first_of(r), m = r < round ? far_from() : n; for (int i = 0; i < m; i++) t += ai_hole(g, r, i, hole_par(f + i)) - hole_par(f + i); } return t; }
static void rank(int up) {      /* sorts the board; up: more is better. Ties share a place */
    for (int i = 1; i < s_nbd; i++) for (int k = i; k > 0 && (up ? s_bd[k].to > s_bd[k - 1].to : s_bd[k].to < s_bd[k - 1].to || (s_bd[k].to == s_bd[k - 1].to && s_bd[k].g == ME)); k--) { const __typeof__(s_bd[0]) q = s_bd[k]; s_bd[k] = s_bd[k - 1]; s_bd[k - 1] = q; }
    for (int i = 0; i < s_nbd; i++) { s_bd[i].pos = (uint8_t)(i && s_bd[i].to == s_bd[i - 1].to ? s_bd[i - 1].pos : i + 1); s_bd[i].tied = (i && s_bd[i].to == s_bd[i - 1].to) || (i < s_nbd - 1 && s_bd[i].to == s_bd[i + 1].to); if (s_bd[i].g == ME) { s_mypos = s_bd[i].pos; s_mytie = s_bd[i].tied; } } }
static int round_to(int *n) { int t = 0; *n = 0; for (int i = 0; i < far_from(); i++) if (L_->card[i]) { t += L_->card[i] - hole_par(first_of(L_->round) + i); ++*n; } return t; }
static void board(void) { int n; const int t = L_->before + round_to(&n); s_nbd = FIELD; for (int g = 0; g < FIELD; g++) { s_bd[g].g = (uint8_t)g; s_bd[g].to = (int16_t)(g == ME ? t : ai_to(g, L_->round, n)); } rank(0); }
static void table(void) { s_nbd = FIELD; for (int g = 0; g < FIELD; g++) { s_bd[g].g = (uint8_t)g; s_bd[g].to = (int16_t)C.pts[g]; } rank(1); }
/* ---- a round of strokes */
static void ev_course(void) { s_sv.course = L_->course; s_sv.fwd = L_->type == EV_GAME ? L_->team : L_->level < 2; if (L_->course == 2) { s_sv.made = L_->made; memcpy(s_sv.knob, L_->knob, NKNOB); made(L_->made, L_->knob); } }
static void ev_save(void) { L_->hole = (uint8_t)(s_sv.hole - first_of(L_->round)); L_->st = s_sv.st; L_->tee = (uint8_t)s_tee; L_->x = s_x; L_->y = s_y; for (int i = 0; i < far_from(); i++) L_->card[i] = *card_at(first_of(L_->round) + i); csave(); }
static int far18(void) { return L_->holes == 2; }
static int ev_last(void) { return s_sv.hole - first_of(L_->round) >= far_from() - 1; }
static void ev_play(void) {      /* go on with the round, or begin it */
    s_keep = s_sv; s_ev = 1; s_prac = 0; ev_course(); s_sv.golfer = s_golfer = L_->golfer; s_sv.seed = L_->seed + L_->round * 991u; memset(s_sv.card, 0, sizeof s_sv.card); memset(s_sv.card18, 0, sizeof s_sv.card18); for (int i = 0; i < far_from(); i++) *card_at(first_of(L_->round) + i) = L_->card[i];
    s_sv.hole = (uint8_t)(first_of(L_->round) + L_->hole); s_sv.st = L_->st; s_sv.tee = L_->tee; s_sv.x = L_->x; s_sv.y = L_->y; s_tee = s_sv.tee; load_begin(s_nexth = s_sv.hole); s_then = resume_on; s_state = ST_LOAD; }
/* ---- a match or a game of skill */
/* The team cup: twelve a side. Two days of foursomes (one ball, the two of a pair hit in turn) and then fourballs (the better ball counts), four matches each, and on the third day twelve singles: 28 points. The player is the last of his team and plays every time; everybody plays before the singles */
#define SESSIONS 5
static int s_cupday;      /* which of them the page shows */
static int cup_pairs(int r) { return r < 4; } static int cup_four(void) { return s_cm && L_->type == EV_CUP && cup_pairs(L_->round) && !(L_->round & 1); }
static int cup_n(int r) { return cup_pairs(r) ? 4 : 12; } static int cup_first(int r) { return cup_pairs(r) ? 0 : 6; }      /* how many matches, and which is the player's */
static int cup_of(void) { return L_->holes > 2 ? 18 : L_->holes * 3 + 3; }
static int cup_man(int r, int m, int other, int q) {      /* who plays: session, match, of the other team, first or second of the pair. America has the even numbers and Europe the odd ones, always */
    static const uint8_t P[4][4][2] = { { { 11, 0 }, { 1, 2 }, { 3, 4 }, { 5, 6 } }, { { 11, 3 }, { 7, 8 }, { 9, 10 }, { 0, 1 } }, { { 11, 1 }, { 2, 5 }, { 4, 0 }, { 6, 7 } }, { { 11, 2 }, { 8, 9 }, { 3, 10 }, { 4, 5 } } };
    int k; if (cup_pairs(r)) k = P[r][other ? (m + 1 + r) & 3 : m][q]; else k = other ? (m + 2) % 12 : m == 6 ? 11 : m == 11 ? 6 : m; if (other) k = (k * 5 + (int)(L_->seed % 12)) % 12; return k * 2 + (other ^ L_->team); }
static void cup_page(int bk) { s_state = ST_CUP; s_t = 0; s_bk = bk; s_cupday = bk == 1 ? L_->round - 1 : L_->round; if (s_cupday > 4) s_cupday = 4; if (s_cupday < 0) s_cupday = 0; }      /* bk 0: before a match, 1: after one, 2: from the pause menu */
static void cup_renew(Event *e) { if (e->type != EV_CUP || !e->on || e->rounds == SESSIONS) return; e->seed = mixup(e->seed) | 1; e->rounds = SESSIONS; e->round = e->mhole = 0; e->up = 0; memset(e->card, 0, sizeof e->card); }      /* a cup of the old, shorter kind begins again */
static void foe_is(int lv, int g) { name_of(s_foename, lv, g); R.foe = face_of(lv, g); s_trick = TR_NONE; s_line1 = s_line2 = ""; const float k = skill_of(lv, g); s_skill = (Skill){ CL(.049f + k * .0024f, .024f, .075f), CL(.44f + k * .026f, .16f, .75f) }; s_foelong = CL(1.05f - k * .012f, .94f, 1.16f); }
static int ev_slot(void) { return s_li; } static int ev_key(void) { return L_->round + L_->off * 8 + L_->foe * 16 + L_->type * 1024 + L_->course * 16384 + L_->team * 1048576; }      /* where a half played hole is kept, and which match it belongs to */
static int cm_hole(int i) {      /* the hole for number i of this match */
    const int f = COURSE[L_->course].first; if (L_->type == EV_GAME) return first_of(0) + i % far_from(); if (L_->off) return first_of(L_->round) + far_from() - 1; if (L_->type == EV_PIN || L_->type == EV_LONG) { const int k = (int)(mixup(L_->seed + 5) % 18), par = L_->type == EV_PIN ? 3 : 5; for (int q = 0; q < 18; q++) if (hole_par(f + (k + q) % 18) == par) return f + (k + q) % 18; } if (L_->type == EV_PUTTS || L_->type == EV_BOARDS) return f + (int)(mixup(L_->seed + 5) % 18); if (L_->type == EV_CUP && L_->holes > 2) return f + i; return f + (int)(L_->seed % 18 + (L_->type == EV_CUP ? L_->round * 7 : L_->round * 5) + i) % 18; }
static void cm_play(void) {
    s_rkeep = R; memset(&R, 0, sizeof R); s_cm = 1; tour_on(); s_sv.golfer = s_golfer = L_->golfer; R.on = 1; R.seed = L_->seed | 1; R.world = L_->level; R.type = N_MATCH; R.hole = L_->mhole; R.up = L_->up; s_first = 0; s_stolen = 0; s_sel = 0; s_t = 0; ev_course();
    if (L_->type >= EV_PIN && L_->type <= EV_BOARDS && !L_->off) { R.game = (uint8_t)(G_PIN + L_->type - EV_PIN); R.nholes = 1; s_trick = TR_NONE; s_state = ST_TGAME; return; }
    R.game = G_MATCH; s_gamenow = L_->type == EV_GAME; R.nholes = (uint8_t)(s_gamenow ? far_from() : L_->off ? 1 : cm_cup() ? cup_of() : L_->holes * 3 + 3); if (R.hole >= R.nholes) R.nholes = (uint8_t)(R.hole + 1); int g = L_->foe;
    if (L_->type == EV_KNOCK && !L_->off) g = (3 - L_->round) * 8 + (int)(mixup(L_->seed + L_->round) % 7); if (L_->type == EV_CUP) g = cup_man(L_->round, cup_first(L_->round), 1, 0); foe_is(L_->level, g); if (L_->type == EV_CUP && cup_pairs(L_->round)) { const float was = s_foelong; const Skill sk = s_skill; const uint16_t f = R.foe; char n[24]; memcpy(n, s_foename, 24); for (int i = 0; i < 2; i++) { foe_is(L_->level, cup_man(L_->round, 0, i, 1)); s_mateface[i] = R.foe; memcpy(s_matename[i], s_foename, 24); if (!i) { s_mateskill = s_skill; s_matelong = s_foelong; } } s_foelong = was; s_skill = sk; R.foe = f; memcpy(s_foename, n, 24); } s_state = ST_TVS; }
static void cm_save(void) { L_->mhole = R.hole; L_->up = R.up; csave(); }
static int cm_cup(void) { return L_->type == EV_CUP; }
static int cm_shared(void) { return L_->type >= EV_CUP; }      /* a match may end level */
static int cm_count(int won) {      /* what a hole is worth. By strokes: as many as it was won by */
    if (friendly(RU_STROKE)) { s_result = won = s_sd[1].st - s_sd[0].st; } if (friendly(RU_SKINS)) { if (won) { won *= 1 + L_->major; L_->major = 0; } else L_->major++; } return (int)CL(R.up + won, -120, 120) - R.up; }
static int cm_left(int left) { return friendly(RU_STROKE) ? 999 : friendly(RU_SKINS) ? left + L_->major : left; }      /* how much can still be won */
static void cm_end(void) { R = s_rkeep; s_cm = 0; s_pm[0] = s_pm[1] = 99; tour_end(); }
static void partners(void) {      /* two against two: the other two play the hole on paper, and each side's better ball counts */
    s_pm[0] = s_pm[1] = 99; if (L_->type != EV_CUP || !cup_pairs(L_->round) || cup_four()) return; const int par = hole_par(cm_hole(R.hole)); for (int i = 0; i < 2; i++) s_pm[i] = ai_hole(cup_man(L_->round, 0, i, 1), L_->round, R.hole, par); }
/* a match of the cup on paper after n holes: how far the player's team is up; *left is how many were left when it was over */
static int cup_match(int r, int m, int n, int *left) {
    const int of = cup_of(), was = L_->round; int up = 0; if (left) *left = of - n; L_->round = (uint8_t)r; int g[2][2]; for (int t = 0; t < 2; t++) for (int q = 0; q < 2; q++) g[t][q] = cup_man(r, m, t, cup_pairs(r) ? q : 0);
    for (int i = 0; i < n; i++) { const int par = hole_par(cm_hole(i)); int s[2]; for (int t = 0; t < 2; t++) { s[t] = ai_hole(g[t][r < 4 && !(r & 1) ? i & 1 : 0], r, i, par); if (r < 4 && r & 1) { const int o = ai_hole(g[t][1], r, i, par); if (o < s[t]) s[t] = o; } } up += (s[0] < s[1]) - (s[0] > s[1]); if (abs(up) > of - i - 1) { if (left) *left = of - i - 1; break; } } L_->round = (uint8_t)was; return up; }
static int cup_ses(int r, int team2) {      /* the half points of a session that is over. Kept, as the page asks for them in every picture */
    static uint32_t key; static uint8_t c[SESSIONS][2], ok; uint32_t k = mixup(L_->seed ^ (L_->team * 2u + L_->level * 4u + L_->holes * 16u + L_->course * 64u)); for (int i = 0; i < SESSIONS; i++) k = mixup(k + (uint8_t)L_->card[i] + (L_->round > i) * 999u); if (k != key) { key = k; ok = 0; } if (r >= L_->round) return 0;
    if (!(ok >> r & 1)) { c[r][0] = c[r][1] = 0; for (int m = 0; m < cup_n(r); m++) { const int u = m == cup_first(r) ? L_->card[r] : cup_match(r, m, cup_of(), 0); c[r][0] = (uint8_t)(c[r][0] + (u > 0 ? 2 : !u)); c[r][1] = (uint8_t)(c[r][1] + (u < 0 ? 2 : !u)); } ok |= (uint8_t)(1 << r); } return c[r][team2]; }
static int cup_half(int team2) { int p = 0; for (int r = 0; r < SESSIONS; r++) p += cup_ses(r, team2); return p; }      /* half points: a won match two, a halved one one each */
/* ---- how an event ends */
static void st_year(int place), st_newseason(void), st_newcareer(void), st_open(int p); static int st_offer(void);
static void prize(int pos) {
    aw_prize(pos);
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) fprintf(stderr, "COMP prize: type %d level %d place %d (board says %d)\n", L_->type, L_->level, pos, s_mypos);
#endif
    s_prize = pos; s_won_m = 0; s_won_p = 0; L_->on = 0; if (s_li == L_CAREER && L_->type == EV_STROKE) { static const uint8_t PT[FIELD] = { 100, 75, 60, 50, 45, 40, 36, 32, 29, 26, 24, 22, 20, 18, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1 }; static const uint16_t PAY[3] = { 40, 400, 9000 }; const int k = L_->major + 1;
        for (int i = 0; i < FIELD; i++) C.pts[s_bd[i].g] = (uint16_t)(C.pts[s_bd[i].g] + PT[s_bd[i].g == ME ? pos - 1 : s_bd[i].pos == 1 && pos == 1 ? 1 : s_bd[i].pos - 1] * k); s_won_p = (uint8_t)(PT[pos - 1] * k); s_won_m = (uint32_t)PT[pos - 1] * PAY[C.tour] * (uint32_t)k / 2; C.money += s_won_m; if (pos == 1) { C.wins++; S.swins++; if (L_->major && C.tour == 2) C.majors++; } C.stop++; if (C.stop >= nstop()) { table(); if (s_mypos == 1) aw(85 + C.tour); C.picked = C.tour == 2 && s_mypos <= 12; C.lastpos = (uint8_t)s_mypos; st_year(s_mypos); } board(); }
    if (s_li == L_CAREER && L_->type == EV_CUP) { C.picked = 0; if (pos == 1) C.cups++; } csave(); s_state = ST_PRIZE; s_t = 0; sfx(pos == 1 ? S_GREAT : S_PAR, 1); }
static void ev_done(void) {      /* the last putt of a round is in, and the board has been seen */
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) for (int i = 0; i < s_nbd; i += i < 3 ? 1 : 7) fprintf(stderr, "COMP board %d%s %d: %d\n", s_bd[i].pos, s_bd[i].g == ME ? " ME" : "", s_bd[i].g, s_bd[i].to);
#endif
    int n; const int t = round_to(&n); if (L_->round + 1 < L_->rounds) { L_->before = (int16_t)(L_->before + t); L_->round++; memset(L_->card, 0, sizeof L_->card); L_->hole = L_->st = 0; L_->tee = 1; csave(); leave(); s_state = ST_BOARD; s_t = 0; s_bk = 3; return; }
    leave(); if (s_mypos == 1 && s_mytie) { for (int i = 0; i < s_nbd; i++) if (s_bd[i].g != ME) { L_->foe = s_bd[i].g; break; } L_->off = 1; L_->mhole = 0; L_->up = 0; csave(); s_state = ST_PLAYOFF; s_t = 0; return; } prize(s_mypos); }
static void cm_over(int won) {      /* a match is over: 1, 0 or -1. A game of skill: the score is in s_gbest */
    const int up = R.up, got = s_gbest; Event *e = L_; const int game = R.game; if (game == G_MATCH) { aw_match(won, friendly(RU_SKINS)); e->mhole = R.hole; e->card[e->type == EV_CUP ? SESSIONS + e->round : 0] = (int8_t)(R.nholes > R.hole ? R.nholes - R.hole : 0); }      /* card: how many holes were left, for 3 and 2 */ cm_end(); e->up = 0;
    if (e->off) { e->off = 0; board(); if (won > 0) aw(90); if (won < 0) { s_mypos = 2; } prize(won > 0 ? 1 : 2); return; }
    if (game != G_MATCH) {      /* seven others have their go */
        s_nbd = 8; const int lv = e->level; for (int i = 0; i < 8; i++) { const int g = i == 7 ? ME : i * 4 + (int)(mixup(e->seed + i) & 3); const float u = (mixup(e->seed * 3 + i * 77) & 0xFFFF) / 65536.f, k = CL((skill_of(lv, g > 30 ? 30 : g) + 9) / 20, 0, 1); int v = got; if (g != ME) v = e->type == EV_PIN ? (int)(3 + u * u * (16 + 60 * k) + 10 * k) : e->type == EV_LONG ? (int)(carry_of(DRIVER) * (1.13f - .16f * k + (u - .5f) * .09f)) : e->type == EV_PUTTS ? (int)CL(3.6f - 2.4f * k + (u - .5f) * 3, 0, 5) : (int)CL(2.7f - 1.9f * k + (u - .5f) * 2, 0, 3); s_bd[i].g = (uint8_t)g; s_bd[i].to = (int16_t)v; }
        rank(e->type != EV_PIN); s_state = ST_BOARD; s_bk = 4; s_t = 0; sfx(s_mypos == 1 ? S_GREAT : S_PAR, 1); return; }
    e->mhole = 0; if (e->type == EV_GAME) { e->res[0] = (int16_t)up; prize(won > 0 ? 1 : won ? 3 : 2); return; } if (e->type == EV_KNOCK) { if (won > 0) { e->round++; csave(); if (e->round < 4) { cm_play(); return; } prize(1); } else prize(16 >> e->round); return; }
    e->card[e->round] = (int8_t)(won < 0 && up >= 0 ? -1 : up); e->round++; if (e->round >= SESSIONS) e->on = 0; csave(); cup_page(1); sfx(won > 0 ? S_BIRDIE : S_PAR, 1); }
static void ev_go(int li) { s_li = li; L_ = ev_at(li); if (L_->type == EV_CUP && !L_->mhole) { cup_page(0); return; } if (L_->off || L_->type != EV_STROKE) cm_play(); else ev_play(); }
static int cm_cup(void);
static void ev_new(int li, int type, int level, int course, int holes) {
    s_li = li; L_ = ev_at(li); memset(L_, 0, sizeof *L_); L_->seed = mixup((uint32_t)mote->micros() ^ (uint32_t)(s_time * 1000) ^ C.seed) | 1; L_->on = 1; L_->type = (uint8_t)type; L_->level = (uint8_t)level; L_->course = (uint8_t)(course ? course : 2); L_->holes = (uint8_t)holes; L_->golfer = s_sv.pick; L_->rounds = type == EV_CUP ? SESSIONS : 1; L_->tee = 1; if (L_->course == 2) L_->made = (uint16_t)(L_->seed % NMADE + 1 + NEWMADE);
#ifdef MOTE_HOST
    if (getenv("FW_SEED")) L_->seed = (uint32_t)atoi(getenv("FW_SEED")) * 7919u;
#endif
    }
static uint8_t s_newset[2];      /* a new career: 18 holes, made-up courses */
static int stop_made(int at, uint8_t *knob) { const int more = C.wide > 1 ? NEWMADE : 0;      /* the made-up course of an event of the season: its number, and its land in knob */
    memset(knob, 0, NKNOB); if (C.courses != CO_MADE) { const int k = STOPS[C.tour][at]; knob[K_LAND] = (uint8_t)(STOP[k].land + 1); return (int)(mixup(C.seed + C.season * 64 + k) % NMADE + 1) + more; }
    const uint32_t s = mixup(C.seed + C.tour * 97u); const int q = (at + (C.season - 1) * nstop()) % 7;      /* seasons go on through the seven, so that all of them are played; no two are in the same kind of land */
    const uint32_t nl = C.wide ? OLDLANDS : OLDLAND; knob[K_LAND] = (uint8_t)((s % nl + q * 5) % nl + 1); return (int)((mixup(s + 5) % NMADE + q * 137u) % NMADE + 1) + more; }
static int stop_now(void) { return STOPS[C.tour][C.stop]; }
static void career_next(void) {      /* the next event of the season */
    if (C.e[L_CAREER].on) { ev_go(L_CAREER); return; } if (C.stop >= nstop()) { if (C.picked) { ev_new(L_CAREER, EV_CUP, 2, C.courses == CO_MADE ? 0 : course_at((int)(mixup(C.seed + C.season) % NFIXED)), C.full ? 2 : 1); if (L_->course == 2) L_->made = (uint16_t)stop_made(C.season & 7, L_->knob); L_->team = C.team; csave(); cup_page(0); return; }
        const int p = C.lastpos; if (C.tour == 2 && p == 1) C.titles++; if (C.tour < 2 && p <= 5) C.tour++; else if (C.tour && p > 26) C.tour--; C.season++; st_newseason(); C.stop = 0; memset(C.pts, 0, sizeof C.pts); csave(); s_t = 0; sfx(S_SET, 1); return; }
    const int k = stop_now(); ev_new(L_CAREER, EV_STROKE, C.tour, stop_course(k), C.full ? 2 : C.season & 1); L_->golfer = C.golfer; L_->name = (uint8_t)k; L_->major = STOP[k].major; if (STOP[k].major && C.tour) L_->rounds = 2; if (L_->course == 2) L_->made = (uint16_t)stop_made(C.stop, L_->knob); csave(); ev_go(L_CAREER); }
static void career_new(int full, int courses) { const uint32_t s = mixup((uint32_t)mote->micros() ^ (uint32_t)(s_time * 977)); const uint8_t look = C.look; uint8_t set[6]; Event a = C.e[1], b = C.e[2], g = C.g; uint8_t gs[6]; memcpy(gs, C.game, 5); gs[5] = C.vers; memcpy(set, C.set, 6); memset(&C, 0, sizeof C); C.e[1] = a; C.e[2] = b; C.g = g; memcpy(C.game, gs, 5); C.vers = gs[5]; memcpy(C.set, set, 6); C.look = look; C.seed = s; C.on = 1; C.full = (uint8_t)full; C.courses = (uint8_t)courses; C.wide = 2; st_newcareer(); C.golfer = s_sv.pick; C.season = 1; csave(); }
/* ---- the pages' buttons */
static int set_max(int i) { static const uint8_t M[6] = { NSINGLE, NFIXED + 1, 3, 4, 2, 0 }; return M[i]; }
static int s_cupset[4];      /* team, course, holes, level */
static int s_seed; static const uint8_t *s_wish = s_sv.ask; static int s_course, s_gc;      /* the course of the game being set up */
static void game_go(void) {      /* alone it is an ordinary round; against somebody a match, whatever the rules */
    if (!C.game[2]) { s_sv.course = (uint8_t)s_gc; s_sv.fwd = TEES; s_sv.made = 0; if (s_gc == 2) { made(s_seed, s_wish); s_sv.made = (uint16_t)s_seed; memcpy(s_sv.knob, s_wish, NKNOB); } csave(); new_round(); return; }
    ev_new(L_GAME, EV_GAME, C.game[2] - 1, s_gc, C.game[1]); L_->name = C.game[0]; L_->foe = C.game[3]; L_->team = TEES; if (s_gc == 2) { L_->made = (uint16_t)s_seed; memcpy(L_->knob, s_wish, NKNOB); } csave(); cm_play(); }
static void comp_menus(void) {
    const int a = hit(MOTE_BTN_A) && s_t > .25f, b = hit(MOTE_BTN_B) && s_t > .15f, dx = again(MOTE_BTN_RIGHT) - again(MOTE_BTN_LEFT), dy = again(MOTE_BTN_DOWN) - again(MOTE_BTN_UP);
    switch (s_state) {
    case ST_GAME: { uint8_t *g = C.game; if (b) { csave(); s_state = s_gc == 2 && s_course <= NFIXED ? ST_MAKE : ST_COURSE; s_t = 0; return; } if (dy) { do s_sel = (s_sel + dy + 5) % 5; while (!g[2] && (s_sel == 1 || s_sel == 4)); sfx(S_TICK, 1); }
        if (dx) { static const uint8_t M[4] = { NRULE, 3, 5, ME }; const int k = s_sel - (s_sel > 2); if (s_sel == 2) TEES ^= 1; else g[k] = (uint8_t)((g[k] + dx + M[k]) % M[k]); if (k == 0 && g[0] && !g[2]) g[2] = 1; if (s_sel == 3) { if (!g[2]) g[0] = RU_STROKE; } sfx(S_TICK, 1); } if (a) { sfx(S_SET, 1); game_go(); } return; }
    case ST_SETUP: { const int cup = s_bk == 1, n = 4; int *cs = s_cupset; if (b) { for (int i = 0; i < 4; i++) if (!cup) break; csave(); front(); return; } if (dy) { do s_sel = (s_sel + dy + n) % n; while (!cup && s_sel == 2 && C.set[0] >= EV_PIN); sfx(S_TICK, 1); }
        if (dx) { const int m = cup ? (int[]){ 2, NFIXED + 1, 4, 4 }[s_sel] : set_max(s_sel); if (cup) cs[s_sel] = (cs[s_sel] + dx + m) % m; else C.set[s_sel] = (uint8_t)((C.set[s_sel] + dx + m) % m); s_sure = 0; sfx(S_TICK, 1); }
        const int li = cup ? L_CUP : L_SINGLE; if (C.e[li].on) { if (a) { sfx(S_SET, 1); s_li = li; L_ = &C.e[li]; if (cup) cup_page(0); else ev_go(li); return; } if (hit(MOTE_BTN_RB)) { C.e[li].on = 0; csave(); sfx(S_NO, .6f); } return; }
        if (a) { sfx(S_SET, 1); if (cup) { ev_new(li, EV_CUP, cs[3], cs[1] < NFIXED ? course_at(cs[1]) : 0, cs[2]); L_->team = (uint8_t)cs[0]; csave(); cup_page(0); return; } ev_new(li, C.set[0], C.set[3], C.set[1] < NFIXED ? course_at(C.set[1]) : 0, C.set[2]); csave(); ev_go(li); } return; }
    case ST_CAREER: if (b) { front(); return; } if (!C.on) { if (dy) { s_sel ^= 1; sfx(S_TICK, 1); } if (dx) { s_newset[s_sel & 1] ^= 1; sfx(S_TICK, 1); } if (a) { sfx(S_SET, 1); career_new(s_newset[0], CO_REAL + s_newset[1]); s_sel = 0; s_t = 0; } return; } if (C.courses == CO_MADE && C.stop < nstop() && !s_ld.on) { uint8_t k[NKNOB]; const int m = stop_made(C.stop, k); made(m, k); }      /* for its name */  if (dy) { s_sel = (s_sel + dy + 4) % 4; s_sure = 0; sfx(S_TICK, 1); } if (!a) return; sfx(S_SET, 1); if (s_sel == 0) career_next(); else if (s_sel == 1) { table(); s_state = ST_BOARD; s_bk = 2; s_t = 0; } else if (s_sel == 2) st_open(SP_SEASON); else if (!s_sure) s_sure = 1; else { C.on = 0; C.e[0].on = 0; csave(); s_sel = 0; s_sure = 0; s_t = 0; } return;
    case ST_BOARD: if (hit(MOTE_BTN_RB) && s_bk != 4 && S.rd[S.last].holes) { st_open(s_bk == 2 ? SP_SEASON : SP_ROUND); return; } if (!a && !b) return; sfx(S_TICK, 1); if (s_bk == 2) { s_state = ST_CAREER; s_t = 0; } else if (s_bk == 1) { s_state = ST_PAUSE; s_t = 0; } else if (s_bk == 3) { if (b) { front(); return; } ev_play(); } else if (s_bk == 4) prize(s_mypos); else if (ev_last()) ev_done(); else start_hole(s_sv.hole + 1); return;
    case ST_CUP: if (dx && !s_bk && s_li == L_CAREER && !L_->round && !L_->mhole) { L_->team ^= 1; C.team = L_->team; csave(); sfx(S_TICK, 1); return; } if (dy) { s_cupday = (s_cupday + dy + SESSIONS) % SESSIONS; sfx(S_TICK, 1); return; } if (b && s_bk != 2) { front(); return; } if (!a) return; sfx(S_SET, 1); if (s_bk == 2) { s_state = ST_PAUSE; s_t = 0; } else if (L_->round < SESSIONS && s_bk) cup_page(0); else if (L_->round >= SESSIONS) { const int x = cup_half(0), y = cup_half(1); prize(x > y ? 1 : x == y ? 2 : 3); } else cm_play(); return;
    case ST_PLAYOFF: if (a) { sfx(S_SET, 1); cm_play(); } else if (b) front(); return;
    case ST_PRIZE: if (hit(MOTE_BTN_LB) && L_->course == 2) { fv_flip(); return; } if (hit(MOTE_BTN_RB) && s_t > .3f && st_offer()) { st_open(SP_ROUND); return; } if (a && s_t > .8f) { if (s_li == L_GAME) front(); else if (s_li == L_CAREER) { s_state = ST_CAREER; s_sel = 0; s_t = 0; } else { s_state = ST_SETUP; s_bk = s_li == L_CUP; s_sel = 0; s_t = 0; } } return; } }
#ifdef MOTE_HOST
static void comp_test(const char *q) {      /* FW_COMP: s,type,level,course,holes  a single event;  c,tour,stop,full  a career;  u,team,course,holes,level  the cup;  b  the board as if a round were over;  p,pos  a prize */
    int v[5] = { 0 }; char k = *q; for (int i = 0; i < 5 && *q; i++) { while (*q && *q != ',') q++; if (*q) v[i] = atoi(++q); }
    if (k == 'f' || k == 'g') { s_gc = v[4] ? v[4] : 1; s_seed = 77; C.game[0] = (uint8_t)v[0]; C.game[1] = (uint8_t)v[1]; C.game[2] = (uint8_t)v[2]; C.game[3] = (uint8_t)v[3]; if (k == 'g') game_go(); else s_state = ST_GAME; return; }      /* f,rules,holes,level,golfer,course  the page of a game;  g  play it */
    if (k == 'n') { C.on = 0; s_state = ST_CAREER; return; } if (k == 'e' || k == 'w') { s_page = k == 'w' && v[0]; s_kc = v[1]; s_state = k == 'w' ? ST_WHO : ST_SETUP; s_bk = v[0]; C.set[0] = (uint8_t)v[1]; return; }
    if (k == 'c') { career_new(v[2], getenv("FW_COURSES") ? atoi(getenv("FW_COURSES")) : 0); C.tour = (uint8_t)v[0]; C.stop = (uint8_t)v[1]; L_ = &C.e[0]; for (int i = 0; i < FIELD; i++) C.pts[i] = (uint16_t)(v[1] * (mixup(i * 77 + 5) % 90)); if (C.stop >= nstop()) { table(); C.lastpos = (uint8_t)(v[3] ? v[3] : s_mypos); C.picked = (uint8_t)v[4]; } s_state = ST_CAREER; return; }
    if (k == 'u') { ev_new(L_CUP, EV_CUP, v[3], v[1] < NFIXED ? course_at(v[1]) : 0, v[2]); L_->team = (uint8_t)v[0]; if (getenv("FW_SES")) { L_->round = (uint8_t)atoi(getenv("FW_SES")); for (int i = 0; i < L_->round; i++) { L_->card[i] = (int8_t)(i % 3 - 1); L_->card[SESSIONS + i] = 0; } } cup_page(0); return; } ev_new(L_SINGLE, v[0], v[1], v[2] < NFIXED ? course_at(v[2]) : 0, v[3]); if (k == 's') { ev_go(L_SINGLE); return; }
    for (int i = 0; i < 9; i++) L_->card[i] = (int8_t)(hole_par(first_of(0) + i) - (i % 3 == 0) + v[4]); board(); if (k == 'b') { s_state = ST_BOARD; s_bk = 0; } else if (k == 'o') { L_->foe = 3; L_->off = 1; s_state = ST_PLAYOFF; } else prize(v[4] ? v[4] : 1); }
#endif
