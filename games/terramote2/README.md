# Demonstead (TerraMote 2)

A sandbox world for the Thumby Color (Mote engine). Dig, build, craft,
fight four demons. See `DESIGN.md` for the architecture.

## Run it — use Mote Studio (recommended)

```bash
./tools/mote studio
```

Open **TerraMote 2** from the game list and hit **Preview** — the game runs in
the Studio with live hot-reload: edit `src/game.c` or any asset tab and **Save**
to rebuild + relaunch instantly. The art lives in the Studio's tabs (Pixel Art
for the sprite PNGs, Tiles for the autotile rulesets, Audio for the .sfx
recipes), and Save auto-bakes the headers.

CLI alternatives (mainly for headless/scripted testing):

```bash
./tools/mote run games/terramote2          # host emulator (SDL)
./tools/mote push games/terramote2 --launch   # device over USB
```

Emulator keys: WASD/arrows = d-pad · `.` = A (jump) · `,` = B (use item) ·
Shift = LB (next slot; hold: large bar) · Space = RB (hold or press twice: building cursor) · Enter = MENU (items, craft, map, game).

**Digging and building** (CONTROLS: NEW). A Thumby Color presses one direction at a time, so nothing needs two:
- Hold B with LEFT or RIGHT: a tunnel two blocks high.
- Keep B held and slide the thumb to UP or DOWN: stairs that way. The explorer walks on by himself.
  Slide back: the tunnel goes on.
- B with UP or DOWN pressed first: straight up, or a shaft down. Letting go of B starts afresh.
- With a block in hand, hold B and walk over the edge of a gap, or slide from LEFT / RIGHT to DOWN: a level bridge.
  Slide to UP: a roof overhead.
- Hold RB: the building cursor, tile by tile, whatever is in hand. RB pressed twice keeps it on without holding,
  but only when the thing in hand can be placed; with a tool in hand two presses are two steps along the bar.
- With the cursor on, LB + LEFT / RIGHT turns a piece that can be turned (stairs, half blocks, arches, curtains, beds, roof pieces).
- Built stairs: walk into them to go up. At the top, sideways goes down again. To walk past the foot press DOWN, then
  slide to the side; to walk straight on across the head press UP, then slide to the side.
- Bed: B sets the place you come back to. At night B also lies down and the night runs by; any button gets up, and so does
  a blow or an enemy close by. With two players the night runs only while both are in bed. If the bed is gone, you come
  back at the start of the world.
- Bows, guns and staffs turn to the nearest enemy in sight, up to 50 degrees from the direction held.
- Hook: LEFT / RIGHT or UP finds a hold by itself. On the rope: UP climbs, DOWN lets out rope, LEFT / RIGHT swings
  while the rope keeps doing what UP or DOWN began.

CONTROLS: OLD on the GAME page plays as before: UP / DOWN turn the aim, and it stays where it is while walking.

## Testing hooks (host only)

```bash
TERRA_SKIP=1        # skip title + character creator, straight into a new world
TERRA_TIME=0.7      # day fraction (0.60+ = night)
TERRA_POS=100:210   # spawn at tile col:row
TERRA_GIVE="44:1,63:1"   # grant items ("id:count,..."; ids in src/terra.h)
TERRA_DBG=1         # per-second boss/enemy/hp log + save-band logging
```
Combine with the engine's scripted input for repros, e.g.:
```bash
TERRA_SKIP=1 MOTE_KEYS="right:80-200 b:220-400" MOTE_SHOT=/tmp/f.ppm \
  MOTE_SHOT_FRAME=420 ./tools/mote run games/terramote2
```

## Art

Every picture is made by a script in `design/`. Change the script, not the picture:

```bash
python3 design/make_land.py         # ground
python3 design/make_bits.py         # ore, bark
python3 design/make_creatures.py    # explorer, hair, creatures, trees, plants
python3 design/make_furniture.py    # furniture and flames
python3 design/make_weapons.py      # explorer, and all weapons: large and in the hand (grids in design/hand/); after make_creatures
python3 design/make_beasts.py       # slimes, zombies, skeletons, bat, beetle (design/hand/creatures.py); after make_creatures
python3 design/make_items.py        # item pictures for the bars and menus (weapons: design/hand/i1-i4)
python3 design/make_ui.py           # lettering and signs for the menus
python3 design/make_icon.py         # the launcher icon
python3 design/make_pieces.py       # building pieces: railings, stairs, arches, windows, curtains, beds, bookcases, roofs
python3 design/title/make_title.py  # the title picture (writes src/title_pic.h)
python3 design/clear_marks.py       # always last: which pixels shine in the dark
./tools/mote bake games/terramote2
```

Ground, cave walls, planks, bricks and roofs are drawn by `src/land.c`, the sky by
`src/sky.c`. The sounds are made in `src/audio.c`; the first game's are still there
(menu, last tab, SOUNDS).

## Known rough edges

- Untested on real hardware as of the branch point; balance assumes armor
  before fighting the Eye (naked melee = death).
- Music intentionally removed (SFX only).
