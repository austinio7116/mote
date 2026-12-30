"""Pictures are written plain into the header first; tight() then packs the whole header with design/pack (see src/unpack.inc)."""
import os, re, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../pack'); from squeeze import squeeze
def pack(b): return bytes(b)
def _sizes(s):
    z = {m[1]: (int(m[4]), int(m[5])) for m in re.finditer(r'\{(\w+),(\d+),(\d+),(\d+),(\d+)[,}]', s)}; z.update({m[1]: (int(m[4]), int(m[5])) for m in re.finditer(r'\{\{(\w+),0,0\},(\d+),(\d+),(\d+),(\d+)\}', s)})
    for m in re.finditer(r'enum \{ (\w+)_w = (\d+), \w+_h = (\d+), \w+_n = (\d+)', s): z.update({'%s_%d' % (m[1], k): (int(m[2]), int(m[3])) for k in range(int(m[4]))})
    return z
def tight(path, what):
    z = _sizes(open(path).read())
    if what == 'gun_hf': squeeze(path, [(r'g%d_\d+' % k, 'go%d' % k) for k in range(9)] + [(r'fl_\w+', 'gof'), (r'sm_\w+', 'gos')], lambda n: z[n][1] if n[:3] == 'fl_' else z[n][0]); return      # the guns lie row by row, all others column by column
    c, n = ('b', 4) if what == 'boss_hf' else ('e', 4); squeeze(path, [(r'%s%d_\d+_0' % (c, k), '%so%da' % (c, k)) for k in range(n)] + [(r'%s%d_\d+_[1-4]' % (c, k), '%so%db' % (c, k)) for k in range(n)] + ([(r'b4_.*', 'bo4a')] if c == 'b' else []), lambda q: z[q][1], [('%sp%d' % (c, k), r'%s%d_\w+' % (c, k), 1) for k in range(n + (c == 'b'))])
