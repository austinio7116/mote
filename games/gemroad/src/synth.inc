/* The same sound recipes the engine plays (sine and noise ones are all this game has), worked out much more cheaply and mixed in with the music.
 * The engine works out eight points for every point it keeps, whatever the recipe: a sine does not need that, and the noise needs only its filter. */
typedef struct {
    const MoteSfx *s; float gain, per, slide, dslide, maxper, vph, vsp, vam, env0, env1, env2; int on, noise, stage, et, len[3], ph, period, iph, ni, na;
    float w, wd, dmp, hp, hpd, z, dz, php, e1[2]; uint32_t rng; float nb[32];
} Vo;
#define NVO 8
static Vo s_vo[NVO];
static void vo_noise(Vo *q) { uint32_t r = q->rng; for (int i = 0; i < 32; i++) { r = r * 1103515245u + 12345u; q->nb[i] = (float)((r >> 16) & 0x7fff) * (2.0f / 32768.0f) - 1; } q->rng = r; }
static void vo_start(const MoteSfx *s, float gain, float pitch) {
    int b = -1; float low = 1e9f; for (int i = 0; i < NVO; i++) { if (!s_vo[i].on) { b = i; break; } float left = s_vo[i].gain * (s_vo[i].stage < 2 ? 2 : 1 - (float)s_vo[i].et / (float)(s_vo[i].len[2] + 1)); if (left < low) { low = left; b = i; } }
    Vo *q = &s_vo[b]; q->on = 0; __asm__ volatile("" ::: "memory"); float f = s->base_freq * pitch, l = s->freq_limit; q->s = s; q->gain = gain * 16000; q->noise = s->wave == 3;
    q->per = 100 / (f * f + .001f); q->maxper = 100 / (l * l + .001f); q->slide = 1 - s->freq_ramp * s->freq_ramp * s->freq_ramp * .01f; q->dslide = -s->freq_dramp * s->freq_dramp * s->freq_dramp * .000001f;
    q->vph = 0; q->vsp = s->vib_speed * s->vib_speed * .01f; q->vam = s->vib_strength * .5f; q->stage = q->et = 0; q->len[0] = (int)(s->env_attack * s->env_attack * 100000); q->len[1] = (int)(s->env_sustain * s->env_sustain * 100000); q->len[2] = (int)(s->env_decay * s->env_decay * 100000);
    for (int i = 0; i < 3; i++) (&q->env0)[i] = q->len[i] ? 1 / (float)q->len[i] : 0; q->iph = (int)(s->pha_offset * s->pha_offset * 1020); if (q->iph > 511) q->iph = 511; q->ph = 0; q->period = (int)q->per; if (q->period < 8) q->period = 8;
    float lp = s->lpf_freq <= 0 ? 1 : s->lpf_freq; q->w = lp == 1 ? 0 : lp * lp * lp * .1f; q->wd = 1 + s->lpf_ramp * .0001f; q->dmp = 5 / (1 + s->lpf_resonance * s->lpf_resonance * 20) * (.01f + lp * lp * lp * .1f); if (q->dmp > .8f) q->dmp = .8f; q->hp = s->hpf_freq * s->hpf_freq * .1f; q->hpd = 1 + s->hpf_ramp * .0003f;
    q->z = q->dz = q->php = q->e1[0] = q->e1[1] = 0; q->rng = 0x1234567u; q->ni = q->na = 0; if (q->noise) vo_noise(q); __asm__ volatile("" ::: "memory"); q->on = 1;
}
/* the shared part, 44100 times a second: pitch, wobble and loudness. 0 when it is over */
static inline int vo_step(Vo *q, float *env) {
    q->slide += q->dslide; q->per *= q->slide; if (q->per > q->maxper) { q->per = q->maxper; if (q->s->freq_limit > 0) return 0; } float p = q->per; if (q->vam > 0) { q->vph += q->vsp; p *= 1 + sn(q->vph) * q->vam; } q->period = (int)p; if (q->period < 8) q->period = 8;
    if (++q->et > q->len[q->stage]) { q->et = 0; if (++q->stage == 3) return 0; }
    *env = q->stage == 0 ? (q->len[0] ? (float)q->et * q->env0 : 1) : q->stage == 1 ? 1 + (1 - (q->len[1] ? (float)q->et * q->env1 : 1)) * 2 * q->s->env_punch : 1 - (q->len[2] ? (float)q->et * q->env2 : 1); return 1;
}
static HOT(vo_sine) void vo_sine(Vo *q, float *out, int n) {
    for (int i = 0; i < n; i++) { float e, ss = 0; for (int h = 0; h < 2; h++) { if (!vo_step(q, &e)) { q->on = 0; return; } float ip = 1 / (float)q->period, u = 8 * ip; int ph = q->ph; if (ph >= q->period) ph %= q->period; q->ph = ph + 8;
            float a = ((float)ph + 4.5f) * ip * 6.2831853f, x = (sn(a) + sn(a - (float)q->iph * ip * 6.2831853f)) * (1 - u * u * 1.645f) * 2 * e; if (x > 1) x = 1; if (x < -1) x = -1; ss += x; } out[i] += ss * .5f * q->gain; }
}
static HOT(vo_hiss) void vo_hiss(Vo *q, float *out, int n) {
    float w = q->w, z = q->z, dz = q->dz, php = q->php, a1 = q->e1[0], a2 = q->e1[1], hp = q->hp, dmp = q->dmp; int ph = q->ph, ni = q->ni, na = q->na;
    for (int i = 0; i < n; i++) { float e, ss = 0; for (int h = 0; h < 2; h++) { if (!vo_step(q, &e)) { q->on = 0; return; } int per = q->period; float x = 0; if (q->wd != 1 && w > 0) { w *= q->wd * q->wd * q->wd * q->wd * q->wd * q->wd * q->wd * q->wd; if (w > .1f) w = .1f; } if (q->hpd != 1) hp *= 1 + 8 * (q->hpd - 1);
            if (ph >= per) { ph %= per; vo_noise(q); } ni = ph * 32 / per; na = ph * 32 - ni * per;
            for (int k = 0; k < 8; k++) { ph++; na += 32; while (na >= per) { na -= per; ni++; } if (ph >= per) { ph = 0; ni = 0; na = 0; vo_noise(q); } float s = q->nb[ni & 31]; if (w > 0) { dz += (s - z) * w; dz -= dz * dmp; z += dz; php += dz; } else { php += s - z; z = s; } php -= php * hp; x += php + a2; a2 = a1; a1 = php; }
            x *= .25f * e; if (x > 1) x = 1; if (x < -1) x = -1; ss += x; } out[i] += ss * .5f * q->gain; }
    q->w = w; q->z = z; q->dz = dz; q->php = php; q->e1[0] = a1; q->e1[1] = a2; q->hp = hp; q->ph = ph; q->ni = ni; q->na = na;
}
/* The game only leaves a request; the voices belong to the sound side, which may be running at the same moment. */
#define ASK 16
static struct { const MoteSfx *s; float gain, pitch; } s_ask[ASK]; static volatile uint8_t s_asked, s_begun;
static void vo_ask(const MoteSfx *s, float gain, float pitch) { uint8_t h = s_asked; if ((uint8_t)(h - s_begun) >= ASK) return; int a = h % ASK; s_ask[a].s = s; s_ask[a].gain = gain; s_ask[a].pitch = pitch; __sync_synchronize(); s_asked = (uint8_t)(h + 1); }
static int sound_fill(int16_t *out, int n) {
    while (s_begun != s_asked) { __sync_synchronize(); int a = s_begun % ASK; vo_start(s_ask[a].s, s_ask[a].gain, s_ask[a].pitch); __sync_synchronize(); s_begun++; }
    static float mixb[256]; if (n > 256) n = 256; memset(out, 0, (size_t)n * 2); int any = 0; for (int k = 0; k < NVO; k++) if (s_vo[k].on) { if (!any) { any = 1; memset(mixb, 0, (size_t)n * sizeof *mixb); } if (s_vo[k].noise) vo_hiss(&s_vo[k], mixb, n); else vo_sine(&s_vo[k], mixb, n); }
    if (any) for (int i = 0; i < n; i++) { float a = (float)out[i] + mixb[i], b = a < 0 ? -a : a; if (b > 26000) { float x = (b - 26000) / 6700; b = 26000 + 6700 * (x / (1 + x)); } out[i] = (int16_t)(a < 0 ? -b : b); }      /* very loud moments bend instead of breaking */
    return n;
}
#define MUSIC_LOUD .50f      /* against the game's sounds; 1 is as loud as they are */
#define PLACE_LOUD .08f      /* the sounds of the place, against the same */
#include "music.inc"
static uint8_t s_mplace; static void sound_begin(void) { music_start(sound_fill); }
