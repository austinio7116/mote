/* Ironstride — the campaign: four worlds in a random order, each a map of places climbing to a boss,
 * and the events met on the way. */
#include "iron.h"
#include <stdarg.h>

const char *const NODE_NAME[N_NTYPE] = { "CONTRACT", "ELITE CONTRACT", "EVENT", "MARKET", "WORKSHOP", "BOSS" };
const BossDef BOSS[4] = {
    /* name           chassis       size  armour site escort */
    { "THE HOUND",    CH_RAVAGER,   1.2f, 1.7f, 0, 0.3f },     /* a fast ace and two hunters */
    { "THE BULWARK",  CH_BEHEMOTH,  1.6f, 3.0f, 2, 0.35f },     /* a walking fortress in a walled base with its guns */
    { "STORMCALLER",  CH_VAGRANT,   1.5f, 3.2f, 3, 0.45f },     /* missiles, and it calls shellfire down on you */
    { "THE TITAN",    CH_COLOSSUS,  2.2f, 4.5f, 1, 0.5f },      /* the biggest thing on any world; it calls for help as it weakens */
};
static uint32_t h3(uint32_t a, uint32_t b, uint32_t c) { return hash32(a * 2654435761u ^ hash32(b * 40503u + c * 977u + 1)); }

/* a fresh campaign: start is the lance chosen (0 recon, 1 line, 2 one heavy) */
void run_new(int start) {
    Run *r = &g_co.run;
    memset(r, 0, sizeof *r);
    r->active = 1; r->seed = g_co.seed;
    uint8_t b[5] = { 0, 1, 2, 3, 4 };                       /* four of the five kinds of world, shuffled */
    for (int i = 4; i > 0; i--) { int j = (int)(h3(r->seed, 7, (uint32_t)i) % (uint32_t)(i + 1)); uint8_t t = b[i]; b[i] = b[j]; b[j] = t; }
    for (int i = 0; i < 4; i++) r->order[i] = b[i];
    memset(g_co.bay, 0, sizeof g_co.bay); memset(g_co.pilot, 0, sizeof g_co.pilot); memset(g_co.stock, 0, sizeof g_co.stock);
    for (int k = 0; k < 4; k++) g_co.lance[k] = 255;
    if (start == 0) { bay_stock(&g_co.bay[0], CH_JACKAL, 0); bay_stock(&g_co.bay[1], CH_KESTREL, 0); g_co.cr = 30000; }
    else if (start == 1) { bay_stock(&g_co.bay[0], CH_LANCER, 0); bay_stock(&g_co.bay[1], CH_JACKAL, 1); g_co.cr = 16000; }
    else { bay_stock(&g_co.bay[0], CH_WARDEN, 0); g_co.cr = 9000; }
    g_co.lance[0] = 0;
#ifdef MOTE_HOST
    if (getenv("IRON_START_CH")) bay_stock(&g_co.bay[0], atoi(getenv("IRON_START_CH")) % NMECHCH, 0);     /* (tests: a stronger mech to see the later worlds) */
#endif
    if (start < 2) { g_co.lance[1] = 1; g_co.pilot[0].used = 1; g_co.pilot[0].name = (uint8_t)(r->seed % 12); g_co.pilot[0].skill = 40; }
    g_co.stock[W_MLAS] = 1; g_co.stock[W_MG] = 1;
    run_world(0);
}
/* the map of world w: five rows of two or three places, each joined to one or two above, then the boss */
void run_world(int w) {
    Run *r = &g_co.run;
    r->world = (uint8_t)w; r->row = 255; r->col = 0; r->pending = 0;
    memset(r->node, 0, sizeof r->node); memset(r->path, 255, sizeof r->path);
    uint32_t s = h3(r->seed, (uint32_t)w * 7919u + 3, 11);
#define RND() (s = hash32(s + 0x9E3779B9u))
    for (int row = 0; row < MAP_ROWS; row++) {
        r->n[row] = (uint8_t)(row == MAP_ROWS - 1 ? 1 : row == 0 ? 3 : 2 + (RND() % 3));
        for (int c = 0; c < r->n[row]; c++) {
            int t, q = (int)(RND() % 100);
            if (row == MAP_ROWS - 1) t = N_BOSS;
            else if (row == 0) t = N_CONTRACT;
            else t = q < 36 ? N_CONTRACT : q < 64 ? N_EVENT : q < 77 && row >= 3 ? N_ELITE : q < 88 ? N_MARKET : N_REPAIR;
            r->node[row][c].type = (uint8_t)t;
        }
    }
    /* somewhere to mend and to shop in each half of the world */
    for (int half = 0; half < 2; half++) {
        int lo = half ? 6 : 1, hi = half ? MAP_ROWS - 2 : 5, fix = 0, shop = 0;
        for (int row = lo; row <= hi; row++) for (int c = 0; c < r->n[row]; c++) { fix |= r->node[row][c].type == N_REPAIR; shop |= r->node[row][c].type == N_MARKET; }
        if (!fix) { int row = hi - (int)(RND() % 2); r->node[row][RND() % r->n[row]].type = N_REPAIR; }
        if (!shop) { int row = lo + 1 + (int)(RND() % 2); r->node[row][RND() % r->n[row]].type = N_MARKET; }
    }
    /* the roads: each place to the nearest above it, now and then a second; every place above reached from somewhere */
    for (int row = 0; row < MAP_ROWS - 1; row++) {
        int n = r->n[row], m = r->n[row + 1];
        for (int c = 0; c < n; c++) {
            float x = (c + 0.5f) / n; int best = 0; float bd = 9;
            for (int j = 0; j < m; j++) { float d = fabsf((j + 0.5f) / m - x); if (d < bd) { bd = d; best = j; } }
            r->node[row][c].links |= (uint8_t)(1 << best);
            if ((RND() % 10) < 6 && m > 1) { int j2 = best + ((c * 2 + 1) * m > n * (2 * best + 1) ? 1 : -1); if (j2 >= 0 && j2 < m) r->node[row][c].links |= (uint8_t)(1 << j2); }
        }
        for (int j = 0; j < m; j++) {
            int in = 0; for (int c = 0; c < n; c++) in |= r->node[row][c].links >> j & 1;
            if (!in) { float x = (j + 0.5f) / m; int best = 0; float bd = 9;
                for (int c = 0; c < n; c++) { float d = fabsf((c + 0.5f) / n - x); if (d < bd) { bd = d; best = c; } }
                r->node[row][best].links |= (uint8_t)(1 << j); }
        }
    }
#undef RND
}
int run_next(int *cols) {
    Run *r = &g_co.run; int k = 0;
    if (r->row == 255) { for (int c = 0; c < r->n[0]; c++) cols[k++] = c; return k; }
    if (r->row >= MAP_ROWS - 1) return 0;
    for (int j = 0; j < r->n[r->row + 1]; j++) if (r->node[r->row][r->col].links >> j & 1) cols[k++] = j;
    return k;
}
void run_contract(int row, int col, Contract *c) {
    Run *r = &g_co.run; const MapNode *nd = &r->node[row][col];
    uint32_t s = h3(r->seed, (uint32_t)(r->world * 16 + row), (uint32_t)col);
    memset(c, 0, sizeof *c);
    c->biome = r->order[r->world]; c->seed = s | 1; c->employer = (uint8_t)(s % 5); c->world = (uint8_t)(s >> 8 & 7);
    if (nd->type == N_BOSS) {
        c->type = M_BOSS; c->boss = r->world; c->diff = (uint8_t)(3 + r->world * 2); c->pay = 40000 + r->world * 25000;
        return;
    }
    c->type = (uint8_t)(row == 0 ? M_STRIKE : (s >> 4) % M_NREG);
    int d = 1 + r->world * 2 + row / 4 + (nd->type == N_ELITE ? 2 : 0); c->diff = (uint8_t)(d > 10 ? 10 : d);
    c->pay = (int32_t)((12000 + c->diff * 8500) * (0.9f + ((s >> 12) & 255) / 850.0f)) / 100 * 100;
    if (nd->type == N_ELITE) { c->special = SP_ELITE; c->pay = c->pay * 8 / 5; }
}

/* ------------------------------------------------------------ events */
typedef struct { const char *title; const char *text[4]; const char *opt[3]; uint8_t need; } Event;   /* need: 1 a hired pilot, 2 spare weapons */
static const Event EV[] = {
    { "DISTRESS CALL",   { "RAIDERS HAVE A", "HAULER CREW PINNED", "DOWN. THEY ARE", "CALLING FOR HELP." }, { "GO TO THEIR AID", "KEEP MOVING" }, 0 },
    { "EMPTY DEPOT",     { "YOU PASS AN EMPTY", "SUPPLY DEPOT WITH", "ITS DOORS OPEN." }, { "SEARCH IT", "LEAVE IT" }, 0 },
    { "FALLEN MECH",     { "A WRECKED MECH", "LIES BY THE ROAD.", "NO SIGN OF A PILOT." }, { "SALVAGE IT\t4000", "TAKE ITS GUNS", "LEAVE IT" }, 0 },
    { "PILOT FOR HIRE",  { "A PILOT AT A CAMP", "ASKS IF YOU HAVE", "WORK FOR THEM." }, { "HIRE THEM\t5000", "NO THANKS" }, 0 },
    { "STORM FRONT",     { "A BAD STORM IS", "COMING. WAITING", "WILL USE UP YOUR", "SUPPLIES." }, { "PUSH THROUGH", "WAIT IT OUT\t3000" }, 0 },
    { "SMUGGLERS",       { "SMUGGLERS OFFER", "YOU A STOLEN", "GAUSS RIFLE." }, { "BUY IT\t5000", "TURN THEM IN", "IGNORE THEM" }, 0 },
    { "FARM WORKSHOP",   { "FARM MECHANICS", "OFFER TO FIX YOUR", "MECHS AT HALF", "PRICE." }, { "PAY FOR REPAIRS", "NO THANKS" }, 0 },
    { "AMBUSH",          { "ENEMY MECHS COME", "OVER THE RIDGE", "AHEAD OF YOU!" }, { "FIGHT" }, 0 },
    { "RIVAL ACE",       { "A RIVAL PILOT", "WANTS TO FIGHT YOU", "ONE ON ONE. THE", "PRIZE IS 15000." }, { "ACCEPT", "REFUSE" }, 0 },
    { "SUPPLY CACHE",    { "AN ARMY LEFT IN A", "HURRY AND FORGOT", "ITS SUPPLIES." }, { "TAKE THEM" }, 0 },
    { "FEVER",           { "ONE OF YOUR", "PILOTS HAS A BAD", "FEVER." }, { "MEDICINE\t3000", "LET THEM REST" }, 1 },
    { "SCRAP DEALER",    { "A SCRAP DEALER", "WILL PAY WELL FOR", "YOUR SPARE", "WEAPONS." }, { "SELL THEM ALL", "NOT TODAY" }, 2 },
    { "OLD BATTLEFIELD", { "AN OLD BATTLEFIELD", "FULL OF WRECKS.", "WATCH OUT FOR", "LIVE MINES." }, { "SEARCH IT", "MOVE ON" }, 0 },
    { "MINEFIELD",       { "THE ROAD CROSSES A", "MINEFIELD. GOING", "ROUND IT WILL COST", "YOU." }, { "CROSS IT", "GO ROUND\t2500" }, 0 },
    { "DESERTERS",       { "TWO DESERTERS WILL", "GIVE YOU THEIR", "MECH IF YOU LET", "THEM PASS." }, { "TAKE THE DEAL", "TURN THEM AWAY" }, 0 },
};
#define NEV (int)(sizeof EV / sizeof EV[0])
static int ev_ok(int e) {
    if (EV[e].need == 1) { for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used && !g_co.pilot[i].hurt) return 1; return 0; }
    if (EV[e].need == 2) { for (int w = 0; w < NWEAPON; w++) if (g_co.stock[w]) return 1; return 0; }
    return 1;
}
int event_pick(int row, int col) {
    uint32_t s = h3(g_co.run.seed, (uint32_t)(g_co.run.world * 16 + row), (uint32_t)col + 77);
    int e = (int)(s % NEV);
    for (int k = 0; k < NEV && !ev_ok(e); k++) e = (e + 1) % NEV;
    return e;
}
int event_lines(int ev, const char **title, const char *text[4], const char *opt[3]) {
    *title = EV[ev].title; int n = 0;
    for (int i = 0; i < 4; i++) text[i] = EV[ev].text[i];
    for (int i = 0; i < 3; i++) { opt[i] = EV[ev].opt[i]; if (opt[i]) n++; }
    return n;
}
static void say(char res[4][26], int i, const char *f, ...) {
    char b[72]; va_list ap; va_start(ap, f); mote_vfmt(b, sizeof b, f, ap); va_end(ap);
    int k = 0; for (; b[k] && k < 25; k++) res[i][k] = b[k]; res[i][k] = 0;
}
/* the mech you fly, knocked about: every part loses this share of its armour (and legs, if legs) */
static void hurt_mine(float share, int legs) {
    if (g_co.lance[0] >= NBAY) return;
    BayMech *b = &g_co.bay[g_co.lance[0]];
    for (int s = 0; s < NSEC; s++) {
        if (legs && s != S_LL && s != S_RL) continue;
        b->armor[s] = (uint8_t)(b->armor[s] * (1 - share));
    }
}
static int any_weapon(uint32_t s, int dear) {       /* a weapon found lying about: rarely one of the big ones */
    int w = (int)(s % NWEAPON);
    if (!dear && WEAPON[w].price > 4000 && (s >> 8 & 3)) w = (int)((s >> 12) % 7);
    return w;
}
static int new_hulk(int chassis, int pct, char res[4][26]) {
    int f = bay_free();
    if (f < 0) { say(res, 1, "BUT THE BAY IS FULL."); return 0; }
    BayMech *b = &g_co.bay[f]; bay_stock(b, chassis, (int)(rnd() % 3));
    for (int s = 0; s < NSEC; s++) { b->armor[s] = (uint8_t)(b->armor[s] * pct / 100); b->inner[s] = (uint8_t)(b->inner[s] * (pct + 30) / 130 + 1); }
    for (int k = 1; k < 4; k++) if (g_co.lance[k] == 255) { g_co.lance[k] = (uint8_t)f; break; }
    say(res, 1, "A %s JOINS", CHASSIS[chassis].name); say(res, 2, "YOUR MECH BAY.");
    return 1;
}
int event_choose(int ev, int opt, char res[4][26]) {
    memset(res, 0, 4 * 26);
    uint32_t s = h3(g_co.run.seed, g_co.run.world * 16u + g_co.run.row, g_co.run.col + 501u) ^ (uint32_t)g_api->micros();
    int w = g_co.run.world;
    switch (ev) {
    case 0: if (opt == 0) {                                   /* distress call: a fight, and they pay */
            memset(&g_contract, 0, sizeof g_contract);
            g_contract.type = M_STRIKE; g_contract.special = SP_AMBUSH; g_contract.biome = g_co.run.order[w]; g_contract.diff = (uint8_t)(1 + w * 2);
            g_contract.seed = s | 1; g_contract.pay = 9000 + w * 6000;
            say(res, 0, "YOU TURN TOWARDS"); say(res, 1, "THE GUNFIRE."); return 1; }
        say(res, 0, "YOU LEAVE THEM TO"); say(res, 1, "IT."); break;
    case 1: if (opt == 0) {
            if ((s & 7) < 5) { int k = any_weapon(s >> 3, 0); g_co.stock[k]++; say(res, 0, "IN A LOCKER:"); say(res, 1, "A %s.", WEAPON[k].name); }
            else { hurt_mine(0.3f, 0); say(res, 0, "A BOOBY TRAP!"); say(res, 1, "YOUR MECH LOSES"); say(res, 2, "ARMOUR."); } }
        else say(res, 0, "YOU MOVE ON.");
        break;
    case 2: if (opt == 0) { if (g_co.cr < 4000) { say(res, 0, "YOU CANNOT PAY"); say(res, 1, "THE RECOVERY CREW."); break; }
            int ch = (int)(s % (w >= 2 ? CH_RAVAGER + 1 : CH_WARDEN + 1)); g_co.cr -= 4000;
            say(res, 0, "THE CREW DIGS IT"); if (!new_hulk(ch, 35, res)) g_co.cr += 4000; }
        else if (opt == 1) { int a = any_weapon(s, 0), b = any_weapon(s >> 9, 0); g_co.stock[a]++; g_co.stock[b]++; say(res, 0, "YOU PULL OUT A"); say(res, 1, "%s", WEAPON[a].name); say(res, 2, "AND A %s.", WEAPON[b].name); }
        else say(res, 0, "YOU LEAVE IT.");
        break;
    case 3: if (opt == 0) { int f = -1; for (int i = 0; i < NPILOT; i++) if (!g_co.pilot[i].used) { f = i; break; }
            if (g_co.cr < 5000) { say(res, 0, "YOU CANNOT PAY"); say(res, 1, "THEIR FEE."); break; }
            if (f < 0) { say(res, 0, "YOU HAVE NO BUNK"); say(res, 1, "FOR THEM."); break; }
            g_co.cr -= 5000; memset(&g_co.pilot[f], 0, sizeof(Pilot)); g_co.pilot[f].used = 1; g_co.pilot[f].name = (uint8_t)(s % 12); g_co.pilot[f].skill = (uint8_t)(40 + s % 30);
            say(res, 0, "A NEW PILOT JOINS"); say(res, 1, "SKILL %d.", g_co.pilot[f].skill); }
        else say(res, 0, "YOU MOVE ON.");
        break;
    case 4: if (opt == 0) { for (int b = 0; b < NBAY; b++) if (g_co.bay[b].used) for (int k = 0; k < NSEC; k++) g_co.bay[b].armor[k] = (uint8_t)(g_co.bay[b].armor[k] * 0.85f);
            say(res, 0, "THE STORM DAMAGES"); say(res, 1, "THE ARMOUR ON"); say(res, 2, "EVERY MECH."); }
        else { g_co.cr -= 3000; say(res, 0, "YOU WAIT. THE"); say(res, 1, "SUPPLIES COST 3000."); }
        break;
    case 5: if (opt == 0) { if (g_co.cr < 5000) { say(res, 0, "YOU CANNOT PAY."); break; } g_co.cr -= 5000; g_co.stock[W_GAUSS]++; say(res, 0, "THE GAUSS RIFLE"); say(res, 1, "IS YOURS."); }
        else if (opt == 1) { g_co.cr += 2500; say(res, 0, "THE LOCAL POLICE"); say(res, 1, "PAY YOU 2500."); }
        else say(res, 0, "YOU MOVE ON.");
        break;
    case 6: if (opt == 0) { int cost = 0; for (int b = 0; b < NBAY; b++) if (g_co.bay[b].used) cost += bay_repair_cost(&g_co.bay[b]) / 2;
            if (cost > g_co.cr) { say(res, 0, "YOU CANNOT PAY"); say(res, 1, "%d.", cost); break; }
            g_co.cr -= cost;
            for (int b = 0; b < NBAY; b++) if (g_co.bay[b].used) for (int k = 0; k < NSEC; k++) { g_co.bay[b].armor[k] = CHASSIS[g_co.bay[b].chassis].armor[k]; g_co.bay[b].inner[k] = CHASSIS[g_co.bay[b].chassis].inner[k]; }
            say(res, 0, "EVERY MECH IS"); say(res, 1, "MENDED, FOR %d.", cost); }
        else say(res, 0, "YOU MOVE ON.");
        break;
    case 7: memset(&g_contract, 0, sizeof g_contract);           /* ambush: a fight, nobody pays, but there is salvage */
        g_contract.type = M_STRIKE; g_contract.special = SP_AMBUSH; g_contract.biome = g_co.run.order[w]; g_contract.diff = (uint8_t)(2 + w * 2);
        g_contract.seed = s | 1; g_contract.pay = 0;
        say(res, 0, "YOU TURN TO FIGHT."); return 1;
    case 8: if (opt == 0) {
            memset(&g_contract, 0, sizeof g_contract);
            g_contract.type = M_KILL; g_contract.special = SP_DUEL; g_contract.biome = g_co.run.order[w]; g_contract.diff = (uint8_t)(2 + w * 2);
            g_contract.seed = s | 1; g_contract.pay = 15000;
            say(res, 0, "THE DUEL IS SET,"); say(res, 1, "ONE ON ONE."); return 1; }
        if (g_co.rep > 1) g_co.rep--; say(res, 0, "WORD GETS ROUND"); say(res, 1, "THAT YOU REFUSED."); break;
    case 9: { int c = 3000 + (int)(s % 6) * 1000; g_co.cr += c; say(res, 0, "YOU FIND %d IN", c); say(res, 1, "SPARES AND FUEL.");
            if (s & 16) { int k = any_weapon(s >> 5, 0); g_co.stock[k]++; say(res, 2, "AND A %s.", WEAPON[k].name); } }
        break;
    case 10: if (opt == 0) { g_co.cr -= 3000; say(res, 0, "THE MEDICINE"); say(res, 1, "WORKS."); }
        else { for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used && !g_co.pilot[i].hurt) { g_co.pilot[i].hurt = 2; say(res, 0, "A PILOT WILL SIT"); say(res, 1, "OUT TWO FIGHTS."); break; } }
        break;
    case 11: if (opt == 0) { int c = 0; for (int k = 0; k < NWEAPON; k++) { c += g_co.stock[k] * WEAPON[k].price * 3 / 5; g_co.stock[k] = 0; } g_co.cr += c; say(res, 0, "YOU SELL THE LOT"); say(res, 1, "FOR %d.", c); }
        else say(res, 0, "YOU KEEP THEM.");
        break;
    case 12: if (opt == 0) {
            if ((s & 7) < 5) { int a = any_weapon(s >> 3, 1), b = any_weapon(s >> 11, 0); g_co.stock[a]++; g_co.stock[b]++; say(res, 0, "YOU RECOVER A"); say(res, 1, "%s", WEAPON[a].name); say(res, 2, "AND A %s.", WEAPON[b].name); }
            else { hurt_mine(0.4f, 1); say(res, 0, "A MINE GOES OFF"); say(res, 1, "UNDER YOUR MECH."); } }
        else say(res, 0, "YOU MOVE ON.");
        break;
    case 13: if (opt == 0) { hurt_mine(0.6f, 1); say(res, 0, "YOU GET THROUGH,"); say(res, 1, "BUT YOUR LEGS"); say(res, 2, "ARE BADLY HURT."); }
        else { g_co.cr -= 2500; say(res, 0, "THE LONG WAY"); say(res, 1, "COSTS 2500."); }
        break;
    case 14: if (opt == 0) { if (g_co.rep > 1) g_co.rep--; say(res, 0, "THEY HAND IT OVER."); new_hulk((int)(s % (CH_VAGRANT + 1)), 70, res); }
        else say(res, 0, "THEY SLIP AWAY.");
        break;
    }
    if (g_co.cr < 0) g_co.cr = 0;
    return 0;
}
