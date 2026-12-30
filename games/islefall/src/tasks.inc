/* ------------------------------------------------------------ reasons to play again:
   three small tasks a match, a part for your weapon after each circle, clothes and starting weapons to earn */
enum { T_OUT, T_OUTGUN, T_OUTFAR, T_HEAD, T_CHEST, T_PLACES, T_LAND, T_TOP, T_CIRCLE, T_BUILD, T_GATHER, T_HEAL };
typedef struct { uint8_t kind, arg, need, have, done; } Task; static Task s_task[3]; static uint16_t s_visited;
static const uint8_t STARS[NOUTFIT] = { 0, 2, 4, 7, 10, 14, 18, 23, 28, 34, 40, 50 };
#define NSTART 6
static const struct { uint8_t gun; const char *how; } START[NSTART] = { { IT_PISTOL, "" }, { IT_SMG, "3 OUTS IN ONE MATCH" }, { IT_SHOTGUN, "REACH THE LAST 5" }, { IT_REVOLVER, "WIN A MATCH" }, { IT_CROSSBOW, "WIN ON ALL 3 ISLANDS" }, { IT_BURST, "WIN WITH HARD BOTS" } };
static int cloth_open(int k) { return s_sv.tasks >= STARS[k] || (s_sv.open >> k & 1); }
static int start_open(int k) { return !k || (s_sv.open >> (16 + k) & 1); }
static const char *s_new; static char s_newb[28]; static int s_got, s_newg;                  /* what this match has opened */
static void task_text(const Task *t, char *b) {
    char n[10]; fmt_num(n, t->need); b[0] = 0;
    switch (t->kind) {
    case T_OUT: strcpy(b, "GET "); strcat(b, n); strcat(b, " ENEMIES OUT"); break;
    case T_OUTGUN: strcpy(b, "1 OUT WITH A "); strcat(b, GUN[t->arg].name); break;
    case T_OUTFAR: strcpy(b, "1 OUT FROM 30 M AWAY"); break;
    case T_HEAD: strcpy(b, "HIT "); strcat(b, n); strcat(b, " HEADS"); break;
    case T_CHEST: strcpy(b, "OPEN "); strcat(b, n); strcat(b, " CHESTS"); break;
    case T_PLACES: strcpy(b, "VISIT "); strcat(b, n); strcat(b, " NAMED PLACES"); break;
    case T_LAND: strcpy(b, "LAND AT "); strcat(b, PLACE[t->arg].name); break;
    case T_TOP: strcpy(b, "REACH THE LAST "); fmt_num(n, t->arg); strcat(b, n); break;
    case T_CIRCLE: strcpy(b, "OUTLAST "); strcat(b, n); strcat(b, " CIRCLES"); break;
    case T_BUILD: strcpy(b, "BUILD "); strcat(b, n); strcat(b, " PIECES"); break;
    case T_GATHER: strcpy(b, "GATHER "); strcat(b, n); strcat(b, " MATERIALS"); break;
    case T_HEAL: strcpy(b, "HEAL OR SHIELD TWICE"); break; }
}
static void tasks_new(void) {                               /* one about fighting, one about getting about, one about making do */
    static const uint8_t G[4] = { IT_PISTOL, IT_SMG, IT_RIFLE, IT_SHOTGUN }; memset(s_task, 0, sizeof s_task); s_visited = 0; s_new = 0; s_got = 0; s_newg = 0; int k = rnd() % 4;
    s_task[0] = k == 0 ? (Task){ T_OUT, 0, (uint8_t)(2 + rnd() % 2), 0, 0 } : k == 1 ? (Task){ T_OUTGUN, G[rnd() % 4], 1, 0, 0 } : k == 2 ? (Task){ T_OUTFAR, 0, 1, 0, 0 } : (Task){ T_HEAD, 0, 3, 0, 0 };
    k = rnd() % 5; s_task[1] = k == 0 ? (Task){ T_CHEST, 0, 2, 0, 0 } : k == 1 ? (Task){ T_PLACES, 0, 3, 0, 0 } : k == 2 ? (Task){ T_LAND, (uint8_t)(rnd() % NPLACE), 1, 0, 0 } : k == 3 ? (Task){ T_TOP, 10, 1, 0, 0 } : (Task){ T_CIRCLE, 0, 2, 0, 0 };
    k = rnd() % 3; s_task[2] = k == 0 ? (Task){ T_BUILD, 0, 6, 0, 0 } : k == 1 ? (Task){ T_GATHER, 0, 60, 0, 0 } : (Task){ T_HEAL, 0, 2, 0, 0 };
}
static void task_add(int kind, int arg, int n) {
    if (s_st != G_DROP && s_st != G_PLAY) return;
    for (int i = 0; i < 3; i++) { Task *t = &s_task[i]; if (t->kind != kind || t->done) continue; if ((kind == T_OUTGUN || kind == T_LAND) && t->arg != arg) continue; if (kind == T_TOP && arg > t->arg) continue;
        int h = t->have + n; if (h < t->need) { t->have = (uint8_t)h; continue; } t->have = t->need; t->done = 1; s_sv.tasks++; s_got++; static char m[44]; char b[34]; task_text(t, b); strcpy(m, "DONE: "); strcat(m, b); hud_msg(m, 2.6f); sfx(SX_TASK, 1); }
}
void ev_out(int gun, float dist) { task_add(T_OUT, 0, 1); if (IS_GUN(gun)) task_add(T_OUTGUN, gun, 1); if (dist >= 30) task_add(T_OUTFAR, 0, 1); if (ME->kills >= 3) s_sv.open |= 1u << 17; }
void ev_head(void) { task_add(T_HEAD, 0, 1); }
void ev_chest(void) { task_add(T_CHEST, 0, 1); }
void ev_gather(int n) { task_add(T_GATHER, 0, n); }
void ev_heal(void) { task_add(T_HEAL, 0, 1); }
static void tasks_tick(void) {
    static float w; w -= g_dt; if (w > 0 || ME->st != A_GROUND) return; w = 0.4f; task_add(T_TOP, g_alive, 1); if (g_alive <= 5) s_sv.open |= 1u << 18;
    for (int i = 0; i < NPLACE; i++) if (dist2d(ME->pos, v3(PLACE[i].x, 0, PLACE[i].z)) < PLACE[i].r && !(s_visited >> i & 1)) { if (!s_visited) task_add(T_LAND, i, 1); s_visited |= (uint16_t)(1u << i); task_add(T_PLACES, 0, 1); }
    if (!(s_visited & 0x8000)) s_visited |= 0x8000;          /* where you touch down counts as landing there, a later walk does not */
}
/* what was opened between two moments, in words */
static void opened(uint32_t open0, int stars0) {
    int k = -1; for (int i = 1; i < NSTART; i++) if ((s_sv.open & ~open0) >> (16 + i) & 1) k = i;
    if (k > 0) { strcpy(s_newb, "NEW START: "); strcat(s_newb, GUN[START[k].gun].name); s_new = s_newb; s_newg = START[k].gun; return; }
    for (int i = 1; i < NOUTFIT; i++) if (stars0 < STARS[i] && s_sv.tasks >= STARS[i] && !(open0 >> i & 1)) { strcpy(s_newb, "NEW CLOTHES: "); strcat(s_newb, OUTFIT[i].name); s_new = s_newb; }
}
static void star(uint16_t *fb, int x, int y, int on) {
    static const uint8_t S[7] = { 0x08, 0x08, 0x7F, 0x3E, 0x1C, 0x36, 0x22 }; for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (S[j] >> i & 1) { int o = (y + j) * 128 + x + i; fb[o + 129] = RGB(16, 18, 26); } for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (S[j] >> i & 1) fb[(y + j) * 128 + x + i] = on ? RGB(255, 206, 70) : RGB(96, 100, 112);
}
static void tasks_draw(uint16_t *fb, int y) {
    char b[34], n[10]; for (int j = y - 2; j < y + 29 && j < 128; j++) for (int i = 0; i < 128; i++) fb[j * 128 + i] = scale565(fb[j * 128 + i], 12);
    for (int i = 0; i < 3; i++) { const Task *t = &s_task[i]; star(fb, 5, y + i * 9, t->done); task_text(t, b); if (!t->done && t->need > 1) { strcat(b, "  "); strcat(b, fmt_num(n, t->have)); strcat(b, "/"); strcat(b, fmt_num(n, t->need)); } hud_text(fb, 16, y + 1 + i * 9, t->done ? 1 : 3, b); }
}
/* ------------------------------------------------------------ parts: the match stands still while you choose */
enum { PT_MAG, PT_LOAD, PT_BARREL, PT_ROUNDS, PT_TRIGGER, PT_STOCK, PT_SILENCER, NPART };
static const char *const PT[NPART][2] = { { "BIG MAGAZINE", "HALF AS MANY ROUNDS MORE" }, { "QUICK LOADER", "RELOADS 40% FASTER" }, { "LONG BARREL", "REACHES 30% FURTHER" }, { "HEAVY ROUNDS", "HITS 12% HARDER" }, { "LIGHT TRIGGER", "FIRES 15% FASTER" }, { "STEADY STOCK", "SHOTS SPREAD HALF AS MUCH" }, { "SILENCER", "ONLY THE NEAREST HEAR YOU" } };
static uint8_t s_offer[3]; static int s_pick, s_pickn, s_pcur; static float s_pt_;
void part_due(void) { if (ME->st == A_GROUND) { s_pickn++; task_add(T_CIRCLE, 0, 1); } }
static int part_wait(const MoteInput *in, float dt) {       /* never in the middle of a fight; 1 while the choice is open */
    if (!s_pick) { static float calm; int busy = ME->st != A_GROUND || ME->target >= 0 || mote_pressed(in, MOTE_BTN_B) || mote_pressed(in, MOTE_BTN_RB); for (int i = 0; i < 4; i++) busy |= g_threat[i].t > 0; calm = busy ? 0 : calm + dt; if (!s_pickn || calm < 1.0f || s_st != G_PLAY) return 0;
        s_pickn--; int n = 0; uint8_t f[NPART]; for (int i = 0; i < NPART; i++) if (!(g_parts >> i & 1)) f[n++] = (uint8_t)i; if (n < 3) return 0; for (int i = 0; i < 3; i++) { int j = i + (int)(rnd() >> 5) % (n - i); uint8_t t = f[i]; f[i] = f[j]; f[j] = t; s_offer[i] = f[i]; }
        s_pick = 1; s_pcur = 1; s_pt_ = 0; calm = 0; sfx(SX_CHEST, 0.8f); }
    s_pt_ += dt; int d = mote_just_pressed(in, MOTE_BTN_RIGHT) - mote_just_pressed(in, MOTE_BTN_LEFT); if (d) { s_pcur = (s_pcur + 3 + d) % 3; sfx(SX_CLICK, 0.5f); }
    if (mote_just_pressed(in, MOTE_BTN_A) && s_pt_ > 0.4f) { g_parts |= (uint8_t)(1u << s_offer[s_pcur]); s_pick = 0; hud_msg(PT[s_offer[s_pcur]][0], 1.6f); sfx(SX_TAKEGUN, 1); }
    return 1;
}
static void part_draw(uint16_t *fb) {                         /* the three to choose from, and your weapon with the one you are looking at fitted to it */
    const uint16_t *dep = (const uint16_t *)g_api->depth_buffer(); for (int i = 0; i < 128 * 128; i++) if (!dep || dep[i] < 9000 || i < 50 * 128 || i > 93 * 128) fb[i] = scale565(fb[i], 7);
    hud_bigtext(fb, MOTE_FONT_MED, 3, RGB(240, 206, 110), "TAKE A PART");
    for (int i = 0; i < 3; i++) { int x = 1 + i * 42, on = i == s_pcur; g_api->draw_rect(fb, x, 17, 42, 32, on ? RGB(62, 68, 76) : RGB(28, 30, 36), 1, 0, 128); if (on) g_api->draw_rect(fb, x, 17, 42, 32, RGB(236, 232, 218), 0, 0, 128); ppic_draw(fb, s_offer[i], x + 1, 19, !on); }
    hud_bigtext(fb, MOTE_FONT_MED, 87, 0xFFFF, PT[s_offer[s_pcur]][0]); hud_textc(fb, 64, 103, 3, PT[s_offer[s_pcur]][1]); hud_textc(fb, 64, 117, 1, "A: TAKE IT");
}
