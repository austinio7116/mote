/* TerraMote — the new controls (part of player.c).
 *
 * The D-pad aims at once. A Thumby Color can press only ONE direction at a time, so nothing here may need two:
 * see thumb(). B takes the right tool or weapon by itself. A short press of
 * LB / RB steps through the bar; LB held opens the large bar; RB held (or pressed twice) gives the
 * building cursor, which never picks a target by itself. CONTROLS: OLD on the GAME page skips all of
 * this file: player_tick() then runs exactly as in 2.2.0. */

uint8_t g_ctl_old;                       /* GAME page */
uint8_t g_build_on;                      /* building cursor: 0 off, 1 while RB is held, 2 stays on */
uint8_t g_turns;                         /* pieces turned since the game was opened */
uint8_t g_bar_open;                      /* the large bar */
int     g_cur_c = -1000, g_cur_r;        /* the cursor, a tile of the world */
int     g_tgt = -1;                      /* enemy the next blow or shot goes to */
uint8_t g_take_bag;                      /* what is taken away goes straight into the bag */
uint8_t g_dug, g_at_gap;                 /* blocks dug in tunnels; at a gap with a block in hand: for the hints */
uint16_t g_deeds; int g_taps;                        /* what the player has done: see steps.c */
static const char *s_why;                /* why the thing in hand cannot stand at the cursor */
static float s_why_t, s_clock;

#define HOLD_T    0.22f                  /* longer than this is "held" */
#define TWICE_T   0.24f                  /* second press within this: pressed twice */
#define REACH_C   8                      /* the cursor's reach, tiles from the explorer's head: left and right, up, down */
#define REACH_U   8
#define REACH_D   7

static uint8_t s_lb /* 1 down, 2 has turned a piece */, s_rb_dbl, s_mute;
static float   s_lb_t, s_rb_t, s_tap_t = 9;
static int     s_tap_slot;
static uint8_t s_last_w;                 /* the weapon chosen last */
static uint8_t s_hold_dug;               /* this press of B has dug: no arrows go off in the gaps */
static uint8_t s_snap;                   /* the arm points at a target while the shot lasts */
static int8_t  s_ax, s_ay;               /* the direction held, slanted while B is held: see thumb() */
static int     s_near_c, s_near_r; static uint8_t s_near_t;
static struct { int16_t c, r; } s_door[2] = { { -1, 0 }, { -1, 0 } };

/* what was placed lately: taking it away again is instant */
static struct { int16_t c, r; uint8_t what, wall; float t; } s_undo[16];
static uint8_t s_undo_n;

/* leaving play for a page: nothing half-pressed survives */
void ctl_drop(void);
void ctl_drop(void) { s_lb = s_rb = 0; g_bar_open = 0; if (g_build_on == 1) g_build_on = 0; s_mute = 3; g_tgt = -1; }

static int kind_of(uint8_t item) { return g_items[item].kind; }
static int builds(uint8_t item) { int k = kind_of(item); return k == IK_BLOCK || k == IK_WALL || k == IK_HAMMER; }
static int feet_row(void) { return ((int)g_pl.y - 1) / TILE; }

static void hot_set(int slot) {
    if (slot == g_pl.hot) return;
    g_pl.hot = (uint8_t)slot; audio_sfx(SFX_TICK, 0.5f);
    g_pl.mine_c = -1; g_pl.mine_t = 0; s_why_t = 0;
}
/* while building: the next thing in the bar that can be built with */
static void hot_next_build(void) {
    for (int k = 1; k < HOTBAR; k++) {
        int s = (g_pl.hot + k) % HOTBAR;
        if (builds(g_pl.inv[s].item)) { hot_set(s); return; }
    }
}
static int best_tool(int kind) {         /* the strongest pick / axe / hammer carried, 0 = none */
    int best = 0;
    for (int i = 0; i < INV_SLOTS; i++) {
        uint8_t it = g_pl.inv[i].item;
        if (it && kind_of(it) == kind && (!best || g_items[it].power > g_items[best].power)) best = it;
    }
    return best;
}
static int have_ammo(void) { return inv_count(I_ARROW) || inv_count(I_ARROW_FLAME); }
/* swung as a weapon: swords, maces, spears, and every axe made for fighting (the plain wood and iron axes are tools) */
static int blade(uint8_t it) { int k = kind_of(it); return k == IK_SWORD || (k == IK_AXE && it != I_AXE_WOOD && it != I_AXE_IRON); }
/* the weapon for now: in hand, else chosen last, else the best in the bar, else in the bag */
static uint8_t weapon_now(void) {
    uint8_t h = g_pl.inv[g_pl.hot].item;
    int k = kind_of(h);
    if (blade(h) || (k == IK_BOW && have_ammo())) return s_last_w = h;
    if (s_last_w && inv_count(s_last_w) && (blade(s_last_w) || have_ammo())) return s_last_w;
    int best = 0;
    for (int i = 0; i < INV_SLOTS; i++) {
        if (i == HOTBAR && best) break;
        uint8_t it = g_pl.inv[i].item;
        if (it && kind_of(it) == IK_SWORD && (!best || g_items[it].damage > g_items[best].damage)) best = it;
    }
    if (!best) for (int i = 0; i < INV_SLOTS; i++) {           /* no sword at all: the best battle axe */
        uint8_t it = g_pl.inv[i].item;
        if (it && blade(it) && (!best || g_items[it].damage > g_items[best].damage)) best = it;
    }
    return (uint8_t)(best ? best : k == IK_BOW ? h : 0);
}

/* ---------------------------------------------------------------- placing ---- */
static int over_me(int c, int r) {       /* does this tile overlap the explorer? */
    int c0 = px_c(g_pl.x - P_HW + 1), c1 = px_c(g_pl.x + P_HW - 1), rf = feet_row(), rh = ((int)g_pl.y - P_BH + 2) / TILE;
    return c >= c0 && c <= c1 && r >= rh && r <= rf;
}
/* 0 = it can stand there; else the reason in a few words. The rules are those of world_place_tile(). */
static const char *place_why(uint8_t item, int c, int r) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS - 2) return "THE WORLD ENDS HERE";
    const ItemDef *d = &g_items[item];
    if (d->kind == IK_WALL) {
        if (BG_WALL(bg_at(c, r))) return "THERE IS A BACK WALL";
        if (g_tiles[fg_at(c, r)].solid == 1) return "A BLOCK IS IN FRONT";
        return wall_attach_ok(c, r) ? 0 : "NOTHING TO HOLD IT";
    }
    uint8_t t = piece_now(item);
    int w, h, floor = 1;
    world_piece_size(t, &w, &h);
    if (w == 1 && h == 1) floor = 0;
    if (IS_ARCH(t) && ((t - T_ARCH) & 3)) { int s = (t - T_ARCH) & 4 ? -1 : 1; if (fg_at(c + s, r) || fg_at(c, r + 1)) return "NO ROOM HERE"; if (!fg_at(c, r) && !BG_WALL(bg_at(c, r)) && !fg_at(c - s, r) && !fg_at(c, r - 1)) return "NOTHING TO HOLD IT"; }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (fg_at(c + x, r - y)) return "NO ROOM HERE";
    if (g_tiles[t].solid == 1 || IS_HALF(t))
        for (int y = 0; y < h; y++) if (over_me(c, r - y)) return "YOU STAND THERE";
    if (floor) {
        for (int x = 0; x < w; x++) { uint8_t f = fg_at(c + x, r + 1); int s = g_tiles[f].solid; if (s != 1 && s != 2 && !(IS_HALF(f) && HALF_HIGH(f))) return "NEEDS A FLOOR"; }
        if (t == T_CHEST) { int k = 0; while (k < MAX_CHESTS && g_chests[k].c >= 0) k++; if (k == MAX_CHESTS) return "TOO MANY CHESTS"; }
        return 0;
    }
    if (!(BG_WALL(bg_at(c, r)) || fg_at(c - 1, r) || fg_at(c + 1, r) || fg_at(c, r - 1) || fg_at(c, r + 1))) return "NOTHING TO HOLD IT";
    if (t == T_SAPLING) { uint8_t b = fg_at(c, r + 1); if (b != T_GRASS && b != T_DIRT && b != T_SNOW) return "NEEDS EARTH BELOW"; }
    return 0;
}
/* put the thing in hand at a tile; 1 = done */
static int place_at(int c, int r) {
    Slot *h = &g_pl.inv[g_pl.hot];
    if (!h->item || !h->count) return 0;
    const ItemDef *d = &g_items[h->item];
    if (place_why(h->item, c, r)) return 0;
    uint8_t t = d->kind == IK_BLOCK ? piece_now(h->item) : d->place;
    if (d->kind == IK_WALL) net_wall_op(c, r, d->place);
    else if (!net_place_tile(c, r, t)) return 0;
    s_undo[s_undo_n & 15].c = (int16_t)c; s_undo[s_undo_n & 15].r = (int16_t)r; s_undo[s_undo_n & 15].what = t;
    s_undo[s_undo_n & 15].wall = d->kind == IK_WALL; s_undo[s_undo_n & 15].t = s_clock; s_undo_n++;
    if (d->place == T_DOOR_C && d->kind == IK_BLOCK) g_deeds |= DEED_DOOR;
    if (!--h->count) h->item = I_NONE;
    audio_sfx(SFX_PLACE, 0.85f);
    return 1;
}
static int turnable(void) { uint8_t h = g_pl.inv[g_pl.hot].item; return kind_of(h) == IK_BLOCK && piece_forms(h); }
static int undo_find(int c, int r, int wall, uint8_t t) {
    for (int i = 0; i < 16; i++) {
        if (!s_undo[i].what || s_undo[i].wall != wall || s_clock - s_undo[i].t > 8.0f) continue;
        if (wall) { if (c == s_undo[i].c && r == s_undo[i].r) return i; continue; }
        int8_t at[8][2]; uint8_t what[8]; int n = piece_cells(s_undo[i].what, at, what);
        for (int k = 0; k < n; k++)
            if (c == s_undo[i].c + at[k][0] && r == s_undo[i].r + at[k][1] && (what[k] == t || (what[k] == T_DOOR_C && t == T_DOOR_O))) return i;
    }
    return -1;
}

/* --------------------------------------------------------- building cursor ---- */
static int cur_in_reach(int c, int r) {
    int dc = c - px_c(g_pl.x), dr = r - (feet_row() - 1);
    return dc >= -REACH_C && dc <= REACH_C && dr >= -REACH_U && dr <= REACH_D && (unsigned)c < WCOLS && (unsigned)r < WROWS - 2;
}
static void build_begin(int how) {
    g_build_on = (uint8_t)how; s_mute = 3; s_why_t = 0; g_pl.mine_c = -1; g_pl.mine_t = 0;
    if (!cur_in_reach(g_cur_c, g_cur_r)) { g_cur_c = px_c(g_pl.x) + g_pl.facing * 2; g_cur_r = feet_row(); }
    audio_sfx(SFX_TICK, 0.7f);
}
static void build_end(void) { g_build_on = 0; s_mute = 3; g_pl.mine_c = -1; g_pl.mine_t = 0; s_why_t = 0; audio_sfx(SFX_TICK, 0.4f); }
static void why(const char *w) { s_why = w; s_why_t = 1.6f; }

/* something of the layer in hand stands at the cursor */
int ctl_taken(void);
int ctl_taken(void) {
    int k = kind_of(g_pl.inv[g_pl.hot].item);
    return k == IK_WALL || k == IK_HAMMER ? BG_WALL(bg_at(g_cur_c, g_cur_r)) != 0 && g_tiles[fg_at(g_cur_c, g_cur_r)].solid != 1 : fg_at(g_cur_c, g_cur_r) != T_AIR;
}
/* take away exactly what is under the cursor; 1 = gone */
static int take_at(int c, int r, float dt) {
    uint8_t held = g_pl.inv[g_pl.hot].item;
    int wall = kind_of(held) == IK_WALL || kind_of(held) == IK_HAMMER;
    uint8_t t = fg_at(c, r);
    int power, tool; float need;
    if (wall) {
        if (g_tiles[t].solid == 1) { why("A BLOCK IS IN FRONT"); return 0; }
        if (!BG_WALL(bg_at(c, r))) { why("NO BACK WALL HERE"); return 0; }
        tool = best_tool(IK_HAMMER); power = tool ? g_items[tool].power : 20; need = 8.0f;
    } else {
        if (t == T_AIR) { why(BG_WALL(bg_at(c, r)) >= W_WOOD ? "WALLS NEED A HAMMER" : "NOTHING HERE"); return 0; }
        if (!g_tiles[t].hardness) { why("THIS CAN'T BE MOVED"); return 0; }
        if (r >= WROWS - 2) return 0;
        tool = best_tool(g_tiles[t].axe ? IK_AXE : IK_PICK);
        power = tool ? g_items[tool].power : 0; need = g_tiles[t].hardness * 8.0f;
    }
    int u = undo_find(c, r, wall, t);
    if (u < 0) {
        if (!power) { why(g_tiles[t].axe ? "YOU NEED AN AXE" : "YOU NEED A PICK"); return 0; }
        if (!wall && !g_tiles[t].axe && g_tiles[t].min_power > power) { why("NEEDS A BETTER PICK"); return 0; }
        if (g_pl.mine_c != c || g_pl.mine_r != r) { g_pl.mine_c = (int16_t)c; g_pl.mine_r = (int16_t)r; g_pl.mine_t = 0; }
        if (c != px_c(g_pl.x)) g_pl.facing = c > px_c(g_pl.x) ? 1 : -1;
        if (g_pl.use_t <= 0 && tool) { s_act = (uint8_t)tool; g_pl.use_t = g_items[tool].speed / 30.0f; }
        g_pl.mine_t += dt * power;
        if (g_pl.mine_t < need) return 0;
    } else s_undo[u].what = 0;
    g_take_bag = 1;                                            /* it comes to the explorer wherever the cursor is */
    if (wall) { net_wall_op(c, r, W_NONE); audio_sfx(SFX_CHOP, 0.7f); }
    else net_mine_tile(c, r);
    g_take_bag = 0;
    g_pl.mine_c = -1; g_pl.mine_t = 0; s_why_t = 0;
    return 1;
}

static void build_tick(float dt) {
    const MoteInput *in = mote->input();
    static float rep[4]; static uint8_t did_b, did_a;          /* one press, one tile: again only after the cursor has moved */
    static const int8_t D[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
    int moved = 0;
    if (g_bar_open || g_pl_freeze || (s_lb && turnable())) {                           /* the large bar or a page is over it: the buttons are not for the cursor */
        for (int k = 0; k < 4; k++) rep[k] = 0.34f;
        g_pl.mine_c = -1; g_pl.mine_t = 0; return;
    }
    for (int k = 0; k < 4; k++) {
        MoteBtnId b = (MoteBtnId)(MOTE_BTN_UP + k);
        int go = 0;
        if (mote_just_pressed(in, b)) { go = 1; rep[k] = 0.34f; }
        else if (mote_pressed(in, b)) { rep[k] -= g_dt; if (rep[k] <= 0) { go = 1; rep[k] += 0.075f; if (rep[k] < 0) rep[k] = 0; } }
        if (go && cur_in_reach(g_cur_c + D[k][0], g_cur_r + D[k][1])) { g_cur_c += D[k][0]; g_cur_r += D[k][1]; moved = 1; }
    }
    if (moved) { did_a = did_b = 0; s_why_t = 0; audio_sfx(SFX_TICK, 0.18f); }
    uint8_t held = g_pl.inv[g_pl.hot].item; int k = kind_of(held);
    int a = mote_pressed(in, MOTE_BTN_A) && !(s_mute & 1), b = mote_pressed(in, MOTE_BTN_B) && !(s_mute & 2);
    if (mote_just_pressed(in, MOTE_BTN_A)) did_a = 0;
    if (mote_just_pressed(in, MOTE_BTN_B)) did_b = 0;
    int dig = a;
    if (b && !a) {
        if (k == IK_BLOCK || k == IK_WALL) {
            if (!did_b) {
                did_b = 1;
                const char *w = place_why(held, g_cur_c, g_cur_r);
                if (w) { why(w); if (mote_just_pressed(in, MOTE_BTN_B)) audio_sfx(SFX_TICK, 0.4f); }
                else if (place_at(g_cur_c, g_cur_r)) { g_deeds |= DEED_CURSOR; s_why_t = 0; }
            }
        } else if (k == IK_PICK || k == IK_AXE || k == IK_HAMMER) { if (!did_b && take_at(g_cur_c, g_cur_r, dt)) did_b = 1; return; }
        else why("LB: CHOOSE A BLOCK");
    }
    if (dig) { if (!did_a && take_at(g_cur_c, g_cur_r, dt)) did_a = 1; }
    else { g_pl.mine_c = -1; g_pl.mine_t = 0; }
}
/* for the screen: the reason (also while nothing is pressed), or 0. Where something stands already
 * there is nothing to complain about: it can be taken away */
const char *ctl_why(void);
const char *ctl_why(void) {
    if (s_why_t > 0) return s_why;
    uint8_t h = g_pl.inv[g_pl.hot].item; int k = kind_of(h);
    return (k == IK_BLOCK || k == IK_WALL) && !ctl_taken() ? place_why(h, g_cur_c, g_cur_r) : 0;
}

/* ------------------------------------------------------ one thumb, one way ---- */
/* While B is held the last sideways direction pressed DURING this hold is remembered: slide the thumb from RIGHT
 * to UP or DOWN and it means RIGHT and UP, RIGHT and DOWN, and the explorer walks on by himself. UP or DOWN pressed
 * first means straight up or down. Between two directions nothing is pressed for a moment: the feet wait, nothing
 * new is begun, nothing is forgotten.
 * Bows, the hook, the hammer and potions have no slide: they look for their target over a wide angle. */
#define SLIDE_T   0.22f
#define SETTLE_T  (s_ex ? 0.30f : 0.15f) /* a block in hand: this long before the first wall block, time to slide on or to press a direction */
static int8_t  s_ex, s_ey, s_side;       /* what the thumb means; the side remembered */
static uint8_t s_thumb, s_gap, s_pend;   /* B is held; between two directions; a first block still waits */
static float   s_gap_t, s_flat_t;
static struct { int16_t c, r; } s_lv[2]; static uint8_t s_lv_n;        /* the first two wall blocks of this hold of B */
static void thumb(void) {
    int k = kind_of(g_pl.inv[g_pl.hot].item), x = s_fin.held[MOTE_BTN_RIGHT] - s_fin.held[MOTE_BTN_LEFT], y = s_fin.held[MOTE_BTN_UP] - s_fin.held[MOTE_BTN_DOWN];
    if (!s_fin.held[MOTE_BTN_B] || g_pl.grap == 2 || k == IK_BOW || k == IK_GRAPPLE || k == IK_CONSUME || k == IK_HAMMER) {
        s_thumb = s_gap = 0; s_side = s_ex = s_ey = 0; s_gap_t = s_flat_t = 0; return;
    }
    int ox = s_ex, oy = s_ey;
    s_thumb = 1; s_gap = 0;
    if (x) s_side = (int8_t)x;
    if (x || y) { s_ex = (int8_t)(x ? x : s_side); s_ey = (int8_t)y; s_gap_t = 0; }
    else if ((s_ex || s_ey) && (s_gap_t += g_dt) <= SLIDE_T) s_gap = 1;
    else s_ex = s_ey = 0;
    if (!s_ey && ox == s_ex && !oy) s_flat_t += g_dt; else s_flat_t = 0;
    int go = s_gap || (!x && g_tgt >= 0) ? 0 : s_ex;           /* the feet wait while the thumb is on its way; in a fight nobody walks by himself */
    s_fin.held[MOTE_BTN_RIGHT] = go > 0; s_fin.held[MOTE_BTN_LEFT] = go < 0;
    s_fin.held[MOTE_BTN_UP] = s_ey > 0; s_fin.held[MOTE_BTN_DOWN] = s_ey < 0;
}

/* ------------------------------------------------------------ LB, RB, bar ---- */
static void drink_potion(int slot);
static void ctl_buttons(void) {
    const MoteInput *in = mote->input();
    s_fin = *in;
    if (!mote_pressed(in, MOTE_BTN_A)) s_mute &= (uint8_t)~1; else if (mote_just_pressed(in, MOTE_BTN_A)) s_mute &= (uint8_t)~1;
    if (!mote_pressed(in, MOTE_BTN_B)) s_mute &= (uint8_t)~2; else if (mote_just_pressed(in, MOTE_BTN_B)) s_mute &= (uint8_t)~2;
    s_tap_t += g_dt;

    if (mote_just_pressed(in, MOTE_BTN_LB)) { s_lb = 1; s_lb_t = 0; }
    if (s_lb) {
        int turn = g_build_on && !g_bar_open && turnable(), d = mote_just_pressed(in, MOTE_BTN_RIGHT) - mote_just_pressed(in, MOTE_BTN_LEFT);
        s_lb_t += g_dt;
        if (turn && d) { piece_turn_item(g_pl.inv[g_pl.hot].item, d); s_lb = 2; g_turns += g_turns < 255; s_why_t = 0; audio_sfx(SFX_TICK, 0.5f); }      /* LB + sideways: the piece turns */
        if (!mote_pressed(in, MOTE_BTN_LB)) {
            if (s_lb == 2 || (turn && s_lb_t > HOLD_T)) { s_lb = 0; goto turned; }
            s_lb = 0;
            if (g_bar_open) { g_bar_open = 0; s_mute = 3; audio_sfx(SFX_TICK, 0.4f); }
            else if (g_build_on) hot_next_build();
            else { hot_set((g_pl.hot + HOTBAR - 1) % HOTBAR); g_taps++; }
        } else if (!g_bar_open && !turn && s_lb_t > HOLD_T) { g_bar_open = 1; g_deeds |= DEED_BAR; audio_sfx(SFX_TICK, 0.7f); }
    }
turned:
    if (mote_just_pressed(in, MOTE_BTN_RB) && !g_bar_open) {
        if (g_build_on == 2) build_end();
        else { s_rb = 1; s_rb_t = 0; s_rb_dbl = s_tap_t < TWICE_T && builds(g_pl.inv[s_tap_slot].item); }
    } else if (s_rb) {
        s_rb_t += g_dt;
        if (!mote_pressed(in, MOTE_BTN_RB)) {
            s_rb = 0;
            if (g_build_on) build_end();
            else if (s_rb_dbl) { hot_set(s_tap_slot); build_begin(2); s_tap_t = 9; }
            else { s_tap_slot = g_pl.hot; s_tap_t = 0; hot_set((g_pl.hot + 1) % HOTBAR); g_taps++; }
        } else if (!g_build_on && s_rb_t > HOLD_T) build_begin(1);
    }
    if (g_bar_open) {
        int h = g_pl.hot;
        if (mote_just_pressed(in, MOTE_BTN_LEFT))  h = (h & 4) | ((h + 3) & 3);
        if (mote_just_pressed(in, MOTE_BTN_RIGHT)) h = (h & 4) | ((h + 1) & 3);
        if (mote_just_pressed(in, MOTE_BTN_UP) || mote_just_pressed(in, MOTE_BTN_DOWN)) h ^= 4;
        hot_set(h);
        if (mote_just_pressed(in, MOTE_BTN_B))
            for (int i = INV_SLOTS - 1; i >= 0; i--) if (g_pl.inv[i].item == I_POTION_HEAL) { drink_potion(i); break; }
    }
    if (g_bar_open || g_build_on) memset(&s_fin, 0, sizeof s_fin);
    s_fin.held[MOTE_BTN_LB] = s_fin.held[MOTE_BTN_RB] = s_fin.just_pressed[MOTE_BTN_LB] = s_fin.just_pressed[MOTE_BTN_RB] = 0;
    if (s_mute & 1) s_fin.held[MOTE_BTN_A] = s_fin.just_pressed[MOTE_BTN_A] = 0;
    if (s_mute & 2) s_fin.held[MOTE_BTN_B] = s_fin.just_pressed[MOTE_BTN_B] = 0;
    thumb();
}

/* -------------------------------------------------------------------- aim ---- */
/* the hook: does a line from the hand at this angle find a hold? the same things hold it as in grapple_fire_fly() */
static int s_hook, s_hook_c, s_hook_r;   /* a hold was found: marked on the screen */
static int hook_ray(float a, float *hx, float *hy) {
    float dx = g_pl.facing * cosf(a), dy = -sinf(a);
    for (float d = 6; d < GRAP_FAR - 3; d += 2) {
        int x = (int)(g_pl.x + dx * d), y = (int)(g_pl.y - 8.0f + dy * d);
        if (world_solid_px(x, y) || fg_at(x / TILE, y / TILE) == T_TRUNK || world_branch_px(x, y) || world_canopy_px(x, y)) { *hx = (float)x; *hy = (float)y; return 1; }
    }
    return 0;
}
/* UP: the highest hold overhead, from straight up to well ahead; sideways: the farthest ahead, level to steep */
static float hook_aim(int up) {
    float best = 14, ba = up ? AIM_MAX : 0; s_hook = 0;
    for (int i = 0; i <= 10; i++) {
        float a = up ? AIM_MAX - i * 0.0873f : i * 0.0873f, x, y; if (!hook_ray(a, &x, &y)) continue;
        float ah = (x - g_pl.x) * g_pl.facing, hi = g_pl.y - 8.0f - y, q = up ? hi + ah * 0.25f : ah + hi * 0.4f;
        if (q > best + 1) { best = q; ba = a; s_hook = 1; s_hook_c = (int)x / TILE; s_hook_r = (int)y / TILE; }
    }
    return ba;
}
static void aim_new(float dt) {
    const MoteInput *in = pin(); (void)dt;
    int x = mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT), y = mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN);
    if (s_thumb) { x = s_ex; y = s_ey; }
    s_ax = (int8_t)(x || y ? x : g_pl.facing); s_ay = (int8_t)y;
    s_hook = 0;
    if (s_snap && g_pl.use_t > 0) return;
    s_snap = 0;
    s_aim_ang = y == 0 ? 0 : x ? y * 0.7854f : y * AIM_MAX;
    if (kind_of(g_pl.inv[g_pl.hot].item) == IK_GRAPPLE && !g_pl.grap && y >= 0) s_aim_ang = hook_aim(y > 0);
}

/* ---------------------------------------------------------- what B digs at ---- */
static int natural(uint8_t t) {
    switch (t) {
    case T_DIRT: case T_GRASS: case T_STONE: case T_SAND: case T_SNOW: case T_EBON: case T_CLAY: case T_COPPER: case T_IRON:
    case T_GOLD: case T_DEMONITE: case T_ASH: case T_HELLSTONE: case T_OBSIDIAN: case T_TRUNK: case T_MUSH: return 1;
    }
    return 0;
}
static int piece(uint8_t t) {            /* things that stand somewhere: only the building cursor takes them */
    switch (t) {
    case T_WORKBENCH: case T_FURNACE: case T_ANVIL: case T_CHEST: case T_DOOR_C: case T_DOOR_O: case T_ALTAR: case T_TABLE: case T_CHAIR:
    case T_LANTERN: case T_FIREPLACE: case T_BED_L: case T_BED_R: case T_BOOKCASE: return 1;
    }
    return 0;
}
static int built(uint8_t t) { return t == T_WOOD || t == T_ROOF || t == T_BRICK_CLAY || t == T_BRICK_STONE || t == T_PLATFORM || t == T_BEAM || t >= T_RAIL_WOOD; }
static int house_wall(int c, int r) { int w = BG_WALL(bg_at(c, r)); return w == W_WOOD || w >= W_GLASS; }
/* -1 leave it alone, 0 nothing there, 1 dig it */
static int dig_ok(int c, int r) {
    uint8_t t = fg_at(c, r), held = g_pl.inv[g_pl.hot].item;
    int k = kind_of(held), solid = g_tiles[t].solid == 1;
    if (t == T_AIR || !g_tiles[t].hardness || r >= WROWS - 2 || (unsigned)c >= WCOLS) return 0;
    if (piece(t)) return solid ? -1 : 0;
    if (piece(fg_at(c, r - 1)) && solid) return -1;            /* never the ground from under a chest or a table */
    if (natural(t)) {
        if (k == IK_PICK || k == IK_AXE || t == T_TRUNK) return 1;
        static const int8_t nb[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int i = 0; i < 5; i++)                            /* part of a house: only with a pick or axe in hand */
            if (house_wall(c + nb[i][0], r + nb[i][1]) || built(fg_at(c + nb[i][0], r + nb[i][1]))) return solid ? -1 : 0;
        return 1;
    }
    if (g_tiles[t].axe) return solid ? -1 : 0;                 /* roofs, platforms, torches: only the cursor */
    return solid ? -1 : 0;                                     /* planks and bricks too: a house is taken apart with the cursor */
}
static int s_dig_c, s_dig_r; static uint8_t s_dig_no;
static int dig_try(int c, int r) {       /* 1 found, -1 stop looking, 0 go on */
    int q = dig_ok(c, r);
    if (q > 0) { s_dig_c = c; s_dig_r = r; return 1; }
    if (q < 0) { s_dig_no = piece(fg_at(c, r - 1)) ? 2 : 1; return -1; }
    return g_tiles[fg_at(c, r)].solid == 1 ? -1 : 0;
}
/* Where the explorer must not walk on yet: stairs whose step is not cut, a bridge whose plank is not laid. */
static uint8_t s_edge; static int16_t s_edge_c;
static uint8_t s_no_step;                /* tunnel and stairs down: do not climb the block that is about to go */
static int solid_t(int c, int r) { return g_tiles[fg_at(c, r)].solid == 1; }
static int floor_t(int c, int r) { return g_tiles[fg_at(c, r)].solid != 0; }
/* Walks the next columns in advance and finds the first block that is in the way of a body two blocks high:
 * level for the tunnel, one up a block for stairs up, one down a block for stairs down. */
static int dig_way(int f, int far) {
    int c = px_c(g_pl.x + f * (P_HW - 1.0f)), rf = feet_row(), q;   /* the column of the front foot; touching the next one does not count */
    if (s_ay && !g_pl.on_ground && !g_pl.in_liquid) {          /* dropping onto the next step: go on from where the feet will be */
        int k = 0; if (s_ay > 0) return 0;
        while (k < 2 && !floor_t(px_c(g_pl.x), rf + 1)) { rf++; k++; }
        if (!floor_t(px_c(g_pl.x), rf + 1)) return 0;
    }
    for (int h = 0; h < 2; h++) {                              /* buried, or a trunk one stands at */
        int own = px_c(g_pl.x); if (!solid_t(own, rf - h) && (s_ay || fg_at(own, rf - h) != T_TRUNK)) continue;
        if ((q = dig_try(own, rf - h)) != 0) return q > 0;
    }
    for (int d = 1; d <= far; d++) {
        int n = c + f, need[3][2], k = 0;
        int step = s_ay > 0 && solid_t(n, rf);                 /* stairs up: this block stays, it is the next step */
        int drop = s_ay < 0 && floor_t(n, rf + 1);
        if (step) { need[k][0] = n; need[k++][1] = rf - 1; need[k][0] = c; need[k++][1] = rf - 2; need[k][0] = n; need[k++][1] = rf - 2; }
        else {
            need[k][0] = n; need[k++][1] = rf - 1; need[k][0] = n; need[k++][1] = rf;
            if (drop) { need[k][0] = n; need[k++][1] = rf + 1; }
        }
        for (int i = 0; i < k; i++) {
            if (!solid_t(need[i][0], need[i][1]) && !(s_ay == 0 && fg_at(need[i][0], need[i][1]) == T_TRUNK)) continue;
            if (s_ay < 0 && d == 1) { s_edge = 1; s_edge_c = (int16_t)n; }
            return dig_try(need[i][0], need[i][1]) > 0;
        }
        if (step) rf--; else if (s_ay < 0) { if (!floor_t(n, rf + 1)) rf++; if (!floor_t(n, rf + 1)) return 0; }
        c = n;
    }
    return 0;
}
static int dig_find(void) {
    int f = s_ax ? s_ax : g_pl.facing, c = px_c(g_pl.x), rf = feet_row(), q, k = kind_of(g_pl.inv[g_pl.hot].item);
    int far = g_pl.inv[g_pl.hot].item == I_RIFT_PICK ? 8 : 3;     /* the Grasper's pick reaches through its rift */
    s_dig_no = 0;
    if (k == IK_SWORD || k == IK_BOW) far = s_ay == 0 || s_ax ? 2 : 3;
    if (s_ay == 0 || s_ax) return dig_way(f, far);
    for (int d = 0; d < far; d++) {                            /* straight up or down, as wide as the explorer needs */
        q = dig_try(c, s_ay < 0 ? rf + 1 + d : rf - 2 - d);
        if (q > 0) return 1;
        if (q < 0) return 0;
    }
    return 0;
}
static uint8_t s_told;                   /* said once for each time B is held */
static float s_nudge;                    /* shafts: to the middle of the tile */
static int dig_do(float dt, int fresh) { /* 1 = busy with it */
    uint8_t t = fg_at(s_dig_c, s_dig_r), tool = (uint8_t)best_tool(g_tiles[t].axe ? IK_AXE : IK_PICK);
    const TileDef *td = &g_tiles[t];
    g_ret_c = s_dig_c; g_ret_r = s_dig_r;
    if (!tool) { if (npc_boss_kind()) return 0; if (fresh || !s_told) ui_toast(td->axe ? "YOU NEED AN AXE" : "YOU NEED A PICK"); s_told = 1; return 0; }
    const ItemDef *d = &g_items[tool];
    if (!td->axe && td->min_power > d->power) { if (fresh || !s_told) { ui_toast("TOO HARD: YOU NEED A BETTER PICK"); audio_sfx(SFX_TICK, 0.6f); } s_told = 1; return 0; }
    if (g_pl.mine_c != s_dig_c || g_pl.mine_r != s_dig_r) { g_pl.mine_c = (int16_t)s_dig_c; g_pl.mine_r = (int16_t)s_dig_r; g_pl.mine_t = 0; }
    if (g_pl.use_t <= 0) {
        s_act = tool; g_pl.use_t = d->speed / 30.0f;
        if (d->kind == IK_AXE) { melee_hit(tool, d); audio_sfx(SFX_SWING, 0.8f); }
    }
    s_hold_dug = 1;
    if (s_ax && s_ay) g_deeds |= DEED_STAIRS;
    if (s_ay <= 0 && s_ax && g_tiles[t].solid == 1) s_no_step = 1;
    if (s_ax == 0 && s_ay) s_nudge = px_c(g_pl.x) * TILE + TILE / 2;
    g_pl.mine_t += dt * d->power * (s_ax && s_ay ? 1.5f : 1.0f);   /* stairs: three blocks for each step, at the pace of the tunnel */
    if (g_pl.mine_t >= td->hardness * 8.0f) { net_mine_tile(s_dig_c, s_dig_r); g_pl.mine_t = 0; if (s_ax && !s_ay && solid_t(px_c(g_pl.x), feet_row() - 2) && g_dug < 200) g_dug++; }
    return 1;
}

/* --------------------------------------------------------------- fighting ---- */
/* bows, guns and staffs: the nearest enemy in sight within 50 degrees of the direction held, so that
 * sideways and UP together leave nothing out; the closer to the direction held the better */
static int shot_at(float range) {
    float dx = (float)s_ax, dy = (float)-s_ay, n = dx && dy ? 0.7071f : 1.0f;
    return npc_in_sight(g_pl.x, g_pl.y - 10.0f, dx * n, dy * n, range, 0.64f);
}
static float shot_angle(int e) {         /* leads the target and allows for the arrow's fall */
    float x0 = g_pl.x, y0 = g_pl.y - 10.0f, tx = g_en[e].x, ty = g_en[e].y, t = 0, ax = tx, ay = ty;
    for (int i = 0; i < 4; i++) {
        ax = tx + g_en[e].vx * t * 0.8f - x0; ay = ty - y0 - 120.0f * t * t;
        t = sqrtf(ax * ax + ay * ay) / 195.0f; if (t > 0.9f) t = 0.9f;
    }
    return atan2f(ay, ax);
}
static void shoot_bow(uint8_t item, int fresh, float dx, float dy, int aimed);
static void weapon_use(uint8_t w, int e, int fresh) {
    if (g_pl.use_t > 0) return;
    const ItemDef *d = &g_items[w];
    if (e >= 0 && fabsf(g_en[e].x - g_pl.x) > 3) g_pl.facing = g_en[e].x > g_pl.x ? 1 : -1;
    s_act = w;
    if (blade(w)) {
        g_pl.use_t = d->speed / 30.0f; audio_sfx(SFX_SWING, 0.8f); melee_hit(w, d);
        if (e >= 0) s_snap = 1;                                /* keeps facing it through the swing */
        s_aim_ang = 0;
    } else {
        float dx, dy;
        if (e >= 0) {
            float a = shot_angle(e); dx = cosf(a); dy = sinf(a);
            g_pl.facing = dx < 0 ? -1 : 1; s_aim_ang = asinf(mote_clampf(-dy, -1, 1)); s_snap = 1;
        } else aim_dir(&dx, &dy);
        shoot_bow(w, fresh, dx, dy, e >= 0);
    }
}

/* ------------------------------------------------------------ things nearby ---- */
static int no_enemy_near(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        float dx = g_en[i].x - g_pl.x, dy = g_en[i].y - g_pl.y; int k = 1;
        if (!g_en[i].kind || fabsf(dx) >= 44 || fabsf(dy) >= 32) continue;
        while (k < 8 && g_tiles[fg_at(px_c(g_pl.x + dx * k / 8), px_c(g_pl.y - 8 + dy * k / 8))].solid != 1) k++;
        if (k == 8) return 0;                                  /* one behind a wall or a door does not count */
    }
    return 1;
}
static void near_find(void) {
    s_near_t = 0;
    if (g_build_on || g_bar_open || !no_enemy_near()) return;
    int c = px_c(g_pl.x), rf = feet_row();
    for (int k = 0; k < 3; k++)
        for (int h = 0; h < 2; h++) {
            int cc = c + (k == 1 ? g_pl.facing : k == 2 ? -g_pl.facing : 0); uint8_t t = fg_at(cc, rf - h);
            if (t == T_CHEST || t == T_WORKBENCH || t == T_FURNACE || t == T_ANVIL || t == T_ALTAR || t == T_BED_L || t == T_BED_R) { s_near_c = cc; s_near_r = rf - h; s_near_t = t; return; }
        }
}
/* right in front of a chest or a workbench: that comes before the trader */
int ctl_here(void) { return !g_ctl_old && s_near_t && s_near_c == px_c(g_pl.x); }
/* the small sign: what B does here; screen place of the thing, or 0 */
const char *ctl_label(int *sx, int *sy);
const char *ctl_label(int *sx, int *sy) {
    if (g_ctl_old || !s_near_t || g_state != GS_PLAY || s_hold_dug) return 0;
    int c = s_near_c, r = s_near_r, c1; uint8_t t = s_near_t;
    while (fg_at(c - 1, r) == t && c > s_near_c - 3) c--;
    c1 = c; while (fg_at(c1 + 1, r) == t && c1 < c + 3) c1++;
    while (fg_at(c, r - 1) == t && r > s_near_r - 3) r--;
    *sx = (c + c1 + 1) * TILE / 2 - g_cam_x; *sy = r * TILE - g_cam_y;
    return t == T_CHEST ? "B: OPEN" : t == T_BED_L || t == T_BED_R ? IS_NIGHT() ? "B: SLEEP" : "B: REST" : "B: CRAFT";
}
void ui_open_craft(int station);
static int interact(void) {
    const MoteInput *in = pin();
    int k = kind_of(g_pl.inv[g_pl.hot].item);
    if (mote_pressed(in, MOTE_BTN_UP) || mote_pressed(in, MOTE_BTN_DOWN)) return 0;
    if ((k == IK_BLOCK || k == IK_WALL) && (mote_pressed(in, MOTE_BTN_LEFT) || mote_pressed(in, MOTE_BTN_RIGHT))) return 0;
    if (trader_can_talk()) { g_state = GS_TRADE; audio_sfx(SFX_TICK, 0.7f); return 1; }
    if (!s_near_t) return 0;
    if (s_near_t == T_CHEST) {
        Chest *ch = world_chest_at(s_near_c, s_near_r);
        if (!ch) return 0;
        g_open_chest = ch; g_state = GS_CHEST; audio_sfx(SFX_DOOR, 0.7f);
    } else if (s_near_t == T_BED_L || s_near_t == T_BED_R) bed_use(s_near_c, s_near_r);
    else {
        ui_open_craft(s_near_t == T_WORKBENCH ? ST_WORKBENCH : s_near_t == T_FURNACE ? ST_FURNACE : s_near_t == T_ANVIL ? ST_ANVIL : ST_ALTAR);
        g_state = GS_INV; audio_sfx(SFX_TICK, 0.7f);
    }
    return 1;
}
/* doors open when walked into and close behind the explorer */
static void doors_tick(void) {
    const MoteInput *in = pin();
    int d = mote_pressed(in, MOTE_BTN_RIGHT) - mote_pressed(in, MOTE_BTN_LEFT);
    if (d) {
        int c = px_c(g_pl.x + d * (P_HW + 2)), rf = feet_row();
        for (int h = 0; h < 2; h++) if (fg_at(c, rf - h) == T_DOOR_C) {
            net_toggle_door(c, rf - h);
            int k = s_door[0].c >= 0 && s_door[0].c != c; s_door[k].c = (int16_t)c; s_door[k].r = (int16_t)(rf - h);
            break;
        }
    }
    for (int k = 0; k < 2; k++) {
        if (s_door[k].c < 0) continue;
        int c = s_door[k].c, r = s_door[k].r; float mx = c * TILE + 4, qx, qy;
        if (fg_at(c, r) != T_DOOR_O) { s_door[k].c = -1; continue; }
        if (fabsf(g_pl.x - mx) < 9 && fabsf(g_pl.y - r * TILE) < 28) continue;
        if (net_peer_pos(&qx, &qy) && fabsf(qx - mx) < 13 && fabsf(qy - r * TILE) < 28) continue;      /* not in the friend's face */
        if (npc_near_box(mx, r * TILE, 4, 14) >= 0) continue;                                          /* nor on a creature */
        net_toggle_door(c, r); s_door[k].c = -1;
    }
}

/* ------------------------------------------------- blocks while on the move ---- */
/* the next free tile in the direction held: ahead a wall two high, slanted down a floor to walk on,
 * slanted up a roof overhead, straight down or up a pillar */
static int quick_find(uint8_t item) {
    int f = s_ax ? s_ax : g_pl.facing, c = px_c(g_pl.x), rf = feet_row(), wall = kind_of(item) == IK_WALL, roof = s_ax && s_ay > 0 && !wall;
    int d0 = wall ? 0 : 1;
    if (roof) { d0 = 0; while (d0 > -3 && !fg_at(c + f * (d0 - 1), rf - 2)) d0--; if (!fg_at(c + f * (d0 - 1), rf - 2)) d0 = 0; }   /* a roof overhead starts at the wall behind him */
    for (int d = d0; d <= 3; d++)
        for (int h = 0; h < (s_ay || (!wall && kind_of(item) == IK_BLOCK && g_tiles[g_items[item].place].solid != 1) ? 1 : 2); h++) {
            int cc = s_ay && !s_ax ? c : c + f * d, r = s_ay == 0 ? rf - h : s_ay < 0 ? (s_ax ? rf + 1 : rf + d) : (s_ax ? rf - 2 : rf - 1 - d);
            if (!place_why(item, cc, r)) { g_ret_c = cc; g_ret_r = r; return 1; }
        }
    g_ret_c = s_ay && !s_ax ? c : c + f; g_ret_r = s_ay == 0 ? rf : s_ay < 0 ? rf + 1 : rf - 2;
    return 0;
}

uint8_t g_ret_ok;                        /* new controls: 0 nothing marked, 1 a tile to dig or hit, 2 a free tile to build on */
/* A block in hand, B and sideways at the edge of a gap, or the thumb slid from sideways to DOWN: a level bridge. The row is that of the ground one started from; the
 * explorer waits at the last plank until the next one lies. Two blocks of firm ground beyond it end the bridge. */
static uint8_t s_br, s_br_n; static int16_t s_br_r, s_br_c;           /* 0 none, 1 laying, 2 over, 3 out of blocks: until B is let go */
static int bridge(uint8_t held, int fresh) {
    int f = s_ax, c = px_c(g_pl.x + f * (P_HW - 1.0f)), rf = feet_row();
    if (s_br == 0) { if (!g_pl.on_ground) return 1; s_br = 1; s_br_r = (int16_t)(rf + 1); s_br_n = 0; }
    if (!g_pl.on_ground) return 1;
    if (s_br == 1 && s_br_n && rf + 1 != s_br_r) s_br = 2;     /* stepped up on the far bank, or knocked down */
    if (s_br != 1) return 1;
    s_br_r = (int16_t)(rf + 1);
    for (int d = 0; d <= 3; d++) {
        int cc = c + f * d;
        if (floor_t(cc, s_br_r)) { if (s_br_n && d == 1 && (cc - s_br_c) * f > 0 && floor_t(cc + f, s_br_r)) { s_br = 2; return 1; } continue; }
        if (d && (solid_t(cc, rf) || solid_t(cc, rf - 1))) return 1;      /* a wall: the bridge ends at it */
        s_edge = 1; s_edge_c = (int16_t)cc;
        g_ret_c = cc; g_ret_r = s_br_r; g_ret_ok = 2;
        if (g_pl.use_t > 0 || s_gap) return 1;
        uint8_t in = fg_at(cc, s_br_r);
        if (in == T_FLOWER || in == T_MUSH) { net_mine_tile(cc, s_br_r); return 1; }                      /* small plants make way */
        const char *w = place_why(held, cc, s_br_r);
        if (w) { if (fresh || !s_told) { ui_toast(in == T_TRUNK ? "A TREE IS IN THE WAY" : in ? "SOMETHING IS IN THE WAY" : w); s_told = 1; } return 1; }
        int sp = g_items[held].speed;
        if (place_at(cc, s_br_r)) { if (s_br_n) g_deeds |= DEED_BRIDGE; g_pl.use_t = sp / 30.0f; s_br_n = 1; s_br_c = (int16_t)cc; if (!g_pl.inv[g_pl.hot].item) s_br = 3; }
        return 1;
    }
    return 1;
}
static int gap_ahead(void) {            /* the next step would be a fall */
    int n = px_c(g_pl.x + s_ax * (P_HW - 1.0f)) + s_ax, rf = feet_row();
    return g_pl.on_ground && !floor_t(n, rf + 1) && !solid_t(n, rf) && !solid_t(n, rf - 1);
}
static float s_fight_t;
static void use_new(float dt) {
    const MoteInput *in = pin();
    uint8_t held = g_pl.inv[g_pl.hot].item; int k = kind_of(held);
    int b = mote_pressed(in, MOTE_BTN_B), fresh = mote_just_pressed(in, MOTE_BTN_B);
    s_no_step = 0; s_nudge = 0; s_edge = 0; g_ret_ok = 0; g_tgt = -1;
    if (!b) { s_hold_dug = 0; s_told = 0; s_br = 0; s_lv_n = 0; }
    near_find();
    if (fresh && k != IK_CONSUME && interact()) { g_pl.mine_c = -1; return; }
    if (k == IK_GRAPPLE) { if (s_hook) { g_ret_c = s_hook_c; g_ret_r = s_hook_r; g_ret_ok = 1; } return; }
    if (k == IK_CONSUME || k == IK_HAMMER) {
        s_act = 0; pick_target();
        g_ret_ok = k == IK_HAMMER && BG_WALL(bg_at(g_ret_c, g_ret_r));
        use_item(dt); return;
    }
    if (s_br == 3 && !kind_of(held)) {                         /* the last plank is laid: stand still, do not start to dig */
        s_edge = 1; s_edge_c = (int16_t)(px_c(g_pl.x + g_pl.facing * (P_HW - 1.0f)) + g_pl.facing);
        if (floor_t(s_edge_c, feet_row() + 1)) s_edge = 0;
        if (s_told != 2) { s_told = 2; ui_toast("NO BLOCKS LEFT"); }
        return;
    }
    if (k != IK_BLOCK && k != IK_WALL) s_pend = 0;
    int level = s_thumb && s_ex && !s_ey;
    if (k == IK_BLOCK && b && s_ax && g_items[held].place < T_RAIL_WOOD && g_tiles[g_items[held].place].solid && (s_ay < 0 || (level && (s_br || gap_ahead())))) {
        s_pend = 0;
        if (s_ay < 0 && s_lv_n && s_lv_n <= 2)                 /* a wall begun just before the thumb slid on to DOWN: back into the bag */
            for (int i = 0; i < s_lv_n; i++) if (g_items[held].place == fg_at(s_lv[i].c, s_lv[i].r)) { g_take_bag = 1; net_mine_tile(s_lv[i].c, s_lv[i].r); g_take_bag = 0; }
        s_lv_n = 9;
        s_act = 0; g_pl.mine_c = -1;
        if (s_br == 3) s_br = 1;                               /* refilled from the bag */
        bridge(held, fresh);
        g_aim_x = g_ret_c * TILE + TILE / 2; g_aim_y = g_ret_r * TILE + TILE / 2;
        return;
    }
    if (k == IK_BLOCK && s_ax && g_tiles[g_items[held].place].solid == 1 && gap_ahead() && !floor_t(px_c(g_pl.x) + s_ax, feet_row() + 3)) g_at_gap = 1;
    if (k == IK_BLOCK || k == IK_WALL) {                       /* never digs with a block in hand */
        s_act = 0; g_pl.mine_c = -1;
        if (b && s_ex && k == IK_BLOCK) s_no_step = 1;        /* nobody climbs the wall being built */
        int flat = s_thumb && !s_ey, wait = b && (s_gap || (flat && s_flat_t < SETTLE_T)), now = b ? !wait : s_pend;      /* a short press places when B is let go */
        s_pend = (uint8_t)(b && ((flat && wait && s_flat_t < SETTLE_T) || (s_gap && s_pend)));
        int roof = b && s_ax && s_ay > 0 && k == IK_BLOCK, got = quick_find(held);
        if (roof && s_thumb) {                                 /* he waits under the last piece until the next one lies; with nothing to build on he stays */
            int c = px_c(g_pl.x), n = c + s_ax;
            if (got ? (g_ret_c - c) * s_ax <= 1 : !fg_at(n, feet_row() - 2)) { s_edge = 1; s_edge_c = (int16_t)n; }
        }
        if (got) {
            g_ret_ok = 2;
            if (now && g_pl.use_t <= 0) { int sp = g_items[held].speed; int c0 = g_ret_c, r0 = g_ret_r; if (place_at(c0, r0)) { g_pl.use_t = sp / 30.0f; if (b && flat && s_lv_n < 2) { s_lv[s_lv_n].c = (int16_t)c0; s_lv[s_lv_n++].r = (int16_t)r0; } else s_lv_n = 9; } }
        } else if (fresh) { const char *w = place_why(held, g_ret_c, g_ret_r); if (w) ui_toast(w); }
        g_aim_x = g_ret_c * TILE + TILE / 2; g_aim_y = g_ret_r * TILE + TILE / 2;
        return;
    }
    /* a tool, a weapon or nothing in hand */
    uint8_t w = weapon_now(); int e = -1;
    if (w && kind_of(w) == IK_BOW) { e = shot_at(k == IK_BOW ? 116.0f : 72.0f); if (e < 0) e = npc_near_box(g_pl.x, g_pl.y - 8.0f, 20.0f, 14.0f); }   /* one at your back too */
    else if (w) { float rr = g_wfx[w].reach; e = npc_near_box(g_pl.x, g_pl.y - 8.0f, 18.0f + rr, 10.0f + rr); }
    g_tgt = e;
    if (e >= 0 && b) s_fight_t = 0.9f; else if (s_fight_t > 0) s_fight_t -= dt;
    int fight = e < 0 && w && s_fight_t > 0;                   /* knocked back out of reach: the weapon stays in the hand */
    int dig = dig_find();                                      /* also in a fight: nobody walks off the stairs */
    if (e >= 0 || fight) dig = 0;
    if (!b) s_edge = 0;
    if (dig) { g_ret_c = s_dig_c; g_ret_r = s_dig_r; g_ret_ok = 1; }
    if (!b) { g_pl.mine_c = -1; g_pl.mine_t = 0; return; }
    if (e >= 0) {
        int a = kind_of(s_act); if (s_act != w && (a == IK_PICK || a == IK_AXE)) g_pl.use_t = 0;      /* an enemy in reach: no waiting for the pick */
        g_pl.mine_c = -1; weapon_use(w, e, fresh); return;
    }
    if (fight && blade(w)) { g_pl.mine_c = -1; weapon_use(w, -1, 0); return; }
    if (dig && s_gap && (s_dig_c != g_pl.mine_c || s_dig_r != g_pl.mine_r)) return;         /* the thumb is on its way: begin nothing new */
    if (dig && dig_do(dt, fresh)) return;
    g_pl.mine_c = -1;
    if (s_dig_no && !dig && !s_told && (fresh || s_hold_dug || (s_ax && s_ay))) { s_told = 1; ui_toast(s_dig_no == 2 ? "SOMETHING STANDS ON IT" : "HOLD RB TO TAKE THINGS AWAY"); }
    if (k == IK_SWORD || (k == IK_BOW && !s_hold_dug)) { weapon_use(k == IK_BOW ? held : w, -1, fresh); return; }
    if (blade(w) && !no_enemy_near()) { weapon_use(w, -1, 0); return; }     /* one is coming */
    if (g_pl.use_t <= 0 && (k == IK_PICK || k == IK_AXE)) {    /* nothing there: the arm keeps its rhythm */
        const ItemDef *d = &g_items[held];
        s_act = held; g_pl.use_t = d->speed / 30.0f;
        if (k == IK_AXE) { melee_hit(held, d); audio_sfx(SFX_SWING, 0.8f); }
    }
}
static void bar_refill(const uint8_t *was) {
    for (int i = 0; i < HOTBAR; i++) {
        if (!was[i] || g_pl.inv[i].item) continue;
        for (int j = HOTBAR; j < INV_SLOTS; j++) if (g_pl.inv[j].item == was[i]) { g_pl.inv[i] = g_pl.inv[j]; g_pl.inv[j] = (Slot){ 0, 0 }; break; }
    }
}
