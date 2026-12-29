import pickle,os,sys,numpy as np; sys.path.insert(0,'.'); from PIL import Image,ImageDraw,ImageFont; from lib import *
p=os.environ['SP']+'/h2/'; D=pickle.load(open(p+'d.pkl','rb')); D.update(pickle.load(open(p+'old.pkl','rb'))); W_=pickle.load(open(p+'w.pkl','rb'))
F=lambda s,b=1:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf'%('-Bold' if b else ''),s)
def img(c): c=c.crop(); a=np.dstack([c.c.clip(0,255).astype('uint8'),(c.a*255).astype('uint8')]); i=Image.fromarray(a,'RGBA'); return i.resize((i.width*2,i.height*2),0)
def wrap(d,t,f,w):
    o=[]; l=''
    for q in t.split():
        if d.textlength(l+' '+q,font=f)>w: o.append(l); l=q
        else: l=(l+' '+q).strip()
    return o+[l]
C=[('imp','Imp','IN THE GAME. Weak, but comes in crowds.'),('brute','Brute','IN THE GAME. Slow, tough, steady.'),('wagon','Wagon','IN THE GAME. Fast, and leaves a wreck.'),('dread','Dreadnought','IN THE GAME. Wrecks rise again as one of these.'),('titan','Titan','IN THE GAME. Wave 20. Two at wave 30.'),
('shield','Shield bearer','Direct shots stop at the door. Hit him from behind, or from above.'),('ironclad','Ironclad','Small hits glance off. Needs one heavy hit at a time.'),('digger','Drill','Goes under the ground, comes up past your front line.'),('mole','Mole','A weaker digger that comes in packs, blind and quick.'),('glider','Glider','Ignores the road and flies straight for the ship.'),
('blimp','Bomb balloon','Slow in the air. Drops bombs that stop weapons for a while.'),('mechanic','Mechanic','Mends machines, and raises wrecks in the middle of a wave.'),('drummer','Drummer','Everyone near him marches faster.'),('bomber','Bomb carrier','Blows up where he falls: near weapons, or in his own crowd.'),
('carrier','Barrel walker','Breaks open and spills a crowd of imps.'),('runner','Gold runner','Never attacks. Catch him before he gets away with the gold.'),('chomper','Chomper','A pack hound. Bounds along at great speed.'),('tusker','War beast','Shrugs off cold and shocks. Charges when badly hurt.'),('rocketeer','Rocket rider','When hurt, the rocket goes off: he shoots forward.'),
('shaman','Shaman','Puts a glowing shield on those around him.'),('burner','Burner','Fire does nothing. His tanks set off everyone near.'),('frostback','Frostback','Cold heals him. Fire hurts twice as much.'),('magnet','Magnet cart','Pulls shots to itself, away from the others.'),('siege','Siege gun','Stops out of reach and shoots at your weapons.'),
('twohead','Two heads','Kill him once and the other head carries on.'),('sneak','Snow sneak','Cannot be seen until he is close to a weapon.'),('warlord','Warlord','A great one between the titans. The horde is tougher while he lives.')]
def creatures(L,out,title):
    cw,ch=312,470; r=(len(L)+4)//5; o=Image.new('RGB',(cw*5+10,ch*r+60),(30,38,66)); d=ImageDraw.Draw(o); d.text((16,12),title,font=F(28),fill=(255,214,110))
    for i,(k,n,t) in enumerate(L):
        x,y=i%5*cw+8,i//5*ch+60; d.rectangle((x,y,x+cw-10,y+ch-10),fill=(56,74,112)); b=img(D[k+'X']); 
        d.ellipse((x+60,y+316,x+246,y+348),fill=(38,50,82)); o.paste(b,(x+(cw-10-b.width)//2,max(y+4,y+336-b.height)),b); s=img(D[k+'F'])
        if s.width<120: o.paste(s,(x+cw-18-s.width,y+8),s)
        d.text((x+10,y+352),n,font=F(21),fill=(255,255,255)); [d.text((x+10,y+380+j*21),q,font=F(16,0),fill=(190,236,255) if not t.startswith('IN THE') else (170,190,220)) for j,q in enumerate(wrap(d,t,F(16,0),cw-30))]
    o.save(out)
creatures(C[:15],'/tmp/ulfheim_creatures_1.png','The horde, 1 of 2   (small picture: size in the game)'); creatures(C[15:],'/tmp/ulfheim_creatures_2.png','The horde, 2 of 2   (small picture: size in the game)')
WP=[('bolt','Railgun','40 gold. Steady shots at one creature.','LINE SHOT: goes through everyone in a row','CRACKER: cracks armour, so all weapons hurt it more'),('chain','Plasma','70 gold. Very fast, small hits.','OVERHEAT: faster and faster while it keeps firing','SPLASH: every shot bursts on those beside'),('mortar','Missiles','80 gold. Slow, hits a crowd.','SWARM: many small ones that find their targets','BIG ONE: a single huge blast that throws them back'),('frost','Cryo','50 gold. Slows a small group.','DEEP FREEZE: freezes solid; a heavy hit shatters','BLIZZARD: slows everyone in reach at once'),
('flame','Torch','60 gold. Close, burns all in front. Leaves no wrecks.','WILDFIRE: burning jumps from one to the next','MELTER: white hot, eats armour and machines'),('storm','Arc pylon','90 gold. Leaps between four creatures.','OVERLOAD: shocked machines stop dead','LONG CHAIN: leaps to ten'),('rifle','Lance','100 gold. Very far, one heavy hit.','EXECUTIONER: finishes anyone already weak','SPOTTER: marks the target; all weapons aim at it'),('rune','Ward','80 gold. Neighbours hit harder. No shots.','WAR DRUM: neighbours fire faster','LONG EYE: neighbours reach further')]
cw,ch=390,560; o=Image.new('RGB',(cw*4+10,ch*2+66),(30,38,66)); d=ImageDraw.Draw(o); d.text((16,14),'The weapons in the game now, and the two ways each could go at its second upgrade',font=F(25),fill=(255,214,110))
for i,(k,n,t,a,b) in enumerate(WP):
    x,y=i%4*cw+8,i//4*ch+60; d.rectangle((x,y,x+cw-10,y+ch-10),fill=(56,74,112)); m=img(W_[k]); d.ellipse((x+90,y+268,x+290,y+304),fill=(38,50,82)); o.paste(m,(x+(cw-10-m.width)//2,y+296-m.height),m); d.text((x+12,y+308),n,font=F(23),fill=(255,255,255)); yy=y+340
    for s,c,g in ((t,(200,214,236),8),(a,(255,206,120),6),(b,(140,236,255),6)):
        for q in wrap(d,s,F(16,0),cw-34): d.text((x+12,yy),q,font=F(16,0),fill=c); yy+=21
        yy+=g
o.save('/tmp/ulfheim_weapons.png')
