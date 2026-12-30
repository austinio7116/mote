/* New in 2.4. From round 4 on the table has a rule, a new one every three rounds, known three rounds ahead. Every third round somebody sits down opposite: they play a hand, make one move against you, then you play; the higher score wins.
 * hand_worth() is the only place where a hand is counted: the game, the robots and the balance bot (sim.c) all use it. Nothing is drawn here. */
typedef struct { int8_t who; uint8_t coin; int16_t base, mult; } Ev;      /* who: 0.. a played card, 16.. a card still in the hand, 32.. a joker, 64 the table rule, 65 the opponent's move; for these two coin is the factor in halves: 4 double, 3 one and a half, 1 half */
enum { MV_NONE, MV_BAN, MV_HIDE, MV_LOCK, MV_MUST, MV_SWAP, MV_SLEEP, MV_FOUR, MV_REPEAT, MV_STEAL, NMOVE };
enum { WHO_JOKER, WHO_WIDOW, WHO_CROUPIER, WHO_PUPPETEER, WHO_BONES, NWHO };
static const char *const WHO_NAME[NWHO] = { "Joker", "Widow", "Croupier", "Puppeteer", "Skeleton" };
static int s_them;                                      /* 1 while the opponent's own hand is counted */

static int who_at(int round) { static const uint8_t P[6][3] = { { 1, 2, 3 }, { 1, 3, 2 }, { 2, 1, 3 }, { 2, 3, 1 }, { 3, 1, 2 }, { 3, 2, 1 } }; const int k = (round / 3 - 1) % 5; return k <= 0 ? WHO_JOKER : k == 4 ? WHO_BONES : P[g.order % 6][k - 1]; }

/* how often a card's number counts under the table rule: 0 to 4 times; 0 takes its bonus away too */
static int card_times(const Card *c, int in_sel) {
    const int rv = rankval(c);
    if (!s_them && g.move == MV_BAN && c->f.suit_y == g.m1) return 0;
    switch (g.rule) {
    case RL_SUITS: return c->f.suit_y == (g.rsuit & 3) ? 3 : c->f.suit_y == g.rsuit >> 2 ? 0 : 1;
    case RL_COURT: return rv > 10 && rv < 14 ? 3 : rv < 6 ? 0 : 1;
    case RL_LOW:   return rv < 7 ? 4 : rv > 10 && rv < 14 ? 0 : 1;
    case RL_KEEP:  return in_sel ? 0 : 3;
    default:       return 1;
    }
}
static int rule_factor(int kind, int n) {               /* what the table rule makes of the whole hand, in halves */
    switch (g.rule) {
    case RL_FLUSH: return kind <= 1 || kind == 3 || kind == 4 || kind == 7 ? 4 : kind == 11 ? 1 : 2;
    case RL_SMALL: return n <= 3 ? 4 : 2;
    case RL_FIRST: return g.hands_played == 0 ? 4 : g.hands_played == hands_of(g.rule) - 1 ? 1 : 2;
    case RL_VARY:  return (s_them ? g.opp_seen : g.seen) >> kind & 1 ? 1 : 3;
    default:       return 2;
    }
}
static int move_factor(int kind) { return !s_them && g.move == MV_REPEAT && kind == g.m1 ? 1 : 2; }
static void times_half(int f, int *b, int *m) { if (f == 4) *m *= 2; else if (f == 3) *b = *b * 3 / 2; else if (f == 1) *b = (*b + 1) / 2; }

/* counts a hand: base and mult at the end, the poker hand as result; ev, if given, takes every step for the show */
static int hand_worth(const Card *const *sel, int n, const Card *const *kept, int nk, int *obase, int *omult, Ev *ev, int *nev) {
    int base, mult, k = 0; const int kind = score_hand(sel, n, &base, &mult), plain = g.rule == RL_JOKERS;
    for (int i = 0; i < n; i++) { int b, m; card_bonus(sel[i], sel, n, 1, 1, &b, &m); if (plain) b = m = 0; const int t = card_times(sel[i], 1); if (!t) b = m = 0; b += t * rankval(sel[i]); if (ev) ev[k++] = (Ev){ (int8_t)i, sel[i]->f.mod.type == M_COIN, (int16_t)b, (int16_t)m }; base += b; mult += m; }
    for (int i = 0; i < nk; i++) { int b, m; card_bonus(kept[i], sel, n, 0, 1, &b, &m); if (plain) b = m = 0; const int t = card_times(kept[i], 0); if (!t) b = m = 0; if (g.rule == RL_KEEP) b += t * rankval(kept[i]); if (ev && (b || m)) ev[k++] = (Ev){ (int8_t)(16 + i), 0, (int16_t)b, (int16_t)m }; base += b; mult += m; }
    if (s_them) mult += g.opp_mult; else for (int i = 0; i < g.njok; i++) { int b, m; if (g.move == MV_SLEEP && g.m1 == i) continue; card_bonus(&g.jokers[i], sel, n, 0, 0, &b, &m); if (plain) { b *= 2; m *= 2; } if (ev && (b || m)) ev[k++] = (Ev){ (int8_t)(32 + i), 0, (int16_t)b, (int16_t)m }; base += b; mult += m; }
    const int f[2] = { rule_factor(kind, n), move_factor(kind) };
    for (int i = 0; i < 2; i++) if (f[i] != 2) { if (ev) ev[k++] = (Ev){ (int8_t)(64 + i), (uint8_t)f[i], 0, 0 }; times_half(f[i], &base, &mult); }
    if (nev) *nev = k; *obase = base; *omult = mult; return kind;
}
/* the best of all hands that c allows; must: a card that has to be in it, bar: one that may not, most: how many cards */
static int best_hand(const Card *c, int n, int must, int bar, int most, int *mask, int *kind) {
    int best = -1; for (int m = 1; m < 1 << n; m++) { if (__builtin_popcount((unsigned)m) > most || (must >= 0 && !(m >> must & 1)) || (bar >= 0 && m >> bar & 1)) continue;
        const Card *sel[5], *kept[MAXHAND]; int k = 0, q = 0, b, u; for (int i = 0; i < n; i++) if (m >> i & 1) sel[k++] = &c[i]; else kept[q++] = &c[i];
        const int t = hand_worth(sel, k, kept, q, &b, &u, 0, 0); if (b * u > best) { best = b * u; *mask = m; if (kind) *kind = t; } }
    return best;
}
/* ---- what the opponent's move does to your cards ---- */
static int hidden(const Card *c) { return g.move == MV_HIDE && c->id >= 0 && (c->id == g.m1 || c->id == g.m2); }
static int locked(const Card *c) { return g.move == MV_LOCK && c->id == g.m1; }
static int must(const Card *c) { return g.move == MV_MUST && c->id == g.m1; }
static int most_cards(void) { return g.move == MV_FOUR ? 4 : 5; }
static int hand_at(int id) { for (int i = 0; i < g.nhand; i++) if (g.hand[i].id == id) return i; return -1; }
static int my_best(int *mask, int *kind) { return best_hand(g.hand, g.nhand, g.move == MV_MUST ? hand_at(g.m1) : -1, g.move == MV_LOCK ? hand_at(g.m1) : -1, most_cards(), mask, kind); }

/* ---- the table rules ---- */
static void rule_pick(void) {                           /* the rule after this one; none comes back before all have been */
    if (((g.used | 1 << g.rule) & 0x1FFE) == 0x1FFE) g.used = 1 << g.rule; float w[NRULE]; for (int i = 0; i < NRULE; i++) w[i] = i && !(g.used >> i & 1) ? 1.f : 0.f;
    int k; do k = wchoice(w, NRULE); while (w[k] == 0); g.next_rule = k; g.used |= 1 << k; const int a = randint(0, 3); g.next_suit = a | ((a + randint(1, 3)) & 3) << 2;
}
static void rule_round(void) { if (!g.next_rule) rule_pick(); if (g.round > 1 && g.round % 3 == 1) { g.rule = g.next_rule; g.rsuit = g.next_suit; rule_pick(); } }      /* at the start of every round */

/* ---- the opponent ---- */
static Card s_their[5]; static int s_ntheir;            /* the hand they have just laid down */
static int their_hand(int show) {                       /* the best five of eight cards from a pack of their own; returns its points */
    Card c[8]; int used[8], mask = 0, kind = 0; for (int i = 0; i < 8; i++) { int ok; do { used[i] = randint(0, 51); ok = 1; for (int j = 0; j < i; j++) ok &= used[j] != used[i]; } while (!ok); c[i] = mk_card(mk_normal(used[i] % 13, used[i] / 13)); }
    s_them = 1; const int v = best_hand(c, 8, -1, -1, 5, &mask, &kind); s_them = 0; if (!show) return v;
    s_ntheir = 0; for (int i = 0; i < 8; i++) if (mask >> i & 1) s_their[s_ntheir++] = c[i];
    for (int i = 1; i < s_ntheir; i++) for (int j = i; j > 0 && rankval(&s_their[j - 1]) > rankval(&s_their[j]); j--) { const Card t = s_their[j]; s_their[j] = s_their[j - 1]; s_their[j - 1] = t; }
    g.opp_last = v; g.opp_hand = kind; g.opp_seen |= 1 << kind; g.opp_score += v; return v;
}
#ifndef DUEL_PCT
#define DUEL_PCT (who_at(g.round) == WHO_JOKER ? g.round == 3 ? 84 : 78 : 92)      /* the Joker blocks jokers, which weighs more the later it is */
#endif
/* they get so much extra mult that all their hands together come to about this part of the target the round would have had */
static void duel_begin(void) {
    g.opp_score = g.opp_turns = g.opp_seen = g.opp_mult = g.opp_last = 0; g.move = MV_NONE; g.m1 = g.m2 = -1; s_ntheir = 0;
    const int hp = g.hands_played; long a = 0, b = 0; for (int i = 0; i < 24; i++) { g.hands_played = i % hands_of(g.rule); g.opp_mult = 0; a += their_hand(0); g.opp_mult = 20; b += their_hand(0); } g.hands_played = hp;
    const long want = (long)g.target * DUEL_PCT / 100 / hands_of(g.rule); long m = b > a ? (want * 24 - a) * 20 / (b - a) : 1; g.opp_mult = m < 1 ? 1 : m > 9999 ? 9999 : (int)m;
}
/* may they make this move now? Never one that the table rule makes empty or turns round, never one that leaves nothing to play. */
static int move_ok(int m) {
    switch (m) {
    case MV_BAN:    return g.rule != RL_SUITS && g.rule != RL_KEEP;
    case MV_SLEEP:  return g.njok > 0 && g.rule != RL_JOKERS;
    case MV_FOUR:   return g.rule != RL_SMALL && g.rule != RL_FLUSH && g.rule != RL_FOUR;
    case MV_REPEAT: return g.hands_played > 0 && g.rule != RL_VARY && g.rule != RL_FLUSH;
    case MV_STEAL:  return g.discard_limit > 1 && g.rule != RL_THREE && g.rule != RL_FIVE;
    case MV_SWAP:   return deck_left() >= 8;
    default:        return g.nhand >= 6;
    }
}
static Card s_taken; static int s_newcard = -1;         /* the card they took away, for the page */
static void move_make(int m) {
    g.move = MV_NONE; g.m1 = g.m2 = -1;
    int mask = 0, in[5], n = 0; my_best(&mask, 0); for (int i = 0; i < g.nhand && n < 5; i++) if (mask >> i & 1) in[n++] = i;      /* the cards you would most like to play */
    switch (m) {
    case MV_BAN:   { int c[4] = { 0 }, k = 0; for (int i = 0; i < g.nhand; i++) c[g.hand[i].f.suit_y]++; for (int i = 1; i < 4; i++) if (c[i] > c[k]) k = i; g.m1 = rndf() < .6f ? k : randint(0, 3); } break;
    case MV_HIDE:  { const int a = randint(0, g.nhand - 1), b = (a + randint(1, g.nhand - 1)) % g.nhand; g.m1 = g.hand[a].id; g.m2 = g.hand[b].id; } break;
    case MV_LOCK:  g.m1 = g.hand[in[randint(0, n - 1)]].id; break;
    case MV_MUST:  { int k = -1; for (int i = 0; i < g.nhand; i++) if (!(mask >> i & 1) && (k < 0 || rankval(&g.hand[i]) < rankval(&g.hand[k]))) k = i; g.m1 = g.hand[k].id; } break;
    case MV_SWAP:  { int k = in[0]; for (int i = 1; i < n; i++) if (rankval(&g.hand[in[i]]) > rankval(&g.hand[k])) k = in[i];
                     s_taken = g.hand[k]; const int id = g.deck[g.draw_ptr++]; g.hand[k].f = g.col[id]; g.hand[k].id = (int16_t)id; s_newcard = k; g.m1 = s_taken.id; g.m2 = id; } break;
    case MV_SLEEP: g.m1 = randint(0, g.njok - 1); break;
    case MV_REPEAT: g.m1 = g.last_type; break;
    case MV_STEAL: g.discard_limit--; break;
    }
    g.move = m;
}
/* Before your last hand they are held back: a hand that would win stays possible, and when you still need better cards, nothing that makes these useless. */
static void their_move(void) {
    static const uint8_t W[NWHO][NMOVE] = { { 0, 3, 1, 2, 1, 1, 2, 1, 1, 1 }, { 0, 4, 5, 1, 1, 1, 1, 1, 2, 1 }, { 0, 1, 1, 1, 1, 5, 1, 3, 1, 4 }, { 0, 1, 1, 3, 9, 1, 1, 2, 1, 1 }, { 0, 2, 2, 2, 2, 2, 1, 2, 4, 2 } };
    const int was = g.move, who = who_at(g.round); float w[NMOVE]; for (int i = 0; i < NMOVE; i++) w[i] = i && i != was && move_ok(i) ? W[who][i] : 0;
    int mask = 0; g.move = MV_NONE; const int last = g.hands_played == hands_of(g.rule) - 1, lack = need() - g.score, open = !last || my_best(&mask, 0) >= lack; if (!open) for (int i = 0; i < NMOVE; i++) if (i != MV_HIDE && i != MV_SWAP && i != MV_STEAL) w[i] = 0;
    for (;;) {
        float all = 0; for (int i = 0; i < NMOVE; i++) all += w[i]; if (all <= 0) { move_make(MV_HIDE); return; }
        int m; do m = wchoice(w, NMOVE); while (w[m] == 0);
        Card hand[MAXHAND]; memcpy(hand, g.hand, sizeof hand); const int dp = g.draw_ptr, dl = g.discard_limit; move_make(m);
        if (!last || !open || my_best(&mask, 0) >= lack) return;
        memcpy(g.hand, hand, sizeof hand); g.draw_ptr = dp; g.discard_limit = dl; w[m] = 0;
    }
}
static void duel_turn(void) { their_hand(1); g.opp_turns++; their_move(); }

/* ---- a round, as far as the rules go ---- */
static void round_reset(void) { g.score = 0; g.hands_played = 0; g.coin_cards = 0; g.seen = 0; g.last_type = 12; g.move = MV_NONE; g.m1 = g.m2 = -1; rule_round(); g.discard_limit = discards_of(g.rule); g.duel = g.round % 3 == 0; if (g.duel) duel_begin(); }
static int round_won(void) { return g.score >= need() && (!g.duel || g.opp_turns >= hands_of(g.rule)); }      /* ahead after their last hand is enough */
