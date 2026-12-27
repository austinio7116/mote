/* Ironstride — missions: each contract's ground, forces and objectives, built from its seed. */
#include "iron.h"

const char *const MISSION_NAME[M_NTYPE] = { "STRIKE", "DEMOLITION", "DEFENCE", "ASSASSINATION", "ESCORT", "RECON", "BOSS" };
Vec3 g_nav; int g_nav_on; const char *g_nav_name; float g_mission_t;
Result g_result;
static struct {
    uint8_t type, diff, stage, complete, bonus_fail;
    float t, hold, end_t, wave_t;
    int wave, hq, need0, boss;
    Vec3 nav[4]; int nnav, navi;
    int convoy[3]; Vec3 route[4]; uint8_t leg[3];
    uint32_t r;
    float art_t, art_cd; Vec3 art; int art_on, phase; float boss_hp0;   /* boss fights: shellfire on the way; reinforcements called */
} M;
static const char *const NAVN[4] = { "NAV A", "NAV B", "NAV C", "NAV D" };
#define NEXT() (M.r = hash32(M.r + 0x9E3779B9u))
#define FR() ((NEXT() & 0xFFFF) / 65535.0f)

static int free_slot(void) { for (int i = 4; i < MAXMECH; i++) if (!g_mech[i].alive && g_mech[i].dying <= 0) return i; return -1; }
static int enemy(int chassis, Vec3 pos, int ai) {
    int i = free_slot(); if (i < 0) return -1;
    mech_spawn(i, chassis, 1, pos, PI + (FR() - 0.5f)); mech_stock(&g_mech[i], NEXT() % 3);
    g_mech[i].ai = (uint8_t)ai; g_mech[i].goal = g_mech[i].pos;
    g_mech[i].skill = clampf(0.1f + M.diff * 0.06f + FR() * 0.12f, 0.1f, 0.92f);
    return i;
}
/* a force worth so many tons, heavier machines the harder the contract */
static void force(float tons, Vec3 c, float spread, int ai) {
    int cap = M.diff <= 2 ? CH_LANCER : M.diff <= 4 ? CH_WARDEN : M.diff <= 6 ? CH_COLOSSUS : CH_BEHEMOTH;
    for (int guard = 0; guard < 8 && tons > 12; guard++) {
        int ch = (int)(NEXT() % (cap + 1));
        if ((NEXT() & 7) < 2 && M.diff < 8) ch = CH_RHINO;
        while (ch > 0 && ch < NMECHCH && CHASSIS[ch].tons > tons + 12) ch--;
        float a = FR() * 6.283f, d = spread * (0.3f + 0.7f * FR());
        if (enemy(ch, v3(c.x + cosf(a) * d, 0, c.z + sinf(a) * d), ai) < 0) break;
        tons -= CHASSIS[ch].tons;
    }
}
static int find_struct(int type, int nth) { for (int i = 0; i < g_nst; i++) if (g_st[i].type == type && nth-- == 0) return i; return -1; }
static int count_alive(int type, int side) { int n = 0; for (int i = 0; i < g_nst; i++) n += g_st[i].type == type && g_st[i].alive && (side < 0 || g_st[i].side == side); return n; }
static int hostiles(int mechs_only) { int n = 0; for (int i = 4; i < MAXMECH; i++) n += g_mech[i].alive && g_mech[i].side == 1 && !(mechs_only && mech_vehicle(&g_mech[i])); return n; }
static void set_nav(int i) { M.navi = i; g_nav_on = i < M.nnav; if (g_nav_on) { g_nav = M.nav[i]; g_nav_name = NAVN[i]; } }

NOINL void mission_start(const Contract *c) {
    memset(&M, 0, sizeof M); memset(&g_result, 0, sizeof g_result);
    M.type = c->type; M.diff = c->diff; M.r = c->seed; M.hq = -1; M.boss = -1; g_mission_t = 0;
    world_gen(c->seed, c->biome); combat_reset();
    memset(g_mech, 0, sizeof g_mech);
    float tons = 14 + c->diff * 22;                      /* the enemy's weight in the field: a level 1 job is a light lance */
    Vec3 start = v3(0, 0, 0); float yaw0 = 0;
    switch (c->type) {
    case M_BOSS: {
        const BossDef *bd = &BOSS[c->boss & 3];
        M.nav[0] = v3((FR() - 0.5f) * 200, 0, 560); M.nnav = 1;
        world_town(world_site(M.nav[0].x, M.nav[0].z + 60, bd->site == 2 ? 125 : 100), bd->site, 1, c->seed + 1);
        M.boss = enemy(bd->chassis, v3(M.nav[0].x, 0, M.nav[0].z - 20), AI_GUARD);
        if (M.boss >= 0) {
            Mech *b = &g_mech[M.boss];
            b->boss = 1; b->scale = bd->scale; b->skill = clampf(0.5f + c->boss * 0.12f, 0, 0.95f);
            mech_stock(b, c->boss == 2 ? 2 : 0);
            for (int k = 0; k < NSEC; k++) { b->armor[k] *= bd->armour; b->inner[k] *= bd->armour; }
            b->sinks *= 1.6f;                                   /* it runs hot without cooking */
            float a = 0; for (int k = 0; k < NSEC; k++) a += b->armor[k] + b->inner[k]; M.boss_hp0 = a;
        }
        force(tons * bd->escort, M.nav[0], 70, AI_GUARD);
        M.art_cd = 8;
        break; }
    case M_STRIKE: {
        if (c->special == SP_AMBUSH) {                          /* on the road: they are close, and coming */
            M.nav[0] = v3((FR() - 0.5f) * 200, 0, 300); M.nnav = 1;
            force(tons * 0.8f, M.nav[0], 70, AI_HUNT);
            break;
        }
        M.nav[0] = v3((FR() - 0.5f) * 300, 0, 470); M.nav[1] = v3((FR() - 0.5f) * 500, 0, 930); M.nnav = 2;
        world_town(world_site(M.nav[0].x + 150, M.nav[0].z + 60, 95), 3, 3, c->seed + 1);
        world_town(world_site(M.nav[1].x - 120, M.nav[1].z + 80, 80), 0, 1, c->seed + 2);
        force(tons * 0.5f, M.nav[0], 90, AI_GUARD); force(tons * 0.5f, M.nav[1], 90, AI_GUARD);
        break; }
    case M_RAZE: {
        M.nav[0] = v3((FR() - 0.5f) * 300, 0, 640); M.nnav = 1;
        world_town(world_site(M.nav[0].x, M.nav[0].z, 125), 2, 1, c->seed + 1);
        world_town(world_site(M.nav[0].x - 330, M.nav[0].z - 200, 90), 3, 1, c->seed + 2);
        force(tons * 0.8f, v3(M.nav[0].x, 0, M.nav[0].z - 150), 110, AI_GUARD);
        M.need0 = count_alive(ST_HQ, 1) + count_alive(ST_HANGAR, 1) + count_alive(ST_DISH, 1);
        break; }
    case M_DEFEND: {
        world_town(world_site(0, 60, 125), 2, 0, c->seed + 1);
        world_town(world_site(300, -180, 100), 1, 3, c->seed + 2);
        M.hq = find_struct(ST_HQ, 0); if (M.hq >= 0) g_st[M.hq].hp *= 2.5f;
        start = v3(150, 0, 60); yaw0 = 1.57f;
        M.nav[0] = v3(0, 0, 60); M.nnav = 1; M.wave_t = 8;
        break; }
    case M_KILL: {
        M.nav[0] = v3((FR() - 0.5f) * 400, 0, 720); M.nnav = 1;
        world_town(world_site(M.nav[0].x, M.nav[0].z, 100), 0, 1, c->seed + 1);
        world_town(world_site(M.nav[0].x + 260, M.nav[0].z - 240, 120), 1, 3, c->seed + 2);
        int cap = M.diff <= 2 ? CH_VAGRANT : M.diff <= 4 ? CH_RAVAGER : CH_BEHEMOTH;
        M.boss = enemy(cap - (int)(NEXT() & 1), v3(M.nav[0].x + 20, 0, M.nav[0].z + 40), AI_GUARD);
        if (M.boss >= 0) { g_mech[M.boss].boss = 1; g_mech[M.boss].skill = clampf(0.55f + M.diff * 0.045f, 0, 0.95f); }
        if (c->special != SP_DUEL) force(tons * 0.55f, M.nav[0], 80, AI_GUARD);   /* a duel: the two of you alone */
        break; }
    case M_ESCORT: {
        M.route[0] = v3(0, 0, 60); M.route[1] = v3(150 * (FR() - 0.5f) * 2, 0, 520); M.route[2] = v3(160 * (FR() - 0.5f) * 2, 0, 1000); M.route[3] = v3(0, 0, 1420);
        world_town(world_site(M.route[3].x, M.route[3].z + 60, 95), 0, 0, c->seed + 1);
        world_town(world_site(M.route[1].x + 330, M.route[1].z, 100), 3, 3, c->seed + 2);
        for (int k = 0; k < 3; k++) {
            M.convoy[k] = 4 + k;
            mech_spawn(4 + k, CH_MULE, 0, v3(0, 0, 40.0f - k * 22.0f), 0);
            g_mech[4 + k].ai = AI_CONVOY; g_mech[4 + k].goal = M.route[1]; M.leg[k] = 1;
        }
        force(tons * 0.4f, v3(M.route[1].x + 240, 0, M.route[1].z + 60), 60, AI_GUARD);
        force(tons * 0.45f, v3(M.route[2].x - 250, 0, M.route[2].z + 40), 60, AI_GUARD);
        M.nav[0] = M.route[3]; M.nnav = 1;
        start = v3(30, 0, 30);
        break; }
    case M_RECON: {
        M.nav[0] = v3(-320 + FR() * 120, 0, 480); M.nav[1] = v3(300 - FR() * 120, 0, 880); M.nav[2] = v3((FR() - 0.5f) * 200, 0, 1280); M.nnav = 3;
        world_town(world_site(M.nav[0].x, M.nav[0].z + 70, 90), 3, 1, c->seed + 1);
        world_town(world_site(M.nav[1].x + 60, M.nav[1].z + 40, 90), 0, 1, c->seed + 2);
        world_town(world_site(M.nav[2].x, M.nav[2].z + 250, 120), 2, 1, c->seed + 3);      /* the base is looked at from well outside its guns */
        force(tons * 0.3f, M.nav[0], 70, AI_GUARD); force(tons * 0.3f, M.nav[1], 70, AI_GUARD); force(tons * 0.3f, v3(M.nav[2].x, 0, M.nav[2].z - 60), 70, AI_GUARD);
        break; }
    }
    /* the ground the mission crosses is kept clear of mountains: from the start to each nav point in turn */
    { Vec3 prev = start;
      if (c->type == M_ESCORT) for (int k = 0; k < 4; k++) { world_keep(k ? M.route[k - 1] : start, M.route[k], 130); }
      else if (c->type == M_DEFEND) world_keep(v3(0, 0, 60), v3(0, 0, 60), 560);
      else for (int k = 0; k < M.nnav; k++) { world_keep(prev, M.nav[k], 80); prev = M.nav[k]; }
      world_keep(start, start, 120); }
    /* the company's lance */
    Mat3 f = yaw_frame(yaw0);
    for (int k = 0; k < 4; k++) {
        int b = g_co.lance[k];
        if (b >= NBAY || !g_co.bay[b].used) continue;
        mech_spawn(k, g_co.bay[b].chassis, 0, at(start, &f, v3(k == 0 ? 0 : ((k & 1) ? 24.0f : -24.0f) * ((k + 1) / 2), 0, k == 0 ? 0 : -26)), yaw0);
        bay_to_mech(b, &g_mech[k]);
        if (k) g_mech[k].ai = AI_FOLLOW;
    }
    set_nav(0);
    static const char *const GO[M_NTYPE] = { "DESTROY ALL HOSTILE MECHS", "DESTROY THE BASE", "DEFEND THE COMMAND POST", "KILL THE COMMANDER", "PROTECT THE CONVOY", "SCAN EACH NAV POINT", "" };
    hud_msg(c->type == M_BOSS ? "DESTROY THE WARLORD" : c->special == SP_DUEL ? "THE DUEL" : c->special == SP_AMBUSH ? "HOSTILES CLOSING" : GO[c->type], 5.0f);
}
static void finish(int won) {
    Result *r = &g_result;
    r->won = (uint8_t)won;
    for (int i = 4; i < MAXMECH; i++) {
        Mech *m = &g_mech[i];
        if (m->side != 1 || m->alive || m->dying <= 0) continue;
        r->kills++;
        if (!won || mech_vehicle(m) || r->nsalv >= NSALV) continue;
        const ChassisDef *c = &CHASSIS[m->chassis];
        int k = r->nsalv++;
        r->salv[k].chassis = m->chassis; r->salv[k].taken = 0; r->salv[k].dam = 0;
        for (int s = 0; s < NSEC; s++) { r->salv[k].armor[s] = (uint8_t)clampf(m->armor[s], 0, c->armor[s]); r->salv[k].inner[s] = (uint8_t)clampf(ceilf(m->inner[s]), 0, c->inner[s]); }   /* (a boss's extra plate does not come with it) */
        for (int w = 0; w < MAXWP; w++) {
            int ok = w < m->nwp && m->wp[w].group && mech_has(m, m->wp[w].sec);
            r->salv[k].wp[w] = ok ? m->wp[w].type : WP_NONE;
            if (ok && m->inner[m->wp[w].sec] < c->inner[m->wp[w].sec]) r->salv[k].dam |= (uint8_t)(1 << w);
        }
    }
    for (int k = 1; k < 4; k++) if (g_co.lance[k] < NBAY && g_co.bay[g_co.lance[k]].used && !g_mech[k].alive) r->lost_mechs++;
    r->bonus_done = won && !M.bonus_fail;
    r->pay = won ? g_contract.pay : g_contract.pay / 10;
    r->bonus = r->bonus_done ? g_contract.pay / 5 : 0;
}
void mission_abort(void) { finish(0); }
NOINL int mission_update(float dt) {
    g_mission_t += dt;
    if (M.complete) { M.end_t += dt; if (M.end_t > 4.5f) { finish(M.complete == 1); return M.complete; } return 0; }
    if (!PLAYER->alive) { M.complete = 2; hud_msg("MECH DESTROYED", 4); sfx(SX_LOSE, 1.0f); return 0; }
    for (int k = 1; k < 4; k++) if (g_co.lance[k] < NBAY && g_co.bay[g_co.lance[k]].used && !g_mech[k].alive && M.type != M_ESCORT && M.type != M_KILL && M.type != M_BOSS) M.bonus_fail = 1;
#ifdef MOTE_HOST
    { static float t; t += dt; if (getenv("IRON_MLOG") && t > 15) { t = 0;
        fprintf(stderr, "t %.0f wave %d next %.0f hostiles %d:", g_mission_t, M.wave, M.wave_t, hostiles(0));
        for (int i = 4; i < MAXMECH; i++) if (g_mech[i].alive && g_mech[i].side == 1) fprintf(stderr, " [%d %s %.0f,%.0f spd %.1f tgt %d]", i, CHASSIS[g_mech[i].chassis].name, g_mech[i].pos.x, g_mech[i].pos.z, g_mech[i].speed, g_mech[i].target);
        fprintf(stderr, "  player %.0f,%.0f\n", PLAYER->pos.x, PLAYER->pos.z); } }
#endif
    int won = 0;
    switch (M.type) {
    case M_STRIKE:
        if (M.navi == 0) { int near = 0; for (int i = 4; i < MAXMECH; i++) if (g_mech[i].alive && g_mech[i].side == 1 && v3_len(v3_sub(g_mech[i].pos, M.nav[0])) < 260) near++; if (!near) set_nav(1); }
        won = hostiles(1) == 0; break;
    case M_RAZE: {
        int left = count_alive(ST_HQ, 1) + count_alive(ST_HANGAR, 1) + count_alive(ST_DISH, 1);
        if (left != M.stage && left > 0 && M.stage) hud_msg(left == 1 ? "ONE TARGET LEFT" : "TARGET DESTROYED", 2.5f);
        M.stage = (uint8_t)left;
        if (count_alive(ST_SILO, 1)) M.bonus_fail = 1; else M.bonus_fail = 0;
        won = left == 0; break; }
    case M_DEFEND: {
        if (M.hq >= 0 && !g_st[M.hq].alive) { M.complete = 2; hud_msg("COMMAND POST LOST", 4); sfx(SX_LOSE, 1.0f); return 0; }
        if (count_alive(ST_HANGAR, 0) < 2) M.bonus_fail = 1;
        M.wave_t -= dt;
        if (M.wave < 3 && (M.wave_t <= 0 || (M.wave > 0 && hostiles(0) == 0 && M.wave_t > 6))) {
            if (M.wave_t > 0) { M.wave_t = 6; break; }
            float a = FR() * 6.283f; Vec3 c = v3(cosf(a) * 560, 0, 60 + sinf(a) * 560);
            int before[MAXMECH]; for (int i = 0; i < MAXMECH; i++) before[i] = g_mech[i].alive;
            force((34 + M.diff * 26) * (0.42f + 0.1f * M.wave), c, 60, AI_RAID);
            for (int i = 4; i < MAXMECH; i++) if (g_mech[i].alive && !before[i]) { g_mech[i].raid = (int8_t)M.hq; g_mech[i].goal = v3(0, 0, 60); }
            M.wave++; M.wave_t = 75;
            hud_msg(M.wave == 1 ? "HOSTILES INBOUND" : M.wave == 2 ? "SECOND WAVE INBOUND" : "LAST WAVE INBOUND", 3.5f);
            M.nav[0] = v3(cosf(a) * 300, 0, 60 + sinf(a) * 300); g_nav = M.nav[0]; g_nav_name = "WAVE";
        }
        won = M.wave >= 3 && hostiles(0) == 0; break; }
    case M_BOSS: {
        if (M.boss < 0 || !g_mech[M.boss].alive) { won = 1; break; }
        Mech *b = &g_mech[M.boss];
        if (hostiles(0) > 1) M.bonus_fail = 1; else M.bonus_fail = 0;      /* the bonus: none of its escort left standing */
        if (v3_len(v3_sub(b->pos, PLAYER->pos)) < 380 && b->ai == AI_GUARD) b->ai = AI_HUNT;   /* once you are close, it comes for you */
        if (g_contract.boss == 2) {                                       /* Stormcaller: shellfire, marked on the ground before it lands */
            if (!M.art_on) { M.art_cd -= dt; if (M.art_cd <= 0 && v3_len(v3_sub(b->pos, PLAYER->pos)) < 650) {
                M.art_on = 1; M.art_t = 3.0f; M.art = v3_add(PLAYER->pos, v3(srnd() * 6 + sinf(PLAYER->yaw) * PLAYER->speed * 2.5f, 0, srnd() * 6 + cosf(PLAYER->yaw) * PLAYER->speed * 2.5f));
                hud_msg("INCOMING SHELLFIRE", 2.0f); sfx(SX_WARN, 0.9f); } }
            else if ((M.art_t -= dt) <= 0) {
                M.art_on = 0; M.art_cd = 9 + FR() * 4;
                for (int k = 0; k < 5; k++) { Vec3 p = v3_add(M.art, v3(srnd() * 9, 0, srnd() * 9)); p.y = world_h(p.x, p.z) + 1; fx_boom(p, 3.5f);
                    for (int i = 0; i < 4; i++) if (g_mech[i].alive && v3_len(v3_sub(g_mech[i].pos, p)) < 11) mech_hit(&g_mech[i], v3_add(g_mech[i].pos, v3(0, 2, 0)), 5.0f, M.boss); }
                sfx(SX_BIGBOOM, 1.0f);
            }
        }
        if (g_contract.boss == 3 && M.boss_hp0 > 0) {                     /* the Titan: it calls for help as it weakens */
            float a = 0; for (int k = 0; k < NSEC; k++) a += fmaxf(0, b->armor[k]) + fmaxf(0, b->inner[k]);
            if ((M.phase == 0 && a < M.boss_hp0 * 0.66f) || (M.phase == 1 && a < M.boss_hp0 * 0.33f)) {
                M.phase++; force(70 + M.diff * 6, v3(b->pos.x + srnd() * 120, 0, b->pos.z + 160), 40, AI_HUNT);
                hud_msg("REINFORCEMENTS INBOUND", 3.0f);
            }
        }
        break; }
    case M_KILL:
        if (g_mission_t > 240) M.bonus_fail = 1;
        won = M.boss < 0 || !g_mech[M.boss].alive; break;
    case M_ESCORT: {
        int alive = 0, home = 0;
        for (int k = 0; k < 3; k++) {
            Mech *m = &g_mech[M.convoy[k]];
            if (!m->alive) continue;
            alive++;
            if (v3_len(v3_sub(m->pos, m->goal)) < 30 + k * 16) { if (M.leg[k] < 3) m->goal = M.route[++M.leg[k]]; else { home++; m->ai = AI_HOLD; } }
            else if (M.leg[k] == 3 && m->ai == AI_HOLD) home++;
        }
        if (alive < 3) M.bonus_fail = 1;
        if (alive == 0) { M.complete = 2; hud_msg("CONVOY LOST", 4); sfx(SX_LOSE, 1.0f); return 0; }
        if (alive != M.stage && M.stage && alive < M.stage) hud_msg("HAULER LOST", 2.5f);
        M.stage = (uint8_t)alive;
        won = home == alive; break; }
    case M_RECON: {
        if (g_mission_t > 330) M.bonus_fail = 1;
        if (M.navi < M.nnav) {
            if (v3_len(v3_sub(v3(PLAYER->pos.x, 0, PLAYER->pos.z), M.nav[M.navi])) < 55) {
                { int was = (int)M.hold; M.hold += dt; if ((int)M.hold != was) sfx(SX_SCAN, 0.8f); }
                if (M.hold > 4) { M.hold = 0; set_nav(M.navi + 1); hud_msg(M.navi < M.nnav ? "SCAN COMPLETE. NEXT NAV" : "ALL SCANS COMPLETE", 3); sfx(SX_OK, 1.0f); }
            } else M.hold = 0;
        }
        won = M.navi >= M.nnav; break; }
    }
    if (won) { M.complete = 1; g_nav_on = 0; hud_msg("MISSION COMPLETE", 4.5f); sfx(SX_WIN, 1.0f); }
    return 0;
}
/* shellfire on its way: a ring on the ground where it will land, flashing faster as it comes */
void mission_draw(void) {
    if (!M.art_on) return;
    if (((int)(M.art_t * (M.art_t < 1 ? 12 : 5))) & 1) return;
    float r = 12; Vec3 prev = v3(0, 0, 0);
    for (int k = 0; k <= 12; k++) {
        float a = k * 0.5236f; Vec3 p = v3(M.art.x + cosf(a) * r, 0, M.art.z + sinf(a) * r); p.y = world_h(p.x, p.z) + 0.6f;
        if (k) fx_beam(prev, p, 0.35f, RGB(255, 60, 40), 1);
        prev = p;
    }
}
static void side_bar(uint16_t *fb, int x, int y, int w, float f, uint16_t c) { g_api->draw_rect(fb, x, y, w, 4, RGB(8, 16, 18), 1, 0, 128); g_api->draw_rect(fb, x + 1, y + 1, (int)((w - 2) * clampf(f, 0, 1) + 0.5f), 2, c, 1, 0, 128); }
NOINL void mission_hud(uint16_t *fb) {
    extern int hud_talking(void); const uint16_t cy = RGB(120, 224, 255); int y = 21;
    if (M.type == M_BOSS && M.boss >= 0 && g_mech[M.boss].alive && M.boss_hp0 > 0) {     /* the boss's name and what it has left */
        Mech *b = &g_mech[M.boss]; float a = 0; for (int k = 0; k < NSEC; k++) a += fmaxf(0, b->armor[k]) + fmaxf(0, b->inner[k]);
        g_hud_y = hud_board(fb, g_hud_y, BOSS[g_contract.boss & 3].name, RGB(236, 170, 255)); side_bar(fb, 40, g_hud_y - 1, 48, a / M.boss_hp0, RGB(214, 90, 255)); g_hud_y += 5;
    }
    if (M.type == M_RECON && M.hold > 0) { hud_board(fb, 40, "SCANNING", cy); side_bar(fb, 44, 48, 40, M.hold / 4, cy); }
    if (hud_talking()) return;
    if (M.type == M_DEFEND && M.hq >= 0) { hud_ink(fb, 18, y, cy, "POST", 1); side_bar(fb, 18, y + 7, 22, g_st[M.hq].hp / (260 * 2.5f * 1.6f), cy); }
    char b[4] = { (char)('0' + M.stage), 0 }; if (M.type == M_ESCORT) { hud_ink(fb, 18, y, cy, "HAULERS", 1); hud_ink(fb, 18, y + 7, 0xFFFF, b, 1); } if (M.type == M_RAZE && M.stage) { hud_ink(fb, 18, y, cy, "TARGETS", 1); hud_ink(fb, 18, y + 7, 0xFFFF, b, 1); }
}
/* the words for the contract screen: what, where, what stands against you */
void mission_brief(const Contract *c, char L[5][26]) {
    static const char *const WHAT[M_NTYPE] = { "HUNT DOWN THE", "LEVEL THE COMMAND POST", "HOLD OUR COMMAND POST", "ONE TARGET: THE ENEMY", "BRING OUR HAULERS HOME", "SCAN THREE SITES,", "BRING DOWN THE" };
    static const char *const WHAT2[M_NTYPE] = { "ENEMY LANCES", "HANGARS AND DISH", "AGAINST THREE WAVES", "COMMANDER", "THROUGH TWO AMBUSHES", "THEN GET OUT", "LOCAL WARLORD" };
    static const char *const BONUS[M_NTYPE] = { "BONUS: LOSE NO MECH", "BONUS: FUEL TANKS TOO", "BONUS: KEEP BOTH HANGARS", "BONUS: UNDER 4 MINUTES", "BONUS: ALL THREE ARRIVE", "BONUS: UNDER 5:30", "BONUS: ITS ESCORT TOO" };
    strcpy(L[0], WHAT[c->type]); strcpy(L[1], WHAT2[c->type]); strcpy(L[2], BONUS[c->type]);
    int t = 14 + c->diff * 22; char *p = L[3];
    strcpy(p, "ENEMY "); p += strlen(p);
    if (t >= 100) *p++ = (char)('0' + t / 100); *p++ = (char)('0' + t / 10 % 10); *p++ = (char)('0' + t % 10); strcpy(p, " TONS");
    L[4][0] = 0;
}
