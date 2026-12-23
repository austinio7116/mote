"""writes the sound recipes: python3 assets/sounds.py, then ./tools/mote bake. Open any .sfx in the Studio's Audio tab."""
import math,os
D=os.path.dirname(os.path.abspath(__file__))
F=lambda hz: math.sqrt(max(0,hz/3528-.001))
def w(n,wave,freq,ramp=0,dramp=0,lim=0,vib=(0,0),env=(0,.1,0,.3),lpf=(1,0,0),hpf=(0,0),pha=None,arp=(0,0),duty=.5,note=''):
    if pha is None: pha=.0455 if wave==3 else math.sqrt(.435*(100/(freq*freq+.001))/1020)
    open(f'{D}/{n}.sfx','w').write(f'# gemroad {n}: {note}\nwave {wave}\nfreq {freq:.4f} {lim} {ramp} {dramp}\nduty {duty} 0\nvib {vib[0]} {vib[1]}\nenv {env[0]} {env[1]} {env[2]} {env[3]}\nlpf {lpf[0]} {lpf[1]} {lpf[2]}\nhpf {hpf[0]} {hpf[1]}\npha {pha:.4f} 0\narp {arp[0]} {arp[1]}\n')
N=[587.3,659.3,784,880,1046.5,1174.7,1318.5,1568]
for i,h in enumerate(N): w(f'g{i}',2,F(h),env=(.02,.05,.1,.46),note=f'a struck glass, {h:.0f} Hz'); w(f'h{i}',2,F(h*2.756),env=(.02,.02,.1,.27),note='the ring above it')
w('bell',2,F(1760),env=(.03,.08,.1,.62),vib=(.02,.4),note='a long high ring'); w('low',2,F(196),env=(.02,.12,.2,.5),note='a warm low note')
w('brush',3,.30,ramp=.06,env=(.12,.06,0,.16),lpf=(.5,0,0),hpf=(.12,0),note='a stone sliding on velvet'); w('crack',3,.34,ramp=-.12,env=(.0,.05,.5,.26),lpf=(.8,-.05,0),hpf=(.03,0),note='rock breaking'); w('thud',2,F(150),ramp=-.16,env=(.01,.08,.4,.30),note='weight behind it')
w('ice',3,.62,ramp=-.05,vib=(.4,.5),env=(.01,.05,.4,.24),lpf=(1,0,0),hpf=(.5,0),note='ice splitting'); w('sandy',3,.42,env=(.12,.10,0,.3),lpf=(.55,-.03,0),hpf=(.3,0),note='sand running'); w('bub',2,F(330),ramp=.20,env=(.02,.07,0,.18),note='a bubble')
w('whoosh',3,.24,ramp=.14,env=(.22,.12,0,.34),lpf=(.42,.05,.1),hpf=(.05,0),note='something bright going past'); w('boom',3,.20,ramp=-.08,env=(.01,.14,.5,.5),lpf=(.34,-.02,0),note='a deep burst'); w('sub',2,F(98),ramp=-.10,env=(.01,.16,.3,.45),note='under the burst')
w('flame',3,.10,vib=(.5,.5),env=(.08,.24,.2,.45),lpf=(.62,0,0),hpf=(.10,0),note='fire'); w('sea',3,.20,ramp=.05,vib=(.3,.08),env=(.36,.26,0,.6),lpf=(.40,.02,0),hpf=(.02,0),note='a wave coming in'); w('sky',2,F(523),ramp=.05,vib=(.10,.14),env=(.3,.35,0,.6),note='northern lights')
w('no',2,F(262),ramp=-.08,env=(.03,.05,0,.18),note='not that one'); w('tick',2,F(987),env=(.02,.01,0,.12),note='moving the frame'); w('glint',3,.9,vib=(.6,.6),env=(.1,.2,.1,.5),hpf=(.88,0),note='sparkle')
