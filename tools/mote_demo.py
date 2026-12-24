#!/usr/bin/env python3
"""mote_demo: record a demo video (with sound) and promo stills of any Mote game, played on the
real Thumby Color photo.

It drives the host emulator headless: each clip is a deterministic run (fixed timestep, scripted
buttons and/or the game's own test hooks through environment variables), recorded frame by frame
with its sound (MOTE_REC writes NNNNN.ppm + audio.raw). The clips are cut together, the screen is
laid into the photo of the device, and ffmpeg writes an .mp4. Stills are taken from the same
recordings, at crisp pixel scale, bare and framed in the device.

    python3 tools/mote_demo.py games/nova games/nova/promo/demo.json -o ~/thumby-color/nova-promo

The spec (JSON):
    {
      "title": "nova_demo",                       # the video's file name (optional)
      "dt_ms": 33,                                # the fixed timestep (optional; 33 = ~30 fps)
      "clips": [
        { "name": "garden", "frames": 210,        # how many frames to record
          "env":  { "NOVA_PLANET": "0" },         # the game's own hooks (optional)
          "keys": "up:15-400 a:50-51",            # MOTE_KEYS scripted buttons (optional)
          "from": 0, "to": 210 }                  # the part to use in the video (optional)
      ],
      "cut": [ ["garden", 0, 210], ["boss", 60, 330] ],   # optional: an explicit edit, clips may repeat
      "stills": [ { "name": "garden_1", "clip": "garden", "frame": 60, "device": false } ]
    }

Needs: build_host/mote_host (cmake --build build_host), ffmpeg, Pillow. Run from the repo root.
"""
import argparse, glob, json, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEVICE = os.path.join(ROOT, 'studio', 'assets', 'thumby_color.png')
# the LCD's square in the device photo, as fractions of the photo's width (studio/main.c's
# calibration: x 252.8, y 79.9, side 222.2 on a 718 px wide image)
SCR_X, SCR_Y, SCR_S = 252.8 / 718.0, 79.9 / 718.0, 222.2 / 718.0
RATE = 22050                                              # MOTE_AUDIO_RATE
BG = (24, 20, 36)


def find_so(game_dir):
    so = glob.glob(os.path.join(game_dir, 'build', '*.so'))
    if not so:
        sys.exit('no host module in %s/build: run ./tools/mote build %s first' % (game_dir, game_dir))
    return so[0]


def record(so, clip, work, dt_ms):
    d = os.path.join(work, clip['name'])
    os.makedirs(d, exist_ok=True)
    env = dict(os.environ)
    env.update({'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy', 'MOTE_AUTORUN': '1',
                'MOTE_DT_MS': str(dt_ms), 'MOTE_REC': d, 'MOTE_REC_N': str(clip['frames'])})
    env.update({k: str(v) for k, v in clip.get('env', {}).items()})
    if clip.get('keys'):
        env['MOTE_KEYS'] = clip['keys']
    clean = tempfile.mkdtemp(prefix='mote_demo_save_')       # an empty folder, so no clip finds another's save (or yours)
    subprocess.run([os.path.join(ROOT, 'build_host', 'mote_host'), os.path.abspath(so)], env=env, cwd=clean,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    n = len(glob.glob(os.path.join(d, '*.ppm')))
    if n < clip['frames']:
        sys.exit('clip %s: only %d of %d frames recorded' % (clip['name'], n, clip['frames']))
    return d


def device_canvas(width):
    """the device photo on a plain ground, `width` px wide; and where its screen is"""
    dev = Image.open(DEVICE).convert('RGBA')
    dw = int(width * 0.9) & ~1
    dh = int(dev.height * dw / dev.width) & ~1
    h = (int(dh / 0.92) + 1) & ~1
    d = dev.resize((dw, dh), Image.LANCZOS)
    bg = Image.new('RGBA', (width, h), BG + (255,))
    ox, oy = (width - dw) // 2, (h - dh) // 2
    bg.paste(d, (ox, oy), d)
    s = int(round(SCR_S * dw)) & ~1
    return bg.convert('RGB'), ox + int(round(SCR_X * dw)), oy + int(round(SCR_Y * dw)), s


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('game_dir'); ap.add_argument('spec')
    ap.add_argument('-o', '--out', required=True, help='output folder')
    ap.add_argument('--width', type=int, default=1600, help='video width in pixels')
    ap.add_argument('--work', help='keep the raw recordings here (default: a temp folder)')
    ap.add_argument('--still-size', type=int, default=768)
    a = ap.parse_args()
    spec = json.load(open(a.spec))
    dt_ms = float(spec.get('dt_ms', 33))
    out = os.path.expanduser(a.out)
    os.makedirs(os.path.join(out, 'stills'), exist_ok=True)
    work = a.work or tempfile.mkdtemp(prefix='mote_demo_')
    os.makedirs(work, exist_ok=True)
    so = find_so(a.game_dir)

    clips = {c['name']: c for c in spec['clips']}
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        dirs = dict(zip(clips, ex.map(lambda c: record(so, c, work, dt_ms), clips.values())))
    print('recorded %d clips into %s' % (len(clips), work))

    # ---- the edit: frames and their sound, in step
    cut = spec.get('cut') or [[c['name'], c.get('from', 0), c.get('to', c['frames'])] for c in spec['clips']]
    spf = dt_ms * 1e-3 * RATE                                # samples a frame
    lst = os.path.join(work, 'list.txt'); raw = os.path.join(work, 'cut.raw')
    total = 0
    with open(lst, 'w') as f, open(raw, 'wb') as au:
        for name, fr0, fr1 in cut:
            d = dirs[name]
            for i in range(fr0, fr1):
                f.write("file '%s/%05d.ppm'\nduration %.6f\n" % (d, i, dt_ms * 1e-3))
            src = open(os.path.join(d, 'audio.raw'), 'rb').read()
            s0, s1 = int(fr0 * spf) * 2, int(fr1 * spf) * 2
            seg = src[s0:s1]
            au.write(seg + b'\0' * max(0, (s1 - s0) - len(seg)))
            total += fr1 - fr0
    canvas, sx, sy, ss = device_canvas(a.width)
    bgp = os.path.join(work, 'device_bg.png'); canvas.save(bgp)
    mp4 = os.path.join(out, spec.get('title', os.path.basename(os.path.normpath(a.game_dir)) + '_demo') + '.mp4')
    fps = '%d/%d' % (1000, int(dt_ms)) if dt_ms == int(dt_ms) else str(1000.0 / dt_ms)
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error',
                    '-f', 'concat', '-safe', '0', '-i', lst,
                    '-f', 's16le', '-ar', str(RATE), '-ac', '1', '-i', raw,
                    '-i', bgp,
                    '-filter_complex', '[0:v]scale=%d:%d:flags=neighbor,setsar=1[s];[2:v][s]overlay=%d:%d[v]' % (ss, ss, sx, sy),
                    '-map', '[v]', '-map', '1:a', '-r', fps, '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '17',
                    '-c:a', 'aac', '-b:a', '160k', '-shortest', '-movflags', '+faststart', mp4], check=True)
    print('video: %s (%.1f s)' % (mp4, total * dt_ms * 1e-3))

    # ---- stills
    dev = Image.open(DEVICE).convert('RGBA')
    for st in spec.get('stills', []):
        im = Image.open(os.path.join(dirs[st['clip']], '%05d.ppm' % st['frame']))
        p = os.path.join(out, 'stills', st['name'] + '.png')
        if st.get('device'):
            d = dev.copy(); s = int(round(SCR_S * dev.width))
            d.paste(im.resize((s, s), Image.NEAREST), (int(round(SCR_X * dev.width)), int(round(SCR_Y * dev.width))))
            bg = Image.new('RGBA', (d.width + 200, d.height + 200), BG + (255,)); bg.paste(d, (100, 100), dev)
            bg.convert('RGB').resize((bg.width // 2, bg.height // 2), Image.LANCZOS).save(p)
        else:
            im.resize((a.still_size, a.still_size), Image.NEAREST).save(p)
    print('stills: %d in %s' % (len(spec.get('stills', [])), os.path.join(out, 'stills')))
    if not a.work:                      # the raw frames are big (about 50 KB each): don't leave them behind
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
