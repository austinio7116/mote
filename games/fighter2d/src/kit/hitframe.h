/* Hitframe, the whole kit in one line: #include "kit/hitframe.h"
 * Settings that may stand before it:
 *   #define FK_KEEP 8      PNG drawings that stay unpacked in memory, 12 KB each (default 8)
 * After it come your own C for a character, if there is any, and then "gen/all.h". */
#pragma once
#include <math.h>
#include "fk.h"
#include "fk_rules.inc"      /* fk_begin, fk_step */
#include "fk_mind.inc"       /* fk_mind: the computer opponent */
#include "fk_art.inc"        /* fk_draw: PNG drawings; fk_camera */
#include "fk_live.inc"       /* fk_live_...: figures drawn from curves. Costs nothing if it is not used */
#include "fk_link.inc"       /* two consoles, one fight */
#include "fk_show.inc"       /* fk_show_boxes, fk_gauge: practice */
