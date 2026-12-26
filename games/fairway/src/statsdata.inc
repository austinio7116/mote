/* Statistics: every hole the player finishes is added to five lists (this round, this season, this career, everything, Rogue Links), to what is known of the hole itself and of the clubs, and every full round to the handicap.
 * Counted where the achievements look, so only the player's own shots, never practice and never an opponent's or a partner's. */
#define STMAGIC 0x46535431u
typedef struct { uint32_t strokes, drive, prox; int32_t over; uint16_t holes, putts, gir, fair, fairof, one, three, save, saveof, sand, sandof, pen, score[5], drives, proxs, longest, putt; } Tally;      /* over: strokes over par; drive: yards of all drives; prox: feet from the flag of all shots onto the green; score: eagles or better, birdies, pars, bogeys, worse; putt: the longest one holed, in feet */
typedef struct { int8_t d[20]; uint8_t n; int16_t line[36]; uint8_t nl; } Hcp;      /* the last rounds of 18, over par, and what the handicap was after each, in tenths */
typedef struct { uint32_t sum; uint16_t n, far; } ClubSt;
static struct { uint32_t magic, key[6]; Tally rd[6], season, career, all, rogue; Hcp h, hc; uint8_t last, nyear, swins; struct { uint8_t tour, place, wins, no; int16_t avg, hcp; } year[12]; ClubSt club[10]; struct { uint8_t n, under; int16_t over; } hole[NHOLE - 12]; ClubSt more[9]; } S;      /* club: the ten of the first version; more: those that came later */
static ClubSt *st_club(int c) { static const uint8_t AT[PUTTER] = { 0, 1, 10, 11, 12, 13, 2, 14, 15, 16, 3, 4, 5, 6, 7, 8, 17, 9, 18 }; const int k = AT[c]; return k < 10 ? &S.club[k] : &S.more[k - 10]; }
static struct { uint32_t key; uint8_t putts, pen, gir, trap, fair, ft, done, spare; uint16_t drive, prox; } SH;      /* the hole that is on. fair: 1 hit, 2 missed; ft: the putt that went in; prox: feet, + 1 */
static uint8_t s_stdirty; static int s_stpage, s_stback, s_stc;
#define NOHCP 999
enum { SP_ROUND, SP_HCP, SP_SEASON, SP_CAREER, SP_CHCP, SP_YEARS, SP_ALL, SP_HOLES, SP_CLUBS, SP_ROGUE, NSP };
