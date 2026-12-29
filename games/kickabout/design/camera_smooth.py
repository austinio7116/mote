import sys,os,glob,numpy as np
d,*S=sys.argv[1:]
for so in S:
    n=os.path.basename(so)[:-3]; J=[];V=[];T=0;M=0;R=[];HL=[];HT=[];JA=[];VA=[]
    for f in sorted(glob.glob(f'{d}/{n}.*/log')):
        a=np.array([[float(x) for x in l.split()[1:]] for l in open(f) if len(l.split())>=14]); R.append(a[:,:11]); own=(a[:,0]==2)&(a[:,1]>=0); c=a[:,-2:]; v=np.diff(c,axis=0); s=np.hypot(*np.diff(v,axis=0).T); ok=own[2:]&own[1:-1]&own[:-2]; J.append(s[ok]); V.append(np.hypot(*v.T)[own[1:]])
        for k in (0,1):
            w=0; hi=lo=c[0,k]
            for x,o in zip(c[:,k],own):
                if not o: w=0; hi=lo=x; continue
                hi=max(hi,x); lo=min(lo,x)
                if w<=0 and x>lo+5: T+=w!=0; w=1; hi=x
                elif w>=0 and x<hi-5: T+=w!=0; w=-1; lo=x
        M+=own.sum()/1800; run=0
        for i in range(len(a)):
            run=run+1 if own[i] and i and a[i,1]==a[i-1,1] and a[i,1]==0 else 0
            if run>45: HL.append(a[i,5]); HT+=[a[i,6]]*int(a[i,6]>=0)
        al=a[:,0]==2; JA.append(s[al[2:]&al[1:-1]&al[:-2]]); VA.append(np.hypot(*v.T)[al[1:]])
    JA=np.concatenate(JA);VA=np.concatenate(VA);J=np.concatenate(J);V=np.concatenate(V);st,o,bx,by,seen,ahead,aim,back,thr,ctl,sp=np.vstack(R).T;p=st==2;u=p&(o==0);t=p&(o==1)
    print(f'{n:9s} while dribbling: camera {V.mean()*30:.0f} px/s (top 5% {np.percentile(V,95)*30:.0f}), jolt {J.mean():.3f} (top 5% {np.percentile(J,95):.2f}), turns back {T/M:.0f}/min; all play {VA.mean()*30:.0f} px/s (top 5% {np.percentile(VA,95)*30:.0f}), jolt {JA.mean():.3f} | {np.median(ahead[u]):.0f} ahead, after 1.5 s {np.median(HL):.0f} and target {100*np.mean(HT):.0f}% ({len(HL)}); target {100*aim[u&(aim>=0)].mean():.0f}%, behind {back[t].mean():.2f}, lost {100*((bx<3)|(bx>125)|(by<14)|(by>126))[p].mean():.2f}%')
