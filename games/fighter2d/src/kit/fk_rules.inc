/* The rules. fk_step() moves the fight on by one sixtieth of a second and depends on nothing but the fight itself and the two bytes of buttons. */
static uint32_t fk_random(FkFight *g) { g->rng ^= g->rng << 13; g->rng ^= g->rng >> 17; g->rng ^= g->rng << 5; return g->rng; }
static void fk_tell(FkFight *g, int what, int who, int n, int power, int x, int y) {
    if (g->nev < FK_EVENTS) g->ev[g->nev++] = (FkEvent){ (uint8_t)what, (uint8_t)who, (uint8_t)n, (uint8_t)power, (int16_t)x, (int16_t)y };
}
static uint32_t fk_sum(const FkFight *g) {      /* a check sum of the whole state */
    const uint8_t *p = (const uint8_t *)g; uint32_t h = 2166136261u;
    for (unsigned i = 0; i < FK_STATE_BYTES; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

/* ---- questions about a fighter ---- */
static bool fk_in_air(const FkFighter *f) { return f->y < 0 || f->state == FK_AIR || f->state == FK_AIRDASH || f->state == FK_FLYING || f->state == FK_GUARDAIR; }
static bool fk_is_low(const FkFighter *f) {      /* crouching: hit by what hits crouchers, and small */
    return f->state == FK_CROUCH || f->state == FK_GUARDLOW || f->state == FK_HURTLOW || (f->state == FK_ATTACK && fk_char(f)->move[f->move].dir == FK_DOWNWARD && !fk_in_air(f));
}
static bool fk_pinned(const FkFighter *f) { return f->state == FK_FLYING && (f->stun & FK_FLOAT); }
static bool fk_is_stunned(const FkFighter *f) { return f->state >= FK_HURT && f->state <= FK_HELD; }
static bool fk_is_free(const FkFighter *f) { return f->state <= FK_CROUCH || f->state == FK_AIR || (f->state == FK_LANDING && f->t >= f->stun); }
static const FkMove *fk_move(const FkFighter *f) { return f->state == FK_ATTACK ? &fk_char(f)->move[f->move] : 0; }

/* which drawing a row of cels shows at a step; -1 behind its end */
static int fk_cel_at(const FkCel *c, int n, bool loop, int t) {
    int all = 0; for (int i = 0; i < n; i++) all += c[i].time;
    if (!all) return n ? c[0].pic : -1;
    if (t >= all) { if (!loop) return c[n - 1].pic; t %= all; }
    for (int i = 0; i < n; i++) { if (t < c[i].time) return c[i].pic; t -= c[i].time; }
    return c[n - 1].pic;
}
static int fk_anim_of(const FkFighter *f) {
    static const uint8_t A[] = { FK_A_IDLE, FK_A_WALK, FK_A_BACK, FK_A_CROUCH, FK_A_JUMP, FK_A_RISE, FK_A_LAND, FK_A_DASH, FK_A_BACKDASH, FK_A_AIRDASH, FK_A_IDLE, FK_A_GUARD, FK_A_GUARDLOW, FK_A_GUARDAIR,
        FK_A_HURT, FK_A_HURTLOW, FK_A_STAGGER, FK_A_CRUMPLE, FK_A_FLY, FK_A_DOWN, FK_A_GETUP, FK_A_HELD, FK_A_WIN, FK_A_LOSE };
    if (f->state == FK_AIR) return f->vy < 0 ? FK_A_RISE : fk_char(f)->glide && (f->wasin & FK_UP) ? FK_A_GLIDE : FK_A_FALL;
    if (f->state == FK_AIRDASH && f->dashdir == FK_AWAY) return FK_A_AIRBACK;
    if (f->state == FK_FLYING) return f->vy < 0 ? FK_A_FLY : FK_A_TUMBLE;
    return A[f->state];
}
/* the row of drawings (or poses) a fighter shows, and the step in it */
static const FkCel *fk_row(const FkFight *g, const FkFighter *f, int *n, bool *loop, int *t) {
    const FkChar *c = fk_char(f); *loop = false; if (f->state == FK_ATTACK) { const FkMove *m = &c->move[f->move]; *n = m->ncel; *t = f->t; return m->cel; }
    const int k = g->phase == FK_INTRO && f->state == FK_STAND ? FK_A_INTRO : fk_anim_of(f); const FkAnim *a = &c->anim[k]; *n = a->n; *loop = a->loop && k != FK_A_INTRO;
    *t = k == FK_A_INTRO ? g->t : k == FK_A_FLY ? f->t + (f->combo & 1) * a->cel[0].time : k == FK_A_FALL || k == FK_A_TUMBLE ? f->vy / 48 : f->t; return a->cel;      /* falling follows its speed */
}
static int fk_picture(const FkFight *g, const FkFighter *f) { int n, t; bool loop; const FkCel *c = fk_row(g, f, &n, &loop, &t); return fk_cel_at(c, n, loop, t); }
/* a box in the world, in pixels: left, top, right, bottom */
typedef struct { int l, t, r, b; } FkArea;
static FkArea fk_area(int32_t x, int32_t y, int face, FkBox b) {
    const int px = x >> 8, py = y >> 8, l = face > 0 ? px + b.x : px - b.x - b.w; return (FkArea){ l, py + b.y, l + b.w, py + b.y + b.h };
}
static bool fk_touch(FkArea a, FkArea b, int *x, int *y) {
    const int l = a.l > b.l ? a.l : b.l, r = a.r < b.r ? a.r : b.r, t = a.t > b.t ? a.t : b.t, d = a.b < b.b ? a.b : b.b;
    if (l >= r || t >= d) return false;
    *x = (l + r) / 2; *y = (t + d) / 2; return true;
}

/* ---- changing state ---- */
static void fk_set(FkFighter *f, int state, int stun) { f->state = (uint8_t)state; f->t = 0; f->stun = (uint8_t)stun; }
static void fk_free(FkFighter *f) { fk_set(f, f->y < 0 ? FK_AIR : FK_STAND, 0); }
static void fk_start_move(FkFight *g, FkFighter *f, int m) {
    const FkMove *v = &fk_char(f)->move[m]; f->move = (uint8_t)m; f->contact = FK_MISSED; f->done = 0; f->meter -= v->cost;
    if (f->y >= 0) f->vx = 0;
    fk_set(f, FK_ATTACK, 0); for (int i = 0; i < 4; i++) f->press[i] = 255;
    (void)g;
}
static void fk_dash(FkFight *g, FkFighter *f, int dir) {
    const FkChar *c = fk_char(f); f->press[2] = 255; f->dashdir = (int8_t)dir;
    if (f->y < 0) {
        f->dashes++; fk_set(f, FK_AIRDASH, 0); f->vx = 0; f->vy = 0;
        if (dir == FK_UPWARD) f->vy = (int16_t)(-c->airdash * 7 / 8); else if (dir == FK_DOWNWARD) f->vy = c->airdash; else f->vx = (int16_t)(dir == FK_AWAY ? -f->face * c->airdash : f->face * c->airdash);
    } else { fk_set(f, dir == FK_AWAY ? FK_BACKDASH : FK_DASH, 0); f->vx = (int16_t)(dir == FK_AWAY ? -f->face * c->dash : f->face * c->dash); }
    fk_tell(g, FK_EV_DASH, (int)(f - g->f), dir, 0, f->x >> 8, f->y >> 8);
}
static void fk_jump(FkFighter *f) { fk_set(f, FK_JUMPING, 0); f->vx = 0; f->jdir = f->sideage <= fk_rules.buffer ? f->side : 0; }
static void fk_leave_ground(FkFight *g, FkFighter *f) {
    const FkChar *c = fk_char(f); f->vy = (int16_t)-c->jump; f->vx = (int16_t)(f->jdir == FK_RIGHT ? c->jumpx : f->jdir == FK_LEFT ? -c->jumpx : 0); fk_set(f, FK_AIR, 0);
    fk_tell(g, FK_EV_JUMP, (int)(f - g->f), 0, 0, f->x >> 8, f->y >> 8);
}

/* ---- buttons ---- */
static int fk_way(const FkFighter *f, uint8_t in) {      /* left and right as the fighter sees them */
    if (in & FK_UP) return FK_UPWARD;
    if (in & FK_DOWN) return FK_DOWNWARD;
    if (in & (FK_LEFT | FK_RIGHT)) return ((in & FK_RIGHT) != 0) == (f->face > 0) ? FK_TOWARD : FK_AWAY;
    return FK_ANYWAY;
}
static void fk_remember(FkFighter *f, uint8_t in, bool still) {      /* still: during hit stop and before a super nothing grows old, so no press is lost */
    static const uint8_t B[4] = { FK_A, FK_B, FK_LB, FK_RB };
    for (int i = 0; i < 4; i++) { if (f->press[i] < 255 && !still) f->press[i]++; if ((in & B[i]) && !(f->wasin & B[i])) f->press[i] = 0; }
    if (in & (FK_LEFT | FK_RIGHT)) { f->side = in & (FK_LEFT | FK_RIGHT); f->sideage = 0; } else if (f->sideage < 255 && !still) f->sideage++;
    for (int i = 0; i < 4; i++) if (f->trailage[i] < 255 && !still) f->trailage[i]++;
    if ((in & 15) != (f->wasin & 15) && (in & 15)) { for (int i = 3; i; i--) { f->trail[i] = f->trail[i - 1]; f->trailage[i] = f->trailage[i - 1]; } f->trail[0] = (uint8_t)fk_way(f, in); f->trailage[0] = 0; }
    f->wasin = in;
}
static bool fk_called(const FkFighter *f, const FkMove *m, uint8_t in) {      /* do the buttons ask for this move? */
    static const uint8_t B[4] = { FK_A, FK_B, FK_LB, FK_RB }; bool fresh = false;
    for (int i = 0; i < 4; i++) if (m->buttons & B[i]) { if (f->press[i] <= fk_rules.buffer) fresh = true; else if (!(in & B[i])) return false; }
    if (!fresh) return false;
    if (m->motion[0]) {      /* directions pressed one after another, the last one newest */
        int n = 0; while (n < 3 && m->motion[n]) n++;
        for (int i = 0; i < n; i++) if (f->trail[i] != m->motion[n - 1 - i] || f->trailage[i] > 14 + 12 * i) return false;
        return true;
    }
    return m->dir == FK_ANYWAY || m->dir == fk_way(f, in);
}
/* a move, jump or dash if one is asked for and allowed. may: which kinds; from: the move it would follow, or -1 */
static bool fk_spent(const FkFight *g, const FkFighter *f, const FkMove *m) {      /* so many of the fighter's own shots are flying that there may be no more? */
    if (!fk_rules.shots || m->kind == FK_SUPER) return false;
    int n = 0, who = f == &g->f[1]; bool shoots = false; for (int i = 0; i < m->ncue; i++) if (m->cue[i].what == FK_E_SHOT) shoots = true;
    if (shoots) for (int i = 0; i < FK_SHOTS; i++) if (g->shot[i].on && g->shot[i].owner == who) n++;
    return n >= fk_rules.shots;
}
static bool fk_act(FkFight *g, FkFighter *f, uint8_t in, int may, int from) {
    const FkChar *c = fk_char(f); const bool air = f->y < 0;
    for (int i = 0; i < c->nmove; i++) {
        const FkMove *m = &c->move[i]; bool ok = (may & m->kind) != 0 && !m->after[0];
        if (from >= 0) for (int k = 0; k < 3; k++) if (m->after[k] == from + 1 && fk_rules.chains) ok = true;
        if (!ok || (m->stance == FK_S_AIR) != air || f->meter < m->cost || i == from || !fk_called(f, m, in) || fk_spent(g, f, m)) continue;
        fk_start_move(g, f, i); return true;
    }
    if ((may & FK_DASHES) && !fk_rules.guard_button && f->press[2] <= fk_rules.buffer && !(in & (FK_A | FK_RB))) {
        const int w = fk_way(f, in);
        if (!air) { fk_dash(g, f, w == FK_AWAY ? FK_AWAY : FK_TOWARD); return true; }
        if (f->dashes < fk_rules.air_dashes) { fk_dash(g, f, w ? w : FK_TOWARD); return true; }
    }
    if ((may & FK_DASHES) && fk_rules.guard_button && !air && f->trailage[0] == 0 && f->trail[0] == f->trail[1] && f->trailage[1] < 14 && (f->trail[0] == FK_TOWARD || f->trail[0] == FK_AWAY)) { fk_dash(g, f, f->trail[0]); return true; }
    if ((may & FK_JUMP) && (in & FK_UP)) {
        if (!air) { fk_jump(f); return true; }
        if (f->trailage[0] == 0 && f->jumps < fk_rules.air_jumps) { f->jumps++; f->jdir = f->sideage <= fk_rules.buffer ? f->side : 0; fk_leave_ground(g, f); return true; }
    }
    return false;
}
#define FK_ALL (FK_LIGHT | FK_HEAVY | FK_SPECIAL | FK_SUPER | FK_JUMP | FK_DASHES)

/* ---- one fighter, one step ---- */
static void fk_shoot(FkFight *g, int who, int kind) {
    FkFighter *f = &g->f[who]; const FkShotKind *k = &fk_char(f)->shot[kind];
    for (int i = 0; i < FK_SHOTS; i++) if (!g->shot[i].on) { g->shot[i] = (FkShot){ f->x + f->face * k->x * FK_ONE, f->y + k->y * FK_ONE, (int16_t)(f->face * k->vx), k->vy, 1, (uint8_t)who, (uint8_t)kind, 0, k->hits, 0, f->face }; return; }
}
static void fk_think(FkFight *g, int who, uint8_t in) {
    FkFighter *f = &g->f[who], *o = &g->f[!who]; const FkChar *c = fk_char(f); const bool play = g->phase == FK_FIGHT; if (!play) in = 0;
    if (f->t < 255) f->t++;
    const int away = f->x < o->x ? FK_LEFT : FK_RIGHT;
    switch (f->state) {
    case FK_LANDING: if (f->t < f->stun) break; fk_free(f);      /* fall through */
    case FK_STAND: case FK_WALK: case FK_BACK: case FK_CROUCH: {
        f->face = f->x <= o->x ? 1 : -1; if (f->x == o->x) f->face = who ? -1 : 1;
        f->jumps = f->dashes = 0;
        if (!play) { f->vx = 0; if (f->state != FK_STAND) fk_set(f, FK_STAND, 0); break; }
        if (fk_act(g, f, in, FK_ALL, -1)) break;
        const int w = fk_way(f, in), want = w == FK_DOWNWARD ? FK_CROUCH : fk_rules.guard_button && (in & FK_LB) ? FK_STAND : w == FK_TOWARD ? FK_WALK : w == FK_AWAY ? FK_BACK : FK_STAND;
        if (want != f->state) fk_set(f, want, 0);
        f->vx = (int16_t)(want == FK_WALK ? f->face * c->walk : want == FK_BACK ? -f->face * c->back : 0); break; }
    case FK_JUMPING:
        if (in & (FK_LEFT | FK_RIGHT)) f->jdir = in & (FK_LEFT | FK_RIGHT);
        if (f->t >= 4) fk_leave_ground(g, f);
        break;
    case FK_AIR: {
        if (f->t > 3 && fk_act(g, f, in, FK_ALL, -1)) break;
        if (!f->jdir && f->t <= fk_rules.buffer && (in & (FK_LEFT | FK_RIGHT))) { f->jdir = in & (FK_LEFT | FK_RIGHT); f->vx = (int16_t)(f->jdir == FK_RIGHT ? c->jumpx : -c->jumpx); }      /* the thumb came a little late */
        const int push = in & FK_RIGHT ? fk_rules.steer : in & FK_LEFT ? -fk_rules.steer : 0; if (push) f->vx = (int16_t)fk_clamp(f->vx + push, -c->jumpx, c->jumpx);
        break; }
    case FK_DASH:
        if (f->t <= 4 ? fk_act(g, f, in, FK_SUPER | FK_LIGHT, -1) : fk_act(g, f, in, FK_ALL & ~FK_DASHES, -1)) break;      /* LB first, then A or RB: still a throw or a super */
        if (f->t >= fk_rules.dash_time) { if (!(in & FK_LB) || f->t > 60) { f->vx /= 2; fk_free(f); } }      /* held: goes on running */
        break;
    case FK_BACKDASH: f->vx = (int16_t)(f->vx * 15 / 16); if (f->t >= fk_rules.dash_time + 4) fk_free(f); break;
    case FK_AIRDASH: if (f->t > 5 && fk_act(g, f, in, FK_ALL & ~FK_DASHES, -1)) break; if (f->t >= fk_rules.dash_time) { f->vx = (int16_t)(f->vx * 3 / 4); f->vy /= 3; fk_set(f, FK_AIR, 0); f->jdir = 1; } break;
    case FK_ATTACK: {
        const FkMove *m = &c->move[f->move]; if (m->miss[0] && f->t == m->miss[0] && f->contact != FK_HAS_HIT) f->t = m->miss[1];
        int may = m->cancel[f->contact]; const bool past = f->t >= m->startup + m->active || f->contact;
        if (play && (may || past) && f->t > 1 && fk_act(g, f, in, may, past ? f->move : -1)) break;
        for (int i = 0; i < m->ncue; i++) if (m->cue[i].step == f->t) { const FkCue *q = &m->cue[i];
            if (q->what == FK_E_SPEED) { f->vx = (int16_t)(f->face * q->a); f->vy = q->b; if (q->b < 0 && f->y >= 0) f->y = -1; }
            else if (q->what == FK_E_SHOT) { fk_shoot(g, who, q->n); fk_tell(g, FK_EV_SHOTS, who, q->n, 0, f->x >> 8, f->y >> 8); }
            else if (q->what == FK_E_SOUND) fk_tell(g, FK_EV_SOUND, who, q->n, 0, f->x >> 8, f->y >> 8);
            else if (q->what == FK_E_EFFECT) fk_tell(g, FK_EV_EFFECT, who, q->n, 0, (f->x >> 8) + f->face * q->a, (f->y >> 8) + q->b);
            else { g->freeze = q->n; g->freezer = (uint8_t)who; fk_tell(g, FK_EV_FREEZE, who, q->n, 0, f->x >> 8, f->y >> 8); } }
        if (f->y >= 0 && m->ncue == 0) f->vx = 0; else if (f->y >= 0) f->vx = (int16_t)(f->vx * 7 / 8);
        if (f->t >= m->total) { if (f->y >= 0) f->vx = 0; const bool low = m->dir == FK_DOWNWARD && f->y >= 0 && (in & FK_DOWN); fk_free(f); if (low) { fk_set(f, FK_CROUCH, 0); f->t = 20; } }
        break; }
    case FK_GUARD: case FK_GUARDLOW: case FK_GUARDAIR:
        f->vx = (int16_t)(f->vx * 7 / 8); if (f->state != FK_GUARDAIR) { if (in & FK_DOWN) f->state = FK_GUARDLOW; else if (in & (fk_rules.guard_button ? FK_LB : away)) f->state = FK_GUARD; }
        if (f->press[2] == 0 && !fk_rules.guard_button && f->y >= 0 && f->t > 2) { o->vx = (int16_t)(o->x < f->x ? -900 : 900); f->press[2] = 255; }      /* LB while guarding: pushes the other away */
        if (f->t >= f->stun) { if (f->state == FK_GUARDLOW) { fk_set(f, FK_CROUCH, 0); f->t = 20; } else fk_free(f); }
        break;
    case FK_HURT: case FK_HURTLOW: case FK_STAGGERED: case FK_CRUMPLING:
        f->vx = (int16_t)(f->vx * 7 / 8);
        if (f->t >= f->stun) { if (f->state == FK_CRUMPLING) { fk_set(f, FK_LYING, 24); f->hard = 1; } else { f->combo = 0; f->bounced = 0; fk_free(f); } }
        break;
    case FK_FLYING: break;      /* ends on the floor, see fk_travel */
    case FK_LYING: f->vx = (int16_t)(f->vx * 3 / 4); if (f->t == 2) { f->combo = 0; f->bounced = 0; } if (f->hp <= 0) break; if (f->t >= f->stun || (f->t > 8 && (in & FK_LB))) fk_set(f, FK_RISING, 18); break;
    case FK_RISING: f->vx = 0; if (f->t >= f->stun) { f->hard = 0; f->safe = 6; fk_free(f); } break;
    case FK_HELD:
        f->vx = f->vy = 0; if (f->t <= 7 && f->press[0] <= 3) { fk_free(f); fk_free(o); f->vx = (int16_t)(-f->face * 700); o->vx = (int16_t)(-o->face * 700); fk_set(f, FK_GUARD, 12); fk_set(o, FK_GUARD, 12); fk_tell(g, FK_EV_ESCAPE, who, 0, 0, (f->x + o->x) >> 9, -40); break; }
        if (f->t >= f->stun || o->state != FK_ATTACK) fk_free(f);
        break;
    default: f->vx = (int16_t)(f->vx * 3 / 4); break;
    }
    if (f->safe) f->safe--;
}
static void fk_travel(FkFight *g, int who) {
    FkFighter *f = &g->f[who]; const FkMove *m = fk_move(f); const bool hover = f->state == FK_AIRDASH || (m && m->hover[1] && f->t >= m->hover[0] && f->t <= m->hover[1]);
    const bool hang = f->state == FK_FLYING && (f->stun & FK_FLOAT); if (hang && f->t > 24) f->stun &= (uint8_t)~FK_FLOAT;
    f->x += f->vx; const bool air = f->y < 0 || f->vy < 0;
    if (air) {
        if (hang) { f->vx = (int16_t)(f->vx * 4 / 5); f->vy = (int16_t)(f->vy * 4 / 5); } else if (!hover && f->state != FK_HELD) { int gr = fk_rules.gravity; if (f->state == FK_FLYING) gr = gr * (100 + f->combo * fk_rules.combo_weight) / 100; f->vy = (int16_t)fk_clamp(f->vy + gr, -3000, 2200); const int glide = fk_char(f)->glide;
            if (glide && f->vy > glide && (f->wasin & FK_UP) && (f->state == FK_AIR || (m && m->stance == FK_S_AIR && (m->kind & (FK_LIGHT | FK_HEAVY))))) f->vy = (int16_t)(f->vy - (f->vy - glide + 2) / 3); }      /* UP held: he sinks slowly */
        f->y += f->vy;
        if (f->y >= 0) {
            f->y = 0; const int fast = f->vy; f->vy = 0; fk_tell(g, FK_EV_LAND, who, f->state, fast / 200, f->x >> 8, 0);
            if (f->state == FK_FLYING) {
                if ((f->stun & FK_FLOOR) && !(f->bounced & FK_FLOOR)) { f->bounced |= FK_FLOOR; f->vy = -1100; f->y = -1; f->stun &= (uint8_t)~FK_FLOOR; }
                else { fk_set(f, FK_LYING, f->hard ? 34 : 24); fk_tell(g, FK_EV_DOWN, who, 0, 0, f->x >> 8, 0); }
            } else if (f->state == FK_ATTACK && m->stance == FK_S_AIR) { f->vx = 0; fk_set(f, FK_LANDING, m->land); }
            else if (f->state != FK_ATTACK) { f->vx = 0; if (f->state == FK_GUARDAIR) fk_set(f, FK_GUARD, 6); else if (!fk_is_stunned(f) || f->state == FK_HURT) fk_set(f, FK_LANDING, 3); }
        }
    }
    const int edge = (fk_rules.half - 8) * FK_ONE;
    if (f->x < -edge || f->x > edge) {
        const int side = f->x < 0 ? -1 : 1; f->x = side * edge;
        if (f->state == FK_FLYING && (f->stun & FK_WALL) && !(f->bounced & FK_WALL)) { f->bounced |= FK_WALL; f->stun &= (uint8_t)~FK_WALL; f->vx = (int16_t)(-side * 420); f->vy = -950; fk_tell(g, FK_EV_WALL, who, 0, 0, f->x >> 8, f->y >> 8); }
        else if (f->state >= FK_GUARD && f->state <= FK_STAGGERED && f->vx * side > 60 && !g->f[!who].stop) { g->f[!who].x -= f->vx; }      /* nobody can be pushed through the wall: the attacker slides back */
    }
}
static int fk_height(const FkFighter *f) {      /* how high the body is that others push against; in the air the legs are drawn up */
    const FkChar *c = fk_char(f); return f->state == FK_LYING ? c->low / 2 : fk_is_low(f) || f->state == FK_FLYING ? c->low : fk_in_air(f) ? c->tall * 3 / 4 : c->tall;
}
static int fk_far(void) { return fk_rules.apart * 100 / fk_rules.smallest; }      /* the farthest two can be from each other, in pixels of the stage: `apart` is meant in the picture when the camera is as far back as it goes */
static void fk_apart(FkFight *g) {      /* bodies do not stand in one another, and both stay in the picture */
    FkFighter *a = &g->f[0], *b = &g->f[1]; const FkChar *ca = fk_char(a), *cb = fk_char(b); const int edge = (fk_rules.half - 8) * FK_ONE;
    const int ha = fk_height(a), hb = fk_height(b), need = (ca->width + cb->width) * FK_ONE / 2, d = b->x - a->x;
    const bool lie = a->state == FK_HELD || b->state == FK_HELD || fk_pinned(a) || fk_pinned(b);
    if (!lie && fk_abs(d) < need && (a->y >> 8) > (b->y >> 8) - hb && (b->y >> 8) > (a->y >> 8) - ha) {
        const int s = d > 0 || (d == 0 && a->face > 0) ? 1 : -1; int by = (need - fk_abs(d)) / 2; if (by > 5 * FK_ONE / 2) by = 5 * FK_ONE / 2;
        a->x -= s * by; b->x += s * by;
        for (int i = 0; i < 2; i++) { FkFighter *f = &g->f[i], *o = &g->f[!i]; const int over = f->x > edge ? f->x - edge : f->x < -edge ? f->x + edge : 0; f->x -= over; o->x -= over; }
    }
    const int far = fk_far() * FK_ONE;
    { const int s = b->x > a->x ? 1 : -1, near = fk_abs(b->x - a->x) - far + 16 * FK_ONE;      /* the last 16 pixels get slower and slower: nobody runs into a wall that is not there */
      if (near > 0) for (int i = 0; i < 2; i++) { FkFighter *f = &g->f[i]; const int away = i ? s : -s; if (f->vx * away > 0 && !fk_is_stunned(f)) f->x -= f->vx * fk_clamp(near, 0, 16 * FK_ONE) / (16 * FK_ONE); } }
    const int e = b->x - a->x;
    if (fk_abs(e) > far) { const int s = e > 0 ? 1 : -1, over = fk_abs(e) - far; const bool am = a->vx * -s > 0, bm = b->vx * s > 0; if (am && !bm) a->x += s * over; else if (bm && !am) b->x -= s * over; else { a->x += s * over / 2; b->x -= s * over / 2; } }
    for (int i = 0; i < 2; i++) g->f[i].x = fk_clamp(g->f[i].x, -edge, edge);
}

/* ---- blows ---- */
static bool fk_open(const FkFight *g, const FkFighter *f) {      /* can this fighter be hit at all? */
    const FkMove *m = fk_move(f); if (f->safe || g->phase != FK_FIGHT) return false;
    if (m && m->safe[1] && f->t >= m->safe[0] && f->t <= m->safe[1]) return false;
    if (f->state == FK_BACKDASH && f->t < 6) return false;
    return !(f->state == FK_LYING || f->state == FK_RISING || (f->state == FK_FLYING && f->hard));
}
static bool fk_guards(const FkFighter *f, const FkHit *h, int from) {      /* from: x where the blow comes from */
    if (h->hold) return false;
    const bool stun = f->state >= FK_GUARD && f->state <= FK_GUARDAIR; if (!stun && !(f->state <= FK_CROUCH || f->state == FK_AIR)) return false;
    const int away = f->x < from || (f->x == from && f->face > 0) ? FK_LEFT : FK_RIGHT; const bool high = fk_rules.guard_button ? (f->wasin & FK_LB) != 0 : (f->wasin & away) != 0;
    if (fk_in_air(f)) return fk_rules.air_guard && (h->guard & FK_G_AIR) && (high || f->state == FK_GUARDAIR);
    if (f->wasin & FK_DOWN) return (h->guard & FK_G_CROUCH) && (!fk_rules.guard_button || high);
    if (stun && !(f->wasin & 15)) return h->guard & (f->state == FK_GUARDLOW ? FK_G_CROUCH : FK_G_STAND);      /* lets go for a moment: keeps the guard it has */
    return high && (h->guard & FK_G_STAND);
}
static bool fk_catches(const FkFighter *v, const FkHit *h, bool super) { const FkMove *m = fk_move(v); return m && m->hatch[2] && v->t >= m->hatch[0] && v->t <= m->hatch[1] && !h->hold && !super; }
static bool fk_land_hit(FkFight *g, int who, const FkHit *h, int mv, int face, int x, int y, int from) {      /* who has hit; true: the blow was caught */
    FkFighter *a = &g->f[who], *v = &g->f[!who]; const FkChar *cv = fk_char(v); const FkMove *vm = fk_move(v);
    if (fk_catches(v, h, fk_char(a)->move[mv].kind & FK_SUPER)) {      /* he waited for it: his move goes on with the answer, and the other hangs in his own blow for a moment */
        v->t = vm->hatch[2]; v->done = 0; v->contact = FK_MISSED; v->face = (int8_t)(from >= v->x ? 1 : -1); v->stop = 8; a->stop = fk_abs(a->x - v->x) < 90 * FK_ONE ? 18 : 0; v->meter = (int16_t)fk_clamp(v->meter + 12, 0, 300); fk_tell(g, FK_EV_CATCH, !who, 0, h->strength, x, y); return true; }
    if (fk_guards(v, h, from)) {
        const bool air = v->y < 0, low = !air && (v->wasin & FK_DOWN); fk_set(v, air ? FK_GUARDAIR : low ? FK_GUARDLOW : FK_GUARD, h->gstun); v->vx = (int16_t)(face * h->gpush); if (air) v->vy = -300;
        if (fk_char(a)->move[mv].kind & (FK_SPECIAL | FK_SUPER)) { const int chip = h->damage / 8; v->hp = (int16_t)(v->hp > chip ? v->hp - chip : v->hp > 0 ? 1 : 0); }
        v->stop = h->stop; a->meter = (int16_t)fk_clamp(a->meter + h->damage / 12, 0, 300); v->meter = (int16_t)fk_clamp(v->meter + h->damage / 16, 0, 300);
        fk_tell(g, FK_EV_GUARD, who, 0, h->strength, x, y); if (fk_char(a)->on_hit) fk_char(a)->on_hit(g, who, mv, true);
        return false;
    }
    const bool armour = vm && vm->armour[1] && v->t >= vm->armour[0] && v->t <= vm->armour[1] && !h->hold && !(fk_char(a)->move[mv].kind & FK_SUPER);
    const bool counter = vm && v->contact == FK_MISSED && v->t < vm->startup + vm->active && !armour;
    if (!fk_is_stunned(v)) { v->combo = v->blows = v->lifts = 0; v->bounced = 0; v->scale = 100; v->used[0] = v->used[1] = 0; a->dealt = 0; v->red = v->hp; }
    const int bit = mv & 31, word = mv >> 5 & 1; const bool again = v->used[word] >> bit & 1; v->used[word] |= 1u << bit;
    if (v->combo < 255) v->combo++;
    if (v->combo > 2) v->scale = (uint8_t)fk_clamp(v->scale - (again ? 14 : 7), fk_rules.floor_damage, 100);
    int dmg = h->damage * v->scale / 100; if (counter) dmg = dmg * 5 / 4; if (armour) dmg = dmg / 2; if (dmg < 1) dmg = 1;
    v->hp = (int16_t)(v->hp - dmg); a->dealt = (int16_t)(a->dealt + dmg); if (g->train && v->hp < 1) v->hp = 1;
    a->meter = (int16_t)fk_clamp(a->meter + (fk_char(a)->move[mv].cost ? 0 : 3 + h->damage / 8), 0, 300); v->meter = (int16_t)fk_clamp(v->meter + h->damage / 12, 0, 300);
    v->stop = (uint8_t)(h->stop + (counter ? 4 : 0)); fk_tell(g, FK_EV_HIT, who, counter, h->strength, x, y);
    if (armour && v->hp > 0) return false;
    v->face = (int8_t)-face;
    if (h->hold && !fk_in_air(v)) { fk_set(v, FK_HELD, h->hold); v->vx = v->vy = 0; v->press[0] = 255; v->x = a->x + face * (fk_char(a)->width + cv->width) * FK_ONE / 2; return false; }
    const bool air = fk_in_air(v); const FkReact *r = &h->on[air || v->state == FK_FLYING || v->state == FK_CRUMPLING ? FK_ON_AIR : counter ? FK_ON_COUNTER : fk_is_low(v) ? FK_ON_CROUCH : FK_ON_STAND];
    int what = r->what, vy = r->vy, vx = r->vx, bounce = r->bounce;
    const bool super = fk_char(a)->move[mv].kind & FK_SUPER, first = !super || a->contact != FK_HAS_HIT; if (first) { v->blows = (uint8_t)(v->blows + (super ? 4 : 1)); if (what == FK_LAUNCH) v->lifts++; }
    if (first && (v->blows > fk_rules.combo_blows || v->lifts > fk_rules.combo_lifts)) { what = FK_KNOCK; if (vy > -700) vy = -700; if (vx < 700) vx = 700; bounce = 0; }      /* enough: every combo ends */
    if (v->hp <= 0) { what = FK_KNOCK; if (vy > -900) vy = -900; if (vx < 500) vx = 500; }
    if (v->hp <= 0 && r->what == FK_PIN) { what = FK_PIN; vx = r->vx; vy = r->vy; }      /* a storm goes on to its end */
    if (air && what < FK_LAUNCH) { what = FK_LAUNCH; if (vy > -500) vy = -500; }
    if (what == FK_PIN) { fk_set(v, FK_FLYING, FK_FLOAT); v->hard = 0; v->vx = (int16_t)fk_clamp((a->x + face * vx - v->x) / 5, -6000, 6000); v->vy = (int16_t)(fk_clamp((a->y + vy - v->y) / 5, -6000, 6000)); if (v->y >= 0) v->y = -1; }
    else if (what >= FK_LAUNCH) {
        if (again && v->combo > 3 && !(fk_char(a)->move[mv].kind & FK_SUPER)) vy = vy * 2 / 3;      /* the same move does not lift twice as well */
        vy = vy * 100 / cv->weight; fk_set(v, FK_FLYING, bounce); v->vx = (int16_t)(face * vx); v->vy = (int16_t)vy; if (v->y >= 0) v->y = -1; v->hard = what == FK_KNOCK;
    } else {
        int stun = r->stun - v->combo / 3; if (stun < 6) stun = 6;
        fk_set(v, what == FK_STAGGER ? FK_STAGGERED : what == FK_CRUMPLE ? FK_CRUMPLING : fk_is_low(v) ? FK_HURTLOW : FK_HURT, stun); v->vx = (int16_t)(face * vx); v->vy = 0;
    }
    if (fk_char(a)->on_hit) fk_char(a)->on_hit(g, who, mv, false);
    return false;
}
static bool fk_strikes(const FkFight *g, int who, const FkHit *h, int32_t x, int32_t y, int face, int *hx, int *hy) {      /* does this box touch the other one? */
    const FkFighter *v = &g->f[!who]; if (!fk_open(g, v)) return false;
    const FkArea a = fk_area(x, y, face, h->box);
    if (h->hold) { if (fk_in_air(v) || fk_is_stunned(v) || (v->state >= FK_GUARD && v->state <= FK_GUARDAIR) || v->state == FK_JUMPING) return false; }
    if (v->state == FK_HELD) { *hx = v->x >> 8; *hy = (v->y >> 8) - 34; return true; }      /* what follows a throw cannot miss */
    const FkPic *p = &fk_char(v)->pic[fk_picture(g, v)];
    for (int i = 0; i < p->nhurt; i++) if (fk_touch(a, fk_area(v->x, v->y, v->face, p->hurt[i]), hx, hy)) return true;
    return false;
}
static void fk_blows(FkFight *g) {
    struct { const FkHit *h; int n, x, y, pri; } b[2] = { { 0 }, { 0 } };
    for (int w = 0; w < 2; w++) {      /* first look on both sides, then act: neither has the first word */
        FkFighter *f = &g->f[w]; const FkMove *m = fk_move(f); if (!m || f->stop) continue;
        for (int i = 0; i < m->nhit && !b[w].h; i++) { const FkHit *h = &m->hit[i]; if (h->every && f->t > h->from && (f->t - h->from) % h->every == 0) f->done &= (uint8_t)~(1 << i); if (!(f->done >> i & 1) && f->t >= m->hit[i].from && f->t <= m->hit[i].to && fk_strikes(g, w, &m->hit[i], f->x, f->y, f->face, &b[w].x, &b[w].y)) { b[w].h = &m->hit[i]; b[w].n = i; b[w].pri = m->priority; } }
    }
    if (b[0].h && b[1].h && b[0].pri != b[1].pri) b[b[0].pri > b[1].pri].h = 0;
    if (b[0].h && b[1].h && (b[0].h->hold || b[1].h->hold)) { if (b[0].h->hold) b[0].h = 0; else b[1].h = 0; }
    const int mv[2] = { g->f[0].move, g->f[1].move }, face[2] = { g->f[0].face, g->f[1].face }, fx[2] = { g->f[0].x, g->f[1].x };
    for (int w = 0; w < 2; w++) if (b[w].h) {
        FkFighter *f = &g->f[w]; f->done |= (uint8_t)(1 << b[w].n); const bool got = fk_land_hit(g, w, b[w].h, mv[w], face[w], b[w].x, b[w].y, fx[w]);
        const FkFighter *v = &g->f[!w]; if (got) continue;
        if (f->state == FK_ATTACK) f->contact = v->state >= FK_GUARD && v->state <= FK_GUARDAIR ? FK_WAS_GUARDED : FK_HAS_HIT;
        if (f->stop < b[w].h->stop) f->stop = b[w].h->stop;
    }
}
static void fk_shots(FkFight *g) {
    for (int i = 0; i < FK_SHOTS; i++) {
        FkShot *s = &g->shot[i]; if (!s->on) continue; const FkShotKind *k = &fk_char(&g->f[s->owner])->shot[s->kind];
        if (k->tied && g->f[s->owner].state != FK_ATTACK) { s->on = 0; continue; }
        if (s->stop) { s->stop--; continue; }
        if (k->tied && !s->left) {      /* it has caught him: it comes home with him, and then what follows may begin */
            FkFighter *a = &g->f[s->owner], *v = &g->f[!s->owner]; const bool has = fk_is_stunned(v); if (has) { s->x = v->x; s->y = v->y - 38 * FK_ONE; }
            if (!has || fk_abs(v->x - a->x) < 46 * FK_ONE || ++s->t >= k->life) { s->on = 0; if (has) a->contact = FK_HAS_HIT; } continue; }
        if (k->turn && s->t >= k->turn && s->t < k->turn + 20) { s->vx = (int16_t)(s->vx - s->face * k->vx / 10); if (s->t == k->turn + 10 && !k->tied) s->left = 1; }      /* it turns round; one hit on the way out, one on the way back */
        s->x += s->vx; s->vy = (int16_t)(s->vy + k->gravity); s->y += s->vy; s->t++; const bool home = k->turn && s->t > k->turn + 12;
        if (s->t >= k->life || (home && (g->f[s->owner].x - s->x) * s->face > -(k->tied ? 34 : 10) * FK_ONE) || fk_abs(s->x) > (fk_rules.half + 20) * FK_ONE || (k->gravity && s->y > 0)) { s->on = 0; fk_tell(g, FK_EV_SHOTS, s->owner, s->kind, 1, s->x >> 8, s->y >> 8); continue; }
        for (int j = 0; j < i; j++) { FkShot *o = &g->shot[j]; int x, y; if (o->on && o->owner != s->owner && s->left && o->left && fk_touch(fk_area(s->x, s->y, s->face, k->hit.box), fk_area(o->x, o->y, o->face, fk_char(&g->f[o->owner])->shot[o->kind].hit.box), &x, &y)) { const bool st = k->tied, ot = fk_char(&g->f[o->owner])->shot[o->kind].tied; if (!st && !--s->left) s->on = 0; if (!ot && !--o->left) o->on = 0;      /* what is tied strikes other shots away */
            s->stop = o->stop = 6; fk_tell(g, FK_EV_GUARD, s->owner, 0, 1, x, y); } }
        if ((k->turn && !home && s->left < k->hits) || !s->left || (k->tied && s->t > k->turn + 4)) continue;
        int x, y; if (!s->on || !fk_strikes(g, s->owner, &k->hit, s->x, s->y, s->face, &x, &y)) continue;
        int mv = 0; const FkChar *c = fk_char(&g->f[s->owner]);      /* counts as the move that sent it */
        for (int m = 0; m < c->nmove; m++) for (int q = 0; q < c->move[m].ncue; q++) if (c->move[m].cue[q].what == FK_E_SHOT && c->move[m].cue[q].n == s->kind) mv = m;
        fk_land_hit(g, s->owner, &k->hit, mv, s->face, x, y, s->x); s->stop = k->hit.stop; if (!--s->left && !k->tied) s->on = 0;
    }
}

/* ---- the fight as a whole ---- */
static void fk_place(FkFight *g) {      /* both on their marks for a round */
    for (int w = 0; w < 2; w++) {
        FkFighter *f = &g->f[w]; const uint8_t who = f->who, wins = f->wins; const int16_t meter = f->meter; memset(f, 0, sizeof *f); f->who = who; f->wins = wins; f->meter = meter;
        f->x = (w ? 34 : -34) * FK_ONE; f->face = w ? -1 : 1; f->hp = f->red = (int16_t)fk_char(f)->health; f->scale = 100; f->sideage = 255; memset(f->press, 255, 4); memset(f->trailage, 255, 4);
    }
    memset(g->shot, 0, sizeof g->shot); g->phase = FK_INTRO; g->t = 0; g->freeze = 0; g->clock = (uint16_t)(fk_rules.seconds * 60); fk_tell(g, FK_EV_ROUND, 0, g->round, 0, 0, 0);
}
static void fk_begin(FkFight *g, int left, int right, bool train, uint32_t seed) { memset(g, 0, sizeof *g); g->f[0].who = (uint8_t)left; g->f[1].who = (uint8_t)right; g->train = train; g->rng = seed | 1; g->round = 1; fk_place(g); if (train) { g->phase = FK_FIGHT; } }
static void fk_step(FkFight *g, uint8_t in0, uint8_t in1) {
    g->nev = 0; const uint8_t in[2] = { in0, in1 }; for (int w = 0; w < 2; w++) fk_remember(&g->f[w], in[w], g->freeze || g->f[w].stop);
    if (g->freeze) {      /* the world stands still while a super begins: only presses are remembered */
        g->freeze--; return; }
    g->t++;
    for (int w = 0; w < 2; w++) if (!g->f[w].stop) { fk_think(g, w, in[w]); if (fk_char(&g->f[w])->on_step) fk_char(&g->f[w])->on_step(g, w); }
    for (int w = 0; w < 2; w++) if (!g->f[w].stop) fk_travel(g, w);
    fk_apart(g);
    const bool s0 = g->f[0].stop, s1 = g->f[1].stop; fk_blows(g); fk_shots(g); if (s0) g->f[0].stop--; if (s1) g->f[1].stop--;
    if (g->train) {      /* practice: health comes back when nothing happens */
        for (int w = 0; w < 2; w++) { FkFighter *f = &g->f[w]; if (!fk_is_stunned(f) && !fk_is_stunned(&g->f[!w])) f->hp = (int16_t)fk_char(f)->health; f->meter = 300; } return; }
    if (g->phase == FK_INTRO) { if (g->t >= 100) { g->phase = FK_FIGHT; g->t = 0; } return; }
    if (g->phase == FK_FIGHT) {
        if (g->clock) g->clock--;
        const int a = g->f[0].hp, b = g->f[1].hp; if (a > 0 && b > 0 && g->clock) return;
        for (int w = 0; w < 2; w++) { const FkMove *m = fk_move(&g->f[w]); if (g->f[!w].hp <= 0 && g->f[w].hp > 0 && m && m->kind == FK_SUPER && g->f[w].contact == FK_HAS_HIT && g->f[w].t < m->hit[m->nhit - 1].to && g->f[!w].state == FK_FLYING) return; }      /* a super that has begun may finish */
        g->phase = FK_KO; g->t = 0; const int pa = a * 1000 / fk_char(&g->f[0])->health, pb = b * 1000 / fk_char(&g->f[1])->health; g->winner = (uint8_t)(pa == pb ? 2 : pa > pb ? 0 : 1); if (a <= 0 && b <= 0) g->winner = 2;
        for (int w = 0; w < 2; w++) if (g->winner == w || g->winner == 2) g->f[w].wins++;
        fk_tell(g, FK_EV_KO, g->winner, a > 0 && b > 0, 0, 0, 0); return;
    }
    if (g->phase == FK_KO) {
        if (g->winner < 2 && g->t > 45 && g->t < 140) { FkFighter *f = &g->f[g->winner]; const int d = g->f[!g->winner].x - f->x;      /* the winner walks up to the other one, so that both are seen */
            if ((f->state == FK_STAND || f->state == FK_WALK || f->state == FK_CROUCH) && f->y >= 0 && fk_abs(d) > 50 * FK_ONE) { f->face = d > 0 ? 1 : -1; if (f->state != FK_WALK) fk_set(f, FK_WALK, 0); f->x += f->face * fk_char(f)->walk; if (g->t > 70) return; } }
        for (int w = 0; w < 2; w++) if (g->t > 70 && g->f[w].state < FK_WON && g->f[w].y >= 0 && g->f[w].hp > 0 && g->f[w].state != FK_ATTACK) fk_set(&g->f[w], g->winner == w ? FK_WON : FK_LOST, 0);
        if (g->t < 190) return;
        const int need = fk_rules.rounds; if (g->f[0].wins >= need || g->f[1].wins >= need) { g->phase = FK_OVER; if (g->f[0].wins == g->f[1].wins) g->winner = 2; g->t = 0; } else { g->round++; fk_place(g); }
    }
}
