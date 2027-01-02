/* One picture of a boss: bosses WHO(22..) SIZE ANGLE KIND FRAME > float rgba (SIZE x SIZE), alpha 2 where it shines by itself. 4.2 units (13 m; the Admiral 3.4, 10.5 m, the Quartermaster 4.05, 12.6 m) wide and high, the feet a twentieth from the bottom; seen from a man's eye height 11 m away
   KIND 0 walk 0-3; 1: 0 makes ready, 1 strikes, 2 the other attack, 3 down on its knees, 4 struck; 3 dying 0-3. The Quartermaster: 1: 0 both fists up, 1 down, 2 cargo overhead, 3 calls, 4 runs */
#define PARTS
#define BOSSES
#include "ring.c"
#define F3(A, ...) { const float q_[] = { __VA_ARGS__ }; memcpy(A, q_, sizeof q_); }
static float pose(int kind, int f) { float T = 0; memset(B_f, 0, sizeof B_f); memset(B_jb, 0, sizeof B_jb); memset(B_gr, 0, sizeof B_gr); B_y = B_p = B_r = B_t = B_op = B_fire = B_drv = B_gun = B_rok = B_brk = B_gp = 0; static const float SW[4] = { 1, 0, -1, 0 }; const float a = SW[f & 3];
    if (WHO == 24) { P_ = &QP[kind == 0 ? f & 3 : kind == 1 ? 4 + f : 9 + f]; return 0; }
    if (WHO == 22) { /* legs: 0 back left 1 back right 2 front left 3 front right */
        if (kind == 0) { const float D[4] = { 1, -1, -1, 1 }; for (int i = 0; i < 4; i++) { B_f[i][2] = D[i] * a * .26f; B_f[i][1] = (f == 1 && D[i] > 0) || (f == 3 && D[i] < 0) ? .26f : 0; } B_r = f == 1 ? 3 : f == 3 ? -3 : 0; B_y = f & 1 ? .03f : -.02f; B_gr[2] = -.10f * a; B_gr[0] = .05f * a; B_jb[1] = .02f * a; B_op = .15f; }
        else if (kind == 1) switch (f) { case 0: B_p = -9; B_y = .06f; F3(B_jb, .10f, .30f, -.30f) F3(B_gr, .10f, .62f, -.10f) B_op = 1; F3(B_f[3], .05f, .12f, .15f) break;
            case 1: B_p = 15; B_y = -.12f; F3(B_jb, .22f, -.55f, .75f) F3(B_gr, .30f, -.80f, .95f) B_op = 0; F3(B_f[2], .1f, 0, .12f) F3(B_f[3], .1f, 0, .12f) break;
            case 2: B_p = 7; B_y = -.34f; B_fire = 1; for (int i = 0; i < 4; i++) B_f[i][0] = .16f; F3(B_gr, -.05f, .10f, -.05f) B_op = .5f; break;
            case 3: B_p = 20; B_y = -.78f; B_r = -6; B_drv = 1; F3(B_f[2], .24f, 0, .18f) F3(B_f[3], .30f, 0, .10f) F3(B_f[0], .12f, 0, 0) F3(B_f[1], .12f, 0, 0) F3(B_jb, -.05f, -.10f, .10f) F3(B_gr, -.10f, -.28f, .05f) B_op = .8f; break;
            case 4: B_p = -6; B_r = 8; B_y = -.10f; B_f[3][1] = .16f; B_f[3][0] = .1f; F3(B_gr, -.16f, .04f, -.1f) B_op = .6f; break; }
        else { B_drv = f < 2 ? .6f : 1; B_r = (const float[]){ -9, -18, -24, -27 }[f]; B_p = (const float[]){ 4, 12, 18, 20 }[f]; B_y = (const float[]){ -.30f, -.72f, -1.02f, -1.10f }[f]; for (int i = 0; i < 4; i++) { B_f[i][0] = (const float[]){ .08f, .22f, .36f, .40f }[f]; B_f[i][2] = (i > 1 ? .5f : -.3f) * B_f[i][0]; } F3(B_jb, 0, -.20f * f, .1f) F3(B_gr, -.05f * f, (const float[]){ 0, -.1f, .02f, .06f }[f], .05f) B_op = 1; B_fire = f == 1 ? .8f : f == 2 ? .4f : 0; }
    } else { if (kind == 0) { B_f[0][2] = a * .30f; B_f[1][2] = -a * .30f; B_f[0][1] = f == 1 ? .24f : 0; B_f[1][1] = f == 3 ? .24f : 0; B_y = f & 1 ? .03f : -.05f; B_r = f == 1 ? 4 : f == 3 ? -4 : 0; B_t = a * 5; }
        else if (kind == 1) switch (f) { case 0: B_y = -.16f; B_p = 5; B_t = 9; F3(B_f[0], .06f, 0, .16f) F3(B_f[1], .08f, 0, -.16f) B_gp = 3; break; case 1: B_y = -.18f; B_p = 2; B_t = 7; F3(B_f[0], .06f, 0, .16f) F3(B_f[1], .08f, 0, -.16f) B_gun = 1; break;
            case 2: B_y = -.26f; B_p = 12; B_t = -8; F3(B_f[0], .10f, 0, .10f) F3(B_f[1], .10f, 0, .0f) B_rok = 1; break; case 3: B_y = -.52f; B_p = 16; B_r = 7; B_drv = 1; F3(B_f[0], .18f, 0, .22f) F3(B_f[1], .14f, 0, -.34f) B_gp = -24; break; case 4: B_p = -13; B_r = -6; B_f[0][1] = .12f; B_f[0][2] = -.1f; B_gp = 20; break; }
        else { B_drv = 1; B_r = (const float[]){ 8, 20, 34, 40 }[f]; B_p = (const float[]){ 8, 22, 32, 34 }[f]; B_y = (const float[]){ -.22f, -.58f, -.86f, -.92f }[f]; F3(B_f[0], .1f + .05f * f, 0, .2f) F3(B_f[1], .1f + .08f * f, 0, -.2f - .06f * f) B_gp = -14 - 8 * f; B_rok = f == 1 ? .4f : 0; } }
    return T; }
int main(int c, char **a) { WHO = atoi(a[1]); const int b = WHO - 22, S = atoi(a[2]); L = b == 3 ? 1 : b; const float W = b == 3 ? 4.25f : b == 2 ? 4.05f : b ? 3.4f : 4.2f; setup(); nlt = 0; PASS = 0; fa = atof(a[3]) + pose(atoi(a[4]), atoi(a[5])); AIR = 1;
    foe = foe2 = v(0, 0, 0); fs = 1; sun = norm(v(-.55f, .75f, -.62f)); sunc = v(1.75f, 1.62f, 1.5f); amb0 = v(.10f, .085f, .09f); amb1 = v(.20f, .21f, .25f); LT[0].p = v(2.6f, 2.6f, 2.4f); LT[0].c = b == 2 ? v(6.5f, 3.3f, 1.1f) : b & 1 ? v(1.6f, 4.2f, 5.4f) : v(8.0f, 2.8f, .6f); LT[1].p = v(-2.8f, .8f, 1.2f); LT[1].c = b == 2 ? v(1.0f, 3.0f, .4f) : b & 1 ? v(3.4f, .5f, .35f) : v(1.6f, .8f, .5f); nlt = 2; if (B_fire > 0) { LT[2].p = v(0, .8f, -.9f); LT[2].c = v(5 * B_fire, 2 * B_fire, .4f * B_fire); nlt = 3; }
    float *o = calloc(S * S * 4, 4); const V eye = v(0, .53f, -3.6f);
#pragma omp parallel for schedule(dynamic, 2)
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { const float u = ((x + .5f) / S - .5f) * W, w = ((b == 3 ? .87f : b == 2 ? .92f : .95f) - (y + .5f) / S) * W; V d = norm(sub(v(u, w, 0), eye)); int m = 0; float t = march(eye, d, 7.5f, &m, 220); if (t > 1e8f) continue; V q = add(eye, mul(d, t)), r = lit(q, d, m, t); float *k = o + (y * S + x) * 4; k[0] = r.x; k[1] = r.y; k[2] = r.z; k[3] = glow(m) ? 2 : 1; }
    fwrite(o, 16, S * S, stdout); return 0; }
