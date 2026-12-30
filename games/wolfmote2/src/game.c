/*
 * Grimhold 3D (was WolfMote 2; the folder keeps that name) - a first-person shooter on the Mote engine.
 *
 * Drawn entirely by the built-in engine (no render_band):
 *   · WALLS + DOORS are textured cube meshes (ABI v35: Mesh.texture + face_uvs),
 *     drawn through scene_add_object with perspective-correct sampling.
 *   · ENEMIES, PICKUPS and SCENERY are 3D billboards (ABI v33) — camera-facing,
 *     depth-tested, colour-keyed sprites.
 *   · The GUN viewmodel + muzzle flash are 2D blit_ex sprites (ABI v34); the
 *     flash and the lamp glow use additive blend.
 *   · FLOOR + CEILING come from a set_background_cb band pass (ABI v26).
 *   · SOUND is synthesised from tiny MoteSfx recipes baked at load.
 *
 * Levels are hand-authored TEXT MAPS (see LV0..LV2) — open them right here and
 * edit the layout; every sprite/texture/sound is an editable file under assets/
 * and src/*.sfx.h, tweakable in the Studio.
 *
 * Controls: UP/DOWN move · LEFT/RIGHT turn · LB/RB strafe · A fire ·
 *           B open door (or restart on the end screen) · hold MENU 3s = menu
 */
#include "mote_api.h"
#include "mote_build.h"
#include "unpack.inc"
#include "art.h"          /* all pictures, packed by design/make_art.py from design/art */
#include <math.h>
#ifdef MOTE_HOST
#include <stdlib.h>     /* getenv: MOTE_WOLF_ATEXIT test hook */
#include <stdio.h>
#endif
#include <string.h>

MOTE_GAME_MODULE();
#include "sound.inc"
static int gun_sound(int w) { static const uint8_t S[9]={S_KNIFE,S_PISTOL,S_AUTO,S_SHOTGUN,S_DOUBLE,S_AUTO,S_FIRE,S_CANNON,S_PLASMA}; return S[w<0||w>8?1:w]; }

/* Engine UI fonts (ABI v47): READ 1.66x headers/CTAs, MED 1.5x labels/menu. */
static const MoteFont *g_fmed, *g_fread;
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

/* ============================================================ text maps ==== */

/* ============================================================== world ====== */
#define MAXW 32
#define MAXH 26
static uint8_t g_wall[MAXH][MAXW];   /* 0 open · 1 brick · 2 stone · 3 door */
static uint8_t g_block[MAXH][MAXW];  /* static blockers (walls + solid props) */
static int8_t  g_doorid[MAXH][MAXW]; /* door index for a door cell, else -1 */
static int     MW, MH;

/* ============================================================ entities ===== */
#define MAX_EN 24
#define MAX_PK 32
#define MAX_SC 48
#define MAX_DR 20

enum { EN_GUARD, EN_BRUTE, EN_RUSH, EN_CMDO, EN_BOSS };
typedef struct { float x,z; int type, hp, alive; float firecd, fireanim, hitflash; float stag; int alerted; float relot; float deadt; int seen; float mt, gx, gz, hx, hz; int8_t ph, side; int lhp; } Enemy;
enum { PK_AMMO, PK_HEALTH, PK_WEAPON, PK_KEY, PK_TREAS, PK_AMMO2, PK_HEALTH2, PK_KEY2,
       PK_FUEL, PK_BALLS, PK_CELLS };
typedef struct { float x,z; int type, taken, variant; } Pickup;
enum { SC_BARREL, SC_LAMP, SC_PILLAR, SC_PLANT, SC_WBARREL, SC_PILLAR2, SC_CRATES,
       SC_HANGLAMP, SC_TORCH, SC_CANDLE, SC_SKULL, SC_KNIGHT, SC_BANNER };
/* per-type: sheet cell, centre height, world height, glow lamp? */
static const struct { uint8_t cell; float y, wh; uint8_t glow; } SCP[13] = {
    {13, 0.30f, 0.60f, 0},   /* steel barrel */
    {18, 0.42f, 0.84f, 1},   /* lamp post    */
    {11, 0.50f, 1.00f, 0},   /* pillar       */
    {20, 0.28f, 0.56f, 0},   /* potted plant */
    {14, 0.30f, 0.60f, 0},   /* wooden barrel*/
    {12, 0.50f, 1.00f, 0},   /* cracked pillar */
    {15, 0.34f, 0.68f, 0},   /* crate stack  */
    {16, 0.72f, 0.56f, 1},   /* hanging lamp (from the ceiling) */
    {17, 0.58f, 0.55f, 1},   /* wall torch (WALL-mounted)       */
    {19, 0.34f, 0.68f, 1},   /* candelabra   */
    {21, 0.18f, 0.36f, 0},   /* skull pile   */
    {22, 0.44f, 0.88f, 0},   /* knight statue*/
    {23, 0.55f, 0.90f, 0},   /* war banner (WALL-mounted)       */
};
typedef struct { float x,z; int type; } Scenery;
typedef struct { int ix,iz; float open; int want; float closet; int isexit, issilver, link; } Door;

static Enemy   g_en[MAX_EN]; static int g_nen;
static Pickup  g_pk[MAX_PK]; static int g_npk;
static Scenery g_sc[MAX_SC]; static int g_nsc;
static Door    g_dr[MAX_DR]; static int g_ndr;
static float   g_ex, g_ez;   /* exit cell centre */
typedef struct { float x,z,t; } Corpse;
static void add_boom(float x,float z,int big);            /* fx.inc: explosion, or a spark in the open */
static void add_shot(float ax,float ay,float az,float bx,float by,float bz,int en);
static void blood(float x,float z,float dx,float dz,int much);
static Corpse  g_co[24]; static int g_nco;
typedef struct { int ix,iz,dx,dz,steps,active; float t; } PushWall;  /* one secret at a time */
static PushWall g_pw;
static int     has_key, has_silver;
static float   g_desct;
static int     g_diff = 1;         /* 0 easy · 1 normal · 2 hard */
static int     fl_kills, fl_kills_tot, fl_treas, fl_treas_tot, fl_secrets;
static float   fl_time;
static char    g_msg[24];
static int     best_floor, best_score;
static int     g_exi, g_ezi; /* exit door cell */

/* ============================================================== player ===== */
static float px, pz, yaw;
static int   health, score, level;
static uint8_t owned[9];                  /* which weapons you carry */
static int   g_am[4];                     /* bullets · fuel · cannonballs · cells */
static int   g_showmap, g_pmoving;
static float g_time;
static float g_etx[MAX_EN], g_etz[MAX_EN]; static uint8_t g_ego[MAX_EN];      /* the cell an enemy is walking to */
static float g_dmgdir, g_dmgt;    /* damage direction indicator */
static uint8_t g_seen[MAXH][MAXW];
static int8_t  g_pgrid[MAXH][MAXW];  /* prop index+1 per cell (0 = none): sight + bullet occlusion */
static float gun_cd, muzzle, walk_t, hurt, msg_t;
static int   cur_w;                       /* index into WPN[] */
static int   state;                       /* 0 play · 1 win · 2 dead */
#define ST_PLAY    0
#define ST_WIN     1
#define ST_DEAD    2
#define ST_DEBRIEF 3
#define ST_DESCEND 4
#define ST_TITLE   5
#define ST_DMLINK  6     /* 2P deathmatch: waiting for the cable/peer */

/* weapon table — the ORIGINAL trio keeps its slots and art; the new arsenal joins it.
 * pool: -1 melee, 0 bullets, 1 fuel, 2 cannonballs, 3 cells · proj -1 = hitscan */
static const struct { int dmg; float cd; int autofire; int pellets; int pool; int proj; } WPN[9] = {
    { 45, 0.45f,  0, 1, -1, -1 },   /* always carried */
    { 34, 0.30f,  0, 1,  0, -1 },
    { 20, 0.12f,  1, 1,  0, -1 },
    { 23, 0.85f,  0, 5,  0, -1 },
    { 23, 1.30f,  0, 8,  0, -1 },   /* both barrels */
    { 20, 0.085f, 1, 1,  0, -1 },
    { 20, 0.20f,  1, 1,  1,  0 },   /* rapid FIREBALLS + splash */
    {120, 1.15f,  0, 1,  2,  1 },
    { 28, 0.14f,  1, 1,  3,  2 },
};
static int grndi(int n);   /* level-gen RNG, defined below */
/* WEIGHTED weapon drop: every unowned gun can appear on every floor. The ladder
 * SMG<SHOT<DBL<CHAIN<FIRE<CANN<PLAS peaks near the current depth, with a floor of
 * 4 so even a cannon can (rarely) drop on floor 1. Returns -1 when all owned. */
static int pick_weapon(int fl){
    int wt[7], wsum=0;
    for (int k=0;k<7;k++){
        if (owned[2+k]) { wt[k]=0; continue; }
        float d = k - fl*0.9f;
        int w = (int)(100.0f/(1.0f+d*d));
        if (w<4) w=4;
        wt[k]=w; wsum+=w;
    }
    if (!wsum) return -1;
    int r=grndi(wsum);
    for (int k=0;k<7;k++){ r-=wt[k]; if (r<0) return 2+k; }
    return -1;
}
static int guns_left(void){ for (int k=2;k<9;k++) if (!owned[k]) return 1; return 0; }
/* live projectiles (fireballs / cannonballs / plasma bolts) */
typedef struct { float x,z,dx,dz,life; int kind, live; } Proj;
static Proj g_pr[12];
static void add_proj(float x,float z,float dx,float dz,int kind){
    for (int i=0;i<12;i++) if (!g_pr[i].live){
        g_pr[i]=(Proj){x,z,dx,dz, 2.2f, kind, 1}; return; }
}

/* ====================================================== 2P DEATHMATCH ======
 * Same dungeon on both units (the hello's nonce winner rolls the seed and
 * sends it), no monsters, weapons/supplies respawn, first to 10 frags.
 * Each side simulates only ITS OWN player and streams a small state packet;
 * hits are decided by the SHOOTER against the replicated avatar and applied
 * by the VICTIM ('D' events — victim-authoritative health).
 *
 * wire (after 0xA5): 'H' proto nonce16 · 'S' seed32 · 'P' x16 z16 yaw8 wpn8
 * flags8 hp8 (~15 Hz; doubles as the keepalive) · 'F' wpn (fire visual) ·
 * 'D' dmg · 'K' (I died) · 'O' door · 'T' pickup idx · 'Q' quit ·
 * 'L' id x16 z16 mask8 (victim died: dropped its guns as a loot bag) ·
 * 'G' id (someone grabbed loot bag id) */
#define DM_PROTO   1
#define DM_FRAGS   10

static float dist_gain(float d, float lo, float hi);
static int   los(float x0, float z0, float x1, float z1);
static int      g_dm;                       /* deathmatch session active */
static uint16_t dm_my_nonce, dm_peer_nonce;
static int      dm_sent_hello, dm_got_hello, dm_started;
static float    dm_hello_t;
static uint32_t dm_seed;
static float    dm_send_t, dm_rx_age;       /* state pacing · keepalive age */
static float    rp_x, rp_z, rp_yaw;         /* remote avatar: replicated target */
static float    rp_dx2, rp_dz2;             /* smoothed display position */
static int      rp_w, rp_hp, rp_moving;
static float    rp_fire_t, rp_hit_t, rp_anim;
static int      dm_frags, dm_peer_frags, dm_end;   /* end: 1 win 2 lose 3 link lost */
static int      g_tsel;                     /* title cursor: 0-2 difficulty · 3 = deathmatch */
static float    dm_dead_t, dm_spawnx, dm_spawnz;
static float    g_pkt[MAX_PK];              /* DM pickup respawn timers */
static uint8_t  dm_msg[16]; static int dm_msg_len;

/* Loot bags: on death you DROP your carried guns where you fell (and respawn
 * with knife+pistol) — either player can walk over the bag to claim the lot.
 * Victim-authoritative like damage: the victim spawns the bag on both units
 * ('L'), a grab replicates by bag id ('G'). Ids are unique per owner (bit 7 =
 * nonce winner), so simultaneous deaths can't collide. */
#define MAX_DROP 8
typedef struct { float x,z; uint8_t id, mask, live; } Drop;   /* mask bit k-2 = gun k */
static Drop    dm_drop[MAX_DROP];
static uint8_t dm_drop_seq;
static void dm_drop_add(uint8_t id, float x, float z, uint8_t mask){
    int sl=0;
    for (int i=0;i<MAX_DROP;i++) if (!dm_drop[i].live){ sl=i; break; }
    dm_drop[sl]=(Drop){x,z,id,mask,1};
}
static int dm_drop_best(uint8_t mask){          /* biggest gun in the bag (for the art) */
    for (int k=8;k>=2;k--) if (mask&(1u<<(k-2))) return k;
    return 2;
}
static uint8_t  dm_reach[MAXH][MAXW];       /* cells reachable from the map spawn.
    Generated floors contain SEALED pockets (secret push-wall stashes, secret leaf
    rooms) that only open by pushing — which DM disables. Nobody may ever spawn
    in one, and no supplies should hide there. Doors count as passable. */
static void dm_build_reach(int sx, int sz){
    static short qx[MAXW*MAXH], qz[MAXW*MAXH];
    memset(dm_reach, 0, sizeof dm_reach);
    if (sx<0||sz<0||sx>=MW||sz>=MH) return;
    int head=0, tail=0;
    qx[0]=(short)sx; qz[0]=(short)sz; tail=1; dm_reach[sz][sx]=1;
    while (head<tail){
        int x=qx[head], z=qz[head]; head++;
        static const int DX[4]={1,-1,0,0}, DZ[4]={0,0,1,-1};
        for (int k=0;k<4;k++){
            int nx=x+DX[k], nz=z+DZ[k];
            if (nx<0||nz<0||nx>=MW||nz>=MH||dm_reach[nz][nx]) continue;
            if (g_wall[nz][nx]!=0 && g_wall[nz][nx]!=3) continue;   /* walls + secrets seal */
            if (g_block[nz][nx] && g_wall[nz][nx]!=3) continue;     /* (doors open in DM) */
            dm_reach[nz][nx]=1; qx[tail]=(short)nx; qz[tail]=(short)nz; tail++;
        }
    }
}

static void dm_send(const void *b, int n){ mote->link_send(b, n); }
static void dm_send_hello(void){
    uint8_t m[5]={0xA5,'H',DM_PROTO,(uint8_t)dm_my_nonce,(uint8_t)(dm_my_nonce>>8)};
    dm_send(m,5);
}
static void dm_send_state(void){
    int16_t x=(int16_t)(px*256.0f), z=(int16_t)(pz*256.0f);
    uint8_t m[10]={0xA5,'P',(uint8_t)x,(uint8_t)(x>>8),(uint8_t)z,(uint8_t)(z>>8),
                   (uint8_t)(int8_t)(yaw*40.5845f),(uint8_t)cur_w,
                   (uint8_t)((g_pmoving?1:0)|(dm_dead_t>0?2:0)),(uint8_t)(health<0?0:health)};
    dm_send(m,10);
}
static void dm_send1(uint8_t t){ uint8_t m[2]={0xA5,t}; dm_send(m,2); }
static void dm_send2(uint8_t t, uint8_t v){ uint8_t m[3]={0xA5,t,v}; dm_send(m,3); }
static void dm_die(void);                   /* fwd: local death (defined below) */

static void dm_handle(const uint8_t *m){
    switch (m[1]) {
        case 'H': dm_got_hello=1; dm_peer_nonce=(uint16_t)(m[2+1]|(m[4]<<8)); break;
        case 'S': dm_seed=(uint32_t)m[2]|((uint32_t)m[3]<<8)|((uint32_t)m[4]<<16)|((uint32_t)m[5]<<24);
                  dm_started=2; break;      /* the peer rolled it — start */
        case 'P': {
            int16_t x=(int16_t)(m[2]|(m[3]<<8)), z=(int16_t)(m[4]|(m[5]<<8));
            rp_x=x/256.0f; rp_z=z/256.0f; rp_yaw=(int8_t)m[6]/40.5845f;
            rp_w=m[7]; rp_moving=m[8]&1; rp_hp=(m[8]&2)?0:m[9];
            dm_rx_age=0;
        } break;
        case 'F': rp_fire_t=0.22f;
                  { float d=sqrtf((rp_x-px)*(rp_x-px)+(rp_z-pz)*(rp_z-pz));
                    play(gun_sound(m[2]),
                         dist_gain(d,0.10f,0.5f)); }
                  break;
        case 'D': if (dm_dead_t<=0 && !dm_end){
                      health -= m[2]; hurt=0.22f;
                      g_dmgdir=atan2f(rp_x-px, rp_z-pz); g_dmgt=0.30f;
                      add_shot(rp_x,0.45f,rp_z, px,0.45f,pz, 1);
                      play(S_HURT,0.8f);
                      if (health<=0){ health=0; dm_die(); }
                  } break;
        case 'K': dm_frags++; rp_hit_t=0.3f;
                  if (g_nco<24) g_co[g_nco++]=(Corpse){rp_x,rp_z};
                  play(S_DEATH,0.8f);
                  if (dm_frags>=DM_FRAGS && !dm_end) dm_end=1;
                  break;
        case 'O': { int id=m[2]; if (id<g_ndr && !g_dr[id].want){ g_dr[id].want=1; g_dr[id].closet=3.0f; } } break;
        case 'T': { int i=m[2]; if (i<g_npk && !g_pk[i].taken){ g_pk[i].taken=1; g_pkt[i]=22.0f; } } break;
        case 'L': { int16_t x=(int16_t)(m[3]|(m[4]<<8)), z=(int16_t)(m[5]|(m[6]<<8));
                    dm_drop_add(m[2], x/256.0f, z/256.0f, m[7]); } break;
        case 'G': for (int i=0;i<MAX_DROP;i++)
                      if (dm_drop[i].live && dm_drop[i].id==m[2]) dm_drop[i].live=0;
                  break;
        case 'Q': if (!dm_end) dm_end=3; break;
    }
}
static void dm_poll(void){
    uint8_t chunk[48]; int n;
    while ((n=mote->link_recv(chunk,(int)sizeof chunk))>0){
        for (int i=0;i<n;i++){
            uint8_t b=chunk[i];
            if (dm_msg_len==0){ if (b==0xA5) dm_msg[dm_msg_len++]=b; continue; }
            dm_msg[dm_msg_len++]=b;
            int t=dm_msg[1];
            int want = t=='P'?10 : t=='L'?8 : t=='S'?6 : t=='H'?5
                     : (t=='F'||t=='D'||t=='O'||t=='T'||t=='G')?3
                     : (t=='K'||t=='Q')?2 : -1;
            if (want<0){ dm_msg_len=0; continue; }
            if (dm_msg_len<want) continue;
            dm_msg_len=0; dm_handle(dm_msg);
        }
    }
}
/* shooter-side avatar test: does a shot from (px,pz) along jyaw hit the peer? */
static int dm_shot_hits(float jyaw, float cone, float maxd, float *out_d){
    if (rp_hp<=0) return 0;
    float dx=rp_x-px, dz=rp_z-pz, d=sqrtf(dx*dx+dz*dz);
    if (d<0.001f || d>maxd) return 0;
    if ((dx*sinf(jyaw)+dz*cosf(jyaw))/d < cone) return 0;
    if (!los(px,pz,rp_x,rp_z)) return 0;
    if (out_d) *out_d=d;
    return 1;
}

/* ---- baked sounds ---- */

/* ============================================================ helpers ====== */
static inline int is_blocked(int ix, int iz) {
    if (ix < 0 || iz < 0 || ix >= MW || iz >= MH) return 1;
    if (g_block[iz][ix]) return 1;
    if (g_wall[iz][ix] == 3) {                       /* door: blocks until open */
        int id = g_doorid[iz][ix];
        if (id >= 0 && g_dr[id].open > 0.5f) return 0;
        return 1;
    }
    return 0;
}
static int pickup_at(int ix, int iz){
    for (int i=0;i<g_npk;i++)
        if (!g_pk[i].taken && (int)g_pk[i].x==ix && (int)g_pk[i].z==iz) return 1;
    return 0;
}
static int prop_hits(float x, float z, float r) {   /* solid props are CIRCLES, not cells —
                                                        you can slip past a statue in a doorway */
    for (int i=0;i<g_nsc;i++){
        int t=g_sc[i].type; float pr;
        if      (t==SC_PILLAR||t==SC_PILLAR2) pr=0.30f;
        else if (t==SC_CRATES)                pr=0.36f;
        else if (t==SC_KNIGHT)                pr=0.26f;
        else if (t==SC_BARREL||t==SC_WBARREL) pr=0.24f;
        else continue;                                   /* dressing: walk-through */
        float dx=g_sc[i].x-x, dz=g_sc[i].z-z;
        if (dx*dx+dz*dz < (pr+r)*(pr+r)) return 1;
    }
    return 0;
}
static int can_stand(float x, float z) {
    const float r = 0.24f;
    if (prop_hits(x, z, r)) return 0;
    return !is_blocked((int)(x-r),(int)(z-r)) && !is_blocked((int)(x+r),(int)(z-r))
        && !is_blocked((int)(x-r),(int)(z+r)) && !is_blocked((int)(x+r),(int)(z+r));
}
static int prop_tall(int type){
    return type==SC_PILLAR||type==SC_PILLAR2||type==SC_CRATES||type==SC_KNIGHT;
}
static int los(float x0, float z0, float x1, float z1) {
    float dx=x1-x0, dz=z1-z0; float d=sqrtf(dx*dx+dz*dz); int n=(int)(d/0.15f)+1;
    for (int i = 1; i < n; i++) {
        float t=(float)i/n;
        int cx=(int)(x0+dx*t), cz=(int)(z0+dz*t);
        if (is_blocked(cx,cz)) return 0;
        int pi=g_pgrid[cz][cx];                     /* TALL props block sight too: their round body, not the whole cell */
        if (pi && prop_tall(g_sc[pi-1].type)) { float a=g_sc[pi-1].x-(x0+dx*t), b=g_sc[pi-1].z-(z0+dz*t); if (a*a+b*b < 0.30f*0.30f) return 0; }
    }
    return 1;
}
static float dist_gain(float d, float lo, float hi) {
    float g = 1.0f - d / 12.0f; if (g < lo) g = lo; if (g > hi) g = hi; return g;
}

/* ==================================================== procedural floors ==== */
/* ThumbyRogue-style floors: chunky ROOMS packed on the grid, short connectors
 * (some double-wide, so they read as halls, not mazes), doors at thresholds,
 * the green EXIT DOOR set in the far room's wall. Deeper floors = more brutes. */
#define NUM_FLOORS 8
#define GENW 32
#define GENH 26
static char g_gen[GENH][GENW+1];
static const char *g_genrows[GENH+1];
static uint32_t g_seed = 0xC0FFEE21u;
static float grnd(void){ g_seed=g_seed*1664525u+1013904223u; return (g_seed>>8)*(1.0f/16777216.0f); }
static int   grndi(int n){ int v=(int)(grnd()*n); if(v<0)v=0; if(v>=n)v=n-1; return v; }
typedef struct { int x,z,w,h; } Room;
static struct { int x,z,w,h,dx,dz; } g_ar;      /* the boss's room and its door */
static const uint8_t BFLOOR[8]; static void boss_load(int idx); static void foe_dmg(Enemy *e, int dmg); static void foe_blood(Enemy *e, float dx, float dz, int much); static void boss_things(void); static void boss_dead(Enemy *e); static void boss_step(Enemy *e, float dt); static int boss_locked(void); static int boss_named(void);
static int gopen(int x,int z){ char c=g_gen[z][x]; return c!='#' && c!='%'; }
/* cells the player can ultimately occupy (doors open; secrets/blockers don't) */
static int gwalk(int x,int z){
    char c=g_gen[z][x];
    return !(c=='#'||c=='%'||c=='S'||c=='V'||c=='E'||c=='o'||c=='W'||c=='i'||c=='I'||c=='c'||c=='k');
}
static uint8_t g_vis[GENH][GENW];        /* what the last flood reached */
static int gflood(int fx,int fz){        /* 4-connected count of reachable cells */
    uint8_t (*vis)[GENW] = g_vis;
    static short   qx[GENW*GENH], qz[GENW*GENH];
    memset(g_vis, 0, sizeof g_vis);
    int head=0, tail=0, n=0;
    qx[0]=fx; qz[0]=fz; tail=1; vis[fz][fx]=1;
    while (head<tail){
        int x=qx[head], z=qz[head]; head++; n++;
        static const int DX[4]={1,-1,0,0}, DZ[4]={0,0,1,-1};
        for (int k=0;k<4;k++){
            int nx=x+DX[k], nz=z+DZ[k];
            if (nx<0||nz<0||nx>=GENW||nz>=GENH||vis[nz][nx]) continue;
            if (!gwalk(nx,nz)) continue;
            vis[nz][nx]=1; qx[tail]=nx; qz[tail]=nz; tail++;
        }
    }
    return n;
}

static int gpunch(const Room*a, const Room*b, int *ox, int *oz){
    /* punch ONE doorway through the shared wall of two abutting rooms */
    if (b->x==a->x+a->w+1 || a->x==b->x+b->w+1) {         /* vertical shared wall */
        int wx = (b->x>a->x) ? a->x+a->w : b->x+b->w;
        int z0 = a->z>b->z ? a->z : b->z;
        int z1 = (a->z+a->h<b->z+b->h ? a->z+a->h : b->z+b->h);
        if (z1-z0 < 3) return 0;
        int dz2 = z0+1 + grndi(z1-z0-2);
        g_gen[dz2][wx] = grnd()<0.6f ? 'D' : '.';
        if (ox){ *ox=wx; *oz=dz2; }
        return 1;
    }
    if (b->z==a->z+a->h+1 || a->z==b->z+b->h+1) {         /* horizontal shared wall */
        int wz = (b->z>a->z) ? a->z+a->h : b->z+b->h;
        int x0 = a->x>b->x ? a->x : b->x;
        int x1 = (a->x+a->w<b->x+b->w ? a->x+a->w : b->x+b->w);
        if (x1-x0 < 3) return 0;
        int dx2 = x0+1 + grndi(x1-x0-2);
        g_gen[wz][dx2] = grnd()<0.6f ? 'D' : '.';
        if (ox){ *ox=dx2; *oz=wz; }
        return 1;
    }
    return 0;
}

static void gen_try(int idx){
    Room rooms[12]; int nr=0; const int bf=g_dm?0:BFLOOR[idx&7]; int ar=-1;      /* ar: the boss's room */
    int dwx[12], dwz[12], multi[12];     /* each room's entry doorway + extra-door flag */
    for (int z=0;z<GENH;z++){ for(int x=0;x<GENW;x++) g_gen[z][x]='#'; g_gen[z][GENW]=0; }
    {   /* ACCRETION: seed one room, then grow — each new room abuts an existing
         * one across a single shared wall, entered through a punched doorway.
         * Rooms pack tight; there are NO corridors. */
        Room r0={ GENW/2-4+grndi(4), GENH/2-3+grndi(4), 4+grndi(5), 3+grndi(4) };
        dwx[0]=dwz[0]=-1; multi[0]=1;                     /* spawn room: never a secret */
        rooms[nr++]=r0;
        for (int z=r0.z;z<r0.z+r0.h;z++) for (int x=r0.x;x<r0.x+r0.w;x++) g_gen[z][x]='.';
        for (int t=0;t<400 && nr<11;t++){
            int rw=4+grndi(5), rh=3+grndi(4);
            int hi=grndi(nr); if (bf) { if (hi==ar || (ar<0 && nr>=4 && !hi)) continue; if (ar<0 && nr>=4) { rw=8+(t&1); rh=17-rw; } }
            const Room *h=&rooms[hi];
            int side=grndi(4); Room r={0,0,rw,rh};
            if (side==0){ r.x=h->x+h->w+1; r.z=h->z-rh+3+grndi(h->h+rh-5); }
            else if (side==1){ r.x=h->x-rw-1; r.z=h->z-rh+3+grndi(h->h+rh-5); }
            else if (side==2){ r.z=h->z+h->h+1; r.x=h->x-rw+3+grndi(h->w+rw-5); }
            else             { r.z=h->z-rh-1;  r.x=h->x-rw+3+grndi(h->w+rw-5); }
            if (r.x<1||r.z<1||r.x+r.w>=GENW-1||r.z+r.h>=GENH-1) continue;
            int bad=0;
            for (int i=0;i<nr;i++){ Room*o=&rooms[i];
                if (r.x<o->x+o->w+1 && o->x<r.x+r.w+1 && r.z<o->z+o->h+1 && o->z<r.z+r.h+1){ bad=1; break; } }
            if (bad) continue;
            rooms[nr]=r; if (bf && ar<0 && nr>=4) ar=nr;
            for (int z=r.z;z<r.z+r.h;z++) for (int x=r.x;x<r.x+r.w;x++) g_gen[z][x]='.';
            dwx[nr]=dwz[nr]=-1; multi[nr]=0;
            gpunch(h, &rooms[nr], &dwx[nr], &dwz[nr]);    /* the way in */
            multi[hi]=1;                                  /* the host now has 2+ doorways —
                                                             it can never become the secret
                                                             (would seal its whole subtree) */
            nr++;
        }
        for (int i=0;i<nr;i++) for (int j=i+1;j<nr;j++)    /* extra doors between rooms
                                                              that HAPPEN to abut -> loops */
            if (i!=ar && j!=ar && grnd()<0.35f && gpunch(&rooms[i], &rooms[j], 0, 0)) { multi[i]=1; multi[j]=1; }
    }
    if (nr<2){                                            /* pathological roll: one big hall */
        rooms[0]=(Room){2,2,GENW-4,GENH-4}; nr=1;
        for (int z=2;z<GENH-2;z++) for (int x=2;x<GENW-2;x++) g_gen[z][x]='.';
    }

    { float stonep = idx<3 ? 0.35f : idx<6 ? 0.65f : 0.9f;   /* deeper = grimmer stone */
    for (int i=0;i<nr;i++) if (grnd()<stonep){
        Room*r=&rooms[i];
        for (int z=r->z-1;z<=r->z+r->h;z++) for (int x=r->x-1;x<=r->x+r->w;x++){
            if (x<0||z<0||x>=GENW||z>=GENH) continue;
            if (g_gen[z][x]=='#') g_gen[z][x]='%';
        }
    } }
    if (ar>=0) { const Room*r=&rooms[ar]; g_ar.x=r->x; g_ar.z=r->z; g_ar.w=r->w; g_ar.h=r->h; g_ar.dx=dwx[ar]; g_ar.dz=dwz[ar]; if (dwx[ar]>=0) g_gen[dwz[ar]][dwx[ar]]='D';
        for (int z=r->z;z<r->z+r->h;z++) for (int x=r->x;x<r->x+r->w;x++) g_gen[z][x]='_';      /* nothing else is put in here */
        static const char LAY[4][9][10]={      /* what the fight needs: pillars to hide behind or to run into, open width, a free middle; the light comes from the walls */
            { "HT.....Ta", "..I...I..", ".........", "T.......T", "....I....", ".........", "..I...I..", "AT.....TH" }, { "aT.....TH", ".........", ".........", "T.......T", ".........", ".........", ".........", "AT.....Ta" },
            { "aT.....TH", ".........", ".........", "T.......T", "T.......T", ".........", ".........", "HT.....TA" }, { "aT.....Th", "..i...i..", ".........", "T.......T", ".........", ".........", "..i...i..", "hT.....Ta" } };
        for (int z=0;z<r->h;z++) for (int x=0;x<r->w;x++) { char c=r->w==9?LAY[bf-1][z][x]:LAY[bf-1][x][z]; if (c!='.') g_gen[r->z+z][r->x+x]=c; }
        int bx=r->x+r->w/2, bz=r->z+r->h/2; if (dwx[ar]<r->x) bx+=2; else if (dwx[ar]>=r->x+r->w) bx-=2; else if (dwz[ar]<r->z) bz+=2; else bz-=2; if (bf==1) { if (bx==r->x+r->w/2) bx++; else bz--; } g_gen[bz][bx]='Z'; }
    int sx=rooms[0].x+rooms[0].w/2, sz=rooms[0].z+rooms[0].h/2;
    g_gen[sz][sx]='P';
    int far=nr>1?1:0, fd=-1;                              /* exit door in the FARTHEST room's wall */
    for (int i=1;i<nr;i++){ int cx=rooms[i].x+rooms[i].w/2, cz=rooms[i].z+rooms[i].h/2;
        int d=(cx-sx)*(cx-sx)+(cz-sz)*(cz-sz); if(d>fd){ fd=d; far=i; } }
    if (ar>=0) far=ar;
    { Room*r=&rooms[far]; int ex=-1,ez=-1;
      for (int t=0;t<60 && ex<0;t++){
          int side=grndi(4), x,z;
          if      (side==0){ x=r->x+grndi(r->w); z=r->z-1;    }
          else if (side==1){ x=r->x+grndi(r->w); z=r->z+r->h; }
          else if (side==2){ x=r->x-1;    z=r->z+grndi(r->h); }
          else             { x=r->x+r->w; z=r->z+grndi(r->h); }
          if (x<1||z<1||x>=GENW-1||z>=GENH-1) continue;
          if (gopen(x,z)) continue;
          int nopen = gopen(x+1,z)+gopen(x-1,z)+gopen(x,z+1)+gopen(x,z-1);
          if (nopen==1){ ex=x; ez=z; }                    /* a doorway set INTO the wall */
      }
      if (ex<0){ ex=r->x+r->w/2; ez=r->z; }
      g_gen[ez][ex]='E';
    }
    int nen=8+idx*2; if (nen>22) nen=22;                  /* deeper = meaner */
    nen = (nen * (g_diff==0 ? 3 : g_diff==2 ? 5 : 4)) / 4; if (nen<3) nen=3;
    if (nen>23) nen=23;                                   /* the list holds 24: the boss must get a place */
    if (bf) nen=nen*3/5;                                  /* the boss is enough: fewer of the others */
    float bprob=0.10f+0.06f*idx; if (bprob>0.5f) bprob=0.5f;   /* brutes */
    float rprob=idx>=1 ? 0.18f : 0.0f;                         /* rushers from floor 2 */
    float cprob=idx>=3 ? 0.15f : 0.0f;                         /* commandos from floor 4 */
    for (int t=0;t<240 && nen>0;t++){
        int x=1+grndi(GENW-2), z=1+grndi(GENH-2);
        if (g_gen[z][x]!='.') continue;
        if ((x-sx)*(x-sx)+(z-sz)*(z-sz) < 49) continue;   /* not near the spawn */
        float r=grnd();
        g_gen[z][x] = r<bprob ? 'X' : r<bprob+rprob ? 'R' : r<bprob+rprob+cprob ? 'C' : 'G';
        nen--;
    }
    {   /* STOCK-AWARE supply: the ammo mix follows what you carry. Bullets are
         * always in the pot (twice); each special pool joins once its gun is
         * owned, and the drop count grows with the pools you're feeding. */
        char pot[8]; int np=0;
        pot[np++]='a'; pot[np++]='a';
        if (owned[6]) pot[np++]='f';
        if (owned[7]) pot[np++]='g';
        if (owned[8]) pot[np++]='e';
        int drops = 4 + 2*(np-1); if (drops>10) drops=10;
        int wroll = guns_left() ? 1 : 0;
        for (int t=0;t<300 && (drops+wroll)>0;t++){
            int x=1+grndi(GENW-2), z=1+grndi(GENH-2);
            if (g_gen[z][x]!='.') continue;
            if (wroll){ g_gen[z][x]='w'; wroll=0; continue; }
            if (drops&1) g_gen[z][x] = grnd()<0.3f?'H':'h';
            else { char c2=pot[grndi(np)];
                   g_gen[z][x] = (c2=='a' && grnd()<0.3f) ? 'A' : c2; }
            drops--;
        }
    }
    if (!bf){                                             /* the GOLD KEY, hidden mid-dungeon */
        int kroom = nr>2 ? 1+grndi(nr-1) : 0;
        if (kroom==far && nr>2) kroom = (kroom+1)%nr==far ? (kroom+2)%nr : (kroom+1)%nr;
        Room*r=&rooms[kroom];
        for (int t=0;t<30;t++){ int x=r->x+grndi(r->w), z=r->z+grndi(r->h);
            if (g_gen[z][x]=='.'){ g_gen[z][x]='K'; break; } }
    }
    { int nt=4+grndi(4);                                  /* treasure scattered in rooms */
      for (int t=0;t<160 && nt>0;t++){
        int ri=grndi(nr); Room*r=&rooms[ri];
        int x=r->x+grndi(r->w), z=r->z+grndi(r->h);
        if (g_gen[z][x]=='.'){ g_gen[z][x]='t'; nt--; } } }
    {   /* the SILVER VAULT: a silver-locked door in a wall, loot behind, key far away */
        for (int t=0;t<120;t++){
            int x=2+grndi(GENW-4), z=2+grndi(GENH-4);
            if (gopen(x,z)) continue;
            static const int DX4[4]={1,-1,0,0}, DZ4[4]={0,0,1,-1};
            int done=0;
            for (int k=0;k<4 && !done;k++){
                int ax=x-DX4[k], az=z-DZ4[k];               /* open approach side */
                int b1x=x+DX4[k], b1z=z+DZ4[k];             /* vault cells behind */
                int b2x=x+DX4[k]*2, b2z=z+DZ4[k]*2;
                if (ax<1||az<1||ax>=GENW-1||az>=GENH-1) continue;
                if (b2x<1||b2z<1||b2x>=GENW-1||b2z>=GENH-1) continue;
                if (b1x<1||b1z<1||b1x>=GENW-1||b1z>=GENH-1) continue;   /* provably in range (gcc) */
                if (g_gen[az][ax]!='.') continue;
                if (gopen(b1x,b1z)||gopen(b2x,b2z)) continue;
                int c1x=x+DX4[k]*3, c1z=z+DZ4[k]*3;
                if (c1x<0||c1z<0||c1x>=GENW||c1z>=GENH||gopen(c1x,c1z)) continue;
                g_gen[b1z][b1x]='t'; g_gen[b2z][b2x]='H';   /* riches + a big medkit */
                g_gen[z][x]='V';                            /* the silver door */
                done=1;
            }
            if (done){                                      /* hide the silver key on open floor */
                for (int t2=0;t2<80;t2++){ int kx=1+grndi(GENW-2), kz=1+grndi(GENH-2);
                    if (g_gen[kz][kx]=='.'){ g_gen[kz][kx]='J'; break; } }
                break;
            }
        }
    }
    {   /* sometimes a WHOLE leaf room is the secret: its only doorway becomes a
         * push-wall and the room fills with riches. Never a room holding anything
         * critical (spawn, keys, exit, boss, vault). */
        if (grnd()<0.55f) for (int t=0;t<24;t++){
            int ri=1+grndi(nr-1);
            if (multi[ri] || dwx[ri]<0) continue;
            Room *r=&rooms[ri];
            int ok=1;
            for (int z=r->z-1; z<=r->z+r->h && ok; z++)
                for (int x=r->x-1; x<=r->x+r->w && ok; x++){
                    char c=g_gen[z][x];
                    if (c=='P'||c=='K'||c=='J'||c=='E'||c=='Z'||c=='V'||c=='S'||c=='w') ok=0;
                }
            if (!ok) continue;
            int dx3 = dwx[ri]<r->x ? 1 : dwx[ri]>=r->x+r->w ? -1 : 0;   /* into the room */
            int dz3 = dx3 ? 0 : (dwz[ri]<r->z ? 1 : -1);
            if (g_gen[dwz[ri]+dz3][dwx[ri]+dx3]!='.' ||
                g_gen[dwz[ri]+dz3*2][dwx[ri]+dx3*2]!='.') continue;     /* push berth blocked */
            g_gen[dwz[ri]][dwx[ri]]='S';
            if (guns_left() && grnd()<0.6f)                             /* secret CACHE: a gun
                                                                           rolled 2 floors deep */
                for (int t2=0;t2<30;t2++){
                    int x=r->x+grndi(r->w), z=r->z+grndi(r->h);
                    if (g_gen[z][x]=='.'){ g_gen[z][x]='u'; break; }
                }
            int loot=3+grndi(3);                                        /* pack it with riches */
            for (int t2=0;t2<40 && loot>0;t2++){
                int x=r->x+grndi(r->w), z=r->z+grndi(r->h);
                if (g_gen[z][x]!='.') continue;
                g_gen[z][x] = loot==1 ? 'H' : 't'; loot--;
            }
            break;
        }
    }
    { int nsec=1+(grnd()<0.5f?1:0);                       /* SECRET push-walls: pocket + loot */
      for (int t=0;t<120 && nsec>0;t++){
        int x=2+grndi(GENW-4), z=2+grndi(GENH-4);
        if (gopen(x,z)) continue;
        static const int DX4[4]={1,-1,0,0}, DZ4[4]={0,0,1,-1};
        for (int k=0;k<4;k++){
            int ax=x-DX4[k], az=z-DZ4[k];                 /* room side */
            int b1x=x+DX4[k], b1z=z+DZ4[k];               /* pocket cells behind */
            int b2x=x+DX4[k]*2, b2z=z+DZ4[k]*2;
            if (ax<1||az<1||ax>=GENW-1||az>=GENH-1) continue;
            if (b2x<1||b2z<1||b2x>=GENW-1||b2z>=GENH-1) continue;
            if (b1x<1||b1z<1||b1x>=GENW-1||b1z>=GENH-1) continue;   /* provably in range (gcc) */
            if (g_gen[az][ax]!='.') continue;
            if (gopen(b1x,b1z)||gopen(b2x,b2z)) continue;
            /* pocket must stay sealed at the far end + sides */
            int c1x=x+DX4[k]*3, c1z=z+DZ4[k]*3;
            if (c1x<0||c1z<0||c1x>=GENW||c1z>=GENH||gopen(c1x,c1z)) continue;
            g_gen[b1z][b1x]='t'; g_gen[b2z][b2x]='.';     /* loot in FRONT — the wall
                                                             slides past it and berths at the back */
            g_gen[z][x]='S';                              /* the pushable wall */
            nsec--; break;
        } } }
    for (int i=0;i<nr;i++) if (grnd()<0.75f){             /* a light per room, varied */
        char lk = "lmnT"[grndi(4)];
        if (lk=='T'){                                     /* torches live on walls */
            Room*r=&rooms[i]; int placed=0;
            for (int t2=0;t2<12 && !placed;t2++){
                int x=r->x+grndi(r->w), z=r->z+grndi(r->h);
                if (g_gen[z][x]!='.') continue;
                if (!gopen(x,z-1)||!gopen(x,z+1)||!gopen(x-1,z)||!gopen(x+1,z))
                    { g_gen[z][x]='T'; placed=1; }
            }
            if (!placed) lk='n';
        }
        if (lk!='T'){
            int x=rooms[i].x+rooms[i].w/2, z=rooms[i].z+rooms[i].h/2;
            if (g_gen[z][x]=='.') g_gen[z][x]=lk;
        }
    }
    int ns=9;                                             /* BLOCKING clutter: all four neighbours
                                                             pure floor AND the placement must not cut
                                                             the map — flood fill must lose exactly the
                                                             clutter cell itself, nothing else */
    int reach = gflood(sx,sz);
    for (int t=0;t<200 && ns>0;t++){
        int x=1+grndi(GENW-2), z=1+grndi(GENH-2);
        if (g_gen[z][x]!='.') continue;
        if (g_gen[z][x+1]!='.'||g_gen[z][x-1]!='.'||g_gen[z+1][x]!='.'||g_gen[z-1][x]!='.') continue;
        g_gen[z][x] = "oWiIck"[grndi(6)];
        if (gflood(sx,sz) != reach-1) { g_gen[z][x]='.'; continue; }   /* sealed a path — revert */
        reach--; ns--;
    }
    int nd2=6;                                            /* walk-through dressing */
    for (int t=0;t<160 && nd2>0;t++){
        int x=1+grndi(GENW-2), z=1+grndi(GENH-2);
        if (g_gen[z][x]!='.') continue;
        char dk = "ysb"[grndi(3)];
        if (dk=='b' && gopen(x,z-1)&&gopen(x,z+1)&&gopen(x-1,z)&&gopen(x+1,z)) continue;  /* banners need a wall */
        g_gen[z][x] = dk; nd2--;
    }
    for (int z=0;z<GENH;z++) g_genrows[z]=g_gen[z];
    g_genrows[GENH]=0;
}

/* Can this floor be finished?  The key (or the boss who carries it), the way out
 * and the silver key must all be reached on foot from the start. */
static int gen_ok(int idx){
    int sx=-1,sz=0,key=0,ex=0,vault=0,silver=0;
    for (int z=0;z<GENH;z++) for (int x=0;x<GENW;x++) if (g_gen[z][x]=='P'){ sx=x; sz=z; }
    if (sx<0) return 0;
    gflood(sx,sz);
    for (int z=1;z<GENH-1;z++) for (int x=1;x<GENW-1;x++){
        char c=g_gen[z][x]; int near=g_vis[z][x+1]||g_vis[z][x-1]||g_vis[z+1][x]||g_vis[z-1][x];
        if (c==(!g_dm&&BFLOOR[idx&7]?'Z':'K') && g_vis[z][x]) key=1;
        if (c=='E' && near) ex=1;
        if (c=='V') vault=1;
        if (c=='J' && g_vis[z][x]) silver=1; }
    return key && ex && (!vault || silver);
}
static void gen_level(int idx){ for (int t=0;t<60;t++){ gen_try(idx); if (gen_ok(idx)) return; } }

static void set_theme(int idx); static void bake_light(void); static void fx_clear(void); static void title_scene(void); static void draw_prepare(float dt);
/* ============================================================ load level === */
static void load_level(int idx) {
#ifdef MOTE_HOST
    if (getenv("MOTE_WOLF_SEED")) { g_seed = (uint32_t)strtoul(getenv("MOTE_WOLF_SEED"),0,10)*2654435761u + (uint32_t)idx*97u + 1u; mote_rand_seed(g_seed|1u); } else
#endif
    if (!g_dm)                                             /* DM: both units share g_seed */
        g_seed ^= (uint32_t)mote->micros()*2654435761u + (uint32_t)idx*97u;   /* every floor a fresh roll */
    gen_level(idx);
    const char *const *rows = g_genrows;
    MW = (int)strlen(rows[0]);
    MH = 0; while (rows[MH]) MH++;
    if (MW > MAXW) MW = MAXW;
    if (MH > MAXH) MH = MAXH;
    memset(g_wall, 0, sizeof g_wall);
    memset(g_block, 0, sizeof g_block);
    memset(g_doorid, -1, sizeof g_doorid);
    g_nen = g_npk = g_nsc = g_ndr = 0;
    g_ex = g_ez = -1; g_exi = g_ezi = -1;

    for (int z = 0; z < MH; z++) {
        const char *row = rows[z];
        for (int x = 0; x < MW && row[x]; x++) {
            char c = row[x];
            float wx = x + 0.5f, wz = z + 0.5f;
            switch (c) {
                case '#': g_wall[z][x]=1; g_block[z][x]=1; break;
                case '%': g_wall[z][x]=2; g_block[z][x]=1; break;
                case 'D':
                    g_wall[z][x]=3;
                    if (g_ndr < MAX_DR) { g_doorid[z][x]=g_ndr; g_dr[g_ndr]=(Door){x,z,0,0,0,0,0,-1}; g_ndr++; }
                    break;
                case 'V':
                    g_wall[z][x]=3;
                    if (g_ndr < MAX_DR) { g_doorid[z][x]=g_ndr; g_dr[g_ndr]=(Door){x,z,0,0,0,0,1,-1}; g_ndr++; }
                    break;
                case 'J': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_KEY2,0,0}; break;
                case 'P': px=wx; pz=wz; break;
                case 'E':                                  /* the GREEN EXIT DOOR */
                    g_wall[z][x]=3; g_ex=wx; g_ez=wz; g_exi=x; g_ezi=z;
                    if (g_ndr < MAX_DR) { g_doorid[z][x]=g_ndr; g_dr[g_ndr]=(Door){x,z,0,0,0,1,0,-1}; g_ndr++; }
                    break;
                case 'G': if (g_nen<MAX_EN) g_en[g_nen++]=(Enemy){wx,wz,EN_GUARD,100,1,0.8f+mote_frand()*0.9f,0,0,0,0}; break;
                case 'X': if (g_nen<MAX_EN) g_en[g_nen++]=(Enemy){wx,wz,EN_BRUTE,220,1,0.8f+mote_frand()*0.9f,0,0,0,0}; break;
                case 'R': if (g_nen<MAX_EN) g_en[g_nen++]=(Enemy){wx,wz,EN_RUSH,60,1,0.5f,0,0,0,0}; break;
                case 'C': if (g_nen<MAX_EN) g_en[g_nen++]=(Enemy){wx,wz,EN_CMDO,150,1,0.7f+mote_frand()*0.7f,0,0,0,0}; break;
                case 'Z': if (g_nen<MAX_EN) g_en[g_nen++]=(Enemy){wx,wz,EN_BOSS,1400,1,1.5f,0,0,0,0}; break;
                case 'S': {                                        /* secret push-wall — match
                                                                      the wall it hides in */
                    int stone = (z>0    && rows[z-1][x]=='%') || (z<MH-1 && rows[z+1][x]=='%')
                             || (x>0    && rows[z][x-1]=='%') || (rows[z][x+1]=='%');
                    g_wall[z][x] = stone?5:4; g_block[z][x]=1;
                } break;
                case 'K': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_KEY,0,0}; break;
                case 't': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_TREAS,0,(int)(mote_frand()*6)}; break;
                case 'a': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_AMMO,0,0}; break;
                case 'h': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_HEALTH,0,0}; break;
                case 'w': case 'u': {
                    int fl2 = c=='u' ? (idx+2>7?7:idx+2) : idx;
                    int wid = pick_weapon(fl2);
                    if (g_npk<MAX_PK)
                        g_pk[g_npk++] = wid>=0 ? (Pickup){wx,wz,PK_WEAPON,0,wid}
                                               : (Pickup){wx,wz,PK_AMMO2,0,0};
                } break;
                case 'o': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_BARREL};  break;
                case 'W': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_WBARREL}; break;
                case 'i': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_PILLAR};  break;
                case 'I': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_PILLAR2}; break;
                case 'c': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_CRATES};  break;
                case 'k': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_KNIGHT};  break;
                case 'l': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_LAMP}; break;
                case 'm': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_HANGLAMP}; break;
                case 'T': case 'b': {                      /* WALL-mounted: hug the nearest wall */
                    float ox2=wx, oz2=wz; int fnd=0;
                    if (z>0 && (rows[z-1][x]=='#'||rows[z-1][x]=='%')){ oz2=z+0.12f; fnd=1; }
                    else if (z<MH-1 && rows[z+1][x] && (rows[z+1][x]=='#'||rows[z+1][x]=='%')){ oz2=z+0.88f; fnd=1; }
                    else if (x>0 && (row[x-1]=='#'||row[x-1]=='%')){ ox2=x+0.12f; fnd=1; }
                    else if (row[x+1] && (row[x+1]=='#'||row[x+1]=='%')){ ox2=x+0.88f; fnd=1; }
                    if (g_nsc<MAX_SC){
                        if (fnd) g_sc[g_nsc++]=(Scenery){ox2,oz2, c=='T'?SC_TORCH:SC_BANNER};
                        else     g_sc[g_nsc++]=(Scenery){wx,wz, c=='T'?SC_CANDLE:SC_SKULL};   /* no wall: swap */
                    }
                    break; }
                case 'n': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_CANDLE}; break;
                case 's': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_SKULL}; break;
                case 'y': if (g_nsc<MAX_SC) g_sc[g_nsc++]=(Scenery){wx,wz,SC_PLANT}; break;
                case 'H': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_HEALTH2,0,0}; break;
                case 'A': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_AMMO2,0,0}; break;
                case 'f': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_FUEL,0,0}; break;
                case 'g': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_BALLS,0,0}; break;
                case 'e': if (g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){wx,wz,PK_CELLS,0,0}; break;
                default: break;
            }
        }
    }
#ifdef MOTE_HOST
    /* test hook: spawn beside the exit door, facing it */
    if (getenv("MOTE_WOLF_ATEXIT") && g_exi>=0){
        static const int DX4[4]={0,1,0,-1}, DZ4[4]={-1,0,1,0};
        for (int k=0;k<4;k++){ int nx=g_exi+DX4[k], nz=g_ezi+DZ4[k];
            if (nx>0&&nz>0&&nx<MW&&nz<MH && !g_block[nz][nx] && g_wall[nz][nx]==0){
                px=nx+0.5f; pz=nz+0.5f;
                yaw = atan2f((g_exi+0.5f)-px, (g_ezi+0.5f)-pz);   /* fwd=(sin,cos) */
                break; } }
    }
#endif
    { int bx=(int)px, bz=(int)pz, bestk=0, bestrun=-1;    /* face open space at spawn */
      static const int DX4[4]={0,1,0,-1}, DZ4[4]={-1,0,1,0};
      static const float YAW4[4]={3.14159f,1.5708f,0.0f,-1.5708f};  /* fwd=(sin,cos): -z,+x,+z,-x */
      for (int k=0;k<4;k++){ int run=0;
          while (run<8 && !g_block[bz+DZ4[k]*(run+1)][bx+DX4[k]*(run+1)]) run++;
          if (run>bestrun){ bestrun=run; bestk=k; } }
#ifdef MOTE_HOST
      if (!getenv("MOTE_WOLF_ATEXIT"))
#endif
      yaw = YAW4[bestk]; }
    gun_cd = muzzle = walk_t = hurt = 0.0f;
    msg_t = 1.6f;                                          /* "FLOOR n" toast */
    { int k=0; const char*t="FLOOR "; char*b=g_msg; while(*t)*b++=*t++;
      if (idx+1>9)*b++='0'+(idx+1)/10; *b++='0'+(idx+1)%10; *b=0; (void)k; }
    for (int i = 0; i < g_ndr; i++)              /* pair up double doors */
        for (int j = i+1; j < g_ndr; j++)
            if ((g_dr[i].ix==g_dr[j].ix && (g_dr[i].iz==g_dr[j].iz+1 || g_dr[i].iz+1==g_dr[j].iz)) ||
                (g_dr[i].iz==g_dr[j].iz && (g_dr[i].ix==g_dr[j].ix+1 || g_dr[i].ix+1==g_dr[j].ix)))
                { g_dr[i].link=j; g_dr[j].link=i; }
    g_nco = 0; g_pw.active = 0; g_showmap = 0;
    has_key = 0; has_silver = 0; fl_time = 0;
    fl_kills = 0; fl_kills_tot = g_nen;
    fl_treas = 0; fl_treas_tot = 0; fl_secrets = 0;
    for (int i=0;i<g_npk;i++) if (g_pk[i].type==PK_TREAS) fl_treas_tot++;
    { int haskeypk=0; for (int i=0;i<g_npk;i++) if (g_pk[i].type==PK_KEY) haskeypk=1;
      if (!haskeypk && (g_dm || !BFLOOR[idx&7])) has_key=1; }    /* no key placed → unlocked */
    memset(g_seen, 0, sizeof g_seen);
    memset(g_pgrid, 0, sizeof g_pgrid);
    for (int i=0;i<g_nsc;i++){
        int t2=g_sc[i].type;
        if (t2==SC_BARREL||t2==SC_WBARREL||t2==SC_PLANT||t2==SC_SKULL||prop_tall(t2))
            g_pgrid[(int)g_sc[i].z][(int)g_sc[i].x] = (int8_t)(i+1);
    }
    set_theme(idx); fx_clear(); bake_light(); boss_load(idx);
    if (cur_w<0 || cur_w>8 || !owned[cur_w]) cur_w = 1;
    memset(g_pr, 0, sizeof g_pr);                             /* no projectiles carry over */
#ifdef MOTE_HOST
    if (getenv("MOTE_WOLF_KEY")) has_key=1;
    if (getenv("MOTE_WOLF_PUT")) {                        /* "e:type:ahead:side p:type:variant:ahead:side s:type:ahead:side ...": things in front of you */
        float fx=sinf(yaw), fz=cosf(yaw); const char *q=getenv("MOTE_WOLF_PUT"); int t,v; float a,b;
        while (q && *q) {
            if (sscanf(q,"e:%d:%f:%f",&t,&a,&b)==3 && g_nen<MAX_EN) g_en[g_nen++]=(Enemy){px+fx*a+fz*b,pz+fz*a-fx*b,t,t==4?1400:100,1,0.8f};
            else if (sscanf(q,"p:%d:%d:%f:%f",&t,&v,&a,&b)==4 && g_npk<MAX_PK) g_pk[g_npk++]=(Pickup){px+fx*a+fz*b,pz+fz*a-fx*b,t,0,v};
            else if (sscanf(q,"s:%d:%f:%f",&t,&a,&b)==3 && g_nsc<MAX_SC) { g_sc[g_nsc]=(Scenery){px+fx*a+fz*b,pz+fz*a-fx*b,t}; g_pgrid[(int)g_sc[g_nsc].z][(int)g_sc[g_nsc].x]=(int8_t)(g_nsc+1); g_nsc++; bake_light(); }
            q=strchr(q,' '); if (q) q++; } }
    if (getenv("MOTE_WOLF_ARENA") && BFLOOR[idx&7]) { px=g_ar.dx+.5f; pz=g_ar.dz+.5f; float bx=g_ar.x+g_ar.w*.5f-px, bz=g_ar.z+g_ar.h*.5f-pz; if (g_ar.dx<g_ar.x||g_ar.dx>=g_ar.x+g_ar.w) { px+=bx>0?1.2f:-1.2f; yaw=bx>0?1.5708f:-1.5708f; } else { pz+=bz>0?1.2f:-1.2f; yaw=bz>0?0:3.14159f; } g_dr[g_doorid[g_ar.dz][g_ar.dx]].want=0; }      /* straight into the boss's room */
    if (getenv("MOTE_WOLF_HP")) health=atoi(getenv("MOTE_WOLF_HP"));
    if (getenv("MOTE_WOLF_ARSENAL")) {                    /* test hook: everything, loaded */
        for (int k=0;k<9;k++) owned[k]=1;
        g_am[0]=200; g_am[1]=50; g_am[2]=50; g_am[3]=200;
    }
    if (getenv("MOTE_WOLF_WEAPON")) {                     /* capture hook: select a weapon */
        int w = atoi(getenv("MOTE_WOLF_WEAPON"));
        if (w>=0 && w<9) { owned[w]=1; cur_w=w; }
    }
    if (getenv("MOTE_WOLF_DEBUG")){
        { int tc[5]={0,0,0,0,0}; for (int i=0;i<g_nen;i++) tc[g_en[i].type]++;
          fprintf(stderr,"[MAP] P=(%.1f,%.1f) exit=(%d,%d) key=%d en: G%d X%d R%d C%d Z%d\n",
              px,pz,g_exi,g_ezi,has_key,tc[0],tc[1],tc[2],tc[3],tc[4]); }
        for (int z=0;z<MH;z++){ char row[MAXW+1];
            for (int x=0;x<MW;x++){ char c = g_wall[z][x]==1?'#':g_wall[z][x]==2?'%':g_wall[z][x]==3?'D':g_wall[z][x]>=4?'S':'.';
                if ((int)px==x&&(int)pz==z) c='P';
                if (g_exi==x&&g_ezi==z) c='E';
                for (int i2=0;i2<g_npk;i2++)
                    if (g_pk[i2].type==PK_WEAPON && (int)g_pk[i2].x==x && (int)g_pk[i2].z==z) c='w';
                row[x]=c; }
            row[MW]=0; fprintf(stderr,"[MAP] %s\n",row); }
    }
#endif
    state = ST_PLAY;
#ifdef MOTE_HOST
    if (getenv("MOTE_WOLF_STATE")) { state=atoi(getenv("MOTE_WOLF_STATE")); fl_kills=fl_kills_tot; fl_time=187; score=12450; best_floor=level+1; best_score=15200; g_desct=1.15f; }
    if (getenv("MOTE_WOLF_SEEN")) memset(g_seen,1,sizeof g_seen);
#endif
}

/* ---- deathmatch session ---- */
static void dm_respawn(void){
    for (int t=0;t<220;t++){                    /* an open, REACHABLE cell, away from the peer */
        int x=1+(int)(mote_frand()*(MW-2)), z=1+(int)(mote_frand()*(MH-2));
        if (x<1||z<1||x>=MW-1||z>=MH-1||g_block[z][x]||g_wall[z][x]) continue;
        if (!dm_reach[z][x]) continue;          /* never a sealed secret pocket */
        if (prop_hits(x+0.5f,z+0.5f,0.3f)) continue;
        float dx=x+0.5f-rp_x, dz=z+0.5f-rp_z;
        if (t<160 && dx*dx+dz*dz < 49.0f) continue;
        px=x+0.5f; pz=z+0.5f;
        yaw=atan2f(rp_x-px, rp_z-pz);           /* face the action */
        return;
    }
    px=dm_spawnx; pz=dm_spawnz;
}
static void dm_die(void){
    dm_send1('K');
    dm_peer_frags++;
    dm_dead_t=2.4f;
    play(S_DEATH,0.8f);
    if (g_nco<24) g_co[g_nco++]=(Corpse){px,pz};
    {   /* drop everything beyond knife+pistol as a loot bag, then lose it */
        uint8_t mask=0;
        for (int k=2;k<9;k++) if (owned[k]) mask|=(uint8_t)(1u<<(k-2));
        if (mask){
            uint8_t id=(uint8_t)((dm_my_nonce>dm_peer_nonce?0x80:0)|(dm_drop_seq++&0x7F));
            int16_t x=(int16_t)(px*256.0f), z=(int16_t)(pz*256.0f);
            uint8_t m[8]={0xA5,'L',id,(uint8_t)x,(uint8_t)(x>>8),(uint8_t)z,(uint8_t)(z>>8),mask};
            dm_send(m,8);
            dm_drop_add(id,px,pz,mask);
            for (int k=2;k<9;k++) owned[k]=0;
            g_am[1]=g_am[2]=g_am[3]=0;          /* pools for guns you no longer have */
            if (g_am[0]>50) g_am[0]=50;
            cur_w=1;
        }
    }
    if (dm_peer_frags>=DM_FRAGS && !dm_end) dm_end=2;
}
static void start_dm(uint32_t seed){
    g_dm=1; dm_started=1; dm_end=0; dm_frags=dm_peer_frags=0; dm_dead_t=0;
    memset(dm_drop,0,sizeof dm_drop); dm_drop_seq=0;
    dm_send_t=0; dm_rx_age=0; rp_fire_t=rp_hit_t=0; rp_hp=100; rp_w=1;
    health=100; score=0; level=0;
    memset(owned,0,sizeof owned); owned[0]=1; owned[1]=1;
    memset(g_am,0,sizeof g_am); g_am[0]=50; cur_w=1;
    g_seed = seed;
    load_level(2);                              /* the DM arena: a mid-size floor */
    g_nen = 0;                                  /* no monsters — the peer is the hunt */
    has_key = has_silver = 1;                   /* every door opens; no descend in DM */
    for (int z=0;z<MH;z++) for (int x=0;x<MW;x++)   /* secret PUSH-WALLS become normal
        DOORS in DM: pushing doesn't replicate, doors do ('O' by id) — and the stash
        pockets become legit arena space instead of sealed dead zones. Scan order is
        deterministic, so both units append identical door ids. */
        if (g_wall[z][x]==4 || g_wall[z][x]==5){
            if (g_ndr < MAX_DR){
                g_wall[z][x]=3; g_block[z][x]=0;
                g_doorid[z][x]=(int8_t)g_ndr;
                g_dr[g_ndr]=(Door){x,z,0,0,0,0,0,-1};
                g_ndr++;
            } else { g_wall[z][x]=1; }          /* door pool full: plain wall */
        }
    memset(g_pkt,0,sizeof g_pkt);
    for (int i=0;i<g_npk;i++){                  /* treasure -> DM supplies, by INDEX
                                                   (deterministic: same on both units) */
        Pickup *p=&g_pk[i];
        if (p->type==PK_KEY||p->type==PK_KEY2){ p->taken=1; g_pkt[i]=1e9f; continue; }
        if (p->type!=PK_TREAS) continue;
        int r=i&3;
        if (r==0){ p->type=PK_WEAPON; p->variant=2+(i*3)%7; }
        else if (r==1) p->type=PK_HEALTH;
        else if (r==2) p->type=PK_AMMO2;
        else p->type=PK_AMMO;
    }
    dm_spawnx=px; dm_spawnz=pz;                 /* the map's 'P' cell */
    dm_build_reach((int)px, (int)pz);           /* seal off the secret pockets */
    for (int i=0;i<g_npk;i++)                   /* no supplies hiding where nobody can go */
        if (!g_pk[i].taken && !dm_reach[(int)g_pk[i].z][(int)g_pk[i].x]){
            g_pk[i].taken=1; g_pkt[i]=1e9f; }
    {   /* deterministic: nonce winner keeps 'P'; the other starts at the open
         * REACHABLE cell farthest from it (both units compute the same spot) */
      float bd=-1; int bx=1,bz=1;
      for (int z=1;z<MH-1;z++) for (int x=1;x<MW-1;x++){
          if (g_block[z][x]||g_wall[z][x]||!dm_reach[z][x]) continue;
          float dx=x+0.5f-dm_spawnx, dz=z+0.5f-dm_spawnz, d2=dx*dx+dz*dz;
          if (d2>bd){ bd=d2; bx=x; bz=z; } }
      float fx2=bx+0.5f, fz2=bz+0.5f;
      int i_won = dm_my_nonce>dm_peer_nonce;
      if (!i_won){ px=fx2; pz=fz2; yaw=atan2f(dm_spawnx-px, dm_spawnz-pz);
                   rp_x=rp_dx2=dm_spawnx; rp_z=rp_dz2=dm_spawnz; }
      else       { rp_x=rp_dx2=fx2; rp_z=rp_dz2=fz2; }
    }
#ifdef MOTE_HOST
    if (getenv("MOTE_WOLF_NEAR")) { int w=dm_my_nonce>dm_peer_nonce; float a=dm_spawnx-1.2f, b=dm_spawnx+1.2f; px=w?a:b; rp_x=rp_dx2=w?b:a; pz=rp_z=rp_dz2=dm_spawnz; yaw=w?1.5708f:-1.5708f; }
#endif
    bake_light();                               /* doors now stand where push-walls were */
    g_nco=0; msg_t=2.6f;
    { const char*t="FIRST TO 10 KILLS"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
    state = ST_PLAY;
}
static void dm_stop(void){ g_dm=0; mote->link_stop(); }

static void start_game(void) {
    g_seed ^= (uint32_t)mote->micros(); g_seed ^= g_seed<<13;   /* a new dungeon each run */
    level = 0; health = 100; score = 0;
    memset(owned, 0, sizeof owned); owned[0]=1; owned[1]=1;   /* knife always, pistol start */
    memset(g_am, 0, sizeof g_am); g_am[0] = 24; cur_w = 1;
#ifdef MOTE_HOST
    { const char *fl = getenv("MOTE_WOLF_FLOOR"); if (fl) level = atoi(fl)-1; if (level<0) level=0; if (level>=NUM_FLOORS) level=NUM_FLOORS-1; }
    { const char *sd = getenv("MOTE_WOLF_SEED");  if (sd) g_seed = (uint32_t)strtoul(sd,0,10)*2654435761u + 1u; }
#endif
    load_level(level);
    msg_t = 0;
}

#include "view.inc"
#include "fx.inc"
#define RGB MOTE_RGB565
static void shadowed(uint16_t *fb, const MoteFont *f, int cx, int y, uint16_t c, const char *s);
#include "boss.inc"
#include "screen.inc"

static void g_init(void) {
    { int v47 = (mote->abi_version>=47 && mote->ui_font);
      g_fmed  = v47 ? mote->ui_font(MOTE_FONT_MED)  : 0;
      g_fread = v47 ? mote->ui_font(MOTE_FONT_READ) : 0; }
    if (mote->load){ int b[3]={0,0,0};
        if (mote->load(1,b,sizeof b)==sizeof b && b[0]==0x574F4C46){ best_floor=b[1]; best_score=b[2]; }
        else if (mote->abi_version>=38 && mote->kv_save) {      /* this game was WolfMote 2: on a Thumby Color its record lies in the folder of that name; taken over once, the old one is only read */
            char z=1; mote->kv_save("n",&z,1);              /* makes our own folder: the way there leads through it */
            if (mote->kv_load("../../WolfMote2/1.sav",b,sizeof b)==sizeof b && b[0]==0x574F4C46){ best_floor=b[1]; best_score=b[2]; } else b[0]=0x574F4C46,b[1]=b[2]=0;
            mote->save(1,b,sizeof b); } }
    mote_rand_seed((uint32_t)mote->micros() | 1u);
    syn_start();
    lmap = mote->alloc(LW*LH*3); ltmp = mote->alloc(LW*LH*3*2); g_gb = mote->alloc(GW*GH); g_fxb = mote->alloc(2*FXB);
    g_eb = mote->alloc(EBYTES);         /* the light map, and room to work it out */
    boss_things(); open_room(); title_scene();
}

/* ============================================================ shooting ===== */
static void kill_scenery(int i){
    Scenery *sc=&g_sc[i];
    int bx=(int)sc->x, bz=(int)sc->z;
    if (bx>=0&&bz>=0&&bx<MW&&bz<MH){ g_block[bz][bx]=0; g_pgrid[bz][bx]=0; }
    g_sc[i]=g_sc[--g_nsc];
    if (i < g_nsc){                                      /* swapped one in: re-point its cell */
        int sx2=(int)g_sc[i].x, sz2=(int)g_sc[i].z;
        if (sx2>=0&&sz2>=0&&sx2<MW&&sz2<MH && g_pgrid[sz2][sx2]==(int8_t)(g_nsc+1))
            g_pgrid[sz2][sx2]=(int8_t)(i+1);
    }
}
static void kill_enemy(Enemy *e);
static void explode_barrel(int idx){
    float bx=g_sc[idx].x, bz=g_sc[idx].z;
    kill_scenery(idx);
    add_boom(bx,bz,1); play(S_BOOM,1.0f);
    for (int e2=0;e2<g_nen;e2++){ Enemy*en=&g_en[e2]; if(!en->alive) continue;
        float dx=en->x-bx, dz=en->z-bz;
        if (dx*dx+dz*dz<1.7f*1.7f){ foe_dmg(en,95); en->hitflash=0.2f; en->stag=0.5f;
            if (en->hp<=0) kill_enemy(en); } }          /* as any other kill: the boss must leave the key */
    { float dx=px-bx, dz=pz-bz;
      if (dx*dx+dz*dz<1.5f*1.5f){ health-=25; hurt=0.22f;
          g_dmgdir=atan2f(bx-px,bz-pz); g_dmgt=0.30f;
          if (health<=0){ health=0; if (g_dm) dm_die(); else { state=ST_DEAD; play(S_DEATH,0.8f); } } } }
    for (int s2=0;s2<g_nsc;s2++){                          /* CHAIN nearby steel barrels */
        if (g_sc[s2].type!=SC_BARREL) continue;
        float dx=g_sc[s2].x-bx, dz=g_sc[s2].z-bz;
        if (dx*dx+dz*dz<1.8f*1.8f){ explode_barrel(s2); break; } }
}
static int pk_room(int must) {      /* a place for one more thing: a new one, one that was picked up, or (for the key) that of a lesser thing */
    if (g_npk < MAX_PK) return g_npk++; for (int i=0;i<g_npk;i++) if (g_pk[i].taken) return i;
    if (must) for (int i=0;i<g_npk;i++) if (g_pk[i].type!=PK_KEY && g_pk[i].type!=PK_KEY2 && g_pk[i].type!=PK_WEAPON) return i; return -1;
}
static void kill_enemy(Enemy *e) {
    e->alive = 0; fl_kills++;
    score += e->type==EN_BOSS ? 2000 : e->type==EN_BRUTE ? 250 : e->type==EN_CMDO ? 200 : e->type==EN_RUSH ? 150 : 100;
    if (e->type==EN_BOSS) {                                /* the boss carries the key */
        int k=pk_room(1); float kx=px-e->x, kz=pz-e->z, kd=sqrtf(kx*kx+kz*kz)+.01f; kx=e->x+kx/kd*.55f; kz=e->z+kz/kd*.55f; if (!can_stand(kx,kz)) { kx=e->x; kz=e->z; }      /* in front of the body, not in it */
        if (k>=0) g_pk[k] = (Pickup){kx, kz, PK_KEY, 0, 0}; else has_key=1;
        { const char*t="PICK UP THE GOLD KEY"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
        msg_t = 2.0f; boss_dead(e);
    } else play(e->type==EN_BRUTE?S_BIGDEATH:S_DEATH, 0.8f);
    if (g_nco < 24) g_co[g_nco++] = (Corpse){e->x, e->z};
    if (mote_frand() < 0.25f && g_npk < MAX_PK)
        g_pk[g_npk++] = (Pickup){e->x, e->z, PK_AMMO, 0, 0};
}
static void splash(float x, float z, int dmg, float r, int pdmg) {   /* detonation: hurts all, pops barrels */
    add_boom(x, z, dmg==WPN[6].dmg ? 2 : 1); if (dmg==WPN[6].dmg) play(S_BREAK, 0.35f); else play(S_BOOM, 0.75f);
    for (int i=0;i<g_nen;i++){ Enemy*en=&g_en[i];
        if (!en->alive) continue;
        float dx=en->x-x, dz=en->z-z;
        if (dx*dx+dz*dz < r*r){ foe_dmg(en,dmg); en->hitflash=0.2f; en->stag=0.4f;
            if (en->hp<=0) kill_enemy(en); }
    }
    if (g_dm && rp_hp>0){ float dx=rp_x-x, dz=rp_z-z;
        if (dx*dx+dz*dz < r*r){ dm_send2('D',(uint8_t)pdmg); rp_hit_t=0.2f; } }
    { float dx=px-x, dz=pz-z;
      if (dx*dx+dz*dz < (r-0.3f)*(r-0.3f)){ health -= pdmg; hurt=0.22f;
          g_dmgdir = atan2f(x-px, z-pz); g_dmgt=0.30f;
          if (health<=0){ health=0; if (g_dm) dm_die(); else { state=ST_DEAD; play(S_DEATH,0.8f); } } } }
    for (int i=0;i<g_nsc;i++)
        if (g_sc[i].type==SC_BARREL){
            float dx=g_sc[i].x-x, dz=g_sc[i].z-z;
            if (dx*dx+dz*dz < r*r){ explode_barrel(i); break; }
        }
}
static void tick_projectiles(float dt) {
    static const float SPD[3] = { 8.5f, 13.0f, 17.0f };  /* fireball / cannonball / plasma */
    for (int i=0;i<12;i++){
        Proj *b=&g_pr[i];
        if (!b->live) continue;
        b->life -= dt;
        float step = SPD[b->kind]*dt;
        b->x += b->dx*step; b->z += b->dz*step;
        int hit = b->life<=0 || is_blocked((int)b->x,(int)b->z);
        if (!hit){ int pi=g_pgrid[(int)b->z][(int)b->x];
            if (pi){ float dx=g_sc[pi-1].x-b->x, dz=g_sc[pi-1].z-b->z;
                     if (dx*dx+dz*dz<0.34f*0.34f) hit=1; } }
        for (int e2=0;e2<g_nen && !hit;e2++){ Enemy*en=&g_en[e2];
            if (!en->alive) continue;
            float dx=en->x-b->x, dz=en->z-b->z;
            if (dx*dx+dz*dz < 0.45f*0.45f) hit=1;
        }
        if (!hit && g_dm && rp_hp>0){ float dx=rp_x-b->x, dz=rp_z-b->z;
            if (dx*dx+dz*dz < 0.45f*0.45f) hit=1; }
        if (hit){
            b->live=0;
            if (b->kind==0)      splash(b->x, b->z, WPN[6].dmg, 1.3f, 6);
            else if (b->kind==1) splash(b->x, b->z, WPN[7].dmg, 1.8f, 18);
            else {                                        /* plasma: direct hit only */
                glow_at(b->x, b->z, 1, 0.22f);
                if (is_blocked((int)b->x,(int)b->z)) wall_hit(b->x-b->dx*(step+.1f), b->z-b->dz*(step+.1f), b->dx, b->dz, 1, 0, 0); else sparks(b->x,.45f,b->z,-b->dx,-b->dz,7,1);
                if (g_dm && rp_hp>0){ float dx=rp_x-b->x, dz=rp_z-b->z;
                    if (dx*dx+dz*dz < 0.6f*0.6f){ dm_send2('D',(uint8_t)WPN[8].dmg); rp_hit_t=0.18f; } }
                for (int e2=0;e2<g_nen;e2++){ Enemy*en=&g_en[e2];
                    if (!en->alive) continue;
                    float dx=en->x-b->x, dz=en->z-b->z;
                    if (dx*dx+dz*dz < 0.6f*0.6f){ foe_dmg(en,WPN[8].dmg); en->hitflash=0.18f;
                        if (en->hp<=0) kill_enemy(en); else play(S_HIT,0.7f); break; }
                }
            }
        }
    }
}
static void fire_weapon(void) {
    if (gun_cd > 0.0f) return;
    int pool = WPN[cur_w].pool;
    if (pool >= 0 && g_am[pool] <= 0) return;
    if (pool >= 0) g_am[pool]--;
    gun_cd = WPN[cur_w].cd;
    if (g_dm) dm_send2('F', (uint8_t)cur_w);          /* peer shows flash + bang */
    if (cur_w!=0 && cur_w!=7 && cur_w!=8) muzzle = 0.09f;   /* knife/cannon/plasma: no flash */
    gun_shot();
    if (cur_w == 0) {                                    /* the KNIFE: silent reach */
        play(S_KNIFE, 0.8f);
        float fx=sinf(yaw), fz=cosf(yaw);
        for (int i = 0; i < g_nen; i++) {
            Enemy *e = &g_en[i];
            if (!e->alive) continue;
            float dx=e->x-px, dz=e->z-pz, d=sqrtf(dx*dx+dz*dz);
            if (d > 1.3f || (dx*fx+dz*fz)/d < 0.75f) continue;
            foe_dmg(e,WPN[0].dmg); e->hitflash=0.18f; e->stag=0.35f; foe_blood(e,fx,fz,e->hp<=0);
            if (e->hp <= 0) kill_enemy(e); else play(S_HIT,0.7f);
            return;
        }
        if (g_dm && rp_hp>0){                            /* the peer is knife-range too */
            float dx=rp_x-px, dz=rp_z-pz, d=sqrtf(dx*dx+dz*dz);
            if (d<1.3f && d>0.001f && (dx*fx+dz*fz)/d>0.75f){
                dm_send2('D',(uint8_t)WPN[0].dmg); rp_hit_t=0.2f; play(S_HIT,0.7f); return; }
        }
        
        return;
    }
    if (WPN[cur_w].proj >= 0) {                          /* flamer / cannon / plasma */
        float fx=sinf(yaw), fz=cosf(yaw);
        add_proj(px+fx*0.5f, pz+fz*0.5f, fx, fz, WPN[cur_w].proj);
        play(gun_sound(cur_w), 0.8f);
        return;
    }
    play(gun_sound(cur_w), 0.8f);
    for (int pel = 0; pel < WPN[cur_w].pellets; pel++) {
        float jyaw = yaw + (WPN[cur_w].pellets>1 ? (mote_frand()-0.5f)*0.24f : 0.0f);
        float fx = sinf(jyaw), fz = cosf(jyaw);
        float cone = cur_w==5 ? 0.975f : (cur_w==3||cur_w==4) ? 0.968f : 0.985f;
        int best = -1; float best_d = 1e9f;
        for (int i = 0; i < g_nen; i++) {
            Enemy *e = &g_en[i];
            if (!e->alive) continue;
            float dx=e->x-px, dz=e->z-pz, d=sqrtf(dx*dx+dz*dz);
            if (d < 0.001f || d > 14.0f) continue;
            if ((dx*fx+dz*fz)/d < cone) continue;
            if (!los(px, pz, e->x, e->z)) continue;
            if (d < best_d) { best_d = d; best = i; }
        }
        float mxs, mys; muzzle_at(&mxs, &mys); mxs = (mxs-64)*(0.35f/91.4f); float gy = 0.5f-(mys-56)*(0.35f/91.4f);
        float gx = px + sinf(yaw)*0.35f + cosf(yaw)*mxs, gz = pz + cosf(yaw)*0.35f - sinf(yaw)*mxs;      /* your muzzle */
        float dmd = 1e9f;
        int dmhit = g_dm && dm_shot_hits(jyaw, cone, 14.0f, &dmd);
        /* march the ray: whatever comes FIRST stops the bullet — a prop (via the
         * grid + its circle), a wall/closed door (is_blocked), or the enemy */
        float lim = best>=0 ? best_d : 14.0f;
        if (dmhit && dmd < lim) lim = dmd;
        float wx2=px, wz2=pz, trav=0; int prop=-1, wall=0;
        while (trav < lim && prop<0 && !wall){
            float nx2=wx2+fx*0.25f, nz2=wz2+fz*0.25f;
            int cx2=(int)nx2, cz2=(int)nz2;
            int pi = (cx2>=0&&cz2>=0&&cx2<MW&&cz2<MH) ? g_pgrid[cz2][cx2] : 0;
            if (pi){
                float dx=g_sc[pi-1].x-nx2, dz=g_sc[pi-1].z-nz2;
                if (dx*dx+dz*dz<0.34f*0.34f) prop=pi-1;
            }
            if (prop<0 && is_blocked(cx2,cz2)) wall=1;
            if (!wall){ wx2=nx2; wz2=nz2; trav+=0.25f; }
        }
        if (prop>=0){                                      /* bullet stops IN the prop */
            add_shot(gx, gy, gz, g_sc[prop].x, 0.35f, g_sc[prop].z, 0);
            int ty=g_sc[prop].type;
            if (ty==SC_BARREL) explode_barrel(prop);
            else if (ty==SC_WBARREL||ty==SC_PLANT||ty==SC_SKULL)
                { if (ty==SC_WBARREL) debris(g_sc[prop].x, g_sc[prop].z, MOTE_RGB565(150,96,50), MOTE_RGB565(92,58,32), 18);
                  else if (ty==SC_PLANT) debris(g_sc[prop].x, g_sc[prop].z, MOTE_RGB565(76,150,50), MOTE_RGB565(140,146,150), 16);
                  else debris(g_sc[prop].x, g_sc[prop].z, MOTE_RGB565(214,204,170), MOTE_RGB565(150,140,112), 16);
                  kill_scenery(prop); play(S_BREAK,0.7f); }
            else add_boom(wx2, wz2, 0);                    /* pillar/statue: just a spark */
        } else if (dmhit && !wall && (best<0 || dmd<=best_d)) {
            add_shot(gx, gy, gz, rp_x, 0.45f, rp_z, 0);
            int dmg = WPN[cur_w].dmg;
            dm_send2('D', (uint8_t)(dmg>255?255:dmg));
            rp_hit_t = 0.2f;
            if (pel==0) play(S_HIT,0.7f);
        } else if (best >= 0 && !wall) {
            Enemy *e = &g_en[best];
            add_shot(gx, gy, gz, e->x, 0.45f, e->z, 0);
            foe_dmg(e, WPN[cur_w].dmg); e->hitflash = 0.18f; if (pel%4==0 || e->hp <= 0) foe_blood(e, fx, fz, e->hp <= 0);
            e->stag = (cur_w==3||cur_w==4) ? 0.4f : 0.25f; /* pain STAGGER (shotguns hit harder) */
            if (e->hp <= 0) kill_enemy(e);
            else if (pel==0) play(S_HIT,0.7f);
        } else {
            float hx, hz; wall_hit(px, pz, fx, fz, 0, &hx, &hz);   /* dust, sparks and a hole where it lands */
            add_shot(gx, gy, gz, hx, 0.42f, hz, 0); if (pel==0) play(S_WALL, dist_gain(sqrtf((hx-px)*(hx-px)+(hz-pz)*(hz-pz))*1.6f,0.1f,0.6f));
        }
    }
}

/* ============================================================== update ===== */
static void keep_best(void) {                          /* the deepest floor and the highest score */
    if (level+1 <= best_floor && score <= best_score) return;
    if (level+1 > best_floor) best_floor=level+1; if (score > best_score) best_score=score;
    if (mote->save){ int b[3]={0x574F4C46,best_floor,best_score}; mote->save(1,b,sizeof b); }
}
#include "brain.inc"
static void g_update(float dt) {
    const MoteInput *in = mote->input();
    if (msg_t > 0 && !boss_named()) msg_t -= dt;
    sound_tick(dt);

    if (state == ST_DEBRIEF) {
        if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_A)) {
            if (level+1 < NUM_FLOORS) { state = ST_DESCEND; g_desct = 1.15f; play(S_STEP,0.8f); }
            else {
                state = ST_WIN;
                keep_best();
            }
        }
    } else if (state == ST_DESCEND) {
        float prev = g_desct;
        g_desct -= dt;
        if ((int)(prev*3.0f) != (int)(g_desct*3.0f)) play(S_STEP, 0.7f);   /* footsteps down the stairs */
        if (g_desct <= 0) { level++; load_level(level); }
    } else if (state == ST_TITLE) {
        int rows = mote->abi_version>=44 ? 4 : 3;   /* DM needs net_lobby */
        int was=g_tsel; if (mote_just_pressed(in, MOTE_BTN_UP)   && g_tsel>0) g_tsel--;
        if (mote_just_pressed(in, MOTE_BTN_DOWN) && g_tsel<rows-1) g_tsel++;
        if (was!=g_tsel) play(S_MOVE,0.8f);
        g_diff = g_tsel<3 ? g_tsel : 1;                   /* DM plays at NORMAL scaling */
        if (mote_just_pressed(in, MOTE_BTN_A) || mote_just_pressed(in, MOTE_BTN_B)) {
            if (g_tsel==3){
                /* the engine lobby connects (USB/LAN/Internet) and resolves an
                 * authority; seed the nonce from it (2 beats 1) so the existing
                 * hello + seed-roll handshake runs unchanged, tie-free */
                int host=0;
                MoteNetCfg cfg={"Grimhold 3D",DM_PROTO,MOTE_NET_ALL};
                if (mote->net_lobby(&cfg,&host)==MOTE_NET_CONNECTED){
                    dm_my_nonce=(uint16_t)(host?2:1);
                    dm_sent_hello=dm_got_hello=dm_started=0; dm_msg_len=0; dm_hello_t=0;
                    state=ST_DMLINK;
                }
            } else { play(S_OK,0.8f); start_game(); }
        }
    } else if (state == ST_DMLINK) {
        dm_hello_t -= dt;
        if (mote->link_status() != MOTE_LINK_CONNECTED) {
            dm_sent_hello=dm_got_hello=0; dm_msg_len=0;   /* (re)connect restarts the handshake */
        } else {
            if (!dm_sent_hello || dm_hello_t<=0){ dm_send_hello(); dm_sent_hello=1; dm_hello_t=0.5f; }
            dm_poll();
            if (dm_got_hello && dm_peer_nonce==dm_my_nonce){   /* 1-in-65536 tie: re-draw */
                dm_my_nonce=(uint16_t)(mote->micros()*2654435761u>>8)^0x5A5Au;
                dm_got_hello=0; dm_send_hello();
            }
            if (dm_started==2){                            /* peer rolled the seed */
                dm_send_hello();
                start_dm(dm_seed);
            } else if (dm_got_hello && dm_my_nonce>dm_peer_nonce){
                dm_send_hello();                           /* peer's link is live — final hello */
                dm_seed=(uint32_t)mote->micros()*2654435761u ^ (dm_my_nonce<<16) ^ dm_peer_nonce;
                { uint8_t m[6]={0xA5,'S',(uint8_t)dm_seed,(uint8_t)(dm_seed>>8),
                                (uint8_t)(dm_seed>>16),(uint8_t)(dm_seed>>24)};
                  dm_send(m,6); }
                start_dm(dm_seed);
            }
        }
        if (mote_just_pressed(in, MOTE_BTN_B)) { dm_stop(); title_scene(); }
    } else if (state != ST_PLAY) {
        if (state==ST_DEAD) keep_best();
        if (mote_just_pressed(in, MOTE_BTN_B)) title_scene();
    } else {
        if (g_dm) {                                        /* deathmatch upkeep, every frame */
            dm_poll();
            dm_rx_age += dt;
            /* v45: the ENGINE keepalives + measures the pipe; a blip shows its own
             * stall banner and recovers — only a real loss (>20s) ends the match */
            if (mote->net_health() == MOTE_NET_LOST && !dm_end) dm_end = 3;
            if (rp_fire_t > 0) rp_fire_t -= dt;
            if (rp_hit_t  > 0) rp_hit_t  -= dt;
            rp_anim += dt;
            { float k = dt*10.0f; if (k>1) k=1;            /* smooth the replicated avatar */
              rp_dx2 += (rp_x-rp_dx2)*k; rp_dz2 += (rp_z-rp_dz2)*k; }
            dm_send_t -= dt;
            if (dm_send_t <= 0) { dm_send_state(); dm_send_t = 1.0f/15; }
            for (int i=0;i<g_npk;i++)                      /* supplies come back in DM */
                if (g_pk[i].taken && g_pkt[i]>0 && g_pkt[i]<1e8f){
                    g_pkt[i]-=dt; if (g_pkt[i]<=0) g_pk[i].taken=0; }
            if (dm_end) {
                if (mote_just_pressed(in, MOTE_BTN_B)) { dm_stop(); title_scene(); }
                goto dm_draw;                              /* world freezes behind the box */
            }
            if (dm_dead_t > 0) {                           /* fragged: brief respawn wait */
                dm_dead_t -= dt;
                if (dm_dead_t <= 0) { health=100; dm_respawn(); hurt=0; }
                goto dm_draw;
            }
        }
        if (mote_just_pressed(in, MOTE_BTN_MENU)) g_showmap = !g_showmap;
        if (g_showmap) { g_time += dt;                     /* map open: world holds still;
                                                              LEFT/RIGHT picks your weapon */
            int dir = mote_just_pressed(in, MOTE_BTN_RIGHT) ?  1
                    : mote_just_pressed(in, MOTE_BTN_LEFT)  ? -1 : 0;
            if (dir) for (int k=1;k<=9;k++){
                int w2=((cur_w+dir*k)%9+9)%9;
                if (owned[w2]){ cur_w=w2; play(S_PICK,0.5f); break; }
            }
            return;
        }
        /* explore: remember what you walk past */
        { int cx0=(int)px, cz0=(int)pz;
          for (int z2=cz0-3; z2<=cz0+3; z2++) for (int x2=cx0-3; x2<=cx0+3; x2++)
              if (x2>=0&&z2>=0&&x2<MW&&z2<MH) g_seen[z2][x2]=1; }
        float fx=sinf(yaw), fz=cosf(yaw), rx=cosf(yaw), rz=-sinf(yaw);
        float mv=0, stf=0, moving=0;
        if (mote_pressed(in, MOTE_BTN_UP))    mv += 1;
        if (mote_pressed(in, MOTE_BTN_DOWN))  mv -= 1;
        if (mote_pressed(in, MOTE_BTN_LB))    stf -= 1;
        if (mote_pressed(in, MOTE_BTN_RB))    stf += 1;
        if (mote_pressed(in, MOTE_BTN_LEFT))  yaw -= 2.4f * dt;
        if (mote_pressed(in, MOTE_BTN_RIGHT)) yaw += 2.4f * dt;
        else if ((mv || stf) && !mote_pressed(in, MOTE_BTN_LEFT)) boss_follow(dt);      /* a thumb can press only one direction of the d-pad: while it walks or steps aside, the view stays with a boss that is already in view */
        float sp = 2.7f;
        float dx = (fx*mv + rx*stf) * sp * dt;
        float dz = (fz*mv + rz*stf) * sp * dt;
        if (dx != 0 && can_stand(px+dx, pz)) { px += dx; moving = 1; }
        if (dz != 0 && can_stand(px, pz+dz)) { pz += dz; moving = 1; }
        g_time += dt;
        if (g_dmgt > 0) g_dmgt -= dt;
        g_pmoving = moving != 0;
        if (moving) {
            float prev = walk_t;
            walk_t += dt * 9.0f;
            if ((int)(prev/3.14159f) != (int)(walk_t/3.14159f)) play(S_STEP, 0.34f);
        }

        /* fire (auto vs semi) */
        int want_fire = WPN[cur_w].autofire ? mote_pressed(in, MOTE_BTN_A)
                                             : mote_just_pressed(in, MOTE_BTN_A);
        if (want_fire) fire_weapon();
        tick_projectiles(dt);
        if (gun_cd > 0) gun_cd -= dt;
        if (muzzle > 0) muzzle -= dt;
        if (hurt > 0)   hurt   -= dt;

        /* B: open the door you face (the EXIT needs the gold key) — or shove a secret wall */
        if (mote_just_pressed(in, MOTE_BTN_B)) {
            int cx=(int)(px+fx*0.9f), cz=(int)(pz+fz*0.9f);
            if (cx>=0&&cz>=0&&cx<MW&&cz<MH&&g_wall[cz][cx]==3) {
                int id=g_doorid[cz][cx];
                if (boss_locked() && ((cx==g_ar.dx && cz==g_ar.dz) || (id>=0 && g_dr[id].isexit))) {
                    { play(S_LOCKED,0.8f); const char*t="THE DOOR IS LOCKED"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
                    msg_t = 1.2f;
                } else if (id>=0 && g_dr[id].issilver && !has_silver) {
                    { play(S_LOCKED,0.8f); const char*t="FIND THE SILVER KEY"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
                    msg_t = 1.5f;
                } else if (id>=0 && g_dr[id].isexit && !has_key) {
                    { play(S_LOCKED,0.8f); const char*t="FIND THE GOLD KEY"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
                    msg_t = 1.5f;
                } else if (id>=0 && !g_dr[id].want) { g_dr[id].want=1; g_dr[id].closet=3.0f; play(S_DOOR,0.7f);
                    if (g_dm) dm_send2('O',(uint8_t)id); }
            }
            else if (!g_dm && cx>=0&&cz>=0&&cx<MW&&cz<MH&&(g_wall[cz][cx]==4||g_wall[cz][cx]==5) && !g_pw.active) {
                /* SECRET: push it away from you, two cells */
                int dx = (fabsf(fx)>fabsf(fz)) ? (fx>0?1:-1) : 0;
                int dz = dx ? 0 : (fz>0?1:-1);
                g_pw = (PushWall){cx,cz,dx,dz,0,1,0};
                play(S_SECRET, 0.9f);
                score += 500; fl_secrets++;
            }
        }
        /* animate the moving secret wall */
        if (g_pw.active) {
            g_pw.t += dt * 1.3f;
            if (g_pw.t >= 1.0f) {
                int nx=g_pw.ix+g_pw.dx, nz=g_pw.iz+g_pw.dz;
                int kv=g_wall[g_pw.iz][g_pw.ix];              /* carry the flavour along */
                g_wall[g_pw.iz][g_pw.ix]=0; g_block[g_pw.iz][g_pw.ix]=0;
                g_pw.steps++;
                int fx2=nx+g_pw.dx, fz2=nz+g_pw.dz;
                int can_go = g_pw.steps<2 && fx2>0 && fz2>0 && fx2<MW-1 && fz2<MH-1 &&
                             !g_block[nz][nx] && !g_block[fz2][fx2] && g_wall[fz2][fx2]==0 &&
                             !pickup_at(fx2,fz2);                /* never berth ON loot */
                g_wall[nz][nx]=(uint8_t)kv; g_block[nz][nx]=1;   /* settle into the next cell */
                if (can_go) { g_pw.ix=nx; g_pw.iz=nz; g_pw.t=0; }
                else g_pw.active=0;
            }
        }
        for (int i = 0; i < g_ndr; i++) {
            Door *d = &g_dr[i];
            Door *pr = d->link>=0 ? &g_dr[d->link] : 0;
            if (pr && pr->want && !d->want) { d->want=1; d->closet=pr->closet; }   /* double doors open as one */
            int occupied = ((int)px==d->ix && (int)pz==d->iz) ||
                           (pr && (int)px==pr->ix && (int)pz==pr->iz);
            if (d->want) {
                d->open += dt*2.5f; if (d->open>1) d->open=1;
                if (d->open>=1 && !occupied) {
                    d->closet -= dt;
                    if (d->closet<=0) { d->want=0; if (pr) pr->want=0; }
                }
                else if (occupied) { d->closet = 1.0f; if (pr) pr->closet = 1.0f; }
            } else if (occupied) { d->want=1; d->closet=1.0f; }   /* never entomb the player */
            else { d->open -= dt*2.5f; if (d->open<0) d->open=0; }
        }

        /* pickups */
        for (int i = 0; i < g_npk; i++) {
            Pickup *p = &g_pk[i];
            if (p->taken) continue;
            float ddx=p->x-px, ddz=p->z-pz;
            if (ddx*ddx+ddz*ddz < 0.32f) {
                p->taken = 1; play(p->type==PK_WEAPON?S_GUN:p->type==PK_KEY||p->type==PK_KEY2?S_KEY:p->type==PK_TREAS?S_TREASURE:p->type==PK_HEALTH||p->type==PK_HEALTH2?S_HEAL:S_PICK, 0.8f);
                if (g_dm){ dm_send2('T',(uint8_t)i); g_pkt[i]=22.0f; }
                if (p->type==PK_AMMO) g_am[0] += 15;
                else if (p->type==PK_AMMO2) g_am[0] += 35;
                else if (p->type==PK_FUEL)  g_am[1] += 25;
                else if (p->type==PK_BALLS) g_am[2] += 4;
                else if (p->type==PK_CELLS) g_am[3] += 30;
                else if (p->type==PK_HEALTH) { health += 25; if (health>100) health=100; }
                else if (p->type==PK_HEALTH2){ health += 60; if (health>100) health=100; }
                else if (p->type==PK_KEY) { has_key=1; msg_t=1.4f;
                    { const char*t="GOLD KEY FOUND"; char*b=g_msg; while(*t)*b++=*t++; *b=0; } }
                else if (p->type==PK_KEY2) { has_silver=1; msg_t=1.4f;
                    { const char*t="SILVER KEY FOUND"; char*b=g_msg; while(*t)*b++=*t++; *b=0; } }
                else if (p->type==PK_TREAS) {
                    static const int TSCORE[6]={100,300,200,250,500,150};   /* chalice crown chest gold idol card */
                    score += TSCORE[p->variant]; fl_treas++;
                }
                else if (p->type==PK_WEAPON) {
                    int nw = p->variant;
                    if (nw >= 2 && nw <= 8 && !owned[nw]) {
                        static const int GIFT[9]={0,0,25,12,12,40,30,4,40};
                        owned[nw]=1; cur_w=nw; { const char*t=GUN_NM[nw]; char*b=g_msg; while(*t)*b++=*t++; *b=0; } msg_t=1.4f;
                        int pl=WPN[nw].pool; if (pl>=0) g_am[pl]+=GIFT[nw];
                    } else g_am[0] += 20;                 /* dupe: bullets instead */
                }
            }
        }

        /* loot bags (DM): claim a dead player's dropped arsenal */
        if (g_dm) for (int i=0;i<MAX_DROP;i++){
            Drop *dr=&dm_drop[i];
            if (!dr->live) continue;
            float ddx=dr->x-px, ddz=dr->z-pz;
            if (ddx*ddx+ddz*ddz >= 0.32f) continue;
            if (dm_dead_t>0) continue;                    /* no looting from the floor */
            dr->live=0; dm_send2('G',dr->id);
            play(S_GUN,0.8f);
            {   static const int GIFT[9]={0,0,25,12,12,40,30,4,40};
                int best=1;
                for (int k=2;k<9;k++) if (dr->mask&(1u<<(k-2))){
                    if (!owned[k]){ owned[k]=1;
                        int pl=WPN[k].pool; if (pl>=0) g_am[pl]+=GIFT[k]; }
                    else g_am[0]+=10;
                    best=k;
                }
                cur_w=best;
                msg_t=1.4f;
                { const char*t="YOU TOOK THEIR GUNS"; char*b=g_msg; while(*t)*b++=*t++; *b=0; }
            }
        }

        /* enemies */
        int alive = 0; g_look = 0;
        for (int i = 0; i < g_nen; i++) {
            Enemy *e = &g_en[i];
            if (e->hitflash > 0) e->hitflash -= dt;
            if (e->type==EN_BOSS) { boss_step(e, dt); if (state != ST_PLAY) break; continue; }
            if (e->fireanim > 0) e->fireanim -= dt;
            if (!e->alive) continue;
            alive++;
            /* per-type stats: guard / brute / RUSHER (fast melee) / COMMANDO / BOSS */
            static const float T_RNG[5]={9.0f,10.0f,11.0f,10.0f,12.0f};
            static const float T_FCD[5]={1.4f,1.35f,0.7f,1.5f,1.3f};
            float rng=T_RNG[e->type], fcd=T_FCD[e->type];
            float ddx=px-e->x, ddz=pz-e->z, d=sqrtf(ddx*ddx+ddz*ddz);
            int see = (d < rng) && los(e->x, e->z, px, pz); e->seen = see;
            if (see && !e->alerted) { e->alerted=1; play(S_ALERT, dist_gain(d,0.15f,0.55f)); }
            if (e->alerted) foe_move(i, see, d < .001f ? .001f : d, dt); if (state != ST_PLAY) break;
            if (e->stag > 0) { e->stag -= dt; continue; }      /* staggered: no fire */
            if (g_ego[i]) { float ax=g_etx[i]-e->x, az=g_etz[i]-e->z, r=sqrtf(ax*ax+az*az), st=1.7f*dt; if (r<=st) { e->x=g_etx[i]; e->z=g_etz[i]; g_ego[i]=0; } else { e->x+=ax/r*st; e->z+=az/r*st; } }
            /* what they do in sight is in brain.inc.  Out of sight, an alerted enemy still walks
             * a cell closer every second or so: turn your back on a room and it isn't where you left it. */
            e->relot -= dt;
            if (e->alerted && !see && !e->ph && e->relot <= 0 && d > 2.6f) {
                e->relot = 0.8f + mote_frand()*0.8f;
                int ex=(int)e->x, ez=(int)e->z;
                int sxs = (px>e->x)?1:(px<e->x)?-1:0, szs=(pz>e->z)?1:(pz<e->z)?-1:0;
                int tx = ex, tz = ez;
                if (mote_frand()<0.5f && sxs) tx += sxs; else if (szs) tz += szs; else if (sxs) tx += sxs;
                if (tx>0&&tz>0&&tx<MW-1&&tz<MH-1 && !g_block[tz][tx] && g_wall[tz][tx]==0
                    && !prop_hits(tx+0.5f, tz+0.5f, 0.30f)){
                    float nx2=tx+0.5f, nz2=tz+0.5f;
                    if (!los(nx2, nz2, px, pz) || (nx2-px)*(nx2-px)+(nz2-pz)*(nz2-pz) > 3.5f*3.5f)
                        { g_etx[i]=nx2; g_etz[i]=nz2; g_ego[i]=1; }
                }
            }
            e->firecd -= dt;
            if (see && e->firecd <= 0 && e->type != EN_RUSH) {
                {
                    e->firecd = fcd; e->fireanim = 0.28f; if (e->type==EN_CMDO) e->side = 2;      /* it has shot: now it hides */
                    play(S_ENEMY, dist_gain(d, 0.12f, 0.6f));
                    /* they can MISS: harder at range, harder still if you keep moving */
                    float acc = 0.85f - d*0.055f - (g_pmoving ? 0.22f : 0.0f) + (g_diff-1)*0.10f;
                    if (e->type==EN_CMDO || e->type==EN_BOSS) acc += 0.12f;   /* the elites aim */
                    if (acc < 0.18f) acc = 0.18f;
                    int lands = (d < rng) && (mote_frand() < acc);
                    {   /* TRACER from the gun: to your chest on a hit, whizzing PAST on a miss */
                        float gy = e->type==EN_BOSS ? 0.52f : 0.45f;
                        float tx2 = px, tz2 = pz;
                        if (!lands){ float mo=(mote_frand()<0.5f?-1.0f:1.0f)*(0.5f+mote_frand()*0.7f);
                            float pxn=-ddz/d, pzn=ddx/d;      /* perpendicular */
                            tx2 = px + pxn*mo + ddx/d*1.5f; tz2 = pz + pzn*mo + ddz/d*1.5f; }
                        add_shot(e->x, gy, e->z, tx2, 0.45f, tz2, 1);
                    }
                    if (lands) {
                        int dmg = e->type==EN_BOSS ? 18 + (int)(mote_frand()*14)
                                : e->type==EN_BRUTE ? 15 + (int)(mote_frand()*13)
                                : e->type==EN_CMDO  ? 17 + (int)(mote_frand()*13)
                                :  6 + (int)(mote_frand()*8);
                        dmg = (dmg * (g_diff==0 ? 37 : g_diff==2 ? 63 : 54)) / 40;
                        health -= dmg; hurt = 0.22f; if (health>0) play(S_HURT,0.8f);
                        g_dmgdir = atan2f(e->x-px, e->z-pz); g_dmgt = 0.30f;
                        if (health <= 0) { health = 0; state = ST_DEAD; play(S_DEATH,0.8f); }
                    }
                }
            }
        }

        /* stepping THROUGH the green exit door: tally up, then descend */
        if (!g_dm && g_exi >= 0 && (int)px == g_exi && (int)pz == g_ezi) {
            score += 500;
            if (fl_kills >= fl_kills_tot && fl_kills_tot > 0) score += 300;
            if (fl_treas >= fl_treas_tot && fl_treas_tot > 0) score += 300;
            state = ST_DEBRIEF; play(S_CLEAR,0.8f);
        }
        fl_time += dt;
    }

    dm_draw:;
    draw_prepare(dt);
}

static const MoteGameVtbl k_vtbl = {
    .init = g_init,
    .update = g_update,
    .render_band = view_band,
    .overlay = g_overlay,
    .config = { 0 },
};
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Grimhold 3D", "austinio7116");
MOTE_GAME_VERSION("2.2.2");
