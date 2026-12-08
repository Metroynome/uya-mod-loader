#ifndef UYA_FORGE_TRAVEL_H
#define UYA_FORGE_TRAVEL_H

#include "modules/forge/include/forge.h"

void forgeTravelInit(const moduleApi_t* api);
void forgeTravelDisable(void);
void forgeTravelTick(const mapHopApi_t* hop);
int forgeTravelAvailable(void);
int forgeTravelRequest(u8 destination, const char* name, u8 gameMode, u32 id);
void forgeTravelResume(const char* name, u8 gameMode, u32 id);
const char* forgeTravelBootName(void);
u8 forgeTravelGameMode(void);
u32 forgeTravelState(void);
u32 forgeTravelError(void);

#endif
