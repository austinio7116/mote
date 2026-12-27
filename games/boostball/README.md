# Boostball

Car football for the Thumby Color, built with the Mote engine. Rocket-powered
cars, one giant ball, two goals: 1v1, 2v2 or 3v3 against AI cars, in four arenas
(The Yard, City Stadium, National Park, World Arena).

## Controls

| Button | On the ground | In the air |
|---|---|---|
| RB | accelerate | – |
| LB | brake / reverse | hold: LEFT/RIGHT roll |
| LB + RB | powerslide | – |
| D-pad | steer | UP/DOWN pitch, LEFT/RIGHT yaw |
| A | jump | again: flip (with a direction) or double jump |
| B | boost | boost |

MENU pauses (resume, restart, camera, quit).

## Modes

- **Career**: four divisions (Street, City, National, World League; 1v1, 2v2, 3v3, 3v3).
  Each season is a 5-match league (top 2 go up) and a 3-round cup. Trophies + credits.
- **Quick match**: 1v1-3v3, ball or ice puck, four AI levels, and variations: low gravity,
  giant ball, fast speed, unlimited boost, first goal wins. Pick any of the four arenas.
- **Challenges**: striker, goalkeeper, aerials (8 tries each) and a 10-gate time trial,
  scored with 1-3 stars.
- **Lessons**: driving, boost, jumping, air control, scoring — step by step.
- **Free play**: an empty arena with a ball.
- **Garage**: credits unlock car bodies (Striker, Bruiser, Dart, Hammer), stripe colours,
  boost trails and goal blasts. Cosmetic only: every car drives the same.
- **Options**: camera, frame-rate readout, controls, new career.

## Assets

Everything is editable source in `assets/`: `gen_cars.py` makes the four cars (a fine and a plain model of each),
`gen_arena.py` the crowds, boards, roofs, nets and skies, `gen_logo.py` the name (four versions, A is in the game) and
the big words, `gen_icon.py` the launcher picture, `gen_assets.py` the puck, glows, smoke and marker; the sounds are
`.sfx` recipes. `mote bake games/boostball` turns them into `src/*.h`. The ball is drawn by `src/cars.inc`, the
arenas by `src/stadium.inc` and `src/arena.inc`, the screens by `src/ui.inc`.

`design/deliver.sh VERSION` builds for the Thumby Color and the TrimUI; `design/san.sh` runs a checked build and
`design/peaks.py` (gdb) prints how full the drawing lists get.

## Host test hooks (emulator only)

`BB_AI0=1` (an AI drives your car; prints the final score with touch/shot/save
counts and exits), `BB_DBG=1`, `BB_TRACE=1`, `BB_TOPCAM=1`, `BB_CARCAM=1`,
`BB_CLOCK=<seconds>`, `BB_SEED=<n>`, `BB_FLIP=1` (swap the teams' car slots),
`BB_QUICK=mode,level[,puck]` (start a quick match), `BB_LESSON=l,step`, `BB_CHAL=n`,
`BB_FREE=1`, `BB_ARENA=0-3`, `BB_CREDITS=n`, `BB_CSIM=<win %>` (simulate career seasons and print them),
`BB_TRIALBOT=1` (bot drives the time trial and prints its time).
