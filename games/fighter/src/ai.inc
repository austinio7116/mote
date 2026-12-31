/* The computer's hands. It presses the same buttons as a player, one direction at a time and never A with B. How well it plays is its skill, 0 to 80:
 * between two rows of the table (one for every sixteen) everything lies in between, so that a way of eight fights can climb slowly. Whole numbers only, like the rules.
 * Measured with models of real people (desk/people.py), not with the computer against itself: that says nothing about what a beginner can do. */
typedef struct { uint8_t m[28], n[28], at, end, last, seen, did; bool help, back; int16_t skill, ease, cool, calm, heat; uint8_t idle, was, btn, same, plan, nr; uint32_t r; } Ai;
enum { P_SEES, P_KNOWS, P_PARRY, P_DODGE, P_BREAK, P_WAIT, P_JUGGLE, P_PUNISH, P_SUPER, P_UPPER, P_STRING, P_PAUSE, P_MERCY, P_BACK, P_COMBO, P_OPEN, P_LOW, P_GRIP, P_HAMMER, P_READ, NP };
/* The columns: sees a blow after so many steps, answers it rightly %, parries %, steps aside %, escapes a throw %, wait between two ideas, follows up in the air %, punishes %, super %, launcher %, blows of a string,
 * pause after an attack, mercy (steps the other is left alone once he can act again), steps back after a hit %, blows in a row at most, stands open %, keeps to a low blow or throw %, attacks him while he lies there (of 4),
 * has an answer to somebody who strikes without a pause % (guard and strike back in the gap, step aside, throw),
 * reads somebody who presses one button again and again %: ducks under it or guards the whole string, and strikes when it is spent.
 * The last row plays as Master always has. */
static const uint8_t AI_T[6][NP] = {
    {  45,   2,   0,   0,   0,  90,   0,   0,   0,   0,   1, 130,  90,  70,   1,  35,   0,   0,   0,   0 },
    {  38,   6,   0,   0,   4,  80,   0,   0,   0,   0,   1, 105,  72,  65,   1,  28,  10,   0,   0,   0 },
    {  29,  16,   0,   2,  12,  61,   2,   5,   0,   2,   1,  70,  48,  52,   1,  19,  30,   0,   0,  35 },
    {  16,  66,  12,  14,  45,  38,  12,  46,  16,   8,   2,  34,  28,  30,   3,   8,  55,   1,  12,  70 },
    {  12,  66,  11,  16,  58,  22,  62,  32,  25,  11,   3,   6,   3,   4,   6,   0, 100,   4,  17,  80 },
    {   8,  88,  22,  16,  78,  12,  90,  45,  30,  15,   3,   0,   0,   0,   9,   0, 100,   4,  17,  96 } };
static const uint8_t SKILL[6] = { 0, 14, 32, 48, 62, 80 };      /* Beginner, Easy, Middling, Hard, Master */
#ifndef HAMMERS
#define HAMMERS 140
#define FREE_AT 7
#endif
static Ai s_ai[2];
static uint32_t ai_rnd(Ai *a) { a->r ^= a->r << 13; a->r ^= a->r >> 17; a->r ^= a->r << 5; return a->r >> 3; }
static bool ai_pct(Ai *a, int p) { return (int)(ai_rnd(a) % 100) < p; }
static void ai_start(Ai *a, int level, uint32_t seed) { memset(a, 0, sizeof *a); a->skill = SKILL[level]; a->r = seed * 7919 + 12345; a->cool = 30; }
static void ai_put(Ai *a, int m, int n) { if (a->end < 28 && n > 0) { a->m[a->end] = m; a->n[a->end++] = n > 250 ? 250 : n; } }
static void ai_clear(Ai *a) { a->at = a->end = 0; a->back = 0; }
/* a move by its keys: state first, then the button; the next blows of its string are pressed as the one before does its work. blows: so many of them at most */
static void ai_move(Ai *a, int w, int st, const char *btn, int blows) {
    const int F = w ? B_LEFT : B_RIGHT, K = w ? B_RIGHT : B_LEFT; const int dir = st == S_F ? F : st == S_K ? K : st == S_D ? B_DOWN : st == S_U ? B_UP : 0; int m = -1; a->did = 1;
    if (st == S_SIDE) { const int d = ai_pct(a, 50) ? B_UP : B_DOWN; ai_put(a, d, 3); ai_put(a, 0, 9); } else if (dir) ai_put(a, dir, 2);
    for (const char *b = btn; *b && blows-- > 0; b++) { const int i = *b == 'A' ? 0 : *b == 'B' ? 1 : 2; const int bit = i == 0 ? B_A : i == 1 ? B_B : B_RB; m = b == btn ? g_fd[w].d.button[st][i] : m >= 0 ? move_of(w, m)->next[i] : -1; ai_put(a, bit | (b == btn ? dir : 0), 4); if (m >= 0) ai_put(a, 0, move_of(w, m)->s + move_of(w, m)->a - 5); }
}
static void ai_motion(Ai *a, int w, bool toward) { const int F = w ? B_LEFT : B_RIGHT, K = w ? B_RIGHT : B_LEFT; a->did = 1; ai_put(a, B_DOWN, 4); ai_put(a, 0, 1); ai_put(a, toward ? F : K, 4); ai_put(a, (toward ? F : K) | B_RB, 4); ai_put(a, 0, 20); }
static void ai_super(Ai *a) { a->did = 1; ai_put(a, B_LB, 1); ai_put(a, B_LB | B_RB, 4); ai_put(a, 0, 40); }
static bool is_hurt(const Ftr *f) { return f->st == ST_HIT || f->st == ST_AIR || f->st == ST_DOWN || f->st == ST_WALL || f->st == ST_CRUMPLE || f->st == ST_RISE || f->st == ST_HELD || f->st == ST_SUPERED || f->st == ST_BLOCK; }
/* which of the three buttons starts this move; 3: none by itself */
static int button_of(int w, int m) { for (int i = 0; i < 21; i++) if (g_fd[w].d.button[i / 3][i % 3] == m) return i % 3; return 3; }
enum { READ_NO, READ_GUARD, READ_DUCK, READ_WAIT };      /* wait: the answer is given; for a moment he does not walk into the next string */
static uint8_t ai_buttons(Ai *a, const Sim *s, int w) {
    const Ftr *f = &s->f[w], *o = &s->f[!w]; const char (*c)[5] = (const char (*)[5])g_fd[w].d.ai; const int g = gap_mm(s), F = w ? B_LEFT : B_RIGHT, K = w ? B_RIGHT : B_LEFT;
    if (s->phase != PH_FIGHT) { ai_clear(a); return 0; } if (s->frz > 0) return a->last;
    const int sk = clampi(a->skill - a->ease - (a->help && f->wins > o->wins ? 9 : 0), 0, 80), row = sk >> 4 > 4 ? 4 : sk >> 4, fr = sk - row * 16;      /* ease: after lost fights; and a round ahead it takes things easier, if the player wants help */
#define P(k) (AI_T[row][k] + ((int)AI_T[row + 1][k] - AI_T[row][k]) * fr / 16)
    if (a->cool > 0) a->cool--;
    /* how soon the other one strikes once he is free: whoever hammers does it at once, again and again; whoever thinks for a moment is never taken for one */
    if (is_free(o)) { if (a->idle < 200) a->idle++; if (a->idle > FREE_AT) a->heat = (int16_t)(a->heat > 1 ? a->heat - 1 : 0); }
    if (o->st == ST_ATTACK && a->was != ST_ATTACK) { a->heat = (int16_t)clampi(a->heat + (a->idle <= FREE_AT ? 20 : -40), 0, 160); } if (!is_free(o)) a->idle = 0; a->was = o->st;
    /* one button again and again: counted by strings, forgotten when he does something else or waits */
    if (o->st == ST_ATTACK && o->mv >= 0 && a->nr != o->nr) {
        a->nr = o->nr; const int b = button_of(!w, o->mv);
        if (b < 3) { if (b == a->btn) a->same += a->same < 12; else { a->same = a->same > 3 ? a->same - 3 : 0; a->btn = (uint8_t)b; }
            a->plan = a->same >= 2 + (80 - sk) / 12 && ai_pct(a, P(P_READ)) ? move_of(!w, o->mv)->ht == H_HIGH && ai_pct(a, 40) ? READ_DUCK : READ_GUARD : READ_NO; }
    } else if (is_free(o) && a->idle > 24 && a->idle % 12 == 0 && a->same) { a->same--; a->plan = READ_NO; }
    const int ham = sk > 40 && a->heat > HAMMERS ? P(P_HAMMER) : 0;
    if (f->st == ST_HELD) { ai_clear(a); if (f->t == 8 && ai_pct(a, P(P_BREAK))) return a->last = B_A; return a->last = 0; }
    if (a->plan && g < 1900 && (is_free(f) || f->st == ST_BLOCK || f->st == ST_HIT || f->st == ST_RISE) && (o->st == ST_ATTACK || (!is_hurt(o) && a->at >= a->end && a->idle < 34))) {
        if (o->st != ST_ATTACK || o->mv < 0) { ai_clear(a); return a->last = B_LB; }
        if (a->plan == READ_WAIT && a->at < a->end) goto on;      /* his answer is on its way */
        const Move *m = move_of(!w, o->mv); const bool spent = o->t >= m->s + m->a, more = a->btn < 3 && m->next[a->btn] >= 0, duck = a->plan == READ_DUCK && m->ht == H_HIGH;
        if (!spent || (more && !duck)) { if (a->plan == READ_WAIT) a->plan = READ_GUARD; ai_clear(a); return a->last = duck ? B_DOWN : B_LB | (m->ht == H_LOW ? B_DOWN : 0); }
        if (!is_free(f)) return a->last = 0;
        if (a->plan == READ_WAIT) { ai_clear(a); return a->last = B_LB; }
        /* the blow is spent and he cannot act for `left` steps: the hardest answer that is quick enough and reaches him */
        const int left = m->s + m->a + m->r - o->t + 6; a->plan = ai_pct(a, P(P_READ)) ? READ_WAIT : READ_NO; a->seen = o->nr; a->back = 0; ai_clear(a);
        if (g < 1300 && f->meter >= FULL && sk > 56 && ai_pct(a, 50)) ai_super(a);
        else { static const uint8_t TRY[5][2] = { { S_D, 2 }, { S_F, 1 }, { S_F, 0 }, { S_N, 0 }, { S_D, 0 } }; for (int i = 0; i < 5; i++) { const int k = g_fd[w].d.button[TRY[i][0]][TRY[i][1]]; if (k < 0) continue; const Move *q = move_of(w, k); if (q->s > left || g > q->reach + 120) continue; if (i == 3) ai_move(a, w, S_N, c[0], P(P_STRING)); else ai_move(a, w, TRY[i][0], TRY[i][1] == 0 ? "A" : TRY[i][1] == 1 ? "B" : "R", 1); break; } }
        if (a->at >= a->end) { if (is_free(o) || left > 0) return a->last = B_LB; } }
on:;
    /* pauses: after an attack, and as long as the other cannot act; they only run down while both are free */
    const int pause = P(P_PAUSE), mercy = P(P_MERCY), most = P(P_COMBO), str = P(P_STRING);
    if (mercy && is_hurt(o)) { if (a->calm < mercy) a->calm = (int16_t)mercy; if (most < 9 && o->combo >= most && a->at < a->end && f->st == ST_ATTACK && f->hit) { ai_clear(a); if (ai_pct(a, P(P_BACK))) { ai_put(a, 0, 30); ai_put(a, K, 14 + ai_rnd(a) % 14); } } }
    if (pause && a->did && a->at >= a->end && is_free(f)) { a->did = 0; const int n = pause / 2 + ai_rnd(a) % pause; if (a->calm < n) a->calm = (int16_t)n; }
    if (pause && is_hurt(f) && a->calm < pause / 3) a->calm = (int16_t)(pause / 3);
    if (a->calm > 0 && !is_hurt(o) && !is_hurt(f)) a->calm--;
    /* a blow is coming */
    if (o->st == ST_ATTACK && o->mv >= 0 && a->seen != o->nr && o->t >= P(P_SEES) && is_free(f)) {
        const Move *m = move_of(!w, o->mv); a->seen = o->nr; if (g < m->reach + 350 && m->ht != H_THROW && (ai_pct(a, P(P_KNOWS)) || (ham && ai_pct(a, ham)))) {
            ai_clear(a); const int left = m->s - o->t; const int low = m->ht == H_LOW ? B_DOWN : 0;
            if (left > 4 && left < 30 && ai_pct(a, P(P_PARRY))) { ai_put(a, 0, left - 4); if (low) ai_put(a, B_DOWN, 1); ai_put(a, B_LB | low, 14); }      /* parry */
            else if (left > 9 && m->width < 500 && ai_pct(a, P(P_DODGE))) { ai_put(a, ai_pct(a, 50) ? B_UP : B_DOWN, 3); ai_put(a, 0, 8); ai_put(a, ai_pct(a, 50) ? B_A : B_RB, 4); ai_put(a, 0, 14); a->did = 1; }
            else if (ham && ai_pct(a, ham)) { ai_put(a, B_LB | low, m->s + m->a - o->t + 8); a->back = 1; }
            else ai_put(a, B_LB | low, m->s + m->a - o->t + 8); a->cool = 6; }
    }
    /* guarding somebody who strikes without a pause: as soon as a blow is spent, strike back in the gap or throw */
    if (a->back && (f->st == ST_GUARD || is_free(f)) && o->st == ST_ATTACK && o->mv >= 0 && o->t >= move_of(!w, o->mv)->s + move_of(!w, o->mv)->a) {
        a->back = 0; ai_clear(a); if (g < 1250) { const int q = ai_rnd(a) % 8; if (q < 4) ai_move(a, w, S_N, c[0], str); else if (q < 6) ai_move(a, w, S_D, "R", 1); else { a->did = 1; ai_put(a, B_LB, 1); ai_put(a, B_LB | B_A, 4); ai_put(a, 0, 14); } } }
    if (a->at < a->end) { if (f->st == ST_HIT || f->st == ST_AIR || f->st == ST_DOWN || f->st == ST_WALL || f->st == ST_CRUMPLE) ai_clear(a); else { const uint8_t m = a->m[a->at]; if (--a->n[a->at] == 0) a->at++; return a->last = m; } }
    ai_clear(a); if (!is_free(f)) return a->last = f->st == ST_DOWN && f->t > 22 && ai_pct(a, 5 + sk / 4) ? B_A : 0;
    if (f->st == ST_GUARD || f->was & B_LB) { ai_put(a, 0, 2); return a->last = 0; }
    const bool juggle = o->st == ST_AIR || o->st == ST_WALL || o->st == ST_CRUMPLE;
    if (juggle && g < 1700 && ai_pct(a, P(P_JUGGLE))) {
        if (o->st != ST_AIR && g < 1050 && ai_pct(a, 60)) ai_move(a, w, S_D, "R", 1); else if (g > 1150) { a->did = 1; ai_put(a, F, 2); ai_put(a, 0, 1); ai_put(a, F, 7); ai_put(a, F | B_A, 4); ai_put(a, 0, 16); } else if (o->juggle > 2 + (sk > 56)) ai_move(a, w, ai_pct(a, 50) ? S_F : S_N, "R", 1); else if (ai_pct(a, 60)) ai_move(a, w, S_N, c[0], str); else ai_move(a, w, S_F, c[3], str); return a->last = 0;
    }
    const int sup = f->meter >= FULL && sk > 40 ? P(P_SUPER) : 0;      /* never on Easy */
    if ((o->st == ST_PARRIED || (o->st == ST_ATTACK && o->mv >= 0 && o->hit == 0 && o->t > move_of(!w, o->mv)->s + move_of(!w, o->mv)->a)) && g < 1250 && ai_pct(a, P(P_PUNISH))) { if (sup) ai_super(a); else ai_move(a, w, S_D, "R", 1); return a->last = 0; }
    if (o->st == ST_DOWN || o->st == ST_RISE) { const int grip = P(P_GRIP); if (grip < 2 && g < 1500 && ai_pct(a, 12)) ai_put(a, K, 12); else if (g < 1100 && ai_pct(a, 4)) ai_put(a, K, 12); else if (g > 1700) ai_put(a, F, 8); else if (grip && o->st == ST_DOWN && ai_pct(a, grip * sk / 64)) ai_move(a, w, S_D, "B", 1); return a->last = 0; }
    if (ham && g < 1500 && is_free(o) + (o->st == ST_ATTACK) && ai_pct(a, ham)) { if (ai_pct(a, 12)) ai_move(a, w, S_SIDE, "A", 1); else { ai_put(a, B_LB, 26); a->back = 1; } return a->last = 0; }
    if (a->cool > 0 || a->calm > 0) { if (g > 1900 && ai_pct(a, 25)) ai_put(a, F, 12); else if (g < 950 && ai_pct(a, 6)) { ai_put(a, K, 10); } else if (ai_pct(a, 2)) { ai_put(a, ai_pct(a, 50) ? B_UP : B_DOWN, 3); ai_put(a, 0, 12); } return a->last = 0; }
    { const int W = P(P_WAIT); a->cool = (int16_t)(W / 2 + ai_rnd(a) % W); }
    const int open = P(P_OPEN); if (open && ai_pct(a, open)) { a->calm = (int16_t)(40 + ai_rnd(a) % 50); return a->last = 0; }      /* stands there and leaves an opening */
    if (g > 2300) { if (ai_pct(a, 30)) ai_motion(a, w, false); else if (ai_pct(a, 45)) { a->did = 1; ai_put(a, F, 2); ai_put(a, 0, 2); ai_put(a, F, 26); const int b = ai_rnd(a) % 3; ai_put(a, F | (b == 0 ? B_A : b == 1 ? B_B : B_RB), 4); ai_put(a, 0, 20); } else { ai_put(a, F, 26); a->cool = 4; } return a->last = 0; }
    if (g > 1350) { const int q = ai_rnd(a) % 10; if (q < 4) { ai_put(a, F, 16); a->cool = 2; } else if (q < 6) ai_move(a, w, S_F, "R", 1); else if (q == 6) ai_motion(a, w, true); else if (q == 7) ai_move(a, w, S_U, ai_pct(a, 50) ? "B" : "R", 1); else { ai_put(a, F, 2); ai_put(a, 0, 2); ai_put(a, F, 5); ai_put(a, 0, 8); a->cool = 1; } return a->last = 0; }
    if (sup && !is_free(o) && ai_pct(a, sup)) { ai_super(a); return a->last = 0; }
    if (ai_pct(a, P(P_UPPER))) { ai_move(a, w, S_D, "R", 1); return a->last = 0; }
    int q = ai_rnd(a) % 16; const bool lowly = q == 7 || q == 8 || q == 10 || q == 13; if (lowly && P(P_LOW) < 100 && !ai_pct(a, P(P_LOW))) q = 0;      /* for beginners mostly blows that a guard held high takes */
    switch (q) {
    case 0: case 1: ai_move(a, w, S_N, c[0], str); break; case 2: ai_move(a, w, S_N, c[1], str); break; case 3: ai_move(a, w, S_N, c[2], str); break; case 4: ai_move(a, w, S_F, c[3], str); break; case 5: ai_move(a, w, S_F, "B", 1); break;
    case 6: { const int k = ai_rnd(a) % 3; ai_move(a, w, S_K, k == 0 ? c[4] : k == 1 ? c[5] : "R", str); break; } case 7: case 8: ai_move(a, w, S_D, "B", 1); break; case 9: ai_move(a, w, S_D, "R", 1); break; case 10: a->did = 1; ai_put(a, B_LB, 1); ai_put(a, B_LB | B_A, 4); ai_put(a, 0, 14); break; case 11: ai_move(a, w, S_SIDE, ai_pct(a, 50) ? "A" : "B", 1); break;
    case 12: ai_move(a, w, S_N, "R", 1); break; case 13: ai_move(a, w, S_D, "A", 1); break; case 14: ai_motion(a, w, true); break; default: a->did = 1; ai_put(a, K, 2); ai_put(a, 0, 2); ai_put(a, K, 3); ai_put(a, 0, 14); break;
    }
    return a->last = 0;
#undef P
}
