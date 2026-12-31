/* What the things of the zones keep between pictures (zone.inc); dress.inc and zone_put.inc fill it in */
#define NSLAG 3
static struct { float t[3]; uint8_t x, y; int8_t dir; } s_slag[NSLAG];      /* what has been poured: how old each heap is; 0 none */
static int s_nslag;
#define NCRANE 2
static struct { float a, b, high, low, t; uint8_t phase, load, left; } s_crane[NCRANE]; static int s_ncrane;      /* a: the end where it loads, b: the other; load: it holds crates; left: how many times more */
enum { CR_DOWN, CR_UP, CR_OUT, CR_FAR, CR_BACK, CR_LOWER };
#define NTIDE 2
#define TIDET 15.f
static struct { uint8_t x0, x1, y; } s_tide[NTIDE]; static int s_ntide;
static float tide_high(float t) { return 9 - 6 * clampf(.5f - .62f * cosf(t * 6.2832f / TIDET), 0, 1); }      /* in rows of four dots over the floor */
enum { Z_POD = 5, Z_ICEW, Z_RAIL, Z_LUNG, Z_LADLE, Z_CRANE = 11, Z_RAFT = 14, Z_BASIN };      /* their letters on the plan of a deck; the last: a basin that waits for its tide */
