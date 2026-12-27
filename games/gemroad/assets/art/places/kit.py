"""Places in three dimensions: the ground, what grows and stands on it, water, sky and haze, lit by one sun and rendered by Blender (Cycles, processor only).
Coordinates in metres: x right, y away from us, z up; we stand 8 m above the ground, and one pixel of the finished 128 x 128 picture is 1/137 of the distance."""
import bpy, numpy as np, math, os, sys, ctypes
SP = os.environ['SP']; Lb = ctypes.CDLL(SP + '/bl/noise.so'); TAU = math.tau; EYE = 8.; FP = 137.; HZ = 62.
fp = lambda a: a.ctypes.data_as(ctypes.POINTER(ctypes.c_float)); f32 = lambda a: np.ascontiguousarray(a, np.float32)
def fbm(x, y, z=0., oct=6, gain=.5, seed=0, kind=0):
    x, y, z = np.broadcast_arrays(np.asarray(x, float) + seed * 13.7, np.asarray(y, float) - seed * 7.3, np.asarray(z, float) + seed * 3.1); sh = x.shape; a, b, c = f32(x.ravel()), f32(y.ravel()), f32(z.ravel()); o = np.zeros(a.size, np.float32); Lb.fbm(a.size, fp(a), fp(b), fp(c), fp(o), oct, ctypes.c_float(gain), kind); return o.reshape(sh).astype(float)
ridge = lambda x, y, oct=7, gain=.52, seed=0: fbm(x, y, 0., oct, gain, seed, 1)
lin = lambda c: np.where(np.asarray(c, float) / 255 <= .04045, np.asarray(c, float) / 255 / 12.92, ((np.asarray(c, float) / 255 + .055) / 1.055) ** 2.4)
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((np.asarray(x, float) - a) / (b - a), 0, 1))
def mix(a, b, t): t = np.asarray(t, float); t = t[..., None] if t.ndim else t; return np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t
nrm = lambda v: np.asarray(v, float) / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)
def ramp(t, S): return np.stack([np.interp(t, [s[0] for s in S], [s[1][k] for s in S]) for k in range(3)], -1)
# ---------------------------------------------------------------- shapes
class Shape:
    def __init__(s): s.V = []; s.F = []; s.C = []; s.M = []; s.S = []; s.n = 0
    def add(s, v, f, c, mat=0, smooth=1):
        v = np.asarray(v, float).reshape(-1, 3); f = np.asarray(f, int); f = np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]]) if f.shape[1] == 4 else f; c = np.asarray(c, float); c = np.broadcast_to(c, (len(v), 3)) if c.ndim == 1 else c; s.V.append(v); s.F.append(f + s.n); s.C.append(c); s.M.append(np.full(len(f), mat)); s.S.append(np.full(len(f), smooth)); s.n += len(v); return s
    def join(s, o, at=(0, 0, 0), rot=0., k=1.):
        c, n = math.cos(rot), math.sin(rot); R = np.array([[c, n, 0], [-n, c, 0], [0, 0, 1]])
        for i in range(len(o.V)): s.V.append(o.V[i] * k @ R + np.asarray(at, float)); s.F.append(o.F[i] + s.n); s.C.append(o.C[i]); s.M.append(o.M[i]); s.S.append(o.S[i])
        s.n += o.n; return s
    def box(s, x, y, z, w, d, h, c, rot=0., mat=0, top=1.):
        """standing at z; top: how wide it still is at the top"""
        w, d = w / 2, d / 2; v = np.array([(-w, -d, 0), (w, -d, 0), (w, d, 0), (-w, d, 0), (-w * top, -d * top, h), (w * top, -d * top, h), (w * top, d * top, h), (-w * top, d * top, h)], float); a, b = math.cos(rot), math.sin(rot); v = np.stack([v[:, 0] * a - v[:, 1] * b + x, v[:, 0] * b + v[:, 1] * a + y, v[:, 2] + z], -1); F = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        for f in F: s.add(v[list(f)], [(0, 1, 2, 3)], c, mat, 0)
        return s
    def roof(s, x, y, z, w, d, h, c, rot=0., over=.3, wall=None, mat=0):
        """a gabled roof, the ridge along w"""
        a, b = math.cos(rot), math.sin(rot); T = lambda P: np.stack([np.array(P)[:, 0] * a - np.array(P)[:, 1] * b + x, np.array(P)[:, 0] * b + np.array(P)[:, 1] * a + y, np.array(P)[:, 2] + z], -1); W, D = w / 2 + over, d / 2 + over; dz = -h * over / (d / 2)
        s.add(T([(-W, -D, dz), (W, -D, dz), (W, 0, h), (-W, 0, h)]), [(0, 1, 2, 3)], c, mat, 0); s.add(T([(W, D, dz), (-W, D, dz), (-W, 0, h), (W, 0, h)]), [(0, 1, 2, 3)], np.asarray(c) * .92, mat, 0)
        for k in (-1, 1): s.add(T([(k * w / 2, -d / 2, 0), (k * w / 2, d / 2, 0), (k * w / 2, 0, h)]), [(0, 1, 2)], c if wall is None else wall, 0, 0)
        return s
    def turn(s, P, c, at=(0, 0, 0), n=28, mat=0, smooth=1, wob=0., seed=0, sq=1.):
        """a profile (radius, height) turned about the upright; c one colour or one for each point"""
        P = np.asarray(P, float); m = len(P); a = np.arange(n) / n * TAU; r = P[:, 0][:, None] * np.ones(n); 
        if wob: r = r * (1 + wob * fbm(np.cos(a)[None] * 2, np.sin(a)[None] * 2, P[:, 1][:, None] * .5, 4, .5, seed))
        v = np.stack([r * np.cos(a) + at[0], r * np.sin(a) * sq + at[1], P[:, 1][:, None] * np.ones(n) + at[2]], -1).reshape(-1, 3); i = np.arange(m - 1)[:, None] * n; j = np.arange(n)[None]; f = np.stack([i + j, i + (j + 1) % n, i + n + (j + 1) % n, i + n + j], -1).reshape(-1, 4); c = np.asarray(c, float); c = np.repeat(c, n, 0) if c.ndim == 2 else c; return s.add(v, f, c, mat, smooth)
    def tube(s, P, r, c, n=8, mat=0):
        P = np.asarray(P, float); r = np.broadcast_to(np.asarray(r, float), (len(P),)); T = nrm(np.gradient(P, axis=0)); U = nrm(np.cross(T, np.where(np.abs(T[:, 2:]) > .95, [[1., 0, 0]], [[0, 0, 1.]]))); W = np.cross(T, U); a = np.arange(n) / n * TAU; v = P[:, None] + r[:, None, None] * (np.cos(a)[None, :, None] * U[:, None] + np.sin(a)[None, :, None] * W[:, None]); i = np.arange(len(P) - 1)[:, None] * n; j = np.arange(n)[None]; f = np.stack([i + j, i + (j + 1) % n, i + n + (j + 1) % n, i + n + j], -1).reshape(-1, 4); c = np.asarray(c, float); c = np.repeat(c, n, 0) if c.ndim == 2 else c; return s.add(v.reshape(-1, 3), f, c, mat)
    def lump(s, at, r, c, amp=.25, seed=0, sub=3, mat=0, freq=1.1, flat_=0, oct=4, c2=None):
        """a stone, or anything rounded and uneven"""
        v, f = ico(sub); r = np.broadcast_to(np.asarray(r, float), (3,)); d = 1 + amp * fbm(v[:, 0] * freq, v[:, 1] * freq, v[:, 2] * freq, oct, .55, seed) * 2; c = np.asarray(c, float); cc = c if c2 is None else mix(np.broadcast_to(c, v.shape), c2, ss(.2, .75, v[:, 2] + fbm(v[:, 0] * 3, v[:, 1] * 3, v[:, 2] * 3, 3, .5, seed + 5))); return s.add(v * d[:, None] * r + np.asarray(at, float), f, cc, mat, 0 if flat_ else 1)
    def leaves(s, P, size, c, N=None, seed=0, mat=1, long=1.6, spread=.35):
        """small leaves, one at each point, turned every way or roughly along N; c a list of shades"""
        rn = np.random.default_rng(seed); P = np.asarray(P, float).reshape(-1, 3); n = len(P); d = nrm(rn.normal(size=(n, 3))) if N is None else nrm(np.asarray(N, float) + rn.normal(size=(n, 3)) * spread); u = nrm(np.cross(d, nrm(rn.normal(size=(n, 3))))); z = (np.asarray(size) * rn.uniform(.7, 1.3, n))[:, None]; v = np.stack([P - d * z * long * .5, P + u * z * .5, P + d * z * long * .5, P - u * z * .5], 1).reshape(-1, 3); C = np.asarray(c, float)[rn.integers(0, len(c), n)] * rn.uniform(.8, 1.2, (n, 1)); return s.add(v, np.arange(n * 4).reshape(-1, 4), np.repeat(C, 4, 0), mat, 0)
    def make(s, name='o', link=1):
        V, F, C, M, S = [np.concatenate(q) for q in (s.V, s.F, s.C, s.M, s.S)]; me = bpy.data.meshes.new(name); me.vertices.add(len(V)); me.vertices.foreach_set('co', f32(V).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 3, dtype=np.int32)); me.polygons.foreach_set('use_smooth', S.astype(bool)); [me.materials.append(m) for m in MATS]; me.polygons.foreach_set('material_index', M.astype(np.int32)); at = me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT'); at.data.foreach_set('color', f32(np.column_stack([lin(np.clip(C, 0, 255)), np.ones(len(C))])).ravel()); me.update(); me.validate(); o = bpy.data.objects.new(name, me); link and bpy.context.collection.objects.link(o); return o
_I = {}
def ico(k):
    if k in _I: return _I[k]
    import bmesh; b = bmesh.new(); bmesh.ops.create_icosphere(b, subdivisions=k, radius=1); b.verts.ensure_lookup_table(); _I[k] = (np.array([v.co[:] for v in b.verts]), np.array([[v.index for v in f.verts] for f in b.faces])); b.free(); return _I[k]
def scatter(O, P, size, rot=None, seed=0):
    """many of the same few things: each point gets one of O, turned and sized"""
    P = np.asarray(P, float).reshape(-1, 3); rn = np.random.default_rng(seed); n = len(P); size = np.broadcast_to(np.asarray(size, float), (n,)); rot = rn.uniform(0, TAU, n) if rot is None else np.broadcast_to(np.asarray(rot, float), (n,)); w = rn.integers(0, len(O), n)
    for i, o in enumerate(O):
        m = w == i
        if not m.any(): continue
        a = rot[m][:, None] + np.arange(4) * TAU / 4 + TAU / 8 * 5; r = size[m][:, None] / math.sqrt(2); v = np.stack([P[m][:, None, 0] + r * np.cos(a), P[m][:, None, 1] + r * np.sin(a), P[m][:, None, 2] * np.ones(4)], -1).reshape(-1, 3); me = bpy.data.meshes.new('pts'); me.from_pydata(v.tolist(), [], np.arange(len(v)).reshape(-1, 4).tolist()); h = bpy.data.objects.new('pts', me); bpy.context.collection.objects.link(h); c = o.copy(); bpy.context.collection.objects.link(c); c.parent = h; h.instance_type = 'FACES'; h.use_instance_faces_scale = True; h.show_instancer_for_render = False
# ---------------------------------------------------------------- what things are made of.  0 plain, 1 leaf, 2 gold, 3 rock, 4 light, 5 glass, 6 water
MATS = []; FOG = dict(k=.0006, near=(200, 210, 230), sun=(255, 220, 180), h=400., dirx=0.)
def materials():
    MATS.clear()
    for name in ('plain', 'leaf', 'gold', 'rock', 'light', 'glass', 'water', 'ground'):
        m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; N = t.nodes; L = t.links; N.clear(); out = N.new('ShaderNodeOutputMaterial'); col = N.new('ShaderNodeVertexColor'); col.layer_name = 'Col'; p = N.new('ShaderNodeBsdfPrincipled'); L.new(col.outputs[0], p.inputs['Base Color']); p.inputs['Roughness'].default_value = dict(plain=.75, leaf=.55, gold=.22, rock=.85, light=1, glass=.04, water=.04, ground=.95)[name]; p.inputs['Specular IOR Level'].default_value = .5 if name in ('water', 'glass', 'leaf', 'gold') else .2; sh = p.outputs[0]
        if name == 'gold': p.inputs['Metallic'].default_value = .85
        if name == 'glass': p.inputs['Coat Weight'].default_value = 1; p.inputs['Emission Strength'].default_value = .25; L.new(col.outputs[0], p.inputs['Emission Color'])
        if name == 'leaf': tr = N.new('ShaderNodeBsdfTranslucent'); L.new(col.outputs[0], tr.inputs[0]); mx = N.new('ShaderNodeMixShader'); mx.inputs[0].default_value = .35; L.new(sh, mx.inputs[1]); L.new(tr.outputs[0], mx.inputs[2]); sh = mx.outputs[0]
        if name == 'light': e = N.new('ShaderNodeEmission'); L.new(col.outputs[0], e.inputs[0]); e.inputs[1].default_value = 4; sh = e.outputs[0]
        if name in ('rock', 'ground', 'water'):
            g = N.new('ShaderNodeTexCoord'); q = N.new('ShaderNodeTexNoise'); q.inputs['Detail'].default_value = 6 if name != 'water' else 3; q.inputs['Scale'].default_value = dict(rock=.9, ground=1.7, water=.55)[name]; mp = N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (1, 2.6, 1) if name == 'water' else (1, 1, 1); L.new(g.outputs['Object'], mp.inputs[0]); L.new(mp.outputs[0], q.inputs['Vector']); b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = dict(rock=.6, ground=.45, water=WAVE[0])[name]; b.inputs['Distance'].default_value = dict(rock=.5, ground=.25, water=.35)[name]; L.new(q.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
        # the air: things pale with distance, more so low down, warmer towards the sun
        cd = N.new('ShaderNodeCameraData'); ge = N.new('ShaderNodeNewGeometry'); sx = N.new('ShaderNodeSeparateXYZ'); L.new(ge.outputs['Position'], sx.inputs[0])
        def ma(op, a, b=None): n = N.new('ShaderNodeMath'); n.operation = op; [L.new(v, n.inputs[i]) if hasattr(v, 'is_output') else setattr(n.inputs[i], 'default_value', v) for i, v in enumerate((a, b)) if v is not None]; return n.outputs[0]
        hz = ma('EXPONENT', ma('MULTIPLY', ma('MAXIMUM', sx.outputs[2], 0.), -1 / FOG['h'])); f = ma('SUBTRACT', 1., ma('EXPONENT', ma('MULTIPLY', ma('MULTIPLY', cd.outputs['View Distance'], -FOG['k']), hz))); az = ma('DIVIDE', sx.outputs[0], ma('MAXIMUM', sx.outputs[1], 1.)); w = ma('EXPONENT', ma('MULTIPLY', ma('POWER', ma('ABSOLUTE', ma('SUBTRACT', az, FOG['dirx'])), 1.3), -4.5)); mc = N.new('ShaderNodeMixRGB'); L.new(w, mc.inputs[0]); mc.inputs[1].default_value = (*lin(FOG['near']), 1); mc.inputs[2].default_value = (*lin(FOG['sun']), 1); em = N.new('ShaderNodeEmission'); L.new(mc.outputs[0], em.inputs[0]); mf = N.new('ShaderNodeMixShader'); L.new(f, mf.inputs[0]); L.new(sh, mf.inputs[1]); L.new(em.outputs[0], mf.inputs[2]); L.new(mf.outputs[0], out.inputs[0]); MATS.append(m)
WAVE = [.25]
# ---------------------------------------------------------------- the ground
def rays(px, py): px, py = np.asarray(px, float), np.asarray(py, float); return (px - 64) / FP, -(py - HZ) / FP
def touch(h, px, py):
    """where the line of sight through a pixel meets the ground"""
    a, b = rays(px, py); T = np.geomspace(8, 900, 1500); X = a[:, None] * T; Y = np.broadcast_to(T, X.shape); Z = EYE + b[:, None] * T; d = Z - h(X, Y); i = np.argmax(d < 0, 1); t = T[i]; return np.stack([a * t, t, EYE + b * t], -1)
def ground(h, colour, road=None, mat=7, nu=760, nv=900, far=5200.):
    """h(x, y) the height, colour(x, y, z, steep, road) its shade; road: how near the middle of the road, 0 beside it"""
    Y = np.geomspace(9, far, nv)[:, None] * np.ones(nu); X = np.linspace(-.66, .66, nu)[None] * Y; Z = h(X, Y); P = np.stack([X, Y, Z], -1); N = nrm(np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0))); r = np.zeros_like(X) if road is None else road(X, Y); C = colour(X, Y, Z, 1 - np.abs(N[..., 2]), r); i = np.arange(nv - 1)[:, None] * nu; j = np.arange(nu - 1)[None]; f = np.stack([i + j, i + j + 1, i + nu + j + 1, i + nu + j], -1).reshape(-1, 4); s = Shape(); s.add(P.reshape(-1, 3), f, C.reshape(-1, 3), mat); return s.make('ground')
def water(z, c, y0=9., y1=5200., mat=6): s = Shape(); s.add([(-.7 * y0, y0, z), (.7 * y0, y0, z), (.7 * y1, y1, z), (-.7 * y1, y1, z)], [(0, 1, 2, 3)], c, mat); return s.make('water')
def curve(P, n=24):
    P = [np.array(p, float) for p in P]; Q = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; o = []
    for i in range(1, len(Q) - 2):
        for k in range(n): t = k / n; a, b, c, d = Q[i - 1:i + 3]; o.append(.5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (-a + 3 * b - 3 * c + d) * t ** 3))
    return np.array(o + [P[-1]])
def road_of(h, nodes, w=1.7, seed=3):
    Q = curve(nodes); W = touch(h, Q[:, 0], Q[:, 1]); 
    from mathutils.kdtree import KDTree
    D = W[np.r_[True, np.linalg.norm(np.diff(W, axis=0), axis=1) > 1e-3]]; T = [D[0]]; 
    for a, b in zip(D, D[1:]): n = max(1, int(np.linalg.norm(b - a) / .25)); T += [a + (b - a) * (k + 1) / n for k in range(n)]
    T = np.array(T)
    def dist(X, Y):
        o = np.full(X.shape, 99.); m = (Y < T[:, 1].max() + 8) & (np.abs(X) < np.abs(T[:, 0]).max() + 8); x, y = X[m], Y[m]; q = np.full(x.size, 99.); step = 20000
        S = T[::2]
        for i in range(0, x.size, step): q[i:i + step] = np.sqrt(((x[i:i + step, None] - S[None, :, 0]) ** 2 + (y[i:i + step, None] - S[None, :, 1]) ** 2).min(1))
        o[m] = q; return o
    def r(X, Y): d = dist(X, Y) + fbm(X * .9, Y * .9, 0, 4, .55, seed) * .9; return ss(w * 1.15, w * .75, d)
    r.dist = dist; r.pts = T; r.w = w; return r
def spread(n, seed, y0=11, y1=300, side=.62, keep=None, h=None, dense=None):
    """places for things to grow, as many on every bit of the picture near or far; keep(x, y) says where they may"""
    rn = np.random.default_rng(seed); u = rn.random(n); y = 1 / (1 / y0 + (1 / y1 - 1 / y0) * u) if dense is None else y0 * (y1 / y0) ** (u ** dense); x = rn.uniform(-side, side, n) * y; m = np.ones(n, bool) if keep is None else np.asarray(keep(x, y)) > rn.random(n); x, y = x[m], y[m]; return np.stack([x, y, h(x, y) if h else 0 * x], -1)
# ---------------------------------------------------------------- the sky, as light all round us
def sky(stops, sun, glow=((255, 236, 200), .9, 14.), disc=None, cloud=None, extra=None, below=None, W=4096):
    """stops: (degrees up, colour) from the horizon; sun (degrees right, degrees up); disc (colour, radius in degrees, strength); cloud dict(cov, base, top, scale, thick, lit, dark, at)"""
    H_ = W // 2; az = (np.arange(W) + .5) / W * 360 - 90; az = (az + 180) % 360 - 180; el = 90 - (np.arange(H_) + .5) / H_ * 180; A, E = np.meshgrid(np.radians(az), np.radians(el)); D = np.stack([np.sin(A) * np.cos(E), np.cos(A) * np.cos(E), np.sin(E)], -1); sa, se = np.radians(sun); S = np.array([math.sin(sa) * math.cos(se), math.cos(sa) * math.cos(se), math.sin(se)]); C = ramp(np.degrees(np.maximum(E, 0)), [(a, lin(c)) for a, c in stops]); g = np.degrees(np.arccos(np.clip(D @ S, -1, 1)))
    if glow: C = C + lin(glow[0]) * (glow[1] * (.6 * np.exp(-g / glow[2]) + .4 * np.exp(-(g / (glow[2] * .35)) ** 1.2)))[..., None]
    if extra: C = extra(C, D, np.degrees(A), np.degrees(E), g)
    if disc: C = C + lin(disc[0]) * (disc[2] * ss(disc[1] * 1.08, disc[1] * .92, g))[..., None] if not callable(disc) else disc(C, D, np.degrees(A), np.degrees(E), g)
    for c in ([cloud] if isinstance(cloud, dict) else cloud or []):
        m = (np.degrees(E) > .5) & (np.degrees(E) < 48) & (np.abs(np.degrees(A)) < 42); d = f32(D[m]); al = np.zeros(len(d), np.float32); li = al.copy(); s_ = f32(S if S[2] > .02 else np.array([S[0], S[1], .05])); F = ctypes.c_float; Lb.clouds(len(d), fp(d), F(c['base']), F(c['top']), F(c['cov'] - .05), F(c['scale'] * .5), F(c.get('thick', .032)), fp(s_), F(c.get('at', 0) * 1000.), F(c.get('at', 0) * 377.), fp(al), fp(li)); al = al * ss(.5, 5, np.degrees(E[m])) * c.get('k', 1.); li = np.clip(li * c.get('gain', 1.5), 0, 1); li = li + (ss(0, .75, al) * .0 + (.62 - li) * .55) * (S[2] < .30); q = mix(lin(c['dark']), lin(c['lit']), li); q = q + lin(c['lit']) * (np.exp(-g[m] / 12) * .22 * al)[:, None]; C[m] = C[m] * (1 - al[:, None]) + q * al[:, None]
    lo = lin(below) if below is not None else C[H_ // 2 - 1].mean(0) * .5; C[np.degrees(E) < 0] = lo; im = bpy.data.images.new('sky', W, H_, float_buffer=True); im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(f32(np.dstack([C, np.ones(C.shape[:2])])[::-1]).ravel()); w = bpy.data.worlds.new('w'); bpy.context.scene.world = w; w.use_nodes = True; T = w.node_tree; e = T.nodes.new('ShaderNodeTexEnvironment'); e.image = im; T.links.new(e.outputs[0], T.nodes['Background'].inputs[0]); T.nodes['Background'].inputs[1].default_value = 1.; return S
def sun(S, colour, power, size=1.5):
    from mathutils import Vector
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = power; l.color = lin(colour); l.angle = math.radians(size); o = bpy.data.objects.new('sun', l); bpy.context.collection.objects.link(o); o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector([-float(q) for q in S]).to_track_quat('-Z', 'Y')
def lamp(at, colour, power, r=.3): l = bpy.data.lights.new('lamp', 'POINT'); l.energy = power; l.color = lin(colour); l.shadow_soft_size = r; o = bpy.data.objects.new('lamp', l); bpy.context.collection.objects.link(o); o.location = [float(q) for q in at]
def begin(fog): [bpy.data.batch_remove(list(c)) for c in (bpy.data.objects, bpy.data.meshes, bpy.data.materials, bpy.data.lights, bpy.data.images, bpy.data.worlds)]; FOG.update(fog); WAVE[0] = fog.get('wave', .25); materials(); [setattr(o, '_', 0) for o in ()]
def shoot(out, res=512, spp=64, threads=8):
    s = bpy.context.scene; c = bpy.data.cameras.new('c'); c.sensor_width = 36; c.lens = FP / 128 * 36; c.shift_y = (HZ - 64) / 128; c.clip_end = 20000; c.clip_start = 1; o = bpy.data.objects.new('c', c); s.collection.objects.link(o); o.location = (0, 0, EYE); o.rotation_euler = (math.pi / 2, 0, 0); s.camera = o; s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.render.threads_mode = 'FIXED'; s.render.threads = threads; s.render.resolution_x = s.render.resolution_y = res; s.render.resolution_percentage = 100; s.cycles.samples = spp; s.cycles.use_adaptive_sampling = True; s.cycles.use_denoising = True; s.cycles.denoiser = 'OPENIMAGEDENOISE'; s.cycles.max_bounces = 6; s.cycles.transparent_max_bounces = 4; s.cycles.sample_clamp_indirect = 4; s.view_settings.view_transform = 'Raw'; s.render.image_settings.file_format = 'OPEN_EXR'; s.render.image_settings.color_depth = '32'; s.render.filepath = out + '.exr'; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(out + '.exr'); a = np.zeros(res * res * 4, np.float32); im.pixels.foreach_get(a); np.save(out + '.npy', a.reshape(res, res, 4)[::-1, :, :3]); os.remove(out + '.exr')
