/* Replays. While a match goes on, the last eight seconds are kept as positions, thirty times a second. After a goal they are shown by themselves (A, B or MENU skips them), and the pause menu shows them whenever the player likes.
 * A replay puts old positions where the picture looks for them and puts everything back afterwards, so it cannot change the match. */
#define RPN 240
#define RPK 16.f      /* steps to a pixel */
#define RPOFF (-32768)
enum { RF_CUT = 1, RF_GOAL = 2, RF_FIRE = 4, RF_DOG = 8, RF_DOGL = 16 };
enum { RS_KICK = 1, RS_SHOT = 2, RS_POST = 4, RS_NET = 8, RS_SAVE = 16 };
typedef struct { int16_t x, y; uint16_t at; } RpMan;      /* at: picture, and how far off the grass from bit 10 */
typedef struct { int16_t x, y, z, dx, dy; int8_t owner; uint8_t fl, snd, gt, odd; RpMan m[NP]; } RpF;
static RpF s_rpf[RPN]; static int s_rpn, s_rpshot, s_rpgoal, s_rpdone, s_rpsnd, s_rpgap; static float s_rpacc;
static struct { int menu, stop, slow, close, out, last, end; float t, wipe, since, slowat; } RP;
static struct { float px[NP], py[NP], pfy[NP], cx, cy, gt, flash; Ball b; int state, owner, ox, oy, fireb; uint8_t on, mine; float dx, dy, dvx, froze[2], ghost[2]; } RB;
#define RPO (s_rpn > RPN ? s_rpn - RPN : 0)      /* the oldest one still there */
#define RPF(i) (&s_rpf[(i) % RPN])
static void rp_clear(void) { s_rpn = s_rpsnd = 0; s_rpshot = s_rpgoal = -1; s_rpdone = 0; s_rpgap = 1; s_rpacc = 0; s_rpon = 0; }
static void rp_event(int e) { if (s_rpon) return; s_rpsnd |= e == E_KICK ? RS_KICK : e == E_SHOT ? RS_SHOT : e == E_POST ? RS_POST : e == E_NET ? RS_NET : e == E_SAVE ? RS_SAVE : e == E_HEAD ? RS_KICK : 0; if (e == E_SHOT || e == E_HEAD) s_rpshot = s_rpn; if (e == E_GOAL) s_rpgoal = s_rpn; }
static void rp_record(float dt) {
    if ((s_rpacc += dt) < .0325f) return; s_rpacc = fmaxf(0, s_rpacc - 1 / 30.f); if ((G.state == ST_SETUP && G.t > .2f) || (G.state == ST_TAKE && G.t > .3f) || (G.state >= ST_BREAK && G.t > .5f)) { s_rpgap = 1; return; }      /* nobody wants to see them walk back */
    RpF *f = RPF(s_rpn); f->x = (int16_t)(B.x * ZOOM * RPK); f->y = (int16_t)(B.y * ZOOM * RPK); f->z = (int16_t)cl(B.z * ZOOM * RPK, 0, 32000); f->owner = (int8_t)G.owner; f->snd = (uint8_t)s_rpsnd; s_rpsnd = 0;
    if (s_rpn) { const RpF *o = RPF(s_rpn - 1); if (abs(o->x - f->x) + abs(o->y - f->y) > 26 * RPK) s_rpgap = 1; } f->fl = (uint8_t)((s_rpgap ? RF_CUT : 0) | (G.state == ST_GOAL ? RF_GOAL : 0) | (s_fireb ? RF_FIRE : 0) | (s_dogg.on ? RF_DOG : 0) | (s_dogg.vx < 0 ? RF_DOGL : 0)); s_rpgap = 0;
    f->gt = (uint8_t)cl(G.t * 60, 0, 255); f->odd = (uint8_t)((s_froze[0] > 0) | (s_froze[1] > 0) << 1 | (s_ghost[0] > 0) << 2 | (s_ghost[1] > 0) << 3); f->dx = (int16_t)(s_dogg.x * ZOOM * RPK); f->dy = (int16_t)(s_dogg.y * ZOOM * RPK);
    for (int i = 0; i < NP; i++) { const Shown *s = &s_man[i]; f->m[i] = (RpMan){ s->on ? (int16_t)(P[i].x * ZOOM * RPK) : RPOFF, (int16_t)(P[i].y * ZOOM * RPK), (uint16_t)(s->at | (s->lift < 0 ? 0 : s->lift > 63 ? 63 : s->lift) << 10) }; } s_rpn++; }
static void rp_save(void) { for (int i = 0; i < NP; i++) { RB.px[i] = P[i].x; RB.py[i] = P[i].y; RB.pfy[i] = P[i].fy; } RB.b = B; RB.state = G.state; RB.owner = G.owner; RB.gt = G.t; RB.cx = s_cx; RB.cy = s_cy; RB.ox = s_ox; RB.oy = s_oy; RB.fireb = s_fireb; RB.flash = s_flash; RB.on = s_dogg.on; RB.dx = s_dogg.x; RB.dy = s_dogg.y; RB.dvx = s_dogg.vx; for (int t = 0; t < 2; t++) { RB.froze[t] = s_froze[t]; RB.ghost[t] = s_ghost[t]; } }
static void rp_sort(void) { for (int i = 0; i < NP; i++) s_ord[i] = (uint8_t)i; for (int i = 1; i < NP; i++) { const uint8_t v = s_ord[i]; int j = i; while (j && P[s_ord[j - 1]].y > P[v].y) { s_ord[j] = s_ord[j - 1]; j--; } s_ord[j] = v; } }
static void rp_back(void) { for (int i = 0; i < NP; i++) { P[i].x = RB.px[i]; P[i].y = RB.py[i]; P[i].fy = RB.pfy[i]; } B = RB.b; G.state = RB.state; G.owner = RB.owner; G.t = RB.gt; s_cx = RB.cx; s_cy = RB.cy; s_ox = RB.ox; s_oy = RB.oy; s_fireb = RB.fireb; s_flash = RB.flash; s_dogg.on = RB.on; s_dogg.x = RB.dx; s_dogg.y = RB.dy; s_dogg.vx = RB.dvx; for (int t = 0; t < 2; t++) { s_froze[t] = RB.froze[t]; s_ghost[t] = RB.ghost[t]; } rp_sort(); men_place(); }
static void rp_ball(float t, float *x, float *y) { const int i = (int)t; const RpF *a = RPF(i), *b = i + 1 < s_rpn && !(RPF(i + 1)->fl & RF_CUT) ? RPF(i + 1) : a; const float f = t - i; *x = (a->x + (b->x - a->x) * f) / RPK; *y = (a->y + (b->y - a->y) * f) / RPK; }
static void rp_show(float t) {      /* the match as it was at picture t */
    const int i = (int)t; const RpF *a = RPF(i), *b = i + 1 < s_rpn && !(RPF(i + 1)->fl & RF_CUT) ? RPF(i + 1) : a; const float f = t - i, k = 1 / (ZOOM * RPK); const RpF *n = f < .5f ? a : b;
    for (int j = 0; j < NP; j++) { const RpMan *p = &a->m[j], *q = &b->m[j]; Shown *s = &s_man[j]; if (p->x == RPOFF) { s->on = 0; continue; } if (q->x == RPOFF) q = p; const float x = p->x + (q->x - p->x) * f, y = p->y + (q->y - p->y) * f, l = (p->at >> 10) + ((q->at >> 10) - (p->at >> 10)) * f; const uint16_t at = n->m[j].at & 1023;
        *s = (Shown){ (int16_t)floorf(x / RPK + .5f), (int16_t)floorf(y / RPK + .5f), at, (int8_t)(l + .5f), 1 }; P[j].x = x * k; P[j].y = y * k; P[j].fy = sinf((at & 7) * .785398f); }
    B.x = (a->x + (b->x - a->x) * f) * k; B.y = (a->y + (b->y - a->y) * f) * k; B.z = (a->z + (b->z - a->z) * f) * k; B.vx = (b->x - a->x) * k * 30; B.vy = (b->y - a->y) * k * 30; G.owner = a->owner; G.state = a->fl & RF_GOAL ? ST_GOAL : ST_PLAY; G.t = a->gt / 60.f + f / 30; s_fireb = (a->fl & RF_FIRE) != 0; s_flash = 0;
    s_dogg.on = (a->fl & RF_DOG) != 0; s_dogg.x = (a->dx + (b->dx - a->dx) * f) * k; s_dogg.y = (a->dy + (b->dy - a->dy) * f) * k; s_dogg.vx = a->fl & RF_DOGL ? -1 : 1; for (int q = 0; q < 2; q++) { s_froze[q] = a->odd >> q & 1; s_ghost[q] = a->odd >> (2 + q) & 1; } rp_sort();
    float x = 0, y = 0, w = 0; int lo = i, hi = i; while (lo > RPO && lo > i - 9 && !(RPF(lo)->fl & RF_CUT)) lo--; while (hi + 1 < s_rpn && hi < i + 14 && !(RPF(hi + 1)->fl & RF_CUT)) hi++;      /* the camera knows what comes next, so it glides */
    for (int j = lo; j <= hi; j++) { const float d = j - t, g = d < 0 ? 1 + d / 11 : 1 - d / 16; if (g <= 0) continue; x += RPF(j)->x / RPK * g; y += RPF(j)->y / RPK * g; w += g; } float bx, by; rp_ball(t, &bx, &by); if (w > 0) { x /= w; y /= w; } else { x = bx; y = by; }
    if (RP.close) { x = x * .3f + bx * .7f; y = y * .3f + by * .7f - B.z * ZOOM * .7f - 2; } else { const float in = cl((fabsf(by) - (VHY - 125)) / 50, 0, 1), g = by < 0 ? fmaxf(-VHY + 35, by - 42) : fminf(VHY - 30, by + 44); y += (g - y) * in; x += (cl(x * .75f, bx - 46, bx + 46) - x) * in; }      /* near a goal: ball and goal in one picture */
    x = cl(x, -(VHX + EDGE + 8 - 64), VHX + EDGE + 8 - 64); y = cl(y, -(VHY + EDGE + 28 - 64), VHY + EDGE + 14 - 64); s_cx = x; s_cy = y; s_ox = 64 - (int)floorf(x + .5f); s_oy = 70 - (int)floorf(y + .5f); }
static int rp_any(void) { return s_rpn - RPO > 20; }
#define WIPE .24f
static void rp_goal(void) {      /* after a goal: from the build-up, slowly from the shot on */
    int g = s_rpgoal, s = s_rpshot; if (g < 0 || g >= s_rpn || g - RPO < 20) return; if (s < 0 || s < g - 45) s = g - 18; int from = s - 60; if (from < g - 130) from = g - 130; if (from < RPO + 1) from = RPO + 1; for (int i = g; i > from; i--) if (RPF(i)->fl & RF_CUT) { from = i; break; }
    memset(&RP, 0, sizeof RP); RP.t = (float)from; RP.end = g + 20 < s_rpn - 1 ? g + 20 : s_rpn - 1; RP.slowat = (float)(s - 5); RP.last = from - 1; RP.wipe = WIPE; s_rpon = 1; }      /* 1: the picture is being covered; 2: the replay */
static void rp_menu(void) { memset(&RP, 0, sizeof RP); RP.menu = 1; RP.t = (float)RPO; RP.end = s_rpn - 1; RP.last = RPO - 1; rp_save(); s_rpon = 2; RP.wipe = WIPE; rp_show(RP.t); }
static void rp_sounds(int i, float slow) { const int s = RPF(i)->snd; const float p = slow < .9f ? .72f : 1, v = .55f; if (s & RS_SHOT) clip(&shot1_snd, v, p, .1f, 0); else if (s & RS_KICK) clip(&kick2_snd, v * .6f, p, .2f, 0); if (s & RS_POST) clip(&post_snd, v, p, 0, 0); if (s & RS_NET) clip(&netting_snd, v, p, 0, 0); if (s & RS_SAVE) clip(&shot1_snd, v * .7f, p * .8f, .5f, 0); }
static float s_rpopen;      /* the live picture comes back */
static void rp_tick(float dt) {
    const MoteInput *in = IN_(); const int a = mote_just_pressed(in, MOTE_BTN_A), b = mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU); s_time += dt; RP.since += dt; if (RP.wipe > 0) RP.wipe -= dt;
    if (s_rpon == 1) { if (RP.wipe <= 0) { rp_save(); s_rpon = 2; RP.wipe = WIPE; rp_show(RP.t); } return; }
    if (RP.out) { if (RP.wipe <= 0) { rp_back(); s_rpon = 0; s_rpopen = WIPE; if (!RP.menu && G.state == ST_GOAL) G.t = 3.41f; } return; }
    float v = 1;
    if (RP.menu) { const int l = mote_pressed(in, MOTE_BTN_LEFT), r = mote_pressed(in, MOTE_BTN_RIGHT); if (b) { rp_back(); s_rpon = 0; s_rpopen = 0; return; } if (a) { if (RP.t >= RP.end - .01f) { RP.t = (float)RPO; RP.last = RPO - 1; RP.stop = 0; } else RP.stop ^= 1; } if (mote_just_pressed(in, MOTE_BTN_LB)) RP.slow ^= 1; if (mote_just_pressed(in, MOTE_BTN_RB)) RP.close ^= 1; if (a || l || r || mote_just_pressed(in, MOTE_BTN_LB) || mote_just_pressed(in, MOTE_BTN_RB)) RP.since = fminf(RP.since, 2);
        v = RP.slow ? .35f : 1; if (l || r) { v = (r ? 1 : -1) * (RP.stop ? .35f : 1.6f); } else if (RP.stop) v = 0; }
    else { v = RP.t >= RP.slowat ? .38f : .95f; if (a || b) { RP.out = 1; RP.wipe = WIPE; return; } }
    RP.t = cl(RP.t + v * dt * 30, (float)RPO, (float)RP.end); if (v > 0) { while (RP.last < (int)RP.t) rp_sounds(++RP.last, v); } else if (v < 0) RP.last = (int)RP.t; rp_show(RP.t); if (!RP.menu && RP.t >= RP.end) { RP.out = 1; RP.wipe = WIPE; } }
static void rp_wipe(uint16_t *fb, float k, int cover) {      /* a slanted sheet in the colours of the side that scored goes across; k 0 to 1 */
    const int t = G.scorer >= 0 ? TEAM(G.scorer) : 0; const uint16_t A = s_wear[t][0], C = RGB(24,30,74); const int f = (int)(k * 210) - 8; for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { const int u = x + (127 - y) / 2, d = cover ? f - u : u - f; if (d >= 0) fb[y * 128 + x] = d < 4 ? RGB(255,226,90) : d < 7 ? RGB(236,112,40) : ((u >> 4) & 1) ? A : C; } }
static void rp_twice(uint16_t *fb) {      /* the middle of the picture, twice as large */
    uint16_t q[64]; for (int n = 0; n < 128; n++) { const int y = n < 64 ? n : 191 - n; memcpy(q, fb + (32 + y / 2) * 128 + 32, sizeof q); for (int x = 0; x < 128; x++) fb[y * 128 + x] = q[x >> 1]; } }
static void rp_draw(uint16_t *fb) {
    if (s_rpon == 1) { hud(fb); rp_wipe(fb, 1 - fmaxf(0, RP.wipe) / WIPE, 1); return; } if (RP.close) rp_twice(fb);
    const MoteFont *f = mote->ui_font(MOTE_FONT_MED); const char *w = RP.menu && RP.stop ? "STOPPED" : "REPLAY"; const int n = mote_fontw(f, w) + 17; for (int j = 0; j < 13; j++) for (int i = 0; i < n - j / 2; i++) ink(fb, i, j, j == 12 ? RGB(8,10,28) : mixc(RGB(40,50,104), RGB(18,22,58), j * 2)); if (RP.stop || ((int)(s_time * 2.5f) & 1)) for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (i * i + j * j < 7) ink(fb, 6 + i, 6 + j, RGB(255,70,60)); mote->text_font(fb, f, w, 12, 0, 0xffff);
    if (RP.menu) { const int x = 4 + (int)((RP.t - RPO) * 119 / fmaxf(1, RP.end - RPO)); const int say_ = RP.since < 3.5f || RP.stop; if (say_) { shade(fb, 0, 96, 128, 32, 21); say(fb, MOTE_FONT_MED, RP.stop ? "A: PLAY  </>: MOVE" : "A: STOP  LB: SLOW", 64, 97, 0xffff); say(fb, MOTE_FONT_MED, "RB: CLOSER  B: BACK", 64, 109, 0xffff); } for (int i = 4; i < 124; i++) for (int j = 0; j < 3; j++) ink(fb, i, 123 + j, i <= x ? RGB(255,214,74) : RGB(50,58,96)); for (int j = -1; j < 4; j++) for (int i = -1; i < 2; i++) ink(fb, x + i, 123 + j, 0xffff); if (s_rpgoal >= RPO && s_rpgoal < s_rpn) { const int g = 4 + (int)((s_rpgoal - RPO) * 119 / fmaxf(1, RP.end - RPO)); for (int j = -3; j < 0; j++) for (int i = -1; i < 2; i++) ink(fb, g + i, 123 + j, RGB(255,90,70)); } }
    else { const char *s = "A: SKIP"; const int k = mote_fontw(f, s); shade(fb, 128 - k - 7, 115, k + 7, 13, 18); mote->text_font(fb, f, s, 128 - k - 3, 115, 0xffff); if (G.scorer >= 0) { char q[24]; snprintf(q, sizeof q, "%s", NAMES[who_(G.scorer) / 11][who_(G.scorer) % 11]); tag_(fb, q, 115, P[G.scorer].star ? RGB(255,226,90) : RGB(210,220,240), P[G.scorer].star); } }
    if (RP.wipe > 0) rp_wipe(fb, 1 - RP.wipe / WIPE, RP.out); }
