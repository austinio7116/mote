/* made by tools/ambience/make.py gemroad from calls.py: the voices of the places. A point: steps of 32 samples, pitch (46 to the octave above 200 Hz), loudness (0.75 dB each, 0 silent) */
typedef struct { const uint8_t *d; uint8_t n, v, h[5]; } Pcall;      /* v: how much louder, 40 as it is, 0.5 dB each; h: overtones 2 to 6; or n 0, struck: pitch, how long it rings (0.05 s), a bowl */
static const Pcall PCALL[] = {
    { 0, 0, 0, { 117, 18, 0 } },
    { 0, 0, 0, { 163, 12, 0 } },
    { 0, 0, 0, { 25, 100, 1 } },
    { 0, 0, 0, { 71, 80, 1 } } };
typedef struct { uint8_t call, gap, again, rest, soft, deep, vary, span, tuned; } Pwhat;
static const Pwhat PWHAT[] = { { 0, 5, 2, 22, 4, 12, 0, 1, 1 }, { 1, 8, 3, 13, 9, 11, 0, 1, 1 }, { 2, 14, 1, 0, 3, 5, 0, 1, 1 }, { 3, 19, 1, 0, 6, 6, 0, 1, 1 }, { 2, 16, 1, 0, 4, 5, 0, 1, 1 }, { 3, 29, 1, 0, 8, 5, 0, 1, 1 }, { 0, 8, 2, 22, 6, 11, 0, 1, 1 }, { 1, 12, 3, 13, 11, 9, 0, 1, 1 } };
typedef struct { uint8_t first, n, sea, crowd, crowdv; float room; } Place;
static const Place PLACE_[] = { { 0, 2, 0, 0, 0, 0.55f }, { 2, 2, 0, 0, 0, 0.55f }, { 4, 4, 0, 0, 0, 0.55f } };      /* glints, singing stones, both */
#define PMOST 4
#define PTUNES 6
static const int8_t PTUNE[] = { 0, 2, 5, 7, 10, 12 };
