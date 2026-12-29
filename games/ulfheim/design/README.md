# Ulfheim (working title): notes

## 0.6.0, 24 December
- **Pace.** Rounds 10 to 20 used to last 131 to 348 seconds; the last creature came in at 75 at the latest and the rest was waiting. Now everyone is in after 40 seconds, creatures walk faster from round 5 on, and after the last one has come in the rest hurry more and more (`brisk` in `fight_step`). Fast-forward stays on from round to round. Measure with `HF_BOT=1 HF_TIMES=1 HF_SAFE=1 HF_QUICK=12`.
- **Weapons think ten times a second** about whom to aim at, not in every step: with 100 weapons the fight costs less than half (`HF_COST=1`, `HF_NOCACHE=1` for the old way).
- **The War Beast** comes in round 10 and 15 (and 25, 35..). It takes about 80 seconds from edge to ship on any map (`pace`), shells the nearest weapon and stops it for 4.5 s, and charges at two thirds and one third of its health. `HF_BEAST=x` changes its strength. The user has not yet chosen the look: `/tmp/ulfheim_boss_choices.png` had four.
- **Chests** (`chest_luck`): the bigger the kill the likelier; at most two a round; bosses always leave three, one golden. They are opened when the round is over: one of three treasures (`T_` in `fight.inc`). Treasures come only from chests, levels still give the older finds.
- Art: `design/treasure.py` (chests, mine), `design/faces.py` (portraits, signs), `design/sprites.py`, then `design/pack.py`.
- Runs kept by 0.4 and 0.5 can still be taken up.

## 0.7.0, 24 December: the second upgrade goes two ways
- 16 forms (`FORK` in `fight.inc`), as on the weapon sheet shown on 23 December. Looks in `design/forks.py`, shots in `fire()` and `fxdraw.inc`, sounds are the cooked ones at another pitch (no more RAM).
- A weapon at its best without a chosen way (older saves, Master Smith) shows a gold arrow and chooses for free.
- The old per-weapon finds stay: a find that gives all railguns what Line Shot has makes the other way more worth having; a weapon that has both hits 30% harder.
- Balance: `HF_DEALT=1 HF_SHOW=2k HF_FORK=0/1/2 HF_FOE=..` prints damage a second. `HF_PANEL=1` shows the choice. `s_grow` went 1.25 -> 1.31 because the forms are strong.

## 0.8.0, 24 December: four idols, and everybody walks
- Bosses: The Bell, The Pot Belly, The Tower, The Jaw (`design/idols.py`, `idol_step()`), instead of the War Beast. A run shuffles them (`s_idols`, kept in the save): the first in round 10, another in 15, then 25 and 35. After round 10 they have a fifth more health, fire faster and do more of what they do.
- Walks: `design/walk.py` poses the figures (stride, sway, arms). Eight pictures for two steps, four for wagons and giants; the giants' sway and recoil is done while drawing (`lean` in `thing_rows`).
- `design/fast.py`: the same renderer, asking only the parts that are near. All pictures in 90 s.
- Looking: `HF_PARADE=sort` (with HF_BOT=1 HF_SHOW=20) one creature on an empty road; `HF_BOSS=0..3` forces the boss; `HF_ORDER=1` prints which come; HF_LOG prints what idols do.
- Size: .mote 964,548 of 1,048,576 bytes. More creatures need packing first (rows without their empty ends would save about a third).

## 0.9.0: fifteen more creatures, eighteen more weapons

- **Pictures are packed** (`design/pack.py`, `unpack()` in `src/draw.inc`): half a byte a pixel. 0..13 is one of the 14 colours likeliest to stand to the right of the colour before (`NEXT`), 14 "as the one above", 15 the colour itself in two halves. Every eighth row can be the first, so both cores can start where they like. 582 KB become 296 KB, no pixel changes, no measurable cost. Portraits are 8 bits with a palette of their own (`FACE_PAL`).
- **Creatures** (`src/horde2.inc`): moles, bomb carriers, gold runner, snow sneaks, bomb balloons, mechanics, shamans, burners, frostbacks, two heads, drills, barrel walkers, magnet carts, siege guns, the Warlord (round 18). `SORT[].from` is the round each first comes in; two new ones in most rounds from 6 to 16. `AWAY(f)`: under the ground, nothing touches it. `HID(f)`: nobody aims at it.
- **Weapons** (`src/arms2.inc`): `FLAK` .. `WALKER`, after `WARD`. They have two plain upgrades, no two ways and no find of their own (`NFORK` 8). What leaves the weapon (marines, walker, drones) is a `Unit`; walls and clouds have lists of their own; mines share `s_mine` with the Minefield treasure. In the game the short-range armour weapon is called CUTTER, because MELTER is already one of the Torch's two ways.
- **balk**: how much holding, pushing and turning a creature has had. Without it several walls, horns or mind stones held one for ever and a round never ended.
- **Sounds**: the cooked ones now lie in the engine's arena (85 KB from `mote->alloc`), which freed 54 KB of game memory; seven new dishes, `S_SAW` .. `S_GAS`.
- The LAST STAND treasure asked `sfx()` for a cooked sound and read outside its table; `sfx()` now passes those on.
- Runs kept by 0.8.0 go on (`have2` holds the weapons in 32 bits).
- Tests: `HF_KIND=n` any weapon on the range (`HF_SHOW=20`), `HF_WITH=n` what stands beside it, `HF_FOE2=n` who comes with `HF_FOE`, `HF_PAN=x,y`, `HF_WIDTHS=1` texts too wide for the screen, `HF_LOG` also says DOES (what a creature does) and HOME (who got through).

## 0.10.0: smaller land
Two pieces come with the chosen one at the start and one more in rounds 3, 6 and 9 (`land_more()`). Nothing hurries creatures in secret any more: only RB, by the player. Toughness: start 2, growth 1.33 a round. Machines are slowed less by cold and force walls hold a creature for 5 seconds at most.

## Guide
`design/guide.py SHOTS` writes docs/ulfheim-guide.html and its pictures from recorded scenes; tables come from `src/fight.inc`. Recording: MOTE_REC with HF_SHOW/HF_KIND/HF_PAN (weapons), HF_PARADE (creatures), HF_CHESTS, HF_XP, HF_MAP.
