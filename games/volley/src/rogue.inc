/* The roguelike: a run through four worlds. A match is a fight for hearts: win a point and the other one loses a heart, lose it and you do; your hearts stay as they are from one match to the next.
 * Perfect strokes light the lamps; with all of them lit, the next stroke that has a trick is a magic one. Its pages are in roguedraw.inc, its tables in rogue.h. */
/* ---- the four worlds and who waits at the end of each */
static const struct { const char *name; uint8_t venue[3]; uint8_t bossvenue, bosslight; } REALM[4] = { { "THE PARK COURTS", { PARK, MELBOURNE, DESERT }, PARK, EVENING }, { "THE CLAY COAST", { MONACO, ROME, PARIS }, PARIS, DAY }, { "THE LAWNS", { LONDON, ALPS, LONDON }, LONDON, DAY }, { "THE CITY AT NIGHT", { NEWYORK, ARENA, NEWYORK }, ARENA, NIGHT } };
static const struct { const char *name, *last, *what; float skill, reach, run; uint8_t hearts, face, style, trick[4]; } BOSS[8] = {      /* two for every world: which one waits is different from run to run */
    { "THE WALL", "THE WALL", "GETS EVERYTHING BACK, SLOWLY", .31f, 1.0f, .92f, 7, 10, STEADY, { 0 } },
    { "THE TWINS", "THE TWINS", "TWO OF THEM. HIT BETWEEN THEM", .47f, 0, .97f, 9, 28, RUNNER, { 0 } },
    { "THE MAGICIAN", "MAGICIAN", "THE BALL IS NOT WHERE YOU THINK", .73f, 0, 1, 11, 23, NETTER, { I_TWIN + 1, I_BANANA + 1, I_HOME + 1, I_TOP + 1 } },
    { "NUMBER ONE", "NUMBER ONE", "THE BEST, ON EVERY COURT", .91f, .15f, 1, 14, 43, HITTER, { I_TRAIN + 1, I_ROO + 1, I_WET + 1, I_COCO + 1 } },
    { "THE GARDENER", "GARDENER", "SLICES, AND WATERS YOUR SIDE", .33f, .2f, .97f, 7, 35, STEADY, { I_WET + 1, I_WET + 1, I_MOUSE + 1, I_WET + 1 } },
    { "THE CANNON", "THE CANNON", "HUGE SERVE, BUT SLOW FEET", .54f, 0, .91f, 9, 18, SERVER, { I_TRAIN + 1, I_BOWL + 1, I_TRAIN + 1, I_BOWL + 1 } },
    { "THE GHOST", "THE GHOST", "YOU ONLY SEE IT WHEN IT HITS", .71f, .1f, 1.03f, 11, 13, RUNNER, { I_MOUSE + 1, I_TWIN + 1, I_GUM + 1, I_BANANA + 1 } },
    { "THE PRODIGY", "PRODIGY", "TEN YEARS OLD AND NEVER TIRED", .92f, .05f, 1.08f, 13, 44, RUNNER, { I_ROO + 1, I_TOP + 1, I_BANANA + 1, I_MOUSE + 1 } } };
/* ---- events: a story, two answers */
enum { EV_CHILD, EV_RAIN, EV_CANNON, EV_BERRIES, EV_PAPER, EV_FANS, EV_LOCKER, EV_LOST, EV_PHYSIO, EV_SHOES, EV_DOG, EV_LEGEND, EV_STRINGER, EV_NIGHT, EV_BUYER, EV_TELLER, NEVENT };
static const struct { const char *name, *a, *b, *yes, *no; uint8_t pic; } EVENT[NEVENT] = {
    { "THE LOST CHILD", "A SMALL FAN CANNOT FIND THE", "WAY OUT, BUT CATCHES WELL.", "MAKE THEM YOUR BALL KID", "FIND THE PARENTS: $30", CD_KID }, { "RAIN DELAY", "THE COVERS ARE ON.", "NOBODY PLAYS FOR AN HOUR.", "HAVE A NAP: 4 HEARTS", "PRACTISE INDOORS: A TRICK", CD_RAIN },
    { "THE BALL MACHINE", "IT IS STUCK ON FULL SPEED.", "THE COACH LOOKS PLEASED.", "2 HEARTS FOR A RARE TRICK", "PULL THE PLUG", CD_MACHINE }, { "STRAWBERRIES", "WITH CREAM, IN A CHINA BOWL.", "THE STAND IS JUST CLOSING.", "PAY $15: 5 HEARTS", "ASK FOR A FREE ONE", CD_BERRIES },
    { "THE HEADLINE", "'NO CHANCE!' SAYS THE PAPER", "ABOUT YOUR NEXT MATCH.", "BET $30 THAT IT IS WRONG", "READ THE CARTOONS", CD_PAPER }, { "AUTOGRAPHS", "A LONG QUEUE OF CHILDREN", "WITH ENORMOUS TENNIS BALLS.", "SIGN THEM ALL: 3 HEARTS", "SELL THEM: $25", CD_CAP_ },
    { "THE LOCKER ROOM", "SOMEBODY WOULD SWAP ONE OF", "YOUR TRICKS FOR A BETTER ONE.", "SWAP A TRICK", "KEEP THEM", CD_STRINGS }, { "LOST PROPERTY", "A BIG BOX. SOMETHING IN", "THERE IS MOVING.", "REACH IN", "LEAVE IT", CD_LOSTBOX },
    { "THE PHYSIO", "'STRONG AS A HORSE. YOU", "COULD BE STRONGER.'", "PAY $35: 2 MORE HEARTS", "JUST A PLASTER: 2 HEARTS", CD_AIDKIT }, { "THE SHOE DEAL", "$60 TO WEAR THEIR SHOES.", "WHY ARE THEY SO HEAVY?", "SIGN: $60 AND A CURSE", "NO THANKS", CD_BOOTS },
    { "THE DOG", "A DOG HAS RUN OFF WITH YOUR", "BALL. IT WANTS TO PLAY.", "CHASE IT: SPEED +2, 1 HEART", "THROW A STICK: 2 HEARTS", CD_DOG }, { "THE OLD CHAMPION", "'I WON HERE IN 1962. SHOW ME", "HOW YOU HOLD YOUR RACKET.'", "TAKE A LESSON: SPIN +2", "HEAR ABOUT 1962: 3 HEARTS", CD_MEDAL },
    { "THE STRINGER", "'THESE STRINGS ARE AS OLD AS", "I AM. LET ME CHANGE THEM.'", "PAY $25: POWER +2", "KEEP THE OLD ONES", CD_STRINGS }, { "THE NIGHT TRAIN", "THE HOTEL IS FULL. THE TRAIN", "TO THE NEXT TOWN IS CHEAP.", "SIT UP ALL NIGHT: $45", "PAY $20 FOR A BED: 4 HEARTS", CD_TRAIN },
    { "THE COLLECTOR", "'I PAY WELL FOR FAMOUS TRICKS.", "NO QUESTIONS ASKED.'", "SELL A TRICK: $70", "NOT FOR SALE", CD_PIGGY }, { "THE FORTUNE TELLER", "'I SEE A TROPHY. OR A TEAPOT.", "IT IS A LITTLE CLOUDY TODAY.'", "PAY $20: MAYBE A RARE TRICK", "WALK ON", CD_CRYSTAL } };
#ifndef GHEART
#define GHEART 1
#endif
#define RMAGIC 0x56523031u      /* the numbers over all runs */
#define RUNMAGIC 0x56523032u    /* a run */
#define ROWS 6
#define COLS 3
#define BOSSROW ROWS
enum { N_NONE, N_MATCH, N_TOUGH, N_STRANGE, N_TARGETS, N_SHOP, N_REST, N_EVENT, N_BOSS, N_TRAIN };
enum { ST_MAP, ST_MATCH, ST_PICK, ST_SHOP, ST_REST, ST_EVENT, ST_OVER, ST_WHO, ST_TRAIN };      /* where a run stands when it is put away */
static struct { uint32_t magic, seed; uint8_t on, world, stage, first; int8_t row, col; uint8_t hearts, max, slot[5], have[NITEM], was[ROWS + 1], pick[3], shop[3], sold, towel, bet, event, seen, let_, whistle, kidused, slipped; int8_t fh; uint8_t fmax, trick, cond, balls, hits; uint16_t money, matches, points, hit2; uint8_t plus[5], lv[NSKILL], who, drill, goal, goalskill, goaldone, goaln, medal, up; uint16_t xp[NSKILL], xp0[NSKILL]; uint8_t heat, alt; } R;      /* plus: the better kind of a trick; lv, xp: the skills and what is on the way to the next level */
static struct { uint32_t magic; uint16_t runs, wins, best; uint8_t found[NITEM], heat, beaten; } RS;      /* over all runs. best: stops passed; heat: the hardest run that is open; beaten: which bosses, one bit each. (If a trick is added, these two move: keep them last and read them apart.) */
static int bossn(void) { return R.world + ((R.alt >> R.world & 1) ? 4 : 0); } static int ghostly(void) { return s_rogue && M.foe == BOSS0 + 6; } static int hero_face(void) { return WHO[s_hero].face; } static int hero_kit(void) { return WHO[s_hero].kit; } static int boss_hearts(void) { return BOSS[bossn()].hearts + R.world * GHEART + (R.heat > 0) + 3 * (R.heat > 4); }
static uint8_t s_node[ROWS][COLS], s_way[ROWS][COLS];      /* what waits there; bit d: a way on to column d */
static int s_lamp, s_flamp, s_streak, s_dmg, s_beat, s_smash; static float s_hitz, s_magt, s_kidt, s_kidx, s_kidz, s_boomt, s_boomx, s_boomz; static const char *s_magn; static float s_decoy;
static int s_mymag, s_flatwin; static int rg(int item) { return s_rogue && R.have[item]; } static int R_have(int item) { return R.have[item]; }
static int has_card(int item) { return ITEM[item].kind <= K_SERVED ? R.slot[ITEM[item].kind] == item + 1 : R.have[item]; }
static uint32_t rh(int a, int c) { return mixup(R.seed ^ mixup((uint32_t)(R.world * 4099 + a * 131 + c * 7 + 5))); }
static uint32_t s_rr; static int rr(int n) { s_rr = mixup(s_rr + 0x9e3779b9u); return (int)(s_rr % (uint32_t)n); }      /* dice of a run: the same seed, the same run */
static void run_save(void) { R.magic = RUNMAGIC; mote->kv_save("rogue", &R, sizeof R); } static void rs_save(void) { RS.magic = RMAGIC; mote->kv_save("rsum", &RS, sizeof RS); }
static void rogue_load(void) { if (mote->kv_load("rogue", &R, sizeof R) != (int)sizeof R || R.magic != RUNMAGIC) memset(&R, 0, sizeof R); memset(&RS, 0, sizeof RS); if (mote->kv_load("rsum", &RS, sizeof RS) < 12 || RS.magic != RMAGIC) memset(&RS, 0, sizeof RS);      /* older ones are shorter: there were fewer tricks */ }
/* ---- sets and skills */
static int fam_n(int f) { int n = 0; for (int i = 0; i < NITEM; i++) n += FAMOF[i] == f && has_card(i); return n; } static uint8_t s_fam[NFAM]; static void fam_count(void) { for (int f = 1; f < NFAM; f++) s_fam[f] = (uint8_t)fam_n(f); } static int full_set(int f) { return s_fam[f] >= 3; }
static int skill(int k) { static const uint8_t F_[NSKILL] = { F_SKY, F_WORKS, F_CIRCUS }; int v = R.lv[k] + 2 * full_set(F_[k]) + (R.have[I_WIND2] && R.hearts <= 3 ? 3 : 0); return v > 12 ? 12 : v; }
static int xp_need(int lv) { return 40 + lv * 14; }
static const uint8_t MEDAL[NSKILL][3] = { { 8, 14, 20 }, { 8, 14, 20 }, { 4, 8, 13 } }; static const uint8_t GUN[3] = { 78, 96, 112 };      /* points for one, two, three levels at each drill; and the speeds that count */
static int medal_(int k, int p) { return (p >= MEDAL[k][0]) + (p >= MEDAL[k][1]) + (p >= MEDAL[k][2]); }
static int s_gained[NSKILL];      /* levels won just now, to be told */
static void train_(int k, int n) { while (n-- > 0 && R.lv[k] < SKILLMAX) { R.lv[k]++; s_gained[k]++; } }
static void xp(int k, float n) { static float part[NSKILL]; if (s_rogue != 1 || R.lv[k] >= SKILLMAX) return; part[k] += n * (R.have[I_DIARY] ? 1.5f : 1); const int w = (int)part[k]; part[k] -= w; R.xp[k] = (uint16_t)(R.xp[k] + w); while (R.lv[k] < SKILLMAX && R.xp[k] >= xp_need(R.lv[k])) { R.xp[k] = (uint16_t)(R.xp[k] - xp_need(R.lv[k])); train_(k, 1); } if (R.lv[k] >= SKILLMAX) R.xp[k] = 0; }
static int lamps(void) { return 3 - (R.have[I_BULLS] != 0) - full_set(F_ZOO); } static void score_of(float *s) { s[0] = cl(R.hearts / 12.0f, 0, 1.5f); s[1] = cl(R.fh / 12.0f, 0, 1.5f); s[2] = s_lamp >= lamps(); }
static const char *boss_last(int g) { return BOSS[g - BOSS0].last; } static const char *boss_name(int g) { return BOSS[g - BOSS0].name; } static int boss_face(int g) { return BOSS[g - BOSS0].face; } static int boss_style(int g) { return BOSS[g - BOSS0].style; }
/* ---- the way through a world */
static void web_make(void) {
    memset(s_node, 0, sizeof s_node); memset(s_way, 0, sizeof s_way); s_rr = R.seed + (uint32_t)R.world * 977u; for (int k = 0; k < 4; k++) { int c = k < 2 ? k * 2 : rr(COLS); for (int r = 0; r < ROWS; r++) { s_node[r][c] = N_MATCH; int d = c + rr(3) - 1; d = d < 0 ? 0 : d >= COLS ? COLS - 1 : d; if (d > c && c + 1 < COLS && s_way[r][c + 1] >> c & 1) d = c; if (d < c && c && s_way[r][c - 1] >> c & 1) d = c; if (r < ROWS - 1) s_way[r][c] |= (uint8_t)(1 << d); c = d; } }
    for (int r = 1; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (s_node[r][c]) { const int q = rr(100); s_node[r][c] = r == ROWS - 1 ? (rr(3) ? N_REST : N_SHOP) : q < 32 ? N_MATCH : q < 48 ? N_TOUGH : q < 62 ? N_STRANGE : q < 69 ? N_TARGETS : q < 80 ? N_TRAIN : q < 89 ? N_SHOP : N_EVENT; if (r == 1 && s_node[r][c] == N_SHOP) s_node[r][c] = N_EVENT; }
    { int c = 1 + rr(2), n = 0; for (int q = 1; q < 5; q++) for (int d = 0; d < COLS; d++) n += s_node[q][d] == N_TRAIN; for (int d = 0; d < COLS && !n; d++) if (s_node[c][d]) { s_node[c][d] = N_TRAIN; n = 1; } } int shop = 0, rest = 0, ev = 0; for (int r = 1; r < ROWS; r++) for (int c = 0; c < COLS; c++) { shop += s_node[r][c] == N_SHOP && r < ROWS - 1; rest += s_node[r][c] == N_REST; ev += s_node[r][c] == N_EVENT; } for (int c = 0; c < COLS; c++) { if (!shop && s_node[3][c]) { s_node[3][c] = N_SHOP; shop = 1; } if (!ev && s_node[2][c] && s_node[2][c] != N_SHOP) { s_node[2][c] = N_EVENT; ev = 1; } if (!rest && s_node[ROWS - 1][c]) { s_node[ROWS - 1][c] = N_REST; rest = 1; } }
#ifdef MOTE_HOST
    if (env("VOLLEY_NODE", 0)) for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (s_node[r][c]) s_node[r][c] = (uint8_t)env("VOLLEY_NODE", 0);
#endif
}
static int can_go(int c) { if (R.row >= ROWS - 1) return c == 0; const int r = R.row + 1; return c >= 0 && c < COLS && s_node[r][c] && (R.row < 0 || s_way[R.row][R.col] >> c & 1); }
static int kind_at(int r, int c) { return r >= ROWS ? N_BOSS : s_node[r][c]; }
/* ---- cards */
static int offer(int minrare, int stroke, const uint8_t *not_, int n) {      /* one that is not there yet: common ones more often */
    for (int k = 0; k < 400; k++) { const int i = rr(NITEM); const Item *t = &ITEM[i]; const int own = has_card(i), better = own && t->kind <= K_SERVED && !R.plus[t->kind]; if ((own && (!better || rr(100) < 60)) || t->world > R.world || t->rare < minrare || (stroke && t->kind > K_LOBBED) || t->kind == K_CURSE) continue; if (t->kind == K_TRAIN && (minrare || stroke || R.first || R.lv[i - I_HURDLE] > SKILLMAX - 2)) continue; int dup = 0; for (int j = 0; j < n; j++) dup |= not_[j] == i; static const uint8_t W[3] = { 100, 55, 26 }; const int near_ = FAMOF[i] && s_fam[FAMOF[i]] && s_fam[FAMOF[i]] < 3 ? 25 : 0;      /* something of a set that has been started turns up more often */ if (dup || (k < 300 && rr(125) >= W[t->rare] + near_ + (t->rare ? R.world * 8 : 0))) continue; return i; } return I_SPRING; }
static void picks(int minrare, int stroke) { fam_count(); R.pick[0] = R.pick[1] = R.pick[2] = 255; for (int i = 0; i < 3; i++) R.pick[i] = (uint8_t)offer(minrare, stroke, R.pick, i); }
static void take(int i) { if (i >= NITEM) return; const Item *t = &ITEM[i]; if (t->kind == K_TRAIN) train_(i - I_HURDLE, 2); else if (t->kind <= K_SERVED) { if (R.slot[t->kind] == i + 1) R.plus[t->kind] = 1; else { R.slot[t->kind] = (uint8_t)(i + 1); R.plus[t->kind] = 0; } } else R.have[i] = 1; fam_count(); if (i == I_BOOTS) { R.max += 4; R.hearts += 4; } if (!RS.found[i]) { RS.found[i] = 1; rs_save(); } sfx(S_PICK, 1); }
static void heal(int n) { R.hearts = (uint8_t)(R.hearts + n > R.max ? R.max : R.hearts + n); }
static int stops(void) { return R.world * (ROWS + 1) + R.row + 1; }
static void run_new(uint32_t seed) { memset(&R, 0, sizeof R); R.seed = seed; R.alt = RS.runs ? (uint8_t)(mixup(seed ^ 0xb055u) & 15) : 0; R.on = 1; R.row = -1; R.max = R.hearts = 10; R.money = 25; s_rr = seed ^ 0x5bd1e995u; R.first = 1; R.stage = ST_WHO; memset(s_gained, 0, sizeof s_gained); fam_count(); R.pick[0] = R.pick[1] = R.pick[2] = 255; { const uint8_t S_[6] = { I_TRAIN, I_BOWL, I_ROO, I_BANANA, I_WET, I_COCO }; const int a = rr(6); R.pick[0] = S_[a]; R.pick[1] = S_[(a + 2) % 6]; R.pick[2] = S_[(a + 4) % 6]; } RS.runs++; rs_save(); web_make(); run_save(); }
static void be(int k, int heat) { R.who = (uint8_t)k; R.heat = (uint8_t)heat; memcpy(R.lv, WHO[k].lv, sizeof R.lv); R.max = R.hearts = (uint8_t)(WHO[k].hearts - 2 * (heat > 3)); if (WHO[k].card >= 0) { const int c = WHO[k].card; if (ITEM[c].kind <= K_SERVED) R.slot[ITEM[c].kind] = (uint8_t)(c + 1); else R.have[c] = 1; fam_count(); } R.stage = ST_PICK; run_save(); }
/* ---- a stop */
#ifdef MOTE_HOST
static float s_easy;
#else
#define s_easy 0
#endif
/* they get better at everything as well, world by world */
#ifndef GRUN
#define GRUN .05f
#define GPOW .04f
#define SK1 .46f
#define SK2 .70f
#define SK3 .89f
#endif
static float foe_skill(int kind) {      /* how good the opponents are, 0 to 1 */
    static const float A[4] = { .18f, SK1, SK2, SK3 }; const float hot = R.heat > 1 ? .04f : 0; if (kind == N_BOSS) return BOSS[bossn()].skill + s_easy + hot; return s_easy + hot + A[R.world] + (R.row < 0 ? 0 : R.row) * .022f + (kind == N_TOUGH ? .07f : 0); }
static int trick_of(uint32_t h) { static const uint8_t T[9] = { I_TRAIN, I_ROO, I_WET, I_BANANA, I_BOWL, I_TOP, I_MOUSE, I_HOME, I_SNAP }; return T[(h >> 20) % (R.world ? 9 : 6)]; }      /* what a tough opponent can do */
static int final_court(int *light) { static const uint8_t V[3] = { ARENA, PARIS, LONDON }; const int k = (R.fmax - R.fh) / 5; *light = k ? DAY : NIGHT; return V[k % 3]; }      /* Number One plays you on a new court after every five hearts */
static void rogue_match(int kind, int fresh) {
    const uint32_t h = rh(R.row, R.col); const int bossy = kind == N_BOSS; int foe = bossy ? BOSS0 + bossn() : (int)(h % 63), v = bossy ? REALM[R.world].bossvenue : REALM[R.world].venue[(h >> 8) % 3], l = bossy ? REALM[R.world].bosslight : R.world == 3 ? NIGHT : (h >> 12) % 3 == 0 ? EVENING : DAY;
    if (fresh) { R.stage = ST_MATCH; R.let_ = R.whistle = R.kidused = R.slipped = 0; R.cond = 0; R.trick = 0; R.balls = R.hits = R.goal = R.goaldone = R.goaln = 0; memcpy(R.xp0, R.xp, sizeof R.xp); if (kind == N_MATCH) { int g; do g = 1 + rr(NGOAL - 1); while ((g == G_CLEAN && R.world > 2) || (g == G_TRICKP && !(R.slot[0] | R.slot[1] | R.slot[2] | R.slot[3]))); R.goal = (uint8_t)g; R.goalskill = (uint8_t)rr(NSKILL); } R.fmax = (uint8_t)(bossy ? boss_hearts() : 4 + (R.heat > 0) + R.world + R.world * GHEART / 2 + (R.row > 2) + (kind == N_TOUGH)); if (kind == N_STRANGE) R.cond = (uint8_t)(1 + (h >> 16) % (NCOND - 1)); if (kind == N_TOUGH) R.trick = (uint8_t)(1 + trick_of(h)); if (R.cond == C_DOUBLE) R.fmax += 2; R.fh = (int8_t)R.fmax; if (kind == N_TARGETS) { R.balls = 8; R.drill = 0; } if (kind == N_TRAIN) R.balls = 8; if (R.cond == C_MAGIC) R.trick = (uint8_t)(1 + trick_of(h));
    }
#ifdef MOTE_HOST
    if (env("VOLLEY_COND", 0)) R.cond = (uint8_t)env("VOLLEY_COND", 0); if (env("VOLLEY_TRICK", 0)) R.trick = (uint8_t)env("VOLLEY_TRICK", 0);
#endif
    if (foe == BOSS0 + 3) v = final_court(&l);
    if (kind == N_TARGETS || kind == N_TRAIN) foe = 12; run_save(); match_new(ROGUE, foe, v, l, 99, 1, 0); }
static Gift s_base;
static void rogue_skills(void) {      /* what the three skills do to you; looked at again before every point */
    for (int k = 0; k < NSKILL; k++) s_eff[k] = skill(k); Gift *g = &g_[0].gift; *g = s_base; g->run *= 1 + .022f * s_eff[SPEED]; g->reach += .02f * s_eff[SPEED]; g->power *= 1 + .016f * s_eff[POWER]; g->serve *= 1 + .014f * s_eff[POWER]; }
static void minis(void);
static void rogue_suit(void) {      /* called when both have been dressed for a match */
    fam_count(); memset(s_gained, 0, sizeof s_gained); s_rogue = R.balls ? 2 : 1; s_cond = R.cond; s_sweet = R.have[I_METRO] ? 1.5f : 1; s_twins = 0; Gift *g = &g_[0].gift; *g = (Gift){ 1, 1, 1, 1, 1, 0 }; if (R.have[I_ARM]) g->reach = .5f; if (R.have[I_BIGR]) g->aim *= 1.34f; if (R.have[I_SPRING]) g->run *= 1.1f; if (R.have[I_BOOTS]) g->run *= .92f; if (R.have[I_STRINGS]) g->power *= 1.08f; s_base = *g; rogue_skills(); minis();
    s_study = s_rogue == 1; s_plays = s_study && M.foe >= BOSS0; if (s_study) mind_of(R.world); if (s_rogue == 2) { s_coach = 1; foe_is(.55f, STEADY); s_h.miss = .03f; g_[1].gift.reach = 0; return; } const int bossy = M.foe >= BOSS0; foe_is(foe_skill(bossy ? N_BOSS : R.trick ? N_TOUGH : N_MATCH), bossy ? BOSS[bossn()].style : style_of(M.foe)); if (bossy) { g_[1].gift.reach = BOSS[bossn()].reach; g_[1].gift.run *= BOSS[bossn()].run; if (bossn() == 5) { g_[1].gift.serve *= 1.12f; g_[1].gift.power *= 1.05f; } if (bossn() == 4) s_quirk = Q_SLICE; if (bossn() == 0) { s_h.miss = .03f; s_h.soft = 1.35f; s_soft = 1.35f; s_h.push = .25f; } if (bossn() == 1) s_twins = 1; } { Gift *o = &g_[1].gift; const float up = R.world + (R.row < 0 ? 0 : R.row) * .14f; o->run *= 1 + GRUN * up; o->power *= 1 + GPOW * up; o->serve *= 1 + GPOW * up; }
    s_mymag = 0; s_lamp = R.have[I_BATTERY] ? lamps() : 0; s_flamp = 0;
#ifdef MOTE_HOST
    if (env("VOLLEY_LAMP", 0)) { s_lamp = env("VOLLEY_LAMP", 0); s_flamp = 9; }
#endif
    s_streak = 0; s_kidt = s_boomt = 0; if (s_cond) s_when += .8f; s_twin.home = 2.3f; s_twin.x = 2.3f; s_twin.z = 12; }
static void feed_ball(void) {      /* the speed drill: the ball goes where you are not, further every time */
    const float to = (s_boxx > 0 ? -1 : 1) * cl(1.3f + (8 - R.balls) * .42f, 0, 4.0f); s_state = PLAY; s_toss = 0; b.y = cl(b.y, .8f, 1.4f); g_[1].x = 0; strike(1, SPIN, to / (HW - WIDE), .1f, 1, 0); g_[1].pose = K_FORE; }
static void rogue_ready(void) { rogue_skills(); s_mymag = s_heavy = s_parrot = s_snow = s_lastshot = 0; s_wind = (R.points & 1 ? 1 : -1) * (3.2f + mote_frand() * 2.6f); if (s_rogue == 2 && R.drill == 1) s_boxx = R.balls & 1 ? -1 : 1;
    g_[0].pips = R.have[I_WSHOE] || s_eff[SPEED] >= PERK2 ? LIGHT : 0; g_[0].stun = g_[1].stun = 0; s_wet.on = 0; s_fooled = 0; s_snap[0] = s_snap[1] = 0; s_magt = 0; s_smash = 0; s_hitz = -12; s_dmg = 0; b.magic = 0; if (s_twins) { s_twin.home = g_[1].x > 0 ? -2.3f : 2.3f; }
    for (int k = 0; k < NSKILL && s_rogue == 1; k++) if (s_gained[k]) { s_gained[k] = 0; static char t[32]; char *p = add(t, SKILLN[k]); *p++ = ' '; num(p, R.lv[k]); s_magn = t; s_magt = 1.6f; sfx(S_LEVEL, 1); break; } }
/* ---- magic */
#define NTARGET 3
static float s_struck[NTARGET];
static const char *lamp_say(int m) { return ITEM[m - 1].name; }
static int first_serve(void) { const int n = M.pts[0] + M.pts[1]; if (R.plus[K_SERVED]) return !s_second; return !s_second && (n == 0 || (n & 1)); }      /* a serve card works on the first of your two points */
static const uint8_t MAGS[NITEM] = { [I_TRAIN] = S_TRAIN, [I_ALARM] = S_TRAIN, [I_BOWL] = S_THUNK, [I_ROO] = S_JUMP, [I_TOP] = S_JUMP, [I_HOME] = S_JUMP, [I_GUM] = S_JUMP, [I_WET] = S_FLY, [I_MOUSE] = S_FLY, [I_GULL] = S_BIRD, [I_PARROT] = S_BIRD, [I_BAT] = S_BIRD, [I_PARA] = S_FLY, [I_SNOW] = S_ICE, [I_SUN] = S_ICE, [I_PIGGY] = S_CASH };
static int magic_for(int w, int shot, int serve) {
    int m = 0; if (s_rogue == 2) return 0; if (w == 0) { if (serve) { if (first_serve()) m = R.slot[K_SERVED]; } else if (R.slot[shot - 1] && s_lamp >= lamps()) { m = R.slot[shot - 1]; s_lamp = R.plus[shot - 1] && lamps() > 1; } }
    else { const int k = foe_magic(); if (k && !serve && ITEM[k - 1].kind == shot - 1) { m = k; s_flamp = 0; } }
    if (m) { s_magn = lamp_say(m); s_magt = 1.3f; LOGF("MAGIC %d %d %d\n", m - 1, w, s_frames); sfx(MAGS[m - 1] ? MAGS[m - 1] : S_BEND, 1); if (w == 0) RS.found[m - 1] = 1; if (w == 0 && m == I_PARA + 1) s_lamp++; if (w == 0 && m == I_DRUM + 1 && s_lamp < lamps()) s_lamp++; if (w == 0 && m == I_PARROT + 1) s_parrot = 1; } return m; }
static int foe_magic(void) { if (s_rogue != 1 || s_flamp < (s_cond == C_MAGIC ? 2 : R.world < 2 ? 4 : 3)) return 0; if (M.foe >= BOSS0) return BOSS[bossn()].trick[(M.pts[0] + M.pts[1] + s_rally / 6) & 3]; return R.trick; }
static void goal_step(int need) {      /* one step nearer to the goal of this match */
    if (R.goaldone || ++R.goaln < need) return; R.goaldone = 1; train_(R.goalskill, R.have[I_CLOVER] ? 2 : 1); s_gained[R.goalskill] = 0; s_magn = "GOAL REACHED!"; s_magt = 1.8f; applaud(.8f); sfx(S_LEVEL, 1); }
static void rogue_hit(int w, float q) {      /* every stroke, once the ball is on its way */
    if (b.magic == I_SNAP + 1) s_snap[1 - w] = 1;
    if (w == 0) { s_mymag = b.magic; if (b.serve) { if (b.shot == FLAT && q > .8f) xp(POWER, 1.5f); } else if (q > .7f) { const float n = q > .95f ? 2 : 1; if (b.shot == FLAT) xp(POWER, n * 1.8f); if (b.shot == SPIN) xp(SPINS, n * .55f); if (b.shot == SLICE) xp(SPINS, n * 1.1f); } if (q > .95f && !b.serve && R.goal == G_CLEAN) goal_step(6); s_hitz = g_[0].z; s_smash = g_[0].pose == K_OVER && !b.serve; if (q > .95f && !b.magic && s_lamp < lamps() && s_rogue == 1) { s_lamp = s_cond == C_MAGIC ? lamps() : s_lamp + 1; sfx(s_lamp >= lamps() ? S_READY : S_LAMP, 1); if (s_lamp >= lamps()) { if (R.slot[0] | R.slot[1] | R.slot[2] | R.slot[3]) { s_magn = "TRICKS READY!"; s_magt = 1.1f; } } } s_decoy = b.x; s_fooled = b.magic == I_TWIN + 1 && mote_frand() < .75f; if (R.have[I_LOOSE] && !R.slipped && s_rally > 3 && mote_frand() < .3f) { R.slipped = 1; g_[1].stun = .8f; s_magn = "LOOSE BALL!"; s_magt = 1.3f; sfx(S_BEND, .8f); }
        if (s_twins) { float x, z; Ball c = b; land(&c, &x, &z); if (fabsf(x - s_twin.x) < fabsf(x - g_[1].x)) { const float a = g_[1].x, d = g_[1].z; g_[1].x = s_twin.x; g_[1].z = s_twin.z; s_twin.x = a; s_twin.z = d; g_[1].vx = g_[1].vz = 0; } s_twin.home = g_[1].x > s_twin.x ? -2.6f : 2.6f; } }
    else { s_flamp++; s_decoy = b.x; } }
static void rogue_tick(void) {      /* a step of what only the roguelike has */
    if (s_state == PLAY && s_rogue == 1) { static float far_; far_ += (fabsf(g_[0].vx) + fabsf(g_[0].vz) * .5f) * STEP; if (far_ > 10) { far_ -= 10; xp(SPEED, 1.0f); } } if (s_magt > 0) s_magt -= STEP; if (s_kidt > 0) s_kidt -= STEP; if (s_boomt > 0) s_boomt -= STEP; if (b.live && !b.bounces) s_decoy -= b.vx * STEP; for (int i = 0; i < NTARGET; i++) if (s_struck[i] > 0) s_struck[i] -= STEP * .8f;
    if (s_twins) { const float d = s_twin.home + (b.live && b.by == 0 ? 0 : s_wantx * TLEAN) - s_twin.x, dz = 12 - s_twin.z, v = cl(d * 4, -5, 5); s_twin.vx = v; s_twin.x += v * STEP; s_twin.z += cl(dz * 4, -4, 4) * STEP; s_twin.stride += fabsf(v) * STEP; } }
static void rogue_react(void) { float x, z; if (b.magic == I_SUN + 1 || b.magic == I_HAT + 1) s_react = fmaxf(s_react, land(&b, &x, &z) * .93f); }      /* it cannot run for what it cannot see */
static int hidden(void) { return b.live && !b.bounces && (b.magic == I_SUN + 1 || b.magic == I_HAT + 1) && b.by == 1; }
static int saved_out(void) { if (!rg(I_WHISTLE) || R.whistle) return 0; R.whistle = 1; s_magn = "THE UMPIRE SAYS: IN!"; s_magt = 1.4f; sfx(S_SAY, 1); return 1; }
static int kid_has_it(void) {
    if (!rg(I_KID) || R.kidused || b.serve || b.netted) return 0; R.kidused = 1; s_kidt = 1.2f; s_kidx = cl(b.x, -6, 6); s_kidz = cl(b.z, -14, -4); b.x = s_kidx; b.z = s_kidz; b.y = .6f; s_magn = "THANKS, KID!"; s_magt = 1.4f; const Guy k = g_[0]; const int l = s_lamp; strike(0, LOB, 0, .6f, .94f, 0); s_lamp = l; b.magic = 0; g_[0] = k; g_[0].past = 0; g_[0].arm = 0; s_react = s_h.react; sfx(S_BLINK, 1); return 1; }
static void rogue_bounce(void) {      /* the ball has come down */
    if (b.bounces != 1) return; const int o = 1 - b.by; Guy *p = &g_[o]; const float d = sqrtf((p->x - b.x) * (p->x - b.x) + (p->z - b.z) * (p->z - b.z));
    if (b.magic == I_WET + 1) { s_wet.on = 1; s_wet.x = b.x; s_wet.z = b.z; s_wet.r = 2.9f; sfx(S_WET, 1); } if (b.magic == I_SNOW + 1 && o) { s_snow = 1; sfx(S_ICE, 1); } if (b.magic == I_COCO + 1) { s_boomt = .6f; s_boomx = b.x; s_boomz = b.z; puff(b.x, b.z, 12, 4, C(150, 100, 60)); sfx(S_THUNK, 1.2f); mote->rumble(.6f, 120); if (d < 4.2f) { p->stun = o ? .95f : .6f; p->vx = (p->x > b.x ? 1 : -1) * 3; } }
    if (s_fooled) { s_fooled = 0; s_plan = 0; } }
static int s_gun;      /* how fast the last stroke was */
static const struct { float x, z, r; uint8_t v; } TARGETS_[2][NTARGET] = { { { -2.4f, 6.2f, 1.45f, 1 }, { 2.5f, 7.6f, 1.15f, 2 }, { -2.6f, 9.7f, .85f, 3 } }, { { 0, 8.2f, 1.5f, 1 }, { -3.3f, 6.8f, 1.15f, 2 }, { 3.5f, 6.0f, .95f, 3 } } };
#define TARGET TARGETS_[R.drill == 3] 
static void target_ball(void) {      /* a ball of target practice or of a drill has come down on the other side */
    int v = 0; const int in_ = fabsf(b.x) < HW + .08f && b.z > 0 && b.z < HL + .08f; if (R.drill == 1) v = in_ ? g_[0].lastq < 1 ? 1 : g_[0].lastq : 0; else if (R.drill == 2) { v = in_ ? s_gun >= GUN[2] ? 3 : s_gun >= GUN[1] ? 2 : s_gun >= GUN[0] : 0; } else if (R.drill == 3 && b.shot != SPIN && b.shot != SLICE) v = 0; else for (int i = 0; i < NTARGET; i++) { const float dx = b.x - TARGET[i].x, dz = b.z - TARGET[i].z; if (dx * dx + dz * dz < TARGET[i].r * TARGET[i].r && TARGET[i].v > v) { v = TARGET[i].v; s_struck[i] = 1; } }
    s_state = POINT; s_when = s_time; s_calls++; s_winner = v ? 0 : 1; s_line[0] = 0; s_ace = 0; R.hits += v; if (v) { char *p = add(s_call, "+"); num(p, v); applaud(.3f); s_cheer = .3f + v * .25f; } else { call_(!in_ ? "OUT" : R.drill == 2 ? "TOO SLOW" : R.drill == 3 && b.shot != SPIN && b.shot != SLICE ? "NO SPIN" : "MISSED"); ohh(.4f); } if (R.drill == 2 && in_) { char *p = num(s_line, s_gun); add(p, " KM/H"); } }
/* ---- hearts */
static int s_sound; static void rogue_point(int win, int why) { s_sound = 0;      /* a point is over: what it costs */
    if (win == 0) { int d = 1; const char *t = 0; if (why == WHY_ACE && R.have[I_ACE]) { d += 2; t = "ACE OF HEARTS"; } if (why == WHY_WIN && s_smash && R.have[I_HAMMER]) { d += 2; t = "HAMMER"; } if (s_rally > 8 && R.have[I_MEDAL]) { d++; t = "MARATHON"; } if (s_hitz > -6.6f && !b.serve && R.have[I_NET]) { d++; t = "NET HUNTER"; } if (why == WHY_WIN && b.shot == SLICE && !b.serve && R.have[I_GLOVE]) { d++; t = "VELVET GLOVE"; } if (why == WHY_WIN && (b.shot == FLAT) && !b.serve && s_eff[POWER] >= PERK2) { d++; if (!t) t = "POWER"; }
        const int g = R.goal, fin = why == WHY_WIN && !b.serve; if ((g == G_ACE && why == WHY_ACE) || (g == G_NETP && s_hitz > -6.6f && !b.serve) || (g == G_SLICEP && fin && b.shot == SLICE) || (g == G_LOBP && fin && b.shot == LOB) || (g == G_RALLY && s_rally >= 8) || (g == G_TRICKP && s_mymag) || (g == G_SMASHP && why == WHY_WIN && s_smash) || (g == G_DROPP && fin && s_dropw)) goal_step(1); if (s_cond == C_GOLD) { R.money += 4; s_sound = S_CASH; } if (g == G_ROW) goal_step(3); if (g == G_FLATP && fin && b.shot == FLAT) goal_step(2);
        if (s_mymag == I_PIGGY + 1) { R.money += 12; strcpy(s_line, "THE PIGGY BANK PAYS $12"); } if (s_mymag == I_BAT + 1) { heal(1); strcpy(s_line, "THE BAT BRINGS A HEART"); } if (s_mymag && R.have[I_DOMINO]) s_lamp = lamps(); if (R.have[I_DEATH]) d++; if (s_cond == C_DOUBLE) d *= 2; s_dmg = d; if (d > 1) { char *p = add(s_line, t ? t : s_cond == C_DOUBLE ? "ALL OR NOTHING" : "SUDDEN DEATH"); p = add(p, ": "); p = num(p, d); add(p, " HEARTS"); }
        if (++s_streak >= 3 && R.have[I_WATCH]) { s_streak = 0; heal(1); s_magn = "ONE HEART BACK"; s_magt = 1.5f; } if (s_rally > 6 && R.have[I_MEGA]) s_lamp = lamps(); if (R.have[I_CAP] && (why == WHY_WIN || why == WHY_ACE)) R.money += 3; }
    else { s_streak = 0; if (R.goal == G_ROW && !R.goaldone) R.goaln = 0; s_dmg = (1 + R.have[I_DEATH]) * (s_cond == C_DOUBLE ? 2 : 1); if (R.have[I_LET] && !R.let_) { R.let_ = 1; s_dmg = 0; strcpy(s_line, "LET! IT DOES NOT COUNT"); } } }
static void rogue_done(int won);
static void rogue_next(void) {      /* after the call */
    const int w = s_winner; if (s_rogue == 2) { M.server = 1; if (--R.balls == 0) { R.balls = 0; rogue_done(1); return; } ready(); s_server = 1; return; }
    M.pts[w]++; R.points++; if (w == 0) R.fh = (int8_t)(R.fh - s_dmg); else R.hearts = (uint8_t)(R.hearts > s_dmg ? R.hearts - s_dmg : 0);
    if (!R.hearts && R.have[I_TOWEL] && !R.towel) { R.towel = 1; R.hearts = 4; s_magn = "MEDICAL TIMEOUT!"; }
    if (R.fh <= 0 || !R.hearts) { rogue_done(R.fh <= 0); return; } if ((M.pts[0] + M.pts[1]) & 1) s_server ^= 1;
    if (M.foe == BOSS0 + 3) { int l; const int v = final_court(&l); if (v != M.venue) { M.venue = v; M.light = l; venue(v, l); s_pany = -40; } } ready(); }
static void awards_rogue(int won, int kind);
static void rogue_done(int won) {
    if (s_plays) { m_->h.met[R.world]++; m_->h.beat[R.world] += !won; } if (s_study) mind_save();
    const int kind = kind_at(R.row, R.col); M.on = 0; s_state = RESULT; s_when = s_time; s_t = 0; b.live = 0; s_matchwon = won; s_cheer = won ? 2 : 1; s_flowpage = 0; s_party = kind == N_TRAIN || kind == N_TARGETS ? -1 : 0; s_big = won && kind == N_BOSS && R.world == 3 ? 2 : 1; if (s_party < 0) sfx(S_GAME, 1); else { sfx(won ? kind == N_BOSS ? S_WON : S_SET : S_BEATEN, 1); applaud(won ? 1.6f : 1); } s_gain = 0; s_beat = 0; R.matches++;
    if (kind == N_TRAIN) { R.medal = (uint8_t)medal_(R.drill - 1, R.hits); train_(R.drill - 1, R.medal); memset(s_gained, 0, sizeof s_gained); R.stage = ST_MAP; run_save(); return; }
    if (kind == N_TARGETS) { s_gain = R.hits * 3; if (R.have[I_CHILLI]) s_gain *= 2; if (R.have[I_LENS]) s_gain *= 3; R.money += (uint16_t)s_gain; if (R.hits >= 6) { picks(0, 0); R.stage = ST_PICK; } else R.stage = ST_MAP; run_save(); return; }
    if (won) { s_gain = 12 + R.world * 4 + (kind == N_TOUGH ? 14 : kind == N_STRANGE ? 10 : kind == N_BOSS ? 40 : 0); if (R.have[I_CHILLI]) s_gain *= 2; if (R.have[I_LENS]) s_gain *= 3; if (R.bet) { s_gain += 60; R.bet = 0; } R.money += (uint16_t)s_gain; s_beat = 2; if (kind == N_BOSS) { R.max += 2; s_beat = R.max; } if (full_set(F_PICNIC)) s_beat += 2; heal(s_beat); picks(kind == N_BOSS ? RARE : kind == N_TOUGH ? UNCOMMON : 0, 0); R.stage = ST_PICK; if (kind == N_BOSS && R.world == 3) { R.stage = ST_OVER; R.on = 2; RS.wins++; if (R.heat >= RS.heat && RS.heat < NHEAT) RS.heat = (uint8_t)(R.heat + 1); } if (kind == N_BOSS) RS.beaten |= (uint8_t)(1 << bossn()); }
    else { R.stage = ST_OVER; R.on = 3; } if (R.on > 1) { if (stops() > RS.best) RS.best = (uint16_t)stops(); rs_save(); } if (kind == N_BOSS) rs_save(); awards_rogue(won, kind); run_save(); }
static void stop_over(void) {      /* on to the map: the tickets are paid, and after a boss comes the next world */
    if (R.have[I_TICKET]) R.money += 6; R.stage = ST_MAP; if (R.row >= ROWS) { R.world++; R.row = -1; R.col = 0; web_make(); } if (stops() > RS.best) { RS.best = (uint16_t)stops(); rs_save(); } run_save(); }
static int price(int i) { static const uint8_t P[3] = { 32, 48, 75 }; const int p = P[ITEM[i].rare] + R.world * 4; return R.heat > 2 ? p * 3 / 2 : p; }
static void stop_enter(int c) {      /* go there */
    R.row++; R.col = (int8_t)c; s_rr = rh(R.row * 8 + c, 77); const int k = kind_at(R.row, c); if (k <= N_TARGETS || k == N_BOSS) { rogue_match(k, 1); return; } if (k == N_SHOP) { R.stage = ST_SHOP; R.sold = 0; for (int i = 0; i < 3; i++) R.shop[i] = (uint8_t)offer(i == 2, 0, R.shop, i); } if (k == N_TRAIN) R.stage = ST_TRAIN; if (k == N_REST) R.stage = ST_REST; if (k == N_EVENT) { R.stage = ST_EVENT; for (int t = 0; t < 30; t++) { R.event = (uint8_t)rr(NEVENT); if ((R.event == EV_CHILD && R.have[I_KID]) || R.event + 1 == R.seen) continue; break; } R.seen = (uint8_t)(R.event + 1); }
#ifdef MOTE_HOST
    if (env("VOLLEY_EVENT", -1) >= 0) R.event = (uint8_t)env("VOLLEY_EVENT", -1);
#endif
    run_save(); }
/* what an answer to an event does; o: what is told afterwards. Returns a card + 1, if one was given */
static int event_do(int yes, char *o) {
    int k = 0; char *p = o; *o = 0; if (yes) switch (R.event) {
        case EV_CHILD: take(I_KID); k = I_KID + 1; add(p, "A VERY PROUD BALL KID."); break; case EV_RAIN: heal(4); add(p, "YOU WAKE UP LIKE NEW."); break; case EV_CANNON: if (R.hearts < 4) { add(p, "YOU ARE TOO TIRED FOR IT."); break; } R.hearts -= 2; k = offer(RARE, 0, R.pick, 0) + 1; take(k - 1); add(p, "YOUR LEGS HURT, BUT..."); break;
        case EV_BERRIES: if (R.money < 15) { add(p, "YOU DO NOT HAVE $15."); break; } R.money -= 15; heal(5); add(p, "SWEET, RED AND COLD."); break; case EV_PAPER: if (R.money < 30) { add(p, "YOU DO NOT HAVE $30."); break; } R.money -= 30; R.bet = 1; add(p, "WIN IT AND GET $60."); break; case EV_FANS: heal(3); add(p, "THEY CHEER YOU ON."); break;
        case EV_LOCKER: { int n = 0, at = -1; for (int i = 0; i < NITEM; i++) if (has_card(i) && ITEM[i].kind != K_CURSE && ITEM[i].rare < RARE && !rr(++n)) at = i; if (at < 0) { add(p, "YOU HAVE NOTHING TO SWAP."); break; } if (ITEM[at].kind <= K_SERVED) { R.slot[ITEM[at].kind] = 0; R.plus[ITEM[at].kind] = 0; } else R.have[at] = 0; fam_count(); k = offer(ITEM[at].rare + 1, 0, R.pick, 0) + 1; take(k - 1); p = add(p, "FOR "); add(p, ITEM[at].name); break; }
        case EV_LOST: if (rr(100) < 62) { k = offer(0, 0, R.pick, 0) + 1; take(k - 1); add(p, "GOT IT!"); } else { R.hearts = (uint8_t)(R.hearts > 2 ? R.hearts - 2 : 1); add(p, "A MOUSETRAP! 2 HEARTS LOST."); } break; case EV_PHYSIO: if (R.money < 35) { add(p, "YOU DO NOT HAVE $35."); break; } R.money -= 35; R.max += 2; heal(2); add(p, "TWO MORE HEARTS, FOR GOOD."); break;
        case EV_DOG: train_(SPEED, 2); if (R.hearts > 1) R.hearts--; add(p, "IT WAS FASTER. SPEED +2."); break; case EV_LEGEND: train_(SPINS, 2); add(p, "'BETTER. SPIN +2, I WOULD SAY.'"); break; case EV_STRINGER: if (R.money < 25) { add(p, "YOU DO NOT HAVE $25."); break; } R.money -= 25; train_(POWER, 2); add(p, "THEY SING! POWER +2."); break;
        case EV_NIGHT: R.money += 45; R.hearts = (uint8_t)(R.hearts > 2 ? R.hearts - 2 : 1); add(p, "$45 SAVED. 2 HEARTS LOST."); break; case EV_BUYER: { int n = 0, at = -1; for (int i = 0; i < NITEM; i++) if (has_card(i) && ITEM[i].kind != K_CURSE && !rr(++n)) at = i; if (at < 0) { add(p, "YOU HAVE NOTHING TO SELL."); break; } if (ITEM[at].kind <= K_SERVED) { R.slot[ITEM[at].kind] = 0; R.plus[ITEM[at].kind] = 0; } else R.have[at] = 0; fam_count(); R.money += 70; p = add(p, "SOLD: "); add(p, ITEM[at].name); break; }
        case EV_TELLER: if (R.money < 20) { add(p, "YOU DO NOT HAVE $20."); break; } R.money -= 20; if (rr(100) < 45) { k = offer(RARE, 0, R.pick, 0) + 1; take(k - 1); add(p, "IT WAS A TROPHY!"); } else add(p, "IT WAS A TEAPOT."); break;
        default: { int c = I_BOOTS; for (int i = 0; i < 4 && R.have[c]; i++) c = I_DEATH + (c - I_DEATH + 1) % 4; R.money += 60; if (!R.have[c]) { take(c); k = c + 1; } add(p, "$60, AND THIS:"); } }
    else switch (R.event) { case EV_CHILD: R.money += 30; add(p, "THEY GIVE YOU $30."); break; case EV_RAIN: k = offer(0, 0, R.pick, 0) + 1; take(k - 1); add(p, "TIME WELL SPENT."); break; case EV_BERRIES: if (rr(2)) { heal(2); add(p, "YOU GET THE LAST FIVE: 2 HEARTS"); } else { R.hearts = (uint8_t)(R.hearts > 1 ? R.hearts - 1 : 1); add(p, "THEY WERE GREEN. 1 HEART LOST."); } break; case EV_FANS: R.money += 25; add(p, "$25. THEY LOOK SAD, THOUGH."); break; case EV_PHYSIO: heal(2); add(p, "IT HAS A SMILEY ON IT."); break; case EV_DOG: heal(2); add(p, "YOU SIT IN THE GRASS A WHILE."); break; case EV_LEGEND: heal(3); add(p, "IT WAS A VERY LONG FINAL."); break; case EV_NIGHT: if (R.money < 20) { add(p, "YOU DO NOT HAVE $20."); break; } R.money -= 20; heal(4); add(p, "EIGHT HOURS OF SLEEP."); break; default: add(p, "YOU WALK ON."); }
    run_save(); return k; }
