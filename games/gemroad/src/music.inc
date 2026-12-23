/* The music: a small music box, played as it goes. Every place has its scale, its pace and its tune; nothing is recorded. */
typedef struct { uint32_t ph, st; int32_t v; uint8_t soft; } Note;
static Note s_nt[4]; static int16_t s_sin[256]; static volatile int s_mgo; static uint32_t s_mr = 9; static int s_mclk, s_mstep, s_mplace; static uint8_t s_tune[2][16];
static const uint8_t SCALE[6][5] = { { 0, 2, 4, 7, 9 }, { 0, 3, 5, 7, 10 }, { 0, 2, 5, 7, 9 }, { 0, 1, 5, 7, 8 }, { 0, 2, 4, 7, 11 }, { 0, 2, 3, 7, 9 } };
static const uint8_t PSC[NSTOP] = { 0, 4, 2, 3, 3, 5, 1, 2, 2, 3, 5, 0, 1, 2, 4, 0, 4, 1, 2, 5, 4 };
static uint32_t mrnd(void) { s_mr ^= s_mr << 13; s_mr ^= s_mr >> 17; s_mr ^= s_mr << 5; return s_mr; }
static void music_place(int p) { s_mplace = p; s_mr = (uint32_t)p * 7919u + 31u; for (int k = 0; k < 2; k++) { int d = 3 + (int)(mrnd() % 4); for (int i = 0; i < 16; i++) { d += (int)(mrnd() % 5) - 2; if (d < 0) d = 1; if (d > 9) d = 8; s_tune[k][i] = (uint8_t)((mrnd() % 100) < ((i & 1) ? 34u : 74u) ? d + 1 : 0); } } s_tune[0][0] = 4; }
static void strike(int i, int semi, int v, int soft) { float f = 220.0f * powf(2.0f, (float)semi / 12.0f); s_nt[i].st = (uint32_t)(f * (4294967296.0f / 22050.0f)); s_nt[i].v = v << 12; s_nt[i].soft = (uint8_t)soft; }
static int music_fill(int16_t *out, int n) {
    if (!s_mgo) { for (int i = 0; i < n; i++) out[i] = 0; return n; }
    int beat = 22050 * (22 + s_mplace % 4 * 3) / 100, key = (s_mplace * 5) % 7 - 3; const uint8_t *sc = SCALE[PSC[s_mplace]];
    for (int i = 0; i < n; i++) {
        if (--s_mclk <= 0) {
            s_mclk = beat; int st = s_mstep & 15, bar = (s_mstep >> 4) & 3, t = s_tune[bar == 2][st]; s_mstep++;
            if (t && !(bar == 3 && st > 11)) { int d = t - 1 + (bar == 1 && st > 8 ? 1 : 0); strike(s_mstep & 1, 12 + key + sc[d % 5] + 12 * (d / 5), 560, 0); }
            if ((st & 7) == 0) { static const int8_t B[4] = { 0, 3, 1, 0 }; strike(2, key - 12 + sc[B[bar] + (st ? 1 : 0)], 760, 1); }
            if ((st & 7) == 4) strike(3, key + sc[(bar + 2) % 5], 380, 1);
        }
        int32_t s = 0; for (int k = 0; k < 4; k++) { Note *q = &s_nt[k]; if (q->v < 4096) continue; q->ph += q->st; int32_t a = s_sin[q->ph >> 24], b = s_sin[(q->ph * 3) >> 24]; s += ((a + (q->soft ? 0 : b >> 3)) * (q->v >> 12)) >> 12; if (!(i & 7)) q->v -= q->v >> (q->soft ? 11 : 10); }
        out[i] = (int16_t)s;
    }
    return n;
}
static int sound_fill(int16_t *out, int n);
static void music_init(void) { for (int i = 0; i < 256; i++) s_sin[i] = (int16_t)(4096 * sn((float)i * 6.2831853f / 256)); music_place(0); mote->audio_set_stream(sound_fill); }
