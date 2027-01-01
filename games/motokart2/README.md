# MotoKart 2

A 3D kart race for the Thumby Color, built on the Mote engine. It is the sequel to MotoKart (`games/motokart`), with
16 circuits, twelve drivers, its own items, and a battle for a gold cup in three arenas.

```bash
./tools/mote run games/motokart2
./tools/mote push games/motokart2 --launch
```

**Controls** (emulator key in brackets):

| Action  | Button      |
|---------|-------------|
| Throttle| `A` (`.`)   |
| Brake / reverse | `B` (`,`) |
| Steer   | `LEFT`/`RIGHT` (`A`/`D`) |
| Drift (hold while steering → mini-turbo) | `RB` (`Space`) |
| Use item| `LB` (`Shift`) |
| Throw it behind you | `DOWN` + `LB` (`S` + `Shift`) |

Choose in the menu with **UP/DOWN** and **A**: Grand Prix, single race, battle, time trial, challenges, two players.
Then **LEFT/RIGHT** picks the circuit and **UP/DOWN** the difficulty.

**Battle**: there is one gold cup. Whoever carries it collects seconds, and the first to 30 wins. Touch the carrier to take
the cup. A carrier who is hit by an item drops it. After it changes hands nobody can take it for about three seconds; the
arrow is white during that time and gold when it can be taken again. A beam of light stands over the cup, and an arrow at
the side of the screen shows which way to turn. Two players choose the battle with **UP/DOWN** on their circuit page.

**Items**: drive through a parcel to get one. The stronger ones go to the karts at the back; how far a kart is behind the
leader counts as well as its place.

| Item | What it does |
|------|--------|
| Fizz | Hold **LB** to shake the can, let go for a speed boost. The longer you shake, the longer the boost. |
| Triple fizz | Three boosts, one for each press. |
| Hot chilli | 7 seconds in flames: faster, also on grass. Nothing hurts you, and whoever you touch spins. |
| Steam engine | About 5 seconds as a very fast train that steers itself and knocks everybody aside. |
| Jam | Drops a puddle behind you. The first kart that drives into it spins. |
| Paper plane | Flies at the next kart ahead and spins it. A drift just before it arrives dodges it. |
| Three paper planes | Three of them, one for each press. |
| Bowling ball | Rolls along the road, bounces off the sides and knocks over every kart in its way. |
| Cherry bomb | Thrown ahead. Every kart near the bang spins, you too if you are too close. |
| Firework rocket | Flies to the kart in the lead and explodes there. |
| Big freeze | Every kart ahead turns to ice: it spins, loses its item and is slow for some seconds. |
| Rain cloud | Rain on every kart ahead. |
| Magpie | Steals the item another kart is holding. |
| Umbrella | Blocks the next hit, except jam. |
| Air horn | Spins every kart around you and blows away whatever is coming at you. |

Use the held item with **LB**. Planes, the bowling ball and the cherry bomb go behind you with **DOWN + LB**.

**B** on the title opens the controls page.

## Files

- `src/game.c`: the race (tracks, driving, rivals, items, link).
- `src/ground.inc`: draws the land and road with textures made when a circuit loads.
- `src/sky.inc`, `src/scene.inc`: the sky all round, trees, landmarks, karts, dust, sparks.
- `src/hud.inc`: the race display, title, controls page and results.
- `src/battle.inc`: the battle: rules, how the rivals drive there, the cup, two players.
- `src/items.inc`: the items: chances by place, what each one does, how the rivals use them. `design/items/` draws their pictures.
- `src/sound.inc`: the mixer: single sounds, and steady ones (engine, tyres) that are put together from short pieces and never loop. `src/heard.inc`: what a race sounds like.
- `assets/make_clips.py`: cuts all sounds out of real recordings (all CC0, listed in `design/SOURCES.md`) into `src/clips.h`.
- `tools/gen_models.py`, `gen_art.py`, `gen_logo.py`, `gen_icon.py`: write everything in `assets/` and `icon.png`; run `./tools/mote bake games/motokart2` afterwards.
- `design/deliver.sh`: builds for the Thumby Color and the TrimUI zip.
