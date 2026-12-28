/* The sound of moving one square: four tiny drops of water one after another, tuned to the chord the music is on, and now and then a hint of a note.
 * Made live and heard through the sea's echo and room; with the music off it still sounds, without them. The game says swim_ask++ for each square; everything else belongs to the sound side. */
#define SWIM_LOUD .139f      /* the drops */
#define SWIM_NOTE .0536f     /* the note under them */
typedef struct { uint8_t on, note, deep; int t; float f, g, w, p, q; } SwimV;
static volatile uint8_t swim_ask; static struct { uint8_t got; int last, run; float quiet; uint32_t dice; SwimV v[14]; } SW = { .quiet = 9, .dice = 77 };
static float mv_dice(float a, float b) { SW.dice = SW.dice * 1664525u + 1013904223u; return a + (b - a) * (float)(SW.dice >> 16) * (1 / 65536.f); }
static void mv_add(int note, int deep, float f, float g, float after) { SwimV *b = SW.v; for (int i = 0; i < 14; i++) { if (!SW.v[i].on) { b = &SW.v[i]; break; } if (SW.v[i].t > b->t) b = &SW.v[i]; } *b = (SwimV){ .on = 1, .note = (uint8_t)note, .deep = (uint8_t)deep, .f = f * (1 / mu_FS), .g = g, .w = mv_dice(0, 1), .t = -(int)(after * mu_FS) / 32 * 32 }; }
/* a note of the chord that is sounding, from lo to hi and not far from the one before */
static float mv_chord(int lo, int hi) {
    int c[40], n = 0, near = 0; if (MU.piece >= 0 && MU.vol > 0) for (int i = 0; i < mu_SV; i++) { const mu_SeaV *v = &mu_sv[i]; if (!v->on || (v->ins != mu_SWELL && v->ins != mu_DEEP) || v->t > v->len * .95f * mu_FS) continue; int m = (int)(69.5f + 12 * log2f(v->f * mu_FS / 440)); while (m >= lo) m -= 12; while (m < lo) m += 12; for (; m <= hi && n < 40; m += 12) { int k = 0; while (k < n && c[k] != m) k++; if (k == n) c[n++] = m; } }
    if (!n) for (int m = lo; m <= hi; m++) if (1 << m % 12 & (1 << 2 | 1 << 4 | 1 << 7 | 1 << 9 | 1 << 11)) c[n++] = m;      /* no music: five notes that go together */
    for (int k = 0; k < n; k++) if (c[k] != SW.last && c[k] - SW.last <= 5 && SW.last - c[k] <= 5) c[near++] = c[k];
    SW.last = c[(int)mv_dice(0, (near ? near : n) - .001f)]; return 440 * powf(2, (SW.last - 69) * (1 / 12.f)); }
static void mv_run(void) {      /* 32 samples */
    memset(mv_out, 0, sizeof mv_out); memset(mv_send, 0, sizeof mv_send); SW.quiet += 32 / mu_FS;
    if (SW.got != swim_ask) { SW.got = swim_ask; static const float G[4] = { .48f, .8f, .6f, .32f }; const float a = mv_dice(.8f, 1), f = mv_chord(55, 63) * 1.48f;
        for (int i = 0; i < 4; i++) mv_add(0, !(i & 1), f * (1 + .13f * i) * mv_dice(.94f, 1.06f), a * G[i] * SWIM_LOUD, i * .062f + mv_dice(0, .010f));
        if (SW.quiet > .4f) SW.run = 0; SW.quiet = 0; if (SW.run++ % 3 == 0) mv_add(1, 0, mv_chord(58, 72), a * SWIM_NOTE, .03f); }      /* the first square, then every third of a run */
    int any = 0; for (int i = 0; i < 14; i++) { SwimV *v = &SW.v[i]; if (!v->on) continue; if (v->t < 0) { v->t += 32; continue; } any = 1;
        const float t = v->t / mu_FS, t1 = t + 32 / mu_FS, D = v->note ? .28f : v->deep ? .060f : .032f + .02f * v->w, at = v->note ? .030f : v->deep ? .012f : .006f, e0 = expf(-t / D) * (t < at ? t / at : 1), e1 = expf(-t1 / D) * (t1 < at ? t1 / at : 1); v->t += 32; if (t > .03f && e1 < .004f) { v->on = 0; continue; }
        float a = v->g * e0; const float d = (v->g * e1 - a) / 32;
        if (v->note) for (int n = 0; n < 32; n++) { v->p += v->f; v->q += v->f * 1.003f; mv_out[n] += a * (.6f * mu_si(v->p) + .4f * mu_si(v->q) + .10f * mu_si(v->p * 2)); a += d; }
        else { const float f = v->f * (1 + t * (v->deep ? 4.5f : 6 + 4 * v->w)); for (int n = 0; n < 32; n++) { v->p += f; mv_out[n] += a * mu_si(v->p); a += d; } } }
    if (any && MU.piece >= 0) { const float w = .373f / (MU_PIECE[MU.piece].gain * MUSIC_LOUD); for (int n = 0; n < 32; n++) mv_send[n] = mv_out[n] * w; }
}
