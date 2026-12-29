/* The nations: how good they are, how they line up, what they wear. Ratings 1 to 9: attack, midfield, defence, keeper. The players are made up. */
#include "names.h"
#define T_(r, g, b) RGB(r, g, b)
typedef struct { const char *name, *tag; uint8_t att, mid, def, gk, formation, style; uint16_t kit[3][4]; } Team;      /* kit: shirt, second colour, shorts, socks; at home, away */
static const Team TEAMS[] = {
#define W_ T_(250,250,252)
#define K_ T_(34,34,42)
#define R_ T_(216,34,44)
#define B_ T_(32,82,200)
#define N_ T_(26,36,92)
#define Y_ T_(255,216,42)
#define G_ T_(18,120,66)
#define O_ T_(255,124,24)
#define S_ T_(116,190,244)
#define M_ T_(134,24,46)
    { "ENGLAND", "ENG", 8, 8, 7, 7, 1, 0, {{ W_, W_, N_, W_ }, { R_, R_, W_, R_ }, { N_, W_, N_, W_ }} }, { "BRAZIL", "BRA", 9, 8, 7, 8, 4, 2, {{ Y_, G_, B_, W_ }, { B_, B_, W_, B_ }, { W_, G_, G_, W_ }} },
    { "ARGENTINA", "ARG", 9, 8, 7, 8, 1, 2, {{ S_, W_, K_, W_ }, { N_, N_, N_, N_ }, { T_(120,60,170), W_, T_(120,60,170), W_ }} }, { "FRANCE", "FRA", 9, 8, 8, 8, 1, 0, {{ N_, N_, W_, R_ }, { W_, W_, N_, W_ }, { R_, N_, N_, R_ }} },
    { "SPAIN", "ESP", 8, 9, 7, 7, 1, 2, {{ R_, R_, N_, N_ }, { Y_, Y_, Y_, Y_ }, { N_, R_, N_, R_ }} }, { "GERMANY", "GER", 8, 8, 7, 8, 0, 0, {{ W_, K_, K_, W_ }, { M_, M_, K_, M_ }, { T_(20,130,76), K_, K_, T_(20,130,76) }} },
    { "ITALY", "ITA", 7, 8, 8, 9, 2, 0, {{ B_, B_, W_, B_ }, { W_, W_, B_, W_ }, { K_, B_, K_, B_ }} }, { "NETHERLANDS", "NED", 8, 8, 8, 7, 1, 2, {{ O_, O_, O_, O_ }, { W_, O_, N_, W_ }, { N_, O_, N_, O_ }} },
    { "PORTUGAL", "POR", 8, 8, 7, 7, 1, 3, {{ M_, M_, G_, M_ }, { W_, M_, M_, W_ }, { T_(60,186,172), M_, K_, T_(60,186,172) }} }, { "BELGIUM", "BEL", 8, 7, 6, 8, 2, 0, {{ R_, K_, R_, R_ }, { W_, R_, R_, W_ }, { K_, Y_, K_, Y_ }} },
    { "CROATIA", "CRO", 7, 8, 7, 7, 1, 2, {{ W_, R_, W_, B_ }, { N_, N_, N_, N_ }, { S_, R_, W_, S_ }} }, { "URUGUAY", "URU", 7, 7, 7, 7, 0, 1, {{ S_, S_, K_, K_ }, { W_, S_, S_, W_ }, { R_, R_, R_, R_ }} },
    { "SCOTLAND", "SCO", 5, 7, 6, 6, 3, 1, {{ N_, N_, W_, N_ }, { W_, N_, N_, W_ }, { Y_, Y_, Y_, Y_ }} }, { "WALES", "WAL", 6, 6, 6, 6, 3, 1, {{ R_, R_, R_, R_ }, { W_, R_, R_, W_ }, { K_, R_, K_, R_ }} },
    { "IRELAND", "IRL", 5, 5, 6, 7, 3, 1, {{ T_(30,170,90), W_, W_, W_ }, { W_, T_(30,170,90), T_(30,170,90), W_ }, { N_, T_(30,170,90), N_, T_(30,170,90) }} }, { "NORWAY", "NOR", 8, 7, 5, 6, 1, 1, {{ R_, W_, W_, N_ }, { W_, R_, R_, W_ }, { N_, R_, N_, R_ }} },
    { "SWEDEN", "SWE", 7, 6, 6, 6, 0, 1, {{ Y_, Y_, B_, Y_ }, { B_, B_, B_, B_ }, { W_, W_, W_, W_ }} }, { "DENMARK", "DEN", 6, 7, 7, 7, 1, 0, {{ R_, W_, W_, R_ }, { W_, W_, R_, W_ }, { K_, R_, K_, R_ }} },
    { "POLAND", "POL", 7, 6, 6, 7, 0, 1, {{ W_, W_, R_, W_ }, { R_, R_, R_, R_ }, { K_, W_, K_, W_ }} }, { "TURKEY", "TUR", 7, 7, 6, 6, 1, 0, {{ R_, R_, R_, R_ }, { W_, R_, R_, W_ }, { K_, R_, K_, R_ }} },
    { "MOROCCO", "MAR", 7, 7, 8, 8, 1, 3, {{ R_, G_, G_, R_ }, { W_, R_, R_, W_ }, { T_(20,130,76), T_(20,130,76), T_(20,130,76), T_(20,130,76) }} }, { "SENEGAL", "SEN", 7, 7, 7, 7, 1, 3, {{ W_, W_, W_, W_ }, { T_(30,150,80), T_(30,150,80), W_, W_ }, { K_, W_, K_, W_ }} },
    { "NIGERIA", "NGA", 8, 6, 6, 6, 4, 3, {{ T_(40,180,100), W_, W_, W_ }, { W_, T_(40,180,100), T_(40,180,100), W_ }, { K_, T_(40,180,100), K_, T_(40,180,100) }} }, { "GHANA", "GHA", 7, 6, 6, 5, 0, 3, {{ W_, K_, W_, W_ }, { R_, Y_, R_, R_ }, { K_, W_, K_, W_ }} },
    { "EGYPT", "EGY", 8, 6, 6, 6, 1, 1, {{ R_, W_, W_, K_ }, { W_, W_, K_, W_ }, { K_, R_, K_, R_ }} }, { "CAMEROON", "CMR", 7, 6, 6, 7, 0, 1, {{ T_(30,150,80), R_, R_, Y_ }, { Y_, Y_, Y_, Y_ }, { W_, W_, W_, W_ }} },
    { "JAPAN", "JPN", 7, 7, 7, 6, 2, 2, {{ B_, W_, B_, B_ }, { W_, B_, B_, W_ }, { R_, R_, R_, R_ }} }, { "SOUTH KOREA", "KOR", 7, 7, 6, 6, 0, 0, {{ R_, R_, K_, R_ }, { W_, R_, R_, W_ }, { K_, R_, K_, R_ }} },
    { "AUSTRALIA", "AUS", 5, 6, 6, 7, 0, 1, {{ Y_, G_, G_, W_ }, { N_, N_, N_, N_ }, { W_, W_, W_, W_ }} }, { "MEXICO", "MEX", 6, 7, 6, 7, 1, 0, {{ T_(20,140,84), W_, W_, R_ }, { W_, R_, W_, W_ }, { K_, T_(20,140,84), K_, T_(20,140,84) }} },
    { "USA", "USA", 7, 7, 6, 6, 1, 0, {{ W_, R_, N_, W_ }, { N_, N_, N_, N_ }, { R_, R_, R_, R_ }} }, { "CANADA", "CAN", 7, 6, 6, 6, 1, 3, {{ R_, R_, R_, R_ }, { W_, R_, R_, W_ }, { K_, R_, K_, R_ }} },
};
#define NTEAM ((int)(sizeof TEAMS / sizeof *TEAMS))
static int s_side[2]; static const uint16_t *s_wear[2];
static int apart_(uint16_t a, uint16_t b) {      /* how well two shirts can be told apart, 0 to 100 and up: light against dark counts most, then two strong colours that differ. White against yellow is not enough */
    const float r[2] = { (a >> 11) * 8.2f, (b >> 11) * 8.2f }, g[2] = { ((a >> 5) & 63) * 4.05f, ((b >> 5) & 63) * 4.05f }, l[2] = { (a & 31) * 8.2f, (b & 31) * 8.2f }; float y[2], h[2], c[2];
    for (int i = 0; i < 2; i++) { y[i] = .3f * r[i] + .59f * g[i] + .11f * l[i]; const float u = r[i] - .5f * (g[i] + l[i]), v = .866f * (g[i] - l[i]); c[i] = sqrtf(u * u + v * v); h[i] = atan2f(v, u) * 57.3f; }
    float d = fabsf(h[0] - h[1]); if (d > 180) d = 360 - d; return (int)(fabsf(y[0] - y[1]) * .39f + (c[0] > 70 && c[1] > 70 ? d * .42f : fabsf(c[0] - c[1]) * .05f)); }
#define CLEAR 40
static void strips(int h, int a, int *kh, int *ka) {      /* the home side in its first strip, the visitors in the first of their three that is clear against it */
    int best = -1; *kh = *ka = 0; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { const uint16_t *p = TEAMS[h].kit[i], *q = TEAMS[a].kit[j]; int d = apart_(p[0], q[0]); if (p[1] == q[0] && p[1] != p[0]) d -= 8; if (d >= CLEAR) { *kh = i; *ka = j; return; } if (d > best) { best = d; *kh = i; *ka = j; } } }
static void kit_shades(uint16_t *k, const uint16_t *c) { for (int p = 0; p < NC; p++) { k[p * 3] = mixc(c[p], RGB(26,24,72), 14); k[p * 3 + 1] = mixc(c[p], RGB(30,30,80), 5); k[p * 3 + 2] = mixc(c[p], RGB(255,252,226), 3); } }
static void looks(int n, const uint8_t **s, const uint8_t **q) {      /* skin and hair of player n (side * 11 + place) */
    static const uint8_t SK[5][6] = { {248,200,160,212,150,112}, {232,178,132,192,130,90}, {198,140,96,156,102,66}, {146,96,64,110,68,44}, {104,68,48,76,48,34} }, HA[5][3] = { {44,30,22}, {28,24,26}, {110,68,34}, {212,168,84}, {150,70,30} };
    const uint32_t r = (uint32_t)(n * 2654435761u) >> 8; *s = SK[r % 5]; *q = HA[r % 5 > 2 ? (r >> 5) % 2 : (r >> 5) % 5]; }
static uint16_t who_(int i);
static void kits_on(void) {      /* what everybody wears, in three lights */
    static const uint16_t GKC[6] = { T_(90,230,140), T_(255,150,40), T_(255,96,190), T_(250,236,70), T_(80,214,250), T_(150,90,230) }; uint16_t gkc[2] = { 0, 0 }; for (int t = 0; t < 2; t++) { int b = t, bd = -1; for (int j = 0; j < 6; j++) { const int c = (t + j) % 6; int d = apart_(GKC[c], s_wear[0][0]); const int e = apart_(GKC[c], s_wear[1][0]); if (e < d) d = e; if (t && GKC[c] == gkc[0]) continue; if (d >= CLEAR) { b = c; break; } if (d > bd) { bd = d; b = c; } } gkc[t] = GKC[b]; }      /* the keepers: unlike both teams */
    for (int i = 0; i < NP; i++) { const int t = TEAM(i), n = who_(i); const uint32_t r = (uint32_t)(n * 2654435761u) >> 8; const uint8_t *s, *q; looks(n, &s, &q); uint16_t *k = s_kit[i]; const uint16_t *w = s_wear[t]; const int gk = KEEPER(i); static const uint16_t BO[4] = { T_(60,56,70), T_(250,250,250), T_(255,226,60), T_(255,90,60) };
        const uint16_t c[NC] = { RGB(q[0], q[1], q[2]), RGB(s[0], s[1], s[2]), gk ? gkc[t] : w[0], gk ? gkc[t] : w[1], gk ? K_ : w[1] != w[0] ? w[1] : w[2], gk ? K_ : w[2], gk ? gkc[t] : w[3], BO[(r >> 9) & 3], gk ? T_(250,250,250) : RGB(s[0], s[1], s[2]), 0xffff, T_(30,26,40) }; kit_shades(k, c); } }
static void teams_on(int h, int a, int cpu, int level, float secs) {
    s_side[0] = h; s_side[1] = a; const Team *x = &TEAMS[h], *y = &TEAMS[a]; int kh, ka; strips(h, a, &kh, &ka); s_wear[0] = x->kit[kh]; s_wear[1] = y->kit[ka];
    kits_on();
    crowd_look(s_wear[0][0], s_wear[1][0]); Side q[2]; for (int t = 0; t < 2; t++) { const Team *m = &TEAMS[s_side[t]]; q[t] = (Side){ m->formation, m->style, (uint8_t)(t || cpu), (uint8_t)level, m->att, m->mid, m->def, m->gk, (uint8_t)s_side[t] }; } match_start(q[0], q[1], secs); s_cx = s_cy = 0; }
