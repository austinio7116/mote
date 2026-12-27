/* Boostball: drawing a car. Every facet is lit here: paint takes the light of the arena from above, the sun or floodlights, and mirrors what
 * is round it: the ring of lights, the dark stands, the green of the pitch. Glass mirrors more, rubber nothing; lamps shine by themselves.
 * Cars further off are drawn from a simpler model. */
enum { CP_BODY, CP_DECAL, CP_GLASS, CP_TRIM, CP_GLOW, CP_WHEEL };
static const MoteRig *const BODY_FAR[NBODY] = { &car_lo_rig, &car_bruiser_lo_rig, &car_dart_lo_rig, &car_hammer_lo_rig };
static uint16_t car_lit(uint16_t base, Vec3 n, Vec3 v, float gloss, float spec) {      /* n outward, v toward the eye */
    const float nv = v3_dot(n, v), up = .62f + .38f * n.y; float s = v3_dot(n, g_sun); s = s > 0 ? s : 0; const float b[3] = { (base >> 11) * (1 / 31.f), (base >> 5 & 63) * (1 / 63.f), (base & 31) * (1 / 31.f) };
    const Vec3 r = v3_sub(v3_scale(n, 2 * nv), v); float f = 1 - (nv > 0 ? nv : 0); f *= f; f = gloss + spec * f * f; float o[3];
    float band = (r.y - LIT.ring_y) * 7; band = band * band < 1 ? 1 - band * band : 0; float hs = v3_dot(r, g_sun); hs = hs > .9f ? (hs - .9f) * 10 : 0; const float sky = r.y > 0 ? 1 : r.y < -.25f ? 0 : 1 + r.y * 4;
    for (int i = 0; i < 3; i++) { const float e = LIT.ground[i] * (1 - sky) + (LIT.low[i] + LIT.ring[i] * band) * sky + 2 * hs; o[i] = b[i] * (LIT.amb[i] * up + LIT.sun[i] * s) + e * f; if (o[i] > 1) o[i] = 1; }
    return (uint16_t)((int)(o[0] * 31 + .5f) << 11 | (int)(o[1] * 63 + .5f) << 5 | (int)(o[2] * 31 + .5f));
}
static void car_part(const Mesh *m, int kind, Vec3 pos, const Mat3 *b, uint16_t paint, int braking) {
    static Vec3 w[256]; /* not on the stack: that is only 4 KB */ const float k = m->scale / 127; for (int i = 0; i < m->nverts; i++) w[i] = v3_add(pos, m3_mul_v3(b, v3(m->verts[i].x * k, m->verts[i].y * k, m->verts[i].z * k)));
    static const float GL[6] = { .13f, .13f, .30f, .05f, 0, .05f }, SP[6] = { .75f, .5f, .9f, .25f, 0, .2f };
    for (int i = 0; i < m->nfaces; i++) {
        const MeshFace *f = &m->faces[i]; const Vec3 v = v3_sub(cam_pos, w[f->a]), n = m3_mul_v3(b, v3(f->nx * (1 / 127.f), f->ny * (1 / 127.f), f->nz * (1 / 127.f))); if (v3_dot(n, v) <= 0) continue;
        uint16_t c = kind <= CP_DECAL ? paint : m->face_colors ? m->face_colors[i] : m->color;
        if (kind == CP_GLOW) { if ((c >> 11) == 31 && (c >> 5 & 63) < 20 && !braking) c = MOTE_RGB565(150, 16, 18); } else c = car_lit(c, n, v3_norm(v), GL[kind], SP[kind]);
        mote->scene_add_tri(w[f->a], w[f->b], w[f->c], c, 0);
    }
}
/* the ball: panels worked out for each dot, so it stays sharp at any size; the rings on it glow in the colour of whoever touched it last */
static Vec3 s_bview; static float s_bsoft; static uint16_t s_bglow;
static uint16_t ball_dot(Vec3 l, Vec3 n, float diff, float spec, float nz, void *ud) {
    (void)diff; (void)spec; (void)nz; (void)ud; const float A = .5257311f, B = .8506508f, C = .5773503f, D = .3568221f, E = .9341724f, x = fabsf(l.x), y = fabsf(l.y), z = fabsf(l.z);
    float p = A * y + B * z, q = A * x + B * y; if (q > p) p = q; q = B * x + A * z; if (q > p) p = q;      /* the nearest of the twelve dark panels */
    const float k[7] = { C * (x + y + z), D * x + E * z, E * y + D * z, E * x + D * y, E * z - D * x, E * y - D * z, E * x - D * y }; float h = 0, h2 = 0; for (int i = 0; i < 7; i++) { if (k[i] > h) { h2 = h; h = k[i]; } else if (k[i] > h2) h2 = k[i]; }      /* the two nearest of the twenty light ones */
    const float w = s_bsoft, a = p * .9742f - h; uint16_t c = MOTE_RGB565(236, 239, 246);
    if (a > -.5f * w) c = lerp565(c, MOTE_RGB565(30, 36, 62), clampf(a / w + .5f, 0, 1)); else { const float s = (h - h2) / (w + .012f); if (s < 1) c = lerp565(MOTE_RGB565(132, 142, 168), c, s); }
    c = car_lit(c, n, s_bview, .05f, .55f); const float r = 1 - fabsf(a - .055f) / (w + .014f); return r > 0 ? lerp565(c, s_bglow, r) : c;
}
static void car_model(int body, Vec3 pos, const Mat3 *rot, float spin, float steer, uint16_t paint, uint16_t stripe, int braking, int close) {
    const MoteRig *rig = close ? BODY_RIG[body] : BODY_FAR[body];
    for (int i = 0; i < rig->count; i++) {
        const MoteRigPart *p = &rig->parts[i]; if (i < CP_WHEEL) { if (i == CP_DECAL && !close) continue; car_part(p->chunks, i, pos, rot, i == CP_DECAL ? stripe : paint, braking); continue; }
        /* a wheel turns about its axle, and the front ones steer; the pivot is where the axle is */
        const float cs = cosf(spin), sn = sinf(spin), a = i < CP_WHEEL + 2 ? steer : 0, cy = cosf(a), sy = sinf(a); Mat3 l; l.r[0] = v3(cy, 0, -sy); l.r[1] = v3(sy * sn, cs, cy * sn); l.r[2] = v3(sy * cs, -sn, cy * cs);      /* where x, y and z go */
        Mat3 b; for (int k = 0; k < 3; k++) b.r[k] = m3_mul_v3(rot, l.r[k]); const Vec3 o = v3_add(pos, v3_sub(m3_mul_v3(rot, p->pivot), m3_mul_v3(&b, p->pivot))); car_part(p->chunks, CP_WHEEL, o, &b, 0, 0);
    }
}
