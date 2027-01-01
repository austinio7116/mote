/* What each thing sounds like: clean knocks, clicks and thumps, each a few struck notes that die away (ring.inc); no hiss or rustle anywhere, and notes to a tune only for a hole well played. */
#include "ring.inc"
enum { S_TICK, S_SET, S_DRIVE, S_IRON, S_PUTT, S_SANDHIT, S_PURE, S_LAND, S_GREEN, S_SAND, S_SPLASH, S_CUP, S_NO, S_PAR, S_BIRDIE, S_GREAT, S_SWISH, S_TRUNK, S_BURN, NSND };
typedef struct { uint8_t r, two; int8_t note; float v, at; } Layer;      /* two: this one or the next, by chance; note: half tones up; at: seconds later */
static const Layer SND[NSND][5] = {      /* the club coming down (S_SWISH) makes no sound: it could only be a hiss */
    [S_TICK] = { { R_TICK, 0, 0, .35f } }, [S_SET] = { { R_TICK, 0, 5, .60f } }, [S_NO] = { { R_TOCK, 0, -7, 1.0f }, { R_TOCK, 0, -12, 1.0f, .14f } },
    [S_DRIVE] = { { R_DRIVE1, 1, 0, 1.1f } }, [S_IRON] = { { R_IRON1, 1, 0, 1.0f } }, [S_PUTT] = { { R_PUTT1, 1, 0, .70f } }, [S_SANDHIT] = { { R_SAND1, 1, 0, 1.0f } },
    [S_LAND] = { { R_LAND, 0, 0, 1.0f } }, [S_GREEN] = { { R_LAND, 0, 0, 1.0f } }, [S_SAND] = { { R_SAND1, 1, 0, 1.0f } }, [S_SPLASH] = { { R_WATER, 0, 0, 1.9f } }, [S_CUP] = { { R_CUP, 0, 0, 1.1f } }, [S_TRUNK] = { { R_TREE, 0, 0, 1.0f } }, [S_BURN] = { { R_WATER, 0, -10, 1.5f }, { R_LAND, 0, -7, 1.0f }, { R_TOCK, 0, -14, .8f, .10f } },
    [S_PURE] = { { R_DING, 0, 19, .50f, .05f } }, [S_PAR] = { { R_DING, 0, 0, .80f, .25f }, { R_DING, 0, 7, .80f, .40f } }, [S_BIRDIE] = { { R_DING, 0, 0, .90f, .25f }, { R_DING, 0, 4, .90f, .37f }, { R_DING, 0, 7, .95f, .49f }, { R_DING, 0, 12, .85f, .66f } },
    [S_GREAT] = { { R_DING, 0, 0, .95f, .25f }, { R_DING, 0, 7, .95f, .36f }, { R_DING, 0, 12, .95f, .47f }, { R_DING, 0, 16, .90f, .58f }, { R_DING, 0, 19, .85f, .75f } },
};
static uint32_t s_toss = 1; static int toss(void) { s_toss = s_toss * 1664525u + 1013904223u; return s_toss >> 30 & 1; }      /* not rf(): a sound must never change the game */
static void sfx(int n, float vol) { for (int i = 0; i < 5 && SND[n][i].v > 0; i++) { const Layer *l = &SND[n][i]; ring_play(l->r + (l->two ? toss() : 0), l->v * vol, powf(2, l->note / 12.0f), 0, l->at); } }
/* ---- the ball being struck: a wood, an iron, a wedge and a putter */
enum { K_WOOD, K_IRON, K_WEDGE, K_PUTT };
#define NSET 2
#define OLDSET 5      /* the older sound keeps the number it was saved under when there were six; every other number is the real one */
static const char *const SETNAME[NSET] = { "REAL HITS", "OLD GAME" }; static uint8_t s_set;
static const float HITV[4] = { 1.15f, 1.15f, 1.05f, .74f };
/* power 0..1.1, clean 1 (struck perfectly) .. 0 (badly), lie: what the ball lay on */
static void shot_sound(int club, float power, float clean, int lie) {
    const int k = club == PUTTER ? K_PUTT : CLUB[club].kind <= C_HYBRID ? K_WOOD : club >= PW ? K_WEDGE : K_IRON, rough = lie == ROUGH || lie == DEEP || lie == TREE || lie == OUTB; const float loud = k == K_PUTT ? .42f + .8f * power : .37f + .55f * power, soft = lie == SAND ? .55f : lie == DEEP || lie == TREE ? .75f : lie == ROUGH ? .9f : 1;
    const float ratio = (k == K_WOOD ? 1 + (220 - CLUB[club].carry) * .0020f : k != K_PUTT ? 1 + (182 - CLUB[club].carry) * .0015f : 1) * (k == K_PUTT ? 1 : .88f + .12f * clean) * (.94f + .06f * power);      /* a shorter club speaks a little higher; a poor or a slow strike lower */
    const float dull = (k == K_PUTT ? .3f : .6f) * (power < 1 ? 1 - power : 0) + (k == K_PUTT ? 0 : .7f * (1 - clean) + (rough ? .4f : lie == SAND ? .6f : 0)), v = HITV[k] * loud * soft;      /* a soft, a poor or a buried strike loses its top */
    if (s_set) { static const float HZ[4] = { 1, 1.2f, 1, .75f }, V[4] = { 1, .9f, .76f, .62f }; ring_play(R_CHIME, V[k] * v, HZ[k] * ratio, 0, 0); if (k != K_PUTT) ring_play(R_CHIME, V[k] * v * .45f * clean, HZ[k] * ratio * 1.5f, 0, 0); }
    else ring_play((k == K_PUTT ? R_PUTT1 : k == K_WOOD ? R_DRIVE1 : R_IRON1) + toss(), v, ratio, dull, 0);
    if (k == K_PUTT) return; if (lie == SAND) ring_play(R_SAND1 + toss(), .8f * loud, 1, 0, 0); else if (rough) ring_play(R_LAND, (lie == ROUGH ? .25f : .45f) * loud, 1, 0, 0);
}
