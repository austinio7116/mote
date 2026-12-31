/* Two ways to look and everything between them. s_ink: 0 painted dusk, 1 ink and glow.
 * On the way the seams of the clothes light up first (to about .4), then the world goes dark. */
static float s_ink, s_inkbase, s_inkdone = -1;      /* now; where the arena rests (1: fought at night); what the colours were last made for */
static const float ELEM[16][3] = { { 1, .45f, .10f }, { .30f, .80f, 1 }, { .62f, .92f, 1 }, { .10f, .66f, .92f }, { 1, .82f, .38f }, { 1, .20f, .22f }, { 1.00f, 0.30f, 0.66f }, { 0.60f, 0.42f, 0.22f }, { 0.29f, 0.27f, 0.35f }, { 0.30f, 0.55f, 0.16f }, { 0.85f, 0.56f, 0.44f }, { 0.82f, 0.60f, 0.24f }, { 0.94f, 0.35f, 0.56f }, { 0.55f, 0.05f, 0.17f }, { 0.47f, 0.85f, 0.78f }, { 0.39f, 0.16f, 0.75f } };      /* each fighter's own light */
static float ease(float a, float b, float t) { t = clampf((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static uint16_t rgbf(float r, float g, float b) { return (uint16_t)(clampi((int)(r * 31.9f), 0, 31) << 11 | clampi((int)(g * 63.9f), 0, 63) << 5 | clampi((int)(b * 31.9f), 0, 31)); }
static HOT void ramp_make(int w, float seam, float dark) {
    Actor *A = &act[w]; const Fig *f = A->b.f; const float g = 1 / 255.0f, sat = 1 - .04f * dark, W = clampf(A->white, 0, 1), black = 1 + clampf(A->white, -1, 0), T = clampf(A->tint, 0, 1); const float *E = ELEM[A->who]; float pal[64][3];
    for (int c = 0; c < 64; c++) { const uint8_t *p = f->pal + c * 3; const float R = p[0] * g, G = p[1] * g, B = p[2] * g, y = (R * .35f + G * .5f + B * .15f) * (1 - sat); pal[c][0] = R * sat + y; pal[c][1] = G * sat + y; pal[c][2] = B * sat + y; }
    for (int l = 0; l < 32; l++) {
        const float t = l / 31.0f, k = .16f + 1.22f * t, n = l < 10 ? .20f + .012f * l : l < 18 ? .56f : l < 26 ? .92f : 1.25f;
        const float r = mixf(k * (.80f + .24f * t), n * .95f, dark), gr = mixf(k * (.76f + .20f * t), n * .94f, dark), b = mixf(k * (1.02f - .16f * t), n * 1.04f, dark);
        for (int c = 0; c < 64; c++) {
            float R = pal[c][0] * r, G = pal[c][1] * gr, B = pal[c][2] * b; if (c >= f->nlit && seam > 0) { R = mixf(R, E[0], seam); G = mixf(G, E[1], seam); B = mixf(B, E[2], seam); }
            if (T > 0) { const float y = .25f + (R + G + B) * .5f; R = mixf(R, y * A->tintr, T); G = mixf(G, y * A->tintg, T); B = mixf(B, y * A->tintb, T); }
            R *= black; G *= black; B *= black; if (W > 0) { R = mixf(R, 1, W); G = mixf(G, 1, W); B = mixf(B, 1, W); }
            A->ramp[l][c] = rgbf(R, G, B);
        }
    }
    A->made[0] = s_ink; A->made[1] = A->white; A->made[2] = A->tint;
}
static Vec3 s_key;      /* across, up, towards the eye */
/* once a frame, after the camera */
static void look_frame(void) {      /* once a picture, first: where the light comes from */
    const float dark = ease(.30f, 1, s_ink);
    if (s_ink != s_inkdone) {
        const Place *P = g_place; s_inkdone = s_ink;
#define K3(q) v3(q[0], q[1], q[2])
        s_key = v3_norm(v3_lerp(K3(P->key[0]), K3(P->key[1]), dark)); lk.amb = mixf(P->amb[0], P->amb[1], dark); lk.kstr = mixf(P->kstr[0], P->kstr[1], dark); lk.head = mixf(.05f, .34f, dark); lk.rimk = mixf(P->rimk[0], P->rimk[1], dark); lk.back = v3_lerp(K3(P->back[0]), K3(P->back[1]), dark);
#undef K3
    }
    lk.key = v3_add(v3_add(v3_scale(cam.R, s_key.x), v3(0, s_key.y, 0)), v3_scale(cam.F, -s_key.z));
}
/* the colours, made while the picture is prepared, side by side: of the place, whose lights live, and of a body */
static __attribute__((noinline)) void look_place(void) { place_set(g_place, ease(.30f, 1, s_ink)); }
static void look_body(int w) {
    const float seam = ease(0, .40f, s_ink), dark = ease(.30f, 1, s_ink); {
        Actor *A = &act[w]; if (A->made[0] != s_ink || A->made[1] != A->white || A->made[2] != A->tint) ramp_make(w, seam, dark);
        const float k = clampf(A->fxk, 0, 1), r = mixf(1, ELEM[A->who][0] * .9f, seam), g = mixf(.62f, ELEM[A->who][1] * .9f, seam), b = mixf(.34f, ELEM[A->who][2] * .9f, seam);
        for (int i = 0; i < 32; i++) { const float t = i / 31.0f; A->rim[i] = SPREAD(rgbf(mixf(r, A->fxr, k) * t, mixf(g, A->fxg, k) * t, mixf(b, A->fxb, k) * t)); }
    }
}
static uint8_t s_dress[2];      /* left and right: 1 is the second outfit, 2 the one for whoever has gone the road */
static uint8_t wear_ok(int d) { return (uint8_t)(d > 2 ? 0 : d); }
static const uint8_t *dress_of(int w, int id) { return s_dress[w] && ROSTER[id].alt ? ROSTER[id].alt + (s_dress[w] - 1) * 192 : g_fd[w].d.pal; }
static void body_start(int w) { act[w].b.f = &g_fd[w].fig; act[w].b.size = 1; act[w].b.own = act[w].who == 8; act[w].b.raw = act[w].who == 8 || act[w].who < 2; act[w].b.neck = act[w].who == 9 ? 1.5f : 1.08f;      /* Vesh, Brack and Ilve stay as they are; Irsa on her hands and feet looks up */
    { const float (*j)[3] = act[w].b.f->j; act[w].b.leg = j[0][1] / 0.9905f; act[w].b.arm = (v3_len(v3_sub(jv(act[w].b.f, B_FOREL), jv(act[w].b.f, B_ARML))) + v3_len(v3_sub(jv(act[w].b.f, B_HANDL), jv(act[w].b.f, B_FOREL)))) / 0.5016f; } body_soles(&act[w].b); }
static void look_start(int a, int b) {      /* who stands left and right */
    fighters_load(a, b, g_place); act[0].who = ROSTER[a].style; act[1].who = ROSTER[b].style; for (int w = 0; w < 2; w++) g_fd[w].fig.pal = dress_of(w, w ? b : a);
    for (int w = 0; w < 2; w++) { body_start(w); act[w].made[0] = -1; } s_inkdone = -1; lk.dim = 32;
}
/* Head and shoulders of a fighter, drawn from the body itself as soon as that is unpacked (the moves are not needed). It is painted on a ground of the colour bg,
 * so the soft edges fit; dots without any of the body become KEY. It lies in the room of his keys, which is free until the fight. */
#define BUST_W 64
#define BUST_H 75
#define KEY 0xF81F
_Static_assert(BUST_W * BUST_H * 2 <= sizeof g_keys[0], "room of a bust");
static float s_bust[8] = { .70f, 320, 36, .04f, .40f, .20f };
static void bust_make(int w, int id, uint16_t bg) {
    Actor *A = &act[w]; uint16_t *out = (uint16_t *)g_keys[w]; g_fd[w].id = -1; A->who = ROSTER[id].style; g_fd[w].fig.pal = dress_of(w, id); body_start(w); A->made[0] = -1; A->white = A->tint = 0; A->show = 1; const float side = w ? -1 : 1; Pose p; clip_pose(&CLIP[C_GUARD], 6, &A->b, &p);
    for (int k = 0; k < 2; k++) { p.hand[k].y -= s_bust[4]; p.hand[k].z -= s_bust[5]; }
    body_pose(&A->b, &p, v3(0, 0, 0), side * s_bust[0]); A->b.hung = false; body_hang(&A->b, true); const float was = s_ink; s_ink = .2f; const Vec3 h = A->b.at[B_HEAD]; const float d = 2.4f; cam_set(v3(h.x, h.y, d), PI, s_bust[1] * d / 2.4f, s_bust[2]); cam.pos.x += side * s_bust[3];
    s_key = v3_norm(v3(side * .75f, .55f, .8f)); lk.amb = .34f; lk.kstr = .80f; lk.head = .10f; lk.rimk = 1.5f; lk.back = v3_norm(v3(-side * .9f, .35f, -.5f)); lk.key = v3_add(v3_add(v3_scale(cam.R, s_key.x), v3(0, s_key.y, 0)), v3_scale(cam.F, -s_key.z));
    const float *E = ELEM[A->who]; A->fxk = 1; A->fxr = E[0]; A->fxg = E[1]; A->fxb = E[2]; A->fxdir = v3_norm(v3_add(v3_scale(cam.R, -side), v3(0, .3f, -.4f)));
    Work *k = &g_work[0]; look_body(w); skin_setup(w); g_mirror = g_shadow = false; face_scan(w, (Seen *)k->col); memset(g_d[!w].at, 0, sizeof g_d[!w].at); uint16_t *f = (uint16_t *)&g_work[1]; const int x0 = 64 - BUST_W / 2;
    for (int s = 0; s * 8 < BUST_H; s++) { memset(k->z, 0, sizeof k->z); for (int i = 0; i < 1024; i++) f[i] = bg; strip_faces(k, s, 0); strip_resolve(k, f); for (int y = 0; y < 8 && s * 8 + y < BUST_H; y++) for (int x = 0; x < BUST_W; x++) { const int q = (x0 + x) * 2; const uint16_t *a = k->z[y * 2] + q, *b = k->z[y * 2 + 1] + q; *out++ = a[0] | a[1] | b[0] | b[1] ? f[y * 128 + x0 + x] : KEY; } }
    s_ink = was; s_inkdone = -1; A->fxk = 0; A->made[0] = -1;
}
