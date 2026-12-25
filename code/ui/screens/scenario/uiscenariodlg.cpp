/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "conquer.h"
#include "gamedirs.h"
#include "language/language.h"
#include "mapgen.h"
#include "modinstall.h"
#include "modlobby.h"
#include "monotonic.h"
#include "msgloop.h"
#include "netdlg2.h"
#include "netshare.h"
#include "preview.h"
#include "session.h"
#include "strutil.h"
#include "ui/screens/scenario/uiscenario.h"
#include "ui/uimapfavs.h"
#include "ui/uienginehost.h"
#include "ui/uipreview.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "win.h"

#include <filesystem>
#include <map>
#include <string>
#include <utility>


namespace
{

/// The number of start positions of each map read in this run. The generated map's changes, so it is not kept.
std::map<std::string, int> KnownStarts;


int Start_Count(int index)
{
	std::string const file = Session.Scenarios[index]->Get_Filename();
	auto const found = KnownStarts.find(file);
	if (found != KnownStarts.end()) {
		return(found->second);
	}
	int const count = RandomMapWaypointCount(index);
	if (!Equals_No_Case(file, RANDOM_MAP_FILE_NAME)) {
		KnownStarts[file] = count;
	}
	return(count);
}


class UIScenarioEngineServiceClass : public UIScenarioServiceClass
{
	public:
		virtual void Preview(int index, UIMapPreviewImage & image) override
		{
			int original = Session.Options.ScenarioIndex;

			if (index >= 0 && index < Session.Scenarios.Count()) {
				Set_Scenario_Info_From_Index(index);

				if (stricmp(Session.Scenarios[index]->Get_Filename(), RANDOM_MAP_FILE_NAME) == 0) {
					Show_Random_Map_Preview();
				} else {
					Update_Network_Dialog_Preview();
				}
			}

			UI_Map_Preview_Image(image);

			Session.Options.ScenarioIndex = original;
			Set_Scenario_Info_From_Index(original);
		}

		virtual void Read(UIScenarioState & state) override
		{
			UI_Scenario_State(state);
		}

		virtual int Random(void) override
		{
			return(CreateRandomMap());
		}

		virtual bool Read_Players(UIScenarioState & state) override
		{
			constexpr std::int64_t PASS_NANOSECONDS = 8000000;
			std::int64_t const end = Monotonic_Nanoseconds() + PASS_NANOSECONDS;
			bool read = false;
			for (int index = 0; index < (int)state.Entries.size(); index++) {
				UIScenarioEntry & entry = state.Entries[index];
				if (entry.Players == UI_SCENARIO_PLAYERS_UNREAD) {
					if (read && Monotonic_Nanoseconds() >= end) {
						return(false);
					}
					entry.Players = Start_Count(index);
					read = true;
				}
			}
			return(read);
		}

		virtual void Set_Favorite(std::string const & file, bool starred) override
		{
			UI_Map_Favorites().Set_Favorite(file, starred);
			UI_Map_Favorites_Save();
		}

		virtual void Open_Folder(void) override
		{
			// Without a user folder, loose maps are read from the folder the game runs in.
			std::string const folder = User_Directory();
			std::error_code error;
			Open_Link(std::filesystem::absolute(folder.empty() ? "." : folder, error).lexically_normal().wstring());
		}
};


bool Service_Pick(void)
{
	Windows_Message_Handler();

	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		return(Net2Callback());
	}

	Call_Back();
	return(false);
}

}


// The game mode's map filter, set by the lobby that opens the dialog.
static std::function<bool(std::string const &)> ModeFilter;
// The mode is one of the game's own.
static bool ModeIsStock = false;

static bool RandomMaps = true;


void UI_Scenario_Dialog_Mode(bool network, int mode)
{
	ModeFilter = nullptr;
	ModeIsStock = mode >= 0 && Match_Lobby(network).Stock;
	if (mode >= 0) {
		ModeFilter = [network, mode](std::string const & file) { return(Match_Lobby(network).Map_In_Mode(file, mode)); };
	}
}


void UI_Scenario_Dialog_Random(bool offered)
{
	RandomMaps = offered;
}


UIScenarioServiceClass & UI_Scenario_Service(void)
{
	static UIScenarioEngineServiceClass service;
	return(service);
}


void UI_Scenario_State(UIScenarioState & state)
{
	state.FavoritesOn = UI_Map_Favorites_In_Force();
	state.RandomOffered = RandomMaps && (!ModeIsStock || ModeFilter(RANDOM_MAP_FILE_NAME));
	state.NamesInMode = ModeIsStock;
	UIMapFavoritesClass const & favorites = UI_Map_Favorites();
	state.Entries.clear();
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		UIScenarioEntry entry;
		entry.Label = Session.Scenarios[index]->Description();
		entry.File = Session.Scenarios[index]->Get_Filename();
		entry.InMode = (!ModeFilter || ModeFilter(entry.File)) && (RandomMaps || !Equals_No_Case(entry.File, RANDOM_MAP_FILE_NAME));
		if (entry.InMode) {
			// A folder of hundreds of maps takes seconds to read, so the counts not known yet follow while the screen is open.
			bool const now = index == Session.Options.ScenarioIndex || KnownStarts.count(entry.File) != 0 || Equals_No_Case(entry.File, RANDOM_MAP_FILE_NAME);
			entry.Players = now ? Start_Count(index) : UI_SCENARIO_PLAYERS_UNREAD;
		}
		if (state.FavoritesOn) {
			entry.Favorite = favorites.Is_Favorite(entry.File);
			entry.Recent = favorites.Recent_Rank(entry.File);
		}
		state.Entries.push_back(entry);
	}

	state.Selected = Session.Options.ScenarioIndex;
	if (state.Selected < 0 || state.Selected >= (int)state.Entries.size()) {
		state.Selected = 0;
	}

	UI_Scenario_Service().Preview(state.Selected, state.Preview);
}


bool UI_Scenario_Dialog(std::function<bool(void)> const & service)
{
	UIScenarioState state;
	UI_Scenario_State(state);

	UIScenarioPresenterClass presenter(UI_Scenario_Service(), std::move(state));
	std::unique_ptr<UIViewClass> view = UI_Scenario_View(presenter);

	UIResult result = UIShell.Run_Modal(*view, [&service](void) {
		bool const ended = Service_Pick();
		return((service && service()) || ended);
	}, true);
	if (result != UI_RESULT_ACCEPTED || presenter.Choice != UI_SCENARIO_ACCEPT) {
		return(false);
	}

	Session.Options.ScenarioIndex = presenter.State.Selected > 0 ? presenter.State.Selected : 0;
	return(true);
}
