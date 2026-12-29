"""Pictures for the icon and the title page, modelled and lit in Blender (on the processor).   blender -b -P scenes.py -- NAME OUT.png WIDTH HEIGHT SAMPLES"""
import bpy, math, sys, random, colorsys
from mathutils import Vector as V, noise
A = sys.argv[sys.argv.index('--') + 1:]; NAME, OUT, W, H, SP = A[0], A[1], int(A[2]), int(A[3]), int(A[4]); random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; C = S.collection
S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = SP; S.cycles.use_denoising = True; S.render.threads_mode = 'FIXED'; S.render.threads = 5; S.render.resolution_x, S.render.resolution_y = W, H; S.render.filepath = OUT; S.view_settings.view_transform = 'Filmic'; S.view_settings.look = 'High Contrast'; S.cycles.max_bounces = 5
def mat(name, col, rough=.6, metal=0, emit=0, vcol=False, sheen=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; n = m.node_tree.nodes; b = n['Principled BSDF']; b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if emit: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = emit
    if vcol:
        a = n.new('ShaderNodeVertexColor'); a.layer_name = 'c'; m.node_tree.links.new(a.outputs[0], b.inputs['Base Color'])
        if emit: m.node_tree.links.new(a.outputs[0], b.inputs['Emission Color'])
    return m
def mesh(name, v, f, m, cols=None, smooth=False):
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new(name, me); C.objects.link(o); me.materials.append(m)
    if cols:
        a = me.color_attributes.new('c', 'FLOAT_COLOR', 'CORNER'); k = 0
        for p, c in zip(me.polygons, cols):
            for _ in p.loop_indices: a.data[k].color = (*c, 1); k += 1
    if smooth: [setattr(p, 'use_smooth', True) for p in me.polygons]
    return o
def lin(h): return tuple(((int(h[i:i+2], 16) / 255) ** 2.2) for i in (0, 2, 4))
def ball(at, r, rot=(0, 0, 0), dark='10131f', light='f4f4f2'):
    g = (1 + 5 ** .5) / 2; ico = [V(p).normalized() for p in [(0, a, b * g) for a in (1, -1) for b in (1, -1)] + [(a, b * g, 0) for a in (1, -1) for b in (1, -1)] + [(b * g, 0, a) for a in (1, -1) for b in (1, -1)]]
    hexs = [(ico[a] + ico[b] + ico[c]).normalized() for a in range(12) for b in range(a) for c in range(b) if min(ico[a].dot(ico[b]), ico[a].dot(ico[c]), ico[b].dot(ico[c])) > .4]
    F = [(n, 2.327, 1) for n in ico] + [(n, 2.267, 0) for n in hexs]; N, M = 360, 180; v = []; ids = []
    for j in range(M + 1):
        for i in range(N):
            t, p = math.pi * j / M, 2 * math.pi * i / N; d = V((math.sin(t) * math.cos(p), math.sin(t) * math.sin(p), math.cos(t))); q = sorted(((d.dot(n) / k, w) for n, k, w in F), reverse=True)[:2]; seam = min(1, (q[0][0] - q[1][0]) / .010); v.append(d * r * (1 - .028 * (1 - seam) ** 2)); ids.append((q[0][1], seam))
    f = []; cs = []; D, L = lin(dark), lin(light)
    for j in range(M):
        for i in range(N): q = (j * N + i, (j + 1) * N + i, (j + 1) * N + (i + 1) % N, j * N + (i + 1) % N); f.append(q); w, s = ids[q[0]]; c = D if w else L; cs.append(tuple(x * (.25 + .75 * min(1, s * 2)) for x in c))
    o = mesh('ball', v, f, mat('ball', (1, 1, 1), .32, vcol=True), cs, True); o.location = at; o.rotation_euler = rot; return o
def grass(x0, x1, y0, y1, n, h=.10, near=None):
    v = []; f = []; cs = []
    for _ in range(n):
        u = random.random() ** 2 if near else random.random(); y = y0 + (y1 - y0) * u; x = random.uniform(x0, x1) * (1 if not near else .25 + .75 * (y - y0) / (y1 - y0)); a = random.random() * 6.28; w = .008 + .006 * random.random(); hh = h * random.uniform(.5, 1.2); bx, by = random.gauss(0, .35) * hh, random.gauss(0, .35) * hh; k = len(v); v += [(x - w * math.cos(a), y - w * math.sin(a), 0), (x + w * math.cos(a), y + w * math.sin(a), 0), (x + bx, y + by, hh)]; f.append((k, k + 1, k + 2)); g = random.uniform(.7, 1.25); st = .82 if int(math.floor(y / 1.6)) % 2 else 1.1; cs.append((.075 * g * st, .26 * g * st, .035 * g * st))
    mesh('blades', v, f, mat('blade', (1, 1, 1), .5, vcol=True), cs)
def ground(w=60):
    v = []; f = []; cs = []; n = 60
    for i in range(n): y = -10 + i * 1.6; k = len(v); v += [(-w, y, 0), (w, y, 0), (w, y + 1.6, 0), (-w, y + 1.6, 0)]; f.append((k, k + 1, k + 2, k + 3)); s = .75 if int(math.floor(y / 1.6 + .001)) % 2 else 1.15; cs.append((.05 * s, .20 * s, .028 * s))
    mesh('ground', v, f, mat('ground', (1, 1, 1), .85, vcol=True), cs)
def stand(y=30, tiers=2, w=46, glow=.25, cols=('c83a46', 'f0f0f4', '3a62c8', 'f0c050', '5a6478', '2a3048')):
    v = []; f = []; cs = []
    def person(x, yy, z, s, c):
        k = len(v); v.extend([(x - s, yy, z), (x + s, yy, z), (x + s * .8, yy, z + s * 2), (x - s * .8, yy, z + s * 2)]); f.append((k, k + 1, k + 2, k + 3)); cs.append(c); k = len(v); q = s * .62; v.extend([(x - q, yy - .02, z + s * 2), (x + q, yy - .02, z + s * 2), (x + q, yy - .02, z + s * 3.3), (x - q, yy - .02, z + s * 3.3)]); f.append((k, k + 1, k + 2, k + 3)); g = random.uniform(.35, 1); cs.append((.62 * g, .36 * g, .24 * g))
    for t in range(tiers):
        for r in range(15):
            yy = y + t * 9 + r * .85; z = 1.6 + t * 9.5 + r * .62; x = -w
            while x < w:
                if random.random() < .93 and abs((x + 200) % 11 - 5.5) > .5: person(x, yy + abs(x) ** 2 * -.004, z + random.uniform(-.08, .12), .36, tuple(q * random.uniform(.5, 1.1) for q in lin(random.choice(cols))))
                x += .86
        k = 1.2 + t * 9.5; mesh('wall%d' % t, [(-w, y + t * 9 - .5, k - 2 if t else 0), (w, y + t * 9 - .5, k - 2 if t else 0), (w, y + t * 9 - .5, k + .9), (-w, y + t * 9 - .5, k + .9)], [(0, 1, 2, 3)], mat('wall%d' % t, lin('26304e'), .6, emit=.12))
    mesh('crowd', v, f, mat('crowd', (1, 1, 1), .9, vcol=True, emit=glow), cs)
    z = 1.2 + tiers * 9.6 + 4; mesh('roof', [(-w, y + 2, z), (w, y + 2, z), (w, y + 24, z + 2), (-w, y + 24, z + 2)], [(0, 1, 2, 3)], mat('roof', lin('141a30'), .7)); return z
def flood(x, y, z, aim, power=5000, s=.42, vis=60):
    for i in range(5):
        for j in range(3):
            bpy.ops.mesh.primitive_uv_sphere_add(radius=s, location=(x + (i - 2) * s * 2.5, y, z + (j - 1) * s * 2.4)); bpy.context.object.data.materials.append(bpy.data.materials.get('lamp') or mat('lamp', (1, .95, .85), emit=vis))
    d = bpy.data.lights.new('f', 'SPOT'); d.energy = power; d.spot_size = 1.5; d.shadow_soft_size = 1.2; d.color = (1, .95, .86); o = bpy.data.objects.new('f', d); C.objects.link(o); o.location = (x, y - 1, z); o.rotation_euler = (V(aim) - o.location).to_track_quat('-Z', 'Y').to_euler()
def light(kind, at, aim, power, col=(1, 1, 1), size=2):
    d = bpy.data.lights.new('l', kind); d.energy = power; d.color = col
    if kind == 'AREA': d.size = size
    elif kind == 'SUN': d.angle = .05
    o = bpy.data.objects.new('l', d); C.objects.link(o); o.location = at; o.rotation_euler = (V(aim) - V(at)).to_track_quat('-Z', 'Y').to_euler()
def sky(lo, hi, k=1):
    w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; n = w.node_tree; t = n.nodes.new('ShaderNodeTexCoord'); s = n.nodes.new('ShaderNodeSeparateXYZ'); r = n.nodes.new('ShaderNodeValToRGB'); n.links.new(t.outputs['Generated'], s.inputs[0]); n.links.new(s.outputs[2], r.inputs[0]); n.links.new(r.outputs[0], n.nodes['Background'].inputs[0]); n.nodes['Background'].inputs[1].default_value = k
    r.color_ramp.elements[0].color = (*lin(lo[0]), 1); r.color_ramp.elements[0].position = 0; r.color_ramp.elements[1].color = (*lin(hi), 1); r.color_ramp.elements[1].position = .75
    for i, c in enumerate(lo[1:]): e = r.color_ramp.elements.new(.12 + .16 * i); e.color = (*lin(c), 1)
def camera(at, aim, lens, dof=None, stop=2.0):
    d = bpy.data.cameras.new('c'); d.lens = lens; o = bpy.data.objects.new('c', d); C.objects.link(o); o.location = at; o.rotation_euler = (V(aim) - V(at)).to_track_quat('-Z', 'Y').to_euler(); S.camera = o
    if dof: d.dof.use_dof = True; d.dof.focus_distance = dof; d.dof.aperture_fstop = stop
def tube(a, b, r, m):
    a, b = V(a), V(b); bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=(b - a).length, location=(a + b) / 2, vertices=20); o = bpy.context.object; o.rotation_euler = (b - a).to_track_quat('Z', 'Y').to_euler(); o.data.materials.append(m); [setattr(p, 'use_smooth', True) for p in o.data.polygons]; return o
def limb(a, b, r0, r1, m):      # a rounded limb
    a, b = V(a), V(b); z = (b - a).normalized(); x = z.orthogonal().normalized(); y = z.cross(x); L = (b - a).length; v = []; f = []; R = [(-r0 * math.cos(t * math.pi / 12), r0 * math.sin(t * math.pi / 12)) for t in range(7)] + [(L + r1 * math.sin(t * math.pi / 12), r1 * math.cos(t * math.pi / 12)) for t in range(7)]; N = 20
    for h, r in R:
        for i in range(N): p = 2 * math.pi * i / N; v.append(a + z * h + (x * math.cos(p) + y * math.sin(p)) * max(r, .001))
    for j in range(len(R) - 1):
        for i in range(N): f.append((j * N + i, j * N + (i + 1) % N, (j + 1) * N + (i + 1) % N, (j + 1) * N + i))
    return mesh('limb', v, f, m, smooth=True)
def net(fn, nu, nv, r, m):      # a net over a surface fn(u, v)
    cu = bpy.data.curves.new('net', 'CURVE'); cu.dimensions = '3D'; cu.bevel_depth = r; cu.bevel_resolution = 1; K = 4
    for a in range(nu + 1):
        s = cu.splines.new('POLY'); s.points.add(nv * K); [setattr(p, 'co', (*fn(a / nu, i / (nv * K)), 1)) for i, p in enumerate(s.points)]
    for a in range(nv + 1):
        s = cu.splines.new('POLY'); s.points.add(nu * K); [setattr(p, 'co', (*fn(i / (nu * K), a / nv), 1)) for i, p in enumerate(s.points)]
    o = bpy.data.objects.new('net', cu); C.objects.link(o); cu.materials.append(m)
def goal(y, w=3.66, h=2.44, bulge=None, cells=(40, 14, 6, .010)):
    m = mat('post', (.9, .9, .92), .3); t = .075; tube((-w, y, 0), (-w, y, h), t, m); tube((w, y, 0), (w, y, h), t, m); tube((-w - t * .4, y, h), (w + t * .4, y, h), t, m); n = mat('net', (.85, .88, .92), .7, emit=.25)
    def back(u, v): p = V((-w + 2 * w * u, y + 1.0 + 1.0 * (1 - v), h * v)); d = (p - V(bulge)).length if bulge else 9; p.y += 1.0 * math.exp(-(d / .75) ** 2); return p
    a, b, c, q = cells; net(back, a, b, q, n); net(lambda u, v: V((-w + 2 * w * u, y + 1.0 * v, h - .02 * v)), a, c, q, n)
    for s in (-1, 1): net(lambda u, v: V((s * w, y + (1.0 + 1.0 * (1 - v)) * u, h * v)), c + 2, b, q, n)
def man(at, k, J, kit=('d02838', 'f4f4f6', 'd02838'), skin='b87850', hair='1a100c', turn=0):      # J: joints; x right, z up
    M = {n: mat(n + str(random.random()), lin(c), .55) for n, c in (('shirt', kit[0]), ('shorts', kit[1]), ('socks', kit[2]), ('skin', skin), ('hair', hair), ('boot', 'f0e040'))}; T = lambda p: V(at) + V((p[0] * math.cos(turn) - p[1] * math.sin(turn), p[0] * math.sin(turn) + p[1] * math.cos(turn), p[2])) * k; L = lambda a, b, r0, r1, m: limb(T(J[a]) if isinstance(a, str) else T(a), T(J[b]) if isinstance(b, str) else T(b), r0 * k, r1 * k, M[m]); mid = lambda a, b, t: tuple(J[a][i] + (J[b][i] - J[a][i]) * t for i in range(3))
    L('hip', 'chest', .145, .20, 'shirt'); L('neck', 'head', .06, .105, 'skin'); limb(T(J['head']) + V((0, .03, .05)) * k, T(J['head']) + V((0, .06, .08)) * k, .108 * k, .10 * k, M['hair'])
    for s in 'lr': L('sh' + s, 'el' + s, .085, .06, 'shirt'); L('el' + s, 'ha' + s, .05, .042, 'skin'); L('hi' + s, mid('hi' + s, 'kn' + s, .62), .125, .115, 'shorts'); L(mid('hi' + s, 'kn' + s, .5), 'kn' + s, .088, .066, 'skin'); L('kn' + s, 'an' + s, .072, .046, 'socks'); L('an' + s, 'to' + s, .052, .045, 'boot')
def confetti(n, box, cols, s=.045):
    v = []; f = []; cs = []
    for _ in range(n):
        p = V([random.uniform(*b) for b in box]); a = V((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0, 1))).normalized(); b = a.orthogonal().normalized(); k = len(v); v += [p - a * s - b * s * .5, p + a * s - b * s * .5, p + a * s + b * s * .5, p - a * s + b * s * .5]; f.append((k, k + 1, k + 2, k + 3)); cs.append(lin(random.choice(cols)))
    mesh('conf', v, f, mat('conf', (1, 1, 1), .4, vcol=True, emit=.5), cs)
NIGHT = (['1c2a58', '141c44'], '060a1c')
if NAME == 'net':      # the ball in the top corner
    sky(*NIGHT, .5); ground(); stand(22, 2, glow=.05); goal(0, bulge=(-2.90, 1.15, 1.72), cells=(20, 7, 3, .017)); ball((-2.90, 1.25, 1.74), .46, (.5, .3, .8)); flood(-9.5, 26, 17.5, (-2, 0, 1), 9000, .5); light('AREA', (-5, -5, 4), (-2.9, 1, 1.7), 900, (1, .93, .82), 2); light('AREA', (1, 3, 4), (-2.9, 1.2, 1.8), 500, (.45, .65, 1), 1); camera((-1.75, -2.6, .95), (-2.80, .8, 1.70), 50, 4.2, 1.4)
elif NAME == 'cup':      # the cup, night of the final
    sky(*NIGHT, .5); ground(); stand(20, 2, glow=.05); G = mat('gold', (1.0, .60, .13), .24, 1); prof = [(0, 0), (.50, 0), (.50, .16), (.42, .20), (.40, .34), (.20, .42), (.12, .60), (.16, .72), (.11, .84), (.20, 1.00), (.46, 1.30), (.60, 1.70), (.64, 2.10), (.67, 2.14), (.62, 2.16), (.56, 1.72), (.40, 1.36), (0, 1.2)]; N = 64
    v = [(r * math.cos(i * 6.2832 / N), r * math.sin(i * 6.2832 / N), z) for r, z in prof for i in range(N)]; f = [(j * N + i, j * N + (i + 1) % N, (j + 1) * N + (i + 1) % N, (j + 1) * N + i) for j in range(len(prof) - 1) for i in range(N)]; o = mesh('cup', v, f, G, smooth=True); mo = o.modifiers.new('s', 'SUBSURF'); mo.levels = mo.render_levels = 2
    for s in (-1, 1): P = [(s * (.58 + .42 * math.sin(t * math.pi / 14)), 0, 1.98 - .92 * t / 14) for t in range(15)]; [limb(P[i], P[i + 1], .05, .05, G) for i in range(14)]
    mesh('b', [(-.6, -.6, -.3), (.6, -.6, -.3), (.6, .6, -.3), (-.6, .6, -.3), (-.6, -.6, 0), (.6, -.6, 0), (.6, .6, 0), (-.6, .6, 0)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (3, 0, 4, 7)], mat('base', lin('181c30'), .25)); confetti(150, ((-1.9, 1.9), (-.9, 1.6), (.1, 2.7)), ('ffd040', 'f04858', 'f4f4f8', '50a0f0', '60d070'), .085); flood(-9, 27, 17.5, (0, 0, 1), 6000); flood(9, 27, 17.5, (0, 0, 1), 6000)
    for n in ('ground', 'crowd', 'wall0', 'wall1'): bpy.data.objects[n].visible_glossy = False
    light('AREA', (-3.2, -3.5, 3.2), (0, 0, 1.2), 520, (1, .90, .74), 2.2); light('AREA', (3.4, -1.2, 1.6), (0, 0, 1.2), 420, (1, .50, .16), 2); light('AREA', (0, -5, -.6), (0, 0, 1.2), 90, (1, .62, .25), 3); light('AREA', (1.5, 3, 4), (0, 0, 1.5), 500, (.6, .75, 1), 1); camera((0, -5.6, 1.0), (0, 0, 1.0), 74, 5.4, .8)
elif NAME == 'volley':      # overhead kick in front of the floodlights
    sky((['e8784a', 'b04868', '5a3478'], '1a1c4c'), 1.0) if False else sky(['ee8a4c', 'c0506c', '5c3680'], '181c50', 1.0); ground(); stand(46, 1, 60, glow=.02); flood(-9.5, 60, 17, (0, 0, 2), 9000, .6); flood(9.5, 60, 17, (0, 0, 2), 9000, .6)
    J = dict(hip=(0, 0, 1.75), chest=(.42, 0, 1.92), neck=(.56, 0, 1.98), head=(.70, -.06, 2.20), shl=(.44, -.2, 1.95), shr=(.44, .2, 1.95), ell=(.70, -.36, 1.68), hal=(.92, -.44, 1.46), elr=(.62, .44, 1.76), har=(.82, .60, 1.56), hil=(-.05, -.1, 1.74), hir=(-.05, .1, 1.74), knl=(-.38, -.14, 2.06), anl=(-.40, -.16, 2.50), tol=(-.52, -.16, 2.66), knr=(-.48, .12, 1.72), anr=(-.84, .12, 1.56), tor=(-1.0, .12, 1.66))
    man((.1, 0, -.35), 1.0, J, ('e03040', 'f6f6f8', 'e03040')); ball((-.60, -.14, 2.72), .235, (.3, .2, .4)); light('AREA', (-3, -5, 4), (0, 0, 1.6), 420, (1, .88, .76), 1.2); light('SUN', (6, 10, 5), (0, 0, 1), 5, (1, .6, .35)); camera((-.05, -5.4, .55), (0, 0, 1.92), 94, 5.4, 1.4)
elif NAME == 'strike':      # the boot meets the ball
    sky(['ee8a4c', 'c0506c', '5c3680'], '181c50', 1.0); ground(); grass(-3, 3, -1.6, 7, 60000, .07); stand(30, 1, 50, glow=.03); flood(-4.4, 40, 10.6, (0, 0, 0), 9000, .42); ball((-.16, 0, .30), .29, (.4, .6, .2)); M = lambda h, r=.4: mat(h, lin(h), r)
    def egg(at, size, rot, m):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=1, location=at, segments=40, ring_count=24); o = bpy.context.object; o.scale = size; o.rotation_euler = rot; o.data.materials.append(m); [setattr(p, 'use_smooth', True) for p in o.data.polygons]; return o
    Y, K, WT, RD = M('ffd21c', .3), M('20202c'), M('f6f6fa'), M('d82434', .8); t = -.42; dx, dz = math.cos(t), -math.sin(t); at = lambda u, h, y=0: (.20 + u * dx - h * dz * -1 * -1, y + .02, .13 + u * dz + h * dx)      # along the foot from the toe, and up from it
    egg(at(.15, .035), (.185, .080, .070), (0, t, 0), Y); egg(at(.36, .085), (.165, .082, .105), (0, t, 0), Y); egg(at(.49, .10), (.085, .078, .115), (0, t, 0), Y); limb(at(.05, -.022), at(.52, -.012), .034, .040, K); [limb(at(u, -.04), at(u, -.085), .017, .012, WT) for u in (.08, .19, .42, .52)]
    [limb(at(u, .10 + u * .20, -.050), at(u + .05, .125 + u * .20, .03), .011, .011, WT) for u in (.17, .23, .29)]; [limb(at(u, .055, -.081), at(u + .05, .165, -.078), .013, .013, K) for u in (.32, .38)]; limb(at(.46, .20), at(.52, .27), .092, .094, WT); limb(at(.52, .27), at(.62, .95), .092, .14, RD); light('AREA', (-2.5, -3.5, 2.5), (0, 0, .2), 170, (1, .9, .78), 1); light('SUN', (5, 9, 3.2), (0, 0, 0), 6, (1, .58, .3)); camera((-.05, -2.3, .34), (.06, 0, .42), 62, 2.3, 1.2)
elif NAME == 'title':      # an evening before the match: sky above for the name, grass below for the menu
    sky(['f08c50', 'd0566c', '6c3c88'], '1c2460', 1.0); ground(); grass(-7, 7, -3.4, 9, 90000, .06, near=1); stand(20, 2, 60, glow=.10); bpy.data.objects.remove(bpy.data.objects['roof']); goal(10.5); ball((1.18, -.9, .40), .40, (.45, .2, .3)); w = mat('line', (.85, .9, .84), .8); mesh('l', [(-30, 10.38, .012), (30, 10.38, .012), (30, 10.52, .012), (-30, 10.52, .012)], [(0, 1, 2, 3)], w); mesh('l2', [(-9, 5, .012), (9, 5, .012), (9, 5.14, .012), (-9, 5.14, .012)], [(0, 1, 2, 3)], w); P_ = mat('pole', lin('202440'), .5)
    for x in (-15.5, 15.5): flood(x, 42, 24.4, (0, 2, 0), 15000, .5, 40); tube((x, 43, 0), (x, 43, 23), .35, P_)
    light('AREA', (-4, -5, 4), (1.1, -.9, .3), 300, (1, .90, .76), 1.5); light('SUN', (9, 14, 5), (0, 0, 0), 3, (1, .6, .35)); camera((0, -5.4, 1.25), (0, 4, 2.35), 29, 4.9, 2.2)
bpy.ops.render.render(write_still=True)
