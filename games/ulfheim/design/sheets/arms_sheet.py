import pickle,os,numpy as np; from PIL import Image,ImageDraw,ImageFont
import sys; sys.path.insert(0,os.path.expanduser('~/thumby-color/mote/games/ulfheim/design')); from lib import *
D=pickle.load(open(os.environ['SP']+'/h2/a.pkl','rb')); F=lambda s,b=1:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf'%('-Bold' if b else ''),s)
def img(c): return Image.fromarray(np.dstack([c.c.clip(0,255).astype('uint8'),(c.a*255).astype('uint8')]),'RGBA').resize((c.w*2,c.h*2),0)
L=[('flak','Sky guns','Four barrels. The best answer to gliders and balloons.'),('melter','Melter','Very short reach. Goes through any armour.'),('beamer','Long beam','The farther away the target, the harder it hits.'),('quake','Quake mortar','Shakes the road: all in the blast are slowed.'),('mines','Mine layer','Throws mines on to the road between waves too.'),('gravity','Gravity well','Drags a crowd together, ready for a blast.'),
('drones','Drone nest','Small flyers that chase anything, anywhere near.'),('wall','Wall of light','Holds the road shut for a few seconds.'),('beacon','Sky strike','Rare. A huge strike from orbit, slow to be ready.'),('sonic','Sonic horns','Pushes them back down the road.'),('salvager','Salvager','Earns extra gold from every kill nearby.'),('barracks','Drop pod','Sends out marines to fight on the road.'),
('blades','Saw arms','Beside the road: cuts all who pass, no waiting.'),('hammer','Ground hammer','Stuns everyone close by. Brings up diggers.'),('mind','Mind stone','Turns one creature to fight for you for a while.'),('toxin','Toxin','Leaves a cloud on the road that eats at them.'),('void','Void gate','Rare. Opens a hole that swallows small ones whole.'),('walker','War walker','Leaves its place and walks out to meet them.')]
cw,ch=256,400; o=Image.new('RGB',(cw*6+10,ch*3+60),(30,38,66)); d=ImageDraw.Draw(o); d.text((16,12),'18 more weapons   (small picture: size in the game)',font=F(27),fill=(255,214,110))
for i,(k,n,t) in enumerate(L):
    x,y=i%6*cw+8,i//6*ch+60; d.rectangle((x,y,x+cw-10,y+ch-10),fill=(56,74,112)); d.ellipse((x+40,y+242,x+206,y+274),fill=(38,50,82)); b=img(D[k+'X']); o.paste(b,(x+(cw-10-b.width)//2,y+266-b.height),b); s=img(D[k+'F']); o.paste(s,(x+cw-16-s.width,y+6),s); d.text((x+10,y+282),n,font=F(20),fill=(255,255,255)); l='';yy=y+310
    for q in t.split()+['\0']:
        if q=='\0' or d.textlength(l+' '+q,font=F(15,0))>cw-28: d.text((x+10,yy),l,font=F(15,0),fill=(190,236,255)); yy+=20; l=q
        else: l=(l+' '+q).strip()
o.save('/tmp/ulfheim_more_weapons.png')
