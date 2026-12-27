/* The great ones, one at the end of each part of the ship. The Swallower is here, the five others in great.inc. */
static const char *const BJOB[NBOSS] = { "JOB: REPAIRS", "JOB: REPLACE 4117", "JOB: CARGO", "JOB: WASTE", "JOB: ALL OF THEM", "JOB: NONE. IT IS NOT CREW." };      /* the crew the ship made for itself */
static const char *const BNAME[NBOSS] = { "THE UNFINISHED", "THE COPY", "THE SWARM", "THE CLIMBER", "THE SHIP", "THE SWALLOWER" };
static struct { int8_t kind, hp, max, n, hit, seen; float inv, x0, die; Item *m; } s_boss;
static uint8_t s_held; static void jump(float v, int snd); static int have(int g); static float s_bosshurt;      /* branch: 1 through the hold, 0 through the flooded decks; x2: the other way out of the first arena */
static int area_of(int deck) { return deck >> 2; } static int is_boss(int deck) { return (deck & 3) == 3; }
static int boss_of(int deck) { static const uint8_t K[4] = { HORN, LANTERN, WORM, QUEEN }; int a = area_of(deck); if (a > 3) return SWALLOW; return a == 1 && s_branch ? LOADER : K[a]; }
static int boss_on(void) { return is_boss(s_deck) && !s_course && s_boss.hp > 0; }
static int boss_open(void) { int s = s_boss.m->state; switch (s_boss.kind) { case HORN: case LANTERN: return s == 3; case LOADER: return s == 6; case WORM: return 0; default: return s == 5; } }
static int s_shipy(void) { return (s_lh - 2) * T - 58; }
static void boss_box(float *x0, float *y0, float *x1, float *y1) {      /* where it can be touched */
    Item *m = s_boss.m; int k = s_boss.kind, st = m->state; float w = 17, up = 31, dn = 5; if (k == HORN) { w = st == 3 ? 24 : 19; up = 46; dn = 2; } if (k == LANTERN) { w = st == 0 ? 4 : st == 3 ? 30 : 20; up = st == 0 ? 12 : st == 3 ? 34 : st == 10 ? 38 : 44; dn = 0; } if (k == LOADER) { w = st == 6 ? 12 : 15; up = w; dn = st == 6 ? -12 : -15; } if (k == WORM) { w = 62; up = 6; dn = -20; } if (k == QUEEN) { w = st == 5 ? 17 : 24; up = st == 5 ? 32 : 24; dn = st == 5 ? -2 : -24; } *x0 = m->x - w; *x1 = m->x + w; *y0 = m->y - up; *y1 = m->y - dn; if (k == QUEEN && st != 5) { *y0 = s_shipy() - 24; *y1 = s_shipy() + 24; }
}
static int boss_in(float x0, float y0, float x1, float y1) { if (!s_boss.m || s_boss.hp <= 0) return 0; float a, b, c, d; boss_box(&a, &b, &c, &d); return x1 > a && x0 < c && y1 > b && y0 < d; }
static void bee_burst(Item *m); static void up_gulp(Item *m, float back);
static void boss_hit(int n, float x, float y) {
    Item *m = s_boss.m; if (s_boss.hp <= 0 || !m || s_boss.inv > 0) return; if (s_boss.kind == LOADER && !boss_open() && n > 3) { bee_burst(m); n = 2; } if (s_boss.kind == WORM && n > 3 && m->state) up_gulp(m, 66); if ((n < 2 && !boss_open()) || (s_boss.kind == QUEEN && n < 7 && !boss_open())) { s_boss.inv = .12f; sparks(x, y, 6, 90, RGB(255, 255, 255)); sfx(S_CLINK, 1); return; }
    s_boss.hp = (int8_t)(s_boss.hp - n); s_boss.inv = n > 1 ? .4f : .16f; s_bosshurt = .1f; sfx(S_HIT, 1); if (s_boss.hp > 0) return; s_boss.hp = 0; s_boss.die = 2.2f; s_freeze = .16f; sfx(S_ROAR, 1); for (int i = 0; i < NITEM; i++) { Item *e = &s_item[i]; if (e == m || !e->kind) continue; if (e->kind == GLOB || e->kind == SHOT) e->kind = NONE; else if (FOE(e->kind)) beaten(e, 0); }
}
static void lob(Item *m, float x, float y, float at_x, float t) { shoot(GLOB, x, y, (at_x - x) / t, (h.y - 6 - y) / t - 165 * t, m); }
/* The Swallower lives in the ring of light under the floor, and comes up through three gaps. m->state: 0 lies low, 1 the light swells where it will come up, 2 leaps from one gap to another,
 * 3 rises and takes aim, 4 snaps along the floor, 5 its teeth are stuck in the hull: open, 6 goes home, 7 drinks in whatever is loose, 8 turns the whole place over */
#define PIT(i) ((7.5f + 9 * (i)) * T)
#define DEEP 200.f
#define NTRAIL 64
#define NCOIL 9
#include "great.inc"
static void eel_lie(const Item *m) { for (int i = 0; i < NTRAIL; i++) { s_eel.x[i] = (int16_t)m->x; s_eel.y[i] = (int16_t)(m->y - 20); } }
static void eel_trail(const Item *m) { float x = m->x - m->dir * 9 * cosf(s_eel.pitch), y = m->y - 20 - 9 * sinf(s_eel.pitch); int k = s_eel.at; float dx = x - s_eel.x[k], dy = y - s_eel.y[k]; if (dx * dx + dy * dy < 9) return; k = s_eel.at = (uint8_t)((k + 1) % NTRAIL); s_eel.x[k] = (int16_t)x; s_eel.y[k] = (int16_t)y; }
static int eel_coil(int i, float *x, float *y) { int k = (s_eel.at + NTRAIL - 4 - i * 4) % NTRAIL; *x = s_eel.x[k]; *y = s_eel.y[k]; return i < 4 ? 12 : i < 7 ? 9 : 6; }      /* the i-th length of the body, and how thick */
static int eel_gap(float x) { int b = 0; for (int i = 1; i < 3; i++) if (fabsf(PIT(i) - x) < fabsf(PIT(b) - x)) b = i; return b; }
static void eel_step(Item *m, int fast, float was) {
    float want = 0; (void)was; switch (m->state) {
    case 0: m->y = DEEP; if (m->t > 0) break; { int q = s_boss.n++ % 4, g = eel_gap(h.x); if (fast && !(s_boss.n & 1) && s_boss.n > 1 && !s_boss.seen) { m->state = 8; m->t = 1; s_boss.seen = 1; s_boss.n--; sfx(S_ROAR, 1); break; } s_boss.seen = 0; m->x = PIT(g); s_eel.to = q == 1 || q == 3 ? 3 : q == 2 ? 7 : 2; if (s_eel.to == 2) m->x = PIT(h.x < m->x && g > 0 ? g - 1 : g < 2 ? g : 1); m->state = 1; m->t = fast ? .65f : .95f; eel_lie(m); sfx(S_SURGE, 1); break; }
    case 1: if (rnd(0, 1) < .5f) bit(0, m->x + rnd(-15, 15), 12 * T, rnd(-18, 18), rnd(-130, -40), rnd(.3f, .6f), rnd(0, 1) < .5f ? RGB(255, 224, 140) : RGB(196, 140, 255), 1); if (m->t > 0) break; sfx(S_ROAR, 1); quake(m->x, 130, .15f); face(m); m->state = (uint8_t)s_eel.to; m->y = 178;
        if (m->state == 2) { int g = eel_gap(m->x), to = h.x > m->x ? g + 1 : g - 1; if (to < 0) to = 1; if (to > 2) to = 1; float t = fast ? 1.25f : 1.5f; m->vx = (PIT(to) - m->x) / t; m->vy = -(178 - 74) * 4 / t; s_eel.to = (178 - 74) * 8 / (t * t); m->dir = m->vx > 0 ? 1 : -1; } else if (m->state == 3) m->t = fast ? .55f : .75f; else { m->t = 2.3f; s_eel.fed = 0; if (s_bombs < 1) { Item *b = put(MOREB, clampf(h.x, 40, s_lw * T - 40), 5 * T); if (b) b->state = 1; } } break;
    case 2: m->vy += s_eel.to * STEP; m->x += m->vx * STEP; m->y += m->vy * STEP; want = atan2f(m->vy, fabsf(m->vx)); if (m->vy > 0 && m->y > 180) { splash(m->x, 150, 200); if (fast && !s_boss.seen) { s_boss.seen = 1; int g = eel_gap(m->x), to = g == 1 ? (m->vx > 0 ? 2 : 0) : 1; float t = 1.25f; m->x = PIT(g); m->y = 178; m->vx = (PIT(to) - m->x) / t; m->vy = -(178 - 74) * 4 / t; m->dir = m->vx > 0 ? 1 : -1; eel_lie(m); break; } s_boss.seen = 0; m->state = 0; m->t = fast ? .5f : .9f; } break;
    case 3: m->y = toward(m->y, 126, 150 * STEP); if (m->t > .18f) face(m); want = -.45f; if (m->t <= 0) { m->state = 4; s_eel.to = m->x + m->dir * clampf(fabsf(h.x - m->x) + 4, 46, 78); sfx(S_SWING, 1); } break;
    case 4: m->x = toward(m->x, s_eel.to, (fast ? 330 : 270) * STEP); m->y = toward(m->y, 134, 90 * STEP); if (m->x == s_eel.to) { m->state = 5; m->t = fast ? 2 : 2.6f; m->y = 134; quake(m->x, m->y, .35f); sfx(S_THUD, 1); sfx(S_BREAK, .8f); sparks(m->x + m->dir * 16, m->y - 4, 14, 140, RGB(255, 236, 150)); dust(m->x + m->dir * 14, 132, 6, 60, 24); } break;
    case 5: if (rnd(0, 1) < .12f) bit(0, m->x - m->dir * 15, m->y - 8, rnd(-20, 20), rnd(-40, -10), .4f, RGB(255, 216, 96), 1); if (m->t <= 0) { m->state = 6; s_eel.to = PIT(eel_gap(m->x)); m->dir = s_eel.to > m->x ? 1 : -1; m->vy = -120; } break;
    case 6: m->vy += 520 * STEP; m->x = toward(m->x, s_eel.to, 120 * STEP); m->y += m->vy * STEP; want = atan2f(m->vy, 110); if (m->y > 184) { m->state = 0; m->t = fast ? .6f : 1; } break;
    case 7: { m->y = toward(m->y, 124, 170 * STEP); want = -.12f; float mx = m->x + m->dir * 14, my = m->y - 16; if (m->t > .3f) face(m); if (m->t > 1.9f) { s_eel.fed = 0; break; } if (!s_eel.fed) { s_eel.fed = 1; sfx(S_GULP, 1); } if (rnd(0, 1) < .6f) { float a = rnd(-.9f, .9f), r = rnd(50, 90); bit(0, mx + m->dir * r * cosf(a), my + r * sinf(a), -m->dir * r * cosf(a) * 2.4f, -r * sinf(a) * 2.4f - 20, .4f, rnd(0, 1) < .4f ? RGB(255, 236, 190) : RGB(176, 128, 240), 1); } 
        float dx = mx - h.x, dy = my - h.y + 7, l = sqrtf(dx * dx + dy * dy) + 1; if (l < 150 && dx * m->dir < 6 && h.state == FREE) { float v = dx / l * (h.ground ? 46 : 74) * STEP; walk_x(v); if (l < 15 && h.safe <= 0) { s_by = BOSS; hero_hurt(m->x, 1); h.vx = m->dir * 150; h.vy = -230; m->t = 0; } }
        for (int i = 0; i < NITEM && m->state == 7; i++) { Item *e = &s_item[i]; if (e == m || !e->kind || i == h.carry || !(e->kind <= BOMB || e->kind == KEG || e->kind == POT || e->kind == GEAR || e->kind == MEDKIT)) continue; if (e->kind == COIN || e->kind == BIG || e->kind == GEAR || e->kind == MEDKIT) continue; float ex = mx - e->x, ey = my - e->y + 4, d = sqrtf(ex * ex + ey * ey) + 1; if (d > 130) continue; e->vx = toward(e->vx, ex / d * 170, 900 * STEP); e->vy = toward(e->vy, ey / d * 150 - 8, 1700 * STEP); if (e->kind != BOMB) e->state = 1; if (d < 15 && (e->kind == BOMB || e->kind == KEG)) { e->kind = NONE; blast_new(mx, my, .9f); sfx(S_BOOM, .9f); s_boss.inv = 0; boss_hit(5, mx, my); if (s_boss.hp > 0) { m->state = 5; m->t = 2.4f; m->dir = m->dir; quake(m->x, m->y, .4f); } } else if (d < 13) { e->kind = NONE; sfx(S_PICK, 1); } }
        if (m->state == 7 && m->t <= 0) { for (int i = 0; i < 3; i++) lob(m, mx, my, h.x + (i - 1) * 34, .75f + i * .12f); sfx(S_SPIT, 1); m->state = 6; s_eel.to = m->x; m->vy = -60; } break; }
    case 8: s_shake = fmaxf(s_shake, .12f); if (rnd(0, 1) < .7f) bit(0, h.x + rnd(-70, 70), h.y + rnd(-60, 40), 0, rnd(-150, -60), .5f, rnd(0, 1) < .5f ? RGB(196, 140, 255) : RGB(255, 224, 140), 1); if (m->t <= 0) { turn_over(1); m->state = 0; m->t = .9f; } break;
    }
    if (m->state == 5) want = .06f; s_eel.pitch += (want - s_eel.pitch) * 12 * STEP; if (m->state >= 2 && m->state < 8) eel_trail(m); if (m->state != 2 || h.safe > 0 || h.state == OUT) return;
    for (int i = 0; i < NCOIL; i++) { float x, y; int r = eel_coil(i, &x, &y) + 1; float dx = h.x - x, dy = clampf(y, h.y - h.h, h.y) - y; if (dx * dx + dy * dy < (r + 2) * (r + 2)) { s_by = BOSS; hero_hurt(x, 1); return; } }
}
/* the ring itself burns, and throws you out again */
static void ring_burn(void) { if (!is_boss(s_deck) || !TWO || s_course || h.state == OUT || h.y < 12.6f * T) return; if (h.y > 13 * T || h.vy >= 0) { if (h.safe <= 0) { s_by = 102; hero_hurt(h.x - h.face, 1); } h.state = FREE; h.vy = -300; h.rising = 1; h.vx = clampf(h.vx, -60, 60); sfx(S_FLAME, .8f); for (int i = 0; i < 10; i++) bit(0, h.x + rnd(-6, 6), 12 * T, rnd(-50, 50), rnd(-150, -50), rnd(.3f, .7f), i & 1 ? RGB(255, 224, 140) : RGB(196, 140, 255), 1); } }
static NOINL void boss_step(Item *m) {
    if (s_boss.kind == SWALLOW) ring_burn();
    float fast = fast_now() ? 1 : 0, was = m->t; int k = s_boss.kind; s_boss.m = m; s_boss.inv -= STEP; s_bosshurt -= STEP; m->t -= STEP;
    if (s_boss.hp <= 0) { if (s_flip && s_turnt <= 0) turn_over(1); if ((int)(s_boss.die * 5) != (int)((s_boss.die - STEP) * 5)) { float x = m->x + rnd(-18, 18), y = m->y - rnd(2, 32); if (k == QUEEN) { x = MIDX + rnd(-44, 44); y = SHIPY + rnd(-40, 40); } if (k == WORM) { x = rnd(20, s_lw * T - 20); y = fminf(m->y + rnd(0, 40), s_camy + rnd(20, 56)); } blast_new(x, y, rnd(.6f, .95f)); sparks(x, y, 10, 160, RGB(255, 216, 96)); sfx(S_BOOM, .7f); quake(x, y, .25f); } if (k == WORM) { m->vy += 260 * STEP; m->y += m->vy * STEP; } if (k == LOADER) bee_motes(); if (k == HORN && m->y < FLOORY) m->y = fminf(FLOORY, m->y + 150 * STEP); if ((s_boss.die -= STEP) > 0) return; { float X = k == QUEEN ? MIDX : m->x, Y = k == QUEEN ? SHIPY : k == WORM ? fminf(m->y, s_camy + 40) : m->y - 18; blast_new(X, Y, 1.7f); sparks(X, Y, 40, 300, RGB(255, 208, 96)); sfx(S_BOOM, 1); s_freeze = .06f; } m->kind = NONE; float x = clampf(m->x, 40, s_lw * T - 40), y = k == SWALLOW ? 90 : k == WORM ? h.y - 20 : FLOORY - 14; while (hits(x - 4, y - 8, x + 4, y)) y -= 6; if (k == WORM) x = h.x + (h.x > s_lw * 6 ? -14 : 14); for (int i = 0; i < 3; i++) { Item *c = put(BIG, x, y); if (c) { c->state = 1; c->vx = (i - 1) * 30; c->vy = -160; } } give(any_gear(), x, y); give(W_MED, x, y); s_shake = .5f; sfx(S_WIN, 1); return; }
    if (h.state == OUT && k == SWALLOW) return;
    if (k == SWALLOW) eel_step(m, fast, was); else great_step(m, fast);
    if (h.state == OUT || h.safe > 0 || k == WORM || (k == LANTERN && (m->state < 2 || m->state == 3)) || (k == LOADER && m->state != 0) || (k == QUEEN) || (k == HORN && m->state == 3) || (k == SWALLOW && (m->state < 2 || m->state > 7)) || !boss_in(h.x - HALF + 1, h.y - h.h, h.x + HALF - 1, h.y)) return; float a, b, c, d; boss_box(&a, &b, &c, &d);
    if (h.vy > 20 && h.y < b + 12) { h.vy = in.jump ? -270 : -190; h.rising = in.jump; h.squash = -.14f; if (boss_open()) boss_hit(1, h.x, h.y); sfx(S_STOMP, 1); return; }      /* its back is as good as a spring */
    if (boss_open()) return; s_by = BOSS; hero_hurt(m->x, 1);
}
static void boss_begin(Item *m) { int k = boss_of(s_deck); static const uint8_t HP[NBOSS] = { 18, 20, 24, 30, 32, 36 }; memset(&s_boss, 0, sizeof s_boss); s_boss.kind = (int8_t)k; s_boss.hp = s_boss.max = (int8_t)HP[k]; s_boss.m = m; m->state = 0; m->t = 2.2f; m->dir = -1; if (k != SWALLOW) great_begin(m); else memset(&s_g, 0, sizeof s_g); if (k == SWALLOW) { m->x = PIT(1); m->y = DEEP; eel_lie(m); } 
#ifdef MOTE_HOST
    if (getenv("BW_HALF")) s_boss.hp = (int8_t)(s_boss.max / 2 - 1);
#endif
}
