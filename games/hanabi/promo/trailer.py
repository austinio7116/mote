#!/usr/bin/env python3
"""The short Hanabi film: the brightest moments, full frame, opening and closing on the Thumby Color.
First record the clips:  python3 tools/mote_demo.py games/hanabi games/hanabi/promo/demo.json -o OUT --work RAW
then:                    python3 games/hanabi/promo/trailer.py RAW film.mp4 [megabytes]"""
import os, subprocess, sys
import numpy as np
from PIL import Image
RAW, OUT = sys.argv[1:3]; MB = float(sys.argv[3]) if len(sys.argv) > 3 else 10.5; HERE = os.path.dirname(os.path.abspath(__file__)); N = 1024; FPS = 1000 / 33; RATE = 22050; SPF = .033 * RATE; X = 4
CUT = [('start', 0, 92), ('start', 216, 280), ('dragon', 50, 222), ('crow', 4, 44), ('pick', 14, 64), ('fox', 22, 74), ('fox', 88, 130), ('ahead', 30, 92), ('heron', 84, 134), ('wheel', 66, 104), ('shop', 22, 66), ('moths', 8, 72), ('chest', 30, 84), ('serpent', 50, 92), ('serpent', 126, 162), ('general', 66, 112), ('drums', 8, 62), ('mountain', 8, 52), ('moon', 58, 82), ('moon', 126, 160), ('moon', 262, 560)]
dev = Image.open(HERE + '/../../../studio/assets/thumby_color.png').convert('RGBA'); sx, sy, ss = 252.8 / 718 * dev.width, 79.9 / 718 * dev.width, 222.2 / 718 * dev.width; pad = 700; bg = Image.new('RGBA', (dev.width + 2 * pad, dev.height + 2 * pad), (10, 9, 24, 255)); bg.paste(dev, (pad, pad), dev); bg = bg.convert('RGB'); sx += pad; sy += pad
pic = lambda n, i: Image.open(f'{RAW}/{n}/{i:05d}.ppm').convert('RGB')
def framed(im, z):                                                            # z: 0 the whole device, 1 only its screen
    z = z * z * (3 - 2 * z); w0 = dev.width * 1.06; w = w0 * (ss / w0) ** z; cx0, cy0 = pad + dev.width / 2, pad + dev.height / 2; q = (w0 - w) / (w0 - ss); cx, cy = cx0 + (sx + ss / 2 - cx0) * q, cy0 + (sy + ss / 2 - cy0) * q
    if z > .999: return im.resize((N, N), 0)
    o = bg.transform((N, N), Image.AFFINE, (w / N, 0, cx - w / 2, 0, w / N, cy - w / 2), Image.BICUBIC); k = N / w; s = int(round(ss * k)); o.paste(im.resize((s, s), Image.NEAREST if s > 700 else Image.BOX if s < 128 else Image.LANCZOS), (int(round((sx - cx) * k + N / 2)), int(round((sy - cy) * k + N / 2)))); return o
total = sum(b - a for _, a, b in CUT); snd = np.zeros(int((total + 40) * SPF)); frames = []; at = 0
for j, (n, a, b) in enumerate(CUT):
    au = np.fromfile(f'{RAW}/{n}/audio.raw', '<i2').astype(float); same = j + 1 < len(CUT) and CUT[j + 1][0] == n and CUT[j + 1][1] == b; tail = 0 if j + 1 == len(CUT) else 14; q = au[int(a * SPF):int((b + tail) * SPF)].copy(); f = int(.02 * RATE); q[:f] *= np.linspace(0, 1, f); m = int((tail or 45) * SPF); m = min(m, len(q)); q[-m:] *= np.linspace(1, 0, m) ** 1.5; p = int(at * SPF); snd[p:p + len(q)] += q[:len(snd) - p]
    for i in range(a, b): frames.append((j, n, i))
    at += b - a
snd = snd[:int(total * SPF)]; snd *= 30000 / max(1, np.abs(snd).max()); wav = OUT + '.raw'; snd.astype('<i2').tofile(wav)
secs = total / FPS; vb = int(MB * 8e6 / secs - 128000); args = ['ffmpeg', '-y', '-v', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{N}x{N}', '-r', '1000/33', '-i', '-']; vid = ['-c:v', 'libx264', '-preset', 'slow', '-b:v', str(vb), '-pix_fmt', 'yuv420p', '-passlogfile', OUT + '.log']
from concurrent.futures import ThreadPoolExecutor
start = {}; [start.setdefault(j, k) for k, (j, _, _) in enumerate(frames)]
def make(k):
    j, n, i = frames[k]; im = pic(n, i); d = k - start[j]
    if j and d < X: pj, pn, pi = frames[start[j] - 1]; q = min(pi + 1 + d, len(os.listdir(f'{RAW}/{pn}')) - 2); im = Image.blend(pic(pn, q), im, (d + 1) / (X + 1))      # the last picture melts into this one
    z = min(1, max(0, (k - 34) / 44)); z = min(z, max(0, (total - 74 - k) / 50)) if k > total - 140 else z; o = framed(im, z); f = min(1, (k + 1) / 10, (total - k) / 14); return (o if f >= 1 else Image.blend(Image.new('RGB', (N, N)), o, f)).tobytes()
tmp = OUT + '.y4m.mkv'
with ThreadPoolExecutor(12) as ex:
    p = subprocess.Popen(args + ['-c:v', 'libx264rgb', '-qp', '0', '-preset', 'ultrafast', tmp], stdin=subprocess.PIPE)
    for a in range(0, total, 96): [p.stdin.write(q) for q in ex.map(make, range(a, min(total, a + 96)))]
    p.stdin.close(); p.wait()
subprocess.run(['ffmpeg', '-y', '-v', 'error', '-i', tmp] + vid + ['-pass', '1', '-an', '-f', 'null', '-'], check=True); subprocess.run(['ffmpeg', '-y', '-v', 'error', '-i', tmp, '-f', 's16le', '-ar', str(RATE), '-ac', '1', '-i', wav] + vid + ['-pass', '2', '-c:a', 'aac', '-b:a', '128k', '-ar', '44100', '-shortest', '-movflags', '+faststart', OUT], check=True)
for f in (tmp, wav, OUT + '.log-0.log', OUT + '.log-0.log.mbtree'): os.path.exists(f) and os.remove(f)
print(OUT, '%.1f s, %.2f MB' % (secs, os.path.getsize(OUT) / 1e6))
