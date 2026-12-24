#include "reload.h"
#include "module.h"
#include <libuya/game.h>
#include <libuya/map.h>
#include "gadgets/gadget6211/update.h"

#include "gadgets/gadget3146/update.h"
#include "gadgets/gadget8454/update.h"
#include "shared.h"

static campaignGadget_t* const catalog[] = {
	&plasmaWhip,
	&plasmaCoil,
	&scorpionFlail
};

#define GADGET_COUNT (sizeof(catalog) / sizeof(catalog[0]))
static u8 loaded[GADGET_COUNT];
static GadgetDef saved[GADGET_COUNT];
static GadgetDef* bindings[GADGET_COUNT];
int available[GADGET_COUNT];
int availableCount;
static const moduleApi_t* loader;
static int registeredMap = -1;

/*
 * NAME : customGadget
 * DESCRIPTION : Resolve a stable catalog ID for this level.
 * NOTES :
 * ARGS : id
 * RETURN : Registered gadget or null.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
campaignGadget_t* customGadget(int id)
{
	for (int i = 0; i < availableCount; ++i)
		if (available[i] == id)
			return catalog[id - CUSTOM_GADGET_START];
	return 0;
}

/*
 * NAME : getGadgetDef
 * DESCRIPTION : Resolve native and campaign definitions separately.
 * NOTES :
 * ARGS : id
 * RETURN : Definition or null.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
const GadgetDef* getGadgetDef(int id)
{
	if (id < 0)
		return 0;
	if (id < CUSTOM_GADGET_START) {
		GadgetDef* native = weaponGadgetList();
		return native ? &native[id] : 0;
	}
	campaignGadget_t* entry = customGadget(id);
	return entry ? &entry->definition : 0;
}

/*
 * NAME : prepareGadget
 * DESCRIPTION : Bind the selected animation template to an unused native hand slot.
 * NOTES : Overlay gadgets such as the Whip keep their original grip.
 * ARGS : index
 * RETURN : One when the gadget can be equipped.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int prepareGadget(int index)
{
	campaignGadget_t* entry = catalog[index];
	int slot = entry->nativeSlot;
	if (!slot)
		return entry->prepare();
	GadgetDef* native = weaponGadgetList();
	if (!native || (u32)slot >= 16 || native[slot].mobyClass != -1 ||
		(u32)entry->animationId >= CUSTOM_GADGET_START)
		return 0;

	entry->definition = native[entry->animationId];
	entry->definition.unk_20 = slot << 8;
	entry->definition.gadgetTargetFunc = 0;
	if (!entry->prepare())
		return 0;
	saved[index] = native[slot];
	bindings[index] = &native[slot];
	native[slot] = entry->definition;
	return 1;
}

/*
 * NAME : leaveMap
 * DESCRIPTION : Release the active gadgets before an overlay or context change.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void leaveMap(void)
{
	for (int i = 0; i < availableCount; ++i) {
		campaignGadget_t* entry = customGadget(available[i]);
		if (entry && entry->leave)
			entry->leave();
		int index = available[i] - CUSTOM_GADGET_START;
		GadgetDef* bound = bindings[index];
		if (bound && entry && bound->mobyClass == entry->definition.mobyClass)
			*bound = saved[index];
		bindings[index] = 0;
	}
	if (registeredMap >= 0)
		quickSelectReset();
	registeredMap = -1;
	availableCount = 0;
}

/*
 * NAME : moduleInit
 * DESCRIPTION : Load each gadget independently.
 * NOTES : The class loader relocates each model in place.
 * ARGS : api: loader services.
 * RETURN : Zero on success, negative on missing or invalid assets.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int moduleInit(const moduleApi_t* api)
{
	const moduleReload_t* reload = moduleReloadFind(api);
	if (reload)
		reload->allow(0);
	if (!api || api->version < UYA_API_VERSION || api->size < sizeof(*api)) {
		return -1;
	}
	loader = api;
	if (api->setLifecycle(0, leaveMap) < 0)
		return -1;
	if (api->restrictContexts(UYA_CONTEXT_LOCAL) < 0) {
		return -1;
	}
	int count = 0;
	for (int i = 0; i < (int)GADGET_COUNT; ++i) {
		loaded[i] = catalog[i]->load(api) >= 0;
		count += loaded[i];
	}
	return count ? 0 : -1;
}

/*
 * NAME : moduleUpdate
 * DESCRIPTION : Prepare available gadgets after each Local Play level load.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void moduleUpdate(void)
{
	if (loader->context != UYA_CONTEXT_LOCAL || !isInGame()) {
		leaveMap();
		return;
	}
	int map = gameGetCurrentMapId();
	if (map < MAP_ID_BAKISI || map > MAP_ID_MARCADIA)
		return;

	if (map != registeredMap) {
		leaveMap();
		registeredMap = map;
		quickSelectReset();
		installTextureUpload();
		availableCount = 0;
		for (int i = 0; i < (int)GADGET_COUNT; ++i) {
			if (loaded[i] && prepareGadget(i))
				available[availableCount++] = CUSTOM_GADGET_START + i;
		}
		loader->print("custom-gadgets: map %d registered %d\n", map, availableCount);
	}
	if (availableCount) {
		for (int i = 0; i < availableCount; ++i) {
			campaignGadget_t* entry = catalog[available[i] - CUSTOM_GADGET_START];
			if (entry->update)
				entry->update();
		}
		quickSelectUpdate();
	}
}
