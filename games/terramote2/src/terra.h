/*
 * TerraMote — shared types, tables and module interfaces.
 * See DESIGN.md for the architecture overview.
 */
#ifndef TERRA_H
#define TERRA_H

#include "mote_api.h"
#include "mote_build.h"
#include "mote_anim.h"
#include "mote_tile.h"

/* ---- world dimensions (8px tiles; both planes live in the arena) -------- */
#define TILE      8
#define WCOLS     448
#define WROWS     248
#define WORLD_W   (WCOLS * TILE)
#define WORLD_H   (WROWS * TILE)

/* world row bands (tile rows) */
#define ROW_SURFACE_MIN 52          /* highest possible ground */
#define ROW_SURFACE_MAX 80
#define ROW_DIRT_END    104         /* dirt -> stone transition */
#define ROW_LAVA        200         /* deep caves start flooding */
#define ROW_HELL        208         /* underworld */

/* ---- foreground tile ids (order is SAVE-STABLE — append only) ----------- */
enum {
    T_AIR = 0,
    T_DIRT, T_GRASS, T_STONE, T_WOOD, T_TRUNK, T_LEAF,
    T_SAND, T_SNOW, T_EBON, T_CLAY,
    T_COPPER, T_IRON, T_GOLD, T_DEMONITE,
    T_ASH, T_HELLSTONE, T_OBSIDIAN,
    T_TORCH, T_WORKBENCH, T_FURNACE, T_ANVIL, T_CHEST,
    T_DOOR_C, T_DOOR_O, T_PLATFORM, T_ALTAR,
    T_MUSH, T_FLOWER, T_SAPLING,
    T_TABLE, T_CHAIR, T_LANTERN, T_FIREPLACE, T_CHAIN,   /* SlipPixel furniture (append only) */
    T_ROOF,                                              /* sloped shingles (diagonal autotile) */
    T_BEAM,                                              /* wooden support post (non-solid) */
    T_BRICK_CLAY, T_BRICK_STONE,                         /* crafted masonry blocks */
    /* building pieces (pieces.inc). U rises to the right, D falls to the right; which picture is
     * shown comes from the neighbours, so only the direction needs a number of its own */
    T_RAIL_WOOD, T_RAIL_STONE,
    T_STAIR_WOOD_U, T_STAIR_WOOD_D, T_STAIR_STONE_U, T_STAIR_STONE_D,
    T_HALF_WOOD_L, T_HALF_WOOD_H, T_HALF_CLAY_L, T_HALF_CLAY_H, T_HALF_STONE_L, T_HALF_STONE_H,   /* low, high */
    T_ARCH,                                              /* 24: wood, clay, stone x left, right x small, large corner, along, down */
    T_ARCH_END = T_ARCH + 23,
    T_FRAME_WOOD, T_FRAME_LEAD,
    T_CURT_RED, T_CURT_RED_END = T_CURT_RED + 3,         /* left, right, top, drawn */
    T_CURT_GREEN, T_CURT_GREEN_END = T_CURT_GREEN + 3,
    T_BED_L, T_BED_R,                                    /* pillow left, right; 4 x 2 */
    T_BOOKCASE,
    T_SLOPE, T_SLOPE_END = T_SLOPE + 11,                 /* roofs: 45, steep, low x up, down, peak, valley */
    T_COUNT
};

/* ---- wall ids (low nibble of bg plane) ----------------------------------- */
enum { W_NONE = 0, W_DIRT, W_STONE, W_WOOD, W_EBON, W_ASH, W_SNOW,
       W_GLASS, W_CLAYBRICK, W_STONEBRICK, W_COUNT };   /* nibble: max 15 */

/* bg plane packing: low nibble wall, high nibble liquid (3-bit level + lava) */
#define IS_STAIR(t)     ((t) >= T_STAIR_WOOD_U && (t) <= T_STAIR_STONE_D)
#define STAIR_UP(t)     (!(((t) - T_STAIR_WOOD_U) & 1))
#define IS_RAIL(t)      ((t) == T_RAIL_WOOD || (t) == T_RAIL_STONE)
#define IS_HALF(t)      ((t) >= T_HALF_WOOD_L && (t) <= T_HALF_STONE_H)
#define HALF_HIGH(t)    (((t) - T_HALF_WOOD_L) & 1)
#define IS_ARCH(t)      ((t) >= T_ARCH && (t) <= T_ARCH_END)
#define IS_CURTAIN(t)   ((t) >= T_CURT_RED && (t) <= T_CURT_GREEN_END)
#define IS_SLOPE(t)     ((t) >= T_SLOPE && (t) <= T_SLOPE_END)
#define BG_WALL(b)      ((b) & 0x0F)
#define BG_LIQ(b)       (((b) >> 4) & 0x07)
#define BG_IS_LAVA(b)   ((b) & 0x80)
#define BG_PACK(w,l,lv) ((uint8_t)(((w) & 0x0F) | (((l) & 0x07) << 4) | ((lv) ? 0x80 : 0)))

#include "names.h"

/* ---- items --------------------------------------------------------------- */
enum {
    I_NONE = 0,
    /* placeable blocks (map 1:1 to a tile) */
    I_DIRT, I_STONE, I_WOOD, I_SAND, I_SNOW, I_EBON, I_CLAY, I_ASH,
    I_HELLSTONE, I_OBSIDIAN, I_TORCH, I_PLATFORM,
    I_WORKBENCH, I_FURNACE, I_ANVIL, I_CHEST, I_DOOR, I_ACORN,
    /* materials */
    I_GEL, I_LENS, I_MUSHROOM, I_COIN,
    I_COPPER_ORE, I_IRON_ORE, I_GOLD_ORE, I_DEMONITE_ORE,
    I_COPPER_BAR, I_IRON_BAR, I_GOLD_BAR, I_DEMONITE_BAR, I_HELL_BAR,
    /* tools: picks / axes */
    I_PICK_WOOD, I_PICK_COPPER, I_PICK_IRON, I_PICK_GOLD, I_PICK_NIGHTMARE,
    I_AXE_WOOD, I_AXE_IRON,
    /* weapons */
    I_SWORD_WOOD, I_SWORD_COPPER, I_SWORD_IRON, I_SWORD_GOLD,
    I_SWORD_BANE, I_SWORD_VOLCANO,
    I_BOW_WOOD, I_BOW_GOLD, I_BOW_MOLTEN, I_ARROW, I_ARROW_FLAME,
    /* armor (defense) */
    I_HELM_COPPER, I_MAIL_COPPER, I_LEGS_COPPER,
    I_HELM_IRON, I_MAIL_IRON, I_LEGS_IRON,
    I_HELM_GOLD, I_MAIL_GOLD, I_LEGS_GOLD,
    I_HELM_MOLTEN, I_MAIL_MOLTEN, I_LEGS_MOLTEN,
    /* consumables / specials */
    I_POTION_HEAL, I_SUSPICIOUS_EYE, I_LIFE_CRYSTAL,
    I_GRAPPLE,                   /* append only — id maps 1:1 to its icon cell */
    I_TABLE, I_CHAIR, I_LANTERN, I_FIREPLACE, I_CHAIN,   /* SlipPixel furniture */
#include "weapon_ids.inc"                                /* GENERATED weapon variants (gen_weapons.py) */
    I_WALL_WOOD, I_WALL_STONE, I_ROOF, I_BEAM,           /* building set (append only) */
    I_BRICK_CLAY, I_BRICK_STONE,
    I_WALL_CLAYBRICK, I_WALL_STONEBRICK, I_WALL_GLASS,
    I_HAMMER_WOOD, I_HAMMER_IRON,                        /* wall-removal tools */
    I_STINGER, I_SOUL, I_CURSED_CHUNK,                   /* mob-drop weapon materials */
    I_HOME_BELL, I_CAVE_CHART, I_RUN_TEA,                /* only the trader sells them */
    I_RAIL_WOOD, I_RAIL_STONE, I_STAIR_WOOD, I_STAIR_STONE, I_HALF_WOOD, I_HALF_CLAY, I_HALF_STONE,   /* building pieces */
    I_ARCH_WOOD, I_ARCH_CLAY, I_ARCH_STONE, I_FRAME_WOOD, I_FRAME_LEAD, I_CURTAIN_RED, I_CURTAIN_GREEN,
    I_BED, I_BOOKCASE, I_SLOPE, I_SLOPE_STEEP, I_SLOPE_LOW,
    I_HOOK_CHAIN,                                        /* what the demons leave behind (append only) */
    I_BONE_HORN, I_BONE_CLOAK, I_CRACKED_IDOL, I_RIFT_PICK, I_BONE_CROWN, I_SICKLE,
    I_COUNT
};

/* item kinds */
enum { IK_NONE = 0, IK_BLOCK, IK_MATERIAL, IK_PICK, IK_AXE, IK_SWORD, IK_BOW,
       IK_AMMO, IK_ARMOR_HEAD, IK_ARMOR_BODY, IK_ARMOR_LEGS, IK_CONSUME, IK_GRAPPLE,
       IK_WALL,     /* background wall item: paints the first gap on the aim line */
       IK_HAMMER }; /* knocks back walls out (the axe stays a tree/furniture tool) */

/* weapon elements — drive on-hit status effects + hit tint */
enum { EL_NONE = 0, EL_FIRE, EL_ICE, EL_POISON, EL_HOLY, EL_DEMONIC, EL_ARCANE, EL_BLOOD, EL_NATURE };

typedef struct {
    const char *name;
    uint8_t  kind;
    uint8_t  icon;        /* cell in the items sheet */
    uint8_t  place;       /* IK_BLOCK: tile id placed */
    uint8_t  power;       /* pick/axe tier-power, armor defense, potion heal */
    uint8_t  damage;      /* weapon damage */
    uint8_t  stack;       /* max stack (1 for tools) */
    uint8_t  speed;       /* use time in frames-ish (lower = faster) */
} ItemDef;

/* combat properties per weapon item (separate table so the ItemDef list stays
 * readable). All zero = a plain weapon: no element, default knockback/reach,
 * single shot. */
typedef struct {
    uint8_t element;      /* EL_* — on-hit status + tint (0 = none) */
    uint8_t knock;        /* knockback strength (0 = default 130) */
    uint8_t reach;        /* extra melee arc half-size in px (0 = default) */
    uint8_t nshot;        /* ranged: projectiles per shot (0/1 = single) */
    uint8_t spread;       /* ranged: fan spread in degrees across nshot */
} WeaponFx;
extern const WeaponFx g_wfx[I_COUNT];
extern const ItemDef g_items[I_COUNT];

/* pick power needed per tile (0 = any pick / by hand tool) */
typedef struct {
    uint8_t solid;        /* 0 air-like, 1 solid, 2 platform (one-way) */
    uint8_t hardness;     /* mining time scale (0 = can't mine: bedrock) */
    uint8_t min_power;    /* required pick power (axe for trunk/leaf) */
    uint8_t drop;         /* item id dropped */
    uint8_t light;        /* emitted light 0..15 */
    uint8_t axe;          /* 1 = axe mines this (trees, furniture wood) */
} TileDef;
extern const TileDef g_tiles[T_COUNT];

/* ---- inventory ------------------------------------------------------------ */
#define INV_SLOTS   32          /* first 8 are the hotbar */
#define HOTBAR      8
typedef struct { uint8_t item; uint8_t count; } Slot;

/* ---- crafting -------------------------------------------------------------- */
enum { ST_NONE = 0, ST_WORKBENCH, ST_FURNACE, ST_ANVIL, ST_ALTAR };
typedef struct {
    uint8_t station;
    uint8_t out, out_n;
    struct { uint8_t item, n; } in[3];
} Recipe;
extern const Recipe g_recipes[];
extern const int    g_nrecipes;

/* ---- player ---------------------------------------------------------------- */
#define AT_BED 91
typedef struct {
    float x, y;                  /* feet-center, world px */
    float vx, vy;
    int8_t facing;               /* -1 / +1 */
    uint8_t on_ground, in_liquid;
    int16_t hp, maxhp;
    float  iframes;              /* s of invulnerability left */
    float  use_t;                /* current item-use timer (swing/mine) */
    float  mine_t;               /* accumulated mining on the target tile */
    int16_t mine_c, mine_r;      /* tile being mined (-1 = none) */
    int8_t  at_bed, _rsv;        /* AT_BED: spawn_c, spawn_r are beside a bed (older saves hold 0 or an old aim here) */
    uint8_t hot;                 /* hotbar index */
    Slot   inv[INV_SLOTS];
    uint8_t armor[3];            /* item ids: head/body/legs (I_NONE = empty) */
    int16_t spawn_c, spawn_r;
    /* appearance (character builder) */
    uint8_t hair_style, hair_col, skin_col, shirt_col, pants_col;
    float  breath;               /* drowning */
    /* grappling hook (Wormote-style ninja rope) */
    uint8_t grap;                /* 0 none · 1 flying · 2 hooked */
    float  grap_x, grap_y;       /* hook tip, world px */
    float  grap_vx, grap_vy;     /* hook velocity while flying */
    float  grap_len;             /* rope length when hooked */
} Player;
extern Player g_pl;

/* ---- enemies ---------------------------------------------------------------- */
enum { E_NONE = 0, E_SLIME_GREEN, E_SLIME_BLUE, E_SLIME_LAVA, E_ZOMBIE,
       E_EYE, E_BAT, E_SKELETON, E_HOWLER,
       E_SLIME_SAND, E_HORNET, E_CRAWLER, E_EATER, E_WRAITH, E_HAND, E_HERALD, E_SKULL, E_GRASPER, E_LUMP, E_VIPER, E_SNAKE,   /* append only (net kind ids) */
       E_COUNT };
#define IS_BOSS(k) ((k) == E_HOWLER || (k) == E_HERALD || (k) == E_GRASPER || (k) == E_VIPER)
#define FACES_LEFT(k) ((k) == E_HAND || (k) == E_SKULL || (k) == E_LUMP || (k) == E_SNAKE || IS_BOSS(k))      /* drawn facing left */
#define IS_HELPER(k) ((k) == E_HAND || (k) == E_SKULL || (k) == E_LUMP || (k) == E_SNAKE)      /* here only as long as their demon */
#define MAX_ENEMIES 20
typedef struct {
    uint8_t kind;                /* E_NONE = free */
    float  x, y, vx, vy;
    int16_t hp;
    float  t, hurt_t;            /* ai timer, hurt flash */
    float  dot_t, slow_t;        /* damage-over-time / slow status timers (s) */
    int16_t dot_dps;             /* damage per second while dot_t > 0 */
    uint8_t status_el;           /* EL_* driving the current status tint */
    int8_t  facing;
    uint8_t phase, on_ground;
    uint8_t st, pose, pose0, plan, hidden, blows, back; int8_t vis;       /* demons: what it does, the picture shown (0-15), the one before, its plan, how much stands out of the ground */
    float walk, stuck, pt, ax, ay;
    MoteAnimPlayer anim;
} Enemy;
extern Enemy g_en[MAX_ENEMIES];

/* ---- drops / projectiles / particles / floating text ----------------------- */
#define MAX_DROPS 32
typedef struct { uint8_t item, count; float x, y, vx, vy, t; } Drop;
extern Drop g_drops[MAX_DROPS];   /* in co-op ALL drops are host-owned; the guest mirrors by slot */

#define MAX_PROJ 12
typedef struct { uint8_t kind; float x, y, vx, vy, t; int16_t dmg; uint8_t hostile; uint8_t element;
                 uint8_t net; } Proj;   /* net=1: peer's arrow, cosmetic only */
enum { PR_NONE = 0, PR_ARROW, PR_ARROW_FLAME, PR_LASER, PR_CRESC };
extern Proj g_proj[MAX_PROJ];

#define MAX_PART 160
/* particle behaviour modes — each element MOVES like its element */
enum {
    PFX_BURST = 0,    /* gravity spray (mining debris, hits)            */
    PFX_TRAIL,        /* swing smear: tangential drag, quick fade       */
    PFX_EMBER,        /* fire: rises, jitters, hot->dark colour ramp    */
    PFX_CRYSTAL,      /* ice: drifts down slowly, twinkles              */
    PFX_BUBBLE,       /* poison: wobbles sideways as it floats up       */
    PFX_HOLY,         /* holy: serene rise, strong gold/white twinkle   */
    PFX_SWIRL,        /* arcane/demonic: velocity curls into spirals    */
    PFX_DROP,         /* blood: heavy droplets that fall fast           */
    PFX_LEAF,         /* nature: flutters side to side, sinking gently  */
};
typedef struct { float x, y, vx, vy, t, t0; uint16_t col; uint8_t fx; } Part;
extern Part g_part[MAX_PART];

#define MAX_FTEXT 8
typedef struct { float x, y, t; int16_t val; uint16_t col; } FText;
extern FText g_ftext[MAX_FTEXT];

/* ---- chests ------------------------------------------------------------------ */
#define MAX_CHESTS 40   /* gen places ~26; the rest are the player's */
#define CHEST_SLOTS 8
typedef struct { int16_t c, r; Slot s[CHEST_SLOTS]; } Chest;   /* c<0 = free */
extern Chest g_chests[MAX_CHESTS];

/* ---- game state ---------------------------------------------------------------- */
enum { GS_TITLE = 0, GS_CREATE, GS_GENERATING, GS_PLAY, GS_INV, GS_CHEST, GS_DEAD, GS_PAUSE,
       GS_NET_SYNC, GS_TRADE };   /* co-op: link handshake + world transfer */
extern uint8_t g_state;
extern float   g_time;           /* 0..1 day fraction (0.25 = noon, 0.75 = midnight) */
extern uint8_t g_boss_down;      /* demons beaten: bit 0 the Howler, 1 the Herald, 2 the Grasper, 3 the Viper */
extern uint8_t g_autosave_opt;   /* 0 OFF · 1 = 1min · 2 = 2min (default) · 3 = 5min — kept in the world save */
extern uint32_t g_seed;
extern const MoteApi *g_mote;
extern float  g_dt;
extern int    g_cam_x, g_cam_y;

/* every module except game.c (which owns the MOTE_GAME_MODULE static) calls
 * the engine through the shared pointer under the usual `mote` name */
#ifndef TERRA_MAIN
#define mote g_mote
#endif

#define DAY_SECONDS 420.0f       /* full cycle: 280 day + 140 night */
#define IS_NIGHT()  (g_time > 0.60f)

/* ---- world module (world.c) --------------------------------------------------- */
extern uint8_t *g_fgm, *g_bgm;   /* WCOLS*WROWS planes, arena */
static inline uint8_t fg_at(int c, int r) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return T_STONE;
    return g_fgm[r * WCOLS + c];
}
static inline uint8_t bg_at(int c, int r) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return 0;
    return g_bgm[r * WCOLS + c];
}
void world_set_fg(int c, int r, uint8_t t);
void world_generate(uint32_t seed);
int  world_gen_step(void);            /* incremental gen; returns pct done (100 = ready) */
uint8_t piece_base(uint8_t t);        /* the first form of a building piece: what its item holds; else t itself */
uint8_t piece_turn(uint8_t t, int d); /* the next form (left, right, large ...) */
int  piece_forms(uint8_t item);       /* can it be turned? */
void piece_turn_item(uint8_t item, int d);            /* LB + LEFT / RIGHT with the building cursor */
uint8_t piece_now(uint8_t item);      /* the tile this item would put down now */
int  piece_cells(uint8_t t, int8_t (*at)[2], uint8_t *what);  /* at most 8 */
int  bed_use(int c, int r);           /* B at a bed */
int  bed_there(void); int npc_boss_hp(int *max);
int  bed_wait(void);                  /* asleep, and the friend is not */
extern uint8_t g_asleep;              /* 1 pillow on the left, 2 on the right */
int  net_peer_asleep(void);
int  piece_part(int c, int r, uint8_t t);             /* steep and low roofs: 0 the lower tile of a pair, 1 the upper */
int  world_top_px(int wx, int wy);    /* top edge of the solid thing at this pixel */
int  world_low_px(int wx, int wy);    /* the first free pixel below it */
int  world_stairs(float x, float y0, float y1, float *y);      /* highest stair surface at x between y0 and y1 */
void pieces_front(uint16_t *fb);      /* railings, in front of the explorer */
int  world_solid_px(int wx, int wy);  /* solid at world pixel (platforms excluded) */
int  world_stand_px(int wx, int wy, float vy, float feet_y); /* incl. one-way platforms */
void world_liquid_tick(void);
void world_settle_liquids(void);      /* gen-time: run flow world-wide to rest */
void world_set_wall(int c, int r, uint8_t w);        /* player wall place/remove */
int  world_branch_px(int wx, int wy);                            /* on a tree branch (grapple) */
int  world_canopy_px(int wx, int wy);                            /* in a tree crown (grapple) */
int  world_canopy_stand(int wx, int wy, float vy, float feet_y); /* crown top (one-way stand) */
int  world_branch_stand(int wx, int wy, float vy, float feet_y); /* branch top (one-way stand) */
void world_title_scene(void);         /* build a real surface strip for the title */
void world_grow_tick(void);           /* grass spread, saplings, flowers */
int  world_surface_row(int c);        /* cached first-solid row per column */
int  world_surface_row_natural(int c); /* ...ignoring player-built structure (backdrop line) */

/* fog of war: the map only shows where you've been (2x2-tile chunks) */
#define EXP_W (WCOLS / 2)
#define EXP_H (WROWS / 2)
extern uint8_t g_explored[(EXP_W * EXP_H + 7) / 8];
int  world_explored(int c, int r);    /* tile coords */
void world_explore_round(int c, int r, int rx, int ry);   /* a chart: reveal an oval */
void world_explore_view(void);        /* reveal the camera view (call per play frame) */
int  world_biome(int c);              /* 0 forest 1 snow 2 desert 3 corruption */
void world_rebuild_caches(void);      /* surface cache: REQUIRED after loading planes */
void world_rebuild_biomes(void);      /* biome bands from g_seed: after loading a world */
void world_backfill_walls(void);      /* biome walls behind everything below the natural line */
void world_mine_tile(int c, int r);   /* break + drop */
int  world_place_tile(int c, int r, uint8_t tile);
int  world_hit_tree(int c, int r);    /* chop: fells trunk above, drops wood */
void world_wall_op(int c, int r, uint8_t w);         /* place / remove-with-refund */
void world_set_liq_raw(int c, int r, uint8_t packed);/* net apply: (lv&7)|lava<<3 */
void world_liquid_tick_at(int px, int py);           /* flow window around a point */
Chest *world_chest_at(int c, int r);
Chest *world_chest_create(int c, int r);
void world_chest_remove(int c, int r);

/* ---- player module (player.c) --------------------------------------------------- */
void player_reset(int full);          /* full=1 new character */
void player_tick(float dt);
void player_draw(void);
void player_draw_ghost(uint16_t *fb);               /* submit sprites */
void player_damage(int dmg, float kx);
void toggle_door(int c, int r);       /* 3-cell door flip (crush-safe) */
uint8_t player_item(void);            /* in the hand now: the chosen thing, or what the new controls took up */
extern uint8_t g_ctl_old;             /* GAME page: 1 = the controls of 2.2.0 (control.inc is skipped) */
extern uint8_t g_build_on, g_bar_open, g_ret_ok, g_take_bag, g_drop_none, g_exact;
extern int g_cur_c, g_cur_r, g_tgt;
extern int g_taps;                    /* short presses of LB / RB */
void ctl_drop(void);
void steps_new(void);
void steps_load(void);
void steps_tick(float dt, int free);
const char *steps_now(void);          /* one line for the GAME page */
int  mat_count(uint8_t item);         /* bag, and with the new controls the chests within a few steps */
struct MoteAutotile;
const struct MoteAutotile *tile_rules(uint8_t t);
void land_ghost(uint16_t *fb, uint8_t what, int wall, int c, int r, int ok);
void save_import(void);               /* the world of TerraMote 2, once */
enum { DEED_WALK = 1, DEED_JUMP = 2, DEED_BAR = 4, DEED_CURSOR = 8, DEED_DOOR = 16, DEED_STAIRS = 32, DEED_BRIDGE = 64 };
extern uint8_t g_dug, g_at_gap;
extern uint16_t g_deeds;
void world_piece_size(uint8_t t, int *w, int *h);
int  npc_near_box(float x, float y, float hw, float hh);
int  npc_in_sight(float x, float y, float ux, float uy, float range, float cosmin);
void npc_half(int i, int *hw, int *hh);
extern uint8_t g_pl_freeze;           /* co-op menus: player reads no input, physics runs */
float  player_aim(void);              /* current aim angle (net state) */
uint8_t player_clip_id(void);         /* 0 idle 1 walk 2 jump 3 swing */
/* remote player: same body/hair renderer, second recolour buffer */
typedef struct {
    float x, y, aim;
    int8_t facing;
    uint8_t clip, item, grap, hidden;
    float use_t;
    float gx, gy;                     /* grapple anchor */
} NetPeerDraw;
void player_net_alloc(void);
void player_net_palette(const uint8_t *app);  /* hair_style,hair_col,skin,shirt,pants,armor[3] */
void player_draw_net(const NetPeerDraw *v);   /* scene sprites (body+hair) */
void player_draw_net_overlay(uint16_t *fb, const NetPeerDraw *v);  /* swing + rope */
int  inv_add(uint8_t item, int n);    /* returns leftover */
int  inv_count(uint8_t item);
void inv_take(uint8_t item, int n);
int  craft_can(const Recipe *rc);
int  craft_max(const Recipe *rc);   /* how many could be crafted now */
void craft_do(const Recipe *rc);
int  stations_near(void);             /* ST_* bitmask within reach */
void player_build_palette(void);      /* appearance -> RAM palette */
void player_blit_frame(uint16_t *fb, int px, int py, int cell);  /* creator preview: body+hair, same renderer as player_draw */

/* ---- enemies module (npc.c) ------------------------------------------------------- */
void npc_reset(void);
void npc_clear_mobs(void);
void npc_tick(float dt);
void npc_draw(void);
int  npc_damage_at(float x, float y, float hw, float hh, int dmg, float kx, uint8_t element); /* sword arc */
uint16_t element_color(uint8_t el);   /* particle/FX colour for an EL_* */
void drops_add(uint8_t item, int n, float x, float y);
void drops_add_v(uint8_t item, int n, float x, float y, float vx, float vy); /* custom pop velocity */
void proj_add(uint8_t kind, float x, float y, float vx, float vy, int dmg, int hostile, uint8_t element);
void proj_add_net(uint8_t kind, float x, float y, float vx, float vy, uint8_t element); /* peer's arrow, cosmetic */
void npc_net_snapshot_begin(void);                     /* guest: mark-and-sweep enemy mirror */
void npc_net_apply(int idx, uint8_t kind, float x, float y, int hp, uint8_t flags);
void npc_net_snapshot_end(void);
void part_burst(float x, float y, uint16_t col, int n, float speed);
void part_spark(float x, float y, float vx, float vy, float life, uint16_t col, int fx_mode);
int  element_pfx(uint8_t el);                       /* EL_* -> its PFX_* behaviour */
void part_element(float x, float y, uint8_t el, int n, float speed); /* mode-mapped burst */
void ftext_add(float x, float y, int val, uint16_t col);

/* ---- fx module: lighting / sky / walls (fx.c) -------------------------------------- */
void fx_init(void);
void fx_background(uint16_t *fb, int y0, int y1);   /* set_background_cb target */
void fx_light_update(void);                          /* rebuild light window (core0) */
void fx_overlay_world(uint16_t *fb);                 /* liquids + darkness pass */
void fx_draw_flames(uint16_t *fb);                   /* animated torch/furnace flames */
uint8_t fx_light_at(int c, int r);                   /* 0..15 for spawn checks */

/* ---- the trader (trader.c) ---------------------------------------------------------- */
typedef struct { uint8_t item, n, price, tier; } Ware;    /* n of them for price coins */
void trader_reset(void);
void trader_tick(float dt);           /* host and solo: she lives here; guest: follows the messages */
void trader_draw(void);
int  trader_here(void);
int  ctl_here(void);
int  trader_can_talk(void);           /* close by, facing her, no enemy about */
int  trader_label_at(int *sx, int *sy);
void trader_net_get(int *flags, int *x, int *y);
void trader_net_set(int flags, int x, int y);
int  trader_wares(const Ware **out, int max);              /* what she has for you now */
int  trader_buy(const Ware *w);       /* 0 done, 1 too few coins, 2 bag full */
int  trader_worth(uint8_t item, int *lot);                 /* coins for `lot` of them, 0 = she does not want it */
int  trader_sell(uint8_t item);       /* one lot; 0 done, 2 bag full */
void ui_trade(uint16_t *fb);
extern int g_dead_coins;              /* coins dropped by the last death */

/* ---- ui module (ui.c) ---------------------------------------------------------------- */
void ui_hud(uint16_t *fb);
void ui_inventory(uint16_t *fb);      /* GS_INV interactive screen */
void ui_chest(uint16_t *fb);
void ui_title(uint16_t *fb);
void ui_create(uint16_t *fb);
void ui_dead(uint16_t *fb);
void ui_toast(const char *msg);
void ui_tick(float dt);

/* ---- save module (save.c) -------------------------------------------------------------- */
void game_save_start(int quit_after);  /* game.c: incremental manual save (+ optional quit) */
int  save_world_exists(void);
void save_world(void);
void save_world_begin(void);          /* incremental autosave: one step per frame */
int  save_world_step(void);           /* 1 = still saving, 0 = done/idle */
int  save_world_busy(void);
int  load_world(void);
void save_player(void);
void save_player_coop(void);          /* guest: character only, home-world position kept */
int  load_player(void);
/* shared by net.c for the world stream (same RLE as saves) */
uint8_t *save_scratch(void);
int  save_rle_pack(const uint8_t *src, int n, uint8_t *dst, int max);
int  save_rle_unpack(const uint8_t *src, int n, uint8_t *dst, int max);

/* ---- co-op module (net.c) ----------------------------------------------------------------
 * Collaborative 2-player: the HOST invites a friend into their SAVED world.
 * Host is authoritative for the world sim (enemies, drops, liquids, growth,
 * clock); each device is authoritative for its OWN player (victim-side damage).
 * Guest actions go up as semantic ops; world state comes down as raw deltas. */
enum { NOP_MINE = 1, NOP_PLACE, NOP_WALL, NOP_DOOR };
int  net_active(void);
int  net_is_host(void);
int  net_guest(void);
void net_begin(int host);             /* engine lobby (blocking) -> GS_NET_SYNC */
void net_begin_direct(int host);      /* dev/test: raw link_start, no lobby UI */
void net_stop(int notify);
void net_tick(float dt);
int  net_ready(void);                 /* handshake+transfer done: enter play */
int  net_failed(void);
int  net_progress(void);              /* 0..100 while syncing */
const char *net_phase_text(void);
int  net_peer_pos(float *x, float *y);
void net_draw_remote(void);                    /* scene sprites */
void net_draw_remote_overlay(uint16_t *fb);    /* swing arc + rope */
/* player-action wrappers: solo/host apply directly; guest predicts + sends */
void net_mine_tile(int c, int r);
int  net_place_tile(int c, int r, uint8_t tile);
void net_wall_op(int c, int r, uint8_t w);
void net_toggle_door(int c, int r);
void net_ev_dmg(float x, float y, float hw, float hh, int dmg, float kx, uint8_t el);
void net_ev_proj(uint8_t kind, float x, float y, float vx, float vy, uint8_t el);
void net_ev_chest(int c, int r, int slot, uint8_t item, uint8_t count);
void net_ev_boss_req(int which);
void net_ev_boss_state(int what);     /* host: which demon << 4 | 0 awoken 1 defeated 2 fled */
void net_ev_saving(int on);           /* host: tell the friend a world save is running */
void net_ev_drop_req(uint8_t item, int n, float x, float y);
/* capture hooks (no-op unless co-op host) */
void net_raw_fg(int c, int r, uint8_t t);
void net_raw_wall(int c, int r, uint8_t w);
void net_raw_liq(int c, int r, uint8_t packed);
void net_chest_created(int c, int r);
void net_chest_removed(int c, int r);
void net_drop_spawned(int slot);
void net_drop_taken(int slot, int by_peer);
extern uint8_t g_net_nodrops;         /* guest prediction: suppress drop spawns */

/* ---- audio (audio.c) ---------------------------------------------------------------------- */
/* ---- demons (boss.c) ---- */
int  boss_index(uint8_t kind); uint8_t boss_kind(int i); const char *boss_name(uint8_t kind), *boss_short(uint8_t kind); int boss_maxhp(uint8_t kind);
void boss_reset(void), boss_begin(Enemy *e, float x, float y), boss_ai(Enemy *e, float dt), boss_show(Enemy *e, float dt), boss_vis(Enemy *e, int guest, float dt), boss_draw(const Enemy *e), boss_die(Enemy *e);
int  boss_buried(const Enemy *e), boss_dying(const Enemy *e), boss_going(const Enemy *e);
const MoteImage *boss_cell(const Enemy *e, int *fx, int *fy, int *x, int *y, int *h);
const char *boss_leave_text(int i); void boss_torn(Enemy *e); int boss_light(int k, float *x, float *y); void ui_toast_time(float t);
void haz_tick(float dt), haz_draw(uint16_t *fb); extern float g_shake;
void npc_nearest(float ex, float ey, float *ox, float *oy), npc_spawn_at(uint8_t kind, float x, float y), npc_boss_dead(Enemy *e), npc_boss_leaves(Enemy *e), npc_roar(float gain);
void npc_spawn_boss(uint8_t kind, float x, float y); uint8_t npc_boss_kind(void);

enum { SFX_DIG, SFX_DIG_STONE, SFX_PLACE, SFX_CHOP, SFX_SWING, SFX_HURT, SFX_KILL,
       SFX_JUMP, SFX_COIN, SFX_CRAFT, SFX_EAT, SFX_SHOOT, SFX_SPLASH, SFX_ROAR,
       SFX_DOOR, SFX_TICK, SFX_COUNT };
void audio_sfx(int id, float gain);
void audio_sfx_at(int id, float gain, float x, float y);  /* gain falls off with distance */
void audio_music_tick(void);          /* pick track by context */
void audio_init(void);

/* shared baked sheets (owned by player.c / ui.c) */
const MoteImage *item_icon(int item, int *x, int *y);   /* the 16x16 picture of an item: its sheet and place */
extern const MoteImage *g_ui_sheet;      /* hearts/slots/reticle/bubble/arrows */

/* ---- ground, sky (land.c, sky.c) --------------------------------------------------------- */
/* The lowest green bit of a pixel is a mark: 1 = "gives its own light", so the
 * darkness pass leaves it alone. The sky, flames, lava and glowing eyes carry
 * it; every other colour in the art and in the code has it clear. */
#define GLOW_BIT 0x0020
#define LIT(c)   ((uint16_t)((c) & ~GLOW_BIT))
#define GLOW(c)  ((uint16_t)((c) | GLOW_BIT))
void fx_submit_flames(void);
void land_init(void);
void land_draw(uint16_t *fb, int y0, int y1);
int  land_is(uint8_t t);
void land_built_wall(uint16_t *fb, int c, int r, int which, int open, int y0, int y1);
int  land_grassy(int c, int r);
int  land_idx_at(int mat, int wx, int wy);
void sky_prepare(void);                              /* once a frame, before drawing */
void sky_draw(uint16_t *fb, int y0, int y1);
void sky_light(int rgb[3]);                          /* colour of the daylight now, 256 = full */
float sky_day(void);                                 /* 0 night .. 1 day */
void fx_built_wall(uint16_t *fb, int c, int r, uint8_t w, int y0, int y1);

int  audio_dig_id(uint8_t t);
uint16_t tile_chip(uint8_t t);                       /* colour of the bits that fly off */
uint16_t enemy_blood(uint8_t kind);

/* handy */
static inline int px_c(float x) { return (int)x / TILE; }
static inline uint16_t rgb(int r, int g, int b) { return MOTE_RGB565(r, g, b); }

#endif /* TERRA_H */
