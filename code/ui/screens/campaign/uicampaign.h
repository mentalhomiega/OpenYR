/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "campaignlistrules.h"
#include "ui/uiscreen.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class UIViewClass;


struct UICampaignEntry
{
	std::string Description;
	std::string Summary;
	int Campaign = 0;
};


struct UICampaignState
{
	std::vector<UICampaignEntry> Entries;
	std::vector<std::string> DifficultyNames;
	int Selected = 0;
	int Difficulty = 0;
	std::string DifficultyName;
	int Top = -1;

	// Whether any entry has a summary, which gives the screen room to show the selected entry's, and that summary's text.
	bool HasSummary = false;
	std::string SummaryText;

	// The height of the list in the screen's units.
	int ListHeight = CampaignListRules::STOCK_LIST_HEIGHT;
};


class UICampaignPresenterClass : public UIPresenterClass
{
	public:
		explicit UICampaignPresenterClass(UICampaignState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UICampaignState State;
		std::optional<UICampaignEntry> Picked;

		// Set when the player asks for Mission Select. The screen then closes as accepted, so the caller opens that screen.
		bool MissionSelectRequested = false;

	private:
		void Name_Difficulty(void);
		void Name_Summary(void);
};


std::unique_ptr<UIViewClass> UI_Campaign_View(UICampaignPresenterClass & presenter);

void UI_Campaign_State(UICampaignState & state);

std::optional<UICampaignEntry> UI_Campaign_Dialog(void);
