# Hitframe

Hitframe is a small engine for 2D fighting games on Mote. You describe each fighter in a text file, draw it as PNG pictures, and the engine does the rest: moves, hits, guarding, combos, throws, supers, the computer opponent, the camera, a practice mode with hit boxes, and fights between two consoles. Silkfist is made with it.

You need a little C for the game around the fight (title, sounds, background). You do not need any C to make a fighter.

## Quick start

Run these from the `mote` folder.

```
python3 games/fighter2d/src/kit/fknew.py games/mygame "My Game"
python3 games/mygame/src/kit/fkmake.py games/mygame/fighters games/mygame/src/gen --show
./tools/mote build games/mygame
./tools/mote run games/mygame
```

- `fknew.py` copies the example game, Wooden Duel, and the engine into a new folder. The name can have 1 to 24 letters, digits and spaces.
- `fkmake.py` turns the folder `fighters` into C tables in `src/gen`. Run it again after every change to a text file or a picture. `--show` prints the timing of every move.
- `./tools/mote build games/mygame --device` builds the `.mote` file for the Thumby Color.

`fkmake.py` needs Python 3 with NumPy and Pillow (`pip install numpy pillow`).

What is in the new folder:

| File | What it is |
|---|---|
| `fighters/rules.txt` | How the whole game feels: gravity, jumps, stage, length of a fight |
| `fighters/peg/peg.txt` | One fighter: body, animations, moves |
| `fighters/peg/pics/*.png` | Its drawings |
| `src/game.c` | The game around the fight. About 100 lines |
| `src/kit/` | The engine |
| `src/gen/` | Made by `fkmake.py`. Do not edit it |

## Your first fighter

1. Copy `fighters/peg` to `fighters/hero` and rename `peg.txt` to `hero.txt`. The folder and the file must have the same name.
2. In `hero.txt`, change the line `fighter Peg` to `fighter Hero`.
3. Draw over the pictures in `pics`. Keep their names.
4. Run `fkmake.py`. The C name of the new fighter is `WHO_HERO`.
5. In `src/game.c`, change `fk_begin(&fight, WHO_PEG, WHO_PEG, false, seed++)` to `fk_begin(&fight, WHO_HERO, WHO_PEG, false, seed++)`.
6. Build and run.

Only the animation `idle` is needed to start. You can add moves one at a time.

## Words used here

- **Step**: one sixtieth of a second. The fight always runs at 60 steps a second, even if the picture is slower.
- **Pixels**: all sizes and distances in the text files.
- **Feet**: position 0, 0 of a fighter is the floor between its feet. x grows towards the opponent. y grows downwards, so everything above the floor is negative.
- **Startup, active, recovery**: the steps before a move can hit, the steps in which it hits, and the steps until the fighter can act again.
- **Hit box**: where a move hits. **Hurt box**: where a fighter can be hit.
- **Stun**: the steps in which a fighter who has been hit cannot act.

## Rules for text files

- One instruction a line. Words are separated by spaces. Indenting is only for the eye.
- `# ` (with a space after it) starts a remark. `#ff8800` is a colour.
- Mistakes are reported with file and line, and usually with a suggestion: `peg.txt, line 37: there is no drawing "punhc2". Did you mean "punch2"?`

## Drawings

- PNG with transparency. A point counts as solid when its alpha is 128 or more. There is no key colour.
- The fighter faces right.
- All drawings of a fighter can have the same size, for example 112 × 92. The empty border is cut away. After that a drawing may have at most 12,288 points and 255 points in width or height.
- At most 63 colours for each fighter, all drawings together.
- `origin` says where the feet are in the PNG. Without it, the feet are at the middle of the bottom edge.

## The fighter file

```
fighter Peg
health  1000
walk    1.2 0.9
jump    5.6 1.4
dash    3.4 0
body    20 54 38
origin  46 84
```

| Word | Values | Without it | Meaning |
|---|---|---|---|
| `fighter` | name | folder name | The name the player sees |
| `health` | number | 1000 | |
| `weight` | number | 100 | Heavier fighters fly less far |
| `walk` | forward back | 1.4 1.1 | Pixels a step |
| `jump` | up sideways | 5.2 1.7 | Speed at take-off |
| `dash` | ground air | 3.6 4.2 | Pixels a step |
| `body` | width height crouching | 18 56 36 | What the other fighter cannot walk through |
| `glide` | speed | off | Holding UP while falling limits the fall to this speed |
| `origin` | x y | middle, bottom | Where the feet are in the PNG |
| `pics` | folder | pics | Where the drawings are |
| `sheet` | file width height names… | | Takes drawings from one large PNG, cell by cell. `-` skips a cell |
| `figure` | file | | The fighter is drawn live instead of from PNG files. See "Live figures" |
| `include` | file | | Reads another text file at this place |
| `dress` | #old #new | same colours | Changes a colour for the second player. One line for each colour |
| `hurt` | drawing l t w h / l t w h | worked out | Hurt boxes of one drawing, up to three, separated by `/`. Left, top, width, height from the feet |

Hurt boxes are worked out from the shape of each drawing. Write `hurt` only where the result is wrong. The practice boxes show it.

## Animations

```
anim idle   idle1*16 idle2*16 loop
anim fly    hurt*4 fly*30
```

`idle1*16` shows the drawing `idle1` for 16 steps. `loop` starts again at the end.

Only `idle` is required. A missing animation borrows another one:

| Animation | Used for | Borrows |
|---|---|---|
| `idle` | Standing | |
| `walk`, `back` | Walking forward, back | idle, walk |
| `crouch` | Crouching | idle |
| `jump`, `rise`, `fall`, `land` | Take-off, going up, coming down, landing | crouch, idle, rise, crouch |
| `dash`, `backdash`, `airdash`, `airback` | Dashes on the ground and in the air | walk, back, rise, airdash |
| `guard`, `guardlow`, `guardair` | Guarding | idle, crouch, guard |
| `hurt`, `hurtlow` | Hit while standing, crouching | idle, hurt |
| `stagger`, `crumple` | Reeling, collapsing | hurt, stagger |
| `fly`, `tumble` | Knocked into the air, falling from it | hurt, fly |
| `down`, `getup` | On the floor, getting up | tumble, crouch |
| `held` | Held in a throw | hurt |
| `intro`, `win`, `lose`, `super` | Before the fight, after it, during a super | idle, idle, down, win |
| `glide` | Gliding | fall |

## Moves

```
move kick "Kick"
  input   B
  frames  kick1*8 | kick2*4 | kick1*12
  hit     4 -44 48 20
  damage  60
  counter stagger push 1.5
  cancel  hit: special super
```

This is a kick that starts after 8 steps, can hit for 4 steps and needs 12 more to finish.

### input

| Input | Meaning |
|---|---|
| `A`, `B`, `RB` | The button alone |
| `DOWN A` | One direction: held while the button is pressed. `TOWARD`, `AWAY`, `DOWN`, `UP` |
| `DOWN TOWARD A` | Two or three directions: pressed one after another, then the button |
| `AIR B` | In the air |
| `LB+A`, `LB+RB` | Two buttons together |

The d-pad gives one direction at a time, so there are no diagonals. A and B are pressed with the same thumb, so `A+B` is refused.

If several moves fit what was pressed, the more exact one wins: first moves with `after`, then moves with several directions, then moves with more buttons, then moves with one direction.

### frames

Three parts separated by `|`: startup, active, recovery. Each needs at least one drawing. A move can last up to 250 steps.

### hit

`hit left top width height` is a hit box, measured from the feet and facing right. It hits during the active part, or in the steps you give: `hit 0 -60 52 60 steps 11-40`. A move can have up to 8 hits. The lines below a `hit` belong to it:

| Word | Meaning |
|---|---|
| `damage 120` | Health it takes |
| `strength light` | `light`, `heavy` or `huge`. Sets stun, push and pause, unless you write them yourself. Without it: light for light moves, heavy for the others |
| `guard any` | How it can be guarded. `any`; `high`: standing or in the air; `low`: only crouching; `ground`: standing or crouching; `none`: not at all, as for throws |
| `stop 10` | Both fighters freeze for so many steps when it lands |
| `every 6` | Hits again every 6 steps |
| `hold 22` | A throw. Keeps the opponent for 22 steps, and the next hit follows |
| `ground`, `crouch`, `air`, `counter` | What happens to an opponent who stands, crouches, is in the air, or is hit during a move. `crouch` and `counter` use `ground` if they are missing |

What can happen after `ground`, `crouch`, `air` and `counter`:

| Word | Meaning |
|---|---|
| `flinch` | A short stun |
| `stagger` | A long stun, twice as long |
| `crumple` | Collapses slowly |
| `launch 1.0 -4.6` | Thrown into the air with this speed. Can be hit again there |
| `knock 1.4 -2.6` | Thrown away. The combo ends |
| `pin 20 -30` | Pulled to this place in front of you and kept there until the next hit |

You can add `stun 24`, `push 0.4`, `wall` (bounces off a wall once) and `floor` (bounces off the floor once).

### The other lines of a move

| Word | Meaning |
|---|---|
| `cancel hit: special super  guard: special  miss: jump` | What the move can go into after a hit, when guarded, or after a miss. Kinds: `light heavy special super jump dash` |
| `after jab jab2` | Only possible while one of these moves is ending, up to three. This makes strings such as A, A, A. Needs `chains 1` |
| `kind heavy` | The kind for `cancel`. Without it: LB+RB is super, RB or several directions is special, B is heavy, the rest light |
| `cost 100` | Takes this much of the super bar. A full bar is 300 |
| `safe 1-6` | Nothing can hit the fighter in these steps |
| `armour 6-19` | One blow does not stop the move |
| `hover 5-20` | Does not fall in these steps |
| `catch 3-24 41` | A blow that arrives in steps 3 to 24 does no harm, and the move goes on at step 41 |
| `miss 16 100` | If nothing has been hit by step 16, the move goes on at step 100 |
| `land 18` | Steps of recovery after landing. Without it 6 |
| `priority 2` | When two moves would hit in the same step, the higher one wins |
| `at 5 speed 0.9 -4.6` | At step 5, sets the speed of the fighter |
| `at 14 shot spark` | Fires a shot |
| `at 9 sound swing` | Tells the game to play a sound |
| `at 9 effect flash 20 -40` | Tells the game to show an effect at this place |
| `at 5 freeze 30` | Stops the fight for a super |

## Shots

```
shot spark
  frames  spark1*4 spark2*4
  speed   2.6 0
  from    26 -46
  hit     -7 -7 14 14
  damage  60
```

| Word | Without it | Meaning |
|---|---|---|
| `frames` | required | Drawings, repeated while it flies |
| `hit` | required | Exactly one, measured from the middle of the shot |
| `speed` | 2 0 | |
| `from` | 12 -34 | Where it starts, from the feet |
| `gravity` | 0 | |
| `life` | 90 | Steps until it disappears |
| `hits` | 1 | How often it can hit |
| `turn` | off | At this step it turns round and comes back |
| `tied` | off | It is attached to the fighter, like a claw on a chain, and disappears when the fighter does something else |

There can be six shots in the air at once, for both fighters together.

## Rules of the game: rules.txt

| Word | Without it | Meaning |
|---|---|---|
| `gravity` | 0.22 | |
| `steer` | 0.06 | How much LEFT and RIGHT bend a jump. 0: not at all |
| `half` | 128 | Half the width of the stage |
| `apart` | 108 | The largest distance between the fighters in the picture |
| `smallest` | 100 | How far the camera may zoom out, in per cent. Leave it at 100 with PNG drawings: they cannot be made smaller |
| `past` | 46 | How far the picture goes past the end of the stage |
| `air_jumps`, `air_dashes` | 1, 1 | Extra jumps and dashes in the air |
| `air_guard` | 1 | 0: no guarding in the air |
| `guard_button` | 0 | 0: hold away from the opponent to guard, LB dashes. 1: hold LB to guard, press LEFT or RIGHT twice to dash |
| `chains` | 1 | A light move that hits can go into another light one, and into a heavy one. 0: only what `cancel` says, and `after` does nothing |
| `buffer` | 8 | How many steps a press is remembered |
| `dash_time` | 14 | Steps a dash lasts |
| `seconds`, `rounds` | 99, 2 | Length of a round, and rounds needed to win |
| `shots` | 1 | Own shots in the air at once. 0: no limit |
| `floor_damage` | 20 | A long combo never does less than this, in per cent |
| `combo_weight` | 6 | Each hit of a combo makes the opponent fall this much faster, in per cent |
| `combo_blows` | 10 | After so many blows the combo ends |
| `combo_lifts` | 3 | The same for blows that lift the opponent |

The three strengths can be changed too:

```
light  stun 15  guard 11  push 2.2  stop 6   damage 30   up 3.4
heavy  stun 21  guard 16  push 3.4  stop 10  damage 70   up 4.2
huge   stun 26  guard 20  push 4.6  stop 14  damage 100  up 5.2
```

`guard` is the stun when the hit was guarded. `up` is the speed upwards when it hits somebody in the air. These are the values used when a line is left out.

With several fighters, `fighters/cast.txt` lists the folder names in the order you want.

## Checking the timing

`fkmake.py … --show` prints a table for each fighter:

```
move                     input            start act rec  dmg  hit guard
Quick Hand               A                   4    3   9   25    +5    +0
Falling Heel             TOWARD B           18    4  14   62    +5    -1
Low Sweep                AWAY B              8    4  17   62  down    -4
```

`hit` and `guard` say who can move first afterwards. +5: you, 5 steps earlier. -4: the opponent, 4 steps earlier. `down`: the opponent is off their feet.

`fkmake.py` warns you when a move leaves you more than 2 steps ahead when guarded, because it could then be repeated for ever, and when two moves have the same input.

## The game around the fight

This is all you need in `game.c`. Wooden Duel is a complete version.

```c
#include "kit/hitframe.h"
#include "gen/all.h"                 /* made by fkmake.py */

static FkFight fight;                /* everything about the fight */
static FkMind  mind;                 /* the computer opponent */
static FkCam   cam;

static void init(void) {
    fk_art_start(mote->alloc);       /* once, for PNG fighters */
    fk_begin(&fight, WHO_HERO, WHO_PEG, false, 1);     /* left, right, practice?, seed */
    mind = (FkMind){ .rng = 7919, .level = 0 };        /* 0 easy, 1 middle, 2 hard */
}
/* 60 times a second: */
fk_step(&fight, my_buttons, fk_mind(&mind, &fight, 1));
```

- `fk_step` takes one byte of buttons for each fighter: `FK_LEFT FK_RIGHT FK_UP FK_DOWN FK_A FK_B FK_LB FK_RB`.
- `fk_mind(&mind, &fight, who)` returns the buttons of the computer. It reads the moves from your data, so it can play any fighter without extra work.
- `fight.f[0]` and `fight.f[1]` are the fighters: `hp`, `meter`, `wins`, `x`, `y`, `state`, `combo`. Positions are in 256ths of a pixel.
- `fight.phase` is `FK_INTRO`, `FK_FIGHT`, `FK_KO` or `FK_OVER`. `fight.winner` is 0, 1, or 2 for a draw. `fight.clock` counts steps down.
- The fight uses whole numbers only and no pointers. You can copy it with `=`.

### Drawing

```c
static const int reach[2][3] = { { 24, 24, 62 }, { 24, 24, 62 } };     /* left, right, up from the feet */
fk_camera(&cam, &fight, reach, 100, fight.t < 2);
const FkFighter *f = &fight.f[w];  const FkChar *c = fk_char(f);
fk_draw(fb, c, fk_picture(&fight, f), fk_sx(&cam, f->x), fk_sy(&cam, f->y, FLOOR), f->face, c->colour[w]);
```

`fk_sx` and `fk_sy` turn places on the stage into places in the picture. `FLOOR` is the row where the fighters stand. The example also shows how to draw shots.

### Sounds and effects

After each `fk_step`, look at the news of that step:

```c
for (int i = 0; i < fight.nev; i++) {
    const FkEvent *e = &fight.ev[i];
    if (e->what == FK_EV_HIT) mote->rumble(.4f, 60);
    if (e->what == FK_EV_SOUND && e->n == SOUND_SWING) mote->audio_play_sfx(&swing_sfx, 1);
}
```

The names after `at … sound` and `at … effect` become `SOUND_…` and `EFFECT_…`. Other news: `FK_EV_GUARD LAND DOWN WALL FREEZE KO DASH JUMP SHOTS ESCAPE ROUND CATCH`, all starting with `FK_EV_`. `e->x` and `e->y` are the place in pixels, `e->who` the fighter, `e->power` the strength.

### Hit boxes and practice

`fk_show_boxes(fb, &fight, &cam, FLOOR)` draws the boxes. Green: can be hit. White: the body. Red: hits and shots. Blue: throws. In Wooden Duel, MENU switches them on.

Start the fight with `true` for practice: health comes back and the clock stands still. Call `fk_gauge(&gauge, &fight)` after each `fk_step` to measure the last move while it is played.

### Special abilities in C

For what the text cannot say, write two functions before the line `#include "gen/all.h"`:

```c
#include "gen/names.h"               /* WHO_…, SOUND_…, EFFECT_… */
static void hero_step(FkFight *g, int who) { … }                             /* every step */
static void hero_hit(FkFight *g, int who, int move, bool guarded) { … }      /* when a move lands */
#define HERO_ON_STEP hero_step
#define HERO_ON_HIT  hero_hit
#include "gen/all.h"
```

Each fighter has four free numbers, `g->f[who].var[0]` to `var[3]`. Use only whole numbers here and never the clock or `rand()`. Otherwise a fight between two consoles will come apart.

## Two consoles

Both consoles work out the whole fight themselves, and only the buttons are sent. The connection comes from Mote's lobby (`mote->net_lobby`).

```c
fk_link_open(&L, host, MY_GAME_NUMBER, mote->link_send, mote->link_recv);
/* once a picture: */
switch (fk_link_turn(&L, milliseconds)) {
case FK_LINK_GREET: break;                       /* waiting for the other console */
case FK_LINK_PICK:                               /* choosing: L.mine[0..3] is your choice, L.other[0..3] the other one */
    L.mine[0] = my_fighter;  if (chosen) L.ready = 1;  break;
case FK_LINK_FIGHT:
    if (L.begun) { fk_begin(&fight, fk_link_choice(&L, 0)[0], fk_link_choice(&L, 1)[0], false, L.seed); L.begun = 0; }
    for (int k = fk_link_steps(&L, wanted, buttons, pause); k > 0; k--) {
        uint8_t l, r;  if (fk_link_next(&L, &l, &r)) fk_step(&fight, l, r);  fk_link_made(&L, &fight);
    }
    break;
case FK_LINK_GONE: break;                        /* over. L.why says why */
}
```

A press counts a few steps later on both sides, between 3 and 14, depending on the connection. Every 64 steps the two consoles compare their fights. If they differ, the fight ends with `FK_WHY_SUM`. If you change `fk_rules.inc`, raise `FK_LINK_KIT`, so that old and new versions refuse to fight each other. Give each of your games its own number.

## Live figures

A fighter can also be drawn by the console from curves instead of PNG files. All six fighters of Silkfist are made like this. Poses flow into each other, and a pose needs only about 60 bytes. It is harder to draw this way, so start with PNG drawings.

In the fighter file, write `figure figure.txt`, and use the names of poses in place of drawings.

```
scale  1
points hip chest head elbow hand            # places of the skeleton, set in every pose
angles headturn 0                           # numbers in degrees, with their usual value
spine  hip chest head                       # each one turns round the one before
place  HEAD at head turn headturn           # parts are attached to places
place  CHEST at chest along hip chest
colour skin #a8503e #dd8a62 #ffc89a #ffe6c4   # line, shadow, middle, light
shape  skin face bulge 6 : HEAD:0,-7 HEAD:5,-4 HEAD:4,4 HEAD:-4,4 HEAD:-5,-4
limb   skin arm widths 2.5,2.4,2.1,2.3,1.9 : CHEST:3,1 .elbow .hand
pose   idle1 hip 0,-26 chest 1,-38 head 2,-48 elbow 8,-34 hand 13,-38
```

| Word | Meaning |
|---|---|
| `scale` | Size of the whole figure, 0.2 to 4 |
| `points` | The points of the skeleton |
| `angles`, `numbers` | Other values of a pose, each with its usual value |
| `flags` | Switches of a pose, for example an open hand |
| `spine`, `hangs` | Which points turn round another one, and which ones move along with one |
| `place NAME` | A place for parts: `at POINT`, or `in PLACE x y`. Further words: `turn NUMBER`, `size NUMBER`, `along POINT POINT`, `share 0.5`, `sway NUMBER NUMBER` |
| `colour NAME` | Four tones: line, shadow, middle, light |
| `ink LETTER` | A colour for faces |
| `shape COLOUR GROUP options : dots` | A closed shape, up to 16 dots |
| `tube` | A line with a width at each dot, up to 9 dots |
| `limb` | Three dots (shoulder, elbow, hand) and five widths |
| `blade` | Two dots (root and tip) and one width |
| `arc` | A trail of light behind a blow |
| `smear` | Stretches the figure in the direction of a fast blow |
| `faces`, `face`, `row` | Faces drawn point by point |
| `pose NAME` | A pose: face, flags, then `point x,y` and `number value` |

Options of parts: `bulge` (how round), `flat` (always the same tone), `noline`, `cast x y` (shadow on the part behind), `bias` (lighter or darker), `corners 0,3` (dots that are sharp), `widths`, `across`, `links` and `thin` (chains and plaits), `bend` and `from` (blades), `grow`, `when FLAG`, `unless FLAG`. The last part in the file is in front, so write the far arm first and the near arm last.

A dot is `PLACE:x,y`, `PLACE:x,y~sway`, or `.point`.

Limits: 31 colours including the inks, 72 values in a pose (two for each point), 90 parts, 16 places, 6 arcs. Silkfist's `fighters/sorrel/figure.txt` is a complete example. How the picture is worked out, step by step, is in "Write your own figure editor".

In C, each fighter needs one `FkLive`. Take them from `mote->alloc`. They are drawn with `fk_live_step` and `fk_live_draw`, which can run on both processor cores, and painted with `fk_live_paint`. See `src/game.c` of Silkfist.

## Write your own figure editor

This chapter describes live figures exactly: what the file means, how a pose becomes a picture, and how one pose moves into the next. With it you can write an editor in any language. You do not need it to make a game.

An editor has three jobs: read and write `figure.txt`, show a pose as the console will show it, and play a row of poses with the right movement between them.

### The short way: let the engine draw

If your editor can load a C library, use the engine's drawing code. Then the picture is always right. Save this as `preview.c` in your game's folder, beside `src`:

```
#include "src/kit/hitframe.h"
#include "src/gen/all.h"
static FkLive v;
static void out(const FkChar *c, unsigned char *rgba) {      /* 144 x 124 points, 4 bytes each; the feet are at 72, 113 */
    for (int i = 0; i < FK_LW * FK_LH; i++) { int k = v.part[i] ? c->colour[0][v.col[i]] : 0;
        rgba[4*i] = (k >> 11) * 255 / 31; rgba[4*i+1] = (k >> 5 & 63) * 255 / 63; rgba[4*i+2] = (k & 31) * 255 / 31; rgba[4*i+3] = v.part[i] ? 255 : 0; } }
void show_pose(int who, int pose, unsigned char *rgba) {      /* one pose, standing still */
    const FkChar *c = fk_cast[who]; memset(&v, 0, sizeof v); v.fig = c->figure; fk_stance(v.fig, pose, &v.now); v.fresh = 1; fk_live_draw(&v); out(c, rgba); }
void show_step(int who, int anim, int t, unsigned char *rgba) {      /* an animation: call it with t = 0, 1, 2 ... , sixty a second */
    const FkChar *c = fk_cast[who]; const FkAnim *a = &c->anim[anim]; if (!t) memset(&v, 0, sizeof v);
    fk_live_step(&v, c->figure, a->cel, a->n, a->loop, t); fk_live_draw(&v); out(c, rgba); }
```

```
python3 src/kit/fkmake.py fighters src/gen
gcc -O2 -shared -fPIC -o preview.so preview.c -lm
```

- `who` is the number of the fighter (`WHO_…` in `src/gen/names.h`). `anim` is one of the `FK_A_…` numbers in `fk.h`.
- `pose` counts the poses in the order of `NAME_pose` in `src/gen/NAME.h`. Only poses that the fighter file uses are in there, so put every pose you want to see into an animation or a move.
- After a change, save the text file, run `fkmake.py`, build the library under a new name and load it. That takes a few seconds. For a picture that follows the mouse, work it out yourself as described below.

### How exact this is

A second program was written from the description below and compared with the engine, for poses of all six fighters of Silkfist. The movement was the same to a thousandth of a pixel. In the pictures, at most 2 points in 100 of a figure differed, because the engine takes some short cuts to save time. Test your editor in the same way, against `preview.c`.

### Units and the picture

- One unit is one pixel. x grows forward (to the right), y grows down. 0, 0 is the floor between the feet, so a standing figure has negative y.
- The figure is drawn facing right into a picture of 144 × 124 points with the feet at 72, 113. What lies outside is cut off. Facing left is the same picture, mirrored.
- The middle of the point in column `c`, row `r` is at `x = c + 0.5 - 72`, `y = r + 0.5 - 113`.
- Angles are in degrees and turn clockwise on the screen.

The file keeps rounded values. Round in your editor too, so that it shows what the console shows:

| Value | Kept in steps of | Range |
|---|---|---|
| Point of a pose | 0.5 | x -64 to 63.5, y -106 to 21.5 |
| `numbers` in a pose | 1/16 | -8 to 7.94 |
| `angles` in a pose | 1.5 | -180 to 180 |
| Dot `PLACE:x,y` | 0.25 | -32 to 31.75 |
| Sway of a dot | 0.1 | -12.8 to 12.7 |
| `in PLACE x y` | 0.125 | -16 to 15.8 |
| Widths | 0.05 | 0 to 12.75 |
| `bulge` | 0.1 | 0 to 25.5 |

`scale` multiplies points, dots, places, widths, `bulge`, arcs, links and the place of the face before they are rounded. It must be the first line, because it only counts for the lines after it. In the same way a colour, point, number, flag, place or face must be named before it is used.

### Step 1: work out the places

A place is an origin, an angle and a size. Parts hang on places, so that a head turns with everything on it. Go through the places in the order of the file:

- **Origin.** `at POINT`: that point of the pose. `in PLACE x y`: the spot x, y inside an earlier place, so it turns and grows with it.
- **Angle.** With `along A B`: the direction from point A to point B, where 0 is straight up, `atan2(B.x - A.x, A.y - B.y)`, times `share` (1 if it is not written). With `turn NUMBER`: that number of the pose is added. Without both: 0. A place that is `in` another one does not take over its angle.
- **Size.** `size NUMBER`: that number of the pose, otherwise 1. It is not taken over from another place either.

A spot `x, y` in a place becomes

```
x = x * size;   y = y * size
X = origin.x + x * cos(angle) - y * sin(angle)
Y = origin.y + x * sin(angle) + y * cos(angle)
```

A dot `PLACE:x,y~w` in a place with `sway NX NY` is moved first: `x = x + w * NX`, `y = y + w * NY`, with the two numbers of the pose. This lets hair swing. A dot `.point` is simply that point of the pose.

### Step 2: make a smooth line

The dots of a part become a curve that goes through all of them. For two neighbouring dots P1 and P2, with P0 before and P3 after them:

```
a = (P2 - P0) * 0.5        # direction at P1. 0.45 for a limb
b = (P3 - P1) * 0.5        # direction at P2
L = length(P2 - P1) * 1.2
if length(a) > L: shorten a to L.   The same for b
if P1 is in corners: a = (P2 - P1) * 0.6
if P2 is in corners: b = (P2 - P1) * 0.6
for t = 0, 1/s, 2/s ... below 1:
    point = (2t³ - 3t² + 1) P1 + (t³ - 2t² + t) a + (3t² - 2t³) P2 + (t³ - t²) b
```

- A `shape` and a `blade` are closed: the last dot is joined to the first. Here s is 2 for L below 5, 3 for L below 9, otherwise 4.
- A `tube` and a `limb` are open: P0 = P1 at the beginning, P3 = P2 at the end, s is always 4, and the last dot is added.
- `corners` counts the dots from 0.

What each kind does before that:

**limb.** Its three dots S, E, H (shoulder, elbow, hand) become five: S, the middle of S and E, E, the spot 0.45 of the way from E to H, and H. The five widths belong to these.

**Widths** of a tube or limb are half widths (the distance from the middle line to the edge), in a straight line from one dot to the next, multiplied by the size of the place of the first dot. `grow N0 N1` multiplies them too: by number N0 at the beginning, changing evenly to N1 at the end.

**blade.** From root to tip: length `len`, direction `u`, and `v = (-u.y, u.x)`, which points to the right when you look from the root to the tip. Its dots are `root + u * along * len + v * (across * w + bow * bend * len)`, where w is its width times the size of the place of the root:

| Whole blade, corner at 3 | along | across | bow |
|---|---|---|---|
| 0 | 0 | -0.5 | 0 |
| 1 | 0.45 | -1 | 1 |
| 2 | 0.8 | -0.8 | 0.7 |
| 3 | 1 | 0 | 0 |
| 4 | 0.7 | 0.7 | 0.8 |
| 5 | 0.4 | 0.8 | 1 |
| 6 | 0 | 0.5 | 0 |

| With `from F`, corners at 0, 2, 4, 5 | along | across | bow |
|---|---|---|---|
| 0 | 0 | -0.95 | 0.85 |
| 1 | 0.5 | -0.7 | 0.5 |
| 2 | 1 | 0 | 0 |
| 3 | 0.5 | 0.5 | 0.5 |
| 4 | 0 | 0.9 | 0.85 |
| 5 | 0.2 | 0 | 0.85 |

With `from F`, use `F + (1 - F) * along` in place of `along`. It paints only the outer part, for example the coloured end of a feather. A blade shorter than 2 pixels is not drawn.

**across K**, only for a tube with `flat`: every point of the smooth line moves sideways by K times the half width there, along `(-d.y, d.x)`. d is the direction from the point before to the point after.

**links N** and **thin T**, for a tube: walk along the smooth line and set a new point every N/2 pixels, beginning at the start. The points 0, 2, 4 … get the half width times T (0.5 if it is not written), the points 1, 3, 5 … the full half width. This makes a chain or a plait. N is multiplied by the size of the place of the first dot.

### Step 3: which points belong to the part, and how deep they lie

For every point of the picture you need two things: `d`, its distance to the nearest edge of the part, and `n`, a number that says how far that edge looks towards the light. The light comes from `(-0.4511, -0.7018, 0.5514)`: left, above and in front.

- **shape, blade:** the point belongs to the part if its middle lies inside the closed line (even-odd rule). `d` is the distance to the nearest piece of the line. Let `e` be the direction from the point to that nearest spot, with length 1. Then `n = -0.4511 * e.x - 0.7018 * e.y`.
- **tube, limb:** for each piece of the line between two neighbouring points, find the nearest spot on the piece, and `r`, the half width there plus 0.06 (in a straight line between the two ends). `d = r - distance to that spot`. The point belongs to the part if `d` is above 0. Of all pieces, take the one with the largest `d`. `n` is worked out as above, but with `e` the direction from the spot on the line to the point.

### Step 4: the tone

Every colour has four tones: 0 line, 1 shadow, 2 middle, 3 light. Parts are round like cushions:

```
R = the largest d of the part, but not more than bulge and not less than 0.3
q = 1 - d / R
t = 0.5514                                    if q <= 0
t = q * n + sqrt(1 - q * q) * 0.5514          if q > 0
t = t / 2 + 0.5 + bias
tone = 1 if t < 0.60,   3 if t > 0.86,   otherwise 2
```

- For a shape or a blade, count only the points that are not hidden by parts in front when you look for the largest `d`. For a tube or a limb, count all of them.
- A small `bulge` gives a flat part with a thin round rim, a large one a ball.
- `flat 1`, `flat 2`, `flat 3`: the whole part has this tone. `flat 0` is the same as no `flat`.
- A point on which a shadow has fallen (see below) always gets tone 1, also in a flat part.

### Step 5: put the parts together

Draw the parts from the last one in the file to the first. The last is in front. A point that is taken stays as it is. Leave out parts whose `when` or `unless` does not fit the flags of the pose. Remember for each point of the picture which part it belongs to.

**cast X Y.** After a part is drawn, its shadow falls on what comes later, that is, on the parts behind it. X is a whole number, Y goes in halves. For each point of the part, also those hidden behind something, mark the points that are still free in column `x + X` and in the rows `y + 1` to `y + Y`. If Y has a half, it is rounded down where `d` is 0.6 or less, and rounded up elsewhere. Only a shadow that falls downwards works: with Y at 0 nothing happens.

Then the arcs, if the pose shows a smear. They fill only points that are still free, so they are behind the figure.

### Step 6: the smear of a blow

`smear POINT NUMBER` names the middle and the first of four numbers that follow one another in the list: how much (f), turn, size and flatness. `arc COLOUR R0 R1 FROM TO JAG` is one crescent: inner and outer radius, and two angles. 0 is forward, 90 is down. It is thin at FROM and thick at TO. Draw the arcs from the last to the first, each in tone 2. There is no smear if f is between -0.03 and 0.03.

```
way  = -1 if f < 0, else 1            # below 0 it goes round the other way
to   = TO + turn * way
from = to + (FROM - TO) * |f|
mid  = (R0 + R1) / 2 * size
for i = 0 ... 21:
    t = i / 21
    g = from + (to - from) * t
    h = (R1 - R0) / 2 * size * t * (1.25 - 0.25 * t),   for i > 0 at least 0.62
    outer = mid + h * (1 + JAG / 100        if i % 3 == 1, else 1)
    inner = mid - h * (1 + JAG * 0.6 / 100  if i % 4 == 2, else 1)
    a point at radius r is  centre + (r * cos(g),  r * sin(g) * flatness * 0.95 * way)
```

Join the 22 outer points and the 22 inner points, backwards, to one closed line with straight edges, and fill it.

### Step 7: clean, lines, face

1. **Clean.** Go through the picture row by row. A point that has no neighbour (above, below, left, right) of the same part and the same tone takes the lightest tone among its neighbours of the same part, if there are any.
2. **Lines.** A point gets tone 0 (line) if the point above it or to the left of it belongs to a part further in front that is in another GROUP, and neither of the two parts has `noline`. So the group is a name that you choose: parts with the same group melt together, others get a line between them. There is no line round the whole figure.
3. **Face.** `faces PLACE x y SX SY GROUPS…`: take the spot x, y in the place, with its angle but with size 1, add SX, SY without turning them, and round to the nearest point. That is the upper left corner of the face. The rows of `face` are painted from there, one letter for one point, never turned. `.` leaves a point free. Letters are painted only on points that belong to a part in one of the GROUPS named, so hair and hands cover the face.

### The colours

Every tone and every `ink` is one colour of the screen, with 5 bits of red, 6 of green and 5 of blue. Each fighter has room for 31 colours. A colour with its four tones counts as one, and so does an ink. The second costume (`dress #old #new` in the fighter file) changes single tones.

### How poses move

An animation is a row of poses with a time for each, in steps of 1/60 second. The console does not simply change from one to the next.

**Loops** (`idle`, `walk` …) move all the time: at step t of a pose that lasts T steps, the picture is the mixture of this pose and the next one, with weight `t / T`. After the last comes the first again.

**All other rows**, and moves: when a new pose begins, the figure goes from what it showed last to the new pose in k steps, and then stands still until the pose is over. k is 2 if the pose lasts 5 steps or less, its own length if it lasts 6 or 7, otherwise 8. At step j (1, 2 … k) the weight of the new pose is `1 - (1 - j / k)²`: fast first, then soft. So a blow with a short pose is there at once, and slow poses swing in. When an animation changes into another one, the same happens. Into a loop it takes 6 steps, and the goal is the moving loop.

**The mixture** of pose A and pose B with weight w, for w between 0 and 1:

1. Points and numbers go in a straight line: `A + (B - A) * w`. Angles go the short way round. The face and the flags change when w reaches 0.5.
2. Go through the points in the order of `points`, and correct those that are tied to another one, its parent:
    - `hangs PARENT p1 p2 …`: the point moves by the same correction as its parent.
    - `spine p0 p1 p2 …`: each point turns round the one before it. Take its distance and its direction from the parent in A and in B. Mix the distances in a straight line and the directions the short way round, and set the point from the corrected parent. This keeps the back from getting shorter. If several points in a row have the same parent, they all turn the same way round.
3. Arms and legs: every `limb` that is written `PLACE:x,y .elbow .hand` is corrected. S is its first dot, worked out with the places of the mixed pose. l1 and l2 are the lengths of the upper and the lower half, each mixed from A and B. D is the distance from S to the hand H.
    - If D is more than l1 + l2, move the hand along the line to S until it is not.
    - With `u` the direction from S to H: `m = (l1² - l2² + D²) / (2 D)`, kept between -l1 and l1, and `h = sqrt(l1² - m²)`.
    - The elbow is at `S + u * m + (-u.y, u.x) * h`, or with `-h`. Take the side on which the elbow is in pose B: plus if `(H.x - S.x)(E.y - S.y) - (H.y - S.y)(E.x - S.x)` is 0 or more in B.

If two limbs share the same elbow and hand, the later one in the file counts.

### What a good editor should do

- Show the points of the pose as handles over the picture, and the next pose as a pale shadow behind it.
- When a hand is pulled, keep the lengths of the arm and move the elbow with the same formula as above. Poses whose arms have different lengths look as if the arm grew.
- Show single parts, and let the user change their order in the file.
- Play rows at 60 steps a second with the movement described here, also slowly.
- Keep lines and remarks it does not know, and write every point of the skeleton in every pose. A missing point is a mistake.
- Warn about the limits: 31 colours, 72 values in a pose, 90 parts, 16 places, 6 arcs, 16 dots in a shape, 9 in a tube. The box round one part must not have more than 2,600 points, for example 52 × 50. What is below that is cut off. In one row, a shape can have at most 10 edges.
- Run `fkmake.py` at the end. It finds mistakes and names the line.

## Limits of the Thumby Color

| What | Limit |
|---|---|
| Working memory | 278,528 bytes with Mote's firmware. Test with this number |
| Drawings kept unpacked | `FK_KEEP` × 12,288 bytes. `#define FK_KEEP 8` before the include uses 98,304 |
| Stack | 4,096 bytes for each core, and the system uses up to 1,812 of them. Make large local arrays `static` |
| `.mote` file | Keep it under 1 MB |

- In a 2D game, write `.config = { .max_shadows = 1 }`. Do not use `.max_points`: it reserves 32 KB for 3D depth.
- Too much stack or memory shows up only on the device: a black screen, or straight back to the game list. The PC version runs without any trouble.
- Wooden Duel, measured with the device program in an emulator: 676 bytes of stack, at most 5.6 ms for a picture, a file of 71,836 bytes.

## Before you share your game

- `fkmake.py` runs without warnings.
- Every move has been tried with the boxes on.
- The computer opponent has been played on all three levels.
- The game has been started on a real Thumby Color, from switching on.
- The name in `MOTE_GAME_META` is yours.
- Nobody else's drawings, names or sounds are left in it.
