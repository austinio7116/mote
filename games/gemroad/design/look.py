"""a look at the board pieces: python3 design/look.py out.png"""
import sys,os
from PIL import Image
D=os.path.dirname(os.path.abspath(__file__))+'/../assets/'; o=Image.new('RGB',(1500,760),(52,38,62)); x=0
for f,k in (('things',7),('great',4)): i=Image.open(f'{D}{f}.png'); z=i.resize((i.width*k,i.height*k),0); o.paste(z,(x,0),z); x+=z.width+10
i=Image.open(D+'logo.png'); z=i.resize((480,160),0); o.paste(z,(640,490),z); i=Image.open(D+'../icon.png'); o.paste(i.resize((360,360),0),(1130,0)); i=Image.open(D+'mapsmall.png'); o.paste(i.resize((384,177),0),(1110,380)); o.paste(Image.open(D+'land01.png').resize((256,256),0),(1200,500)); o.save(sys.argv[1])
