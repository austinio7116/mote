/* all locations; the order is the order in the menu */
#include "place_deck.h"
#include "place_salt.h"
#include "place_ice.h"
#include "place_foundry.h"
#include "place_orrery.h"
#include "place_freight.h"
#include "place_drowned.h"
#include "place_neon.h"
#include "place_wheat.h"
#include "place_light.h"
#include "place_circus.h"
#include "place_garden.h"
#include "place_lantern.h"
#include "place_cloud.h"
#include "place_library.h"
#include "place_spore.h"
static const Place *const PLACES[] = { &place_deck, &place_salt, &place_ice, &place_foundry, &place_orrery, &place_freight, &place_drowned, &place_neon, &place_wheat, &place_light, &place_circus, &place_garden, &place_lantern, &place_cloud, &place_library, &place_spore }; static uint8_t s_placeno;
#define NPLACES (int)(sizeof PLACES / sizeof PLACES[0])
