/* What a super sets off, step by step: every fighter has a table of bytes (SHOW_NAME in show_name.inc) that show_run() reads from top to bottom, and more_name() for the few things only that show has.
 * A line begins with when (AT, OR, DURING), then says what. Lengths are in hundredths, strengths in tenths, unless it says otherwise. The order counts: chance is drawn in it. */
enum { T_END, T_FROZEN, T_TAKEN, T_AT, T_OR, T_SPAN, T_LIVE, T_K, T_MID, T_GROW, T_GROW2, T_SHAPE, T_CRACK, T_RING, T_WAVE, T_CHIPS, T_DUST, T_STEAM, T_SHAKE, T_SHAKEMAX, T_PUSH, T_SFX, T_GUST, T_GATHER, T_LIGHT, T_MORE };
/* places: | Y(n) puts it n tenths above the floor, | Y0 on the floor. FABOVE: a little over the other's chest */
enum { FOE, ME, ME0, MID, FCHEST, FHEAD, FSPINE, FPELVIS, FABOVE, CHEST, HANDS, HANDR, LEGR, TIP };
#define Y(n) (n) << 4
#define Y0 15 << 4
/* when */
#define AT(t) T_AT, t
#define OR(t) T_OR, t
#define DURING(a, b, n, r) T_SPAN, a, b, n, r      /* from step a to the one before b, those with step % n == r */
#define LIVE T_LIVE      /* not while the picture stands still */
#define FROZEN T_FROZEN      /* what follows not while the picture stands still */
#define TAKEN T_TAKEN      /* what follows only if the super has got the other */
/* what grows from blow to blow: k = (step - a) / b; GROW(n) adds n hundredths of k to the first strength of the next thing, GROW2 to the second */
#define K(a, b) T_K, a, b
#define GROW(n) T_GROW, n
#define GROW2(n) T_GROW2, n
#define MIDWAY(n) T_MID, n      /* MID is n tenths of the way to the other */
/* what: w, the one who does it, is IT 0 for himself, IT 1 for the other */
#define HIM 0
#define IT 1
#define SHAPE(kind, p, len, size) T_SHAPE, SH_##kind, p, len, size
#define SHAPE_TO(kind, dir, p, len, size) T_SHAPE, SH_##kind | (dir) << 4, p, len, size      /* dir: 1 back, 2 to the right of the picture, 3 to the left */
#define CRACK(p, r10) T_CRACK, p, r10
#define RING(p, wide, col, k10, grow) T_RING, p, wide, (col) << 6 | (k10), grow      /* col 0-2: hot to cool; 3 red */
#define WAVE(p, grow, k10) T_WAVE, p, grow, k10
#define CHIPPED(p, n, speed) T_CHIPS, p, n, speed
#define DUSTY(p, n, r10) T_DUST, p, n, r10
#define STEAMY(p, n, r10) T_STEAM, p, n, r10
#define SHAKE(v10) T_SHAKE, v10
#define SHAKEMAX(v10) T_SHAKEMAX, v10      /* at least this */
#define PUSH(v) T_PUSH, v
#define SFX(id, v10) T_SFX, id, v10
#define GUST(who, v) T_GUST, who, v      /* ten-thousandths, upwards */
#define GUST_BIG(who, v) T_GUST, 2 | (who), v      /* thousandths */
#define GATHER(who, p, r) T_GATHER, who, p, r
#define LIGHT(who, p, k10) T_LIGHT, who, p, k10
#define MORE(n) T_MORE, n
#define SHOW_END T_END
#pragma GCC push_options
#pragma GCC optimize("Os")      /* runs once a step: small counts more than fast */
static struct { Vec3 at, o, d, mid, c; const Body *b, *f; bool taken; } S_;      /* he; the floor under the other; the way to the other; between them; the other's chest; both bodies */
#include "shows.inc"
#undef Y
#undef Y0
#undef AT
#undef OR
#undef DURING
#undef LIVE
#undef FROZEN
#undef TAKEN
#undef K
#undef GROW
#undef GROW2
#undef MIDWAY
#undef SHAPE
#undef SHAPE_TO
#undef CRACK
#undef RING
#undef WAVE
#undef CHIPPED
#undef DUSTY
#undef STEAMY
#undef SHAKE
#undef SHAKEMAX
#undef PUSH
#undef SFX
#undef GUST
#undef GUST_BIG
#undef GATHER
#undef LIGHT
#undef MORE
static Vec3 show_at(int w, int p) {
    const Body *b = S_.b, *f = S_.f; Vec3 v; switch (p & 15) { case FOE: v = S_.o; break; case ME: v = S_.at; break; case ME0: v = v3(S_.at.x, 0, S_.at.z); break; case MID: v = S_.mid; break; case HANDS: v = v3_lerp(b->at[B_HANDL], b->at[B_HANDR], .5f); break; case TIP: v = limb_tip(w, LIMB_R); break;
        case FABOVE: v = v3_add(S_.c, v3(0, .25f, 0)); break; default: { static const uint8_t F_[4] = { B_CHEST, B_HEAD, B_SPINE, B_PELVIS }, B__[4] = { B_CHEST, 0, B_HANDR, B_TOER }; v = (p & 15) < FABOVE ? f->at[F_[(p & 15) - FCHEST]] : b->at[B__[(p & 15) - CHEST]]; } }
    if (p >> 4) v.y = p >> 4 == 15 ? 0 : (p >> 4) / 10.0f; return v;
}
static __attribute__((noinline)) void show_run(int w, int t, bool taken, bool frozen) {
    static const uint8_t LEN[] = { 1, 1, 1, 2, 2, 5, 1, 3, 2, 2, 2, 5, 3, 5, 4, 4, 4, 4, 2, 2, 2, 3, 3, 4, 4, 2 };
    S_.at = g_v[w].pos; S_.o = v3(g_v[!w].pos.x, 0, g_v[!w].pos.z); S_.d = dir_of(w); S_.b = &act[w].b; S_.f = &act[!w].b; S_.c = S_.f->at[B_CHEST]; S_.taken = taken; const int id = g_fd[w].id; bool on = false; float k = 0, g = 0, g2 = 0;
    for (const uint8_t *q = SHOWS[id].tab;; ) {
        const int op = *q; const uint8_t *a = q + 1; q += LEN[op];
        if (op < T_SHAPE) { switch (op) { case T_END: return; case T_FROZEN: if (frozen) return; break; case T_TAKEN: if (!taken) return; break; case T_AT: on = t == a[0]; break; case T_OR: on |= t == a[0]; break; case T_SPAN: on = t >= a[0] && t < a[1] && t % a[2] == a[3]; break; case T_LIVE: on &= !frozen; break;
            case T_K: k = (float)(t - a[0]) / a[1]; break; case T_MID: S_.mid = v3_lerp(v3(S_.at.x, 0, S_.at.z), S_.o, a[0] / 10.0f); break; case T_GROW: g = a[0] / 100.0f; break; case T_GROW2: g2 = a[0] / 100.0f; } continue; }
        if (on) { const int who = w ^ (a[0] & 1); const float x = g * k, y = g2 * k; const Vec3 p = op < T_SHAKE ? show_at(w, a[op == T_SHAPE]) : v3(0, 0, 0); switch (op) {
            case T_SHAPE: { const int dir = a[0] >> 4; shape(w, a[0] & 15, p, !dir ? S_.d : v3_scale(dir == 1 ? S_.d : cam.R, dir == 2 ? 1 : -1), a[2], a[3] / 100.0f + x); break; }
            case T_CRACK: crack(p, a[1] / 10.0f + x, w); break;
            case T_RING: ring(p, a[1] / 100.0f + x, a[2] >> 6 == 3 ? 0xF926 : COL[KIND(w)][a[2] >> 6], (a[2] & 63) / 10.0f, a[3] / 100.0f); break;
            case T_WAVE: wave(p, a[1] / 100.0f + x, a[2] / 10.0f + y); break;
            case T_CHIPS: chips(p, a[1], a[2] / 100.0f); break;
            case T_DUST: dust(p, a[1], a[2] / 10.0f); break;
            case T_STEAM: steam(p, a[1], a[2] / 10.0f); break;
            case T_SHAKE: s_shake = a[0] / 10.0f + x; break;
            case T_SHAKEMAX: s_shake = fmaxf(s_shake, a[0] / 10.0f + x); break;
            case T_PUSH: s_push = a[0] / 100.0f; break;
            case T_SFX: sfx(a[0], a[1] / 10.0f + x); break;
            case T_GUST: gust(who, v3(0, a[1] / (a[0] & 2 ? 1000.0f : 10000.0f), 0)); break;
            case T_GATHER: gather(who, show_at(w, a[1]), a[2] / 100.0f + x); break;
            case T_LIGHT: light(who, show_at(w, a[1]), a[2] / 10.0f, ELEM[KIND(w)]); break;
            case T_MORE: SHOWS[id].more(w, t, a[0]); } }
        g = g2 = 0;
    }
}
#pragma GCC pop_options
