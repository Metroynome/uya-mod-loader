#include "forge.h"
#include "travel.h"
#include "addresses.h"
#ifdef FORGE_MULTIPLAYER
#include "modules/modmenu/include/modmenu.h"
#endif

typedef enum forgeBootStage {
	FORGE_BOOT_INITIAL,
	FORGE_BOOT_MULTIPLAYER,
	FORGE_BOOT_CREATE,
	FORGE_BOOT_STAGING,
	FORGE_BOOT_DONE
} forgeBootStage_e;

/* Sony's EE startup argument block; pointer offsets describe the 32-bit ABI. */
typedef struct bootArguments {
	/* 0x00 */ u32 count;
	/* 0x04 */ const char* values[16];
	/* 0x44 */ char buffer[256];
} bootArguments_t;

#ifdef FORGE_MULTIPLAYER
static int bootRequested;
static u32 bootRequestId;
static int previewSkipped;
#endif
#ifdef FORGE_CAMPAIGN
static int bootCampaignLevel;
#endif
static forgeBootStage_e bootStage;
static forgeState_e bootResult;

/*
 * NAME : execMultiplayer
 * DESCRIPTION : Carry a Forge target through the multiplayer ELF handoff.
 * NOTES :
 * ARGS : Native executable and startup arguments.
 * RETURN : Native Exec result.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
#ifdef FORGE_MULTIPLAYER
static int execMultiplayer(const char* path, int count, char** values)
{
	char tag[18 + FORGE_FILENAME_SIZE] = "FORGE=";
	char* arguments[3] = {values[0], values[1], tag};
	const char* hex = "0123456789abcdef";
	const char* target = forgeTravelBootName();
	int i;
	(void)count;
	for (i = 0; i < 8; ++i)
		tag[6 + i] = hex[(bootRequestId >> (28 - i * 4)) & 15];
	tag[14] = 0;
	if (target) {
		tag[14] = ':';
		tag[15] = '0' + forgeTravelGameMode();
		tag[16] = ':';
		for (i = 0; i < FORGE_FILENAME_SIZE && target[i]; ++i)
			tag[17 + i] = target[i];
		tag[17 + i] = 0;
	}
	/* Preserve the two native arguments, including the untouched BOPT data.
	 * I5BOOT forwards our extra argument to the multiplayer ELF's _args. */
	return ((int (*)(const char*, int, char**))BOOT_EXEC)(path, 3, arguments);
}

/*
 * NAME : resumeBoot
 * DESCRIPTION : Restore a pending boot request from native startup arguments.
 * NOTES :
 * ARGS :
 * RETURN : Nonzero when a Forge tag was restored.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int resumeBoot(void)
{
	const volatile bootArguments_t* arguments = (void*)MULTIPLAYER_ARGS;
	const char* prefix = "FORGE=";
	u32 i, j, id;
	if (forgeLoader->mode != UYA_MODE_MULTIPLAYER || arguments->count > 16)
		return 0;
	for (i = 0; i < arguments->count; ++i) {
		const char* value = arguments->values[i];
		if ((u32)value < MULTIPLAYER_ARGS + 0x44 ||
		    (u32)value > MULTIPLAYER_ARGS + sizeof(*arguments) - 15)
			continue;
		for (j = 0; j < 6 && value[j] == prefix[j]; ++j)
			;
		if (j != 6 || (value[14] && value[14] != ':'))
			continue;
		id = 0;
		for (j = 6; j < 14; ++j) {
			u32 digit = value[j] >= '0' && value[j] <= '9' ? value[j] - '0' :
			            value[j] >= 'a' && value[j] <= 'f' ? value[j] - 'a' + 10 : 16;
			if (digit == 16)
				break;
			id = (id << 4) | digit;
		}
		if (j != 14)
			continue;
		bootRequested = 1;
		bootRequestId = id;
		bootStage = FORGE_BOOT_MULTIPLAYER;
		bootResult = FORGE_LOADING;
		if (value[14] == ':') {
			u32 limit = MULTIPLAYER_ARGS + sizeof(*arguments) - (u32)value;
			if (limit < 19 || value[15] < '0' || value[15] > '2' || value[16] != ':')
				continue;
			for (j = 17; j < limit && j < 17 + FORGE_FILENAME_SIZE && value[j]; ++j)
				;
			if (j == limit || j == 17 + FORGE_FILENAME_SIZE || j == 17)
				continue;
			forgeTravelResume(value + 17, value[15] - '0', id);
		}
		if (id)
			forgeBridgeResume(id);
		return 1;
	}
	return 0;
}

#endif

/*
 * NAME : forgeActiveMenu
 * DESCRIPTION : Find the foremost active native menu.
 * NOTES :
 * ARGS : index: native menu index.
 * RETURN : Menu address, or zero.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
#ifdef FORGE_MULTIPLAYER
u32 forgeActiveMenu(int index)
{
	u32 expected = WORD(UI_POINTERS + index * 4);
	int i;
	if (!expected)
		return 0;
	for (i = 2; i >= 0; --i) {
		u32 current = WORD(UI_ACTIVE + i * 4);
		if (current)
			return current == expected ? current : 0;
	}
	return 0;
}
#endif

/*
 * NAME : forgeBootAvailable
 * DESCRIPTION : Identify the verified campaign boot menu.
 * NOTES :
 * ARGS :
 * RETURN : Nonzero when a boot request can be queued.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeBootAvailable(void)
{
	return forgeEnabled && forgeLoader->mode == UYA_MODE_CAMPAIGN && (int)WORD(CAMPAIGN_LEVEL) == -1 &&
	       WORD(BOOT_SITE) == BOOT_ORIGINAL &&
#ifdef FORGE_MULTIPLAYER
	       WORD(BOOT_MULTIPLAYER) == 0x3c02001d &&
	       WORD(BOOT_MULTIPLAYER + 4) == 0x27bdffc0 &&
	       WORD(BOOT_EXEC_CALL) == (0x0c000000 | (BOOT_EXEC >> 2)) &&
#endif
	       (bootStage == FORGE_BOOT_INITIAL || bootStage == FORGE_BOOT_DONE);
}

/*
 * NAME : forgeBootState
 * DESCRIPTION : Read the pending boot handoff status.
 * NOTES :
 * ARGS :
 * RETURN : Forge request state.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 forgeBootState(void)
{
	return bootResult;
}

/*
 * NAME : forgeBootTick
 * DESCRIPTION : Advance the Local Play boot handoff.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeBootTick(void)
{
#ifdef FORGE_MULTIPLAYER
	u32 current;
	if (bootStage == FORGE_BOOT_DONE)
		return;
	if (!forgeBootToLocalPlay && !bootRequested) {
		bootStage = FORGE_BOOT_DONE;
		return;
	}
	if (forgeLoader->mode == UYA_MODE_CAMPAIGN) {
		/* Returning from multiplayer carries BOPT settings. Automatic boot
		 * only redirects a cold start; explicit requests can redirect again. */
		if (!bootRequested && *(volatile u8*)BOOT_PARSED_OPTIONS) {
			bootStage = FORGE_BOOT_DONE;
			return;
		}
		if (bootStage == FORGE_BOOT_INITIAL && forgeBootAvailable()) {
			/* Apply the supplied boot-to-multiplayer jump. Retail executes it
			 * after this tick returns, so ExecPS2 cannot strand the forgeLoader busy. */
			WORD(BOOT_EXEC_CALL) = 0x0c000000 | ((u32)execMultiplayer >> 2);
			WORD(BOOT_SITE) = BOOT_JUMP;
			forgeLoader->flushCache(0);
			forgeLoader->flushCache(2);
			bootStage = FORGE_BOOT_MULTIPLAYER;
		}
		return;
	}
	if (!forgeEnabled || forgeLoader->context != UYA_CONTEXT_LOCAL || WORD(LEVEL_ID) != 39 || WORD(SCENE_READY) != 1)
		return;
	if (bootStage == FORGE_BOOT_INITIAL) {
		bootStage = FORGE_BOOT_DONE;
		return;
	}
	if (bootStage == FORGE_BOOT_MULTIPLAYER && (current = forgeActiveMenu(24))) {
		if (WORD(WORD(current + 0x60) + 0x14) != LANDING_UPDATE || WORD(LANDING_UPDATE) != 0x27bdffc0)
			return;
		/* Native UI select event on the Local Play entry. No controller data
		 * is injected; the landing screen initializes offline network state. */
		WORD(current + 0x290) = 1;
		((int (*)(u32, int))LANDING_UPDATE)(current, 7);
		bootStage = FORGE_BOOT_CREATE;
	} else if (bootStage == FORGE_BOOT_CREATE && (current = forgeActiveMenu(21))) {
		u32 manager = WORD(UI_MANAGER);
		if (!manager || WORD(CREATE_GAME) != 0x27bdfdf0) {
			bootStage = FORGE_BOOT_DONE;
			bootResult = FORGE_FAILED;
			return;
		}
		/* Same submission callback and next-screen assignment as retail's
		 * Create Game action. It builds the roster/settings, not a match. */
		if (((int (*)(u32))CREATE_GAME)(current)) {
			WORD(manager + 0x284) = 23;
			bootStage = FORGE_BOOT_STAGING;
		} else {
			bootStage = FORGE_BOOT_DONE;
			bootResult = FORGE_FAILED;
		}
	} else if (bootStage == FORGE_BOOT_STAGING && forgeActiveMenu(23)) {
		bootStage = FORGE_BOOT_DONE;
		bootResult = FORGE_COMPLETE;
	}
#endif
}

/*
 * NAME : forgeBootRequest
 * DESCRIPTION : Queue the existing boot-to-Local-Play path.
 * NOTES :
 * ARGS : requestId: PINE request ID.
 * RETURN : Zero when accepted, otherwise a Forge error.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeBootRequest(u32 requestId)
{
#ifndef FORGE_MULTIPLAYER
	(void)requestId;
	return FORGE_ERROR_INACTIVE;
#else
	const modMenuApi_t* currentMenu;
	if (!forgeBootAvailable())
		return FORGE_ERROR_CONTEXT;
	currentMenu = modmenuFind(forgeLoader);
	if (currentMenu)
		currentMenu->close();
	bootRequested = 1;
	bootRequestId = requestId;
	bootResult = FORGE_LOADING;
	bootStage = FORGE_BOOT_INITIAL;
	forgeBootTick();
	return 0;
#endif
}

#ifdef FORGE_CAMPAIGN
/*
 * NAME : startBootCampaign
 * DESCRIPTION : Start campaign travel from the native menu update.
 * NOTES : Initial-save loading must not run inside the loader's sync hook.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void startBootCampaign(void)
{
	extern int campaignNewGame(int level) __asm__("campaign_levelStartNewGame");
	WORD(BOOT_SITE) = BOOT_ORIGINAL;
	forgeLoader->flushCache(0);
	forgeLoader->flushCache(2);
	bootResult = campaignNewGame(bootCampaignLevel) ? FORGE_COMPLETE : FORGE_FAILED;
}

#endif

/*
 * NAME : forgeBootCampaign
 * DESCRIPTION : Defer campaign startup to the native main-menu call site.
 * NOTES : Restores the original call before loading any campaign data.
 * ARGS : level: campaign destination.
 * RETURN : Nonzero when queued.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeBootCampaign(int level)
{
#ifndef FORGE_CAMPAIGN
	(void)level;
	return 0;
#else
	if (!forgeBootAvailable())
		return 0;
	bootCampaignLevel = level;
	bootResult = FORGE_LOADING;
	WORD(BOOT_SITE) = 0x0c000000 | ((u32)startBootCampaign >> 2);
	forgeLoader->flushCache(0);
	forgeLoader->flushCache(2);
	return 1;
#endif
}


/*
 * NAME : forgeBootInit
 * DESCRIPTION : Prepare the boot menu and restore a multiplayer handoff.
 * NOTES : Skip the blocking preview through retail's no-movie path.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeBootInit(void)
{
#ifdef FORGE_MULTIPLAYER
	resumeBoot();
	/* The blocking title movie stops module ticks and therefore PINE requests.
	 * Take retail's existing no-movie path while Forge owns the boot screen. */
	if (forgeEnabled && forgeLoader->mode == UYA_MODE_CAMPAIGN &&
	    (int)WORD(CAMPAIGN_LEVEL) == -1 && WORD(BOOT_PREVIEW) == 0x27bdff90 &&
	    WORD(BOOT_PREVIEW + 0x30) == 0x14400009) {
		WORD(BOOT_PREVIEW + 0x30) = 0;
		previewSkipped = 1;
		forgeLoader->flushCache(0);
		forgeLoader->flushCache(2);
	}
#endif
}

/*
 * NAME : forgeBootDisable
 * DESCRIPTION : Restore preview playback and cancel interrupted boot requests.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeBootDisable(void)
{
#ifdef FORGE_MULTIPLAYER
	if (previewSkipped) {
		if (forgeLoader->mode == UYA_MODE_CAMPAIGN &&
		    (int)WORD(CAMPAIGN_LEVEL) == -1 && WORD(BOOT_PREVIEW) == 0x27bdff90 &&
		    WORD(BOOT_PREVIEW + 0x30) == 0) {
			WORD(BOOT_PREVIEW + 0x30) = 0x14400009;
			forgeLoader->flushCache(0);
			forgeLoader->flushCache(2);
		}
		previewSkipped = 0;
	}
	if (bootResult == FORGE_LOADING && forgeLoader->mode == UYA_MODE_MULTIPLAYER &&
	    WORD(NET_INFO + 0x130) >= 5 && WORD(NET_INFO + 0x130) <= 12) {
		bootResult = FORGE_FAILED;
		bootStage = FORGE_BOOT_DONE;
	}
#endif
}
