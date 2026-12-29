/* Watches a match the way a person sees it. Team 0 is a person who sees everything a quarter of a second late and only runs, sprints and taps B;
   PRESS=0: he stands and watches; 2: no direction near the ball, he lets his man hold his place. Counts what looks silly in the computer's play, and how the tackling goes.
   gcc -O2 -w -Isrc design/watch.c -lm -o watch && ./watch [LEVEL] [MATCHES] [PRESS]   TRACE=1 prints what the man on the ball does */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define KNOB(n, v) static float n = v; __attribute__((constructor)) static void n##_set(void) { if (getenv(#n)) n = atof(getenv(#n)); }
#include "play.inc"
#define DBG(k, p)
static int n_out, n_foul, why[8]; static float tdist; static void event(int e, float v) { if (e == E_OUT) n_out++; if (e == E_FOUL) n_foul++; }
#include "brain.inc"
#include "tick.inc"
#define STEP (1 / 120.f)
#define LAG 30
static struct { float x, y, vx, vy; int o; } H[LAG];
int main(int c, char **v) {
    const int lv = c > 1 ? atoi(v[1]) : 2, N = c > 2 ? atoi(v[2]) : 12, press_ = c > 3 ? atoi(v[3]) : 1, tr = getenv("TRACE") != 0;
    int spells = 0, crossed = 0, lost_own = 0, intobox = 0, back = 0, passes = 0, stuck = 0, tries = 0, wins = 0, edge = 0, outrun = 0, kept = 0; float own = 0, still = 0, backrun = 0, chase = 0, fp = 0, total = 0, longest = 0;
    for (int s = 0; s < N; s++) { s_rng = 1 + s * 7919; for (int i = 0; i < 9; i++) rnd32(); Side q = { 0, 0, 0, 3, 6, 6, 6, 6 }, r = { s % 5, 0, 1, lv, 6, 6, 6, 6 }; memset(s_pad, 0, sizeof s_pad); match_start(q, r, 240); int k = 0, was = -1, wasown = -1, bt = 0, wait = 0, tryat = -999, inown = 0, had = 0; float sit = 0, dx = 0, dy = 0;
        for (; k < 120 * 200 && G.state != ST_END; k++) { Pad *p = &s_pad[0]; const Pad w0 = *p; memset(p, 0, sizeof *p); const int h = k % LAG, me = G.ctl[0]; const float bx = k > LAG ? H[h].x : B.x, by = k > LAG ? H[h].y : B.y; const int seen = k > LAG ? H[h].o : -1; H[h].x = B.x; H[h].y = B.y; H[h].vx = B.vx; H[h].vy = B.vy; H[h].o = G.owner;
            if (me >= 0) { Man *m = &P[me]; if (G.owner == me || (G.state == ST_TAKE && G.team == 0)) { if (k % 60 < 9) { p->a = 1; p->y = -1; p->x = (k / 60 % 3) - 1; } } else if (press_ && G.state == ST_PLAY) { const float ex = bx + H[(h + 1) % LAG].vx * .15f - m->x, ey = by + H[(h + 1) % LAG].vy * .15f - m->y, d = len2(ex, ey); if (k % 12 == 0) { const float a = floorf(atan2f(ey, ex) / .785398f + .5f) * .785398f; dx = d > 3 ? cosf(a) : 0; dy = d > 3 ? sinf(a) : 0; } if (press_ == 3) p->r = 1; else if (press_ != 2 || d > 40) { p->x = dx; p->y = dy; p->l = d > 26; } if (seen >= 11 && d < (press_ >= 2 ? 15 : 19) && wait <= 0) { bt = 9; wait = 66; } wait--; if (bt > 0) { bt--; p->a = 1; } } }
            p->pa = p->a && !w0.a; p->ra = !p->a && w0.a; p->pb = p->b && !w0.b; p->rb = !p->b && w0.b; const int o0 = G.owner; if (p->pa && o0 >= 11) { tries++; tryat = k; } const int pass0 = G.passer; match_tick(STEP);
            if (tryat > 0 && k - tryat < 60 && G.owner >= 0 && G.owner < 11) { wins++; tryat = -999; } if (G.state != ST_PLAY) { sit = 0; if (inown && G.state != ST_SETUP) inown = 0; continue; } total += STEP; if (G.owner >= 0) { if (G.owner >= 11 && had < 11) { chase = 0; } had = G.owner; }
            const int o = G.owner; if (o >= 11) { Man *m = &P[o]; const float up = FWD(1) * m->y; kept++; if (!inown && up < -10) { inown = 1; spells++; } if (inown && up > 5) { crossed++; inown = 0; } if (up < 0 && !KEEPER(o)) { own += STEP; const float sp = len2(m->vx, m->vy); if (sp < 12) still += STEP; if (FWD(1) * m->vy < -15 && FWD(1) * m->y < 0) backrun += STEP; if (fabsf(m->x) > HX - 3) edge++; } sit += STEP; if (len2(m->vx, m->vy) > 25) sit = 0; if (sit > 1.5f && sit - STEP <= 1.5f) stuck++; if (sit > longest) longest = sit; }
            else if (o >= 0) { if (inown) { lost_own++; inown = 0; } sit = 0; }
            if (G.passer >= 11 && pass0 != G.passer && G.recv >= 0) { passes++; const float d = FWD(1) * (P[G.recv].y - P[G.passer].y); if (d < -8 && FWD(1) * P[G.passer].y < 0) back++; if (FWD(1) * P[G.recv].y < -HY + BOXD && FWD(1) * P[G.passer].y > -HY + BOXD) intobox++; }
            if (tr && s == 0 && k % 24 == 0 && o >= 11 && FWD(1) * P[o].y < 0) printf("%5.1f man %2d at %4.0f %4.0f going %4.0f %4.0f nearest %3.0f hold %.1f\n", k * STEP, o - 11, P[o].x, FWD(1) * P[o].y, P[o].vx, FWD(1) * P[o].vy, free_at(1, P[o].x, P[o].y), G.hold);
            { static int po = -1, lk = 0, kd = 0; if (G.owner < 0 && G.passer >= 11) { lk = 1; } else if (G.owner >= 11) lk = 0; if (G.state == ST_PLAY && G.owner >= 0 && G.owner < 11 && po >= 11) why[lk]++; if (G.owner >= 0) po = G.owner; if (G.state != ST_PLAY) po = -1; }
            { static int pk = 0, me0 = 0; const int me1 = tryat == k ? (me0 = me) : me0; const Man *m = &P[me1]; if (tryat == k) { tdist += len2(B.x - m->x, B.y - m->y); if (m->poke <= 0 && m->st == RUN) why[2]++; pk = 1; } else if (pk && m->poke <= 0 && k - tryat < 60) { pk = 0; if (G.owner == me1) ; else if (!m->poked) why[3]++; else if (m->fool > 0) why[4]++; else why[5]++; } }
        } }
    printf("  the ball goes over: by a bad pass %.1f, off the feet %.1f | a tackle: too early to start %.1f, did not reach %.1f, beaten %.1f, knocked loose %.1f, from %.0f away\n", (float)why[1] / N, (float)why[0] / N, (float)why[2] / N, (float)why[3] / N, (float)why[4] / N, (float)why[5] / N, tdist / fmaxf(1, tries));
    printf("level %d %s | from own half: %d spells, %.0f%% get out, %.0f%% lose it | in own half on the ball: standing %.0f%%, running back %.0f%%, at the line %.0f%% | per match: passes %.0f, back in own half %.1f, into own box %.1f, stands about >1.5 s %.1f (longest %.1f s) | tackles %.1f a match, won %.0f%%, ball %.0f%% theirs\n", lv, press_ == 2 ? "person holds his place" : press_ ? "person chases" : "person watches", spells, 100.f * crossed / fmaxf(1, spells), 100.f * lost_own / fmaxf(1, spells), 100 * still / fmaxf(.1f, own), 100 * backrun / fmaxf(.1f, own), 100 * edge * STEP / fmaxf(.1f, own), (float)passes / N, (float)back / N, (float)intobox / N, (float)stuck / N, longest, (float)tries / N, 100.f * wins / fmaxf(1, tries), 100 * kept * STEP / total); return 0; }
