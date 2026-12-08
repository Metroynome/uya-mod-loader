#include "../shared/forge.h"
#include "../shared/addresses.h"
#include "freecam.h"
#include "modules/modmenu/include/modmenu.h"
#include <libuya/pad.h>
#include <libuya/game.h>
#include <libuya/player.h>

static int active(void);
static int applyGameMode(void);

static const modMenuApi_t* menu;
static int tab, item, refreshItem, lastReady = -1, lastRefresh = -1;
static int quickLoadMaps, reloadHeld = 1;
static int chargeboots = 1, infiniteAmmo = 1;
static int selectedGameMode, lastGameContext = -1;
static const moduleConfigField_t settings[] = {
	{"bootToLocalPlay", &forgeBootToLocalPlay, 0, 1},
	{"quickLoadMaps", &quickLoadMaps, 0, 1},
	{"chargeboots", &chargeboots, 0, 1},
	{"infiniteAmmo", &infiniteAmmo, 0, 1},
	{"gameMode", &selectedGameMode, FORGE_MODE_SIEGE, FORGE_MODE_DM},
	{"freecam", &forgeFreecam.enabled, 0, 1},
	{"freecamAirwalk", &forgeFreecam.airwalk, 0, 1},
	{"freecamLockPosition", &forgeFreecam.lockPosition, 0, 1},
	{"freecamLockAnimation", &forgeFreecam.lockAnimation, 0, 1}
};
static const forgeApi_t service = {FORGE_API_VERSION, sizeof(forgeApi_t), active, &quickLoadMaps, applyGameMode};

static int active(void)
{
	return forgeEnabled && forgeLoader->context == UYA_CONTEXT_LOCAL;
}

/* libuya GameOptions starts at GameSettings + 0x188. Forge owns only these
 * two byte-sized flags while active, including in Local Play staging. */
static void applyGameOptions(void* unused)
{
	u32 gameSettings;
	volatile u8* options;
	(void)unused;
	if (!active() || forgeLoader->mode != UYA_MODE_MULTIPLAYER)
		return;
	gameSettings = WORD(GAME_SETTINGS);
	if (gameSettings < 0x100000 || gameSettings > 0x1fffe00 || (gameSettings & 3))
		return;
	options = (volatile u8*)(gameSettings + 0x188);
	options[0x12] = chargeboots;
	options[0x13] = infiniteAmmo;
	*(volatile u8*)(GAME_SETTINGS + 8 + 0x12) = chargeboots;
	*(volatile u8*)(GAME_SETTINGS + 8 + 0x13) = infiniteAmmo;
}

static const char* gameModeLabel(void* unused, int mode)
{
	static const char* names[] = {"Siege", "CTF", "Deathmatch"};
	(void)unused;
	return mode >= FORGE_MODE_SIEGE && mode <= FORGE_MODE_DM ? names[mode] : "Unavailable";
}

/* The Create Game selector calls this resident preset routine. It resets the
 * 22 setup rule bytes, then applies the selected mode's objective defaults.
 * Copy those rules into the active settings as well; hops reuse that object. */
static int applyGameMode(void)
{
	u32 gameSettings, i;
	volatile u8* options;
	const volatile u8* setup = (void*)(GAME_SETTINGS + 8);
	if (!active() || forgeLoader->mode != UYA_MODE_MULTIPLAYER ||
	    selectedGameMode < FORGE_MODE_SIEGE || selectedGameMode > FORGE_MODE_DM)
		return 0;
	gameSettings = WORD(GAME_SETTINGS);
	if (gameSettings < 0x100000 || gameSettings > 0x1fffe00 || (gameSettings & 3) ||
	    WORD(MODE_PRESET) != 0x27bdfff0 || WORD(MODE_PRESET + 4) != 0xffb00000 ||
	    WORD(MODE_PRESET + 8) != 0xffbf0008 || WORD(MODE_PRESET + 20) != 0x24030001)
		return 0;
	/* Map Loader calls this before player teardown for every start/reload/hop.
	 * Release camera input while the original player and overlay are valid. */
	forgeFreecamReset();
	/* Leave existing rules intact when a reload keeps the current mode. */
	if (WORD(gameSettings + 0x180) != (u32)selectedGameMode) {
		FORGE_MODE_PRESET(selectedGameMode);
		options = (void*)(gameSettings + 0x188);
		for (i = 0; i < 22; ++i)
			options[i] = setup[i];
		options[0x15] = selectedGameMode != FORGE_MODE_DM;
		*(volatile u8*)(GAME_SETTINGS + 8 + 0x15) = options[0x15];
		WORD(gameSettings + 0x180) = selectedGameMode;
	}
	WORD(GAME_MODE) = selectedGameMode;
	applyGameOptions(0);
	return 1;
}

static void gameModeChanged(void* unused)
{
	u32 current, child, i;
	const char* name;
	(void)unused;
	/* Staging's label is child 2; retail builds it from GAME_MODE on entry. */
	if (lastGameContext != FORGE_CONTEXT_STAGING || !applyGameMode())
		return;
	current = forgeActiveMenu(23);
	if (!current || WORD(current + 0x10c) < 3)
		return;
	child = WORD(current + 0x118);
	if (child < 0x100000 || child > 0x1ffff80 || (child & 3))
		return;
	name = gameModeLabel(0, selectedGameMode);
	for (i = 0; i < 31 && name[i]; ++i)
		((volatile char*)child)[0x14 + i] = name[i];
	((volatile char*)child)[0x14 + i] = 0;
}

void forgeSetGameMode(u8 mode)
{
	selectedGameMode = mode;
	gameModeChanged(0);
}

static void configAction(void* saving)
{
	u32 count = sizeof(settings) / sizeof(settings[0]);
	int result = saving ? forgeLoader->saveConfig("forge", settings, count) : forgeLoader->loadConfig("forge", settings, count);
	applyGameOptions(0);
	if (!saving && result >= 0)
		gameModeChanged(0);
	forgeLoader->print("forge: %s settings result=%d\n", saving ? "save" : "load", result);
}

const mapHopApi_t* forgeHop(void)
{
	const mapHopApi_t* p = forgeLoader->findService(MAP_HOP_SERVICE_ID, FORGE_API_VERSION);
	return p && p->version == FORGE_API_VERSION && p->size >= sizeof(*p) ? p : 0;
}

static void reload(void* unused)
{
	const mapHopApi_t* p = forgeHop();
	(void)unused;
	if (p && p->reload() > 0 && menu)
		menu->close();
}

/* Match DL Forge. A fresh press is required after menus and loading. */
static void reloadShortcut(const mapHopApi_t* p)
{
	int i, held = 0;
	if (!active() || !p || p->context() != FORGE_CONTEXT_GAME || !isInGame() ||
	    (menu && menu->isOpen())) {
		reloadHeld = 1;
		return;
	}
	for (i = 0; i < GAME_MAX_PLAYERS; ++i) {
		Player* player = playerGetFromSlot(i);
		PAD* pad;
		if (!player || !player->isLocal || player->fps.vars.cam_slot < 0 ||
		    player->fps.vars.cam_slot >= GAME_MAX_LOCALS)
			continue;
		if (player->pauseOn || player->pauseTimer) {
			reloadHeld = 1;
			return;
		}
		pad = playerGetPad(player);
		if (player->fps.vars.cam_slot == 0 && pad)
			held = (pad->btns & (PAD_L1 | PAD_UP | PAD_CIRCLE)) == 0;
	}
	if (held && !reloadHeld && p->available())
		reload(0);
	reloadHeld = held;
}

static void refresh(void* unused)
{
	const mapHopApi_t* p = forgeHop();
	(void)unused;
	if (p && !p->request(FORGE_REFRESH, 0) && menu)
		menu->close();
}


/*
 * NAME : forgeMultiplayerInit
 * DESCRIPTION : Load Local Play preferences and publish its service.
 * NOTES :
 * ARGS :
 * RETURN : Service registration result.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeMultiplayerInit(void)
{
	forgeFreecamInit(forgeLoader);
	forgeLoader->loadConfig("forge", settings, sizeof(settings) / sizeof(settings[0]));
	return forgeLoader->publishService(FORGE_SERVICE_ID, FORGE_API_VERSION, &service);
}

/*
 * NAME : forgeMultiplayerActivate
 * DESCRIPTION : Require a fresh reload shortcut after activation.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeMultiplayerActivate(void)
{
	reloadHeld = 1;
}

/*
 * NAME : forgeMultiplayerDisable
 * DESCRIPTION : Restore camera controls and remove the Local Play tab.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeMultiplayerDisable(void)
{
	forgeFreecamReset();
	reloadHeld = 1;
	if (menu && tab > 0)
		menu->removeTab(tab);
	menu = 0;
	tab = 0;
	lastReady = lastGameContext = -1;
}

/*
 * NAME : forgeMultiplayerUpdate
 * DESCRIPTION : Update Local Play settings, camera and menu controls.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeMultiplayerUpdate(void)
{
	if (forgeLoader->mode != UYA_MODE_MULTIPLAYER) {
		reloadHeld = 1;
		forgeFreecamUpdate(0, 0);
		forgeBridgeTick(0);
		return;
	}
	applyGameOptions(0);
	const mapHopApi_t* p = forgeHop();
	int ready = p && p->available();
	int context = p ? p->context() : FORGE_CONTEXT_UNAVAILABLE;
	u32 current = WORD(GAME_SETTINGS);
	static const modMenuItem_t action = {"Reload Current Map", MODMENU_ACTION, 0, 0, 0, 0, reload, 0};
	static const modMenuItem_t refreshAction = {"Refresh Custom Maps", MODMENU_ACTION, 0, 0, 0, 0, refresh, 0};
	static const modMenuItem_t boot = {"Boot to Local Play", MODMENU_TOGGLE, &forgeBootToLocalPlay, 0, 1, 1, 0, 0};
	static const modMenuItem_t quick = {"Quick Load Maps", MODMENU_TOGGLE, &quickLoadMaps, 0, 1, 1, 0, 0};
	static const modMenuItem_t boots = {"Chargeboots", MODMENU_TOGGLE, &chargeboots, 0, 1, 1, applyGameOptions, 0};
	static const modMenuItem_t ammo = {"Infinite Ammo", MODMENU_TOGGLE, &infiniteAmmo, 0, 1, 1, applyGameOptions, 0};
	static const modMenuItem_t mode = {
		"Game Mode", MODMENU_RANGE, &selectedGameMode, FORGE_MODE_SIEGE, FORGE_MODE_DM, 1, gameModeChanged, 0
	};
	static const modMenuItem_t gameHeader = {"Game Settings", MODMENU_HEADER, 0, 0, 0, 0, 0, 0};
	static const modMenuItem_t freecamHeader = {"Free Cam Settings", MODMENU_HEADER, 0, 0, 0, 0, 0, 0};
	static const modMenuItem_t freecam = {"Free Cam", MODMENU_TOGGLE, &forgeFreecam.enabled, 0, 1, 1, 0, 0};
	static const modMenuItem_t freecamHelp = {"L1 + \x1d: toggle free cam in game", MODMENU_LABEL, 0, 0, 0, 0, 0, 0};
	static const modMenuItem_t airwalk = {"Free Cam Airwalk", MODMENU_TOGGLE, &forgeFreecam.airwalk, 0, 1, 1, 0, 0};
	static const modMenuItem_t lockPosition = {"Free Cam Lock Position", MODMENU_TOGGLE, &forgeFreecam.lockPosition, 0, 1, 1, 0, 0};
	static const modMenuItem_t lockAnimation = {"Free Cam Lock Animation", MODMENU_TOGGLE, &forgeFreecam.lockAnimation, 0, 1, 1, 0, 0};
	static const modMenuItem_t config = {"", MODMENU_BUTTON_ROW, 0, 0, 0, 0, 0, 0};
	static const modMenuButton_t configButtons[] = {
		{"Load Settings", configAction, 0},
		{"Save Settings", configAction, (void*)1}
	};
	int canRefresh = p && p->context() && p->state() != FORGE_SCANNING && p->state() != FORGE_LOADING;
	/* Adopt each game's actual mode. In-game edits remain pending until a
	 * reload/hop calls applyGameMode; staging edits update settings immediately. */
	if (context && (context == FORGE_CONTEXT_STAGING || context != lastGameContext) &&
	    current >= 0x100000 && current <= 0x1fffe00 && !(current & 3) &&
	    WORD(current + 0x180) <= FORGE_MODE_DM)
		selectedGameMode = WORD(current + 0x180);
	lastGameContext = context;
	forgeBridgeTick(p);
	if (menu && p && (p->state() == FORGE_SCANNING || p->state() == FORGE_LOADING))
		menu->close();
	if (!menu)
		menu = modmenuFind(forgeLoader);
	forgeFreecamUpdate(menu && menu->isOpen(), p && p->state() == FORGE_LOADING);
	reloadShortcut(p);
	if (!menu)
		return;
	if (tab <= 0) {
		tab = menu->addTab("forge", "Forge", UYA_MODE_MULTIPLAYER);
		if (tab <= 0)
			return;
		menu->setTabContexts(tab, UYA_CONTEXT_LOCAL);
		item = menu->addItem(tab, &action);
		refreshItem = menu->addItem(tab, &refreshAction);
		menu->addItem(tab, &boot);
		menu->addItem(tab, &quick);
		menu->addItem(tab, &gameHeader);
		menu->setItemValueLabel(menu->addItem(tab, &mode), gameModeLabel);
		menu->addItem(tab, &boots);
		menu->addItem(tab, &ammo);
		menu->addItem(tab, &freecamHeader);
		menu->addItem(tab, &freecam);
		menu->addItem(tab, &freecamHelp);
		menu->addItem(tab, &airwalk);
		menu->addItem(tab, &lockPosition);
		menu->addItem(tab, &lockAnimation);
		menu->setItemButtons(menu->addItem(tab, &config), configButtons, 2);
		lastReady = lastRefresh = -1;
	}
	if (lastRefresh != canRefresh) {
		menu->setItemEnabled(refreshItem, canRefresh);
		lastRefresh = canRefresh;
	}
	if (lastReady != ready) {
		menu->setItemEnabled(item, ready);
		lastReady = ready;
	}
}
