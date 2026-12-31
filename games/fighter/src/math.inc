/* small sums used everywhere */
typedef struct { float w, x, y, z; } Quat;
typedef struct { Vec3 x, y, z, t; } Bone;      /* where the three axes and the origin of a thing go */
#define PI 3.14159265f
#define DEG (PI / 180)
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float easef(float t) { return t * t * (3 - 2 * t); }
static inline float wrapa(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static inline Vec3 v3_mad(Vec3 a, Vec3 b, float s) { return v3(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
static inline Vec3 bdir(const Bone *b, Vec3 v) { return v3(b->x.x * v.x + b->y.x * v.y + b->z.x * v.z, b->x.y * v.x + b->y.y * v.y + b->z.y * v.z, b->x.z * v.x + b->y.z * v.y + b->z.z * v.z); }
static inline Vec3 bpt(const Bone *b, Vec3 v) { return v3_add(bdir(b, v), b->t); }
static Quat q_mul(Quat a, Quat b) { Quat r = { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; return r; }
static Quat q_ypr(float yaw, float pitch, float roll) {      /* turn about up, then lean forward, then to the side */
    const Quat a = { cosf(yaw / 2), 0, sinf(yaw / 2), 0 }, b = { cosf(pitch / 2), sinf(pitch / 2), 0, 0 }, c = { cosf(roll / 2), 0, 0, sinf(roll / 2) }; return q_mul(q_mul(a, b), c);
}
static Quat q_mix(Quat a, Quat b, float t) {
    if (a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0) { b.w = -b.w; b.x = -b.x; b.y = -b.y; b.z = -b.z; }
    Quat r = { mixf(a.w, b.w, t), mixf(a.x, b.x, t), mixf(a.y, b.y, t), mixf(a.z, b.z, t) }; const float l = 1 / sqrtf(r.w * r.w + r.x * r.x + r.y * r.y + r.z * r.z + 1e-12f); r.w *= l; r.x *= l; r.y *= l; r.z *= l; return r;
}
static void q_bone(Quat q, Bone *b) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    b->x = v3(1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)); b->y = v3(2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)); b->z = v3(2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y));
}
static uint32_t s_rnd = 12345;      /* for pictures and sounds only, never for the rules */
static uint32_t rnd(void) { s_rnd ^= s_rnd << 13; s_rnd ^= s_rnd >> 17; s_rnd ^= s_rnd << 5; return s_rnd; }
static float rnf(void) { return (rnd() & 0xFFFF) / 65536.0f; }
static float rns(void) { return rnf() * 2 - 1; }
