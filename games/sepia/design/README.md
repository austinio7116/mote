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
`SEPIA_CARD=1`, `SEPIA_MAP=n`, `SEPIA_OPEN=1`, `SEPIA_END=1`.

## The second chapter
Same board, but 45 cells or more of it are open water. `ideas2.txt` has one line per level: what is in it and which rules it must
not be possible to do without. `sketch2` works a layout out from that line, `polish2` tidies the ground, and
`assemble2.py` puts the chosen ones and their names (`names2.txt`) after the first thirty in levels.txt.

    gcc -O3 -march=native -DDESIGN -w -o /tmp/sketch2 design/sketch2.c src/rules.c -lm
    /tmp/sketch2 1 75 e=4 i=1 g=.wc need=ink w=2 lo=14 hi=26 F=40 > h1.txt

`hard levels/levels.txt` counts the thinking in every level. Swimming is free; a new coat, a creature turned, a push, a patch
dyed, a sac burst and a wait each count as one (one long push counts once). `d=` in ideas2.txt asks sketch2 for at least so many.

`design/guide2.py` writes the second chapter's part of docs/sepia-guide.html.

## Sounds
`src/sounds.inc` says which `.sfx` recipes make up each sound, how loud and when. `design/sound_check.c` plays every one through the engine's mixer and prints its length, level and clipping.
