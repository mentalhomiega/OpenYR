/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_surface.h"
#include "_ui.h"
#include "_uicontrol.h"
#include "campaign.h"
#include "campaignlistrules.h"
#include "campaignname.hh"
#include "csf.h"
#include "data.h"
#include "globals.h"
#include "goptions.h"
#include "init.h"
#include "options.h"
#include "scenario.h"
#include "surface.h"
#include "ui/screens/campaign/uicampaign.h"
#include "ui/screens/missionsel/uimissionsel.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "uicontrol.h"
#include "vector.h"

#include <utility>


void UI_Campaign_State(UICampaignState & state)
{
	state = UICampaignState();

	for (int index = 0; index < Campaigns.Count(); index++) {
		CampaignClass * campaign = Campaigns[index];
		// A battle file's headers and movie sequences name no map, so they cannot start a mission and are left out.
		if (campaign == NULL || (campaign->DebugOnly && !UIControls.IsShowDebugCampaigns) || !Campaign_Is_Offered(campaign)) {
			continue;
		}

		// Yuri's Revenge names a campaign by a string table label; a value no label matches is shown as written.
		UICampaignEntry entry;
		entry.Description = StringTable.Find_UTF8(campaign->Description, campaign->Description);
		if (UIControls.IsShowSummary && !campaign->Summary.empty()) {
			// A summary label the string table lacks gives no text, rather than the label itself.
			entry.Summary = Mission_UI_Text(campaign->Summary).value_or(std::string());
			state.HasSummary = true;
		}
		entry.Campaign = index;
		state.Entries.push_back(entry);
	}

	state.DifficultyNames = UI_Difficulty_Names();
	state.ListHeight = CampaignListRules::List_Height(UIControls.CampaignListSize, UIControls.IsShowSummary);

	state.Difficulty = Options.Difficulty;

	// The menu styles place the screen themselves, so it keeps the position its sheet gives it.
	state.Top = -1;
}


std::optional<UICampaignEntry> UI_Campaign_Dialog(void)
{
	UICampaignState state;
	UI_Campaign_State(state);

	while (true) {
		UICampaignPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Campaign_View(presenter);

		if (UI_Run_Modal(*view) != UI_RESULT_ACCEPTED) {
			return(std::nullopt);
		}

		// Backing out of Mission Select returns here with the list's selection and difficulty kept.
		state = presenter.State;
		if (presenter.MissionSelectRequested) {
			std::optional<UIMissionEntry> mission = UI_Mission_Select_Dialog(state.Difficulty);
			if (mission.has_value()) {
				UICampaignEntry entry;
				entry.Description = mission->Name;
				entry.Campaign = mission->Campaign;
				return(entry);
			}
			continue;
		}

		Options.Difficulty = presenter.State.Difficulty;
		return(presenter.Picked);
	}
}
