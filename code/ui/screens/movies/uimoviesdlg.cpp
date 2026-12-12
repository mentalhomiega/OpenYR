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
#include "campaign.h"
#include "campmovies.h"
#include "ccfile.h"
#include "csf.h"
#include "globals.h"
#include "init.h"
#include "strutil.h"
#include "missionlist.h"
#include "mods.h"
#include "movie.h"
#include "theme.h"
#include "ui/screens/movies/uimovies.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"


/// <summary>
/// Shows the list of campaign movies the player has seen and the game can find, and plays the one
/// the player picks. The list returns after each movie and closes with Back or Escape.
/// </summary>
std::optional<int> UI_Movies_Dialog(void)
{
	UIMoviesState state;
	state.Title = StringTable.Find_UTF8("GUI:SelectMovie", "Select Movie");
	state.PlayCaption = StringTable.Find_UTF8("GUI:PlayMovie", "Play Movie");
	state.BackCaption = StringTable.Find_UTF8("GUI:Back", "Back");
	for (CampaignMovieType const & movie : Seen_Campaign_Movies()) {
		std::string const file = std::string(movie.Name) + ".BIK";
		if (CCFileClass(file.c_str()).Is_Available()) {
			state.Rows.push_back(UIMovieRow{StringTable.Find_UTF8(movie.Label, file.c_str()), file, false, -1});
		}
	}

	// A mod's epilogues are things to watch, in a section of their own after the campaign movies: the movie the entry names, or
	// else the map played as a cinematic.
	std::vector<UIMovieRow> epilogues;
	std::vector<MissionEpilogueType> const declared = Active_Mission_Epilogues();
	if (!declared.empty() && Campaigns.Count() == 0) {
		Init_Campaigns();
	}
	for (MissionEpilogueType const & epilogue : declared) {
		if (!epilogue.Movie.empty()) {
			if (CCFileClass(epilogue.Movie.c_str()).Is_Available()) {
				epilogues.push_back(UIMovieRow{epilogue.Title.empty() ? epilogue.Movie : epilogue.Title, epilogue.Movie, false, -1});
			}
			continue;
		}

		for (int index = 0; index < Campaigns.Count(); index++) {
			CampaignClass const * campaign = Campaigns[index];
			if (campaign != NULL && Equals_No_Case(campaign->ScenarioName, epilogue.Scenario) && CCFileClass(campaign->ScenarioName).Is_Available()) {
				std::string title = epilogue.Title;
				if (title.empty()) {
					std::string_view const file = Base_Name(campaign->ScenarioName);
					title = std::string(file.substr(0, Extension_Start(file)));
				}
				epilogues.push_back(UIMovieRow{title, std::string(), false, index});
				break;
			}
		}
	}
	if (!epilogues.empty()) {
		state.Rows.push_back(UIMovieRow{"Epilogues", std::string(), true, -1});
		state.Rows.insert(state.Rows.end(), epilogues.begin(), epilogues.end());
	}

	while (true) {
		UIMoviesPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Movies_View(presenter);

		UIResult const result = UIShell.Run_Modal(*view, UI_Service_Title);
		if (result != UI_RESULT_ACCEPTED || presenter.State.Selected < 0 || presenter.State.Selected >= (int)state.Rows.size()) {
			return(std::nullopt);
		}

		state.Selected = presenter.State.Selected;
		if (state.Rows[(std::size_t)state.Selected].Campaign >= 0) {
			return(state.Rows[(std::size_t)state.Selected].Campaign);
		}
		Theme.Stop();
		Play_Movie(state.Rows[(std::size_t)state.Selected].File.c_str(), THEME_NONE, true, true, true);
		Theme.Queue_Song(Fetch_Main_Menu_Theme());
		Title_Screen_Restore(true);
	}
}
