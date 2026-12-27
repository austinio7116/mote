#include "rules.h"
#include <string.h>
#ifdef DESIGN
int g_off;                          /* the test players can do without a rule: 1 smoke, 2 colour, 4 links, 8 clash (nothing is blocked) */
#define OFF(x) (g_off & (x))
#else
#define OFF(x) 0
#endif
#define SH K_SHELL
#define ANY(x, y) ((L & L_DYE) || (x) == (y))
const Card CARDS[NCARD] = {           /*  style     kind cost col  bright hang smoke x n */
 [C_PEONY]  ={"PEONY",      S_BASIC, SH,1,RED,  6,1,1,X_NONE,0}, [C_COMET] ={"COMET",      S_BASIC, SH,1,BLUE, 5,1,0,X_NONE,0},
 [C_CROWN]  ={"CROWN",      S_BASIC, SH,2,GOLD,12,1,1,X_NONE,0}, [C_MEND]  ={"PAPER LAMP", S_BASIC, SH,1,PLAIN,5,1,0,X_HEAL,3},
 [C_MATCH]  ={"LONG MATCH", S_BASIC, SH,0,GOLD, 2,1,0,X_DRAW,1},
 [C_CRACKER]={"CRACKER",    S_CHAIN, SH,0,RED,  3,1,0,X_NONE,0}, [C_RUNNER]={"RUNNER",S_CHAIN,SH,1,BLUE,7,1,0,X_RUN,4},
 [C_CORD]   ={"QUICK CORD", S_CHAIN, K_LASTING,1,PLAIN,0,0,0,X_NONE,P_CORD}, [C_LASTPOP]={"LAST POP",S_CHAIN,SH,1,GOLD,7,1,0,X_LAST,5},
 [C_WILLOW] ={"WILLOW",S_WILLOW,SH,2,GOLD,7,3,0,X_NONE,0}, [C_WEEP]  ={"WEEPING BLUE",S_WILLOW,SH,1,BLUE,4,3,0,X_NONE,0},
 [C_RAIN]   ={"GOLDEN RAIN",S_WILLOW,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_RAIN}, [C_BROCADE]={"BROCADE",S_WILLOW,SH,2,RED,6,3,0,X_TAIL,2},
 [C_EGGS]={"DRAGON EGGS",S_SMOKE,SH,1,GOLD,6,1,1,X_EGGS,2}, [C_NIGHT] ={"NIGHT BLOOM",S_SMOKE,SH,1,BLUE,7,1,0,X_NIGHT,4},
 [C_FAN]    ={"HEAVY AIR",  S_SMOKE, K_LASTING,1,PLAIN,0,0,0,X_NONE,P_FAN}, [C_VEIL] ={"VEIL",     S_SMOKE, SH,0,PLAIN,1,1,2,X_VEIL,0},
 [C_SLEEPER]={"SLEEPER",S_FINALE,SH,1,RED,7,1,1,X_SLEEP,0}, [C_GREAT] ={"GREAT SHELL",S_FINALE,SH,3,GOLD,30,1,2,X_NONE,0},
 [C_STOKE]  ={"STOKER",     S_FINALE,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_STOKE}, [C_BANK]={"BANKED FIRE",S_FINALE,SH,1,BLUE,9,1,0,X_SLEEP,6},
 [C_ECHO]={"ECHO",S_MIRROR,SH,1,PLAIN,8,1,0,X_ECHO,0}, [C_THIEF] ={"THIEF'S MATCH",S_BASIC,SH,1,RED,10,1,0,X_THIEF,0},
 [C_GLASS]  ={"LOOKING GLASS",S_MIRROR,SH,1,PLAIN,4,1,0,X_GLASS,0}, [C_FOX]={"FOX MASK",S_MIRROR,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_FOX},
 [C_WALL]   ={"LANTERN WALL",S_BASIC,SH,1,GOLD, 13,1,0,X_WALL,0},  [C_KNOT] ={"DOUBLE KNOT",S_CHAIN,SH,1,RED,6,1,0,X_KNOT,6},
 [C_WISTERIA]={"WISTERIA",S_WILLOW,SH,2,BLUE,5,4,0,X_NONE,0},  [C_LIGHT]={"LIGHTHOUSE", S_SMOKE, SH,1,GOLD, 9,1,1,X_PIERCE,0},
 [C_GUN]    ={"OLD CANNON",S_FINALE,SH,0,RED,4,1,1,X_SLEEP,4}, [C_ENDING]={"LAST LIGHT",S_FINALE,SH,2,GOLD,12,1,0,X_END,0},
 [C_TWIN]   ={"TWIN STARS",S_MIRROR,SH,1,BLUE,10,1,0,X_TWIN,0},  [C_MOONF]={"MOONFLOWER", S_BASIC, SH,2,PLAIN,10,1,0,X_LEECH,0},
 [C_STORE]  ={"POWDER STORE",S_FINALE,K_LASTING,2,PLAIN,0,0,0,X_NONE,P_STORE}, [C_LAMPS]={"LAMP KEEPER",S_BASIC,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_LAMPS},
 [C_MOUNT]  ={"RISING SHOW",S_BASIC,K_LASTING,3,PLAIN,0,0,0,X_NONE,P_MOUNT}, [C_WIND]={"SEA MIST",S_SMOKE,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_WIND},
 [C_WATER]  ={"STILL WATER",S_BASIC,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_WATER}, [C_HANDS]={"NIMBLE HANDS",S_CHAIN,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_HANDS},
 [C_NOTE]   ={"OPENING NOTE",S_WILLOW,K_LASTING,2,PLAIN,0,0,0,X_NONE,P_NOTE},
 [C_SPARKLER]={"SPARKLER",  S_CHAIN, SH,0,GOLD, 2,2,0,X_NONE,0},  [C_RELAY]={"RELAY",S_CHAIN,SH,1,BLUE,9,1,0,X_RELAY,1},
 [C_WHEEL]  ={"FIRE WHEEL",S_CHAIN,SH,2,RED,12,1,0,X_WHEEL,0}, [C_DANCE]={"DRAGON DANCE",S_CHAIN,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_DANCE},
 [C_FUSE]   ={"LONG FUSE",  S_CHAIN, K_LASTING,1,PLAIN,0,0,0,X_NONE,P_FUSE}, [C_STRING]={"STAR STRING",S_CHAIN,SH,2,BLUE,3,1,0,X_FILL,0},
 [C_SPARROW]={"SPARROWS",   S_CHAIN, SH,0,RED,  1,1,0,X_RUN,2},
 [C_DANDY]  ={"DANDELION",  S_WILLOW,SH,0,BLUE, 1,3,0,X_NONE,0},  [C_HONEY]={"HONEYSUCKLE",S_WILLOW,SH,1,GOLD,6,2,0,X_NONE,0},
 [C_FLIES]  ={"FIREFLIES",S_WILLOW,SH,1,RED,6,1,0,X_NEST,5},  [C_BREATH]={"LONG BREATH",S_WILLOW,SH,0,BLUE,1,1,0,X_STRETCH,2},
 [C_CASCADE]={"CASCADE",S_WILLOW,SH,3,GOLD,5,5,0,X_TAIL,2},  [C_AFTER]={"AFTERGLOW",  S_WILLOW,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_AFTER},
 [C_FOGLAMP]={"FOG LAMP",   S_SMOKE, SH,1,GOLD, 9,1,1,X_FOGLAMP,3},[C_FOXFIRE]={"FOX FIRE", S_SMOKE, SH,1,BLUE, 5,1,0,X_FOXFIRE,0},
 [C_SOOT]   ={"BLACK RAIN", S_SMOKE, K_LASTING,1,PLAIN,0,0,0,X_NONE,P_SOOT}, [C_FALL]={"NIGHTFALL",S_SMOKE,SH,1,PLAIN,8,1,0,X_FALL,0},
 [C_OWL]    ={"OWL EYES",   S_SMOKE, K_LASTING,1,PLAIN,0,0,0,X_NONE,P_OWL},
 [C_MUM]={"CHRYSANTHEMUM",S_FINALE,SH,2,GOLD,15,1,1,X_FIRED,1}, [C_THRIFT]={"LAST COIN",  S_FINALE,SH,0,RED,  4,1,0,X_THRIFT,6},
 [C_COUNT]  ={"COUNTDOWN",S_FINALE,SH,1,BLUE,8,1,0,X_COUNT,4}, [C_GRAND]={"GRAND FINALE",S_FINALE,SH,3,RED,18,1,0,X_GRAND,6},
 [C_KING]   ={"KING OF SHELLS",S_FINALE,SH,3,GOLD,20,1,1,X_SLEEP,0},[C_HOARD]={"DRY CELLAR",S_FINALE,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_HOARD},
 [C_STROBE]={"STROBE",S_BASIC,SH,2,PLAIN,8,1,0,X_TWICE,0}, [C_GLITTER]={"GLITTER",S_COLOUR,SH,1,GOLD,9,1,0,X_GLITTER,4},
 [C_MOCK]   ={"MOCKINGBIRD",S_MIRROR,SH,1,PLAIN,7,1,0,X_MOCK,60}, [C_HALL] ={"HALL OF MIRRORS",S_MIRROR,K_LASTING,2,PLAIN,0,0,0,X_NONE,P_HALL},
 [C_RETURN] ={"FULL MOON",S_MIRROR,SH,2,PLAIN,8,1,0,X_RETURN,0},
 [C_OPERA]={"RED OPERA",S_COLOUR,SH,1,RED,9,1,0,X_SAME,5},  [C_TIDE]={"BLUE TIDE",S_COLOUR,SH,1,BLUE,9,1,0,X_SAME,5},
 [C_PARADE]={"GOLD PARADE",S_COLOUR,SH,1,GOLD,9,1,0,X_SAME,5},  [C_RAINBOW]={"RAINBOW",S_COLOUR,SH,2,PLAIN,16,1,0,X_RAINBOW,8},
 [C_PAINT]  ={"PAINTED SKY",S_COLOUR,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_PAINT}, [C_DYE]={"DYE HOUSE",S_COLOUR,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_DYE},
 [C_SCREEN] ={"PAPER SCREEN",S_BASIC,SH,0,PLAIN,5,1,0,X_WALL,0},  [C_BOAT] ={"POWDER BOAT",S_BASIC, SH,0,GOLD, 1,1,0,X_POWDER,1},
 [C_CROWD]  ={"FULL HOUSE",S_BASIC,SH,1,RED,7,1,0,X_DRAW,2},  [C_STORM]={"STORM LAMP",S_BASIC,K_LASTING,1,PLAIN,0,0,0,X_NONE,P_STORM},
 [C_PHOENIX]={"PHOENIX",S_BASIC,SH,3,RED,16,1,0,X_PHOENIX,6},
 [C_CROSS]  ={"CROSSETTE",S_CHAIN,SH,1,BLUE,7,1,0,X_SPLIT,0},  [C_KALEI]={"KALEIDOSCOPE",S_MIRROR,SH,2,PLAIN,10,1,0,X_KALEI,0},
 [C_PALM]   ={"GOLDEN PALM",S_WILLOW,SH,2,GOLD,7,3,1,X_RUN,2},     [C_SATURN]={"SATURN",S_COLOUR,SH,1,RED,9,1,0,X_SATURN,5},
 [C_BUTTER] ={"BUTTERFLY",S_MIRROR,SH,2,BLUE,17,1,0,X_OPPOSE,0},  [C_FALLS]={"NIAGARA",S_WILLOW,SH,2,PLAIN,4,1,0,X_FALLS,0},
 [C_HEART]  ={"RED HEART",S_COLOUR,SH,1,RED,9,1,0,X_HEART,0},   [C_SHOOT]={"SHOOTING STARS",S_COLOUR,SH,1,BLUE,8,1,0,X_SHOOT,0},
 [C_SUNS]   ={"THOUSAND SUNS",S_FINALE,SH,3,RED,10,1,2,X_SUNS,0},   [C_SNAKES]={"SERPENTS",  S_CHAIN, SH,0,PLAIN,2,1,1,X_SNAKE,1},
};
#define U_ UNCOMMON
#define R_ RARE
const uint8_t RARITY[NCARD] = {                                   /* the rest are common */
 [C_CORD] = U_, [C_HANDS] = U_, [C_RELAY] = U_, [C_WHEEL] = U_, [C_DANCE] = R_, [C_FUSE] = R_, [C_STRING] = R_,
 [C_RAIN] = U_, [C_NOTE] = R_, [C_BROCADE] = U_, [C_WISTERIA] = U_, [C_FLIES] = U_, [C_BREATH] = U_, [C_CASCADE] = R_, [C_AFTER] = R_,
 [C_FAN] = U_, [C_WIND] = U_, [C_FOXFIRE] = U_, [C_LIGHT] = U_, [C_SOOT] = R_, [C_FALL] = R_, [C_OWL] = R_,
 [C_STOKE] = U_, [C_ENDING] = U_, [C_THRIFT] = U_, [C_COUNT] = U_, [C_GREAT] = U_, [C_STORE] = R_, [C_GRAND] = R_, [C_KING] = R_, [C_HOARD] = R_,
 [C_FOX] = U_, [C_TWIN] = U_, [C_MOCK] = U_, [C_WATER] = R_, [C_HALL] = R_, [C_RETURN] = R_,
 [C_RAINBOW] = U_, [C_PAINT] = U_, [C_DYE] = U_, [C_BOAT] = U_, [C_CROWD] = U_, [C_LAMPS] = U_, [C_MOONF] = U_, [C_MOUNT] = R_, [C_STORM] = R_, [C_PHOENIX] = R_,
 [C_KALEI] = R_, [C_PALM] = U_, [C_BUTTER] = U_, [C_FALLS] = R_, [C_SHOOT] = U_, [C_SUNS] = R_, [C_STROBE] = U_, [C_GLITTER] = U_, [C_MUM] = U_ };
/* what is offered. The four you start with never are */
static int starter(int c) { return c == C_PEONY || c == C_COMET || c == C_CROWN || c == C_MATCH; }
int card_roll(uint32_t *g, int depth, int rare, int style) {
    int q = (int)(rnd(g) % 100), want = rare == 1 ? RARE : rare == 2 ? UNCOMMON : rare == 3 ? COMMON : q < 5 + depth ? RARE : q < 38 + 2 * depth ? UNCOMMON : COMMON, n = 0, c;
    for (c = 0; c < NCARD; c++) n += RARITY[c] == want && !starter(c) && (!style || CARDS[c].style == style); if (!n) return card_roll(g, depth, rare, 0);
    n = (int)(rnd(g) % (uint32_t)n); for (c = 0; c < NCARD; c++) if (RARITY[c] == want && !starter(c) && (!style || CARDS[c].style == style) && !n--) break; return c;
}
int offer_make(uint32_t *g, int depth, int rare, const int *deck, int nd, int *out, int n) {
    int have[NSTYLE] = { 0 }, st = 0, also = 0; for (int i = 0; i < nd; i++) { int c = deck[i] & (UPG - 1); if (!starter(c) && CARDS[c].style) { have[CARDS[c].style]++; if (rnd(g) % 3 == 0) also = CARDS[c].style; } }
    for (int k = 1, o = (int)(rnd(g) % (NSTYLE - 1)); k < NSTYLE; k++, o++) { int q = 1 + o % (NSTYLE - 1); if (have[q] && (!st || have[q] > have[st])) st = q; }
    for (int i = 0; i < n; i++) for (int t = 0; t < 60; t++) {
        int c = out[i] = card_roll(g, depth, rare < 0 ? "\3\2\0\1"[i & 3] : rare, t > 20 ? 0 : i == 0 ? st : i == 1 ? also : 0), bad = 0; for (int j = 0; j < i; j++) bad |= (out[j] & (UPG - 1)) == c; if (CARDS[c].kind == K_LASTING) for (int j = 0; j < nd; j++) bad |= (deck[j] & (UPG - 1)) == c; if (!bad) break; }      /* never a lasting card you already have */
    return st;
}
int up_value(int k) { const Card *c = &CARDS[k]; return c->kind == K_LASTING ? 0 : c->x == X_WALL ? 4 : c->hang > 1 || c->x == X_TWIN || !c->cost ? 2 : c->cost + 2; }
int up_cost(int code) { const Card *c = &CARDS[code & (UPG - 1)]; return c->cost - ((code & UPG) && c->kind == K_LASTING && c->cost); }
uint32_t rnd(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
/* One show. First the light: every shell is placed, with all it gains, and leaves its smoke. Then the clash: beat by beat, yours against theirs. */
void show_run(const Show *s, Result *r) {
    int hang[BEATS + 16], smoke[BEATS + 4], wall[BEATS], clear[BEATS + 16], thorn[BEATS], foefog[BEATS]; memset(hang, 0, sizeof hang); memset(smoke, 0, sizeof smoke); memset(wall, 0, sizeof wall); memset(clear, 0, sizeof clear); memset(thorn, 0, sizeof thorn); memset(foefog, 0, sizeof foefog); memset(r, 0, sizeof *r); r->killbeat = -1; r->copy = -1;
    struct { int8_t to, col; int16_t v; int8_t up, at; } lit[BEATS]; int nl = 0; unsigned chain = 0, all = 0, prev = 0, topm = 0, knotm = 0, glitm = 0, snakem = 0, colm[4] = { 0 }, smk[BEATS + 4] = { 0 };                      /* every shell so far: until when it hangs, and how bright it is at its end */
    const unsigned L = s->lasting, M = s->charms; const FoeKind *F = &FOES[s->kind]; int run = (L & L_FUSE) ? s->link : 0, last = 0, lastlen = 1, nth = 0, knot = 0, longer = 0, glit = 0, top = 0, sum = 0, beats = 0, seen[4] = { 0 }, paint[3], soft = F->shield, fired = s->fired;
    for (int k = 0; k < 3; k++) paint[k] = s->paint[k]; for (int b = 0; b < BEATS; b++) hang[b] = s->over[b], smoke[b] = s->haze[b] + (b < F->fog);
    for (int b = 0; b < BEATS; b++) {
        const Foe *f = &s->foe[b]; const Shell *h = &s->sky[b];
        if (h->card >= 0) {
            const Card *c = &CARDS[h->card]; const int x = c->x, col = c->col, n = c->n, sk = smoke[b], fox = (L & L_FOX) ? 8 : 0; int v = c->bright + h->bonus + s->grow + knot + glit, len = c->hang, up = x == X_TAIL ? n : 0, alight = 0; const int bare = c->bright + h->bonus - h->rack; unsigned src = (knot ? knotm : 0) | (glit ? glitm : 0) | (longer ? snakem : 0), same = (L & L_DYE) ? all : colm[col]; knot = x == X_KNOT ? n : 0; nth++; if ((L & L_HOARD) && h->rack > 0) v += h->rack;
            for (int k = 0; k < nl; k++) alight += lit[k].to >= b; alight += s->over[b] > 0;
            const int reds = (L & L_DYE) ? seen[0] + seen[1] + seen[2] + seen[3] : seen[col];
            if (run && (x == X_RUN || x == X_LAST || x == X_WHEEL || (L & L_CORD) || ((L & L_DANCE) && run % 3 == 2))) src |= chain; if (x == X_NIGHT || x == X_FOXFIRE || x == X_FOGLAMP) src |= smk[b]; if (x == X_EGGS) for (int k = 0; k < BEATS; k++) src |= smk[k];
            if (x == X_NEST) for (int k = 0; k < nl; k++) if (lit[k].to >= b) src |= 1u << lit[k].at; if (x == X_ECHO || x == X_KALEI) src |= prev; if (x == X_MOCK) src |= topm; if (x == X_SUNS || x == X_FIRED || x == X_GRAND || x == X_RAINBOW) src |= all; if (x == X_SATURN) src |= colm[0] | colm[1] | colm[2]; if (x == X_SAME || x == X_SHOOT || x == X_HEART || ((L & L_PAINT) && col != PLAIN)) src |= same;
            switch (x) {
            case X_RUN: case X_LAST: v += n * run; break; case X_NIGHT: v += n * sk; break; case X_NEST: v += n * alight; break; case X_COUNT: v += n * s->round; break; case X_GRAND: v += n * beats; break; case X_THRIFT: v += n * s->spare; break;
            case X_ECHO: v += last + fox; len = lastlen; break; case X_KALEI: v += 2 * last + fox; break; case X_MOCK: v += (top > n ? n : top) + fox; break; case X_GLASS: v += f->bright; break; case X_SUNS: v += sum; break; case X_FIRED: v += fired / n; break;
            case X_SAME: v += n * reds; break; case X_SHOOT: len += reds > 5 ? 5 : reds; break; case X_HEART: r->heal += 1 + reds; break; case X_SATURN: v += (L & L_DYE) ? 3 * n : n * ((seen[0] > 0) + (seen[1] > 0) + (seen[2] > 0)); break;
            case X_RAINBOW: { int all = 0, t[4] = { 0 }; for (int k = 0; k < BEATS; k++) if (s->sky[k].card >= 0) t[CARDS[s->sky[k].card].col]++, all++; v += n * ((L & L_DYE) ? (all > 1 ? 3 : 0) : (t[0] > 0) + (t[1] > 0) + (t[2] > 0)); } break;
            case X_EGGS: for (int k = 0; k < BEATS; k++) v += n * smoke[k]; break; case X_FOXFIRE: len += sk > 4 ? 4 : sk; break; case X_FALLS: len = BEATS - b; break; }
            if (L & L_PAINT) { if (L & L_DYE) v += paint[0] + paint[1] + paint[2]; else if (col != PLAIN) v += paint[col]; if (col != PLAIN) paint[col]++; else if (L & L_DYE) paint[0]++; }
            if (L & L_CORD) v += run; if (CH(M, M_REDINK) && ANY(col, RED)) v++; if (CH(M, M_GOLDINK) && ANY(col, GOLD)) v++; if (CH(M, M_BLUEINK) && ANY(col, BLUE)) v++;
            if (CH(M, M_FUNNEL) && nth == 1) v += 3; if (CH(M, M_THREAD) && nth % 3 == 0) v += 5; if (x == X_END && b == BEATS - 1) v *= 3; if (x == X_WHEEL && run) v *= 2; if ((L & L_DANCE) && run % 3 == 2) v *= 2;
            if ((L & L_NOTE) && nth == 1 && x != X_WALL) len += 2; if (x != X_WALL) len += longer, longer = 0; if (x == X_SNAKE) longer = n; if ((L & L_RAIN) && len > 1) len++, up++; if (v > 240) v = 240; if (len > 12) len = 12;
            if (F->dim && col == F->dim - 1) v = (v + 1) / 2; if (F->brief && len > 1) len -= F->brief; if (F->dodge && nth == 1 && x != X_WALL) len = 0; if (F->thorn) thorn[b]++;
            if (x == X_STRETCH) for (int k = 0; k < nl; k++) if (lit[k].to >= b) for (int j = 0; j < n && lit[k].to < BEATS + 14; j++) { lit[k].to++; lit[k].v = (int16_t)(lit[k].v + lit[k].up); hang[lit[k].to] += lit[k].v; }
            const int hits = x == X_TWICE ? 2 : 1; if (x == X_WALL) wall[b] += v; else for (int k = 0; k < len; k++) { hang[b + k] += (v + up * k) * hits; if (x == X_PIERCE) clear[b + k] = 1; }
            if (x != X_WALL && len > 0) { lit[nl].to = (int8_t)(b + len - 1); lit[nl].col = (int8_t)col; lit[nl].up = (int8_t)up; lit[nl].at = (int8_t)b; lit[nl++].v = (int16_t)((v + up * (len - 1)) * hits); }
            if (x == X_FILL) for (int k = b + 1; k < BEATS; k++) if (s->sky[k].card < 0) hang[k] += v; if (x == X_SPLIT) hang[b + 1] += (v + 1) / 2; if (x == X_OPPOSE && b != BEATS - 1 - b) hang[BEATS - 1 - b] += v;
            if ((L & L_HALL) && nth == 1 && x != X_WALL && b < BEATS - 1) hang[BEATS - 1] += v; if (x == X_TWIN) hang[b + 2] += v;
            if (x == X_HEAL || x == X_PHOENIX) r->heal += n; if (x == X_FOGLAMP) r->heal += n * (sk > 3 ? 3 : sk); if (x == X_DRAW || (x == X_RELAY && run)) r->draw += n; if (x == X_POWDER) r->powder += n; if (x == X_GLITTER) glit += n;
            if (x != X_WALL) { last = v * hits; lastlen = c->x == X_ECHO ? len : c->hang; sum += v * hits; if (v * hits > top) top = v * hits; } if (run < 12) run++; fired++;
            { int g = v - bare, m = 0; for (unsigned q = src; q; q &= q - 1) m += 2; if (g < m && x != X_NEST) g = g > 0 ? g : m; r->gain[b] = (uint8_t)(g < 0 ? 0 : g > 250 ? 250 : g); r->from[b] = (uint8_t)src; if (x == X_WALL) r->gain[b] = 0; if (v * hits >= top) topm = 1u << b; } chain |= 1u << b; all |= 1u << b; if (x != X_WALL) prev = 1u << b; colm[col] |= 1u << b; if (x == X_KNOT) knotm = 1u << b; if (x == X_GLITTER) glitm |= 1u << b; if (x == X_SNAKE) snakem = 1u << b; if (x == X_STRETCH) for (int k = 0; k < nl; k++) if (lit[k].at != b && lit[k].to >= b) r->from[b] |= (uint8_t)(1u << lit[k].at);
            int sm = c->smoke - (CH(M, M_CHIME) ? 1 : 0); if (x == X_FALL) sm = BEATS; for (int k = 1; k <= sm && b + k < BEATS + 4; k++) smoke[b + k]++, smk[b + k] |= 1u << b;
        } else if (!hang[b] && !(L & L_FUSE)) run = 0, chain = 0;          /* a hanging shell keeps the link alight */
        if (hang[b]) beats++; for (int k = 0; k < nl; k++) if (lit[k].to >= b) seen[lit[k].col]++;      /* a shell counts again on every beat it hangs */
        if (f->bright) for (int k = 1; k <= f->smoke; k++) smoke[b + k]++;
    }
    for (int b = 0; b < BEATS; b++) {
        const Foe *f = &s->foe[b]; const int card = s->sky[b].card, x = card >= 0 ? CARDS[card].x : X_NONE, bar = (L & L_STORM) ? 5 : 999; int fb = f->bright, me = hang[b], sm = OFF(1) ? 0 : smoke[b]; r->smoke[b] = (uint8_t)sm;
        if (L & L_OWL) { if (me) me += 2 * sm; } else if (!(L & L_FAN) && !clear[b]) me -= 2 * sm; if (me < 0) me = 0; if (fb) fb -= s->wait; fb -= sm * ((L & L_FAN) ? 4 : 2); if (fb < 0) fb = 0;
        r->mine[b] = (uint8_t)(me + wall[b] > 250 ? 250 : me + wall[b]); int rest = fb > wall[b] ? fb - wall[b] : 0;
        if (x == X_THIEF && f->bright && me >= rest) r->stolen++; if (x == X_PARRY && f->bright && me >= rest) r->heal += CARDS[card].n;
        int hit = me > rest ? me - rest : 0, take = rest > me ? rest - me : 0; if (x == X_RETURN) hit = me + fb, take = 0; if (L & L_WATER) hit += (fb - take) / 2;
        if (hit) hit = hit > F->armor ? hit - F->armor : 0; if (F->cap && hit > F->cap) hit = F->cap; if (L & L_SOOT) hit += sm; { int q = soft < hit ? soft : hit; hit -= q; soft -= q; } if (take > bar) take = bar; if (take && CH(M, M_UMBRELLA)) take--; take += thorn[b];
        if (x == X_LEECH) r->heal += hit / 2; r->dealt += hit; r->hit[b] = (uint8_t)(hit > 250 ? 250 : hit); r->take[b] = (uint8_t)take;
        if (r->killbeat < 0) r->lost += take; if (r->killbeat < 0 && r->dealt >= s->foe_hp) r->killbeat = b;
    }
    for (int k = 0; k < nl; k++) r->until[lit[k].at] = (uint8_t)lit[k].to;
    if (L & L_AFTER) for (int k = 0; k < BEATS; k++) { int v = hang[BEATS + k]; r->over[k] = (uint8_t)(v > 250 ? 250 : v); }
    if (L & L_WIND) for (int k = 0; k < BEATS; k++) r->haze[k] = (uint8_t)(smoke[k] > 5 ? 5 : smoke[k]);
    for (int k = 0; k < 3; k++) r->paint[k] = (uint8_t)(paint[k] > 99 ? 99 : paint[k]); r->link = (uint8_t)run; r->fired = (uint8_t)(fired > 250 ? 250 : fired);
    if (L & L_LAMPS) r->heal += 2; if (CH(M, M_DRUM) && nth >= 5) r->draw += 2;
}
void show_next(Show *s, const Result *r) { memcpy(s->over, r->over, sizeof s->over); memcpy(s->haze, r->haze, sizeof s->haze); memcpy(s->paint, r->paint, sizeof s->paint); s->link = r->link; s->fired = r->fired; }
#ifndef GUARD
#define GUARD 1
#endif
int rack_gain(int k, int light, unsigned L) { return (CARDS[k].x == X_SLEEP ? CARDS[k].n ? CARDS[k].n : light : 2) + ((L & L_STOKE) ? 3 : 0); }
int rack_guard(int k) { return CARDS[k].x == X_SLEEP ? GUARD + 1 : GUARD; }
const FoeKind FOES[NFOE] = {
 /* the village */
 { "PAPER GHOST",   "IT ONLY WANTS TO FRIGHTEN YOU.", 24, 2, 100, 1 },
 { "NIGHT CROW",    "LIGHTS ONLY THE FIRST FOUR BEATS.", 24, 2, 110, 1, .when = W_EARLY },
 { "BALLOON FROG",  "LIGHTS ONLY THE LAST FOUR BEATS.", 28, 2, 110, 1, .when = W_LATE },
 { "INK BAT",       "THE FIRST THREE BEATS ARE FULL OF SMOKE.", 24, 2, 95, 1, .fog = 3 },
 { "SOOT SPRITES",  "THE WEAKER THEY ARE, THE FEWER SHELLS THEY LIGHT.", 26, 4, 130, 0, .swarm = 1 },
 { "UMBRELLA IMP",  "HOPS OUT OF THE WAY OF YOUR FIRST SHELL.", 21, 2, 95, 1, .dodge = 1 },
 { "MOON RABBIT",   "LIGHTS EVERY OTHER BEAT.", 25, 3, 110, 1, .when = W_OTHER },
 { "SLEEPY OWL",    "ASLEEP FOR ONE ROUND. THEN IT IS CROSS.", 32, 2, 135, 1, .slow = 1 },
 /* the town */
 { "KITE SPIRIT",   "AIMS AT THE BEATS YOU LIT LAST ROUND.", 27, 3, 105, 1, .when = W_AIM },
 { "KETTLE BADGER", "MENDS ITSELF BY 5 EVERY ROUND.", 26, 2, 95, 1, .regen = 5 },
 { "COIN MAGPIE",   "TAKES 3 COINS FOR EVERY BEAT THAT HURTS YOU.", 25, 3, 100, 1, .purse = 3 },
 { "WIND WEASEL",   "EVERY SHELL YOU LIGHT COSTS YOU 1 LANTERN.", 24, 2, 80, 0, .thorn = 1 },
 { "BLANK MASK",    "GIVES BACK HALF OF YOUR BRIGHTEST BEAT.", 27, 2, 70, 1, .copy = 50 },
 { "BRASS BEETLE",  "TAKES 2 OFF EVERY HIT.", 25, 2, 100, 0, .armor = 2 },
 { "CART WHEEL",    "BURNS HOTTER AND HOTTER. DON'T WAIT.", 28, 2, 85, 1, .grow = 4 },
 { "CLOUD CARP",    "BLUE SHELLS ARE ONLY HALF AS BRIGHT TO IT.", 28, 3, 100, 1, .dim = BLUE + 1 },
 /* the castle and the sea */
 { "CROW MONK",     "FIVE SMALL SHELLS AT ONCE.", 28, 5, 115, 1 },
 { "SNOW LADY",     "SHELLS HANG FOR 1 BEAT LESS IN HER COLD.", 27, 3, 100, 1, .brief = 1 },
 { "IRON HELM",     "THE FIRST 8 HARM OF EVERY ROUND DOES NOTHING.", 24, 2, 100, 1, .shield = 8 },
 { "BONE BIRD",     "BELOW HALF HEALTH IT RAGES.", 30, 3, 90, 1, .rage = 1 },
 { "THUNDER CAT",   "EVERY THIRD ROUND, ONE HUGE SHELL.", 28, 2, 85, 1, .big = 1 },
 { "SEA LANTERN",   "EVERY LANTERN IT PUTS OUT MENDS IT.", 28, 4, 95, 0, .feed = 1 },
 { "RED SCROLL",    "RED SHELLS ARE ONLY HALF AS BRIGHT TO IT.", 29, 3, 100, 1, .dim = RED + 1 },
 { "MIST SNAKE",    "SMOKE ON EVERY BEAT.", 26, 3, 100, 1, .fog = 8 },
 /* elites: village, town, castle */
 { "LANTERN KING",  "FOUR SHELLS, AND A HUGE ONE EVERY THIRD ROUND.", 36, 4, 110, 1, .big = 1 },
 { "STORM KITE",    "LIGHTS THE FIRST FOUR BEATS, HOTTER EVERY ROUND.", 35, 3, 110, 1, .when = W_EARLY, .grow = 2 },
 { "TWO-TAIL CAT",  "GIVES BACK HALF YOUR BRIGHTEST BEAT. RAGES WHEN HURT.", 33, 2, 85, 1, .copy = 50, .rage = 1 },
 { "SILK SPIDER",   "YOU DRAW 1 CARD LESS EVERY ROUND.", 34, 3, 115, 1, .fewer = 1 },
 { "TEMPLE BELL",   "THE FIRST 8 HARM A ROUND DOES NOTHING. LIGHTS LATE.", 31, 3, 115, 1, .shield = 8, .when = W_LATE },
 { "WIND DEMON",    "FOUR SHELLS. EACH OF YOURS COSTS YOU 1 LANTERN.", 34, 4, 90, 0, .thorn = 1 },
 { "GHOST GENERAL", "TAKES 2 OFF EVERY HIT. RAGES WHEN HURT.", 33, 3, 105, 1, .armor = 2, .rage = 1 },
 { "NIGHT PARADE",  "SIX OF THEM. EVERY ROUND THEY MEND BY 6.", 34, 6, 135, 0, .swarm = 1, .regen = 6 },
 { "STAR SERPENT",  "NO BEAT CAN HURT IT BY MORE THAN 18.", 42, 3, 115, 1, .cap = 18 },
 /* the great spirits, in the order they are painted */
 { "FOG HERON",     "THREE SHELLS, WITH THICK SMOKE. TWO BEATS START SMOKY.", 48, 3, 115, 2, .fog = 2 },
 { "RAIN DRAGON",   "EVERY THIRD ROUND, RAIN HALVES WHAT THE RACK HAS ADDED.", 55, 3, 110, 1, .soak = 1 },
 { "MIRROR FOX",    "GIVES BACK HALF YOUR BRIGHTEST BEAT, WHERE IT WAS.", 50, 3, 85, 1, .copy = 50 },
 { "DRUM SPIRITS",  "FIVE SHELLS AT ONCE. IN A RAGE BELOW HALF HEALTH.", 52, 5, 110, 1, .rage = 1 },
 { "THE MOUNTAIN",  "A HUGE SHELL EVERY THIRD ROUND.", 58, 2, 85, 1, .big = 1 },
 { "MOON EATER",    "HOTTER EVERY ROUND, AND A HUGE SHELL EVERY THIRD.", 53, 3, 85, 1, .big = 1, .grow = 1 },
 { "STONE TURTLE",  "TAKES 3 OFF EVERY HIT.", 40, 2, 110, 0, .armor = 3 },
 { "LAMP MOTHS",    "EACH LANTERN THEY EAT MENDS THEM.", 57, 4, 118, 1, .feed = 1 } };
int g_tune[4] = { 50, 15, 10, 17 };      /* rival health per step of depth (%), first show, growth per step and per round (tenths) */
#ifndef HSCALE
#define HSCALE 145
#endif
int foe_hp(int k, int d) { return FOES[k].hp * HSCALE / 100 * (100 + g_tune[0] * d) / 100; }
int foe_after(int k, int hp, int full, const Result *r) { const FoeKind *f = &FOES[k]; hp -= r->dealt; if (hp <= 0) return hp; hp += f->regen + (f->feed ? r->lost : 0); return hp > full ? full : hp; }
void foe_plan(int k, int d, int round, const Result *last, uint32_t *g, int hp, int full, Foe o[BEATS]) {
    const FoeKind *f = &FOES[k]; memset(o, 0, sizeof(Foe) * BEATS); int T = g_tune[1] + d * g_tune[2] / 10 + round * (g_tune[3] + 10 * f->grow) / 10, n = f->n, taken = 0;      /* a duel gets hotter every round, so nobody can wait for ever */
    T = T * f->power / 100; if (f->slow) { if (!round) return; } if (f->rage && hp * 2 < full) T = T * 3 / 2; if (f->swarm) { int m = (n * hp + full - 1) / full; if (m < 1) m = 1; T = T * m / n; n = m; } if (f->big && round % 3 == 2) n = 1, T = T * 3 / 2;
    int each = T / n, odd = (int)(rnd(g) % 2); if (f->when == W_AIM && last) for (int b = 0; b < BEATS; b++) taken += last->mine[b] > 0;
    for (int i = 0; i < n; i++) { int b, t = 0; do { b = (int)(rnd(g) % BEATS); if (f->when == W_EARLY) b &= 3; else if (f->when == W_LATE) b |= 4; else if (f->when == W_OTHER) b = (b & 6) | odd; else if (f->when == W_AIM && taken > i && t < 60 && !last->mine[b]) { t++; b = -1; continue; } } while (b < 0 || o[b].bright);
        int v = each + (int)(rnd(g) % 3) - 1; o[b].bright = (int8_t)(v < 1 ? 1 : v > 120 ? 120 : v); o[b].col = (uint8_t)(rnd(g) % 3); o[b].smoke = f->smoke; }
    if (f->copy && last) { int best = 0, at = 0; for (int b = 0; b < BEATS; b++) if (last->mine[b] > best) best = last->mine[b], at = b; if (best > 3) { int v = o[at].bright + (best > 60 ? 60 : best) * f->copy / 100; o[at].bright = (int8_t)(v > 120 ? 120 : v); o[at].smoke = 0; } }
}
int depth_of(int level, int row) { return level * 6 + (row < 0 ? 0 : row * 5 / (ROWS - 1)); }
static void deal(uint32_t g, int *p, int n) { g = g * 2654435761u | 1; rnd(&g); rnd(&g); for (int i = 0; i < n; i++) p[i] = i; for (int i = n - 1; i > 0; i--) { int j = (int)(rnd(&g) % (uint32_t)(i + 1)), t = p[i]; p[i] = p[j]; p[j] = t; } }
int boss_of(uint32_t seed, int level) { int p[NBOSS]; deal(seed ^ 0x5EED, p, NBOSS); return BOSS0 + p[level]; }
void river_make(uint32_t seed, int level, River *r) {
    uint32_t g = (seed + (uint32_t)level * 7717u) | 1; for (int i = 0; i < 6; i++) rnd(&g); memset(r, 0, sizeof *r); int chest = ROWS / 2, small[NSMALL], elite[NELITE]; deal(g, small, NSMALL); deal(g + 9, elite, NELITE);
    for (int w = 0; w < 5; w++) { int c = w < LANES ? w : (int)(rnd(&g) % LANES); if (w == 1 && rnd(&g) % 2) c = 2;      /* five boats drift down; where they went is the river */
        for (int y = 0; y < ROWS - 2; y++) { r->kind[y][c] = N_DUEL; int s = (int)(rnd(&g) % 3) - 1; if (c + s < 0 || c + s >= LANES) s = 0; if (s && (r->edge[y][c + s] & (1 << (1 - s)))) s = 0; r->edge[y][c] |= (uint8_t)(1 << (s + 1)); c += s; } r->kind[ROWS - 2][c] = N_REST; r->edge[ROWS - 2][c] = 2; }
    int from = level ? 2 : 3; for (int y = 0; y < ROWS - 2; y++) for (int c = 0; c < LANES; c++) { if (!r->kind[y][c]) continue; int q = (int)(rnd(&g) % 100), k = N_DUEL; if (y == chest) k = N_CHEST; else if (y > 0) k = q < 47 ? N_DUEL : q < 68 ? N_EVENT : q < 77 ? N_SHOP : q < 86 ? (y > 2 && y < ROWS - 3 ? N_REST : N_DUEL) : (y >= from ? N_ELITE : N_EVENT);
            if (y && (k == N_SHOP || k == N_REST || k == N_ELITE)) for (int s = -1; s < 2; s++) if (c + s >= 0 && c + s < LANES && r->kind[y - 1][c + s] == k && (r->edge[y - 1][c + s] & (1 << (1 - s)))) k = N_DUEL;      /* never the same quiet stop twice running */
            r->kind[y][c] = (uint8_t)k; }
    for (int want = 0; want < 2; want++) { int kind = want ? N_ELITE : N_SHOP, have = 0; for (int y = 0; y < ROWS - 2; y++) for (int c = 0; c < LANES; c++) have += r->kind[y][c] == kind; for (int t = 0; !have && t < 60; t++) { int y = 3 + (int)(rnd(&g) % (ROWS - 5)), c = (int)(rnd(&g) % LANES); if (y != chest && r->kind[y][c] == N_DUEL) r->kind[y][c] = (uint8_t)kind, have = 1; } }      /* a market and an elite on every level */
    for (int c = 0; c < LANES; c++) r->kind[ROWS - 1][c] = 0; r->kind[ROWS - 1][1] = N_BOSS;
    for (int y = 0; y < ROWS; y++) for (int c = 0; c < LANES; c++) r->foe[y][c] = (uint8_t)(r->kind[y][c] == N_ELITE ? ELITE0 + level * NELITE + elite[(y + c) % NELITE] : level * NSMALL + small[(y * 3 + c) % NSMALL]); r->foe[ROWS - 1][1] = (uint8_t)boss_of(seed, level);
}
