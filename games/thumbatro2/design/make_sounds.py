"""Cuts the sounds of ThumbAtro 2 out of the recordings listed in SOURCES.md and writes assets/*.wav (22050 Hz, 16 bit, mono).
   python3 design/make_sounds.py FOLDER      FOLDER holds the recordings as <number>.wav, 44100 Hz mono"""
import sys,os,wave,numpy as np
from scipy import signal as sg
SR=44100; IN=sys.argv[1]; A=os.path.dirname(os.path.abspath(__file__))+'/../assets/'
def load(p): w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),'<i2')/32768.; return x,w.getframerate()
def aw(x,sr=SR,ms=120):      # loudness as the ear weighs it, of the loudest 120 ms
    N=max(len(x),sr//2); F=np.fft.rfft(np.pad(x,(0,N-len(x)))); f=np.fft.rfftfreq(N,1/sr)+1e-3; f2=f*f; A=1.26*(12194**2*f2*f2)/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2)); y=np.fft.irfft(F*A,N); n=sr*ms//1000; return 10*np.log10(np.convolve(y*y,np.ones(n)/n,'valid').max()+1e-12)
def cut(i,at,d,semi,db):
    x,_=load(IN+'/%s.wav'%i); k=2**(semi/12); a0=max(0,int((at-.03)*SR)); seg=x[a0:int((at+d)*SR)+4000]
    y=sg.sosfilt(sg.butter(2,120,'high',fs=SR,output='sos'),x[max(0,a0-3000):int((at+d)*SR)+4000])[min(a0,3000):]      # no rumble
    env=np.convolve(np.abs(y),np.ones(44)/44,'same'); on=int(np.argmax(env>env[:int((.03+min(d,.12))*SR)].max()*.3)); y=y[max(0,on-90):]; n=int(d*SR); y=y[:int(n*1.0)].copy()
    if semi: y=np.interp(np.arange(0,len(y)-1,k),np.arange(len(y)),y) if k<1 else np.interp(np.arange(0,len(y)-1,k),np.arange(len(y)),sg.sosfiltfilt(sg.butter(4,min(20000,SR/2/k*.95),'low',fs=SR,output='sos'),y))
    # a quiet hiss under the tail goes: soft gate that follows the sound
    e=np.sqrt(np.convolve(y*y,np.ones(441)/441,'same')); g=np.clip((20*np.log10(e/e.max()+1e-9)+46)/12,0,1); y=y*np.convolve(g,np.ones(441)/441,'same')
    m=int(len(y)*.4); y[-m:]*=np.cos(np.linspace(0,np.pi/2,m))**2; y[:20]*=np.linspace(0,1,20)
    y=sg.resample_poly(y,1,2); y*=10**((db-aw(y,22050))/20); pk=np.abs(y).max()
    if pk>.98: y=np.tanh(y/pk*1.5)/np.tanh(1.5)*.98      # a very sharp click is rounded, not clipped
    return y
# event = (loudness in dB, [(recording, from second, seconds, semitones)...])
T=dict(move=(-30.13733849592242,[('747805', 6.44, 0.07, 5), ('747805', 6.88, 0.07, 5), ('747805', 7.36, 0.06, 5), ('747805', 7.79, 0.07, 5)]),
 pick=(-32.106340998033346,[('747805', 1.07, 0.15, 1), ('747805', 3.5, 0.12, 1), ('747805', 1.45, 0.1, 1), ('747805', 4.2, 0.16, 1)]),
 drop=(-32.862950122992906,[('108395', 3.61, 0.15, 0), ('19244', 0.14, 0.12, 0), ('564128', 35.74, 0.14, 0), ('564128', 33.89, 0.18, 0)]),
 deal=(-30.115163684548246,[('539274', 12.22, 0.12, 1), ('539274', 13.36, 0.12, 1), ('539274', 15.47, 0.12, 1), ('539274', 16.52, 0.12, 1)]),
 play=(-31.75133387792449,[('774754', 3.07, 0.16, 0), ('774754', 6.14, 0.18, 0), ('774754', 12.61, 0.16, 0), ('774754', 15.92, 0.18, 0)]),
 count=(-25.777211850038842,[('850378', 25.26, 0.15, -2), ('850378', 26.61, 0.17, -2), ('850378', 27.94, 0.16, -2), ('850378', 29.22, 0.15, -2)]),
 coin=(-24.692133092335176,[('684169', 0.05, 0.2, -3), ('368203', 0.02, 0.24, -3), ('558992', 0.26, 0.18, -3)]),
 total=(-22.959887740733613,[('243517', 2.04, 1.1, -2)]),
 shuffle=(-27.622125358604272,[('256508', 0.31, 0.85, 0)]),
 tear=(-28.946801694114935,[('872385', 0.01, 0.75, 0)]),
 take=(-31.75133387792449,[('571577', 0.22, 0.17, 0), ('554208', 0.13, 0.13, 0)]),
 ok=(-31.75133387792449,[('774754', 3.07, 0.09, 3), ('774754', 12.61, 0.09, 3)]))
for ev,(db,ts) in T.items():
    for q,(i,at,d,s) in enumerate(ts):
        w=wave.open(A+'%s%d.wav'%(ev,q+1),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes((cut(i,at,d,s,db)*32767).clip(-32767,32767).astype('<i2').tobytes()); w.close()
