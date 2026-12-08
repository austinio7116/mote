#!/usr/bin/env python3
"""Boostball asset authoring — writes the EDITABLE sources that `mote bake` turns
into src/*.h. Everything here can also be opened and touched up in Mote Studio.

  car*.obj/.mtl/.rig  four car bodies (striker, bruiser, dart, hammer): body /
                trim / decal / 4 wheels, one shared hitbox
  puck.obj      ice puck
                                (+Z fwd, +Y up, metres, origin on the ground)
  ball.png      equirectangular ball texture
  crowd_b/o/n.png  stand crowds (blue end / orange end / neutral); the top half
                is the seated frame, the bottom half the cheering frame
  ads.png       kickboard advert strips (four 16 px rows)
  glass.png     faint glass streaks for the upper walls
  net.png       goal net (transparent holes)
  glow.png      soft white glow; glows.png in 8 colours (warm, orange, blue, hot, green, purple, gold, pink) (additive)
  puff.png      smoke puff (alpha)
  marker.png    team arrow over other cars (2 frames: blue / orange)
  logo.png      title logo
  ../icon.png   60x60 launcher icon

Re-run after changing anything, then `mote bake games/boostball`.
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(HERE, "..", "..", "..", "assets", "ui-font", "Audiowide.ttf")
BLUE = (50, 120, 255); ORANGE = (255, 130, 30)

def P(name): return os.path.join(HERE, name)
def font(sz): return ImageFont.truetype(FONT, sz)

# =========================================================================== car
V = []; FACES = []; _cur = {"obj": None, "mtl": None}

def vert(x, y, z): V.append((x, y, z)); return len(V)
def obj(name): _cur["obj"] = name
def mtl(name): _cur["mtl"] = name
def tri(a, b, c): FACES.append([_cur["obj"], _cur["mtl"], a, b, c])
def quad(a, b, c, d): tri(a, b, c); tri(a, c, d)

def _cross(A, B, C):
    ux,uy,uz=B[0]-A[0],B[1]-A[1],B[2]-A[2]; vx,vy,vz=C[0]-A[0],C[1]-A[1],C[2]-A[2]
    return (uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx)

def orient(start, cx, cy, cz):
    """Flip triangles so every normal points away from (cx,cy,cz)."""
    for k in range(start, len(FACES)):
        a,b,c = FACES[k][2:]; A,B,C = V[a-1],V[b-1],V[c-1]
        n = _cross(A,B,C); fx=(A[0]+B[0]+C[0])/3; fy=(A[1]+B[1]+C[1])/3; fz=(A[2]+B[2]+C[2])/3
        if n[0]*(fx-cx)+n[1]*(fy-cy)+n[2]*(fz-cz) < 0: FACES[k][3],FACES[k][4]=c,b

def orient_dir(start, d):
    """Flip triangles so every normal has a positive component along d."""
    for k in range(start, len(FACES)):
        a,b,c = FACES[k][2:]; n = _cross(V[a-1],V[b-1],V[c-1])
        if n[0]*d[0]+n[1]*d[1]+n[2]*d[2] < 0: FACES[k][3],FACES[k][4]=c,b

def box(cx, cy, cz, hx, hy, hz, bottom=True):
    s=len(FACES); x0,x1=cx-hx,cx+hx; y0,y1=cy-hy,cy+hy; z0,z1=cz-hz,cz+hz
    p=[vert(x0,y0,z0),vert(x1,y0,z0),vert(x1,y0,z1),vert(x0,y0,z1),
       vert(x0,y1,z0),vert(x1,y1,z0),vert(x1,y1,z1),vert(x0,y1,z1)]
    sides=[(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7)]
    if bottom: sides.append((3,2,1,0))
    for a,b,c,d in sides: quad(p[a],p[b],p[c],p[d])
    orient(s,cx,cy,cz)

def extrude_x(profile_zy, x0, x1, caps=True):
    """Extrude a convex (z,y) loop across x -> prism; auto-oriented outward."""
    s=len(FACES); n=len(profile_zy)
    cz=sum(p[0] for p in profile_zy)/n; cy=sum(p[1] for p in profile_zy)/n
    L=[vert(x0,y,z) for (z,y) in profile_zy]; R=[vert(x1,y,z) for (z,y) in profile_zy]
    for i in range(n):
        j=(i+1)%n; quad(L[i],R[i],R[j],L[j])
    if caps:
        for i in range(1, n-1):
            tri(L[0],L[i],L[i+1]); tri(R[0],R[i],R[i+1])
    orient(s,(x0+x1)/2,cy,cz)

def band_x(points_zy, x0, x1):
    """An open strip following a (z,y) polyline across x, facing up."""
    s=len(FACES)
    L=[vert(x0,y,z) for (z,y) in points_zy]; R=[vert(x1,y,z) for (z,y) in points_zy]
    for i in range(len(points_zy)-1): quad(L[i],R[i],R[i+1],L[i+1])
    orient_dir(s,(0,1,0))

def cyl_x(cx, cy, cz, r, w, n, mtl_band, mtl_cap, hub=None):
    """Cylinder along x (a wheel): tyre band + caps (+ an inset hub on the outside)."""
    s=len(FACES); L=[]; R=[]
    for i in range(n):
        a=2*math.pi*(i+0.5)/n
        y=cy+r*math.cos(a); z=cz+r*math.sin(a)
        L.append(vert(cx-w/2,y,z)); R.append(vert(cx+w/2,y,z))
    mtl(mtl_band)
    for i in range(n):
        j=(i+1)%n; quad(L[i],R[i],R[j],L[j])
    mtl(mtl_cap)
    for i in range(1,n-1):
        tri(L[0],L[i],L[i+1]); tri(R[0],R[i],R[i+1])
    orient(s,cx,cy,cz)
    if hub:
        side = 1 if cx > 0 else -1
        s=len(FACES); mtl(hub)
        hx = cx + side*(w/2 + 0.004); c = vert(hx, cy, cz); ring=[]
        for i in range(n//2):
            a=2*math.pi*(i+0.25)/(n//2)
            ring.append(vert(hx, cy+r*0.55*math.cos(a), cz+r*0.55*math.sin(a)))
        for i in range(len(ring)): tri(c, ring[i], ring[(i+1)%len(ring)])
        orient_dir(s,(side,0,0))

def cyl_z(cx, cy, cz, r, l, n, m_band, m_cap):
    """Cylinder along z (the rocket nozzle)."""
    s=len(FACES); F=[]; B=[]
    for i in range(n):
        a=2*math.pi*(i+0.5)/n
        x=cx+r*math.cos(a); y=cy+r*math.sin(a)
        F.append(vert(x,y,cz+l/2)); B.append(vert(x,y,cz-l/2))
    mtl(m_band)
    for i in range(n):
        j=(i+1)%n; quad(F[i],B[i],B[j],F[j])
    orient(s,cx,cy,cz)
    s=len(FACES); mtl(m_cap)
    for i in range(1,n-1): tri(B[0],B[i],B[i+1])
    orient_dir(s,(0,0,-1))

def fender(cx, cy, cz, r_in, r_out, x0, x1, n=4):
    """A wheel arch: a curved band over the wheel (top skin + outer face)."""
    s=len(FACES); top=[]; ins=[]
    for i in range(n+1):
        a=math.radians(20+140*i/n)
        z=cz+math.cos(a); y=cy+math.sin(a)
        top.append((cz-r_out*math.cos(a), cy+r_out*math.sin(a)))
        ins.append((cz-r_in*math.cos(a), cy+r_in*math.sin(a)))
    T0=[vert(x0,y,z) for z,y in top]; T1=[vert(x1,y,z) for z,y in top]
    I1=[vert(x1,y,z) for z,y in ins]
    for i in range(n): quad(T0[i],T1[i],T1[i+1],T0[i+1])          # skin
    orient(s,(x0+x1)/2,cy,cz)
    s=len(FACES)
    for i in range(n): quad(I1[i],T1[i],T1[i+1],I1[i+1])          # outer face
    orient_dir(s,(1 if x1 > 0 else -1,0,0))

WW = 0.15

# Four bodies share one hitbox (cosmetic only) and one part layout so the game
# draws any of them the same way. "striker" is the original car.
STYLES = {
  "striker": dict(wr=0.19, wz=(0.44, -0.45),
      hull=[(-0.72,0.15),(0.68,0.15),(0.76,0.20),(0.70,0.27),(0.14,0.37),(-0.58,0.41),(-0.72,0.36)],
      glass=[(0.15,0.37),(-0.11,0.56),(-0.43,0.56),(-0.57,0.41)], gw=0.29,
      roof=[(-0.14,0.585),(-0.40,0.585),(-0.43,0.555),(-0.11,0.555)],
      stripe=[[(0.735,0.235),(0.70,0.275),(0.14,0.375)], [(-0.12,0.588),(-0.41,0.588)], [(-0.58,0.413),(-0.72,0.363)]],
      wing=(0.565, -0.66, 0.44), lamp_y=0.21, tail_y=0.30, nozzle_y=0.27, scoop=(0.40, 0.42), pod=0.29),
  "bruiser": dict(wr=0.22, wz=(0.45, -0.45),
      hull=[(-0.72,0.16),(0.70,0.16),(0.76,0.30),(0.68,0.42),(0.30,0.45),(-0.70,0.47),(-0.74,0.40)],
      glass=[(0.30,0.45),(0.12,0.67),(-0.50,0.67),(-0.62,0.47)], gw=0.31,
      roof=[(0.10,0.70),(-0.50,0.70),(-0.52,0.67),(0.12,0.67)],
      stripe=[[(0.76,0.31),(0.68,0.425),(0.30,0.455)], [(0.10,0.703),(-0.50,0.703)], [(-0.70,0.473),(-0.74,0.403)]],
      wing=None, lamp_y=0.27, tail_y=0.36, nozzle_y=0.30, scoop=None, roof_lights=True, bullbar=True),
  "dart": dict(wr=0.17, wz=(0.46, -0.46),
      hull=[(-0.76,0.13),(0.70,0.13),(0.82,0.16),(0.74,0.21),(0.10,0.31),(-0.62,0.34),(-0.76,0.30)],
      glass=[(0.10,0.31),(-0.06,0.45),(-0.30,0.45),(-0.44,0.335)], gw=0.24,
      roof=[(-0.08,0.468),(-0.30,0.468),(-0.32,0.45),(-0.06,0.45)],
      stripe=[[(0.80,0.17),(0.74,0.215),(0.10,0.315)], [(-0.08,0.47),(-0.30,0.47)], [(-0.62,0.343),(-0.76,0.303)]],
      wing=(0.60, -0.68, 0.46), lamp_y=0.15, tail_y=0.25, nozzle_y=0.23, scoop=None),
  "hammer": dict(wr=0.20, wz=(0.47, -0.44),
      hull=[(-0.74,0.15),(0.72,0.15),(0.77,0.26),(0.72,0.34),(0.04,0.37),(-0.64,0.39),(-0.75,0.33)],
      glass=[(0.02,0.37),(-0.18,0.56),(-0.48,0.56),(-0.62,0.39)], gw=0.28,
      roof=[(-0.20,0.585),(-0.46,0.585),(-0.49,0.555),(-0.17,0.555)],
      stripe=[[(0.77,0.27),(0.72,0.345),(0.04,0.375)], [(-0.19,0.588),(-0.47,0.588)], [(-0.64,0.393),(-0.75,0.333)]],
      wing=None, ducktail=True, lamp_y=0.25, tail_y=0.31, nozzle_y=0.27, scoop=(0.385, 0.38)),
}

def wheels_for(st):
    wr = st["wr"]; zf, zr = st["wz"]
    return {"wheel_fl": (-0.40, wr, zf), "wheel_fr": (0.40, wr, zf),
            "wheel_rl": (-0.40, wr, zr), "wheel_rr": (0.40, wr, zr)}

def build_car(st):
    V.clear(); FACES.clear()
    wr = st["wr"]; WHEELS = wheels_for(st)
    # --- body (team colour): hull, side pods, fenders, roof
    obj("body"); mtl("body")
    extrude_x(st["hull"], -0.33, 0.33)
    pod_top = st.get("pod", min(y for z, y in st["hull"][1:4]) + 0.12)
    POD = [(-0.25,0.12),(0.24,0.12),(0.24,pod_top),(-0.25,pod_top+0.02)]
    extrude_x(POD, 0.33, 0.45); extrude_x(POD, -0.45, -0.33)
    for name,(x,y,z) in WHEELS.items():
        side = 1 if x > 0 else -1
        fender(x, y, z, wr+0.02, wr+0.07, side*0.30, side*0.475)
    extrude_x(st["roof"], -st["gw"]+0.04, st["gw"]-0.04)
    # --- decal (accent): a racing stripe over nose, roof and deck
    obj("decal"); mtl("decal")
    for seg in st["stripe"]: band_x(seg, -0.085, 0.085)
    # --- trim
    obj("trim")
    mtl("glass")
    extrude_x(st["glass"], -st["gw"], st["gw"])
    mtl("dark")
    box(0.0, 0.11, 0.0, 0.40, 0.03, 0.66)                       # under-tray
    if st.get("scoop"):
        y, z = st["scoop"]; box(0.0, y, z, 0.12, 0.03, 0.10, False)
    if st.get("bullbar"):
        box(0.0, 0.24, 0.78, 0.36, 0.06, 0.03)
    mtl("wing")
    if st["wing"]:
        y, z, hw = st["wing"]
        mtl("dark")
        box(-0.27, y - 0.085, z + 0.03, 0.025, 0.07, 0.03, False)
        box( 0.27, y - 0.085, z + 0.03, 0.025, 0.07, 0.03, False)
        mtl("wing")
        box(0.0, y, z, hw, 0.022, 0.09)
        box(-hw, y - 0.025, z, 0.012, 0.06, 0.10, False)
        box( hw, y - 0.025, z, 0.012, 0.06, 0.10, False)
    if st.get("ducktail"):
        extrude_x([(-0.66,0.39),(-0.76,0.44),(-0.78,0.42),(-0.72,0.37)], -0.33, 0.33)
    cyl_z(0.0, st["nozzle_y"], -0.76, 0.10, 0.10, 8, "metal", "nozzle")   # rocket nozzle
    mtl("lamp")
    ly = st["lamp_y"]; fz = max(z for z, y in st["hull"]) - 0.02
    for sx in (-1, 1):
        s=len(FACES); a=vert(sx*0.30,ly,fz); b=vert(sx*0.14,ly+0.01,fz+0.01)
        c=vert(sx*0.14,ly+0.045,fz-0.02); d=vert(sx*0.30,ly+0.035,fz-0.03); quad(a,b,c,d); orient_dir(s,(0,0,1))
    if st.get("roof_lights"):
        ry = max(y for z, y in st["roof"])
        for sx in (-0.18, -0.06, 0.06, 0.18): box(sx, ry + 0.03, 0.05, 0.045, 0.025, 0.025)
    mtl("tail")
    ty = st["tail_y"]; rz = min(z for z, y in st["hull"]) - 0.005
    for sx in (-1, 1):
        s=len(FACES); a=vert(sx*0.32,ty,rz); b=vert(sx*0.14,ty,rz)
        c=vert(sx*0.14,ty+0.05,rz); d=vert(sx*0.32,ty+0.05,rz); quad(a,b,c,d); orient_dir(s,(0,0,-1))
    for name,(x,y,z) in WHEELS.items():
        obj(name); cyl_x(x, y, z, wr, WW, 10, "tire", "tire", hub="hub")
    return WHEELS

MTLS = {"body": (0.85,0.85,0.88), "decal": (0.96,0.96,0.98), "glass": (0.09,0.13,0.20),
        "dark": (0.10,0.10,0.12), "wing": (0.16,0.16,0.19), "metal": (0.45,0.47,0.52),
        "nozzle": (1.0,0.55,0.15), "lamp": (1.0,0.97,0.75), "tail": (1.0,0.18,0.14),
        "tire": (0.07,0.07,0.08), "hub": (0.75,0.77,0.82)}

def write_car_style(style, base):
    WHEELS = build_car(STYLES[style])
    with open(P(base + ".mtl"), "w") as f:
        f.write("# Boostball car materials\n")
        for k, (r, g, b) in MTLS.items():
            f.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % (k, r, g, b))
    with open(P(base + ".obj"), "w") as f:
        f.write("# Boostball car '%s' — multi-part (+Z fwd, +Y up, metres)\nmtllib %s.mtl\n" % (style, base))
        for x, y, z in V: f.write("v %.4f %.4f %.4f\n" % (x, y, z))
        for o in ["body", "trim", "decal"] + list(WHEELS):
            f.write("o %s\n" % o); cur_m = None
            for fo, m, a, b, c in FACES:
                if fo != o: continue
                if m != cur_m: f.write("usemtl %s\n" % m); cur_m = m
                f.write("f %d %d %d\n" % (a, b, c))
    with open(P(base + ".rig"), "w") as f:
        f.write("# Boostball car rig — body root, wheels at their axles\n")
        f.write("part body parent -1 pivot 0 0 0\n")
        f.write("part trim parent body pivot 0 0 0\n")
        f.write("part decal parent body pivot 0 0 0\n")
        for name, (x, y, z) in WHEELS.items():
            f.write("part %s parent body pivot %.3f %.3f %.3f\n" % (name, x, y, z))
    print("%s: %d verts, %d tris" % (base, len(V), len(FACES)))

def write_car():
    write_car_style("striker", "car")
    write_car_style("bruiser", "car_bruiser")
    write_car_style("dart", "car_dart")
    write_car_style("hammer", "car_hammer")

def write_puck():
    """Ice puck: a squat cylinder (single part, flat colours) for Mote's mesh baker."""
    V.clear(); FACES.clear()
    R, H, n = 1.10, 0.36, 20
    obj("puck")
    s=len(FACES); top=[]; bot=[]; ring_t=[]; ring_b=[]
    for i in range(n):
        a=2*math.pi*(i+0.5)/n; x=R*math.cos(a); z=R*math.sin(a)
        bot.append(vert(x,0,z)); ring_b.append(vert(x,H*0.42,z)); ring_t.append(vert(x,H*0.58,z)); top.append(vert(x,H,z))
    mtl("puck")
    for i in range(n):
        j=(i+1)%n; quad(bot[i],bot[j],ring_b[j],ring_b[i]); quad(ring_t[i],ring_t[j],top[j],top[i])
    mtl("band")
    for i in range(n):
        j=(i+1)%n; quad(ring_b[i],ring_b[j],ring_t[j],ring_t[i])
    orient(s,0,H/2,0)
    s=len(FACES); mtl("puck"); c=vert(0,H,0); inner=[]
    for i in range(n):
        a=2*math.pi*(i+0.5)/n; inner.append(vert(0.55*R*math.cos(a),H,0.55*R*math.sin(a)))
    for i in range(n):
        j=(i+1)%n; quad(top[i],top[j],inner[j],inner[i])
    mtl("cap")
    for i in range(n):
        j=(i+1)%n; tri(c,inner[i],inner[j])
    orient_dir(s,(0,1,0))
    with open(P("puck.mtl"), "w") as f:
        for k,(r,g,b) in {"puck":(0.12,0.12,0.15),"band":(0.95,0.75,0.20),"cap":(0.30,0.32,0.40)}.items():
            f.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % (k, r, g, b))
    with open(P("puck.obj"), "w") as f:
        f.write("# Boostball ice puck (metres, origin at the bottom centre)\nmtllib puck.mtl\n")
        for x, y, z in V: f.write("v %.4f %.4f %.4f\n" % (x, y, z))
        f.write("o puck\n"); cur_m=None
        for fo, m, a, b, c in FACES:
            if m != cur_m: f.write("usemtl %s\n" % m); cur_m = m
            f.write("f %d %d %d\n" % (a, b, c))
    print("puck: %d tris" % len(FACES))

# ========================================================================= ball
def ico_dirs():
    p = (1 + 5 ** 0.5) / 2; vs = []
    for a in (-1, 1):
        for b in (-p, p):
            vs += [(0, a, b), (a, b, 0), (b, 0, a)]
    return [tuple(c / math.sqrt(1 + p * p) for c in v) for v in vs]

def write_ball():
    W, H = 128, 64
    img = Image.new("RGB", (W, H)); pent = ico_dirs()
    for j in range(H):
        lat = math.pi / 2 - (j + 0.5) / H * math.pi
        for i in range(W):
            lon = (i + 0.5) / W * 2 * math.pi - math.pi
            d = (math.cos(lat) * math.sin(lon), math.sin(lat), math.cos(lat) * math.cos(lon))
            dots = sorted((sum(a * b for a, b in zip(d, p)) for p in pent), reverse=True)
            ang = math.degrees(math.acos(min(1.0, dots[0])))
            seam = dots[0] - dots[1]                         # small near the cell borders
            if ang < 12.5:
                t = ang / 12.5
                c = (int(30 + 20 * t), int(34 + 22 * t), int(46 + 26 * t))     # dark hex cap
            elif ang < 14.5:
                c = (255, 168, 60)                                          # glowing rim
            elif seam < 0.035:
                c = (150, 156, 170)                                         # panel seam
            else:
                c = (236, 238, 244)
            img.putpixel((i, j), c)
    img.save(P("ball.png"))

# ======================================================================== crowd
def write_crowd(name, bias):
    W, H = 64, 32                       # top 16 rows: seated, bottom 16: cheering
    rnd = random.Random(hash(name) & 0xFFFF)
    im = Image.new("RGB", (W, H), (34, 36, 46)); d = ImageDraw.Draw(im)
    skins = [(240, 200, 170), (210, 160, 120), (160, 110, 80), (110, 75, 55), (250, 220, 190)]
    shirts_n = [(220, 220, 225), (60, 60, 70), (200, 60, 60), (80, 160, 90), (230, 200, 60), BLUE, ORANGE]
    fans = []
    for row in range(2):
        for k in range(16):
            x = k * 4 + (row * 2) + rnd.randint(-1, 0)
            if rnd.random() < 0.12: fans.append(None); continue
            if bias == "b": sh = BLUE if rnd.random() < 0.6 else rnd.choice(shirts_n)
            elif bias == "o": sh = ORANGE if rnd.random() < 0.6 else rnd.choice(shirts_n)
            else: sh = rnd.choice(shirts_n)
            sh = tuple(max(0, min(255, v + rnd.randint(-25, 25))) for v in sh)
            fans.append((row, x, rnd.choice(skins), sh, rnd.random() < 0.7))
    for frame in range(2):
        oy = frame * 16
        d.rectangle([0, oy, W, oy + 15], fill=(30, 32, 42))
        for row in range(2):
            y = oy + row * 8
            d.line([(0, y + 7), (W, y + 7)], fill=(52, 56, 70))          # seat row edge
        for f in fans:
            if f is None: continue
            row, x, skin, sh, jumper = f
            y = oy + row * 8 + 1
            lift = 1 if (frame == 1 and jumper) else 0
            y -= lift
            d.rectangle([x, y + 3, x + 2, y + 6], fill=sh)              # torso
            d.rectangle([x, y + 1, x + 1, y + 2], fill=skin)            # head
            if frame == 1 and jumper:                                   # arms up
                d.point((x - 1, y), fill=skin); d.point((x + 3, y), fill=skin)
    im.save(P(name + ".png"))

# =========================================================================== ads
def write_ads():
    W, H = 96, 64
    im = Image.new("RGB", (W, H)); d = ImageDraw.Draw(im)
    rows = [("BOOSTBALL", (20, 24, 40), (255, 150, 50)),
            ("NITRO COLA", (180, 20, 30), (255, 240, 240)),
            ("MOTE ENGINE", (240, 240, 244), (30, 60, 160)),
            ("TURBO TYRES", (250, 200, 40), (20, 20, 24))]
    for i, (txt, bg, fg) in enumerate(rows):
        y = i * 16
        d.rectangle([0, y, W, y + 15], fill=bg)
        f = font(10); tw = d.textlength(txt, font=f)
        d.text(((W - tw) / 2, y + 2), txt, font=f, fill=fg)
        d.line([(0, y), (W, y)], fill=tuple(min(255, c + 40) for c in bg))
    im.save(P("ads.png"))

def write_glass():
    W, H = 32, 32
    im = Image.new("RGB", (W, H), (70, 96, 150)); d = ImageDraw.Draw(im)
    for k in range(3):                                   # diagonal reflection streaks
        x0 = 4 + k * 11
        d.polygon([(x0, H), (x0 + 3, H), (x0 + 12, 0), (x0 + 9, 0)], fill=(120, 150, 200))
    im.save(P("glass.png"))

def write_net():
    W, H = 32, 32
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for i in range(0, W, 4):
        d.line([(i, 0), (i, H)], fill=(225, 228, 236, 255))
        d.line([(0, i), (W, i)], fill=(225, 228, 236, 255))
    im.save(P("net.png"))

# ========================================================================== FX
def write_glow():
    N = 16
    im = Image.new("RGB", (N, N))
    for y in range(N):
        for x in range(N):
            r = math.hypot(x + 0.5 - N / 2, y + 0.5 - N / 2) / (N / 2)
            k = max(0, 1 - r) ** 1.8
            im.putpixel((x, y), (int(255 * k), int(255 * k), int(255 * k)))
    im.save(P("glow.png"))
    # coloured glows: 4 cells of 16 (white-yellow, orange, blue, white-hot)
    cols = [(255, 235, 170), (255, 130, 30), (70, 140, 255), (255, 255, 255),
            (80, 255, 110), (190, 90, 255), (255, 205, 40), (255, 90, 190)]
    im = Image.new("RGB", (N * 8, N))
    for i, col in enumerate(cols):
        for y in range(N):
            for x in range(N):
                r = math.hypot(x + 0.5 - N / 2, y + 0.5 - N / 2) / (N / 2)
                k = max(0, 1 - r) ** 1.6
                core = max(0, 1 - r * 2.5)
                c = [col[j] * k + (255 - col[j] * k) * core * 0.8 for j in range(3)]
                im.putpixel((i * N + x, y), tuple(int(min(255, v)) for v in c))
    im.save(P("glows.png"))

def write_puff():
    N = 16
    im = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    rnd = random.Random(5)
    for y in range(N):
        for x in range(N):
            r = math.hypot(x + 0.5 - N / 2, y + 0.5 - N / 2) / (N / 2)
            if r < 0.95 - rnd.random() * 0.18:
                g = int(200 - r * 60 + rnd.randint(-10, 10))
                im.putpixel((x, y), (g, g, g + 6, 255))
    im.save(P("puff.png"))

def write_marker():
    im = Image.new("RGBA", (16, 8), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for i, c in enumerate([BLUE, ORANGE]):
        x = i * 8
        d.polygon([(x, 1), (x + 7, 1), (x + 3.5, 7)], fill=c + (255,), outline=(255, 255, 255, 255))
    im.save(P("marker.png"))

def write_logo():
    W, H = 124, 28
    S = 4
    im = Image.new("RGBA", (W * S, H * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    f = font(16 * S)
    txt = "BOOSTBALL"; tw = d.textlength(txt, font=f)
    x0 = (W * S - tw) / 2; y0 = 2 * S
    for o in range(3 * S, 0, -S):                             # dark outline
        for dx in (-o, 0, o):
            for dy in (-o, 0, o):
                d.text((x0 + dx, y0 + dy), txt, font=f, fill=(10, 14, 30, 255))
    # gradient fill: orange top -> yellow bottom
    mask = Image.new("L", im.size, 0); ImageDraw.Draw(mask).text((x0, y0), txt, font=f, fill=255)
    grad = Image.new("RGBA", im.size)
    for y in range(H * S):
        t = y / (H * S)
        grad.paste((255, int(110 + 120 * t), int(30 + 40 * t), 255), (0, y, W * S, y + 1))
    im.paste(grad, (0, 0), mask)
    # boost streaks under the word
    d.polygon([(x0, 23 * S), (x0 + tw * 0.45, 23 * S), (x0 + tw * 0.42, 25 * S), (x0 + 6 * S, 25 * S)], fill=(60, 140, 255, 255))
    d.polygon([(x0 + tw * 0.55, 23 * S), (x0 + tw, 23 * S), (x0 + tw - 6 * S, 25 * S), (x0 + tw * 0.58, 25 * S)], fill=(255, 140, 40, 255))
    im = im.resize((W, H), Image.LANCZOS)
    a = im.split()[3].point(lambda v: 255 if v > 110 else 0); im.putalpha(a)
    im.save(P("logo.png"))

# ========================================================================= icon
def write_icon():
    S = 4; W = 60 * S
    im = Image.new("RGB", (W, W)); d = ImageDraw.Draw(im)
    for y in range(W):
        t = y / W
        d.line([(0, y), (W, y)], fill=(int(10 + 22 * t), int(14 + 30 * t), int(40 + 46 * t)))
    for k in range(8):                                        # stadium lights
        x = (4 + k * 7.5) * S
        d.ellipse([x - S, 5 * S, x + S, 7 * S], fill=(255, 250, 220))
    d.rectangle([0, 10 * S, W, 16 * S], fill=(26, 30, 48))
    for k in range(30):
        x = k * 2 * S; c = [BLUE, ORANGE, (220, 220, 220)][k % 3]
        d.rectangle([x, 12 * S, x + S, 14 * S], fill=c)
    d.polygon([(0, 44 * S), (W, 44 * S), (W, W), (0, W)], fill=(44, 130, 70))
    d.line([(0, 44 * S), (W, 44 * S)], fill=(230, 240, 255), width=S)
    bx, by, br = 41 * S, 23 * S, 13 * S                      # ball + glow ring
    d.ellipse([bx - br - 2 * S, by - br - 2 * S, bx + br + 2 * S, by + br + 2 * S], fill=(255, 168, 60))
    d.ellipse([bx - br, by - br, bx + br, by + br], fill=(236, 238, 244), outline=(20, 24, 34), width=S)
    d.regular_polygon((bx, by, 4.6 * S), 5, rotation=0, fill=(38, 42, 52))
    for a in range(5):
        ang = a * 2 * math.pi / 5 - math.pi / 2
        px_, py_ = bx + 0.68 * br * math.cos(ang), by + 0.68 * br * math.sin(ang)
        d.ellipse([px_ - 2.6 * S, py_ - 2.6 * S, px_ + 2.6 * S, py_ + 2.6 * S], fill=(38, 42, 52))
    d.polygon([(1 * S, 40 * S), (14 * S, 35 * S), (14 * S, 45 * S)], fill=(255, 130, 30))   # rocket flame
    d.polygon([(6 * S, 40 * S), (14 * S, 37.5 * S), (14 * S, 42.5 * S)], fill=(255, 240, 160))
    blue = (60, 130, 255)
    d.polygon([(14 * S, 47 * S), (14 * S, 38 * S), (24 * S, 36 * S), (30 * S, 31 * S),
               (40 * S, 31 * S), (46 * S, 38 * S), (54 * S, 40 * S), (54 * S, 47 * S)], fill=blue,
              outline=(16, 26, 66), width=S)
    d.polygon([(26 * S, 37 * S), (31 * S, 33 * S), (39 * S, 33 * S), (42 * S, 37 * S)], fill=(22, 34, 58))
    d.line([(16 * S, 41 * S), (52 * S, 41 * S)], fill=(240, 244, 255), width=S)
    d.rectangle([11 * S, 32 * S, 19 * S, 34 * S], fill=(30, 30, 36))
    for wx in (21, 46):
        d.ellipse([(wx - 5) * S, 42 * S, (wx + 5) * S, 52 * S], fill=(14, 14, 18))
        d.ellipse([(wx - 2) * S, 45 * S, (wx + 2) * S, 49 * S], fill=(170, 176, 190))
    im = im.resize((60, 60), Image.LANCZOS)
    im.save(os.path.join(HERE, "..", "icon.png"))

if __name__ == "__main__":
    write_car(); write_puck(); write_ball()
    write_crowd("crowd_b", "b"); write_crowd("crowd_o", "o"); write_crowd("crowd_n", "n")
    write_ads(); write_glass(); write_net()
    write_glow(); write_puff(); write_marker(); write_logo(); write_icon()
