/* The same recipes (assets/<name>.sfx) and the same sound as the engine's audio_play_sfx, for a fraction of the work: on a Thumby Color the
 * engine's generator, three or four layers deep, took longer than drawing the picture, and the game slowed whenever a big sound played.
 *  - noise: the engine makes 32 random numbers every period and, on a high whoosh, uses 8 of them. Here only the one being heard is made (RNA, RNB jump the generator straight to it).
 *  - struck notes (a plain sine with an echo of itself): worked out once a sample instead of sixteen times.
 *  - everything else takes four of the engine's steps at once: the filter for four steps is worked out exactly (its matrix, squared twice), eight times in 128 samples.
 * design/sound_check.c compares the two. */
static float s_sin[257]; static inline float fsin(float a) { a *= 40.743665f; float f = floorf(a); int i = (int)f; f = a - f; const float *p = s_sin + (i & 255); return p[0] + (p[1] - p[0]) * f; } static inline float fcos(float a) { return fsin(a + 1.5707963f); }
static void sines(void) { for (int i = 0; i < 257; i++) s_sin[i] = sinf(i * .024543693f); }
#define SYN 5
#define ECHO 128      /* 512 of the engine's steps */
typedef struct { const MoteSfx *p; float gain; volatile uint8_t on; uint8_t stage, plain; float fperiod, fmax, fslide, fdslide, arp, duty, dslide, fltp, fltdp, fltw, fltwd, dmp, php, hp, hpd, vph, vsp, vam, punch, fph, fdph, vol, phf; int arpt, arpl, et, len[3], ipp, phase, period; uint32_t rng; } Syn;
static Syn s_syn[SYN]; static float s_echo[SYN][ECHO];
static const uint32_t RNA[32] = { 1103515245u, 3265436265u, 2155723957u, 3993403153u, 3953215549u, 3554433017u, 2603963141u, 3487424289u, 268046093u, 4011613833u, 1524104789u, 3358797873u, 2371908317u, 2298363417u, 729943717u, 1601471041u, 1670464429u, 3964044969u, 650433525u, 2665538897u, 424038781u, 4084385849u, 4126580293u, 3432540513u, 2936433741u, 3410596553u, 2307046805u, 3635158641u, 4009059357u, 1315599961u, 4114186725u, 2335052929u }, RNB[32] = { 12345u, 3554416254u, 2802067423u, 3596950572u, 229283573u, 3256818826u, 1051550459u, 3441282840u, 2941955441u, 551188310u, 2951033815u, 1772930244u, 2518396845u, 639546082u, 1381971571u, 1695770928u, 2121308585u, 3866696494u, 3144468175u, 1157490780u, 3490719589u, 2684337210u, 1511588075u, 1538207304u, 2103497953u, 2854052358u, 3104096455u, 3668764404u, 1588911645u, 2518522002u, 33727075u, 1680572000u };
static float cube(float a) { return a * a * a; }
static void syn_set(Syn *g, float *echo, const MoteSfx *p, float gain) {
    g->on = 0; memset(echo, 0, ECHO * sizeof(float)); g->p = p; g->gain = gain; g->stage = 0; g->fperiod = 100 / (p->base_freq * p->base_freq + .001f); g->fmax = 100 / (p->freq_limit * p->freq_limit + .001f);
    g->fslide = 1 - cube(p->freq_ramp) * .01f; g->fdslide = -cube(p->freq_dramp) * .000001f; g->duty = .5f - p->duty * .5f; g->dslide = -p->duty_ramp * .00005f; g->arp = p->arp_mod >= 0 ? 1 - p->arp_mod * p->arp_mod * .9f : 1 + p->arp_mod * p->arp_mod * 10; g->arpt = 0; g->arpl = p->arp_speed == 1 ? 0 : (int)((1 - p->arp_speed) * (1 - p->arp_speed) * 20000 + 32);
    float l = p->lpf_freq <= 0 ? 1 : p->lpf_freq; g->fltp = g->fltdp = g->php = 0; g->fltw = cube(l) * .1f; g->fltwd = 1 + p->lpf_ramp * .0001f; g->dmp = 5 / (1 + p->lpf_resonance * p->lpf_resonance * 20) * (.01f + g->fltw); if (g->dmp > .8f) g->dmp = .8f; g->hp = p->hpf_freq * p->hpf_freq * .1f; g->hpd = 1 + p->hpf_ramp * .0003f;
    g->vph = 0; g->vsp = p->vib_speed * p->vib_speed * .01f; g->vam = p->vib_strength * .5f; g->et = 0; g->vol = 0; g->punch = p->env_punch; g->len[0] = (int)(p->env_attack * p->env_attack * 100000); g->len[1] = (int)(p->env_sustain * p->env_sustain * 100000); g->len[2] = (int)(p->env_decay * p->env_decay * 100000);
    g->fph = p->pha_offset * p->pha_offset * 1020 * (p->pha_offset < 0 ? -1 : 1); g->fdph = p->pha_ramp * p->pha_ramp * (p->pha_ramp < 0 ? -1 : 1); g->ipp = g->phase = 0; g->period = (int)g->fperiod; g->phf = 0; g->rng = 0x1234567u;
    g->plain = p->wave == 2 && l == 1 && p->hpf_freq == 0 && p->hpf_ramp == 0 && p->freq_ramp == 0 && p->freq_dramp == 0 && p->vib_strength == 0 && p->pha_ramp == 0 && p->arp_mod == 0; __sync_synchronize(); g->on = 1;
}
static void syn_begin(const MoteSfx *p, float gain) {
    int b = 0; float w = 9; for (int i = 0; i < SYN; i++) { if (!s_syn[i].on) { b = i; break; } float q = s_syn[i].vol * s_syn[i].gain * (s_syn[i].stage == 2 ? .5f : 1); if (q < w) { w = q; b = i; } }      /* a free voice, or the faintest */
    syn_set(&s_syn[b], s_echo[b], p, gain);
}
static inline int syn_env(Syn *g) { if (++g->et > g->len[g->stage]) { g->et = 0; if (++g->stage == 3) { g->stage = 2; g->on = 0; return 0; } } int n = g->len[g->stage]; float t = n ? (float)g->et / n : 1; g->vol = g->stage == 0 ? t : g->stage == 1 ? 1 + (1 - t) * 2 * g->punch : 1 - t; return 1; }
static HOT_(syn_plain) void syn_plain(Syn *g, int32_t *out, int n) {
    int per = g->period < 8 ? 8 : g->period, e = abs((int)g->fph); if (e > 511) e = 511; float ip = 1.0f / per, k = 16000 * g->gain;
    for (int i = 0; i < n; i++) { if (!syn_env(g) || !syn_env(g)) return; g->phase += 16; while (g->phase >= per) g->phase -= per; g->ipp += 16; float a = (g->phase - 7.5f) * ip * 6.2831853f, s = fsin(a); if (g->ipp > e) s += fsin(a - e * ip * 6.2831853f); s *= g->vol; s *= 2; if (s > 1) s = 1; else if (s < -1) s = -1; out[i] += (int32_t)(s * k); }
}
static HOT_(syn_full) void syn_full(Syn *g, float *echo, int32_t *out, int n) {
    const MoteSfx *p = g->p; const int wave = p->wave, open = p->lpf_freq <= 0 || p->lpf_freq == 1; float x = g->fltp, v = g->fltdp, php = g->php, wd = g->fltwd, hd = g->hpd; const float k = 16000 * g->gain; int ipp = g->ipp; float phase = g->phf; uint32_t rng = g->rng; wd *= wd; wd *= wd; wd *= wd; wd *= wd; hd *= hd; hd *= hd; hd *= hd; hd *= hd;
    for (int i = 0; i < n;) {
        /* one step of the filter is v = (v + (s - x) w) q; x += v. Four steps: the same with these numbers */
        float w = g->fltw, q = 1 - g->dmp, a = q, b = -w * q, c = q, d = 1 - w * q, kv = 1 - g->hp; const float kh = kv * (1 + kv * (1 + kv * (1 + kv))) * .25f; for (int z = 0; z < 2; z++) { float a2 = a * a + b * c, b2 = a * b + b * d, c2 = c * a + d * c, d2 = c * b + d * d; a = a2; b = b2; c = c2; d = d2; kv *= kv; }      /* x is measured from s, so the still point needs no numbers */
        int m = i + 16 < n ? i + 16 : n;
        for (; i < m; i++) {
            if (g->arpl && (g->arpt += 2) >= g->arpl) { g->arpl = 0; g->fperiod *= g->arp; } { volatile float z = g->fslide + g->fdslide; g->fslide = z + g->fdslide; }      /* in two goes: a very slow slide is lost in the rounding, and so it is in the engine */
             g->fperiod *= g->fslide * g->fslide; if (g->fperiod > g->fmax) { g->fperiod = g->fmax; if (p->freq_limit > 0) { g->on = 0; return; } }
            float per = g->fperiod; if (g->vam > 0) { g->vph += 2 * g->vsp; per *= 1 + fsin(g->vph) * g->vam; } if (per < 8) per = 8; g->duty = fminf(fmaxf(g->duty + 2 * g->dslide, 0), .5f); if (!syn_env(g) || !syn_env(g)) return;
            g->fph += 2 * g->fdph; int en = abs((int)g->fph); if (en > 511) en = 511; if (!en) en = 512; const int e0 = en >> 2; const float ef = (en & 3) * .25f, ip = 1 / per; float all = 0, sum = 0;      /* no delay at all reads the oldest sound, as the engine does */
            const float nk = wave != 3 || per >= 128 ? 1 : per <= 32 ? .5f : sqrtf(per * (1 / 128.0f));      /* four quick random numbers in a row come out as their average */
            for (int j = 0; j < 4; j++) {
                phase += 4; if (phase >= per) { phase -= per; if (phase >= per) phase = 0; if (wave == 3) rng = RNA[31] * rng + RNB[31]; } float u = phase * ip, s;
                if (wave == 3) { if (per < 128) { rng = rng * 1103515245u + 12345u; s = ((float)((rng >> 16) & 0x7fff) * (2 / 32768.0f) - 1) * nk; } else { int o = (int)(u * 32) & 31; s = ((float)(((RNA[o] * rng + RNB[o]) >> 16) & 0x7fff) * (2 / 32768.0f) - 1); } } else if (wave == 2) s = fsin(u * 6.2831853f); else if (per < 64) { s = 0; float z = u; for (int f = 0; f < 4; f++) { s += wave == 1 ? .25f - z * .5f : z < g->duty ? .125f : -.125f; if ((z += ip) >= 1) z -= 1; } }      /* a very high note: all four steps, averaged */
                else if (wave == 1) s = 1 - u * 2; else s = u < g->duty ? .5f : -.5f;
                float was = x; if (open) x = s; else { float y = x - s, nv = a * v + b * y; x = s + c * v + d * y; v = nv; } php = php * kv + (x - was) * kh;
                const float old = echo[ipp]; echo[ipp] = php; sum += php + (e0 < ECHO ? echo[(ipp - e0) & (ECHO - 1)] : old) * (1 - ef) + (e0 < ECHO - 1 ? echo[(ipp - e0 - 1) & (ECHO - 1)] : old) * ef; ipp = (ipp + 1) & (ECHO - 1);
                if (j & 1) { sum *= g->vol; all += sum > 1 ? 1 : sum < -1 ? -1 : sum; sum = 0; }
            }
            out[i] += (int32_t)(all * .5f * k);
            g->fltw *= wd; if (g->fltw > .1f) g->fltw = .1f; g->hp *= hd;
        }
    }
    g->fltp = x; g->fltdp = v; g->php = php; g->ipp = ipp; g->phf = phase; g->rng = rng;
}
/* The game only leaves a request; the voices belong to the sound side, which may be running at the same moment. (Starting a voice from the game while it was being played wrote outside its echo.) */
#define ASK 16
static struct { const MoteSfx *p; float gain; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun;
static void syn_play(const MoteSfx *p, float gain) { uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= ASK) return; s_ask[h % ASK].p = p; s_ask[h % ASK].gain = gain; __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
static void plates(int32_t *m, int n);
static int syn_fill(int16_t *out, int n) { while (s_begun != s_asked) { __sync_synchronize(); int a = s_begun % ASK; syn_begin(s_ask[a].p, s_ask[a].gain); __sync_synchronize(); s_begun++; }
    int32_t m[64]; for (int o = 0; o < n; o += 64) { int c = n - o > 64 ? 64 : n - o; memset(m, 0, c * 4); for (int i = 0; i < SYN; i++) if (s_syn[i].on) { if (s_syn[i].plain) syn_plain(&s_syn[i], m, c); else syn_full(&s_syn[i], s_echo[i], m, c); } plates(m, c); { static float env; int64_t e = 0; for (int i = 0; i < c; i++) e += m[i] < 0 ? -m[i] : m[i]; float l = (float)(int32_t)(e / c); env += (l - env) * (l > env ? .025f : .004f); if (env > 4400) { int g = (int)(4096 * powf(4400 / env, .8f)); for (int i = 0; i < c; i++) m[i] = (int32_t)((int64_t)m[i] * g >> 12); } }      /* a long loud battle is turned down a little, by itself; a single shot is not */
        for (int i = 0; i < c; i++) { int v = m[i], a = v < 0 ? -v : v; if (a > 22000) { a = 22000 + (a - 22000) / 3; if (a > 32000) a = 32000; v = v < 0 ? -a : a; } out[o + i] = (int16_t)v; }      /* many at once are pressed together, never cut off */ } return n;
}
