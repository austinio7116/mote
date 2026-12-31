#!/usr/bin/env python3
"""fknew.py FOLDER "NAME"    starts a new fighting game: copies the example and the kit into FOLDER, ready to build.

  python3 games/fighter2d/src/kit/fknew.py games/mygame "My Game"
  tools/mote build games/mygame"""
import sys, os, shutil, re
def main():
    if len(sys.argv) != 3: sys.exit(__doc__)
    to, name = sys.argv[1:]; kit = os.path.dirname(os.path.abspath(__file__)); example = os.path.join(kit, '..', '..', 'example')
    if not os.path.isdir(example): sys.exit('the example is missing: start fknew.py from games/fighter2d, not from a copy of the kit')
    if os.path.exists(to): sys.exit('there is already something at %s' % to)
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9 ]{0,23}', name): sys.exit('the name needs 1 to 24 letters, digits and spaces')
    shutil.copytree(example, to, ignore=shutil.ignore_patterns('build', '__pycache__')); shutil.copytree(kit, os.path.join(to, 'src', 'kit'), ignore=shutil.ignore_patterns('__pycache__', 'fknew.py'))
    p = os.path.join(to, 'src', 'game.c'); s = open(p, encoding='utf-8').read()
    for a, b in (('"../../src/kit/hitframe.h"', '"kit/hitframe.h"'), ('MOTE_GAME_META("Wooden Duel", "austinio7116")', 'MOTE_GAME_META("%s", "you")' % name), ('Wooden Duel: the smallest', '%s, from the smallest' % name)):
        if a not in s: sys.exit('the example has changed: "%s" is not in it' % a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8').write(s)
    print('%s is ready. Your fighters are in %s/fighters. After changing them:\n  python3 %s/src/kit/fkmake.py %s/fighters %s/src/gen --show' % (name, to, to, to, to))
main()
