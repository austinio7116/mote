/* The new look: grounds, light through water, weed, reef, creatures. */
#include "look.h"
static uint8_t s_ca[96 * 96];
static void light_step(void) { float t = s_time * 7.0f; int f = (int)t % 24, g = (f + 1) % 24, k = (int)((t - floorf(t)) * 16); const uint8_t *a = N_ca + f * 4608, *b = N_ca + g * 4608; for (int i = 0; i < 4608; i++) { int u = a[i], v = b[i]; s_ca[i * 2] = (uint8_t)(((u & 15) * (16 - k) + (v & 15) * k) >> 4); s_ca[i * 2 + 1] = (uint8_t)(((u >> 4) * (16 - k) + (v >> 4) * k) >> 4); } }
static inline int wrap96(int v) { v %= 96; return v < 0 ? v + 96 : v; }
#undef LIGHT
#define LIGHT(x, y) (s_ca[wrap96(y) * 96 + wrap96(x)])
static const uint8_t *const NG[7] = { N_sand, N_weed, N_coral, N_slate, N_rock, N_pale, N_cliff }; static const uint16_t *const NGP[7] = { N_sandP, N_weedP, N_coralP, N_slateP, N_rockP, N_paleP, N_cliffP };
static inline uint16_t tile(int k, int x, int y) { return NGP[k][NG[k][(unsigned)(y + 11200) % 112 * 112 + (unsigned)(x + 11200) % 112]]; }
static inline uint16_t lift(uint16_t c, int k) { int r = c >> 11, g = c >> 5 & 63, b = c & 31; r += (r * k >> 5) + (k >> 3); g += (g * k >> 5) + (k >> 2); b += (b * k >> 5) + (k >> 3); return (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)); }      /* brighter in its true colour, so a pattern under sunlight is still that pattern */
