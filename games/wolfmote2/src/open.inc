/* Pictures of the dungeon are packed.  Walls, doors, floor and ceiling of a floor are opened when it is loaded; two of them lie where the light is worked out, which is only needed before.
   Furniture, things to pick up and fire are opened in the size in which they are seen, and stay until the room is needed for others. */
#define TBIG 21504      /* a wall and its two smaller sizes */
#define POOL 32768
static uint8_t *g_tm[5], g_pool[POOL]; static Tx g_tx[5]; static const Tx *g_tk[5]; static int g_nopen, g_nofit;
static void open_room(void) { g_tm[0] = mote->alloc(TBIG); g_tm[1] = mote->alloc(TBIG); g_tm[2] = (uint8_t *)ltmp; g_tm[3] = g_tm[2] + TBIG; g_tm[4] = mote->alloc(TBIG / 4); }
static void tex_open(void) {
    if (tx_a == &g_tx[0]) return; const Tx **const W[5] = { &tx_a, &tx_b, &tx_door, &tx_floor, &tx_ceil };
    for (int i = 0; i < 5; i++) { const Tx *t = *W[i]; const Od *o = i == 2 ? &od : i == 3 ? &of : i == 4 ? &oc : t == &v_rubble || t == &v_black || t == &v_moss || t == &v_brown ? &ov : &ow;
        if (g_tk[i] != t || i == 2 || i == 3) { uint8_t *d = g_tm[i]; int n = i == 4 ? 64 : 128; for (int m = 0; m < 3; m++, n >>= 1) { lz(d, t->m[m], n * n, n, o); g_tx[i].m[m] = d; d += n * n; } g_tx[i].pal = t->pal; g_tk[i] = t; } *W[i] = &g_tx[i]; }
}
static const struct { const Fr *f; uint8_t n; const Od *o; } PK[] = { { props_f, 24, &op }, { gside_f, 9, &og }, { ammo3_f, 3, &og }, { silverkey_f, 1, &og }, { fx_boom_f, 8, &ox }, { fx_puff_f, 4, &ox }, { fx_blood_f, 4, &ox }, { fx_flash_f, 4, &ox }, { fx_fire_f, 3, &ox }, { fx_plasma_f, 2, &ox }, { fx_ball_f, 1, &ox } };
#define NOP 72
static struct { const uint8_t *k; int at, n; uint32_t t; Fr fr; } g_op[NOP]; static int g_opat; static uint32_t g_opt;
static void spr_open(void) {
    g_opt++; for (int i = 0; i < nspr; i++) { Spr *s = &spr[i]; const Fr *f = s->f; const Od *o = 0; for (unsigned j = 0; j < sizeof PK / sizeof *PK; j++) if (f >= PK[j].f && f < PK[j].f + PK[j].n) { o = PK[j].o; break; } if (!o) continue;
        int m = s->k >= .8f || !f->m[1] ? 0 : s->k >= .4f || !f->m[2] ? 1 : 2, h = f->h >> m, n = (f->w >> m) * h, e = -1, z = -1; for (int j = 0; j < NOP; j++) { if (g_op[j].k == f->m[m]) { e = j; break; } if (!g_op[j].k) z = j; }
        if (e < 0) { int at = g_opat, turn = 0, ok = 0; for (int go = 0; go < 2 * NOP && !ok; go++) { if (at + n > POOL) { at = 0; if (turn++) break; } ok = 1; for (int j = 0; j < NOP; j++) if (g_op[j].k && g_op[j].t == g_opt && g_op[j].at < at + n && at < g_op[j].at + g_op[j].n) { at = g_op[j].at + g_op[j].n; ok = 0; } }
            if (ok) for (int j = 0; j < NOP; j++) if (g_op[j].k && g_op[j].at < at + n && at < g_op[j].at + g_op[j].n) { g_op[j].k = 0; z = j; } if (z < 0) for (int j = 0; j < NOP; j++) if (g_op[j].t != g_opt) { z = j; break; }
            if (!ok || z < 0) { s->x1 = s->x0; g_nofit++; continue; } lz(g_pool + at, f->m[m], n, h, o); g_nopen++; g_opat = at + n; e = z; g_op[e].k = f->m[m]; g_op[e].at = at; g_op[e].n = n; g_op[e].fr = *f; g_op[e].fr.m[m] = g_pool + at; }
        g_op[e].t = g_opt; s->f = &g_op[e].fr; }
}
