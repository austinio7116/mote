#!/usr/bin/env python3
"""Boostball, the small pictures and the puck. The cars are in gen_cars.py, the arenas in gen_arena.py, the
name and big words in gen_logo.py, the launcher picture in gen_icon.py.

  puck.obj      ice puck
  glow.png      soft white glow; glows.png in 8 colours (additive)
  puff.png      smoke puff
  marker.png    team arrow over other cars (blue / orange)

Then `mote bake games/boostball`.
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

MTLS = {"body": (0.85,0.85,0.88), "decal": (0.96,0.96,0.98), "glass": (0.09,0.13,0.20),
        "dark": (0.10,0.10,0.12), "wing": (0.16,0.16,0.19), "metal": (0.45,0.47,0.52),
        "nozzle": (1.0,0.55,0.15), "lamp": (1.0,0.97,0.75), "tail": (1.0,0.18,0.14),
        "tire": (0.07,0.07,0.08), "hub": (0.75,0.77,0.82)}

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
# ======================================================================== crowd
# =========================================================================== ads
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

# ========================================================================= icon
if __name__ == "__main__":
    write_puck(); write_glow(); write_puff(); write_marker()
