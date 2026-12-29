# Recipes for the guns: each is one plain layer; src/cook.inc lays them over each other. Writes assets/g_*.sfx
#          wave(0 square 1 saw 2 sine 3 noise)  freq limit ramp dramp   att sus punch dec   lpf ramp res   hpf ramp   vib depth,speed   arp mod,speed
R=dict(
 g_crack=(3,.92,0,-.10,0,  0,.02,.7,.16,  1,0,0,      .28,0,   0,0, 0,0),      # the snap at the front of a shot
 g_punch=(2,.46,0,-.42,0,  0,.05,.6,.24,  1,0,0,      0,0,     0,0, 0,0),      # a hard low knock
 g_sub=(2,.235,0,-.13,0,   0,.14,.5,.42,  1,0,0,      0,0,     0,0, 0,0),      # the weight under a big one
 g_zing=(1,.80,0,-.40,0,   0,.05,.3,.26,  .7,-.2,.45, .1,0,    0,0, 0,0),      # a falling electric whine
 g_ring=(2,.71,0,-.012,0,  0,.03,.2,.44,  1,0,0,      0,0,     0,0, 0,0),      # metal, left ringing
 g_zap=(0,.55,0,-.30,0,    0,.03,.4,.20,  .62,0,.5,   .12,0,   .3,.8, 0,0),
 g_wump=(1,.42,0,-.30,0,   0,.05,.5,.24,  .42,-.1,.3, 0,0,     0,0, 0,0),
 g_rush=(3,.55,0,.10,0,    .12,.2,0,.42,  .46,.06,.2, .06,0,   0,0, 0,0),      # air, rushing
 g_chill=(3,.42,0,.03,0,   .18,.2,0,.55,  .2,.02,.1,  .06,0,   0,0, 0,0),      # cold breath, dark
 g_roar=(3,.24,0,-.04,0,   .16,.2,.1,.36, .34,.04,.3, 0,0,     0,0, 0,0),      # low fire
 g_hiss=(3,.97,0,-.02,0,   .1,.14,0,.34,  1,0,0,      .52,0,   0,0, 0,0),      # high and cold
 g_boom=(3,.20,0,-.10,0,   0,.16,.7,.52,  .40,-.12,.1, 0,0,    0,0, 0,0),
 g_rumb=(3,.10,0,-.03,0,   .06,.3,.2,.74, .24,-.05,0, 0,0,     0,0, 0,0),
 g_frizz=(0,.21,0,.02,0,   0,.13,.3,.28,  .8,-.1,.4,  .24,0,   .75,.95, 0,0),  # a raw buzzing arc
 g_snap=(3,.80,0,.0,0,     0,.01,.8,.10,  1,0,0,      .40,0,   0,0, 0,0),
 g_rise=(1,.30,0,.17,0,    .34,.3,0,.12,  .5,.1,.5,   0,0,     .12,.6, 0,0),
 g_glass=(2,.86,0,0,0,     0,.01,.4,.30,  1,0,0,      0,0,     0,0, .3,.62),
 g_scrap=(3,.46,0,-.2,0,   0,.05,.5,.34,  .6,0,.7,    .16,0,   0,0, 0,0),
)
for n,(w,f,l,r,d,a,s,p,c,lf,lr,q,hf,hr,vs,vf,am,ap) in R.items():
    open(f'assets/{n}.sfx','w').write(f'# {n[2:]}\nwave {w}\nfreq {f} {l} {r} {d}\nduty 0.4 0\nvib {vs} {vf}\nenv {a} {s} {p} {c}\nlpf {lf} {lr} {q}\nhpf {hf} {hr}\npha 0 0\narp {am} {ap}\n')
