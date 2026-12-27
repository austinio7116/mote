/* Tournaments, the career, and all the numbers that are kept. */
#define MMAGIC 0x564d3231u
#define YMAGIC 0x56593231u
#define CMAGIC 0x56433231u
#define SMAGIC 0x56533231u
enum { PG_COURT, PG_FRONT, PG_MATCH, PG_YOU, PG_HELP, PG_STATS, PG_EVENT, PG_DRAW, PG_CAREER, PG_RANK, PG_DONE, PG_PRIZE, PG_RUN, PG_AWARDS }; static int s_page = PG_FRONT, s_back = PG_FRONT; static uint8_t s_first;
/* ---- numbers. One side of a match, or many matches together */
typedef struct { uint16_t aces, df, first, serves, winners, errors, points, played, pure, bp, bpof, longest, games, sets, fast, spare; } Tally; static Tally T_[2];
typedef struct { uint32_t points, played, first, serves; uint16_t won, lost, setw, setl, aces, df, winners, errors, bp, bpof, bpf, bpfof, longest, fast, pure, on[NSURF][2]; } Sum;
static struct { uint32_t magic; Sum all, season, career; uint16_t warm; } S;
static void sum_add(Sum *q, int won) { const Tally *t = &T_[0], *u = &T_[1]; won ? q->won++ : q->lost++; q->on[s_surf][!won]++; q->points += t->points; q->played += t->points + u->points; q->first += t->first; q->serves += t->serves; q->setw += t->sets; q->setl += u->sets; q->aces += t->aces; q->df += t->df; q->winners += t->winners; q->errors += t->errors; q->bp += t->bp; q->bpof += t->bpof; q->bpf += u->bp; q->bpfof += u->bpof; q->pure += t->pure; if (t->longest > q->longest) q->longest = t->longest; if (t->fast > q->fast) q->fast = t->fast; }
/* ---- an event: a draw of 8, 16 or 32; all rounds one after another in tree */
typedef struct { uint8_t on, venue, light, n, round, stop, out, big, level, len; uint8_t tree[64]; } Event;
#define NSTOP 10
#define NYEAR 12
static struct { uint32_t magic; Event e[2]; uint8_t on, len, stop, bestrank, nhist, nyear; uint16_t season, titles, bigs; uint8_t pts[NPEOPLE][NSTOP], hist[40]; struct { uint8_t rank, titles, won, lost; } year[NYEAR]; uint8_t ytitles, ywon, ylost, set[4]; } Q;
static Event *E_ = &Q.e[0];
static const struct { const char *name; uint8_t venue, light, n, big; } STOP[NSTOP] = { { "NEW YEAR OPEN", PARK, DAY, 16, 0 }, { "MELBOURNE", MELBOURNE, DAY, 32, 1 }, { "DESERT CUP", DESERT, EVENING, 16, 0 }, { "MONACO MASTERS", MONACO, DAY, 16, 0 }, { "ROME MASTERS", ROME, EVENING, 16, 0 }, { "PARIS", PARIS, DAY, 32, 1 }, { "LONDON", LONDON, DAY, 32, 1 }, { "ALPEN CUP", ALPS, DAY, 16, 0 }, { "NEW YORK", NEWYORK, NIGHT, 32, 1 }, { "THE FINALS", ARENA, NIGHT, 8, 1 } };
static uint8_t s_rank[NPEOPLE], s_rankof[NPEOPLE]; static int s_gain, s_waspoints, s_wasrank, s_prizeround;
static int points_of(int g) { int s = 0; for (int i = 0; i < NSTOP; i++) s += Q.pts[g][i]; return s; }
static void rank_all(void) { int p[NPEOPLE]; for (int i = 0; i < NPEOPLE; i++) { s_rank[i] = (uint8_t)i; p[i] = points_of(i); } for (int i = 1; i < NPEOPLE; i++) { const uint8_t g = s_rank[i]; int j = i; while (j && p[s_rank[j - 1]] < p[g]) { s_rank[j] = s_rank[j - 1]; j--; } s_rank[j] = g; } for (int i = 0; i < NPEOPLE; i++) s_rankof[s_rank[i]] = (uint8_t)i; }
static int off_(int n, int r) { int o = 0; while (r--) { o += n; n >>= 1; } return o; }
static int rounds_(int n) { return n == 32 ? 5 : n == 16 ? 4 : 3; }
static const char *round_name(int n, int r) { static const char *const W[6] = { "WINNER", "FINAL", "SEMI-FINAL", "QUARTER-FINAL", "SECOND ROUND", "FIRST ROUND" }; const int left = rounds_(n) - r; return n == 16 && left == 4 ? W[5] : W[left < 0 ? 0 : left]; }
static int beats(int a, int c, int surf) { const float d = (skill_on(a, surf) - skill_on(c, surf)) * 7; return mote_frand() < 1 / (1 + expf(-d)); }
static void event_new(Event *e, int venue_, int light, int n, int big_, int level) {      /* who is in, and where */
    const uint8_t stop = e->stop, len = e->len; memset(e, 0, sizeof *e); e->stop = stop; e->len = len; e->on = 1; e->venue = (uint8_t)venue_; e->light = (uint8_t)light; e->n = (uint8_t)n; e->big = (uint8_t)big_; e->level = (uint8_t)level; uint8_t in[NPEOPLE] = { 0 }; int k = 0; const int car = e == &Q.e[1]; in[ME] = 1;
    if (n == 8) { for (int i = 0; k < 7; i++) if (s_rank[i] != ME) e->tree[k++] = s_rank[i]; } else { const int top = n == 32 ? 20 : 8, of = n == 32 ? 32 : 24; while (k < n - 1) { int g; if (car) { const int r = k < top ? (int)(mote_frand() * of) : of + (int)(mote_frand() * (NPEOPLE - of)); g = s_rank[r]; } else { static const uint8_t LO[4] = { 40, 24, 9, 0 }, HI[4] = { 63, 52, 36, 20 }; const int lo = n == 32 ? LO[level] / 2 : LO[level], hi = n == 32 ? lo + 38 : HI[level]; g = lo + (int)(mote_frand() * (hi - lo)); } if (g < NPEOPLE && !in[g]) { in[g] = 1; e->tree[k++] = (uint8_t)g; } } }
    for (int i = n - 2; i > 0; i--) { const int j = (int)(mote_frand() * (i + 1)); const uint8_t t = e->tree[i]; e->tree[i] = e->tree[j]; e->tree[j] = t; } const int me = (int)(mote_frand() * n); e->tree[n - 1] = e->tree[me]; e->tree[me] = ME;
    int best = 0, second = -1; for (int i = 0; i < n; i++) if (e->tree[i] < e->tree[best]) best = i; for (int i = 0; i < n; i++) if (i != best && (second < 0 || e->tree[i] < e->tree[second])) second = i;      /* the two best can only meet in the final */
    if ((best < n / 2) == (second < n / 2)) { int j; do j = (int)(mote_frand() * (n / 2)) + (best < n / 2 ? n / 2 : 0); while (e->tree[j] == ME); const uint8_t t = e->tree[j]; e->tree[j] = e->tree[second]; e->tree[second] = t; }
    int mine = 0; while (e->tree[mine] != ME) mine++; if (n > 8) for (int q = 0; q < 40 && e->tree[mine ^ 1] < (n == 32 ? 16 : 12); q++) { const int j = (int)(mote_frand() * n); if ((j | 1) != (mine | 1) && e->tree[j] >= 16 && e->tree[j] != ME) { const uint8_t t = e->tree[j]; e->tree[j] = e->tree[mine ^ 1]; e->tree[mine ^ 1] = t; } } }      /* nobody meets the very best in the first round */
static int event_foe(const Event *e) { const int o = off_(e->n, e->round), n = e->n >> e->round; for (int i = 0; i < n; i++) if (e->tree[o + i] == ME) return e->tree[o + (i ^ 1)]; return 0; }
static int event_champion(const Event *e) { return e->tree[off_(e->n, rounds_(e->n))]; }
static void event_round(Event *e, int won) { const int o = off_(e->n, e->round), n = e->n >> e->round, t = off_(e->n, e->round + 1); for (int i = 0; i < n; i += 2) { const int a = e->tree[o + i], c = e->tree[o + i + 1]; e->tree[t + i / 2] = (uint8_t)(a == ME ? won ? a : c : c == ME ? won ? c : a : beats(a, c, VSURF[e->venue]) ? a : c); } e->round++; }
static int prize_points(const Event *e, int r) { static const uint8_t BIG[6] = { 200, 120, 72, 40, 18, 5 }, SMALL[6] = { 100, 60, 36, 18, 5, 0 }, FIN[4] = { 160, 96, 48, 20 }; const int left = rounds_(e->n) - r; return e->n == 8 ? FIN[left] : e->big ? BIG[left] : SMALL[left]; }      /* r: rounds won */
static void season_points(const Event *e, int stop) { for (int g = 0; g < NPEOPLE; g++) { int r = -1; for (int q = 0; q <= rounds_(e->n); q++) for (int i = 0, o = off_(e->n, q); i < e->n >> q; i++) if (e->tree[o + i] == g) r = q; Q.pts[g][stop] = (uint8_t)(r >= 0 ? prize_points(e, r) : g == ME ? 0 : (int)(skill_of(g) * skill_of(g) * 46 * (.4f + mote_frand()))); } }      /* those who are not here play somewhere smaller */
static void cup_save(void) { Q.magic = CMAGIC; mote->kv_save("tour", &Q, sizeof Q); } static void sums_save(void) { S.magic = SMAGIC; mote->kv_save("sums", &S, sizeof S); } static void you_save(void) { Y.magic = YMAGIC; mote->kv_save("you", &Y, sizeof Y); }
/* the match can be left at any time, and goes on from the last game */
typedef struct { typeof(M) m; Tally t[2]; uint8_t first; } Keep; static const char *keep_name(int k) { return k == FRIENDLY ? "m0" : k == SINGLE ? "m1" : "m2"; }
static void match_keep(void) { if (M.kind == PRACTICE || M.kind == ROGUE) return; Keep k; k.m = M; k.t[0] = T_[0]; k.t[1] = T_[1]; k.first = s_first; mote->kv_save(keep_name(M.kind), &k, sizeof k); }
static int match_kept(int kind) { static Keep k; return mote->kv_load(keep_name(kind), &k, sizeof k) == (int)sizeof k && k.m.magic == MMAGIC && k.m.on; }
static int match_back(int kind) { Keep k; if (mote->kv_load(keep_name(kind), &k, sizeof k) != (int)sizeof k || k.m.magic != MMAGIC || !k.m.on) return 0; M = k.m; T_[0] = k.t[0]; T_[1] = k.t[1]; s_first = k.first; M.pts[0] = M.pts[1] = 0; M.second = 0; return 1; }
static void match_done(int won) {      /* counted once, as soon as it is over */
    M.on = 0; match_keep(); if (M.kind == PRACTICE) return; sum_add(&S.all, won); if (M.kind == CAREER) { sum_add(&S.season, won); sum_add(&S.career, won); won ? Q.ywon++ : Q.ylost++; } sums_save(); if (M.kind == FRIENDLY) { awards_match(won); return; }
    Event *e = &Q.e[M.kind == CAREER]; event_round(e, won); s_prizeround = won ? e->round : e->round - 1; if (!won) { e->out = 1; while (e->round < rounds_(e->n)) event_round(e, 0); }
    if (!won || e->round == rounds_(e->n)) { e->on = 2; if (M.kind == CAREER) { s_wasrank = s_rankof[ME]; s_waspoints = points_of(ME); season_points(e, e->stop); s_gain = Q.pts[ME][e->stop]; rank_all(); if (won) { Q.titles++; Q.ytitles++; if (e->big) Q.bigs++; } const int r = s_rankof[ME] + 1; if (!Q.bestrank || r < Q.bestrank) Q.bestrank = (uint8_t)r; if (Q.nhist == 40) { memmove(Q.hist, Q.hist + 1, 39); Q.nhist = 39; } Q.hist[Q.nhist++] = (uint8_t)r; } } cup_save(); awards_match(won); }
static void career_new(int len) {
    memset(&Q.e[1], 0, sizeof Q.e[1]); Q.on = 1; Q.len = (uint8_t)len; Q.season = 1; Q.stop = 0; Q.bestrank = 0; Q.nhist = Q.nyear = 0; Q.titles = Q.bigs = 0; Q.ytitles = Q.ywon = Q.ylost = 0; memset(Q.pts, 0, sizeof Q.pts); memset(&S.season, 0, sizeof S.season); memset(&S.career, 0, sizeof S.career); for (int i = 0; i < NPEOPLE; i++) s_rank[i] = (uint8_t)i;
    Event t; for (int k = 0; k < NSTOP; k++) { memset(&t, 0, sizeof t); t.n = STOP[k].n; t.venue = STOP[k].venue; t.big = STOP[k].big; for (int i = 0; i < t.n; i++) t.tree[i] = 255; uint8_t in[NPEOPLE] = { 0 }; for (int i = 0; i < t.n;) { const int g = (int)(powf(mote_frand(), 1.35f) * 62.99f); if (!in[g]) { in[g] = 1; t.tree[i++] = (uint8_t)g; } } for (int r = 0; r < rounds_(t.n); r++) event_round(&t, 0); season_points(&t, k); Q.pts[ME][k] = 0; }      /* the season before you came */
    rank_all(); mote->kv_save("m2", &Q, 0);      /* 0 long: gone */
    sums_save(); cup_save(); }
static void career_event(void) { Event *e = &Q.e[1]; e->stop = Q.stop; e->len = Q.len; const int k = Q.stop; event_new(e, STOP[k].venue, STOP[k].light, STOP[k].n, STOP[k].big, 0); cup_save(); }
static void career_on(void) {      /* the event is over: the next one, or the next season */
    Q.e[1].on = 0; if (++Q.stop >= NSTOP) { Q.stop = 0; if (Q.nyear == NYEAR) { memmove(Q.year, Q.year + 1, (NYEAR - 1) * sizeof Q.year[0]); Q.nyear--; } Q.year[Q.nyear].rank = (uint8_t)(s_rankof[ME] + 1); Q.year[Q.nyear].titles = Q.ytitles; Q.year[Q.nyear].won = Q.ywon; Q.year[Q.nyear++].lost = Q.ylost; Q.ytitles = Q.ywon = Q.ylost = 0; Q.season++; memset(&S.season, 0, sizeof S.season); sums_save(); } cup_save(); }
static void career_skip(void) {      /* the finals without you */
    Event *e = &Q.e[1]; memset(e, 0, sizeof *e); e->stop = 9; e->n = 8; e->big = 1; e->venue = ARENA; for (int i = 0; i < 8; i++) e->tree[i] = s_rank[i]; while (e->round < 3) event_round(e, 0); season_points(e, 9); Q.pts[ME][9] = 0; rank_all(); career_on(); }
static void tour_load(void) {
    if (mote->kv_load("you", &Y, sizeof Y) != (int)sizeof Y || Y.magic != YMAGIC) { memset(&Y, 0, sizeof Y); Y.face = 3; Y.kit = 2; Y.level = 1; Y.foe = 40; Y.venue = LONDON; Y.set[0] = PARIS; Y.set[2] = 1; Y.set[3] = 1; } if (mote->kv_load("tour", &Q, sizeof Q) != (int)sizeof Q || Q.magic != CMAGIC) memset(&Q, 0, sizeof Q); if (mote->kv_load("sums", &S, sizeof S) != (int)sizeof S || S.magic != SMAGIC) memset(&S, 0, sizeof S); rank_all(); }
