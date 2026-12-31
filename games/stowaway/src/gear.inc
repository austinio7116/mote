/* Gadgets and how you come by them: cases, the trader, the vat, and the stowaways. What a gadget does when used is in tools.inc. */
static const char *const GNAME[NGEAR] = { "BLASTER", "FREEZE RAY", "GRAPPLE", "HULL HAMMER", "JETPACK", "BUBBLE SHIELD", "SPRING BOOTS", "GECKO GLOVES", "HEAT SUIT", "GEM MAGNET", "STICKY BOMBS", "SCANNER", "SWAPPER", "SCATTER GUN", "SAW DISC", "WARPER", "GLIDER", "LITTLE DRONE", "SPIKE BOOTS", "LUCKY CLOVER", "BIG BOMBS", "PHOENIX HEART", "KICK BOOTS", "WEIGHTED BOOTS", "MAGNETIC BOOTS", "SHRINK POTION", "FLASHLIGHT", "TWO RINGS", "TOOL BELT", "FROST BOOTS", "SPARK GLOVE", "STILL CLOCK", "PUMP", "FLOAT RAY", "COLLAR", "CEILING BELT" };
static const char *const GDOES[NGEAR] = { "SHOOTS ENEMIES, BREAKS CRATES", "FREEZES ENEMIES INTO ICE BLOCKS", "PULLS YOU TO WALLS AND ROOFS", "BREAKS WALLS. AIM UP OR DOWN", "HOLD JUMP IN THE AIR", "BLOCKS ONE HIT, THEN RECHARGES", "YOU JUMP A SQUARE HIGHER", "HOLD ON TO WALLS, CLIMB THEM", "FLAMES AND LAVA CANNOT HURT", "GEMS COME TO YOU", "BOMBS STAY WHERE THEY HIT", "THE MAP SHOWS EVERYTHING", "CHANGE PLACES WITH ANYTHING", "WIDE BLAST. DOWN: IT LIFTS YOU", "COMES BACK TO YOU WITH GEMS", "TELEPORTS YOU THROUGH WALLS", "HOLD JUMP TO FALL SLOWLY", "SHOOTS ENEMIES THAT COME NEAR", "WALK SAFELY ON SPIKES", "MORE GEMS OUT OF EVERYTHING", "A MUCH WIDER BLAST", "ONE MORE LIFE, ONCE", "JUMP FROM WALL TO WALL", "ESCAPING AIR PULLS YOU LESS", "WALK UP WALLS, HOLD IN A BREACH", "HALF AS TALL. FITS IN DUCTS", "SEE FAR ON A DARK DECK", "GO IN ONE, COME OUT THE OTHER", "ROOM FOR ONE MORE TOOL", "WATER FREEZES WHERE YOU WALK", "HIT A MACHINE: TAKE ITS POWER", "TIME STANDS STILL. ONE USE", "DRINKS A POOL, LETS IT OUT", "THINGS IT HITS FALL UPWARDS", "A SMALL CREATURE OBEYS YOU", "JUMP TWICE: WALK ON CEILINGS" };
static const char *const SNAME[NSEC] = { "GOLDEN KEY", "THE LENS", "WARM HEART", "FROZEN EYE", "STAR KEY" }, *const SDOES[NSEC] = { "OPENS A SEALED CASE", "YOU SEE WHAT IS HIDDEN", "A HEART ON EVERY NEW DECK", "THE WHOLE DECK ON THE MAP", "OPENS THE STAR DOOR" };
static const uint8_t PRICE[NGEAR] = { 40, 45, 40, 45, 60, 45, 35, 50, 30, 20, 25, 20, 40, 45, 40, 55, 40, 55, 30, 25, 40, 70, 40, 45, 80, 45, 20, 55, 60, 40, 55, 45, 45, 50, 55, 80 };
typedef uint64_t Gears;      /* a set of gadgets: room for 64. The three wares, W_BOMB and on, start at 40 */
#define GB(g) ((Gears)1 << (g))
#define EVERYTHING (GB(NGEAR) - 1)
_Static_assert(NGEAR <= W_BOMB, "the wares come after the gadgets");
static Gears s_have, s_pool = EVERYTHING;
static int s_tool = -1, s_pack = -1, s_wanted, s_pet, s_rescued, s_petsnow, s_casesnow, s_told = -1; static float s_toldt, s_jet, s_bub, s_toolt;      /* one tool, one pack, any number of the rest */
/* Everybody carries two tools, one more with the tool belt: s_tool is in the hand, s_belt the others in the order they come round (-1 the bare hand
 * and so the whip, -2 nothing). While there is room for another tool the bare hand is one of the round. */
#define BELT_MORE 1
#define BELTS 3
static int8_t s_belt[BELTS] = { -2, -2, -2 }; static int s_knows; static float s_teach, s_swapt;
static int tool_had(int g) { if (g < 0) return 0; if (g == s_tool) return 1; for (int k = 0; k < BELTS; k++) if (s_belt[k] == g) return 1; return 0; }
static int slots(void) {
#ifdef MOTE_HOST
    static int more = -1; if (more < 0) more = getenv("BW_BELT") ? atoi(getenv("BW_BELT")) : BELT_MORE; return 2 + (s_have >> G_BELT & 1 ? more : 0);      /* BW_BELT=2: two more, to compare */
#endif
    return 2 + (s_have >> G_BELT & 1 ? BELT_MORE : 0);
}
static int tools(void) { int n = s_tool >= 0; for (int k = 0; k < BELTS; k++) n += s_belt[k] >= 0; return n; }
static void belt_none(void) { s_tool = -1; for (int k = 0; k < BELTS; k++) s_belt[k] = -2; }
/* turn: 1 the next one comes into the hand, 0 only put in order. first: this tool goes into the hand before all others */
static void belt_order(int turn, int first) {
    int8_t l[BELTS + 3]; int n = 0, t = tools() + (first >= 0), bare = t < slots(); if (first >= 0) l[n++] = (int8_t)first; if (s_tool >= 0 || (bare && first < 0)) { l[n++] = (int8_t)s_tool; if (s_tool < 0) bare = 0; }
    for (int k = 0; k < BELTS; k++) if (s_belt[k] >= 0 || (s_belt[k] == -1 && bare)) { l[n++] = s_belt[k]; if (s_belt[k] < 0) bare = 0; } if (bare && t) l[n++] = -1; if (!t) { belt_none(); return; }
    for (int k = 0; k < BELTS; k++) s_belt[k] = -2; for (int k = 0; k < n && k <= BELTS; k++) { int v = l[(k + turn) % n]; if (!k) s_tool = v; else s_belt[k - 1] = (int8_t)v; }
}
static int s_homely; static int have(int g) { if (s_inl && !(ALWAYS >> g & 1)) return 0; return tool_had(g) || g == s_pack || (s_have >> g & 1); }
static int s_gift; static void gear_reset(void) { s_gift = 0; s_beast = s_gold = 0; belt_none(); s_teach = 0; s_pack = -1; s_have = 0; s_wanted = s_pet = s_rescued = 0; s_told = -1; s_toldt = s_bub = s_toolt = 0; s_jet = 1; s_small = 0; }
static int is_tool(int g) { return g <= G_HAMMER || (g >= G_SWAP && g <= G_WARP) || g == G_SHRINK || g == G_RINGS || g == G_CLOCK || g == G_PUMP || g == G_RAY || g == G_COLLAR; } static int is_pack(int g) { return g == G_JET || g == G_BUB || g == G_GLIDE || g == G_DRONE || g == G_OVER; }
/* the first time ever a thing is explained at length; once it is known the words go again soon and leave the picture free. Kept in the logbook: bits of pool, and from 32 on of seen (12 to 19; 20 says that pool is used so, 21 the clock, 22 the core) */
static void tell(int k);
static int wear(int g) { int old = -1; if (g < 0 || g >= NGEAR) return -1; if (is_tool(g)) { if (tools() < slots()) { belt_order(0, g); if (tools() > 1 && !s_knows) s_teach = 9; } else { old = s_tool; s_tool = g; } } else if (is_pack(g)) { old = s_pack; s_pack = g; } else { s_have |= GB(g); if (g == G_BELT) belt_order(0, -1); } tell(g); return old; }
static Gears s_offer;      /* what this deck has shown already, so that nothing is offered twice */
static int any_gear(void) { int n = 0; Gears p = s_pool & ~s_offer & ~GB(G_LAMP); if (TWO) p &= ~GB(G_RAY); if (s_deck < 12) p &= ~GB(G_OVER); if (g_in(3)) p &= ~GB(G_COLLAR); if (g_in(3)) p &= ~GB(G_HEAVY); if (g_in(5)) p &= ~GB(G_MAGB);      /* the boots for a breach are rare */
    for (int g = 0; g < NGEAR; g++) if (p >> g & 1 && !have(g)) n++; if (!n) return W_MED; n = g_in(n); for (int g = 0; g < NGEAR; g++) if (p >> g & 1 && !have(g) && !n--) { s_offer |= GB(g); return g; } return W_MED; }
static int cost(int what) { int c = what < NGEAR ? PRICE[what] : what == W_BOMB ? 12 : what == W_ROPE ? 10 : 25; return c + c * (s_deck / 4) / 4; }
static void gear_furnish(Item *m) {
    if (m->kind == CASE) { int q = g_in(100) + (have(G_LUCK) ? 25 : 0) + (s_find.dark ? 45 : 0); m->dir = (int8_t)(q < 36 ? W_BOMB : q < 62 ? W_ROPE : q < 72 ? W_MED : any_gear()); } if (m->kind == ALARM || m->kind == VAT) m->dir = (int8_t)any_gear();
    if (m->kind == RELIC) m->dir = s_theme == HULK ? SEC_HEART : s_theme == COMET ? SEC_EYE : SEC_KEY;
    if (m->kind == WARE) { s_wares++; m->dir = (int8_t)(s_wares % 3 ? any_gear() : g_in(3) ? W_BOMB + g_in(2) : W_MED); m->vx = (float)cost(m->dir); } if (m->kind == TRADER) { m->vx = 4; m->dir = -1; m->state = (uint8_t)(s_wanted != 0); m->t = 1; }
}
/* something comes out into the open */
static void give(int what, float x, float y) { int n = what == W_BOMB ? MOREB : what == W_ROPE ? MORER : what == W_MED ? MEDKIT : GEAR; Item *c = put(n, x, y); if (c) { c->dir = (int8_t)what; c->state = 1; c->vy = -150; c->t = 0; } }
static NOINL void alarm_call(float x, float y) { static const uint8_t F[4] = { FLYER, LEAPER, FLYER, WALKER }; sfx(S_ALARM, 1); quake(x, y, .2f); int n = 3 + (s_deck > 5); for (int i = 0; i < n; i++) { Item *c = put(F[i & 3], x + (i & 1 ? 1 : -1) * 3, y - 4); if (!c) break; c->vy = -170; c->vx = (i & 1 ? 70 : -70); c->t = .7f + i * .3f; if (c->kind == FLYER) { c->state = 1; c->y -= 5; } } noise(x, y, 140); }
static void case_open(Item *m) {
    float x = m->x, y = m->y; int k = m->kind, w = m->dir; m->kind = NONE; sfx(S_BREAK, .8f); for (int i = 0; i < 10; i++) bit(3, x + rnd(-5, 5), y - rnd(0, 8), rnd(-70, 70), rnd(-110, 0), rnd(.4f, 1), k == ALARM ? RGB(184, 104, 192) : RGB(152, 172, 216), i & 1 ? 2 : 1); give(w, x, y - 4);
    if (k == ALARM) { s_casesnow++; alarm_call(x, y); }
}
static void trader_hit(Item *m, float vx) {
    s_wanted = 1; if (!m->state) { m->state = 1; m->t = .5f; sfx(S_GROWL, 1); } if (m->vy < 0 && m->vx < 4) return; m->vx -= 1; m->vy = -110; sparks(m->x, m->y - 8, 8, 110, RGB(255, 216, 96)); if (m->vx > 0) return; float x = m->x, y = m->y - 5; m->kind = NONE; chips(x, y, 10, 90); dust(x, y, 8, 50, 40); give(G_BLAST, x, y); for (int i = 0; i < 2; i++) { Item *c = put(BIG, x, y); if (c) { c->state = 1; c->vx = i ? 50 : -50; c->vy = -140; } } (void)vx;
}
/* ice: a square of it stands for a while, and gives back what was in it */
static void ice_break(int x, int y) { if (at(x, y) != 'z') return; put_tile(x, y, '.'); for (int i = 0; i < 8; i++) bit(3, x * T + rnd(1, 11), y * T + rnd(1, 11), rnd(-70, 70), rnd(-80, 20), rnd(.4f, .9f), i & 1 ? RGB(232, 250, 255) : RGB(128, 208, 248), i & 1 ? 2 : 1); sfx(S_GLASS, .8f); }
static int ice(int tx, int ty, int what, float t, Item *m) {
    float x = tx * T, y = ty * T; if (at(tx, ty) != '.' || (h.x + HALF > x && h.x - HALF < x + T && h.y > y + .5f && h.y - h.h < y + T)) return 0; put_tile(tx, ty, 'z'); if (at(tx, ty) != 'z') return 0; if (!m) m = put(FROZEN, 0, 0); if (!m) { put_tile(tx, ty, '.'); return 0; } m->kind = FROZEN; m->dir = (int8_t)what; m->state = 0; m->x = x + 6; m->y = y + T; m->vx = m->vy = 0; m->t = t; for (int i = 0; i < 4; i++) bit(0, x + rnd(0, 12), y + rnd(0, 12), rnd(-20, 20), rnd(-30, 5), .4f, RGB(224, 248, 255), 1); return 1;
}
static void frozen_step(Item *m) {
    int tx = cellof(m->x), ty = cellof(m->y - 6), w = m->dir; if (at(tx, ty) != 'z') { m->kind = NONE; if (w >= WALKER) { m->kind = (uint8_t)w; m->state = 0; m->dir = 1; beaten(m, 0); if (m->kind == CHARGER) { m->kind = NONE; } } return; }
    m->t -= STEP; if (m->t < 1.2f && rnd(0, 1) < .06f) bit(4, m->x + rnd(-5, 5), m->y, 0, 60, .3f, RGB(170, 232, 255), 1); if (m->t > 0) return; put_tile(tx, ty, '.'); sfx(S_DROP, 1); if (w >= WALKER) { m->kind = (uint8_t)w; m->state = 0; m->dir = m->x < h.x ? 1 : -1; m->t = .8f; m->vx = 0; return; } m->kind = NONE; if (!s_lay && w) for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) s_liq[ty * 3 + j][tx * 3 + i] = (uint8_t)((w == 2 ? LAVA : WATER) | FULL);
}
static void frost_at(int tx, int ty) { int n = 0; for (int i = -1; i <= 1; i++) { int k = liq((tx + i) * T + 6, ty * T + 7); if (k) n += ice(tx + i, ty, k == LAVA ? 2 : 1, 8 + rnd(0, .8f), 0); } if (n) sfx(S_GLASS, .5f); }
static int saved(void) { if (s_pack != G_BUB || s_bub > 0) return 0; s_bub = 14; h.safe = 1.1f; sfx(S_GLASS, 1); for (int i = 0; i < 16; i++) { float a = i * .3927f; bit(0, h.x + cosf(a) * 9, h.y - 7 + sinf(a) * 9, cosf(a) * 60, sinf(a) * 60, .35f, RGB(176, 255, 236), 1); } return 1; }
static void pet_off(void) { if (!s_pet) return; Item *m = put(PET, h.x, h.y - 6); if (!m) return; s_pet = 0; m->state = 1; m->t = .8f; m->vx = -h.face * 70; m->vy = -170; }
static int s_gift;      /* the heart of the one you brought out: it is given on the walk to the next deck, and not before */
static void gift(void) { if (s_gift && h.hearts < 9) h.hearts++; s_gift = 0; }
static void pet_home(void) { if (!s_pet) return; s_pet = 0; s_rescued++; s_petsnow++; s_log.saved = 1; if (h.hearts < 9) { s_gift = 1; s_log.saved = 2; } sfx(S_COO, 1); }
static int near_hero(const Item *m, float w, float up); static void core_step(Item *m);
static void secret(int k) { s_secret |= 1 << k; s_found |= 1 << k; s_told = 128 + k; s_toldt = 4.5f; sfx(S_BIG, 1); sfx(S_WIN, .7f); }
#include "lasers.inc"
#include "secrets.inc"
/* 1: it was one of these */
static NOINL int gear_step(Item *m, int i) {
    if (m->kind < GEAR || (m->kind > FROZEN && m->kind != TRADER)) return 0; if (m->kind == MOVER || m->kind == RING) return 1; if (m->kind >= GATEL && m->kind <= SNIPER) { laser_step(m); return 1; } if (find_step(m)) return 1; (void)i;
    switch (m->kind) {
    case GEAR: case MEDKIT: { loose(m, 4, 9, .3f); if (m->state == 2) break; if (m->state == 1) { if ((m->t += STEP) > .5f) { m->state = 0; } break; } if (h.state == OUT || !near_hero(m, 9, 10)) { m->state = 0; break; } if (m->kind == MEDKIT) { if (h.hearts < 9) h.hearts++; m->kind = NONE; sfx(S_BIG, 1); sparks(m->x, m->y - 5, 12, 80, RGB(255, 112, 144)); break; } int g = m->dir; if ((is_tool(g) && tools() >= slots()) || (is_pack(g) && s_pack >= 0)) break;      /* that hand is full: UP changes them over */
        wear(g); m->kind = NONE; sfx(S_BIG, 1); sparks(m->x, m->y - 5, 14, 90, RGB(255, 236, 140)); break; }
    case CORE: core_step(m); break;
    case HUSK: { int x = cellof(m->x), k = m->state, held = k == TURRET ? solid(x - m->dir, cellof(m->y)) : k == SNIPER || k == JET ? solid(x, cellof(m->y + 2)) : solid(x, cellof(m->y - (k == CRUSHER ? 13 : T + 2))); m->t += STEP; if (rnd(0, 1) < (m->t < 2 ? .05f : .004f)) bit(1, m->x + rnd(-3, 3), m->y - 9, rnd(-5, 5), rnd(-24, -10), rnd(.4f, .9f), RGB(96, 92, 112), 2); if (!held) { chips(m->x, m->y - 5, 6, 60); m->kind = NONE; } break; }
    case CASE: case ALARM: loose(m, 5, 9, 0); break; case VAT: case WARE: case GATE: case FORGE: m->t += STEP; break;
    case RELIC: loose(m, 4, 9, .3f); if ((m->t += STEP) > .5f && h.state != OUT && near_hero(m, 9, 10)) { m->kind = NONE; sparks(m->x, m->y - 5, 24, 120, RGB(255, 236, 140)); secret(m->dir); } break;
    case SEALED: loose(m, 5, 9, 0); m->t += STEP; if (SEC(SEC_KEY) && h.state != OUT && near_hero(m, 12, 10)) { s_secret &= ~(1 << SEC_KEY); float x = m->x, y = m->y; m->kind = NONE; sfx(S_BREAK, .8f); sfx(S_LATCH, 1); chips(x, y - 5, 12, 90); Item *c = put(RELIC, x, y - 5); if (c) { c->dir = SEC_LENS; c->vy = -190; c->t = -.4f; } } break;
    case SAW: { m->t += STEP; float ax = h.x - m->x, ay = h.y - 8 - m->y, l = sqrtf(ax * ax + ay * ay) + .1f; if (!m->state) { m->vx *= 1 - 3.2f * STEP; m->vy *= 1 - 3.2f * STEP; if (solid(cellof(m->x + m->vx * STEP * 2), cellof(m->y + m->vy * STEP * 2))) { int tx = cellof(m->x + m->vx * STEP * 2), ty = cellof(m->y + m->vy * STEP * 2); glass(tx, ty); crate(tx, ty, m->vx); sparks(m->x, m->y, 6, 90, RGB(255, 236, 150)); sfx(S_CLINK, 1); m->state = 1; } if (m->t > .55f) m->state = 1; } else { float v = 130 + m->t * 90; m->vx = ax / l * v; m->vy = ay / l * v; if (l < 8 || m->t > 4) { m->kind = NONE; sfx(S_PICK, 1); break; } } m->x += m->vx * STEP; m->y += m->vy * STEP;
        if (!(s_tick & 7)) crush(m->x - 5, m->y - 5, m->x + 5, m->y + 5, m->vx ? m->vx : 60, m, 0); for (int j = 0; j < NITEM; j++) { Item *c = &s_item[j]; if ((c->kind == COIN || c->kind == BIG || c->kind == MOREB || c->kind == MORER) && c->lay == m->lay && fabsf(c->x - m->x) < 10 && fabsf(c->y - 4 - m->y) < 10) { c->x = m->x; c->y = m->y + 4; c->state = 1; c->vx = c->vy = 0; } } break; }
    case SWAPB: { m->x += m->vx * STEP; m->y += m->vy * STEP; if ((m->t -= STEP) <= 0 || solid(cellof(m->x), cellof(m->y))) { sparks(m->x, m->y, 5, 60, RGB(240, 168, 232)); m->kind = NONE; break; } if (rnd(0, 1) < .3f) bit(0, m->x, m->y, rnd(-14, 14), rnd(-14, 14), .3f, RGB(240, 168, 232), 1);
        for (int j = 0; j < NITEM; j++) { Item *e = &s_item[j]; if (e->lay != s_lay || !((FOE(e->kind) && e->kind < TRADER && !fixed(e->kind)) || e->kind == POT || e->kind == KEG) || fabsf(e->x - m->x) > 9 || m->y > e->y + 2 || m->y < e->y - 14) continue; m->kind = NONE; float x = e->x, y = e->y; int tall = room(x, y, 13) ? 13 : room(x, y, 9) ? 9 : 0; if (!tall) break; for (int k = 0; k < 16; k++) { float a = k * .3927f; bit(0, x, y - 6, cosf(a) * 70, sinf(a) * 70, .35f, RGB(240, 168, 232), 1); bit(0, h.x, h.y - 6, cosf(a) * 70, sinf(a) * 70, .35f, RGB(176, 255, 236), 1); } e->x = h.x; e->y = h.y; e->vx = e->vy = 0; if (e->kind == CREEPER) e->state = 0; if (e->kind == FLYER) e->state = 2; h.x = h.px = x; h.y = h.py = y; h.h = (int8_t)tall; h.crouch = tall < 13; h.vy = -40; h.ground = 0; h.safe = fmaxf(h.safe, .5f); h.face = (int8_t)-h.face; scarf_reset(); sfx(S_BOING, 1); break; } break; }
    case PET: loose(m, 3.5f, 9, .2f); if (m->state) { if ((m->t -= STEP) <= 0 && m->vy == 0) m->state = 0; break; } m->t += STEP; if (m->vy == 0) { m->vx = 0; if ((s_homely || m->dir == 3) && rnd(0, 1) < .006f) { m->vy = -rnd(70, 150); m->vx = rnd(-22, 22); } } if (!s_pet && m->dir != 3 && !s_homely && h.state != OUT && near_hero(m, 9, 9)) { s_pet = 1; m->kind = NONE; sfx(S_COIN, 1); sfx(S_COO, 1); for (int k = 0; k < 5; k++) bit(0, h.x, h.y - 16, rnd(-25, 25), rnd(-50, -20), .7f, RGB(255, 112, 144), 1); } break;
    case BOLT: case FROST: { m->x += m->vx * STEP; m->y += m->vy * STEP; int tx = cellof(m->x), ty = cellof(m->y); if ((m->t -= STEP) <= 0) { m->kind = NONE; break; } if (m->kind == FROST) { if (rnd(0, 1) < .25f) bit(0, m->x, m->y, rnd(-12, 12), rnd(-12, 12), .3f, RGB(208, 244, 255), 1); if (liq(m->x, m->y)) { frost_at(tx, ty); m->kind = NONE; break; } if (solid(tx, ty)) { int px = cellof(m->x - m->vx * .05f), py = cellof(m->y - m->vy * .05f); frost_at(px, py + 1); sparks(m->x, m->y, 6, 60, RGB(208, 244, 255)); m->kind = NONE; break; }
            for (int j = 0; j < NITEM; j++) { Item *e = &s_item[j]; if (e->kind == BOSS && great_lash(m->x - 3, m->y - 3, m->x + 3, m->y + 3)) { m->kind = NONE; break; } if (e->kind == BOSS && boss_in(m->x - 3, m->y - 3, m->x + 3, m->y + 3)) { boss_hit(1, m->x, m->y); m->kind = NONE; break; } if (e->kind == BOSS || !FOE(e->kind) || buried(e) || e->lay != s_lay || fabsf(e->x - m->x) > 4 + wide_of(e) || m->y > e->y + 2 || m->y < e->y - (wide_of(e) > 4 ? 22 : 13)) continue; int k = e->kind; m->kind = NONE; if (k >= TRADER) { beaten(e, m->vx); break; } int cx = cellof(e->x), cy = cellof(e->y - 4); if (!ice(cx, cy, k, 7, e)) beaten(e, 0); else sfx(S_GLASS, .6f); break; } break; }
        if (solid(tx, ty)) { if (at(tx, ty) == 'c') crumble(tx, ty); glass(tx, ty); crate(tx, ty, m->vx); sparks(m->x - m->vx * .02f, m->y, 6, 80, RGB(176, 255, 232)); m->kind = NONE; break; } if (crush(m->x - 3, m->y - 2, m->x + 3, m->y + 2, m->vx * .5f, m, 0)) { m->kind = NONE; s_freeze = .03f; sfx(S_HIT, .8f); } break; }
    case HOOK: { m->x += m->vx * STEP; m->y += m->vy * STEP; if (solid(cellof(m->x), cellof(m->y))) { glass(cellof(m->x), cellof(m->y)); if (solid(cellof(m->x), cellof(m->y)) && h.state != OUT && h.state != MANTLE) { h.state = ZIP; h.t = 0; h.rx = m->x; h.stride = m->y; h.rope = -1; h.ground = 0; sfx(S_HOOK, 1); sparks(m->x, m->y, 6, 70, RGB(255, 255, 255)); } m->kind = NONE; break; } if (crush(m->x - 3, m->y - 3, m->x + 3, m->y + 3, -m->vx * .4f, m, 0) || (m->t -= STEP) <= 0) m->kind = NONE; break; }
    case FROZEN: frozen_step(m); break;
    case TRADER: { float hp = m->vx; m->vx = 0; loose(m, 5, 13, 0); m->vx = hp; if (!m->state) { m->dir = h.x > m->x ? 1 : -1; break; } if (m->vy == 0 && h.state != OUT) { m->dir = h.x > m->x ? 1 : -1; float nx = m->x + m->dir * 34 * STEP; if (fabsf(h.x - m->x) > 46 && floor_ahead(m, nx, m->dir)) m->x = nx; if ((m->t -= STEP) <= 0) { m->t = 1.05f; if (fabsf(h.y - m->y) < 16 && sees(m, 130, 20)) { shoot(SHOT, m->x + m->dir * 9, m->y - 6, m->dir * 200, 0, m); sfx(S_BOLT, 1); } else if (h.y < m->y - 16) m->vy = -210; } } break; }
    }
    return 1;
}
