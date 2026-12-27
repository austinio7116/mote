/* made by design/fol_bake.py from the sounds chosen in design/recipes*.txt: do not edit */
static const Stk F_step[] = { { .kind = K_BODY, .at = 0.f, .f0 = 150.f, .mat = HULL_, .dec = 0.035f, .amp = 0.8f }, { .kind = K_BODY, .at = 0.012f, .f0 = 235.f, .mat = HULL_, .dec = 0.02f, .amp = 0.3f } };
static const Stk F_jump[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 330.f, .f1 = 494.f, .dec = 0.1f, .amp = 1.f, .atk = 0.002f } };
static const Stk F_leap[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 330.f, .f1 = 494.f, .dec = 0.1f, .amp = 1.f, .atk = 0.002f } };
static const Stk F_land[] = { { .kind = K_BODY, .at = 0.f, .f0 = 415.f, .mat = HULL_, .dec = 0.03f, .amp = 0.8f }, { .kind = K_BODY, .at = 0.022f, .f0 = 520.f, .mat = HULL_, .dec = 0.022f, .amp = 0.4f } };
static const Stk F_thud[] = { { .kind = K_BODY, .at = 0.f, .f0 = 62.f, .mat = SKIN_, .dec = 0.14f, .amp = 1.f }, { .kind = K_BODY, .at = 0.f, .f0 = 130.f, .mat = HULL_, .dec = 0.16f, .amp = 0.7f }, { .kind = K_AIR, .at = 0.f, .f0 = 1200.f, .f1 = 300.f, .q = 0.7f, .atk = 0.003f, .dec = 0.12f, .amp = 0.5f }, { .kind = K_AIR, .at = 0.05f, .f0 = 3000.f, .f1 = 1800.f, .q = 0.8f, .atk = 0.01f, .dec = 0.15f, .amp = 0.12f, .grain = 70.f } };
static const Stk F_ledge[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1250.f, .mat = THIN_, .dec = 0.035f, .amp = 0.3f }, { .kind = K_AIR, .at = 0.f, .f0 = 1905.f, .f1 = 1689.f, .q = 1.7f, .atk = 0.003f, .dec = 0.025f, .amp = 0.7f } };
static const Stk F_line[] = { { .kind = K_BEAST, .at = 0.f, .f0 = 44.f, .f1 = 70.f, .mat = B_CREAK, .atk = 0.03f, .dec = 0.12f, .amp = 1.f, .grain = 1.5f, .q = 0.6f } };
static const Stk F_pick[] = { { .kind = K_BODY, .at = 0.f, .f0 = 494.f, .mat = BELL_, .dec = 0.09f, .amp = 0.6f }, { .kind = K_BODY, .at = 0.05f, .f0 = 659.f, .mat = BELL_, .dec = 0.12f, .amp = 0.5f } };
static const Stk F_rope[] = { { .kind = K_AIR, .at = 0.f, .f0 = 500.f, .f1 = 1500.f, .q = 1.4f, .atk = 0.05f, .dec = 0.12f, .amp = 1.f } };
static const Stk F_hook[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1180.f, .mat = THIN_, .dec = 0.1f, .amp = 0.5f }, { .kind = K_AIR, .at = 0.f, .f0 = 1800.f, .f1 = 1600.f, .q = 1.5f, .atk = 0.001f, .dec = 0.01f, .amp = 0.3f } };
static const Stk F_swing[] = { { .kind = K_AIR, .at = 0.f, .f0 = 650.f, .f1 = 1300.f, .q = 3.06f, .atk = 0.06f, .dec = 0.06f, .amp = 1.f }, { .kind = K_BODY, .at = 0.05f, .f0 = 1480.f, .mat = THIN_, .dec = 0.09f, .amp = 0.05f } };
static const Stk F_hit[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1608.f, .f1 = 900.f, .q = 1.36f, .atk = 0.001f, .dec = 0.035f, .amp = 1.f }, { .kind = K_BODY, .at = 0.f, .f0 = 430.f, .mat = WOOD_, .dec = 0.018f, .amp = 0.25f }, { .kind = K_DROPS, .at = 0.f, .f0 = 500.f, .f1 = 1300.f, .grain = 90.f, .atk = 0.003f, .dec = 0.05f, .amp = 0.4f } };
static const Stk F_stomp[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 420.f, .f1 = 880.f, .dec = 0.04f, .amp = 1.f, .atk = 0.002f }, { .kind = K_AIR, .at = 0.f, .f0 = 1662.f, .f1 = 1500.f, .q = 1.7f, .atk = 0.002f, .dec = 0.02f, .amp = 0.4f } };
static const Stk F_clink[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1450.f, .mat = THIN_, .dec = 0.13f, .amp = 0.4f }, { .kind = K_BODY, .at = 0.f, .f0 = 610.f, .mat = HULL_, .dec = 0.09f, .amp = 0.6f }, { .kind = K_AIR, .at = 0.f, .f0 = 4000.f, .f1 = 3000.f, .q = 1.f, .atk = 0.001f, .dec = 0.012f, .amp = 0.3f } };
static const Stk F_hurt[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1750.f, .mat = GLASS_, .dec = 0.05f, .amp = 0.5f }, { .kind = K_AIR, .at = 0.f, .f0 = 1716.f, .f1 = 1500.f, .q = 1.7f, .atk = 0.001f, .dec = 0.02f, .amp = 0.6f }, { .kind = K_AIR, .at = 0.03f, .f0 = 2256.f, .f1 = 2094.f, .q = 0.85f, .atk = 0.03f, .dec = 0.24f, .amp = 0.45f } };
static const Stk F_break[] = { { .kind = K_BODY, .at = 0.f, .f0 = 260.f, .mat = WOOD_, .dec = 0.04f, .amp = 0.9f }, { .kind = K_BODY, .at = 0.018f, .f0 = 390.f, .mat = WOOD_, .dec = 0.03f, .amp = 0.7f }, { .kind = K_BODY, .at = 0.05f, .f0 = 210.f, .mat = WOOD_, .dec = 0.04f, .amp = 0.5f }, { .kind = K_BODY, .at = 0.09f, .f0 = 520.f, .mat = WOOD_, .dec = 0.025f, .amp = 0.3f }, { .kind = K_AIR, .at = 0.f, .f0 = 1800.f, .f1 = 700.f, .q = 0.7f, .atk = 0.001f, .dec = 0.14f, .amp = 0.6f, .grain = 80.f } };
static const Stk F_glass[] = { { .kind = K_AIR, .at = 0.f, .f0 = 5200.f, .f1 = 3800.f, .q = 0.9f, .atk = 0.001f, .dec = 0.05f, .amp = 0.4f }, { .kind = K_BODY, .at = 0.f, .f0 = 2093.f, .mat = GLASS_, .dec = 0.13f, .amp = 0.4f }, { .kind = K_BODY, .at = 0.02f, .f0 = 2800.f, .mat = GLASS_, .dec = 0.1f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.05f, .f0 = 3500.f, .mat = GLASS_, .dec = 0.09f, .amp = 0.22f }, { .kind = K_BODY, .at = 0.09f, .f0 = 2400.f, .mat = GLASS_, .dec = 0.12f, .amp = 0.2f }, { .kind = K_BODY, .at = 0.15f, .f0 = 3100.f, .mat = GLASS_, .dec = 0.09f, .amp = 0.12f } };
static const Stk F_boom[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 95.f, .f1 = 34.f, .dec = 0.35f, .amp = 1.f, .atk = 0.012f }, { .kind = K_AIR, .at = 0.f, .f0 = 900.f, .f1 = 110.f, .q = 0.6f, .atk = 0.003f, .dec = 0.3f, .amp = 1.f }, { .kind = K_AIR, .at = 0.04f, .f0 = 300.f, .f1 = 80.f, .q = 0.7f, .atk = 0.03f, .dec = 0.7f, .amp = 0.7f }, { .kind = K_AIR, .at = 0.15f, .f0 = 1800.f, .f1 = 900.f, .q = 0.8f, .atk = 0.05f, .dec = 0.5f, .amp = 0.12f, .grain = 45.f } };
static const Stk F_fuse[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1900.f, .f1 = 1800.f, .q = 1.4f, .atk = 0.06f, .dec = 0.13f, .amp = 1.f, .grain = 120.f } };
static const Stk F_tick[] = { { .kind = K_BODY, .at = 0.f, .f0 = 900.f, .mat = WOOD_, .dec = 0.02f, .amp = 0.8f }, { .kind = K_BODY, .at = 0.f, .f0 = 450.f, .mat = HULL_, .dec = 0.03f, .amp = 0.4f } };
static const Stk F_flame[] = { { .kind = K_AIR, .at = 0.f, .f0 = 220.f, .f1 = 420.f, .q = 0.8f, .atk = 0.1f, .dec = 0.35f, .amp = 1.f } };
static const Stk F_bolt[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 494.f, .f1 = 165.f, .dec = 0.12f, .amp = 0.8f, .atk = 0.002f }, { .kind = K_AIR, .at = 0.f, .f0 = 1500.f, .f1 = 600.f, .q = 1.7f, .atk = 0.004f, .dec = 0.07f, .amp = 0.5f } };
static const Stk F_beam[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 165.f, .f1 = 165.f, .dec = 0.35f, .amp = 0.7f, .atk = 0.012f }, { .kind = K_GLIDE, .at = 0.01f, .f0 = 247.f, .f1 = 247.f, .dec = 0.3f, .amp = 0.4f, .atk = 0.012f } };
static const Stk F_steam[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1200.f, .f1 = 700.f, .q = 0.9f, .atk = 0.07f, .dec = 0.32f, .amp = 1.f } };
static const Stk F_shock[] = { { .kind = K_AIR, .at = 0.f, .f0 = 3200.f, .f1 = 2800.f, .q = 1.4f, .atk = 0.001f, .dec = 0.16f, .amp = 0.8f, .grain = 45.f }, { .kind = K_GLIDE, .at = 0.f, .f0 = 118.f, .f1 = 112.f, .dec = 0.14f, .amp = 0.7f, .atk = 0.002f } };
static const Stk F_scrape[] = { { .kind = K_AIR, .at = 0.f, .f0 = 420.f, .f1 = 360.f, .q = 2.2f, .atk = 0.05f, .dec = 0.3f, .amp = 1.f, .grain = 38.f }, { .kind = K_BODY, .at = 0.f, .f0 = 95.f, .mat = HULL_, .dec = 0.2f, .amp = 0.4f } };
static const Stk F_latch[] = { { .kind = K_BODY, .at = 0.f, .f0 = 247.f, .mat = HULL_, .dec = 0.08f, .amp = 0.8f }, { .kind = K_BODY, .at = 0.05f, .f0 = 494.f, .mat = BELL_, .dec = 0.14f, .amp = 0.3f } };
static const Stk F_crack[] = { { .kind = K_AIR, .at = 0.f, .f0 = 3600.f, .f1 = 1400.f, .q = 1.f, .atk = 0.001f, .dec = 0.02f, .amp = 0.7f }, { .kind = K_BODY, .at = 0.f, .f0 = 1500.f, .mat = STONE_, .dec = 0.02f, .amp = 0.6f }, { .kind = K_BODY, .at = 0.03f, .f0 = 1100.f, .mat = STONE_, .dec = 0.02f, .amp = 0.5f }, { .kind = K_BODY, .at = 0.075f, .f0 = 1900.f, .mat = STONE_, .dec = 0.015f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.01f, .f0 = 160.f, .mat = HULL_, .dec = 0.1f, .amp = 0.4f } };
static const Stk F_splash[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1554.f, .f1 = 1824.f, .q = 1.19f, .atk = 0.008f, .dec = 0.07f, .amp = 0.7f }, { .kind = K_DROPS, .at = 0.02f, .f0 = 380.f, .f1 = 1500.f, .grain = 160.f, .atk = 0.012f, .dec = 0.2f, .amp = 1.f }, { .kind = K_AIR, .at = 0.05f, .f0 = 2229.f, .f1 = 1959.f, .q = 1.19f, .atk = 0.05f, .dec = 0.2f, .amp = 0.25f, .grain = 90.f } };
static const Stk F_drop[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 494.f, .f1 = 988.f, .dec = 0.06f, .amp = 1.f, .atk = 0.002f } };
static const Stk F_pour[] = { { .kind = K_AIR, .at = 0.f, .f0 = 900.f, .f1 = 700.f, .q = 0.8f, .atk = 0.08f, .dec = 0.4f, .amp = 1.f, .grain = 70.f }, { .kind = K_GLIDE, .at = 0.1f, .f0 = 380.f, .f1 = 800.f, .dec = 0.05f, .amp = 0.25f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.22f, .f0 = 520.f, .f1 = 1000.f, .dec = 0.04f, .amp = 0.2f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.37f, .f0 = 430.f, .f1 = 860.f, .dec = 0.05f, .amp = 0.2f, .atk = 0.002f } };
static const Stk F_gulp[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 247.f, .f1 = 123.f, .dec = 0.1f, .amp = 1.f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.11f, .f0 = 165.f, .f1 = 330.f, .dec = 0.06f, .amp = 0.5f, .atk = 0.002f } };
static const Stk F_warn[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1300.f, .mat = WOOD_, .dec = 0.018f, .amp = 0.7f }, { .kind = K_BODY, .at = 0.045f, .f0 = 1150.f, .mat = WOOD_, .dec = 0.018f, .amp = 0.8f }, { .kind = K_BODY, .at = 0.085f, .f0 = 1400.f, .mat = WOOD_, .dec = 0.02f, .amp = 1.f }, { .kind = K_VOICE, .at = 0.08f, .f0 = 210.f, .f1 = 260.f, .mat = 1, .atk = 0.02f, .dec = 0.08f, .amp = 0.4f, .q = 30.f } };
static const Stk F_croak[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 900.f, .f1 = 1500.f, .dec = 0.03f, .amp = 1.f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.07f, .f0 = 1050.f, .f1 = 1900.f, .dec = 0.03f, .amp = 0.8f, .atk = 0.002f } };
static const Stk F_coo[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 392.f, .f1 = 494.f, .dec = 0.06f, .amp = 1.f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.12f, .f0 = 494.f, .f1 = 440.f, .dec = 0.09f, .amp = 0.9f, .atk = 0.002f } };
static const Stk F_flap[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1100.f, .f1 = 1608.f, .q = 1.19f, .atk = 0.035f, .dec = 0.045f, .amp = 1.f }, { .kind = K_AIR, .at = 0.02f, .f0 = 1851.f, .f1 = 1689.f, .q = 1.36f, .atk = 0.03f, .dec = 0.04f, .amp = 0.4f, .grain = 90.f } };
static const Stk F_cloth[] = { { .kind = K_AIR, .at = 0.f, .f0 = 1500.f, .f1 = 1797.f, .q = 1.19f, .atk = 0.07f, .dec = 0.09f, .amp = 1.f }, { .kind = K_AIR, .at = 0.05f, .f0 = 2121.f, .f1 = 1905.f, .q = 1.53f, .atk = 0.04f, .dec = 0.06f, .amp = 0.35f, .grain = 130.f } };
static const Stk F_growl[] = { { .kind = K_BEAST, .at = 0.f, .f0 = 36.f, .f1 = 27.f, .mat = B_GROWL, .atk = 0.06f, .dec = 0.28f, .amp = 1.f, .grain = 0.85f, .q = 0.7f } };
static const Stk F_roar[] = { { .kind = K_BEAST, .at = 0.f, .f0 = 58.f, .f1 = 30.f, .mat = B_ROAR, .atk = 0.09f, .dec = 0.55f, .amp = 1.f, .grain = 0.62f, .q = 0.9f }, { .kind = K_AIR, .at = 0.02f, .f0 = 1300.f, .f1 = 700.f, .q = 1.19f, .atk = 0.09f, .dec = 0.45f, .amp = 0.25f } };
static const Stk F_alarm[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 494.f, .f1 = 494.f, .dec = 0.13f, .amp = 0.7f, .atk = 0.002f }, { .kind = K_GLIDE, .at = 0.2f, .f0 = 370.f, .f1 = 370.f, .dec = 0.2f, .amp = 0.7f, .atk = 0.012f }, { .kind = K_BODY, .at = 0.f, .f0 = 123.f, .mat = HULL_, .dec = 0.2f, .amp = 0.4f } };
static const Stk F_surge[] = { { .kind = K_AIR, .at = 0.f, .f0 = 180.f, .f1 = 500.f, .q = 0.8f, .atk = 0.25f, .dec = 0.45f, .amp = 1.f }, { .kind = K_GLIDE, .at = 0.f, .f0 = 41.f, .f1 = 62.f, .dec = 0.6f, .amp = 0.9f, .atk = 0.012f }, { .kind = K_AIR, .at = 0.1f, .f0 = 1400.f, .f1 = 900.f, .q = 0.8f, .atk = 0.25f, .dec = 0.3f, .amp = 0.15f, .grain = 40.f } };
static const Stk F_coin[] = { { .kind = K_BODY, .at = 0.f, .f0 = 1319.f, .mat = BELL_, .dec = 0.16f, .amp = 0.5f }, { .kind = K_BODY, .at = 0.07f, .f0 = 1976.f, .mat = BELL_, .dec = 0.28f, .amp = 0.4f } };
static const Stk F_big[] = { { .kind = K_BODY, .at = 0.f, .f0 = 2350.f, .mat = THIN_, .dec = 0.14f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.05f, .f0 = 2950.f, .mat = THIN_, .dec = 0.16f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.09f, .f0 = 2100.f, .mat = THIN_, .dec = 0.18f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.15f, .f0 = 2640.f, .mat = THIN_, .dec = 0.2f, .amp = 0.3f }, { .kind = K_BODY, .at = 0.22f, .f0 = 3140.f, .mat = THIN_, .dec = 0.25f, .amp = 0.25f }, { .kind = K_BODY, .at = 0.f, .f0 = 659.f, .mat = BELL_, .dec = 0.4f, .amp = 0.4f }, { .kind = K_BODY, .at = 0.1f, .f0 = 988.f, .mat = BELL_, .dec = 0.5f, .amp = 0.4f } };
static const Stk F_win[] = { { .kind = K_GLIDE, .at = 0.f, .f0 = 165.f, .f1 = 165.f, .dec = 0.9f, .amp = 0.5f, .atk = 0.012f }, { .kind = K_BODY, .at = 0.f, .f0 = 330.f, .mat = WARM_, .dec = 1.f, .amp = 0.5f }, { .kind = K_BODY, .at = 0.16f, .f0 = 494.f, .mat = WARM_, .dec = 1.f, .amp = 0.45f }, { .kind = K_BODY, .at = 0.32f, .f0 = 659.f, .mat = WARM_, .dec = 1.1f, .amp = 0.45f }, { .kind = K_BODY, .at = 0.48f, .f0 = 740.f, .mat = WARM_, .dec = 1.1f, .amp = 0.35f }, { .kind = K_BODY, .at = 0.64f, .f0 = 988.f, .mat = WARM_, .dec = 1.3f, .amp = 0.4f } };
static const Stk F_move[] = { { .kind = K_BODY, .at = 0.f, .f0 = 988.f, .mat = BELL_, .dec = 0.05f, .amp = 0.6f } };
static const Stk F_choose[] = { { .kind = K_BODY, .at = 0.f, .f0 = 659.f, .mat = BELL_, .dec = 0.1f, .amp = 0.6f }, { .kind = K_BODY, .at = 0.06f, .f0 = 988.f, .mat = BELL_, .dec = 0.14f, .amp = 0.5f } };
static const Stk F_no[] = { { .kind = K_BODY, .at = 0.f, .f0 = 330.f, .mat = BELL_, .dec = 0.07f, .amp = 0.6f }, { .kind = K_BODY, .at = 0.09f, .f0 = 294.f, .mat = BELL_, .dec = 0.1f, .amp = 0.6f } };
static const struct { const Stk *k; uint8_t n; float gain, vary; } FOL[NSND] = {
    [S_STEP] = { F_step, 2, 0.0722f, .06f },
    [S_JUMP] = { F_jump, 1, 0.0685f, .06f },
    [S_LEAP] = { F_leap, 1, 0.078775f, .06f },
    [S_LAND] = { F_land, 2, 0.087f, .06f },
    [S_THUD] = { F_thud, 4, 0.606f, .06f },
    [S_LEDGE] = { F_ledge, 2, 0.1078f, .06f },
    [S_LINE] = { F_line, 1, 0.3855f, .06f },
    [S_PICK] = { F_pick, 2, 0.1763f, .004f },
    [S_ROPE] = { F_rope, 1, 0.125f, .06f },
    [S_HOOK] = { F_hook, 2, 0.1623f, .06f },
    [S_SWING] = { F_swing, 2, 0.0907f, .06f },
    [S_HIT] = { F_hit, 3, 0.34f, .06f },
    [S_STOMP] = { F_stomp, 2, 0.2507f, .06f },
    [S_CLINK] = { F_clink, 3, 0.2229f, .06f },
    [S_HURT] = { F_hurt, 3, 0.3588f, .06f },
    [S_BREAK] = { F_break, 5, 0.407f, .06f },
    [S_GLASS] = { F_glass, 6, 0.2141f, .06f },
    [S_BOOM] = { F_boom, 4, 1.3609f, .06f },
    [S_FUSE] = { F_fuse, 1, 0.0842f, .06f },
    [S_TICK] = { F_tick, 2, 0.2286f, .06f },
    [S_FLAME] = { F_flame, 1, 0.7362f, .004f },
    [S_BOLT] = { F_bolt, 2, 0.2191f, .06f },
    [S_BEAM] = { F_beam, 2, 0.3245f, .004f },
    [S_STEAM] = { F_steam, 1, 0.1767f, .004f },
    [S_SHOCK] = { F_shock, 2, 0.2941f, .06f },
    [S_SCRAPE] = { F_scrape, 2, 0.4874f, .06f },
    [S_LATCH] = { F_latch, 2, 0.2793f, .004f },
    [S_CRACK] = { F_crack, 5, 0.2143f, .06f },
    [S_SPLASH] = { F_splash, 3, 0.2069f, .06f },
    [S_DROP] = { F_drop, 1, 0.0417f, .06f },
    [S_POUR] = { F_pour, 4, 0.1925f, .06f },
    [S_GULP] = { F_gulp, 2, 0.4898f, .004f },
    [S_WARN] = { F_warn, 4, 0.2016f, .06f },
    [S_CROAK] = { F_croak, 2, 0.1299f, .06f },
    [S_COO] = { F_coo, 2, 0.113f, .06f },
    [S_FLAP] = { F_flap, 2, 0.0926f, .06f },
    [S_CLOTH] = { F_cloth, 2, 0.0856f, .06f },
    [S_GROWL] = { F_growl, 1, 1.0947f, .06f },
    [S_ROAR] = { F_roar, 2, 1.2747f, .06f },
    [S_ALARM] = { F_alarm, 3, 0.3772f, .004f },
    [S_SURGE] = { F_surge, 3, 1.0636f, .06f },
    [S_COIN] = { F_coin, 2, 0.1973f, .004f },
    [S_BIG] = { F_big, 7, 0.2507f, .06f },
    [S_WIN] = { F_win, 6, 0.3222f, .06f },
    [S_MOVE] = { F_move, 1, 0.1246f, .004f },
    [S_CHOOSE] = { F_choose, 2, 0.157f, .004f },
    [S_NO] = { F_no, 2, 0.3094f, .004f },
};
