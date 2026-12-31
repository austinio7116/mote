/* What is known of playing alone; the doing is in solo.inc */
enum { SOLO_NO, SOLO_ROAD, SOLO_SURVIVAL, SOLO_TIME, SOLO_DROP };      /* DROP: the falling things between two fights of the road */
enum { NO_VOSS = 15, NO_VOSS2 = 16, CASTS = 17 };
#define STEPS 8
typedef struct { uint8_t magic, who, dress, step, level, losses; uint8_t seed[2], tries, things; } Road;      /* the fight one stands at, kept in slot 1 */
typedef struct { uint8_t magic, casts, gentle, voss, mark[CASTS], most[CASTS]; uint16_t best[CASTS], split[STEPS]; } Records;      /* slot 2. mark: 1 has gone the whole road, 2 on Master. best, split: tenths of a second */
static Road s_road; static Records s_rec; static uint8_t s_solo, s_need = 2, s_second, s_hurt, s_wins, s_count, s_shot_, s_newbest; static int s_time, s_page_t, s_hp; static int8_t s_keepat[5]; static int32_t s_gap; static bool s_talk;
static void solo_match(void); static void solo_load(void); static bool won(int id) { return s_rec.mark[ROSTER[id].no] && ROSTER[id].alt; }      /* has gone the road: the third outfit is his */

static uint8_t wear_of(int id, int d) { return (uint8_t)(!ROSTER[id].alt || d > 2 || (d == 2 && !won(id)) ? 0 : d); }
static bool shut(int no) { return no >= NO_VOSS2 || (no == NO_VOSS && !s_rec.voss); }      /* not free to choose */
