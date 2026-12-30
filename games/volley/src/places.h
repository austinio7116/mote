/* made by tools/ambience/make.py volley from calls.py: the voices of the places. A point: steps of 32 samples, pitch (46 to the octave above 200 Hz), loudness (0.75 dB each, 0 silent) */
static const uint8_t PC_cricket[] = { 0,153,34, 7,151,50, 8,152,30, 6,153,58, 10,151,41, 10,153,0, 4,154,56, 7,151,57, 8,152,42, 5,152,62, 7,151,49, 7,154,45, 5,152,62, 10,151,39, 9,154,0, 5,154,58, 7,151,56, 8,152,43, 5,153,63, 7,151,50, 7,152,49, 6,152,63, 18,152,0, 5,154,58, 7,151,56, 8,153,45, 6,152,63, 7,151,44, 6,152,49, 5,152,60, 4,152,33, 4,152,0 };
typedef struct { const uint8_t *d; uint8_t n, v, h[5]; } Pcall;      /* v: how much louder, 40 as it is, 0.5 dB each; h: overtones 2 to 6; or n 0, struck: pitch, how long it rings (0.05 s), a bowl */
static const Pcall PCALL[] = {
    { 0, 0, 0, { 18, 80, 0 } },
    { 0, 0, 0, { 45, 70, 0 } },
    { 0, 0, 0, { 75, 14, 0 } },
    { 0, 0, 0, { 95, 12, 0 } },
    { 0, 0, 0, { 61, 16, 0 } },
    { PC_cricket, 32, 45, { 0, 3, 0, 0, 0 } } };
typedef struct { uint8_t call, gap, again, rest, soft, deep, vary, span, tuned; } Pwhat;
static const Pwhat PWHAT[] = { { 0, 122, 4, 150, 8, 4, 0, 1, 0 }, { 1, 109, 5, 120, 9, 4, 0, 1, 0 }, { 2, 11, 6, 36, 12, 9, 6, 3, 0 }, { 5, 19, 4, 32, 16, 5, 3, 1, 0 }, { 0, 122, 4, 150, 9, 4, 0, 1, 0 }, { 5, 26, 4, 32, 17, 5, 3, 1, 0 }, { 5, 16, 5, 32, 15, 5, 3, 1, 0 }, { 5, 22, 4, 32, 17, 5, 3, 1, 0 }, { 5, 13, 5, 32, 15, 5, 3, 1, 0 }, { 1, 115, 5, 120, 10, 4, 0, 1, 0 }, { 5, 10, 6, 32, 14, 6, 4, 1, 0 }, { 2, 19, 5, 38, 14, 8, 6, 3, 0 }, { 5, 26, 4, 32, 17, 5, 3, 1, 0 }, { 5, 11, 5, 32, 14, 6, 4, 1, 0 } };
typedef struct { uint8_t first, n, sea, crowd, crowdv; float room; } Place;
static const Place PLACE_[] = { { 0, 0, 0, 1, 30, 0.30f }, { 0, 1, 0, 1, 30, 0.30f }, { 1, 0, 0, 1, 42, 0.34f }, { 1, 0, 0, 1, 32, 0.32f }, { 1, 0, 0, 1, 24, 0.30f }, { 1, 1, 0, 1, 30, 0.32f }, { 2, 0, 0, 1, 16, 0.26f }, { 2, 1, 0, 1, 18, 0.40f }, { 3, 0, 0, 1, 46, 0.50f }, { 3, 0, 0, 0, 0, 0.30f }, { 3, 0, 0, 1, 28, 0.30f }, { 3, 2, 0, 1, 28, 0.30f }, { 5, 1, 0, 1, 42, 0.34f }, { 6, 1, 0, 1, 32, 0.32f }, { 7, 1, 0, 1, 24, 0.30f }, { 8, 2, 0, 1, 28, 0.32f }, { 10, 1, 0, 1, 14, 0.26f }, { 11, 2, 0, 1, 16, 0.40f }, { 13, 0, 0, 1, 46, 0.50f }, { 13, 1, 0, 0, 0, 0.30f } };      /* london, paris, new york, melbourne, monaco, rome, desert, alps, arena, park, london night, paris night, new york night, melbourne night, monaco night, rome night, desert night, alps night, arena night, park night */
#define PMOST 2
#define PTUNES 1
static const int8_t PTUNE[] = { 0 };
#define PLACE_CLIP
static const MoteSound *const PCROWD[] = { &crowdlow_snd };
