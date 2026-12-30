# How Sepia's levels are made

Every level starts as one idea ("you are the wall that turns the barracuda"). `sketch` works on layouts until the level
cannot be finished with that idea's rule switched off, every creature matters and the room is small. `polish` then
simplifies the chosen one without changing its answers. The picks, names and teaching text are chosen by hand
(`names.txt`, `assemble.py`), and levels.txt can be edited by hand.

All of it uses `src/rules.c`, the same rules the game runs.

    gcc -O2 -DDESIGN -w -o /tmp/check design/check.c src/rules.c
    /tmp/check levels/levels.txt src/levels.h      # solves every level, proves its `need`s, writes the game's table

After changing levels.txt or rules.c run the check again: the ways home and the shortest pearl counts come from it.
On the host, `SEPIA_CHECK=1` replays every answer inside the game. Other hooks: `SEPIA_LEVEL=n`, `SEPIA_SHOW=1`,
`SEPIA_CARD=1`, `SEPIA_MAP=n`, `SEPIA_OPEN=1`, `SEPIA_END=1`, `SEPIA_HOME=1..3` the card after a level.

## The second chapter
Same board, but 45 cells or more of it are open water. `ideas2.txt` has one line per level: what is in it and which rules it must
not be possible to do without. `sketch2` works a layout out from that line, `polish2` tidies the ground, and
`assemble2.py` puts the chosen ones and their names (`names2.txt`) after the first thirty in levels.txt.

    gcc -O3 -march=native -DDESIGN -w -o /tmp/sketch2 design/sketch2.c src/rules.c -lm
    /tmp/sketch2 1 75 e=4 i=1 g=.wc need=ink w=2 lo=14 hi=26 F=40 > h1.txt

## The third chapter
Sixty levels, 61 to 120, easy to hard; open once all thirty pearls of the first chapter are found. `ideas3.txt` -> `sketch2` (many seeds, and `INIT=` to carry on from a good try;
build it with `-DQUICK`, which `same.c` proves gives the same answers) -> `rank.py`, `sheet.py` to compare -> `polish2` -> `names3.txt`, `assemble3.py`. `guide3.py` writes its part of the guide.
`M=` in ideas3.txt is the most thinking moves a level may take, `d=` the fewest.

`hard levels/levels.txt` counts the thinking in every level. Swimming is free; a new coat, a creature turned, a push, a patch
dyed, a sac burst and a wait each count as one (one long push counts once). `d=` in ideas2.txt asks sketch2 for at least so many.

`design/guide2.py` writes the second chapter's part of docs/sepia-guide.html.

## Sounds
`src/sounds.inc` says which `.sfx` recipes make up each sound, how loud and when. `design/sound_check.c` plays every one through the engine's mixer and prints its length, level and clipping.

## Pictures
Everything you see is drawn by the scripts in `design/look`, as little solid models lit from the top left and turned into pixels:
`creat.py` the creatures, `scene.py` the grounds and the light through the water, `things.py` boulders, flowers, growths and the
title, `opts.py` the eel, the pearl, the home and the coral (it keeps the versions that were not chosen), `dive.py` the dive into
the hole. `bash design/look/make.sh` draws them all and `pack.py` writes `src/look.h`. `design/first-look` has the pictures of 0.1 and 0.2.

Rules the author set: everything is seen from straight above; the home is a hole you can enter from any side, and the dive ends
in the middle of it; nothing glows like fire; the cuttlefish keeps one steady look, hidden or not (`GLASS_IN`, `GLASS_RIM`);
its eyes are a black ring round fire; where an eel looks is shown without colouring the ground (`SEPIA_BEAM=1..4` on a PC shows the four ways tried);
the pearl lies loose, with the ground showing round it; the coral is many kinds growing together and the stone is warm grey crags, so that fish show on both (`floors.py`, `rocks.py`);
things are animated with drawn frames, never faded or shrunk; the small fish are muted and stay over rock.
