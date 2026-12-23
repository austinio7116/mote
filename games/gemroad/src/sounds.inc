#include "bell.sfx.h"
#include "boom.sfx.h"
#include "brush.sfx.h"
#include "bub.sfx.h"
#include "crack.sfx.h"
#include "flame.sfx.h"
#include "g0.sfx.h"
#include "g1.sfx.h"
#include "g2.sfx.h"
#include "g3.sfx.h"
#include "g4.sfx.h"
#include "g5.sfx.h"
#include "g6.sfx.h"
#include "g7.sfx.h"
#include "glint.sfx.h"
#include "h0.sfx.h"
#include "h1.sfx.h"
#include "h2.sfx.h"
#include "h3.sfx.h"
#include "h4.sfx.h"
#include "h5.sfx.h"
#include "h6.sfx.h"
#include "h7.sfx.h"
#include "ice.sfx.h"
#include "low.sfx.h"
#include "no.sfx.h"
#include "sandy.sfx.h"
#include "sea.sfx.h"
#include "sky.sfx.h"
#include "sub.sfx.h"
#include "thud.sfx.h"
#include "tick.sfx.h"
#include "whoosh.sfx.h"
/* What each thing sounds like: recipes (assets/<name>.sfx, made by assets/sounds.py, open them in the Studio's Audio tab) laid over each other.
 * The standalone Mote OS plays two recipes at once, so the first two layers of a sound carry it. */
#define N_(i) &g##i##_sfx
#define H_(i) &h##i##_sfx
typedef struct { const MoteSfx *s; float v, at; } Layer;
enum { S_MOVE, S_PICK, S_SWAP, S_NO, S_M0, S_M1, S_M2, S_M3, S_M4, S_M5, S_M6, S_M7, S_LAND, S_SETON, S_MAKEOPAL, S_ROCK, S_ICE, S_SAND, S_CLAM, S_GEODE, S_GREAT, S_BEAM, S_BURST, S_FIRE, S_SEA, S_SKY, S_LINK, S_LUCK, S_STAR0, S_STAR1, S_STAR2, S_WIN, S_LOSE, S_OK, S_REVEAL, S_GOAL, S_TRAVEL, NSND };
#define CH_(i) {{ N_(i), 0.42f, 0 }, { H_(i), 0.13f, 0 }, { &glint_sfx, 0.05f, 0.03f }}
static const Layer SND[NSND][6] = {
    [S_MOVE] = {{ &tick_sfx, 0.09f, 0 }}, [S_PICK] = {{ N_(3), 0.16f, 0 }}, [S_SWAP] = {{ &brush_sfx, 0.30f, 0 }}, [S_NO] = {{ &no_sfx, 0.30f, 0 }},
    [S_M0] = CH_(0), [S_M1] = CH_(1), [S_M2] = CH_(2), [S_M3] = CH_(3), [S_M4] = CH_(4), [S_M5] = CH_(5), [S_M6] = CH_(6), [S_M7] = CH_(7),
    [S_LAND] = {{ H_(1), 0.035f, 0 }}, [S_SETON] = {{ N_(4), 0.30f, 0.05f }, { N_(6), 0.26f, 0.13f }, { &bell_sfx, 0.10f, 0.2f }},
    [S_MAKEOPAL] = {{ N_(2), 0.30f, 0 }, { N_(4), 0.28f, 0.07f }, { N_(5), 0.26f, 0.14f }, { N_(7), 0.26f, 0.21f }, { &bell_sfx, 0.16f, 0.3f }, { &glint_sfx, 0.12f, 0.1f }},
    [S_ROCK] = {{ &crack_sfx, 0.55f, 0 }, { &thud_sfx, 0.40f, 0 }}, [S_ICE] = {{ &ice_sfx, 0.36f, 0 }, { H_(3), 0.12f, 0 }}, [S_SAND] = {{ &sandy_sfx, 0.40f, 0 }}, [S_CLAM] = {{ &bub_sfx, 0.40f, 0 }, { N_(6), 0.24f, 0.12f }},
    [S_GEODE] = {{ &crack_sfx, 0.40f, 0 }, { H_(5), 0.18f, 0.03f }}, [S_GREAT] = {{ &thud_sfx, 0.62f, 0 }, { &crack_sfx, 0.50f, 0 }, { &low_sfx, 0.30f, 0.04f }},
    [S_BEAM] = {{ &whoosh_sfx, 0.60f, 0 }, { &bell_sfx, 0.18f, 0.05f }, { &glint_sfx, 0.14f, 0.06f }}, [S_BURST] = {{ &boom_sfx, 0.80f, 0 }, { &sub_sfx, 0.46f, 0 }}, [S_FIRE] = {{ &flame_sfx, 0.62f, 0 }, { &sub_sfx, 0.36f, 0 }},
    [S_SEA] = {{ &sea_sfx, 0.80f, 0 }, { &bub_sfx, 0.20f, 0.25f }}, [S_SKY] = {{ &sky_sfx, 0.30f, 0 }, { &bell_sfx, 0.13f, 0.12f }, { &glint_sfx, 0.12f, 0.1f }}, [S_LINK] = {{ &whoosh_sfx, 0.28f, 0 }, { N_(5), 0.18f, 0.05f }},
    [S_LUCK] = {{ N_(3), 0.32f, 0 }, { N_(6), 0.30f, 0.09f }}, [S_STAR0] = {{ N_(2), 0.42f, 0 }, { &bell_sfx, 0.14f, 0.02f }}, [S_STAR1] = {{ N_(4), 0.42f, 0 }, { &bell_sfx, 0.16f, 0.02f }}, [S_STAR2] = {{ N_(6), 0.44f, 0 }, { &bell_sfx, 0.22f, 0.02f }, { &glint_sfx, 0.16f, 0.02f }},
    [S_WIN] = {{ N_(0), 0.36f, 0 }, { N_(2), 0.36f, 0.12f }, { N_(4), 0.38f, 0.24f }, { N_(6), 0.38f, 0.36f }, { N_(7), 0.34f, 0.54f }, { &low_sfx, 0.36f, 0 }}, [S_LOSE] = {{ N_(3), 0.34f, 0 }, { N_(1), 0.34f, 0.25f }, { N_(0), 0.36f, 0.5f }, { &low_sfx, 0.34f, 0.5f }},
    [S_OK] = {{ N_(4), 0.22f, 0 }}, [S_REVEAL] = {{ &low_sfx, 0.46f, 0 }, { &sky_sfx, 0.26f, 0.1f }, { N_(2), 0.34f, 0.25f }, { N_(4), 0.34f, 0.4f }, { N_(6), 0.36f, 0.55f }, { &bell_sfx, 0.26f, 0.7f }}, [S_GOAL] = {{ N_(5), 0.30f, 0 }, { N_(7), 0.28f, 0.1f }}, [S_TRAVEL] = {{ &sea_sfx, 0.44f, 0 }, { N_(2), 0.18f, 0.2f }},
};
