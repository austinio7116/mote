/* The painter: textured, lit, hazy triangles written into the picture and its depth before the engine draws. */
#ifndef PAINT_H
#define PAINT_H
#include "isle.h"
typedef struct { const uint8_t *lv[6]; const uint32_t *lit, *shd; uint8_t cut, pk; } Tex;      /* 64 x 64 and three smaller sizes; 32 colours in light and in shade; cut: colour 0 is a hole; pk: five bits a dot, see gen/pack.py */
typedef struct { uint32_t coat, scarf; float lc, ls; } Dye;     /* which of the 32 colours are coat and scarf, and how light those are */
enum { K_TEX, K_CUT, K_GROUND, K_SEA, K_SHADOW, K_GLOW, K_MAN };
typedef struct { float x, y, z, u, v, l; } PVx;                     /* a corner: camera space, texture dots, light 0..1 */
extern Mat3 P_b; extern Vec3 P_c;
void  paint_begin(void);
PVx   pv(Vec3 w, float u, float v, float l);
int   paint_mark(void); void paint_first(int from, int mid);      /* what came after mid is painted before what came after from */
void  paint_poly(const PVx *q, int n, int tex, int kind, int lift);   /* convex, up to 6 corners */
void  paint_quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int tex, int kind, float u0, float v0, float u1, float v1, float l0, float l1);  /* a,b bottom (v1); c,d top (v0) */
void  paint_card(Vec3 foot, float w, float h, int tex, float l);      /* an upright picture that turns to the camera */
void  paint_shadow(const Vec3 *p, int n);                              /* a convex patch of ground out of the sun */
float sunlight(Vec3 n);
/* bodies: rings of ovals along an axis */
typedef struct { float y, rx, rz, ox, oz; } Ring;
void  loft(Vec3 o, const Mat3 *b, const Ring *r, int nr, int sides, int tex, float u0, float u1, float v0, float v1, float dark);
void  box(Vec3 o, const Mat3 *b, float x0, float x1, float y0, float y1, float z0, float z1, int tex, int su, int sv, float dark);   /* one swatch of a sheet */
extern int g_man, g_white; extern float g_lmin; extern int g_pt, g_pv; extern uint8_t *g_gmap; void paint_init(void);               /* the kind of ground, 2 m to a dot, 4 bits */
uint16_t paint_haze(float dist, int sx);
#include "tex.h"
#define TX_ME TX_COUNT                                        /* your own clothes */
extern Tex g_metex;
#define NITEX 36
#define TX_I0 (TX_COUNT + 1)                                   /* the sheets of weapons and things */
#define TX_RING (TX_I0 + NISH_)                                /* plain colours: how good a thing is, light round someone */
#define NISH_ 8
#define TX_CARD (TX_I0 + NITEX)                                /* the same sheets on far pictures, which are drawn larger */
#define TX_NEAR (TX_CARD + NITEX)                              /* and on what lies near, drawn larger than in the hand */
#define TX_BIG (TX_NEAR + NITEX)                               /* and on the plane: always the finest */
extern Tex g_itex[NITEX]; extern uint8_t g_ilod[3][256];
/* arms.c */
float gun_sc(int g);
typedef struct { float aim, rel, pump; int parts, mine; Vec3 at; } Hold;      /* at: the point aimed at; how a weapon is held: at the shoulder 0..1, how far it is loaded or -1, the pump back */
extern Hold g_hold; extern Vec3 g_aimp; float hold_sc(int g, float aim); void hold_keep(int id); Vec3 hold_last(float *len); void hold_of(const Actor *a); float hold_mag(float rel); Vec3 hold_muzzle(const Actor *a, Vec3 *dir);
void hold_pose(int g, Vec3 hip, float yaw, float pitch, float run, float phase, float kick, const Hold *h, float sc, Vec3 *grip, Mat3 *G, Vec3 *left); void hold_draw(int g, Vec3 grip, const Mat3 *G, float sc, float dist);
void arms_begin(float f); void thing_draw(int t, Vec3 p, const Mat3 *b, float sc); void thing_card(int t, Vec3 p, float w); void ring_draw(Vec3 p, float r, float w, int col, int n); void loot_draw(int t, int rare, Vec3 p, float d, int i); void chest_draw(Vec3 p, float yaw, int kind); void crate_frame(Vec3 p, const Mat3 *b); void pick_draw(Vec3 p, const Mat3 *b);
void icon_draw(uint16_t *fb, int t, int cx, int cy, int half, int dim); int icon_w(int t, int half); void ppic_draw(uint16_t *fb, int k, int X, int Y, int dim); void show_draw(int g, int parts, int hot); void plane_draw(Vec3 p, const Mat3 *b); void drop_chute(Vec3 p, const Mat3 *b); extern const char *const THING[]; void rise_draw(Vec3 p, float u, int col); float px_at(Vec3 p);
#endif
