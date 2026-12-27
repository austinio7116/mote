"""from the rendered light to the 128 x 128 picture: exposure, a film-like curve, richer colour, crisp when small.  python finish.py out.png scale 5,6"""
import sys, os, numpy as np
from PIL import Image, ImageFilter
SP = os.environ['SP']; EXP = {0: 1.2, 1: 1.2, 4: 1.1, 6: 1.5, 7: 1.5, 10: 1.15, 11: 1.1, 17: 1.4, 18: 1.1}
def finish(i, ev=None):
    a = np.load(f'{SP}/bl/p{i:02d}.npy').astype(float); a = np.maximum(a, 0) * (ev or EXP.get(i, 1.)); n = a.shape[0] // 128; a = np.minimum(a, 6); a = a.reshape(128, n, 128, n, 3).mean((1, 3)); L = (a @ [.2126, .7152, .0722])[..., None]; a = L + (a - L) * 1.16; a = np.maximum(a, 0); x = a * .82; a = np.clip(x * (2.51 * x + .03) / (x * (2.43 * x + .59) + .14), 0, 1); s = np.where(a <= .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055); im = Image.fromarray((np.clip(s, 0, 1) * 255 + .5).astype(np.uint8)); return im.filter(ImageFilter.UnsharpMask(.8, 60, 0))
if __name__ == '__main__' and sys.argv[1] == 'bake':      # into the game's pictures
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); from gen_stones import pal
    for i in range(21): pal(finish(i).convert('RGBA')).convert('RGB').save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../land%02d.png' % i))
elif __name__ == '__main__':
    L = [int(q) for q in sys.argv[3].split(',')]; k = int(sys.argv[2]); c = min(4, len(L)); O = Image.new('RGB', (c * (128 * k + 6), -(-len(L) // c) * (128 * k + 6)))
    for j, i in enumerate(L): O.paste(finish(i).resize((128 * k, 128 * k), 0), (j % c * (128 * k + 6), j // c * (128 * k + 6)))
    O.save(sys.argv[1])
