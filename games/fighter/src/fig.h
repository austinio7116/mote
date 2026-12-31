/* A fighter's body as design/build.py writes it, and the pose it can take. */
#ifndef FIG_H
#define FIG_H
#include <stdint.h>
#include <stdbool.h>
#ifdef MOTE_HOST
#define HOT __attribute__((noinline))
#else
#define HOT __attribute__((noinline, section(".ramtext.fig")))      /* runs from memory, not flash */
#endif
/* the library is very slow with angles of more than about 200, and everything that swings with the clock gets there after a few seconds: whole turns are taken away first */
static inline float turns_off(float x) { return x > 100 || x < -100 ? x - (float)(int)(x * .15915494f) * 6.2831853f : x; }
static __attribute__((noinline)) float sin_(float x) { return sinf(turns_off(x)); }
static __attribute__((noinline)) float cos_(float x) { return cosf(turns_off(x)); }
#define sinf(x) sin_(x)
#define cosf(x) cos_(x)
enum { B_PELVIS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_CLAVL, B_ARML, B_FOREL, B_HANDL, B_CLAVR, B_ARMR, B_FORER, B_HANDR, B_THIGHL, B_SHINL, B_FOOTL, B_TOEL, B_THIGHR, B_SHINR, B_FOOTR, B_TOER, B_X, NBONE = 29 };
typedef struct { int16_t p[3]; uint8_t a, b, w, n; } FigPlace;      /* a tenth of a millimetre; two bones, the share of the first; how many corners stand here */
typedef struct { int8_t n[3]; uint8_t u, v; } FigCorner;           /* in the order of the places */
typedef struct {
    FigPlace *p; int8_t (*n)[3]; const uint8_t *pal; float j[29][3], e[8][3]; const uint8_t (*c)[3];      /* joints; ends of the hanging things; their parent, first bone, length and softness */
    uint16_t np, nv, nf, nsolid; uint8_t nc, sh, nlit;                        /* faces after nsolid are seen from both sides; colours from nlit on glow */
} Fig;
#endif
