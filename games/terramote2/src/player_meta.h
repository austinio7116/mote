/* made by design/make_weapons.py: where the head sits in each packed frame (the hair follows it) */
#ifndef PLAYER_META_H
#define PLAYER_META_H
#include <stdint.h>
#define PLAYER_FRAMES 16
static const int8_t player_head_dx[PLAYER_FRAMES] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static const int8_t player_head_dy[PLAYER_FRAMES] = { -1, 0, -1, -1, 0, -1, -1, 0, -1, -1, -1, -1, 0, -1, -1, -1 };
#endif
