/* The rules of ThumbAtro. From the first game (games/thumbatro/src/game.c): the deck, the thirteen hands, the bonuses, what each card does. New in 2.3: coins for a won round, and six kinds of pack to buy with them.
 * Three things that the MicroPython original had and the first Mote version had lost are back: the rules of the card under the finger are written on the screen, a joker can be thrown away while a pack is open, and the suit and rank tarots pick their cards by chance. */

/* ---- chance (xorshift32) ---- */
static uint32_t s_rng = 0xC0FFEEu;
static uint32_t rnd(void) { uint32_t x = s_rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return s_rng = x; }
static int randint(int a, int b) { return a + (int)(rnd() % (uint32_t)(b - a + 1)); }      /* both ends count */
static float rndf(void) { return (float)(rnd() >> 8) / 16777216.0f; }
static int wchoice(const float *w, int n) { float t = 0; for (int i = 0; i < n; i++) t += w[i]; float r = rndf() * t, u = 0; for (int i = 0; i < n; i++) { if (u + w[i] >= r) return i; u += w[i]; } return n - 1; }

/* ---- cards ---- */
typedef enum { M_NONE, M_BASE, M_MULT, M_RARE, M_WILD, M_STEEL, M_COIN, M_FACE, M_ACE, M_FIB, M_NONFACE, M_EVEN, M_ODD } ModType;
typedef struct { uint8_t type, once; int16_t base, mult; } Mod;
typedef enum { CK_NORMAL, CK_JOKER, CK_TAROT_RANK, CK_TAROT_SUIT, CK_TAROT_UPRANK, CK_UPGRADE } CardKind;
typedef struct {
    uint8_t kind, rank_x, suit_y, rarity;               /* rank_x 0 ace, 1 two .. 12 king; suits: hearts, spades, diamonds, clubs; rarity 0 common 1 uncommon 2 rare */
    Mod mod;
    uint8_t param_rank, param_suit, level_bonus, hand_type;      /* tarots and upgrades */
} Face;                                                 /* everything that is saved */
typedef struct {
    Face f; uint8_t selected; int16_t id;               /* id: place in the collection */
    float x, y, tx, ty, wait, turn, bump;               /* top left, where it is going, seconds before it moves, 0 face down .. 1 face up, a jump when it scores */
} Card;
#define MAXCOL 200
#define MAXHAND 8
static const char *const HAND_NAMES[13] = { "Flush Five", "Flush House", "Five of a Kind", "Royal Flush", "Straight Flush", "Four of a Kind", "Full House", "Flush", "Straight", "Three of a Kind", "Two Pair", "One Pair", "High Card" };
static const uint8_t HAND_BASE[13] = { 160, 140, 120, 100, 100, 60, 40, 35, 30, 30, 20, 10, 5 }, HAND_MULT[13] = { 16, 14, 12, 10, 8, 7, 4, 4, 4, 3, 2, 2, 1 };

static struct {
    Face  col[MAXCOL]; int ncol;                        /* the player's deck */
    int16_t deck[MAXCOL]; int ndeck, draw_ptr;          /* shuffled; drawn from the front */
    Card  hand[MAXHAND + 1]; int nhand;
    Card  jokers[3]; int njok;
    Card  booster[8]; int nboost;
    Card  played[5]; int nplayed;
    int   hand_lvl[13];
    int   score, target, hands_played, discard_limit, round, best_hand, best_type, extra_booster;
    int   coins, coin_cards, offer[3], renewed, shop, ptype, keep;      /* coin_cards: played this round; offer: the packs on the table, -1 sold; ptype, keep: the pack that is open */
    /* new in 2.4 (duel.inc): the table rule and the next one, each with its suits; which rules have been; every third round an opponent */
    int   rule, rsuit, next_rule, next_suit, used, order;
    int   duel, opp_turns, opp_score, opp_mult, opp_hand, opp_last, move, m1, m2, seen, opp_seen, last_type;      /* m1, m2: a suit, a hand, or the cards that the move is about (places in the collection) */
} g;

static int rankval_x(int rx) { return rx == 0 ? 14 : rx + 1; }
static int rankval(const Card *c) { return rankval_x(c->f.rank_x); }
static Card mk_card(Face f) { Card c; memset(&c, 0, sizeof c); c.f = f; c.id = -1; c.turn = 1; return c; }
static Face mk_normal(int rank_x, int suit_y) { Face f; memset(&f, 0, sizeof f); f.rank_x = (uint8_t)rank_x; f.suit_y = (uint8_t)suit_y; return f; }

static int cond(int t, int rv) {
    switch (t) {
        case M_FACE:    return rv > 10 && rv < 14;
        case M_ACE:     return rv == 14;
        case M_FIB:     return rv == 2 || rv == 3 || rv == 5 || rv == 8 || rv == 13;
        case M_NONFACE: return rv <= 10;
        case M_EVEN:    return rv % 2 == 0;
        case M_ODD:     return rv % 2 != 0;
        default:        return 1;
    }
}
/* what a card's own bonus is worth now */
static void card_bonus(const Card *card, const Card *const *sel, int nsel, int in_sel, int in_hand, int *ob, int *om) {
    const Mod *m = &card->f.mod; *ob = *om = 0; const int is_joker = card->f.kind == CK_JOKER;
    if (m->type == M_WILD || m->type == M_COIN || m->type == M_NONE) return;
    if (m->type == M_STEEL) { if (in_hand) { *ob = m->base; *om = m->mult; } return; }
    if (!is_joker && !in_sel) return;
    if (m->once || !is_joker) { *ob = m->base; *om = m->mult; return; }
    for (int i = 0; i < nsel; i++) if (cond(m->type, rankval(sel[i]))) { *ob += m->base; *om += m->mult; }
}

/* ---- which hand is it ---- */
enum { RL_NONE, RL_SUITS, RL_COURT, RL_LOW, RL_FLUSH, RL_FOUR, RL_SMALL, RL_KEEP, RL_FIRST, RL_VARY, RL_THREE, RL_FIVE, RL_JOKERS, NRULE };
static int is_straight(const int *rv, int n) {          /* n cards that follow each other, all of them */
    int s[5]; memcpy(s, rv, sizeof(int) * (unsigned)n);
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (s[j] < s[i]) { int t = s[i]; s[i] = s[j]; s[j] = t; }
    for (int i = 1; i < n; i++) if (s[i] == s[i - 1]) return 0;
    if (s[n - 1] - s[0] == n - 1) return 1;
    if (s[n - 1] != 14) return 0; for (int i = 0; i < n - 1; i++) if (s[i] != 2 + i) return 0; return 1;      /* the ace below the two */
}
static int is_flush(const Card *const *sel, int nsel) {
    int suit = -1; for (int i = 0; i < nsel; i++) if (sel[i]->f.mod.type != M_WILD) { if (suit < 0) suit = sel[i]->f.suit_y; else if (sel[i]->f.suit_y != suit) return 0; }
    return 1;
}
static int score_hand(const Card *const *sel, int nsel, int *obase, int *omult) {
    int rv[5]; for (int i = 0; i < nsel && i < 5; i++) rv[i] = rankval(sel[i]);
    int cnt[15] = { 0 }; for (int i = 0; i < nsel; i++) cnt[rankval(sel[i])]++;
    int n3 = 0, n4 = 0, n5 = 0, pairs = 0; for (int r = 2; r <= 14; r++) { pairs += cnt[r] == 2; n3 |= cnt[r] == 3; n4 |= cnt[r] == 4; n5 |= cnt[r] >= 5; }
    int flush = nsel == 5 && is_flush(sel, 5), straight = nsel == 5 && is_straight(rv, 5), both = flush && straight;
    if (g.rule == RL_FOUR && nsel >= 4 && !both) for (int out = nsel == 5 ? 4 : -1; out >= (nsel == 5 ? 0 : -1); out--) {      /* any four of them will do */
        const Card *q[4]; int v[4], k = 0; for (int i = 0; i < nsel; i++) if (i != out && k < 4) { q[k] = sel[i]; v[k++] = rv[i]; }
        const int f = is_flush(q, 4), s = is_straight(v, 4); flush |= f; straight |= s; both |= f && s; }
    /* only 10 J Q K A, all five of one suit (a wild card counts as any): with four of one suit under the four-card rule it is a Straight Flush */
    const int royal = nsel == 5 && is_flush(sel, 5) && cnt[10] && cnt[11] && cnt[12] && cnt[13] && cnt[14];
    const int ok[13] = { flush && n5, flush && n3 && pairs, n5, royal, both, n4, n3 && pairs, flush, straight, n3, pairs == 2, pairs > 0, 1 };
    int k = 0; while (!ok[k]) k++;
    *obase = HAND_BASE[k] + g.hand_lvl[k] * 10; *omult = HAND_MULT[k] + g.hand_lvl[k]; return k;
}

/* ---- the deck ---- */
static void deck_build(void) {
    g.ndeck = g.ncol; for (int i = 0; i < g.ncol; i++) g.deck[i] = (int16_t)i;
    for (int i = g.ndeck - 1; i > 0; i--) { int j = randint(0, i); int16_t t = g.deck[i]; g.deck[i] = g.deck[j]; g.deck[j] = t; }
    g.draw_ptr = 0;
}
static int deck_left(void) { return g.ndeck - g.draw_ptr; }

/* ---- booster packs ---- */
static Face mk_joker(int rarity) {
    Face f; memset(&f, 0, sizeof f); f.kind = CK_JOKER; f.rarity = (uint8_t)rarity; static const uint8_t K[6] = { M_EVEN, M_ODD, M_FIB, M_ACE, M_NONFACE, M_FACE }; Mod m = { 0, 0, 0, 0 };
    if (rarity == 0) { const float w[6] = { .3f, .3f, .3f, .2f, .2f, .2f }; m.type = K[wchoice(w, 6)]; m.base = (int16_t)randint(10, 20); }
    else if (rarity == 1) {
        const float w[9] = { .15f, .15f, .15f, .15f, .15f, .15f, .15f, .25f, .15f }; const int k = wchoice(w, 9);
        if (k < 6) { m.type = K[k]; m.mult = (int16_t)randint(1, 3); }
        else if (k == 6) { m.type = M_BASE; m.base = (int16_t)randint(10, 20); m.once = 1; }
        else if (k == 7) { m.type = M_MULT; m.mult = (int16_t)randint(1, 4); m.once = 1; }
        else { m.type = M_RARE; m.base = (int16_t)randint(10, 20); m.mult = (int16_t)randint(1, 3); m.once = 1; }
    } else {
        const float w[7] = { .15f, .15f, .15f, .15f, .15f, .15f, .15f }; const int k = wchoice(w, 7);
        if (k < 6) { m.type = K[k]; m.base = (int16_t)randint(5, 10); m.mult = (int16_t)randint(1, 3); }
        else { m.type = M_RARE; m.base = (int16_t)randint(20, 50); m.mult = (int16_t)randint(3, 5); m.once = 1; }
    }
    f.mod = m; return f;
}
enum { GK_JOKER, GK_WILD, GK_TAROT, GK_BONUS, GK_UPGRADE, GK_STEEL, GK_COIN, GK_PLAIN, GK_RARE };
static Face gen_kind(int t) {
    if (t == 0) { const float jw[3] = { .6f, .3f, .1f }; return mk_joker(wchoice(jw, 3)); }
    if (t == 2) {
        const float tt[3] = { .5f, .3f, .2f }, rr[2] = { .7f, .3f }; const int k = wchoice(tt, 3), lvl = wchoice(rr, 2) ? 4 : 2;
        Face f; memset(&f, 0, sizeof f); f.level_bonus = (uint8_t)lvl; f.rarity = lvl > 2 ? 2 : 0;
        if (k == 0) { f.kind = CK_TAROT_RANK; f.param_rank = (uint8_t)randint(0, 12); }
        else if (k == 1) { f.kind = CK_TAROT_SUIT; f.param_suit = (uint8_t)randint(0, 3); }
        else { f.kind = CK_TAROT_UPRANK; f.param_rank = (uint8_t)randint(1, 12); }
        return f;
    }
    if (t == 4) {
        Face f; memset(&f, 0, sizeof f); f.kind = CK_UPGRADE; const float hw[13] = { 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 4 }, rr[2] = { .7f, .3f };
        f.hand_type = (uint8_t)wchoice(hw, 13); f.level_bonus = wchoice(rr, 2) ? 2 : 1; f.rarity = f.level_bonus > 1 ? 2 : 0; return f;
    }
    Face f; memset(&f, 0, sizeof f); 
    if (t == GK_BONUS || t == GK_RARE) {
        const float bw[3] = { .7f, .2f, .1f }; const int r = t == GK_RARE ? 2 : wchoice(bw, 3); f = mk_normal(randint(0, 12), randint(0, 3));
        if (r == 0) { f.mod.type = M_BASE; f.mod.base = (int16_t)randint(5, 20); }
        else if (r == 1) { f.mod.type = M_MULT; f.mod.mult = (int16_t)randint(2, 4); }
        else { f.mod.type = M_RARE; f.mod.base = (int16_t)randint(10, 20); f.mod.mult = (int16_t)randint(2, 5); }
        return f;
    }
    f = mk_normal(randint(0, 12), randint(0, 3));
    if (t == 1) f.mod.type = M_WILD; else if (t == 5) { f.mod.type = M_STEEL; f.mod.base = (int16_t)randint(10, 100); } else if (t == 6) f.mod.type = M_COIN;
    return f;
}
/* The packs on the table after a won round. Every coin card played puts one card more into the next pack that is bought. */
enum { PK_PLAIN, PK_FOOLS, PK_FOUNDRY, PK_WORKSHOP, PK_DIP, PK_VAULT, NPACK };
static const struct { const char *name, *what; uint8_t price, n, keep; } PACKS[NPACK] = {
    { "Card Pack", " playing cards, most of them bonus cards. Keep up to 2.", 3, 5, 2 },
    { "Joker Pack", " jokers. Keep 1.", 6, 3, 1 },
    { "Special Pack", " cards: Steel, Wild, Coin or Rare. Keep up to 2.", 6, 4, 2 },
    { "Boost Pack", " cards that improve your deck or your poker hands. Use up to 2.", 5, 4, 2 },
    { "Mixed Pack", " cards of any kind, jokers too. Keep up to 2.", 6, 5, 2 },
    { "Rare Pack", " rare cards, at least 1 of them a joker. Keep 1.", 12, 3, 1 },
};
static Face pack_card(int p, int i) {
    static const float W[5][9] = {      /* joker, wild, tarot, bonus, better hand, steel, coin, plain, rare */
        { 0, .12f, 0, .68f, 0, 0, 0, .20f, 0 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, .22f, 0, 0, 0, .34f, .20f, 0, .24f }, { 0, 0, .55f, 0, .45f, 0, 0, 0, 0 }, { .15f, .1f, .1f, .25f, .1f, .1f, .1f, .1f, 0 } };
    if (p == PK_VAULT) { if (i == 0) return mk_joker(2); if (i & 1) { Face f = gen_kind(GK_RARE); f.mod.base = (int16_t)(f.mod.base + 15); f.mod.mult = (int16_t)(f.mod.mult + 2); return f; } Face f; do f = gen_kind(rnd() & 1 ? GK_TAROT : GK_UPGRADE); while (f.rarity != 2); return f; }
    return gen_kind(wchoice(W[p], 9));
}
static int pack_count(int p) { const int n = PACKS[p].n + g.extra_booster; return n > 7 ? 7 : n; }
static int target_step(int round) { return 500 + (round > 4 ? 115 * (round - 4) : 0); }      /* how much more the given round asks than the one before */
static int renew_price(void) { return 1 + g.renewed; }
/* three different packs; the dear one comes a little less often */
static void shop_fill(void) { float w[NPACK] = { 1, 1, 1, 1, 1, .8f }; for (int i = 0; i < 3; i++) { const int k = wchoice(w, NPACK); g.offer[i] = k; w[k] = 0; } }
/* what a won round pays: line 0 the win, 1 hands left, 2 discards left, 3 twice the target, 4 coin cards played */
static int hands_of(int rule) { return rule == RL_THREE ? 3 : rule == RL_FIVE ? 5 : 4; }
static int discards_of(int rule) { return rule == RL_THREE ? 6 : rule == RL_FIVE ? 2 : 4; }
static int need(void) { return g.duel ? g.opp_score + 1 : g.target; }      /* the score that wins this round */
static int pay(int line) { switch (line) { case 0: return g.duel ? 5 : 3; case 1: return hands_of(g.rule) - g.hands_played; case 2: return g.discard_limit; case 3: return g.score >= 2 * need() ? 2 : 0; default: return g.coin_cards; } }
static int pay_all(void) { int n = 0; for (int i = 0; i < 5; i++) n += pay(i); return n; }

/* takes up to n cards that fit, by chance; how = 0 removes them, 1 moves them up a rank */
static int col_pick(int by_suit, int what, int n, int up) {
    static uint8_t used[MAXCOL]; memset(used, 0, sizeof used); int done = 0;
    while (done < n) {
        int m = 0; for (int i = 0; i < g.ncol; i++) m += !used[i] && (by_suit ? g.col[i].suit_y : g.col[i].rank_x) == what;
        if (!m) break;
        int k = randint(0, m - 1), i = 0; for (;; i++) if (!used[i] && (by_suit ? g.col[i].suit_y : g.col[i].rank_x) == what && !k--) break;
        used[i] = 1; done++;
    }
    int o = 0; for (int i = 0; i < g.ncol; i++) { if (used[i] && !up) continue; if (used[i]) g.col[i].rank_x = (uint8_t)((g.col[i].rank_x + 1) % 13); g.col[o++] = g.col[i]; }
    g.ncol = o; return done;
}
static void card_use(const Card *c) {
    switch (c->f.kind) {
        case CK_UPGRADE:      g.hand_lvl[c->f.hand_type] += c->f.level_bonus; break;
        case CK_TAROT_RANK:   col_pick(0, c->f.param_rank, c->f.level_bonus > 2 ? 4 : 2, 0); break;
        case CK_TAROT_SUIT:   col_pick(1, c->f.param_suit, c->f.level_bonus > 2 ? 4 : 2, 0); break;
        case CK_TAROT_UPRANK: col_pick(0, c->f.param_rank, c->f.level_bonus, 1); break;
        case CK_JOKER:        if (g.njok >= 2) { g.jokers[0] = g.jokers[1]; g.njok = 1; } g.jokers[g.njok] = *c; g.jokers[g.njok++].selected = 0; break;
        default:              if (g.ncol < MAXCOL) g.col[g.ncol++] = c->f; break;
    }
}
