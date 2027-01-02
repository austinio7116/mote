/* A small sculpting kit: shapes as distances, hands that can hold things, light.  The guns are modelled with it and turned into pixels by draw.py.  Centimetres; x right, y up, z forward; the eye is at 0,0,0. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { float x, y, z; } V; typedef struct { V x, y, z; } M;      /* M: three axes */
static inline V v(float x, float y, float z) { return (V){ x, y, z }; }
static inline V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); } static inline V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); } static inline V mul(V a, float k) { return v(a.x * k, a.y * k, a.z * k); }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static inline float len(V a) { return sqrtf(dot(a, a)); } static inline V norm(V a) { return mul(a, 1 / (len(a) + 1e-9f)); }
static inline V cross(V a, V b) { return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); } static inline V mixv(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static inline V to(M m, V p) { return v(dot(p, m.x), dot(p, m.y), dot(p, m.z)); } static inline V from(M m, V p) { return add(add(mul(m.x, p.x), mul(m.y, p.y)), mul(m.z, p.z)); }
static inline float mn(float a, float b) { return a < b ? a : b; } static inline float mx(float a, float b) { return a > b ? a : b; } static inline float cl(float a, float l, float h) { return a < l ? l : a > h ? h : a; } static inline float ss(float a, float b, float x) { x = cl((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline float smin(float a, float b, float k) { float h = mx(k - fabsf(a - b), 0) / k; return mn(a, b) - h * h * k * .25f; } static inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
#define DEG .0174533f
/* nose up, nose left, top to the left; degrees */
static M turn(float up, float left, float roll) { float a = up * DEG, b = -left * DEG, c = roll * DEG; V z = v(sinf(b) * cosf(a), sinf(a), cosf(b) * cosf(a)), x = v(cosf(b), 0, -sinf(b)), y = cross(z, x); return (M){ add(mul(x, cosf(c)), mul(y, sinf(c))), add(mul(y, cosf(c)), mul(x, -sinf(c))), z }; }
static inline V rotx(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x, p.y * c - p.z * s, p.y * s + p.z * c); } static inline V rotz(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x * c - p.y * s, p.x * s + p.y * c, p.z); } static inline V roty(V p, float d) { float c = cosf(d * DEG), s = sinf(d * DEG); return v(p.x * c + p.z * s, p.y, -p.x * s + p.z * c); }
static inline float box(V p, float x, float y, float z, float r) { V q = v(fabsf(p.x) - x + r, fabsf(p.y) - y + r, fabsf(p.z) - z + r); return len(v(mx(q.x, 0), mx(q.y, 0), mx(q.z, 0))) + mn(mx(q.x, mx(q.y, q.z)), 0) - r; }
static inline float cylz(V p, float r, float h, float e) { float a = sqrtf(p.x * p.x + p.y * p.y) - r + e, b = fabsf(p.z) - h + e; return mn(mx(a, b), 0) + sqrtf(mx(a, 0) * mx(a, 0) + mx(b, 0) * mx(b, 0)) - e; }
static inline float cylx(V p, float r, float h, float e) { return cylz(v(p.z, p.y, p.x), r, h, e); } static inline float cyly(V p, float r, float h, float e) { return cylz(v(p.x, p.z, p.y), r, h, e); }
static inline float torz(V p, float R, float r) { float a = sqrtf(p.x * p.x + p.y * p.y) - R; return sqrtf(a * a + p.z * p.z) - r; } static inline float torx(V p, float R, float r) { return torz(v(p.z, p.y, p.x), R, r); }
static inline float cap(V p, V a, V b, float ra, float rb) { V q = sub(p, a), d = sub(b, a); float h = cl(dot(q, d) / dot(d, d), 0, 1); return len(sub(q, mul(d, h))) - ra - (rb - ra) * h; }
static inline float ell(V p, float x, float y, float z) { V q = v(p.x / x, p.y / y, p.z / z); float k = len(q), g = len(v(q.x / x, q.y / y, q.z / z)); return k * (k - 1) / (g + 1e-6f); }
