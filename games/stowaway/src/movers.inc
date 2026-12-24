/* Sliders and lifts. They bear you from above and let you through from below. They are drawn into the rooms, and the way on may need them. */
static void ring_step2(Item *m); static void rings_begin(void);
static int s_ride = -1; static uint8_t s_movi[NMOVER]; static int s_movn;
static void movers_begin(void) { rings_begin(); s_ride = -1; s_movn = 0; if (is_boss(s_deck) || s_course) s_nmover = 0; for (int i = 0; i < s_nmover; i++) { Mover *q = &s_mover[i]; Item *m = put(MOVER, q->lift ? q->x0 * T + 6 : q->x0 * T + MOVW, (q->lift ? q->y1 : q->y0) * T); if (!m) return; m->lay = 0; m->state = (uint8_t)i; m->t = 0; s_movi[s_movn++] = (uint8_t)(m - s_item); } }
/* the top of a platform between two heights under a body, or a number out of the way */
static int mover_under(float x, float y0, float y1) { for (int i = 0; i < s_movn; i++) { Item *m = &s_item[s_movi[i]]; if (m->kind == MOVER && m->lay == s_lay && y0 <= m->y + .06f && y1 > m->y && fabsf(x - m->x) < MOVW + 2) return s_movi[i]; } return -1; }
static void mover_step(Item *m, int i) {
    Mover *q = &s_mover[m->state]; float qa = q->lift ? q->y0 * T : q->x0 * T + MOVW, qb = q->lift ? q->y1 * T : (q->x1 + 1) * T - MOVW, len = qb - qa, was = q->lift ? m->y : m->x; m->t += STEP * 100 / (len + 30); if (m->t > 6.2832f) m->t -= 6.2832f; float k = clampf(.5f - .66f * cosf(m->t), 0, 1), to = q->lift ? qb - k * len : qa + k * len, d = to - was; if (q->lift) m->y = to; else m->x = to; m->vx = q->lift ? 0 : d / STEP; m->vy = q->lift ? d / STEP : 0;
    if (s_ride == i && h.ground && h.state == FREE) { if (!q->lift) { s_ductok = s_small; walk_x(d); s_ductok = 0; } else if (d > 0 || room(h.x, h.y + d, h.h)) h.y = m->y; }
    if (d != 0) for (int j = 0; j < NITEM; j++) { Item *e = &s_item[j]; if (!e->kind || j == i || e->lay != m->lay || e->kind == MOVER || fabsf(e->x - m->x) > MOVW + 1 || fabsf(e->y - (q->lift ? was : m->y)) > .7f || e->vy < 0 || j == h.carry) continue; if (q->lift) e->y = to; else if (!hits(e->x + d - 4, e->y - 7, e->x + d + 4, e->y - .5f)) e->x += d; }
}
static int s_thrown; static void movers_step(void) { if (s_nhoop || s_thrown) for (int i = 0; i < NITEM; i++) if (s_item[i].kind == RING && s_item[i].lay == s_lay) ring_step2(&s_item[i]); for (int i = 0; i < s_movn; i++) if (s_item[s_movi[i]].kind == MOVER) mover_step(&s_item[s_movi[i]], s_movi[i]); }
