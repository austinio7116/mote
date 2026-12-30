# TerraMote 2 — a sandbox world for the Thumby Color (Mote engine)

Side-view sandbox: dig, build, craft, fight. One seeded persistent world per save.

## Architecture

- **Tiles are 8×8 px** → 16×16 tiles visible on the 128×128 screen.
- **World**: 448 cols × 248 rows, two byte-planes in the ARENA (~217 KB):
  - `fg[]` — foreground tile id (0 = air, 1..N drawn by the ENGINE autotiler
    via `scene2d_set_autotiles`, one baked `.tileset` ruleset per tile id).
  - `bg[]` — packed: low nibble = wall id, high nibble = liquid (bits 4-6 level
    0-7, bit 7 = lava).
- **Render pipeline**:
  1. Background callback, both cores: `sky.c`, then `land.c` (ground, walls,
     trunks, planks, bricks, roofs) by world position.
  2. Engine 2D scene: furniture tiles, flames, trees, creatures, player.
  3. `overlay()`: liquids, then the light pass (red, green, blue and sun light per
     tile, smoothed per pixel; a pixel with GLOW_BIT shines by itself), then HUD
     and menus.
- **Character builder**: the player body sheet is baked palette-indexed
  (≤16 colours). At runtime the palette is copied to RAM and the reserved
  skin/shirt/pants/hair slots are rewritten → recolouring with zero
  compositing. Hair styles are separate cells overlaid on the head with a
  per-frame offset table. Enemy colour variants (slimes) use the same trick.
- **Persistence** (`kv_*`): world planes RLE-compressed in row-band chunks
  (`w0..`), player blob (`plr`): appearance, inventory, HP, spawn, world seed,
  time, boss-killed flags.

## Controls

The new controls are described in README.md (Digging and building) and at the top of src/control.inc. What follows is
CONTROLS: OLD.

- LEFT/RIGHT walk + face; A jump; B use held item (mine / place / swing / fire /
  eat / grapple).
- Aim (a crosshair): UP/DOWN rotate a
  continuous aim angle — a tiny crosshair on a sight line, from straight up
  through level to straight down. The angle PERSISTS. You can walk and aim at the
  same time (walk = LEFT/RIGHT, aim = UP/DOWN). Mining/placing target the tile
  the crosshair sits on (a short ray: tools lock to the first solid; blocks land
  on the last empty cell before it), and the bow + grapple both fire along it.
- LB cycle hotbar; RB inventory/crafting (station recipes appear when one is
  in range); MENU pause (save & exit). No music by design — SFX only.
- Grappling hook (default item, Wormote-style ninja rope): select it, press B to
  fire the hook along the crosshair. Once it bites a block it auto-reels you
  toward the anchor (UP climbs faster, DOWN pays out line, LEFT/RIGHT swing).
  B again or A detaches (A with a hop). Craftable at an anvil (3 iron bars +
  3 gel) if lost.

## Tech tree

wood → workbench → wooden tools/sword/bow → torches (gel) → furnace (stone)
→ copper/iron/gold bars → anvil (iron) → metal picks/swords/armor
→ 6 lenses @ demon altar + 5 jelly → Black Candle → **Gaunt Howler** (night, above ground)
→ violet bars + souls → Bone Horn → **Bone Herald** (night, above ground) → stone, cursed chunks, souls → Cracked Idol → **Rift Grasper** (caves)
→ ember bars, souls, stingers → Bone Crown → **Cinder Viper** (underworld)
→ violet bars → Violet Blade + Violet Pick → mine ember rock/obsidian
in the underworld → ember armor / Magma Sword / Ember Bow.

Pick tiers gate tiles: wood < stone(any) — copper needed for gold ore,
gold pick for violet ore/dusk rock, the violet pick for ember rock+obsidian.

## World layout (rows)

sky 0..~55 · surface w/ biomes (snow | forest | desert | corruption) ~55-75 ·
dirt 75-100 · stone 100-205 (caves, ores, underground mushrooms, chests) ·
underworld 208-248 (ash, lava pools, ember rock).

## Enemies

green/blue slime (day), zombie + demon eye (night), bat + skeleton (caverns),
lava slime (hell), Gaunt Howler (summoned, 2 forms, src/boss.c). Contact damage,
knockback, i-frames, drops (gel, lenses, coins, hearts).

## Building pieces, bed, title (2.4.0)
- Pieces are tiles 39-99 and items 175-193 (`pieces.inc`, `pieces_*.h`). `piece_now()` gives the form of a piece: with the
  cursor the turned one, without it after the explorer's facing. `piece_cells()` lists the cells of a large piece.
- Bed: `bed_use`, `bed_tick` in player.c. `Player.at_bed` says that the place of return is a bed. Network protocol 4.
- Roof tiles above the natural ground get full sky light when drawn, however thick the roof is.
- Title: one byte a pixel, colours in a table; windows, word, fire and eyes have their own entries and move by them.

## Creatures and demons (2.5.0)
- The ordinary creatures are drawn in `design/hand/nasty.py` (all face right), written by `design/make_beasts.py`. Hit areas and strength are those of 2.4.0; walkers stand on `foot` in `k_edef`.
- Demons: `src/boss.c`. The host thinks (`howler_ai`), the picture number (`pose`, 0-15) goes to the friend in the upper four bits of the enemy flags, and a change of pose starts the wave or the chain on both machines (`boss_show`). Each machine decides whether its own player is hit. `NET_PROTO` is 5.
- `design/make_demons.py` writes `howler`, `hand`, `demon_fx`, `demon_items` from `design/hand/howler.py`; run it before `clear_marks.py`.
- Look of the demons (chosen by the user, 2.5.1): solid shaded masses from `design/hand/flesh.py`, six tones, light from the upper left, curved tapered horns, claws and teeth, no line round anything. The Howler's pictures are approved: do not change them.
- The chain is not thrown at somebody nearer than 40 pixels; the claws come instead.
- Gaunt Howler: 1500 health; two claw blows, then a leap (waves of fire along the ground) or the howl (running hands); below 45% it is torn open and springs back to throw a hooked chain. Bent down after a blow it does not hurt by touch. It sinks and comes up near the player when it cannot get there, and at dawn it leaves.
- Black Candle = the item that was the eye lure (same number, old saves keep it). The Hooked Chain (item 194) is a hook that reaches 19 tiles instead of 13.
- `g_boss_down` is a bit mask: bit 0 the Howler, 1 the Herald, 2 the Grasper, 3 the Viper. `boss_kind(i)` / `boss_index(kind)` translate.
- 2.6.0, the three that do not walk (`src/herald.inc`, `grasper.inc`, `viper.inc`, included by boss.c). Poses: 0-2 move, 3 warning, 4 strike, 5 and 6 their own, +7 second form, 14 second form only, 15 death. What is thrown (`HZ_*`) starts on both machines from the pose; places that both must share lie on a grid (falling bones 32 px, the Viper's wave 8 px).
- Bone Herald: 1150 health, only under open sky (roof or rock stops the dive). Head back, dive at the place where you stood, sticks in the ground = the time to strike. Scream: violet rings show where bones fall. Second form: dives twice, spits burning skulls. Leaves by day. Leaves a Bone Cloak (hold A in the air: glide).
- Rift Grasper: 2300 health, hangs out of a rift beside you; cannot be hit while the rift opens or closes. Arms back, then a grab (step away, strike while they are stretched); arms out of the ground after a light. Second form: three arms at once, more lumps. Leaves after 7 s above ground. Leaves a Rift Pick (reach 8 tiles).
- Cinder Viper: 2300 health, underworld. Blade back, then a low sweep that sends a burning crescent along the ground (jump), then it hangs open. Coiled, it flies in a wave: embers show where it comes down. Second form: fires stay there, spits fire and serpents. Leaves after 7 s above the underworld. Leaves a Serpent Sickle (throws crescents).
- Rewards: rock between the dead demon and the nearest player = everything falls beside that player (2.6.1).
- Pictures: `design/hand/herald.py`, `grasper.py`, `viper.py`, `demon_things.py` (calling items, rewards, falling bones, rings). The rewards' large and hand pictures are sheet e of make_weapons.py (cells 103, 104).
