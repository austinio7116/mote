/*
 * Grand Thumb Auto VI — the story. Seven missions, one after another (see
 * STORY.md): each starts with a call or with someone waiting at a marker, plays
 * a short scene, then runs a list of objectives; it ends on the front page of
 * The Thumb Times. The last one ends the story; the state stays open after.
 *
 * While a scene or a front page is up the world waits (like the phone).
 */
#include "play.h"
#include <stdio.h>
#include <stdlib.h>
#include "cash.sfx.h"
#include "win.sfx.h"

static float d2(float ax, float az, float bx, float bz) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz); }
static float you_x(void) { return g_onfoot ? g_fx : g_car[g_pc].x; }
static float you_z(void) { return g_onfoot ? g_fz : g_car[g_pc].z; }
static float you_speed(void) { return g_onfoot ? 0 : fabsf(g_car[g_pc].speed); }

/* ---- who speaks */
enum { SP_DEX, SP_ROXY, SP_PAM, SP_LENNY, SP_WES, SP_MANGO, SP_LIL, SP_COOTER, SP_GATOR, SP_N };
static const char *const SP_NAME[SP_N] = { "DEX", "ROXY", "OFFICER PAM", "LENNY", "WES", "BIG MANGO", "LIL THUMB", "UNCLE COOTER", "THE GATOR" };
static const uint16_t SP_COL[SP_N] = { MOTE_RGB565(90, 220, 240), MOTE_RGB565(255, 140, 200), MOTE_RGB565(140, 170, 255), MOTE_RGB565(255, 200, 90),
    MOTE_RGB565(200, 220, 140), MOTE_RGB565(255, 170, 60), MOTE_RGB565(120, 230, 255), MOTE_RGB565(230, 230, 230), MOTE_RGB565(120, 220, 110) };
static const int SP_LOOK[SP_N] = { -1, -1, 19, 14, 15, 16, 17, 18, 20 };
typedef struct { uint8_t who; const char *text; } Line;

/* ---- the script ------------------------------------------------------------ */
static const Line M1_CALL[] = {
    { SP_PAM, "ROXY. IT'S PAM. YOUR PAROLE OFFICER." },
    { SP_PAM, "CHECK-IN IS IN TWO MINUTES. AT THE STATION." },
    { SP_ROXY, "TWO MINUTES? IT'S A WHOLE STATE AWAY." },
    { SP_PAM, "THEN I'D DRIVE FAST. LEGALLY. AS FAR AS I KNOW." },
};
static const Line M1_END[] = {
    { SP_PAM, "YOU'RE EARLY." },
    { SP_ROXY, "IS THAT... ALLOWED?" },
    { SP_PAM, "NOBODY'S EVER BEEN EARLY. I'M WRITING IT DOWN AS SUSPICIOUS." },
    { SP_DEX, "SHE'S A CHANGED WOMAN." },
    { SP_PAM, "SHE'S IN A STOLEN CONVERTIBLE." },
    { SP_DEX, "...IT'S A RENTAL." },
    { SP_PAM, "SEE YOU NEXT WEEK. DON'T BE EARLY AGAIN. IT'S UNSETTLING." },
};
static const Line M2_CALL[] = {
    { SP_LENNY, "MY FAVOURITE COUPLE. LENNY HERE. GOT AN EASY ONE." },
    { SP_LENNY, "CORNER STORE IN PORT THUMB. IN, OUT, NOBODY GETS HURT." },
    { SP_LENNY, "EVERYBODY GETS A SLUSHIE." },
    { SP_ROXY, "I'M ON PAROLE, LENNY." },
    { SP_LENNY, "SO WEAR A HAT." },
};
static const Line M2_STORE[] = {
    { SP_ROXY, "WHY IS THERE A MAN IN AN ALLIGATOR SUIT ROBBING IT?" },
    { SP_GATOR, "THIS IS MY STICKUP! GET YOUR OWN STORE!" },
    { SP_DEX, "IT IS OUR STORE. LENNY SAID." },
    { SP_GATOR, "THE SWAMP PROVIDES! SEE YOU NEVER!" },
    { SP_ROXY, "HE'S GETTING AWAY IN A BEACH BUGGY. WITH OUR MONEY." },
};
static const Line M2_END[] = {
    { SP_LENNY, "YOU ROBBED THE ROBBER?" },
    { SP_LENNY, "THAT'S... ACTUALLY VERY EFFICIENT. TWO FOR ONE." },
    { SP_DEX, "WE DIDN'T GET SLUSHIES." },
    { SP_LENNY, "NOBODY EVER REALLY GETS THE SLUSHIE, KID." },
};
static const Line M3_MEET[] = {
    { SP_WES, "COUSIN. GET INSIDE. ACTUALLY STAY OUTSIDE. THE TRAILER'S BUGGED." },
    { SP_WES, "THE PELICANS, DEX. THEY DON'T BLINK. WHY WOULD A BIRD NOT BLINK?" },
    { SP_DEX, "BECAUSE THEY'RE BIRDS?" },
    { SP_WES, "THAT'S EXACTLY WHAT THEY WANT YOU TO THINK." },
    { SP_WES, "THREE NESTS ON THE KEYS. GO THERE. POST IT ON THUMBTOK. WAKE PEOPLE UP." },
    { SP_ROXY, "HE'S WEARING A HAT MADE OF FOIL." },
    { SP_WES, "AND THEY CAN'T READ MY THOUGHTS. CAN THEY READ YOURS? THINK ABOUT IT." },
};
static const Line M3_UNIT[] = {
    { SP_WES, "THREE HUNDRED LIKES! THE TRUTH IS OUT!" },
    { SP_WES, "OH NO. THEY SENT THE PELICAN UNIT." },
    { SP_ROXY, "THOSE ARE JUST COPS, WES." },
    { SP_WES, "THAT'S WHAT A PELICAN UNIT WOULD LOOK LIKE." },
};
static const Line M3_END[] = {
    { SP_WES, "THEY SENT COPS. FOR BIRDS. I HAVE NEVER BEEN MORE RIGHT." },
    { SP_WES, "TAKE THIS VEST. AND THE SHOTGUN. IT'S FOR SEAGULLS. LONG STORY." },
};
static const Line M4_MEET[] = {
    { SP_MANGO, "YOU TWO. YOU'RE THE ONES FROM THE PELICAN THING. VERY VIRAL." },
    { SP_MANGO, "MY BOY LIL THUMB NEEDS A MUSIC VIDEO. REAL. GRITTY." },
    { SP_LIL, "I WANT SIRENS. I WANT HELICOPTERS. I WANT MY MOM TO BE SCARED." },
    { SP_MANGO, "WE DON'T HAVE A BUDGET FOR HELICOPTERS. WE HAVE YOU." },
    { SP_DEX, "SO... YOU WANT A POLICE CHASE." },
    { SP_LIL, "THREE STARS MINIMUM. AND POST IT. FOUR MILLION VIEWS BY FRIDAY." },
};
static const Line M4_END[] = {
    { SP_LIL, "BRO. BRO. THE COMMENTS." },
    { SP_MANGO, "IT'S PERFECT. THE POLICE ARE IN THE COMMENTS ASKING FOR ROYALTIES." },
    { SP_LIL, "MY MOM WAS SO SCARED." },
    { SP_MANGO, "HERE. FOR YOUR TROUBLE. AND YOUR CRIMINAL RECORD." },
};
static const Line M5_MEET[] = {
    { SP_COOTER, "WELL, IF IT AIN'T THE INTERNET COUPLE. COME ABOARD. MIND THE CRAB." },
    { SP_COOTER, "I'M IN IMPORT-EXPORT. MOSTLY IMPORT. SOME EXPORT. A LITTLE SPORT." },
    { SP_COOTER, "GOT CARGO NEEDS DROPPIN' OVER THE KEYS. FIVE DROPS. LOW AND SLOW." },
    { SP_DEX, "WE DON'T HAVE A PLANE." },
    { SP_COOTER, "THE AIRPORT HAS LOTS. NOBODY COUNTS 'EM. I'VE CHECKED." },
};
static const Line M5_END[] = {
    { SP_ROXY, "COOTER. THE CARGO. IT WAS... SUNSCREEN." },
    { SP_COOTER, "SPF 100, DARLIN'." },
    { SP_COOTER, "YOU KNOW WHAT THAT GOES FOR DOWN HERE IN AUGUST?" },
    { SP_DEX, "...A LOT?" },
    { SP_COOTER, "MORE THAN YOUR PLANE. WHICH IS ALSO STOLEN. NICE DOIN' BUSINESS." },
};
static const Line M6_CALL[] = {
    { SP_WES, "COUSIN. THUMB TOWING TOOK YOUR CAR. THE PINK ONE." },
    { SP_DEX, "THEY CAN'T DO THAT." },
    { SP_WES, "THEY TOW EVERYTHING. THEY TOWED A BOAT. FROM THE WATER." },
    { SP_WES, "BUT I KNOW A GUY. THE GUY IS THE ARMY. THEY LEFT A TANK IN THE SWAMP." },
    { SP_ROXY, "WHY WOULD THE ARMY LEAVE A TANK IN THE SWAMP?" },
    { SP_WES, "WHY WOULD A PELICAN NOT BLINK, ROXY?" },
};
static const Line M6_END[] = {
    { SP_WES, "I SAW IT ON THE NEWS. ALL OF IT. EVERY CHANNEL." },
    { SP_WES, "THE TOWN'S THROWING YOU A PARADE. NOBODY LIKED THUMB TOWING." },
    { SP_DEX, "WE STILL DON'T HAVE THE CAR." },
    { SP_WES, "YOU HAVE A TANK." },
};
static const Line M7_MEET[] = {
    { SP_LENNY, "BIG MANGO AND ME, WE GOT ONE MORE. THE BIG ONE." },
    { SP_MANGO, "THUMB NATIONAL BANK. THE VAULT'S FULL. HURRICANE SEASON PAYROLL." },
    { SP_LENNY, "ONE GOES IN, ONE KEEPS THE CAR RUNNING. CLASSIC." },
    { SP_ROXY, "AND THEN?" },
    { SP_MANGO, "THEN THE AIRPORT. THEN EAST. THEN NOBODY EVER SEES YOU AGAIN." },
    { SP_DEX, "WE'D HAVE TO DELETE THUMBTOK." },
    { SP_LENNY, "...YEAH. I DIDN'T THINK THAT ONE THROUGH." },
};
static const Line M7_VAULT[] = {
    { SP_ROXY, "ALARM! WHY IS THERE ALWAYS AN ALARM?" },
    { SP_DEX, "BECAUSE IT'S A BANK, BABE." },
};

typedef struct {
    const char *title, *headline;
    int giver;                      /* SP_*: who you meet at the marker (or who calls) */
    int call;                       /* 1: it starts with a phone call, no marker */
    float gx, gz;                   /* where they're waiting (tiles) */
    const char *unlock_text;        /* their text when it's ready */
    int reward;
} Mission;
static const Mission M[] = {
    { "ON PAROLE", "THUMB WOMAN EARLY FOR PAROLE MEETING; OFFICERS ORDER INVESTIGATION", SP_PAM, 1, 0, 0, "", 250 },
    { "FREE SLUSHIE", "MAN IN ALLIGATOR SUIT ROBBED WHILE ROBBING STORE. \"THE SWAMP PROVIDES,\" HE SAYS", SP_LENNY, 1, 0, 0, "", 0 },
    { "BIRDS AREN'T REAL", "KEYS MAN'S BIRD THEORY GOES VIRAL. PELICANS \"DEEPLY HURT\"", SP_WES, 0, 262, 200,
      "COUSIN. COME TO KEY LARGO. BRING YOUR PHONE. DON'T TELL THE BIRDS.", 1000 },
    { "MUSIC VIDEO", "RAPPER'S VIDEO SHOT DURING REAL POLICE CHASE; DEPARTMENT DEMANDS ROYALTIES", SP_MANGO, 0, 269, 41,
      "BIG MANGO WANTS A WORD. CLUB NEON. COME AS YOU ARE. -MANGO RECORDS", 3000 },
    { "SPF 100", "MYSTERY PLANE BOMBS KEYS WITH SUNSCREEN. DERMATOLOGISTS \"THRILLED\"", SP_COOTER, 0, 128, 318,
      "THIS IS UNCLE COOTER. GOT WORK. COME ON DOWN TO MILE THUMB. BRING NOTHING.", 4000 },
    { "TOWED", "TOWING COMPANY FLATTENED BY TANK; TOWN HOLDS PARADE", SP_WES, 1, 0, 0, "", 2500 },
    { "ONE LAST JOB", "COUPLE ROBS BANK, ESCAPES IN SMALL PLANE WHILE LIVESTREAMING. \"FOLLOW FOR PART 2\"", SP_LENNY, 0, 262, 74,
      "ONE MORE. THE BIG ONE. COME SEE ME AND MANGO DOWNTOWN. -L", 50000 },
};
#define NMISSION (int)(sizeof M / sizeof M[0])

/* ---- state ------------------------------------------------------------------ */
enum { MS_IDLE, MS_SCENE, MS_RUN, MS_PAPER, MS_END };
static int s_mi;                    /* the mission on now, or next (NMISSION: the story's done) */
static int s_ms, s_step, s_after;   /* s_after: what the scene leads into (step) */
static float s_wait = 20;           /* until the next one's offered */
static int s_offered;               /* its text has been sent */
static float s_t, s_timer, s_fail_t;
static const char *s_obj, *s_fail_why;
static char s_objbuf[48];
static float s_ox, s_oz;            /* the objective's marker (world), or s_ox < 0 */
static int s_npc[2] = { -1, -1 };
static int s_car = -1;              /* a mission car (the gator's buggy) */
static int s_trucks[5], s_ntrucks;
static int s_count, s_total;
static int s_cops[4];
static float s_px[5], s_pz[5], s_py[5];  /* points: nests, drop rings, tow yard */
static int s_posted;                /* a clip was posted this frame */
static int s_post_hype;
static float s_ram_cd;
static int s_end_page;              /* the ending's pages */

/* the scene playing */
static const Line *s_lines; static int s_nlines, s_li; static float s_lt;
static int s_call;                  /* a phone call (no camera move) */

int missions_story(void) { return s_mi; }
void missions_set_story(int n) { s_mi = n < 0 ? 0 : n > NMISSION ? NMISSION : n; s_ms = s_mi >= NMISSION ? MS_END : MS_IDLE; s_wait = 15; s_offered = 0; }
int missions_active(void) { return s_ms == MS_SCENE || s_ms == MS_RUN || s_ms == MS_PAPER; }
int missions_paused(void) { return s_ms == MS_SCENE || s_ms == MS_PAPER; }

/* ---- places ------------------------------------------------------------------ */
static void walk_near(float tx, float tz, float *x, float *z) {
    for (int r = 0; r < 40; r++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dz) != r) continue;
                int t = tile_at((int)tx + dx, (int)tz + dz);
                if (ped_walkable(t) && t != T_GRASS) { *x = ((int)tx + dx + 0.5f) * TILE; *z = ((int)tz + dz + 0.5f) * TILE; return; }
            }
    *x = tx * TILE; *z = tz * TILE;
}
static void tile_near(int want, float tx, float tz, float *x, float *z) {
    for (int r = 0; r < 40; r++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dz) != r) continue;
                if (tile_at((int)tx + dx, (int)tz + dz) == want) { *x = ((int)tx + dx + 0.5f) * TILE; *z = ((int)tz + dz + 0.5f) * TILE; return; }
            }
    walk_near(tx, tz, x, z);
}
static void building_front(int type, float tx, float tz, float *x, float *z) {
    int best = -1; float bd = 1e18f;
    for (int i = 0; i < g_nbld; i++) {
        if (g_bld[i].type != type) continue;
        float d = d2(g_bld[i].tx, g_bld[i].tz, tx, tz);
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) world_bld_front(best, x, z); else walk_near(tx, tz, x, z);
}
static int free_car(void) {
    for (int i = NCAR - 5; i >= 1; i--) if (!g_car[i].alive) return i;
    for (int i = NCAR - 5; i >= 1; i--) if (g_car[i].driver == DRV_NONE && !g_car[i].keep && i != g_pc) return i;
    return -1;
}

/* ---- scenes, objectives, the ends ---------------------------------------------- */
static float s_nx, s_nz;           /* where the one you're talking to stands */
static void npc(int k, int who, float x, float z) {
    if (k == 0) { s_nx = x; s_nz = z; }
    if (s_npc[k] >= 0) peds_remove(s_npc[k]);
    s_npc[k] = peds_spawn_role(R_NPC, x, z);
    if (s_npc[k] >= 0) {
        peds_set_look(s_npc[k], SP_LOOK[who]);
        peds_place(s_npc[k], x, z, atan2f(you_x() - x, you_z() - z));     /* facing you */
    }
}
static void clear_npcs(void) { for (int k = 0; k < 2; k++) { if (s_npc[k] >= 0) peds_remove(s_npc[k]); s_npc[k] = -1; } }
static void scene(const Line *l, int n, int call, int after) {
    /* whoever you're talking to steps up close, so the two of you fit in the shot */
    if (!call && s_npc[0] >= 0) {
        float ax = you_x(), az = you_z(), dx = s_nx - ax, dz = s_nz - az, d = sqrtf(dx * dx + dz * dz);
        if (d > 3.2f) {
            float nx = ax + dx / d * 2.6f, nz = az + dz / d * 2.6f;
            if (!tile_is_plot(tile_world(nx, nz))) {
                s_nx = nx; s_nz = nz;
                peds_place(s_npc[0], nx, nz, atan2f(ax - nx, az - nz));
                if (s_npc[1] >= 0) peds_place(s_npc[1], nx + dz / d * 1.6f, nz - dx / d * 1.6f, atan2f(ax - nx, az - nz));
            }
        }
    }
    s_lines = l; s_nlines = n; s_li = 0; s_lt = 0; s_call = call;
    s_ms = MS_SCENE; s_after = after;
}
static void objective(const char *text, float x, float z) { s_obj = text; s_ox = x; s_oz = z; }
static void step(int n) { s_step = n; s_t = 0; }
static void fail(const char *why) {
    if (s_ms != MS_RUN && s_ms != MS_SCENE) return;
    s_fail_why = why; s_fail_t = 3.5f;
    s_ms = MS_IDLE; s_wait = M[s_mi].call ? 18 : 4; s_offered = 1;   /* the marker's still there; a call comes again */
    clear_npcs();
    if (s_car >= 0 && g_car[s_car].alive && s_car != g_pc) { g_car[s_car].look = 0; g_car[s_car].keep = 0; }
    s_car = -1;
    for (int i = 0; i < s_ntrucks; i++) if (g_car[s_trucks[i]].alive && !g_car[s_trucks[i]].wreck) g_car[s_trucks[i]].keep = 0;
    s_ntrucks = 0;
    peds_clear_role(R_THUG);
    s_obj = 0; s_timer = 0;
}
void missions_on_fail(const char *why) { fail(why); }
static void pass(void) {
    clear_npcs();
    s_obj = 0; s_timer = 0; s_ox = -1;
    g_cash += M[s_mi].reward;
    s_ms = MS_PAPER;
    play_sfx(&win_sfx, 0.7f);
    save_game();
}
void missions_on_post(int hype) { s_posted = 1; s_post_hype = hype; }

static int at(float x, float z, float r) { return d2(you_x(), you_z(), x, z) < r * r; }
static int stopped_at(float x, float z, float r) { return at(x, z, r) && you_speed() < 3.0f; }
static int lost_the_cops(void) { return g_wanted == 0; }

/* each mission's objectives, frame by frame */
static void run(float dt) {
    s_t += dt;
#ifdef MOTE_HOST
    { static int dbg = -1, fr; if (dbg < 0) dbg = getenv("GT6_MDBG") != 0;
      if (dbg && ++fr % 30 == 0) fprintf(stderr, "mission %d step %d obj '%s' target (%.1f %.1f) you (%.1f %.1f) dist %.1f speed %.1f\n", s_mi, s_step, s_obj ? s_obj : "",
          s_ox / TILE, s_oz / TILE, you_x() / TILE, you_z() / TILE, s_ox >= 0 ? sqrtf(d2(s_ox, s_oz, you_x(), you_z())) : -1.0f, you_speed()); }
#endif
    if (s_timer > 0) { s_timer -= dt; if (s_timer <= 0) { fail(s_mi == 0 ? "ROXY MISSED HER CHECK-IN" : "OUT OF TIME"); return; } }
    switch (s_mi) {
    case 0: {   /* ON PAROLE */
        float x, z; building_front(T_POLICE, 262, 80, &x, &z);
        if (s_step == 0) { objective(g_me == 1 ? "GET TO THE POLICE STATION" : "TAKE ROXY TO THE POLICE STATION", x, z); s_timer = 120; step(1); }
        if (s_step == 1 && stopped_at(x, z, 9)) {
            if (g_me == 0 && !couple_together()) { objective("YOU NEED ROXY WITH YOU", x, z); break; }
            s_timer = 0; npc(0, SP_PAM, x + 2, z + 1); scene(M1_END, 7, 0, 99);
        }
        break; }
    case 1: {   /* FREE SLUSHIE */
        float x, z; building_front(T_STORE, 240, 100, &x, &z);
        if (s_step == 0) { objective("GO TO THE CORNER STORE", x, z); step(1); }
        if (s_step == 1 && at(x, z, 14)) {
            npc(0, SP_GATOR, x + 1, z);
            scene(M2_STORE, 5, 0, 2);
        }
        if (s_step == 2) {
            /* he legs it to a buggy on the street and drives off */
            clear_npcs();
            int k = free_car();
            float rx = x, rz = z;
            find_road((int)(x / TILE), (int)(z / TILE), &rx, &rz);
            if (k >= 0) {
                car_spawn(k, CM_DUNE, rx, rz, vehicles_road_heading(rx, rz), DRV_AI);
                g_car[k].look = 20 + 1; g_car[k].keep = 1; g_car[k].hp = 5; g_car[k].paint = MOTE_RGB565(80, 160, 70);
                s_car = k;
            }
            objective("WRECK THE GATOR'S BUGGY", -1, 0);
            step(3);
        }
        if (s_step == 3) {
            if (s_car < 0 || !g_car[s_car].alive) { fail("THE GATOR GOT AWAY"); break; }
            Car *c = &g_car[s_car];
            /* ram him: a hard knock does damage */
            if (s_ram_cd > 0) s_ram_cd -= dt;
            if (!g_onfoot && s_ram_cd <= 0 && d2(c->x, c->z, g_car[g_pc].x, g_car[g_pc].z) < 4.2f * 4.2f && you_speed() > 5) {
                s_ram_cd = 0.6f;
                if (vehicles_damage(s_car, 1.4f)) vehicles_queue_boom(s_car);
            }
            if (c->wreck) { s_px[0] = c->x; s_pz[0] = c->z; objective("GRAB THE CASH", c->x, c->z); step(4); break; }
            if (d2(c->x, c->z, you_x(), you_z()) > 220 * 220) fail("THE GATOR GOT AWAY");
        }
        if (s_step == 4 && at(s_px[0], s_pz[0], 4.5f)) {
            g_cash += 1200; say("+$1200", 1.5f, MOTE_RGB565(120, 250, 140)); play_sfx(&cash_sfx, 0.7f);
            if (g_wanted < 2) crime(2 - g_wanted);
            g_car[s_car].keep = 0; s_car = -1;
            objective("LOSE THE COPS", -1, 0); step(5);
        }
        if (s_step == 5 && lost_the_cops()) scene(M2_END, 4, 1, 99);
        break; }
    case 2: {   /* BIRDS AREN'T REAL */
        if (s_step == 0) {
            tile_near(T_SAND, 300, 196, &s_px[0], &s_pz[0]);
            tile_near(T_SAND, 226, 214, &s_px[1], &s_pz[1]);
            tile_near(T_SAND, 176, 222, &s_px[2], &s_pz[2]);
            s_count = 0; s_total = 3; step(1);
        }
        if (s_step == 1) {
            snprintf(s_objbuf, sizeof s_objbuf, "POST A CLIP AT EACH NEST %d/3", s_count);
            objective(s_objbuf, s_px[s_count], s_pz[s_count]);
            if (s_posted && at(s_px[s_count], s_pz[s_count], 16)) {
                s_count++;
                say(s_count == 1 ? "\"THEY'RE WATCHING\" #BIRDSARENTREAL" : s_count == 2 ? "\"WAKE UP, THUMB KEYS\"" : "300 LIKES!", 2.0f, MOTE_RGB565(255, 140, 200));
                if (s_count == 3) {
                    scene(M3_UNIT, 4, 1, 2);
                }
            }
        }
        if (s_step == 2) {
            /* the Pelican Unit: officers on foot, right here */
            if (g_wanted < 2) crime(2 - g_wanted);
            for (int k = 0; k < 3; k++) {
                float a = k * 2.1f;
                s_cops[k] = peds_spawn_role(R_COP, you_x() + sinf(a) * 22, you_z() + cosf(a) * 22);
            }
            objective("TAKE OUT THE PELICAN UNIT", -1, 0); step(3);
        }
        if (s_step == 3) {
            int left = 0;
            for (int k = 0; k < 3; k++) if (peds_alive(s_cops[k])) left++;
            snprintf(s_objbuf, sizeof s_objbuf, "TAKE OUT THE PELICAN UNIT %d/3", 3 - left);
            objective(s_objbuf, -1, 0);
            if (!left) { objective("LOSE THE COPS", -1, 0); step(4); }
        }
        if (s_step == 4 && lost_the_cops()) {
            g_armour = 100; g_wown |= 8; g_ammo[3] += 24;
            scene(M3_END, 2, 1, 99);
        }
        break; }
    case 3: {   /* MUSIC VIDEO */
        float cx, cz; walk_near(269, 41, &cx, &cz);
        if (s_step == 0) { objective("GET THREE STARS", -1, 0); step(1); }
        if (s_step == 1 && g_wanted >= 3) { objective("POST A CLIP DURING THE CHASE", -1, 0); step(2); }
        if (s_step == 2) {
            if (g_wanted < 3) { objective("GET THREE STARS", -1, 0); step(1); break; }
            if (s_posted) { say("LIL THUMB: \"FIRE!!!\"", 2.0f, MOTE_RGB565(120, 230, 255)); objective("LOSE THE COPS", -1, 0); step(3); }
        }
        if (s_step == 3 && lost_the_cops()) { objective("BRING THE FOOTAGE TO CLUB NEON", cx, cz); step(4); }
        if (s_step == 4 && stopped_at(cx, cz, 9)) {
            npc(0, SP_MANGO, cx + 1.5f, cz + 1); npc(1, SP_LIL, cx - 1.5f, cz + 1);
            scene(M4_END, 4, 0, 99);
        }
        break; }
    case 4: {   /* SPF 100 */
        if (s_step == 0) {
            static const float RING[5][2] = { { 250, 200 }, { 182, 214 }, { 96, 248 }, { 112, 318 }, { 196, 330 } };
            for (int k = 0; k < 5; k++) { s_px[k] = RING[k][0] * TILE; s_pz[k] = RING[k][1] * TILE; s_py[k] = world_height(s_px[k], s_pz[k]) + 40; }
            s_count = 0; objective("GET A PLANE AT THUMB INTERNATIONAL", 156 * TILE, 26 * TILE); step(1);
        }
        if (s_step == 1 && !g_onfoot && g_car[g_pc].model == CM_SKIPPER) step(2);
        if (s_step == 2) {
            snprintf(s_objbuf, sizeof s_objbuf, "FLY THROUGH THE DROP POINTS %d/5", s_count);
            objective(s_objbuf, s_px[s_count], s_pz[s_count]);
            if (g_onfoot || g_car[g_pc].model != CM_SKIPPER) { objective("GET BACK IN A PLANE", 156 * TILE, 26 * TILE); step(1); break; }
            Car *c = &g_car[g_pc];
            float dy = c->alt - s_py[s_count];
            if (c->air && d2(c->x, c->z, s_px[s_count], s_pz[s_count]) + dy * dy < 16 * 16) {
                s_count++; play_sfx(&cash_sfx, 0.6f); say("DROPPED!", 1.0f, MOTE_RGB565(255, 214, 90));
                if (s_count == 5) { objective("LAND AT THUMB INTERNATIONAL", 156 * TILE, 26 * TILE); step(3); }
            }
        }
        if (s_step == 3) {
            Car *c = &g_car[g_pc];
            float tx = you_x() / TILE, tz = you_z() / TILE;
            if (!g_onfoot && c->model == CM_SKIPPER && !c->air && fabsf(c->speed) < 2 && tx > 126 && tx < 192 && tz > 12 && tz < 42)
                scene(M5_END, 5, 1, 99);
            if (g_onfoot && !(tx > 126 && tx < 192 && tz > 12 && tz < 42)) fail("YOU LEFT THE PLANE");
        }
        break; }
    case 5: {   /* TOWED */
        if (s_step == 0) {
            tile_near(T_LOT, 56, 60, &s_px[0], &s_pz[0]);
            objective("GET THE TANK FROM THE GATORGLADES", 145.0f * TILE, 136.4f * TILE); step(1);
        }
        if (s_step == 1) {
            if (!g_onfoot && g_car[g_pc].model == CM_TANK) { objective("WRECK THE TOW TRUCKS", s_px[0], s_pz[0]); step(2); }
        }
        if (s_step == 2 && s_ntrucks == 0 && at(s_px[0], s_pz[0], 180)) {
            /* the yard: five yellow tow trucks in a row */
            for (int k = 0; k < 5; k++) {
                int i = free_car(); if (i < 0) break;
                float x, z; walk_near(s_px[0] / TILE + (k - 2) * 2.2f, s_pz[0] / TILE, &x, &z);
                car_spawn(i, CM_SHRIMPER, x, z, 0, DRV_NONE);
                g_car[i].paint = MOTE_RGB565(250, 200, 30); g_car[i].paint2 = MOTE_RGB565(30, 30, 30); g_car[i].keep = 1; g_car[i].hp = 6;
                s_trucks[s_ntrucks++] = i;
            }
        }
        if (s_step == 2 && s_ntrucks) {
            int left = 0;
            for (int k = 0; k < s_ntrucks; k++) if (g_car[s_trucks[k]].alive && !g_car[s_trucks[k]].wreck) left++;
            snprintf(s_objbuf, sizeof s_objbuf, "WRECK THE TOW TRUCKS %d/%d", s_ntrucks - left, s_ntrucks);
            objective(s_objbuf, s_px[0], s_pz[0]);
            if (!left) {
                for (int k = 0; k < s_ntrucks; k++) g_car[s_trucks[k]].keep = 0;
                if (g_wanted < 3) crime(3 - g_wanted);
                objective("LOSE THE COPS", -1, 0); step(3);
            }
        }
        if (s_step == 3 && lost_the_cops()) scene(M6_END, 4, 1, 99);
        break; }
    case 6: {   /* ONE LAST JOB */
        float bx, bz; building_front(T_TOWER, 264, 92, &bx, &bz);
        if (s_step == 0) { objective("GO TO THUMB NATIONAL BANK", bx, bz); step(1); }
        if (s_step == 1 && at(bx, bz, 12)) {
            if (!g_onfoot) { objective("GO IN ON FOOT", bx, bz); break; }
            if (stopped_at(bx, bz, 4)) { objective("CRACKING THE VAULT", -1, 0); step(2); }
        }
        if (s_step == 2) {
            if (!at(bx, bz, 6)) { objective("GO IN ON FOOT", bx, bz); step(1); break; }
            if (s_t > 7.0f) {
                scene(M7_VAULT, 2, 0, 3);
            }
        }
        if (s_step == 3) {
            if (g_wanted < 4) crime(4 - g_wanted);
            for (int k = 0; k < 4; k++) { float a = k * 1.57f + 0.4f; peds_spawn_role(R_SWAT, bx + sinf(a) * 26, bz + cosf(a) * 26); }
            say("+$50,000 IN THE BAG", 2.0f, MOTE_RGB565(120, 250, 140));
            objective("GET TO THUMB INTERNATIONAL", 156 * TILE, 30 * TILE); step(4);
        }
        if (s_step == 4) {
            float tx = you_x() / TILE, tz = you_z() / TILE;
            if (tx > 126 && tx < 192 && tz > 12 && tz < 44) { objective("TAKE A PLANE", 156 * TILE, 26 * TILE); step(5); }
        }
        if (s_step == 5 && !g_onfoot && g_car[g_pc].model == CM_SKIPPER) { objective("FLY EAST. LEAVE THE THUMB KEYS", -1, 0); step(6); }
        if (s_step == 6) {
            Car *c = &g_car[g_pc];
            if (g_onfoot || c->model != CM_SKIPPER) { objective("TAKE A PLANE", 156 * TILE, 26 * TILE); step(5); break; }
            if (c->air && c->x > 372 * TILE) { g_wanted = 0; pass(); }
        }
        break; }
    }
    s_posted = 0;
}

/* ---- the frame ------------------------------------------------------------------ */
static void start(void) {
    s_step = 0; s_t = 0; s_timer = 0; s_count = 0; s_ntrucks = 0; s_car = -1; s_ox = -1;
    s_ms = MS_RUN;
}
int missions_update(const MoteInput *in, float dt) {
    if (s_fail_t > 0) s_fail_t -= dt;
    switch (s_ms) {
    case MS_IDLE: {
        if (s_mi >= NMISSION) { s_ms = MS_END; break; }
        if (s_wait > 0) { s_wait -= dt; break; }
        const Mission *m = &M[s_mi];
        if (m->call) {
            /* it comes as a call, when you're free */
            if (couple_talking() || g_wanted > 0) { s_wait = 3; break; }
            if (s_mi == 0) scene(M1_CALL, 4, 1, 0);
            else if (s_mi == 1) scene(M2_CALL, 5, 1, 0);
            else scene(M6_CALL, 6, 1, 0);
            start(); s_ms = MS_SCENE;
            break;
        }
        if (!s_offered) { phone_text(SP_NAME[m->giver], m->unlock_text); s_offered = 1; }
        float gx, gz; walk_near(m->gx, m->gz, &gx, &gz);
        if (s_npc[0] < 0 && at(gx, gz, 70)) {
            npc(0, m->giver, gx, gz);
            if (s_mi == 3) npc(1, SP_LIL, gx + 2, gz);
            if (s_mi == 6) npc(1, SP_MANGO, gx + 2, gz);
        }
        if (s_npc[0] >= 0 && !at(gx, gz, 90)) clear_npcs();
        if (stopped_at(gx, gz, 6) && g_wanted == 0) {
            start();
            if (s_mi == 2) scene(M3_MEET, 7, 0, 0);
            else if (s_mi == 3) scene(M4_MEET, 6, 0, 0);
            else if (s_mi == 4) scene(M5_MEET, 5, 0, 0);
            else scene(M7_MEET, 7, 0, 0);
        }
        break; }
    case MS_SCENE: {
        s_lt += dt;
        const Line *l = &s_lines[s_li];
        float need = 1.6f + (float)strlen(l->text) * 0.055f;
        int next = mote_just_pressed(in, MOTE_BTN_A) || s_lt > need;
        if (mote_just_pressed(in, MOTE_BTN_B)) { s_li = s_nlines - 1; next = 1; }
        if (next) {
            s_li++; s_lt = 0;
            if (s_li >= s_nlines) {
                if (s_after == 99) { pass(); break; }
                s_ms = MS_RUN; step(s_after);
                if (s_after != 0) clear_npcs();
                if (s_after == 0) clear_npcs();
            }
        }
        return 1; }
    case MS_RUN: run(dt); break;
    case MS_PAPER:
        if (mote_just_pressed(in, MOTE_BTN_A)) {
            int was = s_mi;
            s_mi++; s_ms = s_mi >= NMISSION ? MS_END : MS_IDLE; s_wait = 15; s_offered = 0;
            if (was == NMISSION - 1) { s_ms = MS_END; s_end_page = 2; }
            save_game();
        }
        return 1;
    case MS_END:
        if (s_end_page) {
            if (mote_just_pressed(in, MOTE_BTN_A)) {
                s_end_page++;
                if (s_end_page > 3) {
                    /* six weeks later: back on Thumb Beach, rich */
                    s_end_page = 0;
                    float x, z; walk_near(322, 52, &x, &z);
                    if (!g_onfoot) { g_car[g_pc].driver = DRV_NONE; g_car[g_pc].alive = 0; g_onfoot = 1; }
                    couple_place_partner(x + 1.3f, z, -1.57f);
                    g_fx = x; g_fz = z; g_fyaw = -1.57f; g_wanted = 0;
                    say("SIX WEEKS LATER...", 3.0f, MOTE_RGB565(255, 230, 200));
                    save_game();
                }
            }
            return 1;
        }
        break;
    }
    return 0;
}

/* where the scene's camera sits: beside you and whoever you're talking to */
int missions_scene_cam(Vec3 *cam, Vec3 *tgt) {
    if (s_ms != MS_SCENE || s_call) return 0;
    float ax = you_x(), az = you_z(), bx = ax, bz = az;
    if (s_npc[0] >= 0) { bx = s_nx; bz = s_nz; }
    float mx = (ax + bx) * 0.5f, mz = (az + bz) * 0.5f;
    /* side-on to the line between the two of you, a little back from it */
    float lx = bx - ax, lz = bz - az, ll = sqrtf(lx * lx + lz * lz);
    if (ll < 0.5f) { float yaw = g_onfoot ? g_fyaw : g_car[g_pc].yaw; lx = sinf(yaw); lz = cosf(yaw); ll = 1; }
    lx /= ll; lz /= ll;
    float back = 4.5f + ll * 0.3f;
    float gy = world_height(mx, mz);
    /* find a spot with a clear view: side-on first, then round the circle;
     * nothing built between the camera and the pair of you */
    Vec3 want = v3(ax - lx * 6.0f, gy + 7.0f, az - lz * 6.0f), wt = v3(mx, gy + 1.2f, mz);
    int found = 0;
    for (int r = 0; r < 3 && !found; r++) {
        float dist = r == 0 ? back : r == 1 ? 5.0f : 4.0f;
        for (int k = 0; k < 8 && !found; k++) {
            static const float ANG[8] = { 1.5708f, -1.5708f, 2.356f, -2.356f, 0.785f, -0.785f, 3.1416f, 0.0f };
            float a = atan2f(lx, lz) + ANG[k];
            float dx = sinf(a), dz = cosf(a), ok = 1;
            for (float t = 1.0f; t <= dist + 0.5f && ok; t += 0.8f)
                if (tile_is_plot(tile_world(mx + dx * t, mz + dz * t))) ok = 0;
            if (ok) { want = v3(mx + dx * dist, gy + 2.0f, mz + dz * dist); found = 1; }
        }
    }
    *cam = v3_lerp(*cam, want, 0.12f);
    *tgt = v3_lerp(*tgt, wt, 0.2f);
#ifdef MOTE_HOST
    { static int fr; if (getenv("GT6_MDBG") && ++fr % 30 == 0) fprintf(stderr, "scene cam (%.1f %.1f %.1f) tgt (%.1f %.1f %.1f) you (%.1f %.1f) npc (%.1f %.1f) n%d\n",
        cam->x / TILE, cam->y, cam->z / TILE, tgt->x / TILE, tgt->y, tgt->z / TILE, ax / TILE, az / TILE, bx / TILE, bz / TILE, s_npc[0]); }
#endif
    return 1;
}

void missions_draw(Vec3 cam) {
    if (s_ms == MS_IDLE && s_mi < NMISSION && !M[s_mi].call && s_wait <= 0) {
        float gx, gz; walk_near(M[s_mi].gx, M[s_mi].gz, &gx, &gz);
        couple_beacon(gx, gz, 5, cam);
    }
    if (s_ms != MS_RUN) return;
    if (s_ox >= 0) couple_beacon(s_ox, s_oz, 7, cam);
    if (s_mi == 4 && s_step == 2 && s_count < 5) {
        /* the drop point: a ring of lights in the sky */
        float x = s_px[s_count], z = s_pz[s_count], y = s_py[s_count];
        float ph = (float)((g_api->micros() / 1000) % 1500) / 1500.0f;
        for (int k = 0; k < 14; k++) {
            float a = k * 0.4488f + ph * 0.45f;
            world_glow(v3(x + cosf(a) * 12, y + sinf(a) * 12, z), 5, 3.0f);
        }
    }
    if (s_car >= 0 && g_car[s_car].alive && !g_car[s_car].wreck) {
        Car *c = &g_car[s_car];
        world_glow(v3(c->x, vehicles_base_y(s_car) + 3.0f + 0.3f * sinf(g_time * 6), c->z), 4, 1.8f);
    }
    for (int k = 0; k < s_ntrucks; k++) {
        Car *c = &g_car[s_trucks[k]];
        if (c->alive && !c->wreck) world_glow(v3(c->x, world_height(c->x, c->z) + 3.2f, c->z), 4, 1.6f);
    }
}

int missions_markers(float *x, float *z, uint16_t *col, int max) {
    int n = 0;
    if (max <= 0) return 0;
    if (s_ms == MS_IDLE && s_mi < NMISSION && !M[s_mi].call && s_wait <= 0) {
        walk_near(M[s_mi].gx, M[s_mi].gz, &x[n], &z[n]); col[n] = MOTE_RGB565(255, 170, 40); n++;
    } else if (s_ms == MS_RUN && s_ox >= 0) { x[n] = s_ox; z[n] = s_oz; col[n] = MOTE_RGB565(110, 255, 130); n++; }
    return n;
}

/* ---- drawing: the objective, the scenes, the front page, the end ----------------- */
static int wrap_lines(const MoteFont *f, const char *s, int maxw, char out[][40], int maxl) {
    int n = 0;
    while (*s && n < maxl) {
        int cut = 0, last_sp = -1;
        char buf[40];
        while (s[cut] && cut < 38) {
            buf[cut] = s[cut]; buf[cut + 1] = 0;
            if (mote_fontw(f, buf) > maxw) break;
            if (s[cut] == ' ') last_sp = cut;
            cut++;
        }
        if (s[cut] && last_sp > 0) cut = last_sp;
        memcpy(out[n], s, (size_t)cut); out[n][cut] = 0; n++;
        s += cut; while (*s == ' ') s++;
    }
    return n;
}
static void dim(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) for (int x = 0; x < 128; x++) { uint16_t c = fb[y * 128 + x]; fb[y * 128 + x] = (uint16_t)((c >> 2) & 0x39E7); }
}
static void fill(uint16_t *fb, int x0, int y0, int w, int h, uint16_t c) {
    for (int y = y0; y < y0 + h; y++) if (y >= 0 && y < 128) for (int x = x0; x < x0 + w; x++) if (x >= 0 && x < 128) fb[y * 128 + x] = c;
}
void missions_overlay(uint16_t *fb) {
    char lines[6][40];
    if (s_ms == MS_SCENE) {
        const Line *l = &s_lines[s_li];
        if (!s_call) { fill(fb, 0, 0, 128, 12, 0); dim(fb, 84, 128); fill(fb, 0, 124, 128, 4, 0); }
        else {
            dim(fb, 84, 128);
            fill(fb, 30, 4, 68, 12, MOTE_RGB565(40, 30, 70));
            char b[24]; snprintf(b, sizeof b, "CALL: %s", SP_NAME[l->who == SP_DEX || l->who == SP_ROXY ? M[s_mi].giver : l->who]);
            g_api->text(fb, b, 64 - 3 * (int)strlen(b), 7, MOTE_RGB565(120, 255, 160));
        }
        g_api->text(fb, SP_NAME[l->who], 4, 88, SP_COL[l->who]);
        int n = wrap_lines(g_fmed, l->text, 120, lines, 3);
        for (int i = 0; i < n; i++) mote_ftext(g_api, fb, g_fmed, lines[i], 4, 97 + i * 9, MOTE_RGB565(250, 250, 250));
        return;
    }
    if (s_ms == MS_PAPER || (s_ms == MS_END && s_end_page)) {
        /* The Thumb Times */
        fill(fb, 0, 0, 128, 128, MOTE_RGB565(246, 240, 224));
        if (s_ms == MS_END && s_end_page >= 2) {
            fill(fb, 0, 0, 128, 128, MOTE_RGB565(30, 16, 50));
            if (s_end_page == 2) {
                mote_ftextc(g_api, fb, g_fbig, 64, 34, MOTE_RGB565(255, 110, 190), "THE END");
                mote_ftextc(g_api, fb, g_fmed, 64, 60, MOTE_RGB565(255, 230, 200), "THANKS FOR PLAYING");
                mote_ftextc(g_api, fb, g_fmed, 64, 74, MOTE_RGB565(200, 180, 230), "GRAND THUMB AUTO VI");
                mote_ftextc(g_api, fb, g_fmed, 64, 88, MOTE_RGB565(170, 150, 200), "BY AUSTINIO7116");
            } else {
                mote_ftextc(g_api, fb, g_fmed, 64, 40, MOTE_RGB565(255, 230, 200), "SIX WEEKS LATER...");
                mote_ftextc(g_api, fb, g_fmed, 64, 60, MOTE_RGB565(200, 180, 230), "THE KEYS ARE");
                mote_ftextc(g_api, fb, g_fmed, 64, 70, MOTE_RGB565(200, 180, 230), "STILL YOURS");
            }
            g_api->text(fb, "A: CONTINUE", 31, 116, MOTE_RGB565(150, 130, 180));
            return;
        }
        uint16_t ink = MOTE_RGB565(30, 24, 30);
        mote_ftextc(g_api, fb, mote_fontw(g_fbig, "THE THUMB TIMES") <= 124 ? g_fbig : g_fmed, 64, 6, ink, "THE THUMB TIMES");
        fill(fb, 4, 22, 120, 1, ink); fill(fb, 4, 24, 120, 1, ink);
        g_api->text(fb, "LATE EDITION    25C", 7, 27, MOTE_RGB565(110, 100, 100));
        int mi = s_ms == MS_END ? NMISSION - 1 : s_mi;
        int n = wrap_lines(g_fmed, M[mi].headline, 118, lines, 6);
        for (int i = 0; i < n; i++) mote_ftext(g_api, fb, g_fmed, lines[i], 5, 38 + i * 10, ink);
        char b[40];
        fill(fb, 4, 96, 120, 1, ink);
        snprintf(b, sizeof b, "PASSED: %s", M[mi].title);
        g_api->text(fb, b, 64 - 3 * (int)strlen(b), 100, MOTE_RGB565(200, 60, 110));
        if (M[mi].reward) { snprintf(b, sizeof b, "+$%d", M[mi].reward); g_api->text(fb, b, 64 - 3 * (int)strlen(b), 109, MOTE_RGB565(40, 150, 70)); }
        g_api->text(fb, "A: CONTINUE", 31, 119, MOTE_RGB565(120, 110, 110));
        return;
    }
    if (s_fail_t > 0 && s_fail_why) {
        mote_ftextc(g_api, fb, g_fmed, 64, 60, MOTE_RGB565(255, 90, 90), "MISSION FAILED");
        mote_ftextc(g_api, fb, g_fmed, 64, 72, MOTE_RGB565(255, 220, 220), s_fail_why);
    }
    if (s_ms == MS_RUN && s_obj) {
        /* the objective, on one line or two (20 characters fit across) */
        char l1[24], l2[24]; int n = (int)strlen(s_obj);
        if (n <= 20) { snprintf(l1, sizeof l1, "%s", s_obj); l2[0] = 0; }
        else {
            int cut = n / 2;
            while (cut > 0 && s_obj[cut] != ' ') cut--;
            if (cut == 0) cut = 20;
            int a = cut > 20 ? 20 : cut;
            memcpy(l1, s_obj, (size_t)a); l1[a] = 0;
            snprintf(l2, sizeof l2, "%s", s_obj + cut + (s_obj[cut] == ' '));
        }
        int rows = l2[0] ? 2 : 1;
        int w1 = 6 * (int)strlen(l1), w2 = 6 * (int)strlen(l2), w = (w1 > w2 ? w1 : w2) + 6;
        for (int y = 26; y < 26 + rows * 8 + 1; y++) for (int x = 64 - w / 2; x < 64 + w / 2; x++) if (x >= 0 && x < 128) { uint16_t c = fb[y * 128 + x]; fb[y * 128 + x] = (uint16_t)((c >> 1) & 0x7BEF); }
        g_api->text(fb, l1, 64 - w1 / 2, 27, MOTE_RGB565(255, 236, 150));
        if (rows == 2) g_api->text(fb, l2, 64 - w2 / 2, 35, MOTE_RGB565(255, 236, 150));
        if (s_timer > 0) {
            char b[12]; snprintf(b, sizeof b, "%d:%02d", (int)s_timer / 60, (int)s_timer % 60);
            g_api->text(fb, b, 64 - 3 * (int)strlen(b), 27 + rows * 8 + 1, s_timer < 20 ? MOTE_RGB565(255, 90, 90) : MOTE_RGB565(250, 250, 250));
        }
    }
}
