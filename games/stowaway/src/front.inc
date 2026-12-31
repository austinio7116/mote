/* All that is not the run itself: the title, going on with a run, the logbook, and how a run ends. Nothing is carried from one run to the next: the logbook only counts, and every gadget can be found from the first run on. */
enum { PLAY, TITLE, BOOK, OVER, CUT }; static int s_scene, s_line, s_page;      /* s_homely: the last place, where nothing can hurt you */
#define LAST (s_deep ? 20 : 16)      /* four parts of four; past them you are home. Or one more, if you know the way */
typedef struct { uint8_t magic, best; uint16_t runs, wins, pets, cases, gems; uint32_t secs, pool, seen; } Book; static Book s_book;
typedef struct { uint8_t magic, deck, branch, hearts, bombs, ropes, wanted, rescued; int8_t tool, pack, belt[BELTS]; uint16_t coins; uint8_t pets, cases, secret, side, deep, beast; uint32_t seed; float t; Gears have, pool; uint8_t lately[NROOM / 8 + 1]; } Run;
static float s_runt; static int s_canon, s_record;
/* the shortcut: any deck once reached in a proper run can be begun at again. Such a run is practice: it is not kept, does not touch the run that is kept, and is not counted */
static uint8_t s_reach, s_short, s_cut, s_cutp;      /* the last deck ever reached; this is such a run; the deck and the place chosen */
#ifdef ALL_OPEN      /* only for trying the game out: design/deliver.sh open */
#define FAR_ 19
#else
#define FAR_ s_reach
#endif
#define RUN_IS 0xB8      /* changes whenever Run does: an old one is then left alone */
static void book_load(void) {
    int n = mote->load(1, &s_book, sizeof s_book); if (n == 20 && s_book.magic == 0xB1) { s_book.magic = 0xB2; s_book.pool &= 0xffff; s_book.seen = 0; n = sizeof s_book; }      /* one kept by 0.2.0 */ if (n != sizeof s_book || s_book.magic != 0xB2) { memset(&s_book, 0, sizeof s_book); s_book.magic = 0xB2; } if (!(s_book.seen >> 20 & 1)) { s_book.pool = 0; s_book.seen |= 1u << 20; } s_pool = EVERYTHING; Run r; s_canon = mote->load(2, &r, sizeof r) == sizeof r && r.magic == RUN_IS; if (s_canon) { s_branch = r.branch; s_canpic = (int8_t)skin_of(theme_of(r.deck, r.side)); } s_knows = s_book.seen >> 31 & 1; if (s_book.best && s_book.best <= 20 && s_book.best - 1 > s_reach) s_reach = (uint8_t)(s_book.best - 1); if (s_canon && r.deck < (r.deep ? 20 : 16) && r.deck > s_reach) s_reach = r.deck; }
static void book_keep(void) { mote->save(1, &s_book, sizeof s_book); }
static int s_newly; static void tell(int k) { uint32_t *w = k < 32 ? &s_book.pool : &s_book.seen, b = 1u << (k < 32 ? k : k < 64 ? k - 20 : k - 163 + 21); s_told = k; s_toldt = *w & b ? 1.2f : k == 163 ? 2.2f : 3.5f; if (!(*w & b)) { *w |= b; s_newly = 1; } }
static void book_knows(void) { s_book.seen |= 1u << 31; book_keep(); }      /* how to change tools need not be told again */
/* which steps of the hidden way have ever been seen, for the logbook's page: it changes nothing in a run */
static void note(void) { if (!s_short && s_found & ~s_book.seen) { s_book.seen |= (uint32_t)s_found; book_keep(); } }
static void keep(void);
static void run_keep(void) { if (s_newly) { s_newly = 0; book_keep(); } if (s_course || !s_live || s_short) return; if (s_deck < LAST && s_deck > s_reach) { s_reach = (uint8_t)s_deck; keep(); } Run r; memset(&r, 0, sizeof r); r.magic = RUN_IS; r.deck = (uint8_t)s_deck; r.branch = (uint8_t)s_branch; r.hearts = (uint8_t)(h.hearts + s_gift); r.bombs = (uint8_t)(s_bombs > 99 ? 99 : s_bombs); r.ropes = (uint8_t)(s_ropes > 99 ? 99 : s_ropes); r.wanted = (uint8_t)s_wanted; r.rescued = (uint8_t)s_rescued; r.tool = (int8_t)s_tool; r.pack = (int8_t)s_pack; memcpy(r.belt, s_belt, sizeof s_belt); r.have = s_have; r.secret = (uint8_t)s_secret; r.side = (uint8_t)s_side; r.beast = (uint8_t)s_beast; r.deep = (uint8_t)s_deep; r.coins = (uint16_t)s_coins; r.pool = s_pool; r.pets = (uint8_t)s_petsnow; r.cases = (uint8_t)s_casesnow; r.seed = s_seedrun; r.t = s_runt; memcpy(r.lately, s_before, sizeof s_before); mote->save(2, &r, sizeof r); s_canon = 1; s_canpic = (int8_t)skin_of(theme_of(s_deck, s_side)); }
static int cut_can(int d, int p) {      /* places: flooded, cargo, derelict, comet. The hidden two only if they were ever found */
    if (area_of(d) != 1) return !p; if (p < 2) return 1; if (d == 4 || is_boss(d)) return 0;
#ifdef ALL_OPEN
    return 1;
#else
    return s_book.seen >> (6 + p) & 1;
#endif
}
static void run_drop(void) { uint8_t z = 0; mote->save(2, &z, 1); s_canon = 0; }
static void restart(void); static void deck(void);
/* begin at the chosen deck, with about what one has by then */
static NOINL void cut_go(void) {
    s_live = 0; s_found = 0; s_go = 0; s_course = 0; s_scene = PLAY; s_runt = 0; s_petsnow = s_casesnow = 0; s_short = 1; s_prev.deck_ok = 0; memset(s_lately, 0, sizeof s_lately); memset(&h, 0, sizeof h); gear_reset(); const int d = s_cut;
    s_deck = d; s_secret = 0; s_branch = s_cutp & 1; s_side = s_cutp >> 1; s_deep = d > 15; s_theme = theme_of(d, s_side); h.hearts = 4; s_bombs = s_ropes = 4; s_coins = 0; s_offer = 0; s_told = -1; s_toldt = 0; s_teach = 0;      /* what every run begins with and not a thing more */
    s_live = 1; deck(); }
static void run_new(void) { s_short = 0; s_prev.deck_ok = 0; s_found = 0; s_go = 0; s_scene = PLAY; s_course = 0; s_runt = 0; s_petsnow = s_casesnow = 0; restart(); }
static void run_on(void) { Run r; if (mote->load(2, &r, sizeof r) != sizeof r || r.magic != RUN_IS) { s_canon = 0; return; } s_short = 0; s_prev.deck_ok = 0; s_found = 0; memcpy(s_lately, r.lately, sizeof s_lately); s_live = 1; s_scene = PLAY; s_course = 0; s_seedrun = r.seed; memset(&h, 0, sizeof h); gear_reset(); h.hearts = (int8_t)r.hearts; s_bombs = r.bombs; s_ropes = r.ropes; s_coins = r.coins; s_deck = r.deck; s_branch = r.branch; s_secret = r.secret; s_side = r.side; s_deep = r.deep; s_beast = r.beast; s_wanted = r.wanted; s_rescued = r.rescued; s_tool = r.tool; s_pack = r.pack; memcpy(s_belt, r.belt, sizeof s_belt); s_have = r.have; belt_order(0, -1); s_runt = r.t; s_petsnow = r.pets; s_casesnow = r.cases; deck(); }
static void run_over(int won) {
    if (s_scene == OVER) return; s_scene = OVER; s_line = 0; s_iris = 1; s_go = 0; s_toldt = 0; if (s_course) { s_scene = TITLE; return; } if (s_short) { s_record = 0; s_homely = won; return; } note(); run_drop(); s_record = 0; int d = won ? LAST : s_deck + 1; s_book.runs++; s_book.pets = (uint16_t)(s_book.pets + s_petsnow); s_book.cases = (uint16_t)(s_book.cases + s_casesnow); s_petsnow = s_casesnow = 0; if (d > s_book.best) { s_book.best = (uint8_t)d; s_record |= 1; } if (s_coins > s_book.gems) { s_book.gems = (uint16_t)s_coins; s_record |= 2; }
    if (won && s_deep) s_book.seen |= 1u << 11; if (won) { s_book.wins++; if (!s_book.secs || s_runt < s_book.secs) { s_book.secs = (uint32_t)s_runt; s_record |= 4; } } s_homely = won; book_keep();
}
/* running on the spot: the scarf streams out behind as it does in play */
static void breeze(float dt, float v) { h.mx1 = h.x; h.my1 = h.y; for (int i = 1; i < NSC; i++) { s_sc[i].x -= v * dt; s_sc[i].ox -= v * dt; } scarf_step(dt); for (int i = 1; i < NSC; i++) s_sc[i].y = fminf(s_sc[i].y, h.y - 2); }
static void to_title(void) { s_scene = TITLE; s_outt = 0; s_small = 0;      /* s_outt: the light of the door you come out of. It only fades in play, so the title kept it for good */
    s_line = s_canon ? 0 : 1; s_iris = 1; s_go = 0; s_build = 0; s_menu = 0; s_course = 0; s_homely = 0; s_won = 0; h.state = FREE; h.hearts = 4; h.hurt = h.safe = h.strike = h.throwing = 0; h.crouch = 0; h.h = 13; h.face = 1; h.carry = -1; h.squash = 0; h.wet = 0; h.turning = 0; belt_none(); s_pack = -1; s_pet = 1; s_theme = (int)((s_seedrun >> 7) % NTHEME); s_lay = 0; scarf_reset(); }
enum { T_ON, T_NEW, T_CUT, T_JUMP, T_BOOK, T_COURSE, NT }; static int t_can(int l) { return l == T_ON ? s_canon : l == T_CUT ? FAR_ > 0 : 1; }
#define NSECRET 8
#define BOOKW 9      /* gadgets to a row: four rows fit */
static int s_leaf;      /* the logbook's second page: the hidden way */
static const struct { uint8_t bit, cell; const char *name, *a, *b; } SECRET[NSECRET] = {
    { 0, 48, "THE GOLDEN KEY", "IT IS NOT HIDDEN. LOOK AROUND", "THE FIRST FEW DECKS." }, { 1, 50, "THE LENS", "IT IS IN A SEALED CASE BEHIND", "A WALL. BRING THE GOLDEN KEY." }, { 8, 54, "THE DERELICT", "ON THE FIRST FLOODED DECK, FIND", "A DOORWAY WITH NO DOOR." }, { 9, 54, "THE COMET", "ON THE FIRST CARGO DECK, FIND", "A DOORWAY WITH NO DOOR." },
    { 2, 51, "THE WARM HEART", "SEARCH THE DERELICT SHIP.", "ITS HEART IS STILL BEATING." }, { 3, 52, "THE FROZEN EYE", "IT IS FROZEN IN THE ICE,", "SOMEWHERE ON THE COMET." }, { 4, 53, "THE STAR KEY", "FIND THE FORGE BY THE FURNACE.", "IT NEEDS THE LENS AND A RELIC." }, { 10, 54, "THE BLACK HOLE", "BEAT THE SHIP, THEN CHOOSE", "THE STAR DOOR." } };
static NOINL void front(const MoteInput *i, float dt) {
    int up = mote_just_pressed(i, MOTE_BTN_UP), dn = mote_just_pressed(i, MOTE_BTN_DOWN), a = mote_just_pressed(i, MOTE_BTN_A), b = mote_just_pressed(i, MOTE_BTN_B), d = mote_just_pressed(i, MOTE_BTN_RIGHT) - mote_just_pressed(i, MOTE_BTN_LEFT); if (up || dn || d) sfx(S_MOVE, 1);
    h.vx = 74; h.ground = 1; breeze(dt, 74); h.coyote = .09f; h.stride += 74 * dt; h.anim += dt;
    if (s_scene == TITLE) { int m = dn - up; do { s_line = (s_line + NT + m) % NT; if (!m) m = 1; } while (!t_can(s_line)); if (s_line == T_JUMP && (d || a)) { s_layout ^= 1; keep(); if (a) sfx(S_CHOOSE, 1); return; } if (!a) return; sfx(S_BIG, .7f); if (s_line == T_ON) run_on(); else if (s_line == T_NEW) { s_seedrun = s_seedrun * 1664525u + (uint32_t)(s_time * 977) + 7u; run_new(); } else if (s_line == T_CUT) { s_scene = CUT; if (!s_cut || s_cut > FAR_) s_cut = (uint8_t)FAR_; s_cutp = 0; } else if (s_line == T_BOOK) { s_scene = BOOK; s_page = s_leaf = 0; } else { s_short = 0; s_course = 1; s_scene = PLAY; restart(); } return; }
    if (s_scene == CUT) { if (d) { s_cut = (uint8_t)(1 + (s_cut - 1 + d + FAR_) % FAR_); if (!cut_can(s_cut, s_cutp)) s_cutp = area_of(s_cut) == 1 ? s_cutp & 1 : 0; } if (up || dn) do s_cutp = (uint8_t)((s_cutp + (dn ? 1 : 3)) & 3); while (!cut_can(s_cut, s_cutp)); if (a) { sfx(S_BIG, .7f); s_seedrun = s_seedrun * 1664525u + (uint32_t)(s_time * 977) + 7u; cut_go(); } else if (b || mote_just_pressed(i, MOTE_BTN_MENU)) { s_scene = TITLE; s_line = T_CUT; sfx(S_CHOOSE, 1); } return; }
    if (s_scene == BOOK) { int n = s_leaf ? NSECRET : NGEAR, w = s_leaf ? 4 : BOOKW; if (up && s_page >= w) s_page -= w; else if (dn && s_page + w < n) s_page += w; s_page = (s_page + d + n) % n; if (a) { s_leaf ^= 1; s_page = 0; sfx(S_CHOOSE, 1); } if (b || mote_just_pressed(i, MOTE_BTN_MENU)) { s_scene = TITLE; s_line = T_BOOK; sfx(S_CHOOSE, 1); } return; }
    s_line = (s_line + 3 + dn - up) % 3; if (!a) return; sfx(S_BIG, .7f); if (s_line == 0) s_seedrun = s_seedrun * 1664525u + (uint32_t)(s_time * 977) + 7u; if (s_line < 2) { if (s_short) cut_go(); else run_new(); } else to_title();
}
/* the last place */
static NOINL void home(void) { run_keep(); s_theme = WILD; arena(NBOSS); s_theme = WILD; s_exitx = s_exity = -999; s_homely = 1; for (int i = 0; i < s_rescued + 1 && i < 14; i++) { Item *m = put(PET, (7 + i * 1.8f) * T, 10 * T + T); if (m) { m->t = i * .37f; m->state = 0; } } }
