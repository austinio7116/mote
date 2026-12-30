/*
 * ThumbAtro 2: the remaster of ThumbAtro, a poker roguelike after Balatro. 2D only.
 *   rules.inc   the deck, the hands, the bonuses, the packs (as in the first game)
 *   draw.inc    the cards, laid together from the pictures in decks.h (assets/make_decks.py and assets/styles)
 *   shop.inc    the coins counted out after a round, and the packs to buy
 *   duel.inc    the table rules and the opponents of 2.4: how a hand is counted, the moves      table.inc  their pages
 *   sounds.inc  what is heard and when      synth.inc  the player of the .sfx recipes
 *   this file   the table, the scoring show, the menus, saving
 */
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "mote_api.h"
#include "mote_build.h"
#include "mote_tween.h"
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "decks.h"
#include "title.h"
#include "faces.h"
#include "rules.inc"
#include "duel.inc"
#include "draw.inc"

enum { ST_TITLE, ST_PLAY, ST_SCORE, ST_WON, ST_PACK, ST_BOOSTER, ST_TAKE, ST_SHOP, ST_DUEL, ST_OVER, ST_JOKER, ST_PAUSE, ST_HANDS, ST_DECK, ST_HELP, ST_OPT, ST_RULE };
enum { DP_INTRO, DP_HAND, DP_MOVE, DP_BEATEN, DP_LOST }; static int s_phase;      /* the steps of ST_DUEL */
static float their_time(void);
static int s_st, s_from, s_back, s_cur, s_row, s_page, s_sure;      /* s_from: where a joker look or the pause menu goes back to; s_back: where a menu page goes back to */
static float s_t0, s_quiet;                              /* seconds in this state */
static struct { uint32_t magic; uint8_t sound, faces, sort, style; int best_round, best_hand, best_type; uint32_t ver; uint8_t suits, pad[3]; } s_opt;      /* ver: since 2.3; without it the pips are switched on once; suits: since 2.5, without it four colours (2); sound: until 2.5 there was a 2, which is now 1 */
#include "sounds.inc"

/* ---- what is on its way ---- */
static Ev s_ev[20]; static int s_nev, s_evi, s_hand, s_last, s_newbest; static float s_evt, s_pbase, s_pmult; static int s_base, s_mult; static float s_shown;      /* the score as the bar shows it */
static Card s_out[12]; static int s_nout;
typedef struct { float x, y, vx, vy, t, life; uint8_t kind; uint16_t c; } Bit; static Bit s_bit[40];
static char s_note[28]; static float s_notet;
static const char *s_more;                               /* a second, longer line under the note, over an open pack */
static void note(const char *s, float t) { s_more = 0; char *o = s_note; while (*s && o < s_note + 27) *o++ = *s++; *o = 0; s_notet = t; }
static void go(int st) { s_st = st; s_t0 = 0; }
static void bit(float x, float y, float vx, float vy, float life, int kind, uint16_t c) { for (int i = 0; i < 40; i++) if (s_bit[i].life <= 0) { s_bit[i] = (Bit){ x, y, vx, vy, 0, life, (uint8_t)kind, c }; return; } }
static uint32_t s_fx = 77; static float fx(void) { s_fx = s_fx * 1664525u + 1013904223u; return (float)(s_fx >> 16) / 65536.f; }      /* chance for show only: never touches the game's */
static void sparks(float x, float y) { for (int i = 0; i < 10; i++) bit(x + 15 + 26 * (fx() - .5f), y + 8 + 14 * fx(), 90 * (fx() - .5f), -30 - 50 * fx(), .45f + .3f * fx(), 0, HUE[(int)(fx() * 24) % 24]); }      /* light thrown off by a rare card */
static void throw_out(const Card *c, float tx, float ty, float wait) { if (s_nout == 12) return; Card o = *c; o.tx = tx; o.ty = ty; o.wait = wait; o.selected = 0; s_out[s_nout++] = o; }

/* ---- where the cards lie ---- */
#define HAND_Y 94
#define PLAY_Y 57
#define PILE_X 88
#define PILE_Y 58
static void row_layout(Card *c, int n, int cur) {
    if (n <= 0) return; const int last = cur >= n - 1; float step = n > 1 ? last ? 96.f / (n - 1) : n > 2 ? 65.f / (n - 2) : 31 : 0; if (step > 31) step = 31;
    float all = CW + (n - 1) * step + (last || step >= 31 ? 0 : 31 - step), x = 1 + (126 - all) / 2;
    for (int i = 0; i < n; i++) { c[i].tx = x; c[i].ty = HAND_Y - (c[i].selected ? 6 : 0); x += i == cur ? 31 : step; }
}
static void joker_layout(void) { for (int i = 0; i < g.njok; i++) { g.jokers[i].tx = 1 + i * 31; g.jokers[i].ty = 1; } }
static int nsel(const Card *c, int n) { int k = 0; for (int i = 0; i < n; i++) k += c[i].selected; return k; }
static int order_of(const Card *c) { if (hidden(c)) return -1; const int r = rankval(c); return s_opt.sort == 1 ? r * 4 + c->f.suit_y : c->f.suit_y * 16 + r; }
static void hand_sort(void) { if (!s_opt.sort) return; for (int i = 1; i < g.nhand; i++) for (int j = i; j > 0 && order_of(&g.hand[j - 1]) > order_of(&g.hand[j]); j--) { Card t = g.hand[j]; g.hand[j] = g.hand[j - 1]; g.hand[j - 1] = t; } }

/* ---- saving: the whole run, so that it can be left at any time ---- */
#define RUN_MAGIC 0x32415454u
static struct { uint32_t magic; uint8_t state, ncol, ndeck, draw, nhand, njok, nboost, hands, disc, extra; uint8_t deck[MAXCOL], hand[MAXHAND], lvl[13]; int score, target, round, best, btype; Face jok[2], boost[8], col[MAXCOL]; int16_t coins; int8_t offer[3]; uint8_t renewed, ptype, keep, coin_cards, pad[2];
    int opp_score; int16_t opp_mult, opp_last, m1, m2, seen, opp_seen, used; uint8_t rule, rsuit, next_rule, next_suit, order, duel, opp_turns, opp_hand, move, last_type; } s_run;      /* the coins came with 2.3, the rules and opponents with 2.4: an older save ends before them */
_Static_assert(sizeof s_run <= 4000, "the run must fit one save slot");
static int s_coined;                                    /* coins counted out so far on the won panel */
static void look_jokers(void), open_menu(void), shop_buy(void), rules_open(void), round_win(void), turn_begin(void), coin(uint16_t *fb, int x, int y);
#define RUN_OLD ((int)offsetof(__typeof__(s_run), coins))
#define RUN_23 ((int)offsetof(__typeof__(s_run), opp_score))
static int run_there(void) { return mote->load(0, &s_run, sizeof s_run) >= RUN_OLD && s_run.magic == RUN_MAGIC; }
static void run_save(void) {
    s_run.magic = RUN_MAGIC; s_run.state = g.nboost > 0 ? 1 : g.shop ? 2 : 0; s_run.coins = (int16_t)g.coins; for (int i = 0; i < 3; i++) s_run.offer[i] = (int8_t)g.offer[i]; s_run.renewed = (uint8_t)g.renewed; s_run.ptype = (uint8_t)g.ptype; s_run.keep = (uint8_t)g.keep; s_run.coin_cards = (uint8_t)g.coin_cards; s_run.ncol = (uint8_t)g.ncol; s_run.ndeck = (uint8_t)g.ndeck; s_run.draw = (uint8_t)g.draw_ptr; s_run.nhand = (uint8_t)g.nhand; s_run.njok = (uint8_t)g.njok; s_run.nboost = (uint8_t)g.nboost; s_run.hands = (uint8_t)g.hands_played; s_run.disc = (uint8_t)g.discard_limit; s_run.extra = (uint8_t)g.extra_booster;
    for (int i = 0; i < g.ndeck; i++) s_run.deck[i] = (uint8_t)g.deck[i]; for (int i = 0; i < g.nhand; i++) s_run.hand[i] = (uint8_t)g.hand[i].id; for (int i = 0; i < 13; i++) s_run.lvl[i] = (uint8_t)g.hand_lvl[i];
    s_run.score = g.score; s_run.target = g.target; s_run.round = g.round; s_run.best = g.best_hand; s_run.btype = g.best_type; for (int i = 0; i < g.njok; i++) s_run.jok[i] = g.jokers[i].f; for (int i = 0; i < g.nboost; i++) s_run.boost[i] = g.booster[i].f; memcpy(s_run.col, g.col, sizeof g.col);
    s_run.opp_score = g.opp_score; s_run.opp_mult = (int16_t)g.opp_mult; s_run.opp_last = (int16_t)(g.opp_last > 32767 ? 32767 : g.opp_last); s_run.m1 = (int16_t)g.m1; s_run.m2 = (int16_t)g.m2; s_run.seen = (int16_t)g.seen; s_run.opp_seen = (int16_t)g.opp_seen; s_run.used = (int16_t)g.used;
    s_run.rule = (uint8_t)g.rule; s_run.rsuit = (uint8_t)g.rsuit; s_run.next_rule = (uint8_t)g.next_rule; s_run.next_suit = (uint8_t)g.next_suit; s_run.order = (uint8_t)g.order; s_run.duel = (uint8_t)g.duel; s_run.opp_turns = (uint8_t)g.opp_turns; s_run.opp_hand = (uint8_t)g.opp_hand; s_run.move = (uint8_t)g.move; s_run.last_type = (uint8_t)g.last_type;
    mote->save(0, &s_run, sizeof s_run);
}
static void run_forget(void) { s_run.magic = 0; mote->save(0, &s_run, 4); }
static void opt_save(void) { s_opt.magic = RUN_MAGIC; mote->save(1, &s_opt, sizeof s_opt); }
static int run_load(void) {
    const int len = mote->load(0, &s_run, sizeof s_run); if (len < RUN_OLD || s_run.magic != RUN_MAGIC || s_run.ncol > MAXCOL || s_run.ndeck > MAXCOL || s_run.draw > s_run.ndeck || s_run.nhand > MAXHAND || s_run.njok > 2 || s_run.nboost > 7) return 0;
    for (int i = 0; i < s_run.nhand; i++) if (s_run.hand[i] >= s_run.ncol) return 0;
    for (int i = 0; i < s_run.ndeck; i++) if (s_run.deck[i] >= s_run.ncol) return 0;
    if (len < RUN_23) { s_run.coins = 5; s_run.offer[0] = s_run.offer[1] = s_run.offer[2] = -1; s_run.renewed = s_run.coin_cards = 0; s_run.ptype = PK_DIP; s_run.keep = 2; }      /* begun in 2.2: five coins to start with, and its open pack stays as it was */
    for (int i = 0; i < 3; i++) if (s_run.offer[i] >= NPACK) return 0; if (s_run.ptype >= NPACK) return 0;
    if (len < (int)sizeof s_run) memset((char *)&s_run + RUN_23, 0, sizeof s_run - RUN_23);      /* begun before 2.4: this round goes on without a rule or an opponent */
    if (s_run.rule >= NRULE || s_run.next_rule >= NRULE || s_run.move >= NMOVE || s_run.opp_hand > 12 || s_run.last_type > 12 || s_run.m1 >= s_run.ncol || s_run.m2 >= s_run.ncol || (s_run.move == MV_BAN && (s_run.m1 & ~3)) || (s_run.move == MV_REPEAT && (unsigned)s_run.m1 > 12) || (s_run.move == MV_SLEEP && (unsigned)s_run.m1 >= s_run.njok) || ((s_run.move == MV_LOCK || s_run.move == MV_MUST || s_run.move == MV_SWAP) && s_run.m1 < 0)) return 0;
    memset(&g, 0, sizeof g); memcpy(g.col, s_run.col, sizeof g.col); g.ncol = s_run.ncol; g.ndeck = s_run.ndeck; g.draw_ptr = s_run.draw; g.hands_played = s_run.hands; g.discard_limit = s_run.disc; g.extra_booster = s_run.extra; g.score = s_run.score; g.target = s_run.target; g.round = s_run.round; g.best_hand = s_run.best; g.best_type = s_run.btype;
    for (int i = 0; i < g.ndeck; i++) g.deck[i] = s_run.deck[i]; for (int i = 0; i < 13; i++) g.hand_lvl[i] = s_run.lvl[i];
    for (int i = 0; i < s_run.nhand; i++) { Card c = mk_card(g.col[s_run.hand[i]]); c.id = s_run.hand[i]; c.x = PILE_X; c.y = PILE_Y; c.turn = 0; c.wait = i * .05f; g.hand[g.nhand++] = c; }
    for (int i = 0; i < s_run.njok; i++) { g.jokers[i] = mk_card(s_run.jok[i]); g.jokers[i].x = 1 + i * 31; g.jokers[i].y = -44; } g.njok = s_run.njok; joker_layout();
    for (int i = 0; i < s_run.nboost; i++) { g.booster[i] = mk_card(s_run.boost[i]); g.booster[i].x = 52; g.booster[i].y = 40; } g.nboost = s_run.nboost;
    g.coins = s_run.coins; for (int i = 0; i < 3; i++) g.offer[i] = s_run.offer[i]; g.renewed = s_run.renewed; g.ptype = s_run.ptype; g.keep = s_run.keep; g.coin_cards = s_run.coin_cards; g.shop = s_run.state > 0;
    s_nout = 0; s_cur = 0; s_shown = (float)g.score; s_base = s_mult = 0; if (len < RUN_23 && g.shop) shop_fill();      /* a pack of 2.2 is followed by a full table */
    g.opp_score = s_run.opp_score; g.opp_mult = s_run.opp_mult; g.opp_last = s_run.opp_last; g.m1 = s_run.m1; g.m2 = s_run.m2; g.seen = s_run.seen; g.opp_seen = s_run.opp_seen; g.used = s_run.used; g.rule = s_run.rule; g.rsuit = s_run.rsuit & 15; g.next_rule = s_run.next_rule; g.next_suit = s_run.next_suit & 15; g.order = s_run.order; g.duel = s_run.duel; g.opp_turns = s_run.opp_turns; g.opp_hand = s_run.opp_hand; g.move = s_run.move; g.last_type = s_run.last_type; if (!g.next_rule) rule_pick();
    if (s_run.state == 0 && g.duel) { if (round_won()) { round_win(); return 1; } if (!g.opp_turns) { s_phase = DP_INTRO; go(ST_DUEL); return 1; } if (g.opp_turns <= g.hands_played) { turn_begin(); return 1; } }
    go(s_run.state == 1 && g.nboost ? ST_BOOSTER : s_run.state == 2 ? ST_SHOP : ST_PLAY); return 1;
}

/* ---- playing ---- */
static void over(int dry) {
    s_cur = dry; s_newbest = 0; if (g.round > s_opt.best_round) { s_opt.best_round = g.round; s_newbest |= 1; } if (g.best_hand > s_opt.best_hand) { s_opt.best_hand = g.best_hand; s_opt.best_type = g.best_type; s_newbest |= 2; }
    for (int i = 0; i < g.nhand; i++) throw_out(&g.hand[i], g.hand[i].x, 140, i * .04f); g.nhand = 0; opt_save(); run_forget(); go(ST_OVER); sfx(S_LOSE, 0);
}
static int draw_cards(int n) {
    for (int k = 0; k < n; k++) { if (g.draw_ptr >= g.ndeck) return 0; const int id = g.deck[g.draw_ptr++]; Card c = mk_card(g.col[id]); c.id = (int16_t)id; c.x = PILE_X; c.y = PILE_Y; c.turn = 0; c.wait = .10f + k * .07f; g.hand[g.nhand++] = c; }
    hand_sort(); return 1;
}
static void round_begin(void) {
    round_reset(); g.shop = 0; s_shown = 0; s_base = s_mult = 0; deck_build(); g.nhand = 0; s_cur = 0; go(ST_PLAY); sfx(S_SHUFFLE, 0);
    if (!draw_cards(MAXHAND)) { over(1); return; }
    row_layout(g.hand, g.nhand, 0); joker_layout(); if (g.duel) { s_phase = DP_INTRO; s_notet = 0; go(ST_DUEL); run_save(); return; }
    char b[28], *o = cat(b, "Round "); o = num(o, g.round); o = cat(o, ": score "); num(o, g.target); note(b, 3); run_save();
}
static void game_new(void) { memset(&g, 0, sizeof g); g.target = 300; g.round = 1; g.order = randint(0, 5); for (int s = 0; s < 4; s++) for (int r = 0; r < 13; r++) g.col[g.ncol++] = mk_normal(r, s); s_nout = 0; round_begin(); }
static void preview(void) { const Card *sel[5]; int n = 0; for (int i = 0; i < g.nhand; i++) if (g.hand[i].selected && hidden(&g.hand[i])) { s_hand = s_base = s_mult = -1; return; }      /* a card face down stays a secret */
    for (int i = 0; i < g.nhand && n < 5; i++) if (g.hand[i].selected) sel[n++] = &g.hand[i]; if (!n) { s_base = s_mult = 0; return; } s_hand = score_hand(sel, n, &s_base, &s_mult); times_half(rule_factor(s_hand, n), &s_base, &s_mult); times_half(move_factor(s_hand), &s_base, &s_mult); }

static void play_hand(void) {
    if (g.move == MV_MUST) { const int k = hand_at(g.m1); if (k >= 0 && !g.hand[k].selected) { sfx(S_NO, 0); note("Pick the pinned card too", 2); return; } }
    /* the chosen cards go to the middle, lowest first */
    Card keep[MAXHAND]; int nk = 0; g.nplayed = 0; for (int i = 0; i < g.nhand; i++) if (g.hand[i].selected) g.played[g.nplayed++] = g.hand[i]; else keep[nk++] = g.hand[i];
    if (!g.nplayed) { sfx(S_NO, 0); note("Pick 1 to 5 cards", 2); return; }
    for (int i = 1; i < g.nplayed; i++) for (int j = i; j > 0 && rankval(&g.played[j - 1]) * 4 + g.played[j - 1].f.suit_y > rankval(&g.played[j]) * 4 + g.played[j].f.suit_y; j--) { Card t = g.played[j]; g.played[j] = g.played[j - 1]; g.played[j - 1] = t; }
    memcpy(g.hand, keep, sizeof(Card) * nk); g.nhand = nk; const int off = (102 - ((g.nplayed - 1) * 18 + CW)) / 2;
    for (int i = 0; i < g.nplayed; i++) { g.played[i].selected = 0; g.played[i].tx = 1 + off + i * 18; g.played[i].ty = PLAY_Y; g.played[i].wait = i * .04f; }
    /* what it is worth: the hand, each played card, the cards kept, the jokers */
    const Card *sel[5]; for (int i = 0; i < g.nplayed; i++) sel[i] = &g.played[i];
    int base, mult; s_hand = score_hand(sel, g.nplayed, &s_base, &s_mult); const Card *kept[MAXHAND]; for (int i = 0; i < g.nhand; i++) kept[i] = &g.hand[i]; hand_worth(sel, g.nplayed, kept, g.nhand, &base, &mult, s_ev, &s_nev);
    for (int i = 0; i < g.nplayed; i++) if (g.played[i].f.mod.type == M_COIN) { g.extra_booster++; g.coin_cards++; }
    s_total = base * mult; g.seen |= 1 << s_hand; g.last_type = s_hand; if (g.move == MV_HIDE) g.m1 = g.m2 = -1; s_last = g.score; g.score += s_total; g.hands_played++; if (s_total > g.best_hand) { g.best_hand = s_total; g.best_type = s_hand; }
    s_evi = -1; s_evt = .42f; s_cur = 0; row_layout(g.hand, g.nhand, -1); for (int i = 0; i < g.nhand; i++) g.hand[i].ty += s_faces ? 0 : 6; sfx(S_PLAY, 0); go(ST_SCORE);
}
static void round_win(void) { for (int i = 0; i < g.nhand; i++) throw_out(&g.hand[i], g.hand[i].x, 140, i * .03f); g.nhand = 0; s_coined = 0; s_notet = 0; go(ST_WON); sfx(S_WIN, 0); for (int i = 0; i < 26; i++) { static const uint16_t K[4] = { C(255, 92, 124), C(130, 200, 255), C(255, 200, 80), C(170, 240, 150) }; bit(14 + 100 * fx(), 18, 70 * fx() - 35, -60 - 70 * fx(), 1.1f + fx() * .6f, 0, K[i & 3]); } }
static void score_done(void) {                          /* the show is over: go on with the round */
    const int n = g.nplayed; for (int i = 0; i < n; i++) throw_out(&g.played[i], -40, PLAY_Y, i * .03f); g.nplayed = 0; s_shown = (float)g.score; s_base = s_mult = 0;
    g.move = MV_NONE; g.m1 = g.m2 = -1;
    if (round_won()) { if (g.duel) { s_phase = DP_BEATEN; go(ST_DUEL); sfx(S_TOTAL, 1); } else round_win(); return; }
    if (g.hands_played >= hands_of(g.rule)) { if (g.duel) { s_phase = DP_LOST; go(ST_DUEL); sfx(S_LOSE, 0); } else over(0); return; }
    if (!draw_cards(n)) { over(1); return; }
    s_cur = 0; row_layout(g.hand, g.nhand, s_cur); sfx(S_DEAL, 0); if (g.duel) { turn_begin(); return; } go(ST_PLAY); run_save();
}
/* the opponent lays down a hand and makes a move; the cards on your side change at once, you see them after the page */
static void turn_begin(void) {
    duel_turn(); for (int i = 0; i < g.nhand; i++) { Card *c = &g.hand[i]; if (hidden(c)) c->turn = 0; if (g.move == MV_SWAP && c->id == g.m2) { c->x = PILE_X; c->y = PILE_Y; c->turn = 0; c->wait = .1f; } }
    hand_sort(); row_layout(g.hand, g.nhand, 0); s_phase = DP_HAND; go(ST_DUEL); sfx(S_DEAL, 0); run_save();
}
static void duel_next(void) {                           /* A on the opponent's page */
    switch (s_phase) {
    case DP_INTRO: turn_begin(); break;
    case DP_HAND: if (s_t0 < their_time()) { s_t0 = their_time(); break; } if (round_won()) { s_phase = DP_BEATEN; go(ST_DUEL); sfx(S_TOTAL, 1); } else { s_phase = DP_MOVE; go(ST_DUEL); sfx(S_JOKER, 0); } break;
    case DP_MOVE: s_cur = 0; s_notet = 0; row_layout(g.hand, g.nhand, 0); go(ST_PLAY); sfx(S_MOVE, 0); break;
    case DP_BEATEN: round_win(); break;
    default: over(3); break;
    }
}
static void discard(void) {
    const int n = nsel(g.hand, g.nhand); if (!n) { sfx(S_NO, 0); note("Pick cards to discard", 2); return; } if (g.discard_limit <= 0) { sfx(S_NO, 0); note("No discards left", 2); return; } for (int i = 0; i < g.nhand; i++) if (g.hand[i].selected && must(&g.hand[i])) { sfx(S_NO, 0); note("You must play that card", 2); return; }
    int nk = 0; for (int i = 0; i < g.nhand; i++) if (g.hand[i].selected) throw_out(&g.hand[i], 136, 60, nk * .01f + i * .03f); else g.hand[nk++] = g.hand[i];
    g.nhand = nk; g.discard_limit--; s_base = s_mult = 0; if (!draw_cards(n)) { over(1); return; }
    s_cur = 0; row_layout(g.hand, g.nhand, s_cur); sfx(S_DEAL, 0); run_save();
}
static void pack_open(int p) {
    g.nboost = pack_count(p); g.ptype = p; g.keep = PACKS[p].keep; g.extra_booster = 0;
    for (int i = 0; i < g.nboost; i++) { g.booster[i] = mk_card(pack_card(p, i)); g.booster[i].x = 49; g.booster[i].y = 36; g.booster[i].turn = 0; g.booster[i].wait = .95f + i * .09f; }
    s_cur = 0; row_layout(g.booster, g.nboost, 0); go(ST_PACK); s_notet = 0; sfx(S_PACK, 0); run_save();
}
static void shop_cursor(void) { s_cur = 4; for (int i = 2; i >= 0; i--) if (g.offer[i] >= 0 && PACKS[g.offer[i]].price <= g.coins) s_cur = i; }
static void shop_open(void) { g.coins += pay_all(); if (g.coins > 99) g.coins = 99; g.renewed = 0; g.shop = 1; shop_fill(); shop_cursor(); s_notet = 0; go(ST_SHOP); sfx(S_DEAL, 0); run_save(); if (g.round % 3 == 0) rules_open(); }      /* a new rule begins with the next round: its page opens by itself */
static void shop_buy(void) {
    const int p = s_cur < 3 ? g.offer[s_cur] : -1, price = s_cur == 3 ? renew_price() : p >= 0 ? PACKS[p].price : 0; char b[28], *o;
    if (s_cur == 4) { g.round++; g.target += target_step(g.round); round_begin(); return; }
    if (s_cur < 3 && p < 0) { sfx(S_NO, 0); return; }
    if (price > g.coins) { o = cat(b, "You need "); o = num(o, price - g.coins); cat(o, price - g.coins == 1 ? " more coin" : " more coins"); note(b, 2); sfx(S_NO, 0); return; }
    g.coins -= price; for (int i = 0; i < price && i < 12; i++) bit(112 + 8 * fx(), 8, -50 * fx(), 20 * fx(), .5f + .2f * fx(), 1, 0);
    if (s_cur == 3) { g.renewed++; shop_fill(); s_t0 = 0; sfx(S_SHUFFLE, 0); run_save(); return; }
    g.offer[s_cur] = -1; pack_open(p);
}
static void take(int none) {
    if (!none && !nsel(g.booster, g.nboost)) { sfx(S_NO, 0); note("Press Up to pick a card", 2); return; }
    for (int i = 0; i < g.nboost; i++) { Card *c = &g.booster[i]; if (none || !c->selected) { throw_out(c, c->x, 140, i * .02f); continue; }
        card_use(c); if (c->f.kind != CK_JOKER) throw_out(c, 52, -50, .15f + i * .05f); }
    g.nboost = 0; joker_layout(); s_notet = 0; go(ST_TAKE); sfx(none ? S_DROP : S_TAKE, 0); run_save();
}
static void joker_drop(int i) { throw_out(&g.jokers[i], g.jokers[i].x, -50, 0); for (; i + 1 < g.njok; i++) g.jokers[i] = g.jokers[i + 1]; g.njok--; joker_layout(); run_save(); }

/* ---- the buttons ---- */
static float s_rep; static const MoteInput *s_in;
static int hit(int b) { return mote_just_pressed(s_in, b); }
static int side(int neg, int pos) {                      /* held down it goes on by itself */
    if (hit(neg)) { s_rep = -.35f; return -1; } if (hit(pos)) { s_rep = -.35f; return 1; }
    if (mote_pressed(s_in, neg) || mote_pressed(s_in, pos)) { if (s_rep > .11f) { s_rep = 0; return mote_pressed(s_in, neg) ? -1 : 1; } } return 0;
}
#include "screens.inc"

static void look_jokers(void) { s_from = s_st; s_cur = 0; s_sure = 0; if (s_st != ST_SHOP) row_layout(s_st == ST_PLAY ? g.hand : g.booster, s_st == ST_PLAY ? g.nhand : g.nboost, -1); s_st = ST_JOKER; sfx(S_MOVE, 0); }
static void open_menu(void) { s_from = s_st; s_row = 0; s_sure = 0; go(ST_PAUSE); sfx(S_OK, 0); }
static void row_keys(Card *c, int n, int most) {
    const int d = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT); if (d && n) { s_cur = (s_cur + d + n) % n; sfx(S_MOVE, 0); s_notet = 0; s_sure = 0; }
    if (s_cur < n && hit(MOTE_BTN_UP) && !c[s_cur].selected) {
        if (locked(&c[s_cur])) { sfx(S_NO, 0); note("That card is locked", 2); }
        else if (nsel(c, n) >= most) { sfx(S_NO, 0); note(most == 5 ? "You can only pick 5" : most == 4 ? "You can only pick 4" : most == 2 ? "You can only pick 2" : "You can only pick 1", 2); }
        else { int j = g.njok; for (int i = 0; i < n; i++) j += c[i].selected && c[i].f.kind == CK_JOKER; if (most < 4 && c[s_cur].f.kind == CK_JOKER && j >= 2) { sfx(S_NO, 0); note("You have 2 jokers", 4); s_more = "To make room, press LB to look at them, then B to remove one."; } else { c[s_cur].selected = 1; sfx(S_PICK, nsel(c, n)); s_notet = 0; } }
    }
    if (s_cur < n && hit(MOTE_BTN_DOWN) && c[s_cur].selected) { c[s_cur].selected = 0; sfx(S_DROP, 0); }
    row_layout(c, n, s_cur);
}
static void keys(void) {
    switch (s_st) {
    case ST_TITLE: title_keys(); break;
    case ST_PLAY:
        if (hit(MOTE_BTN_MENU)) { open_menu(); break; }
        if (hit(MOTE_BTN_RB)) { rules_open(); break; }
        if (hit(MOTE_BTN_LB)) { if (g.njok) look_jokers(); else { sfx(S_NO, 0); note("No jokers yet", 2); } break; }
        row_keys(g.hand, g.nhand, most_cards()); preview(); if (hit(MOTE_BTN_A)) play_hand(); else if (hit(MOTE_BTN_B)) discard(); break;
    case ST_SCORE: if (hit(MOTE_BTN_A) || hit(MOTE_BTN_B)) { if (s_evi < s_nev) { while (s_evi < s_nev) score_step(); } else if (s_t0 > .3f) score_done(); } break;
    case ST_WON: if (hit(MOTE_BTN_A) && s_t0 > .4f) { if (s_coined < pay_all()) s_t0 = WON_AT + pay_all() * WON_STEP; else shop_open(); } break;
    case ST_SHOP: shop_keys(); break;
    case ST_DUEL: if (hit(MOTE_BTN_MENU) && s_phase < DP_BEATEN) { open_menu(); break; } if (hit(MOTE_BTN_A) && s_t0 > (s_phase >= DP_BEATEN ? .5f : .25f)) duel_next(); break;
    case ST_RULE: rules_keys(); break;
    case ST_PACK: if (hit(MOTE_BTN_A) && s_t0 > .3f) { for (int i = 0; i < g.nboost; i++) g.booster[i].wait = 0; go(ST_BOOSTER); } break;
    case ST_BOOSTER:
        if (hit(MOTE_BTN_MENU)) { open_menu(); break; }
        if (hit(MOTE_BTN_RB)) { rules_open(); break; }
        if (hit(MOTE_BTN_LB)) { if (g.njok) look_jokers(); else { sfx(S_NO, 0); note("No jokers yet", 2); } break; }
        row_keys(g.booster, g.nboost, g.keep); if (hit(MOTE_BTN_A)) take(0); else if (hit(MOTE_BTN_B)) { if (s_sure) { s_sure = 0; take(1); } else { s_sure = 1; sfx(S_NO, 0); note("Skip these cards?", 3); s_more = "Press B again to skip them. You do not get your coins back."; } } break;
    case ST_JOKER: {
        const int d = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT); if (d && g.njok) { s_cur = (s_cur + d + g.njok) % g.njok; s_sure = 0; sfx(S_MOVE, 0); }
        if (hit(MOTE_BTN_B) && (s_from == ST_BOOSTER || s_from == ST_SHOP)) { if (!s_sure) { s_sure = 1; sfx(S_NO, 0); break; } s_sure = 0; joker_drop(s_cur); sfx(S_DROP, 0); if (g.njok) { s_cur = 0; break; } s_cur = 0; s_st = s_from; break; }
        if (hit(MOTE_BTN_LB) || hit(MOTE_BTN_RB) || hit(MOTE_BTN_A) || hit(MOTE_BTN_B) || hit(MOTE_BTN_DOWN)) { s_cur = 0; s_st = s_from; s_sure = 0; if (s_st == ST_PLAY) row_layout(g.hand, g.nhand, 0); sfx(S_MOVE, 0); } } break;
    case ST_OVER: if (s_t0 < .7f) break; if (hit(MOTE_BTN_A)) { sfx(S_OK, 0); game_new(); } else if (hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU)) { sfx(S_OK, 0); title_open(); } break;
    case ST_PAUSE: case ST_HANDS: case ST_DECK: case ST_HELP: case ST_OPT: menu_keys(); break;
    }
}
static int fly(Card *c, float dt, float rate) {          /* 1 when it has come to rest */
    if (c->wait > 0) { c->wait -= dt; return 0; }
    c->x = mote_approach(c->x, c->tx, rate, dt); c->y = mote_approach(c->y, c->ty, rate, dt); if (fabsf(c->x - c->tx) < .4f) c->x = c->tx; if (fabsf(c->y - c->ty) < .4f) c->y = c->ty;
    if (c->turn < 1 && !hidden(c)) { c->turn += dt * 4.2f; if (c->turn > 1) { c->turn = 1; if (is_rare(&c->f) && (s_st == ST_BOOSTER || s_st == ST_PACK)) sparks(c->tx, c->ty); } } if (c->bump > 0) c->bump = fmaxf(0, c->bump - dt * 26); return c->x == c->tx && c->y == c->ty;
}
static void g_update(float dt) {
    s_in = mote->input(); if (dt > .1f) dt = .1f; s_t += dt; s_t0 += dt; s_rep += dt; if (s_notet > 0) s_notet -= dt; sound_tick(dt); s_quiet += dt;
#ifdef MOTE_HOST
    hooks();
#endif
    keys();
    const int still = s_st >= ST_PAUSE; if (!still) {
        for (int i = 0; i < g.nhand; i++) fly(&g.hand[i], dt, 14); for (int i = 0; i < g.njok; i++) fly(&g.jokers[i], dt, 11); for (int i = 0; i < g.nplayed; i++) fly(&g.played[i], dt, 13); if (s_st != ST_PACK || s_t0 > .9f) for (int i = 0; i < g.nboost; i++) fly(&g.booster[i], dt, 11);
        for (int i = 0; i < s_nout;) { Card *c = &s_out[i]; if (c->wait > 0) c->wait -= dt; else { const float dx = c->tx - c->x, dy = c->ty - c->y, d = sqrtf(dx * dx + dy * dy), v = (240 + 500 * c->bump) * dt; c->bump = fminf(1, c->bump + dt); if (d <= v || c->x < -32 || c->x > 130 || c->y > 130 || c->y < -44) { s_out[i] = s_out[--s_nout]; continue; } c->x += dx / d * v; c->y += dy / d * v; } i++; }
        for (int i = 0; i < 40; i++) if (s_bit[i].life > 0) { Bit *b = &s_bit[i]; b->t += dt; if (b->t < 0) continue; if (b->t > b->life) { b->life = 0; continue; } b->x += b->vx * dt; b->y += b->vy * dt; b->vy += (b->kind == 1 ? 190 : 60) * dt; }
    }
    s_pbase = fmaxf(0, s_pbase - dt * 5); s_pmult = fmaxf(0, s_pmult - dt * 5);
    if (s_st == ST_SCORE) { s_evt -= dt; if (s_evi < s_nev) { while (s_evt <= 0 && s_evi < s_nev) score_step(); } else { if (s_t0 > .35f) s_shown = s_last + (g.score - s_last) * mote_clamp01((s_t0 - .35f) / .5f); if (s_t0 > 1.35f) score_done(); } }
    else if (s_st == ST_DUEL && s_phase == DP_HAND) { if (s_t0 > their_time() + 2.2f) duel_next(); }
    else if (s_st == ST_WON) { const int n = pay_all(); while (s_coined < n && s_t0 > WON_AT + s_coined * WON_STEP) sfx(S_COIN, s_coined++); if (s_t0 > WON_AT + n * WON_STEP + 1.8f) shop_open(); }
    else if (s_st == ST_PACK && s_t0 > 1.35f + g.nboost * .09f) go(ST_BOOSTER);
    else if (s_st == ST_TAKE && s_t0 > .75f) { shop_cursor(); go(ST_SHOP); }
}
static void g_overlay(uint16_t *fb) {
    if (s_st == ST_TITLE) { title_draw(fb); return; }
    if (s_st == ST_DUEL) { duel_draw(fb); return; } if (s_st == ST_RULE) { rules_draw(fb); return; }
    if (s_st >= ST_PAUSE) { menu_draw(fb); return; }
    table_draw(fb);
}
static void g_init(void) {
    const uint64_t t = mote->micros(); s_rng = (uint32_t)(t ^ (t >> 32)) * 2654435761u | 1u; sound_start();
    const int len = mote->load(1, &s_opt, sizeof s_opt); if (len < (int)offsetof(__typeof__(s_opt), ver) || s_opt.magic != RUN_MAGIC) { memset(&s_opt, 0, sizeof s_opt); s_opt.sound = 1; s_opt.faces = 1; s_opt.ver = 1; s_opt.suits = 2; }
    else if (len < (int)offsetof(__typeof__(s_opt), suits)) { s_opt.ver = 1; s_opt.faces = 1; }
    s_faces = s_opt.faces; if (s_opt.style >= NDECK) s_opt.style = 0; if (len < (int)offsetof(__typeof__(s_opt), pad) || s_opt.suits > 2) s_opt.suits = 2; if (s_opt.sound > 1) s_opt.sound = 1; s_suits = s_opt.suits; S = &DECK[s_opt.style]; if (len > 0 && len < (int)sizeof s_opt) opt_save(); title_open();
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_sprites = 1 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("ThumbAtro 2", "austinio7116");
MOTE_GAME_VERSION("2.6.0");
