#!/usr/bin/env python3
"""The game's recorded sounds, cut from the recordings and written as assets/<name>.wav (8 bit). All from freesound.org, Creative Commons 0 (free for any use):
515908 and 521825 soccer kicks, 816823 a hard kick, 813410 a ball in the net, 336000 a metal pole, 538422 and 817398 whistles, 829456 the crowd at the Millerntor, 494362 a stadium's "oehh"
usage: make_clips.py FOLDER_WITH_WAVS"""
import os, sys, wave, numpy as np
S=sys.argv[1]; H=os.path.dirname(os.path.abspath(__file__)); SR=22050
def clip(name,f,at,secs,lo,hi,rate=22050,fade=.5,drive=1.25,head=.002,even=0):
    w=wave.open(f'{S}/{f}.wav'); x=np.frombuffer(w.readframes(w.getnframes()),np.int16)/32768.; x=x[max(0,int((at-.05)*SR)):int((at+secs+.1)*SR)]
    F=np.fft.rfft(x); q=np.fft.rfftfreq(len(x),1/SR)+1e-9; x=np.fft.irfft(F/(1+(lo/q)**6)/(1+(q/min(hi,rate*.46))**10),len(x)); e=np.abs(x[:int(.25*SR)]); s=max(0,int(np.nonzero(e>.2*e.max())[0][0])-int(head*SR)) if secs<.6 else int(.05*SR); x=x[s:s+int(secs*SR)].copy(); n=len(x)
    if even: k=int(SR*.8); r=np.sqrt(np.convolve(np.pad(x**2,k//2,'reflect'),np.ones(k)/k,'same')[k//2:k//2+n]); x=x/r*.3
    k=max(2,int(head*SR)); x[:k]*=np.linspace(0,1,k); t=np.linspace(0,1,n)
    if fade<1: x*=np.where(t<fade,1,.5+.5*np.cos(np.pi*np.clip((t-fade)/(1-fade),0,1)))
    x=np.interp(np.arange(0,n,SR/rate),np.arange(n),x); x=np.tanh(x/np.abs(x).max()*drive)/np.tanh(drive); w=wave.open(f'{H}/{name}.wav','wb'); w.setnchannels(1); w.setsampwidth(1); w.setframerate(rate); w.writeframes((np.clip(np.round(x*126),-127,127)+128).astype(np.uint8).tobytes()); w.close(); print(name,len(x),end='  ')
for i,t in enumerate((8.05,18.95,20.5,27.35)): clip(f'kick{i+1}','515908',t,.13,60,7000,fade=.3)
clip('shot1','521825',7.75,.17,50,7000,fade=.35,drive=1.8); clip('shot2','816823',.52,.2,50,7000,fade=.35,drive=1.8)
clip('netting','813410',1.34,.45,120,6000,11025); clip('post','336000',.01,.42,150,7000,fade=.4)
clip('pip','538422',.01,.36,1200,7500,fade=.7); clip('peep','817398',.02,1.2,1200,5000,11025,fade=.93,head=.02)
clip('roar','829456',46.2,4.6,120,4500,11025,fade=.45,head=.05,drive=1.8); clip('ohh','494362',3.0,2.0,130,4500,11025,fade=.5,head=.15,drive=1.6)
print()
