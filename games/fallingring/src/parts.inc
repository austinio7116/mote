/* ---------------- what a gun is built from ---------------- a frame, a charge in it, a twist on it; and what you wear. Two of the same grow into a stronger one, three times at most */
enum { P_PISTOL, P_CANNON, P_SAWN, P_SPARK, P_ION, P_SMG, P_NAIL, P_RAIL, P_ACID, P_BREAK, P_ARC, P_DISC, P_ROTARY, P_PLASMA, P_LANCE, P_GRAV, P_SUN, P_FORK, P_EMBER, P_COLD, P_SHOCK, P_ROT, P_LEECH, P_TWIN, P_SPRING, P_DRILL, P_EYE, P_HAMMER, P_SHELL, P_TURBINE,
    P_MAGNET, P_RAM, P_NEEDLE, P_SCYTHE, P_SCOPE, P_FUSE, P_SPLIT, P_CLOCK, P_DICE, P_BATTERY, P_COIL, P_FAN, P_TRAP, P_VENOM, P_MINE, P_GHOST, P_PRISM,
    P_ARMOUR, P_HEART, P_BOOTS, P_MARROW, P_MASK, P_SAW, P_SHIELD, P_THORNS, P_TANK, P_DYNAMO, P_THREAD, P_COMPASS, P_SERUM, P_CLAW, P_TAGS, P_DRONE, P_VISOR, NPART };
enum { K_FRAME, K_MOD, K_WORN }; enum { NMOD = P_ARMOUR - P_EMBER };      /* the first eighteen are the guns themselves, the small ones first: they lie about; the rest are crystals */
static const struct { const char *name, *a, *b; float tint[3]; } PART[NPART] = {
    { "SERVICE PISTOL", "Reliable all-rounder", "", { 1, 0.66f, 0.3f } },
    { "HAND CANNON", "Slow but powerful", "", { 1, 0.78f, 0.34f } },
    { "SAWN-OFF", "Best at close range", "", { 1, 0.5f, 0.26f } },
    { "SPARK PISTOL", "Short-range lightning", "", { 0.42f, 0.8f, 1 } },
    { "ION CARBINE", "Fast and accurate", "", { 0.25f, 0.88f, 1 } },
    { "SUBMACHINE GUN", "Fast, less accurate", "", { 1, 0.72f, 0.36f } },
    { "NAIL GUN", "Rapid fire", "", { 1, 0.55f, 0.18f } },
    { "RAIL GUN", "Shoots through enemies", "", { 0.35f, 0.85f, 1 } },
    { "ACID THROWER", "Explodes on impact", "", { 0.55f, 1, 0.22f } },
    { "BREAKER", "Shotgun", "", { 1, 0.35f, 0.25f } },
    { "ARC LAMP", "Lightning that spreads", "", { 0.7f, 0.48f, 1 } },
    { "DISC THROWER", "Bounces off walls", "", { 1, 0.62f, 0.24f } },
    { "ROTARY GUN", "Speeds up as it fires", "", { 1, 0.58f, 0.26f } },
    { "PLASMA CASTER", "Slow, big explosions", "", { 1, 0.24f, 0.82f } },
    { "HEAT LANCE", "Continuous heat beam", "", { 1, 0.48f, 0.12f } },
    { "GRAVITY CANNON", "Pulls enemies in", "", { 0.58f, 0.4f, 1 } },
    { "SUN GUN", "Burns a wide area", "", { 1, 0.86f, 0.34f } },
    { "RESONATOR", "Knocks enemies back", "", { 0.3f, 1, 0.72f } },
    { "EMBER", "Sets enemies on fire", "", { 1, .42f, .08f } }, { "FROST", "Slows enemies, then", "freezes them", { .40f, .82f, 1 } }, { "SPARK", "Lightning jumps to", "nearby enemies", { .58f, .55f, 1 } }, { "ROT", "Killed enemies explode", "", { .48f, 1, .18f } }, { "LEECH", "Hits restore health", "", { 1, .16f, .20f } },
    { "TWIN", "Fires two shots", "", { .72f, .78f, 1 } }, { "SPRING", "Shots bounce off walls", "", { 1, .80f, .36f } }, { "DRILL", "Shots pass through", "enemies", { .80f, .84f, .95f } }, { "EYE", "Shots home in on", "enemies", { .30f, .95f, .90f } }, { "HAMMER", "Double damage,", "slower fire rate", { 1, .76f, .18f } }, { "SHELL", "Killed enemies throw", "out shrapnel", { 1, .62f, .22f } }, { "TURBINE", "Fires faster while you", "hold the button", { .25f, .75f, .95f } },
    { "MAGNET", "Hits pull nearby", "enemies together", { .95f, .22f, .30f } }, { "RAM", "Hits push enemies back", "", { .90f, .62f, .40f } }, { "NEEDLE", "More damage to enemies", "at full health", { .72f, .90f, 1 } }, { "SCYTHE", "More damage to enemies", "below half health", { .70f, .30f, .95f } }, { "SCOPE", "More damage", "at long range", { .35f, 1, .62f } }, { "FUSE", "Every fifth shot", "explodes", { 1, .50f, .14f } },
    { "FORK", "Shots split in two", "when they hit", { .62f, .92f, .46f } }, { "CLOCK", "Each hit on the same", "enemy does more", { 1, .84f, .46f } }, { "DICE", "One shot in six does", "triple damage", { 1, .34f, .62f } }, { "BATTERY", "Shots use half", "as much energy", { .42f, 1, .36f } }, { "COIL", "Hits give back energy", "", { .28f, .62f, 1 } }, { "FAN", "Two extra shots", "to the sides", { .55f, .86f, .88f } },
    { "TRAP", "Hits hold enemies", "in place", { .92f, .52f, .26f } }, { "VENOM", "Poison that spreads", "when they die", { .66f, .95f, .12f } }, { "MINE", "Shots that hit a wall", "stay as mines", { 1, .30f, .12f } }, { "GHOST", "Shots fly through walls", "", { .72f, .76f, 1 } }, { "PRISM", "Each shot is fire,", "frost or lightning", { .96f, .78f, 1 } },
    { "ARMOUR", "Take less damage", "", { .62f, .84f, .74f } }, { "SECOND HEART", "More maximum health", "", { 1, .24f, .24f } }, { "BOOTS", "Move faster", "", { 1, .70f, .22f } }, { "MARROW", "Health packs heal more", "", { 1, .88f, .62f } }, { "MASK", "More damage when", "health is low", { 1, .45f, .16f } },
    { "SAW", "A blade circles you", "and cuts enemies", { .84f, .84f, .90f } }, { "SHIELD", "Blocks one hit,", "then recharges", { .36f, .70f, 1 } }, { "THORNS", "Enemies that hit you", "are hurt", { .78f, .36f, .24f } }, { "TANK", "Room for more energy", "", { .24f, .80f, 1 } }, { "DYNAMO", "Energy slowly refills", "by itself", { 1, .78f, .24f } }, { "THREAD", "You slowly heal up", "to half health", { .95f, .42f, .52f } },
    { "COMPASS", "The whole section", "is on the map", { .46f, .90f, .74f } }, { "REVIVAL SERUM", "Brings you back", "to life once", { .30f, 1, .66f } }, { "CLAW", "Pulls packs and", "crystals to you", { .90f, .72f, .34f } }, { "DOG TAGS", "More damage for every", "kill in the section", { .80f, .82f, .76f } }, { "DRONE", "A small drone shoots", "at enemies", { .50f, .78f, 1 } }, { "VISOR", "Shows nearby enemies", "at the top", { 1, .56f, .30f } } };
/* how often a crystal can grow: what is either there or not cannot */
static inline int maxl(int p) { return p == P_COMPASS || p == P_SERUM ? 1 : 3; }
static inline int kind_(int p) { return p < P_EMBER ? K_FRAME : p < P_ARMOUR ? K_MOD : K_WORN; }
/* the run: saved at the start of every section */
typedef struct { uint32_t magic, seed; float hp, time; uint16_t kills; uint8_t level, at; uint8_t lvl[NPART]; int8_t gun[2][4]; uint8_t boss; float en; } Run; static Run run; enum { LAST = 12 };
/* what each of the twelve sections brings: how many of them, how many stand together, how strong the one with the crystal is, and the guns that can be found from here on. Crystals belong to no section: any of them may turn up anywhere */
typedef struct { uint8_t foes, group, tough; int8_t gun[3]; } Sec; static const Sec SEC[LAST + 1] = { { 0 },
    { 3, 1, 10, { -1, -1, -1 } }, { 4, 1, 13, { P_CANNON, P_SAWN, P_SMG } }, { 5, 2, 16, { P_SPARK, -1, -1 } }, { 7, 2, 24, { P_ION, -1, -1 } },
    { 8, 2, 24, { P_NAIL, P_BREAK, -1 } }, { 9, 3, 24, { P_RAIL, P_ACID, -1 } }, { 10, 3, 24, { P_ARC, -1, -1 } }, { 11, 3, 24, { P_DISC, P_ROTARY, -1 } },
    { 12, 4, 24, { P_PLASMA, -1, -1 } }, { 12, 4, 24, { P_LANCE, P_GRAV, -1 } }, { 13, 4, 24, { P_SUN, -1, -1 } }, { 14, 4, 24, { P_FORK, -1, -1 } } };
#define NOW SEC[run.level > LAST ? LAST : run.level]
static int known(int p) { for (int l = 1; l <= run.level && l <= LAST; l++) for (int i = 0; i < 3; i++) if (SEC[l].gun[i] == p) return l; return 0; }
#define MAGIC 0x52494E4Bu
static inline float much(int p, float one, float more) { return run.lvl[p] ? one + more * (run.lvl[p] - 1) : 0; }
/* energy: one store for all guns but the service pistol. A shot costs about what it does; what you kill gives some back, the more the stronger it was */
enum { ENERGY = 100 }; static const uint8_t COST[P_EMBER] = { 0, 60, 86, 15, 14, 9, 14, 98, 43, 92, 10, 100, 10, 48, 7, 65, 110, 21 };      /* in tenths */
static float maxhp(void) { return 100 + much(P_HEART, 30, 25); }
typedef struct { int8_t frame; uint32_t mods; float dmg, base, wait, kick; const float *tint; uint8_t c[3]; } Gun; static Gun s_gun[2]; static inline int has(const Gun *g, int p) { return p >= P_EMBER && p < P_ARMOUR && g->mods >> (p - P_EMBER) & 1; }      /* one bit for each crystal a gun can hold */
static float emax(void) { return ENERGY + much(P_TANK, 50, 25); }
static float cost(int i) { const Gun *g = &s_gun[i]; return g->frame < 0 ? 0 : COST[g->frame] * .1f * (has(g, P_BATTERY) ? much(P_BATTERY, .5f, -.1f) : 1); }
static void build(void) { for (int i = 0; i < 2; i++) { Gun *g = &s_gun[i]; g->frame = run.gun[i][0]; g->mods = 0; int lit = -1; for (int j = 1; j < 4; j++) if (run.gun[i][j] >= 0) { g->mods |= 1u << (run.gun[i][j] - P_EMBER); if (lit < 0 && (run.gun[i][j] < P_TWIN || run.gun[i][j] == P_VENOM || run.gun[i][j] == P_PRISM)) lit = run.gun[i][j]; } if (g->frame < 0) continue; static const float B[P_EMBER][3] = { { 13, 0.28f, 0.45f }, { 46, 0.62f, 1 }, { 8, 0.95f, 1.2f }, { 10, 0.26f, 0.3f }, { 8.5f, 0.13f, 0.3f }, { 5.5f, 0.075f, 0.3f }, { 9, 0.11f, 0.35f }, { 62, 0.95f, 1 }, { 30, 0.42f, 0.7f }, { 9.5f, 0.85f, 1.1f }, { 5.5f, 0.07f, 0.16f }, { 27, 0.52f, 0.6f }, { 6, 0.055f, 0.22f }, { 36, 0.5f, 0.7f }, { 3.4f, 0.05f, 0.06f }, { 40, 1.15f, 1.2f }, { 66, 1.35f, 1.2f }, { 17, 0.42f, 0.5f } }; g->dmg = B[g->frame][0] * (1 + .3f * (run.lvl[g->frame] - 1)); g->wait = B[g->frame][1]; g->kick = B[g->frame][2]; g->base = g->wait;
        if (has(g, P_HAMMER)) { g->dmg *= much(P_HAMMER, 2, .4f); g->wait *= 1.55f; g->kick = g->kick * 1.3f + .2f; } if (has(g, P_TWIN)) g->dmg *= much(P_TWIN, .66f, .14f); g->tint = PART[lit >= 0 ? lit : g->frame].tint; for (int c = 0; c < 3; c++) g->c[c] = (uint8_t)(40 + 215 * g->tint[c]); } }
/* a crystal comes to you: into a free socket, of the gun in your hands first. Gives 1 when it grew instead */
static int socket(int i) { for (int j = 1; j < 4; j++) if (run.gun[i][j] < 0) return j; return 0; }
static int take(int p) { if (run.lvl[p]) { if (run.lvl[p] < maxl(p)) run.lvl[p]++; build(); return 1; } run.lvl[p] = 1; if (kind_(p) == K_MOD) for (int k = 0; k < 2; k++) { const int i = run.at ^ k, j = socket(i); if (run.gun[i][0] >= 0 && j) { run.gun[i][j] = (int8_t)p; break; } } build(); return 0; }
/* a gun comes to you. 1: you have it already and it grew; 0: taken; -1: both hands are full. swap: for the one in your hands, whose crystals go over to it; gives 2 + the gun left behind */
static int arm(int p, int swap) { for (int i = 0; i < 2; i++) if (run.gun[i][0] == p) { if (run.lvl[p] < 3) run.lvl[p]++; build(); return 1; } for (int i = 0; i < 2; i++) if (run.gun[i][0] < 0) { run.gun[i][0] = (int8_t)p; if (!run.lvl[p]) run.lvl[p] = 1; for (int q = P_EMBER; q < P_ARMOUR; q++) if (run.lvl[q]) { int in = 0; for (int a = 0; a < 2; a++) for (int j = 1; j < 4; j++) in |= run.gun[a][j] == q; const int j = socket(i); if (!in && j) run.gun[i][j] = (int8_t)q; } build(); return 0; } if (!swap) return -1; const int was = run.gun[run.at][0]; run.gun[run.at][0] = (int8_t)p; if (!run.lvl[p]) run.lvl[p] = 1; build(); return 2 + was; }
/* put into gun i, or out of it again; 0: it has no free socket */
static int fit(int p, int i) { if (kind_(p) != K_MOD || run.gun[i][0] < 0) return 0; for (int j = 1; j < 4; j++) if (run.gun[i][j] == p) { run.gun[i][j] = -1; build(); return 1; } const int k = socket(i); if (!k) return 0; for (int j = 1; j < 4; j++) if (run.gun[i ^ 1][j] == p) run.gun[i ^ 1][j] = -1; run.gun[i][k] = (int8_t)p; build(); return 1; }
/* three different crystals to choose from: nothing that cannot grow any more */
static void offer(int *o) { for (int i = 0; i < 3; i++) { o[i] = -1; for (int t = 0; t < 400; t++) { const int p = P_EMBER + (int)(rnd() % (NPART - P_EMBER)); if (run.lvl[p] >= maxl(p)) continue; if ((i > 0 && o[0] == p) || (i > 1 && o[1] == p)) continue; o[i] = p; break; } if (o[i] < 0) o[i] = i ? o[i - 1] : P_HEART; } }
