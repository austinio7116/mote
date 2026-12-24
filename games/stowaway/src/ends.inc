/* How a run ends: what struck you last decides how you fall. h.t runs from the blow, s_still from the moment it is over. */
enum { E_THROWN, E_KNEES, E_BLAST, E_ASH, E_SINK, E_SHOCK, E_FLAT, E_SPIKE, E_ICE, E_HOLE, E_GAS, E_SOUL, E_SPACE, NEND };
static int s_end; static float s_endx, s_endy;      /* which; and where the lava stands */
static int ending(void) {
#ifdef MOTE_HOST
    if (getenv("BW_END")) return atoi(getenv("BW_END"));
#endif
    int plain = rnd(0, 1) < .5f ? E_THROWN : E_KNEES;
    switch (s_by) { case 103: return E_SPACE; case 100: return E_SINK; case 101: return E_SPIKE; case 102: case GATEL: case JET: case EMBER: return E_ASH; case BOMB: case BURSTER: case KEG: return E_BLAST; case CRUSHER: case BLOCK: return E_FLAT; case WELDER: return E_ASH; case ECHOER: return E_SOUL; case JELLY: return E_SHOCK; case PUFF: case GLOB: case SPITTER: return is_boss(s_deck) ? plain : E_GAS; case SHADE: return E_SOUL;
        case BOSS: { int k = boss_of(s_deck); return k == QUEEN ? E_ASH : k == HORN ? E_FLAT : k == SWALLOW ? E_HOLE : plain; } }
    return s_theme == COMET ? E_ICE : s_theme == HOLE ? E_HOLE : plain;
}
#define PAST(x) (was < (x) && h.t >= (x))
static void ash_bit(float up) { bit(0, h.x + rnd(-5, 5), h.y - up, rnd(-18, 18), rnd(-46, -12), rnd(.3f, .8f), rnd(0, 1) < .4f ? RGB(255, 150, 60) : RGB(84, 72, 80), 1); }
/* 1: it is seen to here; 0: go on as one who is thrown */
static NOINL int ends_step(void) {
    static const float END[NEND] = { 0, 1.8f, 0, 2.2f, 2.5f, 1.75f, 2.1f, 1.5f, 1.25f, 1.7f, 1.8f, 0, 1.9f }; float was = h.t; if (was == 0) {
        s_end = ending(); if (s_end == E_BLAST) { h.vy = -320; h.vx *= 1.25f; } else if (s_end == E_KNEES) { h.vx *= .55f; h.vy = -70; } else if (s_end != E_THROWN && s_end != E_SOUL) { h.vx *= s_end == E_GAS || s_end == E_ASH || s_end == E_SHOCK ? .3f : 0; h.vy = 0; }
        if (s_end == E_SINK) { h.vx = 0; float y = h.y; while (y > h.y - 30 && liq(h.x, y - 1) == LAVA) y -= 1; s_endy = y; } if (s_end == E_FLAT) { sfx(S_THUD, 1); dust(h.x, h.y, 12, 90, 20); } if (s_end == E_SHOCK) sfx(S_HISS, 1); if (s_end == E_ICE) sfx(S_CLICK, 1); if (s_end == E_HOLE) sfx(S_SURGE, 1); }
    if (s_end == E_BLAST && s_still <= 1.4f && rnd(0, 1) < (h.quick ? .05f : .3f)) bit(1, h.x + rnd(-3, 3), h.y - 7, rnd(-8, 8), rnd(-34, -12), rnd(.4f, .9f), RGB(70, 62, 74), 3);
    if (s_end == E_SOUL && s_still > .5f && s_still - STEP <= .5f) sfx(S_SURGE, .8f); if (s_end == E_THROWN || s_end == E_BLAST || s_end == E_SOUL) return 0;
    h.t += STEP; h.h = 9; h.crouch = 1; if (s_end == E_SINK) { if (h.t < .4f) h.y = toward(h.y, s_endy + 3, 190 * STEP); else h.y += 8 * STEP; if (rnd(0, 1) < .06f) bit(1, h.x + rnd(-6, 6), s_endy - 2, rnd(-6, 6), rnd(-30, -10), rnd(.4f, .9f), RGB(90, 70, 80), 2); if (PAST(.6f) || PAST(1.3f) || PAST(2)) sfx(S_SPLASH, .5f); }
    else if (s_end == E_SPACE) { h.x += (s_endx - h.x) * 5 * STEP; h.y += (s_endy + 7 - h.y) * 5 * STEP; }
    else if (s_end == E_HOLE) { if (rnd(0, 1) < .3f) { float a = rnd(0, 6.28f); bit(0, h.x + cosf(a) * 22, h.y - 8 + sinf(a) * 22, -cosf(a) * 50, -sinf(a) * 50, .4f, RGB(200, 150, 255), 1); } }
    else { h.vy = fminf(h.vy + 760 * SLOW * STEP, 250); h.vx = toward(h.vx, 0, 150 * STEP); walk_x(h.vx * STEP); if (fall_y(h.vy * STEP) != 0) h.vy = 0; else if (h.vy > 60 && h.t > .3f && h.t < 5) h.t -= STEP; }      /* and in the air it waits for the ground */
    if (s_end == E_KNEES) { if (PAST(.5f)) sfx(S_THUD, .5f); if (PAST(1.72f)) { sfx(S_THUD, .9f); dust(h.x + h.face * 6, h.y, 6, 40, 16); } }
    if (s_end == E_ASH) { if (PAST(.15f)) sfx(S_FLAME, 1); if (h.t < 1) { if (rnd(0, 1) < .25f) ash_bit(rnd(2, 14)); } else if (h.t < 2) { if (rnd(0, 1) < .4f) ash_bit(16 - (h.t - 1) * 15); if (PAST(1)) sfx(S_HISS, .8f); } }
    if (s_end == E_SHOCK) { if (h.t < .95f && rnd(0, 1) < .15f) bit(0, h.x + rnd(-6, 6), h.y - rnd(0, 16), rnd(-90, 90), rnd(-90, 30), .2f, RGB(190, 246, 255), 1); if (PAST(.5f)) sfx(S_HISS, .8f); if (PAST(1.25f)) sfx(S_THUD, .8f); if (h.t > 1.1f && rnd(0, 1) < .05f) bit(1, h.x + rnd(-6, 6), h.y - 5, 0, rnd(-30, -14), .7f, RGB(110, 104, 120), 2); }
    if (s_end == E_FLAT) { if (PAST(.85f)) sfx(S_BOING, .8f); if (PAST(2)) { sfx(S_THUD, .3f); dust(h.x, h.y, 4, 30, 8); } }
    if (s_end == E_SPIKE && PAST(.12f)) sfx(S_HIT, .7f);
    if (s_end == E_ICE && PAST(1.15f)) { sfx(S_GLASS, 1); s_shake = .16f; for (int i = 0; i < 26; i++) bit(3, h.x + rnd(-7, 7), h.y - rnd(1, 17), rnd(-95, 95), rnd(-170, -20), rnd(.7f, 1.5f), i % 3 ? RGB(150, 214, 255) : i & 1 ? RGB(240, 120, 64) : RGB(255, 255, 255), 1); }
    if (s_end == E_GAS) { if (h.t < 1.3f && rnd(0, 1) < .06f) bit(1, h.x + rnd(-6, 6), h.y - 16, rnd(-8, 8), rnd(-24, -10), .7f, RGB(168, 232, 110), 2); if (PAST(1.62f)) { sfx(S_THUD, .9f); dust(h.x - h.face * 6, h.y, 7, 40, 14); } }
    if (h.t > END[s_end]) { s_still += STEP; if (s_end == E_SHOCK || s_end == E_KNEES) { if (s_still - STEP < .7f && s_still >= .7f) sfx(S_CLICK, .7f); } } return 1;
}
/* going through a door: you turn to it and walk into the light. Nothing can touch you from the moment you ask */
#define DOOR_T .36f
#define OUT_T .24f
static int s_through; static float s_thrux, s_outt;
static void go_in(int what, float x) { s_small = 0; h.state = ENTER; h.t = 0; h.vx = h.vy = 0; h.crouch = 0; h.h = 13; h.rope = -1; h.strike = h.throwing = h.hurt = h.squash = 0; h.safe = 1; s_through = what; s_thrux = x; sfx(S_HOOK, 1); }
static void step_door(void) { float was = h.t; h.t += STEP; h.anim += STEP; h.safe = 1; h.x = toward(h.x, s_thrux, 50 * STEP); if (PAST(.06f) || PAST(.2f)) sfx(S_STEP, .6f); if (PAST(DOOR_T)) leave(s_through); if (rnd(0, 1) < .12f) bit(0, h.x + rnd(-5, 5), h.y - rnd(2, 14), rnd(-14, 14), rnd(-30, -8), .35f, RGB(190, 255, 236), 1); }
