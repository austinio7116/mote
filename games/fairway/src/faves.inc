/* Favourite courses. A made-up course is its number and what was asked for, so keeping one takes twelve bytes. They stand in the list of courses, after the real ones. */
#define MOSTFAV 20
#define FVMAGIC 0x46415631u
typedef struct { uint16_t made, id; uint8_t knob[NKNOB]; } Fav;      /* id: as in s_sv.topof, without the golfer: the best rounds of favourites are never thrown away */
static struct { uint32_t magic; uint8_t n; Fav f[MOSTFAV]; } FV;
static SMALL void fv_load(void) { if (mote->kv_load("faves", &FV, sizeof FV) != (int)sizeof FV || FV.magic != FVMAGIC || FV.n > MOSTFAV) { memset(&FV, 0, sizeof FV); FV.magic = FVMAGIC; } }
static SMALL int fv_at(void) { for (int i = 0; i < FV.n; i++) if (FV.f[i].made == GC.seed && !memcmp(FV.f[i].knob, GC.knob, NKNOB)) return i; return -1; }      /* the course that is laid out now: where in the list, -1 not there */
static int fv_kept(int id) { for (int i = 0; i < FV.n; i++) if (FV.f[i].id == (id & 0xFFFC)) return 1; return 0; }
static SMALL void fv_flip(void) {      /* on to the list, or off it */
    const int k = fv_at(); if (k < 0) { if (FV.n >= MOSTFAV) { sfx(S_NO, .6f); return; } Fav *f = &FV.f[FV.n++]; f->made = (uint16_t)GC.seed; f->id = made_id() & 0xFFFC; memcpy(f->knob, GC.knob, NKNOB); sfx(S_SET, 1); }
    else { FV.n--; memmove(&FV.f[k], &FV.f[k + 1], (size_t)(FV.n - k) * sizeof(Fav)); sfx(S_TICK, 1); } mote->kv_save("faves", &FV, sizeof FV); }
static const char *fv_word(int lb) { static const char *const W[2][3] = { { "ADD TO FAVOURITES", "FAVOURITES ARE FULL", "REMOVE FAVOURITE" }, { "LB: ADD TO FAVOURITES", "YOUR FAVOURITES ARE FULL", "IN YOUR FAVOURITES  LB: REMOVE" } }; return W[lb][fv_at() >= 0 ? 2 : FV.n >= MOSTFAV]; }
