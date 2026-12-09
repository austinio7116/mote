# Grand Thumb Auto VI

An open-world crime game for the Thumby Color, built with the Mote engine: a 3D
spoof set in the Thumb Keys, a pastel state of Art Deco beach hotels, neon nights,
swamps and island chains joined by long bridges. You play as Dex and Roxy, a couple
on the wrong side of the law. Everyone in it is original.

The full player's guide is `docs/grandthumbauto6-guide.html`; the story and its
cast are in `STORY.md`.

## Controls

| Button | On foot | Driving | Flying | Tank |
|---|---|---|---|---|
| Up / Down | walk | camera angle | climb / dive | Down: brake, reverse |
| Left / Right | turn | steer | bank (steer on the ground) | steer |
| RB | hold to run | accelerate | throttle up | drive |
| LB | shoot / punch | brake; from a stop, reverse | throttle down; brake on the ground | fire |
| A | get in | get out | get out (stopped) | get out |
| B tap | next weapon | – | – | – |
| B hold | the phone | the phone | the phone | the phone |

## What's in it

- **Two leads**: switch on the phone; the other one lives their own life, texts,
  rides with you and fights beside you. A Vibe meter for how you're getting on.
- **Vehicles**: eleven kinds of car, a jet ski, Skipper light planes at Thumb
  International (fly over the whole map) and the army's tank hidden in the swamp.
- **Combat**: fists, pistol, SMG, shotgun; health and armour; police who get out and
  shoot from two stars, SWAT at four, the army at five. WASTED and BUSTED.
- **The story**: seven missions (`src/missions.c`), each ending on the front page of
  The Thumb Times, then the state stays open.
- **Free roam**: Lenny's heists (one goes in, one drives), five dates (crazy golf,
  a jet ski race, the pier at sunset, a night club, a seafood shack), ThumbTok,
  cash, weapon and health pickups.
- Saves to the device (story, cash, weapons, the Vibe, where you are).

## Source

| File | What |
|---|---|
| `src/game.c` | the loop, controls, camera, police, health, HUD, saving |
| `src/world.c` | the map, ground, roads, buildings, palms, sky, the view from the air |
| `src/vehicle.c` | cars, traffic, police AI, flight, the tank |
| `src/peds.c` | people, the crowd, armed roles (police, SWAT, army, the story's cast) |
| `src/couple.c` | the partner, the Vibe, dates, Lenny's jobs |
| `src/weapons.c` | guns, pickups, explosions, effects |
| `src/missions.c` | the story |
| `src/phone.c`, `src/minigolf.c` | the phone; Putt Putt Paradise |

## Assets

Everything is editable source in `assets/`:

- `gen_world.py`: the map (`world.png`).
- `gen_cars.py`: the cars, plane and tank.
- `gen_props.py` and `gen_deco.py`: the buildings and props.
- `gen_people.py`: the heroes and the crowd sheets.
- `gen_palmsprite.py` and `gen_treesprite.py`: the palm and tree sprites.
- `gen_fx.py`: the effects and pickups.
- `gen_logo.py`: the logo and icon.
- The sounds are `.sfx` recipes.

`mote bake games/grandthumbauto6` turns them into `src/*.h`.

## Host test hooks (emulator only)

- **Where you start:** `GT6_X`/`GT6_Z` (start tile), `GT6_FOOT=1` (on foot there, partner beside you), `GT6_TOD` (time of day 0..1), `GT6_OPENING=1` (the new-game opening).
- **Game state:** `GT6_NOSAVE=1`, `GT6_STORY=<n>` (mission), `GT6_VIBE`, `GT6_WANTED`, `GT6_GUNS=<weapon>`, `GT6_PLANE=1` (on the runway) or `2` (in the tank), `GT6_MODEL`.
- **Shortcuts:** `GT6_JOBHERE`, `GT6_GOLF`, `GT6_JETSKI`, `GT6_APART`.
- **Driving and camera:** `GT6_AUTODRIVE=1`, `GT6_CAMBACK`/`GT6_CAMUP`, `GT6_FLY="x z dx dz h"`.
- **Debug logs:** `GT6_DBG`, `GT6_CDBG` (combat), `GT6_MDBG` (missions), `GT6_FLYDBG`, `GT6_GUNDBG`, `GT6_TRIDBG`.
