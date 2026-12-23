# Caldera
A pinball climb: five realms of four trials and a guardian, lava rising behind. Pearls, blessings, doors, markets and meetings between the rooms.

## Pictures (all painted by scripts, in many short lit strokes and no outlines: dab(), form(), bark() ...)
- `assets/tables.py` is the one source of every room: walls, things, what the room asks for. Nine rooms a realm, the last is the guardian's.
- `assets/rooms.py` paints the rock from it (`paintings/realm*.png`), writes the walls (`src/tables.h`) and packs the rock (`src/rooms.h`: only the runs of rock in each row). Pure red and pure green there only mark where lava runs and windows blink; `palette()` in draw.inc gives them their colour.
- `realms.py`: behind each realm, 128 x 320. It climbs slower than the room and NEVER moves from side to side (the author: it looks bad). `mountains.py`: title, story and ending pictures and the game's icon. `scenes.py`: the gates, the market, the altar. `people.py`: the eight you meet. `blessings.py`: the 36 cards. `pieces.py`: everything in the rooms. `cards.py`: icons, and runs blessings and people too. `bosses.py`: guardians. `gen_art.py` is the old script; only its title pictures, logo and icon are still used.
- The large pictures live in `paintings/`, outside `assets/`, so that `mote bake` leaves them alone. `assets/pack.py` squeezes them (deflate, no pixel changed) into `src/packed.h`; `inflate.inc` unpacks one when it is needed. After painting: run `pack.py`, then `mote bake games/caldera`.
- The game file must stay under 1,048,576 bytes (0.3.1: 866,748). Unpacked pictures use 73 KB of the 134 KB a game may have.

## Code
`design/make_guide.py` writes docs/caldera-guide.html and takes its pictures; run it after any change to words, rules or looks.
`game.c` the climb and what rooms ask for, `words.h` every blessing, curse, pearl and meeting, `play.inc` the pearl and the lava, `guard.inc` the guardians, `draw.inc`, `screens.inc`.
- Nine trials (`G_` in tables.h, `TRIAL` in words.h). `NEED` in `room_load` says how much each realm asks for.
- A miss drops you a room. When you come into a room the one below is dry for a while, so the first misses cost nothing but time. Every new room has one save, the ring round the pearl (`SHIELD`).
- The tide fills from hits straight off a flipper, loops and skill shots; DOWN spends it.
- A guardian shows what it is about to do, does it, and is tired after: then it takes more.

## Checking
- `CALDERA_AUTO=<seed> CALDERA_FAST=1 CALDERA_LAPSE=<misses>` plays whole climbs with a player that aims. 0.3.1 (the rules are the same in 0.3.2), 40 climbs each: missing 5% it wins 62% in 15 minutes, missing 12% it wins 48%. Measure again after ANY change to rooms or rules, and quote only that.
- `CALDERA_TIME=1` with `CALDERA_REALM` and `CALDERA_ROOM`: how long one room takes. `CALDERA_DROP=1`: where a pearl can come to rest. `CALDERA_THROW=1`: how a flip throws the pearl (Sea Glass and the desk player use those numbers).
- To look at something: `CALDERA_REALM=0..4 CALDERA_ROOM=0..8` (8: guardian), `CALDERA_HP`, `CALDERA_CURSE=1..6`, `CALDERA_CHARMS=<bits>`, `CALDERA_TIDE`, `CALDERA_SHARDS`, `CALDERA_SHOW=6 blessings, 7 doors, 8 market, 9 meeting` with `CALDERA_OFFER` / `CALDERA_MEET`, `CALDERA_LOG=1`.

## Sounds
`src/sounds.inc` says which `.sfx` recipes make up each sound, how loud and when. `design/sound_check.c` plays every one through the engine's mixer and prints its length, level and clipping.

**No black borders.** Nothing gets a dark outline: pieces, guardians, flippers and rock stand out by their light. Guardians are painted on a larger sheet and set whole into 60 x 46, so nothing is cut at an edge.

**Speed.** `design/cost/` runs the real Cortex-M33 code of any game on the desk and counts instructions a frame, by function, over a scene of its `promo/demo.json`. Copy the folder somewhere, `gcc -O2 -shared -fPIC cb.c -o cb.so`, `bash mk.sh hanabi <repo>/engine/audio/mote_audio.c 8` (eight sounds at once, as in ThumbyOne; `audio2.c 2` is the standalone system's two), then `python run.py hanabi.8.elf 0 150 0.0333 hanabi heron 8` (needs `pip install unicorn pyelftools numpy`). A film pilot's own thinking is counted too (Moth Garden). Look here first when the author says it is slow; desk drawing times say nothing. Up to 0.3.2 the engine's `audio_play_sfx` took 5.7 million a frame on the loop (eight sounds at once) against 0.6 for the drawing; `src/synth.inc` plays the same recipes for 0.75. `design/sound_check.c` compares the two sounds.

**Backgrounds are dark and soft** (`CALM` in realms.py): the author found them too noisy and bright.
