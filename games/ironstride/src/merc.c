/* Ironstride — the company: its money, mechs, pilots and stores, and every screen between missions
 * (the contract board, the mech bay, the lance, the market, the debrief and the salvage). */
#include "iron.h"
#include <stdarg.h>
#include "logo_a.h"
#include "logo_b.h"
#include "logo_c.h"
#include "logo_d.h"
#include "logo_e.h"

Company g_co; Contract g_contract;
#define CO_MAGIC 0x334E5249u
static const char *const PNAME[12] = { "VEGA", "ROOK", "MARLOW", "JUNO", "TALLIS", "BRANDT", "OKORO", "SILAS", "WREN", "HALE", "IBARRA", "QUILL" };
static const char *const EMPLOYER[5] = { "HELION WORKS", "THE TESSARY", "FREE BELT", "KOVAC LINE", "ARDENT STATE" };
static const char *const WORLD[8] = { "CALDER", "VESH", "ORRIN IV", "TAMSIN", "KHEPRI", "NULL REACH", "ISOLDE", "DRAVA" };
static const char *const CLASSN[5] = { "LIGHT", "MEDIUM", "HEAVY", "ASSAULT", "VEHICLE" };
static const char *const SECN[NSEC] = { "HD", "CT", "LT", "RT", "LA", "RA", "LL", "RL" };
static const char *const WCN = "EBM";

static void fmt(char *out, int cap, const char *f, ...) {
    char b[72]; va_list ap; va_start(ap, f); mote_vfmt(b, sizeof b, f, ap); va_end(ap);
    int i = 0; for (; b[i] && i < cap - 1; i++) out[i] = b[i]; out[i] = 0;
}
/* ------------------------------------------------------------ the mechs in the bay */
int bay_health(const BayMech *b) {
    const ChassisDef *c = &CHASSIS[b->chassis]; int a = 0, t = 0;
    for (int s = 0; s < NSEC; s++) { a += b->armor[s] + b->inner[s]; t += c->armor[s] + c->inner[s]; }
    return a * 100 / t;
}
int bay_repair_cost(const BayMech *b) {
    const ChassisDef *c = &CHASSIS[b->chassis]; int cost = 0;
    for (int s = 0; s < NSEC; s++) cost += (c->armor[s] - b->armor[s]) * 40 + (c->inner[s] - b->inner[s]) * 130;
    for (int s = 0; s < NSEC; s++) if (b->inner[s] == 0) cost += s == S_CT ? c->price / 5 : c->price / 25;      /* a part gone altogether is rebuilt, the middle dearest of all */
    return cost;
}
float bay_tons(const BayMech *b) { float t = 0; for (int i = 0; i < MAXWP; i++) if (b->wp[i] != WP_NONE) t += WEAPON[b->wp[i]].tons; return t; }
int bay_ready(const BayMech *b) { return b->used && b->inner[S_CT] > 0 && (b->inner[S_LL] > 0 || b->inner[S_RL] > 0); }
void bay_stock(BayMech *b, int chassis, int variant) {
    static Mech tmp;
    memset(b, 0, sizeof *b); memset(&tmp, 0, sizeof tmp);
    b->used = 1; b->chassis = (uint8_t)chassis; tmp.chassis = (uint8_t)chassis;
    mech_stock(&tmp, variant);
    for (int s = 0; s < NSEC; s++) { b->armor[s] = CHASSIS[chassis].armor[s]; b->inner[s] = CHASSIS[chassis].inner[s]; }
    for (int i = 0; i < MAXWP; i++) { b->wp[i] = i < tmp.nwp ? tmp.wp[i].type : WP_NONE; b->grp[i] = i < tmp.nwp ? tmp.wp[i].group : 1; }
}
int bay_free(void) { for (int i = 0; i < NBAY; i++) if (!g_co.bay[i].used) return i; return -1; }
static Pilot *lance_pilot(int slot) {           /* slot 1..3: the next pilot fit to go */
    int k = 0; for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used && !g_co.pilot[i].hurt && ++k == slot) return &g_co.pilot[i];
    return 0;
}
void bay_to_mech(int bi, Mech *m) {
    const BayMech *b = &g_co.bay[bi];
    m->bay = (uint8_t)bi; m->nwp = 0;
    for (int i = 0; i < CHASSIS[b->chassis].nhp; i++) {
        if (b->wp[i] != WP_NONE) mech_arm(m, i, b->wp[i], b->grp[i]);
        else { m->wp[i].type = 0; m->wp[i].ammo = 0; m->wp[i].group = 0; m->wp[i].sec = CHASSIS[b->chassis].hp[i].sec; if (i >= m->nwp) m->nwp = (uint8_t)(i + 1); }
    }
    for (int s = 0; s < NSEC; s++) { m->armor[s] = b->armor[s]; m->inner[s] = b->inner[s]; }
    m->group = 1; m->skill = 0.6f;
    if (m->id >= 1 && m->id <= 3) { Pilot *p = lance_pilot(m->id); if (p) m->skill = 0.35f + p->skill * 0.006f; else { m->alive = 0; m->bay = 255; } }
}
void mech_to_bay(const Mech *m) {
    if (m->bay >= NBAY) return;
    BayMech *b = &g_co.bay[m->bay];
    for (int s = 0; s < NSEC; s++) { b->armor[s] = (uint8_t)fmaxf(0, m->armor[s]); b->inner[s] = (uint8_t)fmaxf(0, ceilf(m->inner[s])); }
    if (!m->alive) b->inner[S_CT] = 0;
}
void company_save(void) { g_co.magic = CO_MAGIC; if (g_api->save) g_api->save(0, &g_co, sizeof g_co); }
static void company_new(void) {
    uint8_t best = g_co.best, wins = g_co.wins, look = g_co.look_normal, ck = g_co.cockpit;     /* what outlives a campaign */
    memset(&g_co, 0, sizeof g_co);
    g_co.best = best; g_co.wins = wins; g_co.look_normal = look; g_co.cockpit = ck;
    g_co.cr = 26000; g_co.day = 1; g_co.rep = 1; g_co.seed = (uint32_t)g_api->micros() | 1;
#ifdef MOTE_HOST
    if (getenv("IRON_RUNSEED")) g_co.seed = hash32((uint32_t)atoi(getenv("IRON_RUNSEED"))) | 1;
#endif
    bay_stock(&g_co.bay[0], CH_JACKAL, 0); bay_stock(&g_co.bay[1], CH_KESTREL, 0);
    g_co.pilot[0].used = 1; g_co.pilot[0].name = 0; g_co.pilot[0].skill = 35;
    g_co.lance[0] = 0; g_co.lance[1] = 1; g_co.lance[2] = g_co.lance[3] = 255;
    g_co.stock[W_MLAS] = 1; g_co.stock[W_MG] = 1; g_co.stock[W_SLAS] = 2;
}
static int company_load(void) {
    if (!g_api->load || g_api->load(0, &g_co, sizeof g_co) < (int)sizeof g_co || g_co.magic != CO_MAGIC) return 0;
    return 1;
}

/* ------------------------------------------------------------ contracts and the market, from the day's seed */
static Contract s_offer[3];
static struct { uint8_t mech[3], mvar[3], wp[6], pil[2], pskill[2]; } s_mkt;
static void day_roll(void) {
    uint32_t r = hash32(g_co.seed + g_co.day * 7919u);
#define NEXT() (r = hash32(r + 0x9E3779B9u))
    for (int i = 0; i < 3; i++) {
        Contract *c = &s_offer[i];
        int d = 1 + g_co.rep / 3 + (int)(NEXT() % 3) - 1 + (i == 2); if (d < 1) d = 1; if (d > 10) d = 10;
        c->type = (uint8_t)(NEXT() % M_NTYPE); if (g_co.missions == 0 && i == 0) { c->type = M_STRIKE; d = 1; }
        c->biome = (uint8_t)(NEXT() % NBIOME); c->diff = (uint8_t)d; c->terms = 1; c->employer = (uint8_t)(NEXT() % 5); c->world = (uint8_t)(NEXT() % 8);
        c->seed = NEXT() | 1; c->pay = (int32_t)((12000 + d * 8500) * (0.9f + (NEXT() & 255) / 850.0f)) / 100 * 100;
    }
    int lvl = g_co.run.active ? g_co.run.world * 4 + 2 : g_co.rep;      /* in a campaign, the world you are on decides what is for sale */
    int top = lvl < 4 ? CH_LANCER : lvl < 8 ? CH_WARDEN : lvl < 13 ? CH_RAVAGER : CH_BEHEMOTH;
    for (int i = 0; i < 3; i++) { s_mkt.mech[i] = (uint8_t)(NEXT() % (top + 1)); s_mkt.mvar[i] = (uint8_t)(NEXT() % 3); }
    for (int i = 0; i < 6; i++) { s_mkt.wp[i] = (uint8_t)(NEXT() % NWEAPON); if (WEAPON[s_mkt.wp[i]].price > 4000 + lvl * 700) s_mkt.wp[i] = (uint8_t)(NEXT() % 8); }
    for (int i = 0; i < 2; i++) { s_mkt.pil[i] = (uint8_t)(NEXT() % 12); s_mkt.pskill[i] = (uint8_t)(25 + NEXT() % (20 + g_co.rep * 3 > 60 ? 60 : 20 + g_co.rep * 3)); }
#undef NEXT
}
/* a wreck as a mech in the bay would be: its parts as they fell, the weapons that survived still fitted */
static void wreck_bay(int w, BayMech *b) {
    memset(b, 0, sizeof *b); b->used = 1; b->chassis = g_result.salv[w].chassis;
    for (int s = 0; s < NSEC; s++) { b->armor[s] = g_result.salv[w].armor[s]; b->inner[s] = g_result.salv[w].inner[s]; }
    for (int i = 0; i < MAXWP; i++) { b->wp[i] = g_result.salv[w].wp[i]; b->grp[i] = (uint8_t)(b->wp[i] == WP_NONE ? 1 : WEAPON[b->wp[i]].cls + 1); }
}
static int wreck_guns(int w, int *fee) {         /* how many weapons came through, and what mending the holed ones costs */
    int n = 0, f = 0;
    for (int i = 0; i < MAXWP; i++) if (g_result.salv[w].wp[i] != WP_NONE) { n++; if (g_result.salv[w].dam >> i & 1) f += WEAPON[g_result.salv[w].wp[i]].price / 4; }
    *fee = f; return n;
}
static int wreck_fee(int w) { BayMech b; int f; wreck_bay(w, &b); wreck_guns(w, &f); return bay_repair_cost(&b) + f; }

/* ------------------------------------------------------------ the screens: each is a list */
enum { SC_TITLE, SC_HQ, SC_BOARD, SC_OFFER, SC_BAY, SC_MECH, SC_LOAD, SC_PICKW, SC_LANCE, SC_PICKM, SC_MARKET, SC_BUYM, SC_BUYW, SC_SELLW, SC_HIRE, SC_PILOTS, SC_DEBRIEF, SC_SALVAGE,
       SC_START, SC_MAP, SC_EVENT, SC_EVRES, SC_WORKSHOP, SC_WORLD, SC_END };
#define LMAX 26
static char s_line[LMAX][28]; static uint8_t s_col[LMAX]; static int16_t s_tag[LMAX];
static int s_n, s_sel, s_top, s_sc = SC_TITLE, s_view;      /* s_view: a mech is on show behind the list */
static const char *s_title; static char s_foot[30]; static char s_note[30]; static float s_note_t;
static int s_bay, s_slot, s_off, s_lslot, s_show = -1, s_has_save;
static float s_spin;
static int s_nitem;
static float s_scroll, s_peek; static int s_key;              /* the map: how far it is scrolled, and how far you are looking ahead */
static int s_after = SC_MAP, s_bay_ret = SC_HQ, s_ev, s_mapsel, s_end_why;   /* after the salvage; where the bay goes back to; the event; the place picked on the map; why it ended (0 lost, 1 won, 2 abandoned, 3 broke) */
static char s_res[4][26]; static int s_ev_fight, s_want = -1;     /* s_want: once built, put the cursor on the line with this tag */
int merc_screen(void) { return s_sc; }
enum { C_WHITE, C_DIM, C_GOOD, C_WARN, C_BAD, C_HEAD };
static void add(int col, int tag, const char *f, ...) {
    if (s_n >= LMAX) return;
    char b[72]; va_list ap; va_start(ap, f); mote_vfmt(b, sizeof b, f, ap); va_end(ap);
    int i = 0; for (; b[i] && i < 27; i++) s_line[s_n][i] = b[i]; s_line[s_n][i] = 0;
    s_col[s_n] = (uint8_t)col; s_tag[s_n] = (int16_t)tag; s_n++;
}
static void note(const char *s) { fmt(s_note, sizeof s_note, "%s", s); s_note_t = 2.0f; sfx(SX_WARN, 0.6f); }
static void go(int sc) { s_sc = sc; s_sel = 0; s_top = 0; sfx(SX_OK, 0.6f); }
static void money(char *b, int cap, int32_t v) { if (v >= 10000 || v <= -10000) fmt(b, cap, "%dK", v / 1000); else fmt(b, cap, "%d", v); }

static NOINL void build(void) {
    char m[12];
    s_n = 0; s_view = 0; s_show = -1; s_foot[0] = 0;
    money(m, sizeof m, g_co.cr);
    switch (s_sc) {
    case SC_TITLE: s_title = ""; s_view = 1; s_show = CH_WARDEN;
        if (s_has_save && g_co.run.active) add(C_WHITE, 0, "CONTINUE"); add(C_WHITE, 1, "NEW CAMPAIGN"); break;
    case SC_START: s_title = "CHOOSE YOUR LANCE";
        add(C_WHITE, 0, "RECON LANCE"); add(C_DIM, 0, " JACKAL, KESTREL, 30K");
        add(C_WHITE, 1, "LINE LANCE"); add(C_DIM, 1, " LANCER, JACKAL, 16K");
        add(C_WHITE, 2, "IRON FIST"); add(C_DIM, 2, " ONE WARDEN, 9K");
        if (g_co.best) fmt(s_foot, sizeof s_foot, "BEST %d WORLD%s  WINS %d", g_co.best, g_co.best > 1 ? "S" : "", g_co.wins);
        break;
    case SC_HQ: s_title = "COMPANY";
        add(C_WHITE, 0, "BACK TO THE MAP"); add(C_WHITE, 1, "MECH BAY"); add(C_WHITE, 2, "LANCE"); add(C_WHITE, 3, "PILOTS");
        add(C_DIM, 5, g_co.look_normal ? "LOOK: NORMAL" : "LOOK: INVERTED"); add(C_BAD, 6, "ABANDON CAMPAIGN");
        fmt(s_foot, sizeof s_foot, "CR %s  WORLD %d OF 4", m, g_co.run.world + 1); break;
    case SC_EVENT: { const char *t, *tx[4], *op[3]; int n = event_lines(s_ev, &t, tx, op); s_title = t;
        for (int i = 0; i < 4; i++) if (tx[i]) add(C_WHITE, -1, "%s", tx[i]);
        for (int i = 0; i < n; i++) add(C_GOOD, i, "%s", op[i]);
        fmt(s_foot, sizeof s_foot, "CR %s", m); break; }
    case SC_EVRES: { const char *t, *tx[4], *op[3]; event_lines(s_ev, &t, tx, op); s_title = t; }
        for (int i = 0; i < 4; i++) if (s_res[i][0]) add(C_WHITE, -1, "%s", s_res[i]);
        add(C_GOOD, 0, s_ev_fight ? "TO BATTLE" : "CONTINUE");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_WORKSHOP: s_title = "WORKSHOP";
        add(C_WHITE, -1, "THE CREW WORKS"); add(C_WHITE, -1, "THROUGH THE NIGHT."); add(C_WHITE, -1, "EVERY MECH IS"); add(C_WHITE, -1, "GOOD AS NEW.");
        add(C_GOOD, 0, "CONTINUE"); break;
    case SC_WORLD: s_title = "WORLD CLEARED";
        add(C_WHITE, -1, "%s IS BEATEN.", BOSS[g_co.run.world & 3].name); add(C_WHITE, -1, "WORLD %d OF 4 IS", g_co.run.world + 1); add(C_WHITE, -1, "BEHIND YOU.");
        add(C_GOOD, 0, "ON TO WORLD %d", g_co.run.world + 2); fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_END: s_title = s_end_why == 1 ? "VICTORY" : "CAMPAIGN OVER";
        if (s_end_why == 1) { add(C_GOOD, -1, "ALL FOUR WORLDS"); add(C_GOOD, -1, "ARE YOURS."); }
        else add(C_BAD, -1, "%s", s_end_why == 2 ? "YOU WALKED AWAY." : s_end_why == 3 ? "NO MECH CAN FIGHT." : "YOU FELL TO THE BOSS.");
        add(C_WHITE, -1, "WORLDS CLEARED %d", s_end_why == 1 ? 4 : g_co.run.world);
        add(C_WHITE, -1, "BATTLES %d  KILLS %d", g_co.run.battles, g_co.run.kills);
        add(C_DIM, -1, "BEST %d  WINS %d", g_co.best, g_co.wins);
        add(C_GOOD, 0, "TO THE TITLE"); break;
    case SC_BOARD: s_title = "CONTRACTS";
        for (int i = 0; i < 3; i++) { char p[10]; money(p, sizeof p, s_offer[i].pay); add(C_WHITE, i, "%s", MISSION_NAME[s_offer[i].type]); add(C_DIM, i, " %s  LVL %d  %s", BIOME[s_offer[i].biome].name, s_offer[i].diff, p); }
        break;
    case SC_OFFER: { Contract *c = &s_offer[s_off]; char L[5][26], p[10]; mission_brief(c, L);;
        s_title = c->type == M_BOSS ? BOSS[c->boss & 3].name : MISSION_NAME[c->type]; money(p, sizeof p, c->pay);
        if (c->type == M_BOSS) add(C_BAD, -1, "THIS WORLD'S BOSS"); else if (c->special == SP_ELITE) add(C_BAD, -1, "ELITE CONTRACT");
        else add(C_DIM, -1, "%s", EMPLOYER[c->employer]);
        add(C_DIM, -1, "%s, %s", WORLD[c->world], BIOME[c->biome].name);
        add(C_WHITE, -1, "%s", L[0]); add(C_WHITE, -1, "%s", L[1]); add(C_WARN, -1, "%s", L[2]); add(C_DIM, -1, "%s", L[3]);
        add(C_WHITE, -1, "PAY %s AND SALVAGE", p);
        add(C_GOOD, 1, "LAUNCH"); add(C_WHITE, 2, "MECH BAY"); add(C_WHITE, 3, "LANCE"); break; }
    case SC_BAY: s_title = "MECH BAY";
        for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { BayMech *b = &g_co.bay[i]; int h = bay_health(b);
            add(!bay_ready(b) ? C_BAD : h < 70 ? C_WARN : C_WHITE, i, "%s  %d%%", CHASSIS[b->chassis].name, h); }
        if (!s_n) add(C_DIM, -1, "NO MECHS");
        if (s_n && s_tag[s_sel < s_n ? s_sel : 0] >= 0) { s_view = 1; s_show = g_co.bay[s_tag[s_sel < s_n ? s_sel : 0]].chassis; }
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_MECH: { BayMech *b = &g_co.bay[s_bay]; const ChassisDef *c = &CHASSIS[b->chassis]; char p[10];
        s_title = c->name; s_view = 1; s_show = b->chassis;
        add(C_DIM, -1, "%s %dT  %dKPH", CLASSN[c->cls], (int)c->tons, (int)(c->speed * 3.6f));
        add(C_WHITE, 0, "LOADOUT");
        int rc = bay_repair_cost(b) * 3 / 2; money(p, sizeof p, rc);                      /* in the field, half as much again */
        if (rc > 0) add(rc > g_co.cr ? C_BAD : C_WARN, 1, "FIELD REPAIR %s", p); else add(C_DIM, -1, "NO DAMAGE");
        money(p, sizeof p, c->price * 6 / 10 * bay_health(b) / 100); add(C_WHITE, 2, "SELL  %s", p);
        fmt(s_foot, sizeof s_foot, "CR %s", m); break; }
    case SC_LOAD: { BayMech *b = &g_co.bay[s_bay]; const ChassisDef *c = &CHASSIS[b->chassis];
        s_title = "LOADOUT";
        for (int i = 0; i < c->nhp; i++) {
            if (b->wp[i] == WP_NONE) add(C_DIM, i, "%s %c  EMPTY", SECN[c->hp[i].sec], WCN[c->hp[i].cls]);
            else add(C_WHITE, i, "%s %c  %s  G%d", SECN[c->hp[i].sec], WCN[c->hp[i].cls], WEAPON[b->wp[i]].tag, b->grp[i]);
        }
        fmt(s_foot, sizeof s_foot, "TONS %d/%d  < > GROUP", (int)(bay_tons(b) + 0.5f), (int)c->payload); break; }
    case SC_PICKW: { BayMech *b = &g_co.bay[s_bay]; const ChassisDef *c = &CHASSIS[b->chassis]; int cls = c->hp[s_slot].cls;
        s_title = cls == WC_ENERGY ? "ENERGY" : cls == WC_BALLISTIC ? "BALLISTIC" : "MISSILE";
        add(C_DIM, WP_NONE, "REMOVE");
        for (int w = 0; w < NWEAPON; w++) if (WEAPON[w].cls == cls && g_co.stock[w]) add(C_WHITE, w, "%s x%d", WEAPON[w].name, g_co.stock[w]);
        if (s_sel < s_n && s_tag[s_sel] != WP_NONE) { const WeaponDef *w = &WEAPON[s_tag[s_sel]]; fmt(s_foot, sizeof s_foot, "%dT D%d R%d H%d", (int)(w->tons + 0.5f), (int)(w->dmg * w->salvo), (int)w->range, (int)(w->heat * 100)); }
        break; }
    case SC_LANCE: s_title = "LANCE";
        for (int k = 0; k < 4; k++) {
            int b = g_co.lance[k]; Pilot *p = k ? lance_pilot(k) : 0;
            const char *who = k == 0 ? "YOU" : p ? PNAME[p->name] : "NO PILOT";
            if (b < NBAY && g_co.bay[b].used) add(!bay_ready(&g_co.bay[b]) ? C_BAD : (k && !p) ? C_DIM : C_WHITE, k, "%d %s  %s", k + 1, who, CHASSIS[g_co.bay[b].chassis].name);
            else add(C_DIM, k, "%d %s  EMPTY", k + 1, who);
        }
        fmt(s_foot, sizeof s_foot, "A: CHANGE THE MECH"); break;
    case SC_PICKM: s_title = "WHICH MECH";
        if (s_lslot) add(C_DIM, 255, "NONE");
        for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { int in = 0; for (int k = 0; k < 4; k++) if (k != s_lslot && g_co.lance[k] == i) in = 1;
            if (!in) add(bay_ready(&g_co.bay[i]) ? C_WHITE : C_BAD, i, "%s  %d%%", CHASSIS[g_co.bay[i].chassis].name, bay_health(&g_co.bay[i])); }
        break;
    case SC_PILOTS: s_title = "PILOTS";
        for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used) { Pilot *p = &g_co.pilot[i];
            if (p->hurt) add(C_BAD, i, "%s  HURT", PNAME[p->name]); else add(C_WHITE, i, "%s  SKILL %d", PNAME[p->name], p->skill);
            add(C_DIM, i, "  %d KILLS", p->kills); }
        if (!s_n) add(C_DIM, -1, "NO PILOTS. HIRE AT THE MARKET");
        break;
    case SC_MARKET: s_title = "MARKET";
        add(C_WHITE, 0, "BUY A MECH"); add(C_WHITE, 1, "BUY WEAPONS"); add(C_WHITE, 2, "SELL WEAPONS"); add(C_WHITE, 3, "HIRE A PILOT"); add(C_WHITE, 4, "MECH BAY"); add(C_GOOD, 9, "LEAVE");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_BUYM: s_title = "MECHS FOR SALE";
        for (int i = 0; i < 3; i++) if (s_mkt.mech[i] != 255) { char p[10]; money(p, sizeof p, CHASSIS[s_mkt.mech[i]].price);
            add(CHASSIS[s_mkt.mech[i]].price > g_co.cr ? C_BAD : C_WHITE, i, "%s  %s", CHASSIS[s_mkt.mech[i]].name, p); }
        if (!s_n) add(C_DIM, -1, "SOLD OUT");
        if (s_n && s_tag[s_sel < s_n ? s_sel : 0] >= 0) { s_view = 1; s_show = s_mkt.mech[s_tag[s_sel < s_n ? s_sel : 0]]; }
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_BUYW: s_title = "WEAPONS";
        for (int i = 0; i < 6; i++) if (s_mkt.wp[i] != 255) { char p[10]; money(p, sizeof p, WEAPON[s_mkt.wp[i]].price);
            add(WEAPON[s_mkt.wp[i]].price > g_co.cr ? C_BAD : C_WHITE, i, "%s %s", WEAPON[s_mkt.wp[i]].name, p); }
        if (!s_n) add(C_DIM, -1, "SOLD OUT");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_SELLW: s_title = "SELL WEAPONS";
        for (int w = 0; w < NWEAPON; w++) if (g_co.stock[w]) { char p[10]; money(p, sizeof p, WEAPON[w].price / 2); add(C_WHITE, w, "%s x%d %s", WEAPON[w].tag, g_co.stock[w], p); }
        if (!s_n) add(C_DIM, -1, "NOTHING IN THE STORES");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_HIRE: s_title = "PILOTS FOR HIRE";
        for (int i = 0; i < 2; i++) if (s_mkt.pil[i] != 255) { char p[10]; money(p, sizeof p, 4000 + s_mkt.pskill[i] * 220);
            add(C_WHITE, i, "%s  SKILL %d", PNAME[s_mkt.pil[i]], s_mkt.pskill[i]); add(C_DIM, i, "  FEE %s", p); }
        if (!s_n) add(C_DIM, -1, "NOBODY LOOKING FOR WORK");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    case SC_DEBRIEF: { Result *r = &g_result; char p[10];
        s_title = r->won ? "CONTRACT COMPLETE" : "CONTRACT FAILED";
        money(p, sizeof p, r->pay); add(C_WHITE, -1, "PAY  %s", p);
        if (r->bonus) { money(p, sizeof p, r->bonus); add(C_GOOD, -1, "BONUS  %s", p); } else if (r->won) add(C_DIM, -1, "NO BONUS");
        add(C_WHITE, -1, "KILLS  %d", r->kills);
        if (r->lost_mechs) add(C_BAD, -1, "LANCE MECHS DOWN  %d", r->lost_mechs);
        add(C_GOOD, 0, r->won && s_nitem ? "TO THE SALVAGE" : "CONTINUE");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break; }
    case SC_SALVAGE: s_title = "SALVAGE";
        /* each wreck: take the whole mech, repaired, for what the repair costs; or just pull its weapons */
        for (int w = 0; w < g_result.nsalv; w++) {
            Result *r = &g_result; char p[10]; int gf, ng = wreck_guns(w, &gf), fee = wreck_fee(w);
            if (r->salv[w].taken) { add(C_GOOD, -1, "%s  %s", CHASSIS[r->salv[w].chassis].name, r->salv[w].taken == 1 ? "TAKEN" : "STRIPPED"); continue; }
            money(p, sizeof p, fee); add(fee > g_co.cr ? C_BAD : C_WHITE, w * 2, "%s  REPAIR %s", CHASSIS[r->salv[w].chassis].name, p);
            if (ng) { money(p, sizeof p, gf); if (gf) add(gf > g_co.cr ? C_BAD : C_DIM, w * 2 + 1, " OR STRIP %d GUN%s %s", ng, ng > 1 ? "S" : "", p); else add(C_DIM, w * 2 + 1, " OR STRIP %d GUN%s FREE", ng, ng > 1 ? "S" : ""); }
        }
        add(C_GOOD, 99, "DONE");
        fmt(s_foot, sizeof s_foot, "CR %s", m); break;
    }
    if (s_want >= 0) { for (int i = 0; i < s_n; i++) if (s_tag[i] == s_want) { s_sel = i; break; } s_want = -1; }
    if (s_sel >= s_n) s_sel = s_n - 1; if (s_sel < 0) s_sel = 0;
}
static void resolve(void);
static void back(void) {
    int to;
    switch (s_sc) {
    case SC_HQ: case SC_OFFER: to = SC_MAP; break;
    case SC_BAY: case SC_LANCE: to = s_bay_ret; break;
    case SC_PILOTS: to = SC_HQ; break;
    case SC_MECH: to = SC_BAY; break;
    case SC_LOAD: to = SC_MECH; break;
    case SC_PICKW: to = SC_LOAD; break;
    case SC_PICKM: to = SC_LANCE; break;
    case SC_BUYM: case SC_BUYW: case SC_SELLW: case SC_HIRE: to = SC_MARKET; break;
    case SC_MARKET: resolve(); to = SC_MAP; break;
    case SC_START: to = SC_TITLE; break;
    default: return;
    }
    s_sc = to; s_sel = 0; s_top = 0; sfx(SX_CLICK, 0.5f);
}
/* the place chosen on the map is done with */
static void resolve(void) { g_co.run.pending = 0; company_save(); }
static int can_fight(void) {
    int cheapest = 1 << 30;
    for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { if (bay_ready(&g_co.bay[i])) return 1; int c = bay_repair_cost(&g_co.bay[i]) * 3 / 2; if (c < cheapest) cheapest = c; }
    return cheapest <= g_co.cr;
}
static void finish_run(int why) {
    s_end_why = why;
#ifdef MOTE_HOST
    fprintf(stderr, "CAMPAIGN OVER: %s, world %d, battles %d, kills %d\n", why == 1 ? "VICTORY" : why == 2 ? "abandoned" : why == 3 ? "no mech can fight" : "lost to the boss", g_co.run.world + 1, g_co.run.battles, g_co.run.kills);
#endif
    int w = why == 1 ? 4 : g_co.run.world;
    if (w > g_co.best) g_co.best = (uint8_t)w;
    if (why == 1 && g_co.wins < 255) g_co.wins++;
}
/* what the debrief does to the company, once */
static NOINL void settle(void) {
    Result *r = &g_result;
    g_co.cr += r->pay + r->bonus; g_co.missions++; g_co.day += 2 + (hash32(g_co.day) & 3);
    if (r->won) g_co.rep = (uint8_t)(g_co.rep + 1 + g_contract.diff / 3 > 30 ? 30 : g_co.rep + 1 + g_contract.diff / 3); else if (g_co.rep > 1) g_co.rep--;
    for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used && g_co.pilot[i].hurt) g_co.pilot[i].hurt--;
    for (int k = 0; k < 4; k++) {
        Mech *m = &g_mech[k];
        if (m->bay >= NBAY) continue;
        Pilot *p = k ? lance_pilot(k) : 0;
        mech_to_bay(m);
        if (p) { g_co.cr -= 1200 + p->skill * 30; if (p->skill < 95) p->skill += 2; }
        if (!m->alive) {
            if (!r->won) { g_co.bay[m->bay].used = 0; for (int q = 0; q < 4; q++) if (g_co.lance[q] == m->bay) g_co.lance[q] = 255; }   /* left on the field */
            if (p) { if ((rnd() & 3) == 0) p->used = 0; else p->hurt = 2; }
        }
    }
    for (int i = 1; i < MAXMECH; i++) if (g_mech[i].side == 1 && !g_mech[i].alive && g_mech[i].dying > 0) { Pilot *p = lance_pilot(1 + (int)(rnd() % 3)); if (p && (rnd() & 1)) p->kills++; }
    /* your own mech gone: you take the best one left */
    if (g_co.lance[0] >= NBAY || !bay_ready(&g_co.bay[g_co.lance[0]])) {
        int bi = -1; for (int i = 0; i < NBAY; i++) if (bay_ready(&g_co.bay[i]) && (bi < 0 || CHASSIS[g_co.bay[i].chassis].tons > CHASSIS[g_co.bay[bi].chassis].tons)) bi = i;
        if (bi < 0) for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { bi = i; break; }
        for (int k = 1; k < 4; k++) if (g_co.lance[k] == bi) g_co.lance[k] = 255;
        g_co.lance[0] = (uint8_t)(bi < 0 ? 255 : bi);
    }
    s_nitem = r->won ? r->nsalv : 0;
    g_co.run.battles++; g_co.run.kills = (uint16_t)(g_co.run.kills + r->kills);
    /* and where the campaign goes from here */
    g_co.run.pending = 0;
    if (g_contract.type == M_BOSS) {
        if (!r->won) { finish_run(0); s_after = SC_END; }
        else if (g_co.run.world >= 3) { finish_run(1); s_after = SC_END; }
        else s_after = SC_WORLD;
    } else s_after = can_fight() ? SC_MAP : (finish_run(3), SC_END);
    day_roll(); company_save();
}
void merc_debrief(void) { settle(); s_sc = SC_DEBRIEF; s_sel = 0; s_top = 0; }
void merc_title(void) { s_sc = SC_TITLE; s_sel = 0; }
void merc_goto_hq(void) { company_new(); run_new(0); s_has_save = 1; s_sc = SC_MAP; s_sel = 0; s_mapsel = 0; }
#ifdef MOTE_HOST
/* for pictures: IRON_SCREEN "screen [arg]" after a campaign is started (event: arg the event; offer: arg 1 a boss) */
void merc_debug_screen(const char *v) {
    int sc = 0, arg = 0; sscanf(v, "%d %d", &sc, &arg);
    s_sc = sc; s_sel = 0;
    if (sc == SC_EVENT) s_ev = arg;
    if (sc == SC_EVRES) { s_ev = arg; s_ev_fight = event_choose(arg, 0, s_res); }
    if (sc == SC_OFFER) { Run *r = &g_co.run; r->row = arg ? MAP_ROWS - 1 : 2; r->col = 0; if (!arg) r->node[2][0].type = N_ELITE; run_contract(r->row, 0, &s_offer[0]); s_off = 0; s_want = 1; }
    if (sc == SC_SALVAGE || sc == SC_DEBRIEF) {
        Result *r = &g_result; memset(r, 0, sizeof *r); r->won = 1; r->kills = 3; r->pay = 31000; r->bonus = 6200; r->bonus_done = 1; r->nsalv = 2;
        r->salv[0].chassis = CH_LANCER; r->salv[1].chassis = CH_WARDEN;
        for (int k = 0; k < NSEC; k++) { r->salv[0].armor[k] = (uint8_t)(CHASSIS[CH_LANCER].armor[k] * 2 / 3); r->salv[0].inner[k] = CHASSIS[CH_LANCER].inner[k];
                                         r->salv[1].armor[k] = (uint8_t)(CHASSIS[CH_WARDEN].armor[k] / 4); r->salv[1].inner[k] = (uint8_t)(CHASSIS[CH_WARDEN].inner[k] / 2); }
        r->salv[1].inner[S_CT] = 0;
        for (int w = 0; w < MAXWP; w++) { r->salv[0].wp[w] = w < 3 ? (uint8_t)(w == 0 ? W_AC_M : w == 1 ? W_MLAS : W_SRM4) : WP_NONE; r->salv[1].wp[w] = w < 2 ? (uint8_t)W_LRM10 : WP_NONE; }
        r->salv[1].dam = 1; s_nitem = 2; s_after = SC_MAP; g_co.cr = 52000;
    }
    if (sc == SC_END) { g_co.run.battles = 14; g_co.run.kills = 31; g_co.run.world = 2; finish_run(0); }
    if (sc == SC_MAP && arg) { Run *r = &g_co.run; int c = 0; for (int row = 0; row < arg && row < MAP_ROWS - 1; row++) { int cols[MAP_W]; int n = run_next(cols); c = cols[n / 2]; r->row = (uint8_t)row; r->col = (uint8_t)c; r->path[row] = (uint8_t)c; } }
}
#endif
void merc_init(void) { s_has_save = company_load(); if (!s_has_save) company_new(); day_roll(); s_sc = SC_TITLE; }

/* ------------------------------------------------------------ the map */
static void open_node(void) {
    Run *r = &g_co.run;
    switch (r->node[r->row][r->col].type) {
    case N_CONTRACT: case N_ELITE: case N_BOSS: run_contract(r->row, r->col, &s_offer[0]); s_off = 0; go(SC_OFFER); s_want = 1;
#ifdef MOTE_HOST
        if (getenv("IRON_AUTO")) for (int k = 0; k < 4; k++) { int b = g_co.lance[k]; if (b >= NBAY) continue; int c = bay_repair_cost(&g_co.bay[b]) * 3 / 2;     /* (the stand-in player mends before a fight) */
            if (c && c <= g_co.cr) { g_co.cr -= c; for (int q = 0; q < NSEC; q++) { g_co.bay[b].armor[q] = CHASSIS[g_co.bay[b].chassis].armor[q]; g_co.bay[b].inner[q] = CHASSIS[g_co.bay[b].chassis].inner[q]; } } }
#endif
        break;
    case N_EVENT: s_ev = event_pick(r->row, r->col); go(SC_EVENT); break;
    case N_MARKET: go(SC_MARKET); break;
    case N_REPAIR:
        for (int b = 0; b < NBAY; b++) if (g_co.bay[b].used) for (int k = 0; k < NSEC; k++) { g_co.bay[b].armor[k] = CHASSIS[g_co.bay[b].chassis].armor[k]; g_co.bay[b].inner[k] = CHASSIS[g_co.bay[b].chassis].inner[k]; }
        for (int i = 0; i < NPILOT; i++) if (g_co.pilot[i].used && g_co.pilot[i].hurt) g_co.pilot[i].hurt--;
        company_save(); go(SC_WORKSHOP); break;
    }
}
static void enter_node(int row, int col) {
    Run *r = &g_co.run;
    r->row = (uint8_t)row; r->col = (uint8_t)col; r->path[row] = (uint8_t)col; r->pending = 1; g_co.day++; s_peek = 0;
#ifdef MOTE_HOST
    fprintf(stderr, "CAMPAIGN world %d row %d: %s  (cr %d)\n", r->world + 1, row, NODE_NAME[r->node[row][col].type], g_co.cr);
#endif
    if (r->node[row][col].type == N_MARKET) day_roll();
    company_save(); open_node();
}
static void map_update(const MoteInput *in) {
    Run *r = &g_co.run; int cols[MAP_W], n = run_next(cols);
    if (mote_just_pressed(in, MOTE_BTN_B)) { go(SC_HQ); return; }
    /* up and down look along the map; the view drifts back when you choose again */
    if (mote_pressed(in, MOTE_BTN_UP)) s_peek += 3; if (mote_pressed(in, MOTE_BTN_DOWN)) s_peek -= 3;
    s_key = mote_pressed(in, MOTE_BTN_LB);
    if (r->pending) { if (mote_just_pressed(in, MOTE_BTN_A)) open_node(); return; }
    if (n == 0) return;
    if (s_mapsel >= n) s_mapsel = 0;
    if (mote_just_pressed(in, MOTE_BTN_RIGHT)) { s_mapsel = (s_mapsel + 1) % n; s_peek = 0; sfx(SX_CLICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_LEFT)) { s_mapsel = (s_mapsel + n - 1) % n; s_peek = 0; sfx(SX_CLICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_A)) enter_node(r->row == 255 ? 0 : r->row + 1, cols[s_mapsel]);
}
/* the map is taller than the screen: it scrolls to keep the next row in view (and up and down look further) */
#define ROWH 17
#define MAPTOP 24
#define MAPBOT 111
static void node_xy(int row, int col, int *x, int *y) {
    int n = g_co.run.n[row]; uint32_t h = hash32(g_co.run.seed + (uint32_t)(row * 8 + col) * 131u + g_co.run.world);
    *x = 64 + (int)((col - (n - 1) * 0.5f) * (n >= 4 ? 29 : 34)) + (int)(h % 7) - 3;
    *y = MAPBOT - 7 - row * ROWH + (int)s_scroll;
}
static NOINL void map_overlay(uint16_t *fb) {
    Run *r = &g_co.run;
    static const uint16_t NC[N_NTYPE] = { RGB(220, 224, 236), RGB(255, 90, 70), RGB(110, 220, 255), RGB(255, 200, 60), RGB(110, 255, 130), RGB(255, 60, 60) };
    static const char NL[N_NTYPE] = { 'C', 'E', '?', 'M', '+', 'B' };
    g_api->draw_rect(fb, 0, 0, 128, 128, RGB(10, 14, 22), 1, 0, 128);
    for (int y = MAPTOP; y < MAPBOT; y += 8) for (int x = 4; x < 128; x += 8) fb[y * 128 + x] = RGB(26, 32, 46);
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED);
    char t[32]; fmt(t, sizeof t, "WORLD %d: %s", r->world + 1, BIOME[r->order[r->world]].name);
    mote_ftext(g_api, fb, F, t, 3, 1, RGB(255, 200, 60));
    { char m[12]; money(m, sizeof m, g_co.cr); int fit = 0, all = 0; for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { all++; fit += bay_ready(&g_co.bay[i]); }
      fmt(t, sizeof t, "CR %s  MECHS %d/%d FIT", m, fit, all); hud_text(fb, 3, 15, 5, t); hud_text(fb, 101, 15, 1, "LB:KEY"); }
    int cols[MAP_W], n = run_next(cols); if (s_mapsel >= n) s_mapsel = 0;
    int blink = (g_api->micros() / 250000) & 1;
    { int focus = r->row == 255 ? 0 : r->pending ? r->row : r->row + 1; if (focus > MAP_ROWS - 1) focus = MAP_ROWS - 1;
      float maxs = (MAP_ROWS - 1) * ROWH - (MAPBOT - MAPTOP - 22), base = focus * ROWH - 30;   /* (maxs: the boss row in full view) */
      s_peek = clampf(s_peek, -base, maxs - base);
      float want = clampf(base + s_peek, 0, maxs);
      s_scroll += (want - s_scroll) * 0.2f; if (fabsf(want - s_scroll) < 0.5f) s_scroll = want;
      if (s_scroll > 1) for (int x = 60; x <= 68; x++) fb[(MAPBOT + 1) * 128 + x] = RGB(120, 130, 150);      /* more map below */
      if (s_scroll < maxs - 1) for (int x = 60; x <= 68; x++) fb[(MAPTOP - 2) * 128 + x] = RGB(120, 130, 150); }   /* and above */
    /* the roads */
    for (int row = 0; row < MAP_ROWS - 1; row++) for (int c = 0; c < r->n[row]; c++) for (int j = 0; j < r->n[row + 1]; j++) {
        if (!(r->node[row][c].links >> j & 1)) continue;
        int x0, y0, x1, y1; node_xy(row, c, &x0, &y0); node_xy(row + 1, j, &x1, &y1);
        int trod = r->path[row] == c && r->path[row + 1] == j;
        g_api->draw_line(fb, x0, y0 - 5, x1, y1 + 5, trod ? RGB(255, 200, 60) : RGB(56, 66, 88), MAPTOP, MAPBOT);
    }
    /* the places */
    for (int row = 0; row < MAP_ROWS; row++) for (int c = 0; c < r->n[row]; c++) {
        int x, y; node_xy(row, c, &x, &y); int ty = r->node[row][c].type, big = ty == N_BOSS;
        if (y < MAPTOP - 8 || y > MAPBOT + 8) continue;
        int hw = big ? 7 : 5, hh = big ? 6 : 5;
        int done = r->path[row] == c && (row < r->row || (row == r->row && !r->pending)), here = row == r->row && c == r->col && r->row != 255;
        int can = 0, sel = 0; for (int k = 0; k < n; k++) if ((r->row == 255 ? 0 : r->row + 1) == row && cols[k] == c) { can = 1; sel = k == s_mapsel; }
        int past = r->row != 255 && row <= r->row && !here;
        uint16_t col = NC[ty];
        g_api->draw_rect(fb, x - hw, y - hh, hw * 2 + 1, hh * 2 + 1, done || here ? scale565(col, 14) : RGB(18, 22, 32), 1, MAPTOP, MAPBOT);
        g_api->draw_rect(fb, x - hw, y - hh, hw * 2 + 1, hh * 2 + 1, past && !done ? RGB(44, 48, 60) : col, 0, MAPTOP, MAPBOT);
        char l[2] = { NL[ty], 0 }; if (y - 2 >= MAPTOP && y + 3 <= MAPBOT) hud_text(fb, x - 1, y - 2, past && !done ? 5 : ty == N_ELITE || ty == N_BOSS ? 2 : ty == N_EVENT ? 4 : ty == N_MARKET ? 1 : ty == N_REPAIR ? 0 : 3, l);
        if ((sel && !r->pending) || (here && r->pending)) {
            if (blink) g_api->draw_rect(fb, x - hw - 2, y - hh - 2, hw * 2 + 5, hh * 2 + 5, RGB(255, 200, 60), 0, MAPTOP, MAPBOT);
            /* what it is, along the foot: its name, then what it means */
            char d[32], e[32]; int c1 = ty == N_ELITE || ty == N_BOSS ? 2 : ty == N_EVENT ? 4 : ty == N_MARKET ? 1 : ty == N_REPAIR ? 0 : 3;
            if (ty == N_CONTRACT || ty == N_ELITE) { Contract cc; run_contract(row, c, &cc); char p[10]; money(p, sizeof p, cc.pay);
                fmt(d, sizeof d, "%s: %s", ty == N_ELITE ? "ELITE" : "CONTRACT", MISSION_NAME[cc.type]); fmt(e, sizeof e, "LEVEL %d, PAYS %s", cc.diff, p); }
            else if (ty == N_BOSS) { fmt(d, sizeof d, "BOSS: %s", BOSS[r->world & 3].name); fmt(e, sizeof e, "WIN TO LEAVE THIS WORLD"); }
            else if (ty == N_EVENT) { fmt(d, sizeof d, "EVENT"); fmt(e, sizeof e, "SOMETHING ON THE ROAD"); }
            else if (ty == N_MARKET) { fmt(d, sizeof d, "MARKET"); fmt(e, sizeof e, "BUY, SELL, HIRE PILOTS"); }
            else { fmt(d, sizeof d, "WORKSHOP"); fmt(e, sizeof e, "EVERY MECH MENDED FREE"); }
            hud_text(fb, 64 - hud_textw(d) / 2, 115, c1, d);
            hud_text(fb, 64 - hud_textw(e) / 2, 122, 3, e);
        } else if (can && blink) g_api->draw_rect(fb, x - hw - 1, y - hh - 1, hw * 2 + 3, hh * 2 + 3, scale565(RGB(255, 200, 60), 16), 0, MAPTOP, MAPBOT);
    }
    /* LB held: what each mark means */
    if (s_key) {
        g_api->draw_rect(fb, 10, 26, 108, 84, RGB(14, 18, 28), 1, 0, 128); g_api->draw_rect(fb, 10, 26, 108, 84, RGB(80, 90, 110), 0, 0, 128);
        static const char *const KN[N_NTYPE] = { "CONTRACT: A FIGHT", "ELITE: HARD, PAYS MORE", "EVENT: ON THE ROAD", "MARKET: BUY AND SELL", "WORKSHOP: FREE REPAIRS", "BOSS: THE WORLD'S END" };
        static const uint8_t KC[N_NTYPE] = { 3, 2, 4, 1, 0, 2 };
        for (int k = 0; k < N_NTYPE; k++) {
            int y = 32 + k * 12; char l[2] = { NL[k], 0 };
            g_api->draw_rect(fb, 15, y - 2, 9, 9, NC[k], 0, 0, 128); hud_text(fb, 18, y, KC[k], l);
            hud_text(fb, 28, y, 3, KN[k]);
        }
        hud_text(fb, 16, 102, 5, "YELLOW: THE ROAD YOU TOOK");
    }
}
static NOINL int act(int tag) {
    BayMech *b = &g_co.bay[s_bay];
    switch (s_sc) {
    case SC_TITLE: if (tag == 1) go(SC_START); else { go(SC_MAP); s_mapsel = 0; } break;
    case SC_START: company_new(); run_new(tag); day_roll(); company_save(); s_has_save = 1; go(SC_MAP); s_mapsel = 0; break;
    case SC_HQ: if (tag == 5) { g_co.look_normal ^= 1; company_save(); sfx(SX_CLICK, 0.6f); break; }
        if (tag == 6) { finish_run(2); company_save(); go(SC_END); break; }
        s_bay_ret = SC_HQ;
        go(tag == 0 ? SC_MAP : tag == 1 ? SC_BAY : tag == 2 ? SC_LANCE : SC_PILOTS); break;
    case SC_BOARD: s_off = tag; go(SC_OFFER); s_sel = 8; break;
    case SC_EVENT: s_ev_fight = event_choose(s_ev, tag, s_res); company_save(); go(SC_EVRES);
#ifdef MOTE_HOST
        fprintf(stderr, "  event: %s / %s%s\n", s_res[0], s_res[1], s_ev_fight ? " -> fight" : "");
#endif
        break;
    case SC_EVRES: resolve();
        if (s_ev_fight) { if (g_co.lance[0] >= NBAY || !bay_ready(&g_co.bay[g_co.lance[0]])) { note("YOUR MECH IS NOT FIT"); go(SC_MAP); break; } sfx(SX_OK, 1.0f); return 1; }
        go(SC_MAP); break;
    case SC_WORKSHOP: resolve(); go(SC_MAP); break;
    case SC_WORLD: run_world(g_co.run.world + 1); if (g_co.run.world > g_co.best) g_co.best = g_co.run.world; company_save(); go(SC_MAP); s_mapsel = 0; break;
    case SC_END: g_co.run.active = 0; company_save(); go(SC_TITLE); break;
    case SC_OFFER:
        if (tag == 2 || tag == 3) { s_bay_ret = SC_OFFER; go(tag == 2 ? SC_BAY : SC_LANCE); break; }
        if (tag == 1) {
            if (g_co.lance[0] >= NBAY || !bay_ready(&g_co.bay[g_co.lance[0]])) { note("YOUR MECH IS NOT FIT"); break; }
            g_contract = s_offer[s_off];
            sfx(SX_OK, 1.0f); return 1;
        }
        break;
    case SC_BAY: if (tag >= 0) { s_bay = tag; go(SC_MECH); s_sel = 1; } break;
    case SC_MECH:
        if (tag == 0) go(SC_LOAD);
        else if (tag == 1) { int c = bay_repair_cost(b) * 3 / 2; if (c > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
            g_co.cr -= c; for (int s = 0; s < NSEC; s++) { b->armor[s] = CHASSIS[b->chassis].armor[s]; b->inner[s] = CHASSIS[b->chassis].inner[s]; } sfx(SX_OK, 0.8f); company_save(); }
        else if (tag == 2) { int n = 0; for (int i = 0; i < NBAY; i++) n += g_co.bay[i].used;
            if (n <= 1) { note("YOUR LAST MECH"); break; }
            g_co.cr += CHASSIS[b->chassis].price * 6 / 10 * bay_health(b) / 100;
            for (int i = 0; i < MAXWP; i++) if (b->wp[i] != WP_NONE && g_co.stock[b->wp[i]] < 99) g_co.stock[b->wp[i]]++;
            b->used = 0; for (int k = 0; k < 4; k++) if (g_co.lance[k] == s_bay) g_co.lance[k] = 255;
            if (g_co.lance[0] == 255) for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { g_co.lance[0] = (uint8_t)i; break; }
            company_save(); go(SC_BAY); }
        break;
    case SC_LOAD: s_slot = tag; go(SC_PICKW); break;
    case SC_PICKW: {
        float t = bay_tons(b) - (b->wp[s_slot] != WP_NONE ? WEAPON[b->wp[s_slot]].tons : 0) + (tag != WP_NONE ? WEAPON[tag].tons : 0);
        if (t > CHASSIS[b->chassis].payload + 0.01f) { note("TOO HEAVY FOR IT"); break; }
        if (b->wp[s_slot] != WP_NONE && g_co.stock[b->wp[s_slot]] < 99) g_co.stock[b->wp[s_slot]]++;
        if (tag != WP_NONE) g_co.stock[tag]--;
        b->wp[s_slot] = (uint8_t)tag; company_save(); go(SC_LOAD); s_sel = s_slot; break; }
    case SC_LANCE: s_lslot = tag; go(SC_PICKM); break;
    case SC_PICKM: g_co.lance[s_lslot] = (uint8_t)tag; company_save(); go(SC_LANCE); s_sel = s_lslot; break;
    case SC_MARKET: if (tag == 9) { resolve(); go(SC_MAP); break; }
        if (tag == 4) { s_bay_ret = SC_MARKET; go(SC_BAY); break; }
        go(tag == 0 ? SC_BUYM : tag == 1 ? SC_BUYW : tag == 2 ? SC_SELLW : SC_HIRE); break;
    case SC_BUYM: { if (tag < 0) break; int ch = s_mkt.mech[tag], f = bay_free();
        if (CHASSIS[ch].price > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
        if (f < 0) { note("THE BAY IS FULL"); break; }
        g_co.cr -= CHASSIS[ch].price; bay_stock(&g_co.bay[f], ch, s_mkt.mvar[tag]); s_mkt.mech[tag] = 255;
        for (int k = 1; k < 4; k++) if (g_co.lance[k] == 255) { g_co.lance[k] = (uint8_t)f; break; }
        sfx(SX_OK, 1.0f); company_save(); break; }
    case SC_BUYW: { if (tag < 0) break; int w = s_mkt.wp[tag];
        if (WEAPON[w].price > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
        g_co.cr -= WEAPON[w].price; if (g_co.stock[w] < 99) g_co.stock[w]++; s_mkt.wp[tag] = 255; sfx(SX_OK, 0.8f); company_save(); break; }
    case SC_SELLW: if (tag >= 0 && g_co.stock[tag]) { g_co.stock[tag]--; g_co.cr += WEAPON[tag].price / 2; sfx(SX_OK, 0.6f); company_save(); } break;
    case SC_HIRE: { if (tag < 0) break; int fee = 4000 + s_mkt.pskill[tag] * 220, f = -1;
        for (int i = 0; i < NPILOT; i++) if (!g_co.pilot[i].used) { f = i; break; }
        if (fee > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
        if (f < 0) { note("NO MORE BUNKS"); break; }
        g_co.cr -= fee; memset(&g_co.pilot[f], 0, sizeof(Pilot)); g_co.pilot[f].used = 1; g_co.pilot[f].name = s_mkt.pil[tag]; g_co.pilot[f].skill = s_mkt.pskill[tag];
        s_mkt.pil[tag] = 255; sfx(SX_OK, 1.0f); company_save(); break; }
    case SC_DEBRIEF: go(g_result.won && s_nitem ? SC_SALVAGE : s_after); break;
    case SC_SALVAGE: {
        if (tag == 99) { company_save(); go(s_after); break; }
        Result *r = &g_result; int w = tag / 2, gf; wreck_guns(w, &gf);
        if (r->salv[w].taken) break;
        if (tag & 1) {                                   /* its weapons, into the stores */
            if (gf > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
            g_co.cr -= gf; for (int i = 0; i < MAXWP; i++) if (r->salv[w].wp[i] != WP_NONE && g_co.stock[r->salv[w].wp[i]] < 99) g_co.stock[r->salv[w].wp[i]]++;
            r->salv[w].taken = 2;
        } else {                                         /* the whole mech: hauled back and rebuilt, its surviving weapons still on it */
            int fee = wreck_fee(w), f = bay_free();
            if (fee > g_co.cr) { note("NOT ENOUGH CREDITS"); break; }
            if (f < 0) { note("THE BAY IS FULL"); break; }
            g_co.cr -= fee; wreck_bay(w, &g_co.bay[f]);
            for (int s = 0; s < NSEC; s++) { g_co.bay[f].armor[s] = CHASSIS[g_co.bay[f].chassis].armor[s]; g_co.bay[f].inner[s] = CHASSIS[g_co.bay[f].chassis].inner[s]; }
            for (int k = 1; k < 4; k++) if (g_co.lance[k] == 255) { g_co.lance[k] = (uint8_t)f; break; }
            r->salv[w].taken = 1;
        }
        sfx(SX_OK, 0.8f); break; }
    }
    return 0;
}
int merc_update(const MoteInput *in, float dt) {
    s_spin += dt * 0.6f; if (s_note_t > 0) s_note_t -= dt;
    if (s_sc == SC_MAP) { map_update(in); if (s_sc == SC_MAP) return 0; build(); return 0; }
    build();
    int start = 0;
    if (mote_just_pressed(in, MOTE_BTN_DOWN)) { int g = 0; do { s_sel = (s_sel + 1) % s_n; } while (s_tag[s_sel] < 0 && ++g < s_n); sfx(SX_CLICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_UP)) { int g = 0; do { s_sel = (s_sel + s_n - 1) % s_n; } while (s_tag[s_sel] < 0 && ++g < s_n); sfx(SX_CLICK, 0.4f); }
    if (s_n && s_tag[s_sel] < 0) { int g = 0; do { s_sel = (s_sel + 1) % s_n; } while (s_tag[s_sel] < 0 && ++g < s_n); }
    if (s_sc == SC_LOAD && s_n && (mote_just_pressed(in, MOTE_BTN_LEFT) || mote_just_pressed(in, MOTE_BTN_RIGHT))) {
        BayMech *b = &g_co.bay[s_bay]; int i = s_tag[s_sel];
        b->grp[i] = (uint8_t)((b->grp[i] - 1 + (mote_just_pressed(in, MOTE_BTN_RIGHT) ? 1 : 2)) % 3 + 1); sfx(SX_CLICK, 0.5f);
    }
    if (mote_just_pressed(in, MOTE_BTN_A) && s_n && s_tag[s_sel] >= 0) start = act(s_tag[s_sel]);
    else if (mote_just_pressed(in, MOTE_BTN_B)) back();
    build();
    return start;
}
/* the title: one of the big mechs, close and from low down, walking at you; the lettering over it */
static struct { int ch, side; float yaw, ang, back, eh, lh, fov; } TT = { CH_RAVAGER, 0, -0.4f, 3.6f, 25, 0.8f, 12, 52 };
static int s_logo = 4;
static const MoteImage *logo_img(void) { static const MoteImage *L[5] = { &logo_a_img, &logo_b_img, &logo_c_img, &logo_d_img, &logo_e_img }; return L[s_logo]; }
int merc_title_biome(void) {
#ifdef MOTE_HOST
    if (getenv("IRON_TBIOME")) return atoi(getenv("IRON_TBIOME"));
#endif
    return 2;
}
static NOINL void title_scene(void) {
#ifdef MOTE_HOST
    { static int once; if (!once) { once = 1;
        if (getenv("IRON_TITLE")) sscanf(getenv("IRON_TITLE"), "%d %d %f %f %f %f %f %f", &TT.ch, &TT.side, &TT.yaw, &TT.ang, &TT.back, &TT.eh, &TT.lh, &TT.fov);
        if (getenv("IRON_LOGO")) s_logo = (getenv("IRON_LOGO")[0] - 'a') % 5; } }
#endif
    float h = world_h(0, 0);
    Vec3 eye = v3(sinf(TT.ang) * TT.back, h + TT.eh, cosf(TT.ang) * TT.back), tgt = v3(0, h + TT.lh, 0);
    Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw)); Mat3 cam;
    cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw;
    V.pos = eye; V.b = cam; V.tanh = tanf(TT.fov * 0.5f * PI / 180);
    g_api->scene_camera(&cam, eye, TT.fov);
    world_view(); world_draw();
    mech_draw_at(TT.ch, TT.side, v3(0, h, 0), TT.ang + TT.yaw, s_spin * 2.2f);
}
/* the mech on show: out on the apron, turning slowly */
void merc_scene(float dt) {
    (void)dt;
    if (s_sc == SC_TITLE) { title_scene(); return; }
    Mat3 f = yaw_frame(0.4f);
    float h = world_h(0, 0);
    Vec3 tgt = v3(0, h + 6.5f, 0), eye = v3_add(tgt, v3_add(v3_scale(f.r[2], -30), v3(0, 3, 0)));
    Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw)); Mat3 cam;
    cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw;
    /* the list sits low on the screen: look a little down so the mech stands in the clear upper part */
    cam = pitch_frame(cam, -0.2f);
    V.pos = eye; V.b = cam; V.tanh = tanf(25 * PI / 180);
    g_api->scene_camera(&cam, eye, 50);
    world_view(); world_draw();
    if (s_view && s_show >= 0) mech_draw_at(s_show, 0, v3(0, h, 0), s_spin + 2.6f, s_sc == SC_TITLE ? s_spin * 4 : 0);
}
#ifdef MOTE_HOST
/* for pictures: one chassis on the apron, from where you like */
void merc_show(int ch, int side, float yaw, float phase, float back, float high, float cam_yaw) {
    Mat3 f = yaw_frame(cam_yaw); float h = world_h(0, 0);
    Vec3 tgt = v3(0, h + 5.5f, 0), eye = v3_add(tgt, v3_add(v3_scale(f.r[2], -back), v3(0, high, 0)));
    Vec3 fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw)); Mat3 cam;
    cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw;
    V.pos = eye; V.b = cam; V.tanh = tanf(20 * PI / 180);
    g_api->scene_camera(&cam, eye, 40);
    world_view(); world_draw();
    static Mech show; memset(&show, 0, sizeof show);
    mech_spawn(11, ch, side, v3(0, 0, 0), yaw); g_mech[11].phase = phase; g_mech[11].speed = phase != 0 ? CHASSIS[ch].speed * 0.9f : 0; mech_move(&g_mech[11], 0, 0.0001f); g_mech[11].pos = v3(0, h, 0);
    mech_draw(&g_mech[11]);
}
#endif
void merc_overlay(uint16_t *fb) {
#ifdef MOTE_HOST
    if (getenv("IRON_NOUI")) return;
#endif
    if (s_sc == SC_MAP) { map_overlay(fb); return; }
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED), *T = g_api->ui_font(MOTE_FONT_LARGE);
    static const uint16_t COL[6] = { RGB(236, 236, 240), RGB(130, 140, 160), RGB(110, 255, 130), RGB(255, 200, 60), RGB(255, 90, 70), RGB(255, 200, 60) };
    int rows = s_view ? 4 : 8, y0 = s_view ? 68 : 17;
    if (s_sc == SC_TITLE) { rows = 2; y0 = 101; }
    if (!s_view) g_api->draw_rect(fb, 0, 0, 128, 128, RGB(10, 14, 22), 1, 0, 128);
    else if (s_sc != SC_TITLE) { for (int y = y0 - 3; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = scale565(fb[y * 128 + x], 9); }
    if (s_sc == SC_TITLE) {
        const MoteImage *lg = logo_img(); (void)T;
        g_api->blit(fb, lg, (128 - lg->w) / 2, 4, 0, 0, lg->w, lg->h, 0, 0, 128);
    } else {
        if (!s_view) g_api->draw_rect(fb, 0, 0, 128, 14, RGB(26, 34, 50), 1, 0, 128);
        else for (int y = 0; y < 14; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = scale565(fb[y * 128 + x], 9);   /* over the picture: the title on a dark band */
        mote_ftext(g_api, fb, F, s_title, 3, 1, COL[C_HEAD]);
    }
    if (s_sel < s_top) s_top = s_sel; if (s_sel >= s_top + rows) s_top = s_sel - rows + 1;
    if (s_top > 0 && s_tag[s_top - 1] < 0 && s_sel - (s_top - 1) < rows) s_top--;        /* keep a heading line above its choice in view */
    for (int i = 0; i < rows && s_top + i < s_n; i++) {
        int k = s_top + i, y = y0 + i * 12;
        if (s_sc == SC_TITLE) {                    /* over the picture: outlined words, the chosen one amber */
            static const int8_t O[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
            uint16_t c = k == s_sel ? RGB(255, 200, 60) : RGB(236, 236, 240);
            for (int q = 0; q < 8; q++) mote_ftextc(g_api, fb, F, 64 + O[q][0], y + O[q][1], RGB(10, 8, 6), s_line[k]);
            mote_ftextc(g_api, fb, F, 64, y, c, s_line[k]);
            continue;
        }
        if (k == s_sel && s_tag[k] >= 0) g_api->draw_rect(fb, 0, y, 128, 12, RGB(40, 60, 96), 1, 0, 128);
        mote_ftext(g_api, fb, F, s_line[k], 3, y, COL[s_col[k]]);
    }
    if (s_top + rows < s_n) g_api->draw_rect(fb, 122, y0 + rows * 12 - 3, 3, 2, COL[C_DIM], 1, 0, 128);
    if (s_top > 0) g_api->draw_rect(fb, 122, y0, 3, 2, COL[C_DIM], 1, 0, 128);
    if (s_note_t > 0) { g_api->draw_rect(fb, 0, 115, 128, 13, RGB(90, 20, 20), 1, 0, 128); mote_ftextc(g_api, fb, F, 64, 115, 0xFFFF, s_note); }
    else if (s_foot[0]) hud_text(fb, 3, 120, 1, s_foot);
}
