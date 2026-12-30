import sys; from look import *
g, n, col = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]); build(); R = [raw(g, f, 3) for f in range(n)]; C = []
for a, m in R: c, k = small(a, 3); C.append((crisp(c, k), k))
p = pal(np.concatenate([c[k] for c, k in C]), 32); K = 2 if n > 14 else 3; r = -(-n // col); o = Image.new('RGB', (col * 128 * K, r * 121 * K))
for i, (c, k) in enumerate(C): o.paste(Image.fromarray((np.where(k[..., None], snap(c, p), (.30, .22, .18)) * 255).astype(np.uint8)).resize((128 * K, 121 * K), 0), (i % col * 128 * K, i // col * 121 * K))
o.save(W + '/look.png')
