/* made by gen/join.py */
enum { TX_G0, TX_G1, TX_G2, TX_G3, TX_G4, TX_G5, TX_G6, TX_G7, TX_SEA, TX_WALL, TX_WIN, TX_WINO, TX_DOOR, TX_DOORO, TX_WALL2, TX_WIN2, TX_WINO2, TX_DOOR2, TX_DOORO2, TX_IN, TX_INWIN, TX_INDOOR, TX_FLOOR, TX_ROOF, TX_FLAT, TX_PLANK, TX_CLIFF, TX_T0, TX_T1, TX_T2, TX_T3, TX_T4, TX_BUSH, TX_TUFT, TX_ROCK, TX_P0, TX_P1, TX_P2, TX_P3, TX_SW, TX_COUNT };
typedef struct { const Tex *tex; const Dye *dye; const uint8_t *sky; const uint16_t *pal; float sun_az, sun_el, haze_near, haze_far, man_min; uint16_t haze_sun, haze_away; uint8_t haze_most, sh_r, sh_g, sh_b; uint16_t storm_a, storm_b, storm_c; } Look;
extern const Look LOOK[3]; extern const Look *g_look; extern const uint8_t JIT[4096];
#define TEX (g_look->tex)
#define DYE (g_look->dye)
#define SKY (g_look->sky)
#define SKY_PAL (g_look->pal)
#define SUN_AZ (g_look->sun_az)
#define SUN_EL (g_look->sun_el)
#define HAZE_NEAR (g_look->haze_near)
#define HAZE_FAR (g_look->haze_far)
#define MAN_MIN (g_look->man_min)
#define HAZE_SUN (g_look->haze_sun)
#define HAZE_AWAY (g_look->haze_away)
#define HAZE_MOST (g_look->haze_most)
#define SH_R (g_look->sh_r)
#define SH_G (g_look->sh_g)
#define SH_B (g_look->sh_b)
#define STORM_A (g_look->storm_a)
#define STORM_B (g_look->storm_b)
#define STORM_C (g_look->storm_c)
