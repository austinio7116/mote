/* What the text files cannot say: C of the characters. var[0] of a fighter who has been struck by a bell counts down while he rings. */
static void tollen_step(FkFight *g, int who) { int16_t *v = &g->f[!who].var[0]; if (*v) (*v)--; }
static void tollen_hit(FkFight *g, int who, int mv, bool guarded) {      /* special bells make the other ring; the next heavy blow then strikes harder */
    FkFighter *v = &g->f[!who]; const FkMove *m = &fk_char(&g->f[who])->move[mv]; if (guarded) return;
    if (m->kind == FK_SPECIAL) v->var[0] = 240;
    else if (m->kind == FK_HEAVY && v->var[0]) { v->var[0] = 0; const int more = g->train && v->hp < 41 ? 0 : 40; if (v->hp > more) v->hp = (int16_t)(v->hp - more); else if (v->hp > 0) v->hp = 1; g->f[who].dealt = (int16_t)(g->f[who].dealt + more); v->stop = (uint8_t)(v->stop + 6); fk_tell(g, FK_EV_EFFECT, who, EFFECT_RING, 0, v->x >> 8, (v->y >> 8) - 40); }
}
#define TOLLEN_ON_STEP tollen_step
#define TOLLEN_ON_HIT tollen_hit
