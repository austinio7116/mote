#!/usr/bin/env python3
"""The practice course, carved out of solid ground; writes src/course.h. # ground, = thin platform, H ladder, ^ spikes, D start, E way out, l lamp,
o coin, O great treasure, p pot, w walker, h the one that hangs, b bombs, r ropes"""
import os
W, H = 60, 30; m = [['#'] * W for _ in range(H)]
def carve(x0, y0, x1, y1, c='.'):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1): m[y][x] = c
def put(y, x, s): [m[y].__setitem__(x + i, c) for i, c in enumerate(s) if c != ' ']
# 1: steps, then a wall three high, which needs hands
carve(2, 5, 18, 10); put(10, 8, '##'); put(10, 10, '####'); put(9, 10, '####'); put(10, 3, 'D'); put(10, 6, 'l'); put(9, 8, 'oo'); put(8, 11, 'oo'); put(10, 15, 'p o')
# 2: along the top: a pit with spikes, and a ladder out of it
carve(19, 4, 30, 7); carve(23, 8, 26, 12); put(12, 23, '^^^'); [put(y, 26, 'H') for y in range(8, 13)]; put(5, 24, 'oo'); put(7, 20, 'l'); put(7, 28, 'w')
# 3: a shaft with thin platforms and a long ladder
carve(31, 3, 36, 19); [put(y, 31, 'H') for y in range(8, 20)]; put(10, 34, '==='); put(13, 32, '==='); put(16, 34, '==='); put(9, 35, 'o'); put(12, 33, 'o'); put(15, 35, 'o'); put(19, 35, 'l')
# 4: left of it: a crawl, a cave with something on the ceiling, and a wall that only a bomb opens
carve(24, 19, 30, 19); put(19, 26, 'o o'); carve(15, 15, 23, 19); put(19, 21, 'p'); put(15, 19, 'h'); put(19, 17, 'b'); carve(4, 14, 12, 19); put(19, 4, '##'); put(18, 4, '##'); put(17, 4, 'O'); put(19, 7, 'l'); put(19, 9, 'oo'); put(16, 8, '==='); put(15, 9, 'o')
# 5: right of it: a hall with walkers, a block to climb over, spikes
carve(37, 16, 56, 19); put(19, 39, 'w'); put(19, 41, 'p'); put(19, 44, '##'); put(18, 44, '##'); put(17, 44, 'oo'); put(19, 47, '^^'); put(16, 47, 'oo'); put(16, 42, 'h'); put(19, 50, 'w'); put(19, 52, 'r'); put(19, 55, 'l')
# 6: a tall room: nine up to the way out, so a rope
carve(50, 4, 56, 15); carve(42, 8, 49, 10); put(10, 43, 'E'); put(10, 46, 'l'); put(10, 48, 'o'); put(12, 54, '==='); put(11, 55, 'O'); put(7, 52, 'o'); put(8, 53, 'o')
# 7: under the hall, for bombs: a hidden room below
carve(40, 23, 53, 26); put(26, 41, 'l'); put(26, 46, 'O'); put(26, 49, 'p p'); put(26, 43, 'ooo'); [put(y, 53, 'H') for y in range(20, 27)]; put(25, 47, '##'); put(26, 47, '##'); put(26, 46, 'o'); put(24, 47, 'O')
R = [''.join(r) for r in m]; assert all(len(r) == W for r in R)
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'course.h'), 'w').write('/* made by design/course.py */\n#define CW %d\n#define CH %d\nstatic const char COURSE[CH][CW + 1] = {\n' % (W, H) + ''.join('    "%s",\n' % r for r in R) + '};\n'); print('\n'.join(R))
