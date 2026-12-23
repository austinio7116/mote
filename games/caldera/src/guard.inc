/* the guardians: each has an attack of its own that says it is coming, and is tired after it. That is when to hit. */
enum { A_SHOT, A_BREATH, A_HAMMER, A_SPEARS, A_MIRROR, A_GUST, A_DUST, A_PULSE, A_RISE };
enum { G_IDLE, G_TELL, G_ACT, G_TIRED, G_BACK };
static void guard_load(void) { memset(&s_g, 0, sizeof s_g); s_g.max = s_g.hp = GUARDHP[s_realm] + 3 * s_heat; s_g.x = 64; s_g.y = 40; s_g.cd = 3; for (int i = 0; i < 6; i++) s_g.sat[i] = s_realm == 4 ? 2 : 1; if (s_realm == 4) s_g.sat[0] = 0, s_g.satt[0] = 1e9f; }
static int half(void) { return s_g.hp * 2 <= s_g.max; }
static int tired(void) { return s_g.st == G_TIRED; }
static void guard_hit(int n) {
    if (s_g.hp <= 0 || s_g.hurt > 0) return; if (HAS(M_HEAVY)) n++; if (s_pearl == P_IRON) n++; if (tired()) n += HAS(M_COUNTER) ? 3 : 1; if (s_surge > 0) n++; int was = half(); s_g.hp -= n; s_g.hurt = .4f; points(s_g.x, s_g.y - 20, 300 * n); s_shake = .15f + n * .05f; s_freeze = .03f + n * .015f; sfx(S_GHURT, .9f); spray(s_g.x, s_g.y, 12 + n * 5, 100, tired() ? BLUE : HOT); tide(4); if (tired()) pop(s_g.x, s_g.y - 28, "WHILE IT IS TIRED", 0);
    if (s_g.hp <= 0) { s_g.hp = 0; s_g.dead = .01f; s_g.st = 0; s_dark = 0; for (int i = 0; i < 8; i++) s_f[i].on = 0; sfx(S_FALL, 1); say("IT TURNS TO STONE"); points(s_g.x, s_g.y, 5000); s_freeze = .3f; s_flash = .3f; s_shake = .8f; }
    else if (half() && !was) { sfx(S_SALAM + s_realm, .9f); s_shake = .5f; say("NOW IT IS ANGRY"); s_g.cd = 1.2f; ring(s_g.x, s_g.y); }
}
static void shoot(float x, float y, float vx, float vy, int k) { for (int i = 0; i < 8; i++) if (!s_f[i].on) { s_f[i] = (Fire){ x, y, vx, vy, 1, (uint8_t)k }; return; } }
static void jam(int s, float t) { if (HAS(M_COOL)) t *= .5f; if (s_surge > 0) return; if (t > s_fl[s].burn) s_fl[s].burn = t; sfx(S_JAM, .5f); spray(s ? 82 : 46, topof(s_ch) + 122, 12, 60, HOT); }
/* where a pearl can be hit, for everything below: in the guardian's room and not on its way up */
static int here(const Ball *b) { return b->on && !b->rise && b->aim <= 0 && b->y < CH; }
static void slam(void) {
#ifdef MOTE_HOST
    if (getenv("CALDERA_LOG")) fprintf(stderr, "SLAM at %.2f x %.0f\n", (double)s_time, (double)s_g.hx);
#endif
    float hx = s_g.hx; s_shake = 1.0f; s_freeze = .07f; s_flash = .1f; sfx(S_HAMMER, 1); sfx(S_BURN, .5f); ring(hx, 112); for (int i = 0; i < 46; i++) { float a = -rf() * 3.14f; bit(hx + rf() * 24 - 12, 116, cosf(a) * (60 + rf() * 150), sinf(a) * (40 + rf() * 150), .4f + rf() * .7f, i & 1 ? HOT : RGB(255, 236, 160)); }
    for (int i = 0; i < NB; i++) { Ball *b = &s_b[i]; if (!here(b)) continue; float d = b->x - hx; if (fabsf(d) < 19 && b->y > 78) { b->vy = -290; b->vx = d < 0 ? -140 : 140; b->fresh = 0; pop(b->x, b->y - 10, "THROWN", 0); if (!b->small) s_tide = fmaxf(0, s_tide - 20); } else { b->vy -= 120 * (1 - fabsf(d) / 160); b->vx += d < 0 ? -40 : 40; } }
    if (hx < 60) jam(0, 1.1f); if (hx > 68) jam(1, 1.1f);
}
static void attack(void) {                                                 /* choose one, and give the sign */
    static const uint8_t SET[5][3] = { { A_SHOT, A_BREATH, A_BREATH }, { A_SHOT, A_HAMMER, A_HAMMER }, { A_SPEARS, A_SHOT, A_MIRROR }, { A_SHOT, A_GUST, A_DUST }, { A_PULSE, A_SHOT, A_RISE } };
    int k; do k = SET[s_realm][rnd() % (half() ? 3u : 2u)]; while (k == s_g.lastatk && rf() < .8f); s_g.lastatk = s_g.atk = k; s_g.st = G_TELL; s_g.hits = 0; const Ball *b = &s_b[0]; float bx = clampf(b->x, 22, 106);
    static const float TELL[] = { .55f, 1.1f, 1.25f, 1.15f, .8f, .9f, .9f, 1.2f, 1.3f }; s_g.st_t = TELL[k]; if (k != A_SHOT) sfx(S_SALAM + s_realm, .55f);
    if (k == A_BREATH) { s_g.aim = bx > 64 ? 94 : 34; s_g.sweep = bx > 64 ? -1 : 1; } if (k == A_HAMMER) { s_g.hx = clampf(bx, 34, 94); s_g.hy = 22; s_g.again = half(); } if (k == A_SPEARS) { s_g.mx[0] = bx; s_g.mx[1] = clampf(bx + 26 + rf() * 16, 20, 108); s_g.mx[2] = clampf(bx - 26 - rf() * 16, 20, 108); } if (k == A_GUST) s_g.sweep = rf() < .5f ? -1 : 1;
}
static void spit(float ang) { sfx(S_SPIT, .6f); shoot(s_g.x, s_g.y + 14, sinf(ang) * 66, cosf(ang) * 66, s_realm); }
static void rest(float t) { s_g.st = G_TIRED; s_g.st_t = t; }
static void act(void) {                                                    /* the sign is over */
#ifdef MOTE_HOST
    if (getenv("CALDERA_LOG")) fprintf(stderr, "ATTACK %d at %.2f\n", s_g.atk, (double)s_time);
#endif
    s_g.st = G_ACT; switch (s_g.atk) {
    case A_SHOT: { float a = atan2f((rf() < .5f ? 50 : 78) - s_g.x, 84); spit(a); if (s_realm > 1 || half()) spit(a > 0 ? a - .5f : a + .5f); if (s_realm > 2 && half()) spit(0); s_g.st = G_IDLE; } break;
    case A_BREATH: s_g.st_t = 1.7f; sfx(S_BURN, .8f); break; case A_HAMMER: s_g.st_t = .13f; break; case A_SPEARS: s_g.st_t = .42f; s_g.hy = 18; sfx(S_CRACK, .8f); break;
    case A_MIRROR: s_g.st_t = 9; s_g.real = (int)(rnd() % 3); s_g.gone[0] = s_g.gone[1] = s_g.gone[2] = 0; sfx(S_WARP, .8f); s_flash = .2f; break; case A_GUST: s_g.st_t = 2.6f; sfx(S_WARP, .5f); break; case A_DUST: s_g.st = G_IDLE; s_dark = 8; sfx(S_BURN, .6f); say("ASH FILLS THE AIR"); break;
    case A_PULSE: s_g.st_t = 1.2f; sfx(S_HEART, 1); s_shake = .4f; break; case A_RISE: s_g.st = G_IDLE; s_push -= 24; say("THE MOUNTAIN RISES"); s_shake = .8f; sfx(S_HAMMER, .8f); break; }
}
static NOINL void guardian(float dt) {
    if (s_ch < TOP || s_b[0].rise) return; if (s_g.hurt > 0) s_g.hurt -= dt; for (int k = 0; k < 6; k++) if (s_g.satt[k] > 0 && (s_g.satt[k] -= dt) <= 0 && s_g.sat[k] <= 0) s_g.sat[k] = s_realm == 4 ? 2 : 1;
    if (s_g.dead > 0) { s_g.dead += dt; if (rf() < dt * 34) spray(s_g.x + rf() * 44 - 22, s_g.y + rf() * 32 - 16, 4, 60, rf() < .6f ? BLUE : HOT); if (s_g.dead > 1.9f && s_g.dead - dt <= 1.9f) { s_shake = 1; s_flash = .2f; sfx(S_SMASH, 1); sfx(S_FALL, .7f); for (int i = 0; i < 60; i++) bit(s_g.x + rf() * 50 - 25, s_g.y + rf() * 36 - 18, rf() * 200 - 100, rf() * 160 - 130, .8f + rf(), i % 3 ? RGB(150, 156, 176) : BLUE); }
        if (s_g.dead > 3.4f) { if (s_pearl != P_CORAL) mend(1); shards(25); if (s_realm == 4) { if (s_score > s_sv.best) { s_sv.best = s_score; s_newbest = 1; } if (s_sv.maxheat < s_heat + 1 && s_heat < 5) s_sv.maxheat = (uint8_t)(s_heat + 1); save(0); go(ST_WON); sfx(S_WIN, 1); } else offer(1, 1); } return; }
    float mad = half() ? 1.3f : 1, sp = s_g.st == G_TIRED ? .25f : s_g.st == G_TELL || (s_g.st == G_ACT && s_g.atk != A_GUST) ? .3f : 1; s_g.t += dt * mad * sp; float t = s_g.t, X, Y;
    switch (s_realm) { case 0: X = 64 + 28 * sinf(t * .8f); Y = 47 + 4 * sinf(t * 2); break; case 1: X = 64 + 10 * sinf(t * .6f); Y = 44 + 2 * sinf(t * 1.3f); break; case 2: X = 64 + 14 * sinf(t * .5f); Y = 50 + 3 * sinf(t); break; case 3: X = 64 + 30 * sinf(t * .9f); Y = 48 + 11 * sinf(t * 1.7f); break; default: X = 64 + 12 * sinf(t * .6f); Y = 50 + 4 * sinf(t * 1.1f); }
    if (s_g.atk == A_BREATH && (s_g.st == G_TELL || s_g.st == G_ACT)) { X = s_g.aim; Y = 44; } if (s_g.st == G_TIRED) Y += 6; float q = fminf(1, dt * 5); s_g.x += (X - s_g.x) * q; s_g.y += (Y - s_g.y) * q;
    if (s_b[0].aim > 0 && s_g.st == G_IDLE) return; if (s_g.st == G_IDLE) { if ((s_g.cd -= dt * mad) <= 0) { s_g.cd = 3.9f - s_realm * .25f; attack(); } return; }
    s_g.st_t -= dt; const Ball *b0 = &s_b[0];
    if (s_g.st == G_TELL) { if (s_g.atk == A_HAMMER && s_g.st_t > .5f) s_g.hx += (clampf(b0->x, 34, 94) - s_g.hx) * fminf(1, dt * 3); if (s_g.atk == A_BREATH) bit(s_g.x + rf() * 60 - 30, s_g.y + 14 + rf() * 40, (rf() - .5f) * 10, -40, .3f, HOT); if (s_g.st_t <= 0) act(); return; }
    if (s_g.st == G_ACT) switch (s_g.atk) {
        case A_BREATH: s_g.aim = clampf(s_g.aim + s_g.sweep * 42 * dt, 30, 98); for (int k = 0; k < 3; k++) bit(s_g.x + rf() * 14 - 7, s_g.y + 16, rf() * 50 - 25, 170 + rf() * 120, .38f, rf() < .4f ? RGB(255, 240, 150) : HOT); for (int i = 0; i < NB; i++) { Ball *b = &s_b[i]; if (here(b) && fabsf(b->x - s_g.x) < 11 && b->y > s_g.y + 10) { b->vy += 620 * dt; b->vx += (b->x < s_g.x ? -260 : 260) * dt; } } if (s_g.x > 36 && s_g.x < 92 && fabsf(s_g.x - 64) > 8) { int s = s_g.x > 64; if (s_fl[s].burn <= .1f) jam(s, .8f); } if (s_g.st_t <= 0) rest(2.4f); break;
        case A_HAMMER: s_g.hy = 106 - (s_g.st_t > 0 ? s_g.st_t / .13f : 0) * 84; if (s_g.st_t <= 0) { s_g.hy = 106; slam(); rest(3.0f); } break;
        case A_SPEARS: { float was = s_g.hy; s_g.hy += 270 * dt; for (int i = 0; i < NB; i++) { Ball *b = &s_b[i]; if (here(b)) for (int k = 0; k < 3; k++) if (fabsf(b->x - s_g.mx[k]) < 7 && b->y > was - 8 && b->y < s_g.hy + 8) { b->vy = 210; b->vx += b->x < s_g.mx[k] ? -90 : 90; b->fresh = 0; spray(b->x, b->y, 8, 70, RGB(220, 170, 255)); } } if (s_g.hy > 122) { s_shake = .3f; sfx(S_SMASH, .8f); for (int k = 0; k < 3; k++) { spray(s_g.mx[k], 118, 12, 80, RGB(220, 170, 255)); if (s_g.mx[k] > 38 && s_g.mx[k] < 90 && fabsf(s_g.mx[k] - 64) > 5) jam(s_g.mx[k] > 64, .9f); } rest(2); } } break;
        case A_MIRROR: if (s_g.st_t <= 0 || (s_g.gone[0] + s_g.gone[1] + s_g.gone[2]) > 1) rest(1.8f); break;
        case A_GUST: for (int i = 0; i < NB; i++) if (here(&s_b[i])) s_b[i].vx += s_g.sweep * 230 * dt; if (rf() < dt * 60) bit(s_g.sweep > 0 ? 4 : 124, 10 + rf() * 110, s_g.sweep * (170 + rf() * 120), rf() * 20 - 10, .6f, RGB(230, 216, 220)); if (s_g.st_t <= 0) rest(2); break;
        case A_PULSE: { float r = (1.2f - s_g.st_t) * 115, r0 = r - 115 * dt; for (int i = 0; i < NB; i++) { Ball *b = &s_b[i]; if (!here(b)) continue; float ex = b->x - s_g.x, ey = b->y - s_g.y, d = sqrtf(ex * ex + ey * ey) + .01f; if (d > r0 - 3 && d < r + 3 && s_surge <= 0) { b->vx += ex / d * 150; b->vy += ey / d * 150; b->fresh = 0; spray(b->x, b->y, 6, 60, HOT); if (!b->small) s_tide = fmaxf(0, s_tide - 8); } } if (s_g.st_t <= 0) rest(2.2f); } break;
        default: s_g.st = G_IDLE; }
    else if (s_g.st == G_TIRED && s_g.st_t <= 0) { if (s_g.atk == A_HAMMER) { s_g.st = G_BACK; s_g.st_t = .5f; sfx(S_NUDGE, .5f); } else s_g.st = G_IDLE; }
    else if (s_g.st == G_BACK) { s_g.hy = 22 + 84 * clampf(s_g.st_t / .5f, 0, 1); if (s_g.st_t <= 0) { if (s_g.again) { s_g.again = 0; s_g.st = G_TELL; s_g.st_t = .9f; s_g.hits = 0; } else s_g.st = G_IDLE; } }
}
/* where its servants are: the Smith's fists, the Queen's shards, the Heart's stones */
static int sat_at(int k, float *x, float *y) { if (s_g.sat[k] <= 0) return 0; if (s_realm == 1) { if (k > 1 || (s_g.st && s_g.atk == A_HAMMER)) return 0; *x = s_g.x + (k ? 32 : -32); *y = s_g.y + 14 + 12 * sinf(s_time * 1.9f + k * 3.1f); return 1; } if (s_realm == 2 || s_realm == 4) { if (s_realm == 2 && s_g.st == G_ACT && s_g.atk == A_MIRROR) return 0; float a = s_g.t * (s_realm == 4 ? .9f : 1.1f) + k * 1.0472f; *x = s_g.x + cosf(a) * 32; *y = s_g.y + sinf(a) * 27; return 1; } return 0; }
static const float MIRX[3] = { 28, 64, 100 }, MIRY[3] = { 58, 40, 58 };
