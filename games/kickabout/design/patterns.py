"""Draws the attacks of a match written by trace.c: the pitch from above, where everybody stood at the end and came from in the last moments, the way of the ball (straight: passes, wavy: running with it), numbers in order. patterns.py match.txt out.png [first [count]]"""
import sys
from PIL import Image,ImageDraw,ImageFont
L=[l.split() for l in open(sys.argv[1])]; HX,HY,GW,BW,BD,CR,SP=map(float,L[0][1:]); R=[]
for l in L[1:]: R.append(dict(t=float(l[0]),st=int(l[1]),o=int(l[2]),k=int(l[3]),m=l[4],b=tuple(map(float,l[6:9])),p=[(float(l[9+3*i]),float(l[10+3*i]),l[11+3*i]) for i in range(22)]))
S=[]; cur=None
for i,r in enumerate(R):      # one side's possession, from winning the ball to losing it
    if r['st']!=2: cur=None; continue
    if r['o']>=0:
        t=r['o']//11
        if cur is None or cur[0]!=t: cur=[t,i,i]; S.append(cur)
        cur[2]=i
    elif cur: cur[2]=i
S=[s for s in S if R[s[2]]['t']-R[s[1]]['t']>3.5]; a=int(sys.argv[3]) if len(sys.argv)>3 else 0; n=int(sys.argv[4]) if len(sys.argv)>4 else 10
Z=.62*1.4/(HX/100) if len(sys.argv)<=5 else float(sys.argv[5]); Z*=1.15; W,H=int(2*HX*Z)+16,int(2*HY*Z)+46; cols=min(n,5); rows=(min(n,len(S)-a)+cols-1)//cols; O=Image.new('RGB',(cols*W,rows*H),(18,20,30)); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',11)
for c,s in enumerate(S[a:a+n]):
    im=Image.new('RGB',(W,H),(18,20,30)); d=ImageDraw.Draw(im); up=-1 if s[0]==0 else 1; T=lambda x,y:(8+(HX+x*(1 if up<0 else -1))*Z,36+(HY+y*(1 if up<0 else -1))*Z)      # the side with the ball always plays up
    def box(x0,y0,x1,y1,**k): p,q=T(x0,y0),T(x1,y1); d.rectangle((min(p[0],q[0]),min(p[1],q[1]),max(p[0],q[0]),max(p[1],q[1])),**k)
    g=(110,170,110); box(-HX,-HY,HX,HY,fill=(44,104,56),outline=g); d.line([T(-HX,0),T(HX,0)],fill=g); q=T(0,0); d.ellipse((q[0]-CR*Z,q[1]-CR*Z,q[0]+CR*Z,q[1]+CR*Z),outline=g)
    for e in (-1,1): box(-BW,e*HY,BW,e*(HY-BD),outline=g); box(-GW,e*HY,GW,e*(HY+5),fill=(240,240,240))
    F=R[s[1]:s[2]+1]; end=F[-1]; back=F[max(0,len(F)-22)]
    for i in range(22):
        us=i//11==s[0]; col=(250,220,70) if us else (240,90,90); p,q=T(*back['p'][i][:2]),T(*end['p'][i][:2]); d.line([p,q],fill=tuple(v*2//3 for v in col),width=1); r=3.4; d.ellipse((q[0]-r,q[1]-r,q[0]+r,q[1]+r),fill=col,outline=(20,20,20))
    lo=None; k=0; pts=[]
    for r in F:
        p=T(*r['b'][:2])
        if pts: d.line([pts[-1],p],fill=(255,255,255) if r['o']<0 else (120,200,255),width=2)
        if r['o']>=0 and r['o']!=lo: k+=1; d.ellipse((p[0]-2,p[1]-2,p[0]+2,p[1]+2),fill=(30,30,30)); d.text((p[0]+3,p[1]-10),str(k),(255,255,255),f); lo=r['o']
        if r['m'] in('SHOT','GOAL','SAVE'): d.ellipse((p[0]-5,p[1]-5,p[0]+5,p[1]+5),outline=(255,120,255),width=2)
        pts.append(p)
    ms=[r['m'] for r in F+R[s[2]+1:s[2]+12] if r['m'] in('SHOT','GOAL','SAVE','TACKLE')]; d.text((8,2),f"{a+c}: {'red' if s[0] else 'white'} {F[0]['t']:.0f} s, {end['t']-F[0]['t']:.1f} s long",(255,226,110),f); d.text((8,16),f"{k} men, ends: {ms[-1] if ms else 'lost or out'}",(220,220,230),f); O.paste(im,(c%cols*W,c//cols*H))
O.save(sys.argv[2]); print(len(S),'attacks')
