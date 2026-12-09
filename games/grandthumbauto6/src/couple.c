/*
 * Grand Thumb Auto VI — Dex and Roxy: two lives, sometimes one.
 *
 * You play one of them. The other has a life of their own: home, the beach,
 * downtown, the park, the marina, the pier, driving between them, texting you
 * from wherever they are. Tap B to switch: the camera lifts off, sweeps across
 * the map and drops in behind the other one, wherever they are and whatever
 * they're doing — and the one you left carries on with their day (driving off
 * if they were in a car). When you're together, B just swaps who you're
 * playing on the spot.
 *
 * Together: text them from the phone to meet up (they come to you), or go to
 * where they are. Together they ride with you, walk at your side and come on
 * dates. Leave them behind and they go off and do their own thing.
 *
 * The Vibe (0..100) is how the two of you are getting on: time together, cash,
 * dates and jobs raise it; drifting apart for long, crashing with them aboard,
 * running people over, sinking the car and getting busted lower it.
 *
 * Jobs have two roles: one goes IN on foot at the target, the other waits at
 * the WHEELS — a getaway spot round the corner — in a car. Take a role and your
 * partner heads to the other. With both in place the one inside pulls the job;
 * the alarm goes, they run for the car, and you make for a safehouse with the
 * loot together. Switch between them whenever you like.
 */
#include "play.h"
#include <stdio.h>
#include <stdlib.h>

int   g_me;
float g_vibe = 60;
int   g_loot;

static const char *const NAME[2] = { "DEX", "ROXY" };
static const int LOOK[2] = { LOOK_DEX, LOOK_ROXY };
/* each of them has a car of their own (when they're out driving) */
static const int OWN_MODEL[2] = { CM_BAYSIDE, CM_STINGER };
static const uint16_t OWN_PAINT[2] = { MOTE_RGB565(255, 92, 150), MOTE_RGB565(250, 200, 40) };
const char *couple_name(int who) { return NAME[who & 1]; }

/* ---- the partner (the one you're not playing) ----------------------------
 * mode WITH: with you (following, riding along); LIFE: their own day; MEET: on
 * their way to you; JOB: heading to their role on a job; RUN: running out of a
 * job to the getaway car. While travelling far away they move along a straight
 * line at driving speed and aren't drawn; at a place they're drawn there. */
enum { M_WITH, M_LIFE, M_MEET, M_JOB, M_RUN };
static struct {
    float x, z, yaw, anim, speed, t, stuck;
    int car;                        /* a real car they're sitting in, or -1 */
    int mode, place, travelling;
    float tx, tz, stay;             /* where they're headed; how long they'll stay */
    float apart_t;                  /* how long you've been apart while 'with' */
    float nojoin;                   /* just said goodbye: no bumping straight back into each other */
    float fire_cd, aim_t;           /* fighting beside you */
} P;

/* subtitles: who's speaking, what, for how long */
static const char *s_line; static int s_line_who; static float s_line_t, s_quiet;
static void line(const char *t, float hold) {
    if (s_line_t > 0.5f && s_line == t) return;
    s_line = t; s_line_who = g_me ^ 1; s_line_t = hold; s_quiet = 0;
}
static uint32_t s_rng = 0xC0FFEEu;
static int pick(int n) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return (int)(s_rng % (uint32_t)n); }
#define SAY(arr) line(arr[pick((int)(sizeof arr / sizeof arr[0]))], 3.0f)

static const char *const L_CRASH[] = { "MY COFFEE!", "EYES ON THE ROAD!", "WE HAVE INSURANCE, RIGHT?", "THAT WAS A WALL." };
static const char *const L_PED[] = { "THEY'LL BE FINE. PROBABLY.", "WHY. JUST WHY.", "THAT'S GOING ON THUMBTOK.", "NOT THE TOURISTS!" };
static const char *const L_BUSTED[] = { "SMOOTH. REAL SMOOTH.", "I'M NOT BAILING YOU OUT AGAIN.", "TELL MY MOM I'M INNOCENT." };
static const char *const L_SINK[] = { "THE CAR CAN'T SWIM, BABE.", "I'M SOAKED.", "THAT WAS A RENTAL." };
static const char *const L_CASH[] = { "CHA-CHING.", "DRINKS ARE ON YOU.", "FINDERS KEEPERS." };
static const char *const L_JACK[] = { "WE'RE BORROWING IT.", "SORRY! SORRY!", "NICE RIDE." };
static const char *const L_WANTED[] = { "COPS! FLOOR IT!", "LOSE THEM!", "I CAN HEAR SIRENS." };
static const char *const L_HAPPY[] = { "THIS IS THE LIFE.", "BEST. DAY. EVER.", "YOU + ME + THE KEYS.", "TURN THE RADIO UP!" };
static const char *const L_LOW[] = { "WE NEED TO TALK.", "YOU NEVER TAKE ME ANYWHERE.", "I'M SCROLLING. LEAVE ME." };
static const char *const L_HELLO[] = { "HEY YOU.", "THERE YOU ARE!", "MISSED ME?", "FINALLY." };

static void vibe(float d) { g_vibe = clampf(g_vibe + d, 0, 100); }

static float you_x(void) { return g_onfoot ? g_fx : g_car[g_pc].x; }
static float you_z(void) { return g_onfoot ? g_fz : g_car[g_pc].z; }
static float dist2(float ax, float az, float bx, float bz) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz); }

int couple_together(void) {
    if (P.mode != M_WITH) return 0;
    if (!g_onfoot) return P.car == g_pc;
    return P.car < 0 && dist2(P.x, P.z, g_fx, g_fz) < 14 * 14;
}

void couple_event(int ev) {
    int together = couple_together() && P.car >= 0;
    if (!couple_together()) {               /* they hear about it later */
        if (ev == EV_BUSTED) vibe(-10);
        return;
    }
    switch (ev) {
    case EV_CRASH:   if (together) { vibe(-2); SAY(L_CRASH); } break;
    case EV_HIT_PED: vibe(together ? -6 : -3); SAY(L_PED); break;
    case EV_BUSTED:  vibe(-15); SAY(L_BUSTED); if (!g_onfoot) P.car = g_pc; break;
    case EV_SINK:    vibe(together ? -10 : -4); SAY(L_SINK); break;
    case EV_CASH:    vibe(1); if (!pick(3)) SAY(L_CASH); break;
    case EV_CARJACK: if (!pick(2)) SAY(L_JACK); break;
    case EV_WANTED:  SAY(L_WANTED); break;
    }
}

/* the nearest walkable tile to (tx, tz), as world metres */
static void spot_near(int tx, int tz, float *x, float *z) {
    for (int r = 0; r < 30; r++)
        for (int dz = -r; dz <= r; dz++)
            for (int dx = -r; dx <= r; dx++) {
                if (dx != -r && dx != r && dz != -r && dz != r) continue;
                int t = tile_at(tx + dx, tz + dz);
                if (ped_walkable(t)) { *x = (tx + dx + 0.5f) * TILE; *z = (tz + dz + 0.5f) * TILE; return; }
            }
    *x = (tx + 0.5f) * TILE; *z = (tz + 0.5f) * TILE;
}

/* ---- their places ------------------------------------------------------- */
typedef struct { const char *name, *text; int tx, tz, lie; float x, z; } Place;
#define NPLACE 6
static Place s_place[NPLACE] = {
    { "HOME", "HOME. PAJAMAS ON. DON'T JUDGE ME.", 226, 100, 0, 0, 0 },
    { "THUMB BEACH", "AT THE BEACH. SUN'S OUT. COME FIND ME?", 330, 84, 1, 0, 0 },
    { "DOWNTOWN", "DOWNTOWN. I MAY HAVE BOUGHT SHOES.", 268, 46, 0, 0, 0 },
    { "THE PARK", "AT THE PARK FEEDING DUCKS. THEY'RE MEAN.", 200, 118, 0, 0, 0 },
    { "MILE THUMB", "DOWN IN MILE THUMB. ROOSTERS EVERYWHERE.", 110, 340, 0, 0, 0 },
    { "GULF SHORES", "GULF SHORES. QUIETER OVER HERE. MISS YOU.", 50, 56, 0, 0, 0 },
};

/* ---- dates ---- */
typedef struct { const char *name, *scene; int tx, tz, cost; float cool; float x, z; int when; } DateSpot;   /* when: 0 any, 1 sunset, 2 night */
#define NDATE 5
enum { DATE_CONCH, DATE_PIER, DATE_GOLF, DATE_CLUB, DATE_JETSKI };
static DateSpot s_date[NDATE] = {
    { "THE CONCH SHACK", "FRIED CONCH. KEY LIME PIE. A PELICAN STOLE A FRY.", 36, 352, 120, 0, 0, 0, 0 },
    { "SUNSET PIER", "THE SKY WENT PINK. NOBODY CHECKED THEIR PHONE. MOSTLY.", 332, 92, 40, 0, 0, 0, 1 },
    { "PUTT PUTT PARADISE", "HOLE IN ONE ON THE ALLIGATOR. NOBODY WILL EVER KNOW.", 206, 24, 60, 0, 0, 0, 0 },
    { "CLUB NEON", "THEY PLAYED OUR SONG. TWICE. WE DANCED ON A TABLE.", 269, 41, 200, 0, 0, 0, 2 },
    { "JET SKI RENTALS", "", 296, 150, 80, 0, 0, 0, 0 },
};
static float s_safe_x[4], s_safe_z[4]; static int s_nsafe;

/* ---- the jet ski run (buoys on the bay) ---- */
enum { ACT_NONE, ACT_JETSKI };
static int s_act, s_act_prev, s_act_jet, s_buoy, s_nbuoy;
static float s_act_t, s_buoy_x[5], s_buoy_z[5];
static int open_water(int tx, int tz, int r) {
    for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int t = tile_at(tx + dx, tz + dz);
        if (t != T_SHALLOW && t != T_DEEP) return 0;
    }
    return 1;
}
static int free_slot(void) {
    for (int i = 1; i < NCAR - 3; i++) if (!g_car[i].alive) return i;      /* the last 3: planes and the tank */
    for (int i = 1; i < NCAR; i++) if (g_car[i].driver == DRV_AI && !g_car[i].police) return i;
    return -1;
}
static void jetski_start(float mx, float mz) {
    int tx = (int)(mx / TILE), tz = (int)(mz / TILE), wx = -1, wz = -1;
    for (int r = 1; r < 20 && wx < 0; r++)
        for (int dz = -r; dz <= r && wx < 0; dz++)
            for (int dx = -r; dx <= r; dx++)
                if ((abs(dx) == r || abs(dz) == r) && open_water(tx + dx, tz + dz, 1)) { wx = tx + dx; wz = tz + dz; break; }
    int slot = free_slot();
    if (wx < 0 || slot < 0) { line("THE RENTAL GUY IS ON HIS LUNCH BREAK.", 3); return; }
    float x = (wx + 0.5f) * TILE, z = (wz + 0.5f) * TILE;
    s_act_prev = g_onfoot ? -1 : g_pc;
    if (s_act_prev >= 0) g_car[s_act_prev].driver = DRV_NONE;
    car_spawn(slot, CM_JETSKI, x, z, atan2f(x - mx, z - mz), DRV_PLAYER);
    g_car[slot].paint = MOTE_RGB565(250, 80, 160); g_car[slot].paint2 = MOTE_RGB565(250, 250, 250);
    g_pc = slot; g_onfoot = 0; P.car = slot; s_act_jet = slot;
    float a = atan2f(x - mx, z - mz), bx = x, bz = z;
    s_nbuoy = 0;
    for (int k = 0; k < 5; k++) {
        for (int tries = 0; tries < 40; tries++) {
            float aa = a + (pick(1000) / 1000.0f - 0.5f) * 2.2f + (k >= 3 ? 1.6f : 0);
            float d = 30 + pick(25) - tries * 0.5f;
            float nx = bx + sinf(aa) * d, nz = bz + cosf(aa) * d;
            if (open_water((int)(nx / TILE), (int)(nz / TILE), 2)) { s_buoy_x[s_nbuoy] = nx; s_buoy_z[s_nbuoy] = nz; s_nbuoy++; bx = nx; bz = nz; a = aa; break; }
        }
    }
    s_buoy = 0; s_act_t = 80; s_act = ACT_JETSKI;
    say("JET SKI! HIT THE BUOYS", 2.5f, MOTE_RGB565(80, 230, 255));
    line("HOLD ON TIGHT!", 2.5f);
}
static void jetski_end(int made_it) {
    float rx = s_date[DATE_JETSKI].x, rz = s_date[DATE_JETSKI].z;
    if (s_act_jet >= 0) g_car[s_act_jet].alive = 0;
    if (s_act_prev >= 0 && g_car[s_act_prev].alive) { g_pc = s_act_prev; g_onfoot = 0; g_car[g_pc].driver = DRV_PLAYER; P.car = g_pc; }
    else { g_onfoot = 1; g_fx = rx; g_fz = rz; P.car = -1; P.x = rx + 1.5f; P.z = rz; }
    s_act = ACT_NONE; s_act_jet = -1;
    vibe(made_it ? 30 : 12);
    say(made_it ? "BEST DATE EVER" : "OUT OF TIME", 2.5f, MOTE_RGB565(255, 140, 200));
    line(made_it ? "AGAIN! AGAIN! ...TOMORROW." : "WE GOT SOAKED. STILL FUN.", 3);
    save_game();
}
void couple_minigolf_done(int you, int them) {
    vibe(you > them ? 22 : 28);
    static char cap[48];
    snprintf(cap, sizeof cap, "%s %d - %d", you < them ? "YOU WIN" : you > them ? "YOU LOSE" : "A DRAW", you, them);
    say(cap, 3.0f, MOTE_RGB565(255, 220, 120));
    line(you < them ? "BEGINNER'S LUCK." : you > them ? "PAY UP, LOSER. DINNER'S ON YOU." : "SAME AGAIN NEXT WEEK?", 3);
    save_game();
}

/* ---- the job ----
 * IN: the target's front, on foot. WHEELS: a road spot round the corner, in a car. */
enum { JOB_NONE, JOB_OFFERED, JOB_INSIDE, JOB_RUN, JOB_LOOT };
static int s_job, s_job_pay, s_role_me;          /* role_me: 0 you're IN, 1 you're WHEELS, -1 not decided */
static float s_job_t, s_in_x, s_in_z, s_wh_x, s_wh_z, s_inside_t;
static int s_wheels_car;                          /* the getaway car */
static const char *s_job_name;
static char s_job_text[112];

static void offer_job(void) {
    float fx = you_x(), fz = you_z();
    int best = -1;
    for (int tries = 0; tries < 200 && best < 0; tries++) {
        int i = pick(g_nbld);
        const Building *b = &g_bld[i];
        if (b->type != T_GAS && b->type != T_STORE && !(b->type == T_SHOP && b->tz < 120 && b->tx > 240)) continue;
        float x, z; world_bld_front(i, &x, &z);
        float d = sqrtf(dist2(x, z, fx, fz));
        if (d < 150 || d > 700) continue;
        best = i;
    }
    if (best < 0) return;
    const Building *b = &g_bld[best];
    world_bld_front(best, &s_in_x, &s_in_z);
    /* the getaway spot: a road tile 18-35 m away */
    int found = 0;
    for (int r = 4; r < 12 && !found; r++)
        for (int k = 0; k < 16 && !found; k++) {
            float a = k * 0.3927f, x = s_in_x + sinf(a) * r * TILE, z = s_in_z + cosf(a) * r * TILE;
            if (tile_world(x, z) == T_ROAD) { s_wh_x = x; s_wh_z = z; found = 1; }
        }
    if (!found) return;
    if (b->type == T_GAS) { s_job_name = "THE GAS STATION"; s_job_pay = 1500; }
    else if (b->type == T_STORE) { s_job_name = "THE CORNER STORE"; s_job_pay = 2500; }
    else { s_job_name = "THE JEWELLERS"; s_job_pay = 6000; }
    snprintf(s_job_text, sizeof s_job_text, "JOB: %s, %s. ONE OF YOU GOES IN, ONE WAITS IN THE CAR. DON'T BE LATE.",
             s_job_name, world_place_name(s_in_x, s_in_z));
    phone_text("LENNY", s_job_text);
    s_job = JOB_OFFERED; s_role_me = -1; s_wheels_car = -1;
}

/* ---- the partner's feet ---- */
static int can_stand(float x, float z) { int t = tile_world(x, z); return !tile_is_plot(t) && t != T_DEEP; }
static void step_to(float tx, float tz, float speed, float dt) {
    float dx = tx - P.x, dz = tz - P.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.05f) { P.speed = 0; return; }
    P.yaw = atan2f(dx, dz);
    float s = speed * dt; if (s > d) s = d;
    float nx = P.x + dx / d * s, nz = P.z + dz / d * s;
    int inside = !can_stand(P.x, P.z);
    float ox = P.x, oz = P.z;
    if (inside || can_stand(nx, nz)) { P.x = nx; P.z = nz; }
    else if (can_stand(nx, P.z)) P.x = nx;
    else if (can_stand(P.x, nz)) P.z = nz;
    P.speed = speed; P.anim += s;
    if (fabsf(P.x - ox) + fabsf(P.z - oz) < s * 0.2f) P.stuck += dt; else P.stuck = 0;
    if (P.stuck > 2.0f && d > 3.0f) {
        P.x = tx - sinf(P.yaw) * 1.5f; P.z = tz - cosf(P.yaw) * 1.5f;
        if (!can_stand(P.x, P.z)) { P.x = tx; P.z = tz; }
        P.stuck = 0;
    }
}

/* set off somewhere (far away: a straight line at driving speed, not drawn) */
static void travel(float x, float z) { P.tx = x; P.tz = z; P.travelling = 1; P.car = -1; }
static void new_life(int avoid) {
    int k = pick(NPLACE);
    if (k == avoid) k = (k + 1) % NPLACE;
    P.mode = M_LIFE; P.place = k;
    travel(s_place[k].x, s_place[k].z);
}

/* ---- switching ----------------------------------------------------------
 * apart: the camera lifts off, flies over and drops in behind the other one */
static int s_sw; static float s_sw_t, s_sw_dur, s_sw_fx, s_sw_fz, s_sw_tx, s_sw_tz;
static void exchange(void) {
    /* you: become the partner, carrying on with your day */
    float ox = you_x(), oz = you_z(), oyaw = g_onfoot ? g_fyaw : g_car[g_pc].yaw;
    int ocar = g_onfoot ? -1 : g_pc;
    /* them: become you, wherever they are */
    if (P.travelling) {
        /* out driving: put them at the wheel of their car on the nearest road */
        float x = P.x, z = P.z;
        find_road((int)(x / TILE), (int)(z / TILE), &x, &z);
        int slot = free_slot();
        if (slot >= 0) {
            car_spawn(slot, OWN_MODEL[g_me ^ 1], x, z, vehicles_road_heading(x, z), DRV_PLAYER);
            g_car[slot].paint = OWN_PAINT[g_me ^ 1];
            g_pc = slot; g_onfoot = 0;
        } else { g_onfoot = 1; g_fx = x; g_fz = z; }
    } else if (P.car >= 0 && g_car[P.car].alive) {
        g_pc = P.car; g_onfoot = 0; g_car[g_pc].driver = DRV_PLAYER;
    } else {
        g_onfoot = 1; g_fx = P.x; g_fz = P.z; g_fyaw = P.yaw; g_fspeed = 0;
    }
    /* the one you left */
    P.x = ox; P.z = oz; P.yaw = oyaw; P.car = -1; P.travelling = 0; P.stuck = 0;
    if (ocar >= 0) {
        g_car[ocar].driver = DRV_NONE;
        if (s_job == JOB_OFFERED && s_role_me == 1) { P.car = ocar; P.mode = M_JOB; }   /* stays at the wheel */
        else { P.mode = M_LIFE; new_life(-1); P.x = ox; P.z = oz; }                    /* drives off */
    } else {
        P.mode = (s_job == JOB_OFFERED && s_role_me == 0) ? M_JOB : M_LIFE;
        P.stay = 40 + pick(60); P.place = -1;
    }
    if (s_job == JOB_OFFERED && s_role_me >= 0) s_role_me ^= 1;   /* you've taken the other role */
    g_me ^= 1;
}
void couple_swap(void) {
    if (s_sw || s_act != ACT_NONE) return;
    if (couple_together()) {
        if (!g_onfoot) { g_me ^= 1; return; }            /* same car: swap seats */
        float x = g_fx, z = g_fz, y = g_fyaw;
        g_fx = P.x; g_fz = P.z; g_fyaw = P.yaw; P.x = x; P.z = z; P.yaw = y;
        g_me ^= 1; return;
    }
    s_sw = 1; s_sw_t = 0;
    s_sw_fx = you_x(); s_sw_fz = you_z(); s_sw_tx = P.x; s_sw_tz = P.z;
    float d = sqrtf(dist2(s_sw_fx, s_sw_fz, s_sw_tx, s_sw_tz));
    s_sw_dur = 1.4f + clampf(d / 500.0f, 0.4f, 1.6f);
}
int couple_switching(void) { return s_sw; }
/* the switch camera: up over you, across, and the drop is the normal camera catching up */
void couple_switch_cam(float dt, Vec3 *cam, Vec3 *tgt) {
    s_sw_t += dt;
    float up = 0.6f, T = s_sw_dur;
    float h = 95.0f;
    float k;
    if (s_sw_t < up) {
        k = s_sw_t / up; k = k * k * (3 - 2 * k);
        *cam = v3_lerp(*cam, v3(s_sw_fx, h * k + 8 * (1 - k), s_sw_fz - 28 * k), clampf(8 * dt, 0, 1));
        *tgt = v3_lerp(*tgt, v3(s_sw_fx, 0, s_sw_fz), clampf(8 * dt, 0, 1));
    } else {
        k = clampf((s_sw_t - up) / (T - up), 0, 1); k = k * k * (3 - 2 * k);
        float x = s_sw_fx + (s_sw_tx - s_sw_fx) * k, z = s_sw_fz + (s_sw_tz - s_sw_fz) * k;
        *cam = v3(x, h, z - 28); *tgt = v3(x, 0, z);
    }
    if (s_sw_t >= T) { exchange(); s_sw = 0; }
}

/* meeting up and splitting up (from the phone) */
static int couple_near_you(void) { return dist2(P.x, P.z, you_x(), you_z()) < 30 * 30; }
void couple_request_meet(void) {
    if (P.mode == M_WITH) return;
    if (P.mode == M_JOB || P.mode == M_RUN) {
        if (s_job == JOB_INSIDE || s_job == JOB_RUN) { phone_text(NAME[g_me ^ 1], "BUSY! ON THE JOB."); return; }
        /* a job not started yet: calling them off it */
        s_job = JOB_NONE; s_job_t = 60; s_role_me = -1;
        phone_text("LENNY", "FINE. ANOTHER TIME.");
    }
    P.nojoin = 0;
    P.mode = M_MEET;
    if (!P.travelling) { float x = you_x(), z = you_z(); travel(x, z); }
    phone_text(NAME[g_me ^ 1], "OMW! :)");
}
void couple_split(void) {
    if (P.mode != M_WITH) return;
    if (P.car >= 0 && !g_onfoot && P.car == g_pc) {              /* hop out of your car */
        Mat3 m = basis_yaw(g_car[g_pc].yaw);
        P.x = g_car[g_pc].x + m.r[0].x * 1.8f; P.z = g_car[g_pc].z + m.r[0].z * 1.8f; P.car = -1;
    }
    P.mode = M_LIFE; P.place = -1; P.stay = 3; P.nojoin = 12;
    line("LATER, BABE. TEXT ME.", 3);
}
int couple_partner_mode(void) { return P.mode == M_WITH ? 1 : 0; }
void couple_place_partner(float x, float z, float yaw) { P.x = x; P.z = z; P.yaw = yaw; P.car = -1; P.mode = M_WITH; }

void couple_init(void) {
    float fx = you_x(), fz = you_z();
    memset(&P, 0, sizeof P);
    P.car = g_onfoot ? -1 : g_pc;          /* you start out together, in the car */
    P.x = fx; P.z = fz; P.mode = M_WITH;
    for (int i = 0; i < NPLACE; i++) spot_near(s_place[i].tx, s_place[i].tz, &s_place[i].x, &s_place[i].z);
    for (int i = 0; i < NDATE; i++) spot_near(s_date[i].tx, s_date[i].tz, &s_date[i].x, &s_date[i].z);
    for (int r = 0, found = 0; r < 60 && !found; r++)
        for (int dz = -r; dz <= r && !found; dz++)
            for (int dx = -r; dx <= r; dx++)
                if ((abs(dx) == r || abs(dz) == r) && tile_at(s_date[DATE_JETSKI].tx + dx, s_date[DATE_JETSKI].tz + dz) == T_DOCK) {
                    int bx = s_date[DATE_JETSKI].tx + dx, bz = s_date[DATE_JETSKI].tz + dz;
                    for (int k = 0; k < 12; k++) { if (tile_at(bx - 1, bz) == T_DOCK) bx--; else break; }
                    s_date[DATE_JETSKI].x = (bx - 0.5f) * TILE; s_date[DATE_JETSKI].z = (bz + 0.5f) * TILE;
                    found = 1; break;
                }
    s_nsafe = 0;
    for (int i = 0; i < g_nbld && s_nsafe < 4; i++)
        if (g_bld[i].type == T_SAFE) { world_bld_front(i, &s_safe_x[s_nsafe], &s_safe_z[s_nsafe]); s_nsafe++; }
    if (s_nsafe) { s_place[0].x = s_safe_x[0]; s_place[0].z = s_safe_z[0]; }
    s_act = ACT_NONE; s_act_jet = -1;
    s_job = JOB_NONE; s_job_t = 30;
    phone_text(NAME[g_me ^ 1], "WELCOME TO THE KEYS, BABE. SUN, SAND, AND NO BAD DECISIONS. :)");
#ifdef MOTE_HOST
    if (getenv("GT6_GOLF")) minigolf_start();
    if (getenv("GT6_JETSKI")) {
        if (!g_onfoot) { g_car[g_pc].x = s_date[DATE_JETSKI].x; g_car[g_pc].z = s_date[DATE_JETSKI].z; }
        jetski_start(s_date[DATE_JETSKI].x, s_date[DATE_JETSKI].z);
    }
    if (getenv("GT6_APART")) { P.car = -1; P.mode = M_LIFE; P.place = 1; P.x = s_place[1].x; P.z = s_place[1].z; P.stay = 999; }
    if (getenv("GT6_JOBHERE")) {
        s_job = JOB_OFFERED; s_job_name = "THE GAS STATION"; s_job_pay = 1500; s_role_me = -1; s_wheels_car = -1;
        s_in_x = fx + sinf(g_car[g_pc].yaw) * 30; s_in_z = fz + cosf(g_car[g_pc].yaw) * 30;
        spot_near((int)(s_in_x / TILE), (int)(s_in_z / TILE), &s_in_x, &s_in_z);
        s_wh_x = fx + sinf(g_car[g_pc].yaw) * 12; s_wh_z = fz + cosf(g_car[g_pc].yaw) * 12;
    }
    if (getenv("GT6_LOOT")) { g_loot = atoi(getenv("GT6_LOOT")); s_job = JOB_LOOT; }
    if (getenv("GT6_SAFEHERE") && s_nsafe) { s_safe_x[0] = fx + sinf(g_car[g_pc].yaw) * 5; s_safe_z[0] = fz + cosf(g_car[g_pc].yaw) * 5; }
#endif
}

/* ---- the partner, each frame ---- */
static void partner_update(float dt) {
    int me_car = g_onfoot ? -1 : g_pc;
    float fx = you_x(), fz = you_z();
    if (P.car >= 0 && (!g_car[P.car].alive || g_car[P.car].sink > 0.8f)) {
        if (g_car[P.car].alive) { P.x = g_car[P.car].x; P.z = g_car[P.car].z; }
        P.car = -1;
        if (P.mode == M_WITH && me_car >= 0 && g_car[me_car].alive) P.car = me_car;
    }
    if (P.travelling) {
        /* off driving: a straight line at road speed */
        float dx = P.tx - P.x, dz = P.tz - P.z, d = sqrtf(dx * dx + dz * dz), s = 17.0f * dt;
        if (P.mode == M_MEET) { P.tx = fx; P.tz = fz; }
        if (d <= s || (P.mode == M_MEET && d < 70)) {
            if (P.mode == M_MEET) {
                /* parked round the corner: walk the rest */
                spot_near((int)(P.x / TILE), (int)(P.z / TILE), &P.x, &P.z);
                P.travelling = 0;
            } else {
                P.x = P.tx; P.z = P.tz; P.travelling = 0;
                P.stay = 60 + pick(90);
                if (P.mode == M_LIFE && P.place >= 0 && !pick(3)) phone_text(NAME[g_me ^ 1], s_place[P.place].text);
            }
        } else { P.x += dx / d * s; P.z += dz / d * s; P.yaw = atan2f(dx, dz); }
        return;
    }
    if (P.car >= 0) {
        Car *c = &g_car[P.car];
        P.x = c->x; P.z = c->z; P.yaw = c->yaw;
    }
    float d = sqrtf(dist2(fx, fz, P.x, P.z));
    switch (P.mode) {
    case M_WITH:
        if (P.car >= 0 && P.car != me_car) {
            /* you got out (or into another car): out after you if you're close */
            if (d < 30) { P.t += dt; if (P.t > 0.6f) {
                Car *c = &g_car[P.car];
                Mat3 m = basis_yaw(c->yaw);
                P.x = c->x + m.r[0].x * 1.8f; P.z = c->z + m.r[0].z * 1.8f;
                if (!can_stand(P.x, P.z)) { P.x = c->x - m.r[0].x * 1.8f; P.z = c->z - m.r[0].z * 1.8f; }
                P.car = -1; P.t = 0; } }
        } else if (P.car < 0) {
            if (me_car >= 0) {
                if (d < 2.8f && fabsf(g_car[me_car].speed) < 2.5f) { P.car = me_car; P.t = 0; }
                else if (d < 45.0f && fabsf(g_car[me_car].speed) < 4.0f) step_to(fx, fz, d > 6 ? 6.0f : 2.4f, dt);
                else P.speed = 0;
            } else {
                float side = can_stand(g_fx + cosf(g_fyaw) * 1.7f, g_fz - sinf(g_fyaw) * 1.7f) ? 1.7f : -1.7f;
                float sx = g_fx + sinf(g_fyaw) * 0.5f + cosf(g_fyaw) * side, sz = g_fz + cosf(g_fyaw) * 0.5f - sinf(g_fyaw) * side;
                float ds = sqrtf(dist2(sx, sz, P.x, P.z));
                if (ds > 0.6f) step_to(sx, sz, ds > 6 ? 6.0f : ds > 2 ? 2.6f : 1.6f, dt);
                else P.speed = 0;
            }
            /* left behind: they go and do their own thing */
            if (d > 70) { P.apart_t += dt; if (P.apart_t > 4) { P.apart_t = 0; P.mode = M_LIFE; P.place = -1; P.stay = 20;
                phone_text(NAME[g_me ^ 1], "FINE. I'LL FIND MY OWN FUN."); vibe(-3); } }
            else P.apart_t = 0;
        }
        break;
    case M_MEET:
        /* walking the last bit to you */
        if (d > 2.5f) step_to(fx, fz, 5.0f, dt);
        if (d < 5.5f) { P.mode = M_WITH; SAY(L_HELLO); vibe(3); }
        break;
    case M_LIFE: {
        /* at a place for a while, then off somewhere else */
        P.stay -= dt;
        if (P.nojoin > 0) P.nojoin -= dt;
        P.speed = 0;
        if (P.stay <= 0) {
            /* time to go: walk off out of sight first, then away they drive */
            if (d < 50) { step_to(P.x + (P.x - fx) / (d + 0.1f) * 10, P.z + (P.z - fz) / (d + 0.1f) * 10, 2.4f, dt); }
            else new_life(P.place);
        }
        /* run into them: you're together */
        float stop = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
        if (P.nojoin <= 0 && d < (g_onfoot ? 5.0f : 9.0f) && stop < 3.0f) { P.mode = M_WITH; SAY(L_HELLO); vibe(3); }
        break; }
    case M_JOB:
    case M_RUN:
        break;                       /* the job drives this (below) */
    }
    /* standing about near you, they turn to face you (not while sunbathing) */
    int lying = P.mode == M_LIFE && P.place >= 0 && s_place[P.place].lie;
    if (P.car < 0 && P.speed == 0 && !lying && d < 30.0f && P.aim_t <= 0) {
        float want = atan2f(fx - P.x, fz - P.z);
        P.yaw += wrap_pi(want - P.yaw) * clampf(6 * dt, 0, 1);
    }
}

/* ---- the job, each frame ---- */
static void job_update(float dt) {
    float fx = you_x(), fz = you_z();
    float my_speed = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
    switch (s_job) {
    case JOB_NONE:
        s_job_t -= dt;
        if (s_job_t <= 0 && missions_active()) { s_job_t = 20; break; }   /* not in the middle of the story */
        if (s_job_t <= 0) { offer_job(); s_job_t = 30; }
        break;
    case JOB_OFFERED: {
        /* near the job, the roles follow what you do: on foot you're going IN and
         * your partner keeps a car running; in a car you're the WHEELS and they go in */
        float dj = sqrtf(dist2(fx, fz, s_in_x, s_in_z));
        if (dj > 120) break;
        if (g_vibe < 20) {
            /* not getting on: they turn it down, and the job's off for now */
            line("NOT TONIGHT. TAKE ME ON A DATE FIRST.", 3.5f);
            phone_text("LENNY", "SOUNDS LIKE YOU TWO NEED A MINUTE. I'LL CALL BACK.");
            s_job = JOB_NONE; s_job_t = 90; s_role_me = -1;
            if (P.mode == M_JOB) P.mode = couple_near_you() ? M_WITH : M_MEET;
            break;
        }
        int want = g_onfoot ? 0 : 1;
        if (want != s_role_me) {
            int first = s_role_me < 0;
            s_role_me = want;
            if (P.mode != M_WITH || first) P.mode = M_JOB;
            P.mode = M_JOB;
            if (want == 1) {
                /* you're at the wheel: they hop out and head for the door */
                if (P.car >= 0) { Car *c = &g_car[P.car]; Mat3 m = basis_yaw(c->yaw);
                    P.x = c->x + m.r[0].x * 1.8f; P.z = c->z + m.r[0].z * 1.8f; P.car = -1; }
                s_wheels_car = g_pc;
                line("I'LL GO IN. KEEP IT RUNNING.", 3);
            } else {
                /* you're going in: they keep your car running (or bring theirs) */
                s_wheels_car = (P.car >= 0 && g_car[P.car].alive) ? P.car : -1;
                line(first ? "I'LL BE IN THE CAR. DON'T TAKE ALL DAY." : "FINE, I'LL DRIVE.", 3);
            }
        }
        if (P.mode == M_JOB) {
            if (s_role_me == 1) {
                if (P.travelling) { P.travelling = 0; spot_near((int)(s_in_x / TILE) + 3, (int)(s_in_z / TILE) + 3, &P.x, &P.z); }
                float d = sqrtf(dist2(P.x, P.z, s_in_x, s_in_z));
                if (P.car < 0 && d > 1.0f) step_to(s_in_x, s_in_z, d > 8 ? 5.5f : 2.0f, dt);
            } else if (s_wheels_car < 0 || !g_car[s_wheels_car].alive) {
                /* no car with them: theirs turns up at the getaway spot */
                int slot = free_slot();
                if (slot >= 0) {
                    car_spawn(slot, OWN_MODEL[g_me ^ 1], s_wh_x, s_wh_z, vehicles_road_heading(s_wh_x, s_wh_z), DRV_NONE);
                    g_car[slot].paint = OWN_PAINT[g_me ^ 1];
                    s_wheels_car = slot; P.car = slot; P.travelling = 0;
                }
            }
        }
        if (s_role_me == 1 && !g_onfoot) s_wheels_car = g_pc;
        /* both in place: one at the door, a car waiting close by */
        int in_ok = (s_role_me == 0) ? (g_onfoot && dist2(g_fx, g_fz, s_in_x, s_in_z) < 4 * 4)
                                     : (P.car < 0 && dist2(P.x, P.z, s_in_x, s_in_z) < 3 * 3);
        int wh_ok = s_wheels_car >= 0 && g_car[s_wheels_car].alive && dist2(g_car[s_wheels_car].x, g_car[s_wheels_car].z, s_in_x, s_in_z) < 45 * 45
                    && fabsf(g_car[s_wheels_car].speed) < 2.0f
                    && (s_role_me == 1 ? !g_onfoot : P.car == s_wheels_car);
        if (in_ok && wh_ok) {
            s_job = JOB_INSIDE; s_inside_t = 3.0f;
            static char cap[40]; snprintf(cap, sizeof cap, "%s IS INSIDE...", NAME[s_role_me == 0 ? g_me : g_me ^ 1]);
            say(cap, 3.0f, MOTE_RGB565(255, 220, 120));
        } else if (in_ok && s_role_me == 0 && !wh_ok && s_quiet > 5) { line("WAIT FOR THE CAR!", 2); }
        (void)my_speed;
        break; }
    case JOB_INSIDE:
        s_inside_t -= dt;
        if (s_inside_t <= 0) {
            g_loot = (int)(s_job_pay * (0.6f + g_vibe / 100.0f));
            static char cap[40]; snprintf(cap, sizeof cap, "ALARM! $%d - RUN!", g_loot);
            say(cap, 2.5f, MOTE_RGB565(255, 80, 80));
            crime(3);
            if (s_role_me == 1) { P.mode = M_RUN; line("GO GO GO!", 2.5f); }
            s_job = JOB_RUN;
        }
        break;
    case JOB_RUN: {
        /* whoever's inside runs for the getaway car */
        if (s_role_me == 1) {
            if (P.car < 0 && s_wheels_car >= 0) {
                Car *c = &g_car[s_wheels_car];
                float d = sqrtf(dist2(P.x, P.z, c->x, c->z));
                step_to(c->x, c->z, 6.0f, dt);
                if (d < 3.0f && fabsf(c->speed) < 3.0f) { P.car = s_wheels_car; P.mode = M_WITH; s_job = JOB_LOOT; line("DRIVE! TO THE SAFEHOUSE!", 3); }
            }
        } else {
            /* you're running: get in their car (A), they slide over and you drive */
            if (!g_onfoot) { P.car = g_pc; P.mode = M_WITH; s_job = JOB_LOOT; line("DRIVE! TO THE SAFEHOUSE!", 3); }
        }
        break; }
    case JOB_LOOT:
        for (int i = 0; i < s_nsafe; i++) {
            if (dist2(s_safe_x[i], s_safe_z[i], fx, fz) < 8 * 8 && my_speed < 3.0f) {
                g_cash += g_loot;
                static char cap[40]; snprintf(cap, sizeof cap, "BANKED $%d", g_loot);
                say(cap, 3.0f, MOTE_RGB565(120, 250, 140));
                g_loot = 0; g_wanted = 0; vibe(15);
                line("WE ARE SO GOOD AT THIS.", 3);
                s_job = JOB_NONE; s_job_t = 45;
                save_game();
            }
        }
        if (g_loot == 0 && s_job == JOB_LOOT) { s_job = JOB_NONE; s_job_t = 40; }   /* busted: gone */
        break;
    }
    if ((s_job == JOB_RUN || s_job == JOB_LOOT) && g_loot == 0 && g_wanted == 0 && s_job != JOB_LOOT) { s_job = JOB_NONE; s_job_t = 40; }
}

/* ---- a fight: they've got your back. On foot they shoot at whoever's
 * shooting at you; riding with you they lean out at the police */
static const char *const L_FIGHT[] = { "I GOT HIM!", "BEHIND YOU!", "RELOADING! KIDDING.", "THIS IS SO ROMANTIC." };
static void partner_fight(float dt) {
    if (P.aim_t > 0) P.aim_t -= dt;
    if (P.fire_cd > 0) { P.fire_cd -= dt; return; }
    if (P.mode != M_WITH && P.mode != M_RUN) return;
    float tx, tz;
    if (P.car < 0) {
        int t = peds_hostile_target(P.x, P.z, 26.0f, &tx, &tz);
        if (t < 0) return;
        P.yaw = atan2f(tx - P.x, tz - P.z); P.speed = 0; P.aim_t = 0.6f;
        P.fire_cd = 0.8f + (pick(10) * 0.05f);
        weapons_partner_shot(P.x, P.z, tx, tz);
        if (pick(100) < 42 && peds_damage(t, 1.2f, sinf(P.yaw), cosf(P.yaw)) && !pick(3)) SAY(L_FIGHT);
    } else if (P.car == g_pc && !g_onfoot && g_wanted >= 2) {
        /* out of the passenger window at the nearest unit */
        int best = -1; float bd = 22.0f * 22.0f;
        for (int i = 0; i < NCAR; i++) {
            Car *k = &g_car[i];
            if (!k->alive || !k->police || k->wreck) continue;
            float d = dist2(k->x, k->z, P.x, P.z);
            if (d < bd) { bd = d; best = i; }
        }
        if (best < 0) {
            int t = peds_hostile_target(P.x, P.z, 20.0f, &tx, &tz);
            if (t < 0) return;
            P.fire_cd = 1.0f;
            weapons_partner_shot(P.x, P.z, tx, tz);
            if (pick(100) < 35) peds_damage(t, 1.2f, 0, 0);
            return;
        }
        P.fire_cd = 1.1f + (pick(10) * 0.05f);
        weapons_partner_shot(P.x, P.z, g_car[best].x, g_car[best].z);
        if (pick(100) < 55 && vehicles_damage(best, 1.0f)) { vehicles_queue_boom(best); SAY(L_FIGHT); }
    }
}

void couple_update(float dt) {
#ifdef MOTE_HOST
    { static int fr; if (getenv("GT6_DBG") && ++fr % 15 == 0) fprintf(stderr, "P mode %d car %d (%.1f %.1f) trav %d me %d onfoot %d you (%.1f %.1f) vibe %.0f job %d role %d\n",
        P.mode, P.car, P.x / TILE, P.z / TILE, P.travelling, g_me, g_onfoot, you_x() / TILE, you_z() / TILE, g_vibe, s_job, s_role_me); }
#endif
    float fx = you_x(), fz = you_z();
    partner_update(dt);
    partner_fight(dt);
    int tog = couple_together();
    if (tog) vibe((g_vibe < 75 ? 0.25f : 0.05f) * dt);
    else if (g_vibe > 30) vibe(-0.05f * dt);                     /* apart for a long time: it drifts down */
    s_line_t -= dt; s_quiet += dt;
    if (s_quiet > 25.0f && tog) {
        if (g_vibe < 25) SAY(L_LOW); else if (g_vibe > 70) SAY(L_HAPPY);
        s_quiet = 0;
    }
    static int was_wanted;
    if (g_wanted > 0 && !was_wanted) couple_event(EV_WANTED);
    was_wanted = g_wanted > 0;

    /* ---- dates: turn up together, stopped, and it happens */
    float my_speed = g_onfoot ? 0 : fabsf(g_car[g_pc].speed);
    for (int i = 0; i < NDATE && s_act == ACT_NONE && s_job != JOB_RUN; i++) {
        DateSpot *s = &s_date[i];
        if (s->cool > 0) { s->cool -= dt; continue; }
        if (dist2(s->x, s->z, fx, fz) > 7 * 7 || my_speed > 2.0f) continue;
        if (!tog) { line("", 0); s->cool = 8; phone_text(NAME[g_me ^ 1], "A DATE WITHOUT ME? RUDE. TEXT ME TO MEET UP."); continue; }
        float tod = g_tod - floorf(g_tod);
        if (s->when == 1 && (tod < 0.36f || tod > 0.62f)) { line("COME BACK AT SUNSET.", 3); s->cool = 20; continue; }
        if (s->when == 2 && world_night() < 0.5f) { line("IT'S A NIGHT CLUB. AT NIGHT.", 3); s->cool = 20; continue; }
        if (g_cash < s->cost) { line("CARD DECLINED. SMOOTH.", 3); vibe(-5); s->cool = 30; continue; }
        g_cash -= s->cost;
        s->cool = 180;
        if (i == DATE_GOLF) { minigolf_start(); break; }
        if (i == DATE_JETSKI) { jetski_start(s->x, s->z); break; }
        vibe(25);
        static char cap[80]; snprintf(cap, sizeof cap, "DATE: %s", s->name);
        say(cap, 4.0f, MOTE_RGB565(255, 140, 200));
        line(s->scene, 4.5f);
        save_game();
    }
    /* ---- the jet ski run */
    if (s_act == ACT_JETSKI) {
        s_act_t -= dt;
        if (s_buoy < s_nbuoy && dist2(s_buoy_x[s_buoy], s_buoy_z[s_buoy], fx, fz) < 7 * 7) {
            s_buoy++;
            static char cap[24]; snprintf(cap, sizeof cap, "BUOY %d/%d", s_buoy, s_nbuoy);
            say(cap, 1.0f, MOTE_RGB565(80, 230, 255));
        }
        if (s_buoy >= s_nbuoy) jetski_end(1);
        else if (s_act_t <= 0 || !g_car[s_act_jet].alive) jetski_end(0);
    }
    job_update(dt);
}

/* where the arrow points */
static int objective(float *x, float *z, uint16_t *col) {
    float fx = you_x(), fz = you_z();
    if (s_act == ACT_JETSKI && s_buoy < s_nbuoy) { *x = s_buoy_x[s_buoy]; *z = s_buoy_z[s_buoy]; *col = MOTE_RGB565(80, 230, 255); return 1; }
    if (s_job == JOB_OFFERED) {
        /* your role's spot (or the nearer of the two until you pick one) */
        *x = s_in_x; *z = s_in_z; *col = MOTE_RGB565(255, 80, 80); return 1;
    }
    if (s_job == JOB_RUN && s_role_me == 0 && s_wheels_car >= 0) { *x = g_car[s_wheels_car].x; *z = g_car[s_wheels_car].z; *col = MOTE_RGB565(255, 160, 60); return 1; }
    if (s_job == JOB_LOOT && s_nsafe) {
        int b = 0; float bd = 1e18f;
        for (int i = 0; i < s_nsafe; i++) { float d = dist2(s_safe_x[i], s_safe_z[i], fx, fz); if (d < bd) { bd = d; b = i; } }
        *x = s_safe_x[b]; *z = s_safe_z[b]; *col = MOTE_RGB565(250, 220, 60); return 1;
    }
    if (P.mode == M_LIFE && s_job == JOB_NONE && s_act == ACT_NONE && !P.travelling) { *x = P.x; *z = P.z; *col = g_me ? MOTE_RGB565(90, 220, 240) : MOTE_RGB565(255, 140, 200); return 1; }
    return 0;
}

int couple_markers(float *x, float *z, uint16_t *col, int max) {
    int n = 0;
    float ox, oz; uint16_t oc;
    if (objective(&ox, &oz, &oc) && n < max) { x[n] = ox; z[n] = oz; col[n] = oc; n++; }
    for (int i = 0; i < NDATE && n < max; i++) { x[n] = s_date[i].x; z[n] = s_date[i].z; col[n] = MOTE_RGB565(255, 120, 200); n++; }
    for (int i = 0; i < s_nsafe && n < max; i++) { x[n] = s_safe_x[i]; z[n] = s_safe_z[i]; col[n] = MOTE_RGB565(250, 220, 60); n++; }
    if (n < max) { x[n] = P.car >= 0 ? g_car[P.car].x : P.x; z[n] = P.car >= 0 ? g_car[P.car].z : P.z; col[n] = MOTE_RGB565(80, 230, 255); n++; }
    return n;
}

void couple_beacon(float x, float z, int cell, Vec3 cam) {
    if (dist2(x, z, cam.x, cam.z) > 170 * 170) return;
    float gy = world_height(x, z);
    float ph = (float)((g_api->micros() / 1000) % 2000) / 2000.0f;
    for (int k = 0; k < 6; k++) world_glow(v3(x, gy + 0.6f + k * 1.6f + ph * 1.6f, z), cell, 1.3f - k * 0.12f);
    for (int k = 0; k < 8; k++) { float a = k * 0.785f + ph * 6.28f; world_glow(v3(x + cosf(a) * 2.2f, gy + 0.15f, z + sinf(a) * 2.2f), cell, 0.8f); }
}

void couple_draw(Vec3 cam, Vec3 fwd) {
    (void)fwd;
    /* you in the car, with your partner beside you if they're riding along */
    if (!g_onfoot && g_car[g_pc].alive) {
        int through = !vehicles_open_top(g_pc) && g_cam_tilt < 0.45f;
        if (vehicles_open_top(g_pc) || through) {
            peds_draw_seated(LOOK[g_me], vehicles_seat(g_pc, 0), g_car[g_pc].yaw, cam, through);
            if (P.car == g_pc) peds_draw_seated(LOOK[g_me ^ 1], vehicles_seat(g_pc, 1), g_car[g_pc].yaw, cam, through);
        }
    }
    if (P.car >= 0 && P.car != (g_onfoot ? -1 : g_pc) && g_car[P.car].alive) {
        int through = !vehicles_open_top(P.car) && g_cam_tilt < 0.45f;
        if (vehicles_open_top(P.car) || through) peds_draw_seated(LOOK[g_me ^ 1], vehicles_seat(P.car, 0), g_car[P.car].yaw, cam, through);
    }
    /* the partner on foot (not while off driving, or inside a job) */
    if (P.car < 0 && !P.travelling && !(s_job == JOB_INSIDE && s_role_me == 1) && dist2(P.x, P.z, cam.x, cam.z) < 140 * 140) {
        int lying = P.mode == M_LIFE && P.place >= 0 && s_place[P.place].lie;
        peds_draw_one(LOOK[g_me ^ 1], P.x, P.z, P.yaw, P.anim, lying ? POSE_SUNBATHE : P.aim_t > 0 ? POSE_AIM : P.speed > 3.5f ? POSE_RUN : POSE_WALK, cam);
        world_shadow(v3(P.x, world_height(P.x, P.z), P.z), v3(0.45f, 0, 0), v3(0, 0, 0.45f));
    }
    /* markers */
    if (s_job == JOB_OFFERED) couple_beacon(s_in_x, s_in_z, 4, cam);
    if (s_job == JOB_LOOT) for (int i = 0; i < s_nsafe; i++) couple_beacon(s_safe_x[i], s_safe_z[i], 5, cam);
    if (s_act == ACT_JETSKI) {
        for (int k = s_buoy; k < s_nbuoy; k++) couple_beacon(s_buoy_x[k], s_buoy_z[k], k == s_buoy ? 2 : 0, cam);
    } else for (int i = 0; i < NDATE; i++) if (s_date[i].cool <= 0) couple_beacon(s_date[i].x, s_date[i].z, 1, cam);
}

int couple_look(void) { return LOOK[g_me]; }
int couple_talking(void) { return s_line_t > 0 && s_line && *s_line; }

/* word-wrapped text; with fb NULL it only counts the lines it would take */
static int text_wrap(uint16_t *fb, const char *s, int x, int y, int cols, uint16_t col) {
    char buf[24]; int lines = 0;
    while (*s) {
        int n = (int)strlen(s), cut = n;
        if (n > cols) { cut = cols; while (cut > 0 && s[cut] != ' ') cut--; if (cut == 0) cut = cols; }
        memcpy(buf, s, (size_t)cut); buf[cut] = 0;
        if (fb) g_api->text(fb, buf, x, y, col);
        s += cut; while (*s == ' ') s++;
        y += 8; lines++;
    }
    return lines;
}

/* where your partner is, in a few words */
static const char *partner_status(char *b, int n) {
    if (P.mode == M_WITH) return "WITH YOU";
    if (P.mode == M_MEET) { snprintf(b, n, "ON THE WAY %dM", (int)sqrtf(dist2(P.x, P.z, you_x(), you_z()))); return b; }
    if (P.mode == M_JOB || P.mode == M_RUN) return "ON THE JOB";
    if (P.travelling) return "DRIVING";
    return P.place >= 0 ? s_place[P.place].name : world_place_name(P.x, P.z);
}

void couple_overlay(uint16_t *fb) {
    uint16_t pink = MOTE_RGB565(255, 110, 180), dim = MOTE_RGB565(70, 50, 80);
    g_api->text(fb, NAME[g_me], 3, 2, g_me ? MOTE_RGB565(255, 140, 200) : MOTE_RGB565(90, 220, 240));
    int bx = 3, by = 11, bw = 30;
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < bw; x++) fb[(by + y) * 128 + bx + x] = x < (int)(g_vibe * bw / 100) ? pink : dim;
    static const uint8_t HEART[5] = { 0x0A, 0x1F, 0x1F, 0x0E, 0x04 };
    for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) if (HEART[y] & (16 >> x)) fb[(by - 1 + y) * 128 + bx + bw + 2 + x] = pink;
    char st[24], sb[24];
    snprintf(sb, sizeof sb, "%c: %s", NAME[g_me ^ 1][0], partner_status(st, sizeof st));
    g_api->text(fb, sb, 3, 18, g_me ? MOTE_RGB565(90, 220, 240) : MOTE_RGB565(255, 140, 200));
    int yy = 26;
    if (s_act == ACT_JETSKI) {
        char b[20]; snprintf(b, sizeof b, "TIME %d", (int)s_act_t + 1);
        g_api->text(fb, b, 3, yy, s_act_t < 15 ? MOTE_RGB565(255, 90, 90) : MOTE_RGB565(120, 230, 255)); yy += 8;
    }
    if (g_loot > 0) { char b[20]; snprintf(b, sizeof b, "LOOT $%d", g_loot); g_api->text(fb, b, 3, yy, MOTE_RGB565(255, 220, 90)); yy += 8; }
    if (s_job == JOB_OFFERED && s_role_me >= 0)
        g_api->text(fb, s_role_me ? "YOU: WHEELS" : "YOU: GO IN", 3, yy, MOTE_RGB565(255, 200, 120));
    else if (s_job == JOB_OFFERED) g_api->text(fb, "JOB: ON FOOT=IN", 3, yy, MOTE_RGB565(255, 200, 120));
    /* the arrow to where you're going */
    float ox, oz; uint16_t oc;
    if (!s_sw && objective(&ox, &oz, &oc)) {
        float fx = you_x(), fz = you_z();
        float cyaw = atan2f(fx - g_cam.x, fz - g_cam.z);
        float a = wrap_pi(atan2f(ox - fx, oz - fz) - cyaw);
        int cx = 64, cy = 26;
        float sx = sinf(a), sy = -cosf(a);
        for (int k = -5; k <= 5; k++)
            for (int w = -3; w <= 3; w++) {
                if (abs(w) > (5 - k) / 2) continue;
                int px = cx + (int)(sx * k + -sy * w), py = cy + (int)(sy * k + sx * w);
                if (px >= 0 && px < 128 && py >= 0 && py < 128) fb[py * 128 + px] = oc;
            }
        char b[12]; int dm = (int)sqrtf(dist2(ox, oz, fx, fz));
        snprintf(b, sizeof b, "%dM", dm);
        g_api->text(fb, b, 64 - 3 * (int)strlen(b), 34, oc);
    }
    if (s_sw) mote_ftextc(g_api, fb, g_fmed, 64, 100, MOTE_RGB565(255, 230, 255), NAME[g_me ^ 1]);
    /* what your partner's saying: subtitles along the bottom, clear of the speedo */
    if (s_line_t > 0 && s_line && *s_line) {
        char who[8]; snprintf(who, sizeof who, "%s:", NAME[s_line_who]);
        int lines = text_wrap(NULL, s_line, 0, 0, 16, 0);
        int y0 = 126 - lines * 8;
        for (int y = y0 - 10; y < 128; y++) for (int x = 0; x < 100; x++) { uint16_t c = fb[y * 128 + x]; fb[y * 128 + x] = (uint16_t)((c >> 1) & 0x7BEF); }
        g_api->text(fb, who, 3, y0 - 9, s_line_who ? MOTE_RGB565(255, 140, 200) : MOTE_RGB565(90, 220, 240));
        text_wrap(fb, s_line, 3, y0, 16, MOTE_RGB565(250, 250, 250));
    }
}

const char *couple_caption(int *hype) {
    static char cap[64];
    const char *place = world_place_name(you_x(), you_z());
    int tog = couple_together();
    float spd = g_onfoot ? 0 : fabsf(g_car[g_pc].speed) * 2.237f;
    if (g_wanted >= 3) { snprintf(cap, sizeof cap, "%d STARS IN %s LOL #CHASE", g_wanted, place); *hype = 9; }
    else if (g_loot > 0) { snprintf(cap, sizeof cap, "JUST GOT PAID. DON'T ASK. #%s", place); *hype = 8; }
    else if (spd > 60) { snprintf(cap, sizeof cap, "%d MPH THROUGH %s #SENDIT", (int)spd, place); *hype = 7; }
    else if (tog && g_vibe > 70) { snprintf(cap, sizeof cap, "ME + %s IN %s <3 #COUPLEGOALS", NAME[g_me ^ 1], place); *hype = 6; }
    else if (world_night() > 0.5f) { snprintf(cap, sizeof cap, "%s AFTER DARK #NEON", place); *hype = 4; }
    else { snprintf(cap, sizeof cap, "VIBES IN %s #KEYSLIFE", place); *hype = 3; }
    if (g_wanted >= 1 && g_wanted < 3) *hype += 1;
    return cap;
}
