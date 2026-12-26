/* Counting the statistics (what is kept: statsdata.inc; the pages: statsdraw.inc). */
static void st_fake(int n), hcp_add(Hcp *h, int d); static int handicap(const Hcp *h), per18(const Tally *q); static void st_add(Tally *q, int st);
static void st_load(void) { if (mote->kv_load("stats", &S, sizeof S) < (int)((char *)S.more - (char *)&S) || S.magic != STMAGIC) { memset(&S, 0, sizeof S); S.magic = STMAGIC; } if (mote->kv_load("sthole", &SH, sizeof SH) != (int)sizeof SH) memset(&SH, 0, sizeof SH);
#ifdef MOTE_HOST
    if (getenv("FW_STATS")) st_fake(atoi(getenv("FW_STATS")));
#endif
}
static void st_fake(int n) {      /* made-up numbers, for pictures */
#ifdef MOTE_HOST
    uint32_t k = (uint32_t)n * 7919u; memset(&S, 0, sizeof S); S.magic = STMAGIC; s_sv.hole = 12; for (int q = 0; q < 30; q++) { int over = 0; if (q % 6 == 0) memset(&S.season, 0, sizeof S.season); for (int i = 0; i < 18; i++) { k = mixup(k + 1); s_sv.hole = COURSE[course_at(q % 5)].first + i; memset(&SH, 0, sizeof SH); const int par = hole_par(s_sv.hole), o = (int)(k % 100) < 4 - q / 8 ? 3 : (int)(k % 100) < 34 - q ? 1 : (int)(k % 100) > 84 - q / 4 ? -1 : 0; static Hole h; h = *H; h.par = (uint8_t)par; const Hole *was = H; H = &h; SH.putts = (uint8_t)(1 + (k >> 8 & 3) % 3); SH.gir = o <= 0 && (k >> 12 & 3); SH.fair = par > 3 ? 1 + (k >> 14 & 1) : 0; SH.drive = par > 3 ? (uint16_t)(205 + (k >> 16) % 58) : 0; SH.prox = (uint16_t)(4 + (k >> 20) % 60); SH.ft = (uint8_t)((k >> 24) % 30 + 1); SH.trap = (k >> 7 & 7) == 0; SH.pen = o == 3; st_add(&S.all, par + o); st_add(&S.season, par + o); st_add(&S.career, par + o); if (q == 29) st_add(&S.rd[4], par + o); if (q < 9) st_add(&S.rogue, par + o); H = was; S.hole[s_sv.hole - 12].n++; S.hole[s_sv.hole - 12].over = (int16_t)(S.hole[s_sv.hole - 12].over + o); over += o; } hcp_add(&S.h, over); hcp_add(&S.hc, over); if (q % 6 == 5) { __typeof__(S.year[0]) *y = &S.year[S.nyear++]; y->no = S.nyear; y->tour = (uint8_t)(q / 12); y->place = (uint8_t)(1 + k % 9); y->avg = (int16_t)per18(&S.season); y->hcp = (int16_t)handicap(&S.hc); } }
    S.last = 4; for (int c = 0; c < PUTTER; c++) { ClubSt *q = st_club(c); q->n = 10; q->sum = (uint32_t)(carry_of(c) * 10.4f); q->far = (uint16_t)(carry_of(c) * 1.13f); }
#else
    (void)n;
#endif
}
static void st_save(void) { s_stdirty = 0; mote->kv_save("stats", &S, sizeof S); }
/* The handicap: the average of the best 8 of the last 20 rounds, fewer while there are fewer (the World Handicap System's table), with par as the course rating. In tenths of a stroke */
static int handicap(const Hcp *h) {
    static const uint8_t BEST[21] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8 }; if (h->n < 3) return NOHCP; const int k = BEST[h->n]; int8_t v[20]; memcpy(v, h->d, 20); int sum = 0;
    for (int i = 0; i < k; i++) { int m = i; for (int j = i + 1; j < h->n; j++) if (v[j] < v[m]) m = j; const int8_t t = v[i]; v[i] = v[m]; v[m] = t; sum += v[i]; } const int off = h->n == 3 ? 20 : h->n == 4 || h->n == 6 ? 10 : 0; int r = (sum * 20 + (sum < 0 ? -k : k)) / (2 * k) - off; return r > 540 ? 540 : r; }
static void hcp_add(Hcp *h, int d) {
    d = d > 120 ? 120 : d < -120 ? -120 : d; if (h->n == 20) { memmove(h->d, h->d + 1, 19); h->n = 19; } h->d[h->n++] = (int8_t)d; const int v = handicap(h); if (v == NOHCP) return; if (h->nl == 36) { memmove(h->line, h->line + 1, 35 * sizeof h->line[0]); h->nl = 35; } h->line[h->nl++] = (int16_t)v; }
static int st_hole_on(void) { return aw_on() && aw_hole_on(); }
static int st_slot(uint32_t *k) { if (s_tour && !s_cm) { *k = R.seed + 3; return 5; } return aw_key(k); }
static int st_career(void) { return s_li == L_CAREER && (s_ev || (s_tour && s_cm)); }
static void st_fire(void) {      /* the player strikes */
    if (!st_hole_on()) return; const uint32_t key = mixup(s_sv.hole * 977u + (s_tour ? R.seed + R.row * 64u + R.hole * 7u + (s_cm ? L_->seed + L_->round * 31u : 0) : s_sv.seed)) | 1; if (s_sv.st <= 1 || SH.key != key) { memset(&SH, 0, sizeof SH); SH.key = key; } if (s_s.club != PUTTER && s_lie == SAND && s_aws.d < 45) SH.trap = 1; }
static void st_ball(void) {      /* and the ball stops. Called once for each shot, before a penalty is added */
    if (!st_hole_on()) return; const int in = s_b.st == B_IN, k = in ? GREEN : s_b.st == B_REST ? lie_at(s_b.x, s_b.y) : -1, putt = s_s.club == PUTTER, st = s_tour ? s_sd[0].st : s_sv.st; const float d = hypotf(s_b.x - s_aws.x, s_b.y - s_aws.y), left = in ? 0 : hypotf(s_b.x - s_pinx, s_b.y - s_piny);
    if (putt && s_aws.lie == GREEN && SH.putts < 99) SH.putts++; if (k < 0) SH.pen++; if (s_aws.lie == TEE && st == 1 && H->par > 3) { SH.fair = k == FAIR || k == APRON || k == GREEN || k == TEE ? 1 : 2; if (s_s.club == DRIVER && k >= 0) SH.drive = (uint16_t)(d + .5f); }
    if (k == GREEN && !putt && s_aws.lie != GREEN) SH.prox = (uint16_t)(left * 3 + 1.5f); if (k == GREEN && st <= H->par - 2) SH.gir = 1; if (in && putt) SH.ft = (uint8_t)CL(d * 3 + .5f, 1, 250);
    if (!putt && k >= 0 && !(s_tour && !s_cm) && (s_aws.lie == TEE || s_aws.lie == FAIR) && s_s.power > .92f && !s_s.putt) { ClubSt *c = st_club(s_s.club); if (c->n < 60000) { c->n++; c->sum += (uint32_t)(d + .5f); } if (d > c->far) c->far = (uint16_t)(d + .5f); }
    mote->kv_save("sthole", &SH, sizeof SH); }
static void st_add(Tally *q, int st) {
    const int o = st - H->par; q->holes++; q->strokes += (uint32_t)st; q->over += o; q->putts += SH.putts; q->gir += SH.gir; if (SH.fair) { q->fairof++; q->fair += SH.fair == 1; } q->one += SH.putts == 1; q->three += SH.putts > 2; if (!SH.gir) { q->saveof++; q->save += o <= 0; } if (SH.trap) { q->sandof++; q->sand += o <= 0; } q->pen += SH.pen; q->score[o < -1 ? 0 : o > 1 ? 4 : o + 2]++;
    if (SH.drive) { q->drives++; q->drive += SH.drive; if (SH.drive > q->longest) q->longest = SH.drive; } if (SH.prox) { q->proxs++; q->prox += SH.prox - 1u; } if (SH.ft > q->putt) q->putt = SH.ft; }
static void st_done(int st) {      /* a hole is over: the player's strokes, or 0 when it was not finished */
    if (!st || SH.done || !SH.key || !aw_hole_on()) return; SH.done = 1; uint32_t k = 0; const int i = st_slot(&k); if (i >= 0) { if (S.key[i] != k) { memset(&S.rd[i], 0, sizeof S.rd[i]); S.key[i] = k; } st_add(&S.rd[i], st); S.last = (uint8_t)i; }
    if (s_tour && !s_cm) st_add(&S.rogue, st); else { st_add(&S.all, st); if (st_career()) { st_add(&S.season, st); st_add(&S.career, st); } if (s_sv.hole >= 12 && s_sv.hole < NHOLE && S.hole[s_sv.hole - 12].n < 250) { __typeof__(S.hole[0]) *h = &S.hole[s_sv.hole - 12]; h->n++; h->over = (int16_t)(h->over + st - H->par); h->under += st < H->par; } }
    mote->kv_save("sthole", &SH, sizeof SH); s_stdirty = 1; }
static void st_round(int n, int over) { if (n != 18 && n != 9) return; if (n == 9) over *= 2; hcp_add(&S.h, over); if (st_career()) hcp_add(&S.hc, over); s_stdirty = 1; }      /* nine holes count twice */
static int per18(const Tally *q) { return q->holes ? (int)floorf(q->over * 180.f / q->holes + .5f) : 0; }
static void st_year(int place) {      /* the last event of a season is over */
    if (S.nyear == 12) { memmove(S.year, S.year + 1, 11 * sizeof S.year[0]); S.nyear = 11; } __typeof__(S.year[0]) *y = &S.year[S.nyear++]; y->no = C.season; y->tour = C.tour; y->place = (uint8_t)place; y->wins = S.swins; y->avg = (int16_t)per18(&S.season); y->hcp = (int16_t)handicap(&S.hc); s_stdirty = 1; }
static void st_newseason(void) { memset(&S.season, 0, sizeof S.season); S.swins = 0; s_stdirty = 1; }
static void st_newcareer(void) { st_newseason(); memset(&S.career, 0, sizeof S.career); memset(&S.hc, 0, sizeof S.hc); memset(S.year, 0, sizeof S.year); S.nyear = 0;
#ifdef MOTE_HOST
    if (getenv("FW_STATS")) st_fake(atoi(getenv("FW_STATS")));
#endif
}
/* ---- the pages */
static int sp_ok(int p) { switch (p) { case SP_ROUND: return S.rd[S.last].holes; case SP_SEASON: case SP_CAREER: case SP_CHCP: return C.on || S.career.holes; case SP_YEARS: return S.nyear; case SP_ROGUE: return S.rogue.holes; } return 1; }
static void st_open(int p) { s_stback = s_state; s_stpage = p; while (!sp_ok(s_stpage)) s_stpage = (s_stpage + 1) % NSP; s_state = ST_STATS; sfx(S_SET, 1); }
static void st_menus(int dx, int dy) {
    if (hit(MOTE_BTN_A) || hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU)) { sfx(S_TICK, 1); s_state = s_stback; return; } const int d = dx + hit(MOTE_BTN_RB) - hit(MOTE_BTN_LB); if (d) { do s_stpage = (s_stpage + (d < 0 ? NSP - 1 : 1)) % NSP; while (!sp_ok(s_stpage)); sfx(S_TICK, 1); } if (dy && s_stpage == SP_HOLES) { s_stc = (s_stc + dy + NFIXED) % NFIXED; sfx(S_TICK, 1); } }
static int st_offer(void) { return S.rd[S.last].holes && (L_->type < EV_PIN || L_->type >= EV_CUP); }
