"""python3 sheetg.py K [frames] : all pictures of the game of one boss, with numbers -> look.png"""
import sys, boss; from PIL import Image, ImageDraw
boss.Q = 3; boss.build(); k = int(sys.argv[1]); fs = eval(sys.argv[2]) if len(sys.argv) > 2 else range(20); z = 2 if len(fs) > 6 else 3; C = 5 if z == 2 else 3; W, H = 208 * z, 132 * z; o = Image.new('RGB', (W * C, H * -(-len(fs) // C)))
for i, f in enumerate(fs): c, a = boss.frame(k, 100 + f); o.paste(boss.rgb(c, a).resize((W, H), 0), (i % C * W, i // C * H)); ImageDraw.Draw(o).text((i % C * W + 4, i // C * H + 2), str(f), fill=(255, 220, 80))
o.save(boss.E + '/look.png')
