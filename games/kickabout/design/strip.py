"""One attack moment by moment. strip.py match.txt out.png FROM_SECOND [STEP [FRAMES]]: the men with an arrow the way they are moving, the ball, who has it ringed, and what the television camera (the small screen) sees."""
import sys
from PIL import Image,ImageDraw,ImageFont
L=[l.split() for l in open(sys.argv[1])]; HX,HY,GW,BW,BD,CR,SP=map(float,L[0][1:]); T0=float(sys.argv[3]); ST=float(sys.argv[4]) if len(sys.argv)>4 else 1; N=int(sys.argv[5]) if len(sys.argv)>5 else 14
R=[(float(l[0]),int(l[1]),int(l[2]),l[4],float(l[6]),float(l[7]),[(float(l[9+3*i]),float(l[10+3*i]),l[11+3*i]) for i in range(22)]) for l in L[1:]]
Z=.95; W,H=int(2*HX*Z)+10,int(2*HY*Z)+24; cols=7; O=Image.new('RGB',(cols*W,(N+cols-1)//cols*H),(18,20,30)); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',12)
for c in range(N):
    t=T0+c*ST; i=min(range(len(R)),key=lambda k:abs(R[k][0]-t)); r=R[i]; q=R[max(0,i-4)]; im=Image.new('RGB',(W,H),(18,20,30)); d=ImageDraw.Draw(im); T=lambda x,y:(5+(HX+x)*Z,18+(HY+y)*Z); g=(110,170,110)
    d.rectangle((*T(-HX,-HY),*T(HX,HY)),fill=(44,104,56),outline=g); d.line([T(-HX,0),T(HX,0)],fill=g)
    for e in (-1,1): a,b=T(-BW,e*HY),T(BW,e*(HY-BD)); d.rectangle((a[0],min(a[1],b[1]),b[0],max(a[1],b[1])),outline=g); a=T(-GW,e*HY); b=T(GW,e*HY); d.line([a,b],fill=(255,255,255),width=3)
    a,b=T(r[4]-49,r[5]-49),T(r[4]+49,r[5]+49); d.rectangle((*a,*b),outline=(90,150,220))
    for k in range(22):
        x,y,m=r[6][k]; ox,oy,_=q[6][k]; p=T(x,y); v=T(x+(x-ox)*2.2,y+(y-oy)*2.2); col=(250,220,70) if k<11 else (240,90,90); d.line([p,v],fill=col,width=1); s=3.6; d.ellipse((p[0]-s,p[1]-s,p[0]+s,p[1]+s),fill=col,outline=(255,255,255) if m=='r' else (20,20,20))
        if r[2]==k: d.ellipse((p[0]-7,p[1]-7,p[0]+7,p[1]+7),outline=(255,255,255))
    p=T(r[4],r[5]); d.ellipse((p[0]-2.4,p[1]-2.4,p[0]+2.4,p[1]+2.4),fill=(255,255,255)); d.text((5,2),f"{t:.1f} s {'yellow up' if r[2]in range(11) else 'red down' if r[2]>0 else ''}",(230,230,240),f); O.paste(im,(c%cols*W,c//cols*H))
O.save(sys.argv[2])
