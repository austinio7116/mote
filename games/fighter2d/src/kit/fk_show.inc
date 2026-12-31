/* Practice: boxes, frame data, and how far ahead a blow leaves you, measured in the running fight. Needs the engine (mote). */
static void fk_frame(uint16_t *fb, int l, int t, int r, int b, uint16_t c, bool fill) {      /* a box: its edge, and every second point inside */
    for (int y = t < 0 ? 0 : t; y < b && y < 128; y++) for (int x = l < 0 ? 0 : l; x < r && x < 128; x++) if (y == t || y == b - 1 || x == l || x == r - 1 || (fill && ((x ^ y) & 1))) fb[y * 128 + x] = c;
}
static void fk_box(uint16_t *fb, const FkCam *m, int floor, FkArea a, uint16_t c, bool fill) { fk_frame(fb, fk_sx(m, a.l * FK_ONE), fk_sy(m, a.t * FK_ONE, floor), fk_sx(m, a.r * FK_ONE), fk_sy(m, a.b * FK_ONE, floor), c, fill); }
static void fk_show_boxes(uint16_t *fb, const FkFight *g, const FkCam *m, int floor) {      /* green: can be hit. white: body. red: hits. blue: throws */
    for (int w = 0; w < 2; w++) {
        const FkFighter *f = &g->f[w]; const FkChar *c = fk_char(f); const FkPic *p = &c->pic[fk_picture(g, f)]; const int tall = fk_is_low(f) ? c->low : c->tall;
        fk_box(fb, m, floor, (FkArea){ (f->x >> 8) - c->width / 2, (f->y >> 8) - tall, (f->x >> 8) + c->width / 2, f->y >> 8 }, 0xFFFF, false);
        if (fk_open(g, f)) for (int i = 0; i < p->nhurt; i++) fk_box(fb, m, floor, fk_area(f->x, f->y, f->face, p->hurt[i]), 0x2FE5, false);
        const FkMove *v = fk_move(f); if (v) for (int i = 0; i < v->nhit; i++) if (f->t >= v->hit[i].from && f->t <= v->hit[i].to) fk_box(fb, m, floor, fk_area(f->x, f->y, f->face, v->hit[i].box), v->hit[i].hold ? 0x3DFF : 0xF9A6, true);
    }
    for (int i = 0; i < FK_SHOTS; i++) if (g->shot[i].on) { const FkShot *s = &g->shot[i]; fk_box(fb, m, floor, fk_area(s->x, s->y, s->face, fk_char(&g->f[s->owner])->shot[s->kind].hit.box), 0xF9A6, true); }
}
typedef struct { int16_t move, ahead, hits, damage; uint8_t open, a, b; } FkGauge;      /* the last blow of the left fighter */
static bool fk_busy(const FkFighter *f) { return !(f->state <= FK_CROUCH || f->state == FK_AIR); }
static void fk_gauge(FkGauge *q, const FkFight *g) {      /* call after every fk_step */
    const FkFighter *f = &g->f[0], *o = &g->f[1]; if (f->state == FK_ATTACK) { q->move = f->move; if (f->t < 2 && !o->combo) q->damage = q->hits = 0; }
    for (int i = 0; i < g->nev; i++) if (g->ev[i].who == 0 && (g->ev[i].what == FK_EV_HIT || g->ev[i].what == FK_EV_GUARD)) { q->open = 1; q->a = q->b = 0; if (g->ev[i].what == FK_EV_HIT) { q->hits = o->combo; q->damage = f->dealt; } }
    if (!q->open) return;
    const bool x = fk_busy(f), y = fk_busy(o); if (x && !y) q->b++; else if (y && !x) q->a++; else if (!x && !y) { q->ahead = (int16_t)(q->a - q->b); q->open = 0; }
}
