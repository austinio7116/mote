/* made by fkmake.py */
#include "names.h"
#pragma once
#include "sorrel.h"
#include "tollen.h"
#include "corvane.h"
#include "maren.h"
#include "araceli.h"
#include "barnabo.h"
const FkChar *const fk_cast[] = { &fk_sorrel, &fk_tollen, &fk_corvane, &fk_maren, &fk_araceli, &fk_barnabo };
const FkRules fk_rules = { .gravity = 61, .steer = 18, .half = 260, .apart = 100, .air_jumps = 1, .air_dashes = 1, .air_guard = 1, .guard_button = 0, .chains = 1, .buffer = 8, .dash_time = 14, .seconds = 99, .rounds = 2, .floor_damage = 20, .combo_weight = 6, .combo_blows = 10, .combo_lifts = 3, .shots = 1, .past = 46, .smallest = 80 };
