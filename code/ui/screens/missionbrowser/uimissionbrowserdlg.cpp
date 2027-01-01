/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"

#include "_rules.h"
#include "campaign.h"
#include "campaignname.hh"
#include "ccfile.h"
#include "ccini.h"
#include "csf.h"
#include "data.h"
#include "dbgprint.h"
#include "droppedfile.h"
#include "strutil.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "gscreen.h"
#include "init.h"
#include "missionlist.h"
#include "modinstall.h"
#include "mods.h"
#include "packcontent.h"
#include "loadscreen.h"
#include "options.h"
#include "palette.h"
#include "pcx.h"
#include "scenario.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"
#include "ui/screens/packinstall/uipackinstalldlg.h"
#include "ui/uiclamp.h"
#include "ui/uienginehost.h"
#include "ui/uipreview.h"
#include "ui/uimissionprogress.h"
#include "ui/uiview.h"
#include "utf8.h"
#include "winstub.h"
#include "xstraw.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>


namespace
{

/// <summary>
/// The briefing a mission's objectives screen gives, read from the files before the map loads. The sources and their
/// order follow Briefing_Text in restate.cpp: the text MISSIONMD.INI names, then the map's own briefing, then the
/// mission INI's text, and at last Brief:Error when MISSIONMD.INI exists.
/// </summary>
std::string Mission_Briefing(char const * map)
{
	bool has_database;
	std::string const label = Mission_Database_Briefing_Label(map, has_database);
	if (!label.empty()) {
		return(Mission_Label_Text(label.c_str(), false));
	}

	char text[1024] = "";
	CCFileClass scenario(map);
	if (scenario.Is_Available()) {
		CCINIClass ini;
		ini.Load(scenario, false);
		ini.Get_TextBlock("Briefing", text, sizeof(text));
	}

	if (text[0] == '\0') {
		// Red Alert 2 names a string table label in MISSION.INI, and Yuri's Revenge's text blocks name a section.
		std::string const labelled = Mission_Ini_Label_Briefing(map);
		if (!labelled.empty()) {
			return(labelled);
		}

		CCFileClass mission_file("MISSION.INI");
		if (mission_file.Is_Available()) {
			CCINIClass ini;
			ini.Load(mission_file, false);
			std::string const entry = ini.Get_String(map, "Briefing");
			if (!entry.empty()) {
				ini.Get_TextBlock(entry.c_str(), text, sizeof(text));
			}
		}
	}

	if (text[0] == '\0' && has_database) {
		return(Mission_Label_Text("Brief:Error", false));
	}
	return(std::string(text));
}


/// <summary>
/// Groups a campaign by its archive and its map's side. A map's name starts with ALL for the Allied missions and SOV for the
/// Soviet ones, and Red Alert 2's Boot Camp has a group of its own; a campaign of any other name is listed under other campaigns.
/// </summary>
UIBrowserGroupType Group_Of(CampaignClass const & campaign)
{
	if (campaign.DebugOnly) {
		return(UI_BROWSER_TESTING);
	}

	bool const ra2 = campaign.ScenarioArchive == "RA2";
	switch (Campaign_Side_Of_Map(campaign.ScenarioName)) {
		case CAMPAIGN_SIDE_ALLIED:
			return(ra2 ? UI_BROWSER_RA2_ALLIED : UI_BROWSER_YR_ALLIED);
		case CAMPAIGN_SIDE_SOVIET:
			return(ra2 ? UI_BROWSER_RA2_SOVIET : UI_BROWSER_YR_SOVIET);
		default:
			break;
	}
	if (ra2 && Campaign_Is_Boot_Camp_Map(campaign.ScenarioName)) {
		return(UI_BROWSER_RA2_BOOT_CAMP);
	}
	return(UI_BROWSER_OTHER);
}


/// <summary>
/// Copies the lines of a map's [Basic] and [#include] sections out of its text. A mission map runs to a million characters, nearly
/// all of them objects and terrain that the browser does not show.
/// </summary>
std::string Basic_Lines(std::string_view text)
{
	std::string lines;
	bool wanted = false;
	text.remove_prefix(UTF8::BOM_Length(text));
	while (!text.empty()) {
		std::size_t const end = std::min(text.find('\n'), text.size() - 1) + 1;
		std::string_view const line = text.substr(0, end);
		text.remove_prefix(end);

		std::size_t const start = line.find_first_not_of(" \t");
		if (start != std::string_view::npos && line[start] == '[') {
			std::size_t const close = line.find(']', start);
			if (close != std::string_view::npos) {
				std::string_view const name = line.substr(start + 1, close - start - 1);
				wanted = Equals_No_Case(name, "Basic") || Equals_No_Case(name, "#include");
			}
		}
		if (wanted) {
			lines.append(line);
		}
	}
	return(lines);
}


/// <summary>
/// Reads the map's [Basic] section, which names the map and says whether it ends the game. A map that cannot be read gives
/// an empty name and no ending.
/// </summary>
void Read_Map_Basic(char const * map, std::string & name, bool & ending)
{
	name.clear();
	ending = false;
	CCFileClass file(map);
	std::vector<unsigned char> bytes;
	if (!Read_File_Bytes(file, bytes)) {
		return;
	}
	std::string const lines = Basic_Lines(std::string_view((char const *)bytes.data(), bytes.size()));
	// A straw takes a length of 0 for a buffer without an end.
	if (lines.empty()) {
		return;
	}
	BufferStraw straw(lines.data(), (int)lines.size());
	CCINIClass ini;
	ini.Load(straw, false, false, map);
	name = ini.Get_String("Basic", "Name");
	ending = ini.Get_Bool("Basic", "EndOfGame", false);
}


/// <summary>
/// Says whether a description is only a map's file name, as a testing campaign gives, with or without brackets round it.
/// </summary>
bool Is_Map_File_Title(std::string const & title)
{
	std::string_view const name = Trim_Chars(title, "() \t");
	return(Ends_With_No_Case(name, ".map") || Ends_With_No_Case(name, ".mpr"));
}


/// <summary>
/// Gives a mission's title. A Red Alert 2 mission takes the name MISSION.INI gives its map under UIName=, resolved
/// through the string table, as the game names it. Any other mission, or a Red Alert 2 map that names no resolvable
/// label, keeps the campaign's description. A campaign with no description, such as a mod's epilogue, is named by its
/// map's own name, and by its section name when the map has none either. A description that is only the map's file name, as
/// the testing campaigns have, gives the map's own name too, and else the file name without its extension.
/// </summary>
std::string Mission_Title(CampaignClass const & campaign, CCINIClass const & ra2_missions, std::string const & map_name)
{
	if (campaign.ScenarioArchive == "RA2") {
		std::string const label = ra2_missions.Get_String(campaign.ScenarioName, "UIName");
		std::optional<std::string> const name = Mission_UI_Text(label);
		if (name.has_value()) {
			return(*name);
		}
	}

	std::string const title = StringTable.Find_UTF8(campaign.Description, campaign.Description);
	if (!map_name.empty() && (_stricmp(title.c_str(), campaign.Name()) == 0 || Is_Map_File_Title(title))) {
		return(map_name);
	}
	if (Is_Map_File_Title(title)) {
		std::string_view const file = Base_Name(campaign.ScenarioName);
		return(std::string(file.substr(0, Extension_Start(file))));
	}
	return(title);
}


/// <summary>
/// Adds the campaigns of the main game (an empty pack) or of one mission pack that can be offered, and the mission each
/// starts. A campaign whose map is one the state already holds for the same pack is left out, so a campaign listed by two
/// battle files appears once; a testing campaign gives way to a regular one.
/// </summary>
void Add_Missions(UIMissionBrowserState & state, std::string const & pack, CCINIClass const & ra2_missions)
{
	for (int index = 0; index < Campaigns.Count(); index++) {
		CampaignClass * campaign = Campaigns[index];
		if (campaign == NULL || _stricmp(campaign->Pack.c_str(), pack.c_str()) != 0 || !Campaign_Is_Offered(campaign)) {
			continue;
		}

		// The map is looked for in the pack's files, so two packs' maps of one name each answer for their own mission.
		PackFilesScope const files(pack);

		UIBrowserMission mission;
		mission.Key = Campaign_Save_Name(index);
		mission.Pack = pack;
		mission.Map = campaign->ScenarioName;
		mission.Campaign = index;
		mission.Group = Group_Of(*campaign);
		std::string const progress = Campaign_Progress_Key(index, mission.Map);
		mission.Completed = UI_Mission_Is_Won(progress.c_str());
		mission.WonLevel = UI_Mission_Won_Level(progress.c_str());

		std::string map_name;
		Read_Map_Basic(mission.Map.c_str(), map_name, mission.Ending);
		mission.Title = Mission_Title(*campaign, ra2_missions, map_name);
		if (mission.Title == campaign->Name()) {
			mission.Title = mission.Key;
		}
		// A mod's epilogue is a campaign without a description of its own whose map only ends the game.
		if (mission.Ending && _stricmp(campaign->Description, campaign->Name()) == 0) {
			mission.Group = UI_BROWSER_EPILOGUES;
		}

		if (!CCFileClass(mission.Map.c_str()).Is_Available()) {
			mission.Playable = false;
			// The file name is a raw identifier, so only debug mode names it.
			mission.Reason = Options.DebugMode ? "This mission cannot start: its map " + mission.Map + " is not in the game files."
				: std::string("This mission cannot start: its map is not in the game files.");
		}

		int existing = -1;
		for (int mine = 0; mine < (int)state.Missions.size(); mine++) {
			if (_stricmp(state.Missions[mine].Map.c_str(), mission.Map.c_str()) == 0 && _stricmp(state.Missions[mine].Pack.c_str(), pack.c_str()) == 0) {
				existing = mine;
			}
		}
		if (existing < 0) {
			state.Missions.push_back(mission);
		} else if (state.Missions[existing].Group == UI_BROWSER_TESTING && mission.Group != UI_BROWSER_TESTING) {
			state.Missions[existing] = mission;
		}
	}
}


/// <summary>
/// The testing campaigns, kept for testing only and named by their map files, show only in debug mode, the way the identifiers
/// do. A mod's list places a mission in a group of its own, which keeps it. A game with nothing else to offer shows them.
/// </summary>
void Hide_Testing_Missions(UIMissionBrowserState & state)
{
	if (Options.DebugMode) {
		return;
	}
	auto const is_testing = [](UIBrowserMission const & mission) {
		return(mission.Group == UI_BROWSER_TESTING && mission.ListGroup < 0);
	};
	if (!std::all_of(state.Missions.begin(), state.Missions.end(), is_testing)) {
		state.Missions.erase(std::remove_if(state.Missions.begin(), state.Missions.end(), is_testing), state.Missions.end());
	}
}


/// <summary>
/// A mission list with the texts of the string table in place of the labels it names. Any other text stays as it is.
/// </summary>
MissionListType Resolved_List(MissionListType list)
{
	auto const resolve = [](std::string & text) { text = StringTable.Find_UTF8(text.c_str(), text.c_str()); };
	for (std::string & heading : list.Headings) {
		resolve(heading);
	}
	for (MissionListMissionType & mission : list.Missions) {
		resolve(mission.Title);
		resolve(mission.Description);
	}
	return(list);
}


/// <summary>
/// The Campaign side: the missions of the main game, which a mod's mission list (not a mission pack's) then orders and groups.
/// </summary>
void Build_Campaign_Side(UIMissionBrowserState & state, CCINIClass const & ra2_missions)
{
	Add_Missions(state, std::string(), ra2_missions);

	// A mod's mission list, in the CnCNet client's format, gives the groups, order, names and descriptions.
	std::string const list_file = Active_Mission_List_File();
	if (!list_file.empty()) {
		MissionListType const list = Resolved_List(Mission_List_Load(list_file, Active_Mission_List_Joins_Wraps()));
		int const placed = UI_Mission_Browser_Apply_List(state, list);
		DebugString("Mission browser: %s lists %d missions, %d of them placed among %d.\n", list_file.c_str(), (int)list.Missions.size(),
			placed, (int)state.Missions.size());
		for (MissionListMissionType const & entry : list.Missions) {
			if (std::none_of(state.Missions.begin(), state.Missions.end(), [&entry](UIBrowserMission const & mission) {
					return(mission.ListGroup >= 0 && _stricmp(mission.Map.c_str(), entry.Scenario.c_str()) == 0);
				})) {
				DebugString("Mission browser: the list's %s (%s) is no campaign of the game.\n", entry.Title.c_str(), entry.Scenario.c_str());
			}
		}
		for (UIBrowserMission const & mission : state.Missions) {
			if (mission.ListGroup < 0) {
				DebugString("Mission browser: %s (%s) is not in the list.\n", mission.Key.c_str(), mission.Map.c_str());
			}
		}
	}

	// A mod's own grouping puts the missions the list does not place under headings, and names the epilogues, which are movies.
	std::string const groups_file = Active_Mission_Groups_File();
	if (!groups_file.empty()) {
		MissionGroupsType const groups = Mission_Groups_Load(groups_file);
		int const placed = UI_Mission_Browser_Apply_Groups(state, groups);
		DebugString("Mission browser: %s groups %d missions under %d headings and names %d epilogues.\n", groups_file.c_str(), placed,
			(int)groups.Groups.Headings.size(), (int)groups.Epilogues.size());
	}

	Hide_Testing_Missions(state);
	if (state.Missions.empty()) {
		state.Empty = "No missions";
	}
}


/// <summary>
/// The Custom side: the missions of every installed mission pack, each pack's under headings that carry its name, read from the
/// pack's own mission list and grouping.
/// </summary>
void Build_Custom_Side(UIMissionBrowserState & state, CCINIClass const & ra2_missions)
{
	std::vector<ModClass> const packs = Installed_Mission_Packs();
	for (ModClass const & pack : packs) {
		Add_Missions(state, pack.Folder, ra2_missions);
	}

	for (ModClass const & pack : packs) {
		PackFilesScope const files(pack.Folder);
		if (!pack.MissionListFile.empty()) {
			MissionListType const list = UI_Mission_Browser_Name_Pack_List(
				Resolved_List(Mission_List_Load(pack.MissionListFile, pack.MissionListJoinWraps)), pack.Name);
			int const placed = UI_Mission_Browser_Apply_List(state, list, pack.Folder, pack.Name);
			DebugString("Mission browser: pack %s lists %d missions, %d of them placed.\n", pack.Name.c_str(), (int)list.Missions.size(), placed);
		}
		if (!pack.MissionGroupsFile.empty()) {
			MissionGroupsType groups = Mission_Groups_Load(pack.MissionGroupsFile);
			groups.Groups = UI_Mission_Browser_Name_Pack_List(groups.Groups, pack.Name);
			int const placed = UI_Mission_Browser_Apply_Groups(state, groups, pack.Folder, pack.Name);
			DebugString("Mission browser: pack %s groups %d missions and names %d epilogues.\n", pack.Name.c_str(), placed, (int)groups.Epilogues.size());
		}
		UI_Mission_Browser_Place_Rest(state, pack.Folder, pack.Name);
	}

	Hide_Testing_Missions(state);
	if (packs.empty()) {
		state.Empty = "No mission packs";
		state.EmptyNote = "Add pack takes the zip of a mission pack. Dropping the zip on this window adds it too.";
	} else if (state.Missions.empty()) {
		state.Empty = "No missions";
	}
}


/// <summary>
/// The selector's packs, each with the mission last selected in it. The player's settings keep the pack chosen last and those
/// missions in [MissionPacks], by the folder's own name; a folder with an equals sign in its name cannot be a key there.
/// </summary>
char const * const PACK_SECTION = "MissionPacks";
char const * const PACK_CHOSEN = "Shown";

// The pack the list opens on next time, whatever was played last: one added on the Mods screen or for a game started for it.
char const * const PACK_OPEN = "Open";


std::string Pack_Key(std::string const & folder)
{
	std::string const own = Mod_Folder_Own_Name(folder);
	return(own.find('=') == std::string::npos ? "Last." + own : std::string());
}


void Load_Packs(UIMissionBrowserState & state)
{
	for (ModClass const & mod : Installed_Mission_Packs()) {
		UIBrowserPack pack;
		pack.Folder = mod.Folder;
		pack.Name = mod.Name;
		std::string const key = Pack_Key(mod.Folder);
		if (!key.empty()) {
			pack.LastMission = ConfigINI.Get_String(PACK_SECTION, key.c_str(), "");
		}
		state.Packs.push_back(pack);
	}
	std::stable_sort(state.Packs.begin(), state.Packs.end(), [](UIBrowserPack const & left, UIBrowserPack const & right) {
		return(_stricmp(left.Name.c_str(), right.Name.c_str()) < 0);
	});
}


void Remember_Packs(UIMissionBrowserState const & state)
{
	if (state.Packs.empty()) {
		return;
	}
	std::string const shown = Mod_Folder_Own_Name(state.PackShown);
	if (shown.empty()) {
		ConfigINI.Clear(PACK_SECTION, PACK_CHOSEN);
	} else if (state.Packs.size() > 1) {
		ConfigINI.Put_String(PACK_SECTION, PACK_CHOSEN, shown.c_str());
	}
	for (UIBrowserPack const & pack : state.Packs) {
		std::string const key = Pack_Key(pack.Folder);
		if (!key.empty() && !pack.LastMission.empty()) {
			ConfigINI.Put_String(PACK_SECTION, key.c_str(), pack.LastMission.c_str());
		}
	}
}


/// <summary>
/// Shows the pack chosen last time, or all of them, with the mission last selected there.
/// </summary>
void Show_Remembered_Pack(UIMissionBrowserState & state)
{
	std::string const chosen = ConfigINI.Get_String(PACK_SECTION, PACK_CHOSEN, "");
	auto const pack = std::find_if(state.Packs.begin(), state.Packs.end(), [&chosen](UIBrowserPack const & each) {
		return(!chosen.empty() && _stricmp(Mod_Folder_Own_Name(each.Folder).c_str(), chosen.c_str()) == 0);
	});
	UI_Mission_Browser_Show_Pack(state, pack != state.Packs.end() ? pack->Folder : std::string());

	auto const is_last = [&state](UIBrowserMission const & mission, std::string const & key) {
		return(UI_Mission_Browser_In_Pack_Shown(state, mission) && _stricmp(mission.Key.c_str(), key.c_str()) == 0);
	};
	std::string last = Options.LastMission;
	for (UIBrowserPack const & each : state.Packs) {
		if (_stricmp(each.Folder.c_str(), state.PackShown.c_str()) == 0) {
			last = each.LastMission;
		}
	}
	auto const mission = std::find_if(state.Missions.begin(), state.Missions.end(), [&](UIBrowserMission const & each) { return(is_last(each, last)); });
	state.Selected = mission != state.Missions.end() ? (int)(mission - state.Missions.begin()) : UI_Mission_Browser_First_Playable(state);
	UI_Mission_Browser_Build_Groups(state);
}


/// <summary>
/// Whether the pack to open on is listed. It is the chosen one by then; the key has done its work and goes.
/// </summary>
bool Is_Open_Pack_Listed(UIMissionBrowserState const & state)
{
	std::string const open = ConfigINI.Get_String(PACK_SECTION, PACK_OPEN, "");
	bool const listed = !open.empty() && _stricmp(Mod_Folder_Own_Name(state.PackShown).c_str(), open.c_str()) == 0;
	if (listed) {
		ConfigINI.Clear(PACK_SECTION, PACK_OPEN);
	}
	return(listed);
}


/// <summary>
/// Selects the mission chosen last time on a side, and says whether the side holds it. Without it the first mission that can
/// start is selected.
/// </summary>
bool Select_Remembered(UIMissionBrowserState & state)
{
	for (int index = 0; index < (int)state.Missions.size(); index++) {
		if (_stricmp(state.Missions[index].Key.c_str(), Options.LastMission.c_str()) == 0) {
			state.Selected = index;
			return(true);
		}
	}
	state.Selected = UI_Mission_Browser_First_Playable(state);
	return(false);
}


/// <summary>
/// Lists the missions on both sides of the browser, the main game's (Campaign) and the mission packs' (Custom). The mission
/// chosen last time is selected again on the side that holds it, which opens first; each side otherwise selects its first
/// mission that can start.
/// </summary>
UIMissionBrowserState Mission_Browser_State(void)
{
	UIMissionBrowserState campaign;

	CCINIClass ra2_missions;
	CCFileClass ra2_file("MISSION.INI");
	if (ra2_file.Is_Available()) {
		ra2_missions.Load(ra2_file, false);
	}

	std::vector<std::string> const difficulty_names = UI_Difficulty_Names();
	for (int level = 0; level < (int)difficulty_names.size(); level++) {
		UIChoice option;
		option.Label = difficulty_names[level];
		option.Value = level;
		campaign.Difficulties.push_back(option);
	}
	campaign.Difficulty = Options.Difficulty;
	campaign.ShowIds = Options.DebugMode;
	campaign.ShowProgress = UI_Mission_Progress_In_Force();

	UIMissionBrowserState custom;
	custom.ShowProgress = campaign.ShowProgress;
	Build_Campaign_Side(campaign, ra2_missions);
	Build_Custom_Side(custom, ra2_missions);
	bool const in_campaign = Select_Remembered(campaign);
	bool const in_custom = Select_Remembered(custom);
	UI_Mission_Browser_Build_Groups(campaign);
	Load_Packs(custom);
	Show_Remembered_Pack(custom);

	bool const on_pack = Is_Open_Pack_Listed(custom);

	// The side on show is the one that holds the remembered mission; the other keeps its own selection for the toggle.
	return(UI_Mission_Browser_Join_Sides(std::move(campaign), std::move(custom), on_pack || (in_custom && !in_campaign)));
}


/// <summary>
/// Reads a mission's loading picture entry from one of the mission files. The palette is the entry's LS800BkgdPal=, or
/// else the picture's own name with a .PAL extension, which the Yuri's Revenge entries use too. Red Alert 2 has no such key
/// and draws its pictures with the side's loading palette.
/// </summary>
/// <param name="file">The mission file, MISSIONMD.INI or MISSION.INI.</param>
/// <param name="map">The mission's map file name, which names the file's section.</param>
/// <param name="small">True to read the 640 by 480 picture's name, false for the 800 by 600 one.</param>
/// <param name="red_alert_2">True for a Red Alert 2 mission.</param>
/// <param name="picture">Receives the picture's SHP file name.</param>
/// <param name="palette">Receives the palette file name for the 800 by 600 picture.</param>
/// <returns>Returns with false when the file is missing or the mission names no picture in it.</returns>
bool Read_Art_Entry(char const * file, char const * map, bool small, bool red_alert_2, std::string & picture, std::string & palette)
{
	CCFileClass database(file);
	if (!database.Is_Available()) {
		return(false);
	}
	CCINIClass ini;
	ini.Load(database, false);

	picture = ini.Get_String(map, small ? "LS640BkgdName" : "LS800BkgdName");
	if (picture.empty()) {
		return(false);
	}

	palette = ini.Get_String(map, "LS800BkgdPal");
	if (palette.empty() && red_alert_2) {
		palette = Campaign_Side_Of_Map(map) == CAMPAIGN_SIDE_SOVIET ? "LDSCRNS.PAL" : "LDSCRNA.PAL";
	} else if (palette.empty()) {
		palette = picture.substr(0, picture.find('.')) + ".PAL";
	}
	return(true);
}


/// <summary>
/// Makes the picture a campaign mission shows, for the browser's picture box. The picture is the one the mission's
/// entry names: MISSIONMD.INI for Yuri's Revenge, then MISSION.INI for Red Alert 2, which the game's own loading screen
/// does not read. It is drawn at this screen's layout. A mission with no loadable picture shows its side's loading
/// backdrop, which the game picks from two at random; the browser shows the first of the two. The image is set only
/// when a picture loads; the caller then falls back to the map's preview.
/// </summary>
/// <returns>Returns with true when a picture is in the image.</returns>
bool Mission_Loading_Picture(CampaignClass const & campaign, char const * map, UIMapPreviewImage & image)
{
	int const generation = image.Generation + 1;
	image = UIMapPreviewImage();
	image.Generation = generation;

	// The loading art lives in archives that are mounted only while a loading screen runs, so they are mounted for this
	// picture and released when the function returns.
	LoadScreenClass art;
	bool const red_alert_2 = campaign.ScenarioArchive == "RA2";
	art.Mount_Art(red_alert_2);

	// The same test the loading screen makes of the screen's width.
	bool const small = (HiddenSurface->Get_Width() == 640);

	CCINIClass scenario;
	CCFileClass scenario_file(map);
	bool const has_scenario = scenario_file.Is_Available();
	if (has_scenario) {
		scenario.Load(scenario_file, false);
	}

	Point2D const size = LoadScreenClass::Campaign_Picture_Size(small);
	DSurface picture_surface(size.X, size.Y);
	picture_surface.Fill(0);
	char const * const files[] = {DeploymentConfig.MissionFile.c_str(), "MISSION.INI"};
	for (char const * file : files) {
		std::string picture;
		std::string palette;
		if (Read_Art_Entry(file, map, small, red_alert_2, picture, palette)
			&& LoadScreenClass::Draw_Campaign_Picture(picture, palette, small, has_scenario ? &scenario : NULL, picture_surface, Point2D(0, 0))) {
			return(UI_Surface_Preview_Image(&picture_surface, image));
		}
	}

	// The backdrop the game shows for this side, at this resolution. The choice is the side's first picture, so no random number is drawn.
	int const side = Campaign_Load_Side(campaign);
	Point2D pos;
	char const * backdrop = Load_Background_Name(side, side << 1, pos);
	CCFileClass backdrop_file(backdrop);
	int width = 0;
	int height = 0;
	if (!backdrop_file.Is_Available() || !Read_PCX_Size(backdrop_file, width, height)) {
		return(false);
	}

	DSurface backdrop_surface(width, height);
	backdrop_surface.Fill(0);
	PaletteClass palette;
	Load_Title_Screen(backdrop, &backdrop_surface, &palette);
	return(UI_Surface_Preview_Image(&backdrop_surface, image));
}


class UIMissionBrowserEngineServiceClass : public UIMissionBrowserServiceClass
{
	public:
		virtual void Show_Mission(UIMissionBrowserState & state, int index) override
		{
			UIBrowserMission const & mission = state.Missions[index];
			PackFilesScope const files(mission.Pack);
			state.Briefing = Mission_Briefing(mission.Map.c_str());
			if (!Mission_Loading_Picture(*Campaigns[mission.Campaign], mission.Map.c_str(), state.Preview)) {
				UI_Map_File_Preview_Image(mission.Map.c_str(), state.Preview);
			}
			state.HasPreview = state.Preview.Width > 0 && state.Preview.Height > 0;
		}

		virtual std::string Dropped_File(void) override { return(Dropped_File_Take()); }
		virtual std::string Pick_Pack(void) override { return(UI_Pack_Pick()); }

		virtual UIPackChange Add_Pack(std::string const & path) override
		{
			PackAddedType const added = UI_Pack_Install(path);
			UIPackChange change;
			change.Changed = added.Listed;
			change.Folder = added.Folder;
			change.More = added.Note;
			if (added.Installed) {
				change.Note = added.Name + (added.Listed ? " added" : " was added. Its missions are listed while its game is the main game.");
				change.Count = added.Listed;
			}
			return(change);
		}

		virtual UIPackChange Remove_Pack(UIBrowserPack const & pack) override
		{
			UIPackChange change;
			change.Changed = UI_Pack_Remove(pack.Folder, pack.Name, change.Note) || !change.Note.empty();
			return(change);
		}

		virtual UIPackChange Rename_Pack(UIBrowserPack const & pack, std::string const & name) override
		{
			UIPackChange change;
			if (!Pack_Is_Ours(pack.Folder)) {
				change.Note = pack.Name + " is not in the Mods folder beside the game, so the game cannot rename it.";
				return(change);
			}
			change.Changed = Pack_Rename(pack.Folder, name, change.Note);
			change.Folder = pack.Folder;
			if (change.Changed) {
				UI_Packs_Changed();
			}
			return(change);
		}

		virtual void Read_Again(UIMissionBrowserState & state) override
		{
			Remember_Packs(state);
			UIMissionBrowserState fresh = Mission_Browser_State();
			fresh.Difficulty = state.Difficulty;
			fresh.Preview.Generation = state.Preview.Generation + 1;
			state = std::move(fresh);
		}
};

}


void UI_Mission_Browser_Open_Pack(std::string const & folder)
{
	if (!folder.empty()) {
		ConfigINI.Put_String(PACK_SECTION, PACK_CHOSEN, folder.c_str());
		ConfigINI.Put_String(PACK_SECTION, PACK_OPEN, folder.c_str());
		Options.Save_Settings();
	}
}


/// <summary>
/// Shows the mission browser. Play returns the campaign of the selected mission and sets the difficulty to the one chosen;
/// Back and Escape return nothing and leave the difficulty as it was. The selected mission is remembered either way. The
/// list opens without a mission too, as a mission pack can be added there.
/// </summary>
std::optional<int> UI_Mission_Browser_Dialog(void)
{
	UIMissionBrowserState state = Mission_Browser_State();
	Dropped_File_Take();

	UIMissionBrowserEngineServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Mission_Browser_View(presenter);
	bool const played = UI_Run_Modal(*view) == UI_RESULT_ACCEPTED && presenter.Picked.has_value();

	UIMissionBrowserState const & final_state = presenter.State;
	if (Index_In_Range(final_state.Selected, final_state.Missions.size())) {
		Options.LastMission = final_state.Missions[final_state.Selected].Key;
	}
	Remember_Packs(final_state);

	if (!played) {
		Options.Save_Settings();
		return(std::nullopt);
	}

	Options.Difficulty = final_state.Difficulty;
	Options.Save_Settings();
	DebugString("Mission browser: %s at difficulty %d\n", final_state.Missions[final_state.Selected].Map.c_str(), Options.Difficulty);
	return(presenter.Picked);
}
