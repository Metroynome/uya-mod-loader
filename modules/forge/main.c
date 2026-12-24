#include "reload.h"
#include "shared/forge.h"
#include "shared/travel.h"

const moduleApi_t* forgeLoader;
int forgeEnabled;
int forgeBootToLocalPlay;

/*
 * NAME : activate
 * DESCRIPTION : Enable the compiled Forge backends.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void activate(void)
{
	forgeBridgeDisable();
	forgeEnabled = 1;
	forgeMultiplayerActivate();
}

/*
 * NAME : deactivate
 * DESCRIPTION : Release mode controls and shared menu state.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void deactivate(void)
{
	forgeTravelDisable();
	forgeMultiplayerDisable();
	forgeEnabled = 0;
	forgeBootDisable();
	forgeBridgeDisable();
}

/*
 * NAME : moduleInit
 * DESCRIPTION : Initialize shared Forge state and compiled backends.
 * NOTES :
 * ARGS : api: loader API.
 * RETURN : Module initialization result.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int moduleInit(const moduleApi_t* api)
{
	const moduleReload_t* reload = moduleReloadFind(api);
	if (reload)
		reload->allow(0);
	forgeLoader = api;
	forgeBridgeInit();
	if (api->version < UYA_API_VERSION || api->size < sizeof(*api))
		return -1;
	forgeTravelInit(api);
	forgeEnabled = 1;
	if (forgeMultiplayerInit() < 0)
		return -1;
	forgeBootInit();
	api->restrictContexts(UYA_CONTEXT_CAMPAIGN | UYA_CONTEXT_LOCAL);
	api->setLifecycle(activate, deactivate);
	forgeBootTick();
	return 0;
}

/*
 * NAME : moduleUpdate
 * DESCRIPTION : Advance shared travel and the compiled mode controls.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void moduleUpdate(void)
{
	const mapHopApi_t* hop;
	forgeBootTick();
	hop = forgeLoader->mode == UYA_MODE_MULTIPLAYER ? forgeHop() : 0;
	forgeTravelTick(hop);
#ifndef FORGE_MULTIPLAYER
	forgeBridgeTick(0);
#endif
	forgeMultiplayerUpdate();
}

#ifdef FORGE_MULTIPLAYER
/*
 * NAME : __wrap_memset
 * DESCRIPTION : Use the native CRT for the current executable.
 * NOTES : The multiplayer backend crosses the campaign ELF boundary.
 * ARGS : Destination, byte value and length.
 * RETURN : Destination pointer.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void* __wrap_memset(void* dest, int value, u32 size)
{
	extern void* campaignMemset(void*, int, int) __asm__("campaign_memset");
	extern void* __real_memset(void*, int, u32);
	if (forgeLoader && forgeLoader->mode == UYA_MODE_CAMPAIGN)
		return campaignMemset(dest, value, size);
	return __real_memset(dest, value, size);
}
#endif
