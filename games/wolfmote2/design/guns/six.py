"""One frame of each of the six side by side, for looking.   python3 six.py g:f g:f ... """
from pix import *; build(); L = []
Z, C = 4, 4
for a in sys.argv[1:]:
    g, f = map(int, a.split(':')); p, I, _ = convert(g, 0, 4, [f]); p[0] = (.22, .19, .17); L.append(np.repeat(np.repeat(p[I[0][8:]], Z, 0), Z, 1))
while len(L) % C: L.append(L[0] * 0)
Image.fromarray((np.vstack([np.hstack(L[i:i + C]) for i in range(0, len(L), C)]) * 255).astype(np.uint8)).save(W + '/look.png')
