# Testing Hanabi's rules

`sim.c` plays whole runs of ten duels with the game's real rules (`src/rules.c`), thousands of times.

    gcc -DDESIGN -O3 -march=native -fopenmp -w -o /tmp/sim games/hanabi/design/sim.c games/hanabi/src/rules.c -lm
    /tmp/sim 1000                      # runs per line; then lanterns and the four g_tune numbers, if you want to try others
    OFF=1 /tmp/sim 400                 # without smoke (4 links, 8 blocking); NORACK=1: without the rack

"Close calls" are rounds with at least two plays of nearly equal worth that differ by 3 or more lanterns, or 4 or more light.
Matching colours used to double a shell's blocking. It was cut: it added no close calls (47% without it, 48% with it).
On the desk, `HANABI_AUTO=<seed>` lets a simple player run the real game.

## The art
`assets/spirits.py` paints the eight spirits, `assets/cards.py` the 40 cards in both sizes, `assets/things.py` the charms, map signs, meetings, orbs, workshop, map and icon, `assets/gen_art.py` the four places and the logo. `design/art_card.py out.png` puts all of it on one labelled sheet. They paint into `assets/*.png`; `mote bake` turns them into headers. The PNGs can also be edited by hand; running the script again overwrites them.
Desk-only switches: `HANABI_AUTO=<seed>`, `HANABI_STOP=<state>` (5 show, 6 pick, 7 leave, 99 placed but not lit), `HANABI_FIGHT=1..10`, `HANABI_KIND=0..4`, `HANABI_DECK=2,9,18`, `HANABI_ROAD=1`, `HANABI_WON=<duels won>`. Film: `tools/mote_demo.py games/hanabi games/hanabi/promo/demo.json -o <dir>`.

## 0.2.0: the river branches
`src/rules.c` also makes the river (`river_make`: 14 rows, 4 lanes; spirits, great spirits, market boats, meetings, banks to rest on, a sunken chest half way, the sea). 40 cards (12 of them lasting), polishing, 16 charms, 7 spirits and the Moon Eater, 10 meetings. The simulator walks the river too (meetings are simplified there); compile with `-DHSCALE=n` to try other spirit health.
More desk-only switches: `HANABI_SHOW=11 HANABI_MEET=0..9` (meeting), `12` market, `13` rest, `14` charm found, `7` polish; `HANABI_GREAT=1`, `HANABI_CHARMS=<bits>`, `HANABI_COINS=<n>`; add 64 to a card number in `HANABI_DECK` for a polished one. (State numbers: 5 show, 6 pick, 7 choose a card.)

## Sounds
`src/sounds.inc` says which `.sfx` recipes make up each sound, how loud and when. `design/sound_check.c` plays every one through the game's sound generator (`src/synth.inc`: the same recipes as the engine's `audio_play_sfx` for a third of the work or less; the speed is counted with `games/caldera/design/cost`) and prints its length, level and clipping.

## Bonuses in the fire (0.5.0)
`show_run` also tells the drawing how much each shell gained (`gain`), from which beats (`from`) and how long it hangs (`until`); nothing in the rules depends on them (3 million random shows came out the same as in 0.4.2). In game.c `boost_send` lights the shells a bonus comes from again and draws their sparks into the new one, `boost` adds thinned bursts of their kind around it, and `flare` keeps a hanging shell bright on each of its beats.
`HANABI_FIGHT=4 HANABI_SKY=9,-1,18,-1,21,-1,81,-1` puts those shells on the eight beats and lights them at once. `design/deliver.sh VERSION` builds for the Thumby Color and the TrimUI. The module has about 8 KB left.

## The film of the combos
`promo/combos.py rec` records 17 scenes (one combo each, all within the powder of a real round), `promo/combos.py cuts` writes the captions and cut points, and `games/fairway/promo/film.py` puts them on the Thumby Color. `HANABI_SKY` can lay cards one by one (`HANABI_PACE`), take shells from the rack (`17r28`) and play several rounds (`;`).
