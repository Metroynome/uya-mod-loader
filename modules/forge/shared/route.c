#include "travel.h"
#include "forge.h"
#include "modules/modmenu/include/modmenu.h"

typedef enum travelPhase {
	TRAVEL_IDLE,
	TRAVEL_CAMPAIGN_START,
	TRAVEL_CAMPAIGN_WAIT,
	TRAVEL_BOOT_WAIT,
	TRAVEL_LOCAL_SELECT,
	TRAVEL_LOCAL_WAIT,
	TRAVEL_LOCAL_START,
	TRAVEL_LOCAL_LOAD
} travelPhase_e;

static const moduleApi_t* api;
static travelPhase_e phase;
static u32 result, error, ticks;
static u8 mode;
static int target, source;
static char filename[FORGE_FILENAME_SIZE];

/*
 * NAME : finish
 * DESCRIPTION : Finish the current travel request.
 * NOTES :
 * ARGS : code: zero for success.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void finish(u32 code)
{
	error = code;
	result = code ? FORGE_FAILED : FORGE_COMPLETE;
	phase = TRAVEL_IDLE;
}

/*
 * NAME : forgeTravelAvailable
 * DESCRIPTION : Report whether travel can accept a request.
 * NOTES :
 * ARGS :
 * RETURN : Nonzero in a supported destination context.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeTravelAvailable(void)
{
	return api && (forgeBootAvailable() || forgeTravelCampaign()
#ifdef FORGE_MULTIPLAYER
	       || (api->mode == UYA_MODE_MULTIPLAYER && api->context == UYA_CONTEXT_LOCAL)
#endif
	);
}

/*
 * NAME : forgeTravelInit
 * DESCRIPTION : Attach travel handling to Forge's loader API.
 * NOTES :
 * ARGS : loader: module API.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeTravelInit(const moduleApi_t* loader)
{
	api = loader;
}

/*
 * NAME : forgeTravelDisable
 * DESCRIPTION : Remove the campaign travel menu.
 * NOTES : Pending transitions retain their request state.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeTravelDisable(void)
{
	forgeCampaignDisable();
}

/*
 * NAME : forgeTravelRequest
 * DESCRIPTION : Queue a campaign or Local Play destination.
 * NOTES : Cross-mode travel starts at boot; loaded games stay in their mode.
 * ARGS : destination, map argument, multiplayer rules and request ID.
 * RETURN : Zero when accepted, otherwise a Forge error.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeTravelRequest(u8 destination, const char* name, u8 gameMode, u32 id)
{
	int i, boot = forgeBootAvailable();
#ifndef FORGE_MULTIPLAYER
	(void)gameMode;
#endif
	if (phase != TRAVEL_IDLE)
		return FORGE_ERROR_BUSY;
	if (destination > FORGE_DEST_LOCAL_PLAY)
		return FORGE_ERROR_DESTINATION;
	if (destination == FORGE_DEST_CURRENT) {
		if (boot) {
			api->print("forge: choose Campaign or Local Play before loading a map.\n");
			return FORGE_ERROR_CHOOSE_DESTINATION;
		}
		if (forgeTravelCampaign())
			destination = FORGE_DEST_CAMPAIGN;
		else if (api->mode == UYA_MODE_MULTIPLAYER && api->context == UYA_CONTEXT_LOCAL)
			destination = FORGE_DEST_LOCAL_PLAY;
		else
			return FORGE_ERROR_CHOOSE_DESTINATION;
	}
	if (!name || !name[0])
		return FORGE_ERROR_NAME;
	for (i = 0; i < FORGE_FILENAME_SIZE && name[i]; ++i)
		;
	if (i == FORGE_FILENAME_SIZE)
		return FORGE_ERROR_NAME;
	if (destination == FORGE_DEST_CAMPAIGN) {
#ifndef FORGE_CAMPAIGN
		return FORGE_ERROR_INACTIVE;
#else
		target = forgeCampaignParse(name);
		if (!target)
			return FORGE_ERROR_NOT_FOUND;
		if (!boot && !forgeTravelCampaign())
			return FORGE_ERROR_CONTEXT;
		source = campaignLevel();
		phase = TRAVEL_CAMPAIGN_START;
#endif
	} else {
#ifndef FORGE_MULTIPLAYER
		return FORGE_ERROR_INACTIVE;
#else
		if (gameMode > FORGE_MODE_DM)
			return FORGE_ERROR_MODE;
		if (!boot && (api->mode != UYA_MODE_MULTIPLAYER || api->context != UYA_CONTEXT_LOCAL))
			return FORGE_ERROR_CONTEXT;
		for (i = 0; name[i]; ++i)
			filename[i] = name[i];
		filename[i] = 0;
		mode = gameMode;
		phase = boot ? TRAVEL_BOOT_WAIT : TRAVEL_LOCAL_SELECT;
#endif
	}
	result = FORGE_LOADING;
	error = ticks = 0;
	if (api->mode == UYA_MODE_CAMPAIGN) {
		const modMenuApi_t* menu = modmenuFind(api);
		if (menu)
			menu->close();
	}
	if (phase == TRAVEL_BOOT_WAIT) {
		int code = forgeBootRequest(id);
		if (code) {
			finish(code);
			return code;
		}
	}
	return 0;
}

/*
 * NAME : forgeTravelResume
 * DESCRIPTION : Restore a Local Play target after the ELF handoff.
 * NOTES :
 * ARGS : name, multiplayer rules and original request ID.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeTravelResume(const char* name, u8 gameMode, u32 id)
{
	(void)id;
	int i;
	for (i = 0; i < FORGE_FILENAME_SIZE - 1 && name[i]; ++i)
		filename[i] = name[i];
	filename[i] = 0;
	mode = gameMode;
	phase = TRAVEL_BOOT_WAIT;
	result = FORGE_LOADING;
	error = ticks = 0;
}

/*
 * NAME : forgeTravelBootName
 * DESCRIPTION : Supply the target for the multiplayer startup argument.
 * NOTES :
 * ARGS :
 * RETURN : Target name while booting Local Play, otherwise zero.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
const char* forgeTravelBootName(void)
{
	return phase == TRAVEL_BOOT_WAIT ? filename : 0;
}

/*
 * NAME : forgeTravelGameMode
 * DESCRIPTION : Read pending multiplayer rules.
 * NOTES :
 * ARGS :
 * RETURN : Siege, CTF or Deathmatch.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u8 forgeTravelGameMode(void)
{
	return mode;
}

/*
 * NAME : forgeTravelState
 * DESCRIPTION : Read asynchronous travel status.
 * NOTES :
 * ARGS :
 * RETURN : Forge request state.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 forgeTravelState(void)
{
	return result;
}

/*
 * NAME : forgeTravelError
 * DESCRIPTION : Read the last travel failure.
 * NOTES :
 * ARGS :
 * RETURN : Forge error code.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 forgeTravelError(void)
{
	return error;
}

/*
 * NAME : forgeTravelTick
 * DESCRIPTION : Advance travel through native loading and staging.
 * NOTES : No native transition is called from a menu callback.
 * ARGS : hop: optional Local Play map service.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeTravelTick(const mapHopApi_t* hop)
{
	int code = 0;
	if (phase != TRAVEL_IDLE && ++ticks > 36000)
		finish(FORGE_ERROR_LOAD);
	if (phase == TRAVEL_CAMPAIGN_START) {
		if (!(source == -1 ? forgeBootCampaign(target) : campaignSwitch(target)))
			finish(FORGE_ERROR_LOAD);
		else
			phase = TRAVEL_CAMPAIGN_WAIT;
	} else if (phase == TRAVEL_CAMPAIGN_WAIT) {
		int level = campaignLevel();
		if (source == -1 && forgeBootState() == FORGE_FAILED) {
			finish(FORGE_ERROR_LOAD);
			return;
		}
		/* Native story routing can substitute the Phoenix siege or Clank's
		 * Holostar section. Require the new overlay's verified entry point. */
		if ((level == target || (target == 3 && level == 6) || (target == 13 && level == 23)) &&
		    ticks > 1 && campaignSwitchAddress())
			finish(0);
	} else if (phase == TRAVEL_BOOT_WAIT) {
		if (forgeBootState() == FORGE_COMPLETE)
			phase = TRAVEL_LOCAL_SELECT;
		else if (forgeBootState() == FORGE_FAILED)
			finish(FORGE_ERROR_LOAD);
	} else if (phase == TRAVEL_LOCAL_SELECT) {
		if (!hop || !hop->context())
			finish(FORGE_ERROR_INACTIVE);
		else {
			forgeSetGameMode(mode);
			code = hop->request(filename[0] == '4' && filename[1] >= '0' &&
			                    filename[1] <= '9' && !filename[2] ?
			                    FORGE_SELECT_RETAIL : FORGE_REFRESH_SELECT, filename);
			/* Staging can appear before its initial map scan finishes. Busy
			 * means nothing was queued, so wait rather than fail or duplicate it. */
			if (code == FORGE_ERROR_BUSY)
				code = 0;
			else if (!code)
				phase = TRAVEL_LOCAL_WAIT;
		}
	} else if (phase == TRAVEL_LOCAL_WAIT) {
		if (!hop || hop->state() == FORGE_FAILED)
			finish(hop ? hop->error() : FORGE_ERROR_INACTIVE);
		else if (hop->state() == FORGE_COMPLETE) {
			if (hop->context() == FORGE_CONTEXT_STAGING)
				phase = TRAVEL_LOCAL_START;
			else
				finish(0);
		}
	} else if (phase == TRAVEL_LOCAL_START) {
		code = hop ? hop->request(FORGE_START_GAME, 0) : FORGE_ERROR_INACTIVE;
		if (code == FORGE_ERROR_BUSY)
			code = 0;
		else if (!code)
			phase = TRAVEL_LOCAL_LOAD;
	} else if (phase == TRAVEL_LOCAL_LOAD) {
		if (!hop || hop->state() == FORGE_FAILED)
			finish(hop ? hop->error() : FORGE_ERROR_INACTIVE);
		else if (hop->state() == FORGE_COMPLETE)
			finish(0);
	}
	if (code)
		finish(code);
	forgeCampaignUpdate();
}
