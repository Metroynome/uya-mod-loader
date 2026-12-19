#include <libuya/interop.h>
#include <libuya/player.h>
#include <libuya/weapon.h>
#include <libuya/ui.h>
#include <libuya/pad.h>
#include <libuya/graphics.h>
#include "quickselect.h"

static variableAddressCompact_t vaWheel = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x003bf5d0),
	.Hoven = VA_COMPACT_OFFSET(0x003bf5d0, 0x003bec10),
	.OutpostX12 = VA_COMPACT_OFFSET(0x003bf5d0, 0x003b6b10),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x003bf5d0, 0x003b68d0),
	.Metropolis = VA_COMPACT_OFFSET(0x003bf5d0, 0x003b6650),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x003bf5d0, 0x003b6890),
	.CommandCenter = VA_COMPACT_OFFSET(0x003bf5d0, 0x003c6e10),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x003bf5d0, 0x003c7210),
	.AquatosSewers = VA_COMPACT_OFFSET(0x003bf5d0, 0x003c7990),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x003bf5d0, 0x003c6f10),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x003bf710),
	.Hoven = VA_COMPACT_OFFSET(0x003bf710, 0x003bed50),
	.OutpostX12 = VA_COMPACT_OFFSET(0x003bf710, 0x003b6c50),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x003bf710, 0x003b6a10),
	.Metropolis = VA_COMPACT_OFFSET(0x003bf710, 0x003b6790),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x003bf710, 0x003b69d0),
	.CommandCenter = VA_COMPACT_OFFSET(0x003bf710, 0x003c6f50),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x003bf710, 0x003c7350),
	.AquatosSewers = VA_COMPACT_OFFSET(0x003bf710, 0x003c7ad0),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x003bf710, 0x003c7050),
#endif
};

static variableAddressCompact_t vaCycleCall = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00529690),
	.Hoven = VA_COMPACT_OFFSET(0x00529690, 0x0052b7a8),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00529690, 0x00521080),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00529690, 0x0051e818),
	.Metropolis = VA_COMPACT_OFFSET(0x00529690, 0x0051db68),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00529690, 0x0051b400),
	.CommandCenter = VA_COMPACT_OFFSET(0x00529690, 0x0051b1c0),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00529690, 0x0051da40),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00529690, 0x0051cd40),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00529690, 0x0051c6c0),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00526e10),
	.Hoven = VA_COMPACT_OFFSET(0x00526e10, 0x00528e68),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00526e10, 0x0051e780),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00526e10, 0x0051bf98),
	.Metropolis = VA_COMPACT_OFFSET(0x00526e10, 0x0051b2e8),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00526e10, 0x00518b00),
	.CommandCenter = VA_COMPACT_OFFSET(0x00526e10, 0x00518a80),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00526e10, 0x0051b2c0),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00526e10, 0x0051a600),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00526e10, 0x00519f40),
#endif
};

static variableAddressCompact_t vaHudCall = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004eecc4),
	.Hoven = VA_COMPACT_OFFSET(0x004eecc4, 0x004f0ddc),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004eecc4, 0x004e66b4),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004eecc4, 0x004e3e4c),
	.Metropolis = VA_COMPACT_OFFSET(0x004eecc4, 0x004e319c),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004eecc4, 0x004e0a34),
	.CommandCenter = VA_COMPACT_OFFSET(0x004eecc4, 0x004e09fc),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004eecc4, 0x004e327c),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004eecc4, 0x004e257c),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004eecc4, 0x004e1efc),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x004ec5a4),
	.Hoven = VA_COMPACT_OFFSET(0x004ec5a4, 0x004ee5fc),
	.OutpostX12 = VA_COMPACT_OFFSET(0x004ec5a4, 0x004e3f14),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x004ec5a4, 0x004e172c),
	.Metropolis = VA_COMPACT_OFFSET(0x004ec5a4, 0x004e0a7c),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x004ec5a4, 0x004de294),
	.CommandCenter = VA_COMPACT_OFFSET(0x004ec5a4, 0x004de41c),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x004ec5a4, 0x004e0c5c),
	.AquatosSewers = VA_COMPACT_OFFSET(0x004ec5a4, 0x004dff9c),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x004ec5a4, 0x004df8dc),
#endif
};

static variableAddressCompact_t vaWheelUpdate = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00549040),
	.Hoven = VA_COMPACT_OFFSET(0x00549040, 0x0054b208),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00549040, 0x00540ae0),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00549040, 0x0053e1c8),
	.Metropolis = VA_COMPACT_OFFSET(0x00549040, 0x0053d5c8),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00549040, 0x0053adb0),
	.CommandCenter = VA_COMPACT_OFFSET(0x00549040, 0x0053a608),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00549040, 0x0053ce88),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00549040, 0x0053c188),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00549040, 0x0053bb08),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x005466e8),
	.Hoven = VA_COMPACT_OFFSET(0x005466e8, 0x005487f0),
	.OutpostX12 = VA_COMPACT_OFFSET(0x005466e8, 0x0053e108),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x005466e8, 0x0053b870),
	.Metropolis = VA_COMPACT_OFFSET(0x005466e8, 0x0053ac70),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x005466e8, 0x005383d8),
	.CommandCenter = VA_COMPACT_OFFSET(0x005466e8, 0x00537e08),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x005466e8, 0x0053a648),
	.AquatosSewers = VA_COMPACT_OFFSET(0x005466e8, 0x00539988),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x005466e8, 0x005392c8),
#endif
};

static variableAddressCompact_t vaWheelPages = {
#if UYA_PAL
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x00248248),
	.Hoven = VA_COMPACT_OFFSET(0x00248248, 0x00248448),
	.OutpostX12 = VA_COMPACT_OFFSET(0x00248248, 0x00248348),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x00248248, 0x002481c8),
	.Metropolis = VA_COMPACT_OFFSET(0x00248248, 0x00248248),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x00248248, 0x002481c8),
	.CommandCenter = VA_COMPACT_OFFSET(0x00248248, 0x00247dc8),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x00248248, 0x00247ec8),
	.AquatosSewers = VA_COMPACT_OFFSET(0x00248248, 0x00247ec8),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x00248248, 0x00247ec8),
#else
	.Lobby = 0,
	.Bakisi = VA_COMPACT_BASE(0x002483c8),
	.Hoven = VA_COMPACT_OFFSET(0x002483c8, 0x002485c8),
	.OutpostX12 = VA_COMPACT_OFFSET(0x002483c8, 0x002484c8),
	.KorgonOutpost = VA_COMPACT_OFFSET(0x002483c8, 0x00248348),
	.Metropolis = VA_COMPACT_OFFSET(0x002483c8, 0x002483c8),
	.BlackwaterCity = VA_COMPACT_OFFSET(0x002483c8, 0x00248348),
	.CommandCenter = VA_COMPACT_OFFSET(0x002483c8, 0x00247f48),
	.BlackwaterDocks = VA_COMPACT_OFFSET(0x002483c8, 0x00248048),
	.AquatosSewers = VA_COMPACT_OFFSET(0x002483c8, 0x00248048),
	.MarcadiaPalace = VA_COMPACT_OFFSET(0x002483c8, 0x00248048),
#endif
};

#define WHEEL_SLOTS (8)
#define HUD_TRIANGLE (0x10)

typedef struct wheelSlot {
	/* 0x00 */ int icon;
	/* 0x04 */ int reserved;
	/* 0x08 */ int left;
	/* 0x0c */ int right;
	/* 0x10 */ int up;
	/* 0x14 */ int down;
	/* 0x18 */ int action;
} wheelSlot_t;

typedef struct wheel {
	/* 0x00 */ u8 reserved[0x14];
	/* 0x14 */ void (*update)(struct wheel*);
	/* 0x18 */ int (*draw)(struct wheel*);
	/* 0x1c */ u8 layout[0x34];
	/* 0x50 */ int x;
	/* 0x54 */ int y;
	/* 0x58 */ u8 state[0x18];
	/* 0x70 */ u8 fade;
	/* 0x71 */ u8 padding[3];
	/* 0x74 */ int slot;
	/* 0x78 */ u8 tail[0x18];
} wheel_t;

static wheelSlot_t slots[4][WHEEL_SLOTS];
static wheelSlot_t* page[4][2];
static wheelSlot_t** original[4];
static wheelSlot_t*** pages;
static wheel_t* wheels;
static void (*nativeUpdate)(wheel_t*);
static int (*nativeDraw)(wheel_t*);
static int first[4];
static u8 cycling[4], releasing[4], grace[4];

typedef struct equippedGadget {
	/* 0x00 */ int id;
	/* 0x04 */ int wait;
	/* 0x08 */ Moby* model;
	/* 0x0c */ Moby* grip;
	/* 0x10 */ short modelUid;
	/* 0x12 */ short gripUid;
	/* 0x14 */ int hidden;
} equippedGadget_t;

static equippedGadget_t equipped[4];
static int cycleId[4];
static void (*nativeCycle)(Player*);
static void (*nativeIcon)(int, int, int, int);
static void (*nativeShow)(int, int);

/*
 * NAME : quickSelectReset
 * DESCRIPTION : Forget bindings when the level overlay changes.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void quickSelectReset(void)
{
	for (int i = 0; i < 4; ++i) {
		equipped[i] = (equippedGadget_t){.id = 0};
		cycleId[i] = 0;
		first[i] = releasing[i] = grace[i] = cycling[i] = 0;
		page[i][0] = page[i][1] = slots[i];
	}
}

/*
 * NAME : clearGadget
 * DESCRIPTION : Release only the model owned by this player.
 * NOTES :
 * ARGS : item
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void clearGadget(equippedGadget_t* item)
{
	campaignGadget_t* entry = customGadget(item->id);
	if (entry && entry->release)
		entry->release(item - equipped);
	if (item->grip && item->grip->UID == item->gripUid && !mobyIsDestroyed(item->grip) && !item->hidden)
		item->grip->modeBits &= ~MOBY_MODE_BIT_HIDDEN;
	if (item->model && item->model->UID == item->modelUid && !mobyIsDestroyed(item->model))
		mobyDestroy(item->model);
	*item = (equippedGadget_t){.id = 0};
}

void FlushCache(int operation);

/*
 * NAME : addToCycle
 * DESCRIPTION : Move the native grip to the front without duplicating it.
 * NOTES :
 * ARGS : player, grip
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void addToCycle(Player* player, int grip)
{
	int i = 0;
	while (i < 7 && playerGetGadgetId(player, i) != grip)
		++i;
	for (; i > 0; --i)
		playerObfuscate((u32)&player->quickSelect.Slot[i], playerGetGadgetId(player, i - 1), OBFUSCATE_MODE_GADGET);
	playerObfuscate((u32)&player->quickSelect.Slot[0], grip, OBFUSCATE_MODE_GADGET);
}

/*
 * NAME : cycleWeapon
 * DESCRIPTION : Rotate the whip with weapons and keep Square independent.
 * NOTES :
 * ARGS : player
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void cycleWeapon(Player* player)
{
	int c = player->isLocal2;
	if (!player->isLocal || (u32)c >= 4 || !cycleId[c] || !player->quickSelectSwapPending) {
		nativeCycle(player);
		return;
	}

	equippedGadget_t* item = &equipped[c];
	int grip = GADGET_ID_WRENCH;
	if (item->id && player->gadget.weapon.id == grip) {
		int next = playerGetGadgetId(player, 1);
		if (next) {
			int third = playerGetGadgetId(player, 2);
			playerObfuscate((u32)&player->quickSelect.Slot[0], next, OBFUSCATE_MODE_GADGET);
			if (third)
				playerObfuscate((u32)&player->quickSelect.Slot[1], third, OBFUSCATE_MODE_GADGET);
			playerObfuscate((u32)&player->quickSelect.Slot[third ? 2 : 1], grip, OBFUSCATE_MODE_GADGET);
			player->weaponHeldId = next;
			clearGadget(item);
		}
	}
	nativeCycle(player);
	if (!item->id && playerGetGadgetId(player, 0) == grip) {
		item->id = cycleId[c];
		item->wait = 90;
	}
}

/*
 * NAME : cycleIcon
 * DESCRIPTION : Show the custom sprite in its native weapon slot.
 * NOTES :
 * ARGS : sprite, level, slot, canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void cycleIcon(int sprite, int level, int slot, int canvas)
{
	if ((u32)canvas < 4 && cycleId[canvas]) {
		Player* player = playerGetFromSlot(canvas);
		if (player && playerGetGadgetId(player, slot) == GADGET_ID_WRENCH) {
			sprite = (u16)getGadgetDef(cycleId[canvas])->sprite;
			if (!slot && equipped[canvas].id)
				nativeShow(canvas, 10);
		}
	}
	nativeIcon(sprite, level, slot, canvas);
}

/*
 * NAME : installCycle
 * DESCRIPTION : Bind the native rotation and three-slot HUD calls.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void installCycle(void)
{
	u32* hud = (u32*)GetAddressImmediate(&vaHudCall);
	u32* cycle = (u32*)GetAddressImmediate(&vaCycleCall);
	if (!hud || !cycle || *hud >> 26 != 3 || *cycle >> 26 != 3)
		return;
	u32 setup = (*hud & 0x03ffffff) << 2;
	if (setup < 0x00400000 || setup >= 0x00600000)
		return;
	u32* icon = (u32*)(setup + 0x330);
	u32 show = *(u32*)(setup + 0x454);
	if (*icon != *(u32*)(setup + 0x470) || *icon >> 26 != 3 || show >> 26 != 3)
		return;
	nativeIcon = (void*)((*icon & 0x03ffffff) << 2);
	nativeShow = (void*)((show & 0x03ffffff) << 2);
	nativeCycle = (void*)((*cycle & 0x03ffffff) << 2);
	*icon = 0x0c000000 | ((u32)cycleIcon >> 2);
	*cycle = 0x0c000000 | ((u32)cycleWeapon >> 2);
	FlushCache(0);
	FlushCache(2);
}

/*
 * NAME : updateGadget
 * DESCRIPTION : Attach the selected definition's model to the native animation grip.
 * NOTES :
 * ARGS : canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateGadget(int canvas)
{
	equippedGadget_t* item = &equipped[canvas];
	Player* player = playerGetFromSlot(canvas);
	if (!player)
		return;
	Gadget* hand = &player->gadget.weapon;
	// The outgoing ranged weapon can still be in hand while the new grip loads.
	if (!item->wait && hand->state == 2 && hand->pMoby && !mobyIsDestroyed(hand->pMoby)) {
		for (int i = 0; i < availableCount; ++i) {
			campaignGadget_t* ranged = customGadget(available[i]);
			if (ranged->nativeSlot && ranged->nativeSlot == hand->id && ranged->definition.mobyClass == hand->pMoby->oClass) {
				if (item->id)
					clearGadget(item);
				if (ranged->idle)
					ranged->idle(hand->pMoby, canvas);
				return;
			}
		}
	}
	if (!item->id)
		return;
	if (!player->pauseOn && player->pPad && (player->pPad->bitsOn & 0x80) &&
		!(player->pPad->hudBits & HUD_TRIANGLE)) {
		clearGadget(item);
		return;
	}

	campaignGadget_t* entry = customGadget(item->id);
	Moby* grip = entry && hand->id == entry->animationId && hand->state == 2 ? hand->pMoby : 0;
	if (!grip || mobyIsDestroyed(grip)) {
		if (item->wait > 0)
			--item->wait;
		else
			clearGadget(item);
		return;
	}

	Moby* model = item->model;
	if (!model) {
		model = mobySpawn(entry->definition.mobyClass, 0);
		if (!model) {
			clearGadget(item);
			return;
		}
		item->wait = 0;
		if (nativeCycle && cycleId[canvas] != item->id) {
			cycleId[canvas] = item->id;
			addToCycle(player, entry->animationId);
		}
		item->model = model;
		item->modelUid = model->UID;
		item->grip = grip;
		item->gripUid = grip->UID;
		item->hidden = grip->modeBits & MOBY_MODE_BIT_HIDDEN;
		model->pUpdate = 0;
		model->modeBits = MOBY_MODE_BIT_LOCK_ROTATION | MOBY_MODE_BIT_NO_UPDATE;
		model->scale = model->pClass->gScale * entry->scale;
		model->drawDist = grip->drawDist;
		model->primaryColor = 0x00808080;
		uiShowPopup(player, entry->name, 1);
	} else if (model->UID != item->modelUid || mobyIsDestroyed(model) ||
		grip != item->grip || grip->UID != item->gripUid) {
		clearGadget(item);
		return;
	}
	// Native culling uses fixed-point world bounds independent of position.
	for (int i = 0; i < 4; ++i)
		model->bSphere[i] = grip->bSphere[i];
	model->lights = grip->lights;
	model->alpha = grip->alpha;
	model->rMtx = grip->rMtx;
	for (int j = 0; j < 4; ++j)
		model->position[j] = grip->position[j];
	grip->modeBits |= MOBY_MODE_BIT_HIDDEN;
	if (entry->idle && model->alpha)
		entry->idle(model, canvas);
}

/*
 * NAME : fillPage
 * DESCRIPTION : Populate eight icons while preserving native navigation.
 * NOTES :
 * ARGS : canvas
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void fillPage(int canvas)
{
	for (int j = 0; j < WHEEL_SLOTS; ++j) {
		int index = first[canvas] + j;
		slots[canvas][j].icon = index < availableCount ? (u16)getGadgetDef(available[index])->sprite : 0;
		campaignGadget_t* entry = index < availableCount ? customGadget(available[index]) : 0;
		slots[canvas][j].action = entry ? (entry->nativeSlot ? entry->nativeSlot : entry->animationId) : 0;
	}
}

/*
 * NAME : updateWheel
 * DESCRIPTION : Bind the selected definition before native wheel confirmation.
 * NOTES :
 * ARGS : wheel
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateWheel(wheel_t* wheel)
{
	int c = wheel - wheels;
	Player* player = playerGetFromSlot(c);
	PAD* pad = player ? player->pPad : 0;
	int held = pad && (pad->hudBits & HUD_TRIANGLE);
	int active = pages[c] == page[c];
	int slot = wheel->slot;
	if (held) {
		releasing[c] = 0;
		if (!(pad->btns & PAD_R2))
			grace[c] = 0;
		else if (!(pad->btns & PAD_L2))
			grace[c] = 5;
		else if (grace[c] && !(pad->btns & PAD_TRIANGLE))
			--grace[c];
		if (active && !grace[c])
			pages[c] = original[c];
		int cycle = grace[c] && !(pad->btns & PAD_L3);
		if (cycle && !cycling[c] && availableCount > WHEEL_SLOTS) {
			first[c] += WHEEL_SLOTS;
			if (first[c] >= availableCount)
				first[c] = 0;
			fillPage(c);
		}
		cycling[c] = cycle;
	} else if (active && pad && !releasing[c]) {
		releasing[c] = 1;
		if ((u32)slot < WHEEL_SLOTS && first[c] + slot < availableCount) {
			int id = available[first[c] + slot];
			clearGadget(&equipped[c]);
			campaignGadget_t* selected = customGadget(id);
			int nativeSlot = selected->nativeSlot;
			if (nativeSlot) {
				if (!playerGetGadgetAmmo(player, nativeSlot))
					playerObfuscate((u32)&player->gadgetBox.ammo.Slot[nativeSlot],
						selected->definition.ammoAmount, OBFUSCATE_MODE_GADGET);
			} else {
				cycleId[c] = 0;
				equipped[c].id = id;
				equipped[c].wait = 90;
			}
		}
	} else if (!active && !releasing[c] && (u32)slot < WHEEL_SLOTS && pages[c] &&
		*pages[c] && (*pages[c])[slot].action > 0 && equipped[c].id) {
		releasing[c] = 1;
		clearGadget(&equipped[c]);
	}
	nativeUpdate(wheel);
	if (held && grace[c] && pages[c] && pages[c] != page[c]) {
		original[c] = pages[c];
		pages[c] = page[c];
	}
	if (!wheel->fade && !held && pages[c] == page[c])
		pages[c] = original[c];
}

static const char* wheelLabel;
static const char* (*nativeMessage)(int);

#if UYA_PAL
#define LABEL_CALL (0x0b38)
#define LABEL_MOVE (0x0040a82d)
#define LABEL_BRANCH (0x12a000e6)
#else
#define LABEL_CALL (0x0b18)
#define LABEL_MOVE (0x0040982d)
#define LABEL_BRANCH (0x126000db)
#endif



/*
 * NAME : wheelMessage
 * DESCRIPTION : Supply the selected campaign name to the native text renderer.
 * NOTES :
 * ARGS : tag
 * RETURN : Module label or original localized text.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static const char* wheelMessage(int tag)
{
	return wheelLabel ? wheelLabel : nativeMessage(tag);
}

/*
 * NAME : installWheelMessage
 * DESCRIPTION : Redirect the wheel's message lookup once per overlay.
 * NOTES : Verify the native null-string check following the call.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void installWheelMessage(void)
{
	u32* call = (u32*)((u32)nativeDraw + LABEL_CALL);
	u32 hook = 0x0c000000 | ((u32)wheelMessage >> 2);
	if (*call == hook || (*call >> 26) != 3 || call[2] != LABEL_MOVE || call[3] != LABEL_BRANCH)
		return;
	nativeMessage = (void*)((*call & 0x03ffffff) << 2);
	*call = hook;
	FlushCache(0);
	FlushCache(2);
}

/*
 * NAME : drawWheel
 * DESCRIPTION : Override only the current canvas's selected campaign label.
 * NOTES :
 * ARGS : wheel
 * RETURN : Native HUD width.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int drawWheel(wheel_t* wheel)
{
	int canvas = wheel - wheels;
	int slot = wheel->slot;
	if (pages[canvas] == page[canvas] && (u32)slot < WHEEL_SLOTS && first[canvas] + slot < availableCount)
		wheelLabel = customGadget(available[first[canvas] + slot])->name;
	int result = nativeDraw(wheel);
	wheelLabel = 0;
	return result;
}

/*
 * NAME : quickSelectUpdate
 * DESCRIPTION : Attach to active native quick-select widgets only.
 * NOTES : The game recreates these callbacks when Triangle opens the wheel.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void quickSelectUpdate(void)
{
	wheels = (wheel_t*)GetAddressImmediate(&vaWheel);
	pages = (wheelSlot_t***)GetAddressImmediate(&vaWheelPages);
	nativeUpdate = (void*)GetAddressImmediate(&vaWheelUpdate);
	if (!wheels || !pages || !nativeUpdate)
		return;

	for (int i = 0; i < 4; ++i) {
		updateGadget(i);
		wheel_t* wheel = &wheels[i];
		if (wheel->update != nativeUpdate || !wheel->draw || wheel->draw == drawWheel || !pages[i] || !*pages[i])
			continue;
		releasing[i] = grace[i] = cycling[i] = 0;
		nativeDraw = wheel->draw;
		installWheelMessage();
		installCycle();
		for (int j = 0; j < WHEEL_SLOTS; ++j)
			slots[i][j] = (*pages[i])[j];
		fillPage(i);
		wheel->update = updateWheel;
		wheel->draw = drawWheel;
	}
}
