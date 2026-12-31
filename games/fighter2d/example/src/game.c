/* Wooden Duel: the smallest complete game made with Hitframe. One fighter made of PNG drawings, against the computer.
 * To start your own from it:  python3 games/fighter2d/src/kit/fknew.py games/mygame "My Game" */
#include "mote_api.h"
#include "mote_build.h"
#include <stdio.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "../../src/kit/hitframe.h"
#include "gen/all.h"      /* made by fkmake.py from the folder fighters */

#define FLOOR 116         /* the row of the picture on which the fighters stand */
#define INK MOTE_RGB565(40, 44, 70)
static FkFight fight;     /* the whole fight: copy it to keep it */
static FkMind mind;       /* the computer opponent */
static FkCam cam;
static float left_over;
static bool boxes;        /* MENU shows them */
static uint32_t seed = 1;

static void begin(void) {
    fk_begin(&fight, WHO_PEG, WHO_PEG, false, seed++);
    mind = (FkMind){ .rng = seed * 7919, .level = 0 };      /* 0 easy, 1 middle, 2 hard */
}
static void init(void) { fk_art_start(mote->alloc); begin(); }

static uint8_t pad(void) {      /* the buttons as the kit wants them */
    static const uint8_t from[8] = { MOTE_BTN_LEFT, MOTE_BTN_RIGHT, MOTE_BTN_UP, MOTE_BTN_DOWN, MOTE_BTN_A, MOTE_BTN_B, MOTE_BTN_LB, MOTE_BTN_RB };
    uint8_t b = 0; for (int i = 0; i < 8; i++) if (mote_pressed(mote->input(), from[i])) b |= (uint8_t)(1 << i);
    return b;
}
static void update(float dt) {
    static bool first = true; if (first) { first = false; mote->set_fps_limit(60); }
    if (mote_just_pressed(mote->input(), MOTE_BTN_MENU)) boxes = !boxes;
    if (fight.phase == FK_OVER) { if (mote_just_pressed(mote->input(), MOTE_BTN_A)) begin(); return; }
    left_over += dt * 60; if (left_over > 4) left_over = 4;      /* always sixty steps a second, however quick the pictures are */
    for (; left_over >= .98f; left_over -= 1) {
        fk_step(&fight, pad(), fk_mind(&mind, &fight, 1));
        for (int i = 0; i < fight.nev; i++) if (fight.ev[i].what == FK_EV_HIT) mote->rumble(.4f, 60);      /* the news of this step: play your sounds and effects here */
    }
}
static void bar(uint16_t *fb, int x, int y, int w, int h, int full, int now, bool from_right, uint16_t c) {
    const int n = now * w / full; mote->draw_rect(fb, x - 1, y - 1, w + 2, h + 2, INK, 1, 0, 128); mote->draw_rect(fb, from_right ? x + w - n : x, y, n, h, c, 1, 0, 128);
}
static void paint(uint16_t *fb) {
    static const int reach[2][3] = { { 24, 24, 62 }, { 24, 24, 62 } }; fk_camera(&cam, &fight, reach, 100, fight.t < 2);
    /* squared paper, and a table to fight on */
    const int ground = FLOOR - (cam.y >> 8) - 8, sx = (cam.x >> 9) & 15;
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = y >= ground ? (y - ground) % 9 == 0 ? MOTE_RGB565(120, 78, 62) : MOTE_RGB565(150, 100, 74) : (x + sx) % 16 == 0 || (ground - y) % 16 == 0 ? MOTE_RGB565(196, 218, 226) : MOTE_RGB565(226, 236, 236);
    for (int w = 0; w < 2; w++) {
        const FkFighter *f = &fight.f[w]; const FkChar *c = fk_char(f);
        fk_draw(fb, c, fk_picture(&fight, f), fk_sx(&cam, f->x), fk_sy(&cam, f->y, FLOOR), f->face, c->colour[w]);
    }
    for (int i = 0; i < FK_SHOTS; i++) if (fight.shot[i].on) {
        const FkShot *s = &fight.shot[i]; const FkChar *c = fk_char(&fight.f[s->owner]); const FkShotKind *k = &c->shot[s->kind];
        fk_draw(fb, c, fk_cel_at(k->cel, k->ncel, true, s->t), fk_sx(&cam, s->x), fk_sy(&cam, s->y, FLOOR), s->face, c->colour[s->owner]);
    }
    if (boxes) fk_show_boxes(fb, &fight, &cam, FLOOR);
    for (int w = 0; w < 2; w++) {
        const FkFighter *f = &fight.f[w]; const uint16_t c = w ? MOTE_RGB565(58, 134, 208) : MOTE_RGB565(216, 64, 76);
        bar(fb, w ? 76 : 4, 4, 48, 5, fk_char(f)->health, f->hp > 0 ? f->hp : 0, !w, c);
        bar(fb, w ? 84 : 4, 121, 40, 3, 300, f->meter, w, MOTE_RGB565(240, 190, 80));      /* a full bar is 300, the super costs 100 */
        for (int i = 0; i < f->wins; i++) mote->draw_rect(fb, w ? 120 - i * 6 : 4 + i * 6, 12, 4, 4, c, 1, 0, 128);
    }
    const MoteFont *font = mote->ui_font(MOTE_FONT_MED); char t[24]; snprintf(t, sizeof t, "%d", (fight.clock + 59) / 60); mote->text_font(fb, font, t, 57, 1, INK);
    if (fight.phase == FK_OVER) { mote->text_font(fb, font, fight.winner == 0 ? "You win" : fight.winner == 1 ? "You lose" : "Draw", 42, 30, INK); mote->text_font(fb, font, "A  again", 42, 44, INK); }
}
static const MoteGameVtbl k_vtbl = { .init = init, .update = update, .overlay = paint, .config = { .max_shadows = 1 } };      /* a pool has to be named; this one is tiny. max_points would set 32 KB aside for 3D depth */
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Wooden Duel", "austinio7116");
MOTE_GAME_VERSION("1.0.0");
