/* TerraMote — the next step. A step is over when the player has DONE it. The first ones teach the buttons
 * and stay on the screen; the later ones show once and can always be read on the GAME page. */
#include "terra.h"
#include <string.h>

void ui_toast_drop(const char *msg);
static uint8_t s_step;                   /* kept as "step" */
static float   s_show, s_look;
uint16_t       g_steps_flags;

static int pick_power(void) {
    int p = 0;
    for (int i = 0; i < INV_SLOTS; i++) if (g_items[g_pl.inv[i].item].kind == IK_PICK && g_items[g_pl.inv[i].item].power > p) p = g_items[g_pl.inv[i].item].power;
    return p;
}
static int near_or_own(int station, uint8_t item) { return ((stations_near() >> station) & 1) || inv_count(item); }

static const char *const k_step[] = {
    "LEFT / RIGHT: WALK", "A: JUMP", "STAND BY A TREE AND HOLD B", "MENU: CRAFT A WORKBENCH", "CHOOSE THE WORKBENCH WITH LB / RB, B: PLACE IT",
    "HOLD RB: BUILD A HOUSE TILE BY TILE", "PUT A DOOR IN YOUR HOUSE BEFORE NIGHT", "DIG 20 STONE, CRAFT A FURNACE",
    "DIG IRON, MAKE BARS AT THE FURNACE", "MAKE AN ANVIL AT THE FURNACE", "MAKE A COPPER PICK AT THE ANVIL", "A CHEST ABOVE GROUND BRINGS A TRADER",
    "MAKE AN IRON PICK", "WEAR HELMET, ARMOR AND LEGGINGS", "MAKE A GOLD PICK", "MAKE A " NM_HOWLER_CALL " AT AN ALTAR IN A CAVE",
    "CALL THE " NM_HOWLER " AT NIGHT", "MAKE A " NM_PICK_VIOLET, "DIG " NM_ROCK_EMBER " IN THE UNDERWORLD, MAKE " NM_BAR_EMBER "S",
    "ALTAR: MAKE A " NM_HERALD_CALL ", CALL THE HERALD AT NIGHT", "ALTAR: MAKE A " NM_GRASPER_CALL ", CALL THE GRASPER IN A CAVE",
    "ALTAR: MAKE A " NM_VIPER_CALL ", CALL THE VIPER IN THE UNDERWORLD" };
enum { N_STEP = sizeof k_step / sizeof *k_step, BUTTONS = 7 };

static int done(int s) {
    switch (s) {
    case 0:  return g_deeds & DEED_WALK;
    case 1:  return g_deeds & DEED_JUMP;
    case 2:  return inv_count(I_WOOD) >= 10 || near_or_own(ST_WORKBENCH, I_WORKBENCH);
    case 3:  return near_or_own(ST_WORKBENCH, I_WORKBENCH);
    case 4:  return (stations_near() >> ST_WORKBENCH) & 1;
    case 5:  return g_deeds & DEED_CURSOR;
    case 6:  return g_deeds & DEED_DOOR;
    case 7:  return near_or_own(ST_FURNACE, I_FURNACE);
    case 8:  return inv_count(I_IRON_BAR) >= 5 || near_or_own(ST_ANVIL, I_ANVIL);
    case 9:  return near_or_own(ST_ANVIL, I_ANVIL);
    case 10: return pick_power() >= 50;
    case 11: return trader_here();
    case 12: return pick_power() >= 65;
    case 13: return g_pl.armor[0] && g_pl.armor[1] && g_pl.armor[2];
    case 14: return pick_power() >= 80;
    case 15: return inv_count(I_SUSPICIOUS_EYE) || (g_boss_down & 1);
    case 16: return g_boss_down & 1;
    case 17: return pick_power() >= 100;
    case 18: return inv_count(I_HELL_BAR) || (g_boss_down & 8);
    case 19: return g_boss_down & 2;
    case 20: return g_boss_down & 4;
    case 21: return g_boss_down & 8;
    }
    return 0;
}
static void set(int s) { s_step = (uint8_t)s; s_show = 0; if (!net_guest()) mote->kv_save("step", &s_step, 1); }
void steps_new(void) { g_deeds = 0; g_taps = 0; set(0); }
void steps_load(void) {                  /* a world that was played before: not from the beginning */
    if (mote->kv_load("step", &s_step, 1) < 1) s_step = 0;
    if (mote->kv_load("hints", &g_steps_flags, sizeof g_steps_flags) < (int)sizeof g_steps_flags) g_steps_flags = 0;
    int p = pick_power(), at = g_boss_down & 1 ? 17 : p >= 80 ? 15 : p >= 65 ? 13 : p >= 50 ? 11 : 0;
    if (p >= 100) at = 18;
    if (s_step < at) s_step = (uint8_t)at;
    if (s_step > N_STEP) s_step = N_STEP;
    s_show = 0;
}
const char *steps_now(void) { return s_step < N_STEP ? k_step[s_step] : "EXPLORE AND BUILD"; }
/* a hint is given once, and never again in later games */
static void hint(int bit, const char *t) { g_steps_flags |= (uint16_t)bit; ui_toast(t); mote->kv_save("hints", &g_steps_flags, sizeof g_steps_flags); }
void steps_tick(float dt, int free) {    /* free: no other message on the screen */
    s_look += dt;
    if (s_look > 0.25f) { s_look = 0; if (s_step < N_STEP && done(s_step)) { ui_toast_drop(k_step[s_step]); set(s_step + 1); } }
    if (!free || g_asleep) return;
    if (g_taps >= 24 && !(g_deeds & DEED_BAR) && !(g_steps_flags & 1)) { hint(1, "HOLD LB: ALL YOUR THINGS AT ONCE"); return; }
    if (g_taps >= 48 && !(g_deeds & DEED_CURSOR) && !(g_steps_flags & 2)) { hint(2, "HOLD RB: BUILD TILE BY TILE"); return; }
    if (g_dug >= 8 && !(g_deeds & DEED_STAIRS) && !(g_steps_flags & 4)) { hint(4, "HOLD B, SLIDE UP OR DOWN: STAIRS"); return; }
    if (g_at_gap && !(g_deeds & DEED_BRIDGE) && !(g_steps_flags & 8)) { hint(8, "HOLD B AND WALK ON: A BRIDGE"); return; }
    if (s_step >= N_STEP || g_build_on || g_bar_open) return;
    if (s_show <= 0) ui_toast(k_step[s_step]);
    s_show += dt + 2.6f * (s_show <= 0);
    if (s_step < 2) { if (s_show > 3.4f) s_show = 0; }         /* walk, jump: stays until it is done */
    else if (s_step < BUTTONS && s_show > 24.0f) s_show = 0;   /* now and then */
}
