# Stowaway

A roguelike platformer on a seed ship full of aliens. A is the jump button (decided). The name is Stowaway (decided).

- `src/move.inc` the hero. Steps of 1/120 s. Full jump 31 px (2.6 tiles), tap 17, run 92 px/s, late jumps forgiven for 0.09 s and early ones for 0.12 s, corners nudge you aside up to 4 px, edges are caught by themselves (three tiles up), feet nearly on a ledge step up onto it.
- `src/things.inc` pots, coins, bombs (26 px blast, digs), ropes (8 tiles up, or down over a lip), two creatures.
- `src/draw.inc` the picture, all drawn by the game. About 0.5 million steps a frame, worst 1.2 (4.6 allows 60 pictures a second).
- `assets/hero.py` builds the hero from joints, `ground.py` the rock, `things.py` the letter grids, `back.py` the paintings; then `mote bake`.
- `design/course.py` the course, `sounds.py` the recipes, `icon.py`, `sheet.py` (the four worlds on one sheet).
- Test switches (desk only): `BW_WORLD=0..3 BW_POS=tx,ty BW_LAYOUT=0/1 BW_QUIET=1 BW_AUTO=1 BW_LOG=1`; clips in `promo/demo.json`.

## Decks
- `rooms/*.txt` 345 rooms drawn by hand, in letters (the legend is at the top of `design/rooms.py`, which packs them into `src/rooms.h` and complains of bad ones). 10 x 8 squares; `big` and `hall` are 2 or 4 of those. Keep rows 5 and 6 of a side open with floor on row 7 to join sideways; at least two open squares between columns 2 and 7 to join up or down.
- `src/level.inc` puts a deck together: a random way from top to bottom, halls and set pieces, rooms that fit the way, pockets beside it, then 2 or more places behind the hull whose hatches land where you can stand. `moves()` knows every move the hero can surely make; a deck is thrown away unless the exit can be reached with no bomb or rope, and no place you can get to is one you cannot leave (a ladder is added where that mends it).
- Same seed, same ship. Rooms are not repeated on a deck, and rarely soon after.
- `bash design/gen_test.sh /tmp/gen_test`, then `decks`, `moves`, `walk`, `picture`, `show` (usage at the top of `gen_test.c`). `moves` makes every move `moves()` believes in on the real physics; `walk` goes from entrance to exit. **Run both after any change to the movement, the rooms or the generator.** They leave creatures out.
- More switches: `BW_SEED=n BW_DECK=n BW_BACK=n` (start at hatch n, behind) `BW_COURSE=1` (practice room) `BW_AUTO=2` (a robot plays decks) `BW_TOUR=1` (and looks behind the hull) `BW_MENU=row`.

## How rooms join
- Each column of rooms slides up or down against its neighbour, the way runs down, up, across, in a spiral or down one great shaft (`style`), and where two rooms meet the wall may be shut, a door, a crawl, a window or gone (`join_side`, `join_down`). Some places stay solid hull. A style that keeps failing falls back to the simplest after 50 tries.

## What moves
- `src/flow.inc` water and lava: 3 x 3 cells a square, only near the camera. Water puts lava out in steam, and enough lava turns to rock. Spilt lava cools from the top until it is gone, so it cannot shut the way for good.
- `src/live.inc` barrels, crates, glass, weak floors, hull that falls when nothing holds it; turret, crusher, flame, spring, fan; walker, hanger, leaper, spitter, flyer, charger, fish, egg. One rule: a trap or a blast does the same to everybody. Every attack shows itself first (`state` 1).
- `src/dress.inc` furnishes a finished deck by its kind (overgrown, flooded, furnace, cargo hold, infested). After each group the way out is proved again twice: as built, and with every pane, crate and weak floor gone. Creatures and traps are NOT part of the proof.
- A deck is made a piece at a time (`make_step`) behind the running screen: the worst single piece is about 47 million steps.
- `design/stages/*.txt` small hand-drawn decks to watch one thing: `BW_STAGE=<file>`, and `BW_LIGHT=n` sets off the nth barrel.

## The worlds outside
- `assets/space.py` works out five planets on the sphere (light, weather, air, rings and their shadows); `assets/back.py 3 5 6 7 8` sets them behind the window.

## Doors and buttons
- The floor of a hatch and of the exit is a steel platform, three squares wide, that nothing breaks, and nothing may come to rest in the doorway (`steel`, `doorway` in `src/game.c`). `gen_test doors <first> <n>` bombs every door from all sides and then goes through it.
- A jumps (B strikes, RB bombs) unless the menu says the right trigger; the choice is kept. Scripted runs that jump with RB set `BW_LAYOUT=0`.

## The whole run (0.2.0)
- **Sixteen decks**: `deck >> 2` is the part (overgrown; flooded or cargo hold, by the door taken after the Horn; furnace; infested) and every fourth deck is an arena drawn whole in `rooms/boss.txt`. Home is the sixth place in that file.
- **Gadgets** (`gear.inc`, `tools.inc`, `gear_draw.inc`, `assets/gear.py`): one tool, one pack, any number worn. Any of them can turn up from the first run on.
- **Great ones** (`boss.inc`, `assets/boss.py`): the exit is sealed until they are beaten. `bot_fight()` in `robot.inc` beats all five, both in `gen_test boss` and in the game with `BW_AUTO=2`.
- **Saves**: slot 0 the jump button, slot 1 the logbook, slot 2 the run as it was when its deck began. A run gone on with must be the very same one: anything that a deck is made from has to be in `Run`. When `Run` changes, change `RUN_IS`.
- **Checks**: `gen_test.sh` modes decks, walk, moves, doors, gear, boss. In the game: `BW_SKIP=0|1` goes from deck to deck to the end by either door (`BW_STAY=1` waits at home); `BW_SUM=1` prints each deck as numbers, to compare before and after going on.
- **Guide**: `make_guide.py` takes its pictures from the game and the gadgets' words from `gear.inc`. **Icon**: `icon.py A|B|C|D`.

## More of everything, and the hidden way (0.3.0)
- **23 gadgets**: `is_tool()` and `is_pack()` in `gear.inc` say where each is carried; the rest are worn. Bits 0 to 22 of `s_have` .
- **Creatures** of the second lot are in `foes.inc` (`foe_step` one step, `foe_beaten` for those that do not simply end, `spiny()` for those not to be trodden on). Pictures: `assets/foes.py`.
- **The hidden way**, all in one run: golden key and sealed case (decks 2 and 3) give the Lens; with it the hidden hatch of deck 5 shows (its steel sill always does, and it works without the Lens); two decks of the Derelict or the Comet, with a relic; the forge on deck 10 or 11 takes Lens and relic and gives the Star Key; with that the Queen's arena has a second door, to three decks of the Black Hole, the Swallower, and another ending. `secret_of(deck)` in `level.inc` says what must be on a deck; a deck that cannot hold it is thrown away, and everything on it can be reached with no bomb or rope.
- Relics are of use while carried: the Warm Heart gives a heart on every new deck, the Frozen Eye shows the whole map. Giving one up is the price of the Star Key.
- **Making a deck in small steps**: `reach()` notes every move in the space where things will live later (`s_edge_to`), `stuck()` follows them backwards, and `prove()` does one look a frame.
- **Saves**: the logbook is now `0xB2` (an older one is taken over), a run `0xB5` (an older one is dropped).
- **Checks**: `gen_test secret <first> <n>`; `gen_test hard <deck> <n>`, the robot plays and counts what it loses and to what; `GT_SIDE=1`, `GT_BRANCH=1`, `GT_DEEP=1` for the hidden worlds. In the game: `BW_SIDE=1 BW_DEEP=1 BW_HIDDEN=1` (with `BW_SKIP`: the hidden way), `BW_GEAR=` letters a to v, digits 0 to 4 for what the hidden way needs.

## Three worlds in space, each with a rule (0.4.0)
- **The Derelict** (`HULK`): things fall slowly (`SLOW`). Jumps reach four squares and gaps six; the route finder knows. **The Comet** (`COMET`): ice under foot (`slick()` in `turn.inc`); spike boots and gecko gloves grip. **The Black Hole** (`HOLE`): a ring turns the whole place upside down.
- **Turning over** (`turn.inc`): `turn_over()` mirrors the map and everything in it top to bottom, so all the rest of the game goes on as if down were down. `s_flip` says which way up it is. For the route finder the turned-over deck is the second layer (there is no way behind the hull there), and `rings()` in `level.inc` puts the rings in. `*` in `rooms/hole.txt` is a ring, `n` spikes that hang.
- **The Swallower** (`eel_step` in `boss.inc`, `eel_draw` in `gear_draw.inc`): the body follows where the head has been (`s_eel`). The arena is the same above as below, because at half health it is turned over. A bomb in its open mouth does the most harm.
- **Shine** (`shine.inc`, `design/facets.py`): a reflection, not an animation, and never a light laid over the picture (a slanting band across the screen was tried: it is just a stripe). `facets.py` finds the shapes drawn in `ter0-4.png` and writes `src/facets.h`; run it after changing those pictures. Each shape has its tilt, so its highlight crosses that shape alone as the hero moves.
- **Checks**: `gen_test turn`; `BW_HALF=1` starts a great one at half health, `BW_HEARTS=n`.
- **Nothing loose in the Black Hole**: crates, tanks, pools, barrels and bursters are kept out of it (`dress.inc`, `spawn` in `game.c`). Turned over, they spill, fall or burst, and could shut the only way. The desk tests do not see this, as nothing flows in them: play the real game with `BW_AUTO=2 BW_WHY=1 BW_HEARTS=90` and look for `noway`, which prints the deck when there is no way left.
- **A pure roguelike**: nothing carries over from run to run. No unlocks, no starting gifts. The logbook only counts, and marks which steps of the hidden way have been seen. Keep it so.

## Whip, walk, icons, moves (0.5.0)
- **Backwhip**: the first part of a swing hits creatures behind and above (`hero_step`, first box). Creatures only: pots, barrels and the trader behind are left alone. `gen_test gear` checks it.
- **Early creatures** live by a slower clock: `things_step` sets `s_clock` to 0.88 on decks 1 to 3, 0.94 up to deck 7. Gravity is unchanged (his decision).
- **The walk between decks** tells how the last one went (`s_log`, `s_prev`, `told()`) and waits for A or B. The run is saved before it waits. Scripted runs do not wait (`BW_TELL=n` waits n frames).
- **Icons** of all you carry are down the right side (`carried()`), and the menu has WHAT YOU HAVE (`have_page`).
- **Moves**: ladder from behind, rope, wall, and the fall of the hero (`fallen()`, rows 9, 15, 17 to 19 of `hero3.png`).
- **Backdrops** of the five kinds of deck are greyed and darkened in the palette (`sunk()`, `grey()` in `draw.inc`), the hull is not touched: his choice, F of six, to keep each deck's colour. They keep all their detail: no open space. `BW_LOOK=1` nowhere, `2` everywhere (desk only).

## Three minutes a deck, and other things of 0.6.0 (in work)
- **The clock** (`breach.inc`): 3:00 on every ordinary deck. Not in the arenas, the black hole, at home or in the practice room. Words at 1:00 and 0:30. At 0:00 the hull is breached: a pane cracks for 1.5 s, then blows out; more follow, faster; hull comes away (never what you stand on, never by a door or ladder). Air pulls bits, things, creatures and you. Through a hole you are lost, whatever hearts you have. Holes keep 78 dots away from the exit and half that from hatches. `BW_TIME=<seconds>` sets the clock; `GT_TIME=0 GT_GEAR=<n> gen_test hard <deck> <n>` counts who gets out.
- **Boots**, both rare (`any_gear`): weighted, the pull is 0.62 of what it was. Magnetic: walk up walls; the air does not move you on a floor, wall or ladder. **In a jump they do not help**: the user's rule, "just don't jump".
- **Walks between decks** end only when a button is pressed, the first and last too. The next deck is made in slices of 5 ms a frame.
- **Doors**: UP and you are on your way in, and cannot be hurt. The stowaway's heart is given on the walk, not at the exit.
- **Endings** (`ends.inc`): thirteen, by what got you. **Liquids** are drawn by `wet_draw.inc`.
- **What may come next**: `options/opts.py` drew the choices shown on 24 December 2026 (E creatures, I items, D secrets of a deck, R secrets of a run, P platforms). Build only what the user picks.

## Platforms, seven creatures, two items (0.6.0, 24 December)
- **Sliders and lifts are part of the rooms** (`-` and `|` in `rooms/*.txt`, legend in `design/rooms.py`). `level.inc` lifts the lanes out into `s_mover`; `lane_port()` says where one gets on and off, and the route finder has a move `RIDE`, so the only way on may be a platform. Anything that would block a lane is taken out again (`lanes_ok` in `d_sound`). `movers.inc` moves them; rooms with lanes never go into the Black Hole.
- **Creatures** in `foes2.inc`: MIMIC, WELDER, ECHOER (not ECHO: `synth.inc` has a macro of that name, and the compiler says nothing), MOUTH, GRUB (the hull worm; WORM is a boss), SWARM, BOMBER. Letters 4 to 0 in `dress.inc`, each with the first deck it may be met on.
- **Rings are part of the rooms, not an item** (`(` and `)` in `rooms/*.txt`, `s_hoop` in `level.inc`, `rings.inc`). Each stands on solid hull at the end of its floor. The route finder has a move `HOOP`, so the only way on may be through them. Two decks in five are sure of a pair, up to two pairs on a deck, never in the Black Hole.
- **shrink potion** in `tools.inc` (`s_small`; `d` is a duct square, open only while `s_ductok`, that is while the small hero is moving). `d_duct()` puts a small room with gems behind a duct on about half the decks.
- Memory on the Thumby Color: 624 bytes left. Something must give before much more goes in.

## Lasers and the explosion (0.6.0, in work)

All of these are letters in the room drawings (`design/rooms.py` lists them), code in `src/lasers.inc` and `src/laser_draw.inc`.

- Gate: one beam that goes off for a second, then on.
- Sweeper: it hangs at the back and its beam comes forward. Only the foot of the beam, on the floor, can hurt; jump that and run on under the beam.
- Trip wire: runs across the way you walk, from the back wall to the front, at ankle height. Jump it, or it calls creatures.
- `gen_test lasers 0 99` plays every laser room with the lasers on, both ways, from five moments of the swing, and says which cannot be crossed unhurt.
- Sniper: its aiming line follows you, stops, then it fires. Only a bomb destroys it; the whip does nothing.
- Mirrors: turn one with the whip to melt a thick glass door. A bomb breaks that door too, so the light only saves a bomb.

The explosion is `src/blast.inc`, with shading made by `design/blast.py`. Stages to see each one are in `design/stages/`.
Option films for the boss fights and the narrow doors come from `design/options/fights.py`.

## The Copy as the Giant, and the packed hero (0.6.0, 24 December)

- The user chose look A and fight 1 of `assets/great/twin.py` (the five designs). `assets/great/giant.py` makes its thirteen pictures and writes `src/giant.h` in runs of one colour (17 KB). The states are listed over `two_step` in `great.inc`.
- It must be dangerous: standing still anywhere in the arena has to kill you (about ten seconds with four hearts). It lies open only after an attack that missed. Landing on raised spikes hurts it.
- Bosses are drawn however far off the screen their middle is (`things_draw`); small things are still skipped.
- The hero's sheet is packed by `assets/pack_hero.py` into `src/hero_pack.h` (19 KB instead of 132). **Run it after every change to `hero3.png`.** `hero3.h` is no longer used.

## Background sound (0.6.5)
- `src/amb.inc`: twelve places (eight kinds of deck, behind the hull, great ones, home, the walk and title), each a row of numbers in `AMB[]`: four chords, a little moving air, and two kinds of far-off sound. It is made as it plays, on the sound side; the game only says which place and how loud (`amb_where` in `game.c`).
- Every scale has E and B in it, because the coin sounds are E and B. No chord may hold two notes a half-note apart.
- It goes down under loud game sounds, to 40% when you are lost or the hull is open, and to half in the menu. The menu row BACKGROUND SOUND is ON, QUIET or OFF, kept in slot 0 beside the jump button.
- Cost: about 0.3 million steps a frame on average, of the 9.3 there are at 30 pictures a second; 0.8 KB of memory. About 690 bytes of module memory are left.
- `ambbench.sh OUT` builds a player that writes the sounds to a file; `ambience_page.py` makes the page to choose from. `BW_AMB=1` says which place is played.

## One direction at a time (0.7.4)
- The d-pad cannot press two directions. `ducks()` in `move.inc`: walking against a gap one square high, he goes down by himself. DOWN held for 0.25 s with more than half of him over an edge lets him down to hang. The robot no longer holds DOWN to crawl, so `gen_test` proves the decks with one direction.

## The copying machine (0.8.0)
- What it is: `src/dust_put.inc` (which decks have one, which room), `dust.inc` (play), `dust_draw.inc` and `fire_draw.inc` (pictures), `dust_notes.h` (its sounds). Rooms are drawn in `rooms/dust.txt`, the dust blocks with them. Two crystals: the way (amber) and the firework (pink), about two to one.
- **How a third crystal is added**: a number beside `WAY` and `FIRE`, a step in `dust_step`, a picture in `dust_draw`, a share in `dust_choose`.
- **The prize is only light until every block has been stood on, in order, without leaving the light.** Do not give it out in any other place than `prize_out`. In the light `have()` is 0 for every gadget but those in `ALWAYS`; ropes, bombs and thrown things go out there.
- How often: `dust_nth`. A third of the ships have none, none has more than two; never on decks 1 and 2, with a boss, at home or in the practice room. Everything comes from the seed, so a saved run finds the same machine.
- **After any change to a room or to how the hero moves**: `python3 design/dust.py; python3 design/rooms.py; bash design/dust_test.sh OUT; OUT paths` (the plain hero can do every room, both ways round), `OUT record > design/dust_runs.txt; python3 design/dust.py` (the run of the copy), `OUT cheat` (nothing gets the prize without the way), `OUT fit` (each room finds a place and nothing stands in the light), `OUT rare 900`, `OUT picture FOLDER`.
- The clock stands still while the firework runs.
- Desk switches: `BW_DUST=0|1|2`, `BW_DROOM=n`, `BW_DGO=pixels before the machine`, `BW_DPRIZE=0..5`, `BW_DGEAR=n`, `BW_RUNS=n`, `BW_DPLAY`, `BW_DWAIT`, `BW_DSHOW`.
- Cost, on the device's own code: 1.9 million steps for the worst picture with the machine; the worst picture of the game is a dark deck with smoke and fire, 2.3 million.
- **Backdrops are packed** (`src/pics.inc`, `assets/pack_back.py` -> `src/back_pack.h`): LZMA, nothing lost, 337,920 -> 192,895 bytes. After a change to `back0..9.png`: bake, then `python3 assets/pack_back.py`, then `pic_test`. They are unpacked into the engine's shared memory (up to four at 33,792 bytes, and 9,836 for the tables), a few ms in every picture and before they are wanted (`pics_soon` in `game.c`: any new way to another backdrop must be added there, or it is made on the spot, about 4.4 million steps). `BW_SLOTS=0..4` says how many fit, `BW_PIC=1` tells when one is made on the spot. With 0 the soft copy `PIC_SOFT` is drawn.
- `design/pic_test.c` (built like `gen_test.sh`) compares every dot, in slices of every size, and feeds it damaged data.
- **Gadget sets** are `Gears` (64 bits, `GB(g)`); the saved run is 0xB7. A run kept by 0.8.2 or before is dropped, the logbook stays.
- **Stack**: 4 KB on the device, of which the runner uses about 1.5 before the game. Deepest in the game: the dust machine's light, 1,760 bytes.
- **Tools**: everybody carries two (`slots()`), one more with the tool belt. `s_tool` is in the hand, `s_belt` the others in the order they come round; while a slot is free the bare hand (the whip) is one of the round. UP twice: next one, on the ground or in the air. UP twice and held .45 s: put down, only on the ground. Beside anything UP is for, neither. `BW_BELT=2` tries two more slots. `next/clumsy.c had 0 300` in remaster_work/stowaway counts what a player carries deck by deck.
- `gen_test texts` (with `BW_WIDE=1`): every item text at both edges of the picture; a line that leaves it is printed.
- `src/pump.inc`: the pump and the float ray. What belongs to one spot (`fixed()`) does not float; the ray does nothing in the Black Hole.
- `src/collar.inc`: the collar. Crawler, leaper, spitter, charger and flyer can be tamed (`tameable`); its own steps are `pal_step`, riding `ride_step`. `s_rough` is set while a blast or somebody's shot is at work: only then can it be hurt.
- `src/over.inc`: the ceiling belt, from deck 13 on (after the Climber). State `TURNED`; the hero's box stays as it is, only his fall is turned; for the picture the rows about him are changed round and back (`rows_round`).
- `src/hole.inc`, `src/hole_draw.inc`: what lives in the Black Hole: THREAD (The Stretched), SINK, SKIP, SIDER. Their letters in the maps are the codes 1 to 4 (`d_mark` kinds 6 to 9). They are as wide as they look (`wide_of`), and are drawn from soft limbs (`limb`, `curve`), not from sheets. What they do:
  - `src/thread.inc`, the Stretched: hunts along the ceiling, reaches along a red line (get out of it), drags what it caught, slams with a shock along the floor (jump it). Five blows (`TH_LIFE`), thrown things and blasts count double. At most one on a deck, never on the first of the zone.
  - SINK hunts, pulls harder the closer he is (`sink_grip`), and swallows: 2 hearts, up to 6 gems, thrown across the room. It eats pots, gems, creatures and shots, grows, and bursts at three; the burst hurts nearby. Ladders, ropes and ledges hold him. At most two on a deck.
  - SKIP: up to three leaps in a row, three blows. SIDER: up to two falls in a row, three blows.
- Desk only: `BW_SCENE=1` logs what these four are doing; `BW_HUNT=1` lets the look-ahead player seek out the Stretched.
