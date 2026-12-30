/* The copying machine in play: what it is and how a deck gets one is in dust_put.inc */
/* ------------------------------------------------ where things are, whichever way round the room is and whichever way up the place */
static float du_x(float x) { return s_dust.x * T + (s_dust.mir ? DROOMW - x : x); }
static float du_y(float y, int side) { float H = s_lh * T, Y = side ? H - (s_dust.y * T + DROOMH) + y : s_dust.y * T + y; return side == s_flip ? Y : H - Y; }
static float block_there(int k) {      /* 0 gone, 1 whole; what is between is the picture's */
    const Block *b = &DR->b[k]; float t = s_dust.bt[k]; if (b->kind == D_CRUMB) return t <= CRUMB_T ? 1 : t < CRUMB_BACK - .5f ? 0 : (t - CRUMB_BACK + .5f) * 1.9f; if (b->kind != D_BLINK) return 1; float p = s_dust.clock * 4 / DR->per + b->off / 16.f; p -= floorf(p); return p < .5f ? 1 : p < .62f ? 1 - (p - .5f) * 5 : p < .66f ? .4f - (p - .62f) * 10 : p < .9f ? 0 : (p - .9f) * 9.9f; }
static int block_bears(int k) { float f = block_there(k); const Block *b = &DR->b[k]; if (b->kind == D_BLINK) { float p = s_dust.clock * 4 / DR->per + b->off / 16.f; p -= floorf(p); return p < .62f || p > .97f; } return f >= .95f; }
static void block_at(int k, float *x, float *y) {      /* the middle of its top, for one who stands the way it bears */
    const Block *b = &DR->b[k]; float X = b->x * T, Y = b->y * T; if (b->kind == D_SLIDE || b->kind == D_LIFT) { float p = s_dust.clock * 4 / DR->per + b->off / 16.f, q = clampf(.5f - .62f * fcos((p - floorf(p)) * 6.2831853f), 0, 1); X += (b->x2 - b->x) * T * q; Y += (b->y2 - b->y) * T * q; } *x = du_x(X + b->w * T * .5f); float H = s_lh * T; *y = b->side ? H - (s_dust.y * T + DROOMH) + Y : s_dust.y * T + Y; }
static int dust_up(void) { return s_dust.what == WAY && s_dust.on > .99f && (s_dust.state == DS_ON || (s_dust.state == DS_WON && s_dust.t < 3)); }
/* the block between two heights under a body, or -1 */
static int block_under(float x, float y0, float y1, float *top) { if (!dust_up() || s_lay) return -1; for (int k = 0; k < DR->n; k++) { if (DR->b[k].side != s_flip || !block_bears(k)) continue; float X, Y; block_at(k, &X, &Y); if (y0 <= Y + .06f && y1 > Y && fabsf(x - X) < DR->b[k].w * T * .5f + 2) { *top = Y; return k; } } return -1; }
static void lamp_at(float *x, float *y) { *x = du_x(DR->mx * T + 6); *y = du_y((DR->my + 1) * T - LENS, 0); }
/* is this point in the light? the same cone as is drawn */
static int in_light(float x, float y) {
    if (!s_dust.what || s_lay || s_dust.on < .5f) return 0; float X, Y; lamp_at(&X, &Y); float u = (x - X) * (s_dust.mir ? -1 : 1), v = (y - Y) * (s_flip ? -1 : 1), far = DROOMW - DR->mx * T - 6 - 5; if (u < 16 || u > far) return 0; float ry = du_y(0, 0), y0 = s_flip ? ry - DROOMH : ry; if (y < y0 + T - 1 || y > y0 + DROOMH - T + 1) return 0; return v > -(u + 6) * DR->up * (1 / 32.f) && v < (u + 6) * DR->dn * (1 / 32.f); }
/* ------------------------------------------------ what it holds */
static NOINL void dust_begin(void) {      /* the deck is furnished: what is in the machine this time */
    s_inl = 0; s_onb = -1; if (!s_dust.what) return; s_find.dark = 0; if (s_dust.what != WAY) return;
    /* what suits the place, out of one shuffled row for the whole ship: the first machine reads it from the front, the second from the back, so they hold different things */
    static const uint8_t FIT[NPLACE] = { 1 << P_GEAR | 1 << P_BUNDLE | 1 << P_GEM | 1 << P_PET, 1 << P_GEAR | 1 << P_HEART | 1 << P_PET, 1 << P_GEAR | 1 << P_HEART | 1 << P_BUNDLE | 1 << P_GEM, 1 << P_GEAR | 1 << P_BUNDLE | 1 << P_GEM, 1 << P_GEAR | 1 << P_HEART | 1 << P_BUNDLE, 1 << P_GEAR | 1 << P_HEART | 1 << P_PET | 1 << P_GEM, 1 << P_GEAR | 1 << P_GEM | 1 << P_PET, 1 << P_GEAR | 1 << P_HEART | 1 << P_BUNDLE };
    uint8_t row[5] = { P_GEAR, P_HEART, P_BUNDLE, P_GEM, P_PET }; for (int i = 4; i > 0; i--) { int j = (int)(d_hash(60 + i) % (uint32_t)(i + 1)); uint8_t q = row[i]; row[i] = row[j]; row[j] = q; } int two = dust_nth(s_deck) == 2, p = P_GEAR; for (int i = 0; i < 5; i++) { p = row[two ? 4 - i : i]; if (FIT[s_theme] >> p & 1) break; }
#ifdef MOTE_HOST
    if (getenv("BW_DPRIZE")) p = atoi(getenv("BW_DPRIZE"));
#endif
    if (p == P_GEAR) { int g = any_gear(); if (g >= NGEAR) p = P_HEART; else s_dust.gear = (uint8_t)g; }
    if (s_find.what >> F_CARD & 1 && s_find.card == 1 && d_hash(50 + s_deck) % 5 < 2) { p = P_CARD; if (s_find.foe >= 0) s_find.foe = -1; }      /* the red card of this deck: then no creature has it */
#ifdef MOTE_HOST
    if (getenv("BW_DGEAR")) { p = P_GEAR; s_dust.gear = (uint8_t)atoi(getenv("BW_DGEAR")); }
#endif
    s_dust.prize = (uint8_t)p; }
static void prize_at(float *x, float *y) { block_at(DR->n - 1, x, y); if (DR->b[DR->n - 1].side != s_flip) *y = s_lh * T - *y + 14; }
static int more_hearts(void) { return s_deck > 8 ? 2 : 1; }
static NOINL void prize_out(void) {      /* it is real now, and falls like anything else */
    float x, y; prize_at(&x, &y); y -= 10; sfx(S_PRIZE, 1); for (int i = 0; i < 26; i++) { float a = i * .2417f; bit(0, x, y - 4, fcos(a) * rnd(40, 110), fsin(a) * rnd(40, 110), rnd(.3f, .8f), i & 1 ? RGB(255, 212, 134) : RGB(255, 250, 226), 1); } int n = 2 + (s_deck > 5) + (s_deck > 11);
    switch (s_dust.prize) {
    case P_GEAR: give(s_dust.gear, x, y); break;
    case P_HEART: for (int i = 0; i < more_hearts(); i++) { give(W_MED, x + i * 7, y); } break;
    case P_BUNDLE: for (int i = 0; i < n * 2; i++) { Item *c = put(i & 1 ? MORER : MOREB, x, y); if (c) { c->state = 1; c->vx = (i - n + .5f) * 11; c->vy = -120 - (i & 3) * 14; } } break;
    case P_GEM: for (int i = 0; i < 3 + n; i++) { Item *c = put(BIG, x, y); if (c) { c->state = 1; c->vx = (i - (n + 2) * .5f) * 15; c->vy = -130 - (i & 1) * 24; } } break;
    case P_PET: { s_rescued++; s_petsnow++; sfx(S_COO, 1); if (h.hearts < 9) h.hearts++; for (int k = 0; k < 9; k++) bit(0, h.x, h.y - 16, rnd(-25, 25), rnd(-50, -20), .8f, RGB(255, 112, 144), 1); Item *m = put(PET, x, y); if (m) { m->state = 1; m->dir = 3; m->t = 1; m->vy = -170; } break; }      /* free, and it stays so: dir 3 is not to be picked up. Its heart is given here and now */
    case P_CARD: { Item *c = put(CARD, x, y); if (c) { c->vy = -170; c->t = 0; } s_find.card = 2; break; } } }
/* ------------------------------------------------ in play */
static void grains(float x, float y, int n, uint16_t a, uint16_t b) { for (int i = 0; i < n; i++) bit(0, x + rnd(-5, 5), y - rnd(0, 13), rnd(-34, 34), rnd(-46, 14), rnd(.4f, 1), i & 1 ? a : b, 1); }
/* the one sign that what you carry does nothing here: it goes to dust for a moment */
static void dust_sign(int asked) { if (s_dust.sign > .4f) return; s_dust.sign = asked ? .7f : 1.3f; sfx(S_DUST, asked ? .7f : 1); grains(h.x, h.y, asked ? 10 : 22, RGB(255, 212, 134), RGB(226, 146, 78)); }
static int carries_much(void) { return s_tool >= 0 || s_pack >= 0 || s_have & ~ALWAYS; }
static void dust_msg(int line) { s_dust.line = (uint8_t)line; s_dust.say = 4.2f; }
static void blocks_fall(void) { for (int k = 0; k < DR->n; k++) { float x, y; block_at(k, &x, &y); if (DR->b[k].side != s_flip) y = s_lh * T - y; if (block_there(k) > .3f) for (int i = 0; i < 9; i++) bit(0, x + rnd(-11, 11), y + rnd(0, 8), rnd(-14, 14), rnd(0, 40), rnd(.4f, 1), i & 1 ? RGB(226, 146, 78) : RGB(158, 84, 62), 1); } }
static void fire_step(float X, float Y);
static NOINL void dust_step(void) {      /* before the hero moves: once a step */
    if (!s_dust.what || s_lay) { s_inl = 0; s_onb = -1; return; } const DRoom *r = DR; float X, Y; lamp_at(&X, &Y); int alive = h.state != OUT && h.state != ENTER; float x0 = s_dust.x * T, y1 = du_y(0, 0), y0 = s_flip ? y1 - DROOMH : y1; int inside = h.x > x0 - 30 && h.x < x0 + DROOMW + 30 && h.y > y0 && h.y < y0 + DROOMH + 6;
    s_dust.wheel += STEP * (s_dust.state == DS_LOST || (s_dust.state == DS_WON && s_dust.t > 3) || s_dust.spent ? 0 : .32f + 2.2f * (s_dust.on > 0 && s_dust.on < 1)); if (s_dust.wheel > 6.2831853f) s_dust.wheel -= 6.2831853f; if (s_dust.say > 0 && s_toldt <= 0) s_dust.say -= STEP; if (s_dust.sign > 0) s_dust.sign -= STEP;
    if (s_dust.what == FIRE) { fire_step(X, Y); return; }
    int out = timed() && s_left <= 0; float to = s_dust.state == DS_ON || (s_dust.state == DS_WON && s_dust.t < 3); s_dust.on = toward(s_dust.on, to, STEP * 1.1f); s_dust.t += STEP;
    if (s_dust.state == DS_IDLE && inside && alive && !out && fabsf(h.x - X) < 104) { s_dust.state = DS_ON; s_dust.t = 0; s_dust.moves = 0; for (int i = 0; i < r->n; i++) s_dust.moves |= r->b[i].kind >= D_SLIDE; s_dust.clock = r->per * 16.f - 1.62f; sfx(S_LAMP, 1); dust_msg(1); }
    if (s_dust.state == DS_IDLE) { s_inl = 0; s_onb = -1; return; }
    /* the blocks: their round, and you on them */
    float ax = 0, ay = 0; int k = s_onb, ride = k >= 0 && h.state == FREE && h.ground && dust_up() && block_bears(k); if (ride) block_at(k, &ax, &ay); s_dust.clock += STEP; { float P = r->per * .25f; if (s_dust.clock >= P * 64) s_dust.clock -= P * 64; }
    if (ride) { float bx, by; block_at(k, &bx, &by); if (bx != ax) walk_x(bx - ax); if (by > ay || room(h.x, by, h.h)) h.y = by; }
    /* the copy runs ahead, at the beginning of a round, as long as you have not begun yourself; and again after a while */
    if (s_dust.state == DS_ON && s_dust.on >= 1 && !s_dust.lit) { float P = r->per * .25f, len = r->nrun / 4 / 15.f; if (s_dust.ghost == 0) s_dust.ghost = -.6f; if (s_dust.ghost < 0) { if (s_dust.ghost < -.01f) s_dust.ghost += STEP; else if (!s_dust.moves || fmodf(s_dust.clock, P) < STEP * 1.5f) s_dust.ghost = STEP; } else { float was = s_dust.ghost; s_dust.ghost += STEP; if (was < len && s_dust.ghost >= len) { const uint8_t *q = r->run + r->nrun - 4; float gy = du_y(q[1], 0); grains(du_x(q[0]), gy, 26, RGB(166, 248, 226), RGB(68, 192, 188)); sfx(S_DUST, .6f); if (!(s_dust.told & 1)) { s_dust.told |= 1; dust_msg(2); } } if (s_dust.ghost > len + 2.6f) s_dust.ghost = -.6f; } }
    /* the weak ones */
    for (int i = 0; i < r->n; i++) { if (r->b[i].kind != D_CRUMB) continue; float *t = &s_dust.bt[i]; int g = 0; if (s_dust.ghost > 0 && !s_dust.lit) { int f = (int)(s_dust.ghost * 15) * 4; if (f + 4 <= r->nrun) { float bx, by; block_at(i, &bx, &by); const uint8_t *q = r->run + f; g = fabsf(du_x(q[0]) - bx) < r->b[i].w * 6 + 3 && fabsf((q[3] >> 7 ? 0 : 1) * (du_y(q[1], 0) - (r->b[i].side == s_flip ? by : s_lh * T - by))) < 2.5f; } } float was = *t; if (*t > 0 || (s_onb == i && h.ground) || g) *t += STEP; if (was <= CRUMB_T && *t > CRUMB_T) { float bx, by; block_at(i, &bx, &by); if (r->b[i].side != s_flip) by = s_lh * T - by; for (int q = 0; q < 24; q++) bit(0, bx + rnd(-12, 12), by + rnd(0, 9), rnd(-16, 16), rnd(0, 50), rnd(.4f, .9f), q & 1 ? RGB(226, 146, 78) : RGB(255, 212, 134), 1); sfx(S_DUST, .8f); } if (*t >= CRUMB_BACK) *t = 0; }
    s_inl = s_dust.on >= .5f && alive && in_light(h.x, h.y - 7); static int8_t before; if (s_inl && !before && carries_much() && !(s_dust.told & 2)) { s_dust.told |= 2; dust_sign(0); } before = (int8_t)s_inl; if (s_inl) { if (s_small && grown()) s_small = 0, dust_sign(1); if (h.state == CLING || h.state == ZIP || (h.state == CLIMB && h.rope >= 0)) { h.state = FREE; h.rope = -1; h.cool = .3f; dust_sign(1); } }
    /* in the light only you and the dust are real */
    if (s_dust.on >= .5f) for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; int q = m->kind; if (!(q == BOMB || q == SHOT || q == GLOB || q == BOLT || q == FROST || q == HOOK || q == SAW || q == SWAPB || (q == RING && m->dir > 3)) || m->lay || !in_light(m->x, m->y - 4)) continue; m->kind = NONE; if (h.carry == i) h.carry = -1; for (int e = 0; e < 7; e++) bit(0, m->x, m->y - 4, rnd(-30, 30), rnd(-30, 20), rnd(.3f, .7f), e & 1 ? RGB(255, 212, 134) : RGB(226, 146, 78), 1); sfx(S_DUST, .6f); }
    if (s_dust.state != DS_ON) return;
    /* one after the other, and never off the dust in between */
    s_dust.off = h.ground && s_onb < 0 ? (uint8_t)(s_dust.off + (s_dust.off < 9)) : 0; int on = alive && h.state == FREE && h.ground ? s_onb : -1, broken = !s_inl || !alive || h.state != FREE || s_dust.off > 2 || out;
    if (s_dust.lit && broken) { if (s_dust.lit > 1 || out) { s_dust.state = DS_LOST; s_dust.t = 0; blocks_fall(); float px, py; prize_at(&px, &py); grains(px, py - 6, 24, RGB(255, 212, 134), RGB(158, 84, 62)); sfx(S_LOST, 1); dust_msg(4); s_inl = 0; s_onb = -1; } else { s_dust.lit = 0; s_dust.ghost = -1.2f; } return; }
    if (on == s_dust.lit && on >= 0) { if (!on) { if (s_dust.ghost > 0 && s_dust.ghost < r->nrun / 4 / 15.f) { int f = (int)(s_dust.ghost * 15) * 4; const uint8_t *q = r->run + (f + 4 > r->nrun ? r->nrun - 4 : f); grains(du_x(q[0]), du_y(q[1], 0), 20, RGB(166, 248, 226), RGB(68, 192, 188)); } s_dust.ghost = 0; for (int i = 1; i < r->n; i++) s_dust.bt[i] = 0; } static const float UP[NBLOCK] = { 1, 1.1225f, 1.4983f, 2, 2.245f, 2.9966f, 4 }; s_dust.litt[on] = 0; s_dust.lit++; sfx_up(S_LIT, 1, UP[on]); for (int i = 0; i < 9; i++) bit(0, h.x + rnd(-11, 11), h.y - 1, rnd(-8, 8), rnd(-44, -12), rnd(.3f, .7f), i & 1 ? RGB(255, 250, 226) : RGB(255, 212, 134), 1);
        if (s_dust.lit == r->n) { s_dust.state = DS_WON; s_dust.t = 0; prize_out(); dust_msg(3); } }
    for (int i = 0; i < r->n; i++) if (i < s_dust.lit) s_dust.litt[i] += STEP; }
/* ------------------------------------------------ FIRE. A little present: five sparks go up over dark water, and A lights each one. In the ring it opens wide, outside it small, and left alone it opens small by itself. Nothing can be lost */
#define SPARK0 1.1f      /* the first goes up; one after another; how long it climbs to the ring */
#define SPARKN 2.3f
#define SPARKUP 1.25f
#define SHOW_T (SPARK0 + 5 * SPARKN + 2.6f)
static void fire_gems(int n, float X) { for (int i = 0; i < n; i++) { Item *c = put(COIN, X + (s_dust.mir ? -1 : 1) * rnd(26, 60), du_y(DR->my * T, 0) - rnd(20, 34)); if (c) { c->state = 1; c->vx = rnd(-20, 20); c->vy = rnd(-60, 0); } } }
static void fire_end(float X) { if (s_dust.state != DS_SHOW) return; s_dust.state = DS_IDLE; s_dust.say = 0; if (s_dust.shots) { s_dust.spent = 1; fire_gems(s_dust.good, X); sfx(S_PRIZE, .8f); } }
static void bloom(int k, int q) { if (s_dust.burst[k] > 0) return; s_dust.burst[k] = .001f; s_dust.qual[k] = (uint8_t)q; s_dust.shots++; s_dust.good += (uint8_t)(q == 2 ? 3 + (k == 4) * 2 : q ? 2 : 1); static const float UP[5] = { 1, 1.4983f, 1.3348f, 2, .5f }; sfx_up(q ? S_BLOOM : S_BLOOM2, q == 2 ? 1 : .8f, UP[k]); }
static NOINL void fire_step(float X, float Y) {
    (void)Y; s_onb = -1; s_dust.on = toward(s_dust.on, s_dust.state == DS_SHOW, STEP * 1.1f); s_inl = s_dust.state == DS_SHOW; if (!s_inl) { for (int k = 0; k < 5; k++) if (s_dust.burst[k] > 0) s_dust.burst[k] += STEP; return; }
    s_dust.t += STEP; if (h.state != FREE || !h.ground || fabsf(h.x - X) > 44 || s_flip || (timed() && s_left <= 0)) { fire_end(X); return; } int hit = s_dust.spark; s_dust.spark = 0;
    for (int k = 0; k < 5; k++) { float t = s_dust.t - SPARK0 - k * SPARKN; if (s_dust.burst[k] > 0) { s_dust.burst[k] += STEP; continue; } if (t < 0) continue; if (t < STEP * 1.5f) sfx(S_RISE, 1); if (hit && t > .3f) { float e = fabsf(t - SPARKUP); bloom(k, e < .1f ? 2 : e < .22f ? 1 : 0); hit = 0; } else if (t > SPARKUP + .42f) bloom(k, 0); }
    if (s_dust.t > SHOW_T) fire_end(X); }
/* UP at the machine begins it; then A is the spark, and B or a step to the side is the end of it. 1: the buttons are taken */
static int fire_at(void) { if (s_dust.what != FIRE || s_dust.spent || s_flip || s_lay || s_dust.state != DS_IDLE) return 0; float X, Y; lamp_at(&X, &Y); return fabsf(h.x - X - (s_dust.mir ? -18 : 18)) < 22 && fabsf(h.y - Y - LENS) < 3; }
static int fire_begin(void) { if (!fire_at() || h.carry >= 0) return 0; s_dust.state = DS_SHOW; s_dust.t = 0; s_dust.good = s_dust.shots = s_dust.spark = 0; memset(s_dust.burst, 0, sizeof s_dust.burst); h.vx = 0; h.face = s_dust.mir ? -1 : 1; sfx(S_LAMP, 1); dust_msg(5); return 1; }
static int fire_keys(const MoteInput *i) { if (s_dust.state != DS_SHOW || s_dust.what != FIRE) return 0; if (mote_just_pressed(i, MOTE_BTN_A)) s_dust.spark = 1; float X, Y; lamp_at(&X, &Y); if (mote_just_pressed(i, MOTE_BTN_B) || mote_just_pressed(i, MOTE_BTN_LEFT) || mote_just_pressed(i, MOTE_BTN_RIGHT)) fire_end(X); in.mx = in.my = 0; in.jump = in.up = 0; h.want = 0; return 1; }
#ifdef MOTE_HOST
/* for films and pictures: goes the way by itself. BW_DPLAY="phase,dir,run,hold,air;..." one for each jump, as design/dust_test.c prints them; BW_DWAIT: seconds before it begins; it goes to the mark before the machine first */
static void dust_pilot(void) {
    if (getenv("BW_DSHOW") && s_dust.what == FIRE) { static float w; static int done; w += STEP; if (s_dust.state == DS_IDLE && !done && w > .8f) { done = fire_begin(); return; } float off[5] = { 0 }; sscanf(getenv("BW_DSHOW"), "%f,%f,%f,%f,%f", off, off + 1, off + 2, off + 3, off + 4); for (int q = 0; q < 5; q++) { float t = s_dust.t - SPARK0 - q * SPARKN - SPARKUP - off[q]; if (t >= 0 && t < STEP * 1.01f) s_dust.spark = 1; } return; }      /* the firework: how early or late each spark is lit */
    static int st, k, i; static float hold_; const char *e = getenv("BW_DPLAY"); if (!e || s_dust.what != WAY || s_dust.on < 1 || (s_dust.state != DS_ON && s_dust.state != DS_WON)) return; if (s_dust.state == DS_WON) { if (st < 9) { st = 9; in.mx = 0; in.jump = 0; } return; } hold_ += STEP; float X, Y; lamp_at(&X, &Y); int d0 = s_dust.mir ? -1 : 1; in.jump = 0; h.want = h.want > 0 ? h.want : 0;
    if (st == 0) { if (hold_ < (getenv("BW_DWAIT") ? atof(getenv("BW_DWAIT")) : 0)) return; float q = X + d0 * 28 - h.x; in.mx = fabsf(q) < .5f ? 0 : q > 0 ? 1 : -1; if (fabsf(q) < .8f) h.x = X + d0 * 28; if (fabsf(q) < .8f && fabsf(h.vx) < 1) { st = 1; i = 0; } return; }
    float p[5] = { 0 }; const char *c = e; for (int n = 0; n < k && c; n++) { c = strchr(c, ';'); if (c) c++; } if (!c || !*c) return; sscanf(c, "%f,%f,%f,%f,%f", p, p + 1, p + 2, p + 3, p + 4);
    if (st == 1) { in.mx = 0; if (!h.ground || fabsf(h.vx) > 1) return; if (p[0] >= 0 && fabsf(fmodf(s_dust.clock, DR->per * .25f) - p[0]) > STEP * .6f) return; st = 2; i = 0; }
    int d = (int)p[1] * d0; if (i < p[2]) in.mx = (int8_t)d; else { int a = i - (int)p[2]; in.mx = (int8_t)(a < p[4] ? d : 0); in.jump = a < p[3]; if (!a) h.want = .12f; if (a > 6 && h.ground && s_onb == k) { st = 1; k++; in.jump = 0; in.mx = 0; } } i++; }
#endif
