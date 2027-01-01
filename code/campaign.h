/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once
#include "abstype.h"

#include "campaign.hh"
#include "vq.hh"

#include <string>

class CCINIClass;

class CampaignClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:
		CampaignClass(char const * name = NULL);
		virtual ~CampaignClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;

		virtual bool Read_INI(CCINIClass const & ini) override;

		static CampaignType From_Name(char const * name);

	public:
		/*
		 * This is the side the campaign is played as, read from its "CD" key. The key is
		 * named for the game disc the campaign shipped on, one disc per side, which is why
		 * 0 means GDI, 1 means Nod and 2 means Firestorm. Only the first two get an intro.
		 */
		int CDNumber;

		/*
		 * This is the file name of the scenario that the campaign opens with. It is forced to
		 * upper case as it is read from the rules, and any archive prefix is taken off it.
		 */
		char ScenarioName[_MAX_FNAME+_MAX_EXT];

		/*
		 * The archive the scenario's prefix names, such as RA2 for RA2->ALL01T.MAP, or empty when
		 * the value names none. It selects the movie list the mission's triggers index. Read
		 * from the rules each time, so it is not serialized.
		 */
		std::string ScenarioArchive;

		/*
		 * This is the movie that plays once the last mission of the campaign has been won.
		 */
		VQType FinalMovie;

		/*
		 * This is the campaign's title as it appears in the mission selection list, either a
		 * string table label or the text itself. Until the rules supply one, it is borrowed from
		 * the campaign's given name.
		 */
		char Description[128];

		/*
		 * This is the expansion that the campaign belongs to. The campaign is only offered to
		 * the player when that expansion is enabled; ADDON_BASE_GAME means it is always
		 * available.
		 */
		int RequiredAddon;

		// The folder of the mission pack that listed the campaign, ending in a separator, or empty for a campaign of the main game.
		// The pack's own battle file named the campaign, so its map and files are read from the pack. Like ScenarioArchive it is
		// read from the files each time, so it is not serialized.
		std::string Pack;

		// Set for a mission pack's campaign that starts a mission of the main game: the list of a pack made for the original
		// launcher repeats the game's own missions (Mark_Missions_Of_Game).
		bool IsOfGame = false;

		// The name of the campaign's section in its battle file. Empty when it is the campaign's own name, which a mission
		// pack's campaign is not: it is named with the pack's number, so two packs may use one section name.
		std::string Section;

		// Set for a campaign kept for testing, which the mission selection list leaves out. It
		// affects only that list, so it is neither saved nor part of the sync check.
		bool DebugOnly;

		// The string table label of a story summary the campaign list shows under the difficulty (Ares Summary), or empty for none.
		// Like DebugOnly it affects only that list, so it is neither saved nor part of the sync check.
		std::string Summary;
};

// Reads the campaigns a battle file lists. A pack's battle file gives the pack's folder, which keeps its campaigns apart from
// the main game's and from other packs' that use the same section names.
void Read_Battle_INI(CCINIClass const & ini, std::string const & pack = std::string());

// Reads OpenYR's own list of the Yuri's Revenge missions after the first of each side, ui/yrcampaigns.ini. The game's own battle
// list names them for testing only; an entry of the same name takes that over, so no campaign moves and none is added. A map that
// a battle list of the main game already offers to the player, or does not name at all, is left as it is. Does nothing when the
// mods in force offer none (DeploymentConfigClass::Offers_YR_Missions) or bring a mission list or grouping of their own. Call it
// after every other battle list is read.
void Read_YR_Campaigns(void);

// Reads OpenYR's own list of the Red Alert 2 missions, ui/ra2campaigns.ini, with the missions whose maps the game files hold.
// Does nothing when another battle list of the main game names a Red Alert 2 mission, or when the mods in force offer none
// (DeploymentConfigClass::Offers_RA2_Missions). Call it after every other battle list is read.
void Read_RA2_Campaigns(void);

// Makes the content of the campaign's mission pack the content in force; a campaign of the main game, or none, gets the
// game's own (see Pack_Content_Use in packcontent.h). A map without a campaign that the game does not have, such as one a
// client starts, gets the content of the first pack that has it.
void Use_Campaign_Files_Of(int campaign, char const * map = NULL);

// Takes the mission packs' campaigns out of the list, before Init_Campaigns lists them again for other packs.
void Forget_Pack_Campaigns(void);

// Marks the campaigns of the mission packs that start a mission the game lists itself, from the very map file the game has. They
// are the game's missions and not offered as the pack's. A pack with no other mission keeps them all.
void Mark_Missions_Of_Game(void);

// The key the record of won missions keeps a campaign's mission under: the map file name for the main game, and the pack's
// folder name before it ("folder/map.map") for a mission pack, so two packs' maps of one name do not share a win.
std::string Campaign_Progress_Key(int campaign, std::string const & map);

// The name a saved game records a campaign by: its section, after the own name of its mission pack's folder and a slash for a
// pack's campaign. Empty for no campaign. The other way, CAMPAIGN_NONE when no campaign in the list has the name.
std::string Campaign_Save_Name(int campaign);
CampaignType Campaign_From_Save_Name(std::string const & name);

bool Scenario_Is_From_RA2(void);
CampaignType Campaign_Next_RA2_Mission(void);
