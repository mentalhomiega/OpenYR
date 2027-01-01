/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "campaign.h"

#include "campaignname.hh"
#include "ccfile.h"
#include "ccini.h"
#include "crc.h"
#include "data.h"
#include "dbgprint.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "mixfile.h"
#include "_mixfile.h"
#include "modchoice.h"
#include "mods.h"
#include "packcontent.h"
#include "rawfile.h"
#include "savestream.h"
#include "scenario.h"
#include "strutil.h"
#include "sun.h"
#include "tracker.h"
#include "ui/uitheme.h"
#include "vector.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>


/// <summary>
/// Creates a campaign and adds it to the campaign list.
/// The campaign starts out with the display description borrowed from its given
/// name; the rules will normally supply a proper one later.
/// </summary>
/// <param name="name">The name of the campaign as it appears in the rules.</param>
CampaignClass::CampaignClass(char const * name) :
	BASECLASS(name),
	CDNumber(-1),
	FinalMovie(VQ_NONE),
	RequiredAddon(0),
	DebugOnly(false)
{
	Campaigns.Add(this);

	ScenarioName[0] = '\0';
	strcpy(Description, GivenName);
}


/// <summary>
/// Destroys this campaign and removes it from the game.
/// Any object still pointing at this campaign is detached from it before the
/// campaign leaves the master campaign list.
/// </summary>
CampaignClass::~CampaignClass(void)
{
	Detach_This_From_All(this, true);
	Campaigns.Delete(this);
}


/// <summary>
/// Converts a campaign name into a campaign identifier.
/// </summary>
/// <param name="name">The campaign name to search for. Case is ignored.</param>
/// <returns>Returns with the campaign found, or CAMPAIGN_NONE if there is no
/// such campaign.</returns>
CampaignType CampaignClass::From_Name(char const * name)
{
	assert(name != NULL);

	for (int index = 0; index < Campaigns.Count(); index++) {
		if (stricmp(Campaigns[index]->IniName, name) == 0) {
			return(CampaignType(index));
		}
	}
	return(CAMPAIGN_NONE);
}


// The section that describes a listed campaign with no section of its own: one no [Battles] entry lists whose Scenario=
// names the map <name>.map. Mental Omega lists SFATAL and describes it in [SFATAP]. Returns NULL when there is none.
static char const * Stray_Section(CCINIClass const & ini, char const * name)
{
	std::string const map = std::string(name) + ".map";
	for (int index = 0; index < ini.Section_Count(); index++) {
		char const * const section = ini.Section_Name(index);
		std::string archive;
		std::string file;
		Campaign_Split_Scenario(ini.Get_String(section, "Scenario"), archive, file);
		if (stricmp(file.c_str(), map.c_str()) != 0) {
			continue;
		}
		bool listed = false;
		for (int entry = 0; entry < ini.Entry_Count("Battles") && !listed; entry++) {
			listed = stricmp(ini.Get_String("Battles", ini.Get_Entry("Battles", entry)).c_str(), section) == 0;
		}
		if (!listed) {
			return(section);
		}
	}
	return(NULL);
}


// The number of a mission pack among the installed packs, counting from one, which names the pack's campaigns.
static int Pack_Number(std::string const & folder)
{
	int number = 0;
	for (ModClass const & pack : Installed_Mission_Packs()) {
		number++;
		if (Equals_No_Case(pack.Folder, folder)) {
			return(number);
		}
	}
	return(0);
}


/// <summary>
/// Fetches this campaign's settings from the rules.
/// This routine picks up the disc the campaign lives on, the scenario it starts
/// with, the movie that closes it out, the expansion it requires, and whether it is
/// kept for testing only.
/// </summary>
/// <param name="ini">The rules database to read the campaign settings from.</param>
/// <returns>bool; Was the campaign found and read?</returns>
bool CampaignClass::Read_INI(CCINIClass const & ini)
{
	char const * section = NULL;
	if (!Section.empty()) {
		section = ini.Section_Present(Section.c_str()) ? Section.c_str() : NULL;
	} else {
		section = BASECLASS::Read_INI(ini) ? IniName.c_str() : Stray_Section(ini, IniName);
	}
	if (section == NULL) {
		return(false);
	}
	CDNumber = ini.Get_Int(section, "CD", CDNumber);
	FinalMovie = ini.Get_VQType(section, "FinalMovie", FinalMovie);
	if (ini.Is_Present(section, "Scenario")) {
		std::string archive;
		std::string file;
		Campaign_Split_Scenario(ini.Get_String(section, "Scenario"), archive, file);
		ScenarioArchive = archive;
		std::snprintf(ScenarioName, sizeof(ScenarioName), "%s", file.c_str());
		strupr(ScenarioName);
	}
	ini.Get_String(section, "Description", Description, Description, sizeof(Description));
	RequiredAddon = ini.Get_Int(section, "RequiredAddon", RequiredAddon);
	DebugOnly = ini.Get_Bool(section, "DebugOnly", DebugOnly);
	Summary = ini.Get_String(section, "Summary", Summary.c_str());
	return(true);
}


// The campaign a mission pack's section describes, or CAMPAIGN_NONE before that section is first read.
static CampaignType Pack_Campaign(std::string const & pack, char const * section)
{
	for (int index = 0; index < Campaigns.Count(); index++) {
		if (Equals_No_Case(Campaigns[index]->Pack, pack) && Equals_No_Case(Campaigns[index]->Section, section)) {
			return(CampaignType(index));
		}
	}
	return(CAMPAIGN_NONE);
}


/// <summary>
/// Creates the campaign list from the rules.
/// This routine walks the Battles section and gives every campaign named there a
/// CampaignClass object, creating one where none exists yet and then letting each
/// campaign fetch its own settings.
/// </summary>
/// <param name="ini">The rules database to read the campaign list from.</param>
void Read_Battle_INI(CCINIClass const & ini, std::string const & pack)
{
	char name[32];

	int count = ini.Entry_Count("Battles");

	for (int index = 0; index < count; index++) {

		ini.Get_String("Battles", ini.Get_Entry("Battles", index), "", name, sizeof(name));

		// A pack's campaign is known by the pack's number and its section name. The place in the list keeps apart long names that start alike.
		constexpr std::size_t LONGEST_NAME = 23;
		std::string known = name;
		if (!pack.empty()) {
			known = std::to_string(Pack_Number(pack)) + "." + name;
			if (known.size() > LONGEST_NAME) {
				std::string const place = "~" + std::to_string(Campaigns.Count());
				known = known.substr(0, LONGEST_NAME - place.size()) + place;
			}
		}

		CampaignType const ctype = pack.empty() ? CampaignClass::From_Name(known.c_str()) : Pack_Campaign(pack, name);
		CampaignClass * campaign;

		if (ctype == CAMPAIGN_NONE) {
			campaign = new CampaignClass(known.c_str());
			if (!pack.empty()) {
				campaign->Pack = pack;
				campaign->Section = name;
			}
		} else {
			campaign = Campaigns[ctype];
		}

		campaign->Read_INI(ini);
	}
}


// Whether the main game's campaigns include a Red Alert 2 mission that OpenYR's own list does not hold.
static bool Other_List_Has_RA2_Missions(CCINIClass const & own)
{
	for (int index = 0; index < Campaigns.Count(); index++) {
		CampaignClass const * campaign = Campaigns[index];
		if (campaign != NULL && campaign->Pack.empty() && campaign->ScenarioArchive == "RA2"
			&& Campaign_Is_Mission_File(campaign->ScenarioName) && !own.Section_Present(campaign->Name())) {
			return(true);
		}
	}
	return(false);
}


static bool Total_Conversion_Is_Active(void)
{
	std::vector<ModClass> const & mods = Active_Mods();
	return(std::any_of(mods.begin(), mods.end(), [](ModClass const & mod) { return(mod.Kind == ModKindType::TOTAL); }));
}


// Loads one of OpenYR's own campaign lists from the ui folder.
static bool Load_Own_List(char const * name, CCINIClass & ini)
{
	std::string const path = UI_Theme_Base_Directory() + name;
	RawFileClass file(path.c_str());
	return(file.Is_Available() && ini.Load(file, false));
}


// Whether an entry of OpenYR's Yuri's Revenge list is to be read: its map is in the game files, the main game's battle lists name
// the map only for testing (or, when a mod asks for the missions, not at all), and its name is not another map's campaign.
static bool Wants_YR_Mission(std::string const & section, std::string const & map, bool asked_for)
{
	bool named = false;
	for (int index = 0; index < Campaigns.Count(); index++) {
		CampaignClass const * campaign = Campaigns[index];
		if (campaign == NULL || !campaign->Pack.empty()) {
			continue;
		}
		if (Equals_No_Case(campaign->ScenarioName, map)) {
			if (!campaign->DebugOnly) {
				return(false);
			}
			named = true;
		} else if (Equals_No_Case(campaign->Name(), section)) {
			return(false);
		}
	}
	return((named || asked_for) && CCFileClass(map.c_str()).Is_Available());
}


void Read_YR_Campaigns(void)
{
	bool const asked_for = DeploymentConfig.YRMissions.has_value();
	if (!DeploymentConfig.Offers_YR_Missions()
		|| (!asked_for && (Total_Conversion_Is_Active() || !Active_Mission_List_File().empty() || !Active_Mission_Groups_File().empty()))) {
		return;
	}

	CCINIClass ini;
	if (!Load_Own_List("yrcampaigns.ini", ini)) {
		return;
	}

	std::vector<std::string> unwanted;
	int const count = ini.Entry_Count("Battles");
	for (int index = 0; index < count; index++) {
		char const * const entry = ini.Get_Entry("Battles", index);
		std::string const section = ini.Get_String("Battles", entry);
		if (!Wants_YR_Mission(section, ini.Get_String(section.c_str(), "Scenario"), asked_for)) {
			unwanted.push_back(entry);
		}
	}
	for (std::string const & entry : unwanted) {
		ini.Clear("Battles", entry.c_str());
	}
	Read_Battle_INI(ini);
	DebugString("Campaigns: %d of %d more Yuri's Revenge missions listed.\n", count - (int)unwanted.size(), count);
}


void Read_RA2_Campaigns(void)
{
	if (!DeploymentConfig.Offers_RA2_Missions() || (Total_Conversion_Is_Active() && !DeploymentConfig.RA2Missions.has_value())) {
		return;
	}

	CCINIClass ini;
	if (!Load_Own_List("ra2campaigns.ini", ini) || Other_List_Has_RA2_Missions(ini)) {
		return;
	}

	// The header entries, which name no map, are of no use when no mission is left.
	std::vector<std::string> missing;
	int missions = 0;
	for (int index = 0; index < ini.Entry_Count("Battles"); index++) {
		char const * const entry = ini.Get_Entry("Battles", index);
		std::string archive;
		std::string map;
		if (Campaign_Split_Scenario(ini.Get_String(ini.Get_String("Battles", entry).c_str(), "Scenario"), archive, map)) {
			if (CCFileClass(map.c_str()).Is_Available()) {
				missions++;
			} else {
				missing.push_back(entry);
			}
		}
	}
	if (missions == 0) {
		return;
	}
	for (std::string const & entry : missing) {
		ini.Clear("Battles", entry.c_str());
	}
	Read_Battle_INI(ini);
	DebugString("Campaigns: %d Red Alert 2 missions listed, %d without a map.\n", missions, (int)missing.size());
}


void Use_Campaign_Files_Of(int campaign, char const * map)
{
	if (campaign >= 0 && campaign < Campaigns.Count() && Campaigns[campaign] != NULL) {
		Pack_Content_Use(Campaigns[campaign]->Pack);
		return;
	}
	if (map != NULL) {
		auto const has_map = [map](std::string const & folder) {
			PackFilesScope const files(folder);
			return(CCFileClass(map).Is_Available());
		};
		if (!has_map(std::string())) {
			for (ModClass const & pack : Installed_Mission_Packs()) {
				if (has_map(pack.Folder)) {
					Pack_Content_Use(pack.Folder);
					return;
				}
			}
		}
	}
	Pack_Content_Use(std::string());
}


void Forget_Pack_Campaigns(void)
{
	for (int index = Campaigns.Count() - 1; index >= 0; index--) {
		if (Campaigns[index] != NULL && !Campaigns[index]->Pack.empty()) {
			delete Campaigns[index];
		}
	}
}


/// <summary>
/// Where a file name leads with the files in use: a place in an archive, or a loose file.
/// </summary>
struct FilePlaceType
{
	MixFileClass * Archive = NULL;
	int Offset = 0;
	int Size = 0;

	bool operator==(FilePlaceType const &) const = default;
};


static FilePlaceType Place_Of(char const * name)
{
	FilePlaceType place;
	if (!MFCD::Offset(name, NULL, &place.Archive, &place.Offset, &place.Size)) {
		place = FilePlaceType();
		CCFileClass file(name);
		place.Size = file.Is_Available() ? file.Size() : 0;
	}
	return(place);
}


static std::vector<unsigned char> Map_Bytes(char const * name)
{
	std::vector<unsigned char> bytes;
	CCFileClass file(name);
	if (!file.Is_Available() || !Read_File_Bytes(file, bytes)) {
		bytes.clear();
	}
	return(bytes);
}


void Mark_Missions_Of_Game(void)
{
	if (!Pack_Content_Is_Ready()) {
		return;
	}
	for (ModClass const & pack : Installed_Mission_Packs()) {
		std::vector<CampaignClass *> own;
		std::vector<CampaignClass *> repeated;
		for (int index = 0; index < Campaigns.Count(); index++) {
			CampaignClass * const campaign = Campaigns[index];
			if (campaign == NULL || _stricmp(campaign->Pack.c_str(), pack.Folder.c_str()) != 0 || !Campaign_Is_Mission_File(campaign->ScenarioName)) {
				continue;
			}
			bool listed = false;
			for (int other = 0; other < Campaigns.Count() && !listed; other++) {
				listed = Campaigns[other] != NULL && Campaigns[other]->Pack.empty() && stricmp(Campaigns[other]->ScenarioName, campaign->ScenarioName) == 0;
			}
			(listed ? repeated : own).push_back(campaign);
		}
		if (repeated.empty()) {
			continue;
		}

		std::vector<FilePlaceType> places;
		{
			PackFilesScope const files{std::string()};
			for (CampaignClass * campaign : repeated) {
				places.push_back(Place_Of(campaign->ScenarioName));
			}
		}

		// Only a map of the same size from another place has to be read.
		std::vector<std::vector<unsigned char>> copies(repeated.size());
		{
			PackFilesScope const files(pack.Folder);
			for (int index = 0; index < (int)repeated.size(); index++) {
				FilePlaceType const place = Place_Of(repeated[index]->ScenarioName);
				repeated[index]->IsOfGame = place.Archive != NULL && place == places[index];
				if (!repeated[index]->IsOfGame && place.Size == places[index].Size) {
					copies[index] = Map_Bytes(repeated[index]->ScenarioName);
				}
			}
		}
		{
			PackFilesScope const files{std::string()};
			for (int index = 0; index < (int)repeated.size(); index++) {
				if (!copies[index].empty()) {
					repeated[index]->IsOfGame = copies[index] == Map_Bytes(repeated[index]->ScenarioName);
				}
			}
		}

		int const of_game = (int)std::count_if(repeated.begin(), repeated.end(), [](CampaignClass * campaign) { return(campaign->IsOfGame); });
		DebugString("[Mods] %s lists %d missions, %d of them the game's own.\n", pack.Name.c_str(), (int)(own.size() + repeated.size()), of_game);
		if (own.empty() && of_game == (int)repeated.size()) {
			for (CampaignClass * campaign : repeated) {
				campaign->IsOfGame = false;
			}
		}
	}
}


std::string Campaign_Progress_Key(int campaign, std::string const & map)
{
	if (campaign < 0 || campaign >= Campaigns.Count() || Campaigns[campaign] == NULL || Campaigns[campaign]->Pack.empty()) {
		return(map);
	}
	return(Mod_Folder_Own_Name(Campaigns[campaign]->Pack) + "/" + map);
}


std::string Campaign_Save_Name(int campaign)
{
	if (campaign < 0 || campaign >= Campaigns.Count() || Campaigns[campaign] == NULL) {
		return(std::string());
	}
	CampaignClass const & found = *Campaigns[campaign];
	return(found.Pack.empty() ? std::string(found.IniName) : Mod_Folder_Own_Name(found.Pack) + "/" + found.Section);
}


CampaignType Campaign_From_Save_Name(std::string const & name)
{
	for (int index = 0; index < Campaigns.Count() && !name.empty(); index++) {
		if (Equals_No_Case(Campaign_Save_Name(index), name)) {
			return(CampaignType(index));
		}
	}
	return(CAMPAIGN_NONE);
}


/// <summary>
/// Asks whether the running mission belongs to a campaign whose Scenario= has the RA2-> prefix.
/// Such a mission is written against Red Alert 2's lists, which Yuri's Revenge's lists differ from in the
/// places where their numbers matter.
/// </summary>
bool Scenario_Is_From_RA2(void)
{
	return(Scen != NULL && Scen->Campaign >= 0 && Scen->Campaign < Campaigns.Count() && Campaigns[Scen->Campaign] != NULL
		&& Campaigns[Scen->Campaign]->ScenarioArchive == "RA2");
}


/// <summary>
/// Finds the mission that follows the running Red Alert 2 mission: the next entry of the campaign list, when that entry
/// is a Red Alert 2 mission whose map exists. A header or movie row, the end of the list, or a missing map ends the
/// campaign.
/// </summary>
/// <returns>CampaignType; the entry to play next, or CAMPAIGN_NONE when the campaign ends.</returns>
CampaignType Campaign_Next_RA2_Mission(void)
{
	if (!Scenario_Is_From_RA2() || Scen->Campaign + 1 >= Campaigns.Count()) {
		return(CAMPAIGN_NONE);
	}

	CampaignClass const * next = Campaigns[Scen->Campaign + 1];
	if (next == NULL || next->ScenarioArchive != "RA2" || !Campaign_Is_Mission_File(next->ScenarioName)
		|| !CCFileClass(next->ScenarioName).Is_Available()) {
		return(CAMPAIGN_NONE);
	}
	return(CampaignType(Scen->Campaign + 1));
}


ClassID CampaignClass::Class_ID(void) const
{
	return(ClassID_CampaignClass);
}


/// <summary>
/// Submits this campaign to the CRC engine.
/// This routine is used by the multiplayer sync check to prove that every machine
/// is playing with the same campaign data.
/// </summary>
void CampaignClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);

	crc(CDNumber);
	crc(ScenarioName);
	crc(FinalMovie);
	crc(Description);
	crc(RequiredAddon);
}


/// <summary>
/// Lists the members this campaign carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void CampaignClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(CDNumber);
	stream.Serialize(ScenarioName);
	stream.Serialize(FinalMovie);
	stream.Serialize(Description);
	stream.Serialize(RequiredAddon);
}


/// <summary>
/// Fetches the RTTI identifier of this object.
/// </summary>
/// <returns>Returns with RTTI_CAMPAIGN.</returns>
RTTIType CampaignClass::Fetch_RTTI(void) const
{
	return(RTTI_CAMPAIGN);
}
