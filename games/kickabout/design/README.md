**0.11.0: the game is called KICKABOUT (the user's choice, 29 December 2026; before that Football, and Underdogs for an hour). UNDERDOGS is the roguelike mode inside.**

**0.11.2:** the d-pad gives one direction at a time, so near the goal (`SIDESHOT`) LEFT or RIGHT alone with B is that corner; before, it was a long ball sideways. `aim.c` now holds one direction.

**0.11.1:** a pass back to the goalkeeper no longer rolls past him into the goal (he ignored any loose ball meant for his own side, even one meant for him; `design/passback.c`, before: a third of straight passes back). A shot that was going in when the goalkeeper or a defender touched it is the shooter's goal, not an own goal (`s_tip`, `going_in()`, `design/owngoal.c`).

# Football (working title)

Seen from above, 11 a side, 32 nations. All positions are in pixels; team 0 attacks up.

- `src/play.inc`: ball, kicks, tackles, skill moves, keepers' hands, posts, moving. The knobs at the top (`KNOB`) set the feel.
- `src/brain.inc`: how players think: shape, triangles round the ball, runs, marking, pressing, the keeper.
- `src/tick.inc`: a person's buttons, whom he plays, the course of a match, the shoot-out.
- `src/view.inc`, `hud.inc`, `front.inc`, `sounds.inc`: picture, score and marks, menus and cup, sounds.
- `src/bot.inc`: a robot that plays with the buttons only, for tests on the computer.

## Controls
On the ball: A tap = pass to feet, A hold = high pass or cross, A twice = through ball, A tap then hold = high through ball (the game waits 0.15 s after a tap for the second one, unless an opponent is about to reach the ball). A or B pressed while the ball is on its way = first time; the direction held then is the aim. B tap = low shot, B hold = higher the longer, B twice = chip over the keeper (works when he is off his line), RB held with B = finesse shot, curled round him. RB alone = skill move by direction (on: knock past, aside: cut, back: drag back, none: spin). LB = sprint.
Without it: A = standing tackle, held a slide; B = next player; RB held = this man closes down; no direction = he holds his place in front of the goal and closes in slowly. A press as the ball changes hands does no harm (s_won, had): design/swapab.c.

## Tests (no pictures, seconds)
- `flow.sh "LOSS=.12" "LOSS=.2"`: how the football flows for some values of the knobs. Aim: 80% of passes arrive, 3 in a row, over a second on the ball.
- `human.sh`: the robot with the buttons against the five levels.
- `sim.c`: any two sides; `PENS=1` for shoot-outs. `aim.c`: how often each kind of shot goes in, one man against the keeper; `buttons.c`: every way of pressing the buttons does what the help says.
- `shots.sh OUT.png "frames" scale`: pictures. `cost/`: instructions a picture on the real Cortex-M33 code (unicorn).

## Sources
Sounds: freesound.org, Creative Commons 0, see `assets/make_clips.py`. Players, crowd and grass are drawn by `figures.py` and `ground.py`.

## The look (0.3.0)
- `figures.py`: the players. A jointed body posed in code, seen from above, lit, made into pixel art: `assets/men.png` (48 frames, 8 directions) and `men_big.png` (menu pages). `pack_men.py` turns both into `src/men_pack.h`; run it after any touch-up by hand.
- `ground.py`: crowd, boards, grass. `wordmark.py WORD NAME`: the gold words.
- `scenes.py`: the title picture and the icon pictures in Blender, on the processor; `pix.py` makes them pixel art.
- `src/view.inc` draws the match: `pitch_look` has the five kinds of weather, `man_frame` picks the animation.
- `throws.c`: throw-ins, corners, goal kicks and free kicks: where the ball goes and who gets it (FB_THROW=y starts the game with one).

## The roguelike (0.8.0, UNDERDOGS is a working name)
- `src/run.h`: clubs, bosses, traits, charms, powers, strange matches, challenges, stories. `run.inc`: the rules and saving. `drill.inc`: the challenges. `rundraw.inc`: the pages. `mods.inc`: what a run may bend in a match. `lucky.py` draws the 24 x 24 pictures.
- `src/robot.inc`: a robot plays whole runs through the real pages (desk only): `UD_ROBOT=runs FB_BOT=.6 UD_CLUB=0`; `UD_FORCE=charm`, `UD_FORCEP=power` start with one.
- `UD=page` opens a page; `UD=5 UD_TYPE=1/2/6 UD_WHICH=n UD_STAGE=n FB_BOT=1` starts a match, a challenge or a boss. `UD_FIT=1` prints texts that do not fit.
- Is it fair? `UD_LIVES=1 UD_ROBOT=n` replays lost matches, so a run goes through all four leagues (0.8.1, robot .7: short matches about 87, 74, 62, 71%, bosses 60, 46, 56, 27%). `UD_PLAN=challenge UD_STAGE=league UD_N=250` searches simple button plans for the best result a challenge allows.
- The large men of the posters and pages: `PAGE`, `BUST`, `POST`, `LIE` in `design/figures.py` (four sizes), in the order of the `BIG_`/`PS_`/`PL_` enum in `src/front.inc`; `figures.py` then `pack_men.py`. Drawn by `pman()`; bosses in `boss_scene()`, the road in `tale_scene()` (`src/rundraw.inc`).
- Room in front of goal: `thin()` in `src/brain.inc`: one attacker (two when the ball is wide) and two defenders in the box, the others at its edge or out wide; attackers keep out of the line between the ball and the goal. Knobs BOXA, BOXB, MOUTHX, MOUTHY.

## Camera, blocked shots, snow (0.9.1)
- `camera()` in `src/view.inc`: with the ball the picture moves towards where our man faces, without it towards our goal (knobs LOOK*). `design/camera.sh A.so B.so` measures what is in view, `FB_CAM=1` logs it.
- `off_body()` in `src/play.inc`: a shot that hits a man may come off him, more often when it is hard and he is not gifted (BLOCKP); at the edge of him it goes on towards the goal.
- Snow: patches on the grass, lines swept (`snow_row`); the ice of the roguelike keeps the white pitch (`s_ice`).

- 0.9.4 (0.9.3 was never sent): the user found 0.9.1 too twitchy and wants "a bit more visibility over time without the camera flying around". With the ball the picture leans mostly to the goal he attacks (LOOKG), partly where he faces (LOOKM), and glides there slowly (LOOKT 2, a spring that starts and stops gently). `camera.sh` now also prints how calm it is. Jolt and turns back a minute while dribbling: 0.9.0 .24 and 31, 0.9.2 .41 and 51, 0.9.4 .21 and 30. Never go above 0.9.0.
- 0.9.2: The Mirror can be the boss of the Town League (one in three). `UD_BOSS=n` makes every boss that one. Robot, bosses 6 in leagues 1 to 3: 69, 63, 48% won.

## Replays, extra time, penalties (0.9.0)
- `src/replay.inc`: the last eight seconds as positions, thirty a second (36 KB). A replay puts them where the picture looks and puts everything back (`rp_save`, `rp_back`); it never changes the match. By itself after a goal, not in shoot-outs and challenges; from the pause menu always.
- `G.decide`: what follows a draw (0 nothing, 1 extra time then penalties, 2 penalties). The cup is always 1; UNDERDOGS keeps its "next goal wins", then penalties.
- `design/pens.c`: how often penalties go in and are saved, and that a level match always gets a winner. Desk: `FB_PENS=1`, `FB_DRAW=1 FB_CLOCK=87`, `FB_NOREP=1` (no replays by themselves).
- `design/guide.py SHOTS` writes the guide (docs/kickabout-guide.html) and its pictures from recorded scenes; the tables come from `src/run.h`.
