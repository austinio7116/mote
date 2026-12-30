# Volley (working title): notes on 0.1.0, 25 December 2026

Tennis seen from behind the near player, against an opponent that learns where you hit. The user's starting point: "tennis like top ranking tennis on gameboy as a start". Only the feel is the reference; no picture, name, text or sound comes from it.

## What we know of the reference
- Seen in one screenshot: a fixed view from high behind the near baseline, the whole court on screen, you at the bottom, the other player at the top.
- From reviews and wikis: the two face buttons are flat and topspin, Select is slice, Start is lob; A or B tosses the serve and a second press hits it, a mistimed one is a fault; normal scoring; a ranking ladder, different surfaces, own power and foot speed, doubles.
- Sources differ on the buttons (Wikipedia speaks of one button). No manual found. Speed of rallies, timing windows and movement speed were NOT confirmed: ours are tuned with test players.

## Controls
D-pad runs; held while hitting it aims (up deep, down short). A flat, B topspin, LB slice (with down: drop shot), RB lob. A on a high ball: smash. Serve: any stroke button tosses, press again at the top, left/right aims. MENU pauses.
Press early and the stroke waits up to half a second; then the feet plant, the player slides to the ball and the pad aims.
Lights (the only two inventions, both optional): three perfect hits make one, two at most. A light is used to blink up to 2.6 m to a ball out of reach (just press), or to bend a shot in the air (keep the button and hold a side after hitting; it never goes over the line).

## Files
`src/play.inc` ball, strokes, both players (the same code for both); `src/mind.inc` the opponent and what it learns; `src/draw.inc` picture; `src/sounds.inc` + `synth.inc` (Hanabi's) sound; `src/bot.inc` test players. Art: `assets/figures.py`; sound recipes: `design/sounds.py`. After either, `./tools/mote bake games/volley`.

## Tuning numbers (`play.inc`, `mind.inc`)
- Fixed step 1/120 s. RUN 4.2 m/s, full speed in 0.1 s, REACH 1.75 m, PACE .72 (all flight times), HEAT 3% faster per stroke up to HOT 50%, QUICK .60 s is the quickest crossing of the whole court, TIRED: wilder after 20 strokes.
- Timing: pressed 0 to .14 s before the ball arrives PERFECT, to .26 good, to .42 or more EARLY, up to .13 s after LATE. Poor hits land shorter (SAG), slower and wilder (WILD); so do hits at full stretch or on the run (HURRY).
- Serve: within .06 s of the top perfect, beyond .21 s nearly always bad.
- Levels (`HANDS`: reaction, mistiming, boldness, legs, softness of its shots): EASY .42 s, MEDIUM .33, HARD .26, EXPERT .23. It runs no faster than you, uses the same strokes and timing windows, reacts late and never sees the buttons. All levels learn alike.

## What it learns
Two small softmax layers (direction; drive, short or lob) over 16 things it can see: the side you must hit from, whether you have to run, your last direction, where it stands, serve side, second serve. 96 numbers, one step of learning per stroke. It then waits where it reaches most of what it expects. TRUST grows with the strokes it has seen (half at 60). Saved after every game; FORGET ME on the title clears it.

Chosen by measuring (`design/lab.py`, about 23,500 strokes of six test players; share guessed / surprise in bits after 150 strokes, 1.58 = knows nothing):

| player | simple counts | exact table | softmax, .10/.995 | 16-12-3 network |
|---|---|---|---|---|
| hits left 82% | 82% .86 | 81% .96 | 82% .89 | 82% .92 |
| hits away from it | 46% 1.04 | 64% 1.04 | 62% 1.03 | 62% 1.00 |
| goes right when made to run | 63% .98 | 61% 1.02 | 61% 1.00 | 61% .98 |
| random | 39% 1.56 | 39% 1.61 | 39% 1.61 | 37% 1.65 |

The network was no better and made worse guesses early, so the layer stayed. (The game uses .08/.995.)

## Measurements (`design/sim.sh`, `design/sim.c`: real game code, test players on the real buttons, a quarter of a second late, on a D-pad)
HARD, first to 3 games, 4 matches in a row, 100 players each. Share of points won by the player, match 1 / 2 / 3 / 4:

| player | it learns | learning off |
|---|---|---|
| 82% to the left | 44 27 23 23 | 66 68 69 69 |
| the same, changes to right after match 2 | 44 26 41 21 | 66 68 67 68 |
| mixes sides and strokes | 48 50 50 50 | 49 50 49 47 |
| steady topspin, varied sides | 58 59 58 57 | 58 60 60 58 |
| goes right when made to run | 75 73 73 72 | 76 74 76 78 |

- One-sided player inside match 1 and on, per 30 strokes: 58 49 38 29 31 26 31 28 ...
- Rallies (strokes): mean 6.8 steady, 8.2 mixed, 11.5 one-sided (it gets everything back). Points end with a ball not reached 64 to 84%, out 13 to 27%, net 3 to 8%.
- Matches: 5 to 7 minutes on HARD, 2 to 4 on EASY. A full set about 14.
- Levels, points won by weak / steady / mixed / good test player: EASY 62 96 94 98, MEDIUM 33 86 81 93, HARD 11 59 49 78, EXPERT 5 40 30 68.
- Time from its stroke to yours: mean 1.56 s EASY, 1.30 MEDIUM, 1.26 HARD; under .9 s 0, 6, 9%.
- Without lights (PIPS 0) the tennis alone gave rallies of about 4 to 6, measured just before the last tuning.
- 20, 30 and 60 pictures a second give much the same results (20 a little harder for the player).
- Work on the real Cortex-M33 code (`design/cost`, instructions a picture): mean about .4 million, worst 1.2 million with eight voices of sound, against 9.3 million at 30 a second. This counts instructions, not waits for flash.
- .mote 63,864 bytes; 42 KB of RAM.
- Address and undefined-behaviour checks: 8 test players incl. random buttons, no errors.
NOT tested: on a Thumby Color, by a person, and nobody has heard the sound.

## Switches (desk only)
`VOLLEY_BOT` 0 steady, 1 left, 2 mixed, 3 weak, 4 changes habit (`VOLLEY_FLIP`= after how many strokes), 5 good, 6 right when made to run, 7 random buttons, 8 a made-up person (`VOLLEY_PERSON`= which); `VOLLEY_BENDS=1` uses the bend; `VOLLEY_SEED`, `VOLLEY_LEVEL` 0..3, `VOLLEY_GAMES` 3 or 6, `VOLLEY_DUMB=1` learning off, `VOLLEY_LOG=1`, `VOLLEY_SHOW` 1 between games 2 result 3 pause, `VOLLEY_SAY` which line, `VOLLEY_HELP` 1..3.
Simulator: `sh games/volley/design/sim.sh /tmp/sim; BRIEF=1 CURVE=1 /tmp/sim bot level matches players [learning off] [games] [log]`. Any tuning number can be overridden: `sim.sh /tmp/sim -DRUN=4.5f`.
`design/cost` needs unicorn and pyelftools: `gcc -O2 -shared -fPIC cb.c -o cb.so; sh mk.sh volley ~/thumby-color/mote/engine/audio/mote_audio.c 8; python run.py volley.8.elf 0 1500 0.0333333 name VOLLEY_BOT=2`.

# The bosses learn you (0.8.0)
`src/mind.inc`, `src/brain.h`. All four bosses watch every match of every run of the roguelike, their own included, and share what they know. Two neural networks with two hidden layers each (32 and 20 cells, 4,793 weights; 0.7.0 had one layer of 12, 535 weights), trained on the console while you play, a few steps a picture:
- the reader (56 inputs) guesses your next stroke: left, middle or right; topspin, flat, slice, lob or drop; early, clean or late; how hard. It sees where both players stand and how they run, your last three strokes (where, which, how clean), the ball that comes, the serve box, the rally, hearts, lamps, the court, and counts of what you usually do when it is like this. The boss waits where it reaches most of what is expected, further in for a drop, further back for a hard one, and reacts faster when it was right;
- the planner (42 inputs) guesses how much a stroke hurts you, from the same picture and the stroke. The boss plays what it likes best, bent by its character.
"Where" means where the stroke was aimed (known only after it is hit). Kept between runs (kv `mind`, 10 KB; 56 KB of the arena while playing). In words: the notebook before the match and the last page of STATS. Friendly matches, tournaments and careers do not use any of this (9 of 9 the same as 0.7.0).
- School: `sh games/volley/design/school.sh /tmp/sc; /tmp/sc teach n=14000 seed=5 > games/volley/src/brain.h` (about 4 minutes): mostly made-up people (`VOLLEY_BOT=8`, `VOLLEY_PERSON`), each with habits by side, by run, by order of strokes, by ball, by serve box, and one weakness of timing. After any change of the inputs, teach again.
- Examination on other made-up people: `/tmp/sc world=0 bot=8 dumb=0 adapt=0 n=20`. Third run:
  - where: 56% right; the 0.7.0 network, taught on the same people and marked the same way, 54%; the best possible 72%. People who repeat an order of strokes are still the hardest to read;
  - which shot: about 52%, always saying topspin gives 25 to 42%. Timing: about 80%, always saying clean gives 76%: little learnt there;
  - a wider network (48 and 32) was no better, a smaller one (16 and 12) nearly as good.
- Points a made-up person wins, learning off / on / on and they hit away from where the boss waits (Wall and Twins measured before their skill was lowered from .36 to .31 and .55 to .47): Wall 38 / 18 / 30, Twins 30 / 19 / 22, Magician 18 / 12 / 15, Number One 15 / 10 / 17.
- The boss is the hardest opponent of its world (whole runs, points won in match / tough match / boss, worlds 1 to 4): very good player 93 86 73, 85 73 60, 78 62 51, 72 57 47; middling 88 74 58, 75 60 54, 61 54 44, 56 47 40.
- Whole runs won by test players that never adjust: very good 78 of 96, middling 30 of 96, clumsy 0.
- Work (`design/cost`, `VOLLEY_BOSS=1`): about 30,000 instructions a picture more than with learning off, of 9.3 million.
- `VOLLEY_DUMB=1` learning off.

# The roguelike (0.5.0, working name in ROGUE_NAME of src/rogue.h)
A run through four worlds, 6 rows of stops and a boss in each. A match is a fight for hearts: every point costs the loser a heart, and yours last for the whole run (+2 for a match won). Three perfect hits light the lamps; the next stroke that has a trick does it. 48 tricks (4 strokes, serve, always at work, curses), 5 strange courts, 10 events, 4 bosses.
- `src/rogue.h` tables, `src/rogue.inc` rules, `src/roguedraw.inc` pages and pictures; hooks in play.inc and foe.inc act only when `s_rogue` is set (checked: other matches come out exactly as in 0.3.2 when built without fast-math).
- Pictures: `design/cards.py bake`, `design/clubmap.py bake`.
- Test of whole runs through the real pages: `sh games/volley/design/roguetest.sh /tmp/rt; /tmp/rt n=16 bot=5` (bot=7 random buttons, for -fsanitize=address). It also saves, leaves and comes back once in every match.
- Nothing in it is taken from Fairway's Rogue Links: every picture, trick, story, stop and the map (one enormous court whose painted lines are the ways) was made for tennis in 0.5.0. Only the tools solid.py and coder.py are shared. Keep it that way.
- 128 runs each: near-perfect player wins 85% (37 min a run), middling one 41%, a clumsy one 2% (ends in world 1 or 2). The same as 0.4.0 within chance. These are test players, not people.
- 0.9.0: three skills (SPEED, POWER, SPIN, levels 0 to 10, something new at 4 and at 8), trained by playing, by drills on training grounds (stop N_TRAIN, `R.drill` 1..3), by the goal of an ordinary match and by training cards; four ways to play at the start (WHO); 13 new cards (new ones only at the end of ITEM: `RS.found` is saved by number), the same stroke card twice makes it better (`R.plus`), five sets of tricks (FAM, FAMOF), three more strange courts. Opponents grow as well, world by world (GRUN, GPOW, GHEART, SK1..3 in rogue.inc; can be set with -D to try others). Runs saved by older versions cannot be carried on; the numbers over all runs are kept.
- Balance of 0.9.0 (runs won by the test players): very good 27 of 32, middling 20 of 48, clumsy 0 of 48, nearly always out in the first world, as in 0.8.0. World 1 was made a little easier after that. The test players do not aim, so the spin drill is not measured.
- More switches: `VOLLEY_WHO` 0..3, `VOLLEY_LV=583` the three levels, `VOLLEY_LAMP=3`, `VOLLEY_HEARTS`, `VOLLEY_NODE=9` training, `VOLLEY_COND` up to 8.
- Desk switches: `VOLLEY_RUN=m` (map) or `s` (enter a stop), `VOLLEY_AT` row, `VOLLEY_WORLD`, `VOLLEY_NODE` 1..8 kind of every stop, `VOLLEY_CARDS=0,8,20`, `VOLLEY_MONEY`, `VOLLEY_COND` 1..5, `VOLLEY_TRICK` card + 1, `VOLLEY_EVENT` 0..9; `VOLLEY_BOT=5 VOLLEY_KIND=4` lets the test player play it.
NOT tested: on a Thumby Color, by a person, and nobody has heard the sound.

# The film
`games/volley/promo/`: `rec.py` records scenes into ~/thumby-color/film_volley, `points.py` lists what happens in them point by point, `cuts.py` (with `cuts_rogue.py`) chooses the pictures and words, then from the repo root `python3 games/fairway/promo/film.py games/volley/promo/film_walk.json OUT.mp4`. The walkthrough is of 0.6.0 (16:48, 46 MB); since 0.7.0 its boss scenes, the help and the statistics are out of date. If scenes are recorded again, choose the pictures again.

## 0.10.0
- People: `players.py` has 8 bodies (man, woman, big, lanky, curly, junior, bun, bob), chosen from the hair of the portrait (`body_of`, draw.inc), 234 poses each way. 245 KB of pictures.
- No celebration after an ordinary point: they turn and walk back (`walk_back`, game.c), check strings, wipe, idle. A fist only for a game, a set or a rally of 14 and more (`s_big`). Match end: `party()` = joy or slump, walk, handshake, then the results; LEFT/RIGHT there shows the point by point graph (`draw_flow`).
- Sound: 42 recipes (`sounds.py`), 53 layered sounds (`sounds.inc`); ambience only between points (`around`). Check with `sound_check.c`.
- Awards: `awards.inc`, 28, saved as "awards"; four open characters (WHO in rogue.h has 8, `lock`). Rogue: 8 bosses, two a world (`R.alt`, `bossn()`), 5 harder levels (`HEAT_`), 16 events, 11 strange courts, 12 goals. Ordinary opponents have habits (`QUIRK`, world.inc; foe.inc).
- Test switches: VOLLEY_AW=hex awards owned, VOLLEY_PICK character, VOLLEY_ALT=1 the second bosses, VOLLEY_HEAT, VOLLEY_FACE, VOLLEY_STAY seconds the test player waits at the end, VOLLEY_FLOW=1. roguetest: alt=0/1, heat=0..5.
- Work on a Thumby Color: mean .75 million instructions a picture, worst 2.2 million, of 9.3 at 30 a second (sound is half of the mean).

## 0.12.1: no birdsong
The recorded bird calls are gone from every court, by day and by night: they did not suit a tennis court. The crowd, church bells, cow bells and night crickets stay (tools/ambience/calls.py), and so do the Seagull, Parrot and Bat trick sounds.
The paper on the bosses' networks is made in design/paper (build.sh, exam.c, stats.py, paper.py).
