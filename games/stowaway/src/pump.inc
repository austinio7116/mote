/* The pump and the float ray. */
/* ---- the pump: B drinks a pool, B again lets it out where you aim: water puts flames out and makes rock of lava, lava burns. It holds eight squares of one or the other */
#define TANK (72 * FULL)
static int s_tank, s_tankk, s_pumpm; static float s_pumpt; static int16_t s_jet_[26][2]; static int s_jetn;      /* s_pumpm: 1 drinks, 2 lets out */
static void pump_use(void) {
    if (s_pumpm) return; if (s_tank) { s_pumpm = 2; s_pumpt = 0; s_toolt = s_time + .3f; return; }
    for (int k = 0; k < 40 && !s_lay; k += 4) for (int j = -8; j < 40; j += 4) { float x = h.x + h.face * k, y = h.y + j; int q = liq(x, y); if (!q || solid(cellof(x), cellof(y)) || !in_sight(h.x, h.y - 8, x, y - 2)) continue; s_wetk = s_tankk = q; pool_find(cellof(x), cellof(y)); s_wetk = WATER; s_poolt = 0; s_pumpm = 1; s_pumpt = 0; s_toolt = s_time + .3f; return; }
    sfx(S_NO, 1);
}
static int spill1(int X, int Y, int kind, int n, int tall) {      /* as much as goes in here and above */
    for (int k = 0; k < tall && n > 0; k++, Y--) { if ((unsigned)X >= LW || Y < 1 || solid(X / 3, Y / 3)) break; int v = s_liq[Y][X]; if (v && (v & 0x30) != kind) break; int c = v & 15, m = FULL - c < n ? FULL - c : n; if (m > 0) { s_liq[Y][X] = (uint8_t)(kind | SPILT | (c + m)); n -= m; } } return n;
}
static int spill(int X, int Y, int kind, int n) { for (int tall = 2; tall < 10 && n > 0; tall += 3) for (int d = 0; d < 7 && n > 0; d++) { int x = X + (d & 1 ? d / 2 + 1 : -d / 2); if (d && (solid(x / 3, Y / 3) || !in_sight(X * 4 + 2, Y * 4 + 2, x * 4 + 2, Y * 4 + 2))) continue; n = spill1(x, Y, kind, n, tall); } return n; }
static void quench(Item *m) { float x = m->x, y = m->y; int k = m->kind; m->kind = HUSK; m->state = (uint8_t)k; m->t = 0; sfx(S_STEAM, 1); for (int i = 0; i < 9; i++) bit(1, x + rnd(-5, 5), y - 6, rnd(-14, 14), rnd(-60, -24), rnd(.5f, 1), RGB(216, 232, 240), 3); }
static NOINL void pump_step(void) {
    s_jetn = 0; if (!s_pumpm) return; if (s_tool != G_PUMP || h.state != FREE || h.hurt > 0 || s_lay) { s_pumpm = 0; return; } s_pumpt += STEP; float mx = h.x + h.face * 8, my = h.y - 7; int col = s_tankk == LAVA; if (s_pour <= 0) { sfx(S_POUR, .7f); s_pour = .13f; }
    if (s_pumpm == 1) {
        int want = 9, x0 = 0, y0 = -1; if (want > TANK - s_tank) want = TANK - s_tank; for (int Y = 0; Y < PW * 3 && want > 0; Y++) { uint32_t row = s_pool_[Y / 3]; if (!row) continue; for (int X = 0; X < PW * 3 && want > 0; X++) { if (!(row >> (X / 3) & 1)) continue; int cx = s_poolx * 3 + X, cy = s_pooly * 3 + Y; if ((unsigned)cx >= LW || (unsigned)cy >= LH) continue; int v = s_liq[cy][cx], c = v & 15; if (!c || (v & 0x30) != s_tankk) continue; int m = c < want ? c : want; s_liq[cy][cx] = c > m ? (uint8_t)((v & 0x70) | (c - m)) : 0; want -= m; s_tank += m; if (y0 < 0 || abs(cx * 4 - (int)h.x) < abs(x0 - (int)h.x)) { x0 = cx * 4; y0 = cy * 4; } } }
        if (y0 >= 0) for (int k = 0; k < 2; k++) { float u = rnd(0, 1), x = x0 + (mx - x0) * u, y = y0 + (my - y0) * u - 10 * u * (1 - u); bit(0, x, y, (mx - x) * 3, (my - y) * 3, .22f, col ? k ? RGB(255, 214, 96) : RGB(255, 132, 40) : k ? RGB(232, 250, 255) : RGB(124, 208, 246), 2); }
        if (y0 < 0 || s_tank >= TANK || s_pumpt > 1.6f) { s_pumpm = 0; s_toolt = s_time + .3f; sfx(S_FULL, 1); } return;
    }
    int up = in.my < 0, dn = in.my > 0, n = s_tank < 9 ? s_tank : 9; float x = dn ? h.x : mx, y = dn ? h.y - 3 : my, vx = up ? h.face * 62 : dn ? h.face * 12 : h.face * 215, vy = up ? -330 : dn ? 200 : -70; int lx = (int)(x * .25f), ly = (int)(y * .25f), end = 0;
    for (int k = 0; k < 104 && !end; k++) { if (!(k & 3) && s_jetn < 26) { s_jet_[s_jetn][0] = (int16_t)x; s_jet_[s_jetn++][1] = (int16_t)y; } x += vx * .011f; y += vy * .011f; vy += 620 * .011f; int X = (int)(x * .25f), Y = (int)(y * .25f); if ((unsigned)X >= LW || (unsigned)Y >= LH) break; int v = s_liq[Y][X]; if (solid(X / 3, Y / 3)) { glass(X / 3, Y / 3); break; } if (v & 15) { if ((v & 0x30) == s_tankk) { lx = X; ly = Y; } end = 1; break; } lx = X; ly = Y;
        if (k & 3) continue; for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!m->kind || m->lay != s_lay || i == h.carry || fabsf(m->x - x) > 8 || y < m->y - 15 || y > m->y + 2) continue; if (col) { if (can_shock(m) && m->kind != EMBER) { if (m->kind == GUARD) m->state = 2; if (m->kind == CHARGER) m->state = 3; beaten(m, h.face * 60); } else if (m->kind == KEG && m->state != 3) { m->state = 3; m->t = .15f; } } else if (m->kind == JET) quench(m); else if (m->kind == EMBER) { beaten(m, h.face * 60); sfx(S_STEAM, .8f); } else if (FOE(m->kind) && m->kind < TRADER && !buried(m)) { m->vx = toward(m->vx, h.face * 120, 1400 * STEP); if (!hits(m->x + h.face * 6, m->y - 9, m->x + h.face * 7, m->y - 2)) m->x += h.face * 55 * STEP; } } }
    int left = spill(lx, ly, s_tankk, n); if (left == n && s_pumpt > .5f && (left = spill(lx - h.face, ly, s_tankk, n)) == n) left = 0; s_tank -= n - left;      /* no room at all: it runs away */ if (rnd(0, 1) < .6f) bit(3, lx * 4 + 2, ly * 4, rnd(-70, 70), rnd(-120, -30), rnd(.25f, .5f), col ? RGB(255, 190, 70) : RGB(206, 238, 250), 1);
    if (dn && !h.ground) { h.vy = fminf(h.vy, 14); h.rising = 0; } else if (!up && !dn) h.vx -= h.face * 260 * STEP; if (s_tank <= 0) { s_tank = 0; s_pumpm = 0; s_toolt = s_time + .3f; }
}
/* ---- the float ray: what it hits falls upwards for a while, then comes down again. A creature hangs helpless; a crate carries whoever stands on it */
#define NFL 6
#define FLOAT_T 5.f
static struct { int8_t i; uint8_t k, fell; float t, y; } s_fl[NFL]; static float s_rayt; static int16_t s_ray[4]; static int s_onfl = -1;
static int floats(int i) { for (int k = 0; k < NFL; k++) if (s_fl[k].t > 0 && s_fl[k].i == i && s_fl[k].k == s_item[i].kind) return 1; return 0; }
static int can_float(const Item *m) { int k = m->kind; return (FOE(k) && k < TRADER && !buried(m) && k != SWARM && !fixed(k)) || k == KEG || k == POT || k == COIN || k == BIG || k == MOREB || k == MORER || k == GEAR || k == CORE || k == BOMB || k == EGG; }
static NOINL void ray_use(void) {
    s_toolt = s_time + .45f; int up = in.my < 0, dn = in.my > 0; float x = up || dn ? h.x : h.x + h.face * 7, y = dn ? h.y - 1 : up ? h.y - 13 : h.y - 7, dx = up || dn ? 0 : h.face * 3, dy = up ? -3 : dn ? 3 : 0; s_ray[0] = (int16_t)x; s_ray[1] = (int16_t)y; s_rayt = .2f; sfx(TWO ? S_NO : S_FLOAT, 1); int got = -1; if (TWO) { s_rayt = 0; return; }
    for (int k = 0; k < 36 && got < 0; k++) { x += dx; y += dy; int tx = cellof(x), ty = cellof(y); if (at(tx, ty) == 'k') { Item *m = put(BLOCK, tx * T + 6, ty * T + T); if (m) { m->dir = 'k'; m->state = 9; m->t = 0; put_tile(tx, ty, '.'); got = (int)(m - s_item); } break; } if (solid(tx, ty)) break; for (int i = 0; i < NITEM && got < 0; i++) { Item *m = &s_item[i]; if (m->kind && m->lay == s_lay && i != h.carry && can_float(m) && fabsf(m->x - x) < 7 && y > m->y - 14 && y < m->y + 2) got = i; } }
    s_ray[2] = (int16_t)x; s_ray[3] = (int16_t)y; sparks(x, y, 6, 60, RGB(190, 255, 150)); if (got < 0) return; int s = 0; for (int k = 0; k < NFL; k++) { if (s_fl[k].t > 0 && s_fl[k].i == got) { s = k; break; } if (s_fl[k].t < s_fl[s].t) s = k; } if (s_fl[s].t > 0 && s_item[s_fl[s].i].kind == BLOCK && s_fl[s].i != got) s_item[s_fl[s].i].state = 1; s_fl[s].i = (int8_t)got; s_fl[s].k = s_item[got].kind; s_fl[s].t = FLOAT_T; s_fl[s].y = s_item[got].y; s_fl[s].fell = 0; if (s_item[got].kind != BLOCK && s_item[got].state == 0 && !FOE(s_item[got].kind)) s_item[got].state = s_item[got].kind == KEG || s_item[got].kind == POT ? 0 : s_item[got].state;
}
static int float_under(float y0, float y1, float *top) { for (int k = 0; k < NFL; k++) { if (s_fl[k].t <= 0 || s_fl[k].k != BLOCK) continue; const Item *m = &s_item[s_fl[k].i]; float t = m->y - 12; if (m->kind == BLOCK && m->state == 9 && y0 <= t + .06f && y1 > t && fabsf(h.x - m->x) < 6 + HALF - 1) { *top = t; return k; } } return -1; }
static void rise(Item *m, float v) {      /* a step upwards, till the ceiling */
    float half = m->kind == BLOCK ? 5.4f : m->kind == SPLIT || m->kind == CHARGER ? 6 : FOE(m->kind) ? 5.4f : 4, tall = m->kind == BLOCK || FOE(m->kind) ? 11.9f : 10, d = v * STEP; if (hits(m->x - half, m->y - tall - d, m->x + half, m->y - .1f)) { if (m->kind != BLOCK && FOE(m->kind)) { int c = cellof(m->y - tall - d - 2); if (at(cellof(m->x), c) == 'V') { beaten(m, 0); return; } } d = 0; }
    if (m->kind == BLOCK && s_onfl >= 0 && &s_item[s_fl[s_onfl].i] == m) { if (d > 0 && hits(h.x - HALF, h.y - h.h - d, h.x + HALF, h.y - .05f)) d = 0; h.y -= d; } m->y -= d;
}
static NOINL void ray_step(void) {
    if (s_rayt > 0) s_rayt -= STEP; for (int k = 0; k < NFL; k++) { if (s_fl[k].t <= 0 && !s_fl[k].fell) continue; Item *m = &s_item[s_fl[k].i]; if (m->kind != s_fl[k].k || m->lay != s_lay) { s_fl[k].t = 0; s_fl[k].fell = 0; continue; }
        if (s_fl[k].fell) { if (m->vy == 0 || liq(m->x, m->y - 3)) { if (m->y - s_fl[k].y > 40 && !liq(m->x, m->y - 3)) { sfx(S_THUD, 1); if (m->kind == CHARGER) m->state = 3; if (m->kind == GUARD) m->state = 2; beaten(m, 0); } s_fl[k].fell = 0; } continue; }
        s_fl[k].t -= STEP; if (rnd(0, 1) < .16f) bit(0, m->x + rnd(-6, 6), m->y + rnd(-3, 2), 0, rnd(-46, -20), rnd(.3f, .6f), rnd(0, 1) < .5f ? RGB(190, 255, 150) : RGB(96, 200, 110), 1);
        if (s_fl[k].t <= 0) { s_fl[k].t = 0; m->vy = 1; if (m->kind == BLOCK) { m->state = 1; if (s_onfl == k) s_onfl = -1; } else if (FOE(m->kind)) { s_fl[k].fell = 1; s_fl[k].y = m->y; } continue; }
        float v = FLOAT_T - s_fl[k].t; v = m->kind == BLOCK ? fminf(34, v * 90) : fminf(52, v * 150); m->vy = 0; m->vx *= .96f; rise(m, v); }
}
static void pump_reset(void) { s_pumpm = 0; s_jetn = 0; memset(s_fl, 0, sizeof s_fl); s_onfl = -1; s_rayt = 0; }
