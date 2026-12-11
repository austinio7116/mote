"""Mote's SFXR recipe synth (engine/audio/mote_audio.c sfx_gen_*), ported line for line so a recipe renders
here exactly as the engine plays it: 44.1 kHz inside, 8 sub-samples a step, 2:1 down to 22050 Hz out."""
import math, re
RATE = 22050
FIELDS = ['wave', 'base_freq', 'freq_limit', 'freq_ramp', 'freq_dramp', 'duty', 'duty_ramp', 'vib_strength', 'vib_speed',
          'env_attack', 'env_sustain', 'env_punch', 'env_decay', 'lpf_freq', 'lpf_ramp', 'lpf_resonance', 'hpf_freq', 'hpf_ramp',
          'pha_offset', 'pha_ramp', 'arp_speed', 'arp_mod']
def load(path):
    """a .sfx text recipe: wave / freq b l r dr / duty d r / vib s sp / env a s p d / lpf f r res / hpf f r / pha o r / arp s m"""
    d = {k: 0.0 for k in FIELDS}
    for line in open(path):
        p = line.split()
        if not p or p[0].startswith('#'): continue
        v = [float(x) for x in p[1:]]
        key = {'wave': ['wave'], 'freq': ['base_freq', 'freq_limit', 'freq_ramp', 'freq_dramp'], 'duty': ['duty', 'duty_ramp'],
               'vib': ['vib_strength', 'vib_speed'], 'env': ['env_attack', 'env_sustain', 'env_punch', 'env_decay'],
               'lpf': ['lpf_freq', 'lpf_ramp', 'lpf_resonance'], 'hpf': ['hpf_freq', 'hpf_ramp'], 'pha': ['pha_offset', 'pha_ramp'],
               'arp': ['arp_speed', 'arp_mod']}.get(p[0], [])
        for k, x in zip(key, v): d[k] = x
    return d
def recipe(**kw):
    d = {k: 0.0 for k in FIELDS}; d['lpf_freq'] = 1.0; d.update(kw); return d
def text(d):
    return ('# Mote SFX recipe\nwave %d\nfreq %g %g %g %g\nduty %g %g\nvib %g %g\nenv %g %g %g %g\nlpf %g %g %g\nhpf %g %g\npha %g %g\narp %g %g\n'
            % (d['wave'], d['base_freq'], d['freq_limit'], d['freq_ramp'], d['freq_dramp'], d['duty'], d['duty_ramp'], d['vib_strength'], d['vib_speed'],
               d['env_attack'], d['env_sustain'], d['env_punch'], d['env_decay'], d['lpf_freq'], d['lpf_ramp'], d['lpf_resonance'],
               d['hpf_freq'], d['hpf_ramp'], d['pha_offset'], d['pha_ramp'], d['arp_speed'], d['arp_mod']))
class _R:
    s = 0
def _frnd(r):
    _R.s = (_R.s * 1103515245 + 12345) & 0xFFFFFFFF
    return ((_R.s >> 16) & 0x7fff) / 32768.0 * r
def render(p, maxn=RATE * 4):
    PH = 512
    base, lim = p['base_freq'], p['freq_limit']
    fperiod = 100.0 / (base * base + 0.001); fmaxperiod = 100.0 / (lim * lim + 0.001)
    fslide = 1.0 - p['freq_ramp'] ** 3 * 0.01 if p['freq_ramp'] >= 0 else 1.0 - (-((-p['freq_ramp']) ** 3)) * 0.01
    fdslide = -(p['freq_dramp'] ** 3 if p['freq_dramp'] >= 0 else -((-p['freq_dramp']) ** 3)) * 0.000001
    sq_duty = 0.5 - p['duty'] * 0.5; sq_slide = -p['duty_ramp'] * 0.00005
    arp_mod = 1.0 - p['arp_mod'] ** 2 * 0.9 if p['arp_mod'] >= 0 else 1.0 + p['arp_mod'] ** 2 * 10.0
    arp_time = 0; arp_limit = int((1.0 - p['arp_speed']) ** 2 * 20000 + 32)
    if p['arp_speed'] == 1.0: arp_limit = 0
    lpf = 1.0 if p['lpf_freq'] <= 0 else p['lpf_freq']
    fltp = fltdp = 0.0; fltw = lpf ** 3 * 0.1; fltw_d = 1.0 + p['lpf_ramp'] * 0.0001
    fltdmp = min(0.8, 5.0 / (1.0 + p['lpf_resonance'] ** 2 * 20.0) * (0.01 + fltw))
    fltphp = 0.0; flthp = p['hpf_freq'] ** 2 * 0.1; flthp_d = 1.0 + p['hpf_ramp'] * 0.0003
    vib_phase = 0.0; vib_speed = p['vib_speed'] ** 2 * 0.01; vib_amp = p['vib_strength'] * 0.5
    env_stage = 0; env_time = 0; env_vol = 0.0; env_punch = p['env_punch']
    env_len = [int(p['env_attack'] ** 2 * 100000), int(p['env_sustain'] ** 2 * 100000), int(p['env_decay'] ** 2 * 100000)]
    fphase = p['pha_offset'] ** 2 * 1020.0 * (-1 if p['pha_offset'] < 0 else 1)
    fdphase = p['pha_ramp'] ** 2 * (-1 if p['pha_ramp'] < 0 else 1)
    iphase = abs(int(fphase)); ipp = 0; phaser = [0] * PH
    _R.s = 0x1234567; noise = [_frnd(2.0) - 1.0 for _ in range(32)]; rng = _R.s
    phase = 0; period = int(fperiod); have = 0; prev = 0.0
    out = []; wave = int(p['wave'])
    while len(out) < maxn:
        arp_time += 1
        if arp_limit != 0 and arp_time >= arp_limit: arp_limit = 0; fperiod *= arp_mod
        fslide += fdslide; fperiod *= fslide
        if fperiod > fmaxperiod:
            fperiod = fmaxperiod
            if lim > 0: break
        rfp = fperiod
        if vib_amp > 0: vib_phase += vib_speed; rfp = fperiod * (1.0 + math.sin(vib_phase) * vib_amp)
        period = max(8, int(rfp))
        sq_duty = min(0.5, max(0.0, sq_duty + sq_slide))
        env_time += 1
        if env_time > env_len[env_stage]:
            env_time = 0; env_stage += 1
            if env_stage == 3: break
        if env_stage == 0: env_vol = env_time / env_len[0] if env_len[0] else 1.0
        elif env_stage == 1: env_vol = 1.0 + (1.0 - (env_time / env_len[1] if env_len[1] else 1.0)) * 2.0 * env_punch
        else: env_vol = 1.0 - (env_time / env_len[2] if env_len[2] else 1.0)
        fphase += fdphase; iphase = min(PH - 1, abs(int(fphase)))
        ss = 0.0
        for si in range(8):
            phase += 1
            if phase >= period:
                phase %= period
                if wave == 3: _R.s = rng; noise = [_frnd(2.0) - 1.0 for _ in range(32)]; rng = _R.s
            fp = phase / period
            if wave == 0: sample = 0.5 if fp < sq_duty else -0.5
            elif wave == 1: sample = 1.0 - fp * 2
            elif wave == 2: sample = math.sin(fp * 2 * math.pi)
            else: sample = noise[phase * 32 // period]
            pp = fltp; fltw = min(0.1, max(0.0, fltw * fltw_d))
            if lpf != 1.0: fltdp += (sample - fltp) * fltw; fltdp -= fltdp * fltdmp
            else: fltp = sample; fltdp = 0.0
            fltp += fltdp; fltphp += fltp - pp; flthp *= flthp_d; fltphp -= fltphp * flthp; sample = fltphp
            ph = phaser[(ipp - iphase) & (PH - 1)] * (1.0 / 16000.0)
            pv = max(-32768, min(32767, int(sample * 16000.0)))
            phaser[ipp & (PH - 1)] = pv; sample += ph; ipp = (ipp + 1) & (PH - 1)
            ss += sample * env_vol
        ss = max(-1.0, min(1.0, ss / 8 * 2.0))
        if not have: prev = ss; have = 1
        else: have = 0; out.append((prev + ss) * 0.5)
    return out
