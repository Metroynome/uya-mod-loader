#include "../shared/forge.h"
#include "../shared/travel.h"
#include "modules/modmenu/include/modmenu.h"

typedef struct campaignArea {
	/* 0x00 */ int level;
	/* 0x04 */ const char* name;
} campaignArea_t;

static const campaignArea_t areas[] = {
	{1, "Veldin"},
	{2, "Florana"},
	{3, "Starship Phoenix"},
	{4, "Marcadia"},
	{5, "Daxx"},
	{6, "Phoenix - Under Attack"},
	{7, "Annihilation Nation"},
	{8, "Aquatos"},
	{9, "Tyhrranosis"},
	{10, "Zeldrin Starport"},
	{11, "Obani Moons"},
	{12, "Rilgar"},
	{13, "Holostar Studios - Ratchet"},
	{14, "Koros"},
	{16, "Kerwan"},
	{17, "Zeldrin Crash Site"},
	{18, "Aridia"},
	{19, "Thran Asteroid Belt"},
	{20, "Final Boss"},
	{21, "Obani Draco"},
	{22, "Mylon"},
	{23, "Holostar Studios - Clank"},
	{24, "Insomniac Museum"},
	{26, "Kerwan - Ranger Missions"},
	{27, "Aquatos Base"},
	{28, "Aquatos Sewers"},
	{29, "Tyhrranosis - Ranger Missions"},
	{31, "Vid-Comic 1"},
	{33, "Vid-Comic 2"},
	{34, "Vid-Comic 3"},
	{32, "Vid-Comic 4"},
	{35, "Vid-Comic 5"},
};
static const modMenuApi_t* menu;
static int selectedArea, tab;

/*
 * NAME : forgeCampaignParse
 * DESCRIPTION : Read a decimal campaign level ID.
 * NOTES :
 * ARGS : name: zero-terminated request argument.
 * RETURN : Supported campaign ID, or zero.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeCampaignParse(const char* name)
{
	int value = 0, i;
	if (!name || !name[0])
		return 0;
	for (i = 0; name[i]; ++i) {
		if (i >= 2 || name[i] < '0' || name[i] > '9')
			return 0;
		value = value * 10 + name[i] - '0';
	}
	for (i = 0; i < (int)(sizeof(areas) / sizeof(areas[0])); ++i)
		if (areas[i].level == value)
			return value;
	return 0;
}

/*
 * NAME : forgeTravelCampaign
 * DESCRIPTION : Identify a ready campaign overlay.
 * NOTES :
 * ARGS :
 * RETURN : Nonzero in a loaded campaign area.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int forgeTravelCampaign(void)
{
	return forgeLoader && forgeLoader->mode == UYA_MODE_CAMPAIGN && campaignLevel() > 0 && campaignSwitchAddress();
}

/*
 * NAME : forgeCampaignDisable
 * DESCRIPTION : Remove the campaign travel menu.
 * NOTES : Pending transitions retain their request state.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeCampaignDisable(void)
{
	if (menu && tab > 0)
		menu->removeTab(tab);
	menu = 0;
	tab = 0;
}

/*
 * NAME : areaLabel
 * DESCRIPTION : Name a selectable campaign area.
 * NOTES :
 * ARGS : unused context and catalog index.
 * RETURN : Area name.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static const char* areaLabel(void* unused, int index)
{
	(void)unused;
	return index >= 0 && index < (int)(sizeof(areas) / sizeof(areas[0])) ? areas[index].name : "";
}

/*
 * NAME : loadArea
 * DESCRIPTION : Load the campaign area selected in Forge.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void loadArea(void* unused)
{
	char name[3];
	int level = areas[selectedArea].level;
	(void)unused;
	name[0] = '0' + level / 10;
	name[1] = '0' + level % 10;
	name[2] = 0;
	forgeTravelRequest(FORGE_DEST_CAMPAIGN, name, 0, 0);
}

/*
 * NAME : forgeCampaignUpdate
 * DESCRIPTION : Register the campaign area selector in supported menus.
 * NOTES :
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void forgeCampaignUpdate(void)
{
	if (forgeLoader->mode != UYA_MODE_CAMPAIGN)
		return;
	if (!menu)
		menu = modmenuFind(forgeLoader);
	if (menu && !tab) {
		static const modMenuItem_t area = {"Campaign Area", MODMENU_RANGE, &selectedArea, 0,
			sizeof(areas) / sizeof(areas[0]) - 1, 1, 0, 0};
		static const modMenuItem_t load = {"Load Selected Area", MODMENU_ACTION, 0, 0, 0, 0, loadArea, 0};
		tab = menu->addTab("forge", "Forge", UYA_MODE_CAMPAIGN);
		if (tab > 0) {
			menu->setItemValueLabel(menu->addItem(tab, &area), areaLabel);
			menu->addItem(tab, &load);
		}
	}
}
