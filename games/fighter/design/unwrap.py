# in Blender (which has no numpy here): unwrap the thinned parts together
import bpy, sys, bmesh, pickle
from mathutils import kdtree, Vector
a = sys.argv[sys.argv.index('--') + 1:]; d = pickle.load(open(a[0], 'rb')); n = len(d['parts'])
bpy.ops.wm.read_factory_settings(use_empty=True); CV, CT, part = d['low']
m = bpy.data.meshes.new('all'); m.from_pydata(CV, [], CT); m.update(); o = bpy.data.objects.new('all', m); bpy.context.collection.objects.link(o)
m.uv_layers.new(name='uv'); o.select_set(True); bpy.context.view_layer.objects.active = o
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=1.3, island_margin=0.0, area_weight=0.3, scale_to_bounds=False)
bpy.ops.object.mode_set(mode='OBJECT')
# bigger pieces of picture for faces and hands
trees = []
for V, T, K, dens in d['parts']:
    t = kdtree.KDTree(len(V)); [t.insert(v, j) for j, v in enumerate(V)]; t.balance(); trees.append(t)
bm = bmesh.new(); bm.from_mesh(m); uvl = bm.loops.layers.uv[0]; bm.faces.ensure_lookup_table(); seen = set(); ni = 0
for f in bm.faces:
    if f.index in seen: continue
    st = [f]; seen.add(f.index); isl = []; ni += 1
    while st:
        g = st.pop(); isl.append(g)
        for l in g.loops:
            for l2 in l.edge.link_loops:
                g2 = l2.face
                if g2.index in seen: continue
                if (l[uvl].uv - l2.link_loop_next[uvl].uv).length < 1e-5 and (l.link_loop_next[uvl].uv - l2[uvl].uv).length < 1e-5: seen.add(g2.index); st.append(g2)
    a3 = sum(g.calc_area() for g in isl); 
    def ua(g): p = [l[uvl].uv for l in g.loops]; return abs((p[1] - p[0]).cross(p[2] - p[0])) / 2
    a2 = sum(ua(g) for g in isl) + 1e-12; k = sum(d['parts'][part[g.index]][2][trees[part[g.index]].find(g.calc_center_median())[1]] for g in isl) / len(isl)
    s = (a3 / a2) ** .5 * max(.5, k) ** .5
    for g in isl:
        for l in g.loops: l[uvl].uv *= s
bm.to_mesh(m); bm.free(); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT')
bpy.ops.uv.pack_islands(rotate=True, margin=0.008); bpy.ops.object.mode_set(mode='OBJECT')
UV = [[list(m.uv_layers[0].data[l].uv) for l in p.loop_indices] for p in m.polygons]
pickle.dump(dict(V=[list(v.co) for v in m.vertices], T=[list(p.vertices) for p in m.polygons], UV=UV, P=part), open(a[1], 'wb')); print('THIN OK', len(part), 'faces', ni, 'pieces')
