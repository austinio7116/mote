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

## Sounds
`src/sounds.inc` says which `.sfx` recipes make up each sound, how loud and when. `design/sound_check.c` plays every one through the engine's mixer and prints its length, level and clipping.
