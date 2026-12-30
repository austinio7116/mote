# one person's clothes on 64 x 64: rows 0-27 body (back in the middle of the row while painting), 28-43 head, 44-63 right half legs, left half arm (44-53) and pack (54-63)
def person(coat,trous,boot,skin,scarf,hat,pack,kind='coat',s=1,visor=None):
    r=rng(s); im=np.zeros((N,N,3)); coat=C(*coat); trous=C(*trous); boot=C(*boot); skin=C(*skin); scarf=C(*scarf); hat=C(*hat); pack=C(*pack)
    # body: x 32 is the middle of the back, 0/63 the middle of the front
    for y in range(28):
        for x in range(64):
            f=abs(x-32)/32.; c=coat.copy(); fold=(x*7+y//5*3)%16
            if y>15 and (x%11==(y//4)%3+2): c=c*.78              # folds under the belt
            if y>15 and (x%11==(y//4)%3+3): c=c*1.16
            if 3<y<14 and (x in(18,46)): c=c*.80                 # side seams
            im[y,x]=c
    im[0:3,:]=coat*1.10; im[14:16,:]=pack*.55; im[14,28:36]=pack*.9
    if kind=='coat': im[16:28,31:33]=coat*.55; im[4:14,0:1]=coat*.6; im[16:28,0:2]=coat*.45; im[16:28,62:64]=coat*.45; im[26:28,:]=coat*.72
    if kind=='jacket': im[16:18,:]=coat*.8; im[18:28,:]=trous; im[18:28,30:34]=trous*.72; im[17,:]=coat*.5
    if kind=='armour':
        im[3:13,20:45]=pack*1.1; im[3,20:45]=pack*1.4; im[12,20:45]=pack*.6; im[3:13,32]=pack*.7; im[3:13,0:12]=pack*1.1; im[3:13,52:64]=pack*1.1; im[3,0:12]=pack*1.4; im[3,52:64]=pack*1.4; im[12,0:12]=pack*.6; im[12,52:64]=pack*.6; im[17:28,:]=trous; im[17,:]=trous*.6; im[18:24,16:20]=pack; im[18:24,44:48]=pack
    im[2:15,23:25]=pack*.5; im[2:15,40:42]=pack*.5; im[2:15,8:10]=pack*.5; im[2:15,54:56]=pack*.5       # straps
    im[0:2,:]=scarf; im[1,::5]=scarf*.7; 
    # head
    for y in range(28,44):
        q=y-28
        for x in range(64):
            fr=min(x,63-x)                                       # 0 = middle of the face
            c=hat*(1.0 if (x//5)%2 else .92)
            if kind!='hood':
                if q>=7: c=skin*(.95 if fr>8 else 1.0) if fr<17 else hat*.55
                if q in(6,7): c=hat*.62
                if q>=12: c=scarf*(.9 if (x+q)%6 else .7)
            else:
                if q>=5 and fr<11: c=skin
                if q>=5 and fr in(10,11): c=hat*.6
                if q>=12: c=scarf*(.95 if (x+q)%6 else .72)
            im[y,x]=c
    if visor is not None:
        v=C(*visor); im[34:38,0:13]=v; im[34:38,51:64]=v; im[34,0:13]=v*1.5; im[34,51:64]=v*1.5; im[35:37,13:51]=C(30,28,28)
    else:
        im[35:37,3:7]=C(40,30,28); im[35:37,57:61]=C(40,30,28); im[38:40,0:1]=skin*.75; im[38:40,63:]=skin*.75
    # arm: sleeve, cuff, glove
    im[44:54,0:32]=coat; im[46,4:28:3]=coat*.8; im[49,2:30:4]=coat*.8; im[51,0:32]=coat*.6; im[52:54,0:32]=boot*1.25
    # pack: flap, buckles, roll on top
    im[54:64,0:32]=pack; im[54,0:32]=pack*1.35; im[58,0:32]=pack*.6; im[56:62,8:10]=pack*.55; im[56:62,22:24]=pack*.55; im[60,8:10]=C(200,190,150); im[60,22:24]=C(200,190,150)
    # leg: trousers, knee, boot with a sole
    im[44:64,32:64]=trous; im[50,34:62:4]=trous*.78; im[52,32:64]=trous*.8; im[57:64,32:64]=boot; im[57,32:64]=boot*1.5; im[63,32:64]=boot*.45
    out=im.copy(); out[0:28]=np.roll(im[0:28],-32,1); out[28:44]=np.roll(im[28:44],0,1); out[28:44]=np.roll(out[28:44],32,1); return out
def swatches(cols):                                        # 8 x 8 flat colours, 8 dots each, for guns and small things
    im=np.zeros((N,N,3))
    for i,c in enumerate(cols): x,y=i%8*8,i//8*8; im[y:y+8,x:x+8]=C(*c)
    return im
# which dots are coat and which are scarf, so that the game can dye them: painted a second time in another colour and compared
_person=person; DYE=[]
def person(coat,*a,**k):
    im=_person(coat,*a,**k); sc=list(a); sc[3]=(1,2,250) if a[3]!=(1,2,250) else (250,2,1); other=(3,250,4) if coat[1]<128 else (3,9,4)
    m1=np.abs(_person(other,*a,**k)-im).sum(2)>1; m2=np.abs(_person(coat,*sc,**k)-im).sum(2)>1; DYE.append((m1,m2,sum(np.array(coat)*[.3,.59,.11]),sum(np.array(a[3])*[.3,.59,.11]))); return im
