/* how good a battle looks, for the computer players (sim.c, and the one inside the game on the desk). a: a position after the round has been played out on a copy */
static double judge(const State *s) {
    if (s->over == 1) return 2000 + 40 * (s->u[0].hp + s->u[1].hp + s->u[2].hp); double v = s->over < 0 ? -1500 : 0; int kill = s->goal == GOAL_AMBUSH;
    for (int i = 0; i < CREW; i++) v += s->u[i].hp * 30 + (s->u[i].hp > 0) * 45 - ((s->u[i].fl & F_OVER) ? 12 : 0) - ((s->u[i].fl & F_NET) ? 14 : 0);
    for (int i = FOE0; i < NU; i++) if (s->u[i].k) { const Unit *u = &s->u[i]; int boss = IS_BOSS(u->k) && s->goal == GOAL_BOSS; v -= boss ? u->hp * 42 : 14 + u->hp * (kill ? 14 : 7) + (u->k == K_GNAW || u->k == K_PIPER) * 12 + kill * 20; if (boss || kill) { int n = 99; for (int j = 0; j < CREW; j++) if (s->u[j].hp > 0) { int q = abs(s->u[j].x - u->x) + abs(s->u[j].y - u->y); if (q < n) n = q; } v -= n; } }
    for (int i = HOOK0; i < FOE0; i++) if (s->u[i].k) { v -= s->u[i].k == K_FOLK ? 80 - s->u[i].hp * 20 : (s->goal == GOAL_BOSS ? 50 : 75) * s->u[i].hp; int n = 99; for (int j = 0; j < CREW; j++) if (s->u[j].hp > 0) { int q = abs(s->u[j].x - s->u[i].x) + abs(s->u[j].y - s->u[i].y); if (q < n) n = q; } v -= 4 * n; }
    v -= s->lost * 260 + (s->goal == GOAL_AMBUSH) * s->left * 25; if (s->temper > 2) v -= (s->temper - 2) * (s->temper - 2) * 9; return v;
}
