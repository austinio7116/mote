/* The computer opponent. It knows no character: it reads the moves (reach, speed, what can follow) from the data and presses buttons like a player.
 * It lives outside the fight, so a fight can still be repeated from its buttons. */
#define FK_PLAN 24
typedef struct {      /* level 0 easy, 1 middle, 2 hard */
    uint32_t rng; uint8_t level, plan[FK_PLAN], n, at, guard, low, wait, bold, idle, from, answer; int8_t walk; uint8_t last[4];
    uint8_t look, cand, start, tried, seen, combo, trial[FK_PLAN], trialn, trialt, best[FK_PLAN], bestn; int16_t score, hp; FkFight sim;      /* it tries follow-ups out in a copy of the fight, a few steps at a time */
} FkMind;
static int fk_roll(FkMind *m, int n) { m->rng ^= m->rng << 13; m->rng ^= m->rng >> 17; m->rng ^= m->rng << 5; return (int)((m->rng >> 8) % (uint32_t)n); }
static uint8_t fk_dirkey(const FkFighter *f, int dir) { return dir == FK_TOWARD ? (f->face > 0 ? FK_RIGHT : FK_LEFT) : dir == FK_AWAY ? (f->face > 0 ? FK_LEFT : FK_RIGHT) : dir == FK_DOWNWARD ? FK_DOWN : dir == FK_UPWARD ? FK_UP : 0; }
static void fk_press(FkMind *m, uint8_t keys, int steps) { while (steps-- > 0 && m->n < FK_PLAN) m->plan[m->n++] = keys; }
static void fk_ask(FkMind *m, const FkFighter *f, const FkMove *v) {      /* the presses that call a move */
    m->n = m->at = 0; for (int i = 0; i < 3 && v->motion[i]; i++) fk_press(m, fk_dirkey(f, v->motion[i]), 3);
    fk_press(m, (uint8_t)(fk_dirkey(f, v->motion[0] ? 0 : v->dir) | v->buttons), 2); fk_press(m, 0, 1);
}
static int fk_reach(const FkChar *c) { int far = 0; for (int i = 0; i < c->nmove; i++) { const FkMove *m = &c->move[i]; if (m->nhit && m->stance != FK_S_AIR && (m->kind & (FK_LIGHT | FK_HEAVY)) && !m->after[0]) far = m->hit[0].box.x + m->hit[0].box.w > far ? m->hit[0].box.x + m->hit[0].box.w : far; } return far; }      /* how far his plain blows go */
static bool fk_would_hit(const FkFighter *f, const FkFighter *o, const FkMove *v) {      /* where will both be when the blow comes? */
    if (!v->nhit) { for (int i = 0; i < v->ncue; i++) if (v->cue[i].what == FK_E_SHOT) return fk_abs(o->x - f->x) > 50 * FK_ONE && !fk_in_air(o); return false; }
    int go = 0; for (int i = 0; i < v->ncue; i++) if (v->cue[i].what == FK_E_SPEED && v->cue[i].step <= v->startup + 2) go += v->cue[i].a * 6;
    const FkHit *h = &v->hit[0]; const int t = h->from; int32_t x = f->x + (f->y < 0 ? f->vx * t : 0) + f->face * go, y = f->y < 0 ? f->y + f->vy * t + fk_rules.gravity * t * t / 2 : 0, ox = o->x + o->vx * t * (o->state == FK_FLYING ? 1 : 0), oy = o->y < 0 ? o->y + o->vy * t + fk_rules.gravity * t * t / 2 : 0;
    if (y > 0) y = 0;
    if (oy > 0) oy = 0;
    if (h->hold && (fk_in_air(o) || fk_is_stunned(o) || o->state == FK_GUARD || o->state == FK_GUARDLOW)) return false;
    const FkChar *c = fk_char(o); const int tall = fk_is_low(o) ? c->low : c->tall; int a, b; const FkBox body = { (int8_t)(-c->width / 2 - 2), (int8_t)-tall, (uint8_t)(c->width + 4), (uint8_t)tall };
    return fk_touch(fk_area(x, y, f->face, h->box), fk_area(ox, oy, o->face, body), &a, &b);
}
/* ---- what could follow a hit? Every move that may be called is tried in a copy of the fight against an opponent who guards at once; the best one that still catches him is played.
 * So strings, launches, jumps after them and bounces off the wall come from the data of a character, nobody has to write them down. ---- */
static bool fk_next_trial(FkMind *m, const FkFight *g, int who) {      /* the presses of the next candidate; false when there are no more */
    const FkFighter *f = &g->f[who], *o = &g->f[!who]; const FkChar *c = fk_char(f); const FkMove *v = fk_move(f); const bool air = f->y < 0; const int may = v ? v->cancel[f->contact] : FK_ALL, all = c->nmove * 3;
    while (m->cand < all) {
        const int q = (m->cand++ + m->start) % all, k = q / 3, way = q % 3; const FkMove *n = &c->move[k]; bool ok = (may & n->kind) && !n->after[0]; if (v) for (int j = 0; j < 3; j++) if (n->after[j] == f->move + 1 && fk_rules.chains) ok = true;
        if (n->hatch[2] || f->meter < n->cost || (n->nhit && n->hit[0].hold) || !n->nhit || (n->kind == FK_SUPER && o->combo < 3 && o->hp > 300) || fk_spent(g, f, n)) continue;
        if (way == 0 ? !ok || (n->stance == FK_S_AIR) != air || (v && k == f->move) : way == 1 ? n->stance != FK_S_AIR || !(may & FK_JUMP) || (air && f->jumps >= fk_rules.air_jumps) : air || v || n->stance == FK_S_AIR || !(n->kind & (FK_LIGHT | FK_HEAVY)) || n->after[0]) continue;
        m->n = m->at = 0; if (way == 1) { fk_press(m, fk_dirkey(f, FK_TOWARD), 1); fk_press(m, FK_UP, 5); fk_press(m, 0, 1 + fk_roll(m, 8)); } else if (way == 2) { fk_press(m, FK_LB, 1); fk_press(m, 0, 5 + fk_roll(m, 6)); }
        for (int i = 0; i < 3 && n->motion[i]; i++) fk_press(m, fk_dirkey(f, n->motion[i]), 3);
        fk_press(m, (uint8_t)(fk_dirkey(f, n->motion[0] ? 0 : n->dir) | n->buttons), 2); fk_press(m, 0, 1);
        memcpy(m->trial, m->plan, FK_PLAN); m->trialn = m->n; m->n = 0; m->trialt = 0; m->sim = *g; m->combo = o->combo; m->hp = o->hp; m->tried = (uint8_t)k; return true;
    }
    return false;
}
static bool fk_follow(FkMind *m, const FkFight *g, int who) {      /* true: it is busy with a combo */
    static const uint8_t WILL[3] = { 8, 48, 96 }; const FkFighter *f = &g->f[who], *o = &g->f[!who]; const FkMove *v = fk_move(f);
    const bool chance = !o->hard && o->hp > 0 && fk_is_stunned(o) && o->state != FK_HELD && o->combo && (v ? f->contact == FK_HAS_HIT && v->cancel[FK_HAS_HIT] : fk_is_free(f) || f->state == FK_LANDING);
    if (!chance) { m->look = 0; m->seen = 0; return false; }
    if (m->seen != o->combo) { m->seen = o->combo; m->look = fk_roll(m, 100) < WILL[m->level] ? 1 : 0; m->start = (uint8_t)fk_roll(m, fk_char(f)->nmove * 3); m->cand = 0; m->score = 0; m->bestn = 0; if (m->look) m->look = fk_next_trial(m, g, who) ? 1 : 0; }
    if (!m->look) return v != 0;
    for (int go = 0; go < 36 && m->look; go++) {
        FkFight *s = &m->sim; FkFighter *a = &s->f[who], *b = &s->f[!who]; const int away = b->x < a->x ? FK_LEFT : FK_RIGHT, in = m->trialt < m->trialn ? m->trial[m->trialt] : 0; const bool was = b->state == FK_FLYING, wall = b->bounced;
        fk_step(s, who ? (uint8_t)away : (uint8_t)in, who ? (uint8_t)in : (uint8_t)away); if (!s->freeze) m->trialt++; bool end = m->trialt > 58 || (b->state >= FK_GUARD && b->state <= FK_GUARDAIR) || !b->combo || b->state == FK_LYING;
        if (b->combo > m->combo) { end = true; const bool again = m->tried == m->last[0] || m->tried == m->last[1]; const int s1 = m->hp - b->hp + (b->state == FK_FLYING && !was && !b->hard ? 60 : 0) + (wall ? 0 : (b->stun & 3) && b->state == FK_FLYING ? 30 : 0) + fk_roll(m, 70) - (again ? 50 : 0) - (b->hard && b->combo < 5 ? 110 : 0) + (a->state == FK_ATTACK && (fk_move(a)->cancel[FK_HAS_HIT] & ~FK_SUPER) ? 70 : 0) + (v && fk_char(a)->move[m->tried].after[0] ? 80 : 0) + 120; if (s1 > m->score) { m->score = (int16_t)s1; m->bestn = m->trialn; memcpy(m->best, m->trial, FK_PLAN); m->last[2] = m->tried; } }
        if (end && !fk_next_trial(m, g, who)) m->look = 0;
    }
    if (!m->look || (f->stop <= 2 && m->bestn && v)) { m->look = 0; if (m->bestn) { m->n = m->bestn; m->at = 0; memcpy(m->plan, m->best, FK_PLAN); m->last[1] = m->last[0]; m->last[0] = m->last[2]; m->bestn = 0; } }
    return true;
}
static uint8_t fk_mind(FkMind *m, const FkFight *g, int who) {
    static const uint8_t SEE[3] = { 26, 15, 8 }, SURE[3] = { 13, 42, 88 }, PAUSE[3] = { 62, 26, 6 }, SPARE[3] = { 80, 40, 0 }, KEEP[3] = { 0, 0, 66 }; const int lv = m->level;
    const FkFighter *f = &g->f[who], *o = &g->f[!who]; const FkChar *c = fk_char(f); if (g->phase != FK_FIGHT) { m->n = 0; return 0; }
    const int d = fk_abs(o->x - f->x) >> 8, away = f->x < o->x ? FK_LEFT : FK_RIGHT, face = f->x < o->x ? 1 : -1;
    const FkMove *ov = fk_move(o);
    /* someone who strikes without a pause is guarded more often and thrown or struck when he is open; one who guards himself is not */
    if (o->state == FK_ATTACK) { if (!m->from || o->t < m->from) { const int b = m->bold + (m->idle == 100 ? 0 : m->idle < 3 ? 20 : -20); m->bold = (uint8_t)fk_clamp(b, 0, 255); } m->idle = 0; m->from = o->t ? o->t : 1; }
    else if (m->from = 0, o->state >= FK_GUARD && o->state <= FK_GUARDAIR) { if (o->t == 1) m->bold = (uint8_t)(m->bold > 60 ? m->bold - 60 : 0); m->idle = 99; } else if (fk_is_stunned(o)) m->idle = 100; else if (m->idle < 99) m->idle++;
    const int wary = lv == 1 ? m->bold * fk_clamp(84 + (o->hp - f->hp) / 3, 10, 180) / 255 : 0, sure = SURE[lv] + wary;
    if (wary && ov && !m->answer && o->t == ov->startup + ov->active + 1 && f->y >= 0 && (fk_is_free(f) || f->state == FK_GUARD || f->state == FK_GUARDLOW) && fk_roll(m, 100) < wary) {      /* his blow is over: what reaches him before he is ready again? */
        const int busy = fk_is_free(f) ? 0 : f->stun > f->t ? f->stun - f->t : 0, left = ov->total - o->t; int best = 0;
        for (int i = 0; i < c->nmove; i++) { const FkMove *n = &c->move[i]; if (n->after[0] || n->hatch[2] || !n->nhit || n->stance == FK_S_AIR || n->kind == FK_SUPER || busy + n->startup > left + 3 || !fk_would_hit(f, o, n)) continue; const int worth = (n->hit[0].hold ? 70 : n->hit[0].damage) + fk_roll(m, 40); if (worth > best) { best = worth; m->answer = (uint8_t)(i + 1); } }
        if (m->answer) m->guard = (uint8_t)busy; else if (fk_roll(m, 2)) { m->walk = -1; m->wait = 12; m->guard = 0; }      /* nothing: a step back, out of his reach */
    }
    if (m->answer && !m->guard) { fk_ask(m, f, &c->move[m->answer - 1]); m->answer = 0; m->wait = 10; if (fk_is_free(f) || f->state <= FK_GUARDLOW) return m->plan[m->at++]; m->n = 0; }
    if (wary && !m->guard && m->at >= m->n && !m->answer && g->t % 6 == 0 && f->y >= 0 && fk_is_free(f) && d < 66 && !fk_is_stunned(o) && fk_roll(m, 100) < wary) { m->guard = (uint8_t)(10 + fk_roll(m, 16)); m->low = (uint8_t)(fk_roll(m, 3) == 0); }      /* the next one is surely coming: back and guard */
    if (lv && m->guard && !m->low && f->y >= 0) {      /* on guard, and something comes that no guard stops: down under a shot, up from a grasp */
        for (int i = 0; i < FK_SHOTS; i++) { const FkShot *s = &g->shot[i]; if (s->on && s->owner != who && s->t == 3 && !fk_char(o)->shot[s->kind].hit.guard && fk_roll(m, 100) < sure) { m->low = 1; m->guard = 18; } }
        if (ov && ov->nhit && !ov->hit[0].guard && ov->startup > 14 && o->t == 12 && o->contact == FK_MISSED && fk_roll(m, 100) < sure) { m->guard = 0; m->n = m->at = 0; fk_press(m, FK_UP, 5); return m->plan[m->at++]; } }
    if (m->guard) { m->guard--; m->n = 0; return (uint8_t)(m->low ? FK_DOWN : away); }
    /* a blow is coming: guard it, if it has been seen in time and the head is clear */
    bool danger = false, shot = false; int how = 7;
    if (ov && ov->nhit && o->t == SEE[lv] / 2 + 1 && o->contact == FK_MISSED && fk_would_hit(o, f, ov)) { danger = true; how = ov->hit[0].guard; }
    if (ov && o->contact != FK_MISSED && f->state >= FK_GUARD && f->state <= FK_GUARDAIR) { danger = true; how = ov->nhit ? ov->hit[0].guard : 7; }
    for (int i = 0; i < FK_SHOTS && lv && f->y >= 0 && fk_is_free(f); i++) { const FkShot *s = &g->shot[i]; const int gap = fk_abs(s->x - f->x), v = fk_abs(s->vx);      /* a shot from far away: sometimes over it, towards the other */
        if (s->on && s->owner != who && v && (s->x < f->x) == (s->vx > 0) && gap / v == 24 && fk_roll(m, 100) < SURE[lv] / 2) { m->n = m->at = 0; fk_press(m, fk_dirkey(f, FK_TOWARD), 1); fk_press(m, FK_UP, 5); return m->plan[m->at++]; } }
    for (int i = 0; i < FK_SHOTS; i++) { const FkShot *s = &g->shot[i]; if (s->on && s->owner != who && (s->x < f->x) == (s->vx > 0) && fk_abs(s->x - f->x) < 26 * FK_ONE + fk_abs(s->vx) * 6) { danger = shot = true; how = fk_char(o)->shot[s->kind].hit.guard; } }
    if (danger && how && fk_is_free(f) && f->y >= 0 && !(ov && ov->kind == FK_SUPER) && fk_roll(m, 100) < sure / 2) for (int i = 0; i < c->nmove; i++) if (c->move[i].hatch[2]) { m->guard = 0; fk_ask(m, f, &c->move[i]); return m->plan[m->at++]; }      /* who can catch a blow does it now and then instead of guarding */
    if (danger && (fk_is_free(f) || (f->state >= FK_GUARD && f->state <= FK_GUARDAIR)) && fk_roll(m, 100) < sure + (shot && lv == 1 ? wary : 0)) {
        if (!how && !shot && lv && ov && ov->startup > 14 && f->y >= 0) { m->n = m->at = 0; m->guard = 0; fk_press(m, FK_UP, 5); return m->plan[m->at++]; }      /* guarding does not help: off the ground */
        m->guard = (uint8_t)(12 + fk_roll(m, 10)); m->low = !(how & FK_G_STAND) || ((how & FK_G_CROUCH) && fk_roll(m, 3) == 0 && f->y >= 0); return (uint8_t)(m->low ? FK_DOWN : away); }
    if (m->at < m->n) return m->plan[m->at++];
    m->n = m->at = 0;
    if (f->state == FK_HELD && f->t == 3 && fk_roll(m, 100) < SURE[lv] / 2) return FK_A;
    if (fk_follow(m, g, who)) return m->at < m->n ? m->plan[m->at++] : 0;
    if (!fk_is_free(f)) return 0;
    if (m->wait) { m->wait--; if (f->y < 0 || o->state == FK_FLYING) m->wait = 0; }
    if (!m->wait) {      /* a move that would land from here */
        const int from = fk_roll(m, c->nmove); bool tried = false;
        for (int i = 0; i < c->nmove; i++) { const FkMove *n = &c->move[(from + i) % c->nmove]; if (n->after[0] || (n->hatch[2] && (o->state != FK_ATTACK && fk_roll(m, 100) < 85)) || (fk_roll(m, 4) && (int)(n - c->move) == m->last[3]) || (n->stance == FK_S_AIR) != (f->y < 0) || f->meter < n->cost || fk_spent(g, f, n) || (!n->nhit && fk_roll(m, 100) < 60) || (n->kind == FK_SUPER && fk_roll(m, 3)) || !fk_would_hit(f, o, n)) continue;
            if (o->state == FK_LYING || o->state == FK_RISING || o->safe || o->state == FK_FLYING) continue;
            if (n->hit && n->hit[0].on[FK_ON_STAND].what >= FK_LAUNCH && fk_roll(m, 100) < SPARE[lv]) continue;      /* the lower levels throw a beginner down less often */
            tried = true; m->last[3] = (uint8_t)(n - c->move); fk_ask(m, f, n); m->wait = (uint8_t)(PAUSE[lv] + fk_roll(m, PAUSE[lv])); break; }
        if (tried) return m->plan[m->at++];
        const int near = (c->width + fk_char(o)->width) / 2;
        const int far = fk_reach(c), his = fk_reach(fk_char(o)), want = far > his + 4 ? (far + his + near) / 2 : 0;      /* who reaches further stays where only he can strike */
        if (f->y >= 0 && want && d < want - 4 && fk_roll(m, 100) < KEEP[lv]) { if (fk_roll(m, 4) == 0) fk_press(m, (uint8_t)(FK_LB | away), 1); else { m->walk = -1; m->wait = 10; } }
        else if (f->y >= 0) switch (fk_roll(m, d > near + 22 ? 6 : 12)) {      /* nothing reaches: move */
            case 0: case 1: m->walk = 1; m->wait = 8; break;
            case 2: fk_press(m, FK_LB, 1); break;
            case 3: fk_press(m, fk_dirkey(f, FK_TOWARD), 2); fk_press(m, FK_UP, 6); break;
            case 4: m->walk = 1; m->wait = 14; break;
            case 5: m->walk = 0; m->wait = 6; break;
            case 6: case 9: case 10: m->walk = -1; m->wait = 14; break;
            case 7: fk_press(m, (uint8_t)(FK_LB | away), 1); break;
            default: m->walk = d < near + 16 ? -1 : 1; m->wait = 10; break; }
    }
    if (m->at < m->n) return m->plan[m->at++];
    if (f->y < 0) return c->glide && f->vy > 0 && d > 44 && d < 120 && (g->t >> 5) % 3 ? FK_UP : 0;
    return m->walk > 0 ? (face > 0 ? FK_RIGHT : FK_LEFT) : m->walk < 0 && d < fk_far() - 16 ? (uint8_t)away : 0;
}
