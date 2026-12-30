#!/usr/bin/env python3
"""The lowest green bit of a pixel means "gives its own light" (terra.h, GLOW_BIT).
Clears it in every picture that is lit by the world; pictures listed in GLOWS keep theirs.   python3 design/clear_marks.py"""
import glob,os
import numpy as np
from PIL import Image
A=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets')
SKIP={'land.png','ores.png','bark.png','logo.png','ui.png','items_menu.png'}
GLOWS={}          # filled by the art scripts through glow_keep.txt: file names whose marks are set on purpose
keep=os.path.join(os.path.dirname(os.path.abspath(__file__)),'glow_keep.txt')
if os.path.exists(keep): SKIP|=set(open(keep).read().split())
for f in sorted(glob.glob(A+'/*.png')):
    if os.path.basename(f) in SKIP: continue
    im=Image.open(f).convert('RGBA'); a=np.array(im); g=(a[...,1]>>3)<<3
    if (g!=a[...,1]).any(): a[...,1]=g; Image.fromarray(a).save(f)
