/* the first place: a breaking dock. The planet lies to the east */
static void stairs(float x0, float y0, float x1, float y1, int n, float f0, float f1, float c, int along) { for (int i = 0; i < n; i++) { const float a = (float)i / n, b = (float)(i + 1) / n, f = f0 + (f1 - f0) * (i + 1) / n; if (along) box_(NEW, L_TRIM, x0, y0 + (y1 - y0) * a, x1, y0 + (y1 - y0) * b, f, c); else box_(NEW, L_TRIM, x0 + (x1 - x0) * a, y0, x0 + (x1 - x0) * b, y1, f, c); } }
static NOINL void dock(void) {
    s_np = s_ns = s_nlamp = s_over = 0; s_lx = -19; s_ly = -7;
    box_(NEW, L_VOID, 18.6f, -7, 33, 22, 0, 0); box_(NEW, L_VOID, 4, 22.6f, 33, 45, 0, 0);
    /* the hall: a sunk floor, decks along the west, a ceiling carried by beams */
    box_(NEW, L_HALL, 0, 0, 18, 22, 0, 6); SHAPE(NEW, L_HALL, 0, 6, { 0, 0 }, { 0, 3 }, { 3, 0 }) SHAPE(SOLID, -1, 0, 0, { 0, 0 }, { 3, 0 }, { 0, 3 }) SHAPE(SOLID, -1, 0, 0, { 18, 22 }, { 15.6f, 22 }, { 18, 19.6f })
    box_(NEW, L_HALL, 0, 7, 5, 22, 1.25f, 6); box_(NEW, L_HAZ, 4.6f, 7, 5, 22, 1.25f, 6); box_(NEW, L_HAZ, 0, 7, 4.6f, 7.4f, 1.25f, 6); stairs(1, 5, 4, 7, 4, 0, 1.25f, 6, 1); stairs(6.6f, 15, 5, 18, 4, 0, 1.25f, 6, 0);
    /* the pit, with its rim and a way down */
    ring_(NEW, L_HAZ, 11, 11, 3.7f, 8, .5f, .0f, 6); ring_(NEW, L_CORE, 11, 11, 3.2f, 8, .5f, -1.5f, 6); stairs(10, 14.4f, 12, 12.4f, 5, 0, -1.5f, 6, 1);
    for (int i = 0; i < 4; i++) { const float x = i & 1 ? 15.2f : 7.3f, y = i & 2 ? 17.8f : 4.6f; ring_(NEW, L_TRIM, x, y, .95f, 8, .5f, .3f, 6); ring_(SOLID, L_PIPE, x, y, .6f, 8, .5f, 0, 0); }
    for (int i = 0; i < 4; i++) box_(CEILING, -1, 0, 2.2f + i * 5.5f, 18, 2.9f + i * 5.5f, 0, 5.1f); box_(CEILING, L_HALL, 5.4f, 0, 6.6f, 22, 0, 5.1f);
    /* three great windows to the east, splayed, each with a bar down the middle */
    for (int i = 0; i < 3; i++) { const float y = 2.6f + i * 5.6f; const float q[4][2] = { { 18, y }, { 18.6f, y + .5f }, { 18.6f, y + 3.7f }, { 18, y + 4.2f } }; paint(NEW, L_TRIM, .7f, 4.7f, 4, q); box_(SOLID, L_TRIM, 18.32f, y + 2.02f, 18.48f, y + 2.18f, 0, 0); }
    /* lamps let into the walls */
    for (int i = 0; i < 3; i++) { box_(NEW, L_LAMP, -.14f, 8 + i * 6 - (i == 1 ? 2.2f : 0), 0, 10 + i * 6 - (i == 1 ? 2.2f : 0), 2.25f, 4.25f); lamp(.5f, 9 + i * 6 - (i == 1 ? 2.2f : 0), 3.3f, 5.5f, .95f); }
    box_(NEW, L_LAMP, 4, 22, 6, 22.14f, 2.2f, 4.2f); lamp(5, 21.5f, 3.2f, 6, 1); box_(NEW, L_LAMP, 13, -.14f, 15, 0, 1.2f, 3.2f); lamp(14, .5f, 2.2f, 6, .9f); lamp(11, 11, -.4f, 4.4f, 1.1f);
    /* crates */ box_(NEW, L_BOX, 15, 9, 16.4f, 10.4f, 1.25f, 6); box_(NEW, L_BOX, 15.3f, 10.4f, 16.3f, 11.4f, .75f, 6); SHAPE(NEW, L_BOX, 1.0f, 6, { 6.6f, 8.2f }, { 7.9f, 7.7f }, { 8.4f, 9.0f }, { 7.1f, 9.5f }) box_(NEW, L_BOX, 1.0f, 19.5f, 2.3f, 20.8f, 2.4f, 6);
    /* the lock you come out of */ box_(NEW, L_DOOR, 8.5f, -.6f, 11, 0, 0, 3); box_(NEW, L_PIPE, 7.5f, -5.4f, 12, -.6f, 0, 3.4f); SHAPE(SOLID, -1, 0, 0, { 7.5f, -5.4f }, { 8.7f, -5.4f }, { 7.5f, -4.2f }) SHAPE(SOLID, -1, 0, 0, { 12, -5.4f }, { 12, -4.2f }, { 10.8f, -5.4f }) box_(NEW, L_LAMP, 11.9f, -3.6f, 12.04f, -1.6f, .8f, 2.8f); lamp(11.5f, -2.6f, 1.8f, 4, 1);
    /* out on the hull: a deck with a rail, a stair of plates, hull that broke away */
    box_(NEW, L_DOOR, 11.5f, 22, 14.5f, 22.6f, 0, 3.1f); SHAPE(NEW, L_OUTHAZ, .75f, 7, { 7, 22.6f }, { 22, 22.6f }, { 27, 28 }, { 23.5f, 36 }, { 12, 36 }, { 7, 31 }) SHAPE(NEW, L_OUT, 0, 7, { 7.35f, 22.6f }, { 21.85f, 22.6f }, { 26.6f, 28 }, { 23.25f, 35.65f }, { 12.15f, 35.65f }, { 7.35f, 30.85f })
    box_(NEW, L_OUTBOX, 9, 26, 11.4f, 27.6f, 1.3f, 7); box_(NEW, L_OUTBOX, 9.6f, 27.6f, 11, 28.8f, .8f, 7); ring_(NEW, L_HULL, 18.5f, 30, 2.6f, 8, .5f, .6f, 7); ring_(NEW, L_HULL, 18.5f, 30, 1.9f, 8, .5f, 1.1f, 7); ring_(NEW, L_HULL, 18.5f, 30, .8f, 6, 0, 3.4f, 7); SHAPE(NEW, L_HULL, 2.2f, 7, { 29, 30 }, { 32, 31 }, { 31, 38 }, { 28.5f, 36 }) SHAPE(NEW, L_HULL, 4.6f, 7, { 29.8f, 32 }, { 31.4f, 32.4f }, { 30.8f, 35 }, { 29.6f, 34.6f }) box_(NEW, L_HULL, 24, 8, 27, 12, -1.6f, 7); box_(NEW, L_HULL, 25, 9, 26.4f, 11, 1.4f, 7);
    lamp(13, 24, 2.8f, 5, .9f); lamp(18.5f, 27.2f, 2, 4.5f, .7f);
    /* west: a bent passage to the pump room */
    box_(NEW, L_DOOR, -.7f, 16.2f, 0, 18.8f, 1.25f, 4.2f); SHAPE(NEW, L_GRATE, 1.25f, 4.4f, { -.7f, 16.2f }, { -.7f, 18.8f }, { -4, 18.8f }, { -5, 16.2f }) SHAPE(NEW, L_PIPE, 1.25f, 4.4f, { -5, 16.2f }, { -4, 18.8f }, { -7.4f, 22.6f }, { -9.5f, 20.6f }) lamp(-3, 17.5f, 3.8f, 4.5f, .8f);
    ring_(NEW, L_HALL, -12, 25, 5.6f, 8, .5f, 1.25f, 5.6f); ring_(NEW, L_GRATE, -12, 25, 4.2f, 8, .5f, .85f, 6.6f); ring_(NEW, L_TRIM, -12, 25, 2.1f, 8, .5f, 1.2f, 6.6f); ring_(SOLID, L_CORE, -12, 25, 1.35f, 8, .5f, 0, 0); for (int i = 0; i < 8; i++) lamp(-12 + 2.4f * cosf(i * .785f), 25 + 2.4f * sinf(i * .785f), 2.6f, 4.2f, .5f);
}
