#ifndef UYA_FORGE_INTERNAL_H
#define UYA_FORGE_INTERNAL_H

#include "modules/forge/include/forge.h"

extern const moduleApi_t* forgeLoader;
extern int forgeEnabled;
extern int forgeBootToLocalPlay;

void forgeBridgeInit(void);
void forgeBridgeDisable(void);
void forgeBridgeTick(const mapHopApi_t* hop);
void forgeBridgeResume(u32 id);
void forgeBootInit(void);
void forgeBootTick(void);
void forgeBootDisable(void);
int forgeBootAvailable(void);
int forgeBootRequest(u32 id);
int forgeBootCampaign(int level);
u32 forgeBootState(void);
u32 forgeActiveMenu(int index);

#ifdef FORGE_CAMPAIGN
extern int campaignLevel(void) __asm__("campaign_levelGetCurrent");
extern u32 campaignSwitchAddress(void) __asm__("campaign_levelGetSwitchAddress");
extern int campaignSwitch(int level) __asm__("campaign_levelSwitch");
int forgeCampaignParse(const char* name);
int forgeTravelCampaign(void);
void forgeCampaignUpdate(void);
void forgeCampaignDisable(void);
#else
static inline int campaignLevel(void)
{
	return -1;
}
static inline u32 campaignSwitchAddress(void)
{
	return 0;
}
static inline int campaignSwitch(int level)
{
	(void)level;
	return 0;
}
static inline int forgeCampaignParse(const char* name)
{
	(void)name;
	return 0;
}
static inline int forgeTravelCampaign(void)
{
	return 0;
}
static inline void forgeCampaignUpdate(void)
{
}
static inline void forgeCampaignDisable(void)
{
}
#endif

#ifdef FORGE_MULTIPLAYER
int forgeMultiplayerInit(void);
void forgeMultiplayerActivate(void);
void forgeMultiplayerDisable(void);
void forgeMultiplayerUpdate(void);
void forgeSetGameMode(u8 mode);
const mapHopApi_t* forgeHop(void);
#else
static inline int forgeMultiplayerInit(void)
{
	return 0;
}
static inline void forgeMultiplayerActivate(void)
{
}
static inline void forgeMultiplayerDisable(void)
{
}
static inline void forgeMultiplayerUpdate(void)
{
}
static inline void forgeSetGameMode(u8 mode)
{
	(void)mode;
}
static inline const mapHopApi_t* forgeHop(void)
{
	return 0;
}
#endif

#endif
