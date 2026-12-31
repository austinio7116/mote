/* The rules of the fight. Whole numbers only, sixty steps a second, nothing taken from the pictures or from the clock of the
 * console: the same buttons give the same fight everywhere, so two consoles can play it together later.
 * Lengths are sixteenths of a millimetre; directions have a length of 1024. */
enum { ST_INTRO, ST_IDLE, ST_WALKF, ST_WALKB, ST_DASH, ST_HOP, ST_RUN, ST_SIDEIN, ST_SIDEOUT, ST_UPWAIT, ST_JUMP, ST_LAND, ST_CROUCH, ST_GUARD, ST_ATTACK, ST_BLOCK, ST_HIT, ST_CRUMPLE, ST_AIR, ST_WALL, ST_DOWN, ST_RISE, ST_PARRY, ST_PARRIED, ST_THROW, ST_HELD, ST_FREED, ST_SUPERED, ST_WIN, ST_LOSE };
enum { B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_A = 16, B_B = 32, B_LB = 64, B_RB = 128 };
enum { D_NONE, D_F, D_K, D_U, D_D };      /* toward, away, up, down */
enum { EV_NONE, EV_HIT, EV_BLOCK, EV_PARRY, EV_WHIFF, EV_LAND, EV_WALL, EV_KO, EV_SUPER, EV_STEP, EV_JUMP, EV_SWING, EV_GRAB, EV_FREED, EV_CHARGE, EV_GROUND, EV_ROUND, EV_FIGHT, EV_ARMOUR, EV_WAVE, EV_DASH, EV_WINPOSE, EV_THROWN };
#define FULL 300        /* a full super bar */
#define HEALTH 200      /* the middle; every fighter has his own */
#define FULL_HP(w) ((int)g_fd[w].d.hp)
#define Q 16
#define GAP 860         /* how close two bodies come, millimetres */
#define APART 2600      /* and how far they may be from one another: both belong in the picture */
#define HOLD_UP 15      /* UP held for so many steps is a jump, less is a step aside (a tap of a thumb lasts 5 to 14) */
#define TAP_DOWN 15     /* DOWN let go before that is a step aside, held longer he only ducked */
#define MEMORY 9        /* a press is remembered this long */
typedef struct { uint8_t type, who, mv, power; int16_t dmg; uint8_t counter, limb; } Event;
typedef struct {
    int32_t x, z, y, vy, kx, kz; int16_t fx, fz;      /* place, fall, push; where it faces */
    int16_t hp, meter; int16_t t, len; uint8_t st, clip, nr; int8_t mv;      /* nr changes with every new state */
    uint8_t hit, low, crouch, juggle, walled, combo, armour, charge, grav; int16_t cdmg;
    uint8_t held, was, dir, wins; uint8_t press, pdir, page, plb; uint8_t d1, d2, a1, a2;      /* buttons; the remembered press; the last two directions and their age */
    uint8_t lbage, react, guardlow, sup; int8_t scrub;
} Ftr;
typedef struct { Ftr f[2]; uint8_t who[2]; Event ev[24]; uint8_t nev; uint32_t step; int16_t frz, slow, clock, phase_t; uint8_t phase, round, winner, dark, train, sub, need; int8_t darkwho; uint8_t edge; int16_t ring; } Sim;      /* ring: how far from the middle one may stand, mm. edge: 0 a wall, 1 open: nobody is thrown against it */
enum { PH_INTRO, PH_FIGHT, PH_OVER, PH_DONE };
static int32_t isq(int32_t v) { int32_t r = 0, b = 1 << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
static void ev(Sim *s, int type, int who, int mv, int power, int dmg, int counter, int limb) { if (s->nev < 24) { Event *e = &s->ev[s->nev++]; e->type = type; e->who = who; e->mv = mv; e->power = power; e->dmg = dmg; e->counter = counter; e->limb = limb; } }
static void go(Ftr *f, int st, int clip, int len) { f->st = st; f->t = 0; f->clip = clip; f->len = len; f->nr++; f->hit = 0; f->crouch = 0; if (st != ST_ATTACK) { f->mv = -1; f->armour = 0; } f->charge = 0; }
static int idle_clip(const Sim *s, int w) { (void)s; return g_fd[w].d.idle; }
static void rest(Sim *s, int w) { Ftr *f = &s->f[w]; go(f, ST_IDLE, idle_clip(s, w), 0); f->juggle = f->walled = f->combo = 0; f->cdmg = 0; f->y = 0; f->grav = 0; f->sup = 0; }
static int gap_mm(const Sim *s) { const int dx = (s->f[1].x - s->f[0].x) / Q, dz = (s->f[1].z - s->f[0].z) / Q; return isq(dx * dx + dz * dz); }
/* turns f towards the other by at most `most` (1024: at once) */
static void face(Sim *s, int w, int most) {
    Ftr *f = &s->f[w], *o = &s->f[!w]; const int dx = (o->x - f->x) / Q, dz = (o->z - f->z) / Q, l = isq(dx * dx + dz * dz); if (l < 8) return; const int tx = dx * 1024 / l, tz = dz * 1024 / l;
    int nx = f->fx + (tx - f->fx) * most / 1024, nz = f->fz + (tz - f->fz) * most / 1024; const int n = isq(nx * nx + nz * nz); if (n < 64) { nx = tx; nz = tz; } else { nx = nx * 1024 / n; nz = nz * 1024 / n; } f->fx = nx; f->fz = nz;
}
static void walk(Ftr *f, int mm16) { f->x += f->fx * mm16 / 1024; f->z += f->fz * mm16 / 1024; }      /* ahead */
static void aside(const Sim *s, Ftr *f, int mm16) { const int sg = f == &s->f[0] ? 1 : -1; f->x += f->fz * mm16 / 1024 * sg; f->z -= f->fx * mm16 / 1024 * sg; }      /* into the picture */
#define KNOCKED 10      /* extra weight of a body that is knocked away and not lifted */
static bool in_air(const Ftr *f) { return f->st == ST_AIR || f->st == ST_JUMP; }
static bool is_free(const Ftr *f) { return f->st == ST_IDLE || f->st == ST_WALKF || f->st == ST_WALKB || f->st == ST_CROUCH || f->st == ST_GUARD || f->st == ST_RUN; }
static bool untouchable(const Ftr *f) { return f->st == ST_RISE || f->st == ST_HELD || f->st == ST_FREED || f->st == ST_THROW || f->st == ST_SUPERED || f->st == ST_WIN || f->st == ST_LOSE || f->st == ST_INTRO || f->sup; }

static void read_buttons(Ftr *f, int w, uint8_t b) {
    static const uint8_t DIRB[4] = { B_UP, B_DOWN, B_LEFT, B_RIGHT }; f->was = f->held; f->held = b; const uint8_t now = b & ~f->was; int d = D_NONE;
    if (b & B_UP) d = D_U; else if (b & B_DOWN) d = D_D; else if (b & B_LEFT) d = w ? D_F : D_K; else if (b & B_RIGHT) d = w ? D_K : D_F; (void)DIRB;
    if (f->a1 < 250) f->a1++; if (f->a2 < 250) f->a2++; if (f->page < 250) f->page++; if (f->lbage < 250) f->lbage++;
    if (d != f->dir) { f->dir = d; if (d) { f->d2 = f->d1; f->a2 = f->a1; f->d1 = d; f->a1 = 0; } }
    if (now & B_LB) f->lbage = 0;
    if (now & (B_A | B_B | B_RB)) { f->press = now & B_RB ? 3 : now & B_A ? 1 : 2; f->pdir = d; f->page = 0; f->plb = (b & B_LB) != 0; }
    else if ((now & B_LB) && f->press && f->page < 4) f->plb = 1;      /* the two of a pair need not come at the same instant */
}
static int guard_clip(int w, int lo) { const FDef *d = &g_fd[w].d; return lo ? d->low ? d->low : C_GUARDLOW : d->guard ? d->guard : C_GUARD; }
static void attack(Sim *s, int w, int m) { Ftr *f = &s->f[w]; const Move *k = move_of(w, m); go(f, ST_ATTACK, k->clip, k->s + k->a + k->r); f->mv = m; f->press = 0; f->armour = k->flags & F_ARMOUR ? 1 : 0; f->crouch = 0; ev(s, EV_SWING, w, m, k->power, 0, 0, k->limb); }
/* a remembered press becomes a move, if there is one for it here */
static bool try_attack(Sim *s, int w, int stance) {
    Ftr *f = &s->f[w]; if (!f->press || f->page > MEMORY) return false; const FDef *c = &g_fd[w].d; const int b = f->press - 1; int m = -1;
    if (f->plb && b == 0) m = c->special[2];
    else if (f->plb && b == 2) { if (f->meter >= FULL) { m = c->special[3]; f->meter = 0; attack(s, w, m); f->sup = 1; s->dark = 1; s->darkwho = w; s->frz = 34; ev(s, EV_SUPER, w, m, 3, 0, 0, 0); return true; } }
    if (m < 0 && b == 2 && f->d2 == D_D && f->a2 < 26 + f->page && f->a1 < 14 + f->page) { if (f->d1 == D_F) m = c->special[0]; else if (f->d1 == D_K) m = c->special[1]; }
    if (m < 0) { int st = stance; if (st == S_N) st = f->pdir == D_F ? S_F : f->pdir == D_K ? S_K : f->pdir == D_D ? S_D : f->pdir == D_U ? S_U : S_N; m = c->button[st][b]; }
    if (m < 0) return false; face(s, w, 1024); attack(s, w, m); return true;
}
/* how a body will come down is settled when it takes off: by what turned it */
enum { END_BACK, END_SIDE, END_AWAY, END_SLIDE };
static int fall_end(const Ftr *f) { switch (f->clip) { case C_A_SPIN: return END_AWAY; case C_A_HITHI: return END_SIDE; case C_A_BACK: return f->grav >= KNOCKED ? END_SLIDE : END_BACK; case C_A_HIT: return f->juggle & 1 ? END_SIDE : END_BACK; } return END_BACK; }
static int rise_clip(const Ftr *f) { return f->clip == C_LAND_SIDE ? C_RISE_SIDE : f->clip == C_LAND_AWAY ? C_RISE_AWAY : f->clip == C_LIE_FACE || f->clip == C_DROP_FACE ? C_RISE_FACE : C_RISE; }
static void to_down(Sim *s, int w) { static const uint8_t LANDS[4] = { C_LAND_BACK, C_LAND_SIDE, C_LAND_AWAY, C_LAND_SLIDE }; Ftr *f = &s->f[w]; const int end = fall_end(f); f->y = 0; f->vy = 0; go(f, s->phase == PH_FIGHT || f->hp > 0 ? ST_DOWN : ST_LOSE, LANDS[end], 60); if (end != END_SLIDE) { f->kx = f->kx * 3 / 4; f->kz = f->kz * 3 / 4; } ev(s, EV_LAND, w, 0, 1, 0, 0, 0); }
static void fly(Ftr *f, int clip, int vy) { const int j = f->juggle, a = f->armour; go(f, ST_AIR, clip, 0); f->juggle = j; f->armour = a; f->vy = vy; f->y += 8; }

/* the hit itself: what it does to the other */
static void strike(Sim *s, int w, const Move *m, int dmg, int react, int left) {
    Ftr *f = &s->f[w], *o = &s->f[!w]; const bool air = in_air(o), was_attacking = o->st == ST_ATTACK && o->mv >= 0 && move_of(!w, o->mv)->power > 1 && !o->sup && o->t > 3 && o->t < move_of(!w, o->mv)->s && m->power > 0;      /* a counter: struck in the wind-up of a power blow, and not by a mere jab */
    int power = m->power; const bool down = o->st == ST_DOWN;
    if (o->combo == 0 || !(o->st == ST_HIT || o->st == ST_CRUMPLE || o->st == ST_WALL || air || o->st == ST_SUPERED || down)) { o->combo = 0; o->cdmg = 0; o->juggle = 0; o->walled = 0; }
    if (was_attacking && !f->sup) { dmg = dmg * 5 / 4; if (power < 3) power++; }
    if (f->charge) dmg += dmg * f->charge / 40;
    if (!f->sup) { static const uint8_t LESS[10] = { 100, 95, 80, 70, 60, 52, 45, 40, 35, 30 }; dmg = dmg * LESS[o->combo > 9 ? 9 : o->combo] / 100; if (down || o->cdmg > 100) dmg = dmg / 2; }      /* whoever has lost half his health in one go is spared the worst */
    if (dmg < 1) dmg = 1;
    o->combo++; o->cdmg += dmg; o->hp -= dmg; if (o->hp < 0) o->hp = 0; if (o->hp < 1 && (s->train || (f->sup && f->t < 112 && !air))) o->hp = 1;
    f->meter += dmg * 2 + 4; if (f->sup) f->meter = 0; o->meter += dmg * 3 / 2; if (f->meter > FULL) f->meter = FULL; if (o->meter > FULL) o->meter = FULL;
    static const uint8_t FRZ[4] = { 3, 6, 9, 11 }; s->frz = FRZ[power] + (was_attacking ? 2 : 0); ev(s, EV_HIT, w, (int)(m - g_fd[w].move), power, dmg, was_attacking | (o->st == ST_GUARD || o->st == ST_BLOCK) << 1, m->limb);      /* 1 a counter, 2 past a guard */
    const int kd = m->push * 10 * Q / 8; o->kx = f->fx * kd / 1024; o->kz = f->fz * kd / 1024; o->sup = 0;
    if (o->hp <= 0) { if (react != R_LAUNCH) react = react == R_SLAM ? R_SLAM : R_SPIN; s->slow = 84; ev(s, EV_KO, w, (int)(m - g_fd[w].move), 3, 0, 0, m->limb); }
    if (air || down) {      /* juggling: every hit lifts less */
        o->juggle++; o->grav += 3; const int up = react == R_LAUNCH ? 1120 : react == R_SLAM ? -900 : 860 - o->juggle * 55; if (react == R_KNOCK || react == R_SPIN) { const int v = m->push * 14 * Q / 24; o->kx = f->fx * v / 1024; o->kz = f->fz * v / 1024; } else { o->kx = f->fx * 13 * Q / 1024; o->kz = f->fz * 13 * Q / 1024; }
        if (down) { o->y = 100 * Q; } fly(o, react == R_SPIN ? C_A_SPIN : m->ht == H_LOW || down ? C_A_FLIP : m->ht == H_HIGH ? C_A_HITHI : C_A_HIT, up < 260 && up > 0 ? 260 : up); return;
    }
    face(s, !w, 1024); const int stun = left + m->adv + (was_attacking ? 6 : 0);
    switch (react) {
    case R_BACK: go(o, ST_HIT, C_H_BACK, stun); break; case R_LEFT: go(o, ST_HIT, C_H_LEFT, stun); break; case R_RIGHT: go(o, ST_HIT, C_H_RIGHT, stun); break; case R_BODY: go(o, ST_HIT, C_H_BODY, stun); break; case R_LEG: go(o, ST_HIT, C_H_LEG, stun); break;
    case R_STAGGER: go(o, ST_HIT, C_H_STAGGER, stun); break; case R_CRUMPLE: go(o, ST_CRUMPLE, C_CRUMPLE, 66); break;
    case R_LAUNCH: o->grav = 0; fly(o, C_A_LAUNCH, m->lift * 16); o->kx = f->fx * 4 * Q / 1024; o->kz = f->fz * 4 * Q / 1024; break;
    case R_KNOCK: case R_SPIN: { const int v = (m->push * 15 * Q / 26 + 18 * Q) * 5 / 4; o->grav = KNOCKED; fly(o, react == R_SPIN ? C_A_SPIN : C_A_BACK, react == R_SPIN ? 900 : 740); o->kx = f->fx * v / 1024; o->kz = f->fz * v / 1024; break; }
    case R_SLAM: o->grav = 0; fly(o, C_A_BACK, 200); o->kx /= 2; o->kz /= 2; break;
    }
}
static bool guards(const Ftr *o, int ht) { if (!(o->st == ST_GUARD || o->st == ST_BLOCK)) return false; return ht == H_THROW ? false : ht == H_LOW ? o->guardlow : ht == H_MID ? !o->guardlow : true; }
/* does the move reach the other now? */
static bool touches(const Sim *s, int w, const Move *m, int t) {
    const Ftr *f = &s->f[w], *o = &s->f[!w]; if (untouchable(o)) return false; const int dx = (o->x - f->x) / Q, dz = (o->z - f->z) / Q, ahead = (dx * f->fx + dz * f->fz) / 1024, side = (dx * f->fz - dz * f->fx) / 1024, y = o->y / Q; int reach = m->reach + 130;
    if (m->flags & F_RING) { return dx * dx + dz * dz < reach * reach && y < 260; }
    if (m->flags & F_FAR) { const int k = t - m->s + 1; const int to = reach * k / m->a, from = reach * (k - 1) / m->a - 250; if (ahead < from || ahead > to + 200 || y > 500) return false; }
    else { if (in_air(o)) reach += 160; if (ahead > reach || ahead < -300) return false; if (y > 1500) return false; }
    if (side > m->width / 2 + 130 || side < -m->width / 2 - 130) return false;
    if (o->st == ST_DOWN) return (m->ht == H_LOW || m->react == R_SLAM) && !o->hit;
    if (o->st == ST_JUMP) return m->ht != H_LOW && m->ht != H_THROW && y < 900;
    if (o->st == ST_AIR) return m->ht != H_THROW && !(m->ht == H_LOW && y > 250);
    if (o->st == ST_ATTACK && o->mv >= 0) { const Move *k = move_of(!w, o->mv); if ((k->flags & F_HOPS) && o->t > 8 && o->t < k->s + k->a && (m->ht == H_LOW || m->ht == H_THROW)) return false; if ((k->flags & F_EVADE) && o->t < k->s * 2 / 3) return false; }
    if (m->ht == H_HIGH && o->crouch) return false; if (m->ht == H_THROW && (o->crouch || in_air(o) || o->st == ST_HIT || o->st == ST_BLOCK || o->st == ST_CRUMPLE || o->st == ST_WALL)) return false; return true;
}
static void fight_attack(Sim *s, int w) {
    Ftr *f = &s->f[w], *o = &s->f[!w]; const Move *m = move_of(w, f->mv); const int t = f->t; const FDef *c = &g_fd[w].d;
    if ((m->flags & F_CHARGE) && t == m->s * 5 / 8 && (f->held & B_RB) && f->charge < 26) { f->charge++; f->t--; if (f->charge == 5 || f->charge == 26) ev(s, EV_CHARGE, w, f->mv, f->charge > 20, 0, 0, m->limb); return; }
    if (t <= 4 && f->lbage <= t && !f->sup && (f->held & (B_A | B_RB)) && (f->held & B_LB)) { f->press = f->held & B_RB ? 3 : 1; f->plb = 1; f->page = 0; f->pdir = D_NONE; if (f->press == 1 || f->meter >= FULL) { try_attack(s, w, S_N); return; } }      /* LB came a moment after the other button: still a pair */
    if (t < 4) face(s, w, 512); else if (t < m->s && (m->flags & (F_HOMING | F_SUPER))) face(s, w, 300); else if (t < m->s - 6) face(s, w, 60);
    if (m->fd && t >= m->f0 && t < m->f1 && !(f->sup == 2)) walk(f, m->fd * Q / (m->f1 - m->f0));
    if (t == m->s && (m->flags & (F_RING | F_FAR))) ev(s, m->flags & F_FAR ? EV_WAVE : EV_GROUND, w, f->mv, m->power, 0, 0, m->limb);
    if (t == m->s && f->charge > 20 && !(m->flags & F_RING)) ev(s, EV_WAVE + 0, w, f->mv, 0, 0, 0, m->limb);
    if (f->sup == 2) {      /* the super has taken hold: it runs to its end */
        for (int i = 1; i < c->nhit; i++) if (c->hit[i].t == t) { const bool last = i == c->nhit - 1; const int y = c->hit[i].y * 10 * Q; o->sup = 0; f->sup = 1; strike(s, w, m, c->hit[i].dmg, c->hit[i].react, 40); f->sup = 2; if (last) s->frz = 24; if (!last && o->hp > 0) { go(o, ST_SUPERED, c->hit[i].clip, 90); o->kx = o->kz = 0; o->y = y; } else { if (y && o->hp > 0) o->y = y; s->dark = 0; } if (o->hp <= 0) s->dark = 0; }
        if (o->st == ST_SUPERED) { const int g = gap_mm(s), want = c->gap; const int d = (want - g) * Q / 6; o->x += f->fx * d / 1024; o->z += f->fz * d / 1024; }
        if (t >= 169) { f->sup = 0; rest(s, w); } return;
    }
    if (f->sup && t >= m->s + m->a + 30) { s->dark = 0; f->sup = 0; rest(s, w); f->t = 0; go(f, ST_LAND, C_LAND, 14); return; }
    if (t >= m->s && t < m->s + m->a && !f->hit && touches(s, w, m, t)) {
        const int left = m->s + m->a + m->r - t;
        if ((m->flags & F_THROW) && !in_air(o) && o->st != ST_DOWN && !(m->ht != H_THROW && guards(o, m->ht))) { f->hit = 1; go(f, ST_THROW, m->clip, 78); f->t = m->s; f->mv = (int8_t)(m - g_fd[w].move); go(o, ST_HELD, C_HELD, 60); o->scrub = 0; face(s, !w, 1024); ev(s, EV_GRAB, w, f->mv, 1, 0, 0, m->limb); s->frz = 4; return; }
        f->hit = 1; const bool full = f->charge >= 26;
        if (o->st == ST_GUARD && guards(o, m->ht) && o->lbage <= 7 && !(m->flags & F_SUPER)) { ev(s, EV_PARRY, !w, f->mv, m->power, 0, 0, m->limb); s->frz = 10; go(o, ST_PARRY, C_PARRY, 16); o->meter += 30; if (o->meter > FULL) o->meter = FULL; go(f, ST_PARRIED, C_PARRIED, 40); f->sup = 0; return; }
        if (guards(o, m->ht) && !full) {
            ev(s, EV_BLOCK, w, f->mv, m->power, 0, 0, m->limb); s->frz = 2 + m->power; const int lo = o->guardlow; int stun = left + m->blk; if (stun < 8) stun = 8; go(o, ST_BLOCK, lo ? C_GHITLOW : C_GHIT, stun); o->guardlow = lo; o->crouch = lo; const int k = (m->push * 7 + 120) * Q / 8; o->kx = f->fx * k / 1024; o->kz = f->fz * k / 1024; f->meter += 5; if (f->meter > FULL) f->meter = FULL; return;
        }
        if (o->armour && o->st == ST_ATTACK && o->t < move_of(!w, o->mv)->s) { o->armour = 0; o->hp -= m->dmg / 2; if (o->hp < 1) o->hp = 1; s->frz = 6; ev(s, EV_ARMOUR, w, f->mv, 1, 0, 0, m->limb); return; }
        if (m->flags & F_SUPER) { strike(s, w, m, c->hit[0].dmg, c->hit[0].react, 40); if (o->hp > 0 && !in_air(o)) { f->sup = 2; go(o, ST_SUPERED, c->hit[0].clip, 90); o->kx = o->kz = 0; } else s->dark = 0; return; }
        const int nr = f->hit; strike(s, w, m, m->dmg, m->react, left); f->hit = nr; o->hit = 1;
    }
    if (t == m->s + m->a && !f->hit) ev(s, EV_WHIFF, w, f->mv, m->power, 0, 0, m->limb);
    /* the next blow of a string: pressed in time, it starts as soon as this one has done its work */
    if (f->press && f->page <= 16 && !f->plb && t >= m->s + m->a && t <= m->s + m->a + 12) { const int n = m->next[f->press - 1]; if (n >= 0) { face(s, w, f->hit ? 700 : 200); attack(s, w, n); return; } }
    if (t >= f->len) { rest(s, w); }
}
static void step_one(Sim *s, int w) {
    Ftr *f = &s->f[w], *o = &s->f[!w]; const bool can = s->phase == PH_FIGHT; f->t++; const uint8_t b = can ? f->held : 0, now = can ? f->held & ~f->was : 0; const int d = can ? f->dir : 0; (void)now;
    switch (f->st) {
    case ST_INTRO: if (f->t >= f->len) rest(s, w); break;
    case ST_IDLE: case ST_WALKF: case ST_WALKB: case ST_CROUCH: case ST_GUARD: case ST_RUN: {
        face(s, w, 1024);
        if (can && try_attack(s, w, f->st == ST_RUN ? S_RUN : S_N)) break;
        if (b & B_LB) { const int lo = d == D_D; if (f->st != ST_GUARD || f->guardlow != lo) { const int a = f->st == ST_GUARD; go(f, ST_GUARD, guard_clip(w, lo), 0); if (a) f->t = 8; } f->guardlow = f->crouch = lo; break; }
        if (f->st == ST_CROUCH && d != D_D) { if (f->t < TAP_DOWN) { go(f, ST_SIDEOUT, C_SIDEOUT, 17); ev(s, EV_STEP, w, 0, 0, 0, 0, 0); break; } rest(s, w); break; }
        if (f->st == ST_RUN) { if (d == D_F && gap_mm(s) > 900) { walk(f, 62 * Q); if (f->t % 10 == 1) ev(s, EV_STEP, w, 1, 0, 0, 0, 0); break; } rest(s, w); }
        if (d == D_D) { if (f->st != ST_CROUCH) go(f, ST_CROUCH, g_fd[w].d.crouch ? g_fd[w].d.crouch : C_CROUCH, 0); f->crouch = 1; break; }
        if (d == D_U && f->a1 == 0) { go(f, ST_SIDEIN, C_SIDEIN, 17); ev(s, EV_STEP, w, 0, 0, 0, 0, 0); break; }      /* the step begins with the press; UP held on makes a jump of it */
        if (d == D_F && f->a1 == 0 && f->d2 == D_F && f->a2 < 16) { go(f, ST_DASH, C_DASH, 17); ev(s, EV_DASH, w, 0, 0, 0, 0, 0); break; }
        if (d == D_K && f->a1 == 0 && f->d2 == D_K && f->a2 < 16) { go(f, ST_HOP, C_HOP, 19); ev(s, EV_DASH, w, 1, 0, 0, 0, 0); break; }
        { const int st = d == D_F ? ST_WALKF : d == D_K ? ST_WALKB : ST_IDLE; if (f->st != st) { f->st = st; f->crouch = 0; f->clip = st == ST_IDLE ? idle_clip(s, w) : g_fd[w].d.walk; if (st == ST_IDLE) { f->combo = 0; f->cdmg = 0; } } if (st == ST_WALKF && gap_mm(s) > GAP + 30) walk(f, 26 * Q * g_fd[w].d.walkf / 100); if (st == ST_WALKB) walk(f, -21 * Q * g_fd[w].d.walkb / 100); }
        break; }
    case ST_DASH: face(s, w, 1024); if (f->t > 5 && b & B_LB && !(f->press && f->page <= MEMORY)) { rest(s, w); break; } if (f->t < 12) walk(f, (gap_mm(s) > 850 ? 78 : 10) * Q); if (can && f->t > 5 && f->press && f->page <= MEMORY && try_attack(s, w, S_N)) break; if (f->t >= f->len) { if (d == D_F && gap_mm(s) > 1300) { go(f, ST_RUN, C_RUN, 0); } else rest(s, w); } break;
    case ST_HOP: face(s, w, 1024); if (f->t > 12 && b & B_LB) { rest(s, w); break; } if (f->t < 13) walk(f, -82 * Q); if (f->t >= f->len) rest(s, w); break;
    case ST_SIDEIN: case ST_SIDEOUT: { if (f->st == ST_SIDEIN && d == D_U && can) { if (f->press && f->page <= MEMORY) { f->pdir = D_U; if (try_attack(s, w, S_N)) break; } if (f->t >= HOLD_UP) { go(f, ST_JUMP, C_JUMP, 0); f->vy = 1180; f->y = 8; ev(s, EV_JUMP, w, 0, 0, 0, 0, 0); break; } }
        const int sp = f->t < 13 ? 62 * Q : 12 * Q; aside(s, f, f->st == ST_SIDEIN ? sp : -sp); face(s, w, 1024); if (f->st == ST_SIDEOUT && f->t < 5 && (d == D_F || d == D_K)) { rest(s, w); break; } if (can && f->t > 7 && try_attack(s, w, S_SIDE)) break; if (f->t > 11 && (b & B_LB)) { rest(s, w); break; } if (f->t >= f->len) rest(s, w); break; }
    case ST_JUMP: f->y += f->vy; f->vy -= 74; if (can && f->press && f->page <= MEMORY) { f->pdir = D_U; const int y = f->y; if (try_attack(s, w, S_N)) { f->y = 0; (void)y; break; } } if (f->y <= 0) { f->y = 0; go(f, ST_LAND, C_LAND, 8); ev(s, EV_LAND, w, 0, 0, 0, 0, 0); } break;
    case ST_LAND: case ST_PARRY: if (f->st == ST_PARRY && f->t > 5 && can && try_attack(s, w, S_N)) break; if (f->t >= f->len) rest(s, w); break;
    case ST_ATTACK: fight_attack(s, w); break;
    case ST_BLOCK: if (f->t >= f->len) { const int lo = f->guardlow; rest(s, w); if (b & B_LB) { go(f, ST_GUARD, guard_clip(w, lo), 0); f->guardlow = f->crouch = lo; f->t = 20; } } break;
    case ST_HIT: case ST_PARRIED: case ST_FREED: if (f->t >= f->len) rest(s, w); break;
    case ST_CRUMPLE: if (f->t >= f->len) { go(f, ST_DOWN, C_LIE_FACE, 60); f->t = 14; } break;
    case ST_AIR: { f->y += f->vy; f->vy -= 44 + f->grav + (f->vy < 0 && f->grav >= KNOCKED ? 14 : 0); if (f->vy < -1500) f->vy = -1500; if (f->y <= 0) to_down(s, w); break; }
    case ST_WALL: if (f->t >= f->len) { go(f, ST_DOWN, C_DROP_FACE, 60); f->t = 10; } break;
    case ST_DOWN: f->crouch = 1; if (s->phase != PH_FIGHT && f->hp <= 0) { f->st = ST_LOSE; break; } if (f->t > 46 || (f->t > 20 && (b & (B_A | B_B | B_UP | B_LB | B_RB | B_DOWN | B_LEFT | B_RIGHT)))) { go(f, ST_RISE, rise_clip(f), 30); f->combo = 0; f->cdmg = 0; f->juggle = 0; f->walled = 0; } break;
    case ST_RISE: face(s, w, 1024); if (f->t >= f->len) { rest(s, w); f->press = 0; } break;
    case ST_THROW: {
        const Move *m = move_of(w, f->mv); face(s, w, 300); const int kind = m->lift, off = kind == 1 ? 35 : 30; if (f->t == 44) { o->armour = 0; strike(s, w, m, m->dmg, kind == 2 ? R_KNOCK : R_SLAM, 30); if (kind != 2) { o->y = 60 * Q; o->vy = -300; } }
        if (o->st == ST_HELD) { const int g = gap_mm(s), dd = ((kind ? 660 : 780) - g) * Q / 5; o->x += f->fx * dd / 1024; o->z += f->fz * dd / 1024; if (f->t == off && kind != 2) { o->clip = C_THROWN; o->nr++; o->t = 0; ev(s, EV_THROWN, w, f->mv, 0, 0, 0, 0); } if (kind == 2) { if (f->t == 34) ev(s, EV_THROWN, w, f->mv, 0, 0, 0, 0); if (f->t < 44) o->y = clampi(f->t - 26, 0, 6) * 30 * Q; } else if (kind == 1) { if (f->t < 44) o->y = (f->t < 40 ? clampi(f->t - 21, 0, 14) * 42 : (44 - f->t) * 147) * Q; } else if (o->clip == C_THROWN) o->y = f->t < 38 ? (f->t - 29) * 70 * Q : (44 - f->t) * 95 * Q; }
        if (f->t >= f->len) rest(s, w); break; }
    case ST_HELD: if (f->clip == C_HELD && f->press == 1 && f->page < 6 && f->t < 18) { ev(s, EV_FREED, w, 0, 1, 0, 0, 0); s->frz = 5; go(f, ST_FREED, C_PARRY, 20); go(o, ST_FREED, C_PARRIED, 24); f->press = 0; const int k = 60 * Q; f->kx = -f->fx * k / 1024; f->kz = -f->fz * k / 1024; o->kx = -o->fx * k / 1024; o->kz = -o->fz * k / 1024; } else if (o->st != ST_THROW) rest(s, w); break;
    case ST_SUPERED: if (o->sup != 2) rest(s, w); break;
    case ST_WIN: case ST_LOSE: break;
    }
    if (f->st == ST_IDLE && f->t == 0 && b & B_LB && !(f->press && f->page <= MEMORY)) { const int lo = d == D_D; go(f, ST_GUARD, guard_clip(w, lo), 0); f->guardlow = f->crouch = lo; }      /* LB held on: the guard is up in the very step in which he is free again */
}
static void bounds(Sim *s) {
    for (int w = 0; w < 2; w++) { Ftr *f = &s->f[w]; f->x += f->kx; f->z += f->kz; if (!in_air(f)) { f->kx = f->kx * 7 / 8; f->kz = f->kz * 7 / 8; } }
    for (int it = 0; it < 2; it++) {
        const int g = gap_mm(s); const bool held = s->f[0].st == ST_HELD || s->f[1].st == ST_HELD; int need = held ? 600 : GAP; if (s->f[0].st == ST_DOWN || s->f[1].st == ST_DOWN || s->f[0].st == ST_LOSE || s->f[1].st == ST_LOSE) need = 420;
        if (g < need) { Ftr *a = &s->f[0], *b = &s->f[1]; int dx = b->x - a->x, dz = b->z - a->z; const int l = isq((dx / Q) * (dx / Q) + (dz / Q) * (dz / Q)); if (l < 4) { dx = a->fx; dz = a->fz; } else { dx = dx / Q * 1024 / l; dz = dz / Q * 1024 / l; } const int p = (need - g) * Q / 2 + 1; a->x -= dx * p / 1024; a->z -= dz * p / 1024; b->x += dx * p / 1024; b->z += dz * p / 1024; }
        if (g > APART) {      /* the one who goes away stops */
            Ftr *a = &s->f[0], *b = &s->f[1]; const int dx = (b->x - a->x) / Q * 1024 / g, dz = (b->z - a->z) / Q * 1024 / g, p = (g - APART) * Q; const bool ma = in_air(a) || a->st == ST_WALKB || a->st == ST_HOP, mb = in_air(b) || b->st == ST_WALKB || b->st == ST_HOP; const int pa = ma == mb ? p / 2 : ma ? p : 0, pb = p - pa;
            a->x += dx * pa / 1024; a->z += dz * pa / 1024; b->x -= dx * pb / 1024; b->z -= dz * pb / 1024;
        }
        for (int w = 0; w < 2; w++) {
            Ftr *f = &s->f[w]; const int x = f->x / Q, z = f->z / Q, r = isq(x * x + z * z); if (r <= s->ring) continue; const int over = r - s->ring; f->x -= f->x / r * over; f->z -= f->z / r * over;
            if (!s->edge && f->st == ST_AIR && !f->walled && (f->kx * (x / 8) + f->kz * (z / 8)) / (r / 8 + 1) > 24 * Q && f->clip != C_A_LAUNCH) { const int j = f->juggle, c = f->combo, d = f->cdmg; f->y = 0; go(f, ST_WALL, C_WALL, 46); f->juggle = j; f->combo = c; f->cdmg = d + 6; f->walled = 1; f->kx = f->kz = 0; f->hp -= 6; if (f->hp < 1) f->hp = s->phase == PH_FIGHT ? 1 : 0; s->frz = 7; ev(s, EV_WALL, w, 0, 2, 6, 0, 0); if (f->hp <= 0) f->len = 40; }
            else { f->kx = 0; f->kz = 0; }
        }
    }
}
static void round_start(Sim *s) {
    const uint8_t w0 = s->f[0].wins, w1 = s->f[1].wins; const int m0 = s->f[0].meter, m1 = s->f[1].meter; memset(s->f, 0, sizeof s->f); s->f[0].wins = w0; s->f[1].wins = w1; s->f[0].meter = m0; s->f[1].meter = m1;
    s->f[0].x = -739 * Q; s->f[0].z = 881 * Q; s->f[1].x = 739 * Q; s->f[1].z = -881 * Q; s->f[0].fx = 658; s->f[0].fz = -784; s->f[1].fx = -658; s->f[1].fz = 784; s->phase = PH_INTRO; s->phase_t = 0; s->clock = 60 * 60; s->frz = s->slow = 0; s->dark = 0; s->nev = 0;
    for (int w = 0; w < 2; w++) { Ftr *f = &s->f[w]; f->hp = FULL_HP(w); f->lbage = f->a1 = f->a2 = f->page = 200; f->mv = -1; if (s->round == 0 && !s->train) go(f, ST_INTRO, g_fd[w].d.intro, 70); else rest(s, w); }
    if (s->train) { s->phase = PH_FIGHT; s->clock = 0; } else ev(s, EV_ROUND, 0, s->round, 0, 0, 0, 0);
}
static void sim_start(Sim *s, int a, int b, bool train, int need, int ring, int edge) { memset(s, 0, sizeof *s); s->who[0] = a; s->who[1] = b; s->train = train; s->need = need; s->ring = (int16_t)ring; s->edge = (uint8_t)edge; round_start(s); }
/* one sixtieth of a second */
static void sim_step(Sim *s, uint8_t b0, uint8_t b1) {
    s->nev = 0; s->step++; read_buttons(&s->f[0], 0, b0); read_buttons(&s->f[1], 1, b1);
    if (s->frz > 0) { s->frz--; return; }
    if (s->slow > 0) { s->slow--; if (s->slow % 3) return; }      /* the deciding blow, slowly */
    s->phase_t++;
    if (s->phase == PH_INTRO) { const int n = s->round == 0 ? 120 : 84; if (s->phase_t == n - 24) ev(s, EV_FIGHT, 0, 0, 0, 0, 0, 0); if (s->phase_t >= n) { s->phase = PH_FIGHT; s->phase_t = 0; } }
    if (s->phase == PH_FIGHT && !s->train && !s->dark && s->clock > 0) s->clock--;
    const int first = s->step & 1; for (int i = 0; i < 2; i++) { const int w = i ^ first; if (s->f[!w].sup == 1 && s->f[w].st != ST_ATTACK && s->f[!w].t < 20) continue; step_one(s, w); }      /* neither side is always served first */
    bounds(s);
    if (s->phase == PH_FIGHT && !s->train && (s->f[0].hp <= 0 || s->f[1].hp <= 0 || s->clock == 0)) {
        if (s->f[0].hp > 0 && s->f[1].hp > 0) for (int w = 0; w < 2; w++) if (s->f[w].st == ST_ATTACK && s->f[w].sup) { return; }
        s->phase = PH_OVER; s->phase_t = 0; const int a = s->f[0].hp, b = s->f[1].hp; s->winner = a == b ? 2 : a > b ? 0 : 1; if (s->winner == 2) { s->f[0].wins++; s->f[1].wins++; } else s->f[s->winner].wins++; }
    if (s->phase == PH_OVER) {
        if (s->phase_t > 50) for (int w = 0; w < 2; w++) { Ftr *f = &s->f[w]; if (!is_free(f) && f->st != ST_LAND) continue; if (s->winner == w) { go(f, ST_WIN, g_fd[w].d.win, 0); ev(s, EV_WINPOSE, w, 0, 0, 0, 0, 0); } else go(f, ST_LOSE, g_fd[w].d.lose ? g_fd[w].d.lose : C_KNEEL, 0); }
        if (s->phase_t > 230) { const int a = s->f[0].wins, b = s->f[1].wins; if ((a >= s->need || b >= s->need) && a != b) s->phase = PH_DONE; else if (s->round < 8) { s->round++; round_start(s); } else s->phase = PH_DONE; }
    }
    if (s->train) for (int w = 0; w < 2; w++) if (is_free(&s->f[w]) && s->f[w].t > 40) { if (s->f[w].hp < FULL_HP(w)) s->f[w].hp += 2; if (s->f[w].hp > FULL_HP(w)) s->f[w].hp = FULL_HP(w); s->f[w].meter = FULL; }
}
